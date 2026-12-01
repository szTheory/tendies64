/*
 * Phase 13 (CARRY-01) carry-in pins, in a NEW binary so the pinned RDP
 * oracle tests and the Phase 10 gap file stay untouched. The helpers are
 * copied from core/tests/test_vg_gaps.c, never included.
 *
 * Two cases:
 *   perspective-copies  the perspective floor division in the two textured
 *                       triangle copies (the v4 texel path and the combiner
 *                       rgba8 path), the major-edge displacement floor of the
 *                       texture lane, the projected S/T of the LOD selection;
 *   video-payload       the retained video packet bytes are part of the state
 *                       digest, drained slots included.
 *
 * Every expected value is a hex literal derived by hand before the first run
 * from docs/spec/rdp.md ("Textured triangles": perspective mode computes
 * floor(S * 65536 / W) from the edge anchor with signed floor division, point
 * sampling picks the containing texel; "LOD uses the maximum absolute
 * adjacent perspective-corrected S/T difference, with minimum 0.5, bounded
 * integer log2 level selection"; the combiner profile packs the top five
 * bits of each 8-bit channel, alpha one at 128 or above) and
 * docs/spec/machine-contract.md (the video_packets row: "the retained slot
 * bytes up to each slot length, the location is excluded, drained slots are
 * hashed"). No expected value is taken from an emulator run; each case ends
 * with a same-setup wrong-value control.
 *
 * The cases cover behavior that is already implemented, so they start green;
 * the failing direction is the named mutant of scripts/p10-mutants.py.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "t64_internal.h"
#include "t64_test.h"
#include "tendies64/t64_machine.h"

#define TEXTURE_PROFILE_ID "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-texture-v4"
#define COMBINER_PROFILE_ID "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-combiner-v5"
#define VI_V9_PROFILE_ID "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-filter-v9"
#define TEST_ROM_CAPACITY 65536u
#define COMMAND_ADDRESS UINT32_C(0x100)
#define FRAMEBUFFER_ADDRESS UINT32_C(0x5000)
#define DP_START UINT32_C(0x04100000)
#define DP_END (DP_START + UINT32_C(4))
#define VI_BASE UINT32_C(0x04400000)
#define VI_SOURCE_ORIGIN UINT32_C(0x3000)
#define COLOR_UNTOUCHED UINT16_C(0xa5a5)

static uint8_t admitted_test_rom[TEST_ROM_CAPACITY];
static size_t admitted_test_rom_length;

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

static t64_machine *create_machine_for_profile(const char *profile_id) {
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
  memcpy(admitted_test_rom, rom, (size_t)length);
  admitted_test_rom_length = (size_t)length;
  T64_CHECK_INT(t64_profile_lookup(profile_id, &profile), T64_STATUS_OK);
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

static void write_be16(uint8_t *bytes, uint16_t value) {
  bytes[0] = (uint8_t)(value >> 8);
  bytes[1] = (uint8_t)value;
}

static void write_be64(uint8_t *bytes, uint64_t value) {
  uint32_t i;
  for (i = 0u; i < 8u; i++)
    bytes[i] = (uint8_t)(value >> (56u - i * 8u));
}

/* Index of the first differing byte, or SIZE_MAX when the buffers are equal
 * (the idiom of test_vi.c). */
static size_t first_difference(const uint8_t *left, const uint8_t *right,
                               size_t length) {
  size_t i;
  for (i = 0u; i < length; i++)
    if (left[i] != right[i]) return i;
  return SIZE_MAX;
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
  T64_CHECK_INT(machine->queue_count, 0u);
  return machine->queue_count == 0u;
}

static bool run_commands(t64_machine *machine, const uint64_t *words,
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

/* Logical texel (x, y) of a 16-bit tile at TMEM byte `base` whose line is two
 * 64-bit words: byte offset base + y * 16 + x * 2, with the odd rows swapped
 * by 4 bytes (the layout of test_rdp_texture.c, copied and never included). */
static void set_logical_texel16(t64_machine *machine, size_t base, uint32_t x,
                                uint32_t y, uint16_t value) {
  size_t offset = base + (size_t)y * 16u + (size_t)x * 2u;
  if ((y & 1u) != 0u) offset ^= 4u;
  machine->rdp.tmem[offset] = (uint8_t)(value >> 8);
  machine->rdp.tmem[offset + 1u] = (uint8_t)value;
}

/* The authored 8 x 8 RGBA5551 texture: red = x + 1, green = y + 1,
 * blue = (x + y) & 31 and alpha 1, so every texel is distinct. */
static uint16_t authored_texel(uint32_t x, uint32_t y) {
  return (uint16_t)(((x + 1u) << 11) | ((y + 1u) << 6) |
                    (((x + y) & 31u) << 1) | 1u);
}

/* One carry vector: one textured triangle of constant-slope S, T and W over
 * the Phase 7 texture geometry (major edge vertical at x = 4 on the right,
 * minor edge from (4,0) to (0,4), then vertical at x = 0 down to y = 8, so
 * rows 4 to 7 cover x in [0,4) and the pixels (1,4) and (3,7) are covered
 * while (6,4) is not). */
typedef struct {
  const char *name;
  const char *profile;
  uint64_t combine;     /* SetCombine word, 0 when the profile has none */
  uint64_t other_modes; /* SetOtherModes word */
  uint64_t w0;          /* triangle header: tile and maximum level in it */
  uint64_t w4, w5, w6, w7;
  bool second_tile;     /* tile 1 at TMEM word 32 holds texel ^ 0x7c00 */
  uint16_t pixel_a;     /* expected (1,4) */
  uint16_t pixel_b;     /* expected (3,7) */
  uint16_t wrong_a;     /* wrong-value control for (1,4) */
  uint16_t wrong_b;     /* wrong-value control for (3,7) */
} carry_vector;

static bool run_carry_triangle(const carry_vector *vector, uint16_t *covered_a,
                               uint16_t *covered_b, uint16_t *outside,
                               uint32_t *refusal) {
  uint64_t commands[24];
  size_t count = 0u;
  t64_machine *machine = create_machine_for_profile(vector->profile);
  uint32_t x;
  uint32_t y;

  if (machine == NULL) return false;
  commands[count++] = UINT64_C(0x3f10000700005000); /* RGBA16 width 8 */
  commands[count++] = UINT64_C(0x2d00000000020020); /* scissor [0,8) x [0,8) */
  if (vector->combine != 0u) commands[count++] = vector->combine;
  commands[count++] = vector->other_modes;
  commands[count++] = UINT64_C(0x351004000000c030); /* tile 0, line 2, mask 3 */
  commands[count++] = UINT64_C(0x320000000001c01c); /* size 0..7 x 0..7 */
  if (vector->second_tile) {
    commands[count++] = UINT64_C(0x351004200100c030); /* tile 1, TMEM word 32 */
    commands[count++] = UINT64_C(0x320000000101c01c);
  }
  commands[count++] = vector->w0;
  commands[count++] = UINT64_C(0x0000000000000000); /* W1 */
  commands[count++] = UINT64_C(0x0004000000000000); /* W2: XH 4.0 */
  commands[count++] = UINT64_C(0x00000000ffff0000); /* W3: DxMDy -1.0 */
  commands[count++] = vector->w4;
  commands[count++] = vector->w5;
  commands[count++] = vector->w6;
  commands[count++] = vector->w7;
  commands[count++] = 0u; /* W8 */
  commands[count++] = 0u; /* W9 */
  commands[count++] = 0u; /* W10 */
  commands[count++] = 0u; /* W11 */

  memset(machine->ram + FRAMEBUFFER_ADDRESS, 0xa5, 8u * 8u * 2u);
  for (y = 0u; y < 8u; y++)
    for (x = 0u; x < 8u; x++) {
      set_logical_texel16(machine, 0u, x, y, authored_texel(x, y));
      if (vector->second_tile)
        set_logical_texel16(machine, 256u, x, y,
                            (uint16_t)(authored_texel(x, y) ^ 0x7c00u));
    }
  if (!run_commands(machine, commands, count)) {
    t64_machine_destroy(machine);
    return false;
  }
  *refusal = machine->rdp.refusal_reason;
  *covered_a = (uint16_t)(((uint16_t)machine->ram[FRAMEBUFFER_ADDRESS + 66u]
                           << 8) | machine->ram[FRAMEBUFFER_ADDRESS + 67u]);
  *covered_b = (uint16_t)(((uint16_t)machine->ram[FRAMEBUFFER_ADDRESS + 118u]
                           << 8) | machine->ram[FRAMEBUFFER_ADDRESS + 119u]);
  *outside = (uint16_t)(((uint16_t)machine->ram[FRAMEBUFFER_ADDRESS + 76u]
                         << 8) | machine->ram[FRAMEBUFFER_ADDRESS + 77u]);
  t64_machine_destroy(machine);
  return true;
}

/* Same-setup wrong-value control for one observed pixel: the wrong word is
 * rejected at exactly the first byte where it differs from the expected
 * literal, and a one-byte change of the literal is reported at that byte. */
static void check_wrong_value_control(uint16_t observed_word,
                                      uint16_t expected_word,
                                      uint16_t wrong_word) {
  uint8_t observed[2];
  uint8_t literal[2];
  uint8_t wrong[2];

  write_be16(observed, observed_word);
  write_be16(literal, expected_word);
  write_be16(wrong, wrong_word);
  T64_CHECK_INT(first_difference(observed, literal, 2u), SIZE_MAX);
  T64_CHECK(first_difference(literal, wrong, 2u) != SIZE_MAX);
  T64_CHECK_INT(first_difference(observed, wrong, 2u),
                first_difference(literal, wrong, 2u));
  memcpy(wrong, literal, sizeof wrong);
  wrong[1] = (uint8_t)(wrong[1] ^ 1u);
  T64_CHECK_INT(first_difference(observed, wrong, 2u), 1u);
}

/*
 * CARRY-01 case perspective-copies.
 *
 * Authored texel (x, y) = ((x+1) << 11) | ((y+1) << 6) | (((x+y) & 31) << 1) | 1,
 * by hand: (3,0) 0x2047, (5,0) 0x304b, (6,0) 0x384d, (7,0) 0x404f,
 * (0,3) 0x0907, (0,5) 0x098b, (0,6) 0x09cd, (0,7) 0x0a0f. The 8 x 8 tile
 * wraps with period 8 (mask 3, no clamp or mirror), shifts 0, so a coordinate
 * c in Q16.16 selects the texel floor(c / 65536) modulo 8.
 *
 * Rows rgba8 S and rgba8 T (combiner profile, perspective, SetCombine
 * 0xfcfffffffffcf279 = texel 0 to the pixel): S = -131073 (0xfffdffff), T = 0,
 * W = 131072 (2.0). S * 65536 / W = -65536.5; floor -65537 -> coordinate
 * -1.0000153 -> texel floor -2 -> 6 (modulo 8), so texel (6,0) = 0x384d; a
 * truncation toward zero gives -65536 -> -1.0 -> texel 7 = 0x404f. The pixel
 * is the same in both covered places (zero slopes). 5551 packing of the
 * 8-bit expansion (v << 3 | v >> 2) returns the same top five bits, alpha 1,
 * so the word is the texel. T lane: T = -131073, S = 0 -> texel (0,6) =
 * 0x09cd against the truncated (0,7) = 0x0a0f.
 *
 * Rows major S and major T (texture profile, affine): S base 0x00060002
 * (6 + 2/65536), dx = 1 (one LSB per pixel), W unused. The sample position
 * of pixel x is x + 0.5, the displacement from the major edge (XH = 4.0) is
 * x + 0.5 - 4, so at x = 1 it is -2.5 pixels, at x = 3 it is -0.5. The
 * displacement term dx * (x16 - major) / 65536 is -2.5 and -0.5 LSB, and
 * floor division gives -3 and -1; truncation gives -2 and 0. Pixel (1,4):
 * 0x00060002 - 3 = 0x0005ffff -> texel 5 -> (5,0) = 0x304b; truncated
 * 0x00060000 -> texel 6 = 0x384d. Pixel (3,7): 0x00060002 - 1 = 0x00060001
 * -> texel 6 = 0x384d in both. T lane: (0,5) = 0x098b at (1,4) and
 * (0,6) = 0x09cd at (3,7); truncated at (1,4): (0,6) = 0x09cd.
 *
 * Rows LOD S and LOD T (texture profile, perspective, maximum level 1, level
 * 1 is tile 1 holding the texel with the red field flipped by 0x7c00):
 * S base 0x0009fffd = 655357, dx 0x0003ffff = 262143, W = 2.0 = 131072, T = 0.
 *   pixel (1,4): the displacement term is -2.5 * 262143 = -655357.5, floor
 *     -655358, so S = 655357 - 655358 = -1; the next pixel to the right has
 *     S = -1 + 262143 = 262142. Projected (floor of S * 65536 / 131072):
 *     floor(-0.5) = -1 and 131071; the adjacent difference is 131072 = 2.0
 *     texels, log2 = 1, so level 1 is read: coordinate -1 -> texel 7 -> row 0,
 *     (7,0) = 0x404f, tile 1 value 0x404f ^ 0x7c00 = 0x3c4f. With truncation
 *     the displacement is -655357, S = 0, next 262143, projected 0 and
 *     131071 (floor 131071.5), difference 131071 < 2.0, level 0.
 *   pixel (3,7): displacement -0.5 * 262143 = -131071.5, floor -131072, so
 *     S = 655357 - 131072 = 524285, next 786428; projected floor(262142.5) =
 *     262142 and 393214; difference 131072, level 1; texel
 *     floor(262142 / 65536) = 3 (3.99997), row 0, (3,0) = 0x2047, tile 1
 *     value 0x2047 ^ 0x7c00 = 0x5c47.
 *   T lane by symmetry: (1,4) is (0,7) = 0x0a0f ^ 0x7c00 = 0x760f and (3,7)
 *     is (0,3) = 0x0907 ^ 0x7c00 = 0x7507.
 * The wrong-value controls are the level-0 reads of the same coordinate:
 * (7,0) 0x404f, (3,0) 0x2047, (0,7) 0x0a0f, (0,3) 0x0907.
 */
static void case_perspective_copies(void) {
  static const carry_vector vectors[] = {
      {"rgba8 S", COMBINER_PROFILE_ID, UINT64_C(0xfcfffffffffcf279),
       UINT64_C(0x2f080c0000000000), UINT64_C(0x0a80002000100000),
       UINT64_C(0xfffd000000020000), 0u, UINT64_C(0xffff000000000000), 0u,
       false, 0x384du, 0x384du, 0x404fu, 0x404fu},
      {"rgba8 T", COMBINER_PROFILE_ID, UINT64_C(0xfcfffffffffcf279),
       UINT64_C(0x2f080c0000000000), UINT64_C(0x0a80002000100000),
       UINT64_C(0x0000fffd00020000), 0u, UINT64_C(0x0000ffff00000000), 0u,
       false, 0x09cdu, 0x09cdu, 0x0a0fu, 0x0a0fu},
      {"major S", TEXTURE_PROFILE_ID, 0u, UINT64_C(0x2f000c0000000000),
       UINT64_C(0x0a80002000100000), UINT64_C(0x0006000000020000), 0u,
       UINT64_C(0x0002000000000000), UINT64_C(0x0001000000000000), false,
       0x304bu, 0x384du, 0x384du, 0x384du},
      {"major T", TEXTURE_PROFILE_ID, 0u, UINT64_C(0x2f000c0000000000),
       UINT64_C(0x0a80002000100000), UINT64_C(0x0000000600020000), 0u,
       UINT64_C(0x0000000200000000), UINT64_C(0x0000000100000000), false,
       0x098bu, 0x09cdu, 0x09cdu, 0x09cdu},
      {"LOD S", TEXTURE_PROFILE_ID, 0u, UINT64_C(0x2f090c0000000000),
       UINT64_C(0x0a88002000100000), UINT64_C(0x0009000000020000),
       UINT64_C(0x0003000000000000), UINT64_C(0xfffd000000000000),
       UINT64_C(0xffff000000000000), true, 0x3c4fu, 0x5c47u, 0x404fu,
       0x2047u},
      {"LOD T", TEXTURE_PROFILE_ID, 0u, UINT64_C(0x2f090c0000000000),
       UINT64_C(0x0a88002000100000), UINT64_C(0x0000000900020000),
       UINT64_C(0x0000000300000000), UINT64_C(0x0000fffd00000000),
       UINT64_C(0x0000ffff00000000), true, 0x760fu, 0x7507u, 0x0a0fu,
       0x0907u},
  };
  size_t i;

  for (i = 0u; i < sizeof vectors / sizeof vectors[0]; i++) {
    const carry_vector *vector = &vectors[i];
    int failures_before = t64_test_failures;
    uint16_t covered_a = 0u;
    uint16_t covered_b = 0u;
    uint16_t outside = 0u;
    uint32_t refusal = UINT32_MAX;

    T64_CHECK(run_carry_triangle(vector, &covered_a, &covered_b, &outside,
                                 &refusal));
    T64_CHECK_INT(refusal, T64_RDP_REFUSAL_NONE);
    T64_CHECK_INT(covered_a, vector->pixel_a);
    T64_CHECK_INT(covered_b, vector->pixel_b);
    T64_CHECK_INT(outside, COLOR_UNTOUCHED);

    /* Same-setup wrong-value controls for both covered pixels. */
    check_wrong_value_control(covered_a, vector->pixel_a, vector->wrong_a);
    if (vector->wrong_b != vector->pixel_b)
      check_wrong_value_control(covered_b, vector->pixel_b, vector->wrong_b);
    if (t64_test_failures != failures_before)
      fprintf(stderr, "carry vector failed: %s\n", vector->name);
  }
}

static bool vi_write(t64_machine *machine, uint32_t offset, uint32_t value) {
  t64_status status = t64_machine_bus_write(machine, VI_BASE + offset, 4u,
                                            value);
  T64_CHECK_INT(status, T64_STATUS_OK);
  return status == T64_STATUS_OK;
}

/* The short-field window of the Phase 7 VI tests (test_vg_gaps.c): H_SYNC 15
 * and V_SYNC 8 give a field of (15 + 1) * 8 / 2 = 64 source cycles, so the
 * first field boundary is the 83rd tick. */
static bool configure_short_vi(t64_machine *machine, uint32_t status,
                               uint32_t source_width, uint32_t output_width,
                               uint32_t v_start, uint32_t y_scale) {
  return vi_write(machine, UINT32_C(0x04), VI_SOURCE_ORIGIN) &&
         vi_write(machine, UINT32_C(0x08), source_width) &&
         vi_write(machine, UINT32_C(0x0c), UINT32_C(0)) &&
         vi_write(machine, UINT32_C(0x14), UINT32_C(0)) &&
         vi_write(machine, UINT32_C(0x18), UINT32_C(8)) &&
         vi_write(machine, UINT32_C(0x1c), UINT32_C(15)) &&
         vi_write(machine, UINT32_C(0x20), UINT32_C(0)) &&
         vi_write(machine, UINT32_C(0x24), output_width) &&
         vi_write(machine, UINT32_C(0x28), v_start) &&
         vi_write(machine, UINT32_C(0x2c), UINT32_C(0)) &&
         vi_write(machine, UINT32_C(0x30), UINT32_C(0x00000400)) &&
         vi_write(machine, UINT32_C(0x34), y_scale) &&
         vi_write(machine, UINT32_C(0x00), status);
}

static bool advance_guest_to_tick(t64_machine *machine, uint64_t tick,
                                  t64_stop_result *stop_out) {
  size_t attempt;

  for (attempt = 0u; attempt < 512u; attempt++) {
    t64_status status = t64_machine_advance(
        machine,
        &(t64_stop_request)T64_STOP_REQUEST_INIT(T64_STOP_GUEST_TICK, tick),
        stop_out);

    T64_CHECK_INT(status, T64_STATUS_OK);
    if (status != T64_STATUS_OK) return false;
    if (stop_out->reason != T64_STOP_REASON_RESOURCE_LIMIT)
      return stop_out->reason == T64_STOP_REASON_BOUND &&
             machine->tick == tick;
  }
  T64_CHECK(false);
  return false;
}

/* Digest of the machine with payload byte `index` of retained slot `slot`
 * XORed by 0xff (restored afterwards), and the digest without a change. */
static bool digest_with_flip(t64_machine *machine, size_t slot, size_t index,
                             bool flip, uint8_t digest_out[T64_DIGEST_SIZE]) {
  uint8_t *byte = machine->video_packets + slot * T64_VIDEO_MAX_PACKET_BYTES +
                  index;
  t64_status status;

  if (flip) *byte = (uint8_t)(*byte ^ 0xffu);
  status = t64_machine_digest(machine, digest_out);
  if (flip) *byte = (uint8_t)(*byte ^ 0xffu);
  T64_CHECK_INT(status, T64_STATUS_OK);
  return status == T64_STATUS_OK;
}

/* Flip payload byte 0, byte length-1 and byte length of the slot in turn and
 * return how many of the three changed the digest, written as a bit set:
 * bit 0 for byte 0, bit 1 for byte length-1, bit 2 for byte length. */
static unsigned flip_effects(t64_machine *machine, size_t slot,
                             size_t length) {
  uint8_t reference[T64_DIGEST_SIZE];
  uint8_t flipped[T64_DIGEST_SIZE];
  const size_t indexes[3] = {0u, length - 1u, length};
  unsigned effects = 0u;
  unsigned i;

  T64_CHECK(digest_with_flip(machine, slot, 0u, false, reference));
  for (i = 0u; i < 3u; i++) {
    T64_CHECK(digest_with_flip(machine, slot, indexes[i], true, flipped));
    if (first_difference(reference, flipped, T64_DIGEST_SIZE) != SIZE_MAX)
      effects |= 1u << i;
  }
  return effects;
}

/*
 * CARRY-01 case video-payload (the W-5 digest mutant).
 *
 * machine-contract.md, the video_packets row: the digest covers the retained
 * slot bytes up to each slot length, the location is excluded, and drained
 * slots are hashed. So for a retained packet of `length` bytes a change of
 * payload byte 0 and of byte length-1 must change the machine digest, and a
 * change of byte `length` (one past the slot length) must not; the same three
 * statements hold after t64_video_copy drains the slot, because the drained
 * slot is still hashed. Expected effect sets, by hand: {byte 0, byte last} =
 * bits 0 and 1 = 3.
 */
static void case_video_payload(void) {
  static const uint16_t pixels[12] = {
      UINT16_C(0xf801), UINT16_C(0x07c1), UINT16_C(0x003f), UINT16_C(0xffff),
      UINT16_C(0x07c1), UINT16_C(0xf801), UINT16_C(0xffff), UINT16_C(0x003f),
      UINT16_C(0x003f), UINT16_C(0xffff), UINT16_C(0xf801), UINT16_C(0x07c1),
  };
  static const unsigned expected_effects = 3u;
  t64_machine *machine = create_machine_for_profile(VI_V9_PROFILE_ID);
  t64_stop_result stop = T64_STOP_RESULT_INIT_WITH(UINT32_MAX, UINT64_MAX);
  uint8_t drained[1024];
  size_t slot;
  size_t length;
  size_t copied = 0u;
  uint32_t i;

  if (machine == NULL) return;
  for (i = 0u; i < 12u; i++)
    T64_CHECK_INT(t64_machine_bus_write(machine, VI_SOURCE_ORIGIN + i * 2u,
                                        2u, pixels[i]), T64_STATUS_OK);
  T64_CHECK(configure_short_vi(machine, UINT32_C(2), 4u, 4u,
                               UINT32_C(0x00020008), UINT32_C(0x00000400)));
  T64_CHECK(advance_guest_to_tick(machine, UINT64_C(83), &stop));
  T64_CHECK_INT(machine->vi.packet_count, 1u);
  if (machine->vi.packet_count != 1u || machine->video_packets == NULL) {
    t64_machine_destroy(machine);
    return;
  }
  slot = machine->vi.packet_head;
  length = machine->vi.packet_lengths[slot];
  T64_CHECK(length > 1u && length < sizeof drained);
  if (length <= 1u || length >= sizeof drained) {
    t64_machine_destroy(machine);
    return;
  }

  /* Retained: byte 0 and byte length-1 change the digest, byte length not. */
  T64_CHECK_INT(flip_effects(machine, slot, length), expected_effects);

  /* Same-setup wrong-value control: the all-bytes expectation (bit 2 set, as
   * if one byte past the length were hashed) is not what the digest shows. */
  T64_CHECK(flip_effects(machine, slot, length) != (expected_effects | 4u));

  /* Drained: the slot stays hashed after the copy. */
  T64_CHECK_INT(t64_video_copy(machine, drained, sizeof drained, &copied),
                T64_STATUS_OK);
  T64_CHECK_INT(copied, length);
  T64_CHECK_INT(machine->vi.packet_count, 0u);
  T64_CHECK_INT(machine->vi.packet_lengths[slot], length);
  T64_CHECK_INT(flip_effects(machine, slot, length), expected_effects);
  t64_machine_destroy(machine);
}

typedef struct {
  const char *name;
  void (*run)(void);
} test_case;

static const test_case cases[] = {
    {"perspective-copies", case_perspective_copies},
    {"video-payload", case_video_payload},
};

int main(int argc, char **argv) {
  size_t i;

  if (argc == 2 && strcmp(argv[1], "--list-cases") == 0) {
    for (i = 0u; i < sizeof cases / sizeof cases[0]; i++) puts(cases[i].name);
    return 0;
  }
  if (argc == 3 && strcmp(argv[1], "--case") == 0) {
    for (i = 0u; i < sizeof cases / sizeof cases[0]; i++) {
      if (strcmp(argv[2], cases[i].name) == 0) {
        cases[i].run();
        return T64_TEST_FINISH(cases[i].name);
      }
    }
    return 2;
  }
  return 2;
}
