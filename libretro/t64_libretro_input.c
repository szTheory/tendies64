/*
 * The RetroPad input seam of the Tendies64 libretro module (Phase 26, plan
 * 26-02, LINP-01). See t64_libretro_input.h for the table and the hook contract.
 *
 * RED stub for the failing libretro.input.table and libretro.input.queue cases:
 * the pure translation and the change-only hook are not implemented yet.
 */
#include "t64_libretro_input.h"

#include <stddef.h>
#include <string.h>

#include "libretro.h"
#include "t64_libretro.h"

t64h_pad t64l_retropad_to_raw(const uint16_t buttons[16],
                              const int16_t analog[T64L_ANALOG_COUNT],
                              t64h_raw_pad *out) {
  t64h_pad pad;

  (void)buttons;
  (void)analog;
  pad.buttons = 0u;
  pad.x = 0;
  pad.y = 0;
  if (out != NULL) {
    (void)memset(out, 0, sizeof *out);
    out->present = 1;
  }
  return pad;
}

int t64l_input_hook(void *context, t64_machine *machine, uint64_t guest_tick,
                    uint64_t *bound) {
  (void)context;
  (void)machine;
  (void)guest_tick;
  (void)bound;
  return 0;
}
