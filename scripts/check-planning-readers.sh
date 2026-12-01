#!/bin/sh
# Planning-directory reader lint (Phase 13, plan 13-01, GATE-03).
#
# The planning directory holds working records. A gate script, tool, test or
# workflow that reads them by path stops working when GSD moves a completed
# phase, and a record of a later phase must never become a gate input. This lint
# rejects every new reader. The Phase 10-12 records live in the v1.2 archive and
# the Phase 05 records in the v1.0 archive; the closed qualifiers and two older
# checkers read those fixed archive paths, and the allowlist table below names
# exactly which file may name which archive. A later archive path needs a
# reviewed edit of that table.
#
# Rules (one finding line per violation, "RULE path:line: text"):
#   PLANNING-PHASES-SLASH     the planning directory token, a slash, then the
#                             word phases (a path written as one literal)
#   PLANNING-PHASES-SEGMENTS  the planning directory and the word phases as two
#                             quoted segments joined by a path operator
#   PLANNING-PHASES-COMMA     the same two quoted segments as a comma pair
#                             (a path-join call)
#   PLANNING-TREE-WALK        find, glob, rglob, walk, scandir, iterdir or
#                             listdir rooted at the planning directory
#   PLANNING-ARCHIVE-READ     a line naming the milestones archive of the
#                             planning directory in a file that is not on the
#                             allowlist, or an archive other than the one the
#                             table grants that file
# A glob that continues below the planning directory (a star then a further path
# part) also counts as a tree walk; a bare "dir/*" exclusion pattern does not.
# The three PHASES rules share one test: the planning token, up to 12 characters
# that are not name characters, then the word phases. The rule id only says
# which style of path writing was used.
#
# Exempt by exact path: tools/rights/pii-history-waivers.tsv (a history waiver
# list, never a reader). Whole-tree rights and PII scans read the planning
# directory path-independently and are not readers.
#
# Usage:
#   check-planning-readers.sh                  scan the tracked files of this repository
#   check-planning-readers.sh --root DIR       scan the files found below DIR
#   check-planning-readers.sh --selftest       five seeded styles and a clean control
#   check-planning-readers.sh --with-selftest  the scan, then the selftest
# Scanned: scripts tools tests core runner host fixtures .github and the root
# CMake files. Output: the findings and a final "planning-readers: files=N
# findings=M". Exit 0 clean, 1 findings or a failed selftest, 2 usage error or a
# scan that covered zero files. POSIX sh, grep, awk and xargs only.
set -eu
LC_ALL=C
export LC_ALL

SELF=$0
HERE=$(cd "$(dirname "$0")" && pwd -P)
REPO=$(cd "$HERE/.." && pwd -P)

# Patterns are assembled from fragments so that this file never matches itself.
_n1='plan'
_n2='ning'
PL="\\.${_n1}${_n2}"
PH='phas''es'
MS='mile''stones'
NONNAME='[^A-Za-z0-9]'
GENERIC="${PL}${NONNAME}{1,12}${PH}"
SLASH_RE="${PL}/+${PH}"
COMMA_RE="${PL}[\"'\`][[:space:]]*,[[:space:]]*[\"'\`]?${PH}"
WALK_RE="(^|[^A-Za-z0-9_])(find|glob|rglob|walk|scandir|iterdir|listdir)[^A-Za-z0-9_].*${PL}(/?([\"' )]|\$|\\*))"
GLOB_RE="${PL}/+[*?][^ |);\"']"
ARCHIVE_RE="${PL}${NONNAME}{1,12}${MS}"

EXEMPT_PATH='tools/rights/pii-history-waivers.tsv'

# Exact paths whose line builds a decoy path inside a temporary test tree to prove
# that the old live-phases location is ignored. They read nothing; the three
# PHASES rules skip them and nothing else. Literal; edit with review.
DECOY_OK='scripts/tests/test_rsp_evidence.py'

# The allowlist table: "path archive-name" per line. Literal; edit with review.
ALLOW='scripts/qualify-phase10.py v1.2-phases
scripts/qualify-phase11.py v1.2-phases
scripts/qualify-phase12.py v1.2-phases
scripts/check-consumer-literals.py v1.2-phases
scripts/check-api07-evaluation.sh v1.2-phases
scripts/check-rsp-evidence.py v1.0-phases
scripts/tests/test_rsp_evidence.py v1.0-phases'

usage() {
  echo "usage: check-planning-readers.sh [--root DIR | --selftest | --with-selftest]" >&2
  exit 2
}

# list_files ROOT MODE: relative paths in scope, one per line.
list_files() {
  _root=$1
  _mode=$2
  if [ "$_mode" = git ]; then
    git -C "$_root" ls-files
  else
    (cd "$_root" && find . -type f | sed 's|^\./||')
  fi | awk -v ex="$EXEMPT_PATH" '
    $0 == ex { next }
    /^(scripts|tools|tests|core|runner|host|fixtures|\.github)\// { print; next }
    /^[^\/]*(CMakeLists\.txt|\.cmake|CMakePresets\.json)$/ { print }'
}

# archive_of PATH: the archive name the table grants PATH, or empty.
archive_of() {
  printf '%s\n' "$ALLOW" | awk -v p="$1" '$1 == p { print $2; exit }'
}

# classify_phases LINE: the rule id of one line matching the generic test.
classify_phases() {
  if printf '%s\n' "$1" | grep -q -E "$SLASH_RE"; then
    echo PLANNING-PHASES-SLASH
  elif printf '%s\n' "$1" | grep -q -E "$COMMA_RE"; then
    echo PLANNING-PHASES-COMMA
  else
    echo PLANNING-PHASES-SEGMENTS
  fi
}

# scan ROOT MODE: print findings, then the summary line; sets nothing, returns
# 0 clean, 1 findings, 2 empty scan.
scan() {
  _root=$1
  _mode=$2
  _list=$(list_files "$_root" "$_mode")
  if [ -z "$_list" ]; then
    echo "planning-readers: no file to scan under the scanned directories" >&2
    return 2
  fi
  _files=$(printf '%s\n' "$_list" | wc -l | tr -d ' ')
  _out=$(mktemp "${TMPDIR:-/tmp}/planning-readers.XXXXXX")
  trap 'rm -f "$_out"' EXIT
  # One grep pass per pattern, over the whole file list; classify afterwards.
  for _tag in G W B A; do
    case $_tag in
      G) _re=$GENERIC ;;
      W) _re=$WALK_RE ;;
      B) _re=$GLOB_RE ;;
      A) _re=$ARCHIVE_RE ;;
    esac
    (cd "$_root" && printf '%s\n' "$_list" | tr '\n' '\0' \
      | xargs -0 grep -n -I -E -H -e "$_re" 2>/dev/null || true) \
      | sed "s/^/$_tag|/" >> "$_out"
  done
  _found=0
  _seen=$(mktemp "${TMPDIR:-/tmp}/planning-readers-seen.XXXXXX")
  while IFS= read -r _row; do
    _tag=${_row%%|*}
    _hit=${_row#*|}
    _path=${_hit%%:*}
    _rest=${_hit#*:}
    _lineno=${_rest%%:*}
    _text=${_rest#*:}
    _rule=
    if [ "$_tag" = G ]; then
      if printf '%s\n' "$DECOY_OK" | grep -q -F -x -e "$_path"; then
        continue
      fi
      _rule=$(classify_phases "$_text")
    elif [ "$_tag" = W ] || [ "$_tag" = B ]; then
      _rule=PLANNING-TREE-WALK
    else
      _grant=$(archive_of "$_path")
      if [ -n "$_grant" ] && printf '%s\n' "$_text" | grep -q -F "${MS}/${_grant}"; then
        continue
      fi
      _rule=PLANNING-ARCHIVE-READ
    fi
    _key="$_rule $_path:$_lineno"
    if grep -q -F -x -e "$_key" "$_seen" 2>/dev/null; then
      continue
    fi
    printf '%s\n' "$_key" >> "$_seen"
    printf '%s %s:%s: %s\n' "$_rule" "$_path" "$_lineno" "$_text"
    _found=$((_found + 1))
  done < "$_out"
  rm -f "$_out" "$_seen"
  trap - EXIT
  echo "planning-readers: files=$_files findings=$_found"
  [ "$_found" -eq 0 ]
}

SELF_FAIL=0

# case_run NAME EXPECT_RULE TEXT: one seed in its own tree; EXPECT_RULE "-"
# means the clean control. Prints exactly one line.
case_run() {
  _name=$1
  _want=$2
  _text=$3
  _dir=$(mktemp -d "${TMPDIR:-/tmp}/planning-readers-case.XXXXXX")
  mkdir -p "$_dir/scripts"
  printf '%s\n' "$_text" > "$_dir/scripts/seed.txt"
  _rc=0
  _res=$(sh "$SELF" --root "$_dir" 2>&1) || _rc=$?
  rm -rf "$_dir"
  if [ "$_want" = "-" ]; then
    if [ "$_rc" -eq 0 ]; then
      echo "control $_name: clean tree passes"
    else
      echo "control $_name: FAIL clean tree should pass (exit $_rc)"
      SELF_FAIL=$((SELF_FAIL + 1))
    fi
    return 0
  fi
  _ids=$(printf '%s\n' "$_res" | awk '/^PLANNING-/ { print $1 }' | sort -u | tr '\n' ' ')
  if [ "$_rc" -eq 1 ] && [ "$_ids" = "$_want " ]; then
    echo "seed $_name: $_want fired"
  else
    echo "seed $_name: FAIL expected only $_want (exit $_rc, rules: $_ids)"
    SELF_FAIL=$((SELF_FAIL + 1))
  fi
}

selftest() {
  _p=".${_n1}${_n2}"
  case_run slash PLANNING-PHASES-SLASH "cat $_p/${PH}/13-x/PLAN.md"
  case_run segments PLANNING-PHASES-SEGMENTS "base = root / \"$_p\" / \"${PH}\""
  case_run comma PLANNING-PHASES-COMMA "os.path.join(\"$_p\", \"${PH}\", name)"
  case_run walk PLANNING-TREE-WALK "find $_p -name '*.md'"
  case_run archive PLANNING-ARCHIVE-READ "cat $_p/${MS}/v9.9-phases/x/PIN.md"
  case_run clean - "cat docs/${PH}/readme.md and list the ${MS} of a release"
  echo "planning-readers selftest: failures=$SELF_FAIL"
  [ "$SELF_FAIL" -eq 0 ]
}

main() {
  case ${1-} in
    "")
      scan "$REPO" git
      ;;
    --root)
      [ $# -eq 2 ] || usage
      [ -d "$2" ] || usage
      scan "$(cd "$2" && pwd -P)" find
      ;;
    --selftest)
      [ $# -eq 1 ] || usage
      selftest
      ;;
    --with-selftest)
      [ $# -eq 1 ] || usage
      _rc=0
      scan "$REPO" git || _rc=$?
      selftest || _rc=1
      return "$_rc"
      ;;
    *)
      usage
      ;;
  esac
}

main "$@"
