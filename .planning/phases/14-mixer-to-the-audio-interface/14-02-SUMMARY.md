---
phase: 14-mixer-to-the-audio-interface
plan: 02
subsystem: audio-mixer
tags: [aud-04, rsp-mixer, independent-model, expectations-first, build-only-rom]
status: complete
requires:
  - phase: 13-corpus-and-queue-transport
    provides: the pinned queue kernel and mixer segments (ucode rows), the qtrace guest and builder to copy, the Phase 13 boot and syncpoint protocol
  - phase: 14-mixer-to-the-audio-interface
    provides: plan 14-01 (AUD-05 start raise on the si-v3 family; the PHASE14_TESTS block)
provides:
  - fixtures/qmix/qmix_model.py (standard-library model, --selftest-anchors, --selftest, --emit)
  - fixtures/qmix/qmix_layout.inc and fixtures/qmix/qmix_waves.inc (authored inputs shared by the guest and the model)
  - fixtures/qmix/qmix.expected.json (literal expected PCM, positions, OUTU neighbors, filter state, packet metadata and bytes, MI AI rows)
  - docs/spec/audio-mixer-cases.md (protocol contract, named sets QMIX-A1/A2/A3, hand anchors, hand-derived rows, schedule, limits)
  - fixtures/qmix/qmix.S and qmix.ld (authored guest, not run)
  - scripts/build-qmix-fixture.sh, manifest rows qmix-rom and qmix-wrong-sample-rom, ALL target t64-phase14-qmix-fixture
  - repo.qmix-model-selftest and repo.qmix-qualify (inventory 407)
affects: [14-03, 14-07, 14-09]
actuals:
  tokens: 38941
  tasks: 4
  commits: 6
plan_head_before: 0d4c1f2a99294b87c1fb3bae44bab90c66dccfd3
plan_head_after: cde130e526258c81c517f31b4878b170b8ae41ae
requirements-completed: [AUD-04]
requirements-partial: []
key-files:
  created: [fixtures/qmix/qmix_layout.inc, fixtures/qmix/qmix_waves.inc, fixtures/qmix/qmix_model.py, fixtures/qmix/qmix.expected.json, docs/spec/audio-mixer-cases.md, fixtures/qmix/qmix.S, fixtures/qmix/qmix.ld, scripts/build-qmix-fixture.sh]
  modified: [fixtures/manifest.json, core/CMakeLists.txt, runner/CMakeLists.txt, scripts/check-test-inventory.sh, scripts/preflight-regexes.txt, docs/evidence/phase13-bases.txt]
key-decisions:
  - "The model runs the whole five-command sequence under both ACC47..32 policies (preserve, sign-extend) and both VMACF alignments (bit 16, bit 0) and requires identical bytes; the authored sets are built so that holds (last-frame sign rule, vol*global below 2^31, filter at its fixed point), so the expectation does not depend on the three research C4 hazards. Teeth checked by hand: a negative last-frame sample breaks policy equality, a loud ninth channel breaks alignment equality."
  - "Every settings block carries the same 32-entry volume table and the guest patches the filter state to the effective volumes, so every frame of every command is at the filter fixed point; H6 (the ramp) is a model anchor only, no ramp row is claimed."
  - "A2B (second command on S2) reads samples 40 to 79 only, so the wrong-sample control (channel 0 sample 10) leaves A2B unchanged; the selftest asserts that instead of a difference."
  - "The unaligned A2U second call (9 frames, 36 bytes) moves 40 bytes, so the word after OUTU is a model row (a copy of frame 8), while the word before is hand-derived (preserved)."
  - "Manifest rows carry the four existing Phase 13 segment digests in the recipe text, not in the toolchain list: the manifest checker's M-TOOLCHAIN-PIN rule needs a version token starting with a digit, and the recipe must stay at or under 1024 characters."
deviations:
  - "RED ordering: the two .inc input files were written before the RED run; for the RED run they were moved out of the tree so the empty model failed every case (17 of 17 anchors, 20 of 20 full), then restored unchanged."
  - "Commit trailer: the executor brief asks for a Sonnet 5.5 trailer; the commits carry Co-Authored-By: Claude Opus 5.5 (the model that executed them), as the system attribution instruction says. Same conflict as 14-01."
  - "Builder: the prefix check uses dd plus SHA-256 instead of cmp -n (macOS cmp ignored -n and failed at EOF of the shorter file); caught before the commit."
verification:
  - "Task 1 RED: --selftest-anchors 17 of 17 FAIL and --selftest 20 of 20 FAIL against the empty model (build/14-02/red-anchors.log, red-full.log); GREEN: --selftest-anchors PASS (17 cases), --selftest PASS (20 cases) with the system Python 3.9 as well"
  - "Model commit 3034725b8c5992d340587f3077e2ff48ea707789 (exactly the 3 files); expectations commit 88904a597b5ec0bb33f1ac4a47ff242a36b984e8 (exactly the 2 files); A is an ancestor of B; B is an ancestor of the guest commit 5793473 and the builder/manifest commit 0826a81; no expectation file changed since B"
  - "Task 2: the guest assembles with the pinned Binutils 2.45 (accepted and QMIX_WRONG_SAMPLE); fixtures/qtrace unchanged against 0d4c1f2"
  - "Task 3: both ROMs built (14944 bytes each, sha256 539e2ab0... and bbce43ea...), differ, and rebuild byte-identically; the nm cross-check fails when a layout offset is changed (XVOL_R 0x292 gave 'mixer.elf symbol XVOL_R is at 656 ... = 658'); manifest diff is added lines only; harness.rdp-oracle-authority passed right after the append; 5 of 5 for the Task 3 regex; inventory PASS count=407; manifest 68 entries"
  - "Preflight --no-replay --phase-dir (plan-cited, default base origin/main 0d4c1f2): every stage ok up to digest-sweep (2362 shared lines, 0 differences); linux-compile FAILED with the accepted F-143 aarch64 error, only in runner/tests/test_state_runner.c:2531 (not a file of this plan), which stopped ucode-linux-preprocess, labels and cheap; those ran in the next preflight"
  - "Final preflight --no-replay --base HEAD: PASS (no skip; linux-compile and ucode-linux-preprocess skipped as no C or ucode change since HEAD; phase14 label 10 tests match the block; cheap 24 names ok; post-gate-replay skipped by --no-replay). Host load was 12.4 at its start after a wait to 7.9; the host-load stage only warns"
  - "Task 4: gov.claims/rights/pii.repo, gov.manifest.repo, harness.rdp-oracle-authority 5 of 5; build-ucode.sh --check-tracked PASS; pii-scan findings=0; lint-plans findings=0; no core/tests file names qmix"
---

# Phase 14 Plan 02: Mixer model, guest and build-only ROMs (AUD-04) Summary

An independent, standard-library model of the pinned mixer contract and the literal expected PCM of five mixer commands
(A1 one channel, A2 three channels with a wrapping fold, A2B a second command on the same settings, A3 nine channels on
the large core with a silent ninth channel, A2U an output pointer at 4 mod 8) were committed before any guest, builder,
ROM or run existed. The authored guest and the builder followed. Both ROMs are bound as build-only manifest rows and
checked in the gate. No mixer ROM was run and no emulator output was read: plan 14-03 runs them.

Claim wording, unchanged: unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1 | 3034725 | test(14-02): AUD-04 model commit: authored mixer inputs and the independent model |
| 1 | 88904a5 | docs(14-02): AUD-04 expectations commit: literal expected PCM and the mixer cases document |
| 1 | 09b61aa | test(14-02): register repo.qmix-model-selftest before the mixer guest exists |
| 2 | 5793473 | feat(14-02): authored mixer guest and linker script (source commit, no run) |
| 3 | 0826a81 | feat(14-02): mixer ROM builder, two build-only manifest rows, gate target and repo.qmix-qualify |
| 4 | cde130e | docs(14-02): record the mixer model and expectations commits |

Recorded in docs/evidence/phase13-bases.txt:

- Mixer model commit: 3034725b8c5992d340587f3077e2ff48ea707789
- Mixer expectations commit: 88904a597b5ec0bb33f1ac4a47ff242a36b984e8

## RED and GREEN

- RED (empty model, inputs moved out): `--selftest-anchors` failed 17 of 17 cases; `--selftest` failed 20 of 20.
- GREEN: `--selftest-anchors` PASS (17 cases): segment sizes, H1 to H7, joint rounding, step units, inputs and schedule,
  safe inputs, both accumulator policies, both VMACF alignments, filter fixed point, hand rows, wrong-sample control.
  `--selftest` PASS (20 cases), adding byte equality with qmix.expected.json, a basis on every row, and the hand row
  labels plus the claim in the cases document.

## Limits (as written in docs/spec/audio-mixer-cases.md)

A3 uses a silent ninth channel: it proves the large mixer core is selected and runs; VMACF alignment is not proven (the vendor guide is not fetched in this phase; a later source settles it in a new numbered plan)

Also recorded: the initial ACC47..32 = 0 assumption (only the preserve policy depends on it and the policy equality shows
the bytes do not), the authored 50,000-tick command budget against about 216,919 ticks per played buffer, the 8 KiB
carry not modelled (the buffers avoid it), VADPCM and stereo-flag waveforms excluded, and the 4 bytes after OUTU.

## For plan 14-03 (traps)

- The guest stores R_TIMEOUT markers: boot 1 to 3, sync 16 + k, idle 32 + k, AI not-full 48 + n, AI idle 64. A nonzero
  marker means the schedule stopped there; it is a finding for 14-09, never a reason to widen a bound.
- Results block at physical 0x00180000: per command k at 0x100 + 0x40 k (status, PC, status after clear, nine position
  words at +0x10); MI AI and AI status observations at 0x300 + 8 i (eleven); DMEM filter state (128 bytes) at 0x400; done
  magic 0x514D4958 at 0x0F0; completion symbol t64_qmix_completion.
- The MI AI rows assume each mixer command fits the authored budget; rows 0 and 1 are the AUD-05 family rows (an earlier
  id gives 0 at both).
- The wrong-sample control changes A1, A2, A3 and A2U but not A2B (by construction).
- The builder's nm cross-check reads mixer.elf and queue.elf under the ignored ucode work directory; t64-ucode must have
  run (the CMake target depends on it).

## Preflight

- `sh scripts/preflight.sh --no-replay --phase-dir .planning/phases/14-mixer-to-the-audio-interface` (default base
  origin/main = 0d4c1f2): oracle-authority, ctest-counts (65 rows, 0 mismatches), guards, host-load, head-ci, timeout-audit
  (260 checked, 0 too low), pii and digest-sweep (2362 shared lines, 0 differences) ok; linux-compile FAILED with
  F-143 (the aarch64 container), whose only error is runner/tests/test_state_runner.c:2531, not a file of this plan.
  It stopped ucode-linux-preprocess, labels and cheap.
- `sh scripts/preflight.sh --no-replay --base HEAD`: PASS. The stages the first run did not reach ran here:
  ucode-linux-preprocess was skipped (no change under fixtures/ucode), labels was ok (phase14: 10 tests match the block)
  and cheap was ok (24 names). linux-compile was skipped (no C change since HEAD). post-gate-replay was skipped by
  `--no-replay`: this plan changes no retained-evidence producer and runs no ROM.
- Hosted x86_64 CI remains the Linux authority for the C and CMake change (core/CMakeLists.txt gained the qmix target).

## Self-Check: PASSED

All eight created files exist. All six commits are ancestors of HEAD. `git ls-files core/tests/test_qmix_observer.c`
prints nothing. No mixer ROM was run.
