---
phase: 17-exact-rom-boot-and-bounded-result
plan: "16"
subsystem: runner-observer
tags: [phase17, pi-completion, stage2-dma, diagnostic, real-run-v1, attempt-05, backward-compat]
requires:
  - phase: 17 plan 14
    provides: Corrected observer that masks the PI DRAM write and follows the real trace order
  - phase: 17 plan 15
    provides: Attempt-04 preserved workset and the unresolved PI-completion sub-condition
provides:
  - Instrumented observer probe for the PI completion step state, transfer availability, observed digest, and expected digest
  - Additive allowed-but-optional first_failure.dma keys in the unreleased v1 protocol
  - Attempt-05 receipt isolating sub_reason step-state with observed vs expected values
affects: [phase17 gap closure, phase18 gate]
tech-stack:
  added: []
  patterns:
    - "Record a diagnostic probe before a validation check fails so one run separates sub-checks"
    - "Keep additive JSON keys allowed-but-optional and prove the legacy object shape still parses"
    - "Reconstruct an identity-bound checker at the report's recorded revision to recheck a preserved workset"
key-files:
  created:
    - docs/evidence/phase17-attempt-05.json
    - docs/evidence/phase17-attempt-05-status.md
  modified:
    - runner/t64_real_run_v1.h
    - runner/t64_real_run_v1.c
    - runner/t64_phase17_observe.h
    - runner/t64_phase17_observe.c
    - runner/tests/test_phase17_observe.c
    - runner/tests/test_real_run_v1.c
    - .planning/phases/17-exact-rom-boot-and-bounded-result/17-RESEARCH.md
key-decisions:
  - "Record pi_write_step, transfer availability, observed digest, and the pinned expected digest at PI_COMPLETE before either validation check runs, so one run isolates the sub-check."
  - "Serialize the diagnostic as additive allowed-but-optional dma keys; the legacy three-key object still parses, so the preserved attempt-04 envelope remains a valid standalone recheck."
  - "Attempt 05 isolates sub_reason step-state: observed step 0, expected 4; the transferred-RDRAM digest matched the sealed 8fb676da... pin."
  - "The standalone checker is identity-bound to its compile-time core revision and runner fingerprints; the preserved attempt-04 workset is rechecked with the reconstructed preserved checker (hash b5527f0c...), and the new parser's legacy-shape compatibility is proven by test_real_run_v1."
  - "No requirement is marked complete; BOOT-05 stays blocked and Phase 18 stays gated."
requirements-completed: []
requirements-reviewed: [BOOT-05, RUN-09, CORE-08]
requirements-status-unchanged: "BOOT-05 remains blocked; RUN-08, RUN-09, and CORE-08 keep their prior status; Phase 18 stays gated. This plan diagnoses only."
coverage:
  - id: D1
    description: "The observer records the PI-completion step state, transfer availability, observed digest, and expected digest before failing; synthetic Cases C and D fail first and pass after instrumentation."
    requirement: "BOOT-05"
    verification:
      - kind: unit
        ref: "runner/tests/test_phase17_observe.c#records step-state at PI completion mismatch; records transfer-digest at PI completion mismatch"
        status: pass
    human_judgment: false
  - id: D2
    description: "The additive v1 diagnostic fields round-trip and remain backward-compatible; a legacy three-key dma object still parses and the preserved attempt-04 workset rechecks ok."
    requirement: "RUN-09"
    verification:
      - kind: unit
        ref: "runner/tests/test_real_run_v1.c#accepts a legacy dma object with only the three original keys"
        status: pass
      - kind: integration
        ref: "build/phase17/attempt-05/tools/t64-result-check.b5527f0c real-run build/phase17/attempt-04/result.json <child> <capture>"
        status: pass
    human_judgment: false
  - id: D3
    description: "One instrumented attempt-05 records the isolated PI-completion sub-reason with observed vs expected values and unambiguous current-head provenance."
    requirement: "BOOT-05"
    verification:
      - kind: integration
        ref: "build/phase17/local/runner/t64-result-check real-run build/phase17/attempt-05/result.json <child> <capture>"
        status: pass
    human_judgment: true
    rationale: "The run is non-passing. Choosing and recording the deterministic sub_reason, and explaining why the identity-bound checker cannot accept the attempt-04 envelope after a HEAD rebuild, require a human-readable judgment that no single test asserts."
actuals:
  tokens: 13630
  tasks: 3
  commits: 3
  plan_head_before: "05e75e10b4b79bd764eaa3c2ec405df2dd8bf6c6"
  plan_head_after: "d731fd7532d82f744c1c41f92c67934086b50c9d"
duration: 20min
completed: 2026-12-09
status: complete
---

# Phase 17 Plan 16: Isolate the PI completion sub-condition Summary

**Attempt 05's instrumented observer isolated the PI-completion failure to the step-state sub-check: the transferred-RDRAM digest matched the sealed pin, but `pi_write_step` was 0 at `PI_COMPLETE` (expected 4), with additive backward-compatible v1 diagnostics.**

## Performance

- **Duration:** 20 min
- **Started:** 2026-12-09T07:23:00Z
- **Completed:** 2026-12-09T07:43:36Z
- **Tasks:** 3
- **Files modified:** 9

## Accomplishments

- Added the additive PI-completion diagnostic fields to the unreleased v1 first-failure struct and a synthetic RED/GREEN regression (Cases C and D) that failed at the two intended assertions before the observer change.
- Instrumented the stage-2 DMA completion validation to record `pi_write_step`, transfer-hash availability, the observed transferred-RDRAM digest, and the pinned expected digest before either check can fail.
- Serialized the diagnostic as allowed-but-optional `first_failure.dma` keys, keeping the legacy three-key object parseable; `test_real_run_v1` passes 70/70 and the preserved attempt-04 workset rechecks `ok`.
- Ran exactly one instrumented attempt-05 with the reviewed argv and `T64_REAL_KEEP_WORKSET=1`. The standalone strict checker returned `ok`; the guest verdict remains `fail`.
- Isolated the sub-condition deterministically: `sub_reason` is `step-state` (observed 0, expected 4); the transferred digest equals the sealed `8fb676da…` pin, so the digest check passed.
- Recorded unambiguous current-head provenance: `reviewed_revision` is `4ec8066…` and `core_source_sha256` is `sha256(4ec8066…)`; the attempt-04 stale configure-time revision does not recur.
- Re-verified attempts 01–04 unchanged; `core/` has no diff since `f2a1d8c`; PII/rights/provenance scans are clean; no requirement was marked complete.

## Task Commits

Each task was committed atomically (TDD RED then GREEN, then evidence):

1. **Task 1: Add the first-failure diagnostic fields and failing PI-completion regression cases** - `9d671a3` (test, RED)
2. **Task 2: Instrument the observer and serialize the PI-completion diagnostic additively** - `4ec8066` (feat, GREEN)
3. **Task 3: Run one instrumented attempt and record the isolated sub-reason** - `d731fd7` (docs)

**Plan metadata:** committed with SUMMARY/STATE/ROADMAP.

## Files Created/Modified

- `runner/t64_real_run_v1.h` — Additive `has_pi_complete_probe`, step, transfer-unavailable, observed-digest, and expected-digest fields.
- `runner/t64_real_run_v1.c` — Allowed-but-optional dma keys, optional-member parsing, additive serialization, equality, and consistency checks.
- `runner/t64_phase17_observe.h` — Observer probe state for the completion sub-check.
- `runner/t64_phase17_observe.c` — Records the probe at `PI_COMPLETE` before the step-state and digest checks; copies it into `first_failure`.
- `runner/tests/test_phase17_observe.c` — Case C (step-state reset) and Case D (transfer-digest) synthetic regressions.
- `runner/tests/test_real_run_v1.c` — Probe round-trip assertions and the legacy three-key dma parse control.
- `docs/evidence/phase17-attempt-05.json` — Portable attempt-05 receipt with `pi_complete_isolated`, provenance, and backward-compat evidence.
- `docs/evidence/phase17-attempt-05-status.md` — Human-readable isolation finding and next action.
- `.planning/phases/17-exact-rom-boot-and-bounded-result/17-RESEARCH.md` — Marked the two open questions resolved by 17-03 and 17-04.

## Verification

- RED at `9d671a3`: `test_phase17_observe` produced `not ok 10 - records step-state at PI completion mismatch` and `not ok 11 - records transfer-digest at PI completion mismatch`, exit 1, for the intended reasons.
- GREEN at `4ec8066`: `test_phase17_observe` 14/14 and `test_real_run_v1` 70/70, exit 0.
- Attempt-05 standalone recheck: `t64-result-check real-run` returned `ok build/phase17/attempt-05/result.json`, exit 0.
- Attempt-04 backward-compat recheck: the reconstructed preserved checker (`b5527f0c…`, identical to the attempt-04 receipt's recorded hash) returned `ok`, exit 0.
- Receipt jq check passed: `attempt_id == "attempt-05"`, `sub_reason == "step-state"`, `expected_step == 4`, `expected_transfer_sha == 8fb676da…`, `backward_compat.attempt_04_checker == "ok"`, `standalone_checker.classification == "ok"`, `prior_attempts_immutable.attempt_04.unchanged == true`, `reviewed_revision == HEAD`, `core_source_sha256 == sha256(HEAD)`.
- Scans: `pii-scan.sh --tree` 0 findings; `rights-scan.sh --tree` 0 findings; `check-provenance.sh` 0 errors.
- `git diff f2a1d8c..HEAD -- core/` is empty; attempts 01–04 hashes match their pins.

## Decisions Made

- The probe is captured once, before either validation check, and the transferred digest is read from the machine (never synthesized), so the recorded facts are the guest/PI observables.
- The four new dma keys are allowed-but-optional; the legacy three keys remain required. This preserves the attempt-04 envelope while keeping the schema closed.
- The deterministic `sub_reason` derivation is step-state, then transfer-hash-unavailable, then transfer-digest; attempt 05 resolved to step-state.
- The attempt-04 workset is rechecked with a reconstructed preserved checker because the standalone checker's expected identity is its own compile-time revision and runner fingerprints.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] The HEAD-built checker cannot accept the preserved attempt-04 envelope**
- **Found during:** Task 3 (backward-compat recheck)
- **Issue:** The plan expected `build/phase17/local/runner/t64-result-check` rebuilt at the new HEAD to return `ok` on the attempt-04 workset. The checker's expected identity includes its compile-time core revision and runner build/source fingerprints; a HEAD rebuild therefore rejects the attempt-04 envelope on identity, not schema.
- **Fix:** Reconstructed the preserved attempt-04 checker from the pristine 17-14 GREEN source with the attempt-04 configure-time revision and runner fingerprints. The rebuilt binary hash equals the attempt-04 receipt's recorded checker hash `b5527f0c…` and returns `ok` on the preserved workset. Separately, the new parser's backward compatibility is proven by the `test_real_run_v1` legacy three-key dma control (70/70).
- **Files modified:** ignored local build storage only; the receipt records the exact path, hash, command, and identity-binding explanation.
- **Verification:** `build/phase17/attempt-05/tools/t64-result-check.b5527f0c real-run <attempt-04 workset>` returned `ok`, exit 0; `test_real_run_v1` 70/70.
- **Committed in:** `d731fd7` (Task 3 commit)

---

**Total deviations:** 1 auto-fixed (1 blocking verification-method correction).
**Impact on plan:** The additive schema is still proven backward-compatible. The deviation corrects a plan premise about checker identity binding and is disclosed in the receipt and status rather than hidden.

## Issues Encountered

- The attempt-05 supervisor produced `result.json`, `run.meta`, the retained workset, and stdout/stderr, but no separate `intent.json` or process-observation file (those attempt-04 files came from the 17-15 wrapper, not the supervisor). The receipt records only artifacts that exist.
- The guest remains non-passing: no stage2-entry, embedded-ELF handoff, transcript, or code-13 completion was observed. The isolated next condition is the PI step state at `PI_COMPLETE`.

## User Setup Required

None — no external service configuration required.

## Next Phase Readiness

- Phase 17 stays in progress. A later plan must investigate why the PI step machine is not in the fully matched state at `PI_COMPLETE`.
- BOOT-05 stays blocked; RUN-08, RUN-09, and CORE-08 keep their prior status. Phase 18 stays gated.

---
*Phase: 17-exact-rom-boot-and-bounded-result*
*Completed: 2026-12-09*

## Self-Check: PASSED

- `docs/evidence/phase17-attempt-05.json`, `docs/evidence/phase17-attempt-05-status.md`, and `17-16-SUMMARY.md` exist.
- Commits `9d671a3` (RED), `4ec8066` (GREEN), and `d731fd7` (evidence) are ancestors of HEAD; the RED commit precedes the GREEN change.
- `test_phase17_observe` 14/14 and `test_real_run_v1` 70/70 pass; the attempt-05 and attempt-04 strict rechecks return `ok`.
- `core/` is untouched; no requirement marked complete; Phase 18 remains gated.
