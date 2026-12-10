---
phase: 18-qualification-and-claim-boundaries
plan: 07
subsystem: evidence
tags: [n64, qualification, receipt, validator, schema, seeded-defect, evid-01]
requires:
  - phase: 18-qualification-and-claim-boundaries
    provides: pre-registered contract and inventory (18-01), eight-class controls (18-03), before sweep (18-04), sanitizer subset (18-05)
  - phase: 17-exact-rom-boot-and-bounded-result
    provides: preserved attempt-12 diagnostic receipt and the qualifying bound identity
provides:
  - Strict, fail-closed Phase 18 receipt validator with a seeded-defect selftest
  - repo.phase18-receipt CTest registered with PHASE18_TESTS inventory coverage
affects: [18-qualification-and-claim-boundaries]
actuals:
  tokens: 42000
  tasks: 2
  commits: 2
tech-stack:
  added: []
  patterns:
    - Exact-key JSON schema with duplicate-key refusal via object_pairs_hook
    - One seeded defect per rule plus a clean control; the gate runs the selftest before the receipt exists
    - Bind digests to their preserved files (contract, preflight, attempt-12) instead of trusting the receipt
key-files:
  created:
    - scripts/check-phase18-receipt.py
  modified:
    - runner/CMakeLists.txt
    - scripts/check-test-inventory.sh
key-decisions:
  - "Define the receipt schema explicitly in the validator: no phase SPEC enumerates the EVID-01 field set, so the validator is the binding and the later receipt plan reads it."
  - "Read the actual contract, inventory, preflight, and attempt-12 digests from the repository and compare them to the receipt, so a self-consistent but wrong sha256 is refused."
  - "Seed one defect per rule and keep a clean control; a green process with no seeded rejects is not evidence that the rules run."
  - "Use a robust CTest-name count (`^[[:space:]]*Test[[:space:]]+#[0-9]+:`), because CTest right-aligns test numbers and the plan's literal two-space-sensitive grep undercounts."
requirements-completed: [EVID-01]
coverage:
  - id: D1
    description: "The validator fails closed on unknown and duplicate keys, bad digests, unsafe paths, missing/duplicate classes, pass verdicts, bad sweeps, bad sanitizer records, bad runner identity, wrong invocation counters, a missing or mismatched preflight, a wrong prior diagnostic, and mislabeled hosted runs."
    requirement: EVID-01
    verification:
      - kind: unit
        ref: "python3 -B scripts/check-phase18-receipt.py --selftest (36 cases, 0 failures)"
        status: pass
    human_judgment: false
  - id: D2
    description: "The validator is a first-class CTest name discovered exactly once in the canonical build/gate tree and included in the test inventory."
    requirement: EVID-01
    verification:
      - kind: integration
        ref: "cmake --preset gate; ctest -N -R '^repo\\.phase18-receipt$'; sh scripts/check-test-inventory.sh --preset gate"
        status: pass
    human_judgment: false
duration: ~30min
completed: 2026-12-10
status: complete
plan_head_before: 9f2147771c7bb5020173ed5fec387017dccf3653
plan_head_after: c37ad19
commits: 2
---

# Phase 18 Plan 07: Receipt validator and CTest registration Summary

**A strict, stdlib-only Phase 18 receipt validator now fails closed on every seeded defect class, and its selftest is discovered exactly once as `repo.phase18-receipt` in the canonical gate tree and the reviewed inventory.**

## Performance

- **Duration:** ~30 min
- **Started:** 2026-12-10T22:20Z (approximately)
- **Completed:** 2026-12-10T22:45Z (last task commit)
- **Tasks:** 2
- **Files created/modified:** 3

## Accomplishments

- Wrote `scripts/check-phase18-receipt.py` with an exact-key schema for the top-level receipt, artifact, toolchain, profile, contract, runner, invocation, observations, preflight, case inventory, continuity, sanitizer, CI, claims, prior diagnostic, scans, requirements, and the optional close-time audit block.
- Implemented duplicate-key refusal through `object_pairs_hook` (not a dict, so duplicates cannot be silently collapsed), unknown-key and missing-key refusal at every object, 64-lowercase-hex digest checks, decimal-string u64 checks, and path safety (absolute, home-relative, parent traversal, private-workspace).
- Bound the receipt to the preserved evidence: contract and inventory `sha256` must equal the files' actual digests; `preflight.sha256` must equal `docs/evidence/phase18-preflight.json`; `prior_diagnostic.sha256` must equal `docs/evidence/phase17-attempt-12.json` and stay diagnostic/non-qualifying.
- Enforced the EVID-01 identity and control rules: `candidate_invocations == 2`, `invocation_count_scope == "recorded-run"`, `invocation.invocation_count == 1`, the exact `--real-run-v1`/`--qualifying-long-form` selectors and bound 3125000, the eight classes once each with no pass, the 29/0/0 before and after sweeps, the 13-name sanitizer with detection, the regression-only hosted lane, and the four Phase 18 requirements.
- Added a `--selftest` with 36 cases: one clean control (no findings) and one seeded case per rule, including `candidate_invocations 1`, an omitted `preflight`, and a `preflight.sha256` that disagrees with the preserved file.
- Registered `repo.phase18-receipt` in `runner/CMakeLists.txt` (`runner;phase18`, TIMEOUT 20, COST 0.05, `PYTHONDONTWRITEBYTECODE=1`) and added `PHASE18_TESTS` to `scripts/check-test-inventory.sh`; `ctest -N` discovers it exactly once and `--preset gate` inventories 455 names.

## Task Commits

1. **Task 1: Write the strict receipt validator with seeded-defect selftest** — `b8f51ff` (feat)
2. **Task 2: Register the validator in CTest and the test inventory** — `c37ad19` (feat)

## Files Created/Modified

- `scripts/check-phase18-receipt.py` — strict receipt validator and 36-case selftest (standard library only, no jq).
- `runner/CMakeLists.txt` — additive `repo.phase18-receipt` registration at end of file; no earlier line moved.
- `scripts/check-test-inventory.sh` — additive `PHASE18_TESTS` block and one enumeration-printf argument.

## Decisions Made

- The validator defines the EVID-01 field set because no phase SPEC enumerates it; it is the binding the later receipt plans (`18-11`, `18-14`, `18-15`) read and must satisfy.
- Digests are verified against the actual preserved files rather than accepted as self-consistent strings, so a coherent forged receipt still fails.
- A seeded-defect selftest is the gate's evidence before the qualification receipt exists; a green exit alone is not a pass.
- The plan's literal CTest-count grep is two-space-sensitive; discovery was asserted with a robust `^[[:space:]]*Test[[:space:]]+#[0-9]+:` count (exactly 1) and `Total Tests: 1`.

## Deviations from Plan

### TDD RED/GREEN control (Task 1 is `tdd="true"`)

- **Found during:** Task 1. The validator and its selftest are one deliverable, so there is no separate pre-implementation test run.
- **Fix:** Captured a genuine behavioral RED by copying the script to a throwaway path and deleting only the `candidate_invocations` rule check; the `candidate-invocations-1` seeded case then reported `FAILED (rules: )` with `failures=1`. Restored the rule (the throwaway copy was deleted) and confirmed GREEN: 36 cases, 0 failures.
- **Files modified:** none in the committed tree (the probe copy was untracked and removed).
- **Verification:** RED probe `seeded candidate-invocations-1 FAILED`; GREEN `python3 -B scripts/check-phase18-receipt.py --selftest` exit 0.
- **Committed in:** `b8f51ff` (final state only).

### Plan-command discrepancy (no behavioral change)

- The Task 2 verify uses `grep -c 'Test #'`; CTest right-aligns numbers (`Test #421`), so that literal undercounts. Verified with `Total Tests: 1` and a robust anchored count (`1`), and did not change the registration shape.

## Issues Encountered

None. Configuration, the `t64-result-check` build, the CTest run, and both inventory modes passed on the first attempt; no limit was widened and no run was repeated.

## Known Stubs

None.

## Threat Flags

None — local tooling and two build-config lines; no new network, auth, guest, publication, or trust-boundary surface. T-18-15/16/17 mitigations are implemented directly: exact-key allowlists, path refusal, and a per-rule seeded selftest.

## Verification Results

- `python3 -B scripts/check-phase18-receipt.py --selftest`: 36 cases, 0 failures, exit 0 (clean control has no findings).
- RED probe: removing the `candidate_invocations` rule makes its seeded case fail for that reason.
- Usage: no mode exits 2; a missing receipt path exits 2.
- `cmake --preset gate` and `cmake --build build/gate --target t64-result-check`: exit 0.
- `ctest -N -R '^repo\.phase18-receipt$'`: exactly one test; `ctest` run: 1/1 passed, labelled `runner;phase18`, 0.05 s.
- `sh scripts/check-test-inventory.sh --preset gate`: PASS count 455; `--selftest`: 18 ctest processes, 11 removal controls, all pass.
- `sh scripts/pii-scan.sh --tree`: findings 0.
- `fixtures/phase16`, `fixtures/phase17`, and `scripts/check-claim-wording.py` are unchanged; no sealed hash was edited and v14 was not added to `RECORDS`.

## Next Phase Readiness

- The validator and its CTest name are ready for the later receipt plans; `18-11` writes `docs/evidence/phase18-qualification.json` against this exact schema, `18-14` flips `ci.cold_measurement` to measured, and `18-15` adds the audit block.
- The selftest is safe before the receipt exists, so the gate does not depend on a not-yet-written evidence file.
- No guest, emulator, hosted run, push, tag, or release was performed by this plan.

---
*Phase: 18-qualification-and-claim-boundaries*
*Completed: 2026-12-10*

## Self-Check: PASSED

- FOUND: scripts/check-phase18-receipt.py
- FOUND: .planning/phases/18-qualification-and-claim-boundaries/18-07-SUMMARY.md
- FOUND: b8f51ff
- FOUND: c37ad19
