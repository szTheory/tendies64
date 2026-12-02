---
phase: "14"
slug: "mixer-to-the-audio-interface"
status: draft
nyquist_compliant: true
wave_0_complete: false
created: "2026-12-02"
---

# Phase 14 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution. The requirement-to-check map with failing directions is in `14-RESEARCH.md` section "Validation Architecture"; the per-task `<automated>` and `<fails_when>` pairs are in the plans.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | CTest (`repo.*`, `harness.*`, `unit.core.*`), POSIX sh and Python stdlib checkers |
| **Config file** | `core/CMakeLists.txt`, `scripts/preflight-regexes.txt`, `scripts/check-test-inventory.sh` (`PHASE14_TESTS` block, label `phase14`) |
| **Quick run command** | `ctest --test-dir <scratch build> -R '<new names>'` plus `python3 -B fixtures/qmix/qmix_model.py --selftest` |
| **Full suite command** | `sh scripts/gate.sh` locally, then the hosted macOS and Linux pair (authoritative) |
| **Estimated runtime** | quick: seconds; full local gate: several minutes at load 8 or below |

---

## Requirement to Check Map

| Req | Behavior | Check | First committed expectation |
|-----|----------|-------|-----------------------------|
| AUD-05 | start interrupt cases, seals, membership | `unit.core.ai.start-interrupt.*`, `repo.rsp-no-hle`, `repo.si-membership-sites` | `docs/spec/audio-start-interrupt-cases.md` (14-01 T1) |
| AUD-04 | model selftest, ROM qualify, observe, judge, controls | `repo.qmix-model-selftest`, `repo.qmix-qualify`, `unit.core.qmix.observe`, `repo.qmix-check`, `repo.qmix-controls` | `qmix_model.py`, `qmix.expected.json`, `audio-mixer-cases.md` (14-02 T1) |
| VER-07 | split versus whole, in-flight export/import, doctored blob, mutants | `unit.core.state.v27-microcode.*`, `scripts/p10-mutants.py` rows | invariants and cut classes (14-05 T1) |
| PERF-01 | pins-gated report, one profile, no gate test | `scripts/perf-baseline.py --self-check` | pin table citing committed lines (14-06) |
| Cross | digest sweep, inventory, oracle authority | `scripts/digest-sweep.py`, `harness.rdp-oracle-authority`, inventory selftest | existing |

## Sampling Rate

- **Per task commit:** the quick command for touched names, the lint selftest and `sh scripts/pii-scan.sh --tree`.
- **Per plan close:** `sh scripts/preflight.sh --no-replay --base HEAD`.
- **Phase gate:** hosted `gate-linux` and `gate-macos` green for the closing head, read from the job logs; AUD-04, AUD-05 and VER-07 stay partial until `14-CLOSE.md` marks them CLOSED.

## Wave 0 Gaps

- [ ] `core/tests/test_ai_start_interrupt.c` — AUD-05
- [ ] `fixtures/qmix/` model, expected file, layout include, guest, judge — AUD-04
- [ ] `scripts/build-qmix-fixture.sh` and manifest rows — AUD-04
- [ ] `core/tests/test_qmix_observer.c` — AUD-04
- [ ] `core/tests/test_state_v27_microcode.c` and two mutant rows — VER-07
- [ ] `scripts/perf-baseline.py` — PERF-01

## Host rules

Wait up to 30 minutes for load of 8 or below before wall-capped runs; never widen a limit; record rather than force; at most two qualification attempts.
