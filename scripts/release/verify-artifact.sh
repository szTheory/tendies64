#!/bin/sh
# Independent verifier for the Phase 19 Linux developer-preview artifact.
#
#   sh scripts/release/verify-artifact.sh TARBALL [REPO_ROOT]
#
# Checks the exact inventory, rejects unsafe entries, verifies SHA256SUMS,
# checks the ELF identity and static SDL3 link, compares the packaged demo ROM
# with the phase12-title-demo-release manifest row, scans for private paths,
# and proves the packaged launcher starts the packaged binary and ROM under
# SDL dummy drivers (the 3-second timeout is the success condition).
set -eu
LC_ALL=C
export LC_ALL

TARBALL=${1:-}
REPO_ROOT=${2:-}
[ -n "$TARBALL" ] || { echo "usage: verify-artifact.sh TARBALL [REPO_ROOT]" >&2; exit 2; }
[ -f "$TARBALL" ] || { echo "verify-artifact: not a regular file: $TARBALL" >&2; exit 2; }
[ -r "$TARBALL" ] || { echo "verify-artifact: not readable: $TARBALL" >&2; exit 2; }

if [ -n "$REPO_ROOT" ] && [ -d "$REPO_ROOT/build/release" ]; then
  VERIFY_ROOT=$REPO_ROOT/build/release/verify
else
  VERIFY_ROOT=$(dirname "$TARBALL")/verify
fi
mkdir -p "$VERIFY_ROOT"
WORK=$(mktemp -d "$VERIFY_ROOT/tmp.XXXXXX")
trap 'rm -rf "$WORK"' EXIT INT TERM HUP

fail() {
  echo "verify-artifact: FAIL: $*" >&2
  exit 1
}

# Inventory: exactly the ten expected entries, all regular files or the one
# directory, with no absolute, dot-dot or symlink entry.
tar -tvzf "$TARBALL" >"$WORK/tv.txt" || fail "cannot list the tarball"
tar -tzf "$TARBALL" >"$WORK/list.txt" || fail "cannot list the tarball names"
LC_ALL=C sort "$WORK/list.txt" >"$WORK/list.sorted"
cat >"$WORK/expected.txt" <<'EOF'
tendies64-preview/
tendies64-preview/LICENSE
tendies64-preview/NOTICE
tendies64-preview/README.md
tendies64-preview/SHA256SUMS
tendies64-preview/check-retail-boot.sh
tendies64-preview/demo.z64
tendies64-preview/run-tendies64.sh
tendies64-preview/t64-retail-probe
tendies64-preview/t64h_sdl
EOF
LC_ALL=C sort "$WORK/expected.txt" >"$WORK/expected.sorted"
cmp -s "$WORK/list.sorted" "$WORK/expected.sorted" || {
  diff -u "$WORK/expected.sorted" "$WORK/list.sorted" >&2 || true
  fail "the tarball inventory differs from the expected ten entries"
}
grep -q '^/' "$WORK/list.txt" && fail "the tarball has an absolute entry"
grep -Eq '(^|/)\.\.(/|$)' "$WORK/list.txt" && fail "the tarball has a dot-dot entry"
while IFS= read -r line; do
  case $line in
    d*) ;;
    -*) ;;
    *) fail "the tarball has a non-regular entry: $line" ;;
  esac
done <"$WORK/tv.txt"

tar -xzf "$TARBALL" -C "$WORK" || fail "cannot extract the tarball"
ART=$WORK/tendies64-preview
[ -d "$ART" ] || fail "the extracted artifact directory is missing"

(cd "$ART" && sha256sum -c SHA256SUMS >/dev/null) || fail "SHA256SUMS does not verify"

readelf -h "$ART/t64h_sdl" >"$WORK/elf.txt" 2>&1 || fail "readelf cannot read t64h_sdl"
grep -q 'ELF64' "$WORK/elf.txt" || fail "t64h_sdl is not ELF64"
grep -q 'X86-64' "$WORK/elf.txt" || fail "t64h_sdl is not x86-64"

readelf -h "$ART/t64-retail-probe" >"$WORK/probe-elf.txt" 2>&1 || fail "readelf cannot read t64-retail-probe"
grep -q 'ELF64' "$WORK/probe-elf.txt" || fail "t64-retail-probe is not ELF64"
grep -q 'X86-64' "$WORK/probe-elf.txt" || fail "t64-retail-probe is not x86-64"

_ldd=$(ldd "$ART/t64h_sdl" 2>&1 || true)
printf '%s\n' "$_ldd" | grep -q 'not found' && fail "ldd reports a missing library"
printf '%s\n' "$_ldd" | grep -q 'libSDL3' && fail "t64h_sdl depends on a shared libSDL3"
readelf -d "$ART/t64h_sdl" 2>/dev/null | grep -q 'NEEDED.*SDL3' && fail "readelf shows an SDL3 NEEDED entry"

[ -x "$ART/run-tendies64.sh" ] || fail "the launcher is not executable"
sh -n "$ART/run-tendies64.sh" || fail "the launcher fails sh -n"

[ -x "$ART/check-retail-boot.sh" ] || fail "check-retail-boot.sh is not executable"
sh -n "$ART/check-retail-boot.sh" || fail "check-retail-boot.sh fails sh -n"

_probe_rc=0
: | "$ART/t64-retail-probe" >"$WORK/probe-empty.out" 2>"$WORK/probe-empty.err" || _probe_rc=$?
[ "$_probe_rc" -eq 2 ] || fail "the packaged retail probe on empty input exited $_probe_rc, expected 2"
_probe_rc=0
printf 'x' | "$ART/t64-retail-probe" >"$WORK/probe-short.out" 2>"$WORK/probe-short.err" || _probe_rc=$?
[ "$_probe_rc" -eq 1 ] || fail "the packaged retail probe on a 1-byte input exited $_probe_rc, expected 1"
grep -q '"admission":"invalid_rom"' "$WORK/probe-short.out" ||
  fail "the packaged retail probe did not print the compact invalid_rom line"

_rc=0
SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy timeout 3 "$ART/t64h_sdl" --list-pads \
  >"$WORK/list-pads.out" 2>"$WORK/list-pads.err" || _rc=$?
[ "$_rc" -eq 0 ] || fail "the packaged host --list-pads exited $_rc"

if [ -n "$REPO_ROOT" ]; then
  python3 -I -B - "$ART/demo.z64" "$REPO_ROOT/fixtures/manifest.json" <<'PY' || fail "demo.z64 does not match the manifest row"
import hashlib, json, sys
rom, manifest = sys.argv[1], sys.argv[2]
data = open(rom, "rb").read()
rows = {e["id"]: e for e in json.load(open(manifest))["entries"]}
row = rows["phase12-title-demo-release"]
assert hashlib.sha256(data).hexdigest() == row["sha256"], "digest"
assert len(data) == row["size"], "size"
PY
fi

strings -a "$ART/t64h_sdl" >"$WORK/strings.txt"
strings -a "$ART/t64-retail-probe" >"$WORK/probe-strings.txt"
if [ -n "$REPO_ROOT" ]; then
  grep -F -q "$REPO_ROOT" "$WORK/strings.txt" && fail "t64h_sdl embeds the repository root path"
  grep -F -q "$REPO_ROOT" "$WORK/probe-strings.txt" && fail "t64-retail-probe embeds the repository root path"
fi
grep -E -q '/(home|Users|root|Volumes)/[A-Za-z0-9._-]+' "$WORK/strings.txt" \
  && fail "t64h_sdl embeds a private home or volume path"
grep -E -q '/(home|Users|root|Volumes)/[A-Za-z0-9._-]+' "$WORK/probe-strings.txt" \
  && fail "t64-retail-probe embeds a private home or volume path"

rc=0
(cd "$ART" && SDL_VIDEO_DRIVER=dummy SDL_AUDIO_DRIVER=dummy timeout 3 ./run-tendies64.sh) \
  >"$WORK/launch.out" 2>"$WORK/launch.err" || rc=$?
[ "$rc" -eq 124 ] || fail "the packaged launcher did not stay running to the 3-second timeout (exit $rc)"

_size=$(wc -c <"$TARBALL" | tr -d '[:space:]')
_sha=$(sha256sum "$TARBALL" | awk '{print $1}')
echo "phase19-artifact: PASS $_sha $_size"
