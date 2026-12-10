---
phase: "18"
slug: "qualification-and-claim-boundaries"
# status lifecycle: draft (seeded by plan-phase) → validated (set by validate-phase §6)
# audit-milestone §5.5 distinguishes NOT-VALIDATED (draft) from PARTIAL (validated + nyquist_compliant: false) (#2117)
status: draft
nyquist_compliant: false
wave_0_complete: false
created: "2026-12-10"
---

# Phase 18 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | CTest (CMake) + Python stdlib harnesses |
| **Config file** | `CMakePresets.json` (`gate`, `asan`); CTest registrations in `runner/CMakeLists.txt` |
| **Quick run command** | `ctest --test-dir build/gate -j4 -R '^(unit\.classify|runner\.real-run-v1|runner\.phase17-observe|unit\.core\.phase17-admission|controls\.real\.(empty-halt|empty-bound|wrong-transcript|unsupported-opcode|output-overflow|identity-mismatch))$'` |
| **Full suite command** | `sh scripts/gate.sh` (454/454 at the Phase 17 verification head) |
| **Estimated runtime** | ~120 seconds quick; full gate measured per run |

---

## Sampling Rate

- **After every task commit:** Run the relevant unit/repo check (`runner.real-run-v1`, `unit.classify`, `gov.claims.repo`, `repo.claim-wording`) plus the new receipt checker self-test.
- **After every plan wave:** Independent review in a scratch clone (`git archive`), then the named gate subset.
- **Before `/gsd-verify-work`:** Full suite green; 29-ID sweep before/after exit 0; sanitizer subset green; hosted main green.
- **Max feedback latency:** 120 seconds for the quick subset; the full gate is a phase gate, not a per-task loop.

---

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 18-01-01 | 01 | 1 | QUAL-01 | T-18-01 / — | Every control reaches its intended class and none passes | integration | `python3 -B runner/tests/test_phase17_controls.py --lifecycle-only --evidence-dir build/phase17/local/evidence/phase18` | ✅ script; ❌ guest-bound mode | ⬜ pending |
| 18-01-02 | 01 | 1 | QUAL-01 | T-18-01 | A supervisor-level guest-bound timeout is classified `timeout`, not `pass` | unit/integration | `ctest --test-dir build/gate -j4 -R '^runner\.real-run-v1$'` | ✅ (extend cases) | ⬜ pending |
| 18-02-01 | 02 | 2 | EVID-01 | T-18-04 | Receipt binds every required identity, argv, bound, observation and hosted ID | schema/integration | `python3 -B scripts/check-phase18-receipt.py docs/evidence/phase18-qualification.json` | ❌ Wave 0 | ⬜ pending |
| 18-02-02 | 02 | 2 | EVID-01 | T-18-01 | Report wire accepts the long-form qualifying bound and rejects malformed/oversized reports | unit | `ctest --test-dir build/gate -j4 -R '^(unit\.classify|runner\.real-run-v1)$'` | ✅ (extend cases) | ⬜ pending |
| 18-03-01 | 03 | 3 | QUAL-02 | T-18-05 | All 29 prior profile IDs keep pinned identity and digest behavior before/after | integration | `python3 -B scripts/digest-sweep.py --base 00fd12eabc26a86b1166d5126ff9a836f43cbf53 --head <commit> --portable-out docs/evidence/phase18-prior-sweep-before.json` | ✅ driver; ❌ portable-out option | ⬜ pending |
| 18-03-02 | 03 | 3 | QUAL-02 | T-18-05 | Changed core/admission/parser/runner paths are clean under ASan/UBSan | sanitizer | `ctest --test-dir build/asan-phase17 -j4 -R '^(unit\.classify|runner\.real-run-v1|runner\.phase17-observe|unit\.core\.phase17-admission|controls\.real\..*)$'` | ❌ Wave 0 (configure lane) | ⬜ pending |
| 18-04-01 | 04 | 4 | QUAL-02 | T-18-06 | Cheap entry checks and Linux `act` parse/wiring precede hosted CI | CI local | `sh scripts/preflight.sh --phase-dir .planning/phases/18-qualification-and-claim-boundaries` and `act -l` / `act -n` | ✅ tools; ❌ explicit act step | ⬜ pending |
| 18-04-02 | 04 | 4 | QUAL-02 | T-18-06 | Hosted main is green and the cold macOS gate is ≤750 s on the final head | hosted | `gh run view <id>` plus the `docs/ci-reviews/LOG.md` Runs row | ❌ Wave 0 (produce run) | ⬜ pending |
| 18-05-01 | 05 | 5 | CLAIM-01 | T-18-07 | R-1/R-2 and the new profile limits are present and reserved words stay out | repo/doc check | `ctest --test-dir build/gate -j4 -R '^(gov\.claims\.repo|repo\.claim-wording)$'` plus the Phase 18 doc assertions | ✅ / ❌ v14 decision | ⬜ pending |
| 18-05-02 | 05 | 5 | CLAIM-01 | T-18-07 | State-container and attempt-12 wording match the code's actual reachability | doc check | receipt checker's document assertions (state-27, stale status) | ❌ Wave 0 | ⬜ pending |
| 18-06-01 | 06 | 6 | EVID-01, QUAL-01, QUAL-02, CLAIM-01 | T-18-08 | Final HEAD audit, green main and open-PR triage | integration | `sh scripts/gate.sh` plus `gh pr list --state open` and the audit receipt | ✅ | ⬜ pending |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

---

## Wave 0 Requirements

- [ ] `scripts/check-phase18-receipt.py` — schema, self-test and mutation controls; register a CTest name.
- [ ] `fixtures/phase18/contract.json` — pre-registered 50 ms / 3,125,000-tick contract and case-inventory reference.
- [ ] Long-form expected-init and parser cases in `runner/tests/test_real_run_v1.c`.
- [ ] `guest-bound` mode in `runner/t64_phase17_test_child.c` and the lifecycle matrix.
- [ ] `build/asan-phase17` configure with `T64_ENABLE_PHASE17_LOCAL=ON` and the named subset.
- [ ] Phase 18 portable sweep output (driver `--portable-out` option or an explicit copy step).
- [ ] `docs/claims/v14.md`, R-1/R-2 in `docs/profile-limits.md`, new-profile section, and state-container/attempt-12 corrections.
- [ ] Hosted run IDs (no Phase 18 run exists yet; the last LOG row is 2026-12-02, run 46959472723, 689 s).

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Production v1 supervisor admission/lifecycle matrix | QUAL-01 | Phase17-local is OFF by default and the matrix needs the local-only ROM; it may stay unregistered if the exact commands and outputs are bound in the receipt | Run `python3 -B runner/tests/test_phase17_controls.py` against `build/phase17/local`; archive the output under `build/phase17/local/evidence/phase18`; record the exact command and observed class per case |
| Hosted cold macOS gate | QUAL-02 | Requires a hosted dispatch and cache deletion; cannot be reproduced locally | Dispatch the cold gate on the final head; record the run ID and seconds in the receipt and `docs/ci-reviews/LOG.md` |
| Local Linux `act` preflight | QUAL-02 | `act` needs Docker and a pre-audited runner image | Run `act -l` and `act -n`; record PASS or SKIP (Docker absent); hosted Linux remains authoritative |

*If none: "All phase behaviors have automated verification."*

---

## Validation Sign-Off

- [ ] All tasks have `<automated>` verify or Wave 0 dependencies
- [ ] Sampling continuity: no 3 consecutive tasks without automated verify
- [ ] Wave 0 covers all MISSING references
- [ ] No watch-mode flags
- [ ] Feedback latency < 120s for the quick subset
- [ ] `nyquist_compliant: true` set in frontmatter

**Approval:** pending
