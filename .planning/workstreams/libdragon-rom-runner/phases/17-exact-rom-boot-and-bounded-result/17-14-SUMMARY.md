---
phase: 17-exact-rom-boot-and-bounded-result
plan: "14"
subsystem: runner-observer
tags: [phase17, observer, stage2-dma, pi-registers, trace-order, regression-test]
requires:
  - phase: 17 plan 13
    provides: Independent attempt-03 review and the gating next_step (observer-correction)
provides:
  - Corrected stage-2 DMA detection honoring the 24-bit PI DRAM mask and the real trace order
  - Synthetic regression covering the KSEG0 DRAM value and the PI_ISSUE-before-length-write ordering
affects: [phase17 gap closure, plan 15 candidate re-run, phase18 gate]
tech-stack:
  added: []
  patterns:
    - "Mask PI DMA register values with the device model's 24-bit mask before comparing against physical pins"
    - "Match observer state transitions to the actual trace emission order (DRAM, CART, PI_ISSUE, LENGTH)"
key-files:
  created: []
  modified:
    - runner/t64_phase17_observe.c
    - runner/tests/test_phase17_observe.c
key-decisions:
  - "Compare the masked DRAM write (value & 0x00ffffff) against the physical pin 0x003ffb78, matching core/t64_pi.c, while retaining the raw KSEG0 value in first_failure."
  - "Reorder the pi_write_step machine to the real emission order: DRAM -> CART -> PI_ISSUE -> LENGTH, instead of requiring the length write before PI_ISSUE."
  - "Require the fully matched step-4 state at PI_COMPLETE, and fail a wrong DRAM, CART, length, or DMA PC exactly as before."
  - "No requirement status changes: BOOT-05 remains blocked (the guest re-run is Plan 15) and Phase 18 stays gated."
requirements-completed: []
requirements-reviewed: [BOOT-05]
requirements-status-unchanged: "BOOT-05 remains blocked; Phase 18 stays gated. This observer correction does not itself complete the requirement."
coverage:
  - id: D1
    description: "The observer recognizes the real stage-2 DMA trace: KSEG0 DRAM 0x803ffb78 masked to 0x003ffb78, CART 0x10001150, PI_ISSUE, then the length write 0x487, without raising stage2-dma-mismatch."
    requirement: "BOOT-05"
    verification:
      - kind: unit
        ref: "runner/tests/test_phase17_observe.c#accepts the real-order stage-2 DMA issue and length write; records the masked DRAM match and the DMA length register"
        status: pass
    human_judgment: false
  - id: D2
    description: "A wrong length write (0x486) in the same real order still records FAILURE_STAGE2_DMA with the observed length register, so the correction does not widen acceptance."
    requirement: "BOOT-05"
    verification:
      - kind: unit
        ref: "runner/tests/test_phase17_observe.c#stops on a mismatched stage-2 DMA length; retains the stage-2 DMA failure with the observed length register"
        status: pass
    human_judgment: false
actuals:
  tokens: 2683
  tasks: 2
  commits: 2
  plan_head_before: "1ca9768e1bc7c51e8ca85b0b4e05cf19a5c45b52"
  plan_head_after: "9d0e527391cf8cee6866805772d676079e266b06"
duration: 3min
completed: 2026-12-09
status: complete
---

# Phase 17 Plan 14: Correct the observer stage-2 DMA detection Summary

**Observer now masks the KSEG0 PI DRAM write and matches the real DRAM→CART→PI_ISSUE→LENGTH trace order, locked by a synthetic regression that failed before the fix.**

## Performance

- **Duration:** 3 min
- **Started:** 2026-12-09T05:53:38Z
- **Completed:** 2026-12-09T05:56:53Z
- **Tasks:** 2
- **Files modified:** 2

## Accomplishments

- Re-asserted the Plan 13 gate (`next_step == observer-correction`) before touching code.
- Replaced the old stage-2 DMA synthetic case with two real-order cases: Case A feeds the KSEG0 DRAM value `0x803ffb78`, CART `0x10001150`, PI_ISSUE, then the length write `0x487`; Case B uses the same order with a wrong length `0x486`.
- Confirmed genuine RED: against the unmodified observer the test failed at checks 6, 7, and 9 for the intended reasons (the KSEG0 DRAM value was not recognized and the PI_ISSUE-before-length order was unhandled), then committed the failing test.
- Corrected the observer: masked the DRAM register with `0x00ffffff` before comparison, reordered the `pi_write_step` machine to the real emission order, and required the fully matched state at PI_COMPLETE.
- Confirmed GREEN: `test_phase17_observe` passes all 12 checks; `t64-runner-real`, `t64-supervisor`, and `t64-result-check` all build.
- No `core/`, profile, or sealed-pin change; the diff is limited to the two planned `runner/` files.

## Task Commits

Each task was committed atomically (TDD RED then GREEN):

1. **Task 1: Encode the real stage-2 DMA trace order as failing regression cases** — `d4bc83c` (test, RED)
2. **Task 2: Correct the stage-2 DMA detection to mask DRAM and defer the length check** — `9d0e527` (fix, GREEN)

**Plan metadata:** committed with SUMMARY/STATE/ROADMAP.

## Files Created/Modified

- `runner/t64_phase17_observe.c` — Mask the PI DRAM write with `0x00ffffff`; reorder the PI step machine to DRAM → CART → PI_ISSUE → LENGTH; gate PI_COMPLETE on the matched state; retain raw KSEG0/length values in `first_failure`.
- `runner/tests/test_phase17_observe.c` — Case A (valid real order) and Case B (wrong length) regression cases; existing first-retirement and completion-exception cases unchanged.

## Decisions Made

- Applied the device model's 24-bit PI DRAM mask in the observer rather than storing the KSEG0 form as the expectation. The physical pin `0x003ffb78` and the sealed `T64_PHASE17_RUN_STAGE2_DMA_DRAM` are unchanged; the raw `0x803ffb78` is still recorded in `first_failure` for honest diagnostics.
- Kept the `pi_write_step` ordering machine but reordered it to the actual trace order (DRAM, CART, PI_ISSUE, LENGTH) instead of adding new header fields. This enforces the real order while preserving rejection of wrong DRAM, CART, length, and DMA PC.
- Left requirement status untouched per the binding project rule: `BOOT-05` stays blocked until the Plan 15 guest re-run observes completion; `requirements-completed` is intentionally empty rather than copying the plan's `requirements` verbatim.

## Deviations from Plan

None — plan executed exactly as written.

## Issues Encountered

None.

## Verification

- Gate: `jq -e '.next_step == "observer-correction"' docs/evidence/phase17-review-attempt-03.json` → `true`.
- RED: `build/phase17/local/runner/test_phase17_observe` exited 1 at commit `d4bc83c`; checks 6, 7, 9 failed (real-order acceptance, masked DRAM/length recording, and the retained length register).
- GREEN: `cmake --build build/phase17/local --target test_phase17_observe t64-runner-real t64-supervisor t64-result-check` succeeded; `build/phase17/local/runner/test_phase17_observe` exited 0 with `1..12` and no `not ok`.
- Scope: `git diff --name-only 1ca9768..HEAD` lists only `runner/t64_phase17_observe.c` and `runner/tests/test_phase17_observe.c`; `git diff --name-only HEAD -- core/` is empty.
- `sh scripts/pii-scan.sh --tree` → 0 findings; `sh scripts/rights-scan.sh --tree` → 0 findings.

## User Setup Required

None — no external service configuration required.

## Next Phase Readiness

- Plan 15 can launch the bounded candidate re-run against the corrected observer; the sealed pins, profile, and inputs are unchanged.
- BOOT-05 remains blocked and Phase 18 remains gated until the guest reaches stage2-entry, the embedded ELF handoff, the expected transcript, and the code-13 completion.

---
*Phase: 17-exact-rom-boot-and-bounded-result*
*Completed: 2026-12-09*

## Self-Check: PASSED

- `runner/t64_phase17_observe.c` and `runner/tests/test_phase17_observe.c` exist and are modified only in the planned scope.
- Commits `d4bc83c` (RED) and `9d0e527` (GREEN) are ancestors of HEAD; the RED commit precedes the fix.
- The test genuinely failed before the fix (checks 6, 7, 9) and passes after (12/12).
- No `core/` change; no requirement marked complete.
