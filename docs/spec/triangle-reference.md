# VID-10 triangle reference: rational model, hand rows, written tolerance and guard band

Status: expectations for VID-10 (plan 15-08), committed alone together with `fixtures/qtri/qtri.expected.json`
before any guest exists. The model `fixtures/qtri/qtri_model.py` and the layout include
`fixtures/qtri/qtri_layout.inc` were committed before this file. No value here comes from an emulator run,
a renderer, a digest, upstream bytes or a core helper. Plan 15-09 runs the triangle; this plan runs nothing.

Claim wording, the only form used for this work:

unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest

Nothing is claimed about libdragon software, games, accuracy or hardware compatibility.

## Scope

- **Profile.** `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k` (provisional v1.3 family id, descriptor 14,
  machine model 22, state 27). The four descriptor 14 ids are behaviour-identical copies of the si-v2 ids
  plus the v1.3 family policies (`docs/spec/api.md`, written exception for provisional ids).
- **Raster version of the family.** The si-v2 ids are the descriptor 12 composite family plus the V7 depth
  policy (`docs/spec/rdp.md`, section "V7 depth policy"), which keeps the V6 blender, the V5 combiner, the V4
  texture sampling and the V3 edge and shade paths. So the family RDP is the V3 to V7 raster.
- **What `docs/spec/rdp.md` says about triangle opcodes** (section on the 0x08 to 0x0f layouts):
  - V3 renders edge-only 0x08 and edge-plus-shade 0x0c.
  - V4 adds edge-plus-texture 0x0a and edge-plus-shade-plus-texture 0x0e.
  - On V3 and V4 the four Z-bearing variants (0x09, 0x0b, 0x0d, 0x0f) are refused. The V7 depth section
    accepts them on the depth profiles, the si-v2 ids and therefore this family. The minimum leaves Z out
    anyway: the requirement asks for one triangle, and Z needs a depth image and a depth mode.
  - Edge-only triangles are primitive-colour operations and cannot render in fill cycle. The renderer needs
    one-cycle mode and never borrows the fill or copy path (fill and copy cycle triangles are refused).
  - V5 needs a latched SetCombine before any triangle (section "Color combiner profile and software
    policy").
- **The minimum.** One flat edge-only 0x08 packet assembled by the overlay's triangle command from three
  triangle-data commands. One-cycle mode with both dither selects disabled. A latched SetCombine that
  selects the primitive colour in both cycles. SetPrimColor `0x00FF00FF`. A cleared 16 by 16 RGBA16 target.
  One SyncFull.
- **Not attempted here.** The shaded triangle is a stretch inside plan 15-09 only, and only if the flat case
  has passed. The textured triangle is not attempted (decision 5).

## Sources and labels

- **Cited layout (primary, as recorded).** `docs/spec/rdp.md` cites SGI's RDP command summary, tables 12 to
  15, and patent 6,556,197, figures 65 to 76. The field positions are in the Phase 7 raw contract word table:
  - W0: command bits 61..56, lft bit 55, level 53..51, tile 50..48, YL 45..32, YM 29..16, YH 13..0, each Y
    14-bit s11.2.
  - W1: XL integer and fraction halves, then DxLDy.
  - W2: XH, then DxHDy.
  - W3: XM, then DxMDy.
- **Signed encoding (software policy).** The primary sources do not state the signed encoding of the X and
  slope pairs. D-11 joins each pair as a signed 32-bit two's-complement Q16 value and reads Y as 14-bit
  two's complement over four (`docs/spec/rdp.md`). The model uses the same policy.
- **Secondary text.** n64brew "Reality Display Processor/Interface", oldid 5765, revision timestamp
  2026-01-08T19:44:28Z. Its page.wikitext SHA-256 is
  `b401db1798f625f41f94c8af7ae381dad265dc04bb002d9e6fda4b854d251678`, checked again against the saved copy
  for this plan. It describes RSP-generated commands sent through RDRAM buffers with incremental DPC
  transfers (the path the overlay uses). It has no triangle field layout, so no packet value here rests on
  it.
- **Coverage rule (the core's own policy).** `docs/spec/rdp.md` states it as Tendies64 raster policy, not a
  vendor fact:
  - 16 samples per pixel at X and Y offsets 1/8, 3/8, 5/8 and 7/8;
  - Y half-open `[YH, YL)`;
  - X left-inclusive and right-exclusive;
  - a pixel is written when at least one sample is covered.
- **Colour packing (software policy).** RGBA5551 is the top five bits of R, G and B, with alpha one at 128
  or above (`docs/spec/rdp.md`, shade packing). With both dither selects disabled, the V6 rules add zero
  bias and compare alpha against 128.
- **Protocol facts from the pinned overlay source.** These were read locally at the pin and are
  paraphrased, not copied: the triangle-data slot encoding, the triangle flags word, the clip byte and the
  register flow of the reciprocal routine. They are labelled authored when they become an input word, and
  derived when they enter the error analysis.
- **Labels used below.** cited (primary or secondary), derived, authored literal, software policy
  (unqualified against hardware), model, hand-derived.

## Authored inputs (the guest's words; `fixtures/qtri/qtri_layout.inc`)

| Input | Value | Label |
|---|---|---|
| Vertex A (slot 1) | X 32, Y 0 quarter pixels: pixel (8, 0); word `0x00200000` | authored literal (research R-7) |
| Vertex B (slot 2) | X 0, Y 16: pixel (0, 4); word `0x00000010` | authored literal |
| Vertex C (slot 3) | X 32, Y 32: pixel (8, 8); word `0x00200020` | authored literal |
| Triangle-data word 0 | `0xDF000000` plus the slot field 0x000, 0x020 or 0x040 | authored from the pinned handler |
| Vertex words 2 to 6 | Z word 0 (clip byte 0), RGBA 0, S/T 0, W 0, INV_W 0 | authored literal |
| Triangle word | `0xDE000800` | authored from the pinned handler |
| SetOtherModes | `0xEF0000F0 00000000` (one-cycle, RGB and alpha dither select 3) | authored literal |
| SetCombine | `0xFCFFFFFF FFFDF6FB` | derived from the Phase 7 selector table |
| SetPrimColor | `0xFA000000 00FF00FF` | authored literal |
| Target | 16 by 16 RGBA16 at `0x00110000`, cleared to `0x0001` | authored literal |

How the authored words follow from the pinned overlay source (protocol facts, paraphrased):
- **Slot field.** The triangle-data handler stores its words 1 to 6 at the first vertex slot plus the
  low 12 bits of its word 0. The three slots are 32 bytes apart (DMEM 0x390, 0x3B0, 0x3D0; the builder
  cross-checks them against nm), so the slot fields are 0x000, 0x020 and 0x040.
- **Bytes 6 and 7 of the Z word.** The handler forces byte 7 (the trivial-reject byte) to `0xFF`, so the
  routine never culls on it. The routine sends a triangle with a nonzero low six bits in byte 6 (the clip
  byte) to its clipping exit, so byte 6 is zero.
- **Triangle word.** The triangle handler sends the three slots in order with culling disabled. The low 16
  bits of its word become the high half of RDP word 0: raw opcode 0x08 (edge only), tile 0. The routine ORs
  in the left flag (bit 7 of that half) and the mode level bits. The level bits come from the cached mode
  byte, which the SetOtherModes handler clears, so they are 0.
- **SetCombine.** RGB (A, B, C, D) = (15, 15, 31, 3) and alpha (A, B, C, D) = (7, 7, 7, 3) in both cycles:
  zero minus zero, times zero, plus primitive. The fields sit at the Phase 7 raw contract positions (SGI
  table 19).

## The left flag (derived) and a recorded conflict

- **The model's rule.** The flag is 1 when the middle vertex lies right of the major edge H, which makes H
  the left end of every span. In quarter pixels, with H = V3 - V1 and M = V2 - V1 after sorting by Y,
  cross = MX * HY - HX * MY, and lft = 1 when cross > 0.
- **The pinned routine (derived, paraphrased).** It forms the same cross product in lane 0, reads its high
  slice under rule A1 of `docs/spec/rsp-family-accumulator-cases.md`, and sets the flag when the value is
  not negative. Hand check A2 of that document gives cross = -1024 and flag 0 for this triangle.
- **Recorded conflict (finding, not a correction).** The Phase 7 raw contract word table reads "lft=0 means
  left-major; lft=1 means right-major". Its 0x0a witness sets lft = 1 on a triangle whose major edge is on
  the right. That reading is the opposite of the routine's.
  - The model follows the routine, because the packet layer compares the bit the routine emits.
  - This plan does not examine whether the core's raster follows the Phase 7 reading: the model is never
    derived from the core.
  - If the core does follow it, plan 15-09's pixel layer is expected to fail: no pixel, or the complement
    span. That is triage under decision 5 for a numbered fix plan. Neither the model nor the tolerance
    changes because of it.

## Model words for the guest triangle (derived from the cited layout)

1. **Sort by Y.** V1 = A (32, 0), V2 = B (0, 16), V3 = C (32, 32). All Y are whole pixels and distinct,
   which is the model's scope.
2. **Edge vectors.** H = (0, 32), M = (-32, 16), L = (32, 16). cross = (-32)(32) - (0)(16) = -1024 < 0,
   so lft = 0.
3. **Y fields (s11.2).** YL = 32 (`0x0020`, 8.0), YM = 16 (`0x0010`, 4.0), YH = 0 (`0x0000`).
4. **X fields.** XH = XM = X1 / 4 = 8.0, given at YH. XL = X2 / 4 = 0.0, given at YM. Q16:
   `0x00080000`, `0x00080000`, `0x00000000`.
5. **Inverse slopes.** DxHDy = 0 / 32 = 0; DxMDy = -32 / 16 = -2 (`0xFFFE0000`); DxLDy = 32 / 16 = +2
   (`0x00020000`).
6. **Packet.**
   - W0 = `0x0800002000100000`
   - W1 = `0x0000000000020000`
   - W2 = `0x0008000000000000`
   - W3 = `0x00080000FFFE0000`

## Hand-derived anchor rows (`qtri_model.py --selftest-anchors`)

Each row was derived by hand from the cited layout and the coverage rule above, then written into the model
as a literal. In every pixel table below, "row y" lists the written X.

**Row 1: the unit-square-aligned R-7 triangle.** A = (32, 0), B = (0, 16), C = (32, 32).
- Words: as in the section above.
- Spans: for 0 <= y < 4 the span is `[8 - 2y, 8)`; for 4 <= y < 8 it is `[2(y - 4), 8)`.
- At the sample height of each row that reaches furthest left (7/8 above the middle vertex, 1/8 below it),
  the left end is 6.25, 4.25, 2.25 and 0.25 in rows 0 to 3, and 0.25, 2.25, 4.25 and 6.25 in rows 4 to 7.
- The first sample X at or right of 6.25 is 6.375 (pixel 6); for 4.25 it is pixel 4, for 2.25 pixel 2, for
  0.25 pixel 0.
- The right end x = 8 excludes pixel 8 and beyond.
- Rows 0 to 7: {6, 7}, 4..7, 2..7, 0..7, 0..7, 2..7, 4..7, {6, 7}. 2+4+6+8+8+6+4+2 = 40 pixels. No pixel
  outside the 8 by 8 block is written in the 16 by 16 target.

**Row 2: a right triangle with exact slopes.** (8, 0), (0, 16), (32, 32): pixels (2, 0), (0, 4), (8, 8).
- Vectors: H = (24, 32), M = (-8, 16), L = (32, 16). M . L = (-8)(32) + (16)(16) = -256 + 256 = 0, so
  the right angle is at the middle vertex.
- cross = (-8)(32) - (24)(16) = -640, so lft = 0.
- Slopes: DxHDy = 24/32 = 0.75 (`0x0000C000`); DxMDy = -8/16 = -0.5 (`0xFFFF8000`); DxLDy = 32/16 = 2.
- Words: W0 `0x0800002000100000`, W1 `0x0000000000020000`, W2 `0x000200000000C000`, W3
  `0x00020000FFFF8000`.
- Spans: right end 2 + 0.75y. Left end 2 - 0.5y above y = 4 and 2(y - 4) below it. No sample lies on an
  edge: the distances are at least 1/32, 1/16 and 1/8 for H, M and L.
- Rows 0 to 7: {1, 2}, 1..3, 0..4, 0..4, 0..5, 2..6, 4..7, {6, 7}: 32 pixels. Example, row 2: at y = 2.875
  the span is [0.5625, 4.15625), so pixel 0 (sample 0.625) and pixel 4 (sample 4.125) are written.

**Row 3: the mirrored triangle (left flag 1).** (0, 0), (32, 16), (0, 32).
- H = (0, 32), M = (32, 16), L = (-32, 16). cross = (32)(32) - 0 = +1024, so lft = 1.
- Words: W0 `0x0880002000100000`, W1 `0x00080000FFFE0000` (XL 8, DxLDy -2), W2 `0x0000000000000000`, W3
  `0x0000000000020000` (XM 0, DxMDy +2).
- Pixels: the mirror of row 1, rows 0 to 7: {0, 1}, 0..3, 0..5, 0..7, 0..7, 0..5, 0..3, {0, 1}: 40 pixels.

**Further anchors.**
- **Wrong vertex** (B at (8, 16)): W1 `0x0002000000018000` (XL 2, DxLDy 1.5) and W3 `0x00080000FFFE8000`
  (DxMDy -1.5). W0 and W2 are unchanged.
- **Colour and SetCombine.** RGBA5551 of `0x00FF00FF` is (0 >> 3) << 11 | (255 >> 3) << 6 | (0 >> 3) << 1 |
  1 = `0x07C1`. The SetCombine word is `0xFCFFFFFFFFFDF6FB`.
- **Slope intervals.** DxMDy [-9, -2], DxLDy [1, 8], DxHDy [0, 0] (next section).
- **Packet position.** The overlay leaves 14 RDP words before the packet and 19 in all:
  - SetOtherModes leaves 2 (its word and the cached scissor), SetColorImage 2 (its word and SetFillColor
    from the cache), SetScissor with exclusive bounds 1;
  - the fill SetOtherModes 2, then the passthrough scissor, fill colour and clear 1 each;
  - SetOtherModes 2, SetCombine 1, SetPrimColor 1;
  - the three triangle-data commands 0, the packet 4, SyncFull 1.
  These are the handler rules of `docs/spec/rdpq-stream-cases.md`. The packet is at `0x00300070` and the
  final DPC END is `0x00300098`.
- **Least sample distance.** For the R-7 triangle, the least sample-to-boundary distance in rows 0 to 8 is
  1/8 (next sections).

The `--selftest` byte equality with `fixtures/qtri/qtri.expected.json` shows only that the model reproduces
the file it emitted. The independent evidence rests on the hand-derived anchor rows above.

## Tolerance of the packet words (written error analysis; never widened after a run)

**Notation.** One LSB of an X or slope field is 2^-16 pixel (per row for a slope). For an edge, EX and EY
are its integer X and Y extents in quarter pixels (EY > 0 after sorting). s = EX / EY is the exact inverse
slope, S* = 2^16 s its exact raw value, and S the raw value the routine emits. E = S - S* is the error in
LSB.

**The routine's arithmetic (derived from its register flow; paraphrased).**
1. **First estimate.** The divider gives a 32-bit estimate Q of the reciprocal of EY.
   - The refinement step multiplies Q by EY placed in the fraction half (that is, by EY / 2^16), and the
     routine's own note expects that product to be one half. This fixes the scale: Q is about 2^31 / EY in
     raw units.
   - Write Q = (2^31 / EY)(1 + d0).
   - **Assumption T-A1:** |d0| <= 2^-8. The estimate is a 16-bit table value. A table indexed by 9 leading
     bits quantises within about 2^-9, and the factor 2 is margin. For EY a power of two, as here, the
     estimate is much closer. T-A1 is the one input of the analysis not taken from the routine's register
     flow.
2. **T = floor(Q * EY / 2^16).** The 32 by 16 multiply chain keeps bits 16 and up and truncates the low
   partial product: T = 2^15 (1 + d0) - t1, with 0 <= t1 < 1.
3. **U = T - 2^16 - 1.** The routine adds minus one through both the fraction-half and the integer-half
   accumulate forms, which is -1.0 and one more raw unit: U = -2^15 (1 - d0) - (1 + t1).
4. **D = -4 Q.** A multiply by the 16-bit constant -4, exact: the result is held as the stored estimate
   times minus two, in the routine's own words.
5. **X1 = floor(D * U / 2^16).** A 32 by 32 multiply; only the low partial product is truncated (rule A1 and
   the extractions of `docs/spec/rsp-family-accumulator-cases.md`). This is the refinement identity
   X * (2 - R*X) with the stored estimate X / 2, plus the two truncations and the extra raw unit:
   X1 = (2^32 / EY) [1 - d0^2 + (1 + d0)(1 + t1) 2^-15] - t2, with 0 <= t2 < 1.
6. **S = floor(X1 * EX / 2^16).** The product is exact in the 48-bit accumulator, and the two vector-slice
   reads take bits 16 to 47 unclamped: S = X1 * EX / 2^16 - t3, with 0 <= t3 < 1.

**Error.** E = s * B - t3 - t2 * EX / 2^16, where B = 2 (1 + d0)(1 + t1) - 2^16 d0^2.

**Bounds of B.** With |d0| <= 2^-8 and 0 <= t1 < 1:
- Bmin = 2 (1 - 2^-8) - 2^16 * 2^-16 = 254/256 = 0.9921875 (attained);
- Bmax = 4 (1 + 2^-8) = 4.015625 (not attained).

**Bounds of E.** E is an integer, because S* is an integer for every field here.
- s > 0: s Bmin - 1 - EX/2^16 < E < s Bmax.
- s < 0: s Bmax - 1 < E < s Bmin + |EX|/2^16.
- EX = 0: S = 0 exactly (a product with zero), so E = 0.

**Domain.** For the guest, EY is 16 or 32, so no intermediate saturates:
- Q <= 2^27 (1 + 2^-8), so the integer half of D is at least -8225;
- the integer half of U is -1;
- X1 < 2^28 (1 + 2^-13), so its integer half is at most 4097;
- when the fraction half of X1 is extracted mid-chain, ACC47..16 is about -4096, inside 16 signed bits, so
  the extraction returns the exact low half;
- |X1 * EX| < 2^34, far inside 48 bits.

**Per-field tolerance (pass criterion: |observed raw - model raw| <= tolerance, in LSB of that field).**

| Field | Bound | Tolerance |
|---|---|---|
| YL, YM, YH | Copied 16-bit halves of the sorted vertex Y | exact (0) |
| lft, opcode, level, tile | From the sign of the cross product, the triangle word and the cleared mode byte | exact (0) |
| XH, XM | Formed as X1 + slope * (floor(Y1) - Y1). The top vertex Y is a whole pixel, so the product is exactly zero, and the quarter-pixel X becomes Q16 by exact shifts. | 0 LSB |
| XL | X2 converted by exact shifts | 0 LSB |
| DxHDy | EX = 0, so E = 0 | 0 LSB |
| DxMDy | EX = -32, EY = 16, s = -2: -9.03125 < E < -1.98389, so E is in [-9, -2] | 9 LSB |
| DxLDy | EX = 32, EY = 16, s = 2: 0.98389 < E < 8.03125, so E is in [1, 8] | 8 LSB |

Notes on the tolerance:
- The research's starting point of 8 LSB for every slope does not cover the derived DxMDy interval (down to
  -9), so the derived values replace it.
- The analysis predicts that DxMDy and DxLDy are never exact. The routine's slope differs from -2 and +2 by
  at least two LSB and one LSB, so an exact match there would itself be unexpected.
- Outside the guest's scope (a fractional top Y), XH and XM would carry the slope error times |fy| < 1 plus
  one LSB of truncation. That case is not used.

## Pixel layer: exact, guard band zero

- **Coefficient error cannot change a pixel.** The core rasterises from the emitted words. Within
  tolerance, a slope moves an edge by at most 9 * 2^-16 * 8 = 72 * 2^-16 < 2^-9 pixel over the eight rows
  of the triangle. XL is applied from YM, over at most four rows. Every sample lies at least 1/8 pixel from
  every decision boundary (table below), so no coverage decision can change.
- **Why the distances are odd multiples of 1/8.** In rows 0 to 7 the span ends at every sample height are
  multiples of 1/4: XH, XM and XL are whole pixels, the slopes are 0 or plus or minus 2, and the sample
  heights are odd multiples of 1/8. The sample X are odd multiples of 1/8. The Y bounds 0 and 8 are whole
  pixels.
- **Result.** The guard band is 0, and all 256 pixels of the target are compared exactly: 40 at `0x07C1`
  and 216 at the cleared `0x0001`.

| Row | Least sample-to-boundary distance | Reason |
|---|---|---|
| 0 to 7 | 1/8 | span ends at multiples of 1/4; samples at odd multiples of 1/8 |
| 8 | 1/8 | first sample height 8.125 against YL = 8 |
| 9 to 15 | (8k + 1)/8 for row 8 + k | vertical only, against YL = 8 |

## Expected file (`fixtures/qtri/qtri.expected.json`, emitted by `--emit`)

- **Packet.** The four packet words, each field with its raw value, rational value, unit, tolerance, and
  derived interval for the slopes.
- **Target and guards.** The 16 by 16 table (40 pixels `0x07C1`, the rest `0x0001`), guard band 0, and the
  per-row least distances. The guard words are `0x5AA55AA5` before the target and `0xA55AA55A` after it.
- **Run expectations.** Refusal count 0. DP interrupt count 1. Kernel idle PC `0x018`. Completed. The
  results-block done magic is `0x51545249` with variant 0 and timeout marker 0.
- **Packet position.** Index 14 of 19 words at `0x00300070`; final DPC END `0x00300098`.
- **Controls.** The wrong-vertex words, and the earlier-id row below.

## Independence statement

- **Authored independent model, partly independent.** The model uses the same layout source family as the
  core's spec, and the core's own coverage policy.
- **What the model does not use.** It imports only the Python standard library. It shares no code with the
  core. It was never derived from `core/t64_rdp.c` or `core/t64_rdp_raster.c`, or from any emulator,
  renderer or oracle. It was not derived from the libdragon CPU-side reference triangle routine, which was
  never fetched.
- **No hardware claim.** It is never hardware truth.
- **When agreement can be claimed.** The reference counts as obtained if the model, the hand rows and this
  tolerance are committed before the guest, and plan 15-08 proves that ordering. A run within tolerance is
  then claimed as agreement with an independent reference within the stated tolerance. Otherwise the run is
  a regression pin and claimed as nothing more.

## Controls (named in advance)

- **Wrong vertex.** Assembler symbol `QTRI_WRONG_VERTEX` moves vertex B by +8 quarter pixels (2 pixels) to
  (8, 16).
  - W1 becomes `0x0002000000018000` and W3 becomes `0x00080000FFFE8000`; 32 pixels are written.
  - The accepted-ROM comparison must fail at packet word 1: XL differs by 2 * 2^16 LSB against a tolerance
    of 0.
- **Doctored record.** Plan 15-09's judge flags each of these copies of the accepted record by its own row:
  one packet word changed, one pixel changed, and the DP interrupt count changed.
- **Earlier id.** The accepted ROM runs on `ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k`.
  - The guest's boot path (kernel, state image and start) is the same as the rdpq guest's.
  - That id has no RSP break-resume policy, so the kernel's idle break halts the RSP at PC 0x14 instead of
    resuming to the wakeup label 0x018.
  - The boot idle wait therefore runs out (marker 3) and reaches the completion break with no rdpq command
    run.
  - The judge prints "completed", "refusal count" and "kernel idle pc" first, and the first two pass. The
    first failing row, in the judge's output format:

- First failing judge row on si-v2-s32k: FAIL kernel idle pc: got 0x14, want 0x18

A FAIL from any other cause does not satisfy this control.

## Limits

- **Software policy.** The coverage rule, the signed encodings, the colour packing and the family
  accumulator rule are software policy, unqualified against hardware. The divider's first estimate enters
  only through assumption T-A1.
- **The left-flag conflict.** The conflict with the Phase 7 raw contract is recorded above, not resolved
  here.
- **Scope of the comparison.** One flat triangle at whole-pixel vertex Y. No shade, texture or Z values are
  compared.
