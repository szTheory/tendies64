/*
 * The save-RAM shadow of the Tendies64 libretro module (Phase 26, plan 26-03,
 * LSAV-01).
 *
 * RetroArch fills the shadow it reads through RETRO_MEMORY_SAVE_RAM after load,
 * the module imports that shadow into the machine at the top of run 0 and
 * exports the machine back into the same shadow after every run. The shadow is a
 * stable host-owned buffer sized from t64_machine_save_info at load, never a
 * pointer into the machine, and it is freed only by core_unload (the frontend
 * writes the .srm at process teardown before retro_unload_game).
 *
 * Pure C99 on the installed package: only C99 standard headers and
 * <tendies64/t64_machine.h> (scripts/check-libretro-includes.sh guards it).
 * Nothing here opens a file: the frontend owns the .srm write and the test
 * harness owns the ignored fixture files.
 */
#ifndef T64L_LIBRETRO_SAVE_H
#define T64L_LIBRETRO_SAVE_H

#include <stdbool.h>
#include <stdint.h>

#include <tendies64/t64_machine.h>

/* The profile blank fill, mirroring core/t64_save.c: EEPROM reads 0xFF, SRAM
 * reads 0x00. An EEPROM shadow is never zero-filled. */
#define T64L_SAVE_BLANK_EEPROM UINT8_C(0xFF)
#define T64L_SAVE_BLANK_SRAM UINT8_C(0x00)

/* The result of one shadow operation. */
typedef enum {
  T64L_SAVE_OK = 0,        /* the operation completed */
  T64L_SAVE_BAD_ARGUMENT,  /* a NULL or unusable argument */
  T64L_SAVE_NO_DEVICE,     /* the profile names no save device (size 0) */
  T64L_SAVE_NO_MEMORY,     /* the shadow allocation failed */
  T64L_SAVE_IMPORT_REFUSED,/* the machine refused the import */
  T64L_SAVE_EXPORT_REFUSED /* the machine refused the export */
} t64l_save_status;

/* The stable lowercase-hyphenated name of a status, for logs. */
const char *t64l_save_status_name(t64l_save_status status);

/*
 * The per-load save state. shadow points at size blank-filled bytes the module
 * owns; kind is the profile's device kind and imports counts the successful
 * imports (the hidden write-generation observable). last_export_ok records the
 * most recent export for assertions only. A profile without a save device has
 * shadow NULL and size 0 and still loads.
 */
typedef struct {
  uint8_t *shadow;
  uint32_t size;
  uint32_t kind;
  uint64_t imports;
  bool last_export_ok;
} t64l_save_state;

/*
 * Resolve the kind from profile_id through t64_profile_lookup and
 * profile->save_kind, query t64_machine_save_info for the size and allocate and
 * blank-fill the shadow (0xFF EEPROM, 0x00 SRAM). A previous shadow is released
 * first. A profile without a save device returns T64L_SAVE_OK with size 0.
 */
t64l_save_status t64l_save_shadow_init(t64l_save_state *state,
                                       t64_machine *machine,
                                       const char *profile_id);

/* Import the shadow into the machine (T64_SAVE_FORMAT_RAW, exact size). A
 * refusal is reported; the caller decides whether it is terminal. */
t64l_save_status t64l_save_import(t64l_save_state *state, t64_machine *machine);

/* Export the machine save into the shadow (T64_SAVE_FORMAT_RAW, exact size),
 * recording last_export_ok. Called after every post-step run exit path. */
t64l_save_status t64l_save_export(t64l_save_state *state, t64_machine *machine);

/* Free the shadow and clear every field. Called only from core_unload. */
void t64l_save_release(t64l_save_state *state);

/* The blank byte for a save kind (0xFF for EEPROM kinds, 0x00 otherwise). */
uint8_t t64l_save_blank_byte(uint32_t kind);

#endif /* T64L_LIBRETRO_SAVE_H */
