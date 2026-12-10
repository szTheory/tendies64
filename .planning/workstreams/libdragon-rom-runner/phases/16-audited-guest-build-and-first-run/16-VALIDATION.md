---
phase: "16"
slug: "audited-guest-build-and-first-run"
status: validated
nyquist_compliant: true
wave_0_complete: true
created: "2026-12-05"
---

# Phase 16 — Validation Strategy

> Validation map reconstructed from all eight completed plans and summaries. The candidate remains local-only; validation reads the retained result and build evidence without replaying the ROM.

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | Python standard-library `unittest` and project self-test commands |
| **Config file** | None; scripts run directly with `python3 -B` |
| **Quick run command** | `python3 -B scripts/tests/test_phase16_contract.py` |
| **Full suite command** | `python3 -B scripts/tests/test_phase16_contract.py && python3 -B scripts/digest-sweep.py --selftest-roster` |
| **Estimated runtime** | Under 1 second on the audited workspace |

## Sampling Rate

- **After every validation-test change:** Run `python3 -B scripts/tests/test_phase16_contract.py`.
- **Before phase close:** Run the full suite command above and the read-only saved-result check in the 16-04-01 row.
- **Max feedback latency:** 1 second for the phase-local automated suite.

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Threat Ref | Secure Behavior | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|------------|-----------------|-----------|-------------------|-------------|--------|
| 16-01-01 | 01 | 1 | TOOL-01 | T-16-01 / T-16-02 | Pinned package and source identities are checked before private tool use. | integration | `jq` lock and package-check assertions; see Plan 01 verification. | — evidence check | ✅ green, recorded by Plan 01 and phase verifier |
| 16-01-02 | 01 | 1 | RIGHTS-01 | T-16-03 | Required SDK paths and changed source identities fail closed before build use. | integration | `jq` lock and ready-receipt assertions; see Plan 01 verification. | — evidence check | ✅ green, recorded by Plan 01 and phase verifier |
| 16-02-01 | 02 | 1 | TOOL-01 / RIGHTS-01 | T-16-04 / T-16-05 | The written independent expectation, completion code, boot route, and SDK header gate remain exact. | unit | `python3 -B scripts/tests/test_phase16_contract.py` | ✅ `scripts/tests/test_phase16_contract.py` | ✅ green |
| 16-02-02 | 02 | 1 | TOOL-01 / RIGHTS-01 | T-16-04 | The case order and candidate limits remain sealed; missing or empty headers stop before the SDK recipe. | unit | `python3 -B scripts/tests/test_phase16_contract.py` | ✅ `scripts/tests/test_phase16_contract.py` | ✅ green |
| 16-03-01 | 03 | 3 | TOOL-01 / RIGHTS-01 | T-16-06 / T-16-07 | The private ROM is the canonical format built with the reviewed custom header and guest ELF. | integration | `python3 -B build/phase16/guest/verify-phase16-seal.py --root .` | ✅ local read-only verifier | ✅ green, recorded by Plan 03 and phase verifier |
| 16-03-02 | 03 | 3 | TOOL-01 / RIGHTS-01 | T-16-07 / T-16-08 | The manifest, binding, boot bytes, rights ledger, and completion event match their sealed identities. | integration | `build/gate/tools/manifest/t64-manifest-check --schema fixtures/manifest.schema.json fixtures/phase16/manifest.json`; seal and tamper checks recorded by Plan 03. | ✅ local checkers | ✅ green, recorded by Plan 03 and phase verifier |
| 16-04-01 | 04 | 5 | RIGHTS-01 | T-16-09 / T-16-10 / T-16-11 | The preserved one-shot result remains a prelaunch refusal with zero guest progress and no pass claim. | integration | `python3 -B scripts/tests/test_phase16_contract.py && build/phase16/native/runner/t64-result-check result build/phase16/first-attempt/result.json` | ✅ test and local checker | ✅ green; checker run read-only during this audit |
| 16-04-02 | 04 | 5 | TOOL-01 | T-16-12 | The separate offline reproduction matched the original ROM and header without replacing the attempt. | integration | `cmp build/phase16/guest/fontfree-ipl3.z64 build/phase16/reproduction/fontfree-ipl3.z64 && cmp build/phase16/guest/libdragon-guest.z64 build/phase16/reproduction/libdragon-guest.z64` | ✅ local artifacts | ✅ green, recorded by Plan 04 and phase verifier |
| 16-05-01 | 05 | 1 | GATE-07 | T-16-13 / T-16-14 | The baseline compares the exact prior 29-profile roster on both trees with admitted witnesses. | integration | `python3 -B scripts/digest-sweep.py --base 00fd12eabc26a86b1166d5126ff9a836f43cbf53 --head HEAD --roster docs/evidence/phase16-prior-profile-roster.txt --receipt build/phase16/sweep/receipt.json` | ✅ `scripts/digest-sweep.py` | ✅ green, recorded by Plan 05 and phase verifier |
| 16-05-02 | 05 | 1 | GATE-07 | T-16-13 / T-16-14 | Omitted, duplicated, substituted, skipped, stopped, or mutated coverage is rejected. | unit | `python3 -B scripts/digest-sweep.py --selftest-roster` | ✅ `scripts/digest-sweep.py` self-test | ✅ green; 21 controls passed during this audit |
| 16-06-01 | 06 | 2 | TOOL-01 / RIGHTS-01 / GATE-07 | T-16-16 | The first independent review covers the complete Wave 1 commit interval and exact paths. | integration | Wave 1 receipt and reviewed-tree assertions in Plan 06; phase verifier checked the receipt against Git. | ✅ review receipt | ✅ green, recorded by Plan 06 and phase verifier |
| 16-06-02 | 06 | 2 | TOOL-01 / RIGHTS-01 / GATE-07 | T-16-16 | Wave 1 has no open blockers before the custom boot build. | integration | `jq -e '.implementation_wave == 1 and .verdict == "pass" and .open_blockers == []' docs/evidence/phase16-review-wave-1.json` | ✅ review receipt | ✅ green, recorded by Plan 06 and phase verifier |
| 16-07-01 | 07 | 4 | TOOL-01 / RIGHTS-01 | T-16-17 | The independent pre-use review covers the full build wave and exact local rights seal. | integration | Wave 3 review receipt assertions in Plan 07; phase verifier checked its tree and binding hashes. | ✅ review receipt | ✅ green, recorded by Plan 07 and phase verifier |
| 16-07-02 | 07 | 4 | TOOL-01 / RIGHTS-01 | T-16-17 | The candidate binding, local manifest, and custom boot hashes match the passing review. | integration | `jq` verdict plus binding/manifest/header hash assertions in Plan 07. | ✅ review receipt | ✅ green, recorded by Plan 07 and phase verifier |
| 16-08-01 | 08 | 6 | TOOL-01 / RIGHTS-01 / GATE-07 | T-16-18 | The final review checks the first attempt and reproduction against the committed evidence interval. | integration | Wave 5 review receipt and first-attempt hash assertions in Plan 08; phase verifier checked the receipt. | ✅ review receipt | ✅ green, recorded by Plan 08 and phase verifier |
| 16-08-02 | 08 | 6 | TOOL-01 / RIGHTS-01 / GATE-07 | T-16-18 | Wave 1, Wave 3, and Wave 5 gates all pass at the reviewed Git trees. | integration | `jq -es` review verdicts, Git tree identity, first-attempt hash, boot equality, and saved-header comparison in Plan 08. | ✅ review receipts | ✅ green, recorded by Plan 08 and phase verifier |

The two validation gaps found were (1) no checked-in behavior test for the guest Makefile's custom-header gate and (2) no checked-in regression test for the independent contract and preserved prelaunch classification. Both are covered by the five focused tests in `scripts/tests/test_phase16_contract.py`. The 29-profile comparison already had a 21-control self-test and required no new test.

## Wave 0 Requirements

No framework installation or configuration was needed. The project already uses standalone Python `unittest` scripts and standard-library self-tests.

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Original one-shot candidate submission and private artifact custody | TOOL-01 / RIGHTS-01 | Replaying the candidate would replace the earliest observation; its ROM and raw captures are local-only. | Read `docs/evidence/phase16-first-run.md` and `docs/evidence/phase16-first-attempt.json`; run the saved-result checker read-only if the private result is present. Do not launch the candidate or rebuild the ROM. |
| Source/tool and linked-member rights decisions | RIGHTS-01 | Permission and provenance dispositions need contextual review; a hash cannot decide legal authority. | Review `docs/evidence/phase16-sdk-intake.md`, `docs/evidence/phase16-guest-build.md`, and the passing Wave 1/3/5 receipts. Do not acquire, install, or execute the private package/toolchain. |

These manual checks do not leave a requirement unverified: the one-shot observation is sealed and independently reviewed, and the source/member rights were reviewed before use. The automated tests validate the committed contract and refusal record without crossing the private-artifact boundary.

## Validation Sign-Off

- [x] All tasks have an automated verification command or an explicitly justified one-shot / rights review.
- [x] Sampling continuity: no three consecutive tasks lack an automated check.
- [x] Wave 0 covers the two missing durable behavior tests.
- [x] No watch-mode flags.
- [x] Feedback latency is under 1 second for the phase-local automated suite.
- [x] `nyquist_compliant: true` set in frontmatter.

**Approval:** approved 2026-12-05

## Validation Audit 2026-12-05

| Metric | Count |
|---|---|
| Gaps found | 2 |
| Resolved | 2 |
| Escalated | 0 |
