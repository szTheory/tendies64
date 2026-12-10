---
phase: 17-exact-rom-boot-and-bounded-result
plan: "20"
subsystem: runner-diagnostic-bound
tags: [phase17, real-run-v1, diagnostic, attempt-08, measure-then-re-pin, stage3-entry, gap-closure]
requires:
  - phase: 17 plan 19
    provides: Attempt-07 evidence that the sealed 600,000-tick bound, not a code defect, truncates the guest in the stage-2 loader
provides:
  - Additive non-pass-eligible diagnostic mode (--diagnostic) with a longer bound capped at 4,000,000
  - Diagnostic expected builder, supervisor/child/checker wiring, and spec prose
  - Portable attempt-08 receipt and status measuring the guest's real stop at the stage3-entry address 0xb0001040
  - Evidence that the qualifying tick bound is not what truncates the guest; the next gap is unsupported execution at 0xb0001040 (KSEG1)
affects: [phase17 gap closure, phase18 gate]
tech-stack:
  added: []
  patterns:
    - "Caller-config nonqualifying longer bound (never serialized) so the wire format and parser stay unchanged"
    - "A completing diagnostic is retained as fail + break + completion; pass stays reserved for the sealed qualifying contract"
    - "Measure the milestone/completion/stall facts, never a qualification; phase17_pass_claim stays false"
key-files:
  created:
    - docs/evidence/phase17-attempt-08.json
    - docs/evidence/phase17-attempt-08-status.md
  modified:
    - runner/t64_real_run_v1.h
    - runner/t64_real_run_v1.c
    - runner/t64_phase17_observe.c
    - runner/t64_phase17_observe.h
    - runner/t64_supervisor.c
    - runner/t64_real.c
    - runner/t64_result_check.c
    - runner/CMakeLists.txt
    - runner/tests/test_real_run_v1.c
    - runner/tests/test_phase17_observe.c
    - docs/spec/real-run-protocol.md
key-decisions:
  - "The owner-authorized measurement bound is 2,000,000 guest ticks with the unchanged 30,000 ms wall cap; the run is DIAGNOSTIC and qualifying=false."
  - "expected_valid accepts a longer nonqualifying bound only with allow_longer_nonqualifying_bound, caps it at 4,000,000, and rejects any qualifying longer bound; the sealed 600,000 qualifying path is unchanged."
  - "The supervisor emits verdict pass only when expected.qualifying; a completing diagnostic is retained as fail (break + completion), so the envelope is not overwritten with invalid-report."
  - "Attempt 08 measured a real early hard stop, not a bound stall: the guest reached 0xb0001040 at tick 1,114,649 and the core reported unsupported-execution (opcode 0x3c03a480); the run stopped at 1,114,655 ticks, 885,345 short of the bound."
  - "stalled is true only in the coarse no-completion sense; the receipt's no_completion object records reached_guest_bound=false and the exact stop. completion_tick is null."
  - "Re-pinning the qualifying bound alone cannot produce a completion; the next gap is executing the stage3-entry at 0xb0001040. No requirement is marked complete and Phase 18 stays gated."
requirements-completed: []
requirements-reviewed: [BOOT-05, RUN-09]
requirements-status-unchanged: "BOOT-05 remains blocked (no completion, transcript, or code-13 break); RUN-09 and CORE-08 keep their prior status; Phase 18 stays gated. This plan measures only."
coverage:
  - id: D1
    description: "The v1 contract accepts a non-pass-eligible longer diagnostic bound only with the flag, rejects longer qualifying bounds and bounds above 4,000,000, and leaves the qualifying path and legacy three-key dma control green."
    requirement: "RUN-09"
    verification:
      - kind: unit
        ref: "build/phase17/local/runner/test_real_run_v1 -> 78/78 pass (checks 71-78 are the diagnostic controls)"
        status: pass
      - kind: unit
        ref: "build/phase17/local/runner/test_phase17_observe -> 21/21 pass (checks 1-3 exercise the diagnostic expected builder)"
        status: pass
    human_judgment: false
  - id: D2
    description: "The diagnostic mode is wired end to end through the supervisor flag/binding, the child flag and expected dispatch, the checker's real-run --diagnostic BOUND form, and the spec prose, with the sealed 600000 fixture binding untouched."
    requirement: "RUN-09"
    verification:
      - kind: build
        ref: "cmake --build build/phase17/local --target t64-supervisor t64-runner-real t64-result-check (plus the phase17 test twins) -> success"
        status: pass
      - kind: integration
        ref: "python3 -B scripts/tests/test_phase16_contract.py -> 5 tests OK (asserts the 600000 binding)"
        status: pass
    human_judgment: false
  - id: D3
    description: "One diagnostic attempt-08 measures the guest's milestone ticks, completion tick (or null), retired count, and stall/stop facts honestly at a clearly-labelled non-qualifying 2,000,000-tick bound, with the standalone diagnostic recheck valid and clean scans."
    requirement: "BOOT-05"
    verification:
      - kind: integration
        ref: "build/phase17/local/runner/t64-result-check real-run --diagnostic 2000000 result.json child-report capture -> ok (exit 0)"
        status: pass
      - kind: other
        ref: "jq -e '.invocation_count==1 and .invocation.mode_selectors==[\"--real-run-v1\",\"--diagnostic\"] and .diagnostic==true and .qualifying==false and .guest_tick_cap==2000000 and .phase17_pass_claim==false and .standalone_checker.classification!=\"R-V1-INVALID\" and (.stalled==true or .completion_tick!=null)' docs/evidence/phase17-attempt-08.json"
        status: pass
    human_judgment: true
    rationale: "Classifying the measured stop (unsupported-execution at the sealed stage3-entry address, not a bound stall) and deciding it routes to further gap closure rather than a re-pin requires a human-readable judgment no single test asserts."
actuals:
  tokens: 53200
  tasks: 3
  commits: 4
  plan_head_before: "eae03ec87af50755c9d26e959a3abc09abe5eaf9"
  plan_head_after: "ddec554"
duration: 10min
completed: 2026-12-09
status: complete
---

# Phase 17 Plan 20: Add a non-qualifying diagnostic bound and measure the completion tick (attempt 08) Summary

**The diagnostic mode is in place end to end, and attempt 08 shows the sealed 600,000-tick qualifying bound is not what truncates the guest: the guest completes the ELF-load DMA, reaches the sealed `stage3-entry` address `0xb0001040` at tick 1,114,649, and the core reports `unsupported-execution` — an early hard stop 885,345 ticks short of the 2,000,000 diagnostic bound, with no transcript and no code-13 completion.**

## Performance

- **Duration:** 10 min
- **Started:** 2026-12-09T18:40:27Z
- **Completed:** 2026-12-09T18:50:12Z
- **Tasks:** 3
- **Files modified:** 13

## Accomplishments

- Extended the unreleased `t64.real-run` v1 contract with `T64_REAL_RUN_V1_GUEST_TICKS_LONG_CAP` (4,000,000) and a caller-config-only `allow_longer_nonqualifying_bound` field (not serialized; wire format unchanged). `expected_valid` accepts a longer nonqualifying bound only with the flag, rejects longer qualifying bounds and any bound above the cap, and keeps the sealed 600,000 path and the legacy three-key dma control byte-identical.
- Factored the sealed expected builder and added `t64_phase17_expected_init_diagnostic`; wired `--diagnostic` through the supervisor (flag, binding, expected dispatch, child argv, internal checker form) and the child runner, and added the checker's `real-run --diagnostic BOUND REPORT [CHILD CAPTURE]` form. Spec prose documents the additive nonqualifying longer bound.
- Fixed the supervisor break-verdict split so a completing diagnostic is retained as `fail` (break + completion) rather than rejected and overwritten by the `invalid-report` fallback. RED then GREEN captured: `test_real_run_v1` 78/78 and `test_phase17_observe` 21/21.
- Ran exactly one diagnostic attempt-08 at `--bound 2000000 --diagnostic` with the unchanged 30,000 ms wall cap and `T64_REAL_KEEP_WORKSET=1`. Measured: prepared 0, first-retire 1, stage2-dma 528973, stage2-entry 530794; the guest then loads the embedded-ELF segments (large DMA completes at 574794) and at 1,114,649 attempts `lui $v1,0xa480` at `0xb0001040`, where the core raises `unsupported-execution`. Retired 1,114,564; stopped at 1,114,655; margin to the bound 885,345; `completion_tick` null.
- Standalone `t64-result-check real-run --diagnostic 2000000` accepted the preserved workset (`ok`, exit 0; not `R-V1-INVALID`). Attempts 01-07 re-hashed unchanged; `core/` unchanged; PII/rights/provenance scans exit 0.

## Task Commits

Each task was committed atomically:

1. **Task 1: Extend the v1 contract with a non-pass-eligible diagnostic longer-bound** - `05cd2fb` (feat)
2. **Task 2: Thread the diagnostic mode through the supervisor, child, and checker, and document it** - `1476933` (feat)
3. **Task 3: Run diagnostic attempt 08 and record the completion measurement** - `09ecb55` (fix, child-argv wiring found during the run) and `ddec554` (docs, receipts)

**Plan metadata:** committed with SUMMARY/STATE/ROADMAP.

## Files Created/Modified

- `runner/t64_real_run_v1.h` / `.c` — long-cap constant, longer-bound field, and validator invariants.
- `runner/t64_phase17_observe.h` / `.c` — factored sealed builder plus `t64_phase17_expected_init_diagnostic`.
- `runner/t64_supervisor.c` — `--diagnostic` flag/binding, diagnostic expected dispatch, child argv, internal checker form, break-verdict split, refusal expected.
- `runner/t64_real.c` — `--diagnostic` child flag and diagnostic expected dispatch.
- `runner/t64_result_check.c` — factored `cmd_real_run_v1(report, child, capture, diagnostic, bound)` and the `--diagnostic BOUND` CLI form.
- `runner/tests/test_real_run_v1.c`, `runner/tests/test_phase17_observe.c`, `runner/CMakeLists.txt` — diagnostic controls and test-target build-identity defs.
- `docs/spec/real-run-protocol.md` — additive longer diagnostic bound prose.
- `docs/evidence/phase17-attempt-08.json`, `docs/evidence/phase17-attempt-08-status.md` — portable diagnostic receipt and human-readable status.

## TDD Evidence

Task 1 is `tdd="true"`. The diagnostic surface (field + builder) was added first so the tests could compile, then the tests were run against the still-old `expected_valid`: checks 72 ("accepts a longer nonqualifying diagnostic as a valid nonpass") and 74 ("rejects a qualifying expected with the longer flag") failed — the intended RED. Implementing the new `expected_valid` invariants turned the suite GREEN (78/78). The task was committed as one `feat` commit rather than separate RED/GREEN commits because the new field and builder were required for the tests to compile; both the failing and passing runs are recorded here.

## Verification

- Task 1 verify: `cmake --build ... --target test_real_run_v1 && test_real_run_v1` → 78/78; `test_phase17_observe` → 21/21.
- Task 2 verify: target build success for `test_real_run_v1 test_phase17_observe t64-supervisor t64-runner-real t64-result-check`; both test binaries green; `python3 -B scripts/tests/test_phase16_contract.py` → 5 OK, still asserting the 600000 binding.
- Task 3 verify: the exact `jq -e` predicate passes; `pii-scan`, `rights-scan`, and `check-provenance` exit 0.
- Attempt 08: host `ok`, child exit 0, `report_valid` true; verdict `fail`, stop `unsupported`; the standalone diagnostic recheck returned `ok` (exit 0).
- `git diff f2a1d8c..HEAD -- core/` empty; attempts 01-07 re-hashed unchanged.

## Decisions Made

- Diagnostic mode is additive and non-pass-eligible; the sealed qualifying bound (600,000), wall cap (30,000), fixture row cap, and sealed facts are untouched.
- The receipt records the honest early hard stop: `completion_tick` null and `stalled` true only in the coarse no-completion sense, with `no_completion.reached_guest_bound=false` and the exact stop PC/opcode/tick.
- Re-pinning the qualifying bound alone cannot produce a completion; the next gap-closure work must decide how the core should handle execution at `0xb0001040`. No requirement is marked complete.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Diagnostic flag inserted between `--real-run-v1` and its value**
- **Found during:** Task 3 (first diagnostic supervisor invocation)
- **Issue:** The child argv was built as `… --real-run-v1 --diagnostic 1`, so `--real-run-v1` consumed `--diagnostic` as its value and the child parsed a malformed pair, exiting 2 (usage) before any guest run.
- **Fix:** Emit `--real-run-v1 1` then `--diagnostic 1`. The malformed invocation's artifacts are preserved at `build/phase17/attempt-08-prelaunch-usage` and are not a candidate run.
- **Files modified:** `runner/t64_supervisor.c`
- **Commit:** `09ecb55`

### Plan-interpretation note

- **`stalled` semantics for an early hard stop.** The plan's automated check requires `stalled == true` or a `completion_tick`. Attempt 08 did not complete and did not run to the bound; it hard-stopped early with `unsupported-execution`. The receipt sets `stalled: true` in the coarse "no completion-break reached" sense and adds an explicit `no_completion` object plus `stalled_scope` text recording `reached_guest_bound=false` and the exact stop. This avoids claiming a bound stall or a completion.
- **Test placement.** Test A (the diagnostic expected builder) lives in `runner/tests/test_phase17_observe.c`, which links `t64_phase17_observe.c`; `test_real_run_v1.c` links only the v1 library and cannot call the builder. Tests B-D and the existing controls live in `runner/tests/test_real_run_v1.c` as planned.

**Total deviations:** 1 auto-fixed (Rule 1). **Impact:** The wiring bug was caught before any guest run; the fix is covered by the attempt-08 run and the green test batteries.

## Issues Encountered

- None blocking. The guest's real stop at `0xb0001040` is a genuine, honest measurement (an unsupported KSEG1 execution past decompression), not an executor failure. It is the intended evidence for the next gap-closure plan.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Phase 17 stays in progress. The diagnostic capability is in place and the measurement is recorded.
- The next gap-closure plan should investigate execution at the sealed `stage3-entry` address `0xb0001040` (KSEG1) and whether the core should support it for this profile; re-pinning the bound alone will not produce a completion.
- BOOT-05 stays blocked; RUN-09 and CORE-08 keep their prior status; Phase 18 stays gated.

---

*Phase: 17-exact-rom-boot-and-bounded-result*
*Completed: 2026-12-09*

## Self-Check: PASSED

- `docs/evidence/phase17-attempt-08.json`, `docs/evidence/phase17-attempt-08-status.md`, and this SUMMARY exist.
- Task commits `05cd2fb`, `1476933`, `09ecb55`, and `ddec554` are ancestors of HEAD.
- Attempt 08 ran once as a clearly labelled diagnostic; the standalone diagnostic recheck returned `ok` (exit 0); no requirement marked complete; `core/` untouched; Phase 18 remains gated.
