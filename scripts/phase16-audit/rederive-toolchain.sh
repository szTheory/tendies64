#!/bin/sh
# Re-derive the three Phase 16 binutils audit logs with the pinned toolchain.
# The toolchain is Linux/amd64, so it runs in the pinned container image with
# no network. The MIPS toolchain .deb and the surviving ELFs are read-only
# mounts; only build/phase16/guest/logs/ is written.
set -eu
LC_ALL=C
export LC_ALL

ROOT=$(cd "$(dirname "$0")/../.." && pwd -P)
GUEST="$ROOT/build/phase16/guest"
IMAGE="sha256:7d95db24dde3481619581f7e0b06b1aaa57d1aab2cf0e1da0521c5309a308212"

if [ ! -f "$GUEST/intake/gcc-toolchain-mips64-amd64.deb" ]; then
  echo "rederive-toolchain: missing pinned toolchain package" >&2
  exit 1
fi
if [ ! -f "$GUEST/boot-ipl3.elf" ] || [ ! -f "$GUEST/libdragon-guest.elf" ]; then
  echo "rederive-toolchain: missing surviving boot/guest ELF" >&2
  exit 1
fi

docker run --rm --platform linux/amd64 --network none \
  --user "$(id -u):$(id -g)" \
  -v "$GUEST:/g:ro" -v "$GUEST/logs:/out" "$IMAGE" bash -ec '
set -eu
mkdir -p /tmp/tc
dpkg-deb -x /g/intake/gcc-toolchain-mips64-amd64.deb /tmp/tc
export PATH=/tmp/tc/opt/libdragon/bin:$PATH
mips64-elf-nm -n /g/boot-ipl3.elf > /out/boot-elf-nm.txt
mips64-elf-objdump -d /g/boot-ipl3.elf > /out/boot-elf-disassembly.txt
mips64-elf-readelf -a /g/libdragon-guest.elf > /out/guest-elf-readelf.txt
'

for log in boot-elf-nm.txt boot-elf-disassembly.txt guest-elf-readelf.txt; do
  printf '%s  %s\n' "$(shasum -a 256 "$GUEST/logs/$log" | cut -d' ' -f1)" "$log"
done
