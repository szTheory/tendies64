---
phase: 17-exact-rom-boot-and-bounded-result
plan: "26"
subsystem: runner-diagnostics
tags: [real-run-v1, sp-dma, ordered-trace, diagnostic, halted]

requires:
  - phase: 17-25
    provides: ordered PI/SP trace plumbing and the attempt-10 terminal-stop receipt
provides:
  - Allowed-but-optional ordered SP trace keys in the v1 dma diagnostic
  - Bounded tick-ordered SP register/DMA log in the phase17 observer
  - Attempt-11 reproduction receipt with the descriptor-span refusal and exclusions
affects: [CORE-08, profile-scope-decision]

actuals:
  tokens: 20000
  tasks: 2
  commits: 5

tech-stack:
  added: []
  patterns:
    - "Additive allowed-but-optional diagnostic keys inside the closed v1 dma object"
    - "Bounded tick-ordered SP trace appended from the live trace, never reconstructed"

key-files:
  created:
    - docs/evidence/phase17-attempt-11.json
    - docs/evidence/phase17-attempt-11-status.md
  modified:
    - runner/t64_real_run_v1.h
    - runner/t64_real_run_v1.c
    - runner/tests/test_real_run_v1.c
    - runner/t64_phase17_observe.h
    - runner/t64_phase17_observe.c
    - runner/tests/test_phase17_observe.c
    - docs/spec/real-run-protocol.md

key-decisions:
  - "Recorded the attempt-11 result honestly: the range itself reproduced, but the bounded child SP log overflowed and did not retain the refusal; the refusal is sourced from the same run's retained trace ring. The plan's overflow-free gate is left failing rather than bent."
  - "Classified the scale as memory-like DMA: the early IMEM request is a warm zero-source clear, not microcode; no SP_PC/SP_STATUS start or microcode load appears in the retained trace."
  - "Fixed the device-SP kind-2 scheduler collision post-run (zero-valued RSP-issue traces mis-logged as refusals) without changing the measured bytes."

requirements-completed: []

coverage:
  - id: D1
    description: "v1 dma diagnostic accepts, round-trips, binds, and bounds the additive ordered SP trace; legacy three-key dma shape stays green."
    requirement: CORE-08
    verification:
      - kind: unit
        ref: "runner/tests/test_real_run_v1.c#accepts an ordered SP trace inside the dma diagnostic (101/101)"
        status: pass
    human_judgment: false
  - id: D2
    description: "Observer records the whole run's ordered SP register writes/reads and SP events, and retains the bounded log and overflow on a non-passing stop."
    requirement: CORE-08
    verification:
      - kind: unit
        ref: "runner/tests/test_phase17_observe.c#records the whole run's ordered SP register and DMA trace (32/32)"
        status: pass
    human_judgment: false
  - id: D3
    description: "One diagnostic attempt-11 reproduces the SP_RD_LEN refusal and records the ordered trace, arithmetic, exclusions, intent, and scale."
    requirement: BOOT-05
    verification:
      - kind: automated
        ref: "build/phase17/attempt-11/result.json + trace-ring (standalone t64-result-check ok)"
        status: pass
      - kind: automated
        ref: "plan <verify> jq gate: .sp_trace.overflow == false"
        status: fail
    human_judgment: true
    rationale: "The run reproduced the stop and the refusal, but the bounded child log overflowed at tick 2470, so the plan's overflow-free gate is not met. A corrected instrumentation plan is required."

duration: 86min
completed: 2026-12-10
status: halted
---

# Phase 17 Plan 26: SP read-DMA diagnostic Summary

**Attempt 11 reproduced the attempt-10 terminal stop exactly and confirmed the SP_RD_LEN refusal as a descriptor-span read DMA (offset 0x08, reason 19); the bounded child SP log overflowed at tick 2470, so the ordered refusal window is sourced from the same run's retained trace ring and the plan's overflow-free gate is left unmet.**

## Performance

- **Duration:** ~86 min
- **Started:** 2025-12-09T19:34Z (approx.)
- **Completed:** 2026-12-10T01:00Z
- **Tasks:** 2 of 3 complete; task 3 evidence recorded but its gate failed
- **Files modified:** 7 source/spec files plus 2 evidence files

## Accomplishments

- Added `sp_step_log` (1536-byte bound), `sp_step_log_overflow`, and `sp_range_read_count` as allowed-but-optional keys inside the v1 `dma` object, with required companions, printable-ASCII validation, round-trip/binding/bounded controls, and the legacy three-key control intact (`test_real_run_v1` 101/101).
- Added the bounded tick-ordered SP register/DMA log to the phase17 observer, including issue/complete/promote/drop/refusal events and SP-range reads, with retention and overflow controls (`test_phase17_observe` 32/32).
- Ran exactly one diagnostic attempt 11 (`--real-run-v1 --diagnostic --bound 2000000`, wall 30000, `T64_REAL_KEEP_WORKSET=1`) after the load gate cleared at 6.61. It reproduced the attempt-10 stop exactly (tick 1116477, PC 0xffffffffb0001108, opcode 0xac650008); the retained trace ring is byte-identical.
- Recorded the ordered refusal window, the `0xfef → 0xff0 / 4080 / 0x00802ff0 > 0x00400000` arithmetic, the queue-full and RSP-admission exclusions, the source-grounded `stage3()` intent, and the memory-like-DMA scale.
- Surfaced the instrumentation limit: 171,339 SP-range reads plus a scheduler device-SP kind-2 collision overflowed the child log; fixed the collision in a post-run commit with a regression.

## Task Commits

1. **Task 1: Extend the v1 dma diagnostic with ordered SP-trace keys** - `22ecceb` (feat)
2. **Task 2: Record the ordered SP register/DMA events in the observer** - `e853b75` (feat)
3. **Task 3: Attempt-11 diagnostic evidence (gate unmet)** - `78e670e` (docs)
4. **Post-run deviation fix (scheduler kind-2 collision)** - `47613dd` (fix)

**Plan metadata:** summary commit (docs: halted plan)

_Note: commit `79c5e82` (docs/research) was made by a concurrent actor in the shared tree between tasks 1 and 2; it is not part of this plan._

## Files Created/Modified

- `runner/t64_real_run_v1.h` - SP log size constant and additive first_failure fields
- `runner/t64_real_run_v1.c` - parse/validate/write/equality for the three additive dma keys
- `runner/tests/test_real_run_v1.c` - SP round-trip, omission, malformed, binding, bounded controls
- `runner/t64_phase17_observe.h` - bounded SP log and read-count observer fields
- `runner/t64_phase17_observe.c` - tick-ordered SP write/read/event logging, retention, scheduler-collision filter
- `runner/tests/test_phase17_observe.c` - ordered-trace, exclusion, overflow, scheduler-trace controls
- `docs/spec/real-run-protocol.md` - additive dma key prose
- `docs/evidence/phase17-attempt-11.json` - diagnostic receipt (overflow recorded honestly)
- `docs/evidence/phase17-attempt-11-status.md` - human-readable evidence-bound status

## Decisions Made

- Do not re-run attempt 11: the plan binds it to exactly one candidate invocation. Record the measurement truth instead.
- Source the refusal from the retained trace ring (the same run) rather than pretending the overflowed child log contains it.
- Classify the scale as memory-like DMA, with the IMEM zero-fill explicitly distinguished from a microcode load; a profile-gated zero-source read model remains an owner decision.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Scheduler RSP-issue traces mis-logged as SP refusals**
- **Found during:** Task 3 (attempt-11 measurement)
- **Issue:** The scheduler emits device SP, kind 2 (`T64_SP_EVENT_RSP_ISSUE`), value 0, which collides with `T64_TRACE_KIND_SP_REFUSED`; the observer appended 47 bogus zero-valued refusals.
- **Fix:** Reject zero-valued device-SP kind-2 records (a refusal always carries a nonzero status) and add a regression control.
- **Files modified:** `runner/t64_phase17_observe.c`, `runner/tests/test_phase17_observe.c`
- **Verification:** `test_phase17_observe` 32/32 green including the new control.
- **Committed in:** `47613dd`

**2. [Gate failure - instrumentation limit] Bounded child SP log overflowed before the refusal**
- **Found during:** Task 3
- **Issue:** The run performs 171,339 SP-range register reads, so the 1536-byte full-run log cannot reach the terminal refusal; the child report carries `sp_step_log_overflow = 1`.
- **Impact:** The plan's `<verify>` fails on `.sp_trace.overflow == false` (and the success criteria requiring the refusal in the child log). Not fixable within this plan's one-invocation bound.
- **Recorded:** attempt-11 receipt/status plus the `next_step` recommendation for a corrected plan that counts reads instead of logging each one. No re-run was attempted.

---

**Total deviations:** 1 auto-fixed (Rule 1), 1 recorded gate failure.
**Impact on plan:** The diagnostic answers the refusal question from measured evidence, but the plan's overflow-free evidence gate is not met; the plan is halted rather than reported complete.

## Issues Encountered

- The bounded full-run read log is over-capacity for this guest's boot polling; the corrected design needs an aggregate/windowed read trace.
- A concurrent actor committed `79c5e82` to the shared branch during execution; it does not touch this plan's files or `core/`.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Not ready to extend CORE-08: a corrected instrumentation plan is needed to capture the ordered trace to the refusal without overflow.
- The descriptor-span sub-cause, arithmetic, and both exclusions are confirmed from measured evidence.
- Any profile or contract change (profile-gated zero-source read model) is an owner decision and is not authorized by this diagnostic.
- `git diff eca278c..HEAD -- core/` stayed empty; attempts 01-10 are unchanged; no requirement is complete; BOOT-05 stays blocked and Phase 18 stays gated.

## Self-Check: FAILED

- Tasks 1 and 2 done criteria pass (101/101 and 32/32).
- Task 3 plan gate fails: `.sp_trace.overflow == false` is false because the measured child log overflowed (`sp_step_log_overflow = 1`). The refusal itself is reproduced and recorded from the trace ring.
- Plan halted; state/roadmap were intentionally not advanced.

---
*Phase: 17-exact-rom-boot-and-bounded-result*
*Completed: 2026-12-10*
