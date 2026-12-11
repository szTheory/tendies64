#ifndef T64_RETAIL_PROBE_COMMON_H
#define T64_RETAIL_PROBE_COMMON_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "tendies64/t64_machine.h"

#include "t64_retail_boot_pins.h"

/* Why the bounded advance stopped. NONE means no classified stop. */
typedef enum {
  T64_RETAIL_STOP_NONE = 0,
  T64_RETAIL_STOP_INSTRUCTION,
  T64_RETAIL_STOP_BOUND,
  T64_RETAIL_STOP_WALL,
  T64_RETAIL_STOP_CPU_UNSUPPORTED,
  T64_RETAIL_STOP_HALT,
  T64_RETAIL_STOP_LOST
} t64_retail_stop;

/* The probe's single run outcome. entry_present and first_present distinguish
 * a real zero-valued observation from one that never happened. */
typedef struct {
  bool retired;
  bool stalled;
  bool entry_present;
  bool first_present;
  uint32_t entry_pc;
  uint32_t first_pc;
  uint32_t first_opcode;
  uint64_t first_tick;
  const char *stop;
} t64_retail_run_outcome;

/* Decodes a drained trace set in FIFO order: the first CPU_ENTRY supplies
 * entry_pc, the first CPU_RETIREMENT supplies (pc, opcode, tick) and proves a
 * retirement. A set with no retirement is stalled; dropped records with no
 * retirement report the loss label rather than guessing. Returns false on a
 * NULL outcome or a NULL record span of nonzero count. */
bool t64_retail_decode_run(const t64_trace_record *records, size_t count,
                           t64_retail_stop stop, uint64_t dropped,
                           t64_retail_run_outcome *out);

/* 0 only when the first instruction retired, 1 otherwise. */
int t64_retail_exit_code(const t64_retail_run_outcome *run);

/* The one compact-JSON producer. Writes the fixed key order
 * profile, admission, cic, region, reason, entry_pc, first_pc, first_opcode,
 * first_tick, retired, stalled, stop, guest_bound with no spaces after ':' or
 * ','; a NULL string emits null and an absent numeric emits null. Returns the
 * written length, or -1 on a NULL argument or truncation. */
int t64_retail_format_json(char *out, size_t cap, const char *profile_id,
                           const char *admission, const char *cic_label,
                           const char *region_label, const char *reason,
                           const t64_retail_run_outcome *run,
                           uint64_t guest_bound);

/* Milestone-mode stop labels. BOUND means the chunk target was reached and is
 * diagnostic, not a failure; the others are terminal or guard stops. */
typedef enum {
  T64_RETAIL_MILESTONE_STOP_NONE = 0,
  T64_RETAIL_MILESTONE_STOP_BOUND,
  T64_RETAIL_MILESTONE_STOP_HALT,
  T64_RETAIL_MILESTONE_STOP_QUIESCENT,
  T64_RETAIL_MILESTONE_STOP_RESOURCE_LIMIT,
  T64_RETAIL_MILESTONE_STOP_CPU_UNSUPPORTED,
  T64_RETAIL_MILESTONE_STOP_GUEST_COMPLETION,
  T64_RETAIL_MILESTONE_STOP_WALL,
  T64_RETAIL_MILESTONE_STOP_LOST,
  T64_RETAIL_MILESTONE_STOP_DEVICE_REFUSED
} t64_retail_milestone_stop;

/* The long-run milestone observation. last_pcs keeps at most the 16 most
 * recent retirement PCs in oldest-to-newest order; boot_present/boot_tick name
 * the first retirement at the header boot address. dropped accumulates trace
 * losses. stop_detail_* carry a terminal CPU stop, when one exists. The
 * last_refusal_* members keep the most recent BUS/device-refused record's
 * address, width, region and status; refusal_present distinguishes a real
 * zero value from one that never happened. seed_present distinguishes the
 * admitted-entry seed pair from an absent image; seed_s6/seed_s7 carry the
 * machine's prepared seed inputs. */
typedef struct {
  bool entry_present;
  uint32_t entry_pc;
  bool boot_present;
  uint32_t boot_pc;
  uint64_t boot_tick;
  bool seed_present;
  uint32_t seed_s6;
  uint32_t seed_s7;
  bool exception_present;
  uint32_t exception_epc;
  uint32_t exception_cause;
  bool cause_present;
  bool unsupported_present;
  uint32_t unsupported_pc;
  uint32_t unsupported_opcode;
  uint64_t retirement_count;
  uint32_t last_pcs[T64_RETAIL_MILESTONE_LAST_PCS];
  size_t last_pc_count;
  uint64_t dropped;
  bool stop_detail_present;
  uint64_t stop_retired;
  uint32_t stop_pc;
  uint32_t stop_opcode;
  bool refusal_present;
  uint32_t last_refusal_address;
  uint32_t last_refusal_width;
  uint32_t last_refusal_region;
  uint32_t last_refusal_status;
  t64_retail_milestone_stop stop;
} t64_retail_milestone;

/* Clears the outcome. */
void t64_retail_milestone_init(t64_retail_milestone *milestone);

/* Folds one drained trace record into the outcome. Non-CPU records and
 * unrelated kinds are ignored. */
void t64_retail_milestone_observe(t64_retail_milestone *milestone,
                                  const t64_trace_record *record);

/* The stable lowercase stop label, or NULL for NONE. */
const char *t64_retail_milestone_stop_label(t64_retail_milestone_stop stop);

/* "ipl3_complete" only when a retirement at the header boot address was
 * observed, otherwise "stalled". */
const char *t64_retail_milestone_label(const t64_retail_milestone *milestone);/* True only in the ipl3_complete case. */
bool t64_retail_milestone_complete(const t64_retail_milestone *milestone);

/* Applies the loss rule: a dropped record with no observed boot makes the
 * stop "lost", so a loss is never reported as a pass. */
void t64_retail_milestone_finalize(t64_retail_milestone *milestone);

/* The milestone compact-JSON producer. Fixed key order
 * mode, profile, admission, cic, region, reason, milestone, ipl3_complete,
 * boot_tick, boot_pc, seed_s6, seed_s7, entry_pc, retired, retirement_count,
 * last_pcs, stop, last_refusal_address, last_refusal_width,
 * last_refusal_region, last_refusal_status, guest_bound with no spaces; mode is
 * always "milestone". ipl3_complete is a boolean true only for an observed
 * retirement at the header boot address. Each seed member is a number when the
 * admitted machine supplied the seed and JSON null otherwise. Each
 * last_refusal_* member is a number when a BUS/device-refused record was
 * observed and JSON null otherwise. Returns the written length or -1. */
int t64_retail_milestone_format_json(char *out, size_t cap,
                                     const char *profile_id,
                                     const char *admission,
                                     const char *cic_label,
                                     const char *region_label,
                                     const char *reason,
                                     const t64_retail_milestone *milestone,
                                     uint64_t guest_bound);

#endif /* T64_RETAIL_PROBE_COMMON_H */
