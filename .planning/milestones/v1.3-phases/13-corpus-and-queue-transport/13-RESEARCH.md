# Phase 13: Corpus and Queue Transport - Research

**Researched:** 2026-12-01
**Domain:** deterministic N64 emulator process tooling, pinned RSP microcode corpus, additive ABI 1.1 and one new provisional profile family, RSP BREAK/status/SP-DMA behavior, queue-kernel tracer
**Confidence:** MEDIUM-HIGH (this file consolidates the four decision reports; every item the reports label RUN or OBSERVED is repeated with that label; spot checks this session are marked)

Provenance tags used here: `[LENS-gate]`, `[LENS-corpus]`, `[LENS-abi]`, `[LENS-rsp]` = the four reports in this directory, with their own labels (RUN, OBS, CITED, INF, UNK) carried through; `[VERIFIED: path]` = opened and read this session; `[ASSUMED]` = not independently checked. Paths are repo-relative. No upstream byte or text appears in this file.

<user_constraints>
## User Constraints (from 13-CONTEXT.md)

The decisions section of `13-CONTEXT.md` is authoritative and is not reproduced word for word here (it is 16 KB and the planner must read it directly). Its locked content, in one line each:

### Locked Decisions
- Order and budget: GATE-03 first; other gate/process slices and carry-in pins; corpus; qualifier decoupling, ABI 1.1 and profile registration; RSP behavior; queue tracer last. Initial plan set at most 12; Phase 13 ceiling 17 including reviews and defect fixes; the part beyond 15 is a recorded G5 exception citing a never-cut id (RSP-06..08, UCODE-01..03, API-08); keep at least nine never-cut plans; 4-task and 40-plan caps never excused; Phase 14 at most 9 plans, Phase 15 at most 14. Gate and process work is not never-cut and must fit in the first 15.
- GATE-03: move Phase 10-12 directories to `.planning/milestones/v1.2-phases/` in one atomic commit with every re-pointing (five constants in four files, `check-api07-evaluation.sh`, `check-rsp-evidence.py` and its test, ROADMAP and AUTONOMY text). Lint `repo.planning-readers`. One `scripts/lint-plans.py <phase dir>`; five seeded violations; G5 exception is a fenced record; never-cut list lives in the lint. One `scripts/preflight.sh` plus one regex file; Docker bounded, 15 s of silence, distinct SKIP, never pulls; old per-phase preflights stay frozen. Inventory selftest becomes a constant 18 `ctest` processes asserted by itself, all six failing controls kept; record hosted step timings before and after.
- CARRY-01: new `core/tests/test_carry_pins.c` (two test names) plus six rows in `scripts/p10-mutants.py`; spec-derived expectations; re-derive the two LOD (3,7) literals by hand or label them regression pins.
- Corpus: 20 manifest rows (14 sources, 6 segments), no schema change, no `path` field; destination `build/fixtures/ucode/<pin>/` (ignored); literal 14-path list equals the rows; staged verification, no auto-repair; n64brew pin first, DragonMinded mirror at `e356bf3f` only after transport failure and only for pinned-hash bytes; CMake target `t64-ucode` depending on `t64-boot-fixtures`, reached by `add_dependencies`; one authored o32 `regdef.h`, one fixed recipe with asserts on, 4 KiB and kernel-prefix checks, register probe with seeded n32 negative; pin only six segments; UCODE-03 decode table authored from the specification and agreeing with a core probe; ledger is a committed TSV under `docs/spec/` with no raw instruction words, and includes register-access rows; kernel has no refused word; 28 rdpq words go to VID-10/Phase 15; the 11 mixer words are VADPCM, cut in writing with backlog and future-list entries.
- ABI 1.1: one `core/include` edit for the whole milestone (minor 0 to 1, `T64_STATE_CONTAINER_FORMAT_V3`, export comment for state 27, stale facade sentence, "bound at 1.0" line, container-version comment), no word "provisional" in any installed header; ABI 1.1 and package 1.1.0 as identity constants only (`project(VERSION)`, tags, channel unselected); committed 1.0 header and `compat10.c` under `tests/abi-1.0/`; qualifier tests use scratch records and the two `T64_ABI_VERSION - 1u` sites are fixed first, green at 1.0; family `...-si-v3` plus `-e4k`, `-e16k`, `-s32k`; descriptor 14, model 22, state 27, container 3; register first as a behavior-identical si-v2 copy; `t64_has_si_profile` gains the new state version; ids listed in `docs/abi/provisional-profiles.txt` with a written exception in `docs/spec/api.md` section 13 and a repo check; only two new state members (`rdp.dpc_active_end`, `rdp.dpc_pipe_open`); state 27 widens SetZImage at 0x00800000 and the importer depth range rule; extend the digest sweep first, run it from the preflight at each core wave.
- RSP: BREAK moves PC to the next architectural PC and clears delay state; SP_PC write while halted discards a pending branch; SP_STATUS write bits 25-31 ignored; policy `sp-dma-beat-priority-v1` (due conflicting beat commits, whole instruction stalls and is re-fetched, setup never conflicts, no new state, stalls are not refusals, name in `sp_model_version`, unqualified); full queue: DMA step commits, third request stalls; a beat over the instruction at PC keeps the ACTIVE_IMEM_WRITE refusal and is written as an exclusion into REQUIREMENTS RSP-07, the ROADMAP criterion and the VER-08 limits in the plan that implements RSP-07; two capability predicates; split the DMA preflight status; one authored guest ROM with offset sweep 0-255, wrong-overlay-id and single-flush controls, IMEM and DMEM DMA commands; expectations committed before any emulator run; hand-derived exact ticks and bytes for DMA cases; internal commands never load an overlay.

### Claude's Discretion
- Plan boundaries, test file names not fixed above, script internals.

### Deferred Ideas (OUT OF SCOPE)
- Compressed-audio (VADPCM) mixing: needs LQV elements 2-14 and VSAR elements 8 and 9 on a new profile.
- RSP set-plus-clear status write behavior (listed divergence).
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| GATE-03 | No gate reads `.planning/phases`; lint rejects new readers; gate passes after Phase 10-12 archived | Section R-GATE03; reader table; atomic commit rule |
| GATE-04 | Inventory selftest bounded `ctest` count, six controls kept, hosted timings before and after | Section R-GATE04 |
| GATE-06 | One preflight and one plan lint; Docker bound 15 s with SKIP; five seeded violations | Section R-GATE06 |
| CARRY-01 | Spec-derived tests kill six perspective-floor mutants and the W-5 payload mutant | Section R-CARRY01 |
| UCODE-01 | Fetch exactly the manifest-listed files; refuse wrong hash/size/missing/extra; no upstream bytes tracked | Section R-UCODE01 |
| UCODE-02 | Three microcodes build to identical digests on macOS/Clang and Linux/GCC; 4 KiB; prefix; o32 control | Section R-UCODE02 |
| UCODE-03 | Static scan lists each refused encoding or register access, each assigned or cut in writing | Section R-UCODE03 |
| API-08 | One additive ABI 1.1 amendment, 1.0-header consumer runs, no gate test pins live record at 1.0 | Sections R-API08a to c |
| CORE-07 | One profile family and one state/container version; ids provisional; digest sweep shows earlier ids unchanged | Section R-CORE07 |
| RSP-06 | BREAK resume incl. delay slot; status unused bits ignored; cited or recorded policy | Section R-RSP06 |
| RSP-07 | SP DMA completes while RSP executes under named versioned policy; progress test; exact bytes; unqualified | Section R-RSP07 |
| RSP-08 | Pinned queue kernel, authored guest, two flush/idle cycles, offset sweep, wrong-overlay control fails | Section R-RSP08 |
</phase_requirements>

## Summary

Phase 13 is a machine-semantics phase with a large process prelude. The four reports found no blocker and no owner stop. The code facts the plan rests on were read by the report authors; the run results (scratch-clone moves, a 1.1 ABI build, a 1195-word probe, the six segment digests on three hosts) are labelled RUN there. Nothing in this phase needs a new third-party tool: everything reuses scripts, checkers and CTest conventions already in the tree.

The dominant planning problem is size. The reports' slices add up to about 20 plans; CONTEXT caps the initial set at 12 and the phase at 17. Section "Plan decomposition" proposes 14 content plans plus 2 reviews plus 1 defect-fix reserve, with the first 12 in the initial set. The second dominant problem is atomicity and ordering: the directory move must be one commit with its re-pointing; the ABI header edit must be one commit with the record, goldens and id registration; every behavior edit must come after registration and state 27, and the tracer's expectations must be committed before pinned microcode first runs on the core.

**Primary recommendation:** Execute in the order gate (01-03), corpus (04-06), ABI/state (07-10), RSP (11-12), then tracer authoring and run plus reviews. Gate every behavior change on a new-profile predicate, label every emulator-recorded value a regression pin, and run the cheap checks (planning-readers lint, `check-rsp-no-hle.py`, mutant anchors, oracle authority, digest sweep) before each long gate.

## Contradictions and corrections found (read first)

1. **Initial-set arithmetic.** 13-CONTEXT merges slices to "at most 12 initial", but the merged content is still 14 plans (see decomposition). The lint rule the phase itself builds (INITIAL over 12 needs `gap_closure: true`) means plans 13-14 (tracer authoring and run) and the reviews must enter in a later planning pass flagged `gap_closure: true`, or the planner must cut the content further. This is an open decision (Open Question 1), not something the reports settle. The reports never state the sum.
2. **ROADMAP and REQUIREMENTS must change to match CONTEXT.** CONTEXT narrows RSP-07 (a beat over the instruction at PC keeps the refusal). The ROADMAP Phase 13 criterion 4 and REQUIREMENTS RSP-07 as written say DMA "completes while the RSP executes" with no exclusion; the verifier will report a gap unless the RSP-07 plan edits both and the VER-08 limits. Likewise the VADPCM cut requires a backlog line in ROADMAP and a future-requirements line in REQUIREMENTS; those edits belong to the UCODE-03 plan. [VERIFIED: .planning/REQUIREMENTS.md:61-63 shows RSP-07 without the exclusion; ROADMAP Phase 13 criterion 4 likewise]
3. **Phase 15 budget impact not in ROADMAP.** [LENS-corpus] D12 reserves about three numbered RSP plans in Phase 15 before VID-10 (VSAR 8/9/10, VMOV and VRCP family destination bits, LDV element 4). The Phase 15 ROADMAP block does not list them and Phase 15 is capped at 14. The UCODE-03 ledger must record them with their cut consequence (triangle refuses, passthrough triangles unaffected).
4. **Report vs CONTEXT, VSAR.** [LENS-corpus] says the core accepts raw VSAR elements 0-2 and writes the accumulator slice; a community article lists a different mapping than the pinned include (conflict between sources). CONTEXT correctly defers this to a Phase 15 research item. Do not decode VSAR 8/9 in Phase 13 or claim the mapping settled.
5. **Docker "15 s".** REQUIREMENTS GATE-06 reads "give up within 15 s"; the gate report designs a shared 15 s deadline for the quick probes and 15 s of silence (2 s heartbeat) for the compile container. CONTEXT locks "silence, not runtime". Write the selftest and docs to the CONTEXT reading.
6. **BREAK offset naming.** The reports describe the assertion path three ways (kernel 0x27c; BREAK at 0x280 in the delay slot of a branch at 0x27C; "PC 0x280, not 0x27C"). They are consistent: self-branch at 0x27C with BREAK in its slot at 0x280, and the cited rule gives halted PC = 0x27C. The wrong-overlay control expectation (SP_PC = 0x27C) holds only after the RSP-06 self-branch row is implemented, so it is a post-RSP-06 expectation.
7. **Hosted "after" timings cannot be produced inside a plan.** GATE-04 requires after-timings from a pushed head. Put the "before" rows in the GATE-04 plan and the "after" row in the review plan (or a recorded post-push note).
8. **Whole-file `test_rsp_evidence.py` fails its selftest case in a scratch clone** [LENS-gate, RUN, cause not investigated]. CTest runs one method only. Do not widen the registration; do not treat the whole-file failure as a regression from the move.

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Phase record archive and reader lint | Repo scripts and CTest (`scripts/`, `runner/CMakeLists.txt`) | `.planning` text | Gate must not read planning records |
| Plan lint, preflight | Repo scripts (not a gate step) | CTest selftests on generated temp trees | Process tooling, orchestrator-run |
| Corpus fetch and build | Build scripts and CMake custom target (`scripts/build-ucode.sh`, `core/CMakeLists.txt`) | `fixtures/manifest.json` rows, `tools/manifest` checker | Identity by hash, bytes stay in ignored `build/` |
| Refusal scan and ledger | Authored table plus probe test (core API) | `docs/spec/` TSV | Two classifiers must agree |
| ABI amendment | `core/include` public header plus `docs/abi` record | `scripts/check-abi.py`, install checks | One-way bound record |
| Profile registration and state 27 | Core (`core/t64_machine.c`, `t64_state.c`, `t64_digest.c`, `t64_internal.h`) | runner container format, decoders | Descriptor and state layout live in core |
| RSP BREAK, status, SP DMA arbitration | Core (`core/t64_rsp.c`, `core/t64_sp.c`) behind capability predicates | specs `docs/spec/rsp-profile.md`, `rsp-instructions.md` | Behavior of new ids only |
| Queue tracer | Authored CPU guest ROM (`fixtures/`) driven by public-API test | observer test, authored oracle | Guest-driven, independent expectations |

## Standard Stack

No external packages are introduced. The "stack" is the existing toolchain and conventions.

### Core (reuse; paths verified present this session unless noted)
| Tool | Path | Purpose |
|------|------|---------|
| Pinned Binutils 2.45 build | `scripts/build-boot-fixtures.sh`, target `t64-boot-fixtures` (`core/CMakeLists.txt` near line 204) | assembler, linker, objcopy for corpus and guest; do not edit the script (cache key hashes it) |
| Guest fixture template | `scripts/build-composite-fixture.sh` | pins, tool-stamp checks (`verify_prerequisites`), `--build`/`--qualify`, `t64_rom_pack` |
| Manifest | `fixtures/manifest.json` (43 entries today, [VERIFIED by load this session]), `fixtures/manifest.schema.json`, checker `tools/manifest/t64_manifest_check.c` | append rows; `--require-fixtures` |
| Oracle authority | `scripts/check-rdp-oracle-authority.py` (13 pinned files in `EXPECTED_CORPUS_PATHS` [VERIFIED: lines 37-51]) | `harness.rdp-oracle-authority` after every manifest edit |
| Inventory | `scripts/check-test-inventory.sh` (`PHASE10_TESTS`..`PHASE12_TESTS` blocks, `expected_names()` line 478, `run_mode_selftest` line 736) | add a `PHASE13_TESTS` block and label `phase13` |
| ABI record | `scripts/check-abi.py`, `docs/abi/{layout.c,header.sha256,FREEZE-CANDIDATE.md}`, `scripts/check-stale-freeze-text.sh`, `scripts/check-install.sh` | amendment mechanics |
| Digest sweep | `scripts/digest-sweep.py` | unchanged-id proof; not a CTest, runs from preflight |
| Mutants | `scripts/p10-mutants.py` (`repo.p10-mutant-anchors`, `--check-anchors`, `--run`) | CARRY-01 rows |
| RSP seal | `scripts/check-rsp-no-hle.py`, `repo.rsp-no-hle` (COST 48, `runner/CMakeLists.txt:182-190`) | reviewed seal update plus mutation control per RSP edit |
| Membership sites | `scripts/list-membership-sites.py`, `docs/spec/profile-membership-sites.txt` | regenerate; `repo.si-membership-sites` |
| Old preflights | `scripts/preflight-phase10.sh`, `-phase11.sh`, `-phase12.sh` and regex files | FROZEN (closed qualifiers list them in `TOOL_PATHS`); template for the new one is phase 12 |
| Test registration | `core/CMakeLists.txt` pattern at lines 1101-1135 (`add_executable`, `add_dependencies` to fixture target, `add_test(NAME unit.core.<x>.<case> COMMAND bin --case <case>)`, `set_tests_properties ... LABELS "unit;phaseNN" ENVIRONMENT ...`); repo-level checks in `runner/CMakeLists.txt` |
| Naming | `unit.core.*`, `unit.core.<cluster>.<case>`, `repo.*`, `harness.*`, `installed.*`, `install.*`, `controls.*`, `host.*` | follow existing prefixes |
| COST | `set_tests_properties(<name> PROPERTIES COST <seconds>)`; any new test over 10 s declares COST and its lane (G4) | expected new tests cost seconds, so none declared [LENS-corpus INF] |

### New files this phase creates (all reuse the conventions above)
`scripts/check-planning-readers.sh`, `scripts/lint-plans.py`, `scripts/preflight.sh`, `scripts/preflight-regexes.txt`, `scripts/build-ucode.sh`, `fixtures/ucode/include/regdef.h`, `fixtures/ucode/regcheck.S`, `core/tests/test_carry_pins.c`, `core/tests/test_rsp_dma_beat.c`, `docs/spec/rsp-corpus-refusals.tsv`, `docs/abi/provisional-profiles.txt`, `tests/abi-1.0/include/tendies64/t64_machine.h` and `tests/abi-1.0/compat10.c`, `fixtures/state/decode_container_v3.py`, `docs/spec/state-mutants-v27.txt`, a tracer guest source and builder, `<phase dir>/13-G5-EXCEPTION.md`.

### Alternatives considered (rejected by the reports/CONTEXT)
| Instead of | Could use | Why not |
|------------|-----------|---------|
| Moving machine records to `docs/evidence/` | keep move to `milestones/v1.2-phases/` | GSD finds archives only under `milestones/v<ver>-phases/` [LENS-gate, CITED gsd-core phase-locator] |
| New CI cache step for corpus | build once per job via `add_dependencies` | `check-ci-yml.sh` allows exactly one cache step and fixed run-line count |
| Header id macros | lookup strings only | each new define adds a `layout.c` pin and public surface |
| Provisional marker in id or descriptor text | data file plus api.md exception | removal would move hashes; header may not contain the word |

**Package Legitimacy Audit:** No external packages are installed in this phase. Package audit: not applicable (no npm, PyPI or crates additions). Scripts use stdlib Python and POSIX sh.

## Per-requirement guidance

For each: what must be true, locked approach, independent source of expected values, files, traps. "RP" = regression pin (recorded from the emulator, labelled, never cross-phase evidence).

### R-GATE03: archive v1.2 phases and stop reading `.planning/phases`
- **True:** (1) `.planning/milestones/v1.2-phases/{10-*,11-*,12-*}` exists, `.planning/phases/` holds only Phase 13+; (2) no tracked file in `scripts tools tests core runner host fixtures .github CMake*` matches the R1-R3 rules; (3) full gate green; (4) the lint's five-style seeds (slash, two quoted segments, comma pair, `find`/`glob` rooted at `.planning`, archive path outside allowlist) each fail.
- **Approach:** one commit (not `[skip ci]`) containing `git mv` of the three directories plus every re-point: `scripts/check-consumer-literals.py:72,87`, `scripts/qualify-phase10.py:64`, `qualify-phase11.py:75-76`, `qualify-phase12.py:91-92`, `scripts/check-api07-evaluation.sh` (`find` at :126 and selftest literal at :186), `scripts/check-rsp-evidence.py:495-501` (drop the `.planning/phases/05-*` candidate), `scripts/tests/test_rsp_evidence.py:41-80` (rewrite `test_owned_tables_survive_milestone_archive`: archive resolves; missing, symlinked or non-directory archive refuses; keep the name), and the "stay in `.planning/phases/`" sentences in ROADMAP.md and AUTONOMY.md. Next commit: `scripts/check-planning-readers.sh --with-selftest`, CTest `repo.planning-readers`, the first `PHASE13_TESTS` block plus `expected_names` entry, label `phase13`.
- **Independent source:** none needed (structural). The RUN evidence: unfixed move fails exactly the four named qualifier/literal names; with five constant lines changed 10 of 10 selected names passed; `pii-scan.sh --range` on the move commit gave 0 [LENS-gate].
- **Traps:** a docs auto-commit of the move without re-pointing turns four names red (stage everything, one commit, verify the index is not committed piecemeal by any GSD docs commit). Do not edit `tools/rights/pii-history-waivers.tsv` (history paths keyed by commit; allowlist it in the lint). Leave the "Phase 10 PIN-IMPACT.md section 11.3" text in `composite.runner-pins.json` and generated header text (changing moves bytes). Whole-tree rights and PII scans read `.planning` path-independently and are not readers. Do not move Phase 13. Machine-read Phase 13-15 records live under `docs/evidence/` or `fixtures/`; a Phase 15 wave-base file under `docs/evidence/` must join the milestone qualifier's `EXCLUDED_FILES`. Cheapest unknown check: run GSD phase lookup for 12 right after the move (archive lookup was read, not run).

### R-GATE04: bounded inventory selftest
- **True:** `check-test-inventory.sh` selftest runs exactly 18 `ctest` processes, asserts that count itself (fails if total differs, fails if no adjacent prefix pair exists), still fails all six controls (removal, duplicate, unexpected, disabled, empty, enumeration); final line reports `removal_controls=11 malformed_controls=5 ctest_processes=18`.
- **Approach:** per preset: one accept control; removals of first, middle, last and both members of the first adjacent prefix pair (e.g. `controls.inventory`/`controls.inventory-drift`); asan adds one `ASAN_ONLY` name; plus five malformed. Count = 6 + 7 + 5. Count `ctest` calls inside `compare_inventory`. Keep message texts; any text claiming "every name is removed" must change.
- **Source of expectation:** RUN: 717 `ctest` processes before (PATH shim), 77 s under load 29. Hosted before-timings (RUN, hosted logs): macOS selftest 61 s cold / 73 s warm, Gate total 553 / 499 / 471 s; Linux 24 s cold / 14 s warm, total 257 / 234 s (runs and heads in [LENS-gate] D4). Record in `docs/ci-reviews/LOG.md`. No `ci.yml` or `gate.sh` edit.
- **Traps:** all removals share one `comm -23` path so no failure class is lost; the 18 constant itself becomes a pin (a new test name in a later phase must not change it; it is per-preset constant). "After" timing needs a pushed head (see Contradiction 7). This plan must land before any core edit (the quadratic selftest grows with each new name).

### R-GATE06: one plan lint and one preflight
- **True:** `scripts/lint-plans.py --phase-dir DIR [DIR...] [--base REF] [--close]` reports TASKS (more than 4 lines matching `^\s*<task[ >]`), TOTAL (over 15), INITIAL (over 12 without `gap_closure: true`), MILESTONE (over 40 across dirs), DECIMAL, EMPTY, REQIDS (SUMMARY `requirements-completed` missing a PLAN id; `--close` also checks the ROADMAP list), ORACLE (`files_modified` or `git diff --name-only REF` hits the 13 pins; import `EXPECTED_CORPUS_PATHS`), PRIVATE (delegate to `pii-scan.sh --tree`, which acts on the cwd repo). The five required seeds are TASKS, TOTAL, REQIDS, ORACLE (seed with `core/tests/test_rdp_copy.c`), PRIVATE; plus a clean control and G5 accept and refuse controls. CTest `repo.plan-lint-selftest` lints only generated temp trees. The G5 record `<phase dir>/13-G5-EXCEPTION.md` has one fenced `g5-exception` block (`phase`, `max_plans`, `max_initial`, `date`, one line per over-cap plan `<plan id> <requirement> <reason>`); accepted only if the phase matches, plans do not exceed `max_plans`, at least as many plans are listed as exceed the cap, each listed plan's `requirements` include its cited id, and that id is in the lint's never-cut table (Phase 13: RSP-06, RSP-07, RSP-08, UCODE-01, UCODE-02, UCODE-03, API-08). TASKS, DECIMAL, ORACLE, PRIVATE and the 40 cap are never excused. Output prints "G5 exception used: N plans".
- **Preflight True:** `scripts/preflight.sh [--phase-dir DIR] [--no-replay] [--base REF] | --selftest` plus `scripts/preflight-regexes.txt`. Steps: oracle-authority, ctest-counts, guards (planning-readers, `check-rsp-no-hle.py` run directly, mutant `--check-anchors`, plan-lint when `--phase-dir`), host-load, head-ci, timeout-audit, pii, linux-compile, post-gate-replay, a merged `cheap` regex, and a label loop over every `PHASE<NN>_TESTS` block with NN >= 13 against `ctest -N -L phaseNN -FA .`. Every external call that can hang (`docker info`, `docker image inspect`, both `docker run`, `gh run list`) is bounded by a Python helper with process-group kill (system `timeout` on this host is Homebrew's; do not assume it). Docker rule: probes share a 15 s deadline; the compile container prints a 2 s heartbeat; 15 s of silence is a hang; absent, silent or image-not-on-disk gives `linux-compile SKIP (<reason>)`, never `ok`, never a pull; a compile error still FAILS; final line `PASS (1 skip)`.
- **Selftest:** `repo.preflight-selftest` (no configured build needed): stub docker that sleeps with bound shortened to 1 s for the test only, asserts SKIP; asserts the default is 15; run the real 15 s bound once and record elapsed time.
- **Traps:** old preflights stay frozen and are not edited (closed qualifiers hold them in `TOOL_PATHS` and their hermetic tests require them tracked: `qualify-phase10.py:101`, `qualify-phase11.py:127`, `qualify-phase12.py:153`). Count-file staleness of old preflights is accepted. TASKS must count `<task` followed by space or `>` (plain `<task` also matches `<tasks>`). The lint takes the directory as an argument, so it is not a `.planning/phases` reader. Seeds built from fragments at run time so the PRIVATE seed does not itself trip the scan. The heartbeat design is untested against a real hung engine; the first real run is the evidence.

### R-CARRY01: spec-derived kill of six floor mutants and the W-5 payload mutant
- **True:** `unit.core.carry.perspective-copies` and `unit.core.carry.video-payload` pass on the clean tree; each mutant applied alone (rgba8 S and T: decrement replaced by `(void)remainder` at `core/t64_rdp_tmem.c:1218-1221`; projection S and T: same form at `core/t64_rdp_raster.c:556-557`; texture `from_major`: floor replaced by `/` at `core/t64_rdp_raster.c:495`; W-5: `digest_bytes` replaced by `(void)slot` at `core/t64_digest.c:843-846`) is killed by the named case; no sealed RDP body, digest walker, pinned row or pinned file is edited.
- **Independent source of expected values:** `docs/spec/rdp.md:197-203` (floor division from the edge anchor, `floor(S*65536/W)`), `:217` (LOD from adjacent corrected differences, minimum 0.5, integer log2), `:275` (5551 packing), `:315-345` (combiner), W0 bit text; `docs/spec/machine-contract.md:385,433,1044` (retained slot bytes up to each length hashed, drained slots included). Authored texel as VG-04: `((x+1)<<11) | ((y+1)<<6) | (((x+y)&31)<<1) | 1`. Six vectors (rgba8 S/T, major S/T, LOD S/T, with observed pixels (1,4), (3,7) and outside (6,4)=0xa5a5) are tabulated in [LENS-gate] D7; the planner copies them into the plan. Hand logic: major case uses dx = 1 LSB and displacement -2.5, so floor gives base-3 (texel 5) and truncation base-2 (texel 6); LOD S at (1,4) equals -1, next-x 262142, W = 2: floor gives a difference of exactly 131072 (level 1), truncation 131071 (level 0).
- **Regression-pin status:** the LOD (3,7) literals (`5c47` S, `7507` T) were derived after a first emulator run in the prototype. Per CONTEXT: re-derive them by hand before the test lands or label them regression pins. The drained-slot payload flip was not prototyped.
- **Traps:** W-5 already fails the full gate (15 of 354 names, partly recorded pins) [LENS-gate RUN]; CARRY-01 adds a spec-derived kill, it does not close an unprotected hole; state that in the record. Mutant anchors must be unique (`TMEM_V4_PERSPECTIVE_HEAD` repeats; `from_major` repeats in `shade_channel`: anchor on the preceding `words[offset + 5u]` line); `repo.p10-mutant-anchors` enforces. Helpers are copied from the unpinned `core/tests/test_vg_gaps.c`, never included. Fixture dependency and environment as `unit.core.vg.*` ([VERIFIED: core/CMakeLists.txt:1101-1135] `add_dependencies(test_vg_gaps t64-rdp-fill-fixture)`, `LABELS "unit;phase10"` with `T64_TEST_IPL3_PATH` and `T64_TEST_RDP_FILL_PATH`); new names use label `phase13`, not `phase10`.

### R-UCODE01: fetch and admit
- **True:** the fixture build creates `build/fixtures/ucode/<pin>/` containing exactly the 14 listed files (13 closure files plus the licence file; 292,090 bytes total [LENS-corpus]) and refuses wrong hash at equal size, short, long, missing, extra file, extra nested entry, symlink, row removed, row added, each with its own message; `git ls-files` contains no upstream byte (no tracked file's sha256 equals a corpus source or segment digest).
- **Approach:** 14 `ucode-src-<name>` rows (`source.repo` `n64brew/libdragon`, upstream `source.path`, toolchain `libdragon@<40-hex pin>`), all `cleared`/`cleared`, `["build-only"]`, `regression-pin`, `profile: "build-input"`; no `path` field (the manifest checker permits `path` only with `commit`: M-BYTES-NOT-PERMITTED). Two anchors: a literal 14-path list in the builder AND equality with the set of `ucode-src-*` rows (shrinking the manifest cannot shrink the check). Download into `mktemp` staging, verify the whole set (regular file, no symlink, size, then sha256, no extra entry), then rename; a bad existing directory is refused, never repaired. URLs: primary raw URL at the n64brew pin; second the DragonMinded mirror at `e356bf3f56f7afbf7e5246329562f145965cfdfc` only after a transport failure, only for pinned-hash bytes (the pin itself is 404 there; all 14 matched at `e356bf3f` [LENS-corpus RUN]). HTTPS only, timeouts, size cap. Test with a fake `curl` on PATH; no production URL override. Plan must re-verify the mirror match or drop the fallback.
- **Pin values:** the full pin is in `13-CONTEXT.md`/[LENS-corpus] D4 (`98154dafd5ac50e74ee09a5de1035d24a53f54f0`).
- **Traps:** preprocessed `.s` keeps upstream comment lines with author addresses (RUN): nothing under `ucode/` enters `build/evidence` or any upload list; tool stderr goes to a log with a sanitized tail. Absent files and no network is a hard failure, not a skip. No new `actions/cache` step; `ci.yml`, `gate.sh` and `build-boot-fixtures.sh` untouched. Appended manifest rows: run `harness.rdp-oracle-authority` at once (RUN: 63 entries, errors=0 with probe rows). The 14 source rows land with the builder; segment rows land after the authored header and builder commit.

### R-UCODE02: build and identity
- **True:** `rsp_queue`, `rsp_mixer`, `rsp_rdpq` build to the digests below on macOS/Clang and Linux/GCC; text and data each at most 4096 bytes; both overlays begin with the kernel's 648 text and 512 data bytes; a register probe rejects n32 numbering.
- **Expected values (orchestrator falsifier, RUN; they are the pinned segment digests, not emulator output):**

| Microcode | text bytes, sha256 | data bytes, sha256 |
|---|---|---|
| rsp_queue | 648, `71f2d919a312a7c471e904ee81bb46b389b997ab6861d9593cb4aa3a3dadc4a6` | 512, `12f20f9751b831c05b1028285a6e8778ff58dcb7b5a5decef9255ae6393d6cd5` |
| rsp_mixer | 3360, `4fb6089871c52d4b37d8ff1b354bd6558004bd2e1aebef2925e3dbbc3f08b401` | 736, `f47d70f6e0a23cf3c6cd96718c02f31c5cf1bcacfe2e455c3fb8f8e029be42fd` |
| rsp_rdpq | 3768, `f0e92f2c072e2eeeb4962984b4086a0c4ddbb40e4f76485ddb69284c18beeb47` | 1096, `1aca00835bad84316c16b552016f9e5a6e8da4ed39ff9c148c9bce79e9876c7e` |

  [VERIFIED: .planning/research/v1.3-fanout/SYNTHESIS.md:18-22]
- **Fixed recipe** [LENS-corpus D6, RUN]: preprocess each of `src/rspq/rsp_queue.S`, `src/audio/rsp_mixer.S`, `src/rdpq/rsp_rdpq.S` with the host `cc -E -P -x assembler-with-cpp -nostdinc -undef -D__ASSEMBLER__` and include paths to the authored header directory and the fetched `include`; assemble `mips64-elf-as -march=mips1 -mabi=32 -EB --fatal-warnings`; link `mips64-elf-ld -m elf32ebmip -EB -T <fetched rsp.ld> --gc-sections`; `objcopy -O binary -j .text` (and `.data`). Asserts must stay on: no `NDEBUG` (with it text is 600/3296/3676, not the pinned sizes). Without `__ASSEMBLER__` the build fails. Unset `CPATH` and `C_INCLUDE_PATH` (INF: they bypass `-nostdinc`). Authored `fixtures/ucode/include/regdef.h` maps o32 names (`zero AT v0 v1 a0-a3 t0-t7 s0-s7 t8 t9 k0 k1 gp sp s8 ra`, and `fp` = `$30`) to `$0-$31`; written from the convention, no newlib text.
- **o32 control (D8):** an n32 header builds all three silently with identical data digests and only text differing, so the control is an authored `fixtures/ucode/regcheck.S` using all 32 names, assembled with the same header and flags, compared with hand-written literal words, plus a seeded temporary n32 header that must be refused. Controls for size: 4097-byte input, flipped prefix byte, short overlay (all temporary, deleted).
- **Cross-host:** pin only the six segments (never `.s`, `.o`, `.elf`). RUN: GCC 13.5.0 (x86_64 image) and Ubuntu GCC 13.3.0 (aarch64 act image), network disabled, gave preprocessed text differing from Apple clang only in whitespace; all six segments byte-identical when assembled with the same macOS Binutils. The Linux-built assembler is unproven until hosted `gate-linux` runs (INF).
- **Traps:** segment rows carry no path, so `gov.manifest.repo` cannot check them; the builder compares the six digests to the rows. Segment `build.recipe` carries flags and a content hash of the authored header and builder. CMake: `t64-ucode` is a custom target (not ALL; custom targets here are not ALL by default: [VERIFIED: core/CMakeLists.txt:204 `add_custom_target(t64-boot-fixtures DEPENDS ...)` has no ALL]) so reach it by `add_dependencies` from a test executable or ALL; nested install-check builds use `--target t64_core` and must not rebuild the corpus ("once per job").

### R-UCODE03: static scan, probe, ledger
- **True:** an authored table (mnemonics and fields, transcribed from `docs/spec/rsp-instructions.md` and primary encoding tables, not from the core) and a probe test (put each distinct word in IMEM on the target profile, issue one tick, record outcome and reason) agree; the committed ledger `docs/spec/rsp-corpus-refusals.tsv` lists every refused item with microcode, text offset, upstream label, mnemonic, field, requirement, phase, status (`open`, `closed`, `cut`), consequence; no raw instruction word or disassembly.
- **Findings to encode (RUN, [LENS-corpus]):** 1195 distinct words of 1944 (162+840+942); 0 disagreements between table and probe on `si-v2-s32k`; refused words 39 = kernel 0, mixer 11, rdpq 28. Mixer 11 (LQV elements 2-14: 7; VSAR raw 8/9: 4) are all in the VADPCM decompress routine: cut in writing (consequence: compressed waveforms refuse; AUD-04 uses raw PCM; backlog and future-list entries; VSAR support arriving with VID-10 does not restore VADPCM). rdpq 28 (VMOV 10, VRCPH 5, VRCP 3, VRCPL 1, VSAR e=8 4, e=9 4, LDV element 4: 1) are triangle assembly: assigned to VID-10 / Phase 15, implemented before it; cut together with VID-10 (consequence: triangle command refuses, passthrough triangles unaffected). Register rows (BREAK resume RSP-06; status writes at kernel 0x158 and 0x128 RSP-06; DMA RSP-07; DPC START and END VID-08; DP register unavailability on non-RDP profiles CORE-07; mixer LTV alignment cut with VADPCM) each name the consequence if VID-10 is cut. CONTEXT says the kernel has no refused word; the register rows are still kernel rows.
- **Probe profile:** it starts on `si-v2`; the registration plan re-points it to the new family (note the plan dependency: UCODE-03 can land before registration only with this re-point recorded). The kernel's DP accesses refuse on `rsp-functional-v1`, so the new family derives from an RDP-capable profile.
- **Controls:** probe first retires a known word; a seeded reserved word is reported; dropped row, extra row, wrong field each fail. Test rule: `open` plus `cut` rows equal probe refusals; `closed` rows retire.
- **Traps:** the table was written after reading the core, so its independence is weak (say so in the plan; the spec ledger, not the core, owns mnemonic and field names). Silent semantic gaps in accepted opcodes are invisible to the scan: list as a VER-08 limit. Defects the scan cannot see (VSAR raw 0-2 write-back; VMOV accumulator behavior vs the cited descriptions) are Phase 15 research items (do not fix here). Not under `.planning/` (GATE-03).

### R-API08: ABI 1.1 amendment (three plan segments)
**(a) Decouple, green at ABI 1.0, committed before the bump.** Eight names fail on a scratch 1.1 build [LENS-abi RUN]:

| CTest | Pin | Fix | When |
|---|---|---|---|
| `harness.phase12-qualification` | `test_phase12...py:1087, 1208-1215` call `freeze_binding()` on the live record (`qualify-phase12.py:169-171,488`) | scratch repo | before |
| `harness.phase11-qualification` | `test_phase11...py:1034` live `amendments == "0"` | drop or scratch | before |
| `unit.core.api.handshake` | `test_api_struct_size.c:117` `T64_ABI_VERSION - 1u` | explicit major-0 value | before |
| `installed.consumer.ops-handshake` | `ops.c:405` same arithmetic | same | before |
| `unit.core.api.abi-version` | `test_api_surface.c:24` literal minor 0 | 1 | with bump |
| `unit.core.api.abi-major-rule` | `:72` `version_of(1,0)` | derive | with bump |
| `installed.controls.version-mismatch-minor` | requests 1.1 | 1.2 | with bump |
| `installed.controls.version-mismatch-patch` | requests 1.0.5 | 1.1.5 | with bump |

The decoupling edits touch the same two qualifier tests GATE-03 re-points: land GATE-03 first. Prove green with a scratch 1.1 seed. `harness.phase09-qualification` failing in a scratch copy is a missing-history artifact, not an ABI pin (INF).

**(b) Baselines (before any core edit).** Extend `scripts/digest-sweep.py`: add the four si-v2 ids to `SHIPPED_IDS` (today 21, si-v2 is not compared), fix `SI_IDS = SHIPPED_IDS[-4:]` at about :90 (it would silently shift), add the composite and title ROMs to both candidate lists; base = full 40-hex Wave 0 commit; new ids via `--head-extra-id`; 0 differences required at each core wave (run from the preflight). Commit `tests/abi-1.0/include/tendies64/t64_machine.h` (bytes of the bound 1.0 header; the report records the file's `header.sha256` listing prefix `4524c0c3...8020c3`; confirm against `docs/abi/header.sha256` at plan time) and `tests/abi-1.0/compat10.c`; a new `check-install.sh` action compiles it with plain `cc -I` of the frozen directory only and links the installed archive. Assertions: compile-time `T64_ABI_VERSION == 0x00010000`; at 1.1 runtime `t64_abi_version() == 0x00010001`; create with 1.0 accepted; composite case on si-v2 reaches the pinned digest; lookup and create of a new id by string; create with 1.2 refused; a hash check of the frozen header; negative control: the same file against the installed header fails the compile-time assert. Do not assert equality of the two versions (RUN: `smoke` fails only its equality handshake). Trap: `check-install.sh:621` globs `tests/installed-consumer/*.c` for `plain-cc`; keep `compat10.c` under `tests/abi-1.0/`.

**(c) The coupled commit (one commit; one-way).** Header edits only in `core/include/tendies64/t64_machine.h` and `t64_facade.h` (comment): minor 0 to 1 ([VERIFIED: t64_machine.h:43] `#define T64_ABI_VERSION_MINOR UINT32_C(0)`), one new constant `T64_STATE_CONTAINER_FORMAT_V3 "t64.state-container.v3"` beside V1/V2 ([VERIFIED: t64_machine.h:696,710] V1 is `"t64.state-container.v1"`, V2 `"t64.state-container.v2"`), export comment extended to state 27, container-version comment at about :702 (false at 27/V3), the "bound at 1.0" line, the stale facade sentence (`t64_facade.h:7-8`), and no word "provisional" (`scripts/check-stale-freeze-text.sh:17` fails it). Package version at `core/CMakeLists.txt:160` ([VERIFIED] `VERSION 1.0.0 COMPATIBILITY SameMajorVersion`) to 1.1.0; `project(VERSION)` unchanged; no tag. Record: `docs/abi/{layout.c,header.sha256,FREEZE-CANDIDATE.md}` (dated row, block, prose "1.0" and "hosted pair ... next push"). Order is a trap: edit header and package; `layout --write`; add the dated row FIRST; build, install; `freeze --write` (it copies the row count into `amendments:`; any other dated table row counts too: `AMENDMENT_ROW_RE` about :718 of `check-abi.py`). `check-abi.py` itself needs no change (RUN: findings=0, freeze selftest 37/37). api.md sections 2.1-2.3, 10.4, 13, 14, 15, 16 updated; name "new constant" in the amendment row (section 13 lists no such class). Register all four ids in the same commit (section 13 ties id and minor), as a behavior-identical copy of si-v2. Prove the staged patch in a scratch clone first (as the Phase 12 bind did). Record in STATE.md that 1.1.0 follows the 2026-11-26 identity-only decision under api.md section 14. `host/CMakeLists.txt:21` and the consumer keep requesting 1.0.

**Independent source:** `docs/spec/api.md` sections 13 and 14 (additive classes, identity-only versioning), the committed 1.0 header, hand arithmetic for version words. **Review the header text for the whole milestone before binding**: any later installed-header text change, even a comment, forces ABI 1.2.

### R-CORE07: profile family, state 27, container V3
- **True:** four new ids (`ntsc-cart-4m-openipl3-rdram-b-t1-si-v3`, `-e4k`, `-e16k`, `-s32k`; descriptor 14, model 22, state 27, domain `t64.state.si.27`, container word 3) register as si-v2 behavior copies; same authored guests on si-v2 and si-v3 give equal video, audio and save bytes before any behavior change; digest sweep shows 0 differences for all earlier ids; ids are listed in `docs/abi/provisional-profiles.txt`; a repo check requires each row to be a registered id and Phase 15 close requires zero rows.
- **Plumbing sites (all must list descriptor 14 / state 27 or fields silently vanish from the profile hash):** `state_container_version_for` returns 1 for any state other than 26 (`core/t64_state.c:123`): 27 needs 3; `state_version_registered`, `state_domain_for` (about `t64_state.c:2956-2972`), `state_read_rdp*`, digest `has_v26_state`, hidden-depth sidecar (add a "has depth-state" predicate covering v26 and v27); `core/t64_machine.c` text validation and `write_profile` (about 1880-1920, 2077-2127), create/storage tuples (2796-3000), id helpers and lookup (1462-1516, 2471-2640), the create rule at about 2803 ("13 means si-v2 ids"); `core/t64_isviewer.c`; literal tuples in `core/t64_internal.h`; `t64_has_si_profile` gains the new state version (CONTEXT: this settles DP reach through the SI, VI filter v9 and RDP/VI predicates); `scripts/list-membership-sites.py:28` token list (add v27 and capability predicate names, regenerate `docs/spec/profile-membership-sites.txt`, about 90 lines today); runner closed format set and pairing (`runner/t64_real.c` about 1195 and 2548, `runner/t64_supervisor.c` about 677: add (27, V3), state import stays 25-only), new `fixtures/state/decode_container_v3.py`, v1/v2 decoders untouched.
- **State members (only two):** `rdp.dpc_active_end` u32 and `rdp.dpc_pipe_open` bool, with digest, export, import rows and range rules in Phase 13, read by behavior in Phase 15. Importer: END aligned and in range; `current <= active_end`; the idle/in-flight event rule (`t64_state.c` about :2640) must allow "pipe open, idle, no event"; `set_refusal` and reset clear both. State 27 also widens the SetZImage 0x00800000 refusal (`core/t64_rdp.c` about :471) and the importer depth range rule (`t64_state.c` about :1812-1816). Re-check the "no new member" inference against every Phase 13-15 behavior at the state plan (CONTEXT).
- **Tests to add:** `unit.core.digest.v27-completeness` (flip every v27 member including both new ones), `v27-strip-differential` (against v26; needs a second "new span" level beside `hash_u32_new`), profile identity under descriptor 14 (every text and version mutation changes the hash; a pinned id refuses other bytes), predicate matrix over 29 ids, export/import round trip with non-zero injected new members, `docs/spec/state-mutants-v27.txt` and mutants that omit each member from digest, export and import; run `scripts/check-state-field-use.py --check` for the two members.
- **Traps:** `core/tests/test_profile_v26.c:647` uses `...-si-v3` as an unregistered id (rename before registering; `:409` lists 14 as foreign for si-v2, still foreign). Descriptor text fields (`boot_status`, `sp_register_policy`, `dma_visibility_policy`, `sp_model_version`, `ai_policy`, `rdp_work_policy`) are 64 bytes; change each text in the commit that implements the behavior (new-id hashes move several times while provisional). Phase 13/14 pins on new ids are regression pins re-recorded as behavior commits land, never cross-phase evidence. New CTest names need their own block and label (not `phase11`/`phase12`: label equality checks). Behavior edits to `write_rsp_status`, `t64_rsp_issue_event`, SP, RDP and AI bodies move `check-rsp-no-hle.py` seals; registration alone should not (INF).

### R-RSP06: BREAK resume, SP_PC write, status unused bits (new ids only)
- **True:** policy `sp-break-resume-v1`: BREAK retires, sets HALT|BROKE (interrupt if INTR_BREAK), sets PC to `delay_slot_pending ? delay_target : (pc+4)&0xffc`, clears `delay_slot_pending` and `branch_bubble_pending`; clear-halt fetches from PC with no PC write. An accepted SP_PC write while halted clears both delay flags. SP_STATUS writes mask the command with `0x01ffffff` for both origins before acting; the raw word stays in the bus trace; legacy ids still refuse.
- **Expected values (cited or policy):**

| Case | PC after halt | Basis |
|---|---|---|
| Straight line at P | P+4 | CITED: pinned `include/rsp_queue.inc` runs on after BREAK; `src/rspq/rspq.c` wakes with status writes only; wiki Interface halted-PC description |
| Self-branch at A, BREAK in its slot | A | CITED: `src/rsp.c` detects an assert as the word after SP_PC being the BREAK-in-slot form |
| Taken branch to T, BREAK in slot | T | software policy |
| Not-taken branch at B, BREAK in slot | B+8 | software policy |
| JAL or JR, BREAK in slot | target, link already written | software policy |
| Branch to T, BREAK at T (not in a slot) | T+4 | straight-line row |
| BREAK at 0xFFC | 0x000 | CITED wiki CPU_Core wrap plus straight-line row |

  Status bits 25-31: the pinned include comments that SP_STATUS uses only 25 bits (RSP origin cited); the wiki marks bits 31-25 unused (does not say "ignored"); CPU-origin is software policy. Set-plus-clear stays as is and is listed as a divergence (wiki says prior value kept; core says set wins; `docs/spec/rsp-profile.md:42`).
- **Files:** `core/t64_rsp.c` (BREAK at about :2416-2425), `core/t64_sp.c` (`write_rsp_status` about :737-747, SP_PC write about :853-872), `core/t64_internal.h` (predicate), `docs/spec/rsp-profile.md` (BREAK about :60), `docs/spec/rsp-instructions.md:16`, `scripts/check-rsp-no-hle.py` seals (reviewed update plus mutation control), `docs/spec/profile-membership-sites.txt`, test inventory, `core/tests/` new file(s). RED tests first, then implement.
- **Traps:** old-profile tests pin the refusals (`test_rsp_control.c:1733-1866` stays unchanged; do not edit `test_rsp_control.c` expectations). `repo.rsp-no-hle` rejects identifiers containing `ucode`, `microcode`, `hle`, `task*` or `signature` in `t64_rsp.c` and `t64_sp.c`. The n64-systemtest BREAK source was not verified and must not be fetched by any route; non-self delay-slot cases stay software policy and are labelled so. Wiki quotes passed through a summarizing fetch: a reviewer reads the two pinned oldids (RSP Interface oldid 5376, CPU Core oldid 5539) once before the text is cited.

### R-RSP07: SP DMA arbitration `sp-dma-beat-priority-v1`
- **True:** per RSP opportunity on new ids (rules from [LENS-rsp] D4): halted, or DMA step NONE/SETUP: unchanged (setup never conflicts). Conflict = beat due AND (IMEM bank and this opportunity fetches) OR (DMEM bank and the decoded instruction or pair does a scalar or LWC2/SWC2 access). On conflict: commit the beat, retire nothing, PC/delay flags/registers/ready ticks/CP0 unchanged, `stall_slots` +1, whole instruction (and partner) re-fetched and re-decoded next opportunity. No conflict: beat commits first, then instruction. Dependency stall with a beat due commits the beat. Unsupported word with an IMEM beat due stalls and is not classified. A stall in a delay slot keeps pending state. Length/count/skip, bank wrap, 12 setup per descriptor, promotion, DMA_BUSY and DMA_FULL unchanged. Full queue: due DMA step commits, MTC0 stalls one slot (new diagnostic stall reason) and retries; invalid span and token exhaustion stay refused. Arbitration stalls are not refusals: outcome `ATTEMPT_NONE`, stall reason `BANK_CONFLICT`, refusal reason NONE on new ids (legacy `REFUSED`); `runner/t64_rsp_diagnostic.c` about :540 counts otherwise. Exclusion: a beat over the instruction at the current PC keeps the `ACTIVE_IMEM_WRITE` refusal (`core/t64_sp.c:539-547`; neither commits, repeats every opportunity); write it into the policy text, REQUIREMENTS RSP-07, the ROADMAP criterion and the VER-08 limits. Name `sp-dma-beat-priority-v1` appears in `sp_model_version` (CONTEXT; the report's example string is `rsp-functional-issue-dma-beat-priority-divider-integer-v2`, under 64 bytes; verify length at plan time).
- **Independent expected values:** hand-derived exact ticks and bytes from [LENS-rsp] D10: **A** two queued, skip/count (tick 12: retired 12, BUSY and FULL; 13-16 IMEM beats, 4 stalls; 17-28 setup 2; tick 29 DMEM beat and instruction both; retired 25, `$1`=25, PC 0x064, stalls 4, DMA idle; IMEM 0x800..0x81F = bytes 00..0F then 18..27; DMEM 0x200..0x207 = 28..2F; guard bytes and RDRAM unchanged); **B** DMEM-out vs store (stalls 2, sw retires at tick 15; B' sw at PC 0x2C during setup: no stall); **C** active-PC refusal (cursor 0 at tick 40, retired 12, PC 0x030) and **C'** destination 0x038 (stall at 13, retire 14, 15, addiu 16, BREAK 17: `$3`=7, PC 0x040); **D** delay slot (stall 13 with delay state intact, slot 14, bubble 15, `$3`=9, PC 0x088, stalls 2); **E** bound (2048 B to IMEM 0x800: 13th instruction retires at tick 269, stalls 256); **F** full queue and **G** RSP-issued DMA with busy-poll (assert bytes, halt, non-wedge; no tick values). All derive from the policy rules plus the documented 12-opportunity setup and one-tick instruction cost (`docs/spec/cpu-timing.md`), so they are hand arithmetic from the policy, not recorded emulator output. Because the policy is itself chosen software behavior, label every expectation "policy-derived, unqualified against hardware".
- **Files:** `core/t64_sp.c` (about :456-557), `core/t64_rsp.c` (about :1459-1486 bubble, :2074-2096 unsupported, :2129-2156 dependency, :2158-2193 issue), new `core/tests/test_rsp_dma_beat.c`, specs `rsp-profile.md` (DMA about :99-130), seals in `check-rsp-no-hle.py` (`t64_sp_rsp_dma_preflight`, `t64_sp_rsp_dma_commit` named). 
- **Traps:** `t64_sp_rsp_dma_preflight` returns the same status for bank conflict, active PC and bad span; callers treat all as "conflict": split under the predicate and keep legacy results (an existing test calls it directly). Two capability predicates (resume policy covering BREAK, SP_PC and status; DMA policy covering arbitration) and the descriptor text change in the commit that implements each. Later-found IMEM DMA that overlaps a waiting PC in Phase 14/15 microcode is a ledger item (log the destination of every IMEM descriptor). Progress bound: consecutive arbitration stalls of one instruction at most the beats of the active descriptor (INF).

### R-RSP08: queue tracer
- **True:** an authored CPU guest ROM drives the pinned kernel: setup contract (below), two flush/idle cycles with expected signals, a phase-offset sweep 0..255 (computed jump into a nop sled), wrong-overlay-id control that the success checker reports as FAIL, single-flush control that loses at least one second write, IMEM-destination and DMEM-source DMA commands.
- **Setup contract (from `src/rspq/rspq.c`, `rspq_internal.h`, `src/rsp.c` at the pin, via [LENS-rsp] D9):** copy kernel text/data to 8-aligned uncached RDRAM; SP halted, SP_PC 0; DMA text to IMEM 0 (len 647), data to DMEM 0 (511), 223-byte state image to DMEM 0x008, a 16-byte dummy header to DMEM 0x200; wait for DMA idle between transfers. `rsp_queue_t` is 224 bytes at DMEM 0x008..0x0E7 with the field offsets listed in [LENS-rsp] D9 (patch lowpri 0x078, highpri 0x07C, queue pointer 0x0E0 = lowpri, RDP buffers/current/sentinel with a 64 KiB buffer, `data_rdram[0]` = physical dummy state). Signals SIG2 syncpoint, SIG3/4 high-priority, SIG5/6 buffer done, SIG7 more. Start: `SP_STATUS = 0x00D2AA00`, SP_PC = 0, `SP_STATUS = 0x5`, wait HALT. Queue zeroed, 8-aligned, at least 256 zero bytes after the last command (kernel over-reads), first word of each command written last; flush = `0x01000005`, at least 10 nops, again. Omit DP register setup (no driven command touches DP). Internal commands only: Noop `0x01000000`; WriteStatus `0x06000400`, `0x06001200`; TestWriteStatus `0x08004010` + `0x00000200`; Jump `0x02`|addr; Call `0x03`|addr; Ret `0x04000000`; DMA `0x05` forms with flags `0x0000000C` (IMEM arbitration, sync in to IMEM 0x1800, 64 B) and `0xFFFF8000` (async DMEM 0x080 out, 64 B; 16 B is too short to collide, INF). Not driven: RDP commands 0x09-0x0B, highpri SwapBuffers (record it).
- **Expected values committed before any emulator run (protocol contract plus cited policy; SIG_MORE bit 0x4000 masked):** boot idle SP_STATUS 0x3003, SP_PC = symbol `wakeup` (0x018), DMA idle; cycle 1 syncpoint 0x3283 with MI SP pending, after CPU write 0x2008 -> 0x3083 and pending clear; cycle 2: 0x3303 then 0x3103, SP_PC 0x018; memory: IMEM 0x800..0x83F = authored bytes, DMEM 0x0E4 = 0, overlay table unchanged, RDRAM out = an authored DMEM source region followed by 32 zero bytes (the report's version used the upstream data banner; **do not reproduce it** — use an authored source region or have the observer compare against the fetched segment at run time); each swept offset: exactly two syncpoint edges, then HALT, BROKE, PC 0x018, SIG2 clear; wrong overlay id `0x10000000`: no syncpoint, SIG0 clear, status 0x3003, SP_PC = symbol `assertion_failed` (0x27C), the delay-slot BREAK word present, another flush re-halts at 0x27C. These come from the kernel's own control flow and the RSP-06 cited rules, not from the core. Regression pins only (label them): tick counts, digests, stall counts, refetch count, DMEM 0x0E0 and 0x058 exact values, final SIG_MORE.
- **Coverage assertions (mandatory):** the sweep must contain offsets where the first B write lands before, inside and after the 6-tick idle race window (RSP MFC0 at 0x004 to BREAK at 0x014, INF from `t64_rsp.c` ready ticks; shorter than the 11-tick flush spacing); the single-flush control ROM must lose at least one B (halted, SIG_MORE set; race documented at `src/rspq/rspq.c` about :981-996); at least one bank-conflict stall in each bank. If coverage is missed, fix the sweep range, never tune the core.
- **Build:** one POSIX script per fixture (template `scripts/build-composite-fixture.sh`): `as -32 -mips3 -EB`, linker script at 0x80000400, completion symbol must be a CPU `break`, `t64_rom_pack`, `--build`/`--qualify` against `fixtures/manifest.json`, `add_custom_command` in `core/CMakeLists.txt` (about :400). `.incbin` the fetched-and-built text/data; generate symbol offsets from `nm` into an include; manifest rows are build-only (the ROM embeds Unlicense microcode and the IPL3 asset); expected text from an authored `_oracle.py`. The source commit precedes its manifest rows. New public-API test steps the machine and records coverage and the first refused attempt (pc, word, reason).
- **Order:** registration copy, state 27, RSP-06, RSP-07, then the tracer run. A run on the behavior-identical copy is the honest RED (stops at 0x014). New defect found by the run = a new numbered plan (not decimal).

## Architecture Patterns

### System Architecture Diagram

```
 owner/agent commits
        |
        v
 [preflight.sh] -- cheap checks --> planning-readers lint, rsp-no-hle seal, mutant anchors,
        |                           oracle authority, digest sweep, plan-lint, ctest counts, PII
        |                           (Docker probes bounded 15 s -> SKIP, never pull)
        v
 [CTest gate] <---- repo.* / harness.* / unit.core.* / installed.* names, PHASE13_TESTS block

 Corpus path:
 n64brew pin URL --(transport failure only)--> DragonMinded mirror URL (pinned-hash bytes only)
        |                                              |
        +----------------> staging dir (mktemp) <------+
                                  |   verify 14-path list == manifest ucode-src rows,
                                  |   size + sha256, no extra entries
                                  v
                 build/fixtures/ucode/<pin>/src  (ignored, never tracked/uploaded)
                                  |  cc -E (authored regdef.h) -> as (o32, mips1) -> ld -> objcopy
                                  v
                 6 segments: queue/mixer/rdpq text+data  == 6 manifest segment rows
                       |                         |                    |
                       v                         v                    v
              size/prefix/o32 checks     refusal scan (authored      tracer guest ROM
                                         table == core probe)        (.incbin segments)
                                                |                           |
                                                v                           v
                                  docs/spec/rsp-corpus-refusals.tsv   CPU guest -> SP regs ->
                                                                       queue kernel on si-v3
                                                                       -> observer (coverage + signals)

 Profile path: si-v2 --(copy, same behavior)--> si-v3 family (state 27, container V3, descriptor 14)
   --> RSP-06 predicate (BREAK/SP_PC/status) --> RSP-07 predicate (beat priority) --> tracer run
```

### Recommended structure for new files
```
scripts/        check-planning-readers.sh, lint-plans.py, preflight.sh, preflight-regexes.txt, build-ucode.sh
fixtures/ucode/ include/regdef.h, regcheck.S            (authored only; no upstream text)
fixtures/state/ decode_container_v3.py
core/tests/     test_carry_pins.c, test_rsp_dma_beat.c, (probe, state 27 and RSP-06 tests)
tests/abi-1.0/  include/tendies64/t64_machine.h (frozen 1.0 bytes), compat10.c
docs/spec/      rsp-corpus-refusals.tsv, state-mutants-v27.txt
docs/abi/       provisional-profiles.txt
```

### Key patterns
- **Gate on capability predicates**, never on profile-id strings; legacy ids keep results and digests; add predicate names to `list-membership-sites.py`.
- **Expectations-first commits:** the commit holding independent expected values precedes (in history) any run of the pinned microcode on the core; a commit that changes expected values together with `core/*.c` gets review attention.
- **One file per new case** for RDP/oracle-adjacent work; never edit the 13 pinned files or the 39 bound manifest rows.
- **Temporary seeded controls** (built at run time, deleted) rather than committed bad fixtures.

### Anti-patterns
- Committing, listing in evidence, or quoting any upstream byte or text (banner, comments, instruction words, author addresses). Check every new test, table and report.
- A per-phase copy of preflight or lint; editing frozen old preflights; adding a CI cache step.
- Treating arbitration stalls as refusals; tuning the core to hit a sweep window.
- Auto-repairing a bad ucode directory; accepting the mirror for wrong-hash bytes.

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Tool-stamp / prerequisite checks for the Binutils build | new verification | copy `verify_prerequisites` pattern from `scripts/build-composite-fixture.sh` | already reviewed; cache keyed on `build-boot-fixtures.sh` |
| Manifest identity checks | a second lock file | rows in `fixtures/manifest.json` plus `t64-manifest-check --require-fixtures` | one rights register (G7) |
| ABI record updates | hand-edited `header.sha256` / amendments count | `check-abi.py layout --write` then `freeze --write` in the documented order | counts are computed from rows |
| PII or path detection in the plan lint | new regex scanner | delegate to `scripts/pii-scan.sh --tree` | single policy |
| Process kill for bounded external calls | shell `timeout` | one Python helper with process-group kill | host `timeout` is not guaranteed |
| Oracle pin list | a second list in the lint | import `EXPECTED_CORPUS_PATHS` from `check-rdp-oracle-authority.py` | single source |
| Container decoder | edit v1/v2 decoders | new `decode_container_v3.py` | closed decoders stay unchanged |
| RSP seal updates | edit hashes by hand | follow the existing reviewed-update flow in `check-rsp-no-hle.py` with a mutation control | seal exists to catch exactly this |

**Key insight:** every piece of this phase is verification infrastructure; a bespoke variant of any of them creates a second place that can drift from the bound record.

## Runtime State Inventory

(Phase includes a directory rename/move.)

| Category | Items Found | Action Required |
|----------|-------------|-----------------|
| Stored data | None: no database or datastore keys on the moved paths. Closed-phase evidence files are read by path from scripts. | code edit (five constants in four files plus api07, rsp checker and its test) |
| Live service config | None found: hosted CI workflows do not name the phase directories (`check-claims.sh`, `verification-scope.mjs` exclude `.planning` by prefix [LENS-gate]) | none |
| OS-registered state | None: no scheduled task, launchd or pm2 entry names the paths | none |
| Secrets/env vars | None: no secret or env var name references the phase directories | none |
| Build artifacts / installed packages | Old Phase 10-12 native records stop verifying once their tool files change (expected [LENS-gate]); `docs/` links to `.planning/phases/` in old docs (some already stale for Phases 07-09; no checker) are left. GSD phase tooling finds archives only under `milestones/v<ver>-phases/` | leave stale doc links; run GSD lookup for Phase 12 after the move; do not use `phases.clear` |

## Common Pitfalls

1. **Move committed in pieces.** A docs auto-commit carrying the `git mv` without the re-pointing turns four names red. Prevention: one staged commit; verify with the 11-name selection. Warning: `harness.phase1x-qualification` or `installed.consumer.literals` fail.
2. **Header edit without record binding.** Order matters (row first, then `freeze --write`); a missing dated row makes `amendments` count wrong. Prevention: scratch-clone proof of the staged patch; `repo.abi*` names.
3. **Header text drift.** One extra comment edit later forces ABI 1.2; the word "provisional" in any installed header fails stale-text. Prevention: review all header text once before binding.
4. **Container version mapping returns 1 for every state but 26;** descriptor 14 missing from any version list silently drops profile-hash fields. Prevention: identity test that mutates every descriptor text.
5. **Digest sweep blind spot:** si-v2 is not compared today; `SI_IDS = SHIPPED_IDS[-4:]` shifts silently. Prevention: extend the sweep before any core edit, record the base.
6. **Sealed RSP bodies.** `repo.rsp-no-hle` hashes the bodies of the functions this phase edits; Phase 14/15 edits hit the same seals; old-profile tests pin the refusals being lifted. Prevention: new-profile predicate in every edited path; seal update with mutation control in the same plan.
7. **n32 register numbering builds silently** with identical data digests. Prevention: the probe with a seeded n32 header.
8. **Preprocessor differences:** only whitespace between clang and GCC preprocessing; pin only the six segments, never intermediate files.
9. **Sweep that misses the race window or a short DMA that never collides.** Prevention: the coverage assertions above.
10. **Mutant anchors not unique** (duplicated v4/rgba8 and `from_major` text). Prevention: `repo.p10-mutant-anchors`; `--run` is review work.
11. **Rights.** A report line once reproduced the upstream data banner and two author handles; a source copy under `build/fixtures/ucode` must never enter evidence. Prevention: PII/rights scans on new tests and tables; sanitized stderr tail.
12. **CMake:** custom targets are not ALL here; a test executable or ALL must depend on `t64-ucode` or the corpus never builds; nested install-check builds must not rebuild it.
13. **Docker heartbeat untested against a hung engine;** the full gate and hosted pair have not run after the move; hosted Linux equality of the assembler is unproven until `gate-linux` runs.

## Code Examples

Small, project-original patterns (no upstream text). Values are from the cited rows.

```text
# G5 exception record (shape; fenced block inside 13-G5-EXCEPTION.md)
g5-exception
phase: 13
max_plans: 17
max_initial: 12
date: <date>
<plan id> <never-cut requirement id> <reason>
<plan id> <never-cut requirement id> <reason>
```

```text
# Inventory selftest control budget (per preset), asserted by the script itself
accept control                         1
removals: first, middle, last,
          both members of first prefix pair   4   -> 5 removals incl. the pair's two names counted as 2 runs
asan only: one ASAN_ONLY name          +1
malformed (duplicate, unexpected, disabled, empty, enumeration)  5 (once)
total ctest processes                  6 (gate) + 7 (asan) + 5 = 18
```

```c
/* CARRY-01 payload case, shape only: build a VI v9 machine, produce one retained
   field (tick 83 as in configure_short_vi), then
   flip byte 0 and byte len-1 -> digest must change; byte len -> digest must not;
   repeat the flip after t64_video_copy drains the slot (drained bytes stay hashed). */
```

## State of the Art

| Old Approach | Current Approach | When Changed | Impact |
|--------------|------------------|--------------|--------|
| One `ctest -N` per name per preset (717 processes) | constant 18 with self-asserted count | this phase | saves about 40-60 hosted seconds (to be measured) |
| Per-phase preflights and phase literals | one preflight, one lint, one regex file | this phase | no per-phase copy for 14-15 |
| BREAK leaves PC on the BREAK | new ids resume at next architectural PC | this phase | kernel can leave idle |
| Same-bank DMA conflict refuses the whole opportunity | beat-priority arbitration on new ids | this phase | DMA progresses while RSP runs |

**Deprecated:** Phase 10-12 per-phase preflights remain frozen, to be retired with their hermetic tests in a later backlog item.

## Plan decomposition

Limits: at most 4 tasks per plan and about 45 minutes; no decimal ids; initial set at most 12; Phase 13 ceiling 17; plans 16-17 only via a recorded G5 exception citing a never-cut id; at least nine never-cut plans. NEVER-CUT = marked `NC`. Requirements per plan are the PLAN `requirements` and later SUMMARY `requirements-completed`.

| # | Plan | Requirements | NC | Tasks (at most 4) | Depends |
|---|------|--------------|----|-------------------|---------|
| 01 | Archive v1.2 phases and reader lint | GATE-03 | no | (1) atomic move plus all re-points plus `test_rsp_evidence.py` method rewrite; (2) `check-planning-readers.sh --with-selftest`, `repo.planning-readers`, `PHASE13_TESTS` block, label; (3) full gate with only Phase 13 under phases, GSD lookup of Phase 12 | none |
| 02 | Plan lint and one preflight | GATE-06 | no | (1) `lint-plans.py` rules and G5 parser; (2) `repo.plan-lint-selftest` with five seeds and controls, lint Phase 13 plans, write `13-G5-EXCEPTION.md` stub or rule; (3) `preflight.sh` bounded runner, generic steps, regex file; (4) `repo.preflight-selftest` with stub docker, real 15 s bound run recorded | 01 |
| 03 | Bounded inventory selftest and carry pins | GATE-04, CARRY-01 | no | (1) bounded selftest with count assertion and before-timing ledger rows; (2) `test_carry_pins.c` and 2 names, hand-derive LOD (3,7) or label; (3) six `p10-mutants.py` rows, anchors; (4) `--run` of the six mutants plus W-5 | 01 (inventory block); before any core edit |
| 04 | Fetch and admit corpus | UCODE-01 | yes | (1) `build-ucode.sh` fetch/staging/verify with refusal and fallback controls (fake curl); (2) 14 manifest rows, oracle-authority and manifest check; (3) `t64-ucode` target, `add_dependencies`, inventory | 02 |
| 05 | Build and identity | UCODE-02 | yes | (1) authored `regdef.h` and recipe with asserts on; (2) size/prefix checks and controls; (3) 6 segment rows, `--qualify`, tracked-digest check; (4) `regcheck.S` o32 probe with seeded n32, Linux preflight hook | 04 |
| 06 | Scan and ledger | UCODE-03 | yes | (1) authored decode table; (2) probe test and agreement test with controls (starts on si-v2); (3) ledger TSV with register and dynamic rows and Phase 15 assignments; (4) VADPCM cut in writing (ROADMAP backlog, REQUIREMENTS future list), RSP-07 not yet | 05 |
| 07 | Decouple qualifiers from the live record | API-08 | yes | (1) Phase 11 and 12 qualifier tests use scratch records; (2) fix the two `- 1u` sites; (3) scratch 1.1 seed proof, green at 1.0 | 01 (same two files as the re-point) |
| 08 | ABI baselines and dormant plumbing | API-08, CORE-07 | yes | (1) digest-sweep extension and recorded base; (2) frozen 1.0 header, `compat10.c`, hash control, `check-install.sh` action; (3) v27 and capability predicates, descriptor-14 version lists, membership tokens, regenerate; (4) sweep 0 differences | 03, 07 |
| 09 | Coupled ABI 1.1 and registration | API-08, CORE-07 | yes | one commit: header, package, record row/golden, four id rows, version pins, api.md, provisional list and check, facade text; scratch-clone proof; installed suite; si-v2 vs si-v3 differential; probe re-pointed | 06, 08 |
| 10 | State 27 and surfaces | CORE-07 | no | (1) two members, digest, export, import, rules, widened Z-image and depth rules, container V3 and decoder; (2) v27 completeness, strip differential, identity, predicate matrix; (3) `state-mutants-v27.txt` and omit-member mutants, `check-state-field-use.py`; (4) runner (27, V3), profile limits, inventory | 09 |
| 11 | RSP-06 behavior | RSP-06 | yes | (1) cite sources and spec text, RED tests for BREAK table, SP_PC discard, status mask; (2) implement behind predicate; (3) seal update with mutation control, membership regenerate; (4) cheap checks and digest sweep | 10 |
| 12 | RSP-07 behavior | RSP-07 | yes | (1) policy text with the active-PC exclusion plus REQUIREMENTS, ROADMAP and VER-08 edits; (2) RED tests A-G in `test_rsp_dma_beat.c`; (3) implement with split preflight status, stall reason, `sp_model_version`; (4) seals and cheap checks | 11 |
| 13 (later pass) | Review gate and corpus cluster | GATE-04 (after-timings), UCODE-01..03 | no | scratch-clone rerun of move selection, seeds, mutants; hosted after-timings; Linux segment equality | 06, push |
| 14 (later pass) | Tracer authoring | RSP-08 | yes | (1) setup contract and authored oracle with expected table (committed, no run); (2) guest ROM with sweep and two controls; (3) builder, CMake, manifest rows build-only; (4) expectations commit | 05 |
| 15 (later pass) | Tracer run | RSP-08 | yes | (1) observer test with coverage assertions; (2) run on si-v3 (RED on the copy, then GREEN); (3) controls, regression pins labelled; (4) refusal ledger updates for Phases 14/15 | 12, 14 |
| 16 (G5) | Review ABI/state and RSP/tracer | API-08, RSP-06, RSP-07, RSP-08 | yes | scratch-clone review, full gate, hosted pair | 15 |
| 17 (G5, reserve) | Defect-fix | a never-cut id | yes | one numbered fix plan, only if the review finds a real defect | 16 |

Notes: initial set = 01-12 (12 plans, never-cut count 8: 04, 05, 06, 07, 08, 09, 11, 12; the later pass adds 14, 15, 16, 17 for at least 12). Plans 13-15 fit under 15; 16 and 17 need the recorded exception. If the lint's INITIAL rule is read strictly, plans 13-17 need `gap_closure: true`; see Open Question 1. Gate and process plans (01-03, review 13) are not never-cut and all fit within the first 15. If a plan exceeds 4 tasks, move api.md and the provisional check from 09 into 08 (never the goldens), per [LENS-abi]. Execution order is by dependency: tracer authoring (14) depends only on 05 and may be executed before 11 to retire authoring risk early, but the roadmap order puts the tracer run last.

**Pinned inputs that must not move:** the 39 oracle manifest rows and 13 pinned files (`EXPECTED_CORPUS_PATHS`), the committed 1.0 header bytes under `tests/abi-1.0/` once added, the six segment digests, the n64brew pin, the heads of closed qualifiers' tool files (their old records stop verifying only when tools change; edits there are limited to the listed re-points and decoupling), the old per-phase preflights, and `scripts/build-boot-fixtures.sh` (Binutils cache key). The 1.0 header stays the installed header until the single coupled edit.

**Mandatory atomicity:** (1) directory move plus all re-points (plan 01 task 1); (2) header edit plus package version, dated row, `layout`/`freeze` records, goldens, version-pin test edits and the four id registrations (plan 09); (3) predicate plus descriptor-text change plus seal update for each behavior (plans 11, 12); (4) each manifest-row append immediately followed by `harness.rdp-oracle-authority`.

**Dependency graph:** 01 -> {02, 03, 07}; 02 -> 04 -> 05 -> 06; 03 and 07 -> 08; 06 and 08 -> 09 -> 10 -> 11 -> 12; 05 -> 14; 12 and 14 -> 15 -> 16 -> 17; review 13 after 06.

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | The lint's INITIAL rule can be satisfied by marking later-pass plans `gap_closure: true` | Plan decomposition | Planner must merge tracer authoring into the initial set and cut elsewhere, or the lint semantics need a decision |
| A2 | New tests cost seconds so no `COST` is declared | Standard Stack | Hosted gate slows; declare COST if over 10 s |
| A3 | "No new state member" for SP, RSP, AUD-05 and mixer holds [LENS-abi INF] | R-CORE07 | A forgotten member needs another state version (costly) |
| A4 | Hand-derived LOD (3,7) literals match the specification | R-CARRY01 | Label them regression pins |
| A5 | Wiki statements (RSP Interface oldid 5376, CPU Core oldid 5539, RDP/AI pages) match what the summarizing fetch reported | R-RSP06 | Spec text cites wrong behavior; read the oldids once |
| A6 | Old-profile pins outside the eight known names do not fail with a registered v3 id [LENS-abi UNK] | R-API08 | Plan 09 scratch clone finds more; budget a fix plan |
| A7 | The mirror at `e356bf3f` stays byte-identical | R-UCODE01 | Plan drops the fallback (CONTEXT allows) |
| A8 | The report's `sp_model_version` example string fits 64 bytes and the old probe words stay accepted after the family change | R-RSP07 | Shorten the name |
| A9 | The six segment digests build identically with the Linux-built Binutils | R-UCODE02 | Only hosted `gate-linux` can falsify; record as pending until run |

## Open Questions (RESOLVED)

1. **(RESOLVED) Initial-set arithmetic (see Contradiction 1).** Content is 14 plans, initial limit 12.
   - Known: gate and ABI merges follow CONTEXT; tracer authoring and run are the last content plans.
   - Unclear: whether the plan-checker and the lint accept plans 13-15 as a second pass with `gap_closure: true`.
   - Recommendation: take the second pass; if refused, merge plan 07 into plan 03's wave and fold tracer authoring into plan 06 only as a last resort, and record the choice in the G5 exception.
   - Resolution: one 16-plan pass under the recorded G5 exception; the initial-set overrun for plans 13-13 to 13-16 is covered by 13-G5-EXCEPTION.md and no gap_closure pass is used (gap_closure is for verification gaps, not for planning arithmetic).
2. **(RESOLVED) BREAK in a non-self delay slot on hardware.** Software policy only; an owner-allowed read of one MIT-licensed test source at a pinned commit would cite it; not needed for the phase.
   - Resolution: plan 13-11 labels every non-straight-line BREAK row 'software policy, informed by but not independently cited from upstream'; the owner may allow one read later (optional, not required by Phase 13).
3. **(RESOLVED) VSAR raw element mapping and VMOV accumulator behavior.** Phase 15 research from the vendor guide; recorded in the ledger as unresolved defects.
   - Resolution: ledger rows (status open) in docs/spec/rsp-corpus-refusals.tsv; a Phase 15 research item, nothing is built for it in Phase 13.
4. **(RESOLVED) Whether any other closed-phase harness pins a live fact a new id moves.** Eight known names; the plan 09 scratch clone full gate is the check.
   - Resolution: plan 13-09 Task 4 runs the full gate in a scratch clone with history before the one coupled commit; a further pinned name found there is fixed in that commit or returned as a numbered fix plan.
5. **(RESOLVED) Hosted spread.** macOS selftest and gate times vary (up to about 125 s on similar code); judge with step timings and one rerun.
   - Resolution: hosted after-timings (GATE-04) stay PENDING and close in plan 13-16's post-push record, judged with step timings and one rerun.
6. **(RESOLVED) Does a Phase 13 hosted `gate-linux` pass the new test binaries under GCC?** Cheapest check: preflight linux-compile (SKIP if Docker silent) then hosted run.
   - Resolution: hosted evidence (gate-linux and the Linux digest equality of UCODE-02) stays PENDING and closes in plan 13-16's post-push record; the preflight linux-compile step is the local pre-check.

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|------------|-----------|---------|----------|
| Pinned Binutils 2.45 (built by `t64-boot-fixtures`) | UCODE-02, tracer guest | built by the gate, not probed this session | 2.45 per report | none (blocking by design) |
| Host C preprocessor (`cc -E`) | UCODE-02 | yes on macOS (Apple clang 21 per report); GCC 13 via act image | see report | none |
| Network (raw file fetch) | UCODE-01 first run only | not probed | n/a | absent files and no network: hard failure; hosted CI fetches once |
| Docker / act image | linux-compile preflight step | optional | n/a | SKIP after 15 s of silence, hosted `gate-linux` is the evidence |
| `gh` CLI | head-ci step | not probed | n/a | step reports SKIP/UNKNOWN |
| Python 3 (stdlib) | lint, checks | yes (existing scripts depend on it) | n/a | none |

**Missing with no fallback:** none known. **With fallback:** Docker (SKIP).

## Validation Architecture

Nyquist validation is enabled (`workflow.nyquist_validation: true` [VERIFIED: .planning/config.json]).

### Test Framework
| Property | Value |
|----------|-------|
| Framework | CTest (names `repo.*`, `harness.*`, `unit.core.*`, `installed.*`, `install.*`, `controls.*`), POSIX sh and Python stdlib checkers |
| Config | `core/CMakeLists.txt`, `runner/CMakeLists.txt`, `scripts/check-test-inventory.sh` (`PHASE13_TESTS` block, label `phase13`) |
| Quick run | `ctest --test-dir <scratch build> -L phase13 -j1` (preset names per `CMakePresets.json`; use a scratch build dir, never the shared `build/`) plus the cheap preflight steps |
| Full suite | `scripts/gate.sh` (local) and the hosted macOS/Linux pair |

### Phase Requirements to Test Map

"Cheap" = seconds, run before every commit; "long" = full gate or hosted. Failing direction = what must go red when the thing is broken.

| Req | Behavior | Check / test name | Type | Command | Failing direction |
|-----|----------|-------------------|------|---------|-------------------|
| GATE-03 | no reader of `.planning/phases`; archive resolves | `repo.planning-readers` (with selftest seeds), `harness.rsp-evidence-ownership`, `repo.api07-evaluation`, `harness.phase10-qualification`, `harness.phase11-qualification`, `harness.phase12-qualification`, `installed.consumer.literals` | cheap | `ctest -R '^(repo.planning-readers\|harness.rsp-evidence-ownership\|repo.api07-evaluation\|harness.phase1[0-2]-qualification\|installed.consumer.literals)$'` | seeded reader (slash, two-segment, comma, `find` at `.planning`, archive read outside allowlist) must FAIL the lint; unfixed move fails the four re-pointed names |
| GATE-03 | gate passes post-move | full gate | long | `scripts/gate.sh` then hosted pair | any red name |
| GATE-04 | bounded `ctest` count | selftest line `ctest_processes=18`; `controls.inventory` family | cheap-to-medium | `sh scripts/check-test-inventory.sh --selftest` (use the script's documented selftest mode) | count other than 18 fails; each of the six controls still fails on its seeded defect |
| GATE-04 | hosted timings recorded | `docs/ci-reviews/LOG.md` rows before and after | long (push) | `gh run view <id> --log` | missing row fails review |
| GATE-06 | five seeded violations | `repo.plan-lint-selftest` | cheap | `ctest -R '^repo.plan-lint-selftest$'` | each of TASKS, TOTAL, REQIDS, ORACLE, PRIVATE seeds must FAIL; clean control passes; exception refuse control fails on non-never-cut id |
| GATE-06 | Docker bounded SKIP | `repo.preflight-selftest` | cheap | `ctest -R '^repo.preflight-selftest$'` | stub that sleeps must give SKIP in about 1 s (shortened bound); default must equal 15 |
| CARRY-01 | spec-derived kills | `unit.core.carry.perspective-copies`, `unit.core.carry.video-payload`; `repo.p10-mutant-anchors`; `p10-mutants.py --run` for the six rows plus W-5 | cheap (tests, anchors); long (`--run`, review work) | `ctest -R '^unit.core.carry\.'`; `python3 scripts/p10-mutants.py --check-anchors` | each mutant applied alone must FAIL the named case (rgba8 case, LOD case, major and LOD cases, payload case) |
| UCODE-01 | fetch/admit | hermetic controls in the builder selftest (wrong hash at equal size, short, long, missing, extra, nested, symlink, row removed, row added) and `t64-manifest-check --require-fixtures`, `harness.rdp-oracle-authority` | cheap | builder `--selftest` (fake curl), `ctest -R '^(harness.rdp-oracle-authority\|gov.manifest.repo)$'` | each defect refused with its own message; wrong hash never triggers the mirror |
| UCODE-01 | no upstream bytes tracked | tracked-digest check plus `rights-scan.sh` and `pii-scan.sh` | cheap | `scripts/pii-scan.sh --tree` | a tracked file whose sha256 equals a corpus digest fails |
| UCODE-02 | digests, 4 KiB, prefix, o32 | builder `--qualify`; size, prefix and n32 controls | cheap after first build | `scripts/build-ucode.sh --qualify` | digest != pinned row; 4097-byte input; flipped prefix byte; short overlay; n32 header accepted all FAIL |
| UCODE-02 | Linux/GCC equality | hosted `gate-linux`; optional act-image preprocessing | long | preflight `linux-compile` | digest differs from macOS |
| UCODE-03 | table equals probe; ledger complete | `unit.core.ucode.refusal-scan` (name at planner's discretion), ledger test | cheap | `ctest -R ucode` | dropped, extra, wrong-field row; seeded reserved word unreported; probe-retired word not retired |
| API-08 | decoupled, green at 1.0 and at scratch 1.1 | the eight names in R-API08(a) | cheap | scratch-clone selected ctest | any of the eight red |
| API-08 | 1.0 consumer vs 1.1 library | `install.abi-1.0-consumer` (name at planner's discretion) via `check-install.sh` action | medium | install check action | compile-time assert against the installed header must FAIL (negative control); hash mismatch of the frozen header FAILS |
| API-08 | record bound | `repo.abi-freeze-record`, `repo.abi*`, `repo.stale*`, `doctored-header-abi` | cheap | `ctest -R '^repo\.(abi\|stale)'` | missing dated row, wrong `amendments`, word "provisional" in an installed header |
| CORE-07 | earlier ids unchanged | `digest-sweep.py` base = Wave 0 commit, 0 differences | medium (run from preflight each core wave) | per `preflight.sh` | any difference on a shipped id incl. the four si-v2 ids |
| CORE-07 | state 27 and family | `unit.core.digest.v27-completeness`, `unit.core.digest.v27-strip-differential`, profile identity, predicate matrix (29 ids), export/import round trip, `repo.si-membership-sites`, `harness.state-field-use-audit` | cheap | `ctest -R 'v27\|membership\|state-field'` | each state member flip must change the digest; omit-member mutants must FAIL |
| CORE-07 | provisional list | repo check for `docs/abi/provisional-profiles.txt` | cheap | the new repo check | a listed id not registered; an id missing from the list while provisional |
| RSP-06 | BREAK table, SP_PC discard, status mask | new unit tests named per D1 rows (straight line, self-branch, taken branch slot, not-taken slot, JAL/JR slot, BREAK at 0xFFC, double BREAK/resume, SP_PC discard, top-bit writes from both origins, legacy refusal), `repo.rsp-no-hle` | cheap | `ctest -R rsp` in a scratch copy | legacy ids must still refuse; seal mutation control must FAIL |
| RSP-07 | arbitration and progress | cases A-G in `test_rsp_dma_beat.c` (A exact ticks and bytes; B/B'; C/C'; D; E bound; F full queue; G busy-poll); `test_rsp_control.c` unchanged | cheap | `ctest -R 'rsp.dma'` | wrong stall count/tick/bytes; wedge in F or G; a refusal counted for an arbitration stall |
| RSP-08 | queue kernel, two cycles, sweep, controls | observer test with coverage assertions; wrong-overlay control; single-flush control | medium | the new observer CTest | wrong-overlay success checker must report FAIL; single-flush control must lose a B; coverage assertions (before/inside/after race window, bank-conflict stall in each bank) FAIL if missed |
| all | gate and hosted | full gate, hosted macOS and Linux, one rerun of the same head allowed | long | `scripts/gate.sh`; hosted workflow | red name |

### Sampling Rate
- **Per task commit:** cheap checks for the touched cluster (`repo.planning-readers`, `repo.rsp-no-hle`, `repo.p10-mutant-anchors`, `harness.rdp-oracle-authority`, plan-lint of the phase dir).
- **Per wave merge:** preflight (digest sweep, ctest counts, TIMEOUT audit, PII), selected scratch-clone ctest for the wave.
- **Phase gate:** full gate and hosted pair green before `/gsd-verify-work`.

### Wave 0 Gaps
- [ ] `PHASE13_TESTS` block in `scripts/check-test-inventory.sh` and `phase13` label (plan 01).
- [ ] Preflight regex counts and TIMEOUT audit rows for each new name (plan 02 creates the file; every plan appends).
- [ ] `scripts/preflight.sh` and `scripts/lint-plans.py` do not exist yet; plans 01 and 02 run before the other plans can cite them (until then plans cite the frozen Phase 12 preflight for the checks it has).
- [ ] No existing test file covers any new name; none of the new test files exists.

## Security Domain

`security_enforcement` is enabled in config; ASVS level 1, block on high [VERIFIED: .planning/config.json]. This is an offline emulator build and verification phase; most web-facing categories do not apply.

| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Authentication | no | n/a |
| V3 Session Management | no | n/a |
| V4 Access Control | no | n/a |
| V5 Input Validation | yes | hash+size verification of all fetched bytes; staged install; refuse extra/nested/symlink entries; sanitized stderr; hostile-state import range rules (`t64_state.c`) for new members |
| V6 Cryptography | yes | use existing `tools/common/t64_sha256.h` and `sha256` utilities; never hand-roll |
| V10/V14 Supply chain / config | yes | HTTPS only, timeouts, size cap, no production URL override, no network unless set absent; fallback URL only for transport failure and only pinned-hash bytes |

| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| Tampered or substituted upstream file | Tampering | sha256 and size per file, literal path list equal to manifest rows, no auto-repair |
| Mirror serving different bytes | Tampering | mirror used only after transport failure and verified against the same hashes |
| Extra file or symlink in the fetched tree | Tampering | whole-set staged verification, no extra entry of any kind |
| Upstream author addresses leaking into tracked files or evidence | Information disclosure | ignored destination, no `.s` or ELF in evidence, sanitized log tail, PII and rights scans on all new tracked files |
| Hung external call (Docker, `gh`) stalling the gate | Denial of service | bounded helper with process-group kill, 15 s of silence, SKIP |
| Private absolute path or e-mail in phase records | Information disclosure | lint PRIVATE rule via `pii-scan.sh --tree`; no workstation paths in plans or this file |
| Hostile exported state with bad new members | Tampering | importer range rules for `rdp.dpc_active_end` and `rdp.dpc_pipe_open`; hostile import test |

## Sources

### Primary (HIGH confidence, this repository)
- `13-CONTEXT.md`, `13-LENS-gate.md`, `13-LENS-corpus.md`, `13-LENS-abi-state.md`, `13-LENS-rsp.md` (in this directory), `.planning/research/v1.3-fanout/SYNTHESIS.md`, `.planning/REQUIREMENTS.md`, `.planning/ROADMAP.md` Phase 13 block, `.planning/AUTONOMY.md` v1.3 rules, `AGENTS.md`.
- Spot-checked in the tree this session: `scripts/check-rdp-oracle-authority.py:37-51` (13 pinned paths), `fixtures/manifest.json` (43 entries), `core/include/tendies64/t64_machine.h:43,696,710`, `core/CMakeLists.txt:160,204,1101-1135`, `runner/CMakeLists.txt:182-190`, `scripts/check-test-inventory.sh` (PHASE10-12 blocks, `expected_names`, `run_mode_selftest`), absence of `scripts/lint-plans.py`, `check-planning-readers.sh`, `preflight.sh`.

### Secondary (MEDIUM, via the reports)
- Libdragon text files at the pinned commit read by the report authors (named files only): `rsp_queue.inc`, `rspq.c`, `rsp.c`, `rsp_dma.inc` and the 13 closure files; n64brew wiki "Reality Signal Processor/Interface" oldid 5376 and ".../CPU_Core" oldid 5539 read through a summarizing fetch tool (spot-check before citing).

### Tertiary (LOW)
- A community RSP article (conflicting VSAR mapping); n64-systemtest BREAK source not read (unverified, do not fetch).

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH, all reuse of existing paths.
- Architecture and ordering: HIGH for the gate and ABI mechanics (RUN in scratch clones), MEDIUM for RSP behavior (software policy, unqualified).
- Pitfalls: MEDIUM-HIGH; the hung-Docker heartbeat, Linux Binutils equality and full-gate-after-move are untested.
- Decomposition: MEDIUM; plan sizes are estimates and the initial-set arithmetic is an open decision.

**Research date:** 2026-12-01
**Valid until:** about 2026-12-15 (fast-moving: heads and hosted timings change with each commit); the pinned-source facts do not expire.
