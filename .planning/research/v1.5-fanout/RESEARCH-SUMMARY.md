# v1.5 research summary — Steam Deck Developer Preview

**Date:** 2026-12-10. Three parallel researcher subagents were attempted and all were
rejected by the provider with HTTP 429 before reporting. This summary is completed inline
from the repository's own records and primary sources; it is marked as such so no one
mistakes it for the intended independent fan-out. A later review should re-check the
external facts (ES-DE config shape, SDL3 build) before publication.

## 1. Packaging and release

- **First format: `.tar.gz`.** It needs no new packaging tool and works from ES-DE and a
  Steam Deck non-Steam-game entry. AppImage and Flatpak are later options, not the first
  release.
- **Artifact contents:** `t64h_sdl` (single binary, SDL3 linked in), the distribution-cleared
  demo ROM, `run-tendies64.sh` launcher, `README.md`, `LICENSE`, `NOTICE`, `SHA256SUMS`.
- **SDL3 strategy: static link from a pinned source build in CI.** The host's
  `find_package(SDL3 3.2.0 CONFIG)` and the audit (`docs/evidence/sdl3-host-dependency-audit.md`)
  allow a system package only; SDL3 source must not be copied into the repository (D4).
  Building SDL3 3.4.10 from the official release archive in the CI job, installing to a
  prefix, and linking `SDL_STATIC=ON` keeps the repository clean, avoids a bundled `.so`,
  and removes the runtime SDL3 dependency on SteamOS. Record the archive URL, SHA-256,
  license (zlib) and the exact build flags. Static SDL3 still links system X11/Wayland/audio
  libraries that SteamOS provides.
- **Build recipe:** build and install `t64_core` to a prefix, then configure `host/` with
  `CMAKE_PREFIX_PATH` (the existing `scripts/check-host.sh build` pattern) plus the static
  SDL3 prefix. The host has no install rule today; the release package is assembled by the
  workflow, not by `cmake --install`.
- **Release workflow:** a new `.github/workflows/release-host.yml` triggered on tags matching
  `v1.5.0-preview.*`; `ubuntu-24.04` job; fetch the pinned SDL3 archive and verify its
  digest; build; package; write `SHA256SUMS`; create the GitHub prerelease with the existing
  pinned `actions/checkout` and the `gh` CLI. No un-audited actions.
- **Identity:** record source revision, `t64-build-v1-…` core identity, SDL3 version/digest,
  host binary SHA-256, artifact SHA-256 and tag in a portable receipt.

## 2. Steam Deck and ES-DE

- **Install:** extract to `~/Applications/tendies64-preview/`, run
  `./run-tendies64.sh` (or `t64h_sdl --rom demo.z64 --scale 4`). Add the launcher as a
  non-Steam game for Game Mode. The demo is a 128x96 navy panel with a 16x16 orange square
  that moves under input; it is not a commercial game.
- **ES-DE:** add a custom system under
  `~/.emulationstation/custom_systems/es_systems.xml` with the N64 extensions
  (`.z64 .n64 .v64`), a ROM path for the demo, and a command template pointing at the
  launcher with `%ROM%`. `es_find_rules.xml` can name the emulator for discovery. Verify the
  exact element/attribute shape against the ES-DE documentation at implementation; this
  summary is not a substitute for that check.
- **Input/display:** the SDL shell already maps keyboard and virtual-gamepad input; the Deck's
  controls arrive through SDL3. Use the default SDL video driver; `--scale 4` is the recorded
  demo scale. Fullscreen/Wayland specifics must be verified on the Deck.
- **Verification:** launch the demo and confirm the navy panel, the orange square at neutral
  (56,40), and movement under input. A screenshot or short recording from the owner is the
  acceptance evidence.
- **Limits:** no commercial games, no arbitrary ROM admission, no saves, no real-game audio,
  no ES-DE game launching beyond the demo.

## 3. Rights, claims and quality

- **Title fixture is `distribution: ["build-only"]`.** `fixtures/manifest.json` row
  `phase12-title-s32k` says the generated ROM and payload are local build outputs and are
  "not committed or uploaded." A self-contained demo therefore needs a **new
  distribution-cleared manifest row** (same authored source `fixtures/title/title.S`, same
  pinned recipe and Unlicense IPL3) with `distribution: ["release"]` and a rights record.
  The source is Apache-2.0 and the IPL3 is Unlicense; the owner's 2026-12-10 release direction
  authorizes the change. Do not silently reuse the build-only row.
- **Notices:** Apache-2.0 for the authored host/ROM source, zlib for SDL3, Unlicense for the
  embedded IPL3, and the repository `NOTICE`. The artifact must carry them.
- **Claim wording:** a `developer-preview` claim block that binds the exact build, source
  revision, artifact SHA-256 and demo ROM digest, and states: does not run commercial games,
  admits only the bundled authored demo, makes no compatibility, accuracy, hardware,
  performance or broad-support claim. No reserved words.
- **Gates before publication:** `scripts/pii-scan.sh --tree`, rights scan, provenance check,
  the gate, the host SDL lane, artifact hash verification, and a check that no private path
  or hostname appears in the artifact or release notes. Run the cheap scans first.
- **Release identity:** retain the exact artifact, `SHA256SUMS`, build log, source revision and
  core identity; bind them in the release receipt.

## Highest-risk unknowns

1. **SDL3 static build on Linux** — whether the pinned SDL3 source builds static cleanly on the
   CI image and which system libraries the resulting binary still needs on SteamOS. Cheap
   preflight: build the host in the `act`/Docker Linux image with static SDL3 and run
   `ldd` on the binary.
2. **Distribution-cleared demo ROM** — the manifest change and rights record must be reviewed
   before the first upload. Cheap preflight: add the row, rebuild the ROM, compare its digest
   to the existing build-only row, and run the rights scan.
3. **ES-DE config shape** — verify against the current ES-DE docs before documenting it.
4. **SteamOS runtime libraries** — `ldd` the artifact on a SteamOS-like image; if a library is
   missing, bundle it with a notice or adjust the SDL build flags.
