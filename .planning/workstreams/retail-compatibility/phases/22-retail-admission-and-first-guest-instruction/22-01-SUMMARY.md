---
phase: 22-retail-admission-and-first-guest-instruction
plan: 01
subsystem: core
tags: [profile-descriptor, retail, tuple-predicates, sha256-pin, ctest-inventory]

# Dependency graph
requires:
  - phase: 17-qualification-and-claim-boundaries
    provides: the descriptor-14 / model-22 / state-27 si-v3 family and its canonical-hash predicate pattern
provides:
  - the additive descriptor-15 retail profile id ntsc-cart-4m-retail-local-v1
  - has_retail_profile_id / is_retail_profile canonical-hash predicate
  - descriptor-15 membership in every profile serialization/validation version list
  - widened t64_has_si_v27_profile for the 14/22/27 and 15/22/27 tuples
  - create-time refusal of forged descriptor 15
  - unit.core.retail-profile test and refreshed inventory/membership ledgers
affects: [22-02 retail admission, 22-03 retail boot entry, 22-04 probe, 22-05 evidence]

actuals:
  tokens: 9585
  tasks: 4
  commits: 4

tech-stack:
  added: []
  patterns:
    - "New capability => new registered profile id with its own version macro; existing descriptors stay byte-identical"
    - "Canonical-hash identity predicate mirrors is_phase17_profile"
    - "Widen the shared tuple predicate, keep descriptor-14-only capability predicates exact"

key-files:
  created:
    - core/t64_retail_boot_pins.h
    - core/tests/test_retail_profile.c
  modified:
    - core/t64_machine.c
    - core/t64_internal.h
    - core/tests/test_profile_v27.c
    - core/CMakeLists.txt
    - scripts/check-test-inventory.sh
    - scripts/list-membership-sites.py
    - docs/spec/profile-membership-sites.txt

key-decisions:
  - "Retail descriptor uses its own T64_SI_V3_RETAIL_FAMILY_COMMON_FIELDS macro with a literal 15u descriptor version, leaving the four si-v3 descriptors and their macro byte-identical."
  - "is_retail_profile verifies the exact 15/22/27 tuple and the canonical hash, so a descriptor 15 with the right id but altered policy fields is refused."
  - "t64_has_si_v27_profile names both 14/22/27 and 15/22/27; every descriptor-14-only capability predicate stays exact to 14/22/27 because Phase 22 needs only the first instruction."
  - "The three unused retail boot digests are explicit zero vectors; no pinned asset/payload/policy digest exists for a ROM-own-IPL3 profile."

patterns-established:
  - "Retail identity: lookup -> descriptor -> canonical hash pin -> create gate, all additive"
  - "Tuple widening and is_ai_family_profile move together so create allocates the storage the predicates select"

requirements-completed: [BOOT-10]

coverage:
  - id: D1
    description: "The retail id resolves to one descriptor 15 / model 22 / state 27 profile with the expected policy fields and non-NUL-truncated text."
    requirement: BOOT-10
    verification:
      - kind: unit
        ref: "ctest -R '^unit.core.retail-profile$' (case_identity)"
        status: pass
    human_judgment: false
  - id: D2
    description: "t64_machine_create accepts the canonical retail descriptor, reports the same profile, and create/destroy balances the tracked allocator."
    requirement: BOOT-10
    verification:
      - kind: unit
        ref: "ctest -R '^unit.core.retail-profile$' (case_create)"
        status: pass
    human_judgment: false
  - id: D3
    description: "The widened t64_has_si_v27_profile is true for 14/22/27 and 15/22/27 only; the descriptor-14-only capability predicates stay false for descriptor 15."
    requirement: BOOT-10
    verification:
      - kind: unit
        ref: "ctest -R '^(unit\\.core\\.profile\\.v27-(predicates|predicate-matrix|registry)|unit\\.core\\.retail-profile)$'"
        status: pass
    human_judgment: false
  - id: D4
    description: "The retail canonical hash is pinned and distinct from the phase-17 and four si-v3 hashes; forged descriptor 15 is refused with T64_STATUS_INVALID_ARGUMENT."
    requirement: BOOT-10
    verification:
      - kind: unit
        ref: "ctest -R '^unit.core.retail-profile$' (case_hash_distinct, case_create_refusals)"
        status: pass
    human_judgment: false
  - id: D5
    description: "The gate test inventory contains unit.core.retail-profile once and the membership site list carries the retail functions."
    verification:
      - kind: automated
        ref: "sh scripts/check-test-inventory.sh --preset gate + python3 -B scripts/list-membership-sites.py --check docs/spec/profile-membership-sites.txt"
        status: pass
    human_judgment: false

duration: 8min
completed: 2026-12-11
status: complete
---

# Phase 22 Plan 01: Retail Profile Identity Summary

**Additive descriptor-15 retail profile on the model 22 / state 27 tuple, with canonical-hash identity, create-time forgery refusal, a widened state 27 predicate, and refreshed inventory/membership ledgers**

## Performance

- **Duration:** ~8 min
- **Started:** 2026-12-11T05:02:00Z
- **Completed:** 2026-12-11T05:07:17Z
- **Tasks:** 4
- **Files modified:** 9 (2 created, 7 modified)

## Accomplishments

- Added `ntsc-cart-4m-retail-local-v1` as descriptor 15 on model 22 / state 27, reusing the si-v3 family field list through a new `T64_SI_V3_RETAIL_FAMILY_COMMON_FIELDS` macro whose literal `15u` the provisional-profile parser can read. The four existing si-v3 descriptors and their macro are byte-identical.
- Added `has_retail_profile_id` / `is_retail_profile` (canonical-hash check) and create-time gates that refuse descriptor 15 under any other id, the retail id with altered bytes, and a descriptor 14 carrying the retail id.
- Added descriptor 15 to every v5-v14 serialization and validation version list, so it serializes the same policy fields as descriptor 14.
- Widened `t64_has_si_v27_profile` to the 14/22/27 and 15/22/27 tuples while keeping every descriptor-14-only capability predicate exact; `is_ai_family_profile` includes the retail predicate so create allocates the storage the widened predicates select.
- Added `unit.core.retail-profile` (identity, create, predicate matrix, pinned hash, refusals) and refreshed the gate inventory and membership-site ledgers.

## Task Commits

Each task was committed atomically:

1. **Task 1: End-to-end retail profile identity** - `d8e3ad30` (feat)
2. **Task 2: Widen the state 27 predicate** - `470c76c0` (feat)
3. **Task 3: Pin the retail hash and refusal cases** - `bdb30fdf` (test)
4. **Task 4: Refresh inventory and membership ledgers** - `6448f0ad` (chore)

**Plan metadata:** committed separately (docs: complete plan)

_Plan head before execution: `e3cde46ad86fea7a2625c39cee45e8a8f398a34d`._

## Files Created/Modified

- `core/t64_retail_boot_pins.h` - Retail id, boot route/status, ROM bounds, entry constants, zero digest macro
- `core/t64_machine.c` - Retail descriptor, retail family macro, id/hash predicates, lookup branch, create gates, version lists
- `core/t64_internal.h` - Widened `t64_has_si_v27_profile` (14 or 15 / 22 / 27)
- `core/tests/test_retail_profile.c` - Retail identity, create, predicate and hash-pin tests
- `core/tests/test_profile_v27.c` - Descriptor-15 tuple row now expects si_v27/si_profile true
- `core/CMakeLists.txt` - Registers `unit.core.retail-profile`
- `scripts/check-test-inventory.sh` - PHASE22_TESTS baseline
- `scripts/list-membership-sites.py` - Retail token additions
- `docs/spec/profile-membership-sites.txt` - Regenerated membership site list

## Decisions Made

- Retail descriptor gets its own family macro rather than modifying `T64_SI_V3_FAMILY_COMMON_FIELDS`, preserving the four existing descriptors and their hashes byte-for-byte.
- `is_retail_profile` mirrors `is_phase17_profile`: exact tuple plus canonical hash, so policy-field tampering is refused even under the correct id.
- The retail profile keeps the descriptor-14-only capability predicates false; Phase 22 needs only the first instruction, not the wider si-v3 behavior surface.
- Unused boot digests are explicit zeros because a ROM-own-IPL3 profile has no pinned asset, payload or boot-policy digest.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- The retail profile id and descriptor are in place for plan 22-02 (admission predicate) and 22-03 (retail boot entry).
- `t64_has_si_v27_profile` now selects the device family for descriptor 15, which downstream plans rely on.
- No blockers. The widened predicate is intentionally 14/22/27 + 15/22/27; state 28 remains unsupported.

---
*Phase: 22-retail-admission-and-first-guest-instruction*
*Completed: 2026-12-11*

## Self-Check: PASSED

- FOUND: core/t64_retail_boot_pins.h
- FOUND: core/tests/test_retail_profile.c
- FOUND: d8e3ad30, 470c76c0, bdb30fdf, 6448f0ad
