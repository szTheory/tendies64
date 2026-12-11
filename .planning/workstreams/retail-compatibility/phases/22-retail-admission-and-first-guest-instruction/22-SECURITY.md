---
phase: "22"
slug: "retail-admission-and-first-guest-instruction"
status: verified
threats_open: 0
asvs_level: 1
created: "2026-12-11"
---

# Phase 22 — Security

> Per-phase security contract: threat register, accepted risks, and audit trail.

---

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| Host shell → probe | The script opens the owner-held ROM and pipes it to the probe on stdin | Retail cartridge bytes (rights-bearing, private) |
| Probe → core | Admission validates and copies bytes into core-owned storage | ROM image, header, CIC classification |
| Core → observer | Trace records expose guest progress only | PC, opcode, tick (no content) |
| Probe → local receipt | One compact JSON line under `.planning/local/` | Sanitized outcome labels only |
| Build → tracked tree | Authored fixture generated into ignored `build/fixtures` | Authored test bytes only |

---

## Threat Register

| Threat ID | Category | Component | Severity | Disposition | Mitigation | Status |
|-----------|----------|-----------|----------|-------------|------------|--------|
| T-22-01 | Tampering | `t64_machine_create` descriptor 15 | high | mitigate | Canonical id plus canonical-hash check; forged descriptor 15 refuses `INVALID_ARGUMENT` before allocation. | closed |
| T-22-02 | Tampering | `t64_has_si_v27_profile` / storage select | high | mitigate | Tuple predicate and `is_ai_family_profile` widened together; identity test asserts family predicates and allocator balance. | closed |
| T-22-03 | Information disclosure | test output | low | accept | Identity test uses authored descriptors only; prints no ROM, title or content digest. | closed |
| T-22-04 | Tampering / DoS | `t64_rom_retail_classify_with_table` | high | mitigate | Exact length set, recognized order, category/destination checks and CRC before candidate allocation; preflight bounds first. | closed |
| T-22-05 | Tampering / IP | production CIC table | high | mitigate | Five published 32-bit CRCs and labels only; no IPL3, PIF or firmware bytes; fixtures never enter the table. | closed |
| T-22-06 | Tampering | public admission table | high | mitigate | `t64_machine_admit_rom` always passes the production table; the caller-supplied table is internal-only. | closed |
| T-22-07 | Tampering | `prepare_retail_entry` | high | mitigate | Copies exactly the `0xFC0` IPL3 window to DMEM `0x40`; no post-copy boot-info write; test asserts DMEM bytes equal the stub. | closed |
| T-22-08 | Spoofing | first-instruction record | high | mitigate | Entry PC, first PC, opcode and tick derived only from `CPU_ENTRY` / `CPU_RETIREMENT`; expected values authored before the run. | closed |
| T-22-09 | Denial of service | bounded run | medium | mitigate | Guest bound 1,000,000 ticks and 30,000 ms host deadline; unsupported stop recorded as stalled. | closed |
| T-22-10 | IP / distribution | synthetic fixture | high | mitigate | Authored bytes only, generated into ignored `build/fixtures`, no network or pinned IPL3 asset, not in the manifest. | closed |
| T-22-11 | Information disclosure | probe stdout | high | mitigate | Fixed allowed key set; no path, title, digest, game code or raw log; harness asserts no slash and no private key. | closed |
| T-22-12 | Denial of service | stdin read | high | mitigate | 64 MiB + 1 hard cap; refusal before machine creation; empty input exits 2; harness asserts oversize refusal with exit 1. | closed |
| T-22-13 | Repudiation | retired/stalled classification | medium | mitigate | Retired only on a `CPU_RETIREMENT`; bound/wall/unsupported stops and dropped records are stalled; component test pins both. | closed |
| T-22-14 | Tampering | symlink/TOCTOU | medium | mitigate | The shell, not the probe, opens the file as stdin; the probe never resolves a path. | closed |
| T-22-15 | Information disclosure | `check-retail-boot.sh` | high | mitigate | No `set -x`, no echo of `T64_RETAIL_ROM`, no path in errors or receipt; harness asserts path and slash absent. | closed |
| T-22-16 | Information disclosure | `.planning/local/retail` | high | mitigate | `.planning/local/` git-ignored; `umask 077` makes the receipt 0600; `git check-ignore` asserted. | closed |
| T-22-17 | Tampering | ROM path | medium | mitigate | The shell opens the path once and pipes it; the probe never resolves a path or copies it. | closed |
| T-22-18 | Repudiation | PASS/FAIL output | medium | mitigate | Exit 0 only from the probe's retired result; the receipt keeps the structured outcome. | closed |
| T-22-SC | Tampering | package installs | high | mitigate | No package installs in any plan; C17, POSIX sh and the Python standard library only. | closed |

*Status: open · closed · open — below high threshold (non-blocking)*
*Severity: critical > high > medium > low — only open threats at or above `workflow.security_block_on` count toward threats_open*
*Disposition: mitigate (implementation required) · accept (documented risk) · transfer (third-party)*

---

## Accepted Risks Log

| Risk ID | Threat Ref | Rationale | Accepted By | Date |
|---------|------------|-----------|-------------|------|
| R-22-01 | T-22-03 | The identity test prints only authored descriptor values; there is no private content to disclose. | project policy (AUTONOMY.md) | 2026-12-11 |

---

## Security Audit Trail

| Audit Date | Threats Total | Closed | Open | Run By |
|------------|---------------|--------|------|--------|
| 2026-12-11 | 19 | 19 | 0 | orchestrator (ASVS L1, plan-time register) |

---

## Sign-Off

- [x] All threats have a disposition (mitigate / accept / transfer)
- [x] Accepted risks documented in Accepted Risks Log
- [x] `threats_open: 0` confirmed
- [x] `status: verified` set in frontmatter

**Approval:** verified 2026-12-11
