#!/bin/sh
# Bounded offscreen control: prove the frontend drives retro_run before a
# physical Deck smoke. Not a qualification and never closes Phase 27.
#
# Usage: sh scripts/deck-control.sh CORE IMAGE [LOG]
#   CORE   the packaged tendies64_libretro.so
#   IMAGE  the image to load (a public fixture or a private cartridge)
#   LOG    log path (default: ./deck-control.log)
#
# Environment:
#   RETROARCH  the frontend executable (default: retroarch). For a Flatpak
#              install, run this script from a shell where
#              `flatpak run --command=retroarch org.libretro.RetroArch`
#              works, or set RETROARCH to a wrapper script.
#
# The control writes its own config with audio disabled and null video, passes
# it as --appendconfig (applied after any frontend config), bounds the run at
# 600 s with SIGTERM, and prints the core's own run summary. A killed run still
# unloads the core under SIGTERM and writes that summary.
set -eu

fail() { printf 'deck-control: %s\n' "$*" >&2; exit 1; }

[ "$#" -ge 2 ] && [ "$#" -le 3 ] || fail "usage: $0 CORE IMAGE [LOG]"
CORE=$1
IMAGE=$2
LOG=${3:-./deck-control.log}
RETROARCH=${RETROARCH:-retroarch}

[ -f "$CORE" ] || fail "the core does not exist: $CORE"
[ -f "$IMAGE" ] || fail "the image does not exist: $IMAGE"
command -v timeout >/dev/null 2>&1 || fail "timeout is missing"

work=$(mktemp -d "${TMPDIR:-/tmp}/deck-control.XXXXXX") ||
  fail "cannot create a work directory"
trap 'rm -rf "$work"' EXIT

cat > "$work/control.cfg" <<'CFG'
video_driver = "null"
audio_driver = "null"
audio_enable = "false"
input_driver = "test"
input_joypad_driver = "test"
config_save_on_exit = "false"
CFG

set +e
timeout -s TERM 600 "$RETROARCH" \
  --appendconfig "$work/control.cfg" \
  -L "$CORE" "$IMAGE" \
  --max-frames=1 --max-frames-ss --verbose \
  --log-file "$LOG" > "$LOG.stdout" 2>&1
status=$?
set -e

printf 'deck-control: frontend_exit=%s\n' "$status"
if [ ! -f "$LOG" ]; then
  printf 'deck-control: verdict=frontend-setup reason=no-log-file\n'
  exit 1
fi

summary=$(grep -F '[libretro] summary runs=' "$LOG" | tail -n 1 || true)
if [ -z "$summary" ]; then
  printf 'deck-control: verdict=frontend-setup reason=no-run-summary\n'
  printf 'deck-control: the frontend did not unload the core; use SIGTERM, not SIGKILL\n'
  exit 1
fi

printf 'deck-control: %s\n' "$summary"
runs=${summary##*summary runs=}
runs=${runs%% *}
case $runs in
  '' ) printf 'deck-control: verdict=frontend-setup reason=unparsed-summary\n'; exit 1 ;;
  0 ) printf 'deck-control: verdict=frontend-setup reason=runs-zero\n'; exit 1 ;;
esac
if [ "$status" -eq 0 ]; then
  printf 'deck-control: verdict=core-progressed runs=%s exit=0\n' "$runs"
  printf 'deck-control: the bounded smoke can proceed\n'
  exit 0
fi
printf 'deck-control: verdict=core-progressed runs=%s exit=%s\n' "$runs" "$status"
printf 'deck-control: the core ran; the nonzero exit is the bound or a frontend fault\n'
exit 0
