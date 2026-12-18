#define _POSIX_C_SOURCE 200809L

/*
 * Authored regression for the retail-profile state round-trip (Phase 27).
 *
 * The digest walker hashes the header boot address only for the retail profile
 * (core/t64_digest.c), so the retail warm-devices body is four bytes longer
 * than every earlier profile's. The importer's fixed section length and its
 * warm-devices reader did not carry that field, so every retail-profile state
 * container was refused with STATE_FORMAT / SECTION_LENGTH_EXPECTED before the
 * state could be applied.
 *
 * The machine is the same authored 4 MiB image the retail RDP controls use,
 * admitted through the internal CIC seam: the retail profile needs an admitted
 * image and CI never holds the owner image. No path, title, hash or pixel is
 * stored. Before the fix the import is refused; after it the round-trip
 * succeeds and the two machines carry the same canonical digest.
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

/* The published reflected IEEE CRC-32, as the authored retail controls use it. */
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

int main(void) {
  t64_machine *source = create_retail_machine();
  t64_machine *target = NULL;
  t64_state_import_report report = T64_STATE_IMPORT_REPORT_INIT;
  uint8_t source_digest[T64_DIGEST_SIZE];
  uint8_t target_digest[T64_DIGEST_SIZE];
  uint8_t *blob = NULL;
  size_t length = 0u;
  int exit_code = 1;

  if (source == NULL) return 2;
  {
    t64_stop_request request =
        T64_STOP_REQUEST_INIT(T64_STOP_GUEST_TICK, 1000u);
    t64_stop_result result = T64_STOP_RESULT_INIT;

    (void)t64_machine_advance(source, &request, &result);
  }
  if (t64_machine_state_export(source, NULL, 0u, &length) !=
          T64_STATUS_BUFFER_TOO_SMALL ||
      length == 0u) {
    (void)fprintf(stderr, "FAIL: the state length query was refused\n");
    goto done;
  }
  blob = (uint8_t *)malloc(length);
  if (blob == NULL ||
      t64_machine_state_export(source, blob, length, &length) !=
          T64_STATUS_OK) {
    (void)fprintf(stderr, "FAIL: the state export was refused\n");
    goto done;
  }
  target = create_retail_machine();
  if (target == NULL) {
    exit_code = 2;
    goto done;
  }
  if (t64_machine_state_import(target, blob, length, 0u, &report) !=
      T64_STATUS_OK) {
    (void)fprintf(stderr,
                  "FAIL: the retail state import was refused status=%u"
                  " reason=%u section=%u rule=%u position=%llu\n",
                  (unsigned)report.status, report.reason, report.section_id,
                  report.rule, (unsigned long long)report.position);
    goto done;
  }
  if (t64_machine_digest(source, source_digest) != T64_STATUS_OK ||
      t64_machine_digest(target, target_digest) != T64_STATUS_OK ||
      memcmp(source_digest, target_digest, sizeof source_digest) != 0) {
    (void)fprintf(stderr, "FAIL: the imported digest does not match\n");
    goto done;
  }
  (void)puts(
      "PASS: the retail state round-trips with the same canonical digest");
  exit_code = 0;

done:
  free(blob);
  if (target != NULL) t64_machine_destroy(target);
  t64_machine_destroy(source);
  return exit_code;
}
