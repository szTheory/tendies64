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
| **Quick run command** | `cmake --build build/phase16/native && ctest --test-dir build/phase16/native -R 'unit.core.boot-entry|unit.core.profile|runner.result-v2|controls.real|integration.open-ipl3-hello' --output-on-failure` |
| **Full suite command** | `ctest --test-dir build/phase16/native --output-on-failure` after configuring/building the phase-local tree |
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
| 17-01-01 | 01 | 1 | BOOT-05 | T-17-01 | Fixed manifest/binding inputs emit only the exact local fixture identity; malformed or changed inputs refuse. | unit/control | `ctest --test-dir build/phase17/native -R 'runner.real-fixture|runner.real-controls' --output-on-failure` | New controls required | ⬜ pending |
| 17-01-02 | 01 | 1 | RUN-08 | T-17-02 | Exact, malformed, truncated, oversized, changed and wrong-profile inputs refuse before progress; core state remains unchanged. | unit/control | `ctest --test-dir build/phase17/native -R 'unit.core.boot-entry|runner.real-controls' --output-on-failure` | Existing seams; cases required | ⬜ pending |
| 17-02-01 | 02 | 2 | RUN-09 | T-17-03 | The strict v1 result binds expected guest output/completion to separate guest and host outcomes; v2 remains accepted unchanged. | parser/control | `ctest --test-dir build/phase17/native -R 'runner.result-v2|runner.real-run' --output-on-failure` | v2 exists; v1 required | ⬜ pending |
| 17-03-01 | 03 | 3 | CORE-08 | T-17-04 | New boot behavior is profile-local and all 29 existing identities remain stable. | unit/profile | `ctest --test-dir build/phase17/native -R 'unit.core.profile|unit.core.boot-entry' --output-on-failure` | Existing matrix; new checks required | ⬜ pending |

*The planner must confirm all CTest regexes against `ctest -N -R` before accepting the commands and add the exact task mapping after selecting plan boundaries.*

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
