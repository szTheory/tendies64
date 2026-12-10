---
phase: "17"
slug: "exact-rom-boot-and-bounded-result"
status: draft
nyquist_compliant: false
wave_0_complete: false
created: "2026-12-05"
---

# Phase 17 — Validation Strategy

> Validation contract for the exact-ROM profile, guest loader, and separated run result.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | CTest with the project's native C test executables |
| **Config file** | `CMakeLists.txt` |
| **Quick run command** | `ctest --test-dir build/phase17/native --no-tests=error -R '^(unit\.core\.phase17-admission|unit\.core\.boot-entry|runner\.result-v2|runner\.real-run-v1)$' --output-on-failure` after Plans 01 and 04 register their targets |
| **Full suite command** | Use the default build and the candidate-free targeted commands in the plans. The opt-in build's single reviewed candidate invocation belongs to Plan 08. |
| **Estimated runtime** | Measure during execution before assigning enclosing timeouts; do not infer sanitizer or hosted limits from native timing. |

---

## Sampling Rate

- **After every task commit:** Run the smallest touched unit or control test after cheap identity/setup checks.
- **After every implementation/review wave:** Run the relevant local CTest slice and the required scratch-clone review; retain review evidence.
- **Before the exact candidate retry:** Verify the source, profile, boot, rights, expected-result and independent-review identities, then perform exactly one bounded local supervised retry. Do not include the candidate in ordinary test loops or hosted guest execution.
- **Before `$gsd-verify-work`:** Run the full required local phase suite and applicable local CI preflights.
- **Max feedback latency:** Keep per-task test commands to the smallest touched targets; measure commands and enclosing timeouts before running bounded or sanitizer checks.

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 17-01-01/02 | 01 | 1 | BOOT-05, RUN-08, CORE-08 | T-17-01/02 | New exact profile refuses bad data without touching state, uses a bounded prepared entry and preserves the existing boot path. | API and unit | `unit.core.phase17-admission`, `unit.core.boot-entry`, `unit.core.profile.v27-predicate-matrix` | Existing tests and new case in 01 | ⬜ pending |
| 17-02-01/02 | 02 | 2 | BOOT-05, RUN-08, CORE-08 | T-17-03 | Independent core review covers the exact source tree. | Review gate | Plan 02 checks `phase17-review-wave-1.json` | Receipt in 02 | ⬜ pending |
| 17-03-01/02 | 03 | 3 | BOOT-05, RUN-08, CORE-08 | T-17-04/05 | The reviewed fixed records produce only the exact local row. | Generator controls | `python3 -B scripts/tests/test_phase17_fixture.py` and generator `--check` | Controls in 03 | ⬜ pending |
| 17-04-01/02 | 04 | 3 | RUN-09 | T-17-06/07 | The strict parser distinguishes guest and host status, and preserves version 2. | Parser controls | `runner.real-run-v1`, `runner.result-v2` | v2 exists, v1 in 04 | ⬜ pending |
| 17-05-01/02 | 05 | 4 | BOOT-05, RUN-08, RUN-09, CORE-08 | T-17-08 | Independent binding and protocol review covers verified source, inputs and verdict rules. | Review gate | Plan 05 checks `phase17-review-wave-3.json` | Receipt in 05 | ⬜ pending |
| 17-06-01/02/03 | 06 | 5 | BOOT-05, RUN-08, RUN-09, CORE-08 | T-17-09/10/11 | The production route separates prelaunch refusal, verified guest events, and child/report failures. | Launcher and result controls | `python3 -B runner/tests/test_phase17_controls.py` and named CTest regressions in 06 | Existing v2, controls in 06 | ⬜ pending |
| 17-07-01/02 | 07 | 6 | BOOT-05, RUN-08, RUN-09, CORE-08 | T-17-12 | The actual executable trio and data are independently reviewed before use. | Review gate | Plan 07 checks `phase17-review-wave-5.json` and actual executable hashes | Receipt in 07 | ⬜ pending |
| 17-08-01/02 | 08 | 7 | BOOT-05, RUN-08, RUN-09, CORE-08 | T-17-13/14 | One exact reviewed attempt records the earliest supported outcome with independent limits. | Direct API with no advance, then one supervised attempt | Plan 08 checks `phase17-attempt.json` and `phase17-run-status.md` | Receipts in 08 | ⬜ pending |
| 17-09-01/02 | 09 | 8 | BOOT-05, RUN-08, RUN-09, CORE-08 | T-17-15/16 | The exact attempt and unchanged old descriptor/state identities are verified independently. | All-roster comparison and review gate | Plan 09 checks `phase17-prior-sweep.json` and `phase17-review-wave-7.json` | Receipts in 09 | ⬜ pending |

Count existing CTest selectors at planning time. Check counts again after configuring the new test registrations. The task commands and observable failure directions are defined in the corresponding plans.

---

## Wave 0 Requirements

- [ ] Add mutation tests for the fixed-input manifest/binding generator and generated local fixture row.
- [ ] Add direct core refusal tests that compare machine state before and after failed candidate admission.
- [ ] Add strict `t64.real-run` v1 parser/producer controls while preserving the existing v2 test contract.
- [ ] Keep candidate-enabled local integration wiring out of hosted guest execution.
- No new test framework or dependency is required.

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Independent pre-use review before the sole candidate retry | BOOT-05, CORE-08 | Review is an independent evidence gate tied to exact source/profile/boot/rights/result identities. | Review the committed changed paths from a scratch clone; confirm local-only rights, exact ROM and binding hashes, measured boot ranges, profile isolation, expected transcript/completion, and no speculative CPU/OS changes. Retry only after a passing review record. |

---

## Validation Sign-Off

- [ ] All tasks have automated verification or explicit Wave 0 dependencies
- [ ] Sampling continuity: no 3 consecutive tasks without automated verification
- [ ] Wave 0 covers every new validation seam
- [ ] No watch-mode flags
- [ ] Measure feedback latency and all enclosing limits before long or sanitizer runs
- [ ] Set `nyquist_compliant: true` only after the validation gaps are filled

**Approval:** pending
