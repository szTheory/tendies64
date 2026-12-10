---
phase: 17-exact-rom-boot-and-bounded-result
plan: "19"
subsystem: runner-observer
tags: [phase17, real-run-v1, attempt-07, fixed-observer, stage2-entry, guest-bound, gap-closure]
requires:
  - phase: 17 plan 18
    provides: Fixed observer PI-completion classification (non-resetting 'd' entry) and the machine-state stage-2 completion gate
provides:
  - Portable attempt-07 receipt and status recording the honest fixed-observer guest outcome
  - Confirmation that the 17-18 fix lets the stage-2 DMA completion pass and the guest reach stage2-entry at the pinned PC 0x803ffb78
  - Evidence that the guest does not complete the ELF handoff within the pinned 600,000-tick bound; the blocker has moved from an observer classification defect to the guest bound
affects: [phase17 gap closure, phase18 gate]
tech-stack:
  added: []
  patterns:
    - "Preserve the private workset (T64_REAL_KEEP_WORKSET=1) so the standalone strict recheck of the envelope is valid"
    - "Record the honest guest outcome (host status separate from guest progress) without bending the classification or widening the bound"
key-files:
  created:
    - docs/evidence/phase17-attempt-07.json
    - docs/evidence/phase17-attempt-07-status.md
  modified: []
key-decisions:
  - "The 17-18 observer fix is confirmed: the completion dispatch is logged as a non-resetting 'd' entry (4>4) and PI_COMPLETE is observed at step 4, so the stage-2 DMA completion passes and the guest reaches stage2-entry at 0x803ffb78."
  - "The guest then issues the ELF-load DMA sequence and is still executing in the stage-2 loader at PC 0x803ff918 when the 600,000-tick bound is reached; the honest verdict is guest timeout (guest-bound), not a pass."
  - "The pinned qualifying bound is not widened and this command is not replayed; the new condition becomes evidence for a further gap-closure plan."
  - "No requirement is marked complete: BOOT-05 stays blocked, RUN-09 and CORE-08 keep their prior status, and Phase 18 stays gated."
requirements-completed: []
requirements-reviewed: [BOOT-05, RUN-09]
requirements-status-unchanged: "BOOT-05 remains blocked (the ELF handoff, transcript, and code-13 completion were not observed); RUN-09 and CORE-08 keep their prior status; Phase 18 stays gated. This plan runs the fixed observer and records the outcome only."
coverage:
  - id: D1
    description: "One bounded attempt-07 with the fixed observer and T64_REAL_KEEP_WORKSET=1 produces a valid t64.real-run v1 envelope whose preserved workset passes the standalone strict checker, and the receipt records host ok / guest timeout / prior attempts unchanged."
    requirement: "RUN-09"
    verification:
      - kind: integration
        ref: "build/phase17/local/runner/t64-result-check real-run build/phase17/attempt-07/result.json build/phase17/attempt-07/t64phase17.H0SlEP/child-report build/phase17/attempt-07/t64phase17.H0SlEP/capture -> ok (exit 0)"
        status: pass
      - kind: other
        ref: "jq -e '.invocation_count == 1 and .invocation.mode_selectors == [\"--real-run-v1\"] and .guest_verdict == \"timeout\" and .standalone_checker.classification != \"R-V1-INVALID\"' docs/evidence/phase17-attempt-07.json"
        status: pass
    human_judgment: false
  - id: D2
    description: "The honest classification of the next real condition: the observer fix moved the guest past stage 2 to stage2-entry, but the guest does not complete the ELF handoff within the pinned bound and is still in the stage-2 loader at the bound."
    requirement: "BOOT-05"
    verification: []
    human_judgment: true
    rationale: "Choosing and recording the next-condition classification from the captured step log, PC/opcode, and DMA sequence — and deciding it routes to further gap closure rather than a pass — requires a human-readable judgment that no single test asserts."
actuals:
  tokens: 7746
  tasks: 2
  commits: 2
  plan_head_before: "a12a4c49049ee0f2c6b96afd9a0c3b3ba0f203af"
  plan_head_after: "f5fea79f724bdbea74259854e1ddd90e5f9183aa"
duration: 7min
completed: 2026-12-09
status: complete
---

# Phase 17 Plan 19: Run attempt 07 after the observer fix and record the honest outcome Summary

**The fixed observer passes the stage-2 DMA and drives the guest to `stage2-entry` at the pinned PC `0x803ffb78`, but the guest then hits the 600,000-tick guest bound in the stage-2 loader after starting the ELF-load DMA sequence — host `ok`, guest `timeout` (guest-bound), not a pass.**

## Performance

- **Duration:** 7 min
- **Started:** 2026-12-09T16:40:38Z
- **Completed:** 2026-12-09T16:47:32Z
- **Tasks:** 2
- **Files modified:** 2 (both created)

## Accomplishments

- Reconfigured and rebuilt the phase17 local targets so the configure-time revision equals HEAD `a12a4c4`; the rebuilt `t64-supervisor` and `t64-runner-real` embed `a12a4c49…` as `T64_SOURCE_REVISION`. `test_phase17_observe` passes 18/18 (including Case E checks 14 and 15) and `test_real_run_v1` passes 70/70.
- Revalidated the reviewed artifact set (ROM `bdc226f0…`, profile `ee172126…`, input `6d5593bc…`), confirmed attempts 01–06 unchanged against their pinned hashes, and staged `build/phase17/attempt-07/` mode 0700 with the canonical 54-byte input mode 0600.
- Ran exactly one bounded supervisor invocation with the reviewed argv and `T64_REAL_KEEP_WORKSET=1`. The 17-18 observer fix is confirmed by the step log: the completion dispatch is recorded as a non-resetting `d` entry (`4>4`) and `PI_COMPLETE` is observed at step 4, so the stage-2 DMA completion passes.
- The guest advanced to `stage2-entry` (tick 530794, PC `0xffffffff803ffb78`) and issued the ELF-load DMA sequence (tokens 2–5, ending with a `0x133c6`-byte transfer from cart `0x10001c70` to dram `0x8000a310` completed at tick 574794). It was still executing in the stage-2 loader at PC `0xffffffff803ff918` (opcode `0x00801025`) when the 600,000-tick bound was reached.
- Recorded the honest outcome: host status `ok`, guest verdict `timeout` (stop kind `guest-bound`), 599,935 retired, no `embedded-elf-load`, `stage3-entry`, `elf-entry`, transcript, or code-13 completion. The standalone strict checker on the preserved workset returned `ok` (exit 0), not `R-V1-INVALID`.

## Task Commits

Each task was committed atomically:

1. **Task 1: Rebuild the runner and revalidate inputs for attempt 07** - `22ae244` (docs)
2. **Task 2: Run one bounded attempt and record the honest outcome** - `f5fea79` (docs)

**Plan metadata:** committed with SUMMARY/STATE/ROADMAP.

## Files Created/Modified

- `docs/evidence/phase17-attempt-07.json` — portable receipt with `reviewed_inputs`, `preflight`, the `guest_verdict` (`timeout`), the standalone checker result, the raw envelope hash, the ordered step log, and the prior-attempt immutability pins.
- `docs/evidence/phase17-attempt-07-status.md` — human-readable outcome, the observer-fix evidence, the milestone table, and the next action.

## Verification

- Task 1 verify: `test_phase17_observe` 18/18 and `test_real_run_v1` 70/70; receipt `reviewed_inputs.rom.sha256 == bdc226f0…`, `preflight.t64_real_keep_workset == "1"`, `backward_compat.legacy_dma_control == "ok"`; input hashes to `6d5593bc…`; PII/rights/provenance scans exit 0.
- Task 2 verify: `invocation_count == 1`, `mode_selectors == ["--real-run-v1"]`, `capture_out_present == false`, `prior_attempts_immutable.attempt_06.unchanged == true`, `standalone_checker.classification == "ok"` (not `R-V1-INVALID`), `standalone_checker.exit_code == 0`, `guest_verdict == "timeout"`; PII/rights/provenance scans exit 0.
- Standalone strict recheck: `t64-result-check real-run result.json child-report capture` returned `ok build/phase17/attempt-07/result.json`, exit 0.
- `git diff f2a1d8c..HEAD -- core/` is empty; attempts 01–06 re-hashed unchanged after the run; `core/` untouched.

## Decisions Made

- The 17-18 observer fix is confirmed: the scheduler completion dispatch is a non-resetting `d` entry and `PI_COMPLETE` is evaluated at step 4, so a byte-correct stage-2 transfer now passes.
- The guest reaches `stage2-entry` but does not complete the ELF handoff within the pinned 600,000-tick bound; the honest verdict is guest `timeout` (guest-bound), not a pass. The bound is not widened and the command is not replayed.
- The new condition (still in the stage-2 loader at the bound after the large ELF-load DMA) becomes evidence for a further gap-closure plan.
- No requirement is marked complete; BOOT-05 stays blocked, RUN-09 and CORE-08 keep their prior status, and Phase 18 stays gated.

## Deviations from Plan

None - plan executed exactly as written.

The only implementation note: `requirements-completed` is left empty (rather than copying the plan's `[BOOT-05, RUN-09]` verbatim) because the plan explicitly forbids marking any requirement complete — BOOT-05 is not observed as passed and RUN-09 keeps its prior status. The requirements are recorded under `requirements-reviewed`.

## Issues Encountered

- None blocking. The guest outcome is a real, bounded non-pass (guest-bound timeout); it is the intended honest record for this gap-closure plan, not an executor failure.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- Phase 17 stays in progress. The observer classification defect is fixed and the guest now reaches `stage2-entry` and begins the ELF-load DMA sequence, but it does not complete the handoff within the pinned bound.
- The next gap-closure plan should investigate whether the stage-2 loader makes forward progress (decompression) or stalls after the large ELF-load DMA, using the captured `step_log` and PC/opcode facts. Do not widen the bound or replay this command blindly.
- BOOT-05 stays blocked; RUN-09 and CORE-08 keep their prior status; Phase 18 stays gated.

---

*Phase: 17-exact-rom-boot-and-bounded-result*
*Completed: 2026-12-09*

## Self-Check: PASSED

- `docs/evidence/phase17-attempt-07.json` and `docs/evidence/phase17-attempt-07-status.md` exist.
- Commits `22ae244` (Task 1) and `f5fea79` (Task 2) are ancestors of HEAD.
- Exactly one supervisor invocation with `T64_REAL_KEEP_WORKSET=1`; standalone strict recheck returned `ok` (exit 0).
- Prior attempts 01–06 unchanged; `core/` untouched; no requirement marked complete; Phase 18 remains gated.
