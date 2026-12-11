#!/bin/sh
# Commit planning artifacts in the private .planning submodule and update the
# public superproject's pointer.
#
#   sh scripts/planning-commit.sh "docs(22): ..."
#
# The superproject sets commit_docs=false, so GSD writes planning files but does
# not commit them. Run this after a planning step. It commits and pushes inside
# .planning, then commits the updated gitlink in the superproject. It does not
# push the superproject.
set -eu
LC_ALL=C
export LC_ALL

ROOT=$(CDPATH= cd "$(dirname "$0")/.." && pwd -P)
MSG=${1:-"docs: update planning"}
[ -n "$MSG" ] || { echo "usage: sh scripts/planning-commit.sh MESSAGE" >&2; exit 2; }
[ -d "$ROOT/.planning" ] || { echo "planning-commit: .planning is missing" >&2; exit 2; }
[ -e "$ROOT/.planning/.git" ] ||
  { echo "planning-commit: .planning is not an initialized submodule (run git submodule update --init)" >&2; exit 2; }

cd "$ROOT/.planning"
if ! git diff --quiet || ! git diff --cached --quiet ||
  [ -n "$(git ls-files --others --exclude-standard)" ]; then
  git add -A
  git commit -m "$MSG"
  git push origin HEAD
else
  echo "planning-commit: no planning changes"
fi

cd "$ROOT"
git add .planning
if ! git diff --cached --quiet; then
  git commit -m "chore(planning): $MSG"
else
  echo "planning-commit: pointer unchanged"
fi
