#ifndef T64_PHASE17_OBSERVE_H
#define T64_PHASE17_OBSERVE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "t64_real_run_v1.h"
#include "tendies64/t64_machine.h"

typedef struct {
  t64_real_run_v1_expected expected;
  t64_real_run_v1_child child;
  uint32_t pi_dram;
  uint32_t pi_cart;
  uint32_t pi_length_register;
  bool pi_has_dram;
  bool pi_has_cart;
  bool pi_has_length_register;
  uint8_t pi_write_step;
  bool pi_issued;
  bool pi_completed;
  bool pi_issue_matched;
  bool pi_dma_pc_retired;
  /* Probe captured at the stage-2 DMA completion validation, before the
   * step-state and transferred-RDRAM digest checks run. */
  bool pi_complete_probed;
  uint8_t pi_complete_step;
  bool pi_complete_transfer_unavailable;
  char pi_complete_transfer_sha[T64_REAL_RUN_V1_DIGEST_SIZE];
  uint64_t pi_token;
  uint64_t pi_issue_tick;
  uint64_t pi_dma_pc_tick;
  /* Bounded ordered PI step-event log: TICK|KIND|ADDR|VAL|FROM|TO entries
   * joined by ';'. It is appended from the live pi_write_step around every
   * PI-range BUS_WRITE32, PI_ISSUE, and PI completion, never reconstructed. */
  char step_log[T64_REAL_RUN_V1_STEP_LOG_SIZE];
  size_t step_log_length;
  bool step_log_overflow;
  uint64_t pi_range_read_count;
  /* Bounded, tick-ordered SP counterpart of the PI step log: TICK|KIND|
   * ADDR|VAL|0|0 entries joined by ';', appended from the live trace and
   * never reconstructed. It receives SP register writes and SP DMA events,
   * and only the first SP-range read. It is a bounded tail: when full, the
   * oldest entry is dropped so the newest entries always survive; dropped
   * entries are counted in sp_step_log_drop_count and sp_step_log_overflow
   * is set to true. */
  char sp_step_log[T64_REAL_RUN_V1_SP_STEP_LOG_SIZE];
  size_t sp_step_log_length;
  bool sp_step_log_overflow;
  uint64_t sp_step_log_drop_count;
  uint64_t sp_range_read_count;
  bool has_last_cpu;
  uint32_t last_cpu_pc;
  uint32_t last_cpu_opcode;
  bool has_last_bus;
  uint32_t last_bus_kind;
  uint32_t last_bus_address;
  uint32_t last_bus_value;
  bool saw_elf_magic;
  bool saw_decompress_call;
  uint64_t decompress_tick;
  bool saw_exception;
  bool saw_exception_state;
  uint64_t exception_tick;
  uint64_t exception_epc;
  uint32_t exception_cause;
  uint32_t completion_pc;
  uint32_t completion_opcode;
  uint64_t completion_tick;
  bool saw_completion;
  bool invalid;
} t64_phase17_observer;

bool t64_phase17_expected_init(t64_real_run_v1_expected *expected);
/* Build the non-pass-eligible diagnostic contract: qualifying false, the
 * caller-supplied bound, and allow_longer_nonqualifying_bound set exactly when
 * the bound is strictly longer than T64_REAL_RUN_V1_GUEST_TICKS. Every sealed
 * identity, boot-stage, transcript, and completion pin is identical to the
 * qualifying builder. */
bool t64_phase17_expected_init_diagnostic(t64_real_run_v1_expected *expected,
                                          uint64_t guest_bound);
/* Build the additive Phase 18 long-form qualifying contract: qualifying true,
 * T64_REAL_RUN_V1_GUEST_TICKS_LONGFORM (3,125,000) ticks, and every sealed
 * Phase 17 identity, boot-stage, transcript, and completion pin unchanged. */
bool t64_phase18_expected_init_longform(t64_real_run_v1_expected *expected);
void t64_phase17_observer_init(t64_phase17_observer *observer,
                               const t64_real_run_v1_expected *expected);
bool t64_phase17_observe_trace(t64_phase17_observer *observer,
                               t64_machine *machine,
                               const t64_trace_record *record);
bool t64_phase17_observer_finish(t64_phase17_observer *observer,
                                 t64_machine *machine,
                                 const uint8_t *output, size_t output_length,
                                 uint64_t guest_ticks, uint64_t retired,
                                 bool trace_lost, uint32_t stop_reason,
                                 uint64_t stop_tick,
                                 const t64_cpu_stop_detail *stop_detail,
                                 t64_real_run_v1_child *child_out);

#endif
