#!/bin/sh
# Tendies64 gate: the single local command (GOV-05). POSIX sh, no bashisms.
# Steps: banner, sh-n, lint-selftest, configure, build, evidence selftests,
# inventory controls, ctest, core-lint, summary. `cmake --workflow --preset gate` runs configure, build
# and test only; this script is the full gate.
set -eu
LC_ALL=C
export LC_ALL

ROOT=$(cd "$(dirname "$0")/.." && pwd -P)
cd "$ROOT"

# CONTEXT "Gate": a CI run adds exactly one flag, --require-fixtures, and nothing
# else may differ from a local run. The CTest test gov.manifest.repo turns this
# variable into the flag; this is the only place the gate reads the environment.
if [ "${CI:-}" = true ]; then
  export T64_REQUIRE_FIXTURES=1
  echo "[gate] CI mode: --require-fixtures; excluding planning-dependent tests (private .planning submodule is not checked out in CI)"
else
  export T64_REQUIRE_FIXTURES=0
fi

# Both the tracer and boot-entry CTests consume the qualified 4096-byte asset.
# Pass stable source/build paths explicitly rather than depending on caller cwd.
export T64_BOOT_FIXTURES_DIR="$ROOT/build/fixtures"
export T64_BOOT_CONTRACT_PATH="$ROOT/fixtures/boot-contract.json"
export T64_TEST_IPL3_PATH="$T64_BOOT_FIXTURES_DIR/ipl3_compat.z64"

GATE_T0=$(date +%s)
GATE_STEPS=""

# step NAME CMD...: run CMD, print "[gate] NAME ok (Ns)" or "[gate] NAME FAILED".
# The command's output is never piped, so its exit status is the step status.
step() {
  _name=$1
  shift
  _t0=$(date +%s)
  if "$@"; then
    :
  else
    echo "[gate] $_name FAILED"
    exit 1
  fi
  _dt=$(($(date +%s) - _t0))
  echo "[gate] $_name ok (${_dt}s)"
  GATE_STEPS="${GATE_STEPS}${_name} ${_dt}s
"
}

banner() {
  echo "[gate] host: $(uname -s -m)"
  echo "[gate] cc: $(${CC:-cc} --version 2>&1 | head -n 1 || true)"
  echo "[gate] cmake: $(cmake --version 2>&1 | head -n 1 || true)"
  echo "[gate] ninja: $(ninja --version 2>&1 | head -n 1 || true)"
  echo "[gate] git: $(git --version 2>&1 | head -n 1 || true)"
  echo "[gate] awk: $( (awk --version 2>&1 || awk -W version 2>&1 || true) | head -n 1)"
  return 0
}

sh_n() {
  _list=$(find scripts tools tests -type f -name '*.sh' 2>/dev/null | sort) || _list=""
  if [ -z "$_list" ]; then
    echo "[gate] sh-n: no shell scripts found (zero files is a failure)" >&2
    return 1
  fi
  _n=0
  _ifs=$IFS
  IFS='
'
  set -f
  for _f in $_list; do
    if ! sh -n "$_f"; then
      IFS=$_ifs
      set +f
      echo "[gate] sh-n: syntax error in $_f" >&2
      return 1
    fi
    _n=$((_n + 1))
  done
  IFS=$_ifs
  set +f
  echo "[gate] sh-n: checked $_n script(s)"
}

boot_evidence_selftest() {
  sh scripts/collect-boot-evidence.sh --selftest
  sh scripts/compare-boot-evidence.sh --selftest
}

banner
step sh-n sh_n
step lint-selftest sh tools/lint/core-lint.sh --selftest
step fixture-qualification sh scripts/build-boot-fixtures.sh --qualify
step configure cmake --preset gate
step build cmake --build --preset gate
step boot-evidence-selftest boot_evidence_selftest
step test-inventory-selftest sh scripts/check-test-inventory.sh --selftest
step test-inventory sh scripts/check-test-inventory.sh --preset gate
if [ -n "${T64_GATE_JUNIT_OUT:-}" ]; then
  case "$T64_GATE_JUNIT_OUT" in
    */../*|*/..) echo "[gate] T64_GATE_JUNIT_OUT must not contain .. components" >&2; exit 2 ;;
    "$ROOT"/build/gate/08-05-audio-private/*) ;;
    "$ROOT"/build/gate/09-11-phase09-private/*) ;;
    *) echo "[gate] T64_GATE_JUNIT_OUT must be a private Phase08 or Phase09 evidence path" >&2; exit 2 ;;
  esac
  [ ! -e "$T64_GATE_JUNIT_OUT" ] && [ ! -L "$T64_GATE_JUNIT_OUT" ] || {
    echo "[gate] T64_GATE_JUNIT_OUT already exists or is unsafe" >&2
    exit 2
  }
  if [ "${CI:-}" = true ]; then
    step ctest ctest --preset gate --output-junit "$T64_GATE_JUNIT_OUT" -LE planning
  else
    step ctest ctest --preset gate --output-junit "$T64_GATE_JUNIT_OUT"
  fi
elif [ "${CI:-}" = true ]; then
  step ctest ctest --preset gate -LE planning
else
  step ctest ctest --preset gate
fi
step core-lint sh tools/lint/core-lint.sh

GATE_TOTAL=$(($(date +%s) - GATE_T0))
echo "[gate] summary:"
printf '%s' "$GATE_STEPS" | while IFS= read -r _line; do
  echo "[gate]   $_line"
done
echo "[gate] total ${GATE_TOTAL}s"
echo "[gate] PASS"
