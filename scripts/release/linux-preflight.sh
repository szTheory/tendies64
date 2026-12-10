#!/bin/sh
# Linux release-build preflight (Phase 19, plan 19-01, REL-01).
#
# Runs the portable release build (scripts/release/build-linux.sh) inside the
# ubuntu:24.04 Docker image as linux/amd64, installing only build-time packages
# and recording their dpkg versions. On a Linux x86_64 host it runs the build
# script directly, without Docker.
#
#   sh scripts/release/linux-preflight.sh --all
#   sh scripts/release/linux-preflight.sh --fetch-sdl3|--verify-lock|--build|--smoke
#
# The host-specific qualified MIPS toolchain under build/tools may hold Darwin
# binaries that cannot run in the Linux container. The container therefore gets
# its own build/tools tree (build/release/container-tools), with the pinned
# Binutils archive pre-seeded to avoid a re-download; the host tree is untouched.
# No image is ever pulled here: a missing image exits 2 with the pull remedy.
set -eu
LC_ALL=C
export LC_ALL

ROOT=$(CDPATH= cd "$(dirname "$0")/../.." && pwd -P)
STAGE=$ROOT/build/release
CONTAINER_TOOLS=$STAGE/container-tools
IMAGE=ubuntu:24.04
PACKAGES='cmake ninja-build build-essential curl ca-certificates pkg-config jq xz-utils mawk file binutils python3 zlib1g-dev libx11-dev libxext-dev libxrandr-dev libxcursor-dev libxfixes-dev libxi-dev libxkbcommon-dev libxtst-dev libxrender-dev libxinerama-dev libxss-dev libwayland-dev wayland-protocols libegl1-mesa-dev libdecor-0-dev libasound2-dev libpulse-dev libudev-dev libdrm-dev'

die() {
  echo "linux-preflight: $*" >&2
  exit 2
}

if [ "$(uname -s)" = Linux ] && [ "$(uname -m)" = x86_64 ]; then
  exec sh "$ROOT/scripts/release/build-linux.sh" "$@"
fi

command -v docker >/dev/null 2>&1 || die 'docker is required on a non-Linux host (remedy: install Docker, then run: docker pull ubuntu:24.04)'
if ! docker image inspect "$IMAGE" >/dev/null 2>&1; then
  echo "linux-preflight: the $IMAGE image is not present locally" >&2
  echo "docker pull ubuntu:24.04" >&2
  exit 2
fi

mkdir -p "$CONTAINER_TOOLS/downloads" "$STAGE/logs"
if [ -f "$ROOT/build/tools/downloads/binutils-2.45.tar.xz" ] &&
  [ ! -f "$CONTAINER_TOOLS/downloads/binutils-2.45.tar.xz" ]; then
  cp -p "$ROOT/build/tools/downloads/binutils-2.45.tar.xz" \
    "$CONTAINER_TOOLS/downloads/binutils-2.45.tar.xz"
fi

docker run --rm --platform linux/amd64 \
  -v "$ROOT:/work" \
  -v "$CONTAINER_TOOLS:/work/build/tools" \
  -w /work \
  -e DEBIAN_FRONTEND=noninteractive \
  "$IMAGE" sh -c '
set -eu
export DEBIAN_FRONTEND=noninteractive
apt-get update
apt-get install --yes --no-install-recommends '"$PACKAGES"'
mkdir -p build/release/logs
for p in '"$PACKAGES"'; do
  dpkg-query -W "$p" || true
done > build/release/logs/dpkg-versions.txt
exec sh scripts/release/build-linux.sh "$@"
' sh "$@"
