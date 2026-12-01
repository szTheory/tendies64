---
phase: "13"
slug: "corpus-and-queue-transport"
status: draft
nyquist_compliant: true
wave_0_complete: false
created: "2026-12-01"
---

# Phase 13 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution. The requirement-to-check map with failing directions is in `13-RESEARCH.md` section "Validation Architecture"; the planner copies the per-task rows here when plans exist.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | CTest (`repo.*`, `harness.*`, `unit.core.*`, `installed.*`, `install.*`, `controls.*`), POSIX sh and Python stdlib checkers |
| **Config file** | `core/CMakeLists.txt`, `runner/CMakeLists.txt`, `scripts/check-test-inventory.sh` (`PHASE13_TESTS` block, label `phase13`) |
| **Quick run command** | cheap preflight steps plus `ctest -L phase13 -j1` in a scratch build directory (never the shared `build/`) |
| **Full suite command** | `sh scripts/gate.sh` locally, then the hosted macOS and Linux pair |
| **Estimated runtime** | quick: seconds to a few minutes; full local gate: several minutes; cold hosted macOS must stay at or below 750 s (GATE-05, measured in Phase 15) |

---

## Sampling Rate

- **After every task commit:** the cheap checks for the touched cluster (`repo.planning-readers`, `repo.rsp-no-hle`, `repo.p10-mutant-anchors`, `harness.rdp-oracle-authority`, plan lint of this phase directory)
- **After every plan wave:** the preflight (digest sweep, CTest regex counts, TIMEOUT audit, PII scan) and the selected scratch-clone CTest for the wave
- **Before `/gsd-verify-work`:** full gate and hosted pair green (one rerun of the same head allowed)
- **Max feedback latency:** 300 seconds for cheap checks

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 13-01-1 | 01 | 1 | GATE-03 | T-13-01 | archive and re-points in one commit | cheap | `ctest -R the 11-name selection (installed.consumer.literals, harness.phase10-12-qualification, repo.api07-evaluation, harness.rsp-evidence-ownership, harness.rsp-qualification, repo.sched-k5-anchors, repo.p10-mutant-anchors, repo.rsp-no-hle, harness.rdp-oracle-authority)` | ❌ W0 | ⬜ pending |
| 13-01-2 | 01 | 1 | GATE-03 | T-13-02 | reader lint rejects five seeded styles | cheap | `ctest -R '^repo\.planning-readers$'; sh scripts/check-test-inventory.sh --preset gate` | ❌ W0 | ⬜ pending |
| 13-01-3 | 01 | 1 | GATE-03 | T-13-03 | full gate with only Phase 13 under phases | long | `sh scripts/gate.sh; GSD lookup of Phase 12 (informational, always exits 0)` | ❌ W0 | ⬜ pending |
| 13-02-1 | 02 | 2 | GATE-06 | T-13-05 | lint accepts only the recorded never-cut exception | cheap | `python3 -B scripts/lint-plans.py --phase-dir <phase dir> (G5 exception used: 4 plans)` | ❌ W0 | ⬜ pending |
| 13-02-2 | 02 | 2 | GATE-06 | T-13-05, T-13-06 | five seeded violations, clean, requirements-partial and PENDING-and-completed controls, G5 accept and four G5 refuse controls | cheap | `ctest -R '^repo\.plan-lint-selftest$'; lint --selftest prints 13 case lines` | ❌ W0 | ⬜ pending |
| 13-02-3 | 02 | 2 | GATE-06 | T-13-04, T-13-07 | bounded external calls, SKIP never ok | medium | `sh scripts/preflight.sh --no-replay --phase-dir <phase dir>; bounded-run.py exits 124` | ❌ W0 | ⬜ pending |
| 13-02-4 | 02 | 2 | GATE-06 | T-13-04 | stub docker gives SKIP; default bound 15 | cheap | `ctest -R '^repo\.preflight-selftest$'; grep PF_DOCKER_BOUND=15` | ❌ W0 | ⬜ pending |
| 13-03-1 | 03 | 3 | GATE-04 | T-13-08 | bounded selftest, 18 ctest processes, six controls kept | medium | `sh scripts/check-test-inventory.sh --selftest (last line ctest_processes=18)` | ❌ W0 | ⬜ pending |
| 13-03-2 | 03 | 3 | CARRY-01 | T-13-09 | spec-derived carry tests with wrong-value controls | cheap | `ctest -R '^unit\.core\.carry\.'` | ❌ W0 | ⬜ pending |
| 13-03-3 | 03 | 3 | CARRY-01 | T-13-10 | six mutant rows with unique anchors | cheap | `python3 -B scripts/p10-mutants.py --check-anchors; ctest -R '^repo\.p10-mutant-anchors$'` | ❌ W0 | ⬜ pending |
| 13-03-4 | 03 | 3 | CARRY-01 | T-13-10 | each mutant killed by its named case | long | `python3 -B scripts/p10-mutants.py --run carry-* --no-controls (six KILLED)` | ❌ W0 | ⬜ pending |
| 13-04-1 | 04 | 4 | UCODE-01 | T-13-12, T-13-13, T-13-14 | staged whole-set verify, own message per deviation, mirror only after transport failure | cheap | `sh scripts/build-ucode.sh --selftest; --fetch; --verify` | ❌ W0 | ⬜ pending |
| 13-04-2 | 04 | 4 | UCODE-01 | T-13-12 | 14 appended rows, pinned rows untouched | cheap | `ctest -R harness.rdp-oracle-authority and gov.manifest.*; --check-manifest` | ❌ W0 | ⬜ pending |
| 13-04-3 | 04 | 4 | UCODE-01 | T-13-15, T-13-16 | no upstream bytes tracked, target t64-ucode in ALL | cheap | `ctest -R '^repo\.ucode-(fetch-selftest\|admission)$'; --check-tracked; pii-scan --tree` | ❌ W0 | ⬜ pending |
| 13-05-1 | 05 | 5 | UCODE-02 | T-13-17, T-13-18 | three microcodes build to the pinned digests | medium | `sh scripts/build-ucode.sh --build && --qualify` | ❌ W0 | ⬜ pending |
| 13-05-2 | 05 | 5 | UCODE-02 | T-13-20 | 4 KiB and kernel-prefix checks with controls | cheap | `sh scripts/build-ucode.sh --selftest-build` | ❌ W0 | ⬜ pending |
| 13-05-3 | 05 | 5 | UCODE-02 | T-13-19 | six segment rows compared with the builder | cheap | `ctest -R '^(repo\.ucode-\|harness\.rdp-oracle-authority)'; --check-tracked` | ❌ W0 | ⬜ pending |
| 13-05-4 | 05 | 5 | UCODE-02 | T-13-17 | o32 probe words equal hand arithmetic; n32 header refused | cheap | `sh scripts/build-ucode.sh --selftest-build; preflight ucode-linux-preprocess (SKIP allowed); Linux equality PENDING hosted` | ❌ W0 | ⬜ pending |
| 13-06-1 | 06 | 6 | UCODE-03 | T-13-22 | authored table classifies all 1944 words | cheap | `python3 -B scripts/ucode-scan.py --extract && --classify` | ❌ W0 | ⬜ pending |
| 13-06-2 | 06 | 6 | UCODE-03 | T-13-22, T-13-23 | table equals core probe; controls fail for their own reasons | cheap | `ctest -R '^(repo\.ucode-scan-extract\|unit\.core\.ucode\.probe\|repo\.ucode-refusal-scan\|repo\.ucode-scan-selftest)$'` | ❌ W0 | ⬜ pending |
| 13-06-3 | 06 | 6 | UCODE-03 | T-13-21, T-13-23 | ledger has no raw words; open plus cut rows equal probe refusals | cheap | `ctest -R '^repo\.ucode-refusal-scan$'; pii-scan --tree` | ❌ W0 | ⬜ pending |
| 13-06-4 | 06 | 6 | UCODE-03 | T-13-24 | VADPCM cut in writing, Phase 15 reservation recorded | cheap | `grep AUD-06 REQUIREMENTS.md ROADMAP.md; lint; preflight` | ❌ W0 | ⬜ pending |
| 13-07-1 | 07 | 7 | API-08 | T-13-26 | scratch ABI 1.1 seed reproduces the eight failing names (RED) | long | `sh scripts/abi11-scratch-seed.sh build/13-seed/probe; ctest on the eight names` | ❌ W0 | ⬜ pending |
| 13-07-2 | 07 | 7 | API-08 | T-13-25 | qualifier tests use scratch records only, doctored record still fails | medium | `ctest -R '^harness\.phase1[12]-qualification$' at 1.0 and on the seed` | ❌ W0 | ⬜ pending |
| 13-07-3 | 07 | 7 | API-08 | T-13-25 | explicit major-0 request, no minor dependence | medium | `ctest -R '^(unit\.core\.api\.\|installed\.controls\.\|installed\.consumer\.ops-handshake)' at 1.0 and on the seed` | ❌ W0 | ⬜ pending |
| 13-08-1 | 08 | 8 | CORE-07 | T-13-29 | sweep compares si-v2 ids, slice pinned by name, 0 differences | long | `python3 -B scripts/digest-sweep.py --selftest and --base <recorded> --head WORKTREE` | ❌ W0 | ⬜ pending |
| 13-08-2 | 08 | 8 | API-08 | T-13-28 | 1.0-header consumer, hash check, negative control | medium | `ctest -R '^install\.abi-1\.0-consumer$'; shasum -c tests/abi-1.0/header.sha256` | ❌ W0 | ⬜ pending |
| 13-08-3 | 08 | 8 | CORE-07 | T-13-30, T-13-31 | exact-tuple v27 predicates, provisional list check | cheap | `ctest -R '^(unit\.core\.profile\.v27-predicates\|repo\.provisional-profiles\|repo\.si-membership-sites)$'` | ❌ W0 | ⬜ pending |
| 13-08-4 | 08 | 8 | CORE-07 | T-13-29 | preflight runs the digest sweep | long | `sh scripts/preflight.sh --no-replay --phase-dir <phase dir>` | ❌ W0 | ⬜ pending |
| 13-09-1 | 09 | 9 | CORE-07 | T-13-33, T-13-36 | four ids registered as si-v2 copies, equal output bytes | medium | `ctest -R '^(unit\.core\.profile\.v2[67]|repo\.si-membership-sites)'; digest sweep with four --head-extra-id; membership list regenerated` | ❌ W0 | ⬜ pending |
| 13-09-2 | 09 | 9 | API-08 | T-13-32, T-13-35 | header, package and record staged in documented order | medium | `ctest -R '^(repo\.abi\|repo\.stale\|unit\.core\.api\.\|install\.abi-1\.0-consumer)'; check-stale-freeze-text.sh` | ❌ W0 | ⬜ pending |
| 13-09-3 | 09 | 9 | API-08 | T-13-34 | written exception and provisional rows | cheap | `ctest -R '^(repo\.provisional-profiles\|repo\.docs)'; pii-scan --tree` | ❌ W0 | ⬜ pending |
| 13-09-4 | 09 | 9 | API-08 | T-13-32 | scratch-clone proof then one coupled commit | long | `sh scripts/gate.sh in a history clone and in the shared tree; HEAD holds five anchor files` | ❌ W0 | ⬜ pending |
| 13-10-1 | 10 | 10 | CORE-07 | T-13-37, T-13-38 | two members hashed, exported, imported under range rules; z-image widened for v27 only | medium | `ctest -R '^(unit\.core\.(digest\.v27-completeness\|state\.v27-(hostile-import\|zimage))\|repo\.rsp-no-hle\|repo\.si-membership-sites)$' (5 names; three rdp seal digests refreshed in the same commit); digest sweep` | ❌ W0 | ⬜ pending |
| 13-10-2 | 10 | 10 | CORE-07 | T-13-38, T-13-40 | strip differential, identity, 29-id matrix, round trip | medium | `ctest -R '^unit\.core\.(digest\|profile\|state)\.'` | ❌ W0 | ⬜ pending |
| 13-10-3 | 10 | 10 | CORE-07 | T-13-38 | six omit-member mutants killed; field-use audit | long | `p10-mutants.py --run state27-*; ctest -R harness.state-field-use-audit` | ❌ W0 | ⬜ pending |
| 13-10-4 | 10 | 10 | CORE-07 | T-13-39 | container V3 decoder, runner pairing, member re-check table | medium | `ctest -R v27 and repo.docs; sh scripts/preflight.sh --no-replay --phase-dir <phase dir>` | ❌ W0 | ⬜ pending |
| 13-11-1 | 11 | 11 | RSP-06 | T-13-42, T-13-44 | expectations committed first; tests RED for the intended reason | cheap | `git log order check; RED captured (not a pass gate)` | ❌ W0 | ⬜ pending |
| 13-11-2 | 11 | 11 | RSP-06 | T-13-41 | new behavior only behind t64_has_rsp_resume_policy | medium | `ctest -R '^unit\.core\.(rsp\|sp)\.'; git diff on test_rsp_control.c empty` | ❌ W0 | ⬜ pending |
| 13-11-3 | 11 | 11 | RSP-06 | T-13-43 | seal refreshed with mutation control, one slice commit | cheap | `ctest -R '^(repo\.rsp-no-hle\|repo\.si-membership-sites\|repo\.p10-mutant-anchors\|harness\.rdp-oracle-authority\|harness\.state-field-use-audit\|unit\.core\.rsp\.(break-resume\|sp-pc-discard\|status-mask\|resume-legacy))$'` | ❌ W0 | ⬜ pending |
| 13-11-4 | 11 | 11 | RSP-06 | T-13-42 | spec labels cited versus software policy; ledger rows closed | cheap | `ctest -R '^(repo\.docs\|repo\.ucode-refusal-scan)$'; preflight` | ❌ W0 | ⬜ pending |
| 13-12-1 | 12 | 12 | RSP-07 | T-13-48 | exclusion written in four places, expectations committed first | cheap | `grep ACTIVE_IMEM_WRITE REQUIREMENTS.md ROADMAP.md docs/profile-limits.md; lint` | ❌ W0 | ⬜ pending |
| 13-12-2 | 12 | 12 | RSP-07 | T-13-46 | tests A-G RED for the intended reason, legacy case green | cheap | `ctest -R '^unit\.core\.rsp\.dma-beat\.legacy-unchanged$'; RED captured` | ❌ W0 | ⬜ pending |
| 13-12-3 | 12 | 12 | RSP-07 | T-13-45, T-13-47 | arbitration behind t64_has_rsp_dma_beat_policy; no wedge; stall is not a refusal | medium | `ctest -R '^(unit\.core\.(rsp\|sp)\.\|runner\.rsp\|harness\.rsp)'` | ❌ W0 | ⬜ pending |
| 13-12-4 | 12 | 12 | RSP-07 | T-13-49 | seals refreshed with mutation control; one commit | medium | `ctest -R the cheap guards and '^unit\.core\.rsp\.dma-beat\.'; preflight` | ❌ W0 | ⬜ pending |
| 13-13-1 | 13 | 13 | UCODE-01 | T-13-50 | scratch clone cheap review set | cheap | `scratch clone: planning-readers, lint and preflight selftests, p10 anchors` | ❌ W0 | ⬜ pending |
| 13-13-2 | 13 | 13 | UCODE-02 | T-13-51 | corpus rights, pinned inputs and rows reviewed independently | cheap | `scratch clone: build-ucode.sh --selftest, --check-tracked, --check-manifest, pii-scan` | ❌ W0 | ⬜ pending |
| 13-13-3 | 13 | 13 | UCODE-03 | T-13-50 | carry mutants and G5 exception re-run | long | `scratch clone p10-mutants.py --run carry-* ; lint with G5 line` | ❌ W0 | ⬜ pending |
| 13-13-4 | 13 | 13 | GATE-04 | T-13-52 | hosted items listed PENDING for the orchestrator | cheap | `grep PENDING review record; pii-scan --tree` | ❌ W0 | ⬜ pending |
| 13-14-1 | 14 | 14 | RSP-08 | T-13-53, T-13-54 | oracle and expectations committed alone before any run | cheap | `python3 -B fixtures/qtrace/qtrace_oracle.py --selftest` | ❌ W0 | ⬜ pending |
| 13-14-2 | 14 | 14 | RSP-08 | T-13-55, T-13-54 | authored guest and builder, symbol cross-check, no run | medium | `sh scripts/build-qtrace-fixture.sh --build` | ❌ W0 | ⬜ pending |
| 13-14-3 | 14 | 14 | RSP-08 | T-13-56 | three build-only rows after the source commit | cheap | `ctest -R '^(repo\.qtrace-(oracle-selftest\|qualify)\|harness\.rdp-oracle-authority\|gov\.manifest\.(repo\|require-fixtures))$'` (five names matched; ctest -N shows 3 at HEAD) [HEAD=3 EXPECT==5] | ❌ W0 | ⬜ pending |
| 13-14-4 | 14 | 14 | RSP-08 | T-13-53 | expectations commit recorded and unchanged | cheap | `git merge-base --is-ancestor; git diff empty on the oracle files; preflight` | ❌ W0 | ⬜ pending |
| 13-15-1 | 15 | 15 | RSP-08 | T-13-57, T-13-60 | earlier id stops at 0x014 (RED); oracle judges independent samples | medium | `observer on si-v2-s32k then oracle --check (FAIL recorded)` | ❌ W0 | ⬜ pending |
| 13-15-2 | 15 | 15 | RSP-08 | T-13-58 | two cycles, sweep and coverage on the new family | medium | `ctest -R '^(unit\.core\.qtrace\.observe\|repo\.qtrace-check)$'` | ❌ W0 | ⬜ pending |
| 13-15-3 | 15 | 15 | RSP-08 | T-13-57 | wrong-overlay control fails, single flush loses a write, pins labelled | medium | `ctest -R '^(unit\.core\.qtrace\.observe\|repo\.qtrace-(check\|controls))$'` | ❌ W0 | ⬜ pending |
| 13-15-4 | 15 | 15 | RSP-08 | T-13-59 | observed ledger rows; claim wording; one commit | medium | `sh scripts/preflight.sh --no-replay --phase-dir <phase dir>; pii-scan --tree; lint` | ❌ W0 | ⬜ pending |
| 13-16-1 | 16 | 16 | API-08 | T-13-61 | full gate in a history clone | long | `sh scripts/gate.sh in the review clone` | ❌ W0 | ⬜ pending |
| 13-16-2 | 16 | 16 | API-08 | T-13-61, T-13-63 | one coupled core/include commit; provisional list equals registry; sweep 0 | long | `git log core/include since base (1 commit); check-provisional-profiles.py --check; sweep` | ❌ W0 | ⬜ pending |
| 13-16-3 | 16 | 16 | RSP-08 | T-13-62, T-13-64 | expectations precede first runs; pins labelled; no upstream text | long | `ctest -R rsp, qtrace names in the clone; build-ucode.sh --check-tracked` | ❌ W0 | ⬜ pending |
| 13-16-4 | 16 | 16 | RSP-08 | T-13-65 | lint --close accepts the phase; hosted items PENDING | cheap | `python3 -B scripts/lint-plans.py --phase-dir <phase dir> --close; pii-scan --tree` | ❌ W0 | ⬜ pending |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [ ] `PHASE13_TESTS` block in `scripts/check-test-inventory.sh` and the `phase13` label (plan 01)
- [ ] Preflight regex counts and TIMEOUT audit rows for each new name (plan 02 creates the file; every plan appends)
- [ ] `scripts/preflight.sh` and `scripts/lint-plans.py` (plans 01 and 02 run first; until then plans cite the frozen Phase 12 preflight)
- [ ] New test files for every new name (none exists today)

---

## Manual-Only Verifications

All phase behaviors have automated verification. Hosted Linux equality of the six microcode segment digests and the Docker hung-engine heartbeat can only be confirmed by the hosted run; they are recorded as pending until it runs, never as passed. GATE-04 (hosted after-timings) and UCODE-02 (Linux digest equality) are therefore PARTIAL after plans 13-03, 13-05 and 13-13 (they are reported under requirements-partial, not requirements-completed) and close only with plan 13-16's post-push record.

---

## Validation Sign-Off

- [ ] All tasks have `<automated>` verify or Wave 0 dependencies
- [ ] Sampling continuity: no 3 consecutive tasks without automated verify
- [ ] Wave 0 covers all MISSING references
- [ ] No watch-mode flags
- [ ] Feedback latency < 300 s for cheap checks
- [ ] `nyquist_compliant: true` set in frontmatter

**Approval:** pending
