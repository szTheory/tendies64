/*
 * Plan 17-24 (Option 2 deviation): candidate-path PIF-RAM digest coverage.
 *
 * The plan named core/tests/test_phase17_admission.c, but that file is sealed
 * by the independent review recorded in docs/evidence/phase17-review-pin-correction.json
 * and the Phase 17 fixture generator refuses any change to it. This separate,
 * unpinned white-box test carries the two candidate-path assertions instead:
 *
 *   1. A PIF RAM window write (0x1fc007fc) on the real admitted Phase 17 ROM
 *      changes the canonical machine digest, proving the bytes flow through the
 *      already-hashed si.pif_ram with no new digest walker entry.
 *   2. A shipped profile that shares the 14/22/27 tuple but a different profile
 *      id (ntsc-cart-4m-openipl3-rdram-b-t1-si-v3) still gets BUS_UNSUPPORTED at
 *      the window and its canonical digest is unchanged.
 *
 * This does not replace test_phase17_admission and makes no requirement change.
 */

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "t64_internal.h"
#include "t64_phase17_boot_pins.h"
#include "t64_test.h"

#define OLD_PROFILE_ID "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3"
#define OLD_ROM_ENV "T64_TEST_IPL3_PATH"
#define T64_PHASE17_ROM_MAX_BYTES (T64_PHASE17_ROM_BYTES + 1u)

typedef struct {
  size_t outstanding;
} allocator_state;

static bool test_allocate(void *context, size_t size, size_t alignment,
                          t64_host_storage *storage_out) {
  allocator_state *state = (allocator_state *)context;
  void *data;

  if (state == NULL || storage_out == NULL || size == 0u || alignment == 0u) {
    return false;
  }
  data = malloc(size);
  if (data == NULL || ((uintptr_t)data % alignment) != 0u) {
    free(data);
    return false;
  }
  storage_out->data = data;
  storage_out->capacity = size;
  storage_out->alignment = alignment;
  state->outstanding++;
  return true;
}

static void test_release(void *context, t64_host_storage storage) {
  allocator_state *state = (allocator_state *)context;

  if (state != NULL && storage.data != NULL) {
    free(storage.data);
    state->outstanding--;
  }
}

static bool read_bounded_file(const char *path, size_t maximum,
                              uint8_t **bytes_out, size_t *length_out) {
  FILE *file;
  long size;
  uint8_t *bytes;
  bool read_ok;

  if (path == NULL || bytes_out == NULL || length_out == NULL) {
    return false;
  }
  file = fopen(path, "rb");
  if (file == NULL) {
    return false;
  }
  if (fseek(file, 0L, SEEK_END) != 0 || (size = ftell(file)) < 0L ||
      (unsigned long)size > (unsigned long)maximum ||
      fseek(file, 0L, SEEK_SET) != 0) {
    fclose(file);
    return false;
  }
  bytes = (uint8_t *)malloc(size == 0L ? 1u : (size_t)size);
  if (bytes == NULL) {
    fclose(file);
    return false;
  }
  read_ok = size == 0L || fread(bytes, 1u, (size_t)size, file) == (size_t)size;
  if (read_ok && fgetc(file) != EOF) {
    read_ok = false;
  }
  if (ferror(file) != 0) {
    read_ok = false;
  }
  if (fclose(file) != 0) {
    read_ok = false;
  }
  if (!read_ok) {
    free(bytes);
    return false;
  }
  *bytes_out = bytes;
  *length_out = (size_t)size;
  return true;
}

static t64_machine *create_machine(const t64_profile_descriptor *profile,
                                   allocator_state *state) {
  const t64_host_allocator allocator =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, state);
  t64_machine *machine = NULL;

  T64_CHECK_INT(t64_machine_create(
                    &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(
                        &allocator, profile),
                    &machine),
                T64_STATUS_OK);
  T64_CHECK(machine != NULL);
  return machine;
}

static void test_phase17_pif_digest(const char *candidate_path) {
  const t64_profile_descriptor *profile = NULL;
  const t64_profile_descriptor *si_v3 = NULL;
  const char *old_rom_path = getenv(OLD_ROM_ENV);
  allocator_state new_allocator = {0u};
  allocator_state old_allocator = {0u};
  t64_machine *new_machine = NULL;
  t64_machine *old_machine = NULL;
  uint8_t *candidate = NULL;
  uint8_t *old_rom = NULL;
  size_t candidate_length = 0u;
  size_t old_rom_length = 0u;
  uint8_t digest_before[T64_DIGEST_SIZE];
  uint8_t digest_after[T64_DIGEST_SIZE];
  uint32_t value = 0u;

  if (!read_bounded_file(candidate_path, T64_PHASE17_ROM_BYTES, &candidate,
                         &candidate_length) ||
      candidate_length != (size_t)T64_PHASE17_ROM_BYTES || old_rom_path == NULL ||
      !read_bounded_file(old_rom_path, T64_PHASE17_ROM_BYTES, &old_rom,
                         &old_rom_length)) {
    fprintf(stderr,
            "--candidate requires the exact Phase 17 ROM and %s for the "
            "same-tuple control\n",
            OLD_ROM_ENV);
    goto done;
  }
  T64_CHECK_INT(t64_profile_lookup(T64_PHASE17_PROFILE_ID, &profile),
                T64_STATUS_OK);
  T64_CHECK_INT(t64_profile_lookup(OLD_PROFILE_ID, &si_v3), T64_STATUS_OK);
  if (profile == NULL || si_v3 == NULL) {
    goto done;
  }

  /* 1. Real admitted Phase 17 ROM: the PIF window write changes the digest. */
  new_machine = create_machine(profile, &new_allocator);
  if (new_machine == NULL) {
    goto done;
  }
  T64_CHECK_INT(t64_machine_admit_rom(new_machine, candidate,
                                      candidate_length),
                T64_STATUS_OK);
  T64_CHECK_INT(t64_machine_digest(new_machine, digest_before),
                T64_STATUS_OK);
  T64_CHECK_INT(t64_machine_bus_write(new_machine, UINT32_C(0x1fc007fc), 4u,
                                      UINT32_C(0x08)),
                T64_STATUS_OK);
  T64_CHECK_INT(t64_machine_bus_read(new_machine, UINT32_C(0x1fc007fc), 4u,
                                     &value),
                T64_STATUS_OK);
  T64_CHECK_INT(value, UINT32_C(0x08));
  T64_CHECK_INT(t64_machine_digest(new_machine, digest_after), T64_STATUS_OK);
  T64_CHECK(memcmp(digest_before, digest_after, sizeof digest_before) != 0);

  /* 2. Same tuple, different id (si-v3): the window stays refused and the
   * canonical digest is unchanged by the refusal. */
  old_machine = create_machine(si_v3, &old_allocator);
  if (old_machine == NULL) {
    goto done;
  }
  T64_CHECK_INT(t64_machine_admit_rom(old_machine, old_rom, old_rom_length),
                T64_STATUS_OK);
  T64_CHECK_INT(t64_machine_digest(old_machine, digest_before), T64_STATUS_OK);
  T64_CHECK_INT(t64_machine_bus_write(old_machine, UINT32_C(0x1fc007fc), 4u,
                                      UINT32_C(0x11)),
                T64_STATUS_BUS_UNSUPPORTED);
  T64_CHECK_INT(t64_machine_bus_read(old_machine, UINT32_C(0x1fc007fc), 4u,
                                     &value),
                T64_STATUS_BUS_UNSUPPORTED);
  T64_CHECK_INT(t64_machine_digest(old_machine, digest_after), T64_STATUS_OK);
  T64_CHECK(memcmp(digest_before, digest_after, sizeof digest_before) == 0);

done:
  if (new_machine != NULL) {
    t64_machine_destroy(new_machine);
  }
  if (old_machine != NULL) {
    t64_machine_destroy(old_machine);
  }
  T64_CHECK_INT(new_allocator.outstanding, 0u);
  T64_CHECK_INT(old_allocator.outstanding, 0u);
  free(candidate);
  free(old_rom);
}

int main(int argc, char **argv) {
  if (argc == 3 && strcmp(argv[1], "--candidate") == 0) {
    test_phase17_pif_digest(argv[2]);
    return T64_TEST_FINISH("unit.core.phase17-pif-digest");
  }
  fprintf(stderr, "usage: %s --candidate PATH\n", argv[0]);
  return EXIT_FAILURE;
}
