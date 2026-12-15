/*
 * Destination element fields 8 to 15 for VMOV, VRCP, VRCPL and VRCPH, and LDV element 4, on the v1.3 family
 * (Phase 15, plan 15-06, VID-10 slots P15-B and P15-C).
 *
 * Every instruction word, authored input and expected lane, latch and accumulator value is copied from
 * docs/spec/rsp-family-decode-cases.md, which was committed (and its commit recorded in
 * docs/evidence/phase13-bases.txt) before this file existed. The row and its label are named in a comment at
 * each check. None of the numbers is recorded emulator output, and no word is copied from the pinned corpus.
 *
 * Cases (registered as unit.core.rsp-family.<case>):
 *   dest-bits       B1a, B1b, B1c (cited (secondary)), W1 to W4 of B2 (cited; divider values existing
 *                   behaviour kept), B3a, B3b, B3c (software policy) on si-v3-s32k
 *   ldv-element4    C1 (cited (secondary)), C2a, C2b, C2c (software policy) on si-v3-s32k
 *   decode-legacy   L1a to L1d (existing behaviour kept) on si-v2-s32k and rsp-functional-v1
 *
 * usage: test_rsp_family_decode --list-cases | --case NAME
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

/* Expected register file of a row: the authored inputs with the row's changes applied. */
typedef struct {
  uint8_t vector[32][16];
  uint64_t accumulator[8];
  uint32_t divider_input;
  uint32_t divider_result;
  bool divider_high_valid;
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

/* The authored inputs of the document (section "Authored inputs"). */
static void authored_state(expected_state *state) {
  static const uint16_t v1[8] = {0x0000, 0xFFFF, 0x8000, 0x1234,
                                 0x5678, 0x9ABC, 0xDEF0, 0x0F0F};
  uint32_t lane;
  uint32_t byte;

  memset(state, 0, sizeof *state);
  for (lane = 0u; lane < 8u; lane++) {
    set_lane(state->vector[1], lane, v1[lane]);
    set_lane(state->vector[2], lane, (uint16_t)(0xA000u + lane));
    set_lane(state->vector[3], lane, (uint16_t)(0xB000u + lane));
    set_lane(state->vector[4], lane, (uint16_t)(0xC000u + lane));
    state->accumulator[lane] = UINT64_C(0x111122223330) + lane;
  }
  for (byte = 0u; byte < 16u; byte++) {
    state->vector[5][byte] = (uint8_t)(0x50u + byte);
  }
}

static void authored_dmem(uint8_t dmem[T64_SP_BANK_BYTES]) {
  uint32_t i;

  memset(dmem, 0, T64_SP_BANK_BYTES);
  for (i = 0u; i < 8u; i++) {
    dmem[0x010u + i] = (uint8_t)(0xD0u + i);
  }
}

/* A halted RSP with clean state and a two-byte synthetic image (the style of the existing RSP tests),
 * then the authored inputs of the document. */
static bool fx_create(fixture *fx, const char *id) {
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
  authored_state(&authored);
  memcpy(fx->machine->rsp.vector, authored.vector, sizeof authored.vector);
  memcpy(fx->machine->rsp.accumulator, authored.accumulator,
         sizeof authored.accumulator);
  authored_dmem(fx->machine->sp_dmem);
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
  uint8_t dmem[T64_SP_BANK_BYTES];
  uint32_t reg;
  uint32_t lane;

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
  T64_CHECK_INT(rsp->divider_input, want->divider_input);
  T64_CHECK_INT(rsp->divider_result, want->divider_result);
  T64_CHECK_INT(rsp->divider_high_valid, want->divider_high_valid);
  T64_CHECK_INT(rsp->vco, 0u);
  T64_CHECK_INT(rsp->vcc, 0u);
  T64_CHECK_INT(rsp->vce, 0u);
  authored_dmem(dmem);
  T64_CHECK(memcmp(fx->machine->sp_dmem, dmem, sizeof dmem) == 0);
}

/* An accepted row: the RSP reaches the BREAK and halts with no refused fetch, and the state equals the
 * document's. */
static void accepted_row(const char *id, const char *row, const uint32_t *words, size_t count,
                         const expected_state *want) {
  fixture fx;
  run_result result;

  if (!fx_create(&fx, id)) {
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

  if (!fx_create(&fx, id)) {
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
  authored_state(&authored);
  check_state(&fx, row, &authored);
  fx_destroy(&fx);
}

/* A decoder-acceptance row: the instruction retires and the program halts. The
 * exact divider arithmetic is covered by unit.core.rsp-divider. */
static void accepted_only(const char *id, const char *row, uint32_t word) {
  fixture fx;
  run_result result;

  if (!fx_create(&fx, id)) {
    T64_CHECK(false);
    return;
  }
  put_program(&fx, &word, 1u);
  result = run_program(&fx);
  T64_CHECK(!result.refused);
  T64_CHECK(result.halted);
  if (result.refused) {
    fprintf(stderr,
            "%s on %s: refused at pc 0x%03x (refusal reason %u); the refined "
            "document expects acceptance\n",
            row, id, (unsigned)result.refused_pc,
            (unsigned)result.refusal_reason);
  }
  fx_destroy(&fx);
}

static void case_dest_bits(void) {
  expected_state want;
  uint32_t lane;

  /* B1a (cited (secondary)): vmov v2[de=8], v1[e=11] = 0x4B6140B3; lane 0 of v2 = v1 lane 3. */
  {
    static const uint32_t words[] = {UINT32_C(0x4B6140B3)};
    authored_state(&want);
    set_lane(want.vector[2], 0u, 0x1234);
    want.accumulator[0] = UINT64_C(0x111122221234);
    accepted_row(FAMILY_ID, "B1a", words, 1u, &want);
  }
  /* B1b (cited (secondary)): vmov v2[de=14], v1[e=0] = 0x4A0170B3; lane 6 of v2 = v1 lane 6. */
  {
    static const uint32_t words[] = {UINT32_C(0x4A0170B3)};
    authored_state(&want);
    set_lane(want.vector[2], 6u, 0xDEF0);
    want.accumulator[6] = UINT64_C(0x11112222DEF0);
    accepted_row(FAMILY_ID, "B1b", words, 1u, &want);
  }
  /* B1c (cited (secondary)): vmov v3[de=15], v1[e=5] = 0x4AA178F3; lane 7 of v3 = v1 lane 5. */
  {
    static const uint32_t words[] = {UINT32_C(0x4AA178F3)};
    authored_state(&want);
    set_lane(want.vector[3], 7u, 0x9ABC);
    want.accumulator[7] = UINT64_C(0x111122229ABC);
    accepted_row(FAMILY_ID, "B1c", words, 1u, &want);
  }
  /* B2 W1 to W4 (cited (secondary); divider values existing behaviour kept), one machine. */
  {
    static const uint32_t words[] = {
        UINT32_C(0x4B014930), /* W1 vrcp  v4[de=9],  v1[e=8]  */
        UINT32_C(0x4B217932), /* W2 vrcph v4[de=15], v1[e=9]  */
        UINT32_C(0x4B415131), /* W3 vrcpl v4[de=10], v1[e=10] */
        UINT32_C(0x4B616132), /* W4 vrcph v4[de=12], v1[e=11] */
    };
    authored_state(&want);
    set_lane(want.vector[4], 1u, 0xFFFF); /* W1: low half of 0x7FFFFFFF */
    set_lane(want.vector[4], 7u, 0x7FFF); /* W2: high half of 0x7FFFFFFF */
    set_lane(want.vector[4], 2u, 0x0000); /* W3: low half of 0xFFFF0000 */
    set_lane(want.vector[4], 4u, 0xFFFF); /* W4: high half of 0xFFFF0000 */
    for (lane = 0u; lane < 8u; lane++) {
      want.accumulator[lane] = UINT64_C(0x111122221234); /* W4 source in every low slice */
    }
    want.divider_input = UINT32_C(0x1234);
    want.divider_result = UINT32_C(0xFFFF0000);
    want.divider_high_valid = true;
    accepted_row(FAMILY_ID, "B2", words, 4u, &want);
  }
  /* B3a, B3b (software policy): still refused on the family. B3c is refined
   * by plan 23-16: the retail graphics task executes VRSQ/VRSQH with a high
   * destination element, so the family accepts it and writes lane field & 7. */
  refused_row(FAMILY_ID, "B3a", UINT32_C(0x4B6180B3));
  refused_row(FAMILY_ID, "B3b", UINT32_C(0x4B018130));
  accepted_only(FAMILY_ID, "B3c", UINT32_C(0x4B014134));
}

static void case_ldv_element4(void) {
  expected_state want;
  static const uint8_t loaded[16] = {0x50, 0x51, 0x52, 0x53, 0xD0, 0xD1, 0xD2, 0xD3,
                                     0xD4, 0xD5, 0xD6, 0xD7, 0x5C, 0x5D, 0x5E, 0x5F};

  /* C1 (cited (secondary)): ldv v5[e=4], 2(r0) = 0xC8051A02; DMEM 0x010..0x017 into bytes 4..11. */
  {
    static const uint32_t words[] = {UINT32_C(0xC8051A02)};
    authored_state(&want);
    memcpy(want.vector[5], loaded, sizeof loaded);
    accepted_row(FAMILY_ID, "C1", words, 1u, &want);
  }
  /* C2a, C2b, C2c (software policy): still refused on the family. */
  refused_row(FAMILY_ID, "C2a", UINT32_C(0xC8051E02));
  refused_row(FAMILY_ID, "C2b", UINT32_C(0xC8051902));
  refused_row(FAMILY_ID, "C2c", UINT32_C(0xE8051A02));
}

static void case_decode_legacy(void) {
  static const char *const ids[] = {LEGACY_SI_V2_ID, LEGACY_FUNCTIONAL_ID};
  expected_state want;
  size_t i;

  for (i = 0u; i < sizeof ids / sizeof ids[0]; i++) {
    /* L1a, L1b, L1c (existing behaviour kept): refused before any effect. */
    refused_row(ids[i], "L1a", UINT32_C(0x4B6140B3));
    refused_row(ids[i], "L1b", UINT32_C(0x4B014930));
    refused_row(ids[i], "L1c", UINT32_C(0xC8051A02));
    /* L1d (existing behaviour kept): vmov v2[de=0], v1[e=11] = 0x4B6100B3, the B1a result. */
    {
      static const uint32_t words[] = {UINT32_C(0x4B6100B3)};
      authored_state(&want);
      set_lane(want.vector[2], 0u, 0x1234);
      want.accumulator[0] = UINT64_C(0x111122221234);
      accepted_row(ids[i], "L1d", words, 1u, &want);
    }
  }
}

static const struct {
  const char *name;
  void (*run)(void);
} cases[] = {
    {"dest-bits", case_dest_bits},
    {"ldv-element4", case_ldv_element4},
    {"decode-legacy", case_decode_legacy},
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
    fputs("usage: test_rsp_family_decode --list-cases | --case NAME\n", stderr);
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
