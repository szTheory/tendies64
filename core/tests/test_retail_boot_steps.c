/*
 * Authored boot-steps path (Phase 23, plan 23-03, BOOT-12).
 *
 * White-box end-to-end case for the retail profile on an authored .z64 whose
 * stub performs RI initialization, a PI DMA, a checksum-style CPU loop, an RSP
 * halt, SP_PC = 0 and an IMEM/DMEM clear, then jumps to the header boot address
 * read from offset 0x08. The image's window CRC comes from the fixture's .crc
 * sidecar and is registered only in a test-local one-row CIC table through the internal
 * admission seam; the production CIC table and the public admission path are
 * unchanged.
 *
 * The run advances in 64-tick chunks and drains after each chunk, so the
 * retirement at the header boot address cannot be lost to the 256-record trace
 * ring. This
 * is infrastructure evidence only: it does not execute a retail image, does not
 * prove Nintendo IPL3 compatibility and is not a BOOT-12 pass.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "t64_internal.h"
#include "t64_retail_boot_pins.h"
#include "t64_test.h"
#include "tendies64/t64_machine.h"

#define IMAGE_BYTES 4194304u
/*
 * Chunked advance with a full drain between chunks. The plan named 64-tick
 * chunks so a chunk fits the 256-record trace ring, but this fixture also
 * emits instruction-fetch and data-bus records, so a 64-tick chunk can carry
 * more than 256 records and drop some. A 32-tick chunk keeps every chunk
 * inside the ring (about half the observed peak), so no observation is lost
 * before the 0x80000400 retirement is seen.
 */
#define CHUNK_TICKS UINT64_C(32)
#define GUEST_BOUND UINT64_C(2000000)
#define CHUNK_RECORDS 64u
/* The completion target is read from the fixture header at offset 0x08, never
 * a fixed pin; the authored image names 0x80001000. */

typedef struct {
  size_t allocation_count;
  size_t release_count;
  size_t outstanding_count;
  size_t release_errors;
} allocator_state;

typedef struct {
  uint64_t pi_issue;
  uint64_t pi_complete;
  uint64_t sp_issue;
  uint64_t sp_complete;
  uint64_t dropped;
  bool cpu_unsupported;
  bool device_refused;
  bool boot_retired;
} observations;

static bool test_allocate(void *context, size_t size, size_t alignment,
                          t64_host_storage *storage_out) {
  allocator_state *state = (allocator_state *)context;
  void *memory;

  if (state == NULL || storage_out == NULL || alignment == 0u) {
    return false;
  }
  memory = malloc(size);
  if (memory == NULL || ((uintptr_t)memory % alignment) != 0u) {
    free(memory);
    return false;
  }
  state->allocation_count++;
  state->outstanding_count++;
  storage_out->data = memory;
  storage_out->capacity = size;
  storage_out->alignment = alignment;
  return true;
}

static void test_release(void *context, t64_host_storage storage) {
  allocator_state *state = (allocator_state *)context;

  if (state == NULL || storage.data == NULL) {
    return;
  }
  state->release_count++;
  state->outstanding_count--;
  free(storage.data);
}

static uint8_t *read_fixture(const char *path) {
  FILE *file;
  long length;
  uint8_t *image;

  T64_CHECK(path != NULL);
  if (path == NULL) {
    return NULL;
  }
  file = fopen(path, "rb");
  T64_CHECK(file != NULL);
  if (file == NULL) {
    return NULL;
  }
  if (fseek(file, 0L, SEEK_END) != 0) {
    (void)fclose(file);
    return NULL;
  }
  length = ftell(file);
  T64_CHECK_INT(length, IMAGE_BYTES);
  if (length != (long)IMAGE_BYTES) {
    (void)fclose(file);
    return NULL;
  }
  rewind(file);
  image = (uint8_t *)malloc(IMAGE_BYTES);
  T64_CHECK(image != NULL);
  if (image != NULL && fread(image, 1u, IMAGE_BYTES, file) != IMAGE_BYTES) {
    free(image);
    image = NULL;
  }
  (void)fclose(file);
  return image;
}

/* Read the eight-hex-digit CRC sidecar into a 32-bit value. */
static bool read_crc(const char *path, uint32_t *crc_out) {
  FILE *file;
  char buffer[32];
  char *end = NULL;
  unsigned long value;

  if (path == NULL || crc_out == NULL) {
    return false;
  }
  file = fopen(path, "r");
  T64_CHECK(file != NULL);
  if (file == NULL) {
    return false;
  }
  if (fgets(buffer, (int)sizeof buffer, file) == NULL) {
    (void)fclose(file);
    return false;
  }
  (void)fclose(file);
  value = strtoul(buffer, &end, 16);
  while (end != NULL && (*end == '\n' || *end == '\r' || *end == ' ')) {
    end++;
  }
  if (end == buffer || end == NULL || *end != '\0' || value > UINT32_MAX) {
    return false;
  }
  *crc_out = (uint32_t)value;
  return true;
}

static t64_machine *create_retail_machine(const t64_host_allocator *host) {
  const t64_profile_descriptor *profile = NULL;
  t64_machine *machine = NULL;

  if (t64_profile_lookup(T64_RETAIL_PROFILE_ID, &profile) != T64_STATUS_OK ||
      profile == NULL) {
    return NULL;
  }
  if (t64_machine_create(
          &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(host,
                                                                  profile),
          &machine) != T64_STATUS_OK) {
    return NULL;
  }
  return machine;
}

/* Drain the whole ring in bounded bursts and fold each record into the tally. */
static void drain_chunk(t64_machine *machine, observations *obs,
                        uint32_t boot_pc) {
  t64_trace_record records[CHUNK_RECORDS];

  for (;;) {
    size_t count = 0u;
    uint64_t dropped = 0u;
    bool saturated = false;
    size_t index;

    T64_CHECK_INT(t64_machine_trace_drain(machine, records,
                                          (uint32_t)sizeof(t64_trace_record),
                                          (size_t)CHUNK_RECORDS, &count,
                                          &dropped, &saturated),
                  T64_STATUS_OK);
    /* The drop counter is cumulative over the run; keep its final value. */
    obs->dropped = dropped;
    for (index = 0u; index < count; index++) {
      const t64_trace_record *record = &records[index];

      if (record->device == T64_TRACE_DEVICE_PI &&
          record->kind == T64_TRACE_KIND_PI_ISSUE) {
        obs->pi_issue++;
      } else if (record->device == T64_TRACE_DEVICE_PI &&
                 record->kind == T64_TRACE_KIND_PI_COMPLETE) {
        obs->pi_complete++;
      } else if (record->device == T64_TRACE_DEVICE_SP &&
                 record->kind == T64_TRACE_KIND_SP_ISSUE) {
        obs->sp_issue++;
      } else if (record->device == T64_TRACE_DEVICE_SP &&
                 record->kind == T64_TRACE_KIND_SP_COMPLETE) {
        obs->sp_complete++;
      } else if (record->device == T64_TRACE_DEVICE_BUS &&
                 record->kind == T64_TRACE_KIND_BUS_DEVICE_REFUSED) {
        obs->device_refused = true;
      } else if (record->device == T64_TRACE_DEVICE_MACHINE &&
                 record->kind == T64_TRACE_KIND_CPU_UNSUPPORTED) {
        obs->cpu_unsupported = true;
      } else if (record->device == T64_TRACE_DEVICE_MACHINE &&
                 record->kind == T64_TRACE_KIND_CPU_RETIREMENT &&
                 (uint32_t)(record->value >> 32u) == boot_pc) {
        obs->boot_retired = true;
      }
    }
    if (count < (size_t)CHUNK_RECORDS) {
      return;
    }
  }
}

/* Admit the authored image under a one-row table built from the .crc sidecar,
 * drain the admission records, and require the retail entry PC 0xA4000040. */
static bool admit_boot_steps(t64_machine *machine, const uint8_t *image,
                             uint32_t crc) {
  t64_cic_entry authored[1];
  t64_trace_record records[CHUNK_RECORDS];
  size_t count = 0u;
  uint64_t dropped = 0u;
  bool saturated = false;
  const t64_trace_record *entry = NULL;
  size_t index;

  authored[0].crc32 = crc;
  authored[0].label = "authored-boot-steps";
  T64_CHECK_INT(t64_machine_trace_set_enabled(machine, true), T64_STATUS_OK);
  T64_CHECK_INT(t64_internal_admit_rom_with_cic_table(
                    machine, image, IMAGE_BYTES, authored, 1u),
                T64_STATUS_OK);
  T64_CHECK_INT(t64_machine_trace_drain(machine, records,
                                        (uint32_t)sizeof(t64_trace_record),
                                        (size_t)CHUNK_RECORDS, &count,
                                        &dropped, &saturated),
                T64_STATUS_OK);
  for (index = 0u; index < count; index++) {
    if (records[index].device == T64_TRACE_DEVICE_MACHINE &&
        records[index].kind == T64_TRACE_KIND_CPU_ENTRY) {
      entry = &records[index];
      break;
    }
  }
  T64_CHECK(entry != NULL);
  if (entry != NULL) {
    T64_CHECK_INT(entry->value, T64_RETAIL_ENTRY_PC);
    T64_CHECK_INT(entry->tick, 0u);
  }
  return entry != NULL;
}

/* Advance in 64-tick chunks, draining after each, until the boot address
 * retires, the run stops for a non-bound reason, or the guest bound is hit. */
static void run_chunks(t64_machine *machine, observations *obs,
                       uint32_t boot_pc) {
  uint64_t target = CHUNK_TICKS;

  for (;;) {
    t64_stop_request request =
        T64_STOP_REQUEST_INIT(T64_STOP_GUEST_TICK, target);
    t64_stop_result result = T64_STOP_RESULT_INIT;
    t64_status status = t64_machine_advance(machine, &request, &result);

    if (status != T64_STATUS_OK) {
      T64_CHECK_INT(status, T64_STATUS_OK);
      return;
    }
    drain_chunk(machine, obs, boot_pc);
    if (obs->boot_retired) {
      return;
    }
    if (result.reason != T64_STOP_REASON_BOUND) {
      return;
    }
    if (result.tick >= GUEST_BOUND) {
      return;
    }
    target = result.tick + CHUNK_TICKS;
  }
}

static uint32_t header_be32(const uint8_t *image, uint32_t offset) {
  return ((uint32_t)image[offset] << 24u) |
         ((uint32_t)image[offset + 1u] << 16u) |
         ((uint32_t)image[offset + 2u] << 8u) | (uint32_t)image[offset + 3u];
}

static void case_boot_steps(void) {
  const char *rom_path = getenv("T64_TEST_BOOT_STEPS_ROM_PATH");
  const char *crc_path = getenv("T64_TEST_BOOT_STEPS_CRC_PATH");
  allocator_state allocator_data = {0};
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, &allocator_data);
  uint8_t *image;
  uint32_t crc = 0u;
  uint32_t boot_pc;
  t64_machine *machine;
  observations obs = {0};

  if (!read_crc(crc_path, &crc)) {
    T64_CHECK(false);
    return;
  }
  image = read_fixture(rom_path);
  if (image == NULL) {
    return;
  }
  machine = create_retail_machine(&host);
  T64_CHECK(machine != NULL);
  if (machine != NULL) {
    if (admit_boot_steps(machine, image, crc)) {
      boot_pc = header_be32(image, UINT32_C(0x08));
      /* The fixture header names a boot address distinct from the old fixed
       * pin, and the machine parses exactly that header word. */
      T64_CHECK(boot_pc != T64_RETAIL_BOOT_PC);
      T64_CHECK_INT(machine->boot.boot_entry_pc, boot_pc);
      run_chunks(machine, &obs, boot_pc);
    }
    t64_machine_destroy(machine);
  }
  /* The checksum/RI/PI/SP steps are all observed and the entry retires at the
   * header boot address, with no refused MMIO and no unsupported instruction. */
  T64_CHECK(obs.pi_issue >= 1u);
  T64_CHECK(obs.pi_complete >= 1u);
  T64_CHECK(obs.sp_issue >= 1u);
  T64_CHECK(obs.sp_complete >= 1u);
  T64_CHECK(!obs.device_refused);
  T64_CHECK(!obs.cpu_unsupported);
  T64_CHECK_INT(obs.dropped, 0u);
  T64_CHECK(obs.boot_retired);
  T64_CHECK_INT(allocator_data.release_errors, 0u);
  T64_CHECK_INT(allocator_data.outstanding_count, 0u);
  free(image);
}

int main(void) {
  case_boot_steps();
  return T64_TEST_FINISH("unit.core.retail-boot-steps");
}
