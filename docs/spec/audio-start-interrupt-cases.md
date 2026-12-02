# AI start interrupt on the v1.3 family: cited rows, software policies and hand-derived cases

Status: expectations for AUD-05, committed before the first run of the test file that checks them
(`core/tests/test_ai_start_interrupt.c`, plan 14-01). No number below is copied from an emulator run; every
tick is derived by hand from the authored register write sequence and the timing rule of
`docs/spec/audio-interface.md`, with the arithmetic shown.

## Scope

The four provisional ids `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3` and its `-e4k`, `-e16k` and `-s32k` variants
(descriptor 14, machine model 22, state 27, container 3), provisional until the Phase 15 close. The rule is selected
by one capability predicate for the exact 14/22/27 tuple. Every earlier id, `ai-v1` and `si-v2` included, keeps the
Phase 8 rule of `docs/spec/audio-interface.md` (MI AI pending is set only when completion moves the queue from two
descriptors to one). No profile text, policy string, state member or state version changes.

## Sources

1. n64brew wiki, page "Audio Interface", revision 5924 (parent revision 5700, revision timestamp
   2026-07-19T08:15:06Z). Read once on 2026-12-01 through the wiki API by the Phase 14 research into the ignored
   `build/research` directory; not fetched again by this plan. SHA-256 of the saved API JSON:
   `a7d08ff06c1c470b60c9fb30440cf61fc17f94c33ab3389daf242abb28433d82`; SHA-256 of the extracted wiki source:
   `9f541d80d2528fe8ea8e01590726db067106a71fb0b6c8d10846441118503385`. The single short quote: "the AI IRQ is
   triggered when a DMA transfer starts, not when it ends" (the source puts emphasis markup around "starts").
   Paraphrase of the AI_STATUS section: a write to the status register acknowledges the AI interrupt. The page gives
   the reason (the CPU should queue the next buffer while one plays) and says nothing separate about a start from
   idle. This is a secondary, community source.
2. The vendor RCP register header, revision 1.21 archival mirror, recorded in the Phase 8 research
   (`.planning/milestones/v1.1-phases/08-audio-interface-and-raw-capture/08-RESEARCH.md`, the AI_STATUS row and the
   source list): a full 1 to 0 transition of the status sets the interrupt. That transition is the moment the queued
   descriptor starts, so the two sources agree on promotion. The header does not address a start from idle.

## Rule table

| Row | Rule | Label |
| --- | --- | --- |
| R1 | When an AI DMA descriptor becomes active (any start), MI AI pending bit `0x04` is set in the same step. | cited (secondary) |
| R2 | A length write that starts a descriptor on an enabled, idle AI sets MI AI pending in that bus write. | cited (secondary), interpretation for the idle case |
| R3 | When the active descriptor completes with a second descriptor queued, the queued one becomes active and MI AI pending is set at that sample event (the existing Phase 8 raise, kept). | cited (secondary) and the vendor header revision 1.21 |
| R4 | Every earlier id keeps the Phase 8 rule: set only when completion moves the queue from two descriptors to one, never at a start from idle or at a CONTROL enable. | cited rule of Phase 8, unchanged |

## Software policies (E1 to E4)

Each of these is **software policy, unqualified against hardware**: the cited text is silent and no console was
measured.

- **E1.** A length write while AI_CONTROL is 0 queues the descriptor without a raise (nothing starts). The raise
  happens at the AI_CONTROL write of 1 that activates the queued descriptor, in that bus write.
- **E2.** A length write whose effective length (`value & 0x0003fff8`) is zero is an accepted no-op: no raise, no
  descriptor, the staged address is preserved. Values `0`, `7` (low three bits ignored) and `0x00040000` (above the
  18-bit field) all have effective length zero.
- **E3.** At a start from idle no AI sample event is pending, so a start and a sample event cannot coincide. At
  promotion, the existing tick and sequence ordering rule of `docs/spec/audio-interface.md` applies (the raise is
  part of the sample event that completes the active descriptor).
- **E4.** An AI_STATUS write clears only MI AI pending bit `0x04`; every other MI source is preserved (the Phase 8
  rule, unchanged).

No raise happens when a second descriptor is only queued behind an active one, when a refused write changes
nothing, when a single descriptor completes into idle, or when a paused descriptor resumes (AI_CONTROL 0 then 1
while a descriptor is active: the descriptor was already active, nothing starts).

## Timing rule restated (from `docs/spec/audio-interface.md`)

Guest ticks run at 62,500,000 per second; the NTSC sample clock is 48,681,812 Hz and the descriptor rate is
`48,681,812 / (DACRATE + 1)`. Each sample boundary is scheduled with an exact integer remainder and ceiling
division. Writing `N = 62,500,000 * (DACRATE + 1)` and `S = 48,681,812`, from remainder `r` the next delay is
`d = ceil((N - r) / S)` and the new remainder is `d * S + r - N`. A descriptor that starts with a fresh interval
starts from `r = 0`; the remainder carries across descriptors while DACRATE is unchanged. The first descriptor after
machine creation starts a fresh interval (no earlier descriptor latched a DACRATE).

The cases use `DACRATE = 131`, `BITRATE = 1`. Rate pair check: `DACRATE + 1 = 132 >= 66 * (BITRATE + 1) = 132`, valid.
`N = 62,500,000 * 132 = 8,250,000,000`.

| k | r before | N - r | d = ceil((N - r) / S) | d * S | r after | offset of sample k from the start |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | 0 | 8,250,000,000 | 170 (169 * S = 8,227,226,228 is below) | 8,275,908,040 | 25,908,040 | 170 |
| 2 | 25,908,040 | 8,224,091,960 | 169 (168 * S = 8,178,544,416 is below) | 8,227,226,228 | 3,134,268 | 339 |
| 3 | 3,134,268 | 8,246,865,732 | 170 | 8,275,908,040 | 29,042,308 | 509 |
| 4 | 29,042,308 | 8,220,957,692 | 169 | 8,227,226,228 | 6,268,536 | 678 |
| 5 | 6,268,536 | 8,243,731,464 | 170 | 8,275,908,040 | 32,176,576 | 848 |
| 6 | 32,176,576 | 8,217,823,424 | 169 | 8,227,226,228 | 9,402,804 | 1017 |
| 7 | 9,402,804 | 8,240,597,196 | 170 | 8,275,908,040 | 35,310,844 | 1187 |
| 8 | 35,310,844 | 8,214,689,156 | 169 | 8,227,226,228 | 12,537,072 | 1356 |

(S = 48,681,812; 170 * S = 8,275,908,040; 169 * S = 8,227,226,228.) Each frame is four bytes, so a 16-byte
descriptor has four sample events and an 8-byte descriptor two.

## Common setup (every case)

Fresh machine for the named id, admitted with the compat IPL3 asset; the CPU runs a two-word spin loop at RAM
`0x1000` (`j 0x80001000`, `nop`) so it touches no AI register. The host advances the guest to tick **1000** (guest
tick bound) and asserts the advance stopped at 1000 with MI pending 0 (setup precondition, not an expectation).
Register writes are host bus writes at the current guest tick; reads of MI pending use the machine state and the
MI_INTR register (`0x04300008`). Unless a case says otherwise: AI_DACRATE := 131, AI_BITRATE := 1 at tick 1000. The
family cases use `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k`. Sample ticks are `start tick + offset` from the
table above. Buffers: A at RDRAM `0x100`, B at `0x110`.

## Cases

### idle-start (R1, R2, E3)

At tick 1000: AI_CONTROL := 1 (no descriptor exists, nothing starts); AI_DRAM_ADDR := `0x100`.
Before the length write: MI AI pending clear, no AI sample event pending (E3).
AI_LEN := 16 at tick 1000. Expected after that write, with the guest tick still 1000:
- MI AI pending bit `0x04` set (R2); MI_INTR reads with bit `0x04` set; the observed tick equals the write tick, 1000;
- AI_STATUS reads `0x40000000` (busy, one descriptor, not full); AI_LEN reads 16;
- the first sample event is at 1000 + 170 = **1170**.
Advance to 1170: one frame consumed (AI_LEN reads 12). The same raise check (MI AI pending set by the length write
at tick 1000, first sample at 1170) is repeated on `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3`, `-si-v3-e4k` and
`-si-v3-e16k`.

### enable-after-queue (E1, R1)

At tick 1000, AI_CONTROL stays 0 (reset value): AI_DRAM_ADDR := `0x100`, AI_LEN := 16. Expected: write accepted,
MI AI pending clear, no AI sample event pending. Advance to 1100: MI AI pending still clear.
AI_CONTROL := 1 at tick 1100. Expected after that write: MI AI pending set at tick 1100; first sample event at
1100 + 170 = **1270**.

### queued-behind-active (R1, R2, R3)

AI_CONTROL := 1; at tick 1000 AI_DRAM_ADDR := `0x100`, AI_LEN := 16 (descriptor A, four frames): MI AI pending set
(R2). AI_STATUS := 0 (acknowledge): pending clear. AI_DRAM_ADDR := `0x110`, AI_LEN := 16 (descriptor B, queued):
expected MI AI pending still clear (queued only), AI_STATUS reads `0xc0000000` (busy and full).
Samples of A at 1170, 1339, 1509: pending clear after each. Sample 4 of A at 1000 + 678 = **1678** completes A and
promotes B (R3): pending set at tick 1678, AI_STATUS reads `0x40000000`. DACRATE is unchanged, so the remainder
carries and B's first sample is sample 5 of the cadence: 1000 + 848 = **1848**.
Then AI_STATUS := 0 at 1678 and B's frames at 1848, 2017, 2187 and **2356** (1000 + 1356): B completes into idle at
2356 with pending still clear and AI_STATUS reading 0.

### refused-write (no raise, nothing changes)

Each refusal is checked with a snapshot of the AI state, the MI pending word and the event queue taken before the
write; after the write all three are unchanged and the status is refused.
- Machine 1, rates not set (BITRATE keeps its reset value 0, not a valid pair): AI_CONTROL := 1,
  AI_DRAM_ADDR := `0x100`, AI_LEN := 16 is refused (a submission requires a valid pair); the address stays staged.
- Machine 2, rates set, AI_CONTROL := 1:
  - AI_LEN := 16 with no staged address: refused.
  - AI_DRAM_ADDR := `0x3ffff8`, AI_LEN := 16: `0x3ffff8 + 16 = 0x400008 > 0x400000` (4 MiB RDRAM), not wholly
    within RDRAM: refused; the address stays staged.
  - E2: AI_LEN := 0, then 7, then `0x00040000`: each accepted, effective length zero, no change, no raise, the
    address `0x3ffff8` stays staged.
  - Queue full: AI_DRAM_ADDR := `0x100`, AI_LEN := 8 (start, pending set, R2), AI_STATUS := 0 (clear),
    AI_DRAM_ADDR := `0x110`, AI_LEN := 8 (queued, pending clear), AI_DRAM_ADDR := `0x120`, AI_LEN := 8: refused as
    queue full; AI state, MI pending (clear) and events unchanged; `0x120` stays staged.

Note: the plan text named a "misaligned" length as a refusal; under `docs/spec/audio-interface.md` the low three bits
of AI_LEN are ignored, so a misaligned value is masked, not refused. The specification wins: value 7 appears above
as an E2 no-op, and the refusals are the ones the specification lists (no staged address, outside RDRAM, invalid
rate pair, queue full).

### completion-to-idle (no raise at a single completion)

AI_CONTROL := 1; at tick 1000 AI_DRAM_ADDR := `0x100`, AI_LEN := 8 (two frames): pending set (R2). AI_STATUS := 0:
pending clear. Sample 1 at **1170**: pending clear. Sample 2 at 1000 + 339 = **1339** completes the only descriptor
into idle: pending stays clear (as the acknowledge left it), AI_STATUS reads 0, no AI sample event pending.

### pause-resume (no raise at a resume)

AI_CONTROL := 1; at tick 1000 AI_DRAM_ADDR := `0x100`, AI_LEN := 16: pending set; AI_STATUS := 0: clear. Advance to
sample 1 at **1170** (AI_LEN reads 12). Advance to 1200; AI_CONTROL := 0: the descriptor pauses with
1339 - 1200 = 139 enabled ticks remaining, no sample event pending, pending clear. Advance to 1250; AI_CONTROL := 1:
the paused descriptor resumes (nothing starts), pending stays clear, the next sample event is at 1250 + 139 =
**1389**. Advance to 1389: the second frame is consumed (AI_LEN reads 8), pending still clear.

### ack-keeps-others (E4)

At tick 1000 the DP source (MI bit `0x20`) is set pending, giving MI pending `0x20`. AI_CONTROL := 1,
AI_DRAM_ADDR := `0x100`, AI_LEN := 16: MI pending reads `0x24` (R2). AI_STATUS := 0: MI pending reads `0x20` and
MI_INTR reads `0x20`. A second AI_STATUS write leaves `0x20`.

### legacy-unchanged (R4)

Run on `ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-filter-v9-ai-v1` and on `ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k`,
each with the common setup:
- AI_CONTROL := 1; at tick 1000 AI_DRAM_ADDR := `0x100`, AI_LEN := 16: pending **clear** (no raise at an idle start);
  AI_DRAM_ADDR := `0x110`, AI_LEN := 16: pending clear. Samples at 1170, 1339, 1509: clear. Sample 4 at **1678**
  completes A with B queued (two to one): pending set (the Phase 8 falling edge). B's first sample at **1848**.
- A second machine: AI_CONTROL stays 0, AI_DRAM_ADDR := `0x100`, AI_LEN := 16 at tick 1000 (queued); advance to 1100;
  AI_CONTROL := 1: pending stays clear (no raise at the enable), first sample at **1270**.

## Limits

The family behavior is software policy where the cited text is silent and is unqualified against hardware. No
console was measured; nothing here is a claim about hardware behavior, libdragon software, games, audio quality,
accuracy or hardware compatibility.
