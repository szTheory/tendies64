/*
 * Mixer observer (Phase 14, plan 14-03, AUD-04 and AUD-05).
 *
 * Runs one of the two authored mixer ROMs (fixtures/qmix, built by plan 14-02) on a named profile,
 * advancing the machine one guest tick at a time and draining the AI packets through the public
 * observer API (t64_audio_info, t64_audio_copy) after every tick, so the packet queue never holds
 * the machine back. Every tick it samples, independently of the guest's own records: every SP DMA
 * descriptor that becomes active (bank, destination, length, RDRAM span, RSP PC and halt state),
 * every JR or JALR the RSP retires (its PC and target), every refused RSP attempt (count and reason
 * kind), the RSP halt transitions, every AI descriptor activation (the start from idle and every
 * promotion) with the MI AI pending bit at that tick, and the VER-07 in-flight classes. After the
 * completion break it reads the output buffers, the neighbors of the unaligned buffer, the
 * settings-block positions and the DMEM filter state directly from the machine, and writes ONE
 * results record (JSON) under the path given by --out. fixtures/qmix/qmix_judge.py judges it.
 * This file holds no expectation: it never decides pass or fail.
 *
 * No instruction word is written to the record: a refusal is recorded by tick, PC and reason kind.
 *
 * Arguments: --rom PATH --profile ID --out FILE [--budget TICKS]
 * The addresses below are authored copies of fixtures/qmix/qmix_layout.inc (MX_PHYS_*, R_*,
 * MX_DMEM_XVOL_L); the judge cross-checks nothing against them, it reads the record.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "t64_internal.h"

/* fixtures/qmix/qmix_layout.inc: MX_PHYS_RESULTS and the results block extent (R_XVOL + 128). */
#define QM_PHYS_RESULTS UINT32_C(0x00180000)
#define QM_RESULTS_BYTES 0x500u
/* MX_PHYS_OUT0 to MX_PHYS_OUT3, MX_PHYS_OUTU and MX_BUF_BYTES. */
#define QM_OUT_COUNT 5u
#define QM_BUF_BYTES 160u
#define QM_PHYS_OUTU UINT32_C(0x00110804)
/* MX_PHYS_S1, MX_PHYS_S2, MX_PHYS_S2U, MX_PHYS_S3; MX_RECORDS_OFFSET, MX_RECORD_BYTES, MX_WAVE_COUNT. */
#define QM_SETTINGS_COUNT 4u
#define QM_RECORDS_OFFSET 128u
#define QM_RECORD_BYTES 24u
#define QM_POSITION_WORDS 9u
/* MX_DMEM_XVOL_L (left 64 bytes, then right at MX_DMEM_XVOL_R = 0x290). */
#define QM_DMEM_XVOL_L 0x250u
#define QM_DMEM_XVOL_R 0x290u
#define QM_XVOL_SIDE_BYTES 64u

#define DEFAULT_BUDGET UINT64_C(100000000)
#define MAX_SP_DMA 4096u
#define MAX_JR 256u
#define MAX_HALTS 64u
#define MAX_PACKETS 16u
#define MAX_ACTIVATIONS 16u
#define MAX_REFUSAL_KINDS 16u
#define ROM_CAPACITY (1u << 20)

static const uint32_t out_addresses[QM_OUT_COUNT] = {
    UINT32_C(0x00110000), UINT32_C(0x00110200), UINT32_C(0x00110400),
    UINT32_C(0x00110600), QM_PHYS_OUTU};
static const char *const out_names[QM_OUT_COUNT] = {"OUT0", "OUT1", "OUT2",
                                                    "OUT3", "OUTU"};
static const uint32_t settings_addresses[QM_SETTINGS_COUNT] = {
    UINT32_C(0x00102000), UINT32_C(0x00102400), UINT32_C(0x00102800),
    UINT32_C(0x00102C00)};
static const char *const settings_names[QM_SETTINGS_COUNT] = {"S1", "S2", "S2U",
                                                              "S3"};

typedef struct {
  uint64_t tick;
  bool imem;
  bool dram_to_sp;
  uint32_t internal_start;
  uint32_t payload_bytes;
  uint32_t dram_start;
  uint32_t dram_end;
  uint32_t rsp_pc;
  bool rsp_halted;
  uint64_t pc_covered_running_ticks;
} sp_dma_rec;

typedef struct {
  uint32_t pc;
  uint32_t target;
  uint64_t count;
  uint64_t first_tick;
} jr_rec;

typedef struct {
  uint64_t tick;
  uint32_t pc;
  uint32_t status;
  uint32_t outcome;
  uint32_t refusal_reason;
} halt_rec;

typedef struct {
  uint64_t tick;
  uint64_t sequence;
  uint32_t address;
  uint32_t length;
  bool from_idle;
  bool mi_ai_pending;
  uint32_t descriptor_count;
} activation_rec;

typedef struct {
  uint64_t sequence;
  uint64_t first_sample_index;
  uint64_t first_tick;
  uint64_t last_tick;
  uint32_t frame_count;
  uint64_t rate_numerator;
  uint64_t rate_denominator;
  uint32_t channels;
  uint32_t bits_per_sample;
  uint32_t encoding;
  uint64_t byte_length;
  size_t copied;
  uint8_t *bytes;
} packet_rec;

typedef struct {
  uint64_t ticks;
  uint64_t first;
  uint64_t last;
} class_rec;

static bool allocate(void *context, size_t size, size_t alignment,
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

static void release(void *context, t64_host_storage storage) {
  (void)context;
  free(storage.data);
}

static uint32_t ram_word(const t64_machine *machine, uint32_t physical) {
  const uint8_t *p = machine->ram + physical;

  return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
         ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

static void print_hex(FILE *out, const uint8_t *bytes, size_t count) {
  size_t i;

  fputc('"', out);
  for (i = 0u; i < count; i++) {
    fprintf(out, "%02x", bytes[i]);
  }
  fputc('"', out);
}

static bool read_rom(const char *path, uint8_t *bytes, size_t *length_out) {
  FILE *file = fopen(path, "rb");
  size_t length;

  if (file == NULL) {
    return false;
  }
  length = fread(bytes, 1u, ROM_CAPACITY, file);
  fclose(file);
  *length_out = length;
  return length > 0u && length < ROM_CAPACITY;
}

static void class_hit(class_rec *c, uint64_t tick) {
  if (c->ticks == 0u) {
    c->first = tick;
  }
  c->ticks++;
  c->last = tick;
}

static void print_class(FILE *out, const char *name, const class_rec *c,
                        bool last) {
  fprintf(out,
          "    \"%s\": {\"present\": %s, \"ticks\": %llu, \"first_tick\": %llu, "
          "\"last_tick\": %llu}%s\n",
          name, c->ticks > 0u ? "true" : "false", (unsigned long long)c->ticks,
          (unsigned long long)c->first, (unsigned long long)c->last,
          last ? "" : ",");
}

/* The AI descriptor that is playing now, or none: the activation key. */
static bool ai_head(const t64_machine *machine, uint64_t *sequence_out) {
  const t64_ai_state *ai = &machine->ai;

  if (!ai->active || ai->descriptor_count == 0u) {
    return false;
  }
  *sequence_out = ai->descriptors[ai->descriptor_head].sequence;
  return true;
}

int main(int argc, char **argv) {
  const char *rom_path = NULL;
  const char *profile_id = NULL;
  const char *out_path = NULL;
  uint64_t budget = DEFAULT_BUDGET;
  static uint8_t rom[ROM_CAPACITY];
  size_t rom_length = 0u;
  t64_host_allocator allocator =
      T64_HOST_ALLOCATOR_INIT(allocate, release, NULL);
  const t64_profile_descriptor *profile = NULL;
  t64_machine *machine = NULL;
  static sp_dma_rec sp_dma[MAX_SP_DMA];
  static jr_rec jrs[MAX_JR];
  static halt_rec halts[MAX_HALTS];
  static activation_rec activations[MAX_ACTIVATIONS];
  static packet_rec packets[MAX_PACKETS];
  static uint64_t refusal_kinds[MAX_REFUSAL_KINDS];
  size_t sp_dma_count = 0u;
  uint64_t sp_dma_overflow = 0u;
  size_t jr_count = 0u;
  uint64_t jr_overflow = 0u;
  size_t halt_count = 0u;
  size_t activation_count = 0u;
  size_t packet_count = 0u;
  uint64_t packet_overflow = 0u;
  uint64_t prev_token = 0u;
  bool have_active_dma = false;
  size_t active_dma_index = 0u;
  bool prev_halted = true;
  bool rsp_started = false;
  uint64_t rsp_first_run_tick = 0u;
  bool have_ai_head = false;
  uint64_t ai_head_sequence = 0u;
  uint64_t stalls_bank[2] = {0u, 0u};
  uint64_t stalls_queue_full = 0u;
  uint64_t refusal_count = 0u;
  bool have_first_refusal = false;
  uint64_t first_refusal_tick = 0u;
  uint32_t first_refusal_pc = 0u;
  uint32_t first_refusal_reason = 0u;
  class_rec class_a = {0u, 0u, 0u};
  class_rec class_b = {0u, 0u, 0u};
  class_rec class_c = {0u, 0u, 0u};
  class_rec class_all = {0u, 0u, 0u};
  uint32_t stop_reason = 0u;
  int advance_status = 0;
  bool completed = false;
  uint64_t completion_tick = 0u;
  uint64_t resource_yields = 0u;
  uint8_t digest[T64_DIGEST_SIZE];
  FILE *out;
  int arg;
  size_t i;

  for (arg = 1; arg + 1 < argc; arg += 2) {
    if (strcmp(argv[arg], "--rom") == 0) {
      rom_path = argv[arg + 1];
    } else if (strcmp(argv[arg], "--profile") == 0) {
      profile_id = argv[arg + 1];
    } else if (strcmp(argv[arg], "--out") == 0) {
      out_path = argv[arg + 1];
    } else if (strcmp(argv[arg], "--budget") == 0) {
      budget = strtoull(argv[arg + 1], NULL, 10);
    } else {
      fprintf(stderr, "qmix observer: unknown argument %s\n", argv[arg]);
      return 2;
    }
  }
  if (rom_path == NULL || profile_id == NULL || out_path == NULL ||
      budget == 0u) {
    fprintf(stderr,
            "usage: test_qmix_observer --rom PATH --profile ID --out FILE "
            "[--budget TICKS]\n");
    return 2;
  }
  if (!read_rom(rom_path, rom, &rom_length) ||
      t64_profile_lookup(profile_id, &profile) != T64_STATUS_OK ||
      t64_machine_create(
          &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(&allocator,
                                                                 profile),
          &machine) != T64_STATUS_OK ||
      machine == NULL ||
      t64_machine_admit_rom(machine, rom, rom_length) != T64_STATUS_OK) {
    fprintf(stderr, "qmix observer: setup failed (rom, profile or admission)\n");
    return 2;
  }

  while (machine->tick < budget) {
    t64_stop_request request = T64_STOP_REQUEST_INIT(
        T64_STOP_GUEST_TICK, machine->tick + UINT64_C(1));
    t64_stop_result result = T64_STOP_RESULT_INIT;
    t64_status status;
    uint32_t sp_status;
    bool active_valid_before = machine->sp.active.valid;
    bool active_imem_before = machine->sp.active.imem;
    bool halted;
    uint64_t tick;
    uint64_t sequence = 0u;
    bool head;

    status = t64_machine_advance(machine, &request, &result);
    if (status != T64_STATUS_OK) {
      advance_status = (int)status;
      fprintf(stderr, "qmix observer: advance failed (%d)\n", (int)status);
      break;
    }
    stop_reason = (uint32_t)result.reason;
    if (result.reason == T64_STOP_REASON_RESOURCE_LIMIT) {
      if (++resource_yields > UINT64_C(100000)) {
        break;
      }
    }
    tick = machine->tick;
    sp_status = machine->rsp.sp_status;
    halted = (sp_status & T64_RSP_STATUS_HALT) != 0u;

    /* Drain every completed AI packet through the public observer API. */
    for (;;) {
      t64_audio_packet_info info = T64_AUDIO_PACKET_INFO_INIT;
      packet_rec *p;

      if (t64_audio_info(machine, &info) != T64_STATUS_OK) {
        break;
      }
      if (packet_count >= MAX_PACKETS) {
        static uint8_t discard[T64_AUDIO_MAX_PACKET_BYTES];
        size_t dropped = 0u;

        packet_overflow++;
        if (t64_audio_copy(machine, discard, sizeof discard, &dropped) !=
            T64_STATUS_OK) {
          break;
        }
        continue;
      }
      p = &packets[packet_count];
      p->bytes = malloc(T64_AUDIO_MAX_PACKET_BYTES);
      if (p->bytes == NULL) {
        fprintf(stderr, "qmix observer: packet buffer allocation failed\n");
        t64_machine_destroy(machine);
        return 2;
      }
      p->sequence = info.sequence;
      p->first_sample_index = info.first_sample_index;
      p->first_tick = info.first_tick;
      p->last_tick = info.last_tick;
      p->frame_count = info.frame_count;
      p->rate_numerator = info.rate_numerator;
      p->rate_denominator = info.rate_denominator;
      p->channels = info.channels;
      p->bits_per_sample = info.bits_per_sample;
      p->encoding = info.encoding;
      p->byte_length = info.byte_length;
      p->copied = 0u;
      if (t64_audio_copy(machine, p->bytes, T64_AUDIO_MAX_PACKET_BYTES,
                         &p->copied) != T64_STATUS_OK) {
        free(p->bytes);
        p->bytes = NULL;
        break;
      }
      packet_count++;
    }

    /* RSP attempt observation of this tick: refusals, bank stalls, retired JR and JALR. */
    if (machine->rsp_observation_valid && machine->rsp_observed_tick == tick) {
      uint32_t outcome = machine->rsp_observed_outcome;
      uint32_t reason = machine->rsp_observed_stall_reason;

      if (outcome == T64_RSP_ATTEMPT_RETIRED) {
        uint32_t op = machine->rsp_observed_opcode;
        uint32_t funct = op & UINT32_C(0x3f);

        if ((op >> 26) == 0u && (funct == UINT32_C(8) || funct == UINT32_C(9))) {
          uint32_t pc = machine->rsp_observed_pc & UINT32_C(0xffc);
          uint32_t target = machine->rsp.delay_target & UINT32_C(0xffc);
          size_t j;

          for (j = 0u; j < jr_count; j++) {
            if (jrs[j].pc == pc && jrs[j].target == target) {
              jrs[j].count++;
              break;
            }
          }
          if (j == jr_count) {
            if (jr_count < MAX_JR) {
              jrs[jr_count].pc = pc;
              jrs[jr_count].target = target;
              jrs[jr_count].count = 1u;
              jrs[jr_count].first_tick = tick;
              jr_count++;
            } else {
              jr_overflow++;
            }
          }
        }
      } else if (outcome == T64_RSP_ATTEMPT_REFUSED) {
        uint32_t why = machine->rsp_observed_refusal_reason;

        refusal_count++;
        refusal_kinds[why < MAX_REFUSAL_KINDS ? why : MAX_REFUSAL_KINDS - 1u]++;
        if (!have_first_refusal) {
          have_first_refusal = true;
          first_refusal_tick = tick;
          first_refusal_pc = machine->rsp_observed_pc;
          first_refusal_reason = why;
        }
      } else if (outcome == T64_RSP_ATTEMPT_NONE) {
        if (reason == T64_RSP_STALL_BANK_CONFLICT) {
          bool imem = active_valid_before ? active_imem_before
                                          : machine->sp.active.imem;
          stalls_bank[imem ? 0 : 1]++;
        } else if (reason == T64_RSP_STALL_DMA_QUEUE_FULL) {
          stalls_queue_full++;
        }
      }
    }

    /* A new active SP DMA descriptor: log it whole, with the RSP PC and halt state. */
    if (machine->sp.active.valid && machine->sp.active.token != prev_token) {
      const t64_sp_dma_descriptor *d = &machine->sp.active;

      have_active_dma = false;
      if (sp_dma_count < MAX_SP_DMA) {
        sp_dma_rec *r = &sp_dma[sp_dma_count];
        uint64_t span = (uint64_t)(d->line_count - 1u) *
                            ((uint64_t)d->bytes_per_line + d->skip) +
                        d->bytes_per_line;

        r->tick = tick;
        r->imem = d->imem;
        r->dram_to_sp = d->dram_to_sp;
        r->internal_start = d->internal_start;
        r->payload_bytes = d->payload_bytes;
        r->dram_start = d->aligned_dram_start;
        r->dram_end = (uint32_t)((uint64_t)d->aligned_dram_start + span);
        r->rsp_pc = machine->rsp.pc & UINT32_C(0xffc);
        r->rsp_halted = halted;
        r->pc_covered_running_ticks = 0u;
        active_dma_index = sp_dma_count;
        have_active_dma = true;
        sp_dma_count++;
      } else {
        sp_dma_overflow++;
      }
      prev_token = machine->sp.active.token;
    }
    /* While an IMEM-destination descriptor is active and the RSP runs: does it cover the PC? */
    if (have_active_dma && machine->sp.active.valid &&
        machine->sp.active.token == prev_token) {
      sp_dma_rec *r = &sp_dma[active_dma_index];
      uint32_t pc = machine->rsp.pc & UINT32_C(0xffc);

      if (r->imem && r->dram_to_sp && !halted && pc >= r->internal_start &&
          pc < r->internal_start + r->payload_bytes) {
        r->pc_covered_running_ticks++;
      }
    }

    /* RSP halt transitions (running to halted): where and why the RSP stopped. */
    if (!halted && !rsp_started) {
      rsp_started = true;
      rsp_first_run_tick = tick;
    }
    if (halted && !prev_halted && rsp_started && halt_count < MAX_HALTS) {
      halt_rec *h = &halts[halt_count++];

      h->tick = tick;
      h->pc = machine->rsp.pc;
      h->status = sp_status;
      h->outcome = machine->rsp_observed_outcome;
      h->refusal_reason = machine->rsp_observed_refusal_reason;
    }
    prev_halted = halted;

    /* AI descriptor activation: the start from idle and every promotion. */
    head = ai_head(machine, &sequence);
    if (head && (!have_ai_head || sequence != ai_head_sequence)) {
      if (activation_count < MAX_ACTIVATIONS) {
        activation_rec *a = &activations[activation_count++];
        const t64_ai_dma_descriptor *ad =
            &machine->ai.descriptors[machine->ai.descriptor_head];

        a->tick = tick;
        a->sequence = sequence;
        a->address = ad->address;
        a->length = ad->length;
        a->from_idle = !have_ai_head;
        a->mi_ai_pending = (machine->mi_pending & T64_MI_INTERRUPT_AI) != 0u;
        a->descriptor_count = (uint32_t)machine->ai.descriptor_count;
      }
      ai_head_sequence = sequence;
    }
    have_ai_head = head;

    /* VER-07 in-flight classes of this tick. */
    {
      bool a = machine->sp.active.valid && !halted;
      bool b = machine->ai.active && machine->ai.descriptor_count == 2u;
      bool c = (machine->mi_pending & T64_MI_INTERRUPT_AI) != 0u;

      if (a) class_hit(&class_a, tick);
      if (b) class_hit(&class_b, tick);
      if (c) class_hit(&class_c, tick);
      if (a && b && c) class_hit(&class_all, tick);
    }

    if (result.reason == T64_STOP_REASON_GUEST_COMPLETION) {
      completed = true;
      completion_tick = tick;
      break;
    }
    if (result.reason != T64_STOP_REASON_BOUND &&
        result.reason != T64_STOP_REASON_RESOURCE_LIMIT) {
      break;
    }
  }

  out = fopen(out_path, "w");
  if (out == NULL) {
    fprintf(stderr, "qmix observer: cannot write %s\n", out_path);
    t64_machine_destroy(machine);
    return 2;
  }
  fprintf(out, "{\n  \"schema\": \"t64.qmix-record.v1\",\n");
  fprintf(out, "  \"profile\": \"%s\",\n", profile_id);
  fprintf(out, "  \"completed\": %s,\n", completed ? "true" : "false");
  fprintf(out, "  \"stop_reason\": %u,\n", (unsigned)stop_reason);
  fprintf(out, "  \"advance_status\": %d,\n", advance_status);
  fprintf(out, "  \"ticks\": %llu,\n", (unsigned long long)machine->tick);
  fprintf(out, "  \"completion_tick\": %llu,\n",
          (unsigned long long)completion_tick);
  fprintf(out, "  \"rsp_first_run_tick\": %llu,\n",
          (unsigned long long)rsp_first_run_tick);
  fprintf(out, "  \"resource_limit_yields\": %llu,\n",
          (unsigned long long)resource_yields);
  fprintf(out, "  \"results_block\": ");
  print_hex(out, machine->ram + QM_PHYS_RESULTS, QM_RESULTS_BYTES);
  fprintf(out, ",\n  \"refusals\": {\"count\": %llu, \"kinds\": {",
          (unsigned long long)refusal_count);
  {
    bool first = true;

    for (i = 0u; i < MAX_REFUSAL_KINDS; i++) {
      if (refusal_kinds[i] != 0u) {
        fprintf(out, "%s\"%zu\": %llu", first ? "" : ", ", i,
                (unsigned long long)refusal_kinds[i]);
        first = false;
      }
    }
  }
  fprintf(out, "}, \"first\": ");
  if (have_first_refusal) {
    fprintf(out, "{\"tick\": %llu, \"pc\": %u, \"reason\": %u}",
            (unsigned long long)first_refusal_tick, (unsigned)first_refusal_pc,
            (unsigned)first_refusal_reason);
  } else {
    fprintf(out, "null");
  }
  fprintf(out, "},\n  \"first_halt\": ");
  if (halt_count > 0u) {
    fprintf(out, "{\"tick\": %llu, \"pc\": %u, \"status\": %u}",
            (unsigned long long)halts[0].tick, (unsigned)halts[0].pc,
            (unsigned)halts[0].status);
  } else {
    fprintf(out, "null");
  }
  fprintf(out, ",\n  \"rsp_halts\": [");
  for (i = 0u; i < halt_count; i++) {
    fprintf(out,
            "%s\n    {\"tick\": %llu, \"pc\": %u, \"status\": %u, "
            "\"outcome\": %u, \"refusal_reason\": %u}",
            i == 0u ? "" : ",", (unsigned long long)halts[i].tick,
            (unsigned)halts[i].pc, (unsigned)halts[i].status,
            (unsigned)halts[i].outcome, (unsigned)halts[i].refusal_reason);
  }
  fprintf(out, "\n  ],\n  \"inflight_classes\": {\n");
  print_class(out, "a_sp_dma_while_rsp_runs", &class_a, false);
  print_class(out, "b_ai_two_descriptors", &class_b, false);
  print_class(out, "c_mi_ai_pending", &class_c, false);
  print_class(out, "all_three", &class_all, true);
  fprintf(out, "  },\n  \"sp_dma\": [");
  for (i = 0u; i < sp_dma_count; i++) {
    const sp_dma_rec *r = &sp_dma[i];

    fprintf(out,
            "%s\n    {\"tick\": %llu, \"imem\": %s, \"dram_to_sp\": %s, "
            "\"internal_start\": %u, \"payload_bytes\": %u, \"dram_start\": %u, "
            "\"dram_end\": %u, \"rsp_pc\": %u, \"rsp_halted\": %s, "
            "\"pc_covered_running_ticks\": %llu}",
            i == 0u ? "" : ",", (unsigned long long)r->tick,
            r->imem ? "true" : "false", r->dram_to_sp ? "true" : "false",
            (unsigned)r->internal_start, (unsigned)r->payload_bytes,
            (unsigned)r->dram_start, (unsigned)r->dram_end,
            (unsigned)r->rsp_pc, r->rsp_halted ? "true" : "false",
            (unsigned long long)r->pc_covered_running_ticks);
  }
  fprintf(out, "\n  ],\n  \"sp_dma_overflow\": %llu,\n",
          (unsigned long long)sp_dma_overflow);
  fprintf(out, "  \"rdram_bytes\": %u,\n",
          (unsigned)machine->profile.rdram_bytes);
  fprintf(out, "  \"jr_targets\": [");
  for (i = 0u; i < jr_count; i++) {
    fprintf(out,
            "%s\n    {\"pc\": %u, \"target\": %u, \"count\": %llu, "
            "\"first_tick\": %llu}",
            i == 0u ? "" : ",", (unsigned)jrs[i].pc, (unsigned)jrs[i].target,
            (unsigned long long)jrs[i].count,
            (unsigned long long)jrs[i].first_tick);
  }
  fprintf(out, "\n  ],\n  \"jr_overflow\": %llu,\n",
          (unsigned long long)jr_overflow);
  fprintf(out, "  \"rdram\": {\n    \"outputs\": [");
  for (i = 0u; i < QM_OUT_COUNT; i++) {
    fprintf(out, "%s\n      {\"name\": \"%s\", \"addr\": %u, \"hex\": ",
            i == 0u ? "" : ",", out_names[i], (unsigned)out_addresses[i]);
    print_hex(out, machine->ram + out_addresses[i], QM_BUF_BYTES);
    fputc('}', out);
  }
  fprintf(out, "\n    ],\n    \"outu_before\": ");
  print_hex(out, machine->ram + QM_PHYS_OUTU - 4u, 4u);
  fprintf(out, ",\n    \"outu_after\": ");
  print_hex(out, machine->ram + QM_PHYS_OUTU + QM_BUF_BYTES, 4u);
  fprintf(out, ",\n    \"settings_positions\": [");
  for (i = 0u; i < QM_SETTINGS_COUNT; i++) {
    uint32_t w;

    fprintf(out, "%s\n      {\"name\": \"%s\", \"addr\": %u, \"positions\": [",
            i == 0u ? "" : ",", settings_names[i],
            (unsigned)settings_addresses[i]);
    for (w = 0u; w < QM_POSITION_WORDS; w++) {
      fprintf(out, "%s%u", w == 0u ? "" : ", ",
              (unsigned)ram_word(machine, settings_addresses[i] +
                                              QM_RECORDS_OFFSET +
                                              QM_RECORD_BYTES * w));
    }
    fprintf(out, "]}");
  }
  fprintf(out, "\n    ]\n  },\n  \"dmem_filter_state\": {\"left\": ");
  print_hex(out, machine->sp_dmem + QM_DMEM_XVOL_L, QM_XVOL_SIDE_BYTES);
  fprintf(out, ", \"right\": ");
  print_hex(out, machine->sp_dmem + QM_DMEM_XVOL_R, QM_XVOL_SIDE_BYTES);
  fprintf(out, "},\n  \"packets\": [");
  for (i = 0u; i < packet_count; i++) {
    const packet_rec *p = &packets[i];

    fprintf(out,
            "%s\n    {\"sequence\": %llu, \"first_sample_index\": %llu, "
            "\"first_tick\": %llu, \"last_tick\": %llu, \"frame_count\": %u, "
            "\"rate_numerator\": %llu, \"rate_denominator\": %llu, "
            "\"channels\": %u, \"bits_per_sample\": %u, \"encoding\": %u, "
            "\"byte_length\": %llu, \"hex\": ",
            i == 0u ? "" : ",", (unsigned long long)p->sequence,
            (unsigned long long)p->first_sample_index,
            (unsigned long long)p->first_tick,
            (unsigned long long)p->last_tick, (unsigned)p->frame_count,
            (unsigned long long)p->rate_numerator,
            (unsigned long long)p->rate_denominator, (unsigned)p->channels,
            (unsigned)p->bits_per_sample, (unsigned)p->encoding,
            (unsigned long long)p->byte_length);
    print_hex(out, p->bytes, p->copied);
    fputc('}', out);
  }
  fprintf(out, "\n  ],\n  \"packet_overflow\": %llu,\n",
          (unsigned long long)packet_overflow);
  fprintf(out, "  \"ai_starts\": [");
  for (i = 0u; i < activation_count; i++) {
    const activation_rec *a = &activations[i];

    fprintf(out,
            "%s\n    {\"index\": %zu, \"tick\": %llu, \"sequence\": %llu, "
            "\"address\": %u, \"length\": %u, \"from_idle\": %s, "
            "\"mi_ai_pending\": %s, \"descriptor_count\": %u}",
            i == 0u ? "" : ",", i, (unsigned long long)a->tick,
            (unsigned long long)a->sequence, (unsigned)a->address,
            (unsigned)a->length, a->from_idle ? "true" : "false",
            a->mi_ai_pending ? "true" : "false", (unsigned)a->descriptor_count);
  }
  fprintf(out, "\n  ],\n");
  fprintf(out, "  \"pins\": {\"label\": \"regression pin\", "
               "\"completion_tick\": %llu, \"sp_dma_count\": %zu, "
               "\"stalls_imem\": %llu, \"stalls_dmem\": %llu, "
               "\"stalls_queue_full\": %llu, \"ai_start_ticks\": [",
          (unsigned long long)completion_tick, sp_dma_count,
          (unsigned long long)stalls_bank[0], (unsigned long long)stalls_bank[1],
          (unsigned long long)stalls_queue_full);
  for (i = 0u; i < activation_count; i++) {
    fprintf(out, "%s%llu", i == 0u ? "" : ", ",
            (unsigned long long)activations[i].tick);
  }
  fprintf(out, "], \"inflight_ticks\": {\"a\": %llu, \"b\": %llu, \"c\": %llu, "
               "\"all\": %llu}, \"first_cooccurrence_tick\": %llu, "
               "\"digest\": ",
          (unsigned long long)class_a.ticks, (unsigned long long)class_b.ticks,
          (unsigned long long)class_c.ticks, (unsigned long long)class_all.ticks,
          (unsigned long long)class_all.first);
  if (t64_machine_digest(machine, digest) == T64_STATUS_OK) {
    print_hex(out, digest, sizeof digest);
  } else {
    fprintf(out, "null");
  }
  fprintf(out, "}\n}\n");
  fclose(out);
  for (i = 0u; i < packet_count; i++) {
    free(packets[i].bytes);
  }
  t64_machine_destroy(machine);
  return 0;
}
