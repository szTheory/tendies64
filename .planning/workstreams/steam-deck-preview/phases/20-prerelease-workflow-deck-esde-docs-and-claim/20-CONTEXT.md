# Phase 20: Prerelease Workflow, Deck/ES-DE Docs and Claim - Context

**Gathered:** 2026-12-10
**Status:** Ready for planning

<domain>
## Phase Boundary

Make the developer-preview prerelease repeatable and document it honestly: a tag-triggered
GitHub Actions workflow that builds, verifies and publishes the Phase 19 artifact as a
prerelease; the supported Steam Deck and ES-DE commands; the v1.5 claim block and release
notes with the exact limits. This phase does not publish the first release (Phase 21) and does
not add general ROM admission, commercial-game compatibility or a libretro core.

</domain>

<decisions>
## Implementation Decisions

### Release workflow
- Add `.github/workflows/release-host.yml`, triggered by a `v1.5.0-preview.*` tag push and by
  `workflow_dispatch`; `ubuntu-24.04`, `permissions: contents: write`. — **Reversibility:** costly — the workflow becomes the release path; changing its trigger or permissions is a reviewed change.
- The job installs the same build packages as the local preflight, runs
  `sh scripts/release/build-linux.sh --all` natively (Linux x86_64, no Docker), then
  `sh scripts/gate.sh`, the rights/provenance/claims/PII scans, and
  `scripts/check-ci-yml.sh --file .github/workflows/release-host.yml` before upload. — **Reversibility:** costly — the gate order is the release evidence.
- Publish with the pinned `actions/checkout@3d3c42e5aac5ba805825da76410c181273ba90b1` (v7.0.1)
  and the `gh` CLI: `gh release create "$TAG" --prerelease --title ... --notes-file ...`
  with the tarball and a tarball-level `SHA256SUMS` file. No un-audited third-party action. —
  **Reversibility:** costly — the published release's provenance depends on the pinned actions.
- The release notes live in `docs/release/<tag>.md` and state the developer-preview limits,
  the install/launch command, the ES-DE command and the artifact SHA-256. — **Reversibility:** reversible — notes can be edited before publication.
- No stable tag or stable release; the workflow marks every release as a prerelease. —
  **Reversibility:** one-way — a stable release cannot be un-published safely.

### Deck and ES-DE documentation
- Add `docs/install/steam-deck.md` with the exact extract/launch command, the non-Steam-game
  step, the expected visual and the demo limits. — **Reversibility:** reversible — docs.
- Add the ES-DE custom-system command in the same doc, verified against the current ES-DE
  documentation (primary source) in this phase; do not invent the config shape. —
  **Reversibility:** reversible — docs.
- The demo is the only content; do not imply commercial-game or ES-DE game launching beyond
  the demo. — **Reversibility:** one-way — a false claim cannot be silently withdrawn.

### Claim and release notes
- Add `docs/claims/v15.md` with a developer-preview claim block that binds the source revision,
  the core build identity, the SDL3 version/digest, the host binary SHA-256 and the artifact
  SHA-256, and states the demo limits. If the claim block schema cannot carry an identity, put
  it in the surrounding prose plus `docs/evidence/phase19-artifact.md` and reference that
  receipt from the block's `oracle_revision`. — **Reversibility:** costly — the claim is the public statement.
- Keep the reserved words out and validate with `scripts/check-claims.sh` and
  `repo.claim-wording`. Do not add v15 to the RSP-specific `scripts/check-claim-wording.py`
  RECORDS (the amended v1.4 decision). — **Reversibility:** reversible — the claim can be corrected before publication.

### Decided autonomously
- [Workflow trigger] Q: 'Tag push, manual dispatch, or both?' → Selected: 'Both; the tag push is the release trigger and workflow_dispatch is the dry run.' — A manual dispatch lets us rehearse without publishing.
- [Build lane] Q: 'Docker preflight or native runner?' → Selected: 'Native ubuntu-24.04 runner with the same packages; the local preflight remains the Docker rehearsal.' — The runner is Linux x86_64 and the local-first rule is already satisfied.
- [Notes location] Q: 'Release notes in the workflow or a tracked file?' → Selected: 'A tracked `docs/release/<tag>.md` file.' — Reviewable and versioned.
- [Claim location] Q: 'New v15 claim file or edit v14?' → Selected: 'New `docs/claims/v15.md`; preserve the v1.4 claim.' — Additive and reversible.
- [ES-DE verification] Q: 'Write the config from memory or verify the current docs?' → Selected: 'Verify against the current ES-DE documentation in the plan.' — The earlier research was inline and unverified.

### Claude's Discretion
- Exact workflow step names, package list reuse, release-notes wording, ES-DE XML shape and the
  claim block's identity mechanism, within the recorded decisions and plan caps.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `scripts/release/build-linux.sh` (`--all`), `verify-artifact.sh`, `check-demo-row.py`.
- `scripts/check-ci-yml.sh` (workflow policy scanner), `scripts/gate.sh`, the rights/PII/
  provenance/claims scanners.
- `.github/workflows/ci.yml` for the pinned action style and the Linux runner.
- `docs/claims/TEMPLATE.md`, `docs/claims/v14.md`, `scripts/check-claims.sh`.
- `docs/evidence/phase19-artifact.md` (Phase 19) for the artifact identity.

### Established Patterns
- Pinned actions, local-first checks, cheap scans before long steps.
- Additive claims; preserve older blocks.
- Release from the exact tested artifact; retain the artifact and receipt.

### Integration Points
- The new workflow to the Phase 19 build/verify scripts.
- The Deck/ES-DE docs to the artifact's launcher and demo ROM.
- The v15 claim to the Phase 19 evidence receipt and the release notes.

</code_context>

<specifics>
## Specific Ideas

The owner wants a consistent cadence: every milestone closes with a GitHub release from the
exact tested artifact. Phase 20 builds the reusable workflow and the public-facing docs; Phase
21 publishes the first prerelease and records the owner's Deck result. The release must be
honest: developer preview, one authored demo ROM, no commercial-game compatibility.

Use these records: `.planning/decisions/2026-12-10-steam-deck-release.md`, the v1.5
`REQUIREMENTS.md` and `ROADMAP.md`, `docs/evidence/phase19-artifact.md`,
`docs/evidence/phase19-sdl3-redistribution.md`, `scripts/release/*`, `scripts/check-ci-yml.sh`,
`docs/claims/TEMPLATE.md`, `.github/workflows/ci.yml`.

</specifics>

<deferred>
## Deferred Ideas

Publishing the first release (Phase 21), general ROM admission, commercial-game compatibility,
libretro, AppImage/Flatpak, saves, real-game audio/video, ES-DE game launching beyond the demo,
stable releases, and the v1.4 Phase 18 resume.
</deferred>
