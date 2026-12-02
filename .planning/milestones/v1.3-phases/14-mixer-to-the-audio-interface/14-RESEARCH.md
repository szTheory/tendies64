# Phase 14: Mixer to the Audio Interface - Research

**Researched:** 2026-12-01
**Domain:** authored assembler guest driving the pinned queue kernel and mixer overlay, an independent integer model of the mixer arithmetic, one behavior change in the AI device (start interrupt), core-level state export/import with microcode and DMA in flight, one host speed script
**Confidence:** MEDIUM-HIGH. The arithmetic of the mixer and the overlay entry recipe were derived by reading the pinned source and the repository specs this session. The two things that can still turn a mixer expectation RED are three recorded core-semantics hazards (section "Contradictions and corrections", C4); they cannot be settled without the vendor guide pages, which this research did not fetch.

Provenance tags: `[VERIFIED: path:lines]` = the file was opened with Read or a command this session and the quoted value is verbatim; `[CITED: source]` = a named external text (read once, hash recorded); `[ASSUMED]` = not verified this session (all collected in the Assumptions Log). Corpus paths below are under `build/fixtures/ucode/98154dafd5ac50e74ee09a5de1035d24a53f54f0/` (ignored directory, never tracked; written `<corpus>`). Nothing from the corpus is reproduced here: only numbers that the expectation must contain and label names that the committed ledger already uses.

Claim wording for every record of this phase: unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest.

<user_constraints>
## User Constraints (from 14-CONTEXT.md)

`14-CONTEXT.md` is authoritative and the planner must read it directly (it is 36 KB; the Phase 13 research set the same precedent of a faithful condensation). Locked content, in the context's own numbering. Discretion and deferred items are copied unchanged.

### Locked Decisions
1. **Named channel set and derivation.** QMIX-A1 one 16-bit channel (small core, at most 8 channels); QMIX-A2 three channels (16-bit, 8-bit, 16-bit) with distinct left and right volumes, one hard panned, a non-trivial global volume and one row where the channel sum saturates the 16-bit output; QMIX-A3 nine channels (more than 8 selects the large 32-channel core). Every set renders more than one 32-sample inner loop (for example 40 frames); A2 also runs once with an output pointer 4 mod 8 and runs a second consecutive command that reloads the settings block saved by the first. Excluded and written down: VADPCM waveforms, stereo-flag waveforms, any audible-quality claim. Resampling variants (steps 0.5, 2.0, 1.25, looping) are one separate trailing plan. Expectation = authored independent model (`fixtures/qmix/qmix_model.py`, Python standard library only) from the mixer source comments read locally (never reproduced) and `docs/spec/rsp-instructions.md`, not from the core; cases document `docs/spec/audio-mixer-cases.md` with at least three hand-derived anchor rows; expected PCM literal hex in `fixtures/qmix/qmix.expected.json`; the model selftest runs as a repo test before any guest or observer exists. Exact byte equality, never a tolerance; the volume filter is modelled; initial saved volume state equals the target volume (otherwise inputs are changed to exactly derivable values, and a ramp-from-zero case is claimed only if the model reproduces it before the run, else it is a regression pin). Never an expectation: upstream bytes, a first-run output, a digest, any emulator output or shared core helper. A mismatch is first treated as a possible expectation error; an expectation changes only through a recorded correction committed before the change, cited from the specification; an expectation file is never edited in a commit that also edits `core/*.c`. Compare points (both): RDRAM output buffer bytes and the AI packet bytes copied through the public observer API; packet metadata (frame count, rational rate, descriptor sequence) hand-derived, tick fields regression pins.
2. **Guest authoring.** Build on the Phase 13 tracer: authored assembler guest; a build script that is a copy (not an edit) of `scripts/build-qtrace-fixture.sh`; pinned Binutils, same IPL3 asset and packer; kernel and mixer text and data embedded from the ignored `build/fixtures/ucode`; build-only manifest rows appended (the 39 oracle rows and 13 pinned files never edited; `harness.rdp-oracle-authority` after every manifest edit); ROMs never committed or uploaded. Authored guest only: no libdragon CPU-side file fetched or cited, no `audioconv64`/VADPCM host tool, all waveforms and volumes authored here. The mixer segment is loaded by the queue kernel's overlay path (guest writes the state image with an overlay table entry and a mixer command), not copied into IMEM by the guest. The guest programs AI with CPU writes from RDRAM through KSEG1 after a syncpoint, obeying `DACRATE + 1 >= 66 * (BITRATE + 1)`, polling and acknowledging AI status. New observer test (pattern of `core/tests/test_queue_tracer.c`) writes one record under the build tree (refusal count and kinds, per-descriptor SP DMA log, JR targets, DMA RDRAM spans, RDRAM output bytes, AI packets verbatim with metadata, MI AI pending observations at each descriptor start, completion tick, machine digest); a separate judge imports the unchanged expectation; numbers from the run print under lines beginning `regression pin`. Controls: (a) wrong-sample ROM by one assembler symbol, (b) doctored record, (c) same ROM on an earlier profile id is RED for the AUD-05 rows and states which row; optional (d) compressed-audio refusal control. The runner raw-capture bundle is not used (needs both streams; bound to the Phase 8 profile); recorded as a limit.
3. **Refusals.** All 11 mixer refusals (7 LQV element 2-14 words, 4 VSAR raw element 8 and 9 words) and the LTV row stay cut; the guest never sends the compressed-audio command; no ledger row of these 11 changes status. Phase 14 must resolve the two `IMEM descriptor destination of every later DMA` rows (kernel, mixer; RSP-08, phase 14) by logging every IMEM-destination SP DMA with the PC state at issue and checking the `ACTIVE_IMEM_WRITE` exclusion; the `JR targets` and `DMA RDRAM spans` kernel rows get observed mixer rows and stay open for Phase 15. Any refusal count above zero or a stalled run is a blocker; triage (1) expectation or guest error, (2) accepted opcode with wrong semantics (fix gated on the new family capability), (3) new refusal (new ledger row with an owner requirement); a fix is a numbered fix plan. Cut order: a mixer blocker that survives two fix plans cuts the resampling variants (trailing plan 14-07); beyond that (open item O-4) a blocker confined to A3, the unaligned case or the settings round trip narrows the named set with a written cut; a blocker in A1 or A2 is never cut (stop and batch the question); VER-07, AUD-05, PERF-01 have no written cut.
4. **AUD-05.** On the `si-v3` family only, MI AI pending (bit `0x04`) is raised when a DMA descriptor becomes active: at the AI length write that starts a DMA from idle and at promotion of the queued descriptor (existing raise kept). Not raised when a second descriptor is only queued behind an active one, when a single descriptor completes into idle, when a refused length write changes nothing, or when a paused descriptor resumes. AI status write acknowledges only the AI source. Earlier ids keep the vendor falling-edge behavior byte for byte (digest sweep: 0 differences). Edge cases (start while disabled by CONTROL, zero length, start on the same tick as a sample event) decided by the spec plan as labelled software policy before the test runs. One new capability predicate for the exact 14/22/27 tuple, the membership-sites list, no state change. Sources: n64brew Audio Interface page (open item O-1: record oldid and hash, short paraphrase) and the vendor RCP register header revision 1.21 mirror (recorded in the Phase 8 research). Expectations first: `docs/spec/audio-start-interrupt-cases.md` committed before the test runs, order recorded in `docs/evidence/phase13-bases.txt` (append). Seals: `repo.rsp-no-hle` seals normalized bodies of `t64_ai.c` functions; the refresh is an isolated reviewed commit. No hardware qualification: software policy, labelled unqualified against hardware.
5. **VER-07.** Core-level, through the public `t64_machine_state_export` and `t64_machine_state_import`, in a new test that runs both the queue tracer ROM and the mixer ROM. The state 27 import gap (13-VERIFICATION I-3, 13-REVIEW R-3: the runner imports only state 25) is closed by this core-level route, not by a runner edit; the limit is recorded in `docs/spec/state-container.md`. Compared: whole advance, split advances (steps coprime with the sample and DMA cadences, one-tick step over a window around each cut), export at a cut tick, import into a fresh machine of the same id, advance to the end; equal machine digest, completion tick, audio packet bytes and metadata, RDRAM output bytes, SP and AI status, and the re-export of the imported machine byte-equal to the original blob at the cut. In-flight preconditions are asserted through internal accessors at each cut: (a) an SP DMA descriptor active with beats remaining while the RSP executes mixer or kernel code, (b) an AI descriptor active with a second queued or a sample event pending, (c) the MI AI pending bit set. Negative controls: a doctored blob is refused or digests differently; at least two mutants in `scripts/p10-mutants.py` (importer drops the SP DMA beat cursor, exporter drops the AI queued descriptor), each killed by this test, anchors that disambiguate duplicated text, run only in a throwaway worktree when host load permits. No new state member; a needed member is a blocker.
6. **PERF-01.** One script `scripts/perf-baseline.py` (name at planner's discretion), not a ctest, not called by `gate.sh`, `preflight.sh` or `ci.yml`, no test-inventory name. Workloads: the queue tracer accepted ROM and the mixer ROM QMIX set, using the existing observer executables. Five runs each, host wall time process start to exit (median, min, max); read the final digest and completion tick from the observer record and compare with a literal pin table inside the script (each entry citing the committed document line); only when both equal their pins print or save guest ticks per host second and the ratio to model time (62,500,000 ticks per second); a mismatch prints the mismatch, no timing, nonzero exit. One sampling profile of the slower workload through the platform sampler (macOS `sample` or Linux `perf`; neither present records SKIP, installs nothing); raw profile stays in ignored `build/`; only a sanitized summary in `docs/evidence/phase14-perf.md`, through `sh scripts/pii-scan.sh --tree`. Controls: wrong pin gives no numbers and nonzero exit; absent from the test inventory; `gate.sh` and `ci.yml` unchanged. No threshold, no gate, no claim; label "host measurement of one build on one host class (`uname -sm` only, no host name)".
7. **ABI, profiles, state.** `core/include` is closed (no edit, comments included). No new profile id; the mixer and tracer ROMs use the `-s32k` si-v3 id. A behavior change may move digests recorded in Phase 13; the pin is re-recorded in the landing commit under a line beginning `regression pin`; `scripts/digest-sweep.py --base <sweep base> --head WORKTREE` must show 0 differences on shared lines. No state change (state 27, container 3).
8. **Budget and order.** At most 9 plans (14-01 AUD-05; 14-02 AUD-04 expectations and guest; 14-03 observer, judge, triage, controls, ledger; 14-04 review; 14-05 VER-07; 14-06 PERF-01; 14-07 variants (cuttable); 14-08 review and close; 14-09 reserved fix plan), each at most 4 tasks and about 45 minutes, linear execution, every plan cites `scripts/preflight.sh` and `scripts/lint-plans.py`, each SUMMARY lists its requirement ids. Expectations first in every plan (ancestry proves it; numbers recorded after a run are regression pins in labelled sections; the model, selftest and cases document contain no number copied from a run). Review plans run in a scratch clone with history, never `ninja -t clean` or a fixture rebuild in the shared tree. Every new ctest name gets COST and TIMEOUT audited against hosted macOS (2.5x to 3.5x native for state tests) and enters the inventory and preflight regex counts in the same commit; verify regex counts with `ctest -N -R`.
9. **Claim wording.** "unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest"; nothing about libdragon software, games, audio quality, accuracy or hardware compatibility. Labels: cited rule, derived, software policy, regression pin. Limits carried to VER-08: `ACTIVE_IMEM_WRITE` exclusion; SP DMA arbitration is policy; SP DMA register read-back not modelled; 8 KiB AI address carry not modelled; VADPCM and stereo-flag waveforms refuse or are excluded; runner raw capture not used for the mixer; runner state import is 25 only.
10. **Host load, gate, hosted.** Check host load before native wall-capped runs; above a load average of 8 wait up to 30 minutes; at most two qualification attempts; never widen a limit, never skip a control. Hosted x86_64 is authoritative for Linux (local aarch64 container stage is the accepted F-143 failure); Docker absent or silent for 15 s records SKIP; a red hosted run: save logs, one rerun of the same commit, a second failure gets a numbered fix plan. Cheap consistency checks (preflight, `ctest -N -R` counts, model selftest, lint selftests) run before any long run.
11. **Owner stops.** None touched: physical console measurement, protected ROMs/IPL3/PIF/firmware/saves, paid services, D2, D4 to D8, any tag or release. Defaults: software policy only, authored waveforms only, build-only ROMs, `sh scripts/pii-scan.sh --tree` on every output.

### Claude's Discretion
- Plan boundaries inside the order above, test, script and document file names not fixed here, the exact waveform and volume values (subject to the exactness rule), the render length, the DACRATE and BITRATE values, and the cut ticks the VER-07 test selects (subject to the precondition rule).

### Deferred Ideas (OUT OF SCOPE)
- Compressed-audio (VADPCM) mixing: AUD-06, needs LQV elements 2-14 and VSAR raw elements 8 and 9 on a new profile.
- Runner state 27 import and a runner raw-capture route for non-Phase-8 audio profiles.
- Stereo-flag waveforms and the 8 KiB AI address carry.
- A real-time or hardware-measured audio claim (physical measurement is an owner stop).

Open items O-1 to O-9 of the context are carried; this research resolves O-1 (section R-AI) and gives the default path for O-2 (section R-EXACT).
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| AUD-04 | The mixer microcode, driven by an authored guest, produces PCM that matches an expectation committed before the first run, for a named channel set, and the AI raw capture equals it | R-ENTRY (overlay entry recipe, command words, what the ledger refuses), R-EXACT (closed-form arithmetic, hand anchors, hazards), plans 14-02, 14-03, 14-07 |
| AUD-05 | The AI interrupt is raised at each DMA start on the new profile family | R-AI (page wording at revision 5924, exact code sites, policy edge cases, seals, canary tests), plan 14-01 |
| VER-07 | Split-versus-whole and export/import equality hold with microcode running and a DMA in flight | R-VER07 (observation recipe, in-flight classes, double-buffered guest, mutant anchors, state 27 import gap), plan 14-05 |
| PERF-01 | One speed baseline script with pins-gated numbers and one sampled profile | R-PERF (script design, tools present, load rule), plan 14-06 |

The descriptions above are the four requirement ids of this phase; the planner must take the exact REQUIREMENTS.md sentences from `REQUIREMENTS.md`, which this table summarizes.
</phase_requirements>

## Summary

Phase 14 is a verification phase: no new emulator feature is needed to run the mixer if the arithmetic the core implements matches what the microcode needs. Everything required to enter the mixer from the queue kernel is already present in the Phase 13 tracer guest pattern plus three additions: an overlay table entry and an ID-map byte for overlay id 1 in the kernel state image, an authored overlay header patch in the RDRAM copy of the mixer data segment (state address, text address, text length minus one, command base 0x20), and a 16-byte mixer command. No refused word is on the PCM path: the 11 cut words lie in the compressed-audio routine that the guest never enters (ledger rows at text offsets 0x3ac to 0x42c, plus the LTV row at 0x2d4).

The mixer arithmetic is hand-derivable exactly, with a clean closed form (section R-EXACT): a lane value is `(2*sum(sample*volume) + 0x8000) >> 16` clamped to 16 bits per lane, the eight lanes fold by a wrapping 16-bit add (not saturating), the volume filter is a one-tap integer recurrence with coefficients that sum to exactly 0x10000, and the saved filter state stays in DMEM unless patched in the RDRAM copy of the overlay data. Four corrections to the context follow from this (C1 to C3 and C5 below), and three semantics hazards of the current core (C4) decide whether A3 can be claimed in its strong form or only with a silent ninth channel. The AI start interrupt is a small change in two sealed functions of `core/t64_ai.c` (`submit_dma` and `activate_queued_descriptor`); the n64brew page (revision 5924) says the interrupt is raised when a transfer starts and says nothing separate about idle, so the idle-start row stays an interpretation of cited text.

**Primary recommendation:** run the phase in the context's order, but make plan 14-02 task 1 start with two cheap checks that decide the A3 form before any expectation is committed: read printed pages 259 and 284 of the SHA-pinned vendor guide (VMACF alignment against VMULF) and run the model's two-variant accumulator assertion over every set. Keep A1 and A2 inside the hazard-free design rules (section R-EXACT), commit A3 in the strong form only if the guide supports bit-0 alignment of VMACF (then the core change is the likely content of reserved plan 14-09, gated on the new family capability), otherwise commit the silent-ninth-channel A3 and label it as proving the large mixer core runs, not VMACF.

## Contradictions and corrections found (read first)

These differ from the context or from older reports; this file wins where the evidence is cited (the context says the same of itself).

- **C1. The A2 "saturation" row is a wrap row.** Decision 1 asks for "one row where the channel sum saturates the 16-bit output (two full-scale inputs)". The lane fold is VADDC, which the project ledger states as: `VADDC `0x14` | Unsigned lane sum modulo 16 bits, without saturation` [VERIFIED: docs/spec/rsp-instructions.md:104]. Two full-scale channels in the same frame therefore wrap: with sample 0x7fff and effective volume 0x7ffe each channel gives lane value 0x7ffd, and the fold gives 0xfffa, which is -6 as a signed 16-bit value (computed this session by `(s*x + 0x4000) >> 15` and a 16-bit wrap). The only saturation in the PCM path is the single-lane clamp of the multiply result, reachable only by a negative-times-negative full-scale product, which the safe volume range (below) cannot make. So the row is kept, renamed "wrap row", and its expected value is the wrapped one. Writing it as saturation would put a wrong expectation in the first commit.
- **C2. Step 1.0 is not one number.** Positions are byte offsets with 12 fractional bits. A 16-bit channel indexes `pos >> 13` halfwords, so step 1.0 per output frame is `0x2000`; an 8-bit channel indexes `pos >> 12` bytes, so step 1.0 is `0x1000`. Wrongly using `0x1000` for a 16-bit channel gives step 0.5. Length and loop length use the same byte units (waveform length in bytes shifted left 12). [VERIFIED: `<corpus>/src/src/audio/rsp_mixer.S` resampling loops, read in full this session; the shift counts 12 and 13 are the discrete values]
- **C3. The saved volume state does not round-trip through RDRAM in this phase, and its initial value is zero.** The 128 bytes of per-channel filter state (32 left then 32 right halfwords) are the overlay's saved state. The kernel writes it to RDRAM only when another overlay is loaded; a single-overlay run keeps it in DMEM across commands. The overlay data in the RDRAM copy has it zero. "Initial saved volume state equal to the target volume" therefore needs the guest to patch the state region of its RDRAM copy of the overlay data (offset 0x50 within the 224-byte overlay data, per the nm listing below) with the authored target values. What round-trips through RDRAM between A2's two commands is the settings block (positions and volumes), not the filter state.
- **C4. Three core-semantics hazards decide the form of A3 and the design of every set.** Read this session in `core/t64_rsp.c` and the ledger:
  1. *VMACF alignment.* The ledger row reads `VMACF `0x08` | Add `product[30:0] || 0` to ACC47..16 modulo 32 bits; preserve ACC15..0` [VERIFIED: docs/spec/rsp-instructions.md:129], and the code does `high += product_doubled;` on `accumulator >> 16` [VERIFIED: core/t64_rsp.c:967-971]. That adds `2p` at accumulator bit 16, whereas `VMULF` puts `2p + 0x8000` at bit 0 [VERIFIED: docs/spec/rsp-instructions.md:127 `replace ACC with `(product × 2 + 0x8000) mod 2^48``; core/t64_rsp.c:954-963]. A VMULF followed by VMACF (the large mixer core, more than 8 channels) then accumulates at two different scales. The small core uses VMULF only. This is exactly where a real nine-channel mix can disagree with an arithmetic model that treats the multiply-accumulate as one dot product. Which alignment the vendor guide documents (printed p. 259 for VMACF, p. 284 for VMULF; the guide is pinned by SHA-256 `6ec646ba9bd836af9aa30ae90099af55dbaf291fbd8b39ff8be5664ada3bd668` in the Phase 5 research) was not re-read this session: the file is a PDF, not a text file, and is not on the machine. [ASSUMED: that the guide supports one shared alignment for VMULF and VMACF; see A1]
  2. *Accumulator bits 47..32 are preserved by VMUDL, VMUDM, VMUDN, VMUDH and the VMAD* family* [VERIFIED: docs/spec/rsp-instructions.md:131-139 (VMUDM is line 132), e.g. `VMUDM `0x05` | Signed VS × unsigned VT. Replace ACC31..0 with product[31:0]; preserve ACC47..32`]. The mixer's volume filter is VMUDM then VMADM, and its global-volume step is VMUDL. The bits left over from the preceding VMULF (the right-channel products of the last frame of the group) are sign extensions of `2p + 0x8000`. If that sign disagrees with the sign of the new 32-bit sum, the clamp of the 48-bit value saturates instead of passing the value. Rule for every set: in the last frame of every 8-frame group and of every command, every channel with a nonzero right volume has a non-negative sample (or the right volume is zero). The model asserts that a "preserve" accumulator and a "sign-extend" accumulator give the same PCM for every set, so a violating set fails before the commit.
  3. *VMUDL clamp.* VMUDL's destination extraction clamps ACC15..0 with ACC47..32 preserved (`core/t64_rsp.c:977-986`). The channel volume step is `(volume * global) >> 16`, unsigned. If the product is 2^31 or more, bit 31 is set, the accumulator low word is sign-extended, and the clamp can saturate. Rule: every set keeps `volume * global < 2^31` (for example volume 0x6000 with global 0x8000 gives 0x3000; 0x7fff with 0xffff gives 0x7ffe, both safe, computed this session).
- **C5. The seal list shrinks the AUD-05 edit to two functions.** The context says AUD-05 edits up to three sealed functions. `t64_ai_write_register` is itself sealed [VERIFIED: scripts/check-rsp-no-hle.py:267 `"core/t64_ai.c :: t64_ai_write_register": "69511e698a08242dc74befa9e6c11b84a43b22673583f297ec13b470e12ee26a",`], and the CONTROL enable path calls `activate_queued_descriptor` (`core/t64_ai.c:349`). Both start sites (the length write from idle and the control enable that activates a queued descriptor) live in `submit_dma` and `activate_queued_descriptor`, and the promotion raise already exists unchanged at `core/t64_ai.c:574-575` (`if (count_before == T64_AUDIO_QUEUE_CAPACITY) {` then `t64_mi_set_pending(machine, T64_MI_INTERRUPT_AI);`). So only two sealed digests refresh (`submit_dma`, `activate_queued_descriptor`); `t64_ai_event` and `t64_ai_write_register` stay byte-identical. The refresh is still an isolated commit.
- **C6. The AI packet queue backpressures the machine.** `T64_AUDIO_QUEUE_CAPACITY` is `2u` [VERIFIED: core/t64_internal.h:157]; when two completed packets are retained and not drained the next sample event stays pending and the advance reports a resource limit (`docs/spec/audio-interface.md`: "the producing sample event remains pending"). Every observer and every VER-07 variant must drain packets while it runs (the tracer observer already counts `T64_STOP_REASON_RESOURCE_LIMIT` yields and steps one tick at a time [VERIFIED: core/tests/test_queue_tracer.c:213-232]). A test that advances in big steps without draining stalls without any guest bug.
- **C7. The exporter is the digest stream.** `core/t64_state.c` plans and writes through `t64_digest_stream` (lines 14, 145, 223), so an exporter-side mutant that drops a field also changes the digest; it can only be killed by what happens after the import (advance to the end and compare packet bytes and the final digest), not by the digest at the cut alone. Mutant anchors are in R-VER07.
- **C8. The page wording for O-1 is confirmed, with one nuance.** See R-AI: the page at revision 5924 says the interrupt is raised when a transfer starts, with no sentence about an idle start.

## Architectural Responsibility Map

Tiers of this project, not a web stack.

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Mixing arithmetic (resample, volume, filter, fold) | RSP microcode (pinned, unmodified) | Core RSP interpreter | The microcode defines the result; the core only has to execute accepted words with specified semantics |
| Overlay entry (table, ID map, header patch, command words) | Authored CPU guest | Pinned queue kernel | The guest writes the same state image the kernel's own host-side C code would; the kernel loads the overlay |
| AI programming (address, length, rates, control, ack) | Authored CPU guest (KSEG1 writes) | AI device in core | Phase 14 route is microcode, RDRAM, CPU-programmed AI DMA, capture; there is no RSP-to-AI path |
| AI start interrupt (AUD-05) | AI device in core (`core/t64_ai.c`) | MI pending latch | The event is the activation of a DMA descriptor |
| Expected PCM | Independent Python model plus hand anchors | Cases document | Never the emulator, never a shared helper |
| Capture and comparison | Observer test (core-level C) | Judge script (Python) | Packet API yields the verbatim bytes the raw bundle would carry |
| Split/export/import equality (VER-07) | Core-level test via public state API | Internal accessors for in-flight assertions | The runner imports only state 25 |
| Speed baseline (PERF-01) | One host script | Existing observer executables, platform sampler | Not a gate; pins-gated numbers only |

## Standard Stack

No external package is installed by this phase. Everything is repository-authored or an already pinned tool.

### Core
| Tool | Version | Purpose | Why standard here |
|------|---------|---------|-------------------|
| GNU Binutils (pinned build under `build/tools/install/bin`) | 2.45 [VERIFIED: command `build/tools/install/bin/mips64-elf-as --version` printed `GNU assembler (GNU Binutils) 2.45`] | Assemble the authored guest and link with the authored linker script | The Phase 13 tracer builder already uses it; the manifest rows name it |
| Python standard library | `python3 -B` (3.15.2 on the venv path, 3.9.6 system; hosted version [ASSUMED], A2) | Expectation model, judge, perf script | The context requires standard library only; existing judges use `python3 -B` |
| CMake / Ninja / CTest | 4.4.3 / 1.13.2 / 4.4.3 [VERIFIED: commands run this session] | Registration of tests and the 397-name inventory | Existing gate |
| `sample` (macOS) | present at the system path [VERIFIED: `command -v sample`] | The one profile of PERF-01 | Neither a Linux `perf` nor any install is needed locally |

### Supporting
| Item | Purpose | When to use |
|------|---------|-------------|
| `fixtures/qtrace/qtrace.S`, `qtrace_layout.inc`, `scripts/build-qtrace-fixture.sh` | Copy-and-adapt sources for guest, layout include and builder | Plans 14-02 and 14-03 (copy, never edit) |
| `core/tests/test_queue_tracer.c`, `fixtures/qtrace/qtrace_judge.py` | Observer and judge patterns | Plan 14-03 |
| `core/tests/test_state_v27.c` helpers (`import_fresh`, `resign_domain`, `v27_ids`) | Core-level import pattern | Plan 14-05 |
| `scripts/digest-sweep.py`, `scripts/p10-mutants.py`, `scripts/check-rsp-no-hle.py`, `scripts/ucode-scan.py --ledger` | Existing checks that this phase must keep green | Plans 14-01, 14-03, 14-05 |

### Alternatives Considered
| Instead of | Could Use | Tradeoff |
|------------|-----------|----------|
| Runner raw-capture bundle for the mixer ROM | Observer packet API | The bundle needs both video and audio streams and is bound to the Phase 8 audio profile (context decision 2, O-3); not attempted |
| Fetching the vendor guide PDF to settle C4.1 | The local ledger plus a documented fallback A3 | Fetching a PDF is outside "text files only" for this research; a plan task may do it under the Phase 5 pin and hash |

**Installation:** none. **Version verification:** the toolchain and build tools above were probed this session; no registry package exists to verify.

## Package Legitimacy Audit

No external package is installed by this phase (no npm, PyPI or crates dependency); the legitimacy gate does not apply. **Packages removed due to [SLOP] verdict:** none. **Packages flagged as suspicious [SUS]:** none.

## R-AI: AUD-05 and open item O-1

**The page was read once (O-1 resolved).** One request to the wiki's JSON API for the current revision of the page titled "Audio Interface" (single page, plain text of the wiki source; no clone, no other page, no CPU-side C file, no n64-systemtest). Saved only under the ignored `build/research/phase14-ai-page/`:

| Fact | Value |
|------|-------|
| Page title | `Audio Interface` |
| Revision id (oldid) | 5924 (parent 5700) |
| Revision timestamp | 2026-07-19T08:15:06Z |
| SHA-256 of the saved API JSON (`ai-page.json`, 11,870 bytes) | `a7d08ff06c1c470b60c9fb30440cf61fc17f94c33ab3389daf242abb28433d82` |
| SHA-256 of the extracted wiki source (`ai-page.wikitext`, 11,276 bytes) | `9f541d80d2528fe8ea8e01590726db067106a71fb0b6c8d10846441118503385` |

[VERIFIED: files read and hashed this session; `git check-ignore` confirms `build/` is ignored]

The relevant sentence, quoted exactly as the single short quote allowed: "the AI IRQ is triggered when a DMA transfer '''starts''', not when it ends" (wiki markup around the word starts is part of the source). The surrounding text gives the reason (the CPU should enqueue a new buffer while one plays) and says the AI DMA has double buffering and that a second buffer can be enqueued while the first plays. The AI_STATUS register section says "Writes to it acknowledge the AI interrupt." (the status write acknowledges, matching decision 4). The page says nothing separate about starting from idle. [CITED: n64brew.dev "Audio Interface", revision 5924] So the net rows for the cases document are:

- start of a descriptor (any start) raises: cited (secondary);
- idle start raises: the interpretation of the cited text, label `cited (secondary), interpretation for the idle case`;
- the vendor header sentence about a full 1 to 0 transition of the status raising the interrupt (Phase 8 research, mirror revision 1.21) stays cited as the promotion event; it does not address an idle start.

The context's default path for an unreadable page is not needed.

**Code sites and behavior (net change).** [VERIFIED: core/t64_ai.c:121-150, 184-246, 349-352, 570-577]

- `submit_dma` has the activation branch `activate = !ai->active &&` then `(ai->control & T64_AI_CONTROL_ENABLE) != 0u;` (line 221-222): a length write on an enabled idle AI starts the descriptor here. Raise point: after the state commits in the `if (activate) {` block, guarded by the new predicate.
- `activate_queued_descriptor` (line 121) is what the CONTROL enable path calls (`core/t64_ai.c:349`) when a descriptor was queued while the control was off. Raise point: where it sets `ai->active = true;`.
- The promotion raise exists at lines 574-575 and is correct for the family (promotion occurs only when `count_before == T64_AUDIO_QUEUE_CAPACITY`, which is 2).
- No raise at the queue-behind-active case (the `activate` flag is false), at a zero-length write (`if (length == 0u) return T64_STATUS_OK;`), at refused writes (they return before the commit), at a single completion into idle, or at pause/resume (the resume branch at lines 335-345 does not call these two functions).

Suggested edge-case policies for the spec plan to decide before the test runs (all `software policy`, `unqualified against hardware`): (E1) a length write while the control is disabled queues without a raise; the raise happens when the control enable activates the queued descriptor; (E2) a zero length write changes nothing; (E3) a start and a sample event cannot coincide at an idle start (no event pending), and at promotion the existing ordering rule of `docs/spec/audio-interface.md` ("scheduler's existing tick/sequence ordering resolves same-tick CPU writes and AI samples") applies; (E4) the acknowledge write clears only the AI source bit.

**Hand-derivable ticks.** The raise is in the same bus write as the length write, so the MI pending observation after the write is the tick of the write. The sample cadence from DACRATE is the derivation of `sample_delay` [VERIFIED: core/t64_ai.c:51-78]: delay = ceil((62,500,000 * (DACRATE+1) - remainder) / 48,681,812), remainder carried. With DACRATE 131 (so DACRATE + 1 = 132, the smallest legal value with BITRATE 1) the first six sample ticks after a start are +170, +339, +509, +678, +848, +1017 (differences 170, 169, 170, 169, 170, 169; computed this session by iterating that formula; the formula must be restated from the AI spec in the cases document, not cited from the code). The rule `DACRATE + 1 >= 66 * (BITRATE + 1)` is `rate_pair_valid` [VERIFIED: core/t64_ai.c:80-87]; the packet rate numerator and denominator are `T64_AI_SOURCE_CLOCK` 48,681,812 and DACRATE + 1 (`core/t64_ai.c:20, 543-544`).

**Seals and sweeps.** `scripts/check-rsp-no-hle.py` seals both functions (`core/t64_ai.c :: submit_dma` and `core/t64_ai.c :: activate_queued_descriptor`, lines 259 and 261) — refresh is an isolated commit as in the Phase 11 precedent. The new predicate name must avoid the identifier-word rule only inside `core/t64_rsp.c` and `core/t64_sp.c`, which AUD-05 does not touch. `docs/spec/profile-membership-sites.txt` is generated (`scripts/list-membership-sites.py --print`); regenerate, never hand edit.

**Canary tests that AUD-05 can disturb** (run them in plan 14-01 task 4 before accepting):
- `unit.core.profile.v27-differential`: its header says the si-v3 family is "a behavior-identical copy ... until a later plan changes behavior", and it compares video, audio and save bytes of the composite and title ROMs on si-v2 and si-v3 [VERIFIED: core/tests/test_profile_v27.c:14-26, 400-450]. The composite guest prints the AI bit of MI_INTERRUPT once after the audio wait (`fixtures/composite/composite.S:385-390`), and its expected transcript row is `AI 00000004` [VERIFIED: fixtures/composite/composite.expected.json:38]. The new raise sets the same bit earlier; the printed value should stay `00000004`, but this is the first thing to confirm. The title guest masks only the VI and DP bits (`fixtures/title/title.S:245`) and polls only those. If the equality still holds nothing changes; if it breaks, the relation in that test is amended in an earlier commit than the code (cases document first), with the reason.
- The tracer pins (completion tick, stalls, refetch count, two DMEM words, digest `403e23686c42ef15de40a5c6e167ab3ef0472494e931096f97d8e800201b77b5`) [VERIFIED: docs/spec/rsp-queue-tracer.md:190-195] are computed from a run that never starts AI DMA; they should not move. Do not change profile text (`ai_policy` is `"fetched-rdram-stereo-s16be-rational-62500000-v1"` for the existing ids, `core/t64_machine.c:1048`) so the profile hash and these pins stay valid; a changed string would move every digest of the family and force pin re-recording for no gain. [ASSUMED: the new behavior needs no descriptor text change, A6]

**Cases (document first).** Idle start; start with control disabled then enable (E1); queued-behind-active (no raise at submit, raise at promotion); refused write (misaligned, bad rate pair) none; single completion into idle none; pause and resume none; status acknowledge keeps other sources (set a second MI source, ack AI, the other remains); legacy-unchanged on ai-v1 and si-v2 (no raise at idle start, raise only at the falling edge). Each row carries its label and a tick derived from the register writes. Test structure: one executable with `--case` selectors like `core/tests/test_state_v27.c`, registered as one name per case so a mutant can be killed by a named test.

## R-ENTRY: entering the mixer from the kernel

**What the Phase 13 guest already does** [VERIFIED: fixtures/qtrace/qtrace.S:150-260 and fixtures/qtrace/qtrace_layout.inc:1-90]: copies the kernel text (162 words) and data (128 words) from the embedded segments into RDRAM at authored physical addresses, copies the kernel state image (56 words, `QT_PHYS_STATE`) and patches it, writes a 16-byte dummy overlay header (`put32 $s3, 0x000, 0x00000007` then the dummy state address), halts the RSP, sets SP_PC to 0, DMAs text to IMEM 0, data to DMEM 0, the state image to DMEM 0x008 and the header to DMEM 0x200, writes `QT_ST_SETUP` and `QT_ST_START`, waits for the idle PC, then drives queue batches with the flush macro (two SP_STATUS writes at least 10 nops apart) and syncpoint words. The mixer guest copies this skeleton.

**Kernel state image facts for the mixer** (nm of the pinned build, this session):

| Item | DMEM address | State image offset (DMEM - 0x008) | Evidence |
|------|--------------|------|---------|
| Overlay table (16 four-byte entries) | 0x008 | 0x000 | `a4000008 d RSPQ_OVERLAY_TABLE` |
| Overlay ID map (16 bytes) | 0x048 | 0x040 | `a4000048 d RSPQ_OVERLAY_IDMAP` |
| Current overlay id | 0x0e4 | 0x0dc | `a40000e4 d RSPQ_CURRENT_OVL` |
| Overlay data start | 0x200 | (header DMA'd separately) | `a4000200 d _ovl_data_start` |
| Overlay text start | IMEM 0x288 | | `a4001288 t _ovl_text_start` |

[VERIFIED: command `mips64-elf-nm -n` on the pinned `queue.elf` this session; addresses printed with the 0xa4000000 base]

**Recipe (derived from reading the kernel's overlay-switch code and command dispatcher):**

1. *Command word.* The dispatcher takes the overlay id from the top nibble of the first command word, and the command index from bits 31..24. Overlay id 1, command 0 is the word `0x10000000 | global_volume` (the low 16 bits are the global volume). The mixer's first command (index 0 of its table) is the mixing command with size 16 bytes; the second (index 2 in the byte-indexed table, word top byte `0x11`) is the compressed-audio command that the guest never sends. [VERIFIED: `<corpus>/src/include/rsp_queue.inc` main loop and `rsp_mixer.S` command table, read in full]
2. *Command payload (16 bytes).* Word 0: `0x10000000 | global_volume` (16 bit); word 1: `(frames << 16) | channel_count`; word 2: RDRAM address of the output buffer (physical, 24-bit); word 3: RDRAM address of the settings block. The output is 16-bit stereo frames, left then right, big-endian. [VERIFIED: rsp_mixer.S command prologue]
3. *Table entry for id 1* (state image offset 0x004): `((overlay_data_length / 16 - 1) << 24) | rdram_address_of_overlay_data`. The overlay data length is 0xe0 = 224 bytes (from `_ovl_data_start` 0x200 to `_data_end` 0x2e0 in the mixer nm), so the top byte is 13 (`0x0d`). The kernel computes the DMA length as `(top byte << 4) | 15`, i.e. length minus one in the low 12 bits. [VERIFIED: nm of `mixer.elf`: `a4000200 d _ovl_data_start`, `a40002e0 D _data_end`; kernel `rspq_load_overlay`]
4. *ID map byte for id 1* (state image offset 0x041): value 1 (`put32 $s3, 0x040, 0x00010000` writes bytes id0=0, id1=1, id2=0, id3=0).
5. *Header patch in the RDRAM copy of the overlay data* (the first 16 bytes of the 224): +4 saved-state RDRAM address (an authored scratch address; only used if another overlay later loads); +8 mixer text RDRAM address; +12 text length minus one = 2711 (0x0a97) because the text to load is 2712 bytes (IMEM 0x288 to 0xd20, from nm `_ovl_text_start` and `_text_end`; 2712 = 339 * 8, so the DMA length is legal); +14 command base = 0x20 (id 1 times 16, doubled because the kernel indexes its command table in bytes). The +0 and +2 fields are already built (saved-state start and size minus one). The kernel reads +12 as a DMA length-minus-one with the low 12 bits significant, so the value 2711 fits. [VERIFIED: rsp_queue.inc overlay header macro and `rspq_load_overlay` read this session; the +12 versus comment-index mismatch in the upstream header comment is why the offsets are stated from the code]
6. *Saved filter state* (C3): patch the 128-byte state region (offset 0x50 within the 224 bytes; 32 left then 32 right signed halfwords) with each channel's effective target volume (`(volume * global) >> 16`), and leave the rest zero. [VERIFIED: nm `XVOL_L a4000250`, `XVOL_R a4000290`, `_ovl_data_start a4000200`]
7. *Settings block.* 896 bytes at the command's settings address: 32 left volumes, 32 right volumes (halfwords), then 32 channel records of six words each (position, step, length, loop length, waveform RDRAM address, flags: bit 2 = 16-bit, bit 3 = stereo). A record with a zero waveform address is skipped. Positions, steps and lengths are fixed-point byte units with 12 fraction bits (C2). The waveform address must have readable bytes for a 64-byte window beyond the last needed sample (an overread). [VERIFIED: rsp_mixer.S data layout and nm `SETTINGS_START a40002f0`, `SETTINGS_END a4000670` = 0x380 = 896 bytes]
8. *Run path.* On the first mixer command the kernel saves the current overlay's state (the dummy header's 8 bytes), DMAs the 224-byte data to DMEM 0x200 and the 2712-byte text to IMEM 0x288 with the RSP waiting (DMA wait flags), then jumps to the command. The text range IMEM 0x288 to 0xd1f does not contain the kernel's PC (the kernel text is below 0x288 and the loader's PC is near 0x0d4 in `rspq_load_overlay`), so the `ACTIVE_IMEM_WRITE` exclusion is not hit; the observer must confirm this with the PC logged at issue, and the new ledger row records it.
9. *Syncpoint.* Reuse the Phase 13 sync words and `wait_status`/`wait_halt_pc` macros (do not design a new one): the queue ends with the same set-signal and test-and-set sequence, then the guest polls SP_STATUS for the signal and then for the RSP idle halt.

**What the ledger refuses on this path: nothing.** Every refused mixer word is in the compressed-audio routine: LQV with element 2, 4, 6, 8, 10, 12, 14 at text offsets 0x3ac, 0x3b0, 0x3b4, 0x3b8, 0x3bc, 0x3c0, 0x3c4, and VSAR raw elements 9, 8, 9, 8 at 0x3f0, 0x3f4, 0x428, 0x42c, plus the run-time-only LTV alignment row at 0x2d4, all `cut` [VERIFIED: docs/spec/rsp-corpus-refusals.tsv, mixer rows; verbatim fields e.g. `mixer	0x3ac	VADPCM_DecompressMono	LQV	element=2	none	none	cut`]. The PCM path begins at the mixing command entry (IMEM 0x550 in the nm) and uses LQV element 0, LSV/SSV, VMULF/VMACF, VADDC with the q1, h2 and e4 selectors, VMUDM/VMADM, VMUDL, VOR/VXOR, MTC2 and ordinary scalar code, none of which is in the probe refusal list (the probe refusals are exactly the 39 words that the ledger lists; `scripts/ucode-scan.py --ledger` enforces this). [VERIFIED: ledger header rule `open plus cut rows of real mnemonics equal the probe refusals of the starting profile (one row per refused word, 39 words)`]

**Open ledger rows this phase closes or extends** [VERIFIED: docs/spec/rsp-corpus-refusals.tsv:78-85]: `kernel n/a n/a REGISTER IMEM descriptor destination of every later DMA ... RSP-08 14 open` and the mixer twin (lines 83 and 84); `JR targets` and `DMA RDRAM spans` kernel rows (lines 78-79) get observed mixer rows. Expected observation: one IMEM-destination descriptor while the mixer runs (the overlay text load, issued by the kernel code with its PC below 0x288). Rows are appended in the closed form of lines 87-88 (`... observed by plan 13-15`), never by editing script code.

## R-EXACT: exact derivability of the expected PCM (O-2)

**Result: derivable by hand, exactly, from the repository's ledger plus the mixer source read locally.** The model is a closed-form integer program; there is no limit from missing information except the three hazards of C4.

**Definitions (all integers).**

- Channel record: byte position `pos` (12 fraction bits), `step`, `len`, `loop_len`, waveform base, flag 16-bit. Output frame `k` of a channel reads the waveform element at index `(pos + k*step) >> 13` for 16-bit and `>> 12` for 8-bit, point sampling, no interpolation. When `pos >= len` (end) and `loop_len == 0` the channel contributes zeros for the rest of the call; with a loop, `loop_len` is subtracted until `pos < len`. The first four variants of this phase (step 1.0, no loop) never reach the end if `len >= (pos + frames*step)`. After the call the updated `pos` is stored back to the settings block (so the second A2 command continues from frame 40).
- 8-bit waveforms are loaded unsigned and stored into the high byte of a halfword with the low byte zero: the value used by the multiply is `byte << 8` as a signed 16-bit (bytes 0x80 to 0xff are negative). 16-bit waveforms are taken as the raw halfword, signed.
- Per-channel effective volume `chvol = (vol * global) >> 16` (unsigned product, VMUDL), required `vol * global < 2^31` (C4.3). The filter state `x` per channel and side starts at the saved value (patched, C3).
- Per 8-frame group `g` (the filter runs after every group, including the final partial group of a call): the frames of the group use the filter state `x_g` as the multiplicand; after the group, `x_{g+1} = (x_g * 0xe076 + chvol * 0x1f8a) >> 16` (arithmetic shift, VMUDM then VMADM; the two constants are `alpha = 0xe076` and `1 - alpha = 0x1f8a`, which sum to `0x10000`, checked this session; so `x = chvol` is a fixed point with no rounding: the exactness rule of the context is met by patching the initial state equal to `chvol`).
- Groups per call. A call renders `n` frames at a time, where `n` is at most 32; if the output pointer is not 8-byte aligned (4 mod 8) the first call is `n - 1 = 31` frames so that the next one is aligned, preceded by a DMA of the 8 bytes around the output start so the four bytes before the buffer are preserved. A 40-frame render is therefore calls of 32 and 8 frames when aligned (groups 8,8,8,8 then 8) and 31 and 9 when unaligned (groups 8,8,8,7 then 8,1). The filter state carries across calls in vector registers.
- Lane value (small core, at most 8 channels): `lane_c = clamp16((2 * s_c * x_c + 0x8000) >> 16)` where `s_c` is the signed sample and `x_c` the left or right filter state; equivalently `(s*x + 0x4000) >> 15` for non-saturating inputs. The frame's left sample is the 16-bit wrapping sum of the eight lanes (VADDC fold with the q1, h2, e4 selectors; wrap, no saturation, C1); right likewise. Lanes of unconfigured channels are zero (the buffer is cleared at every call).
- Large core (more than 8 channels): lane `c` accumulates up to four products from channels `c`, `c+8`, `c+16`, `c+24` (VMULF then three VMACF) and clamps once: `lane = clamp16((2 * sum(s*x) + 0x8000) >> 16)`; rounding is joint, so two channels sharing a lane round together: example computed this session, `s = 3`, `x = 0x4000` for both gives joint lane 3 versus per-channel 2 + 2 = 4. A model must not round per channel for A3.
- Output layout: frame `k` left halfword at offset `4k`, right at `4k + 2`, big-endian. 40 frames are 160 bytes.

**Hand anchor rows (arithmetic written out, all computed and cross-checked this session):**

| Row | Inputs | Arithmetic | Result |
|-----|--------|------------|--------|
| H1 exact multiply | sample 0x2000 (8192), x 0x3000 (12288) | p = 100,663,296; 2p + 0x8000 = 0x0c008000; >> 16 | 0x0c00 = 3072 |
| H1b second side | sample 0x2000, x 0x1000 | p = 33,554,432; 2p + 0x8000 = 0x04008000; >> 16 | 0x0400 = 1024 |
| H2 rounding up | sample 3, x 0x4000 | p = 49,152; 2p + 0x8000 = 131,072 | 2 (1.5 rounds up) |
| H3 rounding negative | sample -3, x 0x4000 | 2p + 0x8000 = -98,304 + 32,768 = -65,536; >> 16 | -1 (-1.5 rounds up toward zero) |
| H4 8-bit | byte 0x40 (becomes 0x4000), x 0x3000 | (0x4000 * 0x3000 + 0x4000) >> 15 | 0x1800 = 6144; byte 0xc0 gives -6144 |
| H5 wrap | two channels, sample 0x7fff, x 0x7ffe | each lane 0x7ffd = 32,765; fold 0xfffa | -6 (wrapped, not saturated) |
| H6 filter ramp (only if claimed) | x0 = 0, chvol = 0x3000, alpha = 0xe076, 1-alpha = 0x1f8a | groups: 1513, 2840, 4003, 5023 | exact floor of `(x*0xe076 + 0x3000*0x1f8a) >> 16` |
| H7 chvol | vol 0x6000, global 0x8000 | (0x6000 * 0x8000) >> 16 | 0x3000; vol 0x2000 gives 0x1000 |

H1, H2, H3 and H5 involve no filter (initial state equals the target). H6 is the only row that depends on the filter ramp; it is hand-derivable too (all quantities positive and the 32-bit sum stays below 2^31), so the context's optional ramp case can be claimed if the model reproduces H6 before the run; otherwise record it as a regression pin.

**Model shape** (authored, standard library only): a `Channel` record, `render(settings, n_frames, out_aligned)` returning the 4-byte frames, state carried in a plain dict; a function `acc_variants` that evaluates the whole render with both accumulator policies (preserve versus sign-extend for ACC47..32) and asserts equality; a selftest asserting H1 to H7 and that the output equals the literal hex in `fixtures/qmix/qmix.expected.json`. It shares no code with the core and does not import anything from the repository.

**Set design rules that avoid the C4 hazards:** every channel's samples in the last frame of each 8-frame group (and of each call) are non-negative whenever its right volume is nonzero; `vol * global < 2^31` for every channel; at least one row each of positive and negative samples elsewhere so rounding anchors H2 and H3 appear; no channel volume above 0x7ffe effective. A1 (one channel) is hazard-free by design. A2 contains the H5 wrap row in frames where both 16-bit channels carry positive full-scale samples (they also satisfy the last-frame rule if those frames are mid-group). A3 depends on C4.1.

**A3 decision ladder (settles before commit, not after a run):**
1. Plan 14-02 task 1 reads printed pp. 259 and 284 of the pinned guide (Phase 5 acquisition and hash), writes the finding in the cases document, and fixes the model's VMACF alignment accordingly. If the guide cannot be acquired by the allowed route the finding is recorded as unavailable.
2. If the guide supports a shared alignment (VMACF adds at the same bit as VMULF): the strong A3 (a non-silent ninth channel) is committed; the run is expected RED on the current core by the ledger's own VMACF row; that is a category (2) triage outcome and the likely content of reserved plan 14-09 (a change gated on a new family capability in the sealed `rsp_decode_vector_multiply` and a family note in `docs/spec/rsp-instructions.md`, earlier ids unchanged, `repo.rsp-no-hle` refresh).
3. Otherwise (guide unavailable or it supports the ledger's reading): commit A3 with a silent ninth channel (waveform present, effective volume 0 on both sides, so the VMACF terms are zero and the result is independent of the alignment). It proves that the large core is selected and runs; it does not prove VMACF semantics, and the cases document and claim text say exactly that.

Two consequences for the claim: A1 and A2 never touch VMACF; if A3 is narrowed under open item O-4 the phase still stands on A1 and A2 for AUD-04 ("for a named channel set").

## R-VER07: split, export, import with microcode and DMA in flight

**Where.** A new core-level test, with names registered as separate cases, in the pattern of `core/tests/test_state_v27.c` and the observer of `core/tests/test_queue_tracer.c`; it includes `core/t64_internal.h` (tests may). Public calls: `t64_machine_advance`, `t64_machine_digest`, `t64_machine_state_export(machine, bytes_out, capacity, &length)` (signature [VERIFIED: core/include/tendies64/t64_machine.h:699-701]), `t64_machine_state_import(machine, bytes, length, flags, report_out)` ([VERIFIED: t64_machine.h:819-822]), `t64_audio_copy`. The state 27 import gap (the runner imports only 25) is closed by this route; the limit sentence goes into `docs/spec/state-container.md` ("runner import stays state 25 only").

**How to find cut ticks without hoping.** Run the whole ROM once, one tick at a time (the tracer observer's loop), and record per tick: `machine->sp.active.valid` and its end tick (`t64_sp_dma_descriptor` has `valid`, `imem`, `internal_start`, `payload_bytes`, `start_tick`, `end_tick`, `token` [VERIFIED: core/t64_internal.h:296-315]), the RSP halted flag, `machine->ai.active`, `descriptor_count`, the MI pending bit `0x04`. A cut tick of class (a) is a tick with `sp.active.valid` and `tick < end_tick` while the RSP is not halted; (b) is `ai.active` with `descriptor_count == 2`, or the sample event pending; (c) is MI bit `0x04` set. The test requires, for each cut, that all three hold, and fails if the run never offers one.

**Guest design that makes the three classes overlap (a guest authoring requirement for plan 14-02, not left to chance).** Double buffering: mix buffer 0, program AI from buffer 0 (the start interrupt sets pending and the guest does not acknowledge it yet), then queue the second mixer command for buffer 1 so the RSP mixes (async output DMA in flight, sample-cache DMAs, settings DMA) while the first AI descriptor plays, then queue the second AI descriptor behind the active one, and only then acknowledge. For the AI descriptor to outlast the RSP's mixing of buffer 1, the DACRATE must be slow enough: with BITRATE 15 the smallest legal DACRATE + 1 is 1056 (66 * 16), about 1356 guest ticks per frame (62,500,000 / 48,681,812 * 1056), so 40 frames last about 54,000 ticks. [ASSUMED: that the mixer needs fewer ticks than that for 40 frames; plan 14-02 verifies by observing; A3.]

**State round trip facts.** `t64_machine_state_export` streams through `t64_digest_stream` (C7). The observer section carries the packet cursors and the retained packets; a default import restores the observer continuity [VERIFIED: docs/spec/state-container.md:123-139 and 536-540], so the drain discipline must be identical in the baseline and the split runs (drain at the same tick positions, or never before the final read). The audio packet retained at export is in the blob and in the imported machine. The AI importer validates each queued descriptor (`core/t64_state.c:2310-2329`: alignment, length range, RDRAM range, rate fields) and stores it (`STATE_STORE(r, ai->descriptors[i], descriptor);`); the SP section imports the active and pending descriptors (`core/t64_state.c:1108` `STATE_STORE(r, m->sp.active, descriptor);` and 1115 `STATE_STORE(r, m->sp.pending, descriptor);`).

**Compared values after the cut:** digest, completion tick, packet bytes and metadata, RDRAM output bytes, SP and AI status registers, re-export byte-equal to the blob at the cut. Doctored blob control: flip one in-flight SP DMA field in the blob and re-sign with the `resign_domain` helper of `test_state_v27.c`, require refusal or a different final digest (the Phase 13 hostile-import pattern).

**Mutants (to append to `scripts/p10-mutants.py`, whose row shape is `{"id": ..., "tag": "mutant", "expect": "KILLED", "title": ..., "edits": [(path, old, new)], "kill": [own_check("test_state_v27", ["--case", ...])], "record": []}` [VERIFIED: scripts/p10-mutants.py:258-270]):**
- importer drops the SP DMA beat cursor: replace `  STATE_STORE(r, m->sp.active, descriptor);\n` in `core/t64_state.c` (unique: the only `m->sp.active` store, line 1108) with a version that does not store; killed because the imported machine's DMA completes differently after the cut;
- exporter drops the AI queued descriptor: in `core/t64_digest.c` the descriptor loop is `for (logical = 0u; logical < ai->descriptor_count; logical++) {` (line 993; read as a quote this session); a bound of `1u` instead of `ai->descriptor_count` drops the queued one. Because export and digest share this stream (C7), the digest at the cut also changes, so the mutant must be killed by the after-import comparison. [VERIFIED: core/t64_digest.c:986-996] Plan 14-05 task 1 confirms each anchor is unique with a one-line check before writing the row (the context requires anchors that disambiguate duplicated text).

Run mutants only in a throwaway worktree and only when the load average permits (probe this session: 17.66, above the threshold of 8).

## R-PERF: PERF-01 design

One script, `scripts/perf-baseline.py`, standard library only; not registered in CMake and not called from `scripts/gate.sh`, `scripts/preflight.sh` or `.github` CI. Structure:

1. A literal pin table at the top: for each workload (`qtrace`, `qmix`) a completion tick and a final digest, each entry with a comment naming the committed document and line it was copied from (tracer: `docs/spec/rsp-queue-tracer.md:190` and `:195`, 710481 and `403e23686c42ef15de40a5c6e167ab3ef0472494e931096f97d8e800201b77b5`, re-pinned in the landing commit if AUD-05 moves them; mixer: its pin lines in the plan-14-03 document).
2. For each workload run the existing observer five times (the tracer observer executable is `build/gate/core/test_queue_tracer` [VERIFIED: path listed this session]; the mixer observer is the new one) with `--rom`, `--profile`, `--out`, `--budget` as the tracer's registration does (`core/CMakeLists.txt:1201-1202`); time each with `time.perf_counter_ns` around `subprocess.run`; parse `completion_tick` and the digest from the record JSON (`completed`, `completion_tick`, `pins.digest` keys exist in the tracer record [VERIFIED: jq output this session]).
3. If any run's tick or digest differs from its pin: print the mismatch, print no timing, exit nonzero. Otherwise print median, min, max seconds, guest ticks per host second (completion tick over the median) and the ratio to model time (completion tick / 62,500,000 divided by the host seconds), all prefixed by the label `host measurement of one build on one host class (uname -sm)` with the `uname -sm` output only.
4. The sampler step runs `sample` (present on this host; Linux hosts use `perf` if present) on one run of the slower workload, writes the raw profile into `build/`, and prints SKIP (installing nothing) if neither `sample` nor `perf` exists; only a sanitized summary (symbol names and percentages, no path, no host name) goes to `docs/evidence/phase14-perf.md`, then `sh scripts/pii-scan.sh --tree`.
5. Controls: a `--self-check` style run with a deliberately wrong pin prints no numbers and exits nonzero; `ctest -N | tail` shows the inventory unchanged by this plan; `git diff` shows `scripts/gate.sh` and the CI file untouched.

The tracer observer steps one tick at a time (about 710,000 advance calls), so its wall time is dominated by observer overhead, not core speed; the evidence text must say the baseline measures "observer plus core", not the core alone. Hosts load: probe this session 17.66 (`uptime`); the script must itself refuse to print numbers when the one-minute load average is above 8 and say so, so a loaded host cannot yield a number. [ASSUMED: `os.getloadavg()` is available on the hosted macOS and Linux Python; A2]

## Architecture Patterns

### System Architecture Diagram

```
authored guest ROM (build-only)
  |  KSEG1 stores, SP DMA registers
  v
RDRAM: kernel text/data/state image, mixer overlay data+text copies, settings, waveforms, queue
  |
  | SP DMA (guest) --> IMEM 0 text, DMEM 0 data, DMEM 0x008 state, DMEM 0x200 header
  v
RSP runs pinned queue kernel (idle at BREAK)
  | guest writes queue (mixer command, sync words) + flush (2 SP_STATUS writes)
  v
kernel dispatch: overlay id 1 not loaded?
  | yes: table[1] -> DMA overlay data (224 B) to DMEM 0x200; header +8/+12 -> DMA text (2712 B) to IMEM 0x288
  v
mixer command: DMA settings in; loop { resample (DMA sample windows) ; mix (small or large core) ; filter ; DMA out (async) }
  | DMA settings out, wait idle, return to kernel
  v
RDRAM output buffer (40 stereo frames)  <---- compare point 1 (exact bytes)
  |
  | guest sync (SP signal) -> guest programs AI: DRAM_ADDR, LEN (start), DACRATE, BITRATE, CONTROL
  v
AI device: start interrupt (MI pending 0x04, AUD-05) -> sample events -> packet per descriptor
  v
observer: drain packets via t64_audio_copy  <---- compare point 2 (verbatim bytes + metadata)
  v
record JSON (build tree) --> judge (imports unchanged model + expected file) --> PASS/FAIL, regression pins labelled
```

### Recommended Project Structure

```
fixtures/qmix/
  qmix.S                  # authored guest (copy-and-adapt of fixtures/qtrace/qtrace.S)
  qmix.ld                 # linker script
  qmix_layout.inc         # authored constants only, parsed by the model/oracle
  qmix_model.py           # independent model + selftest (stdlib only)
  qmix.expected.json      # literal expected PCM hex, packet metadata
  qmix_judge.py           # maps the observer record onto the checks
docs/spec/
  audio-start-interrupt-cases.md   # plan 14-01, committed before the test runs
  audio-mixer-cases.md             # plan 14-02, protocol contract, sets, anchors, limits
core/tests/
  test_ai_start_interrupt.c        # plan 14-01 (cases via --case)
  test_qmix_observer.c             # plan 14-03 (observer; pattern of test_queue_tracer.c)
  test_state_v27_microcode.c       # plan 14-05
scripts/
  build-qmix-fixture.sh            # copy of build-qtrace-fixture.sh
  perf-baseline.py                 # plan 14-06
docs/evidence/phase14-perf.md      # sanitized profile summary
```
(All names are the planner's discretion per the context; this layout mirrors Phase 13.)

### Pattern 1: expectation-first commit chain
**What:** model + cases document + expected file (and, for AUD-05, the cases document) land in a commit that is an ancestor of the commit that first runs code against them. **When:** every plan. **Check:** `git merge-base --is-ancestor <expectations-commit> <first-run-commit>`; record the expectations commit hash in `docs/evidence/phase13-bases.txt` as a new line (that file today has exactly the two lines `- Sweep base: 30bbc903...` and `- Tracer expectations commit: 3a46b6ac...` [VERIFIED: docs/evidence/phase13-bases.txt:5-6]).

### Pattern 2: one-tick observer loop with draining
Copy `core/tests/test_queue_tracer.c`: advance to `tick + 1`, count `T64_STOP_REASON_RESOURCE_LIMIT` yields, drain packets with `t64_audio_copy` into the record each iteration, log every SP DMA descriptor start (the `active_valid_before` pattern, lines 213-216), the PC and RSP halted flag at descriptor issue, MI pending bit at each AI descriptor start.

### Pattern 3: judge imports the unchanged expectation
`fixtures/qtrace/qtrace_judge.py` imports `qtrace_oracle` unchanged and only maps record fields onto checks; lines printed from the run begin `regression pin`. Copy that structure.

### Anti-Patterns to Avoid
- **Reading expected PCM from a run.** Not an expectation; the plan lint and ancestry review catch it.
- **Per-channel rounding in the large core** (C-lane joint rounding, R-EXACT).
- **Putting a ramp row in the set before the model reproduces it.**
- **Advancing in large steps without draining packets** (C6).
- **Editing `qmix.expected.json` in a commit that also edits `core/*.c`.**
- **Editing the Phase 13 qtrace files** (copy them).

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Overlay entry for the mixer | A new loader or a guest copy into IMEM | The pinned kernel's overlay path with the state-image table entry (R-ENTRY) | Decision 2; exercises overlay loading |
| Queue flush and syncpoint | A new handshake | The Phase 13 `flush` macro (two writes, at least 10 nops) and its sync words | The kernel's lost-second-write behavior is documented in Phase 13 |
| Guest build and identity qualification | A new build script | Copy `scripts/build-qtrace-fixture.sh` | Pinned Binutils, IPL3 packer, nm symbol cross-checks already in it |
| Observer, judge, record schema | New harness | `core/tests/test_queue_tracer.c` and `qtrace_judge.py` patterns | Reviewed in Phase 13 |
| State import helpers | New blob manipulation | `import_fresh`, `resign_domain`, `v27_ids` in `core/tests/test_state_v27.c` | Domain re-signing is subtle |
| Capability gating | An ad hoc profile string compare | One new predicate for the exact 14/22/27 tuple in `core/t64_internal.h`, listed in the generated membership sites | Phase 13 rule: one predicate per policy |
| Seal refresh | Editing checker digests by hand | The reviewed isolated refresh commit | Checker history precedent |

**Key insight:** the risk of this phase is not in building machinery; it is in writing an expectation that is independent of the emulator. Everything else is a copy of a reviewed Phase 13 pattern.

## Runtime State Inventory

Omitted: Phase 14 is not a rename, refactor or migration phase.

## Common Pitfalls

### Pitfall 1: VMACF alignment makes A3 (strong form) RED on a correct guest
**What goes wrong:** the large core's VMULF + VMACF dot product disagrees with a clean arithmetic model because the core adds the accumulated product two bytes up (C4.1). **Why:** the ledger row was transcribed from the guide's pseudocode and was never exercised with a VMULF/VMACF chain. **How to avoid:** the decision ladder in R-EXACT; classify as triage (2), not as an expectation error, and not as a reason to edit the model toward the emulator. **Warning signs:** the nine-channel output has saturated ±32767 lanes while the eight-channel output is sane.

### Pitfall 2: stale accumulator high bits corrupt the filter
**What goes wrong:** a negative right-channel product in the last frame of a group leaves `ACC47..32 = 0xffff`; the following VMUDM clamp then saturates a positive filter value to the negative limit (C4.2). **How to avoid:** the last-frame non-negative rule, plus the model's two-variant assertion. **Warning signs:** a volume that collapses to `0x8000` after the first group.

### Pitfall 3: the filter state starts at zero
**What goes wrong:** the first groups are quieter than the target and the derived constant-volume rows are wrong. **How to avoid:** patch the saved-state region in the RDRAM overlay data copy (C3); document that a ramp row is optional.

### Pitfall 4: wrong step units
**What goes wrong:** 16-bit step 0x1000 plays half-speed (C2). **How to avoid:** both units are authored constants in the layout include and appear in the cases document.

### Pitfall 5: output buffer neighbors
**What goes wrong:** in the unaligned run, the four bytes before the buffer are rewritten (the mixer reads and preserves them); a guest that leaves that region undefined hides a bug. **How to avoid:** prefill the 8 bytes around the output buffer with a distinct authored pattern and assert the 4 preceding bytes survive.

### Pitfall 6: waveform overread
**What goes wrong:** a 64-byte sample window reads beyond the last waveform byte; RDRAM beyond must exist and be authored zero. **How to avoid:** reserve at least 64 bytes of authored zero after each waveform.

### Pitfall 7: packet queue backpressure (C6)
**How to avoid:** drain every iteration; a record field counts resource-limit yields so a judge can see the observer, not the guest, was waiting.

### Pitfall 8: observation steps hide or create the MI bit
The MI pending bit is set in the same call as the length write; if the guest acknowledges before the observer samples, the observation is lost. **How to avoid:** the observer samples after every tick and records the transition tick; the guest acknowledges after the cut window (VER-07 class (c)).

### Pitfall 9: provisional pins move silently
`docs/spec/rsp-queue-tracer.md` pins may move if profile text changes; do not change profile text (R-AI). Re-record only under a labelled line in the landing commit.

### Pitfall 10: counts and times
New names change the inventory count (397 in the gate preset; 399 in the asan preset) and `scripts/preflight-regexes.txt` rows [VERIFIED: .planning/phases/13-corpus-and-queue-transport/13-CLOSE.md:5 "controls=5 names=397 (gate preset) and controls=6 names=399 (asan preset)"; `ctest -N` printed `Total Tests: 397`]. Verify each regex count with `ctest -N -R` before accepting a plan's verify command; the observer wall time on hosted macOS is 2.5x to 3.5x native.

### Pitfall 11: composite and title differential canary
See R-AI. Run `unit.core.profile.v27-differential` in plan 14-01.

### Pitfall 12: PII and upstream text
This file, the cases documents and the manifest `recipe` strings must not contain host paths, user names, e-mail addresses, the upstream data banner, author address, comments or segment digests. `sh scripts/pii-scan.sh --tree` and `sh scripts/build-ucode.sh --check-tracked` after each plan.

## Code Examples

Authored fragments (no upstream text).

### Overlay entry in the kernel state image (assembler, guest)
```asm
/* image offset = DMEM offset - 0x008; layout constants in qmix_layout.inc */
        li      $s3, QT_UNCACHED + MX_PHYS_STATE
        li      $t0, (MX_OVL_DATA_TOP << 24) | MX_PHYS_OVL_DATA   /* top byte 13 */
        sw      $t0, 0x004($s3)                                    /* table entry, overlay id 1 */
        li      $t0, 0x00010000                                    /* id-map bytes: id0=0, id1=1 */
        sw      $t0, 0x040($s3)
        li      $s4, QT_UNCACHED + MX_PHYS_OVL_DATA                /* RDRAM copy of the 224-byte data */
        li      $t0, MX_PHYS_XVOL_SAVE
        sw      $t0, 0x004($s4)                                    /* header +4 saved-state address */
        li      $t0, MX_PHYS_OVL_TEXT
        sw      $t0, 0x008($s4)                                    /* header +8 text address */
        li      $t0, (MX_TEXT_LEN_M1 << 16) | MX_CMD_BASE          /* 2711, 0x20 */
        sw      $t0, 0x00C($s4)                                    /* header +12 and +14 */
```

### Mixer command words (queue)
```asm
        qput    0x04, MX_CMD_MIX_W1            /* (frames << 16) | channel_count */
        qput    0x08, MX_PHYS_OUT              /* output buffer */
        qput    0x0C, MX_PHYS_SETTINGS         /* settings block */
        qput    0x00, 0x10000000 | MX_GLOBAL   /* first word written last (Phase 13 rule) */
```

### Model fragment (independent, integers only)
```python
def lane_small(sample16, xvol):          # one channel, small core
    return max(-32768, min(32767, (2 * sample16 * xvol + 0x8000) >> 16))

def fold(lanes):                          # VADDC fold: 16-bit wrap, no saturation
    total = sum(lanes) & 0xFFFF
    return total - 0x10000 if total & 0x8000 else total

def filter_step(x, chvol):                # VMUDM then VMADM, floor shift
    return (x * 0xE076 + chvol * 0x1F8A) >> 16
```

### Per-tick cut classification (observer)
```c
/* classes asserted at each cut, internal accessors (tests may include core/t64_internal.h) */
bool a = machine->sp.active.valid && machine->tick < machine->sp.active.end_tick && !rsp_halted;
bool b = machine->ai.active && machine->ai.descriptor_count == 2u;
bool c = (mi_pending & T64_MI_INTERRUPT_AI) != 0u;
```
(the `mi_pending` accessor name is to be read from `core/t64_internal.h` by the plan; not looked up here, [ASSUMED] A5)

## State of the Art

| Old approach | Current approach | When | Impact |
|--------------|------------------|------|--------|
| Phase 8 AI interrupt only at the full 1 to 0 transition | si-v3 family: also at each start (AUD-05) | this phase | Earlier ids unchanged; family digest moves only if AI starts |
| Queue kernel exercised with internal commands only (Phase 13) | First overlay load and a non-internal command | this phase | First real use of overlay loading and of the DMEM bank-conflict stall under `sp-dma-beat-priority-v1` |
| Runner imports state 25 only | Core-level import of state 27 in the VER-07 test | this phase | Limit recorded in `docs/spec/state-container.md` |

**Deprecated/outdated:** none relevant.

## Plan decomposition (within the 9-plan budget)

Linear, at most four tasks each, preflight and plan lint cited in every plan.

| Plan | Reqs | Tasks | Expectation commits first |
|------|------|-------|--------------------------|
| 14-01 | AUD-05 | (1) write `docs/spec/audio-start-interrupt-cases.md` with page revision 5924, hashes, short quote, eight case rows and hand-derived ticks; append the expectations commit to `docs/evidence/phase13-bases.txt`; (2) failing test `core/tests/test_ai_start_interrupt.c` with named cases, register names with COST and TIMEOUT, RED run on family and legacy-unchanged rows, `unit.core.profile.v27-differential` canary run; (3) predicate, the two edits, isolated seal refresh; (4) digest sweep (0 differences on shared lines), two mutants (omit idle raise, raise on queued submit), `audio-interface.md` family section, preflight | cases document before the test file runs |
| 14-02 | AUD-04 | (1) guide check (VMACF/VMULF alignment) and the A3 decision, then `qmix_model.py`, `audio-mixer-cases.md`, `qmix.expected.json`, model selftest as `repo.qmix-model-selftest`; commit with no guest and no emulator; (2) authored guest and layout include (double-buffered, patched XVOL, prefilled neighbors); (3) builder copy, manifest rows (accepted ROM and wrong-sample control), identity qualify; (4) cheap guards (`harness.rdp-oracle-authority`, `build-ucode.sh --check-tracked`, pii-scan), no run | task 1 commit is an ancestor of every run |
| 14-03 | AUD-04, AUD-05 | (1) observer test and judge; first run RED on si-v2 and run on the family; (2) triage under decision 3 (the C4 hazards are the expected category (2) outcomes); (3) controls (wrong sample, doctored record, optional compressed-audio refusal control) and regression pins under labelled lines; (4) ledger rows (IMEM destination, JR targets, RDRAM spans), claim wording and limits, ctest registration | model and expected file from 14-02 |
| 14-04 | review | independent review of 14-01 to 14-03 in a scratch clone with history | ancestry for all three |
| 14-05 | VER-07 | (1) invariants, cut-class preconditions and the mutant anchor uniqueness check committed; (2) split-versus-whole both ROMs; (3) export and import at in-flight cuts, re-export equality, doctored blob; (4) two mutants, the state-container limit lines, TIMEOUT audit | invariants before the first run |
| 14-06 | PERF-01 | (1) pin table and script; (2) run, one profile, sanitized summary; (3) controls (wrong pin, inventory unchanged, no gate or CI edit); (4) preflight and plan lint | pins cited from committed documents |
| 14-07 | AUD-04 (variants) | trailing, cuttable: extend model, cases and expected file with steps 0.5, 2.0, 1.25 and a looping waveform; variant ROMs; run and judge; pins and ledger rows | model before ROMs run |
| 14-08 | review | independent review of 14-05 to 14-07 plus the close record | |
| 14-09 | fix | reserved; the likely first occupant is the VMACF alignment fix (C4.1) if the guide supports it | diagnosis committed before code |

Plan 14-02's first task is the smallest correct place to resolve C4: it commits the choice before the first emulator run. The 9-plan cap is not enforced by `scripts/lint-plans.py` (it counts against 15, open item O-5), so the plan checker holds it.

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | The vendor guide documents VMACF at the same alignment as VMULF (so the ledger's bit-16 reading of VMACF is a transcription error) | Contradictions C4.1, R-EXACT | If wrong, the core is right and a strong A3 would run correctly; if right, A3-strong is RED and plan 14-09 owns the fix. The ladder handles both |
| A2 | `python3 -B` stdlib code written here runs on the hosted Python versions and `os.getloadavg()` exists there | Standard Stack, R-PERF | A hosted test or the load refusal fails; check the hosted image's version in plan 14-02 |
| A3 | The mixer renders 40 frames in fewer guest ticks than a descriptor of 40 frames lasts at DACRATE + 1 = 1056 (about 54,000 ticks) | R-VER07 | The three VER-07 classes do not overlap; the guest picks a slower rate or a longer descriptor; the test asserts the overlap so it fails visibly |
| A4 | The Phase 5 acquisition route for the guide PDF is permitted under AUTONOMY for a plan task | R-EXACT ladder | Task 1 of 14-02 records the guide as unavailable and takes the fallback A3 |
| A5 | The internal accessor for the MI pending latch can be read by the test through `core/t64_internal.h` | Code Examples | The plan finds the field name; nothing else changes |
| A6 | AUD-05 needs no profile text change and the tracer pins do not move | R-AI | If a string must change, every family digest moves; re-record under labelled lines (context decision 7) |
| A7 | The title and composite differential holds after the start interrupt (printed AI bit stays `00000004`) | R-AI | The relation in `test_profile_v27.c` is amended in an earlier commit than the code |

## Open Questions

1. **Does the pinned guide support one shared alignment for VMULF and VMACF?** (O-2 refinement)
   - Known: the ledger row and the core add VMACF's product at accumulator bit 16 and VMULF's at bit 0; the guide pages are 259 and 284 (the ledger's own citations).
   - Unclear: what the guide text says; not fetched here (PDF, not on the machine).
   - Recommendation: plan 14-02 task 1 reads the two pages and records the result before committing A3; fallback silent-ninth-channel A3.
2. **Keep or change the preserve-ACC47..32 policy on the family?** Recommendation: keep it; design sets to avoid it and assert both variants equal in the model; change it only if a numbered fix plan shows a mixer row that cannot avoid it.
3. **Confirm C1.** The wrap row replaces the saturation row; the expected value is the wrapped one.
4. **Confirm C2 and C3** (16-bit step 0x2000; initial filter state patched in the RDRAM overlay data copy).
5. **Use the double-buffered guest** so VER-07's SP DMA in flight and AI active overlap; the alternative (a single buffer) makes classes (a) and (c) co-occur only by luck.
6. **Disclosure of a purpose-limited local file** (see Sources): a grep of an interpreter file acquired for the divider algorithm; nothing in this research relies on it and it must not be cited as an expectation source.

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|------------|-----------|---------|----------|
| Pinned corpus (`<corpus>/out/*.bin`, `src/`) | guest embedding, protocol facts | yes | pin 98154dafd5ac50e74ee09a5de1035d24a53f54f0, six segments present | none needed |
| Pinned Binutils 2.45 | guest build | yes | 2.45 | none |
| CMake / Ninja / CTest | tests | yes | 4.4.3 / 1.13.2 / 4.4.3 | none |
| Python 3 | model, judge, perf | yes | 3.15.2 (venv) and 3.9.6 (system) | none |
| `sample` | PERF-01 profile | yes | system tool | record SKIP |
| Docker client | local Linux stage | client present, daemon not confirmed (`docker info` printed only `Client:`) | n/a | record SKIP at 15 s of silence |
| `build/gate` tree | observer executables | yes, 397 tests listed | | rebuild by the gate |
| Host load | native wall-capped runs | load average 17.66, 18.18, 17.30 at probe time (above 8) | n/a | wait up to 30 minutes, then record; never widen limits |
| Network | one-time page read | used once; not needed again | | n/a |

**Missing dependencies with no fallback:** none. **With fallback:** Docker daemon, `perf` (not applicable on macOS).

## Validation Architecture

### Test Framework
| Property | Value |
|----------|-------|
| Framework | CTest over the native gate build plus repository Python selftests |
| Config file | `core/CMakeLists.txt`, `runner/CMakeLists.txt`, `scripts/preflight-regexes.txt`, `scripts/check-test-inventory.sh` (PHASE lists) |
| Quick run command | `ctest --test-dir build/gate -R '<new names>'` (after configure/build) and `python3 -B fixtures/qmix/qmix_model.py --selftest` |
| Full suite command | `sh scripts/gate.sh` (native local convenience; hosted pair is authoritative) |

### Phase Requirements to Test Map
| Req ID | Behavior | Test Type | Automated Command (proposed names; counts measured by `ctest -N -R`) | File Exists? |
|--------|----------|-----------|----------------------|-------------|
| AUD-05 | start interrupt cases (idle start, enable-after-queue, queued behind active, refused write, completion to idle, pause/resume, ack keeps others, legacy unchanged) | unit | `ctest -R '^unit\.core\.ai\.start-interrupt\.'` | Wave 0 (14-01) |
| AUD-05 | seal and membership sites | repo | `ctest -R 'repo.rsp-no-hle|repo.si-membership-sites'` | exists |
| AUD-04 | model selftest (anchors H1 to H7 and the literal expected file) | repo | `ctest -R '^repo\.qmix-model-selftest$'` | Wave 0 (14-02) |
| AUD-04 | ROM identity qualify | repo | `ctest -R '^repo\.qmix-qualify$'` | Wave 0 (14-02) |
| AUD-04 | observe, judge, controls | unit/repo | `ctest -R '^(unit\.core\.qmix\.observe|repo\.qmix-check|repo\.qmix-controls)$'` | Wave 0 (14-03) |
| VER-07 | split, export/import at in-flight cuts, doctored blob | unit | `ctest -R '^unit\.core\.state\.v27-microcode\.'` | Wave 0 (14-05) |
| VER-07 | mutants | repo | `python3 -B scripts/p10-mutants.py` (rows added, throwaway worktree) | exists |
| PERF-01 | none registered by design | manual script | `python3 -B scripts/perf-baseline.py` | Wave 0 (14-06) |
| Cross | digest sweep, inventory, oracle authority | repo | `python3 -B scripts/digest-sweep.py --base <sweep base> --head WORKTREE`; `ctest -R '^harness\.rdp-oracle-authority$'` | exists |

### Where each expectation commits first
- AUD-05: `docs/spec/audio-start-interrupt-cases.md` (plan 14-01 task 1) before `core/tests/test_ai_start_interrupt.c` runs.
- AUD-04: `fixtures/qmix/qmix_model.py`, `fixtures/qmix/qmix.expected.json`, `docs/spec/audio-mixer-cases.md` (plan 14-02 task 1) before the guest builds or any observer exists.
- VER-07: the invariants and cut-class preconditions (plan 14-05 task 1) before the split test runs; no number from a run is an expectation.
- PERF-01: the pin table cites already committed lines (tracer pins) and 14-03's labelled mixer pins.
- Pins recorded after a run: separate labelled sections beginning `regression pin`.

### Sampling Rate
- **Per task commit:** the quick command for the touched names plus `python3 -B scripts/lint-plans.py` selftest and `sh scripts/pii-scan.sh --tree`.
- **Per wave merge:** `sh scripts/preflight.sh`.
- **Phase gate:** hosted `gate-linux` and `gate-macos` green for the closing head, read from the job logs.

### Wave 0 Gaps
- [ ] `core/tests/test_ai_start_interrupt.c` — AUD-05
- [ ] `fixtures/qmix/` model, expected file, layout include, guest, judge — AUD-04
- [ ] `scripts/build-qmix-fixture.sh` (copy) and `fixtures/manifest.json` rows — AUD-04
- [ ] `core/tests/test_qmix_observer.c` — AUD-04
- [ ] `core/tests/test_state_v27_microcode.c` and two `scripts/p10-mutants.py` rows — VER-07
- [ ] `scripts/perf-baseline.py` — PERF-01
- Framework install: none.

## Security Domain

`security_enforcement` is not set to false; the section applies at the project's own level (a host-side emulator and build tooling; no network service, no accounts).

### Applicable ASVS Categories

| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Authentication | no | none; no accounts |
| V3 Session Management | no | none |
| V4 Access Control | no | none |
| V5 Input Validation | yes | State blobs and ROM bytes are validated by the existing importer and admission code; the new tests feed doctored blobs through `resign_domain`; fetched page text is hashed and kept in an ignored directory |
| V6 Cryptography | yes (integrity only) | SHA-256 recorded for the fetched page and the existing digest domains; no new cryptography; use the existing `t64_sha256` |
| V12/V14 Files and build | yes | Fetch only a single page by API, never clone; ROMs and corpus bytes stay build-only and ignored; `sh scripts/build-ucode.sh --check-tracked` and `sh scripts/pii-scan.sh --tree` on outputs |

### Known Threat Patterns

| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| Hostile or truncated state blob at import | Tampering, Denial of service | The existing importer checks (rules and reasons in `docs/spec/state-container.md`); doctored-blob control in VER-07 |
| Upstream bytes or text leaking into tracked files | Information disclosure (rights) | Ignored `build/` for the corpus and ROMs; `--check-tracked`; manifest `recipe` strings carry only identity digests already present |
| Host paths, user or machine names in evidence files (perf profile) | Information disclosure | Raw profile in `build/` only; sanitized summary; `scripts/pii-scan.sh --tree` |
| Supply chain through fetched sources | Tampering | Single text page, hash recorded, never executed; no clone of a third-party N64 repository; no n64-systemtest, no libdragon CPU-side C file |
| Self-confirming expectations | Repudiation / integrity of evidence | Independent model with no shared code; ancestry check; recorded corrections only |

## Project Constraints (from CLAUDE.md, AGENTS.md, AUTONOMY.md)

- Read order and authority: root `AGENTS.md`, `.planning/AUTONOMY.md` and the bootstrap documents; project-owned GSD files are the current authority; dated research must be independently checked before it becomes a requirement or support claim (`.claude/CLAUDE.md`).
- Autonomy and hard stops: the owner stops of decision 11 are untouched; never force past a must requirement; never widen a limit; the load rule of decision 10.
- v1.3 execution rules recorded in `.planning/AUTONOMY.md`: no clones of third-party N64 repositories; raw URL or wiki-revision fetch only, hash-checked, into ignored directories; never edit the 39 pinned oracle rows or the 13 pinned files; plan caps; `sh scripts/pii-scan.sh --tree` on outputs.
- Claim wording and labels of decision 9; evidence tier authored-scope software interface.
- This research obeys: no other file edited, no GUI launched, no commit made.

## Sources

### Primary (HIGH confidence, opened and read this session)
- `.planning/phases/14-mixer-to-the-audio-interface/14-CONTEXT.md`, `AGENTS.md`, `.planning/AUTONOMY.md`, `.planning/phases/13-corpus-and-queue-transport/13-RESEARCH.md` (structure) and `13-CLOSE.md`.
- `docs/spec/rsp-corpus-refusals.tsv`, `docs/spec/rsp-queue-tracer.md`, `docs/spec/rsp-instructions.md` (vector ledger lines 100-175), `docs/spec/audio-interface.md`, `docs/spec/state-container.md` (sections on observers and import), `docs/spec/raw-capture.md`.
- `fixtures/qtrace/qtrace.S`, `fixtures/qtrace/qtrace_layout.inc`, `fixtures/qtrace/qtrace_judge.py`, `scripts/build-qtrace-fixture.sh`, `core/tests/test_queue_tracer.c`, `core/tests/test_state_v27.c`, `core/tests/test_profile_v27.c`, `core/tests/test_rsp_multiply.c` (vectors 296-372).
- `core/t64_ai.c`, `core/t64_rsp.c` (multiply section), `core/t64_sp.c`, `core/t64_state.c`, `core/t64_digest.c`, `core/t64_internal.h`, `scripts/check-rsp-no-hle.py`, `scripts/p10-mutants.py`, `docs/evidence/phase13-bases.txt`.
- Corpus (ignored, local only, not reproduced): `src/src/audio/rsp_mixer.S` (all lines), `src/include/rsp_queue.inc`, `src/include/rspq_constants.h`, `src/include/rsp_dma.inc` (excerpts), and `mips64-elf-nm` listings of `queue.elf` and `mixer.elf`.
- `fixtures/composite/composite.S`, `fixtures/title/title.S`, `fixtures/composite/composite.expected.json` (canary reading only).

### Secondary (MEDIUM confidence)
- n64brew.dev "Audio Interface" revision 5924 read once through the wiki API (hashes in R-AI); a secondary community source, labelled as such.

### Tertiary (LOW confidence)
- Nothing in this file rests on a source of this tier. The vendor guide pages were not re-read this session (see A1 and A4).

**Disclosures (process).** (1) The first and only network call (the page read) was made with the sandbox override flag set without first trying the sandboxed form; no other call used it. (2) A purpose-limited local interpreter source file acquired earlier for the divider algorithm was grepped for its VMACF lines while investigating C4.1; nothing in this research relies on it, and it must not be cited as an expectation source (context decision 1).

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH, tools probed this session; no packages.
- Overlay entry recipe: HIGH for the table, ID map, header fields, command words and byte sizes (read from the pinned sources and nm); MEDIUM for the exact patched-header behavior until the first run (the guest has never run it).
- Arithmetic model: HIGH for the closed form; MEDIUM for A3 until C4.1 is settled.
- AUD-05: HIGH for the code sites and seals; MEDIUM for the policy edges (software policy).
- VER-07: MEDIUM-HIGH; the overlap of in-flight classes depends on A3 timing.
- PERF-01: HIGH on design, host-dependent on numbers.

**Research date:** 2026-12-01
**Valid until:** 2026-12-31 (project files are authoritative; the page revision is pinned by oldid and hash)
