# Phase 14: Mixer to the Audio Interface - Context

**Gathered:** 2026-12-01
**Status:** Ready for planning

<domain>
## Phase Boundary

The unmodified libdragon mixer microcode (pinned commit, six segments already built and digest-pinned
in Phase 13), loaded as an overlay by the pinned queue kernel and driven by an authored guest, mixes
authored raw PCM into an RDRAM buffer. The guest then programs AI DMA from that buffer with CPU
writes, and the AI raw capture (the audio packets of the observer API) is compared with an expectation
committed before the first emulator run. The route is microcode, RDRAM, CPU-programmed AI DMA and
capture. There is no direct RSP-to-AI path. Alongside: the AI interrupt at each DMA start on the new
profile family (AUD-05), split-versus-whole and export/import equality with microcode running and a DMA
in flight (VER-07), and one speed-baseline script (PERF-01).

Requirements: AUD-04, AUD-05, VER-07, PERF-01.

Profile family: the four provisional `-si-v3` ids of Phase 13 (descriptor 14, model 22, state 27,
container 3). No new profile id, no state version change, no `core/include` edit (decisions 4 and 7).

Inputs read for this record: `AGENTS.md`, `.planning/AUTONOMY.md`, `ROADMAP.md` (Phases 14 and 15),
`REQUIREMENTS.md`, `STATE.md`, the Phase 13 context, close, verification, ABI/RSP review and plan 13-15
and 13-17 summaries, `docs/spec/rsp-corpus-refusals.tsv`, `docs/spec/rsp-queue-tracer.md`,
`docs/spec/audio-interface.md`, `docs/spec/state-container.md` and the v1.3 fan-out synthesis and
`lens-paths.md`. Where this file and an older report differ, this file wins. The locked milestone record
is `.planning/research/v1.3-fanout/SYNTHESIS.md`.

</domain>

<decisions>
## Implementation Decisions

Every choice below was taken from the project record without an owner prompt, as
`.planning/AUTONOMY.md` directs. None is an owner approval. Each decision names its reversibility.

### 1. Named channel set and how the expected PCM is derived

- **The named channel set** (all mono waveforms in RDRAM, raw 8-bit or 16-bit PCM, no compression, step
  1.0 in the mixer's fixed-point format, no loop, stereo-flag waveforms excluded). Sets are named by
  the plan that commits the expectation; this record fixes their shape:
  - **QMIX-A1**: one 16-bit channel. Selects the small (up to 8 channels) mixer core. The minimal set.
  - **QMIX-A2**: three channels (16-bit, 8-bit, 16-bit) with distinct left and right volumes, one hard
    panned (one side zero), a non-trivial global volume, and one row where the channel sum saturates
    the 16-bit output (hand-derivable: two full-scale inputs).
  - **QMIX-A3**: nine channels. More than 8 channels selects the large (32 channel) mixer core, so both
    mixer cores are exercised.
  - Every set renders more than one 32-sample inner loop (a render length that crosses the loop
    boundary, for example 40 frames) and A2 also runs once with an output pointer that is 4 mod 8 (the
    unaligned-output branch). A2 also runs a second consecutive command that reloads the settings
    block saved by the first (position and volume state round trip through RDRAM).
  - Excluded and written down as such: compressed (VADPCM) waveforms (decision 3), stereo-flag
    waveforms, and any claim about the audible quality of the output.
- **Resampling variants** are not in the base set (decision 3 cut order): non-unit steps (for example
  0.5, 2.0 and a fractional 1.25) and looping waveforms. They are one separate trailing plan.
- **Derivation before any run.** The expectation is an authored independent model plus hand-derived
  anchor rows, committed first. Concretely: `fixtures/qmix/qmix_model.py` (Python standard library
  only; the directory and file names are the plan's discretion) implements the mixer contract from
  (a) the layout and mixing description in the comments of the fetched mixer source, read locally and
  never reproduced, and (b) the RSP vector instruction arithmetic in `docs/spec/rsp-instructions.md`
  (multiply, accumulate, round, saturate, lane fold), not from the core. A document
  (`docs/spec/audio-mixer-cases.md`) holds the protocol contract (channel record fields, command words,
  overlay table entry, settings and saved-state blocks, AI register sequence), the named sets, the
  authored input waveforms and volumes, at least three hand-derived anchor rows written as arithmetic,
  and the expected PCM as literal hex in `fixtures/qmix/qmix.expected.json`. The model's selftest
  asserts that it reproduces every hand anchor row and that its output equals the literal file; that
  selftest runs as a repo test before any guest or observer exists.
- **Exactness rule.** The comparison is exact byte equality, never a tolerance. The volume filter
  (smoothing of volume steps) is part of the microcode and is modelled. The initial saved volume state
  is chosen so the filter derivation is exact and stable (initial state equal to the target volume);
  where the model cannot be shown exact by hand arithmetic inside the plan, the inputs are changed to
  values for which each stage is exact (power-of-two volumes, small samples) and the reason is
  written. A ramp-from-zero case is claimed only if the model reproduces it exactly before the run;
  otherwise it is recorded as a regression pin and claimed as nothing more.
- **Never an expectation:** upstream bytes, a first-run output, a digest, the output of any emulator
  or of a shared helper of the core. The model shares no code with the core. A mismatch between the
  run and the expectation is first treated as a possible expectation error and re-derived from the
  cited arithmetic; the expectation changes only through a recorded correction committed before the
  change, with the reason cited from the specification, never from the emulator (the plan 13-17
  precedent). An expectation file is never edited in a commit that also edits `core/*.c`.
- **Compare points** (both required): the RDRAM output buffer bytes (the microcode result) and the AI
  packet bytes copied through the public observer API, which are the bytes the runner raw-capture bundle
  writes (the audio file of the bundle is a verbatim packet copy; `docs/spec/raw-capture.md`).
  Packet metadata (frame count, rational rate, descriptor sequence) is hand-derived from the AI
  register values; tick fields are regression pins.
- Reversibility: reversible (a file set committed before the run).

### 2. Guest authoring scope

- Build on the Phase 13 tracer approach: an authored assembler guest, a build script that is a copy of
  `scripts/build-qtrace-fixture.sh` (not an edit of it) with the pinned Binutils, the same pinned IPL3
  asset and packer, the kernel and mixer text and data segments from the ignored
  `build/fixtures/ucode` directory embedded with the include directive, and build-only manifest rows
  appended (the pinned 39 oracle rows and the 13 pinned files stay unchanged; `harness.rdp-oracle-authority`
  runs after every manifest edit). The ROMs are never committed or uploaded: each embeds the Unlicense
  microcode and the IPL3 asset.
- **Authored guest only.** No libdragon CPU-side file (`mixer.c`, `audio.c`, `rspq.c`) is fetched or
  cited; the CPU-side contract comes from the 14 corpus files already read locally in Phase 13 (queue
  kernel include files and the mixer source). No `audioconv64` or VADPCM host tool (MPL-2.0) enters
  the tree. All waveform data and volumes are authored by this repository.
- **The mixer segment is loaded by the queue kernel**, not by the guest copying it into IMEM. The guest
  copies the kernel text and data to RDRAM and DMAs them in as in Phase 13, writes the kernel state
  image with an overlay table entry for the mixer (text and data addresses and sizes, saved-state
  address) and a mixer command in the queue. The kernel's own overlay-load path then DMAs the mixer text
  into IMEM at the overlay base while the RSP runs. This is the first run of overlay loading and of a
  non-internal command; both the mixer text and its data prefix equality with the kernel are already
  pinned by `repo.ucode-qualify`.
- **The guest programs AI with CPU writes from RDRAM:** after a syncpoint the guest writes the staged
  address, the length (multiple of 8), DACRATE, BITRATE and the control enable, from the mixer output
  buffer, through uncached (KSEG1) accesses so no cache maintenance is needed. The sample rate pair
  obeys the existing rule `DACRATE + 1 >= 66 * (BITRATE + 1)`. The guest polls and acknowledges the AI
  status as the contract of decision 4 requires.
- **Raw capture comparison.** A new observer test (the pattern of `core/tests/test_queue_tracer.c`)
  runs the ROM and writes one record under the build tree: refusal count and kinds, per-descriptor SP
  DMA log (destination IMEM or DMEM, length, PC at issue), observed JR targets and DMA RDRAM spans,
  RDRAM output bytes, AI packets copied verbatim with metadata, the MI AI pending observations at
  each descriptor start, the completion tick and the machine digest. A separate judge script
  (the pattern of `fixtures/qtrace/qtrace_judge.py`) imports the unchanged expectation and checks
  the record; numbers recorded from the run print under lines beginning `regression pin` and cannot
  turn a contract check into a pass.
- **Controls:** (a) a wrong-sample ROM (the same source with one sample changed by a single assembler
  symbol) makes the judge report FAIL for the accepted-ROM checker; (b) a doctored record (one output
  byte, one packet byte) is flagged; (c) the same ROM on an earlier profile id (si-v2) is RED for the
  AUD-05 rows and states which row. Optional (d) only if it fits the plan's four tasks: a control that
  sends the compressed-audio command and expects the recorded refusal, to show the cut consequence is
  real; dropping (d) is not a cut and needs no record beyond the plan.
- **Runner route.** The runner raw-capture bundle requires both a video and an audio stream and its
  observation checks are bound to the Phase 8 audio profile and fixture (`runner/t64_real.c`, listed in
  the closed audio qualifier's bound file set). It is not used for the mixer; the observer packet API is
  the capture. Record this as a limit, not a gap.
- Reversibility: reversible.

### 3. Refusals: what must be resolved, what stays cut

- **The 11 mixer refusals stay cut, all of them.** They are the 7 LQV element 2-14 words and the 4 VSAR
  raw element 8 and 9 words in the VADPCM decompress routine, plus the run-time-only LTV alignment
  register row, cut with them. The authored guest never sends the compressed-audio command; compressed
  waveforms refuse; AUD-04 uses raw PCM. VSAR support arriving with VID-10 in Phase 15 does not by
  itself restore VADPCM (AUD-06 in REQUIREMENTS, trigger: a guest that needs compressed waveforms).
  No ledger row of these 11 changes status in Phase 14.
- **Rows Phase 14 must resolve** (ledger `docs/spec/rsp-corpus-refusals.tsv`):
  - The two `IMEM descriptor destination of every later DMA` rows for the kernel and the mixer
    (requirement RSP-08, phase 14, open): the observer logs every SP DMA descriptor with an IMEM
    destination while the mixer runs, with the PC state at issue, and each is checked against the
    `ACTIVE_IMEM_WRITE` exclusion (a beat covering the instruction at the PC keeps the refusal). Rows
    are appended as observed and closed, as plan 13-15 did, and the two open rows move to closed with the
    plan that observes them. If an overlay load ever covers the PC the exclusion text says it wedges by
    design; that is a finding and a fix plan, not a silent narrowing.
  - The `JR targets` and `DMA RDRAM spans` kernel rows (owned by the tracers of Phases 13 to 15): the
    mixer run adds observed rows (targets inside the loaded text, spans inside RDRAM, alignment as the
    kernel requires) and leaves the n/a rows open for the Phase 15 `rdpq` tracer.
  - Refusals that only appear when the mixer runs: the observer counts every refusal. Any refusal count
    above zero, or a stalled run, is a blocker. Triage rule: classify as (1) an expectation or guest
    authoring error (fix in the guest or a recorded correction, no plan), (2) an accepted opcode with
    wrong semantics (compare with `docs/spec/rsp-instructions.md`; fix gated on the new family
    capability, earlier ids unchanged), (3) a new refusal (a new ledger row with an owner requirement,
    behavior gated on the family). A fix is a numbered fix plan. DPC rows (END, START, DP register
    read) are not on the mixer path, which sends no RDP command; they stay with Phase 15.
- **Cut order (verbatim from the ROADMAP).** A mixer blocker that survives two fix plans cuts the
  resampling variants of AUD-04 (the separate trailing plan 14-07) and the cut is recorded in the phase
  close record with its consequence; the 40-plan cap cuts Phase 15 items first (VID-10 textured or
  shaded, then VID-10), then the mixer variants. The variants plan is therefore planned last and is
  independent: nothing else depends on it.
- **Beyond the written cut order (orchestrator decision, flagged as open item O-4).** If a blocker
  survives two fix plans and is confined to A3, the unaligned-output case or the settings round trip,
  the named set is narrowed by a written cut with its consequence and the claim names only what
  passed (the requirement says "for a named channel set"). A blocker in A1 or A2 that survives two
  fix plans is never cut: the run stops and the question is batched (AUTONOMY: never force past a must
  requirement). VER-07, AUD-05 and PERF-01 have no written cut either; a blocker there stops the run
  after two fix plans.
- Reversibility: reversible for the rows (new-profile work can add the encodings later).

### 4. AUD-05: AI interrupt at each DMA start, including from idle

- **Behavior to implement (net change).** On the `si-v3` family only, MI AI pending (bit `0x04`) is
  raised when a DMA descriptor becomes active: at the AI length write that starts a DMA from idle, and
  at the promotion of the queued descriptor when the active one completes (the promotion raise already
  exists and is kept). It is not raised when a second descriptor is only queued behind an active one,
  when a single descriptor completes into idle, when a refused length write changes nothing, or when
  a paused descriptor resumes. An AI status write acknowledges only the AI source (unchanged). Earlier
  ids keep the vendor falling-edge behavior of Phase 8 byte for byte (digest sweep: 0 differences).
  The edge cases (start while disabled by the control register, zero length, a start on the same tick
  as a sample event) are decided by the spec plan as labelled software policy before the test runs.
  Per `13-LENS-abi-state.md` the change moves no state (MI pending is state already); it touches
  the activation path in `core/t64_ai.c` behind one new capability predicate for the exact 14/22/27
  tuple (one predicate per policy, the Phase 13 rule), and the membership-sites list.
- **Cited source, named.** Two sources already recorded in the repository, both secondary text:
  1. the n64brew wiki "Audio Interface" page, recorded as read through a summarizing fetch on
     2026-12-01 (`.planning/research/v1.3-fanout/lens-paths.md` gap G12 and
     `.planning/phases/13-corpus-and-queue-transport/13-LENS-abi-state.md` section 5): the interrupt is raised
     when a DMA starts, and the page says nothing separate about idle, so "from idle too" is recorded as
     the interpretation of the cited text;
  2. the vendor RCP register header, revision 1.21 archival mirror, recorded in
     `.planning/milestones/v1.1-phases/08-audio-interface-and-raw-capture/08-RESEARCH.md` (the AI status row): a
     full 1 to 0 transition sets the interrupt. This is the same event as the queued descriptor's start,
     so the two sources agree on promotion; the vendor header does not address an idle start.
  Phase 8 chose the falling edge only and wrote "not on each start"; that stays true for the earlier ids
  and `docs/spec/audio-interface.md` gets a new section for the family rather than an edit of the old
  rule.
- **Open item O-1 (default path stated).** The page revision (oldid) was not recorded and the wording was
  seen only through a summarizing fetch. Plan 14-01 task 1 reads that one page once, by its immutable
  oldid URL, into an ignored directory, records the oldid and the SHA-256 of the fetched bytes and a short
  paraphrase (no long quote) in the spec, and corrects the rows if the page differs from this summary
  (a recorded correction before the test, never a silent edit). Fetch rules: only that page; by its
  oldid URL, never a clone, never `n64-systemtest`, never a libdragon CPU-side C file (`audio.c`
  included), never retried through another route if a read is denied. If the page cannot be read, the
  idle-start row is labelled `cited (secondary, wording unverified)`, the limit is recorded in the
  phase close record and VER-08 text, and the work continues; this is not an owner stop.
- **Expectations first.** `docs/spec/audio-start-interrupt-cases.md` (rows labelled cited, derived or
  software policy, with hand-derived ticks: the tick of the length write, the MI pending observations,
  the sample cadence from DACRATE) is committed before the test file runs; the commit order is provable
  by ancestry and recorded in `docs/evidence/phase13-bases.txt` (append, do not rewrite). Cases: idle
  start, queued-behind-active (no raise at submit, raise at promotion), refused length write (none),
  single completion to idle (none), pause and resume (none), status acknowledge keeps other sources, and a
  legacy-unchanged case on ai-v1 and si-v2 that must stay byte-identical.
- **Seals.** `repo.rsp-no-hle` seals the normalized bodies of the sealed `t64_ai.c` functions
  (`submit_dma`, `activate_queued_descriptor`, `t64_ai_event` among them). The digest refresh is an
  isolated commit with the review the checker's history shows (the Phase 11 refresh commits are the
  precedent). The checker's identifier-word rule (no microcode, task, signature or similar names)
  covers `core/t64_rsp.c` and `core/t64_sp.c`; any Phase 14 edit there, and the new predicate name,
  stay clear of those words.
- No hardware qualification: the behavior is software policy where the cited text is silent and is
  labelled unqualified against hardware. Measuring a console is an owner stop and is not touched.
- Reversibility: costly after the Phase 15 close (a registered id keeps its digests); reversible while
  the ids are provisional.

### 5. VER-07: split versus whole, export and import with microcode running

- **Where.** At core level through the public `t64_machine_state_export` and `t64_machine_state_import`
  functions, in a new test that runs both the queue tracer ROM and the mixer ROM (the Phase 13 state
  tests prove import at core level the same way). **The state 27 import gap** (13-VERIFICATION I-3 and
  13-REVIEW R-3: the runner admits a state 27 export but imports only state 25 in `state_request_admitted`
  in `runner/t64_real.c`) is closed by this core-level route, not by a runner edit: the runner source is in
  the bound file set of a closed qualifier, a runner import path adds an admission surface and nothing in the
  requirement needs it. Record the limit in `docs/spec/state-container.md`; the runner import stays 25 only.
  If a later requirement wants the runner path, it is a new item (open item O-6).
- **What is compared.** For each ROM: the whole advance; the advance split into several partitions
  (step sizes chosen to be coprime with the sample and DMA cadences, including a step of one tick over
  a window around each cut); and export at a cut tick, import into a fresh machine of the same id, and
  advance to the end. Equal: machine digest, completion tick, audio packet bytes and metadata,
  RDRAM output bytes, SP and AI status, and the re-export of the imported machine byte-equal to the
  original blob at the cut.
- **In-flight preconditions are asserted, not hoped for.** The test finds its cut ticks by observing
  the whole run through internal accessors (tests may include `core/t64_internal.h`) and requires, at
  each cut: (a) an SP DMA descriptor active with beats remaining while the RSP executes mixer or kernel
  code (the overlay load and the async output DMA are the in-flight candidates); (b) an AI descriptor
  active with a second queued, or a sample event pending; and (c) the MI AI pending bit set (from AUD-05).
  A cut that does not satisfy its class fails the test, so the test cannot pass without in-flight state.
- **Negative controls and mutants.** A doctored blob (one in-flight DMA field changed) is refused or
  digests differently; at least two mutants are appended to `scripts/p10-mutants.py` (the importer drops
  the SP DMA beat cursor, the exporter drops the AI queued descriptor) and each must be killed by this
  test. Mutant anchors must disambiguate duplicated source text. Run mutants only in a throwaway worktree
  and only when host load permits (decision 9).
- **State.** No new member is expected (docs/spec/state-container.md member re-check table); a needed
  member means another state version, which needs new ids and an ABI edit: that is a blocker
  (decision 7), not a plan.
- Reversibility: reversible.

### 6. PERF-01: the speed baseline

- **Where.** One script, `scripts/perf-baseline.py` (name at the planner's discretion), run by hand and
  by its plan's verify command. It is not registered as a ctest, not called by `gate.sh`,
  `preflight.sh` or `ci.yml`, and adds no test-inventory name (the inventory count after the plan equals the
  count before it plus only the names of the other Phase 14 plans). The existing observer
  executables of the tracer and the mixer are reused; no workload-specific code goes into core.
- **Workloads (named):** the queue tracer accepted ROM (completion tick 710481 as recorded in Phase 13,
  re-pinned if AUD-05 moves it) and the mixer ROM QMIX set.
- **Semantics.** For each workload: run the observer several times (five), measure host wall time from process
  start to exit (end-to-end latency, median with min and max), read the final machine digest and completion tick from the
  observer record, and compare them with the pin table. **Only when both equal their pins** does the script print or save any
  number: guest ticks per host second (completion tick over median wall seconds) and the ratio to model
  time (model seconds, at 62,500,000 ticks per second, divided by host seconds). A mismatch prints the
  mismatch, no timing, and exits nonzero. The pin table is a literal table inside the script, each entry citing the
  committed document line it was copied from; the pins are regression pins, not expectations.
- **One sampling profile.** One profile of the slower workload through the platform's own sampler
  (the macOS `sample` tool or Linux `perf`, whichever exists; if neither exists the step records SKIP and
  installs nothing). The raw profile stays in the ignored `build/` tree (it holds host paths); only a
  sanitized summary (symbol names and percentages) is committed in `docs/evidence/phase14-perf.md`,
  passed through `sh scripts/pii-scan.sh --tree`.
- **Controls:** a wrong pin gives no numbers and a nonzero exit; the script is absent from the test
  inventory and the plan lint accepts the plan without a new test; a plan check shows `gate.sh` and
  `ci.yml` unchanged.
- No threshold, no gate and no claim: the numbers are labelled a host measurement of one build on one
  host class (`uname -sm` only, no host name), never a performance or compatibility claim.
- Reversibility: reversible.

### 7. ABI, profiles, state and provisional ids

- **`core/include` is closed.** No header edit, comment included (a later installed-header change would
  force ABI 1.2; the Phase 13 review found no text change needed for Phases 14 and 15). The Phase 14 behavior is
  internal behind capability predicates on the exact 14/22/27 tuple.
- **No new profile id.** AUD-05 and the mixer path use the four registered provisional `si-v3` ids; the
  mixer and tracer ROMs use the `-s32k` id like the Phase 13 tracer. **Unavoidable-id case (only if
  a blocker proves it):** a new id raises the ABI minor (`docs/spec/api.md` section 13) and so needs a
  header edit that the milestone forbids; it therefore stops the run and the reason is recorded. If an
  owner later allows it, the ids go into `docs/abi/provisional-profiles.txt` with the written exception, the
  digest sweep shows earlier ids unchanged, and every pin recorded on them is re-recorded.
- **Provisional ids and pins.** A behavior change on the family may move digests recorded in Phase 13
  (the queue tracer's final digest and any pin computed over profile text, for example a new policy
  string). That is allowed because the ids stay provisional until the Phase 15 close: the pin is
  re-recorded in the commit that lands the behavior, under a line beginning `regression pin`, with the
  reason, and is never cross-phase evidence. The contract checks, the qtrace oracle and the expected file
  do not change. `scripts/digest-sweep.py --base <sweep base> --head WORKTREE` (the four ids as
  extra head ids) must show 0 differences on shared lines.
- **No state change.** State 27, container 3 and the 27 member rows stay as Phase 13 left them.

### 8. Plan budget, order and expectations-first rules

At most 9 plans for the phase (Phase 13 ceiling 17 plus this 9 plus Phase 15's 14 equals the 40-plan
cap), each at most 4 tasks and about 45 minutes, no decimal plans, linear execution (parallelization is
false: executors share one build tree and git index). Every plan cites `scripts/preflight.sh`
and `scripts/lint-plans.py` (GATE-06); each SUMMARY lists its requirement ids. No new milestone qualifier.
Proposed list in dependency order (names and file names are the planner's discretion):

| Plan | Requirement | Content (tasks) |
|------|-------------|------------------|
| 14-01 | AUD-05 | (1) read the source at an oldid, write `audio-start-interrupt-cases.md` with hand-derived rows, commit; (2) failing test file, register names with COST and TIMEOUT, RED run on the family and legacy-unchanged rows; (3) capability predicate and the activation change, isolated seal refresh; (4) digest sweep, two mutants (omit the idle raise, raise on queued submit), `audio-interface.md` family section, preflight |
| 14-02 | AUD-04 | (1) model, hand anchors, named sets, expected PCM file, model selftest as a repo test, commit (no guest, no emulator); (2) authored guest and layout include; (3) builder copy, manifest rows (accepted ROM, wrong-sample control), identity qualify; (4) cheap guards (oracle authority, manifest, claims, PII), no run |
| 14-03 | AUD-04, AUD-05 | (1) observer test and judge, first run RED on the earlier id and the run on the family; (2) triage of refusals and mismatches under decision 3; (3) controls (wrong sample, doctored record, optional cut-consequence control) and regression pins under labelled lines; (4) ledger rows (IMEM destinations, JR targets, RDRAM spans), claim wording and limits in the cases document, ctest registration |
| 14-04 | review | Independent review of 14-01 to 14-03 in a scratch clone with history: full gate, expectation-before-run ancestry for all three, seal refresh, digest sweep, ledger rows, pins labelled, wording, PII; reads the hosted result of the latest pushed head |
| 14-05 | VER-07 | (1) invariants and cut-class preconditions committed; (2) split-versus-whole for both ROMs; (3) export and import at in-flight cuts, re-export equality, doctored blob; (4) two mutants, the state-container limit lines, TIMEOUT audit |
| 14-06 | PERF-01 | (1) pin table and script; (2) run, one profile, sanitized summary; (3) controls (wrong pin, inventory unchanged, no gate or CI edit); (4) preflight and plan lint |
| 14-07 | AUD-04 (variants) | trailing and cuttable: (1) extend model, cases and expected file with non-unit steps (0.5, 2.0, 1.25) and a looping waveform, commit; (2) variant ROMs; (3) run and judge; (4) pins and ledger rows. Cut as decision 3 says; nothing depends on it |
| 14-08 | review | Independent review of 14-05 to 14-07 plus the phase close record (hosted evidence read from job logs, claim wording, PII, plan-lint close mode, REQUIREMENTS and ROADMAP ticks listed for the orchestrator) |
| 14-09 | fix | Reserved for the first numbered defect-fix plan; written only when needed; empty otherwise and recorded as such |

- A defect fix is a new numbered plan, not written in advance, whose first task commits the recorded
  diagnosis or correction before any code change (the 13-17 shape). The second fix plan for the same
  blocker triggers the cut rule of decision 3. When the variants plan is cut, its PLAN.md is removed (history
  keeps it) and the close record names the cut, so that the count of plan files stays at or below 9 even if a second
  fix plan takes the next free number. `scripts/lint-plans.py` counts plan files and enforces the
  phase cap of 15, not the 9 of this record, so the 9 is held by the plan checker and the close record
  (open item O-5).
- **Expectations first (every plan).** A commit that holds expected values (cases documents, the
  model, the expected PCM file, pin-free pass criteria) is an ancestor of the commit that first runs the
  code against them, and the order is proven by ancestry in the review plans. Numbers recorded after a run
  are regression pins in labelled sections. The model, its selftest and the cases document contain no
  number copied from a run.
- Independence: review plans run in a scratch clone (`git clone --no-hardlinks`, history kept, read-only
  inputs copied in as plan 13-16 did), never run `ninja -t clean` or a fixture rebuild in the shared tree,
  and write only their own record. Reviewers are not the agent that executed the plans under review.
- Every new ctest name gets COST and TIMEOUT values audited against hosted macOS (2.5x to 3.5x native for
  state tests) and enters the inventory and preflight regex counts in the same commit; verify regex
  counts with `ctest -N -R` before accepting a plan verify command.

### 9. Claim wording and labels

- Exact wording in every evidence record, spec and limit line of this phase: **unmodified libdragon RSP
  microcode at a pinned commit, driven by an authored guest**.
- Nothing is claimed about libdragon software, games, audio quality, accuracy or hardware compatibility.
  Evidence tier: authored-scope software interface. Labels used throughout: cited rule, derived
  (hand arithmetic or the independent model), software policy, regression pin. The AUD-05 start
  interrupt, the arbitration policy `sp-dma-beat-priority-v1` and the AI source and cadence policies
  are labelled software policy unqualified against hardware where the cited text is silent.
- Limits carried into the Phase 15 VER-08 close: the active-PC IMEM overwrite is excluded
  (`ACTIVE_IMEM_WRITE`); SP DMA arbitration is policy; SP DMA register read-back is not modelled; the
  8 KiB AI address carry is not modelled; VADPCM and stereo-flag waveforms refuse or are excluded;
  runner raw capture is not used for the mixer; runner state import is 25 only.

### 10. Host load, gate and hosted rules

- Check host load before native, wall-capped runs (the full gate, mutant drivers, qualification, PERF
  measurements). Above a load average of 8, wait up to 30 minutes for it to fall; at most two
  qualification attempts, then record and stop qualification only (AUTONOMY table). **Never widen a
  limit** (timeouts, thresholds, the load threshold, the cold gate budget); never skip a control to save time.
- Hosted x86_64 results are authoritative for Linux: the local Linux compile stage can fail in an
  aarch64 container on a file this phase did not touch (F-143, accepted); hosted `gate-linux` is the
  Linux evidence and hosted `gate-macos` the macOS evidence. Docker absent or silent for 15 s records SKIP.
  A red hosted run: save the logs, one rerun of the same commit, a second failure gets a numbered fix plan.
  Replay the CI steps that run after the gate locally before any push that adds a retained-evidence
  producer. Cheap consistency checks run before any long run (preflight, `ctest -N -R` counts, the model
  selftest, the lint selftests).
- The native gate is a local convenience; a native pass does not replace the hosted pair for the head
  that is closed. Close records read evidence from the job logs of the exact head.

### 11. Owner stops (default: the software-only path)

Phase 14 touches none. Listed with their defaults so a plan does not drift into one:

| Stop | Phase 14 contact | Default |
|------|------------------|---------|
| Physical console measurement | AUD-05 timing and the PERF numbers could be mistaken for hardware facts | software policy and host measurement only, labelled; no console timing, no hardware claim |
| Protected ROMs, IPL3, PIF, firmware, saves | the ROMs embed the existing rights-cleared compat IPL3 asset and Unlicense microcode | authored waveforms only; ROMs build-only, never committed or uploaded; no audio asset, no `audioconv64`, no commercial ROM |
| Paid services | none | none |
| D2 (external diagnostic CI), D4 (copy allowlist), D5 (RDP oracle), D6 (release channel), D7 (name), D8 | none | untouched; no tag, no release, no branding; no oracle input or rebind |
| PII, private paths | evidence files, profiles, perf output | `sh scripts/pii-scan.sh --tree` on every output; raw profiles stay in the ignored build tree |

### Claude's Discretion
- Plan boundaries inside the order above, test, script and document file names not fixed here, the exact
  waveform and volume values (subject to the exactness rule), the render length, the DACRATE and
  BITRATE values, and the cut ticks the VER-07 test selects (subject to the precondition rule).

</decisions>

<code_context>
## Existing Code Insights

### Traps the planner must handle
- **Seals:** `scripts/check-rsp-no-hle.py` seals the bodies of 19 `core/t64_ai.c` functions; AUD-05 edits
  up to three of them (`submit_dma`, `activate_queued_descriptor`, `t64_ai_event`). The refresh is an
  isolated reviewed commit.
- **Ledger rule:** `scripts/ucode-scan.py --ledger` validates that open plus cut rows of real mnemonics equal the probe refusals;
  REGISTER rows are validated for shape only and may be appended. The 11 mixer cut rows and the LTV row
  must not change. A new refusal needs a row with an owner requirement.
- **Manifest and oracle pins:** every appended manifest row is followed by `ctest -R '^harness\.rdp-oracle-authority$'`.
  The 13 pinned files and the first 43 manifest rows are never edited.
- **Provisional pins move:** the Phase 13 tracer pins (completion tick 710481, stalls, refetch count, two DMEM
  words, digest) can change when a policy string or the AI path changes the profile hash; re-record
  them under labelled lines in the landing commit and keep the oracle and expected file untouched.
- **Counts and times:** new names change the inventory count (397 in Phase 13), `preflight-regexes.txt`
  rows, COST and TIMEOUT values; the observer's wall time on hosted macOS is 2.5x to 3.5x native.
- **Mixer protocol facts to read locally, never reproduce:** command words and the settings block layout
  are in the mixer source and the queue include files already in the ignored corpus directory; the
  small versus large mixer core is selected by the configured channel count; the mixer's asynchronous
  output DMA followed by stores to DMEM is the first real use of the DMEM bank-conflict stall under
  `sp-dma-beat-priority-v1`; settings are DMA'd in and out of RDRAM around each command.
- **No upstream byte or text** enters any tracked file: no data banner, comment, instruction word,
  author address or segment digest in a document, test, ledger row or manifest `recipe` beyond what the
  Phase 13 rows already hold. `sh scripts/build-ucode.sh --check-tracked` after each plan.
- **Run-state hazards from Phase 13:** the pinned kernel idles with BREAK and SIG_MORE; a flush is a
  double SP_STATUS write with at least 10 nops between; a lost second write is the single-flush
  behavior. The mixer guest reuses the Phase 13 flush and syncpoint wait, not a new design.

### Integration points
- `core/t64_ai.c`, `core/t64_internal.h` (predicate), `docs/spec/profile-membership-sites.txt`,
  `scripts/list-membership-sites.py`, `scripts/check-rsp-no-hle.py`, `scripts/digest-sweep.py`,
  `scripts/p10-mutants.py`, `scripts/preflight.sh` and `preflight-regexes.txt`,
  `scripts/check-test-inventory.sh`, `fixtures/manifest.json`, `fixtures/qtrace/*` (pattern),
  `scripts/build-qtrace-fixture.sh` (copy), `docs/spec/audio-interface.md`, `docs/spec/raw-capture.md`,
  `docs/spec/state-container.md`, `docs/spec/rsp-corpus-refusals.tsv`, `docs/evidence/phase13-bases.txt`.

</code_context>

<specifics>
## Specific Ideas

- Claim wording: "unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest".
- A guest that fetches AI timing facts, mixer volumes or any value from the emulator is a self-confirming
  test; every guest value is authored and every expected output comes from the model or hand arithmetic.
- Never clone third-party N64 repositories; fetch only by an immutable URL (raw file at a pinned commit,
  or a wiki oldid), hash recorded, into an ignored directory. `n64-systemtest` and libdragon CPU-side C files
  are never fetched.
- n64brew statements were read through a summarizing fetch tool: verify any quote before it becomes a
  cited source (open item O-1).

</specifics>

<deferred>
## Deferred Ideas

- Compressed-audio (VADPCM) mixing: AUD-06, needs LQV elements 2-14 and VSAR raw elements 8 and 9 on a new profile.
- Runner state 27 import and a runner raw-capture route for non-Phase-8 audio profiles.
- Stereo-flag waveforms and the 8 KiB AI address carry.
- A real-time or hardware-measured audio claim (physical measurement is an owner stop).

## Open items (none blocks planning; each has a default path)

- **O-1** AUD-05 source wording: the n64brew page revision is unrecorded and was read only through a summarizing fetch; plan 14-01 reads it once at an oldid. Default if unreadable: label the idle-start row `cited (secondary, wording unverified)` and record the limit.
- **O-2** Exactness of the volume filter derivation: if the independent model cannot be proven exact by hand inside plan 14-02, inputs change to exactly derivable values and a ramp case becomes a regression pin.
- **O-3** Whether any runner route can carry the mixer ROM (needs a video stream and profile admission): default is not attempted; the observer packet API is the capture and the limit is written.
- **O-4** Narrowing the named set after two failed fixes goes beyond the written ROADMAP cut order; default is to apply it only to A3, the unaligned case and the settings round trip, never to A1 and A2.
- **O-5** The 9-plan budget of this record is stricter than the lint (which counts plan files against 15); the plan checker and the close record hold it, and the lint cannot be relied on to catch an overrun between 10 and 15.
- **O-6** Runner state 27 import stays out of scope; the VER-07 limit is written in `docs/spec/state-container.md`.
- **O-7** The Linux compile of the new observer is verified only by the hosted `gate-linux` job (local aarch64 container stage is the accepted F-143 failure).
- **O-8** Bookkeeping for the orchestrator, not Phase 14 plans: REQUIREMENTS.md still shows GATE-03 and GATE-06 unticked (13-VERIFICATION W-1), STATE.md still names "plan Phase 13" in its focus line, and AUD-04, AUD-05, VER-07 and PERF-01 ticks follow the close record of plan 14-08.
- **O-9** Owner stops: none touched (decision 11). Physical console measurement, protected ROMs, paid services, D2, D4 to D8 and any release or tag stay untouched; the default for each is the software-only path.

</deferred>

## Orchestrator adjudication of the research questions (binding for planning)
- Q1 (VMACF alignment): the vendor guide PDF is NOT fetched (not a text file, rights not documented). A3 is committed with a silent ninth channel, which proves the large core runs and does not prove VMACF alignment. The VMACF limit is recorded in the spec text and the close record. If a later source settles it, a core fix is a new numbered plan, not part of this phase.
- Q2: keep the preserve-ACC47..32 policy; design the sets around it and assert both accumulator variants give equal PCM in the model.
- Q3: C1 (the A2 saturation row becomes a wrap row), C2 (step 1.0 is 0x2000 for 16-bit and 0x1000 for 8-bit) and C3 (filter state stays in DMEM, initial state zero, the guest patches the RDRAM overlay data header) are adopted; the research file wins over this CONTEXT where they differ.
- Q4: the double-buffered guest design is adopted for VER-07.
- Q5: no PDF fetch (see Q1).
- Q6: the local interpreter source file stays unused and unread from now on; nothing may cite it.
- Q7: mutants, qualification and PERF runs wait for load of 8 or below, up to 30 minutes, and record rather than force.
- AUD-05 uses the n64brew page at revision 5924 (hashes in 14-RESEARCH.md); the idle-start row is labelled "cited (secondary), interpretation for the idle case".
