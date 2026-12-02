---
phase: 14-mixer-to-the-audio-interface
plan: 04
subsystem: review
tags: [review, aud-04, aud-05, ancestry, seals, mutants, digest-sweep, hosted-evidence]
status: complete
requires:
  - phase: 14-mixer-to-the-audio-interface
    provides: plans 14-01 (AUD-05), 14-02 (mixer model, expectations, guest, ROMs), 14-03 (mixer run, controls, pins, ledger)
provides:
  - .planning/phases/14-mixer-to-the-audio-interface/14-REVIEW-audio.md (method, Task 1 to 3 results, hosted evidence, findings R-1 to R-6, verdict, ORCHESTRATOR-ONLY items)
affects: [14-05, 14-08]
actuals:
  tokens: 4400
  tasks: 4
  commits: 1
plan_head_before: 0ff27c0881d051fb5912cc7add4dffc294642621
plan_head_after: ca83f2a61962068fe890a9ec70869c143dca4fd1
requirements-completed: []
requirements-partial: [AUD-04, AUD-05]
key-files:
  created: [.planning/phases/14-mixer-to-the-audio-interface/14-REVIEW-audio.md]
  modified: []
key-decisions:
  - "Verdict 'no real defect': nothing is routed to fix plan 14-09 from plans 14-01 to 14-03."
  - "The hosted item was read and recorded from the logs of run 46825600273 (head 0ff27c0, the reviewed head). It is not marked PENDING: both jobs are green and every required name and compile line is in the logs."
deviations:
  - "Preflight order: the plan's Task 4 lists the preflight before the commit. The preflight ran after the review-record commit because a default-base preflight on a head equal to origin/main fails pii with P-ZERO-SCANNED (14-03 trap)."
  - "Commit trailer: the executor brief asks for Co-Authored-By: Claude Sonnet 5.5. The commits carry Co-Authored-By: Claude Opus 5.5, the model that ran this plan, as the session attribution instruction says. Plans 14-01 to 14-03 had the same conflict."
  - "Hand controls added beyond the plan: --check was run on the legacy and wrong-sample records, --check-controls with the records swapped, and a pin-doctored copy of main. All failed as they must."
verification:
  - "Task 1: precondition met (tree clean, load 3.94, HEAD contains 14-01 to 14-03); clone gate [gate] PASS, 410 of 410, total 126 s"
  - "Task 2: swapped ancestry exits 1 and right order exits 0 for 07a9daa/095c68a and 095c68a/4e0d43d; refresh numstat 2 2 on one file; t64_ai_event and t64_ai_write_register pins equal at base and head; 20 of 20 for the plan regex; both mutation controls FAIL on their scratch edits; both mutants KILLED (load 6.54); sweep 2362 shared lines, 0 differences, 370 head-only lines; core/include, test_ai.c and every earlier test file unchanged; audio-interface.md 34 0; plan verify exit 0"
  - "Task 3: swapped ancestry exits 1 and right order exits 0 for 88904a5 against 5793473, 0826a81 and 660360d, and for 3034725/88904a5; expectation files unchanged since 88904a5 (no correction commit); model selftest PASS (20 cases); two from-scratch observer runs byte-equal (and equal to the gate run), judge 58 PASS 0 FAIL in both, controls PASS; ledger 7 2 (two Phase 14 rows plus five appended lines), 12 cut rows and the LTV row byte-equal; 11 of 11 for the plan regex; check-tracked PASS; pii findings=0; 13 oracle files and the first 66 manifest entries unchanged; plan verify exit 0"
  - "Task 4: run 46825600273 (head 0ff27c0, push) gate-linux success (GNU 13.3.0, T64_WERROR ON, 410 of 410, total 246 s) and gate-macos success (410 of 410, total 311 s); test_ai_start_interrupt.c and test_qmix_observer.c compiled and linked on gate-linux with no compiler diagnostic; the qmix and start-interrupt names passed on both hosts, far below TIMEOUT"
  - "Task 4 verify: ORCHESTRATOR-ONLY present, verdict line present, pii-scan --tree findings=0, plan-lint findings=0, preflight --no-replay --phase-dir PASS (no failed stage; linux-compile and ucode-linux-preprocess skipped because nothing changed since 0ff27c0; post-gate-replay skipped by --no-replay; host-load at start 8.51, a warning only)"
---

# Phase 14 Plan 04: Independent review of plans 14-01 to 14-03 (AUD-04, AUD-05) Summary

An independent review in a history-keeping scratch clone of 0ff27c0 found no real defect in plans 14-01 to 14-03:

- The full gate passed.
- Every expectations-first claim holds by ancestry. Each check failed with its two commits swapped before it passed in
  the right order.
- The AUD-05 seal refresh is isolated to two lines, and its two mutation controls are live.
- Both AUD-05 mutants are KILLED.
- The digest sweep shows 0 differences.
- The mixer observer and judge reproduce byte for byte.
- Hosted run 46825600273 on the same head is green on gate-linux and gate-macos.

Claim wording, unchanged: unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1-4 | ca83f2a | docs(14-04): independent review of plans 14-01 to 14-03 (AUD-04, AUD-05) |

Only `14-REVIEW-audio.md` was written in the shared tree, plus this SUMMARY. All other output went under the ignored
`build/14-review/audio`.

## Results (details in 14-REVIEW-audio.md)

- **Gate (clone):** PASS, 410 of 410, 126 s, load 3.94 at the start.
- **AUD-05:** the swapped and right-order pairs give 1/0 for both checks.
  - Refresh 4e0d43d changes `2 2` lines in one file, the submit_dma and activate_queued_descriptor digests.
  - The other two AI pins are unchanged.
  - Controls: `FAIL: core/t64_ai.c :: submit_dma: executable body changed; fetched-path review is required`, and the
    same line for activate_queued_descriptor.
  - Mutants: `aud05-idle-raise-omit KILLED` and `aud05-queued-submit-raise KILLED`.
  - Sweep: `sweep: 2362 shared lines, 0 differences, 370 head-only lines`.
- **Mixer:**
  - Ancestry 1/0 for 3034725 against 88904a5, and for 88904a5 against each of 5793473, 0826a81 and 660360d.
  - No correction commit.
  - The model imports only the standard library.
  - Two coincidences are explained: 339 is 2712 / 8, and 216,919 is the hand-derived buffer period.
  - The records and the judge output are byte-equal over two runs.
  - The ledger diff touches only the two Phase 14 rows and appended lines.
  - Wording, rights, PII and oracle checks are clean.
- **Hosted (run 46825600273, head 0ff27c0):**
  - Both jobs succeeded.
  - The Linux compile lines for both new test files are present, with no diagnostic.
  - `unit.core.qmix.observe` took 2.23 s on macOS and 4.22 s on Linux, against a TIMEOUT of 20.
  - `repo.qmix-qualify` passed on both hosts against the same manifest digests.
  - Every start-interrupt name took at most 0.02 s, against a TIMEOUT of 30.

## Findings

R-1 to R-6, all info except R-2 (low). All are accepted with a recorded reason, and none needs fix plan 14-09.

- **R-1:** the AUD-05 test file first appears in the code commit, by plan design.
- **R-2:** the observed RSP PC 0x248 appears in the Observed summary and the ledger rows, not on a regression-pin line.
- **R-3:** the AUD-05 cases document does not carry the microcode wording.
- **R-4:** the model's selftest reads the expected file and the cases document, for comparison only.
- **R-5:** two number coincidences, both explained.
- **R-6:** the clone was made by hand.

Verdict: `no real defect`.

## For the orchestrator

- Push ca83f2a and the SUMMARY commit. Both are docs-only. The hosted pair for that head is ORCHESTRATOR-ONLY.
- No mutant run was deferred. The TIMEOUT audit is recorded from hosted macOS, and no change is indicated.
- AUD-04 and AUD-05 stay in requirements-partial. REQUIREMENTS, ROADMAP and STATE were not edited. Plan 14-08 closes
  them.
- PENDING items: none from this review. No swapped-order check was left unfinished.

## Traps for later plans

- zsh expands `$VAR:s...` as a substitution modifier, so `git show $B:scripts/...` breaks. Write `"${B}:path"`.
- The judge asserts regression pins from the record's `pins` object, not from top-level fields. A doctored-pin control
  must edit `pins.<key>` (the top-level `completion_tick` is not judged).
- `scripts/p10-mutants.py` and `scripts/digest-sweep.py` resolve ROOT from the script location. Run inside the clone,
  they write only under the clone's `build/`.
- The clone gate needs only `build/fixtures` (which holds the verified microcode source set under `ucode/<pin>`),
  `build/tools/install` and `build/tools/qualified-host-tools.json`. No network fetch was needed.

## Known Stubs

None.

## Self-Check: PASSED

`14-REVIEW-audio.md` exists. ca83f2a is an ancestor of HEAD. The clone logs (gate, Task 2 and 3 ctest, mutation
controls, mutants, sweep, qmix runs, hosted job logs, preflight) exist under `build/14-review/audio`.
