---
phase: 17-exact-rom-boot-and-bounded-result
plan: "08"
subsystem: testing
tags: [phase17, local-only, libdragon, evidence, real-run]
requires:
  - phase: 16
    provides: Exact local font-free libdragon ROM and independent expected transcript
  - phase: 17 plan 07
    provides: Independently reviewed runner source and exact launch binary identities
provides:
  - One-attempt receipt with exact reviewed input hashes and honest nonpassing outcome
  - Run status distinguishing supervisor usage failure from guest execution evidence
affects: [17-09, boot qualification, exact-run evidence]
actuals:
  tokens: 4760
  tasks: 2
  commits: 2
plan_head_before: 16890d0e58f9510805530f087ca8ad6cbf2622e5
plan_head_after: 5a87818c909c5f10b75822dbd3a73c34070e3bed
tech-stack:
  added: []
  patterns: [Exclusive one-shot intent with retained raw process and report evidence]
key-files:
  created:
    - docs/evidence/phase17-attempt.json
    - docs/evidence/phase17-run-status.md
  modified: []
key-decisions:
  - "Use the owner's scoped history-only PII exception for exactly one local candidate invocation after all current-tree and exact pre-use checks passed."
  - "Treat the legacy usage record as a nonpassing prelaunch harness failure; do not claim guest progress or retry."
patterns-established:
  - "Bind one-shot execution to a committed review receipt, exact binaries, ROM, profile, boot policy, rights ledgers, input and independent limits."
  - "Keep an invalid or missing strict report distinct from a valid legacy result and from guest progress."
requirements-completed: []
requirements-partial: [BOOT-05, RUN-08, RUN-09, CORE-08]
coverage:
  - id: D1
    description: "The sole authorized local invocation and its nonpassing prelaunch outcome are retained with exact input identities."
    verification:
      - kind: other
        ref: "jq receipt checks and reviewed checker output recorded in docs/evidence/phase17-attempt.json"
        status: pass
    human_judgment: true
    rationale: "The evidence is complete, but the guest never started; a verifier must keep boot and output requirements open."
duration: 16min (from first task-owned audit artifact; execution began earlier)
completed: 2026-12-05
status: complete
---

# Phase 17 Plan 08: Exact candidate attempt summary

**The sole local attempt is pinned as a prelaunch usage error; guest boot remains unverified.**

## Performance

- **Duration:** 16 minutes from the first task-owned audit artifact; execution began earlier
- **Started:** 2026-12-05T16:04:03Z (first task-owned audit artifact timestamp)
- **Completed:** 2026-12-05T16:20:04Z
- **Tasks:** 2
- **Files modified:** 3, including this summary

## Accomplishments

- Rechecked the committed Plan 07 PASS receipt, independent binary rebind, exact three executable hashes, source/build identity, local ROM, run binding, profile, boot policy, manifests, expected output and linked-member rights ledgers.
- Passed the candidate admission/refused-state check with 208 checks and zero failures; the test did not advance machine ticks. Created the canonical 54-byte input and exclusive mode-0700 attempt directory before exactly one bounded supervisor invocation.
- Retained the raw `t64.result` v2 `harness-error/usage` record and checker result. The strict `t64.real-run` v1 report, `run.meta`, and guest capture are absent. The supervisor exited 2 before launching a guest; Phase 17 is not passed.
- Recorded the history-only PII preflight finding without rewriting history. The current-tree PII, rights, provenance and Plan 17 lint checks passed.

## Task Commits

1. **Task 1: Run the exact reviewed ROM through the production supervisor once** - `e386d29` (`docs(17-08): record one reviewed candidate attempt`)
2. **Task 2: Classify the result against scope and the first reached operation** - `5a87818` (`docs(17-08): classify the one candidate outcome`)

The orchestrator will include this summary and the planning state in its final metadata commit.

## Files Created/Modified

- `docs/evidence/phase17-attempt.json` - Exact reviewed inputs, invocation, process exit, raw result hashes, and nonpassing classification.
- `docs/evidence/phase17-run-status.md` - Human-readable outcome, PII finding class, and next authorized action.
- `.planning/phases/17-exact-rom-boot-and-bounded-result/17-08-SUMMARY.md` - This plan execution record.
- `build/phase17/attempt-01/` - Ignored local-only intent, input, result and process evidence; never committed.

## Decisions Made

- The owner's scoped exception was sufficient for this single local attempt because current-tree PII was clean and all other pre-use checks passed. It did not authorize history rewriting, a push, hosted execution, publication or retry.
- Keep `BOOT-05`, `RUN-08`, `RUN-09` and `CORE-08` open. The checked legacy record is a supervisor argument-usage error, not a guest refusal or boot result.

## Deviations from Plan

### Plan command defect: duplicate supervisor mode flags

The prescribed argv supplied both `--real` and `--real-run-v1`. The parser treats `--real-run-v1` as a mode that sets the real-mode flag and rejects a duplicate mode, so it returned a usage error before entering the Phase 17 supervisor path or creating a child. This source-backed cause is recorded in the attempt receipt and run status. No correction-and-retry was made because the one-run authorization was consumed and explicitly prohibits another attempt.

**Impact:** The one attempt produced no guest execution, boot milestones, expected output capture or completion observation. Plan 09 can review this evidence; any later candidate run requires a new owner decision after that review.

## Issues Encountered

- The required preflight exited 1 at nine historical `P-PRIVATE-PATH` hits: eight in commit `4e17508` and one in `7cfefdd`. The matches are old absolute workstation paths in summaries. The current tree has zero PII findings, and rights/provenance scans passed. No history rewrite was made.
- The supervisor's valid legacy v2 usage result does not satisfy the required Phase 17 v1 report contract. It is retained and classified as `invalid-report`, with guest progress and `first_failure` unobservable.

## User Setup Required

None.

## Next Phase Readiness

The one-attempt evidence is ready for Plan 09's independent review. The guest boot route and expected transcript remain unverified, and no retry is authorized. A future candidate run needs a new owner decision after Plan 09 reviews the recorded command defect and evidence.

## Self-Check: PASSED

- The attempt receipt and run-status file exist and pass JSON/plan verification.
- Both task commits are present in the current history.
- Current-tree PII, rights and provenance checks pass; Plan 17 lint reports zero findings.

---
*Phase: 17-exact-rom-boot-and-bounded-result*
*Completed: 2026-12-05*
