/*
 * Queue tracer observer (Phase 13, plan 13-15, RSP-08).
 *
 * Runs one of the three authored tracer ROMs (fixtures/qtrace, built by plan 13-14) on a named
 * profile, advancing the machine one guest tick at a time. Every tick it samples, independently
 * of the guest's own records: the RSP status word and PC, the MI SP interrupt bit, the active SP
 * DMA descriptor bank, the RSP attempt outcome, stall reason and refusal reason, and the queue
 * words the guest writes. It then writes ONE results record (JSON) under the path given by
 * --out; the record is judged by fixtures/qtrace/qtrace_oracle.py (--check, --check-controls).
 * This file holds no expectation: it never decides pass or fail, so a defect of the core shows
 * as an oracle FAIL, never as a changed observer.
 *
 * The record holds the instruction word of the first refused attempt; it is written only to
 * the results file under the build directory and never to a tracked file.
 *
 * Arguments: --rom PATH --profile ID --out FILE [--budget TICKS]
 * Constants below are authored copies of fixtures/qtrace/qtrace_layout.inc.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "t64_internal.h"

#define QT_PHYS_RESULTS UINT32_C(0x00180000)
#define QT_RESULTS_BYTES 8192u
#define QT_PHYS_QUEUE UINT32_C(0x00200000)
#define QT_SWEEP_QUEUE_START UINT32_C(0x50)
#define QT_SWEEP_COUNT 256u
#define QT_PHYS_DMA_OUT UINT32_C(0x00110000)
#define QT_IDLE_OPEN_PC UINT32_C(0x004)
#define QT_IDLE_CLOSE_PC UINT32_C(0x014)
#define DEFAULT_BUDGET UINT64_C(100000000)
#define MAX_EPISODES 4096u
#define MAX_DESCRIPTORS 64u
#define MAX_HALTS 16u
#define ROM_CAPACITY (1u << 20)

typedef struct {
  uint64_t a_tick;
  uint64_t b_tick;
  uint32_t edges;
  bool a_seen;
  bool b_seen;
} offset_rec;

typedef struct {
  uint64_t open_tick;
  uint64_t close_tick;
} episode;

typedef struct {
  uint64_t tick;
  bool imem;
  bool dram_to_sp;
  uint32_t internal_start;
  uint32_t payload_bytes;
  uint32_t rsp_pc;
  bool rsp_halted;
} descriptor_rec;

typedef struct {
  uint64_t tick;
  uint32_t pc;
  uint32_t status;
  uint32_t sp_pc_register;
  uint32_t refusal_reason;
  uint32_t outcome;
} halt_rec;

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

static uint32_t bank_word(const uint8_t *bank, uint32_t offset) {
  return ((uint32_t)bank[offset] << 24) | ((uint32_t)bank[offset + 1u] << 16) |
         ((uint32_t)bank[offset + 2u] << 8) | (uint32_t)bank[offset + 3u];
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
  static offset_rec offsets[QT_SWEEP_COUNT];
  static episode episodes[MAX_EPISODES];
  static descriptor_rec descriptors[MAX_DESCRIPTORS];
  static halt_rec halts[MAX_HALTS];
  size_t episode_count = 0u;
  size_t descriptor_count = 0u;
  size_t halt_count = 0u;
  uint64_t open_tick = 0u;
  bool window_open = false;
  uint32_t next_a = 0u;
  uint32_t next_b = 0u;
  uint32_t current_offset = 0u;
  bool sweep_started = false;
  uint32_t prev_status = 0u;
  uint64_t prev_token = 0u;
  bool prev_active_valid = false;
  bool prev_active_imem = false;
  bool prev_halted = true;
  uint64_t total_edges = 0u;
  uint64_t cycle_edges = 0u;
  uint64_t stalls_bank[2] = {0u, 0u};
  uint64_t stalls_queue_full = 0u;
  uint64_t refusal_count = 0u;
  bool have_first_refusal = false;
  uint64_t first_refusal_tick = 0u;
  uint32_t first_refusal_pc = 0u;
  uint32_t first_refusal_word = 0u;
  uint32_t first_refusal_reason = 0u;
  uint32_t stop_reason = 0u;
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
      fprintf(stderr, "queue tracer: unknown argument %s\n", argv[arg]);
      return 2;
    }
  }
  if (rom_path == NULL || profile_id == NULL || out_path == NULL ||
      budget == 0u) {
    fprintf(stderr,
            "usage: test_queue_tracer --rom PATH --profile ID --out FILE "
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
    fprintf(stderr, "queue tracer: setup failed (rom, profile or admission)\n");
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
    uint64_t tick;

    status = t64_machine_advance(machine, &request, &result);
    if (status != T64_STATUS_OK) {
      fprintf(stderr, "queue tracer: advance failed (%d)\n", (int)status);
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

    /* SIG2 rising edges, attributed to the latest swept offset whose batch A was written. */
    if ((sp_status & UINT32_C(0x200)) != 0u &&
        (prev_status & UINT32_C(0x200)) == 0u) {
      total_edges++;
      if (sweep_started) {
        offsets[current_offset].edges++;
      } else {
        cycle_edges++;
      }
    }
    prev_status = sp_status;

    /* Queue words of the sweep: the first word of A and of B is written last by the guest. */
    while (next_a < QT_SWEEP_COUNT &&
           ram_word(machine, QT_PHYS_QUEUE + QT_SWEEP_QUEUE_START +
                                 16u * next_a) != 0u) {
      offsets[next_a].a_tick = tick;
      offsets[next_a].a_seen = true;
      current_offset = next_a;
      sweep_started = true;
      next_a++;
    }
    while (next_b < QT_SWEEP_COUNT &&
           ram_word(machine, QT_PHYS_QUEUE + QT_SWEEP_QUEUE_START +
                                 16u * next_b + 8u) != 0u) {
      offsets[next_b].b_tick = tick;
      offsets[next_b].b_seen = true;
      next_b++;
    }

    /* RSP attempt observation of this tick. */
    if (machine->rsp_observation_valid && machine->rsp_observed_tick == tick) {
      uint32_t outcome = machine->rsp_observed_outcome;
      uint32_t reason = machine->rsp_observed_stall_reason;

      if (outcome == T64_RSP_ATTEMPT_RETIRED) {
        if (machine->rsp_observed_pc == QT_IDLE_OPEN_PC) {
          open_tick = tick;
          window_open = true;
        } else if (machine->rsp_observed_pc == QT_IDLE_CLOSE_PC &&
                   window_open && episode_count < MAX_EPISODES) {
          episodes[episode_count].open_tick = open_tick;
          episodes[episode_count].close_tick = tick;
          episode_count++;
          window_open = false;
        }
      } else if (outcome == T64_RSP_ATTEMPT_REFUSED) {
        refusal_count++;
        if (!have_first_refusal) {
          have_first_refusal = true;
          first_refusal_tick = tick;
          first_refusal_pc = machine->rsp_observed_pc;
          first_refusal_word = machine->rsp_observed_opcode;
          first_refusal_reason = machine->rsp_observed_refusal_reason;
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

    /* A new active SP DMA descriptor: log its bank and destination. */
    if (machine->sp.active.valid && machine->sp.active.token != prev_token) {
      if (machine->sp.active.imem && descriptor_count < MAX_DESCRIPTORS) {
        descriptor_rec *d = &descriptors[descriptor_count++];

        d->tick = tick;
        d->imem = true;
        d->dram_to_sp = machine->sp.active.dram_to_sp;
        d->internal_start = machine->sp.active.internal_start;
        d->payload_bytes = machine->sp.active.payload_bytes;
        d->rsp_pc = machine->rsp.pc;
        d->rsp_halted = (sp_status & T64_RSP_STATUS_HALT) != 0u;
      }
      prev_token = machine->sp.active.token;
    }
    prev_active_valid = machine->sp.active.valid;
    prev_active_imem = machine->sp.active.imem;
    (void)prev_active_valid;
    (void)prev_active_imem;

    /* RSP halt transitions (running to halted): where and why the RSP stopped. */
    {
      bool halted = (sp_status & T64_RSP_STATUS_HALT) != 0u;

      if (halted && !prev_halted && halt_count < MAX_HALTS) {
        halt_rec *h = &halts[halt_count++];

        h->tick = tick;
        h->pc = machine->rsp.pc;
        h->status = sp_status;
        h->sp_pc_register = machine->rsp.pc;
        h->refusal_reason = machine->rsp_observed_refusal_reason;
        h->outcome = machine->rsp_observed_outcome;
      }
      prev_halted = halted;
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
    fprintf(stderr, "queue tracer: cannot write %s\n", out_path);
    t64_machine_destroy(machine);
    return 2;
  }
  fprintf(out, "{\n  \"schema\": \"t64.qtrace-record.v1\",\n");
  fprintf(out, "  \"profile\": \"%s\",\n", profile_id);
  fprintf(out, "  \"completed\": %s,\n", completed ? "true" : "false");
  fprintf(out, "  \"stop_reason\": %u,\n", (unsigned)stop_reason);
  fprintf(out, "  \"ticks\": %llu,\n", (unsigned long long)machine->tick);
  fprintf(out, "  \"completion_tick\": %llu,\n",
          (unsigned long long)completion_tick);
  fprintf(out, "  \"results_block\": ");
  print_hex(out, machine->ram + QT_PHYS_RESULTS, QT_RESULTS_BYTES);
  fprintf(out, ",\n  \"memory\": {\n    \"imem_800\": ");
  print_hex(out, machine->sp_imem + 0x800u, 64u);
  fprintf(out, ",\n    \"dmem_0e4\": %u,\n",
          (unsigned)(((uint32_t)machine->sp_dmem[0xE4] << 8) |
                     machine->sp_dmem[0xE5]));
  fprintf(out, "    \"overlay_table\": ");
  print_hex(out, machine->sp_dmem + 0x008u, 64u);
  fprintf(out, ",\n    \"rdram_out\": ");
  print_hex(out, machine->ram + QT_PHYS_DMA_OUT, 64u);
  fprintf(out, ",\n    \"imem_280_word\": %u,\n",
          (unsigned)bank_word(machine->sp_imem, 0x280u));
  fprintf(out, "    \"dmem_0e0\": %u,\n    \"dmem_058\": %u\n  },\n",
          (unsigned)bank_word(machine->sp_dmem, 0x0E0u),
          (unsigned)bank_word(machine->sp_dmem, 0x058u));
  fprintf(out, "  \"coverage\": {\n    \"offsets\": [\n");
  {
    bool first = true;

    for (i = 0u; i < QT_SWEEP_COUNT; i++) {
      /* the idle episode that belongs to offset i: the first one closing after its A write */
      bool have_episode = false;
      size_t e;
      uint64_t eo = 0u;
      uint64_t ec = 0u;

      if (offsets[i].a_seen) {
        for (e = 0u; e < episode_count; e++) {
          if (episodes[e].close_tick > offsets[i].a_tick) {
            eo = episodes[e].open_tick;
            ec = episodes[e].close_tick;
            have_episode = true;
            break;
          }
        }
      }
      fprintf(out, "%s      {\"offset\": %zu, \"a_write_tick\": %llu, "
                   "\"b_write_tick\": %llu, \"window_open_tick\": %llu, "
                   "\"window_close_tick\": %llu, \"has_window\": %s, "
                   "\"has_b\": %s, \"edges\": %u}",
              first ? "" : ",\n", i, (unsigned long long)offsets[i].a_tick,
              (unsigned long long)offsets[i].b_tick, (unsigned long long)eo,
              (unsigned long long)ec, have_episode ? "true" : "false",
              offsets[i].b_seen ? "true" : "false", (unsigned)offsets[i].edges);
      first = false;
    }
  }
  fprintf(out, "\n    ],\n");
  fprintf(out, "    \"bank_conflict_stalls\": {\"imem\": %llu, \"dmem\": %llu},\n",
          (unsigned long long)stalls_bank[0], (unsigned long long)stalls_bank[1]);
  fprintf(out, "    \"queue_full_stalls\": %llu,\n",
          (unsigned long long)stalls_queue_full);
  fprintf(out, "    \"cycle_edges\": %llu,\n    \"total_edges\": %llu,\n",
          (unsigned long long)cycle_edges, (unsigned long long)total_edges);
  fprintf(out, "    \"idle_episodes\": %zu\n  },\n", episode_count);
  fprintf(out, "  \"refusals\": {\"count\": %llu, \"first\": ",
          (unsigned long long)refusal_count);
  if (have_first_refusal) {
    fprintf(out,
            "{\"tick\": %llu, \"pc\": %u, \"word\": %u, \"reason\": %u}",
            (unsigned long long)first_refusal_tick, (unsigned)first_refusal_pc,
            (unsigned)first_refusal_word, (unsigned)first_refusal_reason);
  } else {
    fprintf(out, "null");
  }
  fprintf(out, "},\n  \"imem_descriptors\": [");
  for (i = 0u; i < descriptor_count; i++) {
    fprintf(out,
            "%s\n    {\"tick\": %llu, \"dram_to_sp\": %s, "
            "\"internal_start\": %u, \"payload_bytes\": %u, \"rsp_pc\": %u, "
            "\"rsp_halted\": %s}",
            i == 0u ? "" : ",", (unsigned long long)descriptors[i].tick,
            descriptors[i].dram_to_sp ? "true" : "false",
            (unsigned)descriptors[i].internal_start,
            (unsigned)descriptors[i].payload_bytes,
            (unsigned)descriptors[i].rsp_pc,
            descriptors[i].rsp_halted ? "true" : "false");
  }
  fprintf(out, "\n  ],\n  \"rsp_halts\": [");
  for (i = 0u; i < halt_count; i++) {
    fprintf(out,
            "%s\n    {\"tick\": %llu, \"pc\": %u, \"status\": %u, "
            "\"refusal_reason\": %u, \"outcome\": %u}",
            i == 0u ? "" : ",", (unsigned long long)halts[i].tick,
            (unsigned)halts[i].pc, (unsigned)halts[i].status,
            (unsigned)halts[i].refusal_reason, (unsigned)halts[i].outcome);
  }
  fprintf(out, "\n  ],\n");
  fprintf(out, "  \"rsp_final\": {\"status\": %u, \"pc\": %u, "
               "\"retired\": %llu, \"stall_slots\": %llu},\n",
          (unsigned)machine->rsp.sp_status, (unsigned)machine->rsp.pc,
          (unsigned long long)machine->rsp.retired_instructions,
          (unsigned long long)machine->rsp.stall_slots);
  fprintf(out, "  \"pins\": {\"label\": \"regression pin\", "
               "\"completion_tick\": %llu, \"stalls_imem\": %llu, "
               "\"stalls_dmem\": %llu, \"refetch_count\": %llu, "
               "\"dmem_0e0\": %u, \"dmem_058\": %u, \"final_sig_more\": %u, "
               "\"digest\": ",
          (unsigned long long)completion_tick, (unsigned long long)stalls_bank[0],
          (unsigned long long)stalls_bank[1],
          (unsigned long long)(stalls_bank[0] + stalls_bank[1]),
          (unsigned)bank_word(machine->sp_dmem, 0x0E0u),
          (unsigned)bank_word(machine->sp_dmem, 0x058u),
          (unsigned)((machine->rsp.sp_status >> 14) & 1u));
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
