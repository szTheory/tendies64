#define _POSIX_C_SOURCE 200809L

/*
 * Authored regression for the wrap-with-mask-0 tile (Phase 23, retail
 * compatibility).
 *
 * The owner-image title run refused one textured+z triangle (opcode 0x0f) with
 * RENDER_RANGE because its primitive tile was set to wrap with mask 0 on both
 * axes. Mask 0 is a valid one-texel wrap period; the rasterizer's normalize
 * path already handles it, but t64_rdp_tmem_validate_triangle refused the whole
 * triangle before any pixel was sampled.
 *
 * The 22 command words and the register values are the sanitized numeric shape
 * observed at the refusal; no ROM, path, title, hash or pixel is stored. The
 * machine is the same authored 4 MiB image the retail controls use, admitted
 * through the internal CIC seam (the retail profile needs an admitted image and
 * CI never holds the owner image). Before the fix t64_rdp_triangle_bounds
 * returns false; after it returns a covered row range.
 */
#include "t64_internal.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RETAIL_PROFILE_ID "ntsc-cart-4m-retail-local-v1"
#define IMAGE_BYTES 4194304u
#define IPL3_WINDOW_OFFSET 0x40u
#define IPL3_WINDOW_BYTES 0xfc0u

/* The refused triangle's sanitized words. */
static const uint64_t refused_words[22] = {
    UINT64_C(0xcf0000c100c1007e), UINT64_C(0x008680000043fffb),
    UINT64_C(0x0097800000000000), UINT64_C(0x009801ecfffefc2f),
    UINT64_C(0x00ff000000000000), UINT64_C(0x0000000000000000),
    UINT64_C(0x8000800080008000), UINT64_C(0x0000000000000000),
    UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000),
    UINT64_C(0x0000000000000000), UINT64_C(0x0000000000000000),
    UINT64_C(0x01f0fff13fff03e8), UINT64_C(0x001d000000000000),
    UINT64_C(0x000031ab800030ed), UINT64_C(0x2d2f000000000000),
    UINT64_C(0x0000001d00000000), UINT64_C(0x0000001d00000000),
    UINT64_C(0x00009caa00000000), UINT64_C(0x00009caa00000000),
    UINT64_C(0x7d061da000000000), UINT64_C(0x0000000000000000)};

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
  storage_out->alignment = alignment;
  return true;
}

static void test_release(void *context, t64_host_storage storage) {
  (void)context;
  free(storage.data);
}

static uint32_t reference_crc32(const uint8_t *bytes, size_t length) {
  uint32_t crc = UINT32_C(0xffffffff);
  size_t i;

  for (i = 0u; i < length; i++) {
    unsigned bit;

    crc ^= bytes[i];
    for (bit = 0u; bit < 8u; bit++) {
      crc = (crc & 1u) != 0u ? (crc >> 1) ^ UINT32_C(0xedb88320)
                             : crc >> 1;
    }
  }
  return ~crc;
}

static void fill_authored_image(uint8_t *image, size_t length) {
  size_t i;

  (void)memset(image, 0, length);
  image[0] = 0x80u;
  image[1] = 0x37u;
  image[2] = 0x12u;
  image[3] = 0x40u;
  image[0x08u] = 0x80u;
  image[0x0au] = 0x04u;
  for (i = 0u; i < 20u; i++) image[0x20u + i] = (uint8_t)' ';
  image[0x3bu] = (uint8_t)'N';
  image[0x3cu] = (uint8_t)'S';
  image[0x3du] = (uint8_t)'M';
  image[0x3eu] = (uint8_t)'E';
  image[IPL3_WINDOW_OFFSET] = 0x24u;
  image[IPL3_WINDOW_OFFSET + 1u] = 0x08u;
  image[IPL3_WINDOW_OFFSET + 2u] = 0x00u;
  image[IPL3_WINDOW_OFFSET + 3u] = 0x01u;
}

static t64_machine *create_retail_machine(void) {
  const t64_host_allocator allocator =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, NULL);
  const t64_profile_descriptor *profile = NULL;
  t64_machine *machine = NULL;
  t64_cic_entry authored[1];
  uint8_t *image = NULL;

  if (t64_profile_lookup(RETAIL_PROFILE_ID, &profile) != T64_STATUS_OK ||
      profile == NULL) {
    (void)fprintf(stderr, "SETUP: retail profile lookup failed\n");
    return NULL;
  }
  if (t64_machine_create(
          &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(&allocator,
                                                                  profile),
          &machine) != T64_STATUS_OK ||
      machine == NULL) {
    (void)fprintf(stderr, "SETUP: machine create failed\n");
    return NULL;
  }
  image = (uint8_t *)malloc(IMAGE_BYTES);
  if (image == NULL) {
    (void)fprintf(stderr, "SETUP: image allocation failed\n");
    t64_machine_destroy(machine);
    return NULL;
  }
  fill_authored_image(image, IMAGE_BYTES);
  authored[0].crc32 =
      reference_crc32(image + IPL3_WINDOW_OFFSET, IPL3_WINDOW_BYTES);
  authored[0].label = "authored";
  if (t64_internal_admit_rom_with_cic_table(machine, image, IMAGE_BYTES,
                                            authored, 1u) != T64_STATUS_OK) {
    (void)fprintf(stderr, "SETUP: retail admission failed\n");
    free(image);
    t64_machine_destroy(machine);
    return NULL;
  }
  free(image);
  return machine;
}

/* The register values the refusal dump recorded for the refused command. */
static void set_captured_registers(t64_machine *machine) {
  t64_rdp_state *rdp = &machine->rdp;
  t64_rdp_tile *tile = &rdp->tiles[0];

  rdp->color_image_address = UINT32_C(0x3b5000);
  rdp->color_image_width = 320u;
  rdp->color_image_size = 2u;
  rdp->color_image_format = 0u;
  rdp->color_image_valid = true;
  rdp->scissor_xh = 0u;
  rdp->scissor_yh = 0u;
  rdp->scissor_xl = 1280u;
  rdp->scissor_yl = 960u;
  rdp->scissor_valid = true;
  rdp->other_modes = UINT64_C(0xef882c3f00443078);
  rdp->other_modes_valid = true;
  rdp->combine_mode = UINT64_C(0xfc119623ff2fffff);
  rdp->combine_mode_valid = true;
  rdp->depth_image_address = UINT32_C(0x000400);
  rdp->depth_image_valid = true;
  rdp->primitive_depth_valid = false;

  (void)memset(tile, 0, sizeof *tile);
  tile->valid = true;
  tile->size_valid = true;
  tile->format = 0u;
  tile->size = 2u;
  tile->line_words = 8u;
  tile->tmem_word = 0u;
  tile->uls = 0u;
  tile->ult = 0u;
  tile->lrs = 124u;
  tile->lrt = 124u;
  tile->clamp_s = false;
  tile->clamp_t = false;
  tile->mask_s = 0u;
  tile->mask_t = 0u;
}

int main(void) {
  t64_machine *machine = create_retail_machine();
  uint32_t first = 1u;
  uint32_t last = 0u;
  bool accepted;

  if (machine == NULL) return 2;
  set_captured_registers(machine);
  accepted = t64_rdp_triangle_bounds(machine, UINT32_C(0x0f), refused_words,
                                     22u, &first, &last);
  if (!accepted) {
    (void)fprintf(stderr,
                  "FAIL: the wrap-with-mask-0 triangle was refused"
                  " (RENDER_RANGE)\n");
    t64_machine_destroy(machine);
    return 1;
  }
  if (first > last) {
    (void)fprintf(stderr, "FAIL: the triangle covered no row\n");
    t64_machine_destroy(machine);
    return 1;
  }
  (void)fprintf(stderr, "PASS: rows %u..%u accepted\n", first, last);
  t64_machine_destroy(machine);
  return 0;
}
