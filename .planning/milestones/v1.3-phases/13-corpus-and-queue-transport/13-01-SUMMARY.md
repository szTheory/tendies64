---
phase: 13-corpus-and-queue-transport
plan: 01
subsystem: gate-and-process
tags: [gate, planning-archive, lint, ctest-inventory]
status: complete
requires:
  - phase: 12-minimal-host-playable-homebrew-and-final-bind
    provides: closed qualifiers and PIN-IMPACT records that live scripts read by path
provides:
  - Phase 10-12 records archived under .planning/milestones/v1.2-phases (162 files, one commit, all readers re-pointed)
  - scripts/check-planning-readers.sh and CTest repo.planning-readers (five seeded reader styles, clean control, allowlist table)
  - first PHASE13_TESTS inventory block and the phase13 label
affects: [13-02, 13-03, API-08 qualifier edits, every later Phase 13-15 plan]
actuals:
  tokens: 4000
  tasks: 3
  commits: 3
plan_head_before: e63e2fbcd01ca3bd828c6741819cf74ae35d4af9
plan_head_after: 7b95d51420d9ccf6703f258b9d8aad2402ea30c2
requirements-completed: [GATE-03]
tech-stack:
  added: []
  patterns: ["lint patterns assembled from fragments so the script never matches itself", "exact-path allowlist tables edited only with review"]
key-files:
  created: [scripts/check-planning-readers.sh, .planning/phases/13-corpus-and-queue-transport/deferred-items.md]
  modified: [scripts/check-consumer-literals.py, scripts/qualify-phase10.py, scripts/qualify-phase11.py, scripts/qualify-phase12.py, scripts/check-api07-evaluation.sh, scripts/check-rsp-evidence.py, scripts/tests/test_rsp_evidence.py, .planning/ROADMAP.md, .planning/AUTONOMY.md, runner/CMakeLists.txt, scripts/check-test-inventory.sh, .planning/STATE.md]
key-decisions:
  - "Decoy-path exemption: scripts/tests/test_rsp_evidence.py is named by exact path in the lint (DECOY_OK) because it builds the old live-phases location inside a temporary tree to prove it is ignored; it reads nothing."
  - "A bare star exclusion pattern (case arm in scripts/check-claims.sh) is not a tree walk; the glob rule requires the star to continue into a further path part."
metrics:
  completed: 2026-12-01
---

# Phase 13 Plan 01: Archive the v1.2 phase records and lint new readers

The Phase 10-12 directories now live in `.planning/milestones/v1.2-phases/`, every live reader points there from the same commit, and `repo.planning-readers` rejects any new reader of the planning directory.

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1 | 5606c2b | chore(gate): archive v1.2 phases and re-point readers (GATE-03) |
| 2 | db16753 | feat(gate): reject new readers of the planning directory (GATE-03) |
| 3 | 7b95d51 | docs(13-01): record archive move and reader lint in STATE (GATE-03) |

`git show --name-status --format= 5606c2b`: 162 rename entries (R100) plus 9 modify entries (the four qualifier and literal files, `check-api07-evaluation.sh`, `check-rsp-evidence.py`, `test_rsp_evidence.py`, ROADMAP.md, AUTONOMY.md). `git show --stat --format= 5606c2b -- tools/rights fixtures/manifest.json scripts/check-rdp-oracle-authority.py` prints nothing.

## Verification

- Baseline (before the move): the 11-name selection, 11/11 passed.
- RED (bare move, nothing re-pointed): 7/11 passed; exactly `installed.consumer.literals` (missing file: the Phase 10 PIN-IMPACT record at the old path), `harness.phase10-qualification`, `harness.phase11-qualification` and `harness.phase12-qualification` failed.
- RED of the rewritten `test_owned_tables_survive_milestone_archive` against the old checker: `Refusal: evidence is missing or inconsistent` at the decoy assertion (the old checker counts the live-phases decoy plus the archive as two matches and refuses). Only that method was run; the whole-file selftest failure noted in the plan was not investigated.
- GREEN after the re-points: 11/11. After Task 2: 12/12 (the 11 plus `repo.planning-readers`).
- `ctest -N -L phase13` lists exactly `repo.planning-readers`; COST 3.66 and literal TIMEOUT 20 (measured 3.1-3.7 s under host load above 8, so the figure is an upper bound).
- `sh scripts/check-planning-readers.sh --with-selftest`: `files=669 findings=0`, then five `seed` lines (SLASH, SEGMENTS, COMMA, TREE-WALK, ARCHIVE-READ, one rule id each) and one `control` line.
- `sh scripts/check-test-inventory.sh --preset gate`: `test inventory PASS preset=gate count=355`; selftest PASS (removal_controls=712, malformed_controls=5).
- `sh scripts/gate.sh`: `[gate] PASS`, total 277 s (ctest 187 s, core-lint 22 s), host load 7 at start.
- GSD lookup `init.phase-op 12`: `phase_found: true`, `phase_dir` ends `.planning/milestones/v1.2-phases/12-minimal-host-playable-homebrew-and-final-bind`. The installed GSD resolves the archive; no repair needed.
- `sh scripts/pii-scan.sh --tree`: `findings=0` before each commit.
- `git ls-files .planning/phases` holds only `.planning/phases/13-` paths; the archive tracks 162 files.
- `sh scripts/preflight-phase12.sh --no-replay`: oracle-authority, ctest-counts, abi-cheap, host-cheap, guards, head-ci and timeout-audit all ok; `linux-compile` FAILED (see Deferred Issues). The host-load line warned 53.76 for the 1-minute load.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Glob rule matched a bare exclusion pattern**
- **Found during:** Task 2, first scan of the real tree
- **Issue:** `scripts/check-claims.sh:714` has a case arm that skips planning files (it excludes, not reads); the first draft of the glob rule flagged it.
- **Fix:** the glob rule now requires the star to continue into a further path part; the file is not exempted.
- **Files modified:** scripts/check-planning-readers.sh

**2. [Rule 2 - Missing critical] Exact-path exemption for the decoy test line**
- **Found during:** Task 2, first scan of the real tree
- **Issue:** the rewritten test must name the old live-phases location to prove the checker ignores it; the lint flagged that line.
- **Fix:** `DECOY_OK` literal table (one exact path) skips only the three PHASES rules for that file.
- **Files modified:** scripts/check-planning-readers.sh

### Authority deviations

The plan marks Task 3's STATE.md edit as an explicit exception to the no-STATE-edit rule; one decision line was added and committed alone (7b95d51). No `gsd-tools state` or `roadmap` helper was run.

## Deferred Issues

`sh scripts/preflight-phase12.sh --no-replay` fails its `linux-compile` stage: `runner/tests/test_state_runner.c:2531` hits `-Werror=format-truncation` under the Ubuntu container compiler. The file is not touched by this plan; the stage ran because `runner/CMakeLists.txt` changed since the preflight base. Pre-existing; recorded in `deferred-items.md`. The local gate and the hosted pair at the prior head are unaffected by it.

## Pending ORCHESTRATOR-ONLY items

- After the next push, confirm hosted gate-macos and gate-linux are green for this head (the hosted pair has not run after the move).
- Decide whether the preflight `linux-compile` finding above needs a fix before 13-02 starts using `scripts/preflight.sh`.

## Notes for later plans

- Any new archive path or a new reader needs a reviewed edit of the two literal tables (ALLOW, DECOY_OK) in scripts/check-planning-readers.sh; Phase 13 plan and record files must be reached only by tooling that does not name the planning phases path.
- Later plans append names to the PHASE13_TESTS block (closing quote on the last name) and carry the `phase13` label, a COST and a literal TIMEOUT.
- The lint builds its patterns from fragments; do not paste the rule patterns into any scanned file.

## Known Stubs

None.

## Threat Flags

None.

## Self-Check: PASSED

Commits 5606c2b, db16753 and 7b95d51 are ancestors of HEAD; scripts/check-planning-readers.sh, the archive directory and the PHASE13_TESTS block exist.
