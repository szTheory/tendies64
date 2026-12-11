# Requirements: Tendies64 — v1.6 Retail Compatibility

**Defined:** 2026-12-11
**Core Value:** Every Tendies64 support claim is backed by evidence: a named profile, a pinned
build and a reproducible, rights-cleared guest result.

## v1 Requirements

- [x] **BOOT-10**: A canonical big-endian retail `.z64` is recognized, validated (size, header,
  CIC/boot variant, region) and admitted under a new local-only retail profile using the ROM's
  own IPL3 with an HLE boot path. No protected PIF/IPL/firmware is distributed or required.
- [x] **BOOT-11**: The first guest instruction of the retail ROM's IPL3 is executed and recorded
  (PC, opcode, guest tick) under a bounded run.
- [ ] **BOOT-12**: One owner-held retail title reaches the first observable VI frame, recorded by
  an automated local-only check.
- [ ] **COMPAT-10**: The local check runs over the 37 owner-held titles and records sanitized
  outcomes (reached milestone / stalled / refused) without ROMs, paths or raw logs.
- [ ] **PRIV-01**: No retail ROM, private path, hash or raw log is committed or uploaded; the
  local receipt is ignored, and any published report is sanitized (labels and outcomes only).

## v2 Requirements

- Broader retail compatibility, saves, audio/video accuracy, controller mapping, and a public
  compatibility matrix after the first-title milestone.

## Out of Scope

| Feature | Reason |
|---------|--------|
| Distributing PIF/IPL/firmware or retail ROMs | Rights stop; the boot path uses the ROM's own IPL3 and HLE. |
| Broad compatibility or hardware-accuracy claims | One title and the first milestone only. |
| A stable release | The owner authorized prereleases; stable releases remain owner-gated. |
| 37-title sweep before admission works | The sweep would only test the refusal path. |

## Traceability

| Requirement | Phase | Status |
|-------------|-------|--------|
| BOOT-10, BOOT-11 | Phase 22 | Complete |
| BOOT-12, PRIV-01 | Phase 23 | Pending |
| COMPAT-10 | Phase 24 | Pending |
