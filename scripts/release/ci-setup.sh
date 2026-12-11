#!/bin/sh
# ci-setup.sh: install the reviewed Linux build package set on a hosted runner.
#
# The package list is extracted from scripts/release/linux-preflight.sh, the
# audited Phase 19 preflight, without interpreting shell code. No package
# source or repository is added here.
#
#   sh scripts/release/ci-setup.sh                install on an Ubuntu runner
#   sh scripts/release/ci-setup.sh --print-packages
#   sh scripts/release/ci-setup.sh --selftest
set -eu
LC_ALL=C
export LC_ALL

ROOT=$(CDPATH= cd "$(dirname "$0")/../.." && pwd -P)
PREFLIGHT=$ROOT/scripts/release/linux-preflight.sh

die() {
  echo "ci-setup: $*" >&2
  exit 2
}

usage() {
  echo "usage: sh scripts/release/ci-setup.sh [--print-packages|--selftest]" >&2
}

# extract_packages PREFLIGHT: print the single-quoted PACKAGES value verbatim.
extract_packages() {
  _pf=$1
  [ -f "$_pf" ] || return 2
  _line=$(awk '/^PACKAGES=/ { print; exit }' "$_pf") || return 2
  [ -n "$_line" ] || return 2
  case $_line in
    "PACKAGES='"*"'") ;;
    *) return 2 ;;
  esac
  _list=${_line#PACKAGES=}
  _list=${_list#\'}
  _list=${_list%\'}
  case $_list in
    *\'*) return 2 ;;
  esac
  [ -n "$_list" ] || return 2
  printf '%s\n' "$_list"
}

# validated_packages PREFLIGHT: extract and require cmake and ninja-build.
validated_packages() {
  _list=$(extract_packages "$1") || return 2
  case " $_list " in
    *" cmake "*) ;;
    *) return 2 ;;
  esac
  case " $_list " in
    *" ninja-build "*) ;;
    *) return 2 ;;
  esac
  printf '%s\n' "$_list"
}

print_packages() {
  validated_packages "$PREFLIGHT" ||
    die "cannot extract the reviewed package list from $PREFLIGHT"
}

selftest() {
  _fail=0
  _list=$(sh "$SELF" --print-packages) || {
    echo "FAIL print-packages: the reviewed preflight list was refused"
    return 1
  }
  for _want in cmake ninja-build build-essential libwayland-dev wayland-protocols \
    libegl1-mesa-dev libasound2-dev libpulse-dev; do
    case " $_list " in
      *" $_want "*) ;;
      *)
        echo "FAIL print-packages: the list lacks $_want"
        _fail=$((_fail + 1))
        ;;
    esac
  done
  case $_list in
    *\'*)
      echo "FAIL print-packages: the list contains a quote character"
      _fail=$((_fail + 1))
      ;;
  esac

  _w=$(mktemp -d "${TMPDIR:-/tmp}/t64setup.XXXXXX")
  trap 'rm -rf "$_w"' EXIT HUP INT TERM
  sed "s/^PACKAGES=.*/PACKAGES=''/" "$PREFLIGHT" >"$_w/preflight.sh"
  if validated_packages "$_w/preflight.sh" >/dev/null 2>&1; then
    echo "FAIL empty-preflight: an empty PACKAGES value was accepted"
    _fail=$((_fail + 1))
  fi

  echo "ci-setup selftest: failures=$_fail"
  [ "$_fail" -eq 0 ]
}

SELF=$0
case "${1:-}" in
  --selftest)
    [ $# -eq 1 ] || { usage; exit 2; }
    if selftest; then exit 0; else exit 1; fi
    ;;
  --print-packages)
    [ $# -eq 1 ] || { usage; exit 2; }
    print_packages
    exit 0
    ;;
  "")
    ;;
  *)
    usage
    exit 2
    ;;
esac

_list=$(print_packages) || exit 2
command -v apt-get >/dev/null 2>&1 || die "apt-get is required on an Ubuntu runner"
cd "$ROOT"
sudo apt-get update
# shellcheck disable=SC2086 # the reviewed list is space-separated by construction.
sudo apt-get install --yes --no-install-recommends $_list
mkdir -p build/release/logs
for _p in $_list; do
  dpkg-query -W "$_p" || true
done >build/release/logs/dpkg-versions.txt
echo "ci-setup: installed the reviewed package set"
