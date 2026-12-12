#!/bin/sh
# Fixed-workload host benchmark: guest execution (fake clock, no SDL) vs the SDL shell total.
#   sh scripts/bench-host.sh [HOST_BUILD_DIR]
# The default workload is the authored title ROM for 4,000,000 guest ticks. The Deck baseline from
# preview.3 is about 2.92M guest ticks/s with SDL presentation on the Deck's CPU.
#
# T64_BENCH_ROM selects another image and T64_BENCH_TICKS overrides the guest-only tick target.
# Neither value is ever printed: a local image path is private (PRIV-01).
set -eu
LC_ALL=C
export LC_ALL
ROOT=$(CDPATH= cd "$(dirname "$0")/.." && pwd -P)
BUILD=${1:-$ROOT/build/host-sdl}
ROM=${T64_BENCH_ROM:-$ROOT/build/fixtures/phase12-title-s32k.z64}
TICKS=${T64_BENCH_TICKS:-}
[ -x "$BUILD/t64h_tests" ] || { echo "bench-host: missing $BUILD/t64h_tests (run: sh scripts/check-host.sh sdl)" >&2; exit 2; }
[ -x "$BUILD/t64h_sdl_smoke" ] || { echo "bench-host: missing $BUILD/t64h_sdl_smoke (run: sh scripts/check-host.sh sdl)" >&2; exit 2; }
if [ ! -f "$ROM" ] || [ ! -r "$ROM" ]; then
  echo "bench-host: the selected benchmark image is missing or unreadable" >&2
  exit 2
fi
if [ -n "$TICKS" ]; then
  case $TICKS in
    *[!0-9]*) echo "bench-host: T64_BENCH_TICKS must be a positive decimal integer" >&2; exit 2 ;;
    *[1-9]*) : ;;
    *) echo "bench-host: T64_BENCH_TICKS must be a positive decimal integer" >&2; exit 2 ;;
  esac
fi
echo "guest-only (fake clock, no SDL):"
if [ -n "$TICKS" ]; then
  "$BUILD/t64h_tests" --case bench --rom "$ROM" --ticks "$TICKS"
else
  "$BUILD/t64h_tests" --case bench --rom "$ROM"
fi
echo "sdl-total (dummy drivers, presentation included):"
SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy "$BUILD/t64h_sdl_smoke" --bench "$ROM"
if [ -n "${T64_BENCH_ROM:-}" ]; then WORKLOAD="selected image"; else WORKLOAD="authored title fixture"; fi
if [ -n "$TICKS" ]; then
  echo "workload: ${WORKLOAD}, ${TICKS} guest ticks (guest-only); SDL total stays the fixed 4,000,000-tick workload"
else
  echo "workload: ${WORKLOAD}, 4,000,000 guest ticks"
fi
echo "deck baseline: 2.92M ticks/s total with SDL presentation (preview.3 owner measurement)"
