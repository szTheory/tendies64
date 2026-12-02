/*
 * RSP BREAK resume, SP_PC discard and SP_STATUS mask (Phase 13, plan 13-11, RSP-06).
 *
 * The expected values are the rows of docs/spec/rsp-break-resume-cases.md, committed before
 * the first run of this file. Every instruction word below is encoded by hand from the MIPS
 * instruction formats (NOP 0x00000000; BREAK SPECIAL function 0x0d; BEQ opcode 4 and BNE
 * opcode 5 with a signed word offset counted from the slot address; J opcode 2 and JAL
 * opcode 3 with a word target; JR SPECIAL function 8; ADDIU opcode 9; LUI opcode 0x0f; ORI
 * opcode 0x0d; MTC0 is COP0 0x10 with the MT field 4). Nothing is read from a corpus file.
 *
 * Basis labels (see the document): the straight-line, wrap and jump-target rows are cited;
 * every other BREAK row is a software policy; the SP_PC discard is cited with a synthetic
 * setup; the status mask is cited for the RSP origin and a software policy for the host.
 * Legacy ids keep the BREAK-stays-on-BREAK rule and the top-bit refusal.
 *
 * Cases (the first argument selects one): break-resume, sp-pc-discard, status-mask,
 * resume-legacy.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "t64_internal.h"
#include "t64_test.h"

#define SP_BASE UINT32_C(0x04040000)
#define IMEM_BASE UINT32_C(0x04001000)
#define SP_STATUS_ADDRESS (SP_BASE + UINT32_C(0x10))
#define SP_PC_ADDRESS UINT32_C(0x04080000)

#define NOP UINT32_C(0x00000000)
#define BREAK UINT32_C(0x0000000d)

#define NEW_STEM "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3"
#define LEGACY_FUNCTIONAL "ntsc-cart-4m-openipl3-rsp-functional-v1"
#define LEGACY_SI_V2 "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k"

static const char *const new_ids[] = {
    NEW_STEM, NEW_STEM "-e4k", NEW_STEM "-e16k", NEW_STEM "-s32k"};
static const char *const legacy_ids[] = {LEGACY_FUNCTIONAL, LEGACY_SI_V2};

typedef struct {
  t64_host_allocator allocator;
  t64_machine *machine;
} fixture;

static bool fx_allocate(void *context, size_t size, size_t alignment,
                        t64_host_storage *storage_out) {
  void *memory;

  (void)context;
  if (storage_out == NULL || size == 0u || alignment == 0u) {
    return false;
  }
  memory = malloc(size);
  if (memory == NULL || (uintptr_t)memory % alignment != 0u) {
    free(memory);
    return false;
  }
  storage_out->data = memory;
  storage_out->capacity = size;
  storage_out->alignment = alignment;
  return true;
}

static void fx_release(void *context, t64_host_storage storage) {
  (void)context;
  free(storage.data);
}

/* A halted RSP with clean state and a two-byte synthetic image (the style of the existing
 * RSP control tests); the profile is created by id. */
static bool fx_create(fixture *fx, const char *id) {
  const t64_profile_descriptor *profile = NULL;
  t64_host_storage image = {0};

  memset(fx, 0, sizeof *fx);
  fx->allocator =
      (t64_host_allocator)T64_HOST_ALLOCATOR_INIT(fx_allocate, fx_release, fx);
  if (t64_profile_lookup(id, &profile) != T64_STATUS_OK || profile == NULL ||
      t64_machine_create(
          &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(
              &fx->allocator, profile),
          &fx->machine) != T64_STATUS_OK ||
      fx->machine == NULL) {
    fprintf(stderr, "fixture: create failed for %s\n", id);
    return false;
  }
  if (!fx_allocate(fx, 2u, 1u, &image)) {
    return false;
  }
  ((uint8_t *)image.data)[0] = UINT8_C(0x5a);
  ((uint8_t *)image.data)[1] = UINT8_C(0xa5);
  fx->machine->image_storage = image;
  fx->machine->image_length = 2u;
  fx->machine->has_image = true;
  t64_machine_reset_execution_state(fx->machine);
  (void)memset(&fx->machine->rsp, 0, sizeof fx->machine->rsp);
  (void)memset(&fx->machine->cpu, 0, sizeof fx->machine->cpu);
  fx->machine->rsp.sp_status = T64_RSP_STATUS_HALT;
  fx->machine->mi_pending = 0u;
  fx->machine->mi_mask = 0u;
  fx->machine->mi_irq_line = false;
  return true;
}

static void fx_destroy(fixture *fx) {
  if (fx->machine != NULL) {
    t64_machine_destroy(fx->machine);
    fx->machine = NULL;
  }
}

static bool put_word(fixture *fx, uint32_t address, uint32_t word) {
  return t64_machine_bus_write(fx->machine, IMEM_BASE + address, 4u, word) ==
         T64_STATUS_OK;
}

static t64_status write_status(fixture *fx, uint32_t word) {
  return t64_machine_bus_write(fx->machine, SP_STATUS_ADDRESS, 4u, word);
}

static t64_status write_pc(fixture *fx, uint32_t pc) {
  return t64_machine_bus_write(fx->machine, SP_PC_ADDRESS, 4u, pc);
}

/* Advance one tick at a time; the status of the advance is ignored on purpose so a refusing
 * profile can be observed. Stops once the RSP is halted again or after max_ticks. */
static bool run_until_halted(fixture *fx, unsigned max_ticks) {
  unsigned i;

  for (i = 0u; i < max_ticks; i++) {
    t64_stop_request request = T64_STOP_REQUEST_INIT(
        T64_STOP_GUEST_TICK, fx->machine->tick + UINT64_C(1));
    t64_stop_result result = T64_STOP_RESULT_INIT;

    (void)t64_machine_advance(fx->machine, &request, &result);
    if ((fx->machine->rsp.sp_status & T64_RSP_STATUS_HALT) != 0u) {
      return true;
    }
  }
  return false;
}

static void advance_ticks(fixture *fx, unsigned count) {
  unsigned i;

  for (i = 0u; i < count; i++) {
    t64_stop_request request = T64_STOP_REQUEST_INIT(
        T64_STOP_GUEST_TICK, fx->machine->tick + UINT64_C(1));
    t64_stop_result result = T64_STOP_RESULT_INIT;

    (void)t64_machine_advance(fx->machine, &request, &result);
  }
}

typedef struct {
  uint32_t address;
  uint32_t word;
} placed_word;

typedef struct {
  const char *name;
  uint32_t start_pc;
  placed_word words[4];
  size_t word_count;
  uint32_t pc_new;     /* the document row */
  uint32_t pc_legacy;  /* today's behavior: PC stays on the BREAK */
  uint32_t gpr_index;  /* 0 = no register check */
  uint32_t gpr_value;
} break_case;

static const break_case break_cases[] = {
    /* cited: straight line at P gives P+4 */
    {"straight-line", 0x000u, {{0x000u, NOP}, {0x004u, BREAK}}, 2u, 0x008u,
     0x004u, 0u, 0u},
    /* cited: BREAK at 0xFFC wraps to 0x000 */
    {"wrap", 0xffcu, {{0xffcu, BREAK}}, 1u, 0x000u, 0xffcu, 0u, 0u},
    /* cited: J 0x030 (0x08000000 | 0x030>>2 = 0x0c), nop slot, BREAK at the target */
    {"break-at-jump-target", 0x000u,
     {{0x000u, UINT32_C(0x0800000c)}, {0x004u, NOP}, {0x030u, BREAK}}, 3u,
     0x034u, 0x030u, 0u, 0u},
    /* software policy: BEQ r0,r0,-1 at 0x10 branches to 0x10 itself, BREAK in the slot */
    {"self-branch", 0x010u,
     {{0x010u, UINT32_C(0x1000ffff)}, {0x014u, BREAK}}, 2u, 0x010u, 0x014u, 0u,
     0u},
    /* software policy: BEQ r0,r0,+7 at 0x10 -> 0x10+4+7*4 = 0x30 */
    {"taken-branch", 0x010u,
     {{0x010u, UINT32_C(0x10000007)}, {0x014u, BREAK}}, 2u, 0x030u, 0x014u, 0u,
     0u},
    /* software policy: BNE r0,r0,+7 never taken: fall through past the slot */
    {"not-taken-branch", 0x010u,
     {{0x010u, UINT32_C(0x14000007)}, {0x014u, BREAK}}, 2u, 0x018u, 0x014u, 0u,
     0u},
    /* software policy: JAL 0x040 (0x0c000000 | 0x040>>2 = 0x10) links r31 = 0x10+8 */
    {"jal", 0x010u, {{0x010u, UINT32_C(0x0c000010)}, {0x014u, BREAK}}, 2u,
     0x040u, 0x014u, 31u, 0x018u},
    /* software policy: ADDIU r1,r0,0x60; JR r1 (rs 1 << 21 | 8); BREAK in the slot */
    {"jr",
     0x000u,
     {{0x000u, UINT32_C(0x24010060)},
      {0x004u, UINT32_C(0x00200008)},
      {0x008u, BREAK}},
     3u,
     0x060u,
     0x008u,
     0u,
     0u},
};

static bool load_case(fixture *fx, const break_case *row) {
  size_t i;
  bool ok = true;

  for (i = 0u; i < row->word_count; i++) {
    ok = put_word(fx, row->words[i].address, row->words[i].word) && ok;
  }
  return ok && write_pc(fx, row->start_pc) == T64_STATUS_OK;
}

static void check_halted_after_break(fixture *fx, const char *id,
                                     const break_case *row,
                                     uint32_t expected_pc) {
  bool halted;

  if (!load_case(fx, row)) {
    fprintf(stderr, "%s/%s: setup failed\n", id, row->name);
    T64_CHECK(false);
    return;
  }
  T64_CHECK_INT(write_status(fx, UINT32_C(0x1)), T64_STATUS_OK);
  halted = run_until_halted(fx, 64u);
  if (!halted || fx->machine->rsp.pc != expected_pc ||
      (fx->machine->rsp.sp_status & UINT32_C(3)) != UINT32_C(3)) {
    fprintf(stderr,
            "%s/%s: observed pc=0x%03x status=0x%08x halted=%d delay=%d "
            "bubble=%d; expected pc=0x%03x status low bits 3\n",
            id, row->name, fx->machine->rsp.pc, fx->machine->rsp.sp_status,
            halted ? 1 : 0, fx->machine->rsp.delay_slot_pending ? 1 : 0,
            fx->machine->rsp.branch_bubble_pending ? 1 : 0, expected_pc);
  }
  T64_CHECK(halted);
  T64_CHECK_INT(fx->machine->rsp.pc, expected_pc);
  T64_CHECK_INT(fx->machine->rsp.sp_status & UINT32_C(3), UINT32_C(3));
  T64_CHECK(!fx->machine->rsp.delay_slot_pending);
  T64_CHECK(!fx->machine->rsp.branch_bubble_pending);
  if (row->gpr_index != 0u) {
    T64_CHECK_INT(fx->machine->rsp.gpr[row->gpr_index], row->gpr_value);
  }
}

static void case_break_resume(void) {
  size_t id_index;
  size_t row_index;

  for (id_index = 0u; id_index < sizeof new_ids / sizeof new_ids[0];
       id_index++) {
    for (row_index = 0u;
         row_index < sizeof break_cases / sizeof break_cases[0]; row_index++) {
      fixture fx;

      if (!fx_create(&fx, new_ids[id_index])) {
        T64_CHECK(false);
        continue;
      }
      check_halted_after_break(&fx, new_ids[id_index], &break_cases[row_index],
                               break_cases[row_index].pc_new);
      fx_destroy(&fx);
    }
  }
  {
    /* Resume from the taken-branch halt: no SP_PC write, the target instruction runs
     * (software policy). ADDIU r3,r0,5 at 0x030, BREAK at 0x034 -> PC 0x038. */
    fixture fx;

    if (fx_create(&fx, NEW_STEM "-s32k")) {
      T64_CHECK(put_word(&fx, 0x030u, UINT32_C(0x24030005)));
      T64_CHECK(put_word(&fx, 0x034u, BREAK));
      check_halted_after_break(&fx, "s32k", &break_cases[4], 0x030u);
      T64_CHECK_INT(write_status(&fx, UINT32_C(0x5)), T64_STATUS_OK);
      T64_CHECK_INT(fx.machine->rsp.sp_status & UINT32_C(3), 0u);
      T64_CHECK(run_until_halted(&fx, 64u));
      T64_CHECK_INT(fx.machine->rsp.gpr[3], 5u);
      T64_CHECK_INT(fx.machine->rsp.pc, 0x038u);
      T64_CHECK_INT(fx.machine->rsp.sp_status & UINT32_C(3), 3u);
      fx_destroy(&fx);
    } else {
      T64_CHECK(false);
    }
  }
  {
    /* Double BREAK: BREAK at 0 -> PC 4; write 0x5 (clear halt, clear broke); BREAK at 4
     * -> PC 8 with BROKE set again. */
    fixture fx;

    if (fx_create(&fx, NEW_STEM)) {
      T64_CHECK(put_word(&fx, 0x000u, BREAK));
      T64_CHECK(put_word(&fx, 0x004u, BREAK));
      T64_CHECK_INT(write_status(&fx, UINT32_C(0x1)), T64_STATUS_OK);
      T64_CHECK(run_until_halted(&fx, 64u));
      T64_CHECK_INT(fx.machine->rsp.pc, 0x004u);
      T64_CHECK_INT(write_status(&fx, UINT32_C(0x5)), T64_STATUS_OK);
      T64_CHECK_INT(fx.machine->rsp.sp_status & UINT32_C(3), 0u);
      T64_CHECK(run_until_halted(&fx, 64u));
      T64_CHECK_INT(fx.machine->rsp.pc, 0x008u);
      T64_CHECK_INT(fx.machine->rsp.sp_status & UINT32_C(3), 3u);
      fx_destroy(&fx);
    } else {
      T64_CHECK(false);
    }
  }
}

/* Synthetic pending-branch state: the reachable path is a host single-step between a
 * branch and its slot; the members are set directly and the setup is labelled so. */
static void arm_pending_branch(fixture *fx) {
  fx->machine->rsp.delay_slot_pending = true;
  fx->machine->rsp.branch_bubble_pending = true;
  fx->machine->rsp.delay_target = 0x080u;
}

static void case_sp_pc_discard(void) {
  size_t id_index;

  for (id_index = 0u; id_index < sizeof new_ids / sizeof new_ids[0];
       id_index++) {
    fixture fx;

    if (!fx_create(&fx, new_ids[id_index])) {
      T64_CHECK(false);
      continue;
    }
    T64_CHECK(put_word(&fx, 0x020u, UINT32_C(0x24040003)));
    T64_CHECK(put_word(&fx, 0x024u, BREAK));
    T64_CHECK(put_word(&fx, 0x080u, UINT32_C(0x24040009)));
    T64_CHECK(put_word(&fx, 0x084u, BREAK));
    arm_pending_branch(&fx);
    T64_CHECK_INT(write_pc(&fx, 0x020u), T64_STATUS_OK);
    T64_CHECK_INT(fx.machine->rsp.pc, 0x020u);
    T64_CHECK(!fx.machine->rsp.delay_slot_pending);
    T64_CHECK(!fx.machine->rsp.branch_bubble_pending);
    T64_CHECK_INT(write_status(&fx, UINT32_C(0x1)), T64_STATUS_OK);
    T64_CHECK(run_until_halted(&fx, 64u));
    T64_CHECK_INT(fx.machine->rsp.gpr[4], 3u);
    T64_CHECK_INT(fx.machine->rsp.pc, 0x028u);
    fx_destroy(&fx);
  }
  {
    /* A write while running is refused exactly as before (protocol contract). */
    fixture fx;

    if (fx_create(&fx, NEW_STEM)) {
      T64_CHECK_INT(write_status(&fx, UINT32_C(0x1)), T64_STATUS_OK);
      T64_CHECK_INT(write_pc(&fx, 0x020u), T64_STATUS_BUS_DEVICE_REFUSED);
      fx_destroy(&fx);
    } else {
      T64_CHECK(false);
    }
  }
}

static const uint32_t top_bits = UINT32_C(0xfe000000);
#define SET_SIG0 UINT32_C(0x00000400)
#define SIG0_READ_BIT UINT32_C(0x80)

static void case_status_mask(void) {
  size_t id_index;

  for (id_index = 0u; id_index < sizeof new_ids / sizeof new_ids[0];
       id_index++) {
    fixture fx;
    uint32_t before;

    if (!fx_create(&fx, new_ids[id_index])) {
      T64_CHECK(false);
      continue;
    }
    /* CPU origin (software policy): the command acts as the same word with bits 25-31
     * cleared. */
    T64_CHECK_INT(write_status(&fx, top_bits | SET_SIG0), T64_STATUS_OK);
    T64_CHECK_INT(fx.machine->rsp.sp_status & SIG0_READ_BIT, SIG0_READ_BIT);
    before = fx.machine->rsp.sp_status;
    T64_CHECK_INT(write_status(&fx, top_bits), T64_STATUS_OK);
    T64_CHECK_INT(fx.machine->rsp.sp_status, before);
    fx_destroy(&fx);

    /* RSP origin (cited): LUI r1,0xFE00; ORI r1,r1,0x0400; MTC0 r1,c4; BREAK. */
    if (!fx_create(&fx, new_ids[id_index])) {
      T64_CHECK(false);
      continue;
    }
    T64_CHECK(put_word(&fx, 0x000u, UINT32_C(0x3c01fe00)));
    T64_CHECK(put_word(&fx, 0x004u, UINT32_C(0x34210400)));
    T64_CHECK(put_word(&fx, 0x008u, UINT32_C(0x40812000)));
    T64_CHECK(put_word(&fx, 0x00cu, BREAK));
    fx.machine->trace_enabled = true;
    T64_CHECK_INT(write_status(&fx, UINT32_C(0x1)), T64_STATUS_OK);
    T64_CHECK(run_until_halted(&fx, 64u));
    T64_CHECK_INT(fx.machine->rsp.sp_status & SIG0_READ_BIT, SIG0_READ_BIT);
    T64_CHECK_INT(fx.machine->rsp.sp_status & UINT32_C(3), 3u);
    T64_CHECK_INT(fx.machine->rsp.pc, 0x010u);
    /* The raw word (bits 25-31 included) is what the guest write trace carries. */
    {
      size_t k;
      bool found = false;
      uint64_t want = ((uint64_t)SP_STATUS_ADDRESS << 32) |
                      (uint64_t)(top_bits | SET_SIG0);

      for (k = 0u; k < fx.machine->trace_count; k++) {
        const t64_trace_record *record =
            &fx.machine->trace_records[(fx.machine->trace_head + k) %
                                       T64_TRACE_RECORD_CAPACITY];

        found = found || (record->device == T64_TRACE_DEVICE_BUS &&
                          record->kind == T64_TRACE_KIND_BUS_WRITE32 &&
                          record->value == want);
      }
      T64_CHECK(found);
    }
    fx_destroy(&fx);
  }
}

static void case_resume_legacy(void) {
  size_t id_index;
  size_t row_index;

  for (id_index = 0u; id_index < sizeof legacy_ids / sizeof legacy_ids[0];
       id_index++) {
    fixture fx;

    for (row_index = 0u;
         row_index < sizeof break_cases / sizeof break_cases[0]; row_index++) {
      if (!fx_create(&fx, legacy_ids[id_index])) {
        T64_CHECK(false);
        continue;
      }
      check_halted_after_break(&fx, legacy_ids[id_index],
                               &break_cases[row_index],
                               break_cases[row_index].pc_legacy);
      fx_destroy(&fx);
    }
    if (!fx_create(&fx, legacy_ids[id_index])) {
      T64_CHECK(false);
      continue;
    }
    /* Clear-halt re-executes the BREAK: the PC stays on it. */
    T64_CHECK(put_word(&fx, 0x004u, BREAK));
    T64_CHECK_INT(write_pc(&fx, 0x004u), T64_STATUS_OK);
    T64_CHECK_INT(write_status(&fx, UINT32_C(0x1)), T64_STATUS_OK);
    T64_CHECK(run_until_halted(&fx, 64u));
    T64_CHECK_INT(fx.machine->rsp.pc, 0x004u);
    T64_CHECK_INT(write_status(&fx, UINT32_C(0x5)), T64_STATUS_OK);
    T64_CHECK(run_until_halted(&fx, 64u));
    T64_CHECK_INT(fx.machine->rsp.pc, 0x004u);
    fx_destroy(&fx);

    /* The SP_PC write leaves a pending branch alone. */
    if (!fx_create(&fx, legacy_ids[id_index])) {
      T64_CHECK(false);
      continue;
    }
    arm_pending_branch(&fx);
    T64_CHECK_INT(write_pc(&fx, 0x020u), T64_STATUS_OK);
    T64_CHECK_INT(fx.machine->rsp.pc, 0x020u);
    T64_CHECK(fx.machine->rsp.delay_slot_pending);
    T64_CHECK(fx.machine->rsp.branch_bubble_pending);
    fx_destroy(&fx);

    /* Bits 25-31 of a host status write are refused and change nothing. */
    if (!fx_create(&fx, legacy_ids[id_index])) {
      T64_CHECK(false);
      continue;
    }
    {
      uint32_t before = fx.machine->rsp.sp_status;

      T64_CHECK_INT(write_status(&fx, top_bits | SET_SIG0),
                    T64_STATUS_BUS_UNSUPPORTED);
      T64_CHECK_INT(fx.machine->rsp.sp_status, before);
    }
    fx_destroy(&fx);

    /* The same word from the RSP does not retire: LUI and ORI retire, MTC0 does not. */
    if (!fx_create(&fx, legacy_ids[id_index])) {
      T64_CHECK(false);
      continue;
    }
    T64_CHECK(put_word(&fx, 0x000u, UINT32_C(0x3c01fe00)));
    T64_CHECK(put_word(&fx, 0x004u, UINT32_C(0x34210400)));
    T64_CHECK(put_word(&fx, 0x008u, UINT32_C(0x40812000)));
    T64_CHECK(put_word(&fx, 0x00cu, BREAK));
    T64_CHECK_INT(write_status(&fx, UINT32_C(0x1)), T64_STATUS_OK);
    advance_ticks(&fx, 40u);
    T64_CHECK_INT(fx.machine->rsp.sp_status & SIG0_READ_BIT, 0u);
    T64_CHECK_INT(fx.machine->rsp.pc, 0x008u);
    fx_destroy(&fx);
  }
}

int main(int argc, char **argv) {
  if (argc != 3 || strcmp(argv[1], "--case") != 0) {
    fputs("usage: test_rsp_break_resume --case NAME\n", stderr);
    return 2;
  }
  if (strcmp(argv[2], "break-resume") == 0) {
    case_break_resume();
  } else if (strcmp(argv[2], "sp-pc-discard") == 0) {
    case_sp_pc_discard();
  } else if (strcmp(argv[2], "status-mask") == 0) {
    case_status_mask();
  } else if (strcmp(argv[2], "resume-legacy") == 0) {
    case_resume_legacy();
  } else {
    fprintf(stderr, "unknown case %s\n", argv[2]);
    return 2;
  }
  return T64_TEST_FINISH(argv[2]);
}
