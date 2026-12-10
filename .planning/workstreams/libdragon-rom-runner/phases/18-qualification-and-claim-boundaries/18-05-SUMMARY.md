---
phase: 18-qualification-and-claim-boundaries
plan: 05
subsystem: evidence
tags: [n64, sanitizer, asan, ubsan, qual-02, changed-path, detection-control, evidence]
requires:
  - phase: 18-qualification-and-claim-boundaries
    provides: long-form contract and pre-registered inventory (18-01), negative controls (18-03), before sweep (18-04)
  - phase: 17-exact-rom-boot-and-bounded-result
    provides: Phase 17 observer and the phase17-local build option
provides:
  - asan-phase18 configure preset with T64_ENABLE_PHASE17_LOCAL on
  - Green 13-name changed-path ASan/UBSan subset with a proven detection control
  - Portable measured-cost sanitizer evidence record
affects: [18-qualification-and-claim-boundaries]
actuals:
  tokens: 8400
  tasks: 2
  commits: 2
tech-stack:
  added: []
  patterns:
    - Sanitize a separate T64_ENABLE_PHASE17_LOCAL=ON build, never the default gate tree
    - Pair the subset run with scripts/expect-sanitizer.sh so a clean run is not the only evidence
key-files:
  created:
    - docs/evidence/phase18-sanitizer.json
  modified:
    - CMakePresets.json
    - runner/tests/test_real_run_v1.c
key-decisions:
  - "Add asan-phase18 as a new configure preset inheriting gate; leave the existing gate and asan presets unchanged and keep the lane out of the default gate."
  - "Run exactly the 13-name changed-path subset with -j4 and record measured configure, build and ctest seconds rather than the full historical lane cost."
  - "Fix the ASan-found overlap in the test-only replace_once helper by staging the replacement in a separate buffer."
requirements-completed: []
coverage:
  - id: D1
    description: "The asan-phase18 build compiles the Phase 17 observer and every executable behind the 13-name subset, and ctest discovers exactly 13 named tests including runner.phase17-observe."
    requirement: QUAL-02
    verification:
      - kind: integration
        ref: "cmake --preset asan-phase18; cache T64_ENABLE_PHASE17_LOCAL=ON; ctest -N discovers 13 names, Total Tests: 13"
        status: pass
    human_judgment: false
  - id: D2
    description: "All 13 named tests pass under ASan/UBSan with -j4, and scripts/expect-sanitizer.sh detects the seeded faulty child."
    requirement: QUAL-02
    verification:
      - kind: integration
        ref: "ctest ... -R '<13-name regex>' => 13/13 passed; sh scripts/expect-sanitizer.sh build/asan-phase18/core/sanitizer_fault => exit 0"
        status: pass
    human_judgment: false
duration: ~5min
completed: 2026-12-10
status: complete
plan_head_before: c427c18d788001b00606616dd8f632899623fc65
plan_head_after: a49bd039b935d3fe8731ce003c19b59e5d297621
commits: 2
---

# Phase 18 Plan 05: Changed-path sanitizer subset Summary

**Fresh ASan/UBSan evidence for the 13-name changed-path subset in a build that compiles the Phase 17 observer, with a proven detection control and measured subset cost.**

## Performance

- **Duration:** ~5 min
- **Started:** 2026-12-10T21:40:03Z
- **Completed:** 2026-12-10T21:44:45Z
- **Tasks:** 2
- **Files created/modified:** 3

## Accomplishments

- Added the `asan-phase18` configure preset: inherits `gate`, `binaryDir build/asan-phase18`, Debug, `T64_WERROR ON`, `T64_ENABLE_PHASE17_LOCAL ON`, ASan+UBSan with `-fno-sanitize-recover=all` and frame pointers, sanitizer link flags. The gate and asan presets are unchanged, and the lane is not a gate step.
- Configured and built the named executables behind the 13-name subset (Phase 17 observer and test-only supervisor/checker/child, `test_classify`, `test_real_controls`, `test_input`, `test_fixture_descriptor`, `test_real_runner`, `sanitizer_fault`).
- Ran the 13-name subset with `-j4`: 13/13 passed under ASan/UBSan, including `runner.phase17-observe`.
- Proved detection with `sh scripts/expect-sanitizer.sh build/asan-phase18/core/sanitizer_fault`: the seeded buffer overflow was recognized and the no-report/zero-exit controls rejected (exit 0).
- Recorded the measured cost and exact flags/names/host identity in `docs/evidence/phase18-sanitizer.json`.

## Task Commits

1. **Task 1: Add an asan-phase18 preset that enables the Phase 17 local build** - `38fe565` (feat)
2. **Task 2: Run the subset and the detection control, then record cost** - `a49bd03` (test)

## Files Created/Modified

- `CMakePresets.json` - new `asan-phase18` configure preset.
- `docs/evidence/phase18-sanitizer.json` - schema `t64.phase18-sanitizer`, version 1, measured lane/subset/detection record.
- `runner/tests/test_real_run_v1.c` - stage `replace_once` through a separate buffer (deviation fix).

## Decisions Made

- The preset is additive: `gate` and `asan` stay byte-identical, and `asan-phase18` is not registered in the workflow/gate.
- The record states the 13 names and the measured subset cost; it does not present the historical full-lane 44–45 s as this plan's cost.
- The six F-017 slow shell selftests are recorded as deliberately excluded.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] ASan found a memcpy overlap in the test-only `replace_once` helper**

- **Found during:** Task 2, first run of the 13-name subset.
- **Issue:** `runner.real-run-v1` aborted under ASan with `memcpy-param-overlap` at `runner/tests/test_real_run_v1.c:187`. The helper copied prefix/insertion/suffix directly into `destination`; when a caller replaced in place with a longer replacement, the suffix copy overlapped the insertion.
- **Fix:** Stage the replacement in a separate local buffer, then copy the completed result to the destination.
- **Files modified:** `runner/tests/test_real_run_v1.c`
- **Verification:** rebuilt `test_real_run_v1`; the full 13-name subset then passed 13/13.
- **Committed in:** `a49bd03`

### Plan-command discrepancy (no behavioral change)

- The plan's discovery assertion uses `grep -E 'Test #'`, which counts only single-space matches. CTest right-aligns test numbers, so `Test  #19` uses two spaces and the literal command reports 12 for a genuinely 13-test discovery. Verified the intent with `Total Tests: 13` and a robust count of `^  Test +#[0-9]+:` lines (13), and did not shrink the subset.

## Issues Encountered

- Host 1-minute load was 6.19 before the sanitizer run (below the 8 limit); no wait was needed and no limit was widened.

## Known Stubs

None.

## Threat Flags

None - one preset line-set, one test-only helper fix, and one evidence JSON; no new network, auth, or trust-boundary surface.

## Verification Results

- Configure: `cmake --preset asan-phase18` exit 0, 0.72 s; cache shows `T64_ENABLE_PHASE17_LOCAL:BOOL=ON`, `T64_WERROR:BOOL=ON`, `CMAKE_BUILD_TYPE=Debug`, and the sanitizer flags.
- Build: named target set exit 0, 2.90 s (plus a 0.45 s `test_real_run_v1` rebuild after the fix), `-j4`.
- Discovery: 13 names, `Total Tests: 13`, including `runner.phase17-observe`.
- Subset run: `ctest --test-dir build/asan-phase18 -j4 --no-tests=error --output-on-failure -R '<13-name regex>'` exit 0, 13/13 passed, 6.32 s.
- Detection control: `sh scripts/expect-sanitizer.sh build/asan-phase18/core/sanitizer_fault` exit 0, 0.13 s, matching AddressSanitizer report observed.
- Record assertions: `t64_enable_phase17_local` true, count 13, 13 names, `failed` 0, `detected` true.
- PII scan: `tree_files=1956 findings=0`.
- Sealed Phase 16/17 files: unchanged.

## Next Phase Readiness

- QUAL-02 sanitizer evidence is green for the changed-path subset; QUAL-02 itself is not marked complete here — the after sweep and hosted checks remain for the closeout plans.
- The lane is local-only and not a gate step; downstream plans should cite `docs/evidence/phase18-sanitizer.json`, not the full historical sanitizer lane.
- No push, tag, or release was performed.

---

*Phase: 18-qualification-and-claim-boundaries*
*Completed: 2026-12-10*

## Self-Check: PASSED

- FOUND: docs/evidence/phase18-sanitizer.json
- FOUND: .planning/phases/18-qualification-and-claim-boundaries/18-05-SUMMARY.md
- FOUND: CMakePresets.json
- FOUND: runner/tests/test_real_run_v1.c
- FOUND: 38fe565
- FOUND: a49bd03
