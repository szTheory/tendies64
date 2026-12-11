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
static int emit_line(const char *admission, const char *cic_label,
                     const char *region_label,
                     const t64_retail_run_outcome *run) {
  char line[T64_RETAIL_PROBE_LINE_CAPACITY];
  int length = t64_retail_format_json(
      line, sizeof line, T64_RETAIL_PROFILE_ID, admission, cic_label,
      region_label, run, T64_RETAIL_GUEST_TICK_BOUND);

  if (length < 0) {
    return -1;
  }
  if (printf("%s\n", line) < 0) {
    return -1;
  }
  return 0;
}

int main(int argc, char **argv) {
  uint8_t *bytes = NULL;
  size_t length = 0u;
  bool oversize = false;
  t64_retail_metadata metadata;
  t64_retail_rom_class classification;
  t64_retail_run_outcome run;
  const t64_profile_descriptor *profile = NULL;
  t64_machine *machine = NULL;
  t64_host_allocator allocator;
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
    exit_code = emit_line("oversize", NULL, NULL, &run) == 0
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

  classification = t64_rom_retail_classify(bytes, length, &metadata);
  if (classification != T64_RETAIL_ROM_OK) {
    exit_code = emit_line("invalid_rom", metadata.cic_label,
                          metadata.region_label, &run) == 0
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
  allocator = (t64_host_allocator)T64_HOST_ALLOCATOR_INIT(
      probe_allocate, probe_release, NULL);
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
    exit_code = emit_line("invalid_rom", metadata.cic_label,
                          metadata.region_label, &run) == 0
                    ? T64_RETAIL_PROBE_EXIT_REFUSED
                    : T64_RETAIL_PROBE_EXIT_USAGE;
    t64_machine_destroy(machine);
    free(bytes);
    return exit_code;
  }

  /* Task 2 replaces this transitional observation with the bounded first-
   * instruction run. No retirement has been observed here, so the outcome is
   * never a pass. */
  exit_code = emit_line("ok", metadata.cic_label, metadata.region_label, &run) ==
                      0
                  ? T64_RETAIL_PROBE_EXIT_REFUSED
                  : T64_RETAIL_PROBE_EXIT_USAGE;
  t64_machine_destroy(machine);
  free(bytes);
  return exit_code;
}
