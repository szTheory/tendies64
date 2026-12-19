/*
 * Authored antialias shared-edge fixture (Phase 23, retail compatibility).
 *
 * Two triangles tile one quadrilateral across a shared diagonal edge. The
 * shared-edge pixel receives complementary coverage: logical 5 from the first
 * triangle and logical 3 from the second, from disjoint 4x4 sample masks whose
 * union is full (the population-5 mask 0x8cef and the population-6 mask
 * 0x7310 of the blender suite). The destination pixel holds an opaque blue
 * background with a known memory coverage.
 *
 * Hardware rule (N64 Programming Manual ch.16 blend-enable truth table,
 * N64Brew RDP pipeline, GLideN64 memory-coverage emulation): blending is
 * enabled only when `force_blend` is set, or antialias is on and the coverage
 * sum has not overflowed, where overflow is `(mem_cvg + cvg) & 8`. On
 * overflow the pixel takes the source colour unchanged. The B "memory alpha"
 * input is the stored memory coverage expanded to the factor domain, not the
 * one-bit framebuffer alpha.
 *
 * The consequence this fixture pins: an internal antialiased edge over an
 * opaque destination cannot bleed the destination colour. The source is the
 * primitive red 0xc86428 (blue 40 -> 5 in five bits); the background is blue
 * 0x001f (blue 255 -> 31). A blend leaves a blue component near 17-21 in five
 * bits, so "no bleed" is a blue component at or below 6.
 *
 * Cases:
 *   edge      memory coverage 8, triangle coverage 5: sum 13 overflows.
 *   boundary  memory coverage 3, triangle coverage 5: sum 8 overflows.
 *   force     memory coverage 8 with force_blend: blending stays enabled.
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

#define BLENDER_PROFILE_ID \
  "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-blender-v6"
#define TEST_ROM_CAPACITY 65536u
#define COMMAND_ADDRESS UINT32_C(0x100)
#define FRAMEBUFFER_ADDRESS UINT32_C(0x5000)
#define EDGE_X 2u
#define EDGE_Y 2u
#define BACKGROUND_BLUE UINT16_C(0x001f)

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
  T64_CHECK_INT(t64_profile_lookup(BLENDER_PROFILE_ID, &profile),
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

  for (i = 0u; i < 8u; i++) bytes[i] = (uint8_t)(value >> (56u - i * 8u));
}

static bool run_commands(t64_machine *machine, const uint64_t *words,
                         size_t count) {
  size_t step;
  uint32_t end;

  if (machine == NULL || words == NULL || count == 0u ||
      count > (UINT32_MAX - COMMAND_ADDRESS) / 8u)
    return false;
  machine->queue_head = 0u;
  machine->queue_count = 0u;
  for (step = 0u; step < count; step++)
    write_be64(machine->ram + COMMAND_ADDRESS + step * 8u, words[step]);
  end = COMMAND_ADDRESS + (uint32_t)(count * 8u);
  T64_CHECK_INT(t64_machine_bus_write(machine, UINT32_C(0x04100000), 4u,
                                      COMMAND_ADDRESS),
                T64_STATUS_OK);
  T64_CHECK_INT(t64_machine_bus_write(machine, UINT32_C(0x04100004), 4u, end),
                T64_STATUS_OK);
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
  T64_CHECK_INT(machine->queue_count, 0u);
  return machine->queue_count == 0u;
}

/* One-cycle mode: P=pixel, A=pixel alpha, M=memory, B=memory alpha, with
 * antialias, image read and coverage-as-alpha; coverage destination clamp. */
static uint64_t edge_modes(bool force) {
  uint64_t word = UINT64_C(0xef) << 56; /* SetOtherModes command byte */

  word |= UINT64_C(3) << 38; /* RGB dither disabled */
  word |= UINT64_C(3) << 36; /* alpha dither disabled */
  word |= UINT64_C(0xf) << 32;
  word |= UINT64_C(1) << 52; /* two cycles, matching the literal combiner */
  word |= UINT64_C(0) << 30; /* P0 = pixel */
  word |= UINT64_C(0) << 26; /* A0 = pixel alpha */
  word |= UINT64_C(1) << 22; /* M0 = memory */
  word |= UINT64_C(1) << 18; /* B0 = memory alpha */
  word |= UINT64_C(0) << 28; /* P1 = pixel */
  word |= UINT64_C(0) << 24; /* A1 = pixel alpha */
  word |= UINT64_C(1) << 20; /* M1 = memory */
  word |= UINT64_C(1) << 16; /* B1 = memory alpha */
  word |= (uint64_t)force << 14;
  word |= UINT64_C(1) << 3;  /* antialias */
  word |= UINT64_C(1) << 6;  /* image read */
  word |= UINT64_C(1) << 13; /* alpha coverage select */
  word |= UINT64_C(0) << 8;  /* coverage destination clamp */
  return word;
}

/* The literal packet of the blender suite: RGBA16 image, scissor, primitive
 * combiner, then a 0x0c shade triangle whose shade plane is black (the
 * combiner selects the primitive colour 0xc86428). */
static size_t make_edge_commands(uint64_t *commands, bool force) {
  static const uint64_t base[] = {
      UINT64_C(0x3f10000700005000),
      UINT64_C(0x2d00000000020020),
      UINT64_C(0xef1000ff0a7041c8),
      UINT64_C(0xfa000000c86428ff),
      UINT64_C(0xf8000000143c64ff),
      UINT64_C(0xf9000000000000ff),
      UINT64_C(0xfc00000000018600),
      UINT64_C(0x0c000014000c0004),
      UINT64_C(0x00010000fffe8000),
      UINT64_C(0x0001000000000000),
      UINT64_C(0x0004000000018000),
      UINT64_C(0x0000000000000080),
      UINT64_C(0x0000000000000000),
      UINT64_C(0x0000000000000000),
      UINT64_C(0x0000000000000000),
      UINT64_C(0x0000000000000000),
      UINT64_C(0x0000000000000000),
      UINT64_C(0x0000000000000000),
      UINT64_C(0x0000000000000000),
  };

  (void)memcpy(commands, base, sizeof base);
  commands[2] = edge_modes(force);
  return sizeof base / sizeof base[0];
}

/* Writes the destination pixel and authors its memory coverage. */
static void seed_background(t64_machine *machine, uint8_t coverage) {
  const uint32_t address =
      FRAMEBUFFER_ADDRESS + (EDGE_Y * 8u + EDGE_X) * 2u;

  machine->ram[address] = (uint8_t)(BACKGROUND_BLUE >> 8);
  machine->ram[address + 1u] = (uint8_t)BACKGROUND_BLUE;
  t64_rdp_memory_coverage_write(machine, address, 2u, coverage);
}

static uint16_t edge_pixel(const t64_machine *machine) {
  const uint32_t address =
      FRAMEBUFFER_ADDRESS + (EDGE_Y * 8u + EDGE_X) * 2u;

  return (uint16_t)(((uint16_t)machine->ram[address] << 8) |
                    machine->ram[address + 1u]);
}

/* Runs one triangle over the seeded pixel and returns the resulting colour.
 * The lower-right triangle of the blender suite covers this pixel with
 * logical coverage 5. */
static uint16_t run_triangle(t64_machine *machine, bool force,
                             uint8_t background_coverage) {
  static const uint64_t lower_right[4] = {
      UINT64_C(0x0800001400040004), UINT64_C(0x0005000000000000),
      UINT64_C(0x0001000000010000), UINT64_C(0x0005000000000000)};
  uint64_t commands[19];

  seed_background(machine, background_coverage);
  T64_CHECK_INT(make_edge_commands(commands, force), 19u);
  (void)memcpy(commands + 7u, lower_right, sizeof lower_right);
  /* The lower-right packet is a flat 4-word triangle, so the stream is the
   * seven setup words plus four edge words. */
  T64_CHECK(run_commands(machine, commands, 11u));
  T64_CHECK_INT(machine->rdp.refusal_reason, T64_RDP_REFUSAL_NONE);
  T64_CHECK_INT(machine->rdp.triangle_count, 1u);
  return edge_pixel(machine);
}

static unsigned five_bit(uint16_t pixel, unsigned shift) {
  return ((unsigned)pixel >> shift) & 31u;
}

static void case_overflow_edge_does_not_bleed(void) {
  t64_machine *machine = create_authored_machine();
  uint16_t pixel;

  if (machine == NULL) return;
  pixel = run_triangle(machine, false, 8u);
  /* Coverage 8 + 5 overflows, so the source colour is written unchanged. */
  T64_CHECK(five_bit(pixel, 1u) <= 6u);
  T64_CHECK(five_bit(pixel, 11u) >= 22u && five_bit(pixel, 11u) <= 27u);
  t64_machine_destroy(machine);
}

static void case_boundary_sum_eight_does_not_bleed(void) {
  t64_machine *machine = create_authored_machine();
  uint16_t pixel;

  if (machine == NULL) return;
  pixel = run_triangle(machine, false, 3u);
  /* Coverage 3 + 5 is exactly eight, which is overflow: (3+5) & 8. */
  T64_CHECK(five_bit(pixel, 1u) <= 6u);
  t64_machine_destroy(machine);
}

static void case_force_blend_still_blends(void) {
  t64_machine *machine = create_authored_machine();
  uint16_t pixel;

  if (machine == NULL) return;
  pixel = run_triangle(machine, true, 8u);
  /* force_blend keeps the blender on despite the overflow. */
  T64_CHECK(five_bit(pixel, 1u) >= 10u);
  t64_machine_destroy(machine);
}

int main(void) {
  case_overflow_edge_does_not_bleed();
  case_boundary_sum_eight_does_not_bleed();
  case_force_blend_still_blends();
  printf("1..3\n");
  if (test_failures != 0u) {
    printf("# %u of %u checks failed\n", test_failures, test_checks);
    return 1;
  }
  printf("# all %u checks passed\n", test_checks);
  return 0;
}
