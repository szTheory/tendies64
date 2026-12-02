---
phase: 15-rdpq-command-stream-and-close
plan: 08
subsystem: rdp
tags: [vid-10, triangle, rdpq, expectations-first, rational-model, tolerance, manifest]
status: complete
requires:
  - phase: 15-rdpq-command-stream-and-close
    provides: plan 15-07 (accumulator rule A1 landed, decision line 'lands in 15-07', A2 vertices), plans 15-03/15-04 (rdpq guest, builder and handler rules)
provides:
  - fixtures/qtri/qtri_model.py (standard-library rational model, --selftest-anchors, --selftest, --emit)
  - fixtures/qtri/qtri_layout.inc (authored constants; slot and flags words derived from the pinned overlay source)
  - docs/spec/triangle-reference.md (scope, cited layout, hand rows, written tolerance, guard band 0, controls)
  - fixtures/qtri/qtri.expected.json (packet words with per-field tolerance, 16 by 16 pixel table)
  - fixtures/qtri/qtri.S and qtri.ld (authored guest, two variants; no run)
  - scripts/build-qtri-fixture.sh, target t64-phase15-qtri-fixture, manifest rows qtri-rom and qtri-wrong-vertex-rom (73 entries)
  - repo.qtri-model-selftest and repo.qtri-qualify (inventory 445)
affects: [15-09, 15-11, 15-12]
actuals:
  tokens: 28835
  tasks: 4
  commits: 6
plan_head_before: 9743952d0e78965f9322b340443c3ff26d89c516
plan_head_after: 91c5e107b4b02c2841b8131fbb9eef4a519e7edb
requirements-completed: [VID-10]
requirements-partial: []
key-files:
  created: [fixtures/qtri/qtri_layout.inc, fixtures/qtri/qtri_model.py, fixtures/qtri/qtri.expected.json, docs/spec/triangle-reference.md, fixtures/qtri/qtri.S, fixtures/qtri/qtri.ld, scripts/build-qtri-fixture.sh]
  modified: [fixtures/manifest.json, core/CMakeLists.txt, runner/CMakeLists.txt, scripts/check-test-inventory.sh, scripts/preflight-regexes.txt, docs/evidence/phase13-bases.txt]
key-decisions:
  - "Tolerance derived by written error analysis of the routine's reciprocal before the guest: Y fields, lft, opcode and the X fields exact (0 LSB); DxHDy 0 LSB (EX = 0); DxMDy 9 LSB (derived interval -9..-2); DxLDy 8 LSB (derived interval 1..8). The research's starting point of 8 LSB for every slope does not cover DxMDy and is replaced. The only assumption (T-A1) is a first-estimate relative error of at most 2^-8."
  - "Pixel layer exact with guard band 0: every sample of every row is at least 1/8 pixel from each decision boundary, and the largest edge shift a within-tolerance word can cause is below 2^-9 pixel."
  - "Target 16 by 16 RGBA16 (not 8 by 8), so overdraw right of x = 8 or below y = 8 is visible inside the scissor; the 8 by 8 block of R-7 is its top-left corner. Both dither selects are disabled in SetOtherModes so the colour is the plain RGBA5551 packing 0x07C1."
  - "Authored overlay words: triangle-data word 0 = 0xDF000000 plus slot field 0x000/0x020/0x040 (DMEM distance from the first slot; slots at 0x390/0x3B0/0x3D0, nm-checked by the builder); Z word 0 with clip byte 0 (byte 7 is forced to 0xFF by the handler); triangle word 0xDE000800 (raw opcode 0x08, tile 0; the routine ORs in lft and the level bits, which are 0 because the SetOtherModes handler clears the cached mode byte)."
  - "The model's left-flag rule follows the pinned routine (lft = 1 when the middle vertex lies right of the major edge). The Phase 7 raw contract wording reads lft the other way; recorded as a finding in the reference document, not resolved here."
deviations:
  - "[Finding, recorded] The plan's truth says rdp.md makes the four Z-bearing variants refuse. That holds for V3 and V4 only. The si-v3 family is a copy of the si-v2 ids, which carry the V7 depth policy, under which the Z triangle opcodes are accepted. The reference document records this; the minimum leaves Z out anyway."
  - "[Finding, recorded] Left-flag conflict: the Phase 7 raw contract (07-04 word table; 07-05 witness 0x0A80002000100000 with a right-side major edge) reads lft = 1 as right-major. The pinned routine emits lft = 0 for the R-7 triangle, whose major edge is on the right. The model follows the routine because the packet layer compares the routine's bit. If the core's raster follows the Phase 7 reading, plan 15-09's pixel layer is expected RED (triage, numbered fix plan). The core was not read to check this."
  - "[Budget] Hosted estimate (0.09 + 1.12) x 3.5 = about 4.2 s against the plan allowance of 2 s. The qualify check is a copy of the rdpq one (tool receipts, ucode --qualify, nm cross-check), which measures the same 1.1 s at the current load, so it was not trimmed. The running phase sum stays far under 60 s."
  - "[Scope, additive] The anchor set has 15 hand rows (the plan asks for at least three): besides R-7, the right triangle and the mirror, it holds the wrong-vertex words, the three slope intervals, the SetCombine word, the colour and the packet position."
  - "[Scope, additive] The expected file also holds the packet position in the RDP buffer (index 14 of 19 words, 0x00300070, final DPC END 0x00300098), from the handler rules of docs/spec/rdpq-stream-cases.md, so plan 15-09 can locate the packet without searching."
  - "Commit trailers say 'Claude Opus 5.5', as in 15-06 and 15-07 (the harness attribution rule; the executor brief says Sonnet)."
verification:
  - "RED: the anchors against an empty model failed 8 of 8 (first anchor list) and 15 of 15 (final list, model functions replaced by empty stubs). GREEN: --selftest-anchors PASS (15 cases); --selftest PASS (19 cases: anchors, layout contract, standard-library imports, byte equality with qtri.expected.json)."
  - "Commit A (model) 02476cc062cdc0c1f7e6826f61e3a2335c5b1680: only fixtures/qtri/qtri_layout.inc and fixtures/qtri/qtri_model.py. Commit B (expectations) 8af10629c469b7728e2489484f0e2691213d012e: only docs/spec/triangle-reference.md and fixtures/qtri/qtri.expected.json. A is an ancestor of B; B is an ancestor of the guest's first commit 77011c1 and of the builder and manifest commit 0481041. The four expectation files are unchanged since B."
  - "Task 1 verify blocks both exit 0. Claim line count 1, named first-failing row count 1, oldid 5765 cited; guest and builder were not tracked at that point. Saved oldid 5765 copy matched SHA-256 b401db17...1251678."
  - "Task 2: both variants assemble with the pinned Binutils 2.45; the slot words disassemble as 0xDF000000/0xDF000020/0xDF000040 and the triangle word as 0xDE000800; fixtures/qrdpq, qmix and qtrace unchanged against the plan base. No ROM ran."
  - "Task 3: both ROMs build, differ, and rebuild byte-identically (qtri-rom c06d0d3ff9b71d516d3a618e3c0a8c708563f1d9f88957ecf95e081e040a2596, 11200 bytes; qtri-wrong-vertex-rom 54f083117a1edf90b73a97909c540d70ce6048c4c3c5746c71a0c683318943f9, 11208 bytes; source-content SHA-256 91f5c0c7...28f9). harness.rdp-oracle-authority green right after the append; the manifest diff is additions only; manifest 73 entries; scripts/build-qrdpq-fixture.sh unchanged. Five-name ctest green; inventory PASS count 445 = 443 + 2."
  - "Task 4: record commit 91c5e10 changes only docs/evidence/phase13-bases.txt; verify block exit 0; gov.claims/rights/pii/manifest.repo and harness.rdp-oracle-authority green; build-ucode --check-tracked clean; PII scan findings 0; digest sweep (base 30bbc903) 2362 shared lines, 0 differences, 370 head-only lines; plan lint findings 0; no core/tests file names a triangle observer."
  - "Preflight --no-replay --base HEAD --phase-dir: PASS (124 s). Skipped: linux-compile and ucode-linux-preprocess (nothing changed since base HEAD), post-gate-replay (--no-replay). The default-base result is in the Self-Check section."
---

# Phase 15 Plan 08: VID-10 rational triangle model, written tolerance and the triangle guest Summary

The independent triangle reference was obtained before any guest existed: the rational model and the hand rows
were committed first (A), then the written tolerance, the reference document and the expected file (B), and only
then the guest, the builder and the two build-only ROM rows. Nothing ran on the core.

## RED and GREEN

- **RED.** `qtri_model.py --selftest-anchors` against an empty model: `qtri model anchors: 8 of 8 FAILED` for the
  first anchor list. Against the final 15-row list, with the model functions replaced by empty stubs:
  `qtri model anchors: 15 of 15 FAILED`.
- **GREEN.** `qtri model anchors: PASS (15 cases)` and `qtri model selftest: PASS (19 cases)`.

The `--selftest` byte equality with `qtri.expected.json` shows only that the model reproduces the file it emitted.
The independent evidence rests on the hand-derived anchor rows of `--selftest-anchors`:
- the R-7 unit-square-aligned triangle (W0 to W3 and its 40-pixel table);
- the right triangle with exact slopes (8,0), (0,16), (32,32) (32 pixels);
- the mirrored triangle with left flag 1 (40 pixels);
- the wrong-vertex words, the three slope intervals, the SetCombine word, the colour `0x07C1` and the packet
  position.

## Commits

| Commit | What |
| --- | --- |
| 02476cc | model and layout include alone (commit A, recorded as '- qtri model commit:') |
| 8af1062 | reference document and expected file alone (commit B, '- qtri expectations commit:') |
| 6e36cc9 | repo.qtri-model-selftest registration, inventory line, count row |
| 77011c1 | guest and linker script (no run) |
| 0481041 | builder, two manifest rows, CMake target, repo.qtri-qualify |
| 91c5e10 | the two record lines in docs/evidence/phase13-bases.txt |

Record lines:
- `- qtri model commit: 02476cc062cdc0c1f7e6826f61e3a2335c5b1680`
- `- qtri expectations commit: 8af10629c469b7728e2489484f0e2691213d012e`

## Per-field tolerance (derivation summary)

The routine forms a 16-bit table estimate Q of 2^31 / EY, which the refinement identity's own scale fixes. It
refines Q once as X * (2 - R*X), with two truncations and an extra raw unit, then multiplies by EX and truncates.
Written out, the slope error is E = s * B - t3 - t2 * EX / 2^16, where:
- B = 2 (1 + d0)(1 + t1) - 2^16 d0^2;
- B lies in [0.9921875, 4.015625) for |d0| <= 2^-8 (assumption T-A1).

| Field | Tolerance (LSB of the field) |
| --- | --- |
| YL, YM, YH, lft, opcode | exact |
| XH, XM, XL | 0 (whole-pixel top Y makes the offset product zero; exact shifts) |
| DxHDy | 0 (EX = 0) |
| DxMDy | 9 (derived interval -9 to -2) |
| DxLDy | 8 (derived interval 1 to 8) |

- **Pixel layer:** exact, guard band 0. Every row's least sample-to-boundary distance is 1/8 in rows 0 to 8.
- **The tolerance is never widened after a run.**

## Slot and flags encodings (recorded as authored)

- **Triangle-data word 0:** `0xDF000000 | slot`, with slot 0x000, 0x020 or 0x040 (DMEM 0x390, 0x3B0, 0x3D0,
  nm-checked).
- **Vertex words:** X/Y `(X << 16) | Y` in quarter pixels. The Z word is 0 and its clip byte 0; the handler
  forces the reject byte to 0xFF. RGBA, S/T, W and INV_W are 0.
- **Triangle word:** `0xDE000800`.

## Hosted seconds

- **This plan:** repo.qtri-model-selftest 0.09 s and repo.qtri-qualify 1.12 s natively, so about 4.2 s hosted
  at x3.5. That is over the 2 s allowance (deviation).
- **Running Phase 15 sum:** about 13.6 s (13.50 s measured by 15-05, plus 15-06 and 15-07), plus 4.2 s, gives
  about 17.8 s of 60.

## Orchestrator actions

- Push (the executor did not push).
- Watch the hosted pair. repo.qtri-qualify on both hosts is the cross-host ROM identity that plan 15-12 reads.
  This plan changed CMake files but no C file.
- Keep VID-10 Pending until 15-12.

## Traps for later plans

- **15-09 (left flag).** The left-flag conflict is the most likely first RED. The routine emits lft = 0 for the
  R-7 triangle (major edge right), while the Phase 7 contract reads lft = 1 as right-major. If the pixel layer
  shows no pixel or the complement span, triage it as a core defect against decision 5. Do not change the model
  or the tolerance.
- **15-09 (inputs).** The packet is expected at RDP buffer index 14 (`0x00300070`), the stream is 19 words, and
  the final DPC END is `0x00300098`. Results block: done magic `0x51545249`, the SyncFull observation at
  `0x00180100` with the qrdpq field offsets (k = 0 only), and timeout markers 1/2/3, 16, 32 and 48.
- **15-09 (judge).** The judge must print "completed", "refusal count" and "kernel idle pc" first. The earlier
  id's named row is `FAIL kernel idle pc: got 0x14, want 0x18`.
- **15-09 (expected slope values).** The derived intervals predict that DxMDy and DxLDy are never exactly -2 and
  +2: the routine is low by 2 to 9 LSB on M and high by 1 to 8 LSB on L. An exact match on those fields would
  itself call for a second look.
- **Rebuilds.** The builder's source-content hash covers scripts/build-qtri-fixture.sh. Editing the builder,
  the guest or the include moves the manifest rows.
- **15-11.** The core/CMakeLists.txt insertion (39 lines after the qrdpq target) shifts the lines that
  perf-baseline cites again; 15-11 re-points them.

## Self-Check: PASSED

- All six commits are ancestors of HEAD (02476cc, 8af1062, 6e36cc9, 77011c1, 0481041, 91c5e10).
- All seven created files exist.
- Preflight `--no-replay --phase-dir` with the default base (9743952) failed only at linux-compile. The failure is F-143: format-truncation in runner/tests/test_state_runner.c in the local aarch64 container. This plan changed no C file; the stage ran because core/CMakeLists.txt changed. The rerun with `--base HEAD` passed (124 s). Hosted gate-linux (x86_64) is the compile authority.
- No ROM ran.
