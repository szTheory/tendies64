---
phase: 17-exact-rom-boot-and-bounded-result
plan: "04"
subsystem: runner-protocol
tags: [C, canonical-json, SHA-256, CTest]

requires:
  - phase: 17-exact-rom-boot-and-bounded-result
    provides: Phase-local ROM/profile binding expectations and the shared strict JSON and SHA-256 utilities.
provides:
  - Closed bounded `t64.real-run-child` v1 and `t64.real-run` v1 contracts.
  - Parser/writer linkage from supervisor results to validated child observations and independently supplied captured bytes.
  - Hostile-input controls with the unchanged result-v2 regression.
affects: [phase-17-supervisor-integration, runner, result-protocol]

actuals:
  tokens: 24352
  tasks: 2
  commits: 1
commits: 1
plan_head_before: 3090e363eccd8fa29338e0be77b10780ca762269
plan_head_after: 0a9121a879721778b8845f3b0ff09091b1d8876a

tech-stack:
  added: []
  patterns:
    - Bounded canonical JSON parsing and writing against caller-pinned expectations.
    - Supervisor reports must match companion child observations and captured bytes before pass.

key-files:
  created:
    - docs/spec/real-run-protocol.md
    - runner/t64_real_run_v1.h
    - runner/t64_real_run_v1.c
    - runner/tests/test_real_run_v1.c
  modified:
    - runner/CMakeLists.txt

key-decisions:
  - "Keep `t64.real-run` v1 separate from the existing `t64.result` v2 contract."
  - "Require a matching child report and separately supplied capture for supervisor pass validation."
  - "A shorter guest bound is permitted only for an explicitly enabled nonqualifying control and cannot pass."

patterns-established:
  - "Pass evidence is checked against exact identities, all eight ordered boot milestones, transcript bytes, and pinned code-13 completion."
  - "Unknown progress stays null; prelaunch refusal is represented by known zero guest progress."

requirements-completed: [RUN-09]
coverage:
  - id: D1
    description: "Strict child and supervisor real-run v1 contracts reject hostile input and require independently bound pass evidence."
    requirement: RUN-09
    verification:
      - kind: unit
        ref: "runner.real-run-v1"
        status: pass
    human_judgment: false
  - id: D2
    description: "Existing result-v2 behavior remains accepted under its original parser and test."
    requirement: RUN-09
    verification:
      - kind: unit
        ref: "runner.result-v2"
        status: pass
    human_judgment: false

duration: 34min
started: 2026-12-05T10:18:33Z
completed: 2026-12-05
status: complete
---

# Phase 17 Plan 04: Bounded Run Contracts Summary

**Separate strict child and supervisor run-report contracts bind pass to the exact transcript, all boot milestones, code-13 BREAK, and successful host observations.**

## Performance

- **Duration:** 34 minutes
- **Started:** 2026-12-05T10:18:33Z
- **Completed:** 2026-12-05T10:52:33Z
- **Tasks:** 2
- **Files modified:** 5

## Accomplishments

- Added closed, canonical `t64.real-run-child` v1 and `t64.real-run` v1 schemas with an 8192-byte parse cap, exact identity binding, canonical stringified u64 counters, and discriminated milestone fields.
- Bound supervisor reports to the separately parsed child report and to captured output bytes supplied by the supervisor. Pass requires the complete ordered milestone path, no trace loss, exact transcript count and SHA-256, pinned completion PC/opcode/code, guest progress within bound, and host status `ok` with exit 0.
- Added independent positive literals, writer round trips, hostile mutations, valid timeout/refusal/overflow/child-exit controls, and kept the v2 result parser and tests unchanged.

## Task Commits

The parent committed the reviewed implementation as `0a9121a` (`feat(phase-17): add bounded run protocol v1`).

## Files Created/Modified

- `docs/spec/real-run-protocol.md` - Normative child and supervisor report schemas, pass conditions, nullability, and host-status branches.
- `runner/t64_real_run_v1.h` - Typed expected contract, child observations, host report, and public parser/writer interface.
- `runner/t64_real_run_v1.c` - Bounded canonical parser/writer, identity and status checks, child/capture linkage, and pass invariants.
- `runner/tests/test_real_run_v1.c` - Independent literals and positive/negative protocol controls.
- `runner/CMakeLists.txt` - New library, test target, and `runner.real-run-v1` registration.

## Decisions Made

- Keep the run protocol separately versioned so `t64.result` v2 retains its original schema and meanings.
- Require the supervisor's captured byte span independently of its report fields, and require the matching child report whenever the envelope says the child report was valid.
- Allow a lower positive guest bound only when the expected contract explicitly marks the control nonqualifying; such a report cannot pass.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Added the new library's public include directory**
- **Found during:** Task 1 build
- **Issue:** The new test target could not include `t64_real_run_v1.h` because the library did not export the runner include directory.
- **Fix:** Added `runner` as a public include directory on `t64_real_run_v1`.
- **Files modified:** `runner/CMakeLists.txt`
- **Verification:** Both protocol targets built successfully.

**2. [Rule 2 - Missing Critical] Bound outer pass reports to the child report and actual capture**
- **Found during:** Final contract review
- **Issue:** A report's own digest and copied milestone fields were not enough to prove that the supervisor had validated the companion child report and captured bytes.
- **Fix:** Outer read/write require the companion child report when `report_valid` is true, compare its identity/progress/milestones/stop/completion, and independently recompute the supplied capture length and SHA-256. Pass also requires the child log claim to match that capture.
- **Files modified:** `runner/t64_real_run_v1.h`, `runner/t64_real_run_v1.c`, `runner/tests/test_real_run_v1.c`, `docs/spec/real-run-protocol.md`
- **Verification:** Independent tests reject missing or mismatched child reports and capture bytes; both selected CTests pass.

**Total deviations:** 2 auto-fixed (one blocking build configuration issue, one pass-authority gap found during review).
**Impact on plan:** The changes close the planned trust boundary and keep work within the specified protocol scope.

## Verification

- `cmake --build build/phase17/native --target test_real_run_v1 test_result_v2` - passed.
- `ctest --test-dir build/phase17/native -N -R '^runner\.(real-run-v1|result-v2)$'` - selected exactly two tests.
- `runner.real-run-v1` and `runner.result-v2` were the exact two-test CTest selection; both passed.
- Plan lint - 0 findings.
- Rights tree scan - 0 findings; provenance scan - 57 copied-looking entries and 0 errors; current-tree PII scan - 0 findings; `git diff --check` passed.
- The existing result-v2 implementation and test inputs are unchanged.
- No ROM candidate, guest, runner, supervisor, or machine-advance path was invoked.

## Preflight Stop

The prescribed shared preflight completed its current-tree scan with 0 PII findings but stopped on a source-aware historical private-path match in commit `7cfefdd` (`17-01-SUMMARY.md`). No history rewrite was performed. Plan lint and the other completed preflight checks passed; current-tree rights, provenance, and PII checks are clean.

## Issues Encountered

- The new test target initially lacked the runner include directory; this was fixed in CMake and the target then built.
- The shared preflight still reports its historical commit finding, while all current-tree scans are clean. This repository history finding remains with the parent for review.

## User Setup Required

None - no external service or user configuration is required.

## Next Phase Readiness

The bounded protocol is ready for the planned supervisor integration. That integration must supply the companion child report and supervisor-captured bytes to the outer parser/writer. Candidate execution remains gated to its later planned phase.

## Self-Check: PASSED

- All five scoped source/documentation files exist.
- The exact two selected CTests passed, and the v2 regression remains unchanged.
- No task commit was expected from this delegated execution; parent review and commit remain pending.

---
*Phase: 17-exact-rom-boot-and-bounded-result*
*Completed: 2026-12-05*
