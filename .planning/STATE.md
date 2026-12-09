---
gsd_state_version: "1.0"
milestone: v1.4
milestone_name: Libdragon ROM Runner
current_phase: 17
current_phase_name: Exact ROM Boot and Bounded Result
status: verifying
stopped_at: Completed 17-20-PLAN.md
last_updated: "2026-12-09T18:51:05.845Z"
last_activity: 2026-12-09
last_activity_desc: Phase 17 execution started
state_head: ddec554944c3c4415482e42b6b3d2a8b7b762225
progress:
  total_phases: 3
  completed_phases: 1
  total_plans: 29
  completed_plans: 28
  percent: 33
---

# Project State

## Project Reference

See: .planning/PROJECT.md (updated 2026-12-04)

**Core value:** Every Tendies64 support claim is backed by evidence: a named profile, a pinned build and a reproducible, rights-cleared guest result.
**Current focus:** Phase 17 — Exact ROM Boot and Bounded Result

## Current Position

Phase: 17 (Exact ROM Boot and Bounded Result) — EXECUTING
Plan: 19 of 19 (gap closure)
Status: Gaps found (3/4). Plan 17-18 fixed the observer PI-completion classification and the machine-state stage-2 completion gate. Plan 17-19 ran the bounded attempt-07 with that fix: host `ok`, guest `timeout` (guest-bound). The fix held — the completion dispatch is a non-resetting `'d'` entry (`4>4`) and `PI_COMPLETE` is seen at step 4, so the stage-2 DMA completion passes. The guest reached `stage2-entry` at the pinned PC `0x803ffb78` and issued the ELF-load DMA sequence (ending with a `0x133c6`-byte transfer completed at tick 574794), but was still executing in the stage-2 loader at PC `0x803ff918` when the 600,000-tick bound was reached. No `embedded-elf-load`, transcript, or code-13 completion. Standalone strict recheck `ok`; attempts 01-06 unchanged; `core/` untouched; no requirement marked complete. The blocker has moved from an observer defect to the guest not completing the handoff within the pinned bound.
Last activity: 2026-12-09 — Plan 19 ran attempt 07 with the fixed observer and recorded the honest guest-bound outcome

Progress: [███░░░░░░░] 33%

## Performance Metrics

- v1.4 has three phases, 20 executed plans, and 20 planned plans. Phase 16 is complete, Phase 17 is ready for verification, and Phase 18 has not started. Target 30–36 plans, with a 40-plan milestone ceiling and at most 12 initial and 15 total per phase.
- v1.3 closed with 38 plans. Its 17-plan Phase 13 exception does not carry forward. The final v1.3 cold macOS gate ran in 689 of the 750 allowed seconds. See the [v1.3 audit](milestones/v1.3-MILESTONE-AUDIT.md) and [retrospective](RETROSPECTIVE.md).

**Per-Plan Metrics:**

| Plan | Duration | Tasks | Files |
|------|----------|-------|-------|
| Phase 16 P01 | 69m | 2 tasks | 2 files |
| Phase 16 P02 | 20m | 2 tasks | 3 files |
| Phase 16 P05 | 32m | 2 tasks | 5 files |
| Phase 16 P03 | 74m | 2 tasks | 3 files |
| Phase 16 P07 | 33m | 2 tasks | 1 file |
| Phase 16 P04 | 64m | 2 tasks | 3 files |
| Phase 17 P01 | 38m | 2 tasks | 7 files |
| Phase 17 P02 | 20m | 2 tasks | 1 file |
| Phase 17 P03 | 61m | 2 tasks | 9 files |
| Phase 17 P04 | 34m | 2 tasks | 5 files |
| Phase 17 P05 | 39m | 2 tasks | 5 files |
| Phase 17 P06 | 141m | 3 tasks | 12 files |
| Phase 17 P07 | 72m | 2 tasks | 10 files |
| Phase 17 P08 | 16m | 2 tasks | 3 files |
| Phase 17 P09 | 52m | 2 tasks | 5 files |
| Phase 17 P10 | 32m | 2 tasks | 2 files |
| Phase 17 P12 | 9min | 2 tasks | 2 files |
| Phase 17 P13 | 2min | 2 tasks | 1 files |
| Phase 17 P14 | 3min | 2 tasks | 2 files |
| Phase 17 P15 | 13min | 2 tasks | 2 files |
| Phase 17 P16 | 20min | 3 tasks | 9 files |
| Phase 17 P17 | 20min | 3 tasks | 9 files |
| Phase 17 P18 | 8min | 2 tasks | 2 files |
| Phase 17 P19 | 7min | 2 tasks | 2 files |
| Phase 17 P20 | 10min | 3 tasks | 13 files |

## Accumulated Context

### Decisions

- The owner accepted one project-authored standard libdragon ROM under one additive profile. The prepared IPL3 entry and production guest loader are the boot boundary. The existing ABI, registered profile identities and result meanings remain stable. See the [accepted scope rationale](research/v1.4-fanout/SYNTHESIS.md).
- Record the independently expected output, completion event and case inventory before guest execution. Phase 16 sends the exact built ROM through the production supervisor after provenance, build-input rights and generated-ROM composition checks; an admission/boot refusal before guest progress is valid first-attempt evidence, not a guest pass. Phase 17 follows the first outcome with the production IPL3/ELF route. Any CPU/OS changes follow a reached refusal.
- GATE-07 reconciled five carry-ins, each with a named owning plan scope. They cover one live state-export documentation correction, the 29-ID digest sweep, fresh changed-path sanitizer evidence, R-1/R-2 claim limits and accurate new descriptor policy strings. State-27 runner export implementation and the bulk dated-text sweep remain outside scope. See the [carry-in ledger](ROADMAP.md#carry-in-reconciliation).
- Default to a local guest artifact lane. A hosted guest lane requires documented authorization for the exact artifact and its contents. Apply the [local-first CI rule](AUTONOMY.md#2-verification-and-ci), including Linux `act`, cheap entry checks and the 750-second cold hosted macOS gate.
- Phase 10–12 and Phase 13–15 archives are fixed at [v1.2 phase records](milestones/v1.2-phases/) and [v1.3 phase records](milestones/v1.3-phases/). Older compatibility, evidence and permission decisions are in [PROJECT.md](PROJECT.md), the [state history](milestones/v1.2-STATE-HISTORY.md) and the archived phase records. Previous oracle pin approvals were scope-bound and confer no v1.4 authority.
- [Phase 16]: Use the official GPLv3 toolchain package only for private local host-tool qualification and the approved Phase 16 local lane.
- [Phase 16]: Use pinned root-Unlicense boot sources with a sanitized fontless loader; exclude the mixed glyph content and stock generated IPL3/header.
- [Phase 16]: FFC permits application embedding when the font is not offered as a download, but still prohibits adapting the derived boot glyph table without written author permission; keep the font-free route for local builds.
- [Phase 16]: GPL-2.0-or-later permits private local execution of `n64tool` only with a project `ipl3.h` placeholder containing no IPL3 payload and the verified custom `N64_ROM_HEADER`; do not distribute the SDK source/tool or use stock/default IPL3 bytes.
- [Phase 16]: Implement the project-owned N64_ROM_HEADER route in Plan 03 and review exact generated IPL3/ROM composition before use.
- [Phase 16]: Use the independent hand calculation 3 multiplied by 7 and its exact ASCII transcript as the guest expectation.
- [Phase 16]: Require the code-13 linked completion BREAK after the declared custom font-free IPL3 and ELF handoff, with distinct initialization and assertion failure codes.
- [Phase 16]: Require a nonempty N64_ROM_HEADER while retaining the pinned n64.mk compressed-ELF recipe.
- [Phase 17]: Require the caller's expected contract to pin every fixed pre-completion boot milestone value; keep execution ticks observational.
- [Phase 17]: Preserve the sealed 0x488-byte stage 2 DMA span, including its first eight TOC0 bytes and exact 4 MiB RDRAM boundary.
- [Phase 17]: Keep the authored BREAK operand code 13 distinct from architectural MIPS ExcCode 9; completion requires the paired exception/state evidence and the exact fetched instruction word `000d000d`.
- [Phase 17]: Keep first_failure additive and local to the unreleased Phase 17 v1 protocol; preserve existing v1 verdict/status meanings and the t64.result v1/v2 and core v2 ABI.
- [Phase 17]: Preserve the documented historical P-PRIVATE-PATH findings without rewriting history. Current-tree scan is clean; nine old absolute workspace links remain in history. No credentials, email, or ROM payload was found.
- [Phase 17]: Use the exact local executable paths and corrected hashes in the additive binary rebind section of the Plan 07 receipt; the original mismatched values remain recorded there.
- [Phase 17]: Plan 08's invocation rejected duplicate `--real` and `--real-run-v1` mode flags before child launch. Plan 09 passed its independent review and retained 29-profile continuity. The owner then authorized one separately planned corrected local invocation in Plan 10 (`attempt-02`), removing the redundant `--real`; it was refused before child launch. That one-run ceiling was later superseded by the owner's standing authorization for repeated bounded local attempts within the same approved rights scope and artifact/profile/input bounds, without per-run approval.
- [Phase 17]: Plan 11 independently passed evidence-integrity review but confirmed no guest execution; Phase 17 stays in progress and Phase 18 stays gated. Plan 12 records a source-checked corrected argv with the fixture ID, ROM digest, and exact input binding, without `--capture-out`, and requires the established one-use intent field names before launch.
- [Phase 17]: Plan 12 attempt-03 launched the guest: host ok, guest fail at stage2-dma-mismatch (tick 528973), reached prepared IPL3 entry and first IPL3 retire, no transcript or completion. All four Phase 17 requirements stay partial/open; Phase 18 stays gated.
- [Phase 17]: Plan 12 recorded exactly one invocation and did not retry; independent review of the attempt-03 receipt is required before any requirement or phase status changes.
- [Phase 17]: The attempt-03 stage2-dma-mismatch is an observer-harness defect: the DRAM write-step compares the raw KSEG0 value without the 24-bit PI mask, and the PI_ISSUE trace precedes the length-write BUS_WRITE32 so pi_write_step never reaches 3 at PI_ISSUE.
- [Phase 17]: Plan 13 next_step is observer-correction; the PI device model and guest/IPL3 writes are correct; BOOT-05 stays blocked and Phase 18 stays gated.
- [Phase 17]: Plan 14 corrected the observer stage-2 DMA detection: the DRAM write is masked with 0x00ffffff and the PI step machine follows the real DRAM->CART->PI_ISSUE->LENGTH order; the synthetic regression failed first (checks 6,7,9) and passes after (12/12). BOOT-05 stays blocked and Phase 18 stays gated.
- [Phase 17]: Plan 15 attempt-04 launched the guest: host ok, guest fail at a stage2-dma-mismatch on the PI completion validation (tick 529554); the corrected observer accepted the masked DRAM, CART, PI_ISSUE, and length register 0x487.
- [Phase 17]: T64_REAL_KEEP_WORKSET=1 preserved the child report and capture, so the standalone t64-result-check real-run returned ok (exit 0) where attempt 03's envelope-only recheck returned R-V1-INVALID.
- [Phase 17]: Plan 15 marked no Phase 17 requirement complete; the remaining PI-completion sub-condition (step state vs transferred-RDRAM digest) is left to a further gap-closure plan, BOOT-05 stays blocked, and Phase 18 stays gated.
- [Phase 17]: A first supervisor call was refused before launch for a mistyped profile token; the refusal is preserved as build/phase17/attempt-04/prelaunch-refusal.result.json and the one candidate launch used the validated intent argv.
- [Phase 17]: Plan 16 instrumented the PI-completion validation; attempt 05 isolated sub_reason step-state (observed step 0, expected 4) while the transferred-RDRAM digest matched the sealed 8fb676da pin.
- [Phase 17]: The additive first_failure.dma keys are allowed-but-optional; the legacy three-key object still parses and the preserved attempt-04 workset rechecks ok with the reconstructed preserved checker b5527f0c.
- [Phase 17]: No Phase 17 requirement is marked complete; BOOT-05 stays blocked and Phase 18 stays gated. The next plan must investigate why pi_write_step is 0 at PI_COMPLETE.
- [Phase 17]: Plan 17 captured the ordered PI step-event log and classified the step-state mismatch as other-step-machine-defect: the scheduler PI completion dispatch record (kind 1 == PI_ISSUE) resets the observer step from 4 to 0 before PI_COMPLETE.
- [Phase 17]: The trace log is additive and allowed-but-optional; the legacy three-key dma object still parses and the transferred-RDRAM digest still equals the sealed 8fb676da pin.
- [Phase 17]: No Phase 17 requirement is marked complete; BOOT-05 stays blocked and Phase 18 stays gated; the fix is deferred to plan 17-18.
- [Phase 17]: Classify a post-issue kind-1 PI record as the scheduler completion dispatch: leave pi_write_step unchanged and log a non-resetting 'd' entry (from == to).
- [Phase 17]: Derive the stage-2 DMA completion milestone from latched machine state (masked DRAM, cart, length) at PI_COMPLETE; pi_write_step remains a diagnostic and the issue-order gate, and the transferred-RDRAM digest check is unchanged.
- [Phase 17]: Runner-only fix: no core/, profile, sealed-pin, serializer, or spec change. No Phase 17 requirement is marked complete; BOOT-05 stays blocked and Phase 18 stays gated.
- [Phase 17]: Attempt 07 confirmed the 17-18 observer fix: the scheduler completion dispatch is a non-resetting 'd' entry (4>4) and PI_COMPLETE is evaluated at step 4, so the stage-2 DMA completion passes.
- [Phase 17]: The guest reached stage2-entry at 0x803ffb78 and issued the ELF-load DMA sequence, but hit the 600,000-tick guest bound in the stage-2 loader (PC 0x803ff918, opcode 00801025); honest verdict is guest timeout (guest-bound), not a pass.
- [Phase 17]: No requirement marked complete: BOOT-05 stays blocked, RUN-09 and CORE-08 keep their prior status, and Phase 18 stays gated; the new condition routes to further gap closure, not a replay.
- [Phase 17]: Plan 17-20 adds a non-pass-eligible diagnostic mode: a longer nonqualifying bound (up to 4000000) is accepted only with allow_longer_nonqualifying_bound; the sealed 600000 qualifying path and wire format are unchanged.
- [Phase 17]: Attempt 08 (diagnostic, bound 2000000) measured an early hard stop, not a bound stall: the guest reached stage3-entry address 0xb0001040 at tick 1114649 and the core reported unsupported-execution (opcode 3c03a480); stopped at 1114655 ticks, 885345 short of the bound, no completion.
- [Phase 17]: Re-pinning the qualifying bound alone cannot produce a completion; the next gap is executing at 0xb0001040. No requirement marked complete; Phase 18 stays gated.

### Pending Todos

- Plan 17 attempt 06 completed one candidate invocation with the instrumented observer and `T64_REAL_KEEP_WORKSET=1`. Host status was ok and the guest verdict was fail at a stage2-dma-mismatch (tick 529554) with step 0. The ordered step-event log shows the clean register order `0>1, 1>2, 2>3, 3>4` and then a second `i`-shaped record `4>0` at the completion tick, classified deterministically as `other-step-machine-defect`. The transferred digest still equals the sealed `8fb676da…` pin. The preserved workset yielded a valid standalone strict recheck (ok, exit 0). No transcript, ELF handoff, or completion was observed. The fix is deferred to plan 17-18; BOOT-05 stays blocked and Phase 18 stays gated.

### Standing Gates

- D2 keeps public upstream diagnostic CI/results blocked. D4 preserves the existing copy allowlist. D5 blocks VID-04 pending oracle authority and the per-file `parallel-rdp` rights audit. No v1.4 oracle rebind is authorized.
- D6 defaults to no tag or release. D7 blocks branding and store listings. D8 blocks a private commercial-ROM lane. The physical-console, protected-content, PII and paid-service stops still apply. See [decision gates](ROADMAP.md#decision-gates).
- Use audited pinned inputs. Third-party N64 repositories are never cloned. If the exact guest route cannot clear provenance or rights, stop that candidate and batch the unresolved owner decision.

## Deferred Items

| Item | Disposition |
|------|-------------|
| State-27 runner export | Outside v1.4 implementation scope. Correct the live documentation only. |
| Oracle work, private commercial-ROM lane and physical measurements | Subject to standing gates. |
| Phase 12 controller checklist and prior judgment-tier items | Non-blocking owner-attested items. Retained with the [Phase 12 qualification evidence](../docs/evidence/phase12-qualification.md). |
| Other audit carry-ins and future profiles | See the [carry-in ledger](ROADMAP.md#carry-in-reconciliation) and [rolling roadmap](ROADMAP.md#rolling-roadmap-refreshed-2026-12-04). |

## Session Continuity

Last session: 2026-12-09T18:51:05.630Z
Stopped at: Completed 17-20-PLAN.md
Resume file: None

## Operator Next Steps

Attempt 07 ran the fixed observer and confirmed the 17-18 fix: the completion dispatch is a non-resetting `'d'` entry (`4>4`) and `PI_COMPLETE` is observed at step 4, so the stage-2 DMA completion passes. The guest advanced to `stage2-entry` at the pinned PC `0x803ffb78` and issued the ELF-load DMA sequence (tokens 2–5, ending with a `0x133c6`-byte transfer from cart `0x10001c70` to dram `0x8000a310`, completed at tick 574794). It was still executing in the stage-2 loader at PC `0x803ff918` (opcode `0x00801025`) when the 600,000-tick guest bound was reached. Host status `ok`; guest verdict `timeout` (guest-bound); 599,935 retired; no `embedded-elf-load`, `stage3-entry`, `elf-entry`, transcript, or code-13 completion. The standalone strict recheck of the preserved workset returned `ok` (exit 0), not `R-V1-INVALID`.

**Next:** the fifth verification answered the forward-progress question. PC `0x803ff918` maps to ROM offset `0x1acc` (via the token-3 DMA), the bytes there are the recorded `0x00801025`, and disassembly shows a genuine decompression loop (entry `0x803ff8e0`, outer loop `0x803ff8f0…0x803ffa0c`, input pointer advancing, 8-byte LDL/LDR/SDL/SDR copies, `PI_STATUS` wait helper at `0x803ffa40`). After the last DMA completes at tick 574794 the PI is not busy, so the guest is CPU-bound decompressing — real forward progress, not a stall, a wait, or an unimplemented instruction (599,935/600,000 retired, `epc`/`cause` null, `stop_kind guest-bound`).

The decompressed ELF is 119,160 bytes and the copy loop is roughly one instruction per output byte, against only ~25,206 ticks remaining after the last DMA. Completion beyond the bound is plausible but unmeasured. **Widening the sealed 600,000-tick qualifying bound is an owner/scope decision, not a code fix**; no `core/` or device fix is indicated. Do not widen it or replay the command without the owner's decision.

The outstanding independent review of the attempt-07 receipt is the natural next gap-closure plan. BOOT-05 stays blocked; RUN-09 and CORE-08 keep their prior status; Phase 18 stays gated.

`workflow.nyquist_validation` and `workflow.security_enforcement` are both enabled, so Phase 17 still needs its VALIDATION.md and SECURITY.md before it can be marked complete. Both remain deliberately deferred while the phase is in gaps_found.
