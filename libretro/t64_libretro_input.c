/*
 * The RetroPad input seam of the Tendies64 libretro module (Phase 26, plan
 * 26-02, LINP-01). See t64_libretro_input.h for the table and the hook contract.
 */
#include "t64_libretro_input.h"

#include <stddef.h>
#include <string.h>

#include <tendies64/t64_machine.h>

#include "libretro.h"
#include "t64_libretro.h"

/*
 * The one RetroPad-to-raw table (SDL parity). A row of 0 sets no raw bit; the
 * L2 row is handled separately because it fills the digital trigger, not a bit.
 * Y, X, SELECT, R2, L3 and R3 have no row and set nothing.
 */
typedef struct {
  unsigned id;      /* RETRO_DEVICE_ID_JOYPAD_* */
  uint32_t raw_bit; /* T64H_RAW_* */
} retropad_row;

static const retropad_row retropad_table[] = {
    {RETRO_DEVICE_ID_JOYPAD_B, T64H_RAW_A},
    {RETRO_DEVICE_ID_JOYPAD_A, T64H_RAW_B},
    {RETRO_DEVICE_ID_JOYPAD_START, T64H_RAW_START},
    {RETRO_DEVICE_ID_JOYPAD_UP, T64H_RAW_DPAD_UP},
    {RETRO_DEVICE_ID_JOYPAD_DOWN, T64H_RAW_DPAD_DOWN},
    {RETRO_DEVICE_ID_JOYPAD_LEFT, T64H_RAW_DPAD_LEFT},
    {RETRO_DEVICE_ID_JOYPAD_RIGHT, T64H_RAW_DPAD_RIGHT},
    {RETRO_DEVICE_ID_JOYPAD_L, T64H_RAW_LEFT_SHOULDER},
    {RETRO_DEVICE_ID_JOYPAD_R, T64H_RAW_RIGHT_SHOULDER},
};

t64h_pad t64l_retropad_to_raw(const uint16_t buttons[16],
                              const int16_t analog[T64L_ANALOG_COUNT],
                              t64h_raw_pad *out) {
  t64h_raw_pad raw;
  t64h_pad neutral = {0u, 0, 0};
  size_t i;

  if (out == NULL) {
    return neutral;
  }
  (void)memset(&raw, 0, sizeof raw);
  raw.present = 1;
  if (buttons != NULL) {
    for (i = 0u; i < sizeof retropad_table / sizeof retropad_table[0]; i++) {
      if (buttons[retropad_table[i].id] != 0u) {
        raw.buttons |= retropad_table[i].raw_bit;
      }
    }
    /* L2 is the digital Z: full travel or nothing, never an analog mix. */
    if (buttons[RETRO_DEVICE_ID_JOYPAD_L2] != 0u) {
      raw.left_trigger = 32767;
    }
  }
  if (analog != NULL) {
    raw.left_x = analog[T64L_ANALOG_LEFT_X];
    raw.left_y = analog[T64L_ANALOG_LEFT_Y];
    raw.right_x = analog[T64L_ANALOG_RIGHT_X];
    raw.right_y = analog[T64L_ANALOG_RIGHT_Y];
  }
  *out = raw;
  return t64h_map_pad(out);
}

int t64l_input_hook(void *context, t64_machine *machine, uint64_t guest_tick,
                    uint64_t *bound) {
  t64l_shell *shell = (t64l_shell *)context;
  t64_status status;

  /* Never raise or lower the pump's bound: this hook queues the whole sampled
   * triple at once, so a retry never needs to hold the guest back. */
  (void)bound;
  if (shell == NULL || machine == NULL) {
    return 1;
  }
  if (shell->pending_input.buttons == shell->queued_input.buttons &&
      shell->pending_input.x == shell->queued_input.x &&
      shell->pending_input.y == shell->queued_input.y) {
    return 0;
  }
  status = t64_machine_queue_input(machine, guest_tick, 0u,
                                   shell->pending_input.buttons,
                                   (int32_t)shell->pending_input.x,
                                   (int32_t)shell->pending_input.y);
  if (status == T64_STATUS_OK) {
    shell->queued_input = shell->pending_input;
    shell->input_events++;
    return 0;
  }
  /* A full queue is not an error: the queued triple stays stale, so the next
   * call retries and restamps at the newer guest tick. */
  return status == T64_STATUS_QUEUE_FULL ? 0 : 1;
}
