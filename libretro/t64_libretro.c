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
 */
#include "t64_libretro.h"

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

static t64l_shell g_shell;

/* The admission allocator: the shared aligned allocator by default, replaced by
 * a hidden test hook so the lifecycle cases can observe every block. */
static const t64_host_allocator t64l_default_allocator = T64H_DEFAULT_ALLOCATOR;
static const t64_host_allocator *g_allocator = &t64l_default_allocator;

static bool t64l_environment(unsigned cmd, void *data);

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
  g_shell.profile_id[0] = '\0';
  g_shell.clock.now_ns = 0u;
}

static void core_deinit(void) {
  core_unload();
  free(g_shell.video_buffer);
  g_shell.video_buffer = NULL;
  free(g_shell.audio_buffer);
  g_shell.audio_buffer = NULL;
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
      g_shell.audio_buffer == NULL || g_shell.text_buffer == NULL) {
    return false;
  }
  (void)memset(&config, 0, sizeof config);
  config.machine = g_shell.machine;
  config.clock = t64l_clock_read;
  config.clock_context = &g_shell.clock;
  config.video_buffer = g_shell.video_buffer;
  config.video_capacity = T64L_VIDEO_BUFFER_BYTES;
  config.audio_buffer = g_shell.audio_buffer;
  config.audio_capacity = T64L_AUDIO_BUFFER_BYTES;
  config.text_buffer = g_shell.text_buffer;
  config.text_capacity = T64L_TEXT_BUFFER_BYTES;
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
  g_shell.audio_buffer = (uint8_t *)malloc(T64L_AUDIO_BUFFER_BYTES);
  g_shell.text_buffer = (uint8_t *)malloc(T64L_TEXT_BUFFER_BYTES);
  g_shell.initialized = (g_shell.video_buffer != NULL &&
                         g_shell.audio_buffer != NULL &&
                         g_shell.text_buffer != NULL);
  if (!g_shell.initialized) {
    core_deinit();
  }

  t64l_refresh_environment();
  t64l_log_message(RETRO_LOG_INFO, "retro_init");
}

RETRO_API void retro_deinit(void) {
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
  /* Phase 25 has no audio path; Phase 26 replaces this with the measured rate. */
  info->timing.sample_rate = 0.0;
}

RETRO_API void retro_set_controller_port_device(unsigned port, unsigned device) {
  if (port == 0u) {
    g_shell.controller_device = device;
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
}

RETRO_API void retro_run(void) {
  uint64_t target;
  t64h_status status;
  t64h_step_result result;

  if (!g_shell.loaded || g_shell.machine == NULL || g_shell.terminal ||
      !g_shell.have_pump) {
    return;
  }
  if (g_shell.input_poll != NULL) {
    g_shell.input_poll();
  }
  if (g_shell.input_state != NULL) {
    (void)g_shell.input_state(0u, (unsigned)RETRO_DEVICE_JOYPAD, 0u,
                              (unsigned)RETRO_DEVICE_ID_JOYPAD_A);
  }

  /* One field period per run. Plan 25-05 replaces this with the cumulative
   * rational target ceil(n * 746484375000 / 715909). */
  if (g_shell.tick > UINT64_MAX - T64L_FIELD_TICKS_ONE) {
    g_shell.terminal = true;
    return;
  }
  target = g_shell.tick + T64L_FIELD_TICKS_ONE;
  if (target > UINT64_MAX / T64H_TICK_NS) {
    g_shell.terminal = true;
    return;
  }
  g_shell.clock.now_ns = target * T64H_TICK_NS;

  (void)memset(&result, 0, sizeof result);
  status = t64h_pump_step(&g_shell.pump, UINT64_MAX, &result);
  if (status == T64H_OK || status == T64H_TERMINAL) {
    g_shell.tick = result.tick;
    g_shell.run_index++;
    if (status == T64H_TERMINAL) {
      g_shell.terminal = true;
    }
  } else {
    /* A refused advance, a clock the pump refused or a permanent stall: stop
     * advancing rather than spin. The guest is not moved. */
    g_shell.terminal = true;
  }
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
  admit_status = t64h_admit_content(g_allocator, (const uint8_t *)game->data,
                                    game->size, &machine, profile_id);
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
    core_unload();
    t64l_log_message(RETRO_LOG_INFO, "content unloaded");
  }
}

RETRO_API unsigned retro_get_region(void) {
  return RETRO_REGION_NTSC;
}

RETRO_API void *retro_get_memory_data(unsigned id) {
  (void)id;
  return NULL;
}

RETRO_API size_t retro_get_memory_size(unsigned id) {
  (void)id;
  return 0u;
}
