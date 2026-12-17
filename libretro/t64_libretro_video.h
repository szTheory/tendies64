/*
 * The video sink of the Tendies64 libretro module (Phase 25, plan 25-05,
 * LVID-01). It owns the cumulative rational field target, the explicit RGBA8
 * (memory order R, G, B, A) to XRGB8888 swizzle, the per-packet geometry and the
 * drain-all/present-one/drop decision.
 *
 * Pure C99 on the installed package: only <stdbool.h>, <stddef.h>, <stdint.h> and
 * <tendies64/t64_machine.h> (scripts/check-libretro-includes.sh guards it). The
 * conversion validates the packet's encoding, geometry, stride and length before
 * the first destination write; a refused conversion leaves the destination
 * untouched. Nothing here reads a clock, opens a window or writes a file.
 */
#ifndef T64L_LIBRETRO_VIDEO_H
#define T64L_LIBRETRO_VIDEO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <tendies64/t64_machine.h>

/* The exact guest field period as a rational: 812,175 source cycles at the
 * 48,681,812 Hz source clock over the 62,500,000 Hz guest clock. */
#define T64L_FIELD_TICKS_NUM UINT64_C(746484375000)
#define T64L_FIELD_TICKS_DEN UINT64_C(715909)

/* The core's hard video cap. A larger packet is refused, never cropped. */
#define T64L_VIDEO_MAX_WIDTH 320u
#define T64L_VIDEO_MAX_HEIGHT 240u
#define T64L_VIDEO_BYTES_PER_PIXEL 4u

/* The result of one conversion or one queued packet. */
typedef enum {
  T64L_VIDEO_OK = 0,          /* the packet converted */
  T64L_VIDEO_BAD_ARGUMENT,    /* a NULL pointer */
  T64L_VIDEO_BAD_ENCODING,    /* not T64_VIDEO_ENCODING_RGBA8 */
  T64L_VIDEO_BAD_GEOMETRY,    /* zero dimensions or a stride/pitch under one row */
  T64L_VIDEO_TOO_LARGE,       /* over the 320 x 240 cap */
  T64L_VIDEO_SHORT_SOURCE,    /* the packet is shorter than its rows */
  T64L_VIDEO_SHORT_DESTINATION /* the destination is shorter than its rows */
} t64l_video_status;

/* The stable lowercase-hyphenated name of a status, for logs. */
const char *t64l_video_status_name(t64l_video_status status);

/* The guest tick run n must reach from the run origin:
 * ceil(n * 746,484,375,000 / 715,909), computed with a quotient/remainder split
 * so a realistic large n does not overflow. Saturates at UINT64_MAX only for an
 * n whose exact result cannot be represented (the caller refuses to advance). */
uint64_t t64l_target_tick(uint64_t n);

/* Convert one raw RGBA8 packet to XRGB8888: each destination word is
 * (r << 16) | (g << 8) | b with the X byte zero, written at a tight pitch of
 * width * 4. The source may carry stride padding after each row. Every check
 * precedes the first write. */
t64l_video_status t64l_video_convert_xrgb8888(const t64_video_packet_info *info,
                                              const uint8_t *packet,
                                              size_t packet_length, uint8_t *dest,
                                              size_t dest_capacity, size_t dest_pitch);

/* The per-load video sink state: the retained frame, the newest-packet choice
 * and the drop count. The module resets run_packets and run_new_frame before
 * every run. */
typedef struct {
  bool have_frame;      /* a frame has been accepted since the last load */
  bool run_new_frame;   /* a frame was accepted during this run */
  uint64_t run_packets; /* packets offered to the sink this run */
  uint64_t drops;       /* older packets discarded in a run */
  unsigned last_width;
  unsigned last_height;
  size_t last_pitch;
} t64l_video_sink_state;

/* Feed one drained packet into the destination. Every packet after the first in
 * a run increments the drop count and overwrites the destination, so the retained
 * frame is the newest packet and the earlier ones are counted, not shown. */
t64l_video_status t64l_video_accept(t64l_video_sink_state *state,
                                    const t64_video_packet_info *info,
                                    const uint8_t *packet, size_t packet_length,
                                    uint8_t *dest, size_t dest_capacity);

/* The one-callback decision for a run. NEW presents the converted newest frame;
 * NULL_DUPE re-presents NULL because the frontend allows duping; RETAINED
 * re-presents the last buffer because it does not; NONE means no callback. */
typedef enum {
  T64L_PRESENT_NONE = 0,
  T64L_PRESENT_NEW,
  T64L_PRESENT_NULL_DUPE,
  T64L_PRESENT_RETAINED
} t64l_present_decision;

t64l_present_decision t64l_video_present(bool have_frame, bool new_frame,
                                         bool can_dupe);

#endif /* T64L_LIBRETRO_VIDEO_H */
