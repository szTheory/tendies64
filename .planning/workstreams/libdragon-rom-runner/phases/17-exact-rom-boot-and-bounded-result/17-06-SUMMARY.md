---
phase: 17-exact-rom-boot-and-bounded-result
plan: "06"
subsystem: runner-supervisor
tags: [C, process-supervision, boot-observation, local-only]

requires:
  - phase: 17-exact-rom-boot-and-bounded-result
    provides: Sealed font-free ROM binding, boot policy, caller-sealed expected boot stages, and bounded v1 result contract.
provides:
  - Local-only production v1 runner and supervisor path with independent capture adjudication.
  - Trace-backed boot and BREAK completion observer that requires the actual fetched instruction.
  - Candidate-free production admission and noncandidate lifecycle controls with retained local evidence.
affects: [runner, real-run-protocol, phase-17-pre-use-review]

actuals:
  tokens: 35964
  tasks: 3
  commits: 3
commits: 3
plan_head_before: 059881404699702ff138d84fefc3127685807f41
plan_head_after: b8c5a476188b5353cab1183a198d41279f971f2a

tech-stack:
  added: []
  patterns:
    - Phase 17 local build option defaults off and changes the runner build identity when enabled.
    - Completion requires paired architectural exception records and a separate exact instruction fetch.
    - Test-only authored bindings and inert children exercise the production supervisor process/report path.

key-files:
  created:
    - runner/t64_phase17_test_binding.c
    - runner/t64_phase17_test_binding.h
    - runner/t64_phase17_test_child.c
  modified:
    - docs/spec/real-run-protocol.md
    - runner/CMakeLists.txt
    - runner/t64_phase17_observe.c
    - runner/t64_real.c
    - runner/t64_result_check.c
    - runner/t64_supervisor.c
    - runner/tests/test_phase17_controls.py
    - runner/tests/test_real_run_v1.c

key-decisions:
  - Keep the candidate row and its compile identity behind T64_ENABLE_PHASE17_LOCAL, which remains off in the default build.
  - Use the sealed Plan 05 expected_boot_stages values as caller expectations; observed child and outer claims cannot redefine them.
  - Keep child fault hooks and the authored synthetic noncandidate binding out of production targets.

requirements-completed: [BOOT-05, RUN-08, RUN-09, CORE-08]
coverage:
  - id: D1
    description: Local opt-in identity, exact admission, verified descriptors, and the strict v1 checker are wired into the production chain.
    requirement: RUN-08
    verification:
      - kind: build
        ref: build/phase17/local/evidence/phase17-plan06-20261205/build-checker-capture-fix.log
        status: pass
      - kind: control
        ref: build/phase17/local/evidence/phase17-plan06-20261205/controls-full-verified.log
        status: pass
    human_judgment: false
  - id: D2
    description: The observer records exact boot evidence and accepts completion only from the paired BREAK exception state plus a bus fetch of opcode 000d000d.
    requirement: BOOT-05
    verification:
      - kind: build
        ref: build/phase17/local/evidence/phase17-plan06-20261205/build-checker-capture-fix.log
        status: pass
      - kind: unit
        ref: build/phase17/native/runner/CTestTestfile.cmake#runner.real-run-v1
        status: pass
    human_judgment: false
  - id: D3
    description: The v1 supervisor preserves nonpass outcomes and refuses pass when reports, output, process status, or wall limits fail.
    requirement: RUN-09
    verification:
      - kind: control
        ref: build/phase17/local/evidence/phase17-plan06/phase17-v1-authored-noncandidate-lifecycle/run-1796478528380301000
        status: pass
      - kind: junit
        ref: build/phase17/local/evidence/phase17-plan06-20261205/ctest-four-post-checker-fix.xml
        status: pass
    human_judgment: false
  - id: D4
    description: The default build remains feature-off and the named legacy/protocol regression selection contains exactly four passing tests.
    requirement: CORE-08
    verification:
      - kind: build
        ref: build/phase17/local/evidence/phase17-plan06-20261205/build-native-regressions.log
        status: pass
      - kind: ctest
        ref: build/phase17/local/evidence/phase17-plan06-20261205/ctest-four-post-checker-fix.log
        status: pass
    human_judgment: false

duration: 141min
started: 2026-12-05T11:36:02Z
completed: 2026-12-05T13:57:21Z
status: complete
---

# Phase 17 Plan 06: Production Runner and Supervisor Integration Summary

**The local v1 runner now binds boot evidence to the sealed expectation contract, and candidate-free controls exercise the production supervisor lifecycle without advancing a guest.**

## Accomplishments

- Added a local-only Phase 17 v1 production route. `T64_ENABLE_PHASE17_LOCAL` defaults to `OFF`; the explicit local build carries a distinct build identity and fixed generated input row. The default fixture table and v2 behavior remain available.
- Wired the production supervisor to verified ROM/input descriptors, bounded child reports, independent capture hashing, process-group reaping, a 30,000 ms wall deadline, a 600,000 guest-tick cap, and strict atomic outer results. The strict result-check command independently validates reports and captured bytes.
- Connected the observer to the Plan 05 caller-sealed `expected_boot_stages` contract. Its stage 2 DMA expectation preserves the exact source, destination, and `0x488` length, including TOC0's eight bytes and the 4 MiB RDRAM boundary; the other stage entries and decoded ELF digest remain pinned by the sealed binding and reviewed boot evidence.
- Bound completion to the authored `break 13` instruction at the exact EPC. The protocol now documents that the operand maps to fetched word `000d000d`, while MIPS `ExcCode` is 9 (`Cause.ExcCode` bits `0x24`) with BD clear. The observer requires the paired exception and exception-state records and separately fetches the exact instruction from memory. A binding claim or CPU completion event alone cannot produce pass.
- Added test-only authored noncandidate binding and inert child targets. They exercise the same production process/report path, while keeping synthetic metadata and hooks out of production binaries.
- Fixed the real-run-v1 mutation control to mutate the current fetched completion word `000d000d`.

## Verification

- Strict opt-in build passed:
  `cmake --build build/phase17/local --target t64-runner-real t64-supervisor t64-result-check t64-supervisor-phase17-test t64-result-check-phase17-test t64-phase17-test-child`
- Strict default feature-off build passed:
  `cmake --build build/phase17/native --target t64-runner-real t64-supervisor t64-result-check test_real_controls test_real_runner test_result_v2 test_real_run_v1`
- The full `python3 -B runner/tests/test_phase17_controls.py` control run passed. It covered 13 prelaunch admission refusals, the existing authored v2 lifecycle driver (23 passing TAP assertions), and nine v1 lifecycle modes using only the authored noncandidate `hello-openipl3` binding. The v1 cases covered a valid nonpass with one guest tick out of 64 and no completion, malformed/truncated/oversized child reports, output mismatch and overflow, nonzero and signal exits, and the fixed 30-second timeout. The timeout case recorded SIGKILL and verified the child PID no longer existed after reap. The archived run contains no remaining worksets.
- The output-mismatch control confirms the rejected child digest cannot pass, while the outer record still carries the independently computed hash of the 21-byte capture. The checker skips the rejected child sidecar when `report_valid=false` but continues to require and validate capture bytes and the nonpass outer status.
- The exact CTest selection was counted before execution and contained four tests: `controls.real.identity-mismatch`, `integration.open-ipl3-hello`, `runner.result-v2`, and `runner.real-run-v1`. All four passed. `integration.open-ipl3-hello` uses its existing authored noncandidate fixture.
- Current-tree checks passed: plan lint (zero findings), PII scan (zero findings), rights tree scan (zero findings), provenance scan (57 copied-looking entries, zero errors), and `git diff --check`.

### Retained Evidence

All evidence is in the ignored local build tree:

- Full controls log: `build/phase17/local/evidence/phase17-plan06-20261205/controls-full-verified.log` (SHA-256 `337f19aaeeceee304708b941d863d53fbe93ef2b36c1ea1a82defe2f4793fa53`).
- Nine-mode v1 lifecycle archive: `build/phase17/local/evidence/phase17-plan06/phase17-v1-authored-noncandidate-lifecycle/run-1796478528380301000/`.
- Four-test JUnit: `build/phase17/local/evidence/phase17-plan06-20261205/ctest-four-post-checker-fix.xml` (SHA-256 `d11a9533380693c6a39d159f21afedd5216c5526603791569d3befbf427fb0de`). The copied `LastTest.log` is `ctest-LastTest-post-checker-fix.log` (SHA-256 `a813e939ff0f4270e9e4da2f4fb5a3c60df60f512211450c0c29305c47b0a9d1`).
- Feature-on and default build logs: `build-checker-capture-fix.log` and `build-native-regressions.log` in the dated evidence directory.
- Current preflight: `preflight-closeout.log`. It completed cheap guards and current-tree checks, then stopped at the known historical `P-PRIVATE-PATH` match in commit `7cfefdd`. The current-tree PII scan is clean. No history rewrite was performed.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Keep capture verification independent when a child report is rejected**
- **Found during:** Task 3 lifecycle controls.
- **Issue:** The strict CLI tried to load and parse a child sidecar even when the outer supervisor correctly marked it invalid, which prevented validating a nonpass record with a real captured-output digest.
- **Fix:** Read the outer `host.report_valid` flag first. For rejected child reports, omit the child bytes from child parsing while still requiring the capture and independently validating its length/hash and outer status. The mismatch control verifies this path.
- **Files modified:** `runner/t64_result_check.c`, `runner/tests/test_phase17_controls.py`.
- **Commit:** `40565e5`.

**2. [Rule 3 - Blocking regression] Update the completion-opcode mutation fixture**
- **Found during:** Task 3 named regressions.
- **Issue:** The v1 mutation test still used the prior BREAK word and no longer altered the fetched completion instruction.
- **Fix:** Mutate the current `000d000d` word to `000d000c` and rerun the exact four-test selection.
- **Files modified:** `runner/tests/test_real_run_v1.c`.
- **Commit:** `b8c5a47`.

## Candidate and Guest Boundary

No Phase 17 candidate runner or supervisor route, candidate guest, or candidate machine-advance path was executed. Candidate-free admission controls used inert siblings; v1 lifecycle controls used the test-only authored noncandidate binding and inert child. The named `integration.open-ipl3-hello` regression ran only its existing authored fixture, as authorized. The separately gated candidate attempt remains assigned to Plan 08.

No public CI, push, release, network acquisition, or history rewrite was performed. The timeout case verified the test child was reaped, the lifecycle driver removed its temporary worksets, and all task command sessions completed. The sandbox does not permit global process listing, so `ps`/`pgrep` could not be used as an independent system-wide check.

## Commits

- `0eff4da` — wire local exact admission and v1 checker.
- `40565e5` — connect bounded v1 runner and supervisor.
- `b8c5a47` — exercise candidate-free v1 lifecycle.

## Self-Check: PASSED

- This summary file exists at the planned phase path.
- All three plan commits are ancestors of the recorded implementation tip `b8c5a476188b5353cab1183a198d41279f971f2a`.
- The exact four-test CTest batch and complete candidate-free control matrix passed; the historical preflight finding is documented above.

---
*Phase: 17-exact-rom-boot-and-bounded-result*
*Completed: 2026-12-05*
