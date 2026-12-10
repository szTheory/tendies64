---
phase: 17-exact-rom-boot-and-bounded-result
plan: "17"
subsystem: runner-observer
tags: [phase17, pi-trace, step-event-log, stage2-dma, real-run-v1, attempt-06, backward-compat, diagnosis]
requires:
  - phase: 17 plan 16
    provides: PI-completion probe isolating the step-state sub-check (observed 0, expected 4)
provides:
  - Ordered, bounded PI step-event log recorded from the live pi_write_step around every PI-range write and PI event
  - Additive allowed-but-optional first_failure.dma keys (step_log, step_log_overflow, pi_range_read_count) with the legacy three-key object still parseable
  - Synthetic RED/GREEN regression for the real-order transitions and the resetting write
  - Attempt-06 receipt with the raw step_log and the deterministic other-step-machine-defect classification
affects: [phase17 gap closure, phase18 gate]
tech-stack:
  added: []
  patterns:
    - "Append a bounded diagnostic log from live state around unchanged mutations, never reconstructed"
    - "Keep additive JSON keys allowed-but-optional and prove the legacy object shape still parses"
    - "Classify a failure deterministically from the captured trace into a closed set"
key-files:
  created:
    - docs/evidence/phase17-attempt-06.json
    - docs/evidence/phase17-attempt-06-status.md
  modified:
    - runner/t64_real_run_v1.h
    - runner/t64_phase17_observe.h
    - runner/t64_phase17_observe.c
    - runner/t64_real_run_v1.c
    - runner/tests/test_phase17_observe.c
    - runner/tests/test_real_run_v1.c
    - docs/spec/real-run-protocol.md
key-decisions:
  - "Record the ordered log by appending from the live pi_write_step around the unchanged step mutations, PI_ISSUE, and PI completion; never reconstruct a matching sequence."
  - "Serialize the trace as additive allowed-but-optional dma keys; the legacy three-key object still parses and the committed control stays green."
  - "Classify the cause from the raw step_log with the plan's deterministic rules: other-step-machine-defect (a second i entry appears between the WR_LEN and PI_COMPLETE entries)."
  - "The second i entry is the scheduler's PI completion dispatch trace: T64_PI_EVENT_COMPLETE (1) equals T64_TRACE_KIND_PI_ISSUE and T64_DEVICE_PI equals T64_TRACE_DEVICE_PI (3), so the observer reads it as a second issue and resets the step. The guest performs no extra PI-register write."
  - "The transferred-RDRAM digest still equals the sealed 8fb676da... pin; the run still fails at stage2-dma-mismatch with step 0. No fix is applied in this plan."
  - "No Phase 17 requirement is marked complete; BOOT-05 stays blocked and Phase 18 stays gated."
requirements-completed: []
requirements-reviewed: [BOOT-05, RUN-09, CORE-08]
requirements-status-unchanged: "BOOT-05 remains blocked; RUN-08, RUN-09, and CORE-08 keep their prior status; Phase 18 stays gated. This plan diagnoses only."
coverage:
  - id: D1
    description: "The observer records the ordered PI step-event log (0>1, 1>2, 2>3, 3>4, and the PI_COMPLETE 4>4) plus the resetting write's 4>0 transition, the overflow marker, and the PI-range read count; the synthetic assertions fail first and pass after instrumentation."
    requirement: "RUN-09"
    verification:
      - kind: unit
        ref: "runner/tests/test_phase17_observe.c#records the ordered PI step-event log; records the resetting write in the step-event log"
        status: pass
    human_judgment: false
  - id: D2
    description: "The additive v1 fields round-trip with non-null values, the outer report converges on the child, and a legacy three-key dma object still parses with no refusal."
    requirement: "RUN-09"
    verification:
      - kind: unit
        ref: "runner/tests/test_real_run_v1.c#accepts a legacy dma object with only the three original keys; bounded first failure serializes and reads with guest status; supervisor binds first failure to the companion child"
        status: pass
    human_judgment: false
  - id: D3
    description: "One instrumented attempt-06 records the raw ordered step_log and the deterministic classification other-step-machine-defect, with observed step 0 vs expected 4 and a byte-correct transfer digest."
    requirement: "BOOT-05"
    verification:
      - kind: integration
        ref: "build/phase17/local/runner/t64-result-check real-run build/phase17/attempt-06/result.json <child> <capture>"
        status: pass
    human_judgment: true
    rationale: "The run is non-passing. Choosing and recording the deterministic classification from the captured log, and explaining the trace-kind collision, require a human-readable judgment that no single test asserts."
actuals:
  tokens: 14067
  tasks: 3
  commits: 3
  plan_head_before: "fff8dc034081c6b3523de7224940c5aba7442e2c"
  plan_head_after: "f1f6b2ceeb3d8ab63c5c7e765ce0e7cbb6a98510"
duration: 20min
completed: 2026-12-09
status: complete
---

# Phase 17 Plan 17: Capture the ordered PI trace and record the actual cause Summary

**Attempt 06 captured the ordered PI step-event log and classified the step-state mismatch as `other-step-machine-defect`: the scheduler's PI completion dispatch record (kind 1 == PI_ISSUE) resets the observer step from 4 to 0 before `PI_COMPLETE`, while the transferred-RDRAM digest still matches the sealed `8fb676da…` pin.**

## Performance

- **Duration:** 20 min
- **Started:** 2026-12-09T15:30:31Z
- **Completed:** 2026-12-09T15:50:14Z
- **Tasks:** 3
- **Files modified:** 9

## Accomplishments

- Added the additive `step_log`, `step_log_overflow`, and `pi_range_read_count` fields to the unreleased v1 first-failure struct and a synthetic RED/GREEN regression. The new assertions failed at the two intended checks (`not ok 11`, `not ok 13`) against the unmodified observer and passed after instrumentation.
- Instrumented the observer to append a bounded `TICK|KIND|ADDR|VAL|FROM|TO` log from the live `pi_write_step` around every PI-range `BUS_WRITE32`, `PI_ISSUE`, and PI completion, count PI-range `BUS_READ32` polls, and set the overflow marker when the 2048-byte buffer fills.
- Serialized the trace as allowed-but-optional `first_failure.dma` keys, keeping the legacy three-key object parseable; `test_real_run_v1` passes 70/70 including the legacy three-key dma control and the new-field round-trip, and the normative dma schema was updated.
- Ran exactly one instrumented attempt-06 with the reviewed argv and `T64_REAL_KEEP_WORKSET=1`. The standalone strict checker returned `ok`; the guest verdict remains `fail` at `stage2-dma-mismatch` with step 0.
- Captured the ordered trace: DRAM `0>1`, CART `1>2`, PI_ISSUE `2>3`, WR_LEN `3>4`, then a second `i`-shaped record `4>0` at the completion tick, then `PI_COMPLETE` `0>0`.
- Classified the cause deterministically as `other-step-machine-defect` and reconciled it against the raw log. The second `i` is the scheduler's PI completion dispatch trace (`T64_PI_EVENT_COMPLETE == 1 == T64_TRACE_KIND_PI_ISSUE`, `T64_DEVICE_PI == T64_TRACE_DEVICE_PI == 3`); the guest performs no extra PI-register write.
- Re-verified attempts 01–05 unchanged; `core/` has no diff since `f2a1d8c`; PII/rights/provenance scans are clean; no requirement was marked complete.

## Task Commits

Each task was committed atomically (TDD RED then GREEN, then evidence):

1. **Task 1: Add the step-event-log contract fields and a failing ordered-log regression** - `d56fff6` (test, RED)
2. **Task 2: Instrument the observer, serialize the step-event log additively, and update the normative schema** - `c3d4f9a` (feat, GREEN)
3. **Task 3: Run one instrumented attempt-06 and record the observed cause** - `f1f6b2c` (docs)

**Plan metadata:** committed with SUMMARY/STATE/ROADMAP.

## Files Created/Modified

- `runner/t64_real_run_v1.h` — `T64_REAL_RUN_V1_STEP_LOG_SIZE` and additive `has_step_log`, `step_log`, `step_log_overflow`, `pi_range_read_count` fields.
- `runner/t64_phase17_observe.h` — Observer log buffer, length, overflow, and read-count state.
- `runner/t64_phase17_observe.c` — Bounded `step_log_add`, instrumentation at every step mutation/issue/completion, read counting, and first-failure copy.
- `runner/t64_real_run_v1.c` — Allowed-but-optional dma keys, optional parsing with the relaxed rejection and consistency rules, additive serialization, and equality.
- `runner/tests/test_phase17_observe.c` — Case C resetting-write and Case D ordered-log assertions (the RED).
- `runner/tests/test_real_run_v1.c` — New-field round-trip assertions, outer/child convergence, and the extended legacy three-key control.
- `docs/spec/real-run-protocol.md` — Normative dma schema now lists the additive allowed-but-optional keys.
- `docs/evidence/phase17-attempt-06.json` — Portable receipt with the raw `step_log` and the deterministic classification.
- `docs/evidence/phase17-attempt-06-status.md` — Human-readable trace finding reconciled against the raw log.

## Verification

- RED at `d56fff6`: `test_phase17_observe` produced `not ok 11 - records the resetting write in the step-event log` and `not ok 13 - records the ordered PI step-event log`, exit 1, for the intended reasons.
- GREEN at `c3d4f9a`: `test_phase17_observe` 16/16 and `test_real_run_v1` 70/70, exit 0.
- Attempt-06 standalone recheck: `t64-result-check real-run` returned `ok build/phase17/attempt-06/result.json`, exit 0.
- Attempt-06 receipt jq check passed: `attempt_id == "attempt-06"`, `reviewed_revision == HEAD` (`c3d4f9a…`), `core_source_sha256 == sha256(HEAD)`, `standalone_checker.classification == "ok"`, `backward_compat.legacy_dma_control == "ok"`, `prior_attempts_immutable.attempt_05.unchanged == true`, `diagnosis.classification == "other-step-machine-defect"`, `observed_step_final == 0`, `expected_step == 4`, `expected_transfer_sha == 8fb676da…`, `step_log` non-empty, `step_log_overflow == 0`.
- Scans: `pii-scan.sh --tree` 0 findings; `rights-scan.sh --tree` 0 findings; `check-provenance.sh` 0 errors.
- `git diff f2a1d8c..HEAD -- core/` is empty; attempts 01–05 hashes match their pins.

## Decisions Made

- The log is appended from the live `pi_write_step` around the unchanged mutations; the step-mutation conditions and the two validation checks' semantics are unchanged.
- The trace keys are additive and allowed-but-optional; the legacy three keys stay required and individually nullable, so pre-extension reports still parse.
- The deterministic classification is `other-step-machine-defect` (rule 4: a second `i` entry between WR_LEN and PI_COMPLETE).
- The second `i` is the scheduler's completion-dispatch trace, not a guest write; the "reset" is a trace-kind collision, and this is recorded as the observed cause.
- No requirement is marked complete; the fix is deferred to plan 17-18.

## Deviations from Plan

None - plan executed exactly as written.

The only implementation choice worth noting: the plan asked to "add a legacy-dma-object parse control"; the committed 17-16 control already parsed exactly that shape, so its assertion was extended with `has_step_log == false` rather than duplicating the fixture. This preserves the same proof without redundant coverage.

## Issues Encountered

- The host 1-minute load rose to 11.03 before the run, above the limit of 8. The run was deferred; a poll resumed at 6.56 and the single invocation executed at 7.05. All readings are recorded in the receipt.
- The guest remains non-passing: no stage2-entry, embedded-ELF handoff, transcript, or code-13 completion was observed. The isolated next condition is now a known trace-classification defect.

## User Setup Required

None — no external service configuration required.

## Next Phase Readiness

- Phase 17 stays in progress. The ordered trace is captured and classified; plan 17-18 can apply the fix.
- BOOT-05 stays blocked; RUN-08, RUN-09, and CORE-08 keep their prior status. Phase 18 stays gated.

---
*Phase: 17-exact-rom-boot-and-bounded-result*
*Completed: 2026-12-09*

## Self-Check: PASSED

- `docs/evidence/phase17-attempt-06.json`, `docs/evidence/phase17-attempt-06-status.md`, and `17-17-SUMMARY.md` exist.
- Commits `d56fff6` (RED), `c3d4f9a` (GREEN), and `f1f6b2c` (evidence) are ancestors of HEAD; the RED commit precedes the GREEN change.
- `test_phase17_observe` 16/16 and `test_real_run_v1` 70/70 pass; the attempt-06 strict recheck returns `ok`.
- `core/` is untouched; no requirement marked complete; Phase 18 remains gated.
