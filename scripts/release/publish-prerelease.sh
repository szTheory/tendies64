#!/bin/sh
# publish-prerelease.sh: create or update the developer-preview GitHub release.
#
# The only publish path is a prerelease. The script refuses any ref outside
# v1.5.0-preview.*, requires the tracked notes and the single tarball plus its
# tarball-level SHA256SUMS, appends the published digest to the notes, and is
# idempotent: an existing release is updated with a clobbered asset upload.
# Stable releases are unreachable by construction.
#
#   GITHUB_REF_NAME=v1.5.0-preview.3 sh scripts/release/publish-prerelease.sh
#   sh scripts/release/publish-prerelease.sh --selftest
#
# RELEASE_ROOT and RELEASE_DIST override the notes root and dist directory for
# the no-network selftest only.
set -eu
LC_ALL=C
export LC_ALL

ROOT=$(CDPATH= cd "$(dirname "$0")/../.." && pwd -P)
SELF=$0
RELEASE_ROOT=${RELEASE_ROOT:-$ROOT}
DIST=${RELEASE_DIST:-$ROOT/build/release/dist}
TAG=${GITHUB_REF_NAME:-}
TITLE="Tendies64 $TAG developer preview"

die() {
  echo "publish-prerelease: $*" >&2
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

find_tarball() {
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
  printf '%s\n' "$_tarball"
}

require_preview_tag() {
  case $TAG in
    v1.5.0-preview.*) ;;
    *) die "refusing to publish: GITHUB_REF_NAME is not a v1.5.0-preview.* tag" ;;
  esac
}

publish() {
  require_preview_tag
  _notes=$RELEASE_ROOT/docs/release/$TAG.md
  [ -f "$_notes" ] || die "the tracked release notes are missing: $_notes"
  _tarball=$(find_tarball) || exit 2
  [ -f "$DIST/SHA256SUMS" ] || die "the tarball-level SHA256SUMS is missing: $DIST/SHA256SUMS"
  command -v gh >/dev/null 2>&1 || die "the gh CLI is required"
  _digest=$(sha256_file "$_tarball")
  _base=$(basename "$_tarball")
  _out=$DIST/RELEASE-NOTES.md
  {
    cat "$_notes"
    printf '\nPublished artifact: %s SHA-256 %s\n' "$_base" "$_digest"
  } >"$_out"
  grep -Fq "$_base" "$_out" || die "the generated notes do not name the tarball"
  grep -Fq "$_digest" "$_out" || die "the generated notes do not carry the tarball digest"
  if gh release view "$TAG" >/dev/null 2>&1; then
    gh release upload "$TAG" "$_tarball" "$DIST/SHA256SUMS" --clobber
    gh release edit "$TAG" --prerelease --title "$TITLE" --notes-file "$_out"
  else
    gh release create "$TAG" --prerelease --title "$TITLE" --notes-file "$_out" "$_tarball" "$DIST/SHA256SUMS"
  fi
}

ST_W=""
ST_ROOT=""
ST_DIST=""
ST_BIN=""
ST_LOG=""

st_run() {
  GITHUB_REF_NAME=$1 RELEASE_ROOT=$ST_ROOT RELEASE_DIST=$ST_DIST \
    PATH="$ST_BIN:$PATH" GH_LOG=$ST_LOG GH_VIEW_OK=$2 sh "$SELF"
}

has() {
  case $1 in
    *"$2"*) return 0 ;;
  esac
  return 1
}

selftest() {
  _fail=0
  ST_W=$(mktemp -d "${TMPDIR:-/tmp}/t64pub.XXXXXX")
  trap 'rm -rf "$ST_W"' EXIT HUP INT TERM
  ST_ROOT=$ST_W/root
  ST_DIST=$ST_W/dist
  ST_BIN=$ST_W/bin
  ST_LOG=$ST_W/gh.log
  mkdir -p "$ST_ROOT/docs/release" "$ST_DIST" "$ST_BIN"

  _tag=v1.5.0-preview.9
  _tarball=tendies64-preview-linux-x86_64-$_tag.tar.gz
  printf '%s' "notes" >"$ST_ROOT/docs/release/$_tag.md"
  printf '%s' "tarball" >"$ST_DIST/$_tarball"
  printf '%s  %s\n' "deadbeef" "$_tarball" >"$ST_DIST/SHA256SUMS"

  for _tool in sha256sum shasum; do
    cat >"$ST_BIN/$_tool" <<'EOF'
#!/bin/sh
for _a in "$@"; do _file=$_a; done
printf '%s  %s\n' 0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef "$_file"
EOF
    chmod 0755 "$ST_BIN/$_tool"
  done
  cat >"$ST_BIN/gh" <<'EOF'
#!/bin/sh
printf '%s\n' "$*" >>"$GH_LOG"
if [ "${1:-} ${2:-}" = "release view" ]; then
  if [ "${GH_VIEW_OK:-0}" = "1" ]; then exit 0; fi
  exit 1
fi
exit 0
EOF
  chmod 0755 "$ST_BIN/gh"

  # A non-preview ref is refused before any gh call.
  : >"$ST_LOG"
  if _out=$(st_run v1.5.0 0 2>&1); then
    echo "FAIL non-preview: v1.5.0 was accepted"
    _fail=$((_fail + 1))
  fi
  if [ -s "$ST_LOG" ]; then
    echo "FAIL non-preview: gh was invoked for a non-preview ref"
    _fail=$((_fail + 1))
  fi

  # Missing notes, tarball, or SHA256SUMS are refused.
  mv "$ST_ROOT/docs/release/$_tag.md" "$ST_ROOT/docs/release/$_tag.md.bak"
  if st_run "$_tag" 0 >/dev/null 2>&1; then
    echo "FAIL missing-notes: a missing notes file was accepted"
    _fail=$((_fail + 1))
  fi
  mv "$ST_ROOT/docs/release/$_tag.md.bak" "$ST_ROOT/docs/release/$_tag.md"

  mv "$ST_DIST/$_tarball" "$ST_DIST/$_tarball.bak"
  if st_run "$_tag" 0 >/dev/null 2>&1; then
    echo "FAIL missing-tarball: a missing tarball was accepted"
    _fail=$((_fail + 1))
  fi
  mv "$ST_DIST/$_tarball.bak" "$ST_DIST/$_tarball"

  mv "$ST_DIST/SHA256SUMS" "$ST_DIST/SHA256SUMS.bak"
  if st_run "$_tag" 0 >/dev/null 2>&1; then
    echo "FAIL missing-sums: a missing SHA256SUMS was accepted"
    _fail=$((_fail + 1))
  fi
  mv "$ST_DIST/SHA256SUMS.bak" "$ST_DIST/SHA256SUMS"

  # The create path carries the prerelease flag and both assets.
  : >"$ST_LOG"
  if _out=$(st_run "$_tag" 0 2>&1); then
    _log=$(cat "$ST_LOG")
    for _want in "release create $_tag" "--prerelease" "--title Tendies64 $_tag developer preview" \
      "$_tarball" "SHA256SUMS"; do
      if ! has "$_log" "$_want"; then
        echo "FAIL create: the gh create call lacks: $_want"
        _fail=$((_fail + 1))
      fi
    done
  else
    echo "FAIL create: the create path failed: $_out"
    _fail=$((_fail + 1))
  fi

  # The rerun path clobbers the upload and edits the prerelease.
  : >"$ST_LOG"
  if _out=$(st_run "$_tag" 1 2>&1); then
    _log=$(cat "$ST_LOG")
    for _want in "release upload $_tag" "--clobber" "release edit $_tag" "--prerelease"; do
      if ! has "$_log" "$_want"; then
        echo "FAIL rerun: the existing-release path lacks: $_want"
        _fail=$((_fail + 1))
      fi
    done
  else
    echo "FAIL rerun: the existing-release path failed: $_out"
    _fail=$((_fail + 1))
  fi

  # No gh invocation may select a stable or draft release.
  if grep -Eq -- '--(latest|draft)([^A-Za-z0-9_-]|$)' "$ST_LOG"; then
    echo "FAIL flags: a gh invocation carries a forbidden release flag"
    _fail=$((_fail + 1))
  fi

  # The generated notes carry the tarball basename and its digest.
  if [ ! -f "$ST_DIST/RELEASE-NOTES.md" ]; then
    echo "FAIL notes: RELEASE-NOTES.md was not written"
    _fail=$((_fail + 1))
  else
    _gen=$(cat "$ST_DIST/RELEASE-NOTES.md")
    if ! has "$_gen" "$_tarball"; then
      echo "FAIL notes: RELEASE-NOTES.md does not name the tarball"
      _fail=$((_fail + 1))
    fi
    if ! has "$_gen" "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"; then
      echo "FAIL notes: RELEASE-NOTES.md does not carry the tarball digest"
      _fail=$((_fail + 1))
    fi
  fi

  echo "publish-prerelease selftest: failures=$_fail"
  [ "$_fail" -eq 0 ]
}

case "${1:-}" in
  --selftest)
    [ $# -eq 1 ] || { echo "usage: sh scripts/release/publish-prerelease.sh [--selftest]" >&2; exit 2; }
    if selftest; then exit 0; else exit 1; fi
    ;;
  "")
    publish
    ;;
  *)
    echo "usage: sh scripts/release/publish-prerelease.sh [--selftest]" >&2
    exit 2
    ;;
esac
