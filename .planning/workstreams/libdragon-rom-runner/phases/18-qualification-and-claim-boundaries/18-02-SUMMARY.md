---
phase: 18-qualification-and-claim-boundaries
plan: 02
subsystem: evidence
tags: [n64, libdragon, runner, review, scratch-clone, pre-registration, sealed-identity, evidence]
requires:
  - phase: 18-qualification-and-claim-boundaries
    provides: long-form contract, explicit long-form mode, preflight and qualifying-run receipts (plan 18-01)
provides:
  - Independent scratch-clone review of the Phase 18 tracer (contract, mode, first qualifying run)
  - Explicit PASS verdict with two non-blocking observations and no unowned finding
affects: [18-qualification-and-claim-boundaries]
actuals:
  tasks: 2
  commits: 2
tech-stack:
  added: []
  patterns:
    - Independent review in an ignored git-archive scratch clone, not the shared tree
    - Sealed identity re-derived by re-hashing the scratch tree, not by trusting the receipt
    - Non-blocking observations recorded rather than silently dropped
key-files:
  created:
    - docs/evidence/phase18-review-wave-1.md
  modified: []
key-decisions:
  - "Verdict PASS: sealed hashes, pre-registration ordering, parser behavior, long-form wiring, refusal directions, and candidate-invocation accounting all independently re-derived."
  - "Two non-blocking observations recorded: the row-cap exemption sits in a legacy branch while the live v1 path enforces the bound elsewhere; the preflight retained only its validated outer result."
requirements-completed: [EVID-01]
coverage:
  - id: D1
    description: "The scratch clone reproduces the three sealed hashes, the contract-to-receipt ordering, and the 106-case parser suite."
    requirement: EVID-01
    verification:
      - kind: integration
        ref: "git archive HEAD; shasum; git merge-base --is-ancestor; cmake/ctest scratch build -R '^runner\\.real-run-v1$'"
        status: pass
    human_judgment: false
  - id: D2
    description: "The review record carries one explicit verdict and passes the tree PII/rights/provenance scans."
    requirement: EVID-01
    verification:
      - kind: repo/doc
        ref: "grep verdict + sh scripts/pii-scan.sh --tree + rights-scan.sh --tree + check-provenance.sh"
        status: pass
    human_judgment: false
duration: ~20min
completed: 2026-12-10
status: complete
plan_head_before: 211ae8c4bdeed07e1199d01009b253a21c81f766
plan_head_after: a218ab07bf9ba5643773bf8d62391dc074beedbc
commits: 2
---

# Phase 18 Plan 02: Independent tracer review Summary

**The Phase 18 tracer was independently re-derived in a git-archive scratch clone and passed: sealed identities, pre-registration ordering, the 106-case parser suite, the long-form wiring, both refusal directions, and honest candidate-invocation accounting all checked out.**

## Performance

- **Duration:** ~20 min
- **Tasks:** 2
- **Files created:** 1 (`docs/evidence/phase18-review-wave-1.md`)

## Accomplishments
- Extracted `git archive HEAD` into an ignored scratch tree and re-hashed the three sealed Phase 16/17 files, matching `ac00a0de…`, `c855ddb2…`, and `dbcc7f23…`.
- Confirmed the `fixtures/phase18/contract.json` commit (`8cd9499`) is an ancestor of the preflight and recorded-run commit (`9446281`), so the 50 ms / 3,125,000-tick pre-registration precedes the Phase 18 run.
- Configured and built only `test_real_run_v1` in the scratch tree; `runner.real-run-v1` passed 1/1 with 106 cases, including the five long-form cases.
- Read the `c07a452..HEAD` diff and confirmed the selector is wired at the supervisor child argv, the production child parse, both expected-init sites, and both internal checker call sites; the standalone checker accepts both long-form argv shapes.
- Verified the qualifying receipt: host `ok`, `report_valid true`, guest `pass`, `qualifying true`, break 13, 23-byte transcript `96d7cb05…` / `tendies64 libdragon 21\n`, bound 3,125,000 with completion at 1,124,127.
- Verified `candidate_invocations = 2` with the preflight as candidate 1 and the recorded run as candidate 2, both refusal directions recorded as refused with zero guest ticks, and no Phase 16/17 fixture changed from the Phase 18 base.
- Ran the tree PII, rights, and provenance scans (all clean) and committed an explicit `Verdict: PASS`.

## Task Commits

1. **Task 1: Review the tracer in a scratch clone and re-run the parser suite** — `3b63c8d` (docs)
2. **Task 2: Record the review verdict and route any blocker** — `a218ab0` (docs)

## Files Created/Modified
- `docs/evidence/phase18-review-wave-1.md` — independent review record with the scratch-clone re-derivation, receipt checks, two non-blocking observations, and a PASS verdict.

## Decisions Made
- Verdict PASS. No blocker found; no finding was routed to a new numbered plan because none was blocking.
- Recorded two non-blocking observations instead of dropping them: (1) the widened row-cap exemption lives in the legacy `real_run_mode` branch while the live `--real-run-v1` path enforces the bound via the binding rule, long-form expected contract, and child parse ceiling; (2) the preflight retained only its validated outer result because it did not set `T64_REAL_KEEP_WORKSET`.

## Deviations from Plan
None - plan executed exactly as written.

The review record was committed in two task-scoped commits against the single planned artifact: Task 1 committed the re-derivation, Task 2 committed the verdict and receipt checks.

## Verification Results

- Sealed hashes in the scratch tree: all three match the pinned values.
- Ancestry: `8cd9499` (contract) is an ancestor of `9446281` (preflight + qualifying run).
- Parser suite: `1/1 runner.real-run-v1 Passed`, 106 cases, scratch build with `-DT64_WERROR=ON`.
- Long-form wiring: present at all named sites; qualifying clause accepts only 600,000 or 3,125,000 and refuses both `allow_*` flags.
- Receipt checks: host ok, report_valid true, verdict pass, qualifying true, break 13, transcript match, bound 3,125,000, both refusals refused, `candidate_invocations 2`.
- `git diff --stat c07a452..HEAD -- fixtures/phase16 fixtures/phase17`: empty.
- Scans: PII `findings=0`; rights `findings=0`; provenance `errors=0`.

## Known Stubs
None.

## Threat Flags
None - read-only review plus one scratch build; no new network, auth, or trust-boundary surface.

## Next Phase Readiness
- The tracer is independently cleared, so later Phase 18 plans (negative controls, sweep, sanitizer, receipt, claims) can build on it.
- The receipt's `candidate_invocations 2` and recorded-run count of 1 must be carried into the Phase 18 qualification receipt; later plans must not claim a single candidate invocation for the phase.
- The two non-blocking observations are available for a later cleanup plan but do not block the tracer.
- No guest, emulator, hosted run, push, tag, or release was performed by this plan.

---
*Phase: 18-qualification-and-claim-boundaries*
*Completed: 2026-12-10*
