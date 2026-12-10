---
phase: 17-exact-rom-boot-and-bounded-result
plan: "15"
subsystem: testing
tags: [phase17, local-run, attempt-04, real-run-v1, keep-workset, non-passing, stage2-dma]
requires:
  - phase: 17 plan 14
    provides: Corrected observer that masks the PI DRAM write and follows the real trace order
  - phase: 17 plan 13
    provides: Independent attempt-03 review and the observer-correction next_step
provides:
  - Portable attempt-04 receipt and status for the corrected-observer bounded local run
  - Preserved workset and a valid standalone strict recheck (classification ok)
  - New evidence that the failure moved from the PI_ISSUE observation to the PI completion validation
affects: [phase17 gap closure, phase18 gate]
tech-stack:
  added: []
  patterns:
    - "Preserve the supervisor workset with T64_REAL_KEEP_WORKSET=1 so a standalone t64-result-check real-run can revalidate the envelope"
key-files:
  created:
    - docs/evidence/phase17-attempt-04.json
    - docs/evidence/phase17-attempt-04-status.md
  modified: []
key-decisions:
  - "Attempt 04 launched the guest: host ok, guest fail at a stage2-dma-mismatch on the PI completion validation (tick 529554); the corrected observer accepted the masked DRAM, CART, PI_ISSUE, and length register (0x487)."
  - "T64_REAL_KEEP_WORKSET=1 preserved the child report and capture, so the standalone strict recheck returned ok (exit 0) where attempt 03's envelope-only recheck returned R-V1-INVALID."
  - "No Phase 17 requirement is marked complete; the result is non-passing and the remaining PI-completion sub-condition (step state vs transferred-RDRAM digest) is left to a further gap-closure plan."
  - "A first supervisor call was refused before launch for a mistyped profile token; the refusal is preserved and the one candidate launch used the validated intent argv."
requirements-completed: []
requirements-partial: [BOOT-05, RUN-09]
requirements-status-unchanged: "BOOT-05 stays blocked; Phase 18 stays gated. This plan records evidence only."
coverage:
  - id: D1
    description: "The reviewed ROM, profile, input, binding, Plan-14 rebuilt binaries, and clean scans were revalidated, and a fresh mode-0700 attempt-04 directory with the canonical 54-byte input was created."
    verification:
      - kind: other
        ref: "Task 1 verify: jq reviewed_inputs/preflight checks, input SHA-256 6d5593bc…, pii/rights/provenance scans exit 0"
        status: pass
    human_judgment: false
  - id: D2
    description: "One candidate invocation used T64_REAL_KEEP_WORKSET=1, preserved the child report and capture, and the standalone t64-result-check real-run accepted the workset."
    verification:
      - kind: integration
        ref: "build/phase17/attempt-04/checker.exit = 0; checker.stdout 'ok build/phase17/attempt-04/result.json'"
        status: pass
    human_judgment: false
  - id: D3
    description: "The guest outcome is recorded honestly: non-passing, with the corrected observer reaching the PI completion validation and no transcript, ELF handoff, or completion."
    verification: []
    human_judgment: true
    rationale: "The run is non-passing. The local v1 protocol records only the earliest mismatch, so whether the PI step-state check or the transferred-RDRAM digest check differed at completion needs a further gap-closure investigation before any requirement or phase status changes."
actuals:
  tokens: 5885
  tasks: 2
  commits: 2
  plan_head_before: "b4d28d9cbb9ae21f5638ffb35c9dccbe15e0692a"
  plan_head_after: "4abf9f388609e1c7c1ac4061bbeed4f3c8ace9e3"
duration: 13min
completed: 2026-12-09
status: complete
---

# Phase 17 Plan 15: Re-run the corrected-observer candidate (attempt 04) Summary

**Attempt 04 preserved the workset for a valid standalone strict recheck, but the corrected observer still recorded a stage-2 DMA mismatch — now at the PI completion validation, with all three DMA registers matching the sealed pins.**

## Performance

- **Duration:** 13 min
- **Started:** 2026-12-09T05:59:16Z
- **Completed:** 2026-12-09T06:12:32Z
- **Tasks:** 2
- **Files modified:** 2 (portable receipts only)

## Accomplishments

- Revalidated the reviewed artifact set before launch: ROM `bdc226f0…` (131,072 bytes), profile `ee1721…`, 54-byte input `6d5593bc…`, run binding and boot policy, and the Plan-14 rebuilt supervisor/runner/checker binaries. The observer regression passed 12/12, confirming the corrected stage-2 DMA detection is in the built binaries. Current-tree PII/rights/provenance scans were clean; host load read 2.90 and 3.60, both below 8.
- Created a fresh mode-0700 `build/phase17/attempt-04/` directory (failing if it already existed) with the canonical 54-byte input at mode 0600, verified by size and SHA-256. Attempts 01, 02, and 03 and the attempt-03 raw result were re-hashed and are unchanged.
- Invoked the supervisor with the reviewed argv and `T64_REAL_KEEP_WORKSET=1` inline. The supervisor forked the runner child (child exit 0) and finalized a valid `t64.real-run` v1 envelope (`report_valid: true`, host `ok`). The workset `t64phase17.kgpqmJ` retained the child report and capture.
- Ran the standalone strict checker on the preserved workset: `t64-result-check real-run result.json child-report capture` exited 0 with `ok`. This is the valid standalone recheck that attempt 03 could not produce (`R-V1-INVALID` from envelope-only recheck), resolving the disclosed limitation.
- Recorded the honest guest outcome: `fail`, stop kind `unsupported`, 529,523 retired instructions, `prepared-ipl3-entry` at tick 0 and `ipl3-first-retire` at tick 1, then a `stage2-dma-mismatch` at tick 529554 (PC `0xffffffffa400015c`, opcode `0xbc490010`). The DMA observation now matches the sealed pins: cart `0x10001150`, DRAM `0x803ffb78` (masked to physical `0x003ffb78`), length register `0x487`. No transcript, ELF handoff, or completion.
- Left attempts 01/02/03 unchanged and committed only the two portable receipt files. ROM, input, intent, result, run metadata, workset, checker streams, process observation, and the preserved prelaunch refusal stayed in ignored `build/` storage.

## Task Commits

1. **Task 1: Revalidate inputs and prepare one preserved-workset attempt** — `35e9fdc` (docs)
2. **Task 2: Run one bounded attempt and preserve the honest outcome** — `4abf9f3` (docs)

**Plan metadata:** committed with SUMMARY/STATE/ROADMAP.

## Files Created/Modified

- `docs/evidence/phase17-attempt-04.json` — Portable receipt: reviewed inputs, preflight, the one candidate invocation, the preserved workset and standalone checker result, the exact first-failure facts, prior-attempt immutability, and the preserved prelaunch refusal.
- `docs/evidence/phase17-attempt-04-status.md` — Human-readable status and next action.

## Decisions Made

- Recorded the run as non-passing. Host `ok` does not make a guest pass; the missing stage2-entry/ELF milestones, transcript, and code-13 completion keep BOOT-05 blocked and Phase 18 gated.
- Recorded the corrected-observer effect precisely: attempt 03 failed at the PI_ISSUE observation with a null length register; attempt 04 accepts the masked DRAM, CART, PI_ISSUE, and length write and fails later at the PI completion validation. The guest trace is deterministic; the failure moved because the observer correction accepted the issue.
- Did not claim to isolate the remaining sub-condition. The local v1 protocol records only the earliest mismatch, so the receipt does not say whether the PI step-state check or the transferred-RDRAM digest check differed at completion. The cartridge source span hashes to the sealed transfer digest `8fb676da…`, and the PI device-model copy is deterministic, so a further gap-closure plan must instrument the completion validation.
- Kept the existing limits unchanged: 30,000 ms wall, 600,000 guest ticks, 4,096 log limit, 54-byte input.
- Marked no requirement complete. `requirements-completed` is intentionally empty despite the plan's `requirements` field, per the binding project rule that BOOT-05 stays blocked.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Prelaunch profile-token refusal preserved and corrected**
- **Found during:** Task 2 (first supervisor invocation)
- **Issue:** The first supervisor call used a mistyped profile token `ntsc-car-4m-libdragon-fontfree-v1` instead of `ntsc-cart-4m-libdragon-fontfree-v1`. The supervisor refused before child launch, wrote a refused envelope, and exited 2.
- **Fix:** Preserved the refusal as `build/phase17/attempt-04/prelaunch-refusal.result.json` (SHA-256 `2557dfa2…`, exit 2, host `refused`, guest `not-observed`, no child). Diagnosed the typo, then ran the one candidate invocation from the already validated intent argv so the command could not be retyped incorrectly.
- **Files modified:** ignored local artifacts only; the committed receipt discloses the refusal.
- **Verification:** The corrected invocation forked the child (exit 0) and finalized a valid envelope; the standalone checker accepted the preserved workset.
- **Committed in:** `4abf9f3` (Task 2 commit)

---

**Total deviations:** 1 auto-fixed (1 blocking prelaunch correction).
**Impact on plan:** The plan's prelaunch-failure rule explicitly allows preserving a prelaunch failure, diagnosing it, and continuing with an evidence-backed correction. No candidate run was replayed; the one candidate invocation is the corrected run. The refusal is disclosed in the receipt and status rather than hidden.

## Issues Encountered

- The run refutes a full pass: the corrected observer reached the PI completion validation and still recorded `stage2-dma-mismatch`. The exact first-failure facts are recorded. The remaining sub-condition is unresolved and routes to a further gap-closure plan, not a phase close.

## User Setup Required

None — no external service configuration required.

## Verification

- Task 1 verify passed: receipt `reviewed_inputs.rom.sha256 == bdc226f0…`, `preflight.t64_real_keep_workset == "1"`, input SHA-256 `6d5593bc…`, and all three scans exit 0.
- Task 2 verify passed: `invocation_count == 1`, exactly `["--real-run-v1"]`, `capture_out_present == false`, `attempt_03.unchanged == true`, and `standalone_checker.classification == "ok"` with exit code 0 (not `R-V1-INVALID`).
- Attempts 01 (`93db5a96…`), 02 (`1f72d00b…`), and 03 (`84fd9f1b…` receipt; `7b62735a…` raw result) are unchanged.
- `sh scripts/pii-scan.sh --tree`, `sh scripts/rights-scan.sh --tree`, and `sh scripts/check-provenance.sh` passed with zero findings before the evidence commit.
- No requirement marked complete; Phase 18 remains gated.

## Next Phase Readiness

- Phase 17 stays in progress. A following gap-closure plan must investigate the PI completion validation (PI step state and transferred-RDRAM digest) before any requirement or phase status changes.
- BOOT-05 stays blocked; RUN-08, RUN-09, and CORE-08 keep their prior status. Phase 18 stays gated.

---
*Phase: 17-exact-rom-boot-and-bounded-result*
*Completed: 2026-12-09*

## Self-Check: PASSED

- `docs/evidence/phase17-attempt-04.json` and `docs/evidence/phase17-attempt-04-status.md` exist.
- Task commits `35e9fdc` and `4abf9f3` are ancestors of HEAD.
- Attempts 01/02/03 receipts and the attempt-03 raw result match their recorded hashes.
- Current-tree PII scan: 0 findings; rights and provenance: 0 errors.
