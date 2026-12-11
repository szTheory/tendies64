# Phase 21: First Prerelease and Deck Verification - Context

**Gathered:** 2026-12-10
**Status:** Ready for planning

<domain>
## Phase Boundary

Publish the first public GitHub prerelease from the exact tested artifact, verify a clean
download, and record the owner's Steam Deck result. This is the milestone-close release; it does
not add new emulator behavior. The release is a developer preview of the authored demo, not a
commercial-game emulator.

</domain>

<decisions>
## Implementation Decisions

### Publication
- Push the verified `main` and create the annotated tag `v1.5.0-preview.1`; the tag push triggers
  `.github/workflows/release-host.yml`. — **Reversibility:** one-way — a published prerelease tag and its assets are public.
- The workflow builds the artifact from the tag, runs the gate and scans, writes the tarball-level
  `SHA256SUMS`, and creates the prerelease with `--prerelease`. No stable release. —
  **Reversibility:** one-way — the release is public; corrections are new prereleases.
- Record the workflow run ID, release URL, artifact SHA-256 and size in
  `docs/evidence/phase21-release.md`. — **Reversibility:** reversible — evidence can be amended.

### Deck verification
- Provide the exact download/verify/launch steps and the ES-DE command; the owner runs them on
  the Deck. The owner's confirmation is owner-attested evidence, not automated. —
  **Reversibility:** reversible — a later confirmation or issue updates the record.
- REL-04 is completed only when the owner confirms the demo panel and input response; if the
  owner has not run it yet, record the release as published and REL-04 as pending owner
  confirmation. Do not claim a Deck result that did not happen. — **Reversibility:** one-way — a false hardware claim cannot be withdrawn safely.

### Decided autonomously
- [Release notes] Q: 'Reuse docs/release/v1.5.0-preview.1.md or write new notes?' → Selected: 'Reuse the tracked notes; the publish helper appends the CI-built artifact digest.' — The notes are reviewed and versioned.
- [Verification] Q: 'Verify the downloaded artifact locally or trust the workflow?' → Selected: 'Download and verify the published tarball and SHA256SUMS locally.' — The release must be independently checkable.
- [Deck result] Q: 'Block the release on the Deck result?' → Selected: 'No; publish, then record the owner result when available.' — The release is installable and honest; the Deck result is separate evidence.

### Claude's Discretion
- Exact run-watch mechanics, evidence-doc wording and the owner-result template.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `.github/workflows/release-host.yml`, `scripts/release/publish-prerelease.sh`,
  `scripts/release/artifact-identity.sh`, `scripts/release/verify-artifact.sh`.
- `docs/release/v1.5.0-preview.1.md`, `docs/install/steam-deck.md`, `docs/claims/v15.md`.
- `docs/evidence/phase19-artifact.md`, `docs/evidence/phase20-release-readiness.md`.

### Established Patterns
- Release from the exact tested artifact; retain the run ID and digest.
- PII/rights/provenance checks before publication.
- Owner-attested hardware results are recorded separately from automated evidence.

### Integration Points
- The tag push to the release workflow.
- The published release to the evidence doc and the owner Deck steps.

</code_context>

<specifics>
## Specific Ideas

The owner wants a consistent cadence: every milestone closes with a GitHub release from the
exact tested artifact. Phase 21 is the first application and the v1.5 milestone close. The
release is a developer preview of one authored demo ROM; the general-compatibility milestone
follows.

Use these records: `.planning/decisions/2026-12-10-steam-deck-release.md`,
`.planning/workstreams/steam-deck-preview/REQUIREMENTS.md`, `ROADMAP.md`,
`docs/evidence/phase19-artifact.md`, `docs/evidence/phase20-release-readiness.md`,
`docs/release/v1.5.0-preview.1.md`, `docs/install/steam-deck.md`.

</specifics>

<deferred>
## Deferred Ideas

General ROM admission, commercial-game compatibility, libretro, AppImage/Flatpak, saves,
real-game audio/video, ES-DE game launching beyond the demo, stable releases, and the v1.4
Phase 18 resume.
</deferred>
