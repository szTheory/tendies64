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
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "libretro.h"
#include "t64_libretro.h"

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

/* ---- dispatch ------------------------------------------------------------- */

typedef struct {
  const char *name;
  int (*run)(void);
} t64l_case;

static const t64l_case CASES[] = {
    {"abi.version", case_abi_version},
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
