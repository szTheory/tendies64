# Phase 19 — Linux developer-preview artifact evidence

**Date:** 2026-12-10
**Scope:** the exact Linux x86_64 developer-preview artifact built in Phase 19. The artifact is
a demo host for one authored ROM, not a general N64 emulator.

## Result

The Phase 19 build produced a single `.tar.gz` artifact containing the host, the authored demo
ROM, a launcher, README, LICENSE, NOTICE and `SHA256SUMS`. It builds reproducibly from the
pinned recipe, passes the independent verifier, and runs the demo under SDL dummy drivers. The
artifact is ignored under `build/release/dist/` and is not uploaded in this phase.

## Release identity

- Artifact: `tendies64-preview-linux-x86_64-v1.5.0-preview.1.tar.gz`
- Size: 1,867,562 bytes
- SHA-256: `fa42bfb29bf90323d115e2b25cb162adc2a046974a6311d0b068bc4ed5231f8d`
- Artifact build head: `a605afd` (the later commits to the evidence head are docs/planning only)
- Evidence head: `52189ce203c87e595b187f8b6d49ad2bdc51726c`

## Dependency identity

- SDL3 3.4.10, statically linked into `t64h_sdl`
- Official URL: https://github.com/libsdl-org/SDL/releases/download/release-3.4.10/SDL3-3.4.10.tar.gz
- SHA-256: `12b34280415ec8418c864408b93d008a20a6530687ee613d60bfbd20411f2785`
- License: zlib, SPDX identifier `Zlib`; notice in `NOTICE`
- Enabled backends: `SDL_VIDEO_DRIVER_X11`, `SDL_VIDEO_DRIVER_WAYLAND`,
  `SDL_AUDIO_DRIVER_ALSA`, `SDL_AUDIO_DRIVER_PULSEAUDIO`
- Build flags: `SDL_STATIC=ON`, `SDL_X11=ON`, `SDL_X11_XSCRNSAVER=OFF`, `SDL_WAYLAND=ON`,
  `SDL_ALSA=ON`, `SDL_PULSEAUDIO=ON`

## Build environment

- Image: `ubuntu:24.04`, linux/amd64
- cmake 3.28.3-1build7, ninja-build 1.11.1-2, build-essential 12.10ubuntu1,
  binutils 2.42-4ubuntu2.11, gcc 13.3.0
- Fixture toolchain: pinned GNU Binutils 2.45 (the authored title ROM recipe)

## Demo identity

- Demo ROM: `build/fixtures/phase12-title-s32k.z64`, 7,568 bytes,
  SHA-256 `dfe77f5856aa2069d7f44671770c336e0958d03e7ec2bca31b0ad89383a7d684`
- Manifest rows: `phase12-title-demo-release` (distribution `["artifact"]`, the release channel)
  and the unchanged build-only `phase12-title-s32k`
- Oracle: `fixtures/title/title_oracle.py`, revision
  `sha256:26ec0fb8702b2fa9cad0b3671361274e52a18beb7ef43a671d4f8b76ab347de8`; neutral frame
  digest `8227044b9a781c302a8d3130fc67645289acd2c5bc9fd79805f3be6fedca79d3`

## Binary identity

- `t64h_sdl`: 4,686,168 bytes,
  SHA-256 `6a4e713762078301d34e4562b8a887e492c220b124b899c254eec4c5e9c0282b`
- ELF64 x86-64; `ldd` reports no missing library and no `libSDL3`; `readelf -d` has no SDL3
  `NEEDED` entry
- Maximum GLIBC symbol version: `GLIBC_2.38` (a compatibility proxy; the SteamOS/Deck run is
  Phase 21 owner-attested evidence and is not claimed here)

## Verification results

- `[host-sdl] PASS`; title oracle passed; static SDL3 confirmed.
- Tarball inventory is exactly eight entries: `tendies64-preview/`, `LICENSE`, `NOTICE`,
  `README.md`, `SHA256SUMS`, `demo.z64`, `run-tendies64.sh`, `t64h_sdl`.
- `sha256sum -c SHA256SUMS` passes inside the extracted artifact.
- The packaged launcher resolves its own directory, execs the packaged `t64h_sdl` with the
  packaged `demo.z64`, and stays running to the 3-second dummy-driver timeout (exit 124).
- Two packaging runs from the same built tree produce the same tarball digest.
- Independent scratch rebuild: artifact 1,889,586 bytes,
  SHA-256 `1a35799b7e5fba4bfd871d3cd59f455125cf93db35e3a01128e6d8b89f723478`; its verifier
  passed and its demo ROM digest matches. The tarball and binary digests differ from the phase
  artifact (embedded build paths); no bit-identical rebuild is claimed.
- Main-tree gate: `[gate] PASS`, 455 tests, 200 s.

## Scans

- Rights: findings 0
- Provenance: errors 0
- Claims: 33 blocks, errors 0
- Docs: ok
- PII: findings 0

## Limits

- The exact artifact is the only tested object; a bit-identical rebuild is not claimed.
- The maximum GLIBC symbol version is a proxy. The Steam Deck result is Phase 21 owner-attested
  evidence and is not evidence here.
- The preview plays one authored demo ROM. It does not run commercial games, admits no general
  ROMs, and makes no save, real-game audio or video, compatibility, accuracy, hardware,
  performance or broad-support statement.
