#ifndef T64_RETAIL_PROBE_COMMON_H
#define T64_RETAIL_PROBE_COMMON_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "tendies64/t64_machine.h"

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

#endif /* T64_RETAIL_PROBE_COMMON_H */
