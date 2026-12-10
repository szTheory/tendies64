# Phase 19: Linux Artifact and Distribution-Cleared Demo - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-10
**Phase:** 19-linux-artifact-and-distribution-cleared-demo
**Areas discussed:** Artifact and SDL3, Demo content and rights, Build and verification

---

## Artifact and SDL3

| Option | Description | Selected |
|--------|-------------|----------|
| Tarball + launcher | A `.tar.gz` with the binary, demo ROM, launcher, docs and SHA256SUMS. | ✓ |
| AppImage | A single-file AppImage; needs audited packaging tooling. | |
| Flatpak | A Flatpak; heavier and needs a runtime decision. | |

**User's choice:** Not asked — reversible technical choice, decided autonomously.
**Notes:** The tarball is the smallest path to an installable Deck artifact; AppImage/Flatpak can be added later without breaking it.

| Option | Description | Selected |
|--------|-------------|----------|
| Static SDL3 | Link SDL3 3.4.10 statically from a pinned official source build. | ✓ |
| Bundled shared SDL3 | Ship `libSDL3.so` with an RPATH and notice. | |
| System SDL3 | Require SDL3 on the Deck; not reliable on SteamOS. | |

**User's choice:** Not asked — the static route removes a runtime dependency and uses the already-audited source.
**Notes:** The SDL3 source is not copied into the repo; the archive URL, digest and zlib notice are recorded.

## Demo content and rights

| Option | Description | Selected |
|--------|-------------|----------|
| New release row | Add `phase12-title-demo-release` with `distribution: ["release"]`, preserve the build-only row. | ✓ |
| Reuse build-only row | Change the existing row to release; mutates a reviewed row. | |
| No ROM | Ship the host only; the demo cannot run. | |

**User's choice:** Not asked — the owner's 2026-12-10 direction authorizes a public demo; the authored source is Apache-2.0 and the IPL3 is Unlicense.
**Notes:** The new row is the rights basis for the published ROM; the build-only row stays intact.

## Build and verification

| Option | Description | Selected |
|--------|-------------|----------|
| Linux container + act first | Build and smoke in the Linux image, then the hosted release job. | ✓ |
| Hosted only | Skip local preflight; slower feedback. | |
| macOS build | Wrong platform for the artifact. | |

**User's choice:** Not asked — local-first is the project rule.
**Notes:** The planning host is macOS, so the local smoke uses SDL dummy drivers and a virtual gamepad; the Deck check is Phase 21 owner evidence.

---

## Decided autonomously

[auto] [Format] — Q: "Which artifact format first?" → Selected: "A .tar.gz with a launcher." (reversible technical — a later AppImage can be added alongside)
[auto] [SDL3] — Q: "System SDL3, bundled shared library, or static link?" → Selected: "Static link from a pinned audited SDL3 3.4.10 source build." (reversible technical — the build recipe can change before publication)
[auto] [Rights row] — Q: "Reuse the build-only title row or add a release row?" → Selected: "Add a new distribution-cleared row and preserve the build-only row." (costly — the published ROM's rights basis is part of the artifact)
[auto] [Build lane] — Q: "Build on macOS, a Linux container, or a hosted runner?" → Selected: "Linux container/act first, then the hosted release job." (reversible technical — the lane can change)
[auto] [Smoke] — Q: "Require a Deck for Phase 19?" → Selected: "No; use the dummy-driver smoke locally and record the Deck check as Phase 21 owner evidence." (reversible technical — a later Deck check supersedes it)

## Claude's Discretion

- Exact archive layout, launcher flags, README wording, SDL3 CMake flags, and the local smoke script shape.

## Deferred Ideas

AppImage/Flatpak, libretro, general ROM admission, commercial-game compatibility, saves, real-game audio/video, ES-DE game launching beyond the demo, stable releases, and the v1.4 Phase 18 resume.
