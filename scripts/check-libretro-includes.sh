#!/bin/sh
# The Tendies64 libretro include/isolation guard (Phase 25, plan 25-01, D-24).
#
# A sibling of scripts/check-host-includes.sh for the separate libretro tree. The
# module is pure C99 on the installed package plus the vendored header: it may
# include only <tendies64/t64_machine.h>, a C99 standard header, the vendored
# "libretro.h" and quoted headers that exist under libretro/ or host/pump/ (plus
# the headless tests' independent "t64h_sha256.h" under host/tests). It must not
# include SDL, a host clock, a file-status header, dlopen or threads, and must not
# reach core/, runner/, tools/ or tests/ sources.
#
# Rules (one finding line per violation, "RULE path:line: text"):
#   LIBRETRO-INCLUDE      a #include that is not allowed (any other tendies64
#                         header, a ".."/absolute/computed/.c include, a private
#                         header, or a denied <time.h>/<sys/stat.h>/<dlfcn.h>/
#                         <pthread.h>)
#   LIBRETRO-SDL-INCLUDE  an <SDL3/...> include
#   LIBRETRO-SDL-IDENT    an SDL_ identifier in code (comments are stripped)
#   LIBRETRO-CMAKE        a line of libretro/CMakeLists.txt (comments stripped)
#                         with a directory-wide include_directories, CMAKE_SOURCE_DIR,
#                         a "../" path, or a core/runner/tools path, or an escaped/
#                         absolute tests/ path, except the explicit ../host/pump and
#                         ../../host/tests helpers. A project-relative tests/ path
#                         (the libretro project's own tests) is allowed.
#
# Usage:
#   check-libretro-includes.sh                scan the repository's libretro/
#   check-libretro-includes.sh --root DIR     scan the libretro tree at DIR
#   check-libretro-includes.sh --selftest     seeded cases in temporary copies
# Output: the findings and a final "libretro-includes: files=N findings=M".
# Exit 0 clean, 1 findings (or a failed selftest), 2 usage error or a scan that
# covered zero files. POSIX sh and awk only, no git needed.
set -eu
LC_ALL=C
export LC_ALL

# The C99 standard headers (ISO/IEC 9899:1999 section 4, clause 7).
STD_HEADERS='assert.h complex.h ctype.h errno.h fenv.h float.h inttypes.h iso646.h limits.h locale.h math.h setjmp.h signal.h stdarg.h stdbool.h stddef.h stdint.h stdio.h stdlib.h string.h tgmath.h time.h wchar.h wctype.h sys/stat.h'
# Headers the module must never reach even though some are standard.
DENY_INCLUDES='time.h sys/stat.h dlfcn.h pthread.h'
# Private repository headers the module must never include.
DENY_NAMES='t64_internal.h t64_test.h t64_sha256.h t64_facade.h t64_prefix.h t64_json.h t64_utf8.h t64_jsonw.h'

SELF=$0
HERE=$(cd "$(dirname "$0")" && pwd -P)
ROOT=$(cd "$HERE/.." && pwd -P)

usage() {
  echo "usage: check-libretro-includes.sh [--root DIR | --selftest]" >&2
  exit 2
}

# scan_source PARENT FILE HEADERS: print the findings of one C file. PARENT is the
# directory that contains the scanned libretro/ tree; FILE is a path below it;
# HEADERS is the space-separated basename list a quoted include may name.
# Exit 0 clean, 1 findings, 2 an awk failure.
scan_source() {
  _parent=$1
  _file=$2
  _headers=$3
  _rel=${_file#"$_parent"/}
  awk -v rel="$_rel" -v std="$STD_HEADERS" -v deny="$DENY_INCLUDES" \
    -v deny_names="$DENY_NAMES" -v headers="$_headers" '
    function bad(rule, n, text) { printf "%s %s:%d: %s\n", rule, rel, n, text; found++ }
    function basename(path) { sub(/^.*\//, "", path); return path }
    BEGIN {
      ns = split(std, s, " "); for (i = 1; i <= ns; i++) std_ok[s[i]] = 1
      nd = split(deny, d, " "); for (i = 1; i <= nd; i++) deny_ok[d[i]] = 1
      nn = split(deny_names, d2, " "); for (i = 1; i <= nn; i++) denied[d2[i]] = 1
      nh = split(headers, h, " "); for (i = 1; i <= nh; i++) if (h[i] != "") have_base[h[i]] = 1
      in_block = 0
    }
    /^[ \t]*#[ \t]*include/ && !in_block {
      inc = $0
      sub(/^[ \t]*#[ \t]*include[ \t]*/, "", inc)
      sub(/[ \t]*(\/\*.*|\/\/.*)?$/, "", inc)
      if (inc ~ /^<[^>]+>$/) {
        name = substr(inc, 2, length(inc) - 2)
        if (name ~ /^SDL3\//) {
          bad("LIBRETRO-SDL-INCLUDE", NR, $0)
        } else if (name ~ /^tendies64\//) {
          if (name != "tendies64/t64_machine.h") bad("LIBRETRO-INCLUDE", NR, $0)
        } else if (name in deny_ok) {
          bad("LIBRETRO-INCLUDE", NR, $0)
        } else if (name in std_ok) {
          # allowed
        } else {
          bad("LIBRETRO-INCLUDE", NR, $0)
        }
      } else if (inc ~ /^"[^"]+"$/) {
        name = substr(inc, 2, length(inc) - 2)
        base = basename(name)
        if (name ~ /\.\./ || name ~ /^\// || name ~ /\.c$/ || (base in denied)) {
          bad("LIBRETRO-INCLUDE", NR, $0)
        } else if (name ~ /(^|\/)(core|runner|tools|tests)\//) {
          bad("LIBRETRO-INCLUDE", NR, $0)
        } else if (base in have_base) {
          # allowed
        } else {
          bad("LIBRETRO-INCLUDE", NR, $0)
        }
      } else {
        bad("LIBRETRO-INCLUDE", NR, $0)
      }
    }
    {
      code = ""
      rest = $0
      while (rest != "") {
        if (in_block) {
          p = index(rest, "*/")
          if (p == 0) { rest = ""; break }
          rest = substr(rest, p + 2); in_block = 0
        } else {
          a = index(rest, "/*"); b = index(rest, "//")
          if (b > 0 && (a == 0 || b < a)) { code = code substr(rest, 1, b - 1); rest = ""; break }
          if (a > 0) { code = code substr(rest, 1, a - 1); rest = substr(rest, a + 2); in_block = 1 }
          else { code = code rest; rest = "" }
        }
      }
      if (code !~ /^[ \t]*#[ \t]*include/ && code ~ /(^|[^A-Za-z0-9_])SDL_[A-Za-z0-9_]/) {
        bad("LIBRETRO-SDL-IDENT", NR, $0)
      }
    }
    END { exit found ? 1 : 0 }
  ' "$_file"
}

# scan_cmake PARENT FILE: print LIBRETRO-CMAKE findings of the module's CMake file,
# after stripping comments (a "#" starts a comment; the file carries no quoted "#").
scan_cmake() {
  _parent=$1
  _file=$2
  awk -v rel="${_file#"$_parent"/}" '
    {
      line = $0
      sub(/#.*/, "", line)
      allowed = (line ~ /\.\.\/host\/pump/ ||
                 line ~ /\.\.\/\.\.\/host\/tests\/t64h_sha256\.c/ ||
                 line ~ /\.\.\/\.\.\/host\/tests/)
      if (allowed) next
      hit = 0
      if (tolower(line) ~ /(^|[^a-z_])include_directories[ \t]*\(/ && tolower(line) !~ /target_include_directories/) hit = 1
      if (line ~ /CMAKE_SOURCE_DIR/) hit = 1
      if (line ~ /\.\.\//) hit = 1
      if (line ~ /(^|[^A-Za-z0-9_.])(core|runner|tools)\//) hit = 1
      if (line ~ /\.\.\/tests\// || line ~ /(^|[^A-Za-z0-9_.])\/tests\//) hit = 1
      if (hit) { printf "LIBRETRO-CMAKE %s:%d: %s\n", rel, NR, $0; found++ }
    }
    END { exit found ? 1 : 0 }
  ' "$_file"
}

# scan DIR: DIR is a libretro tree (it holds *.c, *.h, CMakeLists.txt and tests/).
# Print findings and the summary; return 0 clean, 1 findings, 2 when nothing was scanned.
scan() {
  _dir=$(cd "$1" 2>/dev/null && pwd -P) || { echo "libretro-includes: not a directory: $1" >&2; return 2; }
  _parent=$(cd "$_dir/.." && pwd -P)
  _tmp=$(mktemp "${TMPDIR:-/tmp}/t64libretro.XXXXXX")
  _list=$(mktemp "${TMPDIR:-/tmp}/t64libretro-list.XXXXXX")
  : > "$_list"
  find "$_dir" -maxdepth 1 -type f \( -name '*.c' -o -name '*.h' \) | sort >> "$_list"
  if [ -d "$_dir/tests" ]; then
    find "$_dir/tests" -maxdepth 1 -type f -name '*.c' | sort >> "$_list"
  fi
  if [ -f "$_dir/CMakeLists.txt" ]; then
    printf '%s\n' "$_dir/CMakeLists.txt" >> "$_list"
  fi
  _files=$(wc -l < "$_list" | tr -d ' ')
  if [ "$_files" -eq 0 ]; then
    rm -f "$_tmp" "$_list"
    echo "libretro-includes: no libretro file to scan under $_dir" >&2
    return 2
  fi
  _headers=$(find "$_dir" -maxdepth 1 -type f -name '*.h' -exec basename {} \; | sort | tr '\n' ' ')
  if [ -d "$_parent/host/pump" ]; then
    _headers="$_headers$(find "$_parent/host/pump" -maxdepth 1 -type f -name '*.h' -exec basename {} \; | sort | tr '\n' ' ')"
  fi
  _headers="$_headers t64h_sha256.h"
  while IFS= read -r _f; do
    _rc=0
    case $_f in
      *.c | *.h) scan_source "$_parent" "$_f" "$_headers" >> "$_tmp" || _rc=$? ;;
      *) scan_cmake "$_parent" "$_f" >> "$_tmp" || _rc=$? ;;
    esac
    if [ "$_rc" -gt 1 ]; then
      rm -f "$_tmp" "$_list"
      echo "libretro-includes: the scanner failed on $_f (exit $_rc)" >&2
      return 2
    fi
  done < "$_list"
  _n=$(wc -l < "$_tmp" | tr -d ' ')
  cat "$_tmp"
  rm -f "$_tmp" "$_list"
  echo "libretro-includes: files=$_files findings=$_n"
  [ "$_n" -eq 0 ]
}

SELF_FAIL=0

# seed NAME EXPECT SUBPATH ACTION TEXT WANT: copy the committed libretro/ into a
# fresh tree, apply ACTION (append to SUBPATH, or write SUBPATH new), scan it and
# require the outcome: clean, or a finding line starting with WANT.
seed() {
  _name=$1
  _expect=$2
  _sub=$3
  _action=$4
  _text=$5
  _want=${6:-}
  _tree="$SELF_TMP/$_name"
  mkdir -p "$_tree/libretro"
  cp -R "$ROOT/libretro/." "$_tree/libretro/"
  # The module's allowed quoted includes name host/pump headers; seed them so the
  # copy has the same header roots as the real tree.
  if [ -d "$ROOT/host/pump" ]; then
    mkdir -p "$_tree/host/pump"
    cp "$ROOT"/host/pump/*.h "$_tree/host/pump/" 2>/dev/null || :
  fi
  case "$_action" in
    append) printf '%s\n' "$_text" >> "$_tree/libretro/$_sub" ;;
    create) printf '%s\n' "$_text" > "$_tree/libretro/$_sub" ;;
    none) : ;;
  esac
  _rc=0
  scan "$_tree/libretro" > "$_tree/out.txt" 2> "$_tree/err.txt" || _rc=$?
  case "$_expect" in
    clean)
      if [ "$_rc" -eq 0 ]; then
        echo "selftest ok: $_name is accepted"
      else
        echo "selftest FAIL: $_name should be accepted (exit $_rc)"
        cat "$_tree/out.txt"
        SELF_FAIL=$((SELF_FAIL + 1))
      fi
      ;;
    fail)
      if [ "$_rc" -eq 1 ] && grep -q "^$_want" "$_tree/out.txt"; then
        echo "selftest ok: $_name reports $_want"
      else
        echo "selftest FAIL: $_name should report $_want (exit $_rc)"
        cat "$_tree/out.txt"
        SELF_FAIL=$((SELF_FAIL + 1))
      fi
      ;;
  esac
}

selftest() {
  [ -d "$ROOT/libretro" ] || { echo "libretro-includes: no libretro/ to seed from" >&2; exit 2; }
  SELF_TMP=$(mktemp -d "${TMPDIR:-/tmp}/t64libretro-self.XXXXXX")
  trap 'rm -rf "$SELF_TMP"' EXIT
  _c=t64_libretro.c
  _t=tests/t64_libretro_test.c
  # One seed per rule, each reported with its own rule id.
  seed seeded-sdl-include fail "$_c" append '#include <SDL3/SDL.h>' 'LIBRETRO-SDL-INCLUDE libretro/t64_libretro.c:'
  seed seeded-sdl-ident fail "$_c" append 'static int shell_flag = SDL_INIT_VIDEO;' 'LIBRETRO-SDL-IDENT libretro/t64_libretro.c:'
  seed seeded-time-include fail "$_c" append '#include <time.h>' 'LIBRETRO-INCLUDE libretro/t64_libretro.c:'
  seed seeded-file-include fail "$_c" append '#include <sys/stat.h>' 'LIBRETRO-INCLUDE libretro/t64_libretro.c:'
  seed seeded-dlopen-include fail "$_c" append '#include <dlfcn.h>' 'LIBRETRO-INCLUDE libretro/t64_libretro.c:'
  seed seeded-pthread-include fail "$_c" append '#include <pthread.h>' 'LIBRETRO-INCLUDE libretro/t64_libretro.c:'
  seed seeded-other-tendies64 fail "$_c" append '#include <tendies64/t64_facade.h>' 'LIBRETRO-INCLUDE libretro/t64_libretro.c:'
  seed seeded-posix-header fail "$_c" append '#include <unistd.h>' 'LIBRETRO-INCLUDE libretro/t64_libretro.c:'
  seed seeded-computed-include fail "$_c" append '#include T64_HEADER' 'LIBRETRO-INCLUDE libretro/t64_libretro.c:'
  seed seeded-dotdot-core fail "$_c" append '#include "../core/t64_internal.h"' 'LIBRETRO-INCLUDE libretro/t64_libretro.c:'
  seed seeded-private-header fail "$_c" append '#include "t64_internal.h"' 'LIBRETRO-INCLUDE libretro/t64_libretro.c:'
  seed seeded-other-tests fail "$_t" append '#include "../host/tests/t64h_tests.h"' 'LIBRETRO-INCLUDE libretro/tests/t64_libretro_test.c:'
  seed seeded-cmake-include-directories fail CMakeLists.txt append 'include_directories(/somewhere)' 'LIBRETRO-CMAKE libretro/CMakeLists.txt:'
  seed seeded-cmake-core-path fail CMakeLists.txt append 'target_include_directories(x PRIVATE core/include)' 'LIBRETRO-CMAKE libretro/CMakeLists.txt:'
  seed seeded-cmake-dotdot fail CMakeLists.txt append 'add_subdirectory(../core core)' 'LIBRETRO-CMAKE libretro/CMakeLists.txt:'
  seed seeded-cmake-source-dir fail CMakeLists.txt append 'target_include_directories(x PRIVATE ${CMAKE_SOURCE_DIR}/x)' 'LIBRETRO-CMAKE libretro/CMakeLists.txt:'
  # Clean controls: the committed tree, the accepted test-only SHA helper, and a
  # comment that names forbidden things without including them.
  seed clean-committed clean "$_c" none ''
  seed clean-sha-helper clean "$_t" append '#include "t64h_sha256.h"' ''
  seed clean-comment-names-sdl clean "$_c" append '/* SDL_Init, <SDL3/SDL.h>, <time.h> and "../core/x.h" are forbidden here */
// SDL_Quit is the frontend'"'"'s job' ''
  seed clean-cmake-project-relative-tests clean CMakeLists.txt append 'target_sources(t64_libretro_tests PRIVATE tests/t64_libretro_leak.c)' ''
  # A scan that covers no file is an error, never a pass.
  _empty="$SELF_TMP/empty"
  mkdir -p "$_empty/libretro"
  _rc=0
  scan "$_empty/libretro" > /dev/null 2>&1 || _rc=$?
  if [ "$_rc" -eq 2 ]; then
    echo "selftest ok: an empty scan is an error"
  else
    echo "selftest FAIL: an empty scan should exit 2 (exit $_rc)"
    SELF_FAIL=$((SELF_FAIL + 1))
  fi
  echo "libretro-includes selftest: failures=$SELF_FAIL"
  [ "$SELF_FAIL" -eq 0 ]
}

case "${1:-}" in
  "") scan "$ROOT/libretro" ;;
  --selftest)
    [ $# -eq 1 ] || usage
    selftest
    ;;
  --root)
    [ $# -eq 2 ] || usage
    [ -d "$2" ] || { echo "libretro-includes: not a directory: $2" >&2; exit 2; }
    scan "$2"
    ;;
  *) usage ;;
esac
