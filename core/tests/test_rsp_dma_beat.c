/*
 * RSP SP DMA beat arbitration, policy sp-dma-beat-priority-v1 (Phase 13, plan 13-12, RSP-07).
 *
 * Expected ticks and bytes are the cases A to G of docs/spec/rsp-dma-beat-cases.md, derived by
 * hand from the policy rules and the documented 12-opportunity setup and one-opportunity
 * instruction cost, and committed before the first run of this file. They are
 * "policy-derived, unqualified against hardware"; none of them is recorded emulator output.
 * Instruction words are encoded by hand (ADDIU opcode 9, LUI 0x0f, ORI 0x0d, SW 0x2b, BEQ 4,
 * BNE 5, MTC0 and MFC0 are COP0 with the MT or MF field and the SP register number in rd).
 * Ticks are counted from the tick at which the host clears HALT (tick 0 of the document).
 *
 * Cases: skip-count, dmem-out-store, active-pc, delay-slot, bound, full-queue, rsp-issued,
 * legacy-unchanged. --list-cases prints them.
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

#define NEW_ID "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k"
#define LEGACY_FUNCTIONAL "ntsc-cart-4m-openipl3-rsp-functional-v1"
#define LEGACY_SI_V2 "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k"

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


#define SP_MEM_ADDRESS (SP_BASE + UINT32_C(0x00))
#define SP_DRAM_ADDRESS (SP_BASE + UINT32_C(0x04))
#define SP_RD_LENGTH (SP_BASE + UINT32_C(0x08))
#define SP_WR_LENGTH (SP_BASE + UINT32_C(0x0c))
#define SP_DMA_FULL_BIT UINT32_C(0x8)
#define SP_DMA_BUSY_BIT UINT32_C(0x4)
#define STALL_DMA_QUEUE_FULL UINT32_C(6)

#define ADDIU(rt, imm) (UINT32_C(0x24000000) | ((uint32_t)(rt) << 16) | (uint32_t)(imm))

static bool put_word(fixture *fx, uint32_t address, uint32_t word) {
  return t64_machine_bus_write(fx->machine, IMEM_BASE + address, 4u, word) ==
         T64_STATUS_OK;
}

static void put_nops(fixture *fx, uint32_t from, uint32_t to_exclusive) {
  uint32_t address;

  for (address = from; address < to_exclusive; address += 4u) {
    T64_CHECK(put_word(fx, address, NOP));
  }
}

static void sp_write(fixture *fx, uint32_t address, uint32_t value) {
  T64_CHECK_INT(t64_machine_bus_write(fx->machine, address, 4u, value),
                T64_STATUS_OK);
}

static void dma_request(fixture *fx, uint32_t sp, uint32_t dram,
                        uint32_t length, bool read) {
  sp_write(fx, SP_MEM_ADDRESS, sp);
  sp_write(fx, SP_DRAM_ADDRESS, dram);
  sp_write(fx, read ? SP_RD_LENGTH : SP_WR_LENGTH, length);
}

static uint32_t dma_bits(fixture *fx) {
  uint32_t status = 0u;

  T64_CHECK_INT(t64_machine_bus_read(fx->machine, SP_STATUS_ADDRESS, 4u,
                                     &status),
                T64_STATUS_OK);
  return status & (SP_DMA_BUSY_BIT | SP_DMA_FULL_BIT);
}

typedef struct {
  uint64_t t0;
  unsigned refused_ticks;
  unsigned stall_reason_seen[8];
} run_log;

static run_log start_rsp(fixture *fx) {
  run_log log;

  memset(&log, 0, sizeof log);
  log.t0 = fx->machine->tick;
  sp_write(fx, SP_STATUS_ADDRESS, UINT32_C(0x1));
  return log;
}

/* Advance to tick t0 + relative one tick at a time, counting the opportunities whose attempt
 * outcome was a refusal and the stall reasons seen. */
static void run_to(fixture *fx, run_log *log, uint64_t relative) {
  while (fx->machine->tick < log->t0 + relative) {
    t64_stop_request request = T64_STOP_REQUEST_INIT(
        T64_STOP_GUEST_TICK, fx->machine->tick + UINT64_C(1));
    t64_stop_result result = T64_STOP_RESULT_INIT;

    (void)t64_machine_advance(fx->machine, &request, &result);
    if (fx->machine->rsp_observed_tick == fx->machine->tick) {
      if (fx->machine->rsp_observed_outcome == T64_RSP_ATTEMPT_REFUSED) {
        log->refused_ticks++;
      }
      if (fx->machine->rsp_observed_stall_reason < 8u) {
        log->stall_reason_seen[fx->machine->rsp_observed_stall_reason]++;
      }
    }
  }
}

static bool run_until_halt(fixture *fx, run_log *log, uint64_t max_relative) {
  while (fx->machine->tick < log->t0 + max_relative) {
    run_to(fx, log, fx->machine->tick - log->t0 + 1u);
    if ((fx->machine->rsp.sp_status & T64_RSP_STATUS_HALT) != 0u) {
      return true;
    }
  }
  return false;
}

static void check_bytes(const uint8_t *actual, const uint8_t *expected,
                        size_t count, const char *what) {
  size_t i;
  bool same = true;

  for (i = 0u; i < count; i++) {
    same = same && actual[i] == expected[i];
  }
  if (!same) {
    fprintf(stderr, "%s: byte mismatch\n", what);
  }
  T64_CHECK(same);
}

static void check_zero(const uint8_t *actual, size_t count, const char *what) {
  size_t i;
  bool zero = true;

  for (i = 0u; i < count; i++) {
    zero = zero && actual[i] == 0u;
  }
  if (!zero) {
    fprintf(stderr, "%s: guard bytes changed\n", what);
  }
  T64_CHECK(zero);
}

static void case_skip_count(void) {
  fixture fx;
  run_log log;
  uint8_t expected_imem[32];
  uint8_t expected_dmem[8];
  uint32_t i;

  if (!fx_create(&fx, NEW_ID)) {
    T64_CHECK(false);
    return;
  }
  for (i = 0u; i < 48u; i++) {
    fx.machine->ram[UINT32_C(0x1000) + i] = (uint8_t)i;
  }
  for (i = 0u; i < 0x70u; i += 4u) {
    T64_CHECK(put_word(&fx, i, UINT32_C(0x24210001)));
  }
  dma_request(&fx, UINT32_C(0x1800), UINT32_C(0x1000), UINT32_C(0x0080100f),
              true);
  dma_request(&fx, UINT32_C(0x0200), UINT32_C(0x1028), UINT32_C(7), true);
  log = start_rsp(&fx);
  run_to(&fx, &log, 12u);
  T64_CHECK_INT(fx.machine->rsp.retired_instructions, 12u);
  T64_CHECK_INT(dma_bits(&fx), SP_DMA_BUSY_BIT | SP_DMA_FULL_BIT);
  run_to(&fx, &log, 16u);
  T64_CHECK_INT(fx.machine->rsp.retired_instructions, 12u);
  T64_CHECK_INT(fx.machine->rsp.stall_slots, 4u);
  T64_CHECK_INT(dma_bits(&fx), SP_DMA_BUSY_BIT);
  run_to(&fx, &log, 28u);
  T64_CHECK_INT(fx.machine->rsp.retired_instructions, 24u);
  run_to(&fx, &log, 29u);
  T64_CHECK_INT(fx.machine->rsp.retired_instructions, 25u);
  T64_CHECK_INT(fx.machine->rsp.gpr[1], 25u);
  T64_CHECK_INT(fx.machine->rsp.pc, 0x064u);
  T64_CHECK_INT(fx.machine->rsp.stall_slots, 4u);
  T64_CHECK_INT(dma_bits(&fx), 0u);
  T64_CHECK_INT(log.refused_ticks, 0u);
  for (i = 0u; i < 16u; i++) {
    expected_imem[i] = (uint8_t)i;
    expected_imem[16u + i] = (uint8_t)(0x18u + i);
  }
  for (i = 0u; i < 8u; i++) {
    expected_dmem[i] = (uint8_t)(0x28u + i);
  }
  check_bytes(&fx.machine->sp_imem[0x800], expected_imem, 32u, "A imem");
  check_bytes(&fx.machine->sp_dmem[0x200], expected_dmem, 8u, "A dmem");
  check_zero(&fx.machine->sp_imem[0x7f8], 8u, "A imem before");
  check_zero(&fx.machine->sp_imem[0x820], 8u, "A imem after");
  check_zero(&fx.machine->sp_dmem[0x1f8], 8u, "A dmem before");
  check_zero(&fx.machine->sp_dmem[0x208], 8u, "A dmem after");
  for (i = 0u; i < 48u; i++) {
    T64_CHECK_INT(fx.machine->ram[UINT32_C(0x1000) + i], i);
  }
  fx_destroy(&fx);
}

static void dmem_out_store(bool early) {
  fixture fx;
  run_log log;
  uint32_t i;
  uint32_t sw_pc = early ? 0x02cu : 0x030u;

  if (!fx_create(&fx, NEW_ID)) {
    T64_CHECK(false);
    return;
  }
  for (i = 0u; i < 16u; i++) {
    fx.machine->sp_dmem[0x300u + i] = (uint8_t)(0x40u + i);
  }
  T64_CHECK(put_word(&fx, 0x000u, UINT32_C(0x3c02a1a2)));
  T64_CHECK(put_word(&fx, 0x004u, UINT32_C(0x3442a3a4)));
  put_nops(&fx, 0x008u, sw_pc);
  T64_CHECK(put_word(&fx, sw_pc, UINT32_C(0xac020300)));
  dma_request(&fx, UINT32_C(0x0300), UINT32_C(0x2000), UINT32_C(0x0f), false);
  log = start_rsp(&fx);
  run_to(&fx, &log, 30u);
  T64_CHECK_INT(fx.machine->sp_dmem[0x300], 0xa1u);
  T64_CHECK_INT(fx.machine->sp_dmem[0x301], 0xa2u);
  T64_CHECK_INT(fx.machine->sp_dmem[0x302], 0xa3u);
  T64_CHECK_INT(fx.machine->sp_dmem[0x303], 0xa4u);
  T64_CHECK_INT(log.refused_ticks, 0u);
  if (early) {
    /* B-prime: the store retires at tick 12 (setup), before the first beat reads. */
    T64_CHECK_INT(fx.machine->ram[0x2000], 0xa1u);
    T64_CHECK_INT(fx.machine->ram[0x2001], 0xa2u);
    T64_CHECK_INT(fx.machine->ram[0x2002], 0xa3u);
    T64_CHECK_INT(fx.machine->ram[0x2003], 0xa4u);
    for (i = 4u; i < 16u; i++) {
      T64_CHECK_INT(fx.machine->ram[0x2000u + i], 0x40u + i);
    }
    T64_CHECK_INT(fx.machine->rsp.stall_slots, 0u);
  } else {
    /* B: ticks 13 and 14 stall, the store retires at tick 15; RDRAM has the old bytes. */
    for (i = 0u; i < 16u; i++) {
      T64_CHECK_INT(fx.machine->ram[0x2000u + i], 0x40u + i);
    }
    T64_CHECK_INT(fx.machine->rsp.stall_slots, 2u);
  }
  fx_destroy(&fx);
}

static void case_dmem_out_store(void) {
  fixture fx;
  run_log log;

  dmem_out_store(false);
  dmem_out_store(true);
  /* B tick figure: after tick 14 the store has not retired (13 retired plus the lui..nop run
   * of 12 before it); at tick 15 it has. */
  if (fx_create(&fx, NEW_ID)) {
    uint32_t i;

    put_nops(&fx, 0x008u, 0x030u);
    T64_CHECK(put_word(&fx, 0x030u, UINT32_C(0xac020300)));
    dma_request(&fx, UINT32_C(0x0300), UINT32_C(0x2000), UINT32_C(0x0f),
                false);
    for (i = 0u; i < 16u; i++) {
      fx.machine->sp_dmem[0x300u + i] = (uint8_t)(0x40u + i);
    }
    log = start_rsp(&fx);
    run_to(&fx, &log, 14u);
    T64_CHECK_INT(fx.machine->rsp.retired_instructions, 12u);
    run_to(&fx, &log, 15u);
    T64_CHECK_INT(fx.machine->rsp.retired_instructions, 13u);
    fx_destroy(&fx);
  } else {
    T64_CHECK(false);
  }
}

static void case_active_pc(void) {
  fixture fx;
  run_log log;
  uint32_t i;

  /* C: the beat covers the PC: the exclusion keeps the refusal. */
  if (!fx_create(&fx, NEW_ID)) {
    T64_CHECK(false);
    return;
  }
  for (i = 0u; i < 8u; i++) {
    fx.machine->ram[0x1000u + i] = (uint8_t)(0x90u + i);
  }
  dma_request(&fx, UINT32_C(0x1030), UINT32_C(0x1000), UINT32_C(7), true);
  log = start_rsp(&fx);
  run_to(&fx, &log, 40u);
  T64_CHECK_INT(fx.machine->rsp.dma_beat_cursor, 0u);
  T64_CHECK_INT(fx.machine->rsp.retired_instructions, 12u);
  T64_CHECK_INT(fx.machine->rsp.pc, 0x030u);
  check_zero(&fx.machine->sp_imem[0x030], 8u, "C imem");
  T64_CHECK_INT(fx.machine->rsp_observed_outcome, T64_RSP_ATTEMPT_REFUSED);
  T64_CHECK_INT(fx.machine->rsp_observed_refusal_reason,
                T64_RSP_REFUSAL_ACTIVE_IMEM_WRITE);
  fx_destroy(&fx);

  /* C-prime: destination 0x038 does not cover PC 0x030: one stall, then the program runs. */
  if (!fx_create(&fx, NEW_ID)) {
    T64_CHECK(false);
    return;
  }
  fx.machine->ram[0x1000] = 0x24u;
  fx.machine->ram[0x1001] = 0x03u;
  fx.machine->ram[0x1002] = 0x00u;
  fx.machine->ram[0x1003] = 0x07u;
  fx.machine->ram[0x1004] = 0x00u;
  fx.machine->ram[0x1005] = 0x00u;
  fx.machine->ram[0x1006] = 0x00u;
  fx.machine->ram[0x1007] = 0x0du;
  dma_request(&fx, UINT32_C(0x1038), UINT32_C(0x1000), UINT32_C(7), true);
  log = start_rsp(&fx);
  run_to(&fx, &log, 13u);
  T64_CHECK_INT(fx.machine->rsp.retired_instructions, 12u);
  T64_CHECK_INT(fx.machine->rsp.stall_slots, 1u);
  T64_CHECK_INT(fx.machine->rsp.pc, 0x030u);
  run_to(&fx, &log, 16u);
  T64_CHECK_INT(fx.machine->rsp.retired_instructions, 15u);
  run_to(&fx, &log, 17u);
  T64_CHECK_INT(fx.machine->rsp.retired_instructions, 16u);
  T64_CHECK_INT(fx.machine->rsp.gpr[3], 7u);
  T64_CHECK_INT(fx.machine->rsp.pc, 0x040u);
  T64_CHECK_INT((fx.machine->rsp.sp_status & UINT32_C(3)), 3u);
  T64_CHECK_INT(fx.machine->rsp.stall_slots, 1u);
  T64_CHECK_INT(log.refused_ticks, 0u);
  fx_destroy(&fx);
}

static void case_delay_slot(void) {
  fixture fx;
  run_log log;

  if (!fx_create(&fx, NEW_ID)) {
    T64_CHECK(false);
    return;
  }
  put_nops(&fx, 0x000u, 0x02cu);
  T64_CHECK(put_word(&fx, 0x02cu, UINT32_C(0x10000014)));
  T64_CHECK(put_word(&fx, 0x030u, NOP));
  fx.machine->ram[0x1000] = 0x24u;
  fx.machine->ram[0x1001] = 0x03u;
  fx.machine->ram[0x1002] = 0x00u;
  fx.machine->ram[0x1003] = 0x09u;
  fx.machine->ram[0x1007] = 0x0du;
  dma_request(&fx, UINT32_C(0x1080), UINT32_C(0x1000), UINT32_C(7), true);
  log = start_rsp(&fx);
  run_to(&fx, &log, 12u);
  T64_CHECK_INT(fx.machine->rsp.retired_instructions, 12u);
  T64_CHECK(fx.machine->rsp.delay_slot_pending);
  run_to(&fx, &log, 13u);
  T64_CHECK_INT(fx.machine->rsp.retired_instructions, 12u);
  T64_CHECK(fx.machine->rsp.delay_slot_pending);
  T64_CHECK_INT(fx.machine->rsp.delay_target, 0x080u);
  T64_CHECK_INT(fx.machine->rsp.stall_slots, 1u);
  run_to(&fx, &log, 14u);
  T64_CHECK_INT(fx.machine->rsp.retired_instructions, 13u);
  T64_CHECK_INT(fx.machine->rsp.pc, 0x080u);
  run_to(&fx, &log, 15u);
  T64_CHECK_INT(fx.machine->rsp.stall_slots, 2u);
  run_to(&fx, &log, 17u);
  T64_CHECK_INT(fx.machine->rsp.gpr[3], 9u);
  T64_CHECK_INT(fx.machine->rsp.pc, 0x088u);
  T64_CHECK_INT(fx.machine->rsp.stall_slots, 2u);
  T64_CHECK_INT(log.stall_reason_seen[T64_RSP_STALL_BANK_CONFLICT], 1u);
  T64_CHECK_INT(log.refused_ticks, 0u);
  fx_destroy(&fx);
}

static void case_bound(void) {
  fixture fx;
  run_log log;
  uint32_t i;

  if (!fx_create(&fx, NEW_ID)) {
    T64_CHECK(false);
    return;
  }
  put_nops(&fx, 0x000u, 0x100u);
  for (i = 0u; i < 2048u; i++) {
    fx.machine->ram[0x1000u + i] = (uint8_t)(i * 7u + 3u);
  }
  dma_request(&fx, UINT32_C(0x1800), UINT32_C(0x1000), UINT32_C(0x7ff), true);
  log = start_rsp(&fx);
  run_to(&fx, &log, 268u);
  T64_CHECK_INT(fx.machine->rsp.retired_instructions, 12u);
  T64_CHECK_INT(fx.machine->rsp.stall_slots, 256u);
  run_to(&fx, &log, 269u);
  T64_CHECK_INT(fx.machine->rsp.retired_instructions, 13u);
  T64_CHECK_INT(fx.machine->rsp.stall_slots, 256u);
  T64_CHECK_INT(dma_bits(&fx), 0u);
  T64_CHECK_INT(log.refused_ticks, 0u);
  for (i = 0u; i < 2048u; i++) {
    if (fx.machine->sp_imem[0x800u + i] != (uint8_t)(i * 7u + 3u)) {
      fprintf(stderr, "E: imem byte %u differs\n", i);
      T64_CHECK(false);
      break;
    }
  }
  fx_destroy(&fx);
}

static void case_full_queue(void) {
  fixture fx;
  run_log log;
  uint32_t i;

  if (!fx_create(&fx, NEW_ID)) {
    T64_CHECK(false);
    return;
  }
  for (i = 0u; i < 0x18u; i++) {
    fx.machine->ram[0x1000u + i] = (uint8_t)(0x80u + i);
  }
  T64_CHECK(put_word(&fx, 0x000u, ADDIU(1, 0x210)));
  T64_CHECK(put_word(&fx, 0x004u, ADDIU(2, 0x1010)));
  T64_CHECK(put_word(&fx, 0x008u, ADDIU(3, 7)));
  T64_CHECK(put_word(&fx, 0x00cu, UINT32_C(0x40810000)));
  T64_CHECK(put_word(&fx, 0x010u, UINT32_C(0x40820800)));
  T64_CHECK(put_word(&fx, 0x014u, UINT32_C(0x40831000)));
  put_nops(&fx, 0x018u, 0x0b8u);
  T64_CHECK(put_word(&fx, 0x0b8u, BREAK));
  dma_request(&fx, UINT32_C(0x0200), UINT32_C(0x1000), UINT32_C(7), true);
  dma_request(&fx, UINT32_C(0x0208), UINT32_C(0x1008), UINT32_C(7), true);
  T64_CHECK_INT(dma_bits(&fx), SP_DMA_BUSY_BIT | SP_DMA_FULL_BIT);
  log = start_rsp(&fx);
  T64_CHECK(run_until_halt(&fx, &log, 400u));
  T64_CHECK_INT(log.refused_ticks, 0u);
  T64_CHECK(log.stall_reason_seen[STALL_DMA_QUEUE_FULL] >= 1u);
  T64_CHECK_INT(dma_bits(&fx), 0u);
  for (i = 0u; i < 0x18u; i++) {
    T64_CHECK_INT(fx.machine->sp_dmem[0x200u + i], 0x80u + i);
  }
  T64_CHECK_INT(fx.machine->rsp.pc, 0x0bcu);
  fx_destroy(&fx);
}

static void case_rsp_issued(void) {
  fixture fx;
  run_log log;
  uint32_t i;

  if (!fx_create(&fx, NEW_ID)) {
    T64_CHECK(false);
    return;
  }
  for (i = 0u; i < 32u; i++) {
    fx.machine->ram[0x2000u + i] = (uint8_t)(0xc0u + i);
  }
  T64_CHECK(put_word(&fx, 0x000u, ADDIU(1, 0x1800)));
  T64_CHECK(put_word(&fx, 0x004u, ADDIU(2, 0x2000)));
  T64_CHECK(put_word(&fx, 0x008u, ADDIU(3, 0x1f)));
  T64_CHECK(put_word(&fx, 0x00cu, UINT32_C(0x40810000)));
  T64_CHECK(put_word(&fx, 0x010u, UINT32_C(0x40820800)));
  T64_CHECK(put_word(&fx, 0x014u, UINT32_C(0x40831000)));
  T64_CHECK(put_word(&fx, 0x018u, UINT32_C(0x40043000)));
  T64_CHECK(put_word(&fx, 0x01cu, UINT32_C(0x1480fffe)));
  T64_CHECK(put_word(&fx, 0x020u, NOP));
  T64_CHECK(put_word(&fx, 0x024u, BREAK));
  log = start_rsp(&fx);
  T64_CHECK(run_until_halt(&fx, &log, 400u));
  T64_CHECK_INT(log.refused_ticks, 0u);
  T64_CHECK(log.stall_reason_seen[T64_RSP_STALL_BANK_CONFLICT] >= 1u);
  T64_CHECK_INT(fx.machine->rsp.gpr[4], 0u);
  T64_CHECK_INT(dma_bits(&fx), 0u);
  for (i = 0u; i < 32u; i++) {
    T64_CHECK_INT(fx.machine->sp_imem[0x800u + i], 0xc0u + i);
  }
  fx_destroy(&fx);
}

static void case_legacy_unchanged(void) {
  static const char *const ids[] = {LEGACY_SI_V2, LEGACY_FUNCTIONAL};
  size_t index;

  for (index = 0u; index < 2u; index++) {
    fixture fx;
    run_log log;

    if (!fx_create(&fx, ids[index])) {
      T64_CHECK(false);
      continue;
    }
    dma_request(&fx, UINT32_C(0x1800), UINT32_C(0x1000), UINT32_C(7), true);
    log = start_rsp(&fx);
    run_to(&fx, &log, 40u);
    T64_CHECK_INT(fx.machine->rsp.retired_instructions, 12u);
    T64_CHECK_INT(fx.machine->rsp.pc, 0x030u);
    T64_CHECK_INT(fx.machine->rsp.dma_beat_cursor, 0u);
    check_zero(&fx.machine->sp_imem[0x800], 8u, "legacy imem");
    T64_CHECK_INT(fx.machine->rsp_observed_outcome, T64_RSP_ATTEMPT_REFUSED);
    T64_CHECK_INT(fx.machine->rsp_observed_refusal_reason,
                  T64_RSP_REFUSAL_BANK_CONFLICT);
    T64_CHECK(log.refused_ticks > 0u);
    fx_destroy(&fx);
  }
}

static const struct {
  const char *name;
  void (*run)(void);
} cases[] = {
    {"skip-count", case_skip_count},
    {"dmem-out-store", case_dmem_out_store},
    {"active-pc", case_active_pc},
    {"delay-slot", case_delay_slot},
    {"bound", case_bound},
    {"full-queue", case_full_queue},
    {"rsp-issued", case_rsp_issued},
    {"legacy-unchanged", case_legacy_unchanged},
};

int main(int argc, char **argv) {
  size_t i;

  if (argc == 2 && strcmp(argv[1], "--list-cases") == 0) {
    for (i = 0u; i < sizeof cases / sizeof cases[0]; i++) {
      puts(cases[i].name);
    }
    return 0;
  }
  if (argc != 3 || strcmp(argv[1], "--case") != 0) {
    fputs("usage: test_rsp_dma_beat --list-cases | --case NAME\n", stderr);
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
