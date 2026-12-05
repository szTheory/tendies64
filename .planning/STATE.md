---
gsd_state_version: "1.0"
milestone: v1.4
milestone_name: Libdragon ROM Runner
current_phase: 17
current_phase_name: Exact ROM Boot and Bounded Result
status: executing
stopped_at: "Paused at Phase 17 Plan 12 task 2 of 2: host load stayed above 8 through the 30-minute wait; resume after it clears."
last_updated: "2026-12-05T19:32:05.576Z"
last_activity: 2026-12-05
last_activity_desc: Independent reviews cleared the corrected argv; pre-use scans and artifact hashes match, but host load is above 8 and no guest has launched
state_head: 1514d413eb6a80d56422e10dbe0c01c6b75cf9b6
progress:
  total_phases: 3
  completed_phases: 1
  total_plans: 20
  completed_plans: 19
  percent: 33
---

# Project State

## Project Reference

See: .planning/PROJECT.md (updated 2026-12-04)

**Core value:** Every Tendies64 support claim is backed by evidence: a named profile, a pinned build and a reproducible, rights-cleared guest result.
**Current focus:** Phase 17 — Exact ROM Boot and Bounded Result

## Current Position

Phase: 17 (Exact ROM Boot and Bounded Result) — EXECUTING
Plan: 12 of 12
Status: Phase 16 verification passed and phase bookkeeping is closed. Phase 17 Plan 12 is ready, but its 30-minute host-load wait expired at 2026-12-05T19:24:52Z with the one-minute average at 8.52; attempt 03 was not launched.
Last activity: 2026-12-05 — Refreshed Phase 16 verification passed 12/12; corrected Phase 17 argv and pre-use pins are independently checked. The local candidate remains unlaunched because host load stayed above 8 for the full wait window.

Progress: [███░░░░░░░] 33%

## Performance Metrics

- v1.4 has three phases, 19 executed plans, and 20 planned plans. Phase 16 is complete, Phase 17 is executing, and Phase 18 has not started. Target 30–36 plans, with a 40-plan milestone ceiling and at most 12 initial and 15 total per phase.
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

### Pending Todos

- Plan 12 is ready under the owner's standing authorization for repeated bounded local runs within the approved rights scope. No attempt-03 directory or process exists. Resume the corrected invocation when the one-minute host-load average is at or below 8; no per-run authorization is needed. Phase 18 remains gated because guest IPL3, ELF handoff, output, and completion are unobserved.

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

Last session: 2026-12-05T19:32:05.540Z
Stopped at: Paused at Phase 17 Plan 12 task 2 of 2: host load stayed above 8 through the 30-minute wait; resume after it clears.
Resume file: None

## Operator Next Steps

Resume Plan 12 once host load is within the existing threshold, using the already validated argv and unchanged 30-second host / 600,000-tick guest limits. Do not ask for per-run authorization within the approved local-only scope. Phase 18 remains gated until Phase 17 guest criteria pass.
