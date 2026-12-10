# Phase 19: Linux Artifact and Distribution-Cleared Demo - Context

**Gathered:** 2026-12-10
**Status:** Ready for planning

<domain>
## Phase Boundary

Produce a reproducible Linux x86_64 `.tar.gz` artifact of the `t64h_sdl` title-fixture host with
statically linked SDL3 from a pinned audited source, a distribution-cleared authored demo ROM,
a launcher, README, LICENSE/NOTICE and `SHA256SUMS`; verify it launches the expected demo. This
phase does not publish the prerelease, write the ES-DE docs or make a public claim; those are
Phase 20. It does not add general ROM admission or commercial-game compatibility.

</domain>

<decisions>
## Implementation Decisions

### Artifact and SDL3
- The first artifact is a `.tar.gz`, not an AppImage or Flatpak. — **Reversibility:** costly — the first published artifact format becomes the documented install path, but a later AppImage can be added alongside without breaking the tarball.
- SDL3 is statically linked into `t64h_sdl` from a pinned official SDL3 3.4.10 source archive built in the release job; record the archive URL, SHA-256, license (zlib) and build flags. Do not copy SDL3 source into the repository or add it as a tracked dependency. — **Reversibility:** costly — the static build becomes the release artifact's dependency identity; switching to a bundled shared library later changes the artifact and its notices.
- The artifact is assembled by a release script/workflow, not by a new `cmake --install` rule in `host/`. — **Reversibility:** reversible — the package layout is a script change.
- Artifact name: `tendies64-preview-linux-x86_64-v1.5.0-preview.N.tar.gz`; contents at the archive root under `tendies64-preview/`. — **Reversibility:** reversible — a naming change is local.

### Demo content and rights
- Add a NEW manifest row `phase12-title-demo-release` with the same authored source
  (`fixtures/title/title.S`), the same pinned GNU Binutils 2.45 recipe and the same Unlicense
  IPL3, with `distribution: ["artifact"]` (the schema's release-capable channel; the schema has
  no `release` value) and a rights record that names the Apache-2.0 source,
  the zlib SDL3 notice and the Unlicense IPL3 notice. Preserve the existing build-only
  `phase12-title-s32k` row unchanged. — **Reversibility:** one-way — once a ROM is published
  under a rights record, the distribution basis is part of the public artifact; a later change
  must be a correction, not a silent relabel.
- The demo ROM is the existing Phase 12 title fixture: a 128x96 navy panel with a 16x16 orange
  square at neutral (56,40) moving under input. Its expected output comes from the committed
  title oracle, not from the release run. — **Reversibility:** reversible — the demo content
  can be swapped for another authored fixture before publication.
- No protected IPL/PIF/firmware or commercial ROM content is included. — **Reversibility:** one-way — a rights violation cannot be undone after publication.

### Build and verification
- Build the host on Linux x86_64 in the existing `act`/Docker Linux image locally first, then in
  the GitHub release job; `ldd` the binary and require no missing library. — **Reversibility:** reversible — the build environment can change.
- The local smoke launch uses SDL's dummy video/audio drivers and a virtual gamepad, plus the
  host's existing self-check, because the planning host is macOS. The owner's Deck launch is
  the owner-attested acceptance evidence for Phase 21. — **Reversibility:** reversible — a
  later native Deck check supersedes the local smoke.
- Keep the existing gate green; the host lane is not a gate step. — **Reversibility:** reversible.

### Decided autonomously
- [Format] Q: 'Which artifact format first?' → Selected: 'A .tar.gz with a launcher.' — A tarball needs no new packaging tool and is reversible.
- [SDL3] Q: 'System SDL3, bundled shared library, or static link?' → Selected: 'Static link from a pinned audited SDL3 3.4.10 source build.' — The static binary removes the runtime dependency on SteamOS; the source is already audited and is not tracked in the repo.
- [Rights row] Q: 'Reuse the build-only title row or add a release row?' → Selected: 'Add a new distribution-cleared row and preserve the build-only row.' — The existing row's build-only meaning stays intact; the new row carries the release rights basis.
- [Build lane] Q: 'Build on macOS, a Linux container, or a hosted runner?' → Selected: 'Linux container/act first, then the hosted release job.' — The artifact is Linux-only and the project is local-first.
- [Smoke] Q: 'Require a Deck for Phase 19?' → Selected: 'No; use the dummy-driver smoke locally and record the Deck check as Phase 21 owner evidence.' — The planning host is macOS and the Deck is owner-held.

### Claude's Discretion
- Exact archive layout, launcher flags, README wording, SDL3 CMake flags, and the local smoke
  script shape, within the recorded decisions and the project's plan caps.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `host/CMakeLists.txt` and `host/sdl/t64h_sdl_main.c`: the `--rom PATH [--scale N]` CLI.
- `scripts/check-host.sh`: the local host build/run/SDL lane and the moved-prefix pattern.
- `scripts/build-title-fixture.sh`: the authored title ROM recipe.
- `fixtures/manifest.json`: the title row and its rights record; `fixtures/title/title.S`,
  `title.ld`, `title-spec.md`, `title.expected.json`.
- `docs/evidence/sdl3-host-dependency-audit.md`: SDL3 source/version/license facts.
- `.github/workflows/ci.yml`: the existing Linux/macOS gate jobs and action pins.
- `docs/claims/TEMPLATE.md`: the claim block format for Phase 20.

### Established Patterns
- Additive manifest rows; never mutate a reviewed row.
- Build-only generated binaries stay ignored; a release artifact is assembled outside the tree.
- Rights/PII/provenance scans before any documentation or evidence commit.
- Local-first CI: cheap checks and the `act` image before hosted runs.

### Integration Points
- New release build script/workflow to the host project and the core install prefix.
- New manifest row to the existing title fixture build and rights record.
- Artifact assembly to the Phase 20 release workflow.

</code_context>

<specifics>
## Specific Ideas

The owner wants a Steam Deck-installable prerelease as soon as possible, but chose the demo-first
path: the current title-fixture host, clearly labelled as not running commercial games. The
artifact must be honest, checksummed and installable, and the next milestone (v1.6) is the
general compatibility path that makes the owner's games run.

Use these records: `.planning/decisions/2026-12-10-steam-deck-release.md`,
`.planning/workstreams/steam-deck-preview/REQUIREMENTS.md` and `ROADMAP.md`,
`.planning/research/v1.5-fanout/RESEARCH-SUMMARY.md`, `docs/evidence/sdl3-host-dependency-audit.md`,
`fixtures/manifest.json`, `scripts/build-title-fixture.sh`, `scripts/check-host.sh`,
`docs/claims/phase12.md`.

</specifics>

<deferred>
## Deferred Ideas

AppImage/Flatpak packaging, a libretro core, general ROM admission, commercial-game
compatibility, saves, real-game audio/video, ES-DE game launching beyond the demo, stable
releases, and the v1.4 Phase 18 resume all remain outside this phase.

</deferred>
