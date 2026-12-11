#!/bin/sh
# Fixed-workload host benchmark: guest execution (fake clock, no SDL) vs the SDL shell total.
#   sh scripts/bench-host.sh [HOST_BUILD_DIR]
# The workload is the authored title ROM for 4,000,000 guest ticks. The Deck baseline from
# preview.3 is about 2.92M guest ticks/s with SDL presentation on the Deck's CPU.
set -eu
LC_ALL=C
export LC_ALL
ROOT=$(CDPATH= cd "$(dirname "$0")/.." && pwd -P)
BUILD=${1:-$ROOT/build/host-sdl}
ROM=$ROOT/build/fixtures/phase12-title-s32k.z64
[ -x "$BUILD/t64h_tests" ] || { echo "bench-host: missing $BUILD/t64h_tests (run: sh scripts/check-host.sh sdl)" >&2; exit 2; }
[ -x "$BUILD/t64h_sdl_smoke" ] || { echo "bench-host: missing $BUILD/t64h_sdl_smoke (run: sh scripts/check-host.sh sdl)" >&2; exit 2; }
echo "guest-only (fake clock, no SDL):"
"$BUILD/t64h_tests" --case bench --rom "$ROM"
echo "sdl-total (dummy drivers, presentation included):"
SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy "$BUILD/t64h_sdl_smoke" --bench "$ROM"
echo "deck baseline: 2.92M ticks/s total with SDL presentation (preview.3 owner measurement)"
