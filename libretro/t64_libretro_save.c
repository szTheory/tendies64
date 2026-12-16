/*
 * The save-RAM shadow of the Tendies64 libretro module (Phase 26, plan 26-03,
 * LSAV-01). See t64_libretro_save.h.
 *
 * RED stub: the declarations exist so the case harness compiles; every
 * operation refuses. The GREEN implementation replaces these bodies.
 */
#include "t64_libretro_save.h"

#include <stdlib.h>
#include <string.h>

const char *t64l_save_status_name(t64l_save_status status) {
  switch (status) {
    case T64L_SAVE_OK:
      return "ok";
    case T64L_SAVE_BAD_ARGUMENT:
      return "bad-argument";
    case T64L_SAVE_NO_DEVICE:
      return "no-device";
    case T64L_SAVE_NO_MEMORY:
      return "no-memory";
    case T64L_SAVE_IMPORT_REFUSED:
      return "import-refused";
    case T64L_SAVE_EXPORT_REFUSED:
      return "export-refused";
    default:
      return "unknown";
  }
}

uint8_t t64l_save_blank_byte(uint32_t kind) {
  (void)kind;
  return T64L_SAVE_BLANK_SRAM;
}

t64l_save_status t64l_save_shadow_init(t64l_save_state *state,
                                       t64_machine *machine,
                                       const char *profile_id) {
  (void)machine;
  (void)profile_id;
  if (state != NULL) {
    (void)memset(state, 0, sizeof *state);
  }
  return T64L_SAVE_OK;
}

t64l_save_status t64l_save_import(t64l_save_state *state, t64_machine *machine) {
  (void)state;
  (void)machine;
  return T64L_SAVE_OK;
}

t64l_save_status t64l_save_export(t64l_save_state *state, t64_machine *machine) {
  (void)state;
  (void)machine;
  return T64L_SAVE_OK;
}

void t64l_save_release(t64l_save_state *state) {
  (void)state;
}
