#!/bin/sh
# Throwaway ABI 1.1 seed (Phase 13, plan 13-07, API-08). POSIX sh.
#
#   sh scripts/abi11-scratch-seed.sh DIR
#
# Builds a scratch copy of HEAD in DIR (which must be a new directory below
# build/) as if the ABI minor 1 amendment had been made, following the order of
# docs/abi/FREEZE-CANDIDATE.md: bump the header minor and the package version,
# regenerate the layout golden, add ONE dated amendment row first, build and
# install, then freeze --write. The copy is a history-free git repository, so a
# test that needs history fails there for that reason alone and not because of
# the ABI. Nothing is written outside DIR; the read-only build inputs (the
# fixtures and the pinned Binutils install tree) are copied, never linked.
#
# Set ABI11_SEED_OVERLAY=1 to overlay the working-tree edits of tracked files on
# the HEAD copy, so a change can be proven in the seed before it is committed.
#
# The only line printed on success is "seed ready". The step logs are kept in
# DIR/seed-logs/. The tests then run with
#   ctest --test-dir DIR/build/gate -R <names>
set -eu

if [ "$#" -ne 1 ]; then
  echo "usage: sh scripts/abi11-scratch-seed.sh DIR (a new directory below build/)" >&2
  exit 2
fi
DIR=$1
ROOT=$(git rev-parse --show-toplevel)
cd "$ROOT"
case "$DIR" in
  /*|*..*|"") echo "seed: DIR must be a relative path below build/ without .." >&2; exit 2 ;;
  build/?*) ;;
  *) echo "seed: DIR must be below build/" >&2; exit 2 ;;
esac
if [ -e "$DIR" ]; then
  echo "seed: $DIR already exists; use a new directory" >&2
  exit 2
fi
for input in build/fixtures build/tools/install build/tools/qualified-host-tools.json; do
  if [ ! -e "$input" ]; then
    echo "seed: missing build input $input" >&2
    exit 2
  fi
done

mkdir -p "$DIR/seed-logs"
LOGS="$ROOT/$DIR/seed-logs"
fail() {
  echo "seed failed at $1; see $DIR/seed-logs/$1.log" >&2
  exit 1
}

# 1. history-free copy of HEAD (plus, on request, the working-tree edits).
git archive --format=tar HEAD | tar -xf - -C "$DIR"
if [ "${ABI11_SEED_OVERLAY:-0}" = 1 ]; then
  git diff --name-only -z HEAD | tar --null -T - -cf - | tar -xf - -C "$DIR"
fi

# 2. read-only build inputs, copied.
mkdir -p "$DIR/build/tools"
cp -R build/fixtures "$DIR/build/fixtures"
cp -R build/tools/install "$DIR/build/tools/install"
cp build/tools/qualified-host-tools.json "$DIR/build/tools/qualified-host-tools.json"

cd "$DIR"
git init -q . >"$LOGS/git-init.log" 2>&1 || fail git-init
git -c user.name=seed -c user.email=seed@example.invalid add -A >>"$LOGS/git-init.log" 2>&1 || fail git-init
git -c user.name=seed -c user.email=seed@example.invalid -c commit.gpgsign=false \
  commit -q --no-verify -m "scratch seed" >>"$LOGS/git-init.log" 2>&1 || fail git-init

# 3. the minor bump, in the order of the amendment procedure.
HEADER=core/include/tendies64/t64_machine.h
sed 's/^#define T64_ABI_VERSION_MINOR UINT32_C(0)$/#define T64_ABI_VERSION_MINOR UINT32_C(1)/' \
  "$HEADER" >"$LOGS/header.new"
cmp -s "$HEADER" "$LOGS/header.new" && { echo "seed: minor define not found" >&2; exit 1; }
cp "$LOGS/header.new" "$HEADER"
sed 's/VERSION 1\.0\.0 COMPATIBILITY SameMajorVersion/VERSION 1.1.0 COMPATIBILITY SameMajorVersion/' \
  core/CMakeLists.txt >"$LOGS/cmakelists.new"
cmp -s core/CMakeLists.txt "$LOGS/cmakelists.new" && { echo "seed: package version not found" >&2; exit 1; }
cp "$LOGS/cmakelists.new" core/CMakeLists.txt
python3 -B scripts/check-abi.py layout --write docs/abi/layout.c >"$LOGS/layout.log" 2>&1 || fail layout

# The dated row comes before the build and the freeze write (the write counts rows).
TODAY=$(date +%Y-%m-%d)
printf '| %s | scratch seed | scratch seed | scratch seed | scratch seed | 1.1 |\n' "$TODAY" \
  >"$LOGS/row.txt"
awk -v row="$(cat "$LOGS/row.txt")" '
  { print }
  /^\|------\|--------\|--------\|-----------------\|--------------------\|-----------\|$/ && !done { print row; done = 1 }
' docs/abi/FREEZE-CANDIDATE.md >"$LOGS/record.new"
grep -q '^| [0-9][0-9][0-9][0-9]-[0-9][0-9]-[0-9][0-9] |' "$LOGS/record.new" || { echo "seed: amendment table not found" >&2; exit 1; }
cp "$LOGS/record.new" docs/abi/FREEZE-CANDIDATE.md

# 4. configure, build, install (the install.setup fixture), then freeze --write.
cmake --preset gate >"$LOGS/configure.log" 2>&1 || fail configure
cmake --build --preset gate >"$LOGS/build.log" 2>&1 || fail build
ctest --test-dir build/gate --no-tests=error -R '^install\.setup$' >"$LOGS/install.log" 2>&1 || fail install
python3 -B scripts/check-abi.py freeze --record docs/abi/FREEZE-CANDIDATE.md \
  --prefix "build/gate/install-check/moved prefix" --write >"$LOGS/freeze.log" 2>&1 || fail freeze
echo "seed ready"
