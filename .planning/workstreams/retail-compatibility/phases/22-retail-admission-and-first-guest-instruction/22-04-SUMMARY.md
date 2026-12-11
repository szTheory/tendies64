---
phase: 22-retail-admission-and-first-guest-instruction
plan: 04
subsystem: tools
tags: [retail-probe, stdin-only, compact-json, bounded-run, privacy, component-test]

# Dependency graph
requires:
  - phase: 22-retail-admission-and-first-guest-instruction
    plan: 03
    provides: the retail boot entry, the synthetic fixture and the bounded-run bounds
provides:
  - tools/retail-probe/t64_retail_probe.c, a stdin-only probe that classifies, admits and bounds the first instruction
  - the shared trace decoder, exit classifier and single compact-JSON formatter
  - harness.retail.probe and unit.tool.retail-probe-format in the gate inventory
affects: [22-05 evidence and local receipt]

actuals:
  tokens: 8045
  tasks: 4
  commits: 4
  plan_head_before: ce8cbf765bc5891eb8e90b73132a104d539e1578
  plan_head_after: 4d8eaeec56bad1a9519019a118fa2a6743ca7c54

tech-stack:
  added: []
  patterns:
    - "The probe reads fd 0 only, capped at 64 MiB + 1, and never opens or prints a path"
    - "One compact-JSON producer owns the fixed key order; the harness pins the key set and the no-space shape"
    - "A no-retirement stop or a dropped record is stalled/lost, never a pass"
    - "The allocator mirrors runner/t64_real.c including the pointer-size alignment raise"
    - "Decode, exit classification and format are proven by synthetic trace records, not a production image or test hook"

key-files:
  created:
    - tools/retail-probe/CMakeLists.txt
    - tools/retail-probe/t64_retail_probe.c
    - tools/retail-probe/t64_retail_probe_common.h
    - tools/retail-probe/t64_retail_probe_common.c
    - tools/retail-probe/test_retail_probe_format.c
    - scripts/tests/test_retail_probe.py
  modified:
    - scripts/check-test-inventory.sh

key-decisions:
  - "Task 1 committed the refusal/oversize path with a transitional ok line that always exits 1; Task 2 replaced it with the bounded run so no intermediate commit encoded a false pass."
  - "The probe accumulates drained trace records (1024 slots) and counts overflow as dropped, so an excessive stall is reported lost rather than guessed."
  - "The wall deadline is checked before each one-tick advance; the first retirement still ends the run literally at tick 1."
  - "The production CIC table and admission path are untouched; the synthetic fixture is refused publicly and the success-path decode/format is proven by the component test."

requirements-completed: [BOOT-11]

coverage:
  - id: D1
    description: "The probe reads only stdin (never a path) and refuses empty input with exit 2 and an image above 64 MiB with admission oversize and exit 1."
    requirement: BOOT-11
    verification:
      - kind: automated
        ref: "ctest -R '^harness\\.retail\\.probe$' (empty, oversize cases)"
        status: pass
    human_judgment: false
  - id: D2
    description: "The generated fixture yields exactly one compact JSON line with the fixed allowed key set, admission invalid_rom and no path/title/digest/slash."
    requirement: BOOT-11
    verification:
      - kind: automated
        ref: "ctest -R '^harness\\.retail\\.probe$' + sh scripts/pii-scan.sh --tree"
        status: pass
    human_judgment: false
  - id: D3
    description: "A synthetic CPU_ENTRY + CPU_RETIREMENT decodes to (pc, opcode, tick) with retired true, stalled false and exit 0, and formats the exact pinned line; a no-retirement set is stalled with exit 1 and dropped records report lost."
    requirement: BOOT-11
    verification:
      - kind: unit
        ref: "ctest -R '^unit\\.tool\\.retail-probe-format$'"
        status: pass
    human_judgment: false
  - id: D4
    description: "The gate inventory lists exactly harness.retail.probe and unit.tool.retail-probe-format once and the whole tree passes the PII scan."
    verification:
      - kind: automated
        ref: "sh scripts/check-test-inventory.sh --preset gate"
        status: pass
    human_judgment: false

duration: 2min
completed: 2026-12-11
status: complete
---

# Phase 22 Plan 04: Local Retail Probe and Sanitized First-Instruction Line Summary

**A stdin-only probe classifies and admits an image under the retail profile, runs the first instruction under the locked bounds, and emits one compact sanitized JSON line whose decode/format is proven by synthetic trace records**

## Performance

- **Duration:** ~2 min
- **Tasks:** 4
- **Files modified:** 7 (6 created, 1 modified)

## Accomplishments

- Added `tools/retail-probe/` with a CMake target built from the tools glob (no root CMake edit). The probe reads `STDIN_FILENO` in an EINTR-retrying loop into one buffer capped at 64 MiB + 1 bytes, accepts no argument, and never opens, stats or prints a path.
- The refusal paths print exactly one JSON line: `oversize` above 64 MiB, `invalid_rom` for malformed/unknown-CIC classification and for an admission refusal, then exit 1. Empty input and read/allocation errors exit 2.
- The allocator copies `runner/t64_real.c` exactly: it captures the requested alignment, raises it to `sizeof(void *)` when smaller, calls `posix_memalign`, and stores data/capacity/alignment; release calls `free`.
- Added the shared `t64_retail_decode_run` (first `CPU_ENTRY` to `entry_pc`, first `CPU_RETIREMENT` to `(pc, opcode, tick)`), `t64_retail_exit_code` (0 only on retirement), and the single compact-JSON formatter with fixed key order and no spaces.
- The bounded run advances one guest tick at a time to the 1,000,000-tick bound, drains the trace after each step, checks a 30,000 ms `CLOCK_MONOTONIC` deadline first, and stops on the first retirement, a non-bound stop, the bound or the wall. Non-retired and dropped-record outcomes are stalled/lost.
- `test_retail_probe_format` feeds synthetic records and pins the exact compact JSON line for a retirement and a no-retirement set, plus the lost-records label. `test_retail_probe.py` pins the allowed key set, compact shape, forbidden strings, the fixture refusal, one-byte input, empty input and a 64 MiB + 1 oversize image generated in memory.
- Registered `harness.retail.probe` and `unit.tool.retail-probe-format` in `PHASE22_TESTS`.

## Task Commits

Each task was committed atomically:

1. **Task 1: Stdin to sanitized refusal line** - `bca3c4c5` (feat)
2. **Task 2: Bounded first-instruction run and stalled reporting** - `fa1ec1dc` (feat)
3. **Task 3: Decode and compact JSON component test** - `2108dc36` (test)
4. **Task 4: Sanitization, oversize and inventory controls** - `4d8eaeec` (test)

**Plan metadata:** committed separately (docs: complete plan)

_Plan head before execution: `ce8cbf765bc5891eb8e90b73132a104d539e1578`._

## Files Created/Modified

- `tools/retail-probe/CMakeLists.txt` - probe target, fixture dependency and the two tests
- `tools/retail-probe/t64_retail_probe.c` - fd-0 reader, classifier, allocator, bounded run, output
- `tools/retail-probe/t64_retail_probe_common.h` - run outcome, stop enum and shared declarations
- `tools/retail-probe/t64_retail_probe_common.c` - trace decode, exit classification, compact JSON
- `tools/retail-probe/test_retail_probe_format.c` - synthetic-record component test
- `scripts/tests/test_retail_probe.py` - JSON shape, refusal, empty, one-byte and oversize controls
- `scripts/check-test-inventory.sh` - the two Phase 22 gate names

## Decisions Made

- Task 1's ok path was deliberately transitional (always exit 1, no retirement); Task 2 replaced it in the next commit so no committed state could report a pass without a `CPU_RETIREMENT`.
- The trace accumulator holds 1024 records (4 x the trace queue) and counts overflow as a dropped record, so a long stall is reported `lost` rather than treated as an observation.
- The wall deadline check precedes every advance rather than following it, keeping the first-retirement stop literal and avoiding an unbounded extra step at the deadline.
- No production CIC table entry or production test hook was added; the successful decode/format path is proven by synthetic records.

## Deviations from Plan

None - plan executed as written. The only staged choice was Task 1's transitional `ok` output, replaced within the same plan by Task 2 as the plan's task split implies.

## Known Stubs

None.

## Issues Encountered

None.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- `t64-retail-probe` is ready for plan 22-05's local receipt producer and shell wrapper.
- The one manual verification remains a real owner-held production-CIC ROM piped to the probe; CI proves the refusal, oversize, shape and decode/format paths without retail content.
- No blockers.

---

*Phase: 22-retail-admission-and-first-guest-instruction*
*Completed: 2026-12-11*

## Self-Check: PASSED

- FOUND: tools/retail-probe/t64_retail_probe.c
- FOUND: tools/retail-probe/t64_retail_probe_common.h
- FOUND: tools/retail-probe/t64_retail_probe_common.c
- FOUND: tools/retail-probe/test_retail_probe_format.c
- FOUND: scripts/tests/test_retail_probe.py
- FOUND: bca3c4c5, fa1ec1dc, 2108dc36, 4d8eaeec
