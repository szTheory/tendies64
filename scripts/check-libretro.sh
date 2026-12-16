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
#               exports builds the PIC core and the module inside a
#               linux/amd64 ubuntu:24.04 container, asserts the exact 25-name
#               export set, the libc/libm NEEDED closure, no TEXTREL and no
#               forbidden undefined symbol, and writes the fixed-key lane
#               receipt (pic=on, build id, hashes) under the ignored build tree.
#               lifecycle-lsan builds the core and the libretro_leak_harness
#               executable with ASan/UBSan in the same container, runs ten
#               load/run/unload cycles plus the safety matrix under
#               LeakSanitizer, prints only sanitized [libretro] lines, and
#               records the result in the receipt and a separate sanitizer
#               identity file. LeakSanitizer is unavailable on macOS, so a
#               native detect_leaks=0 run is never accepted as evidence.
#               video-sdl-compare reads fixtures/title/title.expected.json with
#               python3 -I -B and compares the first raw packet and converted
#               frame to the committed SDL capture fixture at the same tick.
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

run_exports() {
  command -v docker >/dev/null 2>&1 ||
    { echo "[libretro] SKIP: exports (docker not found)"; return 0; }
  _linux=$BUILD/libretro-linux
  mkdir -p "$_linux" || die "cannot create the Linux build directory"

  cat > "$_linux/container.sh" <<'CONTAINER'
set -eu
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq --no-install-recommends \
  cmake ninja-build gcc libc6-dev file binutils > /dev/null

cmake -S /src -B /work/core-pic -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DT64_WERROR=ON -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
  -DCMAKE_INSTALL_PREFIX=/work/prefix-pic > /work/core-pic-configure.log 2>&1
cmake --build /work/core-pic --target t64_core > /work/core-pic-build.log 2>&1
cmake --install /work/core-pic --component Development > /work/core-pic-install.log 2>&1
cmake -S /src/libretro -B /work/module -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DT64_WERROR=ON -DCMAKE_PREFIX_PATH=/work/prefix-pic > /work/module-configure.log 2>&1
cmake --build /work/module > /work/module-build.log 2>&1

cmake -S /src -B /work/core-nopic -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DT64_WERROR=ON -DCMAKE_POSITION_INDEPENDENT_CODE=OFF \
  -DCMAKE_INSTALL_PREFIX=/work/prefix-nopic > /work/core-nopic-configure.log 2>&1
cmake --build /work/core-nopic --target t64_core > /work/core-nopic-build.log 2>&1
cmake --install /work/core-nopic --component Development > /work/core-nopic-install.log 2>&1

cat > /work/buildid.c <<'EOF'
#include <stdio.h>
#include <tendies64/t64_machine.h>
int main(void) {
  printf("%s\n", t64_build_identity());
  return 0;
}
EOF
cc -I/work/prefix-pic/include /work/buildid.c /work/prefix-pic/lib/libt64_core.a \
  -o /work/buildid-pic
cc -I/work/prefix-nopic/include /work/buildid.c /work/prefix-nopic/lib/libt64_core.a \
  -o /work/buildid-nopic
/work/buildid-pic > /work/buildid-pic.txt
/work/buildid-nopic > /work/buildid-nopic.txt

_module=/work/module/tendies64_libretro.so
file "$_module" > /work/file.txt 2>&1
nm -D --defined-only "$_module" > /work/nmd.txt 2>&1
readelf -d "$_module" > /work/readelf-d.txt 2>&1
nm -D -u "$_module" > /work/nmdu.txt 2>&1
sha256sum "$_module" | awk '{print $1}' > /work/module.sha256
sha256sum /src/libretro/libretro.h | awk '{print $1}' > /work/header.sha256
CONTAINER

  _log=$_linux/container.log
  if ! docker run --rm --platform linux/amd64 \
    -v "$ROOT:/src:ro" -v "$_linux:/work" \
    ubuntu:24.04 sh /work/container.sh > "$_log" 2>&1; then
    echo "[libretro] FAIL: the Linux container build/audit failed (raw log: build/libretro-linux/container.log)"
    return 1
  fi

  _module=$_linux/module/tendies64_libretro.so
  [ -f "$_module" ] || {
    echo "[libretro] FAIL: the Linux module was not produced"
    return 1
  }
  if ! grep -q 'ELF 64-bit' "$_linux/file.txt" ||
    ! grep -q 'x86-64' "$_linux/file.txt"; then
    echo "[libretro] FAIL: the module is not an ELF 64-bit x86-64 shared object"
    return 1
  fi

  cat > "$_linux/exports.expected" <<'EOF'
retro_api_version
retro_cheat_reset
retro_cheat_set
retro_deinit
retro_get_memory_data
retro_get_memory_size
retro_get_region
retro_get_system_av_info
retro_get_system_info
retro_init
retro_load_game
retro_load_game_special
retro_reset
retro_run
retro_serialize
retro_serialize_size
retro_set_audio_sample
retro_set_audio_sample_batch
retro_set_controller_port_device
retro_set_environment
retro_set_input_poll
retro_set_input_state
retro_set_video_refresh
retro_unload_game
retro_unserialize
EOF
  awk '$2 ~ /^[TW]$/ { print $3 }' "$_linux/nmd.txt" | grep '^retro_' |
    LC_ALL=C sort -u > "$_linux/exports.actual"
  _count=$(wc -l < "$_linux/exports.actual" | tr -d ' ')
  if [ "$_count" -ne 25 ] ||
    ! cmp -s "$_linux/exports.expected" "$_linux/exports.actual"; then
    echo "[libretro] FAIL: the defined retro_* set differs from the required API 1 list"
    return 1
  fi

  awk '/NEEDED/ { n = $0; sub(/^.*\[/, "", n); sub(/\].*$/, "", n); print n }' \
    "$_linux/readelf-d.txt" | LC_ALL=C sort -u > "$_linux/needed.txt"
  while IFS= read -r _lib; do
    [ -z "$_lib" ] && continue
    case $_lib in
      libc.so.6 | libm.so.6) ;;
      *)
        echo "[libretro] FAIL: a NEEDED library is outside libc/libm"
        return 1
        ;;
    esac
  done < "$_linux/needed.txt"

  if grep -q 'TEXTREL' "$_linux/readelf-d.txt"; then
    echo "[libretro] FAIL: the module carries a text relocation"
    return 1
  fi

  awk '{ print $NF }' "$_linux/nmdu.txt" | sed 's/@.*$//' |
    LC_ALL=C sort -u > "$_linux/undefined.txt"
  if grep -Eq '^(SDL_.*|clock_gettime|gettimeofday|time|nanosleep|sleep|usleep|pthread_.*|fopen|fdopen|freopen|fclose|fread|fwrite|fseek|ftell|open|openat|rename|chmod|remove|unlink|mkdir|getenv)$' \
    "$_linux/undefined.txt"; then
    echo "[libretro] FAIL: a forbidden symbol is undefined (SDL, clock, thread or file)"
    return 1
  fi

  _pic=$(tr -d '\n' < "$_linux/buildid-pic.txt" 2>/dev/null || true)
  _nopic=$(tr -d '\n' < "$_linux/buildid-nopic.txt" 2>/dev/null || true)
  if [ -z "$_pic" ]; then
    echo "[libretro] FAIL: the PIC build id was not read"
    return 1
  fi
  if [ "$_pic" != "$_nopic" ]; then
    echo "[libretro] FAIL: the PIC and non-PIC build ids differ"
    return 1
  fi

  _module_sha=$(cat "$_linux/module.sha256")
  _header_sha=$(cat "$_linux/header.sha256")
  _needed=$(tr '\n' ',' < "$_linux/needed.txt" | sed 's/,$//')
  _revision=$(git -C "$ROOT" rev-parse HEAD 2>/dev/null || echo unknown)

  _receipt=$BUILD/libretro-receipt.json
  (
    umask 077
    printf '%s\n' "{\"format\":\"libretro-lane-receipt-v1\",\"platform\":\"linux/x86_64\",\"source_revision\":\"$_revision\",\"build_id\":\"$_pic\",\"pic\":\"on\",\"core_archive\":\"libt64_core.a\",\"module_sha256\":\"$_module_sha\",\"exports\":$_count,\"needed\":\"$_needed\",\"textrel\":\"none\",\"lsan\":\"pending\",\"fixture\":\"phase12-title-s32k\",\"libretro_header_sha256\":\"$_header_sha\"}" \
      > "$_receipt.tmp"
  )
  chmod 600 "$_receipt.tmp" || {
    echo "[libretro] FAIL: the lane receipt could not be secured"
    return 1
  }
  mv "$_receipt.tmp" "$_receipt" || {
    echo "[libretro] FAIL: the lane receipt could not be renamed into place"
    return 1
  }

  echo "[libretro] exports: count=$_count needed=$_needed pic=on"
  echo "[libretro] receipt: build/libretro-receipt.json"
  echo "[libretro] PASS: exports"
}

# Update the lane receipt's lsan key (when the exports case has written one) and
# write the separate sanitizer result record. The sanitizer build id is kept out
# of the release receipt: c_flags is part of the identity, so the two ids differ.
set_lsan_status() {
  _status=$1
  _san_id=$(tr -d '\n' < "$BUILD/libretro-lsan/sanitizer-build-id.txt" 2>/dev/null || true)
  [ -n "$_san_id" ] || _san_id=unknown
  _receipt=$BUILD/libretro-receipt.json
  if [ -f "$_receipt" ]; then
    (
      umask 077
      sed 's/"lsan":"[^"]*"/"lsan":"'"$_status"'"/' "$_receipt" > "$_receipt.tmp"
    )
    chmod 600 "$_receipt.tmp" && mv "$_receipt.tmp" "$_receipt"
  fi
  (
    umask 077
    printf '%s\n' "{\"format\":\"libretro-lsan-result-v1\",\"result\":\"$_status\",\"cycles\":10,\"sanitizer_build_id\":\"$_san_id\"}" \
      > "$BUILD/libretro-lsan.json.tmp"
  )
  chmod 600 "$BUILD/libretro-lsan.json.tmp" &&
    mv "$BUILD/libretro-lsan.json.tmp" "$BUILD/libretro-lsan.json"
  echo "[libretro] sanitizer build: $_san_id (separate from the release build id)"
}

run_lifecycle_lsan() {
  command -v docker >/dev/null 2>&1 ||
    { echo "[libretro] SKIP: lifecycle-lsan (docker not found)"; return 0; }
  if ! docker info >/dev/null 2>&1; then
    echo "[libretro] SKIP: lifecycle-lsan (docker daemon unavailable)"
    return 0
  fi
  _lsan=$BUILD/libretro-lsan
  mkdir -p "$_lsan" || die "cannot create the sanitizer build directory"

  cat > "$_lsan/container.sh" <<'CONTAINER'
set -eu
export DEBIAN_FRONTEND=noninteractive
apt-get update -qq
apt-get install -y -qq --no-install-recommends \
  cmake ninja-build gcc libc6-dev > /dev/null

SAN="-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer"
# GCC 13 rejects the manifest's sanitizer-only "-Wno-error=frame-larger-than"
# when the combined flag string is present in CMAKE_EXE_LINKER_FLAGS. The split
# linker spelling links the same two runtimes without entering that branch, and
# -DT64_WERROR=OFF keeps the remaining frame-size diagnostic nonfatal in this
# evidence-only build; the release lane still builds with -Werror.
SAN_LINK="-fsanitize=address -fsanitize=undefined"
cmake -S /src -B /work/core -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_POSITION_INDEPENDENT_CODE=ON -DT64_WERROR=OFF \
  -DCMAKE_C_FLAGS="$SAN" -DCMAKE_EXE_LINKER_FLAGS="$SAN_LINK" \
  -DCMAKE_INSTALL_PREFIX=/work/prefix > /work/core-configure.log 2>&1
cmake --build /work/core --target t64_core > /work/core-build.log 2>&1
cmake --install /work/core --component Development > /work/core-install.log 2>&1
cmake -S /src/libretro -B /work/module -G Ninja -DCMAKE_BUILD_TYPE=Debug \
  -DCMAKE_C_FLAGS="$SAN" -DCMAKE_EXE_LINKER_FLAGS="$SAN_LINK" \
  -DCMAKE_PREFIX_PATH=/work/prefix > /work/module-configure.log 2>&1
cmake --build /work/module --target libretro_leak_harness > /work/module-build.log 2>&1

cat > /work/buildid.c <<'EOF'
#include <stdio.h>
#include <tendies64/t64_machine.h>
int main(void) {
  printf("%s\n", t64_build_identity());
  return 0;
}
EOF
cc $SAN -I/work/prefix/include /work/buildid.c /work/prefix/lib/libt64_core.a \
  -o /work/buildid
/work/buildid > /work/sanitizer-build-id.txt

cd /src
ASAN_OPTIONS=detect_leaks=1:halt_on_error=1 UBSAN_OPTIONS=halt_on_error=1 \
  /work/module/libretro_leak_harness > /work/lsan.out 2>&1
CONTAINER

  if ! docker run --rm --platform linux/amd64 \
    -v "$ROOT:/src:ro" -v "$_lsan:/work" \
    ubuntu:24.04 sh /work/container.sh > "$_lsan/container.log" 2>&1; then
    echo "[libretro] FAIL: the sanitizer container run failed (raw log: build/libretro-lsan/container.log)"
    if grep -Eq 'ERROR: LeakSanitizer|SUMMARY: AddressSanitizer|runtime error:|\[libretro\] FAIL:' \
      "$_lsan/lsan.out" 2>/dev/null; then
      grep -E 'ERROR: LeakSanitizer|SUMMARY: AddressSanitizer|runtime error:|\[libretro\] FAIL:' \
        "$_lsan/lsan.out" | head -5 >&2
    fi
    set_lsan_status report
    return 1
  fi

  if grep -Eq 'ERROR: LeakSanitizer|SUMMARY: AddressSanitizer|runtime error:|\[libretro\] FAIL:' \
    "$_lsan/lsan.out"; then
    echo "[libretro] FAIL: the sanitizer reported a finding"
    grep -E 'ERROR: LeakSanitizer|SUMMARY: AddressSanitizer|runtime error:|\[libretro\] FAIL:' \
      "$_lsan/lsan.out" | head -5 >&2
    set_lsan_status report
    return 1
  fi
  if ! grep -q '^\[libretro\] PASS: lifecycle-lsan$' "$_lsan/lsan.out"; then
    echo "[libretro] FAIL: the harness did not report PASS"
    set_lsan_status report
    return 1
  fi

  grep '^\[libretro\]' "$_lsan/lsan.out"
  set_lsan_status clean
  echo "[libretro] PASS: lifecycle-lsan"
}

run_video_sdl_compare() {
  _module_build=$MODULE_BUILD
  _tests=$_module_build/tests/t64_libretro_tests
  _fixture=$ROOT/fixtures/title/title.expected.json
  [ -x "$_tests" ] ||
    fail "the test executable is missing: build/libretro-module/tests/t64_libretro_tests (run build)"
  [ -f "$_fixture" ] || fail "the committed fixture is missing: fixtures/title/title.expected.json"
  command -v python3 >/dev/null 2>&1 || die "python3 not found"

  # The expected digest, authored colour words and geometry come from the
  # committed SDL capture fixture; no fixture hex is hardcoded in tracked C.
  _extra=$(python3 -I -B -c '
import json, sys
d = json.load(open(sys.argv[1], encoding="utf-8"))
c = d["constants"]
n = d["neutral_frame"]
out = [
    "--expect-sha", n["sha256"],
    "--expect-bg", "00" + c["background_rgba"][:6],
    "--expect-square", "00" + c["square_rgba"][:6],
    "--expect-width", str(c["width"]),
    "--expect-height", str(c["height"]),
    "--expect-x", str(n["x"]),
    "--expect-y", str(n["y"]),
]
print(" ".join(out))
' "$_fixture") || fail "could not read the fixture expectations"

  cd "$ROOT" || die "cannot enter the repository root"
  # Every token is a hex string or a decimal: no space or glob character.
  if "$_tests" --case video.compare $_extra; then
    echo "[libretro] PASS: video-sdl-compare"
  else
    echo "[libretro] FAIL: the authored frame did not match the committed SDL capture fixture"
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
    exports) run_exports ;;
    lifecycle-lsan) run_lifecycle_lsan ;;
    video-sdl-compare) run_video_sdl_compare ;;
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
