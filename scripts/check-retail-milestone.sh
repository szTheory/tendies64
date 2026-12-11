#!/bin/sh
# Local-only retail milestone check (Phase 23, plan 23-01; BOOT-12, PRIV-01).
#
# Takes the image path only from the T64_RETAIL_ROM environment variable, opens
# it once and pipes it to the stdin-only retail probe in --milestone mode, and
# writes the probe's one sanitized JSON line to an ignored receipt under
# .planning/local/retail/.
#
# Privacy boundary (T-23-01):
#   - the path is never echoed, logged and never passed to the probe;
#   - the receipt holds the probe's sanitized JSON only: no path, title, content
#     digest or raw log;
#   - umask 077 makes the receipt mode 0600, and .planning/local/ is ignored by
#     git;
#   - set -x is never enabled.
#
# The probe's exit 0 only says an admitted run ended. This wrapper is the
# verdict authority: it parses the receipt before printing. A successful
# bounded run normally ends with stop "bound", which is diagnostic. A stalled
# receipt, or a wall/device-refused/unsupported/lost stop without a success
# milestone, prints FAIL even though the probe exited 0.
#
#   T64_RETAIL_ROM=/path/to/image.z64 sh scripts/check-retail-milestone.sh
#
# Exit codes: 0 a parsed success milestone (retired for ipl3_complete), 1 FAIL,
# 2 usage error or a missing tool/file.
set -eu
LC_ALL=C
export LC_ALL
umask 077

ROOT=$(cd "$(dirname "$0")/.." && pwd -P)
SCRIPT_DIR=$(cd "$(dirname "$0")" && pwd -P)
if [ -x "$SCRIPT_DIR/t64-retail-probe" ]; then
  # Packaged layout: the probe sits next to this script.
  PROBE=$SCRIPT_DIR/t64-retail-probe
else
  # Repository layout: the probe is a local build target.
  BUILD_DIR=${T64_BUILD_DIR:-$ROOT/build/gate}
  PROBE=$BUILD_DIR/tools/retail-probe/t64-retail-probe
fi
RECEIPT_DIR=${T64_RETAIL_RECEIPT_DIR:-$ROOT/.planning/local/retail}
RECEIPT=$RECEIPT_DIR/last.json

usage() {
  echo "usage: set T64_RETAIL_ROM to a readable image and run: sh scripts/check-retail-milestone.sh" >&2
  exit 2
}

# The image path arrives only here, from the environment, and is never printed.
if [ -z "${T64_RETAIL_ROM:-}" ]; then
  usage
fi
rom=$T64_RETAIL_ROM
if [ ! -f "$rom" ] || [ ! -r "$rom" ]; then
  echo "retail-milestone: the image named by T64_RETAIL_ROM is not a readable regular file" >&2
  exit 2
fi
if [ ! -x "$PROBE" ]; then
  echo "retail-milestone: the retail probe is not built or not executable" >&2
  exit 2
fi

mkdir -p "$RECEIPT_DIR"
# Remove any stale receipt so the new one is created under umask 077 (0600).
rm -f "$RECEIPT"

status=0
"$PROBE" --milestone "$@" <"$rom" >"$RECEIPT" 2>/dev/null || status=$?

# A probe usage or tool failure is not a verdict.
if [ "$status" -eq 2 ]; then
  echo "retail-milestone: FAIL"
  exit 2
fi

# Parse only the fixed keys from the single receipt line.
line=$(sed -n '1p' "$RECEIPT" 2>/dev/null || true)
milestone=$(printf '%s\n' "$line" | sed -n 's/.*"milestone":"\([a-z0-9_]*\)".*/\1/p')
retired=$(printf '%s\n' "$line" | sed -n 's/.*"retired":\([a-z]*\).*/\1/p')
stop=$(printf '%s\n' "$line" | sed -n 's/.*"stop":"\([a-z_]*\)".*/\1/p')

success=0
case $milestone in
  ipl3_complete | first_frame | title_frames)
    success=1
    ;;
  *)
    success=0
    ;;
esac
# ipl3_complete additionally requires an observed retirement.
if [ "$success" -eq 1 ] && [ "$milestone" = "ipl3_complete" ] &&
  [ "$retired" != "true" ]; then
  success=0
fi
# A guard or terminal stop without a success milestone is a failure.
if [ "$success" -eq 1 ]; then
  case $stop in
    wall | device_refused | cpu_unsupported | lost)
      success=0
      ;;
  esac
fi

if [ "$success" -eq 1 ]; then
  echo "retail-milestone: PASS"
  exit 0
fi
echo "retail-milestone: FAIL"
exit 1
