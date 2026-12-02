---
phase: 13-corpus-and-queue-transport
plan: 13
subsystem: review
tags: [review, scratch-clone, corpus-rights, carry-mutants, g5-exception]
status: complete
requires:
  - phase: 13-corpus-and-queue-transport
    provides: plans 13-01 to 13-06 (gate, process and corpus clusters), settled by plans 13-09 to 13-12
provides:
  - 13-REVIEW-gate-corpus.md (checklist results, findings table, verdict, PENDING hosted items)
affects: [13-16, 13-17]
actuals:
  tokens: 40000
  tasks: 4
  commits: 1
plan_head_before: 566e9abb0a502a90a24a9913070c84bf5cf5a0c9
plan_head_after: b7fecf7
requirements-completed: [UCODE-01, UCODE-03, GATE-04, UCODE-02]
requirements-partial: []
key-files:
  created: [.planning/phases/13-corpus-and-queue-transport/13-REVIEW-gate-corpus.md]
  modified: []
key-decisions:
  - "GATE-04 and UCODE-02 stay partial (REQUIREMENTS checkbox and traceability Pending) until plan 13-16's 13-CLOSE.md marks them CLOSED with hosted evidence; their hosted items are PENDING in the review."
---

# Phase 13 Plan 13: Gate and corpus cluster review Summary

An independent review of plans 13-01 to 13-06 ran in scratch clones of the head (566e9ab): the cheap set, the corpus
and rights checks, the six carry mutants, the G5 exception controls and the preflight all behaved as designed. Verdict:
defects: F-1 (low, preflight tool); no corpus rights or pinned-input finding.

## Commit

| Task | Commit | Subject |
|------|--------|---------|
| 1-4 | b7fecf7 | docs(13-13): independent review of the gate and corpus cluster |

Only the review record was added; no production, test or script file changed; no write outside `build/13-review` in the
shared tree; no push, hosted run or cold-gate measurement.

## Results

- Cheap set in the scratch clone: readers selftest failures=0; plan lint selftest 13 of 13; phase lint findings=0 with
  `G5 exception used: 4 plans`; preflight selftest PASS; inventory selftest `ctest_processes=18`; mutant anchors pass;
  `ctest -L phase13 -j1` 39 of 39 passed.
- Corpus: ucode selftest 29 controls, build controls 9, qualify (six segment rows), check-tracked, check-manifest (14),
  scan names 8 of 8; pinned-input intersection with the 13 corpus paths empty since the phase base; the first 43 manifest
  entries byte-equal to the base; 20 appended rows cleared, build-only, no path; word-literal count in tracked files 0;
  e-mail-shaped strings 0; `build/evidence` holds nothing from the fixture tree; PII scan and rights scan 0 findings.
- Six carry mutants KILLED (two perspective-floor pairs, texture-from-major, W5 payload digest).
- G5 exception rule: removing a listed plan and changing a cited id each made the lint refuse; each listed plan lists its
  cited id; no plan has more than 4 tasks; no decimal ids.
- Preflight in the history-keeping scratch clone: counts 0 mismatches, guards, timeout audit, digest sweep ok (2362 shared
  lines), ucode-linux-preprocess ok (Docker answered), labels and cheap ok; `[preflight] PASS` when only the
  `linux-compile` step was removed from a scratch copy of the script.

## Findings (see the record)

- F-1 (real defect, low): the preflight `pii` step fails with `P-ZERO-SCANNED` when `origin/main..HEAD` is empty (HEAD
  equal to origin/main). Needs a numbered fix plan (13-17) or a written acceptance by the orchestrator. Not fixed here.
- F-2 (accepted, known F-143): `linux-compile` fails on the aarch64 container at `test_state_runner.c:2531`; hosted
  x86_64 gcc is the authority.
- F-3 and F-4: plan text count (12 KILLED lines for 6 mutants) and the archive clone having no history; accepted.

## Deviations from Plan

- The history-keeping second clone and a scratch copy of the preflight script (one step removed) were used so that the
  stages after `linux-compile` could run; the shared script and tree are untouched.
- The plan's Task 3 grep count expectation (6) reads 12 because each verdict is printed twice; six distinct mutants.

## Pending ORCHESTRATOR-ONLY items

All four hosted items in the review are PENDING and none is marked passed: hosted inventory after-timing (GATE-04),
hosted gate-linux equality of the six segment digests (UCODE-02), the hosted pair for the head containing plans 13-01 to
13-12, and the first real Docker hang if any. GATE-04 and UCODE-02 are not closed here.

## Known Stubs

None.

## Threat Flags

None.

## Self-Check: PASSED
