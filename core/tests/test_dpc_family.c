/*
 * DPC pending START, incremental END and busy-until-SyncFull on the v1.3 family (Phase 15, plan 15-01,
 * VID-08).
 *
 * Every expected register value, status sum, tick and pixel is copied from docs/spec/dpc-pending-cases.md,
 * which was committed (and its commit recorded in docs/evidence/phase13-bases.txt) before this file existed.
 * The row and its label are named in a comment at each check. None of the numbers is recorded emulator output.
 *
 * Cases (registered as unit.core.dpc.<case>):
 *   latch-start          R1, R2, R3 (cited (secondary))
 *   start-while-busy     R4 (cited; drain tick software policy), R4b (cited), R9 (software policy)
 *   incremental-end      R5 (cited (secondary))
 *   zero-length          R6 (cited; closed pipe of the zero-byte transfer software policy)
 *   busy-until-syncfull  R7 (software policy, unqualified against hardware)
 *   refused-writes       R8 (existing transport behaviour and software policy)
 *   legacy-unchanged     R11 on si-v2-s32k and rdp-vi-filter-v9-ai-v1 (existing transport behaviour)
 *
 * usage: test_dpc_family --list-cases | --case NAME
 */
#include "state_import_helpers.h"

#define FAMILY_ID "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k"
#define LEGACY_SI_V2_ID "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k"
#define LEGACY_AI_V1_ID \
  "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-filter-v9-ai-v1"

#define DP_START UINT32_C(0x04100000)
#define DP_END UINT32_C(0x04100004)
#define DP_CURRENT UINT32_C(0x04100008)
#define DP_STATUS UINT32_C(0x0410000c)
#define DP_CLOCK UINT32_C(0x04100010)
#define MI_DP UINT32_C(0x20)

/* Authored command list of the document (section "Authored command list"). */
#define LIST_S UINT32_C(0x00100000)
#define LIST_S_END UINT32_C(0x00100020)
#define LIST_F_END UINT32_C(0x00100030)
#define LIST_H UINT32_C(0x00100100)
#define LIST_H_END UINT32_C(0x00100118)
#define IMAGE UINT32_C(0x00200000)
#define IMAGE_BYTES 512u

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

static const uint8_t row_red[8] = {0xF8, 0x01, 0xF8, 0x01, 0xF8, 0x01, 0xF8, 0x01};
static const uint8_t row_green[8] = {0x07, 0xC1, 0x07, 0xC1, 0x07, 0xC1, 0x07, 0xC1};
static const uint8_t row_zero[8] = {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u};

static void put_word(t64_machine *machine, uint32_t address, uint64_t word) {
  uint32_t i;

  for (i = 0u; i < 8u; i++) {
    machine->ram[address + i] = (uint8_t)(word >> (56u - 8u * i));
  }
}

/* Common setup of the document: admitted machine, spin loop at RAM 0x1000 (j 0x80001000; nop), the
 * command list written, the image zeroed, advanced to tick 1000 with the DPC idle. */
static t64_machine *setup(const char *profile_id) {
  t64_machine *machine = create_admitted(profile_id);
  uint32_t value = 0u;
  size_t i;

  if (machine == NULL) {
    fprintf(stderr, "setup: create failed for %s\n", profile_id);
    return NULL;
  }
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
  if (!advance_to(machine, UINT64_C(1000)) ||
      machine->profile.rdram_bytes != UINT32_C(0x400000) ||
      !t64_has_rdp_vi_profile(machine) ||
      (machine->mi_pending & MI_DP) != 0u ||
      count_events(machine, T64_RDP_DEVICE, T64_RDP_EVENT_WORK) != 0u ||
      t64_machine_bus_read(machine, DP_STATUS, 4u, &value) != T64_STATUS_OK ||
      value != UINT32_C(0x080) || machine->rdp.dpc_start != 0u ||
      machine->rdp.dpc_end != 0u || machine->rdp.dpc_current != 0u) {
    fprintf(stderr, "setup: precondition failed for %s\n", profile_id);
    T64_CHECK(false);
    t64_machine_destroy(machine);
    return NULL;
  }
  return machine;
}

static bool at(t64_machine *machine, uint64_t tick) {
  return advance_to(machine, tick);
}

static bool write_ok(t64_machine *machine, uint32_t address, uint32_t value) {
  const t64_status status = t64_machine_bus_write(machine, address, 4u, value);

  T64_CHECK_INT(status, T64_STATUS_OK);
  if (status != T64_STATUS_OK) {
    fprintf(stderr, "tick %llu: write 0x%08x to 0x%08x returned %d (expected accepted)\n",
            (unsigned long long)machine->tick, (unsigned)value, (unsigned)address,
            (int)status);
  }
  return status == T64_STATUS_OK;
}

static uint32_t read_reg(t64_machine *machine, uint32_t address) {
  uint32_t value = UINT32_C(0xdeadbeef);

  T64_CHECK_INT(t64_machine_bus_read(machine, address, 4u, &value), T64_STATUS_OK);
  return value;
}

/* START, END, CURRENT and STATUS against the document; prints the observed value on a mismatch. */
static void check_regs(t64_machine *machine, const char *row, uint32_t start,
                       uint32_t end, uint32_t current, uint32_t status) {
  const uint32_t got[4] = {read_reg(machine, DP_START), read_reg(machine, DP_END),
                           read_reg(machine, DP_CURRENT), read_reg(machine, DP_STATUS)};
  const uint32_t want[4] = {start, end, current, status};
  static const char *const names[4] = {"START", "END", "CURRENT", "STATUS"};
  size_t i;

  for (i = 0u; i < 4u; i++) {
    T64_CHECK_INT(got[i], want[i]);
    if (got[i] != want[i]) {
      fprintf(stderr, "%s tick %llu: %s observed 0x%08x expected 0x%08x\n", row,
              (unsigned long long)machine->tick, names[i], (unsigned)got[i],
              (unsigned)want[i]);
    }
  }
}

static void check_current(t64_machine *machine, const char *row, uint32_t current) {
  const uint32_t got = read_reg(machine, DP_CURRENT);

  T64_CHECK_INT(got, current);
  if (got != current) {
    fprintf(stderr, "%s tick %llu: CURRENT observed 0x%08x expected 0x%08x\n", row,
            (unsigned long long)machine->tick, (unsigned)got, (unsigned)current);
  }
}

static void check_status(t64_machine *machine, const char *row, uint32_t status) {
  const uint32_t got = read_reg(machine, DP_STATUS);

  T64_CHECK_INT(got, status);
  if (got != status) {
    fprintf(stderr, "%s tick %llu: STATUS observed 0x%08x expected 0x%08x\n", row,
            (unsigned long long)machine->tick, (unsigned)got, (unsigned)status);
  }
}

static void check_mi_dp(t64_machine *machine, const char *row, bool set) {
  const uint32_t got = machine->mi_pending & MI_DP;

  T64_CHECK_INT(got, set ? MI_DP : 0u);
  if (got != (set ? MI_DP : 0u)) {
    fprintf(stderr, "%s tick %llu: MI DP pending observed 0x%02x\n", row,
            (unsigned long long)machine->tick, (unsigned)got);
  }
}

static void check_no_rdp_event(t64_machine *machine, const char *row) {
  const size_t count = count_events(machine, T64_RDP_DEVICE, T64_RDP_EVENT_WORK);

  T64_CHECK_INT(count, 0u);
  if (count != 0u) {
    fprintf(stderr, "%s tick %llu: %zu RDP events queued (expected none)\n", row,
            (unsigned long long)machine->tick, count);
  }
}

static void check_bytes(t64_machine *machine, const char *row, uint32_t address,
                        const uint8_t *want, size_t length) {
  const bool equal = memcmp(machine->ram + address, want, length) == 0;

  T64_CHECK(equal);
  if (!equal) {
    fprintf(stderr, "%s: bytes at 0x%08x differ from the document\n", row,
            (unsigned)address);
  }
}

static void check_counts(t64_machine *machine, const char *row, uint64_t commands,
                         uint64_t fills, uint64_t syncfulls) {
  T64_CHECK_INT(machine->rdp.command_count, commands);
  T64_CHECK_INT(machine->rdp.fill_count, fills);
  T64_CHECK_INT(machine->rdp.fullsync_count, syncfulls);
  if (machine->rdp.command_count != commands || machine->rdp.fill_count != fills ||
      machine->rdp.fullsync_count != syncfulls) {
    fprintf(stderr, "%s: counts observed %llu/%llu/%llu\n", row,
            (unsigned long long)machine->rdp.command_count,
            (unsigned long long)machine->rdp.fill_count,
            (unsigned long long)machine->rdp.fullsync_count);
  }
}

/* A refused write: the device refusal, no register change, no event, an unchanged digest (R8, R11). */
static void write_refused(t64_machine *machine, const char *row, uint32_t address,
                          uint32_t value) {
  uint8_t before[T64_DIGEST_SIZE];
  uint8_t after[T64_DIGEST_SIZE];
  const uint32_t start = read_reg(machine, DP_START);
  const uint32_t end = read_reg(machine, DP_END);
  const uint32_t current = read_reg(machine, DP_CURRENT);
  const uint32_t status_value = read_reg(machine, DP_STATUS);
  const size_t queued = machine->queue_count;
  t64_status status;

  if (!digest_of(machine, before)) return;
  status = t64_machine_bus_write(machine, address, 4u, value);
  T64_CHECK_INT(status, T64_STATUS_BUS_DEVICE_REFUSED);
  if (status != T64_STATUS_BUS_DEVICE_REFUSED) {
    fprintf(stderr, "%s tick %llu: write 0x%08x to 0x%08x returned %d (expected refused)\n",
            row, (unsigned long long)machine->tick, (unsigned)value, (unsigned)address,
            (int)status);
  }
  if (!digest_of(machine, after)) return;
  T64_CHECK(memcmp(before, after, sizeof before) == 0);
  T64_CHECK_INT(machine->queue_count, queued);
  check_regs(machine, row, start, end, current, status_value);
}

/* R1, R2, R3. */
static void case_latch_start(void) {
  t64_machine *machine = setup(FAMILY_ID);

  if (machine == NULL) return;
  /* R1 (cited (secondary)): START latches, CURRENT unchanged, nothing fetched. */
  if (write_ok(machine, DP_START, LIST_S)) {
    check_regs(machine, "R1", LIST_S, 0u, 0u, UINT32_C(0x480));
    check_no_rdp_event(machine, "R1");
  }
  if (at(machine, UINT64_C(1010))) {
    check_regs(machine, "R1", LIST_S, 0u, 0u, UINT32_C(0x480));
    check_counts(machine, "R1", 0u, 0u, 0u);
  }
  /* R2 (cited (secondary)): the second START wins. */
  if (write_ok(machine, DP_START, LIST_H)) {
    check_regs(machine, "R2", LIST_H, 0u, 0u, UINT32_C(0x480));
  }
  if (write_ok(machine, DP_START, LIST_S)) {
    check_regs(machine, "R2", LIST_S, 0u, 0u, UINT32_C(0x480));
  }
  /* R3 (cited (secondary)): END on an idle RDP starts the latched transfer. */
  if (write_ok(machine, DP_END, LIST_S_END)) {
    check_regs(machine, "R3", LIST_S, LIST_S_END, LIST_S, UINT32_C(0x1E8));
  }
  if (at(machine, UINT64_C(1011))) check_current(machine, "R3", UINT32_C(0x00100008));
  if (at(machine, UINT64_C(1013))) check_current(machine, "R3", UINT32_C(0x00100010));
  if (at(machine, UINT64_C(1015))) check_current(machine, "R3", UINT32_C(0x00100018));
  if (at(machine, UINT64_C(1017))) {
    check_regs(machine, "R3", LIST_S, LIST_S_END, LIST_S_END, UINT32_C(0x0E8));
  }
  if (at(machine, UINT64_C(1018))) {
    check_regs(machine, "R3", LIST_S, LIST_S_END, LIST_S_END, UINT32_C(0x0E0));
    check_counts(machine, "R3", 4u, 0u, 0u);
  }
  t64_machine_destroy(machine);
}

/* The H list ticks of R4 and R9 from 1008: fetch H0 1009, H1 1011, row 1 at 1013, H2 1014, SyncFull
 * effect 1015, completion 1016. */
static void finish_h_from_1008(t64_machine *machine, const char *row) {
  if (at(machine, UINT64_C(1008))) check_current(machine, row, LIST_H);
  if (at(machine, UINT64_C(1009))) check_current(machine, row, UINT32_C(0x00100108));
  if (at(machine, UINT64_C(1011))) check_current(machine, row, UINT32_C(0x00100110));
  if (at(machine, UINT64_C(1013))) {
    check_bytes(machine, row, IMAGE + UINT32_C(0x40), row_green, 8u);
  }
  if (at(machine, UINT64_C(1014))) check_current(machine, row, LIST_H_END);
  if (at(machine, UINT64_C(1015))) {
    check_status(machine, row, UINT32_C(0x0E8));
    check_mi_dp(machine, row, false);
  }
  if (at(machine, UINT64_C(1016))) {
    check_regs(machine, row, LIST_H, LIST_H_END, LIST_H_END, UINT32_C(0x080));
    check_mi_dp(machine, row, true);
    check_counts(machine, row, 7u, 1u, 1u);
    check_bytes(machine, row, IMAGE + UINT32_C(0x40), row_green, 8u);
    check_bytes(machine, row, IMAGE, row_zero, 8u);
    check_bytes(machine, row, IMAGE + UINT32_C(0x48), row_zero, 2u);
  }
}

/* R4, R4b, R9. */
static void case_start_while_busy(void) {
  t64_machine *machine = setup(FAMILY_ID);

  /* R4 (cited (secondary); the drain tick is software policy). */
  if (machine != NULL) {
    if (write_ok(machine, DP_START, LIST_S) && write_ok(machine, DP_END, LIST_S_END)) {
      check_regs(machine, "R4", LIST_S, LIST_S_END, LIST_S, UINT32_C(0x1E8));
    }
    if (at(machine, UINT64_C(1002)) && write_ok(machine, DP_START, LIST_H)) {
      check_regs(machine, "R4", LIST_H, LIST_S_END, UINT32_C(0x00100008), UINT32_C(0x5E8));
    }
    if (at(machine, UINT64_C(1004)) && write_ok(machine, DP_END, LIST_H_END)) {
      check_regs(machine, "R4", LIST_H, LIST_H_END, UINT32_C(0x00100010), UINT32_C(0x7E8));
    }
    if (at(machine, UINT64_C(1007))) {
      check_regs(machine, "R4", LIST_H, LIST_H_END, LIST_H, UINT32_C(0x1E8));
    }
    finish_h_from_1008(machine, "R4");
    t64_machine_destroy(machine);
  }

  /* R4b (cited (secondary)): START while running, END only after the drain. */
  machine = setup(FAMILY_ID);
  if (machine != NULL) {
    if (write_ok(machine, DP_START, LIST_S) && write_ok(machine, DP_END, LIST_S_END) &&
        at(machine, UINT64_C(1002)) && write_ok(machine, DP_START, LIST_H)) {
      check_regs(machine, "R4b", LIST_H, LIST_S_END, UINT32_C(0x00100008), UINT32_C(0x5E8));
    }
    if (at(machine, UINT64_C(1007))) {
      check_regs(machine, "R4b", LIST_H, LIST_S_END, LIST_S_END, UINT32_C(0x4E8));
    }
    if (at(machine, UINT64_C(1008))) {
      check_regs(machine, "R4b", LIST_H, LIST_S_END, LIST_S_END, UINT32_C(0x4E0));
    }
    if (at(machine, UINT64_C(1010))) {
      check_regs(machine, "R4b", LIST_H, LIST_S_END, LIST_S_END, UINT32_C(0x4E0));
      check_no_rdp_event(machine, "R4b");
      if (write_ok(machine, DP_END, LIST_H_END)) {
        check_regs(machine, "R4b", LIST_H, LIST_H_END, LIST_H, UINT32_C(0x1E8));
      }
    }
    if (at(machine, UINT64_C(1011))) check_current(machine, "R4b", UINT32_C(0x00100108));
    if (at(machine, UINT64_C(1013))) check_current(machine, "R4b", UINT32_C(0x00100110));
    if (at(machine, UINT64_C(1016))) check_current(machine, "R4b", LIST_H_END);
    if (at(machine, UINT64_C(1017))) {
      check_status(machine, "R4b", UINT32_C(0x0E8));
      check_mi_dp(machine, "R4b", false);
    }
    if (at(machine, UINT64_C(1018))) {
      check_regs(machine, "R4b", LIST_H, LIST_H_END, LIST_H_END, UINT32_C(0x080));
      check_mi_dp(machine, "R4b", true);
      check_bytes(machine, "R4b", IMAGE + UINT32_C(0x40), row_green, 8u);
    }
    t64_machine_destroy(machine);
  }

  /* R9 (software policy): START written on the tick of the drain, after the drain event. */
  machine = setup(FAMILY_ID);
  if (machine != NULL) {
    if (write_ok(machine, DP_START, LIST_S) && write_ok(machine, DP_END, LIST_S_END) &&
        at(machine, UINT64_C(1007))) {
      if (write_ok(machine, DP_START, LIST_H)) {
        check_regs(machine, "R9", LIST_H, LIST_S_END, LIST_S_END, UINT32_C(0x4E8));
      }
      if (write_ok(machine, DP_END, LIST_H_END)) {
        check_regs(machine, "R9", LIST_H, LIST_H_END, LIST_H, UINT32_C(0x1E8));
      }
    }
    finish_h_from_1008(machine, "R9");
    t64_machine_destroy(machine);
  }
}

/* S from a write at tick 1000 (R3 shifted by -10 ticks): drained at 1007, idle-open at 1008. */
static bool run_s_from_1000(t64_machine *machine, const char *row) {
  if (!write_ok(machine, DP_START, LIST_S) || !write_ok(machine, DP_END, LIST_S_END)) {
    return false;
  }
  check_regs(machine, row, LIST_S, LIST_S_END, LIST_S, UINT32_C(0x1E8));
  return at(machine, UINT64_C(1007));
}

/* R5 (cited (secondary)). */
static void case_incremental_end(void) {
  t64_machine *machine = setup(FAMILY_ID);

  if (machine == NULL) return;
  if (run_s_from_1000(machine, "R5") && at(machine, UINT64_C(1008))) {
    check_regs(machine, "R5", LIST_S, LIST_S_END, LIST_S_END, UINT32_C(0x0E0));
  }
  if (at(machine, UINT64_C(1010)) && write_ok(machine, DP_END, LIST_F_END)) {
    check_regs(machine, "R5", LIST_S, LIST_F_END, LIST_S_END, UINT32_C(0x1E8));
  }
  if (at(machine, UINT64_C(1011))) check_current(machine, "R5", UINT32_C(0x00100028));
  if (at(machine, UINT64_C(1013))) {
    check_bytes(machine, "R5", IMAGE, row_red, 8u);
  }
  if (at(machine, UINT64_C(1014))) check_current(machine, "R5", LIST_F_END);
  if (at(machine, UINT64_C(1015))) {
    check_status(machine, "R5", UINT32_C(0x0E8));
    check_mi_dp(machine, "R5", false);
  }
  if (at(machine, UINT64_C(1016))) {
    check_regs(machine, "R5", LIST_S, LIST_F_END, LIST_F_END, UINT32_C(0x080));
    check_mi_dp(machine, "R5", true);
    check_counts(machine, "R5", 6u, 1u, 1u);
    check_bytes(machine, "R5", IMAGE, row_red, 8u);
    check_bytes(machine, "R5", IMAGE + 8u, row_zero, 2u);
  }
  t64_machine_destroy(machine);
}

/* R6 (cited (secondary); the closed pipe of the zero-byte transfer is software policy). */
static void case_zero_length(void) {
  t64_machine *machine = setup(FAMILY_ID);

  if (machine == NULL) return;
  if (write_ok(machine, DP_START, LIST_S) && write_ok(machine, DP_END, LIST_S)) {
    check_regs(machine, "R6", LIST_S, LIST_S, LIST_S, UINT32_C(0x080));
    check_no_rdp_event(machine, "R6");
  }
  if (at(machine, UINT64_C(1002)) && write_ok(machine, DP_END, LIST_S_END)) {
    check_regs(machine, "R6", LIST_S, LIST_S_END, LIST_S, UINT32_C(0x1E8));
  }
  if (at(machine, UINT64_C(1009))) check_current(machine, "R6", LIST_S_END);
  if (at(machine, UINT64_C(1010))) {
    check_regs(machine, "R6", LIST_S, LIST_S_END, LIST_S_END, UINT32_C(0x0E0));
  }
  if (at(machine, UINT64_C(1012))) (void)write_ok(machine, DP_END, LIST_F_END);
  if (at(machine, UINT64_C(1018))) {
    check_regs(machine, "R6", LIST_S, LIST_F_END, LIST_F_END, UINT32_C(0x080));
    check_mi_dp(machine, "R6", true);
    check_bytes(machine, "R6", IMAGE, row_red, 8u);
  }
  t64_machine_destroy(machine);
}

/* R7 (software policy, unqualified against hardware). The first DPC assertion is the drain status. */
static void case_busy_until_syncfull(void) {
  t64_machine *machine = setup(FAMILY_ID);

  if (machine == NULL) return;
  if (write_ok(machine, DP_START, LIST_S) && write_ok(machine, DP_END, LIST_S_END) &&
      at(machine, UINT64_C(1008))) {
    check_status(machine, "R7", UINT32_C(0x0E0));
  }
  if (at(machine, UINT64_C(1050))) {
    check_status(machine, "R7", UINT32_C(0x0E0));
    check_no_rdp_event(machine, "R7");
    check_mi_dp(machine, "R7", false);
    (void)write_ok(machine, DP_END, LIST_F_END);
  }
  if (at(machine, UINT64_C(1055))) {
    check_status(machine, "R7", UINT32_C(0x0E8));
    check_mi_dp(machine, "R7", false);
  }
  if (at(machine, UINT64_C(1056))) {
    check_status(machine, "R7", UINT32_C(0x080));
    check_mi_dp(machine, "R7", true);
  }
  t64_machine_destroy(machine);
}

/* R8: steps a to j of the document. */
static void case_refused_writes(void) {
  t64_machine *machine = setup(FAMILY_ID);

  if (machine == NULL) return;
  write_refused(machine, "R8a", DP_END, UINT32_C(0x00100000));
  write_refused(machine, "R8b", DP_START, UINT32_C(0x00100004));
  write_refused(machine, "R8c", DP_START, UINT32_C(0x00400000));
  check_regs(machine, "R8a-c", 0u, 0u, 0u, UINT32_C(0x080));
  if (write_ok(machine, DP_START, LIST_S)) {
    check_regs(machine, "R8d", LIST_S, 0u, 0u, UINT32_C(0x480));
  }
  write_refused(machine, "R8e", DP_END, UINT32_C(0x000FFFF8));
  write_refused(machine, "R8f", DP_END, UINT32_C(0x0010001C));
  write_refused(machine, "R8g", DP_END, UINT32_C(0x00400008));
  check_regs(machine, "R8e-g", LIST_S, 0u, 0u, UINT32_C(0x480));
  check_no_rdp_event(machine, "R8e-g");
  if (write_ok(machine, DP_END, LIST_S_END) && at(machine, UINT64_C(1008))) {
    check_regs(machine, "R8h", LIST_S, LIST_S_END, LIST_S_END, UINT32_C(0x0E0));
    write_refused(machine, "R8i", DP_END, UINT32_C(0x00100018));
    write_refused(machine, "R8j", DP_CLOCK, 0u);
    check_regs(machine, "R8i-j", LIST_S, LIST_S_END, LIST_S_END, UINT32_C(0x0E0));
  }
  t64_machine_destroy(machine);
}

/* R11 on one earlier id (existing transport behaviour, Phase 4). */
static void legacy_unchanged_on(const char *profile_id) {
  t64_machine *machine = setup(profile_id);

  if (machine == NULL) return;
  if (write_ok(machine, DP_START, LIST_S)) {
    T64_CHECK_INT(read_reg(machine, DP_CURRENT), LIST_S);
  }
  (void)write_ok(machine, DP_END, LIST_S_END);
  if (at(machine, UINT64_C(1002))) {
    write_refused(machine, "R11 START while busy", DP_START, LIST_H);
    T64_CHECK_INT(read_reg(machine, DP_START), LIST_S);
  }
  if (at(machine, UINT64_C(1008))) {
    check_status(machine, "R11", UINT32_C(0x080));
    T64_CHECK_INT(read_reg(machine, DP_CURRENT), LIST_S_END);
    write_refused(machine, "R11 END after drain", DP_END, LIST_F_END);
  }
  t64_machine_destroy(machine);
}

static void case_legacy_unchanged(void) {
  legacy_unchanged_on(LEGACY_SI_V2_ID);
  legacy_unchanged_on(LEGACY_AI_V1_ID);
}

static const struct {
  const char *name;
  void (*run)(void);
} cases[] = {
    {"latch-start", case_latch_start},
    {"start-while-busy", case_start_while_busy},
    {"incremental-end", case_incremental_end},
    {"zero-length", case_zero_length},
    {"busy-until-syncfull", case_busy_until_syncfull},
    {"refused-writes", case_refused_writes},
    {"legacy-unchanged", case_legacy_unchanged},
};

int main(int argc, char **argv) {
  size_t i;

  if (argc == 2 && strcmp(argv[1], "--list-cases") == 0) {
    for (i = 0u; i < sizeof cases / sizeof cases[0]; i++) puts(cases[i].name);
    return 0;
  }
  if (argc != 3 || strcmp(argv[1], "--case") != 0) {
    fputs("usage: test_dpc_family --list-cases | --case NAME\n", stderr);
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
