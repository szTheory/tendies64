---
phase: "15"
slug: "rdpq-command-stream-and-close"
status: draft
nyquist_compliant: true
wave_0_complete: false
created: "2026-12-02"
---

# Phase 15 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution. The requirement-to-check map with failing directions is in `15-RESEARCH.md` section "Validation Architecture"; the per-task `<automated>` and `<fails_when>` pairs are in the plans. Standing rules S1 to S17 are in `15-01-PLAN.md`.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | CTest (`repo.*`, `harness.*`, `unit.core.*`), POSIX sh and Python stdlib checkers and models |
| **Config file** | `core/CMakeLists.txt`, `runner/CMakeLists.txt`, `scripts/preflight-regexes.txt`, `scripts/check-test-inventory.sh` (`PHASE15_TESTS` block, label `phase15`) |
| **Quick run command** | `ctest --test-dir build/gate --no-tests=error -R '<new names>'` plus the selftests `fixtures/qrdpq/qrdpq_checker.py --selftest`, `fixtures/qtri/qtri_model.py --selftest`, `scripts/check-claim-wording.py --selftest` |
| **Full suite command** | `sh scripts/gate.sh` locally under `caffeinate -s -i`, then the hosted macOS and Linux pair of the final head (authoritative), then the cold `gate-macos` dispatch (GATE-05) |
| **Estimated runtime** | quick: seconds; full local gate: several minutes at load 8 or below; all new names: at most 60 hosted macOS seconds in total |

---

## Requirement to Check Map

| Req | Behavior | Check | First committed expectation |
|-----|----------|-------|-----------------------------|
| VID-08 | DPC latch, pending START, incremental END, busy until SyncFull, refused writes, legacy unchanged, state 27 cut export and doctored import | `unit.core.dpc.*` (7), `unit.core.state.v27-dpc.*` (2), `repo.rsp-no-hle`, `repo.si-membership-sites`, three `vid08-*` mutants | `docs/spec/dpc-pending-cases.md` (15-01 T1, '- VID-08 DPC expectations commit:') |
| VID-09 (RDP) | detached colour image, NoOp, one DP interrupt per SyncFull, legacy refusals, importer widening | `unit.core.rdp-family.*` (4), `unit.core.state.v27-detached-colour`, two `vid09-*` mutants | `docs/spec/rdp-family-image-cases.md` (15-02 T1) |
| VID-09 (rdpq) | checker selftest, ROM identity, stream words, pixels, interrupts, DPC rows, controls, observed ledger rows | `repo.qrdpq-checker-selftest`, `repo.qrdpq-qualify`, `unit.core.qrdpq.observe`, `repo.qrdpq-check`, `repo.qrdpq-controls`, `repo.ucode-refusal-scan` | `qrdpq_checker.py` and layout (commit A), `qrdpq.stream.json`, `qrdpq.expected.json`, `rdpq-stream-cases.md` (commit B, 15-03 T1) |
| VID-10 | destination bits, LDV element 4, VSAR raw slices, 48-bit accumulator rule, 28 rows closed, triangle words within tolerance, exact pixels, family edge rule (fix 15-13), controls | `unit.core.rsp-family.*` (6, or 5 if the rule spilled), `unit.core.rdp-family.triangle-*` (3, fix 15-13), `repo.qtri-model-selftest`, `repo.qtri-qualify`, `unit.core.qtri.observe`, `repo.qtri-check`, `repo.qtri-controls`, `vid10-*` mutants | `rsp-family-decode-cases.md` (15-06 T1), `rsp-family-accumulator-cases.md` (15-07 T1), `qtri_model.py` and `triangle-reference.md` with the tolerance (15-08 T1) |
| VER-08 | claim wording on one line in every run record, no forbidden phrase, claim blocks, limits | `repo.claim-wording`, `gov.claims.repo` | decision 6 wording and limits; checker selftest cases (15-10 T4) |
| CARRY-02 | three COST values, HR-01, HR-02, two security records (table-driven by threat class; every class and every critical or high id spot-verified with file and line, at least min(2, ids) per plan; the rest DEFERRED with a reason, never verified), stale rows re-verified | COST properties via `ctest --show-only=json-v1`, `scripts/check-host-title.py --selftest`, `harness.phase12-qualification`, verdict and sampling-rule lines, every archived id present in its record | `docs/evidence/phase15-carry.md` (15-10) |
| GATE-05 | cold `gate-macos` job of the final head at most 750 s | hosted job duration plus the 'Cache not found for input keys: binutils-macOS-ARM64-' line, read in 15-12 | `15-FINAL-HEAD.md` (15-11 T3) |
| Cross | digest sweep with the four si-v3 ids, seals, inventory, oracle authority, corpus bytes, PII | `scripts/digest-sweep.py`, `repo.rsp-no-hle`, `sh scripts/check-test-inventory.sh --preset gate`, `harness.rdp-oracle-authority`, `sh scripts/build-ucode.sh --check-tracked`, `sh scripts/pii-scan.sh --tree` | existing |

## Planned counts

| After plan | New names | Inventory total (planned path) | Manifest entries |
|------------|-----------|--------------------------------|------------------|
| base | - | 418 | 69 |
| 15-01 | 9 | 427 | 69 |
| 15-02 | 5 | 432 | 69 |
| 15-03 | 2 | 434 | 71 |
| 15-04 | 3 | 437 | 71 |
| 15-06 | 3 | 440 | 71 |
| 15-07 | 3 (2 if spilled) | 443 | 71 |
| 15-08 | 2 | 445 | 73 |
| 15-13 (fix) | 3 | 448 | 73 |
| 15-09 (resumed) | 3 | 451 | 73 |
| 15-10 | 1 | 452 | 73 |
| 15-05, 15-11, 15-12 | 0 | unchanged | unchanged |

Count gates are relative to `build/15-NN/count-before.txt`, never to these planned totals; a VID-10 cut removes 15-06 to 15-09's names and rows.

## Sampling Rate

- **Per task commit:** the quick command for touched names, `python3 -B scripts/lint-plans.py --phase-dir .planning/phases/15-rdpq-command-stream-and-close` and `sh scripts/pii-scan.sh --tree`.
- **Per plan close:** `sh scripts/preflight.sh --no-replay --phase-dir .planning/phases/15-rdpq-command-stream-and-close` after the plan's own first commit, the digest sweep with the four si-v3 ids, `sh scripts/build-ucode.sh --check-tracked`.
- **Reviews:** 15-05 (plans 15-01 to 15-04, first GATE-05 projection) and 15-12 (plans 15-06 to 15-11) in history-keeping scratch clones with the full gate.
- **Phase gate:** hosted `gate-linux` and `gate-macos` green for the final head, read from the job logs, plus the cold `gate-macos` dispatch at or below 750 s; every id stays under requirements-partial until `15-CLOSE.md` marks it CLOSED.
- **Close step (orchestrator only):** after plan 15-12 the orchestrator moves each CLOSED id from requirements-partial to requirements-completed in the owning SUMMARYs, then runs `python3 -B scripts/lint-plans.py --phase-dir .planning/phases/15-rdpq-command-stream-and-close --close`; executors run only the plain lint, because `--close` cannot pass before that move.

## Wave 0 Gaps

- [ ] `docs/spec/dpc-pending-cases.md`, `core/tests/test_dpc_family.c` — VID-08
- [ ] `docs/spec/rdp-family-image-cases.md`, `core/tests/test_rdp_family_images.c` — VID-09
- [ ] `fixtures/qrdpq/` layout, checker, literal files, guest, judge; `scripts/build-qrdpq-fixture.sh`; `core/tests/test_qrdpq_observer.c` — VID-09
- [ ] `docs/spec/rsp-family-decode-cases.md`, `core/tests/test_rsp_family_decode.c` — VID-10
- [ ] `docs/spec/rsp-family-accumulator-cases.md`, `core/tests/test_rsp_family_acc.c` — VID-10
- [ ] `fixtures/qtri/` layout, model, expected file, guest, judge; `docs/spec/triangle-reference.md`; `scripts/build-qtri-fixture.sh`; `core/tests/test_qtri_observer.c` — VID-10
- [ ] `docs/spec/rdp-family-triangle-cases.md`, `core/tests/test_rdp_family_triangle.c` — VID-10 fix 15-13
- [ ] `scripts/check-claim-wording.py`, `docs/claims/v13.md` — VER-08
- [ ] `docs/evidence/phase15-carry.md`, `11-SECURITY.md`, `12-SECURITY.md` — CARRY-02
- [ ] `15-FINAL-HEAD.md`, `15-CLOSE.md` — GATE-05 and the close

## Host rules

Wait up to 30 minutes for load of 8 or below before wall-capped runs; wrap long native runs in `caffeinate -s -i`; run the mutant driver only on a clean tree after committing; never widen a limit (TIMEOUT, `timeout-minutes: 15`, 750 s, load 8); record rather than force; at most two qualification attempts. Hosted runs, cache deletion and the cold dispatch are ORCHESTRATOR-ONLY.
