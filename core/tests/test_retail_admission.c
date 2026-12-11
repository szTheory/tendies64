#line 1 "core/tests/test_retail_admission.c"
/*
 * Retail admission (Phase 22, plan 22-02, BOOT-10).
 *
 * White-box test of the CIC classifier and the transactional retail admission
 * predicate. The production table holds only the five published 32-bit
 * identifiers; authored fixtures are classified through the internal
 * caller-supplied-table seam, never through the public admission path.
 */
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "t64_internal.h"
#include "t64_retail_boot_pins.h"
#include "t64_sha256.h"
#include "t64_test.h"
#include "tendies64/t64_machine.h"

#define MAX_TRACKED_ALLOCATIONS 32u
#define IMAGE_BYTES 4194304u
#define HEADER_WINDOW_BYTES 0x1000u
#define IPL3_WINDOW_OFFSET 0x40u
#define IPL3_WINDOW_BYTES 0xfc0u

typedef struct {
  void *live[MAX_TRACKED_ALLOCATIONS];
  size_t sizes[MAX_TRACKED_ALLOCATIONS];
  size_t allocation_attempts;
  size_t allocation_count;
  size_t release_count;
  size_t outstanding_count;
  size_t release_errors;
} allocator_state;

static bool test_allocate(void *context, size_t size, size_t alignment,
                          t64_host_storage *storage_out) {
  allocator_state *state = (allocator_state *)context;
  void *memory;

  if (state == NULL || storage_out == NULL || alignment == 0u) {
    return false;
  }
  state->allocation_attempts++;
  if (state->allocation_count >= MAX_TRACKED_ALLOCATIONS) {
    return false;
  }
  memory = malloc(size);
  if (memory == NULL || ((uintptr_t)memory % alignment) != 0u) {
    free(memory);
    return false;
  }
  state->live[state->allocation_count] = memory;
  state->sizes[state->allocation_count] = size;
  state->allocation_count++;
  state->outstanding_count++;
  storage_out->data = memory;
  storage_out->capacity = size;
  storage_out->alignment = alignment;
  return true;
}

static void test_release(void *context, t64_host_storage storage) {
  allocator_state *state = (allocator_state *)context;
  size_t i;

  if (state == NULL) {
    return;
  }
  for (i = 0u; i < state->allocation_count; i++) {
    if (state->live[i] == storage.data) {
      state->live[i] = NULL;
      state->release_count++;
      state->outstanding_count--;
      free(storage.data);
      return;
    }
  }
  state->release_errors++;
}

/* A canonical authored image: valid .z64 magic, Boot Address 0x80000400 at
 * 0x08 (recorded, not followed), title text at 0x20, a US game code at
 * 0x3B..0x3E and a deterministic authored IPL3 stub in [0x40, 0x1000). */
static void fill_canonical_image(uint8_t *image, size_t length) {
  size_t i;

  for (i = 0u; i < length; i++) {
    image[i] = (uint8_t)((i * 37u + (i >> 4u) * 11u + 0x53u) & 0xffu);
  }
  image[0] = 0x80u;
  image[1] = 0x37u;
  image[2] = 0x12u;
  image[3] = 0x40u;
  image[0x08u] = 0x80u;
  image[0x09u] = 0x00u;
  image[0x0au] = 0x04u;
  image[0x0bu] = 0x00u;
  for (i = 0u; i < 20u; i++) {
    image[0x20u + i] = (uint8_t)('A' + (i % 26u));
  }
  image[0x3bu] = (uint8_t)'N';
  image[0x3cu] = (uint8_t)'S';
  image[0x3du] = (uint8_t)'M';
  image[0x3eu] = (uint8_t)'E';
  image[0x3fu] = 0u;
}

/* An independent bit-by-bit CRC-32 reference (reflected, 0xEDB88320). */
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

static void case_crc_known_answer(void) {
  static const uint8_t vector[] = {'1', '2', '3', '4', '5',
                                   '6', '7', '8', '9'};
  uint8_t *image = (uint8_t *)malloc(IMAGE_BYTES);

  T64_CHECK_INT(t64_crc32_ieee(vector, sizeof vector), UINT32_C(0xcbf43926));
  T64_CHECK_INT(reference_crc32(vector, sizeof vector),
                UINT32_C(0xcbf43926));
  T64_CHECK(image != NULL);
  if (image != NULL) {
    fill_canonical_image(image, IMAGE_BYTES);
    T64_CHECK_INT(t64_crc32_ieee(image + IPL3_WINDOW_OFFSET,
                                 IPL3_WINDOW_BYTES),
                  reference_crc32(image + IPL3_WINDOW_OFFSET,
                                  IPL3_WINDOW_BYTES));
    free(image);
  }
}

static void case_canonical_lengths(void) {
  static const size_t accepted[] = {4194304u, 8388608u, 12582912u, 16777216u,
                                    25165824u, 33554432u, 67108864u};
  static const size_t refused[] = {4194300u, 4194308u, 1048576u, 134217728u};
  size_t index;

  for (index = 0u; index < sizeof accepted / sizeof accepted[0]; index++) {
    T64_CHECK_INT(t64_retail_length_is_canonical(accepted[index]), 1);
  }
  for (index = 0u; index < sizeof refused / sizeof refused[0]; index++) {
    T64_CHECK_INT(t64_retail_length_is_canonical(refused[index]), 0);
  }
}

static void case_production_table(void) {
  size_t count = 0u;
  const t64_cic_entry *table = t64_rom_cic_production_table(&count);

  T64_CHECK(table != NULL);
  T64_CHECK_INT(count, 5u);
  if (table != NULL && count == 5u) {
    T64_CHECK_INT(table[0].crc32, UINT32_C(0x6170a4a1));
    T64_CHECK_STR(table[0].label, "6101");
    T64_CHECK_INT(table[1].crc32, UINT32_C(0x90bb6cb5));
    T64_CHECK_STR(table[1].label, "6102");
    T64_CHECK_INT(table[2].crc32, UINT32_C(0x0b050ee0));
    T64_CHECK_STR(table[2].label, "6103");
    T64_CHECK_INT(table[3].crc32, UINT32_C(0x98bc2c86));
    T64_CHECK_STR(table[3].label, "6105");
    T64_CHECK_INT(table[4].crc32, UINT32_C(0xacc8580a));
    T64_CHECK_STR(table[4].label, "6106");
  }
}

static void case_classifier(void) {
  uint8_t *image = (uint8_t *)malloc(IMAGE_BYTES);
  t64_cic_entry authored[1];
  t64_cic_entry unknown[1];
  t64_retail_metadata metadata;

  T64_CHECK(image != NULL);
  if (image == NULL) {
    return;
  }
  fill_canonical_image(image, IMAGE_BYTES);
  authored[0].crc32 =
      reference_crc32(image + IPL3_WINDOW_OFFSET, IPL3_WINDOW_BYTES);
  authored[0].label = "authored";
  unknown[0].crc32 = authored[0].crc32 ^ UINT32_C(1);
  unknown[0].label = "authored";

  (void)memset(&metadata, 0xa5, sizeof metadata);
  T64_CHECK_INT(t64_rom_retail_classify_with_table(
                    image, IMAGE_BYTES, authored, 1u, &metadata, NULL),
                T64_RETAIL_ROM_OK);
  T64_CHECK_STR(metadata.cic_label, "authored");
  T64_CHECK_STR(metadata.region_label, "US");

  (void)memset(&metadata, 0xa5, sizeof metadata);
  T64_CHECK_INT(t64_rom_retail_classify_with_table(
                    image, IMAGE_BYTES, unknown, 1u, &metadata, NULL),
                T64_RETAIL_ROM_UNKNOWN_CIC);
  T64_CHECK(metadata.cic_label == NULL);
  T64_CHECK_STR(metadata.region_label, "US");

  /* The production table never holds the authored value. */
  T64_CHECK_INT(t64_rom_retail_classify(image, IMAGE_BYTES, &metadata, NULL),
                T64_RETAIL_ROM_UNKNOWN_CIC);

  /* A NULL or empty table is not a classifier input. */
  T64_CHECK_INT(t64_rom_retail_classify_with_table(
                    image, IMAGE_BYTES, NULL, 1u, NULL, NULL),
                T64_RETAIL_ROM_MALFORMED);
  T64_CHECK_INT(t64_rom_retail_classify_with_table(
                    image, IMAGE_BYTES, authored, 0u, NULL, NULL),
                T64_RETAIL_ROM_MALFORMED);

  /* Non-canonical lengths. */
  T64_CHECK_INT(
      t64_rom_retail_classify_with_table(image, IMAGE_BYTES - 4u, authored, 1u,
                                         NULL, NULL),
      T64_RETAIL_ROM_MALFORMED);
  T64_CHECK_INT(
      t64_rom_retail_classify_with_table(image, IMAGE_BYTES + 4u, authored, 1u,
                                         NULL, NULL),
      T64_RETAIL_ROM_MALFORMED);

  /* Unrecognized byte order. */
  image[0] = 0x00u;
  T64_CHECK_INT(
      t64_rom_retail_classify_with_table(image, IMAGE_BYTES, authored, 1u,
                                         NULL, NULL),
      T64_RETAIL_ROM_MALFORMED);
  fill_canonical_image(image, IMAGE_BYTES);

  /* PAL destination (0x3E) is refused. */
  image[0x3eu] = (uint8_t)'P';
  T64_CHECK_INT(
      t64_rom_retail_classify_with_table(image, IMAGE_BYTES, authored, 1u,
                                         NULL, NULL),
      T64_RETAIL_ROM_MALFORMED);
  fill_canonical_image(image, IMAGE_BYTES);

  /* Japanese destination is refused. */
  image[0x3eu] = (uint8_t)'J';
  T64_CHECK_INT(
      t64_rom_retail_classify_with_table(image, IMAGE_BYTES, authored, 1u,
                                         NULL, NULL),
      T64_RETAIL_ROM_MALFORMED);
  fill_canonical_image(image, IMAGE_BYTES);

  /* Non-Game-Pak category (0x3B) is refused. */
  image[0x3bu] = (uint8_t)'X';
  T64_CHECK_INT(
      t64_rom_retail_classify_with_table(image, IMAGE_BYTES, authored, 1u,
                                         NULL, NULL),
      T64_RETAIL_ROM_MALFORMED);
  free(image);
}

static void case_lifecycle(void) {
  const t64_profile_descriptor *profile = NULL;
  allocator_state state = {0};
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, &state);
  t64_machine *machine = NULL;

  T64_CHECK_INT(t64_profile_lookup(T64_RETAIL_PROFILE_ID, &profile),
                T64_STATUS_OK);
  T64_CHECK(profile != NULL);
  if (profile == NULL) {
    return;
  }
  T64_CHECK_INT(
      t64_machine_create(
          &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(&host,
                                                                  profile),
          &machine),
      T64_STATUS_OK);
  T64_CHECK(machine != NULL);
  if (machine != NULL) {
    t64_machine_destroy(machine);
  }
  T64_CHECK_INT(state.release_errors, 0u);
  T64_CHECK_INT(state.outstanding_count, 0u);
}

static t64_machine *create_retail_machine(const t64_host_allocator *host) {
  const t64_profile_descriptor *profile = NULL;
  t64_machine *machine = NULL;

  if (t64_profile_lookup(T64_RETAIL_PROFILE_ID, &profile) != T64_STATUS_OK ||
      profile == NULL) {
    return NULL;
  }
  if (t64_machine_create(
          &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(host,
                                                                  profile),
          &machine) != T64_STATUS_OK) {
    return NULL;
  }
  return machine;
}

static bool digest_is_nonzero(const uint8_t digest[T64_DIGEST_SIZE]) {
  size_t index;

  for (index = 0u; index < T64_DIGEST_SIZE; index++) {
    if (digest[index] != 0u) {
      return true;
    }
  }
  return false;
}

/* Apply (or undo) the .n64 byte-swapped encoding in place. */
static void encode_byte_swapped(uint8_t *image, size_t length) {
  size_t i;

  for (i = 0u; i + 1u < length; i += 2u) {
    uint8_t first = image[i];

    image[i] = image[i + 1u];
    image[i + 1u] = first;
  }
}

/* Apply (or undo) the .v64 word-reversed encoding in place. */
static void encode_word_reversed(uint8_t *image, size_t length) {
  size_t i;

  for (i = 0u; i + 3u < length; i += 4u) {
    uint8_t first = image[i];
    uint8_t second = image[i + 1u];

    image[i] = image[i + 3u];
    image[i + 1u] = image[i + 2u];
    image[i + 2u] = second;
    image[i + 3u] = first;
  }
}

/* Every refusal through the public entry returns T64_STATUS_INVALID_ROM and
 * leaves the machine digest, content digest, image size, header, profile hash
 * and allocator counts untouched. */
static void check_retail_refusal_unchanged(t64_machine *machine,
                                           allocator_state *allocator,
                                           const uint8_t *bytes,
                                           size_t length) {
  uint8_t machine_before[T64_DIGEST_SIZE];
  uint8_t machine_after[T64_DIGEST_SIZE];
  uint8_t content_before[T64_DIGEST_SIZE];
  uint8_t content_after[T64_DIGEST_SIZE];
  uint8_t profile_before[T64_DIGEST_SIZE];
  uint8_t profile_after[T64_DIGEST_SIZE];
  uint8_t header_before[T64_ROM_HEADER_BYTES];
  uint8_t header_after[T64_ROM_HEADER_BYTES];
  size_t header_length_before = 0u;
  size_t header_length_after = 0u;
  size_t size_before = 0u;
  size_t size_after = 0u;
  size_t attempts_before = allocator->allocation_attempts;
  size_t releases_before = allocator->release_count;
  size_t outstanding_before = allocator->outstanding_count;

  T64_CHECK_INT(t64_machine_digest(machine, machine_before), T64_STATUS_OK);
  T64_CHECK_INT(t64_machine_content_digest(machine, content_before),
                T64_STATUS_OK);
  T64_CHECK_INT(t64_machine_rom_size(machine, &size_before), T64_STATUS_OK);
  T64_CHECK_INT(t64_machine_rom_header(machine, header_before,
                                       sizeof header_before,
                                       &header_length_before),
                T64_STATUS_OK);
  T64_CHECK_INT(t64_profile_hash(&machine->profile, profile_before),
                T64_STATUS_OK);

  T64_CHECK_INT(t64_machine_admit_rom(machine, bytes, length),
                T64_STATUS_INVALID_ROM);

  T64_CHECK_INT(t64_machine_digest(machine, machine_after), T64_STATUS_OK);
  T64_CHECK_INT(t64_machine_content_digest(machine, content_after),
                T64_STATUS_OK);
  T64_CHECK_INT(t64_machine_rom_size(machine, &size_after), T64_STATUS_OK);
  T64_CHECK_INT(t64_machine_rom_header(machine, header_after,
                                       sizeof header_after,
                                       &header_length_after),
                T64_STATUS_OK);
  T64_CHECK_INT(t64_profile_hash(&machine->profile, profile_after),
                T64_STATUS_OK);

  T64_CHECK(memcmp(machine_before, machine_after, sizeof machine_before) == 0);
  T64_CHECK(memcmp(content_before, content_after, sizeof content_before) == 0);
  T64_CHECK(memcmp(profile_before, profile_after, sizeof profile_before) == 0);
  T64_CHECK(memcmp(header_before, header_after, sizeof header_before) == 0);
  T64_CHECK_INT(header_length_before, header_length_after);
  T64_CHECK_INT(size_before, size_after);
  T64_CHECK_INT(allocator->allocation_attempts, attempts_before);
  T64_CHECK_INT(allocator->release_count, releases_before);
  T64_CHECK_INT(allocator->outstanding_count, outstanding_before);
}

static void case_refusal_matrix(void) {
  allocator_state allocator_data = {0};
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, &allocator_data);
  uint8_t *image = (uint8_t *)malloc(IMAGE_BYTES + 16u);
  t64_cic_entry authored[1];
  t64_machine *machine;
  uint8_t z64_digest[T64_DIGEST_SIZE];
  uint8_t variant_digest[T64_DIGEST_SIZE];

  T64_CHECK(image != NULL);
  if (image == NULL) {
    return;
  }
  fill_canonical_image(image, IMAGE_BYTES);
  authored[0].crc32 =
      reference_crc32(image + IPL3_WINDOW_OFFSET, IPL3_WINDOW_BYTES);
  authored[0].label = "authored";
  machine = create_retail_machine(&host);
  T64_CHECK(machine != NULL);
  if (machine == NULL) {
    free(image);
    return;
  }
  T64_CHECK_INT(t64_internal_admit_rom_with_cic_table(
                    machine, image, IMAGE_BYTES, authored, 1u),
                T64_STATUS_OK);
  T64_CHECK_INT(t64_machine_content_digest(machine, z64_digest),
                T64_STATUS_OK);

  /* Wrong magic: no recognized byte order. */
  image[0] = 0x00u;
  check_retail_refusal_unchanged(machine, &allocator_data, image, IMAGE_BYTES);
  image[0] = 0x80u;

  /* 4 MiB + 4: inside the profile bounds, not a canonical length. */
  check_retail_refusal_unchanged(machine, &allocator_data, image,
                                 IMAGE_BYTES + 4u);

  /* Below the profile minimum: preflight refuses before any read. */
  check_retail_refusal_unchanged(machine, &allocator_data, image, 64u);

  /* Odd length: the 4-byte alignment rule refuses it. */
  check_retail_refusal_unchanged(machine, &allocator_data, image,
                                 IMAGE_BYTES + 1u);

  /* Above the 64 MiB profile maximum: the length check short-circuits before
   * any byte of the short buffer is read. */
  check_retail_refusal_unchanged(
      machine, &allocator_data, image,
      (size_t)T64_RETAIL_ROM_MAX_BYTES + 4u);

  /* PAL destination (0x3E). */
  image[0x3eu] = (uint8_t)'P';
  check_retail_refusal_unchanged(machine, &allocator_data, image, IMAGE_BYTES);
  image[0x3eu] = (uint8_t)'E';

  /* Non-Game-Pak category (0x3B). */
  image[0x3bu] = (uint8_t)'X';
  check_retail_refusal_unchanged(machine, &allocator_data, image, IMAGE_BYTES);
  image[0x3bu] = (uint8_t)'N';

  /* Unknown CIC: the authored stub is mutated, so the production table has no
   * match. */
  image[IPL3_WINDOW_OFFSET] ^= 0xffu;
  check_retail_refusal_unchanged(machine, &allocator_data, image, IMAGE_BYTES);
  image[IPL3_WINDOW_OFFSET] ^= 0xffu;

  /* Input storage overlapping the machine's own storage. */
  check_retail_refusal_unchanged(
      machine, &allocator_data, (const uint8_t *)machine->machine_storage.data,
      IMAGE_BYTES);

  /* The admitted image is still the .z64 content digest. */
  T64_CHECK_INT(t64_machine_content_digest(machine, variant_digest),
                T64_STATUS_OK);
  T64_CHECK(memcmp(z64_digest, variant_digest, sizeof z64_digest) == 0);
  t64_machine_destroy(machine);

  /* .n64 and .v64 encodings of the same image normalize to the same content
   * digest as the .z64 form through the internal seam. */
  encode_byte_swapped(image, IMAGE_BYTES);
  machine = create_retail_machine(&host);
  T64_CHECK(machine != NULL);
  if (machine != NULL) {
    T64_CHECK_INT(t64_internal_admit_rom_with_cic_table(
                      machine, image, IMAGE_BYTES, authored, 1u),
                  T64_STATUS_OK);
    T64_CHECK_INT(t64_machine_content_digest(machine, variant_digest),
                  T64_STATUS_OK);
    T64_CHECK(memcmp(z64_digest, variant_digest, sizeof z64_digest) == 0);
    t64_machine_destroy(machine);
  }
  encode_byte_swapped(image, IMAGE_BYTES);

  encode_word_reversed(image, IMAGE_BYTES);
  machine = create_retail_machine(&host);
  T64_CHECK(machine != NULL);
  if (machine != NULL) {
    T64_CHECK_INT(t64_internal_admit_rom_with_cic_table(
                      machine, image, IMAGE_BYTES, authored, 1u),
                  T64_STATUS_OK);
    T64_CHECK_INT(t64_machine_content_digest(machine, variant_digest),
                  T64_STATUS_OK);
    T64_CHECK(memcmp(z64_digest, variant_digest, sizeof z64_digest) == 0);
    t64_machine_destroy(machine);
  }
  encode_word_reversed(image, IMAGE_BYTES);

  T64_CHECK_INT(allocator_data.release_errors, 0u);
  T64_CHECK_INT(allocator_data.outstanding_count, 0u);
  free(image);
}

/* The refusal matrix reports exactly one distinct internal reason per defect:
 * ORDER for an unknown header, LENGTH for a non-canonical length, REGION for a
 * PAL destination or a non-Game-Pak category, CIC for an unknown CRC and NONE
 * for the authored match. */
static void case_reason_matrix(void) {
  uint8_t *image = (uint8_t *)malloc(IMAGE_BYTES);
  t64_cic_entry authored[1];
  t64_retail_refusal refusal;

  T64_CHECK(image != NULL);
  if (image == NULL) {
    return;
  }
  fill_canonical_image(image, IMAGE_BYTES);
  authored[0].crc32 =
      reference_crc32(image + IPL3_WINDOW_OFFSET, IPL3_WINDOW_BYTES);
  authored[0].label = "authored";

  /* The authored match admits with no refusal. */
  refusal = (t64_retail_refusal)0x7f;
  T64_CHECK_INT(t64_rom_retail_classify_with_table(
                    image, IMAGE_BYTES, authored, 1u, NULL, &refusal),
                T64_RETAIL_ROM_OK);
  T64_CHECK_INT(refusal, T64_RETAIL_REFUSAL_NONE);

  /* Unrecognized byte order. */
  image[0] = 0x00u;
  refusal = T64_RETAIL_REFUSAL_NONE;
  T64_CHECK_INT(t64_rom_retail_classify_with_table(
                    image, IMAGE_BYTES, authored, 1u, NULL, &refusal),
                T64_RETAIL_ROM_MALFORMED);
  T64_CHECK_INT(refusal, T64_RETAIL_REFUSAL_ORDER);
  fill_canonical_image(image, IMAGE_BYTES);

  /* A non-canonical length (4 MiB + 4 bytes) is LENGTH, distinguishable from
   * an unrecognized order even though both are malformed. */
  refusal = T64_RETAIL_REFUSAL_NONE;
  T64_CHECK_INT(t64_rom_retail_classify_with_table(
                    image, IMAGE_BYTES + 4u, authored, 1u, NULL, &refusal),
                T64_RETAIL_ROM_MALFORMED);
  T64_CHECK_INT(refusal, T64_RETAIL_REFUSAL_LENGTH);

  /* PAL destination. */
  image[0x3eu] = (uint8_t)'P';
  refusal = T64_RETAIL_REFUSAL_NONE;
  T64_CHECK_INT(t64_rom_retail_classify_with_table(
                    image, IMAGE_BYTES, authored, 1u, NULL, &refusal),
                T64_RETAIL_ROM_MALFORMED);
  T64_CHECK_INT(refusal, T64_RETAIL_REFUSAL_REGION);
  fill_canonical_image(image, IMAGE_BYTES);

  /* Non-Game-Pak category. */
  image[0x3bu] = (uint8_t)'X';
  refusal = T64_RETAIL_REFUSAL_NONE;
  T64_CHECK_INT(t64_rom_retail_classify_with_table(
                    image, IMAGE_BYTES, authored, 1u, NULL, &refusal),
                T64_RETAIL_ROM_MALFORMED);
  T64_CHECK_INT(refusal, T64_RETAIL_REFUSAL_REGION);
  fill_canonical_image(image, IMAGE_BYTES);

  /* Unknown CIC: the authored stub is mutated, so no table row matches. */
  image[IPL3_WINDOW_OFFSET] ^= 0xffu;
  refusal = T64_RETAIL_REFUSAL_NONE;
  T64_CHECK_INT(t64_rom_retail_classify_with_table(
                    image, IMAGE_BYTES, authored, 1u, NULL, &refusal),
                T64_RETAIL_ROM_UNKNOWN_CIC);
  T64_CHECK_INT(refusal, T64_RETAIL_REFUSAL_CIC);

  /* The labels are the exact stable lowercase strings; an unknown value is
   * reported as order rather than mistaken for a match. */
  T64_CHECK_STR(t64_retail_refusal_label(T64_RETAIL_REFUSAL_NONE), "none");
  T64_CHECK_STR(t64_retail_refusal_label(T64_RETAIL_REFUSAL_ORDER), "order");
  T64_CHECK_STR(t64_retail_refusal_label(T64_RETAIL_REFUSAL_LENGTH), "length");
  T64_CHECK_STR(t64_retail_refusal_label(T64_RETAIL_REFUSAL_REGION), "region");
  T64_CHECK_STR(t64_retail_refusal_label(T64_RETAIL_REFUSAL_CIC), "cic");
  T64_CHECK_STR(t64_retail_refusal_label((t64_retail_refusal)99), "order");
  free(image);
}

static void case_seam_and_public_refusal(void) {
  allocator_state allocator_data = {0};
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, &allocator_data);
  uint8_t *image = (uint8_t *)malloc(IMAGE_BYTES);
  t64_cic_entry authored[1];
  t64_machine *machine;
  uint8_t digest[T64_DIGEST_SIZE];
  size_t rom_size = 0u;

  T64_CHECK(image != NULL);
  if (image == NULL) {
    return;
  }
  fill_canonical_image(image, IMAGE_BYTES);
  authored[0].crc32 =
      reference_crc32(image + IPL3_WINDOW_OFFSET, IPL3_WINDOW_BYTES);
  authored[0].label = "authored";
  machine = create_retail_machine(&host);
  T64_CHECK(machine != NULL);
  if (machine != NULL) {
    /* The internal seam admits the authored image under its own table. */
    T64_CHECK_INT(t64_internal_admit_rom_with_cic_table(
                      machine, image, IMAGE_BYTES, authored, 1u),
                  T64_STATUS_OK);
    T64_CHECK_INT(t64_machine_content_digest(machine, digest), T64_STATUS_OK);
    T64_CHECK(digest_is_nonzero(digest));
    T64_CHECK_INT(t64_machine_rom_size(machine, &rom_size), T64_STATUS_OK);
    T64_CHECK_INT(rom_size, IMAGE_BYTES);

    /* The public path passes only the production table, so the same bytes are
     * an unknown CIC there. */
    T64_CHECK_INT(t64_machine_admit_rom(machine, image, IMAGE_BYTES),
                  T64_STATUS_INVALID_ROM);
    /* A NULL or empty caller table is refused before any state change. */
    T64_CHECK_INT(t64_internal_admit_rom_with_cic_table(
                      machine, image, IMAGE_BYTES, NULL, 0u),
                  T64_STATUS_INVALID_ARGUMENT);
    T64_CHECK_INT(t64_internal_admit_rom_with_cic_table(
                      machine, image, IMAGE_BYTES, authored, 0u),
                  T64_STATUS_INVALID_ARGUMENT);
    t64_machine_destroy(machine);
  }
  T64_CHECK_INT(allocator_data.release_errors, 0u);
  T64_CHECK_INT(allocator_data.outstanding_count, 0u);
  free(image);
}

int main(void) {
  case_crc_known_answer();
  case_canonical_lengths();
  case_production_table();
  case_classifier();
  case_reason_matrix();
  case_lifecycle();
  case_seam_and_public_refusal();
  case_refusal_matrix();
  return T64_TEST_FINISH("unit.core.retail-admission");
}
