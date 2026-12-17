/*
 * The ten-cycle lifecycle leak harness of the Tendies64 libretro module
 * (Phase 25, plan 25-04, LIFE-01/D-33).
 *
 * This is a standalone executable, not the dlopen'd module, so LeakSanitizer
 * sees every allocation the module and the static machine make. It runs the
 * sequence the phase contract names: setters, the before-init safety calls,
 * retro_init once, ten load/run/unload cycles, a failed-load-then-valid-load
 * case, retro_deinit, and the after-deinit safety calls.
 *
 *   libretro_leak_harness [--fixture PATH]
 *
 * The fixture path defaults to the ignored build-tree title fixture and is
 * resolved against the current directory (the lane runs it from the repository
 * root). Output is sanitized: only fixed "[libretro] ..." lines, no path,
 * title, hash or content byte. Exit 0 pass, 1 failure, 2 usage.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libretro.h"
#include "t64_libretro.h"

#define T64L_LSAN_CYCLES 10u
#define T64L_LSAN_RUNS 5u
#define T64L_LSAN_DEFAULT_FIXTURE "build/fixtures/phase12-title-s32k.z64"

static unsigned long g_checks;
static unsigned long g_failures;

#define CHECK(condition)                                                       \
  do {                                                                         \
    g_checks++;                                                                \
    if (!(condition)) {                                                        \
      g_failures++;                                                            \
      (void)printf("[libretro] FAIL: %s\n", #condition);                       \
    }                                                                          \
  } while (0)

/* A frontend that answers the cached capability queries quietly. */
static void RETRO_CALLCONV quiet_log(enum retro_log_level level, const char *fmt,
                                     ...) {
  (void)level;
  (void)fmt;
}

static void RETRO_CALLCONV noop_poll(void) {}

static int16_t RETRO_CALLCONV noop_state(unsigned port, unsigned device,
                                         unsigned index, unsigned id) {
  (void)port;
  (void)device;
  (void)index;
  (void)id;
  return 0;
}

static void RETRO_CALLCONV noop_video(const void *data, unsigned width,
                                      unsigned height, size_t pitch) {
  (void)data;
  (void)width;
  (void)height;
  (void)pitch;
}

static bool leak_environment(unsigned cmd, void *data) {
  switch (cmd) {
    case RETRO_ENVIRONMENT_GET_CAN_DUPE: {
      bool can_dupe = true;

      if (data != NULL) {
        (void)memcpy(data, &can_dupe, sizeof can_dupe);
      }
      return true;
    }
    case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT:
      return true;
    case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
      if (data != NULL) {
        struct retro_log_callback callback;

        (void)memset(&callback, 0, sizeof callback);
        callback.log = quiet_log;
        (void)memcpy(data, &callback, sizeof callback);
      }
      return true;
    case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
    case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
      if (data != NULL) {
        const char *directory = "/tmp";

        (void)memcpy(data, &directory, sizeof directory);
      }
      return true;
    default:
      return false;
  }
}

static uint8_t *read_fixture(const char *path, size_t *length_out) {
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

/* The safe no-op calls, used before init and after deinit. */
static void safety_calls(void) {
  retro_set_controller_port_device(0u, (unsigned)RETRO_DEVICE_JOYPAD);
  retro_unload_game();
  retro_run();
  retro_reset();
  CHECK(retro_load_game(NULL) == false);
  CHECK(t64l_test_loaded() == false);
  CHECK(t64l_test_run_index() == 0u);
  CHECK(t64l_test_tick() == 0u);
}

int main(int argc, char **argv) {
  const char *fixture = T64L_LSAN_DEFAULT_FIXTURE;
  struct retro_game_info info;
  uint8_t *bytes;
  size_t length = 0u;
  unsigned cycle;
  int i;

  for (i = 1; i < argc; i++) {
    if (strcmp(argv[i], "--fixture") == 0) {
      if (i + 1 >= argc) {
        (void)printf("[libretro] FAIL: --fixture needs a path\n");
        return 2;
      }
      fixture = argv[++i];
    } else {
      (void)printf("[libretro] FAIL: unknown argument\n");
      return 2;
    }
  }

  bytes = read_fixture(fixture, &length);
  if (bytes == NULL || length == 0u) {
    free(bytes);
    (void)printf("[libretro] FAIL: the title fixture is missing\n");
    return 2;
  }

  retro_set_environment(leak_environment);
  retro_set_video_refresh(noop_video);
  retro_set_audio_sample(NULL);
  retro_set_audio_sample_batch(NULL);
  retro_set_input_poll(noop_poll);
  retro_set_input_state(noop_state);

  /* Before init: every call is a safe no-op. */
  safety_calls();
  retro_deinit();
  CHECK(t64l_test_loaded() == false);

  retro_init();
  (void)memset(&info, 0, sizeof info);
  info.data = bytes;
  info.size = length;

  /* Ten load/run/unload cycles in one process. */
  for (cycle = 0u; cycle < T64L_LSAN_CYCLES; cycle++) {
    unsigned run;

    CHECK(retro_load_game(&info) == true);
    CHECK(t64l_test_loaded() == true);
    CHECK(t64l_test_run_index() == 0u);
    CHECK(t64l_test_tick() == 0u);
    for (run = 0u; run < T64L_LSAN_RUNS; run++) {
      retro_run();
    }
    CHECK(t64l_test_run_index() == (uint64_t)T64L_LSAN_RUNS);
    retro_unload_game();
    CHECK(t64l_test_loaded() == false);
    CHECK(t64l_test_run_index() == 0u);
    CHECK(t64l_test_tick() == 0u);
  }

  /* A failed load leaves no machine and a valid load after it works. */
  {
    uint8_t unsupported[64];

    (void)memset(unsupported, 0xa5, sizeof unsupported);
    info.data = unsupported;
    info.size = sizeof unsupported;
    CHECK(retro_load_game(&info) == false);
    CHECK(t64l_test_loaded() == false);
    info.data = bytes;
    info.size = length;
    CHECK(retro_load_game(&info) == true);
    retro_run();
    CHECK(t64l_test_run_index() == 1u);
    retro_unload_game();
    CHECK(t64l_test_loaded() == false);
  }

  retro_deinit();

  /* After deinit: every call is a safe no-op again. */
  safety_calls();
  retro_deinit();

  free(bytes);
  (void)printf(
      "[libretro] lifecycle-lsan: cycles=%u runs=%u checks=%lu failures=%lu\n",
      T64L_LSAN_CYCLES, T64L_LSAN_RUNS, g_checks, g_failures);
  if (g_checks == 0ul || g_failures != 0ul) {
    (void)printf("[libretro] FAIL: lifecycle-lsan\n");
    return 1;
  }
  (void)printf("[libretro] PASS: lifecycle-lsan\n");
  return 0;
}
