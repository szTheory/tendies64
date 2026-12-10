---
phase: 17-exact-rom-boot-and-bounded-result
plan: "22"
subsystem: runner-diagnostics
tags: [phase17, real-run-v1, observer, core-stop, trace-dump, tdd]

# Dependency graph
requires:
  - phase: 17-exact-rom-boot-and-bounded-result
    provides: the sealed Phase 17 pins, the strict v1 child-report library, and the observer stop-kind mapping from plans 17-18..17-20
provides:
  - additive allowed-but-optional core_stop object on the v1 child/supervisor guest observation
  - distinct observer-error stop kind that separates observer validation failure from a core stop
  - relocated decompress-call recognition at 0x803fff14 derived from the sealed pins
  - core stop detail capture at finalize plus a bounded 1024-record rolling trace dump in the ignored workset
affects: [17-exact-rom-boot-and-bounded-result, phase-18-gated]

actuals:
  tokens: 12449
  tasks: 3
  commits: 3
  plan_head_before: "c35c7d8044dae4e755d262cd0692a87e845f6d2f"
  plan_head_after: "c6f81ffbe014a7d2e30593c13333cc863b5f2b19"

tech-stack:
  added: []
  patterns:
    - "Allowed-but-optional wire extension: add a nullable/omittable key without shifting existing wire names or key sets"
    - "Observer failure vs core fact separation: map observer->invalid to its own stop kind, record the machine stop independently"
    - "Derived addressed pin: compute a relocated run PC from existing sealed pins rather than a second literal"
    - "Bounded rolling trace ring: fixed 1024-record ring, best-effort dump to an ignored workset, never unbounded"

key-files:
  created: []
  modified:
    - runner/t64_real_run_v1.h
    - runner/t64_real_run_v1.c
    - runner/t64_phase17_observe.h
    - runner/t64_phase17_observe.c
    - runner/t64_real.c
    - runner/t64_supervisor.c
    - runner/tests/test_real_run_v1.c
    - runner/tests/test_phase17_observe.c
    - docs/spec/real-run-protocol.md

key-decisions:
  - "core_stop is recorded from t64_machine_cpu_stop_detail and the stop reason/tick; the UINT32_MAX sentinel leaves it absent so the reason-name table is never indexed out of range"
  - "observer-error is emitted only for observer->invalid; a genuine core stop keeps its guest-bound/unsupported/break mapping"
  - "the relocated decompress-call run PC 0x803fff14 is derived from the existing pins (stage2-entry 0x803ffb78 plus the 0x10001150->0xb00014ec link delta)"
  - "requirements-completed is empty: this diagnostic instrumentation deliberately marks no requirement complete; BOOT-05 stays blocked and Phase 18 stays gated"

patterns-established:
  - "Additive diagnostics ride allowed-but-optional keys so preserved envelopes keep parsing"
  - "RED-first controls pin the wire rejection of an unknown key/stop name before the library accepts it"

requirements-completed: []

coverage:
  - id: D1
    description: "The v1 child/supervisor report round-trips an allowed-but-optional core_stop object, rejects malformed ones, and parses an absent/null form"
    verification:
      - kind: unit
        ref: "runner/tests/test_real_run_v1.c#parses an additive core_stop object"
        status: pass
      - kind: unit
        ref: "runner/tests/test_real_run_v1.c#rejects a core_stop with an unknown key"
        status: pass
    human_judgment: false
  - id: D2
    description: "observer-error is a distinct stop kind, requires first_failure, and is never pass-eligible; the legacy three-key dma envelope stays green"
    verification:
      - kind: unit
        ref: "runner/tests/test_real_run_v1.c#parses a distinct observer-error stop kind"
        status: pass
      - kind: unit
        ref: "runner/tests/test_real_run_v1.c#accepts a legacy dma object with only the three original keys"
        status: pass
    human_judgment: false
  - id: D3
    description: "The observer recognizes the decompress call at its relocated PC (0x803fff14), not the bare cart link address, and relabels the stage3-entry failure observer-invariant"
    verification:
      - kind: unit
        ref: "runner/tests/test_phase17_observe.c#recognizes the decompress call at its relocated PC"
        status: pass
      - kind: unit
        ref: "runner/tests/test_phase17_observe.c#relabels the stage3-entry failure as observer-invariant and observer-error"
        status: pass
    human_judgment: false
  - id: D4
    description: "finish records core_stop for a real stop, leaves it absent on the sentinel, and the runner captures stop detail and dumps a bounded trace ring"
    verification:
      - kind: unit
        ref: "runner/tests/test_phase17_observe.c#records core_stop for a real cpu-unsupported stop"
        status: pass
      - kind: unit
        ref: "build/phase17/local/runner/t64-runner-real + t64-supervisor build against the new finish signature"
        status: pass
      - kind: other
        ref: "git diff f2a1d8c..HEAD -- core/ (empty)"
        status: pass
    human_judgment: false

duration: 15 min
completed: 2026-12-09
status: complete
---

# Phase 17 Plan 22: Record the core's terminal stop and separate observer failure from core stop Summary

**The phase17 diagnostic path now records the machine's authoritative terminal stop in an additive `core_stop` object, maps observer validation failure to a new `observer-error` stop kind, and recognizes the decompress call at its relocated run PC 0x803fff14 without touching `core/`.**

## Performance

- **Duration:** 15 min
- **Started:** 2026-12-09T21:20:00Z (approx.)
- **Completed:** 2026-12-09T21:24:22Z
- **Tasks:** 3
- **Files modified:** 9

## Accomplishments

- Extended the v1 child/supervisor report with an allowed-but-optional `core_stop` object (reason, tick, retired, nullable pc/opcode) and a `core_stop_reason_names[]` table; the legacy three-key dma envelope and all 78 pre-existing checks stay green.
- Appended the `observer-error` stop kind (last, so wire names do not shift) and made it require a present `first_failure`; the pass predicate still requires `break`, so `observer-error` is never pass-eligible.
- Derived the relocated decompress-call PC from the existing pins and pointed `saw_decompress_call` at it; the sealed 0xb00014ec milestone pin and the 786caf5e… decoded-ELF digest gate are unchanged.
- Relabelled the stage3-entry validation failure to `observer_invariant` and separated the two facts in `finish`: observer-invalid → `observer-error`, a real stop → `guest-bound`/`unsupported`, both carrying `core_stop`.
- Wired `t64_machine_cpu_stop_detail` + `stop.reason`/`tick` into both finish call sites, and added a bounded 1024-record rolling trace ring dumped to the `T64_REAL_TRACE_DUMP` workset (mode 0600, O_NOFOLLOW, cleaned unless kept).

## Task Commits

Each task was committed atomically:

1. **Task 1: add additive core_stop and observer-error to v1 protocol** - `476e8ce` (feat)
2. **Task 2: recognize relocated decompress call, separate observer error from core stop** - `e8e4e81` (fix)
3. **Task 3: capture core stop detail and bounded trace dump in phase17 run path** - `c6f81ff` (feat)

**Plan metadata:** pending (docs: complete plan)

_Note: TDD tasks: baseline was green (78 + 21 checks) before edits; the new controls fail against the pre-change library by construction because the wire `core_stop` key and `observer-error` stop name are rejected as unknown, then pass after implementation._

## Files Created/Modified

- `runner/t64_real_run_v1.h` - `t64_real_run_v1_core_stop`, `has_core_stop`, appended `T64_REAL_RUN_V1_STOP_OBSERVER_ERROR`
- `runner/t64_real_run_v1.c` - core_stop parse/write/validate, observer-error name, allowed/required key split, valid-model invariants, child/outer core_stop equality
- `runner/t64_phase17_observe.h` - extended finish signature (stop reason/tick/detail)
- `runner/t64_phase17_observe.c` - derived relocated PC, observer-invariant relabel, `record_core_stop`, stop-kind separation
- `runner/t64_real.c` - stop-detail capture, new finish call args, rolling trace ring + workset dump
- `runner/t64_supervisor.c` - workset `trace` path, `T64_REAL_TRACE_DUMP` env before fork, cleanup unlink
- `runner/tests/test_real_run_v1.c` - Tests A-D (core_stop round-trip/reject, observer-error distinctness)
- `runner/tests/test_phase17_observe.c` - `finish_failure_stop` helper, Cases F/G/H, line-172 assertion updated to observer-error
- `docs/spec/real-run-protocol.md` - core_stop object, observer-error semantics, optional-key rules

## Decisions Made

- `core_stop` absent on the UINT32_MAX sentinel, so the writer never indexes the reason-name table out of range.
- `observer-error` only for `observer->invalid`; real core stops keep their mapping. This is a separation, not a relabel.
- Relocated PC derived from pins; no second hardcoded literal.
- No requirement marked complete: BOOT-05 stays blocked, Phase 18 stays gated.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

- `state advance-plan` declined because 17-21 (superseded) and 17-23 (future) have no SUMMARY yet; STATE was left otherwise updated (progress/metrics/session/decisions). This is expected for a gap-closure plan executed ahead of phase completion.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- The diagnostic instrumentation is ready for attempt-09 (plan 17-23), which owns the run and the evidence receipt.
- `test_phase17_observe` (27 checks) and `test_real_run_v1` (91 checks) are green; `t64-runner-real`/`t64-supervisor` build; `python3 -B scripts/tests/test_phase16_contract.py` passes; `git diff f2a1d8c..HEAD -- core/` is empty.

---

*Phase: 17-exact-rom-boot-and-bounded-result*
*Completed: 2026-12-09*

## Self-Check: PASSED

- All key files exist on disk.
- Task commits 476e8ce, e8e4e81, c6f81ff are ancestors of HEAD.
- `test_phase17_observe` (27 checks) and `test_real_run_v1` (91 checks) green; `test_phase16_contract.py` OK; `git diff f2a1d8c..HEAD -- core/` empty.
