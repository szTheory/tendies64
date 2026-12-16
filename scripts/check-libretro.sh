#!/bin/sh
# The Tendies64 libretro lane driver (Phase 25, plan 25-01, LCORE-01/LCORE-02).
# POSIX sh, no bashisms. A sibling of scripts/check-host.sh for the separate
# libretro project: it configures a dedicated position-independent core prefix,
# installs the Development component, builds the module against that prefix and
# runs one headless case. Raw configure/build logs stay under the ignored build
# tree and are never printed; only sanitized "[libretro] ..." lines are emitted.
#
#   sh scripts/check-libretro.sh build
#   sh scripts/check-libretro.sh run CASE
#
#   build       configure the root project a second time with
#               -DCMAKE_POSITION_INDEPENDENT_CODE=ON into build/libretro-core,
#               install the Development component to build/libretro-prefix, then
#               configure and build libretro/ into build/libretro-module against
#               that prefix. Asserts the module is build/libretro-module/
#               tendies64_libretro.so (empty prefix) and that the build names no
#               source outside libretro/ and host/pump/ (the host/tests SHA helper
#               is the one allowed exception for the headless tests).
#   run CASE    info-fields parses libretro/tendies64_libretro.info and asserts the
#               basename, display name, extension string, systemid and the two
#               boolean fields. load-path opens the built .so by path through
#               python3 -I -B ctypes and asserts retro_api_version() == 1; this
#               smoke lives here because the libretro C tree forbids <dlfcn.h>.
#
# PIC comes only from the separate configure; -fPIC is never placed in
# CMAKE_C_FLAGS, because core/CMakeLists.txt hashes c_flags into every build id.
# This lane is not a step of scripts/gate.sh or any hosted workflow.
# Exit codes: 0 pass, 1 a finding, 2 usage error or a missing tool.
set -eu
LC_ALL=C
export LC_ALL

ROOT=$(cd "$(dirname "$0")/.." && pwd -P)
BUILD=$ROOT/build
CORE_BUILD=$BUILD/libretro-core
PREFIX=$BUILD/libretro-prefix
MODULE_BUILD=$BUILD/libretro-module
INFO=$ROOT/libretro/tendies64_libretro.info

usage() {
  echo "usage: sh scripts/check-libretro.sh build | run CASE" >&2
  exit 2
}

fail() {
  echo "[libretro] FAIL: $*" >&2
  exit 1
}

die() {
  echo "check-libretro: $*" >&2
  exit 2
}

command -v cmake >/dev/null 2>&1 || die "cmake not found"

# info_value KEY: the unquoted value of a KEY = "value" line of the .info, or empty.
info_value() {
  awk -F= -v key="$1" '
    {
      k = $1
      gsub(/^[ \t]+|[ \t]+$/, "", k)
      if (k == key) {
        v = $2
        sub(/^[ \t]*"/, "", v)
        sub(/"[ \t]*$/, "", v)
        print v
        exit
      }
    }
  ' "$INFO"
}

# info_has_key KEY: 0 when the .info carries the key, 1 otherwise.
info_has_key() {
  awk -F= -v key="$1" '
    {
      k = $1
      gsub(/^[ \t]+|[ \t]+$/, "", k)
      if (k == key) { found = 1 }
    }
    END { exit found ? 0 : 1 }
  ' "$INFO"
}

cmd_build() {
  [ "$#" -eq 0 ] || usage
  mkdir -p "$BUILD" || die "cannot create the build directory"

  if ! cmake -S "$ROOT" -B "$CORE_BUILD" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DT64_WERROR=ON \
    -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
    -DCMAKE_INSTALL_PREFIX="$PREFIX" \
    > "$BUILD/libretro-core-configure.log" 2>&1; then
    echo "[libretro] FAIL: core configure (raw log: build/libretro-core-configure.log)"
    return 1
  fi
  if ! cmake --build "$CORE_BUILD" --target t64_core \
    > "$BUILD/libretro-core-build.log" 2>&1; then
    echo "[libretro] FAIL: core build (raw log: build/libretro-core-build.log)"
    return 1
  fi
  if ! cmake --install "$CORE_BUILD" --component Development \
    > "$BUILD/libretro-core-install.log" 2>&1; then
    echo "[libretro] FAIL: core install (raw log: build/libretro-core-install.log)"
    return 1
  fi
  if ! cmake -S "$ROOT/libretro" -B "$MODULE_BUILD" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release \
    -DT64_WERROR=ON \
    -DCMAKE_PREFIX_PATH="$PREFIX" \
    > "$BUILD/libretro-module-configure.log" 2>&1; then
    echo "[libretro] FAIL: module configure (raw log: build/libretro-module-configure.log)"
    return 1
  fi
  if ! cmake --build "$MODULE_BUILD" \
    > "$BUILD/libretro-module-build.log" 2>&1; then
    echo "[libretro] FAIL: module build (raw log: build/libretro-module-build.log)"
    return 1
  fi
  [ -f "$MODULE_BUILD/tendies64_libretro.so" ] || {
    echo "[libretro] FAIL: the module was not produced with an empty prefix"
    return 1
  }
  [ ! -e "$MODULE_BUILD/libtendies64_libretro.so" ] || {
    echo "[libretro] FAIL: the module carries a lib prefix"
    return 1
  }

  # The module build sees the installed package only: no compile or link command
  # names core/, runner/, tools/ or tests/, and no host/ path other than the pump
  # and the headless tests' independent SHA helper.
  _ninja=$MODULE_BUILD/build.ninja
  [ -f "$_ninja" ] || {
    echo "[libretro] FAIL: the module build has no build.ninja"
    return 1
  }
  _leak=$BUILD/libretro-leak.list
  if grep -F -e "$ROOT/core/" -e "$ROOT/runner/" -e "$ROOT/tools/" -e "$ROOT/tests/" \
    "$_ninja" > "$_leak" 2>&1; then
    cat "$_leak" >&2
    echo "[libretro] FAIL: the module build names a source-tree path outside libretro/ and host/pump/"
    return 1
  fi
  if grep -F "$ROOT/host/" "$_ninja" 2>/dev/null |
    grep -vF -e "$ROOT/host/pump/" -e "$ROOT/host/pump" -e "$ROOT/host/tests" \
    > "$_leak"; then
    if [ -s "$_leak" ]; then
      cat "$_leak" >&2
      echo "[libretro] FAIL: the module build names a host/ source outside host/pump/"
      return 1
    fi
  fi
  rm -f "$_leak"

  echo "[libretro] build ok: tendies64_libretro.so against the PIC prefix"
  echo "[libretro] PIC on: separate configure with -DCMAKE_POSITION_INDEPENDENT_CODE=ON"
  echo "[libretro] PASS"
}

run_info_fields() {
  [ -f "$INFO" ] || fail "the .info is missing: libretro/tendies64_libretro.info"
  _checks=0
  _failures=0
  check_value() {
    _checks=$((_checks + 1))
    if [ "$1" != "$2" ]; then
      echo "[libretro] FAIL: $3 (got '$1', want '$2')"
      _failures=$((_failures + 1))
    fi
  }

  _basename=$(basename "$INFO")
  check_value "$_basename" "tendies64_libretro.info" "the .info basename shares the module base name"
  check_value "$(info_value display_name)" "Tendies64" "display_name"
  check_value "$(info_value supported_extensions)" "z64|n64|v64" "supported_extensions"
  check_value "$(info_value systemid)" "nintendo_64" "systemid"
  check_value "$(info_value savestate)" "false" "savestate"
  check_value "$(info_value needs_fullpath)" "false" "needs_fullpath"
  _checks=$((_checks + 1))
  if info_has_key block_extract; then
    echo "[libretro] FAIL: block_extract must not be a .info switch; the struct field is the control"
    _failures=$((_failures + 1))
  fi

  echo "[libretro] info-fields: checks=$_checks failures=$_failures"
  [ "$_checks" -gt 0 ] || fail "info-fields ran no check"
  [ "$_failures" -eq 0 ] || fail "info-fields found a mismatch"
}

run_load_path() {
  _module=$MODULE_BUILD/tendies64_libretro.so
  [ -f "$_module" ] ||
    fail "the module is missing: build/libretro-module/tendies64_libretro.so (run build)"
  command -v python3 >/dev/null 2>&1 || die "python3 not found"
  if python3 -I -B - "$_module" \
    > "$BUILD/libretro-load-path.out" 2> "$BUILD/libretro-load-path.log" <<'PY'
import ctypes
import sys

lib = ctypes.CDLL(sys.argv[1])
lib.retro_api_version.restype = ctypes.c_uint
raise SystemExit(0 if lib.retro_api_version() == 1 else 1)
PY
  then
    echo "[libretro] PASS: load-path"
  else
    echo "[libretro] FAIL: the module did not open by path and answer API 1 (raw log: build/libretro-load-path.log)"
    return 1
  fi
}

cmd_run() {
  [ "$#" -ge 1 ] || usage
  _case=$1
  shift
  [ "$#" -eq 0 ] || usage
  case $_case in
    info-fields) run_info_fields ;;
    load-path) run_load_path ;;
    *) die "unknown run case: $_case" ;;
  esac
}

case "${1:-}" in
  build)
    shift
    cmd_build "$@"
    ;;
  run)
    shift
    cmd_run "$@"
    ;;
  *) usage ;;
esac
