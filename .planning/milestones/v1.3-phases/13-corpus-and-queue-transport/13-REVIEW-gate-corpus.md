# Phase 13 review: gate and corpus cluster (plans 13-01 to 13-06)

Reviewed head (40-hex): 566e9abb0a502a90a24a9913070c84bf5cf5a0c9

Method: a `git archive` scratch tree (one fresh commit, the gate preset built there, fixtures and the pinned Binutils
install tree copied in) for the cheap set, the corpus checks and the six carry mutants; and a second, history-keeping
scratch clone for the preflight stages that need history (the archive clone has no commits behind the sweep base). Nothing
was edited in the shared tree except this record; no `ninja -t clean`, no fixture rebuild and no write outside
`build/13-review` there. Host load during the run was 8 to 19 (the load wait rule was applied before the mutants; no limit
was widened). No hosted run, push or cold-gate measurement was made. Evidence tier: authored-scope software interface.

## Plan 13-01 (GATE-03): archive and reader lint

- `sh scripts/check-planning-readers.sh --with-selftest`: `planning-readers selftest: failures=0`. Would have caught: a
  new gate script or test reading the planning directory, or a lint that no longer rejects the five seeded reader styles.
- `repo.planning-readers` in `ctest -L phase13 -j1` (39 names, 100% passed). Not touched here (a hosted timing question
  belongs to the orchestrator).
- Archive: the Phase 10-12 directories are absent from `.planning/phases` and present under the milestone archive; no
  gate test names them (the lint passes). Would have caught: a reader left pointing at the old location.

## Plan 13-02 (GATE-06): plan lint and the one preflight

- `python3 -B scripts/lint-plans.py --selftest`: `plan-lint selftest PASS: 13 of 13 cases`. Would have caught: a seeded
  violation (more than 4 tasks, SUMMARY without ids, pinned-oracle edit, private path) no longer reported.
- `python3 -B scripts/lint-plans.py --phase-dir <phase>`: `plan-lint: findings=0`, line `G5 exception used: 4 plans`.
- `sh scripts/preflight.sh --selftest`: `[preflight] selftest PASS`. Would have caught: a stage reporting ok when its
  condition fails (a silent Docker must give SKIP, never ok).
- G5 exception rule, two refuse controls on a temporary copy of the record: (a) remove one listed plan: the lint refused
  with `EXCEPTION-REFUSED ... 3 plans listed, 4 plans are over the cap`; (b) change a cited id to a non-never-cut id: the
  lint refused with `EXCEPTION-REFUSED ... listed plan 13-13 does not list requirement GATE-03`. The record lists plans
  13-13 to 13-16 and each listed plan's `requirements` frontmatter contains its cited id (UCODE-01, RSP-08, RSP-08,
  API-08). Every plan has at most 4 tasks (13-01, 13-04, 13-07 have 3); there is no decimal plan id.

## Plan 13-03 (GATE-04, CARRY-01): inventory selftest and the six carry mutants

- `sh scripts/check-test-inventory.sh --selftest`: `selftest removal_controls=11 malformed_controls=5
  ctest_processes=18`. Would have caught: an unbounded number of ctest processes or a removal control that passes.
- `python3 -B scripts/p10-mutants.py --check-anchors`: passed. Would have caught: an anchor text that no longer exists in
  the source it mutates.
- `python3 -B scripts/p10-mutants.py --run` the six carry rows (no controls): six distinct mutants KILLED:
  carry-rgba8-s-floor (4.1 s), carry-rgba8-t-floor (11.1 s), carry-proj-s-floor (3.3 s), carry-proj-t-floor (3.1 s),
  carry-texture-from-major (2.7 s), carry-w5-payload-digest (3.0 s); the first five by
  `test_carry_pins:perspective-copies`, the last by `test_carry_pins:video-payload`. Note: the driver prints each KILLED
  verdict twice (progress line and summary), so the plan's `grep -c KILLED` expectation of 6 reads 12; the six are the six
  distinct names above (plan text issue, not a defect).
- The inventory after-timing on the hosted runners is ORCHESTRATOR-ONLY (below).

## Plan 13-04 (UCODE-01): corpus fetch and manifest rows

- `sh scripts/build-ucode.sh --selftest`: `ucode selftest PASS (29 controls)`. Would have caught: a fetch that accepts a
  wrong hash, wrong size, missing or extra file.
- `sh scripts/build-ucode.sh --check-manifest`: `manifest rows equal the builder list (14)`.
- `sh scripts/build-ucode.sh --check-tracked`: `no tracked file has a corpus or segment digest`.
- Pinned inputs: `git diff --name-only e63e2fb HEAD` (e63e2fb is the parent of the first plan 13-01 commit, the phase base)
  intersected with the 13 paths of `EXPECTED_CORPUS_PATHS` is empty; the first 43 manifest entries are byte-equal (json
  load) to the base manifest; 63 entries at the head, 20 appended.
- The 20 appended rows each have `source_rights` and `binary_rights` cleared, distribution `build-only` and no path field
  (14 source rows, 6 segment rows). `harness.rdp-oracle-authority` and the manifest names pass inside `ctest -L phase13`.

## Plan 13-05 (UCODE-02): o32 build and segment digests

- `sh scripts/build-ucode.sh --selftest-build`: `ucode build controls PASS (9 controls)`. Would have caught: a build that
  accepts a non-o32 register numbering or an oversized segment.
- `sh scripts/build-ucode.sh --qualify`: `six segment rows equal the built segments (header and recipe hashes match)`.
- Linux preprocessing (Docker answered): preflight stage `ucode-linux-preprocess: ok (normalised Linux and host
  preprocessing of the three sources agree)`. The built segment equality on Linux (gate-linux) is PENDING (below).

## Plan 13-06 (UCODE-03): decode table, probe and refusal ledger

- `ctest -R '^(repo\.ucode-|unit\.core\.ucode\.)'`: 8 of 8 passed (scan agreement: 0 disagreements between the authored
  table and the core probe over 1195 distinct words).
- Rights checks (independent, not run by the author): (1) the count of eight-hex-digit words from the local ignored
  words file that occur in the tracked files added by plans 13-04 to 13-06 outside the planning directory (9 files:
  scanner, decode table, builder, probe test, regcheck sources, refusal ledger) is 0; e-mail-shaped strings in the same
  files: 0; (2) `build/evidence` holds no path or text from `build/fixtures/ucode` (no file there references it);
  (3) `sh scripts/pii-scan.sh --tree`: findings=0; (4) `sh scripts/rights-scan.sh`: `tree=1609 history=1598 findings=0`.

## Preflight in the scratch clones (the key link of this plan)

- Archive clone, no base: stages through `pii` ok; `digest-sweep` could not run (`base must be a 40-hex commit id that
  names a commit`: the archive clone has no history). Method limit, see F-4.
- History clone, first run (HEAD equal to origin/main): `pii` FAILED with `RULE P-ZERO-SCANNED history` (F-1).
- History clone with the local `origin/main` ref moved one commit back: `ctest-counts 54 rows, 0 mismatches`, guards ok,
  `timeout-audit 0 too low`, `pii ok`, `digest-sweep ok (2362 shared lines)`, then `linux-compile FAILED` on
  `runner/tests/test_state_runner.c:2531` under the Ubuntu aarch64 compiler (F-2, the known F-143 item).
- History clone with only the `linux-compile` step removed from a scratch copy of the script (the shared script is
  untouched): `ucode-linux-preprocess ok`, `labels ok`, `cheap ok (24 names)`, `post-gate-replay skipped (--no-replay)`,
  `[preflight] PASS`.

## Findings

| Id | Plan | Observed | Expected | Severity | Disposition |
|----|------|----------|----------|----------|-------------|
| F-1 | 13-02 | `preflight` step `pii` fails with `RULE P-ZERO-SCANNED history` (`commits=0 findings=1`) when `origin/main..HEAD` is empty, i.e. when HEAD equals origin/main | an empty history range after a push is skipped or passes; the tree scan already covered the files | low (appears only on a pushed head with no new commit; plan runs commit first) | real defect: needs a numbered fix plan unless the orchestrator accepts "run the preflight only with unpushed commits" in writing |
| F-2 | 13-02 | `linux-compile` fails in the aarch64 Ubuntu container: `-Werror=format-truncation` at `runner/tests/test_state_runner.c:2531` | pass | known item F-143 | accepted limit: orchestrator decision of 2026-12-01 (strict stage; hosted x86_64 gcc is the authority); recorded in `deferred-items.md` |
| F-3 | 13-03 | the plan's Task 3 count `grep -c KILLED` = 12 for six mutants (each verdict is printed twice) | 6 | none (plan text) | accepted: six distinct names killed |
| F-4 | review | the `git archive` clone has no history, so the preflight sweep and pii range cannot run in it | those stages run | none (method) | accepted: a history-keeping clone was used for them |

Verdict: defects: F-1 (low, a preflight tool defect; every product and corpus check passed). No corpus rights finding, no
pinned input changed, six carry mutants killed, the lint accepts the recorded exception and refuses both controls.

## ORCHESTRATOR-ONLY post-push items (not executor tasks)

All items are PENDING; none has run.

1. PENDING (GATE-04): after the first push containing plan 13-03, read the hosted inventory selftest step line of
   gate-macos and gate-linux with `gh run view` and append the after finding to `docs/ci-reviews/LOG.md` with the owning
   script (compare against 61 s cold and 73 s warm macOS, 24 s and 14 s Linux). GATE-04 is PARTIAL until plan 13-16's
   post-push record exists; it stays out of requirements-completed.
2. PENDING (UCODE-02): hosted gate-linux equality of the six segment digests with gate-macos. UCODE-02 is PARTIAL until
   plan 13-16's post-push record exists.
3. PENDING: the hosted pair for the head containing plans 13-01 to 13-12 green (one rerun of the same head allowed). The
   hosted macOS `repo.planning-readers` 20 s timeout seen on an earlier head (2.4 s locally) is the orchestrator's item.
4. PENDING: the first real Docker hang, if any, recorded against the 15 s silence rule (GATE-06). Docker answered in
   this review, so no hang was observed.
