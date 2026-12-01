# v1.3 lens: machine gaps to real queue/graphics/mixer microcode (RSP-to-RDP, RSP-to-AI)

2026-12-01. Static review only: nothing built, run or assembled. Labels: OBSERVED (code/doc read),
SOURCE (external primary), INFERENCE, UNKNOWN.
External pins: libdragon trunk `e356bf3f56f7afbf7e5246329562f145965cfdfc` (2026-09-14,
github.com/DragonMinded/libdragon; preview head `39d0d609` only listed). n64-systemtest
`196f5421173220eb2f63a7a99c64795dc0ea0698` (MIT, github.com/lemmy-64/n64-systemtest).
n64brew wiki: RSP Interface, RDP Interface, Audio Interface (live pages, read 2026-12-01).

## 1. Verdict

No registered profile can run libdragon rspq today. Code reading finds at least six hard stops on the
rspq/rdpq path; the first is hit at the first idle (BREAK does not advance SP_PC). v1.3 is therefore a
machine-semantics milestone with a corpus attached, not a corpus bring-up. Do it in order: queue
transport, then RDP stream, then mixer and triangles, behind new registered ids. First tracer: pinned
`rsp_queue` assembled with the project's pinned binutils, driven by an authored CPU guest, through two
flush/idle cycles. Do not scope "libdragon homebrew boots" (runtime, IPL3, ROM size) into v1.3. The
roadmap bundle does not fit three phases with the conditional VID-04 phase; drop or fold that phase.

## 2. Premise checks

| Premise | Status | Evidence |
|---|---|---|
| RSP-to-RDP path only needs a corpus | False | Section 3 gaps G1-G9 (OBSERVED + SOURCE) |
| XBUS is the path to build | False | XBUS DMEM fetch already exists (`core/t64_rdp.c`, `xbus-dmem-bounded` test); `src/rdpq/rdpq.c` states rdpq does not use XBUS and sends through RDRAM buffers |
| DPC registers are done (SYNTHESIS unverified item) | False | START/END/CURRENT/STATUS/counters and RSP c8-c15 access exist, but no pending pair and no incremental END after drain (G5) |
| Fetched RSP code can drive the RDP | Confirmed | All `t64_has_rdp_vi_profile` ids; `fetched-rsp-dp-fill` covers one idle START/END fill with SyncFull |
| A profile composes RSP, RDP and AI | Confirmed | `...rdp-vi-filter-v9-ai-v1`, four `...si-v1*`, four `...si-v2*`; depth only on `si-v2*` among them. RSP+RDP without AI: `rdp-vi-v2` to `filter-v9` |
| A direct RSP-to-AI path exists | False | RSP CP0 reaches only SP and DPC registers. Real route: RSP DMA to RDRAM, then CPU programs AI (also true of libdragon mixer + audio.c) |
| libdragon licence is per-file "to confirm" | Confirmed, resolvable | Root `LICENSE.md` is the Unlicense; the queue, rdpq and mixer ucode files and includes read carry author lines, no separate licence header. Opus/ULC/video ucode not reviewed: exclude |
| Corpus needs a libdragon GCC+newlib lane (v1.2 roadmap lens) | Probably false | `include/rsp.inc` encodes vector ops itself via `cop2`/`lwc2`/`.long` macros; pinned vanilla binutils 2.45 plus a C preprocessor and a small authored `regdef.h` should suffice (INFERENCE, untested) |
| AI is sufficient for the mixer | Mostly | Latching, queue, status, rate rule match libdragon's init values; interrupt-at-start missing (G10) |
| Expansion Pak is a cheap additive profile | Unproven | `warm_zero_source_sp_transfer` requires 4 MiB; sidecars and state-container bounds are sized/documented around 4 MiB |
| 3 phases hold paths + PERF-01 + EXP-01 + conditional VID-04/ACC-02 + carry-ins | Unlikely | G5 limit; see section 4 |

## 3. Machine status and gaps

### 3.1 Present (OBSERVED)
SP status with HALT/BROKE/single-step/INTR_BREAK/SIG0-7; read-to-set semaphore (nonzero write refused;
rspq does not use it); SP and RDP interrupts into MI, DP ack via MI mode 0x800; two-deep SP DMA with
skip/count, one 8-byte beat per RSP opportunity after 12 setup; deterministic 1:1 tick scheduler,
quantum 1, tick/sequence order; full RSP scalar set used by libdragon (LWU is unused: rsp.inc rejects
it), VU 0x00-0x15/0x1d/0x20-0x2d/0x30-0x37 and LWC2/SWC2 families; only VADD dual-issues (timing only).
RDP: fill (fill cycle only), TMEM loads, copy-cycle texrect, triangles 0x08-0x0f in 1/2-cycle,
combiner, blender, coverage, Z (new-id gated), syncs, FullSync. AI: two-deep DMA, DACRATE cadence.

### 3.2 Gaps, in the order a driven rspq would hit them
H = hangs or refuses on the stock path. All H items are OBSERVED in code plus libdragon source;
the failure itself is INFERENCE until the tracer runs.

| # | Sev | Gap | Detail |
|---|---|---|---|
| G1 | H | SP_PC stays on BREAK | `rsp_queue.inc` WaitNewInput does `break` then falls into `wakeup`; CPU resumes with SET_SIG_MORE+CLEAR_HALT only. Here it re-executes BREAK forever. Hardware: next instruction (n64-systemtest `op_break.rs`: nop, break gives PC 8; taken-branch delay-slot case gives the target) |
| G2 | H | RSP SP_STATUS write with bits 25-31 refused | `RSPQCmd_WriteStatus`/`TestWriteStatus` write the whole command word (top byte 0x06/0x08) and rely on unused bits being ignored. `t64_rsp_validate_status_command` masks 0x01ffffff; the RSP then stops issuing |
| G3 | H | SP DMA vs execution deadlocks | On a same-bank conflict neither the beat nor the instruction commits, so the next tick is identical. IMEM DMA conflicts with every fetch: overlay load (`DMAIn` into `_ovl_text_start`) stalls permanently (beats only slip through branch bubbles). DMEM async DMA followed by load/store does the same: mixer `DMAOutAsync` then `sqv` clear loop; rdpq async triangle send. `same_bank_conflict` tests pin one tick of this |
| G4 | H | DPC_END after drain refused | Condition `!busy && !start_valid && end > current` refuses. `rspq_init` writes START=END (which clears start_valid), then `RdpAppendBuffer` only bumps END. Hardware resumes incrementally (n64brew). The RSP retries the MTC0 forever |
| G5 | M | No DPC pending pair | START while busy is refused and works only by retry-until-idle; START_VALID/END_VALID do not model START/END pending |
| G6 | H | rdpq detach images refused | `rdpq_init` sets color image NULL as I8 at 0x00800000 (`RDPQ_VALIDATE_DETACH_ADDR`) and Z image at 0x00800000. RDP refuses non-RGBA16/32 color images and Z addresses beyond RDRAM, with sticky error |
| G7 | H (blocks) | RDP NoOp 0x00 refused | rdpq block recording pads static buffers with `0xC0000000` |
| G8 | H (triangles) | LDV element 4 refused | Default async triangle routine uses `ldv vhml.e2` (byte 4); profile allows LDV element 0/8 only |
| G9 | H (VADPCM) | LQV nonzero element refused | `VADPCM_Decompress` loads `pred1a.e1`..`pred1g.e7`. Raw PCM mixing path not seen to need it. (SQV element 8 appears only in the reference triangle routine, off by default) |
| G10 | H (features) | Rectangles outside fill/copy | FillRect needs fill cycle; TexRect needs copy cycle. rdpq standard mode (its default) draws 1/2-cycle rects and blits: refused |
| G11 | Wrong pixels | Copy-mode alpha compare ignored | `rdp.md` says copy path has no alpha compare; `rdpq_set_mode_copy(true)` relies on it: silently opaque |
| G12 | L-M | AI interrupt only on full-to-not-full | n64brew: interrupt at each DMA start, including from idle. audio.c polls enough to likely survive (INFERENCE) |
| G13 | L | Other divergences | set+clear status pair: hardware keeps prior value, here set wins; CPU SET_HALT on a running RSP refused (libdragon crash/snapshot, close paths); AI DACRATE/BITRATE zero on `audio_close` refused; RDP goes idle when drained (hardware stays busy until SyncFull); CI8/I8 render targets refused |
| G14 | UNKNOWN | Found only by running | VRCP/VRSQ use an authored formula, not qualified against hardware (affects triangle coefficients); RDP triangle range/W refusals are sticky; branch-in-delay-slot and JALR alias refusals; SOM bits ignored silently |

Not reviewed: libdragon CPU runtime needs (new IPL3/ELF boot, DFS, FPU, timers). The admitted ROM
limit is 0x00401000 and the boot asset is the pinned compat IPL3.

### 3.3 Timing and ordering the deterministic scheduler will expose
- Flush race: libdragon double-writes SP_STATUS around 10 CPU nops to cover mfc0-to-break. The RSP
  window looks like about 8 ticks, so 1:1 covers it (INFERENCE). Because the core is deterministic,
  one phase proves nothing: sweep CPU/RSP phase (0..N inserted nops) and require the same RAM result.
- CPU:RSP is 1:1 (hardware about 1.5:1). Keep the ratio; record it. Guest-time wait loops (200 ms)
  have slack.
- DMA arbitration is the one policy decision. Recommended: the beat commits and the conflicting
  instruction stalls one slot (deterministic, no deadlock); keep ACTIVE_IMEM_WRITE refusal. Hardware
  detail is UNKNOWN (n64brew warns of single-port hazards with no arbiter); label it software policy.
- Overlap of async DMA bytes with SU access, RDP row-per-tick writes and SyncFull ordering are
  further policy surfaces; test with protocol invariants, not tick counts.

## 4. Options, recommendation, requirements

| Option | For | Against |
|---|---|---|
| A. Pinned ucode + authored CPU driver (recommended) | Smallest; exercises real ucode; avoids CPU/boot/GCC risk | Driver restates the rspq.c init contract: transcription errors, narrower claim |
| B. Compile a full libdragon ROM | Real CPU side and libdragon's own tests (test_rspq/rdpq*) | GCC+newlib lane, new IPL3/ELF boot, unknown CPU gaps; stalls unattended. Defer to v1.4 |
| C. Authored microcode imitating rspq | Fully controlled | Fails the milestone premise; self-confirming |

Anti-patterns: tune the emulator until libdragon stops hanging; pin a first-run framebuffer or PCM
hash as expected; change `si-v2` behavior in place; register a new profile family per fix; patch the
ucode to avoid a refusal; any HLE shortcut (RSP-05).

### Identity, state, digests, ABI (follows Phase 10 precedent)
- G1-G12 all change behavior, so all are gated to new ids; `scripts/digest-sweep.py` proves old ids.
- Proposed family `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3[-e4k|-e16k|-s32k]`: descriptor 14,
  model 22, state 27 (digest domain `t64.state.si.27`), new `sp_model_version` and `rdp_work_policy`
  strings. State grows (DPC pending start/end; later rect render state). BREAK, status mask and
  NoOp need no new members but still change digests.
- Expansion Pak: separate `ntsc-cart-8m-...` ids after the family is stable (stem only if possible).
- No public struct or function change is needed. But `docs/spec/api.md` section 13 reads as: adding a
  profile id raises ABI minor (header constant, goldens, amendment row). Treat the first registration
  as ABI 1.1 and ship the W-8 1.0-header consumer in the same plan. The checker may not force this:
  settle it in planning, and batch ids so the minor moves once.
- Keep one family provisional until its behavior is complete, then freeze; write that rule down
  first, because section 13 says a registered id keeps its digests. A later RDP-feature change after
  freeze means `si-v4`.
- Each new tuple touches many predicates (`docs/spec/profile-membership-sites.txt`): add one
  capability predicate per policy, and register the family as a behavior-identical copy first.

### Expected results independent of the producer (G6)
Independent:
1. n64-systemtest hardware-derived vectors (MIT, per-file rows): BREAK PC, vector load/store elements,
   SP DMA. Deprecated upstream; do not substitute nemu64-test (D2 stop).
2. SGI guide and n64brew for register semantics (cite page; n64brew is community, not vendor).
3. Protocol contracts of the ucode: passthrough RDP words in the RDRAM buffer equal the literals the
   driver enqueued; signals, syncpoint ids and DP interrupt counts follow from the command list.
4. Hand-derived pixels for aligned fill rects; hand-derived PCM for unit/power-of-two volumes, step
   1.0 inputs (state the rounding bound where not exact).
5. Triangles: host-side second implementation (`rdpq_triangle_cpu`, as libdragon `test_rdpq_tri.c`
   compares) or rational arithmetic, with stated tolerance. Partly independent only (same authors).

Self-confirming: captured digests/frames/PCM; "ran without refusal" (liveness only); RDP buffer bytes
copied from the emulator; helpers shared with core; the divider formula tested against itself;
agreement with ares or parallel-rdp (not hardware truth); the assembler output checked only by running
it (hand-check a few encodings against the guide).

### Slices and requirements
| ID | Testable sentence | Evidence tier |
|---|---|---|
| UC-01 | Each pinned ucode and include has a rights row and hash, and a clean build reproduces identical IMEM/DMEM images with the pinned toolchain | build reproducibility |
| UC-02 | A static scan decodes every IMEM word of the three ucodes and lists each encoding the core refuses | authored check |
| UC-03 | On the new ids BREAK leaves SP_PC at the next instruction (including delay-slot cases) and RSP status writes ignore unused bits | hardware-derived vectors (BREAK); source-cited |
| UC-04 | A running RSP completes IMEM and DMEM DMA overlapped with fetch and load/store under the named arbitration policy, with exact final bytes | software policy, unit |
| UC-05 | Tracer: `rsp_queue` runs WriteStatus/Noop, idles, resumes on a second flush and sets the expected signals, over a phase sweep | composite fixture, contract-derived |
| UC-06 | DPC pending START/END and incremental END behave per the cited description, with state export/import round trip | source-cited unit |
| UC-07 | `rsp_rdpq` clears and fills a target in fill mode and raises exactly one DP interrupt per SyncFull; detach images and NoOp are accepted | hand-derived pixels |
| UC-08 | Mixer raw PCM output reaches AI packets with hand-derived samples, with AI start interrupts | hand-derived PCM, bounded |
| UC-09 | One RSP-assembled triangle path (flat, then shaded/textured) matches the independent reference within a stated tolerance | differential, labeled |
| UC-10 (stretch) | 1-cycle fill and texture rectangles; copy alpha compare | authored literals |
| UC-11 (stretch) | VADPCM decode; blocks and highpri paths | authored vectors |

Order and size (phases are suggestions; plans at most 4 tasks, about 45 min):
1. "Queue transport" (12-14 plans): UC-01/02 first, family registration copy + ABI 1.1, G1, G2, G3,
   tracer UC-05, then G4/G5. Take DEF-W1-01 only if an RDP body is already being re-sealed.
2. "Graphics and mixer" (12-15): G6, G7, UC-07, UC-08 (+G12), G8, UC-09. Freeze `si-v3` at close.
3. "Breadth and measurement" (8-12): PERF-01 on the new workloads, remaining carry-ins, then ONE of
   UC-10 or EXP-01. UC-11 and VID-04 defer; ACC-02 is covered by UC-03/vector rows inside phases 1-2.
Cut order if capacity runs out: UC-11, EXP-01, UC-10, UC-09 textured. Never cut UC-02/03/04/05.
Claim wording: "pinned libdragon microcode under an authored driver", not "libdragon software runs".

## 5. Risks, adversarial pass, first falsifier

First falsifier (about an hour, before requirements freeze, throwaway tree): preprocess and assemble
`rsp_queue.S`, `rsp_rdpq.S`, `rsp_mixer.S` with the pinned binutils and `rsp.ld`; run the UC-02 scan.
If assembly needs libdragon's toolchain, add a cached toolchain lane and re-size phase 1. If the scan
shows many more refusals than G8/G9, move RSP coverage ahead of the RDP work. Second check: a unit
case "IMEM DMA from a running RSP" and "break, resume" should fail today as predicted (G1, G3).

How this recommendation can fail:
- Gap list is static and incomplete; each fix exposes the next. Reserve about 20 percent of plans.
- The authored driver hides or invents behavior. Review it line by line against `rspq.c` at the pin,
  and have a reviewer who did not write the core fix derive the expected values.
- The DMA policy is chosen because it unblocks rspq. It can mask real races; keep it named, versioned
  and listed as unqualified.
- Unattended stalls: editing `fixtures/manifest.json` moves the owner-gated oracle hash (AUTONOMY
  lesson: run `harness.rdp-oracle-authority` at once; rebind is orchestrator work). Consider a separate
  corpus manifest. Gate growth (cold macOS 606 of 900 s, G4): assemble in a cached lane, keep gate
  fixtures small, give long tests COST. Network fetch of the corpus inside the gate: vendor the
  reviewed Unlicense files with provenance, or fetch build-only with hashes (decide in planning).
- Security/DevOps: corpus is build input only; no upstream scripts or Makefiles are executed.
- Profile-membership churn and pin refreshes dominate plan time if ids are added per fix.
- PERF risk (UNKNOWN): per-tick RSP events plus large mixer loops may make composite tests slow.

## 6. Owner decisions

No new owner stop is required for phases 1-3: Unlicense and MIT are on the allowlist.
- D5 (oracle): default unanswered, no VID-04 phase; hardware-derived public vectors instead.
- D4, D6, D7, D8: no effect on this lens; keep defaults.
- D2: unchanged; nemu64-test must not enter public lanes.

## 7. Unverified items for planning
- Assembly with vanilla binutils + clang/gcc preprocessor; `regdef.h` replacement; reproducibility.
- Exact `rsp_queue_t`/overlay header layout the driver must build; trunk vs preview differences.
- Whether n64-systemtest vectors cover status unused bits, DMA-during-execution, VRCP/VRSQ, and which
  files carry them (only `op_break.rs` and the vector-load header/test names were read).
- Hardware arbitration and timing of DMA versus execution.
- Whether any SOM bits rdpq sets in standard/fill modes are refused or silently ignored (G14).
- Mixer raw path refusals beyond G3; highpri switching under the scheduler.
- ABI minor rule for profile-only additions; state-container size limits for 8 MiB.
- `rsp-instructions.md`/`rsp-profile.md` text still describes DP registers as refused/unmodeled for the
  RSP functional profile only; confirm wording when composite behavior is documented.
