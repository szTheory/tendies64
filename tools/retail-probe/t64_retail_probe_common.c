#include "t64_retail_probe_common.h"

#include "t64_internal.h"

#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>

static const char *stop_label(t64_retail_stop stop) {
  switch (stop) {
    case T64_RETAIL_STOP_INSTRUCTION:
      return "instruction";
    case T64_RETAIL_STOP_BOUND:
      return "bound";
    case T64_RETAIL_STOP_WALL:
      return "wall";
    case T64_RETAIL_STOP_CPU_UNSUPPORTED:
      return "cpu_unsupported";
    case T64_RETAIL_STOP_HALT:
      return "halt";
    case T64_RETAIL_STOP_LOST:
      return "lost";
    case T64_RETAIL_STOP_NONE:
    default:
      return NULL;
  }
}

bool t64_retail_decode_run(const t64_trace_record *records, size_t count,
                           t64_retail_stop stop, uint64_t dropped,
                           t64_retail_run_outcome *out) {
  size_t index;

  if (out == NULL || (records == NULL && count != 0u)) {
    return false;
  }
  (void)memset(out, 0, sizeof *out);
  for (index = 0u; index < count; index++) {
    const t64_trace_record *record = &records[index];

    if (record->device != T64_TRACE_DEVICE_MACHINE) {
      continue;
    }
    if (record->kind == T64_TRACE_KIND_CPU_ENTRY && !out->entry_present) {
      out->entry_present = true;
      out->entry_pc = (uint32_t)record->value;
    } else if (record->kind == T64_TRACE_KIND_CPU_RETIREMENT &&
               !out->first_present) {
      out->first_present = true;
      out->first_pc = (uint32_t)(record->value >> 32u);
      out->first_opcode = (uint32_t)record->value;
      out->first_tick = record->tick;
    }
  }
  out->retired = out->first_present;
  if (out->retired) {
    out->stalled = false;
    out->stop = stop_label(stop);
  } else if (dropped > 0u) {
    out->stalled = true;
    out->stop = stop_label(T64_RETAIL_STOP_LOST);
  } else {
    out->stalled = stop != T64_RETAIL_STOP_NONE;
    out->stop = stop_label(stop);
  }
  return true;
}

int t64_retail_exit_code(const t64_retail_run_outcome *run) {
  if (run == NULL) {
    return 1;
  }
  return run->retired ? 0 : 1;
}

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

/* A present number or the JSON null. */
static int append_opt_u32(char *out, size_t cap, size_t *used, bool present,
                          uint32_t value) {
  if (present) {
    return append_u32(out, cap, used, value);
  }
  return append_text(out, cap, used, "null");
}

int t64_retail_format_json(char *out, size_t cap, const char *profile_id,
                           const char *admission, const char *cic_label,
                           const char *region_label, const char *reason,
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
      append_quoted(out, cap, &used, region_label) != 0 ||
      append_text(out, cap, &used, ",\"reason\":") != 0 ||
      append_quoted(out, cap, &used, reason) != 0) {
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

void t64_retail_milestone_init(t64_retail_milestone *milestone) {
  if (milestone == NULL) {
    return;
  }
  (void)memset(milestone, 0, sizeof *milestone);
  milestone->stop = T64_RETAIL_MILESTONE_STOP_NONE;
}

void t64_retail_milestone_observe(t64_retail_milestone *milestone,
                                  const t64_trace_record *record) {
  uint32_t pc;

  if (milestone == NULL || record == NULL) {
    return;
  }
  if (record->device == T64_TRACE_DEVICE_BUS) {
    if (record->kind == T64_TRACE_KIND_BUS_DEVICE_REFUSED) {
      /* Keep the most recent refusal; the next one overwrites it. */
      milestone->refusal_present = true;
      milestone->last_refusal_address = (uint32_t)(record->value >> 32u);
      milestone->last_refusal_region =
          (uint32_t)((record->value >> 24u) & UINT64_C(0xff));
      milestone->last_refusal_width =
          (uint32_t)((record->value >> 8u) & UINT64_C(0xff));
      milestone->last_refusal_status =
          (uint32_t)(record->value & UINT64_C(0xff));
    }
    return;
  }
  if (record->device != T64_TRACE_DEVICE_MACHINE) {
    return;
  }
  switch (record->kind) {
    case T64_TRACE_KIND_CPU_ENTRY:
      if (!milestone->entry_present) {
        milestone->entry_present = true;
        milestone->entry_pc = (uint32_t)record->value;
      }
      break;
    case T64_TRACE_KIND_CPU_RETIREMENT:
      pc = (uint32_t)(record->value >> 32u);
      if (!milestone->boot_present && milestone->boot_entry_known &&
          pc == milestone->boot_entry) {
        milestone->boot_present = true;
        milestone->boot_pc = pc;
        milestone->boot_tick = record->tick;
      }
      milestone->retirement_count++;
      if (milestone->last_pc_count < (size_t)T64_RETAIL_MILESTONE_LAST_PCS) {
        milestone->last_pcs[milestone->last_pc_count] = pc;
        milestone->last_pc_count++;
      } else {
        (void)memmove(&milestone->last_pcs[0], &milestone->last_pcs[1],
                      (size_t)(T64_RETAIL_MILESTONE_LAST_PCS - 1u) *
                          sizeof milestone->last_pcs[0]);
        milestone->last_pcs[T64_RETAIL_MILESTONE_LAST_PCS - 1u] = pc;
      }
      break;
    case T64_TRACE_KIND_CPU_EXCEPTION:
      if (!milestone->exception_present) {
        milestone->exception_present = true;
        milestone->exception_epc = (uint32_t)record->value;
      }
      break;
    case T64_TRACE_KIND_CPU_EXCEPTION_STATE:
      if (milestone->exception_present && !milestone->cause_present) {
        milestone->cause_present = true;
        milestone->exception_cause = (uint32_t)record->value;
        milestone->exccode_present = true;
        milestone->exception_exccode =
            (uint32_t)(record->value >> 2u) & UINT32_C(0x1f);
        milestone->status_present = true;
        milestone->exception_status =
            (uint32_t)(record->value >> 32u);
      }
      break;
    case T64_TRACE_KIND_CPU_EXCEPTION_BADVADDR:
      if (milestone->exception_present && !milestone->bad_vaddr_present) {
        milestone->bad_vaddr_present = true;
        milestone->exception_badvaddr = (uint32_t)record->value;
      }
      break;
    case T64_TRACE_KIND_CPU_UNSUPPORTED:
      if (!milestone->unsupported_present) {
        milestone->unsupported_present = true;
        milestone->unsupported_pc = (uint32_t)(record->value >> 32u);
        milestone->unsupported_opcode = (uint32_t)record->value;
      }
      break;
    default:
      break;
  }
}

const char *t64_retail_milestone_stop_label(t64_retail_milestone_stop stop) {
  switch (stop) {
    case T64_RETAIL_MILESTONE_STOP_BOUND:
      return "bound";
    case T64_RETAIL_MILESTONE_STOP_HALT:
      return "halt";
    case T64_RETAIL_MILESTONE_STOP_QUIESCENT:
      return "quiescent";
    case T64_RETAIL_MILESTONE_STOP_RESOURCE_LIMIT:
      return "resource_limit";
    case T64_RETAIL_MILESTONE_STOP_CPU_UNSUPPORTED:
      return "cpu_unsupported";
    case T64_RETAIL_MILESTONE_STOP_GUEST_COMPLETION:
      return "guest_completion";
    case T64_RETAIL_MILESTONE_STOP_WALL:
      return "wall";
    case T64_RETAIL_MILESTONE_STOP_LOST:
      return "lost";
    case T64_RETAIL_MILESTONE_STOP_DEVICE_REFUSED:
      return "device_refused";
    case T64_RETAIL_MILESTONE_STOP_VIDEO_OVERSIZE:
      return "video_oversize";
    case T64_RETAIL_MILESTONE_STOP_NONE:
    default:
      return NULL;
  }
}

void t64_retail_milestone_observe_frame(t64_retail_milestone *milestone,
                                        const t64_video_packet_info *info) {
  if (milestone == NULL || info == NULL) {
    return;
  }
  if (!milestone->first_frame_present) {
    milestone->first_frame_present = true;
    milestone->first_frame_tick = info->start_tick;
    milestone->first_frame_width = info->width;
    milestone->first_frame_height = info->height;
    milestone->first_frame_stride = info->stride_bytes;
    milestone->first_frame_format = info->source_format;
    milestone->first_frame_encoding = info->output_encoding;
    milestone->first_frame_sequence = info->sequence;
  }
  milestone->last_frame_present = true;
  milestone->last_frame_tick = info->start_tick;
  milestone->last_frame_width = info->width;
  milestone->last_frame_height = info->height;
  milestone->last_frame_stride = info->stride_bytes;
  milestone->last_frame_format = info->source_format;
  milestone->last_frame_sequence = info->sequence;
  milestone->frames++;
}

const char *t64_retail_milestone_label(const t64_retail_milestone *milestone) {
  if (milestone != NULL && milestone->title_mode) {
    if (!milestone->last_frame_present) {
      return "stalled";
    }
    if (milestone->title_target == 0u) {
      return "first_frame";
    }
    return milestone->title_target_reached ? "title_frames" : "stalled";
  }
  if (milestone != NULL && milestone->boot_present &&
      milestone->boot_entry_known &&
      milestone->boot_pc == milestone->boot_entry) {
    return milestone->frames > 0u ? "first_frame" : "ipl3_complete";
  }
  return "stalled";
}

bool t64_retail_milestone_complete(const t64_retail_milestone *milestone) {
  return milestone != NULL && milestone->boot_present &&
         milestone->boot_entry_known &&
         milestone->boot_pc == milestone->boot_entry;
}

void t64_retail_milestone_finalize(t64_retail_milestone *milestone) {
  if (milestone == NULL) {
    return;
  }
  if (milestone->title_mode) {
    /* A title run's pass evidence is a drained frame, not boot completion (an
     * authored fixture has no retail header entry). A dropped trace record
     * only turns a frameless run into a loss; a run that drained a frame keeps
     * its own stop and label. */
    if (milestone->dropped > 0u && !milestone->last_frame_present) {
      milestone->stop = T64_RETAIL_MILESTONE_STOP_LOST;
    }
    return;
  }
  if (milestone->dropped > 0u && !milestone->boot_present) {
    milestone->stop = T64_RETAIL_MILESTONE_STOP_LOST;
  }
}

int t64_retail_milestone_format_json(char *out, size_t cap,
                                     const char *profile_id,
                                     const char *admission,
                                     const char *cic_label,
                                     const char *region_label,
                                     const char *reason,
                                     const t64_retail_milestone *milestone,
                                     uint64_t guest_bound) {
  size_t used = 0u;
  size_t index;
  const char *stop;

  if (out == NULL || cap == 0u || milestone == NULL) {
    return -1;
  }
  stop = t64_retail_milestone_stop_label(milestone->stop);
  out[0] = '\0';
  if (append_text(out, cap, &used, "{\"mode\":\"milestone\",\"profile\":") !=
          0 ||
      append_quoted(out, cap, &used, profile_id) != 0 ||
      append_text(out, cap, &used, ",\"admission\":") != 0 ||
      append_quoted(out, cap, &used, admission) != 0 ||
      append_text(out, cap, &used, ",\"cic\":") != 0 ||
      append_quoted(out, cap, &used, cic_label) != 0 ||
      append_text(out, cap, &used, ",\"region\":") != 0 ||
      append_quoted(out, cap, &used, region_label) != 0 ||
      append_text(out, cap, &used, ",\"reason\":") != 0 ||
      append_quoted(out, cap, &used, reason) != 0 ||
      append_text(out, cap, &used, ",\"milestone\":") != 0 ||
      append_quoted(out, cap, &used, t64_retail_milestone_label(milestone)) !=
          0) {
    return -1;
  }
  if (append_text(out, cap, &used, ",\"ipl3_complete\":") != 0 ||
      append_bool(out, cap, &used,
                  t64_retail_milestone_complete(milestone)) != 0) {
    return -1;
  }
  if (append_text(out, cap, &used, ",\"boot_tick\":") != 0) {
    return -1;
  }
  if (milestone->boot_present) {
    if (append_u64(out, cap, &used, milestone->boot_tick) != 0) {
      return -1;
    }
  } else if (append_text(out, cap, &used, "null") != 0) {
    return -1;
  }
  if (append_text(out, cap, &used, ",\"boot_pc\":") != 0) {
    return -1;
  }
  if (milestone->boot_present) {
    if (append_u32(out, cap, &used, milestone->boot_pc) != 0) {
      return -1;
    }
  } else if (append_text(out, cap, &used, "null") != 0) {
    return -1;
  }
  if (append_text(out, cap, &used, ",\"seed_s6\":") != 0) {
    return -1;
  }
  if (milestone->seed_present) {
    if (append_u32(out, cap, &used, milestone->seed_s6) != 0) {
      return -1;
    }
  } else if (append_text(out, cap, &used, "null") != 0) {
    return -1;
  }
  if (append_text(out, cap, &used, ",\"seed_s7\":") != 0) {
    return -1;
  }
  if (milestone->seed_present) {
    if (append_u32(out, cap, &used, milestone->seed_s7) != 0) {
      return -1;
    }
  } else if (append_text(out, cap, &used, "null") != 0) {
    return -1;
  }
  if (append_text(out, cap, &used, ",\"entry_pc\":") != 0) {
    return -1;
  }
  if (milestone->entry_present) {
    if (append_u32(out, cap, &used, milestone->entry_pc) != 0) {
      return -1;
    }
  } else if (append_text(out, cap, &used, "null") != 0) {
    return -1;
  }
  if (append_text(out, cap, &used, ",\"boot_entry\":") != 0) {
    return -1;
  }
  if (milestone->boot_entry_known) {
    if (append_u32(out, cap, &used, milestone->boot_entry) != 0) {
      return -1;
    }
  } else if (append_text(out, cap, &used, "null") != 0) {
    return -1;
  }
  if (append_text(out, cap, &used, ",\"retired\":") != 0 ||
      append_bool(out, cap, &used, milestone->retirement_count > 0u) != 0 ||
      append_text(out, cap, &used, ",\"retirement_count\":") != 0 ||
      append_u64(out, cap, &used, milestone->retirement_count) != 0 ||
      append_text(out, cap, &used, ",\"last_pcs\":[") != 0) {
    return -1;
  }
  for (index = 0u; index < milestone->last_pc_count; index++) {
    if (index != 0u && append_text(out, cap, &used, ",") != 0) {
      return -1;
    }
    if (append_u32(out, cap, &used, milestone->last_pcs[index]) != 0) {
      return -1;
    }
  }
  if (append_text(out, cap, &used, "]") != 0 ||
      append_text(out, cap, &used, ",\"frames\":") != 0 ||
      append_u64(out, cap, &used, milestone->frames) != 0) {
    return -1;
  }
  if (append_text(out, cap, &used, ",\"first_frame_tick\":") != 0) {
    return -1;
  }
  if (milestone->first_frame_present) {
    if (append_u64(out, cap, &used, milestone->first_frame_tick) != 0) {
      return -1;
    }
  } else if (append_text(out, cap, &used, "null") != 0) {
    return -1;
  }
  {
    static const char *const frame_keys[] = {
        ",\"first_frame_width\":", ",\"first_frame_height\":",
        ",\"first_frame_stride\":", ",\"first_frame_format\":",
        ",\"first_frame_encoding\":"};
    const uint32_t frame_values[] = {
        milestone->first_frame_width, milestone->first_frame_height,
        milestone->first_frame_stride, milestone->first_frame_format,
        milestone->first_frame_encoding};
    size_t key_index;

    for (key_index = 0u; key_index < sizeof frame_keys / sizeof frame_keys[0];
         key_index++) {
      if (append_text(out, cap, &used, frame_keys[key_index]) != 0) {
        return -1;
      }
      if (milestone->first_frame_present) {
        if (append_u32(out, cap, &used, frame_values[key_index]) != 0) {
          return -1;
        }
      } else if (append_text(out, cap, &used, "null") != 0) {
        return -1;
      }
    }
  }
  if (append_text(out, cap, &used, ",\"first_frame_sequence\":") != 0) {
    return -1;
  }
  if (milestone->first_frame_present) {
    if (append_u64(out, cap, &used, milestone->first_frame_sequence) != 0) {
      return -1;
    }
  } else if (append_text(out, cap, &used, "null") != 0) {
    return -1;
  }
  /* The most recent packet's metadata and the audio-partial observation. Like
   * the first_frame members, these are metadata only, never a pixel byte. */
  if (append_text(out, cap, &used, ",\"last_frame_tick\":") != 0) {
    return -1;
  }
  if (milestone->last_frame_present) {
    if (append_u64(out, cap, &used, milestone->last_frame_tick) != 0) {
      return -1;
    }
  } else if (append_text(out, cap, &used, "null") != 0) {
    return -1;
  }
  {
    static const char *const last_keys[] = {
        ",\"last_frame_width\":", ",\"last_frame_height\":",
        ",\"last_frame_stride\":", ",\"last_frame_format\":"};
    const uint32_t last_values[] = {
        milestone->last_frame_width, milestone->last_frame_height,
        milestone->last_frame_stride, milestone->last_frame_format};
    size_t key_index;

    for (key_index = 0u; key_index < sizeof last_keys / sizeof last_keys[0];
         key_index++) {
      if (append_text(out, cap, &used, last_keys[key_index]) != 0) {
        return -1;
      }
      if (milestone->last_frame_present) {
        if (append_u32(out, cap, &used, last_values[key_index]) != 0) {
          return -1;
        }
      } else if (append_text(out, cap, &used, "null") != 0) {
        return -1;
      }
    }
  }
  if (append_text(out, cap, &used, ",\"last_frame_sequence\":") != 0) {
    return -1;
  }
  if (milestone->last_frame_present) {
    if (append_u64(out, cap, &used, milestone->last_frame_sequence) != 0) {
      return -1;
    }
  } else if (append_text(out, cap, &used, "null") != 0) {
    return -1;
  }
  if (append_text(out, cap, &used, ",\"audio_partial\":") != 0 ||
      append_bool(out, cap, &used, milestone->audio_partial) != 0) {
    return -1;
  }
  /* Terminal diagnostics: the unsupported instruction, the first exception,
   * the CPU stop detail and the RDP's own refusal fields, so a stall can be
   * named without a raw log. */
  if (append_text(out, cap, &used, ",\"unsupported_pc\":") != 0 ||
      append_opt_u32(out, cap, &used, milestone->unsupported_present,
                     milestone->unsupported_pc) != 0 ||
      append_text(out, cap, &used, ",\"unsupported_opcode\":") != 0 ||
      append_opt_u32(out, cap, &used, milestone->unsupported_present,
                     milestone->unsupported_opcode) != 0 ||
      append_text(out, cap, &used, ",\"exception_epc\":") != 0 ||
      append_opt_u32(out, cap, &used, milestone->exception_present,
                     milestone->exception_epc) != 0 ||
      append_text(out, cap, &used, ",\"exception_cause\":") != 0 ||
      append_opt_u32(out, cap, &used, milestone->cause_present,
                     milestone->exception_cause) != 0 ||
      append_text(out, cap, &used, ",\"exception_exccode\":") != 0 ||
      append_opt_u32(out, cap, &used, milestone->exccode_present,
                     milestone->exception_exccode) != 0 ||
      append_text(out, cap, &used, ",\"exception_badvaddr\":") != 0 ||
      append_opt_u32(out, cap, &used, milestone->bad_vaddr_present,
                     milestone->exception_badvaddr) != 0 ||
      append_text(out, cap, &used, ",\"exception_status\":") != 0 ||
      append_opt_u32(out, cap, &used, milestone->status_present,
                     milestone->exception_status) != 0 ||
      append_text(out, cap, &used, ",\"stop_pc\":") != 0 ||
      append_opt_u32(out, cap, &used, milestone->stop_detail_present,
                     milestone->stop_pc) != 0 ||
      append_text(out, cap, &used, ",\"stop_opcode\":") != 0 ||
      append_opt_u32(out, cap, &used, milestone->stop_detail_present,
                     milestone->stop_opcode) != 0 ||
      append_text(out, cap, &used, ",\"rdp_refusal_reason\":") != 0 ||
      append_opt_u32(out, cap, &used, milestone->rdp_present,
                     milestone->rdp_refusal_reason) != 0 ||
      append_text(out, cap, &used, ",\"rdp_last_opcode_field\":") != 0 ||
      append_opt_u32(out, cap, &used, milestone->rdp_present,
                     milestone->rdp_last_opcode_field) != 0) {
    return -1;
  }
  if (append_text(out, cap, &used, ",\"stop\":") != 0 ||
      append_quoted(out, cap, &used, stop) != 0) {
    return -1;
  }
  if (append_text(out, cap, &used, ",\"last_refusal_address\":") != 0) {
    return -1;
  }
  if (milestone->refusal_present) {
    if (append_u32(out, cap, &used, milestone->last_refusal_address) != 0) {
      return -1;
    }
  } else if (append_text(out, cap, &used, "null") != 0) {
    return -1;
  }
  if (append_text(out, cap, &used, ",\"last_refusal_width\":") != 0) {
    return -1;
  }
  if (milestone->refusal_present) {
    if (append_u32(out, cap, &used, milestone->last_refusal_width) != 0) {
      return -1;
    }
  } else if (append_text(out, cap, &used, "null") != 0) {
    return -1;
  }
  if (append_text(out, cap, &used, ",\"last_refusal_region\":") != 0) {
    return -1;
  }
  if (milestone->refusal_present) {
    if (append_u32(out, cap, &used, milestone->last_refusal_region) != 0) {
      return -1;
    }
  } else if (append_text(out, cap, &used, "null") != 0) {
    return -1;
  }
  if (append_text(out, cap, &used, ",\"last_refusal_status\":") != 0) {
    return -1;
  }
  if (milestone->refusal_present) {
    if (append_u32(out, cap, &used, milestone->last_refusal_status) != 0) {
      return -1;
    }
  } else if (append_text(out, cap, &used, "null") != 0) {
    return -1;
  }
  if (append_text(out, cap, &used, ",\"guest_bound\":") != 0 ||
      append_u64(out, cap, &used, guest_bound) != 0 ||
      append_text(out, cap, &used, "}") != 0) {
    return -1;
  }
  if (used > (size_t)INT_MAX) {
    return -1;
  }
  return (int)used;
}
