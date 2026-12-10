---
phase: 17-exact-rom-boot-and-bounded-result
plan: "02"
subsystem: verification
tags: [independent-review, boot, profile, rights]
requires:
  - phase: 17-exact-rom-boot-and-bounded-result
    provides: Exact Phase 17 profile and transactional admission implementation
provides:
  - Independent archive review of the exact Wave 1 source tree
  - Passing receipt binding profile, boot policy, ROM, and test evidence
affects: [phase17-plan03, phase17-plan04]
actuals:
  tokens: 1660
  tasks: 2
  commits: 1
plan_head_before: 7cfefddafd993bf226f702989ca9c30ec0abd538
plan_head_after: e2ee9771ecac081e79039506c6f001155612e84b
tech-stack:
  added: []
  patterns: ["Review exact source ranges from fresh archives", "Bind review receipts to source and evidence hashes"]
key-files:
  created:
    - docs/evidence/phase17-review-wave-1.json
  modified: []
key-decisions:
  - "Review only the implementation commit 4267c1c from base 88c3004; exclude the separate summary-only commit."
  - "Read and hash the rights-cleared candidate only within its recorded local-use scope; do not execute the candidate during review."
patterns-established:
  - "An independent reviewer verifies both complete Git archive trees and exact changed-path coverage before the next implementation wave."
requirements-completed: [BOOT-05, RUN-08, CORE-08]
coverage:
  - id: D1
    description: "An independent reviewer passed the exact core source, input identities, prepared memory boundary, and transactional refusal controls."
    requirement: BOOT-05
    verification:
      - kind: other
        ref: "docs/evidence/phase17-review-wave-1.json: verdict=pass, open_blockers=[], seven exact changed paths, matching reviewed Git tree"
        status: pass
      - kind: other
        ref: "jq receipt checks and reviewed_commit^{tree} equality"
        status: pass
    human_judgment: false
  - id: D2
    description: "The 5,520-byte IPL3 span, 4 KiB DMEM entry, cartridge-backed remainder, exact profile hash, and rights boundary are recorded before host integration."
    requirement: RUN-08
    verification:
      - kind: other
        ref: "phase17-review-wave-1.json checks: candidate identity and boot spans; prepared entry and cartridge boundary; profile/policy/prior-profile invariants; rights boundary"
        status: pass
      - kind: unit
        ref: "retained focused CTest log and JUnit identities in the review receipt"
        status: pass
    human_judgment: false
  - id: D3
    description: "The review receipt is committed at e2ee977 before the dependent binding plans are released."
    requirement: CORE-08
    verification:
      - kind: other
        ref: "git show e2ee977 and git rev-list --count 7cfefdd..e2ee977"
        status: pass
    human_judgment: false
duration: 20m
completed: 2026-12-05
status: complete
---

# Phase 17 Plan 02 Summary

**An independent archive review passed for the exact prepared profile and admission implementation before runner integration.**

## Performance

- **Duration:** approximately 20 minutes
- **Started:** 2026-12-05T08:46:54Z
- **Completed:** 2026-12-05T09:06:54Z
- **Tasks:** 2
- **Files modified:** 1

## Accomplishments

- Compared fresh archives of `88c3004` and implementation commit `4267c1c`; all seven changed paths matched the review inventory, and the reviewed tree hash was `4879f6cb71c25280898f85ff15386094a5be8757`.
- Confirmed the local ROM is 131,072 bytes with the bound full SHA-256, packaged-prefix identity, and 5,520-byte IPL3 payload beginning at ROM offset 64. Confirmed that only ROM bytes `[0,4096)` are copied to SP DMEM `[0,4096)`, entry is guest PC `0xffffffffa4000040`, and the rest remains cartridge-backed from ROM offset 4096.
- Verified the canonical profile digest and boot-policy hash, transactional clean/already-admitted refusal evidence, previous profile controls, unchanged public ABI, and local-only rights boundary. Candidate preparation was not invoked and no guest, runner, or supervisor executed.
- Committed the passing review receipt as `e2ee977`; the dependent binding plans are clear to proceed.

## Task Commits

1. **Task 1 and task 2: independent review and sealed receipt** - `e2ee977` (`docs(17): seal independent core review`)

## Verification

- Receipt JSON validation passed: wave `1`, verdict `pass`, no open blockers, seven changed paths, 64-character profile and policy hashes.
- `reviewed_commit^{tree}` equals the receipt's reviewed tree; `git diff --name-status 88c3004 4267c1c` equals the receipt's complete path list.
- The reviewer’s source and evidence hashes are recorded in `docs/evidence/phase17-review-wave-1.json`.
- The retained focused native build and exact three-test CTest selection passed. The broad source-aware preflight remains limited only by the unchanged Ubuntu `-Werror=format-truncation` at `runner/tests/test_state_runner.c:2531`.
- `scripts/pii-scan.sh --tree`, `scripts/rights-scan.sh --tree`, and `scripts/check-provenance.sh` passed after replacing a workstation-specific temporary path in the prior summary with a `$TMPDIR` reference.
- The archive scratch directory was removed after review; verification found no remaining files or directory.

## Files Created or Modified

- `docs/evidence/phase17-review-wave-1.json` - passing independent review bound to source tree, changed paths, profile, boot policy, candidate, and test evidence hashes.

## Decisions Made

- The receipt covers only the implementation diff `88c3004..4267c1c`; the Plan 17-01 summary commit is intentionally excluded from the source review interval.
- The local candidate was read and hashed under the existing private local-use permission. It was not executed, published, or redistributed.

## Deviations from Plan

- The receipt’s temporary archive location was normalized to a portable description before commit so public evidence contains no workstation-specific path. Its verdict, findings, source identities, and hashes were unchanged.

## Issues Encountered

- The required tree PII scan found a private temporary path in the already committed Plan 17-01 summary. That reference was changed to `$TMPDIR/tendies64-p17-01.8E8hLs/`; the subsequent PII, rights, and provenance scans passed.
- The shared source-aware preflight still stops at the unrelated, unchanged `runner/tests/test_state_runner.c:2531` format-truncation warning under Ubuntu `-Werror`. The focused native checks and independent review passed.

## User Setup Required

None.

## Next Phase Readiness

Plan 17-03 and 17-04 may proceed with the committed passing core receipt as their input. No candidate run is authorized by this review plan.

## Self-Check: PASSED

- The review receipt exists and passes the required JSON, verdict, blocker, changed-path, profile-hash, policy-hash, and Git-tree checks.
- Commits `4267c1c` and `e2ee977` are present; the receipt points to the reviewed implementation commit and tree.
- The archive scratch directory was removed after review.

---
*Phase: 17-exact-rom-boot-and-bounded-result*
*Completed: 2026-12-05*
