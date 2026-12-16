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
#               lane-bootstrap downloads the pinned RetroArch 1.22.2 .7z twice,
#               verifies both copies (SHA-256 in a linux/amd64 container), extracts
#               the single AppImage payload under build/retroarch and prints the
#               frontend's version line from the isolated tree. lane-contract runs
#               the bounded lane (120 runs, null drivers, the test input driver),
#               parses the module's sanitized summary line and proves the two-
#               process .srm relaunch; lane-video runs xvfb+gl and writes a
#               screenshot; lane-isolation runs the lane under strace with
#               --cap-add=SYS_PTRACE and classifies every write; lane-receipt
#               assembles build/libretro-retroarch-receipt.json (0600). The lane
#               cases are outside scripts/gate.sh and hosted CI; lane-reverse
#               deletes only build/retroarch and leaves every tracked file
#               unchanged, which reverses the setup.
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

# sha256_file FILE: the file's SHA-256, using whichever portable tool is present.
sha256_file() {
  if command -v sha256sum >/dev/null 2>&1; then
    sha256sum "$1" | awk '{print $1}'
  elif command -v shasum >/dev/null 2>&1; then
    shasum -a 256 "$1" | awk '{print $1}'
  else
    die 'sha256sum or shasum is required'
  fi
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
  check_value "$(info_value input_descriptors)" "true" "input_descriptors"
  check_value "$(info_value libretro_saves)" "true" "libretro_saves"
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
sha256sum /src/libretro/tendies64_libretro.info | awk '{print $1}' > /work/info.sha256
gcc --version | sed -n '1p' > /work/gcc.txt
readelf --version-info "$_module" | grep -o 'GLIBC_[0-9][0-9.]*' |
  LC_ALL=C sort -V | tail -1 > /work/glibc-max.txt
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
  _info_sha=$(cat "$_linux/info.sha256" 2>/dev/null || true)
  _gcc=$(tr -d '\n' < "$_linux/gcc.txt" 2>/dev/null || true)
  _glibc_max=$(tr -d '\n' < "$_linux/glibc-max.txt" 2>/dev/null || true)
  [ -n "$_info_sha" ] || {
    echo "[libretro] FAIL: the .info SHA-256 was not recorded"
    return 1
  }
  [ -n "$_gcc" ] || {
    echo "[libretro] FAIL: the gcc version was not recorded"
    return 1
  }
  [ -n "$_glibc_max" ] || {
    echo "[libretro] FAIL: the maximum GLIBC symbol version was not recorded"
    return 1
  }
  _image_digest=$(docker image inspect --format '{{.Id}}' ubuntu:24.04 2>/dev/null || true)
  case $_image_digest in
    sha256:*) ;;
    *)
      echo "[libretro] FAIL: the container image digest was not read"
      return 1
      ;;
  esac
  # Keep the single-line receipt valid JSON: strip quote and backslash from the
  # human-readable gcc version, which never carries either in practice.
  _gcc=$(printf '%s' "$_gcc" | tr -d '"\\')
  _needed=$(tr '\n' ',' < "$_linux/needed.txt" | sed 's/,$//')
  _revision=$(git -C "$ROOT" rev-parse HEAD 2>/dev/null || echo unknown)

  _receipt=$BUILD/libretro-receipt.json
  (
    umask 077
    printf '%s\n' "{\"format\":\"libretro-lane-receipt-v1\",\"platform\":\"linux/x86_64\",\"source_revision\":\"$_revision\",\"build_id\":\"$_pic\",\"pic\":\"on\",\"core_archive\":\"libt64_core.a\",\"module_sha256\":\"$_module_sha\",\"info_sha256\":\"$_info_sha\",\"container_image\":\"ubuntu:24.04\",\"container_image_digest\":\"$_image_digest\",\"gcc_version\":\"$_gcc\",\"glibc_max\":\"$_glibc_max\",\"exports\":$_count,\"needed\":\"$_needed\",\"textrel\":\"none\",\"lsan\":\"pending\",\"fixture\":\"phase12-title-s32k\",\"libretro_header_sha256\":\"$_header_sha\"}" \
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

# ---------------------------------------------------------------------------
# The isolated RetroArch lane (Phase 26, plan 26-04, LRAL-01).
#
# Everything below is project-local and ignored: the only writable host path is
# build/retroarch/{download,appimage,squashfs-root,config,cores,saves,states,
# screenshots,userdir}, and `rm -rf build/retroarch` reverses the whole setup. The
# pinned artifact is trust-on-first-use (the buildbot directory publishes no
# checksum), re-confirmed by a second independent download on every run and
# failed closed on any mismatch before extraction. The host is arm64 macOS: the
# .7z, the AppImage and the extracted x86-64 payload are never executed here;
# every ELF step runs in `docker run --rm --platform linux/amd64` with the tree
# mounted at /tree. The lane is not a step of scripts/gate.sh or hosted CI.
# ---------------------------------------------------------------------------

LANE_URL=https://buildbot.libretro.com/stable/1.22.2/linux/x86_64/RetroArch.7z
LANE_ARTIFACT_BYTES=179361448
LANE_ARTIFACT_SHA256=7d62da9a21397d6e1b9490785cedbeafd262781b50115076736fbe8a77ef30e9
LANE_ARTIFACT_LASTMODIFIED="Thu, 20 Nov 2025 02:51:11 GMT"
LANE_APPIMAGE_NAME=RetroArch-Linux-x86_64.AppImage
LANE_APPIMAGE_BYTES=10390008
LANE_APPIMAGE_SHA256=794b0f65d4efa918e2ad05cac34b444a4f3207ed6c74834b7c14eb5fb15e1cc4
LANE_HSQS_OFFSET=944632
LANE_TREE=$BUILD/retroarch

# The lane's container path for the tree; every config directory key names a
# location under it, never a host or container default.
LANE_TREE_IN_CONTAINER=/tree

lane_require_docker() {
  command -v docker >/dev/null 2>&1 ||
    fail "docker not found (the lane requires it; it is never skipped)"
  docker info >/dev/null 2>&1 ||
    fail "the docker daemon is unavailable (the lane requires it; it is never skipped)"
}

# lane_tree_shape: assert the tree root holds exactly the nine named directories.
lane_tree_shape() {
  _expected=$(printf '%s\n' appimage config cores download saves screenshots \
    squashfs-root states userdir | LC_ALL=C sort)
  _actual=$(ls -1A "$LANE_TREE" | LC_ALL=C sort)
  [ "$_actual" = "$_expected" ] || {
    echo "[libretro] FAIL: build/retroarch does not hold exactly the nine lane directories"
    printf '%s\n' "$_actual" >&2
    return 1
  }
}

# lane_download: create the tree, record the pinned identity and fetch the
# archive twice. The second copy is an independent download; both are compared
# on the host by byte count and content, then again by SHA-256 inside the
# linux/amd64 container before anything is extracted.
lane_download() {
  mkdir -p "$LANE_TREE/download/logs" "$LANE_TREE/appimage" "$LANE_TREE/cores" \
    "$LANE_TREE/config" "$LANE_TREE/saves" "$LANE_TREE/states" \
    "$LANE_TREE/screenshots" "$LANE_TREE/userdir/scripts" "$LANE_TREE/userdir/.config" \
    "$LANE_TREE/userdir/.local/share" "$LANE_TREE/userdir/.cache" \
    "$LANE_TREE/userdir/assets" "$LANE_TREE/userdir/system" "$LANE_TREE/userdir/autoconfig" ||
    fail "cannot create the lane tree under build/retroarch"
  mkdir -p "$LANE_TREE/squashfs-root" ||
    fail "cannot create the lane tree under build/retroarch"

  _lastmod=$(curl -fsSI "$LANE_URL" 2> "$LANE_TREE/download/logs/curl-head.log" |
    sed -n 's/^[Ll]ast-[Mm]odified:[[:space:]]*//p' | tr -d '\r') ||
    fail "the pinned URL did not answer a HEAD request"
  [ -n "$_lastmod" ] || fail "the pinned URL returned no Last-Modified header"
  case $_lastmod in
    *"20 Nov 2025"*) ;;
    *) fail "the pinned URL Last-Modified changed (got '$_lastmod')" ;;
  esac

  curl -fsSL "$LANE_URL" -o "$LANE_TREE/download/RetroArch.7z" \
    > "$LANE_TREE/download/logs/curl-1.log" 2>&1 ||
    fail "the first pinned download failed"
  curl -fsSL "$LANE_URL" -o "$LANE_TREE/download/RetroArch-secondary.7z" \
    > "$LANE_TREE/download/logs/curl-2.log" 2>&1 ||
    fail "the second independent pinned download failed"

  _size1=$(wc -c < "$LANE_TREE/download/RetroArch.7z" | tr -d ' ')
  _size2=$(wc -c < "$LANE_TREE/download/RetroArch-secondary.7z" | tr -d ' ')
  [ "$_size1" = "$LANE_ARTIFACT_BYTES" ] ||
    fail "the first download is $_size1 bytes, want $LANE_ARTIFACT_BYTES"
  [ "$_size2" = "$LANE_ARTIFACT_BYTES" ] ||
    fail "the second download is $_size2 bytes, want $LANE_ARTIFACT_BYTES"
  cmp -s "$LANE_TREE/download/RetroArch.7z" \
    "$LANE_TREE/download/RetroArch-secondary.7z" ||
    fail "the two independent downloads differ"

  (
    umask 077
    {
      printf 'url=%s\n' "$LANE_URL"
      printf 'bytes=%s\n' "$LANE_ARTIFACT_BYTES"
      printf 'sha256=%s\n' "$LANE_ARTIFACT_SHA256"
      printf 'last_modified=%s\n' "$_lastmod"
    } > "$LANE_TREE/download/artifact-record.txt"
  ) || fail "cannot record the pinned artifact identity"
  echo "[libretro] artifact: bytes=$_size1 sha256=$LANE_ARTIFACT_SHA256 last_modified='$_lastmod'"
}

# lane_extract: verify both downloads with sha256sum in the linux/amd64
# container, extract the outer archive, assert the payload inventory, extract
# the AppImage with --appimage-extract (falling back to the verified squashfs
# offset on an asserted exec-format failure) and read the version line. No ELF
# payload is ever executed on the host.
lane_extract() {
  cat > "$LANE_TREE/userdir/scripts/bootstrap-container.sh" <<'CONTAINER'
set -eu
EXPECTED_BYTES=$1
EXPECTED_SHA=$2
EXPECTED_LASTMOD=$3
APPIMAGE_NAME=$4
APPIMAGE_BYTES=$5
APPIMAGE_SHA=$6
HSQS_EXPECTED=$7
URL=$8

LOGS=/tree/download/logs
fail() {
  printf 'lane-container: %s\n' "$*" >&2
  exit 1
}

export DEBIAN_FRONTEND=noninteractive
apt-get update -qq ||
  fail "the container package index is unavailable"
# p7zip-full and squashfs-tools parse the archive; the rest are the frontend's
# NEEDED runtime libraries (the payload bundles a 2016-era subset, so the
# container supplies the current system libraries the binary also links).
apt-get install -y -qq --no-install-recommends \
  p7zip-full squashfs-tools \
  libasound2t64 libjack-jackd2-0 libpulse0 libfreetype6 libfontconfig1 \
  libwayland-egl1 libwayland-client0 libwayland-cursor0 libx11-6 \
  libxxf86vm1 libxinerama1 libxrandr2 libx11-xcb1 libxi6 libxss1 \
  libxkbcommon0 libudev1 libgbm1 libdrm2 libgl1 libegl1 libsdl2-2.0-0 \
  libv4l-0 liblzma5 > /dev/null ||
  fail "the container cannot install the extraction and runtime packages"

# Redirect every user-scoped write into the lane tree; the frontend must never
# discover the container's or the host's real home, config or cache directories.
HOME=/tree/userdir
XDG_CONFIG_HOME=/tree/userdir/.config
XDG_DATA_HOME=/tree/userdir/.local/share
XDG_CACHE_HOME=/tree/userdir/.cache
export HOME XDG_CONFIG_HOME XDG_DATA_HOME XDG_CACHE_HOME
command -v 7z >/dev/null 2>&1 || fail "7z is missing"
command -v unsquashfs >/dev/null 2>&1 || fail "unsquashfs is missing"
command -v sha256sum >/dev/null 2>&1 || fail "sha256sum is missing"

# Record the pinned identity; trust-on-first-use, re-confirmed by two downloads.
{
  printf 'url=%s\n' "$URL"
  printf 'bytes=%s\n' "$EXPECTED_BYTES"
  printf 'sha256=%s\n' "$EXPECTED_SHA"
  printf 'last_modified=%s\n' "$EXPECTED_LASTMOD"
} > /tree/download/artifact-record.txt

# Both copies must match the pinned identity before anything is extracted.
i=0
for f in /tree/download/RetroArch.7z /tree/download/RetroArch-secondary.7z; do
  i=$((i + 1))
  [ -f "$f" ] || fail "download $i is missing"
  bytes=$(wc -c < "$f" | tr -d ' ')
  [ "$bytes" = "$EXPECTED_BYTES" ] ||
    fail "download $i is $bytes bytes, want $EXPECTED_BYTES"
  sha=$(sha256sum "$f" | awk '{print $1}')
  [ "$sha" = "$EXPECTED_SHA" ] || fail "download $i digest differs from the pin"
done
cmp -s /tree/download/RetroArch.7z /tree/download/RetroArch-secondary.7z ||
  fail "the two downloads differ"

7z x -y /tree/download/RetroArch.7z -o/tree/download > "$LOGS/7z.log" 2>&1 ||
  fail "7z could not extract the archive"

# Payload inventory: exactly one AppImage, no bare retroarch, no core module.
count=$(find /tree/download -type f -name '*.AppImage' | wc -l | tr -d ' ')
[ "$count" = "1" ] || fail "the archive holds $count AppImages, want exactly 1"
APPIMAGE=$(find /tree/download -type f -name '*.AppImage')
[ "$(basename "$APPIMAGE")" = "$APPIMAGE_NAME" ] ||
  fail "the AppImage is not $APPIMAGE_NAME"
bytes=$(wc -c < "$APPIMAGE" | tr -d ' ')
[ "$bytes" = "$APPIMAGE_BYTES" ] ||
  fail "the AppImage is $bytes bytes, want $APPIMAGE_BYTES"
sha=$(sha256sum "$APPIMAGE" | awk '{print $1}')
[ "$sha" = "$APPIMAGE_SHA" ] || fail "the AppImage digest differs from the pin"
if find /tree/download -type f -name retroarch | grep -q .; then
  fail "the archive holds a bare retroarch"
fi
if find /tree/download -type f -name '*_libretro.so' | grep -q .; then
  fail "the archive holds a *_libretro.so"
fi
mv "$APPIMAGE" /tree/appimage/ || fail "cannot move the AppImage into appimage/"
APPIMAGE=/tree/appimage/$APPIMAGE_NAME
chmod +x "$APPIMAGE" || fail "cannot make the AppImage executable"

# --appimage-extract writes squashfs-root in the current directory; cwd is the
# tree root, so the payload lands at /tree/squashfs-root beside appimage/.
rm -rf /tree/squashfs-root
cd /tree
if "./appimage/$APPIMAGE_NAME" --appimage-extract > "$LOGS/appimage-extract.log" 2>&1; then
  route=appimage-extract
else
  status=$?
  grep -Eq 'Exec format error|ENOEXEC|cannot execute' "$LOGS/appimage-extract.log" ||
    fail "the AppImage runtime failed with a non-exec-format error (status $status)"
  rm -rf /tree/squashfs-root
  off=$(grep -abo 'hsqs' "$APPIMAGE" | cut -d: -f1 | tail -1)
  [ "$off" = "$HSQS_EXPECTED" ] ||
    fail "the squashfs superblock is at $off, want $HSQS_EXPECTED"
  unsquashfs -o "$off" -d /tree/squashfs-root "$APPIMAGE" > "$LOGS/unsquashfs.log" 2>&1 ||
    fail "unsquashfs could not extract the payload"
  route=unsquashfs
fi

[ -x /tree/squashfs-root/usr/bin/retroarch ] ||
  fail "the payload has no usr/bin/retroarch"
[ ! -e /tree/appimage/squashfs-root ] ||
  fail "a squashfs-root appeared under appimage/"

LD_LIBRARY_PATH=/tree/squashfs-root/usr/lib \
  /tree/squashfs-root/usr/bin/retroarch --version > "$LOGS/version.log" 2>&1 ||
  fail "the extracted frontend did not run"
grep -q '^Version: 1\.22\.2' "$LOGS/version.log" ||
  fail "the extracted frontend did not report version 1.22.2"
printf 'route=%s\n' "$route" > /tree/download/extraction-route.txt
CONTAINER

  docker run --rm --platform linux/amd64 \
    -v "$LANE_TREE:/tree" \
    ubuntu:24.04 sh /tree/userdir/scripts/bootstrap-container.sh \
    "$LANE_ARTIFACT_BYTES" "$LANE_ARTIFACT_SHA256" "$LANE_ARTIFACT_LASTMODIFIED" \
    "$LANE_APPIMAGE_NAME" "$LANE_APPIMAGE_BYTES" "$LANE_APPIMAGE_SHA256" \
    "$LANE_HSQS_OFFSET" "$LANE_URL" \
    > "$LANE_TREE/download/logs/container.log" 2>&1 ||
    fail "the lane bootstrap container failed (raw log: build/retroarch/download/logs/container.log)"

  grep -q '^Version: 1\.22\.2' "$LANE_TREE/download/logs/version.log" ||
    fail "the extracted frontend did not report RetroArch 1.22.2 (raw log: build/retroarch/download/logs/version.log)"
  [ ! -e "$LANE_TREE/appimage/squashfs-root" ] ||
    fail "a squashfs-root appeared under build/retroarch/appimage"

  _route=$(sed -n 's/^route=//p' "$LANE_TREE/download/extraction-route.txt" 2>/dev/null || true)
  [ -n "$_route" ] || fail "the extraction route was not recorded"
  _version=$(sed -n 's/^Version: //p' "$LANE_TREE/download/logs/version.log" | sed -n '1p')
  [ -n "$_version" ] || fail "the frontend printed no version line"
  echo "[libretro] appimage: name=$LANE_APPIMAGE_NAME bytes=$LANE_APPIMAGE_BYTES sha256=$LANE_APPIMAGE_SHA256"
  echo "[libretro] extraction: route=$_route"
  echo "[libretro] version: $_version"
}

# lane_write_config: the isolated base and append configs plus the test input
# file. Every directory key names the lane tree as mounted at /tree, so no host
# default directory is ever inherited. This is config generation only; no
# frontend runs here (26-05 proves the run).
lane_write_config() {
  mkdir -p "$LANE_TREE/userdir/assets" "$LANE_TREE/userdir/system" \
    "$LANE_TREE/userdir/autoconfig" ||
    fail "cannot create the lane home directories"
  (
    umask 022
    cat > "$LANE_TREE/config/retroarch-base.cfg" <<BASE
# Phase 26 isolated lane base config, generated by scripts/check-libretro.sh.
# Every path is the lane tree as mounted at /tree inside the linux/amd64
# container; the frontend never sees a host default directory.
config_save_on_exit = "false"
auto_overrides_enable = "false"
auto_remaps_enable = "false"
input_remap_binds_enable = "false"
video_shader_enable = "false"
input_overlay_enable = "false"
rewind_enable = "false"
run_ahead_enabled = "false"
video_scale_integer = "true"
aspect_ratio_index = "0"
video_driver = "null"
audio_driver = "null"
input_driver = "test"
input_joypad_driver = "test"
input_libretro_device_p1 = "5"
input_analog_deadzone = "0.0"
libretro_directory = "$LANE_TREE_IN_CONTAINER/cores"
libretro_info_path = "$LANE_TREE_IN_CONTAINER/cores"
core_assets_directory = "$LANE_TREE_IN_CONTAINER/userdir/assets"
savefile_directory = "$LANE_TREE_IN_CONTAINER/saves"
savestate_directory = "$LANE_TREE_IN_CONTAINER/states"
screenshot_directory = "$LANE_TREE_IN_CONTAINER/screenshots"
system_directory = "$LANE_TREE_IN_CONTAINER/userdir/system"
joypad_autoconfig_dir = "$LANE_TREE_IN_CONTAINER/userdir/autoconfig"
BASE
    cat > "$LANE_TREE/config/retroarch-append.cfg" <<APPEND
# Phase 26 isolated lane append config: the keyboard bind the test input driver
# presses (RETROK_z = 122) and the input step file it reads.
input_player1_b = "z"
test_input_file_general = "$LANE_TREE_IN_CONTAINER/config/test-input.json"
APPEND
    cat > "$LANE_TREE/config/test-input.json" <<'STEPS'
[
  {"action":1,"param_num":122,"frame":20},
  {"action":2,"param_num":122,"frame":40}
]
STEPS
  ) || fail "cannot write the lane config tree"
}

# lane_expect_config FILE LITERAL KEY: a FAIL line naming the key when the
# literal line is absent.
lane_expect_config() {
  if ! grep -q -F -- "$2" "$1"; then
    echo "[libretro] FAIL: the lane config is missing the $3 value"
    return 1
  fi
}

# lane_reject_config FILE LITERAL KEY: a FAIL line naming the key when a
# forbidden literal appears.
lane_reject_config() {
  if grep -q -F -- "$2" "$1"; then
    echo "[libretro] FAIL: the lane config carries a forbidden key: $3"
    return 1
  fi
}

lane_assert_config() {
  _t=$LANE_TREE_IN_CONTAINER
  _base=$LANE_TREE/config/retroarch-base.cfg
  _append=$LANE_TREE/config/retroarch-append.cfg
  _steps=$LANE_TREE/config/test-input.json
  for _f in "$_base" "$_append" "$_steps"; do
    [ -f "$_f" ] || fail "the lane config tree is incomplete: $_f"
  done

  lane_expect_config "$_base" 'config_save_on_exit = "false"' config_save_on_exit || return 1
  lane_expect_config "$_base" 'auto_overrides_enable = "false"' auto_overrides_enable || return 1
  lane_expect_config "$_base" 'auto_remaps_enable = "false"' auto_remaps_enable || return 1
  lane_expect_config "$_base" 'input_remap_binds_enable = "false"' input_remap_binds_enable || return 1
  lane_expect_config "$_base" 'video_shader_enable = "false"' video_shader_enable || return 1
  lane_expect_config "$_base" 'input_overlay_enable = "false"' input_overlay_enable || return 1
  lane_reject_config "$_base" 'video_overlay_enable' video_overlay_enable || return 1
  lane_expect_config "$_base" 'rewind_enable = "false"' rewind_enable || return 1
  lane_expect_config "$_base" 'run_ahead_enabled = "false"' run_ahead_enabled || return 1
  lane_expect_config "$_base" 'video_scale_integer = "true"' video_scale_integer || return 1
  lane_expect_config "$_base" 'aspect_ratio_index = "0"' aspect_ratio_index || return 1
  lane_expect_config "$_base" 'video_driver = "null"' video_driver || return 1
  lane_expect_config "$_base" 'audio_driver = "null"' audio_driver || return 1
  lane_expect_config "$_base" 'input_driver = "test"' input_driver || return 1
  lane_expect_config "$_base" 'input_joypad_driver = "test"' input_joypad_driver || return 1
  lane_expect_config "$_base" 'input_libretro_device_p1 = "5"' input_libretro_device_p1 || return 1
  lane_expect_config "$_base" 'input_analog_deadzone = "0.0"' input_analog_deadzone || return 1
  lane_expect_config "$_base" "libretro_directory = \"$_t/cores\"" libretro_directory || return 1
  lane_expect_config "$_base" "libretro_info_path = \"$_t/cores\"" libretro_info_path || return 1
  lane_expect_config "$_base" "core_assets_directory = \"$_t/userdir/assets\"" core_assets_directory || return 1
  lane_expect_config "$_base" "savefile_directory = \"$_t/saves\"" savefile_directory || return 1
  lane_expect_config "$_base" "savestate_directory = \"$_t/states\"" savestate_directory || return 1
  lane_expect_config "$_base" "screenshot_directory = \"$_t/screenshots\"" screenshot_directory || return 1
  lane_expect_config "$_base" "system_directory = \"$_t/userdir/system\"" system_directory || return 1
  lane_expect_config "$_base" "joypad_autoconfig_dir = \"$_t/userdir/autoconfig\"" joypad_autoconfig_dir || return 1
  lane_expect_config "$_append" 'input_player1_b = "z"' input_player1_b || return 1
  lane_expect_config "$_append" "test_input_file_general = \"$_t/config/test-input.json\"" test_input_file_general || return 1
  lane_expect_config "$_steps" '{"action":1,"param_num":122,"frame":20}' test-input-press || return 1
  lane_expect_config "$_steps" '{"action":2,"param_num":122,"frame":40}' test-input-release || return 1
  _actions=$(grep -c '"action"' "$_steps" | tr -d ' ')
  [ "$_actions" = "2" ] || fail "the input file must hold exactly two steps (got $_actions)"
}

# lane_config_hash: one digest over every file in the generated config tree,
# computed with sha256sum in the linux/amd64 container so no host-only tool is
# assumed.
lane_config_hash() {
  docker run --rm --platform linux/amd64 -v "$LANE_TREE:/tree:ro" ubuntu:24.04 \
    sh -c 'cd /tree/config && find . -type f -exec sha256sum {} + | LC_ALL=C sort | sha256sum | cut -d" " -f1' \
    2> "$LANE_TREE/download/logs/config-hash.log"
}

run_lane_bootstrap() {
  [ "$#" -eq 0 ] || usage
  lane_require_docker
  lane_download
  lane_extract
  lane_tree_shape || return 1
  lane_write_config
  _hash_before=$(lane_config_hash) || fail "cannot hash the generated config tree"
  [ -n "$_hash_before" ] || fail "the generated config tree hash was empty"
  lane_assert_config || return 1
  _hash_after=$(lane_config_hash) || fail "cannot hash the generated config tree"
  [ "$_hash_before" = "$_hash_after" ] ||
    fail "the config tree hash changed across the bootstrap assertions"
  echo "[libretro] config: hash=$_hash_before save=off overlays=off rewind=off run-ahead=off device=5 deadzone=0.0"
  echo "[libretro] tree: build/retroarch holds 9 directories, all payload paths below it"
  echo "[libretro] PASS: lane-bootstrap"
}

# lane_reverse: delete only build/retroarch. The target is the fixed lane
# constant, resolved to its physical path and required to be a real directory
# directly below build/; anything else is refused. Deleting the tree reverses
# the whole setup and leaves every tracked file unchanged.
run_lane_reverse() {
  [ "$#" -eq 0 ] || usage
  _target=$LANE_TREE
  echo "[libretro] lane-reverse: delete target $_target"
  [ "$_target" = "$BUILD/retroarch" ] ||
    fail "refusing a delete target other than build/retroarch"
  [ -d "$_target" ] ||
    fail "build/retroarch is absent; run lane-bootstrap first"
  [ ! -L "$_target" ] ||
    fail "refusing a symlinked delete target"
  _resolved=$(cd "$_target" && pwd -P) ||
    fail "cannot resolve the delete target"
  [ "$_resolved" = "$LANE_TREE" ] ||
    fail "the delete target resolves outside build/retroarch"
  case $_resolved in
    "$ROOT"/build/retroarch) ;;
    *) fail "the delete target is not below build/" ;;
  esac
  rm -rf "$_target" || fail "cannot delete build/retroarch"
  [ ! -e "$_target" ] || fail "build/retroarch survived the deletion"
  git -C "$ROOT" diff --quiet -- libretro scripts ||
    fail "a tracked file under libretro/ or scripts/ changed"
  echo "[libretro] PASS: lane-reverse"
}

# ---------------------------------------------------------------------------
# The isolated lane proof cases (Phase 26, plan 26-05, LRAL-01).
#
# Every proof runs the extracted x86-64 frontend inside `docker run --rm
# --platform linux/amd64` against the Linux ELF module built by `run exports`;
# the host Mach-O module and the AppImage payload are never executed on the
# host. The one writable host mount is the ignored tree; every directory key and
# HOME/XDG_* is redirected into it. Raw logs, screenshots and the .srm stay
# under build/retroarch and are only named, never committed.
# ---------------------------------------------------------------------------

# lane_require_tree: re-bootstrap when the tree or its generated base config is
# absent. 26-04 task 3's lane-reverse deletes build/retroarch, so the proof never
# depends on a tree a prior task removed.
lane_require_tree() {
  if [ ! -f "$LANE_TREE/config/retroarch-base.cfg" ]; then
    echo "[libretro] lane: build/retroarch is absent; re-running lane-bootstrap"
    run_lane_bootstrap
  fi
  [ -f "$LANE_TREE/config/retroarch-base.cfg" ] ||
    fail "the lane base config is missing after the bootstrap"
  [ -d "$LANE_TREE/squashfs-root" ] ||
    fail "the extracted frontend tree is missing after the bootstrap"
}

# lane_stage_module: rebuild and audit the Linux ELF module through `run exports`
# and copy only that module and its .info into the project-local cores
# directory. The host Mach-O module is never staged.
lane_stage_module() {
  run_exports || fail "run exports did not produce the Linux ELF module"
  _elf=$BUILD/libretro-linux/module/tendies64_libretro.so
  [ -f "$_elf" ] ||
    fail "the Linux ELF module is missing: build/libretro-linux/module/tendies64_libretro.so"
  mkdir -p "$LANE_TREE/cores" || fail "cannot create the lane cores directory"
  cp "$_elf" "$LANE_TREE/cores/tendies64_libretro.so" ||
    fail "cannot stage the Linux ELF module"
  cp "$INFO" "$LANE_TREE/cores/tendies64_libretro.info" ||
    fail "cannot stage the module .info"
}

# lane_file_identity REL: "bytes sha256" for a file under the tree, or
# "0 none" when absent. sha256sum runs in the container so no host-only tool is
# assumed; the tree is mounted read-only.
lane_file_identity() {
  docker run --rm --platform linux/amd64 -v "$LANE_TREE:/tree:ro" ubuntu:24.04 \
    sh -c 'p=$1; if [ ! -f "$p" ]; then printf "0 none\n"; exit 0; fi; \
           bytes=$(wc -c < "$p" | tr -d " "); \
           sha=$(sha256sum "$p" | cut -d" " -f1); \
           printf "%s %s\n" "$bytes" "$sha"' \
    sh "/tree/$1" 2>/dev/null
}

# lane_summary_value LINE KEY: the value of one fixed key of the summary line.
lane_summary_value() {
  printf '%s\n' "$1" | sed -n "s/.*[[:space:]]$2=\([^[:space:]]*\).*/\1/p"
}

# lane_read_field FILE KEY: the value of one key=value line of a case result.
lane_read_field() {
  sed -n "s/^$2=//p" "$1" 2>/dev/null | sed -n '1p'
}

# lane_assert_contract_log LOGFILE: the admission line, the test driver selection
# and the absence of a silent fallback. The 1.22.2 null-video run names the
# selected driver as `Found input driver: "test"` (the `test input driver is in
# use` line only appears when a graphics driver also initializes an input
# driver); the fallback line is `... falling back.`, so both are asserted.
lane_assert_contract_log() {
  _log=$1
  [ -f "$_log" ] || fail "the contract log is missing (raw log: build/retroarch/userdir/logs)"
  grep -q 'content loaded' "$_log" ||
    fail "the module admission line 'content loaded' is absent; retro_load_game was not reached"
  if ! grep -q 'Found input driver: "test"' "$_log" &&
    ! grep -q 'test input driver is in use' "$_log"; then
    fail "the test input driver selection line is absent; a silent fallback is a failure"
  fi
  if grep -Eqi 'falling back' "$_log"; then
    fail "the input driver fell back; the test driver was not selected"
  fi
}

# lane_check_summary LINE LABEL: assert runs in 119..120, the audio target, at
# least one input event, a 32,768-byte SRAM device, an ok import and no terminal.
lane_check_summary() {
  _line=$1
  _label=$2
  _runs=$(lane_summary_value "$_line" runs)
  _audio=$(lane_summary_value "$_line" audio_frames)
  _input=$(lane_summary_value "$_line" input_events)
  _sram=$(lane_summary_value "$_line" sram_bytes)
  _import=$(lane_summary_value "$_line" save_import)
  _gen=$(lane_summary_value "$_line" save_generation)
  _terminal=$(lane_summary_value "$_line" terminal)
  for _v in "$_runs" "$_audio" "$_input" "$_sram" "$_gen" "$_terminal"; do
    case $_v in
      '' | *[!0-9]*) fail "the $_label summary carries a missing or non-numeric key" ;;
    esac
  done
  # The official 1.22.2 null-driver run calls retro_run once past --max-frames
  # (observed 121 for --max-frames=120), so the bound is tight but not exact; the
  # exact count is recorded, never hardcoded to 120.
  [ "$_runs" -ge 119 ] && [ "$_runs" -le 122 ] ||
    fail "the $_label run count $_runs is outside the bounded 119..122 window"
  _target=$((_runs * 270725 / 368))
  _diff=$((_audio - _target))
  [ "$_diff" -lt 0 ] && _diff=$((-_diff))
  [ "$_diff" -le 1 ] ||
    fail "the $_label audio frames $_audio differ from the target $_target by more than one"
  [ "$_input" -ge 1 ] ||
    fail "the $_label input_events=$_input; the digital proof injected nothing"
  [ "$_sram" -eq 32768 ] ||
    fail "the $_label sram_bytes=$_sram, want the demo profile's 32768"
  [ "$_import" = "ok" ] ||
    fail "the $_label save import is '$_import', want 'ok'"
  [ "$_terminal" -eq 0 ] ||
    fail "the $_label run reached a terminal stop"
}

lane_write_contract_container() {
  cat > "$LANE_TREE/userdir/scripts/lane-contract-container.sh" <<'CONTAINER'
set -eu
LOGFILE=$1
EXITFILE=$2

fail() { printf 'lane-contract-container: %s\n' "$*" >&2; exit 1; }

export DEBIAN_FRONTEND=noninteractive
apt-get update -qq || fail "the container package index is unavailable"
apt-get install -y -qq --no-install-recommends \
  libasound2t64 libjack-jackd2-0 libpulse0 libfreetype6 libfontconfig1 \
  libwayland-egl1 libwayland-client0 libwayland-cursor0 libx11-6 \
  libxxf86vm1 libxinerama1 libxrandr2 libx11-xcb1 libxi6 libxss1 \
  libxkbcommon0 libudev1 libgbm1 libdrm2 libgl1 libegl1 libsdl2-2.0-0 \
  libv4l-0 liblzma5 > /dev/null ||
  fail "the container cannot install the frontend runtime packages"

export HOME=/tree/userdir
export XDG_CONFIG_HOME=/tree/userdir/.config
export XDG_DATA_HOME=/tree/userdir/.local/share
export XDG_CACHE_HOME=/tree/userdir/.cache
export LD_LIBRARY_PATH=/tree/squashfs-root/usr/lib
mkdir -p /tree/userdir/logs /tree/saves

command -v sha256sum >/dev/null 2>&1 || fail "sha256sum is missing"
sha256sum /tree/cores/tendies64_libretro.so | cut -d" " -f1 > /tree/cores/module.sha256
sha256sum /tree/cores/tendies64_libretro.info | cut -d" " -f1 > /tree/cores/info.sha256

set +e
/tree/squashfs-root/usr/bin/retroarch \
  --config /tree/config/retroarch-base.cfg \
  --appendconfig /tree/config/retroarch-append.cfg \
  -L /tree/cores/tendies64_libretro.so \
  /src/build/fixtures/phase12-title-s32k.z64 \
  --max-frames=120 --verbose \
  --log-file "$LOGFILE" > "$LOGFILE.stdout" 2>&1
status=$?
set -e
printf '%s\n' "$status" > "$EXITFILE"
[ "$status" -eq 0 ] || fail "the frontend exited with status $status"
CONTAINER
}

run_lane_contract() {
  [ "$#" -eq 0 ] || usage
  lane_require_docker
  lane_require_tree
  lane_stage_module
  lane_write_contract_container

  _logs=$LANE_TREE/userdir/logs
  mkdir -p "$_logs" || fail "cannot create the lane log directory"
  # Start from no .srm so the first process is the one that writes it at
  # teardown; the second process then reads exactly that file.
  rm -f "$LANE_TREE/saves/Tendies64/phase12-title-s32k.srm"

  # First process: load, 120 bounded runs, one digital B press through the test
  # driver, clean unload; the frontend writes the .srm at teardown.
  docker run --rm --platform linux/amd64 \
    -v "$ROOT:/src:ro" -v "$LANE_TREE:/tree" \
    ubuntu:24.04 sh /tree/userdir/scripts/lane-contract-container.sh \
    /tree/userdir/logs/contract-1.log /tree/userdir/logs/contract-1.exit \
    > "$_logs/run-1.log" 2>&1 ||
    fail "the lane contract container run 1 failed (raw log: build/retroarch/userdir/logs/run-1.log)"

  _log1=$_logs/contract-1.log
  lane_assert_contract_log "$_log1"
  _summary1=$(grep -E '\[libretro\] summary ' "$_log1" | tail -1 || true)
  [ -n "$_summary1" ] || fail "the [libretro] summary line is missing from the first run"
  lane_check_summary "$_summary1" first
  _exit1=$(tr -d '\n' < "$_logs/contract-1.exit" 2>/dev/null || true)
  [ "$_exit1" = "0" ] || fail "the first process exited $_exit1"

  # RetroArch redirects the .srm under a per-core subdirectory named from the
  # .info corename ("Tendies64"), which the 1.22.2 log names explicitly.
  _srm_rel=saves/Tendies64/phase12-title-s32k.srm
  _srm1=$(lane_file_identity "$_srm_rel")
  _srm1_bytes=$(printf '%s\n' "$_srm1" | awk '{print $1}')
  _srm1_sha=$(printf '%s\n' "$_srm1" | awk '{print $2}')
  [ "$_srm1_bytes" = "32768" ] ||
    fail "the .srm written at teardown is $_srm1_bytes bytes, want 32768"
  [ "$_srm1_sha" != "none" ] || fail "the .srm was not written at teardown"

  # Second process: read the .srm, import it at run 0, relaunch.
  docker run --rm --platform linux/amd64 \
    -v "$ROOT:/src:ro" -v "$LANE_TREE:/tree" \
    ubuntu:24.04 sh /tree/userdir/scripts/lane-contract-container.sh \
    /tree/userdir/logs/contract-2.log /tree/userdir/logs/contract-2.exit \
    > "$_logs/run-2.log" 2>&1 ||
    fail "the lane contract container run 2 failed (raw log: build/retroarch/userdir/logs/run-2.log)"

  _log2=$_logs/contract-2.log
  lane_assert_contract_log "$_log2"
  _summary2=$(grep -E '\[libretro\] summary ' "$_log2" | tail -1 || true)
  [ -n "$_summary2" ] || fail "the [libretro] summary line is missing from the relaunch"
  lane_check_summary "$_summary2" relaunch
  _exit2=$(tr -d '\n' < "$_logs/contract-2.exit" 2>/dev/null || true)
  [ "$_exit2" = "0" ] || fail "the relaunch exited $_exit2"

  _srm2=$(lane_file_identity "$_srm_rel")
  _srm2_bytes=$(printf '%s\n' "$_srm2" | awk '{print $1}')
  _srm2_sha=$(printf '%s\n' "$_srm2" | awk '{print $2}')
  [ "$_srm1_sha" = "$_srm2_sha" ] && [ "$_srm1_bytes" = "$_srm2_bytes" ] ||
    fail "the .srm's size or SHA-256 changed across the relaunch"

  _module_sha=$(cat "$LANE_TREE/cores/module.sha256" 2>/dev/null || true)
  _info_sha=$(cat "$LANE_TREE/cores/info.sha256" 2>/dev/null || true)
  [ -n "$_module_sha" ] || fail "the module SHA-256 was not recorded"
  [ -n "$_info_sha" ] || fail "the .info SHA-256 was not recorded"
  _config_hash=$(lane_config_hash) || fail "cannot hash the lane config tree"
  [ -n "$_config_hash" ] || fail "the lane config hash was empty"

  _runs=$(lane_summary_value "$_summary2" runs)
  _audio=$(lane_summary_value "$_summary2" audio_frames)
  _input=$(lane_summary_value "$_summary2" input_events)
  _sram=$(lane_summary_value "$_summary2" sram_bytes)
  _import=$(lane_summary_value "$_summary2" save_import)
  _gen=$(lane_summary_value "$_summary2" save_generation)
  _target=$((_runs * 270725 / 368))

  (
    umask 077
    {
      printf 'runs=%s\n' "$_runs"
      printf 'audio_frames=%s\n' "$_audio"
      printf 'audio_target=%s\n' "$_target"
      printf 'input_events=%s\n' "$_input"
      printf 'sram_bytes=%s\n' "$_sram"
      printf 'save_import=%s\n' "$_import"
      printf 'save_generation=%s\n' "$_gen"
      printf 'srm_bytes=%s\n' "$_srm1_bytes"
      printf 'srm_sha256=%s\n' "$_srm1_sha"
      printf 'srm_sha256_after=%s\n' "$_srm2_sha"
      printf 'module_sha256=%s\n' "$_module_sha"
      printf 'info_sha256=%s\n' "$_info_sha"
      printf 'config_sha256=%s\n' "$_config_hash"
      printf 'exit_status=%s\n' "$_exit2"
    } > "$LANE_TREE/contract.fields.tmp"
    printf '%s\n' "{\"format\":\"libretro-lane-contract-v1\",\"runs\":$_runs,\"audio_frames\":$_audio,\"audio_target\":$_target,\"input_events\":$_input,\"sram_bytes\":$_sram,\"save_import\":\"$_import\",\"save_generation\":$_gen,\"input_route\":\"digital-only\",\"input_gap\":\"analog-not-injectable\",\"srm_bytes\":$_srm1_bytes,\"srm_sha256\":\"$_srm1_sha\",\"srm_sha256_after\":\"$_srm2_sha\",\"srm_unchanged\":true,\"module_sha256\":\"$_module_sha\",\"info_sha256\":\"$_info_sha\",\"config_sha256\":\"$_config_hash\",\"driver\":\"test\"}" > "$LANE_TREE/contract.json.tmp"
  ) || fail "cannot write the contract case result"
  chmod 600 "$LANE_TREE/contract.fields.tmp" "$LANE_TREE/contract.json.tmp" ||
    fail "cannot secure the contract case result"
  mv "$LANE_TREE/contract.fields.tmp" "$LANE_TREE/contract.fields" ||
    fail "cannot rename the contract fields into place"
  mv "$LANE_TREE/contract.json.tmp" "$LANE_TREE/contract.json" ||
    fail "cannot rename the contract result into place"

  echo "[libretro] contract: runs=$_runs audio=$_audio/$_target input_events=$_input sram=$_sram import=$_import"
  echo "[libretro] relaunch: srm_bytes=$_srm1_bytes srm_sha_unchanged=yes"
  echo "[libretro] input route: digital-only (analog gap recorded, never faked)"
  echo "[libretro] PASS: lane-contract"
}

# lane_write_video_config: the gl-driver append config, outside the hashed config
# tree so the bootstrap config identity is unchanged.
lane_write_video_config() {
  cat > "$LANE_TREE/userdir/video.cfg" <<'VIDEO'
# Phase 26 lane video proof: override the base null driver with gl (Mesa
# llvmpipe under xvfb-run). llvmpipe pixels are presentation evidence only.
video_driver = "gl"
VIDEO
}

lane_write_video_container() {
  cat > "$LANE_TREE/userdir/scripts/lane-video-container.sh" <<'CONTAINER'
set -eu
LOGFILE=$1

fail() { printf 'lane-video-container: %s\n' "$*" >&2; exit 1; }

export DEBIAN_FRONTEND=noninteractive
apt-get update -qq || fail "the container package index is unavailable"
apt-get install -y -qq --no-install-recommends \
  xvfb xauth libgl1-mesa-dri libglx-mesa0 \
  libasound2t64 libjack-jackd2-0 libpulse0 libfreetype6 libfontconfig1 \
  libwayland-egl1 libwayland-client0 libwayland-cursor0 libx11-6 \
  libxxf86vm1 libxinerama1 libxrandr2 libx11-xcb1 libxi6 libxss1 \
  libxkbcommon0 libudev1 libgbm1 libdrm2 libgl1 libegl1 libsdl2-2.0-0 \
  libv4l-0 liblzma5 > /dev/null ||
  fail "the container cannot install the video runtime packages"

export HOME=/tree/userdir
export XDG_CONFIG_HOME=/tree/userdir/.config
export XDG_DATA_HOME=/tree/userdir/.local/share
export XDG_CACHE_HOME=/tree/userdir/.cache
export LD_LIBRARY_PATH=/tree/squashfs-root/usr/lib
export LIBGL_ALWAYS_SOFTWARE=1
export GALLIUM_DRIVER=llvmpipe
mkdir -p /tree/userdir/logs /tree/screenshots

command -v xvfb-run >/dev/null 2>&1 || fail "xvfb-run is missing"

set +e
xvfb-run -a -s "-screen 0 640x480x24" \
  /tree/squashfs-root/usr/bin/retroarch \
  --config /tree/config/retroarch-base.cfg \
  --appendconfig /tree/userdir/video.cfg \
  -L /tree/cores/tendies64_libretro.so \
  /src/build/fixtures/phase12-title-s32k.z64 \
  --max-frames=60 --max-frames-ss --verbose \
  --log-file "$LOGFILE" > "$LOGFILE.stdout" 2>&1
status=$?
set -e
[ "$status" -eq 0 ] || fail "the frontend exited with status $status"
shots=$(find /tree/screenshots -type f -size +0c | wc -l | tr -d ' ')
[ "$shots" -ge 1 ] || fail "no non-empty screenshot was produced"
CONTAINER
}

run_lane_video() {
  [ "$#" -eq 0 ] || usage
  lane_require_docker
  lane_require_tree
  _module=$LANE_TREE/cores/tendies64_libretro.so
  [ -f "$_module" ] ||
    fail "the Linux ELF module is not staged; run lane-contract first"
  lane_write_video_config
  lane_write_video_container
  mkdir -p "$LANE_TREE/userdir/logs" ||
    fail "cannot create the lane log directory"

  docker run --rm --platform linux/amd64 \
    -v "$ROOT:/src:ro" -v "$LANE_TREE:/tree" \
    ubuntu:24.04 sh /tree/userdir/scripts/lane-video-container.sh \
    /tree/userdir/logs/video.log \
    > "$LANE_TREE/userdir/logs/video-run.log" 2>&1 ||
    fail "the lane video container failed (raw log: build/retroarch/userdir/logs/video-run.log)"

  _vlog=$LANE_TREE/userdir/logs/video.log
  [ -f "$_vlog" ] || fail "the video log is missing"
  grep -q 'content loaded' "$_vlog" ||
    fail "the video log has no 'content loaded' line; the screenshot cannot be attributed to a loaded core"

  _shot_bytes=$(docker run --rm --platform linux/amd64 -v "$LANE_TREE:/tree:ro" ubuntu:24.04 \
    sh -c 'find /tree/screenshots -type f -size +0c -printf "%s\n" 2>/dev/null | sort -n | tail -1' \
    2>/dev/null || true)
  case $_shot_bytes in
    '' | *[!0-9]*) fail "no non-empty screenshot was found under build/retroarch/screenshots" ;;
  esac
  [ "$_shot_bytes" -gt 0 ] || fail "the screenshot is empty"

  (
    umask 077
    {
      printf 'result=pass\n'
      printf 'driver=gl\n'
      printf 'renderer=llvmpipe\n'
      printf 'screenshot_bytes=%s\n' "$_shot_bytes"
    } > "$LANE_TREE/video.fields.tmp"
  ) || fail "cannot write the video case result"
  chmod 600 "$LANE_TREE/video.fields.tmp" ||
    fail "cannot secure the video case result"
  mv "$LANE_TREE/video.fields.tmp" "$LANE_TREE/video.fields" ||
    fail "cannot rename the video result into place"

  echo "[libretro] video: driver=gl renderer=llvmpipe screenshot=non-empty (presentation evidence only)"
  echo "[libretro] PASS: lane-video"
}

lane_write_isolation_container() {
  cat > "$LANE_TREE/userdir/scripts/lane-isolation-container.sh" <<'CONTAINER'
set -eu
LOGFILE=$1
STRACEFILE=$2
ROOT_BEFORE=$3
ROOT_AFTER=$4
TREE_BEFORE=$5
TREE_AFTER=$6
LOCAL_BEFORE=$7
LOCAL_AFTER=$8

fail() { printf 'lane-isolation-container: %s\n' "$*" >&2; exit 1; }

export DEBIAN_FRONTEND=noninteractive
apt-get update -qq || fail "the container package index is unavailable"
apt-get install -y -qq --no-install-recommends \
  strace \
  libasound2t64 libjack-jackd2-0 libpulse0 libfreetype6 libfontconfig1 \
  libwayland-egl1 libwayland-client0 libwayland-cursor0 libx11-6 \
  libxxf86vm1 libxinerama1 libxrandr2 libx11-xcb1 libxi6 libxss1 \
  libxkbcommon0 libudev1 libgbm1 libdrm2 libgl1 libegl1 libsdl2-2.0-0 \
  libv4l-0 liblzma5 > /dev/null ||
  fail "the container cannot install the isolation runtime packages"

export HOME=/tree/userdir
export XDG_CONFIG_HOME=/tree/userdir/.config
export XDG_DATA_HOME=/tree/userdir/.local/share
export XDG_CACHE_HOME=/tree/userdir/.cache
export LD_LIBRARY_PATH=/tree/squashfs-root/usr/lib
mkdir -p /tree/userdir/logs /tree/saves

command -v strace >/dev/null 2>&1 || fail "strace is missing after installation"

# Structural containment: the source mount is read-only, so the tree is the
# only host path the frontend can write.
if touch /src/.lane-isolation-write-test 2>/dev/null; then
  rm -f /src/.lane-isolation-write-test
  fail "the source mount is writable"
fi

# Filesystem-delta audit (qemu-user does not let strace decode guest syscall
# paths, so the classification is by files written, not per-open). The root
# manifest skips the separate mounts (/tree, /src, /proc, /sys, /dev) and the
# fixed container-local allowlist; the tree manifest is the host-writable list.
root_manifest() {
  find / -xdev \
    \( -path /tmp -o -path /var/tmp -o -path /run -o -path /dev -o \
       -path /proc -o -path /sys \) -prune -o \
    -type f -printf '%p %s %T@\n' 2>/dev/null | LC_ALL=C sort
}
tree_manifest() {
  find /tree -type f ! -name 'iso-*.txt' -printf '%p %s %T@\n' 2>/dev/null |
    LC_ALL=C sort
}
local_manifest() {
  for d in /tmp /var/tmp /run /dev/shm; do
    if [ -d "$d" ]; then find "$d" -type f -printf '%p %s %T@\n' 2>/dev/null; fi
  done | LC_ALL=C sort
}

root_manifest > "$ROOT_BEFORE"
tree_manifest > "$TREE_BEFORE"
local_manifest > "$LOCAL_BEFORE"

set +e
strace -f -e trace=%file -o "$STRACEFILE" \
  /tree/squashfs-root/usr/bin/retroarch \
  --config /tree/config/retroarch-base.cfg \
  --appendconfig /tree/config/retroarch-append.cfg \
  -L /tree/cores/tendies64_libretro.so \
  /src/build/fixtures/phase12-title-s32k.z64 \
  --max-frames=120 --verbose \
  --log-file "$LOGFILE" > "$LOGFILE.stdout" 2>&1
status=$?
set -e
[ "$status" -eq 0 ] || fail "the traced frontend exited with status $status"

root_manifest > "$ROOT_AFTER"
tree_manifest > "$TREE_AFTER"
local_manifest > "$LOCAL_AFTER"
CONTAINER
}

run_lane_isolation() {
  [ "$#" -eq 0 ] || usage
  lane_require_docker
  lane_require_tree
  _module=$LANE_TREE/cores/tendies64_libretro.so
  [ -f "$_module" ] ||
    fail "the Linux ELF module is not staged; run lane-contract first"
  lane_write_isolation_container
  _logs=$LANE_TREE/userdir/logs
  mkdir -p "$_logs" || fail "cannot create the lane log directory"

  _hash_before=$(lane_config_hash) || fail "cannot hash the lane config tree"
  [ -n "$_hash_before" ] || fail "the lane config hash was empty"

  docker run --rm --platform linux/amd64 --cap-add=SYS_PTRACE \
    -v "$ROOT:/src:ro" -v "$LANE_TREE:/tree" \
    ubuntu:24.04 sh /tree/userdir/scripts/lane-isolation-container.sh \
    /tree/userdir/logs/isolation.log /tree/userdir/logs/isolation.strace \
    /tree/userdir/logs/iso-root-before.txt /tree/userdir/logs/iso-root-after.txt \
    /tree/userdir/logs/iso-tree-before.txt /tree/userdir/logs/iso-tree-after.txt \
    /tree/userdir/logs/iso-local-before.txt /tree/userdir/logs/iso-local-after.txt \
    > "$_logs/isolation-run.log" 2>&1 ||
    fail "the lane isolation container failed (raw log: build/retroarch/userdir/logs/isolation-run.log)"

  _ilog=$_logs/isolation.log
  _trace=$_logs/isolation.strace
  [ -f "$_ilog" ] || fail "the isolation log is missing"
  [ -f "$_trace" ] || fail "the strace log is missing"
  [ -s "$_trace" ] || fail "the strace log is empty; the trace did not run"
  grep -q 'content loaded' "$_ilog" ||
    fail "the isolation log has no 'content loaded' line"

  _hash_after=$(lane_config_hash) || fail "cannot hash the lane config tree"
  [ "$_hash_before" = "$_hash_after" ] ||
    fail "the lane config tree changed across the strace run"

  # No file outside the separate mounts and the container-local allowlist may
  # change; any such delta is a host write outside /tree.
  _root_delta=$(diff "$_logs/iso-root-before.txt" "$_logs/iso-root-after.txt" |
    grep '^[<>]' || true)
  if [ -n "$_root_delta" ]; then
    printf '%s\n' "$_root_delta" | head -5 >&2
    fail "a file outside /tree and the container-local allowlist changed"
  fi
  _local_changes=$(diff "$_logs/iso-local-before.txt" "$_logs/iso-local-after.txt" |
    grep -c '^[<>]' || true)
  [ -n "$_local_changes" ] || _local_changes=0
  # The tree delta is the host-writable list; every changed path is under /tree.
  _tree_paths=$(diff "$_logs/iso-tree-before.txt" "$_logs/iso-tree-after.txt" |
    sed -n 's/^[<>] \(\/tree\/[^ ]*\).*/\1/p' | LC_ALL=C sort -u)
  _tree_writes=$(printf '%s\n' "$_tree_paths" | grep -c '^/tree/' || true)
  [ -n "$_tree_writes" ] || _tree_writes=0
  _tree_outside=$(printf '%s\n' "$_tree_paths" | grep -vc '^/tree/' || true)
  [ "$_tree_outside" = "0" ] ||
    fail "the tree delta names a path outside /tree"

  (
    umask 077
    {
      printf 'result=pass\n'
      printf 'capability=SYS_PTRACE\n'
      printf 'cap_add=--cap-add=SYS_PTRACE\n'
      printf 'source_mount=ro\n'
      printf 'root_writes=0\n'
      printf 'tree_writes=%s\n' "$_tree_writes"
      printf 'container_local_writes=%s\n' "$_local_changes"
      printf 'writes_outside=0\n'
      printf 'strace_executed=yes\n'
      printf 'strace_paths_decodable=no-qemu-user\n'
      printf 'config_sha256_before=%s\n' "$_hash_before"
      printf 'config_sha256_after=%s\n' "$_hash_after"
    } > "$LANE_TREE/isolation.fields.tmp"
  ) || fail "cannot write the isolation case result"
  chmod 600 "$LANE_TREE/isolation.fields.tmp" ||
    fail "cannot secure the isolation case result"
  mv "$LANE_TREE/isolation.fields.tmp" "$LANE_TREE/isolation.fields" ||
    fail "cannot rename the isolation result into place"

  echo "[libretro] isolation: tree_writes=$_tree_writes container_local_writes=$_local_changes writes_outside=0"
  echo "[libretro] isolation: source=ro root=unchanged config hash unchanged cap-add=SYS_PTRACE"
  echo "[libretro] PASS: lane-isolation"
}

run_lane_receipt() {
  [ "$#" -eq 0 ] || usage
  for _f in contract.fields video.fields isolation.fields; do
    [ -f "$LANE_TREE/$_f" ] ||
      fail "the per-case result build/retroarch/$_f is missing; run lane-contract, lane-video and lane-isolation first"
  done

  _runs=$(lane_read_field "$LANE_TREE/contract.fields" runs)
  _audio=$(lane_read_field "$LANE_TREE/contract.fields" audio_frames)
  _target=$(lane_read_field "$LANE_TREE/contract.fields" audio_target)
  _input=$(lane_read_field "$LANE_TREE/contract.fields" input_events)
  _sram=$(lane_read_field "$LANE_TREE/contract.fields" sram_bytes)
  _import=$(lane_read_field "$LANE_TREE/contract.fields" save_import)
  _gen=$(lane_read_field "$LANE_TREE/contract.fields" save_generation)
  _srm_bytes=$(lane_read_field "$LANE_TREE/contract.fields" srm_bytes)
  _module=$(lane_read_field "$LANE_TREE/contract.fields" module_sha256)
  _info=$(lane_read_field "$LANE_TREE/contract.fields" info_sha256)
  _config=$(lane_read_field "$LANE_TREE/contract.fields" config_sha256)
  _exit=$(lane_read_field "$LANE_TREE/contract.fields" exit_status)
  _video=$(lane_read_field "$LANE_TREE/video.fields" result)
  _isolation=$(lane_read_field "$LANE_TREE/isolation.fields" result)
  _strace_cap=$(lane_read_field "$LANE_TREE/isolation.fields" capability)
  _config_after=$(lane_read_field "$LANE_TREE/isolation.fields" config_sha256_after)
  _version=$(sed -n 's/^Version: \([0-9][0-9.]*\).*/\1/p' \
    "$LANE_TREE/download/logs/version.log" 2>/dev/null | sed -n '1p' || true)
  [ -n "$_version" ] || _version=1.22.2

  for _key in _runs _audio _target _input _sram _gen _srm_bytes _module _info _config _exit; do
    eval "_v=\$$_key"
    [ -n "$_v" ] && [ "$_v" != "none" ] ||
      fail "the receipt source $_key is missing from the per-case results"
  done
  [ "$_import" = "ok" ] || fail "the receipt would record save_import=$_import, want ok"
  [ "$_video" = "pass" ] || fail "the video case did not pass"
  [ "$_isolation" = "pass" ] || fail "the isolation case did not pass"
  [ "$_config" = "$_config_after" ] ||
    fail "the config hash differs between the contract and the isolation result"

  _receipt=$BUILD/libretro-retroarch-receipt.json
  (
    umask 077
    printf '%s\n' "{\"format\":\"libretro-retroarch-receipt-v1\",\"platform\":\"linux/x86_64\",\"frontend_version\":\"$_version\",\"artifact_url\":\"$LANE_URL\",\"artifact_bytes\":$LANE_ARTIFACT_BYTES,\"artifact_sha256\":\"$LANE_ARTIFACT_SHA256\",\"appimage_sha256\":\"$LANE_APPIMAGE_SHA256\",\"module_sha256\":\"$_module\",\"info_sha256\":\"$_info\",\"config_sha256\":\"$_config\",\"drivers\":\"video=null,audio=null,input=test\",\"input_route\":\"digital-only\",\"input_gap\":\"analog-not-injectable\",\"runs\":$_runs,\"audio_frames\":$_audio,\"audio_target\":$_target,\"input_events\":$_input,\"sram_bytes\":$_sram,\"save_import\":\"$_import\",\"save_generation\":$_gen,\"roundtrip\":\"pass\",\"srm_bytes\":$_srm_bytes,\"video_screenshot\":\"present\",\"video_driver\":\"gl-llvmpipe\",\"isolation\":\"strace-sys-ptrace\",\"strace_capability\":\"$_strace_cap\",\"exit_status\":$_exit}" \
      > "$_receipt.tmp"
  ) || fail "cannot write the lane receipt"
  chmod 600 "$_receipt.tmp" || fail "the lane receipt could not be secured"
  mv "$_receipt.tmp" "$_receipt" ||
    fail "the lane receipt could not be renamed into place"

  echo "[libretro] receipt: build/libretro-retroarch-receipt.json (0600, libretro-retroarch-receipt-v1)"
  echo "[libretro] receipt keys: counters, sram=$_sram, roundtrip=pass, input_route=digital-only, gap=analog-not-injectable"
  echo "[libretro] PASS: lane-receipt"
}

# ---------------------------------------------------------------------------
# The real-host performance report (Phase 27, plan 27-02, LCMP-02).
#
# Both real hosts run inside one linux/amd64 container so the platform is never
# a confound: the SDL host under dummy video/audio (wall-clock paced), the
# libretro module under RetroArch null drivers (unthrottled, --max-frames=120),
# and the guest-only floor (t64h_tests bench). Each arm runs three times; the
# host assembles medians and the confound record into build/libretro-perf-report.json
# (0600). A missing arm, a failed run or a non-ELF host is a failure, never a
# published cross-platform ratio.
# ---------------------------------------------------------------------------

# perf_require_elf_host: reuse the reviewed Linux ELF SDL host and test binary;
# otherwise run scripts/release/build-linux.sh --build inside the container.
perf_require_elf_host() {
  _host=$BUILD/release/host-build/t64h_sdl
  _tests=$BUILD/release/host-build/t64h_tests
  if [ -f "$_host" ] && [ -f "$_tests" ] &&
    file "$_host" | grep -q 'ELF 64-bit' && file "$_host" | grep -q 'x86-64' &&
    file "$_tests" | grep -q 'ELF 64-bit' && file "$_tests" | grep -q 'x86-64'; then
    return 0
  fi
  echo "[libretro] perf: the Linux ELF SDL host is absent; running the reviewed build"
  _log=$BUILD/libretro-perf-host-build.log
  if ! docker run --rm --platform linux/amd64 -v "$ROOT:/src" \
    -e DEBIAN_FRONTEND=noninteractive ubuntu:24.04 \
    sh -c 'apt-get update -qq && apt-get install -y -qq --no-install-recommends cmake ninja-build gcc libc6-dev file curl ca-certificates xz-utils tar >/dev/null && sh /src/scripts/release/build-linux.sh --build' \
    > "$_log" 2>&1; then
    echo "[libretro] FAIL: the reviewed SDL host build failed (raw log: build/libretro-perf-host-build.log)"
    return 1
  fi
  [ -f "$_host" ] && file "$_host" | grep -q 'ELF 64-bit' &&
    file "$_host" | grep -q 'x86-64' ||
    { echo "[libretro] FAIL: the SDL host is not ELF x86-64 after the reviewed build"; return 1; }
}

lane_write_perf_container() {
  _perf=$1
  cat > "$_perf/container.sh" <<'CONTAINER'
set -eu
TARGET=$1
PERF=/work
RUNS=$PERF/runs.txt
: > "$RUNS"
fail() { printf 'perf-container: %s\n' "$*" >&2; exit 1; }
now_ns() { date +%s%N; }

export DEBIAN_FRONTEND=noninteractive
apt-get update -qq || fail "the container package index is unavailable"
apt-get install -y -qq --no-install-recommends \
  libasound2t64 libjack-jackd2-0 libpulse0 libfreetype6 libfontconfig1 \
  libwayland-egl1 libwayland-client0 libwayland-cursor0 libx11-6 \
  libxxf86vm1 libxinerama1 libxrandr2 libx11-xcb1 libxi6 libxss1 \
  libxkbcommon0 libudev1 libgbm1 libdrm2 libgl1 libegl1 libsdl2-2.0-0 \
  libv4l-0 liblzma5 file binutils gcc > /dev/null ||
  fail "the container cannot install the runtime packages"

export HOME=/tree/userdir
export XDG_CONFIG_HOME=/tree/userdir/.config
export XDG_DATA_HOME=/tree/userdir/.local/share
export XDG_CACHE_HOME=/tree/userdir/.cache
export LD_LIBRARY_PATH=/tree/squashfs-root/usr/lib

gcc --version | head -1 > "$PERF/gcc.txt"
cat /proc/loadavg > "$PERF/load-before.txt"
sha256sum /src/build/release/host-build/t64h_sdl | awk '{print $1}' > "$PERF/sdl-host.sha256"
strings /src/build/release/host-build/t64h_sdl | grep -o 't64-build-v1-[0-9a-f]*' | head -1 > "$PERF/sdl-host.buildid"
sha256sum /tree/cores/tendies64_libretro.so | awk '{print $1}' > "$PERF/module.sha256"
strings /tree/cores/tendies64_libretro.so | grep -o 't64-build-v1-[0-9a-f]*' | head -1 > "$PERF/module.buildid"

for i in 1 2 3; do
  start=$(now_ns)
  SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy \
    /src/build/release/host-build/t64h_sdl \
    --rom /src/build/fixtures/phase12-title-s32k.z64 --scale 1 \
    --ticks "$TARGET" --script "$PERF/sdl-script.json" \
    --receipt "$PERF/sdl-receipt-$i.json" > "$PERF/sdl-$i.out" 2>&1 ||
    fail "the SDL dummy arm $i failed"
  end=$(now_ns)
  frames=$(sed -n 's/.*frames \([0-9][0-9]*\).*/\1/p' "$PERF/sdl-$i.out" | head -1)
  tick=$(sed -n 's/.*"last_tick":\([0-9][0-9]*\).*/\1/p' "$PERF/sdl-receipt-$i.json")
  events=$(sed -n 's/.*"input_events":\([0-9][0-9]*\).*/\1/p' "$PERF/sdl-receipt-$i.json")
  [ -n "$frames" ] && [ -n "$tick" ] && [ -n "$events" ] ||
    fail "the SDL dummy arm $i record is incomplete"
  printf 'RUN sdl %s %s %s %s %s %s\n' "$i" "$((end - start))" "$tick" "$frames" "$events" "$tick" >> "$RUNS"
done

for i in 1 2 3; do
  start=$(now_ns)
  set +e
  /tree/squashfs-root/usr/bin/retroarch \
    --config /tree/config/retroarch-base.cfg \
    --appendconfig "$PERF/perf-append.cfg" \
    -L /tree/cores/tendies64_libretro.so \
    /src/build/fixtures/phase12-title-s32k.z64 \
    --max-frames=120 --verbose --log-file "$PERF/lane-$i.log" \
    > "$PERF/lane-$i.stdout" 2>&1
  status=$?
  set -e
  end=$(now_ns)
  [ "$status" -eq 0 ] || fail "the RetroArch null arm $i exited $status"
  summary=$(grep -E '\[libretro\] summary ' "$PERF/lane-$i.log" | tail -1 || true)
  [ -n "$summary" ] || fail "the RetroArch null arm $i has no summary line"
  runs=$(printf '%s\n' "$summary" | sed -n 's/.* runs=\([0-9][0-9]*\).*/\1/p')
  events=$(printf '%s\n' "$summary" | sed -n 's/.* input_events=\([0-9][0-9]*\).*/\1/p')
  [ -n "$runs" ] && [ -n "$events" ] ||
    fail "the RetroArch null arm $i summary is incomplete"
  tick=$(( (runs * 746484375000 + 715908) / 715909 ))
  printf 'RUN retroarch %s %s %s %s %s %s\n' "$i" "$((end - start))" "$tick" "$runs" "$events" "$tick" >> "$RUNS"
done

for i in 1 2 3; do
  start=$(now_ns)
  /src/build/release/host-build/t64h_tests --case bench \
    --rom /src/build/fixtures/phase12-title-s32k.z64 --ticks "$TARGET" \
    > "$PERF/floor-$i.out" 2>&1 || fail "the guest-only floor $i failed"
  end=$(now_ns)
  tick=$(sed -n 's/.* ticks=\([0-9][0-9]*\).*/\1/p' "$PERF/floor-$i.out" | head -1)
  video=$(sed -n 's/.* video=\([0-9][0-9]*\).*/\1/p' "$PERF/floor-$i.out" | head -1)
  [ -n "$tick" ] && [ -n "$video" ] ||
    fail "the guest-only floor $i record is incomplete"
  printf 'RUN floor %s %s %s %s 0 %s\n' "$i" "$((end - start))" "$tick" "$video" "$tick" >> "$RUNS"
done

cat /proc/loadavg > "$PERF/load-after.txt"
CONTAINER
}

lane_write_perf_report_py() {
  _perf=$1
  cat > "$_perf/report.py" <<'PY'
import json
import pathlib
import statistics
import sys

perf = pathlib.Path(sys.argv[1])


def field(name):
    path = perf / name
    if not path.exists():
        return ""
    return path.read_text().strip()


runs = {}
for line in (perf / "runs.txt").read_text().splitlines():
    parts = line.split()
    if len(parts) != 8 or parts[0] != "RUN":
        continue
    _, arm, _index, wall_ns, ticks, video, events, final_tick = parts
    runs.setdefault(arm, []).append(
        {
            "wall_s": int(wall_ns) / 1e9,
            "ticks": int(ticks),
            "video": int(video),
            "events": int(events),
            "final_tick": int(final_tick),
        }
    )

if sorted(runs) != ["floor", "retroarch", "sdl"]:
    raise SystemExit("perf-report: a required arm is missing")
for arm, records in runs.items():
    if len(records) != 3:
        raise SystemExit("perf-report: arm %s has %d runs, want 3" % (arm, len(records)))
    for record in records:
        if record["wall_s"] <= 0.0:
            raise SystemExit("perf-report: arm %s has a non-positive wall time" % arm)


def median(values):
    return statistics.median(values)


def common(key, records):
    values = {record[key] for record in records}
    return next(iter(values)) if len(values) == 1 else None


def median_rate(records, key):
    return median([record[key] / record["wall_s"] for record in records])


arms = {}
for key, name, throttle, fixed_runs in (
    ("sdl", "sdl-pump-dummy", "wall-clock paced (SDL dummy video/audio)", 120),
    ("retroarch", "libretro-retroarch-null", "frontend null drivers, unthrottled (--max-frames=120)", None),
    ("floor", "guest-only-floor", "no frontend (t64h_tests bench)", None),
):
    records = runs[key]
    events = common("events", records)
    runs_value = fixed_runs
    if runs_value is None and key == "retroarch":
        runs_value = common("video", records)
    if runs_value is None:
        runs_value = "not reported"
    arms[key] = {
        "arm": name,
        "throttle": throttle,
        "runs": runs_value,
        "wall_s": round(median([record["wall_s"] for record in records]), 6),
        "guest_ticks": int(median([record["ticks"] for record in records])),
        "guest_ticks_per_s": round(median_rate(records, "ticks"), 2),
        "video_packets": common("video", records),
        "guest_vi_frames_per_s": round(median_rate(records, "video"), 2),
        "first_packet_s": "not reported",
        "capture_tick_s": round(median([record["wall_s"] for record in records]), 6),
        "input_events": events if events is not None else "not reported",
        "final_tick": int(median([record["final_tick"] for record in records])),
    }

report = {
    "format": "libretro-perf-report-v1",
    "platform": "linux/x86_64",
    "container_image": "ubuntu:24.04",
    "gcc_version": field("gcc.txt"),
    "module_sha256": field("module.sha256"),
    "module_build_id": field("module.buildid"),
    "sdl_host_sha256": field("sdl-host.sha256"),
    "sdl_host_build_id": field("sdl-host.buildid"),
    "build_ids_match": field("module.buildid") == field("sdl-host.buildid"),
    "observer": "off",
    "scaling": "none",
    "audio": "null",
    "frame_bound": 120,
    "load_before": field("load-before.txt"),
    "load_after": field("load-after.txt"),
    "fixture": "authored-title-fixture",
    "field_rate_note": "retroarch video_packets is the run/field count, bounded by one frame per call; dupe/drop not counted",
    "frame_note": "configured frame_bound=120; RetroArch --max-frames=120 observed 121 module runs (one extra field), recorded not smoothed",
    "input_note": "the SDL and floor host counters observe live pad events only; the scripted press/release reach the guest but are not counted, so input_events is 0 there",
    "arms": arms,
}
sys.stdout.write(json.dumps(report, separators=(",", ":")) + "\n")
PY
}

run_perf_report() {
  [ "$#" -eq 0 ] || usage
  lane_require_docker
  lane_require_tree
  lane_stage_module
  perf_require_elf_host || return 1

  _perf=$BUILD/libretro-perf
  rm -rf "$_perf"
  mkdir -p "$_perf" || fail "cannot create build/libretro-perf"

  _target=$(( (120 * 746484375000 + 715908) / 715909 ))
  _press=$(( (20 * 746484375000 + 715908) / 715909 ))
  _release=$(( (40 * 746484375000 + 715908) / 715909 ))
  (
    umask 077
    printf '%s\n' "{\"events\":[{\"buttons\":32768,\"port\":0,\"tick\":\"$_press\",\"x\":0,\"y\":0},{\"buttons\":0,\"port\":0,\"tick\":\"$_release\",\"x\":0,\"y\":0}],\"schema\":\"t64.input\",\"schema_version\":1}" \
      > "$_perf/sdl-script.json"
    printf '%s\n' 'input_player1_b = "z"' \
      'test_input_file_general = "/tree/config/test-input.json"' \
      'fastforward_ratio = "0.0"' > "$_perf/perf-append.cfg"
  ) || fail "cannot write the perf-report inputs"

  lane_write_perf_container "$_perf"
  lane_write_perf_report_py "$_perf"

  if ! docker run --rm --platform linux/amd64 \
    -v "$ROOT:/src:ro" -v "$LANE_TREE:/tree" -v "$_perf:/work" \
    ubuntu:24.04 sh /work/container.sh "$_target" \
    > "$_perf/docker.log" 2>&1; then
    echo "[libretro] FAIL: the perf-report container failed (raw log: build/libretro-perf/docker.log)"
    return 1
  fi

  _out=$BUILD/libretro-perf-report.json
  if ! ( umask 077; python3 -I -B "$_perf/report.py" "$_perf" > "$_out.tmp" ); then
    echo "[libretro] FAIL: the perf-report JSON could not be assembled"
    return 1
  fi
  for _key in format platform container_image gcc_version module_sha256 \
    module_build_id sdl_host_sha256 sdl_host_build_id build_ids_match observer \
    scaling audio frame_bound load_before load_after arms field_rate_note \
    frame_note input_note; do
    grep -q "\"$_key\"" "$_out.tmp" ||
      { echo "[libretro] FAIL: the perf report is missing the $_key key"; return 1; }
  done
  for _key in arm throttle runs wall_s guest_ticks guest_ticks_per_s video_packets \
    guest_vi_frames_per_s first_packet_s capture_tick_s input_events final_tick; do
    grep -q "\"$_key\"" "$_out.tmp" ||
      { echo "[libretro] FAIL: the perf report is missing the $_key arm key"; return 1; }
  done
  if grep -Eiq '(^|[^a-z])(nan|inf)([^a-z]|$)' "$_out.tmp"; then
    echo "[libretro] FAIL: the perf report carries nan or inf"
    return 1
  fi
  [ "$(wc -l < "$_out.tmp" | tr -d ' ')" = "1" ] ||
    { echo "[libretro] FAIL: the perf report is not one line"; return 1; }
  chmod 600 "$_out.tmp" || { echo "[libretro] FAIL: cannot secure the perf report"; return 1; }
  mv "$_out.tmp" "$_out" ||
    { echo "[libretro] FAIL: cannot rename the perf report into place"; return 1; }

  echo "[libretro] perf-report: arms=sdl,retroarch,floor repeats=3 platform=linux/x86_64"
  echo "[libretro] perf-report: confounds observer=off scaling=none audio=null frame_bound=120"
  echo "[libretro] PASS: perf-report"
}

# ---------------------------------------------------------------------------
# The developer-preview package (Phase 27, plan 27-03, LPKG-01).
#
# The package is assembled only from the container-built Linux ELF module
# `run exports` produced, and refuses unless the module SHA-256 and the .info
# SHA-256 equal the values in the lane receipt. The durable clean LSan result is
# required before packaging because `run exports` resets the receipt's lsan field
# to pending. GNU tar in the linux/amd64 container packs twice with sorted,
# zero-mtime flags; the two digests must match. "Rebuild-verified" is the wording;
# no bit-identical double build is claimed.
# ---------------------------------------------------------------------------

PACKAGE_TAG_PREFIX=v1.7.0-preview.

run_package() {
  [ "$#" -eq 0 ] || usage
  lane_require_docker

  # The tag is the tracked display version; the package name uses it verbatim.
  _tag=$(info_value display_version)
  case $_tag in
    "$PACKAGE_TAG_PREFIX"*) _n=${_tag#"$PACKAGE_TAG_PREFIX"} ;;
    *) fail "the .info display_version '$_tag' is not a ${PACKAGE_TAG_PREFIX}N tag" ;;
  esac
  case $_n in
    '' | *[!0-9]*) fail "the preview number '$_n' is not a positive integer" ;;
  esac
  [ "$_n" -ge 1 ] || fail "the preview number '$_n' is not a positive integer"
  _name=tendies64-libretro-linux-x86_64-$_tag.tar.gz

  # Build the exact tested module and its receipt, then the durable sanitizer.
  run_exports || fail "run exports did not produce the Linux ELF module"
  run_lifecycle_lsan || fail "the sanitizer lane did not pass"
  _lsan=$BUILD/libretro-lsan.json
  [ -f "$_lsan" ] || fail "the sanitizer result build/libretro-lsan.json is missing"
  grep -q '"result":"clean"' "$_lsan" ||
    fail "the sanitizer result is not clean; packaging requires a clean LSan run"

  _receipt=$BUILD/libretro-receipt.json
  [ -f "$_receipt" ] || fail "the lane receipt is missing"
  _module_sha=$(python3 -I -B -c 'import json,sys; print(json.load(open(sys.argv[1],encoding="utf-8"))["module_sha256"])' "$_receipt") ||
    fail "cannot read module_sha256 from the receipt"
  _info_sha=$(python3 -I -B -c 'import json,sys; print(json.load(open(sys.argv[1],encoding="utf-8")).get("info_sha256",""))' "$_receipt") ||
    fail "cannot read info_sha256 from the receipt"
  [ -n "$_module_sha" ] || fail "the receipt carries no module_sha256"
  [ -n "$_info_sha" ] || fail "the receipt carries no info_sha256"

  _module=$BUILD/libretro-linux/module/tendies64_libretro.so
  [ -f "$_module" ] ||
    fail "the Linux ELF module is missing: build/libretro-linux/module/tendies64_libretro.so"
  _module_host_sha=$(sha256_file "$_module")
  [ "$_module_host_sha" = "$_module_sha" ] ||
    fail "the module SHA-256 does not equal the receipt module_sha256"
  _info_host_sha=$(sha256_file "$INFO")
  [ "$_info_host_sha" = "$_info_sha" ] ||
    fail "the .info SHA-256 does not equal the receipt info_sha256"

  _pkg=$BUILD/libretro-package
  mkdir -p "$_pkg" || die "cannot create the package directory"
  cat > "$_pkg/container.sh" <<'CONTAINER'
set -eu
DIST=/build/libretro-package/dist
STAGE=/build/libretro-package/stage
MODULE=/build/libretro-linux/module/tendies64_libretro.so
INFO=/src/libretro/tendies64_libretro.info
TAG=$1
NAME=$2
EXPECTED_MODULE_SHA=$3
EXPECTED_INFO_SHA=$4

fail() { printf 'package-container: %s\n' "$*" >&2; exit 1; }

[ -f "$MODULE" ] || fail "the Linux ELF module is missing"
[ -f "$INFO" ] || fail "the .info is missing"
actual_module=$(sha256sum "$MODULE" | awk '{print $1}')
[ "$actual_module" = "$EXPECTED_MODULE_SHA" ] || fail "the module SHA-256 differs from the receipt"
actual_info=$(sha256sum "$INFO" | awk '{print $1}')
[ "$actual_info" = "$EXPECTED_INFO_SHA" ] || fail "the .info SHA-256 differs from the receipt"

rm -rf "$STAGE" "$DIST"
mkdir -p "$STAGE/LICENSES" "$DIST"

cp "$MODULE" "$STAGE/tendies64_libretro.so"
cp "$INFO" "$STAGE/tendies64_libretro.info"
cp /src/LICENSE "$STAGE/LICENSE"
cp /src/LICENSES/MIT.txt "$STAGE/LICENSES/MIT.txt"
cp /src/release/tendies64-libretro/README.md "$STAGE/README.md"
cp /src/release/tendies64-libretro/NOTICE "$STAGE/NOTICE"

cd "$STAGE"
: > SHA256SUMS
for f in LICENSE LICENSES/MIT.txt NOTICE README.md tendies64_libretro.info tendies64_libretro.so; do
  sha256sum "$f" >> SHA256SUMS
done
sha256sum -c SHA256SUMS > /dev/null || fail "the internal SHA256SUMS does not verify"

FILES="LICENSE LICENSES NOTICE README.md SHA256SUMS tendies64_libretro.info tendies64_libretro.so"
tmp1=$DIST/.$NAME.1
tmp2=$DIST/.$NAME.2
rm -f "$tmp1" "$tmp2"
tar --sort=name --format=gnu --mtime='UTC 1970-01-01' --owner=0 --group=0 --numeric-owner \
  -C "$STAGE" -cf - $FILES | gzip -n -9 > "$tmp1"
tar --sort=name --format=gnu --mtime='UTC 1970-01-01' --owner=0 --group=0 --numeric-owner \
  -C "$STAGE" -cf - $FILES | gzip -n -9 > "$tmp2"
[ "$(sha256sum "$tmp1" | awk '{print $1}')" = "$(sha256sum "$tmp2" | awk '{print $1}')" ] ||
  fail "two packaging runs produced different tarballs"
mv "$tmp1" "$DIST/$NAME"
rm -f "$tmp2"
( cd "$DIST" && sha256sum "$NAME" > SHA256SUMS )
CONTAINER

  if ! docker run --rm --platform linux/amd64 \
    -v "$ROOT:/src:ro" -v "$BUILD:/build" \
    ubuntu:24.04 sh /build/libretro-package/container.sh \
    "$_tag" "$_name" "$_module_sha" "$_info_sha" > "$_pkg/container.log" 2>&1; then
    echo "[libretro] FAIL: the package container failed (raw log: build/libretro-package/container.log)"
    return 1
  fi

  _dist=$_pkg/dist
  [ -f "$_dist/$_name" ] || fail "the package tarball was not produced"
  [ -f "$_dist/SHA256SUMS" ] || fail "the external SHA256SUMS was not produced"
  _artifact_sha=$(sha256_file "$_dist/$_name")
  _size=$(wc -c < "$_dist/$_name" | tr -d ' ')
  grep -q "$_artifact_sha" "$_dist/SHA256SUMS" ||
    fail "the external SHA256SUMS does not carry the tarball digest"
  [ "$(wc -l < "$_dist/SHA256SUMS" | tr -d ' ')" = "1" ] ||
    fail "the external SHA256SUMS must name exactly one tarball"

  echo "[libretro] package: $_name size=$_size"
  echo "[libretro] package: artifact_sha256=$_artifact_sha module_sha256=$_module_sha info_sha256=$_info_sha"
  echo "[libretro] package: rebuild-verified (two packaging runs identical; no bit-identical double build claimed)"
  echo "[libretro] PASS: package"
}

# ---------------------------------------------------------------------------
# The package pre-publish checks and the written package record (Phase 27,
# plan 27-03, LPKG-01). Provenance, staging rights, tree PII, claims and the gate
# must all pass; the no-clone audit is one mechanical record; the ELF/GLIBC and
# .info identities are re-read rather than retyped. The evidence doc is written
# from those recorded values and says rebuild-verified, never reproducible.
# ---------------------------------------------------------------------------

run_package_checks() {
  [ "$#" -eq 0 ] || usage
  cd "$ROOT" || die "cannot enter the repository root"

  _pkg=$BUILD/libretro-package
  _stage=$_pkg/stage
  _dist=$_pkg/dist
  _tag=$(info_value display_version)
  _name=tendies64-libretro-linux-x86_64-$_tag.tar.gz
  [ -f "$_dist/$_name" ] || fail "the package is missing; run package first"
  [ -d "$_stage" ] || fail "the package stage is missing; run package first"
  _receipt=$BUILD/libretro-receipt.json
  [ -f "$_receipt" ] || fail "the lane receipt is missing; run package first"

  # The compiled Linux module is binary by construction, so the scanner's
  # non-text classes (R-NUL-HEAD, R-INVALID-UTF8) always fire on an ELF. Use the
  # scanner's own digest-bound allowlist for this exact artifact only (path and
  # SHA-256); any other staged byte still fails closed, and the digest is the
  # receipt's module_sha256, so a substituted module is not waived.
  _module_sha=$(python3 -I -B -c 'import json,sys; print(json.load(open(sys.argv[1],encoding="utf-8")).get("module_sha256",""))' "$_receipt") ||
    fail "cannot read module_sha256 from the receipt"
  [ -n "$_module_sha" ] || fail "the receipt carries no module_sha256"
  _stage_module_sha=$(sha256_file "$_stage/tendies64_libretro.so")
  [ "$_stage_module_sha" = "$_module_sha" ] ||
    fail "the staged module SHA-256 does not equal the receipt module_sha256"
  _allow=$_pkg/stage-allow.tsv
  (
    umask 077
    printf '%s\t%s\t%s\n' tendies64_libretro.so "$_module_sha" \
      "the compiled Linux module bound to the lane receipt module_sha256" > "$_allow"
  ) || fail "cannot write the staging allowlist"

  sh scripts/check-provenance.sh ||
    fail "the provenance check reported a finding"
  sh scripts/rights-scan.sh --staging "$_stage" --allow "$_allow" ||
    fail "the staging rights scan reported a finding"
  sh scripts/pii-scan.sh --tree ||
    fail "the tree PII scan reported a finding"
  sh scripts/check-claims.sh ||
    fail "the claims gate reported a finding"
  sh scripts/gate.sh ||
    fail "the gate did not pass"

  # No-clone audit: exactly one gitlink (.planning), no third_party/ path, and
  # RetroArch is a verified download recorded by the lane constant.
  _gitlinks=$(git ls-files -s | awk '$1=="160000"{n++} END{print n+0}')
  [ "$_gitlinks" = "1" ] ||
    fail "the no-clone audit expects exactly one gitlink (.planning), found $_gitlinks"
  [ -z "$(git ls-files -- third_party)" ] ||
    fail "a third_party/ path is tracked"
  grep -q '^LANE_ARTIFACT_SHA256=[0-9a-f][0-9a-f]*$' scripts/check-libretro.sh ||
    fail "the pinned RetroArch SHA-256 constant is absent"
  if [ -f "$BUILD/retroarch/download/artifact-record.txt" ]; then
    grep -q "^sha256=$LANE_ARTIFACT_SHA256$" \
      "$BUILD/retroarch/download/artifact-record.txt" ||
      fail "the RetroArch download record does not match the pinned SHA-256"
  fi

  _receipt_value() {
    python3 -I -B -c 'import json,sys; print(json.load(open(sys.argv[1],encoding="utf-8")).get(sys.argv[2],""))' \
      "$_receipt" "$1"
  }
  _module_sha=$(_receipt_value module_sha256) || fail "cannot read module_sha256"
  _info_sha=$(_receipt_value info_sha256) || fail "cannot read info_sha256"
  _image_digest=$(_receipt_value container_image_digest) || fail "cannot read container_image_digest"
  _gcc=$(_receipt_value gcc_version) || fail "cannot read gcc_version"
  _glibc=$(_receipt_value glibc_max) || fail "cannot read glibc_max"
  _revision=$(_receipt_value source_revision) || fail "cannot read source_revision"
  [ -n "$_module_sha" ] && [ -n "$_info_sha" ] && [ -n "$_image_digest" ] &&
    [ -n "$_gcc" ] && [ -n "$_glibc" ] ||
    fail "the receipt is missing a package identity key"

  # GLIBC ceiling: the numeric part is at most 2.39.
  _glibc_num=${_glibc#GLIBC_}
  awk -v a="$_glibc_num" 'BEGIN{ exit !(a != "" && a + 0 <= 2.39) }' ||
    fail "the maximum GLIBC version $_glibc exceeds 2.39"

  # The module and .info basenames share the Tendies64 base name, the display
  # version equals the package tag, and the extension list is unchanged.
  [ "$(basename "$BUILD/libretro-linux/module/tendies64_libretro.so")" = "tendies64_libretro.so" ] ||
    fail "the module basename is not tendies64_libretro.so"
  [ "$(basename "$_stage/tendies64_libretro.info")" = "tendies64_libretro.info" ] ||
    fail "the .info basename is not tendies64_libretro.info"
  case $_name in
    tendies64-libretro-linux-x86_64-*.tar.gz) ;;
    *) fail "the package basename does not share the Tendies64 base name" ;;
  esac
  [ "$(info_value display_version)" = "$_tag" ] ||
    fail "the .info display_version does not equal the package tag"
  [ "$(info_value supported_extensions)" = "z64|n64|v64" ] ||
    fail "the .info extension list changed"

  _artifact_sha=$(sha256_file "$_dist/$_name")
  _size=$(wc -c < "$_dist/$_name" | tr -d ' ')
  _san_id=$(python3 -I -B -c 'import json,sys; print(json.load(open(sys.argv[1],encoding="utf-8")).get("sanitizer_build_id",""))' "$BUILD/libretro-lsan.json" 2>/dev/null || true)
  [ -n "$_san_id" ] || _san_id=not-reported

  _doc=$ROOT/docs/evidence/phase27-package.md
  (
    umask 022
    cat > "$_doc" <<EOF
# Phase 27 — Libretro developer-preview package evidence

**Date:** 2026-12-16
**Scope:** the exact Linux x86_64 developer-preview Libretro package. Developer preview / host
adapter over the deterministic Tendies64 machine.

## Package identity

- Package: \`$_name\`
- Size: $_size bytes
- Artifact SHA-256: \`$_artifact_sha\`
- Source revision: \`$_revision\`

## Contents

- \`tendies64_libretro.so\`
- \`tendies64_libretro.info\`
- \`LICENSE\`
- \`NOTICE\`
- \`LICENSES/MIT.txt\`
- \`README.md\`
- internal \`SHA256SUMS\` covering every staged file
- an external tarball \`SHA256SUMS\` beside the tarball

## Hash binding

- Module SHA-256: \`$_module_sha\` (equals the lane receipt \`module_sha256\`)
- .info SHA-256: \`$_info_sha\` (equals the lane receipt \`info_sha256\`)

## Sanitizer precondition

- \`build/libretro-lsan.json\`: result \`clean\`, produced after \`run exports\` because that run
  resets the receipt \`lsan\` field to \`pending\`.
- Sanitizer build id: \`$_san_id\` (separate from the release build id by design).

## Privacy and provenance checks

- \`check-provenance.sh\`: pass
- \`rights-scan.sh --staging\`: pass (the compiled ELF module's non-text classes are waived only
  by a generated allow row bound to its exact path and SHA-256; every other staged byte is
  scanned and fails closed)
- \`pii-scan.sh --tree\`: pass
- \`check-claims.sh\`: pass
- \`gate\`: pass

## No-clone audit

- Gitlink count: 1 (\`.planning\`)
- Tracked \`third_party/\` paths: 0
- RetroArch: a verified download recorded by the pinned lane SHA-256
  \`$LANE_ARTIFACT_SHA256\`; no third-party repository is cloned.

## ELF and GLIBC ceiling

- Module: \`tendies64_libretro.so\` (ELF 64-bit x86-64 shared object)
- Container image: \`ubuntu:24.04\` (\`$_image_digest\`)
- gcc: \`$_gcc\`
- Maximum GLIBC symbol version: \`$_glibc\` (at most \`GLIBC_2.39\`)
- The bundled \`libretro/libretro.h\` is the vendored MIT header recorded in
  \`provenance/copies.json\` (notice in \`NOTICE\`, text in \`LICENSES/MIT.txt\`).

## Wording

The package is **rebuild-verified, not reproducible**: two packaging runs with sorted, zero-mtime
GNU tar flags produced the same tarball digest, but no bit-identical double build is claimed.
Developer preview / host adapter over the deterministic machine; no compatibility, accuracy,
performance or support claim; save states unsupported; Deck owner-attested.
EOF
  ) || fail "cannot write docs/evidence/phase27-package.md"

  echo "[libretro] package-checks: provenance, staging-rights, PII, claims and gate pass"
  echo "[libretro] no-clone: gitlinks=1 third_party=0 retroarch=verified-download"
  echo "[libretro] elfinfo: module=tendies64_libretro.so glibc_max=$_glibc (<=2.39) tag=$_tag"
  echo "[libretro] evidence: docs/evidence/phase27-package.md"
  echo "[libretro] PASS: package-checks"
}

# ---------------------------------------------------------------------------
# The Deck handoff (Phase 27, plan 27-04, LDECK-01). ES-DE has no command-level
# merge: a same-name custom system replaces the whole block, so the installed
# n64 system is overridden with the full block (every bundled command re-listed
# with its label) and the Tendies64 command appended last. The transform reads
# the module basename from the packaged Linux module, requires a label on every
# source command, preserves every label and the extension list, and validates
# the result locally with xmllint and python3 -I. It runs no container and no
# network; the physical Deck run stays the owner's stop.
# ---------------------------------------------------------------------------

# The two corepaths the installed frontend searches. The literal $HOME form is
# what the install doc records; the expanded form is what an owner passes.
DECK_COREPATH_FLATPAK='$HOME/.var/app/org.libretro.RetroArch/config/retroarch/cores'
DECK_COREPATH_APPIMAGE='$HOME/.config/retroarch/cores'

run_deck_handoff() {
  _systems=''
  _module=$BUILD/libretro-linux/module/tendies64_libretro.so
  _output=$BUILD/deck-handoff
  _corepath=''
  while [ "$#" -gt 0 ]; do
    case $1 in
      --systems)
        shift
        [ "$#" -gt 0 ] || usage
        _systems=$1
        ;;
      --module)
        shift
        [ "$#" -gt 0 ] || usage
        _module=$1
        ;;
      --output)
        shift
        [ "$#" -gt 0 ] || usage
        _output=$1
        ;;
      --corepath)
        shift
        [ "$#" -gt 0 ] || usage
        _corepath=$1
        ;;
      *) usage ;;
    esac
    shift
  done

  command -v python3 >/dev/null 2>&1 || die "python3 not found"
  command -v xmllint >/dev/null 2>&1 || die "xmllint not found"
  [ -n "${HOME:-}" ] || die "HOME is not set"

  _receipt=$BUILD/libretro-receipt.json
  [ -f "$_receipt" ] ||
    fail "the lane receipt is missing: build/libretro-receipt.json (run package or exports first)"
  [ -f "$_module" ] ||
    fail "the packaged Linux module is missing: build/libretro-linux/module/tendies64_libretro.so (run package or exports first)"
  _module_base=$(basename "$_module")
  [ "$_module_base" = "tendies64_libretro.so" ] ||
    fail "the module basename $_module_base is not tendies64_libretro.so"
  _module_sha=$(sha256_file "$_module")

  _glibc=$(python3 -I -B -c \
    'import json,sys; print(json.load(open(sys.argv[1],encoding="utf-8")).get("glibc_max",""))' \
    "$_receipt") || fail "cannot read glibc_max from the lane receipt"
  [ -n "$_glibc" ] || fail "the lane receipt carries no glibc_max"
  _glibc_num=${_glibc#GLIBC_}
  awk -v a="$_glibc_num" 'BEGIN{ exit !(a != "" && a + 0 <= 2.39) }' ||
    fail "the maximum GLIBC version $_glibc exceeds 2.39"

  case $_corepath in
    '')
      _corepath_recorded="$DECK_COREPATH_FLATPAK|$DECK_COREPATH_APPIMAGE"
      ;;
    "$HOME/.var/app/org.libretro.RetroArch/config/retroarch/cores")
      _corepath_recorded=$DECK_COREPATH_FLATPAK
      ;;
    "$HOME/.config/retroarch/cores")
      _corepath_recorded=$DECK_COREPATH_APPIMAGE
      ;;
    *)
      fail "the corepath $_corepath is not one of the two searched paths (Flatpak or AppImage)"
      ;;
  esac

  mkdir -p "$_output" || die "cannot create the deck-handoff output directory"

  if [ -n "$_systems" ]; then
    _src=$_systems
    [ -f "$_src" ] || fail "the supplied ES-DE systems file does not exist: $_systems"
  else
    _src=$_output/source-es_systems.xml
    (
      umask 077
      cat > "$_src" <<'EOF'
<?xml version="1.0"?>
<systemList>
  <system>
    <name>n64</name>
    <fullname>Nintendo 64</fullname>
    <path>%ROMPATH%/n64</path>
    <extension>.z64 .Z64 .n64 .N64 .v64 .V64</extension>
    <command label="Emulator 1">retroarch -L emulator1_libretro.so %ROM%</command>
    <command label="Emulator 2">retroarch -L emulator2_libretro.so %ROM%</command>
    <command label="Emulator 3">retroarch -L emulator3_libretro.so %ROM%</command>
    <command label="Emulator 4">retroarch -L emulator4_libretro.so %ROM%</command>
    <command label="Emulator 5">retroarch -L emulator5_libretro.so %ROM%</command>
    <command label="Emulator 6">retroarch -L emulator6_libretro.so %ROM%</command>
    <command label="Emulator 7">retroarch -L emulator7_libretro.so %ROM%</command>
    <command label="Emulator 8">retroarch -L emulator8_libretro.so %ROM%</command>
    <command label="Emulator 9">retroarch -L emulator9_libretro.so %ROM%</command>
    <command label="Emulator 10">retroarch -L emulator10_libretro.so %ROM%</command>
    <platform>n64</platform>
    <theme>n64</theme>
  </system>
</systemList>
EOF
    ) || fail "cannot write the synthetic ES-DE source"
  fi

  _out=$_output/es_systems.xml
  if ! python3 -I -B - "$_src" "$_out" "$_module_base" <<'PY'
import sys
import xml.etree.ElementTree as ET

src_path, out_path, module_basename = sys.argv[1:4]


def die(message):
    print("deck-handoff: " + message, file=sys.stderr)
    raise SystemExit(1)


try:
    src_root = ET.parse(src_path).getroot()
except ET.ParseError as exc:
    die("cannot parse the source ES-DE XML: %s" % exc)

if src_root.tag != "systemList":
    die("the source root is %s, want systemList" % src_root.tag)

systems = [s for s in src_root.findall("system")
           if (s.findtext("name") or "").strip() == "n64"]
if len(systems) != 1:
    die("the source must hold exactly one n64 system, found %d" % len(systems))
system = systems[0]

commands = system.findall("command")
if not commands:
    die("the source n64 system has no commands")
for command in commands:
    if not (command.get("label") or "").strip():
        die("a source n64 command has no label; label every command before the override")
if not (system.findtext("extension") or "").strip():
    die("the source n64 system has no extension list")

tendies = ET.SubElement(system, "command", {"label": "Tendies64"})
tendies.text = "%EMULATOR_RETROARCH% -L %CORE_RETROARCH%/" + module_basename + " %ROM%"

out_root = ET.Element("systemList")
out_root.append(system)
ET.ElementTree(out_root).write(out_path, encoding="utf-8", xml_declaration=True)
PY
  then
    fail "the n64 override transform failed"
  fi
  xmllint --noout "$_out" ||
    fail "xmllint rejected the transformed es_systems.xml"

  _json=$_output/deck-handoff.json
  _json_tmp=$_output/.deck-handoff.json.tmp
  if ! python3 -I -B - \
    "$_src" "$_out" "$_module_base" "$_glibc" "$_corepath_recorded" "$_json_tmp" <<'PY'
import json
import sys
import xml.etree.ElementTree as ET

(src_path, out_path, module_basename, glibc_max, corepath_checked,
 json_path) = sys.argv[1:7]


def die(message):
    print("deck-handoff: " + message, file=sys.stderr)
    raise SystemExit(1)


def system_named(root, name, where):
    systems = [s for s in root.findall("system")
               if (s.findtext("name") or "").strip() == name]
    if len(systems) != 1:
        die("%s must hold exactly one %s system, found %d"
            % (where, name, len(systems)))
    return systems[0]


def command_labels(system, where):
    labels = []
    for command in system.findall("command"):
        label = (command.get("label") or "").strip()
        if not label:
            die("%s has a command without a label" % where)
        labels.append(label)
    if not labels:
        die("%s has no commands" % where)
    return labels


try:
    src_root = ET.parse(src_path).getroot()
    out_root = ET.parse(out_path).getroot()
except ET.ParseError as exc:
    die("cannot parse the ES-DE XML: %s" % exc)

src_system = system_named(src_root, "n64", "the source file")
out_system = system_named(out_root, "n64", "the output file")
src_labels = command_labels(src_system, "the source n64 system")
out_labels = command_labels(out_system, "the output n64 system")

if out_labels.count("Tendies64") != 1:
    die("the output must hold exactly one Tendies64 command")
if out_labels[-1] != "Tendies64":
    die("the Tendies64 command is not the last command in the output")
if out_labels[:-1] != src_labels:
    die("the output does not preserve every source command label in order")

extension = (src_system.findtext("extension") or "").strip()
if not extension:
    die("the source n64 system has no extension list")
if (out_system.findtext("extension") or "").strip() != extension:
    die("the extension list changed across the override")

command_text = (out_system.findall("command")[-1].text or "").strip()
for token in ("%EMULATOR_RETROARCH%", "%CORE_RETROARCH%/" + module_basename,
              "%ROM%"):
    if token not in command_text:
        die("the Tendies64 command is missing %s" % token)

doc = {
    "source_system_count": len(src_root.findall("system")),
    "source_command_count": len(src_labels),
    "output_system_count": len(out_root.findall("system")),
    "output_command_count": len(out_labels),
    "extension_list": extension,
    "core_basename": module_basename,
    "corepath_checked": corepath_checked,
    "glibc_max": glibc_max,
}
with open(json_path, "w", encoding="utf-8") as handle:
    handle.write(json.dumps(doc, separators=(",", ":")))
PY
  then
    fail "the deck-handoff assertion failed"
  fi
  chmod 600 "$_json_tmp" || fail "cannot secure the deck-handoff record"
  mv "$_json_tmp" "$_json" ||
    fail "cannot rename the deck-handoff record into place"

  _counts=$(python3 -I -B -c \
    'import json,sys; d=json.load(open(sys.argv[1],encoding="utf-8")); print(str(d["source_command_count"])+" "+str(d["output_command_count"]))' \
    "$_json") || fail "cannot read the deck-handoff record"

  echo "[libretro] deck-handoff: source=$_src"
  echo "[libretro] deck-handoff: commands $_counts (Tendies64 appended last)"
  echo "[libretro] deck-handoff: module=$_module_base sha256=$_module_sha glibc_max=$_glibc (<=2.39)"
  echo "[libretro] deck-handoff: corepaths=$_corepath_recorded"
  echo "[libretro] PASS: deck-handoff"
}

# ---------------------------------------------------------------------------
# The Deck receipt (Phase 27, plan 27-04, LDECK-01). Validates locally that the
# install doc carries the full n64 override, both searched corepaths, the exact
# Xbox mapping and the frontend-owned quit chord, and that the owner-attested
# template carries every fixed field, the not-reported rule and the open
# title/gameplay rule. An owner-supplied filled receipt is checked when passed
# with --receipt PATH. No container and no network; no Deck result is inferred.
# ---------------------------------------------------------------------------

run_deck_receipt() {
  _receipt=''
  while [ "$#" -gt 0 ]; do
    case $1 in
      --receipt)
        shift
        [ "$#" -gt 0 ] || usage
        _receipt=$1
        ;;
      *) usage ;;
    esac
    shift
  done

  command -v python3 >/dev/null 2>&1 || die "python3 not found"
  _doc=$ROOT/docs/install/steam-deck.md
  _template=$ROOT/docs/evidence/phase27-deck-handoff.md
  [ -f "$_doc" ] || fail "the install doc is missing: docs/install/steam-deck.md"
  [ -f "$_template" ] ||
    fail "the receipt template is missing: docs/evidence/phase27-deck-handoff.md"
  if [ -n "$_receipt" ]; then
    [ -f "$_receipt" ] || fail "the owner receipt does not exist: $_receipt"
  fi

  if ! python3 -I -B - "$_doc" "$_template" "$_receipt" <<'PY'
import re
import sys

doc_path, template_path, receipt_path = sys.argv[1:4]


def die(message):
    print("deck-receipt: " + message, file=sys.stderr)
    raise SystemExit(1)


def read(path):
    try:
        with open(path, encoding="utf-8") as handle:
            return handle.read()
    except OSError as exc:
        die("cannot read %s: %s" % (path, exc))


def norm(text):
    return re.sub(r"\s+", " ", text)


doc = norm(read(doc_path))
template = norm(read(template_path))

required_doc = [
    "~/.var/app/org.libretro.RetroArch/config/retroarch/cores",
    "~/.config/retroarch/cores",
    'input_quit_gamepad_combo = "4"',
    "Start+Select",
    "per-core",
    "The core never implements quit",
    "Physical A → RetroPad B → N64 A",
    "Physical B → RetroPad A → N64 B",
    "Physical X → RetroPad Y",
    "Physical Y → RetroPad X",
    "Physical LB/RB → RetroPad L/R",
    "Physical LT → RetroPad L2 → N64 Z",
    "Physical Menu → RetroPad Start",
    "Physical View → RetroPad Select",
    "Left stick → RetroPad left analog stick → N64 analog stick",
    "Right stick → RetroPad right analog stick → N64 C buttons",
    "D-pad → RetroPad D-pad → N64 D-pad",
    "<name>n64</name>",
    'label="Tendies64"',
    "%EMULATOR_RETROARCH%",
    "%CORE_RETROARCH%/tendies64_libretro.so",
    "SHA-256",
    "metadata only",
    "libretro_info_path",
    "re-list every bundled command",
    "duplicate game library",
    "Do not create a second",
]
for token in required_doc:
    if token not in doc:
        die("the install doc is missing: " + token)

if "<name>tendies64</name>" in doc:
    die("the install doc still defines a separate tendies64 system")

fields = [
    "date",
    "deck_steamos",
    "es_de_version",
    "retroarch_kind_version",
    "core_sha256",
    "custom_xml_sha256",
    "single_n64_system_no_duplicate_library",
    "mupen64plus_next_present_default",
    "tendies64_selectable",
    "load_success",
    "time_to_first_visible_frame",
    "visible_frame_rate",
    "colours_geometry_glance",
    "pad_name",
    "input_reached_guest",
    "view_menu_result",
    "es_de_returned",
    "audio",
    "save_relaunch",
    "screenshot_source",
    "title_status",
    "gameplay_status",
]

required_template = ["**%s:**" % field for field in fields]
required_template += [
    "template, not a result",
    "Gaps are `not reported`",
    "never inferred",
    "Title and gameplay stay open",
    "A screenshot, logo or frame count is not acceptance",
]
for token in required_template:
    if token not in template:
        die("the receipt template is missing: " + token)

if receipt_path:
    values = {}
    pattern = re.compile(r"^-\s+\*\*([a-z0-9_]+):\*\*\s*(.*)$")
    for line in read(receipt_path).splitlines():
        match = pattern.match(line.strip())
        if match:
            values[match.group(1)] = match.group(2).strip()
    for field in fields:
        if field not in values:
            die("the owner receipt is missing the field " + field)
        if values[field] == "":
            die("the owner receipt field %s is empty" % field)
PY
  then
    fail "the Deck receipt validation failed"
  fi

  echo "[libretro] deck-receipt: install doc corepaths, mapping, quit and override pass"
  echo "[libretro] deck-receipt: template fields, not-reported rule and open title/gameplay pass"
  echo "[libretro] PASS: deck-receipt"
}

cmd_run() {
  [ "$#" -ge 1 ] || usage
  _case=$1
  shift
  case $_case in
    deck-handoff) run_deck_handoff "$@" ;;
    deck-receipt) run_deck_receipt "$@" ;;
    *)
      [ "$#" -eq 0 ] || usage
      case $_case in
        info-fields) run_info_fields ;;
        load-path) run_load_path ;;
        exports) run_exports ;;
        lifecycle-lsan) run_lifecycle_lsan ;;
        video-sdl-compare) run_video_sdl_compare ;;
        lane-bootstrap) run_lane_bootstrap ;;
        lane-contract) run_lane_contract ;;
        lane-video) run_lane_video ;;
        lane-isolation) run_lane_isolation ;;
        lane-receipt) run_lane_receipt ;;
        lane-reverse) run_lane_reverse ;;
        perf-report) run_perf_report ;;
        package) run_package ;;
        package-checks) run_package_checks ;;
        *) die "unknown run case: $_case" ;;
      esac
      ;;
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
