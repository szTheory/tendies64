---
gsd_state_version: "1.0"
milestone: v1.6
current_phase: 22
current_phase_name: Retail admission and first guest instruction
current_plan: 5
status: verifying
stopped_at: Phase 22 human verification deferred (owner-held retail ROM)
last_updated: "2026-12-11T05:34:39.489Z"
last_activity: 2026-12-11
last_activity_desc: Phase 22 execution started
state_head: cebf43a6c2ce0c24afe551bd3194c9be3ba143b2
progress:
  total_phases: 3
  completed_phases: 0
  total_plans: 5
  completed_plans: 5
milestone_name: Retail Compatibility
---

# Project State

## Current Position

Phase: 22 (Retail admission and first guest instruction) — EXECUTING
Plan: 5 of 5
Status: Phase complete — ready for verification
Last activity: 2026-12-11 — Phase 22 execution started


## Progress

**Phases Complete:** 0
**Current Plan:** 5

## Session Continuity

**Last session:** 2026-12-11T05:34:39.474Z
**Stopped At:** Completed 22-05-PLAN.md
**Resume File:** None

## Deferred Verification

| Phase | State | Resume |
|-------|-------|--------|
| 22 | verification_deferred_human | /gsd-verify-work 22 |

## Performance Metrics

| Plan | Duration | Tasks | Files |
|------|----------|-------|-------|
| Phase 22 P01 | 8min | 4 tasks | 9 files |
| Phase 22 P02 | 12min | 4 tasks | 8 files |
| Phase 22 P03 | 8min | 3 tasks | 6 files |
| Phase 22 P04 | 2min | 4 tasks | 7 files |
| Phase 22 P05 | 6min | 3 tasks | 6 files |

## Decisions

- [Phase 22]: Retail descriptor 15 uses its own T64_SI_V3_RETAIL_FAMILY_COMMON_FIELDS macro with literal 15u, keeping si-v3 descriptors byte-identical
- [Phase 22]: is_retail_profile verifies the canonical hash, and t64_has_si_v27_profile names both 14/22/27 and 15/22/27 while descriptor-14-only capability predicates stay exact
- [Phase 22]: Retail region is destination 0x3E == 'E' plus category 0x3B == 'N'
- [Phase 22]: The public admission wrapper always passes the five-row production CIC table; the caller-table seam is internal-only
- [Phase 22]: Retail admission refuses malformed/unknown-CIC input before candidate_prepare, so refusal leaves state and allocations unchanged
- [Phase 22]: prepare_retail_entry copies exactly [0x40,0x1000) to DMEM 0x40 and enters at 0xA4000040; no boot-info block overwrites the first instruction
- [Phase 22]: The synthetic retail fixture is admitted only through the internal caller-table seam; the public path refuses it as an unknown CIC
- [Phase 22]: The unsupported-stop stall uses an undefined CACHE op (0xBC1C0000) because 0x7000003F is a reserved SPECIAL2 exception, not an unsupported stop
- [Phase 22]: The local retail probe reads fd 0 only, capped at 64 MiB + 1, and never opens or prints a path, title or digest
- [Phase 22]: The shared decoder proves retirement only on a first CPU_RETIREMENT; every no-retirement stop and every dropped record is stalled or lost, never a pass
- [Phase 22]: Probe decode, exit classification and compact JSON are proven by synthetic trace records; the production CIC table and admission path are unchanged
- [Phase 22]: The local wrapper removes a stale receipt before the probe run so the new file is created under umask 077 and is always 0600
- [Phase 22]: scripts/check-retail-boot.sh prints only retail-boot PASS/FAIL, discards probe stderr, and exits with the probe status
