# Phase 20 — local release readiness rehearsal

**Date:** 2026-12-10
**Scope:** a local policy and evidence rehearsal of the Phase 20 release package. It is not a hosted run, not a tag, and not a publication. No push, tag, release, or hosted workflow execution was performed.

## Commands and results

Every command ran from the repository root. Each row records the command, its exit code, and its final summary line. No command needed a recorded nonzero reason.

| # | Command | Exit | Summary line |
|---|---------|------|--------------|
| 1 | `sh scripts/check-ci-yml.sh --file .github/workflows/release-host.yml` | 0 | `check-ci-yml: ok` |
| 2 | `sh scripts/check-ci-yml.sh` | 0 | `check-ci-yml: ok` |
| 3 | `sh scripts/check-ci-yml.sh --selftest` | 0 | `check-ci-yml selftest: cases=138 failures=0` |
| 4 | `sh scripts/check-release-workflow.sh --selftest` | 0 | `check-release-workflow selftest: cases=14 failures=0` |
| 5 | `sh scripts/release/ci-setup.sh --selftest` | 0 | `ci-setup selftest: failures=0` |
| 6 | `sh scripts/release/ci-build.sh --selftest` | 0 | `ci-build selftest: failures=0` |
| 7 | `sh scripts/release/write-release-checksums.sh --selftest` | 0 | `write-release-checksums selftest: failures=0` |
| 8 | `sh scripts/release/publish-prerelease.sh --selftest` | 0 | `publish-prerelease selftest: failures=0` |
| 9 | `sh scripts/release/artifact-identity.sh --selftest` | 0 | `artifact-identity selftest: ok` |
| 10 | `python3 -I -B scripts/check-release-docs.py --all` | 0 | `ok` |
| 11 | `python3 -I -B scripts/check-release-docs.py --selftest` | 0 | `check-release-docs selftest: failures=0` |
| 12 | `sh scripts/check-claims.sh` | 0 | `claims: files=126 blocks=34 errors=0` |
| 13 | `sh scripts/rights-scan.sh --tree` | 0 | `rights-scan: tree=2012 history=skipped findings=0` |
| 14 | `sh scripts/check-provenance.sh` | 0 | `provenance: files=2012 copied_looking=57 entries=57 errors=0` |
| 15 | `sh scripts/pii-scan.sh --tree` | 0 | `pii-scan: tree_files=2012 commits=skipped findings=0` |
| 16 | `sh scripts/gate.sh` | 0 | `[gate] PASS` (459 CTest tests, 192 s) |
| 17 | `sh scripts/check-host.sh sdl` | 0 | `[host-sdl] PASS` (SDL 3.4.10, dummy video and audio drivers) |
| 18 | `act -l -W .github/workflows/release-host.yml` | 0 | `release` job, `push` and `workflow_dispatch` (listed only, never executed) |

The SDL lane ran against the system SDL3 3.4.10 and printed `[host-sdl] PASS`; it is self-checking host glue only, with no rendering, timing or audio claim. The `act` listing parsed the workflow without executing it, so no hosted behaviour is inferred from it.

## Packages

`scripts/release/ci-setup.sh` extracts the Ubuntu archive package set from the single-quoted `PACKAGES` value in `scripts/release/linux-preflight.sh` without interpreting shell code. This rehearsal installs no new package and adds no action.

## Workflow static proof

The release workflow is triggered only by `push.tags: v1.5.0-preview.*` and `workflow_dispatch`. It pins exactly one action, `actions/checkout@3d3c42e5aac5ba805825da76410c181273ba90b1` (v7.0.1), with `persist-credentials: false` and `fetch-depth: 0`. Top-level permissions are the empty mapping `{}`; the one `release` job grants `contents: write` and holds exactly one `GH_TOKEN: ${{ github.token }}`. The eleven ordered run commands are `ci-setup.sh`, `ci-build.sh`, `gate.sh`, `rights-scan.sh --tree`, `check-provenance.sh`, `check-claims.sh`, `pii-scan.sh --tree`, `python3 -I -B scripts/release/check-demo-row.py`, `check-ci-yml.sh --file .github/workflows/release-host.yml`, `write-release-checksums.sh`, and `publish-prerelease.sh`. The publish step is guarded by `if: github.event_name == 'push' && startsWith(github.ref, 'refs/tags/v1.5.0-preview.')`, so `workflow_dispatch` never publishes, and `publish-prerelease.sh` always passes `--prerelease` and updates an existing release idempotently. Stable releases are unreachable by construction. The policy checker and its seeded mutations in `check-release-workflow.sh --selftest` prove each of these rules.

## Cross-document agreement

The v1.5 claim and the release notes both bind artifact SHA-256 `fa42bfb29bf90323d115e2b25cb162adc2a046974a6311d0b068bc4ed5231f8d`, which is the value in `docs/evidence/phase19-artifact.md`; the claim also binds the source revision, the `t64-build-v1-` core identity, the SDL3 digest from `scripts/release/sdl3.lock`, the host binary digest, and the demo ROM digest. The ES-DE command in the release notes, `t64h_sdl --rom %ROM%`, agrees with the `t64h_sdl --rom %ROM%` command documented in `docs/install/steam-deck.md`. `check-release-docs.py --all` proves this agreement, and its `--selftest` seeds a missing claim block, a wrong tier, a missing core identity, a digest absent from the receipt, a `check-claim-wording.py` RECORDS entry, a missing launch command, a missing ES-DE command, a missing limit, and a private path, and rejects each.

## Limits

The hosted workflow remains Phase 21 evidence: this rehearsal ran no hosted job, pushed nothing, tagged nothing, and published nothing. The Steam Deck result is owner-attested Phase 21 evidence, not a measured Deck pass here. A bit-identical rebuild is not claimed; the exact artifact is the only tested object. The SDL lane and the gate ran on the local host and carry no hosted or Deck meaning.
