---
phase: 13-corpus-and-queue-transport
plan: 15
subsystem: rsp
tags: [rsp-08, tracer, observer, coverage-miss, fix-plan-needed]
status: incomplete
requires:
  - phase: 13-corpus-and-queue-transport
    provides: plan 13-14 oracle, guest and ROMs; plan 13-12 sp-dma-beat-priority-v1
provides:
  - core/tests/test_queue_tracer.c (observer; per-tick independent sampling; one JSON record under build/)
  - fixtures/qtrace/qtrace_judge.py (maps the record onto the unchanged oracle; --check, --check-controls, --pins)
  - target test_queue_tracer
affects: [13-16]
actuals:
  tokens: 60000
  tasks: 1
  commits: 1
plan_head_before: 1a6047267a89cfa4a596aeb12f0cc117d395d4f0
plan_head_after: c29b5e2fa3a6b54a97313bc117f869e4a2a99256
requirements-completed: []
requirements-partial: [RSP-08]
key-files:
  created: [core/tests/test_queue_tracer.c, fixtures/qtrace/qtrace_judge.py]
  modified: [core/CMakeLists.txt]
key-decisions:
  - "The judge is a new file, not an edit of qtrace_oracle.py: the orchestrator forbade editing the oracle, so --check and --check-controls live in qtrace_judge.py, which imports the oracle unchanged."
  - "No CTest is registered: the coverage criterion fails, and a registered failing test would break the gate. Tasks 2 to 4 stop here, as the plan's own stop rule requires."
---

# Phase 13 Plan 15: queue tracer run (stopped at Task 2) Summary

The pinned queue kernel runs under the authored guest on `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k` and every contract
criterion passes except one: the **coverage assertion**. The sweep of offsets 0 to 255 never reaches the idle race window.
Per the plan, this is a defect of plan 13-14's guest sweep, returned here as observed against expected for a numbered fix
plan. The core, guest, sweep and expectation files were not touched. RSP-08 stays partial.

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1 | c29b5e2 | test(rsp): queue tracer observer and judge, first run on the v1.3 family (RSP-08 partial) |

## Task 1: RED on the earlier id (si-v2-s32k)

Observer run of the accepted ROM, budget 100,000,000 ticks, finished at tick 38,273,145 (guest completion break). Observed:
the RSP halts for the first time at tick 560,750 with **PC 0x014**, SP_STATUS **0x3003** (HALT, BROKE, SIG5, SIG6), attempt
outcome retired (the BREAK retires), refusal reason none, refusal count 0. Every later halt is again at PC 0x014. The guest's
bounded waits expire. First failing criterion of the judge: `boot idle: boot pc: got 0x14, want 0x18`; then cycle 1 status
0x3003 (want 0x3283), no sweep edge. 7 criteria FAIL, as predicted (an addressing or setup failure was excluded: the guest
completed and its DMA transfers and boot record are present). Expectation files unchanged since 3a46b6a (`git diff --quiet`).

## Task 2: observed against expected on the new family (main ROM)

Run time 0.16 s; the guest completed at tick 673,932 (stop reason guest completion), 0 refusals. Criteria:

| Criterion | Result |
|-----------|--------|
| boot idle 0x3003, PC 0x018, DMA idle | PASS |
| cycle 1 0x3283 (MI pending) then 0x3083 | PASS |
| cycle 2 0x3303 then 0x3103, PC 0x018 | PASS |
| IMEM 0x800..0x83F, DMEM 0x0E4, overlay table, RDRAM out (32-byte pattern then 32 zero bytes) | PASS |
| guest sweep records, 256 offsets, two edges, HALT, BROKE, PC 0x018, SIG2 clear | PASS |
| observer sweep edges (independent; 2 per offset, 2 cycle edges, 514 total) | PASS |
| no refusal of any attempt | PASS |
| guest completed | PASS |
| **coverage: B write before, inside and after the idle window; a bank stall in each bank** | **FAIL** (banks pass: IMEM 8, DMEM 6) |

### Coverage miss (the finding)

Observed per offset N (observer ticks, every offset): the idle race window is exactly 6 ticks wide (open to close, matching
the contract). The first B write lands 25 + N ticks after the A write (25 to 280). The window opens 320 ticks after the A
write at offset 0 and 469 at offset 255 (B is already queued, so the idle episode follows B's processing). Class counts:
**before 256, inside 0, after 0**. The kernel needs about 320 ticks to wake and run batch A before it first idles, so the
two classes `inside` and `after` need delays of roughly 295 and above after flush A; offsets 0 to 255 stop 40 ticks short.
Expected (committed): all three classes occur. Fix belongs in plan 13-14's guest (sweep range or sled length), not in the core,
the observer or the oracle. Nothing was tuned.

## Controls, run informally (not registered)

- Wrong overlay (si-v3): no syncpoint edge (observer total 0), SIG0 clear, status 0x3003, PC 0x27C, BREAK at IMEM 0x280 by fields,
  re-halt at 0x27C, accepted-ROM checker reports FAIL: all PASS.
- Doctored main record (one guest edge removed; one observer edge removed): both flagged.
- Single flush: **FAIL by the committed oracle**. Observed: offset 196 loses its second write (edges 1); offset 197 sees 3 observer
  edges; from offset 197 to 255 (59 offsets) the guest's final status has SIG2 set (0x3303) because the unread B word of the
  previous offset is consumed by the next flush. The oracle's `check_single_flush` exempts only edges == 1 rows, so it rejects the
  cascade. The race itself is real (a lost write exists), but the control's expectation does not model the cascade: a
  correction of the committed expectation with a recorded reason, or a guest change that resynchronises after a lost write, is
  needed in the fix plan. I did not edit the oracle.

## Regression pins (main ROM, recorded on a provisional id; never expectations)

completion tick 673,932; bank stalls IMEM 8, DMEM 6 (refetch count 14); DMEM 0x0E0 = 0x02201048 and 0x058 = 0x0220001C (decimal 35655752 and 35651612 in the record); final SIG_MORE 0; the machine
digest is in the record's `pins` section.
Not asserted anywhere yet (Task 3).

## IMEM descriptors seen (for the ledger of Task 4, not yet written)

The record lists every IMEM-bank descriptor with its destination and the RSP PC: the boot IPL3 transfers, the guest text load at
IMEM 0x000 (RSP halted) and the queue DMA at IMEM 0x800 (PC below 0x288). No refusal of any kind occurred, so no
`ACTIVE_IMEM_WRITE` event. Ledger rows are not added in this partial run.

## Deviations from Plan

1. **Judge file instead of oracle edit.** The plan adds `--check` to `qtrace_oracle.py`; the orchestrator's instruction forbade
   editing the oracle, so the judge is `fixtures/qtrace/qtrace_judge.py` (imports the oracle unchanged). Plan key link
   `repo.qtrace-check` should call the judge.
2. **Tasks 2 to 4 not completed**, by the plan's own rule (a failing criterion stops the plan). No CTest, ledger row,
   pin table or claim edit committed.
3. The preflight first failed on an untracked `__pycache__` that my ad hoc Python run created (a private path); removed, preflight
   then passes.

## Verification

`sh scripts/preflight.sh --no-replay --base HEAD --phase-dir ...` after the commit: `[preflight] PASS` (host-load WARN 24.6;
linux-compile, ucode-linux-preprocess and post-gate-replay skipped). `sh scripts/pii-scan.sh --tree`: 0 findings. The oracle,
`qtrace.expected.json` and `rsp-queue-tracer.md` are byte-identical to the expectations commit 3a46b6a.

## Pending ORCHESTRATOR-ONLY items

Push of c29b5e2 and this SUMMARY; hosted run; a numbered fix plan for the two findings above (sweep range of the guest;
single-flush control expectation and cascade), then re-run of plan 13-15 Tasks 2 to 4. GATE-04 and UCODE-02 untouched.

## Known Stubs

None.

## Threat Flags

None.

## Self-Check: PASSED
