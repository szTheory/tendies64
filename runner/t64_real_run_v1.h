/* Closed, bounded host/guest report contracts for t64.real-run v1. */
#ifndef T64_REAL_RUN_V1_H
#define T64_REAL_RUN_V1_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define T64_REAL_RUN_V1_MAX_BYTES 8192u
#define T64_REAL_RUN_V1_MAX_STAGES 8u
#define T64_REAL_RUN_V1_EXPECTED_BOOT_STAGES 7u
#define T64_REAL_RUN_V1_DIGEST_SIZE 65u
#define T64_REAL_RUN_V1_PROFILE_ID_SIZE 65u
#define T64_REAL_RUN_V1_STAGE_NAME_SIZE 32u
#define T64_REAL_RUN_V1_PC_SIZE 17u
#define T64_REAL_RUN_V1_OPCODE_SIZE 9u
#define T64_REAL_RUN_V1_MAX_LOG_BYTES 4096u
#define T64_REAL_RUN_V1_STEP_LOG_SIZE 2048u
#define T64_REAL_RUN_V1_SP_STEP_LOG_SIZE 1536u
#define T64_REAL_RUN_V1_MAX_DMA_BYTES (64u * 1024u * 1024u)
#define T64_REAL_RUN_V1_GUEST_TICKS UINT64_C(600000)
#define T64_REAL_RUN_V1_GUEST_TICKS_LONG_CAP UINT64_C(4000000)
#define T64_REAL_RUN_V1_GUEST_TICKS_LONGFORM UINT64_C(3125000)
#define T64_REAL_RUN_V1_WALL_MS UINT64_C(30000)

typedef struct {
  char rom_sha256[T64_REAL_RUN_V1_DIGEST_SIZE];
  char profile_id[T64_REAL_RUN_V1_PROFILE_ID_SIZE];
  char profile_sha256[T64_REAL_RUN_V1_DIGEST_SIZE];
  char boot_policy_sha256[T64_REAL_RUN_V1_DIGEST_SIZE];
  char binding_sha256[T64_REAL_RUN_V1_DIGEST_SIZE];
  char input_sha256[T64_REAL_RUN_V1_DIGEST_SIZE];
  char core_build_sha256[T64_REAL_RUN_V1_DIGEST_SIZE];
  char core_source_sha256[T64_REAL_RUN_V1_DIGEST_SIZE];
  char runner_build_sha256[T64_REAL_RUN_V1_DIGEST_SIZE];
  char runner_source_sha256[T64_REAL_RUN_V1_DIGEST_SIZE];
} t64_real_run_v1_identity;

typedef enum {
  T64_REAL_RUN_V1_STAGE_PREPARED_IPL3_ENTRY = 0,
  T64_REAL_RUN_V1_STAGE_IPL3_FIRST_RETIRE,
  T64_REAL_RUN_V1_STAGE_STAGE2_DMA,
  T64_REAL_RUN_V1_STAGE_STAGE2_ENTRY,
  T64_REAL_RUN_V1_STAGE_EMBEDDED_ELF_LOAD,
  T64_REAL_RUN_V1_STAGE_STAGE3_ENTRY,
  T64_REAL_RUN_V1_STAGE_ELF_ENTRY,
  T64_REAL_RUN_V1_STAGE_COMPLETION_BREAK
} t64_real_run_v1_stage_kind;

/* The union member is selected by kind. All u64 values have decimal-string
 * wire representations. Stage PCs are observed facts; only the final
 * completion PC/opcode/code are pinned by the caller's expected contract. */
typedef struct {
  t64_real_run_v1_stage_kind kind;
  uint64_t tick;
  char pc[T64_REAL_RUN_V1_PC_SIZE];
  union {
    char instruction[T64_REAL_RUN_V1_OPCODE_SIZE];
    struct {
      uint64_t dram_address;
      uint64_t cart_address;
      uint64_t length;
    } dma;
    char elf_sha256[T64_REAL_RUN_V1_DIGEST_SIZE];
    struct {
      char opcode[T64_REAL_RUN_V1_OPCODE_SIZE];
      uint64_t break_code;
    } completion;
  } detail;
} t64_real_run_v1_stage;

/* The first seven boot observations have caller-sealed expectations. Their
 * ticks remain observations because execution timing is not part of the ROM
 * identity. The completion milestone is pinned by completion_* below. */
typedef struct {
  char pc[T64_REAL_RUN_V1_PC_SIZE];
  union {
    char instruction[T64_REAL_RUN_V1_OPCODE_SIZE];
    struct {
      uint64_t dram_address;
      uint64_t cart_address;
      uint64_t length;
    } dma;
    char elf_sha256[T64_REAL_RUN_V1_DIGEST_SIZE];
  } detail;
} t64_real_run_v1_stage_expectation;

typedef enum {
  T64_REAL_RUN_V1_STOP_NONE = 0,
  T64_REAL_RUN_V1_STOP_REFUSED,
  T64_REAL_RUN_V1_STOP_GUEST_BOUND,
  T64_REAL_RUN_V1_STOP_BREAK,
  T64_REAL_RUN_V1_STOP_UNSUPPORTED,
  T64_REAL_RUN_V1_STOP_OUTPUT_OVERFLOW,
  /* Additive: the observer failed to validate the run. Distinct from a core
   * instruction refusal. Appended last so existing wire names do not shift. */
  T64_REAL_RUN_V1_STOP_OBSERVER_ERROR
} t64_real_run_v1_stop_kind;

typedef enum {
  T64_REAL_RUN_V1_FAILURE_NONE = 0,
  T64_REAL_RUN_V1_FAILURE_FIRST_RETIREMENT,
  T64_REAL_RUN_V1_FAILURE_STAGE2_DMA,
  T64_REAL_RUN_V1_FAILURE_COMPLETION_EXCEPTION,
  T64_REAL_RUN_V1_FAILURE_COMPLETION_INSTRUCTION,
  T64_REAL_RUN_V1_FAILURE_TRACE_LOST,
  T64_REAL_RUN_V1_FAILURE_GUEST_BOUND,
  T64_REAL_RUN_V1_FAILURE_UNSUPPORTED_EXECUTION,
  T64_REAL_RUN_V1_FAILURE_OBSERVER_INVARIANT
} t64_real_run_v1_failure_kind;

typedef enum {
  T64_REAL_RUN_V1_BUS_NONE = 0,
  T64_REAL_RUN_V1_BUS_READ32,
  T64_REAL_RUN_V1_BUS_WRITE32
} t64_real_run_v1_bus_kind;

/* First known guest divergence, retained without replacing earlier evidence.
 * Fields are optional because different trace records expose different facts. */
typedef struct {
  bool present;
  t64_real_run_v1_failure_kind kind;
  uint64_t tick;
  bool has_pc;
  char pc[T64_REAL_RUN_V1_PC_SIZE];
  bool has_opcode;
  char opcode[T64_REAL_RUN_V1_OPCODE_SIZE];
  bool has_cause;
  uint32_t cause;
  bool has_epc;
  char epc[T64_REAL_RUN_V1_PC_SIZE];
  bool has_bus;
  t64_real_run_v1_bus_kind bus_kind;
  uint32_t bus_address;
  uint32_t bus_value;
  bool has_dma_dram_address;
  bool has_dma_cart_address;
  bool has_dma_length_register;
  uint32_t dma_dram_address;
  uint32_t dma_cart_address;
  uint32_t dma_length_register;
  /* Additive PI-completion diagnostic for the unreleased Phase 17 v1
   * protocol. The probe is recorded at the stage-2 DMA completion
   * validation so the step-state and transferred-RDRAM digest sub-checks
   * are separable from the raw evidence. It is absent on every earlier
   * failure kind and on reports that predate this extension. */
  bool has_pi_complete_probe;
  uint8_t pi_complete_step;
  bool pi_complete_transfer_unavailable;
  char pi_complete_transfer_sha[T64_REAL_RUN_V1_DIGEST_SIZE];
  char pi_complete_expected_sha[T64_REAL_RUN_V1_DIGEST_SIZE];
  /* Additive ordered PI step-event log for the unreleased Phase 17 v1
   * protocol. It records the observer's live pi_write_step around every
   * PI-range BUS_WRITE32, PI_ISSUE, and PI completion so the cause of a
   * step-state mismatch is determinable from result.json alone. It is absent
   * on every earlier failure kind and on reports that predate this
   * extension. */
  bool has_step_log;
  char step_log[T64_REAL_RUN_V1_STEP_LOG_SIZE];
  bool step_log_overflow;
  uint64_t pi_range_read_count;
  /* Additive ordered SP register/DMA-event log for the unreleased Phase 17 v1
   * protocol, recorded inside the existing dma object. It is the bounded,
   * tick-ordered counterpart of step_log for the SP register file: 'w'/'R'
   * are SP register writes/reads, 'i'/'c'/'p'/'x' are SP issue/complete/
   * promote/drop, and 'r' is a refusal carrying the register offset as ADDR
   * and the refusal status as VAL. The two companion keys travel with the
   * log; all three are absent on earlier failure kinds and pre-extension
   * reports. */
  bool has_sp_step_log;
  char sp_step_log[T64_REAL_RUN_V1_SP_STEP_LOG_SIZE];
  bool sp_step_log_overflow;
  uint64_t sp_range_read_count;
} t64_real_run_v1_first_failure;

/* The machine's authoritative terminal stop, as recorded in the additive
 * core_stop object. reason is a core T64_STOP_REASON_* value (1..8); tick is
 * the stop tick; retired is the retired-instruction count; pc/opcode are the
 * stop detail, present only when the core reported one. */
typedef struct {
  uint64_t tick;
  uint32_t reason;
  bool has_pc;
  uint32_t pc;
  bool has_opcode;
  uint32_t opcode;
  uint64_t retired;
} t64_real_run_v1_core_stop;

typedef struct {
  t64_real_run_v1_stop_kind stop_kind;
  t64_real_run_v1_first_failure first_failure;
  /* Additive allowed-but-optional diagnostic for the unreleased Phase 17 v1
   * protocol. It records the machine's authoritative terminal stop
   * (reason, tick, pc, opcode, retired) independently of the observer's
   * validation outcome, so a real core stop cannot be mistaken for an observer
   * failure. reason indexes the core T64_STOP_REASON_* values (1..8); it is
   * absent on earlier envelopes and on the UINT32_MAX sentinel. pc/opcode are
   * present only when the core reported a stop detail. */
  bool has_core_stop;
  t64_real_run_v1_core_stop core_stop;
  uint64_t log_bytes;
  char log_sha256[T64_REAL_RUN_V1_DIGEST_SIZE];
  bool has_completion;
  uint64_t completion_tick;
  uint64_t break_code;
  char completion_pc[T64_REAL_RUN_V1_PC_SIZE];
  char completion_opcode[T64_REAL_RUN_V1_OPCODE_SIZE];
} t64_real_run_v1_guest_observation;

typedef struct {
  t64_real_run_v1_identity identity;
  uint64_t guest_bound;
  bool progress_known;
  uint64_t guest_ticks;
  uint64_t retired;
  bool trace_lost;
  size_t stage_count;
  t64_real_run_v1_stage stages[T64_REAL_RUN_V1_MAX_STAGES];
  t64_real_run_v1_guest_observation guest;
} t64_real_run_v1_child;

typedef enum {
  T64_REAL_RUN_V1_VERDICT_NOT_OBSERVED = 0,
  T64_REAL_RUN_V1_VERDICT_PASS,
  T64_REAL_RUN_V1_VERDICT_FAIL,
  T64_REAL_RUN_V1_VERDICT_TIMEOUT
} t64_real_run_v1_verdict;

typedef enum {
  T64_REAL_RUN_V1_HOST_OK = 0,
  T64_REAL_RUN_V1_HOST_REFUSED,
  T64_REAL_RUN_V1_HOST_WALL_TIMEOUT,
  T64_REAL_RUN_V1_HOST_CHILD_EXIT,
  T64_REAL_RUN_V1_HOST_INVALID_REPORT,
  T64_REAL_RUN_V1_HOST_OUTPUT_OVERFLOW,
  T64_REAL_RUN_V1_HOST_IO_ERROR
} t64_real_run_v1_host_status;

typedef struct {
  t64_real_run_v1_identity identity;
  bool qualifying;
  bool allow_shorter_nonqualifying_bound;
  /* Caller-config only, never serialized: a longer (diagnostic) bound above
   * T64_REAL_RUN_V1_GUEST_TICKS, up to T64_REAL_RUN_V1_GUEST_TICKS_LONG_CAP,
   * is accepted only when this is true and qualifying is false. */
  bool allow_longer_nonqualifying_bound;
  uint64_t guest_bound;
  uint64_t wall_ms;
  /* Independent transcript literal supplied by the caller. The SHA-256 is
   * recomputed by the library and compared with expected_log_sha256. */
  const uint8_t *expected_log;
  size_t expected_log_bytes;
  char expected_log_sha256[T64_REAL_RUN_V1_DIGEST_SIZE];
  t64_real_run_v1_stage_expectation
      expected_boot_stages[T64_REAL_RUN_V1_EXPECTED_BOOT_STAGES];
  char completion_pc[T64_REAL_RUN_V1_PC_SIZE];
  char completion_opcode[T64_REAL_RUN_V1_OPCODE_SIZE];
  uint64_t completion_break_code;
} t64_real_run_v1_expected;

typedef struct {
  t64_real_run_v1_identity identity;
  bool qualifying;
  uint64_t wall_ms;
  uint64_t guest_bound;
  bool progress_known;
  uint64_t guest_ticks;
  uint64_t retired;
  bool trace_lost;
  size_t stage_count;
  t64_real_run_v1_stage stages[T64_REAL_RUN_V1_MAX_STAGES];
  t64_real_run_v1_verdict verdict;
  t64_real_run_v1_guest_observation guest;
  t64_real_run_v1_host_status host_status;
  bool report_valid;
  bool has_child_exit;
  uint64_t child_exit;
  bool has_child_signal;
  uint64_t child_signal;
} t64_real_run_v1_report;

/* Parse a normalized child report or supervisor report. Each report is
 * refused above 8192 bytes. The outer parser requires the companion child
 * report when host.report_valid is true, matches its guest observations, and
 * binds outer log count/digest to the separately supplied supervisor capture.
 */
bool t64_real_run_v1_read_child(const uint8_t *bytes, size_t length,
                                const t64_real_run_v1_expected *expected,
                                t64_real_run_v1_child *out);
bool t64_real_run_v1_read(const uint8_t *bytes, size_t length,
                           const t64_real_run_v1_expected *expected,
                           const uint8_t *child_bytes,
                           size_t child_length,
                           const uint8_t *capture, size_t capture_length,
                           t64_real_run_v1_report *out);

/* Write canonical UTF-8 JSON to a caller buffer, with one trailing LF. The
 * outer writer applies the same child-report and capture checks as read. */
bool t64_real_run_v1_write_child(const t64_real_run_v1_child *child,
                                  const t64_real_run_v1_expected *expected,
                                  char *bytes_out, size_t capacity,
                                  size_t *length_out);
bool t64_real_run_v1_write(const t64_real_run_v1_report *report,
                            const t64_real_run_v1_expected *expected,
                            const uint8_t *child_bytes,
                            size_t child_length,
                            const uint8_t *capture, size_t capture_length,
                            char *bytes_out, size_t capacity,
                            size_t *length_out);

const char *t64_real_run_v1_stage_name(t64_real_run_v1_stage_kind kind);

#endif /* T64_REAL_RUN_V1_H */
