# Phase 15: rdpq command stream and close - Research

**Researched:** 2026-12-02
**Domain:** DPC transport semantics, one pinned RSP overlay driven by an authored guest, an independent triangle reference, one cold CI measurement, five carry-in closures
**Confidence:** MEDIUM (DPC, entry recipe, command set, CARRY-02 and GATE-05 are HIGH; the VID-10 arithmetic path is MEDIUM-LOW because a probable accumulator mismatch in the core was found, see C-1)

<user_constraints>
## User Constraints (from CONTEXT.md)

The locked text lives in `.planning/phases/15-rdpq-command-stream-and-close/15-CONTEXT.md`. The planner MUST read it in
full; it is 13 numbered decisions plus the plan table. Nothing here relaxes or reopens any of it. Decision titles,
verbatim:

1. Expectations first: how every expected value is derived before any run
2. VID-08: DPC pending START, incremental END after drain, busy status
3. VID-09: the authored guest, detached images, NoOp and the passthrough stream
4. Refusals: what is resolved, what is cut
5. VID-10: one RSP-assembled triangle, the reference and the cut
6. VER-08: claim wording, labels and limits
7. CARRY-02: the stale text, the three COST values, HR-01, HR-02, the security records
8. GATE-05: the cold gate-macos measurement of at most 750 s
9. ABI, profiles, state, provisional ids and pins
10. Plan budget, order and expectations-first rules (12 initial plans 15-01..15-12; 15-13 and 15-14 reserved `gap_closure`)
11. Milestone lifecycle that follows Phase 15
12. Host and gate rules
13. Owner stops (default: the software-only path)

### Claude's Discretion (verbatim)

Plan boundaries inside the order above, test, script and document file names not fixed here, the exact
fill colours, rectangle coordinates and target size (subject to the hand-derivation rule), the
vertex values of the triangle (subject to the model and its tolerance), the cut ticks the VID-08
state test selects (subject to the precondition rule), and the exact passthrough command set (every
pure-passthrough handler, named in the cases document).

### Deferred Ideas (OUT OF SCOPE, verbatim)

- VID-11: `rdpq` standard-mode (one and two cycle) rectangles and blits, and copy-mode alpha compare.
- Textured and Z-bearing RSP-assembled triangles; VID-04 and any RDP oracle (D5).
- Compressed-audio (VADPCM) mixing (AUD-06) and the SP DMA register read-back and 8 KiB AI carry.
- Runner state 27 import and a runner raw-capture route for non-Phase-8 profiles.
- A headless runner for unmodified libdragon-built ROMs (v1.4); any release or tag (D6).
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| VID-08 | DPC pending START, incremental END after drain, busy status follow the cited description and survive export and import | R-1 (cited semantics at a recorded oldid), R-2 (design on the two existing members), C-3, C-4, C-5 |
| VID-09 | The unmodified overlay accepts detached images and NoOp, emits a stream equal to authored literals, clears and fills to hand-derived pixels, one DP interrupt per SyncFull | R-3 (entry), R-4 (command set derived from the corpus), R-5 (hand pixels), C-6 to C-9 |
| VID-10 | One RSP-assembled triangle rendered and compared with an independent reference within a stated tolerance, else a regression pin | R-6 (the 28 rows by class), R-7 (model, hand rows, tolerance), C-1, C-2 |
| VER-08 | Claim wording, labels, limits | Section "Claim wording and labels"; C-10 |
| GATE-05 | Measured cold gate-macos at most 750 s | R-8 (measured step timings, projection, trim list in risk order) |
| CARRY-02 | Stale text, three COST values, HR-01, HR-02, two security records | R-9 (item-by-item against the tree: 3 of the 4 stale rows are already closed) |
</phase_requirements>

## Summary

Four findings change the plan more than the rest. (1) The pinned triangle routine consumes the multiply accumulator as
one 48-bit register (integer half read with VSAR raw 8, fractional half with raw 9). The core's guide-transcribed
multiply rules replace only ACC31..0 for VMUDN/VMUDM/VMUDH (and the accumulate forms keep ACC47..32), which is a
different register picture. Removing the 28 refusals is therefore not sufficient: the sign of the triangle normal, which
becomes the left/right flag, probably comes out of a stale ACC47..32. Hand arithmetic for the chosen triangle (R-7)
detects this before any run, so it belongs in plan 15-07's cases document and its fix is a family-gated change of
`rsp_decode_vector_multiply` in the same plan (C-1). (2) VID-08 fits the two existing members: `dpc_start`/`dpc_end`
become the pending, readable registers; `dpc_current`/`dpc_active_end` the running transfer; `dpc_pipe_open` is set at the
first accepted transfer and cleared when the fetched SyncFull completes. The source says a START write only latches and
the transfer begins with the next END write, which the core does not do today (R-1, R-2). (3) The command set of VID-09
is fully derivable from the corpus files (command ids and sizes, which are passthrough, which are rewritten), with four
traps: the core refuses NoOp and the detached colour image today, SetOtherModes re-emits a cached scissor, SetColorImage
emits an extra fill-colour word from a zero cache, and a SyncFull wedges the kernel unless the guest clears SP SIG1
between SyncFulls (R-3, R-4, C-6 to C-9). (4) GATE-05 has about 45 s of margin on a projection from a single warm sample
(515 s plus about 190 s); the ctest step is throughput-bound (sum of per-name seconds 1331 s over 4 slots equals the 335 s
wall), so every added name costs about a quarter of its hosted seconds in wall time, and the two cheapest earlier trims
were declined in the log because they edit closed qualifier inputs (R-8).

CARRY-02 is smaller than scoped: the facade header, the freeze-record sentence and the api.md controls sentence were
fixed by the ABI 1.1 amendment commit, and the "nine host.pump names" row is already recorded as accepted history. The
three COST values, HR-01, HR-02 and both security records are open (R-9).

**Primary recommendation:** write the VID-08 and VID-09 plans as scoped; move the multiply-accumulator reconciliation
into plan 15-07 as a first-class, cited-or-labelled family policy settled by hand arithmetic before the first run; set a
hosted-seconds ceiling of 60 s summed over all new names for the whole phase; treat the first hosted push after 15-04 as
the budget decision point.

## Contradictions and corrections (read before planning)

| # | Statement in an input | Finding | Consequence |
|---|---|---|---|
| C-1 | ROADMAP/CONTEXT frame VID-10 as "retire 28 refusals, then compare". | Accepted multiply opcodes feeding the triangle use accumulator rules that probably differ from hardware (see R-6, R-7). The core rows are transcribed from the vendor guide (`docs/spec/rsp-instructions.md:134`: `Signed×signed product. Replace ACC31..0 with product[31:16] || 0^16; preserve ACC47..32`). The cited secondary text says to treat the accumulator as one 48-bit register [CITED: n64brew Reality Signal Processor/CPU Core oldid 5539, section Accumulator]. | Plan 15-07 gets a family-gated accumulator rule (one predicate, `rsp_decode_vector_multiply` only), labelled software policy, settled by hand arithmetic before any run. Without it the first VID-10 run is likely RED and consumes a reserved fix slot. |
| C-2 | CONTEXT decision 4 says refusals are VMOV/VRCP/VSAR/LDV rows. | True for the 28 rows (10 VMOV, 9 VRCP-family, 8 VSAR, 1 LDV, [VERIFIED: `docs/spec/rsp-corpus-refusals.tsv:34-61`]). But only the divider decode rejects destination > 7; VMOV decode requires `rd <= 7` (separate site); the accumulator rows 80 and 81 of the TSV are RESEARCH rows with no refusal. | Three decode sites change (divider, VMOV, vector memory LDV) plus the VSAR element map; nothing else. |
| C-3 | CONTEXT decision 2: "START write while busy latches as pending". | The cited source goes further: a START write ALWAYS latches (START_PENDING) and no transfer begins until DPC_END is written; today the core sets `dpc_current = value` immediately and refuses while busy (`core/t64_rdp.c`, `case T64_DP_START:` refuses with `if (rdp->busy \|\| ...`). | The family rule is "START latches; the next END starts it (idle) or marks END_PENDING (running)". Plan 15-01 rows must include START-then-END on an idle RDP. |
| C-4 | `docs/spec` and TSV call DPC bit 6 BUSY. | The cited page labels bit 6 CMD_BUSY ("1 while the RDP is processing a command") and puts "stays set until SYNC_FULL" on PIPE_BUSY (bit 5) in the table, while its prose block called BUSY says the generic busy bit stays on until a SyncFull. The pinned kernel's own constant names bit 6 `DP_STATUS_BUSY` [VERIFIED: corpus `src/include/rsp.inc:1443`, the status-bit constant named busy is bit 6 (value `1<<6`); paraphrased, no upstream text is reproduced]. | Policy: on the family bits 5 and 6 both stay set from the first accepted transfer until the SyncFull completes; label it a reconciliation of a self-inconsistent secondary page plus the kernel's use. A guest must never wait on bit 6 before a SyncFull (it would hang by design). |
| C-5 | CONTEXT says `dpc_status_value` exists; plan rows speak of "BUSY drops when words drain". | `dpc_status_value` ignores `fence_pending` and `dpc_pipe_open` today; BUSY drops in `finish_if_idle` (`next >= rdp->dpc_end && !rdp->render_active && !rdp->fence_pending ...`). | Both functions are sealed bodies: expect two seal-refresh commits only if the plan touches them in separate behaviour commits; otherwise one isolated refresh. |
| C-6 | CONTEXT decision 3 names "detached images" as an overlay feature. | The detach address `0x00800000` and "format I, 8-bit" are not in the 14 corpus files; they are an authored or CPU-side convention. The core already accepts a detached Z image on the family (`T64_RDP_DETACHED_Z_IMAGE_ADDRESS`, `0x00800000`, `core/t64_rdp.c:473-485`) and refuses every colour image except format 0 with size 2 (or 3 with the blender profile) (`core/t64_rdp.c:495-510`). | Plan 15-02 widens the colour-image acceptance on the family for the detached descriptor only; label software policy. |
| C-7 | VID-09: "accepts RDP NoOp". | `supported_opcode` (`core/t64_rdp.c:382`) lists no opcode 0x00; NoOp is refused. The overlay's passthrough id 0xC0 reaches the RDP as opcode 0x00 because the RDP opcode field is six bits (command byte & 0x3F). | NoOp acceptance is family-gated and new (15-02). |
| C-8 | The overlay SetOtherModes is "mostly passthrough". | It re-emits the cached scissor after the other-modes word (cache starts as detached-zero). A guest that sends a passthrough SetScissor BEFORE SetOtherModes gets a (0,0)-(0,0) scissor emitted afterwards. | Authored order: SetOtherModes first, then the overlay scissor command (id 0xD2) or a passthrough SetScissor after it. The literal stream records the extra word. |
| C-9 | A passthrough stream equals the authored literals. | SetColorImage (0xFF) emits an additional fill-colour word derived from a zero cache, and the SetFillColor path (0xD6) emits RGBA5551 doubled into both halves. | The literal file contains exactly the words the overlay emits, derived by hand from the corpus text (R-4), not from a run. |
| C-10 | VER-08 wording. | The two RESEARCH rows (VSAR mapping, VMOV accumulator) of the TSV carry "to be settled from the vendor RSP guide"; the guide is never fetched. | They close as "cited secondary text plus labelled software policy, checked by hand arithmetic and by the independent triangle comparison" (CONTEXT O-2 default); never as a hardware claim. |

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| DPC START/END/CURRENT/status registers | Core device model (`core/t64_rdp.c`) | State/digest (`t64_state.c`, `t64_digest.c`) | Register semantics are device behaviour; members already hashed and imported |
| Command fetch bound and SyncFull completion | Core scheduler event of the RDP | MI interrupt line | The fence sets MI pending 0x20 at completion (`core/t64_rdp.c` event) |
| Overlay entry, DMEM buffer, flush | Authored guest (assembler) | Pinned kernel microcode | The guest plays the CPU-side runtime; the kernel runs unmodified |
| Command stream correctness | Pinned overlay microcode | Authored literal expectations | Literals derived by hand are the oracle |
| Triangle expectation | Authored Python model (stdlib, no core code) | `docs/spec/rdp.md` cited layout | Independence rule of decision 5 |
| Pixel judgement | Authored judge script reading raw RDRAM capture | Hand tables | No digest as a reference |
| Hosted timing | CI workflow (read only) | `scripts/ci-review.sh` log rows | Limits never widened |

## Standard Stack

No external package is installed in this phase.

### Core
| Tool | Version | Purpose | Why Standard |
|------|---------|---------|--------------|
| Python standard library (`python3 -I -B`) | 3.15.2 locally [VERIFIED: `python3 --version`] | Models, judges, checkers | Pattern of `fixtures/qmix/qmix_model.py` and `fixtures/qtrace/qtrace_oracle.py` |
| POSIX sh scripts | repo | builders, guards | `scripts/build-qmix-fixture.sh` is the copy source |
| CMake 4.4.3 locally, Ninja 1.13.2 [VERIFIED: `cmake --version`, `ninja --version`]; hosted macOS cmake 4.5.0 per LOG F-137 | gate preset | registration with COST/TIMEOUT | existing |
| `gh` 2.101.0 [VERIFIED: `gh --version`] | read job timings | GATE-05 evidence | AUTONOMY rule |
| Pinned Binutils (mips64-elf) under `build/tools/install/bin` | assemble authored guests | existing recipe | UCODE-02 |

### Alternatives Considered
| Instead of | Could Use | Tradeoff |
|------------|-----------|----------|
| Authored rational model | Any emulator or renderer reference | Forbidden by decision 5 (D5 not granted) |
| New state members for a separate START latch | The two existing members re-purposed (R-2) | A third member is another state version, new ids and an ABI edit: stop condition of decision 2 |

**Installation:** none. **Version verification:** not applicable (no registry package).

## Package Legitimacy Audit

No external packages are installed in this phase, so the audit is empty by design.

| Package | Registry | Age | Downloads | Source Repo | Verdict | Disposition |
|---------|----------|-----|-----------|-------------|---------|-------------|
| (none) | - | - | - | - | - | - |

**Packages removed due to [SLOP] verdict:** none. **Packages flagged [SUS]:** none.

## Architecture Patterns

### System Architecture Diagram

```
authored guest ROM (assembler, runs on the VR4300 model)
   | writes overlay table + id map + header, kicks flush (double SP_STATUS write, >=10 nops)
   v
SP DMEM command buffer --> pinned queue kernel (RSP, unmodified)
   |  command byte >> 4 -> id-map -> overlay load (data then text DMA) -> command table
   |  nibbles C..F all map to the rdpq overlay; command base index 0x180 (= 0xC0 * 2)
   v
rdpq overlay handlers
   |-- passthrough (copy 8/16 bytes) --\
   |-- rewritten (SetColorImage, SetOtherModes, SetFillColor32, ...) --+--> RDP staging buffer in DMEM
   |-- triangle: 0xDF x3 (vertex slots) then 0xDE -> RDPQ_Triangle_Send_Async  (28 refused words)
   v
kernel RdpSetBuffer / RdpAppendBuffer  --> DMA staging to RDRAM RDP buffer
   |  DPC writes: START(+END) for a new buffer, END only to append (incremental)
   v
DPC model (core)  START latch -> pending; END -> transfer; CURRENT advances; SyncFull -> fence
   |  fetch -> apply_pending_command -> fill rows / triangle rows -> RDRAM colour image
   v
SyncFull completion -> MI pending 0x20 (DP interrupt) -> guest handler / polled evidence
judge: authored literals (stream), hand pixels (fill), rational model (triangle) vs raw RDRAM capture
```

### Recommended Project Structure
```
fixtures/qrdpq/      rdpq guest (.S, layout .inc), expected json, judge, model, literal stream (copy of the qmix pattern)
fixtures/qtri/       triangle guest, model, tolerance document, expected json, judge (trailing block, cuttable)
core/tests/          test_dpc_family.c, test_rdp_detached.c, test_rdpq_observer.c, test_tri_observer.c (patterns: test_qmix_observer.c)
docs/spec/           rdp.md (new family section, no edit of earlier text), rsp-instructions.md (family rows), corpus-refusals.tsv
scripts/             build-qrdpq-fixture.sh (copy of build-qmix-fixture.sh), preflight rows
```

### Pattern 1: Family-gated behaviour, one predicate per policy
**What:** add `t64_has_<policy>_policy(machine)` testing the exact 14/22/27 tuple, next to `t64_has_ai_start_interrupt_policy` in `core/t64_internal.h` (predicates block, lines ~1423-1500). No `core/include` edit, no new id.
**When:** every behaviour in this phase (DPC latch, detached image, NoOp, destination bits, VSAR map, LDV element, accumulator rule).
**Name hygiene:** keep new identifier words clear of microcode/task/signature words in `core/t64_rsp.c`/`core/t64_sp.c` (identifier-word rule of `scripts/check-rsp-no-hle.py`).

### Pattern 2: expectations-first, then RED, then behaviour, then isolated seal refresh
Task 1 commits the cases document and literals with no run; task 2 commits failing tests (RED on the family, unchanged on legacy ids); task 3 the behaviour; task 4 the isolated seal-refresh commit, digest sweep (0 differences on shared lines), mutants in a throwaway worktree, pins, preflight. `[VERIFIED: 15-CONTEXT.md decision 10]`.

### Anti-Patterns to Avoid
- **A guest that reads a colour, address or count from the emulator** (self-confirming); all guest values authored.
- **Waiting on DPC bit 6 before SyncFull** (C-4): hang by design.
- **Sending a passthrough SetScissor before SetOtherModes** (C-8).
- **Two SyncFulls without clearing SP SIG1** between them: the second never completes (R-4).
- **Editing a closed qualifier input** to land HR-02 (O-8): use a written disposition.

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Overlay setup, flush, syncpoint wait | A new design | Phase 13/14 guest code in `fixtures/qtrace/qtrace.S` and `fixtures/qmix/qmix.S` | Proven against the same kernel |
| Fixture build, identity, manifest rows | New builder | Copy `scripts/build-qmix-fixture.sh`; append rows after the 69 existing | `harness.rdp-oracle-authority` pins the first 43 rows |
| Static refusal accounting | Own scan | `scripts/ucode-scan.py --ledger` | Open plus cut rows must equal the probe's refusals |
| Digest compatibility proof | Ad hoc diff | `scripts/digest-sweep.py` | 0 differences on shared lines |
| Mutant runs | Hand edits in the tree | `scripts/p10-mutants.py` in a throwaway worktree | Decision 12 load rule |
| Plan caps | Counting by hand | `scripts/lint-plans.py` and `scripts/preflight.sh` | GATE-06 |

**Key insight:** every expected number comes from hand arithmetic or the model, and every mechanism already has a Phase 13/14 pattern. The only genuinely new design is the DPC latch and the accumulator rule.

## Runtime State Inventory

Not a rename/refactor/migration phase: omitted. The one state-adjacent item is that `dpc_active_end` and `dpc_pipe_open` already exist in state 27 (hashed, exported, imported, reset), so no importer layout change; only the importer's acceptance rule for a detached colour descriptor widens (R-2, C-6).

## R-1: DPC semantics (O-1), cited at a recorded revision

Source read once, saved under the ignored research directory (no tracked bytes): n64brew page "Reality Display Processor/Interface", **oldid 5765** (revision timestamp 2026-01-08T19:44:28Z), `page.wikitext` SHA-256 `b401db1798f625f41f94c8af7ae381dad265dc04bb002d9e6fda4b854d251678`; the API JSON envelope hashes `a4a340913f7e5289b40250b6e0e6b4a4f395f291b4e2bc23e89d71df3440376e`. Secondary text: wording is paraphrased here and every rule stays labelled cited (secondary). The CPU Core page, **oldid 5539** (2025-02-01T17:40:04Z), SHA-256 `8c6077ce7e936dd98373fb9f62a40b4c0a08588e2f204e1b945adc9a0be7c594`, API envelope `9a072f90a6d228eb1d22f850a6ca570d3dd622dba531bc1ac658ce86263e0c8b`. Both pages were readable; the vendor guide was not fetched. [CITED: n64brew.dev, the two oldids above]

Rules distilled (paraphrase), with the planned test row for each:

| Rule | Row for the cases document | Tag |
|---|---|---|
| A START write latches the address and sets START_PENDING; no transfer begins until END is written. A START written while another is pending replaces the pending value (racy). | START alone: START_PENDING=1, CURRENT unchanged, no fetch. START twice: second value wins. | cited (secondary) |
| An END write with START_PENDING=0 is an incremental transfer: the transfer continues from the last end to the new end, whether it is running or already finished. | idle after drain, END write extends; CURRENT advances; commands fetched | cited (secondary) |
| END with START_PENDING=1 and no transfer running starts the new transfer (START to END) and clears START_PENDING; with a transfer running it sets END_PENDING, later END writes update the pending end, the transfer starts when the current one finishes. | idle START+END; busy START+END -> END_PENDING, starts at drain | cited (secondary) |
| START equal to END is a legal zero-byte transfer that can be extended. | START==END then END+8n | cited (secondary) |
| CURRENT reads the address after the last command transferred. | read between rows | cited (secondary) |
| PIPE_BUSY (status bit 5) goes high when a transfer starts and stays high until a SyncFull runs; the prose BUSY block says the same for the generic busy bit; CMD_BUSY (bit 6) is "1 while processing a command". | C-4 policy: bits 5 and 6 stay set until SyncFull completes | cited, reconciled (software policy) |
| Freeze pauses the transfer but START/END writes still update pending bits; flush terminates transfers. | existing behaviour; unchanged | cited (secondary) |
| Do not start a transfer or process commands while a SyncFull runs (hardware-bug note). | guest never writes END during SyncFull; the pinned kernel enforces it by skipping the END write when its SyncFull flag is set [VERIFIED: corpus `rsp_rdpq_tri.inc` lines 522-533: a byte-flag test on the SyncFull-ongoing byte branches over the single write to the DPC end register] | cited + corpus |

Current core behaviour to retire only on the family [VERIFIED: `core/t64_rdp.c` `case T64_DP_START:` and `case T64_DP_END:` of `t64_rdp_write_register`]: START `if (rdp->busy || (value & UINT32_C(7)) != 0u || ...) return T64_STATUS_BUS_DEVICE_REFUSED;` then `rdp->dpc_current = value;`. END refuses `(!rdp->busy && !rdp->dpc_start_valid && value > rdp->dpc_current)`; `finish_if_idle` clears `dpc_start_valid` and `dpc_end_valid` at drain, which is why an END after drain is refused today.

## R-2: VID-08 design on the existing state members (no new member)

[VERIFIED: `core/t64_internal.h:742` `dpc_active_end` and `:837` `dpc_pipe_open`, both commented "Phase 15 owns the behavior"; `core/t64_state.c` ~1704-1889 and `core/t64_digest.c` ~649-793 hash, export, import and reset both.]

Recommended mapping (family only, one predicate `t64_has_dpc_latch_policy`):

| Register/field | Family meaning | Legacy meaning (unchanged on earlier ids) |
|---|---|---|
| `dpc_start`, `dpc_start_valid` | pending START latch (read back as START; START_PENDING = `dpc_start_valid` while no transfer consumed it) | immediate START |
| `dpc_end` | the end the guest last wrote (readable END); with a pending transfer it is the pending end | the end |
| `dpc_current` | running read pointer | same |
| `dpc_active_end` | end of the running transfer (the fetch bound); equals the last accepted END while no transfer is pending | 0 |
| `dpc_pipe_open` | set at the first accepted transfer, cleared at SyncFull completion; drives bits 5 and 6 | false |

The fetch bound at every site that today reads `dpc_end` must go through one family-gated accessor returning `dpc_active_end` on the family and `dpc_end` otherwise (the fetch-end sites: `command_span_valid`, `apply_pending_command`, `handle_row`, `finish_if_idle`, `t64_rdp_event`, `schedule_next_committed` consumers). That is the main sealed-body surface of 15-01 (`core/t64_rdp.c` seals: `dpc_status_value`, `finish_if_idle`, `handle_row`, `t64_rdp_event`, `t64_rdp_read_register`, `t64_rdp_write_register`, `apply_pending_command`, `command_span_valid`, `schedule_next_committed`).

Decision rule for a stop: if the cases rows cannot be met with these five fields (for example an END_PENDING bit distinct from START_PENDING after a START-while-running followed by END), stop the plan: that would need a sixth member (another state version). The table above covers END_PENDING as "pending valid and running": a computed bit, no storage. [ASSUMED: that all rows of R-1 are expressible without a stored END_PENDING; confirm in 15-01 task 1 by writing the rows first.]

Export/import cut classes the test must assert as preconditions (decision 2): (i) a pending START latched while running, (ii) a drained-but-open pipe (`dpc_pipe_open` true, nothing running), (iii) a non-zero running `dpc_active_end`; a doctored blob with one DPC field refused or digesting differently. Importer: the runner import stays state 25 only (limit stays written in `docs/spec/state-container.md`).

## R-3: How the rdpq overlay is entered from the kernel

[VERIFIED: corpus `src/include/rsp_queue.inc` lines 455-520, paraphrased] Dispatch: the top nibble of the command word selects an id-map byte; the command byte times 2 (mask 0x1FE) is the command-table index; the overlay command base (header offset 14) is subtracted; if the mapped overlay is not the current one it is loaded first. The overlay header (lines 87-104) is, in order: state start (half), state size (half), state RDRAM address (word), text RDRAM address (word), text size (half), command base (half); the original runtime filled them from the CPU side, so the authored guest fills them (O-7, label authored). The command base for command byte 0xC0 is `0xC0 * 2 = 0x180`. Overlay load on first use: save the outgoing state, DMA the data segment named by `RSPQ_OVERLAY_TABLE[ovl_index]`, then the text segment named by header offsets 8/10.

Linked DMEM addresses of the rdpq build (from the ELF symbol table via the pinned `mips64-elf-nm`, names and values only): `RSPQ_OVERLAY_TABLE` 0x008, `RSPQ_OVERLAY_IDMAP` 0x048, `RDPQ_MODE` 0x0a0, `RDPQ_OTHER_MODES` 0x0b8, `RDPQ_SCISSOR_RECT` 0x0c0, `RDPQ_CURRENT` 0x0d0, `RDPQ_SENTINEL` 0x0d4, `RDPQ_FILL_COLOR` 0x0d8, `RDPQ_TARGET_BITDEPTH` 0x0dc, `RDPQ_SYNCFULL_ONGOING` 0x0dd, `RSPQ_CURRENT_OVL` 0x0e4, `RSPQ_DMEM_BUFFER` 0x0e8, overlay header 0x200, command table 0x210, `RDPQ_SYNCFULL` 0x2c0, `RDPQ_TRI_DATA0/1/2` 0x390/0x3b0/0x3d0, `RDPQ_CMD_STAGING` 0x450. Built segment sizes: data 1096 bytes, text 3768 bytes (files under the ignored `build/fixtures/ucode/` tree). The id-map must map nibbles 0xC, 0xD, 0xE and 0xF to the rdpq overlay index (the command table spans 0xC0..0xFF). The guest reuses the Phase 13/14 setup (flush = two SP_STATUS writes with at least 10 nops between; syncpoint wait; the overlay table word packing as the qmix guest writes it), not a new design.

Kernel DPC interface: internal commands 0x09 (RdpWaitIdle), 0x0A (RdpSetBuffer, 12 bytes), 0x0B (RdpAppendBuffer, 4 bytes) [VERIFIED: corpus `rsp_queue.inc` internal command table, ids 0x09, 0x0A (12 bytes) and 0x0B (4 bytes)]. The overlay triangle path appends with `RSPQCmd_RdpAppendBuffer` after the DMA drains. SetBuffer writes START (and END); Append writes END only: this is the incremental case that VID-08 must support.

## R-4: The VID-09 command set is derivable from the corpus (answer to question c)

Yes. Command ids and sizes below are read from the overlay header table (id in hex, size in bytes) [VERIFIED: corpus `src/src/rdpq/rsp_rdpq.S:15-82`, numbers only]:

| Need | Overlay command id (bytes) | Behaviour | Source of expectation |
|---|---|---|---|
| NoOp | 0xC0 (8) | passthrough; RDP sees opcode 0x00 (six-bit field) | literal word |
| Triangle data / triangle | 0xDF (28), 0xDE (4) | assembled by the triangle routine | R-7 |
| Scissor, exclusive-bound | 0xD2 (8) | rewritten; also cached | hand arithmetic |
| Set fill colour 32-bit | 0xD6 (8) | rewritten to RGBA5551 doubled in both halves | hand arithmetic |
| SyncFull | 0xE9 (8) | dedicated handler; sets a SyncFull-ongoing flag; waits on SIG1 | R-4 trap list |
| Other modes | 0xEF (8) | rewritten; re-emits cached scissor (C-8) | hand arithmetic |
| Passthrough 8-byte set: SyncLoad 0xE6, SyncPipe 0xE7, SyncTile 0xE8, SetKeyGB 0xEA, SetKeyR 0xEB, SetConvert 0xEC, SetScissor 0xED, SetPrimDepth 0xEE, LoadTLUT 0xF0, SetTileSize 0xF2, LoadBlock 0xF3, LoadTile 0xF4, SetTile 0xF5, **FillRect 0xF6**, **SetFillColor 0xF7**, SetFogColor 0xF8, SetBlendColor 0xF9, SetEnvColor 0xFB, SetCombine 0xFC | copy through | literal words |
| Passthrough 16-byte: TexRect 0xE4, TexRectFlip 0xE5 | copy | out of scope (VID-11) |
| Set prim colour | 0xFA (8) | rewritten (caches) | hand arithmetic |
| Image commands | 0xFD, 0xFE, 0xFF (8) | fixup handler; 0xFF also emits an extra fill word (C-9) | hand arithmetic |
| Passthrough triangles | 0xC8..0xCF (32..176) | pass through; unaffected by the cut | literal words |

Detached images (C-6): the colour/Z detach descriptor is guest-authored (address 0x00800000, colour format I 8-bit); the overlay forwards it through the image fixup path. The qmix-style guest sends it first. SyncFull traps [VERIFIED: `RDPQ_SYNCFULL_ONGOING` byte at DMEM 0x0dd; the `rsp_rdpq_tri.inc` check quoted in R-1]: the guest must clear SP SIG1 between two SyncFulls; the kernel RdpWait spins on DPC status bit 6 (C-4), so the family rule "bit 6 stays set until SyncFull completion" plus the DPC interrupt at completion (MI pending 0x20 from `t64_rdp_event`) is what ends the wait. Exactly one DP interrupt per SyncFull: the core sets MI pending 0x20 at fence completion once per fence [ASSUMED: from the event branch read earlier in this research (A7); re-read in 15-02 task 1].

Fill/clear plan (hand-derivable): SetColorImage (RGBA16, width 32, address inside RDRAM, 2-byte aligned) -> SetOtherModes with fill-cycle bits `((other_modes >> 52) & 3) == 3` -> SetScissor (larger than the rect so the policy of `fill_bounds` is not the edge under test; the fill policy treats the scissor low bound inclusive) -> SetFillColor32 clear (0x00000000 gives word 0) -> FillRect over the whole image -> SetFillColor32 fill (for example 0xFF0000FF gives RGBA5551 0xF801, doubled word 0xF801F801: `r>>3=31<<11=0xF800`, `a>=128 -> 1`) -> FillRect inner rectangle -> SyncFull -> clear SIG1 -> SyncFull. Expected pixels: clear value everywhere outside, fill value inside the inclusive rectangle `x in [xh>>2, xl>>2]`, `y in [yh>>2, yl>>2]` (policy of `fill_bounds`, `core/t64_rdp.c:196-224`), so a 16x16 rectangle at (8,8) encodes `xl=yl=23<<2=0x5C`, `xh=yh=8<<2=0x20`: 256 inner pixels, 1024-256 outer for a 32x32 target. Values chosen by the planner are free (Claude's Discretion) but must be derived this way in the cases document.

## R-5/R-6: The 28 triangle refusals, by exact word (answer to question b)

[VERIFIED: `docs/spec/rsp-corpus-refusals.tsv:34-61`, quoted fields: `rdpq	0xb08	RDPQ_Triangle_Send_Async	VMOV	destination=8	VID-10	15	open	P15-B ...`] Disassembly of the same words with the throwaway decoder (mnemonic and field names only) agrees with the row classes:

| Class | Count | Offsets (text) | What each needs | Plan |
|---|---|---|---|---|
| VMOV destination field 8..15 | 10 | 0xb08 (8), 0xb10 (10), 0xba4 (15), 0xbac (15), 0xe10 (14), 0xe18 (14), 0xe20 (9), 0xe28 (8), 0xe30 (11), 0xe38 (10) | the page says the destination field is five bits, high bits ignored, lane = field bits 2..0 [CITED: oldid 5539, section on single-lane instructions]; core decode requires `rd <= 7` | 15-06 |
| VRCP-family destination 8..15 | 9 (VRCPH x5: 0xb60, 0xb70, 0xb80, 0xb8c, 0xb9c; VRCPL x1: 0xb68; VRCP x3: 0xb78, 0xb88, 0xb94) | as listed | same mapping; core decode rejects destination > 7 (`rsp_decode_divider`, `core/t64_rsp.c` ~776-800); documentation row `docs/spec/rsp-instructions.md:53` "Raw e=1 and de>7 refuse" is the family-gated change | 15-06 |
| LDV element 4 | 1 | 0xb4c | the load fits (8 bytes from byte 4 end at byte 11, no wrap); the page says wider loads overflow into following lanes [CITED: oldid 5539, scalar loads section]; core `rsp_plan_vector_memory` refuses the element | 15-06 |
| VSAR raw element 8, 9 | 8 | 0xb40 (raw 8), 0xb48 (9), 0xc6c (9), 0xc74 (8), 0xd54 (9), 0xd5c (8), 0xd74 (9), 0xd7c (8); the pinned include's own constants give raw 8, 9 and 10 as the high, middle and low accumulator slices [VERIFIED: corpus `rsp.inc:888-890`, three constants valued 0x8, 0x9, 0xA, paraphrased] | core handles elements 0,1,2 only (`rsp_decode_vector_multiply` ~890-925) and writes the source register into the accumulator slice for those; map raw 8/9/10 to the three slices and **do not write the accumulator** for raw reads (the instruction reads) | 15-07 |

Cross-check by hand that VMOV has no accumulator consumer on the triangle path [VERIFIED: decode of the built text segment with the throwaway decoder: the VMOVs at 0xb08 and 0xb10 precede the first multiply chain at about 0xb2c, and the VMOVs at 0xe10 to 0xe38 follow the last VSAR at 0xd7c]. No VSAR reads a slice that only a VMOV wrote, so the TSV row "VMOV accumulator behaviour" closes as "no effect on the pinned path; keep the core's rule on the family" (policy, labelled).

The REGISTER row `rdpq 0xd1c DPC END write` closes with VID-08 (the path writes END only when SyncFull is not ongoing). Rows 73 (DPC END), 80 (VSAR RESEARCH) and 81 (VMOV RESEARCH) change status in the same commits as the behaviours that retire them (ledger rule).

### Accumulator reconciliation (C-1), the hand check that belongs before any run

The routine reads the product sums with VSAR 8 (integer half) and 9 (fraction half) after VMUDH/VMADH or VMUDN/VMADH chains (offsets 0x0b2c to 0x0b44 for the normal, 0x0d44 to 0x0d7c for the attribute derivatives). The pinned comments name the two halves integer and fraction. Hand test for the proposed triangle (R-7), NZ = `mx*hy - hx*my` in lane 0 with M=(-32,16), H=(0,32) in quarter-pixel units:

- 32-bit sum S = (-32)(32) - (0)(16) = -1024 = 0xFFFFFC00.
- Single 48-bit register picture (S shifted left 16): HI = 0xFFFF, MD = 0xFC00, LO = 0. `vnz_i` = HI = -1, negative: the routine's sign test (`slt t1, t1, zero`) gives 1, then `xori t1, 1` gives 0: the left flag is 0, consistent with geometry (major edge on the right).
- Core rule as written (VMUDH replaces ACC31..0 with `product[31:16] || 0^16`, keeps ACC47..32; VMADH likewise [VERIFIED: `docs/spec/rsp-instructions.md:134` quoted in C-1 and the lane-7 literal at `core/tests/test_rsp_multiply.c` `vmudh_accumulator`: `UINT64_C(0x0000c0000000)`]): MD receives the product's upper half (0xFFFF), HI keeps whatever an earlier operation left. The value read as `vnz_i` is stale: the sign, the left flag and the culling decision are not determined by the arithmetic.

Therefore: family policy, labelled software policy and cited (secondary): "each multiply replaces the full 48-bit lane (VMUDL/VMUDM/VMUDN/VMUDH) and the accumulate forms add into the full 48 bits", with the replace values `P` for VMUDN/VMUDL/VMUDM (sign-extended 32-bit product, shifted per variant) and `P << 16` for VMUDH/VMADH. [ASSUMED: the exact per-variant shifts follow the common 48-bit description from training; confirm each against the two sources the plan is allowed to use (the cited page and the microcode's own consumption pattern, derived by hand for each chain) in 15-07 task 1; where silent, label the row software policy.] The legacy ids keep the old rule byte for byte (digest sweep).

## R-7: Triangle model, hand rows and tolerance (O-3)

Layout facts [VERIFIED: `docs/spec/rdp.md:236-243`]: edge-only packet is 4 words; opcode 0x08 renders on the v3 raster, 0x0c (shade) too, 0x0a/0x0e at v4; Z-bearing variants refuse; raster policy: 16 samples at offsets 1/8, 3/8, 5/8, 7/8; Y coverage half-open `[YH,YL)`; horizontal left-inclusive, right-exclusive; a pixel is written if at least one sample is covered; shade/edge fields are signed 32-bit Q16 (policy). Needs one-cycle mode and a latched SetCombine (rdp.md line 317-318 on the combiner profile). The prim colour packs with `rgba5551` (top five bits of each colour channel, alpha bit at >= 128) [VERIFIED: `core/t64_rdp_raster.c:393-401`].

Proposed vertices, quarter-pixel signed 13.2: A=(32,0), B=(0,16), C=(32,32) (pixels (8,0), (0,4), (8,8)). Hand-derived edge words in the model's own layout (re-derive from the cited layout in 15-08 task 1; the words below are the sketch):

- Sorted by Y: V1=A, V2=B, V3=C; H=V3-V1=(0,32); M=V2-V1=(-32,16); L=V3-V2=(32,16). NZ = -1024 < 0, so lft = 0 (major edge right).
- W0 = 0x0800002000100000 (opcode 0x08, lft 0, YL=32, YM=16, YH=0 quarter pixels).
- W1: XL = X2 = 0 and DxLDy = +2.0 -> 0x0000000000020000.
- W2: XH = 8.0, DxHDy = 0 -> 0x0008000000000000.
- W3: XM = 8.0, DxMDy = -2.0 -> 0x00080000FFFE0000.

Written pixels (any of 16 samples covered), derived by hand from the sample rule for an 8x8 block at the target origin. The left bound at sample height sy is `8 - 2*sy` for rows 0..3 and `2*(sy-4)` for rows 4..7; the right bound is x=8 exclusive.

| Row | Written x | Interior (all 16 samples) |
|---|---|---|
| 0 | 6,7 | none |
| 1 | 4..7 | 6,7 |
| 2 | 2..7 | 4..7 |
| 3 | 0..7 | 2..7 |
| 4 | 0..7 | 2..7 |
| 5 | 2..7 | 4..7 |
| 6 | 4..7 | 6,7 |
| 7 | 6,7 | none |

40 pixels written. Every sample-to-edge distance in this table is at least 1/8 pixel (bounds are multiples of 1/4, sample coordinates are odd multiples of 1/8), so no decision is a tie and the full table can be compared exactly without a guard band. Colour: prim colour 0x00FF00FF gives 0x07C1 in RGBA5551 (`g>>3 = 31 << 6 = 0x7C0`, alpha 1) [derived by hand from the packer above].

Tolerance (committed before the guest): Y fields exact. Coefficient words: the microcode's reciprocal is a hardware-style first estimate followed by one refinement step on 16-bit inputs; propose per-field tolerance of 8 units of the field's least significant bit (2^-13 pixel per scanline for slopes, 8 x 2^-16 for X) [ASSUMED: derive the bound properly in 15-08 task 1 from the refinement algebra shown in the routine (the source comments state the identity `X * (2 - R*X)`); the figure is a starting point only]. Pixel effect of that error over at most 8 rows is below 2^-10 pixel, an order of magnitude below the 1/8 pixel sample margin, so the pixel layer is insensitive to the coefficient tolerance. The tolerance is never widened after a run (decision 5).

Input layout for the overlay (guest-authored): three 0xDF commands of 28 bytes with the vertex slot in the low bits of the command word (the handler stores its words relative to the command-word register) carrying X/Y, Z, RGBA, S/T, W, INV_W words in order, then 0xDE with the triangle flags. [ASSUMED: exact encoding of the low bits of the 0xDF word and of the 0xDE flags word, including the clip-flag byte of the Z word which must be zero for "no clipping" (byte 7 is forced to 0xFF by the handler); derive in 15-08 task 1 from `rsp_rdpq.S` and `rsp_rdpq_tri.inc` and record as authored.]

## R-8: GATE-05 measurement and trim list (answer to question e)

Measured from run 46836192306 (push, Phase 14 head, 418 names, both jobs success) via `gh run view --json jobs` and the macOS job log [VERIFIED: gh output this session]:

| Item | gate-macos | gate-linux |
|---|---|---|
| Job duration (startedAt to completedAt) | 515 s | 407 s |
| Gate step | 445 s | 345 s |
| Audio qualification records step | 36 s | 48 s |
| Other steps | under 15 s each | under 15 s each |
| Binutils restore (cache hit) | 2 s | 1 s |

Gate step phases on macOS [VERIFIED: log lines `[gate] <name> ok (Ns)`]: sh-n 1 s, lint-selftest 12 s, fixture-qualification 4 s (cold: about 179 s, LOG F-100), configure 2 s, build 37 s, boot-evidence-selftest 27 s, test-inventory-selftest 3 s, test-inventory 1 s, ctest 335 s, core-lint 22 s (sum 444 s). ctest: 100% passed out of 418, Total Test time (real) 334.54 s. Per-name hosted seconds (macOS) top rows: unit.core.state.import 177.10, runner.cpu-diagnostic 47.45, harness.state-field-use-audit 46.41, gov.pii.repo 43.01, repo.rsp-no-hle 35.23, harness.phase12-qualification 32.58, unit.core.state.import-v26-hostile 29.28, unit.core.sched.matrix 26.10, gov.rights.selftest 23.24, harness.phase11-qualification 22.77, runner.state-export 22.37. Sum over all 424 Passed lines in the log (418 names plus the 4 and 2 repeated by the two qualification steps) is 1330.9 s; divided by the 4 jobs of the preset (`CMakePresets.json:37` `"jobs": 4`) this is 333 s, equal to the 335 s step: **the ctest step is throughput-bound**, so a new name of S hosted seconds adds about S/4 s of wall time and reordering by COST cannot reduce the total.

Projection at the Phase 14 head: 515 + about 190 (cold Binutils, LOG F-136; F-142 measured a smaller 47 s step difference between a 559 s warm and a 606 s cold run, so 190 is the conservative end) = about 705 s against 750 s, margin about 45 s; the hosted spread on identical code has reached about 105 to 125 s (LOG F-134, F-141). Phase 12 to Phase 14 growth shows the risk: Gate 297 s at 397 names (LOG F-145) versus 445 s at 418 names, partly spread.

Budget rule for the plans (restating decision 8 with numbers): a hosted-seconds ceiling of 60 s summed over all new names for the whole phase (about 15 s of wall time), each plan SUMMARY lists its hosted seconds, and the projection is recorded at the first push after plan 15-04 and at every later push; above 720 s a trim plan is written before the final head.

Trim list in risk order (never widens a limit, never drops a control):

| # | Trim | Estimated saving (macOS wall) | Risk | Notes |
|---|---|---|---|---|
| T0 | Keep every new observer to one ROM run; fold control variants into the same run set (decision 8 item c); declare COST/TIMEOUT per name | prevents growth | none | first line of defence |
| T1 | Add COST to the three unmeasured names (CARRY-02) | tail variance only | none | does not reduce the total (throughput-bound) |
| T2 | Shorten a new name that exceeds 8 hosted seconds before registering it | up to its seconds / 4 | low | e.g. state cut tests at fewer cut ticks only if the precondition class is still asserted |
| T3 | Overlap independent Gate sub-steps (boot-evidence-selftest 27 s, core-lint 22 s, lint-selftest 12 s) with ctest | little on a CPU-saturated runner [ASSUMED: runner core count not measured; local host reports 18 cores, hosted unknown] | medium (gate.sh is a bound input of closed qualifiers: Phase 12 `TOOL_PATHS` lists `scripts/gate.sh`) | do not start here |
| T4 | Remove the duplicated `repo.rsp-no-hle` run from the audio qualification records step (35.84 s of the 36 s step) | up to 36 s | high: `docs/spec/audio-cases.json` is pinned by a closed Phase 8 qualifier digest; LOG F-116 declined it for that reason | out of bounds unless a fix plan re-pins with written approval of the closed-qualifier rule |
| T5 | Raise the Binutils build parallelism (`make -j2`, `scripts/build-boot-fixtures.sh:259`) | cold only; plausibly 40 to 60 s of the 179 s [ASSUMED: needs the hosted core count] | high: the script is the cache key input and the mutant anchor source (`scripts/p10-mutants.py:55`); LOG F-118 declined it | a second-cold-run trim plan only; the edit makes the push run cold by itself |

Cold dispatch (orchestrator-only, after the last code commit): delete the macOS entry with `gh cache delete`, dispatch `ci.yml` (`workflow_dispatch` is present at `.github/workflows/ci.yml:7`), read both runs with `gh run view --json jobs` and `--log --job`, require the log line "Cache not found for input keys: binutils-macOS-ARM64-..." and a later cache save. `gate-macos` runs on `macos-26` with `timeout-minutes: 15` and gate-linux on `ubuntu-24.04` [VERIFIED: `.github/workflows/ci.yml:17,71,74`]; neither limit is touched.

COST values for the three CARRY-02 names: local `CTestCostData` averages (loaded host, indicative only): `runner.cpu-diagnostic` 17.36 s, `unit.core.state.import-v26-hostile` 1.96 s, `runner.state-export` 2.73 s [VERIFIED: `build/gate/Testing/Temporary/CTestCostData.txt` lines for those names]; hosted 47.45, 29.28 and 22.37 s. The hostile case ratio (about 15 times) is an anomaly against the 2.5 to 3.5 times rule; 15-10 task 1 measures native seconds on an idle host and records both, then sets COST by the locked rule (native seconds rounded up). Registration sites: `core/CMakeLists.txt:1647` (hostile), `runner/CMakeLists.txt:416` (cpu-diagnostic), `runner/CMakeLists.txt:796` (state-export); their TIMEOUT literals (300 or the asan overrides, 240, 480) are untouched.

## R-9: CARRY-02 verified against the tree (answer to question f)

| Item | State | Evidence |
|---|---|---|
| Facade header freeze wording | **Closed** | `core/include/tendies64/t64_facade.h:7-9`: `the public C API is tendies64/t64_machine.h, ABI major 1, bound at 1.0 (docs/abi/FREEZE-CANDIDATE.md) and amended additively to 1.1.`; the old text was removed by commit 8f2a43a (`git log -S"0.x freeze candidate"`). `core/include` is not edited anyway (decision 9). |
| FREEZE-CANDIDATE "next push" sentence | **Closed** | the phrase is gone (`git log -S"next push" -- docs/abi/FREEZE-CANDIDATE.md` ends at 8f2a43a, the ABI 1.1 amendment); a grep for "next push" finds nothing. Absent-evidence note: closure rests on the commit that removed it, which I read in the log, not on the grep alone. |
| api.md 2.3 control sentence | **Closed** | `docs/spec/api.md` section 2.3 lists the minor, patch and major controls (`installed.controls.version-mismatch-minor`, `-patch`, `-major`), added by 8f2a43a. |
| "nine host.pump names" in 12-REVIEW | **Accepted history** | the archived `.planning/milestones/v1.2-phases/12-minimal-host-playable-homebrew-and-final-bind/12-REVIEW.md:403` says nine; eight `add_test(NAME host.pump.*)` exist in `tools/hostcheck/CMakeLists.txt` (build, drain-order, clock, stall, title-two-speeds, input-map, frames, script); the fan-out lens already records it "closed historical record: Do not edit; note as accepted" (`.planning/research/v1.3-fanout/lens-breadth.md:37`). Close by naming that line; no edit. |
| Three COST values | **Open** | registrations at the three sites above carry no COST |
| HR-01 | **Open** | `host/pump/t64h_pump.h:29-30` reads `After a terminal stop of the guest (GUEST_COMPLETION or CPU_UNSUPPORTED)`; `host/pump/t64h_pump.c:335-339` also latches `T64_STOP_REASON_HALT`. Fix the header comment; `t64h_pump.h` is named by `scripts/check-host-policy.sh:330` (copied into a selftest template) and `scripts/p12-mutants.py:93`, and `check-host-title.py` is in `scripts/qualify-phase12.py` `TOOL_PATHS`. Run `harness.phase12-qualification`, `repo.host-policy-selftest`, `repo.host-policy` and the host guards before and after; if a bound hash moves, record a written disposition instead of editing (O-8). |
| HR-02 | **Open** | `scripts/check-host-title.py:142-152` checks each present script against `SCRIPTS` and speeds but does not require both known scripts (`title.long.input.json` among them) to be present: add the set check with a seeded control (a run set that lost the long script fails). Same pre-check as HR-01. |
| `11-SECURITY.md`, `12-SECURITY.md` | **Open** | `.planning/milestones/v1.2-phases/10-carry-in-closure-before-the-freeze/10-SECURITY.md` exists; the Phase 11 and 12 directories hold `11-REVIEW.md` and `12-REVIEW.md` only. The v1.2 audit (W-3) lists the gap. File them in the two archived phase directories by the secure-phase route; verdict secured, open or escalate; open threats listed, never waived. |

The guard `scripts/check-stale-freeze-text.sh` needs no change: its deny phrases are history-safe and no remaining stale row is in its scan paths.

## Plan decomposition (12 initial + 2 reserved), sealed bodies and test rows

Counts: inventory 418 [VERIFIED: `ctest -N` in `build/gate`: `Total Tests: 418`]; `scripts/preflight-regexes.txt` has 117 lines. Each new name below enters the inventory and preflight rows in the same commit, with `ctest -N -R` verified before a verify command is accepted. COST is the planner's native estimate (rounded up) and TIMEOUT a literal at or above 10 times COST; hosted seconds are the 2.5 to 3.5 times estimate. Total new names about 24, estimated hosted sum about 55 s (under the 60 s ceiling).

| Plan | Req | New ctest names (COST/TIMEOUT, hosted s est.) | Sealed bodies touched (isolated refresh commit after code commit) |
|---|---|---|---|
| 15-01 | VID-08 | `unit.core.dpc.latch-start` (1/30, 2), `unit.core.dpc.incremental-end` (1/30, 2), `unit.core.dpc.busy-until-syncfull` (1/30, 2), `unit.core.dpc.legacy-ids-unchanged` (1/30, 1), `unit.core.state.v27-dpc.cut-export` (3/60, 8), `unit.core.state.v27-dpc.import-doctored` (3/60, 8) | `core/t64_rdp.c`: `t64_rdp_write_register`, `t64_rdp_read_register`, `dpc_status_value`, `finish_if_idle`, `handle_row`, `t64_rdp_event`, `apply_pending_command`, `command_span_valid`, `schedule_next_committed`; digest walker only if rows prove a new field (not expected) |
| 15-02 | VID-09 | `unit.core.rdp.detached-colour-image` (1/30, 2), `unit.core.rdp.noop-family` (1/30, 1), `unit.core.rdp.detached-legacy-refusals` (1/30, 1) | `core/t64_rdp.c`: `supported_opcode`, `apply_pending_command`; importer rule in `core/t64_state.c` (no seal if not sealed; check) |
| 15-03 | VID-09 | `repo.qrdpq-model-selftest` (1/20, 1), `repo.qrdpq-qualify` (1/20, 1) | none (no core edit); manifest rows appended; run `harness.rdp-oracle-authority` after each manifest edit |
| 15-04 | VID-09 | `unit.core.qrdpq.observe` (fixture setup, 2/60, 6), `repo.qrdpq-check` (1/20, 1), `repo.qrdpq-controls` (1/20, 1) | none |
| 15-05 | review | none | none (records the first hosted push and the budget projection) |
| 15-06 | VID-10 | `unit.core.rsp.dest-element-bits` (1/30, 2), `unit.core.rsp.ldv-element4` (1/30, 1) | `core/t64_rsp.c`: `rsp_decode_divider`, `rsp_plan_vector_memory`, VMOV decode; `core/t64_rsp_divider.c` if the destination lives there |
| 15-07 | VID-10 | `unit.core.rsp.vsar-raw-slices` (1/30, 1), `unit.core.rsp.multiply-acc48-family` (1/30, 2) | `core/t64_rsp.c`: `rsp_decode_vector_multiply`, `rsp_commit_vector_effect` |
| 15-08 | VID-10 | `repo.qtri-model-selftest` (1/20, 1), `repo.qtri-qualify` (1/20, 1) | none; manifest rows appended |
| 15-09 | VID-10 | `unit.core.qtri.observe` (2/60, 6), `repo.qtri-check` (1/20, 1), `repo.qtri-controls` (1/20, 1) | none |
| 15-10 | CARRY-02, VER-08 | none (COST edits add no name; HR-02 control lives in the existing selftest) | none |
| 15-11 | CORE-07 close, GATE-05 | none | none expected; pin re-record, provisional-list emptying, digest sweep, final head proof |
| 15-12 | review, close | none | none |
| 15-13, 15-14 | fix | as needed | as needed, `gap_closure: true` |

Plan 15-07 carries two behaviours (VSAR raw slices and the accumulator rule) in one sealed function, so keep both inside task 3 and the isolated refresh in task 4; if the cases document shows the accumulator rule needs more than the multiply decode, move it to 15-13 (a reserved slot) rather than exceeding four tasks.

Cut points: plans 15-06 to 15-09 are the cuttable VID-10 block; a blocker surviving two fix plans cuts it as a whole and moves the 28 rows to cut (decision 5).

## Common Pitfalls

### Pitfall 1: The first triangle run is RED for an accepted-opcode reason
**What goes wrong:** all 28 rows are retired and the guest runs, but the normal's sign is wrong (C-1).
**Why it happens:** guide-transcribed accumulator rules keep ACC47..32.
**How to avoid:** settle the family accumulator rule in 15-07 task 1 by hand arithmetic (R-6 check) before the first run.
**Warning signs:** left flag 0 in the model but 1 in the emitted word, or a mirrored pixel table.

### Pitfall 2: SyncFull hang
**What goes wrong:** the second SyncFull never completes.
**Why it happens:** the kernel keeps the SyncFull flag until SP SIG1 is cleared and bit 6 is held.
**How to avoid:** the guest clears SIG1 between SyncFulls and waits on the DP interrupt, never on bit 6.

### Pitfall 3: Scissor and fill-colour cache words in the stream
**What goes wrong:** the emitted stream has two extra words versus the passthrough literal.
**How to avoid:** C-8 and C-9; the literal file lists them.

### Pitfall 4: A seal refresh hides a behaviour edit
**What goes wrong:** one commit both changes behaviour and refreshes `scripts/check-rsp-no-hle.py`.
**How to avoid:** isolated seal-refresh commit after the code commit; the identifier-word rule covers `core/t64_rsp.c` and `core/t64_sp.c`.

### Pitfall 5: COST declared from a loaded run
**What goes wrong:** CostData averages from a busy host produce wrong ordering (the hostile case ratio, R-8).
**How to avoid:** measure native seconds on an idle host, record hosted seconds beside them.

### Pitfall 6: Detached colour descriptor on the legacy ids
**What goes wrong:** widening `apply_pending_command` also accepts a detached colour image on earlier ids and moves their digests.
**How to avoid:** every widening behind its predicate; `unit.core.rdp.detached-legacy-refusals` and the digest sweep.

## Code Examples

Family predicate, the existing pattern (names only, no upstream text): the planner copies the shape of `t64_has_ai_start_interrupt_policy` in `core/t64_internal.h` and names the new ones `t64_has_dpc_latch_policy`, `t64_has_rdp_detached_image_policy`, `t64_has_rdp_noop_policy`, `t64_has_rsp_dest_element_policy`, `t64_has_rsp_acc48_policy`. Test files follow `core/tests/test_qmix_observer.c` (719 lines, judge-driven) and `core/tests/test_ai_start_interrupt.c`.

Hand-derived fill word (cited rule above): colour 0xFF0000FF -> `(31<<11)|(0<<6)|(0<<1)|1 = 0xF801`; doubled word 0xF801F801.

## State of the Art

| Old Approach | Current Approach | When Changed | Impact |
|--------------|------------------|--------------|--------|
| DPC drained means idle, END after drain refused | START latch, incremental END, busy until SyncFull on the family | this phase | retires the "RDP goes idle when drained" divergence for the family only |
| Triangle refusals at 28 corpus words | decode of destination bits, VSAR raw slices, LDV element 4, family accumulator rule | this phase | passthrough triangles unaffected if VID-10 is cut |

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | The five existing members express every R-1 row without a stored END_PENDING bit | R-2 | A sixth member is another state version: stop condition of decision 2 |
| A2 | The per-variant accumulator shifts (full 48-bit replace) follow the common description from training | R-6 | wrong coefficient words; the model and hand check catch it before a hardware-style claim |
| A3 | The proposed per-field tolerance of 8 least significant bits | R-7 | too tight gives a false RED, too loose weakens the claim; derive in 15-08 task 1 |
| A4 | Exact low-bit encoding of the 0xDF slot and 0xDE flags words, and the zero clip byte | R-7 | guest sends a culled or clipped triangle |
| A5 | Hosted core count and the saving from overlap or higher `make -j` | R-8 T3, T5 | trims save less than estimated |
| A6 | DPC bits 5 and 6 both held until SyncFull is acceptable to the pinned kernel's wait | C-4 | a legitimate guest wait on bit 6 hangs; the kernel use must be re-read in 15-01 task 1 |
| A7 | One DP interrupt per SyncFull holds in the existing fence path | R-4 | an extra interrupt would fail VID-09 |
| A8 | Native seconds for the three COST names | R-8 | ordering only; measured in 15-10 |

## Open Questions (RESOLVED)

1. **Can the multiply rule be settled with only the two allowed sources?**
   - Known: the cited page treats the accumulator as one 48-bit register; the microcode's integer/fraction naming agrees; the guide is not fetched.
   - Unclear: per-variant shifts for VMUDL/VMUDM/VMUDN.
   - Recommendation: write each chain's hand arithmetic in 15-07 task 1; label unresolved variants software policy; if neither source can settle them, cut per decision 5.
   - RESOLVED: owned by plan 15-07 task 1 (decision line, spill to 15-13 or cut).
2. **Where does the DPC interrupt count come from for two SyncFulls with a single DPC transfer?**
   - Recommendation: 15-02 task 1 reads the fence branch once more and writes the row.
   - RESOLVED: owned by plan 15-02 task 1.
3. **Does 15-07 fit four tasks with two behaviours?**
   - Recommendation: keep both in task 3; spill the accumulator rule to 15-13 only if it needs more than one function.
   - RESOLVED: spill rule in the 15-07 task 1 decision line and the CONTEXT adjudication.
4. **Which hosted seconds will the three CARRY-02 names declare?**
   - Recommendation: native measurement on an idle host (A8).
   - RESOLVED: owned by plan 15-10 task 1 (native seconds on an idle host; timeouts unchanged).

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|------------|-----------|---------|----------|
| python3 | models, judges, scans | yes | 3.15.2 | none needed |
| cmake / ninja | gate preset | yes | 4.4.3 / 1.13.2 | none needed |
| gh | GATE-05, CARRY-02 timings | yes | 2.101.0 | none |
| pinned mips64 Binutils | authored guests | yes (under `build/tools/install/bin`) | pinned | rebuild via recipe |
| Pinned microcode build | corpus reads | yes (`build/fixtures/ucode/98154dafd5ac50e74ee09a5de1035d24a53f54f0/`) | pinned commit | rebuild via `scripts/build-ucode.sh` |
| n64brew pages | R-1 | yes (read once, saved under `build/research/`) | oldid 5765, 5539 | label rows software policy (O-1 default) |
| Docker | none | not needed | - | - |

No missing dependency blocks planning.

## Validation Architecture

### Test Framework
| Property | Value |
|----------|-------|
| Framework | CTest through `cmake --preset gate`; unit C tests in `core/tests`; Python checkers under `fixtures/*` and `scripts/tests` |
| Config file | `CMakePresets.json` (jobs 4), `core/CMakeLists.txt`, `runner/CMakeLists.txt` |
| Quick run command | `ctest --test-dir build/gate -R '^unit\.core\.dpc\.'` (and the matching regex per plan) |
| Full suite command | `./scripts/gate.sh` |

### Phase Requirements to Test Map
| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|-------------|
| VID-08 | START latch, incremental END, busy until SyncFull | unit | `ctest --test-dir build/gate -R '^unit\.core\.dpc\.'` | Wave 0 |
| VID-08 | export/import with in-flight DPC state | unit | `ctest --test-dir build/gate -R '^unit\.core\.state\.v27-dpc\.'` | Wave 0 |
| VID-09 | detached colour image, NoOp on family; legacy refusals | unit | `ctest --test-dir build/gate -R '^unit\.core\.rdp\.(detached\|noop)'` | Wave 0 |
| VID-09 | literals, hand pixels, one DP interrupt per SyncFull | integration | `ctest --test-dir build/gate -R '^(unit\.core\.qrdpq\.observe\|repo\.qrdpq-)'` | Wave 0 |
| VID-10 | destination bits, LDV, VSAR slices, accumulator rule | unit | `ctest --test-dir build/gate -R '^unit\.core\.rsp\.(dest\|ldv\|vsar\|multiply)'` | Wave 0 |
| VID-10 | triangle words and pixels vs the model | integration | `ctest --test-dir build/gate -R '^(unit\.core\.qtri\.observe\|repo\.qtri-)'` | Wave 0 |
| VER-08 | wording and labels | repo | `sh scripts/check-claims.sh` (existing guard, extended in 15-10) | exists |
| GATE-05 | cold run at most 750 s | manual hosted | `gh run view <id> --json jobs` on the final head | n/a |
| CARRY-02 | COST values, HR-01, HR-02, records | repo | `ctest -N -R` count plus the existing host guards | exists |

### Sampling Rate
- **Per task commit:** the plan's quick regex plus `sh scripts/preflight.sh` and `python3 scripts/lint-plans.py`.
- **Per wave merge:** `ctest --test-dir build/gate -R` over the phase labels, `python3 scripts/ucode-scan.py --ledger`, `sh scripts/build-ucode.sh --check-tracked`, `ctest -R '^harness\.rdp-oracle-authority$'` after every manifest edit.
- **Phase gate:** full `./scripts/gate.sh` plus the hosted pair and the cold dispatch.

### Wave 0 Gaps
- [ ] DPC cases document and tests (15-01); RDP detached/NoOp cases (15-02)
- [ ] `fixtures/qrdpq` model, judge, literals and guest (15-03, 15-04)
- [ ] RSP decode and accumulator tests (15-06, 15-07)
- [ ] `fixtures/qtri` model, tolerance document and guest (15-08, 15-09)
- Framework install: none.

## Security Domain

`security_enforcement` is not disabled in the config, so the section is included.

### Applicable ASVS Categories

| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Authentication | no | none (emulator core) |
| V3 Session Management | no | none |
| V4 Access Control | no | none |
| V5 Input Validation | yes | bounded decode of guest-supplied words: every new family branch keeps the existing range checks (RDRAM span, alignment, packet length before effects); state importer validates the detached descriptor |
| V6 Cryptography | no | SHA-256 only for digests and hashes via existing scripts; no hand-rolled crypto |

### Known Threat Patterns for this stack

| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| Hostile state blob with in-flight DPC fields | Tampering | doctored-field refusal tests; importer cross-field rules (15-01) |
| Out-of-range DPC END/START or triangle packet | Tampering/DoS | existing span checks before effects; unchanged on the family |
| Upstream bytes entering tracked files | Information disclosure (rights) | `sh scripts/build-ucode.sh --check-tracked`; numbers and symbol names only |
| Workstation paths or contact data in records | Information disclosure | `sh scripts/pii-scan.sh --tree` after every plan |
| Host-load induced timeouts misread as failures | DoS | never widen limits; record and rerun once |

Security records for Phases 11 and 12 are CARRY-02 deliverables (R-9).

## Project Constraints (from CLAUDE.md)

- Read the root `AGENTS.md` and `.planning/AUTONOMY.md` first; project-owned GSD files are the current authority; dated research must be independently checked before it becomes a requirement or support claim [VERIFIED: `.claude/CLAUDE.md`].
- Claim wording is fixed: "unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest" (decision 6, VER-08).
- No `core/include` edit, no new profile id, no state change; no upstream bytes or text in tracked files; never clone third-party N64 repositories; never fetch libdragon CPU-side C files, the vendor guide PDF or any binary.
- Expectations-first commits; regression pins labelled as such; isolated seal-refresh commits; limits never widened.

## Claim wording and labels (VER-08)

Every rule above is tagged cited (secondary, oldid recorded), software policy, or authored. Claims allowed after the phase: the unmodified microcode, driven by an authored guest, produces a stream equal to authored literals and clears/fills to hand-derived pixels; one triangle agrees with an authored independent model within a stated tolerance (or is recorded as a regression pin). Claims never made: libdragon software compatibility, game or accuracy compatibility, hardware equivalence. Limits stated beside them: active-PC IMEM overwrite excluded (`ACTIVE_IMEM_WRITE`), DMA arbitration is software policy unqualified against hardware, SP DMA register read-back values not modelled.

## Sources

### Primary (HIGH confidence)
- Repository files opened this session: `core/t64_rdp.c`, `core/t64_rdp_raster.c`, `core/t64_internal.h`, `core/t64_rsp.c` (decode ranges), `core/tests/test_rsp_multiply.c`, `docs/spec/rdp.md`, `docs/spec/rsp-instructions.md`, `docs/spec/rsp-corpus-refusals.tsv`, `scripts/check-rsp-no-hle.py`, `scripts/qualify-phase12.py`, `.github/workflows/ci.yml`, `fixtures/manifest.json`, `docs/ci-reviews/LOG.md` (F-100, F-116, F-118, F-134 to F-145), `.planning/REQUIREMENTS.md`, `.planning/ROADMAP.md`, `15-CONTEXT.md`
- Hosted run 46836192306 job timings and macOS job log via `gh`
- Pinned microcode corpus under the ignored build tree (symbols, numbers and quoted tokens only)

### Secondary (MEDIUM confidence)
- n64brew "Reality Display Processor/Interface" oldid 5765 and "Reality Signal Processor/CPU Core" oldid 5539, hashes in R-1 [CITED: n64brew.dev]

### Tertiary (LOW confidence)
- Training knowledge for the per-variant 48-bit accumulator shifts, the reciprocal refinement error bound and hosted runner core counts, tagged `[ASSUMED]` above

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH, nothing external is installed
- Architecture: MEDIUM-HIGH, DPC and entry verified against code and corpus; accumulator rule MEDIUM-LOW
- Pitfalls: MEDIUM-HIGH, each traced to a read line or a disassembled word

**Research date:** 2026-12-02
**Valid until:** 2026-12-16 (CI timing figures and the open Phase 15 plan state move quickly)
