---
phase: 17-exact-rom-boot-and-bounded-result
plan: "05"
subsystem: runner-protocol
tags: [C, canonical-json, boot-evidence, independent-review]

requires:
  - phase: 17-exact-rom-boot-and-bounded-result
    provides: Sealed Phase 17 ROM binding, boot policy, and bounded child/supervisor result contract.
provides:
  - Independent Wave 3 review receipt with the original finding and final resolved disposition.
  - Exact caller expectations for all seven pre-completion boot milestones.
  - Mutation controls proving matching child and outer claims cannot substitute for sealed stage expectations.
affects: [phase-17-supervisor-integration, runner, real-run-protocol]

actuals:
  tokens: 6790
  tasks: 2
  commits: 1
commits: 1
plan_head_before: 68aabb36fe4e3d43edd3ea67154154ad0c6e44f0
plan_head_after: f4d3daf8a95a61045c50499b204fa5bc0c936649

tech-stack:
  added: []
  patterns:
    - Pass validation compares caller-sealed boot values while retaining observed milestone ticks.
    - Child and supervisor agreement is checked independently against expected boot evidence.

key-files:
  created:
    - docs/evidence/phase17-review-wave-3.json
  modified:
    - docs/spec/real-run-protocol.md
    - runner/t64_real_run_v1.h
    - runner/t64_real_run_v1.c
    - runner/tests/test_real_run_v1.c

key-decisions:
  - "Pin the first seven boot milestones in the caller's expected contract; keep run ticks observational."
  - "Preserve the sealed 0x488-byte stage 2 DMA span, including its first eight TOC0 bytes and exact 4 MiB RDRAM boundary."

patterns-established:
  - "A qualifying pass needs exact expected PCs, first-retired instruction, DMA values, embedded ELF digest, and the existing pinned completion event."
  - "Paired mutations change child and outer milestone claims together to test independent expectation binding."

requirements-completed: [BOOT-05, RUN-08, RUN-09, CORE-08]
coverage:
  - id: D1
    description: "The independent review receipt binds the exact source tree and sealed inputs, and records resolution of CR-01."
    requirement: BOOT-05
    verification:
      - kind: other
        ref: "docs/evidence/phase17-review-wave-3.json#repair_review"
        status: pass
    human_judgment: false
  - id: D2
    description: "The bounded pass validator requires all fixed boot-stage values to match caller expectations."
    requirement: RUN-09
    verification:
      - kind: unit
        ref: "runner.real-run-v1"
        status: pass
    human_judgment: false

duration: 39min
started: 2026-12-05T10:57:19Z
completed: 2026-12-05T11:36:02Z
status: complete
---

# Phase 17 Plan 05: Wave 3 Review Summary

**The exact ROM boot milestones are now bound to independent expectations before a supervisor report can pass.**

## Performance

- **Duration:** 39 minutes
- **Started:** 2026-12-05T10:57:19Z
- **Completed:** 2026-12-05T11:36:02Z
- **Tasks:** 2
- **Files modified:** 5

## Accomplishments

- The independent review covered the exact 18-path Wave 3 interval and rechecked the repair at commit `f4d3daf8`. The receipt retains the original CR-01 and records its resolution with no open blockers.
- The caller contract now pins the PCs of all first seven boot milestones, the first retired instruction, stage 2 DMA source, destination and length, and the embedded ELF load digest. A pass also retains the existing independently pinned completion PC, opcode and BREAK code.
- Twelve controls alter one expected stage value in both the child and supervisor reports; each is rejected. Dynamic milestone ticks remain observations, and partial nonpass reports can retain reached observations.
- The stage 2 span was checked against the sealed local ROM. Its 0x488-byte transfer includes the first eight TOC0 bytes after the 5,584-byte IPL3 header and ends at the 4 MiB RDRAM boundary, as specified by the binding and Plan 06.

## Commits

- `f4d3daf` — pin boot-stage pass evidence, mutation controls, and protocol documentation.

## Files Created/Modified

- `docs/evidence/phase17-review-wave-3.json` — exact source and input pins, original review finding, repair recheck, and final verdict.
- `docs/spec/real-run-protocol.md` — caller-sealed milestone expectations and the pass rule.
- `runner/t64_real_run_v1.h` — expected boot-stage contract fields.
- `runner/t64_real_run_v1.c` — expectation validation and exact full-pass comparisons.
- `runner/tests/test_real_run_v1.c` — paired child/outer mutation controls.

## Decisions Made

- Pin stable route values while leaving execution ticks observational.
- Preserve the exact bound DMA span and candidate identity; no ROM bytes were changed.

## Deviations from Plan

The independent review found that ordered stage names and syntactic checks did not prove the exact boot route. The repair updated the protocol interface, implementation, tests and documentation beyond the plan's estimated file list. This was required by the plan's acceptance criteria and stayed within the approved Phase 17 contract.

## Issues Encountered

- The first focused test run exposed a stale child-detachment mutation using the old IPL3 instruction literal. It was changed to mutate the actual `3044d236` fixture instruction, then the focused CTest passed. Both the first run and the passing run are retained under `build/phase17/native/evidence/phase17-plan05-stage-binding-20261205/`.
- The review's stage 2 layout check found the 0x488-byte descriptor length reaches eight bytes beyond the linked stage 2 function. Inspection confirmed those bytes are TOC0 in the exact ROM and the transfer ends exactly at the 4 MiB RDRAM boundary; the final reviewer recorded no blocker.

## Verification

- `cmake --build build/phase17/native --target test_real_run_v1` — passed with strict project warnings.
- The `runner.real-run-v1` CTest selection on `build/phase17/native` passed. The retained passing `LastTest.log` SHA-256 is `4eea0b806a14dc47059aea5f56f47daa45e5b062932b09e6276173fff7568c8c`.
- `sh scripts/rights-scan.sh --tree` — zero findings.
- `sh scripts/check-provenance.sh` — 57 copied-looking entries, zero errors.
- Plan lint reported zero findings; current-tree PII scan reported zero findings; `git diff --check` passed.
- The independent receipt pins final source tree `29783430f3313594df115f17a3cf4d1ea39ab5ed`, the exact changed-path denominator, the updated result-protocol digest, and unchanged ROM, rights, profile, boot-policy and Phase 16 manifest pins.
- No candidate ROM, runner, supervisor, guest, or machine-advance path was launched. The existing result-v2 implementation and its previously passing Plan 04 regression remain unchanged.

## Preflight Stop

The required shared preflight completed the current-tree checks but stopped at the historical private-path match in commit `7cfefdd`. That path is outside the current tree. No history rewrite was performed; the current tree's PII and rights scans are clean.

## Next Phase Readiness

Plan 06 can populate the stricter expectation structure from the sealed binding and reviewed boot evidence. The candidate attempt remains gated to Plan 08.

## Self-Check: PASSED

- The independent receipt matches the exact reviewed commit and contains no open blockers.
- The focused protocol CTest passes, and all required current-tree rights/provenance checks are recorded.
- The Phase 16 ROM identity and local-only execution boundary remain unchanged.

---
*Phase: 17-exact-rom-boot-and-bounded-result*
*Completed: 2026-12-05*
