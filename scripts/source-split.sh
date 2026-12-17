#!/bin/sh
# source-split.sh: report the added-line split between emulator source,
# verification (tests, fixtures and their checkers), docs and everything else.
#
# Usage: sh scripts/source-split.sh [GIT-RANGE]
#   GIT-RANGE defaults to the commits since the previous milestone tag when one
#   exists, otherwise HEAD. Examples:
#     sh scripts/source-split.sh origin/main..HEAD
#     sh scripts/source-split.sh --since=2026-12-15
#
# The split is context, not a verdict: it exists so a milestone close can say
# where the work went instead of guessing. Only the parent repository is counted;
# planning-submodule commits never appear in its numstat. Only added lines are counted, and
# merges are skipped. Paths are classified once, first match wins:
#   verification  fixtures/, tests/, core|runner|host|libretro|tools tests,
#                 scripts/check-*, scripts/qualify-*, scripts/*test*
#   docs          docs/, .planning/, *.md, README, LICENSE, NOTICE
#   source        core/, runner/, host/, libretro/, tools/ (not tests/checks)
#   other         everything else (CMake, presets, workflows, release scripts)
# Output: one line per class, then the totals and the verification:source ratio.
set -eu
LC_ALL=C
export LC_ALL

RANGE=${1:-HEAD}

if ! git rev-parse --git-dir >/dev/null 2>&1; then
  echo "source-split: not a git repository" >&2
  exit 2
fi

# numstat prints "<added> <deleted> <path>"; binary rows print "-".
git log --no-merges --numstat --format= "$RANGE" |
  awk '
    NF == 3 && $1 ~ /^[0-9]+$/ {
      added = $1 + 0
      path = $3
      if (path ~ /^(fixtures|tests|core\/tests|runner\/tests|host\/tests|libretro\/tests|tools\/.*\/tests)\// ||
          path ~ /^scripts\/check-/ || path ~ /^scripts\/qualify-/ ||
          (path ~ /^scripts\// && path ~ /test/)) {
        verification += added
      } else if (path ~ /^(docs\/|\.planning\/)/ || path ~ /\.md$/ ||
                 path ~ /(^|\/)(README|LICENSE|NOTICE)(\.|$)/) {
        docs += added
      } else if (path ~ /^(core\/|runner\/|host\/|libretro\/|tools\/)/) {
        source += added
      } else {
        other += added
      }
      total += added
    }
    END {
      printf "source       %8d\n", source
      printf "verification %8d\n", verification
      printf "docs         %8d\n", docs
      printf "other        %8d\n", other
      printf "total        %8d\n", total
      if (source > 0)
        printf "verification:source  %.2f:1\n", verification / source
      else
        printf "verification:source  n/a (no source lines)\n"
    }
  '
