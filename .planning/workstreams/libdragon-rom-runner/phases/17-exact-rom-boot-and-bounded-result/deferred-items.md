# Deferred Items — Phase 17

## Pre-existing full-gate build defect (found during plan 17-27)

- `runner/t64_result_check.c` defines `real_run_parse_bound` unconditionally but only calls it inside `#ifdef T64_ENABLE_PHASE17_LOCAL`. The `gate` preset leaves that option OFF, so `cmake --build --preset gate` fails with `error: unused function 'real_run_parse_bound' [-Werror,-Wunused-function]`.
  status: open
  **Evidence:** a clean `git archive` build of the plan-base commit `4ca07e53d226b1932270269026c0de980f18ef8a` in `/tmp/t64base-build` fails identically; `git diff 4ca07e5..HEAD -- runner/t64_result_check.c` is empty.
  **Why deferred:** out of scope for plan 17-27 (pre-existing and unrelated to CORE-08); the project rule is that a defect fix is a new numbered plan.
  **Fix:** wrap the function definition in `#ifdef T64_ENABLE_PHASE17_LOCAL` (compile-only, behavior-neutral).
  **Blocks:** plan 17-27 L6 (`sh scripts/gate.sh`) and any later plan requiring the full local gate.
