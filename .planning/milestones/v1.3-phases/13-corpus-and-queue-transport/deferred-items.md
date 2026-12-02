# Phase 13 deferred items

## From plan 13-01

- `sh scripts/preflight-phase12.sh --no-replay` fails its `linux-compile` stage on the Ubuntu container compiler:
  `runner/tests/test_state_runner.c:2531` reports `-Werror=format-truncation` (a `%s` into a 128-byte buffer in
  `tracer_run`). The file is untouched by plan 13-01; the stage ran because `runner/CMakeLists.txt` changed since the
  base. Pre-existing and outside plan 13-01 scope; every other preflight stage passed. Owner: the plan that next
  edits `runner/tests/test_state_runner.c`, or the orchestrator when the hosted Linux job is next read.
  status: acknowledged

## From plan 13-02

- The `linux-compile` finding above also fails with the new `scripts/preflight.sh` whenever a C or CMake change exists since
  the base. Checked: it fails identically on a scratch copy of the head before Phase 13 (the file is byte-identical there and
  unchanged since Phase 11), and the last hosted gate-linux run on this source (run 45937541960, x86_64 gcc 13.3) compiled it
  green. The container is aarch64 and the hosted runner x86_64 with the same compiler version. Recorded as CI-review finding
  F-143 (declined, no source edit). The preflight keeps a compile error a hard FAIL by design; the owner or orchestrator
  decides between a portable fix of the format buffer, a per-unit allowance in the preflight, or an x86_64 container. Local
  verification of plan 13-02 used `--base HEAD` (no C change since the base, so the stage is not run).
- Orchestrator decision 2026-12-01: preflight linux-compile (F-143) stays strict; the aarch64 container differs from hosted x86_64 gcc 13.3; later plans verify with --base HEAD; hosted gate-linux is the authority.
- Phase 15 planner note (plan 08): docs/evidence/phase13-bases.txt must join the milestone qualifier's EXCLUDED_FILES.
  status: acknowledged

## F-1 (plan 13-13 review): preflight pii step on an empty range

`scripts/preflight.sh` fails closed with `P-ZERO-SCANNED history` when `origin/main..HEAD` is empty. This is conservative and harmless: preflight is run against unpushed commits. Orchestrator decision: accepted as tech debt, no plan 17 spent. Revisit only if a later phase needs preflight on a pushed head.
