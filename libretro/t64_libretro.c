/*
 * The Tendies64 libretro module (Phase 25, plan 25-01, LCORE-01/LCORE-02).
 *
 * This plan ships the complete API 1 export surface as documented stubs so the
 * separate project builds and the export/ABI audit can run before any guest
 * behavior exists. Later plans fill the lifecycle, the one-field run and the
 * XRGB8888 video sink.
 *
 * The module owns only the libretro ABI; the static machine stays host-agnostic.
 * No host clock, no sleep, no thread, no window and no file write (guardrail G10).
 */
#include "t64_libretro.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <tendies64/t64_machine.h>

#include "libretro.h"

/* The frontend callbacks and the one static shell instance. Setters store only and
 * never call back; the environment callback must work before retro_init. */
typedef struct {
  retro_environment_t environment;
  retro_video_refresh_t video_refresh;
  retro_audio_sample_t audio_sample;
  retro_audio_sample_batch_t audio_sample_batch;
  retro_input_poll_t input_poll;
  retro_input_state_t input_state;
} t64l_shell;

static t64l_shell g_shell;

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

/* Signature-only scaffolding for the RED test: the real state lands with the
 * implementation in the GREEN step. */
uint64_t t64l_test_run_index(void) { return 0u; }
uint64_t t64l_test_tick(void) { return 0u; }
unsigned t64l_test_controller_device(void) { return 0u; }
const char *t64l_test_profile_id(void) { return ""; }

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

RETRO_API void retro_init(void) {}

RETRO_API void retro_deinit(void) {}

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
  (void)port;
  (void)device;
}

RETRO_API void retro_reset(void) {}

RETRO_API void retro_run(void) {}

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
  (void)game;
  return false;
}

RETRO_API bool retro_load_game_special(unsigned game_type,
                                       const struct retro_game_info *info,
                                       size_t num_info) {
  (void)game_type;
  (void)info;
  (void)num_info;
  return false;
}

RETRO_API void retro_unload_game(void) {}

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
