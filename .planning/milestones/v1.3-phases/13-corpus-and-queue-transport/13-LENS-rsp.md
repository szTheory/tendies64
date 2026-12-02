# Phase 13 lens: RSP behaviour and the queue tracer (RSP-06, RSP-07, RSP-08)

2026-12-01. Repo read at `7716721`. Labels: OBS (code or text read), RUN (assembled in scratch), CITED, INF, UNK. Nothing
ran on the emulator core; no `build/` write (pinned Binutils used read-only).
Upstream `LD:` = `n64brew/libdragon` at `98154dafd5ac50e74ee09a5de1035d24a53f54f0`, named text files only.
Wiki: n64brew "Reality Signal Processor/Interface" (oldid 5376) and ".../CPU_Core" (oldid 5539), quoted through a fetch
tool; community documentation, not vendor truth.
RUN: `rsp_queue` text 648 B `71f2d919...c4a6`, data 512 B `12f20f97...d6cd5`; mixer and rdpq text digests also match
SYNTHESIS. All offsets below are from that ELF.
## 1. Decision points
### D1. BREAK and resume (RSP-06) - reversible until the Phase 15 freeze
**Recommend** policy `sp-break-resume-v1` on new ids: BREAK retires, sets HALT|BROKE (interrupt if INTR_BREAK), sets PC to
the next architectural PC (`delay_slot_pending ? delay_target : (pc+4)&0xffc`), clears `delay_slot_pending` and
`branch_bubble_pending`. Clear-halt then fetches from PC with no PC write.

| Case | PC after halt | Basis |
|---|---|---|
| Straight line at P | P+4 | CITED: `LD:include/rsp_queue.inc:394-408` runs on after `break` at :403; `LD:src/rspq/rspq.c:49-60,975-996` wakes with status writes only, never SP_PC; wiki Interface: halted PC reads "return the address of the instruction that the RSP will execute when it is unhalted" |
| Self-branch at A, BREAK in its slot | A | CITED: `LD:src/rsp.c:195-201,333-336` detects an assert as `IMEM[SP_PC+4] == 0x00BA000D` ("infinite loop with the break instruction in the delay slot") |
| Taken branch to T (T not the branch), BREAK in slot | T | Software policy (delay-slot semantics plus the wiki PC rule) |
| Not-taken branch at B, BREAK in slot | B+8 | Software policy |
| JAL or JR, BREAK in slot | target; link already written | Software policy |
| Branch to T, BREAK at T (not in a slot) | T+4 | Straight-line row |
| BREAK at 0xFFC | 0x000 | CITED: wiki CPU_Core PC wraps; combined with the straight-line row |
| Dropped taken-branch bubble; other resume timing | none | Software policy; hardware UNK (`rsp_queue.inc:410-420` reports an un-halt pipeline quirk the model does not reproduce) |

Alternatives: keep PC on BREAK (kernel never leaves idle); always P+4 (wrong in a delay slot).
Why: OBS `core/t64_rsp.c:2416-2425` sets flags and never moves PC. Lens-paths reports n64-systemtest `op_break.rs` agrees on
straight-line and taken-branch cases; NOT re-verified here (see section 4), so do not cite it as checked. The SGI guide does
not settle the PC (`docs/spec/rsp-profile.md:60`).
### D2. SP_PC write while halted discards a pending branch - reversible until freeze
**Recommend** include in RSP-06: on new ids an accepted SP_PC write also clears both delay flags (CITED: wiki Interface,
writes "reset the RSP CPU core pipeline"). OBS `core/t64_sp.c:853-872` sets only `pc`; reachable via host single-step
between a branch and its slot. Alternative: record as a divergence.
### D3. SP_STATUS unused bits (RSP-06) - reversible until freeze
**Recommend** on new ids mask the command with `0x01ffffff` for both origins before acting; keep the raw word in the bus
trace. CITED: `LD:include/rsp_queue.inc:684-693` writes the whole command word because "the SP_STATUS register uses only 25
bits"; wiki write table marks 31-25 unused (does not say "ignored"). RSP origin is source-cited; CPU origin is software
policy on the same register. OBS `core/t64_sp.c:737-747` refuses with `BUS_UNSUPPORTED`. Alternative: guest origin only.
**D3b** (not required): wiki says set+clear of one flag keeps the prior value; core says set wins (`rsp-profile.md:42`).
**Recommend** leave and list as a divergence: no write of both seen in the kernel or `rspq.c`.
Alternative: adopt now; after the freeze it needs a new id.
### D4. DMA arbitration `sp-dma-beat-priority-v1`, unqualified against hardware (RSP-07) - reversible until freeze
Per RSP opportunity on new ids (OBS sites: `t64_sp.c:456-557`; `t64_rsp.c:1459-1486` bubble, `:2074-2096` unsupported,
`:2129-2156` dependency, `:2158-2193` issue):
1. HALTED, or the DMA step is NONE or SETUP: unchanged. Setup never conflicts.
2. Conflict = a BEAT is due AND (IMEM bank and this opportunity fetches) OR (DMEM bank and the decoded instruction or pair
   does a scalar or LWC2/SWC2 access). Either direction (single port).
3. On conflict: schedule the next opportunity, commit the beat (bytes, cursor, completion, promotion, link invalidation),
   retire nothing. PC, delay flags and target, bubble flag, registers, ready ticks, `memory_access_ready_tick` and CP0 are
   unchanged; `stall_slots` +1. The whole instruction (and its VADD partner) is re-fetched and re-decoded next opportunity,
   so it sees post-beat memory.
4. No conflict: beat commits first, then the instruction (an MFC0 of DMA_BUSY/FULL on the final beat reads the post-beat
   value; the code already re-reads after commit). DMEM beat plus non-memory op: both.
5. Dependency stall with a beat due: commit the beat; reason = bank conflict if rule 2 holds, else the dependency reason.
   Branch bubble: no fetch, so the beat commits and the bubble is consumed.
6. Unsupported word with an IMEM beat due: stall, do not classify (bytes may change). With a DMEM beat: beat commits,
   instruction refused (as today).
7. Delay slot: a stall keeps `delay_slot_pending` and target; a beat may overwrite the pending target, which is fetched with
   the new bytes.
8. Length/count/skip, bank wrap, 12 setup per descriptor, promotion, DMA_BUSY (active or pending) and DMA_FULL (both) are
   unchanged. A second request queues; promotion brings 12 fresh setup opportunities. Progress bound (INF from the rules):
   consecutive arbitration stalls of one instruction <= beats of the active descriptor, then the next descriptor's 12 setup
   opportunities exceed any dependency delay (<= 3).
No new state member. Alternatives: instruction wins (deadlocks, today's G3); instantaneous DMA (loses beats, state and the
in-flight export cases Phase 14 needs).
### D5. IMEM beat over the instruction at PC - reversible until freeze
**Recommend** keep the `ACTIVE_IMEM_WRITE` refusal (`t64_sp.c:539-547`): neither commits, every later opportunity repeats,
in straight line, delay slot or bubble (PC = target). The guide calls it undefined; the CPU cannot halt a running RSP, so it
is a deliberate permanent wedge. Write this exclusion into the policy text and into the RSP-07 claim ("completes" does not
cover active-PC overwrite). Pinned kernel is unaffected: overlay text lands at IMEM 0x288 and up, PC waits below 0x288.
Alternative: commit the beat and re-fetch (literal reading of the SYNTHESIS sentence; more progress, invents behaviour).
SYNTHESIS does not address this case; lens-paths recommends keeping the refusal.
### D6. Third request while the queue is full - reversible until freeze
**Recommend** new ids: the due DMA step (setup or beat) commits, the MTC0 stalls one slot (new diagnostic stall reason) and
retries. Today neither commits (`t64_rsp.c:2188-2193`), so it wedges. Wiki does not describe the case: software policy.
Invalid span and token exhaustion stay refused. The libdragon sites read here poll first (`LD:include/rsp_dma.inc:98-103`
DMA_FULL; rdpq triangle send DMA_BUSY). Alternative: keep the refusal.
### D7. An arbitration stall is not a refusal - reversible
**Recommend** outcome `ATTEMPT_NONE`, stall reason `BANK_CONFLICT`, refusal reason NONE. Otherwise the G8 refusal ledger and
`runner/t64_rsp_diagnostic.c:540` count ordinary DMA as refusals. Gate by predicate; legacy ids keep `REFUSED`. Alternative:
keep REFUSED and filter in the tracer.
### D8. Predicates and names - reversible until freeze
Two capability predicates (resume policy covering D1-D3; DMA policy covering D4-D7). Put the name in the new family's
`sp_model_version`, e.g. `rsp-functional-issue-dma-beat-priority-divider-integer-v2` (under the 64-byte field). Coordinate
with the CORE-07 registration plan.
### D9. Tracer shape (RSP-08) - reversible
**Recommend** one authored CPU guest ROM with an internal offset sweep, two defsym controls, and a new public-API test that
steps the machine and records coverage and the first refused attempt (pc, word, reason). Alternatives: host-driven C harness
with no CPU guest (fails "driven by an authored guest"; fine as an extra); one ROM per offset (manifest churn).

**Setup contract** (restates `LD:src/rspq/rspq.c:521-660`, `rspq_internal.h:195-218`, `src/rsp.c:51-56,152-158`):
- Copy kernel text and data to 8-aligned uncached RDRAM. SP halted, SP_PC = 0. DMA text -> IMEM 0 (len 647); data -> DMEM 0
  (511); state image -> DMEM 0x008 (223); dummy header -> DMEM 0x200 (15). Wait DMA_BUSY between transfers.
- `rsp_queue_t` = 224 B at DMEM 0x008..0x0E7: overlay `data_rdram[16]` 0x008; `idmap[16]` 0x048; pointer stack[8] 0x058;
  lowpri 0x078; highpri 0x07C; banner[32] 0x080; rdp_mode 0x0A0; scissor 0x0C0; RDP buffers 0x0C8; current 0x0D0; sentinel
  0x0D4; fill 0x0D8; bitdepth/syncfull/debug/pad 0x0DC; queue pointer 0x0E0; current overlay u16 0x0E4. Then 256 B command
  buffer 0x0E8, internal table 0x1E8, overlay area 0x200. Start from the kernel data bytes; patch lowpri, highpri, queue
  pointer (= lowpri), RDP buffers/current/sentinel (buffer size 64 KiB), `data_rdram[0]` = phys(dummy state).
- Dummy header 16 B: state_start u16 0, state_size u16 7, state_rdram u32 phys(16 B dummy), then text_rdram, text_size,
  command_base all 0.
- Overlay ids: top nibble of the command word; 0 = internal; the tracer registers none. (Phase 14 needs: table entry =
  phys(data) | ((size-1)>>4)<<24, `idmap[id]`=id, command_base = id<<5, text_size-1.)
- Signals: SIG2 syncpoint, SIG3/4 highpri running/requested, SIG5/6 buffer done, SIG7 more.
- `SP_STATUS = 0x00D2AA00` (clear SIG0-4 and SIG7, set SIG5, SIG6), SP_PC = 0, `SP_STATUS = 0x5`; wait HALT.
- Queue: zeroed, 8-aligned, >= 256 B zero slack after the last command (the kernel over-reads). Use one long linear region.
  Write each command's first word last. Flush = `0x01000005`, >= 10 nops, same again.
- Omit DP register setup: no driven command touches DP, and it keeps the tracer independent of VID-08. (START=END at boot is
  accepted today if the planner prefers fidelity.)

**Commands** (internal only): Noop `0x01000000`; WriteStatus `0x06000400` (set SIG0), `0x06001200` (clear SIG0, set SIG1);
TestWriteStatus `0x08004010`,`0x00000200` (syncpoint plus SP interrupt); Jump `0x02`|addr; Call `0x03`|addr, slot 0; Ret
`0x04000000`; DMA `0x05`|rdram, dmem, len-1, flags: (a) sync in to IMEM 0x1800, 64 B, flags `0x0000000C` (IMEM arbitration);
(b) async out of DMEM 0x080, 64 B, flags `0xFFFF8000` (DMEM arbitration; 16 B is too short to collide, INF). RDP commands
0x09-0x0B are Phase 15; highpri SwapBuffers is not driven (record it).

**Expected before any emulator run** (contract and cited policy; commit first):
| Point | Expectation (SIG_MORE bit 0x4000 masked) |
|---|---|
| Boot idle | SP_STATUS 0x3003; SP_PC = symbol `wakeup` (0x018); DMA idle |
| Cycle 1 syncpoint, idle | 0x3283; MI SP pending. CPU writes 0x2008 -> 0x3083, SP pending clear |
| Cycle 2 syncpoint, idle | 0x3303 -> after 0x2008: 0x3103; SP_PC 0x018 |
| Memory | RDRAM out = the 32-byte upstream data banner (not reproduced here: no upstream bytes in tracked files; use an authored DMEM source region instead) + 32 zero bytes; IMEM 0x800..0x83F = authored bytes; DMEM 0x0E4 = 0; overlay table unchanged |
| Each swept offset | exactly two syncpoint edges, then HALT, BROKE, PC 0x018, SIG2 stays clear |
| Wrong overlay id (`0x10000000`) | no syncpoint, SIG0 clear, status 0x3003, SP_PC = symbol `assertion_failed` (0x27C), IMEM[0x280] = `0x00BA000D`; another flush re-halts at 0x27C. The success checker must report FAIL |
Regression pins only (label them): tick counts, digests, stall counts, refetch count, DMEM 0x0E0 and 0x058 exact values,
final SIG_MORE.

**Sweep**: offset N = 0..255 via a computed jump into a nop sled (1 instruction = 1 tick, `docs/spec/cpu-timing.md`): flush
A, delay N, write B, flush B. RSP idle race window is 6 ticks, MFC0 at 0x004 to BREAK at 0x014 (INF from `t64_rsp.c` ready
ticks), shorter than the 11-tick flush spacing. Meaningfulness: the observer must see offsets whose first B write lands
before, inside and after the window; and a single-flush control ROM must lose at least one B (halted, SIG_MORE set), the
race documented at `LD:src/rspq/rspq.c:981-996`. Also assert at least one bank-conflict stall in each bank. If coverage is
missed, fix the sweep range; never tune the core.
### D10. Hand-derived RSP-07 tests (new file `core/tests/test_rsp_dma_beat.c`, new ids) - reversible
Host queues DMA and clears HALT at tick 0; opportunities start at tick 1; setup is ticks 1-12.
- **A, two queued, skip/count.** RDRAM 0x1000+i = i (i 0..47). First: SP 0x1800, DRAM 0x1000, RD_LEN `0x0080100F` (2 rows of
  16, skip 8). Second: SP 0x0200, DRAM 0x1028, RD_LEN 7. IMEM from 0: `addiu $1,$1,1` repeated. Tick 12: retired 12, BUSY
  and FULL. Ticks 13-16: IMEM beats, 4 stalls; after 16 FULL clear. Ticks 17-28: setup 2, retired 24. Tick 29: DMEM beat and
  instruction both; retired 25, `$1`=25, PC 0x064, stalls 4, DMA idle. IMEM 0x800..0x81F = 00..0F,18..27; DMEM 0x200..0x207
  = 28..2F; guard bytes on both sides and RDRAM unchanged.
- **B, DMEM out vs store.** DMEM 0x300..0x30F = 40..4F; `lui $2,0xA1A2; ori $2,$2,0xA3A4`, 10 nops, `sw $2,0x300($0)` at PC
  0x30; SP 0x300, DRAM 0x2000, WR_LEN 0x0F. Ticks 13,14 stall; sw retires 15. RDRAM = old 40..4F; DMEM 0x300..0x303 = A1 A2
  A3 A4; stalls 2. **B'**: sw at PC 0x2C (tick 12, setup): RDRAM starts A1 A2 A3 A4.
- **C, active PC.** nops; 8 B to IMEM 0x030 (PC at tick 13): refused; at tick 40 cursor 0, retired 12, PC 0x030, bytes
  unchanged. **C'**: destination 0x038, words `0x24030007`,`0x0000000D`: stall at 13, retire 14, 15; addiu 16; BREAK 17:
  `$3`=7, PC 0x040.
- **D, delay slot.** nops 0x00..0x28, `beq $0,$0,0x80` at 0x2C, nop slot; 8 B to 0x080 (`0x24030009`, BREAK): tick 13 stall
  with delay state intact, 14 slot, 15 bubble, 16, 17: `$3`=9, PC 0x088, stalls 2.
- **E, bound.** 2048 B to IMEM 0x800, nops at 0: 13th instruction retires at tick 269; stalls 256.
- **F, full queue** (D6), **G, RSP-issued DMA plus busy-poll loop** (kernel shape): assert bytes, halt and non-wedge; no
  tick values. Legacy negative: `test_rsp_control.c:1733-1866` stays unchanged.
- **RSP-06 tests**: the D1 table, double BREAK/resume, D2, top-bit writes from both origins, legacy refusal.
## 2. Facts the planner must know

**Gap walk: boot, idle, internal commands** (OBS, static; nothing executed):
| IMEM | Event | Today | Owner |
|---|---|---|---|
| 0x000-0x010 | `li gp`, `mfc0` status, `andi`, `bne` | accepted | - |
| 0x014 | BREAK at first idle (rspq_start clears SIG7) | PC stays; every flush re-breaks | RSP-06 |
| 0x034-0x038, 0x254-0x268 | boot DMEM fetch: sync DMA-in, spin on status | works today (loop touches no DMEM) | - |
| 0x158 | `mtc0` status with `0x06......`/`0x08......` (jump delay slot) | refused forever | RSP-06 |
| 0x240 then 0x040 | async DMA-out, next `lw` | same-bank wedge | RSP-07 |
| 0x244 then 0x254+ | DMA into IMEM (DMA command; later every overlay load) | fetch conflicts: wedge | RSP-07 |
| 0x07C/0x280 | assert loop, BREAK in delay slot | PC 0x280, not 0x27C | RSP-06 |
| 0x170-0x1F4 | DP commands (not driven) | incremental END and pending START missing; idle on drain, upstream says busy until SyncFull | VID-08 |
- No further instruction-level refusal found on the boot, idle or internal-command path: every other word there (including
  `lpv $31`, `vmudl ... e7`, `vxor`, `jr`/`jal`/`bgez`, byte/half/word accesses, CP0 0-5) has an accepting decode path. INF
  until the tracer runs; UCODE-03 owns the full word scan.
- Outside RSP-06/07/VID-08 and not hit by this tracer: CPU SET_HALT of a running RSP refused (`rspq_close` path; guest must
  halt only an idle RSP); D3b; D2 if not adopted; wiki says DMA address and length registers read back advanced/0xFF8
  values, core returns the written latches. RUN: none of the three microcodes reads CP0 0-3, so no Phase 14/15 state is
  needed for it; rdpq does read DMA_BUSY (modelled). The libdragon CPU runtime is not covered.
- State for CORE-07: RSP-06/07 add **no** state member. Digests differ through behaviour and policy strings.

**Pins that move.** `scripts/check-rsp-no-hle.py` (test `repo.rsp-no-hle`, COST 48) pins body hashes of
`t64_rsp_issue_event`, `write_rsp_status`, `t64_rsp_validate_status_command`, `t64_sp_write_register`,
`t64_sp_rsp_dma_preflight`, `t64_sp_rsp_dma_commit`, and inventories static functions (list new helpers). Also
`docs/spec/profile-membership-sites.txt` (generated), `rsp-profile.md` (BREAK :60, DMA :99-130), `rsp-instructions.md:16`,
test inventory, appended manifest rows (then run `harness.rdp-oracle-authority`). Run the cheap checks before the long gate.
**Traps.** `t64_sp_rsp_dma_preflight` returns the same status for bank conflict, active PC and bad span; callers treat all
as "conflict". Split them under the predicate and keep legacy results (existing test calls it directly). Do not edit
`test_rsp_control.c` expectations.

**How guests are built** (OBS): one POSIX script per fixture (`scripts/build-composite-fixture.sh` is the template): pins
IPL3 asset/payload, Binutils source, tool receipt, packer source; `as -32 -mips3 -EB`; linker script at 0x80000400;
completion symbol must be a CPU `break`; `t64_rom_pack`; `--build`/`--qualify` against `fixtures/manifest.json`;
`add_custom_command` in `core/CMakeLists.txt` (~:400). Source commit precedes its manifest rows. For the tracer: `.incbin`
the fetched-and-built text/data (no upstream text in the repo), generate symbol offsets from `nm` into an include, rows
build-only (ROM embeds Unlicense microcode and IPL3), expected text from an authored `_oracle.py`.
**Order.** Registration copy (CORE-07/API-08) -> RSP-06 -> RSP-07 -> tracer run. UCODE-01/02 must precede the guest build.
Commit tracer expectations before the first run of pinned microcode on the core; this lens ran none. A run on the
behaviour-identical copy family is the honest RED (stops at 0x014).
## 3. Suggested plan slices (cluster budget: 4 plans plus a shared wave review)
1. **RSP-06** (needs family copy): cite and spec text; RED tests for D1-D3; implement behind predicate; refresh pins and run
   cheap checks.
2. **RSP-07** (after 1; same files): policy text with exclusions; RED tests A-G; implement; pins.
3. **Tracer authoring** (needs UCODE-01/02; parallel with 1-2): oracle and expected table; guest and controls; builder and
   CMake; commit expectations without running.
4. **Tracer run** (after 2, 3): observer test with coverage assertions; manifest rows; controls; refusal ledger written for
   Phases 14/15 (G8). A new defect is a new numbered plan.
Review: one scratch-clone review after 2 and one after 4 (may share with other clusters). Tests over 10 s declare COST.
## 4. Owner stops touched
None: no D2/D4/D5/D6/D7/D8, hardware, paid or oracle rebind. Unlicense is allowlisted. D2 unchanged. Disclosure: a shell
command that tried guessed raw URLs for n64-systemtest `op_break.rs` was denied by the permission classifier ("unsanctioned
communication"). Nothing was fetched and it was not retried by another route (this task scoped fetching to libdragon). Only
named libdragon text files at the pin (into scratch) and two wiki pages were read.
## 5. Unknowns and cheapest check
| Unknown | Check |
|---|---|
| BREAK PC for non-self delay-slot cases on hardware | Owner-allowed read of the one MIT `op_break.rs` at the pinned commit; else stays software policy |
| Wiki quotes passed through a fetch summariser | Planner or reviewer reads the two oldids once |
| Sweep range 0..255 covers the whole RSP cycle (INF) | Observer coverage assertion on the first run |
| Mixer or rdpq issue IMEM DMA that overlaps the waiting PC | UCODE-03 / Phase 14 ledger: log destination of every IMEM descriptor |
| Another closed-phase harness pins the edited RSP sources | `grep` of verifier closures in the preflight; then `ctest -R rsp` in a scratch copy |
| Hardware arbitration, resume quirk, set+clear | Physical measurement is an owner stop; stays labelled unqualified |
