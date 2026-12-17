#define _POSIX_C_SOURCE 200809L

/* Authored retail-profile controls for the RDP copy path (Phase 23).
 *
 * Two independent groups:
 *   1. The steep textured triangle extent (plan 23-17). The 22 command words
 *      are the sanitized numeric shape observed at RDRAM 0x23E6C8 in the owner
 *      run; no ROM, path, title or pixel is stored.
 *   2. The TextureRectangle copy controls (plan 23-19). The confirmed retail
 *      first word is stored as sanitized numeric fields only. The RDP reference
 *      puts lrx/lry in bits 55:44 / 43:32 and ulx/uly in bits 23:12 / 11:0 (the
 *      order fill_bounds already reads); the model now reads that order, so
 *      the measured retail rectangle (x 30..45, y 186..201) is accepted and
 *      drawn. A genuinely inverted rectangle is still refused.
 *
 * The controls are authored words only: no owner image, path, title, hash or
 * pixel is committed. The retail profile is the machine model under test.
 */
#include "t64_internal.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define RETAIL_PROFILE_ID "ntsc-cart-4m-retail-local-v1"
#define COMMAND_ADDRESS UINT32_C(0x100)
#define TEXTURE_ADDRESS UINT32_C(0x4000)
#define FRAMEBUFFER_ADDRESS UINT32_C(0x3da800)
#define FRAMEBUFFER_WIDTH UINT32_C(320)
#define TEXTURE_WIDTH UINT32_C(8)
#define TEXTURE_HEIGHT UINT32_C(8)
#define DP_START UINT32_C(0x04100000)
#define DP_END (DP_START + UINT32_C(4))
#define IMAGE_BYTES 4194304u
#define IPL3_WINDOW_OFFSET 0x40u
#define IPL3_WINDOW_BYTES 0xfc0u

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

/* An authored 4 MiB .z64 admitted through the internal CIC seam: the retail
 * profile needs an admitted image before the scheduler runs, and CI never
 * holds the owner image. No pixel, path, title or hash is stored. */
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

static void write_be64(uint8_t *bytes, uint64_t value) {
  size_t i;

  for (i = 0u; i < 8u; i++)
    bytes[i] = (uint8_t)(value >> (56u - (uint32_t)i * 8u));
}

static uint64_t set_image(uint32_t opcode, uint32_t format, uint32_t size,
                          uint32_t width, uint32_t address) {
  return ((uint64_t)opcode << 56) | ((uint64_t)format << 53) |
         ((uint64_t)size << 51) | ((uint64_t)(width - 1u) << 32) | address;
}

static uint64_t set_tile(uint32_t format, uint32_t size, uint32_t line_words,
                         uint32_t tmem_word, uint32_t tile, uint32_t palette,
                         uint32_t mode_t, uint32_t mask_t, uint32_t shift_t,
                         uint32_t mode_s, uint32_t mask_s, uint32_t shift_s) {
  return (UINT64_C(0x35) << 56) | ((uint64_t)format << 53) |
         ((uint64_t)size << 51) | ((uint64_t)line_words << 41) |
         ((uint64_t)tmem_word << 32) | ((uint64_t)tile << 24) |
         ((uint64_t)palette << 20) | ((uint64_t)mode_t << 18) |
         ((uint64_t)mask_t << 14) | ((uint64_t)shift_t << 10) |
         ((uint64_t)mode_s << 8) | ((uint64_t)mask_s << 4) | shift_s;
}

static uint64_t tile_bounds(uint32_t opcode, uint32_t tile, uint32_t width,
                            uint32_t height) {
  return ((uint64_t)opcode << 56) | ((uint64_t)tile << 24) |
         ((uint64_t)(width - 1u) * 4u << 12) |
         ((uint64_t)(height - 1u) * 4u);
}

/* The copy scene prefix: an RGBA16 color image 320 wide, a scissor whose
 * left/top edge is zero, COPY cycle, an 8x8 RGBA16 source tile, a Texture
 * Rectangle first word, and optionally its second word plus a FullSync.
 *
 * The first word follows the RDP reference field positions: lrx in bits 55:44,
 * lry in 43:32, ulx in 23:12 and uly in 11:0, each 10.2 */
static size_t build_copy_scene_with_scissor(
    uint64_t *words, uint32_t scissor_xh_raw, uint32_t scissor_xl_raw,
    uint32_t ulx_raw, uint32_t uly_raw, uint32_t lrx_raw, uint32_t lry_raw,
    bool include_second) {
  size_t count = 0u;

  words[count++] = set_image(UINT32_C(0x3f), 0u, 2u, FRAMEBUFFER_WIDTH,
                             FRAMEBUFFER_ADDRESS);
  words[count++] = (UINT64_C(0x2d) << 56) |
                   ((uint64_t)scissor_xh_raw << 44) |
                   ((uint64_t)scissor_xl_raw << 12) | UINT64_C(0x03a0);
  words[count++] = (UINT64_C(0x2f) << 56) | (UINT64_C(2) << 52);
  words[count++] = set_image(UINT32_C(0x3d), 0u, 2u, TEXTURE_WIDTH,
                             TEXTURE_ADDRESS);
  words[count++] = set_tile(0u, 2u, 2u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u);
  words[count++] = tile_bounds(UINT32_C(0x34), 0u, TEXTURE_WIDTH,
                               TEXTURE_HEIGHT);
  words[count++] = tile_bounds(UINT32_C(0x32), 0u, TEXTURE_WIDTH,
                               TEXTURE_HEIGHT);
  words[count++] = (UINT64_C(0x24) << 56) | ((uint64_t)lrx_raw << 44) |
                   ((uint64_t)lry_raw << 32) | ((uint64_t)ulx_raw << 12) |
                   (uint64_t)uly_raw;
  if (include_second) {
    words[count++] = (UINT64_C(4096) << 16) | UINT64_C(1024);
    words[count++] = UINT64_C(0x2900000000000000);
  }
  return count;
}

static size_t build_copy_scene(uint64_t *words, uint32_t ulx_raw,
                               uint32_t uly_raw, uint32_t lrx_raw,
                               uint32_t lry_raw, bool include_second) {
  return build_copy_scene_with_scissor(words, 0u, UINT32_C(0x0500), ulx_raw,
                                       uly_raw, lrx_raw, lry_raw,
                                       include_second);
}

static void seed_scene_memory(t64_machine *machine) {
  uint32_t x, y;

  (void)memset(machine->ram + FRAMEBUFFER_ADDRESS, 0xa5,
             (size_t)FRAMEBUFFER_WIDTH * 240u * 2u);
  for (y = 0u; y < TEXTURE_HEIGHT; y++) {
    for (x = 0u; x < TEXTURE_WIDTH; x++) {
      uint32_t index = y * TEXTURE_WIDTH + x;
      uint16_t texel = (uint16_t)(UINT32_C(0x8001) | (index << 1));
      machine->ram[TEXTURE_ADDRESS + index * 2u] = (uint8_t)(texel >> 8);
      machine->ram[TEXTURE_ADDRESS + index * 2u + 1u] = (uint8_t)texel;
    }
  }
}

static bool dispatch_all(t64_machine *machine) {
  size_t step;

  for (step = 0u; step < 2048u && machine->queue_count != 0u; step++) {
    t64_event event = machine->events[machine->queue_head];
    machine->queue_head =
        (machine->queue_head + 1u) % T64_EVENT_QUEUE_CAPACITY;
    machine->queue_count--;
    machine->tick = event.tick;
    if (event.handler == NULL) return false;
    if (event.handler(machine, &event) != T64_STATUS_OK) return false;
  }
  return machine->queue_count == 0u;
}

static bool write_scene(t64_machine *machine, const uint64_t *words,
                        size_t count) {
  size_t i;

  machine->queue_head = 0u;
  machine->queue_count = 0u;
  for (i = 0u; i < count; i++)
    write_be64(machine->ram + COMMAND_ADDRESS + i * 8u, words[i]);
  return t64_machine_bus_write(machine, DP_START, 4u, COMMAND_ADDRESS) ==
         T64_STATUS_OK;
}

static bool drive_end(t64_machine *machine, uint32_t end) {
  if (t64_machine_bus_write(machine, DP_END, 4u, end) != T64_STATUS_OK)
    return false;
  return dispatch_all(machine);
}

static bool run_copy_scene(t64_machine *machine, uint32_t ulx_raw,
                           uint32_t uly_raw, uint32_t lrx_raw, uint32_t lry_raw,
                           bool include_second) {
  uint64_t words[10];
  size_t count =
      build_copy_scene(words, ulx_raw, uly_raw, lrx_raw, lry_raw,
                       include_second);

  seed_scene_memory(machine);
  if (!write_scene(machine, words, count)) return false;
  return drive_end(machine, COMMAND_ADDRESS + (uint32_t)(count * 8u));
}

static const char *refusal_label(uint32_t reason) {
  switch (reason) {
  case T64_RDP_REFUSAL_NONE: return "NONE";
  case T64_RDP_REFUSAL_SPAN: return "SPAN";
  case T64_RDP_REFUSAL_TRUNCATED_WORD: return "TRUNCATED_WORD";
  case T64_RDP_REFUSAL_UNSUPPORTED_OPCODE: return "UNSUPPORTED_OPCODE";
  case T64_RDP_REFUSAL_INVALID_IMAGE: return "INVALID_IMAGE";
  case T64_RDP_REFUSAL_RENDER_RANGE: return "RENDER_RANGE";
  case T64_RDP_REFUSAL_INVALID_TEXTURE: return "INVALID_TEXTURE";
  case T64_RDP_REFUSAL_TEXTURE_RANGE: return "TEXTURE_RANGE";
  default: return "UNKNOWN";
  }
}

/* The copy pipeline control is a valid reference-order rectangle: (0,0) to
 * (4,4) pixels, sampling texel (0,0) at the origin. */
static bool check_copy_pipeline_control(t64_machine *machine) {
  uint8_t *fb = machine->ram + FRAMEBUFFER_ADDRESS;
  uint64_t copies_before = machine->rdp.copy_count;

  if (!run_copy_scene(machine, 0u, 0u, 16u, 16u, true)) return false;
  if (machine->rdp.refusal_reason != T64_RDP_REFUSAL_NONE ||
      machine->rdp.copy_count != copies_before + 1u) {
    (void)fprintf(stderr, "FAIL: copy pipeline control refusal=%s count=%llu\n",
                  refusal_label(machine->rdp.refusal_reason),
                  (unsigned long long)machine->rdp.copy_count);
    return false;
  }
  if (fb[0] != 0x80u || fb[1] != 0x01u ||
      fb[(4u * FRAMEBUFFER_WIDTH + 4u) * 2u] != 0x80u ||
      fb[(4u * FRAMEBUFFER_WIDTH + 4u) * 2u + 1u] != 0x49u ||
      fb[5u * 2u] != 0xa5u) {
    (void)fprintf(stderr, "FAIL: copy pipeline control pixel pattern wrong\n");
    return false;
  }
  return true;
}

/* The confirmed retail first word (sanitized numeric fields): lrx 180,
 * lry 804, ulx 120, uly 744 in 10.2, i.e. x 30..45, y 186..201. The reference
 * field order accepts and draws it; the source origin is its upper-left. */
static bool check_retail_rectangle_accepted(t64_machine *machine) {
  uint8_t *fb = machine->ram + FRAMEBUFFER_ADDRESS;
  uint64_t copies_before = machine->rdp.copy_count;
  size_t origin = ((size_t)186u * FRAMEBUFFER_WIDTH + 30u) * 2u;
  size_t last = ((size_t)190u * FRAMEBUFFER_WIDTH + 34u) * 2u;
  size_t outside = ((size_t)186u * FRAMEBUFFER_WIDTH + 29u) * 2u;

  if (!run_copy_scene(machine, 120u, 744u, 180u, 804u, true)) return false;
  if (machine->rdp.refusal_reason != T64_RDP_REFUSAL_NONE ||
      machine->rdp.copy_count != copies_before + 1u) {
    (void)fprintf(stderr,
                  "observed refusal: %s reason=%u ulx=%u uly=%u lrx=%u lry=%u\n",
                  refusal_label(machine->rdp.refusal_reason),
                  machine->rdp.refusal_reason, 30u, 186u, 45u, 201u);
    return false;
  }
  if (fb[origin] != 0x80u || fb[origin + 1u] != 0x01u ||
      fb[last] != 0x80u || fb[last + 1u] != 0x49u ||
      fb[outside] != 0xa5u) {
    (void)fprintf(stderr, "FAIL: retail rectangle pixel pattern wrong\n");
    return false;
  }
  return true;
}

/* A rectangle whose lower-right corner is below its upper-left corner under
 * the reference order is refused and writes nothing. */
static bool check_inverted_rectangle_refused(t64_machine *machine) {
  uint8_t *fb = machine->ram + FRAMEBUFFER_ADDRESS;
  uint64_t copies_before = machine->rdp.copy_count;

  if (!run_copy_scene(machine, 16u, 16u, 4u, 4u, true)) return false;
  if (machine->rdp.refusal_reason != T64_RDP_REFUSAL_RENDER_RANGE ||
      machine->rdp.copy_count != copies_before || fb[0] != 0xa5u) {
    (void)fprintf(stderr, "FAIL: inverted rectangle refusal=%s count=%llu\n",
                  refusal_label(machine->rdp.refusal_reason),
                  (unsigned long long)machine->rdp.copy_count);
    return false;
  }
  return true;
}

/* A valid rectangle whose first word is inside the current DPC_END and whose
 * second word arrives only under a later END completes exactly once. */
static bool check_split_control(t64_machine *machine) {
  uint64_t words[10];
  size_t count = build_copy_scene(words, 0u, 0u, 16u, 16u, true);
  uint32_t first_end = COMMAND_ADDRESS + 8u * 8u;
  uint8_t *fb = machine->ram + FRAMEBUFFER_ADDRESS;
  uint64_t copies_before = machine->rdp.copy_count;

  seed_scene_memory(machine);
  if (!write_scene(machine, words, count)) return false;
  if (!drive_end(machine, first_end)) return false;
  if (machine->rdp.refusal_reason != T64_RDP_REFUSAL_NONE ||
      machine->rdp.copy_count != copies_before || fb[0] != 0xa5u) {
    (void)fprintf(stderr,
                  "FAIL: split first phase not pending; refusal=%s count=%llu\n",
                  refusal_label(machine->rdp.refusal_reason),
                  (unsigned long long)machine->rdp.copy_count);
    return false;
  }
  if (!drive_end(machine, first_end + 8u) ||
      !drive_end(machine, first_end + 16u))
    return false;
  if (machine->rdp.refusal_reason != T64_RDP_REFUSAL_NONE ||
      machine->rdp.copy_count != copies_before + 1u) {
    (void)fprintf(stderr, "FAIL: split copy count %llu refusal %s\n",
                  (unsigned long long)machine->rdp.copy_count,
                  refusal_label(machine->rdp.refusal_reason));
    return false;
  }
  if (fb[0] != 0x80u || fb[1] != 0x01u ||
      machine->rdp.dpc_current != first_end + 16u) {
    (void)fprintf(stderr, "FAIL: split pixel 0x%02x%02x dpc 0x%x\n", fb[0],
                  fb[1], machine->rdp.dpc_current);
    return false;
  }
  return true;
}

/* The terminal invariant: an incomplete command at the final END stays
 * pending with no partial draw and completes exactly once when END extends.
 * The retail wait fires before the first word is consumed, so the observable
 * pending state is texrect_pending false, dpc_current at the first word, an
 * unchanged copy_count and an untouched framebuffer. */
static bool check_terminal_control(t64_machine *machine) {
  uint64_t words[10];
  size_t count = build_copy_scene(words, 0u, 0u, 16u, 16u, true);
  uint32_t first_end = COMMAND_ADDRESS + 8u * 8u;
  uint8_t *fb = machine->ram + FRAMEBUFFER_ADDRESS;
  uint64_t copies_before = machine->rdp.copy_count;
  bool ok = true;

  seed_scene_memory(machine);
  if (!write_scene(machine, words, count)) return false;
  if (!drive_end(machine, first_end)) return false;
  if (machine->rdp.refusal_reason != T64_RDP_REFUSAL_NONE) {
    (void)fprintf(stderr, "FAIL: terminal phase refused: %s\n",
                  refusal_label(machine->rdp.refusal_reason));
    return false;
  }
  if (machine->rdp.texrect_pending ||
      machine->rdp.copy_count != copies_before || fb[0] != 0xa5u ||
      machine->rdp.dpc_current != first_end - 8u) {
    (void)fprintf(stderr,
                  "FAIL: terminal pending state pending=%d count=%llu "
                  "fh=0x%02x dpc=0x%x\n",
                  machine->rdp.texrect_pending ? 1 : 0,
                  (unsigned long long)machine->rdp.copy_count, fb[0],
                  machine->rdp.dpc_current);
    ok = false;
  }
  if (!drive_end(machine, first_end + 8u)) return false;
  if (machine->rdp.copy_count != copies_before + 1u ||
      machine->rdp.texrect_pending || fb[0] != 0x80u || fb[1] != 0x01u) {
    (void)fprintf(stderr,
                  "FAIL: terminal completion count=%llu pending=%d "
                  "fh=0x%02x%02x\n",
                  (unsigned long long)machine->rdp.copy_count,
                  machine->rdp.texrect_pending ? 1 : 0, fb[0], fb[1]);
    ok = false;
  }
  if (!drive_end(machine, first_end + 16u)) return false;
  if (machine->rdp.dpc_current != first_end + 16u) {
    (void)fprintf(stderr, "FAIL: terminal dpc_current 0x%x, expected 0x%x\n",
                  machine->rdp.dpc_current, first_end + 16u);
    ok = false;
  }
  return ok;
}

/* A valid rectangle fully left of a scissor that starts at x = 100 is
 * accepted, draws nothing and is not refused. */
static bool check_empty_control(t64_machine *machine) {
  uint64_t words[10];
  size_t count;
  uint8_t *fb = machine->ram + FRAMEBUFFER_ADDRESS;
  uint64_t copies_before = machine->rdp.copy_count;

  count = build_copy_scene_with_scissor(words, UINT32_C(0x0190),
                                        UINT32_C(0x0320), 0u, 0u, 10u, 10u,
                                        true);
  seed_scene_memory(machine);
  if (!write_scene(machine, words, count)) return false;
  if (!drive_end(machine, COMMAND_ADDRESS + (uint32_t)(count * 8u)))
    return false;
  if (machine->rdp.refusal_reason != T64_RDP_REFUSAL_NONE ||
      machine->rdp.copy_count != copies_before || fb[0] != 0xa5u) {
    (void)fprintf(stderr,
                  "FAIL: empty rectangle refusal=%s count=%llu fh=0x%02x\n",
                  refusal_label(machine->rdp.refusal_reason),
                  (unsigned long long)machine->rdp.copy_count, fb[0]);
    return false;
  }
  return true;
}

static bool check_triangle_extent(t64_machine *machine) {
  t64_rdp_triangle_view view;
  uint32_t y_begin = 1u;
  uint32_t y_end = 0u;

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
    return false;
  }
  if (y_begin != 82u || y_end != 82u) {
    (void)fprintf(stderr, "FAIL: covered rows %u..%u, expected 82..82\n",
                  y_begin, y_end);
    return false;
  }
  return true;
}

int main(void) {
  t64_machine *machine = create_retail_machine();

  if (machine == NULL) return 2;
  if (!check_triangle_extent(machine) ||
      !check_copy_pipeline_control(machine) ||
      !check_retail_rectangle_accepted(machine) ||
      !check_inverted_rectangle_refused(machine) ||
      !check_split_control(machine) || !check_terminal_control(machine) ||
      !check_empty_control(machine)) {
    t64_machine_destroy(machine);
    return 1;
  }
  t64_machine_destroy(machine);
  (void)puts("PASS: retail copy accepts the measured rectangle and completes "
             "the split and terminal commands");
  return 0;
}
