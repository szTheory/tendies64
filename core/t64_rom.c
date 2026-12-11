#include "t64_internal.h"

#include "t64_sha256.h"

#include <string.h>

#define IPL3_WINDOW_OFFSET 0x40u
#define IPL3_WINDOW_END 0x1000u

typedef enum {
  T64_ROM_ORDER_BIG_ENDIAN,
  T64_ROM_ORDER_BYTE_SWAPPED,
  T64_ROM_ORDER_WORD_REVERSED
} t64_rom_order;

static bool range_is_disjoint(t64_address_range candidate,
                              t64_host_storage storage, bool storage_present) {
  t64_address_range owned;

  if (!storage_present) {
    return true;
  }
  return t64_internal_make_range(storage.data, storage.capacity, &owned) &&
         !t64_internal_ranges_overlap(candidate, owned);
}

static bool candidate_is_disjoint(t64_address_range candidate,
                                  t64_host_storage machine_storage,
                                  t64_host_storage current_image_storage,
                                  bool has_current_image,
                                  t64_address_range input_range) {
  return range_is_disjoint(candidate, machine_storage, true) &&
         range_is_disjoint(candidate, current_image_storage,
                           has_current_image) &&
         !t64_internal_ranges_overlap(candidate, input_range);
}

static void release_invalid_distinct_storage(
    const t64_host_allocator *allocator, t64_host_storage storage,
    size_t required,
    t64_host_storage machine_storage, t64_host_storage current_image_storage,
    bool has_current_image, t64_address_range input_range) {
  t64_address_range returned_range;
  t64_address_range requested_range;

  if (storage.data != NULL && allocator != NULL && allocator->release != NULL &&
      t64_internal_make_range(storage.data, storage.capacity, &returned_range) &&
      t64_internal_make_range(storage.data, required, &requested_range) &&
      candidate_is_disjoint(returned_range, machine_storage,
                            current_image_storage, has_current_image,
                            input_range) &&
      candidate_is_disjoint(requested_range, machine_storage,
                            current_image_storage, has_current_image,
                            input_range)) {
    /* The core is the caller of t64_host_storage (DR-06, W-1). */
    storage.struct_size = T64_HOST_STORAGE_V1_SIZE;
    allocator->release(allocator->context, storage);
  }
}

static bool detect_order(const uint8_t *bytes, t64_rom_order *order_out) {
  static const uint8_t big_endian[4] = {0x80u, 0x37u, 0x12u, 0x40u};
  static const uint8_t byte_swapped[4] = {0x37u, 0x80u, 0x40u, 0x12u};
  static const uint8_t word_reversed[4] = {0x40u, 0x12u, 0x37u, 0x80u};

  if (memcmp(bytes, big_endian, sizeof big_endian) == 0) {
    *order_out = T64_ROM_ORDER_BIG_ENDIAN;
    return true;
  }
  if (memcmp(bytes, byte_swapped, sizeof byte_swapped) == 0) {
    *order_out = T64_ROM_ORDER_BYTE_SWAPPED;
    return true;
  }
  if (memcmp(bytes, word_reversed, sizeof word_reversed) == 0) {
    *order_out = T64_ROM_ORDER_WORD_REVERSED;
    return true;
  }
  return false;
}

static void normalize_image(const uint8_t *input, uint8_t *canonical,
                            size_t length, t64_rom_order order) {
  size_t i;

  if (order == T64_ROM_ORDER_BIG_ENDIAN) {
    (void)memcpy(canonical, input, length);
  } else if (order == T64_ROM_ORDER_BYTE_SWAPPED) {
    for (i = 0u; i < length; i += 2u) {
      canonical[i] = input[i + 1u];
      canonical[i + 1u] = input[i];
    }
  } else {
    for (i = 0u; i < length; i += 4u) {
      canonical[i] = input[i + 3u];
      canonical[i + 1u] = input[i + 2u];
      canonical[i + 2u] = input[i + 1u];
      canonical[i + 3u] = input[i];
    }
  }
}

static void parse_header(const uint8_t canonical[T64_ROM_HEADER_BYTES],
                         t64_rom_candidate *candidate) {
  size_t i;

  for (i = 0u; i < T64_ROM_HEADER_BYTES; i++) {
    candidate->header[i] = canonical[i];
  }
  for (i = 0u; i < T64_ROM_TITLE_BYTES; i++) {
    candidate->title[i] = canonical[0x20u + i];
  }
  for (i = 0u; i < T64_ROM_GAME_CODE_BYTES; i++) {
    candidate->game_code[i] = canonical[0x3bu + i];
  }
  candidate->version = canonical[0x3fu];
}

static void hash_image(const uint8_t *canonical, size_t length,
                       uint8_t digest_out[T64_DIGEST_SIZE]) {
  t64_sha256_ctx context;

  t64_sha256_init(&context);
  t64_sha256_update(&context, canonical, length);
  t64_sha256_final(&context, digest_out);
}

uint32_t t64_crc32_ieee(const uint8_t *bytes, size_t length) {
  uint32_t crc = UINT32_C(0xffffffff);
  size_t index;
  unsigned bit;

  if (bytes == NULL) {
    return 0u;
  }
  for (index = 0u; index < length; index++) {
    crc ^= (uint32_t)bytes[index];
    for (bit = 0u; bit < 8u; bit++) {
      /* 0u - 1u is the unsigned all-ones mask when the low bit is set. */
      crc = (crc >> 1u) ^ (UINT32_C(0xedb88320) & (0u - (crc & 1u)));
    }
  }
  return ~crc;
}

bool t64_retail_length_is_canonical(size_t length) {
  switch (length) {
    case 4194304u:
    case 8388608u:
    case 12582912u:
    case 16777216u:
    case 25165824u:
    case 33554432u:
    case 67108864u:
      return true;
    default:
      return false;
  }
}

/* Published CIC identification CRCs of the IPL3 window [0x40, 0x1000), from
 * n64dev.org/n64crc.html and n64brew CIC-NUS. Only these five 32-bit
 * identifiers and labels are stored: no IPL3, PIF or firmware bytes. */
static const t64_cic_entry production_cic_table[] = {
    {UINT32_C(0x6170a4a1), "6101"},
    {UINT32_C(0x90bb6cb5), "6102"},
    {UINT32_C(0x0b050ee0), "6103"},
    {UINT32_C(0x98bc2c86), "6105"},
    {UINT32_C(0xacc8580a), "6106"},
};

const t64_cic_entry *t64_rom_cic_production_table(size_t *count_out) {
  if (count_out != NULL) {
    *count_out = sizeof production_cic_table / sizeof production_cic_table[0];
  }
  return production_cic_table;
}

/* Byte i of the image as it appears after normalization to big endian. The
 * reader avoids materializing the 0x1000-byte header window on the stack. */
static uint8_t canonical_byte(const uint8_t *bytes, size_t index,
                              t64_rom_order order) {
  if (order == T64_ROM_ORDER_BIG_ENDIAN) {
    return bytes[index];
  }
  if (order == T64_ROM_ORDER_BYTE_SWAPPED) {
    return bytes[index ^ 1u];
  }
  return bytes[index ^ 3u];
}

/* CRC-32 of the normalized [0x40, 0x1000) window, read in canonical order. */
static uint32_t canonical_window_crc(const uint8_t *bytes,
                                     t64_rom_order order) {
  uint32_t crc = UINT32_C(0xffffffff);
  size_t index;
  unsigned bit;

  for (index = IPL3_WINDOW_OFFSET; index < IPL3_WINDOW_END; index++) {
    crc ^= (uint32_t)canonical_byte(bytes, index, order);
    for (bit = 0u; bit < 8u; bit++) {
      crc = (crc >> 1u) ^ (UINT32_C(0xedb88320) & (0u - (crc & 1u)));
    }
  }
  return ~crc;
}

const char *t64_retail_refusal_label(t64_retail_refusal refusal) {
  switch (refusal) {
    case T64_RETAIL_REFUSAL_NONE:
      return "none";
    case T64_RETAIL_REFUSAL_ORDER:
      return "order";
    case T64_RETAIL_REFUSAL_LENGTH:
      return "length";
    case T64_RETAIL_REFUSAL_REGION:
      return "region";
    case T64_RETAIL_REFUSAL_CIC:
      return "cic";
    default:
      return "order";
  }
}

t64_retail_rom_class t64_rom_retail_classify_with_table(
    const uint8_t *bytes, size_t length, const t64_cic_entry *table,
    size_t table_count, t64_retail_metadata *metadata_out,
    t64_retail_refusal *refusal_out) {
  t64_rom_order order;
  uint32_t crc;
  size_t index;

  if (refusal_out != NULL) {
    *refusal_out = T64_RETAIL_REFUSAL_NONE;
  }
  if (metadata_out != NULL) {
    metadata_out->cic_label = NULL;
    metadata_out->region_label = NULL;
  }
  if (bytes == NULL || table == NULL || table_count == 0u) {
    return T64_RETAIL_ROM_MALFORMED;
  }
  if (!t64_retail_length_is_canonical(length)) {
    if (refusal_out != NULL) {
      *refusal_out = T64_RETAIL_REFUSAL_LENGTH;
    }
    return T64_RETAIL_ROM_MALFORMED;
  }
  if (!detect_order(bytes, &order)) {
    if (refusal_out != NULL) {
      *refusal_out = T64_RETAIL_REFUSAL_ORDER;
    }
    return T64_RETAIL_ROM_MALFORMED;
  }
  /* Offset 0x3B is the cartridge category ('N' = Game Pak) and 0x3E is the
   * destination code ('E' = North America); checking only 0x3B would admit
   * PAL and Japanese Game Paks. */
  if (canonical_byte(bytes, 0x3bu, order) != (uint8_t)'N' ||
      canonical_byte(bytes, 0x3eu, order) != (uint8_t)'E') {
    if (refusal_out != NULL) {
      *refusal_out = T64_RETAIL_REFUSAL_REGION;
    }
    return T64_RETAIL_ROM_MALFORMED;
  }
  if (metadata_out != NULL) {
    metadata_out->region_label = "US";
  }
  crc = canonical_window_crc(bytes, order);
  for (index = 0u; index < table_count; index++) {
    if (table[index].crc32 == crc) {
      if (metadata_out != NULL) {
        metadata_out->cic_label = table[index].label;
      }
      return T64_RETAIL_ROM_OK;
    }
  }
  if (refusal_out != NULL) {
    *refusal_out = T64_RETAIL_REFUSAL_CIC;
  }
  return T64_RETAIL_ROM_UNKNOWN_CIC;
}

t64_retail_rom_class t64_rom_retail_classify(
    const uint8_t *bytes, size_t length, t64_retail_metadata *metadata_out,
    t64_retail_refusal *refusal_out) {
  size_t count = 0u;
  const t64_cic_entry *table = t64_rom_cic_production_table(&count);

  return t64_rom_retail_classify_with_table(bytes, length, table, count,
                                            metadata_out, refusal_out);
}


t64_status t64_rom_input_preflight(
    const t64_profile_descriptor *profile, const uint8_t *bytes,
    size_t length, t64_host_storage machine_storage,
    t64_host_storage current_image_storage, bool has_current_image,
    t64_address_range *input_range_out) {
  t64_address_range input_range;

  if (profile == NULL || bytes == NULL ||
      length < (size_t)profile->rom_min_bytes ||
      length > (size_t)profile->rom_max_bytes || (length & 3u) != 0u ||
      !t64_internal_make_range(bytes, length, &input_range)) {
    return T64_STATUS_INVALID_ROM;
  }
  if (!range_is_disjoint(input_range, machine_storage, true) ||
      !range_is_disjoint(input_range, current_image_storage,
                         has_current_image)) {
    return T64_STATUS_INVALID_ROM;
  }
  if (input_range_out != NULL) {
    *input_range_out = input_range;
  }
  return T64_STATUS_OK;
}

t64_status t64_rom_candidate_prepare(
    const t64_host_allocator *allocator,
    const t64_profile_descriptor *profile, const uint8_t *bytes,
    size_t length, t64_host_storage machine_storage,
    t64_host_storage current_image_storage, bool has_current_image,
    t64_rom_candidate *candidate_out) {
  t64_address_range input_range;
  t64_address_range candidate_range;
  t64_rom_order order;
  t64_host_storage storage = T64_HOST_STORAGE_EMPTY;

  if (candidate_out == NULL || allocator == NULL || allocator->allocate == NULL ||
      allocator->release == NULL || profile == NULL) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  (void)memset(candidate_out, 0, sizeof *candidate_out);
  if (t64_rom_input_preflight(profile, bytes, length, machine_storage,
                              current_image_storage, has_current_image,
                              &input_range) != T64_STATUS_OK) {
    return T64_STATUS_INVALID_ROM;
  }
  if (!detect_order(bytes, &order)) {
    return T64_STATUS_INVALID_ROM;
  }

  /* The core fills struct_size before the allocate callback (DR-06, W-1). */
  storage.struct_size = T64_HOST_STORAGE_V1_SIZE;
  if (!allocator->allocate(allocator->context, length, 1u, &storage)) {
    return T64_STATUS_ALLOCATION_FAILED;
  }
  if (!t64_internal_storage_range(storage, length, 1u, &candidate_range) ||
      (storage.alignment > 0u &&
       ((uintptr_t)storage.data % storage.alignment) != 0u) ||
      !candidate_is_disjoint(candidate_range, machine_storage,
                             current_image_storage, has_current_image,
                             input_range)) {
    release_invalid_distinct_storage(allocator, storage, length,
                                     machine_storage,
                                     current_image_storage, has_current_image,
                                     input_range);
    return T64_STATUS_BAD_STORAGE;
  }

  normalize_image(bytes, (uint8_t *)storage.data, length, order);
  candidate_out->storage = storage;
  candidate_out->length = length;
  candidate_out->owns_storage = true;
  parse_header((const uint8_t *)storage.data, candidate_out);
  hash_image((const uint8_t *)storage.data, length, candidate_out->digest);
  return T64_STATUS_OK;
}

void t64_rom_candidate_discard(const t64_host_allocator *allocator,
                               t64_rom_candidate *candidate) {
  if (allocator == NULL || allocator->release == NULL || candidate == NULL) {
    return;
  }
  if (candidate->owns_storage) {
    /* The core is the caller of t64_host_storage (DR-06, W-1). */
    candidate->storage.struct_size = T64_HOST_STORAGE_V1_SIZE;
    allocator->release(allocator->context, candidate->storage);
  }
  (void)memset(candidate, 0, sizeof *candidate);
}
