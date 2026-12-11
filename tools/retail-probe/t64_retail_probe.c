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

#define T64_RETAIL_PROBE_EXIT_OK 0
#define T64_RETAIL_PROBE_EXIT_REFUSED 1
#define T64_RETAIL_PROBE_EXIT_USAGE 2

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

  (void)argv;
  (void)memset(&metadata, 0, sizeof metadata);
  (void)memset(&run, 0, sizeof run);

  /* No argument is accepted: the image arrives on standard input only. */
  if (argc != 1) {
    (void)fprintf(stderr, "t64-retail-probe: no arguments; pipe an image\n");
    return T64_RETAIL_PROBE_EXIT_USAGE;
  }
  if (read_stdin(&bytes, &length, &oversize) != 0) {
    (void)fprintf(stderr, "t64-retail-probe: cannot read standard input\n");
    return T64_RETAIL_PROBE_EXIT_USAGE;
  }
  if (oversize) {
    exit_code = emit_line("oversize", "oversize", NULL, NULL, &run) == 0
                    ? T64_RETAIL_PROBE_EXIT_REFUSED
                    : T64_RETAIL_PROBE_EXIT_USAGE;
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
    exit_code = emit_line("invalid_rom", t64_retail_refusal_label(refusal),
                          metadata.cic_label, metadata.region_label, &run) == 0
                    ? T64_RETAIL_PROBE_EXIT_REFUSED
                    : T64_RETAIL_PROBE_EXIT_USAGE;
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
    exit_code = emit_line("invalid_rom", t64_retail_refusal_label(refusal),
                          metadata.cic_label, metadata.region_label, &run) == 0
                    ? T64_RETAIL_PROBE_EXIT_REFUSED
                    : T64_RETAIL_PROBE_EXIT_USAGE;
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
