#!/bin/sh
# ci-build.sh: map the preview tag to PREVIEW_N, then run the release build.
#
#   GITHUB_REF_NAME=v1.7.0-preview.3 sh scripts/release/ci-build.sh
#   sh scripts/release/ci-build.sh --print-preview-n
#   sh scripts/release/ci-build.sh --selftest
#
# A preview tag's last dot-separated component is the preview number; any other
# ref builds preview number 1. The number must be a positive integer.
set -eu
LC_ALL=C
export LC_ALL

ROOT=$(CDPATH= cd "$(dirname "$0")/../.." && pwd -P)
SELF=$0

usage() {
  echo "usage: sh scripts/release/ci-build.sh [--print-preview-n|--selftest]" >&2
}

compute_preview_n() {
  _ref=${GITHUB_REF_NAME:-}
  case $_ref in
    v*-preview.*) _n=${_ref##*.} ;;
    *) _n=1 ;;
  esac
  [ -n "$_n" ] || _n=1
  case $_n in
    *[!0-9]*) return 2 ;;
  esac
  [ "$_n" -ge 1 ] 2>/dev/null || return 2
  printf '%s\n' "$_n"
}

SELFTEST_FAIL=0
check() {
  _want=$1
  _ref=$2
  _got=$(GITHUB_REF_NAME=$_ref sh "$SELF" --print-preview-n 2>/dev/null) || _got=REFUSED
  if [ "$_got" = "$_want" ]; then
    echo "ok preview-n[$_ref]=$_got"
  else
    echo "FAIL preview-n[$_ref]: expected $_want, got $_got"
    SELFTEST_FAIL=$((SELFTEST_FAIL + 1))
  fi
}

selftest() {
  check 3 v1.7.0-preview.3
  check 12 v1.7.0-preview.12
  check 1 main
  check 1 ""
  check 1 v1.7.0
  check 1 v1.7.0-preview.
  check REFUSED v1.7.0-preview.3x
  echo "ci-build selftest: failures=$SELFTEST_FAIL"
  [ "$SELFTEST_FAIL" -eq 0 ]
}

case "${1:-}" in
  --selftest)
    [ $# -eq 1 ] || { usage; exit 2; }
    if selftest; then exit 0; else exit 1; fi
    ;;
  --print-preview-n)
    [ $# -eq 1 ] || { usage; exit 2; }
    compute_preview_n || exit 2
    exit 0
    ;;
  "")
    ;;
  *)
    usage
    exit 2
    ;;
esac

PREVIEW_N=$(compute_preview_n) ||
  { echo "ci-build: GITHUB_REF_NAME yields no positive preview number: ${GITHUB_REF_NAME:-}" >&2; exit 2; }
export PREVIEW_N
cd "$ROOT"
exec sh scripts/release/build-linux.sh --all
