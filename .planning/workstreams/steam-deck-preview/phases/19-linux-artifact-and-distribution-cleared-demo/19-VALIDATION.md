---
phase: "19"
slug: "linux-artifact-and-distribution-cleared-demo"
status: draft
nyquist_compliant: false
wave_0_complete: false
created: "2026-12-10"
---

# Phase 19 — Validation Strategy

## Test Infrastructure

| Property | Value |
|----------|-------|
| **Framework** | CMake/CTest + POSIX shell + Python stdlib |
| **Config file** | `CMakePresets.json`; `scripts/check-host.sh`; the new release build script |
| **Quick run command** | `sh scripts/check-host.sh build` and the new static-SDL3 host build |
| **Full suite command** | `sh scripts/gate.sh` (must stay green) plus the artifact smoke |
| **Estimated runtime** | quick build ~1–3 min in the Linux image; artifact smoke seconds |

## Sampling Rate

- **After every task commit:** the relevant build/scan (`check-host.sh build`, rights/PII scan).
- **After every plan wave:** an independent review in a scratch tree where practical; the host
  lane is not a gate step.
- **Before Phase 20:** the artifact exists, its checksum verifies, and the demo smoke passes.

## Per-Task Verification Map

| Task ID | Plan | Wave | Requirement | Test Type | Automated Command | File Exists | Status |
|---------|------|------|-------------|-----------|-------------------|-------------|--------|
| 19-01-01 | 01 | 1 | REL-01 | build | static SDL3 + core prefix + host build in the Linux image | ❌ Wave 0 | ⬜ pending |
| 19-01-02 | 01 | 1 | REL-01 | link | `ldd`/`readelf` show no `libSDL3.so` and no missing library | ❌ Wave 0 | ⬜ pending |
| 19-02-01 | 02 | 2 | DEMO-01 | rights | new manifest row + rights scan + rebuilt ROM digest | ❌ Wave 0 | ⬜ pending |
| 19-03-01 | 03 | 3 | REL-02 | package | `tar -tzf` + `shasum -a 256 -c SHA256SUMS` | ❌ Wave 0 | ⬜ pending |
| 19-03-02 | 03 | 3 | REL-02 | demo | dummy-driver smoke / title oracle comparison | ✅ | ⬜ pending |
| 19-04-01 | 04 | 4 | REL-01, REL-02, DEMO-01 | review | independent scratch review + scans | ✅ | ⬜ pending |

## Wave 0 Requirements

- [ ] A static-SDL3 Linux build script with a pinned archive URL/digest.
- [ ] The new `phase12-title-demo-release` manifest row and rights record.
- [ ] The artifact assembly script/launcher and `SHA256SUMS`.
- [ ] The local smoke that runs the artifact under SDL dummy drivers.

## Manual-Only Verifications

| Behavior | Requirement | Why Manual | Test Instructions |
|----------|-------------|------------|-------------------|
| Actual Steam Deck launch | REL-02 | Owner-held hardware | Phase 21 owner-attested: extract, launch, confirm the navy panel and moving square. |
| ES-DE command | REL-05 | Phase 20 | Phase 20 documents and verifies the command against the ES-DE docs. |

## Validation Sign-Off

- [ ] All tasks have `<automated>` verify or Wave 0 dependencies
- [ ] No 3 consecutive tasks without automated verify
- [ ] Wave 0 covers all MISSING references
- [ ] Feedback latency < 180s for the quick build
- [ ] `nyquist_compliant: true` set in frontmatter

**Approval:** pending
