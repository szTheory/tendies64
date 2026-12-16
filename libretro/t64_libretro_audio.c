/*
 * The audio sink of the Tendies64 libretro module (Phase 26, plan 26-01, LAUD-01).
 * See t64_libretro_audio.h for the contract.
 */
#include "t64_libretro_audio.h"

#include <string.h>

#include "t64h_frames.h"

const char *t64l_audio_status_name(t64l_audio_status status) {
  switch (status) {
    case T64L_AUDIO_OK:
      return "ok";
    case T64L_AUDIO_BAD_ARGUMENT:
      return "bad-argument";
    case T64L_AUDIO_BAD_ENCODING:
      return "bad-encoding";
    case T64L_AUDIO_BAD_RATE:
      return "bad-rate";
    case T64L_AUDIO_BAD_GEOMETRY:
      return "bad-geometry";
    case T64L_AUDIO_OVERFLOW:
      return "overflow";
    default:
      return "unknown";
  }
}

void t64l_audio_reset(t64l_audio_state *state) {
  if (state == NULL) {
    return;
  }
  state->staged_frames = 0u;
  state->emitted_frames = 0u;
  state->shortfall = 0u;
  state->drops = 0u;
  state->last_batch_frames = 0u;
  state->step_num = 0u;
  state->step_den = 0u;
  state->phase = 0u;
  state->rational_num = 0u;
  state->rational_den = 0u;
  state->have_rational = false;
}

t64l_audio_status t64l_audio_accept(t64l_audio_state *state,
                                    const t64_audio_packet_info *info,
                                    const uint8_t *bytes, size_t length) {
  size_t frames;
  bool identity;

  if (state == NULL || info == NULL || bytes == NULL ||
      state->staging == NULL || state->capacity_frames == 0u) {
    return T64L_AUDIO_BAD_ARGUMENT;
  }
  if (info->encoding != T64_AUDIO_ENCODING_S16BE) {
    return T64L_AUDIO_BAD_ENCODING;
  }
  if (info->rate_denominator == 0u) {
    return T64L_AUDIO_BAD_RATE;
  }
  if (info->channels != 2u || info->bits_per_sample != 16u) {
    return T64L_AUDIO_BAD_GEOMETRY;
  }
  if (info->byte_length % 4u != 0u ||
      (uint64_t)info->frame_count != info->byte_length / 4u) {
    return T64L_AUDIO_BAD_GEOMETRY;
  }
  if ((uint64_t)length < info->byte_length) {
    return T64L_AUDIO_BAD_GEOMETRY;
  }
  frames = (size_t)(info->byte_length / 4u);

  /* The nominal rational takes the identity fast path: the swapped samples are
   * staged unchanged, and any carried phase from a previous rational is reset. */
  identity = false;
  if (info->rate_numerator <= UINT64_MAX / T64L_NOMINAL_RATE_DEN &&
      info->rate_denominator <= UINT64_MAX / T64L_NOMINAL_RATE_NUM) {
    identity = (info->rate_numerator * T64L_NOMINAL_RATE_DEN ==
                T64L_NOMINAL_RATE_NUM * info->rate_denominator);
  }
  if (!identity) {
    /* Task 2 adds the deterministic resample; until then a differing rational is
     * refused and counted. */
    state->drops++;
    return T64L_AUDIO_BAD_RATE;
  }
  if (frames > state->capacity_frames - state->staged_frames) {
    state->drops++;
    return T64L_AUDIO_OVERFLOW;
  }
  t64h_swap_s16be(bytes, frames * 2u,
                  state->staging + state->staged_frames * 2u);
  state->staged_frames += frames;
  state->phase = 0u;
  state->step_num = 0u;
  state->step_den = 0u;
  state->have_rational = false;
  return T64L_AUDIO_OK;
}

void t64l_audio_emit(t64l_audio_state *state, retro_audio_sample_batch_t cb,
                     uint64_t run) {
  (void)run;
  if (state == NULL) {
    return;
  }
  if (cb == NULL || state->staged_frames == 0u) {
    state->staged_frames = 0u;
    return;
  }
  (void)cb(state->staging, state->staged_frames);
  state->last_batch_frames = (uint64_t)state->staged_frames;
  state->emitted_frames += (uint64_t)state->staged_frames;
  state->staged_frames = 0u;
}
