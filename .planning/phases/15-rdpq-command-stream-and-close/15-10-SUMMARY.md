---
phase: 15-rdpq-command-stream-and-close
plan: 10
subsystem: governance
tags: [carry-02, ver-08, cost, hr-01, hr-02, security-records, claims, claim-wording]
status: complete
requires:
  - phase: 15-rdpq-command-stream-and-close
    provides: the VID-08, VID-09 and VID-10 names and run records of plans 15-01 to 15-09 and 15-13
provides:
  - docs/evidence/phase15-carry.md (stale rows closed by line or commit, COST rows, HR rows, security record counts)
  - COST on runner.cpu-diagnostic, unit.core.state.import-v26-hostile and runner.state-export
  - HR-01 comment fix in host/pump/t64h_pump.h and HR-02 set check plus seeded control in scripts/check-host-title.py
  - 11-SECURITY.md and 12-SECURITY.md in the archived v1.2 phase directories
  - docs/claims/v13.md (three unit-tested blocks, limits, the one-line wording)
  - scripts/check-claim-wording.py and its registration repo.claim-wording
affects: [15-11, 15-12]
actuals:
  tokens: 19058
  tasks: 4
  commits: 4
plan_head_before: 7ab5d5567e8bd3735c1aa37993e1beb711adbfb6
plan_head_after: c21bc5085526492bb7bf704d4dce3d7ea6d41d7a
requirements-completed: []
requirements-partial: [CARRY-02, VER-08]
key-files:
  created: [docs/evidence/phase15-carry.md, docs/claims/v13.md, scripts/check-claim-wording.py, .planning/milestones/v1.2-phases/11-installed-consumer-and-freeze-candidate/11-SECURITY.md, .planning/milestones/v1.2-phases/12-minimal-host-playable-homebrew-and-final-bind/12-SECURITY.md]
  modified: [runner/CMakeLists.txt, core/CMakeLists.txt, host/pump/t64h_pump.h, scripts/check-host-title.py, docs/spec/rsp-corpus-refusals.tsv, scripts/check-test-inventory.sh, scripts/preflight-regexes.txt]
key-decisions:
  - "COST values come from the second measurement attempt (load 6.2 to 7.8): 12.42, 6.97 and 6.53 s. The first attempt waited the full 30 minutes, ran at load 10.3 to 13.6, and is recorded but not used. Hosted to native: 3.82, 4.20 and 3.43."
  - "HR-01 and HR-02 are edited, not disposed. In a scratch clone the Phase 12 qualifier, the host policy names, the eight host.pump names, the host guards, repo.p12-mutant-anchors and check-host.sh build/run all passed with the edits (16 of 16). No gate test compares a bound hash with either file."
  - "Security records: bounded, table-driven closure. Phase 11: 70 ids, 9 classes, 42 spot-verified, all 30 high verified, 28 DEFERRED. Phase 12: 59 ids, 8 classes, 24 spot-verified, all 18 high verified, 35 DEFERRED. No critical id. 0 open. Verdict secured for both. The 63 DEFERRED ids are carried as deferred verification, never as verified."
  - "Claims: three unit-tested blocks on ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k, build 0.0.0+t64-build-v1-96ec99e7...addcf, measured at 9f0af86. The build id is unchanged at c21bc50."
  - "The VID-10 oracle is authored-independent-triangle-model, because the tier sentence of triangle-run.md reads agreement."
  - "The wording checker judges 'libdragon software' per sentence, with wrapped prose lines joined, and accepts the negation words never, not, no, nothing, none and nor. Inside a t64-claim block each line is judged alone, and the not_claimed line counts as a negated list."
deviations:
  - "[Rule 1 - checker scope] The plan names only never, not and no as negation words, checked per line. Six run records say 'Nothing is claimed about libdragon software', and rsp-queue-tracer.md:175-176 wraps that sentence over two lines. A line-only check with three words would fail six correct records. The checker therefore joins a paragraph's wrapped lines, splits sentences, adds nothing, none and nor, and treats a claim block's not_claimed line as negated. Selftest cases were added for the wrapped negation, the not_claimed line and an affirmative block line. The plan's behaviour list still holds: the missing, wrapped-wording, 'libdragon runs' and affirmative cases fail, and the negated case passes."
  - "[Hostile ratio sentence] The plan expected a ratio of about 15 and the sentence 'well above'. Measured idle, the ratio is 4.20. The record says 'hosted to native ratio 4.20, above the 2.5 to 3.5 rule; recorded; no timeout changed'. It also explains that the 15 came from a CTestCostData weighted average, not a native measurement."
  - "[Registration site] repo.claim-wording is appended at the end of runner/CMakeLists.txt, so no registration line cited by the security records moves. The Task 1 COST comments moved later runner lines by 4 and 8, and the records cite the post-Task-1 lines at audited source 84bebfc."
  - "[Counted names] VID-09 counts 8 names: the five family unit names, which cover the detached image, NoOp and SyncFull rows, plus observe, check and controls. The plan text names only observe, check and controls. Checker selftest and qualify are listed as supporting."
  - "[Trailer] Commits end with 'Co-Authored-By: Claude Opus 5.5', the model that ran this plan, per the session attribution instruction. The executor brief asks for 'Claude Sonnet 5.5'."
  - "[Task 1 verify 2 is one-shot] The verify diffs the last commit touching phase15-carry.md against HEAD. Later commits of this plan touch that file, and Task 4 adds a literal TIMEOUT for the new name, so a re-run at c21bc50 fails by construction. It passed at a423ad8, and git diff a423ad8^ a423ad8 over the two CMake files shows 0 TIMEOUT lines."
verification:
  - "Task 1 RED: no COST property on the three names (build/15-10/cost-red.txt). Verify 1: three positive COST values, total 451 = count-before 451. Verify 2 at a423ad8: no TIMEOUT line added or removed."
  - "Task 2: HR-02 RED on the unchanged comparator, shared tree and clone: 'selftest: seed long script lost not reported by title.long.input.json: missing: []' (exit 2). GREEN: 'check-host-title: selftest ok (seeded failures reported by key)'. Scratch clone: 16 of 16 (harness.phase12-qualification 12.22 s). check-host.sh build and run title-two-speeds exit 0 with both script lines. Shared tree verify: 12 of 12. Host guards and p12 anchors: 6 of 6. The carry record has 2 HR rows. git diff 7ab5d55 -- scripts/qualify-phase12.py is empty."
  - "Task 3: one verdict line per record, threat rows present, threats_open 0, sampling-rule line present, 'ids missing from records: []' (was 129), pii findings 0. Every cited CTest name plus the unit.core.api., host.pump. and installed.consumer.ops- families: 75 of 75 passed (28.91 s). Mechanical citation check: 84 name-to-registration pairs and every file:line in range."
  - "Task 4 RED: the empty checker fails the four negative cases and the empty real list (exit 1). GREEN: 'claim-wording: selftest ok (10 cases)'; 'claim-wording: ok (11 records)'. repo.claim-wording, gov.claims.repo and repo.ucode-refusal-scan pass (5 of 5 with setups). check-claims on v13.md: blocks=3 errors=0. Wording count 2; no reserved word. All 33 phase15-labelled names passed at 9f0af86 (29 counted, 4 supporting)."
  - "Preflight --no-replay --base HEAD --phase-dir: PASS (94 s; digest sweep 2362 shared lines, 0 differences; labels phase13 43, phase14 21, phase15 34; timeout audit 305 checked, 0 low). The plan's default-base preflight fails linux-compile, the accepted F-143: a format-truncation error in runner/tests/test_state_runner.c:2531 under the aarch64 container. It was triggered by the core/CMakeLists.txt change, and none of the plan's files is a C unit there. The stages it stopped (ucode-linux-preprocess, labels, cheap, post-gate-replay) ran green in the base-HEAD run. Plan lint findings=0; inventory PASS count=452; total 452 = 451 + 1."
---

# Phase 15 Plan 10: CARRY-02 and VER-08 Summary

This plan closed the open CARRY-02 items with re-verification, measurement and edits, and published the v1.3 claims with a gate check of their wording. The four stale-text rows were already closed and are recorded by line or commit, with no edit. The three names without COST now carry idle-host native seconds; no limit changed and no name was added. A scratch-clone pre-check showed HR-01 and HR-02 break no closed qualifier, so both were edited. HR-02 also has a seeded control. The Phase 11 and 12 security records are filed with a verdict of secured; their 63 DEFERRED ids are carried as deferred. `docs/claims/v13.md` and `repo.claim-wording` complete VER-08's text and gate check.

## Commits

| Task | Commit | What |
|------|--------|------|
| 1 | a423ad8 | COST for runner.cpu-diagnostic (12.42), unit.core.state.import-v26-hostile (6.97), runner.state-export (6.53); carry record with stale rows and COST rows |
| 2 | 84bebfc | HR-01 pump header comment; HR-02 set check and seeded control; HR rows of the carry record |
| 3 | 9f0af86 | 11-SECURITY.md and 12-SECURITY.md; security counts and deferred classes in the carry record |
| 4 | c21bc50 | docs/claims/v13.md, scripts/check-claim-wording.py, repo.claim-wording registration, inventory and count row, VER-08 ledger row |

## Claim block statements (docs/claims/v13.md)

Each block renders exactly as the template requires. Shared prefix: "Tendies64 0.0.0+t64-build-v1-96ec99e7651936b621b3c12272260b1fc80932d6692d25411e04ed14bf5addcf on profile ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k: unit-tested for".

- VID-08: "... phase15-dpc-family @ sha256:7dbe9810...67fc (9/9; ...). Oracle: hand-derived-dpc-rows dpc-pending-cases-sha256:03509225...67e7d."
- VID-09: "... phase15-rdpq-stream @ sha256:7dbe9810...67fc (8/8; ...). Oracle: authored-literal-stream-and-hand-derived-pixels qrdpq-expected-sha256:33a81293...c007."
- VID-10: "... phase15-rsp-triangle @ sha256:7dbe9810...67fc (12/12; ...). Oracle: authored-independent-triangle-model qtri-expected-sha256:35ba10d0...d96a."

Every block's not_claimed list: libdragon software, any game or title, accuracy against hardware, hardware behaviour, compatibility with any console or emulator, real-time behaviour, rendering or audio quality, any libdragon CPU-side code, independence of recorded pins, other profiles, builds and fixture sets, unexercised behaviour and commercial software.

Section headings: "VID-08: DPC pending START, incremental END and busy status on the family profile", "VID-09: the unmodified rdpq overlay, its detached images, NoOp and the passthrough stream", "VID-10: one RSP-assembled flat triangle against the independent model", "Limits". The limits section has 17 bullets: every limit of decision 6 plus the VER-08 ledger limit. VID-10 was not cut.

## Wording check record list

`docs/spec/rsp-queue-tracer.md`, `docs/spec/state-microcode-cases.md`, `docs/spec/audio-mixer-run.md`, `docs/spec/audio-mixer-variants.md`, `docs/spec/audio-interface.md`, `docs/evidence/phase14-perf.md`, `docs/spec/rdpq-run.md`, `docs/spec/rdpq-stream-cases.md`, `docs/spec/triangle-reference.md`, `docs/spec/triangle-run.md`, `docs/claims/v13.md`.

## Security records

| Phase | Ids | Classes | Spot-verified | High (individually verified) | Critical | DEFERRED | Open | Batched | Verdict |
|-------|-----|---------|---------------|------------------------------|----------|----------|------|---------|---------|
| 11 | 70 | 9 | 42 | 30 of 30 | 0 | 28 | 0 | none | secured |
| 12 | 59 | 8 | 24 | 18 of 18 | 0 | 35 | 0 | none | secured |

No DEFERRED row is described as verified. Open threats: none. Batched escalations: none.

## Hosted seconds of the new name

repo.claim-wording: 0.04 s native, so about 0.1 to 0.2 s hosted. That is within the plan's 1 s allowance.

## For the orchestrator and later plans

- Push, then read COST and repo.claim-wording on the hosted pair (15-12).
- 15-12: the CARRY-02 line can use the sentence at the end of the security section of docs/evidence/phase15-carry.md (63 DEFERRED ids).
- 15-12: the claims were measured at 9f0af86. Record whether the final head differs only in non-code files. c21bc50 adds a CMake registration and leaves the core build id unchanged.
- 15-11: core/CMakeLists.txt grew 5 lines after the import-v26 registrations (about line 1786). runner/CMakeLists.txt grew 4 lines after cpu-diagnostic (about line 511), 4 after state-export (about line 891), and 12 at the end. Re-point any perf-baseline.py citation.
- The Task 1 verify 2 command is one-shot (see deviations).
- The scratch clone build/15-10/hr-check/src stays under the ignored build tree for review.

## Self-Check: PASSED
