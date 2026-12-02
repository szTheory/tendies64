/*
 * VID-08 survives export and import (Phase 15, plan 15-01): row R10 of docs/spec/dpc-pending-cases.md, which
 * was committed (and its commit recorded in docs/evidence/phase13-bases.txt) before this file existed. The
 * authored writes, the cut classes, their first ticks and the registers at each cut are copied from that row;
 * none of the numbers is recorded emulator output.
 *
 * Cases (registered as unit.core.state.v27-dpc.<case>):
 *   cut-export       observe the whole run tick by tick, select the first tick of each class, assert the
 *                    class there, export, import into a fresh machine of the same id (equal digest at the
 *                    cut), replay the remaining writes on the imported machine and require the DPC register
 *                    reads of the whole run at every tick and its digest at the later cuts and at the end
 *   import-doctored  export at the class (i) cut, change one DPC field (CURRENT, then START) and re-sign:
 *                    each variant is refused or digests differently
 *
 * Public calls for the run, digest, export and import; internal members (core/t64_internal.h) are read only
 * to evaluate the cut classes.
 *
 * usage: test_state_v27_dpc --list-cases | --case NAME
 */
#include "state_import_helpers.h"

#define FAMILY_ID "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k"
#define V27_DOMAIN "t64.state.si.27"

#define DP_START UINT32_C(0x04100000)
#define DP_END UINT32_C(0x04100004)
#define DP_CURRENT UINT32_C(0x04100008)
#define DP_STATUS UINT32_C(0x0410000c)
#define MI_DP UINT32_C(0x20)
#define IMAGE UINT32_C(0x00200000)
#define IMAGE_BYTES 512u
#define RUN_FIRST UINT64_C(1000)
#define RUN_LAST UINT64_C(1030)
#define RUN_TICKS ((size_t)(RUN_LAST - RUN_FIRST + 1u))

static const struct {
  uint32_t address;
  uint64_t word;
} command_list[] = {
    {UINT32_C(0x00100000), UINT64_C(0x3F10001F00200000)}, /* S0 SetColorImage */
    {UINT32_C(0x00100008), UINT64_C(0x2D00000000080020)}, /* S1 SetScissor */
    {UINT32_C(0x00100010), UINT64_C(0x2F30000000000000)}, /* S2 SetOtherModes */
    {UINT32_C(0x00100018), UINT64_C(0x37000000F801F801)}, /* S3 SetFillColor */
    {UINT32_C(0x00100020), UINT64_C(0x3600C00000000000)}, /* F0 FillRect row 0 */
    {UINT32_C(0x00100028), UINT64_C(0x2900000000000000)}, /* F1 SyncFull */
    {UINT32_C(0x00100100), UINT64_C(0x3700000007C107C1)}, /* H0 SetFillColor */
    {UINT32_C(0x00100108), UINT64_C(0x3600C00400000004)}, /* H1 FillRect row 1 */
    {UINT32_C(0x00100110), UINT64_C(0x2900000000000000)}, /* H2 SyncFull */
};

/* R10 writes. */
static const struct {
  uint64_t tick;
  uint32_t address;
  uint32_t value;
} writes[] = {
    {UINT64_C(1000), DP_START, UINT32_C(0x00100000)},
    {UINT64_C(1000), DP_END, UINT32_C(0x00100020)},
    {UINT64_C(1002), DP_START, UINT32_C(0x00100100)},
    {UINT64_C(1004), DP_END, UINT32_C(0x00100110)},
    {UINT64_C(1020), DP_END, UINT32_C(0x00100118)},
};

/* R10 cut table: class, first tick, START, END, CURRENT, STATUS. */
static const struct {
  const char *name;
  uint64_t tick;
  uint32_t regs[4];
} cut_table[3] = {
    {"(i) START latched while a transfer runs", UINT64_C(1002),
     {UINT32_C(0x00100100), UINT32_C(0x00100020), UINT32_C(0x00100008), UINT32_C(0x5E8)}},
    {"(ii) drained-but-open pipe", UINT64_C(1013),
     {UINT32_C(0x00100100), UINT32_C(0x00100110), UINT32_C(0x00100110), UINT32_C(0x0E0)}},
    {"(iii) non-zero running END latch", UINT64_C(1000),
     {UINT32_C(0x00100000), UINT32_C(0x00100020), UINT32_C(0x00100000), UINT32_C(0x1E8)}},
};

static const uint8_t row_green[8] = {0x07, 0xC1, 0x07, 0xC1, 0x07, 0xC1, 0x07, 0xC1};

/* Digests are taken at the three cut ticks and at the end of the run (a digest hashes the whole RDRAM,
 * so one per tick would cost seconds); the DPC registers are read at every tick. */
typedef struct {
  uint8_t digest[T64_DIGEST_SIZE];
  uint32_t regs[4];
  bool digested;
} tick_record;

static void put_word(t64_machine *machine, uint32_t address, uint64_t word) {
  uint32_t i;

  for (i = 0u; i < 8u; i++) {
    machine->ram[address + i] = (uint8_t)(word >> (56u - 8u * i));
  }
}

/* Common setup of the document (spin loop, command list, zeroed image, tick 1000). */
static t64_machine *setup(void) {
  t64_machine *machine = create_admitted(FAMILY_ID);
  size_t i;

  if (machine == NULL) return NULL;
  machine->ram[UINT32_C(0x1000)] = 0x08u;
  machine->ram[UINT32_C(0x1001)] = 0x00u;
  machine->ram[UINT32_C(0x1002)] = 0x04u;
  machine->ram[UINT32_C(0x1003)] = 0x00u;
  (void)memset(machine->ram + UINT32_C(0x1004), 0, 4u);
  machine->cpu.pc = UINT32_C(0x80001000);
  machine->cpu.pc_full = t64_cpu_canonical_address(machine->cpu.pc);
  for (i = 0u; i < sizeof command_list / sizeof command_list[0]; i++) {
    put_word(machine, command_list[i].address, command_list[i].word);
  }
  (void)memset(machine->ram + IMAGE, 0, IMAGE_BYTES);
  if (!advance_to(machine, RUN_FIRST) || machine->rdp.dpc_start != 0u ||
      machine->rdp.dpc_end != 0u || machine->rdp.dpc_current != 0u ||
      (machine->mi_pending & MI_DP) != 0u) {
    fprintf(stderr, "setup: precondition failed\n");
    T64_CHECK(false);
    t64_machine_destroy(machine);
    return NULL;
  }
  return machine;
}

static bool apply_writes(t64_machine *machine, uint64_t tick) {
  size_t i;
  bool ok = true;

  for (i = 0u; i < sizeof writes / sizeof writes[0]; i++) {
    if (writes[i].tick == tick) {
      const t64_status status =
          t64_machine_bus_write(machine, writes[i].address, 4u, writes[i].value);
      T64_CHECK_INT(status, T64_STATUS_OK);
      if (status != T64_STATUS_OK) {
        fprintf(stderr, "tick %llu: write 0x%08x to 0x%08x returned %d\n",
                (unsigned long long)tick, (unsigned)writes[i].value,
                (unsigned)writes[i].address, (int)status);
        ok = false;
      }
    }
  }
  return ok;
}

static void read_regs(t64_machine *machine, uint32_t regs[4]) {
  static const uint32_t addresses[4] = {DP_START, DP_END, DP_CURRENT, DP_STATUS};
  size_t i;

  for (i = 0u; i < 4u; i++) {
    regs[i] = UINT32_C(0xdeadbeef);
    T64_CHECK_INT(t64_machine_bus_read(machine, addresses[i], 4u, &regs[i]), T64_STATUS_OK);
  }
}

static bool digest_tick(uint64_t tick) {
  size_t c;

  if (tick == RUN_LAST) return true;
  for (c = 0u; c < 3u; c++) {
    if (tick == cut_table[c].tick) return true;
  }
  return false;
}

static void record(t64_machine *machine, tick_record *out) {
  out->digested = digest_tick(machine->tick);
  if (out->digested) {
    (void)digest_of(machine, out->digest);
  } else {
    (void)memset(out->digest, 0, sizeof out->digest);
  }
  read_regs(machine, out->regs);
}

/* The three cut classes of R10, evaluated after every event and every write of the tick. */
static bool class_holds(const t64_machine *machine, size_t which) {
  const t64_rdp_state *rdp = &machine->rdp;

  switch (which) {
  case 0u:
    return rdp->dpc_start_valid && rdp->dpc_current < rdp->dpc_active_end;
  case 1u:
    return rdp->dpc_pipe_open && rdp->dpc_current == rdp->dpc_active_end &&
           !rdp->command_pending && !rdp->render_active && !rdp->fence_pending &&
           !rdp->texrect_pending &&
           count_events(machine, T64_RDP_DEVICE, T64_RDP_EVENT_WORK) == 0u;
  default:
    return rdp->dpc_active_end != 0u && rdp->dpc_current < rdp->dpc_active_end;
  }
}

/* Advances one machine from its tick to RUN_LAST, applying the writes of each later tick, and compares
 * every tick with the whole-run record. */
static bool continue_and_compare(t64_machine *machine, const tick_record *whole,
                                 const char *label) {
  uint64_t tick;
  bool equal = true;

  for (tick = machine->tick + 1u; tick <= RUN_LAST; tick++) {
    tick_record now;
    const tick_record *want = &whole[tick - RUN_FIRST];

    if (!advance_to(machine, tick) || !apply_writes(machine, tick)) return false;
    record(machine, &now);
    if (now.digested != want->digested ||
        memcmp(now.digest, want->digest, sizeof now.digest) != 0 ||
        memcmp(now.regs, want->regs, sizeof now.regs) != 0) {
      if (equal) {
        fprintf(stderr, "%s: tick %llu differs from the whole run (START 0x%08x END 0x%08x "
                "CURRENT 0x%08x STATUS 0x%08x)\n", label, (unsigned long long)tick,
                (unsigned)now.regs[0], (unsigned)now.regs[1], (unsigned)now.regs[2],
                (unsigned)now.regs[3]);
      }
      equal = false;
    }
  }
  T64_CHECK(equal);
  return equal;
}

/* The whole run: per-tick records and the first tick of each class. */
static bool observe_whole(tick_record whole[RUN_TICKS], uint64_t first[3]) {
  t64_machine *machine = setup();
  uint64_t tick;
  size_t c;

  if (machine == NULL) return false;
  for (c = 0u; c < 3u; c++) first[c] = 0u;
  for (tick = RUN_FIRST; tick <= RUN_LAST; tick++) {
    if (!advance_to(machine, tick) || !apply_writes(machine, tick)) {
      t64_machine_destroy(machine);
      return false;
    }
    record(machine, &whole[tick - RUN_FIRST]);
    for (c = 0u; c < 3u; c++) {
      if (first[c] == 0u && class_holds(machine, c)) first[c] = tick;
    }
  }
  /* End of run (R10): STATUS 0x080, MI DP set, row 1 x 0..3 green. */
  T64_CHECK_INT(whole[RUN_TICKS - 1u].regs[3], UINT32_C(0x080));
  T64_CHECK_INT(machine->mi_pending & MI_DP, MI_DP);
  T64_CHECK(memcmp(machine->ram + IMAGE + UINT32_C(0x40), row_green, 8u) == 0);
  t64_machine_destroy(machine);
  for (c = 0u; c < 3u; c++) {
    if (first[c] == 0u) {
      fprintf(stderr, "cut class %s never holds in the run\n", cut_table[c].name);
      T64_CHECK(false);
      return false;
    }
  }
  return true;
}

/* A machine at the cut tick (writes of that tick applied) that holds its class and the R10 registers. */
static t64_machine *source_at_cut(size_t which, uint64_t tick) {
  t64_machine *machine = setup();
  uint64_t t;
  uint32_t regs[4];
  size_t i;

  if (machine == NULL) return NULL;
  for (t = RUN_FIRST; t <= tick; t++) {
    if (!advance_to(machine, t) || !apply_writes(machine, t)) {
      t64_machine_destroy(machine);
      return NULL;
    }
  }
  if (!class_holds(machine, which)) {
    fprintf(stderr, "cut %llu does not hold class %s\n", (unsigned long long)tick,
            cut_table[which].name);
    T64_CHECK(false);
    t64_machine_destroy(machine);
    return NULL;
  }
  read_regs(machine, regs);
  for (i = 0u; i < 4u; i++) {
    T64_CHECK_INT(regs[i], cut_table[which].regs[i]);
    if (regs[i] != cut_table[which].regs[i]) {
      fprintf(stderr, "cut %s: register %zu observed 0x%08x expected 0x%08x\n",
              cut_table[which].name, i, (unsigned)regs[i],
              (unsigned)cut_table[which].regs[i]);
    }
  }
  return machine;
}

static t64_machine *import_fresh(const uint8_t *blob, size_t length, t64_status *status_out,
                                 t64_state_import_report *report) {
  t64_machine *peer = create_admitted(FAMILY_ID);

  if (peer == NULL) return NULL;
  poison_import_report(report);
  *status_out = t64_machine_state_import(peer, blob, length, 0u, report);
  return peer;
}

static void case_cut_export(void) {
  tick_record whole[RUN_TICKS];
  uint64_t first[3];
  size_t c;

  if (!observe_whole(whole, first)) return;
  for (c = 0u; c < 3u; c++) {
    t64_machine *source;
    t64_machine *peer;
    uint8_t *blob;
    size_t length = 0u;
    t64_status status = T64_STATUS_OK;
    t64_state_import_report report = T64_STATE_IMPORT_REPORT_INIT;
    char label[96];

    T64_CHECK_INT(first[c], cut_table[c].tick);
    if (first[c] != cut_table[c].tick) {
      fprintf(stderr, "class %s: first tick observed %llu expected %llu\n", cut_table[c].name,
              (unsigned long long)first[c], (unsigned long long)cut_table[c].tick);
    }
    (void)snprintf(label, sizeof label, "cut %s at %llu", cut_table[c].name,
                   (unsigned long long)first[c]);
    source = source_at_cut(c, first[c]);
    if (source == NULL) continue;
    blob = export_blob(source, &length);
    if (blob == NULL) {
      t64_machine_destroy(source);
      continue;
    }
    peer = import_fresh(blob, length, &status, &report);
    T64_CHECK_INT(status, T64_STATUS_OK);
    if (status != T64_STATUS_OK) {
      fprintf(stderr, "%s: import refused: status %u reason %u section %u rule %u\n", label,
              (unsigned)status, (unsigned)report.reason, (unsigned)report.section_id,
              (unsigned)report.rule);
    }
    if (peer != NULL && status == T64_STATUS_OK) {
      T64_CHECK(digests_equal(source, peer));
      T64_CHECK(class_holds(peer, c));
      (void)continue_and_compare(peer, whole, label);
      T64_CHECK(memcmp(peer->ram + IMAGE + UINT32_C(0x40), row_green, 8u) == 0);
      T64_CHECK_INT(peer->mi_pending & MI_DP, MI_DP);
      printf("%s: exported, imported and equal to the whole run to tick %llu\n", label,
             (unsigned long long)RUN_LAST);
    }
    if (peer != NULL) t64_machine_destroy(peer);
    t64_machine_destroy(source);
    free(blob);
  }
}

/* The re-signing of core/tests/test_state_v27_microcode.c (domain text of the blob), written from the
 * container definition, never by calling a production helper. */
static void resign_domain(uint8_t *blob, size_t length, const char *domain) {
  const uint32_t count = rd32(blob + 0x018u);
  t64_sha256_ctx context;
  uint8_t digest[T64_DIGEST_SIZE];
  uint32_t i;

  if (length < D_TABLE + D_TRAILER_BYTES || count > 32u) return;
  for (i = 0u; i < count; i++) {
    uint8_t *entry = blob + D_TABLE + (size_t)D_ENTRY * i;
    const uint64_t offset = rd64(entry + E_OFF);
    const uint64_t body = rd64(entry + E_LEN);

    if (offset <= length && body <= length - offset) {
      sha_of(blob + offset, (size_t)body, entry + E_HASH);
    }
  }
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
  sha_of(blob, length - D_TRAILER_BYTES, blob + length - D_TRAILER_BYTES);
}

/* The offset of the unique big-endian triple (START, END, CURRENT) that opens the RDP block, or 0. */
static size_t locate_dpc_triple(const uint8_t *blob, size_t length, const t64_machine *machine) {
  uint8_t triple[12];
  size_t found = 0u;
  size_t hits = 0u;
  size_t i;

  put32(triple, machine->rdp.dpc_start);
  put32(triple + 4u, machine->rdp.dpc_end);
  put32(triple + 8u, machine->rdp.dpc_current);
  for (i = 0u; i + sizeof triple <= length; i++) {
    if (memcmp(blob + i, triple, sizeof triple) == 0) {
      found = i;
      hits++;
    }
  }
  T64_CHECK_INT(hits, 1u);
  return hits == 1u ? found : 0u;
}

static void case_import_doctored(void) {
  /* R10 doctored variants at the class (i) cut: CURRENT 0x00100008 -> 0x00100028 (field offset 8),
   * START 0x00100100 -> 0x00100108 (field offset 0). */
  static const struct {
    const char *name;
    size_t field;
    uint32_t from;
    uint32_t to;
  } variants[2] = {
      {"CURRENT past the running end", 8u, UINT32_C(0x00100008), UINT32_C(0x00100028)},
      {"START moved by 8", 0u, UINT32_C(0x00100100), UINT32_C(0x00100108)},
  };
  t64_machine *source = source_at_cut(0u, cut_table[0].tick);
  uint8_t *blob;
  size_t length = 0u;
  size_t at;
  size_t v;

  if (source == NULL) return;
  blob = export_blob(source, &length);
  if (blob == NULL) {
    t64_machine_destroy(source);
    return;
  }
  at = locate_dpc_triple(blob, length, source);
  T64_CHECK(at != 0u);
  for (v = 0u; v < 2u && at != 0u; v++) {
    uint8_t *copy = (uint8_t *)malloc(length);
    t64_state_import_report report = T64_STATE_IMPORT_REPORT_INIT;
    t64_status status = T64_STATUS_OK;
    t64_machine *peer;

    T64_CHECK(copy != NULL);
    if (copy == NULL) break;
    (void)memcpy(copy, blob, length);
    resign_domain(copy, length, V27_DOMAIN);
    T64_CHECK(memcmp(copy, blob, length) == 0);
    T64_CHECK_INT(rd32(copy + at + variants[v].field), variants[v].from);
    put32(copy + at + variants[v].field, variants[v].to);
    resign_domain(copy, length, V27_DOMAIN);
    peer = import_fresh(copy, length, &status, &report);
    if (status != T64_STATUS_OK) {
      printf("doctored %s: refused (status %u reason %u section %u rule %u)\n", variants[v].name,
             (unsigned)status, (unsigned)report.reason, (unsigned)report.section_id,
             (unsigned)report.rule);
      T64_CHECK(true);
    } else if (peer != NULL) {
      const bool differs = !digests_equal(source, peer);

      printf("doctored %s: accepted; digest %s the source\n", variants[v].name,
             differs ? "differs from" : "equals");
      T64_CHECK(differs);
    }
    if (peer != NULL) t64_machine_destroy(peer);
    free(copy);
  }
  free(blob);
  t64_machine_destroy(source);
}

static const struct {
  const char *name;
  void (*run)(void);
} cases[] = {
    {"cut-export", case_cut_export},
    {"import-doctored", case_import_doctored},
};

int main(int argc, char **argv) {
  size_t i;

  if (argc == 2 && strcmp(argv[1], "--list-cases") == 0) {
    for (i = 0u; i < sizeof cases / sizeof cases[0]; i++) puts(cases[i].name);
    return 0;
  }
  if (argc != 3 || strcmp(argv[1], "--case") != 0) {
    fputs("usage: test_state_v27_dpc --list-cases | --case NAME\n", stderr);
    return 2;
  }
  for (i = 0u; i < sizeof cases / sizeof cases[0]; i++) {
    if (strcmp(argv[2], cases[i].name) == 0) {
      cases[i].run();
      return T64_TEST_FINISH(argv[2]);
    }
  }
  fprintf(stderr, "unknown case %s\n", argv[2]);
  return 2;
}
