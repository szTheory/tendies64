---
phase: 17-exact-rom-boot-and-bounded-result
plan: "23"
subsystem: runner-diagnostics
tags: [phase17, real-run-v1, diagnostic, core-stop, trace-ring, pif-ram, evidence]

# Dependency graph
requires:
  - phase: 17-exact-rom-boot-and-bounded-result
    provides: the 17-22 additive core_stop, observer-error split, relocated decompress-call recognition, and bounded trace-ring instrumentation
provides:
  - one instrumented diagnostic attempt-09 naming the real terminal stop (PIF-window store at physical 0x1fc007fc) separately from the observer outcome
  - the terminal 1024-record trace ring hash and decoded final records
  - confirmation that embedded-elf-load and stage3-entry are reached under the fixed recognition
  - plan 17-21 recorded superseded and the attempt-08 annotation correction recorded by note
affects: [17-exact-rom-boot-and-bounded-result, phase-18-gated]

actuals:
  tokens: 7917
  tasks: 2
  commits: 2
  plan_head_before: "8a7ff278b341356eee95c3940917a5be80116af5"
  plan_head_after: "48d978f"

tech-stack:
  added: []
  patterns:
    - "Diagnostic receipt separates the machine's authoritative core_stop from the observer's stop_kind/first_failure; agreement is recorded, not collapsed"
    - "Terminal rolling trace ring retained in ignored build/ and hashed; only the hash and decoded records are committed"
    - "Historical receipts stay byte-identical; a correction is recorded by note in the new receipt/status"

key-files:
  created:
    - docs/evidence/phase17-attempt-09.json
    - docs/evidence/phase17-attempt-09-status.md
  modified: []

key-decisions:
  - "The real terminal stop is the PIF-window store: sw $v1,0x7fc($v0) at pc 0xb0001058 with v0=0xbfc00000 -> physical 0x1fc007fc, refused cpu-unsupported; not an observer defect and not a cartridge-read refusal"
  - "The observer is no longer defective: embedded-elf-load (786caf5e…) and stage3-entry (0xb0001040) were reached at tick 1114649 and core_stop agrees with first_failure"
  - "Plan 17-21 is superseded because attempt 08 recorded stalled:true and completion_tick:null (an early hard stop), so the measured-tick re-pin precondition always halts"
  - "The attempt-08 annotation (decimal 268439616 labelled 0x10000840) is corrected to 0x10001040 by note only; the committed attempt-08 receipt is not rewritten"
  - "The next step is a later core-touching plan to model the PIF RAM window for the profile, gated by profile id+hash, a legitimate CORE-08 trigger"
  - "No requirement is marked complete: BOOT-05 stays blocked, RUN-08/RUN-09 and CORE-08 keep prior status, Phase 18 stays gated, phase17_pass_claim false"

patterns-established:
  - "A non-passing diagnostic can still be decisive: label it non-qualifying, record core_stop and observer facts separately, and let the material agreement/refusal settle the question"

requirements-completed: []

coverage:
  - id: D1
    description: "One diagnostic attempt-09 at 2,000,000 ticks runs exactly once with the instrumented observer/runner; receipt records core_stop, observer outcome, trace-ring hash, and standalone checker ok"
    verification:
      - kind: automated
        ref: "jq -e '<task-1 verify>' docs/evidence/phase17-attempt-09.json && pii/rights/provenance scans"
        status: pass
      - kind: other
        ref: "build/phase17/local/runner/t64-result-check real-run --diagnostic 2000000 <report> <child> <capture> -> ok (exit 0)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Status and receipt name the measured terminal stop, record 17-21 superseded and the attempt-08 annotation correction, and leave every requirement and Phase 18 gating unchanged"
    verification:
      - kind: automated
        ref: "jq -e '<task-2 verify>' docs/evidence/phase17-attempt-09.json && pii/rights/provenance scans"
        status: pass
    human_judgment: false

duration: 4 min
completed: 2026-12-09
status: complete
---

# Phase 17 Plan 23: Diagnostic attempt-09 names the PIF-window store and supersedes 17-21 Summary

**One instrumented diagnostic attempt-09 resolved the four-lens question: the real terminal stop is the core refusing the PIF-window store `sw $v1,0x7fc($v0)` at physical `0x1fc007fc`, while both `embedded-elf-load` and `stage3-entry` were reached and the observer agreed with the core.**

## Performance

- **Duration:** 4 min
- **Started:** 2026-12-09T20:07:42Z
- **Completed:** 2026-12-09T20:12:16Z
- **Tasks:** 2
- **Files modified:** 2 (created)

## Accomplishments

- Rebuilt the five phase17 local targets at the reviewed revision `8a7ff27` (configure-time revision verified with `strings`) so the 17-22 `core_stop`/trace-ring instrumentation is linked; `test_real_run_v1` 91/91 and `test_phase17_observe` 27/27 green.
- Ran exactly one diagnostic supervisor invocation (`--bound 2000000 --diagnostic --wall-ms 30000`, `T64_REAL_KEEP_WORKSET=1`) with the reviewed ROM/profile/input; the standalone `t64-result-check real-run --diagnostic 2000000` recheck returned `ok`.
- Recorded the machine's `core_stop` (`cpu-unsupported`, tick 1114655, pc `ffffffffb0001058`, opcode `ac4307fc`) separately from the observer `stop_kind`/`first_failure`, which agree exactly.
- Decoded the terminal trace: cartridge CPU reads succeed up to the `0xac4307fc` fetch, `embedded-elf-load` (`786caf5e…`) and `stage3-entry` (`0xb0001040`) are reached at tick 1114649, and the only refusal is the `sw $v1,0x7fc($v0)` store into physical `0x1fc007fc` (PIF window).
- Hashed the retained 1024-record trace ring (`5eab87fb…`); recorded plan 17-21 superseded and the attempt-08 annotation correction (`268439616` = `0x10001040`) by note without rewriting the historical receipt.

## Task Commits

Each task was committed atomically:

1. **Task 1: Provision the attempt-09 workset and run the single diagnostic** - `6102a86` (docs)
2. **Task 2: Record the diagnostic outcome, supersede 17-21, and note the annotation correction** - `48d978f` (docs)

**Plan metadata:** pending (docs: complete plan)

## Files Created/Modified

- `docs/evidence/phase17-attempt-09.json` - Portable diagnostic receipt: invocation, reviewed inputs, core_stop, observer outcome, trace-ring hash, standalone checker, prior-attempt immutability, supersede note, annotation correction, next step.
- `docs/evidence/phase17-attempt-09-status.md` - Human-readable outcome naming the PIF-window store refusal, the reached milestones, the trace hash, and the unchanged requirement status.

## Decisions Made

- Real stop = PIF-window store (`sw $v1,0x7fc($v0)`, target physical `0x1fc007fc`); the observer is not defective and cartridge reads already work.
- 17-21 is dead: `stalled: true` / `completion_tick: null` means the measured-tick re-pin precondition halts; a bound re-pin cannot yield a completion.
- Next step is a later core-touching PIF-RAM plan gated by profile id+hash (CORE-08 first-observed-refusal trigger).
- No requirement marked complete; `requirements_completed` empty.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

None. The only noteworthy fact is the plan's expected outcome: attempt-09 surfaced the PIF-window store candidate rather than an observer misclassification, which is the useful measured result, not a failure.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Evidence is ready for a later core-touching plan to model the PIF RAM window for `ntsc-cart-4m-libdragon-fontfree-v1` (gate by profile id+hash, reuse the SI `pif_ram` model, ~50-150 LOC per the stage3-fanout recommendation).
- BOOT-05 stays blocked; RUN-08/RUN-09/CORE-08 keep their prior status; Phase 18 stays gated. Attempts 01-08 remain unchanged; `core/` untouched (`git diff f2a1d8c..HEAD -- core/` empty).

---

*Phase: 17-exact-rom-boot-and-bounded-result*
*Completed: 2026-12-09*

## Self-Check: PASSED

- `docs/evidence/phase17-attempt-09.json` and `docs/evidence/phase17-attempt-09-status.md` exist.
- Task commits `6102a86` and `48d978f` are ancestors of HEAD.
- Task 1 and task 2 automated verify commands and the pii/rights/provenance scans pass.
- `core_stop.reason == "cpu-unsupported"`, `trace_ring.present == true`, `standalone_checker.classification == "ok"`, `superseded_plan_17_21 == true`, annotation correction `0x10001040`, `requirements_completed` empty.
- Attempts 01-08 re-hashed unchanged against their pins.
