---
phase: 22-retail-admission-and-first-guest-instruction
plan: 02
subsystem: core
tags: [crc32, cic-classification, admission-predicate, transactional-refusal, caller-table-seam]

# Dependency graph
requires:
  - phase: 22-retail-admission-and-first-guest-instruction
    plan: 01
    provides: the descriptor-15 retail profile id and is_retail_profile identity predicate
provides:
  - reflected IEEE CRC-32 over the normalized IPL3 window [0x40, 0x1000)
  - the five-row published CIC production table behind t64_rom_cic_production_table
  - the canonical-length/order/category/destination/CRC retail predicate
  - t64_internal_admit_rom_with_cic_table, a white-box caller-table admission seam
  - a public t64_machine_admit_rom that can only pass the production table
  - the refusal matrix proving unchanged digest, size, header, profile hash and allocator counts
  - unit.core.retail-admission in the exact gate inventory
affects: [22-03 retail boot entry, 22-04 probe, 22-05 evidence]

actuals:
  tokens: 9400
  tasks: 4
  commits: 4

tech-stack:
  added: []
  patterns:
    - "CIC identification is a CRC-32 over the normalized [0x40,0x1000) window, not the IPL3 ROM checksum"
    - "Published constants stay in the production table; authored fixtures cross an internal caller-table seam only"
    - "Retail admission refuses before candidate_prepare, so refusal is transactional by construction"

key-files:
  created:
    - core/tests/test_retail_admission.c
  modified:
    - core/t64_rom.c
    - core/t64_machine.c
    - core/t64_internal.h
    - core/t64_prefix.h
    - core/CMakeLists.txt
    - scripts/check-test-inventory.sh
    - docs/spec/profile-membership-sites.txt

key-decisions:
  - "Region is the destination byte 0x3E == 'E' plus category 0x3B == 'N'; checking only the category would admit PAL and Japanese Game Paks."
  - "The classifier reads the canonical image through a per-byte order transform rather than a 4 KiB stack window, keeping the frame under the 2048-byte -Wframe-larger-than limit."
  - "The public wrapper fetches the production table, so no caller can substitute a table on the public admission path."
  - "The internal seam refuses a NULL or empty table with T64_STATUS_INVALID_ARGUMENT before any state change."
  - "Malformed, wrong-region, non-canonical and unknown-CIC inputs are refused with T64_STATUS_INVALID_ROM, never admitted with a warning."

requirements-completed: [BOOT-10]

coverage:
  - id: D1
    description: "CRC32('123456789') is 0xCBF43926 and the in-core CRC agrees with an independent bit-by-bit reference; the production table holds exactly the five published identifiers and labels."
    requirement: BOOT-10
    verification:
      - kind: unit
        ref: "ctest -R '^unit.core.retail-admission$' (case_crc_known_answer, case_production_table)"
        status: pass
    human_judgment: false
  - id: D2
    description: "A matching caller-supplied entry returns OK with its label and the US region label; no match returns UNKNOWN_CIC; wrong order, non-canonical length, PAL destination and non-N category return MALFORMED."
    requirement: BOOT-10
    verification:
      - kind: unit
        ref: "ctest -R '^unit.core.retail-admission$' (case_classifier, case_canonical_lengths)"
        status: pass
    human_judgment: false
  - id: D3
    description: "The internal seam admits the authored 4 MiB image under its own one-entry table; the public path refuses the same bytes as an unknown CIC, and a NULL/empty table is INVALID_ARGUMENT."
    requirement: BOOT-10
    verification:
      - kind: unit
        ref: "ctest -R '^unit.core.retail-admission$' (case_seam_and_public_refusal)"
        status: pass
    human_judgment: false
  - id: D4
    description: "Every malformed/truncated/odd/oversize/PAL/non-N/unknown-CIC/overlap refusal returns T64_STATUS_INVALID_ROM with machine digest, content digest, image size, header, profile hash and allocator counts unchanged; .n64 and .v64 normalize to the .z64 digest."
    requirement: BOOT-10
    verification:
      - kind: unit
        ref: "ctest -R '^unit.core.retail-admission$' (case_refusal_matrix)"
        status: pass
    human_judgment: false
  - id: D5
    description: "repo.abi-prefix passes with the regenerated prefix header, the membership site list is current, and the exact gate inventory carries unit.core.retail-admission once."
    verification:
      - kind: automated
        ref: "ctest -R '^repo.abi-prefix$' + python3 -B scripts/list-membership-sites.py --check docs/spec/profile-membership-sites.txt + sh scripts/check-test-inventory.sh --preset gate"
        status: pass
    human_judgment: false

duration: 12min
completed: 2026-12-11
status: complete
---

# Phase 22 Plan 02: Retail Admission and CIC Identification Summary

**Published-CIC CRC-32 classification and a transactional retail admission predicate, with a production-only public table and an internal caller-supplied-table seam for authored fixtures**

## Performance

- **Duration:** ~12 min
- **Started:** 2026-12-11T05:02:00Z
- **Completed:** 2026-12-11T05:14:02Z
- **Tasks:** 4
- **Files modified:** 8 (1 created, 7 modified)

## Accomplishments

- Added `t64_crc32_ieee` as the reflected IEEE CRC-32 (polynomial `0xEDB88320`, initial and final `~0`) and `t64_retail_length_is_canonical` as the single source of the accepted {4, 8, 12, 16, 24, 32, 64} MiB set.
- Defined the production CIC table with exactly the five published identifiers and labels (6101, 6102, 6103, 6105, 6106) and no synthetic entries; the table stores only 32-bit identifiers and labels, no IPL3/PIF/firmware bytes.
- Implemented `t64_rom_retail_classify_with_table`, which refuses an unrecognized byte order, a non-canonical length, a category other than `N` at 0x3B or a destination other than `E` at 0x3E, and otherwise classifies the normalized `[0x40, 0x1000)` window. `t64_rom_retail_classify` is the production-table wrapper.
- Extracted the admission transaction into `t64_internal_admit_rom_with_cic_table` and made `t64_machine_admit_rom` a thin wrapper that fetches the production table, so the public path can never supply another table. The retail branch runs after preflight and before `t64_rom_candidate_prepare`.
- Added the retail id/hash mismatch to the defect recheck and a `T64_STATUS_INVALID_ARGUMENT` refusal for a NULL or empty caller table, both before any state change.
- Proved the refusal matrix: wrong magic, 4 MiB + 4, below-minimum truncation, odd length, above the 64 MiB maximum, PAL destination, non-N category, mutated-stub unknown CIC and machine-storage overlap all return `T64_STATUS_INVALID_ROM` with every snapshot unchanged; `.n64` and `.v64` encodings normalize to the `.z64` content digest.
- Registered `unit.core.retail-admission` in `core/CMakeLists.txt` and the exact gate inventory, and refreshed `core/t64_prefix.h` and `docs/spec/profile-membership-sites.txt`.

## Task Commits

Each task was committed atomically:

1. **Task 1: End-to-end CIC identification** - `9d38cceb` (feat)
2. **Task 2: Transactional retail admission branch and seam** - `01000a58` (feat)
3. **Task 3: Refusal matrix leaves state unchanged** - `bdf1637c` (test)
4. **Task 4: Register in the exact inventory** - `be7f365f` (chore)

**Plan metadata:** committed separately (docs: complete plan)

_Plan head before execution: `5b5f0321de87d37722386df0d34c7d35968bb1f1`._

## Files Created/Modified

- `core/t64_rom.c` - `t64_crc32_ieee`, canonical lengths, production CIC table, order-aware classifier
- `core/t64_machine.c` - `t64_internal_admit_rom_with_cic_table`, retail branch, production-table public wrapper
- `core/t64_internal.h` - `t64_cic_entry`, `t64_retail_rom_class`, `t64_retail_metadata` and the classifier/seam declarations
- `core/tests/test_retail_admission.c` - CRC known-answer, table, classifier, seam, public refusal and refusal matrix
- `core/t64_prefix.h` - regenerated internal rename header
- `core/CMakeLists.txt` - registers `unit.core.retail-admission`
- `scripts/check-test-inventory.sh` - PHASE22_TESTS carries both retail names
- `docs/spec/profile-membership-sites.txt` - refreshed admission site row

## Decisions Made

- Region is destination `0x3E == 'E'` plus category `0x3B == 'N'`; checking only `0x3B` would accept PAL and Japanese Game Paks (research pitfall 3).
- The classifier reads bytes through an order-aware `canonical_byte` helper instead of materializing the 0x1000-byte window on the stack; the first draft tripped the 2048-byte `-Wframe-larger-than` limit.
- The public wrapper owns the production-table lookup, so the caller-table seam is internal-only and unreachable from the public ABI.
- Authored fixture admission is proven only through the internal seam; the public path refuses the same bytes because the authored CRC is absent from the production table.

## Deviations from Plan

None - plan executed exactly as written.

## Issues Encountered

- The first classifier draft used a 4 KiB stack window and was rejected by `-Wframe-larger-than=2048`; replaced with an order-aware per-byte read and a streaming CRC. No behavior change.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- `t64_rom_retail_classify` and the transactional retail branch are in place for plan 22-03 (retail boot entry at DMEM `0x40` / PC `0xA4000040`).
- The public admission path carries only the five published identifiers; 22-03 can assume a retail machine only ever holds a canonical US image with a known CIC.
- No blockers.

---
*Phase: 22-retail-admission-and-first-guest-instruction*
*Completed: 2026-12-11*

## Self-Check: PASSED

- FOUND: core/tests/test_retail_admission.c
- FOUND: 9d38cceb, 01000a58, bdf1637c, be7f365f
