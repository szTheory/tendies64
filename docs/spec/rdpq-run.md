# rdpq overlay to the RDP: the run, its controls and the observed ledger (VID-09)

Status: recorded by Phase 15 plan 04, the first run of the rdpq guest on the core. Claim wording, exactly:

unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest

Nothing is claimed about libdragon software, games, rendering quality, accuracy or hardware compatibility.
Evidence tier: authored-scope software interface. The stream is compared with authored literals and the pixels
with hand-derived values. The expectations are the ones of `docs/spec/rdpq-stream-cases.md`,
`fixtures/qrdpq/qrdpq.stream.json` and `fixtures/qrdpq/qrdpq.expected.json`, committed in the rdpq expectations
commit (`docs/evidence/phase13-bases.txt`) after the rdpq checker commit and before the guest, the builder, the
observer and this run existed. None of the five expectation files changed after that commit, and no correction
commit was needed. This document holds no expectation: the run numbers it records are regression pins in the
labelled section below.

## Run identity

| Item | Value |
|------|-------|
| ROMs (build-only manifest rows, never committed or uploaded) | `qrdpq-rom` (accepted), `qrdpq-wrong-literal-rom` (control, assembler symbol `QRDPQ_WRONG_LITERAL`) |
| Profile of the claim | `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k` (provisional v1.3 family id) |
| Earlier id of the RED control | `ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k` |
| Observer | `core/tests/test_qrdpq_observer.c` (`unit.core.qrdpq.observe`, fixture `t64_qrdpq_results`); each ROM and id runs once |
| Judge | `fixtures/qrdpq/qrdpq_judge.py` (`repo.qrdpq-check`, `repo.qrdpq-controls`); imports `qrdpq_checker` and reads both literal files unchanged |
| Records | three JSON files under the build tree (`qrdpq-records/main.json`, `wrong-literal.json`, `legacy.json`); never evidence uploads, never tracked |

The observer advances the machine one guest tick at a time. Independently of the guest, it samples:
- every SP DMA descriptor that becomes active: bank, destination, length, RDRAM span, RSP PC and halt state, and
  whether an IMEM destination ever covers the PC while the RSP runs;
- every JR the RSP retires (site and target);
- every refused RSP attempt (tick, PC and reason kind; no instruction word is recorded) and every RDP refusal
  (reason kind, tick and DPC CURRENT);
- the RSP halt transitions;
- every MI DP pending rising edge, with the DPC registers and the SP status at that tick;
- the DPC START and END changes and the DPC registers at each SyncFull completion.

After the completion break it reads, directly from RDRAM and not through the rasteriser: the RDP buffer window from
`0x00300000`, the target pixels, the two guard words and the SyncFull state, and then the final DPC registers.

## Compare points and result

Every compare point of the cases document is judged by exact equality. On the family id every row is PASS:
- **completed, refusal count 0, kernel idle pc 0x18**, and the guest schedule finished (variant 0, no timeout
  marker, done magic `0x51524450`).
- **RDP buffer:** the 40 words from `0x00300000` equal `fixtures/qrdpq/qrdpq.stream.json` word by word: 27 literal and
  13 derived, including
  - the detached colour and Z images,
  - the NoOp,
  - the re-sent scissors,
  - the RGBA5551 fill word `F7000000F801F801`,
  - the fill-cycle rectangle `F605C05C00020020`,
  - both SyncFull words.

  The word at `0x00300140` keeps the fill `a5a5a5a5`.
- **Target pixels:** the anchor rows 0, 8, 23 and 31 and the whole 32 by 32 RGBA16 target equal the expected
  rows. The clear is `0x0001`, with `0xF801` at x and y 8..23. Both guard words are unchanged.
- **Interrupts and signals:**
  - DP interrupt count 2 (observer edges);
  - at each SyncFull, MI DP pending `0x20` after the bounded wait and 0 after the acknowledge;
  - SP status & `0x300` = `0x300` (SIG1 and SIG2) and 0 after the two clears;
  - the SyncFull state `E9000000 00000000 5150D00k 00000000` for k = 1 and 2 (guest copy), and the final state in
    RDRAM (observer read).
- **DPC:**
  - after SyncFull 1 (guest read): START `0x00300000`, END and CURRENT `0x00300128`, STATUS `0x080`;
  - after SyncFull 2 (guest read) and final (observer): START `0x00300000`, END and CURRENT `0x00300140`, STATUS
    `0x080`;
  - the observer's samples at the two SyncFull completion ticks carry the same values (observation lines, not pass
    criteria).
- **First send:** the DPC changes the observer saw match the derived writes. START is latched at `0x00300000`, with
  END still 0 and START_VALID set, so the zero-byte END on fresh state was accepted. END then becomes `0x00300010`,
  and each later batch 1 send moves END to the new current.
- **Batch 2:** the incremental END written after SyncFull 1 completed (no committed row; cited rule of
  `docs/spec/dpc-pending-cases.md`) continued from `0x00300128` to `0x00300140` with no stall and no refusal.
- **RDP command counts:** 37 commands (the four triangle words are one command), two fills and two SyncFull
  completions (observation).

## Observed summary

- **Refusal count:** 0, both RSP and RDP, on the accepted ROM, the wrong-literal ROM and the earlier id.
  Resource-limit yields: 0.
- **IMEM-destination SP DMA descriptors:**
  - Before the kernel ran, every IMEM-destination descriptor ran with the RSP halted: the boot loader's transfers
    and the guest's load of the kernel text (IMEM offset 0, 648 bytes).
  - Once the kernel ran there was exactly one: the kernel overlay path loading the rdpq overlay text to IMEM offset
    0x288 (3120 bytes), with the RSP running at PC 0x248. That is an observation of this run, not a pin, and no test
    asserts it.
  - The destination 0x288 to 0xeb7 does not contain the PC at issue, and no tick of the transfer had the PC inside it.
  - The rdpq overlay itself issued no IMEM-destination DMA.
  - Every IMEM destination was checked against the `ACTIVE_IMEM_WRITE` exclusion; none covered the PC.
- **JR targets** (32 distinct targets): every target lies inside the loaded text 0x000 to 0xeb7.
  - Kernel sites 0xcc, 0x1d4, 0x1f0 and 0x264: 23 targets from 0x004 to 0x73c, including the overlay command
    handlers.
  - Overlay sites 0x3dc, 0x438, 0x73c and 0x768: 9 targets from 0x170 to 0x758.
- **SP DMA RDRAM spans after kernel start:** 45 descriptors, all inside RDRAM and 8-aligned, all issued from the
  kernel DMA helper (PC 0x248).
  - The dummy header out (8 bytes at `0x00100910`).
  - The overlay data in (592 bytes at `0x00100A00`) and the overlay text in (3120 bytes at `0x00101000`).
  - The queue in (256 bytes at a time, five reads starting from `0x00200000` to `0x00200130`).
  - The syncpoint words in (8 bytes at `0x00102000`, twice) and the SyncFull state out (16 bytes at `0x00102100`,
    twice).
  - The staged RDP words out (8 to 32 bytes each, `0x00300000` to `0x00300140`).
- **Passthrough handlers sent:**
  - 0xC0, 0xE6, 0xE7, 0xE8, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xF0, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFB
    and 0xFC;
  - the SyncFull 0xE9 (twice);
  - the rewriting handlers 0xEF (twice), 0xD2, 0xFF (twice), 0xFE, 0xFD, 0xD6 and 0xC2;
  - the literal triangle 0xC8.

  0xF1 is carried as a limit (below).

## Controls

| Control | Required result | Observed |
|---------|-----------------|----------|
| Doctored record, one RDP buffer word (word 5) | flagged by its own row | flagged by `RDP buffer word 5 at 0x00300028 (literal, NoOp, NOOP)` |
| Doctored record, one pixel (x 9, y 8) | flagged by its own row | flagged by `pixel row 8 (hand-derived anchor)` (and the whole-target row) |
| Doctored record, DP interrupt count plus one | exactly one FAIL, `DP interrupt count` | exactly that one FAIL |
| Wrong-literal ROM (batch 2 colour `0x00FF00FF`) | the accepted-ROM checker reports FAIL | FAIL for word 37 (`F700000007C107C1`), pixel rows 8 and 23 and the target (`0x07c1` at x and y 8..23), and the variant word; everything else PASS, as the cases document says |
| Accepted ROM on the earlier si-v2-s32k id | first FAIL line `FAIL kernel idle pc: got 0x14, want 0x18`, completed and refusal count PASS | exactly that: the kernel stops at its first BREAK at PC 0x14, the guest's boot idle wait runs out (timeout marker 3) and reaches the completion break, no rdpq command runs |

A doctored copy of the record with one pin changed exits non-zero with a `regression pin DRIFT` line (the pin
section is asserted apart from the contract rows).

## Limits

These are the limits of decision 6 that apply to this run.

**Excluded or not modelled:**
- The active-PC IMEM overwrite is excluded (`ACTIVE_IMEM_WRITE`). The overlay text load lands at IMEM 0x288 and
  above, while the kernel runs below it.
- SP DMA arbitration (`sp-dma-beat-priority-v1`) is software policy, unqualified against hardware.
- SP DMA register read-back is not modelled.

**Software policy where the cited text is silent:**
- The DPC latch rules of plan 15-01: START pending, the incremental END after drain, and busy until SyncFull
  completion.
- The zero-byte END on fresh state, and the incremental END after a completed SyncFull (cited rule, no committed
  row).
- The detached colour image and NoOp acceptance of plan 15-02, on the family only.

**Refused or not sent:**
- Standard-mode rectangles, blits, copy-mode alpha compare and textured rectangles stay refused, and the 16-byte
  texture rectangles are not sent (VID-11).
- 0xF1, the debug command, is excluded: RDP opcode 0x31 is refused as unsupported.
- The triangle draws no pixel, so no triangle render claim is made.

**Not compared:**
- TMEM contents after the loads;
- the key, convert, fog, blend, environment and primitive-depth state;
- the scissor edge semantics (the pixels do not depend on them);
- the address lookup table beyond slot 0;
- the second RDP buffer and the sentinel limit;
- any SyncFull callback.

**Not used:**
- The runner raw-capture bundle is not used for rdpq; the observer reads RDRAM directly.
- Runner state import is state 25 only.

## Regression pins (never expectations)

Each line below was recorded from the passing run of the accepted ROM on the family id. `repo.qrdpq-check` asserts
each one separately, in a section that names them pins.

- regression pin (recorded on a provisional id; never cross-phase evidence): completion tick 565699
- regression pin (recorded on a provisional id; never cross-phase evidence): SyncFull completion ticks 564381 and 565418
- regression pin (recorded on a provisional id; never cross-phase evidence): MI DP rising-edge ticks 564381 and 565418
- regression pin (recorded on a provisional id; never cross-phase evidence): SP DMA descriptor count 58
- regression pin (recorded on a provisional id; never cross-phase evidence): final machine digest 9c176ad5cf078a0584fd10d7bee907429558439525a34bdf5614668d60f9c04c
