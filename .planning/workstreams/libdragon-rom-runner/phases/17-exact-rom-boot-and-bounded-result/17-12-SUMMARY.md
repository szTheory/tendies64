---
phase: 17-exact-rom-boot-and-bounded-result
plan: "12"
subsystem: testing
tags: [phase17, local-run, attempt-03, real-run-v1, non-passing]
requires:
  - phase: 17 plan 11
    provides: Independent review of attempt 02 and the corrected argv requirement
provides:
  - Portable attempt-03 receipt and status for one corrected bounded local guest invocation
  - First observed guest execution for the font-free libdragon route (non-passing)
affects: [phase17 qualification, phase18 gate]
tech-stack:
  added: []
  patterns: [Bounded local guest run classified by the supervisor-internal strict real-run v1 checker]
key-files:
  created:
    - docs/evidence/phase17-attempt-03.json
    - docs/evidence/phase17-attempt-03-status.md
  modified: []
key-decisions:
  - "Attempt 03 launched the guest: host status ok and guest verdict fail at a stage2-dma-mismatch; no transcript, ELF handoff, or completion."
  - "No Phase 17 requirement is marked complete; the result is non-passing and awaits independent review."
  - "The supervisor's internal strict checker accepted the envelope; its private child report and capture were removed by default workset cleanup."
requirements-completed: []
requirements-partial: [BOOT-05, RUN-08, RUN-09, CORE-08]
coverage:
  - id: D1
    description: "The exact reviewed local artifact set and the absent one-use attempt directory were revalidated before launch."
    verification:
      - kind: other
        ref: "build/phase17/preflight-plan12-verify/pin-check.log and pins.log (byte-identical to the reviewed preflight)"
        status: pass
    human_judgment: false
  - id: D2
    description: "One corrected invocation used the exact argv and preserved an honest guest outcome without altering attempts 01/02."
    verification:
      - kind: integration
        ref: "build/phase17/attempt-03/result.json (t64.real-run v1) accepted by the supervisor-internal t64-result-check real-run REPORT CHILD CAPTURE"
        status: pass
    human_judgment: false
  - id: D3
    description: "Phase 17 guest qualification verdict remains open pending independent review."
    verification: []
    human_judgment: true
    rationale: "This plan records the outcome only; changing requirement or phase status requires the separate independent review specified by the plan."
actuals:
  tokens: 4371
  tasks: 2
  commits: 2
  plan_head_before: "860bcbb40875caaeff8ecd569fc836237d11a63b"
  plan_head_after: "1d0663064e4bb349c6298026d6aec4114b920271"
duration: 9min
completed: 2026-12-09
status: complete
---

# Phase 17 Plan 12: Correct the exact candidate argv Summary

**The corrected argv launched the guest: host status ok, but the bounded run failed at the stage2 DMA observation without a transcript or completion.**

## Performance

- **Duration:** 9 min
- **Started:** 2026-12-09T04:07:00Z (approx.)
- **Completed:** 2026-12-09T04:16:00Z (approx.)
- **Tasks:** 2
- **Files modified:** 2

## Accomplishments

- Revalidated the exact reviewed local artifact set before launch: 22 artifact hashes byte-identical to the reviewed Plan 12 preflight, profile digest `ee1721…`, ROM 131,072 bytes, source unchanged since `b2b156f`, boot-pin header unchanged since `f2a1d8c`, current-tree PII/rights/provenance clean, candidate-free admission 208 checks / 0 failures, and `build/phase17/attempt-03/` absent. Host load read 3.02, 3.59, and 5.64, all below 8.
- Created a fresh mode-0700 attempt directory and a canonical 54-byte input (SHA-256 `6d5593bc…`). The intent follows the attempt-02 schema with `source.reviewed_revision`; it was validated as JSON and its argv matched the plan token-for-token.
- Invoked the supervisor exactly once with one mode selector (`--real-run-v1`), the pinned fixture ID and ROM digest, the bound input, and no `--capture-out`. The supervisor forked the runner child (child exit 0) and finalized a valid `t64.real-run` v1 envelope (`report_valid: true`, host `ok`).
- Preserved the honest guest outcome: `fail`, stop kind `unsupported`, 528,942 retired instructions, `prepared-ipl3-entry` at tick 0 and `ipl3-first-retire` at tick 1, then a `stage2-dma-mismatch` at tick 528973 (PC `0xffffffffa4000140`, opcode `0x2442ffff`). No transcript, ELF handoff, or completion.
- Left attempts 01 and 02 unchanged and committed only the two portable receipt files. All ROM, input, metadata, and raw reports stayed in ignored `build/` storage.

## Task Commits

1. **Task 1: Revalidate the exact local inputs and command binding** — `8d39a00` (docs)
2. **Task 2: Make one corrected invocation and preserve the outcome** — `1d06630` (docs)

**Plan metadata:** committed with SUMMARY/STATE/ROADMAP.

## Files Created/Modified

- `docs/evidence/phase17-attempt-03.json` — Portable receipt for the one corrected invocation and its exact guest outcome.
- `docs/evidence/phase17-attempt-03-status.md` — Human-readable status and next action.

## Decisions Made

- Recorded the run as non-passing: host `ok` does not make a guest pass, and the missing stage2/ELF milestones, transcript, and code-13 completion keep every Phase 17 requirement partial/open.
- Did not retry. Plan 12 records exactly one invocation, and the run did not fail before launch; any further candidate run is a new evidence-backed plan after independent review.
- Kept the existing limits unchanged: 30,000 ms wall, 600,000 guest ticks, 4,096 log limit, 54-byte input.

## Deviations from Plan

None — plan executed exactly as written.

## Issues Encountered

- The supervisor's private workset (child report and capture) was removed by its default cleanup after internal validation, so a standalone `t64-result-check real-run` recheck of the saved envelope alone returns `R-V1-INVALID` (missing companion files). The supervisor's internal checker accepted the report (`report_valid: true`), and the supervisor exited 1 because the guest verdict is `fail`, not because the checker failed. This is disclosed in the receipt and status.
- The standalone checker was first invoked in `result` mode, which rejects `t64.real-run`; the correct `real-run` mode was then used and its companion-file requirement documented. No candidate replay occurred.

## Verification

- Receipt JSON valid; every cited local artifact hash matches on disk.
- Attempt 01 and 02 receipts and local intent/result/process hashes unchanged.
- `sh scripts/pii-scan.sh --tree`, `sh scripts/rights-scan.sh --tree`, and `sh scripts/check-provenance.sh` passed with zero findings before the evidence commit.
- Result is canonical `t64.real-run` v1 JSON (1,724 bytes, trailing LF) and was accepted by the supervisor-internal strict checker.

## User Setup Required

None — no external service configuration required.

## Next Phase Readiness

- Phase 17 stays in progress. A following plan must independently review the attempt-03 receipt and the exact stage2 DMA failure before any requirement or phase status changes.
- All four Phase 17 requirements (BOOT-05, RUN-08, RUN-09, CORE-08) remain partial/open. Phase 18 stays gated.

---
*Phase: 17-exact-rom-boot-and-bounded-result*
*Completed: 2026-12-09*

## Self-Check: PASSED

- `docs/evidence/phase17-attempt-03.json` and `docs/evidence/phase17-attempt-03-status.md` exist.
- Task commits `8d39a00` and `1d06630` are ancestors of HEAD.
- Attempt 01 (`93db5a9…`) and attempt 02 (`1f72d00…`) receipts are unchanged.
- Current-tree PII scan: 0 findings.
