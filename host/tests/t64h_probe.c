/*
 * The pump-reuse probe (Phase 25, plan 25-02, LVID-01 prerequisite). It decides whether
 * the libretro frame driver reuses t64h_pump or uses the pre-approved direct frame-step
 * loop, before any module depends on the choice.
 *
 * Two fresh machines are admitted from one title fixture and run over the same 300-target
 * cumulative rational schedule target(n) = ceil(n * 746,484,375,000 / 715,909). One path
 * drives the shared pump with an injected probe clock that returns target(n) * 16 ns and
 * counts reads; the other path advances the machine directly and drains every queued
 * video, audio and ISViewer-text packet by hand, mirroring the pump's order and its
 * permanent-stall rule. Per call the two paths must agree on the stop reason, the guest
 * tick and a running hash of every video packet (sequence, key info fields and bytes);
 * at the end they must agree on t64_machine_digest.
 *
 * Usage: t64h_probe --rom PATH
 *
 * The verdict is one sanitized line: "probe: pump-reuse PASS" when the pump path matches
 * the direct oracle, or "probe: pump-reuse FALLBACK <first mismatching field>" when it
 * does not (the direct loop is then the approved frame driver). An internal error (a
 * refused call, a stall without progress, or a clock-read count other than steps + 1)
 * prints "probe: FAIL <reason>" and exits nonzero.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <tendies64/t64_machine.h>

#include "t64h_content.h"
#include "t64h_pump.h"
#include "t64h_sha256.h"

#define PROBE_TARGETS 300u

#define PROBE_NUMERATOR UINT64_C(746484375000)
#define PROBE_DENOMINATOR UINT64_C(715909)

static uint8_t pump_video_buffer[T64H_VIDEO_BUFFER_BYTES];
static uint8_t pump_audio_buffer[T64H_AUDIO_BUFFER_BYTES];
static uint8_t pump_text_buffer[T64H_TEXT_BUFFER_BYTES];
static uint8_t direct_video_buffer[T64H_VIDEO_BUFFER_BYTES];
static uint8_t direct_audio_buffer[T64H_AUDIO_BUFFER_BYTES];
static uint8_t direct_text_buffer[T64H_TEXT_BUFFER_BYTES];

/* target(n) = ceil(n * 746,484,375,000 / 715,909), 64-bit safe for the small n here. */
static uint64_t target_tick(uint64_t n) {
  uint64_t q = n / PROBE_DENOMINATOR;
  uint64_t r = n % PROBE_DENOMINATOR;
  uint64_t whole = q * PROBE_NUMERATOR;
  uint64_t part = r * PROBE_NUMERATOR;

  return whole + part / PROBE_DENOMINATOR + ((part % PROBE_DENOMINATOR) != 0u ? 1u : 0u);
}

static void put_u32(uint8_t *out, uint32_t value) {
  out[0] = (uint8_t)(value & UINT32_C(0xff));
  out[1] = (uint8_t)((value >> 8) & UINT32_C(0xff));
  out[2] = (uint8_t)((value >> 16) & UINT32_C(0xff));
  out[3] = (uint8_t)((value >> 24) & UINT32_C(0xff));
}

static void put_u64(uint8_t *out, uint64_t value) {
  put_u32(out, (uint32_t)(value & UINT64_C(0xffffffff)));
  put_u32(out + 4, (uint32_t)((value >> 32) & UINT64_C(0xffffffff)));
}

/* Chain one video packet into the running hex digest: hash(prior-hex || fields || bytes). */
static void chain_video(char chain[T64H_SHA256_HEX_SIZE], const t64_video_packet_info *info,
                        const uint8_t *bytes, size_t length) {
  uint8_t buffer[256];
  char bytes_hex[T64H_SHA256_HEX_SIZE];
  size_t n = 0u;

  (void)memcpy(buffer, chain, 64u);
  n = 64u;
  put_u64(buffer + n, info->sequence);
  n += 8u;
  put_u32(buffer + n, info->width);
  n += 4u;
  put_u32(buffer + n, info->height);
  n += 4u;
  put_u32(buffer + n, info->stride_bytes);
  n += 4u;
  put_u32(buffer + n, info->output_encoding);
  n += 4u;
  put_u32(buffer + n, info->source_address);
  n += 4u;
  put_u32(buffer + n, info->source_format);
  n += 4u;
  put_u32(buffer + n, info->field);
  n += 4u;
  put_u32(buffer + n, info->parity);
  n += 4u;
  put_u64(buffer + n, info->start_tick);
  n += 8u;
  put_u64(buffer + n, info->end_tick);
  n += 8u;
  put_u64(buffer + n, info->packet_bytes);
  n += 8u;
  t64h_sha256_hex_of(bytes, length, bytes_hex);
  (void)memcpy(buffer + n, bytes_hex, 64u);
  n += 64u;
  t64h_sha256_hex_of(buffer, n, chain);
}

typedef struct {
  uint32_t stop_reason;
  uint64_t tick;
  char video_chain[T64H_SHA256_HEX_SIZE];
} call_record;

/* ---- the pump path ---------------------------------------------------------- */

typedef struct {
  uint64_t now_ns;
  uint64_t reads;
} probe_clock;

static uint64_t probe_clock_read(void *context) {
  probe_clock *clock = (probe_clock *)context;

  clock->reads++;
  return clock->now_ns;
}

typedef struct {
  char chain[T64H_SHA256_HEX_SIZE];
  uint64_t video_total;
} pump_state;

static int pump_video_sink(void *context, const t64_video_packet_info *info, const uint8_t *bytes,
                           size_t length) {
  pump_state *state = (pump_state *)context;

  chain_video(state->chain, info, bytes, length);
  state->video_total++;
  return 0;
}

static int run_pump_path(t64_machine *machine, call_record *records, uint64_t *steps_out) {
  static t64h_config config;
  probe_clock clock = {0u, 0u};
  pump_state state;
  t64h_pump pump;
  uint64_t n;

  (void)memset(&state, 0, sizeof state);
  (void)memset(state.chain, '0', 64u);
  (void)memset(&config, 0, sizeof config);
  config.machine = machine;
  config.clock = probe_clock_read;
  config.clock_context = &clock;
  config.sinks.context = &state;
  config.sinks.video = pump_video_sink;
  config.sinks.audio = NULL;
  config.sinks.text = NULL;
  config.video_buffer = pump_video_buffer;
  config.video_capacity = sizeof pump_video_buffer;
  config.audio_buffer = pump_audio_buffer;
  config.audio_capacity = sizeof pump_audio_buffer;
  config.text_buffer = pump_text_buffer;
  config.text_capacity = sizeof pump_text_buffer;
  if (t64h_pump_init(&pump, &config) != T64H_OK) {
    return 0;
  }
  for (n = 1u; n <= (uint64_t)PROBE_TARGETS; n++) {
    t64h_step_result result = {0u, 0u, T64_STATUS_OK, NULL};
    t64h_status status;
    call_record *record = &records[n - 1u];

    clock.now_ns = target_tick(n) * T64H_TICK_NS;
    status = t64h_pump_step(&pump, UINT64_MAX, &result);
    if (status != T64H_OK && status != T64H_TERMINAL) {
      (void)fprintf(stderr, "probe: pump step failed: %s\n", t64h_status_name(status));
      return 0;
    }
    record->stop_reason = result.stop_reason;
    record->tick = result.tick;
    (void)memcpy(record->video_chain, state.chain, sizeof record->video_chain);
  }
  *steps_out = (uint64_t)PROBE_TARGETS;
  /* One clock read at init plus one per pump step. The title persists (no terminal
   * stop), so every one of the 300 steps reads the clock: reads == steps + 1. */
  if (clock.reads != ((uint64_t)PROBE_TARGETS) + 1u) {
    (void)fprintf(stderr, "probe: clock reads=%llu, expected %u\n", (unsigned long long)clock.reads,
                  PROBE_TARGETS + 1u);
    return 0;
  }
  return 1;
}

/* ---- the direct path -------------------------------------------------------- */

typedef struct {
  uint64_t tick;
  uint32_t stop_reason;
  int terminal;
  char chain[T64H_SHA256_HEX_SIZE];
  uint64_t video_total;
} direct_state;

static int direct_drain_video(t64_machine *machine, direct_state *state, size_t *delivered) {
  for (;;) {
    t64_output_status ring = T64_OUTPUT_STATUS_INIT;
    t64_video_packet_info info = T64_VIDEO_PACKET_INFO_INIT;
    size_t copied = 0u;
    t64_status status;

    status = t64_machine_output_status(machine, &ring);
    if (status != T64_STATUS_OK) {
      return 0;
    }
    if (ring.video_queued == 0u) {
      return 1;
    }
    if (ring.video_next_bytes > (uint64_t)sizeof direct_video_buffer) {
      return 0;
    }
    status = t64_video_info(machine, &info);
    if (status != T64_STATUS_OK) {
      return 0;
    }
    status = t64_video_copy(machine, direct_video_buffer, sizeof direct_video_buffer, &copied);
    if (status != T64_STATUS_OK) {
      return 0;
    }
    chain_video(state->chain, &info, direct_video_buffer, copied);
    state->video_total++;
    (*delivered)++;
  }
}

static int direct_drain_audio(t64_machine *machine, size_t *delivered) {
  for (;;) {
    t64_output_status ring = T64_OUTPUT_STATUS_INIT;
    t64_audio_packet_info info = T64_AUDIO_PACKET_INFO_INIT;
    size_t copied = 0u;
    t64_status status;

    status = t64_machine_output_status(machine, &ring);
    if (status != T64_STATUS_OK) {
      return 0;
    }
    if (ring.audio_queued == 0u) {
      return 1;
    }
    if (ring.audio_next_bytes > (uint64_t)sizeof direct_audio_buffer) {
      return 0;
    }
    status = t64_audio_info(machine, &info);
    if (status != T64_STATUS_OK) {
      return 0;
    }
    status = t64_audio_copy(machine, direct_audio_buffer, sizeof direct_audio_buffer, &copied);
    if (status != T64_STATUS_OK) {
      return 0;
    }
    (*delivered)++;
  }
}

/* One ISViewer drain per pass, as the pump does: the pending prefix is a single buffer. */
static int direct_drain_text(t64_machine *machine, size_t *delivered) {
  t64_output_status ring = T64_OUTPUT_STATUS_INIT;
  t64_output_drain_result drained = T64_OUTPUT_DRAIN_RESULT_INIT;
  t64_status status;

  status = t64_machine_output_status(machine, &ring);
  if (status != T64_STATUS_OK) {
    return 0;
  }
  if (ring.text_pending_bytes == 0u) {
    return 1;
  }
  if (ring.text_pending_bytes > (uint64_t)sizeof direct_text_buffer) {
    return 0;
  }
  status = t64_machine_output_drain(machine, direct_text_buffer, sizeof direct_text_buffer,
                                    &drained);
  if (status != T64_STATUS_OK) {
    return 0;
  }
  if (drained.copied_bytes > 0u) {
    (*delivered)++;
  }
  return 1;
}

static int direct_drain_pass(t64_machine *machine, direct_state *state, size_t *delivered) {
  *delivered = 0u;
  if (!direct_drain_video(machine, state, delivered)) {
    return 0;
  }
  if (!direct_drain_audio(machine, delivered)) {
    return 0;
  }
  return direct_drain_text(machine, delivered);
}

/* Mirror of t64h_pump_step for one target: advance to the absolute target, drain on ring
 * backpressure, and treat a second no-move stop after a drain that delivered nothing as
 * the permanent stall (a typed error, never an infinite loop). */
static int direct_step(t64_machine *machine, uint64_t target, direct_state *state) {
  int armed = 0;

  for (;;) {
    t64_stop_result stop = T64_STOP_RESULT_INIT;
    uint64_t bound = target < state->tick ? state->tick : target;
    t64_status status;
    int moved;

    status = t64_machine_advance(
        machine, &(t64_stop_request)T64_STOP_REQUEST_INIT(T64_STOP_GUEST_TICK, bound), &stop);
    if (status != T64_STATUS_OK) {
      return 0;
    }
    moved = stop.tick > state->tick;
    state->tick = stop.tick;
    state->stop_reason = stop.reason;
    if (stop.reason == T64_STOP_REASON_GUEST_COMPLETION ||
        stop.reason == T64_STOP_REASON_CPU_UNSUPPORTED || stop.reason == T64_STOP_REASON_HALT) {
      state->terminal = 1;
    }
    if (stop.reason != T64_STOP_REASON_RESOURCE_LIMIT) {
      break;
    }
    if (moved) {
      armed = 0;
      continue;
    }
    {
      size_t delivered = 0u;

      if (!direct_drain_pass(machine, state, &delivered)) {
        return 0;
      }
      if (delivered > 0u) {
        armed = 0;
      } else if (armed) {
        return 0;
      } else {
        armed = 1;
      }
    }
  }
  {
    size_t delivered = 0u;

    return direct_drain_pass(machine, state, &delivered);
  }
}

static int run_direct_path(t64_machine *machine, call_record *records) {
  direct_state state;
  uint64_t n;

  (void)memset(&state, 0, sizeof state);
  (void)memset(state.chain, '0', 64u);
  for (n = 1u; n <= (uint64_t)PROBE_TARGETS; n++) {
    call_record *record = &records[n - 1u];

    if (!state.terminal && !direct_step(machine, target_tick(n), &state)) {
      (void)fprintf(stderr, "probe: direct step failed (stall or refused call)\n");
      return 0;
    }
    record->stop_reason = state.stop_reason;
    record->tick = state.tick;
    (void)memcpy(record->video_chain, state.chain, sizeof record->video_chain);
  }
  return 1;
}

/* ---- the run --------------------------------------------------------------- */

static uint8_t *read_rom(const char *path, size_t *length_out) {
  FILE *file = fopen(path, "rb");
  long size;
  uint8_t *bytes;

  if (file == NULL) {
    return NULL;
  }
  if (fseek(file, 0, SEEK_END) != 0 || (size = ftell(file)) <= 0 || (unsigned long)size > 64ul * 1024ul * 1024ul ||
      fseek(file, 0, SEEK_SET) != 0) {
    (void)fclose(file);
    return NULL;
  }
  bytes = (uint8_t *)malloc((size_t)size);
  if (bytes == NULL || fread(bytes, 1u, (size_t)size, file) != (size_t)size) {
    free(bytes);
    (void)fclose(file);
    return NULL;
  }
  (void)fclose(file);
  *length_out = (size_t)size;
  return bytes;
}

static int compare_paths(const call_record *pump_records, const call_record *direct_records,
                         const t64_machine *pump_machine, const t64_machine *direct_machine) {
  uint8_t pump_digest[T64_DIGEST_SIZE];
  uint8_t direct_digest[T64_DIGEST_SIZE];
  uint64_t n;

  for (n = 0u; n < (uint64_t)PROBE_TARGETS; n++) {
    if (pump_records[n].stop_reason != direct_records[n].stop_reason) {
      (void)printf("probe: pump-reuse FALLBACK stop_reason at target %llu\n",
                   (unsigned long long)(n + 1u));
      return 0;
    }
    if (pump_records[n].tick != direct_records[n].tick) {
      (void)printf("probe: pump-reuse FALLBACK tick at target %llu\n",
                   (unsigned long long)(n + 1u));
      return 0;
    }
    if (strcmp(pump_records[n].video_chain, direct_records[n].video_chain) != 0) {
      (void)printf("probe: pump-reuse FALLBACK video_chain at target %llu\n",
                   (unsigned long long)(n + 1u));
      return 0;
    }
  }
  if (t64_machine_digest(pump_machine, pump_digest) != T64_STATUS_OK ||
      t64_machine_digest(direct_machine, direct_digest) != T64_STATUS_OK) {
    (void)printf("probe: pump-reuse FALLBACK machine_digest unavailable\n");
    return 0;
  }
  if (memcmp(pump_digest, direct_digest, sizeof pump_digest) != 0) {
    (void)printf("probe: pump-reuse FALLBACK machine_digest\n");
    return 0;
  }
  (void)printf("probe: pump-reuse PASS\n");
  return 1;
}

int main(int argc, char **argv) {
  const char *rom_path = NULL;
  uint8_t *rom;
  size_t rom_length = 0u;
  t64_host_allocator allocator = (t64_host_allocator)T64H_DEFAULT_ALLOCATOR;
  t64_machine *pump_machine = NULL;
  t64_machine *direct_machine = NULL;
  char profile_id[T64_PROFILE_TEXT_CAPACITY];
  static call_record pump_records[PROBE_TARGETS];
  static call_record direct_records[PROBE_TARGETS];
  uint64_t steps = 0u;
  int i;

  for (i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--rom") == 0 && i + 1 < argc) {
      rom_path = argv[++i];
    } else {
      (void)fprintf(stderr, "usage: t64h_probe --rom PATH\n");
      return 2;
    }
  }
  if (rom_path == NULL) {
    (void)fprintf(stderr, "usage: t64h_probe --rom PATH\n");
    return 2;
  }
  rom = read_rom(rom_path, &rom_length);
  if (rom == NULL) {
    (void)fprintf(stderr, "probe: FAIL cannot read the fixture\n");
    return 1;
  }
  profile_id[0] = '\0';
  if (t64h_admit_content(&allocator, rom, rom_length, &pump_machine, profile_id) != T64_STATUS_OK ||
      pump_machine == NULL) {
    (void)fprintf(stderr, "probe: FAIL the first machine was not admitted\n");
    free(rom);
    return 1;
  }
  if (t64h_admit_content(&allocator, rom, rom_length, &direct_machine, profile_id) != T64_STATUS_OK ||
      direct_machine == NULL) {
    (void)fprintf(stderr, "probe: FAIL the second machine was not admitted\n");
    t64_machine_destroy(pump_machine);
    free(rom);
    return 1;
  }
  if (!run_pump_path(pump_machine, pump_records, &steps)) {
    (void)fprintf(stderr, "probe: FAIL the pump path did not run cleanly\n");
    t64_machine_destroy(pump_machine);
    t64_machine_destroy(direct_machine);
    free(rom);
    return 1;
  }
  if (steps != (uint64_t)PROBE_TARGETS) {
    (void)fprintf(stderr, "probe: FAIL the pump path ran %llu targets\n",
                  (unsigned long long)steps);
    t64_machine_destroy(pump_machine);
    t64_machine_destroy(direct_machine);
    free(rom);
    return 1;
  }
  if (!run_direct_path(direct_machine, direct_records)) {
    (void)fprintf(stderr, "probe: FAIL the direct path did not run cleanly\n");
    t64_machine_destroy(pump_machine);
    t64_machine_destroy(direct_machine);
    free(rom);
    return 1;
  }
  (void)printf("probe: targets=%u clock_reads=%u\n", PROBE_TARGETS, PROBE_TARGETS + 1u);
  (void)compare_paths(pump_records, direct_records, pump_machine, direct_machine);
  t64_machine_destroy(pump_machine);
  t64_machine_destroy(direct_machine);
  free(rom);
  return 0;
}
