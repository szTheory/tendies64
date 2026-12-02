# Detached colour image, RDP NoOp and one DP interrupt per SyncFull on the v1.3 family: software policies and hand-derived cases

Status: expectations for VID-09 (plan 15-02), committed alone before the test file that checks them
(`core/tests/test_rdp_family_images.c`) exists. No number below is copied from an emulator run; every value and
tick is derived by hand from the authored command words, the timing rule of `docs/spec/dpc-pending-cases.md` and
the rules named at each row, with the arithmetic shown.

## Scope

The four provisional ids `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3` and its `-e4k`, `-e16k` and `-s32k` variants
(descriptor 14, machine model 22, state 27, container 3). The tests use the `-s32k` id. Two capability predicates
for the exact 14/22/27 tuple select the two new rules: one for the detached colour image, one for the NoOp. Every
earlier id keeps every refusal (row L1). No profile text, policy string, state member, state version or container
changes.

## Labels

- **software policy, unqualified against hardware**: `docs/spec/rdp.md` is silent on a colour image beyond RDRAM
  and on the RDP NoOp, so both acceptances are design decisions of this repository, not hardware statements. The
  detach address `0x00800000` and the format I, 8-bit descriptor are an authored convention (the address the
  queue guest gives the overlay, matching the detached Z image of plan 13-10), not a fact read from the 14 pinned
  corpus files (research C-6). No console was measured.
- **existing behaviour kept**: a rule of the core before this plan that the family keeps unchanged, restated
  from the document named in the row.
- **derived**: follows by hand from the rules cited in the row.

## Rules of this plan

1. **Detached colour image (software policy, unqualified against hardware).** On the family, SetColorImage
   (opcode `0x3F`) with format 4 (I), size 1 (8-bit) and address exactly `0x00800000` is accepted, whatever its
   width field: the descriptor is stored (format, size, width, address, valid) and no memory is written. Any other
   colour image keeps today's rule (format 0 with size 2, or size 3 on the blender family; width at most 1024;
   the address aligned to the pixel size), so format I at any other address, size 2 at the detach address, and
   format 0 with size 1 stay refused with the invalid-image refusal.
2. **Draws with a detached colour image stay refused (existing behaviour kept).** A FillRectangle or a triangle
   needs an RGBA colour image of 16 or 32 bits; a detached descriptor is format I, 8-bit, so the draw is refused
   at its effect with the render-range refusal, CURRENT is set back to the draw command, and no RDRAM byte is
   written.
3. **Detached Z image (existing behaviour kept, plan 13-10).** SetZImage `0x00800000` stays accepted on the
   family and writes no memory.
4. **RDP NoOp (software policy, unqualified against hardware).** On the family, a command word whose six-bit
   opcode field (command byte AND `0x3F`) is `0x00` is accepted, whatever its other bits: the command byte
   `0xC0` of the overlay's passthrough NoOp reaches the RDP as opcode `0x00` (research C-7). The word has no
   effect on the colour, Z, scissor, mode, colour registers, render, fence or RDRAM state. As for every accepted
   command, CURRENT advances by 8, the command count and the DPC clock counter advance by one, and the last
   command word and byte are recorded. Earlier ids keep the unsupported-opcode refusal.
5. **One DP interrupt per SyncFull (derived).** The SyncFull completion is one scheduled event per fetched
   SyncFull (`docs/spec/rdp.md`, "RDP transport and profile identity": fetch, effect and FullSync completion are
   separate scheduled events) and that completion sets MI DP pending (`0x20`) once (the timing rule of
   `docs/spec/dpc-pending-cases.md`). Plan 15-01 changed the fetch bound and the pipe-open flag only; it added no
   completion and no other raise of MI DP. So two SyncFulls in one transfer raise MI DP pending exactly twice,
   once at each completion.

## Timing rule (restated from `docs/spec/dpc-pending-cases.md`)

Each fetch, effect, raster row and SyncFull completion is one event one tick after the event or write that
scheduled it. A transfer started by a register write at tick T fetches its first command at T+1; a command fetched
at t has its effect at t+1, and the next fetch is at t+2. A FillRectangle fetched at t writes its single row at
t+2. A SyncFull fetched at t has its effect at t+1 and its completion at t+2, and the next fetch, if words remain,
is at t+3. On the family a START write only latches; the END write that follows starts the transfer from START
(rows R1 and R3 of that document). On the earlier ids a START write sets CURRENT at once and the END write starts
the transfer (Phase 4).

## Common setup

A fresh machine of the id, admitted with the open IPL3 asset, the CPU in a spin loop at RAM `0x1000` (`j
0x80001000; nop`), the row's command list written at `0x00100000`, the 512 bytes at `0x00200000` zeroed, advanced
to tick 1000 with START = END = CURRENT = 0, no RDP refusal, MI DP pending clear and no RDP event queued. A copy of
the whole RDRAM is taken at 1000 after the list is written ("the RDRAM at 1000"). At 1000 the test writes START =
`0x00100000` and then END = `0x00100000` plus the list length. The colour image values below read the RDP state
members (`color_image_format`, `_size`, `_width`, `_address`, `color_image_valid`), the refusal reason (0 none, 3
unsupported opcode, 4 invalid image, 5 render range) and the counters `command_count`, `fill_count`,
`fullsync_count` and `triangle_count`.

## Command words (written in hex with their field arithmetic)

SetColorImage: opcode `0x3F` << 56; format in bits 55..53; size in bits 52..51; width minus 1 in bits 41..32;
address in bits 25..0.

| Name | Word | Field arithmetic |
| --- | --- | --- |
| D1 SetColorImage, detached | `0x3F88000700800000` | format 4 << 53 = `0x0080000000000000`; size 1 << 51 = `0x0008000000000000`; width 8, so 7 << 32 = `0x0000000700000000`; address `0x00800000` |
| D1e SetColorImage, detached, width 320 | `0x3F88013F00800000` | as D1 with width 320, so 319 = `0x13F` << 32 |
| D1a SetColorImage I 8-bit at `0x00800008` | `0x3F88000700800008` | as D1 with address `0x00800008` |
| D1b SetColorImage RGBA (format 0) 8-bit at `0x00800000` | `0x3F08000700800000` | format 0; size 1 << 51 = `0x0008000000000000` |
| D1c SetColorImage I 16-bit at `0x00800000` | `0x3F90000700800000` | format 4 << 53 = `0x0080000000000000`; size 2 << 51 = `0x0010000000000000` |
| D1d SetColorImage I 8-bit at `0x00200000` | `0x3F88000700200000` | as D1 with address `0x00200000` |
| D3 SetZImage, detached | `0x3E00000000800000` | opcode `0x3E` << 56; address `0x00800000` |
| S0 SetColorImage RGBA16, width 32 | `0x3F10001F00200000` | format 0; size 2 << 51 = `0x0010000000000000`; 31 = `0x1F` << 32; address `0x00200000` |
| S1 SetScissor | `0x2D00000000080020` | XH = YH = 0; XL = 32 << 2 = `0x080` << 12; YL = 8 << 2 = `0x020` |
| S2 SetOtherModes, fill | `0x2F30000000000000` | cycle type 3 << 52 = `0x0030000000000000` |
| M1 SetOtherModes, one cycle | `0x2F00000000000000` | cycle type 0 |
| C1 SetCombine | `0x3C00000000000000` | opcode `0x3C`; every selector 0 |
| S3 SetFillColor | `0x37000000F801F801` | colour `0xF801F801` (RGBA5551 red, alpha 1, in both halves) |
| F0 FillRectangle, row 0, x 0..3 | `0x3600C00000000000` | XL = 3 << 2 = `0x00C` << 44; YL = 0; XH = YH = 0 |
| T0..T3 edge triangle (opcode `0x08`, four words) | `0x0800000000000000`, then three words `0x0000000000000000` | opcode `0x08` << 56; every edge coefficient 0 |
| N1a NoOp | `0x0000000000000000` | command byte `0x00`, opcode field 0 |
| N1b NoOp, overlay passthrough byte | `0xC000000000000000` | command byte `0xC0`; `0xC0` AND `0x3F` = 0 |
| N1c NoOp with operand bits | `0x0000000012345678` | command byte `0x00`; low 32 bits `0x12345678` |
| Y0, Y1 SyncFull | `0x2900000000000000` | opcode `0x29` |

The F0 row: x 0..3 of row 0 of the RGBA16 image at `0x00200000` is the bytes `0x00200000..0x00200007`; the fill
colour halves are equal, so the bytes are `F8 01 F8 01 F8 01 F8 01`.

## Rows

### D1 SetColorImage detached accepted (software policy, unqualified against hardware)

List `D1, D3` (16 bytes; END `0x00100010`). Fetch D1 at 1001 (CURRENT `0x00100008`), effect 1002: at 1002 the
colour image is valid with format 4, size 1, width 8, address `0x00800000`; refusal 0; command count 1. Fetch D3
at 1003 (CURRENT `0x00100010`), effect 1004: at 1004 the Z image is valid at `0x00800000` (row D3); command count
2; refusal 0. At 1010 the RDRAM equals the RDRAM at 1000 (no byte written).

Second machine, list `D1e` (END `0x00100008`): at 1002 the colour image is valid with format 4, size 1, width 320,
address `0x00800000`; refusal 0 (the width field is not part of the rule).

Exactness (one fresh machine each, list of one word, END `0x00100008`): D1a, D1b, D1c and D1d are refused at their
effect, 1002, with refusal 4 (invalid image), CURRENT `0x00100000` (set back to the refused word), the colour
image not valid and command count 0.

### D2 A draw while the detached colour image is current stays refused (existing behaviour kept)

Fill: list `D1, S1, S2, S3, F0` (40 bytes; END `0x00100028`). Fetches at 1001, 1003, 1005, 1007 and 1009 (F0 at
`0x00100020`), effects one tick later. At 1010 the F0 effect is refused: refusal 5 (render range), CURRENT
`0x00100020`, command count 4, fill count 0. At 1020 the same values, and the RDRAM equals the RDRAM at 1000.

Triangle: list `D1, S1, M1, C1, T0..T3` (64 bytes; END `0x00100040`). Fetches of D1, S1, M1 and C1 at 1001, 1003,
1005 and 1007; the triangle (four words at `0x00100020`) is fetched at 1009 and its effect at 1010 is refused:
refusal 5 (render range), CURRENT `0x00100020`, command count 4, triangle count 0. The scissor, one-cycle modes and
combine are all set, so the colour image is the only unmet triangle precondition. At 1020 the RDRAM equals the
RDRAM at 1000.

### D3 SetZImage detached still accepted (existing behaviour kept, plan 13-10)

Part of the D1 list: at 1004 the Z image is valid at `0x00800000` with refusal 0; no RDRAM byte written.

### D4 A later RGBA16 SetColorImage replaces the detached descriptor and a fill draws again (derived)

List `D1, D3, S0, S1, S2, S3, F0` (56 bytes; END `0x00100038`). Fetches at 1001, 1003, 1005, 1007, 1009, 1011 and
1013 (F0 at `0x00100030`); effects one tick later. At 1002 the detached descriptor is current (as D1). At 1006 the
colour image is format 0, size 2, width 32, address `0x00200000`. F0 fetched at 1013 writes row 0 at 1015: at 1015
the bytes `0x00200000..0x00200007` are `F8 01 F8 01 F8 01 F8 01`. At 1020: command count 7, fill count 1, refusal
0, CURRENT `0x00100038`; the Z image is still `0x00800000`; the RDRAM equals the RDRAM at 1000 except those 8 bytes.

### N1 NoOp accepted with no effect but the command pointer (software policy, unqualified against hardware)

List `N1a, N1b, N1c, S0, S1, S2, S3, F0` (64 bytes; END `0x00100040`). Fetches at 1001, 1003, 1005, ..., 1015;
effects one tick later.

- At 1002: refusal 0, CURRENT `0x00100008`, command count 1; the colour image, scissor, modes, fill colour and Z
  image are not valid, no render or fence is in flight, fill, SyncFull and triangle counts are 0 (as at 1000).
- At 1004: refusal 0, CURRENT `0x00100010`, command count 2, the last command byte `0xC0`, the same unset state.
- At 1006: refusal 0, CURRENT `0x00100018`, command count 3, the same unset state; the RDRAM equals the RDRAM at
  1000.
- The stream goes on: S0 to S3 take effect, F0 is fetched at 1015 and writes row 0 at 1017: the bytes
  `0x00200000..0x00200007` are `F8 01 F8 01 F8 01 F8 01`. At 1020: command count 8, fill count 1, refusal 0,
  CURRENT `0x00100040`.

### I1 Two SyncFulls in one DPC transfer, an MI DP acknowledge between them (derived)

List `Y0, Y1` (16 bytes; END `0x00100010`). Y0 is fetched at 1001 (CURRENT `0x00100008`), its effect is at 1002,
its completion at 1003: MI DP pending set and SyncFull count 1. Words remain (CURRENT `0x00100008` is below the
end), so Y1 is fetched at 1004 (CURRENT `0x00100010`), its effect is at 1005 and its completion at 1006: MI DP
pending set and SyncFull count 2.

The test advances one tick at a time from 1000 to 1100. After each tick, when MI DP pending is set it counts one
raise, notes the tick, and acknowledges at once by writing `0x00000800` (clear DP interrupt) to MI MODE
(`0x04300000`), which must be accepted and clear the bit. Expected: exactly two raises, at 1003 and 1006; MI DP
pending clear at 1002, 1004 and 1005; SyncFull count 2 at 1100; MI DP pending clear and no RDP event queued at
1100. A different count is a defect returned for fix plan 15-13 (assumption A7), never fixed in plan 15-02.

### L1 Earlier ids keep the refusals (existing behaviour kept)

On `ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k` and `ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-filter-v9-ai-v1`,
one fresh machine per word, list of one word, START then END at 1000 (the Phase 4 transport):

- D1: fetched at 1001, refused at its effect 1002 with refusal 4 (invalid image); CURRENT `0x00100000`; the colour
  image not valid; command count 0.
- N1a and N1b: refused at the fetch, 1001, with refusal 3 (unsupported opcode); CURRENT `0x00100000`; command
  count 0.

The values hold at 1010 as well. The RDRAM equals the RDRAM at 1000.

### S1 State 27 round trip with the detached colour image current (derived)

The D1 machine at 1010 (detached colour and Z images current, the RDP idle) is exported with
`t64_machine_state_export` and imported with `t64_machine_state_import` into a fresh admitted machine of the same
id: accepted, reason none; the imported colour image is format 4, size 1, width 8, address `0x00800000`, valid;
the digests are equal; both machines advanced to 1100 keep equal digests.

Derivation: `docs/spec/state-container.md` gives the colour image members (address, width, format, size, valid)
an importer rule only for a render in progress (section "Reader bounds added by the audit": the last pixel of the
last row inside RDRAM, an aligned image); an idle descriptor is stored as read on every state version, as the live
RDP stores a colour image address without a range check and checks it when a draw is accepted. So no importer rule
widens: the state 27 reader already accepts the detached descriptor and needs no change.

### S2 The same blob under a state 26 machine is refused (existing behaviour kept)

The S1 blob (a state 27 header) imported into a fresh `ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k` machine (state
26) is refused with status STATE_VERSION, reason STATE_VERSION, section 0, rule NONE, and that machine is
unchanged: the existing version rule (row `v26-machine-state-27-blob` of `docs/spec/state-mutants-v27.txt`). A
state 26 machine cannot hold the descriptor live (row L1 on `si-v2-s32k`), and the state 26 reader is not edited.

### S3 A render in progress cannot go through the detached colour image (derived)

A family machine at 1010 with the colour image set to the detached descriptor (format 4, size 1, width 8, address
`0x00800000`, valid) and a fill render in progress (render kind 1, x 0..3, rows 0..0, current row 0) is exported;
the import into a fresh machine of the id is refused with status STATE_RANGE, reason FIELD_RANGE, section 8, rule
ADDR_RANGE: the render-in-progress rule of "Reader bounds added by the audit" (the last pixel of row 0 lies at
`0x00800000` plus 4 pixels, beyond the 4 MiB RDRAM ending at `0x00400000`, and the image is not a 16 or 32-bit
image). Control: the same machine with the RGBA16 descriptor of S0 instead is not refused by that rule (its import
report differs from the S3 report).

## Limits

The detached colour image and the NoOp are software policy, unqualified against hardware; nothing here is a
hardware statement. The rows are exercised by unit tests on the core only; the rdpq stream that uses them runs in
plan 15-04. Standard-mode rectangles, blits, copy-mode alpha compare and textured rectangles stay refused (VID-11).
This document makes no claim about libdragon software, games, accuracy or hardware compatibility.
