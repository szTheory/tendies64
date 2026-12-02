---
phase: 13-corpus-and-queue-transport
plan: 02
subsystem: gate-and-process
tags: [gate, plan-lint, preflight, bounded-run, docker-bound]
status: complete
requires:
  - phase: 13-corpus-and-queue-transport
    provides: plan 13-01 archive, reader lint and the first PHASE13_TESTS block
provides:
  - scripts/lint-plans.py with nine rules, the G5 exception parser, --close mode and a thirteen-case selftest (CTest repo.plan-lint-selftest)
  - scripts/bounded-run.py, a process-group runner with deadline (exit 124) and silence (exit 125) bounds
  - scripts/preflight.sh and scripts/preflight-regexes.txt, the one preflight for every v1.3 phase (CTest repo.preflight-selftest)
affects: [every later Phase 13-15 plan, 13-16 close record, 13-13 and 13-16 G5 exception]
actuals:
  tokens: 36000
  tasks: 4
  commits: 5
plan_head_before: d3a414d95b300db78a89639e8b23e55b3d915a1b
plan_head_after: 8db44ff97b184d0fc834daf6c3501f0de202889c
requirements-completed: [GATE-06]
tech-stack:
  added: []
  patterns: ["selftest builds only generated temporary trees; the phase directory is always an argument", "docker and gh calls bounded by a process-group runner, a skip is counted and never ok"]
key-files:
  created: [scripts/lint-plans.py, scripts/bounded-run.py, scripts/preflight.sh, scripts/preflight-regexes.txt]
  modified: [runner/CMakeLists.txt, scripts/check-test-inventory.sh, docs/ci-reviews/LOG.md, .planning/phases/13-corpus-and-queue-transport/deferred-items.md]
key-decisions:
  - "The close-record ROADMAP path is derived from the directory argument (two levels up), so the lint names no planning path."
  - "The linux-compile compile error stays a hard FAIL (plan design); only an absent, silent or image-less engine is a SKIP."
metrics:
  completed: 2026-12-01
---

# Phase 13 Plan 02: One plan lint and one preflight

`scripts/lint-plans.py` and `scripts/preflight.sh` now serve every v1.3 phase; a silent Docker gives `linux-compile SKIP (...)` within 15 s and never `ok`.

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1 | 5da7bd9 | feat(13-02): plan lint structural rules and G5 exception parser (GATE-06) |
| 2 | e70466b | feat(13-02): plan lint REQIDS, ORACLE, PRIVATE, close mode and selftest (GATE-06) |
| 3 | 936fb0e | feat(13-02): bounded runner, the one preflight and its count table (GATE-06) |
| 4 | 6097faf | feat(13-02): repo.preflight-selftest with a stub docker and the real 15 s bound (GATE-06) |
| - | 8db44ff | docs(13-02): CI review finding F-143 on the local linux-compile stage [skip ci] |

## Tracer (Task 1)

RED, before the G5 parser (the lint printed no exception; the finding is per directory, with the over-cap ids named once the parser commit added them):

```
TOTAL <phase dir>: 16 plans, the cap is 15
INITIAL <phase dir>: 16 plans without gap_closure true, the cap is 12
EXCEPTION-REFUSED <phase dir>: no G5 exception parser
plan-lint: findings=3          (exit 1)
```

GREEN after the parser: `G5 exception used: 4 plans` then `plan-lint: findings=0` (exit 0). With the line `13-16 API-08 ...` removed from a temporary copy of the record: `TOTAL`, `INITIAL (over: 13-13, 13-14, 13-15, 13-16)` and `EXCEPTION-REFUSED ...: 3 plans listed, 4 plans are over the cap`, exit 1. The committed record parsed as written; it was not amended.

## Verification

- `python3 -B scripts/lint-plans.py --selftest`: 13 case lines (5 `seed`, 3 `control`, 5 `g5`), `plan-lint selftest PASS: 13 of 13 cases`, 0.27 s. Each seed fails under its own rule (TASKS, TOTAL with INITIAL/EXCEPTION-REFUSED, REQIDS, ORACLE, PRIVATE); the requirements-partial control passes per plan and fails `--close` with REQIDS; the PENDING-and-completed control fails `--close` with REQIDS; the clean control passes plain and `--close`; the G5 accept control prints `G5 exception used: 4 plans`; the four refuse controls each carry EXCEPTION-REFUSED with their own reason text (never-cut table, max_plans, requirement not listed, plans listed).
- `grep -c test_rdp_copy scripts/lint-plans.py` prints 1 (the seed only); the oracle path set is imported from `scripts/check-rdp-oracle-authority.py`.
- Lint on this phase directory: exit 0, `G5 exception used: 4 plans`, 0.39 s including the tree PII scan; with `--base HEAD~3` also clean; `--close` here reports only the missing close record (written by plan 13-16).
- `repo.plan-lint-selftest`: Passed 0.28 s (COST 1, TIMEOUT 20). `repo.preflight-selftest`: Passed 18.25 s (COST 18, TIMEOUT 90, over 3.5 times). `ctest -N -L phase13` lists `repo.planning-readers`, `repo.plan-lint-selftest`, `repo.preflight-selftest` (3).
- `sh scripts/check-test-inventory.sh --preset gate`: `test inventory PASS preset=gate count=357`.
- `python3 -B scripts/bounded-run.py --deadline 2 -- sh -c 'sleep 30'`: `bounded-run: killed (deadline)`, exit 124 after 2 s; silence bound exit 125; no leftover process.
- `sh scripts/preflight.sh --no-replay --phase-dir <phase dir> --base HEAD`: oracle-authority, ctest-counts (15 rows, 0 mismatches), guards (reader lint with selftest, no-HLE, mutant anchors, plan lint among them), host-load, head-ci, timeout-audit, pii, linux-compile (skipped: no C change since base, ok), labels (phase13: 3 tests match the block; phase14: none), cheap (23 names) and post-gate-replay (skipped by `--no-replay`) all ok; final `[preflight] PASS`, total 12 s. A scratch regex file with one wrong count gives `count mismatch: ^repo\.rsp-no-hle$ expected 9 got 1` and `ctest-counts FAILED`. `grep -c 'PF_DOCKER_BOUND=15' scripts/preflight.sh` prints 1; `grep -c -E 'phase1[0-2]|PHASE=' scripts/preflight.sh` prints 0.
- `sh scripts/pii-scan.sh --tree`: `findings=0` before every commit; `sh scripts/check-planning-readers.sh`: `findings=0`.

### Docker bound (real run)

`repo.preflight-selftest` runs a stub docker and gh that sleep 60 s: with the bound shortened to 1 s (selftest only) the sub-run printed `linux-compile SKIP (...)` and `head-ci: unknown` in 2 s with final line `PASS (1 skip)`; a stub container that prints a heartbeat and a compile error still returns failure (not a skip); a container that prints once and goes silent is a skip after 1 s. One real run of the default 15 s bound against the stub engine took **15 s** (14 to 20 accepted; plan expectation 15 to 18). The heartbeat against a real hung engine remains untested until the first real hang; it is exercised only through stub engines.

## Deviations from Plan

### Auto-fixed Issues

None needed. Two small design choices inside the plan's latitude:

- The `--close` roadmap file is found from the directory argument (two levels up) so no planning path literal enters the lint; the selftest trees follow the same layout.
- In `--close` mode an id with a `DEFERRED` line is accepted wherever the plan text speaks of `PENDING` for the partial-only rule (a recorded deferral), and an id with a `CLOSED` line that is still partial-only is reported once (rule c), not twice.

### Orchestrator note: linux-compile finding (not fixed)

`sh scripts/preflight.sh` without `--base HEAD` fails at `linux-compile`: `runner/tests/test_state_runner.c:2531` `-Werror=format-truncation` under the act image's aarch64 Ubuntu cc 13.3.0. Checked as requested: (1) the same failure occurs on a scratch `git archive` copy of the head before Phase 13 (the source is byte-identical and unchanged since Phase 11); (2) the last hosted gate-linux run recorded in `docs/ci-reviews/LOG.md` on this source (run 45937541960, x86_64 gcc 13.3, success) compiled the file green. So the cause is the container architecture, not the source or compiler version. The plan design says a compile error still FAILS and gives no way to label a unit non-hosted-equivalent, so the stage stays strict. I did not edit the test source. Recorded as CI-review finding F-143 (commit 8db44ff, `declined`, no source edit) and in `deferred-items.md`. Local verification of this plan used `--base HEAD` (the stage then reports "skipped: no C change since BASE" and `ok`).

## Pending ORCHESTRATOR-ONLY items

- Decide how the `linux-compile` stage should treat that unit (portable fix of the 128-byte format buffer as a numbered plan if wanted, a per-unit allowance in the preflight, or an x86_64 container); until then any plan that changes C or CMake files must verify with `--base HEAD` or an explicit base after commit.
- No push, hosted run or cold measurement was done by this plan.

## Notes for later plans

- Each plan appends its rows to `scripts/preflight-regexes.txt` and its names to `PHASE13_TESTS`; the `labels` step compares each block with `ctest -N -L phaseNN`.
- `scripts/lint-plans.py --close` expects one `*-CLOSE.md` in the phase directory (lines `PENDING|CLOSED|DEFERRED: ID - text`) and the ROADMAP phase block two directory levels above it; plan 13-16 writes the record. GATE-04 (plans 03, 13) and UCODE-02 (plans 05, 13) must sit under `requirements-partial` in those SUMMARYs.
- The per-plan REQIDS rule now runs on every SUMMARY of this directory: a SUMMARY that lists a plan's requirement in neither `requirements-completed` nor `requirements-partial` turns the preflight red.

## Known Stubs

None.

## Threat Flags

None.

## Self-Check: PASSED

Commits 5da7bd9, e70466b, 936fb0e, 6097faf and 8db44ff are ancestors of HEAD; scripts/lint-plans.py, scripts/bounded-run.py, scripts/preflight.sh and scripts/preflight-regexes.txt exist.
