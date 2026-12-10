---
phase: 17-exact-rom-boot-and-bounded-result
plan: "13"
subsystem: evidence-review
tags: [phase17, attempt-03, independent-review, observer-defect, stage2-dma, next-step-gate]
requires:
  - phase: 17 plan 12
    provides: Portable attempt-03 receipt and the raw stage2-dma-mismatch envelope
provides:
  - Independent review receipt that re-derives the attempt-03 failure from raw evidence and source
  - Gating next_step decision (observer-correction) for Plan 14
affects: [phase17 gap closure, phase18 gate]
tech-stack:
  added: []
  patterns: [Evidence-first independent review that separates observer-harness defects from device-model and guest defects]
key-files:
  created:
    - docs/evidence/phase17-review-attempt-03.json
  modified: []
key-decisions:
  - "The attempt-03 stage2-dma-mismatch is an observer-harness defect, not a PI device-model or guest/IPL3 defect."
  - "Two independent observer defects: the DRAM write-step compares the raw KSEG0 value against the physical 0x003ffb78 pin without the 24-bit mask, and the PI_ISSUE trace precedes the length-write BUS_WRITE32 so pi_write_step can never reach 3 at PI_ISSUE."
  - "next_step is observer-correction; the review verdict is pass, the attempt verdict remains fail, and no requirement status changes."
requirements-completed: []
requirements-reviewed: [BOOT-05, CORE-08]
requirements-status-unchanged: "BOOT-05 remains blocked; CORE-08 remains satisfied; Phase 18 stays gated."
coverage:
  - id: D1
    description: "Every observed attempt-03 failure value was re-derived from the raw t64.real-run v1 envelope and pinned with source paths and hashes."
    verification:
      - kind: other
        ref: "jq predicate over docs/evidence/phase17-attempt-03.json plus shasum -a 256 build/phase17/attempt-03/result.json"
        status: pass
    human_judgment: false
  - id: D2
    description: "The root cause was classified from committed observer/PI/bus source and a single gating next_step was recorded."
    verification:
      - kind: other
        ref: "jq -e '(.next_step == one of four) and (.verdict == pass or fail)' docs/evidence/phase17-review-attempt-03.json"
        status: pass
    human_judgment: true
    rationale: "The classification is an evidence-backed review judgment for Plan 14 to re-assert before touching code; the automated check proves the receipt shape and closed-set value, not the correctness of the root cause."
actuals:
  tokens: 3862
  tasks: 2
  commits: 2
  plan_head_before: "7e3be65380415a40bc7df247e62dd23429724fe8"
  plan_head_after: "c04dfb94f8f312cf1b6491adaf0ef9dadc7c6566"
duration: 2min
completed: 2026-12-09
status: complete
---

# Phase 17 Plan 13: Independent review of the attempt-03 stage2 DMA failure Summary

**Independent review re-derived the attempt-03 stage2-dma-mismatch as two observer-harness defects and gated Plan 14 on `observer-correction`.**

## Performance

- **Duration:** 2 min
- **Started:** 2026-12-09T05:49:04Z
- **Completed:** 2026-12-09T05:51:20Z
- **Tasks:** 2
- **Files modified:** 1 (created)

## Accomplishments

- Re-derived every attempt-03 observed value from the raw `t64.real-run` v1 envelope (`build/phase17/attempt-03/result.json`, SHA-256 `7b62735a…`), not from the receipt summary: host `ok`, guest `fail`, stop `unsupported`, prepared-ipl3-entry at tick 0, ipl3-first-retire at tick 1, and the stage2-dma-mismatch at tick 528973 (PC `0xffffffffa4000140`, opcode `0x2442ffff`, bus read32 `0x04000144`, cart `0x10001150`, KSEG0 DRAM `0x803ffb78`, null length register).
- Confirmed the sealed identity pins on disk: binding `dbcc7f23…`, boot policy `ce07ed07…`, ROM `bdc226f0…` (131072 bytes), input `6d5593bc…`, and the stage2 binding (data offset 4432, 1160 bytes, entry PC `0x803ffb78`, digest `8fb676da…`).
- Verified attempts 01 (`93db5a96…`), 02 (`1f72d00b…`), and the attempt-03 raw envelope are unchanged; no candidate was launched, replayed, or rebuilt.
- Established the root cause from source: two independent defects in `runner/t64_phase17_observe.c`. First, the PI DRAM write-step compares the raw KSEG0 `0x803ffb78` against the physical pin `0x003ffb78` without the 24-bit mask the PI model applies (`core/t64_pi.c:8,229`). Second, `start_dma` emits `T64_TRACE_KIND_PI_ISSUE` (`core/t64_pi.c:141-142`) from inside `t64_pi_write_register` before `t64_bus_write` traces the `0x0460000c` BUS_WRITE32 (`core/t64_bus.c:661-669`), so the observer's `pi_write_step == 3` gate is unreachable at PI_ISSUE.
- Confirmed the PI device model is correct: `0x0460000c` routes to ROM-to-RDRAM `start_dma`, the DRAM mask is applied, the length is masked and incremented, and `0x003ffb78 + 0x488 = 0x400000` ends exactly at the 4 MiB boundary. The presence of PI_ISSUE itself proves the model validated and scheduled the transfer.
- Confirmed the guest/IPL3 writes are correct: `loader.c:59-65` writes the KSEG0 DRAM pointer, cart address, and `len-1`, matching the sealed binding.
- Recorded `next_step: observer-correction` as the single gating decision, with review verdict `pass` (review integrity) and attempt verdict `fail`; no requirement or phase status changed.

## Task Commits

Each task was committed atomically:

1. **Task 1: Re-derive the stage-2 DMA failure from raw attempt-03 evidence** — `78be06b` (docs)
2. **Task 2: Classify the root cause and record the gating next_step decision** — `c04dfb9` (docs)

**Plan metadata:** committed with SUMMARY/STATE/ROADMAP.

## Files Created/Modified

- `docs/evidence/phase17-review-attempt-03.json` — Portable independent review receipt: re-derived observed facts, source and artifact hash pins, two observer defects, PI/guest assessments, `next_step`, and verdicts.

## Decisions Made

- The failure is an observer-harness defect. The PI device model correctly masked the DRAM register and accepted the transfer; the guest/IPL3 wrote the correct KSEG0, cart, and length values.
- Two independent corrections are required for the observer: apply the 24-bit PI DRAM mask, and restructure the PI step machine for the real trace order. Fixing only one would still produce `stage2-dma-mismatch`.
- `next_step` is `observer-correction` from the closed set. Plan 14 must re-assert this before touching code.
- No requirement status changes: BOOT-05 stays blocked, CORE-08 stays satisfied, Phase 18 stays gated.

## Deviations from Plan

None — plan executed exactly as written.

## Issues Encountered

None. The receipt's byte count was corrected before the Task 1 commit to match the on-disk artifact.

## Verification

- `jq -e '.attempt_id == "attempt-03" and .guest_verdict == "fail" and .guest_progress.first_failure.kind == "stage2-dma-mismatch"' docs/evidence/phase17-attempt-03.json` → `true`.
- `shasum -a 256 build/phase17/attempt-03/result.json` → `7b62735ae96ac5881c90221c5a4df9fd4cdee3172f8473af1fec20dbd9c9ccdd`.
- Task 2 predicate → `next_step=observer-correction`, `verdict=pass`; `jq -e` returned `true`.
- Attempt 01 and 02 receipt hashes and the attempt-03 raw envelope hash match their pins.
- `git diff --name-only 7e3be65..HEAD -- runner core` is empty: no code changed.
- `sh scripts/pii-scan.sh --tree` → 0 findings; `sh scripts/rights-scan.sh --tree` → 0 findings; `sh scripts/check-provenance.sh` → 0 errors.

## User Setup Required

None — no external service configuration required.

## Next Phase Readiness

- Plan 14 is gated on `next_step == observer-correction` and may proceed only after re-asserting this decision.
- BOOT-05 remains blocked; Phase 18 remains gated until every Phase 17 guest criterion is observed and independently verified.

---
*Phase: 17-exact-rom-boot-and-bounded-result*
*Completed: 2026-12-09*

## Self-Check: PASSED

- `docs/evidence/phase17-review-attempt-03.json` exists and is valid JSON.
- Task commits `78be06b` and `c04dfb9` are ancestors of HEAD.
- Attempt 01, 02, and the attempt-03 raw envelope are unchanged.
- No code directories changed; current-tree PII/rights/provenance scans are clean.
