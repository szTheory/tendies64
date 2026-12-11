---
phase: 22-retail-admission-and-first-guest-instruction
plan: 03
subsystem: core
tags: [retail-entry, ipl3, dmem-copy, synthetic-fixture, stalled-vs-retired, ctest-inventory]

# Dependency graph
requires:
  - phase: 22-retail-admission-and-first-guest-instruction
    plan: 02
    provides: the transactional retail admission branch and the internal caller-table seam
provides:
  - static prepare_retail_entry (copy [0x40,0x1000) to DMEM 0x40, entry PC 0xA4000040)
  - the retail branch in reset_guest_state, dispatched before the open-IPL3 branches
  - scripts/build-retail-fixture.py, a stdlib-only deterministic 4 MiB authored .z64 generator
  - the t64-retail-fixture target and T64_TEST_RETAIL_ROM_PATH wiring
  - unit.core.retail-boot (entry, file fixture, public refusal, stall, bounds)
affects: [22-04 local probe, 22-05 evidence]

actuals:
  tokens: 5827
  tasks: 3
  commits: 3
  plan_head_before: de0f7950683e8325b71564d1d6762de5154b3436
  plan_head_after: e6855e71a60dfe3933b646b988d31577bcb84a99

tech-stack:
  added: []
  patterns:
    - "HLE PIF pre-IPL3 entry: copy exactly the 0xFC0 ROM window to DMEM 0x40, enter at 0xA4000040"
    - "No boot-info block at DMEM 0x40: that address holds the first IPL3 instruction"
    - "Authored fixtures generated into ignored build/fixtures by a stdlib-only script; never committed or manifested"
    - "A no-retirement bounded run is stalled (a distinct boolean), never a pass"

key-files:
  created:
    - core/tests/test_retail_boot.c
    - scripts/build-retail-fixture.py
  modified:
    - core/t64_machine.c
    - core/CMakeLists.txt
    - scripts/check-test-inventory.sh
    - docs/spec/profile-membership-sites.txt

key-decisions:
  - "prepare_retail_entry reuses prepare_vr4300_software_seed and records the chosen s3..s7/CP0 values as software inputs; no post-copy DMEM write occurs."
  - "The synthetic fixture is admitted only through t64_internal_admit_rom_with_cic_table with an authored one-entry table; the public path refuses it as an unknown CIC."
  - "The unsupported-stop opcode is an undefined CACHE operation (0xBC1C0000), not 0x7000003F: the latter is a reserved SPECIAL2 encoding that raises a reserved-instruction exception and retires after the exception vector."

patterns-established:
  - "Bounded-run helper measures retired/stalled from the CPU_RETIREMENT trace, not from a host guess"

requirements-completed: [BOOT-11]

coverage:
  - id: D1
    description: "Admission under the retail profile enters at 0xA4000040, copies the exact [0x40,0x1000) window to DMEM 0x40, and emits CPU_ENTRY at that PC."
    requirement: BOOT-11
    verification:
      - kind: unit
        ref: "ctest -R '^unit.core.retail-boot$' (case_entry, case_file_fixture)"
        status: pass
    human_judgment: false
  - id: D2
    description: "The first CPU_RETIREMENT is at tick 1 with pc 0xA4000040 and opcode 0x24080001 under an instruction-count request of 1; exactly one retirement is observed."
    requirement: BOOT-11
    verification:
      - kind: unit
        ref: "ctest -R '^unit.core.retail-boot$' (case_entry, case_file_fixture)"
        status: pass
    human_judgment: false
  - id: D3
    description: "The synthetic fixture is exactly 4194304 deterministic bytes generated without network or pinned-IPL3 dependency, and the public admission path refuses it."
    requirement: BOOT-11
    verification:
      - kind: automated
        ref: "cmake --build build/gate --target t64-retail-fixture + wc -c + grep -nE 'https?://|urllib|requests|ipl3_compat' + ctest"
        status: pass
    human_judgment: false
  - id: D4
    description: "An unsupported first instruction retires nothing, stops with T64_STOP_REASON_CPU_UNSUPPORTED, and is recorded as stalled, not pass."
    requirement: BOOT-11
    verification:
      - kind: unit
        ref: "ctest -R '^unit.core.retail-boot$' (case_stall)"
        status: pass
    human_judgment: false
  - id: D5
    description: "The guest tick bound is 1,000,000 and the wall deadline is 30,000 ms; the exact gate inventory and membership site list are current."
    verification:
      - kind: automated
        ref: "sh scripts/check-test-inventory.sh --preset gate + python3 -B scripts/list-membership-sites.py --check docs/spec/profile-membership-sites.txt"
        status: pass
    human_judgment: false

duration: 8min
completed: 2026-12-11
status: complete
---

# Phase 22 Plan 03: Retail Boot Entry and First Guest Instruction Summary

**Enter the ROM's own IPL3 from an authored synthetic .z64 at DMEM 0x40 / PC 0xA4000040 and record the first instruction retirement at tick 1, with a stall distinguishable from a pass**

## Performance

- **Duration:** ~8 min
- **Started:** 2026-12-11T05:14:10Z
- **Completed:** 2026-12-11T05:21:34Z
- **Tasks:** 3
- **Files modified:** 6 (2 created, 4 modified)

## Accomplishments

- Added static `prepare_retail_entry`: it sets the boot record from the retail pins, copies exactly the 0xFC0-byte `[0x40,0x1000)` window into RSP DMEM at offset 0x40, copies the profile's (zero) asset/payload/policy digests, and calls `prepare_vr4300_software_seed`. No boot-info block is written at DMEM 0x40, so the first IPL3 instruction survives.
- Dispatched the retail profile in `reset_guest_state` before the phase-17 and open-IPL3 branches.
- Added `scripts/build-retail-fixture.py`, a deterministic standard-library-only generator of a 4 MiB big-endian `.z64` with the canonical header, `NSME` game code and a 0xFC0-byte stub whose first word is `0x24080001`. It writes only under `build/fixtures`, refuses any other output with exit 2, and contains no URL, network import or pinned-IPL3 reference.
- Added the `t64-retail-fixture` target and `T64_TEST_RETAIL_ROM_PATH` wiring, and extended `unit.core.retail-boot` to admit the file fixture through the internal seam, assert the same `(pc, opcode, tick)` triple, and prove the public `t64_machine_admit_rom` refuses the authored CRC as an unknown CIC.
- Added the stall case: an undefined CACHE instruction retires nothing, stops with `T64_STOP_REASON_CPU_UNSUPPORTED`, and is recorded as `stalled` with `retired == false`.
- Added the positive bound assertions (exactly one retirement, `T64_STOP_REASON_INSTRUCTION_COUNT`) and pinned the 1,000,000-tick and 30,000 ms constants.

## Task Commits

Each task was committed atomically:

1. **Task 1: End-to-end retail entry** - `c024bc46` (feat)
2. **Task 2: Synthetic fixture and file-driven boot test** - `71a5290c` (feat)
3. **Task 3: Stall and exact-one-retirement bounds** - `e6855e71` (test)

**Plan metadata:** committed separately (docs: complete plan)

_Plan head before execution: `de0f7950683e8325b71564d1d6762de5154b3436`._

## Files Created/Modified

- `core/t64_machine.c` - static `prepare_retail_entry` and the `reset_guest_state` retail branch
- `core/tests/test_retail_boot.c` - entry, file fixture, public refusal, stall and bound cases
- `scripts/build-retail-fixture.py` - deterministic stdlib-only synthetic `.z64` generator
- `core/CMakeLists.txt` - `t64-retail-fixture` target and `T64_TEST_RETAIL_ROM_PATH` wiring
- `scripts/check-test-inventory.sh` - `unit.core.retail-boot` in the exact gate inventory
- `docs/spec/profile-membership-sites.txt` - regenerated `reset_guest_state` membership row

## Decisions Made

- `prepare_retail_entry` records the prepared s3..s7/CP0 seed values as software inputs, exactly like the existing VR4300 entry; the plan's seed_reset_version is 3 under a T1 policy and 2 otherwise (the retail tuple resolves to the T1 path through the widened state-27 predicate).
- The DMEM copy and the `boot.dmem_offset == 0x40` assert replace a direct "no post-copy write" observation: the test proves the DMEM window still equals the authored stub after admission.
- The file fixture is the canonical shape; the in-memory builder is kept as the control, and the public refusal is asserted on the file bytes.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Replaced the plan's "explicit unsupported stop" opcode**
- **Found during:** Task 3
- **Issue:** The plan named `0x7000003F` as the explicit unsupported stop. On the retail tuple that encoding is a reserved SPECIAL2 instruction and raises a reserved-instruction exception (code 10), which vectors to `0x80000180` and then retires, so the run stopped at the tick bound with 7 retirements instead of the required no-retirement stall.
- **Fix:** Used `0xBC1C0000`, an undefined CACHE operation, which the VR4300 decode path reports via `cpu_stop_unsupported` without retiring. The stall case now asserts `T64_STOP_REASON_CPU_UNSUPPORTED`, zero retirements and `stalled == true`.
- **Files modified:** `core/tests/test_retail_boot.c`
- **Commit:** `e6855e71`

## Known Stubs

None.

## Issues Encountered

The `0x7000003F` reserved-instruction behavior above; resolved with the undefined CACHE opcode and documented as a Rule 1 deviation.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- `prepare_retail_entry` and the authored fixture are in place for plan 22-04 (the local probe reading from fd/stdin).
- The first-instruction record is provable from authored data with no retail content, and the stall outcome is a distinct boolean.
- No blockers.

---
*Phase: 22-retail-admission-and-first-guest-instruction*
*Completed: 2026-12-11*

## Self-Check: PASSED
