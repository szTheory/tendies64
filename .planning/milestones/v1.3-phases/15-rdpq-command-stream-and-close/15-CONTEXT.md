# Phase 15: rdpq Command Stream and Close - Context

**Gathered:** 2026-12-02
**Status:** Ready for planning

<domain>
## Phase Boundary

The unmodified libdragon `rdpq` overlay (pinned commit, text and data segments already built and
digest-pinned in Phase 13), loaded as an overlay by the pinned queue kernel and driven by an authored
guest, sends its command stream through the RDRAM RDP buffer and the DPC registers to checked pixels.
The kernel's RDP buffer commands (`RdpSetBuffer`, `RdpAppendBuffer`, `RdpWait`) are first run here, so
the DPC behaviour the kernel needs (pending START, incremental END after drain, busy status) is
implemented first on the provisional `si-v3` family. The overlay must accept its detached images and
the RDP NoOp, forward passthrough commands as authored literals, clear and fill a target to
hand-derived pixels and raise one DP interrupt per SyncFull. After that one RSP-assembled triangle is
rendered and compared with an independent reference (or recorded as a regression pin). Then the
milestone closes: the carry-ins, the claim text of VER-08, the provisional ids no longer provisional,
and a measured cold `gate-macos` run of at most 750 s at the final head.

Requirements: VID-08, VID-09, VID-10, VER-08, GATE-05, CARRY-02.

Profile family: the four provisional `-si-v3` ids of Phase 13 (descriptor 14, model 22, state 27,
container 3). No new profile id, no state version change, no `core/include` edit (decision 9).

Inputs read for this record: `AGENTS.md`, `.planning/AUTONOMY.md`, `ROADMAP.md` (Phases 13 to 15 and
the rolling guardrails), `REQUIREMENTS.md`, `STATE.md`, the Phase 14 context, close and verification
records, the Phase 13 close record, `docs/spec/rsp-corpus-refusals.tsv`, `docs/spec/rsp-queue-tracer.md`,
`docs/spec/audio-mixer-run.md`, `docs/spec/state-container.md`, `docs/spec/rdp.md`,
`docs/abi/provisional-profiles.txt`, the layout of `fixtures/qtrace` and `fixtures/qmix`, the v1.2
milestone audit (carry-in rows), `docs/ci-reviews/LOG.md` (F-136 to F-145), the hosted job times of
the Phase 14 head, and the v1.3 fan-out synthesis and `lens-paths.md`. The `rdpq` overlay source and
includes were read locally from the ignored corpus directory for command shape only; nothing from
them is copied here. Where this file and an older report differ, this file wins. The locked milestone
record is `.planning/research/v1.3-fanout/SYNTHESIS.md`.

</domain>

<decisions>
## Implementation Decisions

Every choice below was taken from the project record without an owner prompt, as
`.planning/AUTONOMY.md` directs. None is an owner approval. Each decision names its reversibility.

### 1. Expectations first: how every expected value is derived before any run

- **One rule for all families.** A commit that holds expected values (cases documents, authored
  literal files, independent models and their selftests, hand-derived pixel arrays) is an ancestor of
  the commit that first runs the code against them. The order is proven by ancestry in the review
  plans, and each expectations commit is appended to `docs/evidence/phase13-bases.txt` (append, never
  rewrite) before the first run. Numbers recorded after a run are regression pins in labelled sections
  and never become pass criteria. No expectation is copied from upstream bytes, a first-run output, a
  digest, an emulator output or a helper shared with the core. A mismatch is first treated as a
  possible expectation error and re-derived from the cited rule; an expectation changes only through a
  recorded correction committed before the change (the plan 13-17 precedent), and an expectation file
  is never edited in a commit that also edits `core/*.c`.
- **VID-08 (DPC).** `docs/spec/dpc-pending-cases.md` (name at the planner's discretion): rows labelled
  cited, derived or software policy, each with hand-derived register values and ticks (START and END
  writes while idle, while busy and after drain; the pending START promoted when the current buffer
  drains; the incremental END extending a drained buffer; the BUSY and PIPE_BUSY status through the
  drain and until SyncFull completes; the START_VALID and END_VALID bits; refused writes; and the
  state export and import round trip at an in-flight cut). Cited source: the n64brew RDP interface
  page, read once at an immutable oldid into the ignored directory, with the oldid, the SHA-256 of the
  fetched bytes and a short paraphrase (no long quote) recorded in the spec; the vendor register header
  revision 1.21 mirror already recorded in the Phase 8 research is the second source. Where the cited
  text is silent (for example a START write on the same tick as a drain) the row is **software policy**,
  labelled unqualified against hardware, and is decided before the test runs.
- **VID-09 (rdpq stream).** Three expectation families, committed together before the guest exists:
  (a) **protocol contract** of the overlay (command ids and sizes of the overlay table, which commands are
  pure passthrough, the saved-state layout the guest patches, what each command appends to the RDP
  buffer), read locally from the corpus files and written as arithmetic, never reproduced; (b)
  **authored literals**: the exact RDP words each passthrough command must leave in the RDRAM RDP buffer
  (equal to the words the guest enqueued, by construction of the contract, independent of any emulator
  output), and separately the hand-derived words of the few commands the overlay transforms (labelled
  `derived`, never `literal`); (c) **hand-derived pixels**: the cleared and filled target as a literal
  RGBA16 array with the fill arithmetic written out (two 16-bit pixels per 32-bit fill colour, the
  exclusive-to-inclusive bound conversion of the rectangle command, scissor, the row and column ranges)
  for at least three anchor rows, plus the exact DP interrupt count (one per SyncFull) and the
  syncpoint observations. An independent checker script (Python standard library only, no code shared
  with the core, the pattern of `fixtures/qtrace/qtrace_oracle.py`) reproduces every anchor row and the
  literal file in its selftest, run as a repo test before any guest or observer exists.
- **VID-10 (triangle).** An authored independent model (decision 5) with its selftest and a written
  tolerance derivation, committed before the guest. If the model cannot be made independent (decision 5
  states what independent means) the case is committed as a regression pin only.
- **Exactness.** Command words, pixels, packet counts, interrupt counts and register values compare by
  exact equality. The only tolerance in the phase is the VID-10 coefficient and coverage tolerance of
  decision 5, derived and written before the run and never widened after it.
- Reversibility: reversible (file sets committed before the run).

### 2. VID-08: DPC pending START, incremental END after drain, busy status

- **Behaviour (net change on the family).** Today an END write after drain is refused, START while busy
  works only by retry, and BUSY drops when the words drain. On the `si-v3` family only, behind one new
  capability predicate for the exact 14/22/27 tuple (one predicate per policy, the Phase 13 rule): a
  START write while the RDP is busy latches as pending and takes effect when the current buffer drains;
  an END write after drain extends the buffer from the current address (the running END latch,
  `rdp.dpc_active_end`); and BUSY and PIPE_BUSY stay set after the words drain until the fetched
  SyncFull completes (`rdp.dpc_pipe_open`). Earlier ids keep every refusal and every digest byte for
  byte (digest sweep: 0 differences on shared lines).
- **State.** The two members `dpc_active_end` and `dpc_pipe_open` already exist in state 27 (plan 13-10:
  hashed, exported, imported and reset, with six mutants), and `dpc_start_valid` and `dpc_end_valid`
  already exist. This phase makes them take non-zero values through real behaviour. A behaviour that
  needs a member beyond these stops the plan: it would be another state version and so new ids and an
  ABI edit (decision 9), which is a blocker and not a plan.
- **Survives export and import.** At core level through the public `t64_machine_state_export` and
  `t64_machine_state_import`, at cut ticks the test selects by observing the whole run and asserting
  its precondition (a pending START latched, a drained-but-open pipe, a running END latch non-zero);
  a cut that does not hold its class fails the test, so it cannot pass without in-flight DPC state. A
  doctored blob (one DPC field) is refused or digests differently. The runner import stays state 25
  only (the Phase 14 open item O-6, unchanged); the limit stays written in `docs/spec/state-container.md`.
- **Seals.** The sealed bodies of `core/t64_rdp.c` (and any digest walker) change only in one isolated,
  reviewed seal-refresh commit per behaviour plan, after the code commit, as the Phase 14 AUD-05 commits
  did; the carry-in pins of CARRY-01 already exist so no sealed RDP body is edited without its kill
  tests. Mutants are appended to `scripts/p10-mutants.py` (at least: the pending START is dropped, the
  END after drain is ignored, BUSY clears at drain without waiting for SyncFull) and each must be killed
  by the new tests; mutants run only in a throwaway worktree at a permitted host load (decision 12).
- **Labels.** The family spec section (a new section in `docs/spec/rdp.md`, no edit of the earlier
  rule text) labels each rule cited or software policy and states it is unqualified against hardware.
  The "RDP goes idle when drained" divergence of the fan-out lens (G13) is the behaviour this plan
  retires on the family.
- Reversibility: reversible while the ids are provisional; costly after the Phase 15 close.

### 3. VID-09: the authored guest, detached images, NoOp and the passthrough stream

- **Guest scope (the qtrace and qmix pattern).** An authored assembler guest, a build script that is a
  copy of `scripts/build-qmix-fixture.sh` (not an edit of it) with the pinned Binutils, the same pinned
  IPL3 asset and packer, the kernel and `rdpq` text and data segments from the ignored
  `build/fixtures/ucode` directory embedded with the include directive, and build-only manifest rows
  appended after the existing entries (the 39 pinned oracle rows and the 13 pinned files stay
  unchanged; `harness.rdp-oracle-authority` runs after every manifest edit). The ROMs are never
  committed or uploaded: each embeds the Unlicense microcode and the IPL3 asset.
- **The queue kernel loads the `rdpq` overlay**, not the guest: the guest copies the kernel text and
  data to RDRAM and DMAs them in as in Phases 13 and 14, writes the kernel state image with the RDP
  buffer fields (the authored 64 KiB buffers the tracer reserved and never read), an overlay table
  entry for `rdpq` and the overlay's saved-state header fields it needs (the RDRAM state address and
  syncpoint address the microcode reads; patched into the RDRAM overlay data header as the Phase 14
  guest patched the mixer's), then sends `rdpq` commands in the queue. The queue kernel's own
  `RdpSetBuffer`/`RdpAppendBuffer` path writes DPC START and END; the guest never writes the DPC
  registers except for the initial values the kernel contract requires.
- **Authored only.** No libdragon CPU-side file (`rdpq.c`, `rspq.c`, `rdpq_*.c`) is fetched or cited,
  and the CPU-side `rdpq` initial state (the `rdpq_init` contract, the `rdpq_state_t` layout the
  overlay comments say to keep in sync) is restated from what the microcode itself reads, DMAs and
  writes, as a **protocol contract read locally from the 14 corpus files** and written as the authored
  driver's setup contract in the cases document (the pattern of `docs/spec/rsp-queue-tracer.md`). Where
  the corpus files do not fix a CPU-side layout the guest chooses an authored layout, labelled authored,
  and the checker states that the run proves only what the microcode does with it.
- **Named command set (VID-09), in order of the plans' tasks.** (1) The detached images: SetColorImage
  and SetZImage with the detach address `0x00800000` (colour image format I, 8-bit, as the overlay's
  init contract sets it); (2) RDP NoOp (the passthrough NoOp command, which the overlay pads buffers
  with); (3) passthrough commands equal to authored literals (SetScissor-class, SetFillColor, sync
  commands: the exact set is named in the cases document and is every command whose overlay handler is
  the pure passthrough, plus one passthrough triangle word set forwarded unchanged as a literal-stream
  check only, with no render claim); (4) a fill-mode clear and fill of an RGBA16 target (SetOtherModes
  to fill, SetColorImage, SetFillColor, SetScissor, one full-target FillRectangle and one smaller
  rectangle with different colour) to the hand-derived pixels; (5) SyncFull twice (before and after the
  inner rectangle), each raising exactly one DP interrupt, with the MI DP pending observation at each.
- **Detached image rule (software policy).** On the family, SetZImage `0x00800000` is already accepted
  (state 27 widening, plan 13-10). Phase 15 adds the matching acceptance of the detached colour image
  (format I, 8-bit, `0x00800000`) as a stored descriptor that writes no memory; a draw while a detached
  image is current stays refused as today. Both importer range rules widen for state 27 only (a rule
  widening, not a member). RDP NoOp is accepted as a no-effect word on the family only. Earlier ids keep
  every refusal. Both are labelled software policy because `docs/spec/rdp.md` is silent on them.
- **What is out.** Standard-mode (one and two cycle) rectangles, blits, copy-mode alpha compare and
  textured rectangles stay refused (VID-11 backlog); no claim is made about them.
- **Compare points** (all required): the RDRAM RDP buffer words (the stream the microcode produced,
  read directly from the machine, not through the rasteriser), the target pixels in RDRAM, the DP
  interrupt count and MI DP pending at each SyncFull, the SP signal and syncpoint observations, the
  refusal count (0), and the final DPC register values (START, END, CURRENT, STATUS) as hand-derived
  rows. Tick counts and the machine digest are regression pins.
- **Observer and judge.** A new observer test (the pattern of `core/tests/test_qmix_observer.c`) runs
  the ROM and writes one record under the build tree: refusal count and kinds, per-descriptor SP DMA log
  (with the PC state at issue), observed JR sites and targets, DMA RDRAM spans, the RDP buffer bytes,
  the target pixels, the DP interrupt observations and the DPC register samples, the completion tick
  and the digest. A separate judge script (the pattern of `fixtures/qmix/qmix_judge.py`) imports the
  unchanged checker and expected files; numbers recorded from the run print under lines beginning
  `regression pin` and cannot turn a contract check into a pass.
- **Controls.** (a) a wrong-literal ROM (one fill colour changed by a single assembler symbol) makes the
  judge report FAIL for the accepted-ROM checker; (b) a doctored record (one RDP buffer word, one pixel,
  one interrupt count) is flagged by its row; (c) the same ROM on the earlier id si-v2 is RED for the
  VID-08 and VID-09 rows and the first failing row is named in advance in the cases document.
- Reversibility: reversible.

### 4. Refusals: what is resolved, what is cut

The ledger is `docs/spec/rsp-corpus-refusals.tsv`. The rule of `scripts/ucode-scan.py --ledger` holds:
open plus cut rows of real mnemonics equal the probe refusals, a closed row has no probe refusal, and
REGISTER and RESEARCH rows are checked for shape only. A row therefore changes status in the same
commit as the behaviour that retires it.

- **Resolved by VID-08 (4 REGISTER rows, all required):** the kernel DPC END write at the two sites
  (`RdpSetBuffer`, `RdpAppendBuffer`), the DPC START write while busy, and the `rdpq` triangle path DPC
  END write. All four move open to closed with plan 15-01's behaviour. The `rdpq` row is retired by the
  same behaviour; it is exercised by the triangle run (decision 5) and, if VID-10 is cut, it stays
  closed on the unit tests of VID-08 alone with a note that the triangle path is not run.
- **Resolved by VID-09 (observations):** the open `rdpq` row "IMEM descriptor destination of every
  later DMA" (RSP-08, phase 15) closes with the observed IMEM destination log of the `rdpq` run, each
  destination checked against the `ACTIVE_IMEM_WRITE` exclusion (a beat covering the instruction at the
  PC keeps the refusal; if the overlay load ever covers the PC the exclusion text says it wedges by
  design: that is a finding and a fix plan, never a silent narrowing). The two kernel n/a rows "JR
  targets" (RSP-06) and "DMA RDRAM spans" (RSP-07), left open for the Phase 15 tracer, close with
  observed rows from the `rdpq` run (targets inside the loaded text, spans inside RDRAM, 8-aligned).
  Observed rows are appended as plan 14-03 did; every new observation line begins with `observed`.
- **The 28 `rdpq` triangle-assembly refusals (VID-10).** 19 rows are P15-B (VMOV and the VRCP family
  destination bits above 7: sites 0xb08 to 0xbac and 0xe10 to 0xe38), 8 rows are P15-A (VSAR raw
  elements 8 and 9: 0xb40, 0xb48, 0xc6c, 0xc74, 0xd54, 0xd5c, 0xd74, 0xd7c; the slot also names 10) and 1
  row is P15-C (LDV element 4 at 0xb4c). They sit in one routine (`RDPQ_Triangle_Send_Async` and its
  two helper labels), so they are **resolved together or cut together; no partial resolution**: a
  partially accepted routine would still wedge the triangle command and would only move the probe's
  refusal count. If resolved, all 28 move open to closed in the commits of the plans that land them
  (three slots ordered P15-C, P15-B, P15-A, in plans 15-06 and 15-07). If cut (decision 5), all 28 move
  open to cut in one commit with the consequence already written in each row (the triangle command
  refuses; passthrough triangles are unaffected) and the close record names the cut.
- **The research rows (VID-10).** The two RESEARCH rows (the VSAR raw-element mapping of elements 0 to 2
  and 8 to 10; the VMOV accumulator behaviour) are settled **before code** in the first task of plan
  15-06 and plan 15-07: a cited public text (the n64brew vector-unit page at an oldid, hash recorded;
  `docs/spec/rsp-instructions.md`) or hand arithmetic from the accumulator definition; the vendor RSP
  guide PDF is never fetched (the Phase 14 adjudication Q1 stands). If the cited text is silent the
  choice is a labelled **software policy**, decided in a cases document before the test, and is then
  checked only by the composite independent comparison of decision 5 (a wrong accumulator slice
  shows up as a coefficient outside tolerance). Earlier ids keep their behaviour: accepting raw 8, 9
  and 10 on the family is gated and must not zero accumulator slices for any earlier id.
- **The VER-08 limit RESEARCH row** ("silent semantic gaps in accepted opcodes are invisible to this
  static scan", owner VER-08, phase 15) closes with the VER-08 text of decision 6, which states that
  only the tracers, the controls and the independent comparisons catch accepted opcodes with wrong
  semantics.
- **The 11 mixer cut rows and the LTV row do not change.** VADPCM stays cut (AUD-06); VSAR support
  arriving with VID-10 does not restore it, and the ledger text already says so.
- **Refusals that only appear when `rdpq` runs.** The observer counts every refusal. A refusal count
  above zero or a stalled run is a blocker. Triage as in Phase 14: (1) an expectation or guest authoring
  error (fix in the guest or a recorded correction, no plan); (2) an accepted opcode with wrong
  semantics (compare `docs/spec/rsp-instructions.md`; fix gated on the family capability); (3) a new
  refusal (a new ledger row with an owner requirement, behaviour gated on the family). A fix is a
  numbered fix plan.
- **Cut order (verbatim from the ROADMAP and REQUIREMENTS).** A blocker that survives two fix plans, or
  the milestone reaching 40 plans, cuts and records: VID-10 textured or shaded cases first, then VID-10
  as a whole; at the cap the Phase 14 mixer variants come after these (they already passed and were not
  cut). VID-08, VID-09, VER-08, GATE-05 and CARRY-02 have no written cut: a blocker in them that
  survives two fix plans stops the run and the question is batched (AUTONOMY: never force past a must
  requirement).
- Reversibility: reversible for the rows (later new-profile work can add the encodings).

### 5. VID-10: one RSP-assembled triangle, the reference and the cut

- **Scope of the minimum.** One flat (no shade, no texture, no Z) filled triangle assembled by the
  overlay's triangle command and its data command, rendered by the core's existing triangle path as
  the edge-only packet, in one-cycle mode with a primitive colour (the rasteriser refuses the fill
  cycle for triangles and refuses the four Z-bearing variants; both are recorded as the reason the
  minimum has no Z and no fill-cycle triangle). The requirement says "one triangle"; this is the
  whole requirement. The planner checks `docs/spec/rdp.md` for which triangle opcodes the family's
  RDP state renders before writing the guest (the edge-only and shade opcodes on the v3 raster, the
  texture opcodes on the v4 raster) and records the finding.
- **Shaded and textured cases.** The shaded triangle is a stretch inside plan 15-09 only if the flat
  case has passed and the plan's four tasks have room; the textured triangle is **not attempted** (it
  needs TMEM loads and the v4 raster, and the requirement does not ask for it). This is a scoping
  decision, not a blocker cut; the cut order above still applies to whatever was attempted. The claim
  names only what passed.
- **What "independent reference" means and how it is obtained.** All of: (a) an authored Python model
  (standard library only, no code shared with the core, no file of any emulator or renderer) that
  computes the triangle edge and slope coefficients and the covered pixel set from the vertex inputs in
  exact rational arithmetic, from the RDP triangle command layout as cited (the SGI RDP command summary
  and the patent figures already cited in `docs/spec/rdp.md`, and the n64brew RDP page at an oldid read
  once, hash recorded) and never from `core/t64_rdp.c`; (b) a selftest against at least three
  hand-derived rows (a unit-square-aligned triangle whose coefficients are exact in the field format);
  (c) a **tolerance derived by written error analysis** (the reciprocal in the microcode has 16-bit
  precision, the coefficient fields are fixed point: the tolerance is stated per field in units of that
  field's least significant bit, with the bound's derivation) committed before the guest; (d) two
  compare layers: the emitted triangle command words against the model's coefficients within the stated
  tolerance, and the rendered pixels against the model's covered set, where pixels whose centre lies
  within a stated guard band of an edge are excluded (the core's 16-sample coverage rule is its own
  policy, so only the interior and the clearly-exterior pixels are compared) and every other pixel
  must equal. If (a) to (c) are in place before the first run the reference is "obtained" and the
  record claims agreement with an independent reference within the stated tolerance; the claim stays
  "authored independent model, partly independent (same layout source family as the core's spec)",
  never hardware truth. Otherwise the result is a **regression pin** and "claimed as nothing more".
- **Never as a reference:** any other emulator, renderer or oracle (D5 is not granted: no Angrylion,
  parallel-rdp or ares), the libdragon CPU-side reference triangle routine (a CPU-side C file, never
  fetched), an emulator-recorded framebuffer, a digest, or a shared helper. Nothing is cloned, run or
  fetched for this purpose.
- **Tolerance is never widened after a run.** A first-run mismatch is first treated as a possible model
  or tolerance error and re-derived from the cited layout and the error analysis; a change is a recorded
  correction committed before the edit, with the reason from the derivation and not from the observed
  error. A mismatch that survives re-derivation is a defect of an accepted opcode (triage rule 2) and
  gets a numbered fix plan.
- **Cut (written now, applied only by the cut order).** If the research rows of decision 4 cannot be
  settled even as a labelled policy, or a blocker survives two fix plans, plans 15-06 to 15-09 are
  cut as a whole: the 28 rows move to cut, the plan files are removed (history keeps them), the
  close record names the cut and its consequence (the triangle command refuses, passthrough triangles
  are unaffected, VID-10 is not satisfied and is listed in the milestone audit as cut in writing), and
  the freed numbers stay free for fix plans. The 40-plan cap cuts this block first.
- Reversibility: reversible (the block is trailing and nothing but the close depends on it).

### 6. VER-08: claim wording, labels and limits

- **Exact wording** in every evidence record, spec section, limit line and claim block of this phase,
  character for character: **unmodified libdragon RSP microcode at a pinned commit, driven by an authored
  guest**. The close claims no libdragon software, no game, no accuracy and no hardware compatibility,
  and never says "libdragon runs" or "libdragon software".
- **Where.** One milestone claims file `docs/claims/v13.md` (name at the planner's discretion) holding
  claim blocks that pass `scripts/check-claims.sh` (tier `unit-tested` or `regression-pinned` as the
  counted names justify; the reserved words "accurate", "compatible" and "supports" never appear in a
  block or on a prose line starting with the project name), plus one limits section. A cheap
  consistency check (inside an existing script or a new check whose registration updates the inventory
  and preflight counts in the same commit) verifies that every Phase 13 to 15 evidence and spec record
  that records a run carries the exact wording, and that none contains a forbidden phrase.
- **Labels used throughout:** cited rule, derived (hand arithmetic or an independent model), authored
  literal, software policy, regression pin. Every tick, count and digest recorded on the provisional
  ids is a regression pin; after the close they become pins of registered ids (decision 9) and are
  still not independent evidence.
- **Limits stated with the claim (the three of VER-08 and every carried one):**
  the active-PC IMEM overwrite is excluded (`ACTIVE_IMEM_WRITE`; none of the three pinned microcodes
  needs it, and the observed IMEM destination logs of Phases 13 to 15 show it was never reached);
  SP DMA arbitration (`sp-dma-beat-priority-v1`) is software policy unqualified against hardware; SP
  DMA register read-back values are not modelled; the 8 KiB AI address carry is not modelled; VADPCM
  and stereo-flag waveforms refuse or are excluded; the AUD-05 idle start is an interpretation of
  secondary text; A3's silent ninth channel proves the large mixer core runs and not VMACF alignment;
  the runner raw-capture bundle is not used for the mixer or `rdpq`; runner state import is state 25
  only; and the Phase 15 limits: the DPC pending, incremental END and busy rules are software policy
  where the cited text is silent; the detached image and NoOp acceptance is software policy; the
  triangle claim is the flat case only (no Z, no texture, shaded only if it passed), with the stated
  tolerance, or a regression pin; the VSAR and VMOV semantics are cited or labelled policy; standard
  mode rectangles, blits and copy alpha compare are refused; the core's VRCP formula is not qualified
  against hardware.
- **No libdragon byte or text in a tracked file.** `sh scripts/build-ucode.sh --check-tracked` after
  each plan; the corpus stays in the ignored build directory.
- Reversibility: reversible (text and a check).

### 7. CARRY-02: the stale text, the three COST values, HR-01, HR-02, the security records

Each item is first **re-verified against the current tree** (Phase 13 and 14 may already have closed
part of it: for example the facade header already says the amendment to 1.1); a verified-already-closed
item is closed by naming the check or line, never by an unneeded edit. `core/include` is not edited for
any item (decision 9): a stale line found there is recorded as accepted and left.

- **Stale audit text** (the four rows of the v1.2 audit: the freeze-candidate wording of the
  in-tree facade header, the "next push" sentence of `docs/abi/FREEZE-CANDIDATE.md`, the minor-and-patch-only
  list of the control sentence in `docs/spec/api.md` section 2.3, and the count of host pump names in the
  Phase 12 review text): fixed in `docs/` and in `host/` or `scripts/` only; the guard
  `scripts/check-stale-freeze-text.sh` is extended only where a deny phrase is not history.
- **The three missing COST values:** `runner.cpu-diagnostic`, `unit.core.state.import-v26-hostile` and
  `runner.state-export` get a COST equal to their measured native seconds, rounded up, and their lane
  declared, as the G4 rule says. Timeouts are never changed (never widen). The inventory and preflight
  counts are unchanged because no name is added; the plan checks that with `ctest -N -R`.
- **HR-01** (the pump header comment names two terminal stops, the code latches `HALT` as well): the
  comment in `host/pump/t64h_pump.h` is corrected to the code. **HR-02** (the title comparator does not
  require both known scripts): a one-line set check in `scripts/check-host-title.py` with a seeded
  control (a run set that lost the long script fails). Before editing either file the plan runs the
  closed Phase 10 to 12 qualifier tests that name the file; if an edit would move a bound hash of a
  closed qualifier, the item is closed by a recorded written disposition and not by editing the
  qualifier (the closed qualifier's inputs are never rebound).
- **The missing Phase 11 and 12 security records:** `11-SECURITY.md` and `12-SECURITY.md`, filed with
  the archived phase records under `.planning/milestones/v1.2-phases/` (decided in the ROADMAP: filed
  with the records Phase 13 archived). They are produced by a retroactive threat-mitigation check of
  each phase's plan threat models against the shipped code (the secure-phase route), each ending in a
  verdict of secured, open threats or escalate. Open threats are listed, never waived; an escalation
  that needs an owner stop is batched. The draft Phase 11 and 12 VALIDATION files stay out of scope.
  No gate test or script reads these files (GATE-03 lint), so the archive path is not a reader.
- **G3 count.** These are the CARRY-02 rows already counted at v1.3 scoping; no new carry-in enters.
- Reversibility: reversible.

### 8. GATE-05: the cold gate-macos measurement of at most 750 s

- **What is measured.** The `gate-macos` job of `ci.yml` on a **cold** run of the final head: the
  pinned Binutils cache entry for macOS is absent, so the job builds it. The value is the job duration
  from the Actions API (`startedAt` to `completedAt`), as F-136, F-139 and F-142 recorded it, with the
  `Gate` step and the per-step times beside it; the limit is **750 s**. A cold run shows the log line
  "Cache not found for input keys: binutils-macOS-ARM64-..." and a later cache save; a run without it
  is warm and does not count.
- **How (orchestrator-only, as in Phases 11 and 12).** After the last code commit is pushed and its
  push run (warm) is green on both jobs, the orchestrator deletes the macOS Binutils cache entry with
  `gh cache delete` and dispatches `ci.yml` on main at that head (`workflow_dispatch`), then reads both
  runs with `gh run view --json jobs` and `gh run view --log --job`. The `timeout-minutes: 15` of the
  jobs and the 750 s limit are never widened.
- **Final head.** The head is the last commit that changes any code, test, fixture, script, CMake or CI
  file. Later commits may carry only planning, review and close-record files and the documents they
  cite; the close record proves it with `git diff --stat <final head> HEAD` listing no code, test,
  fixture, script, CMake or CI file (the Phase 14 close did the same). A code change after the cold run
  (a review fix) makes a new final head and a new cold run.
- **Before-timings and after-timings.** Before: F-142 (cold 606 s, 354 names, Phase 12), F-145 (Gate step
  297 s warm at 397 names), and the hosted job times of the Phase 14 head (run 46836192306, 418 names:
  gate-macos job 515 s warm, gate-linux job 407 s, read from the API during this discussion; the
  planner re-reads the per-step times). After: the
  per-step API times and the `ctest` totals of the pushed final head, both jobs, warm and cold,
  appended to `docs/ci-reviews/LOG.md` with the owning `scripts/ci-review.sh --append` Runs row and a
  finding row (the CI/CD efficiency rule of AUTONOMY section 2). Hosted macOS and Linux evidence come
  only from the job logs of the exact head; a native pass does not replace the hosted pair.
- **The budget is tight and must be managed from the first plan.** The warm gate-macos job of the Phase
  14 head took 515 s; F-136 put the cold Binutils cost at about 190 s, so the projection at 418 names is
  about 705 s against 750 s (margin about 45 s), and the hosted macOS spread on identical code has
  been up to about 125 s. Therefore: (a) every new ctest name declares COST and TIMEOUT (audited
  against hosted macOS at 2.5x to 3.5x native for state tests) and enters the inventory and preflight
  counts in the same commit; (b) every plan SUMMARY lists the hosted-seconds it adds; (c) the plans do
  not add observer runs that repeat an existing ROM run; (d) at the first hosted push after plan 15-04
  and at each later push the projection (latest warm gate-macos job plus 190 s) is recorded, and if it
  exceeds 720 s a trim is planned before the final head: move or shorten work without removing a
  control (start the slowest names first by CTest cost, drop a duplicated run, cache an already-audited
  input, run independent steps concurrently), never widen a limit and never skip a control. A trim is
  a numbered plan and uses a reserved fix slot (decision 10).
- **Over 750 s.** A cold run above 750 s is recorded as it is. Read the step timings to see whether one
  step took far longer than its earlier time (a runner anomaly); rerun once on the same head (a second
  cold dispatch). The requirement is met only by a cold run of the final head at or below 750 s; both
  runs stay in the record. A second run above 750 s gets a numbered trim plan and a new head. This is
  the AUTONOMY row: red or over, one rerun, then a numbered fix plan.
- **Order.** CARRY-02 and the claims (decisions 6 and 7), the provisional-id closure and the pin
  re-recording (decision 9) all land before the final head; the cold run is the last code-bearing
  measurement; the close record reads it.
- Reversibility: reversible (a measurement).

### 9. ABI, profiles, state, provisional ids and pins

- **`core/include` is closed.** No header edit, comment included. The only header change of the
  milestone was the additive ABI 1.1 amendment of plan 13-09. Phase 15 behaviour is internal behind
  capability predicates on the exact 14/22/27 tuple. A header text change after 1.1 would be ABI 1.2.
- **No new profile id.** VID-08, VID-09 and VID-10 use the four registered `si-v3` ids; the ROMs use
  the `-s32k` id like the tracer and the mixer. **Unavoidable-id case (only if a blocker proves it):**
  a new id raises the ABI minor (`docs/spec/api.md` section 13) and so needs a header edit that the
  milestone forbids; it stops the run and the reason is recorded. If an owner later allows it, the ids
  join `docs/abi/provisional-profiles.txt` with the written exception, the digest sweep shows earlier
  ids unchanged, and every pin recorded on them is re-recorded.
- **No state change.** State 27, container 3 and the 27 member rows stay as Phase 13 left them (the
  member re-check table of `docs/spec/state-container.md` already assigns every Phase 15 behaviour to
  an existing member or to the two members of plan 13-10). Rule widenings (the detached colour image,
  if the importer needs it) change no member and no digest.
- **Pins move and are re-recorded together.** A behaviour change on the family may move the machine
  digest of workloads that never touch it, through profile text such as a new policy string. That is
  allowed while the ids are provisional. In the landing commit of each behaviour plan the affected pins
  are re-recorded under lines beginning `regression pin`, with the reason: the tracer pins in
  `docs/spec/rsp-queue-tracer.md` and `repo.qtrace-check`, the base and variants mixer pins in
  `docs/spec/audio-mixer-run.md`, the VER-07 cut ticks of `docs/spec/state-microcode-cases.md`, and the
  PERF-01 pin table of `scripts/perf-baseline.py` **together with** the document lines it cites (the
  Phase 14 verification advisory: a stale line citation leaves values matching and citations wrong).
  The expected files, the model, the oracle and the pass criteria do not change. A completion tick that
  moves, not only a digest, is a finding: it means the new behaviour is on that workload's path and the
  plan states why. `scripts/digest-sweep.py --base <sweep base> --head WORKTREE` (the four ids as
  extra head ids) must show 0 differences on shared lines for every earlier id at every plan's end.
- **At the close the ids are no longer provisional.** Plan 15-11 (after every behaviour plan and every
  pin re-recording) empties `docs/abi/provisional-profiles.txt` (zero rows is what
  `scripts/check-provisional-profiles.py` requires at the Phase 15 close), makes the check enforce zero
  rows, rewrites the `docs/spec/api.md` section 13 written exception as history, and records the
  digest sweep. Delisting moves no digest (the file is documentation read by the check and the sweep).
  From then on a registered id keeps its digests: a later behaviour change means new ids (G1). This is
  a planning identifier change only: no tag, no release, no version selection (D6 open).
- **Appended manifest rows only.** The 39 pinned oracle rows and the 13 pinned files are never edited;
  `harness.rdp-oracle-authority` runs after every manifest edit; no rebind approval exists for v1.3.
- **No new milestone qualifier.** The ROADMAP allows at most one; none is required by a Phase 15
  requirement. The close record reads hosted job logs as Phases 13 and 14 did. (If a plan nevertheless
  writes one, `docs/evidence/phase13-bases.txt` joins its excluded files, as the Phase 13 deferred item
  says.)
- Reversibility: costly after the close (a registered id keeps its digests); reversible before.

### 10. Plan budget, order and expectations-first rules

At most **14 plans** for the phase (Phase 13 used 17 and Phase 14 used 8, so the milestone total is at
most 39 of the 40-plan cap, leaving one slot), each at most 4 tasks and about 45 minutes, no decimal
plans, linear execution (`parallelization` false: executors share one build tree and git index). Every
plan cites `scripts/preflight.sh` and `scripts/lint-plans.py` (GATE-06); each SUMMARY lists its
requirement ids and the hosted seconds it adds. **The lint caps 12 initial plans** (not marked
`gap_closure`) and 15 total, and a G5 exception can excuse only never-cut requirement ids (RSP, UCODE,
API), none of which is in this phase; therefore the planning pass writes **12 plans** (15-01 to 15-12)
and the two remaining numbers (15-13 and 15-14) are reserved for fix plans, written only when a defect
needs them and marked `gap_closure: true` (open item O-5). If VID-10 is cut, its four plan files are
removed and the freed numbers stay free for fix plans. Proposed list in dependency order (names and file
names are the planner's discretion):

| Plan | Requirement | Content (tasks) |
|------|-------------|------------------|
| 15-01 | VID-08 | (1) read the DPC source at an oldid, write the DPC cases document with hand-derived rows, commit and append the base; (2) failing tests (the rows, the export and import cut classes), registered with COST and TIMEOUT, RED on the family and unchanged on the legacy ids; (3) capability predicate and the DPC behaviour, one predicate per policy, the four ledger rows closed; (4) isolated seal refresh, digest sweep, three mutants, the family section of `rdp.md`, pins re-recorded, preflight |
| 15-02 | VID-09 | detached images and RDP NoOp on the family: (1) cases document (rows labelled software policy where the sources are silent), commit; (2) RED tests, registered; (3) behaviour behind its predicate with the importer rule widening; (4) seal refresh, digest sweep, two mutants, pins re-recorded, preflight |
| 15-03 | VID-09 | (1) the protocol contract, the authored literals, the hand-derived pixels, the independent checker with selftest as a repo test, expected files, commit (no guest, no emulator); (2) the authored guest and layout include; (3) builder copy, appended manifest rows (accepted ROM, wrong-literal control), identity qualify; (4) cheap guards (oracle authority, manifest, claims, PII, `--check-tracked`), no run |
| 15-04 | VID-09 | (1) observer test and judge, first run RED on the earlier id and the run on the family; (2) triage of refusals and mismatches under decision 4; (3) controls and regression pins under labelled lines; (4) ledger rows (rdpq IMEM destinations, kernel JR targets and DMA spans), the run record document with the claim wording and limits, ctest registration |
| 15-05 | review | independent review of 15-01 to 15-04 in a scratch clone with history: ancestry of every expectations commit, seals, digest sweep, ledger rows, pins labelled, wording, PII; records the first hosted push and the budget projection of decision 8 |
| 15-06 | VID-10 | P15-C and P15-B: (1) settle the research rows for LDV element 4 and the VMOV and VRCP destination bits from the cited text, cases document with hand-derived rows, commit; (2) RED tests, registered; (3) behaviour on the family, ledger rows closed (20); (4) seal refresh, sweep, mutants, pins, preflight. Cuttable block starts here |
| 15-07 | VID-10 | P15-A: (1) settle the VSAR raw-element mapping and the VMOV accumulator row as cited or labelled policy, cases document, commit; (2) RED tests; (3) behaviour on the family, the eight VSAR rows closed, all 28 closed; (4) seal refresh, sweep, mutants, pins, preflight |
| 15-08 | VID-10 | (1) the independent triangle model, tolerance derivation, hand rows, selftest, expected files, commit (no guest); (2) the authored guest sending the flat triangle; (3) builder copy, manifest rows (accepted, wrong-vertex control), qualify; (4) cheap guards, no run |
| 15-09 | VID-10 | (1) observer and judge, first run; (2) triage; (3) controls and pins (regression pin if the reference was not obtained); optional shaded case if the flat case passed; (4) ledger, run record, claim wording, registration. Cuttable block ends here |
| 15-10 | CARRY-02, VER-08 | the carry-ins of decision 7 and the claims file, limits section and wording check of decision 6 (four tasks: stale text and COST values; HR-01 and HR-02 with the qualifier pre-check; the two security records; claims and wording check) |
| 15-11 | CORE-07 close, GATE-05 | pin re-record sweep, empty the provisional list, enforce zero rows, api.md section 13, final digest sweep, the budget projection and any trim, `git diff --stat` proof of the final code head; ends with the last code commit |
| 15-12 | review, close | independent review of 15-06 to 15-11 in a scratch clone (full local gate where load permits), reads the hosted push run and the cold dispatch run of the final head from the job logs, appends the LOG rows, writes `15-CLOSE.md` (CLOSED ids only where both job logs show the named lines, the cut records, the REQUIREMENTS and ROADMAP ticks for the orchestrator) |
| 15-13, 15-14 | fix | reserved for numbered defect-fix or trim plans; written only when needed, `gap_closure: true`; the first task commits the recorded diagnosis or correction before any code change (the 13-17 shape); the second fix plan for the same blocker triggers the cut rule of decision 4 |

- **Orchestrator step between 15-11 and 15-12:** push the final head, wait for the hosted push run,
  delete the macOS Binutils cache entry and dispatch the cold run (decision 8). Plan 15-12 starts from
  those results; a review finding that needs a code change takes a fix plan and a new pair of runs.
- **Expectations first (every plan).** As decision 1; a plan whose task 1 commits expectations has no
  task that runs the code before that commit. The model, the checker, the cases documents and the
  literal files contain no number copied from a run.
- Independence: review plans run in a scratch clone (`git clone --no-hardlinks`, history kept,
  read-only inputs copied in as plan 13-16 did), never run `ninja -t clean` or a fixture rebuild in the
  shared tree, and write only their own record. Reviewers are not the agent that executed the plans.
- Every new ctest name gets COST and TIMEOUT audited against hosted macOS and enters the inventory and
  preflight regex counts in the same commit; regex counts are verified with `ctest -N -R` before a plan
  verify command is accepted (inventory now 418).
- Reversibility: reversible.

### 11. Milestone lifecycle that follows Phase 15 (after the phase transition)

The autonomous run continues, without owner prompts, with: the **milestone audit** (`/gsd-audit-milestone`;
status `tech_debt` is accepted and listed in the audit and the retrospective), then **complete**
(`/gsd-complete-milestone`: archive the v1.3 roadmap and requirements, refresh the Rolling Roadmap and
move NEAR to v1.4, update RETROSPECTIVE and the owner-memory file, keep main green, triage open pull
requests), then **cleanup** (`/gsd-cleanup`: archive the Phase 13 to 15 directories to
`.planning/milestones/v1.3-phases/`; it must not move the v1.2 archive or any directory a live script
reads by path; no gate test reads under `.planning/phases`, GATE-03). **No tag and no release**
(`git.create_tag` is false; D6 open); the milestone id is a planning identifier. The tick list for the
orchestrator comes from the close record: REQUIREMENTS (VID-08, VID-09, VID-10 or its cut, VER-08,
GATE-05, CARRY-02), the ROADMAP Phase 15 and Progress rows, and the STATE focus lines.

### 12. Host and gate rules

- Check host load before native, wall-capped runs (the full gate, mutant drivers, observers under a
  time cap, PERF-style measurements, scratch-clone reviews). Above a load average of **8**, wait up to
  **30 minutes** for it to fall; at most two qualification attempts, then record and stop
  qualification only. **Never widen a limit** (timeouts, thresholds, the load threshold, the cold gate
  budget, `timeout-minutes`); never skip a control to save time.
- Wrap every long native run (full gate, mutant sweeps, scratch-clone gate, fixture builds that take
  minutes) in `caffeinate -s -i`, because the machine sleeps and a sleeping host breaks wall caps and
  hosted-run polling.
- **Hosted x86_64 results are authoritative for Linux:** the local Linux compile stage can fail in an
  aarch64 container on a file this phase did not touch (F-143, accepted); hosted `gate-linux` is the
  Linux evidence and hosted `gate-macos` the macOS evidence. Docker absent or silent for 15 s records
  SKIP. A red hosted run: save the logs, one rerun of the same commit, a second failure gets a numbered
  fix plan. Replay the CI steps that run after the gate locally before any push that adds a
  retained-evidence producer. Cheap consistency checks run before any long run (preflight, `ctest -N -R`
  counts, the model and checker selftests, the lint selftests, `harness.rdp-oracle-authority`).
- The close record reads evidence from the job logs of the exact head; a native pass does not replace
  the hosted pair.

### 13. Owner stops (default: the software-only path)

Phase 15 touches none. Listed with their defaults so a plan does not drift into one:

| Stop | Phase 15 contact | Default |
|------|------------------|---------|
| Physical console measurement | DPC, detached image and triangle behaviour and the cold-gate numbers could be mistaken for hardware facts | software policy and host measurement only, labelled unqualified; no console timing, no hardware claim |
| Protected ROMs, IPL3, PIF, firmware, saves | the ROMs embed the existing rights-cleared compat IPL3 asset and Unlicense microcode | authored data only; ROMs build-only, never committed or uploaded; no commercial ROM, no test ROM |
| Paid services | none (the hosted runs and `gh cache delete` use the existing repository CI) | none |
| D2 (external diagnostic CI) | n64-systemtest is never fetched; a citation only | untouched |
| D4 (copy allowlist) | the Unlicense microcode is fetched and never committed; no copied code | untouched |
| D5 (RDP oracle) | VID-10 needs an independent reference | an authored model only; no Angrylion, parallel-rdp, ares or any other renderer or oracle is fetched, cloned or run; no rebind; absent a reference, a regression pin |
| D6 (release channel), D7 (name), D8 (private lane) | ids no longer provisional, claims text, milestone close | no tag, no release, no version selection, no branding, no private lane |
| PII, private paths | evidence, perf and review records, the LOG rows | `sh scripts/pii-scan.sh --tree` on every output; raw logs stay in the ignored build tree |

### Claude's Discretion

Plan boundaries inside the order above, test, script and document file names not fixed here, the exact
fill colours, rectangle coordinates and target size (subject to the hand-derivation rule), the
vertex values of the triangle (subject to the model and its tolerance), the cut ticks the VID-08
state test selects (subject to the precondition rule), and the exact passthrough command set (every
pure-passthrough handler, named in the cases document).

</decisions>

<code_context>
## Existing Code Insights

### Traps the planner must handle
- **Seals:** `scripts/check-rsp-no-hle.py` seals normalized function bodies; DPC edits in `core/t64_rdp.c`
  and the digest walker, and RSP decode edits in `core/t64_rsp.c`, each need an isolated, reviewed
  seal-refresh commit after the code commit. The identifier-word rule (no microcode, task, signature or
  similar names) covers `core/t64_rsp.c` and `core/t64_sp.c`; keep new predicate and policy names clear
  of those words.
- **Ledger rule:** `scripts/ucode-scan.py --ledger` requires open plus cut rows to equal the probe's
  refusals; a row changes status in the commit of the behaviour that retires it. The 11 mixer cut rows
  and the LTV row must not change. The 28 triangle rows move together (decision 4).
- **Manifest and oracle pins:** every appended manifest row is followed by
  `ctest -R '^harness\.rdp-oracle-authority$'`. The 13 pinned files and the first 43 manifest rows are
  never edited (the manifest now has 69 entries; new rows append after them).
- **Provisional pins move:** the qtrace, qmix, variants, VER-07 and PERF-01 pins (decision 9) can change
  when a policy string moves the profile hash; the PERF script cites document line numbers, so update
  both together.
- **Counts and times:** inventory 418; `preflight-regexes.txt` rows; COST and TIMEOUT per new name; the
  observer's hosted macOS time is 2.5x to 3.5x native; the budget of decision 8.
- **rdpq protocol facts to read locally, never reproduce:** the overlay table of command ids and sizes,
  the saved-state fields, the lookup address table, the fixup of the colour and Z images, the SyncFull
  handling that holds further command writing until the RDP reports not busy, the way the staging
  buffer is flushed to the RDRAM RDP buffer and `RdpSetBuffer`/`RdpAppendBuffer` are called (the exact
  DPC write sequence is what VID-08 must satisfy), and which commands are pure passthrough.
- **Run-state hazards from Phases 13 and 14:** the pinned kernel idles with BREAK and SIG_MORE; a flush
  is a double SP_STATUS write with at least 10 nops between; a lost second write is the single-flush
  behaviour; the overlay load stalls under `sp-dma-beat-priority-v1` only when a same-bank conflict
  occurs. The `rdpq` guest reuses the Phase 13 and 14 flush, syncpoint wait and overlay-load setup, not a
  new design. The asynchronous triangle send followed by DMEM stores is a DMEM bank-conflict case under
  the same policy.
- **No upstream byte or text** enters any tracked file: no data banner, comment, instruction word,
  author address or segment digest beyond what the Phase 13 rows hold. `sh scripts/build-ucode.sh
  --check-tracked` after each plan.
- **Rasteriser limits:** triangles render only in one-cycle mode, the Z-bearing triangle opcodes are
  refused, the fill cycle never draws triangles, and the standard-mode rectangle path is refused
  (`docs/spec/rdp.md`). These limits shape the minimum of decision 5.

### Integration points
- `core/t64_rdp.c`, `core/t64_rsp.c`, `core/t64_internal.h` (predicates), `core/t64_digest.c`,
  `core/t64_state.c` (importer rules), `docs/spec/profile-membership-sites.txt`,
  `scripts/list-membership-sites.py`, `scripts/check-rsp-no-hle.py`, `scripts/digest-sweep.py`,
  `scripts/p10-mutants.py`, `scripts/preflight.sh` and `preflight-regexes.txt`,
  `scripts/check-test-inventory.sh`, `scripts/ucode-scan.py`, `fixtures/manifest.json`,
  `fixtures/qtrace/*` and `fixtures/qmix/*` (patterns), `scripts/build-qmix-fixture.sh` (copy),
  `scripts/perf-baseline.py`, `scripts/check-provisional-profiles.py`, `scripts/check-claims.sh`,
  `docs/abi/provisional-profiles.txt`, `docs/spec/rdp.md`, `docs/spec/state-container.md`,
  `docs/spec/rsp-corpus-refusals.tsv`, `docs/spec/api.md`, `docs/evidence/phase13-bases.txt`,
  `docs/ci-reviews/LOG.md`, `.github/workflows/ci.yml` (read only: timeouts are never widened).

</code_context>

<specifics>
## Specific Ideas

- Claim wording: "unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest".
- A guest that reads a colour, an address or a count from the emulator is a self-confirming test; every
  guest value is authored and every expected word, pixel and count comes from the checker, the model or
  hand arithmetic.
- Never clone third-party N64 repositories; fetch only by an immutable URL (a wiki oldid or a raw file
  at a pinned commit), hash recorded, into an ignored directory. `n64-systemtest`, libdragon CPU-side C
  files and the vendor guide PDF are never fetched. n64brew statements are secondary text: record the
  oldid and the hash, paraphrase, and label any wording that could not be verified.
- The hosted spread of macOS jobs on identical code has reached about 125 s: judge the cold run by its
  step timings and one rerun, never by tuning a limit.

</specifics>

<deferred>
## Deferred Ideas

- VID-11: `rdpq` standard-mode (one and two cycle) rectangles and blits, and copy-mode alpha compare.
- Textured and Z-bearing RSP-assembled triangles; VID-04 and any RDP oracle (D5).
- Compressed-audio (VADPCM) mixing (AUD-06) and the SP DMA register read-back and 8 KiB AI carry.
- Runner state 27 import and a runner raw-capture route for non-Phase-8 profiles.
- A headless runner for unmodified libdragon-built ROMs (v1.4); any release or tag (D6).

## Open items (none blocks planning; each has a default path)

- **O-1** DPC source wording: the n64brew page revision must be recorded when read once at an oldid by
  plan 15-01. Default if unreadable: label the rows `cited (secondary, wording unverified)` or software
  policy and record the limit in the close record and the VER-08 text; not an owner stop.
- **O-2** VSAR raw elements, VMOV and VRCP destination bits: the vendor guide is not fetched. Default:
  cited n64brew text or a labelled software policy checked by the independent triangle comparison; if
  neither can be made, VID-10 is cut as a whole under decision 5.
- **O-3** Independent triangle reference: default is the authored model of decision 5; if (a) to (c)
  are not in place before the first run, the result is a regression pin and claimed as nothing more.
- **O-4** Detached colour image: whether the family's colour-image path needs more than a rule widening
  is unverified; default is a rule widening only. A needed new state member would be another state
  version and so new ids and an ABI edit, which the milestone forbids: that stops the run and the
  question is batched.
- **O-5** Plan caps: the lint caps 12 initial plans and cannot see the 14-plan record cap; the plan
  checker and the close record hold 14, and a G5 exception cannot excuse non-never-cut ids, so two
  numbers are held for `gap_closure` plans.
- **O-6** GATE-05 margin is about 45 s on the projection of the Phase 14 head; the trim path of decision
  8 is the default. A trim never widens a limit and never drops a control.
- **O-7** CPU-side `rdpq` setup layout is not in the 14 corpus files: the authored driver restates it
  from what the microcode reads and writes; any unspecified field is labelled authored.
- **O-8** HR-01 and HR-02 edit files that closed qualifiers may bind: default is the written disposition
  instead of rebinding a closed qualifier.
- **O-9** Security records for Phases 11 and 12 are retroactive checks of plan threat models; an
  escalation that needs an owner stop is batched, not waived.
- **O-10** The Linux compile of new observers is verified only by the hosted `gate-linux` job (local
  aarch64 container stage is the accepted F-143 failure).
- **O-11** Bookkeeping for the orchestrator, not Phase 15 plans: the STATE focus line still names an
  earlier phase, and the REQUIREMENTS ticks and ROADMAP rows follow the close record of plan 15-12.
- **O-12** Owner stops: none touched (decision 13). Physical console measurement, protected ROMs, paid
  services, D2, D4 to D8 and any release or tag stay untouched; the default for each is the
  software-only path.

</deferred>

## Orchestrator adjudication of the research findings (binding for planning)
- Accumulator rule (research finding 1, questions 1 and 3): the VID-10 triangle path needs the 48-bit accumulator read through VSAR. A family-gated accumulator rule is settled by hand arithmetic before any run, from the cited page plus the microcode's own consumption pattern, and every variant not derivable that way is labelled software policy. It is its own early task (plan 15-07 task 1) in the sealed function; if it does not fit four tasks it moves to the reserved fix slot 15-13. If it cannot be settled at all, VID-10 is cut under decision 5 (the ROADMAP cut order), with the consequence recorded in the close record; this is not an owner stop.
- DPC (finding 3, question 2): no new state member and no stored END_PENDING bit. If the DPC rows cannot be met without a sixth member, plan 15-01 stops and the run stops (the stop condition of decision 2); do not add a member.
- NoOp and the detached colour image are accepted on the family only, per decision 3.
- GATE-05 (finding 6): the new-test budget is at most 60 hosted seconds summed over all new names for the phase. The trim list T0..T3 of the research is allowed in risk order; T4 (dropping the duplicate rsp-no-hle run in the audio qualification step) and T5 (Binutils make -j edit) are NOT allowed because they edit closed-qualifier inputs. Over 750 s: one rerun, then a numbered trim plan; limits are never widened.
- CARRY-02 (finding 7): only the open items are planned: three COST values, HR-01, HR-02 (with the closed-qualifier pre-check and a written disposition if an edit would break a qualifier), and the two SECURITY records.
- The planner also writes 15-VALIDATION.md (nyquist) from the research Validation Architecture section.
- Question 4 (import-v26-hostile cost): COST follows the locked native-seconds rule, measured on an idle host; record the odd hosted ratio, change no timeout.

## Orchestrator adjudication 2 (after plan 15-06; binding for 15-07)
- Accepting VSAR raw 8 and 9 on the family also accepts the four mixer VSAR words (cut rows at text offsets 0x3f0, 0x3f4, 0x428, 0x42c), because the ucode probe runs the whole segment. Decision: do NOT gate acceptance by PC or segment (that would be HLE-shaped). The four words are reclassified in the ledger from "cut, refused" to "cut, incidentally accepted, never executed: the guest never sends the compressed-audio command", with the VADPCM claim unchanged (VADPCM is not claimed, not run, not tested; AUD-06 stays future). The ledger equation ("open plus cut rows equal the probe refusals") is amended by a recorded correction committed in the same commit as the code, with the reason and the effect on the 11 mixer cut rows stated (7 stay refused, 4 incidentally accepted). The expectations document says so before the code. Mixer expectations and digests must not move (the mixer run never executes these words); a moved mixer pin stops the plan.
- If the accumulator rule cannot be settled by hand arithmetic (15-07 task 1), VID-10 is cut as a whole by reverting code commit 827f13f with seals restored in an isolated commit; the 8 VSAR rows and the 20 closed rows then go to cut together, the scan pins return to their base values, and 15-10 depends_on is re-pointed to 15-05.
