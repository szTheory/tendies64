# Phase 22: Retail admission and first guest instruction - Pattern Map

**Mapped:** 2026-12-10
**Files analyzed:** 14 (11 new, 3 modified)
**Analogs found:** 14 / 14 (every new file has a tracked in-tree analog; one expected analog path does not exist — see Notes)

## Scope Note: Resolved Tuple (15 / 22 / 27)

`22-CONTEXT.md` and `22-RESEARCH.md` agree on the retail tuple: descriptor 15,
model 22, state 27. The descriptor-15 route reuses the existing 22/27 capability
predicates, so only the descriptor-15 id gate, the serialization/validation
version lists and the widened `t64_has_si_v27_profile` change. No new state
version, digest domain or container row is added. The file list and analogs
below are final; the plans implement this tuple.

| Source | Descriptor | Model | State | Predicate work |
|--------|-----------|-------|-------|----------------|
| `22-CONTEXT.md` lines 24-31 and `22-RESEARCH.md` User Constraints | 15 | 22 | 27 | Reuses the existing 22/27 capability predicates; only the descriptor-15 id gate and serialization lists change |

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|-------------------|------|-----------|----------------|---------------|
| `core/t64_machine.c` (modify) | core registry + admission + boot entry | request-response / transactional | its own descriptor 14, `is_phase17_profile`, `prepare_openipl3_vr4300_entry`, admission branch | exact (in-file) |
| `core/t64_internal.h` (modify) | internal header / tuple predicates | transform (predicate) | `t64_has_si_v27_profile`, `t64_has_*_policy` block | exact (in-file) |
| `core/t64_rom.c` (modify) | core ROM validator / classifier | transform | `detect_order`, `parse_header`, `t64_rom_input_preflight` | exact (in-file) |
| `core/tests/test_retail_admission.c` (new) | test / unit | CRUD-refusal matrix | `core/tests/test_rom_admission.c`, `test_phase17_admission.c` | exact |
| `core/tests/test_retail_boot.c` (new) | test / integration | streaming (tick advance + trace drain) | `core/tests/test_boot_entry.c` | role-match |
| `core/tests/test_retail_profile.c` (new) | test / unit | transform (predicate + hash pin) | `core/tests/test_profile_v27.c` | exact |
| `tools/retail-probe/CMakeLists.txt` (new) | config / build | — | `tools/manifest/CMakeLists.txt` + core test target | role-match |
| `tools/retail-probe/t64_retail_probe.c` (new) | tool / CLI | file-I/O (fd) + request-response | `runner/t64_real.c` fd reader, `tools/digest-sweep/t64_digest_sweep.c` | partial |
| `scripts/build-retail-fixture.py` (new) | script / generator | transform → file output | `scripts/build-phase17-fixture.py` | role-match |
| `scripts/check-retail-boot.sh` (new) | script / shell wrapper | file-I/O (pipe) | `scripts/check-host.sh` | role-match |
| `core/CMakeLists.txt` (modify) | build config | — | existing fixture target + test registration | exact (in-file) |
| `.gitignore` (modify) | config | — | its current lines | exact (in-file) |
| `scripts/check-test-inventory.sh` (modify) | gate config | — | `PHASE17_TESTS` block | exact (in-file) |
| `docs/spec/profile-membership-sites.txt` + `scripts/list-membership-sites.py` (modify) | generated registry | — | `MEMBERSHIP_TOKENS` + regenerated list | exact (in-file) |
| `core/t64_retail_boot_pins.h` (new) | core constants | — | `core/t64_phase17_boot_pins.h` | exact |
| `tools/retail-probe/t64_retail_probe_common.h/.c` (new) | tool / shared decode + formatter | transform (trace records → JSON) | `runner/t64_real_result.c` result formatting; `core/t64_trace.c` record access | role-match |
| `tools/retail-probe/test_retail_probe_format.c` (new) | test / unit | synthetic trace → exact JSON | `core/tests/test_boot_entry.c` trace drain + `t64_test.h` | role-match |
| `scripts/tests/test_retail_probe.py` (new) | harness / process | stdin → process → JSON | existing `scripts/tests/` Python harness style; `runner/t64_real.c` fd reader | role-match |
| `scripts/tests/test_retail_check.py` (new) | harness / process | env → script → receipt | `scripts/check-host.sh` + existing `scripts/tests/` harness style | role-match |

**Absent files the research expected:** none of the new files exist yet (verified). One
*analog* path the prompt expected does not exist: **`tools/digest-sweep/CMakeLists.txt`
is not in the tree.** `tools/digest-sweep/` holds only `t64_digest_sweep.c`; it is compiled
ad hoc by `scripts/digest-sweep.py` (`scripts/digest-sweep.py:411-416`, invokes `cc` with
`-I core/include -I tools/common` and `build/core/libt64_core.a`). Use `tools/manifest/`
or `tools/claims/` as the CMakeLists analog instead (see below).

---

## Pattern Assignments

### `core/t64_machine.c` (core registry + admission + boot entry)

This is one file with five distinct insertion points. Each has an in-file analog.

**A. New descriptor next to the family macro** — analog `ntsc_cart_4m_libdragon_fontfree_v1_profile`
(lines 1386-1395) and the descriptor-14 macro tail (lines 1325-1327):

```c
static const t64_profile_descriptor
    ntsc_cart_4m_libdragon_fontfree_v1_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = T64_PHASE17_PROFILE_ID,
        .save_kind = T64_SAVE_NONE,
        T64_SI_V3_FAMILY_COMMON_FIELDS(
            T64_PHASE17_BOOT_ROUTE, T64_PHASE17_BOOT_STATUS,
            T64_PHASE17_ROM_BYTES, T64_PHASE17_ROM_BYTES,
            T64_PHASE17_ROM_ORDER_POLICY, T64_PHASE17_ASSET_SHA256_BYTES,
            T64_PHASE17_PAYLOAD_SHA256_BYTES,
            T64_PHASE17_BOOT_POLICY_SHA256_BYTES, 4u)};
```
and inside the common-fields macro:
```c
        .descriptor_version = 14u, \
        .machine_model_version = 22u, \
        .state_serialization_version = 27u, \
        .asset_sha256 = asset_sha_value, \
        .payload_sha256 = payload_sha_value, \
        .boot_policy_sha256 = policy_sha_value, \
        .hle_seed_reset_version = seed_version_value,
```
Convention: a new registered profile is a new `static const t64_profile_descriptor` with
`boot_route = "hle-pif+rom-ipl3"`, `boot_status = "retail-first-instruction-local"`, and
all text fields non-empty (see `profile_fields_are_valid`). Existing descriptors stay
byte-identical.

**B. Id predicate + canonical-hash predicate** — analog `has_phase17_profile_id` /
`is_phase17_profile` (lines 1702-1725):

```c
static bool has_phase17_profile_id(const t64_profile_descriptor *profile) {
  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            T64_PHASE17_PROFILE_ID,
                            sizeof T64_PHASE17_PROFILE_ID);
}

bool is_phase17_profile(const t64_profile_descriptor *profile) {
  uint8_t candidate_digest[T64_DIGEST_SIZE];
  uint8_t canonical_digest[T64_DIGEST_SIZE];

  if (profile == NULL || profile->descriptor_version != 14u ||
      profile->machine_model_version != 22u ||
      profile->state_serialization_version != 27u ||
      !has_phase17_profile_id(profile) ||
      t64_profile_hash(profile, candidate_digest) != T64_STATUS_OK ||
      t64_profile_hash(&ntsc_cart_4m_libdragon_fontfree_v1_profile,
                       canonical_digest) != T64_STATUS_OK) {
    return false;
  }
  return memcmp(candidate_digest, canonical_digest,
                sizeof candidate_digest) == 0;
}
```
Convention: `is_retail_profile` must verify the exact tuple **and** the canonical hash, not
just the id. The id helper is a `static bool` in `t64_machine.c`; the hash predicate is
declared `bool` in `core/t64_internal.h` (line 2014) so the bus can reuse it.

**C. Prepared boot entry** — the closest template is `prepare_openipl3_vr4300_entry`
(lines 2575-2607) with `prepare_vr4300_software_seed` (lines 2520-2573):

```c
static t64_status prepare_openipl3_vr4300_entry(t64_machine *machine) {
  const uint8_t *image = (const uint8_t *)machine->image_storage.data;
  bool t1_policy = t64_has_t1_policy(machine);
  bool rdram_protocol_policy = t64_has_rdram_protocol_policy(machine);

  machine->boot.source_offset = UINT32_C(0x40);
  machine->boot.payload_length = UINT32_C(0xfc0);
  machine->boot.dmem_offset = UINT32_C(0x40);
  machine->boot.entry_pc = UINT32_C(0xa4000040);
  ...
  (void)memcpy(machine->sp_dmem + machine->boot.dmem_offset,
               image + machine->boot.source_offset,
               machine->boot.payload_length);
  return prepare_vr4300_software_seed(machine, t1_policy,
                                      rdram_protocol_policy);
}
```
`prepare_vr4300_software_seed` seeds `gpr[19..23]` (s3..s7), sets `cpu.pc`/`pc_full`,
CP0/cache/device policy, `boot.prepared = true`, emits `CPU_ENTRY`, then schedules:
```c
  t64_trace_emit(machine, machine->tick, T64_TRACE_DEVICE_MACHINE,
                 T64_TRACE_KIND_CPU_ENTRY, machine->cpu.pc);
  return t64_cpu_schedule(machine);
```
Convention: `prepare_retail_entry` copies the ROM's own `[0x40,0x1000)` into DMEM `0x40`,
sets entry `0xA4000040`, reuses `prepare_vr4300_software_seed(machine, true, true)`, and
must **not** write a DMEM boot-info block. `prepare_phase17_entry` (2609-2635) shows the
`source_offset = 0` variant if a full-DMEM copy is chosen.

**D. Reset dispatch** — `reset_guest_state` (lines 2694-2706):
```c
static t64_status reset_guest_state(t64_machine *machine) {
  clear_guest_state(machine);
  if (is_phase17_profile(&machine->profile)) {
    return prepare_phase17_entry(machine);
  }
  if (is_openipl3_profile(&machine->profile)) {
    return prepare_openipl3_warm_entry(machine);
  }
  if (is_vr4300_cpu_profile(&machine->profile)) {
    return prepare_openipl3_vr4300_entry(machine);
  }
  return T64_STATUS_OK;
}
```
Convention: the retail case goes **before** `is_vr4300_cpu_profile` (otherwise the pinned
open-IPL3 entry wins), as a fourth branch calling `prepare_retail_entry`.

**E. Transactional admission branch** — `t64_machine_admit_rom` (lines 3440-3526). The
Phase 17 branch (3462-3482) is the exact template:
```c
  if (is_phase17_profile(&machine->profile)) {
    status = t64_rom_input_preflight(
        &machine->profile, bytes, length, machine->machine_storage,
        machine->image_storage, machine->has_image, NULL);
    if (status != T64_STATUS_OK) {
      return status;
    }
    if (!phase17_rom_matches(bytes, length)) {
      return T64_STATUS_INVALID_ROM;
    }
  } else if (is_pinned_openipl3_profile(&machine->profile)) {
    ...
  }
```
The retail branch must run **before** the `t64_rom_candidate_prepare` call (3487) so a
refusal allocates nothing and leaves state unchanged. Success path to mirror (3496-3525):
swap `image_storage`, copy `content_digest`/`rom_header`/`rom_title`/`rom_game_code`/
`rom_version`, set `has_image`, `reset_guest_state`, emit `ROM_ADMITTED`, discard candidate.

**F. Profile lookup and create gate** — `t64_profile_lookup` (2750-2999) ends with one
`bounded_text_equal(... profile_id ...)` block per id, then `T64_STATUS_UNKNOWN_PROFILE`.
The create gate analog is `t64_machine_create` lines 3143-3174:
```c
  if (has_phase17_profile_id(profile) && !is_phase17_profile(profile)) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  ...
  /* And for descriptor 14 (plan 13-09): the si-v3 ids, nothing else. */
  if (profile->descriptor_version == 14u &&
      !has_si_v3_family_profile_id(profile) &&
      !has_phase17_profile_id(profile)) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
```
Convention: add `if (profile->descriptor_version == 15u && !has_retail_profile_id(profile))
return T64_STATUS_INVALID_ARGUMENT;` and add the new id to `profile_fields_are_valid`
(2127-2230) and `write_profile` (2272-2418) version lists. The research calls this the
largest integration risk (Pitfalls 4, 6).

---

### `core/t64_internal.h` (internal header / tuple predicates)

**Analog:** the exact-tuple predicate block, lines 1385-1439 and the 1766-1831 capability
predicates:

```c
static inline bool t64_has_si_v27_profile(const t64_machine *machine) {
  return machine != NULL && machine->profile.descriptor_version == 14u &&
         machine->profile.machine_model_version == 22u &&
         machine->profile.state_serialization_version == 27u;
}
```
and the header comment pattern that states the exact tuple and why (lines 1416-1422).

Convention: the retail profile reuses descriptor 15 on 22/27, so widen
`t64_has_si_v27_profile` to `(descriptor_version == 14u || descriptor_version == 15u) &&
model == 22 && state == 27` — but be aware `t64_has_si_profile` (1631-1634) and every
`t64_has_*_policy` predicate built on the exact 14/22/27 tuple must also accept 15, or the
new profile silently runs the legacy path. Prefer adding a named `t64_has_retail_profile`
predicate and OR-ing it into each capability predicate rather than mutating the shared
v27 tuple semantics.

Internal function declarations live at the bottom (lines 2391-2403):
```c
t64_status t64_rom_input_preflight(
    const t64_profile_descriptor *profile, const uint8_t *bytes,
    size_t length, t64_host_storage machine_storage,
    t64_host_storage current_image_storage, bool has_current_image,
    t64_address_range *input_range_out);
```
Convention: declare the caller-table CIC classifier and the retail predicate here with the
same four-space continuation style; add the new predicate token to
`scripts/list-membership-sites.py` `MEMBERSHIP_TOKENS`.

---

### `core/t64_rom.c` (core ROM validator / classifier)

**Analog:** existing file, lines 58-198. Three patterns to copy:

Order detection (58-76):
```c
static bool detect_order(const uint8_t *bytes, t64_rom_order *order_out) {
  static const uint8_t big_endian[4] = {0x80u, 0x37u, 0x12u, 0x40u};
  ...
}
```
Header parse (99-113) — this is where the game code lands:
```c
  for (i = 0u; i < T64_ROM_GAME_CODE_BYTES; i++) {
    candidate->game_code[i] = canonical[0x3bu + i];
  }
```
So the US predicate is `game_code[0] == 'N' && game_code[3] == 'E'` (research F2), not the
`0x3B` byte alone.

Preflight (124-146) is the transaction gate:
```c
  if (profile == NULL || bytes == NULL ||
      length < (size_t)profile->rom_min_bytes ||
      length > (size_t)profile->rom_max_bytes || (length & 3u) != 0u ||
      !t64_internal_make_range(bytes, length, &input_range)) {
    return T64_STATUS_INVALID_ROM;
  }
```
`t64_rom_candidate_prepare` (148-198) allocates, normalizes, parses, hashes. The retail
length/region/CIC predicate must run **before** this function, in the machine admission
branch, so refusal allocates nothing.

Convention: add a `static bool retail_rom_matches(const t64_profile_descriptor *,
const uint8_t *, size_t)` helper in `t64_machine.c` (analog `phase17_rom_matches`,
lines 2077-2113) or a pre-allocation helper in `t64_rom.c`; the CIC classifier is an
internal function taking a caller-supplied table so the production path passes only the
five published constants.

---

### `core/tests/test_retail_admission.c` (test / unit)

**Analogs:** `test_rom_admission.c` (allocator tracking + canonical image builder) and
`test_phase17_admission.c` (whole-instance hashing + refusal-unchanged helper).

Allocator + tracked state (test_rom_admission.c lines 16-81):
```c
typedef struct {
  void *live[MAX_TRACKED_ALLOCATIONS];
  size_t sizes[MAX_TRACKED_ALLOCATIONS];
  size_t allocation_attempts;
  size_t allocation_count;
  size_t release_count;
  size_t outstanding_count;
  size_t release_errors;
  bool deny_next_allocation;
} allocator_state;
```
Canonical image builder (83-96) and byte-order encoder (98-117) are the fixture-shape
analog for the synthetic `.z64`.

Refusal invariant (test_phase17_admission.c lines 92-172): snapshot machine storage +
allocation counters + trace count, call `t64_machine_admit_rom`, assert
`T64_STATUS_INVALID_ROM`, assert everything unchanged:
```c
static void check_refusal_unchanged(t64_machine *machine,
                                    allocator_state *allocator,
                                    const uint8_t *bytes, size_t length) {
  ...
  T64_CHECK_INT(t64_machine_admit_rom(machine, bytes, length),
                T64_STATUS_INVALID_ROM);
  hash_machine(machine, after);
  T64_CHECK(memcmp(before, after, sizeof before) == 0);
  T64_CHECK_INT(allocator->allocation_attempts, attempts_before);
  T64_CHECK_INT(allocator->releases, releases_before);
  T64_CHECK_INT(allocator->outstanding, outstanding_before);
  ...
}
```
Convention: use `T64_CHECK`/`T64_CHECK_INT` from `t64_test.h`; include `t64_internal.h`
for the table-injection seam; assert the public path refuses the synthetic fixture because
its authored CIC value is absent from the production table (research Pitfall 10). Negative
controls from CONTEXT: wrong magic, non-canonical length, truncated-to-non-canonical,
PAL destination, unknown CIC, odd length, oversized image, overlapping storage.

---

### `core/tests/test_retail_boot.c` (test / integration)

**Analog:** `test_boot_entry.c`. Header and constants (lines 1-17):
```c
#include "../t64_internal.h"
#include "../t64_phase17_boot_pins.h"
#include "../../tools/common/t64_sha256.h"
#include "t64_test.h"
#include "tendies64/t64_machine.h"

#define IPL3_DMEM_OFFSET 0x40u
#define IPL3_ENTRY_PC UINT32_C(0xa4000040)
```
Allocator pair (24-59) and the refused-admission helper (71-88) are the same shapes as the
admission test. Convention: admit the synthetic fixture (via an env path provided by CMake),
drain the trace, and assert the exact triple:
```c
first CPU_ENTRY    -> value == 0xA4000040
first CPU_RETIREMENT -> value == ((uint64_t)pc << 32) | opcode, pc == 0xA4000040
tick == 1
```
Also assert the DMEM copy (`sp_dmem[0x40..]` equals ROM `[0x40,0x1000)`) and that a bound
with no retirement reports stalled, not pass (research F7, Pitfall 11).

---

### `core/tests/test_retail_profile.c` (test / unit)

**Analog:** `test_profile_v27.c` — this is the most directly reusable test.

Tuple matrix structure (lines 43-69):
```c
typedef struct {
  const char *name;
  uint32_t descriptor;
  uint32_t model;
  uint32_t state;
  bool si_v25;
  bool si_v26;
  bool si_v27;
  bool si_profile;
  bool resume_policy;
  bool dma_beat_policy;
} tuple_row;
```
Predicate loop (71-103) builds a zeroed `t64_machine`, writes the tuple, and calls each
predicate. The registry/identity/predicate-matrix cases follow in the same file.

**Planner warning:** this file already contains a negative row `{"descriptor 15", 15u, 22u,
27u, ..., false, ...}` at line 65 and `{"state 28", 14u, 22u, 28u, ... false, ...}` at line
64. Adding descriptor 15 **will break `unit.core.profile.v27-predicates`
/ `v27-predicate-matrix`** unless the descriptor-15 row is updated in the same change; the
state-28 row stays a valid negative control. This is an intentional cross-test consequence
of the shared tuple predicates, not a bug.

Convention: pin the new profile's canonical hash as a literal, assert old profile hashes
are unchanged, assert `t64_machine_create` refuses a hand-built descriptor 15 whose id is
not the retail id, and assert each capability predicate true/false for the new tuple.

---

### `tools/retail-probe/CMakeLists.txt` (config / build)

**Analog:** `tools/manifest/CMakeLists.txt` for the auto-glob contract and test registration
style; a core test target for linking `t64_core`.

Root auto-glob (`CMakeLists.txt:27-36`) picks up `tools/*/CMakeLists.txt`, so no root edit
is needed. The tool CMakeLists convention (tools/manifest/CMakeLists.txt:1-15):
```cmake
# Picked up by the tools glob in the root CMakeLists.txt, so the root file is not edited.
set(T64_MANIFEST_DEFS _POSIX_C_SOURCE=200809L)
if(APPLE)
  list(APPEND T64_MANIFEST_DEFS _DARWIN_C_SOURCE)
endif()

add_executable(t64-manifest-check t64_manifest_check.c t64_schema.c)
target_compile_definitions(t64-manifest-check PRIVATE ${T64_MANIFEST_DEFS})
target_link_libraries(t64-manifest-check PRIVATE t64_common)
t64_target_warnings(t64-manifest-check)
```
For a probe that links the core, use the core test target shape
(`core/CMakeLists.txt:1920-1927`):
```cmake
add_executable(test_rom_admission tests/test_rom_admission.c)
target_include_directories(test_rom_admission PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}"
  "${CMAKE_SOURCE_DIR}/tests"
  "${CMAKE_SOURCE_DIR}/tools/common")
target_link_libraries(test_rom_admission PRIVATE t64_core t64_sha256)
t64_target_warnings(test_rom_admission)
add_test(NAME unit.core.rom-admission COMMAND test_rom_admission)
```
Important: no existing `tools/*/CMakeLists.txt` links `t64_core`; the retail probe is the
first. Confirm `t64_core` is a visible target from `tools/` (it is defined by
`add_subdirectory(core)` before the tools glob) and use
`target_link_libraries(t64-retail-probe PRIVATE t64_core)`.

---

### `tools/retail-probe/t64_retail_probe.c` (tool / CLI, fd input)

**Analogs:** `runner/t64_real.c` for the fd reader; `tools/digest-sweep/t64_digest_sweep.c`
for driving create/admit/advance/drain with only the public API.

fd read loop (runner/t64_real.c:259-271) — copy this shape, bounded at `64 MiB + 1`; never
open a path:
```c
  while (total < output->length) {
    ssize_t count = read(fd, output->bytes + total, output->length - total);
    if (count < 0 && errno == EINTR) {
      continue;
    }
    if (count <= 0) {
      ...
      return false;
    }
    ...
    total += (size_t)count;
  }
```
Probe driver pattern (digest-sweep.c:1-60): include only `tendies64/t64_machine.h`, build a
create-info, admit, then loop `t64_machine_advance` with a `T64_STOP_INSTRUCTION_COUNT`
request, and drain `t64_machine_trace_drain` whole records FIFO.

Convention: read `STDIN_FILENO` only; refuse > 64 MiB before creating the machine; print one
JSON line containing only profile id, admission status, CIC label, region label, entry PC,
first PC, first opcode, first tick, retired/stalled, guest bound — **no** path, content
digest, title or game code. Use `clock_gettime(CLOCK_MONOTONIC)` for the wall-clock
supervisor (host deadline aborts and reports stalled).

---

### `scripts/build-retail-fixture.py` (script / generator)

**Analog:** `scripts/build-phase17-fixture.py` (Python stdlib, deterministic, no network).
Header/preamble style (lines 1-20):
```python
#!/usr/bin/env python3
"""Validate the fixed Phase 17 local fixture inputs and emit one metadata row.

The command accepts no input paths.  Its only generated output is a C
initializer under ignored build/phase17 storage; the ROM itself is never
copied or serialized by this program.
"""
from __future__ import annotations
...
ROOT = Path(__file__).resolve().parents[1]
```
Convention: write only into `build/fixtures/` (ignored); generate the `.z64` from committed
authored data (header + canonical length + 0xFC0-byte IPL3 stub); no `curl`, no dependency
on `build/fixtures/ipl3_compat.z64` or `fixtures/boot-contract.json` (research Pitfall 12).
Use `binascii.crc32` for the test-table CRC if needed. Never commit a `.z64` or a long byte
literal (rights scan).

The CMake fixture target pattern to mirror is `core/CMakeLists.txt:173-204`:
```cmake
set(T64_BOOT_FIXTURE_DIR "${CMAKE_SOURCE_DIR}/build/fixtures")
set(T64_BOOT_FIXTURE_OUTPUTS ... )
add_custom_command(
  OUTPUT ${T64_BOOT_FIXTURE_OUTPUTS}
  COMMAND "${CMAKE_COMMAND}" -E env "CC=${CMAKE_C_COMPILER}"
    sh "${CMAKE_SOURCE_DIR}/scripts/build-boot-fixtures.sh" --build
  DEPENDS ...
  WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
  COMMENT "Building pinned boot and authored hello fixtures"
  VERBATIM)
add_custom_target(t64-boot-fixtures DEPENDS ${T64_BOOT_FIXTURE_OUTPUTS})
```
For the retail fixture use a Python command instead of the shell builder:
`COMMAND python3 -B "${CMAKE_SOURCE_DIR}/scripts/build-retail-fixture.py" --out ...`.

---

### `scripts/check-retail-boot.sh` (script / shell wrapper)

**Analog:** `scripts/check-host.sh` preamble (lines ~50-60) and the general `check-*.sh`
style.

```sh
#!/bin/sh
...
set -eu
LC_ALL=C
export LC_ALL

ROOT=$(cd "$(dirname "$0")/.." && pwd -P)
```
Convention: POSIX sh, no bashisms, `set -eu`, `umask 077`; read the ROM path only from
`T64_RETAIL_ROM`; pipe the file to the probe on stdin (`... | build/.../t64-retail-probe`);
write the probe's JSON line under `.planning/local/retail/`; never echo the path, never use
`set -x`, never write the path into the receipt. Exit codes follow the `check-host.sh`
convention (0 pass, 1 finding, 2 usage/tool error).

---

### `core/CMakeLists.txt` (build config)

Two in-file patterns:

Fixture custom command/target: see the `build-retail-fixture.py` section above
(lines 173-204 pattern). Test registration and env wiring (lines 765-791):
```cmake
add_executable(test_boot_entry tests/test_boot_entry.c)
target_include_directories(test_boot_entry PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}"
  "${CMAKE_SOURCE_DIR}/tests"
  "${CMAKE_SOURCE_DIR}/tools/common")
target_link_libraries(test_boot_entry PRIVATE t64_core t64_sha256)
t64_target_warnings(test_boot_entry)
add_dependencies(test_boot_entry t64-boot-fixtures)
add_test(NAME unit.core.boot-entry COMMAND test_boot_entry)
set_tests_properties(unit.core.boot-entry PROPERTIES LABELS unit)
set_tests_properties(... PROPERTIES
  ENVIRONMENT
    "T64_TEST_IPL3_PATH=${T64_BOOT_FIXTURE_DIR}/ipl3_compat.z64;..."
```
Convention: give the retail boot test its fixture path through a new
`T64_TEST_RETAIL_ROM_PATH` (or similar) env var and `add_dependencies(... t64-retail-fixture)`;
register `unit.core.retail-admission`, `unit.core.retail-boot`, `unit.core.retail-profile`
(one name per case where `--case` selects). Add no URL/network dependency.

---

### `.gitignore` (config)

Current file (all lines):
```
.planning/research/.cache/
build/
.planning/state.json
.planning/workstreams/*/state.json
.planning/workstreams/*/.verification-ledger.json
```
Convention: add `.planning/local/` (one line, same style). Verify with
`git check-ignore -v .planning/local/retail/x.json`.

---

### `scripts/check-test-inventory.sh` (gate config)

**Analog:** the baseline blocks at lines 8-34 and the `PHASE17_TESTS` block at 505-507:
```sh
PHASE17_TESTS='unit.core.phase17-admission
runner.real-run-v1'
```
Convention: add each new registered CTest name to the appropriate phase baseline list in
the same commit that registers it; the gate fails closed on drift.

---

### `docs/spec/profile-membership-sites.txt` + `scripts/list-membership-sites.py` (generated registry)

**Analog:** `MEMBERSHIP_TOKENS` (scripts/list-membership-sites.py:28-77) and the generated
file header (profile-membership-sites.txt:1-5):
```python
MEMBERSHIP_TOKENS = (
    "descriptor_version",
    "machine_model_version",
    "state_serialization_version",
    ...
    "t64_has_si_v27_profile",
)
```
```text
# Version-membership and scheduler-reservation sites.
# Generated by scripts/list-membership-sites.py --print; do not edit by hand.
# Format: path :: function :: detail
```
Convention: add the new predicate token (e.g. `t64_has_retail_profile`) to
`MEMBERSHIP_TOKENS`, then regenerate:
`python3 -B scripts/list-membership-sites.py --print > docs/spec/profile-membership-sites.txt`.
Gate check: `python3 -B scripts/list-membership-sites.py --check docs/spec/profile-membership-sites.txt`.

---

## Shared Patterns

### Transactional admission / refusal leaves state unchanged
**Sources:** `core/t64_rom.c:124-146` (`t64_rom_input_preflight`),
`core/t64_machine.c:3462-3494` (pre-allocation branch).
**Apply to:** `t64_machine_admit_rom`, every refusal test.
Convention: validate length/alignment/disjoint storage + retail predicate **before**
`t64_rom_candidate_prepare`; return `T64_STATUS_INVALID_ROM`; allocate nothing.

### Prepared boot entry + observer trace
**Source:** `core/t64_machine.c:2520-2607` (`prepare_vr4300_software_seed` /
`prepare_openipl3_vr4300_entry`).
**Apply to:** `prepare_retail_entry`, `test_retail_boot.c`, the probe.
Emit `CPU_ENTRY` at preparation tick 0; the first retirement is `CPU_RETIREMENT` at tick 1
with `value = (pc << 32) | opcode`. No new trace kind or status code.

### Unit test harness + allocator accounting
**Sources:** `test_rom_admission.c:16-81`, `test_phase17_admission.c:16-90`,
`test_boot_entry.c:24-88`.
**Apply to:** all three new test files.
Use `T64_CHECK` / `T64_CHECK_INT`, a tracked allocator struct, and a
`check_refusal_unchanged` helper that snapshots machine storage, allocation/release counts
and trace counters.

### CTest registration + fixture env
**Source:** `core/CMakeLists.txt:765-791, 1285-1317, 1920-1927`.
**Apply to:** every new test and the probe.
One `add_test` name per case; `LABELS unit`; fixture path through `ENVIRONMENT`; register
the name in `scripts/check-test-inventory.sh`.

### Version-membership regeneration
**Source:** `scripts/list-membership-sites.py:28-77`,
`docs/spec/profile-membership-sites.txt:1-5`.
**Apply to:** any new tuple/predicate token.
Add the token, regenerate, and run `--check`; the gate `repo.si-membership-sites` fails on
drift.

### Privacy boundary in shell + tool
**Sources:** `scripts/check-host.sh` preamble, `runner/t64_real.c:259-271`.
**Apply to:** `check-retail-boot.sh`, `t64_retail_probe.c`.
`set -eu`, `umask 077`, fd/stdin only, never echo or store the path, ignored `.planning/local/`
receipt, no digest/title in output.

---

## No Analog Found

| File | Role | Data Flow | Reason |
|------|------|-----------|--------|
| (none) | — | — | Every new file has a tracked in-tree analog. The only gap is a *role* gap: no existing `tools/*` target links `t64_core`, so the probe's CMake target has no precedent (use the core test target shape). |

## Notes for the Planner

1. **`tools/digest-sweep/CMakeLists.txt` does not exist.** The prompt/research named it as
   an analog; the directory contains only `t64_digest_sweep.c`, compiled by
   `scripts/digest-sweep.py`. Use `tools/manifest/CMakeLists.txt` or
   `tools/claims/CMakeLists.txt` for the tool CMakeLists style, and the core test target
   for `t64_core` linking.
2. **`core/tests/test_profile_v27.c` has hard-coded negative rows for descriptor 15 and
   state 28** (lines 64-65). Adding descriptor 15 makes the existing v27 predicate tests
   fail until the descriptor-15 row is updated; the state-28 row remains valid. Budget
   that edit into the same plan.
3. **The tuple is resolved: descriptor 15 on model 22 / state 27.** CONTEXT and
   RESEARCH agree, so the `t64_internal.h` work is the widened v27 predicate plus
   the named retail predicate; no state-28 digest, container or registry row is
   added.
4. **Entry address:** CONTEXT, the research correction and the primary facts all
   agree on DMEM `0x40` / PC `0xA4000040`; `0x80000400` is only the synthetic
   header's `0x08` Boot Address, recorded but not followed.
5. **Region check:** use destination `game_code[3] == 'E'` (and category `game_code[0] ==
   'N'`); `0x3B` alone is the Game Pak category, not the region.
6. **48 MiB:** not a documented canonical size. Either drop it or document it as an
   accepted superset; do not call it canonical.

## Metadata

**Analog search scope:** `core/`, `core/tests/`, `core/include/`, `tools/`, `runner/`,
`scripts/`, `docs/spec/`, root `CMakeLists.txt`, `.gitignore`.
**Files scanned:** ~25 (all analogs read directly).
**Tracked-source gate:** every named analog path verified with `git ls-files -- <path>`
(non-empty); no gitignored mirror paths used.
**Pattern extraction date:** 2026-12-10.
