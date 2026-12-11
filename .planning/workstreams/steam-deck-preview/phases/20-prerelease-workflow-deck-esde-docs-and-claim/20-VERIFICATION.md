---
phase: 20-prerelease-workflow-deck-esde-docs-and-claim
verified: 2026-12-10T00:00:00Z
status: passed
score: 12/12 must-haves verified
covered_files:
  - .github/workflows/release-host.yml
  - .planning/workstreams/steam-deck-preview/phases/20-prerelease-workflow-deck-esde-docs-and-claim/20-01-PLAN.md
  - .planning/workstreams/steam-deck-preview/phases/20-prerelease-workflow-deck-esde-docs-and-claim/20-01-SUMMARY.md
  - .planning/workstreams/steam-deck-preview/phases/20-prerelease-workflow-deck-esde-docs-and-claim/20-02-PLAN.md
  - .planning/workstreams/steam-deck-preview/phases/20-prerelease-workflow-deck-esde-docs-and-claim/20-02-SUMMARY.md
  - .planning/workstreams/steam-deck-preview/phases/20-prerelease-workflow-deck-esde-docs-and-claim/20-03-PLAN.md
  - .planning/workstreams/steam-deck-preview/phases/20-prerelease-workflow-deck-esde-docs-and-claim/20-03-SUMMARY.md
  - .planning/workstreams/steam-deck-preview/phases/20-prerelease-workflow-deck-esde-docs-and-claim/20-04-PLAN.md
  - .planning/workstreams/steam-deck-preview/phases/20-prerelease-workflow-deck-esde-docs-and-claim/20-04-SUMMARY.md
  - docs/claims/v15.md
  - docs/evidence/phase20-release-readiness.md
  - docs/install/steam-deck.md
  - docs/release/v1.5.0-preview.1.md
  - scripts/check-release-docs.py
  - scripts/check-release-workflow.sh
  - scripts/check-test-inventory.sh
  - scripts/release/artifact-identity.sh
  - scripts/release/ci-build.sh
  - scripts/release/ci-setup.sh
  - scripts/release/publish-prerelease.sh
  - scripts/release/write-release-checksums.sh
  - tools/repocheck/CMakeLists.txt
covered_digest: "v4:sha256:270fb3333845ef1c514a38afcfc4e35a1b2e411ccff31ebd3dccc16500cc07e3"
behavior_unverified: 0
overrides_applied: 0
human_verification: []
deferred:
  - truth: "The owner-attested Steam Deck result (128x96 navy panel, orange square moving under input) is confirmed on hardware."
    addressed_in: "Phase 21"
    evidence: "ROADMAP Phase 21 success criterion 2: 'A clean download of the artifact verifies its checksum and launches the demo on a SteamOS-like system; the owner's Deck launch result is recorded as owner-attested evidence.'"
  - truth: "The tag-triggered workflow is executed on GitHub and creates a real prerelease."
    addressed_in: "Phase 21"
    evidence: "ROADMAP Phase 21 success criterion 1/4: the prerelease is published from the exact tested artifact with a CI run ID receipt."
---

# Phase 20: Prerelease Workflow, Deck/ES-DE Docs and Claim — Verification Report

**Phase Goal:** Make the prerelease repeatable and document the supported Deck and ES-DE commands with an honest claim.
**Verified:** 2026-12-10
**Status:** passed
**Re-verification:** No — initial verification

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | A tag-triggered GitHub Actions workflow builds the artifact, verifies dependency digests, writes `SHA256SUMS`, and creates a prerelease; a rerun is cheap and repeatable. | ✓ VERIFIED | `release-host.yml` triggers on `push.tags: v1.5.0-preview.*`; job runs `ci-setup.sh` → `ci-build.sh` (→ `build-linux.sh --all`, which sha256-checks the cached SDL3 archive against `sdl3.lock`) → `gate.sh`/scans → `write-release-checksums.sh` → guarded `publish-prerelease.sh`. The publish helper re-runs idempotently (`gh release upload --clobber` + `gh release edit --prerelease`); selftest covers rerun. |
| 2 | `workflow_dispatch` runs the same steps but never publishes. | ✓ VERIFIED | The publish step's `if:` is `github.event_name == 'push' && startsWith(github.ref, 'refs/tags/v1.5.0-preview.')`; `publish-prerelease.sh` also refuses any ref outside the preview pattern. |
| 3 | The workflow policy checker passes for the file and the directory, and its seeded mutations fail. | ✓ VERIFIED | `check-ci-yml.sh --file .github/workflows/release-host.yml` exit 0; `check-ci-yml.sh` exit 0; `check-release-workflow.sh --selftest` → `cases=14 failures=0` (one mutation per CI-RELEASE rule). |
| 4 | Exactly one pinned action and one token reference exist; no third-party action, secrets, or expression in a run line. | ✓ VERIFIED | Only `uses: actions/checkout@3d3c42e5...  # v7.0.1`; only `GH_TOKEN: ${{ github.token }}`; `grep` for `gh release`/`secrets.` in the workflow returns none; checker rules `-ACTION`, `-TOKEN`, `-NO-EXPR`, `-NO-UPLOAD` enforce this. |
| 5 | The publish path is unreachable on a non-preview ref, always passes `--prerelease`, and cannot create a stable release. | ✓ VERIFIED | `publish-prerelease.sh` refuses non-preview refs; every `gh` invocation carries `--prerelease`; no `--latest`/`--draft` appears; selftest exercises create, rerun, non-preview refusal, missing-input refusal. |
| 6 | The Deck install/verify/extract/verify/launch sequence is documented exactly. | ✓ VERIFIED | `docs/install/steam-deck.md` gives download + `sha256sum -c SHA256SUMS`, extract to `~/Applications`, packaged `sha256sum -c`, `./run-tendies64.sh` and `./t64h_sdl --rom demo.z64 --scale 4`. |
| 7 | The expected visual, controls, and demo limits are documented. | ✓ VERIFIED | 128x96 navy `#203060` panel, 16x16 orange `#f0c020` square at (56,40), window title, D-pad/B/A/Start controls, and the limits section; `check-release-docs.py --all` asserts each fact. |
| 8 | The ES-DE template is verified against the current primary source and is a distinct demo-only system. | ✓ VERIFIED | Fetched current ES-DE `INSTALL.md`: `~/ES-DE/custom_systems/es_systems.xml` and the `systemList`/`system` shape with `name`,`fullname`,`path`,`extension`,`command` + optional `platform`,`theme`, `%ROMPATH%`/`%ROM%`. The document's XML matches; it declares a distinct `tendies64` system under `%ROMPATH%/tendies64`, not an n64 override. |
| 9 | The claim block binds source revision, core build identity, SDL3 identity, host binary SHA-256, and artifact SHA-256, with no overclaim. | ✓ VERIFIED | `docs/claims/v15.md` prose carries each value; re-read from the exact tarball via `artifact-identity.sh` (artifact `fa42bfb…`, host `6a4e713…`, demo `dfe77f5…`, core `t64-build-v1-1e50dcc…`) and matches `docs/evidence/phase19-artifact.md` and the claim. `not_claimed` excludes commercial/compat/accuracy/hardware/support. |
| 10 | The claim is valid, is not in `check-claim-wording.py` RECORDS, and the claims scan passes. | ✓ VERIFIED | `check-claims.sh` → `files=127 blocks=34 errors=0`; `check-claim-wording.py` → `ok (11 records)`; `grep v15` in `check-claim-wording.py` finds nothing. |
| 11 | The readiness receipt records every pre-publication command and the rights/PII/provenance/host-SDL/gate checks pass. | ✓ VERIFIED | `docs/evidence/phase20-release-readiness.md` lists 18 commands. Re-ran: gate `[gate] PASS`, rights `findings=0`, provenance `errors=0`, PII `findings=0`, host SDL `[host-sdl] PASS`, docs `--all` ok, helper selftests all `failures=0`. |
| 12 | No private path/hostname/email is introduced; the release notes and claim are PII-clean and carry no overclaim. | ✓ VERIFIED | `pii-scan.sh --tree` `findings=0`; `check-release-docs.py --all` rejects private paths and non-allowlisted emails; notes state developer preview and exclude commercial/compat/accuracy/hardware/support. |

**Score:** 12/12 truths verified.

### Deferred Items

| # | Item | Addressed In | Evidence |
|---|------|--------------|----------|
| 1 | Owner-attested Deck launch result (the actual on-hardware visual) | Phase 21 | ROADMAP Phase 21 SC2 records the owner's Deck launch as owner-attested evidence |
| 2 | Hosted workflow execution / real prerelease publication | Phase 21 | ROADMAP Phase 21 SC1/SC4 publish from the exact tested artifact and record the CI run ID |

Per the phase verification rules, REL-04's owner-attested Deck confirmation is Phase 21 evidence and is not a Phase 20 gap. It is recorded as pending, not failed.

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `.github/workflows/release-host.yml` | Tag+dispatch workflow, pinned action, ordered checks, guarded prerelease | ✓ VERIFIED | Present; passes policy checker and `act -l` parse (one `release` job per receipt). |
| `scripts/check-release-workflow.sh` | CI-RELEASE policy checker + 14 mutation cases | ✓ VERIFIED | 349 lines; rules printed in comments and enforced via awk; selftest 14/0. |
| `scripts/release/ci-setup.sh` | Extracts preflight PACKAGES, installs, records versions | ✓ VERIFIED | 130 lines; extracts `PACKAGES` awk-style without eval; selftest ok. |
| `scripts/release/ci-build.sh` | Maps preview tag → PREVIEW_N, execs build --all | ✓ VERIFIED | 81 lines; selftest ok. |
| `scripts/release/write-release-checksums.sh` | One tarball-level `<sha>  <basename>` line | ✓ VERIFIED | 128 lines; refuses zero/multiple tarballs; selftest ok. |
| `scripts/release/publish-prerelease.sh` | Prerelease-only, idempotent publish | ✓ VERIFIED | 241 lines; `--prerelease` on every call; `--clobber` on rerun; selftest ok. |
| `scripts/release/artifact-identity.sh` | Reads exact artifact identity | ✓ VERIFIED | 195 lines; printed all seven values matching the receipt. |
| `docs/install/steam-deck.md` | Deck + ES-DE command, visual, limits, primary source | ✓ VERIFIED | Present; checker passes; primary source re-fetched and matches. |
| `scripts/check-release-docs.py` | XML/shape + cross-document checker with mutations | ✓ VERIFIED | 722 lines; `--steam-deck`/`--claim`/`--notes`/`--all` pass; selftest 23/0. |
| `docs/claims/v15.md` | One valid smoke-tier claim + identity prose | ✓ VERIFIED | Claim block valid; identities match receipt/artifact. |
| `docs/release/v1.5.0-preview.1.md` | Release notes with limits, commands, visual, artifact SHA | ✓ VERIFIED | Present; all required facts present; digest matches receipt. |
| `docs/evidence/phase20-release-readiness.md` | Portable command/exit/summary receipt | ✓ VERIFIED | 18 commands recorded; no raw logs/absolute paths; PII clean. |
| `tools/repocheck/CMakeLists.txt` | Register four repo tests | ✓ VERIFIED | `repo.release-workflow`, `-selftest`, `repo.release-docs`, `-selftest` registered and pinned in `check-test-inventory.sh` (`PHASE20_TESTS`). |

### Key Link Verification

| From | To | Via | Status | Details |
|------|-----|-----|--------|---------|
| `release-host.yml` | `publish-prerelease.sh` | guarded publish step | ✓ WIRED | Only publish path; no `gh release` in workflow. |
| `check-ci-yml.sh` | `check-release-workflow.sh` | `release-host.yml` basename branch in `scan_yml` | ✓ WIRED | Dispatches to the release checker, returns 0 on clean/violation, 2 on tool error. |
| `ci-setup.sh` | `linux-preflight.sh` | `PACKAGES=` extraction | ✓ WIRED | Reads the single-quoted list, refuses empty/missing cmake/ninja. |
| `publish-prerelease.sh` | `docs/release/<tag>.md` + `dist/SHA256SUMS` | required inputs | ✓ WIRED | Refuses missing notes/tarball/checksum; appends digest to generated notes. |
| `check-release-docs.py` | steam-deck.md, v15.md, notes, phase19 receipt | `--all` modes | ✓ WIRED | Cross-checks digests against the receipt and sdl3.lock. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| `artifact-identity.sh` | artifact/host/demo SHA-256, core id | exact tarball extraction + `sha256sum` + `strings` | Yes (matches `phase19-artifact.md`) | ✓ FLOWING |
| `check-release-docs.py --claim` | 40/64-hex identities | claim prose vs receipt vs `sdl3.lock` | Yes | ✓ FLOWING |
| `publish-prerelease.sh` | tarball SHA-256 | real `sha256sum` on the dist tarball | Yes | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Workflow policy (file) | `sh scripts/check-ci-yml.sh --file .github/workflows/release-host.yml` | exit 0, `ok` | ✓ PASS |
| Workflow policy (dir) | `sh scripts/check-ci-yml.sh` | exit 0, `ok` | ✓ PASS |
| Policy mutations | `sh scripts/check-release-workflow.sh --selftest` | `cases=14 failures=0` | ✓ PASS |
| Helper selftests (5) | `ci-setup/ci-build/write-release-checksums/publish-prerelease/artifact-identity --selftest` | all `failures=0`/`ok` | ✓ PASS |
| Document cross-check | `python3 -I -B scripts/check-release-docs.py --all` | `ok` exit 0 | ✓ PASS |
| Doc mutations | `python3 -I -B scripts/check-release-docs.py --selftest` | `failures=0` | ✓ PASS |
| Claims scan | `sh scripts/check-claims.sh` | `files=127 blocks=34 errors=0` | ✓ PASS |
| Wording records | `python3 -B scripts/check-claim-wording.py` | `ok (11 records)`; v15 absent | ✓ PASS |
| Exact artifact identity | `sh scripts/release/artifact-identity.sh <tarball> .` | 7 lines match receipt | ✓ PASS |
| Full gate | `sh scripts/gate.sh` | `[gate] PASS` (141 s) | ✓ PASS |
| Host SDL lane | `sh scripts/check-host.sh sdl` | `[host-sdl] PASS` (SDL 3.4.10) | ✓ PASS |
| Rights / provenance / PII | `rights-scan.sh --tree` / `check-provenance.sh` / `pii-scan.sh --tree` | findings 0 / errors 0 / findings 0 | ✓ PASS |

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|-------------|-------------|-------------|--------|----------|
| REL-03 | 20-01, 20-04 | Tag-triggered workflow builds, verifies dep digests, writes SHA256SUMS, creates prerelease; cheap rerun | ✓ SATISFIED | Workflow + digest verification in `build-linux.sh` + idempotent publish helper |
| REL-04 | 20-02, 20-04 | Deck startup command documented and verified (incl. owner-attested panel) | ? NEEDS HUMAN (deferred) | Documented end to end and machine-checked here; the on-hardware owner confirmation is Phase 21 evidence by the phase rules — not a Phase 20 gap |
| REL-05 | 20-02 | ES-DE template documented and verified vs current docs | ✓ SATISFIED | Re-fetched primary source matches document and checker |
| REL-06 | 20-03 | Claim binds source/core/SDL3/host/artifact and excludes overclaims | ✓ SATISFIED | `v15.md` + receipt + exact-artifact identity agree |
| REL-07 | 20-03, 20-04 | Rights/PII/provenance/host-SDL/gate pass; notes have no private data | ✓ SATISFIED | All scans clean; host SDL PASS; gate PASS |

No orphaned requirements: REQUIREMENTS.md maps REL-03…REL-07 to Phase 20 and all are claimed by plans.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| — | — | — | none | No TBD/FIXME/XXX debt markers, empty returns, or placeholder stubs found in the phase's implementation and document files. |

### Human Verification Required

None for Phase 20 scope. The only on-hardware/visual behavior (the Deck panel and square movement) is explicitly Phase 21 owner-attested evidence per the phase boundary and ROADMAP, and is recorded above as deferred/pending rather than a Phase 20 gap.

### Gaps Summary

No gaps. All four ROADMAP success criteria are verified against the committed files:
1. The tag-triggered workflow builds, verifies the pinned SDL3 digest, writes tarball-level `SHA256SUMS`, and creates a prerelease only on a preview-tag push; reruns are idempotent. `workflow_dispatch` cannot publish.
2. The Deck install/launch command and ES-DE custom-system command are documented with the exact expected visual and limits; the ES-DE shape was re-checked against the current primary source.
3. The v1.5 claim is valid and binds the exact artifact identity, with no commercial/compatibility/accuracy/hardware/broad-support claim; it is deliberately outside the RSP wording RECORDS.
4. Rights, PII, provenance, host SDL lane, and the full gate all pass locally with the new files in the tree.

The hosted workflow run and the owner-attested Deck result remain Phase 21 evidence by design.

---

_Verified: 2026-12-10_
_Verifier: Claude (gsd-verifier)_
