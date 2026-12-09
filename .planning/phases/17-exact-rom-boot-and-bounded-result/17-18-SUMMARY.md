---
phase: 17-exact-rom-boot-and-bounded-result
plan: "18"
subsystem: runner-observer
tags: [phase17, pi-trace, completion-dispatch, stage2-dma, machine-state-gate, real-run-v1, gap-closure]
requires:
  - phase: 17 plan 17
    provides: Ordered PI step-event log and the confirmed trace-kind collision (attempt 06)
provides:
  - Classification of a post-issue kind-1 PI record as the scheduler PI completion dispatch (non-resetting 'd' step-log entry; pi_write_step preserved)
  - Stage-2 DMA completion gate derived from latched machine state (masked DRAM, cart, length) plus the unchanged sealed transferred-RDRAM digest
  - Case E regression that replays the real order plus the completion-dispatch record and fails against the pre-fix observer
affects: [phase17 gap closure, phase18 gate]
tech-stack:
  added: []
  patterns:
    - "Classify a trace record by its position in the one-transfer state machine, not only its numeric (device, kind) tuple"
    - "Derive a completion milestone from latched machine state rather than a trace-order write-sequence counter"
key-files:
  created: []
  modified:
    - runner/t64_phase17_observe.c
    - runner/tests/test_phase17_observe.c
key-decisions:
  - "A post-issue (device PI, kind PI_ISSUE) record is the scheduler completion dispatch: leave pi_write_step unchanged and log a non-resetting 'd' entry (from == to)."
  - "The PI_COMPLETE validation no longer consults pi_write_step; it requires the latched masked DRAM 0x003ffb78, cart 0x10001150, length 0x487, the existing WR_LEN retirement at the pinned PC, and the sealed transferred-RDRAM digest. pi_write_step remains a diagnostic and the issue-order gate."
  - "Runner-only fix: no core/, profile, sealed-pin, serializer, or spec change. No Phase 17 requirement is marked complete; BOOT-05 stays blocked and Phase 18 stays gated."
requirements-completed: []
requirements-reviewed: [BOOT-05, RUN-09, CORE-08]
requirements-status-unchanged: "BOOT-05 remains blocked; RUN-09 and CORE-08 keep their prior status; Phase 18 stays gated. This plan fixes the observer only."
coverage:
  - id: C1
    description: "The observer no longer resets the write step on the scheduler completion-dispatch record and records it as a non-resetting 'd' entry, so PI_COMPLETE proceeds to the digest check."
    requirement: "RUN-09"
    verification:
      - kind: unit
        ref: "runner/tests/test_phase17_observe.c#completion-dispatch record does not reset the step; records the completion-dispatch as a non-resetting entry"
        status: pass
    human_judgment: false
  - id: C2
    description: "The stage-2 DMA milestone is derived from latched machine state and the sealed digest; a wrong length, wrong DRAM, wrong cart, wrong PC, and a digest mismatch still reject as stage2-dma-mismatch, and the v1 contract (legacy three-key dma) stays green."
    requirement: "CORE-08"
    verification:
      - kind: unit
        ref: "runner/tests/test_phase17_observe.c#stops on a mismatched stage-2 DMA length; records step-state at PI completion mismatch; records transfer-digest at PI completion mismatch"
        status: pass
      - kind: unit
        ref: "runner/tests/test_real_run_v1.c (70/70, incl. accepts a legacy dma object with only the three original keys)"
        status: pass
    human_judgment: false
actuals:
  tokens: 1457
  tasks: 2
  commits: 2
  plan_head_before: "000fa2aac468250d2df9cee1967c673be2977e5e"
  plan_head_after: "cea6c074807e1d6aa97e3a1dfa0a9456b9cb5e15"
duration: 8min
completed: 2026-12-09
status: complete
---

# Phase 17 Plan 18: Fix the observer PI-completion classification Summary

**The observer now classifies the scheduler's PI completion-dispatch record as a non-resetting `'d'` entry (step preserved at 4) and derives the stage-2 DMA completion milestone from latched machine state plus the unchanged sealed digest, instead of the trace-order `pi_write_step` counter — locked RED-first by a Case E regression that replays the exact attempt-06 collision.**

## Performance

- **Duration:** 8 min
- **Completed:** 2026-12-09T16:36:39Z
- **Tasks:** 2
- **Files modified:** 2

## Accomplishments

- Added Case E to `runner/tests/test_phase17_observe.c`: it replays the real-order stage-2 sequence (prepared entry, first retire, DRAM/CART writes, PI_ISSUE token 99, DMA-PC retirement), the WR_LEN write, the completion-dispatch record `(device PI, kind PI_ISSUE, value 0x488)`, and a matching `PI_COMPLETE` token 99. Against the pre-fix observer it fails at exactly `not ok 14 - completion-dispatch record does not reset the step` and `not ok 15 - records the completion-dispatch as a non-resetting entry` (the pre-fix observer resets the step to 0 and emits an `'i'` entry instead of `'d'`), exit 1.
- In `runner/t64_phase17_observe.c`, split the PI_ISSUE branch: a further kind-1 PI record after a matched issue is the completion dispatch — logged as `step_log_add(..., 'd', 0u, value, step, step)` and left without any step mutation or failure. The matched-issue arm and the pre-issue non-matching arm are unchanged.
- Replaced the `pi_write_step != 4u` completion gate with a direct machine-state gate: `pi_has_dram`, masked DRAM `0x003ffb78`, `pi_has_cart`, cart `0x10001150`, `pi_has_length_register`, length `0x487`. The probe capture (`pi_complete_probed`/`pi_complete_step`) and the transferred-RDRAM digest check are unchanged.
- GREEN: `test_phase17_observe` 18/18 and `test_real_run_v1` 70/70 (including the legacy three-key dma control); `git diff f2a1d8c..HEAD -- core/` is empty.

## Task Commits

Each task was committed atomically (TDD RED then GREEN):

1. **Task 1: Add a failing regression that replays the completion-dispatch record** - `0a237f1` (test, RED)
2. **Task 2: Classify the completion dispatch and derive the completion gate from machine state** - `cea6c07` (fix, GREEN)

**Plan metadata:** committed with SUMMARY/STATE/ROADMAP.

## Files Created/Modified

- `runner/tests/test_phase17_observe.c` — Case E regression (two new checks) inserted between Case D and the completion-exception block.
- `runner/t64_phase17_observe.c` — KIND `'d'` documentation, the `else if (pi_issued)` completion-dispatch arm, and the machine-state PI_COMPLETE gate replacing the `pi_write_step` consult.

## Verification

- RED at `0a237f1`: `test_phase17_observe` produced `not ok 14 - completion-dispatch record does not reset the step` and `not ok 15 - records the completion-dispatch as a non-resetting entry`, exit 1, for the intended reasons (step reset to 0, no `'d'` entry).
- GREEN at `cea6c07`: exact plan verify passed — `test_phase17_observe` 18/18, `test_real_run_v1` 70/70, and `git diff f2a1d8c..HEAD -- core/` empty.
- Specificity preserved: Case B (wrong length) still fails at the WR_LEN write; Case C (resetting PI-region write) still records step 0 and fails as stage2-dma-mismatch; Case D (no reset) records step 4 and fails on the digest mismatch. A wrong DRAM or cart is still rejected at issue match; a wrong PC still fails because `pi_dma_pc_retired` is only set for a retirement at the pinned DMA PC.

## Decisions Made

- A post-issue kind-1 PI record is the scheduler completion dispatch, not a second issue; it is logged as a non-resetting `'d'` entry and never mutates `pi_write_step`.
- The completion verdict is derived from latched machine state plus the sealed digest; `pi_write_step` remains a diagnostic and the issue-order gate only.
- No requirement status changed; the bounded re-run (attempt 07) belongs to plan 17-19.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

- `state.advance-plan` declined because sibling plan `17-19` has no SUMMARY yet (expected for a mid-phase gap-closure plan). STATE.md's Current Position was updated manually to record plan 18 and the fix; the session/stopped-at fields were updated by `state.record-session`.

## User Setup Required

None.

## Next Phase Readiness

- Phase 17 stays in progress. The observer classification defect and the fragile step-state gate are fixed; plan 17-19 runs the bounded attempt-07 candidate and records the receipt.
- BOOT-05 stays blocked; RUN-09 and CORE-08 keep their prior status; Phase 18 stays gated.

---

## Self-Check: PASSED

- `runner/t64_phase17_observe.c` and `runner/tests/test_phase17_observe.c` are modified and committed.
- Commits `0a237f1` (RED) and `cea6c07` (GREEN) are ancestors of HEAD; the RED commit precedes the GREEN change.
- `test_phase17_observe` 18/18 and `test_real_run_v1` 70/70 pass; `git diff f2a1d8c..HEAD -- core/` is empty.
- No requirement marked complete; Phase 18 remains gated.
