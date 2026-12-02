# Phase 14 review: AUD-05 start interrupt and the mixer run (plans 14-01 to 14-03)

Reviewed head (40-hex): 0ff27c0881d051fb5912cc7add4dffc294642621
- Phase base: d87ef5863b4b89792a7af13e3b863628d361fc2e (the parent of e13bfba, the first commit that added `14-01-PLAN.md`)
- Sweep base: 30bbc90359e7bcc764856058f8ea67581243d888 (`docs/evidence/phase13-bases.txt`)
- AUD-05 expectations commit: 07a9daac04c79c371eb1212cd41f6e75b1f96f5b; mixer model commit 3034725b8c5992d340587f3077e2ff48ea707789;
  mixer expectations commit: 88904a597b5ec0bb33f1ac4a47ff242a36b984e8 (all three read from `docs/evidence/phase13-bases.txt`)
- Plan 14-01 Task 3 record (ignored `build/14-01/commits.txt`, copied into the review directory as a read-only input):
  code 095c68a, refresh 4e0d43d, controls 2bbc66a

Reviewer: a separate executor agent, not the one that executed plans 14-01 to 14-03. It re-derived each result below in the
clone and did not rely on the SUMMARYs.

Method: a history-keeping `git clone --no-hardlinks` of the shared repository at the reviewed head under
`build/14-review/audio/src`, with the read-only build inputs that `scripts/abi11-scratch-seed.sh` lists (the built fixtures
including the verified microcode source set, the pinned Binutils install tree, the host-tools record) copied in, never
linked. The `--clone` mode needs a staged patch and none exists for a committed head, so the same steps were done by hand,
as plan 13-16 did. Step logs, the hosted job logs and the observer records are kept beside the clone, under
`build/14-review/audio`. Scratch edits in the clone (the two mutation controls) were reverted file by file. In the shared
tree nothing was written except this record and the plan SUMMARY: no `ninja -t clean`, no fixture rebuild and no write
to the shared build tree. Evidence tier: authored-scope software interface. Every number recorded on the provisional
si-v3 ids is a regression pin.

## Task 1: full gate in the clone

- Load average at start: 3.94 (1 min), 5.92, 7.95. No wait was needed.
- `sh scripts/gate.sh` in the clone: `[gate] PASS`, total 126 s (ctest 97 s, `100% tests passed out of 410`,
  `test inventory PASS preset=gate count=410`, core-lint ok). The tests that need history (ancestor checks) ran with
  history. Wall time of the command: 126 s.
- `LastTest.log` copied aside, outside the clone. Failing names: none.

## Task 2: AUD-05 (plan 14-01)

1. Expectations-first ordering. The commit that added `core/tests/test_ai_start_interrupt.c` is 095c68a. That is also the
   code commit: plan 14-01 Task 2 kept the test file uncommitted for the RED run (see R-1).
   - Swapped order, `git merge-base --is-ancestor 095c68a 07a9daa`: exit 1 (fails, so the check is live).
   - Right order, `git merge-base --is-ancestor 07a9daa 095c68a`: exit 0.
   - `git show --stat 07a9daa` lists only `docs/spec/audio-start-interrupt-cases.md` (184 lines).
   - That file has no commit after 07a9daa, and `git diff 07a9daa HEAD` on it is empty. There are no correction commits.
2. Isolated seal refresh.
   - Refresh 4e0d43d has numstat `2 2` on one file, `scripts/check-rsp-no-hle.py`. It changes exactly the
     `submit_dma` line (f4577ac4... to dc643fe8...) and the `activate_queued_descriptor` line (3e32dcc0... to
     a679e370...).
   - Swapped order, `is-ancestor 4e0d43d 095c68a`: exit 1. Right order, `is-ancestor 095c68a 4e0d43d`: exit 0.
     The controls commit 2bbc66a is the child of 4e0d43d and changes only `scripts/tests/test_rsp_no_hle.py`
     (27 added lines).
   - The `t64_ai_event` (7e8c0938...c86c) and `t64_ai_write_register` (69511e69...e26a) pins are byte-equal at the
     base and the head.
   - The checker passes on the head, so the normalized bodies still equal those pins.
   - The production diff since the base is 6 added lines in `core/t64_ai.c` (one guarded `t64_mi_set_pending` in each
     of the two bodies) and the 13-line exact 14/22/27 predicate in `core/t64_internal.h`. No other `core/*.c` file
     changed.
3. `ctest -R '^(repo\.rsp-no-hle|repo\.si-membership-sites|unit\.core\.ai\.|unit\.core\.profile\.v27-differential)'`:
   20 matched (`ctest -N` gives 20 too), and all 20 passed in 18 s. The two mutation controls were applied by hand to
   the clone's `core/t64_ai.c`, using the anchors of the test file plus `machine->tick++;`.
   - Baseline: `PASS: rsp-no-hle sources_scanned=85`.
   - submit_dma edit: `FAIL: core/t64_ai.c :: submit_dma: executable body changed; fetched-path review is required`,
     exit 1.
   - activate_queued_descriptor edit: `FAIL: core/t64_ai.c :: activate_queued_descriptor: executable body changed;
     fetched-path review is required`, exit 1.
   - After the file was restored: PASS again.
4. Mutants (load 6.54 at start, at most 8): `python3 -B scripts/p10-mutants.py --run aud05-idle-raise-omit
   aud05-queued-submit-raise` in the clone. Both were KILLED:
   - `aud05-idle-raise-omit`, killed by `test_ai_start_interrupt:idle-start`;
   - `aud05-queued-submit-raise`, killed by `test_ai_start_interrupt:queued-behind-active`.
   No deferral.
5. Digest sweep: `scripts/digest-sweep.py --base 30bbc90 --head HEAD`, with the four si-v3 ids (`-si-v3`, `-e4k`,
   `-e16k`, `-s32k`) as `--head-extra-id`. Result: `sweep: 2362 shared lines, 0 differences, 370 head-only lines`.
6. The following are unchanged since the base:
   - `git diff BASE HEAD -- core/include core/tests/test_ai.c`: empty.
   - Every earlier-id AI or state test file: the only `core/tests` files that differ from the base are the two new
     files, `test_ai_start_interrupt.c` and `test_qmix_observer.c`.
   - `docs/spec/audio-interface.md`: numstat `34 0`, so the diff adds lines only.
7. Profile text and tracer pins:
   - No profile hash moved. `core/t64_machine.c`, `core/t64_isviewer.c` (the files that name the si-v3 ids),
     `docs/abi/provisional-profiles.txt` and `docs/spec/state-container.md` are unchanged since the base, so the
     descriptor and policy text of the four si-v3 rows is unchanged.
   - `docs/spec/rsp-queue-tracer.md` and `fixtures/qtrace` are unchanged, and `repo.qtrace-check` passed in the
     gate, so the Phase 13 tracer pins were not re-recorded.

## Task 3: mixer (plans 14-02 and 14-03)

1. Expectations-first ordering against the mixer expectations commit 88904a5:
   - The commits since the base that touch `fixtures/qmix/qmix.S`, `qmix.ld`, `qmix_judge.py`,
     `scripts/build-qmix-fixture.sh`, `fixtures/manifest.json` or `core/tests/test_qmix_observer.c` are 5793473,
     0826a81 and 660360d.
   - For each one, swapped order (`is-ancestor <commit> 88904a5`) gives exit 1 and right order
     (`is-ancestor 88904a5 <commit>`) gives exit 0.
   - The model commit precedes the expectations commit: swapped `is-ancestor 88904a5 3034725` gives exit 1, right
     order gives exit 0.
   - 3034725 holds exactly the model and the two includes. 88904a5 holds exactly `qmix.expected.json` and
     `docs/spec/audio-mixer-cases.md`.
   - `git diff 88904a5 HEAD` on the five expectation files is empty, and `git log 88904a5..HEAD` on them lists
     nothing. No correction commit exists.
2. Independence of the model:
   - `qmix_model.py` imports only standard-library modules (`argparse`, `json`, `os`, `re`, `sys`, `__future__`).
   - Its derivation reads only `qmix_layout.inc` and `qmix_waves.inc`. The selftest also opens the expected file and
     the cases document, for comparison only (R-4).
   - The pins of `docs/spec/audio-mixer-run.md` were searched for as whole numbers, also in comma form, in the model,
     the expected file, the cases document and the two includes. The pins are 1436658, 568763, 785682, 1002601,
     1219520, 3078, 646442, 216969, 500, 573077, 85, 339, 61 and the digest.
   - There is one coincidence: 339 in the cases document is `2712 = 339 * 8 bytes`, the overlay text length in 8-byte
     units, and it equals the IMEM stall pin 339 by chance.
   - The cases document derives by hand (committed before the run) a buffer play time of about 216,919 ticks
     (`62,500,000 * 4224 / 48,681,812` per frame, times 40). The pinned activation ticks are 216,919 apart. That
     agrees with the derivation and is not a copied number (R-5).
3. Reproduction:
   - `python3 -B fixtures/qmix/qmix_model.py --selftest`: `qmix model selftest PASS (20 cases)`.
   - The records directory was deleted and `unit.core.qmix.observe` run twice. The three records (main, wrong-sample,
     legacy) are byte-equal between run 1 and run 2 and to the gate run.
   - The judge `--check` output is byte-equal between the two runs: 58 PASS, 0 FAIL, `qmix record PASS`, all
     regression pins match. The `--check-controls` output is byte-equal too: `qmix controls PASS`.
   - Hand controls by the reviewer:
     - `--check` on the legacy record exits 1 with the first FAIL `FAIL kernel idle pc: got 0x14, want 0x18`
       (46 FAIL rows).
     - `--check` on the wrong-sample record fails A1, A2, A3, A2U and packets 0, 1 and 3 (A2B unchanged, as the
       cases document says).
     - `--check-controls` with the records swapped gives `qmix controls FAIL (5)`.
     - A copy of main with `pins.completion_tick` plus 1 exits 1 with `regression pin DRIFT completion_tick`.
4. Pins: the seven run-recorded pin lines of `docs/spec/audio-mixer-run.md` (completion tick, activation ticks,
   in-flight counts, first co-occurrence, SP DMA count, stalls, digest) each start with `- regression pin`. The judge's
   `REGRESSION_PINS` holds the same values and is asserted only for the family profile. The Observed summary section
   holds descriptive observations outside the pin lines (R-2).
5. Ledger: the diff since the base has numstat `7 2`.
   - The two changed rows are the Phase 14 kernel and mixer rows "IMEM descriptor destination of every later DMA",
     changed from open to closed with the note `observed by plan 14-03; no destination covered the PC at issue`.
   - Five lines are appended: one comment line and four observed REGISTER rows.
   - The 12 mixer rows with status cut (the 11 cut rows plus the LTV row) are byte-equal to the base, and so is the
     LTV row on its own.
   - `repo.ucode-refusal-scan` passed.
6. Wording:
   - The exact claim wording appears once in `docs/spec/audio-mixer-cases.md`, `docs/spec/audio-mixer-run.md`, the
     ledger header and `docs/spec/audio-interface.md`.
   - A search of the Phase 14 documents and the added lines finds only negations of claims about libdragon software,
     games, audio quality, accuracy or hardware compatibility.
   - The AUD-05 cases document does not carry the microcode wording (R-3).
7. Rights and PII:
   - `sh scripts/build-ucode.sh --check-tracked`: `ucode: no tracked file has a corpus or segment digest`.
   - The Task 3 regex (`unit.core.qmix.observe`, `repo.qmix-*`, `repo.ucode-refusal-scan`,
     `harness.rdp-oracle-authority`, `gov.rights.repo`, `gov.pii.repo`): 11 matched (`ctest -N` gives 11 too), and all
     11 passed.
   - `sh scripts/pii-scan.sh --tree` in the clone: `findings=0`.
   - The 13 `EXPECTED_CORPUS_PATHS` files and `scripts/check-rdp-oracle-authority.py` are unchanged since the base.
   - The manifest diff adds lines only (numstat `66 0`). The first 66 entries are json-equal to the base, which covers
     the 39 pinned oracle rows. The two appended entries are `qmix-rom` and `qmix-wrong-sample-rom`.

## Hosted evidence read from run 46825600273 (head 0ff27c0881d051fb5912cc7add4dffc294642621, event push, both jobs green)

The run is workflow `ci` on a push of `origin/main`, which contains 660360d and every earlier Phase 14 commit. The head is
the reviewed head. Both job logs were read with `gh run view --log --job` (read-only):

- gate-linux (job 143269766448): success, `[gate] host: Linux x86_64`, GNU 13.3.0, `T64_WERROR="ON"`, `[gate] total 246s`,
  `[gate] PASS`, `100% tests passed, 0 tests failed out of 410`, `test inventory PASS preset=gate count=410`.
- gate-macos (job 143269766848): success, `[gate] host: Darwin arm64`, `[gate] total 311s`, `[gate] PASS`,
  `100% tests passed out of 410`, `test inventory PASS preset=gate count=410`.
- Linux compile (open item O-7): the gate-linux log shows these four build steps:
  - `[183/392] Building C object core/CMakeFiles/test_ai_start_interrupt.dir/tests/test_ai_start_interrupt.c.o`
  - `[230/392] Building C object core/CMakeFiles/test_qmix_observer.dir/tests/test_qmix_observer.c.o`
  - `[310/392] Linking C executable core/test_ai_start_interrupt`
  - `[321/392] Linking C executable core/test_qmix_observer`

  The gate-linux log has no compiler `warning:` or `error:` line. The only two matches are Node deprecation notices
  in the upload step.
- `repo.qmix-qualify` passed on both hosts (1.06 s Linux, 1.34 s macOS). Each host checks its built ROMs against the
  same literal manifest digests, so the two ROMs are byte-identical across hosts by the shared table. The digests are
  not printed in the logs.
- Seconds of the new names on hosted macOS (and Linux) against their literal TIMEOUT:

| name | macOS s | Linux s | native s (clone gate) | TIMEOUT | COST |
|------|---------|---------|-----------------------|---------|------|
| unit.core.qmix.observe | 2.23 | 4.22 | 0.91 | 20 | 2 |
| repo.qmix-qualify | 1.34 | 1.06 | 0.68 | 30 | 1 |
| repo.qmix-check | 0.06 | 0.06 | 0.03 | 20 | 1 |
| repo.qmix-controls | 0.06 | 0.08 | 0.03 | 20 | 1 |
| repo.qmix-model-selftest | 0.13 | 0.16 | 0.05 | 20 | 0.1 |
| unit.core.ai.start-interrupt.* (8 names) | 0.00 to 0.01 | 0.01 to 0.02 | 0.00 | 30 | 0.01 |

  Every hosted value is far below its TIMEOUT. The largest ratio is the Linux observer, 4.22 s against 20.

## Findings

| id | plan | observed | expected | severity | disposition |
|----|------|----------|----------|----------|-------------|
| R-1 | 14-01 | the test file first appears in the code commit 095c68a; its RED run on the unchanged core is shown by an ignored log, not by history | expectations commit before the test file | info | accepted: the plan kept the test uncommitted for the RED run; 07a9daa precedes 095c68a by ancestry, and both mutants are KILLED by the named cases in the clone, so the cases are live |
| R-2 | 14-03 | the Observed summary of `audio-mixer-run.md` and the appended ledger rows name run observations (RSP PC 0x248 at the overlay load) outside a `regression pin` line | every run-recorded number under a `regression pin` line | low | accepted with reason: the values describe the observed ledger rows (the same form and the same PC as the plan 13-15 row), no test asserts them and nothing uses them as expectations; 648 and 2712 are segment sizes of the pinned build and 0x288 to 0xd1f is derived from them; plan 14-08 may label the line in its close record; no fix plan |
| R-3 | 14-01 | `docs/spec/audio-start-interrupt-cases.md` does not carry the microcode claim wording | wording in the Phase 14 records | info | accepted: the document is about the AI device and involves no microcode; it carries the negation sentence, and the family section of `audio-interface.md` carries the wording |
| R-4 | 14-02 | the model's selftest opens the expected file and the cases document | the model reads only the two includes | info | accepted: those reads compare and check labels only; the derivation reads only the two includes |
| R-5 | 14-02 | 339 (cases document) equals the IMEM stall pin; 216,919 (cases document) equals the gap between the pinned activation ticks | no pin copied into an expectation | info | accepted: 339 is 2712 / 8 (text length in 8-byte units), a coincidence; 216,919 is hand-derived from the rate before the run and the run agrees with it |
| R-6 | 14-04 | the `--clone` mode of the seed script needs a patch; none exists for a committed head | scratch clone with history | info | accepted: same steps done by hand (the 13-16 precedent) |

## Verdict

no real defect

Plans 14-01 to 14-03 were independently shown to meet the following:
- expectations come first, by swapped-order and right-order ancestry for every pair;
- the seal refresh is isolated (two lines), and its mutation controls are live;
- both AUD-05 mutants are KILLED;
- the digest sweep shows 0 differences;
- the legacy files are unchanged;
- the observer and judge reproduce byte for byte in two runs;
- the controls and pin drift are live;
- the ledger diff touches only the two Phase 14 rows and appended lines;
- the wording, rights and PII checks are clean.

Hosted run 46825600273 on the reviewed head is green on gate-linux and gate-macos, and it covers the qmix names, the
AUD-05 names and the Linux compile of both new test files. AUD-04 and AUD-05 stay partial until the close record of
plan 14-08.

## ORCHESTRATOR-ONLY post-push items (not executor tasks)

1. Hosted pair: read in this review, not owed. Run 46825600273 (head 0ff27c0, which contains 14-01 to 14-03) is green on
   gate-linux and gate-macos, from the job logs. The head that carries this review record is a docs-only change. Its
   push and hosted pair are the orchestrator's: one rerun of the same head is allowed, and a second failure gets a
   numbered fix plan.
2. Mutant runs deferred for load: none. Both AUD-05 mutants were KILLED in the clone at load 6.54.
3. TIMEOUT audit of the new names against hosted macOS: recorded in the table above from run 46825600273. Every value is
   far below its TIMEOUT, so no TIMEOUT change is indicated. Plan 14-08 re-reads it for the head it closes.
4. PENDING for plan 14-08: the AUD-04 and AUD-05 REQUIREMENTS ticks follow the 14-08 close record. This review ticks
   nothing.
