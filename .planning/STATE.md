---
gsd_state_version: "1.0"
milestone: v1.4
milestone_name: Libdragon ROM Runner
current_phase: 16
current_phase_name: Audited Guest Build and First Run
status: executing
stopped_at: Completed 16-04-PLAN.md
last_updated: "2026-12-05T05:33:23Z"
last_activity: 2026-12-05
last_activity_desc: Phase 16 Plan 04 first refusal and exact rebuild sealed; Plan 08 review next
state_head: c345f56cc75e89ff72fddd3a704266e815e5689e
progress:
  total_phases: 3
  completed_phases: 0
  total_plans: 8
  completed_plans: 7
  percent: 0
---

# Project State

## Project Reference

See: .planning/PROJECT.md (updated 2026-12-04)

**Core value:** Every Tendies64 support claim is backed by evidence: a named profile, a pinned build and a reproducible, rights-cleared guest result.
**Current focus:** Phase 16 — Audited Guest Build and First Run

## Current Position

Phase: 16 (Audited Guest Build and First Run) — EXECUTING
Plan: 8 of 8
Status: Plan 16-04 refusal and exact rebuild sealed; Plan 16-08 final review next
Last activity: 2026-12-05 — Phase 16 Plan 04 first refusal and exact rebuild sealed

Progress: [░░░░░░░░░░] 0%

## Performance Metrics

- v1.4 has three phases and no completed plans. Target 30–36 plans, with a 40-plan milestone ceiling and at most 12 initial and 15 total per phase.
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

### Pending Todos

None. See the [carry-in ledger](ROADMAP.md#carry-in-reconciliation) for the work selected for v1.4.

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

Last session: 2026-12-05T05:33:23Z
Stopped at: Completed 16-04-PLAN.md
Resume file: None

## Operator Next Steps

Run `$gsd-autonomous --from 16`.
