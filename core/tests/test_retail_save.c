/*
 * Retail EEPROM 4 Kbit save device (Phase 23, plan 23-05, BOOT-12).
 *
 * White-box test of the retail profile's advertised save device: descriptor 15
 * now names T64_SAVE_EEPROM_4K, SI channel 4 answers the 4 Kbit part, a written
 * block reads back after the busy window, and the 512-byte image survives an
 * export/import round trip into a fresh retail machine. The authored synthetic
 * image is the same fixture the boot tests use; no retail ROM, title, path or
 * hash is printed.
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

#define MAX_TRACKED_ALLOCATIONS 32u
#define IMAGE_BYTES 4194304u
#define IPL3_WINDOW_OFFSET 0x40u
#define IPL3_WINDOW_BYTES 0xfc0u
#define FIRST_OPCODE UINT32_C(0x24080001) /* ADDIU t0, zero, 1 */
#define SAVE_BYTES 512u
#define BLOCK_BYTES 8u
#define BLOCK_INDEX 0x05u
#define BUSY_TICKS UINT64_C(375000)

typedef struct {
  void *live[MAX_TRACKED_ALLOCATIONS];
  size_t allocation_count;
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
  if (state->allocation_count >= MAX_TRACKED_ALLOCATIONS) {
    return false;
  }
  memory = malloc(size);
  if (memory == NULL || ((uintptr_t)memory % alignment) != 0u) {
    free(memory);
    return false;
  }
  state->live[state->allocation_count] = memory;
  state->allocation_count++;
  state->outstanding_count++;
  storage_out->data = memory;
  storage_out->capacity = size;
  storage_out->alignment = alignment;
  return true;
}

static void test_release(void *context, t64_host_storage storage) {
  allocator_state *state = (allocator_state *)context;
  size_t i;

  if (state == NULL) {
    return;
  }
  for (i = 0u; i < state->allocation_count; i++) {
    if (state->live[i] == storage.data) {
      state->live[i] = NULL;
      state->outstanding_count--;
      free(storage.data);
      return;
    }
  }
  state->release_errors++;
}

/* An authored 4 MiB .z64 with a US game code and an authored IPL3 stub. */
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

static bool admit_authored(t64_machine *machine, const uint8_t *image) {
  t64_cic_entry authored[1];

  authored[0].crc32 =
      reference_crc32(image + IPL3_WINDOW_OFFSET, IPL3_WINDOW_BYTES);
  authored[0].label = "authored";
  T64_CHECK_INT(t64_internal_admit_rom_with_cic_table(
                    machine, image, IMAGE_BYTES, authored, 1u),
                T64_STATUS_OK);
  return true;
}

static t64_machine *create_admitted(const t64_host_allocator *host,
                                    const uint8_t *image) {
  t64_machine *machine = create_retail_machine(host);

  T64_CHECK(machine != NULL);
  if (machine == NULL) {
    return NULL;
  }
  if (!admit_authored(machine, image)) {
    t64_machine_destroy(machine);
    return NULL;
  }
  return machine;
}

/* SI channel 4 classification: the three exact shapes are VALID, everything
 * else on the EEPROM profile is TIMEOUT. */
static void case_classify(const t64_machine *machine) {
  T64_CHECK_INT(t64_save_channel4_classify(machine, 0x00, 1u, 3u),
                T64_SAVE_CH4_VALID);
  T64_CHECK_INT(t64_save_channel4_classify(machine, 0x04, 2u, 8u),
                T64_SAVE_CH4_VALID);
  T64_CHECK_INT(t64_save_channel4_classify(machine, 0x05, 10u, 1u),
                T64_SAVE_CH4_VALID);
  /* A malformed length on each command is a timeout, not absent. */
  T64_CHECK_INT(t64_save_channel4_classify(machine, 0x00, 1u, 0u),
                T64_SAVE_CH4_TIMEOUT);
  T64_CHECK_INT(t64_save_channel4_classify(machine, 0x04, 2u, 7u),
                T64_SAVE_CH4_TIMEOUT);
  T64_CHECK_INT(t64_save_channel4_classify(machine, 0x05, 9u, 1u),
                T64_SAVE_CH4_TIMEOUT);
}

static void case_device_present(const t64_host_allocator *host,
                                const uint8_t *image) {
  t64_machine *machine = create_admitted(host, image);
  t64_save_info info = (t64_save_info)T64_SAVE_INFO_INIT;

  if (machine == NULL) {
    return;
  }
  T64_CHECK_INT(t64_has_eeprom_save(machine), 1);
  T64_CHECK_INT(t64_save_storage_bytes(machine->profile.save_kind), SAVE_BYTES);
  T64_CHECK(machine->save.bytes != NULL);
  T64_CHECK_INT(t64_machine_save_info(machine, T64_SAVE_EEPROM_4K, &info),
                T64_STATUS_OK);
  T64_CHECK_INT(info.kind, T64_SAVE_EEPROM_4K);
  T64_CHECK_INT(info.size_bytes, SAVE_BYTES);
  case_classify(machine);
  t64_machine_destroy(machine);
}

/* The busy window is a stored deadline compared with the execute tick of each
 * later transaction (save-media.md); exercising it directly at a tick past the
 * deadline needs no guest run. */
static void case_write_read_export_import(const t64_host_allocator *host,
                                          const uint8_t *image) {
  static const uint8_t payload[BLOCK_BYTES] = {
      0xdeu, 0xadu, 0xbeu, 0xefu, 0x01u, 0x23u, 0x45u, 0x67u};
  uint8_t tx[10];
  uint8_t rx[8];
  uint8_t flags;
  t64_machine *source = create_admitted(host, image);
  t64_machine *target = NULL;
  uint8_t exported[SAVE_BYTES];
  size_t exported_length = 0u;

  if (source == NULL) {
    return;
  }
  /* Write: command, block, eight data bytes. Accepted at the machine tick. */
  tx[0] = 0x05;
  tx[1] = BLOCK_INDEX;
  (void)memcpy(tx + 2, payload, BLOCK_BYTES);
  (void)memset(rx, 0xFF, sizeof rx);
  flags = t64_save_channel4_execute(source, source->tick, tx, 10u, rx, 1u);
  T64_CHECK_INT(flags, 0u);
  T64_CHECK_INT(rx[0], 0x00u);
  T64_CHECK_INT(source->save.busy_until, source->tick + BUSY_TICKS);

  /* Read the same block at a tick past the busy window; the part is idle at
   * exactly the deadline and after. */
  tx[0] = 0x04;
  tx[1] = BLOCK_INDEX;
  (void)memset(rx, 0u, sizeof rx);
  flags = t64_save_channel4_execute(source, source->save.busy_until, tx, 2u,
                                    rx, 8u);
  T64_CHECK_INT(flags, 0u);
  T64_CHECK(memcmp(rx, payload, BLOCK_BYTES) == 0);

  /* Export the 512-byte image. */
  T64_CHECK_INT(t64_machine_save_export(source, T64_SAVE_EEPROM_4K,
                                         T64_SAVE_FORMAT_RAW, exported,
                                         sizeof exported, &exported_length),
                T64_STATUS_OK);
  T64_CHECK_INT(exported_length, SAVE_BYTES);

  /* Import into a fresh admitted retail machine; the image and the block read
   * must match. */
  target = create_admitted(host, image);
  if (target != NULL) {
    T64_CHECK_INT(t64_has_eeprom_save(target), 1);
    T64_CHECK_INT(t64_machine_save_import(target, T64_SAVE_EEPROM_4K,
                                           T64_SAVE_FORMAT_RAW, exported,
                                           exported_length),
                  T64_STATUS_OK);
    T64_CHECK(memcmp(source->save.bytes, target->save.bytes, SAVE_BYTES) == 0);
    tx[0] = 0x04;
    tx[1] = BLOCK_INDEX;
    (void)memset(rx, 0u, sizeof rx);
    flags = t64_save_channel4_execute(target, target->tick, tx, 2u, rx, 8u);
    T64_CHECK_INT(flags, 0u);
    T64_CHECK(memcmp(rx, payload, BLOCK_BYTES) == 0);
    t64_machine_destroy(target);
  }
  t64_machine_destroy(source);
}

int main(void) {
  allocator_state allocator_data = {0};
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, &allocator_data);
  uint8_t *image = (uint8_t *)malloc(IMAGE_BYTES);

  T64_CHECK(image != NULL);
  if (image != NULL) {
    fill_authored_image(image, IMAGE_BYTES, FIRST_OPCODE);
    case_device_present(&host, image);
    case_write_read_export_import(&host, image);
    free(image);
  }
  T64_CHECK_INT(allocator_data.release_errors, 0u);
  T64_CHECK_INT(allocator_data.outstanding_count, 0u);
  return T64_TEST_FINISH("unit.core.retail-save");
}
