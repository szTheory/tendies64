# Phase 15 close review: VID-10 (plans 15-06 to 15-09 and fix plan 15-13), CARRY-02 and VER-08 (plan 15-10), the provisional-id close and final head (plan 15-11), and the hosted pair

Reviewed head (final code head, 40-hex): 00fd12eabc26a86b1166d5126ff9a836f43cbf53 (`- Final code head:` of
`15-FINAL-HEAD.md`; the closing commit of plan 15-11)
- Phase base: 3d23d04b024e614f07304aed51a33742746581cc (the base recorded by `15-REVIEW-dpc-rdpq.md`)
- Sweep base: 30bbc90359e7bcc764856058f8ea67581243d888 (`docs/evidence/phase13-bases.txt`)
- Recorded expectations commits (`docs/evidence/phase13-bases.txt`): VID-10 decode expectations 2bdf3391696820dc83437fbf056a16c663ca8d7e;
  VID-10 accumulator and VSAR expectations fe124fac500be15e818aed1cf61825eeda4a3211; qtri model 02476cc062cdc0c1f7e6826f61e3a2335c5b1680;
  qtri expectations 8af10629c469b7728e2489484f0e2691213d012e; VID-10 raster expectations 09132d66ab0ef9f463b223157aa1aac9ee9786b3;
  VID-10 raster correction 22f0471e6812d6a57f02857cbcad8724be7f1a4f
- Seal records (ignored `build/15-06/commits.txt`, `build/15-07/commits.txt`, `build/15-13/commits.txt`, copied into the
  review directory as read-only inputs): 15-06 code 827f13f, refresh ab0e581, controls ff79dc9, bodies 3; 15-07 code
  c86a9f9, refresh b267e4c, controls 717362a, bodies 1; 15-13 code 7986f84, refresh 06373a2, controls 1b9e24d, bodies 1

Reviewer: a separate executor agent. It did not execute plans 15-06 to 15-11 or 15-13, and it re-derived each result
below in the clone instead of trusting the SUMMARYs.

Claim wording, exactly: unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest

Nothing is claimed about libdragon software, games, accuracy or hardware compatibility. Evidence tier: authored-scope
software interface. Every tick, count and digest recorded on the si-v3 ids before the close is a regression pin.

Method: a history-keeping `git clone --no-hardlinks` of the shared repository under `build/15-review/close/src`, with a
local branch at the final head. The read-only build inputs that `scripts/abi11-scratch-seed.sh` lists (the built
fixtures, the pinned Binutils install tree and the host-tools record) were copied in, never linked. The final head is
written as `- Final code head: <40 hex>` in `build/15-review/close/final-head.txt`. Step logs, the four hosted job logs
and the qtri records sit beside the clone, never inside it. The five seal controls were applied by hand to the clone's
sources and restored. `git status --porcelain` in the clone is empty afterwards. Nothing was written in the shared tree
except this record, the LOG rows, the close record and the SUMMARY. There was no `ninja -t clean`, no fixture rebuild
and no write to the shared build tree.

## Task 1: full gate in the clone and the VID-10 review

### Gate

- Load average at start: 2.44 (1 min), 3.65, 5.76. No wait was needed.
- `caffeinate -s -i sh scripts/gate.sh` in the clone: exit 0, `[gate] PASS`, `[gate] total 137s` (ctest 107 s),
  `100% tests passed out of 452`, `test inventory PASS preset=gate count=452`. Failing names: none. `LastTest.log`
  was copied aside. The ancestor checks need history, and the clone has it.
- `ctest -N -L phase15` in the clone: 34 names.

### Expectations-first ordering (swapped order first, so each check is live)

Each check runs `git merge-base --is-ancestor`. The swapped pair (the later commit asked to precede the earlier one)
must exit 1, and the right-order pair must exit 0.

| Check | Swapped | Right order |
|-------|---------|-------------|
| (a) decode expectations 2bdf339 before 827f13f, the first commit adding `core/tests/test_rsp_family_decode.c` (also the 15-06 code commit) | `is-ancestor 827f13f 2bdf339`: exit 1 | `is-ancestor 2bdf339 827f13f`: exit 0 |
| (b) accumulator and VSAR expectations fe124fa before c86a9f9, the first commit adding `core/tests/test_rsp_family_acc.c` (also the 15-07 code commit) | `is-ancestor c86a9f9 fe124fa`: exit 1 | `is-ancestor fe124fa c86a9f9`: exit 0 |
| (c1) qtri model 02476cc before qtri expectations 8af1062 | `is-ancestor 8af1062 02476cc`: exit 1 | `is-ancestor 02476cc 8af1062`: exit 0 |
| (c2) qtri expectations 8af1062 before 77011c1, the first commit touching `fixtures/qtri/qtri.S` | `is-ancestor 77011c1 8af1062`: exit 1 | `is-ancestor 8af1062 77011c1`: exit 0 |
| (c3) qtri expectations 8af1062 before 92ac1b9, the observer and judge commit | `is-ancestor 92ac1b9 8af1062`: exit 1 | `is-ancestor 8af1062 92ac1b9`: exit 0 |
| (d1) raster expectations 09132d6 before 08c2aab, the first commit adding `core/tests/test_rdp_family_triangle.c` | `is-ancestor 08c2aab 09132d6`: exit 1 | `is-ancestor 09132d6 08c2aab`: exit 0 |
| (d2) raster correction 22f0471 before the raster code commit 7986f84 | `is-ancestor 7986f84 22f0471`: exit 1 | `is-ancestor 22f0471 7986f84`: exit 0 |
| (d3) raster expectations 09132d6 before the raster code commit 7986f84 | `is-ancestor 7986f84 09132d6`: exit 1 | `is-ancestor 09132d6 7986f84`: exit 0 |

- `git show --stat`: 2bdf339 lists only `docs/spec/rsp-family-decode-cases.md` (203 lines), fe124fa lists only
  `docs/spec/rsp-family-accumulator-cases.md` (267 lines), 02476cc lists only `fixtures/qtri/qtri_model.py` and
  `fixtures/qtri/qtri_layout.inc`, 8af1062 lists only `docs/spec/triangle-reference.md` and
  `fixtures/qtri/qtri.expected.json`, and 09132d6 lists only `docs/spec/rdp-family-triangle-cases.md`.
- Expectation files unchanged since their record. `git log` of each of the seven files above lists exactly one
  commit, its recording commit. So the tolerance in `docs/spec/triangle-reference.md` (exact for the Y fields, the
  flags and the three X fields; 8 LSB for DxLDy and 9 LSB for DxMDy) is unchanged since its record line, and nothing
  was widened. No correction of any of these files exists.
- The only recorded correction of the block is 22f0471, a test file (see finding R-1 below).

### Seal refreshes

| Plan | Code | Refresh (parent) | numstat of the refresh | Controls (parent) | Controls diff |
|------|------|------------------|------------------------|-------------------|---------------|
| 15-06 | 827f13f | ab0e581 (827f13f) | `3 3 scripts/check-rsp-no-hle.py` (bodies 3) | ff79dc9 (ab0e581) | `35 0 scripts/tests/test_rsp_no_hle.py` |
| 15-07 | c86a9f9 | b267e4c (c86a9f9) | `1 1 scripts/check-rsp-no-hle.py` (bodies 1) | 717362a (b267e4c) | `21 0 scripts/tests/test_rsp_no_hle.py` |
| 15-13 | 7986f84 | 06373a2 (7986f84) | `1 1 scripts/check-rsp-no-hle.py` (bodies 1) | 1b9e24d (06373a2) | `22 0 scripts/tests/test_rsp_no_hle.py` |

- Ordering, swapped first for every pair: refresh before code (`is-ancestor ab0e581 827f13f`, `b267e4c c86a9f9`,
  `06373a2 7986f84`): exit 1 each. Right order: exit 0 each. Controls before refresh (`ff79dc9 ab0e581`,
  `717362a b267e4c`, `1b9e24d 06373a2`): exit 1 each. Right order: exit 0 each.
- Each refresh commit changes one file and only as many digest lines as its record names (3, 1 and 1).
- Hand controls in the clone. The checker's own `inspect_tree` was run on the clone. Baseline: 0 findings (85 files
  scanned). Then each control's statement was inserted before its anchor line, one at a time. Each insertion gave
  exactly one finding, naming its body:
  - `core/t64_rsp.c :: rsp_decode_divider` (anchor `effect->destination_lane = ...`);
  - `core/t64_rsp.c :: rsp_plan_vector_memory` (anchor `if (element != 0u && element != 8u &&`);
  - `core/t64_rsp.c :: t64_rsp_issue_event` (anchor `vmov_destination_lane = ...`);
  - `core/t64_rsp.c :: rsp_decode_vector_multiply` (anchor `next_accumulator = (uint64_t)term & RSP_ACCUMULATOR_MASK;`);
  - `core/t64_rdp_raster.c :: t64_rdp_triangle_render_row` (anchor `major_left_flag = family_edges ? ...`).
  Each finding read `executable body changed; fetched-path review is required`. After restore: 0 findings. Each
  anchor occurs exactly once.

### Ledger

- `docs/spec/rsp-corpus-refusals.tsv` at the final head has 30 rows tagged VID-10, all `closed`: the 28 per-PC
  triangle rows and the two RESEARCH rows (VSAR raw slices; VMOV accumulator). At the Phase 15 base the same 30 rows
  were all `open`. Of the 28 per-PC rows, 20 (VMOV, VRCP family and LDV element 4) say "resolved by plan 15-06" and
  8 (VSAR) say "resolved by plan 15-07". All 28 closed together, with no cut.
- Mixer rows against the Phase 15 base: 12 cut rows at the base and 12 at the head. Exactly four rows differ. They
  are the mixer VSAR words at 0x3f0, 0x3f4, 0x428 and 0x42c, reclassified to "cut, incidentally accepted, never
  executed" as orchestrator adjudication 2 requires. Every other mixer row is byte-equal. The LTV row
  (`mixer 0x2d4 _ovl_text_start REGISTER LTV alignment`) is byte-equal to the base.
- The mixer expectation files are unchanged since the base. `git diff --stat 3d23d04 00fd12e` over `fixtures/qmix`,
  `fixtures/qtrace`, `docs/spec/audio-mixer-run.md`, `docs/spec/audio-mixer-variants.md` and
  `docs/spec/rsp-queue-tracer.md` is empty.

### Tier sentence and run history of `docs/spec/triangle-run.md`

- The tier sentence: "agreement with an authored independent model within the stated tolerance (partly independent:
  same layout source family as the core's spec), never hardware truth". The ancestry above allows exactly this tier.
  The model (02476cc) and the expectations (8af1062) precede the guest (77011c1) and the observer and judge (92ac1b9),
  and none of the four expectation files changed afterwards. The tier matches. `docs/claims/v13.md` names the same
  oracle kind (`authored-independent-triangle-model`).
- The run-history paragraph is accurate against the records:
  - the first 15-09 family run failed pixel rows 0 to 7 (the 15-13 stop table: 20 pixels against 40);
  - the packet layer passed;
  - the model, tolerance and guest were left unchanged;
  - fix plan 15-13 committed the family edge rule as expectations (09132d6) before the code (7986f84);
  - the resumed run kept the ticks (completion 560060; SyncFull and DP interrupt 559758) and moved only the digest.

  These match the 15-13 SUMMARY and the swapped checks (d1) and (d3). The document says this is a regression of the
  core fixed under its own expectations, not a model change. That is the triage-rule-2 route of decision 5. Recorded
  as review item R-4: accurate, no correction.
- Reproduction: `unit.core.qtri.observe` was run twice more in the clone after the gate. All three records were
  byte-equal between the runs: `main.json` (SHA-256 prefix 7c7fef061fa87c1e), `legacy.json` (a60717aee8689ed0) and
  `wrong-vertex.json` (caf2763b005d35ed). After that, `repo.qtri-check` and `repo.qtri-controls` passed.

### Digest sweep

`scripts/digest-sweep.py --base 30bbc90359e7bcc764856058f8ea67581243d888 --head HEAD` in the clone, with the four si-v3
ids as `--head-extra-id`: `sweep: 2362 shared lines, 0 differences, 370 head-only lines`.

## Task 2: carry-ins, claims, the close of the ids

| # | Check | Result |
|---|-------|--------|
| 1 | COST values and TIMEOUTs | `ctest --show-only=json-v1` in the clone: `runner.cpu-diagnostic` COST 12.42 TIMEOUT 240, `unit.core.state.import-v26-hostile` COST 6.97 TIMEOUT 300, `runner.state-export` COST 6.53 TIMEOUT 480. `git diff 3d23d04 00fd12e -- core/CMakeLists.txt runner/CMakeLists.txt` removes 0 lines containing `TIMEOUT`, so no existing TIMEOUT changed. PASS |
| 2 | HR items | HR-01 (comment in `host/pump/t64h_pump.h`) and HR-02 (set check plus the seeded control in `scripts/check-host-title.py`) are edited, not disposed. `harness.phase12-qualification` passed in the clone gate and again on its own (10.09 s), and passed on all four hosted jobs. PASS |
| 3 | SECURITY records | 11-SECURITY.md: one `Verdict: secured` line; 70 distinct threat ids, equal to the set in the archived Phase 11 plans (0 missing); 28 table rows DEFERRED. 12-SECURITY.md: one `Verdict: secured` line; 59 ids, equal to the archived Phase 12 set (0 missing); 35 table rows DEFERRED. The class sums in `docs/evidence/phase15-carry.md` match: 3+5+5+5+5+5 = 28 and 1+4+14+5+7+3+1 = 35, so 63 in all. None of them is described as verified. PASS |
| 4 | Claims | `gov.claims.repo` and `repo.claim-wording` passed in the clone. No reserved word in `docs/claims/v13.md`. The limits section has every limit of decision 6. The blocks name only what passed: the flat edge-only triangle, shaded not attempted, VID-10 not cut. Build id: the clone's gate build embeds `t64-build-v1-96ec99e7651936b621b3c12272260b1fc80932d6692d25411e04ed14bf5addcf`, equal to the claims. `git diff --stat 9f0af86 00fd12e` over every build-id input (`core`, the root `CMakeLists.txt`, `CMakePresets.json`, `tools/common`) is empty. The final head differs from the claims measurement commit 9f0af86 only in non-code files for the build id: docs, `runner/CMakeLists.txt` and scripts, none of them a build-id input. PASS |
| 5 | Provisional ids | `docs/abi/provisional-profiles.txt` has 0 non-comment rows. `provisional-profiles: PASS (29 registered ids, 4 descriptor 14 ids registered, zero rows)`. Its selftest control `one row in a closed list: ok`, and `selftest: PASS`. `docs/spec/api.md` has 880 lines at 00fd12e^ and at 00fd12e. The sweep with the four ids shows 0 differences (above). PASS |
| 6 | perf-baseline citations | Each of the six citations names a line that holds its value: `core/CMakeLists.txt:1343` and `:1396` (`--budget 100000000`), `docs/spec/rsp-queue-tracer.md:190` (710481) and `:195` (digest 403e2368...), `docs/spec/audio-mixer-run.md:102` (1436658) and `:108` (digest d97138e0...). PASS |
| 7 | Final-head proof | In the shared tree, `git diff --stat 00fd12e HEAD` at review time lists `.planning/ROADMAP.md`, `15-11-SUMMARY.md` and `15-FINAL-HEAD.md` only. PASS |
| 8 | Rights, PII, corpus, oracle, header | `sh scripts/build-ucode.sh --check-tracked`: `ucode: no tracked file has a corpus or segment digest`. `gov.rights.repo` and `gov.pii.repo` passed. `sh scripts/pii-scan.sh --tree` in the clone: findings=0. `harness.rdp-oracle-authority` passed. `fixtures/manifest.json` has 69 rows at the base and 73 at the head, and the 69 base rows (including the first 43) are an equal prefix. `git diff --stat 3d23d04 00fd12e -- core/include` is empty. PASS |

The named Task 2 tests in the clone (`ctest -R` over `gov.(claims|rights|pii).repo`,
`repo.(claim-wording|provisional-profiles|ucode-refusal-scan)`, `harness.rdp-oracle-authority` and
`harness.phase12-qualification`, with fixture setups): 10 of 10 passed.

## Items the orchestrator asked to review

- Companion commit 30eca94 (`docs/profile-limits.md` and a `runner/CMakeLists.txt` comment, 9 lines added and 9
  removed). It brings two texts in line with the zero-row rule of 00fd12e. The CMake hunk is comment-only, and
  `runner/CMakeLists.txt` is not a build-id input. The profile-limits paragraph is now past tense and correct.
  Observation: the same paragraph still says "(behavior arrives in Phase 15)" about the two state 27 members. That
  is dated text, recorded as R-5 and accepted.
- Commit 22f0471 (`core/tests/test_profile_v27.c`): see R-1.
- `docs/spec/triangle-run.md` run-history text: see the tier section above (R-4).
- The 63 DEFERRED security ids: see check 3. The CARRY-02 line of the close record uses the ready sentence of
  `docs/evidence/phase15-carry.md`.
- Final head against 9f0af86 for the claims build id: check 4.
- Dated "provisional" wording: the word is on 86 lines in 31 files under `docs/`. That count includes the list file,
  the history text of api.md and profile-limits.md, and older uses in Phase 9 to 12 records. Examples: the scope lines of the case specs (audio-interface,
  audio-start-interrupt-cases, dpc-pending-cases, rdp-family-image-cases, rdp-family-triangle-cases, rdpq-run,
  rsp-break-resume-cases, rsp-dma-beat-cases, rsp-family-accumulator-cases, rsp-family-decode-cases) and the
  "recorded on a provisional id" pin lines. These were true when written. The close record states that the ids are
  registered and that every pin recorded before the close stays a regression pin. Recorded as R-6 and accepted.
  Editing them would move non-planning files after the final head.

## Findings

| Id | Plan | Observed | Expected | Severity | Disposition |
|----|------|----------|----------|----------|-------------|
| R-1 | 15-13 (22f0471) | `unit.core.profile.v27-differential` runs the Phase 10 composite guest on si-v2-s32k and si-v3-s32k. After the first drained video packet, it now compares the audio and save bytes only, and only for that guest (flag `family_triangles`). The guest's two Z triangles were authored under the Phase 7 reading. They cover all 12 window pixels on si-v2 and none under the family edge rule, so the family's composite video bytes are not compared by any test. The correction was triggered by a red run of uncommitted code, then derived by hand from the authored guest words, and committed before the code (swapped check d2 exit 1, right order exit 0). It passes on the old and the new core. Ticks, stop reasons, packet counts, save length, the digest inequality and the full title-guest comparison are unchanged. | expectation corrections come from the derivation, are committed before the code, and keep the comparison | low | Accepted limit. A derived correction, label "derived (hand arithmetic from the authored guest words)". Stated limit for the close: on the family the composite guest's window bytes are not compared after the first video packet, and the composite guest draws nothing on the family. The 15-13 cases document could not take the row, because its verify forbids editing it after its commit. The correction is recorded in `docs/evidence/phase13-bases.txt` (`- VID-10 raster correction commit:`) and in the commit message. Not a defect, no fix plan. A later milestone could add a positive family check of the composite window (background only). |
| R-2 | 15-13 | The family span rule (`t64_has_rdp_triangle_edge_policy`) applies to every triangle opcode that reaches `t64_rdp_triangle_render_row`, including the Z, shade and texture forms. `docs/spec/rdp-family-triangle-cases.md` derives and compares edge-only packets only ("Only edge-only packets are derived here"). Its expectation listing missed the composite Z triangles of `test_profile_v27.c` (R-1). | each accepted behaviour on the family has a derived row | low | Accepted limit. The span-end pairing is a property of the shared edge words (W1 to W3, bit 55), which have the same layout for every triangle opcode. Only the attribute origins differ, and those are unchanged. The claim names the flat edge-only case only. Stated in the close record. |
| R-3 | close | The warm push run and the cold dispatch run were made on head 7d44064f05a1e4a9b79bb8a1d38defb08c5aa3df, not on the literal final code head 00fd12e. `git diff --stat 00fd12e 7d44064` lists only `.planning/ROADMAP.md`, `15-11-SUMMARY.md` and `15-FINAL-HEAD.md`. | the dispatch head equals the `- Final code head:` line | low | Accepted. The measured tree equals the final code head in every non-planning file, and step 1 of the ORCHESTRATOR-ONLY list pushes the final head together with its planning commits. F-142 is the precedent: a measured head that adds only records counted for the code it carries. Both rows name the actual run head. |
| R-4 | 15-09 | The run history and tier sentence of `docs/spec/triangle-run.md` | the tier equals what ancestry allows, and the history is not hidden | none | Accurate. No change. |
| R-5 | 15-11 (30eca94) | `docs/profile-limits.md` still says "(behavior arrives in Phase 15)" in the paragraph the companion commit rewrote | present text current | info | Accepted dated text. No edit after the final head. |
| R-6 | 15-01 to 15-13 | 86 dated "provisional" lines in case specs and pin lines | the ids are registered at the close | info | Accepted dated text. The close record states the registration and the regression-pin status. |
| R-7 | hosted | The cold gate-macos job has 8 `ld: warning: ignoring duplicate libraries: 'tools/common/libt64_common.a'` lines. The Actions API gives three steps of the same job (`Run authored Phase 9 qualification records`, `Emit authored raw RDP VI evidence`, `Post Checkout`) an empty conclusion and a zero `completedAt`. | no compiler warning or error, and every step concluded | info | Accepted. The same 8 linker lines appear in the Phase 14 head run 46836192306. No compiler `warning:` or `error:` line appears on either Linux job. The Phase 9 step log prints `100% tests passed out of 2`, and the job concluded `success`. An API record gap, not a failure. |

no real defect

## Hosted evidence

Both runs were read with `gh run view <run> --json jobs,headSha,event,conclusion` and with
`gh run view <run> --log --job <job>` for each of the four jobs. Durations are the job's `startedAt` to `completedAt`
from the Actions API. Every value below names its run and head. None comes from a native run or a projection.

- cold gate-macos: 689 s against 750 s, run 46959472723, head 7d44064f05a1e4a9b79bb8a1d38defb08c5aa3df, Cache not found line present

| Run | Event | Head | Job | Conclusion | startedAt to completedAt | Duration | Gate step | ctest | Binutils cache |
|-----|-------|------|-----|------------|--------------------------|----------|-----------|-------|----------------|
| 46957537078 | push | 7d44064f05a1e4a9b79bb8a1d38defb08c5aa3df | gate-macos (143735961778) | success | 19:55:42Z to 20:05:25Z | 583 s | 495 s | 358 s, 452 of 452 | `Cache hit for: binutils-macOS-ARM64-69d0bfd4...` |
| 46957537078 | push | same | gate-linux (143735962418) | success | 19:55:42Z to 20:00:46Z | 304 s | 243 s | 177 s, 452 of 452 | `Cache hit for: binutils-Linux-X64-69d0bfd4...` |
| 46959472723 | workflow_dispatch | same | gate-macos (143743076274) | success | 20:06:00Z to 20:17:29Z | 689 s | 615 s | 329 s, 452 of 452 | `Cache not found for input keys: binutils-macOS-ARM64-69d0bfd4...` at 20:06:07Z; `Cache saved with key: binutils-macOS-ARM64-69d0bfd4...` at 20:17:21Z (Post Restore step) |
| 46959472723 | workflow_dispatch | same | gate-linux (143743077010) | success | 20:06:01Z to 20:11:05Z | 304 s | 248 s | 173 s, 452 of 452 | `Cache hit for: binutils-Linux-X64-69d0bfd4...` |

- Head: both runs ran 7d44064, and the final code head is 00fd12e. `git diff --stat 00fd12e 7d44064` lists only
  `.planning/ROADMAP.md`, `15-11-SUMMARY.md` and `15-FINAL-HEAD.md`, so the measured tree equals the final code head
  in every code, test, fixture, script, CMake and CI file (finding R-3).
- Gate sub-steps (`[gate]` lines):
  - cold macOS: sh-n 0, lint-selftest 10, fixture-qualification 178 (the Binutils build), configure 2, build 36,
    boot-evidence-selftest 29, test-inventory-selftest 4, test-inventory 2, ctest 329, core-lint 24, total 615;
  - warm macOS: fixture-qualification 3, build 56, boot-evidence-selftest 33, ctest 358, core-lint 25, total 495;
  - cold Linux: ctest 173, total 247;
  - warm Linux: ctest 177, total 243.

  Every job prints `test inventory PASS preset=gate count=452` and `[gate] PASS`.
- Other macOS steps: the cold job's audio qualification step took 43 s (`100% tests passed out of 4`) and its Phase 9
  qualification step printed `100% tests passed out of 2`; the warm job's steps took 51 s and 5 s.
- Compile lines: every new C file of the phase has its `Building C object` line in both Linux jobs and in the cold
  macOS job: `test_dpc_family.c`, `test_qrdpq_observer.c`, `test_qtri_observer.c`, `test_rdp_family_images.c`,
  `test_rdp_family_triangle.c`, `test_rsp_family_acc.c`, `test_rsp_family_decode.c`, `test_state_v27_dpc.c`. No
  `warning:` or `error:` line appears on either Linux job. The two macOS jobs have only the 8 linker lines of R-7,
  which were also present at the Phase 14 head.
- Every one of the 34 Phase 15 names (label `phase15`) passed on all four jobs, each below its TIMEOUT. The largest,
  as cold macOS / cold Linux seconds against TIMEOUT:
  - `unit.core.state.v27-dpc.cut-export` 3.32 / 1.81 against 30;
  - `unit.core.state.v27-dpc.import-doctored` 2.78 / 1.24 against 30;
  - `unit.core.qtri.observe` 2.59 / 2.66 against 20;
  - `unit.core.state.v27-detached-colour` 2.53 / 1.23 against 30;
  - `repo.qrdpq-qualify` 2.52 / 0.91 against 30;
  - `repo.qtri-qualify` 2.51 / 0.90 against 30;
  - `unit.core.qrdpq.observe` 2.30 / 2.84 against 20.
- Summed hosted seconds of the 34 Phase 15 names: 21.44 on cold macOS and 27.41 on warm macOS, 13.52 and 13.84 on
  Linux, all against the 60 s ceiling.
- Per id, the counted names of `docs/claims/v13.md`, all passing on all four jobs:
  - VID-08, 9 names: 8.05 s cold macOS, 4.32 s cold Linux;
  - VID-09, 8 names: 5.10 s and 4.26 s;
  - VID-10, 12 names: 2.88 s and 2.85 s.
- CARRY-02 names, macOS / Linux seconds against TIMEOUT:
  - `runner.cpu-diagnostic` 44.13 / 18.44 (cold) and 52.88 / 18.61 (warm), against 240;
  - `unit.core.state.import-v26-hostile` 30.08 / 15.15 and 29.99 / 15.64, against 300;
  - `runner.state-export` 29.70 / 17.44 and 23.49 / 17.91, against 480;
  - `harness.phase12-qualification` 32.76 / 6.06 and 33.92 / 6.14.
- VER-08: `repo.claim-wording` 0.12 / 0.07 (cold) and 0.15 / 0.06 (warm), TIMEOUT 20; `gov.claims.repo` 0.30 / 0.06
  and 0.35 / 0.06.
- Before and after:
  - before: F-142 cold 606 s at 354 names (Phase 12), F-145 Gate step 297 s warm at 397 names, and run 46836192306
    (Phase 14 head, 418 names) gate-macos 515 s warm and gate-linux 407 s;
  - after, at 452 names: cold gate-macos 689 s, warm gate-macos 583 s, gate-linux 304 s on both runs.

  The cold cost over the warm run of the same head is 106 s. The Binutils build took about 175 s, and the cold
  ctest was 29 s faster than the warm one.
- LOG rows, appended with `scripts/ci-review.sh ... --append docs/ci-reviews/LOG.md`: the Runs rows of 46957537078
  and 46959472723, and the finding F-147 (taken) on 46959472723. The LOG diff adds 3 lines and removes 0.

## Verdict

Plans 15-06 to 15-09, fix plan 15-13, plan 15-10 and plan 15-11 are independently reviewed at the final head with the
full gate. VID-10 is not cut. The expectations-first order holds for every VID-10 commit. The three seal refreshes are
isolated, and each of their five controls fails on its scratch edit. The 28 triangle rows closed together. The mixer
and LTV rows are unchanged except the adjudicated four. The tolerance is unchanged. The tier matches the ancestry. The
carry-ins, the claims and the provisional-id close pass their checks. No finding needs a numbered fix plan.
