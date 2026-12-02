# RSP-assembled triangle against the independent model: the run, its controls and the observed ledger (VID-10)

Status: recorded by Phase 15 plan 09, the run of the triangle guest on the core after fix plan 15-13. Claim
wording, exactly:

unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest

Nothing is claimed about libdragon software, games, rendering quality, accuracy or hardware compatibility.

## Evidence tier

Tier: agreement with an authored independent model within the stated tolerance (partly independent: same layout source family as the core's spec), never hardware truth.

The tier was decided by ancestry, not by the run:
- `docs/evidence/phase13-bases.txt` records `- qtri expectations commit: 8af10629c469b7728e2489484f0e2691213d012e`
  (the reference document and the expected file). The `- qtri model commit:` line (`02476cc0...`, the model and
  the layout include) precedes it.
- `git merge-base --is-ancestor 8af10629c469b7728e2489484f0e2691213d012e 77011c102be29461920817265a348239c44c8d5c`
  succeeds. 77011c1 is the first commit of the guest `fixtures/qtri/qtri.S`.
- The four expectation files are byte-identical at this run's base and at the expectations commit:
  - `fixtures/qtri/qtri_model.py`;
  - `fixtures/qtri/qtri_layout.inc`;
  - `fixtures/qtri/qtri.expected.json`;
  - `docs/spec/triangle-reference.md`.
  No correction commit was needed or made.

The claim names only what passed: one flat edge-only triangle (opcode 0x08). The shaded case was not attempted
(see below). This document holds no expectation. The run numbers it records are regression pins, in the labelled
section at the end.

**History of the run, recorded rather than hidden.** The first family run of plan 15-09 failed pixel rows 0 to 7.
The packet layer passed field by field. Re-derivation from the cited layout left the model, the tolerance and the
guest unchanged, so the plan stopped and returned observed against expected (category 2, a raster defect of an
accepted opcode). Fix plan 15-13 then derived the family edge rule from the cited layout and the pinned routine's
emission rule:
- lft 1 means the major edge is the left end of the span;
- the minor edge starts at XM above YM and at XL from YM.

15-13 committed that rule as expectations (`docs/spec/rdp-family-triangle-cases.md`) before the code. This run is
the resumed run on that core. The qtri model, tolerance and expected file were not touched at any point.

## Run identity

| Item | Value |
|------|-------|
| ROMs (build-only manifest rows, never committed or uploaded) | `qtri-rom` (accepted), `qtri-wrong-vertex-rom` (control, assembler symbol `QTRI_WRONG_VERTEX`) |
| Profile of the claim | `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k` (provisional v1.3 family id) |
| Earlier id of the RED control | `ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k` |
| Observer | `core/tests/test_qtri_observer.c` (`unit.core.qtri.observe`, fixture `t64_qtri_results`); each ROM and id runs once |
| Judge | `fixtures/qtri/qtri_judge.py` (`repo.qtri-check`, `repo.qtri-controls`); imports `qtri_model` and reads `qtri.expected.json` unchanged |
| Records | three JSON files under the build tree (`qtri-records/main.json`, `wrong-vertex.json`, `legacy.json`); never evidence uploads, never tracked |

The observer advances the machine one guest tick at a time. Independently of the guest, it samples:
- every SP DMA descriptor that becomes active: bank, destination, length, RDRAM span, RSP PC and halt state, and
  whether an IMEM destination ever covers the PC while the RSP runs;
- every JR the RSP retires (site and target);
- every refused RSP attempt (tick, PC and reason kind; no instruction word is recorded) and every RDP refusal;
- every MI DP pending rising edge, with the DPC registers and the SP status at that tick;
- the DPC registers at each SyncFull completion.

After the completion break it reads, directly from RDRAM and not through the rasteriser:
- the RDP buffer from its authored base `0x00300000` to the final DPC END, where it locates the triangle packet
  by its opcode byte;
- the 16 by 16 RGBA16 target at `0x00110000` and the two guard words;
- the final DPC registers.

## RED on the earlier id

The accepted ROM on `ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k`:
- First FAIL line: `FAIL kernel idle pc: got 0x14, want 0x18`. This equals the row named in advance in
  `docs/spec/triangle-reference.md`.
- `completed` and `refusal count` PASS.
- Timeout marker 3, no DP interrupt, and no RDP command ran: no packet, and the target was never cleared.

## Compare points and result (family id)

The judge prints 43 rows. All 43 are PASS (`qtri record PASS`):
- **completed, refusal count 0, kernel idle pc 0x18**, and the guest schedule finished (variant 0, no timeout
  marker, done magic `0x51545249`).
- **Packet position:** one triangle command at index 14 (`0x00300070`) of the RDP buffer.
- **Packet fields:** the observed words are `0800002000100000 0000000000020006 0008000000000000 00080000fffdfff9`.
  The differences in this table are observed raw minus model raw, in LSB of each field:

  | Field | Difference | Tolerance (written, `docs/spec/triangle-reference.md`) |
  |-------|-----------|-----------|
  | opcode, lft, YL, YM, YH | 0 | exact |
  | level, tile and reserved bits of word 0 | 0 | exact |
  | XL, XH, XM | 0 | 0 LSB |
  | DxHDy | 0 | 0 LSB |
  | DxLDy | +6 | 8 LSB (derived interval 1 to 8) |
  | DxMDy | -7 | 9 LSB (derived interval -9 to -2) |

  The left flag is 0, as the model and the routine predict. Both inexact slopes lie inside their derived
  intervals and neither is exact, as the error analysis predicts.
- **Pixels:** all 16 rows of the target equal the model's table exactly (guard band 0). There are 40 pixels at
  `0x07C1`: rows 0 to 7 at x 6..7, 4..7, 2..7, 0..7, 0..7, 2..7, 4..7 and 6..7. The other 216 pixels keep the
  clear `0x0001`. The guard words before (`0x0010FFFC`) and after (`0x00110200`) are unchanged.
- **DP interrupt count 1.**
- **Final DPC:** END and CURRENT `0x00300098` (observer). The word after the stream keeps the authored fill
  `0xA5A5A5A5`.
- **RSP:** IMEM destinations outside the PC at issue, JR targets inside the loaded text, SP DMA spans after kernel
  start inside RDRAM and 8-aligned, and the SP DMA log complete.

## Observed summary

- **Refusal count:** 0, both RSP and RDP, on the accepted ROM, the wrong-vertex ROM and the earlier id.
  Resource-limit yields: 0.
- **IMEM-destination SP DMA descriptors:**
  - Destination 0x000, 648 bytes (the kernel text). PC at issue 0x000, RSP halted.
  - Destination 0x000, 4096 bytes (boot). PC at issue 0x000, RSP halted.
  - Destination 0x288, 3120 bytes (the rdpq overlay text). PC at issue 0x248 (the kernel DMA helper), RSP
    running. The destination 0x288 to 0xeb7 does not contain the PC.

  This is an observation of this run, not a pin. No IMEM destination covered the PC at any tick, and the
  `ACTIVE_IMEM_WRITE` exclusion was not reached.
- **JR targets:** 32 distinct (site, target) pairs, targets 0x004 to 0x744, all below the text end 0xeb8.
  - Kernel sites 0xcc, 0x1d4, 0x1f0 and 0x264: 23 pairs.
  - Overlay sites 0x438, 0x5c4, 0x73c, 0x768 and 0xe50: 9 pairs.
- **SP DMA RDRAM spans after kernel start:** 19 descriptors, all inside RDRAM and 8-aligned.
  - 18 were issued from the kernel DMA helper (PC 0x248).
  - One was issued from overlay PC 0x5e8: the 32-byte triangle packet out to `0x00300070`.
  - The others are the queue reads (256 bytes at `0x00200000` and `0x002000B8`), the overlay data and text in, the
    dummy header out, the syncpoint word in, the SyncFull state out and the staged RDP words out (`0x00300000` to
    `0x00300098`).
- **RDP command counts (observation):** 16 commands (the four packet words are one command), one fill and one
  SyncFull completion.

## Controls

| Control | Required result | Observed |
|---------|-----------------|----------|
| Doctored record, DxLDy set to the model value plus 9 LSB (one beyond its tolerance) | exactly one FAIL, its own row | exactly one FAIL, `DxLDy (word 1 bits 31..0) within 8 LSB` |
| Doctored record, one pixel (x 9, y 3) | exactly one FAIL, its own row | exactly one FAIL, `pixel row 3` |
| Doctored record, DP interrupt count plus one | exactly one FAIL, `DP interrupt count` | exactly that one FAIL |
| Wrong-vertex ROM (vertex B moved 2 pixels right) | the accepted-ROM judge reports FAIL, including XL | FAIL for XL (+131072 LSB, that is 2 * 2^16), DxLDy and DxMDy, pixel rows 1 to 6 (32 written pixels) and the variant word; refusal count 0 |
| Accepted ROM on the earlier si-v2-s32k id | first FAIL line `FAIL kernel idle pc: got 0x14, want 0x18`, completed and refusal count PASS | exactly that |

A doctored copy of the record with one pin changed (completion tick plus one) exits non-zero with a
`regression pin DRIFT` line. The pin section is asserted apart from the contract rows. Swapping the wrong-vertex
record in as the main record makes `--check-controls` fail on the undoctored row and on the three doctored rows.

## Shaded case

shaded case: not attempted (scoping, decision 5)

## Limits

These are the limits of decision 6 that apply to this run.
- **Scope.** The triangle claim is the flat edge-only case only: one triangle at whole-pixel vertex Y. No Z, no
  texture and no shade values are compared.
- **Tolerance.** The packet layer passes within the written tolerance of `docs/spec/triangle-reference.md`
  (exact for the Y fields, the flags and the three X fields; 8 LSB for DxLDy and 9 LSB for DxMDy). The tolerance
  was committed before the guest existed and was not widened.
- **RSP semantics.** The destination-bit semantics of VMOV and the reciprocal family, and LDV element 4, are
  cited (secondary) or labelled software policy in `docs/spec/rsp-family-decode-cases.md`. The VSAR raw slices are
  cited (secondary) and the VMOV accumulator row is software policy in
  `docs/spec/rsp-family-accumulator-cases.md`.
- **Not qualified against hardware.**
  - The accumulator rule A1.
  - The core's VRCP formula.
  - The divider's first estimate, which enters the error analysis only through assumption T-A1.
- **Raster policy.**
  - The core's 16-sample coverage rule is its own policy, and the model uses the same rule.
  - The signed encodings and the colour packing are software policy.
  - The family edge rule of plan 15-13 is derived from the cited layout and the pinned routine's emission rule.
    The earlier-id reading is recorded as the conflicting Phase 7 rule.
- **Excluded or not modelled.**
  - The active-PC IMEM overwrite is excluded (`ACTIVE_IMEM_WRITE`); this run never reached it.
  - SP DMA arbitration (`sp-dma-beat-priority-v1`) is software policy, unqualified against hardware.
  - SP DMA register read-back is not modelled.
- **DPC rules.** The DPC pending, incremental END and busy rules of plan 15-01 are software policy where the cited
  text is silent.
- **Not used.** The runner raw-capture bundle is not used. The observer reads RDRAM directly.

## Regression pins (never expectations)

Each line below was recorded from the resumed passing run of the accepted ROM on the family id, after plan
15-13. `repo.qtri-check` asserts each one in a separate section that names them pins. The first 15-09 run, on the
core before 15-13, had the same ticks and a different digest. Its numbers are not pins.

- regression pin (recorded on a provisional id; never cross-phase evidence): completion tick 560060
- regression pin (recorded on a provisional id; never cross-phase evidence): SyncFull completion tick 559758
- regression pin (recorded on a provisional id; never cross-phase evidence): MI DP rising-edge tick 559758
- regression pin (recorded on a provisional id; never cross-phase evidence): SP DMA descriptor count 32
- regression pin (recorded on a provisional id; never cross-phase evidence): packet field differences from the model in LSB: DxLDy +6, DxMDy -7, every other field 0
- regression pin (recorded on a provisional id; never cross-phase evidence): final machine digest a3306f5e217b04edae24807472460c2082e83ab59fcf0818f49e448589178a04
