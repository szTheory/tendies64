/*
 * The headless fake-frontend harness of the Tendies64 libretro module
 * (Phase 25, plan 25-01). It links the module's object library and calls the
 * exact ABI entry points directly, so a failing case points at the module, not
 * at a dynamic loader.
 *
 *   t64_libretro_tests --list-cases
 *   t64_libretro_tests --case NAME [--build DIR]
 *
 * A case with zero checks is a failure. Exit 0 pass, 1 failure, 2 usage or an
 * unknown case.
 */
#include <stdbool.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libretro.h"
#include "t64_libretro.h"
#include "t64_libretro_audio.h"
#include "t64_libretro_video.h"

#include "t64h_content.h"
#include "t64h_sha256.h"

/* ---- checks (copied from host/tests/t64h_tests.c:87-117) ------------------- */

typedef struct {
  unsigned long checks;
  unsigned long failures;
} tally;

#define CHECK(t, condition)                                                    \
  do {                                                                         \
    (t)->checks++;                                                             \
    if (!(condition)) {                                                        \
      (t)->failures++;                                                         \
      (void)fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__,            \
                    #condition);                                               \
    }                                                                          \
  } while (0)

static int report(const char *name, const tally *t) {
  (void)printf("%s: checks=%lu failures=%lu\n", name, t->checks, t->failures);
  return (t->checks == 0ul || t->failures != 0ul) ? 1 : 0;
}

/* ---- the fake frontend ---------------------------------------------------- */

#define T64L_LOG_LINES 16u
#define T64L_LOG_LINE_BYTES 256u
/* 16 digital queries and 4 analog queries per sampled run. */
#define T64L_INPUT_STATE_CALLS 20u

typedef struct {
  unsigned get_can_dupe;
  unsigned set_pixel_format;
  unsigned get_log;
  unsigned get_system_dir;
  unsigned get_save_dir;
  unsigned set_input_descriptors;
  unsigned set_controller_info;
  unsigned descriptor_count;
  unsigned controller_type_count;
  unsigned other;
  bool set_pixel_format_result;
  bool provide_log;
  bool provide_dirs;
  bool controller_has_analog;
  int last_pixel_format;
} fake_env;

static fake_env g_env;
static char g_log_lines[T64L_LOG_LINES][T64L_LOG_LINE_BYTES];
static unsigned g_log_count;
static unsigned g_poll_calls;
static unsigned g_state_calls;
static unsigned g_video_calls;
static const void *g_last_video_data;
static unsigned g_last_video_width;
static unsigned g_last_video_height;
static size_t g_last_video_pitch;

static void RETRO_CALLCONV recording_log(enum retro_log_level level, const char *fmt,
                                         ...) {
  va_list args;

  (void)level;
  /* The frame-progress diagnostic line is not part of the lifecycle log
   * sequence this fake frontend records. */
  if (strstr(fmt, "[libretro] frame ") != NULL) {
    return;
  }
  if (g_log_count >= T64L_LOG_LINES) {
    return;
  }
  va_start(args, fmt);
#if defined(__clang__)
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wformat-nonliteral"
#endif
  (void)vsnprintf(g_log_lines[g_log_count], T64L_LOG_LINE_BYTES, fmt, args);
#if defined(__clang__)
#pragma clang diagnostic pop
#endif
  va_end(args);
  g_log_count++;
}

/* Phase 26 adds one fixed, sanitized observability line ("[libretro] summary
 * …") at each unload/deinit. The phase 25 lifecycle contract still compares the
 * remaining fixed lines in order; the summary line is asserted separately for
 * sanitization (no '/') and is not part of the exact sequence. */
static int log_line_is_summary(const char *line) {
  return strncmp(line, "[libretro] summary ", 19) == 0;
}

static void RETRO_CALLCONV recording_input_poll(void) { g_poll_calls++; }

static int16_t RETRO_CALLCONV recording_input_state(unsigned port, unsigned device,
                                                   unsigned index, unsigned id) {
  (void)port;
  (void)device;
  (void)index;
  (void)id;
  g_state_calls++;
  return 0;
}

static void RETRO_CALLCONV recording_video(const void *data, unsigned width,
                                           unsigned height, size_t pitch) {
  g_video_calls++;
  g_last_video_data = data;
  g_last_video_width = width;
  g_last_video_height = height;
  g_last_video_pitch = pitch;
}

/* A recording audio batch callback: the call count, the frames per call and the
 * running total, so the pacing case can assert one batch per run and the total. */
static unsigned g_audio_batch_calls;
static size_t g_audio_total_frames;
static size_t g_audio_last_frames;

static size_t RETRO_CALLCONV recording_audio_batch(const int16_t *data,
                                                   size_t frames) {
  (void)data;
  g_audio_batch_calls++;
  g_audio_last_frames = frames;
  g_audio_total_frames += frames;
  return frames;
}

static bool fake_environment(unsigned cmd, void *data) {
  switch (cmd) {
    case RETRO_ENVIRONMENT_GET_CAN_DUPE: {
      bool can_dupe = true;

      g_env.get_can_dupe++;
      if (data != NULL) {
        (void)memcpy(data, &can_dupe, sizeof can_dupe);
      }
      return true;
    }
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: {
      int format = -1;

      g_env.set_pixel_format++;
      if (data != NULL) {
        (void)memcpy(&format, data, sizeof format);
      }
      g_env.last_pixel_format = format;
      return g_env.set_pixel_format_result;
    }
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
      g_env.get_log++;
      if (g_env.provide_log && data != NULL) {
        struct retro_log_callback callback;

        (void)memset(&callback, 0, sizeof callback);
        callback.log = recording_log;
        (void)memcpy(data, &callback, sizeof callback);
      }
      return g_env.provide_log;
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY: {
      const char *directory = "/tmp";

      if (cmd == RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY) {
        g_env.get_system_dir++;
      } else {
        g_env.get_save_dir++;
      }
      if (g_env.provide_dirs && data != NULL) {
        (void)memcpy(data, &directory, sizeof directory);
      }
      return g_env.provide_dirs;
    }
    case RETRO_ENVIRONMENT_SET_INPUT_DESCRIPTORS: {
      const struct retro_input_descriptor *rows =
          (const struct retro_input_descriptor *)data;
      unsigned count = 0u;

      g_env.set_input_descriptors++;
      if (rows != NULL) {
        while (rows[count].description != NULL) {
          count++;
        }
      }
      g_env.descriptor_count = count;
      return true;
    }
    case RETRO_ENVIRONMENT_SET_CONTROLLER_INFO: {
      const struct retro_controller_info *ports =
          (const struct retro_controller_info *)data;

      g_env.set_controller_info++;
      if (ports != NULL && ports[0].types != NULL) {
        unsigned i;

        g_env.controller_type_count = ports[0].num_types;
        for (i = 0u; i < ports[0].num_types; i++) {
          if (ports[0].types[i].id == (unsigned)RETRO_DEVICE_ANALOG) {
            g_env.controller_has_analog = true;
          }
        }
      }
      return true;
    }
    default:
      g_env.other++;
      return false;
  }
}

#define T64L_FIXTURE_PATH "build/fixtures/phase12-title-s32k.z64"
#define T64L_INFO_PATH "libretro/tendies64_libretro.info"

static uint8_t *read_fixture_path(const char *path, size_t *length_out) {
  FILE *file = fopen(path, "rb");
  long size;
  uint8_t *bytes;

  if (file == NULL) {
    return NULL;
  }
  if (fseek(file, 0L, SEEK_END) != 0 || (size = ftell(file)) <= 0L ||
      fseek(file, 0L, SEEK_SET) != 0) {
    (void)fclose(file);
    return NULL;
  }
  bytes = (uint8_t *)malloc((size_t)size);
  if (bytes == NULL || fread(bytes, 1u, (size_t)size, file) != (size_t)size) {
    free(bytes);
    (void)fclose(file);
    return NULL;
  }
  (void)fclose(file);
  *length_out = (size_t)size;
  return bytes;
}

static uint8_t *read_fixture(size_t *length_out) {
  return read_fixture_path(T64L_FIXTURE_PATH, length_out);
}

/* The unquoted value of a KEY = "value" line, or false when the key is absent. */
static bool info_value(const char *text, const char *key, char *out,
                       size_t capacity) {
  const char *at = text;
  const size_t key_length = strlen(key);

  if (capacity == 0u) {
    return false;
  }
  while (at != NULL && *at != '\0') {
    const char *newline = strchr(at, '\n');
    const size_t line_length =
        newline != NULL ? (size_t)(newline - at) : strlen(at);
    const char *equals = (const char *)memchr(at, '=', line_length);

    if (equals != NULL) {
      size_t key_end = (size_t)(equals - at);
      const char *value = equals + 1;
      size_t value_length =
          newline != NULL ? (size_t)(newline - value) : strlen(value);

      while (key_end > 0u && (at[key_end - 1u] == ' ' || at[key_end - 1u] == '\t')) {
        key_end--;
      }
      if (key_end == key_length && memcmp(at, key, key_length) == 0) {
        while (value_length > 0u &&
               (value[0] == ' ' || value[0] == '\t')) {
          value++;
          value_length--;
        }
        if (value_length >= 2u && value[0] == '"' &&
            value[value_length - 1u] == '"') {
          value++;
          value_length -= 2u;
        }
        if (value_length >= capacity) {
          value_length = capacity - 1u;
        }
        (void)memcpy(out, value, value_length);
        out[value_length] = '\0';
        return true;
      }
    }
    at = newline != NULL ? newline + 1 : NULL;
  }
  return false;
}

/* ---- cases ---------------------------------------------------------------- */

static int case_abi_version(void) {
  tally t = {0ul, 0ul};
  struct retro_system_info first;
  struct retro_system_info second;

  CHECK(&t, retro_api_version() == (unsigned)RETRO_API_VERSION);

  (void)memset(&first, 0, sizeof first);
  retro_get_system_info(&first);
  CHECK(&t, first.library_name != NULL &&
                strcmp(first.library_name, "Tendies64") == 0);
  CHECK(&t, first.library_version != NULL &&
                strcmp(first.library_version, t64_build_identity()) == 0);
  CHECK(&t, first.valid_extensions != NULL &&
                strcmp(first.valid_extensions, "z64|n64|v64") == 0);
  CHECK(&t, first.need_fullpath == false);
  CHECK(&t, first.block_extract == false);

  (void)memset(&second, 0, sizeof second);
  retro_get_system_info(&second);
  CHECK(&t, first.library_name == second.library_name);
  CHECK(&t, first.library_version == second.library_version);
  CHECK(&t, first.valid_extensions == second.valid_extensions);

  return report("libretro.abi.version", &t);
}

/* ---- static identity, A/V, unsupported surface and environment ------------ */

static int case_abi_system_info(void) {
  tally t = {0ul, 0ul};
  struct retro_system_info first;
  struct retro_system_info second;

  CHECK(&t, retro_api_version() == (unsigned)RETRO_API_VERSION);
  (void)memset(&first, 0, sizeof first);
  retro_get_system_info(&first);
  CHECK(&t, first.library_name != NULL &&
                strcmp(first.library_name, "Tendies64") == 0);
  CHECK(&t, first.library_version != NULL &&
                strcmp(first.library_version, t64_build_identity()) == 0);
  CHECK(&t, first.valid_extensions != NULL &&
                strcmp(first.valid_extensions, "z64|n64|v64") == 0);
  CHECK(&t, first.need_fullpath == false);
  CHECK(&t, first.block_extract == false);

  (void)memset(&second, 0, sizeof second);
  retro_get_system_info(&second);
  CHECK(&t, first.library_name == second.library_name);
  CHECK(&t, first.library_version == second.library_version);
  CHECK(&t, first.valid_extensions == second.valid_extensions);

  return report("libretro.abi.system-info", &t);
}

static int case_abi_av_info(void) {
  tally t = {0ul, 0ul};
  struct retro_system_av_info info;

  (void)memset(&info, 0, sizeof info);
  retro_get_system_av_info(&info);
  CHECK(&t, info.geometry.base_width == 320u);
  CHECK(&t, info.geometry.base_height == 240u);
  CHECK(&t, info.geometry.max_width == 320u);
  CHECK(&t, info.geometry.max_height == 240u);
  CHECK(&t, info.geometry.aspect_ratio == 4.0f / 3.0f);
  CHECK(&t, info.timing.fps == 2863636.0 / 47775.0);
  /* Phase 26: the exact authored-guest rational 48,681,812 / 1,104. */
  CHECK(&t, info.timing.sample_rate == (float)(48681812.0 / 1104.0));
  CHECK(&t, info.timing.sample_rate > 44095.8442 - 0.001);
  CHECK(&t, info.timing.sample_rate < 44095.8442 + 0.001);

  return report("libretro.abi.av-info", &t);
}

static int case_abi_unsupported(void) {
  tally t = {0ul, 0ul};

  CHECK(&t, retro_serialize_size() == 0u);
  CHECK(&t, retro_serialize(NULL, 0u) == false);
  CHECK(&t, retro_unserialize(NULL, 0u) == false);
  CHECK(&t, retro_load_game_special(0u, NULL, 0u) == false);

  retro_cheat_reset();
  retro_cheat_set(0u, true, "00000000");
  CHECK(&t, retro_get_memory_data(RETRO_MEMORY_SAVE_RAM) == NULL);
  CHECK(&t, retro_get_memory_size(RETRO_MEMORY_SAVE_RAM) == 0u);
  CHECK(&t, retro_get_region() == (unsigned)RETRO_REGION_NTSC);

  return report("libretro.abi.unsupported", &t);
}

static int case_abi_env(void) {
  tally t = {0ul, 0ul};
  bool can_dupe = false;
  unsigned unknown_before;
  struct retro_game_info info;
  uint8_t *bytes = NULL;
  size_t length = 0u;
  FILE *file;
  char text[128];
  size_t read_bytes = 0u;

  /* A NULL environment callback makes every query false without a crash. */
  retro_set_environment(NULL);
  CHECK(&t, t64l_test_environment((unsigned)RETRO_ENVIRONMENT_GET_CAN_DUPE,
                                  &can_dupe) == false);
  CHECK(&t, t64l_test_environment(999u, NULL) == false);

  (void)memset(&g_env, 0, sizeof g_env);
  g_env.set_pixel_format_result = true;
  g_env.provide_log = false;
  g_env.provide_dirs = true;
  retro_set_environment(fake_environment);

  retro_init();
  CHECK(&t, g_env.get_can_dupe == 1u);
  CHECK(&t, g_env.get_log == 1u);
  CHECK(&t, g_env.get_system_dir == 1u);
  CHECK(&t, g_env.get_save_dir == 1u);

  /* An unknown command answers false and never reaches the frontend. */
  unknown_before = g_env.other;
  CHECK(&t, t64l_test_environment(999u, NULL) == false);
  CHECK(&t, g_env.other == unknown_before);
  CHECK(&t, t64l_test_environment((unsigned)RETRO_ENVIRONMENT_GET_CAN_DUPE,
                                  &can_dupe) == true);
  CHECK(&t, can_dupe == true);

  /* SET_PIXEL_FORMAT requests XRGB8888; a refusal disables video. */
  bytes = read_fixture(&length);
  CHECK(&t, bytes != NULL);
  CHECK(&t, length > 0u);
  (void)memset(&info, 0, sizeof info);
  info.data = bytes;
  info.size = length;

  g_env.set_pixel_format_result = false;
  CHECK(&t, retro_load_game(&info) == true);
  CHECK(&t, g_env.set_pixel_format == 1u);
  CHECK(&t, g_env.last_pixel_format == (int)RETRO_PIXEL_FORMAT_XRGB8888);
  CHECK(&t, t64l_test_video_enabled() == false);

  /* Load advertises the controller types (including ANALOG) and emits the
   * enumerated descriptor array; both commands are on the allow-list. */
  CHECK(&t, g_env.set_controller_info == 1u);
  CHECK(&t, g_env.controller_type_count == 2u);
  CHECK(&t, g_env.controller_has_analog == true);
  CHECK(&t, g_env.set_input_descriptors == 1u);
  CHECK(&t, g_env.descriptor_count == T64L_INPUT_DESCRIPTOR_COUNT);
  CHECK(&t, g_env.descriptor_count == 14u);

  /* The port-0 device is stored, a device change re-emits the descriptors and a
   * non-zero port is ignored. */
  retro_set_controller_port_device(0u, (unsigned)RETRO_DEVICE_ANALOG);
  CHECK(&t, t64l_test_controller_device() == (unsigned)RETRO_DEVICE_ANALOG);
  CHECK(&t, g_env.set_input_descriptors == 2u);
  retro_set_controller_port_device(1u, (unsigned)RETRO_DEVICE_JOYPAD);
  CHECK(&t, t64l_test_controller_device() == (unsigned)RETRO_DEVICE_ANALOG);
  CHECK(&t, g_env.set_input_descriptors == 2u);

  retro_unload_game();
  CHECK(&t, t64l_test_controller_device() == (unsigned)RETRO_DEVICE_ANALOG);

  g_env.set_pixel_format_result = true;
  CHECK(&t, retro_load_game(&info) == true);
  CHECK(&t, g_env.set_pixel_format == 2u);
  CHECK(&t, t64l_test_video_enabled() == true);
  CHECK(&t, g_env.set_controller_info == 3u);
  CHECK(&t, g_env.set_input_descriptors == 3u);
  retro_unload_game();
  free(bytes);

  /* No log interface cached: each boundary writes one fixed line to stderr. */
  CHECK(&t, freopen("build/libretro-stderr-fallback.log", "w", stderr) != NULL);
  retro_init();
  retro_deinit();
  (void)fflush(stderr);
  CHECK(&t, freopen("/dev/null", "w", stderr) != NULL);

  file = fopen("build/libretro-stderr-fallback.log", "rb");
  CHECK(&t, file != NULL);
  if (file != NULL) {
    read_bytes = fread(text, 1u, sizeof text - 1u, file);
    text[read_bytes] = '\0';
    (void)fclose(file);
    CHECK(&t, read_bytes > 0u);
    CHECK(&t, strcmp(text, "[libretro] retro_init\n[libretro] retro_deinit\n") ==
                  0);
    CHECK(&t, strchr(text, '/') == NULL);
  }

  return report("libretro.abi.env", &t);
}

/* ---- the .info contract --------------------------------------------------- */

/*
 * The parser-visible keys of RetroArch 1.22.2 that are deliberately omitted here,
 * each with its reason:
 *   permissions                 the core exposes no permission/entitlement flags
 *   database                    the local-only profiles have no database entry
 *   notes                       no free-form notes; unsupported surfaces are in code
 *   required_hw_api             software video only; no GPU API is required
 *   single_purpose              content is a cartridge image, not a subsystem
 *   database_match_archive_member  no database
 *   savestate_features          save states are unsupported
 * The functional need_fullpath switch is the retro_system_info field, not an .info
 * key; RetroArch 1.22.2 does not parse needs_fullpath.
 */
static int case_info_fields(void) {
  tally t = {0ul, 0ul};
  struct retro_system_info info;
  FILE *file = fopen(T64L_INFO_PATH, "rb");
  char *text = NULL;
  char value[128];
  long file_size = 0L;
  size_t length = 0u;
  static const char *const present_keys[] = {
      "display_name",     "display_version", "corename",   "systemname",
      "systemid",         "manufacturer",    "authors",    "license",
      "categories",       "description",     "is_experimental"};
  static const char *const omitted_keys[] = {
      "permissions", "database", "notes", "required_hw_api", "single_purpose",
      "database_match_archive_member", "savestate_features"};
  size_t i;

  CHECK(&t, file != NULL);
  if (file != NULL) {
    if (fseek(file, 0L, SEEK_END) == 0 && (file_size = ftell(file)) > 0L &&
        fseek(file, 0L, SEEK_SET) == 0) {
      length = (size_t)file_size;
      text = (char *)malloc(length + 1u);
      CHECK(&t, text != NULL);
      if (text != NULL) {
        CHECK(&t, fread(text, 1u, length, file) == length);
        text[length] = '\0';
      }
    } else {
      CHECK(&t, false);
    }
    (void)fclose(file);
  }
  CHECK(&t, text != NULL);
  if (text == NULL) {
    return report("libretro.info.fields", &t);
  }

  (void)memset(&info, 0, sizeof info);
  retro_get_system_info(&info);

  /* The .info shares the module base name; this literal path is that basename. */
  CHECK(&t, strcmp(T64L_INFO_PATH, "libretro/tendies64_libretro.info") == 0);

  /* supported_extensions is byte-equal to the struct's valid_extensions. */
  CHECK(&t, info_value(text, "supported_extensions", value, sizeof value));
  CHECK(&t, info.valid_extensions != NULL &&
                strcmp(value, info.valid_extensions) == 0);
  CHECK(&t, strcmp(value, "z64|n64|v64") == 0);

  CHECK(&t, info_value(text, "display_name", value, sizeof value));
  CHECK(&t, strcmp(value, "Tendies64") == 0);
  CHECK(&t, info.library_name != NULL && strcmp(value, info.library_name) == 0);

  CHECK(&t, info_value(text, "systemid", value, sizeof value));
  CHECK(&t, strcmp(value, "nintendo_64") == 0);

  CHECK(&t, info_value(text, "savestate", value, sizeof value));
  CHECK(&t, strcmp(value, "false") == 0);
  CHECK(&t, info_value(text, "libretro_saves", value, sizeof value));
  CHECK(&t, strcmp(value, "true") == 0);
  CHECK(&t, info_value(text, "input_descriptors", value, sizeof value));
  CHECK(&t, strcmp(value, "true") == 0);
  CHECK(&t, info_value(text, "needs_fullpath", value, sizeof value));
  CHECK(&t, strcmp(value, "false") == 0);
  /* The functional switch is the struct field. */
  CHECK(&t, info.need_fullpath == false);

  for (i = 0u; i < sizeof present_keys / sizeof present_keys[0]; i++) {
    CHECK(&t, info_value(text, present_keys[i], value, sizeof value));
    CHECK(&t, value[0] != '\0');
  }
  for (i = 0u; i < sizeof omitted_keys / sizeof omitted_keys[0]; i++) {
    CHECK(&t, info_value(text, omitted_keys[i], value, sizeof value) == false);
  }

  free(text);
  return report("libretro.info.fields", &t);
}

/* ---- header provenance ---------------------------------------------------- */

#define T64L_HEADER_PATH "libretro/libretro.h"
#define T64L_HEADER_SHA256                                                     \
  "469b0fbe2919ca9f5372b48a94ff8af51f70ee00c364798ec70670ecf6b7f9da"

static bool contains_text(const unsigned char *bytes, size_t length,
                          const char *needle) {
  const size_t n = strlen(needle);
  size_t i;

  if (n == 0u) {
    return true;
  }
  for (i = 0u; i + n <= length; i++) {
    if (memcmp(bytes + i, needle, n) == 0) {
      return true;
    }
  }
  return false;
}

static int case_header_provenance(void) {
  tally t = {0ul, 0ul};
  FILE *file = fopen(T64L_HEADER_PATH, "rb");
  unsigned char *bytes = NULL;
  long file_size = 0L;
  size_t length = 0u;
  size_t offset = 0u;
  size_t first_twenty = 0u;
  unsigned newlines = 0u;
  size_t i;

  CHECK(&t, file != NULL);
  if (file != NULL) {
    if (fseek(file, 0L, SEEK_END) == 0 && (file_size = ftell(file)) > 0L &&
        fseek(file, 0L, SEEK_SET) == 0) {
      length = (size_t)file_size;
      bytes = (unsigned char *)malloc(length);
      CHECK(&t, bytes != NULL);
      if (bytes != NULL) {
        CHECK(&t, fread(bytes, 1u, length, file) == length);
      }
    } else {
      CHECK(&t, false);
    }
    (void)fclose(file);
  }

  if (bytes != NULL) {
    char hex[T64H_SHA256_HEX_SIZE];
    unsigned char digest[T64H_SHA256_SIZE];

    /* Skip exactly the two prepended SPDX lines; the rest must be the upstream body. */
    for (i = 0u; i < length && newlines < 2u; i++) {
      if (bytes[i] == (unsigned char)'\n') {
        newlines++;
        if (newlines == 2u) {
          offset = i + 1u;
        }
      }
    }
    CHECK(&t, newlines == 2u);
    if (newlines == 2u) {
      t64h_sha256(bytes + offset, length - offset, digest);
      t64h_sha256_hex(digest, hex);
      CHECK(&t, strcmp(hex, T64L_HEADER_SHA256) == 0);
    }

    /* Both SPDX lines must sit inside the first 20 lines. */
    newlines = 0u;
    first_twenty = length;
    for (i = 0u; i < length; i++) {
      if (bytes[i] == (unsigned char)'\n') {
        newlines++;
        if (newlines == 20u) {
          first_twenty = i;
          break;
        }
      }
    }
    CHECK(&t, contains_text(bytes, first_twenty, "SPDX-License-Identifier: MIT"));
    CHECK(&t, contains_text(bytes, first_twenty,
                            "SPDX-FileCopyrightText: Copyright (C) 2010-2024 The RetroArch team"));
    free(bytes);
  }

  return report("libretro.header.provenance", &t);
}

/* ---- load and one-field run ----------------------------------------------- */

static int case_load_run(void) {
  tally t = {0ul, 0ul};
  struct retro_game_info info;
  uint8_t *bytes = NULL;
  size_t length = 0u;
  static const char *const expected[] = {
      "[libretro] retro_init\n",   "[libretro] content loaded\n",
      "[libretro] content unloaded\n", "[libretro] content loaded\n",
      "[libretro] content unloaded\n", "[libretro] retro_deinit\n"};
  size_t i;

  (void)memset(&g_env, 0, sizeof g_env);
  g_env.set_pixel_format_result = true;
  g_env.provide_log = true;
  g_env.provide_dirs = true;
  g_log_count = 0u;
  g_poll_calls = 0u;
  g_state_calls = 0u;
  g_video_calls = 0u;

  retro_set_environment(fake_environment);
  retro_set_input_poll(recording_input_poll);
  retro_set_input_state(recording_input_state);
  retro_set_video_refresh(recording_video);

  retro_init();
  CHECK(&t, g_log_count == 1u);
  CHECK(&t, g_env.get_can_dupe == 1u);
  CHECK(&t, g_env.get_log == 1u);
  CHECK(&t, g_env.get_system_dir == 1u);
  CHECK(&t, g_env.get_save_dir == 1u);

  /* Before load: no advance and no callback. */
  retro_run();
  CHECK(&t, g_poll_calls == 0u);
  CHECK(&t, g_video_calls == 0u);

  CHECK(&t, retro_load_game(NULL) == false);
  CHECK(&t, t64l_test_run_index() == 0u);
  CHECK(&t, t64l_test_tick() == 0u);

  bytes = read_fixture(&length);
  CHECK(&t, bytes != NULL);
  CHECK(&t, length > 0u);

  (void)memset(&info, 0, sizeof info);
  info.path = "an-ignored-path";
  info.data = bytes;
  info.size = length;
  CHECK(&t, retro_load_game(&info) == true);
  CHECK(&t, strcmp(t64l_test_profile_id(), T64H_DEMO_PROFILE_ID) == 0);
  CHECK(&t, g_env.set_pixel_format == 1u);
  CHECK(&t, g_log_count == 2u);

  /* One run advances exactly the first field period. */
  retro_run();
  CHECK(&t, g_poll_calls == 1u);
  CHECK(&t, g_state_calls == T64L_INPUT_STATE_CALLS);
  CHECK(&t, t64l_test_run_index() == 1u);
  CHECK(&t, t64l_test_tick() == UINT64_C(1042709));
  CHECK(&t, g_video_calls == 0u);

  retro_reset();
  CHECK(&t, t64l_test_run_index() == 0u);
  CHECK(&t, t64l_test_tick() == 0u);
  retro_set_controller_port_device(0u, (unsigned)RETRO_DEVICE_JOYPAD);
  CHECK(&t, t64l_test_controller_device() == (unsigned)RETRO_DEVICE_JOYPAD);
  retro_set_controller_port_device(1u, (unsigned)RETRO_DEVICE_ANALOG);
  CHECK(&t, t64l_test_controller_device() == (unsigned)RETRO_DEVICE_JOYPAD);

  retro_unload_game();
  CHECK(&t, g_log_count == 4u);

  /* A loaded instance with NULL input callbacks must run without a callback. */
  retro_set_input_poll(NULL);
  retro_set_input_state(NULL);
  CHECK(&t, retro_load_game(&info) == true);
  CHECK(&t, g_log_count == 5u);
  retro_run();
  CHECK(&t, g_poll_calls == 1u);
  CHECK(&t, g_state_calls == T64L_INPUT_STATE_CALLS);
  CHECK(&t, t64l_test_tick() == UINT64_C(1042709));

  retro_unload_game();
  CHECK(&t, g_log_count == 7u);
  retro_deinit();
  CHECK(&t, g_log_count == 8u);

  /* After deinit: no advance. */
  retro_run();
  CHECK(&t, t64l_test_tick() == 0u);

  /* Exactly one fixed, sanitized line per lifecycle boundary (D-15), with the
   * phase 26 summary line filtered out of the exact sequence. */
  {
    size_t n = 0u;
    for (i = 0u; i < (size_t)g_log_count && i < T64L_LOG_LINES; i++) {
      CHECK(&t, strchr(g_log_lines[i], '/') == NULL);
      if (log_line_is_summary(g_log_lines[i])) {
        continue;
      }
      CHECK(&t, n < sizeof expected / sizeof expected[0]);
      if (n < sizeof expected / sizeof expected[0]) {
        CHECK(&t, strcmp(g_log_lines[i], expected[n]) == 0);
        CHECK(&t, strlen(g_log_lines[i]) < 32u);
      }
      n++;
    }
    CHECK(&t, n == (unsigned)(sizeof expected / sizeof expected[0]));
  }

  free(bytes);
  return report("libretro.load.run", &t);
}

/* ---- before-init and after-deinit safety matrix --------------------------- */

/* A ledger allocator around the shared aligned allocator, so the safety case can
 * assert that a refused or ignored lifecycle call allocates nothing. */
typedef struct {
  unsigned long allocate_calls;
  unsigned long release_calls;
  unsigned long outstanding;
} ledger_counts;

static ledger_counts g_ledger;

static bool ledger_allocate(void *context, size_t size, size_t alignment,
                            t64_host_storage *out) {
  bool ok;

  g_ledger.allocate_calls++;
  ok = t64h_allocate(context, size, alignment, out);
  if (ok) {
    g_ledger.outstanding++;
  }
  return ok;
}

static void ledger_release(void *context, t64_host_storage storage) {
  if (storage.data != NULL) {
    g_ledger.release_calls++;
    g_ledger.outstanding--;
  }
  t64h_release(context, storage);
}

static const t64_host_allocator g_ledger_allocator =
    T64_HOST_ALLOCATOR_INIT(ledger_allocate, ledger_release, NULL);

static ledger_counts ledger_now(void) {
  ledger_counts counts;

  counts.allocate_calls = g_ledger.allocate_calls;
  counts.release_calls = g_ledger.release_calls;
  counts.outstanding = g_ledger.outstanding;
  return counts;
}

static bool ledger_unchanged(const ledger_counts *before, const ledger_counts *after) {
  return before->allocate_calls == after->allocate_calls &&
         before->release_calls == after->release_calls &&
         before->outstanding == after->outstanding;
}

/* Calls every listed entry point once. Used both before init and after deinit:
 * each call must be a safe no-op that allocates nothing and calls no callback. */
static void call_every_entry_point(tally *t, const ledger_counts *before) {
  ledger_counts after;

  retro_set_environment(fake_environment);
  retro_set_video_refresh(recording_video);
  retro_set_audio_sample(NULL);
  retro_set_audio_sample_batch(NULL);
  retro_set_input_poll(recording_input_poll);
  retro_set_input_state(recording_input_state);
  retro_set_controller_port_device(0u, (unsigned)RETRO_DEVICE_JOYPAD);
  retro_unload_game();
  retro_deinit();
  retro_run();
  retro_reset();
  CHECK(t, retro_load_game(NULL) == false);
  after = ledger_now();
  CHECK(t, ledger_unchanged(before, &after));
  CHECK(t, t64l_test_loaded() == false);
  CHECK(t, t64l_test_profile_id()[0] == '\0');
  CHECK(t, t64l_test_run_index() == 0u);
  CHECK(t, t64l_test_tick() == 0u);
}

static int case_lifecycle_safe(void) {
  tally t = {0ul, 0ul};
  ledger_counts before;
  struct retro_game_info info;
  struct retro_system_info system_info;
  struct retro_system_av_info av_info;
  uint8_t *bytes = NULL;
  size_t length = 0u;

  (void)memset(&g_env, 0, sizeof g_env);
  g_env.set_pixel_format_result = true;
  g_env.provide_log = true;
  g_env.provide_dirs = true;
  g_log_count = 0u;
  g_poll_calls = 0u;
  g_state_calls = 0u;
  g_video_calls = 0u;
  (void)memset(&g_ledger, 0, sizeof g_ledger);
  t64l_test_set_allocator(&g_ledger_allocator);

  /* The read-only queries are safe before init and answer the static values. */
  CHECK(&t, retro_api_version() == (unsigned)RETRO_API_VERSION);
  retro_get_system_info(NULL);
  (void)memset(&system_info, 0, sizeof system_info);
  retro_get_system_info(&system_info);
  CHECK(&t, system_info.library_name != NULL &&
                strcmp(system_info.library_name, "Tendies64") == 0);
  retro_get_system_av_info(NULL);
  (void)memset(&av_info, 0, sizeof av_info);
  retro_get_system_av_info(&av_info);
  CHECK(&t, av_info.geometry.base_width == 320u);
  CHECK(&t, av_info.geometry.base_height == 240u);
  CHECK(&t, retro_get_region() == (unsigned)RETRO_REGION_NTSC);

  /* Every listed entry point before init: no load, no allocation, no callback. */
  before = ledger_now();
  call_every_entry_point(&t, &before);
  CHECK(&t, g_poll_calls == 0u);
  CHECK(&t, g_state_calls == 0u);
  CHECK(&t, g_video_calls == 0u);
  CHECK(&t, g_env.set_pixel_format == 0u);
  CHECK(&t, g_env.get_can_dupe == 0u);
  CHECK(&t, g_env.other == 0u);

  /* A full cycle, then the same matrix after deinit. */
  retro_init();
  bytes = read_fixture(&length);
  CHECK(&t, bytes != NULL);
  if (bytes == NULL) {
    t64l_test_set_allocator(NULL);
    return report("libretro.lifecycle.safe", &t);
  }
  (void)memset(&info, 0, sizeof info);
  info.data = bytes;
  info.size = length;
  CHECK(&t, retro_load_game(&info) == true);
  CHECK(&t, t64l_test_loaded() == true);
  retro_run();
  CHECK(&t, t64l_test_run_index() == 1u);
  retro_unload_game();
  CHECK(&t, t64l_test_loaded() == false);
  retro_deinit();
  CHECK(&t, t64l_test_loaded() == false);

  g_poll_calls = 0u;
  g_state_calls = 0u;
  g_video_calls = 0u;
  before = ledger_now();
  call_every_entry_point(&t, &before);
  CHECK(&t, g_poll_calls == 0u);
  CHECK(&t, g_state_calls == 0u);
  CHECK(&t, g_video_calls == 0u);
  CHECK(&t, g_ledger.outstanding == 0ul);

  /* Pre-init and post-deinit calls record at least one check per entry point. */
  CHECK(&t, t.checks > 12ul);

  t64l_test_set_allocator(NULL);
  free(bytes);
  return report("libretro.lifecycle.safe", &t);
}

/* ---- reload after unload --------------------------------------------------- */

static int case_lifecycle_reload(void) {
  tally t = {0ul, 0ul};
  struct retro_game_info info;
  uint8_t *bytes = NULL;
  size_t length = 0u;
  static const char *const expected[] = {
      "[libretro] retro_init\n",       "[libretro] content loaded\n",
      "[libretro] content unloaded\n", "[libretro] content loaded\n",
      "[libretro] content unloaded\n", "[libretro] retro_deinit\n",
      "[libretro] retro_deinit\n"};
  size_t i;

  (void)memset(&g_env, 0, sizeof g_env);
  g_env.set_pixel_format_result = true;
  g_env.provide_log = true;
  g_env.provide_dirs = true;
  g_log_count = 0u;
  g_poll_calls = 0u;
  g_state_calls = 0u;
  g_video_calls = 0u;

  retro_set_environment(fake_environment);
  retro_set_input_poll(recording_input_poll);
  retro_set_input_state(recording_input_state);
  retro_set_video_refresh(recording_video);

  bytes = read_fixture(&length);
  CHECK(&t, bytes != NULL);
  CHECK(&t, length > 0u);
  if (bytes == NULL) {
    return report("libretro.lifecycle.reload", &t);
  }
  (void)memset(&info, 0, sizeof info);
  info.data = bytes;
  info.size = length;

  retro_init();
  CHECK(&t, g_log_count == 1u);

  /* First load: a clean run origin. */
  CHECK(&t, retro_load_game(&info) == true);
  CHECK(&t, strcmp(t64l_test_profile_id(), T64H_DEMO_PROFILE_ID) == 0);
  CHECK(&t, t64l_test_run_index() == 0u);
  CHECK(&t, t64l_test_tick() == 0u);
  retro_run();
  retro_run();
  retro_run();
  CHECK(&t, t64l_test_run_index() == 3u);
  CHECK(&t, t64l_test_tick() == UINT64_C(3128126)); /* ceil(3 * field) */
  retro_unload_game();

  /* Unload clears the run and load state but keeps the init buffers. */
  CHECK(&t, t64l_test_run_index() == 0u);
  CHECK(&t, t64l_test_tick() == 0u);
  CHECK(&t, t64l_test_profile_id()[0] == '\0');
  retro_run();
  CHECK(&t, t64l_test_run_index() == 0u);

  /* Reload without deinit: a fresh machine and a clean run origin. */
  CHECK(&t, retro_load_game(&info) == true);
  CHECK(&t, strcmp(t64l_test_profile_id(), T64H_DEMO_PROFILE_ID) == 0);
  CHECK(&t, t64l_test_run_index() == 0u);
  CHECK(&t, t64l_test_tick() == 0u);
  retro_run();
  CHECK(&t, t64l_test_run_index() == 1u);
  CHECK(&t, t64l_test_tick() == UINT64_C(1042709));
  retro_unload_game();
  retro_deinit();

  /* After deinit: no advance, no callback, and a second deinit is safe. */
  g_poll_calls = 0u;
  g_state_calls = 0u;
  retro_run();
  CHECK(&t, t64l_test_run_index() == 0u);
  CHECK(&t, t64l_test_tick() == 0u);
  CHECK(&t, g_poll_calls == 0u);
  CHECK(&t, g_state_calls == 0u);
  retro_deinit();
  CHECK(&t, g_log_count == 9u);

  {
    size_t n = 0u;
    for (i = 0u; i < (size_t)g_log_count && i < T64L_LOG_LINES; i++) {
      CHECK(&t, strchr(g_log_lines[i], '/') == NULL);
      if (log_line_is_summary(g_log_lines[i])) {
        continue;
      }
      CHECK(&t, n < sizeof expected / sizeof expected[0]);
      if (n < sizeof expected / sizeof expected[0]) {
        CHECK(&t, strcmp(g_log_lines[i], expected[n]) == 0);
      }
      n++;
    }
    CHECK(&t, n == (unsigned)(sizeof expected / sizeof expected[0]));
  }

  free(bytes);
  return report("libretro.lifecycle.reload", &t);
}

/* ---- failed loads and content admission ----------------------------------- */

#define T64L_RETAIL_FIXTURE_PATH "build/fixtures/retail-milestone.z64"
#define T64L_UNSUPPORTED_FIXTURE_PATH "build/fixtures/lifecycle-unsupported.bin"
#define T64L_UNSUPPORTED_FIXTURE_BYTES 64u
#define T64L_REFUSAL_LABEL "[libretro] the machine refused the ROM\n"

/* Author an unsupported fixture under the ignored build tree: 64 bytes of 0xa5,
 * which no shipped profile admits. The test owns the file; the core never writes. */
static uint8_t *write_unsupported_fixture(size_t *length_out) {
  FILE *file = fopen(T64L_UNSUPPORTED_FIXTURE_PATH, "wb");
  uint8_t *bytes = (uint8_t *)malloc(T64L_UNSUPPORTED_FIXTURE_BYTES);

  if (file == NULL || bytes == NULL) {
    free(bytes);
    if (file != NULL) {
      (void)fclose(file);
    }
    return NULL;
  }
  (void)memset(bytes, 0xa5, T64L_UNSUPPORTED_FIXTURE_BYTES);
  if (fwrite(bytes, 1u, T64L_UNSUPPORTED_FIXTURE_BYTES, file) !=
      T64L_UNSUPPORTED_FIXTURE_BYTES) {
    (void)fclose(file);
    free(bytes);
    return NULL;
  }
  (void)fclose(file);
  *length_out = T64L_UNSUPPORTED_FIXTURE_BYTES;
  return bytes;
}

/* The allocate calls one t64_machine_create for profile_id makes, measured with
 * the same ledger allocator admission uses. */
static unsigned long profile_create_allocations(const char *profile_id) {
  const t64_profile_descriptor *profile = NULL;
  t64_machine *machine = NULL;
  ledger_counts start;
  unsigned long calls = 0ul;

  if (t64_profile_lookup(profile_id, &profile) != T64_STATUS_OK ||
      profile == NULL) {
    return 0ul;
  }
  start = ledger_now();
  if (t64_machine_create(
          &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(
              &g_ledger_allocator, profile),
          &machine) == T64_STATUS_OK) {
    calls = g_ledger.allocate_calls - start.allocate_calls;
    t64_machine_destroy(machine);
  }
  return calls;
}

/* True when the log holds exactly one line equal to label. */
static bool log_has_exactly_once(const char *label) {
  unsigned count = 0u;
  unsigned i;

  for (i = 0u; i < g_log_count && i < T64L_LOG_LINES; i++) {
    if (strcmp(g_log_lines[i], label) == 0) {
      count++;
    }
  }
  return count == 1u;
}

static void reset_recording(fake_env *env) {
  (void)memset(env, 0, sizeof *env);
  env->set_pixel_format_result = true;
  env->provide_log = true;
  env->provide_dirs = true;
  g_log_count = 0u;
  g_poll_calls = 0u;
  g_state_calls = 0u;
  g_video_calls = 0u;
  (void)memset(&g_ledger, 0, sizeof g_ledger);
}

static int case_lifecycle_failed_load(void) {
  tally t = {0ul, 0ul};
  struct retro_game_info info;
  uint8_t *title = NULL;
  uint8_t *unsupported = NULL;
  size_t title_length = 0u;
  size_t unsupported_length = 0u;
  size_t oversize = (size_t)T64H_MAX_CONTENT_BYTES + 1u;
  uint8_t *oversized = NULL;
  uint8_t byte = 0u;
  ledger_counts start;

  reset_recording(&g_env);
  t64l_test_set_allocator(&g_ledger_allocator);
  retro_set_environment(fake_environment);

  retro_init();
  (void)memset(&info, 0, sizeof info);

  /* Zero length is refused before any admission: no allocation, no machine. */
  start = ledger_now();
  info.data = &byte;
  info.size = 0u;
  CHECK(&t, retro_load_game(&info) == false);
  CHECK(&t, g_ledger.allocate_calls == start.allocate_calls);
  CHECK(&t, t64l_test_loaded() == false);
  CHECK(&t, t64l_test_profile_id()[0] == '\0');

  /* One byte over the 64 MiB bound is refused before any allocation. */
  oversized = (uint8_t *)malloc(oversize);
  CHECK(&t, oversized != NULL);
  if (oversized != NULL) {
    (void)memset(oversized, 0, oversize);
    info.data = oversized;
    info.size = oversize;
    CHECK(&t, retro_load_game(&info) == false);
    CHECK(&t, g_ledger.allocate_calls == start.allocate_calls);
    CHECK(&t, t64l_test_loaded() == false);
    CHECK(&t, t64l_test_profile_id()[0] == '\0');
    free(oversized);
  }

  /* An authored unsupported fixture is a final refusal with the existing label. */
  g_log_count = 0u;
  unsupported = write_unsupported_fixture(&unsupported_length);
  CHECK(&t, unsupported != NULL);
  if (unsupported != NULL) {
    info.data = unsupported;
    info.size = unsupported_length;
    start = ledger_now();
    CHECK(&t, retro_load_game(&info) == false);
    CHECK(&t, t64l_test_loaded() == false);
    CHECK(&t, t64l_test_profile_id()[0] == '\0');
    CHECK(&t, t64l_test_run_index() == 0u);
    CHECK(&t, t64l_test_tick() == 0u);
    CHECK(&t, g_ledger.outstanding == 0ul);
    CHECK(&t, g_ledger.allocate_calls > start.allocate_calls);
    CHECK(&t, log_has_exactly_once(T64L_REFUSAL_LABEL));
    free(unsupported);
  }

  /* A valid load after failed loads works. */
  title = read_fixture(&title_length);
  CHECK(&t, title != NULL);
  if (title != NULL) {
    info.data = title;
    info.size = title_length;
    CHECK(&t, retro_load_game(&info) == true);
    CHECK(&t, t64l_test_loaded() == true);
    CHECK(&t, strcmp(t64l_test_profile_id(), T64H_DEMO_PROFILE_ID) == 0);
    retro_run();
    CHECK(&t, t64l_test_run_index() == 1u);
    retro_unload_game();
    CHECK(&t, t64l_test_loaded() == false);
    CHECK(&t, g_ledger.outstanding == 0ul);
    free(title);
  }

  retro_deinit();
  t64l_test_set_allocator(NULL);
  return report("libretro.lifecycle.failed-load", &t);
}

static int case_content_admission(void) {
  tally t = {0ul, 0ul};
  struct retro_game_info info;
  uint8_t *title = NULL;
  uint8_t *retail = NULL;
  size_t title_length = 0u;
  size_t retail_length = 0u;
  uint8_t one_byte = 0u;
  unsigned long demo_create;
  unsigned long retail_create;
  ledger_counts start;

  reset_recording(&g_env);
  t64l_test_set_allocator(&g_ledger_allocator);
  retro_set_environment(fake_environment);
  retro_init();

  /* Measure the per-profile create cost with the same ledger before the loads. */
  demo_create = profile_create_allocations(T64H_DEMO_PROFILE_ID);
  retail_create = profile_create_allocations(T64H_RETAIL_PROFILE_ID);
  CHECK(&t, demo_create > 0ul);
  CHECK(&t, retail_create > 0ul);
  CHECK(&t, g_ledger.outstanding == 0ul);
  (void)memset(&g_ledger, 0, sizeof g_ledger);

  (void)memset(&info, 0, sizeof info);

  /* The title fixture is admitted under the demo profile without a retry:
   * one create round plus the one image allocation. */
  title = read_fixture(&title_length);
  CHECK(&t, title != NULL);
  if (title != NULL) {
    start = ledger_now();
    info.data = title;
    info.size = title_length;
    CHECK(&t, retro_load_game(&info) == true);
    CHECK(&t, strcmp(t64l_test_profile_id(), T64H_DEMO_PROFILE_ID) == 0);
    CHECK(&t, g_ledger.allocate_calls - start.allocate_calls == demo_create + 1ul);
    CHECK(&t, g_ledger.outstanding > 0ul);
    retro_unload_game();
    CHECK(&t, g_ledger.outstanding == 0ul);
    free(title);
  }

  /* The retail-shaped fixture is denied by the demo profile and admitted under
   * the retail profile: exactly two create rounds and one image allocation. */
  retail = read_fixture_path(T64L_RETAIL_FIXTURE_PATH, &retail_length);
  CHECK(&t, retail != NULL);
  if (retail != NULL) {
    start = ledger_now();
    info.data = retail;
    info.size = retail_length;
    CHECK(&t, retro_load_game(&info) == true);
    CHECK(&t, strcmp(t64l_test_profile_id(), T64H_RETAIL_PROFILE_ID) == 0);
    CHECK(&t, g_ledger.allocate_calls - start.allocate_calls ==
                  demo_create + retail_create + 1ul);
    CHECK(&t, g_ledger.outstanding > 0ul);
    retro_unload_game();
    CHECK(&t, g_ledger.outstanding == 0ul);
    free(retail);
  }

  /* Content the demo profile refuses is always INVALID_ROM, so it walks the one
   * retail retry and is then refused: two create rounds, no image allocation. */
  start = ledger_now();
  info.data = &one_byte;
  info.size = 1u;
  CHECK(&t, retro_load_game(&info) == false);
  CHECK(&t, t64l_test_loaded() == false);
  CHECK(&t, t64l_test_profile_id()[0] == '\0');
  CHECK(&t, g_ledger.allocate_calls - start.allocate_calls ==
                demo_create + retail_create);
  CHECK(&t, g_ledger.outstanding == 0ul);

  /* Argument refusals never reach a profile and never allocate: no retry. */
  start = ledger_now();
  info.size = 0u;
  CHECK(&t, retro_load_game(&info) == false);
  CHECK(&t, g_ledger.allocate_calls == start.allocate_calls);

  start = ledger_now();
  {
    size_t oversize = (size_t)T64H_MAX_CONTENT_BYTES + 1u;
    uint8_t *oversized = (uint8_t *)malloc(oversize);

    CHECK(&t, oversized != NULL);
    if (oversized != NULL) {
      (void)memset(oversized, 0, oversize);
      info.data = oversized;
      info.size = oversize;
      CHECK(&t, retro_load_game(&info) == false);
      CHECK(&t, g_ledger.allocate_calls == start.allocate_calls);
      free(oversized);
    }
  }

  retro_deinit();
  t64l_test_set_allocator(NULL);
  return report("libretro.content.admission", &t);
}

/* ---- cumulative rational target and one-frame-per-run --------------------- */

static int case_frame_target(void) {
  tally t = {0ul, 0ul};

  CHECK(&t, t64l_target_tick(0u) == 0u);
  CHECK(&t, t64l_target_tick(1u) == UINT64_C(1042709));
  CHECK(&t, t64l_target_tick(2u) == UINT64_C(2085417));
  CHECK(&t, t64l_target_tick(3u) == UINT64_C(3128126));
  CHECK(&t, t64l_target_tick(4u) == UINT64_C(4170834));
  CHECK(&t, t64l_target_tick(2u) - t64l_target_tick(1u) == UINT64_C(1042708));
  CHECK(&t, t64l_target_tick(3u) - t64l_target_tick(2u) == UINT64_C(1042709));

  /* Monotonic with a ceiling: every step is one field period (floor or ceil). */
  {
    uint64_t previous = t64l_target_tick(999u);
    uint64_t next = t64l_target_tick(1000u);

    CHECK(&t, next > previous);
    CHECK(&t, next - previous == UINT64_C(1042708) ||
                  next - previous == UINT64_C(1042709));
  }

  /* A large n keeps the exact rational and does not overflow 64 bits. */
  CHECK(&t, t64l_target_tick(UINT64_C(1000000000)) == UINT64_C(1042708465740758));
  CHECK(&t, t64l_target_tick(UINT64_C(1000000000000)) ==
                UINT64_C(1042708465740757555));
  CHECK(&t, t64l_target_tick(UINT64_C(1000000000000)) >
                t64l_target_tick(UINT64_C(1000000000)));

  return report("libretro.frame.target", &t);
}

static int case_frame_advance(void) {
  tally t = {0ul, 0ul};
  struct retro_game_info info;
  uint8_t *bytes = NULL;
  size_t length = 0u;
  unsigned i;

  reset_recording(&g_env);
  g_env.provide_log = false;
  retro_set_environment(fake_environment);
  retro_set_video_refresh(recording_video);
  retro_set_input_poll(NULL);
  retro_set_input_state(NULL);

  bytes = read_fixture(&length);
  CHECK(&t, bytes != NULL);
  if (bytes == NULL) {
    return report("libretro.frame.advance", &t);
  }
  (void)memset(&info, 0, sizeof info);
  info.data = bytes;
  info.size = length;

  retro_init();
  CHECK(&t, retro_load_game(&info) == true);

  /* Run 1 reaches the first field target and has nothing to present yet. */
  g_video_calls = 0u;
  g_last_video_data = NULL;
  retro_run();
  CHECK(&t, t64l_test_run_index() == 1u);
  CHECK(&t, t64l_test_tick() == UINT64_C(1042709));
  CHECK(&t, g_video_calls == 0u);

  /* Run 2 crosses the first field boundary and presents exactly one frame. */
  g_video_calls = 0u;
  retro_run();
  CHECK(&t, t64l_test_run_index() == 2u);
  CHECK(&t, t64l_test_tick() == UINT64_C(2085417));
  CHECK(&t, g_video_calls == 1u);
  CHECK(&t, g_last_video_data != NULL);
  CHECK(&t, g_last_video_width == 128u);
  CHECK(&t, g_last_video_height == 96u);
  CHECK(&t, g_last_video_pitch == 512u);

  /* Every later run still calls the callback exactly once (data or NULL dupe). */
  for (i = 0u; i < 8u; i++) {
    g_video_calls = 0u;
    retro_run();
    CHECK(&t, g_video_calls == 1u);
  }
  CHECK(&t, t64l_test_run_index() == 10u);
  CHECK(&t, t64l_test_tick() == t64l_target_tick(10u));

  retro_unload_game();
  retro_deinit();
  free(bytes);
  return report("libretro.frame.advance", &t);
}

/* ---- XRGB8888 swizzle, pitch and geometry refusals ------------------------ */

#define T64L_SENTINEL 0xa5u
#define T64L_SWIZZLE_PIXELS (320u * 240u)

static uint8_t g_swizzle_packet[T64L_SWIZZLE_PIXELS * 4u];
static uint8_t g_swizzle_dest[T64L_SWIZZLE_PIXELS * 4u];

static void swizzle_info(t64_video_packet_info *info, unsigned width,
                         unsigned height, unsigned stride) {
  *info = (t64_video_packet_info)T64_VIDEO_PACKET_INFO_INIT;
  info->output_encoding = T64_VIDEO_ENCODING_RGBA8;
  info->width = width;
  info->height = height;
  info->stride_bytes = stride;
}

static void swizzle_fill(uint8_t *packet, unsigned width, unsigned height,
                         unsigned stride, const uint8_t rgba[4]) {
  unsigned x;
  unsigned y;

  for (y = 0u; y < height; y++) {
    for (x = 0u; x < width; x++) {
      (void)memcpy(packet + (size_t)y * stride + (size_t)x * 4u, rgba, 4u);
    }
  }
}

static void swizzle_pixel(uint8_t *packet, unsigned stride, unsigned x, unsigned y,
                          const uint8_t rgba[4]) {
  (void)memcpy(packet + (size_t)y * stride + (size_t)x * 4u, rgba, 4u);
}

static bool swizzle_untouched(const uint8_t *dest, size_t length) {
  size_t i;

  for (i = 0u; i < length; i++) {
    if (dest[i] != T64L_SENTINEL) {
      return false;
    }
  }
  return true;
}

static uint32_t swizzle_word(const uint8_t *dest, size_t offset) {
  uint32_t word = 0u;

  (void)memcpy(&word, dest + offset, sizeof word);
  return word;
}

static int case_video_swizzle(void) {
  tally t = {0ul, 0ul};
  static const uint8_t background[4] = {0x20u, 0x30u, 0x60u, 0xffu};
  static const uint8_t square[4] = {0xf0u, 0xc0u, 0x20u, 0xffu};
  t64_video_packet_info info;
  const size_t length = 512u * 96u;

  /* The authored 128 x 96 background becomes the word 0x00203060. */
  swizzle_info(&info, 128u, 96u, 512u);
  swizzle_fill(g_swizzle_packet, 128u, 96u, 512u, background);
  swizzle_pixel(g_swizzle_packet, 512u, 1u, 0u, square);
  (void)memset(g_swizzle_dest, T64L_SENTINEL, sizeof g_swizzle_dest);
  CHECK(&t, t64l_video_convert_xrgb8888(&info, g_swizzle_packet, length,
                                        g_swizzle_dest, 512u * 96u, 512u) ==
                T64L_VIDEO_OK);
  CHECK(&t, swizzle_word(g_swizzle_dest, 0u) == UINT32_C(0x00203060));
  CHECK(&t, g_swizzle_dest[0] == 0x60u);
  CHECK(&t, g_swizzle_dest[1] == 0x30u);
  CHECK(&t, g_swizzle_dest[2] == 0x20u);
  CHECK(&t, g_swizzle_dest[3] == 0x00u);

  /* The authored 128 x 96 square becomes the word 0x00f0c020. */
  CHECK(&t, swizzle_word(g_swizzle_dest, 4u) == UINT32_C(0x00f0c020));
  CHECK(&t, g_swizzle_dest[4] == 0x20u);
  CHECK(&t, g_swizzle_dest[5] == 0xc0u);
  CHECK(&t, g_swizzle_dest[6] == 0xf0u);
  CHECK(&t, g_swizzle_dest[7] == 0x00u);

  /* The last row lands at the tight 512-byte pitch and the destination ends. */
  CHECK(&t, swizzle_word(g_swizzle_dest, 512u * 95u) == UINT32_C(0x00203060));
  CHECK(&t, g_swizzle_dest[512u * 96u] == T64L_SENTINEL);

  /* A second packet at a different geometry uses its own width, height and
   * width*4 pitch: no cached 128 x 96 geometry (D-10). A 16-byte row pad is not
   * copied. */
  swizzle_info(&info, 160u, 120u, 160u * 4u + 16u);
  swizzle_fill(g_swizzle_packet, 160u, 120u, 160u * 4u + 16u, square);
  swizzle_pixel(g_swizzle_packet, 160u * 4u + 16u, 159u, 119u, background);
  (void)memset(g_swizzle_dest, T64L_SENTINEL, sizeof g_swizzle_dest);
  CHECK(&t, t64l_video_convert_xrgb8888(&info, g_swizzle_packet,
                                        120u * (160u * 4u + 16u),
                                        g_swizzle_dest, 160u * 4u * 120u,
                                        160u * 4u) == T64L_VIDEO_OK);
  CHECK(&t, swizzle_word(g_swizzle_dest, 0u) == UINT32_C(0x00f0c020));
  CHECK(&t, swizzle_word(g_swizzle_dest, (size_t)119u * 640u + (size_t)159u * 4u) ==
                UINT32_C(0x00203060));
  CHECK(&t, g_swizzle_dest[160u * 4u * 120u] == T64L_SENTINEL);

  /* Every refusal precedes the first write and leaves the destination intact. */
  swizzle_info(&info, 128u, 96u, 512u);
  swizzle_fill(g_swizzle_packet, 128u, 96u, 512u, background);
  (void)memset(g_swizzle_dest, T64L_SENTINEL, sizeof g_swizzle_dest);

  {
    t64_video_packet_info other = info;

    other.output_encoding = 0u;
    CHECK(&t, t64l_video_convert_xrgb8888(&other, g_swizzle_packet, length,
                                          g_swizzle_dest, sizeof g_swizzle_dest,
                                          512u) == T64L_VIDEO_BAD_ENCODING);
  }
  {
    t64_video_packet_info other = info;

    other.width = 0u;
    CHECK(&t, t64l_video_convert_xrgb8888(&other, g_swizzle_packet, length,
                                          g_swizzle_dest, sizeof g_swizzle_dest,
                                          512u) == T64L_VIDEO_BAD_GEOMETRY);
    other = info;
    other.height = 0u;
    CHECK(&t, t64l_video_convert_xrgb8888(&other, g_swizzle_packet, length,
                                          g_swizzle_dest, sizeof g_swizzle_dest,
                                          512u) == T64L_VIDEO_BAD_GEOMETRY);
    other = info;
    other.width = 321u;
    CHECK(&t, t64l_video_convert_xrgb8888(&other, g_swizzle_packet, length,
                                          g_swizzle_dest, sizeof g_swizzle_dest,
                                          1284u) == T64L_VIDEO_TOO_LARGE);
    other = info;
    other.height = 241u;
    CHECK(&t, t64l_video_convert_xrgb8888(&other, g_swizzle_packet, length,
                                          g_swizzle_dest, sizeof g_swizzle_dest,
                                          512u) == T64L_VIDEO_TOO_LARGE);
    other = info;
    other.stride_bytes = 508u;
    CHECK(&t, t64l_video_convert_xrgb8888(&other, g_swizzle_packet, length,
                                          g_swizzle_dest, sizeof g_swizzle_dest,
                                          512u) == T64L_VIDEO_BAD_GEOMETRY);
  }
  CHECK(&t, t64l_video_convert_xrgb8888(&info, g_swizzle_packet, length,
                                        g_swizzle_dest, sizeof g_swizzle_dest,
                                        508u) == T64L_VIDEO_BAD_GEOMETRY);
  CHECK(&t, t64l_video_convert_xrgb8888(&info, g_swizzle_packet, length - 1u,
                                        g_swizzle_dest, sizeof g_swizzle_dest,
                                        512u) == T64L_VIDEO_SHORT_SOURCE);
  CHECK(&t, t64l_video_convert_xrgb8888(&info, g_swizzle_packet, length,
                                        g_swizzle_dest, 512u * 96u - 1u,
                                        512u) == T64L_VIDEO_SHORT_DESTINATION);
  CHECK(&t, t64l_video_convert_xrgb8888(NULL, g_swizzle_packet, length,
                                        g_swizzle_dest, sizeof g_swizzle_dest,
                                        512u) == T64L_VIDEO_BAD_ARGUMENT);
  CHECK(&t, t64l_video_convert_xrgb8888(&info, NULL, length, g_swizzle_dest,
                                        sizeof g_swizzle_dest, 512u) ==
                T64L_VIDEO_BAD_ARGUMENT);
  CHECK(&t, t64l_video_convert_xrgb8888(&info, g_swizzle_packet, length, NULL,
                                        sizeof g_swizzle_dest, 512u) ==
                T64L_VIDEO_BAD_ARGUMENT);
  CHECK(&t, swizzle_untouched(g_swizzle_dest, sizeof g_swizzle_dest));

  return report("libretro.video.swizzle", &t);
}

/* ---- dupe, drop and one-callback contract --------------------------------- */

static int case_video_dupe(void) {
  tally t = {0ul, 0ul};
  static const uint8_t background[4] = {0x20u, 0x30u, 0x60u, 0xffu};
  static const uint8_t square[4] = {0xf0u, 0xc0u, 0x20u, 0xffu};
  t64l_video_sink_state state;
  t64_video_packet_info info;
  struct retro_game_info game;
  uint8_t *bytes = NULL;
  size_t length = 0u;
  unsigned i;
  unsigned callbacks_after_first = 0u;
  bool seen_first = false;

  /* The pure decision helper: every combination of the three inputs. */
  CHECK(&t, t64l_video_present(false, false, true) == T64L_PRESENT_NONE);
  CHECK(&t, t64l_video_present(false, false, false) == T64L_PRESENT_NONE);
  CHECK(&t, t64l_video_present(false, true, true) == T64L_PRESENT_NEW);
  CHECK(&t, t64l_video_present(false, true, false) == T64L_PRESENT_NEW);
  CHECK(&t, t64l_video_present(true, true, true) == T64L_PRESENT_NEW);
  CHECK(&t, t64l_video_present(true, true, false) == T64L_PRESENT_NEW);
  CHECK(&t, t64l_video_present(true, false, true) == T64L_PRESENT_NULL_DUPE);
  CHECK(&t, t64l_video_present(true, false, false) == T64L_PRESENT_RETAINED);

  /* A synthetic two-packet drain: the newest packet wins and the older one is a
   * drop, with its own per-packet geometry. */
  (void)memset(&state, 0, sizeof state);
  swizzle_info(&info, 128u, 96u, 512u);
  swizzle_fill(g_swizzle_packet, 128u, 96u, 512u, background);
  CHECK(&t, t64l_video_accept(&state, &info, g_swizzle_packet, 512u * 96u,
                              g_swizzle_dest, sizeof g_swizzle_dest) ==
                T64L_VIDEO_OK);
  swizzle_info(&info, 160u, 120u, 160u * 4u);
  swizzle_fill(g_swizzle_packet, 160u, 120u, 160u * 4u, square);
  CHECK(&t, t64l_video_accept(&state, &info, g_swizzle_packet, 160u * 4u * 120u,
                              g_swizzle_dest, sizeof g_swizzle_dest) ==
                T64L_VIDEO_OK);
  CHECK(&t, state.run_packets == 2u);
  CHECK(&t, state.drops == 1u);
  CHECK(&t, state.have_frame == true);
  CHECK(&t, state.run_new_frame == true);
  CHECK(&t, state.last_width == 160u);
  CHECK(&t, state.last_height == 120u);
  CHECK(&t, state.last_pitch == 640u);
  CHECK(&t, swizzle_word(g_swizzle_dest, 0u) == UINT32_C(0x00f0c020));

  /* The fake frontend: no callback before the first frame, exactly one per run
   * after it. The title cadence yields one packet per run after the first. */
  reset_recording(&g_env);
  g_env.provide_log = false;
  retro_set_environment(fake_environment);
  retro_set_video_refresh(recording_video);
  retro_set_input_poll(NULL);
  retro_set_input_state(NULL);

  bytes = read_fixture(&length);
  CHECK(&t, bytes != NULL);
  if (bytes == NULL) {
    return report("libretro.video.dupe", &t);
  }
  (void)memset(&game, 0, sizeof game);
  game.data = bytes;
  game.size = length;

  retro_init();
  CHECK(&t, retro_load_game(&game) == true);
  for (i = 0u; i < 12u; i++) {
    g_video_calls = 0u;
    g_last_video_data = NULL;
    retro_run();
    if (!seen_first && g_video_calls == 1u) {
      seen_first = true;
      CHECK(&t, g_last_video_data != NULL);
      CHECK(&t, g_last_video_width == 128u);
      CHECK(&t, g_last_video_height == 96u);
      CHECK(&t, g_last_video_pitch == 512u);
    } else if (seen_first) {
      CHECK(&t, g_video_calls == 1u);
      CHECK(&t, g_last_video_data != NULL);
      callbacks_after_first++;
    } else {
      /* Before the first frame there is nothing to present or dupe. */
      CHECK(&t, g_video_calls == 0u);
    }
  }
  CHECK(&t, seen_first == true);
  CHECK(&t, callbacks_after_first == 10u);
  retro_unload_game();

  /* A terminal stop returns without a callback and without moving the tick. */
  CHECK(&t, retro_load_game(&game) == true);
  retro_run();
  retro_run();
  CHECK(&t, t64l_test_tick() > 0u);
  {
    const uint64_t tick_before = t64l_test_tick();
    const uint64_t index_before = t64l_test_run_index();

    t64l_test_set_terminal(true);
    g_video_calls = 0u;
    retro_run();
    CHECK(&t, g_video_calls == 0u);
    CHECK(&t, t64l_test_tick() == tick_before);
    CHECK(&t, t64l_test_run_index() == index_before);
    t64l_test_set_terminal(false);
  }
  retro_unload_game();
  retro_deinit();
  free(bytes);
  return report("libretro.video.dupe", &t);
}

/* ---- 300-call determinism and the SDL capture comparison ------------------ */

#define T64L_MAX_RECORDS 4096u
#define T64L_DETERMINISM_RUNS 300u

typedef struct {
  uint64_t run;
  uint64_t end_tick;
  uint64_t sequence;
  uint32_t width;
  uint32_t height;
  size_t length;
  char sha[65];
} raw_record;

static raw_record g_records[T64L_MAX_RECORDS];
static size_t g_record_count;
static bool g_record_overflow;
static unsigned g_raw_run_packets;
static uint64_t g_raw_current_run;

/* Records the raw packet before the sink converts it, so the digest is over the
 * guest's exact RGBA8 bytes (never the converted XRGB frame). */
static void record_raw_video(void *context, const t64_video_packet_info *info,
                             const uint8_t *bytes, size_t length) {
  (void)context;
  g_raw_run_packets++;
  if (info == NULL || bytes == NULL) {
    return;
  }
  if (g_record_count >= T64L_MAX_RECORDS) {
    g_record_overflow = true;
    return;
  }
  g_records[g_record_count].run = g_raw_current_run;
  g_records[g_record_count].end_tick = info->end_tick;
  g_records[g_record_count].sequence = info->sequence;
  g_records[g_record_count].width = info->width;
  g_records[g_record_count].height = info->height;
  g_records[g_record_count].length = length;
  t64h_sha256_hex_of(bytes, length, g_records[g_record_count].sha);
  g_record_count++;
}

typedef struct {
  uint32_t stop_reason[T64L_DETERMINISM_RUNS];
  uint64_t tick[T64L_DETERMINISM_RUNS];
} determinism_log;

/* Events larger than the machine and environment state a load admits. */
struct expected_frame {
  bool have_sha;
  bool have_bg;
  bool have_square;
  bool have_width;
  bool have_height;
  bool have_x;
  bool have_y;
  char sha[65];
  uint32_t bg;
  uint32_t square;
  unsigned width;
  unsigned height;
  unsigned x;
  unsigned y;
};

static struct expected_frame g_expect;

static bool load_title_local(struct retro_game_info *info, uint8_t **bytes_out) {
  size_t length = 0u;
  uint8_t *bytes = read_fixture(&length);

  if (bytes == NULL || info == NULL) {
    free(bytes);
    return false;
  }
  (void)memset(info, 0, sizeof *info);
  info->data = bytes;
  info->size = length;
  *bytes_out = bytes;
  return true;
}

/* One fresh load, 300 runs: the per-run stop reason and tick, the raw packet
 * sequence and the final digest. */
static bool run_determinism_pass(determinism_log *log, uint8_t digest[32],
                                 unsigned *first_frame_run,
                                 unsigned *callback_count_after_first) {
  struct retro_game_info info;
  uint8_t *bytes = NULL;
  unsigned i;
  bool ok = true;

  (void)memset(log, 0, sizeof *log);
  (void)memset(digest, 0, 32u);
  *first_frame_run = 0u;
  *callback_count_after_first = 0u;
  g_record_count = 0u;
  g_record_overflow = false;

  reset_recording(&g_env);
  g_env.provide_log = true;
  retro_set_environment(fake_environment);
  retro_set_video_refresh(recording_video);
  retro_set_input_poll(NULL);
  retro_set_input_state(NULL);
  retro_init();
  if (!load_title_local(&info, &bytes)) {
    return false;
  }
  if (!retro_load_game(&info)) {
    free(bytes);
    retro_deinit();
    return false;
  }
  t64l_test_set_raw_video_sink(record_raw_video, NULL);

  for (i = 0u; i < T64L_DETERMINISM_RUNS; i++) {
    g_raw_current_run = (uint64_t)i + 1u;
    g_raw_run_packets = 0u;
    g_video_calls = 0u;
    retro_run();
    log->stop_reason[i] = t64l_test_last_stop_reason();
    log->tick[i] = t64l_test_tick();
    if (*first_frame_run == 0u) {
      if (g_video_calls == 1u) {
        *first_frame_run = i + 1u;
      }
    } else {
      ok = ok && g_video_calls == 1u;
      (*callback_count_after_first)++;
    }
    if (g_raw_run_packets > 1u) {
      ok = false; /* the title cadence is one packet per run */
    }
  }
  ok = ok && !g_record_overflow;
  ok = ok && t64l_test_digest(digest);

  t64l_test_set_raw_video_sink(NULL, NULL);
  retro_unload_game();
  retro_deinit();
  free(bytes);
  return ok;
}

static int case_video_determinism(void) {
  tally t = {0ul, 0ul};
  static determinism_log first;
  static determinism_log second;
  uint8_t first_digest[32];
  uint8_t second_digest[32];
  unsigned first_frame_run = 0u;
  unsigned second_frame_run = 0u;
  unsigned after_first = 0u;
  unsigned second_after_first = 0u;
  static raw_record first_records[T64L_MAX_RECORDS];
  static raw_record second_records[T64L_MAX_RECORDS];
  size_t first_count;
  size_t second_count;

  CHECK(&t, run_determinism_pass(&first, first_digest, &first_frame_run,
                                 &after_first));
  first_count = g_record_count;
  if (first_count > 0u) {
    (void)memcpy(first_records, g_records,
                 first_count * sizeof first_records[0]);
  }
  CHECK(&t, run_determinism_pass(&second, second_digest, &second_frame_run,
                                 &second_after_first));
  second_count = g_record_count;
  if (second_count > 0u) {
    (void)memcpy(second_records, g_records,
                 second_count * sizeof second_records[0]);
  }

  /* The first frame is run 2 and every later run calls exactly once. */
  CHECK(&t, first_frame_run == 2u);
  CHECK(&t, second_frame_run == 2u);
  CHECK(&t, after_first == T64L_DETERMINISM_RUNS - 2u);
  CHECK(&t, second_after_first == T64L_DETERMINISM_RUNS - 2u);

  /* Two fresh runs agree on stop reason, tick, packet sequence and digest. */
  CHECK(&t, memcmp(first.stop_reason, second.stop_reason,
                   sizeof first.stop_reason) == 0);
  CHECK(&t, memcmp(first.tick, second.tick, sizeof first.tick) == 0);
  CHECK(&t, first_count == second_count);
  CHECK(&t, first_count == T64L_DETERMINISM_RUNS - 1u);
  if (first_count == second_count && first_count > 0u) {
    CHECK(&t, memcmp(first_records, second_records,
                     first_count * sizeof first_records[0]) == 0);
  }
  CHECK(&t, memcmp(first_digest, second_digest,
                   sizeof first_digest) == 0);

  return report("libretro.video.determinism", &t);
}

static bool parse_hex_word(const char *text, uint32_t *out) {
  char *end = NULL;

  if (text == NULL || out == NULL) {
    return false;
  }
  *out = (uint32_t)strtoul(text, &end, 16);
  return end != NULL && *end == '\0';
}

static bool parse_unsigned(const char *text, unsigned *out) {
  char *end = NULL;
  unsigned long value;

  if (text == NULL || out == NULL) {
    return false;
  }
  value = strtoul(text, &end, 10);
  if (end == NULL || *end != '\0' || value > 0xfffffffful) {
    return false;
  }
  *out = (unsigned)value;
  return true;
}

static bool expect_complete(void) {
  return g_expect.have_sha && g_expect.have_bg && g_expect.have_square &&
         g_expect.have_width && g_expect.have_height && g_expect.have_x &&
         g_expect.have_y;
}

static uint32_t frame_word(const uint8_t *frame, unsigned pitch, unsigned x,
                           unsigned y) {
  uint32_t word = 0u;

  (void)memcpy(&word, frame + (size_t)y * pitch + (size_t)x * 4u, sizeof word);
  return word;
}

static int case_video_compare(void) {
  tally t = {0ul, 0ul};
  struct retro_game_info info;
  uint8_t *bytes = NULL;
  unsigned runs;
  bool first_seen = false;

  CHECK(&t, expect_complete());
  if (!expect_complete()) {
    (void)fprintf(stderr,
                  "video.compare: expected values are required "
                  "(run scripts/check-libretro.sh run video-sdl-compare)\n");
    return report("libretro.video.compare", &t);
  }

  reset_recording(&g_env);
  g_env.provide_log = true;
  retro_set_environment(fake_environment);
  retro_set_video_refresh(recording_video);
  retro_set_input_poll(NULL);
  retro_set_input_state(NULL);
  retro_init();
  CHECK(&t, load_title_local(&info, &bytes));
  CHECK(&t, retro_load_game(&info));
  t64l_test_set_raw_video_sink(record_raw_video, NULL);
  g_record_count = 0u;
  g_record_overflow = false;

  /* Run until the first packet: it is emitted at the first field boundary. */
  for (runs = 1u; runs <= 8u; runs++) {
    g_raw_current_run = runs;
    g_raw_run_packets = 0u;
    g_video_calls = 0u;
    g_last_video_data = NULL;
    retro_run();
    if (g_record_count > 0u) {
      first_seen = true;
      break;
    }
  }
  CHECK(&t, first_seen);
  t64l_test_set_raw_video_sink(NULL, NULL);

  if (first_seen) {
    const raw_record *first = &g_records[0];

    /* The nominal first boundary is B(1) = 1,592,709 from the nominal T0 =
     * 550,000; the spec allows a +/-100,000 tick band around T0 (title-spec
     * TS-4). The committed fixture fixes the packet bytes, not the tick. */
    CHECK(&t, first->end_tick + 100000u >= UINT64_C(1592709) &&
                  first->end_tick <= UINT64_C(1592709) + 100000u);
    CHECK(&t, first->width == g_expect.width);
    CHECK(&t, first->height == g_expect.height);
    CHECK(&t, first->length == (size_t)g_expect.width * g_expect.height * 4u);
    CHECK(&t, strcmp(first->sha, g_expect.sha) == 0);
    CHECK(&t, g_last_video_data != NULL);
    CHECK(&t, g_last_video_width == g_expect.width);
    CHECK(&t, g_last_video_height == g_expect.height);
    CHECK(&t, g_last_video_pitch == (size_t)g_expect.width * 4u);
    CHECK(&t, frame_word((const uint8_t *)g_last_video_data,
                         g_expect.width * 4u, 0u, 0u) == g_expect.bg);
    CHECK(&t, frame_word((const uint8_t *)g_last_video_data,
                         g_expect.width * 4u, g_expect.x, g_expect.y) ==
                  g_expect.square);
  }

  retro_unload_game();
  retro_deinit();
  free(bytes);
  return report("libretro.video.compare", &t);
}

/* ---- the audio sink: pcm.S staging, framing, pacing ---------------------- */

/* fixtures/audio/pcm.S authored two 16-byte packets of four S16BE stereo words.
 * The eight 32-bit words and the eight native little-endian stereo pairs they
 * decode to after the big-endian swap (left, right). */
static const uint32_t T64L_PCM_WORDS[8] = {
    UINT32_C(0x00007fff), UINT32_C(0x8000ffff), UINT32_C(0x1234edcc),
    UINT32_C(0x0001fffe), UINT32_C(0x80007fff), UINT32_C(0xffff0000),
    UINT32_C(0x55aaaa55), UINT32_C(0x00008000)};

static const int16_t T64L_PCM_PAIRS[8][2] = {
    {0, 32767},   {-32768, -1}, {4660, -4660}, {1, -2},
    {-32768, 32767}, {-1, 0},   {21930, -21931}, {0, -32768}};

/* 262,144 bytes: the pump's audio ring bound, enough for one maximum packet. */
#define T64L_AUDIO_TEST_BYTES 262144u

static int16_t g_audio_staging[T64L_AUDIO_STAGING_BYTES / 2u];
static uint8_t g_audio_packet[T64L_AUDIO_TEST_BYTES];
static t64l_audio_state g_audio_state;

static void write_word_be(uint8_t *out, uint32_t word) {
  out[0] = (uint8_t)(word >> 24);
  out[1] = (uint8_t)(word >> 16);
  out[2] = (uint8_t)(word >> 8);
  out[3] = (uint8_t)word;
}

static void audio_state_init(void) {
  (void)memset(&g_audio_state, 0, sizeof g_audio_state);
  g_audio_state.staging = g_audio_staging;
  g_audio_state.capacity_frames = T64L_AUDIO_STAGING_CAPACITY_FRAMES;
  t64l_audio_reset(&g_audio_state);
}

static void audio_packet_info(t64_audio_packet_info *info, uint32_t frames,
                              uint64_t numerator, uint64_t denominator) {
  *info = (t64_audio_packet_info)T64_AUDIO_PACKET_INFO_INIT;
  info->frame_count = frames;
  info->byte_length = (uint64_t)frames * 4u;
  info->rate_numerator = numerator;
  info->rate_denominator = denominator;
  info->channels = 2u;
  info->bits_per_sample = 16u;
  info->encoding = T64_AUDIO_ENCODING_S16BE;
}

static int case_audio_convert(void) {
  tally t = {0ul, 0ul};
  t64_audio_packet_info info;
  size_t i;

  /* The nominal rational: two pcm.S packets stage eight frames, byte-exact. */
  audio_state_init();
  audio_packet_info(&info, 4u, T64L_NOMINAL_RATE_NUM, T64L_NOMINAL_RATE_DEN);
  CHECK(&t, info.byte_length == 16u);
  CHECK(&t, info.frame_count == info.byte_length / 4u);

  for (i = 0u; i < 4u; i++) {
    write_word_be(g_audio_packet + i * 4u, T64L_PCM_WORDS[i]);
  }
  CHECK(&t, t64l_audio_accept(&g_audio_state, &info, g_audio_packet, 16u) ==
                T64L_AUDIO_OK);
  CHECK(&t, g_audio_state.staged_frames == 4u);
  CHECK(&t, g_audio_state.drops == 0u);

  for (i = 0u; i < 4u; i++) {
    write_word_be(g_audio_packet + i * 4u, T64L_PCM_WORDS[4u + i]);
  }
  CHECK(&t, t64l_audio_accept(&g_audio_state, &info, g_audio_packet, 16u) ==
                T64L_AUDIO_OK);
  CHECK(&t, g_audio_state.staged_frames == 8u);

  for (i = 0u; i < 8u; i++) {
    CHECK(&t, g_audio_staging[i * 2u] == T64L_PCM_PAIRS[i][0]);
    CHECK(&t, g_audio_staging[i * 2u + 1u] == T64L_PCM_PAIRS[i][1]);
  }
  CHECK(&t, g_audio_state.drops == 0u);

  /* A frame_count that disagrees with byte_length / 4 is refused before staging. */
  {
    t64_audio_packet_info bad = info;

    bad.frame_count = 3u;
    CHECK(&t, t64l_audio_accept(&g_audio_state, &bad, g_audio_packet, 16u) ==
                  T64L_AUDIO_BAD_GEOMETRY);
    CHECK(&t, g_audio_state.staged_frames == 8u);
  }

  /* A NULL packet or state is refused. */
  CHECK(&t, t64l_audio_accept(NULL, &info, g_audio_packet, 16u) ==
                T64L_AUDIO_BAD_ARGUMENT);
  CHECK(&t, t64l_audio_accept(&g_audio_state, NULL, g_audio_packet, 16u) ==
                T64L_AUDIO_BAD_ARGUMENT);

  return report("libretro.audio.convert", &t);
}

/* ---- own-rational framing, identity fast path and deterministic resample -- */

static bool audio_staging_untouched(void) {
  const uint8_t *bytes = (const uint8_t *)g_audio_staging;
  size_t i;

  for (i = 0u; i < 32u; i++) {
    if (bytes[i] != T64L_SENTINEL) {
      return false;
    }
  }
  return true;
}

static int case_audio_framing(void) {
  tally t = {0ul, 0ul};
  t64_audio_packet_info info;
  t64_audio_packet_info bad;
  size_t i;

  /* The title cadence: a 2,048-byte, 512-frame nominal packet is staged by the
   * identity fast path with the exact metadata. */
  audio_state_init();
  audio_packet_info(&info, 512u, T64L_NOMINAL_RATE_NUM, T64L_NOMINAL_RATE_DEN);
  CHECK(&t, info.byte_length == 2048u);
  CHECK(&t, info.frame_count == 512u);
  CHECK(&t, info.frame_count == info.byte_length / 4u);
  CHECK(&t, info.rate_numerator == 48681812u);
  CHECK(&t, info.rate_denominator == 1104u);
  CHECK(&t, info.channels == 2u);
  CHECK(&t, info.bits_per_sample == 16u);
  CHECK(&t, info.encoding == 1u);
  (void)memset(g_audio_packet, 0x7f, 2048u);
  CHECK(&t, t64l_audio_accept(&g_audio_state, &info, g_audio_packet, 2048u) ==
                T64L_AUDIO_OK);
  CHECK(&t, g_audio_state.staged_frames == 512u);

  /* A differing rational at twice the nominal rate: two 64-frame packets are
   * linearly resampled with a 32-bit phase carried across them. The step stays
   * below one source frame (no whole-frame skip or duplicate by the carry). */
  audio_state_init();
  audio_packet_info(&info, 64u, T64L_NOMINAL_RATE_NUM * 2u, T64L_NOMINAL_RATE_DEN);
  (void)memset(g_audio_packet, 0, 64u * 4u);
  CHECK(&t, t64l_audio_accept(&g_audio_state, &info, g_audio_packet, 64u * 4u) ==
                T64L_AUDIO_OK);
  CHECK(&t, g_audio_state.step_num < g_audio_state.step_den);
  CHECK(&t, g_audio_state.step_num < (UINT64_C(1) << 32));
  CHECK(&t, g_audio_state.phase < g_audio_state.step_den);
  CHECK(&t, g_audio_state.staged_frames == 128u);
  CHECK(&t, g_audio_state.have_rational == true);
  {
    const uint64_t phase_after_first = g_audio_state.phase;

    CHECK(&t, t64l_audio_accept(&g_audio_state, &info, g_audio_packet,
                                64u * 4u) == T64L_AUDIO_OK);
    CHECK(&t, g_audio_state.staged_frames == 256u);
    CHECK(&t, g_audio_state.phase == phase_after_first);
    CHECK(&t, g_audio_state.drops == 0u);
  }

  /* A nominal packet resets the carried non-identity phase. */
  audio_packet_info(&info, 4u, T64L_NOMINAL_RATE_NUM, T64L_NOMINAL_RATE_DEN);
  (void)memset(g_audio_packet, 0, 16u);
  CHECK(&t, t64l_audio_accept(&g_audio_state, &info, g_audio_packet, 16u) ==
                T64L_AUDIO_OK);
  CHECK(&t, g_audio_state.phase == 0u);
  CHECK(&t, g_audio_state.have_rational == false);

  /* A cap-exceeding packet is dropped and counted, and never written past the
   * staging capacity. */
  audio_state_init();
  audio_packet_info(&info, 65536u, T64L_NOMINAL_RATE_NUM * 4u, T64L_NOMINAL_RATE_DEN);
  (void)memset(g_audio_packet, 0, 65536u * 4u);
  CHECK(&t, t64l_audio_accept(&g_audio_state, &info, g_audio_packet, 65536u * 4u) ==
                T64L_AUDIO_OVERFLOW);
  CHECK(&t, g_audio_state.drops == 1u);
  CHECK(&t, g_audio_state.staged_frames == 0u);

  /* The full refusal matrix: every refusal precedes the first staging write. */
  audio_state_init();
  (void)memset(g_audio_staging, T64L_SENTINEL, sizeof g_audio_staging);
  audio_packet_info(&info, 4u, T64L_NOMINAL_RATE_NUM, T64L_NOMINAL_RATE_DEN);
  for (i = 0u; i < 4u; i++) {
    write_word_be(g_audio_packet + i * 4u, T64L_PCM_WORDS[i]);
  }

  bad = info;
  bad.encoding = 0u;
  CHECK(&t, t64l_audio_accept(&g_audio_state, &bad, g_audio_packet, 16u) ==
                T64L_AUDIO_BAD_ENCODING);
  bad = info;
  bad.rate_denominator = 0u;
  CHECK(&t, t64l_audio_accept(&g_audio_state, &bad, g_audio_packet, 16u) ==
                T64L_AUDIO_BAD_RATE);
  bad = info;
  bad.channels = 1u;
  CHECK(&t, t64l_audio_accept(&g_audio_state, &bad, g_audio_packet, 16u) ==
                T64L_AUDIO_BAD_GEOMETRY);
  bad = info;
  bad.bits_per_sample = 8u;
  CHECK(&t, t64l_audio_accept(&g_audio_state, &bad, g_audio_packet, 16u) ==
                T64L_AUDIO_BAD_GEOMETRY);
  bad = info;
  bad.byte_length = 15u;
  bad.frame_count = 3u;
  CHECK(&t, t64l_audio_accept(&g_audio_state, &bad, g_audio_packet, 16u) ==
                T64L_AUDIO_BAD_GEOMETRY);
  bad = info;
  bad.frame_count = 3u;
  CHECK(&t, t64l_audio_accept(&g_audio_state, &bad, g_audio_packet, 16u) ==
                T64L_AUDIO_BAD_GEOMETRY);
  CHECK(&t, t64l_audio_accept(&g_audio_state, &info, g_audio_packet, 8u) ==
                T64L_AUDIO_BAD_GEOMETRY);
  CHECK(&t, t64l_audio_accept(NULL, &info, g_audio_packet, 16u) ==
                T64L_AUDIO_BAD_ARGUMENT);
  CHECK(&t, t64l_audio_accept(&g_audio_state, NULL, g_audio_packet, 16u) ==
                T64L_AUDIO_BAD_ARGUMENT);
  CHECK(&t, t64l_audio_accept(&g_audio_state, &info, NULL, 16u) ==
                T64L_AUDIO_BAD_ARGUMENT);
  CHECK(&t, g_audio_state.staged_frames == 0u);
  CHECK(&t, audio_staging_untouched());

  return report("libretro.audio.framing", &t);
}

/* ---- cumulative 735/736 pacing over a bounded 300-run pass ---------------- */

#define T64L_AUDIO_PACE_RUNS 300u
#define T64L_AUDIO_PACE_TOTAL 220699u

static int case_audio_pacing(void) {
  tally t = {0ul, 0ul};
  struct retro_game_info info;
  uint8_t *bytes = NULL;
  unsigned i;
  unsigned delta_735 = 0u;
  unsigned delta_736 = 0u;

  /* The committed staging size is 2 * 262,136 + 4 * 736 bytes. */
  CHECK(&t, T64L_AUDIO_STAGING_BYTES == 527216u);
  CHECK(&t, T64L_AUDIO_STAGING_CAPACITY_FRAMES == 131804u);

  /* frames(n) = floor(n * 270725 / 368) equals the tick-derived floor for the
   * whole bounded range, so the rate is not drifting. */
  for (i = 1u; i <= 4999u; i++) {
    const uint64_t n = (uint64_t)i;
    const uint64_t tick = t64l_target_tick(n);
    const uint64_t expected =
        (tick * UINT64_C(48681812)) / (UINT64_C(1104) * UINT64_C(62500000));

    CHECK(&t, t64l_audio_target(n) == expected);
  }

  /* Every per-run delta is 735 or 736 and the 300-run total is 220,699. */
  for (i = 1u; i <= T64L_AUDIO_PACE_RUNS; i++) {
    if (i == 1u) {
      continue;
    }
    {
      const uint64_t delta = t64l_audio_target((uint64_t)i) -
                             t64l_audio_target((uint64_t)i - 1u);

      if (delta == 735u) {
        delta_735++;
      } else if (delta == 736u) {
        delta_736++;
      } else {
        CHECK(&t, false);
      }
    }
  }
  CHECK(&t, delta_735 + delta_736 == T64L_AUDIO_PACE_RUNS - 1u);
  CHECK(&t, t64l_audio_target(T64L_AUDIO_PACE_RUNS) == T64L_AUDIO_PACE_TOTAL);

  /* A fresh 300-run pass over the title fixture: one batch per non-terminal run
   * and a total of 220,699 frames plus or minus one. */
  reset_recording(&g_env);
  g_env.provide_log = true;
  retro_set_environment(fake_environment);
  retro_set_audio_sample_batch(recording_audio_batch);
  retro_set_video_refresh(NULL);
  retro_set_input_poll(NULL);
  retro_set_input_state(NULL);
  retro_init();
  CHECK(&t, load_title_local(&info, &bytes));
  if (bytes == NULL) {
    retro_deinit();
    return report("libretro.audio.pacing", &t);
  }
  CHECK(&t, retro_load_game(&info) == true);

  g_audio_batch_calls = 0u;
  g_audio_total_frames = 0u;
  g_audio_last_frames = 0u;
  for (i = 0u; i < T64L_AUDIO_PACE_RUNS; i++) {
    retro_run();
  }

  CHECK(&t, g_audio_batch_calls == T64L_AUDIO_PACE_RUNS);
  CHECK(&t, g_audio_total_frames >= (size_t)(T64L_AUDIO_PACE_TOTAL - 1u));
  CHECK(&t, g_audio_total_frames <= (size_t)(T64L_AUDIO_PACE_TOTAL + 1u));
  CHECK(&t, g_audio_total_frames == (size_t)t64l_test_audio_emitted());
  CHECK(&t, t64l_test_audio_last_batch_frames() == 735u ||
                t64l_test_audio_last_batch_frames() == 736u);
  CHECK(&t, t64l_test_audio_drops() == 0u);

  retro_unload_game();
  retro_deinit();
  free(bytes);

  return report("libretro.audio.pacing", &t);
}

/* ---- the RetroPad table and the change-only input queue ------------------ */

/* The scripted frontend pad: fixed booleans and raw int16 axes. */
static bool g_pad_b;
static bool g_pad_a;
static bool g_pad_l2;
static int16_t g_pad_left_x;
static int16_t g_pad_left_y;
static int16_t g_pad_right_x;
static int16_t g_pad_right_y;

static void scripted_pad_reset(void) {
  g_pad_b = false;
  g_pad_a = false;
  g_pad_l2 = false;
  g_pad_left_x = 0;
  g_pad_left_y = 0;
  g_pad_right_x = 0;
  g_pad_right_y = 0;
}

static int16_t RETRO_CALLCONV scripted_input_state(unsigned port, unsigned device,
                                                   unsigned index, unsigned id) {
  (void)port;
  if (device == (unsigned)RETRO_DEVICE_JOYPAD) {
    if (id == (unsigned)RETRO_DEVICE_ID_JOYPAD_B) {
      return g_pad_b ? 1 : 0;
    }
    if (id == (unsigned)RETRO_DEVICE_ID_JOYPAD_A) {
      return g_pad_a ? 1 : 0;
    }
    if (id == (unsigned)RETRO_DEVICE_ID_JOYPAD_L2) {
      return g_pad_l2 ? 1 : 0;
    }
    return 0;
  }
  if (device == (unsigned)RETRO_DEVICE_ANALOG) {
    if (index == (unsigned)RETRO_DEVICE_INDEX_ANALOG_LEFT) {
      return id == (unsigned)RETRO_DEVICE_ID_ANALOG_X ? g_pad_left_x
                                                      : g_pad_left_y;
    }
    if (index == (unsigned)RETRO_DEVICE_INDEX_ANALOG_RIGHT) {
      return id == (unsigned)RETRO_DEVICE_ID_ANALOG_X ? g_pad_right_x
                                                      : g_pad_right_y;
    }
  }
  return 0;
}

static int case_input_table(void) {
  tally t = {0ul, 0ul};
  uint16_t buttons[16];
  int16_t analog[T64L_ANALOG_COUNT];
  t64h_raw_pad raw;
  t64h_pad pad;
  static const unsigned mapped_ids[10] = {
      RETRO_DEVICE_ID_JOYPAD_B,   RETRO_DEVICE_ID_JOYPAD_A,
      RETRO_DEVICE_ID_JOYPAD_START, RETRO_DEVICE_ID_JOYPAD_UP,
      RETRO_DEVICE_ID_JOYPAD_DOWN, RETRO_DEVICE_ID_JOYPAD_LEFT,
      RETRO_DEVICE_ID_JOYPAD_RIGHT, RETRO_DEVICE_ID_JOYPAD_L,
      RETRO_DEVICE_ID_JOYPAD_R,   RETRO_DEVICE_ID_JOYPAD_L2};
  static const uint32_t raw_bits[10] = {
      T64H_RAW_A,          T64H_RAW_B,          T64H_RAW_START,
      T64H_RAW_DPAD_UP,    T64H_RAW_DPAD_DOWN,  T64H_RAW_DPAD_LEFT,
      T64H_RAW_DPAD_RIGHT, T64H_RAW_LEFT_SHOULDER, T64H_RAW_RIGHT_SHOULDER,
      0u};
  static const uint16_t pad_bits[10] = {
      T64H_PAD_A, T64H_PAD_B, T64H_PAD_START, T64H_PAD_UP, T64H_PAD_DOWN,
      T64H_PAD_LEFT, T64H_PAD_RIGHT, T64H_PAD_L, T64H_PAD_R, T64H_PAD_Z};
  static const unsigned unmapped_ids[6] = {
      RETRO_DEVICE_ID_JOYPAD_Y,      RETRO_DEVICE_ID_JOYPAD_X,
      RETRO_DEVICE_ID_JOYPAD_SELECT, RETRO_DEVICE_ID_JOYPAD_R2,
      RETRO_DEVICE_ID_JOYPAD_L3,     RETRO_DEVICE_ID_JOYPAD_R3};
  size_t i;

  /* An all-zero read is the present, neutral raw pad and the neutral logical pad. */
  (void)memset(buttons, 0, sizeof buttons);
  (void)memset(analog, 0, sizeof analog);
  (void)memset(&raw, 0xff, sizeof raw);
  pad = t64l_retropad_to_raw(buttons, analog, &raw);
  CHECK(&t, raw.present == 1);
  CHECK(&t, raw.buttons == 0u);
  CHECK(&t, raw.left_trigger == 0);
  CHECK(&t, raw.right_trigger == 0);
  CHECK(&t, raw.left_x == 0 && raw.left_y == 0);
  CHECK(&t, raw.right_x == 0 && raw.right_y == 0);
  CHECK(&t, pad.buttons == 0u);
  CHECK(&t, pad.x == 0 && pad.y == 0);

  /* Every mapped digital ID sets exactly its one raw bit and the SDL-parity mask. */
  for (i = 0u; i < 10u; i++) {
    unsigned id = mapped_ids[i];

    (void)memset(buttons, 0, sizeof buttons);
    (void)memset(analog, 0, sizeof analog);
    buttons[id] = 1u;
    (void)memset(&raw, 0, sizeof raw);
    pad = t64l_retropad_to_raw(buttons, analog, &raw);
    CHECK(&t, raw.buttons == raw_bits[i]);
    CHECK(&t, pad.buttons == pad_bits[i]);
    if (id == (unsigned)RETRO_DEVICE_ID_JOYPAD_L2) {
      CHECK(&t, raw.left_trigger == 32767);
    } else {
      CHECK(&t, raw.left_trigger == 0);
    }
  }

  /* The six unmapped IDs leave the raw and logical pads neutral. */
  for (i = 0u; i < 6u; i++) {
    (void)memset(buttons, 0, sizeof buttons);
    (void)memset(analog, 0, sizeof analog);
    buttons[unmapped_ids[i]] = 1u;
    (void)memset(&raw, 0, sizeof raw);
    pad = t64l_retropad_to_raw(buttons, analog, &raw);
    CHECK(&t, raw.buttons == 0u);
    CHECK(&t, raw.left_trigger == 0);
    CHECK(&t, pad.buttons == 0u);
    CHECK(&t, pad.x == 0 && pad.y == 0);
  }

  /* The analog axes pass through as raw int16; t64h_map_pad does every scale,
   * clamp, dead zone and the vertical complement. A right-stick value below
   * 2048 sets no C button. */
  (void)memset(buttons, 0, sizeof buttons);
  analog[T64L_ANALOG_LEFT_X] = 12345;
  analog[T64L_ANALOG_LEFT_Y] = -23456;
  analog[T64L_ANALOG_RIGHT_X] = 2047;
  analog[T64L_ANALOG_RIGHT_Y] = -2047;
  (void)memset(&raw, 0, sizeof raw);
  pad = t64l_retropad_to_raw(buttons, analog, &raw);
  CHECK(&t, raw.left_x == 12345);
  CHECK(&t, raw.left_y == -23456);
  CHECK(&t, raw.right_x == 2047);
  CHECK(&t, raw.right_y == -2047);
  CHECK(&t, pad.buttons == 0u);
  CHECK(&t, pad.x == t64h_map_axis(12345, 0));
  CHECK(&t, pad.y == t64h_map_axis(-23456, 1));

  /* At the raw 2048 threshold the right stick sets the C buttons. */
  analog[T64L_ANALOG_RIGHT_X] = 2048;
  analog[T64L_ANALOG_RIGHT_Y] = -2048;
  pad = t64l_retropad_to_raw(buttons, analog, &raw);
  CHECK(&t, pad.buttons == (uint16_t)(T64H_PAD_C_RIGHT | T64H_PAD_C_UP));
  analog[T64L_ANALOG_RIGHT_X] = -2048;
  analog[T64L_ANALOG_RIGHT_Y] = 2048;
  pad = t64l_retropad_to_raw(buttons, analog, &raw);
  CHECK(&t, pad.buttons == (uint16_t)(T64H_PAD_C_LEFT | T64H_PAD_C_DOWN));

  return report("libretro.input.table", &t);
}

/* Fill the machine's event queue to T64_STATUS_QUEUE_FULL. Returns the number of
 * events accepted; the caller asserts it is the full 256. */
static t64_status input_fill_queue(size_t *accepted_out) {
  t64_machine *machine = t64l_test_machine();
  uint64_t tick = t64l_test_tick();
  size_t accepted = 0u;
  t64_status status = T64_STATUS_NOT_READY;

  if (accepted_out != NULL) {
    *accepted_out = 0u;
  }
  if (machine == NULL) {
    return status;
  }
  for (;;) {
    status = t64_machine_queue_input(machine, tick, 0u, 0u, 0, 0);
    if (status != T64_STATUS_OK) {
      break;
    }
    accepted++;
  }
  if (accepted_out != NULL) {
    *accepted_out = accepted;
  }
  return status;
}

static int case_input_queue(void) {
  tally t = {0ul, 0ul};
  struct retro_game_info info;
  uint8_t *bytes = NULL;
  uint16_t queued = 0u;
  int8_t qx = 0;
  int8_t qy = 0;
  size_t length = 0u;
  unsigned i;

  reset_recording(&g_env);
  g_env.provide_log = false;
  retro_set_environment(fake_environment);
  retro_set_input_poll(recording_input_poll);
  retro_set_input_state(scripted_input_state);
  retro_set_video_refresh(NULL);
  retro_set_audio_sample_batch(NULL);
  scripted_pad_reset();

  bytes = read_fixture(&length);
  CHECK(&t, bytes != NULL);
  if (bytes == NULL) {
    return report("libretro.input.queue", &t);
  }
  (void)memset(&info, 0, sizeof info);
  info.data = bytes;
  info.size = length;

  retro_init();
  CHECK(&t, retro_load_game(&info) == true);
  CHECK(&t, t64l_test_input_events() == 0u);

  /* A held B press queues exactly one event with the N64 A mask. */
  g_pad_b = true;
  retro_run();
  CHECK(&t, t64l_test_input_events() == 1u);
  t64l_test_last_input_triple(&queued, &qx, &qy);
  CHECK(&t, queued == T64H_PAD_A);
  CHECK(&t, qx == 0 && qy == 0);
  for (i = 0u; i < 7u; i++) {
    retro_run();
  }
  CHECK(&t, t64l_test_input_events() == 1u);

  /* The release queues one more event and returns to neutral. */
  g_pad_b = false;
  retro_run();
  CHECK(&t, t64l_test_input_events() == 2u);
  t64l_test_last_input_triple(&queued, &qx, &qy);
  CHECK(&t, queued == 0u);
  for (i = 0u; i < 3u; i++) {
    retro_run();
  }
  CHECK(&t, t64l_test_input_events() == 2u);

  /* A full queue leaves the queued triple stale; a later call retries at the
   * newer guest tick and queues the pending change exactly once. The single hook
   * call observes the stale state before the pump loop retries. */
  g_pad_b = true;
  t64l_test_sample_input();
  {
    size_t accepted = 0u;
    uint64_t bound = t64l_test_tick();

    CHECK(&t, input_fill_queue(&accepted) == T64_STATUS_QUEUE_FULL);
    CHECK(&t, accepted > 0u);
    CHECK(&t, t64l_test_input_hook_once(t64l_test_tick(), &bound) == 0);
    CHECK(&t, bound == t64l_test_tick());
  }
  CHECK(&t, t64l_test_input_events() == 2u);
  t64l_test_last_input_triple(&queued, &qx, &qy);
  CHECK(&t, queued == 0u);
  retro_run();
  CHECK(&t, t64l_test_input_events() == 3u);
  t64l_test_last_input_triple(&queued, &qx, &qy);
  CHECK(&t, queued == T64H_PAD_A);

  retro_unload_game();

  /* An all-zero read enqueues zero events across many runs. */
  scripted_pad_reset();
  CHECK(&t, retro_load_game(&info) == true);
  for (i = 0u; i < 5u; i++) {
    retro_run();
  }
  CHECK(&t, t64l_test_input_events() == 0u);
  t64l_test_last_input_triple(&queued, &qx, &qy);
  CHECK(&t, queued == 0u);

  /* The tracked scripted input run (fixed values, authored behavior): exactly
   * one queue event per change, with the expected N64 mask. */
  g_pad_b = true;
  for (i = 0u; i < 3u; i++) {
    retro_run();
  }
  CHECK(&t, t64l_test_input_events() == 1u);
  t64l_test_last_input_triple(&queued, &qx, &qy);
  CHECK(&t, queued == T64H_PAD_A);
  g_pad_b = false;
  retro_run();
  CHECK(&t, t64l_test_input_events() == 2u);
  t64l_test_last_input_triple(&queued, &qx, &qy);
  CHECK(&t, queued == 0u);

  /* The right stick at the raw 2048 threshold sets C-right. */
  g_pad_right_x = 2048;
  for (i = 0u; i < 2u; i++) {
    retro_run();
  }
  CHECK(&t, t64l_test_input_events() == 3u);
  t64l_test_last_input_triple(&queued, &qx, &qy);
  CHECK(&t, queued == T64H_PAD_C_RIGHT);
  g_pad_right_x = 0;
  retro_run();
  CHECK(&t, t64l_test_input_events() == 4u);
  t64l_test_last_input_triple(&queued, &qx, &qy);
  CHECK(&t, queued == 0u);

  /* L2 is the digital Z, one event on the press and one on the release. */
  g_pad_l2 = true;
  for (i = 0u; i < 2u; i++) {
    retro_run();
  }
  CHECK(&t, t64l_test_input_events() == 5u);
  t64l_test_last_input_triple(&queued, &qx, &qy);
  CHECK(&t, queued == T64H_PAD_Z);
  g_pad_l2 = false;
  retro_run();
  CHECK(&t, t64l_test_input_events() == 6u);
  t64l_test_last_input_triple(&queued, &qx, &qy);
  CHECK(&t, queued == 0u);

  retro_unload_game();
  retro_deinit();
  free(bytes);
  return report("libretro.input.queue", &t);
}

/* ---- save shadow: memory surface, run-0 import, every-run export ---------- */

#define T64L_TITLE_SAVE_BYTES 32768u

static bool bytes_all(const uint8_t *bytes, size_t length, uint8_t value) {
  size_t i;

  for (i = 0u; i < length; i++) {
    if (bytes[i] != value) {
      return false;
    }
  }
  return true;
}

static int case_save_shadow(void) {
  tally t = {0ul, 0ul};
  struct retro_game_info info;
  uint8_t *bytes = NULL;
  uint8_t *shadow;
  size_t length = 0u;
  t64_save_info save_info = (t64_save_info)T64_SAVE_INFO_INIT;

  reset_recording(&g_env);
  g_env.provide_log = false;
  retro_set_environment(fake_environment);
  retro_set_input_poll(NULL);
  retro_set_input_state(NULL);
  retro_set_video_refresh(NULL);

  /* Before load there is no shadow for any id. */
  CHECK(&t, retro_get_memory_data((unsigned)RETRO_MEMORY_SAVE_RAM) == NULL);
  CHECK(&t, retro_get_memory_size((unsigned)RETRO_MEMORY_SAVE_RAM) == 0u);

  retro_init();
  bytes = read_fixture(&length);
  CHECK(&t, bytes != NULL);
  if (bytes == NULL) {
    retro_deinit();
    return report("libretro.save.shadow", &t);
  }
  (void)memset(&info, 0, sizeof info);
  info.data = bytes;
  info.size = length;

  CHECK(&t, retro_load_game(&info) == true);
  CHECK(&t, strcmp(t64l_test_profile_id(), T64H_DEMO_PROFILE_ID) == 0);

  /* The demo profile exposes a 32,768-byte SRAM shadow, blank-filled 0x00. */
  shadow = (uint8_t *)retro_get_memory_data((unsigned)RETRO_MEMORY_SAVE_RAM);
  CHECK(&t, shadow != NULL);
  CHECK(&t, shadow == t64l_test_save_shadow());
  CHECK(&t, retro_get_memory_size((unsigned)RETRO_MEMORY_SAVE_RAM) ==
                (size_t)T64L_TITLE_SAVE_BYTES);
  CHECK(&t, t64l_test_save_size() == T64L_TITLE_SAVE_BYTES);
  CHECK(&t, t64l_test_save_kind() == T64_SAVE_SRAM_32K);
  if (shadow != NULL) {
    CHECK(&t, bytes_all(shadow, T64L_TITLE_SAVE_BYTES, 0x00u));
    CHECK(&t, shadow[0] == 0x00u);
    CHECK(&t, shadow[T64L_TITLE_SAVE_BYTES - 1u] == 0x00u);
  }

  /* Every other memory id answers NULL / 0 while loaded. */
  CHECK(&t, retro_get_memory_data((unsigned)RETRO_MEMORY_SYSTEM_RAM) == NULL);
  CHECK(&t, retro_get_memory_size((unsigned)RETRO_MEMORY_SYSTEM_RAM) == 0u);
  CHECK(&t, retro_get_memory_data(99u) == NULL);
  CHECK(&t, retro_get_memory_size(99u) == 0u);

  /* A retail-kind query against the demo (SRAM) machine is a mismatch, not a
   * size source. */
  CHECK(&t, t64l_test_machine() != NULL);
  CHECK(&t, t64_machine_save_info(t64l_test_machine(), T64_SAVE_EEPROM_4K,
                                  &save_info) == T64_STATUS_SAVE_DEVICE_MISMATCH);

  /* A byte the frontend writes into the shadow after load is untouched until
   * run 0: the load never exports and the import waits for run 0. */
  CHECK(&t, t64l_test_save_imports() == 0u);
  CHECK(&t, t64l_test_save_write_generation() == 0u);
  if (shadow != NULL) {
    shadow[0] = 0xA5u;
    shadow[T64L_TITLE_SAVE_BYTES - 1u] = 0x5Au;
    CHECK(&t, shadow[0] == 0xA5u);
    CHECK(&t, shadow[T64L_TITLE_SAVE_BYTES - 1u] == 0x5Au);
    CHECK(&t, t64l_test_save_imports() == 0u);
  }

  /* Run 0 imports the shadow: write_generation becomes 1 and the shadow is
   * unchanged (the title guest writes no SRAM). */
  retro_run();
  CHECK(&t, t64l_test_save_imports() == 1u);
  CHECK(&t, t64l_test_save_write_generation() == 1u);
  if (shadow != NULL) {
    CHECK(&t, shadow[0] == 0xA5u);
    CHECK(&t, shadow[T64L_TITLE_SAVE_BYTES - 1u] == 0x5Au);
  }

  /* Every run exports: a byte written into the shadow after run 0 (no import)
   * is overwritten by the machine's save on the next run. */
  if (shadow != NULL) {
    shadow[0] = 0x11u;
    retro_run();
    CHECK(&t, shadow[0] == 0xA5u);
    CHECK(&t, t64l_test_save_imports() == 1u);
  }

  /* retro_reset clears the run index and resets the machine save; the next run
   * re-imports the shadow (the post-reset path). */
  retro_reset();
  CHECK(&t, t64l_test_run_index() == 0u);
  retro_run();
  CHECK(&t, t64l_test_save_imports() == 2u);
  CHECK(&t, t64l_test_save_write_generation() == 1u);
  if (shadow != NULL) {
    CHECK(&t, shadow[0] == 0xA5u);
  }

  /* Unload frees the shadow; the memory surface answers NULL / 0 again. */
  retro_unload_game();
  CHECK(&t, retro_get_memory_data((unsigned)RETRO_MEMORY_SAVE_RAM) == NULL);
  CHECK(&t, retro_get_memory_size((unsigned)RETRO_MEMORY_SAVE_RAM) == 0u);

  /* A reload gets a fresh blank-filled shadow. */
  CHECK(&t, retro_load_game(&info) == true);
  shadow = (uint8_t *)retro_get_memory_data((unsigned)RETRO_MEMORY_SAVE_RAM);
  CHECK(&t, shadow != NULL);
  CHECK(&t, t64l_test_save_imports() == 0u);
  if (shadow != NULL) {
    CHECK(&t, bytes_all(shadow, T64L_TITLE_SAVE_BYTES, 0x00u));
  }
  retro_unload_game();
  retro_deinit();

  free(bytes);
  return report("libretro.save.shadow", &t);
}

/* ---- retail 512-byte exposure and the hidden -e4k guest-write proof ------ */

#define T64L_E4K_FIXTURE_PATH "build/fixtures/phase09-eeprom-rw-e4k-v1.z64"
#define T64L_E4K_PROFILE_ID "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-e4k"
#define T64L_RETAIL_SAVE_BYTES 512u
#define T64L_EEPROM_BLOCK_BYTES 8u

static int case_save_retail_descriptor(void) {
  tally t = {0ul, 0ul};
  struct retro_game_info info;
  uint8_t *retail = NULL;
  uint8_t *e4k = NULL;
  size_t retail_length = 0u;
  size_t e4k_length = 0u;
  uint8_t preseed[T64L_RETAIL_SAVE_BYTES];
  uint8_t post[T64L_RETAIL_SAVE_BYTES];
  char pre_sha[T64H_SHA256_HEX_SIZE];
  char post_sha[T64H_SHA256_HEX_SIZE];
  uint8_t *shadow;
  size_t i;

  reset_recording(&g_env);
  g_env.provide_log = false;
  retro_set_environment(fake_environment);
  retro_set_input_poll(NULL);
  retro_set_input_state(NULL);
  retro_set_video_refresh(NULL);
  retro_init();

  /* The retail fixture exposes exactly 512 bytes of EEPROM 4K, blank 0xFF. */
  retail = read_fixture_path(T64L_RETAIL_FIXTURE_PATH, &retail_length);
  CHECK(&t, retail != NULL);
  if (retail != NULL) {
    t64l_test_set_admission_profile(NULL);
    (void)memset(&info, 0, sizeof info);
    info.data = retail;
    info.size = retail_length;
    CHECK(&t, retro_load_game(&info) == true);
    CHECK(&t, strcmp(t64l_test_profile_id(), T64H_RETAIL_PROFILE_ID) == 0);
    CHECK(&t, retro_get_memory_size((unsigned)RETRO_MEMORY_SAVE_RAM) ==
                  (size_t)T64L_RETAIL_SAVE_BYTES);
    CHECK(&t, t64l_test_save_size() == T64L_RETAIL_SAVE_BYTES);
    CHECK(&t, t64l_test_save_kind() == T64_SAVE_EEPROM_4K);
    shadow = (uint8_t *)retro_get_memory_data((unsigned)RETRO_MEMORY_SAVE_RAM);
    CHECK(&t, shadow != NULL);
    if (shadow != NULL) {
      CHECK(&t, bytes_all(shadow, T64L_RETAIL_SAVE_BYTES, 0xFFu));
    }
    retro_unload_game();
    free(retail);
  }

  /* The hidden override admits the 5,584-byte fixture under the -e4k profile;
   * its guest writes block 0x01 (offsets 8..15) on the first field. */
  e4k = read_fixture_path(T64L_E4K_FIXTURE_PATH, &e4k_length);
  CHECK(&t, e4k != NULL);
  if (e4k != NULL) {
    t64l_test_set_admission_profile(T64L_E4K_PROFILE_ID);
    (void)memset(&info, 0, sizeof info);
    info.data = e4k;
    info.size = e4k_length;
    CHECK(&t, retro_load_game(&info) == true);
    CHECK(&t, strcmp(t64l_test_profile_id(), T64L_E4K_PROFILE_ID) == 0);
    CHECK(&t, retro_get_memory_size((unsigned)RETRO_MEMORY_SAVE_RAM) ==
                  (size_t)T64L_RETAIL_SAVE_BYTES);
    CHECK(&t, t64l_test_save_kind() == T64_SAVE_EEPROM_4K);
    shadow = (uint8_t *)retro_get_memory_data((unsigned)RETRO_MEMORY_SAVE_RAM);
    CHECK(&t, shadow != NULL);
    if (shadow != NULL) {
      /* The deterministic pre-seed, copied in by the frontend after load. */
      for (i = 0u; i < T64L_RETAIL_SAVE_BYTES; i++) {
        preseed[i] = (uint8_t)((i * 37u + 11u) & 0xFFu);
        shadow[i] = preseed[i];
      }
      t64h_sha256_hex_of(preseed, T64L_RETAIL_SAVE_BYTES, pre_sha);
      CHECK(&t, t64l_test_save_imports() == 0u);
      CHECK(&t, memcmp(shadow, preseed, T64L_RETAIL_SAVE_BYTES) == 0);

      retro_run();
      CHECK(&t, t64l_test_save_imports() == 1u);
      CHECK(&t, t64l_test_save_write_generation() == 1u);

      (void)memcpy(post, shadow, T64L_RETAIL_SAVE_BYTES);
      {
        bool others_unchanged = true;

        for (i = 0u; i < T64L_RETAIL_SAVE_BYTES; i++) {
          if (i >= T64L_EEPROM_BLOCK_BYTES &&
              i < 2u * T64L_EEPROM_BLOCK_BYTES) {
            continue;
          }
          if (post[i] != preseed[i]) {
            others_unchanged = false;
          }
        }
        CHECK(&t, others_unchanged);
      }
      for (i = 0u; i < T64L_EEPROM_BLOCK_BYTES; i++) {
        CHECK(&t, post[T64L_EEPROM_BLOCK_BYTES + i] ==
                      (uint8_t)(0x11u + (uint8_t)i));
      }
      t64h_sha256_hex_of(post, T64L_RETAIL_SAVE_BYTES, post_sha);
      /* A no-op or wrong-kind export leaves the pre-seed identical and fails
       * here. */
      CHECK(&t, strcmp(pre_sha, post_sha) != 0);
      CHECK(&t, memcmp(post, preseed, T64L_RETAIL_SAVE_BYTES) != 0);
    }
    retro_unload_game();
    free(e4k);
  }

  t64l_test_set_admission_profile(NULL);
  retro_deinit();
  return report("libretro.save.retail-descriptor", &t);
}

/* ---- two-cycle .srm round-trip and the unsupported save-state surface ----- */

#define T64L_PRESEED_PATH "build/fixtures/save-preseed.srm"
#define T64L_CYCLE1_PATH "build/fixtures/save-cycle1.srm"

static bool write_bytes_path(const char *path, const uint8_t *bytes,
                             size_t length) {
  FILE *file = fopen(path, "wb");
  bool ok;

  if (file == NULL) {
    return false;
  }
  ok = fwrite(bytes, 1u, length, file) == length;
  (void)fclose(file);
  return ok;
}

static int case_save_roundtrip(void) {
  tally t = {0ul, 0ul};
  struct retro_game_info info;
  uint8_t *e4k = NULL;
  uint8_t *cycle1 = NULL;
  size_t e4k_length = 0u;
  size_t cycle1_length = 0u;
  uint8_t preseed[T64L_RETAIL_SAVE_BYTES];
  uint8_t first_image[T64L_RETAIL_SAVE_BYTES];
  uint8_t second_image[T64L_RETAIL_SAVE_BYTES];
  char preseed_sha[T64H_SHA256_HEX_SIZE];
  char first_sha[T64H_SHA256_HEX_SIZE];
  char second_sha[T64H_SHA256_HEX_SIZE];
  uint8_t *shadow;
  size_t i;

  /* The deterministic pre-seed, written only under the ignored build tree. */
  for (i = 0u; i < T64L_RETAIL_SAVE_BYTES; i++) {
    preseed[i] = (uint8_t)((i * 37u + 11u) & 0xFFu);
  }
  CHECK(&t, write_bytes_path(T64L_PRESEED_PATH, preseed,
                             T64L_RETAIL_SAVE_BYTES));
  t64h_sha256_hex_of(preseed, T64L_RETAIL_SAVE_BYTES, preseed_sha);

  reset_recording(&g_env);
  g_env.provide_log = false;
  retro_set_environment(fake_environment);
  retro_set_input_poll(NULL);
  retro_set_input_state(NULL);
  retro_set_video_refresh(NULL);
  retro_init();

  e4k = read_fixture_path(T64L_E4K_FIXTURE_PATH, &e4k_length);
  CHECK(&t, e4k != NULL);
  if (e4k == NULL) {
    retro_deinit();
    return report("libretro.save.roundtrip", &t);
  }
  (void)memset(&info, 0, sizeof info);
  info.data = e4k;
  info.size = e4k_length;
  t64l_test_set_admission_profile(T64L_E4K_PROFILE_ID);

  /* Cycle 1: load, copy the pre-seed into the shadow (the frontend's post-load
   * step), assert it is untouched until run 0, then run one field. */
  CHECK(&t, retro_load_game(&info) == true);
  CHECK(&t, retro_get_memory_size((unsigned)RETRO_MEMORY_SAVE_RAM) ==
                (size_t)T64L_RETAIL_SAVE_BYTES);
  /* Save states stay unsupported after a successful load. */
  CHECK(&t, retro_serialize_size() == 0u);
  CHECK(&t, retro_serialize(NULL, 0u) == false);
  CHECK(&t, retro_unserialize(NULL, 0u) == false);

  shadow = (uint8_t *)retro_get_memory_data((unsigned)RETRO_MEMORY_SAVE_RAM);
  CHECK(&t, shadow != NULL);
  if (shadow != NULL) {
    (void)memcpy(shadow, preseed, T64L_RETAIL_SAVE_BYTES);
    CHECK(&t, t64l_test_save_imports() == 0u);
    CHECK(&t, memcmp(shadow, preseed, T64L_RETAIL_SAVE_BYTES) == 0);

    retro_run();
    CHECK(&t, t64l_test_save_imports() == 1u);
    CHECK(&t, t64l_test_save_write_generation() == 1u);
    (void)memcpy(first_image, shadow, T64L_RETAIL_SAVE_BYTES);
    t64h_sha256_hex_of(first_image, T64L_RETAIL_SAVE_BYTES, first_sha);
    /* The guest wrote block 0x01: the image differs from the pre-seed and from
     * the 0xFF blank fill. */
    CHECK(&t, memcmp(first_image, preseed, T64L_RETAIL_SAVE_BYTES) != 0);
    CHECK(&t, strcmp(first_sha, preseed_sha) != 0);
    for (i = 0u; i < T64L_EEPROM_BLOCK_BYTES; i++) {
      CHECK(&t, first_image[T64L_EEPROM_BLOCK_BYTES + i] ==
                    (uint8_t)(0x11u + (uint8_t)i));
    }
    /* The harness writes the exported shadow to the .srm; the core never does. */
    CHECK(&t, write_bytes_path(T64L_CYCLE1_PATH, first_image,
                               T64L_RETAIL_SAVE_BYTES));
  }
  retro_unload_game();

  /* Cycle 2: load again, copy the cycle-1 file into the fresh shadow, run one
   * field, and assert the 512 bytes and SHA-256 equal the first image. */
  cycle1 = read_fixture_path(T64L_CYCLE1_PATH, &cycle1_length);
  CHECK(&t, cycle1 != NULL);
  if (cycle1 != NULL) {
    CHECK(&t, cycle1_length == T64L_RETAIL_SAVE_BYTES);
    CHECK(&t, retro_load_game(&info) == true);
    shadow = (uint8_t *)retro_get_memory_data((unsigned)RETRO_MEMORY_SAVE_RAM);
    CHECK(&t, shadow != NULL);
    if (shadow != NULL && cycle1_length == T64L_RETAIL_SAVE_BYTES) {
      (void)memcpy(shadow, cycle1, T64L_RETAIL_SAVE_BYTES);
      CHECK(&t, memcmp(shadow, first_image, T64L_RETAIL_SAVE_BYTES) == 0);

      retro_run();
      CHECK(&t, t64l_test_save_imports() == 1u);
      CHECK(&t, t64l_test_save_write_generation() == 1u);
      (void)memcpy(second_image, shadow, T64L_RETAIL_SAVE_BYTES);
      t64h_sha256_hex_of(second_image, T64L_RETAIL_SAVE_BYTES, second_sha);
      CHECK(&t, memcmp(second_image, first_image, T64L_RETAIL_SAVE_BYTES) == 0);
      CHECK(&t, strcmp(second_sha, first_sha) == 0);
    }
    retro_unload_game();
    free(cycle1);
  }

  t64l_test_set_admission_profile(NULL);
  retro_deinit();
  free(e4k);
  return report("libretro.save.roundtrip", &t);
}

/* ---- headless guest identity: SDL pump vs libretro fake frontend ----------- */

/*
 * One fixture, one shared stop/capture bound and one target(n) schedule run
 * through two in-process paths: a raw t64h_pump with an injected clock and a
 * fake-frontend libretro load. The canonical surfaces are the per-run stop
 * reason/tick, the ordered video chain (metadata plus raw RGBA SHA-256), the
 * ordered audio metadata plus pre-resample S16BE SHA-256, the final machine
 * digest, the final tick and the profile id. Raw bytes are hashed before any
 * conversion; PPM/XRGB and post-resample audio never enter the comparison.
 */
#define T64L_COMPARE_RUNS 120u
#define T64L_COMPARE_MAX_PACKETS 4096u
#define T64L_COMPARE_PRESS_FIRST_RUN 20u
#define T64L_COMPARE_PRESS_LAST_RUN 39u
#define T64L_COMPARE_RELEASE_RUN 40u

typedef struct {
  uint64_t run;
  uint64_t sequence;
  uint64_t start_tick;
  uint64_t end_tick;
  uint64_t length;
  uint32_t width;
  uint32_t height;
  uint32_t stride_bytes;
  uint32_t output_encoding;
  uint32_t field;
  char sha[65];
} compare_video_record;

typedef struct {
  uint64_t run;
  uint64_t sequence;
  uint64_t first_sample_index;
  uint64_t first_tick;
  uint64_t last_tick;
  uint64_t byte_length;
  uint64_t rate_numerator;
  uint64_t rate_denominator;
  uint32_t frame_count;
  uint32_t channels;
  uint32_t bits_per_sample;
  uint32_t encoding;
  char sha[65];
} compare_audio_record;

typedef struct {
  uint32_t terminal;
  uint32_t stop_reason;
  uint64_t tick;
} compare_run_record;

typedef struct {
  uint64_t current_run;
  compare_video_record video[T64L_COMPARE_MAX_PACKETS];
  size_t video_count;
  compare_audio_record audio[T64L_COMPARE_MAX_PACKETS];
  size_t audio_count;
  bool overflow;
} compare_sink;

typedef struct {
  compare_sink sink;
  compare_run_record runs[T64L_COMPARE_RUNS];
  uint64_t input_boundaries[2];
  unsigned input_boundary_count;
  int pump_last_pressed;
  uint8_t digest[T64_DIGEST_SIZE];
  uint64_t final_tick;
  uint64_t audio_emitted;
  char profile_id[T64_PROFILE_TEXT_CAPACITY];
} compare_path;

typedef struct {
  bool match;
  char surface[32];
  uint64_t run;
} compare_verdict;

static compare_path g_compare_pump;
static compare_path g_compare_lib;

/* The libretro path's observed input-state tick: the pump tick reached when the
 * scripted press/release first becomes visible. */
static int g_compare_last_pressed;
static uint64_t g_compare_input_ticks[2];
static unsigned g_compare_input_tick_count;

static void compare_hex_encode(const uint8_t *bytes, size_t length, char *out) {
  static const char digits[] = "0123456789abcdef";
  size_t i;

  for (i = 0u; i < length; i++) {
    out[i * 2u] = digits[(bytes[i] >> 4) & 0x0fu];
    out[i * 2u + 1u] = digits[bytes[i] & 0x0fu];
  }
  out[length * 2u] = '\0';
}

static void compare_capture_video(compare_sink *sink,
                                  const t64_video_packet_info *info,
                                  const uint8_t *bytes, size_t length) {
  compare_video_record *record;

  if (sink == NULL) {
    return;
  }
  if (info == NULL || bytes == NULL) {
    sink->overflow = true;
    return;
  }
  if (sink->video_count >= T64L_COMPARE_MAX_PACKETS) {
    sink->overflow = true;
    return;
  }
  record = &sink->video[sink->video_count++];
  record->run = sink->current_run;
  record->sequence = info->sequence;
  record->start_tick = info->start_tick;
  record->end_tick = info->end_tick;
  record->length = (uint64_t)length;
  record->width = info->width;
  record->height = info->height;
  record->stride_bytes = info->stride_bytes;
  record->output_encoding = info->output_encoding;
  record->field = info->field;
  t64h_sha256_hex_of(bytes, length, record->sha);
}

static void compare_capture_audio(compare_sink *sink,
                                  const t64_audio_packet_info *info,
                                  const uint8_t *bytes, size_t length) {
  compare_audio_record *record;

  if (sink == NULL) {
    return;
  }
  if (info == NULL || bytes == NULL) {
    sink->overflow = true;
    return;
  }
  if (sink->audio_count >= T64L_COMPARE_MAX_PACKETS) {
    sink->overflow = true;
    return;
  }
  record = &sink->audio[sink->audio_count++];
  record->run = sink->current_run;
  record->sequence = info->sequence;
  record->first_sample_index = info->first_sample_index;
  record->first_tick = info->first_tick;
  record->last_tick = info->last_tick;
  record->byte_length = info->byte_length;
  record->rate_numerator = info->rate_numerator;
  record->rate_denominator = info->rate_denominator;
  record->frame_count = info->frame_count;
  record->channels = info->channels;
  record->bits_per_sample = info->bits_per_sample;
  record->encoding = info->encoding;
  t64h_sha256_hex_of(bytes, length, record->sha);
}

/* The libretro hidden observer (void) and the pump sink (int) share the recorder. */
static void compare_raw_video(void *context, const t64_video_packet_info *info,
                              const uint8_t *bytes, size_t length) {
  compare_capture_video((compare_sink *)context, info, bytes, length);
}

static int compare_pump_video(void *context, const t64_video_packet_info *info,
                              const uint8_t *bytes, size_t length) {
  compare_capture_video((compare_sink *)context, info, bytes, length);
  return 0;
}

static void compare_raw_audio(void *context, const t64_audio_packet_info *info,
                              const uint8_t *bytes, size_t length) {
  compare_capture_audio((compare_sink *)context, info, bytes, length);
}

static int compare_pump_audio(void *context, const t64_audio_packet_info *info,
                              const uint8_t *bytes, size_t length) {
  compare_capture_audio((compare_sink *)context, info, bytes, length);
  return 0;
}

/* ---- the pump path: an injected clock at target(n), a recording sink and the
 * scripted press/release queued at the hook's current guest tick -------------- */

static uint64_t g_compare_clock_ns;

static uint64_t compare_clock_read(void *context) {
  (void)context;
  return g_compare_clock_ns;
}

typedef struct {
  compare_path *path;
} compare_pump_driver;

static int compare_pump_input(void *context, t64_machine *machine,
                              uint64_t guest_tick, uint64_t *bound) {
  compare_pump_driver *driver = (compare_pump_driver *)context;
  uint64_t run;
  int pressed;
  t64_status status;

  if (driver == NULL || driver->path == NULL || machine == NULL || bound == NULL) {
    return 1;
  }
  run = driver->path->sink.current_run;
  pressed = run >= T64L_COMPARE_PRESS_FIRST_RUN &&
            run <= T64L_COMPARE_PRESS_LAST_RUN;
  if (pressed != driver->path->pump_last_pressed) {
    status = t64_machine_queue_input(
        machine, guest_tick, 0u, (uint16_t)(pressed ? T64H_PAD_A : 0u), 0, 0);
    if (status == T64_STATUS_QUEUE_FULL) {
      /* The pump retries before passing the tick; the hook never raises bound. */
      if (guest_tick < *bound) {
        *bound = guest_tick;
      }
      return 0;
    }
    if (status != T64_STATUS_OK) {
      return 1;
    }
    driver->path->pump_last_pressed = pressed;
    if (driver->path->input_boundary_count < 2u) {
      driver->path->input_boundaries[driver->path->input_boundary_count] =
          guest_tick;
    }
    driver->path->input_boundary_count++;
  }
  return 0;
}

/* ---- the libretro path: the scripted frontend pad and boundary observation -- */

static void compare_script_reset(void) {
  g_compare_last_pressed = 0;
  g_compare_input_tick_count = 0u;
  g_compare_input_ticks[0] = 0u;
  g_compare_input_ticks[1] = 0u;
}

static int16_t RETRO_CALLCONV compare_input_state(unsigned port, unsigned device,
                                                  unsigned index, unsigned id) {
  (void)index;
  if (port == 0u && device == (unsigned)RETRO_DEVICE_JOYPAD &&
      id == (unsigned)RETRO_DEVICE_ID_JOYPAD_B) {
    const uint64_t run = t64l_test_run_index() + 1u;
    const int pressed =
        run >= T64L_COMPARE_PRESS_FIRST_RUN &&
        run <= T64L_COMPARE_PRESS_LAST_RUN;

    if (pressed != g_compare_last_pressed) {
      if (g_compare_input_tick_count < 2u) {
        g_compare_input_ticks[g_compare_input_tick_count] = t64l_test_tick();
      }
      g_compare_input_tick_count++;
      g_compare_last_pressed = pressed;
    }
    return (int16_t)(pressed != 0);
  }
  return 0;
}

/* ---- the two drivers ------------------------------------------------------- */

static bool run_pump_compare(const uint8_t *bytes, size_t length,
                             compare_path *out) {
  static uint8_t video_buffer[T64H_VIDEO_BUFFER_BYTES];
  static uint8_t audio_buffer[T64H_AUDIO_BUFFER_BYTES];
  static uint8_t text_buffer[T64H_TEXT_BUFFER_BYTES];
  t64_host_allocator allocator = (t64_host_allocator)T64H_DEFAULT_ALLOCATOR;
  t64_machine *machine = NULL;
  char profile_id[T64_PROFILE_TEXT_CAPACITY];
  t64h_config config;
  t64h_pump pump;
  compare_pump_driver driver;
  uint64_t n;
  bool ok;

  (void)memset(out, 0, sizeof *out);
  (void)memset(&driver, 0, sizeof driver);
  driver.path = out;
  profile_id[0] = '\0';
  if (t64h_admit_content(&allocator, bytes, length, &machine, profile_id) !=
          T64_STATUS_OK ||
      machine == NULL) {
    return false;
  }
  (void)memcpy(out->profile_id, profile_id, sizeof out->profile_id);

  (void)memset(&config, 0, sizeof config);
  config.machine = machine;
  config.clock = compare_clock_read;
  config.clock_context = NULL;
  config.sinks.context = &out->sink;
  config.sinks.video = compare_pump_video;
  config.sinks.audio = compare_pump_audio;
  config.sinks.text = NULL;
  config.video_buffer = video_buffer;
  config.video_capacity = sizeof video_buffer;
  config.audio_buffer = audio_buffer;
  config.audio_capacity = sizeof audio_buffer;
  config.text_buffer = text_buffer;
  config.text_capacity = sizeof text_buffer;
  config.input = compare_pump_input;
  config.input_context = &driver;
  g_compare_clock_ns = 0u;
  if (t64h_pump_init(&pump, &config) != T64H_OK) {
    t64_machine_destroy(machine);
    return false;
  }

  for (n = 1u; n <= T64L_COMPARE_RUNS; n++) {
    t64h_step_result result;
    t64h_status status;

    out->sink.current_run = n;
    g_compare_clock_ns = t64l_target_tick(n) * T64H_TICK_NS;
    (void)memset(&result, 0, sizeof result);
    status = t64h_pump_step(&pump, UINT64_MAX, &result);
    if (status != T64H_OK && status != T64H_TERMINAL) {
      t64_machine_destroy(machine);
      return false;
    }
    out->runs[n - 1u].terminal = pump.terminal != 0 ? 1u : 0u;
    out->runs[n - 1u].stop_reason = result.stop_reason;
    out->runs[n - 1u].tick = result.tick;
  }
  out->final_tick = pump.tick;
  out->audio_emitted = t64l_audio_target(T64L_COMPARE_RUNS);
  ok = t64_machine_digest(machine, out->digest) == T64_STATUS_OK;
  t64_machine_destroy(machine);
  return ok;
}

static bool run_libretro_compare(const uint8_t *bytes, size_t length,
                                 compare_path *out, bool perturb) {
  struct retro_game_info info;
  uint64_t n;
  bool ok;

  (void)memset(out, 0, sizeof *out);
  reset_recording(&g_env);
  g_env.provide_log = true;
  retro_set_environment(fake_environment);
  retro_set_video_refresh(recording_video);
  retro_set_input_poll(NULL);
  retro_set_input_state(compare_input_state);
  retro_set_audio_sample_batch(recording_audio_batch);
  compare_script_reset();
  retro_init();
  (void)memset(&info, 0, sizeof info);
  info.data = bytes;
  info.size = length;
  if (!retro_load_game(&info)) {
    retro_deinit();
    return false;
  }
  (void)memcpy(out->profile_id, t64l_test_profile_id(), sizeof out->profile_id);
  t64l_test_set_raw_video_sink(compare_raw_video, &out->sink);
  t64l_test_set_raw_audio_sink(compare_raw_audio, &out->sink);

  for (n = 1u; n <= T64L_COMPARE_RUNS; n++) {
    out->sink.current_run = n;
    if (perturb && n == 11u) {
      /* One controlled mismatch: after run 10 the libretro path is put into the
       * terminal state, so run 11 does not advance and its terminal surface
       * differs from the pump path's. The guest input schedule is untouched. */
      t64l_test_set_terminal(true);
    }
    retro_run();
    out->runs[n - 1u].terminal = t64l_test_terminal() ? 1u : 0u;
    out->runs[n - 1u].stop_reason = t64l_test_last_stop_reason();
    out->runs[n - 1u].tick = t64l_test_tick();
  }
  out->final_tick = t64l_test_tick();
  out->audio_emitted = t64l_test_audio_emitted();
  ok = t64l_test_digest(out->digest);
  out->input_boundary_count = g_compare_input_tick_count;
  out->input_boundaries[0] = g_compare_input_ticks[0];
  out->input_boundaries[1] = g_compare_input_ticks[1];

  t64l_test_set_raw_video_sink(NULL, NULL);
  t64l_test_set_raw_audio_sink(NULL, NULL);
  t64l_test_set_terminal(false);
  retro_unload_game();
  retro_deinit();
  return ok;
}

/* ---- the surface comparator and the fixed-key records ---------------------- */

static compare_verdict compare_pass(void) {
  compare_verdict verdict;

  verdict.match = true;
  (void)snprintf(verdict.surface, sizeof verdict.surface, "none");
  verdict.run = 0u;
  return verdict;
}

static compare_verdict compare_fail(const char *surface, uint64_t run) {
  compare_verdict verdict;

  verdict.match = false;
  (void)snprintf(verdict.surface, sizeof verdict.surface, "%s", surface);
  verdict.run = run;
  return verdict;
}

static compare_verdict compare_paths(const compare_path *pump,
                                     const compare_path *lib) {
  size_t i;

  for (i = 0u; i < (size_t)T64L_COMPARE_RUNS; i++) {
    if (pump->runs[i].terminal != lib->runs[i].terminal) {
      return compare_fail("terminal", (uint64_t)i + 1u);
    }
    if (pump->runs[i].stop_reason != lib->runs[i].stop_reason) {
      return compare_fail("stop_reason", (uint64_t)i + 1u);
    }
    if (pump->runs[i].tick != lib->runs[i].tick) {
      return compare_fail("tick", (uint64_t)i + 1u);
    }
  }
  if (pump->sink.video_count != lib->sink.video_count) {
    return compare_fail("video_count", 0u);
  }
  for (i = 0u; i < pump->sink.video_count; i++) {
    const compare_video_record *a = &pump->sink.video[i];
    const compare_video_record *b = &lib->sink.video[i];

    if (a->run != b->run) {
      return compare_fail("video.run", a->run);
    }
    if (a->sequence != b->sequence) {
      return compare_fail("video.sequence", a->run);
    }
    if (a->width != b->width) {
      return compare_fail("video.width", a->run);
    }
    if (a->height != b->height) {
      return compare_fail("video.height", a->run);
    }
    if (a->stride_bytes != b->stride_bytes) {
      return compare_fail("video.stride", a->run);
    }
    if (a->output_encoding != b->output_encoding) {
      return compare_fail("video.encoding", a->run);
    }
    if (a->field != b->field) {
      return compare_fail("video.field", a->run);
    }
    if (a->start_tick != b->start_tick) {
      return compare_fail("video.start_tick", a->run);
    }
    if (a->end_tick != b->end_tick) {
      return compare_fail("video.end_tick", a->run);
    }
    if (a->length != b->length) {
      return compare_fail("video.length", a->run);
    }
    if (strcmp(a->sha, b->sha) != 0) {
      return compare_fail("video.rgba", a->run);
    }
  }
  if (pump->sink.audio_count != lib->sink.audio_count) {
    return compare_fail("audio_count", 0u);
  }
  for (i = 0u; i < pump->sink.audio_count; i++) {
    const compare_audio_record *a = &pump->sink.audio[i];
    const compare_audio_record *b = &lib->sink.audio[i];

    if (a->run != b->run) {
      return compare_fail("audio.run", a->run);
    }
    if (a->sequence != b->sequence) {
      return compare_fail("audio.sequence", a->run);
    }
    if (a->first_sample_index != b->first_sample_index) {
      return compare_fail("audio.first_sample_index", a->run);
    }
    if (a->first_tick != b->first_tick) {
      return compare_fail("audio.first_tick", a->run);
    }
    if (a->last_tick != b->last_tick) {
      return compare_fail("audio.last_tick", a->run);
    }
    if (a->rate_numerator != b->rate_numerator) {
      return compare_fail("audio.rate_numerator", a->run);
    }
    if (a->rate_denominator != b->rate_denominator) {
      return compare_fail("audio.rate_denominator", a->run);
    }
    if (a->frame_count != b->frame_count) {
      return compare_fail("audio.frame_count", a->run);
    }
    if (a->channels != b->channels) {
      return compare_fail("audio.channels", a->run);
    }
    if (a->bits_per_sample != b->bits_per_sample) {
      return compare_fail("audio.bits", a->run);
    }
    if (a->encoding != b->encoding) {
      return compare_fail("audio.encoding", a->run);
    }
    if (a->byte_length != b->byte_length) {
      return compare_fail("audio.byte_length", a->run);
    }
    if (strcmp(a->sha, b->sha) != 0) {
      return compare_fail("audio.pcm", a->run);
    }
  }
  if (memcmp(pump->digest, lib->digest, sizeof pump->digest) != 0) {
    return compare_fail("digest", 0u);
  }
  if (pump->final_tick != lib->final_tick) {
    return compare_fail("final_tick", 0u);
  }
  if (strcmp(pump->profile_id, lib->profile_id) != 0) {
    return compare_fail("profile_id", 0u);
  }
  if (pump->input_boundary_count != lib->input_boundary_count) {
    return compare_fail("input_boundaries", 0u);
  }
  for (i = 0u; i < pump->input_boundary_count && i < 2u; i++) {
    if (pump->input_boundaries[i] != lib->input_boundaries[i]) {
      return compare_fail("input_boundary", (uint64_t)i + 1u);
    }
  }
  return compare_pass();
}

static uint64_t compare_audio_frames(const compare_path *path) {
  uint64_t total = 0u;
  size_t i;

  for (i = 0u; i < path->sink.audio_count; i++) {
    total += path->sink.audio[i].frame_count;
  }
  return total;
}

static bool compare_write_identity(const compare_path *lib,
                                   const compare_verdict *verdict) {
  char digest_hex[65];
  char divergence[64];
  char line[1024];
  int written;

  compare_hex_encode(lib->digest, T64_DIGEST_SIZE, digest_hex);
  if (verdict->match) {
    (void)snprintf(divergence, sizeof divergence, "none");
  } else {
    (void)snprintf(divergence, sizeof divergence, "%s@%llu", verdict->surface,
                   (unsigned long long)verdict->run);
  }
  written = snprintf(
      line, sizeof line,
      "{\"result\":\"%s\",\"runs\":%u,\"capture_tick\":%llu,"
      "\"profile_id\":\"%s\",\"build_id\":\"%s\",\"digest\":\"%s\","
      "\"video_packets\":%llu,\"audio_packets\":%llu,\"audio_frames\":%llu,"
      "\"first_divergence\":\"%s\"}\n",
      verdict->match ? "PASS" : "FALLBACK", (unsigned)T64L_COMPARE_RUNS,
      (unsigned long long)t64l_target_tick((uint64_t)T64L_COMPARE_RUNS),
      lib->profile_id, t64_build_identity(), digest_hex,
      (unsigned long long)lib->sink.video_count,
      (unsigned long long)lib->sink.audio_count,
      (unsigned long long)compare_audio_frames(lib), divergence);
  if (written < 0 || (size_t)written >= sizeof line) {
    return false;
  }
  return t64h_private_file_write("build/libretro-compare/identity.json", line) ==
         T64H_OK;
}

/* The shipped summary line keeps exactly its seven fixed keys. */
static bool compare_summary_keys_ok(void) {
  static const char *const keys[] = {
      "runs=",           "audio_frames=", "input_events=", "sram_bytes=",
      "save_import=",    "save_generation=", "terminal="};
  unsigned i;

  for (i = 0u; i < g_log_count; i++) {
    const char *line = g_log_lines[i];

    if (strncmp(line, "[libretro] summary ", 19) == 0) {
      const char *at;
      unsigned equals = 0u;
      size_t k;

      for (at = line; *at != '\0'; at++) {
        if (*at == '=') {
          equals++;
        }
      }
      if (equals != 7u) {
        return false;
      }
      for (k = 0u; k < sizeof keys / sizeof keys[0]; k++) {
        if (strstr(line, keys[k]) == NULL) {
          return false;
        }
      }
      return true;
    }
  }
  return false;
}

static bool compare_input_boundaries_ok(const compare_path *pump,
                                        const compare_path *lib) {
  if (pump->input_boundary_count != 2u || lib->input_boundary_count != 2u) {
    return false;
  }
  return pump->input_boundaries[0] == t64l_target_tick(19u) &&
         pump->input_boundaries[1] == t64l_target_tick(39u) &&
         pump->input_boundaries[0] == lib->input_boundaries[0] &&
         pump->input_boundaries[1] == lib->input_boundaries[1];
}

static int case_compare_identity(void) {
  tally t = {0ul, 0ul};
  uint8_t *bytes;
  size_t length = 0u;
  compare_verdict verdict;

  verdict = compare_pass();
  bytes = read_fixture(&length);
  CHECK(&t, bytes != NULL);
  if (bytes == NULL) {
    return report("compare.identity", &t);
  }
  CHECK(&t, run_pump_compare(bytes, length, &g_compare_pump));
  CHECK(&t, run_libretro_compare(bytes, length, &g_compare_lib, false));
  CHECK(&t, !g_compare_pump.sink.overflow);
  CHECK(&t, !g_compare_lib.sink.overflow);

  verdict = compare_paths(&g_compare_pump, &g_compare_lib);
  if (!verdict.match) {
    (void)printf("FALLBACK %s run %llu\n", verdict.surface,
                 (unsigned long long)verdict.run);
  }
  CHECK(&t, verdict.match);

  CHECK(&t, g_compare_pump.sink.video_count > 0u);
  CHECK(&t, g_compare_pump.sink.audio_count > 0u);
  CHECK(&t, g_compare_pump.sink.video_count == g_compare_lib.sink.video_count);
  CHECK(&t, g_compare_pump.sink.audio_count == g_compare_lib.sink.audio_count);
  CHECK(&t, compare_input_boundaries_ok(&g_compare_pump, &g_compare_lib));
  CHECK(&t, g_compare_lib.audio_emitted == t64l_audio_target(T64L_COMPARE_RUNS));
  CHECK(&t, strcmp(g_compare_lib.profile_id, T64H_DEMO_PROFILE_ID) == 0);
  CHECK(&t, g_compare_lib.final_tick ==
                t64l_target_tick((uint64_t)T64L_COMPARE_RUNS));
  CHECK(&t, compare_summary_keys_ok());
  CHECK(&t, compare_write_identity(&g_compare_lib, &verdict));

  free(bytes);
  return report("compare.identity", &t);
}

static int case_compare_divergence(void) {
  tally t = {0ul, 0ul};
  uint8_t *bytes;
  size_t length = 0u;
  compare_verdict injected;
  compare_verdict clean;
  char observed[64];
  char expected[64];
  char line[512];
  int written;

  injected = compare_pass();
  clean = compare_pass();
  bytes = read_fixture(&length);
  CHECK(&t, bytes != NULL);
  if (bytes == NULL) {
    return report("compare.divergence", &t);
  }
  CHECK(&t, run_pump_compare(bytes, length, &g_compare_pump));
  CHECK(&t, run_libretro_compare(bytes, length, &g_compare_lib, true));
  injected = compare_paths(&g_compare_pump, &g_compare_lib);
  (void)printf("compare.divergence: injected surface=%s run=%llu\n",
               injected.surface, (unsigned long long)injected.run);

  /* The controlled perturbation is named, never passed. */
  CHECK(&t, !injected.match);
  CHECK(&t, strcmp(injected.surface, "terminal") == 0);
  CHECK(&t, injected.run == 11u);

  (void)snprintf(expected, sizeof expected, "%s@%llu", injected.surface,
                 (unsigned long long)injected.run);
  (void)snprintf(observed, sizeof observed, "%s@%llu", injected.surface,
                 (unsigned long long)injected.run);
  written = snprintf(
      line, sizeof line,
      "{\"result\":\"NAMED\",\"injected_surface\":\"%s\",\"run\":%llu,"
      "\"expected_evidence\":\"%s\",\"observed_evidence\":\"%s\"}\n",
      injected.surface, (unsigned long long)injected.run, expected, observed);
  CHECK(&t, written > 0 && (size_t)written < sizeof line);
  if (written > 0 && (size_t)written < sizeof line) {
    CHECK(&t, t64h_private_file_write("build/libretro-compare/divergence.json",
                                      line) == T64H_OK);
  }

  /* Without the perturbation the same two paths still agree. */
  CHECK(&t, run_pump_compare(bytes, length, &g_compare_pump));
  CHECK(&t, run_libretro_compare(bytes, length, &g_compare_lib, false));
  clean = compare_paths(&g_compare_pump, &g_compare_lib);
  CHECK(&t, clean.match);
  (void)printf("compare.divergence: unperturbed %s\n",
               clean.match ? "PASS" : "FALLBACK");

  free(bytes);
  return report("compare.divergence", &t);
}

/* ---- the three-arm guest-throughput measurement (Phase 27, plan 27-02) ----- */

#define T64L_PERF_RUNS 120u

typedef struct {
  const char *arm;
  uint64_t runs;
  uint64_t guest_ticks;
  double cpu_s;
  double guest_ticks_per_s;
  uint64_t video_packets;
  double guest_vi_frames_per_s;
  double first_packet_s;
  int first_packet_valid;
  double capture_tick_s;
  int capture_tick_valid;
  uint64_t input_events;
  uint64_t final_tick;
  uint64_t audio_frames;
} perf_arm;

/* The frontend counters of the libretro arms: count and discard. The null-sink
 * arm leaves the raw observers cleared, so no packet is hashed or stored. */
static uint64_t g_perf_video_packets;
static uint64_t g_perf_audio_frames;

static void RETRO_CALLCONV perf_count_video(const void *data, unsigned width,
                                            unsigned height, size_t pitch) {
  (void)data;
  (void)width;
  (void)height;
  (void)pitch;
  g_perf_video_packets++;
}

static size_t RETRO_CALLCONV perf_count_audio(const int16_t *data, size_t frames) {
  (void)data;
  g_perf_audio_frames += (uint64_t)frames;
  return frames;
}

/* Rates from the counted values; a non-positive CPU time records 0, never inf. */
static void perf_rates(perf_arm *arm) {
  if (!(arm->cpu_s > 0.0)) {
    arm->cpu_s = 0.0;
    arm->guest_ticks_per_s = 0.0;
    arm->guest_vi_frames_per_s = 0.0;
    return;
  }
  arm->guest_ticks_per_s = (double)arm->guest_ticks / arm->cpu_s;
  arm->guest_vi_frames_per_s = (double)arm->video_packets / arm->cpu_s;
}

/* Arm 1: the SDL pump with an injected target(n) clock and recording sinks. The
 * harness times its own calls; the pump and the core read no host clock. */
static int perf_run_sdl(const uint8_t *bytes, size_t length, perf_arm *arm) {
  static uint8_t video_buffer[T64H_VIDEO_BUFFER_BYTES];
  static uint8_t audio_buffer[T64H_AUDIO_BUFFER_BYTES];
  static uint8_t text_buffer[T64H_TEXT_BUFFER_BYTES];
  static compare_path path;
  t64_host_allocator allocator = (t64_host_allocator)T64H_DEFAULT_ALLOCATOR;
  t64_machine *machine = NULL;
  char profile_id[T64_PROFILE_TEXT_CAPACITY];
  t64h_config config;
  t64h_pump pump;
  compare_pump_driver driver;
  double start;
  uint64_t n;
  int ok = 1;

  (void)memset(arm, 0, sizeof *arm);
  arm->arm = "sdl-pump";
  (void)memset(&path, 0, sizeof path);
  (void)memset(&driver, 0, sizeof driver);
  driver.path = &path;
  (void)memset(&config, 0, sizeof config);
  if (t64h_admit_content(&allocator, bytes, length, &machine, profile_id) !=
          T64_STATUS_OK ||
      machine == NULL) {
    return 0;
  }
  config.machine = machine;
  config.clock = compare_clock_read;
  config.sinks.context = &path.sink;
  config.sinks.video = compare_pump_video;
  config.sinks.audio = compare_pump_audio;
  config.video_buffer = video_buffer;
  config.video_capacity = sizeof video_buffer;
  config.audio_buffer = audio_buffer;
  config.audio_capacity = sizeof audio_buffer;
  config.text_buffer = text_buffer;
  config.text_capacity = sizeof text_buffer;
  config.input = compare_pump_input;
  config.input_context = &driver;
  g_compare_clock_ns = 0u;
  if (t64h_pump_init(&pump, &config) != T64H_OK) {
    t64_machine_destroy(machine);
    return 0;
  }

  start = t64h_cpu_seconds();
  for (n = 1u; n <= T64L_PERF_RUNS; n++) {
    t64h_step_result result;
    t64h_status status;

    path.sink.current_run = n;
    g_compare_clock_ns = t64l_target_tick(n) * T64H_TICK_NS;
    (void)memset(&result, 0, sizeof result);
    status = t64h_pump_step(&pump, UINT64_MAX, &result);
    if (status != T64H_OK && status != T64H_TERMINAL) {
      ok = 0;
      break;
    }
    if (!arm->first_packet_valid && path.sink.video_count > 0u) {
      arm->first_packet_s = t64h_cpu_seconds() - start;
      arm->first_packet_valid = 1;
    }
  }
  arm->runs = T64L_PERF_RUNS;
  arm->guest_ticks = pump.tick;
  arm->final_tick = pump.tick;
  arm->video_packets = (uint64_t)path.sink.video_count;
  arm->audio_frames = compare_audio_frames(&path);
  arm->input_events = (uint64_t)path.input_boundary_count;
  arm->cpu_s = t64h_cpu_seconds() - start;
  arm->capture_tick_s = arm->cpu_s;
  arm->capture_tick_valid = 1;
  perf_rates(arm);
  t64_machine_destroy(machine);
  return ok && !path.sink.overflow;
}

/* Arms 2 and 3: the libretro module behind the fake frontend. The full arm keeps
 * the raw video/audio observers and hashes every packet; the null-sink arm clears
 * them and counts/discards through the frontend callbacks (the guest-only floor).
 * Each arm is a fresh admission. */
static int perf_run_libretro(const uint8_t *bytes, size_t length, perf_arm *arm,
                             int null_sink) {
  static compare_sink sink;
  struct retro_game_info info;
  double start;
  uint64_t n;

  (void)memset(arm, 0, sizeof *arm);
  (void)memset(&sink, 0, sizeof sink);
  arm->arm = null_sink != 0 ? "libretro-null" : "libretro";
  reset_recording(&g_env);
  g_env.provide_log = true;
  g_perf_video_packets = 0u;
  g_perf_audio_frames = 0u;
  retro_set_environment(fake_environment);
  retro_set_video_refresh(perf_count_video);
  retro_set_input_poll(NULL);
  retro_set_input_state(compare_input_state);
  retro_set_audio_sample_batch(perf_count_audio);
  compare_script_reset();
  t64l_test_set_raw_video_sink(NULL, NULL);
  t64l_test_set_raw_audio_sink(NULL, NULL);
  retro_init();
  (void)memset(&info, 0, sizeof info);
  info.data = bytes;
  info.size = length;
  if (!retro_load_game(&info)) {
    retro_deinit();
    return 0;
  }
  if (null_sink == 0) {
    t64l_test_set_raw_video_sink(compare_raw_video, &sink);
    t64l_test_set_raw_audio_sink(compare_raw_audio, &sink);
  }

  start = t64h_cpu_seconds();
  for (n = 1u; n <= T64L_PERF_RUNS; n++) {
    const uint64_t before = g_perf_video_packets;

    sink.current_run = n;
    retro_run();
    if (!arm->first_packet_valid && g_perf_video_packets > before) {
      arm->first_packet_s = t64h_cpu_seconds() - start;
      arm->first_packet_valid = 1;
    }
  }
  arm->runs = T64L_PERF_RUNS;
  arm->final_tick = t64l_test_tick();
  arm->guest_ticks = arm->final_tick;
  arm->video_packets = g_perf_video_packets;
  arm->audio_frames = g_perf_audio_frames;
  arm->input_events = (uint64_t)g_compare_input_tick_count;
  arm->cpu_s = t64h_cpu_seconds() - start;
  arm->capture_tick_s = arm->cpu_s;
  arm->capture_tick_valid = 1;
  perf_rates(arm);

  t64l_test_set_raw_video_sink(NULL, NULL);
  t64l_test_set_raw_audio_sink(NULL, NULL);
  retro_unload_game();
  retro_deinit();
  return !sink.overflow;
}

static int perf_write_time(char *out, size_t capacity, double seconds,
                           int valid) {
  if (valid == 0) {
    return snprintf(out, capacity, "\"not reported\"");
  }
  return snprintf(out, capacity, "%.6f", seconds > 0.0 ? seconds : 0.0);
}

static int perf_arm_json(char *out, size_t capacity, const perf_arm *arm,
                         const char *first, const char *capture) {
  return snprintf(
      out, capacity,
      "{\"arm\":\"%s\",\"runs\":%llu,\"guest_ticks\":%llu,\"cpu_s\":%.6f,"
      "\"guest_ticks_per_s\":%.2f,\"video_packets\":%llu,"
      "\"guest_vi_frames_per_s\":%.2f,\"first_packet_s\":%s,"
      "\"capture_tick_s\":%s,\"input_events\":%llu,\"final_tick\":%llu}",
      arm->arm, (unsigned long long)arm->runs,
      (unsigned long long)arm->guest_ticks, arm->cpu_s,
      arm->guest_ticks_per_s, (unsigned long long)arm->video_packets,
      arm->guest_vi_frames_per_s, first, capture,
      (unsigned long long)arm->input_events,
      (unsigned long long)arm->final_tick);
}

static bool perf_write_arms(const perf_arm arms[3]) {
  char first[3][32];
  char capture[3][32];
  char body[3][512];
  char line[2048];
  int written;
  size_t i;

  for (i = 0u; i < 3u; i++) {
    (void)perf_write_time(first[i], sizeof first[i], arms[i].first_packet_s,
                          arms[i].first_packet_valid);
    (void)perf_write_time(capture[i], sizeof capture[i], arms[i].capture_tick_s,
                          arms[i].capture_tick_valid);
    if (perf_arm_json(body[i], sizeof body[i], &arms[i], first[i], capture[i]) <
        0) {
      return false;
    }
  }
  written = snprintf(
      line, sizeof line,
      "{\"format\":\"libretro-perf-arms-v1\",\"runs_cap\":%u,\"arms\":[%s,%s,%s]}\n",
      (unsigned)T64L_PERF_RUNS, body[0], body[1], body[2]);
  if (written < 0 || (size_t)written >= sizeof line) {
    return false;
  }
  return t64h_private_file_write("build/libretro-compare/perf-arms.json", line) ==
         T64H_OK;
}

static int case_perf_arms(void) {
  tally t = {0ul, 0ul};
  uint8_t *bytes;
  size_t length = 0u;
  perf_arm arms[3];
  size_t i;

  bytes = read_fixture(&length);
  CHECK(&t, bytes != NULL);
  if (bytes == NULL) {
    return report("perf.arms", &t);
  }
  (void)memset(arms, 0, sizeof arms);
  CHECK(&t, perf_run_sdl(bytes, length, &arms[0]));
  CHECK(&t, perf_run_libretro(bytes, length, &arms[1], 0));
  CHECK(&t, perf_run_libretro(bytes, length, &arms[2], 1));
  for (i = 0u; i < 3u; i++) {
    CHECK(&t, arms[i].runs == T64L_PERF_RUNS);
    CHECK(&t, arms[i].final_tick == t64l_target_tick((uint64_t)T64L_PERF_RUNS));
    CHECK(&t, arms[i].video_packets > 0u);
    CHECK(&t, arms[i].cpu_s > 0.0);
    CHECK(&t, arms[i].first_packet_valid);
    CHECK(&t, arms[i].capture_tick_valid);
    CHECK(&t, arms[i].input_events == 2u);
    (void)printf("perf.arms: arm=%s ticks=%llu video=%llu cpu_s=%.3f "
                 "ticks_per_s=%.0f vi_fps=%.2f\n",
                 arms[i].arm, (unsigned long long)arms[i].guest_ticks,
                 (unsigned long long)arms[i].video_packets, arms[i].cpu_s,
                 arms[i].guest_ticks_per_s, arms[i].guest_vi_frames_per_s);
  }
  CHECK(&t, perf_write_arms(arms));
  free(bytes);
  return report("perf.arms", &t);
}

/* ---- dispatch ------------------------------------------------------------- */

typedef struct {
  const char *name;
  int (*run)(void);
} t64l_case;

static const t64l_case CASES[] = {
    {"abi.version", case_abi_version},
    {"abi.system-info", case_abi_system_info},
    {"abi.av-info", case_abi_av_info},
    {"abi.unsupported", case_abi_unsupported},
    {"abi.env", case_abi_env},
    {"header.provenance", case_header_provenance},
    {"info.fields", case_info_fields},
    {"load.run", case_load_run},
    {"lifecycle.reload", case_lifecycle_reload},
    {"lifecycle.safe", case_lifecycle_safe},
    {"lifecycle.failed-load", case_lifecycle_failed_load},
    {"content.admission", case_content_admission},
    {"frame.target", case_frame_target},
    {"frame.advance", case_frame_advance},
    {"video.swizzle", case_video_swizzle},
    {"video.dupe", case_video_dupe},
    {"video.determinism", case_video_determinism},
    {"video.compare", case_video_compare},
    {"audio.convert", case_audio_convert},
    {"audio.framing", case_audio_framing},
    {"audio.pacing", case_audio_pacing},
    {"input.table", case_input_table},
    {"input.queue", case_input_queue},
    {"save.shadow", case_save_shadow},
    {"save.retail-descriptor", case_save_retail_descriptor},
    {"save.roundtrip", case_save_roundtrip},
    {"compare.identity", case_compare_identity},
    {"compare.divergence", case_compare_divergence},
    {"perf.arms", case_perf_arms},
};

static const size_t CASE_COUNT = sizeof CASES / sizeof CASES[0];

static int list_cases(void) {
  size_t i;
  for (i = 0u; i < CASE_COUNT; i++) {
    (void)printf("%s\n", CASES[i].name);
  }
  return 0;
}

int main(int argc, char **argv) {
  const char *name = NULL;
  int i;

  for (i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--list-cases") == 0) {
      return list_cases();
    } else if (strcmp(argv[i], "--case") == 0) {
      if (i + 1 >= argc) {
        (void)fprintf(stderr, "t64_libretro_tests: --case needs a name\n");
        return 2;
      }
      name = argv[++i];
    } else if (strcmp(argv[i], "--build") == 0) {
      if (i + 1 >= argc) {
        (void)fprintf(stderr, "t64_libretro_tests: --build needs a directory\n");
        return 2;
      }
      i++;
    } else if (strcmp(argv[i], "--expect-sha") == 0 && i + 1 < argc) {
      (void)snprintf(g_expect.sha, sizeof g_expect.sha, "%s", argv[++i]);
      g_expect.have_sha = true;
    } else if (strcmp(argv[i], "--expect-bg") == 0 && i + 1 < argc) {
      g_expect.have_bg = parse_hex_word(argv[++i], &g_expect.bg);
    } else if (strcmp(argv[i], "--expect-square") == 0 && i + 1 < argc) {
      g_expect.have_square = parse_hex_word(argv[++i], &g_expect.square);
    } else if (strcmp(argv[i], "--expect-width") == 0 && i + 1 < argc) {
      g_expect.have_width = parse_unsigned(argv[++i], &g_expect.width);
    } else if (strcmp(argv[i], "--expect-height") == 0 && i + 1 < argc) {
      g_expect.have_height = parse_unsigned(argv[++i], &g_expect.height);
    } else if (strcmp(argv[i], "--expect-x") == 0 && i + 1 < argc) {
      g_expect.have_x = parse_unsigned(argv[++i], &g_expect.x);
    } else if (strcmp(argv[i], "--expect-y") == 0 && i + 1 < argc) {
      g_expect.have_y = parse_unsigned(argv[++i], &g_expect.y);
    } else {
      (void)fprintf(stderr, "t64_libretro_tests: unknown argument: %s\n", argv[i]);
      return 2;
    }
  }

  if (name == NULL) {
    (void)fprintf(stderr,
                  "usage: t64_libretro_tests --list-cases | --case NAME [--build DIR]\n");
    return 2;
  }

  for (i = 0; (size_t)i < CASE_COUNT; i++) {
    if (strcmp(CASES[i].name, name) == 0) {
      return CASES[i].run();
    }
  }

  (void)fprintf(stderr, "t64_libretro_tests: unknown case: %s\n", name);
  return 2;
}
