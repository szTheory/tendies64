---
phase: 13-corpus-and-queue-transport
plan: 15
subsystem: rsp
tags: [rsp-08, tracer, observer, judge, controls, regression-pins]
status: complete
requires:
  - phase: 13-corpus-and-queue-transport
    provides: plan 13-14 oracle, guest and ROMs; plan 13-17 re-based sweep; plan 13-12 sp-dma-beat-priority-v1
provides:
  - core/tests/test_queue_tracer.c (observer; per-tick independent sampling; one JSON record under the build tree)
  - fixtures/qtrace/qtrace_judge.py (maps records onto the unchanged oracle; --check, --check-controls, --pins; labelled regression pins)
  - CTest unit.core.qtrace.observe, repo.qtrace-check, repo.qtrace-controls
  - observed refusal and IMEM descriptor destination rows in docs/spec/rsp-corpus-refusals.tsv
  - claim wording, limits and labelled pin table in docs/spec/rsp-queue-tracer.md
affects: [13-16]
actuals:
  tokens: 120000
  tasks: 4
  commits: 4
plan_head_before: 1a6047267a89cfa4a596aeb12f0cc117d395d4f0
plan_head_after: 49586b3ccf54570ab37b6500ed45fe698a5d8b78
requirements-completed: [RSP-08]
requirements-partial: []
key-files:
  created: [core/tests/test_queue_tracer.c, fixtures/qtrace/qtrace_judge.py]
  modified: [core/CMakeLists.txt, runner/CMakeLists.txt, scripts/check-test-inventory.sh, scripts/preflight-regexes.txt, docs/spec/rsp-queue-tracer.md, docs/spec/rsp-corpus-refusals.tsv]
key-decisions:
  - "The judge is a new file, not an edit of qtrace_oracle.py (the orchestrator forbade editing the oracle); it imports the oracle unchanged, so the expectation files stay byte-identical to the expectations commit 3a46b6a."
  - "Regression pins are asserted in a separate labelled section of the judge output (PIN lines) and cannot turn a contract criterion into a pass."
---

# Phase 13 Plan 15: queue tracer run Summary

The pinned queue kernel, driven by the authored guest, executes internal commands through two flush and idle cycles and the 256-offset
sweep on `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k`, with coverage, and both controls behave as required. This is the first
end-to-end execution of unmodified microcode. Claim wording: unmodified libdragon RSP microcode at a pinned commit, driven by an
authored guest. `commits:` counts the four plan-15 commits (c29b5e2, e76f0a3, 49f9faa, 49586b3) and excludes plan 13-17 and the
orchestrator's progress commits that sit between them.

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1 | c29b5e2 | observer and judge, first run (RED on the earlier id) |
| partial | e76f0a3 | summary of the stop at the coverage miss (superseded by this file) |
| 2 to 4 | 49f9faa | test(rsp): queue kernel tracer runs on the v1.3 family (RSP-08) |
| 4 | 49586b3 | count rows include the qtrace fixture setup test |

The first run stopped with two findings (coverage miss, single-flush cascade); plan 13-17 fixed them in the guest and recorded the
correction before the guest change. This resumption ran on the fixed ROMs. The core, the oracle and the expected file are unchanged.

## Task 1: RED on the earlier id

On `si-v2-s32k` the RSP halts at tick 560,750 with PC 0x014 and SP_STATUS 0x3003 (HALT, BROKE, SIG5, SIG6); the BREAK retires, no
refusal. First failing criterion: `boot pc: got 0x14, want 0x18`; 7 criteria FAIL (cycles show 0x3003, no sweep edge). The guest
completed, so this is not a setup failure.

## Task 2: GREEN on the new family

All criteria PASS: boot idle, cycle 1 (0x3283 then 0x3083, MI pending then clear), cycle 2 (0x3303 then 0x3103, PC 0x018), memory
(IMEM 0x800, DMEM 0x0E4, overlay table, RDRAM out pattern plus 32 zero bytes), 256 guest sweep records and 256 observer-counted
sweeps with two edges each (514 observer edges with the two cycle edges), no refusal, guest completion at tick 710,481. Coverage:
before 141 (indices 0 to 140), inside 7 (141 to 147), after 108 (148 to 255); window 6 ticks at every offset; bank-conflict stalls IMEM 8
and DMEM 6. `unit.core.qtrace.observe` takes 0.9 s natively (COST 3, TIMEOUT 60, 3.5 times the cost is exceeded by far); the two judge
names 0.03 s each (COST 1, TIMEOUT 20).

## Task 3: controls and pins

Doctored records: one guest edge removed and one observer edge removed are both flagged; the undoctored record is not. Wrong
overlay: no syncpoint (observer total 0), SIG0 clear, 0x3003, PC 0x27C, BREAK at IMEM 0x280 by fields, re-halt at 0x27C, and the
accepted-ROM success checker reports FAIL. Single flush: a second write is lost and no later offset is disturbed (resync from
plan 13-17). Regression pins (labelled, asserted separately, tick count and others): completion tick 710481; stalls IMEM 8, DMEM 6;
refetch count 14; DMEM 0x0E0 = 35655760 and 0x058 = 35651612; final SIG_MORE 0; machine digest 403e2368...b5. Each pin line in
`docs/spec/rsp-queue-tracer.md` starts with the words `regression pin`.

## Task 4: ledger, claim, checks

Ledger: a comment line `observed refusals: none` (2026-12-01) and two closed REGISTER rows for the observed IMEM descriptor
destinations (guest text load at IMEM offset 0, 648 bytes, RSP halted; queue DMA at IMEM offset 0x800, 64 bytes, PC 0x248, not
covering the PC). The open rows for the later tracers of Phases 14 and 15 already exist. No instruction word is written.
Cheap guards pass (22 names including `repo.rsp-no-hle`, `repo.si-membership-sites`, `repo.p10-mutant-anchors`,
`harness.rdp-oracle-authority`, `harness.state-field-use-audit`, the ucode names, gov manifest names); inventory count 397.
`sh scripts/preflight.sh --no-replay --base HEAD --phase-dir ...` run after the commits: `[preflight] PASS` (digest-sweep ok, 2362
shared lines; guards including lint-plans now clean). It first failed on `ctest-counts` (the setup test adds to two names, fixed in
49586b3). Skipped inside it: linux-compile (no C change since BASE), ucode-linux-preprocess, post-gate-replay (`--no-replay`); host-load
WARN (load 19.8).

## Deviations from Plan

1. **Judge file** instead of `--check` and `--check-controls` in the oracle (see key decisions); the CTests call the judge.
2. The plan's single commit became several (first-run stop, plan 13-17, then registration) because of the stop at the coverage miss.
3. The REQUIREMENTS.md checkbox and traceability for RSP-08 are left to the orchestrator (RSP-07 is still unchecked there as well).
4. Count rows: the fixture setup test is counted in `repo.qtrace-check`, `repo.qtrace-controls` and the prefix row.

## Wording and limits

SP DMA read-back is not modelled; arbitration is software policy, unqualified against hardware; no RDP commands driven; highpri
SwapBuffers not driven; internal commands only; overlays not loaded. Pins are recorded on a provisional id and are never
cross-phase evidence.

## Pending ORCHESTRATOR-ONLY items

Push; hosted gate-macos and gate-linux results for the observer and the qtrace names (the Linux compile of the observer is
verified only there); RSP-08 checkbox. GATE-04 and UCODE-02 untouched and partial until plan 13-16.

## Known Stubs

None.

## Threat Flags

None. Records hold upstream-derived words only under the build directory; the ledger carries offsets and destinations.

## Self-Check: PASSED
