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
  T64_RETAIL_MILESTONE_STOP_DEVICE_REFUSED,
  T64_RETAIL_MILESTONE_STOP_VIDEO_OVERSIZE
} t64_retail_milestone_stop;

/* The long-run milestone observation. last_pcs keeps at most the 16 most
 * recent retirement PCs in oldest-to-newest order; boot_present/boot_tick name
 * the first retirement at the header boot address. dropped accumulates trace
 * losses. stop_detail_* carry a terminal CPU stop, when one exists. The
 * last_refusal_* members keep the most recent BUS/device-refused record's
 * address, width, region and status; refusal_present distinguishes a real
 * zero value from one that never happened. seed_present distinguishes the
 * admitted-entry seed pair from an absent image; seed_s6/seed_s7 carry the
 * machine's prepared seed inputs. frames counts drained video packets, and the
 * first_frame_* members record the first drained packet's metadata only ---
 * never a pixel byte (T-23-17). */
typedef struct {
  bool entry_present;
  uint32_t entry_pc;
  /* The image header's boot address (offset 0x08), the only valid completion
   * target. entry_pc above is the IPL3 entry (0xA4000040). boot_entry_known is
   * false when the marshalled machine never supplied a header entry. */
  bool boot_entry_known;
  uint32_t boot_entry;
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
  /* Cause's ExcCode field and the CP0 BadVAddr of the first exception, so a
   * post-entry fault names its class and faulting address without a raw log. */
  bool exccode_present;
  uint32_t exception_exccode;
  bool bad_vaddr_present;
  uint32_t exception_badvaddr;
  /* The CP0 Status captured with the first exception, so a fetch fault can be
   * classified by the address mode (KSU/EXL/ERL/KX) it faulted in. */
  bool status_present;
  uint32_t exception_status;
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
  uint64_t frames;
  bool first_frame_present;
  uint64_t first_frame_tick;
  uint32_t first_frame_width;
  uint32_t first_frame_height;
  uint32_t first_frame_stride;
  uint32_t first_frame_format;
  uint32_t first_frame_encoding;
  uint64_t first_frame_sequence;
  /* The most recent drained packet's metadata. First_frame_* above stay the
   * first packet; these advance on every packet and never carry a pixel byte. */
  bool last_frame_present;
  uint64_t last_frame_tick;
  uint32_t last_frame_width;
  uint32_t last_frame_height;
  uint32_t last_frame_stride;
  uint32_t last_frame_format;
  uint64_t last_frame_sequence;
  /* Title mode: the label is title-specific. title_target is the requested
   * frame count, or 0 when --until-frames was absent (stop at the first frame).
   * title_target_reached is true only when at least title_target frames were
   * drained. audio_partial is true when audio traffic was observed and
   * discarded (the probe does not play audio) or an audio ring stayed queued. */
  bool title_mode;
  uint64_t title_target;
  bool title_target_reached;
  bool audio_partial;
  bool rdp_present;
  uint32_t rdp_refusal_reason;
  uint32_t rdp_last_opcode_field;
  t64_retail_milestone_stop stop;
} t64_retail_milestone;

/* Clears the outcome. */
void t64_retail_milestone_init(t64_retail_milestone *milestone);

/* Folds one drained trace record into the outcome. Non-CPU records and
 * unrelated kinds are ignored. */
void t64_retail_milestone_observe(t64_retail_milestone *milestone,
                                  const t64_trace_record *record);

/* Folds one dequeued video packet's metadata into the outcome. The first
 * packet supplies the first_frame_* members; every packet updates the
 * last_frame_* members and increments frames. No pixel byte is retained. */
void t64_retail_milestone_observe_frame(t64_retail_milestone *milestone,
                                        const t64_video_packet_info *info);

/* The stable lowercase stop label, or NULL for NONE. */
const char *t64_retail_milestone_stop_label(t64_retail_milestone_stop stop);

/* "first_frame" once at least one frame follows an observed retirement at the
 * header boot address, "ipl3_complete" when completion was observed with no
 * frame, otherwise "stalled". In title mode the label is title-specific:
 * "title_frames" when the requested frame count was reached, "first_frame"
 * when --until-frames was absent and a frame was drained, otherwise "stalled". */
const char *t64_retail_milestone_label(const t64_retail_milestone *milestone);/* True only when ipl3 completion was observed. */
bool t64_retail_milestone_complete(const t64_retail_milestone *milestone);

/* Applies the loss rule: a dropped record with no observed boot makes the stop
 * "lost", so a loss is never reported as a pass. In title mode the pass
 * evidence is a drained frame, so a loss only labels a frameless title run. */
void t64_retail_milestone_finalize(t64_retail_milestone *milestone);

/* The milestone compact-JSON producer. Fixed key order
 * mode, profile, admission, cic, region, reason, milestone, ipl3_complete,
 * boot_tick, boot_pc, seed_s6, seed_s7, entry_pc, boot_entry, retired,
 * retirement_count,
 * last_pcs, frames, first_frame_tick, first_frame_width, first_frame_height,
 * first_frame_stride, first_frame_format, first_frame_encoding,
 * first_frame_sequence, last_frame_tick, last_frame_width, last_frame_height,
 * last_frame_stride, last_frame_format, last_frame_sequence, audio_partial,
 * unsupported_pc, unsupported_opcode, exception_epc,
 * exception_cause, exception_exccode, exception_badvaddr, exception_status,
 * stop_pc, stop_opcode,
 * rdp_refusal_reason,
 * rdp_last_opcode_field, stop, last_refusal_address, last_refusal_width,
 * last_refusal_region, last_refusal_status, guest_bound with no spaces; mode is
 * always "milestone". ipl3_complete is a boolean true only for an observed
 * retirement at boot_entry, the image header's boot address, not a fixed pin.
 * Each seed member is a number when the
 * admitted machine supplied the seed and JSON null otherwise. Each frame member
 * is a number when a frame was drained and JSON null otherwise; no member
 * carries a pixel byte. The stop/unsupported/exception members are numbers
 * when the observation exists and JSON null otherwise; exception_cause is the
 * full CP0 Cause, exception_exccode its ExcCode field and exception_badvaddr
 * the first fault's CP0 BadVAddr and its CP0 Status; the rdp members are
 * numbers when the admitted machine reports them and JSON null otherwise. Each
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
