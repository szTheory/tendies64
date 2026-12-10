#include "t64_phase17_observe.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "t64_sha256.h"
#include "t64_phase17_run_v1_pins.h"

#ifndef T64_RUNNER_BUILD_ID
#define T64_RUNNER_BUILD_ID "t64-runner-v1-unavailable"
#endif
#ifndef T64_RUNNER_SOURCE_SHA256
#define T64_RUNNER_SOURCE_SHA256 "unavailable"
#endif

#define T64_PHASE17_RDRAM_ELF_ADDRESS UINT32_C(0x00000400)
#define T64_PHASE17_EXCCODE_MASK UINT32_C(0x0000007c)
#define T64_PHASE17_EXCCODE_BREAK UINT32_C(0x00000024)
#define T64_PHASE17_CAUSE_BD UINT32_C(0x80000000)
#define T64_PHASE17_ELF_MAGIC UINT32_C(0x7f454c46)
/* The PI device model stores the DRAM register masked to 24 bits
 * (core/t64_pi.c); the guest writes the KSEG0 form. */
#define T64_PHASE17_PI_DRAM_MASK UINT32_C(0x00ffffff)
/* Stage 2 runs relocated into RDRAM: its DMA cart base is the cart link base
 * aliased through KSEG1 (0x10001150 -> 0xb0001150). The decompress call's
 * retired PC is derived from the existing pins — stage2-entry run PC plus the
 * link delta from the cart base to the decompress-call link PC — so a future
 * pin edit cannot desync it from a second hardcoded literal. */
#define T64_PHASE17_STAGE2_LINK_BASE \
  (T64_PHASE17_RUN_STAGE2_DMA_CART | UINT32_C(0xa0000000))
#define T64_PHASE17_RUN_ELF_DECOMPRESS_RUN_PC \
  (T64_PHASE17_RUN_STAGE2_ENTRY_PC + \
   (T64_PHASE17_RUN_ELF_DECOMPRESS_CALL_PC - T64_PHASE17_STAGE2_LINK_BASE))

static const uint8_t expected_log[] = "tendies64 libdragon 21\n";

static void digest_bytes(const uint8_t *bytes, size_t length,
                         char output[T64_SHA256_HEX_SIZE]) {
  uint8_t digest[T64_SHA256_DIGEST_SIZE];
  t64_sha256_ctx hash;
  t64_sha256_init(&hash);
  t64_sha256_update(&hash, bytes, length);
  t64_sha256_final(&hash, digest);
  t64_sha256_hex(digest, output);
}

static bool digest_text(const uint8_t *bytes, size_t length,
                        char output[T64_SHA256_HEX_SIZE]) {
  if (bytes == NULL || output == NULL) return false;
  digest_bytes(bytes, length, output);
  return true;
}

static bool canonical_pc(char output[T64_REAL_RUN_V1_PC_SIZE], uint32_t pc) {
  int n = snprintf(output, T64_REAL_RUN_V1_PC_SIZE, "%016" PRIx64,
                   (uint64_t)(int64_t)(int32_t)pc);
  return n == 16;
}

static bool canonical_epc(char output[T64_REAL_RUN_V1_PC_SIZE], uint64_t epc) {
  int n = snprintf(output, T64_REAL_RUN_V1_PC_SIZE, "%016" PRIx64, epc);
  return n == 16;
}

/* Append one printable-ASCII entry to the bounded ordered step-event log.
 * KIND is 'w' (bus write32), 'i' (PI_ISSUE), 'd' (PI completion dispatch: a
 * post-issue kind-1 PI record whose trace tuple collides with PI_ISSUE; it
 * records from == to and does not mutate the step), 'c' (PI_COMPLETE), 'x'
 * (PI_CANCEL), or 'f' (PI_REFUSED). Entries are joined by ';'. When the next
 * entry would exceed the buffer, the overflow marker is set and appending
 * stops; the buffer stays NUL-terminated. */
static void step_log_add(t64_phase17_observer *observer, uint64_t tick,
                         char kind, uint32_t address, uint32_t value,
                         uint8_t from, uint8_t to) {
  char entry[96];
  int entry_length;
  size_t separator;
  if (observer == NULL || observer->step_log_overflow) return;
  entry_length = snprintf(entry, sizeof entry,
                          "%" PRIu64 "|%c|%08" PRIx32 "|%08" PRIx32 "|%u|%u",
                          tick, kind, address, value, (unsigned)from,
                          (unsigned)to);
  if (entry_length <= 0 || (size_t)entry_length >= sizeof entry) {
    observer->step_log_overflow = true;
    return;
  }
  separator = observer->step_log_length > 0u ? 1u : 0u;
  if (observer->step_log_length + separator + (size_t)entry_length >=
      T64_REAL_RUN_V1_STEP_LOG_SIZE) {
    observer->step_log_overflow = true;
    return;
  }
  if (separator != 0u) {
    observer->step_log[observer->step_log_length++] = ';';
  }
  memcpy(observer->step_log + observer->step_log_length, entry,
         (size_t)entry_length);
  observer->step_log_length += (size_t)entry_length;
  observer->step_log[observer->step_log_length] = '\0';
}

/* Drop the oldest entry from the bounded SP step-event log: the bytes through
 * the first ';', or the whole buffer when no ';' remains. The remainder moves
 * down, the length shrinks by the removed span, the buffer stays
 * NUL-terminated, and both the drop counter and the overflow flag record the
 * loss. */
static void sp_step_log_drop_oldest(t64_phase17_observer *observer) {
  const char *separator;
  size_t span;
  if (observer == NULL || observer->sp_step_log_length == 0u) return;
  separator = memchr(observer->sp_step_log, ';',
                     observer->sp_step_log_length);
  span = separator != NULL
             ? (size_t)(separator - observer->sp_step_log) + 1u
             : observer->sp_step_log_length;
  memmove(observer->sp_step_log, observer->sp_step_log + span,
          observer->sp_step_log_length - span);
  observer->sp_step_log_length -= span;
  observer->sp_step_log[observer->sp_step_log_length] = '\0';
  observer->sp_step_log_drop_count++;
  observer->sp_step_log_overflow = true;
}

/* Append one printable-ASCII entry to the bounded ordered SP step-event log.
 * The entry shape matches step_log_add, but the from/to fields are always
 * zero. KIND is 'w'/'R' (SP register write/read), 'i'/'c'/'p'/'x' (SP issue/
 * complete/promote/drop), or 'r' (SP refusal; ADDR is the register offset and
 * VAL is the refusal status). Entries are joined by ';'. The log is a bounded
 * tail: when the entry plus separator does not fit, the oldest entries are
 * dropped (and counted) until it does, so the newest entries always survive.
 * The buffer stays NUL-terminated within its capacity. */
static void sp_step_log_add(t64_phase17_observer *observer, uint64_t tick,
                            char kind, uint32_t address, uint32_t value) {
  char entry[96];
  int entry_length;
  size_t separator;
  if (observer == NULL) return;
  entry_length = snprintf(entry, sizeof entry,
                          "%" PRIu64 "|%c|%08" PRIx32 "|%08" PRIx32 "|0|0",
                          tick, kind, address, value);
  if (entry_length <= 0 || (size_t)entry_length >= sizeof entry) {
    observer->sp_step_log_overflow = true;
    return;
  }
  separator = observer->sp_step_log_length > 0u ? 1u : 0u;
  while (observer->sp_step_log_length + separator + (size_t)entry_length >=
         T64_REAL_RUN_V1_SP_STEP_LOG_SIZE) {
    if (observer->sp_step_log_length == 0u) {
      /* A single entry cannot fit even in an empty buffer: record the loss
       * and return without corrupting the buffer. */
      observer->sp_step_log_overflow = true;
      return;
    }
    sp_step_log_drop_oldest(observer);
    separator = observer->sp_step_log_length > 0u ? 1u : 0u;
  }
  if (separator != 0u) {
    observer->sp_step_log[observer->sp_step_log_length++] = ';';
  }
  memcpy(observer->sp_step_log + observer->sp_step_log_length, entry,
         (size_t)entry_length);
  observer->sp_step_log_length += (size_t)entry_length;
  observer->sp_step_log[observer->sp_step_log_length] = '\0';
}

static void retain_first_failure(t64_phase17_observer *observer,
                                 t64_real_run_v1_failure_kind kind,
                                 uint64_t tick) {
  t64_real_run_v1_first_failure *failure;
  if (observer == NULL) return;
  failure = &observer->child.guest.first_failure;
  if (failure->present) return;
  memset(failure, 0, sizeof *failure);
  failure->present = true;
  failure->kind = kind;
  failure->tick = tick;
  if (observer->has_last_cpu &&
      canonical_pc(failure->pc, observer->last_cpu_pc)) {
    failure->has_pc = true;
    (void)snprintf(failure->opcode, sizeof failure->opcode, "%08" PRIx32,
                   observer->last_cpu_opcode);
    failure->has_opcode = true;
  }
  if (observer->saw_exception &&
      canonical_epc(failure->epc, observer->exception_epc)) {
    failure->has_epc = true;
  }
  if (observer->saw_exception_state) {
    failure->has_cause = true;
    failure->cause = observer->exception_cause;
  }
  if (observer->has_last_bus) {
    failure->has_bus = true;
    failure->bus_kind = observer->last_bus_kind == T64_TRACE_KIND_BUS_READ32
                            ? T64_REAL_RUN_V1_BUS_READ32
                            : T64_REAL_RUN_V1_BUS_WRITE32;
    failure->bus_address = observer->last_bus_address;
    failure->bus_value = observer->last_bus_value;
  }
  failure->has_dma_dram_address = observer->pi_has_dram;
  failure->dma_dram_address = observer->pi_dram;
  failure->has_dma_cart_address = observer->pi_has_cart;
  failure->dma_cart_address = observer->pi_cart;
  failure->has_dma_length_register = observer->pi_has_length_register;
  failure->dma_length_register = observer->pi_length_register;
  if (observer->pi_complete_probed) {
    failure->has_pi_complete_probe = true;
    failure->pi_complete_step = observer->pi_complete_step;
    failure->pi_complete_transfer_unavailable =
        observer->pi_complete_transfer_unavailable;
    (void)snprintf(failure->pi_complete_transfer_sha,
                   sizeof failure->pi_complete_transfer_sha, "%s",
                   observer->pi_complete_transfer_sha);
    (void)snprintf(failure->pi_complete_expected_sha,
                   sizeof failure->pi_complete_expected_sha, "%s",
                   T64_PHASE17_RUN_STAGE2_TRANSFER_SHA256);
  }
  if (observer->step_log_length > 0u) {
    failure->has_step_log = true;
    (void)snprintf(failure->step_log, sizeof failure->step_log, "%s",
                   observer->step_log);
    failure->step_log_overflow = observer->step_log_overflow;
    failure->pi_range_read_count = observer->pi_range_read_count;
  }
  if (observer->sp_step_log_length > 0u) {
    failure->has_sp_step_log = true;
    (void)snprintf(failure->sp_step_log, sizeof failure->sp_step_log, "%s",
                   observer->sp_step_log);
    failure->sp_step_log_overflow = observer->sp_step_log_overflow;
    failure->sp_range_read_count = observer->sp_range_read_count;
  }
}

static void fail_observation(t64_phase17_observer *observer,
                             t64_real_run_v1_failure_kind kind,
                             uint64_t tick) {
  if (observer == NULL) return;
  retain_first_failure(observer, kind, tick);
  observer->invalid = true;
}

static bool append_stage(t64_phase17_observer *observer,
                         t64_real_run_v1_stage_kind kind, uint64_t tick,
                         uint32_t pc) {
  t64_real_run_v1_stage *stage;
  if (observer->child.stage_count >= T64_REAL_RUN_V1_MAX_STAGES ||
      (observer->child.stage_count > 0u &&
       kind <= observer->child.stages[observer->child.stage_count - 1u].kind)) {
    fail_observation(observer, T64_REAL_RUN_V1_FAILURE_OBSERVER_INVARIANT,
                     tick);
    return false;
  }
  stage = &observer->child.stages[observer->child.stage_count++];
  memset(stage, 0, sizeof *stage);
  stage->kind = kind;
  stage->tick = tick;
  if (!canonical_pc(stage->pc, pc)) {
    fail_observation(observer, T64_REAL_RUN_V1_FAILURE_OBSERVER_INVARIANT,
                     tick);
    return false;
  }
  return true;
}

static bool hash_rdram_range(t64_machine *machine, uint32_t address,
                             size_t length, char output[65]) {
  uint8_t block[4];
  t64_sha256_ctx hash;
  uint8_t digest[T64_SHA256_DIGEST_SIZE];
  uint32_t value;
  size_t offset;
  if (machine == NULL || output == NULL || length == 0u ||
      (length & 3u) != 0u || (address & 3u) != 0u) return false;
  if (t64_machine_trace_set_enabled(machine, false) != T64_STATUS_OK) {
    return false;
  }
  t64_sha256_init(&hash);
  for (offset = 0u; offset < length; offset += 4u) {
    if (t64_machine_bus_read(machine, address + (uint32_t)offset,
                             4u, &value) != T64_STATUS_OK) {
      (void)t64_machine_trace_set_enabled(machine, true);
      return false;
    }
    block[0] = (uint8_t)(value >> 24);
    block[1] = (uint8_t)(value >> 16);
    block[2] = (uint8_t)(value >> 8);
    block[3] = (uint8_t)value;
    t64_sha256_update(&hash, block, sizeof block);
  }
  t64_sha256_final(&hash, digest);
  t64_sha256_hex(digest, output);
  if (t64_machine_trace_set_enabled(machine, true) != T64_STATUS_OK) {
    return false;
  }
  return true;
}

static bool expected_init_from(t64_real_run_v1_expected *expected,
                               bool qualifying, bool allow_longer,
                               uint64_t guest_bound, uint64_t wall_ms) {
  const char *core_build;
  const char *revision;
  const char *runner_build_prefix = "t64-runner-v1-";
  const size_t prefix_length = sizeof "t64-runner-v1-" - 1u;
  size_t i;
  if (expected == NULL) return false;
  memset(expected, 0, sizeof *expected);
  core_build = t64_build_identity();
  revision = t64_source_revision();
  if (core_build == NULL || strlen(core_build) != 13u + 64u ||
      strncmp(core_build, "t64-build-v1-", 13u) != 0 || revision == NULL ||
      strlen(revision) != 40u ||
      strncmp(T64_RUNNER_BUILD_ID, runner_build_prefix, prefix_length) != 0 ||
      strlen(T64_RUNNER_BUILD_ID) != prefix_length + 64u ||
      strlen(T64_RUNNER_SOURCE_SHA256) != 64u) {
    return false;
  }
  for (i = 0u; i < 64u; i++) {
    const char a = T64_RUNNER_BUILD_ID[prefix_length + i];
    const char b = T64_RUNNER_SOURCE_SHA256[i];
    if (!((a >= '0' && a <= '9') || (a >= 'a' && a <= 'f')) ||
        !((b >= '0' && b <= '9') || (b >= 'a' && b <= 'f'))) {
      return false;
    }
  }
  (void)snprintf(expected->identity.rom_sha256,
                 sizeof expected->identity.rom_sha256, "%s",
                 T64_PHASE17_RUN_ROM_SHA256);
  (void)snprintf(expected->identity.profile_id,
                 sizeof expected->identity.profile_id, "%s",
                 T64_PHASE17_RUN_PROFILE_ID);
  (void)snprintf(expected->identity.profile_sha256,
                 sizeof expected->identity.profile_sha256, "%s",
                 T64_PHASE17_RUN_PROFILE_SHA256);
  (void)snprintf(expected->identity.boot_policy_sha256,
                 sizeof expected->identity.boot_policy_sha256, "%s",
                 T64_PHASE17_RUN_BOOT_POLICY_SHA256);
  (void)snprintf(expected->identity.binding_sha256,
                 sizeof expected->identity.binding_sha256, "%s",
                 T64_PHASE17_RUN_BINDING_SHA256);
  (void)snprintf(expected->identity.input_sha256,
                 sizeof expected->identity.input_sha256, "%s",
                 T64_PHASE17_RUN_INPUT_SHA256);
  (void)snprintf(expected->identity.core_build_sha256,
                 sizeof expected->identity.core_build_sha256, "%s",
                 core_build + 13u);
  if (!digest_text((const uint8_t *)revision, strlen(revision),
                   expected->identity.core_source_sha256)) {
    return false;
  }
  (void)snprintf(expected->identity.runner_build_sha256,
                 sizeof expected->identity.runner_build_sha256, "%s",
                 &T64_RUNNER_BUILD_ID[prefix_length]);
  (void)snprintf(expected->identity.runner_source_sha256,
                 sizeof expected->identity.runner_source_sha256, "%s",
                 T64_RUNNER_SOURCE_SHA256);
  expected->qualifying = qualifying;
  expected->allow_longer_nonqualifying_bound = allow_longer;
  expected->guest_bound = guest_bound;
  expected->wall_ms = wall_ms;
  expected->expected_log = expected_log;
  expected->expected_log_bytes = T64_PHASE17_RUN_EXPECTED_LOG_BYTES;
  (void)snprintf(expected->expected_log_sha256,
                 sizeof expected->expected_log_sha256, "%s",
                 T64_PHASE17_RUN_EXPECTED_LOG_SHA256);

  canonical_pc(expected->expected_boot_stages[0].pc,
               T64_PHASE17_RUN_PREPARED_PC);
  canonical_pc(expected->expected_boot_stages[1].pc,
               T64_PHASE17_RUN_FIRST_RETIRE_PC);
  (void)snprintf(expected->expected_boot_stages[1].detail.instruction,
                 sizeof expected->expected_boot_stages[1].detail.instruction,
                 "%08" PRIx32, T64_PHASE17_RUN_FIRST_RETIRE_OPCODE);
  canonical_pc(expected->expected_boot_stages[2].pc,
               T64_PHASE17_RUN_STAGE2_DMA_PC);
  expected->expected_boot_stages[2].detail.dma.dram_address =
      T64_PHASE17_RUN_STAGE2_DMA_DRAM;
  expected->expected_boot_stages[2].detail.dma.cart_address =
      T64_PHASE17_RUN_STAGE2_DMA_CART;
  expected->expected_boot_stages[2].detail.dma.length =
      T64_PHASE17_RUN_STAGE2_DMA_BYTES;
  canonical_pc(expected->expected_boot_stages[3].pc,
               T64_PHASE17_RUN_STAGE2_ENTRY_PC);
  canonical_pc(expected->expected_boot_stages[4].pc,
               T64_PHASE17_RUN_ELF_DECOMPRESS_CALL_PC);
  (void)snprintf(expected->expected_boot_stages[4].detail.elf_sha256,
                 sizeof expected->expected_boot_stages[4].detail.elf_sha256,
                 "%s", T64_PHASE17_RUN_DECODED_ELF_SHA256);
  canonical_pc(expected->expected_boot_stages[5].pc,
               T64_PHASE17_RUN_STAGE3_ENTRY_PC);
  canonical_pc(expected->expected_boot_stages[6].pc,
               T64_PHASE17_RUN_ELF_ENTRY_PC);
  canonical_pc(expected->completion_pc, T64_PHASE17_RUN_COMPLETION_PC);
  (void)snprintf(expected->completion_opcode,
                 sizeof expected->completion_opcode, "%s",
                 T64_PHASE17_RUN_COMPLETION_OPCODE);
  expected->completion_break_code = T64_PHASE17_RUN_COMPLETION_BREAK_CODE;
  return true;
}

bool t64_phase17_expected_init(t64_real_run_v1_expected *expected) {
  return expected_init_from(expected, true, false, T64_REAL_RUN_V1_GUEST_TICKS,
                            T64_REAL_RUN_V1_WALL_MS);
}

bool t64_phase17_expected_init_diagnostic(t64_real_run_v1_expected *expected,
                                          uint64_t guest_bound) {
  return expected_init_from(expected, false,
                            guest_bound > T64_REAL_RUN_V1_GUEST_TICKS,
                            guest_bound, T64_REAL_RUN_V1_WALL_MS);
}

/* The additive Phase 18 long-form qualifying contract: the same sealed Phase 17
 * pins, qualifying true, and the 3,125,000-tick bound. It is a separate entry
 * point so the sealed 600,000-tick and diagnostic selections stay unchanged. */
bool t64_phase18_expected_init_longform(t64_real_run_v1_expected *expected) {
  return expected_init_from(expected, true, false,
                            T64_REAL_RUN_V1_GUEST_TICKS_LONGFORM,
                            T64_REAL_RUN_V1_WALL_MS);
}

void t64_phase17_observer_init(t64_phase17_observer *observer,
                               const t64_real_run_v1_expected *expected) {
  if (observer == NULL) return;
  memset(observer, 0, sizeof *observer);
  if (expected == NULL) {
    observer->invalid = true;
    return;
  }
  observer->expected = *expected;
  observer->child.identity = expected->identity;
  observer->child.guest_bound = expected->guest_bound;
}

bool t64_phase17_observe_trace(t64_phase17_observer *observer,
                               t64_machine *machine,
                               const t64_trace_record *record) {
  uint32_t pc;
  uint32_t opcode;
  if (observer == NULL || machine == NULL || record == NULL ||
      observer->invalid) return false;
  /* Once the sealed BREAK exception has been observed, later instructions in
   * the same bounded advance slice are outside the guest result. */
  if (observer->saw_completion) return true;
  pc = (uint32_t)(record->value >> 32);
  opcode = (uint32_t)record->value;
  if (record->device == T64_TRACE_DEVICE_MACHINE &&
      record->kind == T64_TRACE_KIND_CPU_RETIREMENT) {
    observer->has_last_cpu = true;
    observer->last_cpu_pc = pc;
    observer->last_cpu_opcode = opcode;
  }
  if (record->device == T64_TRACE_DEVICE_MACHINE &&
      record->kind == T64_TRACE_KIND_CPU_UNSUPPORTED) {
    /* This terminal trace carries the attempted PC/opcode, which is more
     * precise than the last successfully retired instruction. */
    observer->has_last_cpu = true;
    observer->last_cpu_pc = pc;
    observer->last_cpu_opcode = opcode;
    retain_first_failure(observer,
                         T64_REAL_RUN_V1_FAILURE_UNSUPPORTED_EXECUTION,
                         record->tick);
    return true;
  }
  if (record->device == T64_TRACE_DEVICE_BUS &&
      (record->kind == T64_TRACE_KIND_BUS_READ32 ||
       record->kind == T64_TRACE_KIND_BUS_WRITE32)) {
    observer->has_last_bus = true;
    observer->last_bus_kind = record->kind;
    observer->last_bus_address = (uint32_t)(record->value >> 32);
    observer->last_bus_value = (uint32_t)record->value;
  }

  if (record->device == T64_TRACE_DEVICE_MACHINE &&
      record->kind == T64_TRACE_KIND_CPU_ENTRY &&
      (uint32_t)record->value == T64_PHASE17_RUN_PREPARED_PC &&
      observer->child.stage_count == 0u) {
    if (!append_stage(observer, T64_REAL_RUN_V1_STAGE_PREPARED_IPL3_ENTRY,
                      record->tick, T64_PHASE17_RUN_PREPARED_PC)) return false;
  }
  if (record->device == T64_TRACE_DEVICE_MACHINE &&
      record->kind == T64_TRACE_KIND_CPU_RETIREMENT) {
    observer->child.retired++;
    if (observer->child.stage_count == 1u) {
      if (pc != T64_PHASE17_RUN_FIRST_RETIRE_PC ||
          opcode != T64_PHASE17_RUN_FIRST_RETIRE_OPCODE) {
        fail_observation(observer,
                         T64_REAL_RUN_V1_FAILURE_FIRST_RETIREMENT,
                         record->tick);
        return false;
      }
      if (!append_stage(observer, T64_REAL_RUN_V1_STAGE_IPL3_FIRST_RETIRE,
                        record->tick, pc)) return false;
      (void)snprintf(observer->child.stages[1].detail.instruction,
                     sizeof observer->child.stages[1].detail.instruction,
                     "%08" PRIx32, opcode);
    } else if (observer->pi_issue_matched && !observer->pi_dma_pc_retired &&
               pc == T64_PHASE17_RUN_STAGE2_DMA_PC) {
      if (record->tick != observer->pi_issue_tick) {
        fail_observation(observer, T64_REAL_RUN_V1_FAILURE_STAGE2_DMA,
                         record->tick);
        return false;
      }
      observer->pi_dma_pc_retired = true;
      observer->pi_dma_pc_tick = record->tick;
    } else if (observer->child.stage_count == 3u && observer->pi_completed &&
               pc == T64_PHASE17_RUN_STAGE2_ENTRY_PC) {
      if (!append_stage(observer, T64_REAL_RUN_V1_STAGE_STAGE2_ENTRY,
                        record->tick, pc)) return false;
    } else if (observer->child.stage_count == 4u &&
               pc == T64_PHASE17_RUN_STAGE3_ENTRY_PC) {
      char loaded_sha[T64_SHA256_HEX_SIZE];
      if (!observer->saw_elf_magic || !observer->saw_decompress_call ||
          !hash_rdram_range(machine, T64_PHASE17_RDRAM_ELF_ADDRESS,
                            T64_PHASE17_RUN_DECODED_ELF_BYTES, loaded_sha) ||
          strcmp(loaded_sha, T64_PHASE17_RUN_DECODED_ELF_SHA256) != 0 ||
          !append_stage(observer, T64_REAL_RUN_V1_STAGE_EMBEDDED_ELF_LOAD,
                        record->tick, T64_PHASE17_RUN_ELF_DECOMPRESS_CALL_PC)) {
        /* This is the observer's own invariant — elf magic, decompress-call
         * recognition, and the decoded-ELF digest — not a core instruction
         * refusal. */
        fail_observation(observer, T64_REAL_RUN_V1_FAILURE_OBSERVER_INVARIANT,
                         record->tick);
        return false;
      }
      (void)snprintf(observer->child.stages[4].detail.elf_sha256,
                     sizeof observer->child.stages[4].detail.elf_sha256,
                     "%s", loaded_sha);
      if (!append_stage(observer, T64_REAL_RUN_V1_STAGE_STAGE3_ENTRY,
                        record->tick, pc)) return false;
    } else if (observer->child.stage_count == 6u &&
               pc == T64_PHASE17_RUN_ELF_ENTRY_PC) {
      if (!append_stage(observer, T64_REAL_RUN_V1_STAGE_ELF_ENTRY,
                        record->tick, pc)) return false;
    }
    if (pc == T64_PHASE17_RUN_ELF_DECOMPRESS_RUN_PC &&
        observer->child.stage_count >= 4u) {
      observer->saw_decompress_call = true;
      observer->decompress_tick = record->tick;
    }
  }
  if (record->device == T64_TRACE_DEVICE_BUS &&
      record->kind == T64_TRACE_KIND_BUS_WRITE32) {
    const uint32_t address = (uint32_t)(record->value >> 32);
    const uint32_t value = (uint32_t)record->value;
    if (address == UINT32_C(0x04600000)) {
      const uint8_t before = observer->pi_write_step;
      observer->pi_dram = value;
      observer->pi_has_dram = true;
      /* The PI model masks the DRAM register to 24 bits; the guest writes the
       * KSEG0 form, so compare the masked value against the physical pin. */
      observer->pi_write_step =
          (value & T64_PHASE17_PI_DRAM_MASK) ==
                  T64_PHASE17_RUN_STAGE2_DMA_DRAM
              ? 1u
              : 0u;
      step_log_add(observer, record->tick, 'w', address, value, before,
                   observer->pi_write_step);
    } else if (address == UINT32_C(0x04600004)) {
      const uint8_t before = observer->pi_write_step;
      observer->pi_cart = value;
      observer->pi_has_cart = true;
      observer->pi_write_step =
          observer->pi_write_step == 1u &&
                  value == T64_PHASE17_RUN_STAGE2_DMA_CART
              ? 2u
              : 0u;
      step_log_add(observer, record->tick, 'w', address, value, before,
                   observer->pi_write_step);
    } else if (address == UINT32_C(0x0460000c)) {
      const uint8_t before = observer->pi_write_step;
      bool mismatch = false;
      observer->pi_length_register = value;
      observer->pi_has_length_register = true;
      /* The length write's BUS_WRITE32 is traced after start_dma emits
       * PI_ISSUE, so the issue marker must already be present here. */
      if (observer->pi_issued && before == 3u) {
        if (value == T64_PHASE17_RUN_STAGE2_DMA_BYTES - 1u) {
          observer->pi_write_step = 4u;
        } else {
          mismatch = true;
        }
      } else {
        observer->pi_write_step = 0u;
      }
      step_log_add(observer, record->tick, 'w', address, value, before,
                   observer->pi_write_step);
      if (mismatch) {
        fail_observation(observer, T64_REAL_RUN_V1_FAILURE_STAGE2_DMA,
                         record->tick);
        return false;
      }
    } else if (address >= UINT32_C(0x04600000) &&
               address <= UINT32_C(0x04600030)) {
      const uint8_t before = observer->pi_write_step;
      observer->pi_write_step = 0u;
      step_log_add(observer, record->tick, 'w', address, value, before, 0u);
    } else if ((address >= UINT32_C(0x04040000) &&
                address < UINT32_C(0x04040020)) ||
               address == UINT32_C(0x04080000)) {
      /* An accepted SP register/PC write: SP registers 0x04040000..0x0404001f
       * and SP_PC 0x04080000. A refused write never reaches trace_bus and is
       * recorded instead as an SP_REFUSED 'r' entry. */
      sp_step_log_add(observer, record->tick, 'w', address, value);
    }
  }
  if (record->device == T64_TRACE_DEVICE_BUS &&
      record->kind == T64_TRACE_KIND_BUS_READ32) {
    const uint32_t read_address = (uint32_t)(record->value >> 32);
    if (read_address >= UINT32_C(0x04600000) &&
        read_address <= UINT32_C(0x04600030)) {
      observer->pi_range_read_count++;
    }
    if ((read_address >= UINT32_C(0x04040000) &&
         read_address < UINT32_C(0x04040020)) ||
        read_address == UINT32_C(0x04080000)) {
      const bool first_read = observer->sp_range_read_count == 0u;
      observer->sp_range_read_count++;
      /* Count every SP-range read, but log only the first: the boot polling
       * would otherwise consume the bounded log before the terminal record. */
      if (first_read) {
        sp_step_log_add(observer, record->tick, 'R', read_address,
                        (uint32_t)record->value);
      }
    }
  }
  if (record->device == T64_TRACE_DEVICE_SP) {
    /* Filter by device before kind: the SP kind numbers (1..5) collide with
     * the BUS and PI kind numbers. */
    char sp_kind = '\0';
    uint32_t sp_address = 0u;
    uint32_t sp_value = 0u;
    switch (record->kind) {
    case T64_TRACE_KIND_SP_ISSUE:
      sp_kind = 'i';
      sp_value = (uint32_t)record->value;
      break;
    case T64_TRACE_KIND_SP_COMPLETE:
      sp_kind = 'c';
      sp_value = (uint32_t)record->value;
      break;
    case T64_TRACE_KIND_SP_PROMOTE:
      sp_kind = 'p';
      sp_value = (uint32_t)record->value;
      break;
    case T64_TRACE_KIND_SP_DROP:
      sp_kind = 'x';
      sp_value = (uint32_t)record->value;
      break;
    case T64_TRACE_KIND_SP_REFUSED:
      /* The scheduler dispatches its RSP-issue opportunity as
       * (T64_DEVICE_SP, T64_SP_EVENT_RSP_ISSUE == 2, value 0), which collides
       * with the explicit SP_REFUSED kind. A refusal always carries a nonzero
       * t64_status in the upper 32 bits, so a zero value is the scheduler
       * trace, not a refusal. */
      if ((record->value >> 32) == UINT64_C(0)) break;
      sp_kind = 'r';
      sp_address = (uint32_t)record->value;
      sp_value = (uint32_t)(record->value >> 32);
      break;
    default:
      break;
    }
    if (sp_kind != '\0') {
      sp_step_log_add(observer, record->tick, sp_kind, sp_address, sp_value);
    }
  }
  if (record->device == T64_TRACE_DEVICE_PI &&
      record->kind == T64_TRACE_KIND_PI_ISSUE) {
    const uint8_t before = observer->pi_write_step;
    if (observer->pi_write_step == 2u && observer->pi_has_dram &&
        observer->pi_has_cart &&
        (observer->pi_dram & T64_PHASE17_PI_DRAM_MASK) ==
            T64_PHASE17_RUN_STAGE2_DMA_DRAM &&
        observer->pi_cart == T64_PHASE17_RUN_STAGE2_DMA_CART &&
        observer->child.stage_count == 2u && !observer->pi_issued) {
      observer->pi_token = record->value;
      observer->pi_issue_tick = record->tick;
      observer->pi_issued = true;
      observer->pi_issue_matched = true;
      observer->pi_write_step = 3u;
      step_log_add(observer, record->tick, 'i', 0u, (uint32_t)record->value,
                   before, observer->pi_write_step);
    } else if (observer->pi_issued) {
      /* The single stage-2 DMA was already matched. A further kind-1 PI
       * record is the scheduler's PI completion dispatch: its event trace
       * tuple (device 3, kind 1, value = length) collides numerically with
       * PI_ISSUE. Record it as a non-resetting 'd' entry so the raw log
       * stays honest, and leave the write step unchanged. */
      step_log_add(observer, record->tick, 'd', 0u, (uint32_t)record->value,
                   observer->pi_write_step, observer->pi_write_step);
    } else {
      step_log_add(observer, record->tick, 'i', 0u, (uint32_t)record->value,
                   before, 0u);
      if (observer->child.stage_count == 2u && !observer->pi_issued) {
        fail_observation(observer, T64_REAL_RUN_V1_FAILURE_STAGE2_DMA,
                         record->tick);
        return false;
      }
      observer->pi_write_step = 0u;
    }
  }
  if (record->device == T64_TRACE_DEVICE_PI &&
      record->kind == T64_TRACE_KIND_PI_COMPLETE && observer->pi_issued &&
      record->value == observer->pi_token && !observer->pi_completed &&
      observer->pi_dma_pc_retired) {
    bool have_transfer_sha;
    /* Record the completion sub-check facts before either check can fail, so
     * one run distinguishes a step-state mismatch from a transferred-RDRAM
     * digest mismatch. The digest is read from the machine, never synthesized. */
    step_log_add(observer, record->tick, 'c', 0u, (uint32_t)record->value,
                 observer->pi_write_step, observer->pi_write_step);
    observer->pi_complete_probed = true;
    observer->pi_complete_step = observer->pi_write_step;
    observer->pi_complete_transfer_unavailable = false;
    observer->pi_complete_transfer_sha[0] = '\0';
    have_transfer_sha = hash_rdram_range(
        machine, T64_PHASE17_RUN_STAGE2_DMA_DRAM,
        T64_PHASE17_RUN_STAGE2_DMA_BYTES,
        observer->pi_complete_transfer_sha);
    if (!have_transfer_sha) {
      observer->pi_complete_transfer_unavailable = true;
      observer->pi_complete_transfer_sha[0] = '\0';
    }
    /* Derive the stage-2 DMA milestone from the latched machine state, not
     * from the trace-order write-sequence counter: a correctly latched,
     * byte-correct transfer must not be disturbed by a future trace-record
     * classification surprise. pi_write_step remains a diagnostic and the
     * issue-order gate only; the transferred-RDRAM digest check below is
     * unchanged. */
    if (!observer->pi_has_dram ||
        (observer->pi_dram & T64_PHASE17_PI_DRAM_MASK) !=
            T64_PHASE17_RUN_STAGE2_DMA_DRAM ||
        !observer->pi_has_cart ||
        observer->pi_cart != T64_PHASE17_RUN_STAGE2_DMA_CART ||
        !observer->pi_has_length_register ||
        observer->pi_length_register !=
            (T64_PHASE17_RUN_STAGE2_DMA_BYTES - 1u)) {
      fail_observation(observer, T64_REAL_RUN_V1_FAILURE_STAGE2_DMA,
                       record->tick);
      return false;
    }
    if (!have_transfer_sha ||
        strcmp(observer->pi_complete_transfer_sha,
               T64_PHASE17_RUN_STAGE2_TRANSFER_SHA256) != 0) {
      fail_observation(observer, T64_REAL_RUN_V1_FAILURE_STAGE2_DMA,
                       record->tick);
      return false;
    }
    observer->pi_completed = true;
    if (!append_stage(observer, T64_REAL_RUN_V1_STAGE_STAGE2_DMA,
                      observer->pi_dma_pc_tick,
                      T64_PHASE17_RUN_STAGE2_DMA_PC)) return false;
    observer->child.stages[2].detail.dma.dram_address =
        T64_PHASE17_RUN_STAGE2_DMA_DRAM;
    observer->child.stages[2].detail.dma.cart_address =
        T64_PHASE17_RUN_STAGE2_DMA_CART;
    observer->child.stages[2].detail.dma.length =
        T64_PHASE17_RUN_STAGE2_DMA_BYTES;
  }
  if (record->device == T64_TRACE_DEVICE_PI &&
      (record->kind == T64_TRACE_KIND_PI_CANCEL ||
       record->kind == T64_TRACE_KIND_PI_REFUSED)) {
    step_log_add(observer, record->tick,
                 record->kind == T64_TRACE_KIND_PI_CANCEL ? 'x' : 'f', 0u,
                 (uint32_t)record->value, observer->pi_write_step,
                 observer->pi_write_step);
  }
  if (record->device == T64_TRACE_DEVICE_BUS &&
      record->kind == T64_TRACE_KIND_BUS_READ32 &&
      (uint32_t)(record->value >> 32) == T64_PHASE17_RUN_ELF_MAGIC_CART &&
      (uint32_t)record->value == T64_PHASE17_ELF_MAGIC &&
      observer->child.stage_count >= 4u) {
    observer->saw_elf_magic = true;
  }
  if (record->device == T64_TRACE_DEVICE_MACHINE &&
      record->kind == T64_TRACE_KIND_CPU_EXCEPTION) {
    observer->saw_exception = true;
    observer->saw_exception_state = false;
    observer->exception_tick = record->tick;
    observer->exception_epc = record->value;
  } else if (record->device == T64_TRACE_DEVICE_MACHINE &&
             record->kind == T64_TRACE_KIND_CPU_EXCEPTION_STATE &&
             observer->saw_exception &&
             record->tick == observer->exception_tick) {
    const uint64_t expected_epc =
        (uint64_t)(int64_t)(int32_t)T64_PHASE17_RUN_COMPLETION_PC;
    const bool matches_expected_epc =
        observer->exception_epc == expected_epc;
    observer->saw_exception_state = true;
    observer->exception_cause = (uint32_t)record->value;
    if (!matches_expected_epc ||
        (observer->exception_cause & T64_PHASE17_EXCCODE_MASK) !=
              T64_PHASE17_EXCCODE_BREAK ||
        (observer->exception_cause & T64_PHASE17_CAUSE_BD) != 0u) {
      fail_observation(observer,
                       T64_REAL_RUN_V1_FAILURE_COMPLETION_EXCEPTION,
                       record->tick);
      return false;
    }
    observer->saw_completion = true;
    observer->completion_tick = record->tick;
    observer->completion_pc = T64_PHASE17_RUN_COMPLETION_PC;
  }
  return true;
}

/* Record the machine's authoritative terminal stop in the additive core_stop
 * object. Only a known numeric core stop reason (T64_STOP_REASON_BOUND through
 * T64_STOP_REASON_GUEST_COMPLETION) is recorded; the UINT32_MAX sentinel seeded
 * by T64_STOP_RESULT_INIT_WITH before any advance leaves core_stop absent, so
 * the writer's core_stop_reason_names[] is never indexed out of range. */
static void record_core_stop(t64_phase17_observer *observer,
                             uint32_t stop_reason, uint64_t stop_tick,
                             const t64_cpu_stop_detail *stop_detail,
                             uint64_t retired) {
  t64_real_run_v1_core_stop *core_stop;
  if (observer == NULL) return;
  if (stop_reason < T64_STOP_REASON_BOUND ||
      stop_reason > T64_STOP_REASON_GUEST_COMPLETION) {
    return;
  }
  core_stop = &observer->child.guest.core_stop;
  observer->child.guest.has_core_stop = true;
  memset(core_stop, 0, sizeof *core_stop);
  core_stop->reason = stop_reason;
  core_stop->tick = stop_tick;
  core_stop->retired = stop_detail != NULL ? stop_detail->retired_instructions
                                           : retired;
  if (stop_detail != NULL) {
    core_stop->has_pc = true;
    core_stop->pc = stop_detail->pc;
    core_stop->has_opcode = true;
    core_stop->opcode = stop_detail->opcode;
  }
}

bool t64_phase17_observer_finish(t64_phase17_observer *observer,
                                 t64_machine *machine,
                                 const uint8_t *output, size_t output_length,
                                 uint64_t guest_ticks, uint64_t retired,
                                 bool trace_lost, uint32_t stop_reason,
                                 uint64_t stop_tick,
                                 const t64_cpu_stop_detail *stop_detail,
                                 t64_real_run_v1_child *child_out) {
  uint32_t fetched = 0u;
  char output_sha[T64_SHA256_HEX_SIZE];
  t64_real_run_v1_stage *completion;
  if (observer == NULL || machine == NULL || child_out == NULL ||
      output_length > T64_REAL_RUN_V1_MAX_LOG_BYTES ||
      (output_length > 0u && output == NULL)) return false;
  observer->child.progress_known = true;
  observer->child.guest_ticks = guest_ticks;
  observer->child.retired = retired;
  observer->child.trace_lost = trace_lost;
  observer->child.guest.log_bytes = output_length;
  digest_bytes(output, output_length, output_sha);
  (void)snprintf(observer->child.guest.log_sha256,
                 sizeof observer->child.guest.log_sha256, "%s", output_sha);
  if (trace_lost || observer->invalid) {
    if (!observer->child.guest.first_failure.present) {
      retain_first_failure(observer,
                           trace_lost ? T64_REAL_RUN_V1_FAILURE_TRACE_LOST
                                      : T64_REAL_RUN_V1_FAILURE_OBSERVER_INVARIANT,
                           guest_ticks);
    }
    record_core_stop(observer, stop_reason, stop_tick, stop_detail, retired);
    /* A lost trace is unchanged; an observer validation failure is a distinct
     * observer-error, never a synthesized core instruction refusal. */
    observer->child.guest.stop_kind =
        trace_lost ? T64_REAL_RUN_V1_STOP_UNSUPPORTED
                   : T64_REAL_RUN_V1_STOP_OBSERVER_ERROR;
    observer->child.guest.has_completion = false;
    *child_out = observer->child;
    return true;
  }
  if (observer->saw_completion) {
    if (!observer->saw_exception || !observer->saw_exception_state ||
        observer->exception_tick != observer->completion_tick ||
        observer->exception_epc !=
            (uint64_t)(int64_t)(int32_t)T64_PHASE17_RUN_COMPLETION_PC ||
        (observer->exception_cause & T64_PHASE17_EXCCODE_MASK) !=
            T64_PHASE17_EXCCODE_BREAK ||
        (observer->exception_cause & T64_PHASE17_CAUSE_BD) != 0u ||
        observer->completion_pc != T64_PHASE17_RUN_COMPLETION_PC ||
        observer->completion_tick != guest_ticks ||
        observer->child.stage_count != T64_REAL_RUN_V1_EXPECTED_BOOT_STAGES ||
        !observer->saw_elf_magic || !observer->saw_decompress_call ||
        strcmp(observer->child.stages[4].detail.elf_sha256,
               T64_PHASE17_RUN_DECODED_ELF_SHA256) != 0) {
      fail_observation(observer, T64_REAL_RUN_V1_FAILURE_OBSERVER_INVARIANT,
                       observer->completion_tick);
      observer->child.guest.stop_kind = T64_REAL_RUN_V1_STOP_UNSUPPORTED;
      observer->child.guest.has_completion = false;
      *child_out = observer->child;
      return true;
    }
    if (t64_machine_trace_set_enabled(machine, false) != T64_STATUS_OK ||
        t64_machine_bus_read(machine, T64_PHASE17_RUN_COMPLETION_PC &
                                          UINT32_C(0x1fffffff),
                             4u, &fetched) != T64_STATUS_OK) {
      fail_observation(observer,
                       T64_REAL_RUN_V1_FAILURE_COMPLETION_INSTRUCTION,
                       observer->completion_tick);
      observer->child.guest.stop_kind = T64_REAL_RUN_V1_STOP_UNSUPPORTED;
      observer->child.guest.has_completion = false;
      *child_out = observer->child;
      return true;
    }
    observer->completion_opcode = fetched;
    if (observer->completion_opcode != UINT32_C(0x000d000d) ||
        observer->child.stage_count != T64_REAL_RUN_V1_MAX_STAGES - 1u) {
      fail_observation(observer,
                       T64_REAL_RUN_V1_FAILURE_COMPLETION_INSTRUCTION,
                       observer->completion_tick);
      observer->child.guest.stop_kind = T64_REAL_RUN_V1_STOP_UNSUPPORTED;
      observer->child.guest.has_completion = false;
      *child_out = observer->child;
      return true;
    }
    observer->child.guest.stop_kind = T64_REAL_RUN_V1_STOP_BREAK;
    observer->child.guest.has_completion = true;
    observer->child.guest.completion_tick = observer->completion_tick;
    observer->child.guest.break_code = T64_PHASE17_RUN_COMPLETION_BREAK_CODE;
    canonical_pc(observer->child.guest.completion_pc,
                 observer->completion_pc);
    (void)snprintf(observer->child.guest.completion_opcode,
                   sizeof observer->child.guest.completion_opcode,
                   "%08" PRIx32, observer->completion_opcode);
    completion = &observer->child.stages[observer->child.stage_count++];
    memset(completion, 0, sizeof *completion);
    completion->kind = T64_REAL_RUN_V1_STAGE_COMPLETION_BREAK;
    completion->tick = observer->completion_tick;
    canonical_pc(completion->pc, observer->completion_pc);
    (void)snprintf(completion->detail.completion.opcode,
                   sizeof completion->detail.completion.opcode,
                   "%08" PRIx32, observer->completion_opcode);
    completion->detail.completion.break_code =
        T64_PHASE17_RUN_COMPLETION_BREAK_CODE;
  } else {
    const bool bound = stop_reason == T64_STOP_REASON_BOUND;
    record_core_stop(observer, stop_reason, stop_tick, stop_detail, retired);
    observer->child.guest.stop_kind =
        bound ? T64_REAL_RUN_V1_STOP_GUEST_BOUND
              : T64_REAL_RUN_V1_STOP_UNSUPPORTED;
    if (!observer->child.guest.first_failure.present) {
      const t64_real_run_v1_failure_kind kind =
          bound ? T64_REAL_RUN_V1_FAILURE_GUEST_BOUND
                : observer->saw_exception
                      ? T64_REAL_RUN_V1_FAILURE_COMPLETION_EXCEPTION
                      : T64_REAL_RUN_V1_FAILURE_UNSUPPORTED_EXECUTION;
      retain_first_failure(observer, kind, guest_ticks);
    }
  }
  *child_out = observer->child;
  return true;
}
