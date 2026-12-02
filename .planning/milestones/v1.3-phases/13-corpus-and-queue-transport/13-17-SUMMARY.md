---
phase: 13-corpus-and-queue-transport
plan: 17
subsystem: rsp
tags: [rsp-08, tracer, fix-plan, sweep-range, single-flush-resync]
status: complete
requires:
  - phase: 13-corpus-and-queue-transport
    provides: plan 13-15 observer, judge and the two recorded findings
provides:
  - recorded correction of the sweep range (delay N = 128 + index) and the single-flush decision, committed before the guest change
  - re-based guest, rebuilt ROMs, rebound manifest identities
affects: [13-15, 13-16]
actuals:
  tokens: 40000
  tasks: 3
  commits: 3
plan_head_before: 0ce14ba57431d773fb3e4885a6652b213a1e5ba1
plan_head_after: eef487ddeef5415c0507b763f4351517d185c179
requirements-completed: []
requirements-partial: [RSP-08]
key-files:
  modified: [docs/spec/rsp-queue-tracer.md, fixtures/qtrace/qtrace_layout.inc, fixtures/qtrace/qtrace.S, fixtures/manifest.json]
key-decisions:
  - "Finding 1: delay N = 128 + index (128 to 383), derived from the observed window position (A + 295, 6 ticks wide) and B landing at A + 25 + N."
  - "Finding 2: the single-flush ROM resynchronises after a lost write (guest change, ifdef only); the oracle and the expected file are unchanged."
---

# Phase 13 Plan 17: tracer coverage and single-flush fix Summary

Both findings of plan 13-15 are fixed in the guest. On the re-run, observer and judge report PASS for every criterion of the
main ROM including coverage, and both controls PASS. The core, the observer, the judge, the oracle and the expected file are
unchanged (`git diff --quiet 3a46b6a HEAD` on the oracle and the expected file is empty). No CTest was registered.

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1 | 3513ae4 | document and layout include only; before any guest change |
| 2 | 3c008c2 | fix(13-17): tracer sweep re-based to delays 128..383 and single-flush resync |
| 2 | eef487d | fix(13-17): rebind the two changed ROM identities in their manifest rows |
| 3 | (next) | docs(13-17): summary (observed run recorded here, no code) |

## Task 1: the recorded correction (derived only from the 13-15 observed data)

Observed in plan 13-15: B lands 25 + N ticks after the A write (N = 0 and N = 190 to 200); the window of the idle episode
after batch A alone opened 295 ticks after the A write (the one offset where B was lost) and is 6 ticks wide. Predicted
classes: before N < 270, inside N 270 to 276, after N > 276. The chosen range covers 128 to 383 so all three classes have
margin. Finding 2 decision and reason are in `docs/spec/rsp-queue-tracer.md` (section "Recorded correction ... plan 13-17").
The oracle selftest passed and the commit lists no guest or builder file.

## Task 2: guest and builder

Delay is `QT_SWEEP_DELAY_BASE + index`, sled `QT_SLED_NOPS` = 384 nops (0xAC0 to 0x10C0, checked in the disassembly). The
single-flush ROM alone gets a recovery flush and syncpoint clear when the edge count is not two. Three ROMs differ pairwise,
a rebuild is byte-identical. The wrong-overlay ROM is byte-identical to before (sha 9bd76e9f...). The main ROM is now 8912 bytes
and the single-flush ROM 8968; the builder script needed no change. The two changed identities were rebound in their
manifest rows (still 66 entries; every diff line is inside the three qtrace rows). `repo.qtrace-oracle-selftest`,
`repo.qtrace-qualify`, `harness.rdp-oracle-authority`, `gov.manifest.repo` and `gov.manifest.require-fixtures` pass.

## Task 3: observed against expected (new family, no registration)

| Criterion | Result |
|-----------|--------|
| boot, cycle 1, cycle 2, memory, guest sweep (256 records, two edges), observer edges (514 in all) | PASS |
| coverage | PASS: before 141 (indices 0 to 140), inside 7 (indices 141 to 147), after 108 (indices 148 to 255); window width 6 ticks at every offset; bank-conflict stalls IMEM 8, DMEM 6 |
| no refusal | PASS (count 0) |
| guest completed | PASS (tick 710,481) |
| controls | PASS: doctored records flagged (guest edge, observer edge); wrong overlay passes its control checks and the accepted-ROM checker reports FAIL; single flush passes with a lost second write and no cascade |

Observed against derived: the inside class sits at N 269 to 275 (index 141 to 147), one tick earlier than the predicted 270 to
276, so the window opens at A + 294 in the main run (the 295 came from the single-flush run); the margin of the range makes this
irrelevant. Regression pins (recorded on a provisional id, never expectations): completion tick 710,481; stalls IMEM 8, DMEM 6;
refetch count 14; DMEM 0x0E0 = 0x02201050, 0x058 = 0x0220001C; final SIG_MORE 0; digest in the record.

## Deviations from Plan

None to the expectations. The oracle was not edited because the single-flush fix lives in the guest. Rebinding the manifest
rows was needed for `repo.qtrace-qualify` and was not listed in the plan's file list (the file is in the 13-14 list).

## Verification and a blocker for the orchestrator

`sh scripts/preflight.sh --no-replay --base HEAD ...` stopped at the guards stage on `lint-plans.py`: **TOTAL 17 plans, cap 15;
INITIAL 17 plans without gap_closure true, cap 12 (over: 13-13 to 13-17); EXCEPTION-REFUSED 4 plans listed, 5 over the cap**. This is
a planning-document matter caused by adding plan 13-17 (its frontmatter lacks `gap_closure: true`, or the G5 exception file
needs a fifth entry); I did not edit planning files. The lint's other guards, pii-scan (0 findings) and the QTRACE names pass.
Later preflight stages (digest-sweep, etc.) did not run in this attempt; no core file changed in this plan.

## Pending ORCHESTRATOR-ONLY items

Push; fix the plan-count lint (13-17 frontmatter or 13-G5-EXCEPTION.md); re-run plan 13-15 Tasks 2 to 4 (register
unit.core.qtrace.observe, repo.qtrace-check and repo.qtrace-controls calling `qtrace_judge.py`, pins, ledger rows).
GATE-04 and UCODE-02 untouched.

## Known Stubs

None.

## Threat Flags

None.

## Self-Check: PASSED
