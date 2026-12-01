#!/bin/sh
# Tendies64 preflight for every v1.3 phase (Phase 13, plan 13-02, GATE-06). POSIX sh.
# One scripted local check, cited by every v1.3 plan, that replays the earlier
# phases' lessons in seconds before a long gate or a push. It descends from the
# frozen per-phase preflights (kept as they are because closed qualifiers require
# them) with these deltas: no phase literal (the phase directory is an option), one
# regex file, a label step over every later phase block, a guards step that adds
# the reader lint, the no-HLE check, the mutant anchors and the plan lint, and
# bounded Docker and gh calls.
#
#   sh scripts/preflight.sh [--phase-dir DIR] [--no-replay] [--base REF]
#   sh scripts/preflight.sh --selftest
#
#   --phase-dir DIR  the phase directory the plan lint reads (a lint argument,
#                    never a literal of this script)
#   --no-replay      skip the post-Gate replay (for a plan that changes no
#                    retained-evidence producer); the reason is printed
#   --base REF       the commit the linux-compile step compares against
#                    (default: git merge-base HEAD origin/main)
#   --selftest       stub docker and gh engines that never answer; needs no build
#
# Steps, cheap first, each printing "[preflight] NAME ok (Ns)" or
# "[preflight] NAME FAILED" (exit 1); a step that could not run on this host
# prints "[preflight] NAME SKIP (reason)", is counted, and is never "ok":
#   oracle-authority  the owner-gated oracle request check, read-only
#   ctest-counts      every row of scripts/preflight-regexes.txt: ctest -N -R count
#                     against the expected count
#   guards            the reader lint, the no-HLE check, the mutant anchors, the
#                     earlier grep and codemod guards and, with --phase-dir, the
#                     plan lint; each with the arguments its CTest registration uses
#   host-load         the 1-minute load average; WARN above 8, never fails
#   head-ci           hosted ci.yml result of origin/main (F-107 lesson); fails only
#                     on a completed failure; gh silent or unreachable is "unknown"
#   timeout-audit     every registered TIMEOUT against 3.5 times the recorded
#                     native seconds (F-108); an explicit COST is held to 2 times
#   pii               scripts/pii-scan.sh --tree, and --range origin/main..HEAD
#   digest-sweep      scripts/digest-sweep.py over the recorded "Sweep base" of
#                     docs/evidence/phase13-bases.txt and the working tree, with every id of
#                     docs/abi/provisional-profiles.txt as a head-only id: 0 differences
#                     (every earlier id keeps its digests). No recorded base is a skip only
#                     when no core, runner or fixtures file differs from HEAD, else a failure;
#                     --no-replay does not skip it
#   linux-compile     the gate compile units rerun with the Ubuntu cc of the act
#                     image already on disk (F-102), only when a C change exists;
#                     docker absent, silent or the image not on disk is a SKIP, never
#                     a pull; a compile error still fails
#   ucode-linux-preprocess  when fixtures/ucode or scripts/build-ucode.sh changed since BASE, the three
#                     microcode sources preprocessed in the act image (no network) and on the host,
#                     whitespace-normalised and compared; prints ok, mismatch or SKIP, never the text
#   labels            for every PHASEnn_TESTS block of scripts/check-test-inventory.sh
#                     with nn at least 13, the tests of ctest -N -L phasenn against the
#                     block names
#   cheap             the cheap-first ABI, install, API-04, host, API-07 and title
#                     oracle CTest names, run when the regex matches a name
#   post-gate-replay  the ci.yml run lines after Gate, replayed against the local
#                     build with a fresh run id (F-107, F-113); run it on a clean tree
# then "[preflight] summary:" lines, "[preflight] total Ns" and "[preflight] PASS"
# (or "[preflight] PASS (N skip)").
#
# Docker bound: every docker, docker-image and gh call goes through
# scripts/bounded-run.py with process-group kill. The quick probes share one
# 15 s deadline; the compile container prints a heartbeat line every 2 s from inside
# the container, so 15 s of SILENCE (not 15 s of runtime) means a hung engine.
#
# Environment: T64_PREFLIGHT_REGEXES names an alternative regex file (the mismatch
# control). T64_PF_SELFTEST_BOUND shortens the bound and is honored only while
# --selftest runs. Exit codes: 0 pass, 1 a step failed, 2 usage or build/gate not
# configured.
set -eu
LC_ALL=C
export LC_ALL

ROOT=$(cd "$(dirname "$0")/.." && pwd -P)
cd "$ROOT"

REGEXES=${T64_PREFLIGHT_REGEXES:-scripts/preflight-regexes.txt}
PF_WORK=build/preflight
PF_CHEAP_REGEX='^(repo\.abi|install\.|api04\.|repo\.host|repo\.api07|harness\.title-oracle)'
PF_ACT_IMAGE=ghcr.io/catthehacker/ubuntu:act-24.04
PF_REPLAY_JOB=gate-macos
PF_REPLAY_FIRST="Run authored audio qualification records"
PF_REPLAY_LAST="PII scan authored Phase 9 evidence"
PF_DOCKER_BOUND=15
PF_COMPILE_DEADLINE=900
PF_NO_REPLAY=0
PF_BASE=
PF_PHASE_DIR=
PF_SELFTEST=0
PF_SKIPS=0

usage() {
  echo "usage: sh scripts/preflight.sh [--phase-dir DIR] [--no-replay] [--base REF] | --selftest" >&2
  exit 2
}

while [ "$#" -gt 0 ]; do
  case $1 in
    --no-replay) PF_NO_REPLAY=1 ;;
    --selftest) PF_SELFTEST=1 ;;
    --phase-dir)
      [ "$#" -ge 2 ] || usage
      PF_PHASE_DIR=$2
      shift
      ;;
    --base)
      [ "$#" -ge 2 ] || usage
      PF_BASE=$2
      shift
      ;;
    *) usage ;;
  esac
  shift
done

# The effective bound: the constant above, shortened only by the selftest.
PF_BOUND=$PF_DOCKER_BOUND
if [ "$PF_SELFTEST" -eq 1 ] && [ -n "${T64_PF_SELFTEST_BOUND:-}" ]; then
  PF_BOUND=$T64_PF_SELFTEST_BOUND
fi

if [ -n "$PF_BASE" ] && ! git rev-parse --verify -q "$PF_BASE^{commit}" >/dev/null 2>&1; then
  echo "[preflight] --base is not a commit: $PF_BASE" >&2
  exit 2
fi

if [ "$PF_SELFTEST" -eq 0 ] && [ ! -f build/gate/CTestTestfile.cmake ]; then
  echo "[preflight] build/gate is not configured (no build/gate/CTestTestfile.cmake): run cmake --preset gate and cmake --build --preset gate first" >&2
  exit 2
fi

PF_T0=$(date +%s)
PF_PREV=$PF_T0
PF_SUM=0
PF_STEPS=""
PF_SKIPPED=0

# step NAME CMD...: run CMD, print "[preflight] NAME ok (Ns)" or "[preflight] NAME FAILED".
# A command that set PF_SKIPPED=1 printed its own SKIP line; the step then prints no ok.
# The command's output is never piped, so its exit status is the step status.
step() {
  _pf_name=$1
  shift
  PF_SKIPPED=0
  if "$@"; then
    :
  else
    echo "[preflight] $_pf_name FAILED"
    exit 1
  fi
  _pf_now=$(date +%s)
  _pf_dt=$((_pf_now - PF_PREV))
  PF_PREV=$_pf_now
  PF_SUM=$((PF_SUM + _pf_dt))
  if [ "$PF_SKIPPED" -eq 1 ]; then
    PF_SKIPS=$((PF_SKIPS + 1))
    PF_STEPS="${PF_STEPS}${_pf_name} ${_pf_dt}s (skip)
"
  else
    echo "[preflight] $_pf_name ok (${_pf_dt}s)"
    PF_STEPS="${PF_STEPS}${_pf_name} ${_pf_dt}s
"
  fi
}

# The scratch directory of this script, under the ignored build tree. Only this
# directory is ever deleted wholesale; it holds nothing but this script's files.
fresh_work() {
  rm -rf "$PF_WORK"
  mkdir -p "$PF_WORK"
}

# bounded SECONDS CMD...: a total deadline through the process-group runner.
bounded() {
  _pf_secs=$1
  shift
  python3 -B scripts/bounded-run.py --deadline "$_pf_secs" -- "$@"
}

# oracle-authority: the owner-gated Phase 7 request must still verify and stay
# blocked. Read-only: this script never edits the checker or its pin.
check_oracle_authority() {
  python3 -B scripts/check-rdp-oracle-authority.py --expect-blocked
}

# ctest-counts: each non-comment row is "<expected count><TAB><regex>".
check_ctest_counts() {
  if [ ! -f "$REGEXES" ]; then
    echo "[preflight] regex file is missing: $REGEXES" >&2
    return 1
  fi
  _pf_tab=$(printf '\t')
  _pf_rows=0
  _pf_bad=0
  while IFS=$_pf_tab read -r _pf_want _pf_regex || [ -n "${_pf_want:-}" ]; do
    case $_pf_want in
      '' | '#'*) continue ;;
    esac
    case $_pf_want in
      *[!0-9]*)
        echo "[preflight] malformed regex row (count is not a number): $_pf_want" >&2
        return 1
        ;;
    esac
    if [ -z "$_pf_regex" ]; then
      echo "[preflight] malformed regex row (no regex after the count $_pf_want)" >&2
      return 1
    fi
    if ! _pf_out=$(ctest --test-dir build/gate -N -R "$_pf_regex" 2>&1); then
      echo "[preflight] ctest -N failed for: $_pf_regex" >&2
      return 1
    fi
    _pf_got=$(printf '%s\n' "$_pf_out" | awk '/^ *Test +#[0-9]+:/ { n++ } END { print n + 0 }')
    _pf_total=$(printf '%s\n' "$_pf_out" | awk '/^Total Tests: / { print $3 }')
    if [ "$_pf_total" != "$_pf_got" ]; then
      echo "[preflight] ctest -N output is inconsistent for: $_pf_regex (Test lines $_pf_got, Total Tests ${_pf_total:-absent})" >&2
      return 1
    fi
    _pf_rows=$((_pf_rows + 1))
    if [ "$_pf_got" != "$_pf_want" ]; then
      echo "[preflight] count mismatch: $_pf_regex expected $_pf_want got $_pf_got"
      _pf_bad=$((_pf_bad + 1))
    fi
  done < "$REGEXES"
  if [ "$_pf_rows" -eq 0 ]; then
    echo "[preflight] no regex rows were read from $REGEXES (zero rows is a failure)" >&2
    return 1
  fi
  echo "[preflight] ctest-counts: $_pf_rows regex rows, $_pf_bad mismatch(es)"

  [ "$_pf_bad" -eq 0 ]
}

# labels: every PHASEnn_TESTS block of scripts/check-test-inventory.sh (nn from 13
# upward, ending at the first absent block) names exactly the tests that carry the
# label phasenn. A block without tests or a label without a block is a mismatch.
check_labels() {
  _pf_bad=0
  _pf_nn=13
  while :; do
    _pf_inv=$(awk -v q="'" -v name="PHASE${_pf_nn}_TESTS" '
      $0 ~ ("^" name "=") { inblock = 1; sub("^" name "=" q, "") }
      inblock {
        line = $0
        closing = (line ~ (q "$"))
        sub(q "$", "", line)
        if (line != "") n++
        if (closing) { inblock = 0; found = 1 }
      }
      END { if (found) print n + 0; else print "absent" }
    ' scripts/check-test-inventory.sh)
    # -FA . keeps fixture setup tests out of the label list (they carry no label).
    if ! _pf_labeled=$(ctest --test-dir build/gate -N -L "phase${_pf_nn}" -FA . 2>&1); then
      echo "[preflight] ctest -N -L phase${_pf_nn} failed" >&2
      return 1
    fi
    _pf_nlabel=$(printf '%s\n' "$_pf_labeled" | awk '/^ *Test +#[0-9]+:/ { n++ } END { print n + 0 }')
    if [ "$_pf_inv" = absent ] && [ "$_pf_nlabel" -eq 0 ]; then
      echo "[preflight] phase${_pf_nn} label: no block and no labeled test; later phases are not checked"
      break
    elif [ "$_pf_inv" = absent ]; then
      echo "[preflight] phase${_pf_nn} label: $_pf_nlabel tests carry the label but scripts/check-test-inventory.sh has no PHASE${_pf_nn}_TESTS block" >&2
      _pf_bad=$((_pf_bad + 1))
      break
    elif [ "$_pf_inv" != "$_pf_nlabel" ]; then
      echo "[preflight] phase${_pf_nn} label mismatch: $_pf_nlabel tests carry the label, the PHASE${_pf_nn}_TESTS block names $_pf_inv"
      _pf_bad=$((_pf_bad + 1))
    else
      echo "[preflight] phase${_pf_nn} label: $_pf_nlabel tests carry the label, matching the PHASE${_pf_nn}_TESTS block"
    fi
    _pf_nn=$((_pf_nn + 1))
  done
  [ "$_pf_bad" -eq 0 ]
}

# cheap: the cheap-first ABI, install, API-04, host, API-07 and title-oracle CTest
# names, run when the regex matches at least one name.
check_cheap() {
  if ! _pf_out=$(ctest --test-dir build/gate -N -R "$PF_CHEAP_REGEX" 2>&1); then
    echo "[preflight] ctest -N failed for: $PF_CHEAP_REGEX" >&2
    return 1
  fi
  _pf_got=$(printf '%s\n' "$_pf_out" | awk '/^ *Test +#[0-9]+:/ { n++ } END { print n + 0 }')
  if [ "$_pf_got" -eq 0 ]; then
    echo "[preflight] cheap skipped: no names match $PF_CHEAP_REGEX"
    return 0
  fi
  echo "[preflight] cheap: $_pf_got CTest names match $PF_CHEAP_REGEX"
  ctest --test-dir build/gate -j 4 -R "$PF_CHEAP_REGEX" --output-on-failure
}

# registered_args CTEST_NAME SCRIPT_BASENAME: the arguments that the CTest
# registration of CTEST_NAME passes after SCRIPT_BASENAME (one per line), read
# from the registered command. Prints nothing when the name is not registered,
# the script is not in its command, or it takes no arguments.
registered_args() {
  fresh_work
  ctest --test-dir build/gate --show-only=json-v1 -R "^$1\$" > "$PF_WORK/guard.json" 2>/dev/null || return 0
  python3 -B -I - "$PF_WORK/guard.json" "$2" <<'PYEOF' || true
import json
import os
import sys

try:
    with open(sys.argv[1], encoding="utf-8") as handle:
        tests = json.load(handle)["tests"]
except (OSError, ValueError, KeyError):
    sys.exit(0)
for test in tests:
    command = test.get("command") or []
    for index, word in enumerate(command):
        if os.path.basename(word) == sys.argv[2]:
            for arg in command[index + 1:]:
                print(arg)
            sys.exit(0)
PYEOF
}


# guards: the grep, codemod and lint guards, each with the arguments its CTest
# registration uses (the second default is used when no registration is found).
# An absent script is listed, not run.
run_guard() {
  _pf_gname=$1
  _pf_gruncmd=$2
  _pf_gtest=$3
  _pf_gdefault=$4
  if [ ! -f "scripts/$_pf_gname" ]; then
    echo "[preflight] guards: $_pf_gname not yet present"
    return 0
  fi
  _pf_gargs=$(registered_args "$_pf_gtest" "$_pf_gname")
  if [ -z "$_pf_gargs" ]; then
    _pf_gargs=$_pf_gdefault
  fi
  # shellcheck disable=SC2086 # the registered arguments hold no spaces or globs
  if ! $_pf_gruncmd "scripts/$_pf_gname" $_pf_gargs; then
    echo "[preflight] guards: $_pf_gname FAILED" >&2
    return 1
  fi
  echo "[preflight] guards: $_pf_gname passed${_pf_gargs:+ ($_pf_gargs)}"
  return 0
}

check_guards() {
  run_guard check-api-init.py "python3 -B" repo.api-init-guard "" || return 1
  run_guard check-consumer-includes.sh "sh" repo.consumer-include-guard "" || return 1
  run_guard check-stale-freeze-text.sh "sh" repo.stale-freeze-text "" || return 1
  run_guard check-host-includes.sh "sh" repo.host-include-guard "" || return 1
  run_guard check-planning-readers.sh "sh" repo.planning-readers "--with-selftest" || return 1
  run_guard check-rsp-no-hle.py "python3 -B" repo.rsp-no-hle "" || return 1
  run_guard p10-mutants.py "python3 -B" repo.p10-mutant-anchors "--check-anchors" || return 1
  if [ -n "$PF_PHASE_DIR" ]; then
    if ! python3 -B scripts/lint-plans.py --phase-dir "$PF_PHASE_DIR"; then
      echo "[preflight] guards: lint-plans.py FAILED" >&2
      return 1
    fi
    echo "[preflight] guards: lint-plans.py passed"
  fi
  return 0
}

# host-load: native timings and the 90 s target assume a quiet host.
check_host_load() {
  _pf_load=
  if _pf_la=$(sysctl -n vm.loadavg 2>/dev/null); then
    _pf_load=$(printf '%s\n' "$_pf_la" | awk '{ gsub(/[{}]/, ""); print $1 }')
  elif [ -r /proc/loadavg ]; then
    _pf_load=$(awk '{ print $1 }' /proc/loadavg)
  fi
  if [ -z "$_pf_load" ]; then
    echo "[preflight] host-load: unavailable"
    return 0
  fi
  if awk -v l="$_pf_load" 'BEGIN { exit !(l + 0 > 8) }'; then
    echo "[preflight] host-load: WARN 1-minute load average $_pf_load is above 8; native timings and the 90 s target do not hold"
  else
    echo "[preflight] host-load: 1-minute load average $_pf_load"
  fi
  return 0
}


# head-ci: the newest hosted ci.yml run whose head is origin/main. Fails only
# when that run completed with conclusion failure (a red head makes a long
# native qualification wasted work). gh runs through the bounded runner; a gh that
# is absent, silent or failing leaves the answer "unknown", which is not a failure.
check_head_ci() {
  if [ "$PF_SELFTEST" -eq 1 ]; then
    _pf_head=0000000000000000000000000000000000000000
  elif ! _pf_head=$(git rev-parse --verify -q origin/main 2>/dev/null); then
    echo "[preflight] head-ci: no origin/main ref; skipped"
    return 0
  fi
  if ! command -v gh >/dev/null 2>&1; then
    echo "[preflight] head-ci: unknown (gh is not installed)"
    return 0
  fi
  _pf_rc=0
  _pf_runs=$(bounded "$PF_BOUND" sh -c 'gh run list --workflow ci.yml --branch main --limit 20 \
      --json headSha,conclusion,status \
      --jq ".[] | \"\(.headSha) \(.status) \(.conclusion)\"" 2>/dev/null') || _pf_rc=$?
  case $_pf_runs in
    *'bounded-run: killed'*)
      echo "[preflight] head-ci: unknown (gh gave no answer within ${PF_BOUND} s)"
      return 0
      ;;
  esac
  if [ "$_pf_rc" -ne 0 ]; then
    echo "[preflight] head-ci: unknown (gh unavailable)"
    return 0
  fi
  _pf_hit=$(printf '%s\n' "$_pf_runs" | awk -v sha="$_pf_head" '$1 == sha { print; exit }')
  if [ -z "$_pf_hit" ]; then
    echo "[preflight] head-ci: no run for origin/main ($_pf_head)"
    _pf_latest=$(printf '%s\n' "$_pf_runs" | awk 'NF { print; exit }')
    [ -z "$_pf_latest" ] || echo "[preflight] head-ci: newest hosted run on main is $_pf_latest"
    return 0
  fi
  _pf_status=$(printf '%s\n' "$_pf_hit" | awk '{ print $2 }')
  _pf_conclusion=$(printf '%s\n' "$_pf_hit" | awk '{ print $3 }')
  echo "[preflight] head-ci: origin/main $_pf_head status=$_pf_status conclusion=${_pf_conclusion:-none}"
  if [ "$_pf_status" = completed ] && [ "$_pf_conclusion" = failure ]; then
    echo "[preflight] head-ci: the hosted head is red; a long native run on it is wasted work" >&2
    return 1
  fi
  return 0
}

# digest-sweep: the two-tree digest comparison of scripts/digest-sweep.py (plan 13-08).
check_digest_sweep() {
  _pf_bases=docs/evidence/phase13-bases.txt
  _pf_sbase=
  if [ -f "$_pf_bases" ]; then
    _pf_sbase=$(sed -n 's/^- Sweep base: \([0-9a-f]\{40\}\)$/\1/p' "$_pf_bases")
  fi
  if [ -z "$_pf_sbase" ] || [ "$(printf '%s\n' "$_pf_sbase" | awk 'END { print NR }')" -ne 1 ]; then
    if [ -n "$(git status --porcelain -- core runner fixtures 2>/dev/null)" ]; then
      echo "[preflight] digest-sweep: no sweep base recorded in $_pf_bases but core, runner or fixtures files differ from HEAD" >&2
      return 1
    fi
    echo "digest-sweep skipped: no base recorded"
    PF_SKIPPED=1
    return 0
  fi
  _pf_extra=
  if [ -f docs/abi/provisional-profiles.txt ]; then
    for _pf_id in $(sed -n 's/^\([A-Za-z0-9][A-Za-z0-9._-]*\) :: .*/\1/p' docs/abi/provisional-profiles.txt); do
      _pf_extra="$_pf_extra --head-extra-id $_pf_id"
    done
  fi
  mkdir -p "$PF_WORK"
  # shellcheck disable=SC2086
  if ! python3 -B scripts/digest-sweep.py --base "$_pf_sbase" --head WORKTREE $_pf_extra \
    >"$PF_WORK/digest-sweep.log" 2>&1; then
    tail -n 20 "$PF_WORK/digest-sweep.log" >&2
    echo "[preflight] digest-sweep: the sweep did not report 0 differences against ${_pf_sbase}" >&2
    return 1
  fi
  _pf_line=$(grep '^sweep: ' "$PF_WORK/digest-sweep.log" | tail -n 1)
  case $_pf_line in
    "sweep: "*" shared lines, 0 differences, "*) ;;
    *)
      echo "[preflight] digest-sweep: no 0-differences line in the sweep output" >&2
      return 1
      ;;
  esac
  _pf_shared=$(printf '%s\n' "$_pf_line" | awk '{ print $2 }')
  echo "[preflight] digest-sweep ok ($_pf_shared shared lines)"
}

# pf_skip REASON [STEP]: report a step this host could not run; never "ok", never a failure.
pf_skip() {
  echo "[preflight] ${2:-linux-compile} SKIP ($1)"
  PF_SKIPPED=1
}

# pf_docker_ready: the quick probes share one deadline of PF_BOUND seconds (docker
# info, then the image inspect). Returns 0 when the engine answers and the act image
# is already on disk; otherwise 1 with PF_SKIP_REASON set. Never pulls an image.
pf_docker_ready() {
  PF_SKIP_REASON=
  if ! command -v docker >/dev/null 2>&1; then
    PF_SKIP_REASON="docker is not installed"
    return 1
  fi
  _pf_start=$(date +%s)
  _pf_rc=0
  bounded "$PF_BOUND" sh -c 'docker info >/dev/null 2>&1' >/dev/null 2>&1 || _pf_rc=$?
  if [ "$_pf_rc" -eq 124 ] || [ "$_pf_rc" -eq 125 ]; then
    PF_SKIP_REASON="docker engine gave no answer within ${PF_BOUND} s"
    return 1
  elif [ "$_pf_rc" -ne 0 ]; then
    PF_SKIP_REASON="docker engine is not running"
    return 1
  fi
  _pf_left=$((PF_BOUND - ($(date +%s) - _pf_start)))
  [ "$_pf_left" -ge 1 ] || _pf_left=1
  _pf_rc=0
  bounded "$_pf_left" sh -c "docker image inspect '$PF_ACT_IMAGE' >/dev/null 2>&1" >/dev/null 2>&1 || _pf_rc=$?
  if [ "$_pf_rc" -eq 124 ] || [ "$_pf_rc" -eq 125 ]; then
    PF_SKIP_REASON="docker gave no answer within ${PF_BOUND} s checking for the act image"
    return 1
  elif [ "$_pf_rc" -ne 0 ]; then
    PF_SKIP_REASON="image $PF_ACT_IMAGE is not on disk; this script never pulls one"
    return 1
  fi
  return 0
}

# lc_container: run the prepared units in the act image. The container prints a
# heartbeat line every 2 s, so PF_BOUND seconds of silence is a hung engine.
# Returns 0 compiled, 1 a unit failed, 2 the engine went silent (PF_SKIP_REASON set).
lc_container() {
  _pf_cdir=$PF_WORK/linux-compile
  _pf_rc=0
  python3 -B scripts/bounded-run.py --silence "$PF_BOUND" --deadline "$PF_COMPILE_DEADLINE" -- \
    docker run --rm --pull never --network none -v "$ROOT:/src:ro" -w /src/build/gate "$PF_ACT_IMAGE" \
    sh -c "xargs -d '\\n' -P 4 -n 1 sh /src/$_pf_cdir/run1.sh < /src/$_pf_cdir/cmds.txt & _pid=\$!; while kill -0 \$_pid 2>/dev/null; do echo heartbeat; sleep 2; done; wait \$_pid" \
    > "$_pf_cdir/out.txt" 2>&1 || _pf_rc=$?
  if grep -q '^bounded-run: killed' "$_pf_cdir/out.txt"; then
    PF_SKIP_REASON="docker engine silent for ${PF_BOUND} s during the compile"
    return 2
  fi
  if [ "$_pf_rc" -ne 0 ]; then
    grep -v -e '^WARNING: The requested image' -e '^heartbeat$' "$_pf_cdir/out.txt" | sed 's#/src/##g' | tail -n 40
    echo "[preflight] linux-compile: a unit failed under the Ubuntu cc (see above)" >&2
    return 1
  fi
  return 0
}

# linux-compile: rerun the gate compile commands with the Ubuntu cc of the act
# image already on disk (no new image is acquired, no --platform is forced).
check_linux_compile() {
  _pf_base=$PF_BASE
  if [ -z "$_pf_base" ] && git rev-parse --verify -q origin/main >/dev/null 2>&1; then
    _pf_base=$(git merge-base HEAD origin/main 2>/dev/null) || _pf_base=
  fi
  if [ -n "$_pf_base" ]; then
    _pf_cchange=$({ git diff --name-only "$_pf_base" -- ; git ls-files --others --exclude-standard; } |
      awk '/\.[ch]$/ || /(^|\/)CMakeLists\.txt$/ { print; exit }')
    if [ -z "$_pf_cchange" ]; then
      echo "[preflight] linux-compile skipped: no C change since BASE ($(git rev-parse --short "$_pf_base"))"
      return 0
    fi
    echo "[preflight] linux-compile: C change since BASE ($(git rev-parse --short "$_pf_base")), first path $_pf_cchange"
  else
    echo "[preflight] linux-compile: no origin/main and no --base, compiling to be safe"
  fi
  if ! pf_docker_ready; then
    pf_skip "$PF_SKIP_REASON"
    return 0
  fi
  if [ -f build/gate/build.ninja ] && [ -n "$(find . -path ./build -prune -o -name CMakeLists.txt -newer build/gate/build.ninja -print 2>/dev/null | head -n 1)" ]; then
    echo "[preflight] linux-compile: WARN a CMakeLists.txt is newer than build/gate/build.ninja; run cmake --build --preset gate so the unit list is current"
  fi
  fresh_work
  mkdir -p "$PF_WORK/linux-compile"
  # The 09-03.1 recipe: the ninja compile commands with the checkout path
  # mapped to /src, the macOS-only flags removed, the dependency files dropped
  # and the object sent to /dev/null (warnings of an optimizing build stay).
  ninja -C build/gate -t commands 2>/dev/null |
    grep -E ' -c [^ ]+\.c$' |
    PF_ROOT=$ROOT awk '
      BEGIN { root = ENVIRON["PF_ROOT"] }
      {
        line = $0
        out = ""
        while ((i = index(line, root)) > 0) {
          out = out substr(line, 1, i - 1) "/src"
          line = substr(line, i + length(root))
        }
        print out line
      }' |
    sed -e 's# -arch [^ ]*##g' \
        -e 's# -isysroot [^ ]*##g' \
        -e 's# -mmacosx-version-min=[^ ]*##g' \
        -e 's# -MD##g' \
        -e 's# -MT [^ ]*##g' \
        -e 's# -MF [^ ]*##g' \
        -e 's# -D_DARWIN_C_SOURCE##g' \
        -e 's# -o [^ ]*# -o /dev/null#' \
        -e 's#^[^ ][^ ]* #cc #' > "$PF_WORK/linux-compile/cmds.txt" || true
  _pf_units=$(awk 'END { print NR + 0 }' "$PF_WORK/linux-compile/cmds.txt")
  if [ "$_pf_units" -eq 0 ]; then
    echo "[preflight] linux-compile: no compile commands came out of ninja -C build/gate -t commands" >&2
    return 1
  fi
  printf '%s\n' '#!/bin/sh' 'eval "$1"' > "$PF_WORK/linux-compile/run1.sh"
  _pf_rc=0
  lc_container || _pf_rc=$?
  case $_pf_rc in
    0)
      _pf_cc=$(bounded "$PF_BOUND" sh -c "docker run --rm --pull never '$PF_ACT_IMAGE' cc -dumpfullversion 2>/dev/null" | tail -n 1)
      echo "[preflight] linux-compile: $_pf_units units compiled with the act image cc ($_pf_cc)"
      return 0
      ;;
    2)
      pf_skip "$PF_SKIP_REASON"
      return 0
      ;;
  esac
  return 1
}

# ucode-linux-preprocess (plan 13-05): when anything under fixtures/ucode or scripts/build-ucode.sh differs
# from BASE, preprocess the three microcode sources in the act image already on disk (no pull, no network,
# source mounted read-only), collapse whitespace runs and blank lines, and compare the sha256 with the host
# preprocessing of the same files. Only ok, mismatch or SKIP lines are printed, never the text.
pf_uc_norm() {
  sed -e 's/[[:space:]][[:space:]]*/ /g' -e 's/^ //' -e 's/ $//' | grep -v '^$' | { shasum -a 256 2>/dev/null || sha256sum; } | awk '{print $1}'
}

check_ucode_linux_preprocess() {
  _pf_base=$PF_BASE
  if [ -z "$_pf_base" ] && git rev-parse --verify -q origin/main >/dev/null 2>&1; then
    _pf_base=$(git merge-base HEAD origin/main 2>/dev/null) || _pf_base=
  fi
  if [ -n "$_pf_base" ]; then
    _pf_uchange=$({ git diff --name-only "$_pf_base" -- ; git ls-files --others --exclude-standard; } |
      awk '/^fixtures\/ucode\// || /^scripts\/build-ucode\.sh$/ { print; exit }')
    if [ -z "$_pf_uchange" ]; then
      echo "[preflight] ucode-linux-preprocess skipped: no change under fixtures/ucode or scripts/build-ucode.sh since BASE ($(git rev-parse --short "$_pf_base"))"
      return 0
    fi
  fi
  _pf_pin=98154dafd5ac50e74ee09a5de1035d24a53f54f0
  _pf_ucsrc=build/fixtures/ucode/$_pf_pin/src
  if [ ! -d "$_pf_ucsrc/include" ]; then
    pf_skip "the fetched microcode source set is absent; run cmake --build --preset gate" ucode-linux-preprocess
    return 0
  fi
  if ! pf_docker_ready; then
    pf_skip "$PF_SKIP_REASON" ucode-linux-preprocess
    return 0
  fi
  _pf_ucdir=$PF_WORK/ucode-preprocess
  rm -rf "$_pf_ucdir"
  mkdir -p "$_pf_ucdir"
  _pf_ucscript="unset CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH; for f in src/rspq/rsp_queue.S src/audio/rsp_mixer.S src/rdpq/rsp_rdpq.S; do echo \"## \$f\"; cc -E -P -x assembler-with-cpp -nostdinc -undef -D__ASSEMBLER__ -I fixtures/ucode/include -I $_pf_ucsrc/include $_pf_ucsrc/\$f || exit 1; done"
  _pf_rc=0
  python3 -B scripts/bounded-run.py --silence "$PF_BOUND" --deadline "$PF_COMPILE_DEADLINE" -- \
    docker run --rm --pull never --network none -v "$ROOT:/src:ro" -w /src "$PF_ACT_IMAGE" \
    sh -c "$_pf_ucscript" > "$_pf_ucdir/linux.txt" 2> "$_pf_ucdir/linux.err" || _pf_rc=$?
  if grep -q '^bounded-run: killed' "$_pf_ucdir/linux.err" "$_pf_ucdir/linux.txt" 2>/dev/null; then
    pf_skip "docker engine silent for ${PF_BOUND} s during the preprocessing" ucode-linux-preprocess
    return 0
  fi
  if [ "$_pf_rc" -ne 0 ]; then
    echo "[preflight] ucode-linux-preprocess: the Linux preprocessing failed (tool messages without paths follow)" >&2
    grep -i -m3 'error' "$_pf_ucdir/linux.err" | sed -e 's#[^ ]*/##g' >&2 || true
    return 1
  fi
  (
    unset CPATH C_INCLUDE_PATH CPLUS_INCLUDE_PATH
    for f in src/rspq/rsp_queue.S src/audio/rsp_mixer.S src/rdpq/rsp_rdpq.S; do
      echo "## $f"
      cc -E -P -x assembler-with-cpp -nostdinc -undef -D__ASSEMBLER__ -I fixtures/ucode/include -I "$_pf_ucsrc/include" "$_pf_ucsrc/$f" || exit 1
    done
  ) > "$_pf_ucdir/host.txt" 2>/dev/null || { echo "[preflight] ucode-linux-preprocess: the host preprocessing failed" >&2; return 1; }
  _pf_lh=$(pf_uc_norm < "$_pf_ucdir/linux.txt")
  _pf_hh=$(pf_uc_norm < "$_pf_ucdir/host.txt")
  rm -f "$_pf_ucdir/linux.txt" "$_pf_ucdir/host.txt"
  if [ "$_pf_lh" = "$_pf_hh" ] && [ -n "$_pf_lh" ]; then
    echo "[preflight] ucode-linux-preprocess: ok (normalised Linux and host preprocessing of the three sources agree)"
    return 0
  fi
  echo "[preflight] ucode-linux-preprocess: mismatch (normalised Linux and host preprocessing differ)" >&2
  return 1
}

# timeout-audit: a registered TIMEOUT must be at least 3.5 times the recorded
# native seconds, the hosted macOS ratio upper bound of F-108. A test with an
# explicit COST property is the exception (plan 10-04, GATE-01): its COST is a
# hosted macOS measurement and ctest weights the property into
# CTestCostData.txt (a recorded cost of (runs * COST + this run) / (runs + 1)),
# so the file value stops being a native measurement after the first local run.
# Such a test is held to HOSTED_RATIO (2, the "below 2x" line of F-108) times its
# COST, which is already the hosted seconds.
check_timeout_audit() {
  fresh_work
  ctest --test-dir build/gate --show-only=json-v1 > "$PF_WORK/tests.json" || return 1
  python3 -B -I - "$PF_WORK/tests.json" build/gate/Testing/Temporary/CTestCostData.txt <<'PYEOF'
import json
import sys

RATIO = 3.5
HOSTED_RATIO = 2.0
with open(sys.argv[1], encoding="utf-8") as handle:
    tests = json.load(handle)["tests"]
cost = {}
try:
    with open(sys.argv[2], encoding="utf-8") as handle:
        for line in handle:
            if line.startswith("---"):
                break
            parts = line.split()
            if len(parts) == 3:
                try:
                    cost[parts[0]] = float(parts[2])
                except ValueError:
                    pass
except OSError:
    pass
checked = 0
unmeasured = []
low = []
worst = None
for test in tests:
    props = {p["name"]: p["value"] for p in test.get("properties", [])}
    if "TIMEOUT" not in props:
        continue
    name = test["name"]
    timeout = float(props["TIMEOUT"])
    if "COST" in props:
        seconds = float(props["COST"])
        required = HOSTED_RATIO
    else:
        seconds = cost.get(name)
        required = RATIO
    if seconds is None or seconds <= 0.0:
        unmeasured.append(name)
        continue
    checked += 1
    ratio = timeout / seconds
    if worst is None or ratio / required < worst[0] / worst[4]:
        worst = (ratio, name, timeout, seconds, required)
    if timeout < required * seconds:
        low.append((name, timeout, seconds, required))
for name, timeout, seconds, required in low:
    print("[preflight] timeout-audit: %s TIMEOUT %g s is below %.1f times the recorded %.2f s"
          % (name, timeout, required, seconds))
detail = ""
if worst is not None:
    detail = ", lowest ratio %.1f (%s: TIMEOUT %g s, recorded %.2f s, required %.1f)" % (
        worst[0], worst[1], worst[2], worst[3], worst[4])
print("[preflight] timeout-audit: %d registered TIMEOUTs checked, %d too low, %d unmeasured%s"
      % (checked, len(low), len(unmeasured), detail))
if unmeasured:
    print("[preflight] timeout-audit: unmeasured: " + " ".join(unmeasured))
sys.exit(1 if low else 0)
PYEOF
}

# pii: tracked and untracked non-ignored files, and the history not on origin/main.
check_pii() {
  sh scripts/pii-scan.sh --tree || return 1
  if git rev-parse --verify -q origin/main >/dev/null 2>&1; then
    sh scripts/pii-scan.sh --range origin/main..HEAD || return 1
  fi
  return 0
}

# The retained roots a replay adds one entry to. A directory name decides
# nothing alone: only an entry that is absent from the snapshot taken before the
# replay and names the replay job is removed afterwards.
PF_REPLAY_ROOTS="build/gate/08-05-audio-private build/gate/09-11-phase09-private build/gate/07-qualification"

replay_snapshot() {
  for _pf_dir in $PF_REPLAY_ROOTS; do
    ls -1 "$_pf_dir" 2>/dev/null | sort > "$PF_WORK/before-$(basename "$_pf_dir").txt" || true
  done
}

# replay_cleanup RUN_ID SHA: remove only what this invocation created.
replay_cleanup() {
  rm -rf "build/evidence/combined/$PF_REPLAY_JOB" "build/evidence/$PF_REPLAY_JOB.json"
  rmdir build/evidence/combined build/evidence 2>/dev/null || true
  rm -rf "build/gate/08-05-$PF_REPLAY_JOB-$1-1-$2-"* "build/gate/09-hosted-$PF_REPLAY_JOB-$1-1-$2-"*
  for _pf_dir in $PF_REPLAY_ROOTS; do
    ls -1 "$_pf_dir" 2>/dev/null | sort | comm -13 "$PF_WORK/before-$(basename "$_pf_dir").txt" - |
      grep -F -- "$PF_REPLAY_JOB" |
      while IFS= read -r _pf_new; do
        rm -rf "${_pf_dir:?}/${_pf_new:?}"
      done || true
  done
}

# post-gate-replay: the exact ci.yml run lines after Gate, read from ci.yml
# itself, with GITHUB_JOB, GITHUB_RUN_ID (fresh), GITHUB_RUN_ATTEMPT and GITHUB_SHA.
check_post_gate_replay() {
  if [ "$PF_NO_REPLAY" -eq 1 ]; then
    echo "[preflight] post-gate-replay skipped: --no-replay given (valid only for a plan that changes no retained-evidence producer)"
    return 0
  fi
  for _pf_old in "build/evidence/combined/$PF_REPLAY_JOB" "build/evidence/$PF_REPLAY_JOB.json"; do
    if [ -e "$_pf_old" ]; then
      echo "[preflight] post-gate-replay: $_pf_old already exists and was not created by this run; remove it (it is ignored build output) and rerun" >&2
      return 1
    fi
  done
  fresh_work
  replay_snapshot
  awk -v job="$PF_REPLAY_JOB" -v first="$PF_REPLAY_FIRST" -v last="$PF_REPLAY_LAST" '
    /^  [A-Za-z0-9_-]+:[ \t]*$/ { injob = ($1 == job ":"); next }
    injob && /^      - name: / { cur = substr($0, 15); if (cur == first) on = 1; next }
    injob && on && /^        run: / { printf "%s\t%s\n", cur, substr($0, 14); if (cur == last) { on = 0; done = 1 }; next }
    END { exit done ? 0 : 1 }
  ' .github/workflows/ci.yml > "$PF_WORK/replay-steps.txt" || {
    echo "[preflight] post-gate-replay: could not read the steps '$PF_REPLAY_FIRST' to '$PF_REPLAY_LAST' of job $PF_REPLAY_JOB from .github/workflows/ci.yml; update the anchors of this script" >&2
    return 1
  }
  _pf_sha=$(git rev-parse HEAD)
  _pf_rid=$(date +%s)
  while [ -n "$(ls -d "build/gate/08-05-$PF_REPLAY_JOB-$_pf_rid-1-$_pf_sha-"* "build/gate/09-hosted-$PF_REPLAY_JOB-$_pf_rid-1-$_pf_sha-"* 2>/dev/null | head -n 1)" ]; do
    _pf_rid=$((_pf_rid + 1))
  done
  _pf_tab=$(printf '\t')
  _pf_n=0
  while IFS=$_pf_tab read -r _pf_sname _pf_scmd; do
    _pf_n=$((_pf_n + 1))
    if ! (
      export GITHUB_JOB="$PF_REPLAY_JOB" GITHUB_RUN_ID="$_pf_rid" GITHUB_RUN_ATTEMPT=1 GITHUB_SHA="$_pf_sha"
      sh -c "$_pf_scmd"
    ) > "$PF_WORK/replay-step-$_pf_n.log" 2>&1; then
      tail -n 20 "$PF_WORK/replay-step-$_pf_n.log" >&2
      echo "[preflight] post-gate-replay: step $_pf_n '$_pf_sname' failed (the kind of defect that only a hosted run showed, F-107)" >&2
      _pf_dirty=$(git status --porcelain --untracked-files=no -- . ':(exclude).planning' | awk 'END { print NR + 0 }')
      if [ "$_pf_dirty" -gt 0 ]; then
        echo "[preflight] post-gate-replay: $_pf_dirty tracked file(s) outside .planning/ differ from HEAD; the emit steps refuse hosted source inputs that differ from the selected clean commit (as a hosted checkout is clean). Commit them and rerun, or use --no-replay while the plan is mid-task" >&2
      fi
      replay_cleanup "$_pf_rid" "$_pf_sha"
      return 1
    fi
  done < "$PF_WORK/replay-steps.txt"
  replay_cleanup "$_pf_rid" "$_pf_sha"
  echo "[preflight] post-gate-replay: $_pf_n ci.yml steps replayed with run id $_pf_rid, outputs removed"
  return 0
}

# finish: the timing check, the summary and the final line.
finish() {
  rm -rf "$PF_WORK"
  PF_WALL=$(($(date +%s) - PF_T0))
  _pf_gap=$((PF_WALL - PF_SUM))
  if [ "$_pf_gap" -lt -1 ] || [ "$_pf_gap" -gt 1 ]; then
    echo "[preflight] timing inconsistent: total $PF_WALL s, step sum $PF_SUM s"
    exit 1
  fi
  echo "[preflight] summary:"
  printf '%s' "$PF_STEPS" | while IFS= read -r _pf_line; do
    echo "[preflight]   $_pf_line"
  done
  echo "[preflight] total ${PF_SUM}s"
  if [ "$PF_SKIPS" -gt 0 ]; then
    echo "[preflight] PASS ($PF_SKIPS skip)"
  else
    echo "[preflight] PASS"
  fi
}

# selftest: stub engines that never answer, the bound shortened to 1 s (honored only
# here), the default constant read from this file, a compile error that still fails
# and one real run of the full default bound against a stub that never answers.
st_fail() {
  echo "[preflight] selftest FAILED: $1" >&2
  rm -rf "$ST_DIR"
  exit 1
}

run_selftest() {
  ST_DIR=$(mktemp -d "${TMPDIR:-/tmp}/pf-selftest.XXXXXX")
  mkdir -p "$ST_DIR/hung" "$ST_DIR/err" "$ST_DIR/silent" build
  printf '%s\n' '#!/bin/sh' 'sleep 60' > "$ST_DIR/hung/docker"
  cp "$ST_DIR/hung/docker" "$ST_DIR/hung/gh"
  printf '%s\n' '#!/bin/sh' 'case "$1" in run) echo heartbeat; echo "stub.c: error: expected declaration"; exit 1 ;; esac' 'exit 0' > "$ST_DIR/err/docker"
  printf '%s\n' '#!/bin/sh' 'case "$1" in run) echo heartbeat; sleep 60 ;; esac' 'exit 0' > "$ST_DIR/silent/docker"
  chmod +x "$ST_DIR/hung/docker" "$ST_DIR/hung/gh" "$ST_DIR/err/docker" "$ST_DIR/silent/docker"

  # 1. the production default is 15 and appears once
  _st_pat=PF_DOCKER_BOUND
  _st_n=$(grep -c "^${_st_pat}=15\$" "$0" || true)
  [ "$_st_n" = 1 ] || st_fail "the default bound line count is $_st_n, expected 1"
  [ "$PF_DOCKER_BOUND" = 15 ] || st_fail "PF_DOCKER_BOUND is $PF_DOCKER_BOUND, expected 15"
  echo "[preflight] selftest: default bound constant is $PF_DOCKER_BOUND"

  # 2. a silent docker and a silent gh give SKIP and unknown within 5 s, final PASS (1 skip)
  _st_t=$(date +%s)
  (
    PATH="$ST_DIR/hung:$PATH"
    PF_BOUND=1
    step linux-compile st_probe
    step head-ci check_head_ci
    finish
  ) > "$ST_DIR/sub1.txt" 2>&1 || st_fail "the silent-engine sub-run exited non-zero: $(tail -n 3 "$ST_DIR/sub1.txt")"
  _st_dt=$(($(date +%s) - _st_t))
  [ "$_st_dt" -le 5 ] || st_fail "the silent-engine sub-run took $_st_dt s, expected at most 5"
  grep -q '^\[preflight\] linux-compile SKIP (' "$ST_DIR/sub1.txt" || st_fail "no linux-compile SKIP line"
  ! grep -q '^\[preflight\] linux-compile ok' "$ST_DIR/sub1.txt" || st_fail "a skip was reported as ok"
  grep -q '^\[preflight\] head-ci: unknown' "$ST_DIR/sub1.txt" || st_fail "no head-ci unknown line"
  [ "$(tail -n 1 "$ST_DIR/sub1.txt")" = "[preflight] PASS (1 skip)" ] || st_fail "the final line is not PASS (1 skip)"
  echo "[preflight] selftest: silent engine and gh gave SKIP and unknown in ${_st_dt}s, PASS (1 skip)"

  # 3. a compile error in the container still fails, with heartbeat output present
  mkdir -p "$PF_WORK/linux-compile"
  : > "$PF_WORK/linux-compile/cmds.txt"
  : > "$PF_WORK/linux-compile/run1.sh"
  _st_rc=0
  (PATH="$ST_DIR/err:$PATH"; PF_BOUND=1; lc_container) > "$ST_DIR/sub2.txt" 2>&1 || _st_rc=$?
  [ "$_st_rc" -eq 1 ] || st_fail "a compile error returned $_st_rc, expected 1 (a fail, not a skip)"
  grep -q 'expected declaration' "$ST_DIR/sub2.txt" || st_fail "the compile error text was not shown"
  echo "[preflight] selftest: a compile error still fails"

  # 4. a container that prints once and then goes silent is a SKIP within 6 s
  _st_t=$(date +%s)
  _st_rc=0
  (PATH="$ST_DIR/silent:$PATH"; PF_BOUND=1; lc_container) > "$ST_DIR/sub3.txt" 2>&1 || _st_rc=$?
  _st_dt=$(($(date +%s) - _st_t))
  [ "$_st_rc" -eq 2 ] || st_fail "a silent container returned $_st_rc, expected 2"
  [ "$_st_dt" -le 6 ] || st_fail "the silent container took $_st_dt s"
  echo "[preflight] selftest: a silent container is a skip after ${_st_dt}s"

  # 5. one real bound run: the default constant against a stub engine that never answers
  _st_t=$(date +%s)
  _st_rc=0
  (PATH="$ST_DIR/hung:$PATH"; PF_BOUND=$PF_DOCKER_BOUND; pf_docker_ready) > "$ST_DIR/sub4.txt" 2>&1 || _st_rc=$?
  _st_dt=$(($(date +%s) - _st_t))
  [ "$_st_rc" -eq 1 ] || st_fail "the real bound probe returned $_st_rc, expected 1"
  [ "$_st_dt" -ge 14 ] && [ "$_st_dt" -le 20 ] || st_fail "the real bound probe took $_st_dt s, expected 15 to 18"
  echo "[preflight] selftest: real ${PF_DOCKER_BOUND} s bound run against a stub engine took ${_st_dt}s"

  rm -rf "$ST_DIR" "$PF_WORK"
  echo "[preflight] selftest PASS"
}

# st_probe: the linux-compile docker probe of the selftest sub-run (the production
# probe and SKIP report, without the C-change gate that needs a git history).
st_probe() {
  if pf_docker_ready; then
    return 1
  fi
  pf_skip "$PF_SKIP_REASON"
  return 0
}

if [ "$PF_SELFTEST" -eq 1 ]; then
  run_selftest
  exit 0
fi

step oracle-authority check_oracle_authority
step ctest-counts check_ctest_counts
step guards check_guards
step host-load check_host_load
step head-ci check_head_ci
step timeout-audit check_timeout_audit
step pii check_pii
step digest-sweep check_digest_sweep
step linux-compile check_linux_compile
step ucode-linux-preprocess check_ucode_linux_preprocess
step labels check_labels
step cheap check_cheap
step post-gate-replay check_post_gate_replay

finish
