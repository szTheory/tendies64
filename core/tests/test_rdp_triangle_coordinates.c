/*
 * Authored regression for the triangle coordinate field widths (Phase 27
 * diagnosis, LCMP follow-up).
 *
 * The RDP triangle command stores each screen x as s11.16: the signed 12-bit
 * integer part sits at bits 59:48 and the fraction at 47:32. Bits 63:60 are
 * unused. Each edge slope is s13.16: the signed 14-bit integer part at bits
 * 29:16 and the fraction at 15:0; bits 31:30 are unused. Real content leaves
 * the unused bits set to values that are not the sign extension, so a decoder
 * that reads the whole 32-bit half moves the triangle.
 *
 * This case is the authored right-major control with those bits filled. The
 * geometry is identical to the clean words, so the pixel at (2,2) must be the
 * primitive colour. No owner image, path, title, hash or pixel is committed.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "t64_internal.h"
#include "t64_test.h"
#include "tendies64/t64_machine.h"

#define TRIANGLE_PROFILE_ID \
  "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-triangle-v3"
#define TEST_ROM_CAPACITY 65536u
#define COMMAND_ADDRESS UINT32_C(0x100)
#define FRAMEBUFFER_ADDRESS UINT32_C(0x5000)
#define DP_START UINT32_C(0x04100000)
#define DP_END (DP_START + UINT32_C(4))

static bool test_allocate(void *context, size_t size, size_t alignment,
                          t64_host_storage *storage_out) {
  void *memory;

  (void)context;
  if (storage_out == NULL || alignment == 0u) return false;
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

static t64_machine *create_authored_machine(void) {
  const t64_host_allocator allocator =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, NULL);
  const char *path = getenv("T64_TEST_RDP_FILL_PATH");
  const t64_profile_descriptor *profile = NULL;
  t64_machine *machine = NULL;
  uint8_t rom[TEST_ROM_CAPACITY];
  FILE *file;
  long length;

  T64_CHECK(path != NULL && path[0] != '\0');
  if (path == NULL || path[0] == '\0') return NULL;
  file = fopen(path, "rb");
  T64_CHECK(file != NULL);
  if (file == NULL) return NULL;
  if (fseek(file, 0L, SEEK_END) != 0 || (length = ftell(file)) <= 0 ||
      (unsigned long)length > sizeof rom || fseek(file, 0L, SEEK_SET) != 0) {
    (void)fclose(file);
    T64_CHECK(false);
    return NULL;
  }
  T64_CHECK(fread(rom, 1u, (size_t)length, file) == (size_t)length);
  T64_CHECK(fclose(file) == 0);
  T64_CHECK_INT(t64_profile_lookup(TRIANGLE_PROFILE_ID, &profile),
                T64_STATUS_OK);
  T64_CHECK(profile != NULL);
  if (profile == NULL) return NULL;
  T64_CHECK_INT(t64_machine_create(
                    &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(
                        &allocator, profile),
                    &machine),
                T64_STATUS_OK);
  if (machine == NULL) return NULL;
  T64_CHECK_INT(t64_machine_admit_rom(machine, rom, (size_t)length),
                T64_STATUS_OK);
  return machine;
}

static void write_be64(uint8_t *bytes, uint64_t value) {
  uint32_t i;
  for (i = 0u; i < 8u; i++)
    bytes[i] = (uint8_t)(value >> (56u - i * 8u));
}

static bool dispatch_all(t64_machine *machine) {
  size_t step;

  for (step = 0u; step < 4096u && machine->queue_count != 0u; step++) {
    t64_event event = machine->events[machine->queue_head];
    machine->queue_head = (machine->queue_head + 1u) %
                          T64_EVENT_QUEUE_CAPACITY;
    machine->queue_count--;
    machine->tick = event.tick;
    T64_CHECK(event.handler != NULL);
    if (event.handler != NULL)
      T64_CHECK_INT(event.handler(machine, &event), T64_STATUS_OK);
  }
  T64_CHECK(machine->queue_count == 0u);
  return machine->queue_count == 0u;
}

static bool submit_commands(t64_machine *machine, const uint64_t *words,
                            size_t count) {
  size_t i;
  uint32_t end;

  if (machine == NULL || words == NULL || count == 0u ||
      count > (UINT32_MAX - COMMAND_ADDRESS) / 8u)
    return false;
  machine->queue_head = 0u;
  machine->queue_count = 0u;
  for (i = 0u; i < count; i++)
    write_be64(machine->ram + COMMAND_ADDRESS + i * 8u, words[i]);
  end = COMMAND_ADDRESS + (uint32_t)(count * 8u);
  T64_CHECK_INT(t64_machine_bus_write(machine, DP_START, 4u,
                                      COMMAND_ADDRESS), T64_STATUS_OK);
  T64_CHECK_INT(t64_machine_bus_write(machine, DP_END, 4u, end),
                T64_STATUS_OK);
  return dispatch_all(machine);
}

static bool run_commands(t64_machine *machine, const uint64_t *words,
                         size_t count) {
  if (machine == NULL) return false;
  memset(machine->ram + FRAMEBUFFER_ADDRESS, 0xa5, 8u * 8u * 2u);
  return submit_commands(machine, words, count);
}

static uint32_t framebuffer_pixel(uint32_t x, uint32_t y) {
  return FRAMEBUFFER_ADDRESS + (y * 8u + x) * 2u;
}

static void case_triangle_unused_coordinate_bits(void) {
  static const uint64_t scene[] = {
      UINT64_C(0x3f10000700005000), /* RGBA16 color image, width 8 */
      UINT64_C(0x2d00000000020020), /* scissor [0,8) x [0,8) */
      UINT64_C(0x2f00000000000000), /* explicitly select 1-cycle mode */
      UINT64_C(0x3a00000000ff00ff), /* primitive green, alpha one */
      UINT64_C(0x08800014000c0004), /* Edge W0: YL=5, YM=3, YH=1 */
      UINT64_C(0x5004000000018000), /* W1: XL=4, DxLDy=1.5, bits 63:60 set */
      UINT64_C(0x5004000000000000), /* W2: XH=4, bits 63:60 set */
      UINT64_C(0x500100003ffe8000), /* W3: XM=1, DxMDy=-1.5, unused bits 0 */
  };
  static const uint8_t green[] = {0x07u, 0xc1u};
  t64_machine *machine = create_authored_machine();

  if (machine == NULL) return;
  T64_CHECK(run_commands(machine, scene, sizeof scene / sizeof scene[0]));
  T64_CHECK_INT(machine->rdp.refusal_reason, T64_RDP_REFUSAL_NONE);
  T64_CHECK(memcmp(machine->ram + framebuffer_pixel(2u, 2u), green,
                   sizeof green) == 0);
  t64_machine_destroy(machine);
}

int main(int argc, char **argv) {
  if (argc == 2 && strcmp(argv[1], "--list-cases") == 0) {
    (void)puts("triangle-unused-coordinate-bits");
    return 0;
  }
  if (argc != 1) return 2;
  case_triangle_unused_coordinate_bits();
  return T64_TEST_FINISH("unit.core.rdp.triangle-coordinates");
}
