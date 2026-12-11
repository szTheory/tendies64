#!/bin/sh
# Local-only retail boot check (Phase 22, plan 22-05; BOOT-10, BOOT-11).
#
# Takes the image path only from the T64_RETAIL_ROM environment variable, opens
# it once and pipes it to the stdin-only retail probe, and writes the probe's one
# sanitized JSON line to an ignored receipt under .planning/local/retail/.
#
# Privacy boundary (PRIV-01, T-22-15, T-22-16, T-22-17):
#   - the path is never echoed, logged and never passed to the probe;
#   - the receipt holds the probe's sanitized JSON only: no path, title, content
#     digest or raw log;
#   - umask 077 makes the receipt mode 0600, and .planning/local/ is ignored by
#     git (asserted by scripts/tests/test_retail_check.py);
#   - set -x is never enabled.
#
# The owner-held retail run this wrapper enables is the manual first-instruction
# evidence path. The authored synthetic fixture is for the automated controls.
#
#   T64_RETAIL_ROM=/path/to/image.z64 sh scripts/check-retail-boot.sh
#
# Exit codes: 0 the probe retired the first instruction, 1 the probe refused or
# stalled (see the receipt), 2 usage error or a missing tool/file.
set -eu
LC_ALL=C
export LC_ALL
umask 077

ROOT=$(cd "$(dirname "$0")/.." && pwd -P)
SCRIPT_DIR=$(cd "$(dirname "$0")" && pwd -P)
if [ -x "$SCRIPT_DIR/t64-retail-probe" ]; then
  # Packaged layout: the probe sits next to this script and the receipt goes to
  # the user's state directory, outside any checkout.
  PROBE=$SCRIPT_DIR/t64-retail-probe
  RECEIPT_DIR=${T64_RETAIL_RECEIPT_DIR:-${XDG_STATE_HOME:-$HOME/.local/state}/tendies64/retail}
else
  # Repository layout: the probe is a local build target and the receipt stays
  # under the git-ignored planning directory.
  BUILD_DIR=${T64_BUILD_DIR:-$ROOT/build/gate}
  PROBE=$BUILD_DIR/tools/retail-probe/t64-retail-probe
  RECEIPT_DIR=${T64_RETAIL_RECEIPT_DIR:-$ROOT/.planning/local/retail}
fi
RECEIPT=$RECEIPT_DIR/last.json

usage() {
  echo "usage: set T64_RETAIL_ROM to a readable image and run: sh scripts/check-retail-boot.sh" >&2
  exit 2
}

# The image path arrives only here, from the environment, and is never printed.
if [ -z "${T64_RETAIL_ROM:-}" ]; then
  usage
fi
rom=$T64_RETAIL_ROM
if [ ! -f "$rom" ] || [ ! -r "$rom" ]; then
  echo "retail-boot: the image named by T64_RETAIL_ROM is not a readable regular file" >&2
  exit 2
fi
if [ ! -x "$PROBE" ]; then
  echo "retail-boot: the retail probe is not built or not executable" >&2
  exit 2
fi

mkdir -p "$RECEIPT_DIR"
# Remove any stale receipt so the new one is created under umask 077 (0600).
rm -f "$RECEIPT"

status=0
"$PROBE" <"$rom" >"$RECEIPT" 2>/dev/null || status=$?

if [ "$status" -eq 0 ]; then
  echo "retail-boot: PASS"
else
  echo "retail-boot: FAIL"
fi
exit "$status"
