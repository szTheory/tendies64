---
phase: 16-audited-guest-build-and-first-run
plan: "02"
subsystem: infra
tags: [libdragon, guest-fixture, independent-contract, rights]

# Dependency graph
requires:
  - phase: 16
    provides: "Plan 16-01's pinned SDK intake and approved font-free boot-source route"
provides:
  - "Independent output, completion, boot-path, and first-run case contract"
  - "One authored ISViewer-only C guest with distinct failure and success BREAK paths"
  - "Standard compressed n64.mk ROM target requiring a nonempty N64_ROM_HEADER"
affects: [phase16-plan-03, phase16-plan-04]

# Actuals (#2632)
actuals:
  tokens: 2181.5
  tasks: 2
  commits: 2
  plan_head_before: e98e1296eb38c5858752367f14f63b6b14812445
  plan_head_after: 723f040be95bb8b7d512eab99a7e89f9c4aa391b
commits: 2
plan_head_before: e98e1296eb38c5858752367f14f63b6b14812445
plan_head_after: 723f040be95bb8b7d512eab99a7e89f9c4aa391b

# Tech tracking
tech-stack:
  added: []
  patterns:
    - "Seal output expectations and the full case inventory before any guest execution."
    - "Require the explicit custom font-free header before entering the pinned n64.mk ROM recipe."

key-files:
  created:
    - fixtures/phase16/contract.json
    - fixtures/phase16/guest.c
    - fixtures/phase16/Makefile
  modified: []

key-decisions:
  - "Use the independently hand-calculated 3 multiplied by 7 result and exact ASCII transcript as the candidate expectation."
  - "Require candidate completion at the linked code-13 BREAK after the declared custom IPL3 and ELF handoff; keep initialization and assertion failures on codes 11 and 12."
  - "Make N64_ROM_HEADER mandatory and nonempty while preserving the pinned SDK's normal compressed-ELF ROM recipe."

patterns-established:
  - "Expected output and case membership cannot be revised from runner observations."
  - "Guest output is emitted only after debug initialization and the integer assertion succeed."

requirements-completed: []
requirements-partial: [TOOL-01, RIGHTS-01]

coverage:
  - id: D1
    description: "Independent expected transcript, build-bound completion contract, boot route, two ordered supervisor cases, and explicit bounds."
    verification:
      - kind: other
        ref: "16-02-PLAN.md Task 1 Python contract validator"
        status: pass
      - kind: other
        ref: "16-02-PLAN.md Task 2 jq case-order and bound validator; negative membership and copied-output mutations"
        status: pass
    human_judgment: false
  - id: D2
    description: "One ISViewer-only authored guest and a standard n64.mk ROM target that refuses absent or empty custom headers."
    verification:
      - kind: other
        ref: "Static guest/Makefile contract checks and Makefile missing/empty-header parse refusals"
        status: pass
    human_judgment: false

# Metrics
duration: 20min
completed: 2026-12-04
status: complete
---

# Phase 16 Plan 02: Audited Guest Build and First Run Summary

**Independent libdragon self-check contract and two-case first-run inventory, with a mandatory font-free header route**

## Performance

- **Duration:** 20 min
- **Started:** 2026-12-05T00:33:14Z
- **Completed:** 2026-12-05T00:53:43Z
- **Tasks:** 2
- **Files modified:** 3

## Accomplishments

- Sealed the hand-calculated `3 * 7 = 21` expectation as the exact 23-byte ASCII transcript and SHA-256 before guest execution.
- Added the C guest with volatile operands, ISViewer-only debug output, separate initialization/assertion failure BREAKs, and the named code-13 completion BREAK.
- Froze the registered hello control followed by the single local candidate attempt, including independent transcript identities, the empty input schedule, guest caps, and host backstops.
- Added the pinned `n64.mk` target with parse-time rejection of missing or empty `N64_ROM_HEADER`, while retaining its standard compressed-ELF and map recipe.

## Task Commits

1. **Task 1: Trace one authored self-check from an independent literal to the SDK ROM target** - `3f24c25` (`feat`)
2. **Task 2: Seal the two supervisor case roles and their independent limits** - `723f040` (`test`)

## Files Created/Modified

- `fixtures/phase16/contract.json` - Independent output, completion, boot path, input schedule, and ordered case inventory.
- `fixtures/phase16/guest.c` - Single authored success path with separate terminal failure paths.
- `fixtures/phase16/Makefile` - Standard SDK ROM target with a mandatory custom header.

## Decisions Made

- The candidate transcript comes from independent arithmetic and a written literal, not emulator output.
- A candidate pass requires the declared font-free boot path, exact transcript, and build-bound completion; a refusal or host-harness failure remains its own first-attempt outcome.
- The empty `t64.input` schedule is fixed to the exact 54 bytes emitted by the existing hello fixture builder, including its final LF.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

- No compiler, ROM builder, guest, or supervisor was run. The plan explicitly defers the custom-header build to Plan 16-03, and the execution authorization prohibits building source or launching the supervisor in this plan. The guest's compile/link and runtime behavior remain evidence gates for Plan 16-03 and later review.
- The sandbox initially denied writes to `.git`; the required per-task ledger and commits completed through the narrowly authorized Git write path.

## User Setup Required

None.

## Next Phase Readiness

Plan 16-03 can build from these sealed portable inputs after its pre-build rights checks. It must supply the verified custom font-free header explicitly through `N64_ROM_HEADER` and bind the resulting ROM and completion instruction before any supervisor use. `TOOL-01` and `RIGHTS-01` remain partial until the actual build inputs and generated composition are reviewed.

---
*Phase: 16-audited-guest-build-and-first-run*
*Completed: 2026-12-04*

## Self-Check: PASSED

- Summary file exists at the planned path.
- Task commits `3f24c25` and `723f040` are ancestors of the plan head.
- The measured plan diff contains only the three owned fixture deliverables; its 8,726 characters equal 2,181.5 estimate tokens.
