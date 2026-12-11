---
phase: 20-prerelease-workflow-deck-esde-docs-and-claim
plan: 03
subsystem: release
tags: [artifact-identity, claim, release-notes, developer-preview, sdl3]
requires:
  - docs/evidence/phase19-artifact.md
  - build/release/dist/tendies64-preview-linux-x86_64-v1.5.0-preview.1.tar.gz
  - scripts/release/sdl3.lock
  - scripts/release/verify-artifact.sh
  - docs/claims/TEMPLATE.md
  - docs/install/steam-deck.md
provides:
  - scripts/release/artifact-identity.sh
  - docs/claims/v15.md
  - docs/release/v1.5.0-preview.1.md
affects: []
tech-stack:
  added: []
  patterns:
    - "POSIX sh identity reader with a synthetic good/negative selftest"
    - "additive smoke-tier t64-claim with identity prose from the receipt"
key-files:
  created:
    - scripts/release/artifact-identity.sh
    - docs/claims/v15.md
    - docs/release/v1.5.0-preview.1.md
  modified: []
decisions:
  - "The identity reader checks the exact eight-entry inventory and the packaged SHA256SUMS, then reads the core build id from exactly one anchored t64-build-v1-<64 hex> line in the host binary."
  - "The v1.5 claim is additive, stays out of scripts/check-claim-wording.py RECORDS, and carries every digest from the receipt and identity output rather than retyping values."
  - "The release notes quote the Phase 19 artifact identity and note that the publish helper appends the CI-built artifact SHA-256 to the published notes."
metrics:
  duration: "~35m"
  completed: "2026-12-11"
status: complete
actuals:
  tokens: 3437
  tasks: 2
  commits: 2
commits: 2
plan_head_before: f952ba8a220c9fe22fa048caa862d95b7bdd1445
plan_head_after: ae36a731a1e66609f56c0f1e9dbb3c48b77291fc
requirements-completed: [REL-03, REL-06, REL-07]
---

# Phase 20 Plan 03: Developer-Preview Claim and Release Notes Summary

The exact tested artifact bound in a machine-checked smoke-tier claim, with release notes that
state the demo limits, install and launch commands, ES-DE command, expected visual and artifact
SHA-256.

## What Was Built

- **`scripts/release/artifact-identity.sh`** — reads the artifact name, size and SHA-256, the host
  binary SHA-256, the demo ROM SHA-256 and size, and the core build identity from the exact
  tarball. It rejects a non-eight-entry inventory, an absolute or dot-dot entry, a failed packaged
  `SHA256SUMS`, and a host binary without exactly one anchored `t64-build-v1-<64 hex>` line. Its
  `--selftest` builds a good and a negative fake tarball, so the logic is proven without the real
  Phase 19 artifact.
- **`docs/claims/v15.md`** — one additive `smoke`-tier `t64-claim` for build
  `1.5.0+preview.1`, profile `linux-x86-64-title-demo`, fixture set
  `phase12-title-demo-release`, pass 1 of total 1. The surrounding prose binds the source
  revision `a605afd…c35`, the core build identity `t64-build-v1-1e50dcc…562`, SDL3 3.4.10 with its
  official URL, full digest, Zlib license and X11/Wayland/ALSA/PulseAudio backends, the host
  binary digest, the demo ROM digest/size 7568, and the artifact name/size/SHA-256. It states the
  preview does not run commercial games and makes no compatibility, accuracy, hardware,
  performance or broad-support statement.
- **`docs/release/v1.5.0-preview.1.md`** — the tracked release notes: download and verification,
  extraction to `~/Applications`, `./run-tendies64.sh` and the direct
  `./t64h_sdl --rom demo.z64 --scale 4` form, the non-Steam-game step linking
  `docs/install/steam-deck.md`, the ES-DE command
  `~/Applications/tendies64-preview/t64h_sdl --rom %ROM%`, the 128x96 navy `#203060` panel with
  the 16x16 orange `#f0c020` square at (56,40), the tested artifact identity and the limits.

## Verification

| Command | Result |
|---------|--------|
| `sh -n scripts/release/artifact-identity.sh` | clean |
| `sh scripts/release/artifact-identity.sh --selftest` | `artifact-identity selftest: ok` |
| `sh scripts/release/artifact-identity.sh build/release/dist/tendies64-preview-linux-x86_64-v1.5.0-preview.1.tar.gz .` | seven identity lines printed; all values match `docs/evidence/phase19-artifact.md` |
| `sh scripts/check-claims.sh --files docs/claims/v15.md` | `files=1 blocks=1 errors=0` / `ok` |
| `sh scripts/check-claims.sh` | `files=126 blocks=34 errors=0` / `ok` |
| `sh scripts/pii-scan.sh --tree` | `tree_files=2011 commits=skipped findings=0` |
| `python3 -B scripts/check-claim-wording.py` | `ok (11 records)`; RECORDS unchanged |
| content greps | notes carry `run-tendies64.sh`, `t64h_sdl --rom %ROM%`, `128x96`; claim carries `t64-build-v1-` and `3.4.10` |

`scripts/check-claim-wording.py` RECORDS is unchanged; v15 is deliberately not registered there.

## Deviations from Plan

None - the plan executed as written. The only adjustment was internal to the new script: it runs
`shasum -a 256 -c` when `sha256sum` is absent, matching the plan's portable-digest rule.

## Identity Values Bound

| Field | Value |
|-------|-------|
| Source revision | `a605afd9bf8c9aa5ef30d645ff9677e8ee0d8c35` |
| Core build identity | `t64-build-v1-1e50dcc9d6e7120af96f2febbb5fac962df4fbf3920e458fd50545662fc11562` |
| SDL3 version / digest | `3.4.10` / `12b34280415ec8418c864408b93d008a20a6530687ee613d60bfbd20411f2785` |
| Host binary SHA-256 | `6a4e713762078301d34e4562b8a887e492c220b124b899c254eec4c5e9c0282b` |
| Demo ROM SHA-256 / size | `dfe77f5856aa2069d7f44671770c336e0958d03e7ec2bca31b0ad89383a7d684` / `7568` |
| Artifact name | `tendies64-preview-linux-x86_64-v1.5.0-preview.1.tar.gz` |
| Artifact size / SHA-256 | `1867562` / `fa42bfb29bf90323d115e2b25cb162adc2a046974a6311d0b068bc4ed5231f8d` |
| Manifest digest | `sha256:6a911bc9db11d355d635ab59ae00b4890d94a6c853c42505fa43aa726af91e91` |

## Requirements

- REL-03: confirmed by the existing plan 20-01 workflow; recorded complete.
- REL-06: the claim block binds the exact source revision, core build identity, SDL3 version and
  digest, host binary SHA-256 and artifact SHA-256, and states the demo limits. Complete.
- REL-07: the claims and PII scans are clean and the release notes carry no private path,
  hostname or email. Complete.

## Known Stubs

None.

## Self-Check: PASSED
