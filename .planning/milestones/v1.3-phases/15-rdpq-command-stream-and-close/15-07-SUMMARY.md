---
phase: 15-rdpq-command-stream-and-close
plan: 07
subsystem: rsp
tags: [vid-10, rsp-multiply, vsar, accumulator, sealed-bodies, mutants, expectations-first]
status: complete
requires:
  - phase: 15-rdpq-command-stream-and-close
    provides: plan 15-06 (20 triangle rows closed, decode table family argument), orchestrator adjudication 2 (mixer VSAR words)
  - phase: 14-audio-mixer-and-tracer
    provides: the qmix model's proof that the mixer PCM is equal under both ACC47..32 policies
provides:
  - t64_has_rsp_vsar_raw_policy and t64_has_rsp_acc48_policy (static inline, core/t64_internal.h, exact 14/22/27)
  - docs/spec/rsp-family-accumulator-cases.md (rows V1, V2, V3, A1, A2 hand check, M1 to M5, L1; decision line 'lands in 15-07')
  - unit.core.rsp-family.{vsar-raw-slices,acc48-multiply,acc-legacy} (inventory 443)
  - all 28 triangle ledger rows closed; the two RESEARCH rows closed; the four mixer VSAR cut rows reclassified as incidentally accepted
  - refreshed no-HLE seal for rsp_decode_vector_multiply and one mutation control (mutation_seeds 98)
  - p10 mutants vid10-vsar-raw-writes-acc and vid10-acc48-high-preserved (both KILLED)
  - appended section "v1.3 family VSAR raw slices and accumulator rule (VID-10 slot P15-A)" of docs/spec/rsp-instructions.md
affects: [15-08, 15-09, 15-11, 15-12]
actuals:
  tokens: 17400
  tasks: 4
  commits: 6
plan_head_before: 8aff9c079ea1614876331970fe32e972a088f9e5
plan_head_after: 80bc24fc8181b3ee92b4df16dab764d34e03972b
requirements-completed: [VID-10]
requirements-partial: []
key-files:
  created: [docs/spec/rsp-family-accumulator-cases.md, core/tests/test_rsp_family_acc.c]
  modified: [core/t64_internal.h, core/t64_rsp.c, core/CMakeLists.txt, core/tests/test_ucode_scan.c, docs/evidence/phase13-bases.txt, docs/spec/rsp-corpus-refusals.tsv, docs/spec/profile-membership-sites.txt, docs/spec/rsp-instructions.md, scripts/list-membership-sites.py, scripts/check-test-inventory.sh, scripts/preflight-regexes.txt, scripts/ucode_decode_table.py, scripts/ucode-scan.py, scripts/check-rsp-no-hle.py, scripts/tests/test_rsp_no_hle.py, scripts/p10-mutants.py]
key-decisions:
  - "The accumulator rule was settled by hand arithmetic and lands in 15-07. Spill was not needed: rule A1 and the VSAR change both live in rsp_decode_vector_multiply, and rsp_commit_vector_effect already commits a full 48-bit lane, so it is unchanged."
  - "Per-variant shifts are derived from the pinned routine's register flow. VMUDH/VMADH use << 16 because the normal and attribute chains read the 32-bit integer sum from HI:MD (VSAR 8 and 9, then VRCPH/VRCPL). VMUDL/VMADL use >> 16 and VMUDM/VMADM and VMUDN/VMADN use no shift because the 32 by 32 pattern stores the VMADH destination as the integer half and the VMADN destination as the fraction half of one 16.16 value. Operand signedness and the whole-lane replace/add are cited (oldid 5539). The 2^48 wrap is software policy."
  - "Extraction: the M and H forms keep the existing signed clamp of ACC47..16. The L and N forms return ACC15..0 while ACC47..16 fits 16 signed bits (derived: the int/frac pair must read ACC47..0 together); out of range they give 0x0000 or 0xFFFF (software policy: the pair saturates together)."
  - "VSAR raw 8, 9 and 10 do not read VS (reads_source_a false). This is software policy: the page describes VSAR as a read, and the pinned macro encodes both source fields as zero."
  - "Orchestrator adjudication 2 applied in the code commit. The four mixer VSAR rows keep status cut, and their consequence now begins 'cut, incidentally accepted, never executed'. The ledger equation was amended by a recorded correction in the TSV header and in ucode-scan.py: such rows are excluded and must have no probe refusal. Scan pins: rdpq 8 to 0, mixer 11 to 7, total 19 to 7."
deviations:
  - "[Adjudication 2 over the plan text] The plan said the mixer cut rows do not change and that the code commit's ledger diff touches exactly the 8 P15-A rows and RESEARCH rows 80 and 81. Orchestrator adjudication 2 (binding for 15-07) requires the four mixer VSAR rows to be reclassified and the equation amended in the same commit. The ledger diff of c86a9f9 therefore also touches those 4 rows and the header comment. The 7 LQV rows and the LTV row are byte-equal."
  - "[Rule 3 - Blocking] scripts/ucode_decode_table.py, scripts/ucode-scan.py and core/tests/test_ucode_scan.c were not in files_modified. The decode table accepts VSAR raw 8 to 10 under family=True, as the 15-06 trap note says. In ucode-scan.py the pins moved, the INCIDENTAL rule was added, and the selftest gained 4 controls (raw 8 refused only on an earlier id, raw 11 refused on the family, an incidental row with a live refusal fails, a plain cut row for an accepted word fails). The dropped-row control now drops the LQV row. In the core probe (unit.core.ucode.probe), the known-refused control moved from VSAR raw 8 to raw 11 because raw 8 is now accepted on the probe target. All of this is in c86a9f9."
  - "The tests and registration were committed with the code (c86a9f9), as in 15-01, 15-02 and 15-06; the plan says Task 2 is not committed separately."
  - "Commit trailers: fe124fa says 'Claude Sonnet 5.5' (the executor brief). The later commits say 'Claude Opus 5.5' because Opus executed the plan and the harness attribution rule asks for that (15-06 did the same). History was not rewritten."
  - "No pin moved, so fixtures/qmix/qmix_judge.py, docs/spec/audio-mixer-run.md, fixtures/qtrace/qtrace_judge.py, docs/spec/rsp-queue-tracer.md and scripts/perf-baseline.py are unchanged (all were listed in files_modified for a possible re-record)."
verification:
  - "Task 1: RED count 0 for 'accumulator rule:' over docs/spec. The saved oldid 5539 copy matched SHA-256 8c6077ce...c594. Expectations commit fe124fac500be15e818aed1cf61825eeda4a3211 (git show --stat: only docs/spec/rsp-family-accumulator-cases.md), recorded by 12887ff. Decision line '- accumulator rule: lands in 15-07'. Both Task 1 automated checks passed."
  - "Task 2 on the 8aff9c0 core: acc-legacy green (532 checks). RED: vsar-raw-slices failed at V1 (refused at pc 0x000, reason 6, unsupported opcode). acc48-multiply failed at M1: v19 lane 0 observed 0x8000 expected 0xFC00; accumulator lane 0 observed a000ffff0000 expected fffffc000000; lane 1 observed a001ffff0000 expected 0. 2 ***Failed of k-1 = 2. k=3, count-before 440."
  - "Task 3: after the code commit the plan regex had 38 of 39 green; the red one was repo.rsp-no-hle on the single changed digest. After the refresh, all 39 of 39 were green (incl. repo.qtrace-check, repo.qmix-check, repo.qmix-variants-check, repo.ucode-refusal-scan, unit.core.ucode.probe, repo.si-membership-sites, unit.core.profile.v27-differential). Open P15 rows: 0. perf-baseline --self-check PASS. perf-baseline --runs 1 exit 0 (qtrace 710481, qmix 1436658). Refresh b267e4c is one file with numstat 1/1, after code c86a9f9. core/include and the qmix model and expectation files are unchanged."
  - "Mixer and tracer pins: every recorded pin matches. qmix digest d97138e0...fd60 at completion 1436658; variants digest 2d6b87b8...a9aa at 1436589; qtrace digest 403e2368...77b5 at 710481. The rdpq (15-04) digest 9c176ad5...c04c at 565699 also matches."
  - "Task 4: --check-anchors OK. Mutants vid10-vsar-raw-writes-acc and vid10-acc48-high-preserved were both KILLED (3.9 s and 5.3 s), and KILLED again in a second run (3.5 s, 3.4 s). Both runs started with the 1-minute load above 8 (12.1 and 11.5) because of other host workloads; the verdicts do not depend on time. Digest sweep (base 30bbc903): 2362 shared lines, 0 differences, 370 head-only lines. build-ucode --check-tracked clean. Claim wording count is 2 in rsp-instructions.md. Plan lint findings=0. Inventory PASS count=443 = 440 + 3."
  - "Preflight --no-replay --base HEAD --phase-dir: PASS (139 s). Skipped: linux-compile and ucode-linux-preprocess (nothing changed since base HEAD) and post-gate-replay (--no-replay). The default-base Linux compile result is in the Self-Check section."
  - "Hosted allowance: the three new names are about 0.005 s each natively (COST 0.01 each), so the hosted estimate is well under 1 s against an allowance of at most 3 s."
---

# Phase 15 Plan 07: VSAR raw slices and the 48-bit accumulator rule on the v1.3 family (VID-10 slot P15-A) Summary

Two rules now hold on the four si-v3 ids only, each behind its own exact-tuple predicate:
- VSAR raw 8, 9 and 10 read the high, middle and low accumulator slices and write no slice.
- The VMUD and VMAD multiply forms replace or add into the whole signed 48-bit lane, with the per-variant shifts that were settled by hand arithmetic before any run.

All 28 triangle refusals are now closed. The mixer, tracer and rdpq pins did not move. Earlier ids are unchanged (acc-legacy green, digest sweep 0 differences). VID-10 stays partial until plans 15-08 and 15-09.

## The hand check (A2)

Vertices A=(32,0), B=(0,16), C=(32,32) in quarter pixels. M = (-32,16), H = (0,32), so NZ = mx*hy - hx*my = -1024.
- **Under A1:** ACC lane 0 = 0xFFFF_FC00_0000 (HI 0xFFFF, MD 0xFC00, LO 0). The integer half -1 is negative, so the sign test gives 1, the XOR gives 0, and the **left flag is 0**. That matches the geometry. HI:MD = -1024 is the reciprocal input.
- **Under the current rule:** MD = 0xFFFF and LO = 0, and HI is whatever ACC47..32 held before the chain. **The sign, the left flag and the culling decision are not determined by the arithmetic.** With a stale HI of 0 the flag is wrong.

## Per-variant labels (A1)

| Variant | Term | Labels |
| --- | --- | --- |
| VMUDL / VMADL | (u*u) >> 16 | operands and replace/add cited; shift derived; wrap policy |
| VMUDM / VMADM | s*u | cited; no shift derived; wrap policy |
| VMUDN / VMADN | u*s | cited; no shift derived; wrap policy |
| VMUDH / VMADH | (s*s) << 16 | cited; shift derived; wrap policy |
| H-extract (M, H) | signed clamp of ACC47..16 | cited (S-K) and derived; same function as before |
| L-extract (L, N) | ACC15..0 if ACC47..16 fits, else 0x0000 / 0xFFFF | in range derived; out of range software policy |

VSAR raw 8 to 10 mapping: cited (oldid 5539 plus the include constants). VMOV accumulator: software policy, because it has no consumer on the pinned path.

Decision line: `- accumulator rule: lands in 15-07`.

## Commits

| Commit | What |
| --- | --- |
| fe124fa | expectations document alone |
| 12887ff | record line in docs/evidence/phase13-bases.txt |
| c86a9f9 | code: predicates, VSAR and A1 in rsp_decode_vector_multiply, tests, ledger, decode table, scan pins, probe control |
| b267e4c | isolated refresh of the rsp_decode_vector_multiply digest (1 body) |
| 717362a | mutation control. Failure message: "core/t64_rsp.c :: rsp_decode_vector_multiply: executable body changed; fetched-path review is required" |
| 80bc24f | mutant rows and the family section of rsp-instructions.md |

## Re-recorded pins

None. Every mixer, tracer, rdpq and perf-baseline pin matched the recorded value.

## Spill status

Not spilled. Fix plan 15-13 is **not** owed for the accumulator rule, and 15-08 keeps depends_on ["15-07"].

## Orchestrator actions

- Push.
- Watch the hosted gate (x86_64 Linux compile authority; F-143 applies to the local aarch64 container).
- Keep VID-10 Pending until 15-12.

## Traps for later plans

- **The rule is now live on the family.** Any family run that executes VMUD/VMAD forms now uses rule A1. The mixer's destinations are equal by derivation and its digest did not move, but any new family workload's pins are recorded under A1.
- **15-08 inputs.** Plan 15-08 must use the vertices of A2. The NZ arithmetic there assumes lane 0 = X and lane 1 = Y of the difference vectors.
- **Probe control moved.** The ucode probe's known-refused control is now VSAR raw 11. A future plan that accepts raw 11 must move it again.
- **New ledger marker.** A ledger row with status cut whose consequence begins 'cut, incidentally accepted' is outside the refusal equation (ucode-scan.py INCIDENTAL).
- **Mutant and control anchor.** The line `      next_accumulator = (uint64_t)term & RSP_ACCUMULATOR_MASK;` is the anchor for both the no-HLE control and mutant vid10-acc48-high-preserved. Keep it unique.

## Linux compile (default-base preflight)

Preflight with `--no-replay --phase-dir` and the default base failed only at linux-compile. The failure is F-143 (format-truncation in runner/tests/test_state_runner.c, aarch64 container). All 251 units ran. This plan's units compiled clean: core/t64_rsp.c, core/tests/test_rsp_family_acc.c and core/tests/test_ucode_scan.c.

## Self-Check: PASSED

- FOUND: docs/spec/rsp-family-accumulator-cases.md, core/tests/test_rsp_family_acc.c
- FOUND: fe124fa, 12887ff, c86a9f9, b267e4c, 717362a, 80bc24f (all ancestors of HEAD)
