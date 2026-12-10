# Roadmap: Tendies64

## Milestones

- ✅ **v1.0 Verified Headless Core** — Phases 1–6 complete; planning archive 2026-11-15. [Verified scope and history](milestones/v1.0-ROADMAP.md). This is not a software release.
- ✅ **v1.1 Observable Machine** — Phases 7–9 complete 2026-11-20 (VID-04 descoped to v1.2 by owner decision). [Archive](milestones/v1.1-ROADMAP.md), [requirements](milestones/v1.1-REQUIREMENTS.md), [audit](milestones/v1.1-MILESTONE-AUDIT.md), [phase records](milestones/v1.1-phases/). This is not a software release.
- ✅ **v1.2 Embeddable and Playable** — Phases 10–12 complete 2026-11-26 (14 requirements; ABI bound at 1.0, package 1.0.0 as an ABI identity; VID-04 stays deferred). [Archive](milestones/v1.2-ROADMAP.md), [requirements](milestones/v1.2-REQUIREMENTS.md), [audit](milestones/v1.2-MILESTONE-AUDIT.md). Phase directories 10–12 are archived in `.planning/milestones/v1.2-phases/`; the live gate scripts read their PIN-IMPACT records at that fixed path. This is a planning identifier, not a software release.
- ✅ **v1.3 Real Microcode** — Phases 13–15 complete 2026-12-02 (22 requirements; audit status tech_debt, accepted). [Archive](milestones/v1.3-ROADMAP.md), [requirements](milestones/v1.3-REQUIREMENTS.md), [audit](milestones/v1.3-MILESTONE-AUDIT.md). This is a planning identifier, not a software release.
- 🚧 **v1.4 Libdragon ROM Runner** — Phases 16–18. The owner accepted scope on 2026-12-04. See the [Rolling Roadmap](#rolling-roadmap-refreshed-2026-12-04).

## Decision Gates

These gates block specific phases. Already decided, so not gates: Apache-2.0 license and a public
repository under szTheory (owner, 2026-11-09).

| ID | Decision | Status / who decides | Default until decided | Blocks |
|----|----------|----------------------|-----------------------|--------|
| D1 | Implementation language, build system, API/ABI | Recorded as the Phase 1 ADR. Self-unblockable, but one-way once core code exists, so it goes in the owner decision batch. Not an owner stop | C17, CMake 3.25+, Ninja, CTest (Rust is the runner-up) | Any core code merging (Phase 1 exit) |
| D2 | `nemu64-test` ROM use in public CI and public artifacts | **Owner stop** (AUTONOMY section 4). Rights not documented (Geneva 9 font, embedded IPL3, compiled crates) | Existing qualified local routes retain their limits. No committed ROMs, uploaded artifacts or public results derived from the suite. | Public external diagnostic CI and the publication of derived results |
| D3 | IPL3 variant/revision pin and maintenance owner | Resolved in Phase 3 | n64brew/libdragon IPL3 compat pinned to 98154dafd5ac50e74ee09a5de1035d24a53f54f0; source/binary Unlicense reviewed; Tendies64 maintainers own the pin. See Phase 3 primary/provenance and verification records | Phase 3 (BOOT-02) |
| D4 | Copy allowlist beyond ISC, MIT, BSD-3, Unlicense | Open (owner) | Keep the allowlist as written. Link-only zlib host dependencies follow the dependency policy, with notices | Any copy of out-of-list code (e.g. BSD-2, zlib, MIT-0, Apache-2.0 sibling code) |
| D5 | Angrylion-Plus as a local oracle; redistribution of derived expected data | Unresolved (owner or legal) | Hold oracle use pending authority and the per-file rights audit. Keep any separately authorized local work out of tree and its data local. | VID-04 oracle work and claims that use it |
| D6 | Release channel and versioning | Open (owner) | Research and local implementation continue; nothing is released | Releases at milestone close only |
| D7 | "Tendies64" name clearance | Not trademark-cleared | No branding, logos or store listings | Public branding and store presence |
| D8 | Private commercial-ROM lane (owner-held ROMs, local-only results) | Open (owner) | No private lane | Any private commercial-ROM lane, a conditional v1.6+ candidate |

The standing hard stops in AUTONOMY section 4 apply to every phase: protected content and fixtures
without documented rights; physical-console measurement; PII, credentials and private paths; and
paid services.

## v1.4 — Libdragon ROM Runner

### Overview

v1.4 takes one project-authored libdragon application from an audited normal build through a prepared IPL3-entry state in the production headless runner. It builds on the completed v1.3 runner and device evidence. The result covers the exact ROM, build, profile and contract. Scope excludes arbitrary ROM/ELF loading, PIF cold boot, public upstream diagnostics, physical validation and broad compatibility or market-gap claims. The Phase 10–12 and Phase 13–15 archives stay at their fixed paths.

## Phases

<details>
<summary>✅ v1.1 Observable Machine (Phases 7–9) — COMPLETE 2026-11-20</summary>

- [x] Phase 7: RDP Reference Renderer and VI Scanout (12/12 milestone plans) — completed 2026-11-20; Plan 07-13 and VID-04 deferred to v1.2
- [x] Phase 8: Audio Interface and Raw Capture (5/5 plans) — completed 2026-11-19
- [x] Phase 9: Controller, Save Media and Replay (13/13 plans) — completed 2026-11-20

</details>

<details>
<summary>✅ v1.2 Embeddable and Playable (Phases 10–12) — COMPLETE 2026-11-26</summary>

- [x] Phase 10: Carry-in Closure Before the Freeze (21/21 plans) — completed 2026-11-25
- [x] Phase 11: Installed Consumer and Freeze Candidate (29/29 plans) — completed 2026-11-26
- [x] Phase 12: Minimal Host, Playable Homebrew and Final Bind (18/18 plans) — completed 2026-11-26

Full phase details, success criteria and plan lists: [v1.2 archive](milestones/v1.2-ROADMAP.md). Cold gate-macos of the final head: 606 s of 900 s (F-142).

</details>

<details>
<summary>✅ v1.3 Real Microcode (Phases 13–15) — COMPLETE 2026-12-02</summary>

- [x] Phase 13: Corpus and Queue Transport (17/17 plans) — completed 2026-12-01
- [x] Phase 14: Mixer to the Audio Interface (8/8 plans) — completed 2026-12-02
- [x] Phase 15: rdpq Command Stream and Close (13/13 plans) — completed 2026-12-02

Full phase details, success criteria and plan lists: [v1.3 archive](milestones/v1.3-ROADMAP.md). 22 requirements satisfied; cold gate-macos of the final head: 689 s of 750 s (run 46959472723). Phase directories 13–15 are archived in `.planning/milestones/v1.3-phases/`. Claim: unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest. No tag, no release (D6).

</details>

- [x] **Phase 16: Audited Guest Build and First Run** - Build and audit one authored ROM, then record its first bounded result or refusal through the production runner. (completed 2026-12-05)
- [x] **Phase 17: Exact ROM Boot and Bounded Result** - Run that ROM through its guest IPL3 path on one additive profile and return a bounded guest verdict.
- [ ] **Phase 18: Qualification and Claim Boundaries** - Verify exact results, negative controls, prior-profile continuity and CI cost, then bind the claim to its evidence.

## Phase Details

### Phase 16: Audited Guest Build and First Run

**Goal**: A developer can reproduce one rights-cleared authored standard ROM and inspect its first bounded attempt through the production runner.

**Depends on**: Nothing

**Requirements**: TOOL-01, RIGHTS-01, GATE-07

**Success Criteria** (what must be TRUE):

1. The carry-in ledger accounts for each v1.3 audit and CARRY-02 row. The five selected rows have an owning plan scope and the rest have an explicit disposition.
2. The build record identifies the exact stable libdragon source, matching toolchain package and SHA-256, each executed tool and the normal `n64.mk` recipe with explicit `N64_ROM_HEADER`. It identifies the resulting canonical big-endian `.z64`, exact source-derived font-free IPL3/header and packaged ELF.
3. The rights ledger covers source, package and tools before acquisition or use, reasonably identifiable link and asset inputs before the build, and actual linked library/runtime members, IPL3 and generated assets before execution. Any unresolved rights stop use of the affected artifact. The ledger records the permitted artifact lane.
4. After the pre-use checks, the exact built standard ROM is sent through the production runner and supervisor for the first bounded attempt. The independently expected output, completion event and case inventory are recorded before execution. Retain the earliest admission/boot refusal or terminal outcome; do not report a guest pass unless the specified guest path ran and met its contract. This attempt precedes speculative CPU or OS changes.

**Plans**: 8/8 plans complete
- [x] 16-01-PLAN.md
- [x] 16-02-PLAN.md
- [x] 16-03-PLAN.md
- [x] 16-04-PLAN.md
- [x] 16-05-PLAN.md
- [x] 16-06-PLAN.md
- [x] 16-07-PLAN.md
- [x] 16-08-PLAN.md

- [ ] [16-01-PLAN.md](phases/16-audited-guest-build-and-first-run/16-01-PLAN.md) — Qualify the pinned SDK, official toolchain and build inputs.
- [ ] [16-02-PLAN.md](phases/16-audited-guest-build-and-first-run/16-02-PLAN.md) — Author one guest and seal its independent expectation and case inventory.
- [x] [16-05-PLAN.md](phases/16-audited-guest-build-and-first-run/16-05-PLAN.md) — Establish the symmetric 29-profile baseline for W2.
- [x] [16-06-PLAN.md](phases/16-audited-guest-build-and-first-run/16-06-PLAN.md) — Review the intake, guest contract and baseline in scratch archives before the build.
- [x] [16-03-PLAN.md](phases/16-audited-guest-build-and-first-run/16-03-PLAN.md) — Build and audit the font-free boot image and standard ROM, then seal its local manifest and completion event.
- [x] [16-07-PLAN.md](phases/16-audited-guest-build-and-first-run/16-07-PLAN.md) — Review the committed build and local-use seal in scratch archives before execution.
- [x] [16-04-PLAN.md](phases/16-audited-guest-build-and-first-run/16-04-PLAN.md) — Preserve the first supervised result and reproduce the original ROM.
- [x] [16-08-PLAN.md](phases/16-audited-guest-build-and-first-run/16-08-PLAN.md) — Review the original result and clean rebuild in scratch archives before phase close.

Phase 16 records the 29-ID baseline before the first profile or behavior change. Keep the first attempt early, with only the exact intake/setup needed to observe it. The current fixture boundary may refuse the standard ROM before guest progress. Preserve that first result, then implement support for the exact custom IPL3/ELF route in Phase 17 and retry the same guest. If provenance or rights cannot be resolved, halt the candidate and batch the specific owner decision. If the guest completes through an already available compliant route, drop speculative core work.

The schema-checked phase-local manifest, run binding and build ledger record the exact artifact identities and local-only custody. The root fixture manifest and its oracle-request identity remain pinned. Independent reviews of the committed source and evidence in each implementation wave gate the next wave and phase close.

### Phase 17: Exact ROM Boot and Bounded Result

**Goal**: A developer can run the exact authored standard ROM through the guest-executed font-free IPL3 and its embedded ELF under one named profile, with a decisive guest result within a deterministic bound.

**Depends on**: Phase 16

**Requirements**: BOOT-05, RUN-08, RUN-09, CORE-08

**Success Criteria** (what must be TRUE):

1. The supervised production runner admits the exact ROM under one additive NTSC/cartridge/4 MiB profile. Guest-visible progress shows the named prepared IPL3-entry state, execution of the exact custom font-free IPL3, and handoff to the packaged ELF through the guest loader.
2. Changed-content or wrong-digest, malformed, truncated, oversized and wrong-profile fixtures reaching the production admission path are refused before guest progress and leave machine state unchanged.
3. The supervised run reports a pass only when independently expected output and a build-bound completion event both occur within a guest-tick cap. The versioned contract reports guest progress, guest verdict and host/runner status separately and preserves existing result meanings, including v2.
4. Any CPU or OS change traces to the first reached refusal and an independently checked, reached operation. Changed machine behavior is isolated to the new profile, whose boot and device policy strings identify the actual behavior. Older profile identities, behavior and ABI remain stable.

**Plans**: 24/28 plans executed total — 12 initial (17-01..17-12) + 16 gap-closure (17-13..17-28; 17-21 superseded; 17-26 halted; 17-27/17-28 planned)
- [ ] 17-21-PLAN.md
**Wave 1**
- [x] 17-01-PLAN.md — Add the named prepared machine profile.

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 17-02-PLAN.md — Review the prepared core independently.

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 17-03-PLAN.md — Generate an opt-in fixture row from sealed local records.
- [x] 17-04-PLAN.md — Define and test a separate bounded run contract.

**Wave 4** *(blocked on Wave 3 completion)*
- [x] 17-05-PLAN.md — Review the binding and result contract independently.

**Wave 5** *(blocked on Wave 4 completion)*
- [x] 17-06-PLAN.md — Connect the opt-in production supervisor and runner.

**Wave 6** *(blocked on Wave 5 completion)*
- [x] 17-07-PLAN.md — Review the exact production launch conditions.

**Wave 7** *(blocked on Wave 6 completion)*
- [x] 17-08-PLAN.md — Observe the sole reviewed exact candidate attempt.

**Wave 8** *(blocked on Wave 7 completion)*
- [x] 17-09-PLAN.md — Independently review the attempt and all prior profile identities.

**Wave 9** *(owner authorized one corrected local attempt after Wave 8 review)*
- [x] 17-10-PLAN.md — Run one corrected, bounded local candidate invocation and preserve its result.

**Wave 10** *(review complete; guest criteria remain blocked)*
- [x] 17-11-PLAN.md — Independently review attempt 02 and decide whether Phase 17's guest criteria passed.

**Wave 11** *(local attempts authorized within the reviewed scope)*
- [x] 17-12-PLAN.md — Use the corrected v1 fixture identity and input bindings for local attempt 03; continue with evidence-based corrections if needed.

**Gap closure** *(verification gaps_found on success criterion 1: ELF handoff)*
- [x] 17-13-PLAN.md — Independently review the attempt-03 receipt and the exact stage2 DMA failure; record the gating next_step.
- [x] 17-14-PLAN.md — Correct the observer stage-2 DMA detection (PI DRAM mask + PI_ISSUE-before-length-write ordering) and lock it with a synthetic regression.
- [x] 17-15-PLAN.md — Re-run the corrected-observer candidate as attempt 04 with T64_REAL_KEEP_WORKSET=1 and preserve the honest outcome.
- [x] 17-16-PLAN.md — Instrument the observer PI-completion validation and run attempt 05 to isolate the step-state vs transferred-RDRAM digest sub-condition with observed vs expected values.
- [x] 17-17-PLAN.md — Capture the ordered PI step-event trace in one instrumented attempt and record, with observed values, exactly why pi_write_step is 0 at PI_COMPLETE (diagnose only).
- [x] 17-18-PLAN.md — Fix the observer PI-completion classification (completion dispatch + durable machine-state completion gate), locked RED-first.
- [x] 17-19-PLAN.md — Run attempt-07 with the fixed observer and record the honest new-frontier outcome (ELF handoff or the next real condition).
- [x] 17-20-PLAN.md — Add a non-qualifying diagnostic bound and measure the completion tick in one attempt-08 run (owner-authorized measure-then-re-pin).
- [~] 17-21-PLAN.md — Re-pin the qualifying bound from the measured tick (SUPERSEDED: attempt-08 stalled early with no completion tick, so its precondition always halts; do not execute).
- [x] 17-22-PLAN.md — Record the core's terminal stop (a shifted core_stop) and separate observer failure from core stop; fix the relocated decompress-call recognition (diagnostic only, no core change).
- [x] 17-23-PLAN.md — Run diagnostic attempt 09 with the core-stop/trace instrumentation and record the real terminal stop.
- [x] 17-24-PLAN.md — Model the profile-gated PIF-RAM window (0x1fc007c0..0x1fc007ff) for the Phase 17 profile; first CORE-08 core change.
- [x] 17-25-PLAN.md — Run bounded attempt 10 with the PIF-RAM window and record the honest next stop.
- [x] 17-26-PLAN.md — Diagnose the SP read-DMA refusal with a runner-side ordered SP trace and one bounded attempt-11 (diagnostic only, no core change).
- [x] 17-27-PLAN.md — Implement the faithful per-beat zero-read model for the Phase 17 profile and fix the SP-log tail instrumentation.
- [x] 17-28-PLAN.md — Rebuild, run the cheap ladder, and make one bounded diagnostic attempt-12.

Apply only the semantics required by the next reached operation. If a compliant run reaches the contract without core changes, qualify that path. If a real refusal calls for scope outside the accepted milestone or its limits, retain the evidence and surface the scope decision before widening work.

### Phase 18: Qualification and Claim Boundaries

**Goal**: A developer can reproduce and audit the exact result and see which claims the software evidence supports.

**Depends on**: Phase 17

**Requirements**: EVID-01, QUAL-01, QUAL-02, CLAIM-01

**Success Criteria** (what must be TRUE):

1. The production runner, report parser and supervisor distinguish guest failure, wrong output, missing output or completion, deterministic guest-tick timeout, admission or execution refusal, output overflow, and malformed reports or process/wall-time harness failure. Each exercised control reaches its intended class, and none yields a pass.
2. The receipt binds the exact ROM/IPL3, authored source revision, SDK/toolchain, build recipe, machine profile/descriptor, pre-run independent expected-result contract, runner build, command, guest bound and canonical observations. The case inventory is complete, and actual hosted run IDs identify the qualifying jobs and evidence allowed by the artifact lane.
3. The before-and-after sweep checks all 29 prior registered profile IDs and preserves their pinned identity and digest behavior. Fresh ASan/UBSan records cover changed core, admission and parser paths before qualification. Cheap actual-entry checks and local Linux `act` preflight precede hosted CI, and the cold macOS gate stays within 750 seconds.
4. Active claims and profile limits reflect the exact new prepared-entry profile, tested artifact, build and software evidence tier. They record R-1 (the composite guest draws no pixels on the si-v3 family and the differential compares audio/save only after the first video packet) and R-2 (triangle evidence covers edge-only opcode `0x08`). The state-container spec accurately states that the runner does not expose state-27 export.

**Plans**: 6/15 plans executed
- [x] 18-01-PLAN.md
- [x] 18-02-PLAN.md
- [x] 18-03-PLAN.md
- [x] 18-04-PLAN.md
- [x] 18-05-PLAN.md
- [x] 18-06-PLAN.md
- [ ] 18-07-PLAN.md
- [ ] 18-08-PLAN.md
- [ ] 18-09-PLAN.md
- [ ] 18-10-PLAN.md
- [ ] 18-11-PLAN.md
- [ ] 18-12-PLAN.md
- [ ] 18-13-PLAN.md
- [ ] 18-14-PLAN.md
- [ ] 18-15-PLAN.md
- [ ] [18-01-PLAN.md](phases/18-qualification-and-claim-boundaries/18-01-PLAN.md) — Pre-register the long-form contract and obtain one qualifying guest result.
- [ ] [18-02-PLAN.md](phases/18-qualification-and-claim-boundaries/18-02-PLAN.md) — Independently review the tracer in a scratch clone.
- [ ] [18-03-PLAN.md](phases/18-qualification-and-claim-boundaries/18-03-PLAN.md) — Add the supervisor-level guest-bound control and bind all eight classes.
- [ ] [18-04-PLAN.md](phases/18-qualification-and-claim-boundaries/18-04-PLAN.md) — Add the portable sweep output and capture the before 29-ID receipt.
- [ ] [18-05-PLAN.md](phases/18-qualification-and-claim-boundaries/18-05-PLAN.md) — Run the changed-path ASan/UBSan subset with a detection control.
- [ ] [18-06-PLAN.md](phases/18-qualification-and-claim-boundaries/18-06-PLAN.md) — Independently review the controls, continuity, and sanitizer evidence.
- [ ] [18-07-PLAN.md](phases/18-qualification-and-claim-boundaries/18-07-PLAN.md) — Build and register the strict qualification receipt validator.
- [ ] [18-08-PLAN.md](phases/18-qualification-and-claim-boundaries/18-08-PLAN.md) — Correct the active claims, profile limits, and stale documentation.
- [ ] [18-09-PLAN.md](phases/18-qualification-and-claim-boundaries/18-09-PLAN.md) — Independently review the validator and claim corrections.
- [ ] [18-10-PLAN.md](phases/18-qualification-and-claim-boundaries/18-10-PLAN.md) — Run the local preflight and explicit act parse/wiring check.
- [ ] [18-13-PLAN.md](phases/18-qualification-and-claim-boundaries/18-13-PLAN.md) — Push and record the warm hosted pair with the cold projection.
- [ ] [18-11-PLAN.md](phases/18-qualification-and-claim-boundaries/18-11-PLAN.md) — Run the after sweep and write the complete receipt and status note.
- [ ] [18-14-PLAN.md](phases/18-qualification-and-claim-boundaries/18-14-PLAN.md) — Measure the cold macOS gate on the pushed code head.
- [ ] [18-15-PLAN.md](phases/18-qualification-and-claim-boundaries/18-15-PLAN.md) — Audit the final HEAD, confirm the gate, and triage open PRs.
- [ ] [18-12-PLAN.md](phases/18-qualification-and-claim-boundaries/18-12-PLAN.md) — Perform the final independent review and source audit.

Qualification uses a local guest lane until its rights record authorizes a specific hosted route. In the local-only case, retain the exact guest result locally and use the permitted hosted regression jobs as separately identified evidence. If measured cost exceeds the gate, narrow or move eligible work before push while retaining every required control. At close, audit final HEAD, confirm main is green and triage open PRs. D6 governs release from the exact tested artifact.

## Carry-In Reconciliation

GATE-07 selects **five** G3 rows. The named plan scopes below must resolve to concrete plan IDs during phase planning. This ledger covers the [v1.3 audit](milestones/v1.3-MILESTONE-AUDIT.md) and the [CARRY-02 closure](../docs/evidence/phase15-carry.md).

| v1.3 audit row | Disposition for v1.4 | Owning plan scope or reopen trigger |
|----------------|----------------------|-------------------------------------|
| F-143 aarch64 Linux compile preflight | Redesign deferred. Keep its evidence limit and use an already audited supported Linux `act` image for local preflight. | Hosted Linux remains authoritative. Revisit only on a measured preflight problem. |
| Phase 13 17-plan exception | Historical and out of scope. | Apply the current G5 caps. |
| PERF-01 qtrace/qmix-only coverage | Deferred. | Revisit an additional workload only when a named measurement informs a decision. |
| Stale qmix source metadata | Deferred. | Correct narrow metadata only if the existing receipt is used. Its SHA remains binding. |
| W1 state-27 runner export documentation | **Selected — 1.** Correct the live overstatement in the state-container spec. Runner support stays out of scope. | Phase 18, active claim and documentation corrections. |
| W2 prior profile digest sweep | **Selected — 2.** Rebase the sweep on all 29 registered IDs before changing the profile or core behavior, then repeat at close. | [Phase 16, Plan 05](phases/16-audited-guest-build-and-first-run/16-05-PLAN.md). Phase 18 reruns it in qualification. |
| W3 stale ASan/UBSan evidence | **Selected — 3.** Obtain fresh coverage of the changed core/admission/parser surfaces and hostile inputs. | Phase 18, changed-path sanitizer qualification. |
| W4 missing active R-1/R-2 limits | **Selected — 4.** Correct the live limits in v1.3 claims and profile limits to match reached evidence. | Phase 18, active claim and documentation corrections. |
| W5 descriptor policy strings | **Selected — 5.** Name the actual AI/RDP and boot policy in the new descriptor and preserve the registered descriptors. | Phase 17, additive profile and its identity checks. |
| Claim list and missing v1.3 hosted IDs | Historical retrofit out of scope. | The complete v1.4 receipt and claim inventory are new EVID-01/CLAIM-01 work. Preserve the original v1.3 run record. |
| 28 judgment-tier verification items | Retain the disclosed non-blocking owner-attested items. | Existing owner decision gates apply to any new activity. |
| 31-file dated-text sweep | Out of scope as one text-staleness row. | W1/W4 corrections are limited to the named active evidence overstatements. |
| 63 deferred Phase 11/12 security IDs | Out of scope under the G3 age rule. Retain their unverified status. | Review the new ROM/tool/admission/report surface under the current workflow. |
| Two archived planning record readers | Deferred. | Revisit only if an authorized change alters a reader or its necessary inputs. Both existing archive paths are fixed. |
| `abi11-scratch-seed.sh` | Out of scope. | Revisit only if it breaks a gate or is directly touched. |

| CARRY-02 row | Disposition for v1.4 |
|--------------|----------------------|
| ST-1 facade header | Closed in v1.3 by the ABI 1.1 amendment. |
| ST-2 freeze-candidate copy | Closed in v1.3 by the ABI 1.1 amendment. |
| ST-3 API control sentence | Closed in v1.3 by the ABI 1.1 amendment. |
| ST-4 archived pump-count remark | Closed as documented historical wording. Preserve the archived record. |
| `runner.cpu-diagnostic` COST | Closed with measured COST and hosted receipts. |
| `unit.core.state.import-v26-hostile` COST | Closed with measured COST and hosted receipts. |
| `runner.state-export` COST | Closed with measured COST and hosted receipts. |
| HR-01 host-pump stop list | Closed in v1.3 with corrected stop names and qualification. |
| HR-02 title comparator missing-script control | Closed in v1.3 with the control and qualification. |
| Phase 11 security filing | Closed in v1.3. Its 28 deferred IDs remain unverified and are covered by the audit disposition above. |
| Phase 12 security filing | Closed in v1.3. Its 35 deferred IDs remain unverified and are covered by the audit disposition above. |

## Rolling Roadmap (refreshed 2026-12-04)

Milestone IDs are planning identifiers. The owner accepted the narrow NEXT scope on 2026-12-04. The later horizons are candidates that need the listed evidence. The documented headless runner in ares-64 is prior art. Tendies64's proposed value is a reproducible result tied to an exact artifact, build and profile. See the [v1.4 fan-out synthesis](research/v1.4-fanout/SYNTHESIS.md) and [rolling roadmap lens](research/v1.4-fanout/lens-rolling-roadmap.md).

| Horizon | Milestone and goal | Rationale | Dependencies | Promotion evidence | Owner decision gates |
|---------|--------------------|-----------|--------------|--------------------|----------------------|
| NEXT | **v1.4 Libdragon ROM Runner** — one project-authored rights-cleared `.z64` reaches a supervised result under one named profile. | v1.3 ran unmodified RSP microcode driven by authored fixtures. An SDK-built application completing through its packaged boot path is the next missing evidence. | v1.3 runner and core, stable SDK/toolchain, audited exact source-derived font-free IPL3/header and generated-ROM closure, G3 reconciliation. | Approved scope plus a pinned build and rights ledger, independent guest contract, real supervised result and controls, prior-profile continuity and permitted hosted evidence. | Unresolved source/artifact rights halt the candidate. Keep guest artifacts local until separately cleared for a hosted lane. D2/D4 still apply, D6 controls tags and releases, D7 controls branding. |
| NEAR | **v1.5 Refusal-led Guest Breadth** — one additional guest or behavior cluster chosen from a concrete refusal and named consumer need. | A distinct reached operation can demonstrate that the runner and evidence contract support another useful case. | v1.4 close, refusal ledger, named consumer and exact rights-cleared fixture. | An independent expectation for the new operation, preservation of the first guest and prior profile/result semantics, and fresh changed-path digest/sanitizer evidence. | Existing rights and publication stops apply. D8 remains closed to private commercial-ROM work unless separately decided. |
| MID | **v1.6+ Commercial-shaped Paths** — consider HLE boot variants, 8 MiB, larger ROMs, FlashRAM, accessories or an optional private lane when an identified guest requires them. | Defers additional machine variants until a lawful guest demonstrates the need and distinguishes their behavior. | Refusal-led need, primary sources for boot/device policy and lawful fixtures. | New exact machine profiles, independent expectations, rights audit and retained affected-guest evidence. | D8 must be resolved before any owner-held or commercial ROM enters a private lane. Protected-input and physical-console stops remain in force. |
| LONG | **Evidence-triggered Breadth** — PAL/MPAL/RTC, 64DD, JIT/GPU, RDP differential work, external diagnostics and LibFuturo. | Each adds a new behavior, integration or evidence class that needs a concrete use case. | Named guest or consumer, documented behavior and rights, and a measured bottleneck for performance work. | Primary evidence and independent expectations, additive profiles and prior-behavior continuity, measured speed and lockstep evidence for optimized paths, lawful disk fixtures for 64DD. | D2 gates public external diagnostics. D5 plus per-file audit gates oracle work. D4, D6, D7 and D8 and protected-input and physical-console stops apply when relevant. |

Unscheduled work keeps a concrete trigger. VID-11 needs reached rectangles/blits or copy-alpha behavior, ACC-02 needs a safe per-file source or a vector mismatch, AUD-06 needs a guest with compressed waveforms, and host/replay/trace tools need a named consumer. The Phase 12 controller checklist and prior judgment-tier items remain non-blocking owner-attested records.

### Guardrails

- **G1** Keep the public C ABI stable. Use additive profile IDs for behavior changes and keep the state container outside the ABI.
- **G2** Scope claims to exact profiles and evidence tiers. Keep private-lane results private.
- **G3** Count every open warning/carry-in row. Select at most five, count text staleness once, and close or move rows older than two milestones out of scope. The reconciliation above is the v1.4 ledger.
- **G4** Keep the cold hosted macOS gate at or below 750 seconds. Set COST and a named lane for new tests over 10 seconds. Assemble the corpus once per job. Use cheap provenance, PII, manifest, inventory and actual-entry checks and local Linux `act` before hosted CI. Use measurements to justify new build or CI cost.
- **G5** At most three phases and one owner-decision batch. Target 30–36 plans with 40 as the hard ceiling, at most 12 initial and 15 total plans per phase, and at most four tasks and about 45 minutes per plan. Use integer plan numbers, independent review per wave in scratch clones, and a fallback for conditional work. The v1.3 17-plan exception was specific to that milestone. Cut optional performance measurement and polish before asking for a scope decision about a must-have.
- **G6** Derive expectations independently before the first run. Label emulator-observed values as regression pins.
- **G7** Audit per-file provenance, rights and the generated-binary composition before use. Fetch named files at pinned revisions and keep existing reviewed fixture pins intact. Never clone third-party N64 repositories. Protected inputs and public third-party diagnostic artifacts remain subject to the standing stops.
- **G8** Make the first rights-cleared guest attempt in Phase 16 and record the first refusal before CPU or OS implementation proceeds. Keep the exact-fixture scope, prepared IPL3 entry and separately bounded guest and host outcomes.

## Progress

| Phase | Plans Complete | Status | Completed |
|-------|----------------|--------|-----------|
| 16. Audited Guest Build and First Run | 8/8 | Complete    | 2026-12-05 |
| 17. Exact ROM Boot and Bounded Result | 24/25 | In Progress | - |
| 18. Qualification and Claim Boundaries | 6/15 | In Progress | - |
