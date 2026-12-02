# Edge-only triangle span rule on the v1.3 family: lft meaning, edge pairing and hand-derived cases

Status: expectations for the VID-10 fix plan 15-13, committed alone before the test file that checks them
(`core/tests/test_rdp_family_triangle.c`) exists and before any core change. Every pixel row below is derived by
hand from the packet words, the cited field layout and the coverage rule, with the arithmetic shown. No pixel row
is copied from an emulator run. The one packet that was recorded by a run (packet O) is used as an input word
only; its pixel rows are derived here like the others.

Claim wording, the only form used for this work:

unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest

Nothing is claimed about libdragon software, games, accuracy or hardware compatibility.

## Scope

- The four provisional ids `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3` and its `-e4k`, `-e16k` and `-s32k` variants
  (descriptor 14, machine model 22, state 27). The tests use the `-s32k` id.
- One capability predicate for the exact 14/22/27 tuple selects the family span rule below. No profile text,
  `rdp_triangle_policy` string, descriptor, profile hash, state member, state version or `core/include` line
  changes.
- Every earlier id keeps the current span rule (the Phase 7 reading) byte for byte. Two earlier ids are pinned by
  the legacy case: `ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k` (the V3 to V7 raster, the family's own raster
  version) and `ntsc-cart-4m-openipl3-rdram-b-t1-rdp-triangle-v3` (the V3 raster).
- Only the span ends of `t64_rdp_triangle_render_row` change. The attribute origin (the major edge at the pixel
  centre row, from XH and DxHDy), the shade, texture, depth, combiner and blender routes, the Y range and the
  coverage rule are unchanged.

## Sources and labels

- **Cited layout (primary, as recorded).** `docs/spec/rdp.md` cites SGI's RDP command summary, tables 12 to 15,
  and patent 6,556,197, figures 65 to 76. Its field table (the Phase 7 raw contract table) places, in the edge
  words: command bits 61..56, lft bit 55, YL 45..32, YM 29..16, YH 13..0 in W0; XL and DxLDy in W1; XH and DxHDy
  in W2 (the major edge); XM and DxMDy in W3 (the middle edge). `docs/spec/triangle-reference.md` writes the model
  words with XH and XM given at YH and XL given at YM.
- **Secondary text.** n64brew "Reality Display Processor/Interface", oldid 5765, page.wikitext SHA-256
  `b401db1798f625f41f94c8af7ae381dad265dc04bb002d9e6fda4b854d251678`, checked again against the saved copy for this
  plan. It is silent on the lft bit and on the edge pairing: its one triangle sentence is about RSP-generated
  commands in general. No rule below is cited from it.
- **The pinned routine (read locally at the pin, paraphrased, never reproduced).** The overlay's triangle include
  forms the cross product NZ of the middle and major edge vectors, tests whether NZ is negative, inverts that test
  and shifts it to bit 7 of the high half of W0 (bit 55 of W0). So it emits lft = 1 exactly when NZ is not
  negative. `docs/spec/triangle-reference.md` writes NZ = MX * HY - HX * MY with H = V3 - V1 and M = V2 - V1 after
  sorting by Y; NZ > 0 when the middle vertex lies right of the major edge, so lft = 1 when H is the left end of
  every span and lft = 0 when H is the right end.
- **Coverage rule (software policy, unchanged).** `docs/spec/rdp.md`: 16 samples per pixel at X and Y offsets
  1/8, 3/8, 5/8 and 7/8; Y half-open `[YH, YL)`; X left-inclusive and right-exclusive; a pixel is written when at
  least one sample is covered. Each edge is evaluated at the sample height with the floor of the Q16 product, as
  the core does today.
- **Labels used below.** cited (primary or secondary), derived, authored, software policy (unqualified against
  hardware), earlier-id regression pin, hand-derived.

## The two rules

### Current rule (the Phase 7 reading; stays in force for every earlier id)

The Phase 7 raw contract table reads "lft=0 means left-major; lft=1 means right-major". The current span loop
follows it:

1. major(y) = XH + DxHDy * (y - YH).
2. minor(y) = XH + DxMDy * (y - YH) above YM, and XM + DxLDy * (y - YM) at or below YM.
3. lft = 0: left = major, right = minor. lft = 1: left = minor, right = major.

This reading is recorded as the conflicting earlier-id rule, not deleted. It stays the rule of every earlier id
(earlier-id regression pin; no correctness claim either way).

### Family rule (the four si-v3 ids)

1. major(y) = XH + DxHDy * (y - YH) (unchanged).
2. minor(y) = XM + DxMDy * (y - YH) above YM, and XL + DxLDy * (y - YM) at or below YM.
3. lft = 1: left = major, right = minor. lft = 0: left = minor, right = major.

Labels:
- **Edge pairing (rule 2): derived** from the cited layout. W3 carries the middle edge's X and inverse slope, given
  at YH, so the middle edge above YM starts at XM with DxMDy. W1 carries the low edge's X and inverse slope, given
  at YM, so below YM it starts at XL with DxLDy. The current rule starts the upper minor edge at XH and the lower
  one at XM, which pairs DxMDy with the major edge's X and DxLDy with the middle edge's X.
- **lft meaning (rule 3): derived** from the cited layout plus the pinned routine's emission rule (paraphrased
  above): the routine sets lft = 1 exactly when the middle vertex lies right of the major edge, that is when H is
  the left end of every span. A packet it emits for a non-empty triangle must cover that triangle, so lft = 1 must
  make the major edge the left end and lft = 0 the right end.
- Not cited: neither the saved oldid 5765 page nor the cited layout table states the meaning of the bit in these
  words; the meaning is derived, and the family edge rule is not qualified against hardware.

## Packets (authored or derived; hex with the field arithmetic)

Y fields are s11.2 (value / 4 pixels); X and slopes are signed Q16 (D-11 software policy).

| Name | W0 | W1 | W2 | W3 | Label |
| --- | --- | --- | --- | --- | --- |
| R (R-7 model packet) | `0x0800002000100000` | `0x0000000000020000` | `0x0008000000000000` | `0x00080000FFFE0000` | derived (`docs/spec/triangle-reference.md`, model words) |
| O (the 15-09 overlay packet) | `0x0800002000100000` | `0x0000000000020006` | `0x0008000000000000` | `0x00080000FFFDFFF9` | input only: the words the unmodified overlay emitted in the plan 15-09 run (stop record); within the written tolerance of R |
| X (XM origin packet) | `0x0800002000100000` | `0x0000000000020000` | `0x0008000000000000` | `0x00060000FFFE8000` | authored field packet (not a vertex triangle): R with XM = 6 and DxMDy = -1.5 |
| M (mirrored packet) | `0x0880002000100000` | `0x00080000FFFE0000` | `0x0000000000000000` | `0x0000000000020000` | derived (`docs/spec/triangle-reference.md`, hand row 3) |

Field arithmetic:
- W0 of R, O and X: opcode `0x08` << 56; lft 0; YL = 32 = `0x0020` (8.0) << 32; YM = 16 = `0x0010` (4.0) << 16;
  YH = 0. W0 of M: the same with lft 1 (bit 55, `0x0080000000000000`).
- R: XL 0, DxLDy +2 = `0x00020000`; XH 8 = `0x00080000`, DxHDy 0; XM 8 = `0x00080000`, DxMDy -2 = `0xFFFE0000`.
- O: as R with DxLDy `0x00020006` (+2 + 6 LSB) and DxMDy `0xFFFDFFF9` (-2 - 7 LSB).
- X: as R with XM 6 = `0x00060000` and DxMDy -1.5 = `0xFFFE8000`.
- M: XL 8 = `0x00080000`, DxLDy -2 = `0xFFFE0000`; XH 0, DxHDy 0; XM 0, DxMDy +2 = `0x00020000`.

## Common setup (authored)

A fresh machine of the id admitted with the open IPL3 asset, the CPU in a spin loop at RAM `0x1000`, the command
list at `0x00100000`, a 16 by 16 RGBA16 target at `0x00200000` cleared to `0x0001`, advanced to tick 1000 with
the DPC idle; then DPC START = `0x00100000` and END = the end of the list; the run advances to tick 1400 (the list
completes well before). The list:

| Word | Value | Field arithmetic |
| --- | --- | --- |
| SetColorImage RGBA16, width 16 | `0x3F10000F00200000` | format 0; size 2 << 51; 15 << 32; address `0x00200000` |
| SetScissor 16 by 16 | `0x2D00000000040040` | XH = YH = 0; XL = 16 << 2 = `0x040` << 12; YL = `0x040` |
| SetOtherModes, one cycle, dither selects 3 | `0x2F0000F000000000` | cycle type 0; RGB and alpha dither select 3 (bits 39..36) |
| SetCombine (primitive colour) | `0x3CFFFFFFFFFDF6FB` | the qtri guest's word (`docs/spec/triangle-reference.md`); not sent on the V3 id, which has no combiner |
| SetPrimColor | `0x3A00000000FF00FF` | colour `0x00FF00FF` |
| the four packet words | per case | |
| SyncFull | `0x2900000000000000` | |

Colour: RGBA5551 of `0x00FF00FF` is `0x07C1` (`docs/spec/triangle-reference.md`; with both dither selects 3 the V6
rules add no bias; the V3 path packs the primitive colour directly). Each case compares all 256 pixels: the listed
X at `0x07C1`, every other pixel `0x0001`; one SyncFull, no refusal, CURRENT at the list end.

## Hand arithmetic, row by row

Notation: row r has sample heights r + 1/8, r + 3/8, r + 5/8, r + 7/8; pixel x has sample X x + 1/8 ... x + 7/8.
"Row r: a..b" lists the written X. Rows 8 to 15 never have a sample in `[0, 8)`, so they are empty in every case.

### Geometry of R

- H: x = 8 from y 0 to 8 (XH 8, DxHDy 0).
- M: from (8, 0) with slope -2 to (0, 4) (XM 8 at YH, DxMDy -2).
- L: from (0, 4) with slope +2 to (8, 8) (XL 0 at YM, DxLDy +2).

### R under the current rule (reproduces the 15-09 stop record table exactly)

- Rows 0 to 3: lft = 0 so left = major = 8 and right = minor = XH + DxMDy * y = 8 - 2y < 8 for y > 0. The span
  `[8, 8 - 2y)` is empty: no pixel.
- Rows 4 to 7: right = minor = XM + DxLDy * (y - 4) = 8 + 2(y - 4); the span is `[8, 8 + 2(y - 4))`.
  - Row 4: right ends 8.25, 8.75, 9.25, 9.75; pixel 8 (sample 8.125 < 8.25) and pixel 9 (sample 9.125 < 9.25);
    pixel 10 never (10.125 > 9.75). Row 4: 8..9.
  - Row 5: right ends 10.25 to 11.75: 8..11. Row 6: 12.25 to 13.75: 8..13. Row 7: 14.25 to 15.75: 8..15.
- Total 2 + 4 + 6 + 8 = 20 pixels. This is the stop record's observed table (rows 0 to 3 none; rows 4 to 7 x
  8..9, 8..11, 8..13, 8..15).

### R under the family rule (reproduces the 40 pixels of `docs/spec/triangle-reference.md`)

- lft = 0 so left = minor and right = major = 8 (pixel 8 and beyond never written).
- Rows 0 to 3: left = XM + DxMDy * y = 8 - 2y; furthest left at the 7/8 height: 6.25, 4.25, 2.25, 0.25. First
  sample X at or right of 6.25 is 6.375 (pixel 6); then pixel 4, 2, 0. Rows: 6..7, 4..7, 2..7, 0..7.
- Rows 4 to 7: left = XL + DxLDy * (y - 4) = 2(y - 4); furthest left at the 1/8 height: 0.25, 2.25, 4.25, 6.25.
  Rows: 0..7, 2..7, 4..7, 6..7.
- Total 2 + 4 + 6 + 8 + 8 + 6 + 4 + 2 = 40 pixels, equal to hand row 1 of `docs/spec/triangle-reference.md`.
- Least distance: span ends at the sample heights are multiples of 1/4, samples are odd multiples of 1/8, so every
  sample is at least 1/8 from every end.

### O (the overlay packet) under both rules

- O differs from R only in the slopes: DxLDy by +6 LSB and DxMDy by -7 LSB (2^-16 pixel per row each). The M and L
  edges are applied over at most 4 rows each, so an edge moves by at most 7 * 4 * 2^-16 < 2^-11 pixel, plus at most
  2^-16 from the floor. That is far below the 1/8 least distance of R, so no sample changes side.
- Family rule: the 40 pixels of R. Current rule: the 20 pixels of R under the current rule.

### X (XM origin) under both rules

- Family rule, rows 0 to 3: left = XM + DxMDy * y = 6 - 1.5y; furthest left at the 7/8 height: 6 - 1.3125 =
  4.6875, 6 - 2.8125 = 3.1875, 6 - 4.3125 = 1.6875, 6 - 5.8125 = 0.1875. First sample X at or right: 4.875
  (pixel 4), 3.375 (pixel 3), 1.875 (pixel 1), 0.375 (pixel 0). Rows: 4..7, 3..7, 1..7, 0..7.
- Family rule, rows 4 to 7: as R (W1 equal): 0..7, 2..7, 4..7, 6..7.
- Total 4 + 5 + 7 + 8 + 8 + 6 + 4 + 2 = 44 pixels.
- Least distance above YM: left = 6 - 3(8r + j)/16 with j odd, an odd multiple of 1/16; samples are even multiples
  of 1/16, so the distance is at least 1/16. Below YM as R (1/8).
- What X separates: if the upper minor edge started from XH instead of XM, row 0's left end would be 8 - 1.3125 =
  6.6875 and row 0 would be 6..7, not 4..7.
- Current rule: rows 0 to 3 span `[8, 8 - 1.5y)`, empty; rows 4 to 7 span `[8, XM + 2(y - 4)) = [8, 6 + 2(y - 4))`
  with right ends at most 6 + 2 * 3.875 = 13.75 in row 7. Row 4: right ends 6.25 to 7.75 < 8, empty. Row 5: 8.25
  to 9.75: 8..9. Row 6: 10.25 to 11.75: 8..11. Row 7: 12.25 to 13.75: 8..13. Total 0 + 2 + 4 + 6 = 12 pixels.

### M (mirrored, lft = 1) under both rules

- Geometry: H is x = 0 from y 0 to 8; M from (0, 0) with slope +2 to (8, 4); L from (8, 4) with slope -2 to (0, 8).
- Family rule: lft = 1 so left = major = 0 and right = minor.
  - Rows 0 to 3: right = XM + DxMDy * y = 2y; furthest right at the 7/8 height: 1.75, 3.75, 5.75, 7.75. Last
    sample X below 1.75 is 1.625 (pixel 1). Rows: 0..1, 0..3, 0..5, 0..7.
  - Rows 4 to 7: right = XL + DxLDy * (y - 4) = 8 - 2(y - 4); furthest right at the 1/8 height: 7.75, 5.75, 3.75,
    1.75. Rows: 0..7, 0..5, 0..3, 0..1.
  - Total 40 pixels, the mirror of R (hand row 3 of `docs/spec/triangle-reference.md`).
- Current rule: lft = 1 so left = minor and right = major = 0. A covered sample would need X < 0; every sample X is
  at least 1/8. No pixel.

## Cases (`core/tests/test_rdp_family_triangle.c`, named with `--case`)

| Case | Id | Packet | Expected rows (written X at `0x07C1`; everything else `0x0001`) | Label |
| --- | --- | --- | --- | --- |
| triangle-edges | si-v3-s32k | R | 0: 6..7; 1: 4..7; 2: 2..7; 3: 0..7; 4: 0..7; 5: 2..7; 6: 4..7; 7: 6..7 (40) | hand-derived, family rule |
| triangle-edges | si-v3-s32k | O | as R (40) | hand-derived, family rule |
| triangle-edges | si-v3-s32k | X | 0: 4..7; 1: 3..7; 2: 1..7; 3: 0..7; 4: 0..7; 5: 2..7; 6: 4..7; 7: 6..7 (44) | hand-derived, family rule |
| triangle-lft-left | si-v3-s32k | M | 0: 0..1; 1: 0..3; 2: 0..5; 3: 0..7; 4: 0..7; 5: 0..5; 6: 0..3; 7: 0..1 (40) | hand-derived, family rule |
| triangle-legacy | si-v2-s32k and rdp-triangle-v3 | R | 0 to 3: none; 4: 8..9; 5: 8..11; 6: 8..13; 7: 8..15 (20) | earlier-id regression pin, derived by hand from the existing rule, not a correctness claim |
| triangle-legacy | si-v2-s32k and rdp-triangle-v3 | X | 0 to 4: none; 5: 8..9; 6: 8..11; 7: 8..13 (12) | earlier-id regression pin, derived by hand from the existing rule, not a correctness claim |
| triangle-legacy | si-v2-s32k and rdp-triangle-v3 | M | none (0) | earlier-id regression pin, derived by hand from the existing rule, not a correctness claim |

Expected state before the fix: triangle-edges and triangle-lft-left fail (packet R first fails at row 0: no pixel
written, want 6..7, as in the stop record; packet M first fails at row 0: no pixel, want 0..1); triangle-legacy
passes and must keep passing after the fix.

## Bounds and extent (read only; no change)

- `t64_rdp_triangle_extent` reads YH, YM and YL from W0, the scissor and image view, the shade words (through
  `shade_products_are_bounded`) and, for texture opcodes, XH and DxHDy with the texture words (through
  `texture_products_are_bounded`). It reads neither XM, XL, DxMDy, DxLDy nor lft.
- `t64_rdp_triangle_bounds` reads the opcode, the tile and level bits of W0 and the RDP state, then calls
  `t64_rdp_triangle_extent`, the TMEM validation and the depth preflight. It reads neither XM, XL, DxMDy, DxLDy nor
  lft.
- Outside `t64_rdp_triangle_render_row` no core function reads W1, W3 or bit 55 of W0 (the only reader is the
  static `decode_edges`, used only by the span loop). Neither bounds function pairs edges, so both stay untouched
  and their seals unchanged.

## Committed expectations that render a triangle on a descriptor 14 id

| Expectation | Triangle | Pixels, current rule | Pixels, family rule |
| --- | --- | --- | --- |
| `fixtures/qrdpq/qrdpq.stream.json`, `qrdpq.expected.json`, `docs/spec/rdpq-stream-cases.md` (the passthrough triangle) | `C800000000000000`, `0004000000000000`, `0008000000000000`, `000C000000000000`: opcode `0x08`, lft 0, YH = YM = YL = 0 | none: the row range `[0, 0)` is empty (the extent returns no row: first = 0, last = ceil(0) - 1 = -1), and every sample height fails `y < YL = 0` | none, for the same reason; the four stream words are literals the raster never changes |
| `core/tests/test_rdp_family_images.c` row D2 (`docs/spec/rdp-family-image-cases.md`) | edge triangle with every coefficient 0 while the detached colour image is current | none: refused at its effect by the colour image rule of the bounds check | none: the same refusal (bounds unchanged) |
| `fixtures/qtri/qtri.expected.json` (plan 15-08) | packet R as assembled by the overlay | 20 (the stop record) | 40: the expected file already holds the family rule's pixels; it is the target of this plan and does not change |

No other committed expectation renders a triangle on a descriptor 14 id: `core/tests/test_digest_v27.c` and
`core/tests/test_state_v27.c` set pending triangle words for the digest and state layout only and render nothing;
the qtrace and qmix workloads send no RDP triangle; `core/tests/test_profile_v26.c` runs its Z triangles on the
si-v2 ids only.

- qrdpq: no qrdpq correction needed

## Limits

- The family edge rule is not qualified against hardware. The lft meaning and the edge pairing are derived from
  the cited layout and the pinned routine's emission rule; the coverage rule and the signed encodings are software
  policy.
- Earlier ids keep the Phase 7 reading; this document makes no claim that the Phase 7 reading is right or wrong
  for them.
- Only edge-only packets are derived here. The shade, texture and Z attribute origins are not changed and not
  compared.
