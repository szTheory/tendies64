---
phase: 17-exact-rom-boot-and-bounded-result
plan: "24"
subsystem: core/bus
tags: [n64, bus, pif-ram, profile-gating, digest, continuity]

requires:
  - phase: 17-exact-rom-boot-and-bounded-result
    provides: "attempt-09 measured the PIF-window store refusal at 0x1fc007fc (plan 17-23)"
provides:
  - "Profile-gated 64-byte PIF RAM window (0x1fc007c0..0x1fc007ff) backed by si.pif_ram"
  - "Un-static'd is_phase17_profile shared by the bus (id + canonical hash gate)"
  - "Unpinned candidate-path digest test and a re-proven 29-profile continuity receipt"
affects: ["17-25 attempt 10", "CORE-08", "Phase 18"]

actuals:
  tokens: 5114
  tasks: 3
  commits: 4

tech-stack:
  added: []
  patterns:
    - "Bus window gated by profile id + canonical hash, never the shared family tuple"
    - "Reuse existing hashed device storage instead of a second copy or digest walker entry"

key-files:
  created:
    - core/tests/test_phase17_pif_admission.c
    - docs/evidence/phase17-core-pif-continuity.json
  modified:
    - core/t64_internal.h
    - core/t64_prefix.h
    - core/t64_machine.c
    - core/t64_bus.c
    - core/tests/test_bus.c
    - core/CMakeLists.txt

key-decisions:
  - "Gate the PIF RAM window on is_phase17_profile (profile id + canonical hash), not the shared (14,22,27) tuple"
  - "Back the window with the existing machine->si.pif_ram and schedule no PIF/SI/joybus action"
  - "Keep the PIF ROM half and every other profile on the existing UNSUPPORTED decode"

patterns-established:
  - "PIF RAM window: address in 0x1fc007c0..0x1fc007ff decodes to T64_BUS_REGION_PIF_RAM only for the Phase 17 profile"

requirements-completed: []  # CORE-08 and BOOT-05 remain open by plan binding rule

coverage:
  - id: D1
    description: "Phase 17 store/read-back at 0x1fc007fc (0x08), width 1/2, alignment refusal, PIF ROM UNSUPPORTED, and same-tuple si-v3 refusal"
    requirement: CORE-08
    verification:
      - kind: unit
        ref: "core/tests/test_bus.c#test_phase17_pif_window"
        status: pass
    human_judgment: false
  - id: D2
    description: "Candidate-path proof that the PIF write changes the canonical digest over the real admitted ROM and that the same-tuple si-v3 profile still refuses with an unchanged digest"
    requirement: CORE-08
    verification:
      - kind: unit
        ref: "core/tests/test_phase17_pif_admission.c#test_phase17_pif_digest"
        status: pass
    human_judgment: false
  - id: D3
    description: "29-profile digest sweep over the frozen base reports differences 0 after the core change"
    requirement: CORE-08
    verification:
      - kind: other
        ref: "python3 -B scripts/digest-sweep.py --base 00fd12eabc26a86b1166d5126ff9a836f43cbf53 --head HEAD --roster docs/evidence/phase16-prior-profile-roster.txt --allow-head-registry-superset"
        status: pass
    human_judgment: false

duration: 28 min
completed: 2026-12-09
status: complete
plan_head_before: c0cb87c46b3ea41903f128e8401414b68375d4a7
plan_head_after: 647e1f51b2c045acdf11a2dcb5f63afc4b15bc90
---

# Phase 17 Plan 24: Profile-Gated PIF-RAM Window Summary

**Profile-gated 64-byte PIF RAM window backed by `si.pif_ram`, gated by profile id + canonical hash, with the PIF ROM half untouched, no PIF bus action, and the shipped 29 profiles re-proven at differences 0.**

## Performance

- **Duration:** 28 min
- **Started:** 2026-12-09T21:32:32Z
- **Completed:** 2026-12-09T22:00:15Z
- **Tasks:** 3
- **Files modified:** 8 (2 created)

## Accomplishments
- The measured attempt-09 refusal is gone: the Phase 17 profile's `sw $v1,0x7fc($v0)` at `0x1fc007fc` now returns `T64_STATUS_OK` and reads back `0x08`, width 1/2 included, through the existing `machine->si.pif_ram`.
- Isolation is by id + canonical hash (`is_phase17_profile`, un-static'd), not the `(14,22,27)` tuple: the si-v3 profile with the same tuple still gets `BUS_UNSUPPORTED`.
- The PIF ROM half (`0x1fc00000..0x1fc007bf`) stays `BUS_UNSUPPORTED` for every profile; `0x1fc00800` stays `BUS_UNMAPPED`; a misaligned width-4 access stays `BUS_ALIGNMENT`; no PIF/SI/joybus event is scheduled.
- The PIF write flows through the already-hashed `si.pif_ram` and changes the Phase 17 canonical digest with no digest walker change.
- The two-tree digest sweep over the frozen prior base reports `differences: 0` (2763 shared lines, 29 roster, head superset 30).

## Task Commits

Each task was committed atomically (Task 1 was TDD):

1. **Task 1 RED (test):** `ee448a6` — add Phase 17 PIF RAM window bus test (RED)
2. **Task 1 GREEN (feat):** `b9a8492` — profile-gated PIF RAM window for the Phase 17 profile
3. **Task 2 (deviation, test):** `0b9a967` — unpinned candidate-path PIF-RAM digest coverage
4. **Task 3 (docs):** `647e1f5` — record 29-profile PIF-RAM continuity sweep

**Plan metadata:** (this commit) docs: complete plan

## Files Created/Modified
- `core/t64_internal.h` — declaration of `is_phase17_profile` for the bus
- `core/t64_machine.c` — un-static the predicate (definition unchanged in place)
- `core/t64_bus.c` — `T64_BUS_REGION_PIF_RAM` decode + four switch sites, backed by `si.pif_ram`
- `core/t64_prefix.h` — regenerated through `gen-prefix-header.py --write` (never hand-edited)
- `core/tests/test_bus.c` — `test_phase17_pif_window`
- `core/tests/test_phase17_pif_admission.c` (new) — candidate-path digest/refusal test
- `core/CMakeLists.txt` — register the new unpinned test target
- `docs/evidence/phase17-core-pif-continuity.json` (new) — portable continuity receipt

## Decisions Made
- Gate on `is_phase17_profile` (id + canonical hash); never the shared tuple.
- Reuse `si.pif_ram`; add no second copy and no digest walker entry.
- No PIF bus action: the guest command word lands and stays as inert scratch.

## Deviations from Plan

**1. [Rule 4 - Architectural] Candidate-path coverage moved off the sealed admission test**
- **Found during:** Task 2
- **Issue:** Task 2 named `core/tests/test_phase17_admission.c`, but that file is hash-sealed by the independent review in `docs/evidence/phase17-review-pin-correction.json` (reviewed commit `f2a1d8cb25e91b2582d657e1bf490ef394ae284a`, source hash `cccac903d9436af67707ec416f44803d0016101c2777ab2359c9ed200b0b904a`). `runner/CMakeLists.txt` puts the file in `CMAKE_CONFIGURE_DEPENDS` and `scripts/build-phase17-fixture.py` refuses any byte change: editing it failed CMake configure with "pin-correction review does not bind both reviewed source files". Forging or rewriting the review receipt was rejected.
- **Fix:** After coordinator decision (Option 2), the file and receipt were left untouched; the two candidate-path assertions (digest changes over the real admitted Phase 17 ROM; same-tuple si-v3 refuses with an unchanged digest) were added in a new, unpinned white-box test `core/tests/test_phase17_pif_admission.c`, registered in `core/CMakeLists.txt`.
- **Files modified:** `core/tests/test_phase17_pif_admission.c` (new, sha256 recorded in the commit), `core/CMakeLists.txt`. `core/tests/test_phase17_admission.c` remains at its sealed hash `cccac903…`; `docs/evidence/phase17-review-pin-correction.json` is unchanged.
- **Verification:** `unit.core.phase17-pif-digest: checks=21 failures=0`; the sealed `unit.core.phase17-admission` (103) and `--candidate` (208) still pass.
- **Committed in:** `0b9a967`

**Total deviations:** 1 (Rule 4, coordinator-approved). **Impact:** The plan's named file is not edited; coverage moved to an equivalent unpinned test to preserve the independent-review seal. No behavior or scope change beyond the plan.

## Issues Encountered
- Task 2's named file is a sealed trust artifact; resolved by the Option 2 deviation above. The originally-attempted edit was reverted before any commit.

## User Setup Required
None - no external service configuration required.

## Next Phase Readiness
- The PIF RAM window is modeled for `ntsc-cart-4m-libdragon-fontfree-v1` only; plan 17-25 (attempt 10) can re-run the candidate under the same bounds.
- CORE-08 remains open; BOOT-05 stays blocked; Phase 18 stays gated. No requirement was marked complete.
- PIF command byte is inert scratch by design: if the guest polls for it to clear, that spin is the next observed refusal and is out of scope here.

## Self-Check: PASSED
