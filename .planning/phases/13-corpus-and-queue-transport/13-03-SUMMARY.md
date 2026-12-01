---
phase: 13-corpus-and-queue-transport
plan: 03
subsystem: gate-and-carry-pins
tags: [inventory-selftest, carry-pins, mutants]
status: partial
requires:
  - phase: 13-corpus-and-queue-transport
    provides: plans 13-01 and 13-02 (preflight, plan lint, PHASE13_TESTS block)
provides:
  - bounded inventory selftest (18 ctest processes, asserted)
  - test_carry_pins.c with unit.core.carry.perspective-copies and unit.core.carry.video-payload
  - six carry-* mutant rows in scripts/p10-mutants.py (anchors unique; kill run NOT yet done)
actuals:
  tokens: 30000
  tasks: 3
  commits: 4
plan_head_before: 61d1f5caba7e4b55ba1d4652442f776afe714c65
plan_head_after: 432f0988416a2ef541cbf631129c62b6b4754bfe
requirements-completed: []
requirements-partial: [GATE-04, CARRY-01]
key-files:
  created: [core/tests/test_carry_pins.c]
  modified: [scripts/check-test-inventory.sh, docs/ci-reviews/LOG.md, core/CMakeLists.txt, scripts/p10-mutants.py, scripts/preflight-regexes.txt]
metrics:
  completed: 2026-12-01
---

# Phase 13 Plan 03: Bounded inventory selftest and carry-in pins

Tasks 1-3 are done and committed. Task 4 (the six-mutant `--run`) did NOT run: host load stayed 15-43 for the full 30 minute wait, so by the host-load rule the run was not started and no limit was widened. CARRY-01 is therefore partial until the run gives six KILLED lines.

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1 | 20fb4d0 | feat(13-03): bound the inventory selftest to 18 ctest processes (GATE-04) |
| 1 | 13e64d2 | docs(13-03): CI review finding F-144 on the inventory selftest before timings [skip ci] |
| 2 | 3da8d3a | test(13-03): spec-derived carry-in pins ... (CARRY-01) |
| 3 | 432f098 | test(13-03): six carry-in mutant rows with unique anchors (CARRY-01) |

## Task 1 (tracer)

RED (count assertion added before any loop change): `selftest failed: ctest processes 723, the bound is 18` (1+357 gate, 1+359 asan, 5 malformed; wall 35 s under load). GREEN after the rewrite: last line `selftest removal_controls=11 malformed_controls=5 ctest_processes=18`, wall 1.4 s. Hand check: a copy with the constant 17 fails with `ctest processes 18, the bound is 17`. The selftest fails if no adjacent prefix pair exists. `--preset gate` passes (count=359 after plan 03 names).
LOG finding F-144 appended through `scripts/ci-review.sh --log` (one row added, Runs table untouched). The old last line `test inventory selftest PASS ...` was replaced by the counter line (nothing parses it).

## Task 2

Two names registered (TIMEOUT 20, COST 0.10 and 0.60; measured 0.01 s and 0.50 s), added to PHASE13_TESTS and the preflight count row. Both ran GREEN on the clean tree at first run (400 and 69 checks): no RED is invented; the kill proof is the mutants.
Hand-derived before the first run (derivations in the source comments): all six perspective rows at both pixels, including the LOD (1,4) and (3,7) literals 3c4f, 5c47, 760f, 7507 (derivation: S=-1 and 262142 projected to -1 and 131071, difference 131072 = 2.0 texels, level 1; (3,7) S=524285 projects to 262142, texel 3). There are NO regression pins: all literals are derived and matched the emulator at first run. video-payload expectation (bytes 0 and length-1 change the digest, byte length does not, also after drain) comes from machine-contract.md.

## Task 3

Six rows added (rgba8 S/T, projection S/T, from_major, W-5). `--check-anchors` exit 0, six `carry-` rows listed, `repo.p10-mutant-anchors` passed. No production source edited.

## Task 4: NOT RUN

`scripts/p10-mutants.py --run carry-rgba8-s-floor carry-rgba8-t-floor carry-proj-s-floor carry-proj-t-floor carry-texture-from-major carry-w5-payload-digest` still to run (long, native). W-5 already fails the full gate (15 of 354 names, partly recorded pins), so its kill adds specification-derived coverage and closes no unprotected hole.

## Deviations

- Task 4 not run (host load, see above). Local preflight and ctest -L phase13 not re-run end to end after the final commit.
- check-test-inventory.sh asan preset fails locally with `missing required test: repo.plan-lint-selftest`: the asan build tree is stale (not reconfigured since plan 02); unrelated to this plan.

## Pending ORCHESTRATOR-ONLY

Push, then record hosted selftest step "after" timings (F-144 follows up). Hosted selftest change: the step no longer runs ~720 ctest processes per preset; it runs 18, expected to fall from 61/73 s macOS and 24/14 s Linux to a few seconds.

## Self-Check: PASSED (commits 20fb4d0, 13e64d2, 3da8d3a, 432f098 exist; files present)
