---
phase: 20-prerelease-workflow-deck-esde-docs-and-claim
plan: 01
subsystem: release
tags: [github-actions, release-workflow, prerelease, policy-checker, selftest]
requires:
  - scripts/release/build-linux.sh
  - scripts/release/verify-artifact.sh
  - scripts/release/linux-preflight.sh
  - scripts/check-ci-yml.sh
provides:
  - .github/workflows/release-host.yml
  - scripts/check-release-workflow.sh
  - scripts/release/ci-setup.sh
  - scripts/release/ci-build.sh
  - scripts/release/write-release-checksums.sh
  - scripts/release/publish-prerelease.sh
affects:
  - scripts/check-ci-yml.sh
  - tools/repocheck/CMakeLists.txt
  - scripts/check-test-inventory.sh
tech-stack:
  added: []
  patterns:
    - "line-pattern awk policy checker with seeded mutation selftest"
    - "prerelease-only gh publish guarded by the exact preview tag prefix"
key-files:
  created:
    - .github/workflows/release-host.yml
    - scripts/check-release-workflow.sh
    - scripts/release/ci-setup.sh
    - scripts/release/ci-build.sh
    - scripts/release/write-release-checksums.sh
    - scripts/release/publish-prerelease.sh
  modified:
    - scripts/check-ci-yml.sh
    - tools/repocheck/CMakeLists.txt
    - scripts/check-test-inventory.sh
decisions:
  - "The release-host policy checker exits 3 on violations and 2 on tool errors, never 1, so check-ci-yml can map a tool error to exit 2 while treating printed RULE lines as the failure signal."
  - "The checker's clean 'ok' line goes to stderr so check-ci-yml's stdout stays RULE-lines-only."
  - "The two new CTest names are pinned in check-test-inventory.sh; without that the gate's inventory step rejects them as unexpected tests."
metrics:
  duration: "~40m"
  completed: "2026-12-10"
status: complete
actuals:
  tokens: 9633
  tasks: 3
  commits: 3
commits: 3
plan_head_before: 618922ad07576b3f12b7a707286451ad5d088324
plan_head_after: fa879ceaeede2f5cbf0a788be48eb56bd898d929
---

# Phase 20 Plan 01: Release Workflow and Prerelease Helpers Summary

A tag/dispatch GitHub Actions release workflow with a reviewed policy contract, build-lane helpers that reuse the Phase 19 preflight, and a prerelease-only publish helper proven locally with a fake gh.

## What Was Built

- **`.github/workflows/release-host.yml`** — triggered only by `push.tags: ['v1.5.0-preview.*']` and `workflow_dispatch`; top-level `permissions: {}`; one `release` job on `ubuntu-24.04` with `contents: write` and a 45-minute timeout; exactly one action (pinned `actions/checkout@3d3c42e5...` v7.0.1) and no cache/upload actions; eleven exact single-line run commands in the reviewed order; the publish step is guarded by `github.event_name == 'push' && startsWith(github.ref, 'refs/tags/v1.5.0-preview.')` so `workflow_dispatch` never publishes.
- **`scripts/check-release-workflow.sh`** — POSIX-sh line-pattern checker with rules `CI-RELEASE-TRIGGER`, `-PERM`, `-RUNNER`, `-TIMEOUT`, `-ACTION`, `-TOKEN`, `-NO-EXPR`, `-CMD`, `-PUBLISH-GUARD`, `-PRERELEASE`, `-ONE-JOB`, `-NO-UPLOAD`; `--selftest` copies the real workflow and seeds one mutation per rule (14 cases).
- **`scripts/release/ci-setup.sh`** — extracts the single-quoted `PACKAGES` value from `linux-preflight.sh` without interpreting shell code, validates `cmake`/`ninja-build`, installs the list on the runner and records `dpkg-query` versions.
- **`scripts/release/ci-build.sh`** — maps `v1.5.0-preview.N` to `PREVIEW_N=N` (non-preview refs → 1), refuses non-numeric suffixes, then execs `build-linux.sh --all`.
- **`scripts/release/write-release-checksums.sh`** — writes exactly one `<sha>  <basename>` line to the tarball-level `SHA256SUMS`, refusing zero or multiple tarballs.
- **`scripts/release/publish-prerelease.sh`** — refuses non-preview refs, requires the tracked notes, one tarball and `SHA256SUMS`, appends the published digest to `RELEASE-NOTES.md`, and either `gh release create --prerelease` or `gh release upload --clobber` + `gh release edit --prerelease`. No stable/draft flag exists.

## Verification Results

| Command | Result |
|---------|--------|
| `sh scripts/check-ci-yml.sh --file .github/workflows/release-host.yml` | PASS (exit 0) |
| `sh scripts/check-ci-yml.sh` (directory scan) | PASS (exit 0) |
| `sh scripts/check-release-workflow.sh --selftest` | PASS (14 cases, 0 failures) |
| `sh scripts/check-ci-yml.sh --selftest` | PASS (138 cases, 0 failures) |
| `sh scripts/release/ci-setup.sh --selftest` | PASS |
| `sh scripts/release/ci-build.sh --selftest` | PASS |
| `sh scripts/release/write-release-checksums.sh --selftest` | PASS |
| `sh scripts/release/publish-prerelease.sh --selftest` | PASS |
| `sh scripts/check-test-inventory.sh --selftest` | PASS (removals gate=5 asan=6) |
| `act -l -W .github/workflows/release-host.yml` | PASS (one `release` job, push + workflow_dispatch) |
| `sh scripts/pii-scan.sh --tree` | PASS, 0 findings |

No push, tag, release, or hosted run was performed.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Pinned the two new CTest names in the inventory**
- **Found during:** Task 1
- **Issue:** Registering `repo.release-workflow` and `repo.release-workflow-selftest` in `tools/repocheck/CMakeLists.txt` makes the gate's `check-test-inventory.sh` reject them as "unexpected test", because it compares the live CTest set against an authored list.
- **Fix:** Added a `PHASE20_TESTS` block with both names and included it in `expected_names()`.
- **Files modified:** `scripts/check-test-inventory.sh`
- **Commit:** `c8f73c6`

**2. [Rule 1 - Bug] Kept the release checker's clean line off stdout**
- **Found during:** Task 1 verification
- **Issue:** The clean "ok" line on stdout made `check-ci-yml.sh --file` treat a clean release workflow as a violation (exit 1).
- **Fix:** The success message is written to stderr; stdout carries only `RULE` lines.
- **Files modified:** `scripts/check-release-workflow.sh`
- **Commit:** `c8f73c6`

## Decisions Made

- The checker uses exit 3 for violations and reserves 2 for usage/read errors, matching the plan's "never exits 1" contract while letting `check-ci-yml.sh` distinguish a tool error from policy findings.
- `RELEASE_DIST` / `RELEASE_ROOT` environment overrides exist solely so the selftests can run against temporary trees; the workflow invokes the scripts with no overrides.

## Threat Model Coverage

- T-20-01 (tag injection): no `${{` in run lines; trigger and publish guard restricted to the preview prefix.
- T-20-02 (token): top-level permissions `{}`, one job `contents: write`, exactly one `GH_TOKEN: ${{ github.token }}`, no secrets reference (checker-enforced).
- T-20-03 (actions): exactly one SHA-pinned checkout; cache/upload actions rejected.
- T-20-04 (prerelease): publish helper refuses non-preview tags and always passes `--prerelease`; selftest seeds every refusal.
- T-20-05 (artifact/checksum): the tarball-level `SHA256SUMS` is written immediately before publish and required by the helper.
- T-20-SC (packages): `ci-setup.sh` installs only the audited preflight list, extracted from the tracked file.

## Known Stubs

None.

## Self-Check: PASSED

- `.github/workflows/release-host.yml` exists
- `scripts/check-release-workflow.sh` exists and is executable
- `scripts/release/ci-setup.sh`, `ci-build.sh`, `write-release-checksums.sh`, `publish-prerelease.sh` exist and are executable
- Commits `c8f73c6`, `1e099cb`, `fa879ce` are ancestors of HEAD
