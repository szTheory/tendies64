---
phase: 17-exact-rom-boot-and-bounded-result
plan: "01"
subsystem: core
tags: [profile, rom-admission, boot, ipl3]
requires:
  - phase: 16-audited-guest-build-and-first-run
    provides: Exact local-only font-free ROM and immutable boot evidence
provides:
  - Exact Phase 17 profile and transactional ROM admission
  - Named 4 KiB prepared IPL3 entry with remaining ROM cartridge-backed
  - Admission refusal and non-advancing candidate-preparation harness
affects: [phase17-plan03, phase17-plan06, phase17-plan07]
actuals:
  tokens: 12958
  tasks: 2
  commits: 2
tech-stack:
  added: []
  patterns: ["Canonical digest-pinned profile identity", "Profile-specific prepared boot route"]
key-files:
  created:
    - core/t64_phase17_boot_pins.h
    - core/tests/test_phase17_admission.c
    - fixtures/phase17/boot-policy.json
  modified:
    - core/CMakeLists.txt
    - core/t64_machine.c
    - core/t64_isviewer.c
    - core/tests/test_boot_entry.c
key-decisions:
  - "Keep the new font-free profile separate from all 29 existing profile identities while reusing the state 14/22/27 model layout."
  - "Prepare only ROM bytes [0,4096) into SP DMEM [0,4096), enter at guest address 0xffffffffa4000040, and keep the rest cartridge-backed."
  - "Keep candidate preparation outside default CTest and never advance guest execution in that mode."
patterns-established:
  - "Bind a fixed profile to its descriptor digest, full ROM identity, packaged prefix, IPL3 payload, and committed boot policy."
  - "Refuse malformed or nonmatching ROMs transactionally before allocation or machine-state mutation."
requirements-completed: [BOOT-05, RUN-08, CORE-08]
coverage:
  - id: D1
    description: "The exact profile resolves through the public API and prepares a bounded, deterministic 4 KiB DMEM entry."
    requirement: BOOT-05
    verification:
      - kind: unit
        ref: "core/tests/test_boot_entry.c#unit.core.boot-entry"
        status: pass
      - kind: unit
        ref: "core/tests/test_phase17_admission.c#unit.core.phase17-admission"
        status: pass
    human_judgment: false
  - id: D2
    description: "Wrong, malformed, truncated, oversized, and forged-profile inputs preserve allocator and machine observations; the candidate mode has no guest-advance call."
    requirement: RUN-08
    verification:
      - kind: unit
        ref: "core/tests/test_phase17_admission.c#unit.core.phase17-admission (103 checks)"
        status: pass
      - kind: other
        ref: "source inspection: core/tests/test_phase17_admission.c --candidate path contains no t64_machine_advance call"
        status: pass
    human_judgment: false
  - id: D3
    description: "The Phase 17 policy and profile hash are pinned to the exact font-free ROM and prepared boot identity."
    requirement: CORE-08
    verification:
      - kind: other
        ref: "test_phase17_admission --profile-sha256 => b5156d83b3132bc1e836ec0b15458b032e3ce22e4c062fa206e1337bf5143b86"
        status: pass
      - kind: other
        ref: "shasum -a 256 fixtures/phase17/boot-policy.json matches T64_PHASE17_BOOT_POLICY_SHA256_BYTES"
        status: pass
    human_judgment: false
duration: 38m
completed: 2026-12-05
status: complete
---

# Phase 17 Plan 01 Summary

**A fixed font-free 4 MiB profile now admits the exact ROM transactionally and prepares its first 4 KiB through the public machine API.**

## Performance

- **Duration:** approximately 38 minutes
- **Started:** 2026-12-05T08:08:40Z
- **Completed:** 2026-12-05T08:46:32Z
- **Tasks:** 2
- **Files modified:** 7

## Accomplishments

- Added the canonical `ntsc-cart-4m-libdragon-fontfree-v1` descriptor with profile, full-ROM, packaged-prefix, IPL3 payload, and boot-policy pins.
- Added fail-closed profile and ROM admission checks before allocating or replacing machine state. The prepared route copies exactly 4096 bytes from ROM offset 0 to SP DMEM offset 0 and starts at guest PC `0xffffffffa4000040`.
- Added public API refusal coverage, a profile-hash sealing mode, and a non-CTest candidate preparation mode. The latter checks DMEM, seed, cartridge reads, exact image identity, reset determinism, and refusal behavior without advancing guest execution.

## Task Commits

1. **Task 1 and coupled consumer task 2** - `4267c1c` (`feat(phase-17): add exact prepared boot profile`)
2. **Plan metadata** - recorded in the following documentation commit.

The code and consumer harness share one commit because the profile implementation and its public admission tests form a coupled boundary.

## Verification

- Focused native build passed.
- `ctest -N` enumerated exactly the three planned tests; `unit.core.phase17-admission`, `unit.core.boot-entry`, and `unit.core.profile.v27-predicate-matrix` passed (2.30 seconds total).
- The profile sealing mode returned `b5156d83b3132bc1e836ec0b15458b032e3ce22e4c062fa206e1337bf5143b86`.
- Rights, provenance, PII-tree, and `git diff --check` scans passed.
- The shared source-aware preflight passed its static guards, plan lint, and prior-profile sweep, then failed at the existing Ubuntu `-Werror=format-truncation` in `runner/tests/test_state_runner.c:2531`. That file is unchanged by this plan. The scoped native build and three required CTests passed.
- The non-CTest `--candidate PATH` mode was not invoked. No production candidate run or guest execution occurred.

JUnit and CTest logs are retained in `<local-temp>/tendies64-p17-01.8E8hLs/`; the final JUnit SHA-256 is `452403803d9207a30b332e698becb440212c3f26d1622790d3014d251834ae9f`, and the final `LastTest.log` SHA-256 is `bea612367417d6ff11d2d253595c7e1a92be9283b0d0b350a4201d7db19a238d`.

## Files Created or Modified

- `core/t64_phase17_boot_pins.h` - immutable Phase 17 profile, ROM, asset, payload, and policy pins.
- `fixtures/phase17/boot-policy.json` - independently readable exact boot and prepared-memory policy.
- `core/t64_machine.c` - profile lookup, descriptor verification, ROM preflight, and prepared entry.
- `core/t64_isviewer.c` - selects the profile in the existing modeled ISViewer path.
- `core/tests/test_boot_entry.c` - public lookup/create/admission refusal smoke.
- `core/tests/test_phase17_admission.c` - refusal preservation tests and explicit non-advancing candidate mode.
- `core/CMakeLists.txt` - registers the isolated admission test with no runtime candidate path.

## Decisions Made

- Preserved all existing profile IDs and root fixture/oracle identities.
- Reused the existing RDRAM B/T1 software seed and no-save storage layout; the new profile remains separately digest-pinned.
- Kept the boot font-free. No stock font or stock IPL3 bytes are used.

## Deviations from Plan

None in implementation scope. The broad Linux preflight remains limited by the unchanged warning recorded above; scoped verification passed.

## Issues Encountered

The executor sandbox could not write `.git/index.lock`. The authorized parent commit route staged and committed the reviewed Phase 17 files as `4267c1c`; no Git metadata workaround was used.

## User Setup Required

None.

## Next Phase Readiness

Ready for Plan 17-02's independent review of this exact committed tree. The preflight warning in `runner/tests/test_state_runner.c:2531` remains visible for review but does not affect the focused build or admission controls.

---
*Phase: 17-exact-rom-boot-and-bounded-result*
*Completed: 2026-12-05*
