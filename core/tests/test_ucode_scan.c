/* Core probe of every distinct instruction word of the three pinned microcode text segments
 * (plan 13-06, UCODE-03).
 *
 * The scan driver (scripts/ucode-scan.py --extract) writes the distinct words, one lowercase hex
 * word per line, to the file named by T64_UCODE_WORDS (an ignored path under the build tree). For
 * each word this probe resets the machine of the target profile, places the word at instruction
 * memory offset 0 with a BREAK word after it, starts the RSP, issues one tick and records the
 * attempt outcome and refusal reason as "word<TAB>accepted|refused<TAB>reason" in the file named
 * by T64_UCODE_PROBE_OUT. The two inputs probed first are authored controls built from fields
 * (one supported vector word and one VSAR form the profile refuses): their results are asserted
 * before the corpus words are probed, so a probe that cannot tell the two apart fails loudly.
 *
 * What the core refuses is legitimately observed here; naming and justifying a refusal is the
 * job of the authored table and the ledger, never of this file. No corpus word is written in this
 * source: the only literal words are the BREAK word and the two constructed control words'
 * constants. */
#include "t64_internal.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PROBE_PROFILE "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k"

typedef struct {
  t64_host_allocator allocator;
  t64_machine *machine;
} probe_fixture;

static bool probe_allocate(void *context, size_t size, size_t alignment,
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

static void probe_release(void *context, t64_host_storage storage) {
  (void)context;
  free(storage.data);
}

static bool probe_create(probe_fixture *fixture) {
  const t64_profile_descriptor *profile = NULL;
  t64_host_storage image = {0};

  (void)memset(fixture, 0, sizeof *fixture);
  fixture->allocator = (t64_host_allocator)T64_HOST_ALLOCATOR_INIT(
      probe_allocate, probe_release, NULL);
  if (t64_profile_lookup(PROBE_PROFILE, &profile) != T64_STATUS_OK ||
      profile == NULL ||
      t64_machine_create(
          &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(
              &fixture->allocator, profile),
          &fixture->machine) != T64_STATUS_OK ||
      fixture->machine == NULL || !probe_allocate(NULL, 2u, 1u, &image)) {
    return false;
  }
  ((uint8_t *)image.data)[0] = UINT8_C(0x12);
  ((uint8_t *)image.data)[1] = UINT8_C(0x34);
  fixture->machine->image_storage = image;
  fixture->machine->image_length = 2u;
  fixture->machine->has_image = true;
  return true;
}

/* A COP2 vector-format word built from its fields (element 24..21, vt 20..16, destination or vs
 * 15..11, vd 10..6, function 5..0). */
static uint32_t encode_vector(uint32_t element, uint32_t vt, uint32_t vs,
                              uint32_t vd, uint32_t function) {
  return (UINT32_C(0x12) << 26) | (UINT32_C(1) << 25) |
         ((element & UINT32_C(0x0f)) << 21) | (vt << 16) | (vs << 11) |
         (vd << 6) | function;
}

static const char *reason_name(uint32_t reason) {
  switch (reason) {
  case T64_RSP_REFUSAL_NONE: return "none";
  case T64_RSP_REFUSAL_RUNNING_PC_WRITE: return "running-pc-write";
  case T64_RSP_REFUSAL_ACTIVE_IMEM_WRITE: return "active-imem-write";
  case T64_RSP_REFUSAL_ASYNC_HALT: return "async-halt";
  case T64_RSP_REFUSAL_SINGLE_STEP_IN_FLIGHT: return "single-step-in-flight";
  case T64_RSP_REFUSAL_BANK_CONFLICT: return "bank-conflict";
  case T64_RSP_REFUSAL_UNSUPPORTED_OPCODE: return "unsupported-opcode";
  case T64_RSP_REFUSAL_DMA_QUEUE_FULL: return "dma-queue-full";
  case T64_RSP_REFUSAL_DMA_SPAN: return "dma-span";
  case T64_RSP_REFUSAL_DP_UNAVAILABLE: return "dp-unavailable";
  case T64_RSP_REFUSAL_CP0_READ_ONLY: return "cp0-read-only";
  case T64_RSP_REFUSAL_CP0_INVALID_VALUE: return "cp0-invalid-value";
  case T64_RSP_REFUSAL_DMA_TOKEN_EXHAUSTED: return "dma-token-exhausted";
  default: return "other";
  }
}

/* Probe one word. Returns false on a setup failure; *refused and *reason describe the attempt. */
static bool probe_word(probe_fixture *fixture, uint32_t word, bool *refused,
                       uint32_t *reason) {
  /* the authored BREAK word after the probed word (SPECIAL function 0x0d) */
  const uint32_t break_word = UINT32_C(0x0000000d);
  t64_machine *machine = fixture->machine;
  t64_stop_request request =
      T64_STOP_REQUEST_INIT(T64_STOP_GUEST_TICK, UINT64_C(1));
  t64_stop_result result = T64_STOP_RESULT_INIT;

  t64_machine_reset_execution_state(machine);
  (void)memset(&machine->rsp, 0, sizeof machine->rsp);
  (void)memset(&machine->cpu, 0, sizeof machine->cpu);
  (void)memset(machine->sp_dmem, 0, sizeof machine->sp_dmem);
  (void)memset(machine->sp_imem, 0, sizeof machine->sp_imem);
  machine->rsp.sp_status = UINT32_C(1); /* halted until started */
  machine->sp_imem[0] = (uint8_t)(word >> 24);
  machine->sp_imem[1] = (uint8_t)(word >> 16);
  machine->sp_imem[2] = (uint8_t)(word >> 8);
  machine->sp_imem[3] = (uint8_t)word;
  machine->sp_imem[4] = (uint8_t)(break_word >> 24);
  machine->sp_imem[5] = (uint8_t)(break_word >> 16);
  machine->sp_imem[6] = (uint8_t)(break_word >> 8);
  machine->sp_imem[7] = (uint8_t)break_word;
  if (t64_rsp_start(machine) != T64_STATUS_OK ||
      t64_machine_advance(machine, &request, &result) != T64_STATUS_OK ||
      result.tick != UINT64_C(1)) {
    return false;
  }
  if (machine->rsp_observed_outcome == T64_RSP_ATTEMPT_RETIRED) {
    *refused = false;
    *reason = T64_RSP_REFUSAL_NONE;
    return true;
  }
  if (machine->rsp_observed_outcome == T64_RSP_ATTEMPT_REFUSED) {
    *refused = true;
    *reason = machine->rsp_observed_refusal_reason;
    return true;
  }
  return false;
}

static bool controls(probe_fixture *fixture) {
  bool refused = false;
  uint32_t reason = 0u;
  /* a supported vector add (function 0x10, element 0) must retire */
  const uint32_t known_accepted = encode_vector(0u, 2u, 1u, 3u, UINT32_C(0x10));
  /* VSAR (function 0x1d) with raw element 11: a form the profile refuses (raw 8 to 10 are accepted on
   * the v1.3 family since plan 15-07, docs/spec/rsp-family-accumulator-cases.md rows V1 and V1d) */
  const uint32_t known_refused = encode_vector(11u, 0u, 0u, 3u, UINT32_C(0x1d));

  if (!probe_word(fixture, known_accepted, &refused, &reason) || refused) {
    (void)fprintf(stderr, "control: the known supported word was not accepted\n");
    return false;
  }
  if (!probe_word(fixture, known_refused, &refused, &reason) || !refused ||
      reason != T64_RSP_REFUSAL_UNSUPPORTED_OPCODE) {
    (void)fprintf(stderr,
                  "control: the known refused VSAR raw element 11 was not refused as an "
                  "unsupported opcode\n");
    return false;
  }
  return true;
}

int main(void) {
  const char *words_path = getenv("T64_UCODE_WORDS");
  const char *out_path = getenv("T64_UCODE_PROBE_OUT");
  probe_fixture fixture;
  FILE *in;
  FILE *out;
  char line[64];
  unsigned long count = 0u;
  unsigned long refused_count = 0u;

  if (words_path == NULL || out_path == NULL) {
    (void)fprintf(stderr, "T64_UCODE_WORDS and T64_UCODE_PROBE_OUT must be set\n");
    return 2;
  }
  if (!probe_create(&fixture)) {
    (void)fprintf(stderr, "probe profile setup failed\n");
    return 1;
  }
  if (!controls(&fixture)) {
    t64_machine_destroy(fixture.machine);
    return 1;
  }
  in = fopen(words_path, "r");
  out = fopen(out_path, "w");
  if (in == NULL || out == NULL) {
    (void)fprintf(stderr, "cannot open the probe input or output file\n");
    if (in != NULL) {
      (void)fclose(in);
    }
    if (out != NULL) {
      (void)fclose(out);
    }
    t64_machine_destroy(fixture.machine);
    return 2;
  }
  while (fgets(line, (int)sizeof line, in) != NULL) {
    char *end = NULL;
    unsigned long word = strtoul(line, &end, 16);
    bool refused = false;
    uint32_t reason = 0u;

    if (end == line) {
      continue;
    }
    if (!probe_word(&fixture, (uint32_t)word, &refused, &reason)) {
      (void)fprintf(stderr, "probe setup or advance failure on a corpus word\n");
      (void)fclose(in);
      (void)fclose(out);
      t64_machine_destroy(fixture.machine);
      return 1;
    }
    (void)fprintf(out, "%08lx\t%s\t%s\n", word, refused ? "refused" : "accepted",
                  reason_name(reason));
    count++;
    refused_count += refused ? 1u : 0u;
  }
  (void)fclose(in);
  (void)fclose(out);
  t64_machine_destroy(fixture.machine);
  (void)printf("ucode probe: %lu distinct words probed, %lu refused\n", count, refused_count);
  return count == 0u ? 1 : 0;
}
