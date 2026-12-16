/*
 * The private shell contract of the Tendies64 libretro module (Phase 25, plan 25-01).
 *
 * Pure C99 on the installed package: the module and its tests include only
 * <tendies64/t64_machine.h>, C99 standard headers, the vendored "libretro.h" and
 * quoted headers under libretro/ (scripts/check-libretro-includes.sh guards it).
 * The module reads no clock, opens no window, starts no thread and writes no file
 * (guardrail G10): the frontend owns pacing and presentation.
 *
 * The T64L_/t64l_ prefix keeps this seam distinguishable from the host's
 * T64H_/t64h_ helpers.
 */
#ifndef T64L_LIBRETRO_H
#define T64L_LIBRETRO_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <tendies64/t64_machine.h>

/* The status of one module operation. */
typedef enum {
  T64L_OK = 0,        /* the operation completed */
  T64L_BAD_ARGUMENT,  /* a NULL or unusable argument */
  T64L_BAD_STATE,     /* not valid in the current lifecycle state */
  T64L_TERMINAL,      /* the guest reached a terminal stop */
  T64L_API_ERROR      /* a core call answered a status the module cannot map */
} t64l_status;

/* The stable lowercase-hyphenated name of a status, for logs. */
const char *t64l_status_name(t64l_status status);

/*
 * Hidden test accessors (Phase 25, plan 25-03). They are compiled with hidden
 * visibility and are not part of the libretro ABI; the fake frontend uses them
 * to assert the reset and controller state without widening the 25 exports.
 */
uint64_t t64l_test_run_index(void);
uint64_t t64l_test_tick(void);
unsigned t64l_test_controller_device(void);
const char *t64l_test_profile_id(void);

/* Module buffer and timing constants (Phase 25). The video buffer is 320 x 240 x 4
 * bytes, allocated once and reused; the tick target is the exact guest rational. */
#define T64L_VIDEO_BUFFER_BYTES 307200u
#define T64L_AUDIO_BUFFER_BYTES 262144u
#define T64L_TEXT_BUFFER_BYTES 4096u
#define T64L_MAX_WIDTH 320u
#define T64L_MAX_HEIGHT 240u
#define T64L_TICK_NS UINT64_C(16)
#define T64L_FIELD_TICKS_NUM UINT64_C(746484375000)
#define T64L_FIELD_TICKS_DEN UINT64_C(715909)
#define T64L_FPS_NUM 2863636.0
#define T64L_FPS_DEN 47775.0

#endif /* T64L_LIBRETRO_H */
