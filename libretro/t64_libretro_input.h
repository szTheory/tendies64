/*
 * The RetroPad input seam of the Tendies64 libretro module (Phase 26, plan
 * 26-02, LINP-01).
 *
 * The module reads the frontend's RetroPad state and turns it into a raw pad in
 * the shared host vocabulary; the one pure table in host/pump/t64h_input.c then
 * produces the logical 16-bit button mask and the two signed axes. This unit
 * never re-derives Z, the C buttons or the axes: all scaling stays in
 * t64h_map_axis.
 *
 * Pure C99 on the installed package and host/pump: only C99 standard headers,
 * <tendies64/t64_machine.h>, "libretro.h" and quoted host/pump headers
 * (scripts/check-libretro-includes.sh guards it). Nothing here reads a clock,
 * opens a window, starts a thread or writes a file.
 */
#ifndef T64L_LIBRETRO_INPUT_H
#define T64L_LIBRETRO_INPUT_H

#include <stdint.h>

#include <tendies64/t64_machine.h>

#include "t64h_input.h"

/* The four analog values the frontend is queried for on every run. */
#define T64L_ANALOG_LEFT_X 0u
#define T64L_ANALOG_LEFT_Y 1u
#define T64L_ANALOG_RIGHT_X 2u
#define T64L_ANALOG_RIGHT_Y 3u
#define T64L_ANALOG_COUNT 4u

/* The one change-only comparison unit: the logical mask and the two axes. */
typedef struct {
  uint16_t buttons;
  int8_t x;
  int8_t y;
} t64l_input_triple;

/*
 * The shipped RetroPad descriptor count: the ten mapped digital rows (B, A,
 * START, UP, DOWN, LEFT, RIGHT, L, R and L2) plus the four analog rows (left
 * X/Y and right X/Y). CONTEXT's "13 mapped IDs" does not decompose from the
 * stated table; the enumerated table is the contract and this constant is
 * asserted against the array emitted to the frontend.
 */
#define T64L_INPUT_DESCRIPTOR_COUNT 14u

/*
 * Translate one sampled RetroPad state into the raw pad vocabulary. buttons is
 * the 16-entry digital array (RETRO_DEVICE_ID_JOYPAD_* indexes); analog is the
 * four raw int16 values at the T64L_ANALOG_* indexes. out is filled (its
 * present flag is 1) and the mapped pad is returned. A NULL out yields the
 * neutral pad.
 *
 * The table (SDL parity, the owner-validated Xbox layout):
 *   B(0)   -> T64H_RAW_A, A(8) -> T64H_RAW_B (face buttons invert by position)
 *   START(3) -> START; UP/DOWN/LEFT/RIGHT(4-7) -> D-pad bits
 *   L(10)/R(11) -> shoulder bits; L2(12) -> left_trigger 32767/0 (digital Z)
 *   left analog -> left_x/left_y; right analog -> right_x/right_y, raw int16
 *   Y, X, SELECT, R2, L3 and R3 set nothing
 */
t64h_pad t64l_retropad_to_raw(const uint16_t buttons[16],
                              const int16_t analog[T64L_ANALOG_COUNT],
                              t64h_raw_pad *out);

/*
 * The pump input hook (t64h_input_fn). The pending triple is sampled once per
 * retro_run; this hook queues it at the guest tick only when it differs from
 * the last queued triple, so a held pad queues nothing across many advances. A
 * QUEUE_FULL answer leaves the queued triple stale so the next call retries at
 * the newer tick (a deferred input costs at most one frontend frame of
 * latency). Any other status ends the step as an input error. The hook never
 * writes *bound.
 */
int t64l_input_hook(void *context, t64_machine *machine, uint64_t guest_tick,
                    uint64_t *bound);

#endif /* T64L_LIBRETRO_INPUT_H */
