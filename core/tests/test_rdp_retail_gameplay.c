/* Authored control for the retail steep textured triangle (Phase 23 plan 23-17).
 * The 22 command words are the sanitized numeric shape observed at RDRAM
 * 0x23E6C8 in the owner run; no ROM, path, title or pixel is stored. The test
 * checks that the covered-region pre-check accepts the command when the
 * interpolated S wraps into the signed 32-bit range, and that the covered row
 * is 82..82. */
#include "t64_internal.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static bool test_allocate(void *context, size_t size, size_t alignment,
                          t64_host_storage *storage_out) {
  void *data = NULL;
  size_t host_alignment =
      alignment < sizeof(void *) ? sizeof(void *) : alignment;

  (void)context;
  if (storage_out == NULL || size == 0u || alignment == 0u ||
      posix_memalign(&data, host_alignment, size) != 0) {
    return false;
  }
  storage_out->data = data;
  storage_out->capacity = size;
  storage_out->alignment = host_alignment;
  return true;
}

static void test_release(void *context, t64_host_storage storage) {
  (void)context;
  free(storage.data);
}

/* The observed retail triangle packet, big-endian words in memory order. */
static const uint64_t retail_triangle_words[22] = {
    UINT64_C(0xcf00014901490148), UINT64_C(0x00a540000003ffff),
    UINT64_C(0x00b24000ffd00018), UINT64_C(0x00b24000ffcc001a),
    UINT64_C(0x00700070007000ff), UINT64_C(0x0000000000000000),
    UINT64_C(0x8000800080008000), UINT64_C(0x0000000000000000),
    UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000),
    UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000),
    UINT64_C(0x03fcf6d03ffe03dd), UINT64_C(0x0029000d001bffff),
    UINT64_C(0x6815372000038446), UINT64_C(0x00144006c00dbfff),
    UINT64_C(0xfac1039700110009), UINT64_C(0x027106130545fffc),
    UINT64_C(0x01508327c2cc0027), UINT64_C(0x01388309c2a2fffe),
    UINT64_C(0x7bb088c0fff7ffe0), UINT64_C(0x012004e0ff9fffc0)};

int main(void) {
  const t64_host_allocator allocator =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, NULL);
  const t64_profile_descriptor *profile = NULL;
  t64_machine *machine = NULL;
  t64_rdp_triangle_view view;
  uint32_t y_begin = 1u;
  uint32_t y_end = 0u;

  if (t64_profile_lookup("ntsc-cart-4m-retail-local-v1", &profile) !=
          T64_STATUS_OK ||
      profile == NULL) {
    (void)fprintf(stderr, "SETUP: retail profile lookup failed\n");
    return 2;
  }
  if (t64_machine_create(
          &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(&allocator,
                                                                  profile),
          &machine) != T64_STATUS_OK ||
      machine == NULL) {
    (void)fprintf(stderr, "SETUP: machine create failed\n");
    return 2;
  }
  (void)memset(&view, 0, sizeof view);
  view.scissor_xh = UINT32_C(0x0000);
  view.scissor_yh = UINT32_C(0x0020);
  view.scissor_xl = UINT32_C(0x0500);
  view.scissor_yl = UINT32_C(0x03a0);
  view.image_address = UINT32_C(0x3da800);
  view.image_width = 320u;
  view.image_size = 2u;
  view.other_modes = UINT64_C(0xef882c3f00552078);
  view.depth_address = UINT32_C(0x100000);
  view.depth_valid = true;
  view.primitive_depth_valid = true;
  if (!t64_rdp_triangle_extent(machine, UINT32_C(0x0f),
                               retail_triangle_words, 22u, &view, &y_begin,
                               &y_end)) {
    (void)fprintf(stderr,
                  "FAIL: retail steep triangle extent refused; the covered S "
                  "must wrap into the signed 32-bit range\n");
    t64_machine_destroy(machine);
    return 1;
  }
  if (y_begin != 82u || y_end != 82u) {
    (void)fprintf(stderr, "FAIL: covered rows %u..%u, expected 82..82\n",
                  y_begin, y_end);
    t64_machine_destroy(machine);
    return 1;
  }
  t64_machine_destroy(machine);
  (void)puts("PASS: retail steep triangle extent accepts the wrapped covered S");
  return 0;
}
