/*
 * The optional SDL3 shell of the minimal host (Phase 12, plan 12-09, API-05, decisions DR-17 to
 * DR-19): a window, an audio stream and a gamepad around the pure-C pump. Built only with
 * -DT64H_SDL=ON against a system SDL3 (link-only: nothing of SDL3 is vendored, fetched or
 * copied); the gate never builds it. t64h_sdl.c is the shell, built as a static library;
 * t64h_sdl_main.c is the executable's main and t64h_sdl_smoke.c is the headless self-check of the
 * lane `sh scripts/check-host.sh sdl`; both link the library.
 *
 * Presentation is a blit of each video packet to the window surface with nearest sampling at an
 * integer scale: no renderer, no GPU path, no icon, and the one window title below. Input is
 * controller only: the first gamepad present at start is port 0, every sample goes through
 * t64h_map_pad, a removed pad is neutral and keyboard events are never read. There is no
 * host-side save file (the headless runs already prove the save bytes, decision DR-19).
 */
#ifndef T64H_SDL_H
#define T64H_SDL_H

#include <stddef.h>
#include <stdint.h>

#include <SDL3/SDL.h>
#include <tendies64/t64_machine.h>

#include "t64h_frames.h"
#include "t64h_input.h"
#include "t64h_pump.h"
#include "t64h_script.h"

/* The only window title of the shell (decision D7: no product name, no branding). */
#define T64H_SDL_TITLE "t64 minimal host (development)"

/* The screen of the title: 128 x 96 pixels, shown at an integer scale. */
#define T64H_SDL_SCREEN_WIDTH 128
#define T64H_SDL_SCREEN_HEIGHT 96

typedef struct {
  t64_host_allocator allocator;
  t64_machine *machine;
  uint8_t *rom;             /* the admitted ROM image, kept until close */
  uint8_t *buffers;         /* the pump's video, audio and text buffers and the pixel copy */
  t64h_pump pump;
  SDL_Window *window;
  SDL_AudioStream *audio;   /* opened by the first audio packet */
  SDL_Gamepad *pad;         /* the first gamepad present, opened at start or when added, or NULL */
  int scale;
  int dirty;                /* a frame was blitted and the window surface is not shown yet */
  int quit;                 /* the window was closed */
  int audio_ready;          /* the stream held data at the last poll */
  uint32_t audio_hz;
  t64h_pad pad_now;         /* the sampled logical pad of this turn */
  t64h_pad pad_queued;      /* the logical pad the guest was last given */
  t64h_status status;       /* the status of the last pump step */
  uint32_t stop_reason;
  char profile_id[T64_PROFILE_TEXT_CAPACITY]; /* the profile the image was admitted under */
  uint32_t frame_width;     /* the geometry of the last presented frame */
  uint32_t frame_height;
  uint32_t frame_stride;    /* the source stride of the last presented frame */
  uint64_t frame_sequence;  /* the sequence number of the last presented frame */
  uint64_t frames;          /* video packets blitted to the window surface */
  uint64_t bad_frames;      /* video packets refused by t64h_frame_copy or SDL */
  uint64_t audio_packets;   /* packets queued to the audio stream */
  uint64_t audio_dropped;   /* packets with an unusable format or a refused queue */
  uint64_t underruns;       /* times the audio stream ran empty after it had data (silence plays) */
  uint64_t input_events;    /* logical pad changes queued to the machine */
  uint64_t diag_ns;         /* the last one-second diagnostic window */
  uint64_t diag_frames;     /* frames at the last diagnostic window */
  uint64_t diag_ticks;      /* guest ticks at the last diagnostic window */
  uint64_t pad_retry_ns;    /* the last retry to enumerate a gamepad */
  int pad_choice_index;     /* the selected gamepad index, or -1 for the first */
  char pad_choice_name[64]; /* the selected name substring, or empty for none */
  const char *script_path;  /* the caller's t64.input document, or NULL for the live pad */
  const char *capture_path; /* the caller's PPM path, or NULL for no capture */
  const char *receipt_path; /* the caller's receipt path, or NULL for the default selection */
  uint64_t stop_tick;       /* end the run when the guest reaches this tick; 0 is no bound */
  uint64_t capture_tick;    /* capture at or after this tick; 0 is the first presented frame */
  int capture_done;         /* the one capture of this run was attempted */
  t64h_script *script;      /* the heap script of script_path, freed on close, or NULL */
  t64h_script_source script_source; /* the pump input source over script, when set */
} t64h_sdl_shell;

/* How to choose the gamepad. index is the 0-based gamepad index, or -1; name is a
 * case-insensitive substring, or NULL. name wins when both are set. */
typedef struct {
  int index;
  const char *name;
} t64h_sdl_pad_choice;

/* The optional headless evidence options of one run. Every field is absent by default (NULL
 * or 0): without them the shell is the interactive run of t64h_sdl_open. script_path names a
 * bounded t64.input v1 document that replaces the live pad; stop_tick ends the turn loop
 * cleanly once the guest reaches it; capture_tick delays the one capture; capture_path names
 * a private PPM written once; receipt_path overrides the sanitized receipt destination. */
typedef struct {
  const char *script_path;
  uint64_t stop_tick;
  uint64_t capture_tick;
  const char *capture_path;
  const char *receipt_path;
} t64h_sdl_run_options;

/* Print the enumerated gamepads (index, name, vendor:product) to stdout and return the count,
 * or -1 on a gamepad-subsystem error. */
int t64h_sdl_list_pads(void);

/* Initialize SDL, load the title ROM, create the machine, the window (128 x 96 times scale, scale
 * 1..8) and the pump, and open the selected gamepad (the first when choice is NULL). 0 on success;
 * on failure it prints one path-free line to stderr, releases what it made and returns nonzero. */
int t64h_sdl_open(t64h_sdl_shell *shell, const char *rom_path, int scale,
                  const t64h_sdl_pad_choice *choice);

/* The same open with the optional headless evidence options; options may be NULL (the
 * interactive default of t64h_sdl_open). A script that cannot be read or parsed fails the
 * open before any advance, with one path-free line on stderr. */
int t64h_sdl_open_options(t64h_sdl_shell *shell, const char *rom_path, int scale,
                          const t64h_sdl_pad_choice *choice,
                          const t64h_sdl_run_options *options);

/* One loop turn: window events, the pad, one pump step of at most 65,536 ticks, the present of
 * the window surface and the audio poll. 0 continues; 1 ends normally (window closed or the
 * guest ended); -1 is a pump error (already printed). */
int t64h_sdl_turn(t64h_sdl_shell *shell);

/* The first gamepad as the logical pad the core takes (neutral when there is none). */
t64h_pad t64h_sdl_sample_pad(t64h_sdl_shell *shell);

/* The tight RGBA copy (width * 4 bytes a row) of the last frame blitted, for the smoke. */
const uint8_t *t64h_sdl_frame_pixels(const t64h_sdl_shell *shell);

/* Write the sanitized host receipt (the selected profile, the frame counters and the last
 * frame geometry, the input events and the last guest tick) to the default path. Call it only
 * on a clean end with at least one rendered frame; an error or frameless run writes nothing. */
t64h_status t64h_sdl_write_receipt(const t64h_sdl_shell *shell);

/* The same receipt to path; path NULL or empty keeps the T64H_RECEIPT_PATH / default
 * selection of t64h_receipt_write. */
t64h_status t64h_sdl_write_receipt_to(const t64h_sdl_shell *shell, const char *path);

/* Release everything t64h_sdl_open made and quit SDL. */
void t64h_sdl_close(t64h_sdl_shell *shell);

#endif /* T64H_SDL_H */
