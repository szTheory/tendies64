# Phase 13: Corpus and Queue Transport - Context

**Gathered:** 2026-12-01
**Status:** Ready for planning

<domain>
## Phase Boundary

The pinned libdragon queue kernel, built from fetched source and driven by an authored guest, runs
on one new provisional profile family. Under it: cheaper gate and process tooling, the carry-in
pins, the microcode corpus with a refusal ledger, and the additive ABI 1.1 amendment. Every earlier
profile id keeps its behavior and digests.

Requirements: GATE-03, GATE-04, GATE-06, CARRY-01, UCODE-01, UCODE-02, UCODE-03, API-08, CORE-07,
RSP-06, RSP-07, RSP-08.

Detail, evidence labels, file:line anchors and suggested plan slices are in the four decision
reports in this directory: `13-LENS-gate.md`, `13-LENS-corpus.md`, `13-LENS-abi-state.md` and
`13-LENS-rsp.md`. Where this file and a report differ, this file wins. The locked milestone record
is `.planning/research/v1.3-fanout/SYNTHESIS.md`.

</domain>

<decisions>
## Implementation Decisions

Every choice below was taken from the synthesized recommendation without an owner prompt, as
`.planning/AUTONOMY.md` directs. None is an owner approval.

### Order and budget
- Order: GATE-03 first (API-08 edits the same qualifier), then the other gate and process slices and the carry-in pins, then the corpus, then qualifier decoupling, ABI 1.1 and profile registration, then RSP behavior, with the queue tracer last. — **Reversibility:** reversible
- Budget: the suggested slices add up to about 20 plans, so merge them: gate lint and preflight in one slice, ABI baselines with dormant plumbing, one review per pair of clusters. Initial plan set at most 12; Phase 13 ceiling 17 plans including reviews and defect-fix plans, the part beyond 15 covered by a recorded G5 exception that cites a never-cut requirement id (RSP-06 to RSP-08, UCODE-01 to UCODE-03, API-08; the lint accepts only such plans, so keep at least nine of them). The 4-task and 40-plan caps are never excused. Phase 14 gets at most 9 plans and Phase 15 at most 14, so the milestone stays at 40; every Phase 13 overrun is paid by Phase 15 (VID-10 is cut first). Gate and process work is not never-cut and must fit within the first 15. — **Reversibility:** reversible

### Gate and process tooling
- Move the Phase 10-12 directories to `.planning/milestones/v1.2-phases/` in one atomic commit that also re-points every live reader (five constants in four files, `check-api07-evaluation.sh`, `check-rsp-evidence.py` and its test, ROADMAP and AUTONOMY text). No intermediate commit, including a docs auto-commit, may carry the move without the re-pointing. — **Reversibility:** costly — closed-phase harnesses read these paths
- A separate lint `repo.planning-readers` rejects `.planning/phases` forms, `find` under `.planning` and archive reads outside an allowlist, so Phase 13-15 records never become gate inputs.
- One `scripts/lint-plans.py` takes the phase directory as an argument; the gate runs only temporary seeded cases (five seeded violations). A G5 exception is a fenced record, the never-cut list lives in the lint, and the 4-task and 40-plan caps are never excused.
- One new `scripts/preflight.sh` with one regex file; Docker checks are bounded with a heartbeat, give up within 15 s with a distinct SKIP and never pull. Earlier per-phase preflights stay frozen because closed qualifiers require them.
- The inventory selftest replaces one `ctest` process per name per preset (717 today) with a constant 18 that it asserts itself, keeping all six failing controls. Record hosted step timings before (macOS 61 s cold, 73 s warm; Linux 24 s and 14 s as measured by the report) and after.
- CARRY-01 is a new `core/tests/test_carry_pins.c` (two test names) plus six rows in `p10-mutants.py`, with specification-derived expectations. The payload-digest mutant is already caught by the full gate, partly by recorded pins; the new test supplies the specification-derived kill. The report derived the two LOD (3,7) literals after a first run: re-derive them by hand before the test lands, or label them regression pins.
- Whole-tree rights and PII scans read `.planning` path-independently and are not "readers" for GATE-03. The Docker "15 s" means 15 s of silence, not 15 s of runtime.

### Microcode corpus
- Append 20 manifest rows (14 sources, 6 segments) with no schema change and no `path` field. The destination is the ignored `build/fixtures/ucode/<pin>/`; nothing upstream, including preprocessed output, is committed. — **Reversibility:** costly — manifest identities are bound by later records
- A literal 14-path list must equal the rows; verification is staged over the exact set with no auto-repair. Refuse wrong hash, wrong size, missing and extra files.
- The n64brew pin is the first URL. The DragonMinded mirror at `e356bf3f` (the pin is absent there) is a second URL used only after a transport failure, and only for bytes that match the pinned hashes. Interpretation recorded: the mirror serves sha256-identical bytes (all 14 matched in the corpus run), the row's `source.revision` stays the n64brew pin and the mirror URL is a builder constant. The plan re-verifies the match or drops the fallback.
- A CMake custom target `t64-ucode` fetches and builds; absent files with no network fail. It depends on `t64-boot-fixtures` (which builds the pinned Binutils; its cache key hashes `build-boot-fixtures.sh`) and is reached through `add_dependencies` from a test executable or ALL, because custom targets in this tree are not ALL by default (`core/CMakeLists.txt` lines 204, 227, 449). The builder compares the six segment digests to the rows; segment rows carry no path, so `gov.manifest.repo` cannot check them. Once per job holds (nested install-check builds use `--target t64_core`). No change to `ci.yml`, `gate.sh`, caches or `build-boot-fixtures.sh` beyond that dependency.
- No upstream byte or text (data banner, comments, instruction words, author addresses) enters any tracked file, including reports, tests and evidence. The tracer's DMA-out source is an authored DMEM region, or the observer compares against the fetched segment at run time. Nothing under `build/fixtures/ucode` enters `build/evidence` or an upload list; tool stderr goes to a log with a sanitized tail only.
- One authored o32 `regdef.h`, one fixed recipe with asserts on, 4 KiB and kernel-prefix checks, and a register probe with a seeded n32 negative (n32 numbering builds silently and gives identical data digests).
- Pin only the six segments. Both hosted gates prove cross-platform equality; the Linux-built assembler is unproven until hosted gate-linux runs.
- The UCODE-03 decode table is authored from the specification, not from the core, and must agree with a core probe. The ledger is a committed TSV under `docs/spec/` with no raw instruction words.
- The ledger also lists register-access rows, so "no refused word" in the kernel does not mean no kernel rows: BREAK (RSP-06), status writes 0x158 and 0x128 (RSP-06), SP DMA (RSP-07), DPC START and END (VID-08) and DP register unavailability (CORE-07). Every triangle row names its consequence if VID-10 is cut.
- Ledger assignment: the kernel has no refused instruction word. The 28 `rdpq` words (VMOV, VRCP/VRCPH/VRCPL destinations above 7, VSAR elements 8 and 9, one LDV element) are triangle assembly, assigned to VID-10 in Phase 15 and implemented before it. The 11 mixer words (LQV elements 2-14, VSAR elements 8 and 9) are all on the VADPCM path: VADPCM is cut in writing (all 11 sit in the VADPCM decompress routine; raw PCM resampling uses only scalar loads and stores), AUD-04's named channel set uses raw PCM, and compressed-audio mixing is added to the ROADMAP backlog and REQUIREMENTS future list. VSAR support arriving with VID-10 does not by itself restore VADPCM. — **Reversibility:** reversible — later new-profile work can add the encodings
- Phase 15 research item, settled from the vendor RSP guide before code: the core appears to accept VSAR raw elements 0-2 and write the accumulator, and VMOV accumulator behaviour appears to differ. Earlier profiles keep their behavior.

### ABI 1.1, profiles and state
- One `core/include` edit for the whole milestone: ABI minor 0 to 1, `T64_STATE_CONTAINER_FORMAT_V3`, the export comment for state 27, the stale facade sentence, the "ABI bound at 1.0" header line and the container-version comment that says only versions 1/25 and 2/26 are paired (false at 27/V3), all in the API-08 commit. CARRY-02 needs nothing else in `core/include`. No profile id macros, no function or struct change, and no installed-header comment may contain the word "provisional" (the stale-freeze-text check). A later installed-header text change, even a comment, would force ABI 1.2, so review the header text for the whole milestone before binding. The amendment row names the new constant. — **Reversibility:** one-way — a bound public ABI record
- ABI 1.1 and installed package 1.1.0 as ABI identity constants; `project(VERSION)`, tags, release channel and naming stay unselected (owner decision 2026-11-26, D6). — **Reversibility:** costly — consumers pin package versions
- A committed 1.0 header and a small `compat10.c` under `tests/abi-1.0/`, compiled with plain `cc` against the installed 1.1 archive, with a hash check and a negative control.
- Before the bump, and green at 1.0: qualifier tests (Phase 11 and Phase 12) use scratch records only, and the two `T64_ABI_VERSION - 1u` sites are fixed.
- Profile family: the si-v2 ids' successors `...-si-v3` with the `-e4k`, `-e16k` and `-s32k` variants; descriptor 14, model 22, state 27, container 3. Register first as a behavior-identical si-v2 copy. DP reach is already settled: si-v2 reaches the DP registers through the three profile predicates in `core/t64_internal.h` (SI, VI filter v9, RDP/VI), so the new state version is added to `t64_has_si_profile`. — **Reversibility:** one-way after the Phase 15 close — registered ids keep their digests
- The ids are provisional until the milestone closes: listed in `docs/abi/provisional-profiles.txt`, with a written exception in `docs/spec/api.md` section 13 and a repo check. Delisting moves no digest.
- Only two new state members are planned: `rdp.dpc_active_end` and `rdp.dpc_pipe_open` (Phase 15 uses them). The report finds no new member needed for SP, RSP, AUD-05 or the mixer; this is an inference from code and cited pages, so the plan that registers state re-checks it against every Phase 13-15 behavior. — **Reversibility:** costly — a forgotten field needs another state version
- State 27 also widens two rules that the VID-09 detached-image path needs: SetZImage at 0x00800000 is refused today (`core/t64_rdp.c` near line 471) and the importer's depth range rule (`core/t64_state.c` near line 1812) must widen in version 27. The state plan lists both.
- Add the si-v2 ids and the composite and title ROMs to the digest sweep first (the sweep's shipped-id list omits si-v2 today); run the sweep from the preflight at each core wave. Then add state 27 completeness, strip, identity, import and mutant checks.
- Pins recorded on the provisional ids in Phases 13 and 14 are regression pins that will be re-recorded as behavior commits land; they are never cross-phase evidence.

### RSP behavior and queue tracer
- BREAK on new profiles moves the PC to the next architectural PC (the delay-slot target when BREAK sits in a delay slot, otherwise +4, wrapping at 0xFFC) and clears delay state. Straight-line and self-branch cases are cited; other delay-slot cases are a recorded software policy. — **Reversibility:** costly — behavior of a profile that is later frozen
- An SP_PC write while halted also discards a pending branch.
- SP_STATUS write bits 25-31 are ignored (CPU-origin writes: software policy). Set-plus-clear behavior is left as it is and listed as a divergence.
- Arbitration policy `sp-dma-beat-priority-v1`: a due conflicting beat commits and the whole instruction stalls and is re-fetched; DMA setup never conflicts; no new state; arbitration stalls are not reported as refusals; the policy name is carried in `sp_model_version`; labelled unqualified against hardware. With a full queue the DMA step commits and the third request stalls (policy). — **Reversibility:** costly — behavior of a profile that is later frozen
- A beat that would overwrite the instruction at the current PC keeps today's ACTIVE_IMEM_WRITE refusal. Record this as an explicit exclusion from RSP-07: SYNTHESIS does not address the case, and none of the three microcodes needs it (overlay text starts at IMEM 0x288, the overlay load waits for the DMA inside the kernel, every mixer and `rdpq` DMA destination is DMEM, and the core's overlap test covers only the four bytes at PC). Because this narrows a never-cut requirement, write the exclusion into REQUIREMENTS RSP-07, the ROADMAP success criterion and the VER-08 limits in the plan that implements RSP-07, or the verifier reports gaps. — **Reversibility:** costly — relaxing it after the freeze needs new profile ids
- Gate the new behavior through two capability predicates. The DMA preflight status that today covers bank conflict, active PC and bad span is split without changing legacy ids.
- One authored guest ROM with a phase-offset sweep (offsets 0-255), wrong-overlay-id and single-flush controls, and IMEM and DMEM DMA commands; protocol-contract expectations are committed before any emulator run. A short DMA never collides with the next load and a sweep can miss the 6-tick idle race, so both need coverage assertions.
- DMA cases carry hand-derived exact ticks and bytes. Internal commands never load an overlay, so overlay loading is first exercised in Phase 14.

### Claude's Discretion
- Plan boundaries, test file names not fixed above and script internals.

</decisions>

<code_context>
## Existing Code Insights

### Traps the planner must handle
- `repo.rsp-no-hle` pins the bodies of the SP and RSP functions this phase edits; Phase 14 and 15 RSP edits hit the same seals, and old-profile tests pin the refusals being lifted. Gate every change on new profiles.
- At least eight test names fail on the ABI pins in a scratch 1.1 build: both Phase 11 and Phase 12 qualification harnesses, three `unit.core.api.*` names and three installed-consumer names.
- Container version mapping returns 1 for any state other than 26, and descriptor 14 left out of one version list silently drops fields from the profile hash.
- Mutant anchors must disambiguate duplicated source text.
- Rights and privacy: upstream bytes or text in a tracked file break UCODE-01. One report line that reproduced the upstream data banner (with two author handles) was redacted before the first commit; check any new test or table for the same.
- The Docker heartbeat design is untested against a hung engine; the full gate and the hosted pair have not been run after the directory move.
- `test_rsp_evidence.py`, run whole outside the gate, failed its selftest case in a scratch clone; cause not investigated.

### Integration points
- `scripts/qualify-phase10.py` to `qualify-phase12.py`, `scripts/check-abi.py`, `scripts/check-rsp-no-hle.py`, `scripts/list-membership-sites.py`, `fixtures/manifest.json`, `docs/abi/`, `docs/spec/`.

</code_context>

<specifics>
## Specific Ideas

- Claim wording from this phase on: "unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest".
- Never clone third-party N64 repositories; fetch named text files by raw URL at a pinned commit, hash-checked, into an ignored directory.
- n64brew wiki statements were read through a summarizing fetch tool: spot-check any quote before it becomes a cited source.
- The `n64-systemtest` BREAK source is unverified: the permission classifier denied a fetch of guessed raw URLs, and it was not retried. Do not fetch it by any other route. Non-self delay-slot BREAK behavior stays software policy unless the owner allows that one read.

</specifics>

<deferred>
## Deferred Ideas

- Compressed-audio (VADPCM) mixing: needs LQV elements 2-14 and VSAR elements 8 and 9 on a new profile.
- RSP set-plus-clear status write behavior (listed divergence).

</deferred>
