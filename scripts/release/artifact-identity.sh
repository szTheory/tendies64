#!/bin/sh
# Read the exact release identity from a packaged Linux developer-preview
# artifact (Phase 20, plan 20-03, REL-06).
#
#   sh scripts/release/artifact-identity.sh TARBALL [REPO_ROOT]
#   sh scripts/release/artifact-identity.sh --selftest
#
# The script checks the ten-entry inventory, verifies the packaged
# SHA256SUMS, and prints the artifact, host binary, demo ROM and core build
# identities in a fixed, portable order. Values are read from the tarball; no
# identity is retyped. It prints only repo-relative/portable text and never an
# absolute path.
#
# Keys printed, in this order:
#   artifact_name artifact_sha256 artifact_size host_binary_sha256
#   demo_sha256 demo_size core_build_id
set -eu
LC_ALL=C
export LC_ALL

usage() {
  echo "usage: artifact-identity.sh TARBALL [REPO_ROOT]" >&2
  exit 2
}

die() {
  echo "artifact-identity: $*" >&2
  exit 1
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

sha256_check() {
  if command -v sha256sum >/dev/null 2>&1; then
    (cd "$1" && sha256sum -c SHA256SUMS >/dev/null)
  elif command -v shasum >/dev/null 2>&1; then
    (cd "$1" && shasum -a 256 -c SHA256SUMS >/dev/null)
  else
    die 'sha256sum or shasum is required'
  fi
}

file_size() {
  wc -c < "$1" | tr -d '[:space:]'
}

# core_build_id BINARY: exactly one anchored t64-build-v1-<64 hex> line.
core_build_id() {
  strings -a "$1" | awk '
    /^t64-build-v1-/ {
      v = $0
      sub(/^t64-build-v1-/, "", v)
      if (length(v) == 64 && v ~ /^[0-9a-f]+$/) { n++; id = $0 }
    }
    END { if (n == 1) { print id } else { exit 1 } }'
}

identity() {
  _tarball=$1
  _repo_root=${2:-}
  [ -n "$_tarball" ] || usage
  [ -f "$_tarball" ] || die "not a regular file: $_tarball"
  [ -r "$_tarball" ] || die "not readable: $_tarball"
  need tar
  need mktemp
  need strings

  if [ -n "$_repo_root" ] && [ -d "$_repo_root/build/release" ]; then
    _verify_root=$_repo_root/build/release/verify
  else
    _verify_root=$(dirname "$_tarball")/verify
  fi
  mkdir -p "$_verify_root"
  _work=$(mktemp -d "$_verify_root/tmp.XXXXXX") || die "mktemp failed"
  trap 'rm -rf "$_work"' EXIT INT TERM HUP

  tar -tzf "$_tarball" > "$_work/list.txt" || die "cannot list the tarball"
  grep -q '^/' "$_work/list.txt" && die "the tarball has an absolute entry"
  grep -Eq '(^|/)\.\.(/|$)' "$_work/list.txt" && die "the tarball has a dot-dot entry"
  LC_ALL=C sort "$_work/list.txt" > "$_work/list.sorted"
  cat > "$_work/expected.txt" <<'EOF'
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
  LC_ALL=C sort "$_work/expected.txt" > "$_work/expected.sorted"
  cmp -s "$_work/list.sorted" "$_work/expected.sorted" ||
    die "the tarball inventory differs from the expected ten entries"

  tar -xzf "$_tarball" -C "$_work" || die "cannot extract the tarball"
  _art=$_work/tendies64-preview
  [ -d "$_art" ] || die "the extracted artifact directory is missing"
  for _f in LICENSE NOTICE README.md SHA256SUMS check-retail-boot.sh demo.z64 run-tendies64.sh t64-retail-probe t64h_sdl; do
    [ -f "$_art/$_f" ] || die "the extracted artifact is missing $_f"
  done

  sha256_check "$_art" || die "SHA256SUMS does not verify inside the artifact"

  _core=$(core_build_id "$_art/t64h_sdl") ||
    die "t64h_sdl does not contain exactly one t64-build-v1-<64 hex> identity"

  printf 'artifact_name: %s\n' "$(basename "$_tarball")"
  printf 'artifact_sha256: %s\n' "$(sha256_file "$_tarball")"
  printf 'artifact_size: %s\n' "$(file_size "$_tarball")"
  printf 'host_binary_sha256: %s\n' "$(sha256_file "$_art/t64h_sdl")"
  printf 'demo_sha256: %s\n' "$(sha256_file "$_art/demo.z64")"
  printf 'demo_size: %s\n' "$(file_size "$_art/demo.z64")"
  printf 'core_build_id: %s\n' "$_core"
}

# make_fake NAME CORE_LINE: build a fake artifact tarball under $ST and echo
# its path. CORE_LINE is written into the text t64h_sdl.
make_fake() {
  _name=$1
  _core_line=$2
  _root=$ST/$_name
  _stage=$_root/tendies64-preview
  mkdir -p "$_stage"
  printf 'fake license\n' > "$_stage/LICENSE"
  printf 'fake notice\n' > "$_stage/NOTICE"
  printf 'fake readme\n' > "$_stage/README.md"
  printf 'fake demo rom payload\n' > "$_stage/demo.z64"
  printf '#!/bin/sh\nexit 0\n' > "$_stage/run-tendies64.sh"
  printf '#!/bin/sh\nexit 0\n' > "$_stage/check-retail-boot.sh"
  printf 'fake probe binary\n' > "$_stage/t64-retail-probe"
  printf 'compiled-in fact and more text\n%s\n' "$_core_line" > "$_stage/t64h_sdl"
  : > "$_stage/SHA256SUMS"
  for _f in LICENSE NOTICE README.md check-retail-boot.sh demo.z64 run-tendies64.sh t64-retail-probe t64h_sdl; do
    printf '%s  %s\n' "$(sha256_file "$_stage/$_f")" "$_f" >> "$_stage/SHA256SUMS"
  done
  (cd "$_root" && tar -czf "$_root/$_name.tar.gz" tendies64-preview >/dev/null) ||
    die "cannot create the fake tarball"
  printf '%s\n' "$_root/$_name.tar.gz"
}

selftest() {
  ST=$(mktemp -d "${TMPDIR:-/tmp}/artifact-identity.XXXXXX") || die "mktemp failed"
  trap 'rm -rf "$ST"' EXIT INT TERM HUP

  _hex=0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef
  _good=$(make_fake good "t64-build-v1-$_hex")
  _out=$ST/good.out
  ( identity "$_good" "" ) > "$_out" 2> "$ST/good.err" || {
    cat "$ST/good.err" >&2
    die "selftest: the good fake tarball did not pass"
  }

  _bad_keys=""
  for _k in artifact_name artifact_sha256 artifact_size host_binary_sha256 \
    demo_sha256 demo_size core_build_id; do
    grep -q "^$_k: " "$_out" || _bad_keys="$_bad_keys $_k"
  done
  [ -z "$_bad_keys" ] || die "selftest: missing key(s) in output:$_bad_keys"

  _asha=$(sed -n 's/^artifact_sha256: //p' "$_out")
  [ "${#_asha}" -eq 64 ] || die "selftest: artifact digest is not 64 hex characters"
  case $_asha in *[!0-9a-f]*) die "selftest: artifact digest is not lowercase hex" ;; esac

  _dsha=$(sed -n 's/^demo_sha256: //p' "$_out")
  [ "${#_dsha}" -eq 64 ] || die "selftest: demo digest is not 64 hex characters"
  _dsize=$(sed -n 's/^demo_size: //p' "$_out")
  [ -n "$_dsize" ] || die "selftest: demo size was not printed"

  _cid=$(sed -n 's/^core_build_id: //p' "$_out")
  [ "$_cid" = "t64-build-v1-$_hex" ] ||
    die "selftest: core build id was not read correctly: $_cid"

  _bad=$(make_fake bad "no compiled-in identity here")
  if ( identity "$_bad" "" ) > "$ST/bad.out" 2> "$ST/bad.err"; then
    die "selftest: the negative fake tarball was accepted"
  fi

  echo "artifact-identity selftest: ok"
}

case "${1:-}" in
  --selftest) selftest ;;
  "") usage ;;
  *) identity "$@" ;;
esac
