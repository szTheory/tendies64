#!/bin/sh
# Launch the Tendies64 developer-preview demo. Arguments are passed to
# t64h_sdl; the scale flag is optional (for example --scale 4).
set -eu
SELF_DIR=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd -P)
exec "$SELF_DIR/t64h_sdl" --rom "$SELF_DIR/demo.z64" "$@"
