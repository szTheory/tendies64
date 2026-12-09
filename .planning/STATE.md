---
gsd_state_version: "1.0"
milestone: v1.4
milestone_name: Libdragon ROM Runner
current_phase: 17
current_phase_name: Exact ROM Boot and Bounded Result
status: verifying
stopped_at: Completed 17-16-PLAN.md
last_updated: "2026-12-09T07:44:42.041Z"
last_activity: 2026-12-09
last_activity_desc: Phase 17 execution started
state_head: d731fd7532d82f744c1c41f92c67934086b50c9d
progress:
  total_phases: 3
  completed_phases: 1
  total_plans: 24
  completed_plans: 24
  percent: 33
---

# Project State

## Project Reference

See: .planning/PROJECT.md (updated 2026-12-04)

**Core value:** Every Tendies64 support claim is backed by evidence: a named profile, a pinned build and a reproducible, rights-cleared guest result.
**Current focus:** Phase 17 — Exact ROM Boot and Bounded Result

## Current Position

Phase: 17 (Exact ROM Boot and Bounded Result) — EXECUTING
Plan: 16 of 16
Status: Gaps found (3/4), third verification. Attempt 05 proved the stage-2 DMA transfer is byte-correct (transferred digest equals the sealed `8fb676da…`); the block is the observer's own PI step-state sub-check reading 0 where it needs 4.
Last activity: 2026-12-09 — Phase 17 re-verification recorded gaps_found after PI-completion isolation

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

### Pending Todos

- Plan 15 attempt 04 completed one candidate invocation with the corrected observer and `T64_REAL_KEEP_WORKSET=1`. Host status was ok and the guest verdict was fail at a stage2-dma-mismatch on the PI completion validation (tick 529554) after reaching prepared IPL3 entry and the first IPL3 retire. The observer accepted the masked DRAM, CART, PI_ISSUE, and length register 0x487, so the failure moved from attempt 03's PI_ISSUE point to the completion validation. No transcript, ELF handoff, or completion was observed. The preserved workset yielded a valid standalone strict recheck (ok, exit 0). A further gap-closure plan must investigate the remaining PI-completion sub-condition before any requirement or phase status changes; BOOT-05 stays blocked and Phase 18 stays gated.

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

Last session: 2026-12-09T07:44:41.868Z
Stopped at: Completed 17-16-PLAN.md
Resume file: None

## Operator Next Steps

Attempt 05 isolated the PI-completion failure deterministically. The stage-2 DMA transfer is **byte-correct** — the transferred RDRAM hashes to the sealed `8fb676da…`, matching `expected_sha256`, with `transfer_unavailable: 0`, cart `0x10001150`, DRAM `0x803ffb78`, length `0x487`. The rejection is the observer's step-state sub-check: `pi_write_step` reads 0 where the observer requires 4. The guest still never reaches `stage2-entry`, the ELF handoff, the 23-byte transcript, or code-13 completion.

**Correction to the executor's interpretation:** the "step machine was reset to 0" reading is NOT verified. The verifier disassembled the executed IPL3 (`build/phase16/guest/sdk/boot/build/ipl3.elf`): stage 1 writes `PI_DRAM_ADDR`, `PI_CART_ADDR`, `PI_WR_LEN`, then clears caches, writes DMEM boot flags, and polls `PI_STATUS` by *read* until completion. There is no PI-register write between the WR_LEN store and PI_COMPLETE, so the synthetic "extra write resets the step" mechanism is not present in the real trace.

Next: `/gsd-plan-phase 17 --gaps`. The observation that settles the cause is an ordered trace (all PI-range `BUS_WRITE32` records plus all PI records, with observer step transitions) between the WR_LEN write and PI_COMPLETE for one instrumented run. That distinguishes (a) a length-write/PI_ISSUE ordering defect in the observer, (b) an unexpected PI-range write, or (c) another step-machine defect. Do not assert a cause before that trace exists.

Do not replay attempts 01–05; any further candidate run is a new evidence-backed plan under the owner's standing local-only authorization. Phase 18 remains gated until every Phase 17 guest criterion is observed and independently verified.

`workflow.nyquist_validation` and `workflow.security_enforcement` are both enabled, so Phase 17 still needs its VALIDATION.md and SECURITY.md before it can be marked complete. Both remain deliberately deferred while the phase is in gaps_found.
