#!/bin/sh
# check-release-workflow.sh: static policy contract for the release-host workflow.
#
# Line-pattern awk, not a YAML parser, so it fails closed on anything it does not
# recognize. Mirrors scripts/check-ci-yml.sh: the reviewed workflow bytes are the
# only admitted release lane.
#
# Usage: check-release-workflow.sh WORKFLOW | --selftest
# Output: one line per violation, "CI-RELEASE-<NAME> path: message".
# Exit: 0 clean, 3 violations, 2 usage or read error (never 1).
#
# Rules:
#   CI-RELEASE-TRIGGER        on holds exactly push.tags: [v*-preview.*] and
#                             workflow_dispatch, and no other trigger key
#   CI-RELEASE-PERM           top-level permissions is {}; the gate-macos job
#                             grants exactly contents: read and the release job
#                             grants exactly contents: write
#   CI-RELEASE-JOBS           exactly two jobs, gate-macos and release, are
#                             defined; the macOS gate is a reusable-workflow job
#   CI-RELEASE-NEEDS          the release job declares needs: gate-macos, so a
#                             failed or skipped macOS gate cannot publish
#   CI-RELEASE-RUNNER         the release job runs-on is exactly ubuntu-24.04
#   CI-RELEASE-TIMEOUT        the release job timeout-minutes is an integer from
#                             1 to 60; the reusable-workflow job sets none
#   CI-RELEASE-ACTION         exactly one external action: the pinned
#                             actions/checkout v7.0.1 commit with
#                             persist-credentials false and fetch-depth 0; and
#                             exactly one local reusable workflow,
#                             ./.github/workflows/gate-macos.yml
#   CI-RELEASE-TOKEN          exactly one GH_TOKEN: ${{ github.token }}, and no
#                             secrets reference and no other env key
#   CI-RELEASE-NO-EXPR        no expression appears inside a run line
#   CI-RELEASE-CMD            the eleven run lines are exactly the reviewed
#                             ordered commands, once each
#   CI-RELEASE-PUBLISH-GUARD  the publish step holds the exact push/tag if guard
#   CI-RELEASE-PRERELEASE     the only publish command is
#                             sh scripts/release/publish-prerelease.sh; the
#                             workflow never calls gh release itself
#   CI-RELEASE-NO-UPLOAD      no actions/cache or actions/upload-artifact action
set -eu
LC_ALL=C
export LC_ALL

SELF=$0
ROOT=$(CDPATH= cd "$(dirname "$0")/.." && pwd -P)
PINNED_ACTION=actions/checkout@3d3c42e5aac5ba805825da76410c181273ba90b1
LOCAL_GATE=./.github/workflows/gate-macos.yml
PUBLISH_IF="github.event_name == 'push' && startsWith(github.ref, 'refs/tags/v') && contains(github.ref, '-preview.')"

usage() {
  echo "usage: check-release-workflow.sh WORKFLOW|--selftest" >&2
}

# scan FILE: print CI-RELEASE violations. The awk program is the whole contract.
scan() {
  awk -v file="$1" -v pinned="$PINNED_ACTION" -v local_gate="$LOCAL_GATE" -v publish_if="$PUBLISH_IF" '
    function clean(v) {
      sub(/[ \t]+#.*$/, "", v)
      sub(/^[ \t]+/, "", v)
      sub(/[ \t]+$/, "", v)
      return v
    }
    function viol(rule, msg) {
      printf "%s %s: %s\n", rule, file, msg
      nviol++
    }
    function expected(i) {
      if (i == 1) return "sh scripts/release/ci-setup.sh"
      if (i == 2) return "sh scripts/release/ci-build.sh"
      if (i == 3) return "sh scripts/gate.sh"
      if (i == 4) return "sh scripts/rights-scan.sh --tree"
      if (i == 5) return "sh scripts/check-provenance.sh"
      if (i == 6) return "sh scripts/check-claims.sh"
      if (i == 7) return "sh scripts/pii-scan.sh --tree"
      if (i == 8) return "python3 -I -B scripts/release/check-demo-row.py"
      if (i == 9) return "sh scripts/check-ci-yml.sh --file .github/workflows/release-host.yml"
      if (i == 10) return "sh scripts/release/write-release-checksums.sh"
      if (i == 11) return "sh scripts/release/publish-prerelease.sh"
      return ""
    }
    BEGIN {
      nviol = 0; nruns = 0
      jobcount = 0; jobname = ""
      gate_jobs = 0; release_jobs = 0
      push_count = 0; dispatch_count = 0; tags_seen = 0; tag_items = 0; tag_val = ""
      saw_top_perm = 0; top_perm_ok = 0
      runs_on = ""; timeout = ""; needs_val = ""
      rel_perm_entries = 0; rel_perm_ok = 0
      gate_perm_entries = 0; gate_perm_ok = 0
      env_entries = 0; gh_token_ok = 0
      uses_count = 0; uses_val = ""; local_uses_count = 0
      pc = 0; fd = 0
      publish_if_seen = 0; publish_run = ""
      expr_seen = 0
      in_on = 0; in_push = 0; in_tags = 0; in_jobs = 0; in_job = 0
      in_job_perm = 0; in_env = 0; insteps = 0
      current_step = ""
    }
    { raw = $0; sub(/\r$/, "", raw) }
    raw ~ /^[ \t]*(#.*)?$/ { next }
    {
      # Whole-line prohibitions, independent of YAML structure.
      if (raw ~ /(^|[^A-Za-z0-9_])secrets([^A-Za-z0-9_]|$)/)
        viol("CI-RELEASE-TOKEN", "a secrets reference is forbidden")
      if (raw ~ /(^|[^A-Za-z0-9_])gh[ \t]+release([^A-Za-z0-9_]|$)/)
        viol("CI-RELEASE-PRERELEASE", "the workflow must not call gh release directly")
      if (raw ~ /actions\/(cache|upload-artifact)/)
        viol("CI-RELEASE-NO-UPLOAD", "cache and upload actions are forbidden")

      line = raw
      match(line, /^ */); ind = RLENGTH
      body = substr(line, ind + 1)
      isitem = 0
      if (body ~ /^- /) { isitem = 1; sub(/^-[ \t]+/, "", body) }
      key = body; sub(/[ \t]*:.*/, "", key)
      field = key; gsub(/^["\047]|["\047]$/, "", field)
      val = ""
      p = index(body, ":")
      if (p > 0) val = clean(substr(body, p + 1))

      if (ind < 6) in_tags = 0

      # Top level.
      if (ind == 0 && !isitem) {
        in_on = (field == "on")
        in_jobs = (field == "jobs")
        in_job = 0; in_push = 0
        if (field == "permissions") { saw_top_perm = 1; top_perm_ok = (val == "{}") }
        next
      }

      # on: block.
      if (in_on && ind == 2 && !isitem) {
        if (field == "push") { push_count++; in_push = 1 }
        else if (field == "workflow_dispatch") { dispatch_count++; in_push = 0 }
        else viol("CI-RELEASE-TRIGGER", "unexpected trigger key: " field)
        next
      }
      if (in_on && in_push && ind == 4 && !isitem) {
        if (field == "tags") {
          tags_seen = 1
          if (val != "") { tag_items++; tag_val = val } else in_tags = 1
        } else {
          viol("CI-RELEASE-TRIGGER", "unexpected key under push: " field)
        }
        next
      }
      if (in_on && in_tags && ind == 6 && isitem) {
        tag_items++
        tag_val = clean(body)
        next
      }
      if (in_on && ind > 2) next

      # Job header: two-space key directly under jobs.
      if (in_jobs && ind == 2 && !isitem && body ~ /^[A-Za-z0-9_-]+:[ \t]*(#.*)?$/) {
        jobcount++; jobname = field; in_job = 1
        in_job_perm = 0; in_env = 0; insteps = 0
        if (jobname == "gate-macos") gate_jobs++
        else if (jobname == "release") release_jobs++
        next
      }

      if (in_jobs && in_job && ind == 4 && !isitem) {
        in_job_perm = 0; in_env = 0; insteps = 0
        if (field == "runs-on") {
          if (jobname == "gate-macos") viol("CI-RELEASE-RUNNER", "the reusable-workflow job cannot choose a runner")
          runs_on = val
        } else if (field == "permissions") {
          if (val != "") viol("CI-RELEASE-PERM", "job permissions must be a block mapping")
          in_job_perm = 1
        } else if (field == "timeout-minutes") {
          if (jobname == "gate-macos") viol("CI-RELEASE-TIMEOUT", "the reusable-workflow job cannot set a timeout")
          timeout = val
        } else if (field == "env") {
          if (val != "") viol("CI-RELEASE-TOKEN", "the job env must be a block mapping")
          in_env = 1
        } else if (field == "steps") {
          if (jobname == "gate-macos") viol("CI-RELEASE-ACTION", "the reusable-workflow job cannot define steps")
          insteps = 1
        } else if (field == "needs") {
          if (jobname == "release") needs_val = val
          else viol("CI-RELEASE-NEEDS", "only the release job may declare needs")
        } else if (field == "uses") {
          if (jobname == "gate-macos" && val == local_gate) local_uses_count++
          else viol("CI-RELEASE-ACTION", "the only local workflow is " local_gate " in gate-macos")
        } else if (field == "with") {
          viol("CI-RELEASE-ACTION", "the reusable-workflow job cannot pass inputs")
        }
        next
      }

      if (in_jobs && in_job && ind == 6 && !isitem && in_job_perm) {
        if (jobname == "release") {
          rel_perm_entries++
          if (clean(body) == "contents: write") rel_perm_ok++
          else viol("CI-RELEASE-PERM", "the release job may grant only contents: write, found: " clean(body))
        } else if (jobname == "gate-macos") {
          gate_perm_entries++
          if (clean(body) == "contents: read") gate_perm_ok++
          else viol("CI-RELEASE-PERM", "the gate-macos job may grant only contents: read, found: " clean(body))
        } else {
          viol("CI-RELEASE-PERM", "an unexpected job may not grant permissions")
        }
        next
      }
      if (in_jobs && in_job && ind == 6 && !isitem && in_env) {
        env_entries++
        if (field == "GH_TOKEN" && val == "${{ github.token }}") gh_token_ok++
        else viol("CI-RELEASE-TOKEN", "env may hold only GH_TOKEN: ${{ github.token }}")
        next
      }
      if (in_jobs && in_job && ind == 6 && isitem && insteps) {
        current_step = (field == "name" ? val : "")
        if (field == "uses") { uses_count++; uses_val = val }
        next
      }
      if (in_jobs && in_job && ind == 8 && !isitem && insteps) {
        if (field == "run") {
          runs[++nruns] = val
          if (current_step == "Create prerelease") publish_run = val
          if (val ~ /\$\{\{/) expr_seen = 1
        } else if (field == "if") {
          if (current_step == "Create prerelease") { publish_if_seen = 1; publish_guard = val }
        } else if (field == "uses") {
          uses_count++; uses_val = val
        }
        next
      }
      if (in_jobs && in_job && ind == 10 && !isitem && insteps) {
        if (current_step == "Checkout") {
          if (field == "persist-credentials" && val == "false") pc = 1
          if (field == "fetch-depth" && val == "0") fd = 1
        }
        next
      }
    }
    END {
      if (push_count != 1 || dispatch_count != 1 || tags_seen != 1 ||
          tag_items != 1 || tag_val != "v*-preview.*")
        viol("CI-RELEASE-TRIGGER", "the on block must hold exactly push.tags v*-preview.* and workflow_dispatch")
      if (!saw_top_perm || !top_perm_ok)
        viol("CI-RELEASE-PERM", "the top-level permissions value must be the empty mapping {}")
      if (jobcount != 2 || gate_jobs != 1 || release_jobs != 1)
        viol("CI-RELEASE-JOBS", "exactly two jobs, gate-macos and release, are required")
      if (local_uses_count != 1)
        viol("CI-RELEASE-ACTION", "gate-macos must call " local_gate " exactly once")
      if (needs_val != "gate-macos")
        viol("CI-RELEASE-NEEDS", "the release job must declare needs: gate-macos")
      if (jobcount == 2) {
        if (runs_on != "ubuntu-24.04")
          viol("CI-RELEASE-RUNNER", "runs-on must be exactly ubuntu-24.04, found: " runs_on)
        if (timeout !~ /^[0-9]+$/ || timeout + 0 < 1 || timeout + 0 > 60)
          viol("CI-RELEASE-TIMEOUT", "timeout-minutes must be an integer from 1 to 60, found: " timeout)
        if (rel_perm_entries != 1 || rel_perm_ok != 1)
          viol("CI-RELEASE-PERM", "the release job must grant exactly contents: write")
        if (gate_perm_entries != 1 || gate_perm_ok != 1)
          viol("CI-RELEASE-PERM", "the gate-macos job must grant exactly contents: read")
        if (env_entries != 1 || gh_token_ok != 1)
          viol("CI-RELEASE-TOKEN", "the job env must hold exactly one GH_TOKEN: ${{ github.token }}")
      }
      if (uses_count != 1 || uses_val != pinned)
        viol("CI-RELEASE-ACTION", "exactly one action is allowed: the pinned actions/checkout v7.0.1 commit")
      if (!pc || !fd)
        viol("CI-RELEASE-ACTION", "Checkout must set persist-credentials: false and fetch-depth: 0")
      if (expr_seen)
        viol("CI-RELEASE-NO-EXPR", "an expression in a run line is an injection path")
      if (nruns != 11) {
        viol("CI-RELEASE-CMD", "exactly the eleven reviewed commands are required, found " nruns)
      } else {
        for (i = 1; i <= 11; i++) {
          if (runs[i] != expected(i)) {
            viol("CI-RELEASE-CMD", "command " i " is not the reviewed command: " runs[i])
            break
          }
        }
      }
      if (!publish_if_seen || publish_guard != publish_if)
        viol("CI-RELEASE-PUBLISH-GUARD", "the publish step must hold the exact push/tag if guard")
      if (publish_run != "sh scripts/release/publish-prerelease.sh")
        viol("CI-RELEASE-PRERELEASE", "the only publish command must be sh scripts/release/publish-prerelease.sh")
    }
  ' "$1"
}

FAILS=0
CASES=0

expect() {
  _rule=$1; _desc=$2; _f=$3
  CASES=$((CASES + 1))
  _out=$(sh "$SELF" "$_f" 2>&1) && _rc=0 || _rc=$?
  case "$_out" in
    *"$_rule "*)
      if [ "$_rc" -ne 0 ]; then echo "ok $_rule: $_desc"
      else echo "FAIL $_rule: $_desc (exit 0 with a printed violation)"; FAILS=$((FAILS + 1)); fi
      ;;
    *) echo "FAIL $_rule: $_desc (rule id not printed; exit $_rc)"; FAILS=$((FAILS + 1)) ;;
  esac
}

selftest() {
  REAL=$ROOT/.github/workflows/release-host.yml
  if [ ! -f "$REAL" ]; then echo "check-release-workflow: workflow not found: $REAL" >&2; return 1; fi
  W=$(mktemp -d "${TMPDIR:-/tmp}/t64rel.XXXXXX")
  trap 'rm -rf "$W"' EXIT HUP INT TERM

  cp "$REAL" "$W/clean.yml"
  CASES=$((CASES + 1))
  if _out=$(sh "$SELF" "$W/clean.yml" 2>&1); then echo "ok clean: the unmodified copy passes"
  else echo "FAIL clean: the unmodified copy was rejected: $_out"; FAILS=$((FAILS + 1)); fi

  sed 's|^      - v\*-preview\.\*$|      - v1.7.0|' "$REAL" > "$W/tag.yml"
  expect CI-RELEASE-TRIGGER "a stable tag pattern" "$W/tag.yml"

  awk '{ print } /^  workflow_dispatch:$/ { print "  pull_request:" }' "$REAL" > "$W/trigger.yml"
  expect CI-RELEASE-TRIGGER "an extra trigger key" "$W/trigger.yml"

  sed 's|^      contents: write$|      contents: read|' "$REAL" > "$W/perm.yml"
  expect CI-RELEASE-PERM "a release job that grants contents: read" "$W/perm.yml"

  sed 's|^      contents: read$|      contents: write|' "$REAL" > "$W/gate-perm.yml"
  expect CI-RELEASE-PERM "a gate-macos job that grants contents: write" "$W/gate-perm.yml"

  sed 's|^    runs-on: ubuntu-24\.04$|    runs-on: ubuntu-22.04|' "$REAL" > "$W/runner.yml"
  expect CI-RELEASE-RUNNER "an unlisted runner label" "$W/runner.yml"

  sed 's|^    timeout-minutes: 45$|    timeout-minutes: 0|' "$REAL" > "$W/timeout.yml"
  expect CI-RELEASE-TIMEOUT "a zero timeout" "$W/timeout.yml"

  awk '{ print } /^    uses: \.\/\.github\/workflows\/gate-macos\.yml$/ { print "    timeout-minutes: 15" }' "$REAL" > "$W/gate-timeout.yml"
  expect CI-RELEASE-TIMEOUT "a timeout on the reusable-workflow job" "$W/gate-timeout.yml"

  sed 's|actions/checkout@3d3c42e5aac5ba805825da76410c181273ba90b1  # v7.0.1|actions/checkout@v4|' "$REAL" > "$W/action.yml"
  expect CI-RELEASE-ACTION "a tag-pinned action" "$W/action.yml"

  sed 's|^    uses: \./\.github/workflows/gate-macos\.yml$|    uses: ./.github/workflows/other.yml|' "$REAL" > "$W/local.yml"
  expect CI-RELEASE-ACTION "a different local workflow" "$W/local.yml"

  sed 's|^    needs: gate-macos$|    needs: gate-linux|' "$REAL" > "$W/needs.yml"
  expect CI-RELEASE-NEEDS "a release job that does not need the macOS gate" "$W/needs.yml"

  awk '{ print } /^      GH_TOKEN: / { print "      OTHER: ${{ secrets.TOKEN }}" }' "$REAL" > "$W/secrets.yml"
  expect CI-RELEASE-TOKEN "a secrets reference" "$W/secrets.yml"

  sed 's|^        run: sh scripts/gate\.sh$|        run: sh scripts/gate.sh ${{ github.ref }}|' "$REAL" > "$W/expr.yml"
  expect CI-RELEASE-NO-EXPR "an expression in a run line" "$W/expr.yml"

  sed 's|^        run: sh scripts/check-provenance\.sh$|        run: sh scripts/check-provenance-2.sh|' "$REAL" > "$W/cmd.yml"
  expect CI-RELEASE-CMD "an altered command" "$W/cmd.yml"

  awk '!/^        if: github.event_name/' "$REAL" > "$W/guard.yml"
  expect CI-RELEASE-PUBLISH-GUARD "a removed publish guard" "$W/guard.yml"

  { cat "$REAL"; printf '        run: gh release view x\n'; } > "$W/ghrelease.yml"
  expect CI-RELEASE-PRERELEASE "an added gh release command" "$W/ghrelease.yml"

  { cat "$REAL"; printf '  second:\n    runs-on: ubuntu-24.04\n'; } > "$W/secondjob.yml"
  expect CI-RELEASE-JOBS "a third job" "$W/secondjob.yml"

  { cat "$REAL"; printf '      - uses: actions/upload-artifact@ea165f8d65b6e75b540449e92b4886f43607fa02\n'; } > "$W/upload.yml"
  expect CI-RELEASE-NO-UPLOAD "an added upload action" "$W/upload.yml"

  echo "check-release-workflow selftest: cases=$CASES failures=$FAILS"
  if [ "$FAILS" -ne 0 ]; then return 1; fi
  return 0
}

case "${1:-}" in
  --selftest)
    [ $# -eq 1 ] || { usage; exit 2; }
    if selftest; then exit 0; else exit 1; fi
    ;;
  ""|-h|--help)
    if [ "${1:-}" = "-h" ] || [ "${1:-}" = "--help" ]; then usage; exit 0; fi
    usage; exit 2
    ;;
  -*)
    usage; exit 2
    ;;
  *)
    [ $# -eq 1 ] || { usage; exit 2; }
    FILE=$1
    ;;
esac

if [ ! -f "$FILE" ] || [ ! -r "$FILE" ]; then
  echo "check-release-workflow: cannot read workflow: $FILE" >&2
  exit 2
fi

RC=0
OUT=$(scan "$FILE") || RC=$?
if [ "$RC" -ne 0 ]; then
  echo "check-release-workflow: tool error while scanning $FILE" >&2
  exit 2
fi
if [ -n "$OUT" ]; then
  printf '%s\n' "$OUT"
  exit 3
fi
echo "check-release-workflow: ok" >&2
exit 0
