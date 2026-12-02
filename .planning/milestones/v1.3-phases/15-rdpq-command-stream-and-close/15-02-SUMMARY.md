---
phase: 15-rdpq-command-stream-and-close
plan: 02
subsystem: rdp
tags: [vid-09, detached-colour-image, rdp-noop, syncfull-interrupt, sealed-bodies, mutants, expectations-first]
status: complete
requires:
  - phase: 15-rdpq-command-stream-and-close
    provides: plan 15-01 DPC latch rules (t64_has_dpc_latch_policy, dpc_active_end fetch bound, pipe-open until SyncFull)
  - phase: 13-corpus-and-queue-transport
    provides: the four provisional si-v3 ids (14/22/27), the detached Z image (plan 13-10), the Sweep base
provides:
  - t64_has_rdp_detached_image_policy, t64_has_rdp_noop_policy and t64_rdp_detached_color_image (static inline, core/t64_internal.h, exact 14/22/27)
  - docs/spec/rdp-family-image-cases.md (rows D1 to D4, N1, I1, L1, S1 to S3)
  - unit.core.rdp-family.{detached-colour-image,noop,syncfull-interrupt-once,legacy-refusals} and unit.core.state.v27-detached-colour (inventory 432)
  - refreshed no-HLE seals for supported_opcode and apply_pending_command, two mutation controls (mutation_seeds 94)
  - p10 mutants vid09-noop-refused and vid09-detached-colour-legacy (both KILLED)
  - appended sections of docs/spec/rdp.md ("v1.3 family detached colour image and NoOp (VID-09)") and docs/spec/state-container.md ("State 27 and the detached colour image (plan 15-02)")
affects: [15-03, 15-04, 15-05, 15-12]
actuals:
  tokens: 17000
  tasks: 4
  commits: 6
plan_head_before: cb3299a0e44d6654dd9a61a916c1a1bbb5d0c0f6
plan_head_after: 4f2d0ae8804f0771ea089c87566b38a71a070c83
requirements-completed: [VID-09]
requirements-partial: []
key-files:
  created: [docs/spec/rdp-family-image-cases.md, core/tests/test_rdp_family_images.c]
  modified: [core/t64_internal.h, core/t64_rdp.c, core/t64_state.c, core/CMakeLists.txt, docs/evidence/phase13-bases.txt, scripts/list-membership-sites.py, docs/spec/profile-membership-sites.txt, scripts/check-test-inventory.sh, scripts/preflight-regexes.txt, scripts/check-rsp-no-hle.py, scripts/tests/test_rsp_no_hle.py, scripts/p10-mutants.py, docs/spec/rdp.md, docs/spec/state-container.md]
key-decisions:
  - "No importer rule widening was needed. The state reader has no idle colour-image address rule on any version: SetColorImage stores its address unchecked, and the reader checks the colour image only for a render in progress. The plan assumed a state 26 RDRAM range rule that does not exist. core/t64_state.c changed by a comment only, row S2 is the existing version rule, and row S3 shows that a render through the detached image is refused by the render rule."
  - "The detached colour rule is format 4 (I), size 1 (8-bit) and exactly 0x00800000. The width field is not part of the rule (row D1e). It reuses T64_RDP_DETACHED_Z_IMAGE_ADDRESS and adds no new constant."
  - "The NoOp has no effect on rendering state. Like every accepted command, it advances CURRENT by 8, the command count and the DPC clock counter, and records the last word and byte. The cases document states this rather than claiming 'nothing but CURRENT'."
  - "One DP interrupt per SyncFull (assumption A7) holds on the plan 15-01 head: 2 raises, at ticks 1003 and 1006, as derived. No defect was returned."
deviations:
  - "Plan Task 3 asked to widen the state 27 colour-image range rule. There is no such rule, so core/t64_state.c changed by a comment only (see key-decisions). S2 was written as the existing version refusal, and S3 (render through the detached image refused) was added in the expectations commit before any test."
  - "Commit trailer reads 'Claude Opus 5.5', not the 'Claude Sonnet 5.5' in the executor brief, because Opus is the model that executed the plan (as in 15-01)."
  - "The tests and registration were committed with the code (commit 1b8f52f), not before it, as in 15-01: the plan says Task 2 is not committed."
verification:
  - "Task 1: RED count 0 ('detached colour image' over docs/spec); expectations commit 15baef9 (document only), recorded by b0f401e; the document has not changed since"
  - "Task 2 on the 15-01 head: legacy-refusals and syncfull-interrupt-once green; detached-colour-image, noop and state.v27-detached-colour RED (3 ***Failed)"
  - "Task 3: 42 of 42 green on the plan regex; repo.ucode-refusal-scan green; refresh 9c1feff is one file, numstat 2/2; core/include unchanged"
  - "Task 4: both mutants KILLED; digest sweep 2362 shared lines, 0 differences, 370 head-only lines; build-ucode --check-tracked clean; anchors OK; plan lint findings=0"
  - "Final preflight --no-replay --base HEAD --phase-dir: PASS (98 s). Two stages were skipped because nothing differs from base HEAD: linux-compile and ucode-linux-preprocess. Post-gate-replay was skipped by --no-replay. Inventory PASS count=432 (427 + 5); ctest -N -L phase15 = 14"
  - "Full native gate not run: load was 13.9 after the preflight, from an unrelated host process. It is not in this plan's action list. Hosted gate-macos and gate-linux are the authority (orchestrator push)"
---

# Phase 15 Plan 02: Detached colour image, RDP NoOp and one DP interrupt per SyncFull (VID-09) Summary

On the four si-v3 ids, three rules now hold:
- SetColorImage with format I, size 8-bit and address `0x00800000` is accepted as a stored descriptor. It writes no memory, and a fill or triangle drawn through it is still refused.
- The RDP NoOp is accepted. This is opcode field 0, which includes the overlay's passthrough byte `0xC0`.
- Each SyncFull raises MI DP pending exactly once.

Two exact-tuple predicates gate the first two rules. Every earlier id keeps every refusal: `legacy-refusals` is green and the digest sweep shows 0 differences. The importer needed no widening, because it has no idle colour-image rule to widen. VID-09 stays partial until the rdpq stream runs (plan 15-04) and hosted evidence closes it.

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1 | 15baef9 | docs(15-02): detached colour image, NoOp and one DP interrupt per SyncFull cases (VID-09 expectations) |
| 1 | b0f401e | docs(15-02): record the VID-09 image and NoOp expectations commit |
| 2+3 (code) | 1b8f52f | feat(rdp): detached colour image and NoOp on the v1.3 family (VID-09) |
| 3 (refresh) | 9c1feff | chore(15-02): isolated refresh of no-HLE pins for apply_pending_command, supported_opcode |
| 3 (controls) | 333bdaa | test(15-02): one mutation control per refreshed VID-09 body |
| 4 | 4f2d0ae | test(15-02): two VID-09 behaviour mutants and the family image sections |

The seal record `build/15-02/commits.txt` reads `code 1b8f52f…`, `refresh 9c1feff…`, `bodies 2` and `controls 333bdaa…`. The two refreshed bodies are `supported_opcode` and `apply_pending_command`. Each mutation control fails the checker with `core/t64_rdp.c :: <body>: executable body changed; fetched-path review is required`.

## RED on the plan 15-01 head

| Test | First failure |
|------|---------------|
| rdp-family.detached-colour-image | D1 tick 1002: refusal observed 4 (invalid image), expected 0; colour image not valid; CURRENT stalled at `0x00100000` |
| rdp-family.noop | N1a tick 1002: refusal observed 3 (unsupported opcode), expected 0; CURRENT `0x00100000`, expected `0x00100008` |
| state.v27-detached-colour | S1 source tick 1010: refusal observed 4, expected 0; the descriptor never became current, so the S1 import carries no detached colour image |
| rdp-family.syncfull-interrupt-once | green: 2 MI DP raises, at ticks 1003 and 1006 |
| rdp-family.legacy-refusals | green (as intended) |

S2, S3 and the S3 control passed on the old head too, as guards. Rows D1a to D1d (the exactness refusals) passed on both heads.

## I1 derivation (assumption A7)

The list is `Y0, Y1`, two SyncFulls, with START and END written at 1000:
- Y0 is fetched at 1001, takes effect at 1002 and completes at 1003. The completion sets MI DP pending; the test acknowledges with MI MODE `0x800`.
- Words remain, so Y1 is fetched at 1004, takes effect at 1005 and completes at 1006. MI DP pending is set again.
- Result: exactly 2 raises and SyncFull count 2. Plan 15-01 added no completion and no other raise.

## GATE-05 budget

| Name | Native seconds | COST |
|------|----------------|------|
| rdp-family.detached-colour-image | 0.015 | 0.02 |
| rdp-family.noop | 0.005 | 0.01 |
| rdp-family.syncfull-interrupt-once | 0.004 | 0.01 |
| rdp-family.legacy-refusals | 0.017 | 0.02 |
| state.v27-detached-colour | 0.48 | 0.48 |

Native times were measured at load 3.3, and every TIMEOUT is 30. At 3.5 times native, the five names add an estimated **1.8 hosted seconds** against an allowance of 5 s. The running phase sum is about 9.2 s of 60: 15-01 is about 7.4 s on the same estimate (2.1 s native) and 15-02 is 1.8 s.

## Deviations from Plan

1. **[Plan premise] No state 27 colour-image range rule exists to widen.** Found while reading `core/t64_state.c` in Task 1. The reader stores the idle colour image fields with only the format (at most 7) and size (at most 3) enum rules. The address is checked only for a render in progress, as `docs/spec/state-container.md` "Reader bounds added by the audit" describes. The cases document recorded this before any test existed:
   - S1 is a plain round trip.
   - S2 is the existing state-version refusal of a state 27 blob by a state 26 machine.
   - S3 is new: it shows the render rule refuses a render through the detached image.

   `core/t64_state.c` gained a comment only. No state 26 rule was added, because that would change an earlier id.
2. **Commit trailer:** Opus rather than Sonnet. See the frontmatter.
3. **Test and code in one commit:** as in 15-01, because the plan does not commit Task 2.

## Known Stubs

None.

## Deferred Issues

- F-143 (accepted, pre-existing): the local aarch64 linux-compile stage. Hosted gate-linux is the authority for the new `test_rdp_family_images.c` unit.

## Traps for later plans

- **The NoOp is now a valid word on the family.** An all-zero RDRAM or DMEM region fetched by the DPC is accepted, not refused. A family run that used to stop at an all-zero word now walks on to its END. `repo.ucode-refusal-scan` stayed green.
- **Two more sealed bodies.** `supported_opcode` and `apply_pending_command` carry new digests, and the mutation anchors are the edited lines (`valid_fill = (format == 0u && …` and `return (t64_has_rdp_noop_policy(machine) && …`). A later edit to either needs its own isolated refresh.
- **No colour-image address rule in the state reader.** A later plan should not assume one; the render-in-progress rule is the guard.
- **15-03 and 15-04:** the detached colour descriptor must be exactly format 4, size 1, `0x00800000`. Any other width is fine. A different size or format at the detach address is refused (invalid image), and so is format I 8-bit anywhere else.

## Self-Check: PASSED

- FOUND: docs/spec/rdp-family-image-cases.md, core/tests/test_rdp_family_images.c
- FOUND (ancestors of HEAD): 15baef9, b0f401e, 1b8f52f, 9c1feff, 333bdaa, 4f2d0ae
