# Phase 13 deferred items

## From plan 13-01

- `sh scripts/preflight-phase12.sh --no-replay` fails its `linux-compile` stage on the Ubuntu container compiler:
  `runner/tests/test_state_runner.c:2531` reports `-Werror=format-truncation` (a `%s` into a 128-byte buffer in
  `tracer_run`). The file is untouched by plan 13-01; the stage ran because `runner/CMakeLists.txt` changed since the
  base. Pre-existing and outside plan 13-01 scope; every other preflight stage passed. Owner: the plan that next
  edits `runner/tests/test_state_runner.c`, or the orchestrator when the hosted Linux job is next read.
