#include <stdbool.h>
#include <inttypes.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "t64_phase17_observe.h"
#include "t64_phase17_run_v1_pins.h"

static unsigned checks;
static unsigned failures;

typedef struct {
  size_t outstanding;
} allocator_state;

static void check(const char *name, bool passed) {
  checks++;
  printf("%s %u - %s\n", passed ? "ok" : "not ok", checks, name);
  if (!passed) failures++;
}

static uint64_t retirement(uint32_t pc, uint32_t opcode) {
  return ((uint64_t)pc << 32) | opcode;
}

static uint64_t bus_write(uint32_t address, uint32_t value) {
  return ((uint64_t)address << 32) | value;
}

static t64_trace_record record(uint64_t tick, uint32_t device, uint32_t kind,
                               uint64_t value) {
  t64_trace_record result;
  result.tick = tick;
  result.device = device;
  result.kind = kind;
  result.value = value;
  return result;
}

static bool finish_failure_stop(t64_phase17_observer *observer,
                                t64_machine *machine, uint64_t guest_ticks,
                                uint64_t retired, uint32_t stop_reason,
                                uint64_t stop_tick,
                                const t64_cpu_stop_detail *stop_detail,
                                t64_real_run_v1_child *child) {
  return t64_phase17_observer_finish(observer, machine, NULL, 0u, guest_ticks,
                                     retired, false, stop_reason, stop_tick,
                                     stop_detail, child);
}

static bool finish_failure(t64_phase17_observer *observer,
                           t64_machine *machine,
                           uint64_t guest_ticks, uint64_t retired,
                           t64_real_run_v1_child *child) {
  return finish_failure_stop(observer, machine, guest_ticks, retired,
                             T64_STOP_REASON_CPU_UNSUPPORTED, guest_ticks,
                             NULL, child);
}

/* Drive the real stage-2 order through the PI_ISSUE and the DMA-PC
 * retirement that the completion validation requires. Ticks are fixed so a
 * caller can append the length write and completion at known ticks. */
static bool drive_stage2_issue(t64_phase17_observer *observer,
                               t64_machine *machine) {
  t64_trace_record trace;
  trace = record(0u, T64_TRACE_DEVICE_MACHINE, T64_TRACE_KIND_CPU_ENTRY,
                 T64_PHASE17_RUN_PREPARED_PC);
  if (!t64_phase17_observe_trace(observer, machine, &trace)) return false;
  trace = record(1u, T64_TRACE_DEVICE_MACHINE, T64_TRACE_KIND_CPU_RETIREMENT,
                 retirement(T64_PHASE17_RUN_FIRST_RETIRE_PC,
                            T64_PHASE17_RUN_FIRST_RETIRE_OPCODE));
  if (!t64_phase17_observe_trace(observer, machine, &trace)) return false;
  trace = record(2u, T64_TRACE_DEVICE_BUS, T64_TRACE_KIND_BUS_WRITE32,
                 bus_write(UINT32_C(0x04600000), UINT32_C(0x803ffb78)));
  if (!t64_phase17_observe_trace(observer, machine, &trace)) return false;
  trace = record(3u, T64_TRACE_DEVICE_BUS, T64_TRACE_KIND_BUS_WRITE32,
                 bus_write(UINT32_C(0x04600004),
                           T64_PHASE17_RUN_STAGE2_DMA_CART));
  if (!t64_phase17_observe_trace(observer, machine, &trace)) return false;
  trace = record(4u, T64_TRACE_DEVICE_PI, T64_TRACE_KIND_PI_ISSUE, 99u);
  if (!t64_phase17_observe_trace(observer, machine, &trace)) return false;
  trace = record(4u, T64_TRACE_DEVICE_MACHINE, T64_TRACE_KIND_CPU_RETIREMENT,
                 retirement(T64_PHASE17_RUN_STAGE2_DMA_PC, 0u));
  return t64_phase17_observe_trace(observer, machine, &trace);
}

static bool allocate(void *context, size_t size, size_t alignment,
                     t64_host_storage *storage_out) {
  allocator_state *state = (allocator_state *)context;
  void *data;
  if (state == NULL || storage_out == NULL || size == 0u || alignment == 0u) {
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
  state->outstanding++;
  return true;
}

static void release(void *context, t64_host_storage storage) {
  allocator_state *state = (allocator_state *)context;
  if (state != NULL && storage.data != NULL) {
    free(storage.data);
    state->outstanding--;
  }
}

int main(void) {
  t64_real_run_v1_expected expected = {0};
  t64_phase17_observer observer;
  t64_real_run_v1_child child;
  const t64_profile_descriptor *profile = NULL;
  allocator_state allocation = {0u};
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(allocate, release, &allocation);
  t64_machine *machine = NULL;
  t64_trace_record trace;
  char epc[T64_REAL_RUN_V1_PC_SIZE];
  bool accepted;

  if (t64_profile_lookup("ntsc-cart-4m-libdragon-fontfree-v1", &profile) !=
          T64_STATUS_OK ||
      profile == NULL ||
      t64_machine_create(
          &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(&host, profile),
          &machine) != T64_STATUS_OK ||
      machine == NULL) {
    fprintf(stderr, "cannot create inert unadmitted synthetic machine\n");
    return 1;
  }

  expected.guest_bound = 100u;
  {
    t64_real_run_v1_expected diagnostic = {0};
    const uint64_t longer = T64_REAL_RUN_V1_GUEST_TICKS + UINT64_C(10000);
    check("builds a diagnostic expected with a longer bound",
          t64_phase17_expected_init_diagnostic(&diagnostic, longer));
    check("diagnostic expected is nonqualifying with the longer flag",
          !diagnostic.qualifying &&
              !diagnostic.allow_shorter_nonqualifying_bound &&
              diagnostic.allow_longer_nonqualifying_bound &&
              diagnostic.guest_bound == longer &&
              diagnostic.wall_ms == T64_REAL_RUN_V1_WALL_MS);
    check("diagnostic expected preserves the sealed identity and pins",
          strcmp(diagnostic.identity.rom_sha256,
                 T64_PHASE17_RUN_ROM_SHA256) == 0 &&
              strcmp(diagnostic.identity.profile_id,
                     T64_PHASE17_RUN_PROFILE_ID) == 0 &&
              strcmp(diagnostic.expected_boot_stages[4].detail.elf_sha256,
                     T64_PHASE17_RUN_DECODED_ELF_SHA256) == 0 &&
              strcmp(diagnostic.completion_opcode,
                     T64_PHASE17_RUN_COMPLETION_OPCODE) == 0 &&
              diagnostic.wall_ms == T64_REAL_RUN_V1_WALL_MS);
  }
  t64_phase17_observer_init(&observer, &expected);
  trace = record(0u, T64_TRACE_DEVICE_MACHINE, T64_TRACE_KIND_CPU_ENTRY,
                 T64_PHASE17_RUN_PREPARED_PC);
  check("records prepared entry from a synthetic trace",
        t64_phase17_observe_trace(&observer, machine, &trace));
  trace = record(1u, T64_TRACE_DEVICE_MACHINE,
                 T64_TRACE_KIND_CPU_RETIREMENT,
                 retirement(T64_PHASE17_RUN_FIRST_RETIRE_PC + 4u,
                            T64_PHASE17_RUN_FIRST_RETIRE_OPCODE ^ 1u));
  check("stops on the first wrong retirement",
        !t64_phase17_observe_trace(&observer, machine, &trace));
  check("retains first retirement tick, PC and opcode",
        finish_failure(&observer, machine, 1u, 1u, &child) &&
            child.guest.first_failure.present &&
            child.guest.first_failure.kind ==
                T64_REAL_RUN_V1_FAILURE_FIRST_RETIREMENT &&
            child.guest.first_failure.tick == 1u &&
            child.guest.first_failure.has_pc &&
            child.guest.first_failure.has_opcode &&
            strcmp(child.guest.first_failure.pc, "ffffffffa4000044") == 0 &&
            strcmp(child.guest.first_failure.opcode, "3044d237") == 0 &&
            child.guest.stop_kind == T64_REAL_RUN_V1_STOP_OBSERVER_ERROR);

  t64_phase17_observer_init(&observer, &expected);
  trace = record(0u, T64_TRACE_DEVICE_MACHINE, T64_TRACE_KIND_CPU_ENTRY,
                 T64_PHASE17_RUN_PREPARED_PC);
  (void)t64_phase17_observe_trace(&observer, machine, &trace);
  trace = record(1u, T64_TRACE_DEVICE_MACHINE,
                 T64_TRACE_KIND_CPU_RETIREMENT,
                 retirement(T64_PHASE17_RUN_FIRST_RETIRE_PC,
                            T64_PHASE17_RUN_FIRST_RETIRE_OPCODE));
  (void)t64_phase17_observe_trace(&observer, machine, &trace);
  trace = record(2u, T64_TRACE_DEVICE_MACHINE,
                 T64_TRACE_KIND_CPU_UNSUPPORTED,
                 retirement(UINT32_C(0x80001234), UINT32_C(0xdeadbeef)));
  check("accepts a synthetic unsupported-instruction trace",
        t64_phase17_observe_trace(&observer, machine, &trace));
  check("retains the triggering unsupported PC, opcode and tick",
        finish_failure(&observer, machine, 2u, 1u, &child) &&
            child.guest.first_failure.present &&
            child.guest.first_failure.kind ==
                T64_REAL_RUN_V1_FAILURE_UNSUPPORTED_EXECUTION &&
            child.guest.first_failure.tick == 2u &&
            child.guest.first_failure.has_pc &&
            child.guest.first_failure.has_opcode &&
            strcmp(child.guest.first_failure.pc, "ffffffff80001234") == 0 &&
            strcmp(child.guest.first_failure.opcode, "deadbeef") == 0 &&
            child.guest.stop_kind == T64_REAL_RUN_V1_STOP_UNSUPPORTED);

  /* Case A: the real stage-2 DMA trace order and the KSEG0 DRAM value the
   * guest actually writes. The PI_ISSUE trace precedes the length write's
   * BUS_WRITE32, and the DRAM write carries 0x803ffb78 (masked to the
   * physical pin 0x003ffb78), not the physical pin itself. */
  t64_phase17_observer_init(&observer, &expected);
  accepted = true;
  trace = record(0u, T64_TRACE_DEVICE_MACHINE, T64_TRACE_KIND_CPU_ENTRY,
                 T64_PHASE17_RUN_PREPARED_PC);
  accepted = t64_phase17_observe_trace(&observer, machine, &trace) && accepted;
  trace = record(1u, T64_TRACE_DEVICE_MACHINE,
                 T64_TRACE_KIND_CPU_RETIREMENT,
                 retirement(T64_PHASE17_RUN_FIRST_RETIRE_PC,
                            T64_PHASE17_RUN_FIRST_RETIRE_OPCODE));
  accepted = t64_phase17_observe_trace(&observer, machine, &trace) && accepted;
  trace = record(2u, T64_TRACE_DEVICE_BUS, T64_TRACE_KIND_BUS_WRITE32,
                 bus_write(UINT32_C(0x04600000), UINT32_C(0x803ffb78)));
  accepted = t64_phase17_observe_trace(&observer, machine, &trace) && accepted;
  trace = record(3u, T64_TRACE_DEVICE_BUS, T64_TRACE_KIND_BUS_WRITE32,
                 bus_write(UINT32_C(0x04600004),
                           T64_PHASE17_RUN_STAGE2_DMA_CART));
  accepted = t64_phase17_observe_trace(&observer, machine, &trace) && accepted;
  trace = record(4u, T64_TRACE_DEVICE_PI, T64_TRACE_KIND_PI_ISSUE, 99u);
  accepted = t64_phase17_observe_trace(&observer, machine, &trace) && accepted;
  trace = record(5u, T64_TRACE_DEVICE_BUS, T64_TRACE_KIND_BUS_WRITE32,
                 bus_write(UINT32_C(0x0460000c),
                           T64_PHASE17_RUN_STAGE2_DMA_BYTES - 1u));
  accepted = t64_phase17_observe_trace(&observer, machine, &trace) && accepted;
  check("accepts the real-order stage-2 DMA issue and length write",
        accepted);
  check("records the masked DRAM match and the DMA length register",
        finish_failure(&observer, machine, 5u, 1u, &child) &&
            !(child.guest.first_failure.present &&
              child.guest.first_failure.kind ==
                  T64_REAL_RUN_V1_FAILURE_STAGE2_DMA) &&
            child.guest.first_failure.has_dma_length_register &&
            child.guest.first_failure.dma_length_register ==
                T64_PHASE17_RUN_STAGE2_DMA_BYTES - 1u);

  /* Case B: the same real order but a wrong length write still fails as a
   * stage-2 DMA mismatch with the observed length register retained. */
  t64_phase17_observer_init(&observer, &expected);
  trace = record(0u, T64_TRACE_DEVICE_MACHINE, T64_TRACE_KIND_CPU_ENTRY,
                 T64_PHASE17_RUN_PREPARED_PC);
  (void)t64_phase17_observe_trace(&observer, machine, &trace);
  trace = record(1u, T64_TRACE_DEVICE_MACHINE,
                 T64_TRACE_KIND_CPU_RETIREMENT,
                 retirement(T64_PHASE17_RUN_FIRST_RETIRE_PC,
                            T64_PHASE17_RUN_FIRST_RETIRE_OPCODE));
  (void)t64_phase17_observe_trace(&observer, machine, &trace);
  trace = record(2u, T64_TRACE_DEVICE_BUS, T64_TRACE_KIND_BUS_WRITE32,
                 bus_write(UINT32_C(0x04600000), UINT32_C(0x803ffb78)));
  (void)t64_phase17_observe_trace(&observer, machine, &trace);
  trace = record(3u, T64_TRACE_DEVICE_BUS, T64_TRACE_KIND_BUS_WRITE32,
                 bus_write(UINT32_C(0x04600004),
                           T64_PHASE17_RUN_STAGE2_DMA_CART));
  (void)t64_phase17_observe_trace(&observer, machine, &trace);
  trace = record(4u, T64_TRACE_DEVICE_PI, T64_TRACE_KIND_PI_ISSUE, 99u);
  (void)t64_phase17_observe_trace(&observer, machine, &trace);
  trace = record(5u, T64_TRACE_DEVICE_BUS, T64_TRACE_KIND_BUS_WRITE32,
                 bus_write(UINT32_C(0x0460000c),
                           T64_PHASE17_RUN_STAGE2_DMA_BYTES - 2u));
  check("stops on a mismatched stage-2 DMA length",
        !t64_phase17_observe_trace(&observer, machine, &trace));
  check("retains the stage-2 DMA failure with the observed length register",
        finish_failure(&observer, machine, 5u, 1u, &child) &&
            child.guest.first_failure.kind ==
                T64_REAL_RUN_V1_FAILURE_STAGE2_DMA &&
            child.guest.first_failure.has_dma_length_register &&
            child.guest.first_failure.dma_length_register ==
                T64_PHASE17_RUN_STAGE2_DMA_BYTES - 2u &&
            child.guest.first_failure.has_dma_dram_address &&
            child.guest.first_failure.dma_dram_address ==
                UINT32_C(0x803ffb78) &&
            child.guest.first_failure.has_dma_cart_address &&
            child.guest.first_failure.dma_cart_address ==
                T64_PHASE17_RUN_STAGE2_DMA_CART);

  /* Case C: a valid DRAM/CART/PI_ISSUE/LENGTH sequence, then one extra
   * PI-region write that resets the step machine, then a matching
   * PI_COMPLETE. The observer must record the observed step state (0) and
   * both digests before it fails. */
  t64_phase17_observer_init(&observer, &expected);
  {
    const bool prefix_ok = drive_stage2_issue(&observer, machine);
    bool finished;
    trace = record(5u, T64_TRACE_DEVICE_BUS, T64_TRACE_KIND_BUS_WRITE32,
                   bus_write(UINT32_C(0x0460000c),
                             T64_PHASE17_RUN_STAGE2_DMA_BYTES - 1u));
    (void)t64_phase17_observe_trace(&observer, machine, &trace);
    trace = record(6u, T64_TRACE_DEVICE_BUS, T64_TRACE_KIND_BUS_WRITE32,
                   bus_write(UINT32_C(0x04600010), 0u));
    (void)t64_phase17_observe_trace(&observer, machine, &trace);
    trace = record(7u, T64_TRACE_DEVICE_PI, T64_TRACE_KIND_PI_COMPLETE, 99u);
    (void)t64_phase17_observe_trace(&observer, machine, &trace);
    finished = prefix_ok && finish_failure(&observer, machine, 7u, 2u, &child);
    check("records step-state at PI completion mismatch",
          finished && child.guest.first_failure.present &&
              child.guest.first_failure.kind ==
                  T64_REAL_RUN_V1_FAILURE_STAGE2_DMA &&
              child.guest.first_failure.has_pi_complete_probe &&
              child.guest.first_failure.pi_complete_step == 0u &&
              !child.guest.first_failure.pi_complete_transfer_unavailable &&
              child.guest.first_failure.pi_complete_transfer_sha[0] != '\0' &&
              strcmp(child.guest.first_failure.pi_complete_expected_sha,
                     T64_PHASE17_RUN_STAGE2_TRANSFER_SHA256) == 0);
    check("records the resetting write in the step-event log",
          finished && child.guest.first_failure.has_step_log &&
              strstr(child.guest.first_failure.step_log, "04600010") != NULL &&
              strstr(child.guest.first_failure.step_log, "|4|0") != NULL);
  }

  /* Case D: the same valid sequence reaching PI_COMPLETE with no resetting
   * write. The observer must record step 4 and an observed transfer digest
   * that differs from the sealed expected digest. */
  t64_phase17_observer_init(&observer, &expected);
  {
    const bool prefix_ok = drive_stage2_issue(&observer, machine);
    bool finished;
    trace = record(5u, T64_TRACE_DEVICE_BUS, T64_TRACE_KIND_BUS_WRITE32,
                   bus_write(UINT32_C(0x0460000c),
                             T64_PHASE17_RUN_STAGE2_DMA_BYTES - 1u));
    (void)t64_phase17_observe_trace(&observer, machine, &trace);
    /* A PI_STATUS poll: a PI-range BUS_READ32 that must increment the read
     * counter without adding a step-event-log entry. */
    trace = record(5u, T64_TRACE_DEVICE_BUS, T64_TRACE_KIND_BUS_READ32,
                   bus_write(UINT32_C(0x04600010), 1u));
    (void)t64_phase17_observe_trace(&observer, machine, &trace);
    trace = record(6u, T64_TRACE_DEVICE_PI, T64_TRACE_KIND_PI_COMPLETE, 99u);
    (void)t64_phase17_observe_trace(&observer, machine, &trace);
    finished = prefix_ok && finish_failure(&observer, machine, 6u, 2u, &child);
    check("records transfer-digest at PI completion mismatch",
          finished && child.guest.first_failure.present &&
              child.guest.first_failure.kind ==
                  T64_REAL_RUN_V1_FAILURE_STAGE2_DMA &&
              child.guest.first_failure.has_pi_complete_probe &&
              child.guest.first_failure.pi_complete_step == 4u &&
              !child.guest.first_failure.pi_complete_transfer_unavailable &&
              child.guest.first_failure.pi_complete_transfer_sha[0] != '\0' &&
              strcmp(child.guest.first_failure.pi_complete_transfer_sha,
                     T64_PHASE17_RUN_STAGE2_TRANSFER_SHA256) != 0 &&
              strcmp(child.guest.first_failure.pi_complete_expected_sha,
                     T64_PHASE17_RUN_STAGE2_TRANSFER_SHA256) == 0);
    check("records the ordered PI step-event log",
          finished && child.guest.first_failure.has_step_log &&
              strstr(child.guest.first_failure.step_log, "|0|1") != NULL &&
              strstr(child.guest.first_failure.step_log, "|1|2") != NULL &&
              strstr(child.guest.first_failure.step_log, "|2|3") != NULL &&
              strstr(child.guest.first_failure.step_log, "|3|4") != NULL &&
              strstr(child.guest.first_failure.step_log, "|4|4") != NULL &&
              !child.guest.first_failure.step_log_overflow &&
              child.guest.first_failure.pi_range_read_count == 1u);
  }

  /* Case E: the real-order stage-2 sequence plus the scheduler's PI
   * completion-dispatch trace record (device PI, kind PI_ISSUE, value 0x488)
   * that arrives after the matched issue. It is a completion dispatch, not a
   * second PI_ISSUE: the observer must leave the step at 4 and record the
   * dispatch as a non-resetting 'd' entry, so the completion validation
   * proceeds to the digest check (a mismatch on the inert machine), not the
   * step-state check. */
  t64_phase17_observer_init(&observer, &expected);
  {
    const bool prefix_ok = drive_stage2_issue(&observer, machine);
    bool finished;
    trace = record(5u, T64_TRACE_DEVICE_BUS, T64_TRACE_KIND_BUS_WRITE32,
                   bus_write(UINT32_C(0x0460000c),
                             T64_PHASE17_RUN_STAGE2_DMA_BYTES - 1u));
    (void)t64_phase17_observe_trace(&observer, machine, &trace);
    trace = record(6u, T64_TRACE_DEVICE_PI, T64_TRACE_KIND_PI_ISSUE,
                   T64_PHASE17_RUN_STAGE2_DMA_BYTES);
    (void)t64_phase17_observe_trace(&observer, machine, &trace);
    trace = record(6u, T64_TRACE_DEVICE_PI, T64_TRACE_KIND_PI_COMPLETE, 99u);
    (void)t64_phase17_observe_trace(&observer, machine, &trace);
    finished = prefix_ok && finish_failure(&observer, machine, 6u, 2u, &child);
    check("completion-dispatch record does not reset the step",
          finished && child.guest.first_failure.present &&
              child.guest.first_failure.kind ==
                  T64_REAL_RUN_V1_FAILURE_STAGE2_DMA &&
              child.guest.first_failure.has_pi_complete_probe &&
              child.guest.first_failure.pi_complete_step == 4u &&
              !child.guest.first_failure.pi_complete_transfer_unavailable &&
              child.guest.first_failure.pi_complete_transfer_sha[0] != '\0' &&
              strcmp(child.guest.first_failure.pi_complete_transfer_sha,
                     T64_PHASE17_RUN_STAGE2_TRANSFER_SHA256) != 0);
    check("records the completion-dispatch as a non-resetting entry",
          finished && child.guest.first_failure.has_step_log &&
              strstr(child.guest.first_failure.step_log,
                     "|d|00000000|00000488|4|4") != NULL);
  }

  t64_phase17_observer_init(&observer, &expected);
  trace = record(7u, T64_TRACE_DEVICE_MACHINE,
                 T64_TRACE_KIND_CPU_EXCEPTION,
                 (uint64_t)(int64_t)(int32_t)T64_PHASE17_RUN_COMPLETION_PC);
  (void)t64_phase17_observe_trace(&observer, machine, &trace);
  trace = record(7u, T64_TRACE_DEVICE_MACHINE,
                 T64_TRACE_KIND_CPU_EXCEPTION_STATE, 0u);
  check("stops on a synthetic completion exception mismatch",
        !t64_phase17_observe_trace(&observer, machine, &trace));
  (void)snprintf(epc, sizeof epc, "%016" PRIx64,
                 (uint64_t)(int64_t)(int32_t)T64_PHASE17_RUN_COMPLETION_PC);
  check("retains paired Cause and EPC without a candidate machine",
        finish_failure(&observer, machine, 7u, 0u, &child) &&
            child.guest.first_failure.kind ==
                T64_REAL_RUN_V1_FAILURE_COMPLETION_EXCEPTION &&
            child.guest.first_failure.has_cause &&
            child.guest.first_failure.cause == 0u &&
            child.guest.first_failure.has_epc &&
            strcmp(child.guest.first_failure.epc, epc) == 0);

  /* Case F: the decompress call is recognized at its relocated run PC, derived
   * from the existing pins, and not at the bare cart link address. */
  {
    const uint32_t link_base =
        T64_PHASE17_RUN_STAGE2_DMA_CART | UINT32_C(0xa0000000);
    const uint32_t relocated =
        T64_PHASE17_RUN_STAGE2_ENTRY_PC +
        (T64_PHASE17_RUN_ELF_DECOMPRESS_CALL_PC - link_base);
    t64_phase17_observer_init(&observer, &expected);
    trace = record(0u, T64_TRACE_DEVICE_MACHINE, T64_TRACE_KIND_CPU_ENTRY,
                   T64_PHASE17_RUN_PREPARED_PC);
    (void)t64_phase17_observe_trace(&observer, machine, &trace);
    trace = record(1u, T64_TRACE_DEVICE_MACHINE,
                   T64_TRACE_KIND_CPU_RETIREMENT,
                   retirement(T64_PHASE17_RUN_FIRST_RETIRE_PC,
                              T64_PHASE17_RUN_FIRST_RETIRE_OPCODE));
    (void)t64_phase17_observe_trace(&observer, machine, &trace);
    observer.child.stage_count = 4u;
    trace = record(2u, T64_TRACE_DEVICE_MACHINE,
                   T64_TRACE_KIND_CPU_RETIREMENT,
                   retirement(relocated, UINT32_C(0x0320f809)));
    check("recognizes the decompress call at its relocated PC",
          relocated == UINT32_C(0x803fff14) &&
              t64_phase17_observe_trace(&observer, machine, &trace) &&
              observer.saw_decompress_call && observer.decompress_tick == 2u);

    t64_phase17_observer_init(&observer, &expected);
    trace = record(0u, T64_TRACE_DEVICE_MACHINE, T64_TRACE_KIND_CPU_ENTRY,
                   T64_PHASE17_RUN_PREPARED_PC);
    (void)t64_phase17_observe_trace(&observer, machine, &trace);
    trace = record(1u, T64_TRACE_DEVICE_MACHINE,
                   T64_TRACE_KIND_CPU_RETIREMENT,
                   retirement(T64_PHASE17_RUN_FIRST_RETIRE_PC,
                              T64_PHASE17_RUN_FIRST_RETIRE_OPCODE));
    (void)t64_phase17_observe_trace(&observer, machine, &trace);
    observer.child.stage_count = 4u;
    trace = record(2u, T64_TRACE_DEVICE_MACHINE,
                   T64_TRACE_KIND_CPU_RETIREMENT,
                   retirement(T64_PHASE17_RUN_ELF_DECOMPRESS_CALL_PC, 0u));
    check("does not recognize the bare cart link address as the decompress call",
          t64_phase17_observe_trace(&observer, machine, &trace) &&
              !observer.saw_decompress_call);
  }

  /* Case G: a stage3-entry validation failure is the observer's own invariant,
   * never a core unsupported-execution refusal, and yields observer-error. */
  t64_phase17_observer_init(&observer, &expected);
  observer.child.stage_count = 4u;
  observer.saw_elf_magic = true;
  observer.saw_decompress_call = true;
  trace = record(5u, T64_TRACE_DEVICE_MACHINE, T64_TRACE_KIND_CPU_RETIREMENT,
                 retirement(T64_PHASE17_RUN_STAGE3_ENTRY_PC,
                            UINT32_C(0x3c03a480)));
  check("stage3-entry digest mismatch fails the trace",
        !t64_phase17_observe_trace(&observer, machine, &trace));
  check("relabels the stage3-entry failure as observer-invariant and observer-error",
        finish_failure_stop(&observer, machine, 5u, 1u,
                            T64_STOP_REASON_CPU_UNSUPPORTED, 5u, NULL, &child) &&
            child.guest.first_failure.kind ==
                T64_REAL_RUN_V1_FAILURE_OBSERVER_INVARIANT &&
            child.guest.first_failure.kind !=
                T64_REAL_RUN_V1_FAILURE_UNSUPPORTED_EXECUTION &&
            child.guest.stop_kind == T64_REAL_RUN_V1_STOP_OBSERVER_ERROR);

  /* Case H: core_stop and stop_kind separate a genuine core stop from the
   * observer-error kind, and the sentinel stop reason leaves core_stop absent. */
  {
    t64_cpu_stop_detail detail = T64_CPU_STOP_DETAIL_INIT;
    detail.retired_instructions = 4u;
    detail.pc = UINT32_C(0xb0001058);
    detail.opcode = UINT32_C(0xdeadbeef);
    t64_phase17_observer_init(&observer, &expected);
    check("records core_stop for a real cpu-unsupported stop",
          finish_failure_stop(&observer, machine, 5u, 3u,
                              T64_STOP_REASON_CPU_UNSUPPORTED, 5u, &detail,
                              &child) &&
              child.guest.has_core_stop &&
              child.guest.core_stop.reason == T64_STOP_REASON_CPU_UNSUPPORTED &&
              child.guest.core_stop.tick == 5u &&
              child.guest.core_stop.retired == 4u &&
              child.guest.core_stop.has_pc &&
              child.guest.core_stop.pc == UINT32_C(0xb0001058) &&
              child.guest.core_stop.has_opcode &&
              child.guest.core_stop.opcode == UINT32_C(0xdeadbeef) &&
              child.guest.stop_kind == T64_REAL_RUN_V1_STOP_UNSUPPORTED);
    t64_phase17_observer_init(&observer, &expected);
    check("leaves core_stop absent on the sentinel stop reason",
          finish_failure_stop(&observer, machine, 5u, 3u, UINT32_MAX,
                              UINT64_MAX, NULL, &child) &&
              !child.guest.has_core_stop);
  }

  /* Case I: the observer records the whole run's ordered SP register writes,
   * SP register reads, and SP DMA events in tick order, retains the bounded
   * log on a non-passing stop, and ignores PI-range/CPU records. */
  t64_phase17_observer_init(&observer, &expected);
  {
    bool ok = true;
    trace = record(10u, T64_TRACE_DEVICE_BUS, T64_TRACE_KIND_BUS_WRITE32,
                   bus_write(UINT32_C(0x04040000), UINT32_C(0xa4001000)));
    ok = t64_phase17_observe_trace(&observer, machine, &trace) && ok;
    trace = record(11u, T64_TRACE_DEVICE_BUS, T64_TRACE_KIND_BUS_WRITE32,
                   bus_write(UINT32_C(0x04040004), UINT32_C(0x003f8000)));
    ok = t64_phase17_observe_trace(&observer, machine, &trace) && ok;
    trace = record(12u, T64_TRACE_DEVICE_BUS, T64_TRACE_KIND_BUS_WRITE32,
                   bus_write(UINT32_C(0x0404000c), UINT32_C(0x0001f3ff)));
    ok = t64_phase17_observe_trace(&observer, machine, &trace) && ok;
    /* A PI-range write and an unrelated CPU retirement must stay out of the
     * SP log. */
    trace = record(12u, T64_TRACE_DEVICE_BUS, T64_TRACE_KIND_BUS_WRITE32,
                   bus_write(UINT32_C(0x0460000c), UINT32_C(0x00000487)));
    ok = t64_phase17_observe_trace(&observer, machine, &trace) && ok;
    trace = record(12u, T64_TRACE_DEVICE_MACHINE, T64_TRACE_KIND_CPU_RETIREMENT,
                   retirement(UINT32_C(0x80002000), UINT32_C(0x00000000)));
    ok = t64_phase17_observe_trace(&observer, machine, &trace) && ok;
    trace = record(12u, T64_TRACE_DEVICE_SP, T64_TRACE_KIND_SP_ISSUE, 10u);
    ok = t64_phase17_observe_trace(&observer, machine, &trace) && ok;
    trace = record(13u, T64_TRACE_DEVICE_BUS, T64_TRACE_KIND_BUS_READ32,
                   bus_write(UINT32_C(0x04040014), UINT32_C(0)));
    ok = t64_phase17_observe_trace(&observer, machine, &trace) && ok;
    /* A second SP-range read must bump the count but stay out of the log. */
    trace = record(13u, T64_TRACE_DEVICE_BUS, T64_TRACE_KIND_BUS_READ32,
                   bus_write(UINT32_C(0x04080000), UINT32_C(0)));
    ok = t64_phase17_observe_trace(&observer, machine, &trace) && ok;
    trace = record(13u, T64_TRACE_DEVICE_BUS, T64_TRACE_KIND_BUS_WRITE32,
                   bus_write(UINT32_C(0x04040000), UINT32_C(0xa4000010)));
    ok = t64_phase17_observe_trace(&observer, machine, &trace) && ok;
    trace = record(14u, T64_TRACE_DEVICE_BUS, T64_TRACE_KIND_BUS_WRITE32,
                   bus_write(UINT32_C(0x04040004), UINT32_C(0x00802000)));
    ok = t64_phase17_observe_trace(&observer, machine, &trace) && ok;
    trace = record(15u, T64_TRACE_DEVICE_SP, T64_TRACE_KIND_SP_REFUSED,
                   ((uint64_t)19u << 32) | UINT64_C(8));
    ok = t64_phase17_observe_trace(&observer, machine, &trace) && ok;
    trace = record(15u, T64_TRACE_DEVICE_MACHINE,
                   T64_TRACE_KIND_CPU_UNSUPPORTED,
                   retirement(UINT32_C(0xb0001108), UINT32_C(0xac650008)));
    ok = t64_phase17_observe_trace(&observer, machine, &trace) && ok;
    check("records the whole run's ordered SP register and DMA trace",
          ok && finish_failure(&observer, machine, 15u, 1u, &child) &&
              child.guest.first_failure.has_sp_step_log &&
              strcmp(child.guest.first_failure.sp_step_log,
                     "10|w|04040000|a4001000|0|0;"
                     "11|w|04040004|003f8000|0|0;"
                     "12|w|0404000c|0001f3ff|0|0;"
                     "12|i|00000000|0000000a|0|0;"
                     "13|R|04040014|00000000|0|0;"
                     "13|w|04040000|a4000010|0|0;"
                     "14|w|04040004|00802000|0|0;"
                     "15|r|00000008|00000013|0|0") == 0 &&
              !child.guest.first_failure.sp_step_log_overflow &&
              child.guest.first_failure.sp_range_read_count == 2u);
    check("keeps PI-range and CPU records out of the SP log",
          strstr(observer.sp_step_log, "0460000c") == NULL &&
              strstr(observer.sp_step_log, "80002000") == NULL &&
              strstr(observer.sp_step_log, "ac650008") == NULL);
  }

  /* Case K: the scheduler dispatches its RSP-issue opportunity as device SP,
   * kind 2 (which equals SP_REFUSED), value 0. That is not a refusal and must
   * not enter the log; a genuine refusal carries a nonzero status. */
  t64_phase17_observer_init(&observer, &expected);
  trace = record(1u, T64_TRACE_DEVICE_SP, T64_TRACE_KIND_SP_REFUSED, 0u);
  check("ignores a zero-valued scheduler RSP-issue trace",
        t64_phase17_observe_trace(&observer, machine, &trace) &&
            observer.sp_step_log_length == 0u &&
            observer.sp_step_log_overflow == false);

  /* Case J: appending more entries than the bounded SP log holds retains the
   * newest tail, drops the oldest entries, and counts the drops while the
   * buffer stays NUL-terminated within its capacity. */
  t64_phase17_observer_init(&observer, &expected);
  {
    unsigned k;
    bool ok = true;
    for (k = 0u; k < 200u && ok; k++) {
      trace = record(100u + k, T64_TRACE_DEVICE_BUS,
                     T64_TRACE_KIND_BUS_WRITE32,
                     bus_write(UINT32_C(0x04040000),
                               UINT32_C(0x1000) + (uint32_t)k));
      ok = t64_phase17_observe_trace(&observer, machine, &trace);
    }
    for (k = 0u; k < 50u && ok; k++) {
      trace = record(400u + k, T64_TRACE_DEVICE_BUS,
                     T64_TRACE_KIND_BUS_WRITE32,
                     bus_write(UINT32_C(0x04040004),
                               UINT32_C(0x2000) + (uint32_t)k));
      ok = t64_phase17_observe_trace(&observer, machine, &trace);
    }
    check("retains the SP-log tail and drops the oldest entries",
          ok && observer.sp_step_log_overflow &&
              observer.sp_step_log_drop_count > 0u &&
              observer.sp_step_log_length > 0u &&
              observer.sp_step_log_length <
                  T64_REAL_RUN_V1_SP_STEP_LOG_SIZE &&
              observer.sp_step_log[observer.sp_step_log_length] == '\0' &&
              strstr(observer.sp_step_log,
                     "449|w|04040004|00002031|0|0") != NULL &&
              strstr(observer.sp_step_log,
                     "|w|04040000|00001000|0|0") == NULL);
    {
      const size_t retained = observer.sp_step_log_length;
      trace = record(500u, T64_TRACE_DEVICE_MACHINE,
                     T64_TRACE_KIND_CPU_UNSUPPORTED,
                     retirement(UINT32_C(0xb0001108), UINT32_C(0xac650008)));
      (void)t64_phase17_observe_trace(&observer, machine, &trace);
      check("retains the overflowed SP log tail on a non-passing stop",
            finish_failure(&observer, machine, 500u, 1u, &child) &&
                child.guest.first_failure.has_sp_step_log &&
                child.guest.first_failure.sp_step_log_overflow &&
                strlen(child.guest.first_failure.sp_step_log) == retained);
    }
  }

  t64_machine_destroy(machine);
  check("synthetic machine storage released", allocation.outstanding == 0u);
  printf("1..%u\n", checks);
  if (failures != 0u) {
    fprintf(stderr, "%u synthetic observer checks failed\n", failures);
    return 1;
  }
  return 0;
}
