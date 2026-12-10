# Phase 19 — SDL3 static-redistribution assessment

**Date:** 2026-12-10
**Scope:** the static SDL3 dependency of the Linux x86_64 release artifact for the v1.5 Steam
Deck developer preview.
**Original audit:** [SDL3 host dependency audit](sdl3-host-dependency-audit.md) (link-only system
package; unchanged by this assessment).

## New use

The Phase 19 release artifact statically links SDL3 3.4.10 into the shipped `t64h_sdl` binary.
The SDL3 binary code is therefore redistributed inside the release artifact. This is a new use
relative to the original audit's link-only system-package boundary; the original audit is not
edited.

## License and notice duty

SDL3 is distributed under the zlib license, SPDX identifier `Zlib`. The zlib license requires
that the notice may not be removed or altered from any source distribution. The copyright line
is:

    Copyright (C) 1997-2026 Sam Lantinga

The release artifact carries the full zlib license text, the copyright line, the source URL and
the recorded SHA-256 in `release/tendies64-preview/NOTICE` (created in plan 19-03).

## Recorded identity

- Version: 3.4.10
- URL: https://github.com/libsdl-org/SDL/releases/download/release-3.4.10/SDL3-3.4.10.tar.gz
- SHA-256: 12b34280415ec8418c864408b93d008a20a6530687ee613d60bfbd20411f2785
- SPDX license: Zlib
- CMake flags: `SDL_STATIC=ON`, `SDL_X11=ON`, `SDL_X11_XSCRNSAVER=OFF`, `SDL_WAYLAND=ON`,
  `SDL_ALSA=ON`, `SDL_PULSEAUDIO=ON`
- Required backends: `SDL_VIDEO_DRIVER_X11`, `SDL_VIDEO_DRIVER_WAYLAND`,
  `SDL_AUDIO_DRIVER_ALSA`, `SDL_AUDIO_DRIVER_PULSEAUDIO`

The archive is pinned in `scripts/release/sdl3.lock`; `scripts/release/build-linux.sh
--verify-lock` checks the recorded digest against the cached archive, and a one-hex-digit
mutation is refused with exit 1.

## Source handling

SDL3 source is extracted only under the ignored `build/release/sdl3-src` directory. It is never
copied into the tracked tree, and the repository does not vendor or track SDL3 source.

## Conclusion

Redistribution of the statically linked SDL3 binary is permitted with the zlib notice. This
assessment makes no vulnerability, hardware, accuracy or compatibility claim; it records the
notice duty and the exact dependency identity for the release artifact.
