/*
 * The private shell contract of the Tendies64 libretro module (Phase 25, plans
 * 25-01 and 25-03).
 *
 * Pure C99 on the installed package: the module and its tests include only
 * <tendies64/t64_machine.h>, C99 standard headers, the vendored "libretro.h" and
 * quoted headers under libretro/ or host/pump/ (scripts/check-libretro-includes.sh
 * guards it). The module reads no clock, opens no window, starts no thread and
 * writes no file (guardrail G10): the frontend owns pacing and presentation. The
 * pump is driven by the module's own deterministic clock, whose value is the
 * current field target, so no host time enters.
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

#include "libretro.h"
#include "t64_libretro_audio.h"
#include "t64_libretro_input.h"
#include "t64_libretro_save.h"
#include "t64_libretro_video.h"
#include "t64h_pump.h"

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

/* Module buffer and timing constants (Phase 25). The video buffer is 320 x 240 x 4
 * bytes, allocated once and reused; the tick target is the exact guest rational. */
#define T64L_VIDEO_BUFFER_BYTES 307200u
#define T64L_AUDIO_BUFFER_BYTES 262144u
#define T64L_TEXT_BUFFER_BYTES 4096u
#define T64L_MAX_WIDTH 320u
#define T64L_MAX_HEIGHT 240u
#define T64L_FIELD_TICKS_ONE UINT64_C(1042709)
#define T64L_FPS_NUM 2863636.0
#define T64L_FPS_DEN 47775.0

/* The module's deterministic clock: no host time enters, the value is the ns
 * equivalent of the field target the next run must reach. */
typedef struct {
  uint64_t now_ns;
} t64l_clock;

/*
 * A hidden, non-ABI observer of every drained raw RGBA8 packet. The headless
 * determinism case hashes the raw bytes before the conversion overwrites the
 * retained frame; the compare case checks the first packet against the committed
 * SDL capture. Never called by a frontend.
 */
typedef void (*t64l_raw_video_fn)(void *context, const t64_video_packet_info *info,
                                  const uint8_t *bytes, size_t length);

/*
 * A hidden, non-ABI observer of every drained raw audio packet, called before the
 * staging/resample path sees it (Phase 27, plan 27-01). The headless identity case
 * hashes the exact pre-resample S16BE bytes; never called by a frontend.
 */
typedef void (*t64l_raw_audio_fn)(void *context, const t64_audio_packet_info *info,
                                  const uint8_t *bytes, size_t length);

/* One static shell instance. Setters store the frontend callbacks and never call
 * back; the environment capability cache is per-process, the load state is
 * per-game. The init buffers survive a reload and are freed only by deinit. */
typedef struct {
  /* The six frontend callbacks (setters store only). */
  retro_environment_t environment;
  retro_video_refresh_t video_refresh;
  retro_audio_sample_t audio_sample;
  retro_audio_sample_batch_t audio_sample_batch;
  retro_input_poll_t input_poll;
  retro_input_state_t input_state;

  /* Cached environment capabilities (queried once per retro_init). */
  bool can_dupe;
  bool pixel_format_ok;
  bool video_enabled;
  bool have_log;
  retro_log_printf_t log;
  const char *system_directory;
  const char *save_directory;

  /* Buffers allocated once by retro_init and kept across reloads. */
  bool initialized;
  uint8_t *video_buffer;   /* the pump's raw RGBA8 packet scratch */
  uint8_t *frame_buffer;   /* the XRGB8888 destination, one 320 x 240 frame */
  uint8_t *audio_buffer;
  uint8_t *text_buffer;

  /* The loaded game and its run state. */
  t64_machine *machine;
  char profile_id[T64_PROFILE_TEXT_CAPACITY];
  bool loaded;
  bool terminal;
  bool have_pump;
  unsigned controller_device;
  uint64_t run_index;
  uint64_t tick;
  uint32_t last_stop_reason;
  t64l_video_sink_state video_state;
  t64l_audio_state audio_state;
  /* The input triple sampled once per run and the triple last queued through the
   * pump hook; input_events counts successful queue calls. */
  t64l_input_triple pending_input;
  t64l_input_triple queued_input;
  uint64_t input_events;
  t64l_clock clock;
  t64h_pump pump;

  /* The save shadow: a stable host-owned buffer, sized from
   * t64_machine_save_info at load, imported at the top of run 0 and exported
   * after every run. Freed only by core_unload. */
  t64l_save_state save_state;

  /* The last save import result, for the one sanitized summary line at
   * unload/deinit: 0 none, 1 imported, 2 refused. */
  uint32_t save_import_state;

  /* A hidden, non-ABI observer of every drained raw packet, for the headless
   * determinism and SDL-capture comparison cases. */
  t64l_raw_video_fn raw_video_sink;
  void *raw_video_sink_context;
  /* A hidden, non-ABI observer of every drained raw audio packet, called before
   * the staging/resample path. */
  t64l_raw_audio_fn raw_audio_sink;
  void *raw_audio_sink_context;
} t64l_shell;

/*
 * Hidden test accessors (Phase 25, plan 25-03). They are compiled with hidden
 * visibility and are not part of the libretro ABI; the fake frontend uses them
 * to assert the environment cache, reset and controller state without widening
 * the 25 exports.
 */
bool t64l_test_environment(unsigned cmd, void *data);
bool t64l_test_video_enabled(void);
uint64_t t64l_test_run_index(void);
uint64_t t64l_test_tick(void);
unsigned t64l_test_controller_device(void);
const char *t64l_test_profile_id(void);
bool t64l_test_loaded(void);
uint64_t t64l_test_drops(void);
uint32_t t64l_test_last_stop_reason(void);
bool t64l_test_terminal(void);
bool t64l_test_digest(uint8_t out[T64_DIGEST_SIZE]);
void t64l_test_set_terminal(bool terminal);
void t64l_test_set_raw_video_sink(t64l_raw_video_fn sink, void *context);
/* Phase 27: install the hidden raw-audio observer (called at the top of the audio
 * sink, before t64l_audio_accept). Not part of the libretro ABI. */
void t64l_test_set_raw_audio_sink(t64l_raw_audio_fn sink, void *context);

/* Phase 26 hidden audio observables: the cumulative frames emitted, the frames
 * zero-filled as shortfall, the refused-packet drops and the last batch size. */
uint64_t t64l_test_audio_emitted(void);
uint64_t t64l_test_audio_shortfall(void);
uint64_t t64l_test_audio_drops(void);
uint64_t t64l_test_audio_last_batch_frames(void);

/* Phase 26 hidden input observables: the successful queue calls, the last
 * queued triple and the loaded machine (so a case can fill the event queue to
 * force T64_STATUS_QUEUE_FULL). */
uint64_t t64l_test_input_events(void);
void t64l_test_last_input_triple(uint16_t *buttons, int8_t *x, int8_t *y);
t64_machine *t64l_test_machine(void);
/* Sample the scripted frontend pad once and call the pump hook once, without the
 * pump loop, so a case can observe the QUEUE_FULL stale-triple state. */
void t64l_test_sample_input(void);
int t64l_test_input_hook_once(uint64_t guest_tick, uint64_t *bound);

/* Phase 26 hidden save observables: the shadow pointer, its profile size and
 * kind, the successful import count and the machine write generation. */
uint8_t *t64l_test_save_shadow(void);
uint32_t t64l_test_save_size(void);
uint32_t t64l_test_save_kind(void);
uint64_t t64l_test_save_imports(void);
uint64_t t64l_test_save_write_generation(void);

/* A hidden, non-ABI admission override: when set, retro_load_game admits under
 * this exact profile id through t64h_admit_content_as instead of the shared
 * demo-then-retail policy. NULL restores the shared policy. Test-only. */
void t64l_test_set_admission_profile(const char *profile_id);

/*
 * Replace the allocator admission uses (NULL restores the default shared
 * allocator). Hidden test instrumentation: the lifecycle cases install a ledger
 * allocator and assert that a safety call allocates nothing and that a refusal
 * releases every block. Not part of the libretro ABI.
 */
void t64l_test_set_allocator(const t64_host_allocator *allocator);

#endif /* T64L_LIBRETRO_H */
