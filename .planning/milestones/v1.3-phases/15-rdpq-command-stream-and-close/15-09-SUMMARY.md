---
phase: 15-rdpq-command-stream-and-close
plan: 09
subsystem: rdp
tags: [vid-10, triangle, observer, judge, controls, regression-pins, expectations-first, resume]
status: complete
requires:
  - phase: 15-rdpq-command-stream-and-close
    provides: the 15-08 model, reference, expected file, guest and ROM rows; the 15-13 family edge rule
provides:
  - core/tests/test_qtri_observer.c (unit.core.qtri.observe, fixture t64_qtri_results)
  - fixtures/qtri/qtri_judge.py --check (repo.qtri-check) and --check-controls (repo.qtri-controls)
  - docs/spec/triangle-run.md (tier by ancestry, observed summary, controls, limits, labelled pins)
  - observed ledger rows of the triangle run in docs/spec/rsp-corpus-refusals.tsv
affects: [15-10, 15-11, 15-12]
actuals:
  tokens: 9800
  tasks: 4
  commits: 1
plan_head_before: 6f50b0b18aec1524c9d4f2e28ca985b919abebcf
plan_head_after: 92ac1b9bd031d4823057fd61ffe3bd2913efe925
requirements-completed: [VID-10]
requirements-partial: []
key-files:
  created: [core/tests/test_qtri_observer.c, fixtures/qtri/qtri_judge.py, docs/spec/triangle-run.md]
  modified: [core/CMakeLists.txt, runner/CMakeLists.txt, scripts/check-test-inventory.sh, scripts/preflight-regexes.txt, docs/spec/rsp-corpus-refusals.tsv]
key-decisions:
  - "Evidence tier: agreement with an authored independent model within the stated tolerance (partly independent: same layout source family as the core's spec), never hardware truth. Decided by ancestry: '- qtri expectations commit: 8af10629c469b7728e2489484f0e2691213d012e' is an ancestor of 77011c102be29461920817265a348239c44c8d5c, the first commit of fixtures/qtri/qtri.S. The four expectation files have an empty diff from 8af1062 to HEAD. No correction commit."
  - "Regression pins are recorded from the resumed run after plan 15-13, not from the stop record: completion 560060, SyncFull and DP 559758, SP DMA 32, digest a3306f5e...8a04, field differences DxLDy +6 and DxMDy -7 (all other fields 0)."
  - "Shaded case: not attempted (scoping, decision 5)."
deviations:
  - "[Count rows measured] The plan expects the '^repo\\.qtri-' row to go from 2 to 3 to 4. ctest -N -R measured 4 after the check and 5 after the controls, because the fixture setup unit.core.qtri.observe is counted as well (the qrdpq precedent: ^repo\\.qrdpq- is 5). The measured 5 is recorded."
  - "[Single commit] Tasks 2 to 4 land in the one commit the plan's Task 4 specifies (92ac1b9). The plan has no per-task commits."
  - "[Controls already written] Task 3 is marked TDD, but --check-controls was already in the uncommitted judge from the stop run. The RED evidence was taken on doctored inputs before the real controls ran: a doctored pin gives a DRIFT line and exit 1; the wrong-vertex record as MAIN gives 4 FAILs and exit 1; main.json as WRONG and LEGACY gives 2 FAILs and exit 1."
  - "[Trailer] Commit trailers say 'Claude Sonnet 5.5', per the executor brief."
verification:
  - "Resume: build/15-13/untracked.sha256 matches both untracked files (acef4bd2... observer, 755bd626... judge). The CMake hunk body equals build/15-13/cmake-1509.patch. count-before rewritten to 448 at the resume (ctest -N total 448 on HEAD 6f50b0b)."
  - "RED (si-v2-s32k): the first FAIL is 'FAIL kernel idle pc: got 0x14, want 0x18', equal to the named row. completed and refusal count PASS."
  - "Family (si-v3-s32k): 43 PASS, 0 FAIL, 'qtri record PASS'. The registered run (build/gate/qtri-records/main.json) gives byte-identical judge output."
  - "Task 2 verify: 2 of 2 passed. Task 3 verify: 3 of 3 passed; inventory PASS count=451; wording count 1; '^- regression pin' count 6."
  - "Task 4 guards: repo.ucode-refusal-scan, repo.rsp-no-hle, repo.si-membership-sites, repo.p10-mutant-anchors, harness.rdp-oracle-authority, gov.claims.repo and gov.rights.repo all passed (12 of 12 with fixtures). build-ucode --check-tracked clean. pii-scan --tree findings 0. Digest sweep (base 30bbc903): 2362 shared lines, 0 differences, 370 head-only lines. Plan lint findings=0. Total 451 = 448 + 3."
---

# Phase 15 Plan 09: RSP-assembled triangle against the independent model (VID-10) Summary

The rdpq overlay ran unmodified, driven by the authored triangle guest on `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k`. It assembled one flat edge-only triangle. All four packet words agree with the 15-08 model within the written tolerance, and the 16 by 16 target equals the model's pixel table exactly. The refusal count is 0 and the DP interrupt count is 1. Evidence tier, decided by ancestry: agreement with an authored independent model within the stated tolerance (partly independent: same layout source family as the core's spec), never hardware truth.

This plan resumed at its Task 2 GREEN registration after fix plan 15-13. Task 1 was not repeated. The RED and the family run were run once more to record the judge output on the fixed core.

## Resume checks

- Both untracked files match their sha256 in build/15-13/untracked.sha256.
- The CMake hunk body equals build/15-13/cmake-1509.patch.
- HEAD was 6f50b0b. build/15-09/count-before.txt was rewritten to 448 (ctest -N on HEAD).
- '- qtri expectations commit: 8af10629...' is an ancestor of HEAD and of the guest's first commit 77011c1.
- `git diff 8af1062 HEAD` is empty for these four files: qtri_model.py, qtri_layout.inc, qtri.expected.json and triangle-reference.md.

## RED (earlier id si-v2-s32k)

```
PASS completed
PASS refusal count
FAIL kernel idle pc: got 0x14, want 0x18
```

The first FAIL equals the row named in docs/spec/triangle-reference.md. After it, the expected consequences follow: timeout marker 3, no packet, the target never cleared (`0xc3c3`), DP interrupt count 0 and no JR targets. 36 criteria fail; the guards, the fill word, the IMEM row and the log-complete row PASS.

## Family run (si-v3-s32k, accepted ROM): full judge output

```
PASS completed
PASS refusal count
PASS kernel idle pc
PASS guest schedule done (variant, no timeout marker, done magic)
PASS one triangle packet in the RDP buffer, at index 14 (0x00300070)
PASS opcode (word 0 bits 61..56) exact
PASS lft (word 0 bits 55..55) exact
PASS YL (word 0 bits 45..32) exact
PASS YM (word 0 bits 29..16) exact
PASS YH (word 0 bits 13..0) exact
PASS XL (word 1 bits 63..32) exact
PASS XH (word 2 bits 63..32) exact
PASS XM (word 3 bits 63..32) exact
PASS DxLDy (word 1 bits 31..0) within 8 LSB
PASS DxHDy (word 2 bits 31..0) exact
PASS DxMDy (word 3 bits 31..0) within 9 LSB
PASS word 0 level, tile and reserved bits exact
PASS pixel row 0
...
PASS pixel row 15
PASS guard before at 0x0010FFFC unchanged
PASS guard after at 0x00110200 unchanged
PASS DP interrupt count
PASS final DPC END (observer)
PASS final DPC CURRENT (observer)
PASS RDP buffer word after the stream at 0x00300098 keeps the authored fill
PASS every IMEM destination outside the PC at issue
PASS JR targets inside the loaded text
PASS SP DMA RDRAM spans after kernel start inside RDRAM and 8-aligned
PASS SP DMA log complete
qtri record PASS
```

The 16 pixel rows (0 to 15) each print their own PASS line; they are condensed above. There are 43 PASS rows in total.

| Field | Observed raw minus model raw (LSB) | Tolerance |
| --- | --- | --- |
| opcode, lft, YL, YM, YH, level/tile/reserved | 0 | exact |
| XL, XH, XM | 0 | 0 |
| DxHDy | 0 | 0 |
| DxLDy | +6 | 8 (derived interval 1..8) |
| DxMDy | -7 | 9 (derived interval -9..-2) |

Neither inexact slope matches exactly, as the error analysis predicts. Rows 0 to 7 hold the 40-pixel wedge (x 6..7, 4..7, 2..7, 0..7, 0..7, 2..7, 4..7, 6..7). Rows 8 to 15 keep the clear.

## Controls (repo.qtri-controls)

```
PASS the undoctored main record is not flagged
PASS doctored record (DxLDy = model + 9 LSB, one beyond its tolerance) gives exactly one FAIL, 'DxLDy (word 1 bits 31..0) within 8 LSB'
PASS doctored record (one pixel, x 9 y 3) gives exactly one FAIL, 'pixel row 3'
PASS doctored record (DP interrupt count plus one, nothing else) gives exactly one FAIL, 'DP interrupt count'
PASS wrong vertex: the accepted-ROM judge reports FAIL, including 'XL (word 1 bits 63..32) exact'
PASS earlier id: first FAIL line 'FAIL kernel idle pc: got 0x14, want 0x18', completed and refusal count PASS
qtri controls PASS
```

- **Wrong vertex.** It fails at XL (+131072 LSB = 2 * 2^16), DxLDy, DxMDy, pixel rows 1 to 6 (32 written pixels) and the variant word. Refusal count 0.
- **Doctored pin.** Completion tick plus one gives `regression pin DRIFT completion_tick` and `--check` exit 1.
- **Negative controls of the control mode.** Each of these exits 1:
  - wrong-vertex as MAIN: 4 FAILs;
  - main as WRONG and LEGACY: 2 FAILs.

## Registration

| Name | COST | TIMEOUT | Measured |
| --- | --- | --- | --- |
| unit.core.qtri.observe (FIXTURES_SETUP t64_qtri_results, LABELS unit;phase15) | 1.2 | 20 | 1.10 to 1.12 s for the three runs |
| repo.qtri-check (FIXTURES_REQUIRED, LABELS runner;phase15) | 0.03 | 20 | 0.03 s |
| repo.qtri-controls (FIXTURES_REQUIRED, LABELS runner;phase15) | 0.03 | 20 | 0.03 s |

- **Count rows** (each confirmed with ctest -N -R):
  - `^unit\.core\.qtri\.observe$` 1;
  - `^repo\.qtri-check$` 2;
  - `^repo\.qtri-controls$` 2;
  - `^(unit\.core\.qtri\.observe|repo\.qtri-(check|controls))$` 3;
  - `^repo\.qtri-` raised from 2 to 5.
- **Other updates.** PHASE15_TESTS gains the three names. Inventory count 451.

## Commits

| Commit | What |
| --- | --- |
| 92ac1b9 | test(rdp): RSP-assembled triangle against the independent model on the v1.3 family (VID-10) (8 files: observer, judge, both CMake files, inventory, regex rows, run record, ledger rows; the ledger diff adds 5 lines only) |

## Preflight

- **`--no-replay --base HEAD --phase-dir ...` (after the commit): PASS (180 s).**
  - These stages are ok: oracle-authority, ctest-counts (98 rows, 0 mismatch), guards (no-HLE, mutant anchors and plan lint included), timeout-audit (304 TIMEOUTs, 0 too low), pii, digest-sweep (2362 shared lines), labels (phase15 33 tests = PHASE15_TESTS) and cheap (24 names).
  - host-load gave a WARN (load 15.9 at that time, from other work on the host); the earlier wall-capped runs were started at load 4.2 to 5.5.
  - head-ci: no run yet for origin/main 6f50b0b.
  - linux-compile and ucode-linux-preprocess were skipped: there is no change since BASE, because BASE is the plan commit.
  - post-gate-replay was skipped (--no-replay; this plan changes no retained-evidence producer).
- **`--no-replay --base 6f50b0b` (the plan base, run so the new C unit is compiled in the container).**
  - linux-compile FAILED only on F-143 (runner/tests/test_state_runner.c:2531 format-truncation under the aarch64 Ubuntu cc). All 253 units ran (xargs -P 4).
  - core/tests/test_qtri_observer.c (cmds.txt line 138) compiled clean under -Werror.
  - The stages after linux-compile in that run are covered by the --base HEAD run above (all ok).
  - Hosted x86_64 is the authority for the Linux compile.

## Hosted seconds

- **This plan:** (1.12 + 0.03 + 0.03) x 3.5 is about 4.1 s. With the 4.6 hosted/native observer ratio of review R-4 (15-05), it is about 5.3 s. Both are within the 8 s allowance.
- **Running phase sum:** about 13.54 s after 15-06, plus about 0.05 s (15-07), 4.2 s (15-08), 0.1 s (15-13) and 4.1 to 5.3 s (this plan). That is about 22 to 23 s of 60.

## Orchestrator actions

- Push 92ac1b9 and the SUMMARY commit. The push also refreshes the 15-05 budget projection.
- Watch the hosted pair. test_qtri_observer.c is a new Linux compile unit, and F-143 applies locally.
- 15-12 reads the three names on the hosted pair of the final head.
- Keep VID-10 Pending until 15-12.

## Traps for later plans

- **15-10 (claims and wording check).** docs/spec/triangle-run.md carries the wording once, on its own line. The ledger comment line carries it too.
- **15-11 (perf-baseline line citations).** core/CMakeLists.txt grew by another 15 lines after the qrdpq observe block (about line 1430). Citations past that point have shifted.
- **15-12 (review).**
  - triangle-run.md records the run history: the first 15-09 run failed, and 15-13 fixed the core. The expectations never moved.
  - The digest pin moved from the stop-run value d87715b1... to a3306f5e... because of the 15-13 core change. Only the resumed value is a pin.
  - The reference names a doctored copy with "one packet word changed". The judge implements it by moving DxLDy one LSB beyond its tolerance, which changes exactly one packet word.
- **Pins.** They are asserted only on the family profile. The wrong-vertex and legacy records carry their own pins, which are printed but not asserted.

## Self-Check: PASSED
- FOUND: core/tests/test_qtri_observer.c, fixtures/qtri/qtri_judge.py, docs/spec/triangle-run.md
- FOUND: 92ac1b9 (ancestor of HEAD). git rev-list --count 6f50b0b..92ac1b9 = 1.
- git show --name-only of 92ac1b9 lists core/tests/test_qtri_observer.c and docs/spec/rsp-corpus-refusals.tsv together. The ledger numstat is 5 added, 0 removed.
