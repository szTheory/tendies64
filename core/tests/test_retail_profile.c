/*
 * Retail profile identity (Phase 22, plan 22-01, BOOT-10).
 *
 * The retail id resolves to one additive descriptor 15 on the model 22 / state
 * 27 tuple. This public-API test looks the id up, checks the tuple and policy
 * fields, hashes the descriptor twice, creates a machine with a tracked
 * allocator, and proves create/destroy leaves no outstanding allocation.
 * Plan 23-05 adds a parity case: descriptor 14 and descriptor 15 on the same
 * model/state tuple must report every si-v3 refinement predicate identically.
 *
 * No retail ROM, title or content digest is printed.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "t64_internal.h"
#include "t64_retail_boot_pins.h"
#include "t64_test.h"
#include "tendies64/t64_machine.h"

#define MAX_TRACKED_ALLOCATIONS 8u

/* Canonical SHA-256 of the retail descriptor serialization. Printed once from
 * this test and pinned here; it must not move when any existing descriptor
 * changes, and no existing descriptor may share it. */
static const uint8_t RETAIL_PROFILE_HASH[T64_DIGEST_SIZE] = {
    0xf3u, 0xe0u, 0x90u, 0x2fu, 0xa2u, 0x6eu, 0x44u, 0xa0u,
    0x0du, 0xd9u, 0xc2u, 0xe8u, 0x08u, 0xa5u, 0x2cu, 0xbdu,
    0x0du, 0x79u, 0x70u, 0xd2u, 0xbeu, 0xafu, 0x80u, 0x9eu,
    0xfbu, 0x67u, 0xb6u, 0x78u, 0xb3u, 0x47u, 0x81u, 0x28u,
};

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

static void case_identity(void) {
  const t64_profile_descriptor *profile = NULL;
  uint8_t first_digest[T64_DIGEST_SIZE];
  uint8_t second_digest[T64_DIGEST_SIZE];
  const uint8_t zeros[T64_DIGEST_SIZE] = {0u};
  size_t i;
  bool has_nonzero = false;

  T64_CHECK_INT(t64_profile_lookup(T64_RETAIL_PROFILE_ID, &profile),
                T64_STATUS_OK);
  T64_CHECK(profile != NULL);
  if (profile == NULL) {
    return;
  }
  T64_CHECK_INT(profile->descriptor_version, 15u);
  T64_CHECK_INT(profile->machine_model_version, 22u);
  T64_CHECK_INT(profile->state_serialization_version, 27u);
  T64_CHECK_INT(profile->save_kind, T64_SAVE_EEPROM_4K);
  T64_CHECK_INT(profile->region, T64_REGION_US);
  T64_CHECK_INT(profile->tv_standard, T64_TV_NTSC);
  T64_CHECK_INT(profile->rom_min_bytes, T64_RETAIL_ROM_MIN_BYTES);
  T64_CHECK_INT(profile->rom_max_bytes, T64_RETAIL_ROM_MAX_BYTES);
  T64_CHECK_STR(profile->boot_route, T64_RETAIL_BOOT_ROUTE);
  T64_CHECK_STR(profile->boot_status, T64_RETAIL_BOOT_STATUS);
  T64_CHECK_STR(profile->profile_id, T64_RETAIL_PROFILE_ID);
  T64_CHECK(memchr(profile->profile_id, '\0', sizeof profile->profile_id) !=
            NULL);
  T64_CHECK_INT(t64_profile_hash(profile, first_digest), T64_STATUS_OK);
  T64_CHECK_INT(t64_profile_hash(profile, second_digest), T64_STATUS_OK);
  T64_CHECK(memcmp(first_digest, second_digest, sizeof first_digest) == 0);
  T64_CHECK(memcmp(first_digest, zeros, sizeof first_digest) != 0);
  for (i = 0u; i < T64_DIGEST_SIZE; i++) {
    if (first_digest[i] != 0u) {
      has_nonzero = true;
    }
  }
  T64_CHECK(has_nonzero);
  T64_CHECK(memcmp(first_digest, RETAIL_PROFILE_HASH, T64_DIGEST_SIZE) == 0);
}

static bool profile_is_14_22_27(
    const t64_profile_descriptor *profile) {
  return profile != NULL && profile->descriptor_version == 14u &&
         profile->machine_model_version == 22u &&
         profile->state_serialization_version == 27u;
}

static void case_hash_distinct(void) {
  static const char *const others[] = {
      "ntsc-cart-4m-libdragon-fontfree-v1",
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3",
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-e4k",
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-e16k",
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k",
  };
  size_t index;

  for (index = 0u; index < sizeof others / sizeof others[0]; index++) {
    const t64_profile_descriptor *profile = NULL;
    uint8_t digest[T64_DIGEST_SIZE];

    T64_CHECK_INT(t64_profile_lookup(others[index], &profile), T64_STATUS_OK);
    if (profile == NULL) {
      continue;
    }
    T64_CHECK(profile_is_14_22_27(profile));
    T64_CHECK_INT(t64_profile_hash(profile, digest), T64_STATUS_OK);
    T64_CHECK(memcmp(digest, RETAIL_PROFILE_HASH, T64_DIGEST_SIZE) != 0);
  }
}

static t64_status try_create(const t64_host_allocator *host,
                             const t64_profile_descriptor *profile) {
  t64_machine *machine = NULL;
  t64_status status =
      t64_machine_create(
          &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(host,
                                                                  profile),
          &machine);
  T64_CHECK(machine == NULL);
  return status;
}

static void case_create_refusals(void) {
  const t64_profile_descriptor *retail = NULL;
  const t64_profile_descriptor *phase17 = NULL;
  allocator_state allocator_state_data = {0};
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release,
                              &allocator_state_data);

  T64_CHECK_INT(t64_profile_lookup(T64_RETAIL_PROFILE_ID, &retail),
                T64_STATUS_OK);
  T64_CHECK(retail != NULL);
  if (retail == NULL) {
    return;
  }
  /* Descriptor 15 under another id is refused. */
  {
    t64_profile_descriptor forged = *retail;

    (void)strcpy(forged.profile_id, "ntsc-cart-4m-retail-local-v2");
    T64_CHECK_INT(try_create(&host, &forged), T64_STATUS_INVALID_ARGUMENT);
  }
  /* The retail id with one altered policy field is refused. */
  {
    t64_profile_descriptor forged = *retail;

    forged.boot_status[0] =
        (forged.boot_status[0] == 'X') ? 'Y' : 'X';
    T64_CHECK_INT(try_create(&host, &forged), T64_STATUS_INVALID_ARGUMENT);
  }
  /* A descriptor 14 carrying the retail id is refused. */
  T64_CHECK_INT(
      t64_profile_lookup("ntsc-cart-4m-libdragon-fontfree-v1", &phase17),
      T64_STATUS_OK);
  if (phase17 != NULL) {
    t64_profile_descriptor forged = *phase17;

    (void)strcpy(forged.profile_id, T64_RETAIL_PROFILE_ID);
    T64_CHECK_INT(try_create(&host, &forged), T64_STATUS_INVALID_ARGUMENT);
  }
  T64_CHECK_INT(allocator_state_data.release_errors, 0u);
  T64_CHECK_INT(allocator_state_data.outstanding_count, 0u);
}

static void case_create(void) {
  const t64_profile_descriptor *profile = NULL;
  const t64_profile_descriptor *created = NULL;
  allocator_state allocator_state_data = {0};
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release,
                              &allocator_state_data);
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
    T64_CHECK_INT(t64_machine_profile(machine, &created), T64_STATUS_OK);
    T64_CHECK(created != NULL);
    if (created != NULL) {
      T64_CHECK_INT(created->descriptor_version, 15u);
      T64_CHECK_INT(created->machine_model_version, 22u);
      T64_CHECK_INT(created->state_serialization_version, 27u);
      T64_CHECK_STR(created->profile_id, T64_RETAIL_PROFILE_ID);
    }
    /* The widened 15/22/27 tuple selects the si-v3 device family. */
    T64_CHECK_INT(t64_has_si_v27_profile(machine), 1);
    T64_CHECK_INT(t64_has_si_profile(machine), 1);
    T64_CHECK_INT(t64_has_si_depth_state_profile(machine), 1);
    T64_CHECK_INT(t64_has_vr4300_cpu_state(machine), 1);
    T64_CHECK_INT(t64_has_t1_policy(machine), 1);
    T64_CHECK_INT(t64_has_rdram_protocol_policy(machine), 1);
    T64_CHECK_INT(t64_has_cpu_compat_policy(machine), 1);
    T64_CHECK_INT(t64_has_rdp_depth_profile(machine), 1);
    /* The widened 15/22/27 tuple applies the full si-v3 refinement set
     * (plan 23-05): every refinement predicate is true, matching descriptor
     * 14. */
    T64_CHECK_INT(t64_has_rsp_resume_policy(machine), 1);
    T64_CHECK_INT(t64_has_rsp_dma_beat_policy(machine), 1);
    T64_CHECK_INT(t64_has_ai_start_interrupt_policy(machine), 1);
    T64_CHECK_INT(t64_has_dpc_latch_policy(machine), 1);
    T64_CHECK_INT(t64_has_rdp_detached_image_policy(machine), 1);
    T64_CHECK_INT(t64_has_rdp_noop_policy(machine), 1);
    T64_CHECK_INT(t64_has_rsp_dest_element_policy(machine), 1);
    T64_CHECK_INT(t64_has_rsp_ldv_element_policy(machine), 1);
    T64_CHECK_INT(t64_has_rsp_vsar_raw_policy(machine), 1);
    T64_CHECK_INT(t64_has_rsp_acc48_policy(machine), 1);
    T64_CHECK_INT(t64_has_rdp_triangle_edge_policy(machine), 1);
    t64_machine_destroy(machine);
  }
  T64_CHECK_INT(allocator_state_data.release_errors, 0u);
  T64_CHECK_INT(allocator_state_data.outstanding_count, 0u);
}

/*
 * Descriptor 14 (si-v3 family) and descriptor 15 (retail) share the model 22 /
 * state 27 tuple, so both must report the same value for every si-v3
 * refinement predicate (plan 23-05). This pins the parity, not just the retail
 * integers, so a later edit cannot widen one side alone.
 */
static bool refinements_match(const t64_machine *left,
                              const t64_machine *right) {
  return t64_has_rsp_resume_policy(left) ==
             t64_has_rsp_resume_policy(right) &&
         t64_has_rsp_dma_beat_policy(left) ==
             t64_has_rsp_dma_beat_policy(right) &&
         t64_has_ai_start_interrupt_policy(left) ==
             t64_has_ai_start_interrupt_policy(right) &&
         t64_has_dpc_latch_policy(left) == t64_has_dpc_latch_policy(right) &&
         t64_has_rdp_detached_image_policy(left) ==
             t64_has_rdp_detached_image_policy(right) &&
         t64_has_rdp_noop_policy(left) == t64_has_rdp_noop_policy(right) &&
         t64_has_rsp_dest_element_policy(left) ==
             t64_has_rsp_dest_element_policy(right) &&
         t64_has_rsp_ldv_element_policy(left) ==
             t64_has_rsp_ldv_element_policy(right) &&
         t64_has_rsp_vsar_raw_policy(left) ==
             t64_has_rsp_vsar_raw_policy(right) &&
         t64_has_rsp_acc48_policy(left) ==
             t64_has_rsp_acc48_policy(right) &&
         t64_has_rdp_triangle_edge_policy(left) ==
             t64_has_rdp_triangle_edge_policy(right);
}

static void case_refinement_parity(void) {
  const t64_profile_descriptor *v14_profile = NULL;
  const t64_profile_descriptor *v15_profile = NULL;
  allocator_state allocator_data = {0};
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, &allocator_data);
  t64_machine *v14 = NULL;
  t64_machine *v15 = NULL;

  T64_CHECK_INT(
      t64_profile_lookup("ntsc-cart-4m-openipl3-rdram-b-t1-si-v3", &v14_profile),
      T64_STATUS_OK);
  T64_CHECK_INT(t64_profile_lookup(T64_RETAIL_PROFILE_ID, &v15_profile),
                T64_STATUS_OK);
  T64_CHECK(v14_profile != NULL);
  T64_CHECK(v15_profile != NULL);
  if (v14_profile == NULL || v15_profile == NULL) {
    return;
  }
  /* The two descriptors share the model/state tuple; the parity case is only
   * meaningful when that is true. */
  T64_CHECK_INT(v14_profile->descriptor_version, 14u);
  T64_CHECK_INT(v15_profile->descriptor_version, 15u);
  T64_CHECK_INT(v14_profile->machine_model_version,
                v15_profile->machine_model_version);
  T64_CHECK_INT(v14_profile->state_serialization_version,
                v15_profile->state_serialization_version);
  T64_CHECK_INT(
      t64_machine_create(
          &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(&host,
                                                                  v14_profile),
          &v14),
      T64_STATUS_OK);
  T64_CHECK_INT(
      t64_machine_create(
          &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(&host,
                                                                  v15_profile),
          &v15),
      T64_STATUS_OK);
  if (v14 != NULL && v15 != NULL) {
    T64_CHECK(refinements_match(v14, v15));
    /* Both report the full set true, not merely equal-but-false. */
    T64_CHECK_INT(t64_has_dpc_latch_policy(v15), 1);
    T64_CHECK_INT(t64_has_rdp_triangle_edge_policy(v14), 1);
  }
  if (v14 != NULL) {
    t64_machine_destroy(v14);
  }
  if (v15 != NULL) {
    t64_machine_destroy(v15);
  }
  T64_CHECK_INT(allocator_data.release_errors, 0u);
  T64_CHECK_INT(allocator_data.outstanding_count, 0u);
}

static void case_tuple_neighbours(void) {
  t64_machine *machine = (t64_machine *)calloc(1u, sizeof *machine);

  T64_CHECK(machine != NULL);
  if (machine == NULL) {
    return;
  }
  machine->profile.descriptor_version = 15u;
  machine->profile.machine_model_version = 22u;
  machine->profile.state_serialization_version = 28u;
  T64_CHECK_INT(t64_has_si_v27_profile(machine), 0);
  T64_CHECK_INT(t64_has_dpc_latch_policy(machine), 0);
  T64_CHECK_INT(t64_has_rdp_triangle_edge_policy(machine), 0);
  machine->profile.descriptor_version = 15u;
  machine->profile.machine_model_version = 21u;
  machine->profile.state_serialization_version = 27u;
  T64_CHECK_INT(t64_has_si_v27_profile(machine), 0);
  T64_CHECK_INT(t64_has_dpc_latch_policy(machine), 0);
  T64_CHECK_INT(t64_has_rdp_triangle_edge_policy(machine), 0);
  /* A neighbour one descriptor below the family also stays false. */
  machine->profile.descriptor_version = 13u;
  machine->profile.machine_model_version = 21u;
  machine->profile.state_serialization_version = 26u;
  T64_CHECK_INT(t64_has_dpc_latch_policy(machine), 0);
  T64_CHECK_INT(t64_has_rdp_triangle_edge_policy(machine), 0);
  free(machine);
}

int main(void) {
  case_identity();
  case_create();
  case_refinement_parity();
  case_tuple_neighbours();
  case_hash_distinct();
  case_create_refusals();
  return T64_TEST_FINISH("unit.core.retail-profile");
}
