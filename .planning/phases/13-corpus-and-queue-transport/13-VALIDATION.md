---
phase: "13"
slug: "corpus-and-queue-transport"
status: draft
nyquist_compliant: false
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
| (filled by the planner from RESEARCH.md "Phase Requirements to Test Map") | | | | | | | | ❌ W0 | ⬜ pending |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [ ] `PHASE13_TESTS` block in `scripts/check-test-inventory.sh` and the `phase13` label (plan 01)
- [ ] Preflight regex counts and TIMEOUT audit rows for each new name (plan 02 creates the file; every plan appends)
- [ ] `scripts/preflight.sh` and `scripts/lint-plans.py` (plans 01 and 02 run first; until then plans cite the frozen Phase 12 preflight)
- [ ] New test files for every new name (none exists today)

---

## Manual-Only Verifications

All phase behaviors have automated verification. Hosted Linux equality of the six microcode segment digests and the Docker hung-engine heartbeat can only be confirmed by the hosted run; they are recorded as pending until it runs, never as passed.

---

## Validation Sign-Off

- [ ] All tasks have `<automated>` verify or Wave 0 dependencies
- [ ] Sampling continuity: no 3 consecutive tasks without automated verify
- [ ] Wave 0 covers all MISSING references
- [ ] No watch-mode flags
- [ ] Feedback latency < 300 s for cheap checks
- [ ] `nyquist_compliant: true` set in frontmatter

**Approval:** pending
