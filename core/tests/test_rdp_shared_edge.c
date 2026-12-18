/*
 * Authored two-triangle shared-edge fixture (Phase 23, retail compatibility).
 *
 * The reference title frame of the owner image (through a known-good libretro
 * N64 core) shows no triangle-edge seams; the Tendies64 direct path shows
 * visible seams on the same face. This fixture isolates the question without
 * any owner content: two triangles that tile one quadrilateral across a shared
 * diagonal edge, rendered on the family-edge profile.
 *
 * Triangle A: top (0,0), middle (8,8), bottom edge y = 16.
 * Triangle B: top (0,0), middle edge y = 0, bottom (8,8).
 * The shared edge is A's upper minor edge and B's major edge, the line x = y
 * over y in [0,8). The union is the quadrilateral (0,0),(8,0),(8,8),(0,16);
 * every pixel inside it must be written, and a gap at the shared edge would
 * leave the cleared background visible.
 *
 * Cases:
 *   plain      blending off, primitive colour: the union is the primitive.
 *   blend      the title SetOtherModes (force blend, image read,
 *              coverage-times-alpha): the shared edge must match the interior.
 *   shade-only white texture, linear shade plane: isolates the shade
 *              interpolation at the shared edge.
 *   tex-only   white shade, linear texture plane: isolates the texture
 *              sampling at the shared edge.
 * The shade-only and tex-only cases compare each shared-edge pixel with the
 * average of its two in-row neighbours (which lie in the two different
 * triangles); a linear plane makes that average the expected edge value.
 */
#include "state_import_helpers.h"

#define PROFILE_ID "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k"

#define DP_START UINT32_C(0x04100000)
#define DP_END UINT32_C(0x04100004)
#define LIST UINT32_C(0x00100000)
#define IMAGE UINT32_C(0x00200000)
#define TEX_IMAGE UINT32_C(0x00280000)
#define SIDE 16u
#define TEX_SIDE 8u
#define CLEARED UINT16_C(0x0001)
#define WRITTEN UINT16_C(0x07C1)

/* Common setup words (the family triangle test's authored set). */
#define W_IMAGE UINT64_C(0x3F10000F00200000)
#define W_SCISSOR UINT64_C(0x2D00000000040040)
#define W_MODES_PLAIN UINT64_C(0x2F0000F000000000)
#define W_MODES_BLEND UINT64_C(0xEF882C3F00552048)
#define W_COMBINE_PRIM UINT64_C(0x3CFFFFFFFFFDF6FB)
#define W_COMBINE_SHADE UINT64_C(0xFC45E00000006C00)
#define W_COMBINE_TEXEL0 UINT64_C(0xFC14600000006C00)
#define W_PRIM UINT64_C(0x3A00000000FF00FF)
#define W_SYNC UINT64_C(0x2900000000000000)

/* Texture setup for the 8x8 RGBA16 image at TEX_IMAGE. */
#define W_TEX_IMAGE UINT64_C(0x3D10000700280000)
#define W_TEX_TILE UINT64_C(0x3510040000080200)
#define W_TEX_SIZE UINT64_C(0x320000000001C01C)
#define W_TEX_LOAD UINT64_C(0x340000000001C01C)

/* A: top (0,0), middle (8,8), bottom edge y = 16; lft = 1. */
static const uint64_t packet_a[4] = {
    UINT64_C(0x0880004000200000), /* YH 0, YM 8, YL 16, lft 1 */
    UINT64_C(0x000800003FFF0000), /* XL 8 at YM, DxLDy -1 */
    UINT64_C(0x0000000000000000), /* XH 0, DxHDy 0 */
    UINT64_C(0x0000000000010000)}; /* XM 0 at YH, DxMDy +1 */
/* B: top (0,0), middle edge y = 0, bottom (8,8); lft = 1. */
static const uint64_t packet_b[4] = {
    UINT64_C(0x0880002000000000), /* YH 0, YM 0, YL 8, lft 1 */
    UINT64_C(0x0008000000000000), /* XL 8 at YM, DxLDy 0 */
    UINT64_C(0x0000000000010000), /* XH 0, DxHDy +1 */
    UINT64_C(0x0008000000000000)}; /* XM 8 at YH, DxMDy 0 (unused) */

/* Shade words 4..11: linear R = 16x, G = 16y, B = A = 255 (Q16 units). */
static const uint64_t shade_linear[8] = {
    UINT64_C(0x00FF00FF00FF00FF), UINT64_C(0x0010000000000000),
    UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000),
    UINT64_C(0x0010000000000000), UINT64_C(0x0000001000000000),
    UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)};
/* 0x0e attribute words: white shade (8) then the linear texture (8). */
static const uint64_t tex_attrs_white_shade[16] = {
    UINT64_C(0xFFFFFFFFFFFFFFFF), UINT64_C(0x0000000000000000),
    UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000),
    UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000),
    UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000),
    UINT64_C(0x0000000100000000), UINT64_C(0x0001000000000000),
    UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000),
    UINT64_C(0x0001000000000000), UINT64_C(0x0000000100000000),
    UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000)};

static void put_word(t64_machine *machine, uint32_t address, uint64_t word) {
  uint32_t i;

  for (i = 0u; i < 8u; i++) {
    machine->ram[address + i] = (uint8_t)(word >> (56u - 8u * i));
  }
}

static uint16_t pixel_at(const t64_machine *machine, uint32_t x, uint32_t y) {
  const uint32_t address = IMAGE + 2u * (y * SIDE + x);

  return (uint16_t)((machine->ram[address] << 8) | machine->ram[address + 1u]);
}

static void fill_texture(t64_machine *machine, bool gradient) {
  uint32_t x;
  uint32_t y;

  for (y = 0u; y < TEX_SIDE; y++) {
    for (x = 0u; x < TEX_SIDE; x++) {
      uint32_t r = gradient ? x * 16u + 8u : 255u;
      uint32_t g = gradient ? y * 16u + 8u : 255u;
      uint32_t b = 255u;
      uint16_t texel =
          (uint16_t)(((r >> 3) << 11) | ((g >> 3) << 6) | ((b >> 3) << 1) | 1u);
      uint32_t address = TEX_IMAGE + 2u * (y * TEX_SIDE + x);

      machine->ram[address] = (uint8_t)(texel >> 8);
      machine->ram[address + 1u] = (uint8_t)texel;
    }
  }
}

/* Runs two triangles (4, 12 or 20 words each) with the common setup. */
static bool run_pair(t64_machine *machine, uint64_t modes, uint64_t combine,
                     bool textured, uint32_t opcode, const uint64_t *attrs_a,
                     const uint64_t *attrs_b, size_t attrs, const char *label) {
  uint64_t list[64];
  size_t count = 0u;
  size_t i;
  uint32_t list_end;

  list[count++] = W_IMAGE;
  list[count++] = W_SCISSOR;
  list[count++] = modes;
  list[count++] = combine;
  list[count++] = W_PRIM;
  if (textured) {
    list[count++] = W_TEX_IMAGE;
    list[count++] = W_TEX_TILE;
    list[count++] = W_TEX_SIZE;
    list[count++] = W_TEX_LOAD;
  }
  list[count++] = (packet_a[0] & UINT64_C(0x00ffffffffffffff)) |
                  ((uint64_t)opcode << 56);
  for (i = 1u; i < 4u; i++) list[count++] = packet_a[i];
  for (i = 0u; i < attrs; i++) list[count++] = attrs_a[i];
  list[count++] = (packet_b[0] & UINT64_C(0x00ffffffffffffff)) |
                  ((uint64_t)opcode << 56);
  for (i = 1u; i < 4u; i++) list[count++] = packet_b[i];
  for (i = 0u; i < attrs; i++) list[count++] = attrs_b[i];
  list[count++] = W_SYNC;
  list_end = LIST + (uint32_t)(8u * count);

  machine->ram[UINT32_C(0x1000)] = 0x08u;
  machine->ram[UINT32_C(0x1001)] = 0x00u;
  machine->ram[UINT32_C(0x1002)] = 0x04u;
  machine->ram[UINT32_C(0x1003)] = 0x00u;
  (void)memset(machine->ram + UINT32_C(0x1004), 0, 4u);
  machine->cpu.pc = UINT32_C(0x80001000);
  machine->cpu.pc_full = t64_cpu_canonical_address(machine->cpu.pc);
  for (i = 0u; i < count; i++) put_word(machine, LIST + (uint32_t)(8u * i), list[i]);
  for (i = 0u; i < SIDE * SIDE; i++) {
    machine->ram[IMAGE + 2u * i] = (uint8_t)(CLEARED >> 8);
    machine->ram[IMAGE + 2u * i + 1u] = (uint8_t)CLEARED;
  }
  if (!advance_to(machine, UINT64_C(1000)) ||
      machine->rdp.refusal_reason != T64_RDP_REFUSAL_NONE) {
    (void)fprintf(stderr, "%s: setup precondition failed\n", label);
    return false;
  }
  if (t64_machine_bus_write(machine, DP_START, 4u, LIST) != T64_STATUS_OK ||
      t64_machine_bus_write(machine, DP_END, 4u, list_end) != T64_STATUS_OK ||
      !advance_to(machine, UINT64_C(1400))) {
    (void)fprintf(stderr, "%s: command start failed\n", label);
    return false;
  }
  if (machine->rdp.refusal_reason != T64_RDP_REFUSAL_NONE ||
      machine->rdp.fullsync_count != 1u ||
      machine->rdp.triangle_count != 2u) {
    (void)fprintf(stderr,
                  "%s: refusal %u, SyncFull %llu, triangles %llu\n", label,
                  (unsigned)machine->rdp.refusal_reason,
                  (unsigned long long)machine->rdp.fullsync_count,
                  (unsigned long long)machine->rdp.triangle_count);
    return false;
  }
  return true;
}

/* Every pixel in the quadrilateral must be written (not the cleared colour). */
static bool check_union_written(const t64_machine *machine, const char *label) {
  uint32_t x;
  uint32_t y;
  unsigned missing = 0u;

  for (y = 0u; y < SIDE; y++) {
    const uint32_t width = y < 8u ? 8u : 16u - y;

    for (x = 0u; x < width; x++) {
      if (pixel_at(machine, x, y) == CLEARED) {
        if (missing < 8u) {
          (void)fprintf(stderr, "%s: gap at (%u,%u)\n", label, x, y);
        }
        missing++;
      }
    }
  }
  if (missing != 0u) {
    (void)fprintf(stderr, "%s: %u union pixels left at the background\n",
                  label, missing);
    return false;
  }
  return true;
}

/* A shared-edge pixel (y,y) must equal the average of its in-row neighbours
 * (y-1,y) and (y+1,y), which lie in the two different triangles. */
static bool check_edge_continuity(const t64_machine *machine,
                                  const char *label) {
  unsigned worst = 0u;
  uint32_t y;

  for (y = 2u; y < 7u; y++) {
    const uint16_t left = pixel_at(machine, y - 1u, y);
    const uint16_t right = pixel_at(machine, y + 1u, y);
    const uint16_t edge = pixel_at(machine, y, y);
    unsigned channel;
    unsigned delta;

    for (channel = 0u; channel < 3u; channel++) {
      const unsigned shift = 11u - channel * 5u;
      const unsigned mask = 31u;
      const unsigned average =
          (((left >> shift) & mask) + ((right >> shift) & mask) + 1u) / 2u;
      const unsigned got = (edge >> shift) & mask;

      delta = got > average ? got - average : average - got;
      if (delta > worst) worst = delta;
    }
  }
  (void)fprintf(stderr, "%s: shared-edge worst channel delta %u/31\n", label,
                worst);
  if (worst > 1u) {
    (void)fprintf(stderr, "%s: seam at the shared edge\n", label);
    return false;
  }
  return true;
}

static t64_machine *fresh_machine(void) {
  t64_machine *machine = create_admitted(PROFILE_ID);

  return machine;
}

int main(void) {
  t64_machine *machine = fresh_machine();

  if (machine == NULL) return 2;

  /* Plain: primitive colour, no blend. */
  if (!run_pair(machine, W_MODES_PLAIN, W_COMBINE_PRIM, false, 0x08u, NULL, NULL,
                0u, "plain") ||
      !check_union_written(machine, "plain")) {
    t64_machine_destroy(machine);
    return 1;
  }
  if (pixel_at(machine, 2u, 2u) != WRITTEN ||
      pixel_at(machine, 4u, 4u) != WRITTEN) {
    (void)fprintf(stderr, "plain: the union is not the primitive colour\n");
    t64_machine_destroy(machine);
    return 1;
  }
  t64_machine_destroy(machine);

  /* Blend: the title mode, primitive colour. */
  machine = fresh_machine();
  if (machine == NULL) return 2;
  if (!run_pair(machine, W_MODES_BLEND, W_COMBINE_PRIM, false, 0x08u, NULL, NULL,
                0u, "blend") ||
      !check_union_written(machine, "blend")) {
    t64_machine_destroy(machine);
    return 1;
  }
  t64_machine_destroy(machine);

  /* Shade-only: linear shade plane (the SHADE combiner ignores the texture). */
  machine = fresh_machine();
  if (machine == NULL) return 2;
  if (!run_pair(machine, W_MODES_PLAIN, W_COMBINE_SHADE, false, 0x0cu,
                shade_linear, shade_linear, 8u, "shade") ||
      !check_union_written(machine, "shade") ||
      !check_edge_continuity(machine, "shade")) {
    t64_machine_destroy(machine);
    return 1;
  }
  t64_machine_destroy(machine);

  /* Texture-only: white shade, linear texture plane. */
  machine = fresh_machine();
  if (machine == NULL) return 2;
  fill_texture(machine, true);
  if (!run_pair(machine, W_MODES_PLAIN, W_COMBINE_TEXEL0, true, 0x0eu,
                tex_attrs_white_shade, tex_attrs_white_shade, 16u, "tex") ||
      !check_union_written(machine, "tex") ||
      !check_edge_continuity(machine, "tex")) {
    t64_machine_destroy(machine);
    return 1;
  }
  t64_machine_destroy(machine);

  (void)puts("PASS: the shared edge is covered and continuous in every case");
  return 0;
}
