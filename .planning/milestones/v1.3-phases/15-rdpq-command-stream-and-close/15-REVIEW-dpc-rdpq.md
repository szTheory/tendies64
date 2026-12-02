# Phase 15 review: VID-08 DPC latch, VID-09 image and NoOp rules, and the rdpq run (plans 15-01 to 15-04)

Reviewed head (40-hex): a0a63fbae5f6ae4603fd8e3019b121b19f7021e6
- Phase base: 3d23d04b024e614f07304aed51a33742746581cc (the parent of 102948d, the first commit that added `15-01-PLAN.md`)
- Sweep base: 30bbc90359e7bcc764856058f8ea67581243d888 (`docs/evidence/phase13-bases.txt`)
- Recorded expectations commits (`docs/evidence/phase13-bases.txt`): VID-08 DPC expectations commit 724bcc928918a227015ccb19c8ca91a99e166a1f;
  VID-09 image and NoOp expectations commit 15baef94ecdd91e416421e1ef27771e0cc3f4531; rdpq checker commit
  071c90180b474125946e619c25fa60cd74eca5bd; rdpq expectations commit 9f10185b79a8433a3d05f03dd8fa50ff216fe1b6
- Seal records (ignored `build/15-01/commits.txt`, `build/15-02/commits.txt`, `build/15-03/commits.txt`, copied into the
  review directory as read-only inputs): 15-01 code ce701d1, refresh 75a4edf, bodies 9, controls 5762007; 15-02 code
  1b8f52f, refresh 9c1feff, bodies 2, controls 333bdaa; 15-03 checker 071c901, expectations 9f10185

Reviewer: a separate executor agent, not the one that executed plans 15-01 to 15-04. It re-derived each result below in the
clone and did not rely on the SUMMARYs.

Method: a history-keeping `git clone --no-hardlinks` of the shared repository at the reviewed head under
`build/15-review/dpc-rdpq/src`, with the read-only build inputs that `scripts/abi11-scratch-seed.sh` lists (the built
fixtures, the pinned Binutils install tree, the host-tools record) copied in, never linked. The `--clone` mode needs a
staged patch and none exists for a committed head, so the same steps were done by hand, as plans 13-16 and 14-04 did.
Step logs, the hosted job logs, the observer records and a scratch probe are kept beside the clone, under
`build/15-review/dpc-rdpq`. Scratch edits in the clone (eleven seal mutation controls and one revert of the R8a narrowing)
were reverted file by file and the clone rebuilt; `git status --porcelain` in the clone is empty afterwards. In the shared
tree nothing was written except this record and the plan SUMMARY: no `ninja -t clean`, no fixture rebuild and no write to
the shared build tree. Evidence tier: authored-scope software interface. Every number recorded on the provisional si-v3
ids is a regression pin.

## Task 1: full gate in the clone

- Load average at start: 5.53 (1 min), 5.15, 4.95. No wait was needed.
- `caffeinate -s -i sh scripts/gate.sh` in the clone: `[gate] PASS`, total 158 s (ctest 122 s, `100% tests passed out of
  437`, `test inventory PASS preset=gate count=437`, core-lint ok). The tests that need history (ancestor checks) ran
  with history. Wall time of the command: 158 s.
- `LastTest.log` copied aside, outside the clone. Failing names: none.
- `ctest -N -L phase15` in the clone: 19 names.

## Task 2: VID-08 and the image and NoOp rules (plans 15-01 and 15-02)

1. Expectations-first ordering (swapped order first, so each check is live):
   - VID-08: `core/tests/test_dpc_family.c` (and `test_state_v27_dpc.c`) first appear in the code commit ce701d1.
     Swapped, `git merge-base --is-ancestor ce701d1 724bcc9`: exit 1. Right order, `is-ancestor 724bcc9 ce701d1`: exit 0.
   - VID-09 image and NoOp: `core/tests/test_rdp_family_images.c` first appears in the code commit 1b8f52f. Swapped,
     `is-ancestor 1b8f52f 15baef9`: exit 1. Right order, `is-ancestor 15baef9 1b8f52f`: exit 0.
   - `git show --stat` of 724bcc9 lists only `docs/spec/dpc-pending-cases.md` (276 lines); of 15baef9 only
     `docs/spec/rdp-family-image-cases.md` (219 lines).
   - Neither cases document has a commit after its expectations commit, and `git diff <commit> HEAD` on each is empty.
     There are no correction commits.
2. Isolated seal refreshes:
   - 15-01: refresh 75a4edf has numstat `9 9` on one file, `scripts/check-rsp-no-hle.py`, and changes exactly the
     nine digest lines its subject names (`bodies 9`). Swapped `is-ancestor 75a4edf ce701d1`: exit 1; right order:
     exit 0. Controls 5762007 is the child of 75a4edf and changes only `scripts/tests/test_rsp_no_hle.py` (59 added
     lines); swapped `is-ancestor 5762007 75a4edf`: exit 1; right order: exit 0.
   - 15-02: refresh 9c1feff has numstat `2 2` on the same one file (`supported_opcode`, `apply_pending_command`;
     `bodies 2`). Swapped `is-ancestor 9c1feff 1b8f52f`: exit 1; right order: exit 0. Controls 333bdaa is the child of
     9c1feff and changes only the controls file (31 added lines); swapped exit 1, right order exit 0.
   - Only 75a4edf and 9c1feff touch `scripts/check-rsp-no-hle.py` since the base (numstat `10 10` overall). Of the 24
     sealed `core/t64_rdp.c` bodies, 14 digests are byte-equal to their Phase 14 values at the base; the 10 changed
     ones are exactly the nine of 15-01 plus `supported_opcode` (`apply_pending_command` was refreshed by both plans).
     No other sealed digest line changed.
3. `ctest -R '^(repo\.rsp-no-hle|repo\.si-membership-sites|unit\.core\.(dpc|rdp-family)\.|unit\.core\.state\.v27-(dpc|detached))'`:
   16 matched (`ctest -N` gives 16 too), and all 16 passed. The eleven mutation controls were then applied by hand to
   the clone's `core/t64_rdp.c` with the anchors of the controls file:
   - Baseline: checker exit 0.
   - Each of `apply_pending_command` (latch anchor), `command_span_valid`, `dpc_status_value`, `finish_if_idle`,
     `handle_row`, `schedule_next_committed`, `t64_rdp_event`, `t64_rdp_read_register`, `t64_rdp_write_register`,
     `apply_pending_command` (detached-image anchor) and `supported_opcode`: exit 1 with exactly one line
     `FAIL: core/t64_rdp.c :: <body>: executable body changed; fetched-path review is required`, naming that body.
   - After the file was restored: exit 0 again.
4. Mutants (load 6.84 at start, at most 8; clone clean): `caffeinate -s -i python3 -B scripts/p10-mutants.py --run
   vid08-pending-start-drop vid08-end-after-drain-ignore vid08-busy-clears-at-drain vid09-noop-refused
   vid09-detached-colour-legacy` in the clone, baseline 5 checks green. All five were KILLED:
   - `vid08-pending-start-drop`, killed by `test_dpc_family:start-while-busy`;
   - `vid08-end-after-drain-ignore`, killed by `test_dpc_family:incremental-end`;
   - `vid08-busy-clears-at-drain`, killed by `test_dpc_family:busy-until-syncfull`;
   - `vid09-noop-refused`, killed by `test_rdp_family_images:noop`;
   - `vid09-detached-colour-legacy`, killed by `test_rdp_family_images:legacy-refusals`.
   Plans 15-01 and 15-02 deferred no mutant, so no deferral is carried.
5. Digest sweep: `scripts/digest-sweep.py --base 30bbc90359e7bcc764856058f8ea67581243d888 --head HEAD`, with the four si-v3
   ids (`-si-v3`, `-e4k`, `-e16k`, `-s32k`) as `--head-extra-id`. Result: `sweep: 2362 shared lines, 0 differences,
   370 head-only lines`.
6. Unchanged since the base:
   - `git diff BASE HEAD -- core/include` plus the eight `core/tests/test_rdp*.c` files that exist at the base
     (`test_rdp.c`, `_blender`, `_combiner`, `_copy`, `_depth`, `_depth_composite`, `_texture`, `_triangles`): empty.
     The only `core/tests` changes are four added files (`test_dpc_family.c`, `test_state_v27_dpc.c`,
     `test_rdp_family_images.c`, `test_qrdpq_observer.c`).
   - `docs/spec/rdp.md`: numstat `62 0`, and the 571 base lines are a byte prefix of the head file (append only).
   - `docs/spec/state-container.md`: numstat `16 0`, the 1239 base lines are a byte prefix (append only).
   - Production diff since the base: `core/t64_rdp.c` 91/32, `core/t64_internal.h` 81/1, `core/t64_state.c` 5/1 (a
     comment only, as the 15-02 SUMMARY says).
7. Profile text and pins:
   - `core/t64_machine.c`, `core/t64_isviewer.c` and `docs/abi/provisional-profiles.txt` (the non-test files that name
     the si-v3 ids, besides `core/CMakeLists.txt`, whose diff adds 143 lines and removes none) are unchanged since the
     base, so the descriptor and policy text of the four si-v3 rows is unchanged.
   - `docs/abi`, `docs/spec/rsp-queue-tracer.md`, `docs/spec/audio-mixer-run.md`, `fixtures/qtrace` and
     `fixtures/qmix` are unchanged since the base, and the gate's tracer and mixer checks passed, so no Phase 13 or
     14 provisional pin moved and none was re-recorded.

## The R8a narrowing of plan 15-01 (review item)

Plan 15-01 accepted an END write of 0 on fresh family state (no START latched, running end 0, CURRENT 0) as a zero-byte
no-op. Row R8a of `docs/spec/dpc-pending-cases.md` refuses END `0x00100000` in that state, "nothing to continue", and does
not state the value 0. The code refuses, with no START latched, any END below the running end or CURRENT, and any END
above CURRENT while the running end is 0. A scratch probe (`build/15-review/dpc-rdpq/probe`, built against the clone's
library, never committed) gave, at tick 1000 of the cases document's common setup:

| Id | END = 0 | digest | then END `0x00100000` (R8a) | then END `0x00000008` | registers after |
|----|---------|--------|-----------------------------|-----------------------|-----------------|
| `...-si-v3-s32k` (family) | accepted | unchanged | refused (status 19), digest unchanged | refused, digest unchanged | START, END, CURRENT 0, STATUS `0x080`, running end 0, no event, refusal reason 0 |
| `...-si-v2-s32k` (earlier id) | accepted | unchanged | refused | refused | the same |
| `...-rdp-vi-filter-v9-ai-v1` (earlier id) | accepted | unchanged | refused | refused | the same |

- On the family, END 0 then START `0x00100000` then END `0x00100020` runs S as row R3 does (STATUS `0x480` after START,
  `0x1E8` after END, `0x0E0` at tick 1008). The same sequence with and without the leading END 0 gives equal machine
  digests at ticks 1000 and 1030.
- So the accepted write changes no register, no state member and no digest, queues no event, and leaves R8a's refusal
  in force for every END that would fetch a word. Both earlier ids accept the same write under the unchanged Phase 4
  rule (an END equal to CURRENT is accepted), and the cited incremental rule of the cases document, applied from a last
  end of 0 to a new end of 0, is the zero-byte transfer of row R6.
- The narrowed rule is stated in the appended `docs/spec/rdp.md` family section (97a30e6: "an END that would fetch words
  with no START latched and no transfer accepted since reset or the last refusal [is] refused"), and
  `docs/spec/rdpq-run.md` lists "the zero-byte END on fresh state" under software policy with no committed row.
- It is load-bearing: the kernel's RdpSetBuffer writes END before START (finding A6 of the cases document), and the rdpq
  first send writes END 0, START, END (`qrdpq_checker.py` anchor "DPC writes of the first send"). A scratch revert of
  the narrowing in the clone (`value > dpc_current` to `>=` in the R8a clause) left all nine `unit.core.dpc.*` and
  `unit.core.state.v27-dpc.*` names green, but made `repo.ucode-refusal-scan` fail (probe disagreement on MTC0, missing
  ledger rows for kernel 0x1d8, mixer 0x1d8, rdpq 0x1d8 and rdpq 0xd1c) and `repo.qrdpq-check` fail (refusal count
  2799088, first RSP refusal at PC 0x1a4, the kernel RdpSetBuffer END row). The file was restored and the clone rebuilt;
  both names passed again.

Decision: an acceptable interpretation, recorded here as R-1. It is not a defect and needs no correction commit. The
cases document's R8a row and every value it lists are still refused, and its stated reason is about words to fetch. The
accepted write is observationally a no-op, it matches the existing transport behaviour of the earlier ids, and two gate
names already fail if it is withdrawn. A correction commit would only add a row for a value the document does not list.
It would be an expectation edit after the code, which the review may not make, and it would add no control.

## Task 3: rdpq (plans 15-03 and 15-04)

1. Expectations-first ordering (swapped first):
   - Checker before expectations: swapped `is-ancestor 9f10185 071c901`: exit 1; right order `is-ancestor 071c901
     9f10185`: exit 0. 071c901 holds exactly `qrdpq_checker.py` and `qrdpq_layout.inc`. 9f10185 holds exactly
     `qrdpq.stream.json`, `qrdpq.expected.json` and `docs/spec/rdpq-stream-cases.md`.
   - The commits since the base that touch `fixtures/qrdpq/qrdpq.S`, `qrdpq.ld`, `scripts/build-qrdpq-fixture.sh`,
     `fixtures/manifest.json` or `core/tests/test_qrdpq_observer.c` are 5b8b4a9 (guest), afba952 (builder and the two
     manifest rows) and 667c3c9 (observer). For each, swapped (`is-ancestor <commit> 9f10185`) gives exit 1 and right
     order gives exit 0.
   - The five expectation files have no commit after their commit and `git diff <commit> HEAD` on each is empty.
     `docs/evidence/phase13-bases.txt` carries no correction line. No correction commit exists.
2. Independence of the checker:
   - `qrdpq_checker.py` imports only standard-library modules (`__future__`, `argparse`, `json`, `os`, `re`, `sys`).
   - Its derivation reads only `qrdpq_layout.inc`. The selftest also opens the two literal files and its own source,
     for byte comparison and the import rule only.
   - The pins of `docs/spec/rdpq-run.md` (565699, 564381, 565418, 58 and the digest) were searched as decimal, comma
     and hex forms, and as the digest prefix, in the checker, the include, the two literal files and the cases
     document. No coincidence: none occurs.
   - Passthrough disposition: the checker's `PASSTHROUGH8` lists 21 ids. Its selftest case "run set: every
     pure-passthrough 8-byte id is queued and sent, except the excluded 0xF1" passes. 0xF1 is carried as a limit with
     its refusing lines: RDP opcode 0x31 has no row in the opcode table of `docs/spec/rdp.md` (0x30 and 0x32 are present),
     and refusal 3 (unsupported opcode) is in `docs/spec/rdp-family-image-cases.md` lines 71 to 72.
3. Reproduction:
   - `python3 -B fixtures/qrdpq/qrdpq_checker.py --selftest`: `qrdpq checker selftest: PASS (39 cases)`;
     `--selftest-anchors`: `PASS (34 cases)`.
   - The records directory was deleted and the observer, check and controls run twice. The three records (main,
     wrong-literal, legacy) are byte-equal between run 1 and run 2 and to the gate run. The judge `--check` output is
     byte-equal between the two runs: 74 PASS, 0 FAIL, 8 observation lines, `qrdpq record PASS`, and all five
     regression pins match. The `--check-controls` output is byte-equal too: `qrdpq controls PASS`.
   - Hand controls by the reviewer:
     - `--check` on the legacy record exits 1 with the first FAIL `FAIL kernel idle pc: got 0x14, want 0x18`
       (62 FAIL rows);
     - `--check` on the wrong-literal record exits 1 with exactly five FAILs: the variant word, word 37
       (`0xF700000007C107C1`), pixel rows 8 and 23 and the whole target (`0x07c1`);
     - `--check-controls` with the wrong-literal and legacy records swapped gives `qrdpq controls FAIL (1)`;
     - a copy of main with `pins.completion_tick` plus 1 exits 1 with `regression pin DRIFT completion_tick: recorded
       565699, observed 565700`.
4. Pins: the five run-recorded pin lines of `docs/spec/rdpq-run.md` (completion tick, SyncFull completion ticks, MI DP
   edge ticks, SP DMA descriptor count, final digest) each start with `- regression pin (recorded on a provisional id;
   never cross-phase evidence)`. The judge's pin section asserts the same values. The record also holds run
   observations outside the pin lines (R-3).
5. Ledger: the diff since the base has numstat `12 7`, from ce701d1 and 667c3c9 only.
   - The seven changed rows are the four VID-08 rows (kernel 0x1a4, 0x1d8, 0x1c4 and rdpq 0xd1c, open to closed on the
     family) and the three observed rows (kernel JR targets, kernel DMA RDRAM spans, rdpq IMEM destination).
   - Five lines are appended: one comment line that carries the claim wording, and four observed REGISTER rows.
   - The 12 mixer rows with status cut (the 11 cut rows plus the LTV row) are byte-equal to the base. So are all 30
     VID-10 rows: the 28 triangle instruction rows (VMOV, VSAR, VRCP, VRCPH, VRCPL, LDV) and the 2 RESEARCH rows.
   - `repo.ucode-refusal-scan` passed.
6. Wording:
   - The exact one-line claim wording appears in both `docs/spec/rdp.md` family sections (lines 605 and 633, sections
     starting at 573 and 607), once in `docs/spec/rdpq-stream-cases.md`, once in `docs/spec/rdpq-run.md`, once in
     `docs/spec/dpc-pending-cases.md`, and twice in the ledger.
   - `docs/spec/rdp-family-image-cases.md` does not carry it. It records no run and claims none, and it carries the
     negation sentence (R-6).
   - A search of the added lines of the seven Phase 15 documents for "libdragon runs", compatibility, accuracy and
     games finds only negations ("nothing is claimed about libdragon software, games, ... accuracy or hardware
     compatibility").
7. Rights and PII:
   - `sh scripts/build-ucode.sh --check-tracked`: `ucode: no tracked file has a corpus or segment digest`.
   - The Task 3 regex (`unit.core.qrdpq.observe`, `repo.qrdpq-*`, `repo.ucode-refusal-scan`,
     `harness.rdp-oracle-authority`, `gov.rights.repo`, `gov.pii.repo`): 11 matched (`ctest -N` gives 11 too, fixture
     setups included), and all 11 passed.
   - `sh scripts/pii-scan.sh --tree` in the clone: `findings=0`.
   - The 13 `EXPECTED_CORPUS_PATHS` files and `scripts/check-rdp-oracle-authority.py` are unchanged since the base.
   - The manifest diff adds lines only (numstat `66 0`). The first 69 entries are json-equal to the base, which covers
     the 39 pinned oracle rows. The two appended entries are `qrdpq-rom` and `qrdpq-wrong-literal-rom`.

## Hosted evidence read from run 46891010291 (head a0a63fbae5f6ae4603fd8e3019b121b19f7021e6, event push, both jobs green)

The run is workflow `ci` on a push of `origin/main`. `git branch -r --contains 667c3c9` gives `origin/main`, and the head
is the reviewed head, the latest pushed head that contains plan 15-04. Both jobs were read with `gh run view --json jobs`
and `gh run view --log --job` (read-only). The Binutils cache was hit on both jobs (key `69d0bfd4...`), so the run is a
warm sample.

- gate-macos (job 143494802972): success, 13:23:51Z to 13:31:22Z = **451 s**. `[gate] host: Darwin arm64`, Apple clang
  21.0.0, cmake 4.5.1. Gate step 392 s (`[gate] total 392s`): sh-n 0, lint-selftest 8, fixture-qualification 2,
  configure 1, build 34, boot-evidence-selftest 24, test-inventory-selftest 4, test-inventory 2, ctest 295, core-lint
  21. `100% tests passed out of 437`, `Total Test time (real) = 295.10 sec`, `test inventory PASS preset=gate
  count=437`. Other steps: Binutils restore 1 s, audio qualification records 34 s (4 of 4), Phase 9 records 3 s, and
  every other step 4 s or less.
- gate-linux (job 143494803417): success, 13:23:52Z to 13:28:54Z = **302 s**. `[gate] host: Linux x86_64`, GNU
  13.3.0, cmake 3.31.6. Gate step 246 s (`[gate] total 245s`): lint-selftest 16, fixture-qualification 2, build 27,
  boot-evidence-selftest 10, test-inventory-selftest 1, ctest 177, core-lint 11. `100% tests passed, 0 tests failed
  out of 437`, `Total Test time (real) = 176.70 sec`, inventory PASS count=437. Audio records 34 s.
- Linux compile of the four new C files (open item O-10), from the gate-linux build log:
  - `[230/403] Building C object core/CMakeFiles/test_dpc_family.dir/tests/test_dpc_family.c.o`
  - `[232/403] Building C object core/CMakeFiles/test_state_v27_dpc.dir/tests/test_state_v27_dpc.c.o`
  - `[234/403] Building C object core/CMakeFiles/test_qrdpq_observer.dir/tests/test_qrdpq_observer.c.o`
  - `[237/403] Building C object core/CMakeFiles/test_rdp_family_images.dir/tests/test_rdp_family_images.c.o`

  All four are linked (`[331/403]`, `[362/403]`, `[363/403]`, `[370/403]`). `core/t64_rdp.c` compiles at `[29/403]`
  under Werror. The log has no compiler `warning:` or `error:` line. The five "warning" matches are a git hint at
  checkout and Node deprecation notices in the upload step.
- `repo.qrdpq-qualify` passed on both hosts (2.29 s macOS, 0.95 s Linux). Each host checks its built ROMs against the
  same literal manifest digests, so the two hosts' ROMs are byte-identical by the shared table. The digests are not
  printed in the logs.
- Earlier Phase 15 heads, all green on both jobs (gate-macos / gate-linux job seconds): 46878821501 (cb3299a) 442 / 293;
  46881752139 (bb18775) 591 / 294; 46887951357 (4e95d03) 546 / 287.

Seconds of the 19 Phase 15 names on hosted macOS and Linux against their literal TIMEOUT. Native seconds are from the
clone gate (ctest with 4 jobs, load about 5):

| name | macOS s | Linux s | native s | macOS / native | TIMEOUT | COST |
|------|---------|---------|----------|----------------|---------|------|
| unit.core.qrdpq.observe | 3.69 | 3.16 | 0.81 | 4.6 | 20 | 0.95 |
| unit.core.state.v27-dpc.cut-export | 2.52 | 2.11 | 0.94 | 2.7 | 30 | 0.79 |
| repo.qrdpq-qualify | 2.29 | 0.95 | 1.07 | 2.1 | 30 | 0.75 |
| unit.core.state.v27-dpc.import-doctored | 1.62 | 1.28 | 0.59 | 2.7 | 30 | 0.52 |
| unit.core.state.v27-detached-colour | 1.50 | 1.24 | 0.56 | 2.7 | 30 | 0.48 |
| unit.core.dpc.refused-writes | 1.13 | 0.86 | 0.44 | 2.6 | 30 | 0.37 |
| unit.core.dpc.legacy-unchanged | 0.43 | 0.35 | 0.18 | 2.4 | 30 | 0.16 |
| repo.qrdpq-check | 0.06 | 0.05 | 0.04 | 1.5 | 20 | 0.03 |
| repo.qrdpq-controls | 0.06 | 0.06 | 0.04 | 1.5 | 20 | 0.03 |
| repo.qrdpq-checker-selftest | 0.05 | 0.05 | 0.03 | 1.7 | 20 | 0.02 |
| unit.core.rdp-family.detached-colour-image | 0.04 | 0.03 | 0.02 | 2.0 | 30 | 0.02 |
| unit.core.rdp-family.legacy-refusals | 0.04 | 0.03 | 0.02 | 2.0 | 30 | 0.02 |
| unit.core.rdp-family.noop | 0.01 | 0.01 | 0.01 | 1.0 | 30 | 0.01 |
| unit.core.rdp-family.syncfull-interrupt-once | 0.01 | 0.01 | 0.00 | n/a | 30 | 0.01 |
| unit.core.dpc.latch-start, start-while-busy, incremental-end, zero-length, busy-until-syncfull (5 names) | 0.01 each | 0.01 to 0.02 | 0.00 | n/a | 30 | 0.02 |

- Sum over the 19 names: 13.50 s on hosted macOS and 10.25 s on Linux, against the phase ceiling of 60 hosted seconds.
- No name is above its TIMEOUT. The largest ratio is the macOS observer, 3.69 s against 20 (each TIMEOUT is at least
  5.4 times its hosted seconds).
- Names whose hosted macOS seconds are under 2.5 times native, or whose ratio is above the 3.5 planning multiplier,
  are R-4 and R-5.

## GATE-05 budget projection (decision 8 (d))

- projection = 451 + 190 = 641 s against 750 s (trigger 720 s)

- The warm gate-macos job of run 46891010291 plus the F-136 cold Binutils cost is below the 720 s trigger, so no trim
  plan is required now.
- The Phase 15 names sum to 13.50 hosted macOS seconds against the 60 s ceiling, so the ceiling is not reached.
- Against the Phase 14 reference run 46836192306 (515 s job, 445 s Gate, 335 s ctest at 418 names), this run is 64 s
  shorter at 437 names (Gate 392 s, ctest 295 s). That is the warm run-to-run spread, not a saving. The four Phase 15
  warm samples range from 442 to 591 s (R-7).

## Findings

| id | plan | observed | expected | severity | disposition |
|----|------|----------|----------|----------|-------------|
| R-1 | 15-01 | an END of 0 on fresh family state is accepted as a zero-byte no-op; R8a lists only `0x00100000` | R8a: "no START latched and no transfer accepted since reset, nothing to continue" | info | accepted interpretation, no correction commit (section above): no register, member, digest or event changes; R8a's value and every word-fetching END stay refused; both earlier ids accept the same write; stated in the rdp.md family section and the rdpq-run limits; withdrawing it reds `repo.ucode-refusal-scan` and `repo.qrdpq-check`, though no `unit.core.dpc.*` case asserts it; plan 15-12 may cite this record in its close record |
| R-2 | 15-01, 15-02 | the test files first appear in the code commits ce701d1 and 1b8f52f | expectations commit before the test file | info | accepted: the plans kept Task 2 uncommitted for the RED run; 724bcc9 and 15baef9 precede the code by ancestry, and all five mutants are KILLED by the named cases in the clone |
| R-3 | 15-04 | `rdpq-run.md` names run observations outside a `regression pin` line: 37 commands, 45 SP DMA descriptors after kernel start, 32 JR targets with their sites, RSP PC 0x248 at the overlay load | every run-recorded number on a `regression pin` line | low | accepted with reason, as Phase 14 R-2: they are labelled observations or describe the appended ledger rows, no test asserts them, and nothing uses them as expectations; 648, 2712, 3120 and 592 are segment sizes of the pinned build; plan 15-12 may label the lines in its close record; no fix plan |
| R-4 | 15-04 | `unit.core.qrdpq.observe` hosted macOS 3.69 s is 4.6 times its clone native 0.81 s, above the 3.5 multiplier the 15-04 estimate used (3.4 s) | 2.5 to 3.5 times native | info | accepted: 0.3 s above the estimate, far below TIMEOUT 20 and the 60 s ceiling; COST is the locked native rule; no limit change |
| R-5 | 15-02 to 15-04 | eight names run on hosted macOS at under 2.5 times native (ratios 1.0 to 2.4): the three judge names, `repo.qrdpq-qualify` and four sub-0.5 s unit names | the 2.5x lower audit bound | info | accepted: sub-0.1 s times are process start and timer resolution, the qualify check is a script and not a state test, and a hosted time below the bound adds no timeout or budget risk |
| R-6 | 15-02 | `rdp-family-image-cases.md` does not carry the microcode claim wording | wording in each Phase 15 record that claims a run | info | accepted: it is an expectation file that records no run; it carries the negation sentence, and the family section of `rdp.md` carries the wording |
| R-7 | GATE-05 | the warm gate-macos samples on Phase 15 heads span 442 to 591 s; the highest plus 190 would be 781 s | projection on the latest warm run | low | accepted under decision 8 (d): the projection uses the latest warm run (641 s, below 720 s); F-139 and F-142 measured a cold delta far below 190 s (47 s), so the high end overstates; the orchestrator re-projects at every later push, and a trim plan follows only if the trigger is met |
| R-8 | 15-05 | the plan text counts 28 triangle ledger rows; the VID-10 rows number 30 | 28 rows | info | accepted: 28 instruction rows plus 2 RESEARCH rows; all 30 are byte-equal to the base |
| R-9 | 15-05 | the `--clone` mode of the seed script needs a patch; none exists for a committed head | scratch clone with history | info | accepted: the same steps were done by hand (the 13-16 and 14-04 precedent) |

## Verdict

no real defect

Plans 15-01 to 15-04 were independently shown to meet the following:
- expectations come first, by swapped-order and right-order ancestry for every pair;
- both seal refreshes are isolated (9 and 2 digest lines in one file), and the eleven mutation controls are live;
- all five VID-08 and VID-09 mutants are KILLED;
- the digest sweep shows 0 differences;
- `core/include`, the pinned RDP tests and the profile text are unchanged, and `rdp.md` and `state-container.md` are
  append-only;
- the rdpq observer and judge reproduce byte for byte in two runs;
- the controls and pin drift are live;
- the ledger diff touches only the four VID-08 rows, the three observed rows and appended lines;
- the wording, rights and PII checks are clean.

The R8a narrowing is an acceptable, recorded interpretation (R-1). Hosted run 46891010291 on the reviewed head is green on
gate-linux and gate-macos. It covers the 19 Phase 15 names and the Linux compile of the four new test files. VID-08 and
VID-09 stay partial until the close record of plan 15-12.

## ORCHESTRATOR-ONLY post-push items (not executor tasks)

1. Hosted pair: read in this review, not owed. Run 46891010291 (head a0a63fb, which contains 15-01 to 15-04) is green on
   gate-linux and gate-macos, from the job logs. The head that carries this review record is a docs-only change. Its
   push and hosted pair are the orchestrator's: one rerun of the same head is allowed, and a second failure gets a
   numbered fix plan.
2. `docs/ci-reviews/LOG.md`: append the `scripts/ci-review.sh 46891010291 --append docs/ci-reviews/LOG.md` Runs row and a
   finding row. The finding row records the 451 s and 302 s jobs, the step times above, the 13.50 s Phase 15 hosted
   sum and the projection 641 s against 750 s (trigger 720 s, not met).
3. Mutant runs deferred for load: none. All five were KILLED in the clone at load 6.84.
4. Trim plan: not required (641 s is at most 720 s, and 13.50 s is at most 60 s). Re-project at every later push
   (decision 8 (d)). The final cold dispatch after the last code commit stays orchestrator-only.
5. PENDING for plan 15-12: the VID-08 and VID-09 REQUIREMENTS ticks follow the 15-12 close record. The close record may
   cite R-1 for the R8a interpretation and label the R-3 observation lines. This review ticks nothing.
