---
phase: 20-prerelease-workflow-deck-esde-docs-and-claim
plan: 04
subsystem: release
tags: [cross-document-checker, readiness-receipt, independent-review, prerelease]
requires:
  - scripts/check-release-docs.py
  - docs/install/steam-deck.md
  - docs/claims/v15.md
  - docs/release/v1.5.0-preview.1.md
  - docs/evidence/phase19-artifact.md
  - scripts/release/sdl3.lock
  - .github/workflows/release-host.yml
  - scripts/check-release-workflow.sh
  - scripts/release/publish-prerelease.sh
provides:
  - scripts/check-release-docs.py
  - docs/evidence/phase20-release-readiness.md
affects: []
tech-stack:
  added: []
  patterns:
    - "cross-document checker with seeded claim and notes mutations"
    - "portable local pre-publication receipt of commands, exits and summary lines"
key-files:
  created:
    - docs/evidence/phase20-release-readiness.md
  modified:
    - scripts/check-release-docs.py
decisions:
  - "The claim digest collection excludes the t64-build-v1 core identity token, because it is a build identity rather than a receipt digest; every other 64-hex prose digest must appear in the Phase 19 receipt or equal the manifest digest."
  - "The checker reads the exact artifact-derived host and artifact digests from docs/evidence/phase19-artifact.md instead of hardcoding them, and still allows each prose digest to equal the fixtures/manifest.json sha256."
  - "The readiness receipt records the local SDL lane PASS (system SDL3 3.4.10) rather than a SKIP, and still marks the hosted workflow and Deck result as Phase 21 evidence."
metrics:
  duration: "~45m"
  completed: "2026-12-10"
status: complete
actuals:
  tokens: 6667
  tasks: 2
  commits: 2
commits: 2
plan_head_before: 2ebea6c1cf2e07810b4ee5c98a2c6c7c5fd7057c
plan_head_after: 0d2fcab75a2702a66ba77599b84b706bf58ee9fd
requirements-completed: [REL-03, REL-05, REL-06, REL-07]
---

# Phase 20 Plan 04: Cross-Document Checker and Readiness Receipt Summary

The Steam Deck document, the v1.5 claim, and the release notes are cross-checked against the Phase 19
artifact receipt, and the full local pre-publication sequence passes with a portable readiness receipt.

## What Was Built

- **`scripts/check-release-docs.py`** — extended from the Steam Deck/ES-DE checker with `--claim`,
  `--notes`, and `--all` modes while keeping `--steam-deck` and `--selftest`. `--claim` requires exactly
  one fenced `t64-claim` block, the `smoke` tier, a 40-hex source revision, a `t64-build-v1-<64 hex>`
  core identity, `SDL3 3.4.10`, the `SDL3_SHA256` from `scripts/release/sdl3.lock`, the receipt host and
  artifact digests, and every other 64-hex prose digest in `docs/evidence/phase19-artifact.md` (or equal
  to the `fixtures/manifest.json` sha256). It refuses a `docs/claims/v15.md` entry in the
  `check-claim-wording.py` `RECORDS` tuple. `--notes` requires the receipt artifact digest, the launch,
  ES-DE, visual, and limit facts, and no private path or non-allowlisted email. `--selftest` keeps the 13
  Steam Deck cases and adds five claim mutations and five notes mutations.
- **`docs/evidence/phase20-release-readiness.md`** — the portable local receipt: 18 commands with exit
  codes and summary lines, the packages line, the workflow static proof, the cross-document agreement,
  and the limits that keep the hosted workflow and Deck result in Phase 21.

## Verification Results

| Command | Result |
|---------|--------|
| `python3 -I -B scripts/check-release-docs.py --all` | PASS (exit 0) |
| `python3 -I -B scripts/check-release-docs.py --selftest` | PASS (23 cases, 0 failures) |
| `sh scripts/check-claims.sh` | PASS (`files=126 blocks=34 errors=0`) |
| `sh scripts/check-ci-yml.sh --file .github/workflows/release-host.yml` | PASS (exit 0) |
| `sh scripts/check-ci-yml.sh` | PASS (exit 0) |
| `sh scripts/check-ci-yml.sh --selftest` | PASS (138 cases, 0 failures) |
| `sh scripts/check-release-workflow.sh --selftest` | PASS (14 cases, 0 failures) |
| `sh scripts/release/ci-setup.sh --selftest` | PASS (`failures=0`) |
| `sh scripts/release/ci-build.sh --selftest` | PASS (`failures=0`) |
| `sh scripts/release/write-release-checksums.sh --selftest` | PASS (`failures=0`) |
| `sh scripts/release/publish-prerelease.sh --selftest` | PASS (`failures=0`) |
| `sh scripts/release/artifact-identity.sh --selftest` | PASS (`ok`) |
| `sh scripts/rights-scan.sh --tree` | PASS (`tree=2012 history=skipped findings=0`) |
| `sh scripts/check-provenance.sh` | PASS (`errors=0`) |
| `sh scripts/pii-scan.sh --tree` | PASS (`tree_files=2013 commits=skipped findings=0`) |
| `sh scripts/gate.sh` | PASS (`[gate] PASS`, 459 tests, 192 s) |
| `sh scripts/check-host.sh sdl` | PASS (`[host-sdl] PASS`, SDL 3.4.10) |
| `act -l -W .github/workflows/release-host.yml` | PASS (`release` job, push + workflow_dispatch) |

The exact artifact `build/release/dist/tendies64-preview-linux-x86_64-v1.5.0-preview.1.tar.gz` was
re-read with `artifact-identity.sh`: artifact SHA-256 `fa42bfb…31f8d`, host binary SHA-256
`6a4e713…c0282b`, demo ROM SHA-256 `dfe77f5…d684`, size 7568, and core identity
`t64-build-v1-1e50dcc…11562`, all agreeing with `docs/evidence/phase19-artifact.md` and the claim.

No push, tag, release, or hosted run was performed.

## Independent Review Findings

Verdict: **pass, no real blockers.** Facts were re-derived from the committed files and the exact
artifact, not from the prior summaries.

- **Workflow policy checker:** `check-release-workflow.sh` fails closed on a line-pattern contract and
  seeds one mutation per rule (14 cases); the clean workflow passes.
- **Pinned action:** exactly one `actions/checkout@3d3c42e5…` (v7.0.1) with `persist-credentials: false`
  and `fetch-depth: 0`.
- **No stable release:** the only publish path is `publish-prerelease.sh`, which refuses any ref outside
  `v1.5.0-preview.*` and always passes `--prerelease`; the workflow never calls `gh release` itself.
- **`workflow_dispatch` no-publish guard:** the publish step is conditional on
  `github.event_name == 'push' && startsWith(github.ref, 'refs/tags/v1.5.0-preview.')`.
- **Publish helper idempotency:** a re-run clobbers the asset upload and edits the existing prerelease;
  the selftest seeds the create, rerun, missing-input, non-preview, and forbidden-flag paths.
- **Deck/ES-DE primary source:** the fetched current ES-DE `INSTALL.md` (`es_systems.xml`) still has a
  `systemList` root with mandatory `name`, `fullname`, `path`, `extension`, `command` plus optional
  `platform` and `theme`; `%ROMPATH%` and `%ROM%` behave as documented. The document and checker match.
- **Claim validity:** exactly one `smoke`-tier block; `check-claims.sh` accepts it; every identity value
  matches the exact artifact and the receipt; `docs/claims/v15.md` is not in the wording `RECORDS`.
- **Release notes:** carry the limits, the launch and ES-DE commands, the expected 128x96 navy panel with
  the 16x16 orange square at (56,40), and the artifact SHA-256.

## Deviations from Plan

None. The plan executed as written. The checker's internal claim-digest rule excludes the
`t64-build-v1` core token from its 64-hex prose scan (documented above), which is consistent with the
plan's separate core-identity check.

## Requirements Coverage

- **REL-03, REL-05, REL-06, REL-07:** verified by the local package and recorded complete.
- **REL-04:** remains pending. The supported Deck command is documented and the local SDL lane passed,
  but the owner-attested Deck panel/square confirmation is Phase 21 evidence and is not claimed here.

## Threat Model Coverage

- T-20-13 (repudiation): every command, exit code, and summary line is recorded; the receipt states the
  hosted run and Deck result are Phase 21 evidence.
- T-20-14 (tampering): claim and notes digests must appear in the receipt; the ES-DE command must match
  the document; every inconsistency is seeded in `--selftest` and rejected.
- T-20-15 (information disclosure): the receipt carries only commands, exits, and summary lines; the tree
  PII scan is clean.
- T-20-SC (package installs): no package or action is added; the rehearsal installs nothing.

## Known Stubs

None.

## Self-Check: PASSED

- `scripts/check-release-docs.py` exists and all three document modes pass.
- `docs/evidence/phase20-release-readiness.md` exists and passes the readiness and PII checks.
- Commits `7dfbec0` and `0d2fcab` are ancestors of HEAD.
