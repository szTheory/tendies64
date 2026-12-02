---
phase: 13-corpus-and-queue-transport
plan: 04
subsystem: corpus
tags: [ucode, fetch, manifest, hash-verified, cmake-target]
status: complete
requires:
  - phase: 13-corpus-and-queue-transport
    provides: plans 13-01 to 13-03 (preflight, inventory, count table)
provides:
  - scripts/build-ucode.sh (modes --fetch --verify --check-manifest --check-tracked --build --selftest)
  - 14 ucode-src-* build-only manifest rows (43 to 57 rows)
  - CMake target t64-ucode (in ALL, after t64-boot-fixtures) and stamp build/fixtures/ucode/<pin>/.verified
  - CTest repo.ucode-fetch-selftest and repo.ucode-admission
affects: [13-05 (segment rows and compile step), 13-06, 13-15]
actuals:
  tokens: 60000
  tasks: 3
  commits: 3
plan_head_before: 171a5b3da2e3bb6268572b5b09421b7be1617f80
plan_head_after: d5d7a76fd3d8ae4afff98ca7e8fb674fdf092715
requirements-completed: [UCODE-01]
tech-stack:
  added: []
  patterns: ["fetch into mktemp staging, whole-set verification, one rename; bad existing set refused, never repaired", "selftest generates a fake curl per scenario beside the test, no production URL override"]
key-files:
  created: [scripts/build-ucode.sh]
  modified: [fixtures/manifest.json, core/CMakeLists.txt, runner/CMakeLists.txt, scripts/check-test-inventory.sh, scripts/preflight-regexes.txt]
key-decisions:
  - "The mirror fallback is kept: all 14 files at the mirror revision are sha256-identical to the pin."
  - "Any non-zero curl exit counts as a failed URL (transport, DNS, HTTP error under --fail); a completed download with wrong bytes never reaches the mirror."
metrics:
  completed: 2026-12-01
---

# Phase 13 Plan 04: Hash-checked fetch of the 14 microcode source files

The 14 named libdragon text files at the n64brew pin are now fetched by raw URL into the ignored
`build/fixtures/ucode/<pin>/src`, verified as a whole set (292,090 bytes) and bound by 14 manifest rows;
nothing upstream is tracked.

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1 | 05b7467 | feat(13-04): staged hash-verified fetch of the 14 microcode source files with selftest controls |
| 2 | b9812f4 | feat(13-04): append 14 ucode-src build-only manifest rows (UCODE-01) |
| 3 | d5d7a76 | feat(13-04): target t64-ucode and the repo.ucode-fetch-selftest and repo.ucode-admission names |

## Step A: measured sizes and the mirror comparison

All 14 primary files matched the context sha256 values (computed independently by the fan-out corpus lens).
Sizes (bytes): rsp.inc 49202, rsp_queue.inc 31978, rsp_dma.inc 6208, rsp_assert.inc 525, rspq_constants.h 5142,
rdpq_constants.h 1500, rsp.ld 1749, rsp_queue.S 519, rsp_mixer.S 42484, rsp_rdpq.S 29925, rsp_rdpq.inc 45060,
rsp_rdpq_tri.inc 32807, rdpq_macros.h 43781, LICENSE.md 1210. Total 292090.
Mirror (DragonMinded at e356bf3f): all 14 sha256-identical to the pin, so the fallback stays. The scratch
directory was deleted.

## RED (tracer)

The same selftest was run first against the script with `verify_set`, `fetch_set`, `check_manifest` and
`check_tracked_files` stubbed to `die "not implemented"`: `ucode selftest FAIL (23 of 29 controls)`. Every
behavioural control failed with a missing message (wrong-hash-equal-size, short-file, long-file, missing-file,
extra-file, extra-nested-entry, symlink, the four manifest controls, tracked-corpus-digest, fetch-primary-ok,
both mirror-use controls, both-urls-failing, bad-existing-destination-refused, good-existing). Six controls that
assert an absent destination passed vacuously (stub never writes); they are not counted as evidence. The
RED log was kept under the ignored build directory and not committed. After implementation:
`ucode selftest PASS (29 controls)`; one control (tracked-corpus-digest) first failed on a test-hook cwd error
(the script changes directory to the repo root, so the hook now takes absolute paths), fixed before commit.

## Verification

- `sh -n scripts/build-ucode.sh && sh scripts/build-ucode.sh --selftest`: PASS (29 controls).
- Real `--fetch` then `--verify`: "fetched and verified 14 files", "source set verified"; 14 regular files under
  the source directory; `git status` listed nothing under build/.
- `--check-manifest`: rows equal the builder list (14); `--check-tracked`: no tracked file has a corpus digest.
- Manifest edit: append-only (0 removed lines), 57 entries; immediately after, `ctest -R
  '^(harness.rdp-oracle-authority|gov.manifest.(repo|require-fixtures|seeds|schema-seeds))$'`: 5 of 5 passed.
- `cmake --build --preset gate`: passed; with the stamp removed the output shows the t64-ucode step run
  ("existing source set verified", stamp written) after the boot fixtures.
- `ctest -R '^repo\.ucode-(fetch-selftest|admission)$'`: 2 of 2 passed (2.09 s and 0.26 s under host load near 30;
  COST 2 and 1, TIMEOUT 30 and 20, no limit widened). `sh scripts/check-test-inventory.sh --preset gate`:
  "test inventory PASS preset=gate count=361". `ctest -N -L phase13`: 7 tests.
- `git diff --stat HEAD -- .github scripts/check-ci-yml.sh scripts/gate.sh scripts/build-boot-fixtures.sh`: empty.
- `sh scripts/preflight.sh --no-replay --base HEAD --phase-dir ...`: PASS (run on the clean committed head; a run
  with the CMake edit uncommitted hit the known F-143 linux-compile finding).
- `sh scripts/rights-scan.sh`: findings=0. `sh scripts/pii-scan.sh --tree`: findings=0.

## Deviations from Plan

- **[Rule 3 - test hook]** `--check-tracked-stdin TABLE` (tracked paths NUL-separated on stdin) was added to the
  script as a hook so the selftest can prove the tracked-digest check on a synthetic tree. It is not used by CMake.
- Count rows added beyond the two exact names: `2 ^repo\.ucode-` (the plan's family row).
- Mirror use is triggered by any non-zero curl exit (including an HTTP error status under `--fail`); the plan said
  "transport status". A completed download is never retried at the mirror.

No stubs, no threat flags (the fetch adds a network access to one host, raw.githubusercontent.com, by design).

## Pending ORCHESTRATOR-ONLY items

None for this plan beyond the usual push and hosted run. Note for the hosted gate: `t64-ucode` is in ALL, so a
hosted job needs raw.githubusercontent.com reachable; absent files with no network fail the build by design.

## Self-Check: PASSED

scripts/build-ucode.sh exists; commits 05b7467, b9812f4, d5d7a76 are ancestors of HEAD.
