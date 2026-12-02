# RSP SP DMA beat arbitration: policy sp-dma-beat-priority-v1 and hand-derived cases

Status: expectations, committed before the first run of the tests that check them (RSP-07, plan 13-12).
Label for everything below: **policy-derived, unqualified against hardware**. The policy is a software choice of this
model. The SGI programmer's guide documents single-ported memories, the active and pending DMA queue and the peak transfer
rate, and says nothing about the simultaneous result (see `docs/spec/rsp-profile.md`); the n64brew Interface page
(oldid 5376) says there is no bus arbiter and describes a lost or duplicated access when both sides touch the single-port
memory at once. This policy is neither of those; it is a deterministic rule chosen so DMA always completes.

Scope: the four provisional ids `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3` and its `-e4k`, `-e16k`, `-s32k` variants,
behind `t64_has_rsp_dma_beat_policy`. The policy name is carried in the descriptor text `sp_model_version`. No state
member is added. Every other id keeps today's refusal behavior.

## Policy rules (sp-dma-beat-priority-v1)

Setup facts (existing, unchanged): a queued descriptor has 12 setup opportunities; then one 8-byte beat per opportunity;
promotion of the pending descriptor brings 12 fresh setup opportunities; DMA_BUSY and DMA_FULL derive from the active and
pending descriptors; IMEM destinations are SP addresses with bit 12 set (0x1800 is IMEM offset 0x800). One instruction
retires per opportunity when nothing stalls (the one-tick instruction cost; `docs/spec/cpu-timing.md` is the CPU table,
the RSP issue rate is the model's one opportunity per tick).

1. If the RSP is halted, or the DMA step due this opportunity is none or setup, nothing changes. Setup never conflicts.
2. A conflict exists when a beat is due and (the beat's bank is IMEM and this opportunity fetches an instruction, or the
   beat's bank is DMEM and the decoded instruction or pair does a scalar load or store or an LWC2 or SWC2 access). Either
   direction (single port).
3. On a conflict the beat commits (bytes, cursor, completion, promotion, link invalidation) and the opportunity retires
   nothing: PC, delay flags, delay target, bubble flag, registers, ready ticks, `memory_access_ready_tick` and the CP0
   state are unchanged, `stall_slots` grows by one, and the whole instruction (with its vector partner) is fetched and
   decoded again at the next opportunity, so it sees the post-beat memory.
4. With no conflict the beat commits first, then the instruction retires. A beat to DMEM and a non-memory instruction
   both proceed. An MFC0 of DMA_BUSY or DMA_FULL on the final beat reads the post-beat value.
5. A dependency stall with a beat due commits the beat. The recorded stall reason is bank conflict when rule 2 holds,
   else the dependency reason. A branch bubble has no fetch, so the beat commits and the bubble is consumed.
6. An unsupported word with an IMEM beat due stalls and is not classified this opportunity (the bytes may change). With a
   DMEM beat due the beat commits and the instruction is refused as today.
7. In a delay slot a stall keeps `delay_slot_pending` and its target; a beat may overwrite the bytes at the pending
   target, which are then fetched with the new bytes.
8. Length, count, skip, bank wrap, 12 setup opportunities per descriptor, promotion, DMA_BUSY and DMA_FULL are unchanged.
   Progress bound: consecutive arbitration stalls of one instruction are at most the beats of the active descriptor; then
   the next descriptor's 12 setup opportunities exceed any dependency delay (at most 3).

Arbitration stall reporting (new ids only): the attempt outcome is none (not refused), the stall reason is bank conflict,
the refusal reason is none, so ordinary DMA is never counted as a refusal. Legacy ids keep outcome refused.

Full queue (software policy): an RSP `MTC0` to a DMA length register while both the active and the pending slot are
taken commits the due DMA step, retires nothing, records the new stall reason "DMA queue full" and is retried at the next
opportunity; it is accepted once a slot frees. An invalid span and an exhausted token stay refused.

## Exclusion: active-PC IMEM overwrite (an explicit narrowing of RSP-07)

A beat that would overwrite the four bytes of the instruction at the current PC keeps today's refusal reason
`ACTIVE_IMEM_WRITE`: neither the beat nor the instruction commits, and the refusal repeats at every later opportunity (a
permanent wedge by design: the guide calls loading microcode over the executing PC undefined, and a running RSP cannot be
halted by the CPU in this model). "SP DMA completes while the RSP executes" therefore excludes a transfer whose beat covers
the PC. None of the three pinned microcodes needs it: the overlay text lands at IMEM 0x288 and above while the PC waits
below, the overlay load waits for the DMA inside the kernel, every mixer and rdpq DMA destination is DMEM, and the model's
overlap test covers only the four bytes at the PC. This sentence is repeated in REQUIREMENTS RSP-07, the ROADMAP Phase 13
success criterion 4, VER-08 and `docs/profile-limits.md`. Internal queue commands never load an overlay, so overlay loading
is first exercised in Phase 14.

## Cases (hand derived; ticks counted from the tick at which the host clears HALT, tick 0)

Common setup: the host queues the descriptor or descriptors and clears HALT (write 0x1 to SP_STATUS) at tick 0; RSP
opportunities fall on ticks 1, 2, 3 and so on; setup of the first descriptor occupies ticks 1 to 12, so a beat is first
due at tick 13. Programs are encoded by hand. "stalls" is the model's `stall_slots`. Each case also asserts on every
opportunity of the new ids that the outcome is not refused and the refusal reason is none.

### A: two queued descriptors, skip and count

RDRAM byte at 0x1000+i equals i for i in 0 to 47. IMEM from 0: `addiu $1,$1,1` repeated (0x24210001). First request: SP
0x1800, DRAM 0x1000, read length word 0x0080100F (16 bytes per row, 2 rows, skip 8: rows at DRAM 0x1000 and 0x1018, four
beats). Second request: SP 0x0200 (DMEM), DRAM 0x1028, read length 7 (one beat). Both are queued at tick 0.

| Tick | Event | After the tick |
|---|---|---|
| 12 | setup of the first descriptor ends; 12 instructions retired | retired 12, DMA_BUSY and DMA_FULL set |
| 13 to 16 | IMEM beats 1 to 4 conflict with the fetch; four stalls | retired 12 |
| after 16 | first descriptor complete, second promoted | DMA_FULL clear, DMA_BUSY set |
| 17 to 28 | setup of the second descriptor (12); instructions retire | retired 24 at tick 28 |
| 29 | the DMEM beat and the non-memory instruction both proceed | retired 25, `$1` = 25, PC 0x064, stalls 4, DMA idle |

Bytes: IMEM 0x800 to 0x80F = 00 to 0F, IMEM 0x810 to 0x81F = 18 to 27, DMEM 0x200 to 0x207 = 28 to 2F; the bytes next to
each destination and all of RDRAM are unchanged.

### B: DMEM write-out against a store

DMEM 0x300 to 0x30F = 40 to 4F. Program: `lui $2,0xA1A2` (0x3C02A1A2), `ori $2,$2,0xA3A4` (0x3442A3A4), ten nops, then
`sw $2,0x300($0)` (0xAC020300) at PC 0x030. Request: write length 0x0F, SP 0x300, DRAM 0x2000 (two beats).

Ticks 13 and 14: each has a due DMEM beat and the sw (a DMEM access): beat 1 and beat 2 commit, two stalls. Tick 15: no
beat is due; the sw retires. Result: RDRAM 0x2000 to 0x200F = the old bytes 40 to 4F, DMEM 0x300 to 0x303 = A1 A2 A3 A4,
stalls 2.

B-prime: nine nops, so the sw is at PC 0x02C and issues at tick 12 (setup, no beat due): the store lands first, no stall,
and RDRAM 0x2000 starts A1 A2 A3 A4 then 44 to 4F.

### C: the active PC (the exclusion)

IMEM from 0: nops. Request: 8 bytes (length 7) to IMEM 0x030 (SP 0x1030). At tick 13 the PC is 0x030 (12 nops
retired): the beat covers the PC and is refused with `ACTIVE_IMEM_WRITE`. At tick 40: cursor 0, retired 12, PC 0x030, the
IMEM bytes unchanged, outcome refused at every opportunity from 13 (an exclusion, not a stall).

C-prime: destination SP 0x1038, the 8 bytes are the words 0x24030007 (`addiu $3,$0,7`) then 0x0000000D (BREAK). The beat
at tick 13 does not cover PC 0x030 (it covers 0x038 to 0x03F) and conflicts with the fetch: one stall, beat commits.
Ticks 14 and 15: nops at 0x030 and 0x034 retire; tick 16: the addiu at 0x038; tick 17: BREAK at 0x03C. Result `$3` = 7 and
PC 0x040 (BREAK moves the PC on, plan 13-11), stalls 1.

### D: a delay slot

IMEM: nops at 0x00 to 0x28 (eleven), `beq $0,$0,0x80` at 0x2C, a nop in the slot at 0x30. The branch target is the
slot address plus the word offset times four, so the offset is (0x80 - 0x30) / 4 = 0x14 and the word is 0x10000014.
Request: 8 bytes to IMEM 0x080 (SP 0x1080) holding 0x24030009 (`addiu $3,$0,9`) then BREAK.

The branch retires at tick 12 (setup). Tick 13: the slot fetch conflicts with the beat: the beat commits, the slot stalls
with `delay_slot_pending` still set and the target still 0x80. Tick 14: the slot retires and PC becomes 0x80 with the
taken-branch bubble owed. Tick 15: the bubble. Tick 16: the addiu at 0x80. Tick 17: BREAK at 0x84. Result `$3` = 9 and
PC 0x088.

Stall count (derived by hand here): one arbitration stall (tick 13) plus the bubble slot that the model counts in
`stall_slots` (tick 15) gives `stall_slots` 2 and arbitration stalls 1. The planning record's remark that the stall count
"2" looks inconsistent with a single 8-byte beat is resolved this way: the second counted slot is the branch bubble, not a
second beat.

### E: the progress bound

IMEM from 0: nops. Request: 2048 bytes to IMEM 0x800 (SP 0x1800, length word 0x7FF), 256 beats. Ticks 13 to 268 each
conflict with the fetch (256 stalls). The 13th instruction retires at tick 269: retired 13 at tick 269, stalls 256, the
DMA is complete and IMEM 0x800 to 0xFFF equals the 2048 source bytes.

### F: a full queue

Two requests are queued by the host at tick 0 (DMEM 0x200 from DRAM 0x1000, 8 bytes; DMEM 0x208 from DRAM 0x1008, 8
bytes), so the active and pending slots are taken. The RSP program loads r1 = 0x210, r2 = 0x1010, r3 = 7 and issues
`mtc0 $1,c0`, `mtc0 $2,c1`, `mtc0 $3,c2` (read length) at about tick 6, forty nops and a BREAK. The third request
is issued while the queue is full: the due DMA step commits, the MTC0 stalls one slot with the new stall reason
and retries; no opportunity is ever refused; the request is accepted after the first descriptor completes. No tick values
are asserted. Asserted: all three descriptors complete, DMEM 0x200 to 0x217 equals DRAM 0x1000 to 0x1017, the RSP halts
on the BREAK, at least one stall with the new reason was observed, and the refused count is 0.

### G: RSP-issued DMA with a busy poll (the shape of the queue kernel)

Program: `addiu $1,$0,0x1800`, `addiu $2,$0,0x2000`, `addiu $3,$0,0x1F` (32 bytes), `mtc0 $1,c0`, `mtc0 $2,c1`, `mtc0
$3,c2`, then a loop `mfc0 $4,c6` (DMA_BUSY), `bne $4,$0,loop`, nop, then BREAK. The IMEM destination makes every
beat conflict with the fetch. No tick values are asserted. Asserted: the 32 bytes reach IMEM 0x800 to 0x81F equal to DRAM
0x2000 to 0x201F, the RSP halts on the BREAK with `$4` = 0, at least one bank-conflict stall was observed, the refused
count is 0.

### Legacy ids (unchanged)

On `ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k` and `ntsc-cart-4m-openipl3-rsp-functional-v1`, with the program and
request of case E shortened to 8 bytes: at tick 40 retired 12, PC 0x030, DMA cursor 0 and IMEM unchanged; the latest
opportunity reports outcome refused with refusal reason bank conflict. This is the existing refusal behavior; it is not
changed.
