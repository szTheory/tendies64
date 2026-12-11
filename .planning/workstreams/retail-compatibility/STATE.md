---
gsd_state_version: "1.0"
milestone: v1.6
current_phase: 22
current_phase_name: Retail admission and first guest instruction
current_plan: 4
status: executing
stopped_at: Completed 22-03-PLAN.md
last_updated: "2026-12-11T05:22:05.289Z"
last_activity: 2026-12-11
last_activity_desc: Phase 22 execution started
state_head: e6855e71a60dfe3933b646b988d31577bcb84a99
progress:
  total_phases: 3
  completed_phases: 0
  total_plans: 5
  completed_plans: 3
milestone_name: Retail Compatibility
---

# Project State

## Current Position

Phase: 22 (Retail admission and first guest instruction) — EXECUTING
Plan: 4 of 5
Status: Ready to execute
Last activity: 2026-12-11 — Phase 22 execution started


## Progress

**Phases Complete:** 0
**Current Plan:** 4

## Session Continuity

**Last session:** 2026-12-11T05:22:05.274Z
**Stopped At:** Completed 22-03-PLAN.md
**Resume File:** None

## Performance Metrics

| Plan | Duration | Tasks | Files |
|------|----------|-------|-------|
| Phase 22 P01 | 8min | 4 tasks | 9 files |
| Phase 22 P02 | 12min | 4 tasks | 8 files |
| Phase 22 P03 | 8min | 3 tasks | 6 files |

## Decisions

- [Phase 22]: Retail descriptor 15 uses its own T64_SI_V3_RETAIL_FAMILY_COMMON_FIELDS macro with literal 15u, keeping si-v3 descriptors byte-identical
- [Phase 22]: is_retail_profile verifies the canonical hash, and t64_has_si_v27_profile names both 14/22/27 and 15/22/27 while descriptor-14-only capability predicates stay exact
- [Phase 22]: Retail region is destination 0x3E == 'E' plus category 0x3B == 'N'
- [Phase 22]: The public admission wrapper always passes the five-row production CIC table; the caller-table seam is internal-only
- [Phase 22]: Retail admission refuses malformed/unknown-CIC input before candidate_prepare, so refusal leaves state and allocations unchanged
- [Phase 22]: prepare_retail_entry copies exactly [0x40,0x1000) to DMEM 0x40 and enters at 0xA4000040; no boot-info block overwrites the first instruction
- [Phase 22]: The synthetic retail fixture is admitted only through the internal caller-table seam; the public path refuses it as an unknown CIC
- [Phase 22]: The unsupported-stop stall uses an undefined CACHE op (0xBC1C0000) because 0x7000003F is a reserved SPECIAL2 exception, not an unsupported stop
