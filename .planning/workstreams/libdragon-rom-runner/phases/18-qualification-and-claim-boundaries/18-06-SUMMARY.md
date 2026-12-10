---
phase: 18-qualification-and-claim-boundaries
plan: 06
subsystem: evidence
tags: [n64, qualification, independent-review, negative-controls, continuity, sanitizer, qual-01, qual-02]
requires:
  - phase: 18-qualification-and-claim-boundaries
    provides: eight-class control map (18-03), before 29-ID continuity sweep (18-04), changed-path sanitizer subset (18-05)
  - phase: 17-exact-rom-boot-and-bounded-result
    provides: production v1 supervisor lifecycle controls and sealed prior receipts
provides:
  - Independent PASS review of the eight QUAL-01 classes and the guest-bound timeout
  - Independent confirmation of the 29/0/0 before sweep and untouched Phase 17 receipt
  - Independent 13/13 sanitizer replay with a working detection control
affects: [18-qualification-and-claim-boundaries]
actuals:
  tokens: 9600
  tasks: 2
  commits: 2
tech-stack:
  added: []
  patterns:
    - Re-run the exact committed-tree build lanes a hard-coded harness reads instead of an unused scratch extraction
    - Re-read archived outer reports rather than trusting a green suite exit code
key-files:
  created:
    - docs/evidence/phase18-review-wave-2.md
  modified: []
key-decisions:
  - "Review the exact lanes the committed harnesses read (build/phase17/local, build/phase17/native, build/asan-phase18) instead of a scratch clone, because runner/tests/test_phase17_controls.py hard-codes repository-root build paths."
  - "Treat the two control-id naming differences between the inventory and the exercised map as naming, not coverage, because the eight observed outcome classes are identical."
  - "Record the replay's measured times alongside the producing run's recorded cost; host-load spread does not invalidate a measured subset cost that is not the full lane."
requirements-completed: [QUAL-01]
coverage:
  - id: D1
    description: "All eight QUAL-01 classes reach their intended class through an exercised control, none yields a pass, and the guest-bound row is timeout at the bound and non-qualifying."
    requirement: QUAL-01
    verification:
      - kind: integration
        ref: "build/phase17/local admission-only + lifecycle-only suites re-run; fresh archived outer.json re-read"
        status: pass
    human_judgment: false
  - id: D2
    description: "The before sweep covers 29 roster IDs with 0 changed old profiles and 0 differences, and the Phase 16/17 receipts are byte-identical to HEAD."
    requirement: QUAL-02
    verification:
      - kind: integration
        ref: "docs/evidence/phase18-before-sweep.json assertions plus shasum of docs/evidence/phase16-prior-sweep.json"
        status: pass
    human_judgment: false
  - id: D3
    description: "The sanitizer lane enables the Phase 17 local build, the 13-name subset passes 13/13, and the detection control recognizes the seeded fault."
    requirement: QUAL-02
    verification:
      - kind: integration
        ref: "cmake --preset asan-phase18; ctest 13-name regex; sh scripts/expect-sanitizer.sh build/asan-phase18/core/sanitizer_fault"
        status: pass
    human_judgment: false
duration: ~15min
completed: 2026-12-10
status: complete
plan_head_before: 90222ceb9795388439c2714e76cd69c778c5283b
plan_head_after: c945dc9e0552c87a3c35c30b84536f4d6bc8e0e2
commits: 2
---

# Phase 18 Plan 06: Independent wave-2 review Summary

**An independent PASS review confirms eight non-pass QUAL-01 controls (including the guest-bound timeout), a 29-ID/0-changed/0-difference before sweep with intact Phase 17 receipts, and a 13/13 sanitizer subset with a working detection control.**

## Performance

- **Duration:** ~15 min
- **Started:** 2026-12-10T21:47Z
- **Completed:** 2026-12-10T22:05Z
- **Tasks:** 2
- **Files created/modified:** 1

## Accomplishments

- Re-hashed `docs/evidence/phase18-controls.json` and `fixtures/phase18/case-inventory.json` against HEAD; both match, and the eight inventory classes map one-to-one to eight control records with no pass.
- Rebuilt the reviewed tree's `build/phase17/local` and `build/phase17/native` lanes with `-DT64_WERROR=ON`, wrote the canonical 54-byte input schedule, and re-ran the admission-only and lifecycle-only suites.
- Re-read the fresh archived `outer.json` reports: all 13 admission cases are `refused`; the lifecycle rows match their intended classes; the guest-bound row is `timeout`/`guest-bound` at 64/64 ticks, `completion` null, `qualifying` false.
- Confirmed the before sweep is 29 legacy profiles, 0 changed old profiles, 0 differences, from `00fd12e…` to `c07a452…`; `docs/evidence/phase16-prior-sweep.json` and `phase17-prior-sweep.json` are byte-identical to HEAD.
- Rebuilt `build/asan-phase18` with `T64_ENABLE_PHASE17_LOCAL=ON`, re-ran the exact 13-name regex (13/13, `runner.phase17-observe` included), and re-ran the detection control (exit 0).
- Committed `docs/evidence/phase18-review-wave-2.md` with one explicit `Verdict: PASS`; PII, rights, and provenance scans are clean.

## Task Commits

1. **Task 1: Review the eight-class controls and the guest-bound timeout** — `b4b128b` (docs)
2. **Task 2: Review the continuity and sanitizer evidence and record the verdict** — `c945dc9` (docs)

## Files Created/Modified

- `docs/evidence/phase18-review-wave-2.md` — independent review with commands, observed values, and one PASS verdict.

## Decisions Made

- The review used the exact committed-tree build lanes rather than a scratch clone, because the control harness hard-codes repository-root `build/phase17/...` paths; a scratch tree would not be what the harness reads.
- Two inventory/control-id naming differences (guest-failure and admission-refusal) were classified as naming, not coverage gaps, because the observed outcome classes are identical.
- The replay's measured subset time (6.46 s) and detection time (0.28 s) are recorded next to the producing run's cost; both are subset costs, never the ~44-45 s full lane.

## Deviations from Plan

### Process deviation (documented, plan-directed)

**1. No scratch clone**

- **Found during:** Plan setup.
- **Issue:** The wave-1 review pattern used `git archive HEAD` into an ignored scratch tree. Plan 18-06 explicitly says not to extract a separate scratch tree that the harness does not read, and `runner/tests/test_phase17_controls.py` hard-codes `build/phase17/local` and `build/phase17/native`.
- **Fix:** Built and ran those exact lanes in the reviewed working tree; source identity is pinned by the reviewed HEAD and the controls/inventory hashes.
- **Files modified:** none (build/ is ignored).
- **Verification:** Both suites and the 13-name subset passed on the rebuilt lanes.
- **Impact:** None on the review's independence for file content; it strengthens that the exercised binaries are the ones the committed harness selects.

## Issues Encountered

None. Host load was 4.27 on entry, below the 8 ceiling; no limit was widened and no run was repeated.

## Known Stubs

None.

## Threat Flags

None — review-only; no new network, auth, guest, or publication surface. The Phase 16/17 receipt tampering check (T-18-14) passed byte-identical.

## Verification Results

- Controls map: 8 classes, exact inventory set, no `pass`, controls/inventory hashes equal to HEAD.
- Admission-only: exit 0, 13/13 archived cases `refused`.
- Lifecycle-only: exit 0, 33.42 s; fresh outer reports match the intended class for all ten modes.
- Guest-bound: `timeout`, `guest-bound`, `progress.guest_ticks` 64 == `limits.guest_ticks` 64, `completion` null, `qualifying` false.
- Before sweep: `legacy_profiles` 29, `changed_old_profiles` 0, `comparison.differences` 0, fixed base/head; Phase 16 receipt `ac10c43…` and Phase 17 receipt `34b41ee…` byte-identical to HEAD.
- Sanitizer: lane `T64_ENABLE_PHASE17_LOCAL=ON`, subset 13/13 in 6.46 s replayed, detection control exit 0.
- Scans: `pii-scan --tree` findings 0; `rights-scan --tree` findings 0; `check-provenance.sh` errors 0.

## Next Phase Readiness

- The controls, before sweep, and sanitizer evidence are independently reviewed with no blocker.
- QUAL-02 remains open: the after sweep, receipt, and hosted checks are later plans; this review does not mark it complete.
- No guest, emulator, hosted run, push, tag, or release was performed.

---

*Phase: 18-qualification-and-claim-boundaries*
*Completed: 2026-12-10*

## Self-Check: PASSED

- FOUND: docs/evidence/phase18-review-wave-2.md
- FOUND: .planning/phases/18-qualification-and-claim-boundaries/18-06-SUMMARY.md
- FOUND: b4b128b
- FOUND: c945dc9
