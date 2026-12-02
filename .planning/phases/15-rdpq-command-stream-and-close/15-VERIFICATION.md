---
phase: 15-rdpq-command-stream-and-close
verified: 2026-12-02T20:41:00Z
status: passed
score: 8/8 must-haves verified (5/5 roadmap success criteria, 6/6 requirement ids)
covered_files: [".planning/phases/15-rdpq-command-stream-and-close/15-01-PLAN.md", ".planning/phases/15-rdpq-command-stream-and-close/15-01-SUMMARY.md", ".planning/phases/15-rdpq-command-stream-and-close/15-02-PLAN.md", ".planning/phases/15-rdpq-command-stream-and-close/15-02-SUMMARY.md", ".planning/phases/15-rdpq-command-stream-and-close/15-03-PLAN.md", ".planning/phases/15-rdpq-command-stream-and-close/15-03-SUMMARY.md", ".planning/phases/15-rdpq-command-stream-and-close/15-04-PLAN.md", ".planning/phases/15-rdpq-command-stream-and-close/15-04-SUMMARY.md", ".planning/phases/15-rdpq-command-stream-and-close/15-05-PLAN.md", ".planning/phases/15-rdpq-command-stream-and-close/15-05-SUMMARY.md", ".planning/phases/15-rdpq-command-stream-and-close/15-06-PLAN.md", ".planning/phases/15-rdpq-command-stream-and-close/15-06-SUMMARY.md", ".planning/phases/15-rdpq-command-stream-and-close/15-07-PLAN.md", ".planning/phases/15-rdpq-command-stream-and-close/15-07-SUMMARY.md", ".planning/phases/15-rdpq-command-stream-and-close/15-08-PLAN.md", ".planning/phases/15-rdpq-command-stream-and-close/15-08-SUMMARY.md", ".planning/phases/15-rdpq-command-stream-and-close/15-09-PLAN.md", ".planning/phases/15-rdpq-command-stream-and-close/15-09-SUMMARY.md", ".planning/phases/15-rdpq-command-stream-and-close/15-10-PLAN.md", ".planning/phases/15-rdpq-command-stream-and-close/15-10-SUMMARY.md", ".planning/phases/15-rdpq-command-stream-and-close/15-11-PLAN.md", ".planning/phases/15-rdpq-command-stream-and-close/15-11-SUMMARY.md", ".planning/phases/15-rdpq-command-stream-and-close/15-12-PLAN.md", ".planning/phases/15-rdpq-command-stream-and-close/15-12-SUMMARY.md", ".planning/phases/15-rdpq-command-stream-and-close/15-13-PLAN.md", ".planning/phases/15-rdpq-command-stream-and-close/15-13-SUMMARY.md", "core/CMakeLists.txt", "core/t64_internal.h", "core/t64_rdp.c", "core/t64_rdp_raster.c", "core/t64_rsp.c", "core/t64_state.c", "core/tests/test_dpc_family.c", "core/tests/test_profile_v27.c", "core/tests/test_qrdpq_observer.c", "core/tests/test_qtri_observer.c", "core/tests/test_rdp_family_images.c", "core/tests/test_rdp_family_triangle.c", "core/tests/test_rsp_family_acc.c", "core/tests/test_rsp_family_decode.c", "core/tests/test_state_v27_dpc.c", "core/tests/test_ucode_scan.c", "docs/abi/provisional-profiles.txt", "docs/ci-reviews/LOG.md", "docs/claims/v13.md", "docs/evidence/phase13-bases.txt", "docs/evidence/phase15-carry.md", "docs/profile-limits.md", "docs/spec/api.md", "docs/spec/dpc-pending-cases.md", "docs/spec/profile-membership-sites.txt", "docs/spec/rdp-family-image-cases.md", "docs/spec/rdp-family-triangle-cases.md", "docs/spec/rdp.md", "docs/spec/rdpq-run.md", "docs/spec/rdpq-stream-cases.md", "docs/spec/rsp-corpus-refusals.tsv", "docs/spec/rsp-family-accumulator-cases.md", "docs/spec/rsp-family-decode-cases.md", "docs/spec/rsp-instructions.md", "docs/spec/state-container.md", "docs/spec/triangle-reference.md", "docs/spec/triangle-run.md", "fixtures/manifest.json", "fixtures/qrdpq/qrdpq.S", "fixtures/qrdpq/qrdpq.expected.json", "fixtures/qrdpq/qrdpq.ld", "fixtures/qrdpq/qrdpq.stream.json", "fixtures/qrdpq/qrdpq_checker.py", "fixtures/qrdpq/qrdpq_judge.py", "fixtures/qrdpq/qrdpq_layout.inc", "fixtures/qtri/qtri.S", "fixtures/qtri/qtri.expected.json", "fixtures/qtri/qtri.ld", "fixtures/qtri/qtri_judge.py", "fixtures/qtri/qtri_layout.inc", "fixtures/qtri/qtri_model.py", "host/pump/t64h_pump.h", "runner/CMakeLists.txt", "scripts/build-qrdpq-fixture.sh", "scripts/build-qtri-fixture.sh", "scripts/check-claim-wording.py", "scripts/check-host-title.py", "scripts/check-provisional-profiles.py", "scripts/check-rsp-no-hle.py", "scripts/check-test-inventory.sh", "scripts/list-membership-sites.py", "scripts/p10-mutants.py", "scripts/perf-baseline.py", "scripts/preflight-regexes.txt", "scripts/tests/test_rsp_no_hle.py", "scripts/ucode-scan.py", "scripts/ucode_decode_table.py"]
covered_digest: "v4:sha256:b977f6553c032d76151a99340be09d2d480f9da77fa1b3f238eaa6423740dee1"
behavior_unverified: 0
overrides_applied: 0
human_verification:
  - test: "Confirm the verifier's NON-AUTHORITATIVE verdict 'holds' on 28 judgment-tier prohibitions that the plans left status: unverified (flag: unverified-prohibition, human review recommended). Per plan: 15-01 x3, 15-02 x2, 15-03 x3, 15-04 x2, 15-05 x2, 15-06 x2, 15-07 x2, 15-08 x2, 15-09 x2, 15-10 x2, 15-11 x2, 15-12 x2, 15-13 x2 (statements and evidence in the Prohibitions section)."
    expected: "No prohibition was violated. 22 of the 28 rest on git or tree evidence that this verifier checked; 6 have process clauses (no network fetch, the executor never pushes, no ROM run inside a no-run plan) that the repository cannot show."
    why_human: "ADR-550 D4: a judgment-tier prohibition has no authoritative automated verdict. Under .planning/AUTONOMY.md section 2 and the human_needed prompt disposition, this is a non-blocking confirmation item. It is not a gap, and it does not block the milestone close."
---

# Phase 15: rdpq Command Stream and Close Verification Report

**Phase goal:** The unmodified `rdpq` overlay sends its command stream through DPC to checked pixels, and the milestone closes with bounded claims, a measured cold gate, the carry-ins closed and the new profile ids no longer provisional.
**Verified:** 2026-12-02T20:41:00Z
**Status:** passed, orchestrator disposition per `.planning/AUTONOMY.md` (verifier reported human_needed; zero gaps; the only open item is a confirmation of 28 flagged judgment-tier prohibitions, which is non-blocking under `.planning/AUTONOMY.md`)
**Re-verification:** No. This is the initial verification.

Method: the claims in SUMMARY.md and 15-CLOSE.md were treated as unproven until checked. I checked them in four ways:
- Read the four hosted job logs myself (`gh run view --log --job`) and the Actions jobs API.
- Rebuilt `build/gate` at HEAD 7b0f531 and ran the 34 `phase15`-labelled tests plus the governance and LOG-reading tests.
- Ran the plan lint, the PII scan, the claim-wording check and the provisional-profile check.
- Checked every expectations commit, pinned path and `core/include` change against git history.

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | SC1 / VID-08: on the new profiles, DPC pending START, incremental END after drain and busy status follow the cited description and survive state export and import | ✓ VERIFIED | `docs/spec/dpc-pending-cases.md` (cited rows labelled "cited (secondary)" or "software policy") was committed in 724bcc9, before the code commit ce701d1, and has never been edited since. On all four hosted jobs, 7 `unit.core.dpc.*` and 2 `unit.core.state.v27-dpc.*` names show Passed with 0 failures. The state test (`core/tests/test_state_v27_dpc.c`) exports the machine in each precondition class, imports it into a peer, and checks digest equality, the class predicate and the pixels. It also covers doctored imports. All of these passed again locally at HEAD. |
| 2 | SC2 / VID-09: the unmodified `rdpq` overlay accepts its detached images and NoOp, emits a command stream equal to authored literals, and clears and fills a target to hand-derived pixels with one DP interrupt per SyncFull | ✓ VERIFIED | The guest `fixtures/qrdpq/qrdpq.S` embeds the built `rsp_rdpq.text.bin` and `.data.bin` with `.incbin` and copies the text verbatim. Only the data header and state image are written: the runtime-setup role that CPU-side code normally plays. The local `repo.qrdpq-check -V` showed PASS on: <br>- all 40 RDP buffer words against `qrdpq.stream.json`;<br>- hand-derived anchor rows 0, 8, 23 and 31;<br>- the full 32x32 target;<br>- both guards;<br>- "DP interrupt count" (expected 2 for 2 SyncFulls) and the per-SyncFull MI DP and SP signal rows.<br>The expectation and guest files each have exactly one commit (9f10185, 071c901, 5b8b4a9), and all of them precede the run commit 667c3c9. The 8 counted names passed on all four hosted jobs. |
| 3 | SC3 / VID-10: one RSP-assembled triangle renders and is compared with an independent reference within a stated tolerance, or it is recorded as a regression pin | ✓ VERIFIED | The model is `fixtures/qtri/qtri_model.py` (02476cc). The expected file and the written tolerance are in `docs/spec/triangle-reference.md` (8af1062). Both precede the guest 77011c1 and the run 92ac1b9, and neither file has been edited since. The tier is stated honestly in `docs/spec/triangle-run.md`: "partly independent", "never hardware truth". The local `repo.qtri-check -V` showed:<br>- all packet fields exact except DxLDy (+6 against 8 LSB) and DxMDy (-7 against 9 LSB);<br>- all 16 pixel rows passing;<br>- guards, DP interrupt count and DPC END/CURRENT passing.<br>Fix plan 15-13 changed the core and left the model untouched: expectations 09132d6, then RED test 08c2aab, then fix 7986f84. The 12 counted names passed on all four hosted jobs. Only the flat edge-only case is claimed. |
| 4 | SC4 / VER-08: claims and evidence use the exact wording, label regression pins and software policies, and claim no libdragon software, game, accuracy or hardware compatibility | ✓ VERIFIED | `docs/claims/v13.md` line 7 is exactly `unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest` on its own line. The same wording appears on one line of 15-CLOSE.md (line 104). `python3 -B scripts/check-claim-wording.py` printed `ok (11 records)`, and `--selftest` passed 10 cases, including the control for wording wrapped across lines. On v13.md: no match for the words `accurate`, `compatible` or `supports`; no prose line starts with the project name; the not_claimed lines name libdragon software, games, accuracy and hardware. The Limits section covers `ACTIVE_IMEM_WRITE`, DMA arbitration as software policy, and the unmodelled SP DMA read-back. `repo.claim-wording` and `gov.claims.repo` passed on all four hosted jobs and locally. |
| 5 | SC5a / CARRY-02: the stale audit text, three COST values, HR-01, HR-02 and the Phase 11/12 security records are closed | ✓ VERIFIED | The v1.2 audit lists 4 stale-text rows; `docs/evidence/phase15-carry.md` closes all 4 by line or commit. The three names named in the audit carry COST in their registrations: `runner.cpu-diagnostic` COST 12.42 (TIMEOUT 240), `runner.state-export` COST 6.53 (TIMEOUT 480) and `unit.core.state.import-v26-hostile` COST 6.97. No TIMEOUT line was removed in Phase 15. HR-01: `host/pump/t64h_pump.h:29` names GUEST_COMPLETION, CPU_UNSUPPORTED and HALT. HR-02: `scripts/check-host-title.py:200` adds a missing-script check. `11-SECURITY.md` and `12-SECURITY.md` exist under `.planning/milestones/v1.2-phases/` with `threats_open: 0`, and 63 DEFERRED ids are disclosed as unverified. The tests `harness.phase12-qualification`, `host.pump.*` (8), `repo.host-policy*` and `repo.p12-mutant-anchors` passed on all four hosted jobs. |
| 6 | SC5b / GATE-05: a measured cold `gate-macos` run at the final head takes at most 750 s | ✓ VERIFIED | Actions API, job 143743076274 (run 46959472723, workflow_dispatch, head 7d44064, attempt 1): started 20:06:00Z, completed 20:17:29Z, **689 s**, success. The log shows `Cache not found for input keys: binutils-macOS-ARM64-69d0bfd4...` at 20:06:07Z and `Cache saved with key` at 20:17:21Z. `ci.yml` has only that one cache, so the run was genuinely cold. `[gate] PASS`, `100% tests passed out of 452`. `timeout-minutes: 15` is unchanged and `.github` was not edited in Phase 15. `git diff 00fd12e 7d44064` lists only 3 `.planning` files, so the measured tree is the final code head. |
| 7 | Goal clause: the new profile ids are no longer provisional | ✓ VERIFIED | `docs/abi/provisional-profiles.txt` has zero rows (00fd12e). `check-provisional-profiles.py` prints `PASS (29 registered ids, 4 descriptor 14 ids registered, zero rows)`, its selftest passes, and `repo.provisional-profiles` passed on all four hosted jobs. |
| 8 | Phase constraints: the 39 pinned oracle rows and 13 pinned files are unchanged, `core/include` changed only in the single ABI 1.1 commit, and expectations were committed first | ✓ VERIFIED | The 13 `EXPECTED_CORPUS_PATHS` of `check-rdp-oracle-authority.py` show no diff and no commit since the v1.3 start (7efb343). `fixtures/manifest.json` had 43 entries at 7efb343 and has 73 now; the first 43 entries (which include all 39 pinned rows) are equal element by element. `git log 7efb343..HEAD -- core/include` lists only 8f2a43a, which changes comments, ABI minor 0 to 1 and one `#define T64_STATE_CONTAINER_FORMAT_V3`, with no function or struct change. The milestone lint `lint-plans.py --base 7efb343` found 0 findings. Each of the 10 Phase 15 entries in `docs/evidence/phase13-bases.txt` has exactly one commit in its file history, and that commit precedes the matching feat, fix or run commit. |

**Score:** 8/8 truths verified (0 present but behavior-unverified)

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `docs/claims/v13.md` | three unit-tested blocks, wording line, limits | ✓ VERIFIED | 3 blocks with pass/total 9/9, 8/8 and 12/12, which match the counted names that passed on the hosted runs |
| `docs/spec/dpc-pending-cases.md`, `rdp-family-image-cases.md`, `rdpq-stream-cases.md`, `rsp-family-decode-cases.md`, `rsp-family-accumulator-cases.md`, `triangle-reference.md`, `rdp-family-triangle-cases.md` | expectations before code | ✓ VERIFIED | each file has one commit, and that commit precedes its code |
| `fixtures/qrdpq/*`, `fixtures/qtri/*` | guest, checker or model, expected files, judge | ✓ VERIFIED | used by `unit.core.q{rdpq,tri}.observe` and `repo.q{rdpq,tri}-{check,controls}` |
| `core/t64_rdp.c`, `t64_rdp_raster.c`, `t64_rsp.c`, `t64_internal.h` | family behavior behind the descriptor 14/22/27 predicate | ✓ VERIFIED | `t64_has_dpc_latch_policy` and related predicates; the legacy tests pass |
| `docs/evidence/phase15-carry.md`, `11-SECURITY.md`, `12-SECURITY.md` | CARRY-02 closure | ✓ VERIFIED | see truth 5 |
| `docs/abi/provisional-profiles.txt` | zero rows | ✓ VERIFIED | see truth 7 |

### Key Link Verification

| From | To | Via | Status |
|------|----|-----|--------|
| qrdpq guest | pinned rdpq overlay | `.incbin "rsp_rdpq.text.bin"` from the `t64-ucode` build (no upstream bytes tracked; `git ls-files` lists no rsp_*/libdragon file and no `.bin`/`.z64`) | WIRED |
| observers | judges | CTest fixtures `t64_qrdpq_results` and `t64_qtri_results` feed `repo.*-check` and `repo.*-controls` | WIRED |
| claim blocks | gate | `repo.claim-wording` (`scripts/check-claim-wording.py`, RECORDS includes `docs/claims/v13.md`) and `gov.claims.repo` | WIRED |
| family behavior | earlier ids | `*-legacy*` names (dpc.legacy-unchanged, rdp-family.legacy-refusals and triangle-legacy, rsp-family.decode-legacy and acc-legacy) | WIRED, passing |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| All Phase 15 tests at HEAD | `ctest -L phase15` (build/gate rebuilt at 7b0f531) | 100% of 34 passed | ✓ PASS |
| rdpq stream, pixels, one interrupt per SyncFull | `ctest -R repo.qrdpq-check -V` | every row PASS | ✓ PASS |
| Triangle within the written tolerance | `ctest -R repo.qtri-check -V` | `qtri record PASS`; DxLDy +6/8, DxMDy -7/9 | ✓ PASS |
| Gate tests that read LOG.md still pass after the 15-12 LOG rows | `ctest -R harness.(rsp-evidence-ownership\|phase1[012]-qualification)` | 4/4 passed | ✓ PASS |
| Claim wording | `python3 -B scripts/check-claim-wording.py [--selftest]` | ok (11 records); selftest 10 cases | ✓ PASS |
| Plan lint (close) | `python3 -B scripts/lint-plans.py --phase-dir <phase 15> --close` | `findings=0`, exit 0 | ✓ PASS |
| Milestone plan lint and oracle diff | `lint-plans.py --phase-dir <13> <14> <15> --base 7efb343` | `findings=0` (38 plans; G5 exception for 4) | ✓ PASS |
| PII | `sh scripts/pii-scan.sh --tree` | `tree_files=1744 findings=0` | ✓ PASS |
| Inventory | `ctest -N` | 452 tests | ✓ PASS |

### Hosted Evidence (read by this verifier)

| Run | Event | Head | Job | Window | Duration | Cache | Result |
|-----|-------|------|-----|--------|----------|-------|--------|
| 46957537078 | push | 7d44064 | gate-macos 143735961778 | 19:55:42 to 20:05:25 | 583 s | hit | success, 452/452, `[gate] PASS` |
| 46957537078 | push | 7d44064 | gate-linux 143735962418 | 19:55:42 to 20:00:46 | 304 s | hit | success, 452/452, no compiler warning or error lines |
| 46959472723 | workflow_dispatch | 7d44064 | gate-macos 143743076274 | 20:06:00 to 20:17:29 | **689 s** | **Cache not found** and later saved | success, 452/452 |
| 46959472723 | workflow_dispatch | 7d44064 | gate-linux 143743077010 | 20:06:01 to 20:11:05 | 304 s | hit (Linux) | success, 452/452 |

On every job, each counted name of VID-08 (9), VID-09 (8), VID-10 (12) and VER-08 (2), plus the CARRY-02 names, shows Passed with zero Failed or Timeout lines. The only macOS warnings are 8 `ld: warning: ignoring duplicate libraries` lines (R-7, a known pre-existing issue).

HEAD 7b0f531 differs from 7d44064 only in `.planning` files and 3 lines added to `docs/ci-reviews/LOG.md`. The LOG readers pass locally at HEAD. The push run 46964777582 for HEAD was still in progress when this report was written (gate-linux success, gate-macos running). It is not needed for any truth above.

### Requirements Coverage

| Requirement | Source plans | Status | Evidence |
|-------------|--------------|--------|----------|
| VID-08 | 15-01, 15-05, 15-12 | ✓ SATISFIED | truth 1 |
| VID-09 | 15-02, 15-03, 15-04, 15-05, 15-12 | ✓ SATISFIED | truth 2 |
| VID-10 | 15-06, 15-07, 15-08, 15-09, 15-13, 15-12 | ✓ SATISFIED | truth 3 |
| VER-08 | 15-04, 15-10, 15-12 | ✓ SATISFIED | truth 4 |
| CARRY-02 | 15-10, 15-12 | ✓ SATISFIED | truth 5 |
| GATE-05 | 15-11, 15-12 | ✓ SATISFIED | truth 6 |

No requirement is orphaned: REQUIREMENTS.md maps exactly these six ids to Phase 15.

### Prohibitions (judgment tier, non-authoritative verdicts)

All 28 `must_haves.prohibitions` are `verification: judgment` and `status: unverified`; there is no test-tier entry. Each is flagged **unverified-prohibition: human review recommended**. All 28 verdicts below are mine and NON-AUTHORITATIVE.

| Plan | Prohibition (short) | Verdict | Evidence |
|------|---------------------|---------|----------|
| 15-01 (1) | no core/include edit, no new id or state change, no oracle edit, rdp.md only appended, no edit of existing test_rdp*.c | holds | core/include: only 8f2a43a (Phase 13). No profile file is in the Phase 15 diff. `t64_state.c` diff is a comment only. The rdp.md diff removes 0 lines. The only test_rdp* files touched are new family files. |
| 15-01 (2) | no network fetch beyond oldid 5765; no hardware claim | holds (process clause unobservable) | no hardware claim in v13.md; a past fetch cannot be seen in the repository |
| 15-01 (3) | no expectation edit in a core/*.c commit; seal refresh isolated; executor never pushes | holds | 724bcc9 touches docs only; ce701d1 and seal refresh 75a4edf are separate commits; pushes were the orchestrator's |
| 15-02 (1, 2) | same no-change set; no acceptance on earlier ids; no VID-11 | holds | `unit.core.rdp-family.legacy-refusals` passes; v13 Limits say standard-mode rectangles are refused |
| 15-03 (1) | no rdpq ROM run in the plan; no emulator number in the expectations | holds (no-run clause unobservable) | expectation commits 071c901 and 9f10185 precede the observer (667c3c9) |
| 15-03 (2) | no libdragon CPU-side file; no upstream text | holds | `git ls-files` lists no libdragon or rsp_* file; no upstream copyright string |
| 15-03 (3) | no pinned row or file edit | holds | truth 8 |
| 15-04 (1) | no expectation edit after the expectations commit; no tuning | holds | the five qrdpq expectation files and the guest each have exactly one commit |
| 15-04 (2) | one observer run per ROM (T0) | holds | `unit.core.qrdpq.observe` runs each of the three ROMs once |
| 15-05 (1, 2) | review edits only its record; no push | holds | aea5820 and 42dc2bc touch only `.planning` files |
| 15-06 (1, 2) | appended section only; no VSAR change; no forbidden identifier | holds | rsp-instructions.md removes 0 lines; `check-rsp-no-hle` passes in the gate |
| 15-07 (1, 2) | no rule fitted to a run; no qmix edit; no earlier-id accumulator change | holds | fe124fa precedes c86a9f9; `acc-legacy` passes; no qmix file in the Phase 15 diff |
| 15-08 (1) | no triangle ROM run; no emulator number in the model or expectations | holds (no-run clause unobservable) | 02476cc and 8af1062 precede the guest 77011c1 and the run 92ac1b9 |
| 15-08 (2) | no edit of other fixtures, pinned files or core | holds | 15-08 commits touch only `fixtures/qtri`, the builder, the manifest (appended) and CMake |
| 15-09 (1, 2) | no tolerance widening or model edit; no core edit; one run per ROM | holds | `triangle-reference.md`, `qtri.expected.json` and `qtri_model.py` each have exactly one commit; 92ac1b9 touches no core/*.c |
| 15-10 (1) | no core/include edit or TIMEOUT change; no archived review or VALIDATION edit | holds | no `-...TIMEOUT` line in the Phase 15 diff; the only milestones files touched are the two new SECURITY.md files |
| 15-10 (2) | no libdragon, game, accuracy or compatibility claim; reserved words absent | holds | truth 4 |
| 15-11 (1) | no behavior change or widened limit | holds | 7f7f7a4, 30eca94 and 00fd12e touch perf-baseline.py, docs, a CMake comment and the provisional check only |
| 15-11 (2) | executor does not push, tag or dispatch; no version selection | holds | no tags since phase09-*; the dispatch was by the orchestrator (recorded in F-147) |
| 15-12 (1, 2) | no code edit after the final head; no REQUIREMENTS or ROADMAP edit by the executor | holds | `git diff 00fd12e HEAD` lists `.planning` files and LOG.md only; the REQUIREMENTS edit 28f1d26 is the orchestrator's close step |
| 15-13 (1) | does not stage the uncommitted 15-09 files | holds | 08c2aab's core/CMakeLists.txt hunk is the triangle-edges registration; observer and judge first appear in 92ac1b9 |
| 15-13 (2) | no qtri model, expected or tolerance edit; no edit of existing test_rdp*.c, test_vg_gaps.c, test_carry_pins.c or Phase 7 witnesses | holds | single-commit histories as above; `test_rdp_family_triangle.c` is a new file |

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| (lines added by Phase 15 across 67 non-planning files) | - | TBD/FIXME/XXX/TODO/HACK/placeholder | none found | - |
| `core/tests/test_profile_v27.c` | 438+ | coverage narrowed: on the family, the composite guest's window bytes are compared only up to the first video packet (22f0471) | ℹ️ Info | Disclosed as R-1 in 15-CLOSE.md Limits. The correction was derived by hand, committed before the code, and keeps every other relation. The composite guest's Z triangles draw nothing under the family edge rule. |
| family span rule | - | applies to the Z, shade and texture triangle opcodes, but only edge-only packets are derived | ℹ️ Info | Disclosed as R-2. The claim is limited to the flat edge-only triangle (opcode 0x08). |
| qtri judge output | - | dated "provisional id" wording in pin lines | ℹ️ Info | R-6, accepted dated text |

### Human Verification Required

#### 1. Confirm 28 flagged judgment-tier prohibitions

**Test:** Read the Prohibitions table above and confirm that none of the 28 `unverified` plan prohibitions was violated.
**Expected:** None was violated. 22 rest on git or tree evidence checked here; 6 contain process clauses (no network fetch, the executor never pushes, no ROM run in a no-run plan) that the repository cannot show.
**Why human:** ADR-550 D4 treats a judgment-tier prohibition as non-authoritative until a human resolves it. Under `.planning/AUTONOMY.md` (section 2 and the `human_needed` disposition), the run completes with these flags as a non-blocking, owner-attested item: "complete with 28 flagged prohibitions". No gap lies behind this item.

### Gaps Summary

None. Every roadmap success criterion and all six requirement ids are achieved in the codebase. The evidence is hosted logs read directly, local reruns at HEAD, and git history checks. The status is `human_needed` only because of the flagged judgment-tier prohibitions, the same routing as the Phase 12 precedent. That item is non-blocking under project policy.

Bookkeeping that is left to the orchestrator and is not a gap: the top-level ROADMAP progress line still shows `- [ ] **Phase 15`, while its plan list is ticked and REQUIREMENTS shows all six ids as Complete.

---

_Verified: 2026-12-02T20:41:00Z_
_Verifier: Claude (gsd-verifier)_
