# VSAR raw slices and the 48-bit accumulator rule on the v1.3 family: cited rows, the routine's consumption pattern and hand-derived cases

Status: expectations for VID-10 slot P15-A and the family accumulator rule (plan 15-07), committed alone before
the test file that checks them (`core/tests/test_rsp_family_acc.c`) exists. No number below is copied from an
emulator run, from the pinned corpus or from a first-run output. Every instruction word is built here from the
field layout with the arithmetic shown; every lane, slice and accumulator value is derived by hand from the
authored inputs and the rule named at each row.

## Scope

The four provisional ids `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3` and its `-e4k`, `-e16k` and `-s32k` variants
(descriptor 14, machine model 22, state 27). The tests use the `-s32k` id. Two capability predicates for the exact
14/22/27 tuple select the two new rules: `t64_has_rsp_vsar_raw_policy` (VSAR raw elements 8, 9 and 10, rows V1)
and `t64_has_rsp_acc48_policy` (the multiply rule of rows A1). Every earlier id keeps the guide-transcribed rows of
`docs/spec/rsp-instructions.md` byte for byte (rows L1). No profile text, policy string, state member, state
version or container changes; the accumulator stays the existing 48-bit lane array.

## Sources

- **n64brew wiki, page "Reality Signal Processor/CPU Core", oldid 5539** (revision timestamp
  2025-02-01T17:40:04Z), saved once by the Phase 15 research into the ignored build tree; the saved wikitext has
  SHA-256 `8c6077ce7e936dd98373fb9f62a40b4c0a08588e2f204e1b945adc9a0be7c594`, checked again before this document
  was written. Rows that rest on it are labelled **cited (secondary)**. It is paraphrased below; no long quote.
- **`docs/spec/rsp-instructions.md`** (the guide-transcribed ledger of this repository): the multiply rows VMUDL to
  VMADH (each replaces or adds into ACC31..0 and preserves ACC47..32; VMUDH and VMADH use `product[31:16] || 0^16`)
  and the VSAR row (raw `e` 0, 1 and 2 read ACC47..32, 31..16 and 15..0 and write VS into that slice; other `e`
  refuse). These rows stay in force for every earlier id.
- **The pinned triangle routine's own consumption pattern**: the built text segment of the pinned rdpq overlay,
  read locally through the pinned objdump plus a throwaway field decoder for mnemonics and register flow only. It
  is described below by text offsets and register roles; no instruction word, disassembly line or comment text is
  copied. The pinned include defines three named constants valued 8, 9 and 10 for the high, middle and low
  accumulator slices, and its VSAR macro encodes them in the element field with both source fields zero
  (paraphrased).
- The vendor RSP programmer's guide PDF was **not fetched**. No emulator source was read.

## Labels

- **cited (secondary)**: follows from the oldid 5539 text named in the row; unqualified against hardware.
- **derived**: follows by hand arithmetic from the routine's consumption pattern (described by offsets) together
  with the cited rows; unqualified against hardware.
- **software policy, unqualified against hardware**: a decision of this repository where neither source fixes the
  behaviour.
- **existing behaviour kept**: a rule of the core before this plan that the family keeps unchanged.

## Paraphrased cited sentences

- **S-A (oldid 5539, section "Accumulator").** The vector unit has an eight-lane accumulator used implicitly by the
  multiply instructions; each lane is 48 bits wide. VSAR extracts one 16-bit portion of every lane into a vector
  register; the portions are called high (bits 47..32), middle (bits 31..16) and low (bits 15..0). Apart from that
  piecewise extraction the page recommends thinking of each lane as one 48-bit register.
- **S-K (oldid 5539, section "Clamping").** The multiply instructions clamp when they extract the accumulator into a
  vector register, and each accumulator lane is always treated as a signed 48-bit number; signed clamping limits a
  value to -32768..32767.
- **S-M (oldid 5539, section "Computational instructions").** The operand formats: VMUDL unsigned 0.16 by unsigned
  0.16, VMUDM signed by unsigned, VMUDN unsigned by signed, VMUDH signed by signed (each "with signed clamping");
  VMADL, VMADM, VMADN and VMADH are "like" the corresponding VMUD form "but also add the result to the
  accumulator"; VSAR (function 0x1D) reads a portion of the accumulator into a vector register.

## The routine's consumption pattern (text offsets of the pinned rdpq overlay, register roles only)

- **Normal chain, 0x0b18 to 0x0bb0.** A subtract at 0x0b18 forms the negated Y difference of the second edge
  broadcast to every lane. VMUDH at 0x0b30 multiplies the first edge difference vector by lane 1 (Y) of the major
  edge vector; VMADH at 0x0b38 adds the major edge vector times the negated Y. Lane 0 therefore carries
  `mx*hy - hx*my`, a sum of two signed 16-bit by 16-bit integer products. VSAR raw 8 at 0x0b40 reads the high slice
  into one register (the routine's "integer" half), VSAR raw 9 at 0x0b48 reads the middle slice into a second (the
  "fraction" half); the VMADH destination is overwritten by the second VSAR and never read. The high register's
  lane 0 moves to a scalar at 0x0b64 and its sign is tested at 0x0b7c (set when negative); the result feeds the
  culling comparison at 0x0b84, is flipped by an exclusive-or with 1 at 0x0ba8 and shifted by 7 at 0x0bb0 into the
  left/right flag of the triangle command. The high and middle registers are the high and low inputs of the
  reciprocal pair at 0x0b60 (VRCPH) and 0x0b68 (VRCPL).
- **Attribute derivative chains, 0x0d44 to 0x0d7c.** VMUDH at 0x0d44 and VMADH at 0x0d4c (and again 0x0d64 and
  0x0d6c) sum two signed integer products per lane; VSAR raw 9 (0x0d54, 0x0d74) and raw 8 (0x0d5c, 0x0d7c) read the
  middle and high slices as the fraction and integer halves of the sum.
- **32 by 32 products, 0x0c24 to 0x0c3c, 0x0ca4 to 0x0cbc, 0x0d84 to 0x0d9c, 0x0da4 to 0x0ddc and 0x0de8 to 0x0e08.**
  Each is the four-term pattern VMUDL (fraction by fraction), VMADM (signed integer by unsigned fraction), VMADN
  (unsigned fraction by signed integer), VMADH (integer by integer) over two (integer, fraction) register pairs;
  the VMADN destination is stored as the fraction half and the VMADH destination as the integer half of a
  coefficient (stores at 0x0db8 to 0x0e3c). The chain from 0x0da4 continues with VMADL, VMADM, VMADN and VMADH at
  0x0dc4 to 0x0ddc, accumulating a second 32 by 32 product onto the first; the chain at 0x0de8 starts with VMUDH.
- No non-multiply vector instruction sits inside any of these chains (between a VMUD start and the last VMAD or
  VSAR of the chain), so the low-slice writes of the logical, add and select instructions have no reader there.

## Rule rows

Notation: `a` is the VS lane, `b` the VT lane chosen by the existing element selector; `u()` reads 16 bits as
unsigned, `s()` as signed; ACC is the lane's 48-bit value read as signed; additions wrap modulo 2^48.

### V1 VSAR raw elements 8, 9 and 10 read a slice and write nothing (cited (secondary), S-A and S-M, plus the include constants)

On the family, VSAR with raw element 8, 9 or 10 writes into every lane of VD the high (ACC47..32), middle
(ACC31..16) or low (ACC15..0) slice of that lane, and leaves every accumulator lane unchanged (the instruction
reads). The VS and VT fields are not read (software policy: the page describes VSAR as a read only; the pinned
macro sets both fields to zero). Raw elements 3 to 7 and 11 to 15 keep the refusal (software policy, unqualified
against hardware: no pinned triangle word needs them).

### V2 VSAR raw elements 0, 1 and 2 (existing behaviour kept)

On the family, as on every earlier id: read the high, middle or low slice into VD and write VS into that same
slice (`docs/spec/rsp-instructions.md` VSAR row).

### V3 VMOV accumulator research row (software policy, unqualified against hardware: no consumer on the pinned path)

The core's VMOV writes one lane of the accumulator low slice; the ledger RESEARCH row asked whether the source
describes more. On the pinned path the question has no consumer: the VMOVs at 0x0b08 and 0x0b10 precede the first
multiply of the routine (VMUDN at 0x0b20, which under A1 replaces all 48 bits of every lane); the VMOVs at 0x0ba4
and 0x0bac sit after the normal chain's last VSAR (0x0b48) and before the next chain start (VMUDN at 0x0bb4,
replace); the VMOVs at 0x0e10 to 0x0e38 follow the last VSAR (0x0d7c) and the last multiply (0x0e08) of the
routine, and the next reader is the next command's chain, which starts with a replace. No VSAR reads a slice that
only a VMOV wrote, and no VMOV sits inside an accumulate chain. The family keeps the core's VMOV rule unchanged.

### A1 The 48-bit multiply rule per variant (family only)

| Variant | Accumulator update | Destination | Labels |
| --- | --- | --- | --- |
| VMUDL `0x04` | ACC = `(u(a) * u(b)) >> 16`, zero-extended (0 to 0xFFFE) | L-extract | operands cited (S-M); replace of the whole 48-bit lane cited (S-A); shift right 16 derived (the fraction by fraction term of the 32 by 32 pattern has weight 2^-16 against the pair's 2^0 unit) |
| VMUDM `0x05` | ACC = `s(a) * u(b)`, sign-extended to 48 bits | H-extract | operands cited (S-M); whole-lane replace cited (S-A); no shift derived (integer by fraction term has weight 2^0) |
| VMUDN `0x06` | ACC = `u(a) * s(b)`, sign-extended to 48 bits | L-extract | operands cited (S-M); whole-lane replace cited (S-A); no shift derived (fraction by integer term) |
| VMUDH `0x07` | ACC = `(s(a) * s(b)) << 16`, sign-extended, modulo 2^48 | H-extract | operands cited (S-M); whole-lane replace cited (S-A); shift left 16 derived (the normal and attribute chains read the 32-bit integer sum from the high and middle slices, and the integer by integer term of the 32 by 32 pattern has weight 2^16) |
| VMADL `0x0c` | ACC += `(u(a) * u(b)) >> 16` | L-extract | add into the accumulator cited (S-M); 48-bit add cited (S-A); wrap modulo 2^48 software policy; shift as VMUDL, derived |
| VMADM `0x0d` | ACC += `s(a) * u(b)` sign-extended | H-extract | as VMUDM; add cited; wrap software policy |
| VMADN `0x0e` | ACC += `u(a) * s(b)` sign-extended | L-extract | as VMUDN; add cited; wrap software policy |
| VMADH `0x0f` | ACC += `(s(a) * s(b)) << 16` | H-extract | as VMUDH; add cited; wrap software policy |

- **H-extract** (VMUDM, VMUDH, VMADM, VMADH): signed clamp of ACC47..16 to 16 bits: the value ACC31..16 when
  ACC47..16 read as a signed 32-bit number lies in -32768..32767, else 0x8000 when ACC is negative and 0x7FFF when
  positive. Labels: signed clamp of a signed 48-bit lane cited (S-K); the ACC47..16 window derived (the VMADH
  destination is the integer half of the stored coefficient). This is the same extraction function the core uses
  today for these forms (existing behaviour kept); only the accumulator under it changes.
- **L-extract** (VMUDL, VMUDN, VMADL, VMADN): ACC15..0 when ACC47..16 read as a signed 32-bit number lies in
  -32768..32767; else 0x0000 when ACC is negative and 0xFFFF when positive. Labels: the in-range value derived (the
  VMADN destination is stored as the fraction half next to the VMADH integer half, so the pair must read ACC47..0
  as one 16.16 value whenever the integer half is not clamped); the out-of-range values software policy,
  unqualified against hardware (chosen so the pair saturates together to 0x7FFF.FFFF or 0x8000.0000; the page is
  silent).
- **Unchanged on the family** (existing behaviour kept): VMULF, VMULU, VMACF, VMACU, VMULQ, VMACQ, VRNDP and VRNDN.
  The routine's VMULFs at 0x0cc4 to 0x0cd4 already replace the whole 48-bit lane under the current rule.

### A2 Hand check of the normal's sign for the authored triangle

Vertices A=(32,0), B=(0,16), C=(32,32) in quarter pixels (plan 15-08 uses these). Sorted by Y: V1=A, V2=B, V3=C;
H = V3 - V1 = (0, 32), M = V2 - V1 = (-32, 16). Lane 0 holds X and lane 1 holds Y of each difference vector.

- 0x0b18: the negated broadcast Y of M: `-16` = 0xFFF0 in every lane.
- 0x0b30 VMUDH, lane 0: `s(Mx) * s(Hy) = (-32)(32) = -1024` = 0xFFFFFC00 as 32 bits.
- 0x0b38 VMADH, lane 0: `s(Hx) * s(-My) = (0)(-16) = 0`. Sum S = -1024.
- **Under A1:** ACC lane 0 = `S << 16` = -67108864 = 0xFFFF_FC00_0000 (48 bits): HI 0xFFFF, MD 0xFC00, LO 0x0000.
  VSAR raw 8 gives the integer register lane 0 = 0xFFFF, raw 9 the fraction register lane 0 = 0xFC00; together the
  32-bit value 0xFFFFFC00 = -1024 = S, the reciprocal input. The scalar read of 0xFFFF sign-extends to -1, the sign
  test gives 1, the exclusive-or gives 0: **left flag 0** (sign negative), consistent with the geometry (B lies left
  of the major edge A to C, so the major edge is on the right).
- **Under the current rule:** VMUDH replaces ACC31..0 with `product[31:16] || 0^16` = 0xFFFF0000 and keeps
  ACC47..32; VMADH adds 0. MD = 0xFFFF, LO = 0x0000, and HI is whatever ACC47..32 held before 0x0b30 (the VMUDN at
  0x0b20 and the VMUDM at 0x0b28 also keep it). With a stale HI of 0x0000 the sign test gives 0 and the left flag
  1 (wrong); with 0xFFFF it happens to give 0; the reciprocal input `HI:0xFFFF` is not S in either case. **The sign,
  the left flag and the culling decision are not determined by the arithmetic under the current rule.**
- **One attribute derivative chain (form of 0x0d44 to 0x0d5c).** With lane inputs 0x0100 and 0x0300 for the first
  product and 0xFF00 and 0x0080 for the second (the values of row M2): `256 * 768 = 196608`, `(-256) * 128 =
  -32768`, sum 163840 = 0x28000. Under A1 ACC = 0x0002_8000_0000: the integer slice (raw 8) is 0x0002 and the
  fraction slice (raw 9) 0x8000, i.e. 2.5 in 16.16, equal to 163840 / 65536. Under the current rule ACC31..0 =
  0x00030000 + 0xFFFF0000 = 0x00020000 (modulo 2^32) with HI stale: the fraction slice reads 0x0002 and the integer
  slice the stale value. Where the attribute differences are zero (a flat triangle), A1 gives 0 in every slice and
  the current rule leaves the stale HI as the integer half.

## Encodings used below (field arithmetic)

- Computational vector word: `(0x12 << 26) | (1 << 25) | (e << 21) | (vt << 16) | (vs << 11) | (vd << 6) | function`,
  top `0x4A000000`. Functions: VMUDL `0x04`, VMUDM `0x05`, VMUDN `0x06`, VMUDH `0x07`, VMADL `0x0C`, VMADM `0x0D`,
  VMADN `0x0E`, VMADH `0x0F`, VSAR `0x1D`. Element fields used: `8 << 21 = 0x01000000`, `9 << 21 = 0x01200000`,
  `10 << 21 = 0x01400000`, `11 << 21 = 0x01600000`, `15 << 21 = 0x01E00000`.
- BREAK: `0x0000000D`.

## Authored inputs (every row starts from these on a fresh machine)

Machine: the RSP halted, PC 0, every GPR 0, divider latches zero, VCO, VCC and VCE zero, DMEM zero; the row's words
at IMEM 0x000 upward followed by BREAK; the host clears HALT and runs until the RSP halts on BREAK or until the
first refused fetch.

Accumulator: lane `n` holds `0xA000B000C000 + n * 0x000100010001` (HI `0xA000 + n`, MD `0xB000 + n`, LO
`0xC000 + n`; bit 47 set in every lane, so a kept high slice is visible).

Vector registers: v1 = `0000 FFFF 8000 1234 5678 9ABC DEF0 0F0F`; the row's named lanes below; every other lane of
every register zero.

## Test rows (case `vsar-raw-slices`, family id)

| Row | Words and arithmetic | Hand-derived result |
| --- | --- | --- |
| V1 | `vsar v6, v1, v0[e=8]`: `0x4A000000 | 0x01000000 | (1 << 11 = 0x800) | (6 << 6 = 0x180) | 0x1D = 0x4B00099D`; `vsar v7, v1, v0[e=9]`: `0x4A000000 | 0x01200000 | 0x800 | (7 << 6 = 0x1C0) | 0x1D = 0x4B2009DD`; `vsar v8, v1, v0[e=10]`: `0x4A000000 | 0x01400000 | 0x800 | (8 << 6 = 0x200) | 0x1D = 0x4B400A1D`; one machine, then BREAK | v6 = `A000 A001 ... A007`, v7 = `B000 ... B007`, v8 = `C000 ... C007`; every accumulator lane keeps its authored value; v1 and every other register unchanged; the RSP halts on BREAK with no refused fetch |
| V1d | `vsar v6, v1, v0[e=11]`: `0x4A000000 | 0x01600000 | 0x800 | 0x180 | 0x1D = 0x4B60099D` | refused at PC 0x000 before any effect (software policy) |
| V1e | `vsar v6, v1, v0[e=15]`: `0x4A000000 | 0x01E00000 | 0x800 | 0x180 | 0x1D = 0x4BE0099D` | refused at PC 0x000 before any effect (software policy) |
| V2 | `vsar v9, v1, v0[e=0]`: `0x4A000000 | 0x800 | (9 << 6 = 0x240) | 0x1D = 0x4A000A5D` | v9 = `A000 ... A007` (the old HI slices); accumulator lane `n` = `(v1[n] << 32) | ((0xB000 + n) << 16) | (0xC000 + n)`: `0000B000C000`, `FFFFB001C001`, `8000B002C002`, `1234B003C003`, `5678B004C004`, `9ABCB005C005`, `DEF0B006C006`, `0F0FB007C007` (existing behaviour kept) |

## Test rows (case `acc48-multiply`, family id)

Each row runs on its own fresh machine. Lanes not named hold zero inputs, so their accumulator becomes 0 and their
destination lanes 0 under A1 (a replace start removes the authored stale value).

| Row | Words and arithmetic | Named inputs | Hand-derived result under A1 |
| --- | --- | --- | --- |
| M1 (the A2 normal chain) | `vmudh v19, v5, v24[e=9]`: `0x4A000000 | 0x01200000 | (24 << 16 = 0x180000) | (5 << 11 = 0x2800) | (19 << 6 = 0x4C0) | 0x07 = 0x4B382CC7`; `vmadh v19, v24, v29[e=0]`: `0x4A000000 | (29 << 16 = 0x1D0000) | (24 << 11 = 0xC000) | 0x4C0 | 0x0F = 0x4A1DC4CF` | v5 lanes 0, 1 = `FFE0 0010` (M); v24 lanes 0, 1 = `0000 0020` (H); v29 = `FFF0` in all lanes | lane 0: VMUDH ACC = `(-1024) << 16` = `FFFFFC000000`, VD 0xFC00; VMADH adds 0: ACC `FFFFFC000000`, VD 0xFC00. lane 1: `16 * 32 = 512`, ACC `000002000000`; adds `32 * (-16) = -512` shifted: ACC `000000000000`, VD 0x0000. lanes 2..7: 0. Final v19 = `FC00 0000 0000 0000 0000 0000 0000 0000`; ACC lane 0 `FFFFFC000000`, lanes 1..7 `000000000000` |
| M1v (M1 then the two reads) | M1 words, then `vsar v18, v0, v0[e=8]`: `0x4A000000 | 0x01000000 | (18 << 6 = 0x480) | 0x1D = 0x4B00049D`; `vsar v19, v0, v0[e=9]`: `0x4A000000 | 0x01200000 | 0x4C0 | 0x1D = 0x4B2004DD` | as M1 | v18 = `FFFF 0000 ...` (integer half), v19 = `FC00 0000 ...` (fraction half): -1024 in lane 0; ACC as M1 |
| M2 (attribute form) | `vmudh v4, v12, v20[e=9]`: `0x4A000000 | 0x01200000 | (20 << 16 = 0x140000) | (12 << 11 = 0x6000) | (4 << 6 = 0x100) | 0x07 = 0x4B346107`; `vmadh v4, v13, v20[e=11]`: `0x4A000000 | 0x01600000 | 0x140000 | (13 << 11 = 0x6800) | 0x100 | 0x0F = 0x4B74690F` | v12 lane 0 = `0100`; v13 lane 0 = `FF00`; v20 lanes 1 = `0300`, 3 = `0080` | lane 0: VMUDH `256 * 768 = 196608` -> ACC `000300000000`, VD 0x7FFF (ACC47..16 = 196608 > 32767); VMADH `(-256) * 128 = -32768` -> ACC `000280000000`, VD 0x7FFF. Final v4 = `7FFF 0000 ...`; ACC lane 0 `000280000000`, lanes 1..7 0 |
| M3 (32 by 32 pattern of 0x0d84) | `vmudl v29, v4, v19[e=15]`: `0x4A000000 | 0x01E00000 | (19 << 16 = 0x130000) | (4 << 11 = 0x2000) | (29 << 6 = 0x740) | 0x04 = 0x4BF32744`; `vmadm v29, v3, v19[e=15]`: `0x4BF30000 | (3 << 11 = 0x1800) | 0x740 | 0x0D = 0x4BF31F4D`; `vmadn v4, v4, v18[e=15]`: `0x4A000000 | 0x01E00000 | (18 << 16 = 0x120000) | 0x2000 | (4 << 6 = 0x100) | 0x0E = 0x4BF2210E`; `vmadh v3, v3, v18[e=15]`: `0x4BF20000 | 0x1800 | (3 << 6 = 0xC0) | 0x0F = 0x4BF218CF` | (v3, v4) lane 0 = (`0001`, `8000`) = 1.5; (v18, v19) lane 7 = (`FFFD`, `C000`) = -3 + 0.75 = -2.25 | lane 0: VMUDL `0x8000 * 0xC000 = 0x60000000`, `>> 16` = 0x6000: ACC `000000006000`, VD 0x6000; VMADM `1 * 49152 = 0xC000`: ACC `000000012000`, VD 0x0001; VMADN `32768 * (-3) = -98304`: ACC = 0x12000 - 0x18000 = -0x6000 = `FFFFFFFFA000`, VD 0xA000 (ACC47..16 = -1); VMADH `(1 * -3) << 16`: ACC = -0x6000 - 0x30000 = -0x36000 = `FFFFFFFCA000`, VD 0xFFFC. Final v29 = `0001 0000 ...`, v4 = `A000 0000 ...`, v3 = `FFFC 0000 ...`: the pair 0xFFFC.A000 = -4 + 0.625 = -3.375 = 1.5 * -2.25; ACC lane 0 `FFFFFFFCA000`, lanes 1..7 0 |
| M4 (VMUDN, VMADL, VMADN and the L-extract policy) | `vmudn v6, v7, v8[e=0]`: `0x4A000000 | (8 << 16 = 0x80000) | (7 << 11 = 0x3800) | (6 << 6 = 0x180) | 0x06 = 0x4A083986`; `vmadl v10, v7, v7[e=0]`: `0x4A000000 | (7 << 16 = 0x70000) | 0x3800 | (10 << 6 = 0x280) | 0x0C = 0x4A073A8C`; `vmadn v11, v7, v8[e=0]`: `0x4A000000 | 0x80000 | 0x3800 | (11 << 6 = 0x2C0) | 0x0E = 0x4A083ACE` | v7 lanes 0, 1 = `FFFF FFFF`; v8 lanes 0, 1 = `7FFF 8000` | lane 0: VMUDN `65535 * 32767 = 0x7FFE8001`: ACC `00007FFE8001`, VD 0x8001; VMADL `(65535 * 65535) >> 16 = 0xFFFE`: ACC `00007FFF7FFF`, VD 0x7FFF; VMADN +0x7FFE8001: ACC `0000FFFE0000`, ACC47..16 = 65534 > 32767: VD 0xFFFF (policy). lane 1: VMUDN `65535 * (-32768) = -0x7FFF8000`: ACC `FFFF80008000`, VD 0x8000 (ACC47..16 = -32768); VMADL +0xFFFE: ACC `FFFF80017FFE`, VD 0x7FFE; VMADN -0x7FFF8000: ACC `FFFF0001FFFE`, ACC47..16 = -65535 < -32768: VD 0x0000 (policy). Final v6 = `8001 8000 0000 ...`, v10 = `7FFF 7FFE 0000 ...`, v11 = `FFFF 0000 0000 ...`; ACC lanes 0, 1 as above, lanes 2..7 0 |
| M5 (VMUDM and VMADM) | `vmudm v12, v13, v14[e=0]`: `0x4A000000 | (14 << 16 = 0xE0000) | (13 << 11 = 0x6800) | (12 << 6 = 0x300) | 0x05 = 0x4A0E6B05`; `vmadm v12, v15, v14[e=0]`: `0x4A000000 | 0xE0000 | (15 << 11 = 0x7800) | 0x300 | 0x0D = 0x4A0E7B0D` | v13 lane 0 = `FFFF`; v15 lane 0 = `7FFF`; v14 lane 0 = `FFFF` | lane 0: VMUDM `(-1) * 65535 = -65535`: ACC `FFFFFFFF0001`, VD 0xFFFF; VMADM `32767 * 65535 = 0x7FFE8001`: ACC = 2147319810 = `00007FFD8002`, VD 0x7FFD. Final v12 = `7FFD 0000 ...`; ACC lane 0 `00007FFD8002`, lanes 1..7 0 |

In every accepted row the RSP reaches the BREAK and halts with no refused fetch; every register lane, accumulator
lane, flag, divider latch and DMEM byte not named is unchanged.

## Test rows (case `acc-legacy`, earlier ids: `ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k` and `ntsc-cart-4m-openipl3-rsp-functional-v1`)

### L1 Earlier ids keep the guide-transcribed rows (existing behaviour kept)

| Row | Words | Hand-derived result under the current rule |
| --- | --- | --- |
| L1a | V1's first word `0x4B00099D` (raw 8) | refused at PC 0x000 before any effect |
| L1b | V1's third word `0x4B400A1D` (raw 10) | refused at PC 0x000 before any effect |
| L1c | M1's words `0x4B382CC7`, `0x4A1DC4CF` | lane 0: VMUDH keeps HI 0xA000 and writes `0xFFFF0000` into ACC31..0: `A000FFFF0000`; VMADH adds 0. lane 1: `512` -> `product[31:16] || 0` = 0, ACC `A00100000000`; VMADH adds `0xFFFF0000` (high half of -512): `A001FFFF0000`. lanes `n` = 2..7: `A00n00000000` (`(0xA000 + n) << 32`). Every VD: ACC47..31 is neither all zero nor all one and bit 47 is set, so the clamp gives 0x8000: v19 = `8000` in all lanes |
| L1d | M3's words `0x4BF32744`, `0x4BF31F4D`, `0x4BF2210E`, `0x4BF218CF` | lane 0: VMUDL `{16{0}} || 0x6000` with HI kept: `A00000006000`; VMADM +0xC000 in ACC31..0: `A00000012000`; VMADN +`0xFFFE8000` (-98304 as 32 bits): `A000FFFFA000`; VMADH +`0xFFFF0000` (`product[31:16] || 0` of -3): `A000FFFEA000` (modulo 2^32 in ACC31..0). lanes `n` = 1..7: `A00n00000000`. Every VD is the 0x8000 clamp (bit 47 set, ACC47..15 or ACC47..31 not uniform): v29, v4 and v3 = `8000` in all lanes |
| L1e | V2 `0x4A000A5D` | the V2 result (existing behaviour, identical on the family) |

## Effect on the mixer and the kernel (derived; no run consulted)

- The mixer overlay's multiply words outside its compressed-audio routine (text 0x288 to 0x547) are VMULF, VMACF,
  VMUDL, VMUDM and VMADM only; VMUDH, VMADH, VMUDN and all four VSARs sit inside the compressed-audio routine,
  which the authored guest never calls. The kernel has one VMUDL (0x094, at every command dispatch).
- VMULF and VMACF are unchanged. For VMUDM and VMADM, A1 is the plan 14-02 model's "sign-extend" accumulator
  policy, whose PCM the model proved equal to the "preserve" policy. For VMUDL the destination under A1 is the
  shifted product `x` (ACC47..16 = 0); the model's VMUDL also returns `x` (its sign extension of `product[31:16]`
  leaves a value whose 16-bit clamp is `x`). So the mixer's destination lanes and its expected PCM are unchanged by
  derivation; the mixer expectation files do not change.
- The accumulator values themselves differ (the high slice is now the product's sign extension instead of a kept
  value), and the machine digest hashes the 48-bit accumulator. Under orchestrator adjudication 2 a moved mixer
  digest pin is not re-recorded in this plan: it stops the plan and returns observed against expected. The rdpq run
  pins (plan 15-04) may move through the kernel VMUDL and are re-recorded in place as regression pins with the
  reason 'v1.3 family accumulator rule (plan 15-07)'.
- **Mixer VSAR words (orchestrator adjudication 2).** Accepting VSAR raw 8 and 9 on the family also accepts the
  four mixer VSAR words at text offsets 0x3f0, 0x3f4, 0x428 and 0x42c, because the probe runs every distinct word
  and acceptance is not gated by PC or segment. Their ledger rows are reclassified from "cut, refused" to "cut,
  incidentally accepted, never executed: the guest never sends the compressed-audio command"; VADPCM stays not
  claimed, not run and not tested (AUD-06 stays future). The ledger equation ("open plus cut rows equal the probe
  refusals") is amended by a recorded correction in the code commit: of the 11 mixer cut rows, 7 stay refused (the
  LQV rows) and 4 are incidentally accepted. The scan pins become rdpq 0, mixer 7, total 7.

## Ledger rows the rules retire (read from `docs/spec/rsp-corpus-refusals.tsv`)

All in microcode `rdpq`, requirement VID-10, phase 15, slot P15-A (V1): VSAR `0xb40` (raw 8), `0xb48` (9), `0xc6c`
(9), `0xc74` (8), `0xd54` (9), `0xd5c` (8), `0xd74` (9), `0xd7c` (8): 8 rows, which close all 28 triangle rows. The
two RESEARCH rows close with labelled text: the VSAR mapping (V1, cited oldid 5539 plus the include constants) and
the VMOV accumulator behaviour (V3, software policy: no consumer on the pinned path). The LTV row and the 7 LQV
mixer cut rows do not change.

## Decision

A1 changes only the accumulator and destination computation of the eight multiply forms, which live in
`rsp_decode_vector_multiply` together with the VSAR element handling of V1; `rsp_commit_vector_effect` already
commits a full 48-bit value per lane and needs no change. The rule fits the code task of this plan with the VSAR
change.

- accumulator rule: lands in 15-07

## Limits

Nothing here is a hardware measurement. The cited rows rest on a secondary public text at a recorded revision; the
derived rows rest on the pinned routine's register flow, which shows how the microcode reads the accumulator, not
how hardware computes it; the wrap, the out-of-range L-extract values and the refused VSAR elements are software
policy. The core's VRCP formula and the accumulator rule are not qualified against hardware.
