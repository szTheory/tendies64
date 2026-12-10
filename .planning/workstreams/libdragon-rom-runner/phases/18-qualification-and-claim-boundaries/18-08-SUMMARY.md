---
phase: 18-qualification-and-claim-boundaries
plan: 08
subsystem: documentation
tags: [claims, profile-limits, state-container, evidence, qualification]
requires:
  - phase: 18-qualification-and-claim-boundaries
    provides: the Phase 18 qualifying run and contract identities
  - phase: 17-exact-rom-boot-and-bounded-result
    provides: the verified 4/4 boot result and attempt-12 diagnostic
provides:
  - R-1 and R-2 on the active limits surface (docs/profile-limits.md and docs/claims/v14.md)
  - the ntsc-cart-4m-libdragon-fontfree-v1 profile-limits section
  - corrected state-27 reachability wording
  - corrected Phase 17 attempt-12 forward-looking status
  - a valid v1.4 self-checking-fixture claim block
affects: [claim verification, future milestones reading the active claim surface]
actuals:
  tokens: 2210
  tasks: 3
  commits: 3
tech-stack:
  added: []
  patterns: [additive claim file, preserve historical claim block, mechanical claim checks]
key-files:
  created:
    - docs/claims/v14.md
  modified:
    - docs/profile-limits.md
    - docs/spec/state-container.md
    - docs/evidence/phase17-attempt-12-status.md
key-decisions:
  - "v14 is validated by scripts/check-claims.sh and repo.claim-wording; it is not added to check-claim-wording.py RECORDS because that guard's sentence is RSP microcode specific."
  - "State-27 runner support is documented as unreachable, not implemented or removed."
  - "Historical v13 claim block and attempt-12 diagnostic observation are preserved with a correction/pointer."
requirements-completed: [CLAIM-01]
duration: 3min
completed: 2026-12-10
status: complete
plan_head_before: daadd0915a1a0f2039dc8dfd0fce17d34b8f456a
plan_head_after: d7c507dfbfee82c6f501a0c2b252eadc8a9eda43
commits: 3
---

# Phase 18 Plan 08: Claims and Profile Limits Summary

**The active claim surface now carries R-1 and R-2, the exact fontfree-profile behavior, a corrected state-27 reachability statement, a corrected attempt-12 status, and a valid v1.4 claim block read from the committed qualifying run.**

## Performance

- **Duration:** 3 min
- **Started:** 2026-12-10T22:00:02Z
- **Completed:** 2026-12-10T22:01:57Z
- **Tasks:** 3
- **Files modified:** 4 (1 created, 3 modified)

## Accomplishments

- Added R-1 (the Phase 10 composite guest draws no pixels on the si-v3 family; the v27 differential compares audio/save bytes only after the first video packet) and R-2 (edge-only flat opcode `0x08` only, no Z/texture/shade, within tolerance, not hardware-qualified) to `docs/profile-limits.md`.
- Added the `ntsc-cart-4m-libdragon-fontfree-v1` limits section naming prepared IPL3 entry `0xffffffffa4000040`, guest-executed font-free IPL3 and embedded-ELF load, ISViewer text only, 4 MiB, no save device, local-only distribution, the 3,125,000-tick long-form bound, and that the artifact does not meet the 600,000-tick interactive cap.
- Corrected the state-27 sentence to the parser-accepts / branch-exists / real-runner-unreachable truth and kept import limited to state 25.
- Corrected the attempt-12 status to point at the verified Phase 17 record while preserving the diagnostic observation.
- Added `docs/claims/v14.md` with one valid `self-checking-fixture` block (build id and oracle revision read from the committed qualifying run and contract) and the C6 wording-guard decision.

## Task Commits

Each task was committed atomically:

1. **Task 1: Add R-1, R-2, and the new profile limits section** - `a865f8a` (docs)
2. **Task 2: Correct the state-27 and attempt-12 documentation** - `489fb1d` (docs)
3. **Task 3: Add the v1.4 claim block and record the wording-guard decision** - `d7c507d` (docs)

**Plan metadata:** committed separately with this SUMMARY.

## Files Created/Modified

- `docs/claims/v14.md` - v1.4 claim block, C6 decision, and `## Limits` carrying R-1/R-2.
- `docs/profile-limits.md` - R-1, R-2, and the fontfree-profile section.
- `docs/spec/state-container.md` - corrected state-27 reachability sentence.
- `docs/evidence/phase17-attempt-12-status.md` - corrected forward-looking status with a pointer to 17-VERIFICATION.md.

## Decisions Made

- The v14 build id is `0.0.0+t64-build-v1-42a7e6fc…` from `docs/evidence/phase18-qualifying-run.json`; the oracle revision is the SHA-256 of `fixtures/phase18/contract.json` (`5ef79102…`). No value is invented.
- v14 stays out of `scripts/check-claim-wording.py` RECORDS; validation is through `scripts/check-claims.sh` and `repo.claim-wording`. The reversal condition (a future guest wording mode) is recorded in the file.
- Runner state-27 export/import support is neither implemented nor removed; only the documentation is corrected.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

- Two verification greps required exact phrases on a single line; prose wrapping was adjusted so the required strings match verbatim. No content change beyond reflowing.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- CLAIM-01 is delivered: the active claim surface is corrected and mechanically validated.
- `gov.claims.repo` and `repo.claim-wording` both pass; `sh scripts/check-claims.sh --files docs/claims/v14.md` reports `errors=0`.
- PII scan (`sh scripts/pii-scan.sh --tree`) reports `findings=0`.

---
*Phase: 18-qualification-and-claim-boundaries*
*Completed: 2026-12-10*

## Self-Check: PASSED

- FOUND: docs/claims/v14.md
- FOUND: docs/profile-limits.md
- FOUND: docs/spec/state-container.md
- FOUND: docs/evidence/phase17-attempt-12-status.md
- FOUND: a865f8a
- FOUND: 489fb1d
- FOUND: d7c507d
