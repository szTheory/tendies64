# Destination element bits 8 to 15 for VMOV and the VRCP family, and LDV element 4, on the v1.3 family: cited rows and hand-derived cases

Status: expectations for VID-10 slots P15-B and P15-C (plan 15-06), committed alone before the test file that
checks them (`core/tests/test_rsp_family_decode.c`) exists. No number below is copied from an emulator run, from
the pinned corpus or from a first-run output. Every instruction word is built here from the field layout with the
arithmetic shown; every register lane, divider latch and accumulator value is derived by hand from the authored
inputs and the rules named at each row.

## Scope

The four provisional ids `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3` and its `-e4k`, `-e16k` and `-s32k` variants
(descriptor 14, machine model 22, state 27). The tests use the `-s32k` id. Two capability predicates for the exact
14/22/27 tuple select the two new rules: `t64_has_rsp_dest_element_policy` (VMOV, VRCP, VRCPL and VRCPH with a
destination element field of 8 to 15) and `t64_has_rsp_ldv_element_policy` (LDV element 4). Every earlier id keeps
the guide-transcribed refusals of `docs/spec/rsp-instructions.md` (row L1). No profile text, policy string, state
member, state version or container changes. VSAR, the multiply rules and every accumulator effect are unchanged in
this plan (slot P15-A and the accumulator rule belong to plan 15-07).

## Sources

- **n64brew wiki, page "Reality Signal Processor/CPU Core", oldid 5539** (revision timestamp
  2025-02-01T17:40:04Z), saved once by the Phase 15 research into the ignored build tree; the saved wikitext has
  SHA-256 `8c6077ce7e936dd98373fb9f62a40b4c0a08588e2f204e1b945adc9a0be7c594`, checked again before this document
  was written. Rows that rest on it are labelled **cited (secondary)**. It is paraphrased below; no long quote.
- **`docs/spec/rsp-instructions.md`** (the guide-transcribed instruction ledger of this repository): the VMOV row
  (raw `de` selects lane 0..7, `de>7` refuses), the divide-family paragraph (destination `de` selects one lane
  0..7), the LWC2 subopcode 0..3 row (LDV legal elements 0 or 8) and the reciprocal software policy section.
  These rows stay in force for every earlier id.
- The vendor RSP programmer's guide PDF was **not fetched** (Phase 14 adjudication Q1 stands). No emulator source
  was read.

## Labels

- **cited (secondary)**: follows from the oldid 5539 text named in the row; unqualified against hardware.
- **software policy, unqualified against hardware**: a decision of this repository where the cited text is silent
  or where the family deliberately does less than the cited text describes.
- **existing behaviour kept**: a rule of the core before this plan that the family keeps unchanged.
- **derived**: follows by hand from the rows above it.

## Paraphrased cited sentences

- **S-B (single-lane instructions, oldid 5539, section "Single-lane instructions").** The page lists VMOV, VRCP,
  VRCPL, VRCPH (and the VRSQ forms, VNOP and VNULL) as single-lane instructions in the format COP2, bit 25 set,
  `vt_elem` in bits 24..21, `vt` in 20..16, `vd_elem` in 15..11, `vd` in 10..6, opcode in 5..0. It says the
  destination element field is five bits wide (0 to 31), that its high bits are always ignored, and that the
  destination lane is simply the field's bits 2..0. For the source lane it gives the rule in which the
  destination field contributes only its bits 2..0.
- **S-C (scalar loads, oldid 5539, section "Scalar loads: LBV, LSV, LLV, LDV").** The page says the element field
  selects the first byte of the vector register that the load writes, that a 4-byte or 8-byte load given a lane
  position continues into the following lanes, and that the other bytes of the register are not modified. It also
  says that when the access would pass byte 15 fewer bytes are processed.

## Encodings used below (field arithmetic)

- Single-lane vector word: `(0x12 << 26) | (1 << 25) | (e << 21) | (vt << 16) | (de << 11) | (vd << 6) | function`.
  `0x12 << 26 = 0x48000000`; with bit 25 the top is `0x4A000000`. Functions: VRCP `0x30`, VRCPL `0x31`, VRCPH
  `0x32`, VMOV `0x33`, VRSQ `0x34`.
- Vector memory word: `(op << 26) | (base << 21) | (vt << 16) | (sub << 11) | (e << 7) | offset`, LWC2 `op = 0x32`
  (`0x32 << 26 = 0xC8000000`), SWC2 `op = 0x3A` (`0x3A << 26 = 0xE8000000`), LDV/SDV `sub = 3`
  (`3 << 11 = 0x1800`), the 7-bit signed offset scaled by 8 for LDV/SDV.
- BREAK: `0x0000000D` (SPECIAL function 13).

## Authored inputs (every row starts from these)

Machine: the RSP halted, PC 0, every GPR 0, the divider latches zero (`divider_input = 0`, `divider_result = 0`,
`divider_high_valid = false`), VCO, VCC and VCE zero; the row's words at IMEM 0x000 upward followed by BREAK; the
host clears HALT and runs until the RSP halts on BREAK or until the first refused fetch.

Vector registers (lanes 0..7, each lane big-endian in bytes `2*lane`, `2*lane+1`):

| Register | Lanes 0..7 |
| --- | --- |
| v1 | `0000 FFFF 8000 1234 5678 9ABC DEF0 0F0F` |
| v2 | `A000 A001 A002 A003 A004 A005 A006 A007` |
| v3 | `B000 B001 B002 B003 B004 B005 B006 B007` |
| v4 | `C000 C001 C002 C003 C004 C005 C006 C007` |
| v5 | bytes 0..15 = `50 51 52 ... 5F` (byte `k` holds `0x50 + k`) |
| every other register | all zero |

Accumulator (48 bits per lane): lane `n` holds `0x111122223330 + n` (so bits 47..16 are `0x11112222` in every lane
and the low slice is `0x3330 + n`).

DMEM: bytes `0x010 + i` hold `0xD0 + i` for `i = 0..7`; every other byte zero.

## Rule rows

### B1 VMOV with a destination field of 8 to 15 (cited (secondary), S-B)

On the family VMOV accepts `de = 8..15` and behaves exactly as the same word with `de & 7` behaves today: the
destination lane is `de & 7`, the source lane is chosen by the existing element selector of
`docs/spec/rsp-instructions.md` using `de & 7` as the lane, one destination lane and that lane's accumulator low 16
bits are written, everything else is preserved (existing behaviour kept for the effect).

| Row | Word and arithmetic | Hand-derived result |
| --- | --- | --- |
| B1a | `vmov v2[de=8], v1[e=11]`: `0x4A000000 | (11 << 21 = 0x01600000) | (1 << 16 = 0x10000) | (8 << 11 = 0x4000) | (2 << 6 = 0x80) | 0x33 = 0x4B6140B3` | destination lane `8 & 7 = 0`; e = 11 broadcasts lane `11 & 7 = 3` of v1 = `0x1234`; v2 = `1234 A001 A002 A003 A004 A005 A006 A007`; accumulator lane 0 = `0x111122221234`; lanes 1..7 unchanged |
| B1b | `vmov v2[de=14], v1[e=0]`: `0x4A000000 | 0x10000 | (14 << 11 = 0x7000) | 0x80 | 0x33 = 0x4A0170B3` | destination lane `14 & 7 = 6`; e = 0 selects the lane equal to the destination lane, 6: v1 lane 6 = `0xDEF0`; v2 = `A000 A001 A002 A003 A004 A005 DEF0 A007`; accumulator lane 6 = `0x11112222DEF0`; the other lanes unchanged |
| B1c | `vmov v3[de=15], v1[e=5]`: `0x4A000000 | (5 << 21 = 0x00A00000) | 0x10000 | (15 << 11 = 0x7800) | (3 << 6 = 0xC0) | 0x33 = 0x4AA178F3` | destination lane `15 & 7 = 7`; e = 5 is a half selector: `(5 & 3) + (7 & 4) = 1 + 4 = 5`: v1 lane 5 = `0x9ABC`; v3 = `B000 B001 B002 B003 B004 B005 B006 9ABC`; accumulator lane 7 = `0x111122229ABC`; the other lanes unchanged |

Each of B1a, B1b and B1c runs on its own fresh machine (authored inputs) followed by BREAK: the word retires, the
RSP reaches the BREAK and halts (HALT set) with no refused fetch, and every register, lane, accumulator lane, flag, divider latch and
DMEM byte not named above is unchanged.

Equivalence check (derived): the same three words with `de` reduced to `de & 7` (`0x4B6100B3`, `0x4A0130B3`,
`0x4AA138F3`) give the same results on every id today; B1a's reduced word `0x4B6100B3` is also run on the earlier
id of row L1 (L1d).

### B2 VRCP, VRCPL and VRCPH with a destination field of 8 to 15 (cited (secondary), S-B; divider values existing behaviour kept)

On the family the three reciprocal functions accept `de = 8..15` and write destination lane `de & 7`. The divider
state rules are unchanged (`docs/spec/rsp-instructions.md`, "Reciprocal and inverse-square-root software policy":
the source lane is `e & 7`; VRCPH writes the high half of the previous result and latches the source as the pending
high input; VRCPL combines a pending high input with its source and clears the flag; VRCP uses the signed 16-bit
source and clears the flag; every form writes the source value into the low 16 bits of all eight accumulator
lanes). The two reciprocal values used are the named edge results of that policy, pinned as literal anchors by
`unit.core.rsp-divider`: input `0x00000000` gives `0x7FFFFFFF` and input `0xFFFF8000` gives `0xFFFF0000`. The page
says nothing about the divider latches; they are the existing software policy.

One machine (authored inputs) runs W1, W2, W3, W4 and BREAK in order:

| Row | Word and arithmetic | Hand-derived effect |
| --- | --- | --- |
| W1 | `vrcp v4[de=9], v1[e=8]`: `0x4A000000 | (8 << 21 = 0x01000000) | 0x10000 | (9 << 11 = 0x4800) | (4 << 6 = 0x100) | 0x30 = 0x4B014930` | source v1 lane `8 & 7 = 0` = `0x0000`, sign-extended input `0x00000000`, result `0x7FFFFFFF`; v4 lane `9 & 7 = 1` = low half `0xFFFF`; `divider_result = 0x7FFFFFFF`, `divider_high_valid = false`, `divider_input` stays `0`; accumulator low slices all `0x0000` |
| W2 | `vrcph v4[de=15], v1[e=9]`: `0x4A000000 | (9 << 21 = 0x01200000) | 0x10000 | (15 << 11 = 0x7800) | 0x100 | 0x32 = 0x4B217932` | v4 lane `15 & 7 = 7` = high half of `0x7FFFFFFF` = `0x7FFF`; source v1 lane 1 = `0xFFFF` latched: `divider_input = 0xFFFF`, `divider_high_valid = true`, result unchanged; accumulator low slices all `0xFFFF` |
| W3 | `vrcpl v4[de=10], v1[e=10]`: `0x4A000000 | (10 << 21 = 0x01400000) | 0x10000 | (10 << 11 = 0x5000) | 0x100 | 0x31 = 0x4B415131` | pending high input valid: input `(0xFFFF << 16) | 0x8000 = 0xFFFF8000` (v1 lane 2), result `0xFFFF0000`; v4 lane `10 & 7 = 2` = low half `0x0000`; `divider_result = 0xFFFF0000`, `divider_high_valid = false`, `divider_input` stays `0xFFFF`; accumulator low slices all `0x8000` |
| W4 | `vrcph v4[de=12], v1[e=11]`: `0x4A000000 | (11 << 21 = 0x01600000) | 0x10000 | (12 << 11 = 0x6000) | 0x100 | 0x32 = 0x4B616132` | v4 lane `12 & 7 = 4` = high half of `0xFFFF0000` = `0xFFFF`; source v1 lane 3 = `0x1234` latched: `divider_input = 0x1234`, `divider_high_valid = true`; accumulator low slices all `0x1234` |

Final state after the BREAK halts the RSP (HALT set, no refused fetch): v4 = `C000 FFFF 0000 C003 FFFF C005 C006 7FFF`; v1, v2, v3, v5 and
every other register unchanged; every accumulator lane `0x111122221234` (bits 47..16 unchanged, low slice the last
source); `divider_result = 0xFFFF0000`, `divider_input = 0x1234`, `divider_high_valid = true`; flags and DMEM
unchanged.

### B3 Destination fields the family still refuses (software policy, unqualified against hardware)

The page says all five bits are accepted with the high bits ignored. The family accepts `de = 8..15` for VMOV,
VRCP, VRCPL, VRCPH and the VRSQ forms (VRSQ, VRSQL, VRSQH), which covers every pinned word of slot P15-B and the
retail graphics task's `vrsqh` at IMEM 0x8A4 (guest tick 494,064,960, secondary observation); fields 16..31 keep
today's refusal because no pinned word needs them and nothing in this repository checks them.

| Row | Word and arithmetic | Hand-derived result |
| --- | --- | --- |
| B3a | `vmov v2[de=16], v1[e=11]`: `0x4B610000 | (16 << 11 = 0x8000) | 0x80 | 0x33 = 0x4B6180B3` | refused at PC 0x000 before any effect: PC stays 0x000, no instruction retires, every register, accumulator lane and latch keeps its authored value |
| B3b | `vrcp v4[de=16], v1[e=8]`: `0x4B010000 | 0x8000 | 0x100 | 0x30 = 0x4B018130` | refused at PC 0x000 before any effect, as B3a |
| B3c | `vrsq v4[de=8], v1[e=8]`: `0x4B010000 | 0x4000 | 0x100 | 0x34 = 0x4B014134` | refined 2026-12-15: retires on the 14/15/22/27 tuple and writes lane `de & 7` (lane 0) with the divider's high result; every earlier profile id keeps the refusal at PC 0x000 before any effect, as B3a |

### C1 LDV element 4 (cited (secondary), S-C)

On the family LDV accepts element 4: it loads 8 bytes from DMEM into bytes 4 to 11 of the register (lanes 2 to 5),
in memory order, and leaves the other bytes of the register unchanged. No byte passes byte 15, so no wrap or
truncation question arises. The address rule (base plus offset times 8, low 12 bits) is unchanged.

| Row | Word and arithmetic | Hand-derived result |
| --- | --- | --- |
| C1 | `ldv v5[e=4], 2(r0)`: `0xC8000000 | (0 << 21) | (5 << 16 = 0x50000) | 0x1800 | (4 << 7 = 0x200) | 2 = 0xC8051A02` | address `0 + 2 * 8 = 0x010`; bytes `D0..D7` go to v5 bytes 4..11; v5 bytes = `50 51 52 53 D0 D1 D2 D3 D4 D5 D6 D7 5C 5D 5E 5F`, lanes `5051 5253 D0D1 D2D3 D4D5 D6D7 5C5D 5E5F`; every other register, the accumulator, the flags, the divider latches and DMEM unchanged; the RSP reaches the BREAK and halts (HALT set) with no refused fetch |

### C2 LDV and SDV elements the family still refuses (software policy, unqualified against hardware)

The page describes a shortened load when the access would pass byte 15; the family does not model it and keeps the
refusal. Elements that fit but are neither 0, 4 nor 8 also keep the refusal, and SDV keeps its guide-transcribed
elements 0 and 8: no pinned word needs any of them.

| Row | Word and arithmetic | Hand-derived result |
| --- | --- | --- |
| C2a | `ldv v5[e=12], 2(r0)`: `0xC8051800 | (12 << 7 = 0x600) | 2 = 0xC8051E02` (bytes 12..19 would pass byte 15) | refused at PC 0x000 before any effect; v5 keeps `50..5F` |
| C2b | `ldv v5[e=2], 2(r0)`: `0xC8051800 | (2 << 7 = 0x100) | 2 = 0xC8051902` | refused at PC 0x000 before any effect |
| C2c | `sdv v5[e=4], 2(r0)`: `0xE8000000 | 0x50000 | 0x1800 | 0x200 | 2 = 0xE8051A02` | refused at PC 0x000 before any effect; DMEM `0x010..0x017` keeps `D0..D7` |

### L1 Earlier ids keep every refusal (existing behaviour kept)

On `ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k` and `ntsc-cart-4m-openipl3-rsp-functional-v1`, each on a fresh
machine with the authored inputs:

| Row | Word | Hand-derived result |
| --- | --- | --- |
| L1a | B1a `0x4B6140B3` | refused at PC 0x000 before any effect (`docs/spec/rsp-instructions.md` VMOV row: `de>7` refuses) |
| L1b | W1 `0x4B014930` | refused at PC 0x000 before any effect (divide-family destination lane 0..7) |
| L1c | C1 `0xC8051A02` | refused at PC 0x000 before any effect (LDV legal elements 0 or 8) |
| L1d | B1a reduced, `vmov v2[de=0], v1[e=11]`: `0x4B610000 | 0 | 0x80 | 0x33 = 0x4B6100B3` | accepted as today: v2 lane 0 = `0x1234`, accumulator lane 0 = `0x111122221234`, the same result as B1a on the family; the RSP reaches the BREAK and halts with no refused fetch |

## Ledger rows each rule retires (by text offset, read from `docs/spec/rsp-corpus-refusals.tsv`)

All in microcode `rdpq`, requirement VID-10, phase 15:

- **C1 (slot P15-C, 1 row):** `0xb4c` LDV element 4.
- **B1 (slot P15-B, 10 rows):** VMOV `0xb08` (8), `0xb10` (10), `0xba4` (15), `0xbac` (15), `0xe10` (14),
  `0xe18` (14), `0xe20` (9), `0xe28` (8), `0xe30` (11), `0xe38` (10).
- **B2 (slot P15-B, 9 rows):** VRCPH `0xb60` (15), `0xb70` (15), `0xb80` (8), `0xb8c` (10), `0xb9c` (12); VRCPL
  `0xb68` (15); VRCP `0xb78` (8), `0xb88` (10), `0xb94` (12).

20 rows in total. The 8 slot P15-A rows (VSAR raw elements 8 and 9) stay open for plan 15-07; the 11 mixer cut rows
and the LTV row do not change.

## Cut consequence

The VID-10 block (plans 15-06 to 15-09) is resolved together or cut together. If it is cut after this plan lands,
the cut commit (written by the orchestrator in a reserved slot) reverts this plan's family decode change, with its
seals restored in an isolated commit, so that all 28 triangle refusals return and all 28 ledger rows move to cut
together; no partial resolution remains.

## Limits

Nothing here is a hardware measurement. The cited rows rest on a secondary public text at a recorded revision; the
refusals of B3 and C2 and the divider latches are software policy. The microcode claim wording is carried by the
family section of `docs/spec/rsp-instructions.md`, not by this expectations file.
