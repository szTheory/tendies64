---
phase: 17-exact-rom-boot-and-bounded-result
plan: "25"
subsystem: evidence/diagnostic
tags: [n64, phase17, diagnostic, pif-ram, sp-dma, bounded-run]

requires:
  - phase: 17-exact-rom-boot-and-bounded-result
    provides: "17-24 profile-gated 64-byte PIF RAM window backed by si.pif_ram"
provides:
  - "Diagnostic attempt-10 receipt and status: the guest passes the attempt-09 PIF-window stop (tick 1114655) and reaches tick 1116477"
  - "Measured next refusal: SP_RD_LEN store at 0xa4040008 returns T64_STATUS_BUS_DEVICE_REFUSED"
  - "Trace-ring SHA-256, standalone diagnostic recheck ok, preserved prelaunch refusal"
affects: ["CORE-08 next plan", "Phase 18 gating"]

actuals:
  tokens: 8758
  tasks: 2
  commits: 2

tech-stack:
  added: []
  patterns:
    - "Preserve a prelaunch parse refusal as its own artifact and count only the candidate launch"
    - "Apply the host-load gate literally on a fresh reading immediately before launch"

key-files:
  created:
    - docs/evidence/phase17-attempt-10.json
    - docs/evidence/phase17-attempt-10-status.md
  modified: []

key-decisions:
  - "Use the sealed ROM pin …afef602196… from run-binding/attempt-09, not the plan body's one-character-mistyped …afef202196…"
  - "Hold the guest launch through load spikes until a fresh reading was 7.88, never widening the limit"
  - "Record the SP_RD_LEN refusal as the next CORE-08 trigger without claiming an SP-DMA sub-cause the trace cannot discriminate"

requirements-completed: []  # BOOT-05 stays blocked; CORE-08/RUN-08/RUN-09 unchanged by binding rules

coverage:
  - id: D1
    description: "One diagnostic attempt-10 receipt with the rebuilt PIF-RAM core, a guest stop beyond tick 1114655, and a standalone recheck classified ok"
    requirement: CORE-08
    verification:
      - kind: automated
        ref: "jq -e '.invocation_count == 1 and .diagnostic == true and .qualifying == false and .guest_tick_cap == 2000000 and .wall_ms == 30000 and (.core_stop.tick | tonumber) > 1114655 and .standalone_checker.classification == \"ok\"' docs/evidence/phase17-attempt-10.json"
        status: pass
      - kind: automated
        ref: "build/phase17/local/runner/t64-result-check real-run --diagnostic 2000000 build/phase17/attempt-10/result.json <child-report> <capture>"
        status: pass
    human_judgment: false
  - id: D2
    description: "Human-readable attempt-10 status naming the post-PIF-window stop, milestones, trace hash, next step, and unchanged requirement/gating status"
    requirement: CORE-08
    verification:
      - kind: automated
        ref: "jq -e '.phase17_pass_claim == false and .attempts_immutable == true and (.requirements_completed | length) == 0 and .next_step != null in docs/evidence/phase17-attempt-10.json"
        status: pass
      - kind: automated
        ref: "sh scripts/pii-scan.sh --tree && sh scripts/rights-scan.sh --tree && sh scripts/check-provenance.sh"
        status: pass
    human_judgment: false

duration: 58min
completed: 2026-12-09
status: complete
plan_head_before: eca278c4faec1ed1cbdde68da89a0c9e255273bf
plan_head_after: 9232c950f87b27d3e496df9cd97562cd9a90e761
---

# Phase 17 Plan 25: Bounded Attempt 10 with the PIF-RAM Window Summary

**The 17-24 PIF RAM window removed the tick-1,114,655 refusal; the guest now reaches tick 1,116,477, where the SP read-DMA length store is refused and a new core-diagnostic trigger is measured.**

## Performance

- **Duration:** 58 min
- **Started:** 2026-12-09T22:05:00Z (approximately; first preflight reading)
- **Completed:** 2026-12-09T23:03:31Z
- **Tasks:** 2
- **Files modified:** 2 (both created)

## Accomplishments
- The PIF-RAM store at physical `0x1fc007fc` is now served. The guest passes the attempt-09 stop at tick 1,114,655 and executes 1,822 more guest ticks and retires.
- The new terminal stop is `core_stop.reason = cpu-unsupported` at tick 1,116,477, PC `0xffffffffb0001108`, opcode `0xac650008` (`sw $a1,0x8($a2)`), targeting SP register `0xa4040008` (`SP_RD_LEN`). The trace records exactly one refusal: `SP_REFUSED reason=19 (T64_STATUS_BUS_DEVICE_REFUSED) offset=0x08`.
- `SP_DMA_FULL` (`0x04040014`) read `0` both before and after the refused write, so a plain queue-full explanation is doubtful; the next plan discriminates queue occupancy, descriptor span, and RSP admission.
- The single candidate ran once (`--real-run-v1 --diagnostic`, bound 2,000,000, wall 30,000 ms, `T64_REAL_KEEP_WORKSET=1`); the standalone `t64-result-check real-run --diagnostic 2000000` recheck is `ok`.
- Trace-ring retained in the ignored workset, 26,860 bytes / 1,024 records, SHA-256 `91a44c3b…`; attempts 01-09 re-hashed unchanged.
- Host load was held until a fresh reading of 7.88; every reading is recorded in the receipt and the ignored `host-load.log`.

## Task Commits

Each task was committed atomically:

1. **Task 1: Provision the workset and run the single diagnostic** - `9bb2fc8` (docs)
2. **Task 2: Record the honest next stage, immutability, and unchanged requirement status** - `9232c95` (docs)

**Plan metadata:** (this commit) docs: complete plan

## Files Created/Modified
- `docs/evidence/phase17-attempt-10.json` — portable diagnostic receipt (sealed pins, core_stop, observer outcome, SP refusal, trace hash, load readings, prior-attempt immutability, next step)
- `docs/evidence/phase17-attempt-10-status.md` — human-readable post-PIF-window status and next step

## Decisions Made
- Used the sealed ROM SHA-256 from `fixtures/phase17/run-binding.json` and attempt-09 (`…afef602196…`), not the plan body's mistyped `…afef202196…`.
- Held the launch through load spikes rather than launching into contention; the limit was never widened.
- Recorded the SP refusal fact and the three undiscriminated sub-causes honestly instead of asserting one.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1/3 - Plan transcription defect] Corrected the ROM SHA-256 literal before the candidate launch**
- **Found during:** Task 1 (first supervisor call)
- **Issue:** The 17-25 plan body transcribes the reviewed ROM SHA-256 with one wrong character at index 25: `…afef202196…` instead of the sealed `…afef602196…` (matching `fixtures/phase17/run-binding.json`, attempt-09's receipt, and `sha256sum` of the ROM). The first supervisor call was refused before launch (exit 2, no child) and wrote `prelaunch-refusal.result.json`.
- **Fix:** Preserved the refusal, then launched the single candidate with the sealed pin. No sealed artifact was edited.
- **Files modified:** none (the plan file is orchestrator-owned; the wrong literal remains for the orchestrator to correct).
- **Verification:** candidate `result.json` `identity.rom_sha256` equals `…afef602196…`; standalone recheck `ok`.
- **Committed in:** `9bb2fc8` (receipt records the refusal and correction).

---

**Total deviations:** 1 auto-fixed (1 plan transcription defect). **Impact:** No behavior or scope change; the refused call was not a candidate invocation and is preserved. The orchestrator should fix the plan literal.

## Issues Encountered
- Host load swung between 7.5 and 27.8; the launch was deferred across ~45 minutes of recorded readings until a fresh 7.88 reading. The limit of 8 was never widened.

## User Setup Required
None - no external service configuration required.

## Next Phase Readiness
- The PIF RAM window is confirmed effective for `ntsc-cart-4m-libdragon-fontfree-v1`.
- The next CORE-08 trigger is the SP read-DMA length register refusal; a bounded core-diagnostic plan should discriminate queue occupancy vs descriptor span vs RSP admission.
- CORE-08 remains open; BOOT-05 stays blocked; Phase 18 stays gated. No requirement was marked complete.

## Self-Check: PASSED
