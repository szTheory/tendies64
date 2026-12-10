# Requirements: Tendies64

**Defined:** 2026-12-04  
**Core Value:** Every Tendies64 support claim is backed by a named profile, pinned build and reproducible, rights-cleared guest result.

## v1 Requirements

Requirements for milestone v1.4, **Libdragon ROM Runner**. Scope and evidence rationale are in [the v1.4 fan-out synthesis](research/v1.4-fanout/SYNTHESIS.md).

### Toolchain and Rights

- [x] **TOOL-01**: The authored guest is built with an exact stable libdragon source revision, matching toolchain identity and digest, recorded build recipe, and canonical standard N64 ROM output.
- [x] **RIGHTS-01**: Before acquiring or using build inputs or running/publishing the generated ROM, the project records provenance and rights for the selected SDK, toolchain package and executed tools, IPL3, linked library/runtime members, and generated assets; any unresolved rights stop that artifact's use.

### Boot and Runner

- [x] **BOOT-05**: The production runner admits only the exact canonical ROM fixture under one additive named profile and executes its production IPL3/embedded-ELF path from a named prepared IPL3-entry state; it does not host-load the ELF or claim PIF/cold-console boot.
- [x] **RUN-08**: Wrong, malformed, oversized, or wrong-profile content is refused before guest progress and leaves machine state unchanged.
- [x] **RUN-09**: The supervised run has a guest-tick bound and a versioned guest-result contract requiring independently expected output plus an explicit terminal completion event; guest progress, guest verdict, and host/runner failures remain separate outcomes.
- [x] **CORE-08**: Any CPU or OS behavior added for the guest is justified by its first observed refusal and is isolated to a new profile where behavior differs; shipped profile behavior remains unchanged.

### Evidence and Qualification

- [x] **EVID-01**: The result record binds the exact ROM, source revision, toolchain/build, machine profile, expected-result contract, and runner build; expected values are recorded independently before the first emulator run.
- [x] **QUAL-01**: Negative controls prove that wrong expected output, missing completion, guest timeout, refusal, and harness failure cannot produce a pass or be conflated with one another.
- [ ] **QUAL-02**: Profile identity checks are rebased on all 29 registered IDs, and changed core/admission/parser paths receive fresh ASan/UBSan evidence before qualification.
- [x] **CLAIM-01**: Active claims and profile limits correct the applicable v1.3 R-1/R-2 debt and name the new profile's actual behavior; claims are limited to the exact software artifact and evidence and do not imply hardware accuracy or broad compatibility.
- [x] **GATE-07**: Before phase planning, v1.3 carry-ins are re-triaged row by row; no more than five G3 rows enter v1.4, and each selected row has an owning plan or an explicit out-of-scope disposition.

## v2 Requirements

Deferred until a concrete guest or user need promotes them with the required evidence:

### Broader Guest Support

- **GUEST-01**: Additional libdragon-built guests and behavior families beyond the single v1.4 authored guest.
- **BOOT-06**: Original PIF/CIC or general cold-console boot behavior.
- **CORE-09**: General CPU/OS compatibility beyond the exact behavior reached by the v1.4 guest.

### Broader Machine Profiles

- **PROFILE-01**: Additional regions, Expansion Pak, accessories, 64DD, or other optional hardware profiles.
- **PERF-04**: Performance work beyond measuring the named v1.4 workload with output held constant.

## Out of Scope

| Feature | Reason |
|---------|--------|
| Arbitrary caller-provided ROM or ELF loading | v1.4 qualifies one exact, rights-audited ROM through the existing fixture/supervisor boundary. |
| Upstream diagnostic ROMs or their public results | D2 rights authority remains unresolved; an authored guest is the v1.4 route. |
| Protected PIF/IPL/CIC, commercial ROMs, saves, or 64DD content | Requires documented rights; no such material is needed for this authored proof. |
| Physical-console testing or claims of hardware accuracy | Explicit owner stop; software evidence is not hardware evidence. |
| Broad game/libdragon compatibility or a market-gap claim | One guest proves only its exact contract; headless N64 testing already exists elsewhere. |
| RDP oracle work, commercial-ROM private lane, and public release/tag | D5, D8, and D6 remain unresolved owner decisions and do not block this milestone. |

## Traceability

Each v1 requirement has one owning phase. The [roadmap](ROADMAP.md#phase-details) records observable completion criteria and the [carry-in ledger](ROADMAP.md#carry-in-reconciliation) records the GATE-07 dispositions.

| Requirement | Phase | Status |
|-------------|-------|--------|
| TOOL-01 | Phase 16 | Complete |
| RIGHTS-01 | Phase 16 | Complete |
| BOOT-05 | Phase 17 | Complete |
| RUN-08 | Phase 17 | Complete |
| RUN-09 | Phase 17 | Complete |
| CORE-08 | Phase 17 | Complete |
| EVID-01 | Phase 18 | Complete |
| QUAL-01 | Phase 18 | Complete |
| QUAL-02 | Phase 18 | Pending |
| CLAIM-01 | Phase 18 | Complete |
| GATE-07 | Phase 16 | Complete |

**Coverage:**
- v1 requirements: 11 total
- Mapped to phases: 11
- Unmapped: 0

---
*Requirements defined: 2026-12-04*
*Last updated: 2026-12-04 after v1.4 roadmap mapping*
