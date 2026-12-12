/*
 * Retail input queue (Phase 23, plan 23-09, BOOT-12 / PLAY-01).
 *
 * White-box test of the retail profile's general input queue: a queued port-0
 * event is accepted and traced as exactly one T64_TRACE_KIND_INPUT_SUBMITTED
 * record at the event tick, and an event stamped before the current guest tick
 * is refused without changing the queue. The case proves the general
 * retail-profile queue path; guest consumption through SI is already exercised
 * by the existing host.pump.title-two-speeds case. The authored image is
 * synthetic test data; no retail ROM, title, path, hash or raw log is printed.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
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

/* Standard N64 controller button mask, bit 12: Start. Defined locally rather
 * than borrowed from a host header so this stays a core-only test. */
#define STANDARD_CONTROLLER_START UINT16_C(0x1000)

typedef struct {
  size_t allocations;
  size_t releases;
  size_t outstanding;
  size_t bad_releases;
} ledger;

static bool test_allocate(void *context, size_t size, size_t alignment,
                          t64_host_storage *storage_out) {
  ledger *state = (ledger *)context;
  void *memory;

  if (state == NULL || storage_out == NULL || alignment == 0u) {
    return false;
  }
  memory = malloc(size);
  if (memory == NULL || ((uintptr_t)memory % alignment) != 0u) {
    free(memory);
    return false;
  }
  state->allocations++;
  state->outstanding++;
  storage_out->data = memory;
  storage_out->capacity = size;
  storage_out->alignment = alignment;
  return true;
}

static void test_release(void *context, t64_host_storage storage) {
  ledger *state = (ledger *)context;

  if (state == NULL) {
    return;
  }
  if (storage.data == NULL) {
    state->bad_releases++;
    return;
  }
  state->releases++;
  state->outstanding--;
  free(storage.data);
}

/* An authored 4 MiB .z64: canonical magic, Boot Address 0x80000400 at 0x08
 * (recorded, not followed), a space-padded title at 0x20, a US game code at
 * 0x3B..0x3E, and an authored IPL3 stub in [0x40, 0x1000) whose first word is
 * ADDIU t0, zero, 1 and whose remaining bytes are zero. */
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

/* An independent bit-by-bit CRC-32 reference (reflected, 0xEDB88320). */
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

/* Admit the authored image through the internal CIC-table seam with the CRC the
 * test derives from its own window, so the authored fixture never enters the
 * production CIC table. */
static bool admit_authored(t64_machine *machine, const uint8_t *image) {
  t64_cic_entry authored[1];

  authored[0].crc32 =
      reference_crc32(image + IPL3_WINDOW_OFFSET, IPL3_WINDOW_BYTES);
  authored[0].label = "authored";
  T64_CHECK_INT(t64_internal_admit_rom_with_cic_table(
                    machine, image, IMAGE_BYTES, authored, 1u),
                T64_STATUS_OK);
  return machine->boot.prepared;
}

static size_t drain_trace(t64_machine *machine, t64_trace_record *records) {
  size_t count = 0u;
  uint64_t dropped = 0u;
  bool saturated = false;

  T64_CHECK_INT(t64_machine_trace_drain(
                    machine, records, (uint32_t)sizeof(t64_trace_record),
                    T64_TRACE_RECORD_CAPACITY, &count, &dropped, &saturated),
                T64_STATUS_OK);
  T64_CHECK_INT(dropped, 0u);
  T64_CHECK(!saturated);
  return count;
}

static size_t count_input_submissions(const t64_trace_record *records,
                                      size_t count) {
  size_t index;
  size_t submissions = 0u;

  for (index = 0u; index < count; index++) {
    if (records[index].device == T64_TRACE_DEVICE_INPUT &&
        records[index].kind == T64_TRACE_KIND_INPUT_SUBMITTED) {
      submissions++;
    }
  }
  return submissions;
}

static void case_retail_input(void) {
  ledger state = {0u, 0u, 0u, 0u};
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, &state);
  uint8_t *image = (uint8_t *)malloc(IMAGE_BYTES);
  t64_machine *machine;
  t64_trace_record records[T64_TRACE_RECORD_CAPACITY];
  t64_stop_request request =
      T64_STOP_REQUEST_INIT(T64_STOP_GUEST_TICK, UINT64_C(1));
  t64_stop_result result = T64_STOP_RESULT_INIT;
  size_t count;
  size_t index;
  size_t queue_before;

  T64_CHECK(image != NULL);
  if (image == NULL) {
    return;
  }
  fill_authored_image(image, IMAGE_BYTES, FIRST_OPCODE);
  machine = create_retail_machine(&host);
  T64_CHECK(machine != NULL);
  if (machine != NULL) {
    if (admit_authored(machine, image)) {
      T64_CHECK_INT(t64_machine_trace_set_enabled(machine, true),
                    T64_STATUS_OK);

      /* Queue one Start press on port 0 at tick 1 and advance so the event
       * dispatches and is traced. */
      T64_CHECK_INT(t64_machine_queue_input(machine, UINT64_C(1), 0u,
                                            STANDARD_CONTROLLER_START, 0, 0),
                    T64_STATUS_OK);
      T64_CHECK_INT(t64_machine_advance(machine, &request, &result),
                    T64_STATUS_OK);
      count = drain_trace(machine, records);
      T64_CHECK_INT(count_input_submissions(records, count), 1u);
      for (index = 0u; index < count; index++) {
        if (records[index].device == T64_TRACE_DEVICE_INPUT &&
            records[index].kind == T64_TRACE_KIND_INPUT_SUBMITTED) {
          T64_CHECK_INT(records[index].tick, UINT64_C(1));
          T64_CHECK_INT(records[index].value, STANDARD_CONTROLLER_START);
        }
      }

      /* An event stamped before the current guest tick is refused and changes
       * neither the queue nor the trace. */
      queue_before = machine->queue_count;
      T64_CHECK_INT(t64_machine_queue_input(machine, UINT64_C(0), 0u,
                                            STANDARD_CONTROLLER_START, 0, 0),
                    T64_STATUS_TIME_REVERSED);
      T64_CHECK_INT(machine->queue_count, queue_before);
      count = drain_trace(machine, records);
      T64_CHECK_INT(count_input_submissions(records, count), 0u);
    }
    t64_machine_destroy(machine);
  }
  T64_CHECK_INT(state.bad_releases, 0u);
  T64_CHECK_INT(state.outstanding, 0u);
  free(image);
}

int main(void) {
  case_retail_input();
  return T64_TEST_FINISH("unit.core.retail-input");
}
