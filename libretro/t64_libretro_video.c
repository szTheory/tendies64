/*
 * The video sink of the Tendies64 libretro module (Phase 25, plan 25-05,
 * LVID-01). See t64_libretro_video.h for the contract.
 *
 * The conversion is an explicit byte swizzle, never a memcpy: the core emits
 * RGBA8 in memory order R, G, B, A while libretro XRGB8888 is a native-endian
 * word whose most significant byte is ignored. On the little-endian target the
 * bytes written are B, G, R, 0x00. The bounds checks run before the first write,
 * so a refused packet leaves the destination as it was.
 */
#include "t64_libretro_video.h"

const char *t64l_video_status_name(t64l_video_status status) {
  switch (status) {
    case T64L_VIDEO_OK:
      return "ok";
    case T64L_VIDEO_BAD_ARGUMENT:
      return "bad-argument";
    case T64L_VIDEO_BAD_ENCODING:
      return "bad-encoding";
    case T64L_VIDEO_BAD_GEOMETRY:
      return "bad-geometry";
    case T64L_VIDEO_TOO_LARGE:
      return "too-large";
    case T64L_VIDEO_SHORT_SOURCE:
      return "short-source";
    case T64L_VIDEO_SHORT_DESTINATION:
      return "short-destination";
    default:
      return "unknown";
  }
}

uint64_t t64l_target_tick(uint64_t n) {
  const uint64_t numerator = T64L_FIELD_TICKS_NUM;
  const uint64_t denominator = T64L_FIELD_TICKS_DEN;
  uint64_t whole_count;
  uint64_t remainder;
  uint64_t part;
  uint64_t part_ceil;
  uint64_t saturated_max;

  if (n == 0u) {
    return 0u;
  }
  /* n * numerator / denominator = whole_count * numerator + remainder * numerator / denominator */
  whole_count = n / denominator;
  remainder = n % denominator;
  /* The result ceil()s at at most numerator more than whole_count * numerator. */
  saturated_max = (UINT64_MAX - numerator) / numerator;
  if (whole_count > saturated_max) {
    return UINT64_MAX;
  }
  part = remainder * numerator; /* remainder < 715,909: no overflow */
  part_ceil = part / denominator + ((part % denominator) != 0u ? 1u : 0u);
  return whole_count * numerator + part_ceil;
}

t64l_video_status t64l_video_convert_xrgb8888(const t64_video_packet_info *info,
                                              const uint8_t *packet,
                                              size_t packet_length, uint8_t *dest,
                                              size_t dest_capacity,
                                              size_t dest_pitch) {
  size_t width;
  size_t height;
  size_t stride;
  size_t row_bytes;
  size_t y;
  size_t x;

  if (info == NULL || packet == NULL || dest == NULL) {
    return T64L_VIDEO_BAD_ARGUMENT;
  }
  if (info->output_encoding != T64_VIDEO_ENCODING_RGBA8) {
    return T64L_VIDEO_BAD_ENCODING;
  }
  if (info->width == 0u || info->height == 0u) {
    return T64L_VIDEO_BAD_GEOMETRY;
  }
  if (info->width > T64L_VIDEO_MAX_WIDTH || info->height > T64L_VIDEO_MAX_HEIGHT) {
    return T64L_VIDEO_TOO_LARGE;
  }
  width = (size_t)info->width;
  height = (size_t)info->height;
  stride = (size_t)info->stride_bytes;
  row_bytes = width * T64L_VIDEO_BYTES_PER_PIXEL;
  if (stride < row_bytes || dest_pitch < row_bytes) {
    return T64L_VIDEO_BAD_GEOMETRY;
  }
  /* Only the pixel bytes of the last row are required, not the stride padding. */
  if (packet_length < stride * (height - 1u) + row_bytes) {
    return T64L_VIDEO_SHORT_SOURCE;
  }
  if (dest_capacity < dest_pitch * (height - 1u) + row_bytes) {
    return T64L_VIDEO_SHORT_DESTINATION;
  }
  for (y = 0u; y < height; y++) {
    const uint8_t *src = packet + y * stride;
    uint8_t *dst = dest + y * dest_pitch;

    for (x = 0u; x < width; x++) {
      const uint8_t red = src[x * T64L_VIDEO_BYTES_PER_PIXEL + 0u];
      const uint8_t green = src[x * T64L_VIDEO_BYTES_PER_PIXEL + 1u];
      const uint8_t blue = src[x * T64L_VIDEO_BYTES_PER_PIXEL + 2u];

      /* Little-endian 0x00RRGGBB: byte order B, G, R, X (the X byte is zero). */
      dst[x * T64L_VIDEO_BYTES_PER_PIXEL + 0u] = blue;
      dst[x * T64L_VIDEO_BYTES_PER_PIXEL + 1u] = green;
      dst[x * T64L_VIDEO_BYTES_PER_PIXEL + 2u] = red;
      dst[x * T64L_VIDEO_BYTES_PER_PIXEL + 3u] = 0u;
    }
  }
  return T64L_VIDEO_OK;
}

t64l_video_status t64l_video_accept(t64l_video_sink_state *state,
                                    const t64_video_packet_info *info,
                                    const uint8_t *packet, size_t packet_length,
                                    uint8_t *dest, size_t dest_capacity) {
  t64l_video_status status;
  size_t pitch;

  if (state == NULL || info == NULL) {
    return T64L_VIDEO_BAD_ARGUMENT;
  }
  if (state->run_packets > 0u) {
    /* An earlier packet already filled the retained frame this run: it is the
     * drop, and the conversion below overwrites it with the newest packet. */
    state->drops++;
  }
  state->run_packets++;
  pitch = (size_t)info->width * T64L_VIDEO_BYTES_PER_PIXEL;
  status = t64l_video_convert_xrgb8888(info, packet, packet_length, dest,
                                       dest_capacity, pitch);
  if (status == T64L_VIDEO_OK) {
    state->have_frame = true;
    state->run_new_frame = true;
    state->last_width = info->width;
    state->last_height = info->height;
    state->last_pitch = pitch;
  }
  return status;
}

t64l_present_decision t64l_video_present(bool have_frame, bool new_frame,
                                         bool can_dupe) {
  if (new_frame) {
    return T64L_PRESENT_NEW;
  }
  if (!have_frame) {
    /* Nothing exists to dupe: no callback before the first frame. */
    return T64L_PRESENT_NONE;
  }
  if (can_dupe) {
    return T64L_PRESENT_NULL_DUPE;
  }
  /* A frontend that cannot dupe must receive the retained buffer, never NULL. */
  return T64L_PRESENT_RETAINED;
}
