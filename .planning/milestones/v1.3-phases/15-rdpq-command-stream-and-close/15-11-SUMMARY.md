---
phase: 15-rdpq-command-stream-and-close
plan: 11
subsystem: governance
tags: [core-07, gate-05, provisional-ids, pins, citations, final-head, mutants, projection]
status: complete
requires:
  - phase: 15-rdpq-command-stream-and-close
    provides: every behaviour plan (15-01 to 15-09, 15-13) and CARRY-02 and VER-08 (15-10)
provides:
  - pins checked at the head (none moved) and scripts/perf-baseline.py citations re-pointed to core/CMakeLists.txt:1343 and :1396
  - docs/abi/provisional-profiles.txt with its header and zero rows
  - scripts/check-provisional-profiles.py zero-row rule with the seeded control 'one row in a closed list'
  - docs/spec/api.md section 13 written exception and the section 14 item rewritten as history (880 lines before and after)
  - .planning/phases/15-rdpq-command-stream-and-close/15-FINAL-HEAD.md (final code head 00fd12e, proof command, gate, mutants, projection, ORCHESTRATOR-ONLY steps)
affects: [15-12]
actuals:
  tokens: 5200
  tasks: 4
  commits: 4
plan_head_before: ddeb87fc9776beba5ef685dc666c4aabf4648138
plan_head_after: fe7d6d2633af76329b313c33b6406c7c06aca5c7
final_code_head: 00fd12eabc26a86b1166d5126ff9a836f43cbf53
requirements-completed: [GATE-05]
requirements-partial: []
key-files:
  created: [.planning/phases/15-rdpq-command-stream-and-close/15-FINAL-HEAD.md]
  modified: [scripts/perf-baseline.py, runner/CMakeLists.txt, docs/profile-limits.md, docs/abi/provisional-profiles.txt, scripts/check-provisional-profiles.py, docs/spec/api.md]
key-decisions:
  - "No pin moved. The qtrace pins, the qmix main and variants pins, and the perf-baseline completion ticks and digests equal the live records at ddeb87f. The VER-07 cut ticks are computed and printed by the test at run time. state-microcode-cases.md holds no numeric tick, so it had nothing to re-record."
  - "The closed-list control uses a registry with one descriptor 14 id. On the old checker, a list naming that id satisfies 'every descriptor 14 id is listed', so the control is decided by the zero-row rule alone. A control on the two-id registry would also have passed on the old checker, because the second id is unlisted."
  - "The final code head is the closing commit 00fd12e. The companion commit 30eca94 lands before it, so the closing commit lists exactly the three planned files."
  - "GATE-05 projection: read from the latest completed push run, 46953853146 (ddeb87f, warm, cache hit): 506 + 190 = 696 s against 750 s (trigger 720 s). Phase 15 hosted seconds: 19.62 on macOS and 13.07 on Linux, against 60. No trim plan."
  - "The core build id is unchanged at the final head (t64-build-v1-96ec99e7...addcf, as in docs/claims/v13.md)."
deviations:
  - "[Rule 2 - stale companion text] Two files outside the plan's list now contradicted the new rule. The registration comment in runner/CMakeLists.txt still said every descriptor 14 id is listed (comment-only edit, line count unchanged). docs/profile-limits.md said the four ids are provisional and their digests may change (rewritten in the past tense, line count unchanged). They are in their own commit, 30eca94, before the closing commit. That commit is before the final head, so no non-planning file changes after the final head."
  - "[Selftest expectations] Besides adding the new control and flipping 'empty list, descriptor 14 ids registered', two cases that expected a row to pass now expect failure under the zero-row rule: 'all descriptor 14 ids listed' and the descriptor 13 row. Both were renamed '(a closed list has no rows)'. Rule 1 (each row is registered and appears once) still applies."
  - "[Deferred mutants] Plans 15-01, 15-02, 15-06 and 15-07 deferred no mutant (each recorded its rows KILLED). As the plan asks, every Phase 15 row (11, including the two 15-13 raster rows) was run again at the final head. All 11 were KILLED. With explicit ids the driver skips its two controls, so they ran in a second call: control-equivalent-depth-cap SURVIVED and control-no-compile INVALID, both as expected."
  - "[Preflight default base] The Task 4 verify runs preflight with the default base (ddeb87f). The linux-compile stage fails, as F-143 predicts, on a unit this plan did not touch: runner/tests/test_state_runner.c:2531, a -Wformat-truncation error under the aarch64 container cc. The trigger is the comment-only runner/CMakeLists.txt change. The later stages ran with --base HEAD and passed: ucode-linux-preprocess skipped (no change), labels ok, cheap ok, post-gate-replay skipped (--no-replay). Hosted x86_64 is the authority for the Linux compile."
  - "[No LOG row] No LOG.md row was written. A docs/ci-reviews/LOG.md edit after the final head is outside .planning/ and would fail the Task 3 and Task 4 verify. F-147 is still free for the orchestrator or plan 15-12."
  - "[Trailer] Commits end with 'Co-Authored-By: Claude Opus 5.5', the model that ran this plan, as in plan 15-10. The executor brief asks for 'Claude Sonnet 5.5'."
verification:
  - "Task 1: 18 of 18 pin-bearing tests passed (qtrace, qmix, variants and v27-microcode). PIN lines match the recorded pins, with no DRIFT line. perf-baseline --runs 1: first attempt exit 3 (load 8.93), second attempt printed numbers (qtrace 0.123 s, tick 710481; qmix 0.190 s, tick 1436658). --self-check PASS. Stale-citation check: 'stale citations: []' (RED at HEAD: core/CMakeLists.txt:1262 and :1290)."
  - "Task 2 RED (expectations written first, judge unchanged): 'selftest: empty list, descriptor 14 ids registered: WRONG', 'selftest: one row in a closed list: WRONG', and the two renamed cases WRONG, ending in 'selftest: FAIL' (exit 1). GREEN: 'selftest: PASS'. The repository check on the unchanged four-row list printed 'provisional-profiles: FAIL: the list has 4 rows; ...'. After the edit it prints 'provisional-profiles: PASS (29 registered ids, 4 descriptor 14 ids registered, zero rows)'. Non-comment rows: 0. Sweep: 'sweep: 2362 shared lines, 0 differences, 370 head-only lines'. The preflight sweep step without extra ids: 'digest-sweep ok (2362 shared lines)'. The closing commit lists exactly the three files. api.md is 880 lines before and after, and neither present-tense phrase remains."
  - "Task 3: caffeinate -s -i sh scripts/gate.sh at load 6.88: '[gate] PASS', '[gate] total 155s', '100% tests passed out of 452'. Mutants: 11 of 11 KILLED (31 s, load 7.23), controls as expected. The Task 3 verify exits 0."
  - "Task 4: preflight --base HEAD '[preflight] PASS' (total 88 s). Default-base preflight: linux-compile FAILED (F-143, see deviations), every earlier stage ok, including 'digest-sweep ok (2362 shared lines)'. 'plan-lint: findings=0'. 'ucode: no tracked file has a corpus or segment digest'. 'test inventory PASS preset=gate count=452'. gov.claims.repo, repo.claim-wording and repo.ucode-refusal-scan all pass. git log <final head>..HEAD -- . ':!.planning' prints nothing."
---

# Phase 15 Plan 11: Provisional-id close and final code head Summary

The four v1.3 si-v3 ids are now registered. docs/abi/provisional-profiles.txt has zero rows, and
repo.provisional-profiles enforces that with a seeded one-row control. The api.md exception is history text, and
no digest moved. No pin moved at the head. The two stale --budget citations are re-pointed. The final code head is
00fd12e. At that head the local gate passes (452 of 452), the 11 Phase 15 mutants are KILLED, and the GATE-05
projection is 696 s against the 720 s trigger.

## Pins and citations (Task 1)

| pin | recorded | live at ddeb87f | moved |
|-----|----------|-----------------|-------|
| qtrace completion tick, stalls, refetch, DMEM words, SIG_MORE, digest | 710481, 8/6, 14, 35655760/35651612, 0, 403e2368... | same | no |
| qmix completion tick, AI ticks, in-flight counts, first co-occurrence, SP DMA, stalls, digest | 1436658, 568763..1219520, 3078/646442/216969/500, 573077, 85, 339/61/0, d97138e0... | same | no |
| qmix variants (same keys) | 1436589, 568693..1219450, 2284/646869/216970/480, 572580, 58, 339/48/0, 2d6b87b8... | same | no |
| perf-baseline completion ticks and digests | 710481 / 1436658 and the two digests | same (pins-gated run printed numbers) | no |

Citations re-pointed (comment-only, commit 7f7f7a4):
- `budget` of qtrace: core/CMakeLists.txt:1262 to :1343 (unit.core.qtrace.observe --budget 100000000)
- `budget` of qmix: core/CMakeLists.txt:1290 to :1396 (unit.core.qmix.observe --budget 100000000)
- The document citations (rsp-queue-tracer.md:190 and :195, audio-mixer-run.md:102 and :108) were already current.

## Commits

| task | commit | message |
|------|--------|---------|
| 1 | 7f7f7a4 | chore(15-11): re-record pins and citations at the close |
| 2 | 30eca94 | docs(15-11): companion text of the provisional-id close |
| 2 | 00fd12e | chore(15-11): register the v1.3 ids at the Phase 15 close (CORE-07) (final code head) |
| 3 | fe7d6d2 | docs(15-11): record the final code head, gate, mutants and GATE-05 projection |

## GATE-05 numbers

- projection = 506 + 190 = 696 s against 750 s (trigger 720 s). Run 46953853146 (push of ddeb87f, warm):
  gate-macos 506 s (Gate step 430 s, ctest 316 s); gate-linux 263 s (Gate step 215 s); 452 of 452 on both.
- Phase 15 hosted seconds over the 34 phase15 names: 19.62 s on macOS and 13.07 s on Linux, against 60 s.
- Planned-path inventory total: 452. VID-10 was not cut, and fix plan 15-13 added three names.
- The margin to the trigger is 24 s. Earlier warm samples on Phase 15 heads ranged from 442 to 591 s, so the cold
  run decides.

## For the orchestrator and plan 15-12

- ORCHESTRATOR-ONLY: push (the final head plus the planning commits), wait for the warm push run to be green on
  both jobs, `gh cache delete` the binutils-macOS-ARM64 entry, `gh workflow run ci.yml --ref main`, and confirm the
  cold log line "Cache not found for input keys: binutils-macOS-ARM64-" and a later cache save. These steps are
  listed in order in 15-FINAL-HEAD.md.
- The next free LOG F-id is F-147. This plan wrote no LOG row.
- 15-12 review items:
  - The companion commit 30eca94 edited docs/profile-limits.md and a runner/CMakeLists.txt comment.
  - Many dated case specifications still call the four ids "provisional" in their scope lines:
    audio-interface.md, audio-start-interrupt-cases.md, dpc-pending-cases.md, rdp-family-image-cases.md,
    rdp-family-triangle-cases.md, rdp.md sections at 575, 609 and 637, rdpq-run.md, audio-mixer-run.md,
    rsp-break-resume-cases.md, rsp-dma-beat-cases.md, rsp-family-accumulator-cases.md, and others. They were
    written while the ids were provisional and are left as dated text. The regression-pin lines likewise still read
    "recorded on a provisional id", which is true of when they were recorded.
  - The api.md section 16 table row still names "the descriptor 14 family and its provisional list"; it describes
    the check, which still exists.

## Self-Check: PASSED

- FOUND: .planning/phases/15-rdpq-command-stream-and-close/15-FINAL-HEAD.md, docs/abi/provisional-profiles.txt,
  scripts/check-provisional-profiles.py
- FOUND commits: 7f7f7a4, 30eca94, 00fd12e, fe7d6d2 (all ancestors of HEAD)
