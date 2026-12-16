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
  (void)state;
  (void)info;
  (void)bytes;
  (void)length;
  return T64L_AUDIO_BAD_ARGUMENT;
}

void t64l_audio_emit(t64l_audio_state *state, retro_audio_sample_batch_t cb,
                     uint64_t run) {
  (void)state;
  (void)cb;
  (void)run;
}
