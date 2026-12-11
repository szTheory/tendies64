# Roadmap: Tendies64 — v1.5 Steam Deck Developer Preview

**Milestone:** v1.5 — Steam Deck Developer Preview
**Goal:** A developer can download an early public GitHub prerelease, install it on a Steam
Deck, and launch the authored title-fixture demo with the documented command (standalone and
ES-DE), with an exact artifact, checksum and honest developer-preview claim.

**Owner direction:** 2026-12-10. See `.planning/decisions/2026-12-10-steam-deck-release.md`.
This milestone ships a demo, not commercial-game compatibility; v1.6 follows with the general
boot/compatibility path and the first useful prerelease.

## Phases

### Phase 19: Linux artifact and distribution-cleared demo

**Goal:** Produce a reproducible Linux x86_64 artifact of the title-fixture host with a
distribution-cleared demo ROM and all notices.

**Requirements:** REL-01, REL-02, DEMO-01

**Success Criteria** (what must be TRUE):

1. A pinned build recipe builds `t64_core`, the host and the demo ROM on Linux x86_64 with
   statically linked SDL3 from an audited pinned source; the SDL3 archive URL, digest, version
   and zlib notice are recorded.
2. The artifact contains the host, demo ROM, launcher, README, LICENSE/NOTICE and
   `SHA256SUMS`; `ldd` shows no missing library on a SteamOS-like image.
3. The demo ROM has a new manifest row and rights record permitting release distribution; the
   build-only `phase12-title-s32k` row is not reused.
4. A local smoke launch of the artifact shows the expected 128x96 navy panel and the 16x16
   orange square, with no private path or hostname in the artifact.

**Plans:** 4/4 plans complete

Plans:
- [x] 19-01-PLAN.md — Static-SDL3 Linux build, title ROM and dummy-driver smoke; pin SDL3 and record the redistribution assessment.
- [x] 19-02-PLAN.md — New `phase12-title-demo-release` rights row and identity checker; preserve the build-only row.
- [x] 19-03-PLAN.md — Launcher, README and NOTICE, repeatable tarball assembly and artifact verifier.
- [x] 19-04-PLAN.md — Independent scratch-tree rebuild and review; commit the phase artifact evidence.

### Phase 20: Prerelease workflow, Deck/ES-DE docs and claim

**Goal:** Make the prerelease repeatable and document the supported Deck and ES-DE commands
with an honest claim.

**Depends on:** Phase 19

**Requirements:** REL-03, REL-04, REL-05, REL-06, REL-07

**Success Criteria** (what must be TRUE):

1. A tag-triggered GitHub Actions workflow builds the artifact, verifies dependency digests,
   writes `SHA256SUMS`, and creates a GitHub prerelease; a rerun is cheap and repeatable.
2. The Steam Deck startup command and ES-DE custom-system command are documented, with the
   exact expected visual and the demo's limits.
3. The developer-preview claim block binds the source revision, core build identity, SDL3
   identity, host binary SHA-256 and artifact SHA-256, and makes no commercial-game,
   compatibility, accuracy, hardware or broad-support claim.
4. The rights, PII, provenance, host SDL lane and gate checks pass before publication.

**Plans:** 4/4 planned
- [x] 20-01-PLAN.md — Tag-triggered prerelease workflow, policy checker and publish helper.
- [x] 20-02-PLAN.md — Steam Deck and ES-DE install document with a machine checker.
- [x] 20-03-PLAN.md — v1.5 claim, artifact identity and release notes.
- [x] 20-04-PLAN.md — Independent release-readiness review.

### Phase 21: First prerelease and Deck verification

**Goal:** Publish `v1.5.0-preview.1`, verify the downloaded artifact, and establish the
standing milestone-close release cadence.

**Depends on:** Phase 20

**Requirements:** REL-03, REL-04, REL-05 (verification)

**Success Criteria** (what must be TRUE):

1. The prerelease is published from the exact tested artifact, with `SHA256SUMS` and release
   notes that state the developer-preview limits.
2. A clean download of the artifact verifies its checksum and launches the demo on a
   SteamOS-like system; the owner's Deck launch result is recorded as owner-attested evidence.
3. The ES-DE command is exercised with the bundled demo ROM.
4. The release receipt binds the tag, artifact digest, source revision, build identity and CI
   run ID, and the next milestone can reuse the same workflow as its close step.

**Plans:** 1/1 planned
- [x] 21-01-PLAN.md — Publish `v1.5.0-preview.1`, verify the download, and record the owner Deck steps.

**Cadence note:** the owner's 2026-12-10 direction makes a GitHub release the standing
milestone-close step. Phase 21 is the first application; later milestones reuse the workflow
after their own audit, complete and cleanup, and record why no release was cut when they have
no shippable artifact.

## Guardrails

- **G1** Keep the public C ABI and existing claims stable. This milestone adds a release lane,
  not a new emulator behavior.
- **G2** Scope the claim to the exact artifact and developer-preview tier; no commercial-game,
  compatibility, accuracy, hardware or broad-support claim.
- **G3** Count the v1.4 carry-ins; do not reopen them here. The paused Phase 18 work resumes
  after this milestone.
- **G4** Keep CI cheap and local-first; build the host lane only on the release tag, not on
  every pull request. Record the cold/warm cost.
- **G5** At most three phases; at most 12 initial and 15 total plans; four tasks and about 45
  minutes per plan. No decimal plan numbers.
- **G6** Derive expected demo output from the committed title oracle, not from the release run.
- **G7** Audit per-file provenance, rights and notices before the first upload; no protected
  content; no un-audited dependency.
- **G8** Release from the exact tested artifact; retain the artifact, checksum, build log and
  CI run ID.

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 19. Linux artifact and distribution-cleared demo | 4/4 | Complete    | 2026-12-10 |
| 20. Prerelease workflow, docs and claim | 4/4 | Complete    | 2026-12-10 |
| 21. First prerelease and Deck verification | 1/1 | Complete    | 2026-12-10 |
