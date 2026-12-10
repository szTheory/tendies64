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
| 18-01-01 | 01 | 1 | EVID-01 | T-18-01 | The long-form 3125000 bound is accepted and the sealed constants are unchanged | unit | `ctest --test-dir build/phase18/native -R '^runner\.real-run-v1$'` | ✅ (extend cases) | ⬜ pending |
| 18-01-02 | 01 | 1 | EVID-01 | T-18-03 | The contract and eight-class inventory are pre-registered and digest-bound before any guest run | schema | `python3 -B -c` contract/inventory assertions + `git merge-base --is-ancestor` | ❌ Wave 0 | ⬜ pending |
| 18-01-03 | 01 | 1 | EVID-01 | T-18-01 | Long-form requires exactly bound 3125000, both wrong directions refuse, and the pre-registered preflight passes through the internal checker | integration | Build + two supervisor refusal launches + preflight JSON assertion + preserved `phase18-preflight.json` | ❌ Wave 0 | ⬜ pending |
| 18-01-04 | 01 | 1 | EVID-01 | T-18-01 | One recorded qualifying run passes at 3125000 after the preflight, and both candidate invocations are counted | integration | Receipt assertions + `candidate_invocations == 2` + preflight block + core archive identity | ❌ Wave 0 | ⬜ pending |
| 18-02-01 | 02 | 2 | EVID-01 | T-18-04 / T-18-05 | The scratch clone reproduces the sealed hashes, ordering, and parser suite | integration | Scratch hashes + scratch build + `ctest -R '^runner\.real-run-v1$'` | ✅ | ⬜ pending |
| 18-02-02 | 02 | 2 | EVID-01 | T-18-04 | The tracer review records an explicit verdict and runs the scans | repo/doc | Verdict grep + PII/rights/provenance scans | ❌ | ⬜ pending |
| 18-03-01 | 03 | 3 | QUAL-01 | T-18-06 | A supervisor-level guest-bound timeout is classified timeout, not pass | unit/integration | Build + `test_phase17_controls.py --lifecycle-only` | ✅ (extend cases) | ⬜ pending |
| 18-03-02 | 03 | 3 | QUAL-01 | T-18-07 / T-18-08 | Every one of the eight classes maps to an exact non-pass control | integration | `--admission-only` + control-map assertions + PII scan | ❌ Wave 0 | ⬜ pending |
| 18-04-01 | 04 | 3 | QUAL-02 | T-18-09 / T-18-10 | The sweep driver writes portable receipts to an explicit new path | unit | `digest-sweep.py --selftest` + escaping-destination refusal | ✅ (extend driver) | ⬜ pending |
| 18-04-02 | 04 | 3 | QUAL-02 | T-18-09 | 29 prior profile IDs keep pinned identity and digest behavior before | integration | Strict sweep + receipt assertions + Phase 17 receipt hash compare | ❌ Wave 0 | ⬜ pending |
| 18-05-01 | 05 | 3 | QUAL-02 | T-18-11 | The sanitizer lane compiles the Phase 17 observer and discovers 13 names | sanitizer | `cmake --preset asan-phase18` + build + `ctest -N` count 13 | ❌ Wave 0 | ⬜ pending |
| 18-05-02 | 05 | 3 | QUAL-02 | T-18-11 / T-18-12 | The changed-path subset passes and the lane detects a seeded fault | sanitizer | 13-name `ctest` + `scripts/expect-sanitizer.sh` + record assertions | ❌ Wave 0 | ⬜ pending |
| 18-06-01 | 06 | 4 | QUAL-01 | T-18-13 | The eight-class control map is re-exercised and no record is pass | integration | Control-map hash + scratch build + lifecycle suite | ✅ | ⬜ pending |
| 18-06-02 | 06 | 4 | QUAL-01, QUAL-02 | T-18-13 / T-18-14 | The before sweep and sanitizer lane are independently re-run | integration | Sweep/sanitizer assertions + 13-name ctest + detection + scans | ✅ | ⬜ pending |
| 18-07-01 | 07 | 5 | EVID-01 | T-18-15 / T-18-16 / T-18-17 | The validator fails closed on seeded defects and the clean case passes | schema | `python3 -B scripts/check-phase18-receipt.py --selftest` | ❌ Wave 0 | ⬜ pending |
| 18-07-02 | 07 | 5 | EVID-01 | T-18-15 / T-18-17 | The validator is discovered exactly once and inventoried | repo | Configure + `ctest -N` count 1 + `check-test-inventory.sh` | ❌ Wave 0 | ⬜ pending |
| 18-08-01 | 08 | 6 | CLAIM-01 | T-18-18 | R-1, R-2, and the new profile limits are present | repo/doc | Doc greps + `gov.claims.repo` | ✅ | ⬜ pending |
| 18-08-02 | 08 | 6 | CLAIM-01 | T-18-19 / T-18-20 | State-27 and attempt-12 wording match the code and verified status | doc check | Doc greps including the newline-joined stale-text check | ✅ | ⬜ pending |
| 18-08-03 | 08 | 6 | CLAIM-01 | T-18-18 | The v14 claim block is valid and its Limits prose carries R-1/R-2 | repo/doc | `check-claims.sh --files` + claim tests + Limits greps | ❌ Wave 0 | ⬜ pending |
| 18-09-01 | 09 | 7 | EVID-01, CLAIM-01 | T-18-21 | Every seeded and ad-hoc receipt defect is refused | schema | Validator selftest + scratch parser build | ✅ | ⬜ pending |
| 18-09-02 | 09 | 7 | CLAIM-01 | T-18-22 | Claim fields trace to committed evidence and the corrections match grounding | repo/doc | `check-claims.sh` + claim tests + verdict grep + scans | ✅ | ⬜ pending |
| 18-10-01 | 10 | 8 | QUAL-02 | T-18-23 | Cheap entry checks and `act -l`/`act -n` precede hosted CI; SKIP is not a pass | CI local | `scripts/preflight.sh --phase-dir ...` + `act -l` + `act -n` + record assertion | ✅ tools; ❌ explicit act | ⬜ pending |
| 18-13-01 | 13 | 9 | QUAL-02 | T-18-24 / T-18-25 | A green hosted warm pair is recorded as regression evidence and projected ≤750 s | hosted | `gh run` + CI-record assertions + LOG grep | ❌ Wave 0 | ⬜ pending |
| 18-11-01 | 11 | 10 | QUAL-02 | T-18-09 / T-18-26 | 29 prior profile IDs keep pinned identity and digest behavior after | integration | Strict after sweep + receipt assertions + Phase 17 receipt hash compare | ❌ | ⬜ pending |
| 18-11-02 | 11 | 10 | EVID-01 | T-18-26 / T-18-27 | The complete receipt validates with cold_measurement pending | schema/integration | `check-phase18-receipt.py docs/evidence/phase18-qualification.json` + status greps + scans | ❌ | ⬜ pending |
| 18-14-01 | 14 | 11 | EVID-01, QUAL-02 | T-18-28 | The cold macOS gate is measured on the pushed head at ≤750 s | hosted | Cold run + receipt assertions + LOG grep + validator | ❌ Wave 0 | ⬜ pending |
| 18-15-01 | 15 | 12 | EVID-01, QUAL-01, QUAL-02, CLAIM-01 | T-18-26 / T-18-28 | Final HEAD audit, full gate green, sealed hashes unchanged, PRs triaged | integration | `sh scripts/gate.sh` + validator + sealed hashes + `gh pr list` | ✅ | ⬜ pending |
| 18-12-01 | 12 | 13 | EVID-01, QUAL-01, QUAL-02, CLAIM-01 | T-18-29 / T-18-30 / T-18-31 | The final evidence set is re-derived in a scratch clone and the sanitizer subset re-runs | integration | Scratch hashes + validator + scratch parser `ctest` + sanitizer `ctest` + sweep/control assertions | ✅ | ⬜ pending |
| 18-12-02 | 12 | 13 | EVID-01, QUAL-01, QUAL-02, CLAIM-01 | T-18-29 / T-18-31 | The source audit maps every criterion and requirement to an artifact and records a verdict | repo/doc | Validator + requirement greps + verdict grep + claim and PII/rights/provenance scans | ✅ | ⬜ pending |

*Status: ⬜ pending · ✅ green · ❌ red · ⚠️ flaky*

*Task IDs follow the final 15-plan set: warm-pair wait is 18-13, cold measurement is 18-14, and the final audit is 18-15; the final review (18-12) executes last by dependency.*

---

## Wave 0 Requirements

- [ ] `scripts/check-phase18-receipt.py` — schema, self-test and mutation controls; register a CTest name (18-07).
- [ ] `fixtures/phase18/contract.json` — pre-registered 50 ms / 3,125,000-tick contract and case-inventory reference (18-01).
- [ ] Long-form expected-init and parser cases in `runner/tests/test_real_run_v1.c` (18-01).
- [ ] `guest-bound` mode in `runner/t64_phase17_test_child.c` and the lifecycle matrix (18-03).
- [ ] `build/asan-phase18` configure with `T64_ENABLE_PHASE17_LOCAL=ON` and the named subset (18-05).
- [ ] Phase 18 portable sweep output (driver `--portable-out` option) and the before receipt (18-04).
- [ ] `docs/claims/v14.md` with R-1/R-2 in its `## Limits` prose, R-1/R-2 in `docs/profile-limits.md`, new-profile section, and state-container/attempt-12 corrections (18-08).
- [ ] Hosted run IDs (no Phase 18 run exists yet; the last LOG row is 2026-12-02, run 46959472723, 689 s) (18-13 warm pair, 18-14 cold measurement).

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
