---
phase: 13-corpus-and-queue-transport
plan: 06
subsystem: corpus
tags: [ucode, refusal-scan, decode-table, ledger, vadpcm-cut]
status: complete
requires:
  - phase: 13-corpus-and-queue-transport
    provides: plan 13-05 six built segments, t64-ucode target
provides:
  - scripts/ucode_decode_table.py (authored RSP decode table, field tuples only)
  - scripts/ucode-scan.py (--extract --classify --empty-table --agree --ledger --selftest)
  - core/tests/test_ucode_scan.c (probe of every distinct word on the starting profile)
  - docs/spec/rsp-corpus-refusals.tsv (60 rows: 39 refused words, 18 register rows, 3 research or limit rows)
  - CTest repo.ucode-scan-extract, unit.core.ucode.probe, repo.ucode-refusal-scan, repo.ucode-scan-selftest
  - AUD-06 (VADPCM cut in writing) and the Phase 15 triangle reservation note
affects: [13-09, 13-12, 13-15, 14, 15]
actuals:
  tokens: 40000
  tasks: 4
  commits: 5
plan_head_before: e4b8eca81ea866f50bb602be6301bbd62266483a
plan_head_after: 78f95ef45fb24d29f9ab7a830790ef282958ad78
requirements-completed: [UCODE-03]
key-files:
  created: [scripts/ucode_decode_table.py, scripts/ucode-scan.py, core/tests/test_ucode_scan.c, docs/spec/rsp-corpus-refusals.tsv]
  modified: [core/CMakeLists.txt, runner/CMakeLists.txt, scripts/check-test-inventory.sh, scripts/preflight-regexes.txt, .planning/ROADMAP.md, .planning/REQUIREMENTS.md]
key-decisions:
  - "VADPCM is cut in writing (AUD-06): the 11 mixer words all sit in the decompress routine; compressed waveforms refuse and AUD-04 uses raw PCM."
  - "The 28 rdpq words are owned by VID-10 in Phase 15 (slots P15-A VSAR, P15-B VMOV and VRCP family, P15-C LDV element 4) and are cut with it."
metrics:
  completed: 2026-12-01
---

# Phase 13 Plan 06: Refusal scan, probe and ledger

Every instruction word of the three pinned microcode text segments (162 + 840 + 942 = 1944 words, 1195 distinct) is
classified by a table authored from the specification and probed on the core; the two agree on all 1195 words, and
each of the 39 refused words, each register access and each research item has an owner or a written cut.

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1 | 616e0e0 | authored RSP decode table and the corpus scan extract and classify tracer |
| 2 | 1131283 | core probe of every distinct microcode word and the refusal scan test names |
| 3 | 9084d63 | refusal ledger with 39 refused-word rows, register rows and research rows |
| 4 | a7ba33a | cut VADPCM in writing (AUD-06) and record the Phase 15 triangle reservation |
| fix | 78f95ef | preflight ctest counts include the fixture setup tests CTest adds |

## Source consultation order (for judging independence)

1. docs/spec/rsp-instructions.md in full (the ledger the table transcribes) and the plan text.
2. 13-LENS-corpus.md D10 to D12 (scan design, counts and offsets; read before authoring the table, so the 39 and the
   0 / 11 / 28 split were known in advance).
3. The table was then written from the specification ledger plus the general MIPS and RSP field layout, without opening
   core/t64_rsp.c in this plan.
4. Only afterwards the core test fixtures (test_rsp_multiply.c, test_sp_dma.c) were read, to build the probe harness.

Independence is weak and stated in the table's docstring: the author of the table had read the core in earlier phases
and the lens had published the counts first. The first classification printed 39 refused words (0 / 11 / 28) and every
offset equal to the lens; the probe then agreed with no table edit. The specification ledger, not the core, owns the
mnemonic and field names. Forms where the specification is silent (the element of LPV, LUV, LHV, SPV, SUV, SHV other than
0) are classified UNSPECIFIED and make the scan fail; the corpus hits none (0 unspecified words).

## Task 1 (tracer): RED then GREEN

- `--extract`: `1944 words in total (kernel 162, mixer 840, rdpq 942), 1195 distinct` (the 1195 is a regression pin of the
  pinned bytes, not an independent fact).
- RED (`--classify --empty-table`, exit 1): kernel 162, mixer 840, rdpq 942 words all unclassified (1944 unclassified).
- GREEN (authored table, exit 0): kernel 162 accepted, 0 refused; mixer 829 accepted, 11 refused-by-spec; rdpq 914
  accepted, 28 refused-by-spec; refused-by-spec total 39, unspecified 0, unclassified 0 (regression pin of the bytes).
- `grep -c -E '0x[0-9a-f]{8}' scripts/ucode_decode_table.py` prints 0; `git ls-files build` prints nothing.

## Task 2: probe and agreement

Honest RED note: the first probe run produced no behavioural disagreement. Before the probe output existed, `--agree`
exited 2 (probe output missing), the setup RED. The first probe run then read: 1195 distinct words probed, 37 refused
distinct words (the 39 refused words share 37 distinct encodings), and `--agree` reported 0 disagreements, 0 missing.
No table or classifier text fix was needed. Disagreement, missing-word, dropped-row, extra-row, wrong-field, closed-row,
retired-row, vocabulary, tenth-column and raw-token controls are in `--selftest` (14 controls on synthetic words built
from fields), and the probe asserts its two authored controls (VADD retires; VSAR raw element 8 refuses as an
unsupported opcode) before the corpus words. Probe native time about 0.01 s; COST 0.1, TIMEOUT 20 (literals).
`grep -c -E '0x[0-9a-f]{8}' core/tests/test_ucode_scan.c` prints 1 (the authored BREAK word only; the control words are
built from fields). The probe output sits under the CMake binary directory; no ucode-scan file is tracked.

## Task 3: ledger

60 data rows: 39 refused-word rows (mixer 11, status cut, requirement and phase none; rdpq 28, VID-10 phase 15, open,
slot named, consequence ends "if VID-10 is cut the triangle command refuses and passthrough triangles are unaffected"),
18 REGISTER rows (RSP-06: BREAK resume, the assertion-path BREAK and the two status-write sites; four DMA register sites, one with the
overlay IMEM exclusion, plus the DMA span row for RSP-07; DPC END three sites and DPC START one for VID-08; three DP
register reads for CORE-07; mixer LTV alignment cut with VADPCM; JR targets as a driver-dependent row) and 3 RESEARCH rows
(VSAR raw elements 0 to 2 write-back, VMOV accumulator behaviour, one VER-08 limit row for silent gaps in accepted
opcodes). Offsets match the lens fan-out table exactly (count equals the 39 refused words, no STOP condition). Dropped row,
extra row and wrong field each make the real ledger fail with their own message (checked on in-memory copies); the ledger
holds no eight-hex-digit token. `repo.ucode-refusal-scan` runs `--agree --ledger`.

## Task 4: planning text

AUD-06 added to REQUIREMENTS.md Future requirements and to the ROADMAP Backlog line (heading found by text); one v1.3
execution note records the Phase 15 reservation (P15-A, P15-B, P15-C; cap 14 plans; VID-10 first cut). Diff: three added
lines plus the one extended backlog line. No Phase 14 or 15 plan file touched. The RSP-07 exclusion edits remain plan 12's.

## Verification

- `ctest -R '^(repo.ucode-scan-extract|unit.core.ucode.probe|repo.ucode-refusal-scan|repo.ucode-scan-selftest)$'`: 4 of 4
  passed (logs copied under build/ucode-scan); `sh scripts/check-test-inventory.sh --preset gate`: PASS count=367.
- `python3 -B scripts/lint-plans.py --phase-dir ...`: findings=0.
- `sh scripts/preflight.sh --no-replay --base HEAD --phase-dir .planning/phases/13-corpus-and-queue-transport`: `[preflight] PASS`
  (16 s). Base HEAD per the orchestrator decision on F-143; the first attempt exposed a ctest-counts finding (CTest adds the
  fixture setup names), fixed in 78f95ef (probe 2, scan 3, prefix row 8).
- `sh scripts/pii-scan.sh --tree`: findings=0 before every commit.
- No manifest row edited, so the oracle authority test was not re-run beyond the preflight oracle-authority step (ok).

## Deviations from Plan

1. [Task order] Task 2's refusal-scan command ran `--agree` only until the ledger existed; Task 3 switched it to
   `--agree --ledger`. Needed because the ledger is Task 3's file.
2. [Rule 3] `scripts/preflight-regexes.txt` counts were corrected after the preflight run (fixture setup tests); fix commit 78f95ef.
3. The probe's RED was a missing-output setup failure, not a disagreement (see Task 2): the table and core agreed on the first run.

## Pending ORCHESTRATOR-ONLY items

- Push and hosted CI. The ledger and probe re-pointing to the new profile family belongs to plan 13-09.

## Known Stubs

None.

## Threat Flags

None. T-13-21 to T-13-24 handled as planned: labels only, literal-word greps, pii scan, words under the ignored tree.

## Self-Check: PASSED

The five commits are ancestors of HEAD; the four created files exist; the four test names pass.
