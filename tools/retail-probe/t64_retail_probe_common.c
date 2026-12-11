#include "t64_retail_probe_common.h"

#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static int append_text(char *out, size_t cap, size_t *used,
                       const char *text) {
  size_t length;

  if (out == NULL || used == NULL || text == NULL || *used >= cap) {
    return -1;
  }
  length = strlen(text);
  if (length >= cap - *used) {
    return -1;
  }
  (void)memcpy(out + *used, text, length);
  *used += length;
  out[*used] = '\0';
  return 0;
}

/* Labels and identifiers here are controlled constants from the core and this
 * tool, so no JSON escaping is needed; a NULL value is the JSON null. */
static int append_quoted(char *out, size_t cap, size_t *used,
                         const char *text) {
  if (text == NULL) {
    return append_text(out, cap, used, "null");
  }
  if (append_text(out, cap, used, "\"") != 0 ||
      append_text(out, cap, used, text) != 0) {
    return -1;
  }
  return append_text(out, cap, used, "\"");
}

static int append_u32(char *out, size_t cap, size_t *used, uint32_t value) {
  char scratch[16];
  int written = snprintf(scratch, sizeof scratch, "%" PRIu32, value);

  if (written < 0 || (size_t)written >= sizeof scratch) {
    return -1;
  }
  return append_text(out, cap, used, scratch);
}

static int append_u64(char *out, size_t cap, size_t *used, uint64_t value) {
  char scratch[24];
  int written = snprintf(scratch, sizeof scratch, "%" PRIu64, value);

  if (written < 0 || (size_t)written >= sizeof scratch) {
    return -1;
  }
  return append_text(out, cap, used, scratch);
}

static int append_bool(char *out, size_t cap, size_t *used, bool value) {
  return append_text(out, cap, used, value ? "true" : "false");
}

int t64_retail_format_json(char *out, size_t cap, const char *profile_id,
                           const char *admission, const char *cic_label,
                           const char *region_label,
                           const t64_retail_run_outcome *run,
                           uint64_t guest_bound) {
  size_t used = 0u;

  if (out == NULL || cap == 0u || run == NULL) {
    return -1;
  }
  out[0] = '\0';
  if (append_text(out, cap, &used, "{\"profile\":") != 0 ||
      append_quoted(out, cap, &used, profile_id) != 0 ||
      append_text(out, cap, &used, ",\"admission\":") != 0 ||
      append_quoted(out, cap, &used, admission) != 0 ||
      append_text(out, cap, &used, ",\"cic\":") != 0 ||
      append_quoted(out, cap, &used, cic_label) != 0 ||
      append_text(out, cap, &used, ",\"region\":") != 0 ||
      append_quoted(out, cap, &used, region_label) != 0) {
    return -1;
  }
  if (append_text(out, cap, &used, ",\"entry_pc\":") != 0) {
    return -1;
  }
  if (run->entry_present) {
    if (append_u32(out, cap, &used, run->entry_pc) != 0) {
      return -1;
    }
  } else if (append_text(out, cap, &used, "null") != 0) {
    return -1;
  }
  if (append_text(out, cap, &used, ",\"first_pc\":") != 0) {
    return -1;
  }
  if (run->first_present) {
    if (append_u32(out, cap, &used, run->first_pc) != 0) {
      return -1;
    }
  } else if (append_text(out, cap, &used, "null") != 0) {
    return -1;
  }
  if (append_text(out, cap, &used, ",\"first_opcode\":") != 0) {
    return -1;
  }
  if (run->first_present) {
    if (append_u32(out, cap, &used, run->first_opcode) != 0) {
      return -1;
    }
  } else if (append_text(out, cap, &used, "null") != 0) {
    return -1;
  }
  if (append_text(out, cap, &used, ",\"first_tick\":") != 0) {
    return -1;
  }
  if (run->first_present) {
    if (append_u64(out, cap, &used, run->first_tick) != 0) {
      return -1;
    }
  } else if (append_text(out, cap, &used, "null") != 0) {
    return -1;
  }
  if (append_text(out, cap, &used, ",\"retired\":") != 0 ||
      append_bool(out, cap, &used, run->retired) != 0 ||
      append_text(out, cap, &used, ",\"stalled\":") != 0 ||
      append_bool(out, cap, &used, run->stalled) != 0 ||
      append_text(out, cap, &used, ",\"stop\":") != 0 ||
      append_quoted(out, cap, &used, run->stop) != 0 ||
      append_text(out, cap, &used, ",\"guest_bound\":") != 0 ||
      append_u64(out, cap, &used, guest_bound) != 0 ||
      append_text(out, cap, &used, "}") != 0) {
    return -1;
  }
  if (used > (size_t)INT_MAX) {
    return -1;
  }
  return (int)used;
}
