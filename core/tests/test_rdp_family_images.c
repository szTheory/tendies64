/*
 * Detached colour image, RDP NoOp and one DP interrupt per SyncFull on the v1.3 family (Phase 15, plan 15-02,
 * VID-09).
 *
 * Every command word, expected value and tick is copied from docs/spec/rdp-family-image-cases.md, which was
 * committed (and its commit recorded in docs/evidence/phase13-bases.txt) before this file existed. The row and
 * its label are named in a comment at each check. None of the numbers is recorded emulator output.
 *
 * Cases (registered as unit.core.rdp-family.<case>, the last as unit.core.state.v27-detached-colour):
 *   detached-colour-image   D1, D1e, D1a-d, D2 (fill and triangle), D3, D4
 *   noop                    N1
 *   syncfull-interrupt-once I1
 *   legacy-refusals         L1 on si-v2-s32k and rdp-vi-filter-v9-ai-v1
 *   state-detached-colour   S1, S2, S3
 *
 * usage: test_rdp_family_images --list-cases | --case NAME
 */
#include "state_import_helpers.h"

#define FAMILY_ID "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k"
#define LEGACY_SI_V2_ID "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k"
#define LEGACY_AI_V1_ID \
  "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-filter-v9-ai-v1"

#define DP_START UINT32_C(0x04100000)
#define DP_END UINT32_C(0x04100004)
#define DP_CURRENT UINT32_C(0x04100008)
#define MI_MODE UINT32_C(0x04300000)
#define MI_CLEAR_DP UINT32_C(0x00000800)
#define MI_DP UINT32_C(0x20)

#define LIST UINT32_C(0x00100000)
#define IMAGE UINT32_C(0x00200000)
#define IMAGE_BYTES 512u
#define DETACHED UINT32_C(0x00800000)

/* Command words of the document (section "Command words"). */
#define W_D1 UINT64_C(0x3F88000700800000)  /* SetColorImage I 8-bit width 8 at 0x00800000 */
#define W_D1E UINT64_C(0x3F88013F00800000) /* the same with width 320 */
#define W_D1A UINT64_C(0x3F88000700800008) /* I 8-bit at 0x00800008 */
#define W_D1B UINT64_C(0x3F08000700800000) /* RGBA 8-bit at 0x00800000 */
#define W_D1C UINT64_C(0x3F90000700800000) /* I 16-bit at 0x00800000 */
#define W_D1D UINT64_C(0x3F88000700200000) /* I 8-bit at 0x00200000 */
#define W_D3 UINT64_C(0x3E00000000800000)  /* SetZImage 0x00800000 */
#define W_S0 UINT64_C(0x3F10001F00200000)  /* SetColorImage RGBA16 width 32 at 0x00200000 */
#define W_S1 UINT64_C(0x2D00000000080020)  /* SetScissor 32 x 8 */
#define W_S2 UINT64_C(0x2F30000000000000)  /* SetOtherModes fill */
#define W_M1 UINT64_C(0x2F00000000000000)  /* SetOtherModes one cycle */
#define W_C1 UINT64_C(0x3C00000000000000)  /* SetCombine, selectors 0 */
#define W_S3 UINT64_C(0x37000000F801F801)  /* SetFillColor red */
#define W_F0 UINT64_C(0x3600C00000000000)  /* FillRectangle row 0, x 0..3 */
#define W_T0 UINT64_C(0x0800000000000000)  /* edge triangle word 0 */
#define W_N1A UINT64_C(0x0000000000000000) /* NoOp */
#define W_N1B UINT64_C(0xC000000000000000) /* NoOp, overlay passthrough byte 0xC0 */
#define W_N1C UINT64_C(0x0000000012345678) /* NoOp with operand bits */
#define W_Y UINT64_C(0x2900000000000000)   /* SyncFull */

static const uint8_t row_red[8] = {0xF8, 0x01, 0xF8, 0x01, 0xF8, 0x01, 0xF8, 0x01};

typedef struct {
  t64_machine *machine;
  uint8_t *ram_at_1000;
} run;

static void put_word(t64_machine *machine, uint32_t address, uint64_t word) {
  uint32_t i;

  for (i = 0u; i < 8u; i++) {
    machine->ram[address + i] = (uint8_t)(word >> (56u - 8u * i));
  }
}

static bool write_ok(t64_machine *machine, uint32_t address, uint32_t value) {
  const t64_status status = t64_machine_bus_write(machine, address, 4u, value);

  T64_CHECK_INT(status, T64_STATUS_OK);
  if (status != T64_STATUS_OK) {
    fprintf(stderr, "tick %llu: write 0x%08x to 0x%08x returned %d (expected accepted)\n",
            (unsigned long long)machine->tick, (unsigned)value, (unsigned)address, (int)status);
  }
  return status == T64_STATUS_OK;
}

/* Common setup of the document: admitted machine, spin loop at RAM 0x1000, the list at 0x00100000, the image
 * zeroed, advanced to tick 1000 with the DPC idle; the RDRAM copied at 1000; then START and END written. */
static bool start_run(run *r, const char *profile_id, const uint64_t *words, size_t count) {
  t64_machine *machine = create_admitted(profile_id);
  uint32_t current = UINT32_C(0xdeadbeef);
  size_t i;

  r->machine = NULL;
  r->ram_at_1000 = NULL;
  if (machine == NULL) {
    fprintf(stderr, "setup: create failed for %s\n", profile_id);
    T64_CHECK(false);
    return false;
  }
  machine->ram[UINT32_C(0x1000)] = 0x08u;
  machine->ram[UINT32_C(0x1001)] = 0x00u;
  machine->ram[UINT32_C(0x1002)] = 0x04u;
  machine->ram[UINT32_C(0x1003)] = 0x00u;
  (void)memset(machine->ram + UINT32_C(0x1004), 0, 4u);
  machine->cpu.pc = UINT32_C(0x80001000);
  machine->cpu.pc_full = t64_cpu_canonical_address(machine->cpu.pc);
  for (i = 0u; i < count; i++) put_word(machine, LIST + (uint32_t)(8u * i), words[i]);
  (void)memset(machine->ram + IMAGE, 0, IMAGE_BYTES);
  if (!advance_to(machine, UINT64_C(1000)) ||
      machine->profile.rdram_bytes != UINT32_C(0x400000) ||
      !t64_has_rdp_vi_profile(machine) || (machine->mi_pending & MI_DP) != 0u ||
      count_events(machine, T64_RDP_DEVICE, T64_RDP_EVENT_WORK) != 0u ||
      t64_machine_bus_read(machine, DP_CURRENT, 4u, &current) != T64_STATUS_OK ||
      current != 0u || machine->rdp.dpc_start != 0u || machine->rdp.dpc_end != 0u ||
      machine->rdp.refusal_reason != T64_RDP_REFUSAL_NONE) {
    fprintf(stderr, "setup: precondition failed for %s\n", profile_id);
    T64_CHECK(false);
    t64_machine_destroy(machine);
    return false;
  }
  r->ram_at_1000 = (uint8_t *)malloc(machine->profile.rdram_bytes);
  if (r->ram_at_1000 == NULL) {
    T64_CHECK(false);
    t64_machine_destroy(machine);
    return false;
  }
  (void)memcpy(r->ram_at_1000, machine->ram, machine->profile.rdram_bytes);
  r->machine = machine;
  if (!write_ok(machine, DP_START, LIST) ||
      !write_ok(machine, DP_END, LIST + (uint32_t)(8u * count))) {
    return false;
  }
  return true;
}

static void end_run(run *r) {
  if (r->machine != NULL) t64_machine_destroy(r->machine);
  free(r->ram_at_1000);
  r->machine = NULL;
  r->ram_at_1000 = NULL;
}

static bool at(run *r, uint64_t tick) {
  return r->machine != NULL && advance_to(r->machine, tick);
}

static void check_u(const char *row, const t64_machine *machine, const char *what, uint64_t got,
                    uint64_t want) {
  T64_CHECK_INT(got, want);
  if (got != want) {
    fprintf(stderr, "%s tick %llu: %s observed 0x%llx expected 0x%llx\n", row,
            (unsigned long long)machine->tick, what, (unsigned long long)got,
            (unsigned long long)want);
  }
}

static void check_refusal(const char *row, const t64_machine *machine, uint32_t reason) {
  check_u(row, machine, "refusal", machine->rdp.refusal_reason, reason);
}

static void check_current(const char *row, const t64_machine *machine, uint32_t current) {
  check_u(row, machine, "CURRENT", machine->rdp.dpc_current, current);
}

static void check_commands(const char *row, const t64_machine *machine, uint64_t commands) {
  check_u(row, machine, "command count", machine->rdp.command_count, commands);
}

static void check_colour(const char *row, const t64_machine *machine, uint32_t format, uint32_t size,
                         uint32_t width, uint32_t address) {
  check_u(row, machine, "colour image valid", machine->rdp.color_image_valid ? 1u : 0u, 1u);
  check_u(row, machine, "colour format", machine->rdp.color_image_format, format);
  check_u(row, machine, "colour size", machine->rdp.color_image_size, size);
  check_u(row, machine, "colour width", machine->rdp.color_image_width, width);
  check_u(row, machine, "colour address", machine->rdp.color_image_address, address);
}

/* The RDRAM equals the RDRAM at 1000, except `skip` bytes at `skip_address` (which must equal `want`). */
static void check_ram(const char *row, const run *r, uint32_t skip_address, const uint8_t *want,
                      size_t skip) {
  const t64_machine *machine = r->machine;
  const size_t bytes = machine->profile.rdram_bytes;
  size_t i;
  size_t differ = 0u;
  size_t first = 0u;

  for (i = 0u; i < bytes; i++) {
    const bool skipped = skip != 0u && i >= skip_address && i < skip_address + skip;
    const uint8_t expected = skipped ? want[i - skip_address] : r->ram_at_1000[i];

    if (machine->ram[i] != expected) {
      if (differ == 0u) first = i;
      differ++;
    }
  }
  T64_CHECK_INT(differ, 0u);
  if (differ != 0u) {
    fprintf(stderr, "%s tick %llu: %zu RDRAM bytes differ from the document, first at 0x%08zx\n", row,
            (unsigned long long)machine->tick, differ, first);
  }
}

/* N1: the colour, Z, scissor, mode, colour-register, render and fence state unset, as at 1000. */
static void check_unset(const char *row, const t64_machine *machine) {
  const t64_rdp_state *rdp = &machine->rdp;

  check_u(row, machine, "colour image valid", rdp->color_image_valid ? 1u : 0u, 0u);
  check_u(row, machine, "depth image valid", rdp->depth_image_valid ? 1u : 0u, 0u);
  check_u(row, machine, "scissor valid", rdp->scissor_valid ? 1u : 0u, 0u);
  check_u(row, machine, "other modes valid", rdp->other_modes_valid ? 1u : 0u, 0u);
  check_u(row, machine, "fill colour valid", rdp->fill_color_valid ? 1u : 0u, 0u);
  check_u(row, machine, "render active", rdp->render_active ? 1u : 0u, 0u);
  check_u(row, machine, "fence pending", rdp->fence_pending ? 1u : 0u, 0u);
  check_u(row, machine, "fill count", rdp->fill_count, 0u);
  check_u(row, machine, "SyncFull count", rdp->fullsync_count, 0u);
  check_u(row, machine, "triangle count", rdp->triangle_count, 0u);
}

/* ---- D1, D1e, D1a-d, D2, D3, D4 -------------------------------------------------------------------- */

/* D1a-d (software policy, exactness): one word, refused at its effect 1002 with the invalid-image refusal. */
static void detached_refused(const char *row, uint64_t word) {
  run r;

  if (start_run(&r, FAMILY_ID, &word, 1u) && at(&r, UINT64_C(1002))) {
    check_refusal(row, r.machine, T64_RDP_REFUSAL_INVALID_IMAGE);
    check_current(row, r.machine, LIST);
    check_u(row, r.machine, "colour image valid", r.machine->rdp.color_image_valid ? 1u : 0u, 0u);
    check_commands(row, r.machine, 0u);
  }
  end_run(&r);
}

static void case_detached_colour_image(void) {
  run r;

  /* D1 and D3 (software policy, unqualified against hardware; D3 existing behaviour, plan 13-10). */
  {
    const uint64_t list[] = {W_D1, W_D3};

    if (start_run(&r, FAMILY_ID, list, 2u)) {
      if (at(&r, UINT64_C(1002))) {
        check_refusal("D1", r.machine, T64_RDP_REFUSAL_NONE);
        check_colour("D1", r.machine, 4u, 1u, 8u, DETACHED);
        check_commands("D1", r.machine, 1u);
      }
      if (at(&r, UINT64_C(1004))) {
        check_refusal("D3", r.machine, T64_RDP_REFUSAL_NONE);
        check_u("D3", r.machine, "depth image valid", r.machine->rdp.depth_image_valid ? 1u : 0u, 1u);
        check_u("D3", r.machine, "depth address", r.machine->rdp.depth_image_address, DETACHED);
        check_current("D3", r.machine, LIST + 16u);
        check_commands("D3", r.machine, 2u);
      }
      if (at(&r, UINT64_C(1010))) check_ram("D1", &r, 0u, NULL, 0u);
    }
    end_run(&r);
  }
  /* D1e (software policy): the width field is not part of the rule. */
  {
    const uint64_t list[] = {W_D1E};

    if (start_run(&r, FAMILY_ID, list, 1u) && at(&r, UINT64_C(1002))) {
      check_refusal("D1e", r.machine, T64_RDP_REFUSAL_NONE);
      check_colour("D1e", r.machine, 4u, 1u, 320u, DETACHED);
    }
    end_run(&r);
  }
  /* D1a-d (software policy, exactness of the widening). */
  detached_refused("D1a", W_D1A);
  detached_refused("D1b", W_D1B);
  detached_refused("D1c", W_D1C);
  detached_refused("D1d", W_D1D);
  /* D2 fill (existing behaviour kept): refused at the F0 effect 1010, CURRENT back at F0. */
  {
    const uint64_t list[] = {W_D1, W_S1, W_S2, W_S3, W_F0};

    if (start_run(&r, FAMILY_ID, list, 5u)) {
      if (at(&r, UINT64_C(1010))) {
        check_refusal("D2 fill", r.machine, T64_RDP_REFUSAL_RENDER_RANGE);
        check_current("D2 fill", r.machine, LIST + 0x20u);
        check_commands("D2 fill", r.machine, 4u);
        check_u("D2 fill", r.machine, "fill count", r.machine->rdp.fill_count, 0u);
      }
      if (at(&r, UINT64_C(1020))) {
        check_refusal("D2 fill", r.machine, T64_RDP_REFUSAL_RENDER_RANGE);
        check_current("D2 fill", r.machine, LIST + 0x20u);
        check_ram("D2 fill", &r, 0u, NULL, 0u);
      }
    }
    end_run(&r);
  }
  /* D2 triangle (existing behaviour kept): refused at its effect 1010, CURRENT back at the triangle. */
  {
    const uint64_t list[] = {W_D1, W_S1, W_M1, W_C1, W_T0, 0u, 0u, 0u};

    if (start_run(&r, FAMILY_ID, list, 8u)) {
      if (at(&r, UINT64_C(1010))) {
        check_refusal("D2 triangle", r.machine, T64_RDP_REFUSAL_RENDER_RANGE);
        check_current("D2 triangle", r.machine, LIST + 0x20u);
        check_commands("D2 triangle", r.machine, 4u);
        check_u("D2 triangle", r.machine, "triangle count", r.machine->rdp.triangle_count, 0u);
      }
      if (at(&r, UINT64_C(1020))) check_ram("D2 triangle", &r, 0u, NULL, 0u);
    }
    end_run(&r);
  }
  /* D4 (derived): an RGBA16 image replaces the detached descriptor and a fill draws again. */
  {
    const uint64_t list[] = {W_D1, W_D3, W_S0, W_S1, W_S2, W_S3, W_F0};

    if (start_run(&r, FAMILY_ID, list, 7u)) {
      if (at(&r, UINT64_C(1002))) check_colour("D4", r.machine, 4u, 1u, 8u, DETACHED);
      if (at(&r, UINT64_C(1006))) check_colour("D4", r.machine, 0u, 2u, 32u, IMAGE);
      if (at(&r, UINT64_C(1015))) {
        const bool equal = memcmp(r.machine->ram + IMAGE, row_red, sizeof row_red) == 0;

        T64_CHECK(equal);
        if (!equal) fprintf(stderr, "D4 tick 1015: row 0 bytes differ from the document\n");
      }
      if (at(&r, UINT64_C(1020))) {
        check_commands("D4", r.machine, 7u);
        check_u("D4", r.machine, "fill count", r.machine->rdp.fill_count, 1u);
        check_refusal("D4", r.machine, T64_RDP_REFUSAL_NONE);
        check_current("D4", r.machine, LIST + 0x38u);
        check_u("D4", r.machine, "depth address", r.machine->rdp.depth_image_address, DETACHED);
        check_ram("D4", &r, IMAGE, row_red, sizeof row_red);
      }
    }
    end_run(&r);
  }
}

/* ---- N1 -------------------------------------------------------------------------------------------- */

/* N1 (software policy, unqualified against hardware). */
static void case_noop(void) {
  const uint64_t list[] = {W_N1A, W_N1B, W_N1C, W_S0, W_S1, W_S2, W_S3, W_F0};
  run r;

  if (start_run(&r, FAMILY_ID, list, 8u)) {
    if (at(&r, UINT64_C(1002))) {
      check_refusal("N1a", r.machine, T64_RDP_REFUSAL_NONE);
      check_current("N1a", r.machine, LIST + 8u);
      check_commands("N1a", r.machine, 1u);
      check_unset("N1a", r.machine);
    }
    if (at(&r, UINT64_C(1004))) {
      check_refusal("N1b", r.machine, T64_RDP_REFUSAL_NONE);
      check_current("N1b", r.machine, LIST + 16u);
      check_commands("N1b", r.machine, 2u);
      check_u("N1b", r.machine, "last command byte", r.machine->rdp.last_command_byte, 0xC0u);
      check_unset("N1b", r.machine);
    }
    if (at(&r, UINT64_C(1006))) {
      check_refusal("N1c", r.machine, T64_RDP_REFUSAL_NONE);
      check_current("N1c", r.machine, LIST + 24u);
      check_commands("N1c", r.machine, 3u);
      check_unset("N1c", r.machine);
      check_ram("N1c", &r, 0u, NULL, 0u);
    }
    if (at(&r, UINT64_C(1017))) {
      const bool equal = memcmp(r.machine->ram + IMAGE, row_red, sizeof row_red) == 0;

      T64_CHECK(equal);
      if (!equal) fprintf(stderr, "N1 tick 1017: row 0 bytes differ from the document\n");
    }
    if (at(&r, UINT64_C(1020))) {
      check_commands("N1", r.machine, 8u);
      check_u("N1", r.machine, "fill count", r.machine->rdp.fill_count, 1u);
      check_refusal("N1", r.machine, T64_RDP_REFUSAL_NONE);
      check_current("N1", r.machine, LIST + 0x40u);
    }
  }
  end_run(&r);
}

/* ---- I1 -------------------------------------------------------------------------------------------- */

/* I1 (derived): one MI DP raise per SyncFull completion, acknowledged at once after each tick. */
static void case_syncfull_interrupt_once(void) {
  const uint64_t list[] = {W_Y, W_Y};
  uint64_t raise_ticks[4] = {0u, 0u, 0u, 0u};
  size_t raises = 0u;
  uint64_t tick;
  run r;

  if (!start_run(&r, FAMILY_ID, list, 2u)) {
    end_run(&r);
    return;
  }
  for (tick = UINT64_C(1001); tick <= UINT64_C(1100); tick++) {
    if (!at(&r, tick)) {
      T64_CHECK(false);
      break;
    }
    if ((r.machine->mi_pending & MI_DP) != 0u) {
      if (raises < 4u) raise_ticks[raises] = tick;
      raises++;
      if (write_ok(r.machine, MI_MODE, MI_CLEAR_DP)) {
        check_u("I1", r.machine, "MI DP pending after the acknowledge", r.machine->mi_pending & MI_DP, 0u);
      }
    }
  }
  check_u("I1", r.machine, "MI DP raises", raises, 2u);
  check_u("I1", r.machine, "first raise tick", raise_ticks[0], 1003u);
  check_u("I1", r.machine, "second raise tick", raise_ticks[1], 1006u);
  check_u("I1", r.machine, "SyncFull count", r.machine->rdp.fullsync_count, 2u);
  check_u("I1", r.machine, "MI DP pending at 1100", r.machine->mi_pending & MI_DP, 0u);
  check_u("I1", r.machine, "RDP events at 1100",
          count_events(r.machine, T64_RDP_DEVICE, T64_RDP_EVENT_WORK), 0u);
  fprintf(stderr, "I1: %zu MI DP raises (ticks %llu, %llu)\n", raises,
          (unsigned long long)raise_ticks[0], (unsigned long long)raise_ticks[1]);
  end_run(&r);
}

/* ---- L1 -------------------------------------------------------------------------------------------- */

static void legacy_on(const char *profile_id) {
  static const struct {
    const char *row;
    uint64_t word;
    uint32_t reason;
  } words[] = {
      {"L1 D1", W_D1, T64_RDP_REFUSAL_INVALID_IMAGE},
      {"L1 N1a", W_N1A, T64_RDP_REFUSAL_UNSUPPORTED_OPCODE},
      {"L1 N1b", W_N1B, T64_RDP_REFUSAL_UNSUPPORTED_OPCODE},
  };
  size_t i;

  for (i = 0u; i < sizeof words / sizeof words[0]; i++) {
    run r;

    if (start_run(&r, profile_id, &words[i].word, 1u)) {
      if (at(&r, words[i].reason == T64_RDP_REFUSAL_INVALID_IMAGE ? UINT64_C(1002) : UINT64_C(1001))) {
        check_refusal(words[i].row, r.machine, words[i].reason);
        check_current(words[i].row, r.machine, LIST);
        check_commands(words[i].row, r.machine, 0u);
        check_u(words[i].row, r.machine, "colour image valid",
                r.machine->rdp.color_image_valid ? 1u : 0u, 0u);
      }
      if (at(&r, UINT64_C(1010))) {
        check_refusal(words[i].row, r.machine, words[i].reason);
        check_current(words[i].row, r.machine, LIST);
        check_ram(words[i].row, &r, 0u, NULL, 0u);
      }
    } else {
      fprintf(stderr, "%s: setup failed on %s\n", words[i].row, profile_id);
    }
    end_run(&r);
  }
}

/* L1 (existing behaviour kept). */
static void case_legacy_refusals(void) {
  legacy_on(LEGACY_SI_V2_ID);
  legacy_on(LEGACY_AI_V1_ID);
}

/* ---- S1, S2, S3 ------------------------------------------------------------------------------------ */

static void print_report(const char *label, t64_status status, const t64_state_import_report *report) {
  fprintf(stderr, "%s: status %u reason %u section %u rule %u\n", label, (unsigned)status,
          (unsigned)report->reason, (unsigned)report->section_id, (unsigned)report->rule);
}

/* Imports `blob` into a fresh admitted machine of `profile_id`; returns that machine (or NULL). */
static t64_machine *import_into(const char *profile_id, const uint8_t *blob, size_t length,
                                t64_status *status_out, t64_state_import_report *report) {
  t64_machine *peer = create_admitted(profile_id);

  if (peer == NULL) return NULL;
  poison_import_report(report);
  *status_out = t64_machine_state_import(peer, blob, length, 0u, report);
  return peer;
}

static bool report_is(t64_status status, const t64_state_import_report *report, t64_status want_status,
                      uint32_t reason, uint32_t section, uint32_t rule) {
  return status == want_status && report->status == want_status && report->reason == reason &&
         report->section_id == section && report->rule == rule;
}

/* S3 builder: the family machine at 1010 with the colour descriptor set directly and a fill render of row 0,
 * x 0..3 in progress, exported. */
static uint8_t *render_blob(uint64_t colour_word, size_t *length) {
  const uint64_t list[] = {W_S1};
  uint8_t *blob = NULL;
  run r;

  if (start_run(&r, FAMILY_ID, list, 1u) && at(&r, UINT64_C(1010))) {
    t64_rdp_state *rdp = &r.machine->rdp;

    rdp->color_image_format = (uint32_t)((colour_word >> 53) & 7u);
    rdp->color_image_size = (uint32_t)((colour_word >> 51) & 3u);
    rdp->color_image_width = (uint32_t)((colour_word >> 32) & 0x3ffu) + 1u;
    rdp->color_image_address = (uint32_t)(colour_word & UINT64_C(0x03ffffff));
    rdp->color_image_valid = true;
    rdp->render_kind = 1u;
    rdp->render_active = true;
    rdp->render_x_begin = 0u;
    rdp->render_x_end = 3u;
    rdp->render_y_begin = 0u;
    rdp->render_y_end = 0u;
    rdp->render_y = 0u;
    blob = export_blob(r.machine, length);
    T64_CHECK(blob != NULL);
  }
  end_run(&r);
  return blob;
}

static void case_state_detached_colour(void) {
  const uint64_t list[] = {W_D1, W_D3};
  t64_state_import_report report = T64_STATE_IMPORT_REPORT_INIT;
  t64_status status = T64_STATUS_OK;
  uint8_t *blob = NULL;
  size_t length = 0u;
  run r;

  /* S1 (derived): the D1 machine at 1010 round-trips through state 27. */
  if (start_run(&r, FAMILY_ID, list, 2u) && at(&r, UINT64_C(1010))) {
    check_refusal("S1 source", r.machine, T64_RDP_REFUSAL_NONE);
    check_colour("S1 source", r.machine, 4u, 1u, 8u, DETACHED);
    blob = export_blob(r.machine, &length);
    T64_CHECK(blob != NULL);
    if (blob != NULL) {
      t64_machine *peer = import_into(FAMILY_ID, blob, length, &status, &report);

      if (status != T64_STATUS_OK) print_report("S1 import", status, &report);
      T64_CHECK_INT(status, T64_STATUS_OK);
      T64_CHECK_INT(report.reason, T64_STATE_REASON_NONE);
      if (peer != NULL && status == T64_STATUS_OK) {
        check_colour("S1 import", peer, 4u, 1u, 8u, DETACHED);
        T64_CHECK(digests_equal(r.machine, peer));
        T64_CHECK(advance_pair(r.machine, peer, UINT64_C(1100), 0u));
        T64_CHECK(digests_equal(r.machine, peer));
      }
      if (peer != NULL) t64_machine_destroy(peer);
    }
  }
  end_run(&r);

  /* S2 (existing behaviour kept): the same blob into a state 26 machine is refused by the version rule. */
  if (blob != NULL) {
    t64_machine *legacy = create_admitted(LEGACY_SI_V2_ID);

    T64_CHECK(legacy != NULL);
    if (legacy != NULL) {
      snapshot before;

      snapshot_take(legacy, &before);
      poison_import_report(&report);
      status = t64_machine_state_import(legacy, blob, length, 0u, &report);
      if (!report_is(status, &report, T64_STATUS_STATE_VERSION, T64_STATE_REASON_STATE_VERSION, 0u,
                     T64_STATE_RULE_NONE)) {
        print_report("S2 import", status, &report);
        T64_CHECK(false);
      }
      T64_CHECK(snapshot_matches(legacy, &before));
      snapshot_free(&before);
      t64_machine_destroy(legacy);
    }
  }
  free(blob);

  /* S3 (derived): a render in progress through the detached image is refused by the render rule. */
  blob = render_blob(W_D1, &length);
  if (blob != NULL) {
    t64_machine *peer = import_into(FAMILY_ID, blob, length, &status, &report);

    if (!report_is(status, &report, T64_STATUS_STATE_RANGE, T64_STATE_REASON_FIELD_RANGE,
                   (uint32_t)T64_STATE_SECTION_RDP_VI, T64_STATE_RULE_ADDR_RANGE)) {
      print_report("S3 import", status, &report);
      T64_CHECK(false);
    }
    if (peer != NULL) t64_machine_destroy(peer);
    free(blob);
  }
  /* S3 control: the RGBA16 descriptor of S0 is not refused by that rule. */
  blob = render_blob(W_S0, &length);
  if (blob != NULL) {
    t64_machine *peer = import_into(FAMILY_ID, blob, length, &status, &report);

    if (report_is(status, &report, T64_STATUS_STATE_RANGE, T64_STATE_REASON_FIELD_RANGE,
                  (uint32_t)T64_STATE_SECTION_RDP_VI, T64_STATE_RULE_ADDR_RANGE)) {
      print_report("S3 control import", status, &report);
      T64_CHECK(false);
    }
    if (peer != NULL) t64_machine_destroy(peer);
    free(blob);
  }
}

static const struct {
  const char *name;
  const char *test_name;
  void (*run)(void);
} cases[] = {
    {"detached-colour-image", "unit.core.rdp-family.detached-colour-image", case_detached_colour_image},
    {"noop", "unit.core.rdp-family.noop", case_noop},
    {"syncfull-interrupt-once", "unit.core.rdp-family.syncfull-interrupt-once",
     case_syncfull_interrupt_once},
    {"legacy-refusals", "unit.core.rdp-family.legacy-refusals", case_legacy_refusals},
    {"state-detached-colour", "unit.core.state.v27-detached-colour", case_state_detached_colour},
};

int main(int argc, char **argv) {
  size_t i;

  if (argc == 2 && strcmp(argv[1], "--list-cases") == 0) {
    for (i = 0u; i < sizeof cases / sizeof cases[0]; i++) puts(cases[i].name);
    return 0;
  }
  if (argc != 3 || strcmp(argv[1], "--case") != 0) {
    fputs("usage: test_rdp_family_images --list-cases | --case NAME\n", stderr);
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
