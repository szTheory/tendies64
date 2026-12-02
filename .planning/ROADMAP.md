# Roadmap: Tendies64

## Milestones

- ✅ **v1.0 Verified Headless Core** — Phases 1–6 complete; planning archive 2026-11-15. [Verified scope and history](milestones/v1.0-ROADMAP.md). This is not a software release.
- ✅ **v1.1 Observable Machine** — Phases 7–9 complete 2026-11-20 (VID-04 descoped to v1.2 by owner decision). [Archive](milestones/v1.1-ROADMAP.md), [requirements](milestones/v1.1-REQUIREMENTS.md), [audit](milestones/v1.1-MILESTONE-AUDIT.md), [phase records](milestones/v1.1-phases/). This is not a software release.
- ✅ **v1.2 Embeddable and Playable** — Phases 10–12 complete 2026-11-26 (14 requirements; ABI bound at 1.0, package 1.0.0 as an ABI identity; VID-04 stays deferred). [Archive](milestones/v1.2-ROADMAP.md), [requirements](milestones/v1.2-REQUIREMENTS.md), [audit](milestones/v1.2-MILESTONE-AUDIT.md). Phase directories 10–12 are archived in `.planning/milestones/v1.2-phases/`; the live gate scripts read their PIN-IMPACT records at that fixed path. This is a planning identifier, not a software release.
- ✅ **v1.3 Real Microcode** — Phases 13–15 complete 2026-12-02 (22 requirements; audit status tech_debt, accepted). [Archive](milestones/v1.3-ROADMAP.md), [requirements](milestones/v1.3-REQUIREMENTS.md), [audit](milestones/v1.3-MILESTONE-AUDIT.md). This is a planning identifier, not a software release.
- 📋 **Rolling horizons (v1.3 next, v1.4 near, v1.5 mid, then long)** — refreshed every milestone; see [Rolling Roadmap](#rolling-roadmap-refreshed-2026-12-01).

## Decision Gates

These gates block specific phases. Already decided, so not gates: Apache-2.0 license and a public
repository under szTheory (owner, 2026-11-09).

| ID | Decision | Status / who decides | Default until decided | Blocks |
|----|----------|----------------------|-----------------------|--------|
| D1 | Implementation language, build system, API/ABI | Recorded as the Phase 1 ADR. Self-unblockable, but one-way once core code exists, so it goes in the owner decision batch. Not an owner stop | C17, CMake 3.25+, Ninja, CTest (Rust is the runner-up) | Any core code merging (Phase 1 exit) |
| D2 | `nemu64-test` ROM use in public CI and public artifacts | **Owner stop** (AUTONOMY section 4). Rights not documented (Geneva 9 font, embedded IPL3, compiled crates) | Build and run locally only. No committed ROMs, no uploaded artifacts, no public results derived from it | Public CI lanes and published results in Phases 4-6. Does **not** block local work |
| D3 | IPL3 variant/revision pin and maintenance owner | Resolved in Phase 3 | n64brew/libdragon IPL3 compat pinned to 98154dafd5ac50e74ee09a5de1035d24a53f54f0; source/binary Unlicense reviewed; Tendies64 maintainers own the pin. See Phase 3 primary/provenance and verification records | Phase 3 (BOOT-02) |
| D4 | Copy allowlist beyond ISC, MIT, BSD-3, Unlicense | Open (owner) | Keep the allowlist as written. Link-only zlib host dependencies follow the dependency policy, with notices | Any copy of out-of-list code (e.g. BSD-2, zlib, MIT-0, Apache-2.0 sibling code) |
| D5 | Angrylion-Plus as a local oracle; redistribution of derived expected data | Unknown (owner or legal) | Out-of-tree local runs only. Never copy its code. Derived data stays local | Phase 7 conformance claims that use it |
| D6 | Release channel and versioning | Open (owner) | Research and local implementation continue; nothing is released | Releases at milestone close only |
| D7 | "Tendies64" name clearance | Not trademark-cleared | No branding, logos or store listings | Public branding and store presence |
| D8 | Private commercial-ROM lane (owner-held ROMs, local-only results) | Open (owner) | No private lane | v1.5 promotion. Does **not** block v1.3 or v1.4 |

The standing hard stops in AUTONOMY section 4 apply to every phase: protected content and fixtures
without documented rights; physical-console measurement; PII, credentials and private paths; and
paid services.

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

## Rolling Roadmap (refreshed 2026-12-01)

Priority order: NEXT, NEAR, MID, LONG. Refreshed at every new milestone from a fan-out; milestone ids are planning identifiers, not software versions. Sources: [fan-out synthesis](research/v1.3-fanout/SYNTHESIS.md) and [roadmap lens](research/v1.3-fanout/lens-roadmap.md). No demand evidence exists for any horizon. Headless ROM testing is not claimed as a gap: a neighbouring project (ares-64) documents it in its README, which was read and not run.

**Guardrails.**

- **G1** After the freeze, no ABI break to add a profile, device or error subcode. Behavior changes use new profile ids; the state container stays outside the ABI.
- **G2** Compatibility appears only as per-profile evidence tiers; private-lane results are never public claims.
- **G3** Every open warning-level and carry-in row from the last audit is counted (text staleness is one row). At most 5 enter planning after triage, and each has an owning plan or leaves scope. Carry-ins older than two milestones are closed or moved to Out of Scope.
- **G4** Time budget: the cold hosted macOS gate takes at most 750 s; any new test over 10 s declares `COST` and its lane; the corpus is assembled once per job; work over budget is moved or trimmed before push.
- **G5** At most 3 phases and one owner-decision batch per milestone; at most 12 initial and 15 total plans per phase, 30-36 for the milestone, 40 hard cap; plans at most 4 tasks and about 45 minutes; no decimal plans; independent review per wave in scratch clones; every conditional phase names its fallback.
- **G6** No evidence derived from the producer under test; third-party guest code is input only; emulator-recorded pins are labelled not independent; oracle agreement is not hardware truth.
- **G7** Per-file rights rows before first use, including generated binaries; fetch named files and never clone third-party N64 repositories; commercial content only under a decided private lane.
- **G8** A milestone that targets outside code attempts it in its first phase, and the observed refusal ledger drives later plans.

G3 count at v1.3 scoping, from the [v1.2 audit](milestones/v1.2-MILESTONE-AUDIT.md): seven rows have an owning requirement (DEF-W1-01 and W-5 in CARRY-01; W-8 in API-08; stale text, missing `COST` values, HR-01 with HR-02, and the W-3 security records in CARRY-02). This is above the limit of 5 and is recorded for owner review; it is not an approval. The W-1 empty summary ids are also covered by the GATE-06 lint. T1, T2, T5, T6 and the draft Phase 11 and 12 VALIDATION files are out of scope; the remaining audit rows (bookkeeping, accepted limits and owner-review items) have no owning plan and leave scope.

| Horizon | Milestone and goal | Rationale | Dependencies | Promotion evidence | Blocking decision |
|---------|--------------------|-----------|--------------|--------------------|-------------------|
| NEXT | **v1.3 Real Microcode** (this milestone): pinned, unmodified libdragon `rspq`, mixer and `rdpq` RSP microcode under an authored guest, through SP DMA, DPC and AI on new profiles, with independent expectations and a speed baseline | By code reading no registered profile can run libdragon `rspq`; this is the first guest code not written by the emulator's author, and later horizons need the same semantics | v1.2 profiles and ABI 1.0 | Promoted 2026-12-01: fan-out synthesis; the three microcodes assembled with a host preprocessor and the pinned Binutils on macOS (Linux/GCC equality, full decode and execution unchecked) | None |
| NEAR | **v1.4 libdragon ROM Runner**: a pinned, unmodified libdragon-built ROM boots and reports pass or fail headlessly (new IPL3/ELF admission profile, CPU and OS gaps, toolchain and binary-rights audit, PERF-02 only if measured, release candidate if D6) | First thing an outside developer could run; libdragon's own tests would give third-party expectations | v1.3 semantics; a toolchain route; rights for everything linked into the ROM (newlib, libgcc) | v1.3 close, the refusal ledger, the toolchain and binary-rights audit | None to start; D6 and D7 before anything is published |
| MID | **v1.5 Commercial-Shaped Boot and Private Lane**: HLE boot per CIC profile (EXP-03, 6105 last), Expansion Pak (EXP-01), large ROMs, FlashRAM and accessories (EXP-04/05), a local lane for owner-held ROMs with hash-keyed local results and tier labels | Larger ambition step; private evidence only (G2). EXP-01 moves earlier only if a guest needs 8 MiB | v1.4 runner | v1.4 close; a refusal ledger from real ROMs; measured speed adequate for sweeps | D8 |
| MID (fillers) | Trace front end or GDB stub (PLAY-03); VID-04 RDP differential evidence | Worth more once outside ROMs run | v1.4; for VID-04 also the parallel-rdp per-file rights audit, a cleared corpus and a replay adapter | A named use that needs the tool; the audit result for VID-04 | D5 for VID-04; none for trace or GDB |
| LONG | ACC-01 timing, PAL/MPAL (EXP-02), RTC (EXP-06), JIT (PERF-03), 64DD (EXP-07), optional GPU renderer (PLAY-02), a LibFuturo adapter, public external CI | Each raises an evidence class or widens breadth; none unblocks an earlier horizon | Speed measurements, timing sources and rights, per item | Primary-document timing sources; lockstep digest equality for any JIT; a rights-cleared disk route | D2 for public external CI; rights for 64DD |

Backlog with triggers, unscheduled: VID-11 (`rdpq` standard-mode rectangles, blits and copy alpha compare), ACC-02 (a safe per-file route or a vector mismatch), PLAY-01 (save-state UI, rewind, fast-forward), AUD-06 (compressed-audio VADPCM mixing on a new profile: needs LQV elements 2-14 and VSAR raw elements 8 and 9; cut from v1.3 in writing by plan 13-06, so compressed waveforms refuse and AUD-04's channel set uses raw PCM; trigger: a guest that needs compressed waveforms).

**Owner-decision batches.** Nothing blocks v1.3. D5 is not granted by default (no oracle, VID-04 unscheduled). D2, D4 and D7 are unchanged. D6 (release channel and versioning): a decision is recommended before the v1.4 close; default no release and no tag. D8 (private commercial-ROM lane): needed before v1.5; default no lane. The Phase 12 owner checklist and the recorded exceptions for owner review (nine in `docs/evidence/phase12-qualification.md`) stay pending and non-blocking. Optional, carried from the v1.2 close: whether the owner will ever run test ROMs on their own console.

## Progress

| Milestone | Phases | Status | Completed |
|-----------|--------|--------|-----------|
| v1.0 Verified Headless Core | 1-6 | Complete | 2026-11-15 |
| v1.1 Observable Machine | 7-9 | Complete | 2026-11-20 |
| v1.2 Embeddable and Playable | 10-12 | Complete | 2026-11-26 |
| v1.3 Real Microcode | 13-15 | Complete | 2026-12-02 |
