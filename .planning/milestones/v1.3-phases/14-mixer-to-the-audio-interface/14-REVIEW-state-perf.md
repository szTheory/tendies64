# Phase 14 review: VER-07, PERF-01 and the mixer variants (plans 14-05 to 14-07)

Reviewed head (40-hex): 02e883efa12ee3d51b5c410ccb6bee01addb5330
- Phase base: d87ef5863b4b89792a7af13e3b863628d361fc2e (the parent of e13bfba, the first commit that added `14-01-PLAN.md`)
- Sweep base: 30bbc90359e7bcc764856058f8ea67581243d888 (`docs/evidence/phase13-bases.txt`)
- VER-07 invariants commit: 6e98bfa6a00f64f66f350df3fa5885e4cccbeff2; mixer variants expectations commit:
  c2449a980c3dbed575661b8a83ddaf8be78163f0; mixer expectations commit: 88904a597b5ec0bb33f1ac4a47ff242a36b984e8
  (all three read from `docs/evidence/phase13-bases.txt`)

Reviewer: a separate executor agent, not the one that executed plans 14-05 to 14-07. It re-derived each result below in
the clone and did not rely on the SUMMARYs.

Method: a history-keeping `git clone --no-hardlinks` of the shared repository at the reviewed head under
`build/14-review/state-perf/src`, with the read-only build inputs (the built fixtures, the pinned Binutils install tree,
the host-tools record) copied in, never linked; the same hand steps as plan 14-04 (the `--clone` mode of the seed script
needs a patch). Step logs, the hosted job logs and the run outputs are kept beside the clone under
`build/14-review/state-perf`. The one scratch edit in the clone (two empty plan files for the count guard) was removed;
the clone's `git status --porcelain` is empty. Evidence tier: authored-scope software interface. Every number recorded on
the provisional si-v3 ids is a regression pin.

## Task 1: full gate in the clone

- Attempt 1 (load 5.68 at start): `[gate] ctest FAILED`, 413 of 418. Five names reported `***Timeout` at 937 to 1032 s
  elapsed (`unit.core.state.v27-hostile-import`, `unit.core.state.v27-roundtrip`,
  `unit.core.state.v27-microcode.split-qtrace`, `unit.core.state.import`, `harness.phase10-qualification`). Each has a
  literal TIMEOUT far below that elapsed time. The host power log shows sleep and deep-idle wake events inside the run
  (a sleep "due to Dark Wake Thermal Emergency" and a DarkWake from Deep Idle), so the wall clock jumped while the
  processes were suspended (R-8).
- Attempt 2 (idle sleep prevented, load 6.99 at start): `[gate] ctest FAILED`, 414 of 418, four names at
  862 to 882 s elapsed (`harness.state-field-use-audit`, `repo.rsp-no-hle`, `repo.preflight-selftest`,
  `unit.core.state.import`), with another deep-idle wake in the power log (R-8).
- Attempt 3 (system sleep prevented, load 6.71 at start): `[gate] PASS`, `[gate] total 127s` (ctest 102 s),
  `100% tests passed out of 418`, `test inventory PASS preset=gate count=418`, core-lint ok. The tests that need history
  ran with history. `LastTest.log` copied aside outside the clone. Failing names: none.
- No limit was widened and no test was changed between the attempts.

## Task 2: VER-07 (plan 14-05) and PERF-01 (plan 14-06)

1. Ordering. The commit that added `core/tests/test_state_v27_microcode.c` is 852b10a.
   - Swapped order, `git merge-base --is-ancestor 852b10a 6e98bfa`: exit 1 (the check is live).
   - Right order, `git merge-base --is-ancestor 6e98bfa 852b10a`: exit 0.
   - `git show --stat 6e98bfa` lists only `docs/spec/state-microcode-cases.md` (176 lines), and `git log 6e98bfa..HEAD` on
     that file lists nothing (no correction commit).
2. Reproduction. `ctest -R '^unit\.core\.state\.v27-microcode\.'` ran twice in the clone: 5 of 5 passed each time. The
   verbose outputs, with the timing figures removed, are byte-equal (116 lines each; same cut ticks: qtrace 561098, 635400,
   710406; qmix 568823, 573077, 575575, 577131). The class-b control
   `test_state_v27_microcode --case require-class-b-qtrace` on the queue tracer ROM exits 1 with `no cut offers class b`,
   so the class assertions are live.
3. Mutants (load 7.91 at start, at most 8): `python3 -B scripts/p10-mutants.py --run ver07-import-sp-active-omit
   ver07-export-ai-queued-drop` in the clone:
   - `ver07-import-sp-active-omit` KILLED (4.4 s) by `test_state_v27_microcode:import-qmix`;
   - `ver07-export-ai-queued-drop` KILLED (3.6 s) by `test_state_v27_microcode:import-qmix`.
   No mutant was recorded as deferred by plans 14-01 to 14-05, so there was nothing else to run.
4. Unchanged state code. `git diff BASE HEAD` on `core/include`, `core/t64_state.c` and `core/t64_digest.c` is empty. Under
   `runner/` the only change is `runner/CMakeLists.txt`, numstat `60 0`: six `add_test` and six `set_tests_properties`
   blocks for the `repo.qmix-*` names (plans 14-02, 14-03, 14-07). No runner source file changed (R-7). The plan's Task 2
   verify names `runner` as a whole and so exits 1 as written; with `':(exclude)runner/CMakeLists.txt'` it exits 0.
   The only production change since the base is still `core/t64_ai.c` and `core/t64_internal.h` (plan 14-01).
   `docs/spec/state-container.md` (numstat `13 0`) holds the section "VER-07 with the microcode running (Phase 14 plan
   05)" with the core-level line, "The runner import stays state 25 only" and "No member was added".
5. PERF-01.
   - `git grep perf-baseline` over every `CMakeLists.txt`, `scripts/gate.sh`, `scripts/preflight*`, `.github`,
     `*.cmake` and `CMakePresets.json`: no match. `ctest -N` gives 418 = 415 (plan 14-06 count) plus the three 14-07
     names only.
   - `python3 -B scripts/perf-baseline.py --self-check`: `self-check PASS pin=1 load=3`.
   - `--runs 1 --wrong-pin`: exit 1, `pin mismatch: workload qtrace field digest pinned 00...01 observed 403e2368...77b5`,
     `no timing printed: a pin does not match`, and no line starting `timing `.
   - Each PINS entry equals the line it cites: `rsp-queue-tracer.md:190` completion tick 710481, `:195` digest
     403e2368...77b5, `audio-mixer-run.md:102` completion tick 1436658, `:108` digest d97138e0...fd60.
   - `docs/evidence/phase14-perf.md` carries the label line, `uname -sm` only (`Darwin arm64`), the claim wording once,
     the no-claim sentence, and pins-gated numbers (five runs per workload, every run matching both pins).
     PERF-01 has pins-gated numbers.
6. Hosted seconds, read from run 46836192306 (head 02e883e, which contains 14-05 to 14-07), against the literal TIMEOUT:

| name | macOS s | Linux s | clone gate s | TIMEOUT | COST |
|------|---------|---------|--------------|---------|------|
| unit.core.state.v27-microcode.split-qtrace | 3.70 | 5.33 | 1.05 | 30 | 2 |
| unit.core.state.v27-microcode.split-qmix | 6.92 | 9.65 | 1.70 | 30 | 2 |
| unit.core.state.v27-microcode.import-qtrace | 6.09 | 6.87 | 1.59 | 30 | 2 |
| unit.core.state.v27-microcode.import-qmix | 7.12 | 9.83 | 2.17 | 30 | 3 |
| unit.core.state.v27-microcode.doctored-blob | 2.85 | 3.79 | 0.92 | 30 | 1 |
| unit.core.qmix.variants-observe | 0.47 | 1.62 | 0.20 | 20 | 1 |
| repo.qmix-variants-selftest | 0.10 | 0.25 | 0.06 | 20 | 0.1 |
| repo.qmix-variants-check | 0.11 | 0.11 | 0.04 | 20 | 1 |
| unit.core.qmix.observe | 3.37 | 7.16 | 0.93 | 20 | 2 |

   Every hosted value is below its TIMEOUT; the largest ratio is the Linux `import-qmix`, 9.83 s against 30 (R-9).

## Task 3: variants (plan 14-07) and the phase-wide checks

1. Variants (plan 14-07 ran; it was not cut).
   - `git show --stat c2449a9` lists exactly the four expectation files (`qmix_variants.inc`, `qmix_variants.py`,
     `qmix_variants.expected.json`, `docs/spec/audio-mixer-variants.md`). `git log c2449a9..HEAD` on them lists nothing.
   - The commits since c2449a9 that touch `fixtures/qmix/qmix.S`, `scripts/build-qmix-fixture.sh` or
     `fixtures/manifest.json` are 2fe9800 (the first) and 335d8d3. For each, swapped `is-ancestor <commit> c2449a9` exits 1
     and right order exits 0.
   - `git diff 88904a5 HEAD` on `qmix.expected.json`, `audio-mixer-cases.md`, `qmix_layout.inc`, `qmix_waves.inc` and
     `qmix_model.py` is empty.
   - Manifest: 69 entries; the first 66 are json-equal to the base and the first 68 to plan 14-03 (660360d), so the base
     ROM rows and the 39 pinned oracle rows are unchanged; the appended ids are `qmix-rom`, `qmix-wrong-sample-rom`,
     `qmix-variants-rom`.
   - The three variant names passed in the clone gate and on both hosted jobs. `repo.qmix-qualify` builds all three qmix
     stems against the literal manifest digests and passed on both hosted jobs (Linux 1.44 s, macOS 2.37 s).
2. Digest sweep: `scripts/digest-sweep.py --base 30bbc90 --head HEAD` with the four si-v3 ids as `--head-extra-id`:
   `sweep: 2362 shared lines, 0 differences, 370 head-only lines`.
3. `git diff BASE HEAD` on `core/include`, the 13 `EXPECTED_CORPUS_PATHS` files and
   `scripts/check-rdp-oracle-authority.py`: empty. Ledger: the 12 mixer rows with status cut (the 11 cut rows plus the
   LTV row) are byte-equal to the base. The ledger diff (numstat `9 2`) is the two plan 14-03 row closures plus appended
   lines (plan 14-03 comment and four rows, plan 14-07 comment and one row).
4. Claim wording `unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest`, count per document:
   `docs/spec/audio-start-interrupt-cases.md` 0 (R-3, carried as R-10), `docs/spec/audio-interface.md` 1,
   `docs/spec/audio-mixer-cases.md` 1, `docs/spec/audio-mixer-run.md` 1, `docs/spec/audio-mixer-variants.md` 1,
   `docs/spec/state-microcode-cases.md` 1, `docs/evidence/phase14-perf.md` 1, `docs/spec/rsp-corpus-refusals.tsv` 1.
   A search of every line added since the base under `docs`, `fixtures/qmix` and `scripts/perf-baseline.py` for accuracy,
   compatibility, games, audio quality and libdragon software finds only negations.
5. `sh scripts/build-ucode.sh --check-tracked`: `ucode: no tracked file has a corpus or segment digest`. The Task 3 regex
   (`harness.rdp-oracle-authority`, `gov.rights.repo`, `gov.pii.repo`, `gov.claims.repo`, `repo.ucode-refusal-scan`, with
   their two setup names): 7 of 7 passed. `sh scripts/pii-scan.sh --tree` in the clone: `findings=0`.
6. Plan files: 8 (`14-01` to `14-08`), at most 9 with 14-07 present; 14-09 is absent. Guard mutation: two empty scratch
   files `14-10-PLAN.md` and `14-11-PLAN.md` in the clone give 10 and the check fails (exit 1); removed afterwards.
   The plan's Task 3 verify (n=8, m=69, t=418) exits 0.
7. Pins: every run-recorded number of `docs/spec/audio-mixer-run.md` sits on a `- regression pin` line (7 base, 7 variant
   lines). The VER-07 cut ticks are printed by the test as `regression pin (provisional id)` and are not in a document.
   `docs/spec/rsp-queue-tracer.md`, `fixtures/qtrace`, `core/t64_machine.c`, `core/t64_isviewer.c` and
   `docs/abi/provisional-profiles.txt` are unchanged since the base, so no profile text moved and the Phase 13 tracer pins
   were not re-recorded.

## Task 4: close record and lint

- Step A (RED, before `14-CLOSE.md` existed): `python3 -B scripts/lint-plans.py --phase-dir
  .planning/phases/14-mixer-to-the-audio-interface --close`: `REQIDS ...: 0 close records match *-CLOSE.md, exactly one is
  required`, `plan-lint: findings=1`, exit 1.
- Step B: `14-CLOSE.md` written. The hosted pair of run 46836192306 was read before the record was written (see below),
  so AUD-04, AUD-05 and VER-07 carry CLOSED lines with that evidence, and PERF-01 a CLOSED line for its pins-gated
  numbers. The ids were moved from requirements-partial to requirements-completed in the owning SUMMARYs.
- Step C: the lint with `--close --base d87ef58...`: `plan-lint: findings=0`, exit 0.

## Hosted evidence read from run 46836192306 (head 02e883efa12ee3d51b5c410ccb6bee01addb5330, event push, both jobs green)

Workflow `ci` on a push of `origin/main`; the head is the reviewed head. Both job logs were read with
`gh run view --log --job` (read-only):

- gate-linux (job 143305116737): success, `[gate] host: Linux x86_64`, GNU 13.3.0, `T64_WERROR="ON"`, `[gate] total 345s`,
  `[gate] PASS`, `100% tests passed, 0 tests failed out of 418`, `test inventory PASS preset=gate count=418`.
- gate-macos (job 143305116908): success, `[gate] host: Darwin arm64`, `[gate] total 445s`, `[gate] PASS`,
  `100% tests passed out of 418`, `test inventory PASS preset=gate count=418`.
- Linux compile (open item O-7): the gate-linux log shows
  - `[184/394] Building C object core/CMakeFiles/test_ai_start_interrupt.dir/tests/test_ai_start_interrupt.c.o`
  - `[229/394] Building C object core/CMakeFiles/test_qmix_observer.dir/tests/test_qmix_observer.c.o` (the observer that
    also runs the variants ROM)
  - `[231/394] Building C object core/CMakeFiles/test_state_v27_microcode.dir/tests/test_state_v27_microcode.c.o`
  - `[311/394]`, `[320/394]` and `[329/394]`: the three links.

  The gate-linux log has no `warning:` or `error:` line. The gate-macos log has eight
  `ld: warning: ignoring duplicate libraries: 'tools/common/libt64_common.a'` lines, also present (eight) in the run
  14-04 read, so not new in plans 14-05 to 14-07 (R-11).
- Every Phase 14 name passed on both jobs: the five VER-07 names, the eight `repo.qmix-*` and `unit.core.qmix.*` names
  and the eight `unit.core.ai.start-interrupt.*` names (seconds in the Task 2 table and in `14-CLOSE.md`).

## Findings

| id | plan | observed | expected | severity | disposition |
|----|------|----------|----------|----------|-------------|
| R-1 | 14-01 | the AUD-05 test file first appears in the code commit 095c68a | expectations commit before the test file | info | accepted in 14-REVIEW-audio.md (07a9daa precedes 095c68a; mutants KILLED) |
| R-2 | 14-03 | the Observed summary of `audio-mixer-run.md` named the observed RSP PC 0x248 outside a `regression pin` line | every run-recorded number labelled | low | resolved by plan 14-08: the line now reads "(observation of this run, not a pin and not asserted by any test)"; edited in place, the file keeps 127 lines, so the `:102` and `:108` citations of `scripts/perf-baseline.py` still hold |
| R-3 | 14-01 | `audio-start-interrupt-cases.md` does not carry the microcode claim wording | wording in the Phase 14 records | info | accepted in 14-REVIEW-audio.md (no microcode in that document; it carries the negation; the family section of `audio-interface.md` carries the wording) |
| R-4 | 14-02 | the model's selftest opens the expected file and the cases document | the model reads only the two includes | info | accepted in 14-REVIEW-audio.md |
| R-5 | 14-02 | 339 and 216,919 coincide with run values | no pin copied into an expectation | info | accepted in 14-REVIEW-audio.md (both derived before the run) |
| R-6 | 14-04 | the seed script's `--clone` mode needs a patch | scratch clone with history | info | accepted; plan 14-08 used the same hand steps |
| R-7 | 14-02, 14-03, 14-07 | `runner/CMakeLists.txt` gained 60 lines (six `repo.qmix-*` registrations); the 14-08 Task 2 verify names `runner` whole and exits 1 as written | no runner change since the base | info | accepted: test registrations only, no runner source changed and the runner import is still state 25 only; the verify with `runner/CMakeLists.txt` excluded exits 0; no fix plan |
| R-8 | 14-08 | two clone gate attempts failed with `***Timeout` at 862 to 1032 s elapsed on names whose TIMEOUT is 30 or less | gate PASS | info | host event: sleep and deep-idle wake events in the host power log inside both runs; the third attempt with system sleep prevented passed 418 of 418 in 127 s; no limit widened |
| R-9 | 14-05 | hosted Linux `import-qmix` 9.83 s, above the 14-05 hosted projection of 8.2 s (3.5 times native) | below TIMEOUT | info | below TIMEOUT 30 (ratio 0.33); no TIMEOUT change indicated |
| R-10 | 14-08 | the claim wording count is 0 in `audio-start-interrupt-cases.md` (the plan's Task 3 item 4 lists it) | wording present | info | same as R-3, accepted with the same reason |
| R-11 | none | eight macOS `ld: warning: ignoring duplicate libraries` lines in the hosted log | no new diagnostic | info | pre-existing (same eight lines in run 46825600273); not a Phase 14 change; no fix plan |

## Verdict

no real defect

Plans 14-05 to 14-07 were independently shown to meet the following:
- the VER-07 invariants and the variants expectations come first, by swapped-order and right-order ancestry;
- the five VER-07 names pass twice with equal output, the class-b control fails as it must, and both VER-07 mutants are
  KILLED;
- no state code, `core/include` or runner source changed since the base, and the state-container limit lines exist;
- the PERF-01 script is outside CTest, the gate, preflight and CI, its wrong-pin control prints no timing and exits 1,
  its pins equal the cited lines, and the evidence file is labelled and claims nothing;
- the variants pass, the base expectations and base ROM rows are unchanged;
- the digest sweep shows 0 differences; the oracle files, the 39 oracle rows and the ledger cut rows are unchanged;
- the wording, rights and PII checks are clean, and the phase has 8 plan files.

## ORCHESTRATOR-ONLY post-push items (not executor tasks)

1. Push the commits of plan 14-08 and watch the hosted gate-macos and gate-linux pair for that head. The plan 14-08
   commits are docs and bookkeeping only (this record, `14-CLOSE.md`, the SUMMARY moves, the REQUIREMENTS ticks and the
   one-line observation label in `docs/spec/audio-mixer-run.md`). One rerun of the same head is allowed; a second failure
   gets a numbered fix plan.
2. The hosted job logs of run 46836192306 (head 02e883e) were read for this record and the PENDING lines were turned into
   CLOSED lines with that run id, head and the names it shows; AUD-04, AUD-05 and VER-07 were moved to
   requirements-completed in the owning SUMMARYs (PERF-01 was already completed in 14-06). If the new head's pair is not
   green, return the affected ids to PENDING.
3. AUD-04, AUD-05, VER-07 and PERF-01 are ticked in REQUIREMENTS.md (checkboxes and traceability) by plan 14-08 at the
   orchestrator's direction. The Phase 14 plan list and status in ROADMAP.md and STATE.md are the orchestrator's; also
   the O-8 bookkeeping (GATE-03 and GATE-06 boxes, the STATE.md focus line).
4. Mutant or TIMEOUT items pending: none. Both VER-07 mutants are KILLED in the clone; the TIMEOUT audit against hosted
   run 46836192306 is in the Task 2 table.
5. Notes for the Phase 15 planner:
   - the VER-08 limits list of `14-CLOSE.md` (ACTIVE_IMEM_WRITE excluded; SP DMA arbitration is software policy; SP DMA
     register read-back and the 8 KiB AI address carry not modelled; VADPCM and stereo-flag waveforms refuse or are
     excluded; runner raw capture not used for the mixer; runner state import state 25 only; the AUD-05 idle start is an
     interpretation, software policy, unqualified against hardware; the A3 VMACF alignment is not proven);
   - the provisional pins to re-record as Phase 15 behavior lands: the base and variant pins of `audio-mixer-run.md` and
     `qmix_judge.py`, the PERF-01 PINS of `scripts/perf-baseline.py` (which cite document line numbers), the Phase 13
     tracer pins, and the VER-07 cut ticks printed by the test;
   - the kernel JR-target and DMA-span rows stay open for the rdpq tracer.
   - Host trap: on this workstation an unattended run can be suspended by system sleep; long native runs should hold a
     system-sleep assertion, or a `***Timeout` far above the TIMEOUT is a host event, not a test result.
