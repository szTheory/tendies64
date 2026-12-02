/*
 * Phase 13 state 27 tests (plan 13-10, CORE-07): export and import of the two
 * state 27 members, their range rules and the widened Z image rules.
 *
 * State 27 carries rdp.dpc_active_end (u32) and rdp.dpc_pipe_open (bool) inside
 * the RDP block of section 8, directly behind the five depth scalars, in the
 * second new-span class of the stream (docs/spec/state-container.md, "Container
 * v3 (state 27)"). Offsets below are the literal layout of the document; the
 * re-signing helper is written from the container definition with the domain
 * text of the blob (the shared helper header carries the state 25 text).
 *
 * Cases:
 *   v27-roundtrip       injected non-zero members survive export and import
 *                       into a fresh machine of each of the four ids, the
 *                       digests are equal and the imported machine continues
 *                       equal; a pipe left open with the device idle and no
 *                       event is accepted
 *   v27-hostile-import  the rows of docs/spec/state-mutants-v27.txt
 *   v27-decode          the independent container v3 decoder
 *                       (fixtures/state/decode_container_v3.py) reads an
 *                       exported state 27 blob and reports the injected
 *                       members; every other version pairing is refused
 *   v27-zimage          SetZImage at 0x00800000 is accepted on state 27 and
 *                       refused on state 26 and at every other address beyond
 *                       RDRAM; the importer's depth rule widens on state 27 by
 *                       that one address and stays closed on state 26
 *
 * usage: test_state_v27 [--list-cases|--case NAME]
 */
#define _POSIX_C_SOURCE 200809L
#if defined(__APPLE__)
#define _DARWIN_C_SOURCE
#elif !defined(_DEFAULT_SOURCE)
#define _DEFAULT_SOURCE
#endif
#include <errno.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include "state_import_helpers.h"

#define V2_STEM "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2"
#define V3_STEM "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3"
#define V26_DOMAIN "t64.state.si.26"
#define V27_DOMAIN "t64.state.si.27"
#define COVERAGE_BYTES 2097152u

#define DP_START UINT32_C(0x04100000)
#define DP_END (DP_START + UINT32_C(4))
#define DETACHED_Z UINT32_C(0x00800000)

/* Section 8 body offsets of the layout: the pending triangle word count n at
 * 196, the n words from 200, seven u32 words and the triangle coverage array of
 * 2,097,152 bytes, then the five depth scalars (20 bytes) at 228 + 8n +
 * 2,097,152; the two state 27 members follow at +20 and +24. dpc_current is the
 * third word of the section (offset 8). */
#define S8_PENDING_COUNT 196u
#define S8_SCALARS_BASE 228u
#define S8_TRIANGLE_COVERAGE 2097152u
#define S8_CURRENT 8u
#define S8 ((uint32_t)T64_STATE_SECTION_RDP_VI)

static const char *const v27_ids[4] = {
    V3_STEM, V3_STEM "-e4k", V3_STEM "-e16k", V3_STEM "-s32k"};

/* ---- the independent re-signing helper (domain text of the blob) --------- */

static void resign_domain(uint8_t *blob, size_t length, unsigned flags,
                          const char *domain) {
  const uint32_t count = rd32(blob + 0x018u);
  uint32_t i;

  if (length < D_TABLE + D_TRAILER_BYTES || count > 32u) return;
  if ((flags & RS_SECTIONS) != 0u) {
    for (i = 0u; i < count; i++) {
      uint8_t *entry = blob + D_TABLE + (size_t)D_ENTRY * i;
      const uint64_t offset = rd64(entry + E_OFF);
      const uint64_t body = rd64(entry + E_LEN);

      if (offset <= length && body <= length - offset) {
        sha_of(blob + offset, (size_t)body, entry + E_HASH);
      }
    }
  }
  if ((flags & RS_DECLARED) != 0u) {
    t64_sha256_ctx context;
    uint8_t digest[T64_DIGEST_SIZE];

    t64_sha256_init(&context);
    t64_sha256_update(&context, (const uint8_t *)domain, D_DOMAIN_BYTES);
    for (i = 0u; i < count; i++) {
      const uint8_t *entry = blob + D_TABLE + (size_t)D_ENTRY * i;
      const uint32_t id = rd32(entry + E_ID);
      const uint64_t offset = rd64(entry + E_OFF);
      const uint64_t body = rd64(entry + E_LEN);
      uint8_t marker[4];

      if (id == 16u) continue;
      put32(marker, id);
      t64_sha256_update(&context, marker, sizeof marker);
      if (offset <= length && body <= length - offset) {
        t64_sha256_update(&context, blob + offset, (size_t)body);
      }
    }
    t64_sha256_final(&context, digest);
    (void)memcpy(blob + 0x070u, digest, sizeof digest);
  }
  if ((flags & RS_TRAILER) != 0u) {
    sha_of(blob, length - D_TRAILER_BYTES, blob + length - D_TRAILER_BYTES);
  }
}

static bool find_section(const uint8_t *blob, uint32_t id, size_t *offset,
                         size_t *length) {
  const uint32_t count = rd32(blob + 0x018u);
  uint32_t i;

  for (i = 0u; i < count && i < 32u; i++) {
    const uint8_t *entry = blob + D_TABLE + (size_t)D_ENTRY * i;

    if (rd32(entry + E_ID) == id) {
      *offset = (size_t)rd64(entry + E_OFF);
      *length = (size_t)rd64(entry + E_LEN);
      return true;
    }
  }
  return false;
}

/* ---- builders ----------------------------------------------------------- */

static void install_spin_loop(t64_machine *machine) {
  machine->ram[UINT32_C(0x1000)] = 0x08u;
  machine->ram[UINT32_C(0x1001)] = 0x00u;
  machine->ram[UINT32_C(0x1002)] = 0x04u;
  machine->ram[UINT32_C(0x1003)] = 0x00u;
  (void)memset(machine->ram + UINT32_C(0x1004), 0, 4u);
  machine->cpu.pc = UINT32_C(0x80001000);
  machine->cpu.pc_full = t64_cpu_canonical_address(machine->cpu.pc);
}

/* Idle: admitted, a guest spin loop retiring in RDRAM, tick 64; the members of
 * state 27 are injected afterwards (Phase 13 has no behavior that sets them). */
static t64_machine *build_idle(const char *profile_id) {
  t64_machine *machine = create_admitted(profile_id);

  if (machine == NULL) return NULL;
  install_spin_loop(machine);
  T64_CHECK(advance_to(machine, 64u));
  T64_CHECK_INT(machine->tick, 64u);
  return machine;
}

static void inject(t64_machine *machine, uint32_t active_end, bool pipe_open,
                   bool xbus) {
  machine->rdp.dpc_active_end = active_end;
  machine->rdp.dpc_pipe_open = pipe_open;
  machine->rdp.dpc_xbus = xbus;
}

static void print_report(const char *label, t64_status status,
                         const t64_state_import_report *report) {
  fprintf(stderr,
          "%s: status %u reason %u section %u rule %u position 0x%llx\n", label,
          (unsigned)status, (unsigned)report->reason,
          (unsigned)report->section_id, (unsigned)report->rule,
          (unsigned long long)report->position);
}

static t64_machine *import_fresh(const char *profile_id, const uint8_t *blob,
                                 size_t length, const char *label,
                                 t64_status *status_out,
                                 t64_state_import_report *report_out) {
  t64_machine *peer = create_admitted(profile_id);

  if (peer == NULL) return NULL;
  poison_import_report(report_out);
  *status_out = t64_machine_state_import(peer, blob, length, 0u, report_out);
  if (*status_out != T64_STATUS_OK) print_report(label, *status_out, report_out);
  return peer;
}

/* ---- roundtrip ---------------------------------------------------------- */

/* True when the machine's digest equals `expected`. */
static bool digests_equal_to(const t64_machine *machine,
                             const uint8_t expected[T64_DIGEST_SIZE]) {
  uint8_t now[T64_DIGEST_SIZE];

  return digest_of(machine, now) && memcmp(now, expected, sizeof now) == 0;
}

static void check_roundtrip_one(const char *profile_id, uint32_t active_end,
                                bool pipe_open, bool xbus, const char *label) {
  t64_machine *source = build_idle(profile_id);
  t64_machine *peer;
  t64_state_import_report report = T64_STATE_IMPORT_REPORT_INIT;
  t64_status status = T64_STATUS_OK;
  uint8_t before[T64_DIGEST_SIZE];
  uint8_t *blob;
  size_t length = 0u;

  if (source == NULL) return;
  T64_CHECK(digest_of(source, before));
  inject(source, active_end, pipe_open, xbus);
  T64_CHECK(!digests_equal_to(source, before));
  blob = export_blob(source, &length);
  if (blob == NULL) {
    t64_machine_destroy(source);
    return;
  }
  peer = import_fresh(profile_id, blob, length, label, &status, &report);
  T64_CHECK_INT(status, T64_STATUS_OK);
  T64_CHECK_INT(report.reason, T64_STATE_REASON_NONE);
  if (status == T64_STATUS_OK) {
    T64_CHECK_INT(peer->rdp.dpc_active_end, active_end);
    T64_CHECK_INT(peer->rdp.dpc_pipe_open ? 1u : 0u, pipe_open ? 1u : 0u);
    T64_CHECK(digests_equal(source, peer));
    /* the imported machine continues equal to the source */
    T64_CHECK(advance_pair(source, peer, 2000u + 64u, 0u));
    T64_CHECK(digests_equal(source, peer));
    T64_CHECK_INT(peer->rdp.dpc_active_end, active_end);
    T64_CHECK_INT(peer->rdp.dpc_pipe_open ? 1u : 0u, pipe_open ? 1u : 0u);
    fprintf(stderr, "%s: %s imported, %zu blob bytes\n", label, profile_id,
            length);
  }
  if (peer != NULL) t64_machine_destroy(peer);
  free(blob);
  t64_machine_destroy(source);
}

static void case_v27_roundtrip(void) {
  size_t i;

  for (i = 0u; i < 4u; i++) {
    check_roundtrip_one(v27_ids[i], UINT32_C(0x2000), true, false,
                        "roundtrip-pipe-open-idle");
  }
  check_roundtrip_one(V3_STEM, UINT32_C(0x00400000), false, false,
                      "roundtrip-end-at-ram-limit");
  check_roundtrip_one(V3_STEM, UINT32_C(0x1000), true, true,
                      "roundtrip-xbus-end-at-dmem-limit");
  check_roundtrip_one(V3_STEM, 0u, true, false, "roundtrip-pipe-only");
  check_roundtrip_one(V3_STEM, UINT32_C(0x40), false, false,
                      "roundtrip-end-only");
}

/* ---- base blobs and located fields -------------------------------------- */

typedef struct {
  uint8_t *blob;
  size_t length;
  size_t base;    /* section 8 body offset in the blob */
  size_t scalars; /* depth_image_address; the four others follow */
  size_t active_end;
  size_t pipe_open;
} base_blob;

typedef enum {
  BASE_V27 = 0,
  BASE_V27_XBUS,
  BASE_V26,
  BASE_COUNT
} base_id;

static base_blob bases[BASE_COUNT];

/* Located by the layout of the document and every located value is asserted
 * against the machine the blob came from, so a layout error cannot patch the
 * wrong bytes. */
static bool base_prepare(base_id id) {
  base_blob *b = &bases[id];
  t64_machine *machine;
  size_t body = 0u;
  size_t n;

  if (b->blob != NULL) return true;
  machine = build_idle(id == BASE_V26 ? V2_STEM : V3_STEM);
  if (machine == NULL) return false;
  if (id == BASE_V27) inject(machine, UINT32_C(0x2000), true, false);
  if (id == BASE_V27_XBUS) inject(machine, UINT32_C(0x1000), true, true);
  b->blob = export_blob(machine, &b->length);
  if (b->blob != NULL &&
      find_section(b->blob, T64_STATE_SECTION_RDP_VI, &b->base, &body)) {
    n = rd32(b->blob + b->base + S8_PENDING_COUNT);
    T64_CHECK_INT(n, machine->rdp.pending_triangle_word_count);
    b->scalars = b->base + S8_SCALARS_BASE + 8u * n + S8_TRIANGLE_COVERAGE;
    b->active_end = b->scalars + 20u;
    b->pipe_open = b->scalars + 24u;
    T64_CHECK_INT(rd32(b->blob + b->scalars), machine->rdp.depth_image_address);
    T64_CHECK_INT(rd32(b->blob + b->base + S8_CURRENT),
                  machine->rdp.dpc_current);
    if (id != BASE_V26) {
      T64_CHECK_INT(rd32(b->blob + b->active_end),
                    machine->rdp.dpc_active_end);
      T64_CHECK_INT(rd32(b->blob + b->pipe_open),
                    machine->rdp.dpc_pipe_open ? 1u : 0u);
      T64_CHECK(rd32(b->blob + b->active_end) != 0u);
      T64_CHECK_INT(rd32(b->blob + b->pipe_open), 1u);
    }
    {
      /* the integrity fields of the exporter's blob equal a re-signing from
       * the container definition, so a refusal below is the rule */
      uint8_t *copy = (uint8_t *)malloc(b->length);

      T64_CHECK(copy != NULL);
      if (copy != NULL) {
        (void)memcpy(copy, b->blob, b->length);
        resign_domain(copy, b->length, RS_ALL,
                      id == BASE_V26 ? V26_DOMAIN : V27_DOMAIN);
        T64_CHECK(memcmp(copy, b->blob, b->length) == 0);
        free(copy);
      }
    }
  } else {
    T64_CHECK(false);
  }
  t64_machine_destroy(machine);
  return b->blob != NULL && body != 0u;
}

static void bases_release(void) {
  size_t i;

  for (i = 0u; i < BASE_COUNT; i++) {
    free(bases[i].blob);
    bases[i].blob = NULL;
  }
}

static uint8_t *dup_base(base_id id, size_t *length_out) {
  uint8_t *copy;

  if (!base_prepare(id)) return NULL;
  copy = (uint8_t *)malloc(bases[id].length);
  if (copy == NULL) return NULL;
  (void)memcpy(copy, bases[id].blob, bases[id].length);
  *length_out = bases[id].length;
  return copy;
}

static void sign_blob(base_id id, uint8_t *blob, size_t length) {
  blob_resign_entry(blob, length, T64_STATE_SECTION_RDP_VI);
  resign_domain(blob, length, RS_DECLARED | RS_TRAILER,
                id == BASE_V26 ? V26_DOMAIN : V27_DOMAIN);
}

static uint8_t *edit_word(base_id id, size_t base_offset, uint32_t value,
                          size_t *length_out) {
  uint8_t *blob = dup_base(id, length_out);

  if (blob == NULL) return NULL;
  put32(blob + base_offset, value);
  sign_blob(id, blob, *length_out);
  return blob;
}

/* ---- the hostile rows ---------------------------------------------------- */

static uint8_t *m_end_unaligned(size_t *length) {
  return edit_word(BASE_V27, bases[BASE_V27].active_end, 0x00001004u, length);
}
static uint8_t *m_end_beyond_ram(size_t *length) {
  return edit_word(BASE_V27, bases[BASE_V27].active_end, 0x00400008u, length);
}
static uint8_t *m_end_beyond_dmem_xbus(size_t *length) {
  return edit_word(BASE_V27_XBUS, bases[BASE_V27_XBUS].active_end, 0x00001008u,
                   length);
}
static uint8_t *m_current_above_end(size_t *length) {
  /* active_end 0x2000 in the base; the cursor passes it */
  return edit_word(BASE_V27, bases[BASE_V27].base + S8_CURRENT, 0x00002008u,
                   length);
}
static uint8_t *m_pipe_open_two(size_t *length) {
  return edit_word(BASE_V27, bases[BASE_V27].pipe_open, 2u, length);
}
static uint8_t *m_depth_beyond_ram(size_t *length) {
  return edit_word(BASE_V27, bases[BASE_V27].scalars, 0x00400000u, length);
}
static uint8_t *m_depth_near_detached(size_t *length) {
  return edit_word(BASE_V27, bases[BASE_V27].scalars, 0x00800008u, length);
}
static uint8_t *m_depth_unaligned(size_t *length) {
  return edit_word(BASE_V27, bases[BASE_V27].scalars, 0x00006004u, length);
}
static uint8_t *m_depth_detached_on_26(size_t *length) {
  return edit_word(BASE_V26, bases[BASE_V26].scalars, DETACHED_Z, length);
}
static uint8_t *m_v27_domain_26(size_t *length) {
  uint8_t *blob = dup_base(BASE_V27, length);

  if (blob == NULL) return NULL;
  (void)memcpy(blob + (size_t)rd64(blob + D_CANON_OFF), V26_DOMAIN,
               D_DOMAIN_BYTES);
  resign_domain(blob, *length, RS_ALL, V26_DOMAIN);
  return blob;
}
static uint8_t *m_v26_domain_27(size_t *length) {
  uint8_t *blob = dup_base(BASE_V26, length);

  if (blob == NULL) return NULL;
  (void)memcpy(blob + (size_t)rd64(blob + D_CANON_OFF), V27_DOMAIN,
               D_DOMAIN_BYTES);
  resign_domain(blob, *length, RS_ALL, V27_DOMAIN);
  return blob;
}
static uint8_t *m_state_26_blob(size_t *length) {
  return dup_base(BASE_V26, length);
}
static uint8_t *m_state_27_blob(size_t *length) {
  return dup_base(BASE_V27, length);
}

typedef enum { TARGET_V27 = 0, TARGET_V26, TARGET_COUNT } target_id;

typedef struct {
  const char *name;
  uint32_t status;
  uint32_t reason;
  uint32_t section;
  uint32_t rule;
  target_id target;
  uint8_t *(*mutate)(size_t *length);
} hostile_row;

/* The C table: the same rows in the same order as the inventory file. */
static const hostile_row hostile_rows[] = {
    {"v27-active-end-unaligned", T64_STATUS_STATE_RANGE,
     T64_STATE_REASON_FIELD_RANGE, S8, T64_STATE_RULE_ADDR_RANGE, TARGET_V27,
     m_end_unaligned},
    {"v27-active-end-beyond-ram", T64_STATUS_STATE_RANGE,
     T64_STATE_REASON_FIELD_RANGE, S8, T64_STATE_RULE_ADDR_RANGE, TARGET_V27,
     m_end_beyond_ram},
    {"v27-active-end-beyond-dmem-with-xbus", T64_STATUS_STATE_RANGE,
     T64_STATE_REASON_FIELD_RANGE, S8, T64_STATE_RULE_ADDR_RANGE, TARGET_V27,
     m_end_beyond_dmem_xbus},
    {"v27-current-above-active-end", T64_STATUS_STATE_RANGE,
     T64_STATE_REASON_FIELD_RANGE, S8, T64_STATE_RULE_LEN_LE, TARGET_V27,
     m_current_above_end},
    {"v27-pipe-open-two", T64_STATUS_STATE_RANGE, T64_STATE_REASON_FIELD_RANGE,
     S8, T64_STATE_RULE_BOOL_01, TARGET_V27, m_pipe_open_two},
    {"v27-depth-address-beyond-ram", T64_STATUS_STATE_RANGE,
     T64_STATE_REASON_FIELD_RANGE, S8, T64_STATE_RULE_ADDR_RANGE, TARGET_V27,
     m_depth_beyond_ram},
    {"v27-depth-address-near-detached", T64_STATUS_STATE_RANGE,
     T64_STATE_REASON_FIELD_RANGE, S8, T64_STATE_RULE_ADDR_RANGE, TARGET_V27,
     m_depth_near_detached},
    {"v27-depth-address-unaligned", T64_STATUS_STATE_RANGE,
     T64_STATE_REASON_FIELD_RANGE, S8, T64_STATE_RULE_ADDR_RANGE, TARGET_V27,
     m_depth_unaligned},
    {"v26-depth-address-detached-refused", T64_STATUS_STATE_RANGE,
     T64_STATE_REASON_FIELD_RANGE, S8, T64_STATE_RULE_ADDR_RANGE, TARGET_V26,
     m_depth_detached_on_26},
    {"v27-domain-state-26-text", T64_STATUS_STATE_FORMAT,
     T64_STATE_REASON_SECTION_BOUNDS, 0u, T64_STATE_RULE_NONE, TARGET_V27,
     m_v27_domain_26},
    {"v26-domain-state-27-text", T64_STATUS_STATE_FORMAT,
     T64_STATE_REASON_SECTION_BOUNDS, 0u, T64_STATE_RULE_NONE, TARGET_V26,
     m_v26_domain_27},
    {"v27-machine-state-26-blob", T64_STATUS_STATE_VERSION,
     T64_STATE_REASON_STATE_VERSION, 0u, T64_STATE_RULE_NONE, TARGET_V27,
     m_state_26_blob},
    {"v26-machine-state-27-blob", T64_STATUS_STATE_VERSION,
     T64_STATE_REASON_STATE_VERSION, 0u, T64_STATE_RULE_NONE, TARGET_V26,
     m_state_27_blob},
};
#define HOSTILE_COUNT (sizeof hostile_rows / sizeof hostile_rows[0])

/* ---- the inventory file (docs/spec/state-mutants-v27.txt) ---------------- */

typedef struct {
  const char *name;
  uint32_t value;
} nv;

#define NV_STATUS(x) {#x, (uint32_t)T64_STATUS_##x}
#define NV_REASON(x) {#x, (uint32_t)T64_STATE_REASON_##x}
#define NV_RULE(x) {#x, (uint32_t)T64_STATE_RULE_##x}

static const nv status_names[] = {
    NV_STATUS(STATE_FORMAT),  NV_STATUS(STATE_INTEGRITY),
    NV_STATUS(STATE_VERSION), NV_STATUS(STATE_PROFILE),
    NV_STATUS(STATE_CONTENT), NV_STATUS(STATE_BUILD),
    NV_STATUS(STATE_RANGE),   NV_STATUS(STATE_INVARIANT)};

static const nv reason_names[] = {
    NV_REASON(STATE_VERSION),     NV_REASON(SECTION_BOUNDS),
    NV_REASON(FIELD_RANGE),       NV_REASON(FIELD_DERIVED),
    NV_REASON(FIELD_PADDING),     NV_REASON(FIELD_RESERVED),
    NV_REASON(CONTAINER_VERSION), NV_REASON(TOTAL_LENGTH)};

static const nv rule_names[] = {
    NV_RULE(NONE),       NV_RULE(COUNT_CAP),  NV_RULE(INDEX_LT),
    NV_RULE(ENUM_CLOSED), NV_RULE(BOOL_01),   NV_RULE(ALIGN),
    NV_RULE(ADDR_RANGE), NV_RULE(LEN_LE),     NV_RULE(PROFILE_DERIVED),
    NV_RULE(DERIVED_EQ)};

static bool nv_lookup(const nv *table, size_t count, const char *name,
                      uint32_t *out) {
  size_t i;

  for (i = 0u; i < count; i++) {
    if (strcmp(table[i].name, name) == 0) {
      *out = table[i].value;
      return true;
    }
  }
  return false;
}

#define NV_FIND(table, name, out) \
  nv_lookup(table, sizeof table / sizeof table[0], name, out)

typedef struct {
  char name[64];
  uint32_t status;
  uint32_t reason;
  uint32_t section;
  uint32_t rule;
} inventory_row;

#define INVENTORY_MAX 48u

static size_t inventory_rows;
static inventory_row inventory[INVENTORY_MAX];

static bool inventory_load(void) {
  const char *path = getenv("T64_STATE_MUTANT_INVENTORY_V27");
  FILE *file;
  char line[256];
  bool ok = true;

  if (path == NULL || path[0] == '\0') return false;
  file = fopen(path, "r");
  if (file == NULL) return false;
  inventory_rows = 0u;
  while (fgets(line, sizeof line, file) != NULL) {
    size_t length = strlen(line);
    char *field[5];
    size_t n = 0u;
    char *cursor = line;
    inventory_row *item;

    while (length > 0u &&
           (line[length - 1u] == '\n' || line[length - 1u] == '\r')) {
      line[--length] = '\0';
    }
    if (length == 0u || line[0] == '#') continue;
    while (n < 5u) {
      char *sep = strstr(cursor, " :: ");

      field[n++] = cursor;
      if (sep == NULL) break;
      *sep = '\0';
      cursor = sep + 4;
    }
    if (n != 5u || inventory_rows >= INVENTORY_MAX) {
      ok = false;
      break;
    }
    item = &inventory[inventory_rows++];
    (void)snprintf(item->name, sizeof item->name, "%s", field[0]);
    item->section = (uint32_t)strtoul(field[3], NULL, 10);
    if (!NV_FIND(status_names, field[1], &item->status) ||
        !NV_FIND(reason_names, field[2], &item->reason) ||
        !NV_FIND(rule_names, field[4], &item->rule)) {
      fprintf(stderr, "inventory row %s: unknown name\n", item->name);
      ok = false;
    }
  }
  (void)fclose(file);
  return ok;
}

static void check_inventory(void) {
  size_t i;

  T64_CHECK(inventory_load());
  T64_CHECK_INT(inventory_rows, HOSTILE_COUNT);
  T64_CHECK(inventory_rows >= 9u);
  for (i = 0u; i < inventory_rows && i < HOSTILE_COUNT; i++) {
    const hostile_row *row = &hostile_rows[i];

    if (strcmp(inventory[i].name, row->name) != 0 ||
        inventory[i].status != (uint32_t)row->status ||
        inventory[i].reason != row->reason ||
        inventory[i].section != row->section || inventory[i].rule != row->rule) {
      fprintf(stderr, "inventory row %zu: %s does not match the table row %s\n",
              i, inventory[i].name, row->name);
      T64_CHECK(false);
    }
  }
}

static void run_hostile_row(const hostile_row *row, t64_machine *machine) {
  t64_state_import_report report = T64_STATE_IMPORT_REPORT_INIT;
  snapshot before;
  uint8_t *blob;
  size_t length = 0u;
  t64_status status;

  blob = row->mutate(&length);
  if (blob == NULL) {
    fprintf(stderr, "hostile row %s: no blob\n", row->name);
    T64_CHECK(false);
    return;
  }
  snapshot_take(machine, &before);
  poison_import_report(&report);
  status = t64_machine_state_import(machine, blob, length, 0u, &report);
  if (status != row->status || report.status != row->status ||
      report.reason != row->reason || report.section_id != row->section ||
      report.rule != row->rule) {
    fprintf(stderr,
            "hostile row %s: got status %u reason %u section %u rule %u, "
            "wanted %u %u %u %u\n",
            row->name, (unsigned)status, (unsigned)report.reason,
            (unsigned)report.section_id, (unsigned)report.rule,
            (unsigned)row->status, (unsigned)row->reason,
            (unsigned)row->section, (unsigned)row->rule);
    T64_CHECK(false);
  }
  T64_CHECK(snapshot_matches(machine, &before));
  T64_CHECK(t64_state_summary_is_clear(machine));
  snapshot_free(&before);
  free(blob);
}

/* Accepted neighbours of the refused rows: the same edits at the limit are
 * accepted, so a refusal above is the rule and not the container. */
static void check_accepted_neighbours(void) {
  static const struct {
    base_id base;
    uint32_t value;
    const char *label;
  } edits[] = {
      {BASE_V27, 0x00400000u, "end-at-ram-limit"},
      {BASE_V27, 0x00000000u, "end-zero-unlatched"},
      {BASE_V27_XBUS, 0x00001000u, "xbus-end-at-dmem-limit"},
  };
  size_t i;

  for (i = 0u; i < sizeof edits / sizeof edits[0]; i++) {
    t64_machine *machine = create_admitted(V3_STEM);
    t64_state_import_report report = T64_STATE_IMPORT_REPORT_INIT;
    uint8_t *blob = NULL;
    size_t length = 0u;
    t64_status status;

    if (machine == NULL) return;
    blob = edit_word(edits[i].base, bases[edits[i].base].active_end,
                     edits[i].value, &length);
    T64_CHECK(blob != NULL);
    if (blob != NULL) {
      poison_import_report(&report);
      status = t64_machine_state_import(machine, blob, length, 0u, &report);
      if (status != T64_STATUS_OK) print_report(edits[i].label, status, &report);
      T64_CHECK_INT(status, T64_STATUS_OK);
      if (status == T64_STATUS_OK) {
        T64_CHECK_INT(machine->rdp.dpc_active_end, edits[i].value);
      }
      free(blob);
    }
    t64_machine_destroy(machine);
  }
  {
    /* a latched END of zero with the pipe open and no event, and the cursor
     * past a zero latch, are states of the device (Phase 15 sets them) */
    t64_machine *machine = create_admitted(V3_STEM);
    t64_state_import_report report = T64_STATE_IMPORT_REPORT_INIT;
    size_t length = 0u;
    uint8_t *blob = edit_word(BASE_V27, bases[BASE_V27].base + S8_CURRENT,
                              0x00002000u, &length);
    t64_status status;

    if (machine == NULL) return;
    T64_CHECK(blob != NULL);
    if (blob != NULL) {
      poison_import_report(&report);
      status = t64_machine_state_import(machine, blob, length, 0u, &report);
      T64_CHECK_INT(status, T64_STATUS_OK); /* current == active_end */
      free(blob);
    }
    t64_machine_destroy(machine);
  }
}

static void case_v27_hostile_import(void) {
  size_t i;

  for (i = 0u; i < BASE_COUNT; i++) T64_CHECK(base_prepare((base_id)i));
  check_inventory();
  for (i = 0u; i < HOSTILE_COUNT; i++) {
    t64_machine *machine =
        create_admitted(hostile_rows[i].target == TARGET_V26 ? V2_STEM
                                                              : V3_STEM);

    if (machine == NULL) continue;
    run_hostile_row(&hostile_rows[i], machine);
    t64_machine_destroy(machine);
  }
  check_accepted_neighbours();
  bases_release();
}

/* ---- Z image ------------------------------------------------------------- */

/* Run one SetZImage command through the DP registers on an idle machine: the
 * command word is written at 0x100, the registers are written and the machine
 * advances until the work events are done. */
static t64_machine *run_set_z_image(const char *profile_id, uint32_t address) {
  t64_machine *machine = build_idle(profile_id);
  uint8_t word[8];

  if (machine == NULL) return NULL;
  put64(word, UINT64_C(0x3e00000000000000) | (uint64_t)address);
  (void)memcpy(machine->ram + UINT32_C(0x100), word, sizeof word);
  T64_CHECK_INT(t64_machine_bus_write(machine, DP_START, 4u, UINT32_C(0x100)),
                T64_STATUS_OK);
  T64_CHECK_INT(t64_machine_bus_write(machine, DP_END, 4u, UINT32_C(0x108)),
                T64_STATUS_OK);
  T64_CHECK(advance_to(machine, machine->tick + 1000u));
  T64_CHECK(!machine->rdp.busy);
  return machine;
}

static void check_live_z_image(const char *profile_id, uint32_t address,
                               bool accepted, const char *label) {
  t64_machine *machine = run_set_z_image(profile_id, address);

  if (machine == NULL) return;
  if (accepted != (machine->rdp.depth_image_valid &&
                   machine->rdp.refusal_reason == T64_RDP_REFUSAL_NONE)) {
    fprintf(stderr, "%s: %s address 0x%08x valid %d refusal %u\n", label,
            profile_id, (unsigned)address, machine->rdp.depth_image_valid ? 1 : 0,
            (unsigned)machine->rdp.refusal_reason);
  }
  T64_CHECK(accepted == machine->rdp.depth_image_valid);
  if (accepted) {
    T64_CHECK_INT(machine->rdp.refusal_reason, T64_RDP_REFUSAL_NONE);
    T64_CHECK_INT(machine->rdp.depth_image_address, address);
    T64_CHECK_INT(machine->rdp.command_count, 1u);
  } else {
    T64_CHECK_INT(machine->rdp.refusal_reason, T64_RDP_REFUSAL_INVALID_IMAGE);
    T64_CHECK_INT(machine->rdp.depth_image_address, 0u);
  }
  /* the command writes no memory: only the command bytes at 0x100 differ from
   * a fresh machine's RDRAM, and the hidden depth table stays zero */
  {
    size_t i;
    size_t hidden = 0u;

    for (i = 0u; i < 2097152u; i++) {
      if (machine->rdp_depth_hidden[i] != 0u) hidden++;
    }
    T64_CHECK_INT(hidden, 0u);
  }
  t64_machine_destroy(machine);
}

static void case_v27_zimage(void) {
  t64_machine *source;
  t64_machine *peer;
  t64_state_import_report report = T64_STATE_IMPORT_REPORT_INIT;
  t64_status status = T64_STATUS_OK;
  uint8_t *blob;
  size_t length = 0u;

  /* software policy: the detached image address is accepted on state 27 only;
   * docs/spec/rdp.md does not state it (see the spec section) */
  check_live_z_image(V3_STEM, DETACHED_Z, true, "z-detached-v27");
  check_live_z_image(V3_STEM "-s32k", DETACHED_Z, true, "z-detached-v27-s32k");
  check_live_z_image(V2_STEM, DETACHED_Z, false, "z-detached-v26");
  check_live_z_image(V2_STEM "-s32k", DETACHED_Z, false,
                     "z-detached-v26-s32k");
  /* every other address beyond RDRAM stays refused on state 27 */
  check_live_z_image(V3_STEM, 0x00800008u, false, "z-near-detached-v27");
  check_live_z_image(V3_STEM, 0x00400000u, false, "z-at-ram-end-v27");
  check_live_z_image(V3_STEM, 0x00700000u, false, "z-between-v27");
  check_live_z_image(V3_STEM, 0x00000004u, false, "z-unaligned-v27");
  /* the normal range is unchanged on both versions */
  check_live_z_image(V3_STEM, 0x003ffff8u, true, "z-last-v27");
  check_live_z_image(V2_STEM, 0x003ffff8u, true, "z-last-v26");

  /* the importer follows: state 27 round trips the detached image */
  source = run_set_z_image(V3_STEM, DETACHED_Z);
  if (source == NULL) return;
  blob = export_blob(source, &length);
  if (blob != NULL) {
    peer = import_fresh(V3_STEM, blob, length, "z-detached-import", &status,
                        &report);
    T64_CHECK_INT(status, T64_STATUS_OK);
    if (status == T64_STATUS_OK) {
      T64_CHECK_INT(peer->rdp.depth_image_address, DETACHED_Z);
      T64_CHECK(peer->rdp.depth_image_valid);
      T64_CHECK(digests_equal(source, peer));
    }
    if (peer != NULL) t64_machine_destroy(peer);
    free(blob);
  }
  t64_machine_destroy(source);
  /* and state 26 refuses the same word in a blob (the row of the hostile case
   * v26-depth-address-detached-refused); the live refusal is above */
}


/* ---- the independent container v3 decoder ------------------------------- */

static unsigned file_sequence;

static bool write_blob_file(const char *label, const uint8_t *bytes,
                            size_t length, char *path_out, size_t capacity) {
  const char *directory = getenv("T64_STATE_V3_SCRATCH_DIR");
  size_t written = 0u;
  int fd;

  if (directory == NULL || directory[0] == '\0') {
    T64_CHECK(false);
    return false;
  }
  if (mkdir(directory, 0700) != 0 && errno != EEXIST) {
    T64_CHECK(false);
    return false;
  }
  if (snprintf(path_out, capacity, "%s/%s-%ld-%u.sta", directory, label,
               (long)getpid(), file_sequence++) >= (int)capacity) {
    T64_CHECK(false);
    return false;
  }
  (void)unlink(path_out);
  fd = open(path_out, O_WRONLY | O_CREAT | O_EXCL, 0600);
  if (fd < 0) {
    T64_CHECK(false);
    return false;
  }
  while (written < length) {
    const ssize_t count = write(fd, bytes + written, length - written);

    if (count < 0 && errno == EINTR) continue;
    if (count <= 0) break;
    written += (size_t)count;
  }
  if (close(fd) != 0 || written != length) {
    (void)unlink(path_out);
    T64_CHECK(false);
    return false;
  }
  return true;
}

/* Runs `python3 -B -I SCRIPT --blob PATH` and captures its one output line.
 * Returns the exit status (0 accepted, 1 refused, 2 usage) or -1. */
static int run_decoder(const char *script, const char *path, char *out,
                       size_t capacity) {
  int pipe_fds[2];
  pid_t pid;
  int status = 0;
  size_t used = 0u;

  out[0] = '\0';
  if (script == NULL || script[0] == '\0' || pipe(pipe_fds) != 0) return -1;
  pid = fork();
  if (pid < 0) return -1;
  if (pid == 0) {
    char python[] = "python3";
    char no_bytecode[] = "-B";
    char isolated[] = "-I";
    char blob_option[] = "--blob";
    char *args[7];

    (void)close(pipe_fds[0]);
    (void)dup2(pipe_fds[1], STDOUT_FILENO);
    args[0] = python;
    args[1] = no_bytecode;
    args[2] = isolated;
    args[3] = (char *)(uintptr_t)script;
    args[4] = blob_option;
    args[5] = (char *)(uintptr_t)path;
    args[6] = NULL;
    execvp(python, args);
    _exit(127);
  }
  (void)close(pipe_fds[1]);
  for (;;) {
    const ssize_t count = read(pipe_fds[0], out + used, capacity - 1u - used);

    if (count < 0 && errno == EINTR) continue;
    if (count <= 0) break;
    used += (size_t)count;
    if (used + 1u >= capacity) break;
  }
  out[used] = '\0';
  (void)close(pipe_fds[0]);
  while (waitpid(pid, &status, 0) < 0) {
    if (errno != EINTR) return -1;
  }
  return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

static int decode_blob(const char *label, const uint8_t *bytes, size_t length,
                       char *out, size_t capacity) {
  char path[512];
  int status;

  if (!write_blob_file(label, bytes, length, path, sizeof path)) return -1;
  status = run_decoder(getenv("T64_STATE_DECODER_V3"), path, out, capacity);
  (void)unlink(path);
  return status;
}

static bool has_pair(const char *line, const char *key, unsigned long long v) {
  char text[96];

  (void)snprintf(text, sizeof text, "\"%s\":\"%llu\"", key, v);
  return strstr(line, text) != NULL;
}

static void case_v27_decode(void) {
  static char line[8192];
  size_t i;

  for (i = 0u; i < 4u; i++) {
    t64_machine *machine = build_idle(v27_ids[i]);
    uint8_t *blob;
    size_t length = 0u;
    const uint32_t active_end = UINT32_C(0x2000) + (uint32_t)i * 8u;

    if (machine == NULL) continue;
    inject(machine, active_end, (i & 1u) == 0u, false);
    machine->rdp.depth_image_address = DETACHED_Z;
    blob = export_blob(machine, &length);
    if (blob != NULL) {
      T64_CHECK_INT(decode_blob("v3", blob, length, line, sizeof line), 0);
      T64_CHECK(strstr(line, "\"status\":\"accepted\"") != NULL);
      T64_CHECK(has_pair(line, "container_version", 3u));
      T64_CHECK(has_pair(line, "state_serialization_version", 27u));
      T64_CHECK(has_pair(line, "dpc_active_end", active_end));
      T64_CHECK(has_pair(line, "dpc_pipe_open", (i & 1u) == 0u ? 1u : 0u));
      T64_CHECK(has_pair(line, "depth_image_address", DETACHED_Z));
      T64_CHECK(has_pair(line, "guest_tick", machine->tick));
      /* the pairing: container version 2 or 1 with state 27 is refused */
      put32(blob + 0x008u, 2u);
      T64_CHECK_INT(decode_blob("v3-word2", blob, length, line, sizeof line), 1);
      T64_CHECK(strstr(line, "\"kind\":\"container-version\"") != NULL);
      put32(blob + 0x008u, 1u);
      T64_CHECK_INT(decode_blob("v3-word1", blob, length, line, sizeof line), 1);
      T64_CHECK(strstr(line, "\"kind\":\"container-version\"") != NULL);
      /* a state 26 word with container version 3 is refused too */
      put32(blob + 0x008u, 3u);
      put32(blob + 0x00Cu, 26u);
      T64_CHECK_INT(decode_blob("v3-s26", blob, length, line, sizeof line), 1);
      T64_CHECK(strstr(line, "\"kind\":\"container-version\"") != NULL);
      free(blob);
    }
    t64_machine_destroy(machine);
  }
  {
    /* a state 26 blob decodes as container version 2 without the new keys */
    t64_machine *machine = build_idle(V2_STEM);
    size_t length = 0u;
    uint8_t *blob = machine == NULL ? NULL : export_blob(machine, &length);

    if (blob != NULL) {
      T64_CHECK_INT(decode_blob("v2", blob, length, line, sizeof line), 0);
      T64_CHECK(has_pair(line, "container_version", 2u));
      T64_CHECK(strstr(line, "dpc_active_end") == NULL);
      free(blob);
    }
    if (machine != NULL) t64_machine_destroy(machine);
  }
}

int main(int argc, char **argv) {
  static const char *const cases[] = {"v27-roundtrip", "v27-hostile-import",
                                      "v27-zimage", "v27-decode"};

  if (argc == 2 && strcmp(argv[1], "--list-cases") == 0) {
    size_t index;

    for (index = 0u; index < sizeof cases / sizeof cases[0]; index++) {
      printf("%s\n", cases[index]);
    }
    return 0;
  }
  if (argc == 3 && strcmp(argv[1], "--case") == 0) {
    if (strcmp(argv[2], "v27-roundtrip") == 0) {
      case_v27_roundtrip();
      return T64_TEST_FINISH("unit.core.state.v27-roundtrip");
    }
    if (strcmp(argv[2], "v27-hostile-import") == 0) {
      case_v27_hostile_import();
      return T64_TEST_FINISH("unit.core.state.v27-hostile-import");
    }
    if (strcmp(argv[2], "v27-decode") == 0) {
      case_v27_decode();
      return T64_TEST_FINISH("repo.state-decode-v3");
    }
    if (strcmp(argv[2], "v27-zimage") == 0) {
      case_v27_zimage();
      return T64_TEST_FINISH("unit.core.state.v27-zimage");
    }
    fprintf(stderr, "unknown case: %s\n", argv[2]);
    return 2;
  }
  fprintf(stderr, "usage: %s [--list-cases|--case NAME]\n", argv[0]);
  return 2;
}
