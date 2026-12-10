---
phase: 17-exact-rom-boot-and-bounded-result
plan: "03"
subsystem: runner
tags: [local-fixture, profile-binding, rights, metadata]
requires:
  - phase: 17-exact-rom-boot-and-bounded-result
    provides: Reviewed exact profile and transactional admission
provides:
  - Sealed Phase 17 binding for the exact Phase 16 local ROM, profile, boot layout, contract, and rights
  - Fixed-input metadata-only fixture generator behind an opt-in compile guard
  - Independent review receipt for the corrected profile digest pins and admission test
affects: [phase17-plan04, phase17-plan06, phase17-plan07]
actuals:
  tokens: 16158
  tasks: 2
  commits: 3
plan_head_before: 541eb63fc3f30762b42e865ab8cc4c76da9581f5
plan_head_after: 27fe4cac777152f2f901b337082c497424194fd5
tech-stack:
  added: []
  patterns: ["Validate closed fixed-path inputs before atomic metadata emission", "Bind independent review receipts to exact source paths and digests"]
key-files:
  created:
    - fixtures/phase17/run-binding.json
    - fixtures/phase17/run-binding.sha256
    - docs/evidence/phase17-review-pin-correction.json
    - scripts/build-phase17-fixture.py
    - scripts/tests/test_phase17_fixture.py
  modified:
    - core/t64_phase17_boot_pins.h
    - core/tests/test_phase17_admission.c
    - runner/t64_real_fixture.c
    - .planning/phases/17-exact-rom-boot-and-bounded-result/17-CONTEXT.md
key-decisions:
  - "Keep the Simple 5x8 adapted boot glyph data excluded even from a temporary private build; the FFC modification restriction is not cleared by withholding commits and distribution."
  - "Keep the original Wave 1 review receipt unchanged and add a supplemental receipt for the exact corrected digest pins and their updated admission test."
  - "Generate only a local metadata row from the fixed sealed records; never copy ROM bytes into the generated include."
patterns-established:
  - "A reviewed profile correction binds both the changed core pins and the matching registered test source, with Git tree and source hashes checked before use."
  - "Local fixture admission remains outside the default registry and is available only through an explicit compile-time guard."
requirements-completed: [BOOT-05, RUN-08, CORE-08]
coverage:
  - id: D1
    description: "The binding joins the new profile to the exact Phase 16 ROM, boot spans, contract, completion instruction, source rights, and local-only distribution record."
    requirement: RUN-08
    verification:
      - kind: other
        ref: "python3 -B scripts/build-phase17-fixture.py --check"
        status: pass
      - kind: other
        ref: "run-binding.json SHA-256 sidecar and live --profile-sha256 output; Phase 16 and root fixture records compared unchanged from e2bb22c"
        status: pass
    human_judgment: false
  - id: D2
    description: "Fixed, no-follow inputs and strict cross-record checks must pass before one opted-in metadata row is written; mutations and caller-selected input paths are refused."
    requirement: CORE-08
    verification:
      - kind: unit
        ref: "scripts/tests/test_phase17_fixture.py (11 mutation tests)"
        status: pass
      - kind: other
        ref: "build/phase17/t64_phase17_fixture.inc is ignored metadata only; it contains no ROM magic or payload bytes"
        status: pass
    human_judgment: false
  - id: D3
    description: "The corrected byte-array pins and admission test agree with immutable Phase 16 identities and the public profile hash."
    requirement: BOOT-05
    verification:
      - kind: unit
        ref: "Rebuilt unit.core.boot-entry, unit.core.phase17-admission, and unit.core.profile.v27-predicate-matrix CTests"
        status: pass
      - kind: other
        ref: "docs/evidence/phase17-review-pin-correction.json: fresh-archive review of exact two-path diff, profile hash, and Phase 16 ROM/payload identities"
        status: pass
    human_judgment: false
---

# Phase 17 Plan 03 Summary

**A sealed local binding now drives one exact, metadata-only fixture row after source, rights, ROM, and corrected profile identities pass.**

## Performance

- **Duration:** approximately 61 minutes
- **Started:** 2026-12-05T09:12:05Z
- **Completed:** 2026-12-05T10:13:33Z
- **Tasks:** 2
- **Files modified:** 9

Implementation commits are `109d26e` (corrected profile pins), `f2a1d8c` (matching admission test), and `27fe4ca` (sealed binding, review receipt, generator, and guarded row consumer).

## Accomplishments

- Sealed `fixtures/phase17/run-binding.json` to the immutable Phase 16 manifest, run binding, independently authored contract, cleared local-use rights ledger, exact ROM and four boot ranges, compressed ELF, expected transcript, completion BREAK, and independent limits. Its sidecar also binds the supplemental profile-correction review.
- Added a fixed-path generator that validates bounded no-follow records, rights, source and ROM identity, profile and boot pins, and the review chain before output. The exact generated row is local-only metadata under `build/phase17/`, and `runner/t64_real_fixture.c` consumes it only when `T64_ENABLE_PHASE17_LOCAL` is defined.
- Corrected two digest byte-array mistakes in `core/t64_phase17_boot_pins.h` against Phase 16's immutable payload and ROM identities. The independent reviewer then found the admission test still pinned the old profile hash; that expected hash was updated and the exact two-path correction was reviewed from fresh archives. The original Wave 1 receipt remains unchanged.
- Recorded the font-rights disposition in [phase context](17-CONTEXT.md): the FFC allowance for embedding an unmodified font does not cover adapting its glyph data, including temporary private use without written permission.
- No candidate ROM, runner, supervisor, guest, or machine-advance path was invoked.

## Verification

- `python3 -B scripts/build-phase17-fixture.py --check` passed against the fixed records, local ROM, rights ledger, review receipt, and corrected live profile hash.
- `python3 -B scripts/build-phase17-fixture.py --output build/phase17/t64_phase17_fixture.inc` wrote one ignored 400-byte metadata initializer; the ROM payload is not embedded.
- `python3 -B scripts/tests/test_phase17_fixture.py` passed all 11 mutation tests, including review-source binding, tampered rights, stale seals, malformed records, unsafe paths, symlinked ROMs, and output cleanup.
- Rebuilt `test_phase17_admission`, `test_boot_entry`, and `test_profile`; `unit.core.boot-entry`, `unit.core.phase17-admission`, and `unit.core.profile.v27-predicate-matrix` all passed.
- `python3 -B scripts/lint-plans.py --phase-dir .planning/phases/17-exact-rom-boot-and-bounded-result` reported zero findings. Working-tree PII and rights scans, `git diff --check`, the binding sidecar check, and the Phase 16/root-manifest immutability comparison passed.
- The shared source-aware preflight stopped on the existing private-path PII finding in historical commit `7cfefdd`. The current tree scan is clean. No history rewrite was performed.
- Review archive scratch was removed. A task-created Python bytecode cache detected by plan lint was also removed.

## Files Created or Modified

- `fixtures/phase17/run-binding.json` and `fixtures/phase17/run-binding.sha256` — exact profile, ROM, boot, rights, and result contract join.
- [Correction review receipt](../../../docs/evidence/phase17-review-pin-correction.json) — independent exact-tree review of both corrected pins and the matching admission-test source.
- `scripts/build-phase17-fixture.py` and `scripts/tests/test_phase17_fixture.py` — fixed-input validator, atomic metadata writer, and mutation controls.
- `runner/t64_real_fixture.c` — compile-time guarded include for the local row.
- `core/t64_phase17_boot_pins.h` and `core/tests/test_phase17_admission.c` — corrected exact identities and test expectation, committed separately as `109d26e` and `f2a1d8c`.

## Decisions Made

- Keep the adapted Simple 5x8 boot glyph table out of the private bootstrap build. Not committing or distributing it does not lift the FFC condition against modifying or adapting the typeface; no written permission is recorded.
- Preserve the original Wave 1 review receipt and bind the corrected source and matching test in a separate receipt.
- Keep the generated row strictly local and metadata-only; no candidate execution is part of this plan.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Corrected mismatched Phase 17 payload and ROM digest pins**
- **Found during:** Task 2, exact source parity check
- **Issue:** The byte arrays in the new core header did not decode to the immutable Phase 16 IPL3 payload and ROM digests.
- **Fix:** Corrected both byte arrays, updated the matching registered test's profile hash, and added an independent supplemental review receipt binding the exact source files and tree.
- **Files modified:** `core/t64_phase17_boot_pins.h`, `core/tests/test_phase17_admission.c`
- **Commits:** `109d26e`, `f2a1d8c`
- **Verification:** Exact-tree review passed; the rebuilt admission CTest and all three planned CTests passed.

## Issues Encountered

- The shared preflight did not reach later checks because historical commit `7cfefdd` still contains a private-path PII match. The current tree passes PII and rights scans; rewriting history is outside the authorized remedy.

## User Setup Required

None.

## Next Phase Readiness

- Plan 04 can consume the sealed fixed local identity and opt-in metadata row after the orchestrator commits this plan's work and updates phase bookkeeping.
- The ROM remains local-only, and the supervised candidate-run gate is still reserved for Plan 08.

## Self-Check: PASSED

- The Plan 03 summary file exists at the planned path.
- The binding, sidecar, generator, mutation tests, include guard, and independent review receipt exist and match the exact local Phase 17 identity.
- The review receipt's reviewed commit and tree are ancestors of the current branch with matching source hashes.
- No candidate or guest execution occurred.

---
*Phase: 17-exact-rom-boot-and-bounded-result*
*Completed: 2026-12-05*
