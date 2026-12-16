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

/* Greatest common divisor for the resample step reduction. */
static uint64_t audio_gcd(uint64_t a, uint64_t b) {
  while (b != 0u) {
    const uint64_t remainder = a % b;

    a = b;
    b = remainder;
  }
  return a == 0u ? 1u : a;
}

/* Read one big-endian signed 16-bit sample. */
static int16_t audio_read_s16be(const uint8_t *bytes) {
  const uint16_t unsigned_value =
      (uint16_t)(((uint16_t)bytes[0] << 8) | (uint16_t)bytes[1]);

  if (unsigned_value >= UINT16_C(0x8000)) {
    return (int16_t)(-(int32_t)(UINT32_C(0x10000) - (uint32_t)unsigned_value));
  }
  return (int16_t)unsigned_value;
}

/* Linear interpolation a + (b - a) * num / den, truncated; den > 0. It carries
 * no fidelity claim. */
static int16_t audio_lerp(int16_t a, int16_t b, uint64_t num, uint64_t den) {
  const int64_t delta = (int64_t)b - (int64_t)a;
  const int64_t scaled = (delta * (int64_t)num) / (int64_t)den;

  return (int16_t)((int64_t)a + scaled);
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
    uint64_t step_num;
    uint64_t step_den;

    /* step = step_num/step_den source frames advanced per output frame, where
     * P = numerator * nominal_den and Q = denominator * nominal_num; the output
     * rate is input_rate / nominal_rate = P/Q. */
    if (info->rate_numerator == 0u ||
        info->rate_numerator > UINT64_MAX / T64L_NOMINAL_RATE_DEN ||
        info->rate_denominator > UINT64_MAX / T64L_NOMINAL_RATE_NUM) {
      state->drops++;
      return T64L_AUDIO_BAD_RATE;
    }
    step_den = info->rate_numerator * T64L_NOMINAL_RATE_DEN;
    step_num = info->rate_denominator * T64L_NOMINAL_RATE_NUM;
    {
      const uint64_t divisor = audio_gcd(step_num, step_den);

      step_num /= divisor;
      step_den /= divisor;
    }
    if (step_den == 0u || step_den > (UINT64_C(1) << 40)) {
      state->drops++;
      return T64L_AUDIO_BAD_RATE;
    }

    /* Reset the carried phase whenever the packet rational changes. */
    if (!state->have_rational ||
        state->rational_num != info->rate_numerator ||
        state->rational_den != info->rate_denominator) {
      state->phase = 0u;
      state->rational_num = info->rate_numerator;
      state->rational_den = info->rate_denominator;
      state->have_rational = true;
    }
    state->step_num = step_num;
    state->step_den = step_den;

    /* Bound the output frames and enforce the capacity before any write. */
    {
      bool over = false;
      uint64_t out_bound = 0u;

      if (frames != 0u && step_den > UINT64_MAX / (uint64_t)frames) {
        over = true;
      } else {
        const uint64_t product = (uint64_t)frames * step_den;

        out_bound = product / step_num + 1u;
      }
      if (over || out_bound >
                      (uint64_t)(state->capacity_frames - state->staged_frames)) {
        state->drops++;
        return T64L_AUDIO_OVERFLOW;
      }
    }

    {
      const uint64_t in_frames = (uint64_t)frames;
      uint64_t phase = state->phase;
      uint64_t src = 0u;
      size_t out = state->staged_frames;

      while (src < in_frames) {
        const uint64_t next = src + 1u < in_frames ? src + 1u : src;
        const int16_t left0 = audio_read_s16be(bytes + (size_t)src * 4u);
        const int16_t right0 = audio_read_s16be(bytes + (size_t)src * 4u + 2u);
        const int16_t left1 = audio_read_s16be(bytes + (size_t)next * 4u);
        const int16_t right1 = audio_read_s16be(bytes + (size_t)next * 4u + 2u);

        state->staging[out * 2u] = audio_lerp(left0, left1, phase, step_den);
        state->staging[out * 2u + 1u] = audio_lerp(right0, right1, phase, step_den);
        out++;
        phase += step_num;
        src += phase / step_den;
        phase %= step_den;
      }
      state->staged_frames = out;
      state->phase = phase;
    }
    return T64L_AUDIO_OK;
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

uint64_t t64l_audio_target(uint64_t n) {
  const uint64_t numerator = UINT64_C(270725);
  const uint64_t denominator = UINT64_C(368);
  uint64_t whole_count;
  uint64_t remainder;
  uint64_t part;
  uint64_t saturated_max;

  if (n == 0u) {
    return 0u;
  }
  whole_count = n / denominator;
  remainder = n % denominator;
  /* floor(n * numerator / denominator) = whole_count * numerator + remainder part. */
  saturated_max = (UINT64_MAX - numerator) / numerator;
  if (whole_count > saturated_max) {
    return UINT64_MAX;
  }
  part = remainder * numerator; /* remainder < 368: no overflow */
  return whole_count * numerator + part / denominator;
}

void t64l_audio_emit(t64l_audio_state *state, retro_audio_sample_batch_t cb,
                     uint64_t run) {
  uint64_t target;
  uint64_t delta;

  if (state == NULL || state->staging == NULL) {
    return;
  }
  if (cb == NULL) {
    /* No frontend: consume the staged frames without a call. */
    state->staged_frames = 0u;
    return;
  }
  target = t64l_audio_target(run);
  if (target == UINT64_MAX || target <= state->emitted_frames) {
    return;
  }
  delta = target - state->emitted_frames;
  if (delta > (uint64_t)state->capacity_frames) {
    /* Cannot happen at the 735/736 steady state; drop rather than overrun. */
    state->staged_frames = 0u;
    state->emitted_frames = target;
    return;
  }
  if ((uint64_t)state->staged_frames < delta) {
    /* Zero-fill the starved target and count the shortfall. */
    const size_t missing = (size_t)delta - state->staged_frames;

    (void)memset(state->staging + state->staged_frames * 2u, 0,
                 missing * 2u * sizeof(int16_t));
    state->shortfall += (uint64_t)missing;
    state->staged_frames += missing;
  }
  (void)cb(state->staging, (size_t)delta);
  state->last_batch_frames = delta;
  if ((uint64_t)state->staged_frames > delta) {
    /* Keep the un-emitted frames as the carry for later runs. */
    const size_t remaining = state->staged_frames - (size_t)delta;

    (void)memmove(state->staging, state->staging + (size_t)delta * 2u,
                  remaining * 2u * sizeof(int16_t));
    state->staged_frames = remaining;
  } else {
    state->staged_frames = 0u;
  }
  state->emitted_frames = target;
}
