#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "t64_internal.h"
#include "t64_phase17_boot_pins.h"
#include "t64_sha256.h"
#include "t64_test.h"

#define OLD_PROFILE_ID "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3"
#define OLD_ROM_ENV "T64_TEST_IPL3_PATH"
#define T64_PHASE17_ROM_MAX_BYTES (T64_PHASE17_ROM_BYTES + 1u)

typedef struct {
  size_t allocation_attempts;
  size_t releases;
  size_t outstanding;
} allocator_state;

static bool test_allocate(void *context, size_t size, size_t alignment,
                          t64_host_storage *storage_out) {
  allocator_state *state = (allocator_state *)context;
  void *data;

  if (state == NULL || storage_out == NULL || size == 0u || alignment == 0u) {
    return false;
  }
  state->allocation_attempts++;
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
    state->releases++;
    state->outstanding--;
  }
}

static void hash_bytes(const uint8_t *bytes, size_t length,
                       uint8_t digest[T64_DIGEST_SIZE]) {
  t64_sha256_ctx context;

  t64_sha256_init(&context);
  t64_sha256_update(&context, bytes, length);
  t64_sha256_final(&context, digest);
}

static void digest_to_hex(const uint8_t digest[T64_DIGEST_SIZE],
                          char hex[T64_DIGEST_SIZE * 2u + 1u]) {
  static const char digits[] = "0123456789abcdef";
  size_t index;

  for (index = 0u; index < T64_DIGEST_SIZE; index++) {
    hex[index * 2u] = digits[digest[index] >> 4u];
    hex[index * 2u + 1u] = digits[digest[index] & UINT8_C(0x0f)];
  }
  hex[T64_DIGEST_SIZE * 2u] = '\0';
}

static void hash_storage(t64_sha256_ctx *context, t64_host_storage storage) {
  if (storage.data != NULL && storage.capacity != 0u) {
    t64_sha256_update(context, storage.data, storage.capacity);
  }
}

static void hash_machine(const t64_machine *machine,
                         uint8_t digest[T64_DIGEST_SIZE]) {
  t64_sha256_ctx context;

  t64_sha256_init(&context);
  hash_storage(&context, machine->machine_storage);
  hash_storage(&context, machine->image_storage);
  hash_storage(&context, machine->video_storage);
  hash_storage(&context, machine->audio_storage);
  t64_sha256_final(&context, digest);
}

static void check_refusal_unchanged(t64_machine *machine,
                                    allocator_state *allocator,
                                    const uint8_t *bytes, size_t length) {
  uint8_t before[T64_DIGEST_SIZE];
  uint8_t after[T64_DIGEST_SIZE];
  uint8_t digest_before[T64_DIGEST_SIZE];
  uint8_t digest_after[T64_DIGEST_SIZE];
  uint8_t digest_sentinel[T64_DIGEST_SIZE];
  uint8_t digest_sentinel_after[T64_DIGEST_SIZE];
  uint8_t *input_copy = (uint8_t *)malloc(length == 0u ? 1u : length);
  size_t size_sentinel = SIZE_MAX;
  size_t size_after = size_sentinel;
  size_t attempts_before = allocator->allocation_attempts;
  size_t releases_before = allocator->releases;
  size_t outstanding_before = allocator->outstanding;
  size_t trace_count_before = machine->trace_count;
  uint64_t trace_drops_before = machine->trace_drop_count;
  bool was_admitted = machine->has_image;
  t64_status digest_status;

  T64_CHECK(input_copy != NULL);
  if (input_copy == NULL) {
    return;
  }
  if (length != 0u) {
    (void)memcpy(input_copy, bytes, length);
  }
  hash_machine(machine, before);
  (void)memset(digest_sentinel, 0xa5, sizeof digest_sentinel);
  (void)memcpy(digest_sentinel_after, digest_sentinel,
               sizeof digest_sentinel_after);
  digest_status = t64_machine_digest(machine, digest_sentinel_after);
  if (was_admitted) {
    T64_CHECK_INT(digest_status, T64_STATUS_OK);
    (void)memcpy(digest_before, digest_sentinel_after, sizeof digest_before);
  } else {
    T64_CHECK_INT(digest_status, T64_STATUS_NOT_READY);
    T64_CHECK(memcmp(digest_sentinel_after, digest_sentinel,
                     sizeof digest_sentinel) == 0);
  }
  if (was_admitted) {
    T64_CHECK_INT(t64_machine_rom_size(machine, &size_after), T64_STATUS_OK);
    T64_CHECK_INT(size_after, machine->image_length);
  } else {
    T64_CHECK_INT(t64_machine_rom_size(machine, &size_after),
                  T64_STATUS_NOT_READY);
    T64_CHECK_INT(size_after, size_sentinel);
  }

  T64_CHECK_INT(t64_machine_admit_rom(machine, bytes, length),
                T64_STATUS_INVALID_ROM);
  hash_machine(machine, after);
  T64_CHECK(memcmp(before, after, sizeof before) == 0);
  T64_CHECK_INT(allocator->allocation_attempts, attempts_before);
  T64_CHECK_INT(allocator->releases, releases_before);
  T64_CHECK_INT(allocator->outstanding, outstanding_before);
  T64_CHECK_INT(machine->trace_count, trace_count_before);
  T64_CHECK_INT(machine->trace_drop_count, trace_drops_before);
  T64_CHECK(memcmp(input_copy, bytes, length) == 0);

  (void)memset(digest_after, 0xa5, sizeof digest_after);
  digest_status = t64_machine_digest(machine, digest_after);
  if (was_admitted) {
    T64_CHECK_INT(digest_status, T64_STATUS_OK);
    T64_CHECK(memcmp(digest_before, digest_after, sizeof digest_before) == 0);
  } else {
    T64_CHECK_INT(digest_status, T64_STATUS_NOT_READY);
    T64_CHECK(memcmp(digest_sentinel, digest_after,
                     sizeof digest_sentinel) == 0);
  }
  size_after = size_sentinel;
  if (was_admitted) {
    T64_CHECK_INT(t64_machine_rom_size(machine, &size_after), T64_STATUS_OK);
    T64_CHECK_INT(size_after, machine->image_length);
  } else {
    T64_CHECK_INT(t64_machine_rom_size(machine, &size_after),
                  T64_STATUS_NOT_READY);
    T64_CHECK_INT(size_after, size_sentinel);
  }
  free(input_copy);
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

static const t64_profile_descriptor *phase17_profile(void) {
  const t64_profile_descriptor *profile = NULL;

  T64_CHECK_INT(t64_profile_lookup(T64_PHASE17_PROFILE_ID, &profile),
                T64_STATUS_OK);
  T64_CHECK(profile != NULL);
  return profile;
}

static void check_profile_contract(void) {
  const t64_profile_descriptor *profile = phase17_profile();
  const t64_profile_descriptor *si_v3 = NULL;
  uint8_t digest[T64_DIGEST_SIZE];
  char hex[T64_DIGEST_SIZE * 2u + 1u];

  if (profile == NULL) {
    return;
  }
  T64_CHECK_STR(profile->profile_id, T64_PHASE17_PROFILE_ID);
  T64_CHECK_STR(profile->boot_route, T64_PHASE17_BOOT_ROUTE);
  T64_CHECK_STR(profile->boot_status, T64_PHASE17_BOOT_STATUS);
  T64_CHECK_STR(profile->rom_order_policy, T64_PHASE17_ROM_ORDER_POLICY);
  T64_CHECK_INT(profile->descriptor_version, 14u);
  T64_CHECK_INT(profile->machine_model_version, 22u);
  T64_CHECK_INT(profile->state_serialization_version, 27u);
  T64_CHECK_INT(profile->rdram_bytes, UINT32_C(4194304));
  T64_CHECK_INT(profile->rom_min_bytes, T64_PHASE17_ROM_BYTES);
  T64_CHECK_INT(profile->rom_max_bytes, T64_PHASE17_ROM_BYTES);
  T64_CHECK_INT(profile->expansion_bytes, 0u);
  T64_CHECK_INT(profile->save_kind, T64_SAVE_NONE);
  T64_CHECK_INT(profile->hle_seed_reset_version, 4u);
  T64_CHECK_INT(t64_profile_hash(profile, digest), T64_STATUS_OK);
  digest_to_hex(digest, hex);
  /* Kept in sync with the independent --profile-sha256 sealing mode. */
  T64_CHECK_STR(hex,
                "ee17212605ba22f9237c6499d2a13cbbc701f272ffd4b55ca5bf632fa5d943e1");

  T64_CHECK_INT(t64_profile_lookup(OLD_PROFILE_ID, &si_v3), T64_STATUS_OK);
  T64_CHECK(si_v3 != NULL);
  if (si_v3 != NULL) {
    T64_CHECK_STR(profile->ai_policy, si_v3->ai_policy);
    T64_CHECK_STR(profile->si_policy, si_v3->si_policy);
    T64_CHECK_STR(profile->rdp_work_policy, si_v3->rdp_work_policy);
    T64_CHECK_STR(profile->vi_clock_policy, si_v3->vi_clock_policy);
  }
}

static t64_machine *create_machine(const t64_profile_descriptor *profile,
                                   allocator_state *allocator_state_value) {
  const t64_host_allocator allocator =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release,
                              allocator_state_value);
  t64_machine *machine = NULL;

  T64_CHECK_INT(t64_machine_create(
                    &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(
                        &allocator, profile),
                    &machine),
                T64_STATUS_OK);
  T64_CHECK(machine != NULL);
  return machine;
}

static void check_forged_same_id_descriptor(void) {
  const t64_profile_descriptor *canonical = phase17_profile();
  allocator_state state = {0u, 0u, 0u};
  const t64_host_allocator allocator =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, &state);
  t64_profile_descriptor forged;
  t64_machine *machine = (t64_machine *)(uintptr_t)1u;
  size_t attempts_before;
  size_t releases_before;

  if (canonical == NULL) {
    return;
  }
  forged = *canonical;
  forged.boot_policy_sha256[0] ^= UINT8_C(1);
  attempts_before = state.allocation_attempts;
  releases_before = state.releases;
  T64_CHECK_INT(t64_machine_create(
                    &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(
                        &allocator, &forged),
                    &machine),
                T64_STATUS_INVALID_ARGUMENT);
  T64_CHECK(machine == NULL);
  T64_CHECK_INT(state.allocation_attempts, attempts_before);
  T64_CHECK_INT(state.releases, releases_before);
  T64_CHECK_INT(state.outstanding, 0u);
}

static void make_wrong_content(uint8_t *bytes, size_t length) {
  size_t index;

  for (index = 0u; index < length; index++) {
    bytes[index] = (uint8_t)((index * 37u + (index >> 4u) * 11u + 0x53u) &
                             0xffu);
  }
  bytes[0] = UINT8_C(0x80);
  bytes[1] = UINT8_C(0x37);
  bytes[2] = UINT8_C(0x12);
  bytes[3] = UINT8_C(0x40);
}

static void test_clean_refusals(void) {
  const t64_profile_descriptor *profile = phase17_profile();
  allocator_state allocator_state_value = {0u, 0u, 0u};
  t64_machine *machine;
  uint8_t *wrong_content =
      (uint8_t *)malloc((size_t)T64_PHASE17_ROM_MAX_BYTES);
  uint8_t *malformed =
      (uint8_t *)malloc((size_t)T64_PHASE17_ROM_MAX_BYTES);

  if (profile == NULL || wrong_content == NULL || malformed == NULL) {
    T64_CHECK(false);
    free(wrong_content);
    free(malformed);
    return;
  }
  make_wrong_content(wrong_content, T64_PHASE17_ROM_BYTES);
  (void)memcpy(malformed, wrong_content, T64_PHASE17_ROM_BYTES);
  malformed[0] ^= UINT8_C(1);
  malformed[T64_PHASE17_ROM_BYTES] = 0u;
  machine = create_machine(profile, &allocator_state_value);
  if (machine != NULL) {
    check_refusal_unchanged(machine, &allocator_state_value, wrong_content,
                            T64_PHASE17_ROM_BYTES);
    check_refusal_unchanged(machine, &allocator_state_value, malformed,
                            T64_PHASE17_ROM_BYTES);
    check_refusal_unchanged(machine, &allocator_state_value, wrong_content,
                            T64_PHASE17_ROM_BYTES - 1u);
    check_refusal_unchanged(machine, &allocator_state_value, malformed,
                            T64_PHASE17_ROM_MAX_BYTES);
    t64_machine_destroy(machine);
  }
  T64_CHECK_INT(allocator_state_value.outstanding, 0u);
  free(wrong_content);
  free(malformed);
}

static void check_profile_capabilities(const t64_machine *machine) {
  T64_CHECK(t64_has_si_v27_profile(machine));
  T64_CHECK(t64_has_ai_start_interrupt_policy(machine));
  T64_CHECK(t64_has_dpc_latch_policy(machine));
  T64_CHECK(t64_has_t1_policy(machine));
  T64_CHECK(t64_has_rdram_protocol_policy(machine));
  T64_CHECK(machine->rdp_triangle_coverage != NULL);
  T64_CHECK(machine->rdp_memory_coverage != NULL);
  T64_CHECK(machine->rdp_depth_hidden != NULL);
  T64_CHECK(machine->video_storage.data != NULL);
  T64_CHECK(machine->audio_storage.data != NULL);
  T64_CHECK_INT(machine->si.dram_address, 0u);
}

static void check_prepared_candidate(t64_machine *machine,
                                     const uint8_t *candidate,
                                     const uint8_t expected_sha[T64_DIGEST_SIZE]) {
  uint8_t digest[T64_DIGEST_SIZE];
  uint32_t cart_word = 0u;
  uint32_t expected_word = ((uint32_t)candidate[0x1000u] << 24) |
                           ((uint32_t)candidate[0x1001u] << 16) |
                           ((uint32_t)candidate[0x1002u] << 8) |
                           (uint32_t)candidate[0x1003u];

  check_profile_capabilities(machine);
  T64_CHECK_INT(machine->image_length, T64_PHASE17_ROM_BYTES);
  T64_CHECK_INT(machine->has_image, 1);
  T64_CHECK(memcmp(machine->image_storage.data, candidate,
                   T64_PHASE17_ROM_BYTES) == 0);
  T64_CHECK_INT(machine->boot.prepared, 1);
  T64_CHECK_INT(machine->boot.source_offset, 0u);
  T64_CHECK_INT(machine->boot.payload_length, T64_PHASE17_DMEM_BYTES);
  T64_CHECK_INT(machine->boot.dmem_offset, 0u);
  T64_CHECK_INT(machine->boot.entry_pc, T64_PHASE17_ENTRY_PC);
  T64_CHECK_INT(machine->boot.seed_reset_version, 4u);
  T64_CHECK_INT(machine->boot.seed_s3_rom_type, 0u);
  T64_CHECK_INT(machine->boot.seed_s4_tv_type, 1u);
  T64_CHECK_INT(machine->boot.seed_s5_reset_type, 1u);
  T64_CHECK_INT(machine->boot.seed_s6_entropy, 0u);
  T64_CHECK_INT(machine->boot.seed_s7_boot_info_version, 1u);
  T64_CHECK(memcmp(machine->sp_dmem, candidate, T64_PHASE17_DMEM_BYTES) == 0);
  T64_CHECK_INT(machine->cpu.pc_full, UINT64_C(0xffffffffa4000040));
  T64_CHECK_INT(machine->cpu.gpr[19], 0u);
  T64_CHECK_INT(machine->cpu.gpr[20], 1u);
  T64_CHECK_INT(machine->cpu.gpr[21], 1u);
  T64_CHECK_INT(machine->cpu.gpr[22], 0u);
  T64_CHECK_INT(machine->cpu.gpr[23], 1u);
  T64_CHECK_INT(machine->cpu.cp0[1], 31u);
  T64_CHECK_INT(machine->cpu.cp0[6], 0u);
  T64_CHECK_INT(machine->cpu.cp0[12], UINT32_C(0x34000000));
  T64_CHECK_INT(machine->cpu.cp0[15], UINT32_C(0x00000b00));
  T64_CHECK_INT(machine->cpu.cp0[16], UINT32_C(0x7006e463));
  T64_CHECK_INT(machine->cache.policy_version, 2u);
  T64_CHECK_INT(machine->guest_devices.mi_version, 0u);
  T64_CHECK_INT(machine->guest_devices.ri_select, 0u);
  T64_CHECK_INT(machine->tick, 0u);
  T64_CHECK_INT(machine->instruction_count, 0u);
  T64_CHECK_INT(t64_machine_content_digest(machine, digest), T64_STATUS_OK);
  T64_CHECK(memcmp(digest, expected_sha, sizeof digest) == 0);
  T64_CHECK_INT(t64_machine_bus_read(machine, UINT32_C(0x10001000), 4u,
                                     &cart_word),
                T64_STATUS_OK);
  T64_CHECK_INT(cart_word, expected_word);
}

static void test_candidate_path(const char *candidate_path) {
  const t64_profile_descriptor *profile = phase17_profile();
  const t64_profile_descriptor *old_profile = NULL;
  const char *old_rom_path = getenv(OLD_ROM_ENV);
  allocator_state new_allocator = {0u, 0u, 0u};
  allocator_state old_allocator = {0u, 0u, 0u};
  t64_machine *new_machine = NULL;
  t64_machine *old_machine = NULL;
  uint8_t *candidate = NULL;
  uint8_t *old_rom = NULL;
  uint8_t *wrong_content = NULL;
  uint8_t *malformed = NULL;
  uint8_t *oversized = NULL;
  size_t candidate_length = 0u;
  size_t old_rom_length = 0u;
  uint8_t expected_sha[T64_DIGEST_SIZE];
  uint8_t initial_digest[T64_DIGEST_SIZE];
  uint8_t reset_digest[T64_DIGEST_SIZE];

  if (profile == NULL ||
      !read_bounded_file(candidate_path, T64_PHASE17_ROM_BYTES, &candidate,
                         &candidate_length) ||
      candidate_length != (size_t)T64_PHASE17_ROM_BYTES ||
      old_rom_path == NULL ||
      !read_bounded_file(old_rom_path, T64_PHASE17_ROM_BYTES, &old_rom,
                         &old_rom_length)) {
    fprintf(stderr,
            "--candidate requires an exact-size file and %s for the old-profile control\n",
            OLD_ROM_ENV);
    goto done;
  }
  hash_bytes(candidate, candidate_length, expected_sha);
  T64_CHECK_INT(t64_profile_lookup(OLD_PROFILE_ID, &old_profile),
                T64_STATUS_OK);
  T64_CHECK(old_profile != NULL);
  if (old_profile == NULL) {
    goto done;
  }

  new_machine = create_machine(profile, &new_allocator);
  if (new_machine == NULL) {
    goto done;
  }
  T64_CHECK_INT(t64_machine_trace_set_enabled(new_machine, true),
                T64_STATUS_OK);
  T64_CHECK_INT(t64_machine_admit_rom(new_machine, candidate,
                                      candidate_length),
                T64_STATUS_OK);
  check_prepared_candidate(new_machine, candidate, expected_sha);
  T64_CHECK(new_machine->trace_count != 0u);
  T64_CHECK_INT(t64_machine_digest(new_machine, initial_digest),
                T64_STATUS_OK);

  /* Reset is the same prepared state; no guest instruction has run. */
  T64_CHECK_INT(t64_machine_reset(new_machine), T64_STATUS_OK);
  T64_CHECK_INT(t64_machine_digest(new_machine, reset_digest),
                T64_STATUS_OK);
  T64_CHECK(memcmp(initial_digest, reset_digest, sizeof initial_digest) == 0);
  check_prepared_candidate(new_machine, candidate, expected_sha);

  wrong_content = (uint8_t *)malloc(candidate_length);
  malformed = (uint8_t *)malloc(candidate_length);
  oversized = (uint8_t *)malloc(candidate_length + 1u);
  if (wrong_content == NULL || malformed == NULL || oversized == NULL) {
    T64_CHECK(false);
    goto done;
  }
  (void)memcpy(wrong_content, candidate, candidate_length);
  wrong_content[T64_PHASE17_DMEM_BYTES] ^= UINT8_C(1);
  (void)memcpy(malformed, candidate, candidate_length);
  malformed[0] ^= UINT8_C(1);
  (void)memcpy(oversized, candidate, candidate_length);
  oversized[candidate_length] = 0u;
  check_refusal_unchanged(new_machine, &new_allocator, wrong_content,
                          candidate_length);
  check_refusal_unchanged(new_machine, &new_allocator, malformed,
                          candidate_length);
  check_refusal_unchanged(new_machine, &new_allocator, candidate,
                          candidate_length - 1u);
  check_refusal_unchanged(new_machine, &new_allocator, oversized,
                          candidate_length + 1u);
  check_refusal_unchanged(new_machine, &new_allocator, old_rom,
                          old_rom_length);

  /* An admitted old profile also refuses the exact new content transactionally. */
  old_machine = create_machine(old_profile, &old_allocator);
  if (old_machine == NULL) {
    goto done;
  }
  T64_CHECK_INT(t64_machine_admit_rom(old_machine, old_rom, old_rom_length),
                T64_STATUS_OK);
  T64_CHECK(old_machine->has_image);
  T64_CHECK_INT(old_machine->tick, 0u);
  check_refusal_unchanged(old_machine, &old_allocator, candidate,
                          candidate_length);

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
  free(wrong_content);
  free(malformed);
  free(oversized);
}

static void print_profile_hash(void) {
  const t64_profile_descriptor *profile = phase17_profile();
  uint8_t digest[T64_DIGEST_SIZE];
  char hex[T64_DIGEST_SIZE * 2u + 1u];

  if (profile == NULL ||
      t64_profile_hash(profile, digest) != T64_STATUS_OK) {
    exit(EXIT_FAILURE);
  }
  digest_to_hex(digest, hex);
  puts(hex);
}

int main(int argc, char **argv) {
  if (argc == 2 && strcmp(argv[1], "--profile-sha256") == 0) {
    print_profile_hash();
    return EXIT_SUCCESS;
  }
  if (argc == 3 && strcmp(argv[1], "--candidate") == 0) {
    test_candidate_path(argv[2]);
    return T64_TEST_FINISH("unit.core.phase17-candidate-preparation");
  }
  if (argc != 1) {
    fprintf(stderr,
            "usage: %s [--profile-sha256 | --candidate PATH]\n", argv[0]);
    return EXIT_FAILURE;
  }

  check_profile_contract();
  check_forged_same_id_descriptor();
  test_clean_refusals();
  return T64_TEST_FINISH("unit.core.phase17-admission");
}
