# rdpq overlay to the RDP: protocol contract, literal stream and expectations (VID-09)

Status: authored in Phase 15 plan 03 (2026-12-02), before any guest, builder, ROM or emulator run of the
rdpq overlay existed. Claim wording, exactly:

unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest

Nothing is claimed about libdragon software, games, rendering quality, accuracy or hardware
compatibility. Evidence tier: authored-scope software interface. The stream is compared with authored
literals and the pixels with hand-derived values.

The expectations are:
- the independent checker `fixtures/qrdpq/qrdpq_checker.py` (Python standard library only), with its
  authored input `fixtures/qrdpq/qrdpq_layout.inc`, committed first (the "rdpq checker commit");
- the two literal files it emits, `fixtures/qrdpq/qrdpq.stream.json` and
  `fixtures/qrdpq/qrdpq.expected.json`, committed with this document second (the "rdpq expectations
  commit").

Both hashes are recorded in `docs/evidence/phase13-bases.txt`, so their order against the guest, the
builder and the first run can be proven from history. No number in this document, the checker or the
literal files comes from an emulator run, upstream bytes, a digest or a core helper.

## Label vocabulary

| Label | Meaning |
|-------|---------|
| literal | a stream word of a passthrough handler, equal to the queued word |
| derived | a stream word of a rewriting handler, with its arithmetic written below |
| hand-derived | an expected row written out as arithmetic in this document |
| checker | an expected row computed by the checker from the layout include (the pixel rows between the anchor rows) |
| authored | a CPU-side value the pinned corpus does not fix, chosen here (open item O-7) |
| cited rule | a committed specification row (`docs/spec/dpc-pending-cases.md`, `docs/spec/rdp-family-image-cases.md`, `docs/spec/rdp.md`) |
| software policy | an authored emulator rule, not independently cited |
| regression pin | a value recorded from a run; never an expectation and never a pass criterion |

## Sources

- **Corpus.** The rdpq overlay source and its includes, and the queue kernel include, read locally in the
  ignored corpus directory (pin `98154dafd5ac50e74ee09a5de1035d24a53f54f0`). This document restates the
  protocol in its own words and numbers and reproduces nothing. No CPU-side file of the upstream project is
  fetched, read or cited.
- **Pinned offsets.** From nm of the pinned build (names and values only); the builder cross-checks them and
  fails on any difference.
  - Queue kernel: wakeup IMEM 0x018; overlay table DMEM 0x008; id map 0x048; cached other modes 0x0B8;
    scissor cache 0x0C0; the two RDP buffer slots 0x0C8; RDP current 0x0D0; sentinel 0x0D4; fill-colour
    cache 0x0D8; target bitdepth byte 0x0DC; SyncFull-ongoing byte 0x0DD; queue pointer 0x0E0; current
    overlay 0x0E4.
  - rdpq overlay data: header DMEM 0x200; command table 0x210; saved state from 0x2C0 (the SyncFull word
    pair 0x2C0, syncpoint id 0x2C8, state address 0x2D0, syncpoint address 0x2D4, address lookup table
    0x2D8); staging pointer 0x3F0; data end 0x448; staging buffer 0x450 (0xB0 bytes, not loaded).
  - rdpq overlay text: IMEM 0x288 to 0xEB8.
- **Segment sizes.** As pinned by `repo.ucode-qualify`:
  - kernel text 648 bytes and data 512 bytes;
  - rdpq text 3768 bytes and data 1096 bytes (each starts with the kernel segment);
  - so the overlay text is 3768 - 648 = 3120 bytes and the overlay data 1096 - 512 = 584 bytes.
- **Committed specification rows.**
  - `docs/spec/dpc-pending-cases.md` (rules R1 to R9 of plan 15-01, the family status values);
  - `docs/spec/rdp-family-image-cases.md` (the detached colour image, the NoOp and one DP interrupt per
    SyncFull, plan 15-02);
  - `docs/spec/rdp.md` (the command fields, the triangle rules and the family sections);
  - `docs/spec/rsp-queue-tracer.md` (the Phase 13 kernel boot, flush and syncpoint protocol).

## Protocol contract

### Overlay registration (written by the guest into its RDRAM copies)

- **Overlay table entry** for overlay index 1, at state image offset 0x004 (DMEM 0x00C):
  `(36 << 24) | address of the overlay data copy`.
  - The kernel loads `((36 << 4) | 15) + 1 = 592` data bytes to DMEM 0x200. That is the 584 data bytes
    plus 8 bytes past them.
  - The guest copies the 584 bytes into a zero-filled 592-byte region, so the 8 extra bytes are zero.
  - They land at DMEM 0x448..0x44F, below the staging buffer at 0x450.
- **Id map.** The kernel takes the overlay of a queued command from the top nibble of its id through the
  id map. The rdpq ids 0xC0 to 0xFF use nibbles 0xC to 0xF, so the bytes at DMEM 0x054..0x057 are each 1:
  the word `0x01010101` at state image offset 0x04C.
- **Overlay header patch** (the first 16 bytes of the data copy):
  - +4: the saved-state scratch address. It is used only when another overlay loads, which never happens.
  - +8: the RDRAM address of the text copy.
  - +12: the text length minus one, 3119 = `0x0C2F`.
  - +14: the command base. The kernel indexes the command table in bytes, so command 0xC0 is byte index
    `0xC0 * 2 = 0x180`, and `0x180 - 0x180 = 0` selects the first table row.
  - The header word 3 is therefore `0x0C2F0180`.
  - +0 (state start 0x2C0) and +2 (state size minus one, 303) are already in the data.
- **Saved-state patch:** data copy offset 0x0D0 (DMEM 0x2D0) holds the RDRAM address that receives the
  SyncFull state, and offset 0x0D4 (DMEM 0x2D4) holds the RDRAM address of the syncpoint words.
- The kernel's own overlay path loads the data and then the 3120-byte text to IMEM 0x288 at the first rdpq
  command. The guest never copies overlay text into IMEM.

### Handlers (queued command to staged RDP words)

A queued rdpq command is 8 bytes; the filled triangle is 32 bytes. Word 0 carries the command id in its
top byte, and the RDP opcode field is the id's low six bits.

| Kind | Ids in this run | What reaches the staging buffer |
|------|-----------------|---------------------------------|
| passthrough | 0xC0, 0xE6, 0xE7, 0xE8, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xF0, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFB, 0xFC | the queued word, unchanged |
| SyncFull | 0xE9 | the queued word, unchanged (handling below) |
| SetOtherModes | 0xEF | caches the modes with the top byte zeroed, sends them with 0xEF in the top byte, then re-sends the cached scissor through the scissor rule |
| SetScissor, exclusive bounds | 0xD2 | `a0 xor 0x3F000000` (0xD2 becomes 0xED); caches the word; sends it through the scissor rule |
| scissor rule | (internal) | when the cached modes' byte 1 has bit 0x20 (fill or copy cycle), `a1 - 0x1000` (XL one quarter pixel lower); otherwise unchanged |
| SetFillColor, 32-bit | 0xD6 | caches `a1`; sends `0xF7000000` with `a1` unchanged on a 32-bit target (bitdepth 3), otherwise with the RGBA5551 value in both halves |
| RGBA5551 | (internal) | `(r >> 3) << 11 | (g >> 3) << 6 | (b >> 3) << 1 | (a >> 7)` for `a1 = r << 24 | g << 16 | b << 8 | a` |
| SetColorImage | 0xFF | caches bitdepth `(a0 >> 19) & 3`; address `a1 + table[a1 >> 26]` (slot 0 holds 0); sends `a0 | 0xF0000000`, then a SetFillColor from the colour cache at the new bitdepth |
| SetTextureImage, SetZImage | 0xFD, 0xFE | the same address lookup; sends `a0 | 0xF0000000` |
| FillRectangle, exclusive bounds | 0xC2 | in fill or copy cycle, `a0 - 0x4004` (XL and YL one pixel lower); then `a0 xor 0x34000000` (0xC2 becomes 0xF6) |
| filled triangle | 0xC8 | the 32 bytes unchanged, except byte 1 ORed with the cached modes' top byte and 0x38, which is 0 after any SetOtherModes |

### Staging buffer to the RDRAM RDP buffer

Each handler ends with one send of the bytes it staged, so every queued command produces one send of `n`
bytes.

- **Room in the buffer.** When `sentinel - n >= current` (signed), the bytes are DMAed to `current`. The
  append routine then sets `current += n`, and writes DP END = `current` unless the SyncFull-ongoing flag
  is set.
- **No room.** Otherwise:
  1. The kernel waits until the DP status bits END_VALID (and BUSY while a SyncFull is ongoing) are clear.
  2. It swaps the two buffer slots, takes the old second slot as the new buffer `b`, and sets the sentinel
     to `b + 0x10000`.
  3. It DMAs the bytes to `b`.
  4. The set-buffer routine stores the sentinel, waits as above (also for DMA_BUSY when DP START already
     equals `b`), and clears the ongoing flag.
  5. It writes DP END = the old `current`, then DP START = `b`.
  6. It continues as the append routine with `current = b + n`.
- **SyncFull (0xE9).**
  1. The handler waits until SP SIG1 is clear.
  2. It DMAs the two syncpoint words (id, pad) from the syncpoint address into the saved state.
  3. It sets SP SIG1.
  4. It stores the queued SyncFull word pair before them.
  5. It DMAs those 16 bytes to the state address.
  6. It stages the word and sends it with the ongoing flag clear, so DP END covers it.
  7. It then sets the flag to 0x40.
  8. Later sends update `current` without writing DP END, until the next SyncFull's send.

## Authored driver setup contract

The microcode reads these CPU-side values; the pinned corpus does not fix them (open item O-7), so each is
**authored** here and restated as the guest's contract. The run proves only what the microcode does with
these values; it proves nothing about how any CPU-side library sets them.

| Field | Value | Label |
|-------|-------|-------|
| RDRAM map: kernel text, kernel data, state image, dummy header, overlay data copy (592 bytes, zero-padded), saved-state scratch, overlay text copy | `0x00100000`, `0x00100400`, `0x00100800`, `0x00100900`, `0x00100A00`, `0x00100D00`, `0x00101000` | authored |
| State image: Phase 13 patches (dummy slot 0, low and high priority queues, queue pointer) | as `docs/spec/rsp-queue-tracer.md`, queue `0x00200000`, high queue `0x00280000` | authored |
| State image: RDP buffer slot 0, slot 1 | `0x00310000`, `0x00300000` (slot 1 is the first buffer taken) | authored |
| State image: RDP current, sentinel | 0, 0 (the first send takes the no-room path, so the kernel itself writes DP END, DP START and the first DP END) | authored |
| State image: cached other modes, fill colour, bitdepth, SyncFull-ongoing, debug byte | 0 (as in the kernel data the image copies) | authored |
| State image: scissor cache | the kernel data value: SetScissor with XL = 1 (one quarter pixel), everything else 0 | pinned (cross-checked by the builder) |
| Overlay saved state: state address, syncpoint address | `0x00102100`, `0x00102000` | authored |
| Overlay saved state: address lookup table | all zero (slot 0 is the identity) | authored |
| Syncpoint words before batch 1, before batch 2 | `0x5150D001`, `0x5150D002`, each followed by the pad word 0 | authored |
| SyncFull word pair | `0xE9000000`, `0x00000000` (no callback) | authored |
| Colour target | `0x00110000`, 32 by 32 RGBA16 (2048 bytes), pre-filled with `0xC3C3C3C3`; guard words `0x5AA55AA5` at `0x0010FFFC` and `0xA55AA55A` at `0x00110800` | authored |
| RDP buffer | `0x00300000`; its first 128 words are pre-filled with `0xA5A5A5A5`, so the word after the stream keeps that value | authored |
| Texels read by the loads | 16 bytes at `0x00102200`: `0x11112222 0x33334444 0x55556666 0x77778888` | authored |
| Results block | `0x00180000` (layout in `qrdpq_layout.inc`) | authored |

The guest never writes a DPC register. It never waits on DPC status bit 6 before a SyncFull (C-4,
pitfall 2): it waits on the syncpoint signal, the kernel idle PC and MI DP pending.

## Run set and the disposition of every pure-passthrough handler

The overlay command table has 21 pure 8-byte passthrough rows. Every one except 0xF1 is in the run set
with authored arguments that the family RDP accepts and that draw nothing outside the fill under test.

| Id | Command | Run set | Queued word | Argument note |
|----|---------|---------|-------------|---------------|
| 0xC0 | NoOp | yes | `C000000000000000` | accepted on the family (plan 15-02 N1) |
| 0xE6 | SyncLoad | yes | `E600000000000000` | |
| 0xE7 | SyncPipe | yes | `E700000000000000` | |
| 0xE8 | SyncTile | yes | `E800000000000000` | |
| 0xEA | SetKeyGB | yes | `EA01002030405060` | key state only; no key pass is enabled |
| 0xEB | SetKeyR | yes | `EB00000000708090` | key state only |
| 0xEC | SetConvert | yes | `EC0A1B2C3D4E5F60` | coefficients only; no conversion runs |
| 0xED | SetScissor | yes | `ED00000000080080` | 32 by 32 whole pixels |
| 0xEE | SetPrimDepth | yes | `EE00000012340056` | bits 32..55 zero (the family rule) |
| 0xF0 | LoadTLUT | yes | `F00000000100C000` | tile 1, entries 0..3 from the texels |
| 0xF1 | debug command | **no** | none | RDP opcode 0x31: no row in the command table of `docs/spec/rdp.md` (lines 72 to 88) or any family section; the family refuses it as an unsupported opcode (refusal 3, `docs/spec/rdp-family-image-cases.md` line 72). Carried as a limit. Research R-4 omitted this row. |
| 0xF2 | SetTileSize | yes | `F20000000001C000` | tile 0, 0..7 by 0..0 |
| 0xF3 | LoadBlock | yes | `F300000000007000` | tile 0, eight texels, LRS 7 (`docs/spec/rdp.md` zero-origin rule), DXT 0 |
| 0xF4 | LoadTile | yes | `F40000000001C000` | tile 0, 0..7 by 0..0 |
| 0xF5 | SetTile | yes | `F510040000000000`, `F510010001000000` | tile 0 RGBA16 line 2 TMEM 0; tile 1 RGBA16 TMEM word 256 (byte 2048, the TLUT half) |
| 0xF6 | FillRectangle | yes | `F607C07C00000000` | the clear, x 0..31, y 0..31 |
| 0xF7 | SetFillColor | yes | `F700000000010001` | clear colour 0x0001 in both halves |
| 0xF8 | SetFogColor | yes | `F800000011223344` | |
| 0xF9 | SetBlendColor | yes | `F900000055667788` | |
| 0xFB | SetEnvColor | yes | `FB00000099AABBCC` | |
| 0xFC | SetCombine | yes | `FC121824FF33FFFF` | latched before the triangle; no combined pixel is drawn |

**Rewriting handlers in the run:**
- 0xEF SetOtherModes (twice);
- 0xD2 SetScissor with exclusive bounds;
- 0xFF SetColorImage (detached, then the target);
- 0xFE SetZImage (the detached Z address `0x00800000`);
- 0xFD SetTextureImage;
- 0xD6 SetFillColor with a 32-bit colour;
- 0xC2 FillRectangle with exclusive bounds;
- 0xC8 filled triangle;
- 0xE9 SyncFull (twice).

**Not in the run:**
- The 16-byte texture rectangles 0xE4, 0xE5 and 0xD0 (VID-11).
- 0xFA SetPrimColor, which caches and is not a pure passthrough.
- The mode, lookup, debug and triangle-assembly commands of the mode API.

### The passthrough triangle

`0xC8` with `YH = YM = YL = 0`: the four words are `C800000000000000`, `0004000000000000`,
`0008000000000000` and `000C000000000000`.
- **Why it is accepted.** It is sent in one-cycle mode, after SetCombine and while the RGBA16 target is the
  colour image, so the family accepts it (`docs/spec/rdp.md`: triangles one- or two-cycle only, and V5
  needs a latched SetCombine).
- **Why it writes no pixel.** Its row range `[YH, YL) = [0, 0)` is empty.
- **Why it is a literal.** Byte 1 is ORed with 0, the cached top byte after SetOtherModes, so all four
  words are literals.
- It is a literal-stream check only. There is no render claim.

## Guest schedule

1. Clear the results block, the queues, the dummy state, the saved-state scratch and the 592-byte overlay
   data region. Pre-fill the target, its guards, the first 128 words of the RDP buffer and the texels.
2. Copy the kernel text and data, the state image (the kernel data from DMEM 0x008), the 584 overlay data
   bytes and the 3120 overlay text bytes to RDRAM. Patch the state image, the overlay header and saved
   state, and the dummy header as above.
3. Boot the kernel exactly as Phase 13 does:
   - halt;
   - SP_PC 0;
   - four DMAs (text, data, state image, dummy header);
   - the setup word;
   - start;
   - wait for the idle PC 0x018.
4. **Batch 1.** Write the syncpoint words (`0x5150D001`, 0). Queue the commands, the first word last:
   - SetOtherModes one-cycle (`EF000000 00000000`), always before any scissor (C-8);
   - SetColorImage detached (`FF880000 00800000`: format I, size 8-bit, address `0x00800000`);
   - SetZImage detached (`FE000000 00800000`);
   - NoOp;
   - SetColorImage target (`FF10001F 00110000`: RGBA16, width 32);
   - SetScissor exclusive (`D2000000 00080080`);
   - SyncLoad, SyncPipe, SyncTile, SetKeyGB, SetKeyR, SetConvert, SetPrimDepth;
   - SetTextureImage (`FD100007 00102200`: RGBA16, width 8);
   - SetTile 0, SetTile 1, SetTileSize, LoadTile, LoadBlock, LoadTLUT;
   - SetFogColor, SetBlendColor, SetEnvColor, SetCombine;
   - the triangle;
   - SetOtherModes fill (`EF300000 00000000`);
   - SetScissor (passthrough), SetFillColor (passthrough), the clear FillRectangle;
   - SyncFull;
   - the Phase 13 syncpoint pair.
5. Flush. Wait for SP SIG2 and then the idle PC, then wait for MI DP pending. Record:
   - SP status and PC;
   - MI pending and DP;
   - DPC START, END, CURRENT and STATUS;
   - then acknowledge DP (MI MODE `0x800`) and record MI pending and DP again;
   - copy the 16 SyncFull state bytes;
   - clear SP SIG1 (`0x800`) and the syncpoint (`0x2008`), and record SP status.
6. **Batch 2.** Write the syncpoint words (`0x5150D002`, 0). Queue SetFillColor32 (`D6000000 FF0000FF`),
   FillRectangle exclusive (`C2060060 00020020`: x and y 8 to 24 exclusive), SyncFull and the syncpoint
   pair. Flush and record as in step 5.
7. Write the done magic `0x51524450` and reach the completion break.

Every wait is bounded. A bound that runs out stores a distinct marker at R_TIMEOUT and jumps to the
completion break:
- boot: 1 to 3;
- syncpoint: 16 + batch;
- idle: 32 + batch;
- DP pending: 48 + batch.

The guest reads no value from the emulator to decide what to write.

## Literal stream (`fixtures/qrdpq/qrdpq.stream.json`)

40 words from `0x00300000` to `0x00300140`, in buffer order. Words 0 to 36 are batch 1 and 37 to 39 are
batch 2.

| # | Word | Label | Arithmetic |
|---|------|-------|------------|
| 0 | `EF00000000000000` | derived | SetOtherModes one-cycle: cache `00000000 00000000`, sent with 0xEF |
| 1 | `ED00000000001000` | derived | re-sent scissor cache (the kernel's initial value); one-cycle, so unchanged |
| 2 | `FF88000000800000` | derived | detached image: bitdepth `(0xFF880000 >> 19) & 3 = 1`; address + slot 0 = `0x00800000` |
| 3 | `F700000000000000` | derived | fill from the zero cache: RGBA5551 of 0 is 0 |
| 4 | `FE00000000800000` | derived | SetZImage: address + slot 0 |
| 5 | `C000000000000000` | literal | NoOp |
| 6 | `FF10001F00110000` | derived | target: bitdepth `(0xFF10001F >> 19) & 3 = 2`; address `0x00110000` |
| 7 | `F700000000000000` | derived | fill from the zero cache at bitdepth 2 |
| 8 | `ED00000000080080` | derived | `0xD2000000 xor 0x3F000000 = 0xED000000`; one-cycle, so XL `0x080` unchanged |
| 9 to 15 | `E6…`, `E7…`, `E8…`, `EA01002030405060`, `EB00000000708090`, `EC0A1B2C3D4E5F60`, `EE00000012340056` | literal | passthrough |
| 16 | `FD10000700102200` | derived | SetTextureImage: address + slot 0 |
| 17 to 26 | `F510040000000000`, `F510010001000000`, `F20000000001C000`, `F40000000001C000`, `F300000000007000`, `F00000000100C000`, `F800000011223344`, `F900000055667788`, `FB00000099AABBCC`, `FC121824FF33FFFF` | literal | passthrough |
| 27 to 30 | `C800000000000000`, `0004000000000000`, `0008000000000000`, `000C000000000000` | literal | triangle, byte 1 OR 0 |
| 31 | `EF30000000000000` | derived | SetOtherModes fill: cycle type 3 in bits 52..53, byte 1 = `0x30` |
| 32 | `ED0000000007F080` | derived | re-sent scissor cache `00080080` in fill: `0x00080080 - 0x1000 = 0x0007F080` (C-8) |
| 33 to 36 | `ED00000000080080`, `F700000000010001`, `F607C07C00000000`, `E900000000000000` | literal | passthrough SetScissor, SetFillColor, the clear, SyncFull 1 |
| 37 | `F7000000F801F801` | derived | `0xFF0000FF`: `(255 >> 3) << 11 = 0xF800`, green and blue 0, `255 >> 7 = 1`, so `0xF801` in both halves (bitdepth 2) |
| 38 | `F605C05C00020020` | derived | fill cycle: `0xC2060060 - 0x4004 = 0xC205C05C`, then `xor 0x34000000 = 0xF605C05C` |
| 39 | `E900000000000000` | literal | SyncFull 2 |

### DPC writes made by the kernel (derived from the send rules)

- **First send** (SetOtherModes, 16 bytes): `0 - 16 < 0`, so the no-room path runs. Buffer `0x00300000` is
  taken (slot 1), and the sentinel becomes `0x00310000`. The writes are:
  - DP END = 0, the old current: on fresh state a zero-byte END (plan 15-01, the narrowed R8a: END equal to
    CURRENT 0 is accepted as a no-op);
  - DP START = `0x00300000`;
  - DP END = `0x00300010`.
- **Each later send of batch 1** writes DP END = the new current. The SyncFull 1 send ends at
  `0x00300000 + 37 * 8 = 0x00300128`.
- **Batch 2.** Its sends update current only, because the ongoing flag is set. The SyncFull 2 send clears
  the flag and writes DP END = `0x00300000 + 40 * 8 = 0x00300140`.
  - This END is written after SyncFull 1 completed, with no START pending. By the cited incremental rule of
    `docs/spec/dpc-pending-cases.md` (an END with START_PENDING clear continues from the last end, "whether
    it is still running or already finished"), the transfer continues from `0x00300128`.
  - No committed row covers an incremental END after a completed SyncFull. A stall there is triaged under
    decision 4, never tuned.

## Expected observations (`fixtures/qrdpq/qrdpq.expected.json`)

| Row | Expected | Basis |
|-----|----------|-------|
| completed | true | hand-derived |
| refusal count | 0 | hand-derived (every word above is accepted by the family rules cited) |
| kernel idle pc | `0x018` (the wakeup label) | hand-derived |
| results block | variant 0, timeout marker 0, done magic `0x51524450` | hand-derived |
| RDP buffer | the 40 stream words at `0x00300000`; the word at `0x00300140` stays `a5a5a5a5` | literal file, hand-derived |
| DP interrupt count | 2, one per SyncFull word (plan 15-02 I1) | hand-derived |
| MI DP at SyncFull 1 and 2 | pending (`0x20`) after the bounded wait; 0 after the MI MODE `0x800` acknowledge | hand-derived |
| SP signals at SyncFull 1 and 2 | `status & 0x300 = 0x300` (SIG1 from the SyncFull handler, SIG2 from the syncpoint); 0 after the two clears | hand-derived |
| SyncFull state after batch k | `E9000000 00000000 5150D00k 00000000` at `0x00102100` | hand-derived |
| DPC after SyncFull 1 | START `0x00300000`, END `0x00300128`, CURRENT `0x00300128`, STATUS `0x080` | hand-derived (cited rule: completion closes the pipe and clears busy, `docs/spec/dpc-pending-cases.md` R3 to R7) |
| DPC final, after SyncFull 2 | START `0x00300000`, END `0x00300140`, CURRENT `0x00300140`, STATUS `0x080` | hand-derived |
| target pixels | 32 rows of RGBA16 below | anchor rows hand-derived, the rest checker |
| guards | `5aa55aa5` at `0x0010FFFC`, `a55aa55a` at `0x00110800`, unchanged | hand-derived |

## Anchor rows (asserted by `qrdpq_checker.py --selftest-anchors`)

**Registration and sizes:**
- `3768 - 648 = 3120`;
- `1096 - 512 = 584`;
- `((36 << 4) | 15) + 1 = 592`, which is 8 bytes past the data;
- header word 3 `(3120 - 1) << 16 | 0xC0 * 2 = 0x0C2F0180`;
- table entry `36 << 24 | 0x00100A00 = 0x24100A00`;
- id map word `0x01010101` at image 0x04C = DMEM 0x054 - 8;
- every state image offset equals its DMEM offset - 8.

**Fill words:**
- `0xFF0000FF` gives `0xF801F801`;
- `0x00FF00FF` gives `0x07C107C1` (green: `(255 >> 3) << 6 = 0x7C0`, plus alpha 1);
- `0x08080880` gives `0x08430843` (`1 << 11 | 1 << 6 | 1 << 1 | 1`);
- the zero cache gives 0;
- on a 32-bit target `0x12345678` passes unchanged.

**Handler rows:**
- SetColorImage on the target sends the image word and then `F7000000 00000000`;
- the detached image sends bitdepth 1 and then the same fill word;
- after SetFillColor32 `0xFF0000FF`, a SetColorImage on RGBA16 sends `F7000000 F801F801`;
- SetOtherModes one-cycle re-sends `ED000000 00001000`;
- SetScissorEx in one-cycle gives `ED000000 00080080`;
- SetOtherModes fill re-sends `ED000000 0007F080`;
- FillRectangle exclusive gives `F605C05C 00020020` in fill and `F6060060 00020020` in one-cycle.

**Spans:**
- `F605C05C00020020` covers x 8..23 and y 8..23;
- `F607C07C00000000` covers x 0..31 and y 0..31 (fill-cycle lower-right bounds inclusive, as in
  `docs/spec/dpc-pending-cases.md` F0 and H1);
- the triangle rows are `[0, 0)`.

**Pixel rows.** A fill pixel at even x takes the high half of the fill colour, at odd x the low half; both
halves are equal here.
- **Row 0:** the clear sets x 0..31 to `0x0001`; the inner rectangle starts at y 8. The row is `0001`
  32 times.
- **Row 8:** the clear, then the inner rectangle over x 8..23 with `0xF801`. The row is `0001` 8 times,
  `f801` 16 times, `0001` 8 times.
- **Row 23:** the last row of the inner rectangle (YL 23 inclusive), so it equals row 8.
- **Row 31:** the clear only, `0001` 32 times.
- **Wrong-literal control, row 8:** `0001` 8 times, `07c1` 16 times, `0001` 8 times.

**Scissor edge reading.** The scissor in force for both rectangles is 32 by 32 whole pixels (word 33).
Reading its lower-right edge as inclusive or as exclusive gives the same pixels, because the rectangles end
at 31 and the target width clips at 31. So no expectation depends on that reading.

**Stream and DPC:**
- 37 words up to SyncFull 1 and 40 in all;
- DP interrupts = SyncFull words = 2;
- END `0x00300128` at SyncFull 1 and `0x00300140` final;
- the first send's writes: END 0, START `0x00300000`, END `0x00300010`.

The `--selftest` mode adds:
- byte equality of `--emit` with the two literal files;
- the label rules;
- the run-set rule;
- a check that the checker imports only the standard library.

The byte equality shows only that the checker reproduces files it emitted. The independent evidence rests
on the hand-derived anchor rows above.

## Controls

- **Wrong literal.** Assembler symbol `QRDPQ_WRONG_LITERAL` changes the batch 2 colour from `0xFF0000FF`
  to `0x00FF00FF`.
  - Stream word 37 becomes `F700000007C107C1`, and the inner pixels become `0x07C1`.
  - The accepted-ROM checker must report FAIL on that ROM's record.
- **Doctored record.** A copy of the accepted record with one RDP buffer word changed, one with one pixel
  changed, and one with the DP interrupt count changed are each flagged by their own row.
- **Earlier id.** The accepted ROM on `ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k`.
  - That id has no RSP break-resume policy. The kernel's idle break halts the RSP at PC 0x14 instead of
    resuming to the wakeup label 0x018, as plans 13-15 and 14-03 observed on that id.
  - The guest's boot idle wait therefore runs out (marker 3) and reaches the completion break, with no
    rdpq command run.
  - The judge prints "completed", "refusal count" and "kernel idle pc" first. The first two pass. The first
    failing row is named here in advance, in the judge's output format:

- First failing judge row on si-v2-s32k: FAIL kernel idle pc: got 0x14, want 0x18

A FAIL from any other cause does not satisfy this control.

## Limits

- **Refused or out-of-scope commands:**
  - Standard-mode rectangles, blits, copy-mode alpha compare and textured rectangles stay refused, and the
    16-byte texture rectangles are not sent (VID-11).
  - 0xF1 is excluded (table above).
  - The triangle draws no pixel; no triangle render claim is made.
- **Software policy, unqualified against hardware:**
  - The detached colour image and NoOp acceptance (plan 15-02).
  - The DPC rules of plan 15-01: bits 5 and 6 held until SyncFull completion, and the zero-byte END on
    fresh state.
  - The incremental END after a completed SyncFull rests on the cited rule above, not on a committed row.
- **Not compared:**
  - TMEM contents after the loads (only their acceptance, refusal count 0);
  - the key, convert, fog, blend, environment and primitive-depth state (accepted state only);
  - the scissor edge semantics (the pixels do not depend on them);
  - the address lookup table (slot 0 only);
  - the overlay's debug path (debug byte 0);
  - the second buffer and the sentinel limit (40 words never reach it);
  - any SyncFull callback.
- **Excluded or not modelled:**
  - The active-PC IMEM overwrite is excluded (`ACTIVE_IMEM_WRITE`). The overlay text load lands at IMEM
    0x288 and above, while the kernel runs below it.
  - SP DMA arbitration is software policy, and SP DMA register read-back is not modelled.
- **The wait bounds** are authored assumptions that plan 15-04 observes. A bound that runs out shows in the
  results block and is triaged, never widened.
