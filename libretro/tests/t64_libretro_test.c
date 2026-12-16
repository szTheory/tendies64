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
#include <stdlib.h>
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

/* ---- dispatch ------------------------------------------------------------- */

typedef struct {
  const char *name;
  int (*run)(void);
} t64l_case;

static const t64l_case CASES[] = {
    {"abi.version", case_abi_version},
    {"header.provenance", case_header_provenance},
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
