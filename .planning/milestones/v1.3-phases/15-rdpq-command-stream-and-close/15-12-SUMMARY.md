---
phase: 15-rdpq-command-stream-and-close
plan: 12
subsystem: governance
tags: [review, close, gate-05, vid-10, carry-02, ver-08, hosted-evidence, ci-log]
status: complete
requires:
  - phase: 15-rdpq-command-stream-and-close
    provides: the final code head 00fd12e (15-11), every behaviour plan (15-01 to 15-09, 15-13), CARRY-02 and VER-08 (15-10), and the orchestrator's warm push run and cold dispatch run
provides:
  - .planning/phases/15-rdpq-command-stream-and-close/15-REVIEW-close.md (independent review, hosted evidence, findings R-1 to R-7, verdict 'no real defect')
  - docs/ci-reviews/LOG.md Runs rows of 46957537078 and 46959472723 and finding F-147
  - .planning/phases/15-rdpq-command-stream-and-close/15-CLOSE.md (one CLOSED line per Phase 15 id, final-head proof, timings, limits, orchestrator ticks)
affects: [phase-15-close, milestone-v1.3-audit]
actuals:
  tokens: 11600
  tasks: 4
  commits: 3
plan_head_before: 7d44064f05a1e4a9b79bb8a1d38defb08c5aa3df
plan_head_after: adeae1be629e92571eb5e0916f3b83219e9f4c57
requirements-completed: [VID-08, VID-09, VID-10, VER-08, GATE-05, CARRY-02]
requirements-partial: []
key-files:
  created: [.planning/phases/15-rdpq-command-stream-and-close/15-REVIEW-close.md, .planning/phases/15-rdpq-command-stream-and-close/15-CLOSE.md]
  modified: [docs/ci-reviews/LOG.md]
key-decisions:
  - "GATE-05 CLOSED: cold dispatch run 46959472723, gate-macos job 20:06:00Z to 20:17:29Z = 689 s against 750 s, with 'Cache not found for input keys: binutils-macOS-ARM64-' at 20:06:07Z and 'Cache saved with key' at 20:17:21Z; both jobs success, 452 of 452."
  - "The hosted runs ran head 7d44064, not the literal final code head 00fd12e; git diff --stat 00fd12e 7d44064 lists three .planning files only, so the measured tree equals the final code head in every code file (review R-3, F-142 precedent)."
  - "Commit 22f0471 accepted as a derived correction with a stated limit (R-1): the family composite-guest window bytes are compared by no test after the first video packet; the composite guest draws nothing on the family."
  - "Claims build id: the final head differs from 9f0af86 in no build-id input; the clone build of 00fd12e embeds t64-build-v1-96ec99e7...addcf, equal to docs/claims/v13.md."
  - "Verdict: no real defect; no numbered fix plan, no new final head, no new cold run."
deviations:
  - "[Head equality] The plan's truth asks the dispatch run's head to equal the '- Final code head:' line. The orchestrator pushed the final head with its planning commits, so both runs ran 7d44064. The record names the real run head on the decisive line and proves code identity (R-3). GATE-05 is CLOSED on that basis, as the orchestrator directed."
  - "[Task 1 verify] The verify re-runs the full gate in the clone. The gate was run once (exit 0, 137 s, 452 of 452) and its result recorded, instead of running it a second time."
  - "[Ledger count] The plan names 28 triangle rows. The ledger has 30 VID-10 rows: the 28 per-PC rows plus two RESEARCH rows (VSAR raw slices, VMOV accumulator). All 30 are closed, and the record says so."
  - "[Trailer] Commits end with 'Co-Authored-By: Claude Opus 5.5', the model that ran this plan, as in plans 15-10 and 15-11. The executor brief asks for 'Claude Sonnet 5.5'."
verification:
  - "Task 1: clone gate at 00fd12e (load 2.44): '[gate] PASS', total 137 s, 452 of 452. All eight ancestry pairs failed swapped (exit 1) and passed in the right order (exit 0). The seven expectation files each have one commit. The three refreshes are isolated (3/3, 1/1, 1/1 numstat). The five hand controls each gave exactly one finding naming their body, and the restore gave 0. 30 VID-10 rows are closed. Mixer rows are unchanged except the adjudicated four, and the LTV row is byte-equal. The qtri records were byte-equal across two runs. Sweep: 2362 shared lines, 0 differences, 370 head-only lines."
  - "Task 2: eight checks PASS (COST and TIMEOUT, HR, SECURITY 70/59 ids with 28/35 DEFERRED, claims and build id, zero provisional rows plus the closed-list control, six perf-baseline citations, final-head proof, rights/PII/corpus/oracle/header). The named ctest set in the clone passed 10 of 10. pii-scan --tree: findings=0."
  - "Task 3: four job logs read. The cold gate-macos line is in the record, and the LOG diff adds 3 lines and removes 0 (through scripts/ci-review.sh). The Task 3 verify passes: git diff --name-only 00fd12e HEAD lists .planning files and docs/ci-reviews/LOG.md only."
  - "Task 4 RED, before the file existed: 'ugrep: warning: ...15-CLOSE.md: No such file or directory' and rc=1. GREEN: both verify blocks pass, and 'plan-lint: findings=0' (plain lint, without --close)."
  - "Preflight --no-replay --base HEAD --phase-dir: '[preflight] PASS' (75 s). linux-compile was skipped (no C change since BASE). ucode-linux-preprocess was skipped (no ucode change). post-gate-replay was skipped (--no-replay). The digest sweep is ok (2362 shared lines), and pii ok on the tree and on 3 commits."
---

# Phase 15 Plan 12: Phase 15 close review and close record Summary

The independent review found no real defect at the final code head 00fd12e. In a history-keeping clone the full gate
passed (452 of 452). The VID-10 expectations-first ancestry held when tested swapped-then-right. The three seal
refreshes are isolated, and each of their five controls fails by hand. The carry-ins, claims and provisional-id close
all pass their checks. The hosted pair of head 7d44064 (code of 00fd12e) is green on both jobs. The cold gate-macos job
took 689 s against 750 s and has the Cache not found line, so GATE-05 is CLOSED. 15-CLOSE.md holds a CLOSED line for
each of the six Phase 15 ids.

## Commits

| Task | Commit | What |
|------|--------|------|
| 1-2 | 7b3e40d | 15-REVIEW-close.md: clone gate, VID-10 ancestry, seals, ledger, tier, Task 2 checks, findings, verdict |
| 3 | 6c62623 | hosted evidence section; LOG Runs rows of 46957537078 and 46959472723 and F-147 (scripts/ci-review.sh) |
| 4 | adeae1b | 15-CLOSE.md |

## Close status per id

| Id | State | Decisive evidence |
|----|-------|-------------------|
| VID-08 | CLOSED | 9 counted names green on both jobs of runs 46959472723 and 46957537078 |
| VID-09 | CLOSED | 8 counted names green on both jobs |
| VID-10 | CLOSED (not cut) | 12 counted names green on both jobs, plus the clone review of ancestry, seals and ledger |
| VER-08 | CLOSED | repo.claim-wording and gov.claims.repo green on both jobs; the build id is unchanged since 9f0af86 |
| GATE-05 | CLOSED | cold gate-macos 689 s against 750 s, run 46959472723, Cache not found line present |
| CARRY-02 | CLOSED | three COST names, HR names green; 11/12-SECURITY secured; 63 ids DEFERRED verification, never counted as verified |

## Review findings (none needs a fix plan)

- R-1 22f0471: a derived correction with a stated limit. The family composite-guest video is uncompared.
- R-2: the family span rule covers Z, shade and texture triangles, but only edge-only packets are derived. This is a
  stated limit.
- R-3: the run head is 7d44064, not 00fd12e, and the two trees differ only in planning files. Accepted.
- R-4: the triangle-run.md history and tier text are accurate.
- R-5 and R-6: dated text (profile-limits "behavior arrives in Phase 15", the 86 'provisional' lines). Accepted.
- R-7: the 8 pre-existing macOS ld duplicate-library lines, and API step records with empty conclusions. Accepted.

## For the orchestrator

- Push the three plan commits and the SUMMARY commit. They are planning, LOG and records only, so no cold run is
  needed.
- Close step: move each CLOSED id from requirements-partial to requirements-completed in the owning SUMMARYs listed in
  15-CLOSE.md, including this SUMMARY. Then tick REQUIREMENTS.md (the six ids, traceability Complete) and ROADMAP.md
  (the Phase 15 row and plans 15-01 to 15-13). Then run
  `python3 -B scripts/lint-plans.py --phase-dir .planning/phases/15-rdpq-command-stream-and-close --close`.
- Optional, for a later milestone: a positive family check of the composite window (R-1), and a doc touch of the dated
  wording (R-5, R-6). Neither is needed for the close.

## Self-Check: PASSED

- FOUND: 15-REVIEW-close.md, 15-CLOSE.md, the docs/ci-reviews/LOG.md rows (46957537078, 46959472723, F-147)
- FOUND commits: 7b3e40d, 6c62623, adeae1b (all ancestors of HEAD)
