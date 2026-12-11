#!/bin/sh
# write-release-checksums.sh: write the tarball-level SHA256SUMS next to the
# single Phase 19 Linux developer-preview artifact.
#
#   sh scripts/release/write-release-checksums.sh
#   sh scripts/release/write-release-checksums.sh --selftest
#
# RELEASE_DIST overrides the dist directory for the selftest only.
set -eu
LC_ALL=C
export LC_ALL

ROOT=$(CDPATH= cd "$(dirname "$0")/../.." && pwd -P)
SELF=$0
DIST=${RELEASE_DIST:-$ROOT/build/release/dist}

die() {
  echo "write-release-checksums: $*" >&2
  exit 2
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

write_checksums() {
  [ -d "$DIST" ] || die "the dist directory is missing: $DIST"
  _count=0
  _tarball=""
  for _f in "$DIST"/tendies64-preview-linux-x86_64-*.tar.gz; do
    [ -e "$_f" ] || continue
    _count=$((_count + 1))
    _tarball=$_f
  done
  [ "$_count" -eq 1 ] || die "expected exactly one tarball, found $_count"
  [ -f "$_tarball" ] || die "not a regular tarball: $_tarball"
  _digest=$(sha256_file "$_tarball")
  case $_digest in
    *[!0-9a-f]*) die "the digest is not lowercase hex: $_digest" ;;
  esac
  [ "${#_digest}" -eq 64 ] || die "the digest is not 64 hex characters: $_digest"
  _base=$(basename "$_tarball")
  printf '%s  %s\n' "$_digest" "$_base" >"$DIST/SHA256SUMS"
  cat "$DIST/SHA256SUMS"
}

selftest() {
  _fail=0
  _w=$(mktemp -d "${TMPDIR:-/tmp}/t64sums.XXXXXX")
  trap 'rm -rf "$_w"' EXIT HUP INT TERM
  _dist=$_w/dist
  _bin=$_w/bin
  mkdir -p "$_dist" "$_bin"
  _fake_tarball=tendies64-preview-linux-x86_64-v1.5.0-preview.9.tar.gz
  : >"$_dist/$_fake_tarball"
  for _tool in sha256sum shasum; do
    cat >"$_bin/$_tool" <<'EOF'
#!/bin/sh
for _a in "$@"; do _file=$_a; done
printf '%s  %s\n' 0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef "$_file"
EOF
    chmod 0755 "$_bin/$_tool"
  done

  if _out=$(PATH="$_bin:$PATH" RELEASE_DIST="$_dist" sh "$SELF" 2>&1); then
    case $_out in
      *"  $_fake_tarball"*) ;;
      *)
        echo "FAIL write: the line does not name the tarball: $_out"
        _fail=$((_fail + 1))
        ;;
    esac
    case $_out in
      *0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef*)
        ;;
      *)
        echo "FAIL write: the line lacks the 64-hex digest: $_out"
        _fail=$((_fail + 1))
        ;;
    esac
    if [ ! -f "$_dist/SHA256SUMS" ]; then
      echo "FAIL write: SHA256SUMS was not written"
      _fail=$((_fail + 1))
    fi
  else
    echo "FAIL write: the writer refused a single tarball: $_out"
    _fail=$((_fail + 1))
  fi

  _empty=$_w/empty
  mkdir -p "$_empty"
  if PATH="$_bin:$PATH" RELEASE_DIST="$_empty" sh "$SELF" >/dev/null 2>&1; then
    echo "FAIL zero-tarball: an empty dist was accepted"
    _fail=$((_fail + 1))
  fi

  _two=$_w/two
  mkdir -p "$_two"
  : >"$_two/tendies64-preview-linux-x86_64-a.tar.gz"
  : >"$_two/tendies64-preview-linux-x86_64-b.tar.gz"
  if PATH="$_bin:$PATH" RELEASE_DIST="$_two" sh "$SELF" >/dev/null 2>&1; then
    echo "FAIL two-tarball: two tarballs were accepted"
    _fail=$((_fail + 1))
  fi

  echo "write-release-checksums selftest: failures=$_fail"
  [ "$_fail" -eq 0 ]
}

case "${1:-}" in
  --selftest)
    [ $# -eq 1 ] || { echo "usage: sh scripts/release/write-release-checksums.sh [--selftest]" >&2; exit 2; }
    if selftest; then exit 0; else exit 1; fi
    ;;
  "")
    write_checksums
    ;;
  *)
    echo "usage: sh scripts/release/write-release-checksums.sh [--selftest]" >&2
    exit 2
    ;;
esac
