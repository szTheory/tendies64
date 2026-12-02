---
phase: 13-corpus-and-queue-transport
plan: 07
subsystem: abi
tags: [abi, scratch-seed, qualifier-decoupling, handshake]
status: complete
requires:
  - phase: 13-corpus-and-queue-transport
    provides: plan 13-01 GATE-03 re-point of the two qualifier tests
provides:
  - scripts/abi11-scratch-seed.sh (throwaway ABI 1.1 seed builder, prints "seed ready")
  - Phase 11 and Phase 12 qualifier tests that read scratch freeze records only
  - explicit major-0 old-major controls in the handshake test and the installed consumer
affects: [13-09, 13-16]
actuals:
  tokens: 30000
  tasks: 3
  commits: 3
plan_head_before: 85f946079dca0a8d6eac66b44d35a2b418e53f8a
plan_head_after: c5264c0bddee612e97679d2f33d581f1fe9262a2
requirements-completed: []
requirements-partial: [API-08]
key-files:
  created: [scripts/abi11-scratch-seed.sh]
  modified: [scripts/tests/test_phase11_qualification.py, scripts/tests/test_phase12_qualification.py, core/tests/test_api_struct_size.c, tests/installed-consumer/ops.c]
key-decisions:
  - "API-08 stays partial: the bump itself, the version pins and the record row are plan 13-09; the closure check is plan 16."
  - "The seed supports ABI11_SEED_OVERLAY=1 (working-tree edits of tracked files on top of the HEAD copy) so a change can be proven before it is committed; the default is a pure HEAD copy."
---

# Phase 13 Plan 07: ABI 1.1 scratch seed and decoupling Summary

Four of the eight gate names that fail on an ABI 1.1 build no longer pin the live 1.0 record or the minor:
both qualifier tests read hermetic scratch records, and the two old-major handshake controls use an explicit
major-0 request. A repeatable scratch seed proves it.

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1 | 6b9fa51 | test(13-07): scratch ABI 1.1 seed helper; eight names red on the seed |
| 2 | ac6f13e | test(13-07): qualifier tests use scratch freeze records only |
| 3 | c5264c0 | test(13-07): old-major handshake controls use an explicit major-0 request |

## Task 1: the seed and the RED (HEAD 85f9460, before any test edit)

`sh scripts/abi11-scratch-seed.sh build/13-seed/probe` printed `seed ready` (history-free copy of HEAD, minor 1,
package 1.1.0, layout --write, one dated row added first, build, install.setup, freeze --write: "abi 1.1, package
1.1.0, amendments 1"). Host load was 16 to 68 throughout (unrelated processes); the ten selected names took 58 s.
`ctest` on the seed: 8 of the 10 matched names failed (the other two are the install and consumer-build fixture
setups). First failing assertion of each:

| Name | First failure on the seed |
|------|---------------------------|
| harness.phase12-qualification | two errors: `freeze_binding()` refused "abi_version 1.1, the bound record is 1.0" (the live call in `_tsan_fresh_freeze_rules`, and the one in `test_tool_paths_and_real_pin_line`) |
| harness.phase11-qualification | `AssertionError: '1' != '0'` (live `amendments` count) |
| unit.core.api.handshake | `test_api_struct_size.c:66` create returned 0, want 34 (ABI_MISMATCH): `T64_ABI_VERSION - 1u` is an accepted 1.0 |
| installed.consumer.ops-handshake | "create with major version 0 (T64_ABI_VERSION minus one): status=0 (expected 34)", 2 failures |
| unit.core.api.abi-version | `test_api_surface.c:24` T64_ABI_VERSION_MINOR got 1 want 0 |
| unit.core.api.abi-major-rule | `test_api_surface.c:72` T64_ABI_VERSION got 65537 want 65536 |
| installed.controls.version-mismatch-minor | "the configure succeeded although version 1.1 is not compatible with the package" |
| installed.controls.version-mismatch-patch | "the configure succeeded although version 1.0.5 is not compatible with the package" |

The Phase 12 failure has two sites in the file, three calls in all: line 1087 (the freeze summary rule, which the
lens listed) and line 1208 (`test_tool_paths_and_real_pin_line`).

## Task 2: qualifier tests (GREEN)

- Phase 12: the freeze-summary rule now runs in `scratch_repo()` (a bound-at-1.0 record with zero rows written by
  `_freeze_files`); the real-record assertions of `test_tool_paths_and_real_pin_line` run on the scratch record.
- Phase 11: the live `amendments == "0"` assertion runs on a scratch record.
- Negative controls (T-13-25), run inside the same tests: Phase 12 refuses a scratch record with an extra dated
  row ("the amendment log holds ...") and one with `bound_minor: 1` ("not the bound record: bound_minor 1"), then
  restores and the binding equals the original; Phase 11 refuses a scratch golden with appended bytes ("the golden
  ... hashes to ...").
- The real PIN-IMPACT.md reads of both tests are unchanged; `git diff --stat HEAD -- scripts/qualify-phase11.py
  scripts/qualify-phase12.py core/tests/test_api_surface.c` printed nothing.

## Task 3: version-arithmetic sites (GREEN)

`core/tests/test_api_struct_size.c` and `tests/installed-consumer/ops.c` now request
`(T64_ABI_VERSION_MAJOR - 1u) << 16` (major 0, minor 0) and expect the version status, so the request no longer
moves with the minor. The minor-guarded branch is untouched.

## Verification (real output summaries)

- Shared tree at ABI 1.0 (gate preset rebuilt): `ctest -R '^(harness\.phase1[12]-qualification|unit\.core\.api\.|installed\.controls\.|installed\.consumer\.ops-handshake)'`
  was 100% passed out of 30 (28 names for the plan's regex without the two qualifiers, counted with `ctest -N`,
  fixture setup names included). Both qualifier files also ran directly with `--selftest`: Phase 11 25 tests OK,
  Phase 12 28 tests OK.
- Fresh seed from the committed head (`build/13-seed/after-3`): `harness.phase11-qualification`,
  `harness.phase12-qualification`, `unit.core.api.handshake`, `installed.consumer.ops-handshake` all pass
  (100% of 6 including the two fixture setups). An earlier overlay seed (`after-23`, edits not yet committed)
  gave the same.
- Expected red on the seed, changed by plan 13-09 and not fixed here: `unit.core.api.abi-version`,
  `unit.core.api.abi-major-rule`, `installed.controls.version-mismatch-minor`,
  `installed.controls.version-mismatch-patch` (4 failed of 5 matched incl. one setup).
- `sh scripts/preflight.sh --no-replay --base HEAD`: PASS (14 s). `sh scripts/pii-scan.sh --tree`: findings=0.
- Not run on the seed: `harness.phase09-qualification` (a scratch copy has no history; a missing-history artifact,
  not an ABI pin, per the lens). The live header, `docs/abi` and `core/include` were not edited.

## Deviations from Plan

None in substance. Two small points: the seed helper gained an optional `ABI11_SEED_OVERLAY=1` switch (above), and
the explicit major-0 request equals the existing `0u` request in the handshake test, so that site now repeats a
value (the plan fixed minor 0; the consumer site is the only one that exercises it by that label).

## Known Stubs

None.

## Pending ORCHESTRATOR-ONLY items

None for this plan. Plan 13-09 owns the bump and must update the four with-bump names; the seed helper reproduces
the 1.1 state for its scratch proof.

## Self-Check: PASSED

scripts/abi11-scratch-seed.sh exists; commits 6b9fa51, ac6f13e and c5264c0 are on main.
