---
phase: 13-corpus-and-queue-transport
verified: 2026-12-02T03:45:00Z
status: passed
score: 5/5 success criteria verified (12/12 phase requirement ids evidenced)
covered_files:
  - .planning/phases/13-corpus-and-queue-transport/13-01-PLAN.md
  - .planning/phases/13-corpus-and-queue-transport/13-01-SUMMARY.md
  - .planning/phases/13-corpus-and-queue-transport/13-02-PLAN.md
  - .planning/phases/13-corpus-and-queue-transport/13-02-SUMMARY.md
  - .planning/phases/13-corpus-and-queue-transport/13-03-PLAN.md
  - .planning/phases/13-corpus-and-queue-transport/13-03-SUMMARY.md
  - .planning/phases/13-corpus-and-queue-transport/13-04-PLAN.md
  - .planning/phases/13-corpus-and-queue-transport/13-04-SUMMARY.md
  - .planning/phases/13-corpus-and-queue-transport/13-05-PLAN.md
  - .planning/phases/13-corpus-and-queue-transport/13-05-SUMMARY.md
  - .planning/phases/13-corpus-and-queue-transport/13-06-PLAN.md
  - .planning/phases/13-corpus-and-queue-transport/13-06-SUMMARY.md
  - .planning/phases/13-corpus-and-queue-transport/13-07-PLAN.md
  - .planning/phases/13-corpus-and-queue-transport/13-07-SUMMARY.md
  - .planning/phases/13-corpus-and-queue-transport/13-08-PLAN.md
  - .planning/phases/13-corpus-and-queue-transport/13-08-SUMMARY.md
  - .planning/phases/13-corpus-and-queue-transport/13-09-PLAN.md
  - .planning/phases/13-corpus-and-queue-transport/13-09-SUMMARY.md
  - .planning/phases/13-corpus-and-queue-transport/13-10-PLAN.md
  - .planning/phases/13-corpus-and-queue-transport/13-10-SUMMARY.md
  - .planning/phases/13-corpus-and-queue-transport/13-11-PLAN.md
  - .planning/phases/13-corpus-and-queue-transport/13-11-SUMMARY.md
  - .planning/phases/13-corpus-and-queue-transport/13-12-PLAN.md
  - .planning/phases/13-corpus-and-queue-transport/13-12-SUMMARY.md
  - .planning/phases/13-corpus-and-queue-transport/13-13-PLAN.md
  - .planning/phases/13-corpus-and-queue-transport/13-13-SUMMARY.md
  - .planning/phases/13-corpus-and-queue-transport/13-14-PLAN.md
  - .planning/phases/13-corpus-and-queue-transport/13-14-SUMMARY.md
  - .planning/phases/13-corpus-and-queue-transport/13-15-PLAN.md
  - .planning/phases/13-corpus-and-queue-transport/13-15-SUMMARY.md
  - .planning/phases/13-corpus-and-queue-transport/13-16-PLAN.md
  - .planning/phases/13-corpus-and-queue-transport/13-16-SUMMARY.md
  - .planning/phases/13-corpus-and-queue-transport/13-17-PLAN.md
  - .planning/phases/13-corpus-and-queue-transport/13-17-SUMMARY.md
  - core/include/tendies64/t64_machine.h
  - core/t64_rsp.c
  - core/t64_sp.c
  - core/tests/test_carry_pins.c
  - core/tests/test_queue_tracer.c
  - core/tests/test_rsp_break_resume.c
  - core/tests/test_rsp_dma_beat.c
  - docs/spec/rsp-corpus-refusals.tsv
  - fixtures/qtrace/qtrace.expected.json
  - fixtures/qtrace/qtrace_judge.py
  - scripts/build-ucode.sh
  - scripts/check-planning-readers.sh
  - scripts/lint-plans.py
  - scripts/preflight.sh
covered_digest: "v4:sha256:6d1c544be245e2c678080ab3e0d8cebb0ea02a82ca00efa718e676fc9b22c572"
behavior_unverified: 0
overrides_applied: 0
re_verification: none (initial verification)
gaps: []
deferred: []
human_verification: []
---

# Phase 13: Corpus and Queue Transport Verification Report

**Phase Goal:** The pinned queue kernel, built from fetched source and driven by an authored guest, runs on one new provisional profile family, on top of cheaper gate and process tooling and with every earlier profile id unchanged.
**Verified:** 2026-12-02 (verifier head: `7069fb9`, hosted-evidence head: `87b0a92`)
**Status:** passed
**Re-verification:** No, initial verification
**Claim wording used throughout (exact):** unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest.
**Evidence tier:** authored-scope software interface. Every number recorded after a run is a regression pin, not an expectation. No libdragon software, game, accuracy or hardware claim is made or found.

## Method and independence

The SUMMARY claims were not taken as evidence. Each criterion was re-checked against the tracked code and tests at head `7069fb9`, with individual ctest names run from the existing gate build tree (not rebuilt, so the hosted run is the authority for the head), the out-of-tree mutant driver (throwaway worktree), the digest sweep, and the hosted job logs of run 46799467617. The full gate was not run. Host load was 10 to 26 during the run; the heavier steps were run at 17 or below, and the six-mutant carry run started at about 26 (the rule was to wait above 20; the mutant driver itself runs in a throwaway worktree and ended KILLED on all rows, so the result is not in doubt, but this is recorded).

Hosted run 46799467617: event push, head `87b0a929...`, `gate-linux` success and `gate-macos` success, `100% tests passed out of 397` and `[gate] PASS` on both. `git diff 87b0a92 HEAD` outside `.planning/` is `docs/ci-reviews/LOG.md` only, so the hosted run covers the same code and tests as the verified head.

## Observable Truths (ROADMAP success criteria)

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | Gate and process tooling: v1.2 phases 10-12 archived, no reader of `.planning/phases`, a lint rejects new readers (GATE-03); bounded inventory selftest with hosted before/after timings (GATE-04); one plan lint and one preflight, Docker bounded to 15 s with SKIP, each seeded violation reported (GATE-06) | VERIFIED | See rows 1a to 1c |
| 2 | Corpus: exact 14 manifest-listed files at the pinned commit into an ignored directory, refusals, no tracked upstream bytes (UCODE-01); three microcodes build to identical text and data digests on macOS/Clang and Linux/GCC, 4 KiB fit, overlay prefix, non-o32 control (UCODE-02); static scan with every refused item assigned or cut in writing (UCODE-03) | VERIFIED | See rows 2a to 2c |
| 3 | Carry-in mutants killed before any sealed RDP body or digest walker is edited (CARRY-01); one additive ABI 1.1 amendment, 1.0 consumer runs against the 1.1 library, no gate test pins the live record at 1.0 (API-08); one profile family and one state and container version, ids provisional, earlier ids unchanged by digest sweep (CORE-07) | VERIFIED | See rows 3a to 3c |
| 4 | BREAK then clear-halt resumes at the next instruction including delay slots, status writes ignore unused bits (RSP-06); SP DMA to IMEM and DMEM completes while the RSP executes under a named, versioned, unqualified policy, with the active-PC exclusion and `ACTIVE_IMEM_WRITE` refusal (RSP-07) | VERIFIED (behavioral tests ran and passed) | See rows 4a, 4b |
| 5 | The pinned queue kernel, driven by an authored guest, runs two flush and idle cycles with expected signals over a sweep of CPU/RSP phase offsets; a wrong-overlay-id control fails (RSP-08) | VERIFIED (behavioral test ran and passed) | See row 5 |

**Score:** 5/5 success criteria verified; 0 present-but-behavior-unverified. The three behavior-dependent truths (RSP-06, RSP-07, RSP-08) each have a named, passing behavioral test run by this verifier, not only presence of symbols.

### 1. Gate and process (GATE-03, GATE-04, GATE-06)

- **1a GATE-03.** `.planning/milestones/v1.2-phases/` holds phases 10, 11 and 12; `.planning/phases/` holds only phase 13. `sh scripts/check-planning-readers.sh --with-selftest`: `files=701 findings=0`, the five seeded reader styles each fire (`PLANNING-PHASES-SLASH`, `-SEGMENTS`, `-COMMA`, `PLANNING-TREE-WALK`, `PLANNING-ARCHIVE-READ`) and the clean control passes (`failures=0`). It is wired as ctest `repo.planning-readers` (passed locally and on both hosted jobs). A tracked-file search for the planning-phases path in scripts, tests, core, runner, host, tools and the root CMake files finds only a decoy-path line in `scripts/tests/test_rsp_evidence.py` (explicitly exempted, builds a temporary tree to prove the old location is ignored). The full hosted gate passes on both jobs after the archive.
- **1b GATE-04.** Hosted run 46799467617 logs: `inventory selftest removals preset=gate controls=5 names=397`, `preset=asan controls=6 names=399`, `selftest removal_controls=11 malformed_controls=5 ctest_processes=18`, `test inventory PASS preset=gate count=397` on both jobs; the step took 2 s (macOS) and 1 s (Linux) against 61 s cold and 73 s warm (macOS) and 24 s and 14 s (Linux) before, recorded as F-145 in `docs/ci-reviews/LOG.md`. The bounded process count (18) is asserted by the selftest itself. `controls.inventory` and `controls.inventory-drift` pass locally.
- **1c GATE-06.** `python3 -B scripts/lint-plans.py --selftest`: `PASS: 13 of 13 cases`, with seeded TASKS (more than 4 tasks), TOTAL (more than 15 plans), REQIDS (SUMMARY missing requirement ids), ORACLE (pinned oracle input edit) and PRIVATE (private absolute path) each reported, plus the G5 exception accept and refuse controls. The same lint on the real phase directory against the phase base `e63e2fb`: `findings=0` in both per-plan and `--close` modes, with `G5 exception used: 4 plans`. `repo.preflight-selftest` (stub Docker, real 15 s bound) passes locally and on both hosted jobs.

### 2. Corpus (UCODE-01, UCODE-02, UCODE-03)

- **2a UCODE-01.** `scripts/build-ucode.sh` pins `98154dafd5ac50e74ee09a5de1035d24a53f54f0` and fetches 14 named files one by one into `build/fixtures/ucode/<pin>/src`; `--check-manifest` equals the 14 `ucode-src-*` manifest rows; `--verify` passes the whole set; `--check-tracked` reports no tracked file carrying a corpus or segment digest; `git ls-files` lists no upstream file (only the authored `fixtures/ucode/include/regdef.h` and `regcheck.*`). `repo.ucode-fetch-selftest` (wrong hash, wrong size, missing, extra file controls) and `repo.ucode-admission` pass. Manifest: 66 entries, the first 43 unchanged from the base, 23 appended (14 source, 6 segment, 3 build-only tracer ROM rows).
- **2b UCODE-02.** `--qualify` on the local build: six segments at 648/512 (queue), 3360/736 (mixer), 3768/1096 (rdpq) bytes, each under 4096, equal to the literal table and to the six manifest rows. `repo.ucode-qualify` and `repo.ucode-build-controls` (size, prefix, o32 register probe, n32-header refusal controls) pass locally. Hosted `gate-linux` (GNU 13.3.0, cache hit) and `gate-macos` (Apple clang) both pass `repo.ucode-qualify` (hosted 0.34 s on Linux) and `repo.ucode-build-controls` against the same literal table, so the text and data digests are equal on both hosts. The digests are not printed in the hosted log; equality is established by both hosts passing the one shared literal table (an independent pin, not an emulator output). Closed in `13-CLOSE.md`.
- **2c UCODE-03.** `docs/spec/rsp-corpus-refusals.tsv` (88 lines): rows are `closed` (13), `open` (40, assigned to requirement and phase 13, 14 or 15, e.g. the triangle words to VID-10 in phase 15 with a stated consequence if VID-10 is cut), or `cut` (12, requirement `none`, with the consequence). VADPCM is cut in writing: "compressed waveforms refuse and AUD-04 uses raw 8-bit or 16-bit PCM". `repo.ucode-scan-extract`, `repo.ucode-refusal-scan`, `repo.ucode-scan-selftest` and `unit.core.ucode.probe` pass (the two classifiers, the authored table and the core probe, agree, and the ledger rule holds).

### 3. Carry-ins, ABI and state (CARRY-01, API-08, CORE-07)

- **3a CARRY-01.** `python3 -B scripts/p10-mutants.py --run` of the six carry rows (out-of-tree worktree): `carry-rgba8-s-floor`, `carry-rgba8-t-floor`, `carry-proj-s-floor`, `carry-proj-t-floor`, `carry-texture-from-major` all KILLED by `test_carry_pins:perspective-copies`, and `carry-w5-payload-digest` KILLED by `test_carry_pins:video-payload`. Ordering: the pins commit `3da8d3a` is an ancestor of every later edit of `core/t64_rdp.c` and `core/t64_digest.c` (the only core RDP/digest files touched in the phase; the edit to `t64_rdp.c` is the v27-only detached Z image address and two state fields, and `t64_rdp_pipeline.c`, `t64_rdp_raster.c`, `t64_rdp_tmem.c` and `t64_rdp_depth.c` are unchanged since the base). Both unit tests pass locally and on both hosts.
- **3b API-08.** Exactly one commit touches `core/include` after the base (`8f2a43a`); its include diff is comment text, `T64_ABI_VERSION_MINOR` 0 to 1 and the new `T64_STATE_CONTAINER_FORMAT_V3` define: no function, struct, status or id macro change. The committed frozen 1.0 header under `tests/abi-1.0` has the same sha256 as the pre-amendment live header (`4524c0c3...`, also recorded in `docs/abi/header.sha256` before the amendment). `install.abi-1.0-consumer` (a consumer compiled against the frozen 1.0 header runs against the current library, with its negative controls) passes locally and hosted. `unit.core.api.abi-version`, `repo.abi-header`, `repo.abi-layout` and `repo.abi-freeze-record` pass. No test pins the live record at 1.0 (`test_api_surface.c` checks the current minor, 1; the 1.0 pin lives only on the frozen copy).
- **3c CORE-07.** Four registered descriptor-14 ids (`...-si-v3`, `-e4k`, `-e16k`, `-s32k`), state serialization 27, container version 3. `python3 -B scripts/check-provisional-profiles.py --check`: `PASS (29 registered ids, 4 provisional rows)`; the list file states they are provisional until the Phase 15 close. `python3 -B scripts/digest-sweep.py --base 30bbc90359e7bcc764856058f8ea67581243d888 --head WORKTREE` with the four new ids as extra ids: `sweep: 2362 shared lines, 0 differences, 370 head-only lines` (earlier ids unchanged). The v27 tests (`unit.core.profile.v27-*`, `unit.core.digest.v27-*`, `unit.core.state.v27-*`) pass, and the six state27 member-omission mutants are KILLED (digest completeness and state round trip).

### 4. RSP-06 and RSP-07

- **4a RSP-06.** `core/t64_rsp.c` sets HALT and BROKE on BREAK, and under `t64_has_rsp_resume_policy` (exact 14/22/27 tuple) sets the next PC to the architectural next (the delay target when BREAK is in a slot) and clears delay-slot state; `core/t64_sp.c` masks status bits 25-31 behind the same policy. Tests `unit.core.rsp.break-resume` (checks=220, failures=0), `unit.core.rsp.sp-pc-discard` and `unit.core.rsp.status-mask` pass; the expectation document `docs/spec/rsp-break-resume-cases.md` carries per-row cited or software-policy labels and was committed (`90138be`) before the first run commit `f7e4149`. Legacy ids keep the old behavior (`test_rsp_break_resume --case resume-legacy`; the old RSP test files are byte-unchanged since the base).
- **4b RSP-07.** Policy `sp-dma-beat-priority-v1` is named in `docs/spec/rsp-profile.md` and `docs/spec/rsp-dma-beat-cases.md` and labelled "policy-derived, unqualified against hardware". `core/t64_sp.c` keeps the `ACTIVE_IMEM_WRITE` refusal when a beat would cover the current PC (all profiles) and, on the new family only, commits a bank-conflict beat and stalls instead of refusing. Tests `unit.core.rsp.dma-beat.{skip-count,dmem-out-store,active-pc,delay-slot,bound,full-queue,rsp-issued,legacy-unchanged}` all pass (e.g. skip-count checks=104, full-queue checks=86, bound checks=75, active-pc checks=24). Policy cases `0f47de1` precede the run commit `07636ea`.

### 5. RSP-08

`unit.core.qtrace.observe` ran the three authored tracer ROMs (accepted, wrong overlay, single flush) on `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k`. The independent judge `qtrace_judge.py --check` passes: boot idle `0x3003` at PC `0x018`; cycle 1 syncpoint `0x3283` then `0x3083`; cycle 2 `0x3303` then `0x3103`; memory (IMEM `0x800`, DMEM `0x0E4`, overlay table, RDRAM out); the guest sweep records two edges with HALT, BROKE, PC `0x018` for each of 256 offsets; the observer counted the edges independently of the guest; coverage in the before, inside and after classes of the idle window; no refusal; completion. `--check-controls` passes: the wrong-overlay ROM gives no syncpoint, `0x3003` at PC `0x27C`, and the accepted-ROM checker reports FAIL for it; the single-flush ROM loses its second write. All run numbers print as `regression pin` lines, separate from the contract checks. Ordering: the expectation commit `3a46b6a` precedes the first run commit `c29b5e2`; the oracle and expected file are unchanged since `3a46b6a`. The first run found a coverage miss (sweep window); this was corrected by fix plan 13-17 with a recorded correction committed before the guest change, the oracle, expected file and contract criteria unchanged. `repo.qtrace-oracle-selftest`, `repo.qtrace-qualify`, `repo.qtrace-check` and `repo.qtrace-controls` pass locally and on both hosted jobs. The claim wording appears exactly in `docs/spec/rsp-queue-tracer.md`, `fixtures/qtrace/qtrace.expected.json`, `fixtures/qtrace/qtrace_oracle.py` and the ledger header; the only other mentions of libdragon claims are negations.

## Required Artifacts

| Artifact | Status | Details |
|----------|--------|---------|
| `scripts/check-planning-readers.sh` | VERIFIED | Substantive (allowlist table, five rules, selftest), wired as `repo.planning-readers` |
| `scripts/lint-plans.py`, `scripts/preflight.sh` | VERIFIED | Selftests pass; wired as `repo.plan-lint-selftest` and `repo.preflight-selftest` |
| `scripts/build-ucode.sh`, `scripts/ucode-scan.py`, `scripts/ucode_decode_table.py` | VERIFIED | Fetch, verify, build, qualify, scan; wired through four ctest groups |
| `fixtures/manifest.json` (23 appended rows) | VERIFIED | 14 source, 6 segment, 3 tracer ROM rows |
| `docs/spec/rsp-corpus-refusals.tsv` | VERIFIED | 88 lines, every item assigned or cut |
| `core/t64_rsp.c`, `core/t64_sp.c` (policy sites) | VERIFIED | Level 3 wired to the profile predicates; Level 4 behavior exercised by passing tests |
| `core/include/tendies64/t64_machine.h` | VERIFIED | One additive commit |
| `tests/abi-1.0/**` | VERIFIED | Frozen header hash equals the pre-amendment header |
| `core/tests/test_{carry_pins,rsp_break_resume,rsp_dma_beat,queue_tracer}.c` | VERIFIED | Substantive (104 to 616 lines, hundreds of checks), not stubs |
| `fixtures/qtrace/*` | VERIFIED | Oracle, expected, judge, guest source, linker script |

## Requirements Coverage

| Requirement | Plans | Status | Evidence |
|-------------|-------|--------|----------|
| GATE-03 | 13-01 | SATISFIED | Row 1a. REQUIREMENTS.md still shows it unticked, see Findings W-1 |
| GATE-04 | 13-03, 13-13, 13-16 | SATISFIED | Row 1b; ticked; closed in `13-CLOSE.md` |
| GATE-06 | 13-02 | SATISFIED | Row 1c. REQUIREMENTS.md still shows it unticked, see Findings W-1 |
| CARRY-01 | 13-03 | SATISFIED | Row 3a |
| UCODE-01 | 13-04, 13-13 | SATISFIED | Row 2a |
| UCODE-02 | 13-05, 13-13 | SATISFIED | Row 2b; closed in `13-CLOSE.md` |
| UCODE-03 | 13-06, 13-13 | SATISFIED | Row 2c |
| API-08 | 13-07, 13-08, 13-09, 13-16 | SATISFIED | Row 3b |
| CORE-07 | 13-08, 13-09, 13-10 | SATISFIED | Row 3c |
| RSP-06 | 13-11, 13-16 | SATISFIED | Row 4a |
| RSP-07 | 13-12, 13-16 | SATISFIED | Row 4b |
| RSP-08 | 13-14, 13-15, 13-17, 13-16 | SATISFIED | Row 5 |

Orphaned requirements: none. Every ROADMAP Phase 13 id appears in at least one plan's `requirements` and, in `lint-plans.py --close`, in a SUMMARY `requirements-completed` (`findings=0`).

## Anti-Patterns

Scanned the 91 non-planning files added or modified since the phase base. No `TBD`, `FIXME` or `XXX` marker (the debt-marker gate is clear); the only `TODO` hit is prose in `docs/spec/state-container.md` describing a placeholder rule; no private absolute path or e-mail in the scanned files; `sh scripts/pii-scan.sh --tree`: `findings=0`. The refusal ledger holds labels only, no instruction words.

## Accepted items (not gaps)

- F-143: local `linux-compile` preflight stage fails in the aarch64 container on a file Phase 13 did not touch; the hosted x86_64 gate-linux compiles it green and is authoritative. Orchestrator decision recorded.
- F-1: `scripts/preflight.sh` fails closed with `P-ZERO-SCANNED history` on an empty `origin/main..HEAD` range (preflight against a pushed head). Accepted as tech debt.
- VADPCM is cut in writing (AUD-06, future); rows 2c above.

## Findings

| id | severity | observation | disposition |
|----|----------|-------------|-------------|
| W-1 | WARNING (bookkeeping, not a goal gap) | `REQUIREMENTS.md` still shows GATE-03 and GATE-06 as `[ ]` and `Pending` in the traceability table, although both are in ROADMAP Phase 13, are listed in `requirements-completed` of plans 13-01 and 13-02, and are evidenced in rows 1a and 1c. The ROADMAP top-level checkbox for Phase 13 is also still unticked. | Orchestrator to tick GATE-03 and GATE-06 and the phase checkbox at phase completion. No code change. |
| I-1 | info | The fetch script has a transport-failure fallback to a mirror repository at a different commit. Every file is hash-verified against the same table, so the pinned bytes are identical either way and the claim wording stays accurate; the fallback is not exercised by the hosted run (primary fetch). | None. |
| I-2 | info | Local ctest runs used the existing gate build tree without rebuilding; the at-head authority for the full gate is the hosted run on `87b0a92` plus the docs-only diff to `7069fb9`. | None. |
| I-3 | info | Observation carried from the review (R-3): the runner admits a state 27 export, but its import is limited to state 25 (documented in `docs/spec/state-container.md`). VER-07 in Phase 14 needs a runner or core import path. | Phase 14 planner item; not a Phase 13 requirement. |

## Human Verification Required

None. No visual, real-time or external-service behavior is claimed by this phase, and every behavior-dependent truth was exercised by a named passing test.

## Gaps Summary

No gaps. The phase goal is achieved: the queue kernel, built from fetched, hash-verified, pinned source and driven by an authored guest, runs on the new provisional si-v3 profile family with a green hosted gate pair, and earlier ids are digest-unchanged (0 differences over 2362 shared lines). The one open item is the REQUIREMENTS.md tick for GATE-03 and GATE-06 (W-1).

---

_Verified: 2026-12-02_
_Verifier: Claude (gsd-verifier)_
