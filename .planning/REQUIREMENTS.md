# Requirements: Tendies64 — milestone v1.3 "Real Microcode"

**Defined:** 2026-12-01
**Core value:** Every Tendies64 support claim is backed by evidence: a named profile, a pinned
build and a reproducible, rights-cleared guest result.

Scope and rationale: [fan-out synthesis](research/v1.3-fanout/SYNTHESIS.md). "New profiles" means
the one profile family this milestone registers. Every earlier profile id keeps its behavior and
digests.

## v1.3 Requirements

### Gate and process

- [x] **GATE-03**: No gate test or script reads under `.planning/phases`, a lint rejects new
  readers, and the full gate passes after the Phase 10-12 directories are archived.
- [x] **GATE-04**: The test-inventory selftest runs a bounded number of `ctest` processes and
  still fails its removal, duplicate, unexpected, disabled, empty and enumeration controls, with
  hosted step timings recorded before and after.
- [x] **GATE-05**: A measured cold `gate-macos` run at the final head takes at most 750 s.
- [x] **GATE-06**: One preflight and one plan lint serve every v1.3 phase; Docker checks give up
  within 15 s and record SKIP; the lint reports each seeded violation (more than 4 tasks in a plan,
  more than 15 plans in a phase, a SUMMARY missing its requirement ids, an edit to a pinned oracle
  input, a private absolute path).

### Carry-ins

- [x] **CARRY-01**: Behavior tests with expectations derived from the specification kill each of
  the perspective-floor copy mutants (DEF-W1-01) and the video packet payload digest mutant (W-5),
  before any sealed RDP body or digest walker is edited.
- [x] **CARRY-02**: The stale audit text, the three missing test `COST` values, HR-01, HR-02 and
  the missing Phase 11 and 12 security records are closed.

### Microcode corpus

- [x] **UCODE-01**: The fixture build fetches exactly the manifest-listed libdragon files at the
  pinned commit into an ignored directory and refuses a wrong hash, wrong size, missing or extra
  file; git tracks no upstream bytes.
- [x] **UCODE-02**: The queue kernel, mixer and `rdpq` microcode build with the pinned Binutils, a
  host preprocessor and authored headers to identical text and data digests on macOS/Clang and
  Linux/GCC; each segment fits 4 KiB; both overlays begin with the kernel's text and data; a
  control rejects non-o32 register numbering.
- [x] **UCODE-03**: A static scan decodes every instruction word of the three microcodes and lists
  each encoding or register access the core refuses; each listed item is assigned to the
  requirement and phase that implements it, or is cut in writing with its consequence.

### Profiles, ABI and state

- [x] **API-08**: The new profiles arrive through one additive ABI 1.1 amendment with no
  `core/include` function or struct change; a consumer built against the committed 1.0 header runs
  against the 1.1 library, and no gate test pins the live record at ABI 1.0.
- [x] **CORE-07**: One new profile family and one state and container version cover every
  state-moving field planned for the milestone; ids are marked provisional until the milestone
  closes; a digest sweep shows earlier ids unchanged.

### RSP execution

- [x] **RSP-06**: On new profiles, BREAK followed by clear-halt resumes at the next instruction,
  including delay-slot cases, and RSP status writes ignore unused bits, each from a cited source or
  a recorded software policy.
- [x] **RSP-07**: On new profiles, SP DMA to IMEM and DMEM completes while the RSP executes under a
  named, versioned arbitration policy, with a progress test and exact final bytes; the policy is
  labelled unqualified against hardware. Excluded and recorded: a DMA beat that would overwrite the
  instruction at the current PC keeps the `ACTIVE_IMEM_WRITE` refusal (none of the three pinned
  microcodes needs it).
- [x] **RSP-08**: The pinned queue kernel, driven by an authored guest, executes internal commands
  through two flush and idle cycles with expected signals, over a sweep of CPU/RSP phase offsets,
  and a wrong-overlay-id control fails.

### Audio

- [x] **AUD-04**: The unmodified mixer produces PCM equal to an expectation committed before the
  first emulator run, for a named channel set, and the AI raw capture matches it.
- [x] **AUD-05**: On new profiles, AI raises its interrupt at each DMA start, including from idle,
  as the cited source describes.

### Video

- [x] **VID-08**: On new profiles, DPC pending START, incremental END after drain and busy status
  follow the cited description, and survive state export and import.
- [x] **VID-09**: The unmodified `rdpq` overlay accepts its detached images and RDP NoOp, emits a
  command stream equal to authored literals for passthrough commands, and clears and fills a target
  to hand-derived pixels with one DP interrupt per SyncFull.
- [x] **VID-10**: One RSP-assembled triangle renders and is compared with an independent reference
  within a stated tolerance; if no independent reference is obtained it is recorded as a
  regression pin and claimed as nothing more.

### Evidence and measurement

- [x] **VER-07**: With microcode running, split and whole advance, and export and import during an
  in-flight DMA, give equal digests.
- [x] **VER-08**: Claims and evidence say "unmodified libdragon RSP microcode at a pinned commit,
  driven by an authored guest", label regression pins and software policies, and claim no libdragon
  software, game, accuracy or hardware compatibility. Limits stated with it: the active-PC IMEM
  overwrite is excluded (`ACTIVE_IMEM_WRITE`), DMA arbitration is software policy unqualified against
  hardware, and SP DMA register read-back values are not modelled.
- [x] **PERF-01**: A script reports end-to-end latency, guest ticks per host second and the ratio
  to model time for named workloads only when final digest and completion tick equal their pins; it
  adds no gate test and saves one sampling profile.

## Cut order

A blocker that survives two fix plans is cut inside its own phase and recorded: in Phase 14 the
mixer resampling variants of AUD-04 (plan them as separate trailing plans); in Phase 15 first the
textured or shaded cases of VID-10, then VID-10 as a whole. At the 40-plan cap, cut the Phase 15
items first, then the mixer variants. RSP-06 to RSP-08, UCODE-01 to UCODE-03 and API-08 are never
cut; if one cannot fit the per-phase plan cap, record a G5 exception. It is not deferred and no
phase is inserted.

## Future requirements

- **VID-11**: `rdpq` standard-mode (one and two cycle) rectangles and blits, and copy-mode alpha
  compare.
- **EXP-01**: Expansion Pak 8 MiB profile (trigger: a guest that needs it).
- **ACC-02**: Published hardware-attested RSP vector checks, only through a per-file route that
  fetches no binary.
- **AUD-06**: Compressed-audio (VADPCM) mixing on a new profile: needs LQV elements 2-14 and VSAR raw elements 8 and 9 (11 refused words, all in the VADPCM decompress routine of the mixer); cut from v1.3 in writing (plan 13-06): compressed waveforms refuse, AUD-04's named channel set uses raw 8-bit or 16-bit PCM; VSAR support arriving with VID-10 does not by itself restore VADPCM (trigger: a guest that needs compressed waveforms).
- A headless runner for unmodified libdragon-built ROMs (v1.4).

## Out of scope

| Item | Reason |
|---|---|
| VID-04 and any RDP oracle | D5 is not granted; the parallel-rdp rights audit is not done |
| libdragon CPU runtime, ROM boot, GCC or newlib | v1.4; adds toolchain, boot and rights surface |
| `PeterLemon/N64` and any cloned third-party N64 repository | Ships likely protected binaries (fan-out incident) |
| Committing upstream microcode sources or blobs | Sources carry author addresses; the recipe is the provenance |
| T1, T2, T5, T6, draft 11/12 VALIDATION files | Older than the G3 limit or superseded; reopen on a concrete trigger |
| JIT, GPU renderer, debugger front ends, new accessories | Later horizons |
| Release, tag, branding | D6 and D7 open |

## Traceability

| Requirement | Phase | Status |
|---|---|---|
| GATE-03 | Phase 13 | Complete |
| GATE-04 | Phase 13 | Complete |
| GATE-05 | Phase 15 | Complete |
| GATE-06 | Phase 13 | Complete |
| CARRY-01 | Phase 13 | Complete |
| CARRY-02 | Phase 15 | Complete |
| UCODE-01 | Phase 13 | Complete |
| UCODE-02 | Phase 13 | Complete |
| UCODE-03 | Phase 13 | Complete |
| API-08 | Phase 13 | Complete |
| CORE-07 | Phase 13 | Complete |
| RSP-06 | Phase 13 | Complete |
| RSP-07 | Phase 13 | Complete |
| RSP-08 | Phase 13 | Complete |
| AUD-04 | Phase 14 | Complete |
| AUD-05 | Phase 14 | Complete |
| VID-08 | Phase 15 | Complete |
| VID-09 | Phase 15 | Complete |
| VID-10 | Phase 15 | Complete |
| VER-07 | Phase 14 | Complete |
| VER-08 | Phase 15 | Complete |
| PERF-01 | Phase 14 | Complete |

**Coverage:** 22 v1.3 requirements; 22 mapped (Phase 13: 12, Phase 14: 4, Phase 15: 6); 0 unmapped; 0 mapped twice.
