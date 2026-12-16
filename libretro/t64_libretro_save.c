/*
 * The save-RAM shadow of the Tendies64 libretro module (Phase 26, plan 26-03,
 * LSAV-01). See t64_libretro_save.h.
 *
 * The size and kind come from t64_machine_save_info after resolving the profile
 * kind through t64_profile_lookup; the shadow is never a literal 512. The blank
 * fill mirrors core/t64_save.c. Import runs at the top of run 0 and export after
 * every run, both with T64_SAVE_FORMAT_RAW and the exact kind size. This unit
 * opens no file: the frontend owns the .srm write.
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
  if (kind == T64_SAVE_EEPROM_4K || kind == T64_SAVE_EEPROM_16K) {
    return T64L_SAVE_BLANK_EEPROM;
  }
  /* SRAM (and any unexpected kind reaches here through the device mismatch
   * refusal in save_info, so it never allocates a shadow). */
  return T64L_SAVE_BLANK_SRAM;
}

t64l_save_status t64l_save_shadow_init(t64l_save_state *state,
                                       t64_machine *machine,
                                       const char *profile_id) {
  const t64_profile_descriptor *profile = NULL;
  t64_save_info info = (t64_save_info)T64_SAVE_INFO_INIT;
  t64_status status;
  uint8_t *shadow;

  if (state == NULL || machine == NULL || profile_id == NULL ||
      profile_id[0] == '\0') {
    return T64L_SAVE_BAD_ARGUMENT;
  }
  t64l_save_release(state);

  status = t64_profile_lookup(profile_id, &profile);
  if (status != T64_STATUS_OK || profile == NULL) {
    return T64L_SAVE_BAD_ARGUMENT;
  }
  /* A profile still named by the shipped set always has a device; a profile
   * without one is not an allocation failure. */
  if (profile->save_kind == T64_SAVE_NONE) {
    return T64L_SAVE_OK;
  }
  status = t64_machine_save_info(machine, profile->save_kind, &info);
  if (status != T64_STATUS_OK) {
    return T64L_SAVE_NO_DEVICE;
  }
  if (info.size_bytes == 0u) {
    return T64L_SAVE_OK;
  }
  shadow = (uint8_t *)malloc((size_t)info.size_bytes);
  if (shadow == NULL) {
    return T64L_SAVE_NO_MEMORY;
  }
  (void)memset(shadow, (int)t64l_save_blank_byte(info.kind),
               (size_t)info.size_bytes);
  state->shadow = shadow;
  state->size = info.size_bytes;
  state->kind = info.kind;
  state->imports = 0u;
  state->last_export_ok = false;
  return T64L_SAVE_OK;
}

t64l_save_status t64l_save_import(t64l_save_state *state, t64_machine *machine) {
  t64_status status;

  if (state == NULL || machine == NULL) {
    return T64L_SAVE_BAD_ARGUMENT;
  }
  if (state->shadow == NULL || state->size == 0u) {
    return T64L_SAVE_NO_DEVICE;
  }
  status = t64_machine_save_import(machine, state->kind, T64_SAVE_FORMAT_RAW,
                                   state->shadow, (size_t)state->size);
  if (status != T64_STATUS_OK) {
    return T64L_SAVE_IMPORT_REFUSED;
  }
  state->imports++;
  return T64L_SAVE_OK;
}

t64l_save_status t64l_save_export(t64l_save_state *state, t64_machine *machine) {
  t64_status status;
  size_t length = 0u;

  if (state == NULL || machine == NULL) {
    return T64L_SAVE_BAD_ARGUMENT;
  }
  if (state->shadow == NULL || state->size == 0u) {
    state->last_export_ok = false;
    return T64L_SAVE_NO_DEVICE;
  }
  status = t64_machine_save_export(machine, state->kind, T64_SAVE_FORMAT_RAW,
                                   state->shadow, (size_t)state->size, &length);
  state->last_export_ok = (status == T64_STATUS_OK && length == state->size);
  if (status != T64_STATUS_OK) {
    return T64L_SAVE_EXPORT_REFUSED;
  }
  return T64L_SAVE_OK;
}

void t64l_save_release(t64l_save_state *state) {
  if (state == NULL) {
    return;
  }
  free(state->shadow);
  state->shadow = NULL;
  state->size = 0u;
  state->kind = 0u;
  state->imports = 0u;
  state->last_export_ok = false;
}
