---
phase: "22"
slug: "retail-admission-and-first-guest-instruction"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-12-10"
---

# Phase 22 — Validation Strategy

> Per-phase validation contract for feedback sampling during execution.

---

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | CTest 3.25+ / CMake; plain C executables with `t64_test.h` |
| **Config file** | `CMakePresets.json` (gate preset) and `core/CMakeLists.txt` registrations |
| **Quick run command** | `ctest --preset gate -R '^(unit\.core\.retail|unit\.tool\.retail|harness\.retail)'` |
| **Full suite command** | `scripts/gate.sh` (or `cmake --workflow --preset gate`) |
| **Estimated runtime** | ~60–120 seconds for the focused retail regex; full gate minutes |

---

## Sampling Rate

- **After every task commit:** Run `ctest --preset gate -R '^(unit\.core\.retail|unit\.tool\.retail|harness\.retail)'` plus `sh -n` on any new shell script.
- **After every plan wave:** Run `ctest --preset gate` plus `sh scripts/pii-scan.sh --tree` and `sh scripts/rights-scan.sh`.
- **Before `/gsd-verify-work`:** `scripts/gate.sh` must be green, including `repo.si-membership-sites` and `test-inventory`.
- **Max feedback latency:** ~120 seconds for the focused lane.

---

## Per-Task Verification Map

The planner fills this map once plan tasks exist. The required coverage is:

| Behavior | Requirement | Test Type | Automated Command | File Exists |
|----------|-------------|-----------|-------------------|-------------|
| CRC-32 known-answer vector and classifier table lookup (folded into the admission suite) | BOOT-10 | unit | `ctest --preset gate -R '^unit\.core\.retail-admission$'` | ❌ Wave 0 |
| Retail predicate: canonical length, category `N` + destination `E`, unknown CIC, truncation, oversize, odd length, overlapping storage → `INVALID_ROM`, state and allocator counts unchanged | BOOT-10 | unit | `ctest --preset gate -R '^unit\.core\.retail-admission$'` | ❌ Wave 0 |
| Public path refuses the synthetic fixture (unknown CIC in the production table) | BOOT-10 | unit | same | ❌ Wave 0 |
| Descriptor 15 / model 22 / state 27 lookup, canonical hash pin, create gating, widened `t64_has_si_v27_profile`, old profile hashes unchanged | BOOT-10 | unit | `ctest --preset gate -R '^unit\.core\.retail-profile$'` | ❌ Wave 0 |
| Synthetic fixture: entry `0xA4000040`, first `pc == 0xA4000040`, authored first opcode, first tick == 1, DMEM copy | BOOT-11 | integration | `ctest --preset gate -R '^unit\.core\.retail-boot$'` | ❌ Wave 0 |
| Bound: no retirement → stalled; exactly one retirement at instruction-count 1 | BOOT-11 | unit/integration | same | ❌ Wave 0 |
| Probe/script privacy: stdin use, no path/title/digest in receipt, ignored directory, unset-env refusal, restrictive permissions | BOOT-10/11 | harness | `ctest --preset gate -R '^harness\.retail'` | ❌ Wave 0 |
| Probe size guards: >64 MiB → `admission":"oversize"` and exit 1; 1-byte input refused; empty input exits 2 | BOOT-11 | harness | `ctest --preset gate -R '^harness\.retail\.probe$'` | ❌ Wave 0 |
| Probe decode/exit/format component: synthetic CPU_ENTRY + CPU_RETIREMENT → exact `(pc, opcode, tick)`, retired true, exit 0; no-retirement set → retired false, stalled true, exit 1; exact compact JSON | BOOT-11 | unit | `ctest --preset gate -R '^unit\.tool\.retail-probe-format$'` | ❌ Wave 0 |
| `.planning/local/` ignored; no `.z64` committed; no private path/hash in tracked files | PRIV-01 guard | repo/harness | `sh scripts/pii-scan.sh --tree` + `sh scripts/rights-scan.sh` | Existing scanners |
| Test inventory and membership sites exact | All | repo | `sh scripts/check-test-inventory.sh --preset gate`; `python3 -B scripts/list-membership-sites.py --check docs/spec/profile-membership-sites.txt` | Existing |

---

## Wave 0 Requirements

- [ ] `core/tests/test_retail_admission.c` — CRC known-answer, classifier, predicate/refusal/transaction matrix with an injected table, public-path refusal control.
- [ ] `core/tests/test_retail_boot.c` — synthetic fixture → first `(pc, opcode, tick)`, DMEM copy, stall/bound.
- [ ] `core/tests/test_retail_profile.c` — descriptor 15 identity, hash pin, create gating, widened predicate matrix; old profile hashes unchanged.
- [ ] `scripts/build-retail-fixture.py` plus a CMake custom target into `build/fixtures/` (no network, no pinned IPL3 asset).
- [ ] `tools/retail-probe/CMakeLists.txt`, `t64_retail_probe.c`, `t64_retail_probe_common.c/.h` and `test_retail_probe_format.c`.
- [ ] `scripts/check-retail-boot.sh` plus a privacy selftest; `.planning/local/` in `.gitignore`.
- [ ] `scripts/check-test-inventory.sh` baseline entries and `docs/spec/profile-membership-sites.txt` regeneration.

---

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| A real owner-held retail ROM reaches its first IPL3 instruction | BOOT-11 | The ROM is owner-held and must not enter Git or CI; this is the only probe behavior that needs a production-table image | Run `T64_RETAIL_ROM=<path> sh scripts/check-retail-boot.sh`; expect the receipt's compact line to contain `"admission":"ok"` and `"retired":true` under `.planning/local/retail/`; do not paste the path or receipt into a tracked file |

---

## Validation Sign-Off

- [ ] All tasks have `<automated>` verify or Wave 0 dependencies
- [ ] Sampling continuity: no 3 consecutive tasks without automated verify
- [ ] Wave 0 covers all MISSING references
- [ ] No watch-mode flags
- [ ] Feedback latency < 120s
- [ ] `nyquist_compliant: true` set in frontmatter

**Approval:** approved 2026-12-11

---

## Validation Audit

| Gaps found | Resolved | Escalated |
|------------|----------|-----------|
| 0 | 0 | 1 (real owner ROM, manual-only by privacy) |

Focused lane: `ctest --preset gate -R '^(unit\.core\.retail|unit\.tool\.retail|harness\.retail)'` → 6/6 passed. Full gate: `scripts/gate.sh` → 465 tests passed, PII/rights clean.
