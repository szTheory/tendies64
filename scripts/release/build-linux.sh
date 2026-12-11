#!/bin/sh
# Portable Linux x86_64 release build driver (Phase 19, plan 19-01, REL-01).
#
# Builds, in this order, the core into a scratch prefix, SDL3 3.4.10 statically
# from the pinned and digest-verified official archive, the authored boot/title
# fixtures with the pinned recipe, and the host project with T64H_SDL=ON against
# that prefix. Then it runs the dummy-driver shell smoke and the committed title
# oracle comparison and records sanitized build facts.
#
#   sh scripts/release/build-linux.sh --fetch-sdl3
#   sh scripts/release/build-linux.sh --verify-lock
#   sh scripts/release/build-linux.sh --build
#   sh scripts/release/build-linux.sh --smoke
#   sh scripts/release/build-linux.sh --all      (--build then --smoke)
#
# --fetch-sdl3 and --verify-lock run on any POSIX host that has curl and
# sha256sum or shasum. --build and --smoke refuse to run unless uname -s is
# Linux and uname -m is x86_64. SDL3_LOCK overrides the lock path (used by the
# plan's one-hex-digit negative control).
#
# All generated output and raw logs stay under the ignored build/release
# directory. SDL3 source is extracted only there and is never copied into the
# tracked tree. host/CMakeLists.txt is not edited and no install rule is added.
set -eu
LC_ALL=C
export LC_ALL

ROOT=$(CDPATH= cd "$(dirname "$0")/../.." && pwd -P)
cd "$ROOT"

LOCK=${SDL3_LOCK:-$ROOT/scripts/release/sdl3.lock}
RELEASE_DIR=$ROOT/build/release
CACHE_DIR=$RELEASE_DIR/cache
LOG_DIR=$RELEASE_DIR/logs
PREFIX=$RELEASE_DIR/prefix
CORE_BUILD=$RELEASE_DIR/core-build
SDL_SRC=$RELEASE_DIR/sdl3-src
SDL_BUILD=$RELEASE_DIR/sdl3-build
HOST_BUILD=$RELEASE_DIR/host-build
STAGE=$RELEASE_DIR/stage/tendies64-preview
DIST=$RELEASE_DIR/dist
PREVIEW_N=${PREVIEW_N:-1}
PACKAGE_NAME=tendies64-preview-linux-x86_64-v1.5.0-preview.$PREVIEW_N.tar.gz
SDL_BUILD_CONFIG_HEADER=$SDL_BUILD/include-config-release/build_config/SDL_build_config.h
TITLE_ROM=$ROOT/build/fixtures/phase12-title-s32k.z64
PROBE_BIN=$CORE_BUILD/tools/retail-probe/t64-retail-probe

die() {
  echo "build-linux: $*" >&2
  exit 1
}

note() {
  echo "build-linux: $*" >&2
}

usage() {
  echo "usage: sh scripts/release/build-linux.sh --fetch-sdl3|--verify-lock|--build|--package|--smoke|--verify|--all" >&2
  exit 2
}

need() {
  command -v "$1" >/dev/null 2>&1 || die "required command is missing: $1"
}

sha256_file() {
  if command -v sha256sum >/dev/null 2>&1; then
    sha256sum "$1" | awk '{print $1}'
  elif command -v shasum >/dev/null 2>&1; then
    shasum -a 256 "$1" | awk '{print $1}'
  else
    die 'sha256sum or shasum is required'
  fi
}

file_size() {
  wc -c < "$1" | tr -d '[:space:]'
}

require_linux_x86_64() {
  [ "$(uname -s)" = Linux ] || die "--$1 requires a Linux host (this is $(uname -s))"
  [ "$(uname -m)" = x86_64 ] || die "--$1 requires the x86_64 architecture (this is $(uname -m))"
}

load_lock() {
  [ -f "$LOCK" ] || die "SDL3 lock file not found: $LOCK"
  [ ! -L "$LOCK" ] || die "SDL3 lock file is a symlink, refusing: $LOCK"
  # shellcheck disable=SC1090 # the lock is a tracked shell-assignment file.
  . "$LOCK"
  for _key in SDL3_VERSION SDL3_URL SDL3_LICENSE SDL3_ARCHIVE SDL3_REQUIRED_BACKENDS SDL3_SHA256; do
    eval "_val=\${$_key:-}"
    [ -n "$_val" ] || die "SDL3 lock file is missing $_key"
  done
}

verify_lock_format() {
  load_lock
  [ "$SDL3_VERSION" = 3.4.10 ] || die "unexpected SDL3_VERSION: $SDL3_VERSION"
  [ "$SDL3_URL" = "https://github.com/libsdl-org/SDL/releases/download/release-3.4.10/SDL3-3.4.10.tar.gz" ] ||
    die "unexpected SDL3_URL: $SDL3_URL"
  [ "$SDL3_LICENSE" = Zlib ] || die "unexpected SDL3_LICENSE: $SDL3_LICENSE"
  [ "$SDL3_ARCHIVE" = SDL3-3.4.10.tar.gz ] || die "unexpected SDL3_ARCHIVE: $SDL3_ARCHIVE"
  case "$SDL3_SHA256" in
    *[!0-9a-f]*) die "SDL3_SHA256 is not lowercase hex: $SDL3_SHA256" ;;
  esac
  [ "${#SDL3_SHA256}" -eq 64 ] || die "SDL3_SHA256 is not 64 hex characters: $SDL3_SHA256"
  case "$SDL3_SHA256" in
    12b34280*) ;;
    *) die "SDL3_SHA256 does not begin 12b34280: $SDL3_SHA256" ;;
  esac
  case "$SDL3_SHA256" in
    *2785) ;;
    *) die "SDL3_SHA256 does not end 2785: $SDL3_SHA256" ;;
  esac
}

fetch_sdl3() {
  need curl
  need tar
  verify_lock_format
  mkdir -p "$CACHE_DIR"
  _archive=$CACHE_DIR/$SDL3_ARCHIVE
  if [ -f "$_archive" ]; then
    _actual=$(sha256_file "$_archive")
    [ "$_actual" = "$SDL3_SHA256" ] ||
      die "cached SDL3 archive digest mismatch: expected $SDL3_SHA256, got $_actual"
    note "cached SDL3 archive verified against the lock digest"
    return 0
  fi
  _tmp=$_archive.download.$$
  trap 'rm -f "$_tmp"' EXIT HUP INT TERM
  curl --fail --location --silent --show-error --proto '=https' --tlsv1.2 \
    --output "$_tmp" "$SDL3_URL" || die "failed to download $SDL3_URL"
  _actual=$(sha256_file "$_tmp")
  if [ "$_actual" != "$SDL3_SHA256" ]; then
    rm -f "$_tmp"
    die "SDL3 archive digest mismatch: expected $SDL3_SHA256, got $_actual"
  fi
  mv "$_tmp" "$_archive"
  trap - EXIT HUP INT TERM
  note "downloaded SDL3 archive and verified its lock digest"
}

verify_cached_archive() {
  _archive=$CACHE_DIR/$SDL3_ARCHIVE
  if [ -f "$_archive" ]; then
    _actual=$(sha256_file "$_archive")
    [ "$_actual" = "$SDL3_SHA256" ] ||
      die "cached SDL3 archive digest mismatch: expected $SDL3_SHA256, got $_actual"
    note "cached SDL3 archive digest matches the lock"
  fi
}

extract_sdl3() {
  _archive=$CACHE_DIR/$SDL3_ARCHIVE
  [ -f "$_archive" ] || die "SDL3 archive is absent: $_archive (run --fetch-sdl3)"
  tar -tzf "$_archive" | awk '
    BEGIN { count = 0 }
    {
      if ($0 == "" || substr($0, 1, 1) == "/" ||
          $0 !~ /^SDL3-3[.]4[.]10\// || length($0) > 512) exit 1
      n = split($0, part, "/")
      for (i = 1; i <= n; i++) if (part[i] == ".." || part[i] == ".") exit 1
      count++
      if (count > 200000) exit 1
    }
    END { if (count == 0) exit 1 }
  ' || die "pinned SDL3 archive has an unsafe or unexpected path inventory"
  rm -rf "$SDL_SRC"
  mkdir -p "$SDL_SRC"
  tar -xzf "$_archive" -C "$SDL_SRC"
  [ -d "$SDL_SRC/SDL3-3.4.10" ] || die "SDL3 archive has no expected source root"
}

run_logged() {
  _label=$1
  _log=$2
  shift 2
  mkdir -p "$LOG_DIR"
  if ! "$@" >"$_log" 2>&1; then
    echo "build-linux: $_label failed (raw log: ${_log#"$ROOT"/})" >&2
    tail -n 60 "$_log" | sed -E \
      "s|$ROOT|<checkout>|g; s|/home/[^/[:space:]]+|<home>|g; s|/Users/[^/[:space:]]+|<home>|g" >&2 || true
    exit 1
  fi
}

build_core() {
  mkdir -p "$LOG_DIR"
  run_logged 'core configure' "$LOG_DIR/core-configure.log" \
    cmake -S "$ROOT" -B "$CORE_BUILD" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PREFIX"
  # Only the core library is needed here. The boot-fixture step below builds the ROM packer
  # serially for this container before the title fixture uses it; building ALL would race the
  # packer against the unrelated fixture targets.
  run_logged 'core build' "$LOG_DIR/core-build.log" cmake --build "$CORE_BUILD" --target t64_core
  run_logged 'retail probe build' "$LOG_DIR/retail-probe-build.log" \
    cmake --build "$CORE_BUILD" --target t64-retail-probe
  [ -x "$PROBE_BIN" ] || die "the retail probe was not produced: ${PROBE_BIN#"$ROOT"/}"
  run_logged 'core install' "$LOG_DIR/core-install.log" cmake --install "$CORE_BUILD"
}

build_sdl3() {
  fetch_sdl3
  extract_sdl3
  mkdir -p "$LOG_DIR"
  run_logged 'SDL3 configure' "$LOG_DIR/sdl3-configure.log" \
    cmake -S "$SDL_SRC/SDL3-3.4.10" -B "$SDL_BUILD" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX="$PREFIX" \
    -DSDL_STATIC=ON -DSDL_SHARED=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF \
    -DSDL_INSTALL_TESTS=OFF -DSDL_X11=ON -DSDL_X11_XSCRNSAVER=OFF -DSDL_WAYLAND=ON -DSDL_ALSA=ON \
    -DSDL_PULSEAUDIO=ON -DSDL_HIDAPI=ON -DSDL_LIBUDEV=ON -DSDL_KMSDRM=ON
  run_logged 'SDL3 build' "$LOG_DIR/sdl3-build.log" cmake --build "$SDL_BUILD"
  run_logged 'SDL3 install' "$LOG_DIR/sdl3-install.log" cmake --install "$SDL_BUILD"
  [ -f "$SDL_BUILD_CONFIG_HEADER" ] ||
    die "SDL3 generated build-config header is absent: ${SDL_BUILD_CONFIG_HEADER#"$ROOT"/}"
  for _define in SDL_VIDEO_DRIVER_X11 SDL_VIDEO_DRIVER_WAYLAND SDL_AUDIO_DRIVER_ALSA SDL_AUDIO_DRIVER_PULSEAUDIO; do
    grep -Eq "^#define[[:space:]]+$_define[[:space:]]+1([[:space:]]|\$)" "$SDL_BUILD_CONFIG_HEADER" ||
      die "SDL3 build config does not enable $_define"
  done
}

build_fixtures() {
  mkdir -p "$LOG_DIR"
  # A host-built t64_rom_pack from a macOS build cannot run in this container; remove it so the
  # boot-fixture script compiles the packer for the container's platform.
  rm -f "$ROOT/build/fixtures/t64_rom_pack"
  run_logged 'pinned boot fixtures' "$LOG_DIR/fixtures-boot.log" \
    sh scripts/build-boot-fixtures.sh --build
  run_logged 'pinned title fixture build' "$LOG_DIR/fixtures-title-build.log" \
    sh scripts/build-title-fixture.sh --build
  run_logged 'pinned title fixture qualify' "$LOG_DIR/fixtures-title-qualify.log" \
    sh scripts/build-title-fixture.sh --qualify
}

build_host() {
  mkdir -p "$LOG_DIR"
  run_logged 'host configure' "$LOG_DIR/host-configure.log" \
    cmake -S "$ROOT/host" -B "$HOST_BUILD" -G Ninja \
    -DCMAKE_BUILD_TYPE=Release -DT64H_SDL=ON -DCMAKE_PREFIX_PATH="$PREFIX"
  run_logged 'host build' "$LOG_DIR/host-build.log" cmake --build "$HOST_BUILD"
  [ -x "$HOST_BUILD/t64h_sdl" ] || die "the host binary was not produced: ${HOST_BUILD#"$ROOT"/}/t64h_sdl"
  [ -x "$HOST_BUILD/t64h_sdl_smoke" ] || die "the shell smoke was not produced"
  [ -x "$HOST_BUILD/t64h_tests" ] || die "the host test executable was not produced"
}

cmd_fetch_sdl3() {
  fetch_sdl3
  note "SDL3 fetch ok: $SDL3_VERSION $SDL3_SHA256"
}

cmd_verify_lock() {
  verify_lock_format
  verify_cached_archive
  note "lock ok: SDL3 $SDL3_VERSION $SDL3_SHA256 license $SDL3_LICENSE"
}

cmd_build() {
  require_linux_x86_64 build
  need cmake
  need ninja
  need tar
  mkdir -p "$RELEASE_DIR" "$LOG_DIR"
  build_core
  build_sdl3
  build_fixtures
  build_host
  note "build ok: ${HOST_BUILD#"$ROOT"/}/t64h_sdl"
}

smoke_oracle_tokens() {
  python3 -I -B -c '
import json, sys
d = sys.argv[1]
out = []
for name in ("short", "long"):
    path = "fixtures/title/title.%s.input.json" % name
    inp = json.load(open(d + "/title.%s.input.json" % name, encoding="utf-8"))
    out += ["--script", path]
    for e in inp["events"]:
        out += ["--event", "%d:%d:%d:%d" % (int(e["tick"]), e["buttons"], e["x"], e["y"])]
print(" ".join(out))
' "$ROOT/fixtures/title"
}

write_build_info() {
  {
    printf 'uname=%s\n' "$(uname -srm)"
    if command -v cc >/dev/null 2>&1; then printf 'compiler=%s\n' "$(cc --version 2>&1 | sed -n '1p')"; fi
    printf 'cmake=%s\n' "$(cmake --version 2>&1 | sed -n '1p')"
    printf 'ninja=%s\n' "$(ninja --version 2>&1 | sed -n '1p')"
    printf 'sdl3_version=%s\n' "$SDL3_VERSION"
    printf 'sdl3_sha256=%s\n' "$SDL3_SHA256"
    printf 'sdl3_backends=%s\n' "$SDL3_REQUIRED_BACKENDS"
    printf 'title_rom_sha256=%s\n' "$(sha256_file "$TITLE_ROM")"
    printf 'title_rom_size=%s\n' "$(file_size "$TITLE_ROM")"
    printf 't64h_sdl_sha256=%s\n' "$(sha256_file "$HOST_BUILD/t64h_sdl")"
    if [ -x "$PROBE_BIN" ]; then
      printf 'retail_probe_sha256=%s\n' "$(sha256_file "$PROBE_BIN")"
    fi
    if [ -f "$DIST/$PACKAGE_NAME" ]; then
      printf 'artifact_name=%s\n' "$PACKAGE_NAME"
      printf 'artifact_sha256=%s\n' "$(sha256_file "$DIST/$PACKAGE_NAME")"
      printf 'artifact_size=%s\n' "$(file_size "$DIST/$PACKAGE_NAME")"
    fi
  } > "$RELEASE_DIR/build-info.txt"
}

cmd_smoke() {
  require_linux_x86_64 smoke
  need python3
  need readelf
  load_lock
  mkdir -p "$LOG_DIR"
  [ -x "$HOST_BUILD/t64h_sdl_smoke" ] || die "the shell smoke is absent; run --build first"
  [ -x "$HOST_BUILD/t64h_tests" ] || die "the host test executable is absent; run --build first"
  [ -x "$PROBE_BIN" ] || die "the retail probe is absent; run --build first"
  [ -f "$TITLE_ROM" ] || die "the title ROM is absent; run --build first"
  note "running the packaged retail probe startup checks"
  _probe_rc=0
  : | "$PROBE_BIN" >"$LOG_DIR/retail-probe-empty.out" 2>"$LOG_DIR/retail-probe-empty.err" || _probe_rc=$?
  [ "$_probe_rc" -eq 2 ] || die "the retail probe on empty input exited $_probe_rc, expected 2"
  _probe_rc=0
  printf 'x' | "$PROBE_BIN" >"$LOG_DIR/retail-probe-short.out" 2>"$LOG_DIR/retail-probe-short.err" || _probe_rc=$?
  [ "$_probe_rc" -eq 1 ] || die "the retail probe on a 1-byte input exited $_probe_rc, expected 1"
  grep -q '"admission":"invalid_rom"' "$LOG_DIR/retail-probe-short.out" ||
    die "the retail probe did not print the compact invalid_rom line"
  _rom=$TITLE_ROM
  if [ -f "$STAGE/demo.z64" ]; then _rom=$STAGE/demo.z64; fi
  note "running the dummy-driver shell smoke"
  if ! SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy \
    "$HOST_BUILD/t64h_sdl_smoke" --rom "$_rom" >"$LOG_DIR/smoke.out" 2>"$LOG_DIR/smoke.err"; then
    grep -E '^\[host-sdl\] [A-Za-z0-9 ./:_-]{1,60}$' "$LOG_DIR/smoke.out" || true
    die "the shell smoke exited nonzero (raw log: ${LOG_DIR#"$ROOT"/}/smoke.err)"
  fi
  grep -E '^\[host-sdl\] [A-Za-z0-9 ./:_-]{1,60}$' "$LOG_DIR/smoke.out" || true
  grep -qx '\[host-sdl\] PASS' "$LOG_DIR/smoke.out" || die "the shell smoke printed no PASS line"

  note "running the committed title oracle comparison"
  _tokens=$(smoke_oracle_tokens) || die "cannot read the committed title fixtures"
  # shellcheck disable=SC2086 # tokens hold no space or glob character
  if ! (cd "$ROOT" && "$HOST_BUILD/t64h_tests" --case script --rom "$_rom" $_tokens) \
    >"$LOG_DIR/title-oracle.out" 2>&1; then
    cat "$LOG_DIR/title-oracle.out" >&2 || true
    die "the title oracle case failed (raw log: ${LOG_DIR#"$ROOT"/}/title-oracle.out)"
  fi

  _ldd=$(ldd "$HOST_BUILD/t64h_sdl" 2>&1 || true)
  printf '%s\n' "$_ldd" | grep -q 'not found' && die "ldd reports a missing library for t64h_sdl"
  printf '%s\n' "$_ldd" | grep -q 'libSDL3\.so' && die "t64h_sdl depends on a shared libSDL3"
  printf '%s\n' "$_ldd" | grep -q 'libSDL3-' && die "t64h_sdl depends on a shared libSDL3"
  if readelf -d "$HOST_BUILD/t64h_sdl" 2>/dev/null | grep -q 'libSDL3'; then
    die "readelf shows a NEEDED entry naming SDL3"
  fi

  write_build_info
  note "smoke ok: [host-sdl] PASS, title oracle passed, static SDL3 confirmed"
}

cmd_package() {
  require_linux_x86_64 package
  need tar
  need gzip
  [ -x "$HOST_BUILD/t64h_sdl" ] || die "the host binary is absent; run --build first"
  [ -x "$PROBE_BIN" ] || die "the retail probe is absent; run --build first"
  [ -f "$TITLE_ROM" ] || die "the title ROM is absent; run --build first"
  for _f in run-tendies64.sh README.md NOTICE; do
    [ -f "$ROOT/release/tendies64-preview/$_f" ] || die "release payload is missing: $_f"
  done
  [ -f "$ROOT/scripts/check-retail-boot.sh" ] || die "the retail check script is missing"
  [ -f "$ROOT/LICENSE" ] || die "the repository LICENSE is missing"
  mkdir -p "$DIST"
  rm -rf "$STAGE"
  mkdir -p "$STAGE"
  cp "$HOST_BUILD/t64h_sdl" "$STAGE/t64h_sdl"
  cp "$PROBE_BIN" "$STAGE/t64-retail-probe"
  cp "$TITLE_ROM" "$STAGE/demo.z64"
  cp "$ROOT/release/tendies64-preview/run-tendies64.sh" "$STAGE/run-tendies64.sh"
  cp "$ROOT/scripts/check-retail-boot.sh" "$STAGE/check-retail-boot.sh"
  cp "$ROOT/release/tendies64-preview/README.md" "$STAGE/README.md"
  cp "$ROOT/release/tendies64-preview/NOTICE" "$STAGE/NOTICE"
  cp "$ROOT/LICENSE" "$STAGE/LICENSE"
  chmod 0755 "$STAGE/run-tendies64.sh" "$STAGE/t64h_sdl" "$STAGE/t64-retail-probe" "$STAGE/check-retail-boot.sh"
  chmod 0644 "$STAGE/demo.z64" "$STAGE/README.md" "$STAGE/NOTICE" "$STAGE/LICENSE"
  : > "$STAGE/SHA256SUMS"
  for _f in LICENSE NOTICE README.md check-retail-boot.sh demo.z64 run-tendies64.sh t64-retail-probe t64h_sdl; do
    printf '%s  %s\n' "$(sha256_file "$STAGE/$_f")" "$_f" >> "$STAGE/SHA256SUMS"
  done
  chmod 0644 "$STAGE/SHA256SUMS"
  _tmp1=$DIST/.$PACKAGE_NAME.1
  _tmp2=$DIST/.$PACKAGE_NAME.2
  rm -f "$_tmp1" "$_tmp2"
  tar --sort=name --format=gnu --mtime='UTC 1970-01-01' --owner=0 --group=0 --numeric-owner \
    -C "$RELEASE_DIR/stage" -cf - tendies64-preview | gzip -n -9 > "$_tmp1"
  tar --sort=name --format=gnu --mtime='UTC 1970-01-01' --owner=0 --group=0 --numeric-owner \
    -C "$RELEASE_DIR/stage" -cf - tendies64-preview | gzip -n -9 > "$_tmp2"
  [ "$(sha256_file "$_tmp1")" = "$(sha256_file "$_tmp2")" ] \
    || die "two packaging runs produced different tarballs"
  mv "$_tmp1" "$DIST/$PACKAGE_NAME"
  rm -f "$_tmp2"
  printf 'artifact_name=%s\nartifact_sha256=%s\nartifact_size=%s\n' \
    "$PACKAGE_NAME" "$(sha256_file "$DIST/$PACKAGE_NAME")" \
    "$(file_size "$DIST/$PACKAGE_NAME")" >> "$RELEASE_DIR/build-info.txt"
  note "packaged $PACKAGE_NAME"
}

cmd_verify() {
  require_linux_x86_64 verify
  [ -f "$DIST/$PACKAGE_NAME" ] || die "the artifact is absent; run --package first"
  sh "$ROOT/scripts/release/verify-artifact.sh" "$DIST/$PACKAGE_NAME" "$ROOT"
}

case "${1:-}" in
  --fetch-sdl3) cmd_fetch_sdl3 ;;
  --verify-lock) cmd_verify_lock ;;
  --build) cmd_build ;;
  --package) cmd_package ;;
  --smoke) cmd_smoke ;;
  --verify) cmd_verify ;;
  --all)
    cmd_build
    cmd_package
    cmd_smoke
    cmd_verify
    ;;
  *) usage ;;
esac
