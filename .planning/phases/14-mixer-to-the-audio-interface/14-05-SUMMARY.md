---
phase: 14-mixer-to-the-audio-interface
plan: 05
subsystem: state
tags: [ver-07, state-27, export-import, split-advance, in-flight-dma, mutants, rsp-mixer]
status: complete
requires:
  - phase: 14-mixer-to-the-audio-interface
    provides: plan 14-03 class record ('- VER-07 in-flight classes: (a) present, (b) present, (c) present, co-occurrence present'), plan 14-04 verdict 'no real defect'
  - phase: 13-corpus-and-queue-transport
    provides: queue tracer ROM, state 27 container, resign_domain helper pattern of core/tests/test_state_v27.c
provides:
  - docs/spec/state-microcode-cases.md (compared values, drain rule, partitions, cut classes, cut selection, doctored-blob control, mutant anchors, limits)
  - core/tests/test_state_v27_microcode.c (cases split-qtrace, split-qmix, import-qtrace, import-qmix, doctored-blob; control modes require-class-b-qtrace and doctored-blob-undoctored)
  - five unit.core.state.v27-microcode names (inventory 410 to 415)
  - mutant rows ver07-import-sp-active-omit and ver07-export-ai-queued-drop in scripts/p10-mutants.py
  - state-container.md VER-07 limit lines (core level; runner import stays state 25 only; no member added)
affects: [14-06, 14-07, 14-08]
actuals:
  tokens: 14300
  tasks: 4
  commits: 3
plan_head_before: 31b00a8cd677229c403bd78d39668ed1b9054bdc
plan_head_after: 852b10afe1911fc198fa6005d9f62d596da20156
requirements-completed: []
requirements-partial: [VER-07]
key-files:
  created: [docs/spec/state-microcode-cases.md, core/tests/test_state_v27_microcode.c]
  modified: [docs/evidence/phase13-bases.txt, core/CMakeLists.txt, scripts/p10-mutants.py, docs/spec/state-container.md, scripts/check-test-inventory.sh, scripts/preflight-regexes.txt]
key-decisions:
  - "Drain rule: packets are drained only on the backpressure stop (a RESOURCE_LIMIT stop whose front event is the AI sample event waiting for packet room) and once after completion; a RESOURCE_LIMIT stop of the per-call event budget does not drain, because it falls at a partition-dependent point. The drain key is the tick of the blocked front event, so drain lists compare across partitions. Written in the invariants document before the first run."
  - "Doctored field: the in-flight SP DMA beat cursor (machine->rsp.dma_beat_cursor, +8), located in the warm-device section by the unique big-endian triple (cursor, setup remaining, active DMA token), not the end tick: on the beat profile completion is driven by the cursor and the descriptor is zeroed at completion, so an end-tick change may converge. Written in the invariants document before the first run."
  - "Mixer cuts: first, middle and last tick of M1 (a, b and c with b in the CONTEXT form: count 2 or the sample event pending) and of M2 (a, descriptor count 2, c), duplicates removed; queue tracer cuts: first, middle and last tick of class (a)."
  - "Mutant anchors extended with the neighboring line; the exporter mutant bounds the loop with 'logical < ai->descriptor_count && logical < 1u' so it drops only the queued descriptor (a bare bound of 1u would add a descriptor when none is queued)."
deviations:
  - "Task 1 step A RED: the research's bare one-line anchors were already unique (1 each); the non-unique RED came from the shorter bare forms an author could reach for ('STATE_STORE(r, m->sp.' 2 times, 'for (logical = 0u; logical < ' 3 times). Extended anchors were used anyway (count 1 each)."
  - "Commit trailer: the executor brief asks for Co-Authored-By: Claude Sonnet 5.5; the commits carry Co-Authored-By: Claude Opus 5.5, the model that executed them (same as plans 14-01 to 14-04)."
  - "The mutant run waited 330 s for the 1-minute load to fall from 14.01 to 7.71 (rule: at most 8, up to 30 minutes)."
verification:
  - "Precondition: tree clean at 31b00a8; audio-mixer-run.md line 66 '- VER-07 in-flight classes: (a) present, (b) present, (c) present, co-occurrence present'; 14-04 verdict 'no real defect'"
  - "Task 1 verify: grep 'class (a)' = 2; '- VER-07 invariants commit: 6e98bfa6a00f64f66f350df3fa5885e4cccbeff2' ancestor of HEAD, the document unchanged since it, the test file untracked at that point; git show --stat 6e98bfa lists only docs/spec/state-microcode-cases.md; pii-scan findings=0"
  - "Task 2 RED: require-class-b-qtrace exit 1 with 'no cut offers class b'; split-qtrace and split-qmix 2 of 2 passed"
  - "Task 3 RED: doctored-blob-undoctored exit 1 (final digest equals the whole run's); GREEN: 5 of 5 '^unit\\.core\\.state\\.v27-microcode\\.' passed"
  - "Task 4: p10-mutants --check-anchors exit 0; both mutants KILLED by test_state_v27_microcode:import-qmix; 7 of 7 '^(repo\\.p10-mutant-anchors|harness\\.state-field-use-audit|unit\\.core\\.state\\.v27-microcode\\.)' passed; 'test inventory PASS preset=gate count=415'; Total Tests 415; plan-lint findings=0; build-ucode.sh --check-tracked clean; git diff of core/t64_*.c, core/include and runner empty"
  - "Preflight --no-replay --phase-dir (default base origin/main 31b00a8): oracle-authority, ctest-counts (72 rows, 0 mismatches), guards, host-load (6.96), head-ci (success), timeout-audit (267, 0 too low), pii, digest-sweep (2362 shared lines, 0 differences) ok; linux-compile FAILED only with the accepted F-143 error at runner/tests/test_state_runner.c:2531 (core/tests/test_state_v27_microcode.c is in cmds.txt and produced no diagnostic); it stopped ucode-linux-preprocess, labels and cheap"
  - "Preflight --no-replay --phase-dir --base HEAD: PASS; linux-compile and ucode-linux-preprocess skipped (no change since 852b10a), labels ok, cheap ok (24 names), post-gate-replay skipped by --no-replay (no retained-evidence producer changed)"
---

# Phase 14 Plan 05: VER-07 split, export and import with microcode and DMA in flight Summary

At core level, the queue tracer ROM and the mixer ROM on `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k` give the same
digest, completion tick, packets, drain list, RDRAM output bytes, SP status, RSP PC and AI status under the whole
advance, a one-tick advance, fixed steps of 7, 997 and 65,537 ticks and a one-tick window around every cut. The same
values come back after an export and import at every cut. Each cut holds asserted in-flight state: on the mixer ROM an
SP DMA in flight with the RSP running, the AI active with a second descriptor queued (or its sample event pending) and
MI AI pending set. Re-exporting each imported machine gives back the same bytes. A doctored in-flight field is caught.
Both mutants are killed. No run found a difference, so nothing goes to fix plan 14-09.

Claim wording, unchanged: unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1 | 6e98bfa | docs(14-05): VER-07 invariants, cut classes, partitions and mutant anchors |
| 1 | 5f92271 | docs(14-05): record the VER-07 invariants commit |
| 2-4 | 852b10a | test(state): split and import with microcode and DMA in flight (VER-07) |

The plan asks for one commit for the test, registrations, mutants, document lines, inventory and regex rows (Tasks 2
and 3 were not committed separately). 852b10a touches under core/ only `core/tests/test_state_v27_microcode.c` and
`core/CMakeLists.txt`, and nothing under runner/.

## Task 1: anchors and invariants

Step A (scratch copy of `scripts/p10-mutants.py` outside the repository, loaded with the tracked tree as root and two
candidate rows staged):

| Anchor | File | Count |
|--------|------|-------|
| `STATE_STORE(r, m->sp.active, descriptor);` (research one-liner) | core/t64_state.c | 1 |
| `for (logical = 0u; logical < ai->descriptor_count; logical++) {` (research one-liner) | core/t64_digest.c | 1 |
| `STATE_STORE(r, m->sp.` (shorter bare form) | core/t64_state.c | 2 (not unique, check-anchors exit 3) |
| `for (logical = 0u; logical < ` (shorter bare form) | core/t64_digest.c | 3 (not unique) |
| used: read line + store line | core/t64_state.c | 1 |
| used: `sequence_exhausted` hash line + loop line | core/t64_digest.c | 1 |

`grep -c -F` over the tracked files gives the same counts for the two one-liners (1 and 1). Invariants commit:
`6e98bfa6a00f64f66f350df3fa5885e4cccbeff2`, recorded in `docs/evidence/phase13-bases.txt` by 5f92271 (only that file).

## Task 2: class control, cut classes and split

RED, `--case require-class-b-qtrace`: exit 1 with `no cut offers class b`.

Class sets of the one-tick observation pass and the cut ticks. All of these are regression pins on a provisional id and
were printed by the test. They are never expectations.

| ROM | Set | Ticks | First | Last |
|-----|-----|-------|-------|------|
| qtrace | (a) | 38804 | 561098 | 710406 |
| qtrace | (b), (c) | 0 | - | - |
| qmix | (a) | 3078 | 565054 | 1006937 |
| qmix | (b) | 867676 | 568763 | 1436438 |
| qmix | (c) | 216969 | 568763 | 1219536 |
| qmix | M1: a, b, c | 1000 | 568823 | 577131 |
| qmix | M2: a, count 2, c | 500 | 573077 | 577131 |

- Queue tracer cuts: 561098, 635400, 710406 (class (a)).
- Mixer cuts: 568823 (M1 first: one descriptor and the sample event pending), then 573077, 575575 and 577131 (each with
  descriptor count 2).
- Completion ticks: qtrace 710481, qmix 1436658.
- Packets: qtrace 0, qmix 4.
- Drains: qtrace has 1 (the end), qmix has 2 (one backpressure drain and the end).

The mixer's M2 interval matches the 14-03 co-occurrence window (573077 to 577131). The whole-run final digest of the
mixer equals the 14-03 pin `d97138e0...` (an observation only).

split-qtrace and split-qmix both pass: every compared value was equal for the whole, one-tick, 7, 997 and 65,537 runs
and for 3 (qtrace) and 4 (qmix) windows. Each window asserts the cut classes again at the cut tick.

## Task 3: import at every cut and the doctored blob

- import-qtrace: at 3 cuts, class (a) held on the source and on the imported machine. The import status was OK with
  reason NONE. The re-export was byte-equal to the blob, the digests at the cut were equal, and every compared value
  at the end equalled the whole run.
- import-qmix: at 4 cuts, classes (a), (b) and (c) held on the source and on the imported machine. Descriptor count 2
  held at the three M2 cuts. Status OK, re-export byte-equal, and every value at the end equal.
- Doctored blob RED (`doctored-blob-undoctored`, the same blob re-signed without any change): import accepted, final
  digest `d97138e0...` equal to the whole run's, so the case fails as it must (exit 1).
- Doctored blob GREEN: the cut is 568823, the first mixer cut with two beats left (beat cursor 0 of 256 bytes). With
  the beat cursor +8 and the blob re-signed, the import was accepted and the run completed with final digest
  `ea915a29073349ef61ec7cf1397847d9e78b12f075ffb0d84645eb3bcd1600e4`, against `d97138e0...` for the whole run. The
  undoctored re-signing equals the exporter's blob, so the signing is right.

## Task 4: mutants, limit lines, TIMEOUT audit

Mutants (worktree driver, load 7.71 at start after a 330 s wait):

| Row | Result | Killing check |
|-----|--------|---------------|
| ver07-import-sp-active-omit | KILLED (4.4 s) | test_state_v27_microcode --case import-qmix |
| ver07-export-ai-queued-drop | KILLED (3.7 s) | test_state_v27_microcode --case import-qmix |

The driver now passes `T64_QTRACE_ROM` and `T64_QMIX_ROM` from the main tree to the worktree test. Each ROM is checked
against the SHA-256 of its manifest row (`qtrace-rom`, `qmix-rom`) before use.

TIMEOUT audit. Native seconds are the highest of three runs at load 6 to 9. The hosted macOS projection is 3.5x native.

| Name | Native s | COST | TIMEOUT | Hosted projection (3.5x) |
|------|----------|------|---------|--------------------------|
| unit.core.state.v27-microcode.split-qtrace | 1.01 | 2 | 30 | 3.5 |
| unit.core.state.v27-microcode.split-qmix | 1.76 | 2 | 30 | 6.2 |
| unit.core.state.v27-microcode.import-qtrace | 1.52 | 2 | 30 | 5.3 |
| unit.core.state.v27-microcode.import-qmix | 2.35 | 3 | 30 | 8.2 |
| unit.core.state.v27-microcode.doctored-blob | 0.95 | 1 | 30 | 3.3 |

Every TIMEOUT is at least 3.5 times native and twice its COST. Preflight timeout-audit: 0 too low.

- state-container.md has a new subsection, "VER-07 with the microcode running (Phase 14 plan 05)". It says VER-07 is
  proven at core level by the five names, the runner import stays state 25 only (`runner/t64_real.c` unchanged, a
  runner state 27 import is open item O-6), and no member was added.
- Bookkeeping:
  - PHASE14_TESTS gained the five names.
  - `preflight-regexes.txt` raised `^unit\.core\.(digest|profile|state)\.` from 29 to 34.
  - Three rows were appended: 5 for `^unit\.core\.state\.v27-microcode\.`, 2 for the split pair, and 7 for the Task 4
    verify regex. All were measured with `ctest -N -R`.

## For the orchestrator

- Push 5f92271..852b10a and this SUMMARY commit. Then read hosted gate-linux and gate-macos for the head. Plan 14-08
  reads the hosted gate-macos seconds of the five `unit.core.state.v27-microcode` names against TIMEOUT 30, and the
  hosted Linux compile of `core/tests/test_state_v27_microcode.c`. Locally the aarch64 container compiled the file
  with no diagnostic; only the F-143 runner unit failed.
- VER-07 stays in requirements-partial. REQUIREMENTS, ROADMAP and STATE are not edited here.
- Nothing goes to fix plan 14-09: no differing value, no missing class, no stall.

## Traps for later plans

- `scripts/p10-mutants.py --run` now needs `build/fixtures/phase13-qtrace-s32k.z64` and
  `build/fixtures/phase14-qmix-s32k.z64` present and equal to their manifest rows, or every run exits 4. Build the
  fixture targets before any mutant run.
- An advance can stop with RESOURCE_LIMIT for two reasons: the per-call event budget, which depends on the partition,
  or AI packet backpressure. A test that drains on every RESOURCE_LIMIT stop gets drain lists that depend on the
  partition. Use `t64_ai_event_waits_for_output_capacity` on the front event, as this test does.
- `t64_test.h` CHECK lines print the absolute `__FILE__`. Never paste raw failure output into a tracked file.
- Class (a) uses `tick < end_tick`. On the beat profile a DMA can outlive its end tick through stalls. The qmix (a)
  count still equals the 14-03 count (3078).
- Cut ticks, class counts and the doctored digest are pins on the provisional id. A Phase 15 profile-text change
  moves them, but the test finds its cuts at run time and asserts no tick.

## Known Stubs

None.

## Self-Check: PASSED

The two created files exist. 6e98bfa, 5f92271 and 852b10a are ancestors of HEAD. `git rev-list --count
31b00a8..852b10a` = 3.
