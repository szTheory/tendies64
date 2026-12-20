/*
 * The Tendies64 libretro module (Phase 25, plans 25-01 and 25-03, LCORE-01/LCORE-02).
 *
 * This plan fills the ABI shell behind the stub-complete surface: static system
 * and A/V identity, the cached environment capabilities, honest unsupported
 * entries, shared content admission, one-field retro_run advancement and the
 * two-level idempotent teardown. The frame driver reuses t64h_pump because the
 * 300-target probe recorded pump-reuse PASS (25-02-SUMMARY.md). The pump is
 * driven by the module's own deterministic clock, whose value is the target the
 * next run must reach, so no host time enters the module.
 *
 * The module owns only the libretro ABI; the static machine stays host-agnostic.
 * No host clock, no sleep, no thread, no window and no file write (guardrail G10).
 * The opt-in T64_FRAME_LOG progress line uses only the frontend log callback:
 * it emits run, tick, non-black pixel count and a frame hash per presented
 * frame so an external monitor can time the first visible frame and the title.
 */
#include "t64_libretro.h"

#include <inttypes.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <tendies64/t64_machine.h>

#include "libretro.h"
#include "t64h_content.h"
#include "t64h_pump.h"
#include "t64_libretro_input.h"

static t64l_shell g_shell;

/* The admission allocator: the shared aligned allocator by default, replaced by
 * a hidden test hook so the lifecycle cases can observe every block. */
static const t64_host_allocator t64l_default_allocator = T64H_DEFAULT_ALLOCATOR;
static const t64_host_allocator *g_allocator = &t64l_default_allocator;

/* A hidden test-only admission override; NULL means the shared demo-then-retail
 * policy. Set through t64l_test_set_admission_profile. */
static const char *g_admission_profile = NULL;

static bool t64l_environment(unsigned cmd, void *data);
static void t64l_sample_input(void);

const char *t64l_status_name(t64l_status status) {
  switch (status) {
    case T64L_OK:
      return "ok";
    case T64L_BAD_ARGUMENT:
      return "bad-argument";
    case T64L_BAD_STATE:
      return "bad-state";
    case T64L_TERMINAL:
      return "terminal";
    case T64L_API_ERROR:
      return "api-error";
    default:
      return "unknown";
  }
}

/* ---- hidden test accessors ------------------------------------------------- */

bool t64l_test_environment(unsigned cmd, void *data) {
  return t64l_environment(cmd, data);
}

bool t64l_test_video_enabled(void) { return g_shell.video_enabled; }

uint64_t t64l_test_run_index(void) { return g_shell.run_index; }

uint64_t t64l_test_tick(void) { return g_shell.tick; }

unsigned t64l_test_controller_device(void) { return g_shell.controller_device; }

const char *t64l_test_profile_id(void) { return g_shell.profile_id; }

bool t64l_test_loaded(void) { return g_shell.loaded; }

void t64l_test_set_allocator(const t64_host_allocator *allocator) {
  g_allocator = allocator != NULL ? allocator : &t64l_default_allocator;
}

void t64l_test_set_admission_profile(const char *profile_id) {
  g_admission_profile = profile_id;
}

uint64_t t64l_test_drops(void) { return g_shell.video_state.drops; }

uint32_t t64l_test_last_stop_reason(void) { return g_shell.last_stop_reason; }

bool t64l_test_terminal(void) { return g_shell.terminal; }

bool t64l_test_digest(uint8_t out[T64_DIGEST_SIZE]) {
  if (out == NULL || g_shell.machine == NULL) {
    return false;
  }
  return t64_machine_digest(g_shell.machine, out) == T64_STATUS_OK;
}

void t64l_test_set_terminal(bool terminal) { g_shell.terminal = terminal; }

void t64l_test_set_raw_video_sink(t64l_raw_video_fn sink, void *context) {
  g_shell.raw_video_sink = sink;
  g_shell.raw_video_sink_context = context;
}

void t64l_test_set_raw_audio_sink(t64l_raw_audio_fn sink, void *context) {
  g_shell.raw_audio_sink = sink;
  g_shell.raw_audio_sink_context = context;
}

uint64_t t64l_test_audio_emitted(void) {
  return g_shell.audio_state.emitted_frames;
}

uint64_t t64l_test_audio_shortfall(void) {
  return g_shell.audio_state.shortfall;
}

uint64_t t64l_test_audio_drops(void) {
  return g_shell.audio_state.drops;
}

uint64_t t64l_test_audio_last_batch_frames(void) {
  return g_shell.audio_state.last_batch_frames;
}

uint64_t t64l_test_input_events(void) { return g_shell.input_events; }

void t64l_test_last_input_triple(uint16_t *buttons, int8_t *x, int8_t *y) {
  if (buttons != NULL) {
    *buttons = g_shell.queued_input.buttons;
  }
  if (x != NULL) {
    *x = g_shell.queued_input.x;
  }
  if (y != NULL) {
    *y = g_shell.queued_input.y;
  }
}

t64_machine *t64l_test_machine(void) { return g_shell.machine; }

void t64l_test_sample_input(void) { t64l_sample_input(); }

int t64l_test_input_hook_once(uint64_t guest_tick, uint64_t *bound) {
  return t64l_input_hook(&g_shell, g_shell.machine, guest_tick, bound);
}

uint8_t *t64l_test_save_shadow(void) { return g_shell.save_state.shadow; }

uint32_t t64l_test_save_size(void) { return g_shell.save_state.size; }

uint32_t t64l_test_save_kind(void) { return g_shell.save_state.kind; }

uint64_t t64l_test_save_imports(void) { return g_shell.save_state.imports; }

uint64_t t64l_test_save_write_generation(void) {
  t64_save_info info = (t64_save_info)T64_SAVE_INFO_INIT;

  if (g_shell.machine == NULL || g_shell.save_state.kind == T64_SAVE_NONE) {
    return 0u;
  }
  if (t64_machine_save_info(g_shell.machine, g_shell.save_state.kind, &info) !=
      T64_STATUS_OK) {
    return 0u;
  }
  return info.write_generation;
}

/* ---- environment and logging ---------------------------------------------- */

/* Only the allow-listed commands reach the frontend; every other command answers
 * false without calling it, and a NULL environment callback answers false. */
static bool t64l_environment(unsigned cmd, void *data) {
  if (g_shell.environment == NULL) {
    return false;
  }
  switch (cmd) {
    case RETRO_ENVIRONMENT_GET_CAN_DUPE:
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
    case RETRO_ENVIRONMENT_SET_CONTROLLER_INFO:
    case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS:
      return g_shell.environment(cmd, data);
    default:
      return false;
  }
}

/* Exactly one fixed, sanitized line per lifecycle boundary (D-15): a frontend log
 * interface when one is cached, otherwise the same line on stderr. The text never
 * carries a path, title, hash or content byte. */
static void t64l_log_message(enum retro_log_level level, const char *message) {
  if (g_shell.have_log && g_shell.log != NULL) {
    g_shell.log(level, "[libretro] %s\n", message);
  } else {
    (void)fprintf(stderr, "[libretro] %s\n", message);
  }
}

/* The one sanitized summary line the lane parses from --log-file: fixed key
 * order, integer counters and a fixed import word. Never a path, title or
 * content byte, and the save generation is the core's own write counter. */
static void t64l_log_summary(void) {
  const char *import_state;
  char line[192];
  uint64_t generation = 0u;

  switch (g_shell.save_import_state) {
    case 1u:
      import_state = "ok";
      break;
    case 2u:
      import_state = "refused";
      break;
    default:
      import_state = "none";
      break;
  }
  if (g_shell.machine != NULL && g_shell.save_state.kind != T64_SAVE_NONE) {
    generation = t64l_test_save_write_generation();
  }
  (void)snprintf(line, sizeof line,
                 "summary runs=%" PRIu64 " audio_frames=%" PRIu64
                 " input_events=%" PRIu64 " sram_bytes=%" PRIu32
                 " save_import=%s save_generation=%" PRIu64 " terminal=%u",
                 g_shell.run_index, g_shell.audio_state.emitted_frames,
                 g_shell.input_events, g_shell.save_state.size, import_state,
                 generation, g_shell.terminal ? 1u : 0u);
  t64l_log_message(RETRO_LOG_INFO, line);
}

/* Frame-progress log: a low-rate INFO line so an external monitor can time the
 * first non-black frame and the title. It is emitted on the black/non-black
 * transition and every 64 runs, never per frame; the module reads no clock and
 * writes no file (guardrail G10). */
static uint64_t g_frame_packets_seen;
static uint64_t g_frame_packet_tick;
static uint64_t g_frame_packet_sequence;
static bool g_frame_packet_valid;
static uint64_t g_frame_emitted_packets;

static void t64l_frame_log_emit(void) {
  const uint8_t *pixels = g_shell.frame_buffer;
  const uint32_t width = g_shell.video_state.last_width;
  const uint32_t height = g_shell.video_state.last_height;
  const size_t pitch = g_shell.video_state.last_pitch;
  uint64_t hash = UINT64_C(1469598103934665603);
  uint32_t nonblack = 0u;
  uint32_t x, y;
  char line[160];
  static bool have_state;
  static bool last_nonblack;

  if (pixels == NULL || width == 0u || height == 0u ||
      pitch < (size_t)width * 4u)
    return;
  for (y = 0u; y < height; y++) {
    const uint8_t *row = pixels + (size_t)y * pitch;

    for (x = 0u; x < width; x++) {
      const uint8_t *pixel = row + (size_t)x * 4u;

      hash ^= pixel[0];
      hash *= UINT64_C(1099511628211);
      hash ^= pixel[1];
      hash *= UINT64_C(1099511628211);
      hash ^= pixel[2];
      hash *= UINT64_C(1099511628211);
      if ((pixel[0] | pixel[1] | pixel[2]) > 8u) nonblack++;
    }
  }
  {
    const bool nonblack_state = nonblack != 0u;
    const bool state_changed = have_state && nonblack_state != last_nonblack;

    if (have_state && !state_changed &&
        g_frame_packets_seen - g_frame_emitted_packets < 16u)
      return;
    have_state = true;
    last_nonblack = nonblack_state;
  }
  g_frame_emitted_packets = g_frame_packets_seen;
  (void)snprintf(line, sizeof line,
                 "[libretro] frame run=%llu tick=%llu seq=%llu pkt=%llu "
                 "nonblack=%u hash=%016llx",
                 (unsigned long long)g_shell.run_index,
                 (unsigned long long)g_shell.tick,
                 (unsigned long long)g_frame_packet_sequence,
                 (unsigned long long)g_frame_packet_tick, nonblack,
                 (unsigned long long)hash);
  t64l_log_message(RETRO_LOG_INFO, line);
}

/* Query and cache the allow-listed capabilities once per retro_init. */
static void t64l_refresh_environment(void) {
  bool can_dupe = false;
  struct retro_log_callback log_callback;
  const char *directory = NULL;

  g_shell.can_dupe = false;
  g_shell.pixel_format_ok = false;
  g_shell.video_enabled = false;
  g_shell.have_log = false;
  g_shell.log = NULL;
  g_shell.system_directory = NULL;
  g_shell.save_directory = NULL;

  if (t64l_environment((unsigned)RETRO_ENVIRONMENT_GET_CAN_DUPE, &can_dupe)) {
    g_shell.can_dupe = can_dupe;
  }
  (void)memset(&log_callback, 0, sizeof log_callback);
  if (t64l_environment((unsigned)RETRO_ENVIRONMENT_GET_LOG_INTERFACE,
                       &log_callback) &&
      log_callback.log != NULL) {
    g_shell.have_log = true;
    g_shell.log = log_callback.log;
  }
  if (t64l_environment((unsigned)RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY,
                       &directory)) {
    g_shell.system_directory = directory;
  }
  directory = NULL;
  if (t64l_environment((unsigned)RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY,
                       &directory)) {
    g_shell.save_directory = directory;
  }
}

/* ---- the input advertisement and descriptors ------------------------------- */

/*
 * The advertised controller types: the plain pad and the pad with analog
 * sticks. JOYPAD stays accepted; ANALOG is the isolated lane's device 5.
 */
static const struct retro_controller_description t64l_controller_types[] = {
    {"Tendies64 Controller", (unsigned)RETRO_DEVICE_JOYPAD},
    {"Tendies64 Controller with Analog Stick", (unsigned)RETRO_DEVICE_ANALOG},
};

/* One port (port 0), terminated by a zeroed entry (libretro API 1). */
static struct retro_controller_info t64l_controller_ports[] = {
    {t64l_controller_types, 2u},
    {NULL, 0u},
};

/*
 * The enumerated descriptor array: ten mapped digital rows (B, A, START, the
 * D-pad, L, R and L2-as-Z) and four analog rows (left X/Y, right X/Y driving
 * the C buttons). The shipped count is T64L_INPUT_DESCRIPTOR_COUNT == 14.
 * CONTEXT's "13 mapped IDs" does not decompose from the stated table (10 digital
 * + 6 unmapped); the enumerated array is the contract and the test asserts this
 * count, not the prose count.
 */
static struct retro_input_descriptor t64l_input_descriptors[] = {
    {0u, (unsigned)RETRO_DEVICE_JOYPAD, 0u, (unsigned)RETRO_DEVICE_ID_JOYPAD_B,
     "B"},
    {0u, (unsigned)RETRO_DEVICE_JOYPAD, 0u, (unsigned)RETRO_DEVICE_ID_JOYPAD_A,
     "A"},
    {0u, (unsigned)RETRO_DEVICE_JOYPAD, 0u,
     (unsigned)RETRO_DEVICE_ID_JOYPAD_START, "Start"},
    {0u, (unsigned)RETRO_DEVICE_JOYPAD, 0u, (unsigned)RETRO_DEVICE_ID_JOYPAD_UP,
     "D-pad Up"},
    {0u, (unsigned)RETRO_DEVICE_JOYPAD, 0u,
     (unsigned)RETRO_DEVICE_ID_JOYPAD_DOWN, "D-pad Down"},
    {0u, (unsigned)RETRO_DEVICE_JOYPAD, 0u,
     (unsigned)RETRO_DEVICE_ID_JOYPAD_LEFT, "D-pad Left"},
    {0u, (unsigned)RETRO_DEVICE_JOYPAD, 0u,
     (unsigned)RETRO_DEVICE_ID_JOYPAD_RIGHT, "D-pad Right"},
    {0u, (unsigned)RETRO_DEVICE_JOYPAD, 0u, (unsigned)RETRO_DEVICE_ID_JOYPAD_L,
     "L"},
    {0u, (unsigned)RETRO_DEVICE_JOYPAD, 0u, (unsigned)RETRO_DEVICE_ID_JOYPAD_R,
     "R"},
    {0u, (unsigned)RETRO_DEVICE_JOYPAD, 0u, (unsigned)RETRO_DEVICE_ID_JOYPAD_L2,
     "Z"},
    {0u, (unsigned)RETRO_DEVICE_ANALOG,
     (unsigned)RETRO_DEVICE_INDEX_ANALOG_LEFT,
     (unsigned)RETRO_DEVICE_ID_ANALOG_X, "Left Stick X"},
    {0u, (unsigned)RETRO_DEVICE_ANALOG,
     (unsigned)RETRO_DEVICE_INDEX_ANALOG_LEFT,
     (unsigned)RETRO_DEVICE_ID_ANALOG_Y, "Left Stick Y"},
    {0u, (unsigned)RETRO_DEVICE_ANALOG,
     (unsigned)RETRO_DEVICE_INDEX_ANALOG_RIGHT,
     (unsigned)RETRO_DEVICE_ID_ANALOG_X, "C Buttons X"},
    {0u, (unsigned)RETRO_DEVICE_ANALOG,
     (unsigned)RETRO_DEVICE_INDEX_ANALOG_RIGHT,
     (unsigned)RETRO_DEVICE_ID_ANALOG_Y, "C Buttons Y"},
    {0u, 0u, 0u, 0u, NULL},
};

/* Send the advertisement and the descriptors. Only after retro_init: before it
 * the module is a safe no-op that calls no frontend callback. */
static void t64l_send_input_info(void) {
  if (!g_shell.initialized || g_shell.environment == NULL) {
    return;
  }
  (void)t64l_environment((unsigned)RETRO_ENVIRONMENT_SET_CONTROLLER_INFO,
                         t64l_controller_ports);
  (void)t64l_environment((unsigned)RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS,
                         t64l_input_descriptors);
}

/* ---- the video sink --------------------------------------------------------- */

/* The pump drains every queued video packet through this sink, oldest first. Each
 * packet is converted into the retained XRGB8888 frame and the drop count records
 * the older packets, so the frame left in the buffer is always the newest. The
 * sink always consumes: it never refuses a packet and never stalls the guest. */
static int t64l_video_sink(void *context, const t64_video_packet_info *info,
                           const uint8_t *bytes, size_t length) {
  t64l_shell *shell = (t64l_shell *)context;

  if (shell == NULL) {
    return 0;
  }
  if (shell->raw_video_sink != NULL) {
    shell->raw_video_sink(shell->raw_video_sink_context, info, bytes, length);
  }
  if (info == NULL || bytes == NULL || shell->frame_buffer == NULL) {
    return 0;
  }
  /* A refused conversion leaves the retained frame untouched; the packet is
   * still consumed so the ring drains and the guest cannot stall on it. */
  if (t64l_video_accept(&shell->video_state, info, bytes, length,
                        shell->frame_buffer,
                        T64L_VIDEO_BUFFER_BYTES) == T64L_VIDEO_OK) {
    g_frame_packets_seen++;
    g_frame_packet_tick = info->start_tick;
    g_frame_packet_sequence = info->sequence;
    g_frame_packet_valid = true;
  }
  return 0;
}

/* ---- the audio sink --------------------------------------------------------- */

/* The pump drains every queued audio packet through this sink, oldest first; the
 * sink stages the swapped frames and never calls the frontend. It always consumes
 * (returns 0): a refused packet is counted and dropped so the ring drains. */
static int t64l_audio_sink(void *context, const t64_audio_packet_info *info,
                           const uint8_t *bytes, size_t length) {
  t64l_shell *shell = (t64l_shell *)context;

  if (shell == NULL) {
    return 0;
  }
  if (shell->raw_audio_sink != NULL) {
    shell->raw_audio_sink(shell->raw_audio_sink_context, info, bytes, length);
  }
  (void)t64l_audio_accept(&shell->audio_state, info, bytes, length);
  return 0;
}

/* ---- lifecycle helpers ----------------------------------------------------- */

static void core_unload(void) {
  if (g_shell.machine != NULL) {
    t64_machine_destroy(g_shell.machine);
    g_shell.machine = NULL;
  }
  g_shell.loaded = false;
  g_shell.terminal = false;
  g_shell.have_pump = false;
  g_shell.run_index = 0u;
  g_shell.tick = 0u;
  g_shell.last_stop_reason = 0u;
  (void)memset(&g_shell.video_state, 0, sizeof g_shell.video_state);
  t64l_audio_reset(&g_shell.audio_state);
  (void)memset(&g_shell.pending_input, 0, sizeof g_shell.pending_input);
  (void)memset(&g_shell.queued_input, 0, sizeof g_shell.queued_input);
  g_shell.input_events = 0u;
  g_shell.profile_id[0] = '\0';
  g_shell.save_import_state = 0u;
  g_shell.clock.now_ns = 0u;
  /* The shadow is freed only here: the frontend writes the .srm at process
   * teardown before retro_unload_game, after the last retro_run export. */
  t64l_save_release(&g_shell.save_state);
}

static void core_deinit(void) {
  core_unload();
  free(g_shell.video_buffer);
  g_shell.video_buffer = NULL;
  free(g_shell.frame_buffer);
  g_shell.frame_buffer = NULL;
  free(g_shell.audio_buffer);
  g_shell.audio_buffer = NULL;
  free(g_shell.audio_state.staging);
  g_shell.audio_state.staging = NULL;
  g_shell.audio_state.capacity_frames = 0u;
  free(g_shell.text_buffer);
  g_shell.text_buffer = NULL;
  g_shell.initialized = false;
}

static uint64_t t64l_clock_read(void *context) {
  const t64l_clock *clock = (const t64l_clock *)context;

  return clock->now_ns;
}

/* Bind the pump to the loaded machine and the init buffers. The pump allocates
 * nothing; it drains every queued packet (the sinks are NULL, so Phase 25
 * discards them) and its only time source is t64l_clock_read. */
static bool core_start_pump(void) {
  t64h_config config;

  if (g_shell.machine == NULL || g_shell.video_buffer == NULL ||
      g_shell.frame_buffer == NULL || g_shell.audio_buffer == NULL ||
      g_shell.text_buffer == NULL) {
    return false;
  }
  (void)memset(&config, 0, sizeof config);
  config.machine = g_shell.machine;
  config.clock = t64l_clock_read;
  config.clock_context = &g_shell.clock;
  config.video_buffer = g_shell.video_buffer;
  config.video_capacity = T64L_VIDEO_BUFFER_BYTES;
  config.sinks.context = &g_shell;
  config.sinks.video = t64l_video_sink;
  config.sinks.audio = t64l_audio_sink;
  config.audio_buffer = g_shell.audio_buffer;
  config.audio_capacity = T64L_AUDIO_BUFFER_BYTES;
  config.text_buffer = g_shell.text_buffer;
  config.text_capacity = T64L_TEXT_BUFFER_BYTES;
  config.input = t64l_input_hook;
  config.input_context = &g_shell;
  g_shell.clock.now_ns = 0u;
  g_shell.have_pump = t64h_pump_init(&g_shell.pump, &config) == T64H_OK;
  return g_shell.have_pump;
}

/* ---- the 25 ABI exports ---------------------------------------------------- */

RETRO_API void retro_set_environment(retro_environment_t cb) {
  g_shell.environment = cb;
}

RETRO_API void retro_set_video_refresh(retro_video_refresh_t cb) {
  g_shell.video_refresh = cb;
}

RETRO_API void retro_set_audio_sample(retro_audio_sample_t cb) {
  g_shell.audio_sample = cb;
}

RETRO_API void retro_set_audio_sample_batch(retro_audio_sample_batch_t cb) {
  g_shell.audio_sample_batch = cb;
}

RETRO_API void retro_set_input_poll(retro_input_poll_t cb) {
  g_shell.input_poll = cb;
}

RETRO_API void retro_set_input_state(retro_input_state_t cb) {
  g_shell.input_state = cb;
}

RETRO_API void retro_init(void) {
  if (g_shell.initialized) {
    core_deinit();
  }
  core_unload();
  g_shell.controller_device = 0u;

  g_shell.video_buffer = (uint8_t *)malloc(T64L_VIDEO_BUFFER_BYTES);
  g_shell.frame_buffer = (uint8_t *)malloc(T64L_VIDEO_BUFFER_BYTES);
  g_shell.audio_buffer = (uint8_t *)malloc(T64L_AUDIO_BUFFER_BYTES);
  g_shell.audio_state.staging = (int16_t *)malloc(T64L_AUDIO_STAGING_BYTES);
  g_shell.audio_state.capacity_frames = T64L_AUDIO_STAGING_CAPACITY_FRAMES;
  g_shell.text_buffer = (uint8_t *)malloc(T64L_TEXT_BUFFER_BYTES);
  g_shell.initialized = (g_shell.video_buffer != NULL &&
                         g_shell.frame_buffer != NULL &&
                         g_shell.audio_buffer != NULL &&
                         g_shell.audio_state.staging != NULL &&
                         g_shell.text_buffer != NULL);
  t64l_audio_reset(&g_shell.audio_state);
  if (!g_shell.initialized) {
    core_deinit();
  }

  t64l_refresh_environment();
  t64l_log_message(RETRO_LOG_INFO, "retro_init");
}

RETRO_API void retro_deinit(void) {
  if (g_shell.loaded) {
    /* Exactly one summary at unload/deinit; a normal teardown emits it from
     * retro_unload_game first, so this branch covers a deinit-only teardown. */
    t64l_log_summary();
  }
  core_deinit();
  t64l_log_message(RETRO_LOG_INFO, "retro_deinit");
}

RETRO_API unsigned retro_api_version(void) {
  return RETRO_API_VERSION;
}

RETRO_API void retro_get_system_info(struct retro_system_info *info) {
  if (info == NULL) {
    return;
  }
  (void)memset(info, 0, sizeof *info);
  info->library_name = "Tendies64";
  info->library_version = t64_build_identity();
  info->valid_extensions = "z64|n64|v64";
  info->need_fullpath = false;
  info->block_extract = false;
}

RETRO_API void retro_get_system_av_info(struct retro_system_av_info *info) {
  if (info == NULL) {
    return;
  }
  (void)memset(info, 0, sizeof *info);
  info->geometry.base_width = T64L_MAX_WIDTH;
  info->geometry.base_height = T64L_MAX_HEIGHT;
  info->geometry.max_width = T64L_MAX_WIDTH;
  info->geometry.max_height = T64L_MAX_HEIGHT;
  info->geometry.aspect_ratio = 4.0f / 3.0f;
  info->timing.fps = T64L_FPS_NUM / T64L_FPS_DEN;
  /* Phase 26: the exact authored-guest rational 48,681,812 / 1,104. */
  info->timing.sample_rate = (float)(48681812.0 / 1104.0);
}

RETRO_API void retro_set_controller_port_device(unsigned port, unsigned device) {
  if (port == 0u) {
    g_shell.controller_device = device;
    /* A device change may change what the frontend should show. */
    t64l_send_input_info();
  }
}

RETRO_API void retro_reset(void) {
  if (g_shell.loaded && g_shell.machine != NULL) {
    (void)t64_machine_reset(g_shell.machine);
    (void)core_start_pump();
  }
  g_shell.run_index = 0u;
  g_shell.tick = 0u;
  g_shell.terminal = false;
  g_shell.last_stop_reason = 0u;
  (void)memset(&g_shell.video_state, 0, sizeof g_shell.video_state);
  t64l_audio_reset(&g_shell.audio_state);
  (void)memset(&g_shell.pending_input, 0, sizeof g_shell.pending_input);
  (void)memset(&g_shell.queued_input, 0, sizeof g_shell.queued_input);
  g_shell.input_events = 0u;
  g_shell.save_import_state = 0u;
}

/* Sample the frontend's RetroPad state once per run: the 16 digital ids and the
 * four analog ids, every run, regardless of the stored device. The conversion
 * and all axis arithmetic live in the input unit and t64h_map_pad. */
static void t64l_sample_input(void) {
  uint16_t buttons[16];
  int16_t analog[T64L_ANALOG_COUNT];
  t64h_raw_pad raw;
  t64h_pad pad;
  unsigned i;

  if (g_shell.input_poll != NULL) {
    g_shell.input_poll();
  }
  for (i = 0u; i < 16u; i++) {
    int16_t value = 0;

    if (g_shell.input_state != NULL) {
      value = g_shell.input_state(0u, (unsigned)RETRO_DEVICE_JOYPAD, 0u, i);
    }
    buttons[i] = (uint16_t)(value != 0);
  }
  if (g_shell.input_state != NULL) {
    analog[T64L_ANALOG_LEFT_X] = g_shell.input_state(
        0u, (unsigned)RETRO_DEVICE_ANALOG, (unsigned)RETRO_DEVICE_INDEX_ANALOG_LEFT,
        (unsigned)RETRO_DEVICE_ID_ANALOG_X);
    analog[T64L_ANALOG_LEFT_Y] = g_shell.input_state(
        0u, (unsigned)RETRO_DEVICE_ANALOG, (unsigned)RETRO_DEVICE_INDEX_ANALOG_LEFT,
        (unsigned)RETRO_DEVICE_ID_ANALOG_Y);
    analog[T64L_ANALOG_RIGHT_X] = g_shell.input_state(
        0u, (unsigned)RETRO_DEVICE_ANALOG, (unsigned)RETRO_DEVICE_INDEX_ANALOG_RIGHT,
        (unsigned)RETRO_DEVICE_ID_ANALOG_X);
    analog[T64L_ANALOG_RIGHT_Y] = g_shell.input_state(
        0u, (unsigned)RETRO_DEVICE_ANALOG, (unsigned)RETRO_DEVICE_INDEX_ANALOG_RIGHT,
        (unsigned)RETRO_DEVICE_ID_ANALOG_Y);
  } else {
    (void)memset(analog, 0, sizeof analog);
  }
  pad = t64l_retropad_to_raw(buttons, analog, &raw);
  g_shell.pending_input.buttons = pad.buttons;
  g_shell.pending_input.x = pad.x;
  g_shell.pending_input.y = pad.y;
}

/* One field of the guest, with no save import or export: the wrapper owns the
 * save ordering so every post-step exit path still exports. */
static void t64l_retro_run_step(void) {
  uint64_t run;
  uint64_t target;
  t64h_status status;
  t64h_step_result result;
  bool had_frame;
  t64l_present_decision decision;

  t64l_sample_input();

  /* One VI field per run: the nth run reaches ceil(n * field period). */
  run = g_shell.run_index + 1u;
  target = t64l_target_tick(run);
  if (target == UINT64_MAX || target < g_shell.pump.tick ||
      target > UINT64_MAX / T64H_TICK_NS) {
    g_shell.terminal = true;
    return;
  }

  had_frame = g_shell.video_state.have_frame;
  g_shell.video_state.run_packets = 0u;
  g_shell.video_state.run_new_frame = false;

  g_shell.clock.now_ns = target * T64H_TICK_NS;
  (void)memset(&result, 0, sizeof result);
  status = t64h_pump_step(&g_shell.pump, target - g_shell.pump.tick, &result);
  if (status != T64H_OK && status != T64H_TERMINAL) {
    /* A refused advance, a clock the pump refused or a permanent stall: stop
     * advancing rather than spin. The guest is not moved. */
    g_shell.terminal = true;
    return;
  }

  g_shell.tick = result.tick;
  g_shell.run_index = run;
  g_shell.last_stop_reason = result.stop_reason;
  if (status == T64H_TERMINAL) {
    /* No callback at or after a terminal stop. */
    g_shell.terminal = true;
    return;
  }

  /* Exactly one batch per non-terminal run, even when video is disabled: a
   * terminal step above emitted nothing. */
  t64l_audio_emit(&g_shell.audio_state, g_shell.audio_sample_batch, run);

  if (!g_shell.video_enabled || g_shell.video_refresh == NULL) {
    return;
  }
  decision = t64l_video_present(had_frame, g_shell.video_state.run_new_frame,
                                g_shell.can_dupe);
  switch (decision) {
    case T64L_PRESENT_NEW:
    case T64L_PRESENT_RETAINED:
      g_shell.video_refresh(g_shell.frame_buffer,
                            g_shell.video_state.last_width,
                            g_shell.video_state.last_height,
                            g_shell.video_state.last_pitch);
      t64l_frame_log_emit();
      break;
    case T64L_PRESENT_NULL_DUPE:
      g_shell.video_refresh(NULL, g_shell.video_state.last_width,
                            g_shell.video_state.last_height,
                            g_shell.video_state.last_pitch);
      break;
    case T64L_PRESENT_NONE:
    default:
      break;
  }
}

RETRO_API void retro_run(void) {
  t64l_save_status save_status;

  if (!g_shell.loaded || g_shell.machine == NULL || g_shell.terminal ||
      !g_shell.have_pump) {
    return;
  }
  /* Import at the top of run 0 (also the post-reset path). A refusal is
   * terminal plus one sanitized line; the guest never runs on a partial save. */
  if (g_shell.run_index == 0u) {
    save_status = t64l_save_import(&g_shell.save_state, g_shell.machine);
    if (save_status != T64L_SAVE_OK && save_status != T64L_SAVE_NO_DEVICE) {
      g_shell.save_import_state = 2u;
      t64l_log_message(RETRO_LOG_ERROR, "the save import was refused");
      g_shell.terminal = true;
      return;
    }
    g_shell.save_import_state = save_status == T64L_SAVE_OK ? 1u : 0u;
  }
  t64l_retro_run_step();
  /* Export after every post-step exit path so the final guest write is not
   * lost. Never in load or unload. */
  (void)t64l_save_export(&g_shell.save_state, g_shell.machine);
}

RETRO_API size_t retro_serialize_size(void) {
  return 0u;
}

RETRO_API bool retro_serialize(void *data, size_t len) {
  (void)data;
  (void)len;
  return false;
}

RETRO_API bool retro_unserialize(const void *data, size_t len) {
  (void)data;
  (void)len;
  return false;
}

RETRO_API void retro_cheat_reset(void) {}

RETRO_API void retro_cheat_set(unsigned index, bool enabled, const char *code) {
  (void)index;
  (void)enabled;
  (void)code;
}

RETRO_API bool retro_load_game(const struct retro_game_info *game) {
  t64_machine *machine = NULL;
  char profile_id[T64_PROFILE_TEXT_CAPACITY];
  enum retro_pixel_format format = RETRO_PIXEL_FORMAT_XRGB8888;
  t64_status admit_status;

  if (!g_shell.initialized || game == NULL || game->data == NULL ||
      game->size == 0u) {
    return false;
  }
  core_unload();
  profile_id[0] = '\0';
  if (g_admission_profile != NULL) {
    admit_status =
        t64h_admit_content_as(g_allocator, g_admission_profile,
                              (const uint8_t *)game->data, game->size, &machine,
                              profile_id);
  } else {
    admit_status = t64h_admit_content(g_allocator, (const uint8_t *)game->data,
                                      game->size, &machine, profile_id);
  }
  if (admit_status != T64_STATUS_OK || machine == NULL) {
    core_unload();
    /* The existing sanitized labels from the SDL admission path (D-16): no new
     * label and no content detail, path, title or hash in the line. */
    t64l_log_message(RETRO_LOG_ERROR,
                     admit_status == T64_STATUS_INVALID_ROM
                         ? "the machine refused the ROM"
                         : "cannot create the machine");
    return false;
  }

  g_shell.machine = machine;
  g_shell.loaded = true;
  g_shell.terminal = false;
  g_shell.run_index = 0u;
  g_shell.tick = 0u;
  (void)memcpy(g_shell.profile_id, profile_id, sizeof g_shell.profile_id);

  /* Request XRGB8888; a frontend that refuses it leaves video disabled rather
   * than silently mis-colouring a 16-bit fallback (D-13). */
  g_shell.pixel_format_ok =
      t64l_environment((unsigned)RETRO_ENVIRONMENT_SET_PIXEL_FORMAT, &format);
  g_shell.video_enabled = g_shell.pixel_format_ok;

  if (!core_start_pump()) {
    core_unload();
    return false;
  }
  /* Allocate and blank-fill the save shadow after admission and the pump start,
   * before returning true. A failure destroys the half-built machine through
   * core_unload and never returns true with a NULL SAVE_RAM surface. Never
   * export here: the frontend writes the .srm after load and the import waits
   * for run 0. */
  if (t64l_save_shadow_init(&g_shell.save_state, g_shell.machine,
                            g_shell.profile_id) != T64L_SAVE_OK) {
    core_unload();
    t64l_log_message(RETRO_LOG_ERROR, "cannot allocate the save shadow");
    return false;
  }
  /* Advertise the controller types and the enumerated descriptors after a
   * successful load; never before retro_init. */
  t64l_send_input_info();
  t64l_log_message(RETRO_LOG_INFO, "content loaded");
  return true;
}

RETRO_API bool retro_load_game_special(unsigned game_type,
                                       const struct retro_game_info *info,
                                       size_t num_info) {
  (void)game_type;
  (void)info;
  (void)num_info;
  return false;
}

RETRO_API void retro_unload_game(void) {
  if (g_shell.loaded) {
    /* The counters and the save generation are still live here; core_unload
     * clears them. The frontend has already run SAVE_FILES at process
     * teardown, so the .srm is written before this line. */
    t64l_log_summary();
    core_unload();
    t64l_log_message(RETRO_LOG_INFO, "content unloaded");
  }
}

RETRO_API unsigned retro_get_region(void) {
  return RETRO_REGION_NTSC;
}

RETRO_API void *retro_get_memory_data(unsigned id) {
  if (id == (unsigned)RETRO_MEMORY_SAVE_RAM && g_shell.loaded) {
    return g_shell.save_state.shadow;
  }
  return NULL;
}

RETRO_API size_t retro_get_memory_size(unsigned id) {
  if (id == (unsigned)RETRO_MEMORY_SAVE_RAM && g_shell.loaded) {
    return (size_t)g_shell.save_state.size;
  }
  return 0u;
}
