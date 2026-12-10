---
phase: 16-audited-guest-build-and-first-run
plan: "05"
subsystem: testing
tags: [digest-sweep, strict-roster, rights-cleared-fixtures, portable-evidence]

requires:
  - phase: 15-rdpq-command-stream-and-close
    provides: Tested Phase 15 base and archived prior-profile registry evidence
provides:
  - Exact sorted 29-ID Phase 15 roster for symmetric baseline checks
  - Strict digest-sweep mode with per-profile public digest and admission requirements
  - Portable Phase 16 baseline evidence and reusable Phase 18 rerun command
affects: [phase-17, phase-18, verification]

actuals:
  tokens: 24256
  tasks: 2
  commits: 4
commits: 4
plan_head_before: 5a6b0ff64a7a1992da8f82b58c7c1796aee78693
plan_head_after: cabc181a5ddd0cccd9d30aaa7a007b2453233781

tech-stack:
  added: []
  patterns: [opt-in strict roster validation, private invocation receipts, portable evidence projection]

key-files:
  created:
    - docs/evidence/phase16-prior-profile-roster.txt
    - docs/evidence/phase16-prior-sweep.json
  modified:
    - scripts/digest-sweep.py
    - tools/digest-sweep/t64_digest_sweep.c

key-decisions:
  - "Keep the full Phase 15 roster fixed at 29 IDs; incomplete admission remains a W2 stop condition."
  - "Keep strict roster mode opt-in so historical legacy sweep behavior remains available."
  - "Retain private raw outputs and the receipt while pruning copied build and fixture scratch."

patterns-established:
  - "Strict comparison binds each roster ID to both its public profile digest and an admitted tick-zero digest witness on each tree."
  - "Portable evidence records hashes and relative paths; machine-local logs stay private and ignored."

requirements-completed: [GATE-07]
coverage:
  - id: D1
    description: "The full Phase 15 roster is compared symmetrically with actual profile and admission witnesses on both trees."
    requirement: GATE-07
    verification:
      - kind: integration
        ref: "python3 -B scripts/digest-sweep.py --base 00fd12eabc26a86b1166d5126ff9a836f43cbf53 --head HEAD --roster docs/evidence/phase16-prior-profile-roster.txt --receipt build/phase16/sweep/run-20261205T011634Z-9275/receipt.json"
        status: pass
    human_judgment: false
  - id: D2
    description: "Negative controls reject incomplete or substituted coverage and the retained portable receipt binds the actual baseline artifacts."
    requirement: GATE-07
    verification:
      - kind: integration
        ref: "python3 -B scripts/digest-sweep.py --selftest-roster"
        status: pass
      - kind: integration
        ref: "python3 -B scripts/digest-sweep.py --portable-from build/phase16/sweep/run-20261205T011634Z-9275/receipt.json"
        status: pass
    human_judgment: false

metrics:
  duration: 32min
  completed: 2026-12-05
status: complete
---

# Phase 16 Plan 05: Prior Profile Digest Sweep Summary

**A strict two-tree baseline now proves matching coverage for all 29 Phase 15 profiles and retains portable evidence for Phase 18.**

## Performance

- **Duration:** 32 minutes
- **Started:** 2026-12-05T01:03:28Z
- **Completed:** 2026-12-05T01:35:50Z
- **Tasks:** 2
- **Files modified:** 5

## Accomplishments

- Bound the sorted roster to the Phase 15 base commit `00fd12eabc26a86b1166d5126ff9a836f43cbf53` and the archived registry evidence. It retains all 29 IDs, including the four descriptor-14 si-v3 profiles.
- Ran both source trees against the same ten manifest-pinned, rights-cleared file fixtures and the authored in-memory candidate. Each tree produced 29 public profile digests and 29 admitted-ROM tick-zero digest witnesses. The comparison had 2,763 shared lines, zero differences, and zero head-only lines.
- Added opt-in strict roster parsing, exact symmetric registry checks, receipt validation, mutation and coverage controls, and a portable evidence projection. Legacy sweep behavior remains available.
- Retained the private receipt and raw logs at `build/phase16/sweep/run-20261205T011634Z-9275/` with normalized `sweep.txt` outputs. Their hashes match the portable record. Pruned copied source/build trees, probe executables, fixture snapshots, and task scratch. The invocation directory remains mode 700 and the receipt mode 600.
- The portable record includes the exact source commits and tree IDs, fixture manifest and snapshot digests, tool and build identities, per-ID coverage, and a copyable Phase 18 rerun command. The tree PII scan passed with zero findings.

## Task Commits

1. **Task 1 RED control:** `42729dc` — explicit roster parser failure control.
2. **Task 1 implementation:** `dfdc466` — strict prior-profile digest comparison and frozen roster.
3. **Task 2 RED control:** `4c8004f` — reject mutated fixture pins.
4. **Task 2 implementation:** `cabc181` — validate roster evidence and retain portable sweep.

## Files Created/Modified

- [phase16-prior-profile-roster.txt](../../../docs/evidence/phase16-prior-profile-roster.txt) — exact sorted 29-ID Phase 15 registry.
- [phase16-prior-sweep.json](../../../docs/evidence/phase16-prior-sweep.json) — portable baseline receipt and per-tree coverage evidence.
- [digest-sweep.py](../../../scripts/digest-sweep.py) — strict mode, controls, receipt validation, and portable projection.
- [t64_digest_sweep.c](../../../tools/digest-sweep/t64_digest_sweep.c) — strict-mode public profile digest output and authored candidate identity.

## Decisions Made

- Keep the 29-ID denominator fixed. Any missing ID or fixture admission prevents W2 from closing; no roster reduction is permitted.
- Keep strict mode explicit, preserving historical default behavior for prior sweep callers.
- Keep raw outputs and receipt private while publishing only relative paths and cryptographic identities in the portable evidence.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking issue] Restored a missing base-registry ID in the roster**
- **Found during:** Task 1 preflight
- **Issue:** The initial roster transcription omitted `ntsc-cart-4m-openipl3-rdram-b-t1-v1`.
- **Fix:** Compared against the pinned base registry and archived verification, then retained the missing ID in the exact 29-ID roster.
- **Files modified:** `docs/evidence/phase16-prior-profile-roster.txt`
- **Verification:** Strict exact-set check and actual two-tree run passed with all 29 IDs.
- **Committed in:** `dfdc466`.

**2. [Rule 3 - Blocking issue] Matched the RDP fill fixture to its manifest ID**
- **Found during:** Task 1 fixture preflight
- **Issue:** A fixture label used during preflight did not match the existing manifest key `rdp-fill`.
- **Fix:** Used the manifest's pinned ID and retained its existing rights and digest checks.
- **Files modified:** `scripts/digest-sweep.py`
- **Verification:** The shared fixture snapshot and strict actual sweep passed.
- **Committed in:** `dfdc466`.

**3. [Rule 1 - Bug] Canonicalized raw observations before portable witness validation**
- **Found during:** Task 2 receipt projection
- **Issue:** Raw output ordering could select a different valid admission row than the actual sweep's sorted-output semantics.
- **Fix:** Sort and canonicalize receipt output before deriving portable per-ID witnesses.
- **Files modified:** `scripts/digest-sweep.py`
- **Verification:** Portable projection revalidated the private receipt, raw output, normalized output, and exact coverage.
- **Committed in:** `cabc181`.

**Total deviations:** 3 auto-fixed (2 blocking preflight corrections, 1 validation bug).
**Impact on plan:** These corrections preserve the required roster and fixture identities; no scope or rights boundary changed.

## Issues Encountered

The OS denied process-table inspection. The synchronous sweep process had already exited successfully, and its build tree and executable were removed during targeted cleanup.

## User Setup Required

None. No external service configuration is required.

## Next Phase Readiness

Phase 18 can rerun the same 29-ID baseline with the recorded command and allow a head registry superset. Phase 17 descriptor ownership remains separate. No guest build, supervisor attempt, hosted run, ROM download, third-party clone, or root manifest change was performed.

---
*Phase: 16-audited-guest-build-and-first-run*
*Completed: 2026-12-05*

## Self-Check: PASSED

The summary file and all four task commits were verified after writing. Portable evidence, retained private artifact hashes, and the zero-finding tree PII scan were also rechecked.
