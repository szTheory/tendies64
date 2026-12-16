/*
 * The audio sink of the Tendies64 libretro module (Phase 26, plan 26-01, LAUD-01).
 *
 * The sink stages native-endian interleaved stereo S16 frames drained by the pump;
 * the frontend batch callback is called once at the end of a non-terminal
 * retro_run, never from the sink. The declared rate is the exact authored-guest
 * rational 48,681,812 / 1,104 = 44,095.8442 Hz, fixed for the load.
 *
 * Pure C99 on the installed package and host/pump: only C99 standard headers,
 * <tendies64/t64_machine.h>, "libretro.h" and quoted host/pump headers
 * (scripts/check-libretro-includes.sh guards it). Nothing here reads a clock,
 * opens a window, starts a thread or writes a file.
 */
#ifndef T64L_LIBRETRO_AUDIO_H
#define T64L_LIBRETRO_AUDIO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <tendies64/t64_machine.h>

#include "libretro.h"

/* The exact authored-guest audio rational: DACRATE 1103 gives 48,681,812/1,104. */
#define T64L_NOMINAL_RATE_NUM UINT64_C(48681812)
#define T64L_NOMINAL_RATE_DEN UINT64_C(1104)

/* Staging holds two full 262,136-byte packets plus one 736-frame call: 527,216. */
#define T64L_AUDIO_STAGING_BYTES (2u * 262136u + 4u * 736u)

/* The staging capacity in interleaved stereo frames (4 bytes per frame). */
#define T64L_AUDIO_STAGING_CAPACITY_FRAMES (T64L_AUDIO_STAGING_BYTES / 4u)

/* The result of one packet acceptance or one emit. */
typedef enum {
  T64L_AUDIO_OK = 0,       /* the packet was staged or the emit completed */
  T64L_AUDIO_BAD_ARGUMENT, /* a NULL or unusable argument */
  T64L_AUDIO_BAD_ENCODING, /* not T64_AUDIO_ENCODING_S16BE */
  T64L_AUDIO_BAD_RATE,     /* a zero or unrepresentable packet rational */
  T64L_AUDIO_BAD_GEOMETRY, /* channels, bits, length or frame_count disagree */
  T64L_AUDIO_OVERFLOW      /* the packet would exceed the staging capacity */
} t64l_audio_status;

/* The stable lowercase-hyphenated name of a status, for logs. */
const char *t64l_audio_status_name(t64l_audio_status status);

/*
 * The per-load audio state. staging points at T64L_AUDIO_STAGING_BYTES bytes of
 * int16_t (capacity_frames interleaved stereo pairs); the caller owns it. The
 * counters are hidden observables for the tests and the lane receipt:
 * emitted_frames is the cumulative frames handed to the frontend, shortfall the
 * frames zero-filled because staging was below the cumulative target, drops the
 * packets refused (bad geometry or overflow) and last_batch_frames the frames of
 * the most recent batch call.
 *
 * The resampler carry is a fractional source position kept across packets of one
 * rational and reset when the rational changes: step_num/step_den is the source
 * frames advanced per output frame, and phase is the carried numerator in
 * [0, step_den). It is deterministic and carries no fidelity claim.
 */
typedef struct {
  int16_t *staging;
  size_t capacity_frames;
  size_t staged_frames;
  uint64_t emitted_frames;
  uint64_t shortfall;
  uint64_t drops;
  uint64_t last_batch_frames;
  uint64_t step_num;
  uint64_t step_den;
  uint64_t phase;
  uint64_t rational_num;
  uint64_t rational_den;
  bool have_rational;
} t64l_audio_state;

/* Zero the staging cursors and counters; the staging pointer and capacity stay. */
void t64l_audio_reset(t64l_audio_state *state);

/* Accept one drained S16BE stereo packet. Every validation precedes the first
 * staging write. The nominal rational swaps straight into staging; a differing
 * rational is linear-interpolated with the carried phase; an overflow drops the
 * packet and increments drops. */
t64l_audio_status t64l_audio_accept(t64l_audio_state *state,
                                    const t64_audio_packet_info *info,
                                    const uint8_t *bytes, size_t length);

/* The cumulative frames the run n must have emitted:
 * floor(n * 270725 / 368), computed with a quotient/remainder split so a large n
 * does not overflow. Saturates at UINT64_MAX only for an unrepresentable n. */
uint64_t t64l_audio_target(uint64_t n);

/* Emit the run's frames through the frontend batch callback and advance the
 * staging carry. A NULL callback consumes the staged frames without a call. */
void t64l_audio_emit(t64l_audio_state *state, retro_audio_sample_batch_t cb,
                     uint64_t run);

#endif /* T64L_LIBRETRO_AUDIO_H */
