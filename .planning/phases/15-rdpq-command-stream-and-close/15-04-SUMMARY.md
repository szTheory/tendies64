---
phase: 15-rdpq-command-stream-and-close
plan: 04
subsystem: rdp
tags: [vid-09, ver-08, rdpq, observer, judge, controls, regression-pins, ledger]
status: complete
requires:
  - phase: 15-rdpq-command-stream-and-close
    provides: plan 15-03 checker, literal stream, expected file, cases document, guest, builder and the two build-only ROM rows; plans 15-01 and 15-02 DPC latch, detached image, NoOp and SyncFull interrupt rules
  - phase: 14-mixer-to-the-audio-interface
    provides: the qmix observer and judge patterns (copied, not edited)
provides:
  - core/tests/test_qrdpq_observer.c (per-tick observer, one record under the build tree)
  - fixtures/qrdpq/qrdpq_judge.py (--check, --check-controls; imports qrdpq_checker unchanged)
  - unit.core.qrdpq.observe, repo.qrdpq-check, repo.qrdpq-controls (label phase15; inventory 437)
  - docs/spec/rdpq-run.md (claim wording, run identity, observed summary, controls, limits, labelled pins)
  - ledger rows 78, 79 and 85 closed; five observed lines appended (one comment, four REGISTER rows)
affects: [15-05, 15-12, 15-13]
actuals:
  tokens: 30000
  tasks: 4
  commits: 1
plan_head_before: 4e95d038465c7ee035709fce9bd0c6ffafea3704
plan_head_after: 667c3c977adb544770b333856dcb744f107c7bda
requirements-completed: []
requirements-partial: [VID-09, VER-08]
key-files:
  created: [core/tests/test_qrdpq_observer.c, fixtures/qrdpq/qrdpq_judge.py, docs/spec/rdpq-run.md]
  modified: [core/CMakeLists.txt, runner/CMakeLists.txt, scripts/check-test-inventory.sh, scripts/preflight-regexes.txt, docs/spec/rsp-corpus-refusals.tsv]
key-decisions:
  - "The judge was written in full before the first family run. Its row order starts with the expected file's judge_rows_first (completed, refusal count, kernel idle pc). The per-SyncFull DPC rows are judged on the guest's reads, the expected rows' time point. The observer's DPC samples at the SyncFull completion ticks are printed only as observation lines, never as pass criteria."
  - "The refusal count row sums the RSP refusals (attempt outcome refused) and the RDP refusals (each new nonzero rdp.refusal_reason). Both were 0 on all three runs."
  - "The RDP buffer words are judged from a 0x200-byte window read from RDRAM at 0x00300000, the pre-filled extent. The record also carries the bytes from the base to the final DPC END. The word after the stream and the final DPC END row bound the extent."
  - "The wrong-literal control requires both a FAIL and that the FAIL set includes the stream word 37 row, the word the cases document names. The interrupt-count control requires exactly one FAIL, as qmix's pending-bit control does."
deviations:
  - "Commit trailer names Claude Opus 5.5, not the Sonnet of the executor brief, because Opus executed the plan (as in 15-01 to 15-03)."
  - "COST of unit.core.qrdpq.observe is 0.95, measured 0.76 to 0.92 s natively at load 4 to 7 over five runs; no limit tuned."
verification:
  - "Task 1 RED (si-v2-s32k): the first FAIL line equals the named row 'FAIL kernel idle pc: got 0x14, want 0x18'; PASS completed and PASS refusal count; first halt PC 0x14 (status 0x3003); timeout marker 3, no done magic; the plan's automated RED command printed RED-VERIFY-OK"
  - "Task 1 family run (si-v3-s32k): 74 rows, all PASS on the first run; no triage was needed and no correction commit was made"
  - "Task 2: ctest -R '^(unit\\.core\\.qrdpq\\.observe|repo\\.qrdpq-check)$' passed, 2 names; counts 1, 2 and 4 confirmed with ctest -N -R"
  - "Task 3: controls RED (MAIN passed as WRONG and LEGACY) gives 'qrdpq controls FAIL (2)'; on the real records 'qrdpq controls PASS' (six lines). A doctored pin exits 1 with a DRIFT line. ctest of the three names passed; counts 2, 3 and 5 confirmed; test inventory PASS preset=gate count=437 (434 + 3)"
  - "Task 4 guards: repo.ucode-refusal-scan, repo.rsp-no-hle, repo.si-membership-sites, repo.p10-mutant-anchors, harness.rdp-oracle-authority, gov.claims.repo and gov.rights.repo all PASS (9 of 9 with fixture setups); build-ucode --check-tracked clean; S3 digest sweep: 2362 shared lines, 0 differences; pii-scan --tree findings=0; plan-lint findings=0"
  - "Preflight --no-replay --base HEAD --phase-dir: PASS (93 s). The plan's default-base preflight failed only at linux-compile on the accepted F-143 unit runner/tests/test_state_runner.c (format-truncation). test_qrdpq_observer.c, at cmds.txt line 137, compiled without error under the Ubuntu cc. The stages that failure prevented (ucode-linux-preprocess, labels, cheap) passed in the --base HEAD run."
  - "The five rdpq expectation files are unchanged since the expectations commit 9f10185 (git diff empty)"
---

# Phase 15 Plan 04: VID-09 rdpq observer, judge, controls, pins and observed ledger Summary

The unmodified rdpq overlay ran for the first time on the family. The kernel's own overlay path loaded it, and
the authored guest of plan 15-03 drove it. On `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k` it matched every
committed expectation on the first run:
- the 40-word RDP buffer;
- the 32 by 32 RGBA16 target;
- two DP interrupts;
- the SyncFull, syncpoint and SP signal rows;
- the DPC rows;
- refusal count 0.

No triage and no correction were needed, and no core, guest, checker, expected file or bound was touched. The run
is recorded with its controls, five labelled regression pins and the observed ledger rows in one commit,
`667c3c9`.

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1 to 4 | 667c3c9 | test(rdp): unmodified rdpq overlay stream to pixels on the v1.3 family (VID-09) |

The plan asks for one commit. `git show --name-only` lists `core/tests/test_qrdpq_observer.c` and
`docs/spec/rsp-corpus-refusals.tsv` together.

## RED on the earlier id (Task 1)

Observer run of `phase15-qrdpq-s32k.z64` on `ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k`:

```
PASS completed
PASS refusal count
FAIL kernel idle pc: got 0x14, want 0x18
FAIL guest schedule done (variant, no timeout marker, done magic): got variant 0, timeout marker 3, done 0x00000000, want variant 0, timeout marker 0, done 0x51524450
...
```

- **Named row.** The first FAIL equals the named row of `docs/spec/rdpq-stream-cases.md`.
- **Why it fails.** The first RSP halt is at PC 0x14 with status 0x3003. The guest's boot idle wait ran out (marker
  3) and reached the completion break.
- **What did not run.** No rdpq command ran: 0 RDP commands, 0 DP interrupts, refusal count 0.

## Family run judge output (Task 1, first run; identical under ctest)

```
PASS completed
PASS refusal count
PASS kernel idle pc
PASS guest schedule done (variant, no timeout marker, done magic)
PASS RDP buffer word 0 at 0x00300000 (derived, SetOtherModes, SOM1)
PASS RDP buffer word 1 at 0x00300008 (derived, SetOtherModes, SOM1)
PASS RDP buffer word 2 at 0x00300010 (derived, SetColorImage, DETACH)
PASS RDP buffer word 3 at 0x00300018 (derived, SetColorImage, DETACH)
PASS RDP buffer word 4 at 0x00300020 (derived, SetZImage, ZIMG)
PASS RDP buffer word 5 at 0x00300028 (literal, NoOp, NOOP)
PASS RDP buffer word 6 at 0x00300030 (derived, SetColorImage, CIMG)
PASS RDP buffer word 7 at 0x00300038 (derived, SetColorImage, CIMG)
PASS RDP buffer word 8 at 0x00300040 (derived, SetScissor with exclusive bounds, SCISSOREX)
PASS RDP buffer word 9 at 0x00300048 (literal, SyncLoad, SYNCLOAD)
PASS RDP buffer word 10 at 0x00300050 (literal, SyncPipe, SYNCPIPE)
PASS RDP buffer word 11 at 0x00300058 (literal, SyncTile, SYNCTILE)
PASS RDP buffer word 12 at 0x00300060 (literal, SetKeyGB, KEYGB)
PASS RDP buffer word 13 at 0x00300068 (literal, SetKeyR, KEYR)
PASS RDP buffer word 14 at 0x00300070 (literal, SetConvert, CONVERT)
PASS RDP buffer word 15 at 0x00300078 (literal, SetPrimDepth, PRIMDEPTH)
PASS RDP buffer word 16 at 0x00300080 (derived, SetTextureImage, TEXIMG)
PASS RDP buffer word 17 at 0x00300088 (literal, SetTile, TILE0)
PASS RDP buffer word 18 at 0x00300090 (literal, SetTile, TILE1)
PASS RDP buffer word 19 at 0x00300098 (literal, SetTileSize, TILESIZE)
PASS RDP buffer word 20 at 0x003000A0 (literal, LoadTile, LOADTILE)
PASS RDP buffer word 21 at 0x003000A8 (literal, LoadBlock, LOADBLOCK)
PASS RDP buffer word 22 at 0x003000B0 (literal, LoadTLUT, LOADTLUT)
PASS RDP buffer word 23 at 0x003000B8 (literal, SetFogColor, FOG)
PASS RDP buffer word 24 at 0x003000C0 (literal, SetBlendColor, BLEND)
PASS RDP buffer word 25 at 0x003000C8 (literal, SetEnvColor, ENV)
PASS RDP buffer word 26 at 0x003000D0 (literal, SetCombine, COMBINE)
PASS RDP buffer word 27 at 0x003000D8 (literal, filled triangle, TRI)
PASS RDP buffer word 28 at 0x003000E0 (literal, filled triangle, TRI)
PASS RDP buffer word 29 at 0x003000E8 (literal, filled triangle, TRI)
PASS RDP buffer word 30 at 0x003000F0 (literal, filled triangle, TRI)
PASS RDP buffer word 31 at 0x003000F8 (derived, SetOtherModes, SOM2)
PASS RDP buffer word 32 at 0x00300100 (derived, SetOtherModes, SOM2)
PASS RDP buffer word 33 at 0x00300108 (literal, SetScissor, SCISSOR)
PASS RDP buffer word 34 at 0x00300110 (literal, SetFillColor, FILLCOLOR)
PASS RDP buffer word 35 at 0x00300118 (literal, FillRectangle, CLEAR)
PASS RDP buffer word 36 at 0x00300120 (literal, SyncFull, SYNCFULL)
PASS RDP buffer word 37 at 0x00300128 (derived, SetFillColor with a 32-bit colour, FILL32)
PASS RDP buffer word 38 at 0x00300130 (derived, FillRectangle with exclusive bounds, RECTEX)
PASS RDP buffer word 39 at 0x00300138 (literal, SyncFull, SYNCFULL)
PASS RDP buffer word after the stream at 0x00300140 keeps the fill
PASS pixel row 0 (hand-derived anchor)
PASS pixel row 8 (hand-derived anchor)
PASS pixel row 23 (hand-derived anchor)
PASS pixel row 31 (hand-derived anchor)
PASS target pixels (32 by 32 RGBA16 at 0x00110000)
PASS guard before at 0x0010FFFC unchanged
PASS guard after at 0x00110800 unchanged
PASS DP interrupt count
PASS MI DP pending at SyncFull 1 (guest read after the bounded wait)
PASS MI DP after the acknowledge at SyncFull 1
PASS SP signals at SyncFull 1 (status & 0x300: SIG1 SyncFull, SIG2 syncpoint)
PASS SP signals after the clears at SyncFull 1
PASS SyncFull state after batch 1 (syncpoint id, guest copy)
PASS DPC START, END, CURRENT and STATUS after SyncFull 1 (guest read)
PASS MI DP pending at SyncFull 2 (guest read after the bounded wait)
PASS MI DP after the acknowledge at SyncFull 2
PASS SP signals at SyncFull 2 (status & 0x300: SIG1 SyncFull, SIG2 syncpoint)
PASS SP signals after the clears at SyncFull 2
PASS SyncFull state after batch 2 (syncpoint id, guest copy)
PASS DPC START, END, CURRENT and STATUS after SyncFull 2 (guest read)
PASS SyncFull state in RDRAM at completion (observer read)
PASS final DPC START (observer)
PASS final DPC END (observer)
PASS final DPC CURRENT (observer)
PASS final DPC STATUS (observer)
PASS every IMEM destination outside the PC at issue
PASS JR targets inside the loaded text
PASS SP DMA RDRAM spans after kernel start inside RDRAM and 8-aligned
PASS SP DMA log complete
observation DPC at SyncFull completion 1 (observer): START 0x00300000 END 0x00300128 CURRENT 0x00300128 STATUS 0x080
observation DPC at SyncFull completion 2 (observer): START 0x00300000 END 0x00300140 CURRENT 0x00300140 STATUS 0x080
observation MI DP rising edge 1 (observer): DPC CURRENT 0x00300128 STATUS 0x080, SP status & 0x300 = 0x100
observation MI DP rising edge 2 (observer): DPC CURRENT 0x00300140 STATUS 0x080, SP status & 0x300 = 0x100
observation IMEM destination 0x000 length 648, PC at issue 0x000, RSP halted
observation IMEM destination 0x000 length 4096, PC at issue 0x000, RSP halted
observation IMEM destination 0x288 length 3120, PC at issue 0x248, RSP running
observation RDP commands 37, fills 2, SyncFull completions 2
qrdpq record PASS
```

### What each criterion covers

| Criterion | Rows | Source |
|-----------|------|--------|
| Completed | `completed` | observer stop reason |
| No refusals | `refusal count` | RSP and RDP refusals |
| Kernel idle PC | `kernel idle pc` | first halt after kernel start |
| Guest schedule | `guest schedule done` | results block |
| RDP buffer | 40 stream words and the word after | RDRAM window |
| Pixels | anchor rows 0, 8, 23, 31, the full target and the two guards | RDRAM |
| DP interrupts | `DP interrupt count` | observer MI DP edges |
| SyncFull rows | MI DP, SP signals, SyncFull state and DPC rows at each SyncFull | guest results block |
| SyncFull state | final state | observer RDRAM read |
| Final DPC | START, END, CURRENT, STATUS | observer |
| IMEM, JR, DMA | the four rows at the end | observer logs |

### What the run observed beyond the rows

- **First send.** The observer saw START latched at `0x00300000` with END still 0 and status `0x480` (START_VALID).
  So the zero-byte END on fresh state, a rule with no committed row, was accepted. END then moved to `0x00300010`.
- **Incremental END after SyncFull 1.** Batch 2's END, the second rule with no committed row, continued from
  `0x00300128` with no stall.
- **SP signal at the DP edge.** At each MI DP rising edge, SP status & 0x300 was `0x100` (SIG1 only). The syncpoint's
  SIG2 follows later, before the guest's read, which shows `0x300` as expected. This is an observation, not a
  finding.

## Controls (Task 3)

`--check-controls` was first run with MAIN passed as WRONG and as LEGACY (RED):
- the wrong-literal and earlier-id controls FAIL: `qrdpq controls FAIL (2)`;
- the three doctored copies are each flagged.

On the real records:

```
PASS the undoctored main record is not flagged
PASS doctored record (one RDP buffer word) is flagged by the row 'RDP buffer word 5 at 0x00300028 (literal, NoOp, NOOP)' [RDP buffer word 5 at 0x00300028 (literal, NoOp, NOOP)]
PASS doctored record (one pixel, x 9 y 8) is flagged by the row 'pixel row 8 (hand-derived anchor)' [pixel row 8 (hand-derived anchor), target pixels (32 by 32 RGBA16 at 0x00110000)]
PASS doctored record (DP interrupt count plus one, nothing else) gives exactly one FAIL, 'DP interrupt count' [DP interrupt count]
PASS wrong literal: the accepted-ROM checker reports FAIL, including 'RDP buffer word 37 at 0x00300128 (derived, SetFillColor with a 32-bit colour, FILL32)' [guest schedule done (variant, no timeout marker, done magic), RDP buffer word 37 at 0x00300128 (derived, SetFillColor with a 32-bit colour, FILL32), pixel row 8 (hand-derived anchor), pixel row 23 (hand-derived anchor), target pixels (32 by 32 RGBA16 at 0x00110000)]
PASS earlier id: first FAIL line 'FAIL kernel idle pc: got 0x14, want 0x18', completed and refusal count PASS
qrdpq controls PASS
```

- **Wrong-literal ROM.** Word 37 is `F700000007C107C1` and the inner pixels are `0x07c1`, exactly the hand-derived
  values of the cases document.
- **Doctored pin.** A copy of the record with `completion_tick` plus one exits 1 with a `regression pin DRIFT` line.

## Regression pins (labelled; recorded on the provisional family id)

| Pin | Value |
|-----|-------|
| completion tick | 565699 |
| SyncFull completion ticks | 564381, 565418 |
| MI DP edge ticks | 564381, 565418 |
| SP DMA descriptor count | 58 |
| final digest | `9c176ad5cf078a0584fd10d7bee907429558439525a34bdf5614668d60f9c04c` |

The judge's `REGRESSION_PINS` asserts these separately. `docs/spec/rdpq-run.md` carries 5 lines beginning
`- regression pin`.

## Ledger (Task 4)

Three rows closed:
- **Row 78, kernel JR targets (RSP-06):** "observed by the tracers of plans 13-15, 14-03 and 15-04".
- **Row 79, kernel DMA RDRAM spans (RSP-07):** the same text.
- **Row 85, rdpq IMEM destination (RSP-08, phase 15):** "observed by plan 15-04; no destination covered the PC at
  issue".

The ledger also gains one comment line, which names the run date, the profile, the claim wording and "observed
refusals: none". Four REGISTER rows follow it:
- the guest text load to IMEM 0, 648 bytes, RSP halted;
- the overlay text load to IMEM 0x288, 3120 bytes, RSP running at PC 0x248 (not covering);
- the rdpq and kernel JR targets: 8 sites, 32 targets from 0x004 to 0x758, all inside 0x000 to 0xeb7;
- the DMA RDRAM spans, all inside RDRAM and 8-aligned.

No triangle row, mixer cut row or LTV row changed, and no instruction word was added. `repo.ucode-refusal-scan`
passes.

## GATE-05 budget

| Name | Native seconds | COST | TIMEOUT |
|------|----------------|------|---------|
| unit.core.qrdpq.observe | 0.76 to 0.92 | 0.95 | 20 |
| repo.qrdpq-check | 0.02 to 0.03 | 0.03 | 20 |
| repo.qrdpq-controls | 0.03 | 0.03 | 20 |

- **Hosted estimate:** (0.92 + 0.03 + 0.03) × 3.5 ≈ **3.4 s**, within the plan allowance of 8 s.
- **Running phase sum:** about 11.8 + 3.4 = **15.2 s** of 60.

## Deviations from Plan

1. **[Brief conflict] Commit trailer.** It names Opus rather than Sonnet, as in 15-01 to 15-03.
2. **[Measurement] COST 0.95.** `unit.core.qrdpq.observe` measured up to 0.92 s at load 4 to 7. COST follows the
   measured maximum, and the TIMEOUT literal of 20 stays far above 3.5 times it.

No defect was found and none was fixed. No core, `core/include`, guest, checker or expectation file was edited.
There was no correction commit and no fix plan finding for 15-13.

## Known Stubs

None.

## Threat Flags

None. The observer and judge add no network, auth or trust-boundary surface. Records stay under the build tree, and
the ledger and run record carry offsets only (`build-ucode.sh --check-tracked` is clean).

## Traps for later plans

- **15-05.** The observer C file is a new Linux compile unit, compiled only in hosted gate-linux (F-143).
  - Locally it compiled clean at `cmds.txt` line 137.
  - The default-base preflight fails only at `runner/tests/test_state_runner.c`.
- **Hosted pair.** The three names are `unit.core.qrdpq.observe`, `repo.qrdpq-check` and `repo.qrdpq-controls`.
  - The fixture setup makes `^repo\.qrdpq-controls$` and `^repo\.qrdpq-check$` count 2.
  - `^repo\.qrdpq-` counts 5.
- **Re-recording pins.** The pins are asserted only on the family profile. A Phase 15 behaviour or profile-text
  change that moves the digest or the ticks needs a pin re-record with its reason, never an expectation change.
- **qmix-style traps that still apply:**
  - the SP DMA is issued from kernel helper PC 0x248, so classify by RDRAM region, not by PC;
  - span checks start at `rsp_first_run_tick`, because the boot-loader descriptors include 1 MiB spans.

## Self-Check: PASSED

- FOUND: core/tests/test_qrdpq_observer.c, fixtures/qrdpq/qrdpq_judge.py, docs/spec/rdpq-run.md
- FOUND (ancestor of HEAD): 667c3c9
