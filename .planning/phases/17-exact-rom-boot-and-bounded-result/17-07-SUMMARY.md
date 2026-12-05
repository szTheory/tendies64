---
phase: 17-exact-rom-boot-and-bounded-result
plan: "07"
subsystem: runner-supervisor
tags: [C, pre-use-review, bounded-result, local-only]

requires:
  - phase: 17-exact-rom-boot-and-bounded-result
    provides: Sealed font-free ROM binding, exact boot policy, bounded v1 result path, and candidate-free lifecycle controls.
provides:
  - Independent pre-use review receipt binding the final reviewed source tree, local inputs, rights evidence, and rebuilt production executable trio.
  - Bounded local Phase 17 v1 first-failure evidence that preserves the actual CPU_UNSUPPORTED instruction and tick.
affects: [runner, real-run-protocol, phase-17-pre-use-review]

plan_head_before: 93240e724fb3814949f4366a1c85b1cbeb784f7e
plan_head_after: 4eccda92a3acfb73d286bea6f23915d2e0df2dd7
commits: 3

actuals:
  tokens: 18859
  tasks: 2
  commits: 3

tech-stack:
  added: []
  patterns:
    - The local Phase 17 v1 report preserves a bounded first failure without changing verdict or host-status meanings.
    - A final independent receipt binds archived source review, rights-cleared local inputs, and hashes/build identities for all three production executables.

key-files:
  created:
    - docs/evidence/phase17-review-wave-5.json
  modified:
    - docs/spec/real-run-protocol.md
    - runner/CMakeLists.txt
    - runner/t64_phase17_observe.c
    - runner/t64_phase17_observe.h
    - runner/t64_phase17_test_child.c
    - runner/t64_real_run_v1.c
    - runner/t64_real_run_v1.h
    - runner/tests/test_phase17_observe.c
    - runner/tests/test_real_run_v1.c

key-decisions:
  - Keep first_failure additive and local to the unreleased Phase 17 v1 protocol; preserve existing v1 verdict/status meanings and the t64.result v1/v2 and core v2 ABI.
  - Preserve the documented historical P-PRIVATE-PATH finding without rewriting history or granting a waiver.

patterns-established:
  - CPU_UNSUPPORTED is an explicit terminal failure source; its attempted PC, opcode, and tick take precedence over the prior successful retirement.
  - A synthetic observer test can validate terminal first-failure attribution on an inert machine without loading a ROM or advancing a candidate.

requirements-completed: [BOOT-05, RUN-08, RUN-09, CORE-08]

coverage:
  - id: D1
    description: Independent review binds the exact production path, local artifact and rights pins, expected result, and executable trio.
    requirement: RUN-08
    verification:
      - kind: other
        ref: docs/evidence/phase17-review-wave-5.json
        status: pass
    human_judgment: true
    rationale: The pre-use source and rights review is an independent judgment gate; the receipt records its verdict and evidence.
  - id: D2
    description: The observer retains the terminal unsupported instruction rather than the previous successful retirement.
    requirement: RUN-09
    verification:
      - kind: unit
        ref: runner.phase17-observe
        status: pass
    human_judgment: false

duration: 72m
completed: 2026-12-05
status: complete
---

# Phase 17 Plan 07: Exact ROM Pre-Use Review Summary

**Independent pre-use review binds the exact local ROM, rights and boot pins, bounded result contract, and rebuilt supervisor, runner, and checker.**

## Performance

- **Duration:** 72m
- **Started:** 2026-12-05T14:02:27Z (Plan 06 completion and Plan 07 readiness)
- **Completed:** 2026-12-05T15:14:56Z
- **Tasks:** 2/2
- **Files modified by plan tasks:** 10

## Accomplishments

- An independent reviewer audited fresh archives from base `059881404699702ff138d84fefc3127685807f41` through reviewed source commit `b2b156f2b9c015c426d56da41b938aa6efae4f3f`; the receipt records the exact 19-path denominator and final tree.
- The receipt binds the current ignored local ROM, expected input/output and boot identities, recorded local-use rights closure, runner/core build identities, embedded source revision, and SHA-256 of the rebuilt supervisor, runner, and result checker.
- Resolved CR-01 by adding bounded `first_failure` evidence to the local v1 result and then fixing the `CPU_UNSUPPORTED` subcase to retain the terminal attempted PC, opcode, and tick. A synthetic control checks those exact values after an earlier valid retirement.
- Confirmed existing v1 verdict/status meanings and the `t64.result` v1/v2 protocol and core v2 ABI remain unchanged.

## Task Commits

1. **Task 1: Review the complete production path and repair CR-01** — `a9dc932` (fix), `b2b156f` (fix)
2. **Task 2: Seal the independent pre-use receipt** — `4eccda9` (docs)

The final summary/state/roadmap bookkeeping commit is still pending because ordinary repository staging is denied to this agent; the root session is committing shared-repository bookkeeping.

## Files Created/Modified

- [phase17-review-wave-5.json](<local-workspace>/docs/evidence/phase17-review-wave-5.json) — archived independent review, exact local input and rights pins, source/build identities, and executable hashes.
- [t64_phase17_observe.c](<local-workspace>/runner/t64_phase17_observe.c) and [test_phase17_observe.c](<local-workspace>/runner/tests/test_phase17_observe.c) — capture and assert the triggering unsupported instruction.
- [real-run-protocol.md](<local-workspace>/docs/spec/real-run-protocol.md), [t64_real_run_v1.c](<local-workspace>/runner/t64_real_run_v1.c), [t64_real_run_v1.h](<local-workspace>/runner/t64_real_run_v1.h), [t64_result_check.c](<local-workspace>/runner/t64_result_check.c), [t64_phase17_test_child.c](<local-workspace>/runner/t64_phase17_test_child.c), and related test/build files — required `first_failure` serialization and strict-reader updates.

## Verification

- Rebuilt `test_real_run_v1`, `test_phase17_observe`, `t64-supervisor`, `t64-runner-real`, and `t64-result-check` after commit `b2b156f` in `build/phase17/local`.
- `ctest --test-dir build/phase17/local -R '^runner\.(real-run-v1|phase17-observe)$' --output-on-failure` passed 2/2.
- Synthetic observer control retained the exact terminal unsupported trace tick, PC, and opcode after a prior successful retirement. It used an inert blank machine, with no candidate ROM load or machine advance.
- Both required `jq` receipt gates passed. The reviewed commit's Git tree equals the receipt tree; the sealed binding and each executable hash match the receipt.
- Rights scan passed with 0 findings; provenance scan passed with 0 errors; Phase 17 plan lint reported 0 findings. Reviewer independently confirmed ROM size, z64 magic, and SHA-256 against both Phase 16 seals and the Phase 17 binding, then checked the local-only rights ledgers.

## Findings and Disposition

**CR-01 — resolved.** The initial review found no serialized earliest observer failure. Commit `a9dc932` added the bounded local v1 field and updated all strict readers, checker, fixtures, and protocol documentation. The reviewer then found that `CPU_UNSUPPORTED` still used the last successful retirement; commit `b2b156f` captures the terminal trace's own PC/opcode/tick and adds the synthetic regression assertion. The final independent review reports PASS with no open code blockers.

**Historical `P-PRIVATE-PATH` — retained as an owner stop.** The history scan still reports the existing private-path match in commit `7cfefdd`, in the Phase 17 Plan 01 summary. The current tree scan is clean. No history rewrite or waiver was performed. This historical finding remains separate from the source-review verdict and continues to block history/hosted PII gates.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 2 - Missing critical functionality] Preserve the first observer failure in the local result.**
- **Found during:** Task 1
- **Issue:** The local v1 result had no required bounded first-failure member, despite Plan 06's earliest-failure requirement.
- **Fix:** Added canonical bounded `first_failure` data and updated strict readers, checker, fixtures, and protocol documentation, preserving the existing status/verdict fields and v2 ABI.
- **Files modified:** `docs/spec/real-run-protocol.md`, `runner/CMakeLists.txt`, `runner/t64_phase17_observe.c`, `runner/t64_phase17_observe.h`, `runner/t64_phase17_test_child.c`, `runner/t64_real_run_v1.c`, `runner/t64_real_run_v1.h`, `runner/tests/test_phase17_observe.c`, `runner/tests/test_real_run_v1.c`.
- **Verification:** Rebuilt the local targets; the two focused CTests passed; final reviewer rechecked source and binaries.
- **Committed in:** `a9dc932`.

**2. [Rule 1 - Bug] Attribute unsupported execution to its attempted instruction.**
- **Found during:** Task 1 final reviewer follow-up
- **Issue:** The `CPU_UNSUPPORTED` trace supplied PC/opcode, but the observer fallback could report the prior retirement.
- **Fix:** Capture the terminal trace's tick, PC, and opcode before finalization, and assert the values with a candidate-free synthetic control.
- **Files modified:** `runner/t64_phase17_observe.c`, `runner/tests/test_phase17_observe.c`.
- **Verification:** The final rebuilt `runner.phase17-observe` and `runner.real-run-v1` tests passed; reviewer confirmed the exact final source tree.
- **Committed in:** `b2b156f`.

**Total deviations:** 2 correctness repairs. Both remained within the approved local Phase 17 v1 protocol and observer scope.

## Issues Encountered

Ordinary `git add` failed with `.git/index.lock: Operation not permitted` in this agent's sandbox. No escalation was requested. The parent committed the already-verified receipt from the root session as `4eccda9`; summary/state/roadmap bookkeeping is being handed back to that session for commit.

## User Setup Required

None.

## Next Phase Readiness

Plan 07's source review and receipt passed. Plan 08 remains unstarted, and its own exact plan and gate govern any candidate attempt. The historical `P-PRIVATE-PATH` owner stop remains recorded.

---
*Phase: 17-exact-rom-boot-and-bounded-result*
*Completed: 2026-12-05*

## Self-Check: PASSED

- This summary exists at the planned phase path.
- Commits `a9dc932`, `b2b156f`, and `4eccda9` are ancestors of the current head.
- The committed receipt matches its reviewed tree, sealed run binding, and rebuilt executable hashes.
