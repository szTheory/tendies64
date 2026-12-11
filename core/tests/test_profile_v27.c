/*
 * Predicate matrix of the descriptor 14 tuple (Phase 13, plan 13-08, CORE-07).
 *
 * v27-predicates: synthetic machine structs carry a (descriptor, machine model,
 * state serialization) tuple; no registered id is needed because the predicates
 * read only machine->profile. The expected values are literals written below
 * from the tuple rule of the plan: each version predicate matches exactly one
 * tuple and nothing else, t64_has_si_profile is the union of the three SI
 * tuples (12/20/25, 13/21/26, 14/22/27), and the two capability predicates
 * (RSP resume policy, RSP DMA beat policy) match only the exact 14/22/27
 * tuple. Phase 22 (plan 22-01) widens t64_has_si_v27_profile to name both the
 * 14/22/27 and 15/22/27 tuples while each capability predicate still names only
 * 14/22/27, so the descriptor-15 row expects si_v27 and si_profile true but
 * both capability predicates false. A neighbour that differs in one word of the
 * tuple matches nothing new. The capability predicates have no call site and no
 * registered id yet.
 *
 * Expected values are literals written here, never read back from the
 * production predicates.
 *
 * v27-registry (plan 13-09, CORE-07): the four ids of the si-v3 family resolve by
 * string to a descriptor 14 profile with machine model 22 and state 27 (literals
 * of the plan), the four si-v2 ids keep 13, 21 and 26, every text field of the new
 * descriptors is NUL terminated inside its 64 bytes, each new profile hash differs
 * from the si-v2 hash of the same save selection, and each new id creates a
 * machine.
 *
 * v27-differential (plan 13-09): the authored composite and title ROMs run on the
 * si-v2-s32k and the si-v3-s32k ids for the same guest-tick bounds. The expected
 * relation is a design requirement (the new family is a behavior-identical copy
 * until a later plan changes behavior): the video bytes, the audio bytes and the
 * save bytes drained at each bound are equal, while the profile hashes and the
 * state digests differ because the descriptor and the state version differ. The
 * byte-stream hashes are compared with each other, never against a recorded value.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "t64_internal.h"
#include "t64_sha256.h"
#include "t64_test.h"

typedef struct {
  const char *name;
  uint32_t descriptor;
  uint32_t model;
  uint32_t state;
  bool si_v25;
  bool si_v26;
  bool si_v27;
  bool si_profile;
  bool resume_policy;
  bool dma_beat_policy;
} tuple_row;

static const tuple_row rows[] = {
    /* name           desc model state  v25    v26    v27    si     resume dma */
    {"v25 tuple",     12u, 20u, 25u, true,  false, false, true,  false, false},
    {"v26 tuple",     13u, 21u, 26u, false, true,  false, true,  false, false},
    {"v27 tuple",     14u, 22u, 27u, false, false, true,  true,  true,  true},
    {"state 26",      14u, 22u, 26u, false, false, false, false, false, false},
    {"model 21",      14u, 21u, 27u, false, false, false, false, false, false},
    {"descriptor 13", 13u, 22u, 27u, false, false, false, false, false, false},
    {"state 28",      14u, 22u, 28u, false, false, false, false, false, false},
    {"descriptor 15", 15u, 22u, 27u, false, false, true,  true,  false, false},
    {"v25 state 26",  12u, 20u, 26u, false, false, false, false, false, false},
    {"v26 model 20",  13u, 20u, 26u, false, false, false, false, false, false},
    {"all zero",      0u,  0u,  0u,  false, false, false, false, false, false},
};

static void case_v27_predicates(void) {
  t64_machine *machine = (t64_machine *)calloc(1u, sizeof *machine);
  size_t index;

  T64_CHECK(machine != NULL);
  if (machine == NULL) {
    return;
  }
  for (index = 0u; index < sizeof rows / sizeof rows[0]; index++) {
    const tuple_row *row = &rows[index];

    machine->profile.descriptor_version = row->descriptor;
    machine->profile.machine_model_version = row->model;
    machine->profile.state_serialization_version = row->state;
    fprintf(stderr, "tuple %s (%u,%u,%u)\n", row->name,
            (unsigned)row->descriptor, (unsigned)row->model,
            (unsigned)row->state);
    T64_CHECK_INT(t64_has_si_v25_profile(machine), row->si_v25);
    T64_CHECK_INT(t64_has_si_v26_profile(machine), row->si_v26);
    T64_CHECK_INT(t64_has_si_v27_profile(machine), row->si_v27);
    T64_CHECK_INT(t64_has_si_profile(machine), row->si_profile);
    T64_CHECK_INT(t64_has_rsp_resume_policy(machine), row->resume_policy);
    T64_CHECK_INT(t64_has_rsp_dma_beat_policy(machine), row->dma_beat_policy);
  }
  /* NULL machine: every predicate is false. */
  T64_CHECK_INT(t64_has_si_v25_profile(NULL), 0);
  T64_CHECK_INT(t64_has_si_v26_profile(NULL), 0);
  T64_CHECK_INT(t64_has_si_v27_profile(NULL), 0);
  T64_CHECK_INT(t64_has_si_profile(NULL), 0);
  T64_CHECK_INT(t64_has_rsp_resume_policy(NULL), 0);
  T64_CHECK_INT(t64_has_rsp_dma_beat_policy(NULL), 0);
  free(machine);
}

#define V2_STEM "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2"
#define V3_STEM "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3"

typedef struct {
  const char *suffix;
  uint32_t save_kind;
} family_row;

/* The four save selections of the family, in registration order. */
static const family_row family_rows[] = {
    {"", T64_SAVE_NONE},
    {"-e4k", T64_SAVE_EEPROM_4K},
    {"-e16k", T64_SAVE_EEPROM_16K},
    {"-s32k", T64_SAVE_SRAM_32K},
};

static bool field_terminated(const char *field, size_t capacity) {
  return memchr(field, '\0', capacity) != NULL;
}

static bool test_allocate(void *context, size_t size, size_t alignment,
                          t64_host_storage *storage_out) {
  void *data;
  (void)context;
  if (storage_out == NULL || size == 0u || alignment == 0u) {
    return false;
  }
  data = malloc(size);
  if (data == NULL || (uintptr_t)data % alignment != 0u) {
    free(data);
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

static void check_profile_text(const t64_profile_descriptor *profile) {
  T64_CHECK(field_terminated(profile->profile_id, sizeof profile->profile_id));
  T64_CHECK(field_terminated(profile->boot_status, sizeof profile->boot_status));
  T64_CHECK(field_terminated(profile->sp_register_policy,
                             sizeof profile->sp_register_policy));
  T64_CHECK(field_terminated(profile->dma_visibility_policy,
                             sizeof profile->dma_visibility_policy));
  T64_CHECK(field_terminated(profile->rdp_work_policy,
                             sizeof profile->rdp_work_policy));
  T64_CHECK(field_terminated(profile->ai_policy, sizeof profile->ai_policy));
  T64_CHECK(field_terminated(profile->si_policy, sizeof profile->si_policy));
  T64_CHECK(field_terminated(profile->save_policy,
                             sizeof profile->save_policy));
  T64_CHECK(strlen(profile->boot_status) > 0u);
}

static void case_v27_registry(void) {
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, NULL);
  size_t index;

  for (index = 0u; index < sizeof family_rows / sizeof family_rows[0];
       index++) {
    char v2_id[96];
    char v3_id[96];
    const t64_profile_descriptor *v2 = NULL;
    const t64_profile_descriptor *v3 = NULL;
    uint8_t v2_hash[T64_DIGEST_SIZE];
    uint8_t v3_hash[T64_DIGEST_SIZE];
    t64_machine *machine = NULL;

    (void)snprintf(v2_id, sizeof v2_id, "%s%s", V2_STEM,
                   family_rows[index].suffix);
    (void)snprintf(v3_id, sizeof v3_id, "%s%s", V3_STEM,
                   family_rows[index].suffix);
    fprintf(stderr, "registry %s\n", v3_id);
    T64_CHECK_INT(t64_profile_lookup(v2_id, &v2), T64_STATUS_OK);
    T64_CHECK_INT(t64_profile_lookup(v3_id, &v3), T64_STATUS_OK);
    if (v2 == NULL || v3 == NULL) {
      continue;
    }
    T64_CHECK_INT(v2->descriptor_version, 13u);
    T64_CHECK_INT(v2->machine_model_version, 21u);
    T64_CHECK_INT(v2->state_serialization_version, 26u);
    T64_CHECK_INT(v3->descriptor_version, 14u);
    T64_CHECK_INT(v3->machine_model_version, 22u);
    T64_CHECK_INT(v3->state_serialization_version, 27u);
    T64_CHECK_STR(v3->profile_id, v3_id);
    T64_CHECK_INT(v3->save_kind, family_rows[index].save_kind);
    T64_CHECK_INT(v3->save_kind, v2->save_kind);
    check_profile_text(v3);
    T64_CHECK_INT(t64_profile_hash(v2, v2_hash), T64_STATUS_OK);
    T64_CHECK_INT(t64_profile_hash(v3, v3_hash), T64_STATUS_OK);
    T64_CHECK(memcmp(v2_hash, v3_hash, sizeof v2_hash) != 0);
    T64_CHECK_INT(t64_machine_create(
                      &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(
                          &host, v3),
                      &machine),
                  T64_STATUS_OK);
    T64_CHECK(machine != NULL);
    if (machine != NULL) {
      t64_machine_destroy(machine);
    }
  }
  /* A near miss of the family stem is not registered. */
  {
    const t64_profile_descriptor *none = (const t64_profile_descriptor *)1;

    T64_CHECK_INT(t64_profile_lookup(V3_STEM "x", &none),
                  T64_STATUS_UNKNOWN_PROFILE);
    T64_CHECK(none == NULL);
    T64_CHECK_INT(t64_profile_lookup(V3_STEM "-s32", &none),
                  T64_STATUS_UNKNOWN_PROFILE);
  }
}

#define IMAGE_LIMIT (1u << 20)

static uint8_t *read_fixture(const char *name, size_t *length_out) {
  const char *directory = getenv("T64_BOOT_FIXTURES_DIR");
  char path[1024];
  uint8_t *bytes;
  FILE *file;
  size_t length;

  if (directory == NULL ||
      snprintf(path, sizeof path, "%s/%s", directory, name) >=
          (int)sizeof path) {
    return NULL;
  }
  file = fopen(path, "rb");
  if (file == NULL) {
    return NULL;
  }
  bytes = (uint8_t *)malloc(IMAGE_LIMIT);
  if (bytes == NULL) {
    (void)fclose(file);
    return NULL;
  }
  length = fread(bytes, 1u, IMAGE_LIMIT, file);
  (void)fclose(file);
  if (length == 0u || length >= IMAGE_LIMIT) {
    free(bytes);
    return NULL;
  }
  *length_out = length;
  return bytes;
}

typedef struct {
  t64_machine *machine;
  t64_sha256_ctx output;
  t64_sha256_ctx streams; /* audio and save bytes only (plan 15-13) */
  unsigned video_packets;
  unsigned audio_packets;
  size_t save_bytes;
} lane;

static void hash_u32(t64_sha256_ctx *context, uint32_t value) {
  uint8_t bytes[4];

  bytes[0] = (uint8_t)(value >> 24);
  bytes[1] = (uint8_t)(value >> 16);
  bytes[2] = (uint8_t)(value >> 8);
  bytes[3] = (uint8_t)value;
  t64_sha256_update(context, bytes, sizeof bytes);
}

/* Drains both rings and folds the packet bytes, then the save device bytes,
 * into the lane's output hash. */
static void drain_lane(lane *l, uint8_t *buffer, size_t capacity) {
  size_t length = 0u;
  uint8_t save[32768];
  size_t save_length = 0u;

  while (t64_video_copy(l->machine, buffer, capacity, &length) ==
         T64_STATUS_OK) {
    hash_u32(&l->output, UINT32_C(0x56494431));
    hash_u32(&l->output, (uint32_t)length);
    t64_sha256_update(&l->output, buffer, length);
    l->video_packets++;
  }
  while (t64_audio_copy(l->machine, buffer, capacity, &length) ==
         T64_STATUS_OK) {
    hash_u32(&l->output, UINT32_C(0x41554431));
    hash_u32(&l->output, (uint32_t)length);
    t64_sha256_update(&l->output, buffer, length);
    hash_u32(&l->streams, UINT32_C(0x41554431));
    hash_u32(&l->streams, (uint32_t)length);
    t64_sha256_update(&l->streams, buffer, length);
    l->audio_packets++;
  }
  if (t64_machine_save_export(l->machine, T64_SAVE_SRAM_32K,
                              T64_SAVE_FORMAT_RAW, save, sizeof save,
                              &save_length) == T64_STATUS_OK) {
    hash_u32(&l->output, UINT32_C(0x53415631));
    t64_sha256_update(&l->output, save, save_length);
    hash_u32(&l->streams, UINT32_C(0x53415631));
    t64_sha256_update(&l->streams, save, save_length);
    l->save_bytes = save_length;
  }
}

/* Advances to the bound as the replay player does (a resource-limit stop is a
 * yield) and reports the final status, stop reason and tick. The two lanes must
 * report the same triple; a guest that stops before the bound stops at the
 * same tick on both. */
typedef struct {
  t64_status status;
  uint32_t reason;
  uint64_t tick;
} advance_outcome;

static advance_outcome advance_lane(lane *l, uint64_t tick) {
  t64_stop_request request =
      T64_STOP_REQUEST_INIT(T64_STOP_GUEST_TICK, tick);
  t64_stop_result result = T64_STOP_RESULT_INIT;
  unsigned stalled = 0u;
  t64_status status;
  advance_outcome outcome;

  for (;;) {
    uint64_t before = result.tick;

    status = t64_machine_advance(l->machine, &request, &result);
    if (status != T64_STATUS_OK ||
        result.reason != T64_STOP_REASON_RESOURCE_LIMIT) {
      break;
    }
    stalled = result.tick > before ? 0u : stalled + 1u;
    if (stalled > 64u) {
      break;
    }
  }
  outcome.status = status;
  outcome.reason = (uint32_t)result.reason;
  outcome.tick = result.tick;
  return outcome;
}

static bool open_lane(lane *l, const t64_host_allocator *host,
                      const char *profile_id, const uint8_t *image,
                      size_t length) {
  const t64_profile_descriptor *profile = NULL;

  (void)memset(l, 0, sizeof *l);
  t64_sha256_init(&l->output);
  t64_sha256_init(&l->streams);
  return t64_profile_lookup(profile_id, &profile) == T64_STATUS_OK &&
         t64_machine_create(
             &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(host,
                                                                    profile),
             &l->machine) == T64_STATUS_OK &&
         t64_machine_admit_rom(l->machine, image, length) == T64_STATUS_OK;
}

typedef struct {
  uint64_t tick;
  uint16_t buttons;
  int32_t axis_x;
  int32_t axis_y;
} input_event;

/* The port-0 events are the first events of the authored input files of the two
 * fixtures (fixtures/composite/composite.input.json and
 * fixtures/title/title.long.input.json), so the guests reach their audio, save and
 * video paths. */
static const input_event composite_events[] = {
    {UINT64_C(564000), 2049u, 20, -20},
    {UINT64_C(582000), 17424u, -100, 100},
};
static const input_event title_events[] = {
    {UINT64_C(1071354), 256u, 0, 0},
    {UINT64_C(2114063), 1280u, 0, 0},
    {UINT64_C(3156771), 0u, 40, 0},
};

static void run_differential(const char *rom, const input_event *events,
                             size_t event_count, bool expect_outputs,
                             bool family_triangles) {
  static const uint64_t bounds[] = {UINT64_C(4096), UINT64_C(262144),
                                    UINT64_C(1048576), UINT64_C(4194304)};
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, NULL);
  size_t length = 0u;
  uint8_t *image = read_fixture(rom, &length);
  uint8_t *buffer = (uint8_t *)malloc(T64_VIDEO_MAX_PACKET_BYTES * 2u);
  lane v2;
  lane v3;
  size_t index;

  fprintf(stderr, "differential %s\n", rom);
  T64_CHECK(image != NULL && buffer != NULL);
  if (image == NULL || buffer == NULL) {
    free(image);
    free(buffer);
    return;
  }
  T64_CHECK(open_lane(&v2, &host, V2_STEM "-s32k", image, length));
  T64_CHECK(open_lane(&v3, &host, V3_STEM "-s32k", image, length));
  if (v2.machine != NULL && v3.machine != NULL) {
    for (index = 0u; index < event_count; index++) {
      T64_CHECK_INT(t64_machine_queue_input(v2.machine, events[index].tick, 0u,
                                            events[index].buttons,
                                            events[index].axis_x,
                                            events[index].axis_y),
                    T64_STATUS_OK);
      T64_CHECK_INT(t64_machine_queue_input(v3.machine, events[index].tick, 0u,
                                            events[index].buttons,
                                            events[index].axis_x,
                                            events[index].axis_y),
                    T64_STATUS_OK);
    }
    for (index = 0u; index < sizeof bounds / sizeof bounds[0]; index++) {
      uint8_t d2[T64_DIGEST_SIZE];
      uint8_t d3[T64_DIGEST_SIZE];
      uint8_t h2[T64_DIGEST_SIZE];
      uint8_t h3[T64_DIGEST_SIZE];
      t64_sha256_ctx c2;
      t64_sha256_ctx c3;

      advance_outcome o2 = advance_lane(&v2, bounds[index]);
      advance_outcome o3 = advance_lane(&v3, bounds[index]);

      T64_CHECK_INT(o2.status, T64_STATUS_OK);
      T64_CHECK_INT(o2.status, o3.status);
      T64_CHECK_INT(o2.reason, o3.reason);
      T64_CHECK_INT(o2.tick, o3.tick);
      drain_lane(&v2, buffer, T64_VIDEO_MAX_PACKET_BYTES * 2u);
      drain_lane(&v3, buffer, T64_VIDEO_MAX_PACKET_BYTES * 2u);
      /* Finalize copies so the running hash keeps folding later bounds.
       * Correction (plan 15-13, family triangle edge rule): the composite
       * guest scans out its 4x3 window only after the FullSync of its two Z
       * triangles, and each triangle packet (lft 0, YH 0, YM = YL = 3.0, XH 0
       * and DxHDy 0, XM 0 and DxMDy +40, XL 120) covers all twelve pixels
       * under the earlier-id reading (left = major = 0, right = 40y >= 5 at
       * the first sample height) and no pixel under the family edge rule
       * (left = XM + 40y >= 5, right = major = 0), as derived in
       * docs/spec/rdp-family-triangle-cases.md. So once a video packet is
       * drained the window bytes are no longer a family-identical quantity:
       * for that guest the audio and save bytes are compared from then on,
       * and every other relation below is unchanged. The title guest sends
       * no triangle and keeps the full comparison. */
      c2 = v2.output;
      c3 = v3.output;
      if (family_triangles && v2.video_packets > 0u) {
        c2 = v2.streams;
        c3 = v3.streams;
      }
      t64_sha256_final(&c2, h2);
      t64_sha256_final(&c3, h3);
      T64_CHECK(memcmp(h2, h3, sizeof h2) == 0);
      T64_CHECK_INT(v2.video_packets, v3.video_packets);
      T64_CHECK_INT(v2.audio_packets, v3.audio_packets);
      T64_CHECK_INT(v2.save_bytes, v3.save_bytes);
      /* The two machines differ in identity: the state digest covers the
       * descriptor and state version, so it must not be equal. */
      T64_CHECK_INT(t64_machine_digest(v2.machine, d2), T64_STATUS_OK);
      T64_CHECK_INT(t64_machine_digest(v3.machine, d3), T64_STATUS_OK);
      T64_CHECK(memcmp(d2, d3, sizeof d2) != 0);
      fprintf(stderr,
              "  bound %llu stop-reason=%u tick=%llu video=%u audio=%u save=%zu\n",
              (unsigned long long)bounds[index], (unsigned)o2.reason,
              (unsigned long long)o2.tick, v2.video_packets, v2.audio_packets,
              v2.save_bytes);
    }
  }
  /* The composite guest of its authored expected file produces a video packet and
   * audio packets, so equality there is not a comparison of empty streams. */
  if (expect_outputs) {
    T64_CHECK(v2.video_packets > 0u);
    T64_CHECK(v2.audio_packets > 0u);
  }
  if (v2.machine != NULL) {
    t64_machine_destroy(v2.machine);
  }
  if (v3.machine != NULL) {
    t64_machine_destroy(v3.machine);
  }
  free(image);
  free(buffer);
}

static void case_v27_differential(void) {
  run_differential("phase10-composite-s32k.z64", composite_events,
                   sizeof composite_events / sizeof composite_events[0], true,
                   true);
  run_differential("phase12-title-s32k.z64", title_events,
                   sizeof title_events / sizeof title_events[0], false, false);
}

/* ---- identity (plan 13-10) ---------------------------------------------- */

typedef struct {
  const char *name;
  size_t offset;
} text_field;

#define TEXT_FIELD(field) {#field, offsetof(t64_profile_descriptor, field)}

/* Every text and boot field a descriptor 14 profile serializes (the 37 text
 * members of t64_profile_descriptor). */
static const text_field text_fields[] = {
    TEXT_FIELD(profile_id), TEXT_FIELD(console_target),
    TEXT_FIELD(console_qualification), TEXT_FIELD(boot_route),
    TEXT_FIELD(boot_status), TEXT_FIELD(guest_tick_unit),
    TEXT_FIELD(timing_tier), TEXT_FIELD(scheduler_version),
    TEXT_FIELD(pi_model_version), TEXT_FIELD(sp_model_version),
    TEXT_FIELD(rom_order_policy), TEXT_FIELD(event_order_policy),
    TEXT_FIELD(queue_exhaustion_policy), TEXT_FIELD(sequence_exhaustion_policy),
    TEXT_FIELD(advance_budget_policy), TEXT_FIELD(guest_time_bound_policy),
    TEXT_FIELD(halt_precedence_policy), TEXT_FIELD(pi_register_policy),
    TEXT_FIELD(sp_register_policy), TEXT_FIELD(device_error_policy),
    TEXT_FIELD(dma_cancel_policy), TEXT_FIELD(dma_visibility_policy),
    TEXT_FIELD(rdp_work_policy), TEXT_FIELD(vi_clock_policy),
    TEXT_FIELD(rdp_noise_policy), TEXT_FIELD(rdp_undefined_color_policy),
    TEXT_FIELD(vi_output_policy), TEXT_FIELD(rdp_triangle_policy),
    TEXT_FIELD(rdp_combiner_policy), TEXT_FIELD(rdp_depth_policy),
    TEXT_FIELD(ai_policy), TEXT_FIELD(si_policy), TEXT_FIELD(save_policy),
    TEXT_FIELD(asset_sha256), TEXT_FIELD(payload_sha256),
    TEXT_FIELD(boot_policy_sha256), TEXT_FIELD(hle_seed_reset_version),
};

/* A changed descriptor must hash and serialize differently from the original,
 * and creating a machine with the registered id and other bytes is refused. */
static void expect_changed(const char *label,
                           const t64_profile_descriptor *changed,
                           const uint8_t original_hash[T64_DIGEST_SIZE],
                           const t64_host_allocator *host) {
  uint8_t digest[T64_DIGEST_SIZE];
  t64_machine *machine = NULL;
  t64_status status;

  T64_CHECK_INT(t64_profile_hash(changed, digest), T64_STATUS_OK);
  if (memcmp(digest, original_hash, T64_DIGEST_SIZE) == 0) {
    fprintf(stderr, "v27-identity: %s did not change the profile hash\n", label);
  }
  T64_CHECK(memcmp(digest, original_hash, T64_DIGEST_SIZE) != 0);
  status = t64_machine_create(
      &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(host, changed),
      &machine);
  if (status != T64_STATUS_INVALID_ARGUMENT) {
    fprintf(stderr, "v27-identity: %s created with status %u\n", label,
            (unsigned)status);
  }
  T64_CHECK_INT(status, T64_STATUS_INVALID_ARGUMENT);
  T64_CHECK(machine == NULL);
  if (machine != NULL) t64_machine_destroy(machine);
}

static void case_v27_identity(void) {
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, NULL);
  size_t index;
  uint8_t hashes[4][T64_DIGEST_SIZE];

  for (index = 0u; index < sizeof family_rows / sizeof family_rows[0]; index++) {
    char id[96];
    const t64_profile_descriptor *profile = NULL;
    uint8_t serialized[T64_PROFILE_SERIALIZED_MAX_BYTES];
    uint8_t reference[T64_DIGEST_SIZE];
    t64_sha256_ctx context;
    size_t length = 0u;
    size_t field;
    size_t j;
    static const uint32_t other_versions[] = {12u, 13u, 15u, 21u, 26u, 28u};
    static const char *const word_names[3] = {
        "descriptor_version", "machine_model_version",
        "state_serialization_version"};
    static const uint32_t own[3] = {14u, 22u, 27u};

    (void)snprintf(id, sizeof id, "%s%s", V3_STEM, family_rows[index].suffix);
    T64_CHECK_INT(t64_profile_lookup(id, &profile), T64_STATUS_OK);
    if (profile == NULL) continue;
    T64_CHECK_INT(t64_profile_hash(profile, hashes[index]), T64_STATUS_OK);
    /* the hash is the SHA-256 of the serialization, computed outside the core */
    T64_CHECK_INT(t64_profile_serialize(profile, serialized, sizeof serialized,
                                        &length),
                  T64_STATUS_OK);
    t64_sha256_init(&context);
    t64_sha256_update(&context, serialized, length);
    t64_sha256_final(&context, reference);
    T64_CHECK(memcmp(reference, hashes[index], T64_DIGEST_SIZE) == 0);
    /* every text and boot field: one bit flip changes the hash, and the
     * registered id refuses the other bytes at create */
    for (field = 0u; field < sizeof text_fields / sizeof text_fields[0];
         field++) {
      t64_profile_descriptor changed = *profile;
      char label[160];

      ((uint8_t *)&changed)[text_fields[field].offset] ^= UINT8_C(1);
      (void)snprintf(label, sizeof label, "%s bit flip of %s", id,
                     text_fields[field].name);
      expect_changed(label, &changed, hashes[index], &host);
    }
    /* every version word, one at a time */
    for (j = 0u; j < sizeof other_versions / sizeof other_versions[0]; j++) {
      unsigned word;

      for (word = 0u; word < 3u; word++) {
        t64_profile_descriptor changed = *profile;
        char label[160];

        if (other_versions[j] == own[word]) continue;
        if (word == 0u) changed.descriptor_version = other_versions[j];
        if (word == 1u) changed.machine_model_version = other_versions[j];
        if (word == 2u) changed.state_serialization_version = other_versions[j];
        (void)snprintf(label, sizeof label, "%s %s %u", id, word_names[word],
                       (unsigned)other_versions[j]);
        expect_changed(label, &changed, hashes[index], &host);
      }
    }
    {
      t64_profile_descriptor changed = *profile;

      changed.save_kind = (profile->save_kind + 1u) % 4u;
      expect_changed("in-range save_kind", &changed, hashes[index], &host);
      changed = *profile;
      changed.peripheral_flags = 0u;
      expect_changed("peripheral_flags 0", &changed, hashes[index], &host);
    }
    /* the si-v2 sibling of the same save selection hashes differently */
    {
      char sibling[96];
      const t64_profile_descriptor *other = NULL;
      uint8_t other_hash[T64_DIGEST_SIZE];

      (void)snprintf(sibling, sizeof sibling, "%s%s", V2_STEM,
                     family_rows[index].suffix);
      T64_CHECK_INT(t64_profile_lookup(sibling, &other), T64_STATUS_OK);
      if (other != NULL) {
        T64_CHECK_INT(t64_profile_hash(other, other_hash), T64_STATUS_OK);
        T64_CHECK(memcmp(other_hash, hashes[index], T64_DIGEST_SIZE) != 0);
      }
    }
  }
  for (index = 0u; index < 4u; index++) {
    size_t j;

    for (j = index + 1u; j < 4u; j++) {
      T64_CHECK(memcmp(hashes[index], hashes[j], T64_DIGEST_SIZE) != 0);
    }
  }
}

/* ---- predicate matrix over the 29 registered ids (plan 13-10) ------------ */

typedef struct {
  const char *id;
  bool depth;
  bool si;
  bool v25;
  bool v26;
  bool v27;
  bool ai_device;
  bool resume;
  bool dma_beat;
} matrix_row;

/* Written by hand from the descriptor and tuple of each id: the 17 earlier ids
 * run from (1,1,5) to (11,19,24); depth needs descriptor 10 with model 16, 17
 * or 18; the AI row (11,19,24) has the AI device but no depth; the si-v1 family
 * is (12,20,25); the si-v2 family is (13,21,26) with depth; the si-v3 family is
 * (14,22,27), a copy of the si-v2 behavior (depth active) that alone carries
 * the two capability predicates. */
#define PRE_V9 "ntsc-cart-4m-openipl3-rdram-b-t1-"
#define V1_STEM "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1"
static const matrix_row matrix_rows[] = {
    /* id, depth, si, v25, v26, v27, ai device, resume, dma beat */
    {"ntsc-cart-4m-skeleton", false, false, false, false, false, false, false, false},
    {"ntsc-cart-4m-openipl3-warm-v1", false, false, false, false, false, false, false, false},
    {"ntsc-cart-4m-openipl3-vr4300-v1", false, false, false, false, false, false, false, false},
    {"ntsc-cart-4m-openipl3-vr4300-compat-v1", false, false, false, false, false, false, false, false},
    {"ntsc-cart-4m-openipl3-vr4300-compat-v2", false, false, false, false, false, false, false, false},
    {"ntsc-cart-4m-openipl3-rsp-functional-v1", false, false, false, false, false, false, false, false},
    {"ntsc-cart-4m-openipl3-rdram-a-t1-v1", false, false, false, false, false, false, false, false},
    {PRE_V9 "v1", false, false, false, false, false, false, false, false},
    {PRE_V9 "rdp-vi-v2", false, false, false, false, false, false, false, false},
    {PRE_V9 "rdp-triangle-v3", false, false, false, false, false, false, false, false},
    {PRE_V9 "rdp-texture-v4", false, false, false, false, false, false, false, false},
    {PRE_V9 "rdp-combiner-v5", false, false, false, false, false, false, false, false},
    {PRE_V9 "rdp-blender-v6", false, false, false, false, false, false, false, false},
    {PRE_V9 "rdp-depth-v7", true, false, false, false, false, false, false, false},
    {PRE_V9 "rdp-vi-v8", true, false, false, false, false, false, false, false},
    {PRE_V9 "rdp-vi-filter-v9", true, false, false, false, false, false, false, false},
    {PRE_V9 "rdp-vi-filter-v9-ai-v1", false, false, false, false, false, true, false, false},
    {V1_STEM, false, true, true, false, false, true, false, false},
    {V1_STEM "-e4k", false, true, true, false, false, true, false, false},
    {V1_STEM "-e16k", false, true, true, false, false, true, false, false},
    {V1_STEM "-s32k", false, true, true, false, false, true, false, false},
    {V2_STEM, true, true, false, true, false, true, false, false},
    {V2_STEM "-e4k", true, true, false, true, false, true, false, false},
    {V2_STEM "-e16k", true, true, false, true, false, true, false, false},
    {V2_STEM "-s32k", true, true, false, true, false, true, false, false},
    {V3_STEM, true, true, false, false, true, true, true, true},
    {V3_STEM "-e4k", true, true, false, false, true, true, true, true},
    {V3_STEM "-e16k", true, true, false, false, true, true, true, true},
    {V3_STEM "-s32k", true, true, false, false, true, true, true, true},
};

static void expect_flag(const char *id, const char *name, bool got,
                        bool want) {
  if (got != want) {
    fprintf(stderr, "v27-predicate-matrix: %s: %s is %s, expected %s\n", id,
            name, got ? "true" : "false", want ? "true" : "false");
  }
  T64_CHECK(got == want);
}

static void case_v27_predicate_matrix(void) {
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, NULL);
  size_t i;
  size_t checked = 0u;

  T64_CHECK_INT(sizeof matrix_rows / sizeof matrix_rows[0], 29u);
  for (i = 0u; i < sizeof matrix_rows / sizeof matrix_rows[0]; i++) {
    const matrix_row *row = &matrix_rows[i];
    const t64_profile_descriptor *profile = NULL;
    t64_machine *machine = NULL;

    T64_CHECK_INT(t64_profile_lookup(row->id, &profile), T64_STATUS_OK);
    if (profile == NULL) continue;
    T64_CHECK_INT(t64_machine_create(
                      &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(
                          &host, profile),
                      &machine),
                  T64_STATUS_OK);
    if (machine == NULL) continue;
    expect_flag(row->id, "t64_has_rdp_depth_profile",
                t64_has_rdp_depth_profile(machine), row->depth);
    expect_flag(row->id, "t64_has_si_profile", t64_has_si_profile(machine),
                row->si);
    expect_flag(row->id, "t64_has_si_v25_profile",
                t64_has_si_v25_profile(machine), row->v25);
    expect_flag(row->id, "t64_has_si_v26_profile",
                t64_has_si_v26_profile(machine), row->v26);
    expect_flag(row->id, "t64_has_si_v27_profile",
                t64_has_si_v27_profile(machine), row->v27);
    expect_flag(row->id, "t64_has_ai_device", t64_has_ai_device(machine),
                row->ai_device);
    expect_flag(row->id, "t64_has_rsp_resume_policy",
                t64_has_rsp_resume_policy(machine), row->resume);
    expect_flag(row->id, "t64_has_rsp_dma_beat_policy",
                t64_has_rsp_dma_beat_policy(machine), row->dma_beat);
    /* the exact predicates are disjoint and the family is their union */
    T64_CHECK(t64_has_si_profile(machine) ==
              (t64_has_si_v25_profile(machine) ||
               t64_has_si_v26_profile(machine) ||
               t64_has_si_v27_profile(machine)));
    checked++;
    t64_machine_destroy(machine);
  }
  T64_CHECK_INT(checked, 29u);
}

int main(int argc, char **argv) {
  if (argc == 2 && strcmp(argv[1], "--list-cases") == 0) {
    printf("v27-predicates\nv27-registry\nv27-differential\nv27-identity\nv27-predicate-matrix\n");
    return 0;
  }
  if (argc == 3 && strcmp(argv[1], "--case") == 0) {
    if (strcmp(argv[2], "v27-predicates") == 0) {
      case_v27_predicates();
      return T64_TEST_FINISH("unit.core.profile.v27-predicates");
    }
    if (strcmp(argv[2], "v27-registry") == 0) {
      case_v27_registry();
      return T64_TEST_FINISH("unit.core.profile.v27-registry");
    }
    if (strcmp(argv[2], "v27-differential") == 0) {
      case_v27_differential();
      return T64_TEST_FINISH("unit.core.profile.v27-differential");
    }
    if (strcmp(argv[2], "v27-identity") == 0) {
      case_v27_identity();
      return T64_TEST_FINISH("unit.core.profile.v27-identity");
    }
    if (strcmp(argv[2], "v27-predicate-matrix") == 0) {
      case_v27_predicate_matrix();
      return T64_TEST_FINISH("unit.core.profile.v27-predicate-matrix");
    }
    fprintf(stderr, "unknown case: %s\n", argv[2]);
    return 2;
  }
  if (argc != 1) {
    fprintf(stderr, "usage: %s [--list-cases|--case NAME]\n", argv[0]);
    return 2;
  }
  case_v27_predicates();
  case_v27_registry();
  case_v27_differential();
  case_v27_identity();
  case_v27_predicate_matrix();
  return T64_TEST_FINISH("unit.core.profile.v27");
}
