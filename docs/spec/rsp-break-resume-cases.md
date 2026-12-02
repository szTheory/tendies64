# RSP BREAK resume, SP_PC discard and SP_STATUS mask: expectations (policy sp-break-resume-v1)

Status: expectations, committed before the first run of the tests that check them (RSP-06, plan 13-11).
Scope: the four provisional v1.3 ids `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3` and its `-e4k`, `-e16k` and `-s32k` save
selections (descriptor 14, model 22, state 27). The predicate is `t64_has_rsp_resume_policy`. Every other id keeps its
present behavior; the old-profile pins in `core/tests/test_rsp_control.c` and `core/tests/test_sp_dma.c` stay unedited.
The profile descriptor text `sp_register_policy` of the four ids names the policy in the same change as the behavior.

Evidence tier: authored-scope software interface, unqualified against hardware. Every row carries one basis label:

- **cited**: a corpus file or a pinned public wiki revision states the fact (named per row, paraphrased here; no upstream
  text or comment is copied).
- **protocol contract**: follows from the register and instruction definitions already in `docs/spec/rsp-profile.md`.
- **software policy**: chosen here; no source states it. Non-straight-line BREAK rows are in this class, "informed by but
  not independently cited from upstream".

Sources named in this document:

- Corpus (pinned libdragon text files, kept only in the ignored fixture tree): `rsp_queue.inc` (the idle wait of the queue
  kernel) and `rsp_assert.inc` (the assertion loop).
- n64brew wiki, "Reality Signal Processor/Interface", revision (oldid) 5376, read once on 2026-12-01 for this plan: the
  halted SP_PC read, the SP_PC write note, the SP_STATUS write layout and the same-write set-and-clear note.
- n64brew wiki, "Reality Signal Processor/CPU Core", revision (oldid) 5539, read once on 2026-12-01: the 12-bit PC and its
  wrap from 0xFFC to 0x000.
- CPU-side libdragon C files are not in the corpus and are not cited. No test-ROM source is used. A claim of an earlier
  research note that the host wake-up path writes only status and never SP_PC is therefore not used as a source here.

## BREAK: the PC after the halt

On the new ids BREAK retires, sets HALT and BROKE, raises the SP interrupt when INTR_BREAK is set (unchanged), moves the PC
to the next architectural PC and clears both delay flags. Clear-halt then fetches from that PC with no PC write. Let "slot
address" be the address of the BREAK when it sits in a delay slot.

| Case | Setup | PC after halt | Status low bits (HALTED, BROKE) | Basis |
|---|---|---|---|---|
| straight-line | BREAK at P not in a delay slot | P+4 | both set | cited: in `rsp_queue.inc` the word after the idle `break` is the label that the no-sleep branch also targets, so the kernel continues at the next word after a resume; the Interface page (oldid 5376) says a halted SP_PC reads as the address the RSP executes when unhalted |
| wrap | BREAK at 0xFFC | 0x000 | both set | cited: the CPU Core page (oldid 5539) says execution continues at 0x000 after 0xFFC; combined with the straight-line row |
| BREAK at a jump target | J to T, nop slot, BREAK at T | T+4 | both set | cited: the straight-line row (the BREAK is not in a slot) |
| self-branch | branch to itself at A, BREAK in the slot | A | both set | software policy, informed by but not independently cited from upstream (`rsp_assert.inc` holds this shape, a branch to itself with a break in the slot, but no corpus file states the PC after the halt) |
| taken branch | BEQ r0,r0 at B to T (T not B), BREAK in the slot | T | both set | software policy (delay-slot semantics plus the 12-bit PC rule) |
| not-taken branch | BNE r0,r0 at B, BREAK in the slot | B+8 | both set | software policy |
| JAL | JAL at B to T, BREAK in the slot | T, with r31 = B+8 already written | both set | software policy |
| JR | JR r1 at B, r1 = T, BREAK in the slot | T | both set | software policy |
| double BREAK | BREAK at P; host writes 0x5 (clear halt and clear broke); BREAK at P+4 | P+4 after the first halt, P+8 after the second | HALTED and BROKE set again after the second | cited for the straight-line step, protocol contract for the BROKE clear (the write is the register definition of the clear-BROKE command) |

After each halt in the table both delay flags are clear (`delay_slot_pending` false, `branch_bubble_pending` false).
After a resume from the taken-branch case, the instruction at T executes next with no bubble owed: an ADDIU at T followed
by a BREAK at T+4 leaves its result in the register and the PC at T+8 (software policy).

Not modeled and not claimed: the un-halt pipeline quirk that the queue kernel's own comments describe, any halt timing
between the branch and its slot other than the single-step path, and the PC after a BREAK whose slot holds a second branch
(refused today).

Legacy ids (`ntsc-cart-4m-openipl3-rsp-functional-v1`, the si-v2 ids, every other id): BREAK sets HALT and BROKE, the PC
stays where it was (on the BREAK; the slot address for a BREAK in a slot), the delay flags are cleared only when the BREAK
was in a slot, and a clear-halt re-executes the BREAK. This is the existing software policy and stays.

## SP_PC write while halted

On the new ids an accepted SP_PC write (halted, address masked to 0x0FFC as today) also clears `delay_slot_pending` and
`branch_bubble_pending`, so the next fetch is the written PC.

| Case | Setup | Expectation | Basis |
|---|---|---|---|
| discard | halted machine with `delay_slot_pending` and `branch_bubble_pending` set and `delay_target` 0x080 (synthetic: the test writes these members directly; the reachable path is a host single-step between a branch and its slot), SP_PC written 0x020, IMEM 0x020 ADDIU r4,r0,3 and 0x024 BREAK | both flags clear after the write; after clear-halt r4 = 3 and the PC is 0x028 (never 0x080) | cited: the Interface page (oldid 5376) says an SP_PC write resets the RSP CPU pipeline so a pending writeback or branch is discarded; the setup is labelled synthetic |
| running write | SP_PC written while running | refused exactly as today | protocol contract (unchanged) |
| legacy | same setup on a legacy id | flags stay set after the write | existing behavior, unchanged |

## SP_STATUS command word: bits 25-31

On the new ids a status command word is masked with 0x01FFFFFF before it is validated or acted on, for both origins.
The raw word stays in the bus trace.

| Case | Setup | Expectation | Basis |
|---|---|---|---|
| RSP origin | RSP program writes 0xFE000400 (SET_SIG0 plus bits 25-31) through MTC0 to register 4 | behaves as 0x00000400: SIG0 set, instruction retires | cited: `rsp_queue.inc` writes a whole command word with the high byte holding a command id into this register, and states that the register uses only 25 bits; the Interface page (oldid 5376) lists bits 31-25 of the write layout as unused (it does not say "ignored") |
| CPU origin | host bus write of 0xFE000400 to SP_STATUS | behaves as 0x00000400 | software policy (the wiki unused-bit marking, applied to the host origin) |
| only unused bits | host write of 0xFE000000 | no change to any flag; accepted | software policy |
| raw word in trace | RSP program writes 0xFE000400 through MTC0 with the trace on | the bus trace record carries the raw word 0xFE000400 with the register address (the guest write wrapper emits the word it received; the host write path emits no record) | protocol contract (the trace keeps what the bus carried); amended in plan 13-11 after the code showed the host path has no trace record |
| legacy | the same words on a legacy id | refused with the unsupported status and no flag changes (host); the MTC0 does not retire (guest) | existing behavior, unchanged |

## Divergences recorded, not changed here

- Set and clear of one flag in the same write: the Interface page (oldid 5376) says no effect, the prior state is kept;
  the core applies clear then set so set wins (`docs/spec/rsp-profile.md`). Software policy, left as is on every id. After a
  freeze a change would need a new id.
- DMA address and length register read-back: the wiki describes values that advance during a transfer; the core returns
  the written latches (recorded in `docs/profile-limits.md`).
- The un-halt pipeline quirk and any hardware resume timing: not reproduced.
- Every non-straight-line BREAK row above is software policy and unqualified against hardware.
