# Phase 15 close record

## Hosted evidence

Two runs of workflow ci were read from their job logs with `gh run view --json jobs` and `gh run view --log --job`.
Both ran head 7d44064f05a1e4a9b79bb8a1d38defb08c5aa3df, and both jobs of each run concluded success:
- warm push run 46957537078: gate-macos job 143735961778, gate-linux job 143735962418;
- cold dispatch run 46959472723 (workflow_dispatch): gate-macos job 143743076274, gate-linux job 143743077010.

On every job: `test inventory PASS preset=gate count=452`, `100% tests passed out of 452` and `[gate] PASS`. The gate-linux
jobs ran GNU 13.3.0 with T64_WERROR ON, and the gate-macos jobs ran Darwin arm64.

The final code head is 00fd12eabc26a86b1166d5126ff9a836f43cbf53 (`15-FINAL-HEAD.md`). The run head 7d44064 differs from it
only in three `.planning` files, so the measured tree equals the final code head in every code, test, fixture, script, CMake
and CI file (review finding R-3). An id below is CLOSED only where both job logs of a head containing its evidence show its
named tests passing. Seconds are cold-run values, Linux then macOS. The review record is `15-REVIEW-close.md`, and the
earlier review of plans 15-01 to 15-04 is `15-REVIEW-dpc-rdpq.md`.

CLOSED: VID-08 - runs 46959472723 and 46957537078 (head 7d44064, code of 00fd12e): the nine counted names of docs/claims/v13.md passed on gate-linux and gate-macos: unit.core.dpc.latch-start, start-while-busy, incremental-end, zero-length and busy-until-syncfull (0.01 s and 0.01 s each, TIMEOUT 30), unit.core.dpc.refused-writes (0.88 s, 1.35 s, TIMEOUT 30), unit.core.dpc.legacy-unchanged (0.34 s, 0.55 s, TIMEOUT 30), unit.core.state.v27-dpc.cut-export (1.81 s, 3.32 s, TIMEOUT 30) and unit.core.state.v27-dpc.import-doctored (1.24 s, 2.78 s, TIMEOUT 30); both gate-linux logs show `Building C object` for test_dpc_family.c and test_state_v27_dpc.c and no compiler warning or error line; local evidence: 15-REVIEW-dpc-rdpq.md (expectations first, nine seal refreshes and controls, five mutants KILLED) and the final-head mutant run of 15-FINAL-HEAD.md
CLOSED: VID-09 - runs 46959472723 and 46957537078 (head 7d44064, code of 00fd12e): the eight counted names passed on gate-linux and gate-macos: unit.core.rdp-family.detached-colour-image (0.04 s, 0.04 s), noop (0.01 s, 0.01 s), syncfull-interrupt-once (0.01 s, 0.01 s) and legacy-refusals (0.04 s, 0.04 s), all TIMEOUT 30; unit.core.state.v27-detached-colour (1.23 s, 2.53 s, TIMEOUT 30); unit.core.qrdpq.observe (2.84 s, 2.30 s, TIMEOUT 20); repo.qrdpq-check (0.04 s, 0.08 s, TIMEOUT 20) and repo.qrdpq-controls (0.05 s, 0.09 s, TIMEOUT 20); supporting repo.qrdpq-checker-selftest and repo.qrdpq-qualify passed too; both gate-linux logs compile test_rdp_family_images.c and test_qrdpq_observer.c with no compiler diagnostic; local evidence: 15-REVIEW-dpc-rdpq.md and docs/spec/rdpq-run.md
CLOSED: VID-10 - runs 46959472723 and 46957537078 (head 7d44064, code of 00fd12e): the twelve counted names passed on gate-linux and gate-macos: unit.core.rsp-family.dest-bits, ldv-element4, decode-legacy, vsar-raw-slices, acc48-multiply and acc-legacy, and unit.core.rdp-family.triangle-edges, triangle-lft-left and triangle-legacy (0.01 to 0.02 s each, TIMEOUT 30); unit.core.qtri.observe (2.66 s, 2.59 s, TIMEOUT 20); repo.qtri-check (0.04 s, 0.09 s, TIMEOUT 20) and repo.qtri-controls (0.05 s, 0.10 s, TIMEOUT 20); supporting repo.qtri-model-selftest and repo.qtri-qualify passed too; both gate-linux logs compile test_rsp_family_decode.c, test_rsp_family_acc.c, test_rdp_family_triangle.c and test_qtri_observer.c with no compiler diagnostic; local evidence: 15-REVIEW-close.md (swapped-then-right ancestry of every expectations commit, three isolated seal refreshes whose five controls fail on their scratch edits, the 28 triangle rows closed together, the tolerance unchanged, the tier matching the ancestry, byte-equal qtri records in two clone runs) and the eleven Phase 15 mutants KILLED at the final head
CLOSED: VER-08 - runs 46959472723 and 46957537078 (head 7d44064, code of 00fd12e): repo.claim-wording (0.07 s, 0.12 s, TIMEOUT 20) and gov.claims.repo (0.06 s, 0.30 s) passed on gate-linux and gate-macos; docs/claims/v13.md holds three unit-tested blocks with build id t64-build-v1-96ec99e7651936b621b3c12272260b1fc80932d6692d25411e04ed14bf5addcf, which the review's clone build of 00fd12e embeds too (no build-id input changed since the claims commit 9f0af86), and the limits section lists every limit of decision 6; local evidence: 15-REVIEW-close.md checks 4 and 8
CLOSED: GATE-05 - cold dispatch run 46959472723 (head 7d44064, code of 00fd12e): the gate-macos log shows "Cache not found for input keys: binutils-macOS-ARM64-69d0bfd4..." at 20:06:07Z and "Cache saved with key: binutils-macOS-ARM64-69d0bfd4..." at 20:17:21Z; the gate-macos job ran 20:06:00Z to 20:17:29Z = 689 s against 750 s (Gate step 615 s, fixture-qualification 178 s, ctest 329 s, 452 of 452), success; gate-linux 304 s, success; the line '- cold gate-macos: 689 s against 750 s, run 46959472723, head 7d44064f05a1e4a9b79bb8a1d38defb08c5aa3df, Cache not found line present' is in 15-REVIEW-close.md, and LOG finding F-147 records it; no limit was widened
CLOSED: CARRY-02 - runs 46959472723 and 46957537078 (head 7d44064, code of 00fd12e): the three COST names passed on gate-linux and gate-macos below their unchanged TIMEOUTs: runner.cpu-diagnostic (COST 12.42; 18.44 s and 44.13 s, TIMEOUT 240), unit.core.state.import-v26-hostile (COST 6.97; 15.15 s and 30.08 s, TIMEOUT 300) and runner.state-export (COST 6.53; 17.44 s and 29.70 s, TIMEOUT 480); for HR-01 and HR-02, harness.phase12-qualification (6.06 s, 32.76 s), host.pump.title-two-speeds (9.55 s, 12.35 s), the other seven host.pump names, repo.host-policy, repo.host-policy-selftest and repo.p12-mutant-anchors passed on both; the stale-text rows are closed by line or commit in docs/evidence/phase15-carry.md; 11-SECURITY.md and 12-SECURITY.md filed, verdict secured for both; 63 ids DEFERRED verification (28 and 35, bounded closure of plan 15-10), never counted as verified (by threat class: Phase 11 A 3, B 5, D 5, E 5, F 5, G 5; Phase 12 A 1, B 4, C 14, D 5, E 7, F 3, G 1)

## Final-head proof

Command: `git diff --stat 00fd12eabc26a86b1166d5126ff9a836f43cbf53 HEAD`, run in the shared tree before this record's
commit. Output, as printed (git shortens the three phase-directory paths to `.../`; each is in
`.planning/phases/15-rdpq-command-stream-and-close/`):

```
 .planning/ROADMAP.md                               |   4 +-
 .../15-11-SUMMARY.md                               | 111 +++++++++
 .../15-FINAL-HEAD.md                               |  69 ++++++
 .../15-REVIEW-close.md                             | 253 +++++++++++++++++++++
 docs/ci-reviews/LOG.md                             |   3 +
 5 files changed, 438 insertions(+), 2 deletions(-)
```

The list holds only planning, review and LOG files, and this close record and the 15-12 SUMMARY are added after it. No
code, test, fixture, script, CMake or CI file changed after the final code head.

## Timings

Before:
- F-142: cold gate-macos 606 s at 354 names (Phase 12).
- F-145: Gate step 297 s warm at 397 names.
- Run 46836192306 (Phase 14 head, 418 names): gate-macos 515 s warm and gate-linux 407 s.
- F-146: the first Phase 15 projection, 641 s.
- 15-FINAL-HEAD.md: projection 696 s from run 46953853146.

After (452 names, head 7d44064, code of 00fd12e):
- Cold dispatch run 46959472723: gate-macos 689 s (Gate 615 s, ctest 329 s), gate-linux 304 s (Gate 248 s, ctest 173 s).
- Warm push run 46957537078: gate-macos 583 s (Gate 495 s, ctest 358 s), gate-linux 304 s (Gate 243 s, ctest 177 s).

The 34 Phase 15 names take 21.44 hosted s on cold macOS, 27.41 on warm macOS and about 13.5 on Linux, against the 60 s
ceiling. The margin to 750 s is 61 s.

## VID-10, the shaded case, the inventory

- VID-10 not cut. The 28 triangle rows of `docs/spec/rsp-corpus-refusals.tsv` are closed together: 20 by plan 15-06
  and 8 by plan 15-07. The two VID-10 research rows are closed by plan 15-07. Fix plan 15-13 supplied the family edge
  rule for edge-only triangles.
- The inventory total is 452 names, 34 of them labelled phase15. `fixtures/manifest.json` has 73 entries: the 69
  rows of the base are kept unchanged, and the 39 pinned oracle rows are among the first 43.
- shaded case: not attempted (scoping, decision 5). The triangle claim is the flat edge-only case (opcode 0x08) only.

## Limits

Decision 6:
- The active-PC IMEM overwrite is excluded (`ACTIVE_IMEM_WRITE`), and the observed IMEM destination logs show it was
  never reached.
- SP DMA arbitration (`sp-dma-beat-priority-v1`) is software policy, unqualified against hardware.
- SP DMA register read-back values are not modelled.
- The 8 KiB AI address carry is not modelled.
- VADPCM and stereo-flag waveforms refuse or are excluded. Four mixer VSAR words are accepted on the family only
  incidentally and are never executed.
- The AUD-05 idle start is an interpretation of secondary text.
- A3's silent ninth channel proves the large mixer core runs, not VMACF alignment.
- The runner raw-capture bundle is not used for the mixer or `rdpq`.
- Runner state import is state 25 only.
- The DPC pending START, incremental END and busy rules are software policy where the cited text is silent.
- The detached image and NoOp acceptance is software policy.
- The triangle claim is the flat case only (no Z, no texture, shaded not attempted), within the stated tolerance.
- The VSAR and VMOV semantics are cited (secondary) or labelled software policy.
- Standard-mode rectangles, blits and copy-mode alpha compare are refused.
- The core's VRCP formula is not qualified against hardware.

Stated by this review:
- (R-1) On the family, `unit.core.profile.v27-differential` compares the Phase 10 composite guest by audio and save
  bytes only once the first video packet is drained (commit 22f0471, a correction derived by hand and committed
  before the code). That guest's Z triangles were authored under the Phase 7 reading and draw nothing under the
  family edge rule, so its family window bytes are compared by no test.
- (R-2) The family span rule applies to every triangle opcode, but only edge-only packets are derived and compared.
  The Z, shade and texture forms on the family are neither derived nor claimed.

Every tick, count and digest recorded on the si-v3 ids before the close is a regression pin. The four ids are now
registered (`docs/abi/provisional-profiles.txt` has zero rows), and those pins are still not independent evidence. The
dated "provisional" wording in case specs and pin lines (R-6) describes when they were written.

Claim wording, on one line:

unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest

Nothing is claimed about libdragon software, games, accuracy or hardware compatibility.

## For the orchestrator (not executor tasks)

- Move each CLOSED id from requirements-partial to requirements-completed in its owning SUMMARYs:
  - VID-08: 15-01, 15-05;
  - VID-09: 15-02, 15-03, 15-04, 15-05;
  - VID-10: 15-06, 15-07, 15-08, 15-09, 15-13;
  - VER-08: 15-04, 15-10;
  - GATE-05: 15-11;
  - CARRY-02: 15-10;
  - all six ids also sit under requirements-partial of 15-12-SUMMARY.md (this plan) and move with them.
- REQUIREMENTS.md: tick VID-08, VID-09, VID-10, VER-08, GATE-05 and CARRY-02, and set their traceability rows to
  Complete.
- ROADMAP.md: tick the Phase 15 row and its plan list (15-01 to 15-13), and record the phase as complete.
- No id is PENDING. No owner step is open. Push the planning commits of plan 15-12 (no code changed, so no new cold
  run is needed).

Orchestrator close step: move each CLOSED id from requirements-partial to requirements-completed in the owning SUMMARYs, then run python3 -B scripts/lint-plans.py --phase-dir .planning/phases/15-rdpq-command-stream-and-close --close (it cannot pass before the move, so the executor does not run it)
