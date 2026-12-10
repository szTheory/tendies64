---
phase: 18-qualification-and-claim-boundaries
plan: 01
subsystem: evidence
tags: [n64, libdragon, runner, long-form-bound, pre-registration, qualifying-run, evidence]
requires:
  - phase: 17-exact-rom-boot-and-bounded-result
    provides: sealed expected contract, diagnostic completion at tick 1124127, production supervisor and checker
provides:
  - Additive 3,125,000-tick long-form qualifying bound accepted by the v1 parser and supervisor
  - Pre-registered Phase 18 contract and eight-class case inventory
  - One preserved post-contract verification preflight and one recorded qualifying local run
affects: [18-qualification-and-claim-boundaries]
actuals:
  tokens: 10200
  tasks: 4
  commits: 4
tech-stack:
  added: []
  patterns:
    - Additive long-form contract that never mutates the sealed 600,000 path or Phase 16/17 files
    - Explicit three-mode expected-init factory (sealed / diagnostic / long-form)
key-files:
  created:
    - fixtures/phase18/contract.json
    - fixtures/phase18/case-inventory.json
    - docs/evidence/phase18-preflight.json
    - docs/evidence/phase18-qualifying-run.json
  modified:
    - runner/t64_real_run_v1.h
    - runner/t64_real_run_v1.c
    - runner/t64_phase17_observe.c
    - runner/t64_phase17_observe.h
    - runner/t64_supervisor.c
    - runner/t64_real.c
    - runner/t64_result_check.c
    - runner/tests/test_real_run_v1.c
key-decisions:
  - "Keep T64_REAL_RUN_V1_GUEST_TICKS (600000) and the three sealed files byte-identical; widen only the qualifying predicate to also accept T64_REAL_RUN_V1_GUEST_TICKS_LONGFORM (3125000)."
  - "Select the long-form contract with an explicit --qualifying-long-form flag, mutually exclusive with --diagnostic, requiring exactly --bound 3125000."
  - "Preserve both guest-executing invocations honestly: the post-contract preflight is candidate invocation 1 and the recorded run is candidate invocation 2 of 2."
patterns-established:
  - "One expected-init factory, three modes: the long-form entry point delegates to expected_init_from and never duplicates the Phase 17 pins."
  - "A wrong-direction refusal is tested in both directions (flag+600000 refused; no flag+3125000 refused)."
requirements-completed: [EVID-01]
coverage:
  - id: D1
    description: "The v1 parser accepts a qualifying 3,125,000-tick bound and still refuses allow_* flags, without changing the sealed 600,000 path."
    requirement: EVID-01
    verification:
      - kind: unit
        ref: "ctest --test-dir build/phase18/native -R '^runner\\.real-run-v1$' (106 cases)"
        status: pass
    human_judgment: false
  - id: D2
    description: "The 50 ms / 3,125,000-tick target and the eight-class inventory are committed before any guest run, with the inventory digest bound into the contract."
    requirement: EVID-01
    verification:
      - kind: other
        ref: "python3 contract/inventory schema assertions; git commit 8cd9499 precedes the guest run"
        status: pass
    human_judgment: false
  - id: D3
    description: "One qualifying local guest run through the production supervisor at bound 3,125,000 returns host ok, report_valid true, guest pass, break 13, and the 23-byte transcript 96d7cb05; both refusal directions are refused."
    requirement: EVID-01
    verification:
      - kind: integration
        ref: "build/phase18/local/runner/t64-supervisor --real-run-v1 --qualifying-long-form ...; docs/evidence/phase18-qualifying-run.json"
        status: pass
    human_judgment: false
duration: ~25min
completed: 2026-12-10
status: complete
plan_head_before: ea5b250158944d6423d1b16b865e9bc05ad48bf2
plan_head_after: 944628197f455171de7ac3454dd8ddb58b32e408
commits: 4
---

# Phase 18 Plan 01: Long-form qualifying contract and one qualifying guest run Summary

**Additive 3,125,000-tick long-form contract accepted by the v1 parser, pre-registered before any guest run, then proven by one local guest pass through the production supervisor**

## Performance

- **Duration:** ~25 min
- **Started:** 2026-12-10T20:53:12Z (first task commit)
- **Completed:** 2026-12-10T21:08:27Z (last task commit)
- **Tasks:** 4
- **Files modified:** 12

## Accomplishments
- Widened the v1 qualifying predicate (and three expected-init selection sites) to accept the additive 3,125,000-tick bound while leaving `T64_REAL_RUN_V1_GUEST_TICKS` (600000), the 4,000,000 long cap, and the sealed Phase 16/17 fixtures byte-identical.
- Committed the pre-registered `fixtures/phase18/contract.json` (50 ms derivation, bounds, sealed identities, inventory digest) and the eight-class `fixtures/phase18/case-inventory.json` before any guest run.
- Added one explicit `--qualifying-long-form` supervisor/child/checker mode and preserved the post-contract preflight as candidate invocation 1.
- Recorded one qualifying local run as candidate invocation 2 of 2: host ok, report_valid true, guest pass, break code 13 at tick 1,124,127, transcript `tendies64 libdragon 21\n` (23 bytes, sha 96d7cb05…), standalone checker ok.

## Task Commits

1. **Task 1: Accept the long-form qualifying bound in the parser and expected-init factory** - `7ffe555` (feat)
2. **Task 2: Pre-register the long-form contract and the eight-class case inventory** - `8cd9499` (feat)
3. **Task 3: Add the explicit long-form supervisor, child, and checker mode** - `4d87091` (feat)
4. **Task 4: Run one qualifying guest under the long-form contract and preserve its receipt** - `9446281` (feat)

_Note: Task 1 is `tdd="true"`; tests and implementation were authored together, and the RED was reconstructed by reverting only the parser predicate before restoring it (see Deviations)._

## Files Created/Modified
- `runner/t64_real_run_v1.h` - added `T64_REAL_RUN_V1_GUEST_TICKS_LONGFORM`
- `runner/t64_real_run_v1.c` - qualifying predicate accepts both qualifying bounds
- `runner/t64_phase17_observe.c/.h` - `t64_phase18_expected_init_longform`
- `runner/t64_supervisor.c` - flag parse, binding rules, expected-init and checker plumbing, child argv, row-cap bypass
- `runner/t64_real.c` - child flag parse and long-form expected selection at both sites
- `runner/t64_result_check.c` - long-form checker argv shapes and selection
- `runner/tests/test_real_run_v1.c` - five long-form cases (suite now 106 cases)
- `fixtures/phase18/contract.json`, `fixtures/phase18/case-inventory.json` - pre-registered contract and eight-class inventory
- `docs/evidence/phase18-preflight.json` - candidate invocation 1
- `docs/evidence/phase18-qualifying-run.json` - candidate invocation 2 of 2 and the qualifying observations

## Decisions Made
- Keep the sealed 600,000 path and the three sealed files untouched; the long-form bound is purely additive.
- The long-form mode is explicit, requires `--bound 3125000`, and is mutually exclusive with `--diagnostic`.
- The preflight is a real guest-executing candidate invocation and is preserved and counted, not discarded as "verification only".

## Deviations from Plan

### TDD RED guard

- **Found during:** Task 1 (`tdd="true"`)
- **Issue:** The five long-form tests and the implementation were authored in the same pass, so no pre-implementation RED run was captured before the production edit.
- **Fix:** Before committing, reverted only the `expected_valid` qualifying predicate while keeping the new tests and constant, ran the suite, and captured a genuine behavioral RED — `not ok 100 - accepts a long-form qualifying pass at 3,125,000 ticks` (exit 8), with tests 99 and 101–103 passing — then restored the predicate and confirmed GREEN (1/1 test, exit 0).
- **Files modified:** runner/t64_real_run_v1.c (temporary revert only)
- **Verification:** RED log at `/tmp/p18-t1-red.log`; GREEN rerun `1/1 Test #414 runner.real-run-v1 Passed`.
- **Committed in:** `7ffe555` (final state; the reversed predicate was never committed)

### Minor plan clarifications (no behavioral change)

- Task 2 records `identity.sealed` with the exact nine hashes the plan names; the contract and inventory schema match the plan's verify assertions.
- Task 3's preflight was not given `T64_REAL_KEEP_WORKSET`, so its child report and capture were not retained; the preserved preflight record says so explicitly and preserves the validated outer result. The recorded qualifying run did set `T64_REAL_KEEP_WORKSET=1` and retains its workset.

---

**Total deviations:** 1 process deviation (TDD RED reconstructed; documented, never presented as original RED history).
**Impact on plan:** No functional or scope impact. All automated verifications passed.

## Issues Encountered
- Host 1-minute load was above 8 (11.36–15.72) when Task 4 began; the qualifying guest run waited ~4 minutes for load to reach 6.30, then re-checked 7.16 immediately before the run. No limit was widened and no run was repeated.

## User Setup Required
None - no external service configuration required.

## Verification Results

- `runner.real-run-v1`: 106 cases pass (RED reconstructed, then GREEN).
- Contract/inventory assertions: pass; inventory sha256 `80bbbe4f…` bound into the contract; both files committed at `8cd9499` before any guest run.
- Two wrong-direction launches: `--qualifying-long-form --bound 600000` and no flag with `--bound 3125000` both refused with zero guest ticks.
- Task 4 receipt assertions: pass, including `candidate_invocations 2`, the preflight block and sha256, both refusal directions, the standalone checker `ok`, and the core build identity matching the single `t64-build-v1-42a7e6fc…` string in `build/phase18/local/core/libt64_core.a`.
- PII scan: `findings=0`.
- Sealed Phase 16/17 files: unchanged (`git status` clean for `fixtures/phase16` and `fixtures/phase17`).

## Next Phase Readiness
- The long-form contract and the two preserved candidate invocations are ready for the Phase 18 qualification receipt (EVID-01) and the negative-control/sweep/sanitizer plans.
- The receipt records candidate_invocations 2 and a recorded-run count of 1; later plans must not claim a single candidate invocation for the phase.
- The guest lane remains local-only; no hosted execution, push, tag or release was performed.

---
*Phase: 18-qualification-and-claim-boundaries*
*Completed: 2026-12-10*
