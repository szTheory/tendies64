---
phase: "16"
slug: "audited-guest-build-and-first-run"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-12-05"
---

# Phase 16 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| Pinned SDK/toolchain to private build | Reviewed inputs become local objects and the authored ROM. | Source, package, tools, build outputs, linked members, generated boot data. |
| Local fixture record to production supervisor | The phase-local manifest and run binding identify the exact candidate. | ROM identity, profile identity, contract, result paths. |
| Private execution storage to committed evidence | Raw local artifacts are summarized into portable, sanitized receipts. | Hashes, command/outcome metadata, rights and provenance findings. |

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-16-01 | S/T | Release and SDK identity | high | mitigate | Immutable source/package identities and pre-use digests are recorded in `fixtures/phase16/sdk-lock.json` and `docs/evidence/phase16-sdk-intake.md`; Wave 1 passed. | closed |
| T-16-02 | E/T | Archive extraction and tool startup | high | mitigate | Intake records inspected archive/tool identities and the private offline route; Wave 1 passed without unresolved findings. | closed |
| T-16-03 | R/I | Rights ledger and local storage | high | mitigate | Positive input/member rights and the local-only lane are recorded in the build ledger; Wave 1/3/5 checks passed. | closed |
| T-16-04 | T/R | Independent expectation and case inventory | high | mitigate | `fixtures/phase16/contract.json` and `run-binding.json` bind the independently calculated expectation, ordered cases, and bounds before execution. | closed |
| T-16-05 | S | Guest outcome | high | mitigate | `fixtures/phase16/guest.c` has distinct assertion failure and build-bound completion BREAKs. The saved attempt is accurately classified as prelaunch refusal, with no guest pass claimed. | closed |
| T-16-06 | E/T | SDK and guest build | high | mitigate | The fixed offline image/tool identities and executed recipe are recorded in the intake/build evidence; Wave 1 reviewed the exact inputs. | closed |
| T-16-07 | T/R | Font-free boot inputs and packaged ROM | high | mitigate | The explicit custom header, font-free IPL3 composition, boot spans, and completion PC are recorded and independently checked in Waves 3 and 5. | closed |
| T-16-08 | I/T | Phase-local manifest and output custody | high | mitigate | The schema-conformant phase-local manifest and run binding contain only exact identities; the root manifest stays pinned and candidate payloads remain local. | closed |
| T-16-09 | S/T | Pre-use artifact and invoked executables | high | mitigate | Wave 3 verified the exact binding and pre-use controls; the one recorded invocation matches the bound ROM and limits. | closed |
| T-16-10 | D | Guest/host execution bounds | high | mitigate | The invocation separates the guest tick cap from the host watchdog; the refusal is reported at guest tick zero and is not called a guest result. | closed |
| T-16-11 | R/T | Earliest result and evidence seal | high | mitigate | The original result is hash-bound to its invocation, validated as result-v2, retained once, and not replaced or replayed. | closed |
| T-16-12 | I | Private build and raw captures | high | mitigate | Raw outputs remain in ignored local storage; Wave 5 rights, provenance, and PII scans found no issues in committed evidence. | closed |
| T-16-13 | S/R | Prior registry and observed denominator | high | mitigate | The symmetric baseline includes 29 registered IDs per tree, with admission witnesses, 2,763 shared observations, and zero differences/head-only rows. | closed |
| T-16-14 | T | Fixture/pin and checkpoint data | high | mitigate | The exact prior roster, fixture snapshot, and raw hashed outputs are recorded and reviewed in the Phase 16 baseline and Wave 1 receipt. | closed |
| T-16-15 | I | Scratch and portable comparison evidence | medium | mitigate | Private sweep data stays ignored; committed comparison evidence uses portable identities and excludes the new local-only guest material. | closed |
| T-16-16 | S/R | Wave 1 review scope and verdict | high | mitigate | Wave 1 independently checked both pinned trees, the full change inventory, and exact receipt facts; it passed without blockers. | closed |
| T-16-17 | S/T/R | Pre-use review and exact build binding | high | mitigate | Wave 3 independently checked the exact build, rights seal, manifest, and contract before the one candidate attempt; it passed without blockers. | closed |
| T-16-18 | S/T/R | Final review coverage and guest claim | high | mitigate | Wave 5 bound the preserved refusal and rebuild to exact identities; Waves 1/3/5 and the cross-wave evidence gate passed without blockers. | closed |
| T-16-SC (16-01) | T | External dependencies | high | mitigate | Plan 16-01 used the audited source/toolchain route and recorded identities; no package-manager installation or upstream repository clone was used. | closed |
| T-16-SC (16-02) | T | Build dependency selection | high | mitigate | Plan 16-02 uses the externally audited SDK/toolchain route and standard recipe, with no new dependency installation. | closed |
| T-16-SC (16-03) | T | External dependencies | high | mitigate | Plan 16-03 reuses the qualified Plan 01 source/tool set; no npm, pip, or Cargo install route was used. | closed |
| T-16-SC (16-04) | T | External dependencies | high | mitigate | Plan 16-04 reuses qualified offline inputs and existing runner targets; no new dependency was installed. | closed |
| T-16-SC (16-05) | T | External dependencies | high | mitigate | Plan 16-05 uses the local project toolchain, existing fixtures, and standard-library Python. | closed |
| T-16-SC (16-06) | T | External dependencies | high | mitigate | Plan 16-06 used local Git/archive/review tools without installing dependencies or cloning upstream sources. | closed |
| T-16-SC (16-07) | T | External dependencies | high | mitigate | Plan 16-07 used local Git and read-only evidence tools without new dependencies. | closed |
| T-16-SC (16-08) | T | External dependencies | high | mitigate | Plan 16-08 used existing Git/evidence readers only; the candidate was not replayed. | closed |

*Status: open · closed · open — below high threshold (non-blocking)*
*Severity: critical > high > medium > low — only open threats at or above workflow.security_block_on count toward threats_open.*
*Disposition: mitigate (implementation required) · accept (documented risk) · transfer (third-party).*

## Accepted Risks Log

No accepted risks.

## Security Audit Trail

| Audit Date | Threats Total | Closed | Open | Run By |
|------------|---------------|--------|------|--------|
| 2026-12-05 | 26 | 26 | 0 | Codex orchestrator (ASVS L1) |

## Sign-Off

- [x] All threats have a disposition (mitigate / accept / transfer)
- [x] Accepted risks documented in Accepted Risks Log
- [x] `threats_open: 0` confirmed
- [x] `status: verified` set in frontmatter

**Approval:** verified 2026-12-05

## Security Audit 2026-12-05

| Metric | Count |
|---|---|
| Threats found | 26 |
| Closed | 26 |
| Open | 0 |
