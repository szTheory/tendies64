/*
 * Edge-only triangle span rule on the v1.3 family (Phase 15, fix plan 15-13, VID-10).
 *
 * Every packet word, setup word and pixel row is copied from docs/spec/rdp-family-triangle-cases.md, which was
 * committed (and its commit recorded in docs/evidence/phase13-bases.txt) before this file existed. The packet
 * and its label are named in a comment at each table. No pixel row is recorded emulator output; packet O is the
 * input word set the overlay emitted in the plan 15-09 run, used as an input only.
 *
 * Cases (registered as unit.core.rdp-family.<case>):
 *   triangle-edges     packets R, O and X on si-v3-s32k (family rule)
 *   triangle-lft-left  packet M on si-v3-s32k (family rule, lft = 1)
 *   triangle-legacy    packets R, X and M on si-v2-s32k and rdp-triangle-v3 (earlier-id regression pin)
 *
 * usage: test_rdp_family_triangle --list-cases | --case NAME
 */
#include "state_import_helpers.h"

#define FAMILY_ID "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k"
#define LEGACY_SI_V2_ID "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k"
#define LEGACY_V3_ID "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-triangle-v3"

#define DP_START UINT32_C(0x04100000)
#define DP_END UINT32_C(0x04100004)

#define LIST UINT32_C(0x00100000)
#define IMAGE UINT32_C(0x00200000)
#define SIDE 16u
#define CLEARED UINT16_C(0x0001)
#define WRITTEN UINT16_C(0x07C1)

/* Common setup words (section "Common setup"). */
#define W_IMAGE UINT64_C(0x3F10000F00200000)   /* SetColorImage RGBA16 width 16 at 0x00200000 */
#define W_SCISSOR UINT64_C(0x2D00000000040040) /* SetScissor 16 by 16 */
#define W_MODES UINT64_C(0x2F0000F000000000)   /* SetOtherModes one cycle, dither selects 3 */
#define W_COMBINE UINT64_C(0x3CFFFFFFFFFDF6FB) /* SetCombine primitive colour (not on rdp-triangle-v3) */
#define W_PRIM UINT64_C(0x3A00000000FF00FF)    /* SetPrimColor 0x00FF00FF */
#define W_SYNC UINT64_C(0x2900000000000000)    /* SyncFull */

/* Packets (section "Packets"). */
static const uint64_t packet_r[4] = { /* R: the R-7 model packet (derived) */
    UINT64_C(0x0800002000100000), UINT64_C(0x0000000000020000),
    UINT64_C(0x0008000000000000), UINT64_C(0x00080000FFFE0000)};
static const uint64_t packet_o[4] = { /* O: the 15-09 overlay packet (input only) */
    UINT64_C(0x0800002000100000), UINT64_C(0x0000000000020006),
    UINT64_C(0x0008000000000000), UINT64_C(0x00080000FFFDFFF9)};
static const uint64_t packet_x[4] = { /* X: the XM origin packet (authored field packet) */
    UINT64_C(0x0800002000100000), UINT64_C(0x0000000000020000),
    UINT64_C(0x0008000000000000), UINT64_C(0x00060000FFFE8000)};
static const uint64_t packet_m[4] = { /* M: the mirrored packet, lft = 1 (derived) */
    UINT64_C(0x0880002000100000), UINT64_C(0x00080000FFFE0000),
    UINT64_C(0x0000000000000000), UINT64_C(0x0000000000020000)};

/* Written X per row: first and last, or NONE. Rows 8 to 15 are empty in every case. */
typedef struct {
  int first;
  int last;
} span;
#define NONE {1, 0}

/* triangle-edges, packet R and O (hand-derived, family rule): 40 pixels. */
static const span rows_family_r[8] = {{6, 7}, {4, 7}, {2, 7}, {0, 7}, {0, 7}, {2, 7}, {4, 7}, {6, 7}};
/* triangle-edges, packet X (hand-derived, family rule): 44 pixels. */
static const span rows_family_x[8] = {{4, 7}, {3, 7}, {1, 7}, {0, 7}, {0, 7}, {2, 7}, {4, 7}, {6, 7}};
/* triangle-lft-left, packet M (hand-derived, family rule): 40 pixels. */
static const span rows_family_m[8] = {{0, 1}, {0, 3}, {0, 5}, {0, 7}, {0, 7}, {0, 5}, {0, 3}, {0, 1}};
/* triangle-legacy, packet R: earlier-id regression pin, derived by hand from the existing rule, not a
 * correctness claim (20 pixels). */
static const span rows_legacy_r[8] = {NONE, NONE, NONE, NONE, {8, 9}, {8, 11}, {8, 13}, {8, 15}};
/* triangle-legacy, packet X: earlier-id regression pin, derived by hand from the existing rule, not a
 * correctness claim (12 pixels). */
static const span rows_legacy_x[8] = {NONE, NONE, NONE, NONE, NONE, {8, 9}, {8, 11}, {8, 13}};
/* triangle-legacy, packet M: earlier-id regression pin, derived by hand from the existing rule, not a
 * correctness claim (no pixel). */
static const span rows_legacy_m[8] = {NONE, NONE, NONE, NONE, NONE, NONE, NONE, NONE};

static void put_word(t64_machine *machine, uint32_t address, uint64_t word) {
  uint32_t i;

  for (i = 0u; i < 8u; i++) {
    machine->ram[address + i] = (uint8_t)(word >> (56u - 8u * i));
  }
}

static uint16_t pixel_at(const t64_machine *machine, uint32_t x, uint32_t y) {
  const uint32_t address = IMAGE + 2u * (y * SIDE + x);

  return (uint16_t)((machine->ram[address] << 8) | machine->ram[address + 1u]);
}

/* Runs the common setup with one packet on one id and compares all 256 pixels with the row table. */
static void run_packet(const char *name, const char *profile_id, const uint64_t *packet, const span *rows) {
  uint64_t list[10];
  size_t count = 0u;
  size_t i;
  uint32_t x;
  uint32_t y;
  uint32_t list_end;
  bool reported = false;
  unsigned differ = 0u;
  t64_machine *machine = create_admitted(profile_id);

  if (machine == NULL) {
    fprintf(stderr, "%s on %s: create failed\n", name, profile_id);
    T64_CHECK(false);
    return;
  }
  list[count++] = W_IMAGE;
  list[count++] = W_SCISSOR;
  list[count++] = W_MODES;
  if (strcmp(profile_id, LEGACY_V3_ID) != 0) list[count++] = W_COMBINE;
  list[count++] = W_PRIM;
  for (i = 0u; i < 4u; i++) list[count++] = packet[i];
  list[count++] = W_SYNC;
  list_end = LIST + (uint32_t)(8u * count);

  machine->ram[UINT32_C(0x1000)] = 0x08u;
  machine->ram[UINT32_C(0x1001)] = 0x00u;
  machine->ram[UINT32_C(0x1002)] = 0x04u;
  machine->ram[UINT32_C(0x1003)] = 0x00u;
  (void)memset(machine->ram + UINT32_C(0x1004), 0, 4u);
  machine->cpu.pc = UINT32_C(0x80001000);
  machine->cpu.pc_full = t64_cpu_canonical_address(machine->cpu.pc);
  for (i = 0u; i < count; i++) put_word(machine, LIST + (uint32_t)(8u * i), list[i]);
  for (i = 0u; i < SIDE * SIDE; i++) {
    machine->ram[IMAGE + 2u * i] = (uint8_t)(CLEARED >> 8);
    machine->ram[IMAGE + 2u * i + 1u] = (uint8_t)CLEARED;
  }
  if (!advance_to(machine, UINT64_C(1000)) || machine->rdp.dpc_end != 0u ||
      machine->rdp.refusal_reason != T64_RDP_REFUSAL_NONE) {
    fprintf(stderr, "%s on %s: setup precondition failed\n", name, profile_id);
    T64_CHECK(false);
    t64_machine_destroy(machine);
    return;
  }
  T64_CHECK_INT(t64_machine_bus_write(machine, DP_START, 4u, LIST), T64_STATUS_OK);
  T64_CHECK_INT(t64_machine_bus_write(machine, DP_END, 4u, list_end), T64_STATUS_OK);
  T64_CHECK(advance_to(machine, UINT64_C(1400)));
  T64_CHECK_INT(machine->rdp.refusal_reason, T64_RDP_REFUSAL_NONE);
  T64_CHECK_INT(machine->rdp.fullsync_count, 1u);
  T64_CHECK_INT(machine->rdp.triangle_count, 1u);
  T64_CHECK_INT(machine->rdp.dpc_current, list_end);
  if (machine->rdp.refusal_reason != T64_RDP_REFUSAL_NONE || machine->rdp.fullsync_count != 1u ||
      machine->rdp.dpc_current != list_end) {
    fprintf(stderr, "%s on %s: refusal %u, SyncFull count %llu, CURRENT 0x%08x (want 0, 1, 0x%08x)\n", name,
            profile_id, (unsigned)machine->rdp.refusal_reason,
            (unsigned long long)machine->rdp.fullsync_count, (unsigned)machine->rdp.dpc_current,
            (unsigned)list_end);
  }

  for (y = 0u; y < SIDE; y++) {
    const span want_row = y < 8u ? rows[y] : (span)NONE;
    int got_first = -1;
    int got_last = -1;
    bool row_ok = true;

    for (x = 0u; x < SIDE; x++) {
      const bool inside = (int)x >= want_row.first && (int)x <= want_row.last;
      const uint16_t want = inside ? WRITTEN : CLEARED;
      const uint16_t got = pixel_at(machine, x, y);

      if (got != want) {
        row_ok = false;
        differ++;
      }
      if (got == WRITTEN) {
        if (got_first < 0) got_first = (int)x;
        got_last = (int)x;
      }
    }
    if (!row_ok && !reported) {
      const span want = want_row;
      char got_text[32];
      char want_text[32];

      if (got_first < 0) {
        (void)snprintf(got_text, sizeof got_text, "none");
      } else {
        (void)snprintf(got_text, sizeof got_text, "%d..%d", got_first, got_last);
      }
      if (want.first > want.last) {
        (void)snprintf(want_text, sizeof want_text, "none");
      } else {
        (void)snprintf(want_text, sizeof want_text, "%d..%d", want.first, want.last);
      }
      fprintf(stderr, "%s on %s: first failing row %u: written X %s, want %s\n", name, profile_id,
              (unsigned)y, got_text, want_text);
      reported = true;
    }
  }
  T64_CHECK_INT(differ, 0u);
  t64_machine_destroy(machine);
}

static void case_triangle_edges(void) {
  run_packet("packet R", FAMILY_ID, packet_r, rows_family_r);
  run_packet("packet O", FAMILY_ID, packet_o, rows_family_r);
  run_packet("packet X", FAMILY_ID, packet_x, rows_family_x);
}

static void case_triangle_lft_left(void) {
  run_packet("packet M", FAMILY_ID, packet_m, rows_family_m);
}

static void case_triangle_legacy(void) {
  static const char *const ids[] = {LEGACY_SI_V2_ID, LEGACY_V3_ID};
  size_t i;

  for (i = 0u; i < sizeof ids / sizeof ids[0]; i++) {
    run_packet("packet R", ids[i], packet_r, rows_legacy_r);
    run_packet("packet X", ids[i], packet_x, rows_legacy_x);
    run_packet("packet M", ids[i], packet_m, rows_legacy_m);
  }
}

static const struct {
  const char *name;
  const char *test_name;
  void (*run)(void);
} cases[] = {
    {"triangle-edges", "unit.core.rdp-family.triangle-edges", case_triangle_edges},
    {"triangle-lft-left", "unit.core.rdp-family.triangle-lft-left", case_triangle_lft_left},
    {"triangle-legacy", "unit.core.rdp-family.triangle-legacy", case_triangle_legacy},
};

int main(int argc, char **argv) {
  size_t i;

  if (argc == 2 && strcmp(argv[1], "--list-cases") == 0) {
    for (i = 0u; i < sizeof cases / sizeof cases[0]; i++) puts(cases[i].name);
    return 0;
  }
  if (argc != 3 || strcmp(argv[1], "--case") != 0) {
    fputs("usage: test_rdp_family_triangle --list-cases | --case NAME\n", stderr);
    return 2;
  }
  for (i = 0u; i < sizeof cases / sizeof cases[0]; i++) {
    if (strcmp(argv[2], cases[i].name) == 0) {
      cases[i].run();
      return T64_TEST_FINISH(cases[i].test_name);
    }
  }
  fprintf(stderr, "unknown case %s\n", argv[2]);
  return 2;
}
