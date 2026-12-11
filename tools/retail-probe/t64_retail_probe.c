/*
 * Local-only retail probe (Phase 22 plan 22-04). Reads one image from
 * standard input only -- never a path argument and never an environment path
 * -- admits it under the retail profile, and prints exactly one sanitized JSON
 * line. The output never carries a path, title, game code, content digest or
 * raw log.
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "t64_internal.h"
#include "t64_retail_boot_pins.h"
#include "t64_retail_probe_common.h"

/* The bounded read accepts at most T64_RETAIL_ROM_MAX_BYTES; one byte more is
 * the oversize observation. */
#define T64_RETAIL_PROBE_READ_LIMIT ((size_t)T64_RETAIL_ROM_MAX_BYTES + 1u)
#define T64_RETAIL_PROBE_LINE_CAPACITY 512u
#define T64_RETAIL_PROBE_MILESTONE_LINE_CAPACITY 1536u
/* Per-chunk drain buffer. One 64-tick chunk retires at most 64 instructions,
 * so this empties in one call and never overflows the 256-record ring. */
#define T64_RETAIL_PROBE_CHUNK_RECORDS 64u

#define T64_RETAIL_PROBE_EXIT_OK 0
#define T64_RETAIL_PROBE_EXIT_REFUSED 1
#define T64_RETAIL_PROBE_EXIT_USAGE 2

/* A video packet larger than this is a tool failure label, never a pass
 * (T-23-16/T-23-17): the probe never keeps a pixel byte and only records
 * metadata. */
#define T64_RETAIL_PROBE_VIDEO_CAPACITY (UINT64_C(4) * UINT64_C(1024) * UINT64_C(1024))

/* Buffer reused to dequeue and discard frame pixels; allocated to the first
 * packet's size and only grown if a later packet is larger. */
typedef struct {
  uint8_t *bytes;
  size_t capacity;
} milestone_video;

/* Enough room for the admission records plus a bounded run's observations
 * before the first retirement; a run that overflows this counts the excess as
 * a lost record rather than a pass. */
#define T64_RETAIL_PROBE_RECORD_CAPACITY (T64_TRACE_RECORD_CAPACITY * 4u)

typedef struct {
  t64_trace_record records[T64_RETAIL_PROBE_RECORD_CAPACITY];
  size_t count;
  uint64_t dropped;
} probe_trace;

/* Mirrors runner/t64_real.c exactly: raise a requested alignment below the
 * pointer size to sizeof(void *), then posix_memalign. */
static bool probe_allocate(void *context, size_t size, size_t alignment,
                           t64_host_storage *storage_out) {
  void *data = NULL;
  size_t host_alignment = alignment;

  (void)context;
  if (alignment < sizeof(void *)) {
    host_alignment = sizeof(void *);
  }
  if (storage_out == NULL || size == 0u || alignment == 0u ||
      posix_memalign(&data, host_alignment, size) != 0) {
    return false;
  }
  storage_out->data = data;
  storage_out->capacity = size;
  storage_out->alignment = host_alignment;
  return true;
}

static void probe_release(void *context, t64_host_storage storage) {
  (void)context;
  free(storage.data);
}

/* Reads standard input into one buffer capped at 64 MiB + 1 bytes. Returns 0
 * on success, -1 on an allocation or read error. */
static int read_stdin(uint8_t **bytes_out, size_t *length_out,
                      bool *oversize_out) {
  uint8_t *buffer;
  size_t total = 0u;

  if (bytes_out == NULL || length_out == NULL || oversize_out == NULL) {
    return -1;
  }
  buffer = (uint8_t *)malloc(T64_RETAIL_PROBE_READ_LIMIT);
  if (buffer == NULL) {
    return -1;
  }
  for (;;) {
    ssize_t count;

    if (total == T64_RETAIL_PROBE_READ_LIMIT) {
      break;
    }
    count = read(STDIN_FILENO, buffer + total,
                 T64_RETAIL_PROBE_READ_LIMIT - total);
    if (count < 0) {
      if (errno == EINTR) {
        continue;
      }
      free(buffer);
      return -1;
    }
    if (count == 0) {
      break;
    }
    total += (size_t)count;
  }
  *bytes_out = buffer;
  *length_out = total;
  *oversize_out = total == T64_RETAIL_PROBE_READ_LIMIT;
  return 0;
}

/* Emits the one JSON line. Returns 0 on success, -1 when the line would not
 * fit (a defect of this tool, never guest input). */
static int emit_line(const char *admission, const char *reason,
                     const char *cic_label, const char *region_label,
                     const t64_retail_run_outcome *run) {
  char line[T64_RETAIL_PROBE_LINE_CAPACITY];
  int length = t64_retail_format_json(
      line, sizeof line, T64_RETAIL_PROFILE_ID, admission, cic_label,
      region_label, reason, run, T64_RETAIL_GUEST_TICK_BOUND);

  if (length < 0) {
    return -1;
  }
  if (printf("%s\n", line) < 0) {
    return -1;
  }
  return 0;
}

/* Drains up to the whole queued trace into the accumulator. A queue larger
 * than the remaining room is recorded as a loss observation. */
static bool probe_drain(t64_machine *machine, probe_trace *trace) {
  size_t capacity;
  size_t count = 0u;
  uint64_t dropped = 0u;
  bool saturated = false;
  t64_status status;

  if (machine == NULL || trace == NULL) {
    return false;
  }
  if (trace->count >= (size_t)T64_RETAIL_PROBE_RECORD_CAPACITY) {
    trace->dropped++;
    return true;
  }
  capacity = (size_t)T64_RETAIL_PROBE_RECORD_CAPACITY - trace->count;
  status = t64_machine_trace_drain(
      machine, trace->records + trace->count,
      (uint32_t)sizeof(t64_trace_record), capacity, &count, &dropped,
      &saturated);
  (void)saturated;
  if (status != T64_STATUS_OK) {
    return false;
  }
  trace->count += count;
  trace->dropped += dropped;
  return true;
}

static bool trace_has_retirement(const probe_trace *trace) {
  size_t index;

  for (index = 0u; index < trace->count; index++) {
    if (trace->records[index].device == T64_TRACE_DEVICE_MACHINE &&
        trace->records[index].kind == T64_TRACE_KIND_CPU_RETIREMENT) {
      return true;
    }
  }
  return false;
}

static t64_retail_stop map_stop_reason(uint32_t reason) {
  switch (reason) {
    case T64_STOP_REASON_INSTRUCTION_COUNT:
      return T64_RETAIL_STOP_INSTRUCTION;
    case T64_STOP_REASON_BOUND:
      return T64_RETAIL_STOP_BOUND;
    case T64_STOP_REASON_CPU_UNSUPPORTED:
      return T64_RETAIL_STOP_CPU_UNSUPPORTED;
    case T64_STOP_REASON_HALT:
      return T64_RETAIL_STOP_HALT;
    default:
      return T64_RETAIL_STOP_NONE;
  }
}

static bool wall_deadline_reached(struct timespec start) {
  struct timespec now;
  int64_t milliseconds;

  if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
    return true;
  }
  milliseconds =
      ((int64_t)now.tv_sec - (int64_t)start.tv_sec) * INT64_C(1000) +
      ((int64_t)now.tv_nsec - (int64_t)start.tv_nsec) / INT64_C(1000000);
  return milliseconds >= (int64_t)T64_RETAIL_WALL_MS;
}

/* Milestone-mode wall guard: the plan's longer run gets its own bound. */
static bool milestone_wall_deadline_reached(struct timespec start) {
  struct timespec now;
  int64_t milliseconds;

  if (clock_gettime(CLOCK_MONOTONIC, &now) != 0) {
    return true;
  }
  milliseconds =
      ((int64_t)now.tv_sec - (int64_t)start.tv_sec) * INT64_C(1000) +
      ((int64_t)now.tv_nsec - (int64_t)start.tv_nsec) / INT64_C(1000000);
  return milliseconds >= (int64_t)T64_RETAIL_MILESTONE_WALL_MS;
}

static t64_retail_milestone_stop map_milestone_reason(uint32_t reason) {
  switch (reason) {
    case T64_STOP_REASON_BOUND:
    case T64_STOP_REASON_INSTRUCTION_COUNT:
    case T64_STOP_REASON_FRAME_EVENT_COUNT:
      return T64_RETAIL_MILESTONE_STOP_BOUND;
    case T64_STOP_REASON_HALT:
      return T64_RETAIL_MILESTONE_STOP_HALT;
    case T64_STOP_REASON_QUIESCENT:
      return T64_RETAIL_MILESTONE_STOP_QUIESCENT;
    case T64_STOP_REASON_RESOURCE_LIMIT:
      return T64_RETAIL_MILESTONE_STOP_RESOURCE_LIMIT;
    case T64_STOP_REASON_CPU_UNSUPPORTED:
      return T64_RETAIL_MILESTONE_STOP_CPU_UNSUPPORTED;
    case T64_STOP_REASON_GUEST_COMPLETION:
      return T64_RETAIL_MILESTONE_STOP_GUEST_COMPLETION;
    default:
      return T64_RETAIL_MILESTONE_STOP_NONE;
  }
}

/* Emits the milestone JSON line. Returns 0 on success, -1 on a defect. */
static int emit_milestone_line(const char *admission, const char *reason,
                               const char *cic_label, const char *region_label,
                               const t64_retail_milestone *milestone,
                               uint64_t bound) {
  char line[T64_RETAIL_PROBE_MILESTONE_LINE_CAPACITY];
  int length = t64_retail_milestone_format_json(
      line, sizeof line, T64_RETAIL_PROFILE_ID, admission, cic_label,
      region_label, reason, milestone, bound);

  if (length < 0) {
    return -1;
  }
  if (printf("%s\n", line) < 0) {
    return -1;
  }
  return 0;
}

/* Drains every queued record into the milestone observer. Returns false only
 * on a trace API failure. */
static bool milestone_drain(t64_machine *machine,
                            t64_retail_milestone *milestone) {
  t64_trace_record records[T64_RETAIL_PROBE_CHUNK_RECORDS];

  for (;;) {
    size_t count = 0u;
    uint64_t dropped = 0u;
    bool saturated = false;
    size_t index;
    t64_status status = t64_machine_trace_drain(
        machine, records, (uint32_t)sizeof(t64_trace_record),
        (size_t)T64_RETAIL_PROBE_CHUNK_RECORDS, &count, &dropped, &saturated);

    (void)saturated;
    if (status != T64_STATUS_OK) {
      return false;
    }
    for (index = 0u; index < count; index++) {
      t64_retail_milestone_observe(milestone, &records[index]);
    }
    milestone->dropped += dropped;
    if (count < (size_t)T64_RETAIL_PROBE_CHUNK_RECORDS) {
      return true;
    }
  }
}

/* Drains every queued video packet, records its metadata and discards its
 * bytes. A full ring must never hold guest time, so this runs after every
 * chunk. Returns false only on an API or allocation failure; a packet beyond
 * the cap sets *oversize and ends the drain as a labeled tool failure. */
static bool milestone_video_drain(t64_machine *machine,
                                  t64_retail_milestone *milestone,
                                  milestone_video *video, bool *oversize) {
  for (;;) {
    t64_video_packet_info info = T64_VIDEO_PACKET_INFO_INIT;
    size_t required = 0u;
    size_t copied = 0u;
    t64_status status = t64_video_info(machine, &info);

    if (status == T64_STATUS_NOT_READY) {
      return true; /* the ring is empty */
    }
    if (status != T64_STATUS_OK) {
      return false;
    }
    /* Record metadata first, then query the byte size and dequeue into the
     * reusable discard buffer. No pixel byte is retained past the copy. */
    t64_retail_milestone_observe_frame(milestone, &info);
    status = t64_video_copy(machine, NULL, 0u, &required);
    if (status != T64_STATUS_OK && status != T64_STATUS_BUFFER_TOO_SMALL) {
      return false;
    }
    if ((uint64_t)required > T64_RETAIL_PROBE_VIDEO_CAPACITY) {
      *oversize = true;
      return true;
    }
    if (required > video->capacity) {
      uint8_t *grown = NULL;

      if (required != 0u) {
        grown = (uint8_t *)malloc(required);
        if (grown == NULL) {
          return false;
        }
      }
      free(video->bytes);
      video->bytes = grown;
      video->capacity = required;
    }
    status = t64_video_copy(machine, video->bytes, video->capacity, &copied);
    if (status != T64_STATUS_OK) {
      return false;
    }
  }
}

/* Drains every queued audio packet and discards its bytes. The AI sample
 * event waits for host capacity once the two-packet ring is full, so a full
 * ring would hold guest time exactly like the video ring. Returns false only
 * on an API or allocation failure. */
static bool milestone_audio_drain(t64_machine *machine) {
  for (;;) {
    t64_audio_packet_info info = T64_AUDIO_PACKET_INFO_INIT;
    size_t required = 0u;
    size_t copied = 0u;
    size_t capacity;
    uint8_t *bytes;
    t64_status status = t64_audio_info(machine, &info);

    if (status == T64_STATUS_NOT_READY) {
      return true; /* the ring is empty */
    }
    if (status != T64_STATUS_OK) {
      return false;
    }
    status = t64_audio_copy(machine, NULL, 0u, &required);
    if (status != T64_STATUS_OK && status != T64_STATUS_BUFFER_TOO_SMALL) {
      return false;
    }
    capacity = required == 0u ? 1u : required;
    bytes = (uint8_t *)malloc(capacity);
    if (bytes == NULL) {
      return false;
    }
    status = t64_audio_copy(machine, bytes, capacity, &copied);
    free(bytes);
    if (status != T64_STATUS_OK) {
      return false;
    }
  }
}

static bool parse_bound(const char *text, uint64_t *out) {  char *end = NULL;
  unsigned long long value;

  if (text == NULL || *text == '\0' || out == NULL) {
    return false;
  }
  errno = 0;
  value = strtoull(text, &end, 10);
  if (errno != 0 || end == text || *end != '\0' ||
      value < 1ull || value > (unsigned long long)T64_RETAIL_MILESTONE_BOUND_MAX) {
    return false;
  }
  *out = (uint64_t)value;
  return true;
}

/* Runs the chunked milestone loop on an admitted machine and emits the one
 * sanitized line. A stall, bound or wall stop ends the run with exit 0: only
 * usage and a tool failure exit 2. */
static int run_milestone_mode(t64_machine *machine,
                              const t64_retail_metadata *metadata,
                              uint64_t bound) {
  t64_retail_milestone milestone;
  milestone_video video = {NULL, 0u};
  struct timespec start;
  uint64_t target = T64_RETAIL_MILESTONE_CHUNK_TICKS;
  bool failed = false;
  bool video_oversize = false;

  t64_retail_milestone_init(&milestone);
  /* The machine is admitted here, so the prepared seed inputs are available.
   * They are reported as named software inputs, never hardware measurements. */
  milestone.seed_present = true;
  milestone.seed_s6 = machine->boot.seed_s6_entropy;
  milestone.seed_s7 = machine->boot.seed_s7_boot_info_version;
  /* The completion target is the admitted image header's boot address, never a
   * fixed pin: a coincidental retirement at some other PC is not completion. */
  milestone.boot_entry_known = true;
  milestone.boot_entry = machine->boot.boot_entry_pc;
  if (clock_gettime(CLOCK_MONOTONIC, &start) != 0 ||
      !milestone_drain(machine, &milestone) ||
      !milestone_audio_drain(machine) ||
      !milestone_video_drain(machine, &milestone, &video, &video_oversize)) {
    free(video.bytes);
    (void)fprintf(stderr, "t64-retail-probe: milestone setup failed\n");
    return T64_RETAIL_PROBE_EXIT_USAGE;
  }
  for (;;) {
    t64_stop_request request =
        T64_STOP_REQUEST_INIT(T64_STOP_GUEST_TICK, target);
    t64_stop_result result = T64_STOP_RESULT_INIT;
    t64_status advance_status;

    if (milestone_wall_deadline_reached(start)) {
      milestone.stop = T64_RETAIL_MILESTONE_STOP_WALL;
      break;
    }
    advance_status = t64_machine_advance(machine, &request, &result);
    if (advance_status == T64_STATUS_BUS_DEVICE_REFUSED) {
      /* An admitted image whose advance stopped on a refused MMIO access is a
       * readable stall, not a tool failure: drain the refusal record and end
       * the run with exit 0. The wrapper treats stop "device_refused" as
       * FAIL, so this still never reports a milestone. */
      if (!milestone_drain(machine, &milestone) ||
          !milestone_audio_drain(machine) ||
          !milestone_video_drain(machine, &milestone, &video,
                                 &video_oversize)) {
        failed = true;
        break;
      }
      milestone.stop = video_oversize
                           ? T64_RETAIL_MILESTONE_STOP_VIDEO_OVERSIZE
                           : T64_RETAIL_MILESTONE_STOP_DEVICE_REFUSED;
      break;
    }
    /* Drain the trace and the video ring after every chunk: a full video ring
     * holds the field event and stops guest time (T-23-16). */
    if (advance_status != T64_STATUS_OK ||
        !milestone_drain(machine, &milestone) ||
        !milestone_audio_drain(machine) ||
        !milestone_video_drain(machine, &milestone, &video, &video_oversize)) {
      failed = true;
      break;
    }
    if (video_oversize) {
      milestone.stop = T64_RETAIL_MILESTONE_STOP_VIDEO_OVERSIZE;
      break;
    }
    if (milestone.frames > 0u) {
      /* A frame is the first visual evidence after completion: stop at the
       * first drained packet and let the label decide first_frame vs
       * ipl3_complete. A run that reaches completion with no frame keeps
       * looking until the bound, so a fixed-but-stalled run is never a pass. */
      milestone.stop = map_milestone_reason(result.reason);
      break;
    }
    if (result.reason != T64_STOP_REASON_BOUND) {
      milestone.stop = map_milestone_reason(result.reason);
      break;
    }
    if (result.tick >= bound) {
      milestone.stop = T64_RETAIL_MILESTONE_STOP_BOUND;
      break;
    }
    target = result.tick + T64_RETAIL_MILESTONE_CHUNK_TICKS;
  }
  free(video.bytes);
  if (failed) {
    (void)fprintf(stderr, "t64-retail-probe: milestone run failed\n");
    return T64_RETAIL_PROBE_EXIT_USAGE;
  }
  {
    t64_cpu_stop_detail detail = T64_CPU_STOP_DETAIL_INIT;

    if (t64_machine_cpu_stop_detail(machine, &detail) == T64_STATUS_OK) {
      milestone.stop_detail_present = true;
      milestone.stop_retired = detail.retired_instructions;
      milestone.stop_pc = detail.pc;
      milestone.stop_opcode = detail.opcode;
    }
  }
  /* Surface the RDP's own refusal fields: the probe includes t64_internal.h,
   * so a refused command is named by reason and opcode field, not a raw log. */
  milestone.rdp_present = true;
  milestone.rdp_refusal_reason = machine->rdp.refusal_reason;
  milestone.rdp_last_opcode_field = machine->rdp.last_opcode_field;
  /* A dropped trace record with no observed boot is a loss, never a pass. */
  t64_retail_milestone_finalize(&milestone);
  return emit_milestone_line("ok", "none", metadata->cic_label,
                             metadata->region_label, &milestone, bound) == 0
             ? T64_RETAIL_PROBE_EXIT_OK
             : T64_RETAIL_PROBE_EXIT_USAGE;
}

int main(int argc, char **argv) {
  uint8_t *bytes = NULL;
  size_t length = 0u;
  bool oversize = false;
  t64_retail_metadata metadata;
  t64_retail_rom_class classification;
  t64_retail_refusal refusal = T64_RETAIL_REFUSAL_NONE;
  t64_retail_run_outcome run;
  probe_trace trace;
  t64_retail_stop stop = T64_RETAIL_STOP_NONE;
  struct timespec start;
  uint64_t target = UINT64_C(1);
  bool run_failed = false;
  const t64_profile_descriptor *profile = NULL;
  t64_machine *machine = NULL;
  t64_host_allocator allocator =
      T64_HOST_ALLOCATOR_INIT(probe_allocate, probe_release, NULL);
  t64_status status;
  int exit_code = T64_RETAIL_PROBE_EXIT_USAGE;
  bool milestone_mode = false;
  bool bound_seen = false;
  uint64_t bound = T64_RETAIL_MILESTONE_TICK_BOUND;
  int argi;

  (void)memset(&metadata, 0, sizeof metadata);
  (void)memset(&run, 0, sizeof run);

  /* The image always arrives on standard input; the only arguments are the
   * Phase 23 milestone mode and its optional bound override. */
  for (argi = 1; argi < argc; argi++) {
    if (strcmp(argv[argi], "--milestone") == 0) {
      milestone_mode = true;
    } else if (strcmp(argv[argi], "--bound") == 0) {
      if (bound_seen || argi + 1 >= argc ||
          !parse_bound(argv[argi + 1], &bound)) {
        (void)fprintf(stderr,
                      "t64-retail-probe: usage: [--milestone [--bound N]]\n");
        return T64_RETAIL_PROBE_EXIT_USAGE;
      }
      bound_seen = true;
      argi++;
    } else {
      (void)fprintf(stderr, "t64-retail-probe: no arguments; pipe an image\n");
      return T64_RETAIL_PROBE_EXIT_USAGE;
    }
  }
  if (bound_seen && !milestone_mode) {
    (void)fprintf(stderr,
                  "t64-retail-probe: usage: [--milestone [--bound N]]\n");
    return T64_RETAIL_PROBE_EXIT_USAGE;
  }
  if (read_stdin(&bytes, &length, &oversize) != 0) {
    (void)fprintf(stderr, "t64-retail-probe: cannot read standard input\n");
    return T64_RETAIL_PROBE_EXIT_USAGE;
  }
  if (oversize) {
    if (milestone_mode) {
      t64_retail_milestone empty;

      t64_retail_milestone_init(&empty);
      exit_code =
          emit_milestone_line("oversize", "oversize", NULL, NULL, &empty,
                              bound) == 0
              ? T64_RETAIL_PROBE_EXIT_REFUSED
              : T64_RETAIL_PROBE_EXIT_USAGE;
    } else {
      exit_code = emit_line("oversize", "oversize", NULL, NULL, &run) == 0
                      ? T64_RETAIL_PROBE_EXIT_REFUSED
                      : T64_RETAIL_PROBE_EXIT_USAGE;
    }
    free(bytes);
    return exit_code;
  }
  if (length == 0u) {
    (void)fprintf(stderr, "t64-retail-probe: empty standard input\n");
    free(bytes);
    return T64_RETAIL_PROBE_EXIT_USAGE;
  }

  classification = t64_rom_retail_classify(bytes, length, &metadata, &refusal);
  if (classification != T64_RETAIL_ROM_OK) {
    if (milestone_mode) {
      t64_retail_milestone empty;

      t64_retail_milestone_init(&empty);
      exit_code = emit_milestone_line("invalid_rom",
                                      t64_retail_refusal_label(refusal),
                                      metadata.cic_label, metadata.region_label,
                                      &empty, bound) == 0
                      ? T64_RETAIL_PROBE_EXIT_REFUSED
                      : T64_RETAIL_PROBE_EXIT_USAGE;
    } else {
      exit_code = emit_line("invalid_rom", t64_retail_refusal_label(refusal),
                            metadata.cic_label, metadata.region_label, &run) == 0
                      ? T64_RETAIL_PROBE_EXIT_REFUSED
                      : T64_RETAIL_PROBE_EXIT_USAGE;
    }
    free(bytes);
    return exit_code;
  }

  if (t64_profile_lookup(T64_RETAIL_PROFILE_ID, &profile) != T64_STATUS_OK ||
      profile == NULL) {
    (void)fprintf(stderr, "t64-retail-probe: retail profile unavailable\n");
    free(bytes);
    return T64_RETAIL_PROBE_EXIT_USAGE;
  }
  status = t64_machine_create(
      &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(&allocator,
                                                              profile),
      &machine);
  if (status != T64_STATUS_OK || machine == NULL) {
    (void)fprintf(stderr, "t64-retail-probe: machine creation failed\n");
    free(bytes);
    return T64_RETAIL_PROBE_EXIT_USAGE;
  }
  status = t64_machine_trace_set_enabled(machine, true);
  if (status != T64_STATUS_OK) {
    (void)fprintf(stderr, "t64-retail-probe: trace setup failed\n");
    t64_machine_destroy(machine);
    free(bytes);
    return T64_RETAIL_PROBE_EXIT_USAGE;
  }
  status = t64_machine_admit_rom(machine, bytes, length);
  if (status != T64_STATUS_OK) {
    if (milestone_mode) {
      t64_retail_milestone empty;

      t64_retail_milestone_init(&empty);
      exit_code = emit_milestone_line("invalid_rom",
                                      t64_retail_refusal_label(refusal),
                                      metadata.cic_label, metadata.region_label,
                                      &empty, bound) == 0
                      ? T64_RETAIL_PROBE_EXIT_REFUSED
                      : T64_RETAIL_PROBE_EXIT_USAGE;
    } else {
      exit_code = emit_line("invalid_rom", t64_retail_refusal_label(refusal),
                            metadata.cic_label, metadata.region_label, &run) == 0
                      ? T64_RETAIL_PROBE_EXIT_REFUSED
                      : T64_RETAIL_PROBE_EXIT_USAGE;
    }
    t64_machine_destroy(machine);
    free(bytes);
    return exit_code;
  }

  if (milestone_mode) {
    exit_code = run_milestone_mode(machine, &metadata, bound);
    t64_machine_destroy(machine);
    free(bytes);
    return exit_code;
  }

  /* Drain the admission records once and retain the first CPU_ENTRY value;
   * the shared decoder reads it back from the accumulated trace. */
  (void)memset(&trace, 0, sizeof trace);
  if (!probe_drain(machine, &trace) ||
      clock_gettime(CLOCK_MONOTONIC, &start) != 0) {
    (void)fprintf(stderr, "t64-retail-probe: trace or clock setup failed\n");
    t64_machine_destroy(machine);
    free(bytes);
    return T64_RETAIL_PROBE_EXIT_USAGE;
  }

  /* The first CPU event is at tick 1 (instruction issue interval one), so a
   * one-tick step makes "stop at the first retirement" literal. */
  for (;;) {
    t64_stop_request request =
        T64_STOP_REQUEST_INIT(T64_STOP_GUEST_TICK, target);
    t64_stop_result result = T64_STOP_RESULT_INIT;
    t64_status advance_status;

    if (wall_deadline_reached(start)) {
      stop = T64_RETAIL_STOP_WALL;
      break;
    }
    advance_status = t64_machine_advance(machine, &request, &result);
    if (advance_status != T64_STATUS_OK || !probe_drain(machine, &trace)) {
      run_failed = true;
      break;
    }
    if (trace_has_retirement(&trace)) {
      stop = T64_RETAIL_STOP_INSTRUCTION;
      break;
    }
    if (result.reason != T64_STOP_REASON_BOUND) {
      stop = map_stop_reason(result.reason);
      break;
    }
    if (result.tick >= T64_RETAIL_GUEST_TICK_BOUND) {
      stop = T64_RETAIL_STOP_BOUND;
      break;
    }
    target = result.tick + UINT64_C(1);
  }
  if (run_failed) {
    (void)fprintf(stderr, "t64-retail-probe: bounded run failed\n");
    t64_machine_destroy(machine);
    free(bytes);
    return T64_RETAIL_PROBE_EXIT_USAGE;
  }
  if (!t64_retail_decode_run(trace.records, trace.count, stop, trace.dropped,
                             &run)) {
    (void)fprintf(stderr, "t64-retail-probe: trace decode failed\n");
    t64_machine_destroy(machine);
    free(bytes);
    return T64_RETAIL_PROBE_EXIT_USAGE;
  }
  /* An admitted image, including one whose bounded run stalls before its first
   * retirement, was not refused: the reason stays "none". */
  exit_code = emit_line("ok", "none", metadata.cic_label, metadata.region_label,
                        &run) == 0
                  ? t64_retail_exit_code(&run)
                  : T64_RETAIL_PROBE_EXIT_USAGE;
  t64_machine_destroy(machine);
  free(bytes);
  return exit_code;
}
