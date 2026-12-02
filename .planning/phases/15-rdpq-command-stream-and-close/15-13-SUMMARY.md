---
phase: 15-rdpq-command-stream-and-close
plan: 13
subsystem: rdp
tags: [vid-10, triangle-raster, edge-rule, lft, sealed-bodies, mutants, expectations-first, fix-plan]
status: complete
requires:
  - phase: 15-rdpq-command-stream-and-close
    provides: the 15-09 stop record (category 2 raster defect), the 15-08 triangle reference and expected file
provides:
  - t64_has_rdp_triangle_edge_policy (static inline, core/t64_internal.h, exact 14/22/27)
  - the family span rule in t64_rdp_triangle_render_row (minor edge from XM / XL, lft 1 = major left)
  - docs/spec/rdp-family-triangle-cases.md (rules, labels, packets R, O, X, M, row-by-row arithmetic, bounds/extent finding, descriptor 14 expectation listing)
  - unit.core.rdp-family.{triangle-edges,triangle-lft-left,triangle-legacy} (inventory 448)
  - refreshed no-HLE seal for t64_rdp_triangle_render_row and one mutation control
  - p10 mutants vid10-raster-lft-legacy and vid10-raster-minor-origin (both KILLED)
  - appended section "v1.3 family edge rule for edge-only triangles (VID-10, plan 15-13)" of docs/spec/rdp.md
  - recorded correction of the v27 differential (composite guest window bytes after scan-out)
affects: [15-09, 15-11, 15-12]
actuals:
  tokens: 9600
  tasks: 4
  commits: 9
plan_head_before: 48acde4ea81bc5dde3561cf948dacc8c842c49d6
plan_head_after: adc9b341058e3f2ce2fb257f15285d9ec6224529
requirements-completed: [VID-10]
requirements-partial: []
key-files:
  created: [docs/spec/rdp-family-triangle-cases.md, core/tests/test_rdp_family_triangle.c]
  modified: [core/t64_internal.h, core/t64_rdp_raster.c, core/CMakeLists.txt, core/tests/test_profile_v27.c, docs/evidence/phase13-bases.txt, docs/spec/profile-membership-sites.txt, docs/spec/rdp.md, scripts/list-membership-sites.py, scripts/check-test-inventory.sh, scripts/preflight-regexes.txt, scripts/check-rsp-no-hle.py, scripts/tests/test_rsp_no_hle.py, scripts/p10-mutants.py]
key-decisions:
  - "lft meaning: derived. The pinned routine sets the bit exactly when NZ is not negative, i.e. when the middle vertex lies right of the major edge H. A packet for a non-empty triangle must cover it, so lft 1 makes H the left end of the span and lft 0 the right end. The saved oldid 5765 page (SHA-256 b401db17...1678 re-checked) is silent on lft and edge pairing, so nothing is cited from it."
  - "Edge pairing: derived from the cited layout (W3 = middle edge X and slope at YH, W1 = low edge X and slope at YM). On the family the minor edge is XM + DxMDy (y - YH) above YM and XL + DxLDy (y - YM) from YM. The Phase 7 reading (lft 0 left-major, minor from XH then XM) stays the earlier-id rule, recorded as the conflicting rule, not deleted."
  - "t64_rdp_triangle_bounds and t64_rdp_triangle_extent read neither XM, XL, DxMDy, DxLDy nor lft (the extent reads Y fields, shade words and, for texture opcodes, XH/DxHDy only). No code outside the span loop reads W1, W3 or bit 55. Both stay untouched and unsealed."
  - "qrdpq: no qrdpq correction needed. The passthrough triangle has YH = YM = YL = 0, so the extent has no row under either rule; its words are literals."
  - "Fourth packet X (authored field packet, XM 6, DxMDy -1.5) was added to triangle-edges so that a partial revert of the upper origin alone (XH instead of XM) is also caught. R alone cannot see it because XH = XM."
deviations:
  - "[Rule 1 - expectation listing incomplete; recorded correction] Task 1's listing missed core/tests/test_profile_v27.c v27-differential, which runs the Phase 10 composite guest on si-v2-s32k and si-v3-s32k and requires equal video, audio and save bytes. After the code edit (not yet committed) it went red at bounds 1048576 and 4194304 (two CHECK failures at the output-hash memcmp). Derivation by hand from the authored guest words: the two composite Z triangles (lft 0, YH 0, YM = YL = 3.0, XH 0, DxHDy 0, XM 0, DxMDy +40, XL 120) cover all 12 pixels of the 4x3 window under the earlier-id reading and none under the family rule. The guest scans out only after FullSync. So from the first drained video packet the window bytes are no longer a family-identical quantity. Correction commit 22f0471 (test file only, before the code commit, passes on the old and the new core): for the composite guest the hash after the first video packet covers audio and save bytes only. All other relations are unchanged: ticks, stop reasons, packet counts, save length, the digest inequality, and the full title comparison (the title sends no triangle). Recorded as '- VID-10 raster correction commit: 22f0471...' in e83b790. The cases document could not take this row, because Task 1's verify forbids editing it after its commit. The plan's acceptance line 'any correction commit precedes the expectations commit' is therefore not met: the correction follows the expectations and test commits but precedes the code. The orchestrator should review this correction."
  - "[Dirty-tree protocol] build/15-13/cmake-1509.patch differs from the working-tree diff only in the 'index' line after every commit that touches core/CMakeLists.txt (blob hashes move). The original is kept as build/15-13/cmake-1509.orig.patch (equal to the backup patch's CMake part). After the Task 2 commit the reference was rebased, after checking the body (all lines but the index line) is byte-equal. Task 4's equality check passes against the rebased reference, and the body equals the original."
  - "Commit trailers say 'Claude Sonnet 5.5', per the executor brief (15-07 used Opus 5.5)."
  - "COST for the three names is 0.01 (measured 0.00 to 0.01 s natively). The host load was above 8 at the time (another project's build), so the plan-wide wall-capped steps were started at load 7.2 to 7.9 when possible."
verification:
  - "Task 1: RED count 0 for 'rdp-family-triangle' over docs/spec. The oldid 5765 copy matched SHA-256 b401db17...1678. Expectations commit 09132d66ab0ef9f463b223157aa1aac9ee9786b3 (git show --stat: only docs/spec/rdp-family-triangle-cases.md), recorded by b0f81c3. Both Task 1 automated checks passed."
  - "Task 2: legacy green (90 checks, si-v2-s32k and rdp-triangle-v3). RED on the current core: triangle-edges 'packet R ... first failing row 0: written X none, want 6..7' (60 differing pixels = 40 missing + 20 extra, exactly the stop record table). Packets O and X also fail at row 0. triangle-lft-left 'packet M ... first failing row 0: written X none, want 0..1' (40 differing). Failed count 2. count-before 445; ctest -N rdp-family 7, triangle-legacy 1. Commit 08c2aab: four files, no qtri_observer line."
  - "Task 3: after the code edit the plan regex had 55 of 56 green. The red ones were repo.rsp-no-hle (the single changed digest) and, before the correction, unit.core.profile.v27-differential (see deviations). After the refresh: 56 of 56 green, and ctest -L 'phase1[345]' 95 of 95 green. perf-baseline --self-check PASS; perf-baseline --runs 1 exit 0 (qtrace completion 710481, qmix 1436658, pins matched). Refresh 06373a2 is one file, numstat 1/1, after code 7986f84; bodies 1. core/include, test_rdp.c, test_rdp_texture.c, test_vg_gaps.c, test_carry_pins.c and fixtures/qtri are unchanged since 7986f84^. gen-prefix-header --check ok (static inline, no new global)."
  - "Pins: qtrace, qmix, qmix variants, the VER-07 split/import tests (unit.core.state.v27-microcode.*), the perf-baseline pins and the qrdpq pins (repo.qrdpq-check) did not move. Nothing re-recorded."
  - "Task 4: --check-anchors OK. Mutants vid10-raster-lft-legacy KILLED (4.0 s) and vid10-raster-minor-origin KILLED (3.8 s), both by test_rdp_family_triangle:triangle-edges, started at load 7.86. Digest sweep (base 30bbc903): 2362 shared lines, 0 differences, 370 head-only lines (the si-v3 ids). build-ucode --check-tracked clean. Claim wording count 3 in rdp.md (diff adds at the end only). Plan lint findings=0. Total tests 448 = 445 + 3."
  - "Preflight --no-replay --base HEAD with the 15-09 hunk reversed: oracle-authority, ctest-counts (94 rows, 0 mismatch), guards, host-load (WARN, load 19), head-ci, timeout-audit, pii and digest-sweep all ok. linux-compile FAILED only on F-143: runner/tests/test_state_runner.c:2531 format-truncation under the aarch64 Ubuntu cc. All 253 units ran. This plan's units (t64_rdp_raster.c, test_rdp_family_triangle.c, test_profile_v27.c) compiled clean. The stages after it were then run on their own: ucode-linux-preprocess ok, labels ok (phase15 label 30 tests = PHASE15_TESTS), cheap ok. post-gate-replay skipped (--no-replay)."
  - "Read-only qtri confirmation (uncommitted 15-09 observer and judge, build/fixtures/phase15-qtri-s32k.z64 on si-v3-s32k): 43 PASS, 0 FAIL, 'qtri record PASS'. These are the same 43 rows as the 15-09 run, where rows 0 to 7 had failed. All regression-pin observations equal the 15-09 run except the digest (completion 560060, DP interrupt 559758 unchanged). Also read-only: si-v2-s32k still gives 'FAIL kernel idle pc: got 0x14, want 0x18' first, and the wrong-vertex ROM now fails at XL +131072 LSB with 32 written pixels, as the reference predicts."
---

# Phase 15 Plan 13: family edge rule for edge-only triangles (VID-10 fix) Summary

On the four si-v3 ids, `t64_rdp_triangle_render_row` now starts the minor edge at XM (above YM) and at XL (from YM), and reads lft 1 as "major edge on the left". The edge-only packet that the unmodified rdpq overlay emits now renders the hand-derived 40-pixel wedge. Every earlier id keeps the Phase 7 reading byte for byte. The 15-09 blocker is cleared: the read-only qtri judge prints no FAIL line on the family.

Plan 15-09 resumes from its Task 2 GREEN registration.

## Hand arithmetic on the R-7 packet (Task 1)

Packet R: W0 `0800002000100000`, W1 `0000000000020000`, W2 `0008000000000000`, W3 `00080000FFFE0000`. H is x = 8. M runs from (8,0) with slope -2. L runs from (0,4) with slope +2.

| Row | Current rule (Phase 7 reading) | Family rule |
| --- | --- | --- |
| 0 | none (span [8, 8-2y) empty) | 6..7 (left end 6.25 at y 0.875) |
| 1 | none | 4..7 |
| 2 | none | 2..7 |
| 3 | none | 0..7 |
| 4 | 8..9 (right ends 8.25..9.75) | 0..7 (left end 0.25 at y 4.125) |
| 5 | 8..11 | 2..7 |
| 6 | 8..13 | 4..7 |
| 7 | 8..15 | 6..7 |
| Total | 20: exactly the 15-09 stop record table | 40: hand row 1 of triangle-reference.md |

Mirrored packet M (lft 1): the family rule gives {0,1}, 0..3, 0..5, 0..7, 0..7, 0..5, 0..3, {0,1} (40 pixels). The current rule gives no pixel, because the span [minor, 0) never covers a sample.

Labels:
- lft meaning: derived (cited layout plus the paraphrased emission rule of the pinned routine).
- Edge pairing: derived from the cited layout.
- Coverage rule and signed encodings: software policy (unchanged).
- Phase 7 reading: the earlier-id rule.
- oldid 5765: silent on both.

Bounds and extent: neither reads XM, XL, DxMDy, DxLDy or lft. Both are untouched.

qrdpq: no correction is needed. The passthrough triangle has an empty row range.

## Tests (Task 2)

| Name | State before fix | Rationale |
| --- | --- | --- |
| unit.core.rdp-family.triangle-edges | RED (row 0: none, want 6..7) | packets R, O (the 15-09 overlay words, input only) and X on si-v3-s32k, family rule |
| unit.core.rdp-family.triangle-lft-left | RED (row 0: none, want 0..1) | packet M (lft 1) on si-v3-s32k |
| unit.core.rdp-family.triangle-legacy | start-green | R, X and M on si-v2-s32k and rdp-triangle-v3 under the current rule (earlier-id regression pin, not a correctness claim) |

## Commits

| Commit | What |
| --- | --- |
| 09132d6 | cases document alone (expectations) |
| b0f81c3 | record line: VID-10 raster expectations commit |
| 08c2aab | three named cases, registration (own hunk only), inventory and count rows |
| 22f0471 | recorded correction of the v27 differential (test only, before code) |
| e83b790 | record line: VID-10 raster correction commit |
| 7986f84 | code: predicate, family span rule, membership token and site list |
| 06373a2 | isolated refresh of the t64_rdp_triangle_render_row digest (1 body) |
| 1b9e24d | mutation control. Failure message: "core/t64_rdp_raster.c :: t64_rdp_triangle_render_row: executable body changed; fetched-path review is required" |
| adc9b34 | two mutant rows and the rdp.md family section |

## Read-only qtri judge output (si-v3-s32k, accepted ROM)

```
PASS completed
PASS refusal count
PASS kernel idle pc
PASS guest schedule done (variant, no timeout marker, done magic)
PASS one triangle packet in the RDP buffer, at index 14 (0x00300070)
PASS opcode, lft, YL, YM, YH, XL, XH, XM, DxHDy exact; DxLDy within 8 LSB; DxMDy within 9 LSB; level/tile/reserved exact
PASS pixel row 0 ... PASS pixel row 15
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

(43 PASS rows, 0 FAIL. The packet-field and pixel rows are condensed above. Every row is listed in build/15-13/qtri-judge.txt.) This is evidence for the resume only: nothing was registered or committed from it.

## Hosted seconds

- **This plan:** the three new names take about 0.01 s each natively, so about 0.1 s hosted (x 3.5), within the 1 s allowance. Separately, the existing repo.rsp-no-hle suite gains one checker run, about 0.3 s.
- **Running phase sum:** far under 60 s. The 15-08 estimate was about 4.2 s, and this plan adds about 0.1 s of names.

## Orchestrator actions

- Push.
- Watch the hosted gate (x86_64 Linux compile authority; F-143 applies locally).
- Review the v27-differential correction 22f0471 (deviation 1).
- Then resume plan 15-09 from its Task 2 GREEN registration.
- Keep VID-10 Pending until 15-12.

## Traps for later plans

- **15-09 resume.** The uncommitted 15-09 hunk, observer and judge are intact; their sha256 values are in build/15-13/untracked.sha256. The si-v3 qtri digest is now a3306f5e...8a04, where the 15-09 stop-run value was d87715b1...7d7. Ticks did not change (completion 560060, DP 559758, SyncFull 559758). Record pins from the resumed run, not from the stop record.
- **Composite guest on the family draws nothing.** Its two Z triangles (lft 0 with the middle vertex right of H) are empty under the family rule. Any future family pin of the composite or of another guest authored under the Phase 7 reading must be derived under the family rule.
- **Anchors.** The line `  major_left_flag = family_edges ? UINT64_C(1) : UINT64_C(0);` anchors both the no-HLE control and mutant vid10-raster-lft-legacy. The two `*_minor_origin = family_edges ? ...` lines anchor vid10-raster-minor-origin. Keep all three unique.
- **Dirty-tree protocol.** A CMake commit moves the 'index' line of `git diff -- core/CMakeLists.txt`. Compare hunk bodies, not whole patch text.
- **core/CMakeLists.txt grew by 23 lines** after the 15-02 block (about line 2097). Lines that perf-baseline.py cites past that point have shifted (15-11 re-points).

## Self-Check: PASSED

- FOUND: docs/spec/rdp-family-triangle-cases.md, core/tests/test_rdp_family_triangle.c
- FOUND: 09132d6, b0f81c3, 08c2aab, 22f0471, e83b790, 7986f84, 06373a2, 1b9e24d, adc9b34 (all ancestors of HEAD)
- 15-09 state: `git status --porcelain` lists exactly the three 15-09 paths; both untracked files match their sha256; the CMake hunk body equals the original.
