/*
 * Device-refused bus access trace (Phase 23, plan 23-02, BOOT-12).
 *
 * White-box test of the observer-only T64_TRACE_KIND_BUS_DEVICE_REFUSED
 * record. A retained retail-profile machine admits an authored synthetic image
 * through the internal CIC-table seam (same fixture shape as
 * test_retail_boot.c), enables tracing, and drives two refusals that do not
 * depend on the pre-23-05 DPC latch predicate:
 *
 *   - a DPC START write whose low three bits are non-zero (0x00000004), which
 *     t64_rdp_write_register refuses for every descriptor and every latch
 *     policy; and
 *   - a PI read-length write (0x04600008) under a profile with no SRAM save,
 *     which the PI register model refuses for every save profile the retail
 *     tuple can take.
 *
 * The plan 23-05 parity change widens the latch predicate for descriptor 15;
 * neither case consults it, so this test must keep passing after that change.
 * No retail ROM, title, path or hash is involved; the image is authored here.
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
#define IPL3_WINDOW_OFFSET 0x40u
#define IPL3_WINDOW_BYTES 0xfc0u
#define FIRST_OPCODE UINT32_C(0x24080001) /* ADDIU t0, zero, 1 */

#define DP_START_ADDRESS UINT32_C(0x04100000)
#define DP_START_REFUSED_VALUE UINT32_C(0x00000004)
#define PI_READ_LENGTH_ADDRESS UINT32_C(0x04600008)
#define PI_READ_LENGTH_VALUE UINT32_C(0x00000010)
#define RDRAM_ACCEPTED_ADDRESS UINT32_C(0x00000100)

typedef struct {
  size_t allocation_count;
  size_t release_count;
  size_t outstanding_count;
  size_t release_errors;
} allocator_state;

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

/* The authored 4 MiB .z64 image from test_retail_boot.c: canonical magic, Boot
 * Address 0x80000400, a US game code and an authored IPL3 stub whose first
 * word is an ADDIU. */
static void fill_authored_image(uint8_t *image, size_t length,
                                uint32_t first_word) {
  size_t i;

  (void)memset(image, 0, length);
  image[0] = 0x80u;
  image[1] = 0x37u;
  image[2] = 0x12u;
  image[3] = 0x40u;
  image[0x08u] = 0x80u;
  image[0x09u] = 0x00u;
  image[0x0au] = 0x04u;
  image[0x0bu] = 0x00u;
  for (i = 0u; i < 20u; i++) {
    image[0x20u + i] = (uint8_t)' ';
  }
  image[0x3bu] = (uint8_t)'N';
  image[0x3cu] = (uint8_t)'S';
  image[0x3du] = (uint8_t)'M';
  image[0x3eu] = (uint8_t)'E';
  image[0x3fu] = 0u;
  image[IPL3_WINDOW_OFFSET] = (uint8_t)(first_word >> 24u);
  image[IPL3_WINDOW_OFFSET + 1u] = (uint8_t)(first_word >> 16u);
  image[IPL3_WINDOW_OFFSET + 2u] = (uint8_t)(first_word >> 8u);
  image[IPL3_WINDOW_OFFSET + 3u] = (uint8_t)first_word;
}

/* Independent bit-by-bit CRC-32 reference (reflected, 0xEDB88320). */
static uint32_t reference_crc32(const uint8_t *bytes, size_t length) {
  uint32_t crc = UINT32_C(0xffffffff);
  size_t index;
  unsigned bit;

  for (index = 0u; index < length; index++) {
    crc ^= (uint32_t)bytes[index];
    for (bit = 0u; bit < 8u; bit++) {
      if ((crc & 1u) != 0u) {
        crc = (crc >> 1u) ^ UINT32_C(0xedb88320);
      } else {
        crc >>= 1u;
      }
    }
  }
  return ~crc;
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

static size_t drain_all(t64_machine *machine, t64_trace_record *records,
                        size_t capacity) {
  size_t count = 0u;
  uint64_t dropped = 0u;
  bool saturated = false;

  T64_CHECK_INT(t64_machine_trace_drain(machine, records,
                                        (uint32_t)sizeof(t64_trace_record),
                                        capacity, &count, &dropped, &saturated),
                T64_STATUS_OK);
  T64_CHECK_INT(dropped, 0u);
  T64_CHECK(!saturated);
  return count;
}

/* Count the BUS-device records of the given kind and return the first. */
static const t64_trace_record *first_bus_of_kind(const t64_trace_record *records,
                                                 size_t count, uint32_t kind,
                                                 size_t *matches_out) {
  const t64_trace_record *first = NULL;
  size_t index;
  size_t matches = 0u;

  for (index = 0u; index < count; index++) {
    if (records[index].device == T64_TRACE_DEVICE_BUS &&
        records[index].kind == kind) {
      if (first == NULL) {
        first = &records[index];
      }
      matches++;
    }
  }
  if (matches_out != NULL) {
    *matches_out = matches;
  }
  return first;
}

static void check_packed_refusal(const t64_trace_record *record,
                                 uint32_t address, uint32_t width,
                                 t64_bus_region region) {
  T64_CHECK(record != NULL);
  if (record == NULL) {
    return;
  }
  T64_CHECK_INT((uint32_t)(record->value >> 32u), address);
  T64_CHECK_INT((uint32_t)((record->value >> 24u) & UINT64_C(0xff)), region);
  T64_CHECK_INT((uint32_t)((record->value >> 8u) & UINT64_C(0xff)), width);
  T64_CHECK_INT((uint32_t)(record->value & UINT64_C(0xff)),
                T64_STATUS_BUS_DEVICE_REFUSED);
}

/* Admit the authored fixture, enable tracing and return the created machine.
 * The admission records are drained so each case observes only its own
 * access. */
static t64_machine *prepare_admitted_machine(const t64_host_allocator *host,
                                             const uint8_t *image) {
  t64_cic_entry authored[1];
  t64_trace_record records[T64_TRACE_RECORD_CAPACITY];
  t64_machine *machine = create_retail_machine(host);

  T64_CHECK(machine != NULL);
  if (machine == NULL) {
    return NULL;
  }
  authored[0].crc32 =
      reference_crc32(image + IPL3_WINDOW_OFFSET, IPL3_WINDOW_BYTES);
  authored[0].label = "authored";
  T64_CHECK_INT(t64_machine_trace_set_enabled(machine, true), T64_STATUS_OK);
  T64_CHECK_INT(t64_internal_admit_rom_with_cic_table(
                    machine, image, IMAGE_BYTES, authored, 1u),
                T64_STATUS_OK);
  (void)drain_all(machine, records, T64_TRACE_RECORD_CAPACITY);
  return machine;
}

static void case_dpc_start_refused(void) {
  allocator_state allocator_data = {0};
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, &allocator_data);
  uint8_t *image = (uint8_t *)malloc(IMAGE_BYTES);
  t64_machine *machine;
  t64_trace_record records[T64_TRACE_RECORD_CAPACITY];
  size_t count;
  size_t matches = 0u;
  const t64_trace_record *refusal;

  T64_CHECK(image != NULL);
  if (image == NULL) {
    return;
  }
  fill_authored_image(image, IMAGE_BYTES, FIRST_OPCODE);
  machine = prepare_admitted_machine(&host, image);
  if (machine != NULL) {
    T64_CHECK_INT(t64_machine_bus_write(machine, DP_START_ADDRESS, 4u,
                                        DP_START_REFUSED_VALUE),
                  T64_STATUS_BUS_DEVICE_REFUSED);
    count = drain_all(machine, records, T64_TRACE_RECORD_CAPACITY);
    refusal = first_bus_of_kind(records, count,
                                T64_TRACE_KIND_BUS_DEVICE_REFUSED, &matches);
    T64_CHECK_INT(matches, 1u);
    check_packed_refusal(refusal, DP_START_ADDRESS, 4u, T64_BUS_REGION_DP);
    /* No success-path bus record was written for a refused access. */
    T64_CHECK(first_bus_of_kind(records, count, T64_TRACE_KIND_BUS_WRITE32,
                                &matches) == NULL);
    T64_CHECK_INT(matches, 0u);
    t64_machine_destroy(machine);
  }
  T64_CHECK_INT(allocator_data.release_errors, 0u);
  T64_CHECK_INT(allocator_data.outstanding_count, 0u);
  free(image);
}

static void case_pi_register_refused(void) {
  allocator_state allocator_data = {0};
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, &allocator_data);
  uint8_t *image = (uint8_t *)malloc(IMAGE_BYTES);
  t64_machine *machine;
  t64_trace_record records[T64_TRACE_RECORD_CAPACITY];
  size_t count;
  size_t matches = 0u;
  const t64_trace_record *refusal;

  T64_CHECK(image != NULL);
  if (image == NULL) {
    return;
  }
  fill_authored_image(image, IMAGE_BYTES, FIRST_OPCODE);
  machine = prepare_admitted_machine(&host, image);
  if (machine != NULL) {
    T64_CHECK_INT(t64_machine_bus_write(machine, PI_READ_LENGTH_ADDRESS, 4u,
                                        PI_READ_LENGTH_VALUE),
                  T64_STATUS_BUS_DEVICE_REFUSED);
    count = drain_all(machine, records, T64_TRACE_RECORD_CAPACITY);
    refusal = first_bus_of_kind(records, count,
                                T64_TRACE_KIND_BUS_DEVICE_REFUSED, &matches);
    T64_CHECK_INT(matches, 1u);
    check_packed_refusal(refusal, PI_READ_LENGTH_ADDRESS, 4u,
                         T64_BUS_REGION_PI);
    t64_machine_destroy(machine);
  }
  T64_CHECK_INT(allocator_data.release_errors, 0u);
  T64_CHECK_INT(allocator_data.outstanding_count, 0u);
  free(image);
}

static void case_accepted_access_is_unchanged(void) {
  allocator_state allocator_data = {0};
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, &allocator_data);
  uint8_t *image = (uint8_t *)malloc(IMAGE_BYTES);
  t64_machine *machine;
  t64_trace_record records[T64_TRACE_RECORD_CAPACITY];
  size_t count;
  size_t matches = 0u;
  uint32_t value = 0u;

  T64_CHECK(image != NULL);
  if (image == NULL) {
    return;
  }
  fill_authored_image(image, IMAGE_BYTES, FIRST_OPCODE);
  machine = prepare_admitted_machine(&host, image);
  if (machine != NULL) {
    T64_CHECK_INT(t64_machine_bus_read(machine, RDRAM_ACCEPTED_ADDRESS, 4u,
                                       &value),
                  T64_STATUS_OK);
    count = drain_all(machine, records, T64_TRACE_RECORD_CAPACITY);
    T64_CHECK(first_bus_of_kind(records, count,
                                T64_TRACE_KIND_BUS_DEVICE_REFUSED,
                                &matches) == NULL);
    T64_CHECK_INT(matches, 0u);
    T64_CHECK(first_bus_of_kind(records, count, T64_TRACE_KIND_BUS_READ32,
                                &matches) != NULL);
    T64_CHECK_INT(matches, 1u);
    t64_machine_destroy(machine);
  }
  T64_CHECK_INT(allocator_data.release_errors, 0u);
  T64_CHECK_INT(allocator_data.outstanding_count, 0u);
  free(image);
}

int main(void) {
  case_dpc_start_refused();
  case_pi_register_refused();
  case_accepted_access_is_unchanged();
  return T64_TEST_FINISH("unit.core.retail-refusal-trace");
}
