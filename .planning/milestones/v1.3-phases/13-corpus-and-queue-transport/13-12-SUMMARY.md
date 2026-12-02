---
phase: 13-corpus-and-queue-transport
plan: 12
subsystem: rsp
tags: [rsp-07, sp-dma-beat-priority-v1, dma-arbitration, sealed-bodies, exclusion]
status: complete
requires:
  - phase: 13-corpus-and-queue-transport
    provides: plan 13-08 dormant t64_has_rsp_dma_beat_policy, plan 13-09 the si-v3 family, plan 13-11 sp-break-resume-v1
provides:
  - policy sp-dma-beat-priority-v1 on the four si-v3 ids (descriptor text sp_model_version)
  - docs/spec/rsp-dma-beat-cases.md (rules, exclusion, hand-derived cases A to G)
  - unit.core.rsp.dma-beat.{skip-count,dmem-out-store,active-pc,delay-slot,bound,full-queue,rsp-issued,legacy-unchanged}
  - the active-PC exclusion written into REQUIREMENTS RSP-07 and VER-08, ROADMAP criterion 4 and docs/profile-limits.md
  - two refreshed sealed body digests with two mutation controls
affects: [13-13, 13-14, 13-15, 14, 15]
actuals:
  tokens: 60000
  tasks: 4
  commits: 2
plan_head_before: ea30d57
plan_head_after: 07636ea76d03c26f38e09bd548591999e5961ea7
requirements-completed: [RSP-07]
requirements-partial: []
key-files:
  created: [docs/spec/rsp-dma-beat-cases.md, core/tests/test_rsp_dma_beat.c]
  modified: [core/t64_sp.c, core/t64_rsp.c, core/t64_internal.h, core/t64_machine.c, core/CMakeLists.txt, scripts/check-rsp-no-hle.py, scripts/tests/test_rsp_no_hle.py, docs/spec/profile-membership-sites.txt, docs/spec/rsp-profile.md, docs/spec/rsp-corpus-refusals.tsv, scripts/check-test-inventory.sh, scripts/preflight-regexes.txt, .planning/REQUIREMENTS.md, .planning/ROADMAP.md, docs/profile-limits.md]
key-decisions:
  - "The arbitration conflict travels from the DMA preflight to the issue paths through the existing per-opportunity observation field (stall reason bank conflict), not a new step member, because core/tests/test_rdp_blender.c (a pinned authored file) initializes the step struct positionally."
  - "Descriptor text sp_model_version is rsp-functional-issue-dma-divider-sp-dma-beat-priority-v1 (56 bytes); the plan's longer form would be 64."
---

# Phase 13 Plan 12: sp-dma-beat-priority-v1 Summary

On the si-v3 family a due SP DMA beat that conflicts with the RSP fetch (IMEM) or a DMEM access commits, the instruction
stalls one slot and is fetched and decoded again, and the stall is reported as no outcome with stall reason bank conflict
(never a refusal). A full queue stalls the fetched MTC0 (new stall reason 6) instead of refusing. The active-PC overwrite
keeps the `ACTIVE_IMEM_WRITE` refusal, recorded as an exclusion in four places. Legacy ids are unchanged.

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1 | 0f47de1 | docs(13-12): RSP-07 policy, active-PC exclusion and hand-derived cases A to G |
| 2-4 (coupled) | 07636ea | feat(rsp): sp-dma-beat-priority-v1 on the v1.3 family (RSP-07) |

The document commit is an ancestor of the commit that registers the tests.

## Task 1: exclusion check

RED (before): `grep -c ACTIVE_IMEM_WRITE` on REQUIREMENTS.md, ROADMAP.md, docs/profile-limits.md = 0, 0, 0. GREEN (after):
2, 1, 1. Case D stall count, derived by hand: the delay-slot instruction stalls once (tick 13, one 8-byte beat); the
taken-branch bubble at tick 15 is a second slot that the model already counts in `stall_slots`, so `stall_slots` is 2 and
arbitration stalls are 1. The fan-out record's "2" is the sum, not two beats; the test asserts both numbers.

## Task 2: RED

Run on the unchanged core (new ids behave like legacy), first failed behavioural assertion of case A after the checks at
ticks 12 and 16 passed (retired 12, stalls 4): at tick 16 `dma_bits got 12 want 4` (DMA_FULL never cleared because beat 1
was refused); at tick 29 retired 12, PC 0x030, stalls 17, 17 refused opportunities. Other cases red the same way (B: DMEM
0x300 still the old bytes with 18 refused ticks; C-prime: stall_slots 5, PC 0x030; D: PC 0x030 at tick 14; E: retired 12,
stalls 257, 257 refused; F and G: 391 and 378 refused ticks, destination bytes zero). `legacy-unchanged` was green.

## Task 3: GREEN

All eight names pass first run, with every tick figure equal to the committed document (no correction commit, no
expectation edited): A retired 12/12/24/25 at ticks 12/16/28/29, `$1` = 25, PC 0x064, stalls 4, DMA idle; bytes IMEM
0x800..0x81F = 00..0F,18..27 and DMEM 0x200..0x207 = 28..2F with guard bytes unchanged; B stalls 2, store retires at tick
15, RDRAM old bytes, DMEM A1 A2 A3 A4; B-prime RDRAM starts A1 A2 A3 A4, 0 stalls; C refused with ACTIVE_IMEM_WRITE at
tick 40 (cursor 0, retired 12, PC 0x030, bytes unchanged); C-prime `$3` = 7, PC 0x040, 1 stall; D `$3` = 9, PC 0x088,
stall_slots 2 with delay_slot_pending and target 0x080 intact at tick 13; E retired 12 at tick 268 and 13 at tick 269,
256 stalls, all 2048 bytes in IMEM; F all three descriptors complete, the new stall reason seen, bytes DMEM 0x200..0x217
correct, halt on BREAK; G 32 bytes into IMEM 0x800, `$4` = 0, halt. Refused-opportunity count is 0 on the new id in every
case; `legacy-unchanged` (si-v2-s32k and rsp-functional-v1) still refuses with reason bank conflict (5), retired 12, PC
0x030, cursor 0. 79 names of the broader families (sp-dma, rsp-*, digest, state, profile, determinism, rdp, rsp
harnesses, ucode, runner) pass; core/tests/test_rsp_control.c and core/include are unchanged.

## Task 4: seals and commit

`t64_rsp_issue_event` and `t64_sp_rsp_dma_preflight` were the only sealed bodies that changed (the plan's list included
`t64_sp_rsp_dma_commit`, which needed no edit). Digests recomputed with the script's own normalisation and hand-edited in
the same commit; two mutation controls added (an inserted statement inside each body is rejected); `repo.rsp-no-hle`
passes with 81 seeds (79 before). The guard regex set (6 guards plus the 8 names) passes 18 of 18; inventory PASS count
392; digest sweep `2362 shared lines, 0 differences, 370 head-only lines`.

`sh scripts/preflight.sh --no-replay --base HEAD --phase-dir ...` (run after the commit): `[preflight] PASS` with
head-ci success (origin/main ea30d57), digest-sweep ok, guards, ctest-counts, timeout-audit, pii, labels and cheap all ok.
Skipped inside it: linux-compile ("no C change since BASE", because it ran on the committed head), ucode-linux-preprocess,
post-gate-replay (`--no-replay`). The hosted Linux job is the authority for the C change.

## Deviations from Plan

1. **[Rule 3] Struct member avoided.** The first implementation added a flag to `t64_rsp_dma_step`; this broke
   `harness.rdp-oracle-authority` because the positional initializer in the pinned authored file
   `core/tests/test_rdp_blender.c` needed a new element. I reverted that edit and the member and carry the conflict through
   `rsp_observed_stall_reason` set by the preflight (diagnostic field, reset each event). No pinned file touched.
2. **Descriptor text** is 56 bytes (`...divider-sp-dma-beat-priority-v1`), dropping "integer" to fit 63 plus NUL.
3. **Runner diagnostic** (`runner/t64_rsp_diagnostic.c`) needed no edit: it counts refusals only when the attempt outcome is
   refused, and arbitration stalls are now outcome none. `t64_sp_rsp_dma_commit` needed no edit.
4. Verify-regex count: the plan expected 14 names for the Task 4 guard regex; the unanchored regex matches 16 (recorded in
   `scripts/preflight-regexes.txt`); the existing `unit.core.(rsp|sp).` row moved from 4 to 12.
5. Ledger: the four RSP-07 DMA rows are closed (the overlay-load destination row with its ACTIVE_IMEM_WRITE exclusion
   note); three REGISTER rows (kernel, mixer, rdpq) for later IMEM descriptor destinations were added open.
6. Files outside the plan's list: none beyond a regex row update; `core/CMakeLists.txt` registers eight names in a loop.

## Wording and limits

The policy is software policy, policy-derived and unqualified against hardware. No wiki or corpus text is quoted; the
wiki (oldid 5376) is cited only for the absence of an arbiter. Active-PC overwrite is excluded, not delivered.

## Pending ORCHESTRATOR-ONLY items

Push of 0f47de1, 07636ea and the SUMMARY commit; hosted gate pair for the head containing plans 13-09 to 13-12 (the Linux
compile of this C change is verified only there). The full `scripts/gate.sh` was not run (host load 14 to 65);
`controls.real.raw-capture-interrupted` was not exercised. `repo.planning-readers` untouched.

## Known Stubs

None.

## Threat Flags

None. No new surface; all new behavior sits behind the existing predicate.

## Self-Check: PASSED
