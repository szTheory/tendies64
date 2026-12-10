---
phase: 19-linux-artifact-and-distribution-cleared-demo
plan: 19-01
status: complete
requirements: [REL-01]
commits: ["81baad3"]
plan_head_before: "362f7ab"
plan_head_after: "81baad3"
---

# 19-01 SUMMARY — Static-SDL3 Linux host artifact

## What was built

- `scripts/release/sdl3.lock` — pins SDL3 3.4.10 by official URL, full SHA-256
  (`12b34280415ec8418c864408b93d008a20a6530687ee613d60bfbd20411f2785`), Zlib license and the
  four required backends.
- `scripts/release/build-linux.sh` — verifies the lock, fetches the archive, extracts it under
  the ignored `build/release/sdl3-src`, builds the core prefix, builds SDL3 static with X11,
  Wayland, ALSA and PulseAudio, checks the generated build-tree `SDL_build_config.h`, builds
  the pinned title ROM, configures the host, and runs the dummy-driver smoke and title-oracle
  comparison. It records `build/release/build-info.txt`.
- `scripts/release/linux-preflight.sh` — runs the build in `ubuntu:24.04` linux/amd64 with the
  required dev packages and a container-local `build/tools` tree.
- `docs/evidence/phase19-sdl3-redistribution.md` — the static-redistribution assessment with the
  zlib notice duty, exact dependency identity and source-handling rule.

## Verification

- `sh scripts/release/build-linux.sh --verify-lock` → cached archive digest matches the lock.
- Mutated-lock negative control → exit 1.
- `sh scripts/release/linux-preflight.sh --all` → exit 0:
  - core build and install OK;
  - SDL3 3.4.10 static build with `SDL_VIDEO_DRIVER_X11`, `SDL_VIDEO_DRIVER_WAYLAND`,
    `SDL_AUDIO_DRIVER_ALSA`, `SDL_AUDIO_DRIVER_PULSEAUDIO` all `1`;
  - host build OK; `[host-sdl] PASS`, title oracle passed, static SDL3 confirmed.
- Binary: `build/release/host-build/t64h_sdl`, 4,686,168 bytes, SHA-256
  `6a4e713762078301d34e4562b8a887e492c220b124b899c254eec4c5e9c0282b`.
- Title ROM: 7,568 bytes, SHA-256
  `dfe77f5856aa2069d7f44671770c336e0958d03e7ec2bca31b0ad89383a7d684`.
- `sh scripts/pii-scan.sh --tree` → findings=0.

## Deviations

1. The first SDL3 configure failed on optional X11 XScrnSaver; disabled with
   `-DSDL_X11_XSCRNSAVER=OFF`.
2. The second configure failed on XTEST; added `libxtst-dev` (plus `libxrender-dev`,
   `libxinerama-dev`, `libxss-dev`) to the container package list.
3. The third configure found X11 but not Wayland because `egl.pc` was missing; added
   `libegl1-mesa-dev` and `wayland-protocols`.
4. The first executor was interrupted by a provider rate limit before committing; the
   orchestrator completed Task 2 and committed the verified work. The build and smoke evidence
   is from the successful `--all` run.

## Notes for later plans

- The artifact's static SDL3 is confirmed; plan 19-03 packages it.
- The demo ROM still uses the build-only `phase12-title-s32k` row locally; plan 19-02 adds the
  distribution-cleared `phase12-title-demo-release` row.
- No push, tag, release or hosted run was performed.
