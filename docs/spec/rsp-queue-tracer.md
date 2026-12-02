# RSP queue tracer: setup contract and expectations (RSP-08)

Status: authored in Phase 13 plan 14. Claim wording: **unmodified libdragon RSP microcode at a pinned
commit, driven by an authored guest**. The tracer is a protocol-level check of the pinned queue
kernel on the si-v3 family. It is not a hardware-accuracy claim and not an upstream-test claim.

The expectations in this document and in `fixtures/qtrace/qtrace_oracle.py` were committed before any
run of the pinned microcode on the core (plan 13-14 authors, plan 13-15 runs). The commit that
holds them is recorded in `docs/evidence/phase13-bases.txt` (the line "Tracer expectations
commit"), so the order can be proven from history.

## Label vocabulary

| Label | Meaning |
|-------|---------|
| protocol contract | derived from the documented protocol of the pinned kernel (the command list, the wake-up and idle behavior in the fetched corpus files, read locally) and from the SP_STATUS bit layout |
| cited rule | derived from a committed specification row (RSP-06 `sp-break-resume-v1`, RSP-07 `sp-dma-beat-priority-v1`) |
| software policy | an authored coverage or control rule, not independently cited |
| regression pin | a value recorded from a run; never an expectation and never a pass criterion |

Public sources cited for the protocol: the corpus files of 13-RESEARCH.md (read locally, never
reproduced here) and the n64brew wiki pages named there (SP interface oldid 5376, CPU core oldid
5539). The CPU-side files of the upstream project are not in the corpus and are not cited. The
sweep construction and its coverage assertions are software policy.

## Setup contract (what the authored guest does)

1. Copy the kernel text segment (648 bytes) and data segment (512 bytes) from the guest image
   (embedded with the assembler include directive from the ignored build directory, never committed)
   to 8-aligned uncached RDRAM.
2. Halt the RSP, write SP_PC 0.
3. SP DMA, with a DMA-idle wait after each transfer: text to IMEM 0 (length field 647), data to DMEM 0
   (511), a 224-byte state image to DMEM 0x008 (223), a 16-byte dummy header to DMEM 0x200 (15).
4. The state image starts from the kernel data bytes at 0x008 and patches: overlay slot 0 data
   address (the physical dummy state), lowpri slot 0x078, highpri slot 0x07C, the 32-byte banner
   field 0x080..0x09F (replaced by an authored pattern), the RDP buffer fields 0x0C8/0x0CC, current
   0x0D0 and sentinel 0x0D4 (authored 64 KiB buffers; never read because no RDP command is
   driven), and the queue pointer 0x0E0 (equal to lowpri).
5. Start: SP_STATUS 0x00D2AA00, SP_PC 0, SP_STATUS 0x5; wait for HALT. The kernel then idles at its
   `wakeup` symbol.
6. The queue is zeroed, 8-aligned, with at least 256 zero bytes after the last command. A command's
   first word is written last. A flush is the CPU write 0x01000005 to SP_STATUS, at least 10 nops,
   and the same write again.
7. No DP register setup: no driven command touches DP.

### SP_STATUS words used

| Word | Meaning |
|------|---------|
| 0x00D2AA00 | clear SIG0..SIG4 and SIG7, set SIG5 and SIG6 |
| 0x00000005 | clear halt, clear broke |
| 0x01000005 | flush: clear halt, clear broke, set SIG7 (SIG_MORE) |
| 0x06000400 (command) | low 24 bits 0x000400: bit 10, set SIG0 |
| 0x06001200 (command) | 0x001200: bit 12 set SIG1 and bit 9 clear SIG0 |
| 0x08004010 (command) | bit 14 set SIG2 and bit 4 set interrupt: the syncpoint |
| 0x00002008 (CPU) | bit 13 clear SIG2 and bit 3 clear interrupt |

Read bits: HALT 0x1, BROKE 0x2, SIG0 0x80, SIG1 0x100, SIG2 0x200, SIG5 0x1000, SIG6 0x2000,
SIG_MORE 0x4000 (masked in every comparison).

## Commands driven (internal commands only)

Noop 0x01000000; WriteStatus 0x06000400 (cycle 1 only) and 0x06001200 (cycle 2 only; the two words
never run in the same batch); TestWriteStatus 0x08004010 then mask word 0x00000200 (syncpoint plus
SP interrupt); Jump 0x02 with an address; Call 0x03 with an address (slot 0); Ret 0x04000000; DMA
0x05 forms: synchronous in to IMEM 0x1800 (IMEM offset 0x800), 64 bytes, flags 0x0000000C (IMEM
arbitration), and asynchronous out of DMEM 0x080, 64 bytes, flags 0xFFFF8000 (DMEM arbitration; a
16-byte transfer is too short to collide with the next load).

Not driven, and the omission is recorded: RDP commands 0x09 to 0x0B and the high-priority buffer swap.
Internal commands never load an overlay, so overlay loading is first exercised in Phase 14; the
tracer registers no overlay (the overlay table is unchanged by the run).

Cycle 1 batch (queue offsets): 0x00 Noop, 0x04 WriteStatus 0x06000400, 0x08 Jump to 0x14, 0x0C
Noop and 0x10 Ret (the called body), 0x14 Call to 0x0C slot 0, 0x1C DMA in, 0x2C DMA out async,
0x3C TestWriteStatus pair. Cycle 2 batch at 0x44: WriteStatus 0x06001200 then the same
TestWriteStatus pair.

## IMEM descriptor destination log (ledger rows of plan 13-12)

Every SP DMA descriptor with an IMEM destination is listed with the PC state at issue, so the
`ACTIVE_IMEM_WRITE` exclusion of RSP-07 (a beat covering the instruction at the PC wedges
permanently, by design) is visibly never reached:

| Descriptor | Destination | Length | RSP state at issue | Beat covers the PC |
|------------|-------------|--------|--------------------|--------------------|
| guest text load | IMEM 0x000 | 648 | halted | no (halted) |
| queue DMA in (synchronous) | IMEM 0x800 | 64 | running, PC below 0x288 | no |

The kernel's own overlay loads would land at IMEM 0x288 and above; none occurs in this tracer.
A DMA stall appears as outcome none with stall reason 5 (bank conflict) or 6 (queue full) and the
refusal counter reads 0 for ordinary DMA; a refusal of the PC-covering kind is the only expected
refusal and is not expected here.

## Expected table (protocol contract, SIG_MORE masked)

| Point | Expectation |
|-------|-------------|
| Boot idle | SP_STATUS 0x3003 (HALT, BROKE, SIG5, SIG6); SP_PC 0x018 (symbol `wakeup`); DMA idle |
| Cycle 1 syncpoint, idle | 0x3283 with the MI SP interrupt pending; after the CPU write 0x2008: 0x3083, interrupt clear |
| Cycle 2 syncpoint, idle | 0x3303; after 0x2008: 0x3103; SP_PC 0x018 |
| IMEM 0x800..0x83F | the authored 64-byte pattern: byte i is (0xA5 xor 7 i) and 0xFF |
| DMEM 0x0E4 | 0 (no overlay loaded) |
| Overlay table (DMEM 0x008..0x047) | unchanged: slot 0 holds the physical dummy state, the rest 0 |
| RDRAM out | an authored 32-byte pattern (byte i is (0x5A + 3 i) and 0xFF; the guest overwrote the banner field 0x080..0x09F) followed by 32 zero bytes. The zero half is a protocol-contract expectation about unused state fields and is a finding if a run disagrees |
| Each swept offset | exactly two syncpoint edges, then HALT, BROKE, SP_PC 0x018, SIG2 clear |
| Wrong overlay id 0x10000000 (control ROM) | no syncpoint edge, SIG0 clear, status 0x3003, SP_PC 0x27C (symbol `assertion_failed`), a BREAK instruction at IMEM 0x280 (checked by fields: opcode SPECIAL, function 0x0D), another flush re-halts at 0x27C; the success checker must report FAIL for this control |

Status arithmetic (re-derivable by hand from the bit layout above): cycle 1 runs set-SIG0 and then
the syncpoint sets SIG2, so 0x3003 + 0x80 + 0x200 = 0x3283 with SIG1 clear; after 0x2008 clears SIG2
it is 0x3083. Cycle 2 runs 0x06001200 which clears SIG0 and sets SIG1, then the syncpoint sets SIG2:
0x3003 + 0x100 + 0x200 = 0x3303 with SIG0 clear; after 0x2008: 0x3103. The control ROM runs neither
cycle, so its SIG0 stays at the boot value (clear) and its only batch has the wrong overlay id as its
first command, so the overlay-id error is taken before any set.

The SP_PC expectation 0x27C of the wrong-overlay control is valid only after the RSP-06 self-branch
row (`sp-break-resume-v1`: BREAK resumes at the next architectural PC, a BREAK in a delay slot halts
at the branch target). That row is a precondition of this expectation.

## Sweep construction and coverage assertions (software policy)

Offset indices 0 to 255, with delay N = 128 + index nops (recorded correction below; the first version used N = index). Per offset: write batch A (one syncpoint), flush A, a delay of N nops (a computed
jump into a nop sled; one instruction is one tick), write batch B (one syncpoint), flush B. The CPU
polls SP_STATUS for SIG2, counts one edge per observation and clears it with 0x2008. The RSP idle
race window is 6 ticks, from the MFC0 at 0x004 to the BREAK at 0x014; the flush spacing is 11 ticks.

Coverage assertions, enforced by plan 13-15 from the observer's per-offset records (the checker
is `check_coverage` in the oracle):

1. offsets whose first B write lands before, inside and after the idle race window (all three);
2. at least one bank-conflict stall in each bank (IMEM and DMEM);
3. the single-flush control ROM (flush B dropped) loses at least one second write, because the RSP is
   halted with SIG_MORE set; that offset records one edge instead of two.

If coverage is missed the sweep range is fixed; the core is never tuned.

## Controls

| ROM | Assembler symbol | Behavior |
|-----|------------------|----------|
| phase13-qtrace-s32k | none | boot, cycle 1, cycle 2, sweep |
| phase13-qtrace-wrong-overlay-s32k | `QTRACE_WRONG_OVERLAY` | boot, then one batch whose first command is the wrong overlay id; no cycle batch and no sweep |
| phase13-qtrace-single-flush-s32k | `QTRACE_SINGLE_FLUSH` | as the accepted ROM with flush B dropped in the sweep |

The three ROMs are build-only manifest rows: each embeds the Unlicense microcode and the IPL3 asset.

## Regression pins (never expectations)

Tick counts, digests, stall counts, the refetch count, the exact DMEM 0x0E0 and 0x058 values and the
final SIG_MORE are recorded by plan 13-15 as regression pins, labelled so, and kept out of every pass
criterion.

## Recorded correction of the sweep range and the single-flush control (plan 13-17)

Reason: the first run (plan 13-15, observed data only) put every first B write before the idle race window
(classes before 256, inside 0, after 0). Observed positions, in guest ticks after the A write: the first B write
lands 25 + N ticks after it (checked at N = 0 and N = 190 to 200); the window of the idle episode that follows batch
A alone opens 295 ticks after the A write (observed at the one offset where B was lost) and is 6 ticks wide, so it
closes at 301. Derived classes by arithmetic: before for 25 + N < 295 (N below 270), inside for 25 + N from 295 to
301 (N from 270 to 276), after for N above 276.

New range (committed before the guest change, before any run): delay N = 128 + index for index 0 to 255, so N runs
from 128 to 383: before 128 to 269, inside 270 to 276, after 277 to 383. The layout include gains the constants
`QT_SWEEP_DELAY_BASE` (128) and `QT_SLED_NOPS` (384). The contract criteria, the oracle and the committed expected
file are unchanged: the sweep is still 256 records with exactly two syncpoint edges each in the accepted ROM.

Single-flush control decision: the guest resynchronises after a lost write. In the single-flush ROM only, when the edge
poll ends with one edge, the guest records one edge, issues one recovery flush, consumes the second syncpoint (SIG2 clear
with 0x2008) and waits for the idle state, so the unread batch B word is not consumed by the next offset's flush and no
later offset ends with SIG2 set. The oracle's `check_single_flush` already accepts a row with one edge and requires a
clean ending for every other row, so no expectation edit is needed. The accepted ROM contains no recovery code.

## Run results, claim and limits (plan 13-15)

Claim wording, exactly: unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest. Nothing is
claimed about libdragon software, games, accuracy or hardware compatibility.

Result on the provisional id `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k`: every contract criterion of the table above
passes for the accepted ROM (judged by `fixtures/qtrace/qtrace_judge.py` against the unchanged oracle), coverage passes
(before, inside and after the idle race window all occur; bank-conflict stalls in both banks), no attempt was refused, and
both controls behave as required (the wrong-overlay record makes the accepted-ROM success checker report FAIL).

Limits: SP DMA read-back is not modelled; arbitration is software policy, unqualified against hardware; no RDP command is
driven; the high-priority buffer swap is not driven; internal commands only; overlays are not loaded.

### Regression pins (never expectations)

Each line below was recorded from the passing run of the accepted ROM and is asserted separately by `repo.qtrace-check`.

- regression pin (recorded on a provisional id; re-recorded as behavior lands in Phases 14 and 15; never cross-phase evidence): completion tick 710481
- regression pin (recorded on a provisional id; re-recorded as behavior lands in Phases 14 and 15; never cross-phase evidence): bank-conflict stalls IMEM 8 and DMEM 6
- regression pin (recorded on a provisional id; re-recorded as behavior lands in Phases 14 and 15; never cross-phase evidence): refetch count 14
- regression pin (recorded on a provisional id; re-recorded as behavior lands in Phases 14 and 15; never cross-phase evidence): DMEM 0x0E0 = 35655760 and DMEM 0x058 = 35651612 (decimal)
- regression pin (recorded on a provisional id; re-recorded as behavior lands in Phases 14 and 15; never cross-phase evidence): final SIG_MORE 0
- regression pin (recorded on a provisional id; re-recorded as behavior lands in Phases 14 and 15; never cross-phase evidence): final machine digest 403e23686c42ef15de40a5c6e167ab3ef0472494e931096f97d8e800201b77b5
