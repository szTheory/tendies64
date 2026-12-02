/*
 * AI start interrupt on the v1.3 family (Phase 14, plan 14-01, AUD-05).
 *
 * Expected ticks and register values are copied from docs/spec/audio-start-interrupt-cases.md, which was
 * committed (and its commit recorded in docs/evidence/phase13-bases.txt) before the first run of this file.
 * Labels follow that document: R1 and R2 are "cited (secondary)" (R2 is the interpretation for the idle
 * case), R3 adds the vendor header revision 1.21, R4 is the unchanged Phase 8 rule, and E1 to E4 are
 * "software policy, unqualified against hardware". None of the numbers is recorded emulator output.
 *
 * Timing (restated in the document from docs/spec/audio-interface.md): DACRATE 131, BITRATE 1; from a fresh
 * interval the sample offsets after a start are 170, 339, 509, 678, 848, 1017, 1187, 1356 ticks. Every case
 * advances a freshly admitted machine to tick 1000 with the CPU in a spin loop, then writes registers.
 *
 * Cases: idle-start, enable-after-queue, queued-behind-active, refused-write, completion-to-idle,
 * pause-resume, ack-keeps-others, legacy-unchanged. --list-cases prints them.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "t64_internal.h"
#include "t64_test.h"

#define FAMILY_ID "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k"
#define FAMILY_BASE_ID "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3"
#define FAMILY_E4K_ID "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-e4k"
#define FAMILY_E16K_ID "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-e16k"
#define LEGACY_AI_V1_ID \
  "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-filter-v9-ai-v1"
#define LEGACY_SI_V2_ID "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k"

#define AI_DRAM_ADDR UINT32_C(0x04500000)
#define AI_LEN UINT32_C(0x04500004)
#define AI_CONTROL UINT32_C(0x04500008)
#define AI_STATUS UINT32_C(0x0450000c)
#define AI_DACRATE UINT32_C(0x04500010)
#define AI_BITRATE UINT32_C(0x04500014)
#define MI_INTR UINT32_C(0x04300008)
#define MI_AI UINT32_C(0x04)
#define MI_DP UINT32_C(0x20)
#define STATUS_BUSY UINT32_C(0x40000000)
#define STATUS_FULL UINT32_C(0x80000000)
#define IPL3_ASSET_BYTES 4096u

/* Document constants (docs/spec/audio-start-interrupt-cases.md). */
#define CASE_DACRATE 131u
#define CASE_BITRATE 1u
#define START_TICK UINT64_C(1000)
#define BUFFER_A UINT32_C(0x100)
#define BUFFER_B UINT32_C(0x110)
#define BUFFER_C UINT32_C(0x120)

typedef struct {
  t64_ai_state ai;
  uint32_t mi_pending;
  t64_event events[T64_EVENT_QUEUE_CAPACITY];
  size_t queue_count;
  size_t queue_head;
  uint64_t next_sequence;
} snapshot;

static uint8_t ipl3_asset[IPL3_ASSET_BYTES];

static bool test_allocate(void *context, size_t size, size_t alignment,
                          t64_host_storage *storage_out) {
  void *memory;

  (void)context;
  if (storage_out == NULL || size == 0u || alignment == 0u) return false;
  memory = malloc(size);
  if (memory == NULL || (uintptr_t)memory % alignment != 0u) {
    free(memory);
    return false;
  }
  storage_out->data = memory;
  storage_out->capacity = size;
  storage_out->alignment = alignment;
  return true;
}

static void test_release(void *context, t64_host_storage storage) {
  (void)context;
  free(storage.data);
}

static const t64_host_allocator allocator =
    T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, NULL);

static bool read_openipl3_asset(void) {
  const char *path = getenv("T64_TEST_IPL3_PATH");
  FILE *file;
  size_t length;
  int extra;
  int read_error;
  int close_error;

  if (path == NULL || path[0] == '\0') return false;
  file = fopen(path, "rb");
  if (file == NULL) return false;
  length = fread(ipl3_asset, 1u, IPL3_ASSET_BYTES, file);
  extra = fgetc(file);
  read_error = ferror(file);
  close_error = fclose(file);
  return read_error == 0 && close_error == 0 &&
         length == IPL3_ASSET_BYTES && extra == EOF;
}

static bool advance_to(t64_machine *machine, uint64_t tick) {
  t64_stop_request request = T64_STOP_REQUEST_INIT(T64_STOP_GUEST_TICK, tick);
  t64_stop_result result = T64_STOP_RESULT_INIT;
  t64_status status = t64_machine_advance(machine, &request, &result);

  T64_CHECK_INT(status, T64_STATUS_OK);
  T64_CHECK_INT(result.reason, T64_STOP_REASON_BOUND);
  T64_CHECK_INT(result.tick, tick);
  return status == T64_STATUS_OK && result.reason == T64_STOP_REASON_BOUND &&
         result.tick == tick && machine->tick == tick;
}

/* Common setup of the document: admitted machine, spin loop at RAM 0x1000 (j 0x80001000; nop), advance to
 * tick 1000 with MI pending 0 (setup precondition). */
static t64_machine *create_at_start(const char *profile_id) {
  const t64_profile_descriptor *profile = NULL;
  t64_machine *machine = NULL;

  if (t64_profile_lookup(profile_id, &profile) != T64_STATUS_OK ||
      profile == NULL ||
      t64_machine_create(
          &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(&allocator,
                                                                 profile),
          &machine) != T64_STATUS_OK ||
      machine == NULL) {
    fprintf(stderr, "setup: create failed for %s\n", profile_id);
    T64_CHECK(false);
    return NULL;
  }
  if (!read_openipl3_asset() ||
      t64_machine_admit_rom(machine, ipl3_asset, IPL3_ASSET_BYTES) !=
          T64_STATUS_OK) {
    fprintf(stderr, "setup: admission failed for %s\n", profile_id);
    T64_CHECK(false);
    t64_machine_destroy(machine);
    return NULL;
  }
  machine->ram[UINT32_C(0x1000)] = 0x08u;
  machine->ram[UINT32_C(0x1001)] = 0x00u;
  machine->ram[UINT32_C(0x1002)] = 0x04u;
  machine->ram[UINT32_C(0x1003)] = 0x00u;
  (void)memset(machine->ram + UINT32_C(0x1004), 0, 4u);
  machine->cpu.pc = UINT32_C(0x80001000);
  machine->cpu.pc_full = t64_cpu_canonical_address(machine->cpu.pc);
  if (!advance_to(machine, START_TICK) || machine->mi_pending != 0u ||
      !t64_has_ai_device(machine) ||
      machine->profile.rdram_bytes != UINT32_C(0x400000)) {
    fprintf(stderr, "setup: precondition failed for %s\n", profile_id);
    T64_CHECK(false);
    t64_machine_destroy(machine);
    return NULL;
  }
  return machine;
}

static bool write_ok(t64_machine *machine, uint32_t address, uint32_t value) {
  t64_status status = t64_machine_bus_write(machine, address, 4u, value);

  T64_CHECK_INT(status, T64_STATUS_OK);
  return status == T64_STATUS_OK;
}

static bool set_rates(t64_machine *machine) {
  return write_ok(machine, AI_DACRATE, CASE_DACRATE) &&
         write_ok(machine, AI_BITRATE, CASE_BITRATE);
}

static uint32_t read_reg(t64_machine *machine, uint32_t address) {
  uint32_t value = UINT32_C(0xdeadbeef);

  T64_CHECK_INT(t64_machine_bus_read(machine, address, 4u, &value),
                T64_STATUS_OK);
  return value;
}

static uint32_t ai_pending(const t64_machine *machine) {
  return machine->mi_pending & MI_AI;
}

static bool next_sample_tick(const t64_machine *machine, uint64_t *tick_out) {
  size_t offset;

  for (offset = 0u; offset < machine->queue_count; offset++) {
    const t64_event *event =
        &machine->events[(machine->queue_head + offset) %
                         T64_EVENT_QUEUE_CAPACITY];
    if (event->device == T64_AI_DEVICE && event->kind == T64_AI_EVENT_SAMPLE &&
        event->token == machine->ai.event_token) {
      *tick_out = event->tick;
      return true;
    }
  }
  return false;
}

static bool has_sample_event(const t64_machine *machine) {
  uint64_t ignored;

  return next_sample_tick(machine, &ignored);
}

static void check_next_sample(const t64_machine *machine, uint64_t expected) {
  uint64_t tick = UINT64_MAX;

  T64_CHECK(next_sample_tick(machine, &tick));
  T64_CHECK_INT(tick, expected);
}

static void take_snapshot(const t64_machine *machine, snapshot *out) {
  (void)memset(out, 0, sizeof *out);
  (void)memcpy(&out->ai, &machine->ai, sizeof out->ai);
  out->mi_pending = machine->mi_pending;
  (void)memcpy(out->events, machine->events, sizeof out->events);
  out->queue_count = machine->queue_count;
  out->queue_head = machine->queue_head;
  out->next_sequence = machine->next_sequence;
}

static void check_unchanged(const t64_machine *machine,
                            const snapshot *before) {
  T64_CHECK(memcmp(&machine->ai, &before->ai, sizeof before->ai) == 0);
  T64_CHECK_INT(machine->mi_pending, before->mi_pending);
  T64_CHECK(memcmp(machine->events, before->events, sizeof before->events) ==
            0);
  T64_CHECK_INT(machine->queue_count, before->queue_count);
  T64_CHECK_INT(machine->queue_head, before->queue_head);
  T64_CHECK_INT(machine->next_sequence, before->next_sequence);
}

/* A write the document expects to be refused (or a no-op): status as given, nothing changes. */
static void check_write_leaves_state(t64_machine *machine, uint32_t address,
                                     uint32_t value, t64_status expected) {
  snapshot before;

  take_snapshot(machine, &before);
  T64_CHECK_INT(t64_machine_bus_write(machine, address, 4u, value), expected);
  check_unchanged(machine, &before);
}

/* R2 on one id: the length write at tick 1000 sets MI AI pending, first sample at 1170. */
static void idle_start_raise(const char *profile_id, bool full_checks) {
  t64_machine *machine = create_at_start(profile_id);

  if (machine == NULL) return;
  if (set_rates(machine) && write_ok(machine, AI_CONTROL, 1u) &&
      write_ok(machine, AI_DRAM_ADDR, BUFFER_A)) {
    T64_CHECK_INT(ai_pending(machine), 0u);
    T64_CHECK(!has_sample_event(machine)); /* E3 */
    if (write_ok(machine, AI_LEN, 16u)) {
      T64_CHECK_INT(machine->tick, START_TICK);
      T64_CHECK_INT(ai_pending(machine), MI_AI); /* R2 */
      T64_CHECK_INT(read_reg(machine, MI_INTR) & MI_AI, MI_AI);
      check_next_sample(machine, UINT64_C(1170));
      if (full_checks) {
        T64_CHECK_INT(read_reg(machine, AI_STATUS), STATUS_BUSY);
        T64_CHECK_INT(read_reg(machine, AI_LEN), 16u);
        if (advance_to(machine, UINT64_C(1170))) {
          T64_CHECK_INT(read_reg(machine, AI_LEN), 12u);
        }
      }
    }
  }
  t64_machine_destroy(machine);
}

static void case_idle_start(void) {
  idle_start_raise(FAMILY_ID, true);
  idle_start_raise(FAMILY_BASE_ID, false);
  idle_start_raise(FAMILY_E4K_ID, false);
  idle_start_raise(FAMILY_E16K_ID, false);
}

/* E1 then R1: queued while disabled (no raise); the enable at 1100 raises; first sample at 1270. */
static void case_enable_after_queue(void) {
  t64_machine *machine = create_at_start(FAMILY_ID);

  if (machine == NULL) return;
  if (set_rates(machine) && write_ok(machine, AI_DRAM_ADDR, BUFFER_A) &&
      write_ok(machine, AI_LEN, 16u)) {
    T64_CHECK_INT(ai_pending(machine), 0u);
    T64_CHECK(!has_sample_event(machine));
    if (advance_to(machine, UINT64_C(1100))) {
      T64_CHECK_INT(ai_pending(machine), 0u);
      if (write_ok(machine, AI_CONTROL, 1u)) {
        T64_CHECK_INT(machine->tick, UINT64_C(1100));
        T64_CHECK_INT(ai_pending(machine), MI_AI);
        check_next_sample(machine, UINT64_C(1270));
      }
    }
  }
  t64_machine_destroy(machine);
}

/* R2, then no raise for a queued descriptor, R3 at the promotion (1678), B from 1848 to 2356. */
static void case_queued_behind_active(void) {
  t64_machine *machine = create_at_start(FAMILY_ID);
  static const uint64_t a_ticks[3] = {1170u, 1339u, 1509u};
  static const uint64_t b_ticks[3] = {1848u, 2017u, 2187u};
  size_t i;

  if (machine == NULL) return;
  if (!set_rates(machine) || !write_ok(machine, AI_CONTROL, 1u) ||
      !write_ok(machine, AI_DRAM_ADDR, BUFFER_A) ||
      !write_ok(machine, AI_LEN, 16u)) {
    t64_machine_destroy(machine);
    return;
  }
  T64_CHECK_INT(ai_pending(machine), MI_AI);
  (void)write_ok(machine, AI_STATUS, 0u);
  T64_CHECK_INT(ai_pending(machine), 0u);
  if (write_ok(machine, AI_DRAM_ADDR, BUFFER_B) &&
      write_ok(machine, AI_LEN, 16u)) {
    T64_CHECK_INT(ai_pending(machine), 0u);
    T64_CHECK_INT(read_reg(machine, AI_STATUS), STATUS_BUSY | STATUS_FULL);
  }
  for (i = 0u; i < 3u; i++) {
    if (!advance_to(machine, a_ticks[i])) break;
    T64_CHECK_INT(ai_pending(machine), 0u);
  }
  if (advance_to(machine, UINT64_C(1678))) {
    T64_CHECK_INT(machine->ai.descriptor_count, 1u);
    T64_CHECK_INT(ai_pending(machine), MI_AI);
    T64_CHECK_INT(read_reg(machine, AI_STATUS), STATUS_BUSY);
    check_next_sample(machine, UINT64_C(1848));
    (void)write_ok(machine, AI_STATUS, 0u);
    T64_CHECK_INT(ai_pending(machine), 0u);
  }
  for (i = 0u; i < 3u; i++) {
    if (!advance_to(machine, b_ticks[i])) break;
    T64_CHECK_INT(ai_pending(machine), 0u);
  }
  if (advance_to(machine, UINT64_C(2356))) {
    T64_CHECK_INT(machine->ai.descriptor_count, 0u);
    T64_CHECK_INT(ai_pending(machine), 0u);
    T64_CHECK_INT(read_reg(machine, AI_STATUS), 0u);
  }
  t64_machine_destroy(machine);
}

static void case_refused_write(void) {
  t64_machine *first = create_at_start(FAMILY_ID);
  t64_machine *second;

  /* Machine 1: BITRATE keeps its reset value 0, not a valid pair; the submission is refused. */
  if (first != NULL) {
    if (write_ok(first, AI_CONTROL, 1u) &&
        write_ok(first, AI_DRAM_ADDR, BUFFER_A)) {
      check_write_leaves_state(first, AI_LEN, 16u,
                               T64_STATUS_BUS_DEVICE_REFUSED);
      T64_CHECK(first->ai.address_staged);
      T64_CHECK_INT(ai_pending(first), 0u);
    }
    t64_machine_destroy(first);
  }

  second = create_at_start(FAMILY_ID);
  if (second == NULL) return;
  if (!set_rates(second) || !write_ok(second, AI_CONTROL, 1u)) {
    t64_machine_destroy(second);
    return;
  }
  /* No staged address. */
  check_write_leaves_state(second, AI_LEN, 16u, T64_STATUS_BUS_DEVICE_REFUSED);
  /* 0x3ffff8 + 16 = 0x400008 > 0x400000: not wholly within RDRAM. */
  if (write_ok(second, AI_DRAM_ADDR, UINT32_C(0x3ffff8))) {
    check_write_leaves_state(second, AI_LEN, 16u,
                             T64_STATUS_BUS_DEVICE_REFUSED);
    T64_CHECK(second->ai.address_staged);
    T64_CHECK_INT(second->ai.staged_address, UINT32_C(0x3ffff8));
  }
  /* E2: effective length zero is an accepted no-op. */
  check_write_leaves_state(second, AI_LEN, 0u, T64_STATUS_OK);
  check_write_leaves_state(second, AI_LEN, 7u, T64_STATUS_OK);
  check_write_leaves_state(second, AI_LEN, UINT32_C(0x00040000),
                           T64_STATUS_OK);
  T64_CHECK(second->ai.address_staged);
  T64_CHECK_INT(second->ai.staged_address, UINT32_C(0x3ffff8));
  T64_CHECK_INT(ai_pending(second), 0u);
  /* Queue full. */
  if (write_ok(second, AI_DRAM_ADDR, BUFFER_A) &&
      write_ok(second, AI_LEN, 8u)) {
    T64_CHECK_INT(ai_pending(second), MI_AI); /* R2 */
    (void)write_ok(second, AI_STATUS, 0u);
    T64_CHECK_INT(ai_pending(second), 0u);
    if (write_ok(second, AI_DRAM_ADDR, BUFFER_B) &&
        write_ok(second, AI_LEN, 8u)) {
      T64_CHECK_INT(ai_pending(second), 0u);
      if (write_ok(second, AI_DRAM_ADDR, BUFFER_C)) {
        check_write_leaves_state(second, AI_LEN, 8u, T64_STATUS_QUEUE_FULL);
        T64_CHECK_INT(ai_pending(second), 0u);
        T64_CHECK(second->ai.address_staged);
        T64_CHECK_INT(second->ai.staged_address, BUFFER_C);
      }
    }
  }
  t64_machine_destroy(second);
}

/* R2, acknowledge, then a single descriptor completes into idle at 1339 without a raise. */
static void case_completion_to_idle(void) {
  t64_machine *machine = create_at_start(FAMILY_ID);

  if (machine == NULL) return;
  if (set_rates(machine) && write_ok(machine, AI_CONTROL, 1u) &&
      write_ok(machine, AI_DRAM_ADDR, BUFFER_A) &&
      write_ok(machine, AI_LEN, 8u)) {
    T64_CHECK_INT(ai_pending(machine), MI_AI);
    (void)write_ok(machine, AI_STATUS, 0u);
    T64_CHECK_INT(ai_pending(machine), 0u);
    if (advance_to(machine, UINT64_C(1170))) {
      T64_CHECK_INT(ai_pending(machine), 0u);
    }
    if (advance_to(machine, UINT64_C(1339))) {
      T64_CHECK_INT(machine->ai.descriptor_count, 0u);
      T64_CHECK_INT(ai_pending(machine), 0u);
      T64_CHECK_INT(read_reg(machine, AI_STATUS), 0u);
      T64_CHECK(!has_sample_event(machine));
    }
  }
  t64_machine_destroy(machine);
}

/* Pause at 1200 (139 ticks remain), resume at 1250 without a raise, next sample at 1389. */
static void case_pause_resume(void) {
  t64_machine *machine = create_at_start(FAMILY_ID);

  if (machine == NULL) return;
  if (set_rates(machine) && write_ok(machine, AI_CONTROL, 1u) &&
      write_ok(machine, AI_DRAM_ADDR, BUFFER_A) &&
      write_ok(machine, AI_LEN, 16u)) {
    T64_CHECK_INT(ai_pending(machine), MI_AI);
    (void)write_ok(machine, AI_STATUS, 0u);
    T64_CHECK_INT(ai_pending(machine), 0u);
    if (advance_to(machine, UINT64_C(1170))) {
      T64_CHECK_INT(read_reg(machine, AI_LEN), 12u);
    }
    if (advance_to(machine, UINT64_C(1200)) &&
        write_ok(machine, AI_CONTROL, 0u)) {
      T64_CHECK(!has_sample_event(machine));
      T64_CHECK_INT(machine->ai.paused_remaining_ticks, UINT64_C(139));
      T64_CHECK_INT(ai_pending(machine), 0u);
    }
    if (advance_to(machine, UINT64_C(1250)) &&
        write_ok(machine, AI_CONTROL, 1u)) {
      T64_CHECK_INT(ai_pending(machine), 0u);
      check_next_sample(machine, UINT64_C(1389));
    }
    if (advance_to(machine, UINT64_C(1389))) {
      T64_CHECK_INT(read_reg(machine, AI_LEN), 8u);
      T64_CHECK_INT(ai_pending(machine), 0u);
    }
  }
  t64_machine_destroy(machine);
}

/* E4: DP pending stays through the AI acknowledge. */
static void case_ack_keeps_others(void) {
  t64_machine *machine = create_at_start(FAMILY_ID);

  if (machine == NULL) return;
  t64_mi_set_pending(machine, MI_DP);
  T64_CHECK_INT(machine->mi_pending, MI_DP);
  if (set_rates(machine) && write_ok(machine, AI_CONTROL, 1u) &&
      write_ok(machine, AI_DRAM_ADDR, BUFFER_A) &&
      write_ok(machine, AI_LEN, 16u)) {
    T64_CHECK_INT(machine->mi_pending, MI_DP | MI_AI);
    (void)write_ok(machine, AI_STATUS, 0u);
    T64_CHECK_INT(machine->mi_pending, MI_DP);
    T64_CHECK_INT(read_reg(machine, MI_INTR), MI_DP);
    (void)write_ok(machine, AI_STATUS, 0u);
    T64_CHECK_INT(machine->mi_pending, MI_DP);
  }
  t64_machine_destroy(machine);
}

/* R4 on one earlier id: no raise at an idle start or at an enable; the falling edge at 1678. */
static void legacy_unchanged_on(const char *profile_id) {
  t64_machine *machine = create_at_start(profile_id);
  static const uint64_t a_ticks[3] = {1170u, 1339u, 1509u};
  size_t i;

  if (machine != NULL) {
    if (set_rates(machine) && write_ok(machine, AI_CONTROL, 1u) &&
        write_ok(machine, AI_DRAM_ADDR, BUFFER_A) &&
        write_ok(machine, AI_LEN, 16u)) {
      T64_CHECK_INT(ai_pending(machine), 0u);
      if (write_ok(machine, AI_DRAM_ADDR, BUFFER_B) &&
          write_ok(machine, AI_LEN, 16u)) {
        T64_CHECK_INT(ai_pending(machine), 0u);
      }
      for (i = 0u; i < 3u; i++) {
        if (!advance_to(machine, a_ticks[i])) break;
        T64_CHECK_INT(ai_pending(machine), 0u);
      }
      if (advance_to(machine, UINT64_C(1678))) {
        T64_CHECK_INT(machine->ai.descriptor_count, 1u);
        T64_CHECK_INT(ai_pending(machine), MI_AI);
        check_next_sample(machine, UINT64_C(1848));
      }
    }
    t64_machine_destroy(machine);
  }

  machine = create_at_start(profile_id);
  if (machine == NULL) return;
  if (set_rates(machine) && write_ok(machine, AI_DRAM_ADDR, BUFFER_A) &&
      write_ok(machine, AI_LEN, 16u)) {
    T64_CHECK_INT(ai_pending(machine), 0u);
    if (advance_to(machine, UINT64_C(1100)) &&
        write_ok(machine, AI_CONTROL, 1u)) {
      T64_CHECK_INT(ai_pending(machine), 0u);
      check_next_sample(machine, UINT64_C(1270));
    }
  }
  t64_machine_destroy(machine);
}

static void case_legacy_unchanged(void) {
  legacy_unchanged_on(LEGACY_AI_V1_ID);
  legacy_unchanged_on(LEGACY_SI_V2_ID);
}

static const struct {
  const char *name;
  void (*run)(void);
} cases[] = {
    {"idle-start", case_idle_start},
    {"enable-after-queue", case_enable_after_queue},
    {"queued-behind-active", case_queued_behind_active},
    {"refused-write", case_refused_write},
    {"completion-to-idle", case_completion_to_idle},
    {"pause-resume", case_pause_resume},
    {"ack-keeps-others", case_ack_keeps_others},
    {"legacy-unchanged", case_legacy_unchanged},
};

int main(int argc, char **argv) {
  size_t i;

  if (argc == 2 && strcmp(argv[1], "--list-cases") == 0) {
    for (i = 0u; i < sizeof cases / sizeof cases[0]; i++) {
      puts(cases[i].name);
    }
    return 0;
  }
  if (argc != 3 || strcmp(argv[1], "--case") != 0) {
    fputs("usage: test_ai_start_interrupt --list-cases | --case NAME\n",
          stderr);
    return 2;
  }
  for (i = 0u; i < sizeof cases / sizeof cases[0]; i++) {
    if (strcmp(argv[2], cases[i].name) == 0) {
      cases[i].run();
      return T64_TEST_FINISH(argv[2]);
    }
  }
  fprintf(stderr, "unknown case %s\n", argv[2]);
  return 2;
}
