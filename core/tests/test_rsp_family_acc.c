/*
 * VSAR raw slices and the 48-bit accumulator rule on the v1.3 family (Phase 15, plan 15-07, VID-10 slot
 * P15-A and the family accumulator rule).
 *
 * Every instruction word, authored input and expected lane and accumulator value is copied from
 * docs/spec/rsp-family-accumulator-cases.md, which was committed (and its commit recorded in
 * docs/evidence/phase13-bases.txt) before this file existed. The row and its label are named in a comment at
 * each check. None of the numbers is recorded emulator output, and no word is copied from the pinned corpus.
 *
 * Cases (registered as unit.core.rsp-family.<case>):
 *   vsar-raw-slices  V1 (cited (secondary)), V1d and V1e (software policy), V2 (existing behaviour kept)
 *                    on si-v3-s32k
 *   acc48-multiply   M1, M1v, M2, M3, M4 and M5 (rule A1: cited, derived and software policy labels per
 *                    variant) on si-v3-s32k
 *   acc-legacy       L1a to L1e (existing behaviour kept) on si-v2-s32k and rsp-functional-v1
 *
 * usage: test_rsp_family_acc --list-cases | --case NAME
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "t64_internal.h"
#include "t64_test.h"

#define FAMILY_ID "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k"
#define LEGACY_SI_V2_ID "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k"
#define LEGACY_FUNCTIONAL_ID "ntsc-cart-4m-openipl3-rsp-functional-v1"

#define SP_STATUS_ADDRESS UINT32_C(0x04040010)
#define IMEM_BASE UINT32_C(0x04001000)
#define BREAK_WORD UINT32_C(0x0000000d)
#define RUN_TICK_LIMIT UINT64_C(200)

typedef struct {
  t64_host_allocator allocator;
  t64_machine *machine;
} fixture;

typedef struct {
  bool halted;
  bool refused;
  uint32_t refused_pc;
  uint32_t refusal_reason;
} run_result;

/* One named input lane of a row (section "Test rows", column "Named inputs"). */
typedef struct {
  uint8_t reg;
  uint8_t lane;
  uint16_t value;
} lane_value;

/* Expected register file of a row: the authored inputs with the row's changes applied. */
typedef struct {
  uint8_t vector[32][16];
  uint64_t accumulator[8];
} expected_state;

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

static void set_lane(uint8_t vector[16], uint32_t lane, uint16_t value) {
  vector[lane * 2u] = (uint8_t)(value >> 8);
  vector[lane * 2u + 1u] = (uint8_t)value;
}

static void set_vector(uint8_t vector[16], const uint16_t lanes[8]) {
  uint32_t lane;

  for (lane = 0u; lane < 8u; lane++) {
    set_lane(vector, lane, lanes[lane]);
  }
}

/* The authored inputs of the document (section "Authored inputs"), plus the row's named lanes. */
static void authored_state(expected_state *state, const lane_value *inputs, size_t count) {
  static const uint16_t v1[8] = {0x0000, 0xFFFF, 0x8000, 0x1234,
                                 0x5678, 0x9ABC, 0xDEF0, 0x0F0F};
  uint32_t lane;
  size_t i;

  memset(state, 0, sizeof *state);
  set_vector(state->vector[1], v1);
  for (lane = 0u; lane < 8u; lane++) {
    state->accumulator[lane] = UINT64_C(0xA000B000C000) + lane * UINT64_C(0x000100010001);
  }
  for (i = 0u; i < count; i++) {
    set_lane(state->vector[inputs[i].reg], inputs[i].lane, inputs[i].value);
  }
}

/* A halted RSP with clean state and a two-byte synthetic image (the style of the existing RSP tests),
 * then the authored inputs of the document. */
static bool fx_create(fixture *fx, const char *id, const lane_value *inputs, size_t count) {
  const t64_profile_descriptor *profile = NULL;
  t64_host_storage image = {0};
  expected_state authored;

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
  authored_state(&authored, inputs, count);
  memcpy(fx->machine->rsp.vector, authored.vector, sizeof authored.vector);
  memcpy(fx->machine->rsp.accumulator, authored.accumulator,
         sizeof authored.accumulator);
  memset(fx->machine->sp_dmem, 0, T64_SP_BANK_BYTES);
  return true;
}

static void fx_destroy(fixture *fx) {
  if (fx->machine != NULL) {
    t64_machine_destroy(fx->machine);
    fx->machine = NULL;
  }
}

/* The row's words at IMEM 0x000 upward, then BREAK. */
static void put_program(fixture *fx, const uint32_t *words, size_t count) {
  size_t i;

  for (i = 0u; i < count; i++) {
    T64_CHECK_INT(t64_machine_bus_write(fx->machine, IMEM_BASE + 4u * (uint32_t)i,
                                        4u, words[i]),
                  T64_STATUS_OK);
  }
  T64_CHECK_INT(t64_machine_bus_write(fx->machine, IMEM_BASE + 4u * (uint32_t)count,
                                      4u, BREAK_WORD),
                T64_STATUS_OK);
}

/* The host clears HALT, then the machine advances one tick at a time until the RSP halts or the first
 * refused fetch is observed. */
static run_result run_program(fixture *fx) {
  run_result result;
  uint64_t start = fx->machine->tick;

  memset(&result, 0, sizeof result);
  T64_CHECK_INT(t64_machine_bus_write(fx->machine, SP_STATUS_ADDRESS, 4u, UINT32_C(0x1)),
                T64_STATUS_OK);
  while (fx->machine->tick < start + RUN_TICK_LIMIT) {
    t64_stop_request request = T64_STOP_REQUEST_INIT(
        T64_STOP_GUEST_TICK, fx->machine->tick + UINT64_C(1));
    t64_stop_result stop = T64_STOP_RESULT_INIT;

    (void)t64_machine_advance(fx->machine, &request, &stop);
    if (fx->machine->rsp_observed_tick == fx->machine->tick &&
        fx->machine->rsp_observed_outcome == T64_RSP_ATTEMPT_REFUSED) {
      result.refused = true;
      result.refused_pc = fx->machine->rsp.pc;
      result.refusal_reason = fx->machine->rsp_observed_refusal_reason;
      return result;
    }
    if ((fx->machine->rsp.sp_status & T64_RSP_STATUS_HALT) != 0u) {
      result.halted = true;
      return result;
    }
  }
  return result;
}

static void check_state(const fixture *fx, const char *row, const expected_state *want) {
  const t64_rsp_state *rsp = &fx->machine->rsp;
  uint32_t reg;
  uint32_t lane;
  uint32_t byte;
  bool dmem_zero = true;

  for (reg = 0u; reg < 32u; reg++) {
    const bool same = memcmp(rsp->vector[reg], want->vector[reg], 16u) == 0;

    T64_CHECK(same);
    if (!same) {
      fprintf(stderr, "%s: v%u differs from the document\n", row, (unsigned)reg);
      for (lane = 0u; lane < 8u; lane++) {
        fprintf(stderr, "  lane %u observed %02x%02x expected %02x%02x\n", (unsigned)lane,
                rsp->vector[reg][lane * 2u], rsp->vector[reg][lane * 2u + 1u],
                want->vector[reg][lane * 2u], want->vector[reg][lane * 2u + 1u]);
      }
    }
  }
  for (lane = 0u; lane < 8u; lane++) {
    T64_CHECK(rsp->accumulator[lane] == want->accumulator[lane]);
    if (rsp->accumulator[lane] != want->accumulator[lane]) {
      fprintf(stderr, "%s: accumulator lane %u observed %012llx expected %012llx\n", row,
              (unsigned)lane, (unsigned long long)rsp->accumulator[lane],
              (unsigned long long)want->accumulator[lane]);
    }
  }
  T64_CHECK_INT(rsp->divider_input, 0u);
  T64_CHECK_INT(rsp->divider_result, 0u);
  T64_CHECK_INT(rsp->divider_high_valid, false);
  T64_CHECK_INT(rsp->vco, 0u);
  T64_CHECK_INT(rsp->vcc, 0u);
  T64_CHECK_INT(rsp->vce, 0u);
  for (byte = 0u; byte < T64_SP_BANK_BYTES; byte++) {
    if (fx->machine->sp_dmem[byte] != 0u) {
      dmem_zero = false;
    }
  }
  T64_CHECK(dmem_zero);
}

/* An accepted row: the RSP reaches the BREAK and halts with no refused fetch, and the state equals the
 * document's. */
static void accepted_row(const char *id, const char *row, const lane_value *inputs, size_t n_inputs,
                         const uint32_t *words, size_t count, const expected_state *want) {
  fixture fx;
  run_result result;

  if (!fx_create(&fx, id, inputs, n_inputs)) {
    T64_CHECK(false);
    return;
  }
  put_program(&fx, words, count);
  result = run_program(&fx);
  T64_CHECK(!result.refused);
  T64_CHECK(result.halted);
  if (result.refused) {
    fprintf(stderr, "%s on %s: refused at pc 0x%03x (refusal reason %u); the document expects "
                    "acceptance\n",
            row, id, (unsigned)result.refused_pc, (unsigned)result.refusal_reason);
  } else if (!result.halted) {
    fprintf(stderr, "%s on %s: the RSP did not halt within %llu ticks\n", row, id,
            (unsigned long long)RUN_TICK_LIMIT);
  } else {
    check_state(&fx, row, want);
  }
  fx_destroy(&fx);
}

/* A refused row: the first fetch is refused at PC 0x000 before any effect; nothing retires and the
 * state keeps the authored inputs. */
static void refused_row(const char *id, const char *row, uint32_t word) {
  fixture fx;
  run_result result;
  expected_state authored;

  if (!fx_create(&fx, id, NULL, 0u)) {
    T64_CHECK(false);
    return;
  }
  put_program(&fx, &word, 1u);
  result = run_program(&fx);
  T64_CHECK(result.refused);
  T64_CHECK_INT(result.refused_pc, 0u);
  T64_CHECK_INT(fx.machine->rsp.retired_instructions, 0u);
  if (!result.refused) {
    fprintf(stderr, "%s on %s: word 0x%08x was not refused (halted %d); the document expects a "
                    "refusal\n",
            row, id, (unsigned)word, (int)result.halted);
  }
  authored_state(&authored, NULL, 0u);
  check_state(&fx, row, &authored);
  fx_destroy(&fx);
}

/* Lanes 1..7 of an A1 row whose named inputs are zero there: accumulator 0. */
static void zero_accumulators(expected_state *want) {
  uint32_t lane;

  for (lane = 0u; lane < 8u; lane++) {
    want->accumulator[lane] = 0u;
  }
}

/* V2 (existing behaviour kept): vsar v9, v1, v0[e=0] = 0x4A000A5D. */
static void v2_row(const char *id, const char *row) {
  static const uint32_t words[] = {UINT32_C(0x4A000A5D)};
  static const uint16_t old_hi[8] = {0xA000, 0xA001, 0xA002, 0xA003,
                                     0xA004, 0xA005, 0xA006, 0xA007};
  static const uint64_t acc[8] = {
      UINT64_C(0x0000B000C000), UINT64_C(0xFFFFB001C001), UINT64_C(0x8000B002C002),
      UINT64_C(0x1234B003C003), UINT64_C(0x5678B004C004), UINT64_C(0x9ABCB005C005),
      UINT64_C(0xDEF0B006C006), UINT64_C(0x0F0FB007C007)};
  expected_state want;

  authored_state(&want, NULL, 0u);
  set_vector(want.vector[9], old_hi);
  memcpy(want.accumulator, acc, sizeof acc);
  accepted_row(id, row, NULL, 0u, words, 1u, &want);
}

static void case_vsar_raw_slices(void) {
  expected_state want;

  /* V1 (cited (secondary), S-A and S-M plus the include constants): raw 8, 9 and 10 read the high,
   * middle and low slices and write nothing; one machine. */
  {
    static const uint32_t words[] = {
        UINT32_C(0x4B00099D), /* vsar v6, v1, v0[e=8]  */
        UINT32_C(0x4B2009DD), /* vsar v7, v1, v0[e=9]  */
        UINT32_C(0x4B400A1D), /* vsar v8, v1, v0[e=10] */
    };
    uint32_t lane;

    authored_state(&want, NULL, 0u);
    for (lane = 0u; lane < 8u; lane++) {
      set_lane(want.vector[6], lane, (uint16_t)(0xA000u + lane));
      set_lane(want.vector[7], lane, (uint16_t)(0xB000u + lane));
      set_lane(want.vector[8], lane, (uint16_t)(0xC000u + lane));
    }
    accepted_row(FAMILY_ID, "V1", NULL, 0u, words, 3u, &want);
  }
  /* V1d, V1e (software policy): raw 11 and 15 still refuse on the family. */
  refused_row(FAMILY_ID, "V1d", UINT32_C(0x4B60099D));
  refused_row(FAMILY_ID, "V1e", UINT32_C(0x4BE0099D));
  /* V2 (existing behaviour kept). */
  v2_row(FAMILY_ID, "V2");
}

static void case_acc48_multiply(void) {
  expected_state want;

  /* M1 (A1: VMUDH and VMADH; the A2 normal chain): lane 0 = (-32)(32) + (0)(-16) = -1024. */
  {
    static const lane_value inputs[] = {
        {5, 0, 0xFFE0}, {5, 1, 0x0010}, {24, 0, 0x0000}, {24, 1, 0x0020},
        {29, 0, 0xFFF0}, {29, 1, 0xFFF0}, {29, 2, 0xFFF0}, {29, 3, 0xFFF0},
        {29, 4, 0xFFF0}, {29, 5, 0xFFF0}, {29, 6, 0xFFF0}, {29, 7, 0xFFF0}};
    static const uint32_t words[] = {
        UINT32_C(0x4B382CC7), /* vmudh v19, v5, v24[e=9]  */
        UINT32_C(0x4A1DC4CF), /* vmadh v19, v24, v29[e=0] */
    };
    static const uint16_t v19[8] = {0xFC00, 0, 0, 0, 0, 0, 0, 0};

    authored_state(&want, inputs, sizeof inputs / sizeof inputs[0]);
    set_vector(want.vector[19], v19);
    zero_accumulators(&want);
    want.accumulator[0] = UINT64_C(0xFFFFFC000000);
    accepted_row(FAMILY_ID, "M1", inputs, sizeof inputs / sizeof inputs[0], words, 2u, &want);

    /* M1v (A1 then V1): the integer and fraction halves of -1024. */
    {
      static const uint32_t words_v[] = {
          UINT32_C(0x4B382CC7), /* vmudh v19, v5, v24[e=9]  */
          UINT32_C(0x4A1DC4CF), /* vmadh v19, v24, v29[e=0] */
          UINT32_C(0x4B00049D), /* vsar v18, v0, v0[e=8]    */
          UINT32_C(0x4B2004DD), /* vsar v19, v0, v0[e=9]    */
      };
      static const uint16_t v18[8] = {0xFFFF, 0, 0, 0, 0, 0, 0, 0};

      set_vector(want.vector[18], v18);
      accepted_row(FAMILY_ID, "M1v", inputs, sizeof inputs / sizeof inputs[0], words_v, 4u,
                   &want);
    }
  }
  /* M2 (A1: VMUDH and VMADH with H-extract saturation): 196608 - 32768 = 0x28000. */
  {
    static const lane_value inputs[] = {
        {12, 0, 0x0100}, {13, 0, 0xFF00}, {20, 1, 0x0300}, {20, 3, 0x0080}};
    static const uint32_t words[] = {
        UINT32_C(0x4B346107), /* vmudh v4, v12, v20[e=9]  */
        UINT32_C(0x4B74690F), /* vmadh v4, v13, v20[e=11] */
    };
    static const uint16_t v4[8] = {0x7FFF, 0, 0, 0, 0, 0, 0, 0};

    authored_state(&want, inputs, sizeof inputs / sizeof inputs[0]);
    set_vector(want.vector[4], v4);
    zero_accumulators(&want);
    want.accumulator[0] = UINT64_C(0x000280000000);
    accepted_row(FAMILY_ID, "M2", inputs, sizeof inputs / sizeof inputs[0], words, 2u, &want);
  }
  /* M3 (A1: VMUDL, VMADM, VMADN, VMADH; the 32 by 32 pattern): 1.5 * -2.25 = -3.375. */
  {
    static const lane_value inputs[] = {
        {3, 0, 0x0001}, {4, 0, 0x8000}, {18, 7, 0xFFFD}, {19, 7, 0xC000}};
    static const uint32_t words[] = {
        UINT32_C(0x4BF32744), /* vmudl v29, v4, v19[e=15] */
        UINT32_C(0x4BF31F4D), /* vmadm v29, v3, v19[e=15] */
        UINT32_C(0x4BF2210E), /* vmadn v4, v4, v18[e=15]  */
        UINT32_C(0x4BF218CF), /* vmadh v3, v3, v18[e=15]  */
    };
    static const uint16_t v29[8] = {0x0001, 0, 0, 0, 0, 0, 0, 0};
    static const uint16_t v4[8] = {0xA000, 0, 0, 0, 0, 0, 0, 0};
    static const uint16_t v3[8] = {0xFFFC, 0, 0, 0, 0, 0, 0, 0};

    authored_state(&want, inputs, sizeof inputs / sizeof inputs[0]);
    set_vector(want.vector[29], v29);
    set_vector(want.vector[4], v4);
    set_vector(want.vector[3], v3);
    zero_accumulators(&want);
    want.accumulator[0] = UINT64_C(0xFFFFFFFCA000);
    accepted_row(FAMILY_ID, "M3", inputs, sizeof inputs / sizeof inputs[0], words, 4u, &want);
  }
  /* M4 (A1: VMUDN, VMADL, VMADN; L-extract in range derived, out of range software policy). */
  {
    static const lane_value inputs[] = {
        {7, 0, 0xFFFF}, {7, 1, 0xFFFF}, {8, 0, 0x7FFF}, {8, 1, 0x8000}};
    static const uint32_t words[] = {
        UINT32_C(0x4A083986), /* vmudn v6, v7, v8[e=0]  */
        UINT32_C(0x4A073A8C), /* vmadl v10, v7, v7[e=0] */
        UINT32_C(0x4A083ACE), /* vmadn v11, v7, v8[e=0] */
    };
    static const uint16_t v6[8] = {0x8001, 0x8000, 0, 0, 0, 0, 0, 0};
    static const uint16_t v10[8] = {0x7FFF, 0x7FFE, 0, 0, 0, 0, 0, 0};
    static const uint16_t v11[8] = {0xFFFF, 0x0000, 0, 0, 0, 0, 0, 0};

    authored_state(&want, inputs, sizeof inputs / sizeof inputs[0]);
    set_vector(want.vector[6], v6);
    set_vector(want.vector[10], v10);
    set_vector(want.vector[11], v11);
    zero_accumulators(&want);
    want.accumulator[0] = UINT64_C(0x0000FFFE0000);
    want.accumulator[1] = UINT64_C(0xFFFF0001FFFE);
    accepted_row(FAMILY_ID, "M4", inputs, sizeof inputs / sizeof inputs[0], words, 3u, &want);
  }
  /* M5 (A1: VMUDM and VMADM). */
  {
    static const lane_value inputs[] = {{13, 0, 0xFFFF}, {15, 0, 0x7FFF}, {14, 0, 0xFFFF}};
    static const uint32_t words[] = {
        UINT32_C(0x4A0E6B05), /* vmudm v12, v13, v14[e=0] */
        UINT32_C(0x4A0E7B0D), /* vmadm v12, v15, v14[e=0] */
    };
    static const uint16_t v12[8] = {0x7FFD, 0, 0, 0, 0, 0, 0, 0};

    authored_state(&want, inputs, sizeof inputs / sizeof inputs[0]);
    set_vector(want.vector[12], v12);
    zero_accumulators(&want);
    want.accumulator[0] = UINT64_C(0x00007FFD8002);
    accepted_row(FAMILY_ID, "M5", inputs, sizeof inputs / sizeof inputs[0], words, 2u, &want);
  }
}

static void case_acc_legacy(void) {
  static const char *const ids[] = {LEGACY_SI_V2_ID, LEGACY_FUNCTIONAL_ID};
  static const uint16_t all_8000[8] = {0x8000, 0x8000, 0x8000, 0x8000,
                                       0x8000, 0x8000, 0x8000, 0x8000};
  expected_state want;
  size_t i;
  uint32_t lane;

  for (i = 0u; i < sizeof ids / sizeof ids[0]; i++) {
    /* L1a, L1b (existing behaviour kept): raw 8 and raw 10 refuse before any effect. */
    refused_row(ids[i], "L1a", UINT32_C(0x4B00099D));
    refused_row(ids[i], "L1b", UINT32_C(0x4B400A1D));
    /* L1c (existing behaviour kept): M1's words under the guide-transcribed rows. */
    {
      static const lane_value inputs[] = {
          {5, 0, 0xFFE0}, {5, 1, 0x0010}, {24, 0, 0x0000}, {24, 1, 0x0020},
          {29, 0, 0xFFF0}, {29, 1, 0xFFF0}, {29, 2, 0xFFF0}, {29, 3, 0xFFF0},
          {29, 4, 0xFFF0}, {29, 5, 0xFFF0}, {29, 6, 0xFFF0}, {29, 7, 0xFFF0}};
      static const uint32_t words[] = {UINT32_C(0x4B382CC7), UINT32_C(0x4A1DC4CF)};

      authored_state(&want, inputs, sizeof inputs / sizeof inputs[0]);
      set_vector(want.vector[19], all_8000);
      for (lane = 2u; lane < 8u; lane++) {
        want.accumulator[lane] = (UINT64_C(0xA000) + lane) << 32;
      }
      want.accumulator[0] = UINT64_C(0xA000FFFF0000);
      want.accumulator[1] = UINT64_C(0xA001FFFF0000);
      accepted_row(ids[i], "L1c", inputs, sizeof inputs / sizeof inputs[0], words, 2u, &want);
    }
    /* L1d (existing behaviour kept): M3's words under the guide-transcribed rows. */
    {
      static const lane_value inputs[] = {
          {3, 0, 0x0001}, {4, 0, 0x8000}, {18, 7, 0xFFFD}, {19, 7, 0xC000}};
      static const uint32_t words[] = {UINT32_C(0x4BF32744), UINT32_C(0x4BF31F4D),
                                       UINT32_C(0x4BF2210E), UINT32_C(0x4BF218CF)};

      authored_state(&want, inputs, sizeof inputs / sizeof inputs[0]);
      set_vector(want.vector[29], all_8000);
      set_vector(want.vector[4], all_8000);
      set_vector(want.vector[3], all_8000);
      for (lane = 1u; lane < 8u; lane++) {
        want.accumulator[lane] = (UINT64_C(0xA000) + lane) << 32;
      }
      want.accumulator[0] = UINT64_C(0xA000FFFEA000);
      accepted_row(ids[i], "L1d", inputs, sizeof inputs / sizeof inputs[0], words, 4u, &want);
    }
    /* L1e (existing behaviour kept): V2. */
    v2_row(ids[i], "L1e");
  }
}

static const struct {
  const char *name;
  void (*run)(void);
} cases[] = {
    {"vsar-raw-slices", case_vsar_raw_slices},
    {"acc48-multiply", case_acc48_multiply},
    {"acc-legacy", case_acc_legacy},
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
    fputs("usage: test_rsp_family_acc --list-cases | --case NAME\n", stderr);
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
