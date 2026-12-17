/*
 * The frame and audio helpers of the minimal host (Phase 12, plan 12-08, DR-14). See
 * t64h_frames.h for the contract.
 */
#define _POSIX_C_SOURCE 200809L
#include "t64h_frames.h"

#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

/* The path bound of a capture, matching the receipt writer (t64h_pump.c). */
#define T64H_FRAME_PPM_PATH_MAX 4096u
/* The header "P6\n<10-digit width> <10-digit height>\n255\n" fits well inside this. */
#define T64H_FRAME_PPM_HEADER_MAX 32u

const char *t64h_frame_status_name(t64h_frame_status status) {
  switch (status) {
    case T64H_FRAME_OK: return "ok";
    case T64H_FRAME_BAD_ARGUMENT: return "bad-argument";
    case T64H_FRAME_BAD_ENCODING: return "bad-encoding";
    case T64H_FRAME_BAD_GEOMETRY: return "bad-geometry";
    case T64H_FRAME_TOO_LARGE: return "too-large";
    case T64H_FRAME_SHORT_SOURCE: return "short-source";
    case T64H_FRAME_SHORT_DESTINATION: return "short-destination";
    case T64H_FRAME_IO_ERROR: return "io-error";
    default: return "unknown";
  }
}

t64h_frame_status t64h_frame_copy(const t64_video_packet_info *info, const uint8_t *packet,
                                  size_t packet_length, uint8_t *dest, size_t dest_capacity,
                                  size_t dest_pitch) {
  size_t width;
  size_t height;
  size_t stride;
  size_t row_bytes;
  size_t y;

  if (info == NULL || packet == NULL || dest == NULL) {
    return T64H_FRAME_BAD_ARGUMENT;
  }
  if (info->output_encoding != T64_VIDEO_ENCODING_RGBA8) {
    return T64H_FRAME_BAD_ENCODING;
  }
  if (info->width == 0u || info->height == 0u) {
    return T64H_FRAME_BAD_GEOMETRY;
  }
  if (info->width > T64H_FRAME_MAX_WIDTH || info->height > T64H_FRAME_MAX_HEIGHT) {
    return T64H_FRAME_TOO_LARGE;
  }
  width = (size_t)info->width;
  height = (size_t)info->height;
  stride = (size_t)info->stride_bytes;
  row_bytes = width * T64H_FRAME_BYTES_PER_PIXEL;
  if (stride < row_bytes || dest_pitch < row_bytes) {
    return T64H_FRAME_BAD_GEOMETRY;
  }
  /* The last row needs only its pixel bytes, not the stride padding after it. */
  if (packet_length < stride * (height - 1u) + row_bytes) {
    return T64H_FRAME_SHORT_SOURCE;
  }
  if (dest_capacity < dest_pitch * (height - 1u) + row_bytes) {
    return T64H_FRAME_SHORT_DESTINATION;
  }
  for (y = 0u; y < height; y++) {
    (void)memcpy(dest + y * dest_pitch, packet + y * stride, row_bytes);
  }
  return T64H_FRAME_OK;
}

void t64h_swap_s16be(const uint8_t *bytes, size_t sample_count, int16_t *samples) {
  size_t i;

  for (i = 0u; i < sample_count; i++) {
    const uint16_t unsigned_value = (uint16_t)(((uint16_t)bytes[2u * i] << 8) |
                                               (uint16_t)bytes[2u * i + 1u]);

    if (unsigned_value >= UINT16_C(0x8000)) {
      samples[i] = (int16_t)(-(int32_t)(UINT32_C(0x10000) - (uint32_t)unsigned_value));
    } else {
      samples[i] = (int16_t)unsigned_value;
    }
  }
}

t64h_frame_status t64h_frame_write_ppm(const char *path, const uint8_t *rgba, uint32_t width,
                                       uint32_t height) {
  char target[T64H_FRAME_PPM_PATH_MAX];
  char temporary[T64H_FRAME_PPM_PATH_MAX + 8u];
  char header[T64H_FRAME_PPM_HEADER_MAX];
  uint8_t rgb[T64H_FRAME_MAX_WIDTH * 3u];
  const size_t length = path != NULL ? strlen(path) : 0u;
  const size_t row_bytes = (size_t)width * 3u;
  const size_t source_pitch = (size_t)width * T64H_FRAME_BYTES_PER_PIXEL;
  int header_length;
  int failed = 0;
  size_t y;
  size_t x;
  mode_t previous_mask;
  FILE *file;

  if (path == NULL || path[0] == '\0' || rgba == NULL) {
    return T64H_FRAME_BAD_ARGUMENT;
  }
  if (width == 0u || height == 0u) {
    return T64H_FRAME_BAD_GEOMETRY;
  }
  if (width > T64H_FRAME_MAX_WIDTH || height > T64H_FRAME_MAX_HEIGHT) {
    return T64H_FRAME_TOO_LARGE;
  }
  if (length + 5u > sizeof temporary) {
    return T64H_FRAME_IO_ERROR;
  }
  (void)memcpy(target, path, length + 1u);
  (void)snprintf(temporary, sizeof temporary, "%s.tmp", target);
  header_length = snprintf(header, sizeof header, "P6\n%u %u\n255\n", (unsigned)width,
                           (unsigned)height);
  if (header_length < 0 || (size_t)header_length >= sizeof header) {
    return T64H_FRAME_IO_ERROR;
  }
  previous_mask = umask(077);
  file = fopen(temporary, "wb");
  if (file == NULL) {
    (void)umask(previous_mask);
    return T64H_FRAME_IO_ERROR;
  }
  if (fwrite(header, 1u, (size_t)header_length, file) != (size_t)header_length) {
    failed = 1;
  }
  for (y = 0u; y < height && !failed; y++) {
    const uint8_t *row = rgba + y * source_pitch;

    for (x = 0u; x < width; x++) {
      rgb[x * 3u] = row[x * T64H_FRAME_BYTES_PER_PIXEL];
      rgb[x * 3u + 1u] = row[x * T64H_FRAME_BYTES_PER_PIXEL + 1u];
      rgb[x * 3u + 2u] = row[x * T64H_FRAME_BYTES_PER_PIXEL + 2u];
    }
    if (fwrite(rgb, 1u, row_bytes, file) != row_bytes) {
      failed = 1;
    }
  }
  if (fclose(file) != 0) {
    failed = 1;
  }
  if (failed || chmod(temporary, S_IRUSR | S_IWUSR) != 0 || rename(temporary, target) != 0) {
    (void)remove(temporary);
    (void)umask(previous_mask);
    return T64H_FRAME_IO_ERROR;
  }
  (void)umask(previous_mask);
  return T64H_FRAME_OK;
}
