---
phase: 14-mixer-to-the-audio-interface
verified: 2026-12-02T10:20:00Z
status: passed
score: 4/4 must-haves verified
covered_files:
  - .planning/phases/14-mixer-to-the-audio-interface/14-01-PLAN.md
  - .planning/phases/14-mixer-to-the-audio-interface/14-01-SUMMARY.md
  - .planning/phases/14-mixer-to-the-audio-interface/14-02-PLAN.md
  - .planning/phases/14-mixer-to-the-audio-interface/14-02-SUMMARY.md
  - .planning/phases/14-mixer-to-the-audio-interface/14-03-PLAN.md
  - .planning/phases/14-mixer-to-the-audio-interface/14-03-SUMMARY.md
  - .planning/phases/14-mixer-to-the-audio-interface/14-04-PLAN.md
  - .planning/phases/14-mixer-to-the-audio-interface/14-04-SUMMARY.md
  - .planning/phases/14-mixer-to-the-audio-interface/14-05-PLAN.md
  - .planning/phases/14-mixer-to-the-audio-interface/14-05-SUMMARY.md
  - .planning/phases/14-mixer-to-the-audio-interface/14-06-PLAN.md
  - .planning/phases/14-mixer-to-the-audio-interface/14-06-SUMMARY.md
  - .planning/phases/14-mixer-to-the-audio-interface/14-07-PLAN.md
  - .planning/phases/14-mixer-to-the-audio-interface/14-07-SUMMARY.md
  - .planning/phases/14-mixer-to-the-audio-interface/14-08-PLAN.md
  - .planning/phases/14-mixer-to-the-audio-interface/14-08-SUMMARY.md
  - core/t64_ai.c
  - core/t64_internal.h
  - core/tests/test_ai_start_interrupt.c
  - core/tests/test_qmix_observer.c
  - core/tests/test_state_v27_microcode.c
  - docs/evidence/phase14-perf.md
  - docs/spec/audio-mixer-run.md
  - fixtures/qmix/qmix.S
  - fixtures/qmix/qmix.expected.json
  - fixtures/qmix/qmix_judge.py
  - fixtures/qmix/qmix_model.py
  - scripts/build-qmix-fixture.sh
  - scripts/perf-baseline.py
covered_digest: "v4:sha256:91b6543896727cdb15c0439a92e52dfbb02fc98f22ba36706806c8c21e31a60c"
behavior_unverified: 0
overrides_applied: 0
---

# Phase 14: Mixer to the Audio Interface Verification Report

**Phase Goal:** The unmodified libdragon mixer, loaded by the queue kernel, produces expected samples that reach AI raw capture deterministically, and a first speed baseline exists. The route is microcode, RDRAM, CPU-programmed AI DMA and capture; there is no direct RSP-to-AI path.
**Verified:** 2026-12-02 (checked head 5075c00; hosted evidence head 02e883e, later commits docs only)
**Status:** passed
**Re-verification:** No, initial verification

Claim wording used throughout, exactly: unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest. Evidence tier: authored-scope software interface. Every tick, count and digest recorded on the provisional si-v3 ids is a regression pin, never cross-phase evidence. Nothing here claims libdragon software, games, audio quality, accuracy or hardware compatibility.

Method: the SUMMARYs were not used as evidence. Each result below was re-derived from git history, the code, the tests, the documents and the hosted job logs. The review records (14-REVIEW-audio.md, 14-REVIEW-state-perf.md) were read as claims and cross-checked, not relied on.

## Goal Achievement

### Observable Truths (ROADMAP success criteria)

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | Named channel set: unmodified mixer PCM equals an expectation committed before the first emulator run, and the AI raw capture matches it (AUD-04) | VERIFIED | See SC1 below |
| 2 | On the new profiles, AI raises its interrupt at each DMA start, including from idle, as the cited source describes (AUD-05) | VERIFIED (limit: idle start is an interpretation of secondary text, labelled) | See SC2 below |
| 3 | With microcode running, split and whole advance give equal digests, and so do export and import during an in-flight DMA (VER-07) | VERIFIED | See SC3 below |
| 4 | A script reports latency, guest ticks per host second and the ratio to model time only when digest and completion tick equal pins, adds no gate test and saves one sampling profile (PERF-01) | VERIFIED | See SC4 below |

**Score:** 4/4 truths verified, 0 present-but-behavior-unverified. SC2 and SC3 are behavior-dependent; each has a named behavioral test that I confirmed passing (hosted on both jobs, and locally as single named tests, see Behavioral Spot-Checks).

### SC1: AUD-04, mixer PCM and AI raw capture

- Expectation before run, by ancestry (re-run by me, right order yes, swapped order no for every pair):
  - model commit 3034725 is an ancestor of expectations commit 88904a5 (reverse: no);
  - 88904a5 is an ancestor of the guest 5793473, the builder and manifest 0826a81 and the observer plus judge 660360d (reverse: no for each);
  - variants: c2449a9 is an ancestor of 2fe9800, 335d8d3 and 5dcd59a (reverse: no).
  - `git log` on `qmix.expected.json`, `audio-mixer-cases.md`, `qmix_model.py`, `qmix_layout.inc`, `qmix_waves.inc` and the four variants expectation files lists exactly one commit each (the expectation commit): no correction commit, no later edit.
- Independence: `qmix_model.py` imports only argparse, json, os, re, sys; it parses only the two authored includes. `qmix_judge.py` states it holds no expectation and reads `qmix.expected.json` unchanged. I ran `python3 -B fixtures/qmix/qmix_model.py --selftest` (PASS, 20 cases) and `qmix_variants.py --selftest` (PASS, 17 cases).
- Guest is authored (`fixtures/qmix/qmix.S`: "The guest never reads a value from the emulator to decide what to write"); the mixer is loaded by the kernel overlay path, not copied into IMEM by the guest; no libdragon CPU-side file is used.
- Compare points: the judge compares the RDRAM output buffers (`output <name>` rows), the AI packet bytes copied through the public observer API (`packet N bytes` rows, exact `_first_diff`), packet frames, rate and format, MI AI pending at each activation, filter state, settings positions, SP DMA and JR rows. Exact byte equality, no tolerance.
- Named set ran: A1, A2, A2B (settings round trip), A3 (nine channels, large core), A2U (unaligned output), plus the resampling variants plan 14-07 (not cut: 0.5, 2.0, 1.25 and two looping waveforms passed their first run). The manifest has 69 entries.
- Controls: wrong-sample ROM fails the accepted checker, doctored record flagged, legacy id (si-v2) RED with the row named in advance (`FAIL kernel idle pc: got 0x14, want 0x18`), checked in `repo.qmix-controls` (passes on both hosted jobs).
- Hosted (run 46836192306, head 02e883e, I read both job logs): gate-linux job 143305116737 and gate-macos job 143305116908 conclusion success; `100% tests passed ... out of 418`, `test inventory PASS preset=gate count=418`, `[gate] PASS`. `unit.core.qmix.observe` Passed (Linux 7.16 s, macOS 3.37 s, TIMEOUT 20), `unit.core.qmix.variants-observe` (1.62 s, 0.47 s), `repo.qmix-qualify`, `repo.qmix-check`, `repo.qmix-controls`, `repo.qmix-model-selftest`, `repo.qmix-variants-selftest`, `repo.qmix-variants-check` all Passed on both. `T64_WERROR="ON"` on Linux and no `warning:` or `error:` line in the gate-linux log; the log shows the compile and link of `test_qmix_observer`.
- Accepted limit confirmed present in text: A3 uses a silent ninth channel (proves the large core is selected and runs; VMACF alignment is not proven), recorded in `docs/spec/audio-mixer-cases.md:301`, `docs/spec/audio-mixer-run.md:86` and `14-CLOSE.md`.

### SC2: AUD-05, AI interrupt at each DMA start

- Expectations first: `docs/spec/audio-start-interrupt-cases.md` (07a9daa, hand-derived ticks, rows labelled cited, derived or software policy) is an ancestor of the code and test commit 095c68a (reverse: no). The document has no later commit. The test file first appears together with the code in 095c68a (review R-1, accepted: the RED run was kept in an ignored log); the doc precedes it by ancestry.
- Production change is minimal and exactly gated. `git diff d87ef58 HEAD -- core/t64_ai.c core/t64_internal.h`: two guarded `t64_mi_set_pending(machine, T64_MI_INTERRUPT_AI)` calls (in `activate_queued_descriptor` and in the activate branch of `submit_dma`, the latter being the idle start) and the predicate `t64_has_ai_start_interrupt_policy`, which is true only for descriptor 14, model 22, state 27. Earlier ids keep the Phase 8 rule. Queue capacity is 2, so promotion at completion always passes through the kept legacy raise.
- No raise on queued-behind-active, refused write, single completion to idle, or pause then resume (read in `t64_ai.c`; resume path at the `ai->active && ai->paused` branch sets no pending).
- Seal refresh isolated: commit 4e0d43d is numstat `2 2` on `scripts/check-rsp-no-hle.py` only, changing exactly the `submit_dma` and `activate_queued_descriptor` lines, and it is a descendant of the code commit 095c68a (the refresh follows the edit). `python3 -B scripts/check-rsp-no-hle.py` passes now (`PASS: rsp-no-hle sources_scanned=85`). `git log d87ef58..HEAD -- scripts/check-rsp-no-hle.py` lists only 4e0d43d.
- Hosted: all eight `unit.core.ai.start-interrupt.*` names Passed on gate-linux and gate-macos; compile and link of `test_ai_start_interrupt` shown in the gate-linux log.
- Limit (not a gap): the cited source is secondary (n64brew revision 5924, hashes recorded in the cases document); "from idle" is labelled `cited (secondary), interpretation for the idle case`, and the edge cases E1 to E4 are labelled software policy, unqualified against hardware. The wording is repeated in `docs/spec/audio-interface.md` (family section). This is honest labelling of the criterion's phrase "as the cited source describes"; it does not claim hardware behavior.

### SC3: VER-07, split and import with microcode in flight

- Invariants commit 6e98bfa (`docs/spec/state-microcode-cases.md`, no later commit) is an ancestor of the test commit 852b10a (reverse: no).
- The test (`core/tests/test_state_v27_microcode.c`) computes cut classes from internal accessors and fails when a cut loses its class: class a (SP DMA active with the RSP running), class b (AI active with a second descriptor or a pending sample event, mixer ROM), class c (MI AI pending); `check_cut_classes` is a `T64_CHECK` on each. It compares digest, completion tick, packets (every byte), drain list, RDRAM regions, SP and AI status, and re-export equality.
- Core-level route only: `git diff d87ef58 HEAD` on `core/t64_state.c`, `core/t64_digest.c` and `runner/*.c` is empty; the runner imports only state 25 (accepted limit, written in `docs/spec/state-container.md` as "The runner import stays state 25 only" and "No member was added").
- Mutants `ver07-import-sp-active-omit` and `ver07-export-ai-queued-drop` exist in `scripts/p10-mutants.py`; the review records both KILLED by `import-qmix` in a scratch clone (not re-run by me, load).
- Hosted: the five `unit.core.state.v27-microcode.*` names Passed on both jobs (3.70 to 9.83 s against TIMEOUT 30); compile and link of the test shown in the gate-linux log.

### SC4: PERF-01, pins-gated speed baseline

- `scripts/perf-baseline.py`: `mismatches()` runs on every run's record before any timing is accumulated or printed; a mismatch prints the mismatch and `no timing printed: a pin does not match` and exits 1; the report (`timing ...` lines) is built only after every run passed. A one-minute load above 8 also refuses numbers (exit 3). I ran `python3 -B scripts/perf-baseline.py --self-check`: `self-check PASS pin=1 load=3` (both refusal paths).
- PINS table cites document lines; I confirmed each equals its cited line: `rsp-queue-tracer.md:190` 710481, `:195` digest 403e2368...77b5, `audio-mixer-run.md:102` 1436658, `:108` digest d97138e0...fd60.
- No gate test: `git grep perf-baseline` over every CMakeLists, `scripts/gate.sh`, preflight, `.github` and presets finds nothing outside `.planning`, the script and the evidence file. `scripts/gate.sh`, `.github` and `CMakePresets.json` have no diff since the base. The inventory is 397 + 21 Phase 14 names = 418 (`PHASE14_TESTS` in `scripts/check-test-inventory.sh` has 21 names, none about perf).
- One sampling profile: `docs/evidence/phase14-perf.md` holds the sanitized summary (symbol names and percentages) with the raw profile kept in the ignored build tree; the file carries `uname -sm` only (`Darwin arm64`), the claim wording once, the host-measurement label and the no-claim sentences, and pins-gated numbers from five runs per workload. No workstation path or e-mail found in changed non-planning files.
- Not re-measured by me: the script correctly refuses numbers above load 8 and the host load was 17 to 29 during this verification.

## Specific checks requested

| Check | Result |
|-------|--------|
| Expectation-before-run ancestry | Confirmed for AUD-05, AUD-04 base, AUD-04 variants and VER-07 (right order yes, swapped order no, each pair) |
| `core/include` untouched in Phase 14 | `git diff d87ef58 HEAD -- core/include` empty. Only production changes: `core/t64_ai.c` (+6) and `core/t64_internal.h` (+13, outside `core/include`); `core/CMakeLists.txt` and `runner/CMakeLists.txt` only add test registrations |
| 39 oracle rows and 13 pinned files unchanged | `EXPECTED_CORPUS_PATHS` (13 files) each diff-quiet against the base; `scripts/check-rdp-oracle-authority.py` unchanged; manifest first 66 entries equal to the base, 3 entries appended (`qmix-rom`, `qmix-wrong-sample-rom`, `qmix-variants-rom`), numstat `99 0` (additions only) |
| No new profile id | `docs/abi/provisional-profiles.txt`, `core/t64_machine.c`, `core/t64_isviewer.c` unchanged; the mixer and tracer ROMs use the existing `-s32k` id; no state version change |
| Seal refresh isolation | Isolated 2-line commit 4e0d43d, after the code commit, mutation controls added after it in 2bbc66a (tests only) |
| PERF script semantics | Numbers only when pins match; wrong-pin and busy-host paths print no timing; not in CTest, gate, preflight or CI |
| Claims within authored-scope evidence | The exact wording appears in `audio-interface.md`, `audio-mixer-cases.md`, `audio-mixer-run.md`, `audio-mixer-variants.md`, `state-microcode-cases.md`, `phase14-perf.md`, the ledger and `qmix.S`; a scan of lines added under `docs` and `fixtures/qmix` for accuracy, compatibility, games, audio quality, libdragon software and hardware finds only negations |
| Ledger | Two Phase 14 IMEM-destination rows moved open to closed (with an observed note); five REGISTER lines appended; the 11 VADPCM cut rows and the LTV row are untouched (no `cut` line in the diff); `docs/spec/rsp-instructions.md`, `rsp-queue-tracer.md` and `fixtures/qtrace` unchanged |

## Required Artifacts

| Artifact | Status | Details |
|----------|--------|---------|
| `core/t64_ai.c`, `core/t64_internal.h` | VERIFIED | Real change, predicate-gated, wired at both start sites |
| `core/tests/test_ai_start_interrupt.c` (569 lines) | VERIFIED | 8 CTest names, passing |
| `fixtures/qmix/*` (guest, model, expected, judge, variants) | VERIFIED | Substantive and wired through `core/tests/test_qmix_observer.c` and `repo.qmix-*` registrations |
| `core/tests/test_state_v27_microcode.c` (1043 lines) | VERIFIED | 5 names, class assertions live |
| `scripts/perf-baseline.py`, `docs/evidence/phase14-perf.md` | VERIFIED | Pins-gated, outside the gate |
| `docs/spec/audio-start-interrupt-cases.md`, `audio-mixer-cases.md`, `audio-mixer-run.md`, `audio-mixer-variants.md`, `state-microcode-cases.md` | VERIFIED | Committed before their runs |

## Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| AUD-05 eight cases | `ctest --test-dir build/gate -R '^unit\.core\.ai\.start-interrupt\.'` (build binaries dated after the last core source change) | 8 of 8 passed | PASS |
| AUD-04 observer, check, controls, variants | `ctest -R` on `unit.core.qmix.observe`, `repo.qmix-check`, `repo.qmix-controls`, `unit.core.qmix.variants-observe`, `repo.qmix-variants-check`, `unit.core.state.v27-microcode.doctored-blob` | 14 of 14 passed together with the AUD-05 names (run at load 19.4) | PASS |
| VER-07 split and import | `ctest -R '^unit\.core\.state\.v27-microcode\.'` | 5 of 5 passed (0.78 to 2.08 s, load 17) | PASS |
| Model selftests | `python3 -B fixtures/qmix/qmix_model.py --selftest`, `qmix_variants.py --selftest` | PASS (20 and 17 cases) | PASS |
| PERF refusal paths | `python3 -B scripts/perf-baseline.py --self-check` | PASS | PASS |
| Seal checker | `python3 -B scripts/check-rsp-no-hle.py` | PASS sources_scanned=85 | PASS |
| Full gate | not run by me (not allowed); hosted pair of run 46836192306 read instead | both success, 418 of 418 | PASS (hosted) |

## Requirements Coverage

| Requirement | Source plans | Status | Evidence |
|-------------|--------------|--------|----------|
| AUD-04 | 14-02, 14-03, 14-04, 14-07, 14-08 | SATISFIED | SC1 |
| AUD-05 | 14-01, 14-03, 14-04 | SATISFIED (idle start labelled interpretation of secondary text, software policy) | SC2 |
| VER-07 | 14-05, 14-08 | SATISFIED (core-level route, runner imports state 25 only) | SC3 |
| PERF-01 | 14-06, 14-08 | SATISFIED | SC4 |

No orphaned requirement: REQUIREMENTS.md maps only these four ids to Phase 14.

## Anti-Patterns Found

No TBD, FIXME or XXX marker in the Phase 14 code, test, fixture or script files. No hardcoded-empty or stub path: the judge, observer and test each exercise recorded machine output.

## Accepted items (not gaps)

F-143 (local aarch64 Linux compile; hosted gate-linux is the Linux evidence and passed), F-1, the VADPCM cut (AUD-06), A3 silent ninth channel with the VMACF alignment limit, runner imports state 25 only, plus the limits listed in 14-CLOSE.md (ACTIVE_IMEM_WRITE excluded, SP DMA arbitration software policy, register read-back not modelled, 8 KiB AI address carry not modelled, runner raw capture not used for the mixer).

## Notes (advisory, do not change the status)

1. Bookkeeping left to the orchestrator: the Phase 14 checkbox line in ROADMAP.md (line 69) and the Progress table, and the STATE.md focus and stopped-at lines still describe Phase 13 as complete and Phase 14 as next. REQUIREMENTS.md ticks and the 14-CLOSE.md lines are consistent with this verification.
2. Several SUMMARY bodies (14-01, 14-03, 14-04, 14-05, 14-07) still say "stays in requirements-partial" in narrative text while their frontmatter lists the ids under requirements-completed; the frontmatter is the one the close record reads. Harmless wording drift.
3. `docs/spec/audio-start-interrupt-cases.md` and `scripts/perf-baseline.py` do not carry the exact claim sentence themselves; the family section of `audio-interface.md` and `docs/evidence/phase14-perf.md` carry it for them (accepted as R-3 and R-10 in the reviews).
4. The PERF script's pins cite document line numbers (`:102`, `:108`, `:190`, `:195`); a later edit that shifts those lines leaves the citations stale while the values still match. The R-2 label edit kept the file at 127 lines for this reason. Phase 15 pin re-recording should update both together.
5. Hosted evidence is for head 02e883e; the four later commits change planning files and one line of `docs/spec/audio-mixer-run.md` only (`git diff --stat 02e883e HEAD`).

## Human Verification Required

None. No PLAN carries a `human-check` block, and no truth is left present-but-behavior-unverified.

## Gaps Summary

No gaps. All four ROADMAP success criteria and the four requirement ids are backed by history, code, tests that I re-ran as single named names and the hosted job logs, with the limits above stated rather than hidden.

---

_Verified: 2026-12-02_
_Verifier: Claude (gsd-verifier)_
