# Phase 19 — Research

**Phase:** 19 — Linux artifact and distribution-cleared demo
**Date:** 2026-12-10
**Confidence:** HIGH for repository facts; MEDIUM for the external SDL3/SteamOS build details
(three researcher subagents were rate-limited; this file is grounded in the repository records
and the audited SDL3 facts, and the plan's first task is a cheap Linux build probe that resolves
the external unknowns).

## What exists

- `host/sdl/t64h_sdl_main.c`: `--rom PATH [--scale N]`; `--scale` 1..8, default 4.
- `host/sdl/t64h_sdl.c`: loads the ROM, calls `t64_machine_admit_rom`, pumps frames/audio/input.
- `host/CMakeLists.txt`: separate project, `find_package(tendies64 1.0 CONFIG REQUIRED)`,
  `T64H_SDL=ON`, `find_package(SDL3 3.2.0 CONFIG REQUIRED)`, no install rule, not in the gate.
- `scripts/check-host.sh build|run|sdl`: the moved-prefix host build and the SDL dummy-driver
  smoke lane.
- `scripts/build-title-fixture.sh`: assembles `fixtures/title/title.S` + `title.ld` with GNU
  Binutils 2.45 and produces `build/fixtures/phase12-title-s32k.z64` (7568 bytes).
- `fixtures/manifest.json` row `phase12-title-s32k`: `source_rights: authored-here`,
  `binary_rights: cleared`, `distribution: ["build-only"]`, with an explicit note that the
  generated ROM and payload are "not committed or uploaded."
- `docs/evidence/sdl3-host-dependency-audit.md`: SDL3 official source
  `github.com/libsdl-org/SDL`, release archive `SDL3-3.4.10.tar.gz`, zlib license, version floor
  3.2.0, link-only system package, source must not be copied into the repository (D4).
- `.github/workflows/ci.yml`: Linux `ubuntu-24.04`, macOS `macos-26`; pinned actions.

## Build strategy

1. **Core prefix:** build and install `t64_core` to a scratch prefix with the existing CMake
   presets/recipe (`cmake --install` or the install-check pattern).
2. **SDL3:** download the pinned official `SDL3-3.4.10.tar.gz`, verify its SHA-256, configure
   with `-DSDL_STATIC=ON -DSDL_SHARED=OFF` and a minimal backend set, build and install to the
   same prefix. Record the URL, digest, license and flags. Do not copy the source into the repo.
3. **Host:** configure `host/` with `CMAKE_PREFIX_PATH` pointing at the prefix, `T64H_SDL=ON`,
   and build `t64h_sdl`. Confirm the binary is statically linked to SDL3 (`ldd` shows no
   `libSDL3.so`).
4. **Demo ROM:** rebuild the authored title ROM with the pinned recipe and record its digest.
   Add a new manifest row `phase12-title-demo-release` with `distribution: ["release"]` and a
   rights record; preserve the build-only row.
5. **Package:** assemble `tendies64-preview/` with the binary, `demo.z64`, `run-tendies64.sh`,
   `README.md`, `LICENSE`, `NOTICE`, `SHA256SUMS`; create the `.tar.gz`.
6. **Smoke:** run the host under SDL dummy video/audio with a virtual gamepad (the existing
   `scripts/check-host.sh sdl` pattern) and compare the demo's expected frame/transcript to the
   committed title oracle; verify `ldd` has no missing library.

## Risks and cheap preflights

| Risk | Preflight |
|------|-----------|
| SDL3 3.4.10 static build fails on the Linux image | Build it in the existing `act` image before writing the workflow; record the flags. |
| The static binary still needs a SteamOS library | `ldd` the binary; if a library is missing, bundle it with a notice or adjust the SDL backend flags. |
| The demo ROM rights row is rejected | Run the rights scan on the new row; compare the rebuilt ROM digest to the existing build-only row. |
| The host cannot run under dummy drivers | Use the existing SDL smoke lane; if it skips, record the skip and use the headless host run. |
| Archive contains a private path | `strings`/PII scan the artifact and the release notes; run `scripts/pii-scan.sh --tree`. |

## Validation Architecture

| Layer | What it proves | Command |
|-------|----------------|---------|
| Build | The core prefix, static SDL3 and host build on Linux x86_64 | `sh scripts/check-host.sh build` plus the static-SDL3 build script |
| Link | No runtime SDL3 dependency and no missing library | `ldd build/.../t64h_sdl` and `readelf -d` |
| Demo | The expected 128x96 navy panel, orange square and input response | SDL dummy-driver smoke / title oracle comparison |
| Rights | The demo ROM row permits release and the artifact notices are present | `scripts/rights-scan.sh`, `scripts/check-provenance.sh` |
| Package | The tarball contains exactly the intended files and a valid `SHA256SUMS` | `tar -tzf`, `shasum -a 256 -c SHA256SUMS` |
| Hygiene | No private path, hostname or email in the artifact or docs | `scripts/pii-scan.sh --tree` and an artifact string scan |

**Manual/owner evidence (Phase 21):** the actual Steam Deck launch and the ES-DE command.

## Sources

- Repository files listed above.
- SDL3 official source and release archive: `https://github.com/libsdl-org/SDL/releases`
  (version 3.4.10, zlib license), as recorded in the existing audit.
- ES-DE custom systems documentation: to be verified in Phase 20 against the current ES-DE docs.
