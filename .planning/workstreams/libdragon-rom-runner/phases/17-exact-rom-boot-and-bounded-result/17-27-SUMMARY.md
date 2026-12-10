---
phase: 17-exact-rom-boot-and-bounded-result
plan: "27"
subsystem: core-sp-dma
tags: [core-08, sp-dma, phase17-profile, zero-read, observer, tdd, halted]

requires:
  - phase: 17-26
    provides: ordered SP trace plumbing and the attempt-11 descriptor-span refusal
provides:
  - Profile-gated per-beat zero-read model wired into all four SP DMA sites
  - Exact 522-opportunity transfer, partial-crossing prefix plus zero tail, direct-completion and allocation-boundary tests
  - Four-site mutation ladder, including the ASan heap-buffer-overflow at the allocation boundary
  - Machine-contract paragraph for the Phase 17-only read-DMA zero-fill exception
  - First-read-only SP logging and a bounded tail-retaining SP log with a drop counter

affects: [CORE-08, BOOT-05, phase18]

actuals:
  tokens: 9900
  tasks: 3
  commits: 5

tech-stack:
  added: []
  patterns:
    - "Site-local is_phase17_profile predicate evaluated once per SP DMA site; no new state"
    - "Bounded tail ring for the observer SP log with an internal drop counter"

key-files:
  created:
    - .planning/phases/17-exact-rom-boot-and-bounded-result/deferred-items.md
  modified:
    - core/t64_sp.c
    - core/tests/test_sp_dma.c
    - docs/spec/machine-contract.md
    - runner/t64_phase17_observe.h
    - runner/t64_phase17_observe.c
    - runner/tests/test_phase17_observe.c
    - docs/spec/real-run-protocol.md

key-decisions:
  - "Zero beats flow through the existing RSP issue beat machinery; the model never memsets DMEM at issue time, so the measured 12 + 510 = 522 opportunity interval is preserved."
  - "The helper requires both is_phase17_profile (hash-pinned) and dram_to_sp at every site; writes, a same-tuple si-v3 profile, the rsp-functional profile, and an unadmitted machine all still refuse."
  - "The Phase 17 fixture takes the warm device policy version so the existing warm zero-source IMEM shape is exercised explicitly, and fills the three trailing RDP tables with a 0xA5 sentinel so a wrongly permitted read is observably nonzero."
  - "The observer counts every SP-range read but logs only the first, and rewrites the bounded SP log as a tail ring that drops and counts the oldest entries so the terminal record survives."
  - "The full local gate (L6) is blocked by a pre-existing, out-of-scope -Werror unused-function defect in runner/t64_result_check.c, reproduced unchanged at the plan base commit; it was not fixed here because it is outside this plan's scope."

requirements-completed: []

coverage:
  - id: D1
    description: "Phase 17 read DMA at or above profile.rdram_bytes completes through the beat machinery; in-range beats copy real RDRAM and out-of-range beats deliver zero with no out-of-bounds machine->ram index."
    requirement: CORE-08
    verification:
      - kind: unit
        ref: "core/tests/test_sp_dma.c#Phase 17 read DMA completes the measured 522-opportunity zero transfer"
        status: pass
      - kind: unit
        ref: "core/tests/test_sp_dma.c#Phase 17 read DMA delivers an in-range prefix and zero tail"
        status: pass
      - kind: unit
        ref: "core/tests/test_sp_dma.c#Phase 17 read DMA zero-fills the allocation-boundary row"
        status: pass
      - kind: unit
        ref: "core/tests/test_sp_dma.c#Phase 17 direct completion zero-fills out-of-range rows"
        status: pass
    human_judgment: false
  - id: D2
    description: "Isolation holds for same-tuple si-v3, rsp-functional, write direction, unadmitted machines, and IMEM; the four single-site mutations each fail a named test."
    requirement: CORE-08
    verification:
      - kind: unit
        ref: "core/tests/test_sp_dma.c#Phase 17 zero-read span stays refused on a same-tuple si-v3 profile"
        status: pass
      - kind: unit
        ref: "core/tests/test_sp_dma.c#Phase 17 zero-read span stays refused on the rsp-functional profile"
        status: pass
      - kind: automated
        ref: "build/17-27-mut-site1.log..site4.log + build/17-27-asan-mut-site3.log"
        status: pass
      - kind: integration
        ref: "ctest unit.core.warm-device-policy"
        status: pass
    human_judgment: false
  - id: D3
    description: "The machine contract documents the Phase 17-only read zero-fill exception with unchanged timing and the unchanged write refusal."
    verification:
      - kind: unit
        ref: "docs/spec/machine-contract.md SP DMA model paragraph"
        status: pass
    human_judgment: false
  - id: D4
    description: "The observer counts every SP-range read but logs only the first, and the bounded SP log retains a tail with a drop count."
    requirement: CORE-08
    verification:
      - kind: unit
        ref: "runner/tests/test_phase17_observe.c#records the whole run's ordered SP register and DMA trace"
        status: pass
      - kind: unit
        ref: "runner/tests/test_phase17_observe.c#retains the SP-log tail and drops the oldest entries"
        status: pass
      - kind: unit
        ref: "runner/tests/test_real_run_v1.c"
        status: pass
    human_judgment: false
  - id: D5
    description: "The full local gate (sh scripts/gate.sh) exits 0."
    verification:
      - kind: automated
        ref: "sh scripts/gate.sh"
        status: fail
    human_judgment: true
    rationale: "The gate build fails on a pre-existing, out-of-scope -Werror unused-function defect in runner/t64_result_check.c (real_run_parse_bound), reproduced identically at the plan base commit 4ca07e5. Fixing it is a new numbered defect-fix plan; this plan's own L1-L5 ladder, core-lint, and inventory selftest are green."

duration: 28min
completed: 2026-12-10
status: halted
---

# Phase 17 Plan 27: Faithful per-beat zero-read model Summary

**The Phase 17 profile now admits a read DMA into the unpopulated RDRAM aperture through the existing 12 + payload/8 beat machinery: the measured stage3 transfer takes exactly 522 opportunities, zeroes DMEM 0x10..0xfff, preserves 0x00..0x0f, holds DMA_BUSY to tick 521 and clears it at 522, and a partial crossing yields a real prefix plus a zero tail. All four sites are independently wired and a four-site mutation ladder is RED, including an ASan heap-buffer-overflow at the allocation boundary. The plan is halted only because the full local gate (L6) is blocked by a pre-existing, out-of-scope -Werror defect unrelated to this plan.**

## Performance

- **Duration:** ~28 min
- **Started:** 2026-12-10T02:27:50Z
- **Completed:** 2026-12-10
- **Tasks:** 3 of 3 complete
- **Files modified:** 7 source/spec files (plus this summary and deferred-items.md)

## Accomplishments

- Added `phase17_zero_read_transfer` and wired it independently into `decode_descriptor`, `t64_sp_rsp_dma_preflight`, `t64_sp_rsp_dma_commit`, and `t64_sp_complete`. On the Phase 17 profile only, a read DMA at or above `profile.rdram_bytes` completes through the existing beat machinery; in-range beats copy real RDRAM and out-of-range beats deliver zero without ever indexing `machine->ram` at or above the span. Writes and every other profile keep the full-row refusal; no descriptor, state, or digest member was added.
- Added Tests A-D: the exact measured 522-opportunity transfer (DMA_BUSY held to tick 521, cleared at 522, DMEM 0x10..0xfff zero, 0x00..0x0f preserved), the partial crossing (real prefix + zero tail at the 4 MiB boundary), the direct `t64_sp_complete` zero-fill, and the allocation-boundary row. The three trailing RDP tables are filled with a `0xA5` sentinel so a wrongly permitted read is observably nonzero.
- Added the isolation controls (same-tuple si-v3, rsp-functional, write direction, unadmitted machine) and the warm/non-warm IMEM controls; `unit.core.warm-device-policy` (the eight sealed near-misses) stays green.
- Proved the four-site mutation ladder: each site forced false fails its named test, the restore is green, and the Site 3 mutation additionally reports `AddressSanitizer: heap-buffer-overflow` from Test D at `t64_sp.c` commit, exactly at the allocation boundary (0 bytes after the region).
- Documented the Phase 17-only read zero-fill exception in the machine contract with unchanged timing and the unchanged write refusal.
- Rewrote the observer SP log as a bounded tail ring that drops and counts the oldest entries, and logs only the first SP-range read while counting every one; updated Case I/J and the protocol prose.

## Task Commits

Each task was committed atomically (TDD tasks have RED then GREEN commits):

1. **Task 1a (RED): Tests A-D** - `76a58f3` (test)
2. **Task 1b (GREEN): four-site model** - `da6d306` (feat)
3. **Task 2: isolation, mutation ladder, contract** - `c5a4da1` (feat)
4. **Task 3a (RED): observer expectations** - `739c8e7` (test)
5. **Task 3b (GREEN): tail log + first-read-only** - `3911a2b` (feat)

**Plan metadata:** summary commit (docs: halted plan)

## Files Created/Modified

- `core/t64_sp.c` - profile-gated per-beat zero-read at the four sites
- `core/tests/test_sp_dma.c` - Tests A-D, isolation, IMEM, mutation ladder
- `docs/spec/machine-contract.md` - Phase 17 read zero-fill exception
- `runner/t64_phase17_observe.h` - SP log drop counter and tail comment
- `runner/t64_phase17_observe.c` - tail ring and first-read-only logging
- `runner/tests/test_phase17_observe.c` - updated Case I and Case J
- `docs/spec/real-run-protocol.md` - tail and first-read SP-trace semantics
- `.planning/phases/17-exact-rom-boot-and-bounded-result/deferred-items.md` - pre-existing gate defect

## Decisions Made

- Zero beats flow through the same preflight/commit machinery; there is no issue-time DMEM memset, so the 522-opportunity interval and DMA_BUSY hold are preserved.
- The helper gates on `dram_to_sp` and the hash-pinned `is_phase17_profile`, so the shared `warm_zero_source_sp_transfer` and its eight sealed near-misses are untouched.
- The Phase 17 fixture sets the warm device policy version so the warm zero-source IMEM shape is exercised as warm, not merely through the new model.
- The observer counts reads but logs only the first, and retains a bounded tail, because the boot polling otherwise overruns the log before the terminal record.

## Deviations from Plan

None to the plan's production behavior. Task 1's RED/GREEN and Task 3's RED/GREEN were captured as recorded (see the build logs).

### Recorded gate blocker (not an auto-fix)

**L6 `sh scripts/gate.sh` is blocked by a pre-existing defect outside this plan's scope**
- **Found during:** plan-level verification (L6)
- **Issue:** the gate build of `runner/t64_result_check.c` fails with `error: unused function 'real_run_parse_bound' [-Werror,-Wunused-function]`. The function is defined unconditionally but only called inside `#ifdef T64_ENABLE_PHASE17_LOCAL`, which the `gate` preset leaves OFF.
- **Evidence it is pre-existing:** a clean scratch build of the plan-base commit `4ca07e53d226b1932270269026c0de980f18ef8a` fails identically (`/tmp/t64base-build`), and `git diff 4ca07e5..HEAD -- runner/t64_result_check.c` is empty.
- **Why not fixed here:** the executor scope boundary and this plan's binding CORE-08 scope exclude pre-existing failures in unrelated files; the project's own rule is that a defect fix is a new numbered plan.
- **Recommended fix (new numbered plan):** wrap `real_run_parse_bound` in `#ifdef T64_ENABLE_PHASE17_LOCAL` (it is only used inside that guard). This is a compile-only, behavior-neutral change.

## Issues Encountered

- L5's documented `--head WORKTREE` invocation is rejected by strict roster mode in the current `scripts/digest-sweep.py` (`registry_at("WORKTREE")` runs `git show`). Because the tree was fully committed, L5 was run against the exact HEAD commit `3911a2b` instead; it reports 2763 shared lines, 0 differences, 0 head-only. The first attempted receipt directory was already created by the failed WORKTREE run, so the fresh sibling `build/phase16/sweep/phase17-plan-27b/` was used per the plan's freshness rule.

## Verification Results

- **L1** `test_sp_dma`: 30/30 ok, exit 0 (Tests A-D plus all pre-existing SP tests).
- **L2** `ctest -R 'unit.core.(sp-dma|bus|rsp-tracer|rsp-control|warm-device-policy)$'`: 5/5 passed.
- **L3** `ctest -R 'unit.core.phase17-admission$'`: passed (profile hash unchanged).
- **L4** `gen-prefix-header.py --check`: ok (35 public functions, 221 renames).
- **L5** digest sweep vs `00fd12ea…`, 29-profile roster: 2763 shared, **0 differences**, 0 head-only.
- **L6** `sh scripts/gate.sh`: sh-n, lint-selftest, fixture-qualification, configure passed; **build FAILED** on the pre-existing defect above. `tools/lint/core-lint.sh` (files=100 violations=0) and `check-test-inventory.sh --selftest` pass independently.
- ASan: unmutated `test_sp_dma` exits 0 with no sanitizer report; the Site 3 mutation reports `heap-buffer-overflow` from Test D and exits 134.
- Mutation ladder: Site 1 → Test A (and related) RED; Site 2 → Test A RED; Site 3 → Tests A/B RED in the normal build plus Test D ASan overflow; Site 4 → Test C RED. Every restore is green; `git diff -- core/t64_sp.c` is empty.

## User Setup Required

None - no external service configuration required.

## Next Phase Readiness

- The zero-read model, tests, mutation ladder, contract, and observer fix are complete and committed.
- Not ready for plan 17-28 until the pre-existing `runner/t64_result_check.c` gate defect is fixed by a new numbered plan (or the owner explicitly waives L6 for this cycle). Once the gate is green, plan 17-28 (the one bounded guest run) can proceed.
- No requirement is marked complete; BOOT-05 stays blocked and Phase 18 stays gated. The profile hash, run binding, and boot policy are unchanged; `unit.core.phase17-admission` is green.

## Self-Check: FAILED

- Tasks 1-3 done criteria pass and are committed (`76a58f3`, `da6d306`, `c5a4da1`, `739c8e7`, `3911a2b`).
- L1-L5 pass; L6 fails on the pre-existing `runner/t64_result_check.c` unused-function `-Werror` defect reproduced at the plan base. Status is `halted` rather than `complete` because the plan's success criteria require L6 green; STATE records the blocker and session, and ROADMAP plan progress was not advanced.

---
*Phase: 17-exact-rom-boot-and-bounded-result*
*Completed: 2026-12-10*
