# Phase 20: Prerelease Workflow, Deck/ES-DE Docs and Claim - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-10
**Phase:** 20-prerelease-workflow-deck-esde-docs-and-claim
**Areas discussed:** Release workflow, Deck and ES-DE docs, Claim and notes

---

## Release workflow

| Option | Description | Selected |
|--------|-------------|----------|
| Tag push + manual dispatch | Tag push publishes; workflow_dispatch rehearses without publishing. | ✓ |
| Tag push only | Simpler, no dry-run path. | |
| Manual only | More control, but the cadence is not automatic. | |

**User's choice:** Not asked — reversible technical choice, decided autonomously.
**Notes:** The tag push is the cadence; the manual dispatch is the rehearsal.

| Option | Description | Selected |
|--------|-------------|----------|
| Native ubuntu-24.04 runner | Install the build packages and run the Phase 19 build script directly. | ✓ |
| Docker preflight on the runner | Reuse the local Docker path; slower and nested. | |

**User's choice:** Not asked — the runner is Linux x86_64; the local preflight remains the Docker rehearsal.

## Deck and ES-DE docs

| Option | Description | Selected |
|--------|-------------|----------|
| Verify the current ES-DE docs | Read the primary docs and write the exact config shape. | ✓ |
| Write from memory | Faster, but unverified. | |

**User's choice:** Not asked — the earlier research was inline and unverified, so the plan must verify.

## Claim and notes

| Option | Description | Selected |
|--------|-------------|----------|
| New v15 claim file | Additive; preserve the v1.4 claim. | ✓ |
| Edit v14 | Mutates a published claim block. | |

**User's choice:** Not asked — additive and reversible.

---

## Decided autonomously

[auto] [Workflow trigger] — Q: "Tag push, manual dispatch, or both?" → Selected: "Both; the tag push is the release trigger and workflow_dispatch is the dry run." (reversible technical — the trigger can change before the first release)
[auto] [Build lane] — Q: "Docker preflight or native runner?" → Selected: "Native ubuntu-24.04 runner with the same packages; the local preflight remains the Docker rehearsal." (reversible technical — the lane can change)
[auto] [Notes location] — Q: "Release notes in the workflow or a tracked file?" → Selected: "A tracked docs/release/<tag>.md file." (reversible technical — notes can be edited)
[auto] [Claim location] — Q: "New v15 claim file or edit v14?" → Selected: "New docs/claims/v15.md; preserve the v1.4 claim." (reversible technical — additive)
[auto] [ES-DE verification] — Q: "Write the config from memory or verify the current docs?" → Selected: "Verify against the current ES-DE documentation in the plan." (reversible technical — the doc can be corrected)

## Claude's Discretion

- Exact workflow step names, package list reuse, release-notes wording, ES-DE XML shape and the claim block's identity mechanism.

## Deferred Ideas

Phase 21 publication, general ROM admission, commercial-game compatibility, libretro, AppImage/Flatpak, saves, real-game audio/video, ES-DE game launching beyond the demo, stable releases, and the v1.4 Phase 18 resume.
