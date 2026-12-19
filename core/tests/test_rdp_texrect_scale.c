/*
 * Authored texture-rectangle scale fixture (Phase 23, retail compatibility).
 *
 * The RDP texture rectangle's second word carries `s`, `t`, `dsdx` and `dtdy`
 * in 10.5 fixed point. The original copy implementation additionally required
 * `dsdx` to be exactly 4096 (128.0), an authored-fixture constant, and refused
 * every other scale with RENDER_RANGE. The retail title's 2D pass uses
 * `dsdx = dtdy = 1024` (32.0) for a 16x16 rectangle, so the whole copy pass
 * was refused.
 *
 * This fixture copies a 16x16 RGBA16 texture to a 16x16 RGBA16 image with
 * `dsdx = dtdy = 1024` and checks that the copy is accepted and the first
 * pixel is the source texel. The texture is wrapped (mask 4, the 16-texel
 * period), so the 32.0 step stays inside the tile.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "t64_internal.h"
#include "tendies64/t64_machine.h"

static unsigned test_checks;
static unsigned test_failures;

#define T64_CHECK(expression)                                                  \
  do {                                                                         \
    bool t64_ok_ = (expression);                                               \
    test_checks++;                                                             \
    if (!t64_ok_) {                                                            \
      test_failures++;                                                         \
      printf("# assertion failed: %s\n", #expression);                        \
    }                                                                          \
  } while (0)

#define T64_CHECK_INT(got, want)                                               \
  do {                                                                         \
    long long t64_got_ = (long long)(got);                                     \
    long long t64_want_ = (long long)(want);                                   \
    test_checks++;                                                             \
    if (t64_got_ != t64_want_) {                                               \
      test_failures++;                                                         \
      printf("# assertion failed: %s got %lld want %lld\n", #got,             \
             t64_got_, t64_want_);                                             \
    }                                                                          \
  } while (0)

#define TEST_PROFILE_ID "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-v2"
#define TEST_ROM_CAPACITY 65536u
#define COMMAND_ADDRESS UINT32_C(0x100)
#define TEXTURE_ADDRESS UINT32_C(0x4000)
#define FRAMEBUFFER_ADDRESS UINT32_C(0x5000)
#define SIDE 16u
#define TEXEL UINT16_C(0x07c1)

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
  uint8_t rom[TEST_ROM_CAPACITY];
  t64_machine *machine = NULL;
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
  T64_CHECK_INT(t64_profile_lookup(TEST_PROFILE_ID, &profile), T64_STATUS_OK);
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

  for (i = 0u; i < 8u; i++) bytes[i] = (uint8_t)(value >> (56u - i * 8u));
}

static uint64_t set_image(uint32_t opcode, uint32_t format, uint32_t size,
                          uint32_t width, uint32_t address) {
  return ((uint64_t)opcode << 56) | ((uint64_t)format << 53) |
         ((uint64_t)size << 51) | ((uint64_t)(width - 1u) << 32) | address;
}

static uint64_t set_tile(uint32_t format, uint32_t size, uint32_t line_words,
                         uint32_t tmem_word, uint32_t tile) {
  return (UINT64_C(0x35) << 56) | ((uint64_t)format << 53) |
         ((uint64_t)size << 51) | ((uint64_t)line_words << 41) |
         ((uint64_t)tmem_word << 32) | ((uint64_t)tile << 24);
}

static uint64_t tile_bounds(uint32_t opcode, uint32_t tile, uint32_t width,
                            uint32_t height) {
  return ((uint64_t)opcode << 56) | ((uint64_t)tile << 24) |
         ((uint64_t)(width - 1u) * 4u << 12) |
         ((uint64_t)(height - 1u) * 4u);
}

static bool run_commands(t64_machine *machine, const uint64_t *words,
                         size_t count) {
  size_t i;
  uint32_t end;
  size_t step;

  if (machine == NULL || words == NULL || count == 0u ||
      count > (UINT32_MAX - COMMAND_ADDRESS) / 8u)
    return false;
  machine->queue_head = 0u;
  machine->queue_count = 0u;
  for (i = 0u; i < count; i++)
    write_be64(machine->ram + COMMAND_ADDRESS + i * 8u, words[i]);
  end = COMMAND_ADDRESS + (uint32_t)(count * 8u);
  T64_CHECK_INT(t64_machine_bus_write(machine, UINT32_C(0x04100000), 4u,
                                      COMMAND_ADDRESS),
                T64_STATUS_OK);
  T64_CHECK_INT(t64_machine_bus_write(machine, UINT32_C(0x04100004), 4u, end),
                T64_STATUS_OK);
  for (step = 0u; step < 2048u && machine->queue_count != 0u; step++) {
    t64_event event = machine->events[machine->queue_head];

    machine->queue_head = (machine->queue_head + 1u) %
                          T64_EVENT_QUEUE_CAPACITY;
    machine->queue_count--;
    machine->tick = event.tick;
    T64_CHECK(event.handler != NULL);
    if (event.handler != NULL)
      T64_CHECK_INT(event.handler(machine, &event), T64_STATUS_OK);
  }
  T64_CHECK_INT(machine->queue_count, 0u);
  return machine->queue_count == 0u;
}

int main(void) {
  t64_machine *machine = create_authored_machine();
  uint64_t commands[11];
  size_t count = 0u;
  uint32_t x;
  uint32_t y;

  if (machine == NULL) return 2;
  for (y = 0u; y < SIDE; y++) {
    for (x = 0u; x < SIDE; x++) {
      const uint32_t address = TEXTURE_ADDRESS + 2u * (y * SIDE + x);

      machine->ram[address] = (uint8_t)(TEXEL >> 8);
      machine->ram[address + 1u] = (uint8_t)TEXEL;
    }
  }
  (void)memset(machine->ram + FRAMEBUFFER_ADDRESS, 0xa5,
               (size_t)SIDE * SIDE * 2u);

  commands[count++] = set_image(UINT32_C(0x3f), 0u, 2u, SIDE,
                                FRAMEBUFFER_ADDRESS);
  commands[count++] = (UINT64_C(0x2d) << 56) |
                      ((uint64_t)(SIDE * 4u) << 12) |
                      ((uint64_t)(SIDE * 4u));
  commands[count++] = (UINT64_C(0x2f) << 56) | (UINT64_C(2) << 52);
  commands[count++] = set_image(UINT32_C(0x3d), 0u, 2u, SIDE, TEXTURE_ADDRESS);
  commands[count++] = set_tile(0u, 2u, 4u, 0u, 0u);
  commands[count++] = tile_bounds(UINT32_C(0x34), 0u, SIDE, SIDE);
  commands[count++] = tile_bounds(UINT32_C(0x32), 0u, SIDE, SIDE);
  commands[count++] = ((UINT64_C(0x24) << 56) |
                       ((uint64_t)(SIDE - 1u) * 4u << 44) |
                       ((uint64_t)(SIDE - 1u) * 4u << 32));
  /* s = t = 0, dsdx = dtdy = 1024 (32.0 in 10.5). */
  commands[count++] = UINT64_C(0x0000000004000400);
  commands[count++] = UINT64_C(0x2900000000000000);

  T64_CHECK(run_commands(machine, commands, count));
  T64_CHECK_INT(machine->rdp.refusal_reason, T64_RDP_REFUSAL_NONE);
  T64_CHECK_INT(machine->rdp.copy_count, 1u);
  T64_CHECK_INT(machine->ram[FRAMEBUFFER_ADDRESS],
                (uint8_t)(TEXEL >> 8));
  T64_CHECK_INT(machine->ram[FRAMEBUFFER_ADDRESS + 1u], (uint8_t)TEXEL);
  t64_machine_destroy(machine);
  printf("1..1\n");
  if (test_failures != 0u) {
    printf("# %u of %u checks failed\n", test_failures, test_checks);
    return 1;
  }
  printf("# all %u checks passed\n", test_checks);
  return 0;
}
