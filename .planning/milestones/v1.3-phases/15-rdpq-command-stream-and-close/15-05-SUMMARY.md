---
phase: 15-rdpq-command-stream-and-close
plan: 05
subsystem: review
tags: [review, vid-08, vid-09, expectations-first, seals, mutants, digest-sweep, gate-05, hosted-evidence]
status: complete
requires:
  - phase: 15-rdpq-command-stream-and-close
    provides: plans 15-01 to 15-04 (DPC latch rules, detached colour image and NoOp, rdpq checker, expectations, guest, observer, judge, ledger)
provides:
  - .planning/phases/15-rdpq-command-stream-and-close/15-REVIEW-dpc-rdpq.md (independent review, findings R-1 to R-9, verdict, ORCHESTRATOR-ONLY items)
  - the first GATE-05 projection: 451 + 190 = 641 s against 750 s (trigger 720 s not met)
  - the disposition of the 15-01 R8a narrowing (accepted interpretation, no correction commit)
affects: [15-06, 15-11, 15-12, 15-13]
actuals:
  tokens: 7200
  tasks: 4
  commits: 1
plan_head_before: a0a63fbae5f6ae4603fd8e3019b121b19f7021e6
plan_head_after: aea58206c05d924a5f9cd46c1f293c264563c586
requirements-completed: [VID-08, VID-09]
requirements-partial: []
key-files:
  created: [.planning/phases/15-rdpq-command-stream-and-close/15-REVIEW-dpc-rdpq.md]
  modified: []
key-decisions:
  - "The R8a narrowing (an END of 0 on fresh family state accepted as a zero-byte no-op) is an acceptable interpretation, recorded as R-1, not a defect and not a correction commit. A scratch probe showed the write changes no register, member or digest and queues no event, R8a's value and every word-fetching END stay refused, both earlier ids accept the same write, and a leading END 0 leaves the digest equal at ticks 1000 and 1030. A scratch revert reds repo.ucode-refusal-scan and repo.qrdpq-check (first RSP refusal at the kernel 0x1a4 END row) but no unit.core.dpc case."
  - "GATE-05 projection on run 46891010291: gate-macos 451 s + 190 = 641 s, below the 720 s trigger; the Phase 15 names sum to 13.50 hosted macOS seconds of 60. No trim plan."
deviations:
  - "Commit trailer names Claude Opus 5.5, not the Sonnet of the executor brief, because Opus executed the plan (as in 15-01 to 15-04)."
  - "The plan's literal TIMEOUT-audit rule ('a name under 2.5 times its native seconds is a finding') was applied as written: eight sub-second names are recorded as info finding R-5 and accepted. The observer's ratio of 4.6 is R-4."
verification:
  - "Clone gate at a0a63fb (load 5.53): [gate] PASS, 437/437, total 158 s"
  - "Ancestry, swapped first: every pair exit 1 swapped and exit 0 right order (VID-08, VID-09 image, both refresh and controls pairs, checker to expectations, expectations to guest, builder and observer)"
  - "Refresh numstat 9/9 and 2/2 on one file; 14 of 24 t64_rdp.c digests equal the base; 11 hand mutation controls each FAIL naming their body"
  - "Five mutants KILLED at load 6.84; digest sweep 2362 shared lines, 0 differences, 370 head-only lines"
  - "rdpq: checker selftest 39 and anchors 34 PASS; three records and judge outputs byte-equal over two runs; 74 PASS 0 FAIL; controls PASS; hand controls live; ledger numstat 12/7 with the 12 cut and 30 VID-10 rows byte-equal"
  - "Hosted run 46891010291 read from the job logs: gate-macos 451 s, gate-linux 302 s, 437/437 on both; four new C files compiled on gate-linux with no warning"
  - "Shared tree: pii-scan --tree findings=0; plan-lint findings=0; preflight --no-replay --phase-dir PASS (84 s; linux-compile and ucode-linux-preprocess skipped, no C or ucode change since base a0a63fb; post-gate-replay skipped by --no-replay)"
---

# Phase 15 Plan 05: independent review of plans 15-01 to 15-04 and the first GATE-05 projection Summary

The review ran in a history-keeping scratch clone of head a0a63fb and re-derived the results of plans 15-01 to 15-04
without relying on their SUMMARYs. The verdict is **no real defect**:
- **Clone gate:** PASS, 437 of 437.
- **Expectations first:** every expectations commit precedes the code, guest, builder and observer it allows, and
  each ancestry check was run in swapped order first so the check is live.
- **Seals:** both seal refreshes are isolated, and the eleven mutation controls are live.
- **Mutants and sweep:** all five VID mutants are KILLED, and the digest sweep shows 0 differences.
- **rdpq run:** it reproduces byte for byte, and its controls and pin drift are live.
- **Ledger, wording and rights:** the ledger changes are limited to the seven named rows and appended lines, and the
  wording, rights and PII checks are clean.

The 15-01 R8a narrowing is an acceptable, recorded interpretation (R-1). The first GATE-05 projection is 641 s against
750 s.

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1 to 4 | aea5820 | docs(15-05): independent review of plans 15-01 to 15-04 and the first GATE-05 projection |

## The R8a review item

| Question | Answer |
|----------|--------|
| Defect? | No. END 0 on fresh state changes no register, member or digest, and queues no event. The R8a value `0x00100000` and END `0x8` are still refused afterwards. |
| Consistent with the existing rules? | Yes. Both earlier ids accept the same write under the Phase 4 rule (END equal to CURRENT). The cited incremental rule from a last end of 0 gives the zero-byte transfer of row R6. |
| Documented? | Yes. The appended `rdp.md` family section states the narrowed refusal, and `rdpq-run.md` lists it under software policy. The cases document does not list the value 0. |
| Pinned? | Indirectly. A scratch revert reds `repo.ucode-refusal-scan` and `repo.qrdpq-check`, but no `unit.core.dpc.*` case. |
| Correction commit? | No. It would be an expectation edit after the code, for a value the document does not list, and it would add no control. Plan 15-12 may cite R-1. |

## Findings (full table in the review record)

| id | severity | summary |
|----|----------|---------|
| R-1 | info | R8a narrowing accepted as an interpretation |
| R-2 | info | test files first appear in the code commits (RED kept uncommitted), as Phase 14 R-1 |
| R-3 | low | run observations outside pin lines in `rdpq-run.md` (37 commands, 45 descriptors, 32 JR targets, PC 0x248); 15-12 may label them |
| R-4 | info | observer hosted/native ratio 4.6, above the 3.5 multiplier; 3.69 s against TIMEOUT 20 |
| R-5 | info | eight sub-second names under 2.5 times native |
| R-6 | info | `rdp-family-image-cases.md` carries no claim wording (records no run) |
| R-7 | low | warm gate-macos spread 442 to 591 s on Phase 15 heads; re-project at every push |
| R-8 | info | 30 VID-10 ledger rows (28 instruction rows plus 2 RESEARCH rows), all unchanged |
| R-9 | info | clone made by hand (the `--clone` mode needs a patch) |

## GATE-05

- Run 46891010291 (head a0a63fb, warm, Binutils cache hit): gate-macos 451 s (Gate 392 s, ctest 295 s), gate-linux 302 s
  (Gate 246 s, ctest 177 s).
- `- projection = 451 + 190 = 641 s against 750 s (trigger 720 s)`. No trim plan is required.
- The 19 Phase 15 names sum to 13.50 s on hosted macOS and 10.25 s on Linux, against the 60 s ceiling.

## Deviations from Plan

1. **[Brief conflict] Commit trailer.** It names Opus rather than Sonnet, as in 15-01 to 15-04.
2. **[Interpretation] TIMEOUT-audit rule.** The rule was applied literally and the results recorded as info findings R-4
   and R-5. No limit or COST was touched.

No production, test, script or expectation file was edited. No defect was fixed. Nothing was pushed or dispatched.

## Known Stubs

None.

## Orchestrator items

1. Push aea5820 and this SUMMARY commit. Their hosted pair is docs-only. One rerun is allowed, and a second failure gets
   a numbered fix plan.
2. Append the `ci-review.sh 46891010291 --append` Runs row and a finding row to `docs/ci-reviews/LOG.md` (projection 641
   s).
3. Mutants deferred: none. Trim plan: none. Re-project at every later push.
4. Plan 15-12 may cite R-1 and label the R-3 observation lines.

## Traps for later plans

- **zsh modifiers.** In zsh, `$B:path` applies a modifier. Write `"${B}:path"` for `git show`. An unquoted `$files`
  does not word-split, so use `$(echo $files)`.
- **Ancestry helpers.** `echo "... $(cmd) exit $?"` reports the exit status of the command substitution, not of the
  check. Capture `rc=$?` first.
- **Driver controls.** `p10-mutants.py --run <ids>` runs only the named rows. The driver's equivalent and INVALID
  controls run only when they are selected.
- **R8a narrowing coverage.** No `unit.core.dpc.*` case pins it; `repo.ucode-refusal-scan` and `repo.qrdpq-check` do.
  A later DPC edit that refuses END equal to CURRENT on fresh state shows up only through those two names.

## Self-Check: PASSED

- FOUND: .planning/phases/15-rdpq-command-stream-and-close/15-REVIEW-dpc-rdpq.md
- FOUND (ancestor of HEAD): aea5820
