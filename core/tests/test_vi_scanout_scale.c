#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "t64_test.h"
#include "../t64_internal.h"
#include "tendies64/t64_machine.h"

#define TEST_ROM_CAPACITY 65536u
#define VI_BASE UINT32_C(0x04400000)
#define VI_V8_PROFILE_ID \
  "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-v8"
#define VI_FILTER_PROFILE_ID \
  "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-filter-v9"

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

static const t64_host_allocator test_allocator =
    T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, NULL);

static bool load_authored_rom(uint8_t *bytes, size_t capacity,
                              size_t *length_out) {
  const char *path = getenv("T64_TEST_RDP_FILL_PATH");
  FILE *file;
  long length;
  if (path == NULL || path[0] == '\0' || bytes == NULL || length_out == NULL)
    return false;
  file = fopen(path, "rb");
  if (file == NULL) return false;
  if (fseek(file, 0L, SEEK_END) != 0 || (length = ftell(file)) <= 0 ||
      (unsigned long)length > capacity || fseek(file, 0L, SEEK_SET) != 0) {
    (void)fclose(file);
    return false;
  }
  if (fread(bytes, 1u, (size_t)length, file) != (size_t)length ||
      fclose(file) != 0) {
    return false;
  }
  *length_out = (size_t)length;
  return true;
}

static t64_machine *create_authored_machine_for_profile(
    const char *profile_id) {
  const t64_profile_descriptor *profile = NULL;
  t64_machine *machine = NULL;
  uint8_t rom[TEST_ROM_CAPACITY];
  size_t rom_length = 0u;
  t64_status status;

  T64_CHECK(load_authored_rom(rom, sizeof rom, &rom_length));
  if (rom_length == 0u) return NULL;
  T64_CHECK_INT(t64_profile_lookup(profile_id, &profile), T64_STATUS_OK);
  if (profile == NULL) return NULL;
  T64_CHECK_INT(t64_machine_create(
                    &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(
                        &test_allocator, profile),
                    &machine),
                T64_STATUS_OK);
  if (machine == NULL) return NULL;
  status = t64_machine_admit_rom(machine, rom, rom_length);
  T64_CHECK_INT(status, T64_STATUS_OK);
  if (status != T64_STATUS_OK) {
    t64_machine_destroy(machine);
    return NULL;
  }
  return machine;
}

static bool vi_write(t64_machine *machine, uint32_t offset, uint32_t value) {
  t64_status status = t64_machine_bus_write(machine, VI_BASE + offset, 4u,
                                            value);
  T64_CHECK_INT(status, T64_STATUS_OK);
  return status == T64_STATUS_OK;
}

static bool configure_vi(t64_machine *machine, uint32_t control,
                         uint32_t origin, uint32_t width, uint32_t intr,
                         uint32_t v_sync, uint32_t h_sync, uint32_t h_start,
                         uint32_t v_start, uint32_t x_scale,
                         uint32_t y_scale) {
  return vi_write(machine, UINT32_C(0x04), origin) &&
         vi_write(machine, UINT32_C(0x08), width) &&
         vi_write(machine, UINT32_C(0x0c), intr) &&
         vi_write(machine, UINT32_C(0x14), UINT32_C(0)) &&
         vi_write(machine, UINT32_C(0x18), v_sync) &&
         vi_write(machine, UINT32_C(0x1c), h_sync) &&
         vi_write(machine, UINT32_C(0x20), UINT32_C(0)) &&
         vi_write(machine, UINT32_C(0x24), h_start) &&
         vi_write(machine, UINT32_C(0x28), v_start) &&
         vi_write(machine, UINT32_C(0x2c), UINT32_C(0)) &&
         vi_write(machine, UINT32_C(0x30), x_scale) &&
         vi_write(machine, UINT32_C(0x34), y_scale) &&
         vi_write(machine, UINT32_C(0x00), control);
}

static bool seed_full_vi_source(t64_machine *machine, uint32_t origin) {
  size_t available;
  uint32_t row_count;
  uint32_t row;

  if (machine == NULL || (uint64_t)origin >= machine->profile.rdram_bytes)
    return false;
  available = (size_t)(machine->profile.rdram_bytes - origin);
  if (available > (size_t)307200u) available = (size_t)307200u;
  (void)memset(machine->ram + origin, 0, available);
  row_count = (uint32_t)(available / (size_t)640u);
  for (row = 0u; row < row_count; row++) {
    const uint32_t address = origin + row * UINT32_C(640);
    const uint16_t pixel = row == 478u ? UINT16_C(0x07c1)
                           : row == 479u ? UINT16_C(0xffff)
                           : (row & 1u) == 0u ? UINT16_C(0xf801)
                                              : UINT16_C(0x003f);
    if ((uint64_t)address + UINT64_C(2) > machine->profile.rdram_bytes)
      return false;
    if (t64_machine_bus_write(machine, address, 2u, pixel) != T64_STATUS_OK)
      return false;
  }
  return true;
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
    if (stop_out->reason != T64_STOP_REASON_RESOURCE_LIMIT) {
      return stop_out->reason == T64_STOP_REASON_BOUND;
    }
    if (machine->tick == tick && machine->vi.packet_count >=
                                     T64_VIDEO_QUEUE_CAPACITY) {
      return false;
    }
  }
  T64_CHECK(false);
  return false;
}

/* The retail libultra NTSC LAN1 mode: H_START 0x6C, H_END 0x2EC, X_SCALE 0x200,
 * Y_SCALE 0x400, VI_WIDTH 320. Hardware width is (0x2EC - 0x6C) * 0x200 / 1024
 * = 320 and height is ((0x1E0 - 0) / 2) * 0x400 / 1024 = 240. */
static void case_lan1_geometry_320x240(const char *profile_id,
                                       bool expect_source_bytes) {
  t64_machine *machine = create_authored_machine_for_profile(profile_id);
  t64_stop_result stop = T64_STOP_RESULT_INIT_WITH(UINT32_MAX, UINT64_MAX);
  t64_video_packet_info info = T64_VIDEO_PACKET_INFO_INIT;

  if (machine == NULL) return;
  T64_CHECK(seed_full_vi_source(machine, 0u));
  T64_CHECK(configure_vi(machine, 2u, 0u, 320u, 0u, 8u, 15u,
                         UINT32_C(0x006C02EC), UINT32_C(0x000001E0),
                         UINT32_C(0x200), UINT32_C(0x400)));
  T64_CHECK(advance_guest_to_tick(machine, UINT64_C(83), &stop));
  T64_CHECK_INT(t64_video_info(machine, &info), T64_STATUS_OK);
  T64_CHECK_INT(info.width, UINT32_C(320));
  T64_CHECK_INT(info.height, UINT32_C(240));
  T64_CHECK_INT(info.stride_bytes, UINT32_C(1280));
  T64_CHECK_INT(info.packet_bytes, (size_t)307200u);
  if (expect_source_bytes) T64_CHECK_INT(info.source_bytes, (size_t)153600u);
  t64_machine_destroy(machine);
}

int main(void) {
  case_lan1_geometry_320x240(VI_V8_PROFILE_ID, true);
  case_lan1_geometry_320x240(VI_FILTER_PROFILE_ID, false);
  return T64_TEST_FINISH("scanout-scale");
}
