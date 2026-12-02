# Mixer to the audio interface: protocol contract, named sets and expectations (AUD-04)

Status: authored in Phase 14 plan 02, before any guest, builder, ROM or emulator run of the mixer
existed. Claim wording, exactly:

unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest

Nothing is claimed about libdragon software, games, audio quality, accuracy or hardware compatibility.
Evidence tier: authored-scope software interface.

The expectations are `fixtures/qmix/qmix_model.py` (an independent model, Python standard library only)
and the literal file `fixtures/qmix/qmix.expected.json` it emits, plus the hand-derived rows below. The
model and its two authored inputs (`fixtures/qmix/qmix_layout.inc`, `fixtures/qmix/qmix_waves.inc`) were
committed first (the "Mixer model commit"), and this document with the expected file second (the "Mixer
expectations commit"). Both hashes are recorded in `docs/evidence/phase13-bases.txt`, so the order against
the guest, the builder and the first run can be proven from history. No number in this document, the
model or the expected file comes from an emulator run.

## Label vocabulary

| Label | Meaning |
|-------|---------|
| hand-derived | written out as arithmetic in this document from the authored inputs and the cited rules |
| model | computed by `fixtures/qmix/qmix_model.py` from the authored inputs |
| cited rule | a committed specification row (`docs/spec/rsp-instructions.md`, `docs/spec/rsp-profile.md`, `docs/spec/audio-interface.md`) |
| software policy | an authored choice, not independently cited |
| regression pin | a value recorded from a run; never an expectation and never a pass criterion |

Every row of the expected file carries the field `basis` with the value `hand-derived` or `model`.

## Sources

- The layout and mixing description of the pinned mixer source and the pinned queue kernel include files,
  read locally in the ignored corpus directory (pin `98154dafd5ac50e74ee09a5de1035d24a53f54f0`). Nothing is
  reproduced: this document restates the protocol in its own words and numbers. No CPU-side file of the
  upstream project is fetched, read or cited.
- `docs/spec/rsp-instructions.md`, the vector multiply and accumulator ledger (VMULF, VMACF, VMUDL, VMUDM,
  VMADM) and the VADDC row; `docs/spec/rsp-profile.md`, the SP DMA shape rules; `docs/spec/audio-interface.md`,
  the AI register table, the rate-pair rule and the 8 KiB carry condition.
- The pinned offsets (nm of the pinned build, research R-ENTRY), cross-checked against the build by the
  builder: overlay data 224 bytes from DMEM 0x200 to 0x2E0, overlay text 2712 bytes from IMEM 0x288 to
  0xD20, filter state left at DMEM 0x250 and right at 0x290, settings 896 bytes from DMEM 0x2F0; kernel
  overlay table at state image offset 0x000 (DMEM 0x008) and id map at image offset 0x040 (DMEM 0x048).
  Segment sizes as pinned by `repo.ucode-qualify`: kernel text 648 and data 512 bytes, mixer text 3360 and
  data 736 bytes, so the overlay text is 3360 - 648 = 2712 bytes and the overlay data 736 - 512 = 224 bytes.

## Protocol contract

### Overlay registration (written by the guest into its RDRAM copies)

- Overlay table entry for id 1, state image offset 0x004: `((224 / 16 - 1) << 24) | address of the overlay
  data copy`, top byte 13. The kernel loads `(13 << 4) | 15 = 223` plus one, 224 bytes.
- Id map byte for id 1, state image offset 0x041 (the word `0x00010000` at image offset 0x040).
- Overlay header patch, the first 16 bytes of the 224-byte overlay data copy: +4 the saved-state scratch
  address (used only if another overlay were loaded; none is), +8 the RDRAM address of the overlay text
  copy, +12 the text length minus one 2711 (2712 = 339 * 8 bytes), +14 the command base 0x20. The
  kernel indexes its command table in bytes, so overlay id 1 command 0 is byte index 0x20 and 0x20 - 0x20
  = 0 selects the mixing command. +0 (state start 0x250) and +2 (state size minus one 127) are already in
  the data.
- Filter-state patch: the 128 bytes at offset 0x50 of the overlay data copy (32 left then 32 right signed
  halfwords) hold each channel's effective volume (research C3, adopted by the orchestrator adjudication
  Q3). The RDRAM initial value is zero; the state lives in DMEM across commands and is written to RDRAM
  only when another overlay loads, which never happens here.
- The kernel's own overlay path loads the 224-byte data to DMEM 0x200 and the 2712-byte text to IMEM 0x288
  at the first mixing command. The guest never copies mixer text into IMEM.

### Mixing command (16 bytes in the queue)

| Word | Value |
|------|-------|
| 0 | `0x10000000 | global volume` (overlay id 1 in the top nibble, command 0; the low 16 bits are the global volume, unsigned) |
| 1 | `(frames << 16) | channel count` |
| 2 | RDRAM address of the output buffer (16-bit stereo frames, left then right, big-endian) |
| 3 | RDRAM address of the settings block |

The guest writes the first word last (the Phase 13 rule) and follows the command with the Phase 13
syncpoint pair `0x08004010`, `0x00000200`; a batch is 24 bytes.

### Settings block (896 bytes, loaded at the start and stored back at the end of every command)

- 32 left volumes, then 32 right volumes, unsigned halfwords.
- 32 channel records of six words: position, step, length, loop length, waveform RDRAM address, flags
  (bit 2: 16-bit; bit 3: stereo). A record with address zero is skipped; only the first `channel count`
  records are visited.
- Position, step, length and loop length are byte offsets with 12 fraction bits. A 16-bit channel reads
  the halfword at index `pos >> 13`, so step 1.0 is `0x2000`; an 8-bit channel reads the byte at index
  `pos >> 12`, so step 1.0 is `0x1000` (research C2). The updated position is stored back, so a second
  command on the same block continues where the first stopped.

### Mixing contract (what the model restates)

1. Effective volume per channel and side: `chvol = (volume * global) >> 16` (VMUDL, unsigned × unsigned).
2. The render is split into calls of at most 32 frames. When the output pointer is 4 mod 8 the first call
   is 31 frames, preceded by an 8-byte read of the output line so the 4 bytes before the buffer are written
   back unchanged; after it the pointer is 8-aligned. A 40-frame render is calls of 32 and 8 frames when
   aligned and 31 and 9 when unaligned.
3. Resampling is point sampling. Each channel fetches a 64-byte RDRAM window from its position aligned
   down to 8 bytes; the end of the waveform (`pos >= length`, then loop subtraction or silence) is tested
   at the start of every call and every time the position leaves the window. Between those tests the
   window is read as it is, so every waveform is followed by at least 64 authored zero bytes. An 8-bit
   sample is the high byte of a halfword whose low byte is zero.
4. Lane value. Up to 8 channels select the small core: lane `c` is channel `c`,
   `clamp16((2 * s * x + 0x8000) >> 16)` (VMULF). More than 8 channels select the large core: lane `c`
   accumulates channels `c`, `c + 8`, `c + 16` and `c + 24` (VMULF then three VMACF) and is clamped once,
   so two channels sharing a lane round jointly. `x` is the channel's current filter state for that side.
5. Fold: the eight lanes are summed by VADDC with the q1, h2 and e4 selectors, an unsigned 16-bit sum that
   wraps and never saturates (research C1). The sum is the frame's left (or right) sample.
6. Filter: after every group of up to 8 frames, including the last partial group of a call, each channel's
   state becomes `(x * 0xE076 + chvol * 0x1F8A) >> 16` (VMUDM then VMADM). `0xE076 + 0x1F8A = 0x10000`, so
   `x = chvol` is an exact fixed point. The small core updates channels 0 to 7, the large core all 32.
7. Output DMA: a call of `n` frames moves `((4n - 1) | 7) + 1` bytes from the output area to the output
   pointer aligned down to 8 (`docs/spec/rsp-profile.md`: low three address bits ignored, bytes per row
   `((length & 0xfff) | 7) + 1`). The unaligned second call (9 frames, 36 bytes) therefore moves 40 bytes
   and writes 4 bytes after the buffer, a copy of frame 8 (the output area still holds it from the first
   call).

### Accumulator rows and the two policies (adjudication Q2)

The model applies the ledger rows of `docs/spec/rsp-instructions.md` lane by lane on a 48-bit accumulator:
VMULF replaces the accumulator with `2p + 0x8000`; VMACF adds `product[30:0] || 0` to ACC47..16 (the ledger
row, "bit 16"); VMUDL, VMUDM and VMADM replace or add into ACC31..0 and keep ACC47..32 ("preserve"). The
model also runs a "sign-extend" policy (the same operations on the whole sign-extended value) and a "bit 0"
VMACF alignment (`2p` added to the 48-bit value). The selftest requires identical PCM under both policies for
every command and identical A3 PCM under both alignments. The sets are designed so that both hold (safe-input
rules below), which makes the expectation independent of the three hazards of research C4.

Assumption (labelled): ACC47..32 is zero in every lane when the first mixing command starts. The pinned
kernel issues no vector instruction that writes ACC47..32 before it; only the preserve policy depends on the
reset value, and the selftest's policy equality shows the expected bytes do not.

### AI programming (guest, uncached CPU writes, `docs/spec/audio-interface.md`)

Once, after the first command has synced: AI_DACRATE (offset 0x10) = 4223, AI_BITRATE (0x14) = 15,
AI_CONTROL (0x08) = 1. Per played buffer: AI_DRAM_ADDR (0x00) = buffer address, AI_LEN (0x04) = 160.
Acknowledge: any write to AI_STATUS (0x0C), which clears MI AI pending only. `4223 + 1 = 4224 >= 66 * (15 + 1)
= 1056`, so the rate pair is legal. No buffer meets the carry condition `((address + length) & 0x3FFF) ==
0x2000` (for example OUT0: `(0x00110000 + 160) & 0x3FFF = 0x00A0`). The unaligned buffer is not played
(AI_DRAM_ADDR ignores the low three address bits); it is compared in RDRAM only.

## Named sets

All waveforms are mono raw PCM in RDRAM, step 1.0 in their own unit, no loop, no stereo flag. Every set
renders 40 frames (more than one 32-frame call). The global volume of every command is 0x8000, and every
settings block carries the same 32-entry volume table, so no command starts from another command's filter
state and every row is at the filter fixed point. No ramp row is claimed (H6 is a model anchor only).

| Set | Command | Channels | Core | Settings | Output | Calls |
|-----|---------|----------|------|----------|--------|-------|
| QMIX-A1 | A1 | 0 | small | S1 | OUT0 `0x00110000` | 32, 8 |
| QMIX-A2 | A2 | 0, 1, 2 | small | S2 | OUT1 `0x00110200` | 32, 8 |
| QMIX-A2 second command | A2B | 0, 1, 2 | small | S2 (reloaded as A2 stored it) | OUT2 `0x00110400` | 32, 8 |
| QMIX-A3 | A3 | 0 to 8 | large | S3 | OUT3 `0x00110600` | 32, 8 |
| QMIX-A2 unaligned output | A2U | 0, 1, 2 | small | S2U (fresh copy of S2) | OUTU `0x00110804` (4 mod 8) | 31, 9 |

Channels (volumes are unsigned; effective volume `(volume * 0x8000) >> 16`):

| Channel | Kind | Samples | Left volume (effective) | Right volume (effective) | Used by |
|---------|------|---------|-------------------------|--------------------------|---------|
| 0 | 16-bit | 80 | 0x6000 (0x3000) | 0x8000 (0x4000) | A1, A2, A3 |
| 1 | 8-bit | 80 | 0x6000 (0x3000) | 0x0000 (0, hard panned left) | A2, A3 |
| 2 | 16-bit | 80 | 0xFFFC (0x7FFE) | 0x4000 (0x2000) | A2, A3 |
| 3 | 16-bit | 40 | 0x4000 (0x2000) | 0x2000 (0x1000) | A3 |
| 4 | 8-bit | 40 | 0x2000 (0x1000) | 0x6000 (0x3000) | A3 |
| 5 | 16-bit | 40 | 0x4567 (0x22B3) | 0x1235 (0x091A) | A3 |
| 6 | 8-bit | 40 | 0x4800 (0x2400) | 0x1800 (0x0C00) | A3 |
| 7 | 16-bit | 40 | 0x3000 (0x1800) | 0x5000 (0x2800) | A3 |
| 8 | 16-bit | 40 | 0x0000 (0) | 0x0000 (0) | A3, the silent ninth channel |

Channels 9 to 31 have volume 0 and no record. The waveform values are authored in
`fixtures/qmix/qmix_waves.inc`; samples 0 to 5 of channels 0 to 2 are 0x2000, 3, -3, 0x7FFF, 0, 0 (channel 0),
bytes 0x10, 0xF0, 0x01, 0x7F, 0x40, 0xC0 (channel 1) and -22958, 29844, -681, 0x7FFF, 0, 0 (channel 2);
samples 4 and 5 of channels 3 to 7 are zero.

Excluded and written down: compressed (VADPCM) waveforms (the compressed-audio command is never sent; its
eleven refused words stay cut), stereo-flag waveforms, and any claim about the audible quality of the
output. The resampling variants (steps 0.5, 2.0, 1.25 and a looping waveform) belong to the trailing plan
14-07; the model's position logic already implements any step, the end of the waveform and loop
subtraction, so that plan adds sets in its own files without editing the model.

### Safe-input rules (checked by the model selftest before this commit)

- Every channel's `volume * global` is below 2^31 (research C4.3) and no effective volume is above 0x7FFE.
- In the last frame of every 8-frame group and of every call, each channel with a nonzero right volume has
  a non-negative sample (research C4.2). For the five commands these are sample indices 7, 15, 23, 30, 31,
  38, 39, 47, 55, 63, 71 and 79.
- Positive and negative samples elsewhere, so the rounding anchors H2 and H3 occur.
- The A2 wrap row: three channel lanes summing above 0x7FFF on the left side (frame 3).
- Each waveform is 8-aligned and followed by at least 64 zero bytes.

## Hand anchor rows (research R-EXACT, asserted by `--selftest-anchors`)

| Row | Inputs | Arithmetic | Result |
|-----|--------|------------|--------|
| H1 | sample 0x2000, x 0x3000 | 2 * 8192 * 12288 + 32768 = 201,359,360; >> 16 | 0x0C00 (3072) |
| H1b | sample 0x2000, x 0x1000 | 2 * 8192 * 4096 + 32768 = 67,141,632; >> 16 | 0x0400 (1024) |
| H2 | sample 3, x 0x4000 | 2 * 3 * 16384 + 32768 = 131,072; >> 16 | 2 (1.5 rounds up) |
| H3 | sample -3, x 0x4000 | -98,304 + 32,768 = -65,536; >> 16 | -1 (-1.5 rounds toward zero) |
| H4 | byte 0x40 (0x4000), x 0x3000 | 2 * 16384 * 12288 + 32768 = 402,685,952; >> 16 | 0x1800; byte 0xC0 gives -0x1800 |
| H5 | two lanes, sample 0x7FFF, x 0x7FFE | each 2 * 32767 * 32766 + 32768 = 2,147,319,812, >> 16 = 0x7FFD; 0x7FFD + 0x7FFD = 0xFFFA | -6 (wrapped, not saturated) |
| H6 | x0 = 0, chvol 0x3000 | `(x * 0xE076 + 0x3000 * 0x1F8A) >> 16` repeated | 1513, 2840, 4003, 5023 (model anchor only) |
| H7 | volume 0x6000, global 0x8000 | 0x6000 * 0x8000 = 0x30000000; >> 16 | 0x3000; volume 0x2000 gives 0x1000 |
| joint rounding | two channels in one lane, sample 3, x 0x4000 | (2 * (3 * 16384 + 3 * 16384) + 32768) >> 16 | 3, where per-channel rounding would give 2 + 2 = 4 |

## Hand-derived rows of the expected file

`>> 16` is a floor shift. Lanes of unconfigured channels and of zero samples are zero; the fold is the
16-bit sum of the lanes.

| Row | Command, frame | Arithmetic | Left, right |
|-----|----------------|------------|-------------|
| A1-F0 | A1, frame 0 | channel 0 sample 0x2000: left H1 = 0x0C00; right 2 * 8192 * 16384 + 32768 = 268,468,224, >> 16 = 0x1000 | 0x0C00, 0x1000 |
| A1-F1 | A1, frame 1 | sample 3: left 2 * 3 * 12288 + 32768 = 106,496, >> 16 = 1; right H2 = 2 | 0x0001, 0x0002 |
| A1-F2 | A1, frame 2 | sample -3: left -73,728 + 32,768 = -40,960, >> 16 = -1; right H3 = -1 | 0xFFFF, 0xFFFF |
| A1-F3 | A1, frame 3 | sample 0x7FFF: left 2 * 32767 * 12288 + 32768 = 805,314,560, >> 16 = 0x3000; right 2 * 32767 * 16384 + 32768 = 2^30, >> 16 = 0x4000 | 0x3000, 0x4000 |
| A2-F3 | A2, frame 3 | left lanes: channel 0 0x3000; channel 1 byte 0x7F (0x7F00): 2 * 32512 * 12288 + 32768 = 799,047,680, >> 16 = 0x2FA0; channel 2 0x7FFF with x 0x7FFE: 0x7FFD (H5). 0x3000 + 0x2FA0 + 0x7FFD = 0xDF9D, which wraps (the wrap row). Right: channel 0 0x4000, channel 1 0, channel 2 2 * 32767 * 8192 + 32768 = 536,887,296, >> 16 = 0x2000; sum 0x6000 | 0xDF9D, 0x6000 |
| A2-F4 | A2, frame 4 | channels 0 and 2 sample 0; channel 1 byte 0x40: left H4 = 0x1800, right volume 0 gives (0 + 32768) >> 16 = 0 | 0x1800, 0x0000 |
| A2-F5 | A2, frame 5 | as A2-F4 with byte 0xC0: left -0x1800 | 0xE800, 0x0000 |
| A2U-F3, A2U-F4, A2U-F5 | A2U, frames 3, 4, 5 | the same arithmetic as A2-F3 to A2-F5 (same inputs; the filter is at its fixed point in every group) | as A2 |
| A3-F4, A3-F5 | A3, frames 4 and 5 | channels 0, 2 and 3 to 7 sample 0, channel 8 volume 0; lane 1 is channel 1 alone (channels 9, 17 and 25 are empty), so H4 again | 0x1800, 0x0000 and 0xE800, 0x0000 |

Positions stored back (all hand-derived, `start + 40 * step`):

| Command | Channel positions after the command |
|---------|-------------------------------------|
| A1 | channel 0: 40 * 0x2000 = 0x00050000 |
| A2, A2U | channels 0, 2: 0x00050000; channel 1: 40 * 0x1000 = 0x00028000 |
| A2B | channels 0, 2: 0x00050000 + 0x00050000 = 0x000A0000; channel 1: 0x00050000 |
| A3 | 16-bit channels 0, 2, 3, 5, 7, 8: 0x00050000; 8-bit channels 1, 4, 6: 0x00028000 |

No position reaches its waveform length before a test (A2B's last call starts at 72 samples, below 80), so
no end-of-waveform branch is taken in this plan's sets.

Other hand-derived rows:

- OUTU word before (`0x00110800`): the authored neighbor `0x5AA55AA5`, read and written back unchanged by the
  unaligned first call. The word after (`0x001108A4`) is a model row: frame 8 of A2U (rule 7 above).
- Filter state after the last command (DMEM 0x250 and 0x290): equal to the patched effective volumes, by the
  fixed point `(c * 0xE076 + c * 0x1F8A) >> 16 = (c * 0x10000) >> 16 = c`.
- Packet metadata of each played buffer, in order OUT0, OUT1, OUT2, OUT3 (commands A1, A2, A2B, A3): byte
  length 160, frames 160 / 4 = 40, two channels, 16 bits per sample, encoding s16be, rate numerator
  48,681,812 and denominator DACRATE + 1 = 4224. The packet bytes (model rows) equal the RDRAM output of the
  command that filled the buffer. Tick fields are not expectations.
- MI AI pending (bit 0x04, the guest stores `MI_INTR & 0x04`) and AI status (`& 0xC0000000`) at the eleven
  observation points of the schedule below, for the v1.3 family (AUD-05 start interrupt) and for an earlier
  id (the Phase 8 falling-edge rule):

| Index | Point | MI AI, family | MI AI, earlier id | AI status |
|-------|-------|---------------|-------------------|-----------|
| 0 | after AI_LEN of OUT0 (start from idle) | 4 | 0 | 0x40000000 |
| 1 | after AI_LEN of OUT1 (queued behind OUT0) | 4 | 0 | 0xC0000000 |
| 2 | after the not-full wait (OUT0 done, OUT1 promoted) | 4 | 4 | 0x40000000 |
| 3 | after the AI_STATUS acknowledge | 0 | 0 | 0x40000000 |
| 4 | after AI_LEN of OUT2 (queued behind OUT1) | 0 | 0 | 0xC0000000 |
| 5 | after the not-full wait (OUT1 done, OUT2 promoted) | 4 | 4 | 0x40000000 |
| 6 | after the AI_STATUS acknowledge | 0 | 0 | 0x40000000 |
| 7 | after AI_LEN of OUT3 (queued behind OUT2) | 0 | 0 | 0xC0000000 |
| 8 | after the not-full wait (OUT2 done, OUT3 promoted) | 4 | 4 | 0x40000000 |
| 9 | after the AI_STATUS acknowledge | 0 | 0 | 0x40000000 |
| 10 | after the idle wait (OUT3 done, completion into idle) | 0 | 0 | 0x00000000 |

Rows 0 and 1 are the AUD-05 rows: on the family the start from idle raises (`docs/spec/audio-start-interrupt-cases.md`)
and nothing acknowledges it before row 1; on an earlier id neither the start nor the queueing raises. Rows 2,
5 and 8 are the promotion raise of every id (two descriptors to one). Row 10 is a single completion into
idle, which raises on no id. These rows assume each mixing command finishes within the authored budget
below, so OUT0 is still playing at row 1 and each queued buffer is behind an active one.

## Guest schedule

1. Copy the kernel text and data, the overlay data and text (from the embedded segments) and the authored
   tables to RDRAM; build the state image (Phase 13 patches plus the table entry and id map); patch the
   overlay header and the filter state; fill each output region with `0xC3C3C3C3` and write the OUTU
   neighbors `0x5AA55AA5` (before) and `0xA55AA55A` (after); zero-fill each waveform stride and copy the
   waveforms; write the settings blocks S1, S2, S2U and S3.
2. Boot the kernel exactly as Phase 13 does (halt, SP_PC 0, four DMAs, start, wait for the idle PC 0x018).
3. A1 into OUT0, flush, wait for the syncpoint and the idle PC, record, clear the syncpoint.
4. AI_DACRATE, AI_BITRATE, AI_CONTROL = 1; AI_DRAM_ADDR = OUT0, AI_LEN = 160; observation 0. Not acknowledged.
5. A2 into OUT1 (the RSP mixes while OUT0 plays); sync.
6. AI_DRAM_ADDR = OUT1, AI_LEN = 160 (queued behind OUT0); observation 1.
7. A2B into OUT2; sync. This is the required overlap interval: the RSP mixes, with SP DMA in flight, while
   AI holds two descriptors and MI AI pending is still set (on the family).
8. Poll AI status until not full; observation 2; acknowledge; observation 3; AI_DRAM_ADDR = OUT2,
   AI_LEN = 160; observation 4.
9. A3 into OUT3; sync. Poll until not full; observation 5; acknowledge; observation 6; queue OUT3;
   observation 7.
10. A2U into OUTU; sync. Poll until not full; observation 8; acknowledge; observation 9.
11. Poll AI status until idle (busy clear); observation 10; copy the DMEM filter state; completion break.

After every sync the guest copies the nine position words of the command's settings block into its results
block. Every wait is bounded; a bound that runs out stores a distinct timeout marker and jumps to the
completion break. The guest never queues a buffer whose command has not synced and never reads a value from
the emulator to decide what to write.

Timing derivation (hand-derived, for the schedule only, not an expectation of any tick): one frame lasts
`62,500,000 * 4224 / 48,681,812 = 5,422.97` guest ticks on average, so a 40-frame buffer plays for about
216,919 ticks. The authored budget of one mixing command is 50,000 ticks, and `216,919 >= 4 * 50,000`. The
budget is an authored assumption that plan 14-03 observes; if a command exceeds it, the observation rows show
it and the case is triaged, never tuned.

## Limits

- A3 uses a silent ninth channel: it proves the large mixer core is selected and runs; VMACF alignment is not proven (the vendor guide is not fetched in this phase; a later source settles it in a new numbered plan)
- The active-PC IMEM overwrite is excluded (`ACTIVE_IMEM_WRITE`); the overlay text load lands at IMEM 0x288
  and above while the kernel runs below it.
- SP DMA arbitration is software policy (`sp-dma-beat-priority-v1`); SP DMA register read-back is not modelled.
- The 8 KiB AI address carry is not modelled; the buffers avoid the condition.
- VADPCM and stereo-flag waveforms refuse or are excluded.
- The runner raw-capture bundle is not used for the mixer (it needs both streams and is bound to the Phase 8
  audio profile); the observer packet API is the capture.
- Runner state import is state 25 only.
- The accumulator reset assumption above; the authored command budget above.
