---
phase: 13-corpus-and-queue-transport
plan: 11
subsystem: rsp
tags: [rsp-06, sp-break-resume-v1, break, sp-pc, sp-status, sealed-bodies]
status: complete
requires:
  - phase: 13-corpus-and-queue-transport
    provides: plan 13-08 dormant t64_has_rsp_resume_policy, plan 13-09 the si-v3 family, plan 13-10 state 27
provides:
  - policy sp-break-resume-v1 on the four si-v3 ids (BREAK resumes at the next architectural PC, SP_PC write discards a pending branch, SP_STATUS commands ignore bits 25-31)
  - docs/spec/rsp-break-resume-cases.md with a basis label per row
  - unit.core.rsp.break-resume, sp-pc-discard, status-mask, resume-legacy
  - four refreshed sealed body digests with four mutation controls
affects: [13-12, 13-16, 14, 15]
actuals:
  tokens: 40000
  tasks: 4
  commits: 3
plan_head_before: 824ab70
plan_head_after: 9b48a83b7b1c946829d360da6b07eb2a769972a4
requirements-completed: [RSP-06]
requirements-partial: []
key-files:
  created: [docs/spec/rsp-break-resume-cases.md, core/tests/test_rsp_break_resume.c]
  modified: [core/t64_rsp.c, core/t64_sp.c, core/t64_machine.c, core/CMakeLists.txt, scripts/check-rsp-no-hle.py, scripts/tests/test_rsp_no_hle.py, docs/spec/profile-membership-sites.txt, docs/spec/rsp-profile.md, docs/spec/rsp-instructions.md, docs/spec/rsp-corpus-refusals.tsv, scripts/check-test-inventory.sh, scripts/preflight-regexes.txt]
key-decisions:
  - "The validator t64_rsp_validate_status_command also skips the top-bit refusal under the predicate, because the RSP origin (MTC0) is refused there before write_rsp_status runs."
  - "The host status write path emits no bus trace record (only the guest wrapper does), so the raw-word trace row of the document was amended and tested on the guest origin."
---

# Phase 13 Plan 11: sp-break-resume-v1 Summary

On the si-v3 family BREAK now halts with the PC on the next architectural PC (the delay target for a BREAK in a slot,
otherwise PC+4 wrapping at 0xFFC) with both delay flags clear, a halted SP_PC write also clears both delay flags, and
SP_STATUS command words are masked with 0x01FFFFFF for both origins. Every new line sits behind
`t64_has_rsp_resume_policy`; legacy ids behave as before.

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1 | 90138be | docs(13-11): RSP-06 expectations for sp-break-resume-v1 with basis labels |
| 2-3 (coupled) | f7e4149 | feat(rsp): sp-break-resume-v1 on the v1.3 family (RSP-06) |
| 4 | 9b48a83 | docs(13-11): sp-break-resume-v1 in the RSP profile spec; four ledger rows closed (RSP-06) |

The document commit is an ancestor of the implementation commit. The host crashed mid-plan; work resumed from the
committed expectations plus an uncommitted CMake edit and test file, which were reviewed and kept.

## RED and GREEN

- RED (new ids, before the behavior), first failed assertion of `break-resume`: `si-v3/straight-line: observed pc=0x004
  status=0x00000003 halted=1 delay=0 bubble=0; expected pc=0x008`. The other rows failed the same way (wrap 0xffc, jump
  target 0x030, self-branch 0x014, taken 0x014 and so on). `sp-pc-discard` red: flags stayed set and the run executed the
  stale target (r4 = 9, PC 0x084). `status-mask` red: the host write returned status 16 (unsupported). `resume-legacy` was
  green already (140 checks).
- GREEN: break-resume 220 checks, sp-pc-discard 50, status-mask 56, resume-legacy 140, 0 failures. The case rows run on
  all four new ids; the legacy rows on the functional and si-v2-s32k ids.
- Descriptor text: `rsp-issue-status-dma-sp-break-resume-v1`, 39 bytes (limit 63 plus NUL), in the si-v3 family macro only.
- Broader run: 56 names (`unit.core.(sp-dma|rsp-|digest|state|profile)`, `harness.rsp`, `unit.rsp-diag`, `repo.ucode`)
  all pass, so the old-profile pins (`test_rsp_control.c`, `test_sp_dma.c`, unedited) hold.

## Sealed bodies

`check-rsp-no-hle.py` named four bodies: `t64_rsp_issue_event`, `write_rsp_status`, `t64_rsp_validate_status_command` (one
more than the plan expected) and `t64_sp_write_register`. Each new body was reviewed (small guarded additions, no
forbidden identifier), digests computed with the script's own comment-and-literal stripping and whitespace-stripped
SHA-256, and the four constants hand-edited in the same commit. Four mutation controls were added to
`scripts/tests/test_rsp_no_hle.py` (one added statement inside each body must make the seal fail); `repo.rsp-no-hle`
passes with 79 seeds (75 before). Example seal refusal before the refresh: `core/t64_sp.c :: write_rsp_status:
executable body changed; fetched-path review is required`.

## Verification

- Task 3 regex (9 names: seal, membership sites, mutant anchors, oracle authority, state-field audit, four new): 9 of 9
  pass; `test inventory PASS preset=gate count=384`.
- `repo.docs`, `repo.ucode-refusal-scan`, `unit.core.ucode.probe`: pass; `lint-plans.py --phase-dir`: findings=0;
  `sh scripts/pii-scan.sh --tree`: findings=0.
- Digest sweep with the four ids as head-extra ids: `sweep: 2362 shared lines, 0 differences, 370 head-only lines`
  (run directly; see below).
- Membership list regenerated: four new sites of `t64_has_rsp_resume_policy`.

## Deviations from Plan

1. **[Rule 1] Validator edit.** The MTC0 path is refused in `t64_rsp_validate_status_command` before `write_rsp_status`, so
   the validator also needed the predicate (fourth sealed body).
2. **[Doc amendment]** The "raw word in trace" row of the expectations document claimed a host trace record; the host path
   emits none. The row was amended in the implementation commit (guest origin, raw word in the record) and tested there.
   The rest of the document is unchanged from its first commit.
3. **Cheap-check record.** `sh scripts/preflight.sh --no-replay --base HEAD` stopped at its `head-ci` stage
   (`origin/main` hosted run red, the orchestrator-owned run), so its later stages did not run. The pieces were run
   directly: guards (rsp-no-hle, p10 anchors passed inside that run), digest sweep, plan lint, pii scan, inventory and
   the ctest counts rows (new rows appended to `scripts/preflight-regexes.txt`; the Task 2 regex matches only the four
   new names). The full preflight (including linux-compile after the C commit) is pending.
4. The host crash was recovered; the scratchpad root-pin script was recreated (toplevel and branch check).
5. Test COST/TIMEOUT: COST 0.1 (measured 0.01-0.03 s), TIMEOUT 30.

## RSP-06 claim check

RSP-06 is listed under `requirements-completed`: the BREAK table (straight line, wrap, jump target, self-branch, taken,
not taken, JAL, JR, double BREAK, resume from a taken-branch halt), the SP_PC discard and the status unused bits are all
delivered, each cited (corpus file or n64brew oldid 5376/5539, spot-checked against the fetched revisions) or labelled
software policy; no row claims hardware agreement.

## Pending ORCHESTRATOR-ONLY items

Push of 90138be, f7e4149, 9b48a83 and the SUMMARY commit; the hosted gate pair; the full `scripts/preflight.sh` run once
the hosted head is green (this plan's local run stopped at head-ci). The full `scripts/gate.sh` was not run here under
host load 12-25; `controls.real.raw-capture-interrupted` was not exercised.

## Known Stubs

None.

## Threat Flags

None. No new surface; every change is gated by the existing predicate.

## Self-Check: PASSED
