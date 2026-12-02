---
phase: 15-rdpq-command-stream-and-close
plan: 03
subsystem: rdp
tags: [vid-09, rdpq, expectations-first, independent-checker, authored-guest, build-only-rom]
status: complete
requires:
  - phase: 15-rdpq-command-stream-and-close
    provides: plan 15-01 DPC latch rules (zero-byte END on fresh state, incremental END, busy until SyncFull) and plan 15-02 detached colour image, NoOp and one DP interrupt per SyncFull
  - phase: 13-corpus-and-queue-transport
    provides: the pinned queue kernel and rdpq segments (ucode-queue-*, ucode-rdpq-* rows), the kernel boot, flush and syncpoint protocol
  - phase: 14-mixer-to-the-audio-interface
    provides: the qmix guest, builder and checker patterns (copied, not edited)
provides:
  - fixtures/qrdpq/qrdpq_layout.inc and fixtures/qrdpq/qrdpq_checker.py (commit A, 071c901)
  - fixtures/qrdpq/qrdpq.stream.json, fixtures/qrdpq/qrdpq.expected.json, docs/spec/rdpq-stream-cases.md (commit B, 9f10185)
  - fixtures/qrdpq/qrdpq.S and qrdpq.ld (QRDPQ_WRONG_LITERAL control)
  - scripts/build-qrdpq-fixture.sh, ALL target t64-phase15-qrdpq-fixture, manifest rows qrdpq-rom and qrdpq-wrong-literal-rom (71 rows)
  - repo.qrdpq-checker-selftest and repo.qrdpq-qualify (inventory 434, ctest -N -L phase15 = 16)
affects: [15-04, 15-05, 15-12, 15-13]
actuals:
  tokens: 36577
  tasks: 4
  commits: 6
plan_head_before: bb18775f30a3215c133e815f58b475e938df6193
plan_head_after: e07bbb749caa0dadd8eb5b5f6053693b780a8dde
requirements-completed: [VID-09]
requirements-partial: []
key-files:
  created: [fixtures/qrdpq/qrdpq_layout.inc, fixtures/qrdpq/qrdpq_checker.py, fixtures/qrdpq/qrdpq.stream.json, fixtures/qrdpq/qrdpq.expected.json, docs/spec/rdpq-stream-cases.md, fixtures/qrdpq/qrdpq.S, fixtures/qrdpq/qrdpq.ld, scripts/build-qrdpq-fixture.sh]
  modified: [fixtures/manifest.json, core/CMakeLists.txt, runner/CMakeLists.txt, scripts/check-test-inventory.sh, scripts/preflight-regexes.txt, docs/evidence/phase13-bases.txt]
key-decisions:
  - "The authored driver setup leaves RDP current and sentinel at 0 and puts the first buffer in slot 1. The first send therefore takes the buffer-switch path, and the kernel itself writes DP END 0 (a zero-byte END on fresh state, the narrowed R8a of plan 15-01), then DP START and the first DP END. The qmix setup (current = buffer, no START) would make the first END refused."
  - "0xF1 (the debug command) is a pure 8-byte passthrough row of the overlay table but maps to RDP opcode 0x31, which the family refuses as an unsupported opcode. It is excluded from the run set and carried as a limit with its rdp.md and rdp-family-image-cases.md lines. Research R-4 omitted this row."
  - "The passthrough triangle is sent in one-cycle mode (SetOtherModes one-cycle first, SetCombine latched, RGBA16 target current) with YH = YM = YL = 0. The family refuses triangles in fill mode, so the fill-mode SetOtherModes comes after it."
  - "The passthrough SetScissor of the clear is 32 by 32 whole pixels. The pixels therefore do not depend on whether the scissor's lower-right edge is read as inclusive or exclusive; an anchor asserts both readings give the same image."
  - "The incremental DP END of batch 2 is written after SyncFull 1 completed. It rests on the cited incremental rule of dpc-pending-cases.md and is stated as such: no committed row covers an END after a completed SyncFull."
deviations:
  - "Commit trailer reads 'Claude Opus 5.5', not the 'Claude Sonnet 5.5' of the executor brief, because Opus executed the plan (as in 15-01 and 15-02)."
  - "Hosted-seconds estimate 2.6 s against the plan allowance of 2 s: (0.02 + 0.72) native x 3.5. The qualify check is a copy of the qmix one (tool receipts, ucode --qualify, nm cross-check) and was not trimmed. The running phase sum is about 11.8 s of 60, and the sum of all allowances stays within 60 (52.6 s)."
  - "The checker's layout parser accepts sums and differences (qmix: sums only). The include uses it only to name QR_INIT_DYN0/1 after the RDP buffer addresses."
  - "The manifest rows' source revision is the guest commit 5b8b4a9 (the guest path), as in the qmix rows; the builder joined in afba952 and is part of the recorded source-content digest."
verification:
  - "Task 1 RED: --selftest-anchors against the empty checker: 34 of 34 FAILED, exit 1 (build/15-03/red-anchors.txt). GREEN: 34 cases PASS; --selftest 39 cases PASS"
  - "Commit A 071c901 holds the layout include and the checker only; commit B 9f10185 holds the two JSON files and the cases document only; A is an ancestor of B; recorded in build/15-03/commits.txt and docs/evidence/phase13-bases.txt (e07bbb7)"
  - "repo.qrdpq-checker-selftest registered in 840c2fa before the guest commit 5b8b4a9 (count 432 -> 433)"
  - "Task 2: both variants assemble with the pinned Binutils 2.45 (build/qrdpq-syntax.o, build/qrdpq-syntax-wrong.o); queue store offsets checked: batch 1 at 0..271 with word 0 written last, batch 2 at 272..303"
  - "Task 3: ROMs built under caffeinate (11992 bytes each, SHA-256 a1835665... and f0eb79e3...), they differ and rebuild byte-identically; repo.qrdpq-qualify RED before the rows ('manifest row is absent for qrdpq-rom'), GREEN after; three doctored-layout controls each fail the cross-check (a symbol offset, the initial scissor bytes, a segment size); harness.rdp-oracle-authority PASS right after the append; manifest diff 66 added, 0 removed lines; inventory PASS 434 = 432 + 2"
  - "Task 4: A precedes B; B precedes the guest, the builder and the manifest rows; the five expectation files are unchanged since B; build-ucode --check-tracked clean; no observer tracked; gov.claims/rights/pii/manifest.repo and harness.rdp-oracle-authority PASS; plan lint findings=0"
  - "Preflight --no-replay --base HEAD --phase-dir: PASS (87 s). linux-compile and ucode-linux-preprocess skipped (no change since base HEAD; this plan adds no C unit); post-gate-replay skipped by --no-replay"
  - "No rdpq ROM was run on the core in this plan"
---

# Phase 15 Plan 03: rdpq contract, independent checker, literal stream and pixels, guest and builder (VID-09) Summary

The VID-09 expectations now exist before any run of the rdpq overlay:
- **Contract.** The protocol is written as arithmetic in `docs/spec/rdpq-stream-cases.md`.
- **Checker.** An independent standard-library checker reproduces it from the authored layout include.
- **Literal stream.** 40 RDP words: 27 literal and 13 derived.
- **Pixels.** A 32 by 32 RGBA16 target: cleared to `0x0001`, with `0xF801` at x and y 8..23.
- **Observation rows.** Two DP interrupts, the SyncFull, syncpoint and SP signal rows, and the DPC rows, ending at START `0x00300000`, END and CURRENT `0x00300140`, STATUS `0x080`.

The authored guest, its builder and two build-only ROM rows follow those commits. No rdpq ROM ran; plan 15-04 runs it. VID-09 stays partial.

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1 (A) | 071c901 | test(15-03): rdpq layout include and independent stream checker (VID-09 commit A) |
| 1 (B) | 9f10185 | docs(15-03): rdpq literal stream, expected pixels and cases document (VID-09 commit B) |
| 1 | 840c2fa | test(15-03): register repo.qrdpq-checker-selftest before the rdpq guest exists |
| 2 | 5b8b4a9 | feat(15-03): authored rdpq guest and linker script (VID-09 source, no run) |
| 3 | afba952 | feat(15-03): rdpq ROM builder, two build-only manifest rows and repo.qrdpq-qualify |
| 4 | e07bbb7 | docs(15-03): record the rdpq checker and expectations commits |

`build/15-03/commits.txt` reads:
- `checker 071c90180b474125946e619c25fa60cd74eca5bd`
- `expectations 9f10185b79a8433a3d05f03dd8fa50ff216fe1b6`

## RED then GREEN

RED, run against the empty checker (every contract function returning nothing):

```
FAIL segment sizes: overlay text 3768 - 648 = 3120 bytes: got None, want 0xC30
...
FAIL DPC writes of the first send: END 0 (zero bytes), START 0x00300000, END 0x00300010: got None, want [...]
qrdpq checker anchors: 34 of 34 FAILED
```

GREEN:
- `qrdpq checker anchors: PASS (34 cases)`
- `qrdpq checker selftest: PASS (39 cases)`

The `--selftest` byte equality with the two literal files shows only that the checker reproduces files it emitted. The independent evidence rests on the hand-derived anchor rows of `--selftest-anchors`:
- **Sizes and registration:** the segment sizes, the 592-byte data DMA, header word 3 `0x0C2F0180`, the table entry `0x24100A00`, the id map word at image 0x04C, and the image offsets.
- **Fill words:** the RGBA5551 doubling for `0xFF0000FF`, `0x00FF00FF`, `0x08080880` and zero, and the 32-bit passthrough.
- **SetColorImage:** the extra fill word on the target, on the detached image and after SetFillColor32.
- **Scissor:** the re-sent scissor in one-cycle and in fill (`0x0007F080`), and SetScissorEx in one-cycle.
- **FillRectangle exclusive:** `F605C05C` in fill, `F6060060` in one-cycle.
- **Spans:** x and y 8..23 for the inner rectangle and 0..31 for the clear, and the empty triangle rows.
- **Pixel rows:** rows 0, 8, 23 and 31, and the wrong-literal row 8.
- **Scissor edge:** the pixels do not depend on how the edge is read.
- **Stream and DPC:** the lengths 37 and 40, the interrupt count 2, END `0x00300128` and `0x00300140`, and the first-send writes END 0, START `0x00300000`, END `0x00300010`.

## Passthrough disposition

| Id | Command | Run set |
|----|---------|---------|
| 0xC0 | NoOp | yes |
| 0xE6, 0xE7, 0xE8 | SyncLoad, SyncPipe, SyncTile | yes |
| 0xEA, 0xEB, 0xEC | SetKeyGB, SetKeyR, SetConvert | yes |
| 0xED, 0xEE | SetScissor, SetPrimDepth | yes |
| 0xF0, 0xF2, 0xF3, 0xF4, 0xF5 | LoadTLUT, SetTileSize, LoadBlock, LoadTile, SetTile | yes |
| 0xF6, 0xF7 | FillRectangle, SetFillColor | yes |
| 0xF8, 0xF9, 0xFB, 0xFC | SetFogColor, SetBlendColor, SetEnvColor, SetCombine | yes |
| 0xF1 | debug command | **no**: RDP opcode 0x31 has no row in `docs/spec/rdp.md` (lines 72 to 88) and is refused as an unsupported opcode (refusal 3, `docs/spec/rdp-family-image-cases.md` line 72). Carried as a limit; research R-4 omitted it. |

The rewriting handlers in the run are:
- 0xEF (twice), 0xD2, 0xFF (detached image, then the target), 0xFE, 0xFD, 0xD6, 0xC2;
- 0xC8, as a literal triangle;
- 0xE9 (twice).

Out of scope: 0xE4, 0xE5 and 0xD0 (VID-11), and 0xFA (it caches).

## Named first failing row on si-v2-s32k

`- First failing judge row on si-v2-s32k: FAIL kernel idle pc: got 0x14, want 0x18`

This is the only line of that form in the cases document. The derivation:
- `ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k` has no RSP break-resume policy, so the kernel's idle break leaves the PC at 0x14, as observed by plans 13-15 and 14-03.
- The boot idle wait runs out (marker 3) and reaches the completion break.
- "completed" and "refusal count" come first in the judge order and pass.

## GATE-05 budget

| Name | Native seconds | COST | TIMEOUT |
|------|----------------|------|---------|
| repo.qrdpq-checker-selftest | 0.02 | 0.02 | 20 |
| repo.qrdpq-qualify | 0.72 (0.70 to 0.75) | 0.75 | 30 |

Native times were measured at load 3 to 5. At 3.5 times native, the two names add about **2.6 hosted seconds** against the allowance of 2 s (deviation 2). The running phase sum is about 11.8 s of 60.

## Deviations from Plan

1. **[Brief conflict] Commit trailer.** It names Opus rather than Sonnet, as in 15-01 and 15-02.
2. **[Budget] Hosted estimate 2.6 s, over the 2 s allowance by 0.6 s.**
   - The qualify check is the qmix copy the plan asks for. The qmix original measured 0.8 s natively. Its prerequisite checks (tool receipts, the ucode qualify and the nm cross-check) are the controls, so nothing was trimmed.
   - The phase sum and the sum of all allowances stay below 60 s.
3. **[Design, recorded before any guest]** These choices are in the cases document and the key decisions above:
   - the authored current and sentinel of 0;
   - the 0xF1 exclusion;
   - the one-cycle triangle order;
   - the 32 by 32 passthrough scissor.
4. **[Minor] Layout parser.** It accepts differences as well as sums.

No defect was found and none was fixed; no core, `core/include` or runner source was edited.

## Known Stubs

None.

## Threat Flags

None. The guest, builder and rows add no network, auth or trust-boundary surface beyond the plan's threat model:
- the ROMs are build-only and embed the pinned segments only through `.incbin` from the ignored tree;
- `build-ucode.sh --check-tracked` is clean.

## Traps for plan 15-04

- **Results block** at physical `0x00180000` (offsets in `qrdpq_layout.inc`):
  - R_VARIANT +0x000, R_TIMEOUT +0x004, R_BOOT_STATUS +0x010, R_BOOT_PC +0x014, R_DONE +0x0F0 (magic `0x51524450`).
  - Per SyncFull k (0 or 1) at +0x100 + 0x40·k:
    - +0x00 SP status;
    - +0x04 SP PC;
    - +0x08 MI_INTR & 0x20;
    - +0x0C/+0x10/+0x14/+0x18 DPC START/END/CURRENT/STATUS;
    - +0x1C MI_INTR & 0x20 after the MI MODE `0x800` acknowledge;
    - +0x20..+0x2F the 16 SyncFull state bytes;
    - +0x30 SP status after clearing SIG1 (`0x800`) and the syncpoint (`0x2008`).
  - Timeout markers:
    - boot 1, 2, 3;
    - syncpoint 16 + k;
    - idle 32 + k;
    - DP 48 + k.
- **Comparing SP status.** The expected SP signal rows are `status & 0x300`. Compare masked; the raw word also holds halt and broke.
- **Fixed addresses.** RDP buffer `0x00300000`, 40 words to `0x00300140`; the word after it stays `a5a5a5a5`. Target `0x00110000`; guards at `0x0010FFFC` and `0x00110800`. SyncFull state at `0x00102100`. Completion symbol `t64_qrdpq_completion`.
- **Importing the checker.** The judge can reuse its functions unchanged: `parse_layout`, `build_stream`, `render`, `row_hex`, `dpc_model`, `expected_document`, and `FIRST_FAIL_LEGACY`.
  - The expected file's `judge_rows_first` is completed, refusal count, kernel idle pc.
  - Keep that order, or the named si-v2 row no longer comes first.
- **Rules with no committed row.** Two DPC behaviours the stream depends on have no committed row:
  - the zero-byte END on fresh state (the 15-01 R8a narrowing, review item);
  - the incremental END written after a completed SyncFull (batch 2).

  A refusal or stall at either point is decision-4 triage, returned for 15-13 and never tuned.
- **Build dependency.** The builder needs `rdpq.elf` and `queue.elf` from t64-ucode first. The ALL target depends on t64-ucode and t64-boot-fixtures.

## Self-Check: PASSED

- FOUND: fixtures/qrdpq/qrdpq_layout.inc, qrdpq_checker.py, qrdpq.stream.json, qrdpq.expected.json, qrdpq.S, qrdpq.ld; docs/spec/rdpq-stream-cases.md; scripts/build-qrdpq-fixture.sh
- FOUND (ancestors of HEAD): 071c901, 9f10185, 840c2fa, 5b8b4a9, afba952, e07bbb7
