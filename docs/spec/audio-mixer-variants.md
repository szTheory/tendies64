# Mixer to the audio interface: resampling variants (AUD-04, plan 14-07)

Status: authored in Phase 14 plan 07, before any variant guest path, builder target, ROM or emulator run of
the variants existed. Trailing and cuttable: nothing else depends on it, and the base named set of
`docs/spec/audio-mixer-cases.md`, its ROM identity, expected file, pins, the VER-07 test and the PERF-01 pins
do not move. Claim wording, exactly:

unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest

Nothing is claimed about libdragon software, games, audio quality, accuracy or hardware compatibility.
Evidence tier: authored-scope software interface. The label vocabulary (hand-derived, model, cited rule,
software policy, regression pin) is the one of `docs/spec/audio-mixer-cases.md`.

The expectation is `fixtures/qmix/qmix_variants.py`, which imports the base model
`fixtures/qmix/qmix_model.py` unchanged and reads only its own authored include
`fixtures/qmix/qmix_variants.inc` (the base layout and volume table come through the imported model), plus
the literal file `fixtures/qmix/qmix_variants.expected.json` it emits and the hand rows below. The four files
are committed alone (the "Mixer variants expectations commit", recorded in `docs/evidence/phase13-bases.txt`)
before the variant path of the guest or the variant builder target exists. No number in this document, the
variant module or the variant expected file comes from an emulator run.

## Sources

- The resampling description of the pinned mixer source (pin `98154dafd5ac50e74ee09a5de1035d24a53f54f0`),
  read locally in the ignored corpus directory, nothing reproduced: point sampling with a fixed-point step,
  the 64-byte sample window fetched from the position aligned down to 8 bytes, the end-of-waveform test
  (`pos >= length`) before each window fetch, and the repeated subtraction of the loop length until the
  position is below the length. Research C2 (14-RESEARCH.md): a 16-bit channel reads halfword `pos >> 13`,
  an 8-bit channel byte `pos >> 12`, and length and loop length use the same byte units.
- The base contract of `docs/spec/audio-mixer-cases.md` (mixing rules 1 to 7, the AI programming, the
  safe-input rules, the observation table), unchanged. The base model already implements any step, the end
  of the waveform and loop subtraction; this plan adds sets in its own files and edits no model line.

## Variant sets

Four commands, 40 frames each (calls of 32 and 8 frames), global volume 0x8000, the base 32-entry volume
table in every settings block and the base patched filter state (the filter stays at its fixed point).
Each command has two channels, so the small mixer core runs: slot 0 is 16-bit (volume table entry 0: left
0x6000, effective 0x3000; right 0x8000, effective 0x4000) and slot 1 is 8-bit (entry 1: left 0x6000,
effective 0x3000; right 0, hard panned left). Each command has its own settings block and writes one of the
four base output buffers; all four buffers are played.

| Set | Command | 16-bit step | 8-bit step | Settings | Output |
|-----|---------|-------------|------------|----------|--------|
| QMIX-V05, step 0.5 | V05 | 0x1000 | 0x0800 | S1 `0x00102000` | OUT0 `0x00110000` |
| QMIX-V20, step 2.0 | V20 | 0x4000 | 0x2000 | S2 `0x00102400` | OUT1 `0x00110200` |
| QMIX-V125, step 1.25 | V125 | 0x2800 | 0x1400 | S2U `0x00102800` | OUT2 `0x00110400` |
| QMIX-VLP, looping | VLP | 0x2000 (1.0) | 0x2000 (2.0) | S3 `0x00102C00` | OUT3 `0x00110600` |

Step constants (research C2 units): step 1.0 is `0x2000` for 16-bit and `0x1000` for 8-bit, so step 0.5 is
`0x2000 / 2 = 0x1000` and `0x1000 / 2 = 0x0800`, step 2.0 is `2 * 0x2000 = 0x4000` and `2 * 0x1000 = 0x2000`,
and step 1.25 is `0x2000 * 5 / 4 = 0x2800` and `0x1000 * 5 / 4 = 0x1400`.

Channels (waveform `2 * command + slot` at `0x00106000 + 0x100 * index`, each stride zero-filled first):

| Command, slot | Address | Data bytes | Length | Loop length | Samples needed |
|---------------|---------|------------|--------|-------------|----------------|
| V05, 0 (16-bit) | 0x00106000 | 40 | 0x00028000 (40 bytes) | 0 | 20 (40 * 0.5) |
| V05, 1 (8-bit) | 0x00106100 | 20 | 0x00014000 (20 bytes) | 0 | 20 |
| V20, 0 (16-bit) | 0x00106200 | 160 | 0x000A0000 (160 bytes) | 0 | 80 (40 * 2) |
| V20, 1 (8-bit) | 0x00106300 | 80 | 0x00050000 (80 bytes) | 0 | 80 |
| V125, 0 (16-bit) | 0x00106400 | 100 | 0x00064000 (100 bytes) | 0 | 49 (last index 48) |
| V125, 1 (8-bit) | 0x00106500 | 52 | 0x00034000 (52 bytes) | 0 | 49 |
| VLP, 0 (16-bit) | 0x00106600 | 88 = 24 + 64 | 0x00018000 (24 bytes, 12 samples) | 0x00010000 (16 bytes, 8 samples) | loop |
| VLP, 1 (8-bit) | 0x00106700 | 84 = 20 + 64 | 0x00014000 (20 bytes) | 0x0000C000 (12 bytes) | loop |

A looping waveform's data is its length followed by 64 authored continuation bytes, byte `length + i` equal
to byte `length - loop + (i mod loop)`. The reason is the cited window rule: the mixer reads its 64-byte
window as it is and applies the loop only when the position leaves the window, so the bytes after the
length are read before the wrap. With the continuation, the output is a seamless loop, which gives the
hand rule below; without it the frames past the length would read whatever follows the waveform.

Excluded and written down, as in the base: compressed (VADPCM) waveforms, stereo-flag waveforms, any claim
about the audible quality of the output, and reaching the end of a non-looping waveform (every non-looping
channel has `40 * step <= length`).

### Safe-input rules (checked by `--selftest`, case variant-rules and safe-inputs)

- The base volume rules hold for slots 0 and 1 (`volume * global` below 2^31, effective volume at most 0x7FFE).
- In the last frame of every 8-frame group (frames 7, 15, 23, 31 and 39) the slot 0 channel, the only one
  with a nonzero right volume, has a non-negative sample: V05 indices 3, 7, 11, 15, 19; V20 indices 14, 30,
  46, 62, 78; V125 indices 8, 18, 28, 38, 48; VLP sample 7 (frames 7, 15, 23, 31 and 39 read 7, 7, 7, 7, 7).
- Every waveform is 8-aligned, a word multiple, and followed by at least 64 zero bytes in its stride.
- Non-looping channels: length = data bytes << 12, and `40 * step <= length`, so no end is reached.
- Looping channels: whole-byte length and loop length (even for 16-bit), loop length at most the length,
  data bytes = length + 64, and the continuation rule above.
- The outputs are the base OUT0 to OUT3, 8-aligned and away from the 8 KiB carry condition; no region overlaps.

## Hand anchor rows (asserted by `--selftest`)

### Sample index sequences

For a non-looping channel frame `k` reads sample `floor(k * step_samples)`:

| Command | Rule | First ten indices (both slots) | Last frame |
|---------|------|-------------------------------|------------|
| V05 | `floor(k / 2)` (`k * 0x1000 >> 13`, `k * 0x0800 >> 12`) | 0, 0, 1, 1, 2, 2, 3, 3, 4, 4 | frame 39 reads 19 |
| V20 | `2 * k` (`k * 0x4000 >> 13`, `k * 0x2000 >> 12`); odd samples are never read | 0, 2, 4, 6, 8, 10, 12, 14, 16, 18 | frame 39 reads 78 |
| V125 | `floor(5 * k / 4)` (`k * 0x2800 >> 13`, `k * 0x1400 >> 12`) | 0, 1, 2, 3, 5, 6, 7, 8, 10, 11 | frame 39 reads 48 |

The selftest compares, for all 40 frames of both slots, the sample the base model's `update_and_fetch`
supplies with the authored sample at the hand index.

Window refetch with an odd lead (V125, slot 0): frame 25 is at `25 * 0x2800 = 0x0003E800`, below the first
window's end `64 << 12 = 0x00040000`; frame 26 is at `26 * 0x2800 = 0x00041000`, byte 65, so the second window
is fetched from byte 64 with the sample one byte into its 8-byte line, and frame 26 reads halfword
`0x00041000 >> 13 = 32`.

### The loop wrap (VLP)

Hand rule: frame `k` of a looping channel reads `n = k * samples_per_frame` when `n < length`, else
`length - loop + ((n - length) mod loop)`.

- Slot 0 (16-bit, 12 samples, loop 8 from sample 4, one sample per frame): frames 0 to 11 read 0 to 11;
  frame 12 reads `12 - 8 + 0 = 4`, frame 19 reads 11, frame 20 reads 4, frame 30 reads `4 + (18 mod 8) = 6`,
  frame 32 reads `4 + (20 mod 8) = 8`, frame 35 reads 11, frame 36 reads `4 + (24 mod 8) = 4`, frame 39 reads 7.
- Slot 1 (8-bit, 20 bytes, loop 12 from byte 8, two bytes per frame): frame 9 reads 18; frame 10 reads
  `20 - 12 + 0 = 8`, frame 11 reads 10, frame 15 reads 18, frame 16 reads 8, frame 30 reads `8 + (40 mod 12) = 12`,
  frame 31 reads 14, frame 32 reads 16, frame 36 reads `8 + (52 mod 12) = 12`, frame 39 reads 18.
- Window mechanics (model): the first call reads all 32 frames from the window at byte 0 (slot 0: 32 * 2 = 64
  bytes; slot 1: 32 * 2 = 64 bytes), so both positions after call 1 are `0x00040000`, past the lengths; no
  wrap happens inside the call. At the start of call 2 the end test subtracts the loop length: slot 0
  `0x00040000 - 3 * 0x00010000 = 0x00010000` (after two subtractions `0x00020000` is still at least
  `0x00018000`); slot 1 `0x00040000 - 4 * 0x0000C000 = 0x00010000` (after three, `0x0001C000` is still at least
  `0x00014000`). Both second windows are fetched from byte 16.
- Positions after the command: `0x00010000 + 8 * 0x2000 = 0x00020000` for both slots, again past the lengths:
  the wrap is deferred to the next fetch.
- The selftest also zeroes the continuation bytes and shows that frame 10 of slot 1 (byte 20) and frame 12
  of slot 0 (halfword 12) change while frames 0 to 9 do not: the window is read as it is.

### Positions stored back

| Command | Slot 0 (16-bit) | Slot 1 (8-bit) |
|---------|-----------------|----------------|
| V05 | `40 * 0x1000 = 0x00028000` | `40 * 0x0800 = 0x00014000` |
| V20 | `40 * 0x4000 = 0x000A0000` | `40 * 0x2000 = 0x00050000` |
| V125 | `40 * 0x2800 = 0x00064000` | `40 * 0x1400 = 0x00032000` |
| VLP | `0x00020000` (loop wrap above) | `0x00020000` (loop wrap above) |

## Hand-derived rows of the expected file

Arithmetic of `docs/spec/audio-mixer-cases.md` (H1, H2, H3, H4 and A1-F3); left is lane 0 (slot 0, x 0x3000)
plus lane 1 (slot 1, x 0x3000) folded as a 16-bit sum; right is lane 0 only (x 0x4000; slot 1 has x 0, which
gives `(0 + 32768) >> 16 = 0`).

| Row | Command, frame | Arithmetic | Left, right |
|-----|----------------|------------|-------------|
| V05-F0 | V05, frame 0 | slot 0 sample 0 = 0x2000: left H1 0x0C00, right 0x1000 (A1-F0); slot 1 byte 0 = 0x40: left H4 0x1800; 0x0C00 + 0x1800 = 0x2400 | 0x2400, 0x1000 |
| V05-F1 | V05, frame 1 | `1 * 0x1000 >> 13 = 0` and `1 * 0x0800 >> 12 = 0`: the same samples as frame 0 | 0x2400, 0x1000 |
| V05-F2 | V05, frame 2 | index 1: slot 0 sample 3 gives left 1 and right H2 = 2; slot 1 byte 0x00 gives 0 | 0x0001, 0x0002 |
| V05-F4 | V05, frame 4 | index 2: slot 0 sample -3 gives left -1 and right H3 = -1; slot 1 byte 0x00 | 0xFFFF, 0xFFFF |
| V20-F0 | V20, frame 0 | as V05-F0 (slot 0 sample 0 = 0x2000, slot 1 byte 0 = 0x40) | 0x2400, 0x1000 |
| V20-F1 | V20, frame 1 | index 2 (sample 1, -29999, and byte 1, 0x7F, are skipped): slot 0 sample 3, slot 1 byte 0x00, as V05-F2 | 0x0001, 0x0002 |
| V125-F26 | V125, frame 26 | index 32 after the refetch with lead 1: slot 0 sample 0x2000 (left 0x0C00, right 0x1000); slot 1 byte 0xC0 (left -0x1800); 0x0C00 - 0x1800 = -0x0C00 = 0xF400 | 0xF400, 0x1000 |
| VLP-F12 | VLP, frame 12 | slot 0 index 4 (continuation halfword 12) = 0x7FFF: left 0x3000, right 0x4000 (A1-F3); slot 1 index 12 (byte 24, a continuation byte) = 0x40: left 0x1800; 0x3000 + 0x1800 = 0x4800 | 0x4800, 0x4000 |
| VLP-F36 | VLP, frame 36 | after the wrap: slot 0 index 4 (halfword 12 of the window at byte 16, a continuation halfword) and slot 1 index 12 (byte 24): the same values as VLP-F12 | 0x4800, 0x4000 |

Other hand-derived rows:

- Filter state after the last command (DMEM 0x250 and 0x290): the patched effective volumes, by the fixed
  point of `docs/spec/audio-mixer-cases.md`.
- The OUTU region (`0x00110804`, 160 bytes) keeps the authored fill `0xC3C3C3C3` and the neighbor words
  `0x5AA55AA5` (before) and `0xA55AA55A` (after): no variant command writes it.
- Packet metadata of each played buffer, in order OUT0, OUT1, OUT2, OUT3 (commands V05, V20, V125, VLP):
  byte length 160, 40 frames, two channels, 16 bits per sample, s16be, rate 48,681,812 / 4224. The packet
  bytes (model rows) equal the RDRAM output of the command that filled the buffer.
- The eleven MI AI and AI status observations: the table of `docs/spec/audio-mixer-cases.md` (section
  "Hand-derived rows of the expected file") holds unchanged, because the variant schedule below has the same
  submit, wait and acknowledge sequence. Row 8 now follows the queueing of OUT3 directly (there is no fifth
  command), so it still waits for OUT2 to finish and OUT3 to be promoted.
- The results block variant word (`R_VARIANT`) is 2 (`MV_VARIANT_ID`), distinct from the accepted ROM's 0 and
  the wrong-sample control's 1.

## Guest schedule for the variant ROM (`QMIX_VARIANTS`, ROM phase14-qmix-variants-s32k)

1. As base step 1, except that the waveforms are the eight variant waveforms (each stride at
   `0x00106000 + 0x100 * index` zero-filled, then copied) and the settings blocks S1, S2, S2U and S3 each
   get the base volume table and the two records of their command (position 0, step, length, loop length,
   address, flags). The base waveforms are not copied. The output regions, the OUTU neighbors, the guest
   image copies, the state image, the overlay header and the filter-state patch are the base ones.
2. Boot the kernel exactly as the base guest does.
3. V05 into OUT0; sync; record.
4. AI_DACRATE, AI_BITRATE, AI_CONTROL = 1; queue OUT0; observation 0.
5. V20 into OUT1; sync. 6. Queue OUT1; observation 1.
7. V125 into OUT2; sync. 8. Not full; observation 2; acknowledge; observation 3; queue OUT2; observation 4.
9. VLP into OUT3; sync. Not full; observation 5; acknowledge; observation 6; queue OUT3; observation 7.
10. Not full; observation 8; acknowledge; observation 9.
11. Idle; observation 10; copy the DMEM filter state; completion break.

After every sync the guest copies the nine position words of the command's settings block into its results
block (only slots 0 and 1 are configured; the other words stay 0). Every wait is bounded with the base timeout
markers. The base ROMs assemble without `QMIX_VARIANTS` and stay byte-identical.

## Limits

- The base limits of `docs/spec/audio-mixer-cases.md` apply unchanged.
- The variants exercise the small mixer core only (two channels per command); the large core is covered by
  the base A3 only.
- The end of a non-looping waveform (silence after the length) is not exercised; every non-looping channel
  stops at or before its length.
- The looping waveforms carry authored continuation bytes after the length; a loop without them is not
  claimed. Positions start at 0; a nonzero start position is not exercised.
