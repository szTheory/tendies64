/*
 * Triangle observer (Phase 15, plan 15-09, VID-10).
 *
 * Runs one of the two authored triangle ROMs (fixtures/qtri, built by plan 15-08) on a named profile,
 * advancing the machine one guest tick at a time. Every tick it samples, independently of the
 * guest's own records: every SP DMA descriptor that becomes active (bank, destination, length,
 * RDRAM span, RSP PC and halt state), every JR or JALR the RSP retires (its PC and target), every
 * refused RSP attempt (count and reason kind), every RDP refusal (the reason kind, the tick and the
 * DPC CURRENT at that tick), the RSP halt transitions, every MI DP pending rising edge (tick, SP
 * status and the DPC registers at that tick), the DPC START and END changes, and the DPC
 * registers at each SyncFull completion. After the completion break it reads the RDRAM RDP
 * buffer from its authored base to the final DPC END, locates the triangle packet there by its
 * opcode byte (the first 64-bit command word whose command field is a triangle opcode 0x08 to
 * 0x0f) and records its four words, reads the whole 16 by 16 target, the guard words on either
 * side and the SyncFull state directly from the machine, and the final DPC registers, and writes
 * ONE results record (JSON) under the path given by --out. fixtures/qtri/qtri_judge.py judges it.
 * This file holds no expectation: it never decides pass or fail.
 *
 * No instruction word is written to the record: an RSP refusal is recorded by tick, PC and reason
 * kind. The RDP buffer bytes and the record stay under the build tree.
 *
 * Arguments: --rom PATH --profile ID --out FILE [--budget TICKS]
 * The addresses below are authored copies of fixtures/qtri/qtri_layout.inc (QT_PHYS_*,
 * QT_RESULTS_WORDS, QT_RDPBUF_FILL_WORDS, QT_TARGET_BYTES); the judge cross-checks nothing against
 * them, it reads the record.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "t64_internal.h"

/* fixtures/qtri/qtri_layout.inc: QT_PHYS_RESULTS and QT_RESULTS_WORDS * 4. */
#define QT_PHYS_RESULTS UINT32_C(0x00180000)
#define QT_RESULTS_BYTES 0x800u
/* QT_PHYS_RDPBUF0, QT_RDPBUF_SIZE and the pre-filled window QT_RDPBUF_FILL_WORDS * 4. */
#define QT_PHYS_RDPBUF0 UINT32_C(0x00300000)
#define QT_RDPBUF_SIZE UINT32_C(0x00010000)
#define QT_RDPBUF_WINDOW_BYTES 0x100u
/* QT_PHYS_TARGET and QT_TARGET_BYTES (16 by 16 RGBA16); the guard words sit at QT_PHYS_TARGET - 4
 * and QT_PHYS_TARGET + 512. */
#define QT_PHYS_TARGET UINT32_C(0x00110000)
#define QT_TARGET_BYTES 512u
/* QT_PHYS_SFSTATE: the 16 SyncFull state bytes the overlay DMAs out. */
#define QT_PHYS_SFSTATE UINT32_C(0x00102100)
#define QT_SFSTATE_BYTES 16u

/* The DP command registers (physical), read through the core's register reader. */
#define QT_DP_BASE UINT32_C(0x04100000)
#define QT_MI_DP UINT32_C(0x20)

#define DEFAULT_BUDGET UINT64_C(100000000)
#define MAX_SP_DMA 4096u
#define MAX_JR 256u
#define MAX_HALTS 64u
#define MAX_DP_EDGES 16u
#define MAX_SYNCFULLS 16u
#define MAX_DPC_CHANGES 256u
#define MAX_RDP_REFUSALS 16u
#define MAX_REFUSAL_KINDS 16u
#define ROM_CAPACITY (1u << 20)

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
  uint32_t start;
  uint32_t end;
  uint32_t current;
  uint32_t status;
  uint32_t sp_status;
  uint64_t fullsync_count;
} dpc_sample;

typedef struct {
  uint64_t tick;
  uint32_t reason;
  uint32_t current;
} rdp_refusal_rec;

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

static uint32_t dp_register(const t64_machine *machine, uint32_t offset) {
  uint32_t value = 0u;

  if (t64_rdp_read_register(machine, QT_DP_BASE + offset, &value) !=
      T64_STATUS_OK) {
    return UINT32_C(0xffffffff);
  }
  return value;
}

static void sample_dpc(const t64_machine *machine, uint64_t tick,
                       dpc_sample *s) {
  s->tick = tick;
  s->start = dp_register(machine, 0x0u);
  s->end = dp_register(machine, 0x4u);
  s->current = dp_register(machine, 0x8u);
  s->status = dp_register(machine, 0xcu);
  s->sp_status = machine->rsp.sp_status;
  s->fullsync_count = machine->rdp.fullsync_count;
}

static void print_sample(FILE *out, const dpc_sample *s) {
  fprintf(out,
          "{\"tick\": %llu, \"start\": %u, \"end\": %u, \"current\": %u, "
          "\"status\": %u, \"sp_status\": %u, \"fullsync_count\": %llu}",
          (unsigned long long)s->tick, (unsigned)s->start, (unsigned)s->end,
          (unsigned)s->current, (unsigned)s->status, (unsigned)s->sp_status,
          (unsigned long long)s->fullsync_count);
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
  static dpc_sample dp_edges[MAX_DP_EDGES];
  static dpc_sample syncfulls[MAX_SYNCFULLS];
  static dpc_sample dpc_changes[MAX_DPC_CHANGES];
  static rdp_refusal_rec rdp_refusals[MAX_RDP_REFUSALS];
  static uint64_t refusal_kinds[MAX_REFUSAL_KINDS];
  static uint64_t rdp_refusal_kinds[MAX_REFUSAL_KINDS];
  dpc_sample final_dpc;
  size_t sp_dma_count = 0u;
  uint64_t sp_dma_overflow = 0u;
  size_t jr_count = 0u;
  uint64_t jr_overflow = 0u;
  size_t halt_count = 0u;
  size_t dp_edge_count = 0u;
  uint64_t dp_edge_total = 0u;
  size_t syncfull_count = 0u;
  size_t dpc_change_count = 0u;
  uint64_t dpc_change_overflow = 0u;
  size_t rdp_refusal_logged = 0u;
  uint64_t rdp_refusal_count = 0u;
  uint64_t prev_token = 0u;
  bool have_active_dma = false;
  size_t active_dma_index = 0u;
  bool prev_halted = true;
  bool rsp_started = false;
  uint64_t rsp_first_run_tick = 0u;
  bool prev_dp_pending = false;
  uint64_t prev_fullsync = 0u;
  uint32_t prev_rdp_refusal = 0u;
  uint32_t prev_start;
  uint32_t prev_end;
  uint64_t refusal_count = 0u;
  bool have_first_refusal = false;
  uint64_t first_refusal_tick = 0u;
  uint32_t first_refusal_pc = 0u;
  uint32_t first_refusal_reason = 0u;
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
      fprintf(stderr, "qtri observer: unknown argument %s\n", argv[arg]);
      return 2;
    }
  }
  if (rom_path == NULL || profile_id == NULL || out_path == NULL ||
      budget == 0u) {
    fprintf(stderr,
            "usage: test_qtri_observer --rom PATH --profile ID --out FILE "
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
    fprintf(stderr, "qtri observer: setup failed (rom, profile or admission)\n");
    return 2;
  }
  prev_start = dp_register(machine, 0x0u);
  prev_end = dp_register(machine, 0x4u);
  prev_fullsync = machine->rdp.fullsync_count;
  prev_rdp_refusal = machine->rdp.refusal_reason;

  while (machine->tick < budget) {
    t64_stop_request request = T64_STOP_REQUEST_INIT(
        T64_STOP_GUEST_TICK, machine->tick + UINT64_C(1));
    t64_stop_result result = T64_STOP_RESULT_INIT;
    t64_status status;
    uint32_t sp_status;
    bool halted;
    bool dp_pending;
    uint32_t start_now;
    uint32_t end_now;
    uint64_t tick;

    status = t64_machine_advance(machine, &request, &result);
    if (status != T64_STATUS_OK) {
      advance_status = (int)status;
      fprintf(stderr, "qtri observer: advance failed (%d)\n", (int)status);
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

    /* RSP attempt observation of this tick: refusals, retired JR and JALR. */
    if (machine->rsp_observation_valid && machine->rsp_observed_tick == tick) {
      uint32_t outcome = machine->rsp_observed_outcome;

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
      }
    }

    /* RDP refusal: a new nonzero refusal reason. */
    if (machine->rdp.refusal_reason != prev_rdp_refusal) {
      uint32_t why = machine->rdp.refusal_reason;

      if (why != 0u) {
        rdp_refusal_count++;
        rdp_refusal_kinds[why < MAX_REFUSAL_KINDS ? why : MAX_REFUSAL_KINDS - 1u]++;
        if (rdp_refusal_logged < MAX_RDP_REFUSALS) {
          rdp_refusals[rdp_refusal_logged].tick = tick;
          rdp_refusals[rdp_refusal_logged].reason = why;
          rdp_refusals[rdp_refusal_logged].current = machine->rdp.dpc_current;
          rdp_refusal_logged++;
        }
      }
      prev_rdp_refusal = why;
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

    /* MI DP pending rising edge: the DP interrupt, with the DPC registers at that tick. */
    dp_pending = (machine->mi_pending & QT_MI_DP) != 0u;
    if (dp_pending && !prev_dp_pending) {
      dp_edge_total++;
      if (dp_edge_count < MAX_DP_EDGES) {
        sample_dpc(machine, tick, &dp_edges[dp_edge_count++]);
      }
    }
    prev_dp_pending = dp_pending;

    /* SyncFull completion: the DPC registers at that tick. */
    if (machine->rdp.fullsync_count != prev_fullsync) {
      if (syncfull_count < MAX_SYNCFULLS) {
        sample_dpc(machine, tick, &syncfulls[syncfull_count++]);
      }
      prev_fullsync = machine->rdp.fullsync_count;
    }

    /* DPC START and END changes (a write of an unchanged value is not visible here). */
    start_now = dp_register(machine, 0x0u);
    end_now = dp_register(machine, 0x4u);
    if (start_now != prev_start || end_now != prev_end) {
      if (dpc_change_count < MAX_DPC_CHANGES) {
        sample_dpc(machine, tick, &dpc_changes[dpc_change_count++]);
      } else {
        dpc_change_overflow++;
      }
      prev_start = start_now;
      prev_end = end_now;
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
  sample_dpc(machine, machine->tick, &final_dpc);

  out = fopen(out_path, "w");
  if (out == NULL) {
    fprintf(stderr, "qtri observer: cannot write %s\n", out_path);
    t64_machine_destroy(machine);
    return 2;
  }
  fprintf(out, "{\n  \"schema\": \"t64.qtri-record.v1\",\n");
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
  print_hex(out, machine->ram + QT_PHYS_RESULTS, QT_RESULTS_BYTES);
  fprintf(out, ",\n  \"refusals\": {\"count\": %llu, \"rsp_count\": %llu, "
               "\"rdp_count\": %llu, \"kinds\": {",
          (unsigned long long)(refusal_count + rdp_refusal_count),
          (unsigned long long)refusal_count,
          (unsigned long long)rdp_refusal_count);
  {
    bool first = true;

    for (i = 0u; i < MAX_REFUSAL_KINDS; i++) {
      if (refusal_kinds[i] != 0u) {
        fprintf(out, "%s\"rsp %zu\": %llu", first ? "" : ", ", i,
                (unsigned long long)refusal_kinds[i]);
        first = false;
      }
    }
    for (i = 0u; i < MAX_REFUSAL_KINDS; i++) {
      if (rdp_refusal_kinds[i] != 0u) {
        fprintf(out, "%s\"rdp %zu\": %llu", first ? "" : ", ", i,
                (unsigned long long)rdp_refusal_kinds[i]);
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
  fprintf(out, ", \"rdp\": [");
  for (i = 0u; i < rdp_refusal_logged; i++) {
    fprintf(out, "%s{\"tick\": %llu, \"reason\": %u, \"dpc_current\": %u}",
            i == 0u ? "" : ", ", (unsigned long long)rdp_refusals[i].tick,
            (unsigned)rdp_refusals[i].reason, (unsigned)rdp_refusals[i].current);
  }
  fprintf(out, "]},\n  \"first_halt\": ");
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
  fprintf(out, "\n  ],\n  \"sp_dma\": [");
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
  /* The RDP buffer: the pre-filled window from the authored base, and the bytes from the base to
   * the final DPC END when that END lies inside the first buffer. */
  fprintf(out, "  \"rdp_buffer\": {\"base\": %u, \"window\": ",
          (unsigned)QT_PHYS_RDPBUF0);
  print_hex(out, machine->ram + QT_PHYS_RDPBUF0, QT_RDPBUF_WINDOW_BYTES);
  fprintf(out, ", \"to_final_end\": ");
  if (final_dpc.end >= QT_PHYS_RDPBUF0 &&
      final_dpc.end <= QT_PHYS_RDPBUF0 + QT_RDPBUF_SIZE) {
    print_hex(out, machine->ram + QT_PHYS_RDPBUF0,
              final_dpc.end - QT_PHYS_RDPBUF0);
  } else {
    fprintf(out, "null");
  }
  /* The triangle packet: the first 64-bit command word between the base and the final DPC END
   * whose command field (bits 61..56) is a triangle opcode 0x08 to 0x0f, and the three words after
   * it; the count of such command words in that range is recorded as well. */
  fprintf(out, "},\n  \"packet\": ");
  {
    size_t found = 0u;
    size_t first_index = 0u;
    size_t words = 0u;

    if (final_dpc.end >= QT_PHYS_RDPBUF0 &&
        final_dpc.end <= QT_PHYS_RDPBUF0 + QT_RDPBUF_SIZE) {
      words = (final_dpc.end - QT_PHYS_RDPBUF0) / 8u;
    }
    for (i = 0u; i < words; i++) {
      uint8_t command = machine->ram[QT_PHYS_RDPBUF0 + 8u * i] & UINT8_C(0x3f);

      if (command >= UINT8_C(0x08) && command <= UINT8_C(0x0f)) {
        if (found == 0u) {
          first_index = i;
        }
        found++;
        i += 3u; /* the packet's own words are not command words */
      }
    }
    if (found > 0u && first_index + 4u <= words) {
      fprintf(out, "{\"index\": %zu, \"addr\": %u, \"count\": %zu, \"words\": ",
              first_index, (unsigned)(QT_PHYS_RDPBUF0 + 8u * first_index), found);
      print_hex(out, machine->ram + QT_PHYS_RDPBUF0 + 8u * first_index, 32u);
      fprintf(out, "}");
    } else {
      fprintf(out, "{\"index\": null, \"count\": %zu, \"words\": null}", found);
    }
  }
  fprintf(out, ",\n  \"pixels\": {\"addr\": %u, \"hex\": ",
          (unsigned)QT_PHYS_TARGET);
  print_hex(out, machine->ram + QT_PHYS_TARGET, QT_TARGET_BYTES);
  fprintf(out, ", \"guard_before\": ");
  print_hex(out, machine->ram + QT_PHYS_TARGET - 4u, 4u);
  fprintf(out, ", \"guard_after\": ");
  print_hex(out, machine->ram + QT_PHYS_TARGET + QT_TARGET_BYTES, 4u);
  fprintf(out, "},\n  \"syncfull_state\": ");
  print_hex(out, machine->ram + QT_PHYS_SFSTATE, QT_SFSTATE_BYTES);
  fprintf(out, ",\n  \"dp_interrupts\": {\"count\": %llu, \"edges\": [",
          (unsigned long long)dp_edge_total);
  for (i = 0u; i < dp_edge_count; i++) {
    fprintf(out, "%s\n    ", i == 0u ? "" : ",");
    print_sample(out, &dp_edges[i]);
  }
  fprintf(out, "\n  ]},\n  \"dpc_samples\": {\"syncfull\": [");
  for (i = 0u; i < syncfull_count; i++) {
    fprintf(out, "%s\n    ", i == 0u ? "" : ",");
    print_sample(out, &syncfulls[i]);
  }
  fprintf(out, "\n  ], \"final\": ");
  print_sample(out, &final_dpc);
  fprintf(out, ", \"changes\": [");
  for (i = 0u; i < dpc_change_count; i++) {
    fprintf(out, "%s\n    ", i == 0u ? "" : ",");
    print_sample(out, &dpc_changes[i]);
  }
  fprintf(out, "\n  ], \"changes_overflow\": %llu},\n",
          (unsigned long long)dpc_change_overflow);
  fprintf(out, "  \"rdp_counts\": {\"commands\": %llu, \"fills\": %llu, "
               "\"fullsyncs\": %llu},\n",
          (unsigned long long)machine->rdp.command_count,
          (unsigned long long)machine->rdp.fill_count,
          (unsigned long long)machine->rdp.fullsync_count);
  fprintf(out, "  \"pins\": {\"label\": \"regression pin\", "
               "\"completion_tick\": %llu, \"sp_dma_count\": %zu, "
               "\"syncfull_ticks\": [",
          (unsigned long long)completion_tick, sp_dma_count);
  for (i = 0u; i < syncfull_count; i++) {
    fprintf(out, "%s%llu", i == 0u ? "" : ", ",
            (unsigned long long)syncfulls[i].tick);
  }
  fprintf(out, "], \"dp_interrupt_ticks\": [");
  for (i = 0u; i < dp_edge_count; i++) {
    fprintf(out, "%s%llu", i == 0u ? "" : ", ",
            (unsigned long long)dp_edges[i].tick);
  }
  fprintf(out, "], \"digest\": ");
  if (t64_machine_digest(machine, digest) == T64_STATUS_OK) {
    print_hex(out, digest, sizeof digest);
  } else {
    fprintf(out, "null");
  }
  fprintf(out, "}\n}\n");
  fclose(out);
  t64_machine_destroy(machine);
  return 0;
}
