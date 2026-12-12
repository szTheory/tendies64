/*
 * Authored regression for the general triangle texture-coordinate bound
 * (Phase 23, plan 23-12, BOOT-12).
 *
 * The owner title run named a general RDP gap from the sanitized receipt:
 * rdp_refusal_reason 5 (RENDER_RANGE) on rdp_last_opcode_field 15, a
 * textured-shaded triangle. The pre-check refused the command because its
 * conservative *extrapolated* S-coordinate bound (2,189,832,901) crossed
 * INT32_MAX, even though the per-pixel sampler independently enforces the
 * signed 32-bit texture-coordinate range. A legal, steep, partially
 * off-screen triangle was therefore dropped whole.
 *
 * This case exercises the same general path without any title-specific data:
 * an authored 0x0e textured triangle whose scissor is 320 wide, whose left
 * (major) edge is a vertical line at x = 0 and whose right (minor) edge is a
 * vertical line at x = 1, so the covered region is one pixel wide while the
 * extrapolated horizontal bound reaches the 319 px scissor corner. The
 * authored S slope is 0x20000000 (8,192 texels/pixel in 16.16): the
 * extrapolated bound is ~1.7e11 (past int32), but the one-pixel-wide covered
 * region's S stays ~0x10000000 (well inside int32). Before the fix the whole
 * triangle was refused; after it the extent is accepted and remains inside
 * the int64 product limit.
 *
 * The view is the authored texture profile (retail admission needs the owner
 * image, which never enters CI); the RDP refinement set is the same. No
 * pixel, path, title or hash is committed.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "t64_internal.h"
#include "t64_test.h"
#include "tendies64/t64_machine.h"

#define TEST_PROFILE_ID "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-texture-v4"
#define TEST_ROM_CAPACITY 65536u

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

  if (path == NULL || path[0] == '\0') {
    T64_CHECK(false);
    return NULL;
  }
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

/* A 0x0e textured+shaded triangle:
 *   Y = 0, 8, 16 px;  left edge x = 0 vertical;  right edge x = 1 px vertical;
 *   S base 0, S slope 0x20000000; T zero; W base 0x40000000 (positive).
 * The covered region is the column x in [0, 1) over y in [0, 16). */
static void build_authored_triangle(uint64_t words[20]) {
  memset(words, 0, 20u * sizeof words[0]);
  /* opcode 0x0e, tile 0, max_level 0; Y fields are quarter-pixel values. */
  words[0] = UINT64_C(0x0e00004000200000); /* yl 64, ym 32, yh 0 */
  words[1] = UINT64_C(0x0001000000000000); /* xl 1 px, dxl 0 */
  words[2] = UINT64_C(0x0000000000000000); /* xh 0, dxh 0 */
  words[3] = UINT64_C(0x0001000000000000); /* xm 1 px, dxm 0 */
  /* Texture coefficients begin at word 12 for 0x0e (shift 48 = S lane). */
  words[12] = UINT64_C(0x0000000040000000); /* W base 0x40000000 */
  words[13] = UINT64_C(0x2000000000000000); /* S slope 0x20000000 */
}

static t64_rdp_triangle_view authored_view(void) {
  t64_rdp_triangle_view view;
  memset(&view, 0, sizeof view);
  view.scissor_xh = 0u;
  view.scissor_yh = 0u;
  view.scissor_xl = 320u << 2; /* 320 px wide in 0.2 fixed */
  view.scissor_yl = 16u << 2;
  view.image_address = UINT32_C(0x5000);
  view.image_width = 320u;
  view.image_size = 2u;
  view.other_modes = 0u;
  return view;
}

static void case_steep_offscreen_textured_triangle_is_accepted(void) {
  uint64_t words[20];
  t64_rdp_triangle_view view = authored_view();
  uint32_t y_begin = 1u, y_end = 0u;
  t64_machine *machine = create_authored_machine();

  if (machine == NULL) return;
  build_authored_triangle(words);
  T64_CHECK_INT(t64_rdp_triangle_word_count(UINT32_C(0x0e)), 20u);
  T64_CHECK(t64_has_rdp_texture_profile(machine));
  T64_CHECK(
      t64_rdp_triangle_extent(machine, UINT32_C(0x0e), words, 20u, &view,
                              &y_begin, &y_end));
  T64_CHECK_INT(y_begin, 0u);
  T64_CHECK_INT(y_end, 15u);
  t64_machine_destroy(machine);
}

static void case_w_spanning_zero_is_still_refused(void) {
  uint64_t words[20];
  t64_rdp_triangle_view view = authored_view();
  uint32_t y_begin = 1u, y_end = 0u;
  t64_machine *machine = create_authored_machine();

  if (machine == NULL) return;
  build_authored_triangle(words);
  words[12] = 0u; /* W base 0 with a zero-width bound spans zero */
  T64_CHECK(!t64_rdp_triangle_extent(machine, UINT32_C(0x0e), words, 20u,
                                     &view, &y_begin, &y_end));
  t64_machine_destroy(machine);
}

int main(void) {
  case_steep_offscreen_textured_triangle_is_accepted();
  case_w_spanning_zero_is_still_refused();
  return T64_TEST_FINISH("unit.core.rdp.retail-title");
}
