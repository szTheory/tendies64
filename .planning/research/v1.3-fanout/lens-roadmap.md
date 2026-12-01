# Lens report: rolling roadmap and product value (v1.3 scoping)

Date: 2026-12-01. Read-only on the repository; nothing built or run. Labels: OBSERVED (repo or
upstream file read), SOURCE (external primary page), INFERENCE, UNKNOWN.

## 1. Verdict

- Keep v1.3 "Real Microcode" as NEXT, but re-scope it: it is a hardware-semantics milestone, not
  mainly a corpus-and-evidence milestone. Code reading shows pinned libdragon rspq cannot run today.
- It beats GDB stub, speed, accuracy, retail boot and release because each of those needs, or is
  worth little without, a third-party guest that runs.
- Reorder NEAR: an unmodified libdragon-built ROM running headlessly comes before commercial-shaped
  boot (public rights-cleared evidence, no D8).
- Drop EXP-01 and the conditional VID-04/ACC-02 phase from v1.3. Three fixed phases, about 30-36 plans.
- No owner decision blocks v1.3.

## 2. Premise checks

| # | Premise | Status | Evidence |
|---|---------|--------|----------|
| P1 | RSP-to-RDP path is new work | Partly false | OBSERVED: composite profiles give RSP COP0 8-15 the DPC accessors (`docs/spec/rdp.md` "RDP transport"); native case `fetched-rsp-dp-fill` in `core/tests/test_rdp.c`. `docs/spec/rsp-profile.md` "refused" applies to the older functional profile. No guest fixture drives DPC from the RSP (grep of `fixtures/*/*.S`) |
| P2 | libdragon rspq can run on the current model | False (code read, not executed) | B1-B4 below |
| P3 | "RSP-to-AI path" | Wording false | INFERENCE: mixer writes PCM to RDRAM by SP DMA; the CPU programs AI. The testable chain is ucode, RDRAM, AI DMA, capture |
| P4 | rspq/rdpq/mixer are rights-clearable; per-file licence to confirm | Confirmed at root level | SOURCE: DragonMinded/libdragon `e356bf3f56f7` (2026-09-14): `LICENSE.md` is the Unlicense; no licence or copyright line in `rsp_queue.inc`, `rsp_rdpq.S`, `rsp_rdpq.inc`, `rsp_mixer.S`, `rsp_dma.inc`, `rsp.inc`, `rsp.ld` (author names only). G7 rows still needed for the whole include closure |
| P5 | Corpus needs a heavy GCC toolchain | Probably false for ucode only | SOURCE: `tools/build-toolchain.sh` pins Binutils 2.45, the project's pin; `n64.mk` assembles ucode `-march=mips1 -mabi=32` via gcc for preprocessing. INFERENCE: host preprocessor plus pinned `as`/`ld` may suffice. Not tried |
| P6 | A default libdragon ROM can be admitted | False | OBSERVED: `core/t64_machine.c` needs the exact pinned compat IPL3 payload, flat load size, max 0x401000 bytes. SOURCE: `tools/n64tool.c` embeds `default_ipl3`; `boot/README.md` says IPL3 loads an ELF, flat only in the compat build |
| P7 | EXP-01 is additive | Confirmed, not on the critical path | OBSERVED: `docs/abi/FREEZE-CANDIDATE.md` "additive profiles ... never an ABI break". rspq does not need 8 MiB (INFERENCE) |
| P8 | PERF-01 measurement only is useful | Confirmed | OBSERVED: 12-09 PIN-IMPACT H-09, about 12.5M ticks per CPU second vs 62.5M (about 0.2x), information only, CPU-drawn title. RSP/RDP load is unmeasured |
| P9 | VID-04 conditional on D5, else ACC-02 | Weak | D5 unanswered; ACC-02 has no named source or corpus, so the fallback is not plannable |
| P10 | G3 and G4 were exceeded in v1.2 | G4 confirmed; G3 arguable; G5 also exceeded | OBSERVED: gate 254 to 329 to 354 names without offset. Records say "five carry-ins at the G3 limit"; G3 is exceeded only if W-5, W-8, stale text and HR items count. Plans 21/29/18 against G5 10-15 |
| P11 | Carry-in list is complete and young | False | OBSERVED: roadmap row omits T1; T1, T2, T5, T6 date from Phase 9 (v1.1) triage. Under G3 age rule they must be closed or dropped in v1.3 |

Blockers found by reading (none executed):

- B1 BREAK resume. `core/t64_rsp.c` leaves SP_PC on BREAK (documented policy). rspq sleeps with
  `break` and expects the next instruction (`wakeup:`) after a clear-halt with no PC write. It would
  re-break forever. Hardware PC after BREAK is not stated on the n64brew page read (UNKNOWN;
  INFERENCE from rspq that it advances).
- B2 SP DMA while running. `core/t64_sp.c` `t64_sp_rsp_dma_preflight`: any fetch conflicts with an
  IMEM beat, and the refusal commits neither. rspq loads overlay text with a synchronous `DMAIn` and
  spins in IMEM. INFERENCE: permanent livelock on the first overlay load (rdpq and mixer are overlays).
- B3 DPC. `core/t64_rdp.c`: START write while busy is refused (hardware holds it pending); END append
  after drain is refused with no way to succeed; busy clears at drain, not at SYNC_FULL. SOURCE:
  n64brew "Reality Display Processor/Interface" describes pending, incremental END and sticky BUSY.
- B4 RDP breadth. NoOp (0x00) is unsupported while rdpq passes it through (0xC0); FillRect only in
  fill cycle; TextureRectangle only in copy cycle with DSDX 4.0. Standard-mode rdpq fills and blits
  are refused.

Four blockers from partial reading implies more exist.

## 3. Options

| Option | Who uses the result | Pro | Con / anti-pattern | Order |
|--------|--------------------|-----|--------------------|-------|
| A Real microcode (re-scoped) | Agent and owner now; homebrew developers one milestone later | First guest code not written by the emulator's author; already falsified assumptions by reading; public evidence | No end user yet; semantics move digests, so new profile ids and a state version | 1 |
| B libdragon C ROM boot at once | Homebrew developers | Real consumer; libdragon's own tests are third-party expectations | Stacks toolchain, IPL3 admission, CPU/OS gaps on B1-B4; SOURCE: toolchain release assets are deb, rpm, win zip, none for macOS | 2 (NEAR) |
| C Developer tooling (GDB stub, trace UI) | Developers whose ROMs run (none today) | Determinism allows reverse step | SOURCE: ares has a GDB server (`nall/gdb`, master `1875ec6e`); HailToDodongo/ares-64 `b4ead632` adds RDP/RSP stepping and profiling. Polishing a debugger for authored assembly | MID |
| D Performance | Anyone running long ROMs | 0.2x is a real limit | Optimizing before the real workload exists; semantics about to change | Measure now |
| E Accuracy / oracle | Claim readers | Raises evidence tier | D5 and audit pending; oracle is not hardware (G6) | After A |
| F Retail-shaped boot, private lane | Players, owner | Largest ambition step | Needs D8; results never public (G2); same RSP semantics needed first (INFERENCE) | MID |
| G Release | Strangers | Only way to get any external user | D6, D7 open; today it ships a runner that runs authored ROMs | At NEAR close |

Neighbor effect on product value. SOURCE: ares-64 `README_JS.md` documents `ares-test`, a headless,
no-GPU, no-audio-device, JS-scripted ROM test runner with exit codes for CI. So "headless testing of
libdragon ROMs" is already served and must not be claimed as a gap. What can still distinguish
Tendies64 (all to be proven): a determinism contract with state digests and replay, an embeddable C
ABI, permissive licence closure, and claims bound to profiles. SOURCE: libdragon README recommends
ares as the accurate emulator. There is no evidence of demand for Tendies64; the honest current user
is the owner. Do not copy code from either fork (renderer licence mix; unaudited).

## 4. Recommendation

Goal (one sentence): pinned, unmodified libdragon rspq, rdpq and mixer microcode, assembled from
source and driven by an authored guest, runs through the SP DMA, DPC and AI paths on new additive
profiles, with independently derived pixel and sample expectations and a first measured speed baseline.

Out of v1.3: libdragon C runtime ROMs as a requirement (one non-gating probe only), IPL3/ELF
admission, EXP-01, VID-04 and any oracle, ACC-01/02, commercial boot or private lane, GDB stub or
trace front end, PERF-02/03 and JIT, GPU renderer, new accessories, ABI header changes unless a
defect forces one, tags and releases, any "runs libdragon games" wording.

| ID | Testable sentence | Evidence tier |
|----|-------------------|---------------|
| RSP-06 | The microcode include closure has per-file rights rows at one commit and rebuilds to pinned SHA-256 values on both hosted OSes | provenance, reproducible build |
| RSP-07 | On the new profiles, BREAK then clear-halt resumes at the following instruction; all older ids keep their digests | unit, source or recorded policy |
| RSP-08 | IMEM and DMEM DMA complete while the RSP executes under a named arbitration policy, with a progress test | unit, software policy |
| VID-08 | Pending START, incremental END after drain and BUSY-until-SYNC_FULL behave as the cited page states | unit, community-document |
| VID-09 | Every RDP command and mode in the observed refusal ledger for the named scenes is implemented, or the scene is cut in writing | unit |
| VID-10 | Named rdpq scenes give pixels equal to an independent expectation through runner and installed consumer | authored expectation over third-party guest |
| AUD-04 | Mixer output and AI raw capture equal independently computed samples for a named channel set | same |
| VER-07 | Split versus whole advance, and export/import in mid-DMA with ucode running, give equal digests | determinism |
| PERF-01 | Named workloads report ticks per host second and real-time factor, ungated and separate from CI time | measurement |
| DEBT-01 | DEF-W1-01, T1, T2, T5, T6, W-5, W-8 and audit stale text are each closed or moved out of scope with a reason in Phase 13 or 14 | bookkeeping, tests where code moves |

| Phase | Content, in order | Plans |
|-------|-------------------|-------|
| 13 First external microcode | Rights and build; first-guest attempt with refusal ledger (plan 1-2); one design for every state-moving field (SP, RSP, DPC) so there is one state bump and one profile family; RSP-07, RSP-08; rspq runs an internal-command queue; PERF-01 baseline on existing title; carry-in triage | 11-13 |
| 14 rdpq through DPC | DEF-W1-01 before touching sealed RDP bodies; VID-08, VID-09, VID-10; scenes chosen from the ledger, smallest first (fill, solid triangle, copy blit, then one-cycle) | 12-14 |
| 15 Mixer to AI and close | AUD-04, VER-07, PERF-01 re-measure; one timeboxed non-gating probe: where does a libdragon-built ROM first refuse (sizes v1.4); qualification | 8-10 |

Dependencies: build recipe, then ledger, then semantics, then rdpq and mixer. The mixer needs B1-B2
only, so it can swap with Phase 14 if RDP breadth stalls. No conditional phase; named cut order if
over 40 plans: one-cycle blits, then mixer features (resampling variants), never the semantics.

### Refreshed horizons (proposed ROADMAP table)

| Horizon | Milestone and goal | Rationale | Depends on | Promotion evidence | Blocking decision |
|---------|--------------------|-----------|------------|--------------------|-------------------|
| NEXT | v1.3 Real Microcode (goal above) | Hardest shared path; first independent guest | v1.2 ABI and profiles | RSP-06 builds; B1-B4 reproduced or refuted | None |
| NEAR | v1.4 libdragon ROM Runner: a pinned, unmodified libdragon-built ROM boots and reports pass/fail headlessly (new IPL3/ELF admission profile, CPU/OS gaps, PERF-02 only if measured; release candidate if D6) | First thing an outside developer could use; libdragon's tests give third-party expectations; rights-clearable | v1.3; toolchain route; ROM composition rights (newlib, libgcc) | v1.3 close, probe ledger, toolchain and rights audit | None to start; D6/D7 to publish; D2 not needed |
| MID | v1.5 Commercial-Shaped Boot and Private Lane (EXP-01, EXP-03, large ROMs, EXP-04/05) | Ambition step, private evidence only | v1.4 | Real-ROM ledger; speed adequate for sweeps | D8 |
| MID (fillers) | Trace front end, GDB stub with reverse step; VID-04 | Value appears once external ROMs run | v1.4; audit | A named user session that needs it | D5 for VID-04 |
| LONG | ACC-01, PAL/MPAL, RTC, JIT, 64DD, GPU renderer, LibFuturo, external CI | Evidence class only | Measurement, rights | Per item | D2, rights |

### Guardrails

| G | Verdict | Change |
|---|---------|--------|
| G1 | Keep | Note: behavior changes use new profile ids; state container stays outside the ABI |
| G2 | Keep | |
| G3 | Change | Count every open warning-level and carry-in row from the last audit (text staleness as one row); at most 5 enter planning after triage; each has an owning plan or leaves scope; "no owning plan" is not a valid state |
| G4 | Change (name-count rule was broken twice and is the wrong metric) | Cold hosted macOS gate at most 720 s of 900 s (now 606 s, F-142), measured at close; any new test over 10 s declares COST and lane; over budget means move or trim before push. Corpus assembly runs once per job |
| G5 | Change (broken in all three phases) | Milestone budget: target 30-36 plans, stop and cut at 40; per-phase 15 max; plan size rule unchanged; fix plans count |
| G6 | Extend | Third-party guest code is independent input only; expected values come from separate derivation; emulator-recorded pins labelled not independent |
| G7 | Extend | Rights rows cover generated binaries including anything a toolchain links in |
| G8 | New | A milestone that targets running outside code attempts that code in its first two plans, and the observed refusal ledger drives later plans |

## 5. Risks and adversarial pass

- R1 Unbounded blocker chain (B5, B6, ...). Likely. Mitigate: ledger first, per-scene cut list, 40-plan stop.
- R2 Self-confirmation: the agent writes the driver guest, the policy and the expected pixels, then
  declares microcode "compatible". Third-party ucode can run to BREAK and still be wrong. Require
  expectations derived from the command stream in a separate oracle script, a few hand-computed
  literals, mutation controls, and the wording "runs named scenes". The strongest independent check
  (libdragon's test suite) waits for NEAR; say so.
- R3 Policies tuned until rspq works (fit-to-one-guest). Every semantic change cites a source or is
  labelled software policy before the guest is rerun.
- R4 Hardware semantics may be undocumented (BREAK PC, DMA arbitration). Choose a reversible named
  policy; do not stop; physical measurement stays an owner stop.
- R5 Unattended stalls: toolchain acquisition (avoid in v1.3); two state bumps (design once); the
  profile-membership sites and oracle-authority pin on manifest edits; Docker down; host load; gate
  headroom with two OS builds; executors "fixing" sealed old-profile bodies.
- R6 Product risk: v1.3 delivers no user-visible capability and a sibling tool already covers the
  adjacent use. If the owner wants users sooner, the answer is a smaller v1.3 (rspq plus rdpq, mixer
  moved) and an earlier v1.4, not a debugger.
- R7 My blockers could be wrong: I read selected functions, ran nothing.

Cheap first checks (before requirements are frozen into later phases, under an hour):
1. Preprocess and assemble the three ucodes with host `cc -E` and pinned Binutils 2.45. Failure means
   a toolchain decision and a re-plan of Phase 13.
2. Two native cases: BREAK, clear-halt, observe PC; running RSP polling DMA_BUSY during an IMEM DMA
   for N ticks, assert the beat cursor moves. If both already progress, B1/B2 are refuted and v1.3
   shrinks toward B3/B4.
3. Check IMEM/DMEM image sizes and relocation from `rsp.ld` can be loaded by an authored guest
   without libdragon's CPU runtime (rspq state, overlay table setup). If the CPU-side setup is large,
   driving rspq by hand may cost more than booting libdragon; that falsifies the ordering.

## 6. Owner decisions (one batch; none blocks v1.3)

| ID | Matters now? | Recommended default if unanswered | Consequence |
|----|--------------|-----------------------------------|-------------|
| D2 | No | Keep nemu64-test local | No public external results |
| D4 | No (libdragon is Unlicense, already allowed) | Keep allowlist | Revisit if BSD-2 or zlib copies appear in v1.4 |
| D5 | Slightly | Not granted: no oracle, no VID-04 phase in v1.3. Recommend a yes for local-only runs after the per-file audit, for use from v1.4 | RDP claims stay authored scope |
| D6 | Before v1.4 close | No release, no tag | No external user is possible. Recommendation: pre-1.0 source plus runner pre-release from the tested artifact, versioned apart from ABI 1.0 |
| D7 | With D6 | No branding or listings | Ask posture (keep working name with disclosure, or rename) |
| D8 | Before v1.5 | No private lane | MID row stays unpromoted |

Also pending, non-blocking: Phase 12 owner checklist and nine recorded exceptions. Using pinned
Unlicense microcode source, including building it in public CI, needs no new owner decision (G7
rows first). A packaged toolchain in v1.4 needs the legitimacy audit, not an owner stop.

## 7. Unverified items for planning

- B1-B4 by execution; RSP paths beyond them (delay-slot, JR alignment, element refusals against the
  actual ucode instructions); whether a refused DP START write behaves as a stall.
- Post-BREAK SP_PC and SP DMA arbitration from a primary or hardware-derived source.
- Full include closure and constants headers for assembly; whether `rsp.inc` macros assemble with
  upstream 2.45 without libdragon patches; mixer's C-side parameter setup size.
- rdpq's actual command stream for the named scenes; whether init emits unsupported modes.
- libdragon test suite licence closure and how it reports results (v1.4).
- RSP and RDP throughput; gate time with ucode builds.
- Whether the public API exposes enough RSP/RDP refusal detail for the ledger (native tests do).
- ares-64 behavior was read from its READMEs only; not run.

Sources: github.com/DragonMinded/libdragon at `e356bf3f56f7`; n64brew.dev
"Reality Signal Processor/Interface" (oldid 5376) and "Reality Display Processor/Interface" (current,
revision not recorded); github.com/ares-emulator/ares master `1875ec6e` (tree listing);
github.com/HailToDodongo/ares-64 `b4ead632` (README.md, README_JS.md). Upstream files were read only;
nothing was executed.
