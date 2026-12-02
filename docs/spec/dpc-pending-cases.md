# DPC pending START, incremental END and busy-until-SyncFull on the v1.3 family: cited rows, software policies and hand-derived cases

Status: expectations for VID-08, committed alone before any test file that checks them exists
(`core/tests/test_dpc_family.c` and `core/tests/test_state_v27_dpc.c`, plan 15-01). No number below is copied
from an emulator run; every register value and tick is derived by hand from the authored write sequence, the
authored command words and the rules below, with the arithmetic shown. The rows restate the sources; they are
not read from the core.

## Scope

The four provisional ids `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3` and its `-e4k`, `-e16k` and `-s32k` variants
(descriptor 14, machine model 22, state 27, container 3), provisional until the Phase 15 close. The rules are
selected by one capability predicate for the exact 14/22/27 tuple. Every earlier id keeps the Phase 4 transport
rules of `docs/spec/rdp.md` (section "RDP transport and profile identity") byte for byte: a START write sets
CURRENT at once and is refused while the RDP is busy, an END write after the words drain is refused, and BUSY
drops when the words drain (row R11). No profile text, policy string, state member, state version or container
changes.

## Sources

1. n64brew wiki, page "Reality Display Processor/Interface", **oldid 5765** (revision timestamp
   2026-01-08T19:44:28Z). Read once by the Phase 15 research through the wiki API into the ignored
   `build/research` directory and not fetched again by this plan; SHA-256 of the saved `page.wikitext`:
   `b401db1798f625f41f94c8af7ae381dad265dc04bb002d9e6fda4b854d251678` (checked again by this plan before citing).
   Secondary, community text; paraphrased here, no long quote. Paraphrase of the rules used:
   - A START write latches the address and sets START_PENDING (status bit 10); no transfer begins until END is
     written. A START written while one is pending replaces the pending value (the page calls this racy).
   - An END write with START_PENDING clear is an incremental transfer: the transfer continues from the last end to
     the new end, whether it is still running or already finished.
   - An END write with START_PENDING set starts the new transfer from START to END when no transfer runs (and
     START_PENDING clears); when a transfer runs it sets END_PENDING (status bit 9), later END writes update the
     pending end, and the pending transfer starts as soon as the running one finishes.
   - START equal to END is a well-formed zero-byte transfer that an incremental END can extend.
   - CURRENT points after the last command transferred; with START_PENDING or END_PENDING set, START and END read
     the pending values while CURRENT refers to the running (or last finished) transfer.
   - Status bit 5 (PIPE_BUSY) becomes 1 when a transfer starts and stays 1 until a SyncFull runs; bit 6 (CMD_BUSY)
     is described as 1 while a command is processed; the prose paragraph on the generic BUSY state says it stays
     on after any command until a SyncFull is processed. The page is self-inconsistent about which bit carries the
     until-SyncFull rule (research C-4).
   - A transfer must not be started, not even an incremental one, while a SyncFull runs; writing START alone is
     fine because it starts nothing.
2. The vendor register header, revision 1.21 archival mirror, recorded in the Phase 8 research
   (`.planning/milestones/v1.1-phases/08-audio-interface-and-raw-capture/08-RESEARCH.md`) as the second source for
   the RCP register map. This plan did not re-read it; no row depends on it alone.
3. Software policy where the page is silent or self-inconsistent: each such row says **software policy,
   unqualified against hardware** (no console was measured).

## Five-field mapping (research R-2) and END_PENDING

| Member (state 27, existing) | Family meaning |
| --- | --- |
| `dpc_start`, `dpc_start_valid` | the START latch; START reads `dpc_start`; START_PENDING (bit 10) is `dpc_start_valid` |
| `dpc_end` | the end the guest last wrote; END reads it (the pending end while a pending transfer waits) |
| `dpc_current` | the read pointer of the running (or last finished) transfer; CURRENT reads it |
| `dpc_active_end` | the end of the running transfer, the fetch bound (0: no transfer accepted since reset or the last refusal) |
| `dpc_pipe_open` | set when a transfer with at least one word is accepted, cleared when the fetched SyncFull completes |

END_PENDING (bit 9) is the existing `dpc_end_valid` member, which status bit 9 already reports on every id. On the
family it is set by an END write that arrives while a START is latched and a transfer runs, and cleared when that
pending transfer starts. It cannot be computed from the five fields alone (a START latched while a transfer runs
must read END_PENDING 0 until an END arrives, row R4), and no member is added: `dpc_end_valid` is already part of
the state 27 layout, digest and container. A transfer **runs** while `dpc_current < dpc_active_end`. No row below
needs a member outside the seven named here.

## Timing rule (restated from `docs/spec/rdp.md`)

DPC fetch, command effect, raster rows and SyncFull completion are separate scheduled events
(`dpc-fetch-effect-tmem-copy-row-event-1tick-v3`): each is one event one tick after the event or register write
that scheduled it. Per command: the fetch at tick t advances CURRENT by 8; the effect at t+1 schedules the next
fetch at t+2 when words remain; a FillRect effect schedules its first row at t+2 and the last row schedules the
next fetch one tick later; a SyncFull effect schedules its completion one tick later, and the completion sets MI
DP pending (`0x20`). "A write at tick T" means a register write made after the machine was advanced to T, so
after every event of tick T. The first fetch of a transfer started by a write at T is at T+1.

## Status bits on the family

| Bit | Value | Rule | Label |
| --- | --- | --- | --- |
| 7 CBUF_READY | `0x080` | always set (Phase 4 rule, unchanged) | existing transport behaviour |
| 3 GCLK | `0x008` | set while the RDP is busy and neither frozen nor flushed; busy is set by an END that starts or extends words and clears at the drain point when no command, row or SyncFull is in flight (Phase 4 rule, unchanged) | existing transport behaviour |
| 5 PIPE_BUSY | `0x020` | set while the pipe is open (and, as before, while a row renders) | cited (secondary), reconciled: software policy, unqualified against hardware |
| 6 CMD_BUSY | `0x040` | set while the pipe is open (and, as before, while a command is fetched or words remain) | cited (secondary), reconciled: software policy, unqualified against hardware |
| 8 DMA_BUSY | `0x100` | set while busy and CURRENT is below the running end | existing transport behaviour, read against the running end |
| 9 END_PENDING | `0x200` | `dpc_end_valid` as defined above | cited (secondary) |
| 10 START_PENDING | `0x400` | `dpc_start_valid` | cited (secondary) |

Reconciliation of C-4 (software policy, unqualified against hardware): bits 5 and 6 both stay set from the first
accepted transfer until the fetched SyncFull completes, and clear at that completion.

Finding A6 (pinned corpus, read locally, paraphrased, nothing reproduced): the queue kernel's RdpWaitIdle polls
the status bit its constants call busy, which is bit 6 (value `1<<6`), and its own comment says the RDP never
returns to idle until a SyncFull is processed; its RdpSetBuffer path first waits for bit 9 (END_VALID, the
pending-transfer bit) to clear, adds bit 6 to that wait while its SyncFull-ongoing flag is set and bit 8
(DMA_BUSY) when the new buffer equals the current START, then writes END (an incremental END), START, and END.
The rdpq triangle path and RdpAppendBuffer skip their END write while the SyncFull-ongoing flag is set. So a guest
or kernel that waits on bit 6 before a SyncFull hangs by design, and bit 6 must clear after the SyncFull
completes.

## Authored command list (RDRAM, written by the test before the first register write)

Colour image at `0x00200000`, 32 pixels wide, RGBA16 (2 bytes per pixel); the test zeroes `0x00200000` to
`0x002001FF` (32 x 8 x 2 = 512 bytes) first.

| Address | Name | Word | Field arithmetic |
| --- | --- | --- | --- |
| `0x00100000` | S0 SetColorImage | `0x3F10001F00200000` | opcode `0x3F` << 56; format 0 (bits 55..53); size 2 << 51 = `0x0010000000000000`; width - 1 = 31 = `0x1F` << 32; address `0x00200000` |
| `0x00100008` | S1 SetScissor | `0x2D00000000080020` | opcode `0x2D`; XH = YH = 0; XL = 32 << 2 = `0x080` << 12 = `0x80000`; YL = 8 << 2 = `0x020` |
| `0x00100010` | S2 SetOtherModes | `0x2F30000000000000` | opcode `0x2F`; cycle type 3 (fill) << 52 = `0x0030000000000000` |
| `0x00100018` | S3 SetFillColor | `0x37000000F801F801` | opcode `0x37`; colour `0xF801F801` (two RGBA5551 halves, red, alpha 1) |
| `0x00100020` | F0 FillRect, row 0 | `0x3600C00000000000` | opcode `0x36`; XL = 3 << 2 = `0x00C` << 44; YL = 0; XH = YH = 0: pixels x 0..3 of row 0 |
| `0x00100028` | F1 SyncFull | `0x2900000000000000` | opcode `0x29` |
| `0x00100100` | H0 SetFillColor | `0x3700000007C107C1` | colour `0x07C107C1` (green, alpha 1) |
| `0x00100108` | H1 FillRect, row 1 | `0x3600C00400000004` | XL = `0x00C` << 44; YL = 1 << 2 = `0x004` << 32; XH = 0; YH = `0x004`: pixels x 0..3 of row 1 |
| `0x00100110` | H2 SyncFull | `0x2900000000000000` | opcode `0x29` |

List S is `0x00100000..0x00100020` (four commands, 32 bytes), S plus F is `..0x00100030`, list H is
`0x00100100..0x00100118`. Fill pixels: x even takes the high half of the fill colour, x odd the low half; both
halves are equal here. Row 0 x 0..3 is the bytes `0x00200000..0x00200007` = `F8 01 F8 01 F8 01 F8 01`; row 1 starts
at `0x00200000 + 1 * 32 * 2 = 0x00200040`, so H1 writes `0x00200040..0x00200047` = `07 C1 07 C1 07 C1 07 C1`.

Common setup of every row: a fresh machine of the id, admitted with the open IPL3 asset, the CPU in a spin loop at
RAM `0x1000`, advanced to tick 1000 with START = END = CURRENT = 0, STATUS `0x080`, MI DP pending clear and no RDP
event queued. Status sums below use the bit values of the table above.

## Rows

### R1 START alone on an idle RDP (cited (secondary))

At 1000 write START = `0x00100000`: accepted. START `0x00100000`, END `0x00000000`, CURRENT `0x00000000` (no
transfer), STATUS `0x080 + 0x400 = 0x480`, no RDP event queued. At 1010: the same values, no command fetched
(command count 0).

### R2 START written twice (cited (secondary): the second value wins)

Continuing R1, at 1010 write START = `0x00100100`: START `0x00100100`, STATUS `0x480`. At 1010 write START =
`0x00100000`: START `0x00100000`, CURRENT `0x00000000`, STATUS `0x480`.

### R3 START then END on an idle RDP (cited (secondary))

Continuing R2, at 1010 write END = `0x00100020`: START_PENDING set and no transfer runs, so the transfer
`0x00100000..0x00100020` starts: CURRENT `0x00100000`, END `0x00100020`, START `0x00100000`, STATUS
`0x080 + 0x008 + 0x020 + 0x040 + 0x100 = 0x1E8`. Fetches of S0..S3 at 1011, 1013, 1015, 1017 (CURRENT after each:
`0x00100008`, `0x00100010`, `0x00100018`, `0x00100020`); effects at 1012, 1014, 1016, 1018. At 1017 CURRENT equals
the running end (drained), busy still set by S3 in flight: STATUS `0x080 + 0x008 + 0x020 + 0x040 = 0x0E8`. At 1018
busy clears and the pipe stays open: STATUS `0x080 + 0x020 + 0x040 = 0x0E0`; command count 4.

### R4 START then END while a transfer runs; the pending transfer starts at drain (cited (secondary); the drain tick is software policy, unqualified against hardware)

At 1000 write START = `0x00100000`, END = `0x00100020`: S starts, CURRENT `0x00100000`, STATUS `0x1E8`. Fetch S0 at
1001 (CURRENT `0x00100008`), effect 1002.

- At 1002 write START = `0x00100100`: accepted while running. START `0x00100100`, END `0x00100020`, CURRENT
  `0x00100008`, STATUS `0x1E8 + 0x400 = 0x5E8` (START_PENDING 1, END_PENDING 0: no END written yet).
- Fetch S1 at 1003 (`0x00100010`), effect 1004. At 1004 write END = `0x00100118`: START is latched and a transfer
  runs, so END_PENDING is set and nothing starts. END `0x00100118`, START `0x00100100`, CURRENT `0x00100010`, STATUS
  `0x5E8 + 0x200 = 0x7E8`.
- Fetch S2 at 1005, effect 1006. Fetch S3 at 1007: CURRENT reaches the running end `0x00100020`, the running
  transfer is finished, and the pending one starts in the same event (software policy: the fetch that transfers the
  last word is the drain point). CURRENT `0x00100100`, running end `0x00100118`, START `0x00100100`, END
  `0x00100118`, START_PENDING 0, END_PENDING 0, STATUS `0x1E8`.
- Effect of S3 at 1008 (CURRENT `0x00100100` is below the running end, so the next fetch is 1009). Fetch H0 1009
  (`0x00100108`), effect 1010; fetch H1 1011 (`0x00100110`), effect 1012; row 1 at 1013 (the last row; the next
  fetch is 1014); fetch H2 1014 (CURRENT `0x00100118`, drained, nothing pending); effect 1015: STATUS `0x0E8`, MI DP
  clear; completion 1016: MI DP set, pipe closed, busy clear, STATUS `0x080`.
- Final: START `0x00100100`, END `0x00100118`, CURRENT `0x00100118`; command count 4 + 3 = 7, fill count 1,
  SyncFull count 1; row 1 x 0..3 = `07 C1` four times at `0x00200040`; row 0 bytes `0x00200000..0x00200007` and
  row 1 x 4 (`0x00200048..0x00200049`) stay 0.

### R4b START while a transfer runs, END only after drain (cited (secondary))

As R4 up to the START write at 1002; no END before drain. Fetch S3 at 1007: CURRENT `0x00100020` reaches the
running end with END_PENDING 0, so nothing starts; busy still set by S3 in flight: STATUS
`0x080 + 0x008 + 0x020 + 0x040 + 0x400 = 0x4E8`. Effect at 1008: busy clears, STATUS `0x4E0`; START `0x00100100`,
END `0x00100020`, CURRENT `0x00100020`. At 1010: STATUS `0x4E0`, no RDP event queued. At 1010 write END =
`0x00100118`: START latched and no transfer runs, so H starts: CURRENT `0x00100100`, STATUS `0x1E8`. Fetches H0
1011, H1 1013, effects 1012, 1014, row 1 at 1015, fetch H2 1016, effect 1017 (STATUS `0x0E8`), completion 1018:
MI DP set, STATUS `0x080`; row 1 x 0..3 = `07 C1`.

### R5 END after drain with no START pending (incremental, from the last end) (cited (secondary))

At 1000 write START = `0x00100000`, END = `0x00100020` (S); as R3 shifted by -10 ticks, S drains at 1007 and at
1008 STATUS is `0x0E0`, CURRENT `0x00100020`. At 1010 write END = `0x00100030`: START_PENDING is 0, so the finished
transfer continues from the last end: CURRENT stays `0x00100020`, END `0x00100030`, START `0x00100000`, STATUS
`0x1E8`. Fetch F0 1011 (`0x00100028`), effect 1012, row 0 at 1013, fetch F1 1014 (`0x00100030`, drained), effect
1015 (STATUS `0x0E8`, MI DP clear), completion 1016 (MI DP set, STATUS `0x080`). Command count 6, fill count 1,
SyncFull count 1; row 0 x 0..3 = `F8 01` four times at `0x00200000`; row 0 x 4 stays 0.

### R6 START equal to END, then END plus 8n (cited (secondary); the closed pipe of the zero-byte transfer is software policy, unqualified against hardware)

At 1000 write START = `0x00100000`, END = `0x00100000`: a zero-byte transfer is accepted and starts: CURRENT
`0x00100000`, START `0x00100000`, END `0x00100000`; no word to fetch, so the pipe stays closed, busy stays clear and
no event is queued: STATUS `0x080`. At 1002 write END = `0x00100000 + 8 * 4 = 0x00100020`: incremental from
`0x00100000`: CURRENT `0x00100000`, STATUS `0x1E8`; fetches S0..S3 at 1003, 1005, 1007, 1009 (drained at 1009),
effect of S3 at 1010: STATUS `0x0E0`. At 1012 write END = `0x00100030`: fetch F0 1013, effect 1014, row 0 at 1015,
fetch F1 1016, effect 1017, completion 1018: MI DP set, STATUS `0x080`, CURRENT `0x00100030`; row 0 x 0..3 = `F8 01`.

### R7 BUSY and PIPE_BUSY held until the SyncFull completes (software policy, unqualified against hardware: the reconciliation of C-4 with finding A6)

At 1000 write START = `0x00100000`, END = `0x00100020` (S, no SyncFull). At 1008 (drained, nothing in flight):
STATUS `0x0E0`: bits 5 and 6 set, bits 3 and 8 clear. At 1050: STATUS `0x0E0`, no RDP event queued, MI DP clear.
At 1050 write END = `0x00100030` (incremental): fetch F0 1051, effect 1052, row 0 at 1053, fetch F1 1054, effect
1055: STATUS `0x080 + 0x008 + 0x020 + 0x040 = 0x0E8`, MI DP clear; completion 1056: bits 5 and 6 clear, STATUS
`0x080`, MI DP set.

### R8 Refused writes kept on the family (registers unchanged)

Every refused write returns the device refusal, changes no register, queues no event and leaves the machine digest
unchanged. From the common setup:

| Step | Write | Result | Label |
| --- | --- | --- | --- |
| a | END = `0x00100000` | refused: no START latched and no transfer accepted since reset (running end 0), nothing to continue | software policy, unqualified against hardware |
| b | START = `0x00100004` | refused: not 8-byte aligned | existing transport behaviour |
| c | START = `0x00400000` | refused: not below the 4 MiB RDRAM size | existing transport behaviour |
| d | START = `0x00100000` | accepted: START `0x00100000`, END 0, CURRENT 0, STATUS `0x480` | cited (secondary), row R1 |
| e | END = `0x000FFFF8` | refused: below the latched START | software policy, unqualified against hardware |
| f | END = `0x0010001C` | refused: not 8-byte aligned | existing transport behaviour |
| g | END = `0x00400008` | refused: above the RDRAM size | existing transport behaviour |
| h | END = `0x00100020` | accepted: S runs as R3 from 1000; at 1008 START `0x00100000`, END `0x00100020`, CURRENT `0x00100020`, STATUS `0x0E0` | row R3 |
| i | at 1008, END = `0x00100018` | refused: below the last end `0x00100020` (an incremental END never shrinks a transfer) | software policy, unqualified against hardware |
| j | at 1008, a write to DP CLOCK (`0x04100010`) | refused: the counters are read-only | existing transport behaviour |

After a to c and e to g: START, END, CURRENT and STATUS keep the values listed before the step (0, 0, 0, `0x080`
before d; `0x00100000`, 0, 0, `0x480` after d). After i and j: the values of step h.

### R9 START written on the same tick as a drain (software policy, unqualified against hardware; decided here before any test)

Writes and RDP events of one tick follow the scheduler order; a write made after the advance to tick T follows
every event of T. At 1000 write START = `0x00100000`, END = `0x00100020`. At 1007, after the fetch of S3 drained the
transfer (S3 still in flight), write START = `0x00100100`: no transfer runs, so it only latches: START `0x00100100`,
END `0x00100020`, CURRENT `0x00100020`, STATUS `0x080 + 0x008 + 0x020 + 0x040 + 0x400 = 0x4E8`. At 1007 write END =
`0x00100118`: START latched and no transfer runs, so H starts at once: CURRENT `0x00100100`, END `0x00100118`, STATUS
`0x1E8`. The effect of S3 at 1008 schedules the fetch of H0 at 1009; from there the ticks equal R4: completion at
1016, STATUS `0x080`, row 1 x 0..3 = `07 C1`.

### R10 Export and import at in-flight cuts, and the doctored field (derived from `docs/spec/state-container.md`)

One run on `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k`, writes: 1000 START = `0x00100000`, END = `0x00100020`;
1002 START = `0x00100100`; 1004 END = `0x00100110`; 1020 END = `0x00100118`; the run ends at 1030. Timeline: S
fetched at 1001, 1003, 1005, 1007; at 1007 the pending transfer starts (CURRENT `0x00100100`, running end
`0x00100110`); effect of S3 1008; fetch H0 1009, effect 1010; fetch H1 1011 (CURRENT `0x00100110` = running end,
nothing pending), effect 1012; row 1 at 1013 (the last row, no word left: busy clears, pipe open); at 1020 the
incremental END: fetch H2 1021, effect 1022, completion 1023 (MI DP set, STATUS `0x080`).

Cut classes, evaluated at tick T after every event of T and every write of T:

| Class | Condition | Holds | First tick (the cut) | Registers at the cut |
| --- | --- | --- | --- | --- |
| (i) | a START latched while a transfer runs (START_PENDING and CURRENT below the running end) | 1002..1006 | 1002 | START `0x00100100`, END `0x00100020`, CURRENT `0x00100008`, STATUS `0x5E8` |
| (ii) | a drained-but-open pipe: pipe open, CURRENT equal to the running end, no command, row or SyncFull in flight, no RDP event queued | 1013..1019 | 1013 | START `0x00100100`, END `0x00100110`, CURRENT `0x00100110`, STATUS `0x0E0` |
| (iii) | a non-zero running END latch below which words remain (running end not 0 and CURRENT below it) | 1000..1010 and 1020 | 1000 | START `0x00100000`, END `0x00100020`, CURRENT `0x00100000`, STATUS `0x1E8` |

At each cut the machine is exported with `t64_machine_state_export` and imported into a fresh admitted machine of
the same id with `t64_machine_state_import`; the import is accepted, the digests are equal at the cut, both
machines replay the remaining writes, and digests and DPC register reads (START, END, CURRENT, STATUS) are equal
at every tick to 1030. A cut that does not hold its class fails the test. End of run: STATUS `0x080`, MI DP set,
row 1 x 0..3 = `07 C1`.

Doctored field (one DPC field of the blob exported at the class (i) cut, the integrity fields re-signed from the
container definition): (a) CURRENT moved from `0x00100008` to `0x00100028`, past the running end `0x00100020`:
refused under the state 27 rule that the transfer cursor never passes a latched running END; (b) START moved from
`0x00100100` to `0x00100108`: accepted, and the digest differs from the source. The pass rule for each variant is a
refusal or a different digest.

### R11 Legacy unchanged (existing transport behaviour, Phase 4)

On `ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k` and `ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-filter-v9-ai-v1`: at
1000 write START = `0x00100000`: accepted and CURRENT `0x00100000` at once. Write END = `0x00100020`: accepted, S
runs (fetches 1001 to 1007, last effect 1008). At 1002 write START = `0x00100100`: refused while busy, START still
`0x00100000`, digest unchanged. At 1008: STATUS `0x080` (BUSY clear at drain: bits 3, 5, 6 and 8 clear), CURRENT
`0x00100020`. At 1008 write END = `0x00100030`: refused (END after drain with no START), digest unchanged.

## Labels and limits

Cited rows are secondary text at oldid 5765, paraphrased; software-policy rows are unqualified against hardware;
nothing here is a hardware claim. The family behaviour is exercised by unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest, only in later plans (15-04 and 15-09); this document makes no claim about libdragon software, games, accuracy or hardware compatibility.
