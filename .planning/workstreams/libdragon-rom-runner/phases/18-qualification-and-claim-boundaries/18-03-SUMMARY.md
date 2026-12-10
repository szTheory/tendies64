---
phase: 18-qualification-and-claim-boundaries
plan: 03
subsystem: evidence
tags: [n64, libdragon, runner, qual-01, negative-controls, guest-bound, timeout, evidence]
requires:
  - phase: 18-qualification-and-claim-boundaries
    provides: pre-registered contract and eight-class case inventory (18-01), independent tracer review (18-02)
  - phase: 17-exact-rom-boot-and-bounded-result
    provides: production v1 supervisor lifecycle controls and the sealed expected contract
provides:
  - Supervisor-level deterministic guest-bound timeout test-child mode and lifecycle row
  - Portable eight-class control map with exact commands and observed non-pass outcomes
affects: [18-qualification-and-claim-boundaries]
actuals:
  tokens: 21800
  tasks: 2
  commits: 2
tech-stack:
  added: []
  patterns:
    - Test-child mode reuses the existing capture/digest path, so the child report and capture agree
    - A control that reaches the wrong class is recorded as a finding, never as coverage
    - Manual lifecycle matrix bound explicitly with gate_registered false
key-files:
  created:
    - docs/evidence/phase18-controls.json
  modified:
    - runner/t64_phase17_test_child.c
    - runner/tests/test_phase17_controls.py
    - runner/t64_supervisor.c
key-decisions:
  - "Add a guest-bound test-child branch that sets stop kind, guest_ticks and retirement to the test bound (64) with a first failure of kind guest-bound at the same tick and no completion, so the supervisor classifies it timeout."
  - "Bind every QUAL-01 class to a manual control with gate_registered false; the v1 lifecycle matrix is not presented as gate coverage."
  - "Map guest-failure to the valid-nonpass lifecycle row (host ok, guest fail, stop unsupported), matching the plan's required binding."
requirements-completed: [QUAL-01]
coverage:
  - id: D1
    description: "Each of the eight QUAL-01 outcome classes reaches its intended class through a named exercised control, and none yields a pass."
    requirement: QUAL-01
    verification:
      - kind: integration
        ref: "python3 -B runner/tests/test_phase17_controls.py --lifecycle-only/--admission-only; docs/evidence/phase18-controls.json cross-checked against archived outer.json"
        status: pass
    human_judgment: false
  - id: D2
    description: "A supervisor-level deterministic guest-tick timeout exists and is classified timeout, not pass; guest_ticks equals the test bound and completion is null."
    requirement: QUAL-01
    verification:
      - kind: integration
        ref: "guest-bound outer report: host ok, report_valid true, verdict timeout, stop guest-bound, limits qualifying false"
        status: pass
    human_judgment: false
  - id: D3
    description: "The manual lifecycle matrix is bound as manual evidence with gate_registered false and exact commands, not claimed as gate coverage."
    requirement: QUAL-01
    verification:
      - kind: repo/doc
        ref: "control-map schema assertions plus sh scripts/pii-scan.sh --tree"
        status: pass
    human_judgment: false
duration: ~18min
completed: 2026-12-10
status: complete
plan_head_before: 2a4a9bf28909a665dc39982bab58e6959d523782
plan_head_after: edb656ed6189f611b0c9576d6fc571530cc8f314
commits: 2
---

# Phase 18 Plan 03: Negative controls and claim boundaries Summary

**Every QUAL-01 outcome class now reaches its intended class through a named exercised control and none yields a pass, including a new supervisor-level deterministic guest-bound timeout classified timeout.**

## Performance

- **Duration:** ~18 min (including a ~7 min wait for host load to fall below 8)
- **Started:** 2026-12-10T21:18:45Z
- **Completed:** 2026-12-10T21:23:07Z
- **Tasks:** 2
- **Files modified/created:** 4

## Accomplishments

- Added a `guest-bound` test-child mode that sets `stop_kind=guest-bound`, `guest_ticks` and `retired` to the test bound (64), a `guest-bound` first failure at tick 64, and no completion. The supervisor classifies it `timeout`; the outer report is `host ok`, `report_valid true`, `limits.qualifying false`, `completion null`.
- Extended the v1 lifecycle matrix with the `guest-bound` row and explicit assertions on the outer verdict (`timeout`), stop kind (`guest-bound`), `guest_ticks` equal to the bound, no completion, and not pass.
- Ran the full lifecycle and admission matrices, archiving every outer report under `build/phase17/local/evidence/phase18/`.
- Wrote `docs/evidence/phase18-controls.json`: schema `t64.phase18-controls`, `schema_version 1`, the exact script argv for both suites, `gate_registered false`, and exactly one record per required class with observed host status, guest verdict, stop kind, `pass_eligible false`, and the archived output path relative to `build/`.
- Cross-checked each control record against its archived `outer.json`; all seven lifecycle/admission records match their recorded observations, and all eight inventory classes appear exactly once.
- Confirmed the canonical `build/phase16/empty.input.json` (54 bytes, sha `6d5593…`) and built the plain local supervisor/checker the admission harness reads.

## Eight-class map result

| Class | Control | Observed host | Observed verdict | Stop kind |
|-------|---------|---------------|------------------|-----------|
| guest-failure | v1-lifecycle:valid-nonpass | ok | fail | unsupported |
| wrong-output | v1-lifecycle:output-mismatch | invalid-report | not-observed | none |
| missing-output-or-completion | v1-lifecycle:valid-nonpass-no-completion | ok | fail | unsupported |
| deterministic-guest-tick-timeout | v1-lifecycle:guest-bound | ok | timeout | guest-bound |
| admission-or-execution-refusal | v1-admission:refusals (13 cases) | refused | not-observed | refused |
| output-overflow | v1-lifecycle:output-overflow | output-overflow | fail | output-overflow |
| malformed-report | v1-lifecycle:malformed-truncated-oversized | invalid-report | not-observed | none |
| process-or-wall-time-harness-failure | v1-lifecycle:nonzero-signal-wall | child-exit | fail | unsupported |

No class yields a pass. The `signal-exit` and `wall-timeout` sub-cases are `not-observed` with `child-exit`/`wall-timeout` host status and `none` stop, as recorded in the map.

## Task Commits

1. **Task 1: Add a supervisor-level deterministic guest-bound test-child mode** — `55d59c8` (feat)
2. **Task 2: Bind the eight classes to exact commands and observed outcomes** — `edb656e` (docs)

## Files Created/Modified

- `runner/t64_phase17_test_child.c` — new `guest-bound` branch.
- `runner/tests/test_phase17_controls.py` — `guest-bound` matrix row and assertions.
- `runner/t64_supervisor.c` — unconditional `t64_real_run_v1.h` include (deviation fix).
- `docs/evidence/phase18-controls.json` — portable eight-class control map.

## Decisions Made

- The guest-bound child reuses the existing capture/digest path rather than a synthetic capture, so the child report and capture agree and the supervisor's report binding stays honest.
- The control map records the observed class for each case, not merely a green script; a row that missed its class would be a finding, not coverage.
- `gate_registered: false` is stated at the top level and per record; the manual lifecycle matrix is not described as gate coverage.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking issue] Native supervisor failed to build on the long-form bound**

- **Found during:** Task 1, building the required authored noncandidate native lane (`build/phase17/native`).
- **Issue:** `runner/t64_supervisor.c` referenced `T64_REAL_RUN_V1_GUEST_TICKS_LONGFORM` in the per-row cap check outside the `T64_ENABLE_PHASE17_LOCAL` include guard. The phase-17 local lane builds, but the plain native `t64-supervisor`/`t64-supervisor-test` targets do not, so the lane Task 1 requires could not build. The reference was introduced by 18-01 (`4d87091`) and had not been exercised by a plain native build.
- **Fix:** Included `t64_real_run_v1.h` unconditionally in `t64_supervisor.c` (the header has only `<stdbool.h>`, `<stddef.h>`, `<stdint.h>` dependencies). The native lane now compiles with `-DT64_WERROR=ON`.
- **Files modified:** `runner/t64_supervisor.c`
- **Verification:** `cmake --build build/phase17/native --target test_real_runner t64-runner-real t64-result-check t64-supervisor t64-supervisor-test` succeeds; the lifecycle and admission suites pass.
- **Committed in:** `55d59c8`

## Issues Encountered

- Host 1-minute load was above 8 (9.4–12.3) on entry. Per the plan constraint, no native build or run started until it fell to 6.87 (about 7 minutes of monitoring). No limit was widened and no run was repeated.

## Known Stubs

None.

## Threat Flags

None - plan-local test-only controls and one evidence JSON; no new network, auth, or trust-boundary surface.

## Verification Results

- Task 1 exact verify: local lane configure/build (`t64-supervisor-phase17-test`, `t64-result-check-phase17-test`, `t64-phase17-test-child`) and native lane build (`test_real_runner`, `t64-runner-real`, `t64-result-check`, `t64-supervisor`, `t64-supervisor-test`) with `-DT64_WERROR=ON` all succeed; `--lifecycle-only` passes.
- Observed lifecycle rows: `guest-bound` ok/timeout/guest-bound with `guest_ticks` 64 == bound; the existing eight rows keep their classes; none yields pass.
- Task 2 exact verify: `build/phase16/empty.input.json` is 54 bytes with sha `6d5593…`; plain supervisor/checker build; `--admission-only` passes with all 13 cases refused; schema assertions pass (8 classes, exact inventory set, all `pass_eligible false`, no `pass`, `gate_registered false`); `pii-scan --tree` findings 0.
- Control map cross-check: every record's archived `outer.json` matches its recorded host/verdict/stop.

## Next Phase Readiness

- All eight QUAL-01 classes are exercised and mapped; the supervisor-level guest-tick timeout control now exists.
- The manual lifecycle/admission suites remain unregistered; any claim of gate coverage for them is explicitly disallowed by the control map.
- The 18-01 native-lane build regression is fixed; later Phase 18 plans that build the plain native lane no longer hit it.
- No guest, emulator, hosted run, push, tag, or release was performed by this plan.

---
*Phase: 18-qualification-and-claim-boundaries*
*Completed: 2026-12-10*

## Self-Check: PASSED

- FOUND: docs/evidence/phase18-controls.json
- FOUND: .planning/phases/18-qualification-and-claim-boundaries/18-03-SUMMARY.md
- FOUND: 55d59c8
- FOUND: edb656e
- FOUND: d2d0d1b
