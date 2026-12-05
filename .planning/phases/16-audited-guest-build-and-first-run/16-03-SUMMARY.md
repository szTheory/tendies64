---
phase: 16-audited-guest-build-and-first-run
plan: "03"
subsystem: build
tags: [libdragon, n64.mk, z64, ipl3, rights, run-binding, local-only]

requires:
  - phase: 16-06
    provides: Independent Wave 1 review bound to the exact source-derived font-free boot route.
  - phase: 16-01
    provides: Pinned private toolchain, SDK source closure, and reviewed loader derivation.
  - phase: 16-02
    provides: Independently authored output contract, input schedule, and exact case inventory.
provides:
  - Private 5,584-byte custom font-free IPL3 header and 131,072-byte libdragon ROM with measured composition.
  - One phase-local manifest entry and a pre-run binding for source, rights, ROM, boot bytes, contract, case set, and completion instruction.
  - Portable build evidence and ignored per-member rights, tool, ELF, packaging, and refusal ledgers.
affects: [16-07, 16-04]

actuals:
  tokens: 9994
  tasks: 2
  commits: 2
commits: 2
plan_head_before: f188edda32bc41602a4238958c8e10ccd1f637bc
plan_head_after: d3ef69e2a39dbce9e9b7278194e11047c1191457

tech-stack:
  added: []
  patterns:
    - Exact hash-checked source overlay for a private offline custom IPL3 build.
    - One-way build evidence digest in a local-only pre-run binding.
key-files:
  created:
    - fixtures/phase16/manifest.json
    - fixtures/phase16/run-binding.json
    - docs/evidence/phase16-guest-build.md
  modified: []
key-decisions:
  - "Use only the reviewed source-derived font-free IPL3 loader; stock IPL3, stock/default header bytes, and adapted boot glyphs remain excluded."
  - "Keep the generated ROM local-only, ignored, unregistered, and without a runtime profile ID."
  - "Bind the independent contract and linked BREAK code-13 instruction before any supervisor or guest execution."
patterns-established:
  - "Before local use, bind the exact custom header and embedded IPL3 span to ROM composition and source identity."
  - "Keep per-member archive identities and local-use notices beside ignored generated build outputs, with a portable evidence digest in the manifest binding."
requirements-completed: [TOOL-01, RIGHTS-01]

coverage:
  - id: D1
    description: "Private custom font-free IPL3 header and standard ROM are byte-composed from the explicit header, compressed ELF, symbols, TOC, and padding."
    requirement: TOOL-01
    verification:
      - kind: other
        ref: "python3 -B build/phase16/guest/verify-phase16-seal.py --root ."
        status: pass
    human_judgment: false
  - id: D2
    description: "One local-only manifest entry and its member-level source and rights evidence match the generated ROM."
    requirement: RIGHTS-01
    verification:
      - kind: other
        ref: "build/gate/tools/manifest/t64-manifest-check --schema fixtures/manifest.schema.json fixtures/phase16/manifest.json"
        status: pass
      - kind: other
        ref: "scripts/rights-scan.sh --tree; scripts/check-provenance.sh; scripts/pii-scan.sh --tree"
        status: pass
    human_judgment: false
  - id: D3
    description: "Pre-run binding fixes the contract, case inventory, ROM, custom boot span, and completion instruction before execution."
    verification:
      - kind: other
        ref: "python3 -B build/phase16/guest/exercise-seal-refusals.py"
        status: pass
    human_judgment: false

duration: 74min
completed: 2026-12-04
status: complete
---

# Phase 16 Plan 03: Custom Boot and Sealed Guest Build Summary

**Private libdragon ROM built through the reviewed font-free IPL3 path and sealed to exact source, rights, byte composition, cases, and completion code.**

## Performance

- **Duration:** 74 minutes
- **Started:** 2026-12-05T02:22:14Z
- **Completed:** 2026-12-05T03:36:43Z
- **Tasks:** 2/2
- **Files modified:** 3

## Accomplishments

- Built the 5,584-byte source-derived font-free header and the 131,072-byte standard big-endian z64 ROM in the pinned offline image. The guest and supervisor were not executed.
- Recorded exact header, ROM, ELF, symbol, TOC, alignment, padding, linked-member, tool, and rights identities in [the build evidence](../../../docs/evidence/phase16-guest-build.md) and ignored local ledgers.
- Added one schema-checked `phase16-libdragon-guest` manifest entry with only `local-only` distribution and a build binding for the exact guest source, independent contract, case set, completion PC, and custom boot bytes.
- Confirmed the unique completion symbol’s code-13 BREAK instruction survives the packager’s raw LZ4 segment transform byte-for-byte.
- Ran nine disposable tamper controls. Each refused the altered header, embedded boot bytes, ROM, member list, rights state, distribution lane, payload path, manifest digest, or completion PC at the expected guard; temporary copies were removed.

## Task Commits

1. **Task 1: Build one standard ROM with the verified custom font-free boot image** — `d2e22c3` (`docs`)
2. **Task 2: Seal exact composition, completion instruction and local fixture identity before use** — `d3ef69e` (`feat`)

## Files Created/Modified

- [phase16-guest-build.md](../../../docs/evidence/phase16-guest-build.md) — portable build, byte-composition, rights, and refusal evidence.
- [manifest.json](../../../fixtures/phase16/manifest.json) — one local-only artifact entry; no payload path.
- [run-binding.json](../../../fixtures/phase16/run-binding.json) — build-bound ROM, custom boot, rights ledger, case, transcript, and completion identities.

## Decisions Made

- Used only the reviewed source-derived font-free boot loader. The stock/default IPL3 and generated header, adapted boot glyph table, and external boot font remain excluded.
- Preserved the root fixture manifest and existing oracle pin. The phase-local ROM remains ignored and unregistered with `profile_id: null`.
- The evidence records one separate SDK graphics fallback font linked from `include/font.h` under the pinned root Unlicense. This generic graphics font is distinct from the excluded IPL3 error font; “font-free” describes the generated boot image and error-display path.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Used the pinned n64tool build flags after a standalone strict compile failed**
- **Found during:** Task 1 (Build one standard ROM with the verified custom font-free boot image)
- **Issue:** A first host-only `-Werror` compile rejected existing ignored-result warnings in pinned `n64tool.c`.
- **Fix:** Built n64tool through the pinned SDK `tools` Makefile flags, including its configured `-Wno-unused-result`; no SDK source changed.
- **Files modified:** `docs/evidence/phase16-guest-build.md`
- **Verification:** The exact packager include dependency named only the project-authored no-payload `ipl3.h`; guarded custom-header invocation succeeded.
- **Committed in:** `d2e22c3`

**2. [Rule 3 - Blocking] Removed an `LDFLAGS=-t` override from the guest link command**
- **Found during:** Task 1 (Build one standard ROM with the verified custom font-free boot image)
- **Issue:** The override replaced `n64.mk` target link flags and left libdragon/syscall symbols unresolved.
- **Fix:** Re-ran the normal pinned target with no `LDFLAGS` override.
- **Files modified:** `docs/evidence/phase16-guest-build.md`
- **Verification:** The normal target linked libdragon libraries, compressed the ELF, and produced the sealed ROM.
- **Committed in:** `d2e22c3`

**Total deviations:** 2 auto-fixed blocking issues. The final build uses the plan’s pinned recipe and reviewed custom-header route.

## Issues Encountered

- The linker warned that the boot ELF has no `_start` entry symbol. This is retained in the raw log; this plan validated section placement and bytes and made no boot/runtime execution claim.
- One initial dry-run assertion assumed GNU make printed only the selected conditional branch. It was corrected to verify every printed branch carries exactly one identical custom-header argument.
- The boot linker and assembler emitted unused-function and float-register warnings from the pinned source. These remain visible in the private logs and did not alter the measured composition.

## User Setup Required

None.

## Next Phase Readiness

The manifest, binding, portable evidence, and ignored member ledger are ready for the independent Plan 16-07 composition and rights review. Plan 16-04 remains after that review; this plan did not authorize or perform a guest or supervisor run.

---
*Phase: 16-audited-guest-build-and-first-run*
*Completed: 2026-12-04*

## Self-Check: PASSED

- SUMMARY exists and records the two measured task commits.
- Both task commits are ancestors of the current plan head.
- The local-only manifest, binding, rights ledger references, and byte-composition verifier pass.
- The root fixture manifest is unchanged; task commits contain no file deletions.
