#ifndef T64_RETAIL_PROBE_COMMON_H
#define T64_RETAIL_PROBE_COMMON_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "tendies64/t64_machine.h"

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

/* The one compact-JSON producer. Writes the fixed key order
 * profile, admission, cic, region, entry_pc, first_pc, first_opcode,
 * first_tick, retired, stalled, stop, guest_bound with no spaces after ':' or
 * ','; a NULL string emits null and an absent numeric emits null. Returns the
 * written length, or -1 on a NULL argument or truncation. */
int t64_retail_format_json(char *out, size_t cap, const char *profile_id,
                           const char *admission, const char *cic_label,
                           const char *region_label,
                           const t64_retail_run_outcome *run,
                           uint64_t guest_bound);

#endif /* T64_RETAIL_PROBE_COMMON_H */
