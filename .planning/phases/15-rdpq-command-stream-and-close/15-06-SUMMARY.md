---
phase: 15-rdpq-command-stream-and-close
plan: 06
subsystem: rsp
tags: [vid-10, rsp-decode, vmov, vrcp, ldv, destination-element, sealed-bodies, mutants, expectations-first]
status: complete
requires:
  - phase: 15-rdpq-command-stream-and-close
    provides: plan 15-05 review verdict "no real defect" (whole-plan precondition), the ledger state after VID-08 and VID-09
  - phase: 13-corpus-and-queue-transport
    provides: the four provisional si-v3 ids (14/22/27), the refusal ledger and the corpus probe, the Sweep base
provides:
  - t64_has_rsp_dest_element_policy and t64_has_rsp_ldv_element_policy (static inline, core/t64_internal.h, exact 14/22/27)
  - docs/spec/rsp-family-decode-cases.md (rows B1, B2, B3, C1, C2, L1)
  - unit.core.rsp-family.{dest-bits,ldv-element4,decode-legacy} (inventory 440)
  - 20 closed rdpq ledger rows (slots P15-B and P15-C); 8 P15-A rows stay open for plan 15-07
  - refreshed no-HLE seals for rsp_decode_divider, rsp_plan_vector_memory and t64_rsp_issue_event, three mutation controls (mutation_seeds 97)
  - p10 mutants vid10-dest-high-refused and vid10-ldv-element4-legacy (both KILLED)
  - appended section "v1.3 family decode rows (VID-10 slots P15-B and P15-C)" of docs/spec/rsp-instructions.md
affects: [15-07, 15-08, 15-09, 15-11, 15-12]
actuals:
  tokens: 12800
  tasks: 4
  commits: 6
plan_head_before: b7ff5603ebbf7757973f0cf73dabf23ab539558c
plan_head_after: 320846927a387880a59bcc584d4024f9c31da1d8
requirements-completed: []
requirements-partial: [VID-10]
key-files:
  created: [docs/spec/rsp-family-decode-cases.md, core/tests/test_rsp_family_decode.c]
  modified: [core/t64_internal.h, core/t64_rsp.c, core/CMakeLists.txt, docs/evidence/phase13-bases.txt, docs/spec/rsp-corpus-refusals.tsv, scripts/list-membership-sites.py, docs/spec/profile-membership-sites.txt, scripts/check-test-inventory.sh, scripts/preflight-regexes.txt, scripts/ucode_decode_table.py, scripts/ucode-scan.py, scripts/check-rsp-no-hle.py, scripts/tests/test_rsp_no_hle.py, scripts/p10-mutants.py, docs/spec/rsp-instructions.md]
key-decisions:
  - "The family accepts destination fields 8 to 15 only, and only for VMOV, VRCP, VRCPL and VRCPH (row B3). The cited page says all five bits are accepted with the high bits ignored; fields 16 to 31 and the VRSQ forms keep the refusal as labelled software policy because no pinned word needs them. The divider site checks function <= 0x32 inside the predicate clause."
  - "VMOV with a high field passes de & 7 to the existing element selector, so the source lane follows the page's rule (only bits 2..0 of the destination field take part). This is the same result as the de & 7 word today (row L1d checks the reduced word on the earlier ids)."
  - "LDV element 4 is the only new element (row C1). The page describes a shortened load when the access would pass byte 15. The family does not model it, and those elements, the other fitting elements and SDV element 4 stay refused (row C2, software policy)."
  - "The divider values in row B2 use only the two named edge results that unit.core.rsp-divider already pins as literal anchors (input 0 gives 0x7FFFFFFF, input 0xFFFF8000 gives 0xFFFF0000). No table word had to be derived."
  - "The ledger rows keep their cut consequence text and add 'resolved by plan 15-06 on the si-v3 family; earlier ids keep the refusal'. A VID-10 cut can therefore restore them by reverting this plan's code commit."
deviations:
  - "[Rule 3 - Blocking] scripts/ucode_decode_table.py and scripts/ucode-scan.py were not in files_modified. repo.ucode-refusal-scan runs --agree, which compares the authored table with the core probe on the si-v3-s32k id. Once the core accepts the 20 words, the table would disagree 20 times. The fix gives classify() a family argument (default True, the probe target) that follows rows B1, B2 and C1, while family=False keeps the guide-transcribed table. The --classify regression pins (not run by ctest) move with a recorded reason: rdpq from 28 to 8 and the total from 39 to 19. The synthetic selftest gains three controls (VMOV destination 9 and LDV element 4 refused with family=False and accepted with family=True), and its seeded refused VMOV row moves from destination 9 to 17. Everything is in code commit 827f13f."
  - "Commit trailer reads 'Claude Opus 5.5', not the 'Claude Sonnet 5.5' in the executor brief, because Opus is the model that executed the plan (as in 15-01 and 15-02)."
  - "The tests and registration were committed with the code (commit 827f13f), as in 15-01 and 15-02: the plan says Task 2 is not committed."
  - "The cases document states no PC value after the BREAK halt. The family moves the PC past a BREAK (sp-break-resume-v1) and the earlier ids may not. The rows instead assert 'halts with HALT set and no refused fetch', and every refusal row asserts PC 0x000 with nothing retired. This was settled before the expectations commit."
verification:
  - "Task 1: RED count 0 (grep for 'P15-B' over docs/spec except the ledger). Expectations commit 2bdf3391696820dc83437fbf056a16c663ca8d7e (document only), recorded by 9c94631. The document has not changed since. The saved oldid 5539 copy matched SHA-256 8c6077ce...c594."
  - "Task 2 on the 15-05 head: decode-legacy green; dest-bits and ldv-element4 RED (2 ***Failed). Existing rsp rows unchanged: 17 for ^(unit\\.core\\.(rsp|sp)\\.|runner\\.rsp|harness\\.rsp) and 12 for ^unit\\.core\\.(rsp|sp)\\."
  - "Task 3: 35 of 36 names green on the plan regex after the code commit. The one red name was repo.rsp-no-hle, on exactly the three changed digests. All 36 were green after the refresh. repo.ucode-refusal-scan was green with 20 rows closed and 8 P15-A rows open. The refresh ab0e581 is one file with numstat 3/3. core/include is unchanged."
  - "Task 4: both mutants KILLED (2.9 s and 2.7 s). Digest sweep: 2362 shared lines, 0 differences, 370 head-only lines. build-ucode --check-tracked was clean, --check-anchors OK and plan lint findings=0. The claim wording is on one line of rsp-instructions.md."
  - "Preflight with --no-replay --phase-dir and the default base (b7ff560) failed only at linux-compile: F-143 in runner/tests/test_state_runner.c (format-truncation, aarch64 container). All 250 units ran (xargs -P 4), and this plan's two units compiled clean: core/t64_rsp.c and core/tests/test_rsp_family_decode.c. Rerun with --base HEAD: PASS (100 s). Skipped stages: linux-compile and ucode-linux-preprocess (nothing changed since base HEAD) and post-gate-replay (--no-replay). Inventory PASS count=440 (437 + 3)."
  - "Extra: ctest -L 'phase1[345]' 87 of 87 green; repo.qrdpq-check/controls, repo.ucode-scan-selftest and harness.rsp-divider-audit green. The full native gate was not run because it is not in this plan's action list; hosted gate-macos and gate-linux are the authority (orchestrator push)."
---

# Phase 15 Plan 06: Destination bits 8 to 15 for VMOV and the VRCP family, and LDV element 4 (VID-10 slots P15-B and P15-C) Summary

On the four si-v3 ids only, two rules now hold, each behind an exact-tuple predicate:
- VMOV, VRCP, VRCPL and VRCPH accept a destination element field of 8 to 15 and write lane `field & 7`.
- LDV accepts element 4 and loads bytes 4 to 11.

Earlier ids keep every refusal byte for byte: `decode-legacy` is green and the digest sweep shows 0 differences. 20 of the 28 triangle refusals are retired. The 8 VSAR rows (P15-A) stay open for plan 15-07. VID-10 stays partial.

## Cited sentences (oldid 5539, paraphrased)

- **B1 (VMOV) and B2 (VRCP, VRCPL, VRCPH), section "Single-lane instructions".** The destination element field is five bits wide and its high bits are always ignored. The destination lane is the field's bits 2..0. The page lists vmov, vrcp, vrcpl and vrcph among the single-lane instructions.
- **C1 (LDV), section "Scalar loads: LBV, LSV, LLV, LDV".** The element field selects the first byte of the register that is written. An 8-byte load given a lane position continues into the following lanes. The other bytes of the register are not modified.

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1 | 2bdf339 | docs(15-06): VID-10 decode expectations for destination bits 8 to 15 and LDV element 4 |
| 1 | 9c94631 | docs(15-06): record the VID-10 decode expectations commit |
| 2+3 (code) | 827f13f | feat(rsp): destination element bits and LDV element 4 on the v1.3 family (VID-10) |
| 3 (refresh) | ab0e581 | chore(15-06): isolated refresh of no-HLE pins for rsp_decode_divider, rsp_plan_vector_memory and t64_rsp_issue_event |
| 3 (controls) | ff79dc9 | test(15-06): mutation controls for the three refreshed t64_rsp.c bodies |
| 4 | 3208469 | docs(15-06): VID-10 mutant rows and the v1.3 family decode section of rsp-instructions.md |

`build/15-06/commits.txt` holds four lines: `code 827f13f…`, `refresh ab0e581…`, `controls ff79dc9…` and `bodies 3`. The three refreshed bodies are `rsp_decode_divider`, `rsp_plan_vector_memory` and `t64_rsp_issue_event` (the VMOV site). Each mutation control fails the checker with `core/t64_rsp.c :: <body>: executable body changed; fetched-path review is required`. The no-HLE route checks on `t64_rsp_issue_event` stayed green.

## RED on the plan 15-05 head

| Test | First failure |
|------|---------------|
| rsp-family.dest-bits | row B1a, word `0x4B6140B3`: refused at pc 0x000 (refusal reason 6), document expects acceptance. B1b, B1c and B2 (W1) were refused in the same way. B3a to B3c passed as guards. |
| rsp-family.ldv-element4 | row C1, word `0xC8051A02`: refused at pc 0x000 (refusal reason 6). C2a to C2c passed as guards. |
| rsp-family.decode-legacy | green (as intended) |

## Ledger rows closed (rdpq, by text offset)

- **P15-C (1):** `0xb4c` LDV element 4.
- **P15-B VMOV (10):** `0xb08`, `0xb10`, `0xba4`, `0xbac`, `0xe10`, `0xe18`, `0xe20`, `0xe28`, `0xe30`, `0xe38`.
- **P15-B VRCP family (9):** VRCPH `0xb60`, `0xb70`, `0xb80`, `0xb8c`, `0xb9c`; VRCPL `0xb68`; VRCP `0xb78`, `0xb88`, `0xb94`.

The code commit's ledger diff touches exactly 20 rows (numstat 20/20). The 8 P15-A rows, the 11 mixer cut rows and the LTV row are unchanged.

## GATE-05 budget

| Name | Native seconds (max of 5) | COST | Hosted estimate (x3.5) |
|------|---------------------------|------|-------------------------|
| rsp-family.dest-bits | 0.003 | 0.01 | 0.01 s |
| rsp-family.ldv-element4 | 0.003 | 0.01 | 0.01 s |
| rsp-family.decode-legacy | 0.004 | 0.01 | 0.02 s |

This plan adds about 0.04 hosted seconds against its 3 s allowance. The running Phase 15 sum is about 13.54 s: 13.50 s measured by the 15-05 review plus this plan. That is under the 60 s ceiling. TIMEOUT is 30 for each name.

## Cut interplay

The VID-10 block (plans 15-06 to 15-09) is resolved together or cut together. If the cut applies after this plan has landed, the orchestrator writes the cut commit in a reserved slot. That commit reverts this plan's family decode change (code commit 827f13f: the two predicates, the three decode sites, the decode-table family rows and the 20 ledger rows) and restores the seals in an isolated commit. All 28 refusals then return, and all 28 rows move to cut together, so no partial resolution remains.

## Threat Flags

None. No new network, file or trust-boundary surface. The widening is gated on the exact tuple (T-15-24). Lanes are masked with `& 7` (T-15-22). The DMEM address rule and the LDV byte range are unchanged, with no wrap (T-15-23). The seals were refreshed in isolation and have live controls (T-15-25).

## Known Stubs

None.

## Next

- ORCHESTRATOR-ONLY: push, then the hosted pair for the final head (read by plan 15-12).
- Plan 15-07: slot P15-A (VSAR raw 8, 9 and 10) and the family accumulator rule close the remaining 8 rows. It must keep `scripts/ucode_decode_table.py` in step: VSAR raw 8/9/10 under `family=True`, `PIN_REFUSED` rdpq 8 to 0 and total 19 to 11.
- Trap for plan 15-07: the probe runs on si-v3-s32k. Accepting VSAR raw 8 and 9 on the family would also accept the
  four mixer VSAR words (the cut rows at `0x3f0`, `0x3f4`, `0x428` and `0x42c`). The ledger rule then fails, because
  cut rows with no probe refusal break "open plus cut rows equal the probe refusals", and decision 4 says the mixer
  cut rows must not change. 15-07 must settle this before code. Its options include adding cut rows to the "no
  matching probe refusal" logic, or gating differently. The other mixer cut rows (LQV and so on) are unaffected.

## Self-Check: PASSED

- Files present: docs/spec/rsp-family-decode-cases.md, core/tests/test_rsp_family_decode.c, build/15-06/commits.txt.
- Commits are ancestors of HEAD: 2bdf339, 9c94631, 827f13f, ab0e581, ff79dc9, 3208469.
