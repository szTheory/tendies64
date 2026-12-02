# Roadmap: Tendies64

## Milestones

- ✅ **v1.0 Verified Headless Core** — Phases 1–6 complete; planning archive 2026-11-15. [Verified scope and history](milestones/v1.0-ROADMAP.md). This is not a software release.
- ✅ **v1.1 Observable Machine** — Phases 7–9 complete 2026-11-20 (VID-04 descoped to v1.2 by owner decision). [Archive](milestones/v1.1-ROADMAP.md), [requirements](milestones/v1.1-REQUIREMENTS.md), [audit](milestones/v1.1-MILESTONE-AUDIT.md), [phase records](milestones/v1.1-phases/). This is not a software release.
- ✅ **v1.2 Embeddable and Playable** — Phases 10–12 complete 2026-11-26 (14 requirements; ABI bound at 1.0, package 1.0.0 as an ABI identity; VID-04 stays deferred). [Archive](milestones/v1.2-ROADMAP.md), [requirements](milestones/v1.2-REQUIREMENTS.md), [audit](milestones/v1.2-MILESTONE-AUDIT.md). Phase directories 10–12 are archived in `.planning/milestones/v1.2-phases/`; the live gate scripts read their PIN-IMPACT records at that fixed path. This is a planning identifier, not a software release.
- 🚧 **v1.3 Real Microcode** — Phases 13–15; planned 2026-12-01. 22 requirements mapped; scope refined by [fan-out](research/v1.3-fanout/SYNTHESIS.md) 2026-12-01. This is a planning identifier, not a software release.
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

## v1.3 Real Microcode

**Milestone Goal:** Pinned, unmodified libdragon `rspq`, mixer and `rdpq` RSP microcode, built from
source at fetch time and driven by an authored guest, runs through the SP DMA, DPC and AI paths on
new additive profiles, with independently derived pixel and sample expectations and a first measured
speed baseline.

**Ordering rule (fan-out 2026-12-01):** queue transport first, then the mixer (fewest new semantics,
first end-to-end output), then `rdpq` (largest and least bounded; a written cut list protects the
close). Per G8, Phase 13 attempts the real microcode, and the observed refusal ledger (the static
scan plus the refusals seen when the queue tracer runs) drives the plans of Phases 14 and 15.

**Not scheduled:** VID-04 or any RDP oracle (D5 is not granted), the libdragon CPU runtime and ROM
boot (v1.4), and the Expansion Pak (EXP-01).

- [x] **Phase 13: Corpus and Queue Transport** - Gate and process tooling, the pinned microcode corpus, ABI 1.1 with one new profile family, and the queue kernel running under an authored guest (completed 2026-12-01)
- [x] **Phase 14: Mixer to the Audio Interface** - The unmodified mixer produces expected samples through AI raw capture, deterministically, with a first speed baseline (completed 2026-12-02)
- [x] **Phase 15: rdpq Command Stream and Close** - The unmodified rdpq overlay drives DPC to checked pixels, then bounded claims, the cold gate measurement and the carry-ins close the milestone (completed 2026-12-02)

**Execution notes (fan-out 2026-12-01; see [synthesis](research/v1.3-fanout/SYNTHESIS.md)):**

- Plan budget (G5): at most 12 initial and 15 total plans per phase, 30-36 for the milestone, 40 hard cap; at most 4 tasks and about 45 minutes per plan; no decimal plans; independent review per wave in scratch clones. Review plans count toward the caps, and Phase 13 holds 12 of the 22 requirements.
- One preflight and one plan lint serve all three phases (GATE-06), with at most one new milestone qualifier.
- Leave the 39 pinned oracle manifest rows and the 13 pinned files unchanged: append manifest rows and put new cases in new files. No oracle-request rebind approval exists for v1.3.
- No `core/include` function or struct change; the only edit there is the additive ABI 1.1 amendment of API-08, with no tag.
- Expected values come from a cited specification, a protocol contract of the microcode or hand arithmetic, and are committed before the first emulator run. Emulator-recorded values are labelled regression pins; SP DMA arbitration and other chosen behaviour is labelled software policy.
- Phase 15 reserves about three RSP plans before VID-10 (ledger slots P15-A, P15-B, P15-C in docs/spec/rsp-corpus-refusals.tsv: VSAR raw 8, 9 and 10; VMOV and VRCP family destination bits; LDV element 4), cut together with VID-10 (the triangle command refuses, passthrough triangles unaffected); Phase 15 stays capped at 14 plans and VID-10 is the first cut.
- Every evidence record from Phase 13 on uses the claim wording "unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest" (VER-08 closes this in Phase 15).

### Phase 13: Corpus and Queue Transport
**Goal**: The pinned queue kernel, built from fetched source and driven by an authored guest, runs on one new provisional profile family, on top of cheaper gate and process tooling and with every earlier profile id unchanged
**Depends on**: Phase 12
**Requirements**: GATE-03, GATE-04, GATE-06, CARRY-01, UCODE-01, UCODE-02, UCODE-03, API-08, CORE-07, RSP-06, RSP-07, RSP-08
**Order**: (1) gate and process tooling and the carry-in pins (GATE-03, GATE-04, GATE-06, CARRY-01), with the v1.2 phase directories (10-12) moved by a plan here and not by `phases.clear`; (2) corpus fetch, build and refusal scan (UCODE-01 to UCODE-03); (3) qualifier decoupling, the ABI 1.1 amendment and one profile registration, all before any new behavior (API-08, CORE-07), with the state design covering the SP, RSP and DPC fields that Phases 14 and 15 will need and a check of whether AUD-05 moves state; (4) RSP behavior (RSP-06, RSP-07), then the queue tracer last (RSP-08)
**Research**: Check Linux/GCC preprocessing equality, the decode of every instruction word, the CPU-side queue and overlay setup an authored driver needs, a citable source for BREAK/`SP_PC` and SP DMA behaviour (citation only; D2 is unchanged and no test ROM is used), and any other closed-phase harness that pins a live fact a new profile or ABI 1.1 moves
**Cut order**: RSP-06 to RSP-08, UCODE-01 to UCODE-03 and API-08 are never cut; if one is still blocked after two fix plans, the run stops instead of cutting it. This phase is likely to exceed 15 plans: record a G5 exception for never-cut work that cannot fit; do not defer it or insert a phase
**Success Criteria** (what must be TRUE):
  1. The full gate passes with the v1.2 phase directories (10-12) archived, no gate test or script reading `.planning/phases` and a lint rejecting new readers (GATE-03); the inventory selftest runs a bounded number of `ctest` processes, still fails its removal, duplicate, unexpected, disabled, empty and enumeration controls, and has hosted step timings recorded before and after (GATE-04); one preflight and one plan lint serve every v1.3 phase, Docker checks give up within 15 s and record SKIP, and the lint reports each seeded violation: more than 4 tasks in a plan, more than 15 plans in a phase, a SUMMARY missing its requirement ids, an edit to a pinned oracle input and a private absolute path (GATE-06)
  2. The fixture build fetches exactly the manifest-listed libdragon files at the pinned commit into an ignored directory, refuses a wrong hash, wrong size, missing or extra file, and git tracks no upstream bytes (UCODE-01); the queue kernel, mixer and `rdpq` microcode build to identical text and data digests on macOS/Clang and Linux/GCC, each segment fits 4 KiB, both overlays begin with the kernel's text and data, and a control rejects non-o32 register numbering (UCODE-02); a static scan of every instruction word lists each refused encoding or register access, and each listed item is assigned to the requirement and phase that implements it, or cut in writing with its consequence (UCODE-03)
  3. Specification-derived behavior tests kill each perspective-floor copy mutant (DEF-W1-01) and the video packet payload digest mutant (W-5) before any sealed RDP body or digest walker is edited (CARRY-01); the new profiles arrive through one additive ABI 1.1 amendment with no `core/include` function or struct change, a consumer built against the committed 1.0 header runs against the 1.1 library, and no gate test pins the live record at ABI 1.0 (API-08); one profile family and one state and container version cover every state-moving field planned for the milestone, the ids are marked provisional until the milestone closes, and a digest sweep shows earlier ids unchanged (CORE-07)
  4. On the new profiles, BREAK followed by clear-halt resumes at the next instruction, including delay-slot cases, and RSP status writes ignore unused bits, each from a cited source or a recorded software policy (RSP-06); SP DMA to IMEM and DMEM completes while the RSP executes under a named, versioned arbitration policy labelled unqualified against hardware, with a progress test and exact final bytes; a DMA beat that would overwrite the instruction at the current PC is excluded and keeps the `ACTIVE_IMEM_WRITE` refusal (RSP-07)
  5. The pinned queue kernel, driven by an authored guest, executes internal commands through two flush and idle cycles with the expected signals over a sweep of CPU/RSP phase offsets, and a wrong-overlay-id control fails (RSP-08)
**Plans**: 17/17 plans complete (linear chain executed one at a time; gate and process 13-01 to 13-03, corpus 13-04 to 13-06, ABI and state 13-07 to 13-10, RSP behavior 13-11 and 13-12, review 13-13, tracer 13-14 and 13-15, review 13-16; a defect fix is a new numbered plan 13-17 and is not written in advance)
**G5 exception (recorded 2026-12-01, planning pass; record: `13-G5-EXCEPTION.md` in the phase directory):** all 16 plans were planned in one pass because the split into a later planning pass is not open to this unattended run. Plans 13-13 to 13-16 are above the 12-plan initial cap and 13-16 is above the 15-plan total cap; each cites a never-cut requirement id (UCODE-01, RSP-08, RSP-08, API-08). The 4-task cap, the no-decimal rule and the 40-plan milestone cap are not excused; Phase 15 pays every overrun (VID-10 is the first cut). Gate and process work (13-01 to 13-03) and the review of it (13-13) fit inside the first 15.

Plans:
- [x] 13-17-PLAN.md

**Wave 1**
- [x] 13-01-PLAN.md — GATE-03: archive the Phase 10-12 records, re-point every reader in one commit, reader lint

**Wave 2** *(blocked on Wave 1 completion)*
- [x] 13-02-PLAN.md — GATE-06: one plan lint with the G5 parser, one preflight with bounded Docker calls

**Wave 3** *(blocked on Wave 2 completion)*
- [x] 13-03-PLAN.md — GATE-04 and CARRY-01: bounded inventory selftest, specification-derived carry-in pins and mutants

**Wave 4** *(blocked on Wave 3 completion)*
- [x] 13-04-PLAN.md — UCODE-01: fetch and admit the 14 libdragon files, 14 manifest rows, target t64-ucode

**Wave 5** *(blocked on Wave 4 completion)*
- [x] 13-05-PLAN.md — UCODE-02: authored o32 header, fixed recipe, six segment digests, o32 probe

**Wave 6** *(blocked on Wave 5 completion)*
- [x] 13-06-PLAN.md — UCODE-03: authored decode table, core probe, refusal ledger, VADPCM cut in writing

**Wave 7** *(blocked on Wave 6 completion)*
- [x] 13-07-PLAN.md — API-08: decouple the Phase 11 and 12 qualifier tests and two version sites, green at ABI 1.0

**Wave 8** *(blocked on Wave 7 completion)*
- [x] 13-08-PLAN.md — API-08 and CORE-07: digest sweep over si-v2, frozen 1.0 consumer, dormant v27 predicates

**Wave 9** *(blocked on Wave 8 completion)*
- [x] 13-09-PLAN.md — API-08 and CORE-07: the one coupled ABI 1.1 commit and the four provisional ids

**Wave 10** *(blocked on Wave 9 completion)*
- [x] 13-10-PLAN.md — CORE-07: state 27 members, widened rules, container V3, completeness and mutants

**Wave 11** *(blocked on Wave 10 completion)*
- [x] 13-11-PLAN.md — RSP-06: BREAK resume, SP_PC discard, status mask behind one predicate

**Wave 12** *(blocked on Wave 11 completion)*
- [x] 13-12-PLAN.md — RSP-07: sp-dma-beat-priority-v1 with the active-PC exclusion written down

**Wave 13** *(blocked on Wave 12 completion)*
- [x] 13-13-PLAN.md — Review of the gate and corpus cluster in scratch clones

**Wave 14** *(blocked on Wave 13 completion)*
- [x] 13-14-PLAN.md — RSP-08: authored tracer guest, oracle and expectations committed before any run

**Wave 15** *(blocked on Wave 14 completion)*
- [x] 13-15-PLAN.md — RSP-08: queue tracer run on the new family with coverage, controls and pins

**Wave 16** *(blocked on Wave 15 completion)*
- [x] 13-16-PLAN.md — Review of the ABI, state, RSP and tracer work with the full gate in a scratch clone

### Phase 14: Mixer to the Audio Interface
**Goal**: The unmodified libdragon mixer, loaded by the queue kernel, produces expected samples that reach AI raw capture deterministically, and a first speed baseline exists. The route is microcode, RDRAM, CPU-programmed AI DMA and capture; there is no direct RSP-to-AI path
**Depends on**: Phase 13
**Requirements**: AUD-04, AUD-05, VER-07, PERF-01
**Research**: Cite the source for the AI interrupt at DMA start, and check the mixer path for refusals that only appear when it runs
**Cut order**: A mixer blocker that survives two fix plans cuts the resampling variants of AUD-04 (plan them as separate trailing plans) and is recorded; the 40-plan cap cuts Phase 15 items first
**Success Criteria** (what must be TRUE):
  1. For a named channel set, the unmodified mixer produces PCM equal to an expectation committed before the first emulator run, and the AI raw capture matches it (AUD-04)
  2. On the new profiles, AI raises its interrupt at each DMA start, including from idle, as the cited source describes (AUD-05)
  3. With microcode running, split and whole advance give equal digests, and so do export and import during an in-flight DMA (VER-07)
  4. A script reports end-to-end latency, guest ticks per host second and the ratio to model time for named workloads only when final digest and completion tick equal their pins, adds no gate test and saves one sampling profile (PERF-01)
**Plans**: 8/8 plans complete
- [x] 14-01-PLAN.md
- [x] 14-02-PLAN.md
- [x] 14-03-PLAN.md
- [x] 14-04-PLAN.md
- [x] 14-05-PLAN.md
- [x] 14-06-PLAN.md
- [x] 14-07-PLAN.md
- [x] 14-08-PLAN.md

### Phase 15: rdpq Command Stream and Close
**Goal**: The unmodified `rdpq` overlay sends its command stream through DPC to checked pixels, and the milestone closes with bounded claims, a measured cold gate, the carry-ins closed and the new profile ids no longer provisional
**Depends on**: Phase 13, Phase 14
**Requirements**: VID-08, VID-09, VID-10, VER-08, GATE-05, CARRY-02
**Order**: DPC behavior, then the `rdpq` command stream, then the triangle, then the close (carry-ins and claims before the cold run at the final head). New RDP cases go in new files. The Phase 11 and 12 security records are filed with the phase records that Phase 13 archived
**Research**: Cite DPC pending and incremental END behaviour, find the CPU-side `rdpq` initial state the authored driver needs, and look for an independent triangle reference
**Cut order**: If a blocker survives two fix plans or the milestone reaches 40 plans, cut and record: VID-10 textured or shaded cases first, then VID-10 as a whole; at the cap, the mixer resampling variants of AUD-04 (Phase 14) come after these
**Success Criteria** (what must be TRUE):
  1. On the new profiles, DPC pending START, incremental END after drain and busy status follow the cited description and survive state export and import (VID-08)
  2. The unmodified `rdpq` overlay accepts its detached images and RDP NoOp, emits a command stream equal to authored literals for passthrough commands, and clears and fills a target to hand-derived pixels with one DP interrupt per SyncFull (VID-09)
  3. One RSP-assembled triangle renders and is compared with an independent reference within a stated tolerance; if no independent reference is obtained, it is recorded as a regression pin and claimed as nothing more (VID-10)
  4. Claims and evidence say "unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest", label regression pins and software policies, and claim no libdragon software, game, accuracy or hardware compatibility (VER-08)
  5. The stale audit text, the three missing test `COST` values, HR-01, HR-02 and the missing Phase 11 and 12 security records are closed (CARRY-02), and a measured cold `gate-macos` run at the final head takes at most 750 s (GATE-05)
**Plans**: 13/13 plans complete
- [x] 15-13-PLAN.md
- [x] 15-01-PLAN.md
- [x] 15-02-PLAN.md
- [x] 15-03-PLAN.md
- [x] 15-04-PLAN.md
- [x] 15-05-PLAN.md
- [x] 15-06-PLAN.md
- [x] 15-07-PLAN.md
- [x] 15-08-PLAN.md
- [x] 15-09-PLAN.md
- [x] 15-10-PLAN.md
- [x] 15-11-PLAN.md
- [x] 15-12-PLAN.md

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
| v1.3 Real Microcode | 13-15 | Not started | - |
