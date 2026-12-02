---
phase: 14-mixer-to-the-audio-interface
plan: 07
subsystem: audio
tags: [aud-04, mixer, resampling, loop, variants, regression-pins, trailing-cuttable]
status: complete
requires:
  - phase: 14-mixer-to-the-audio-interface
    provides: plan 14-02 base model (fixtures/qmix/qmix_model.py, importable, unchanged here), guest and builder; plan 14-03 observer (core/tests/test_qmix_observer.c, unchanged) and judge; plan 14-06 head 04bdce1
provides:
  - fixtures/qmix/qmix_variants.inc, qmix_variants.py, qmix_variants.expected.json (variant expectation committed before any variant ROM)
  - docs/spec/audio-mixer-variants.md (sets, step derivation, anchors as arithmetic, schedule, limits)
  - QMIX_VARIANTS guest path in fixtures/qmix/qmix.S and the ROM phase14-qmix-variants-s32k (manifest row qmix-variants-rom, build-only)
  - qmix_judge.py --check-variants (with doctored-copy self-test and asserted variant pins)
  - repo.qmix-variants-selftest, unit.core.qmix.variants-observe, repo.qmix-variants-check (inventory 418)
affects: [14-08]
actuals:
  tokens: 26000
  tasks: 4
  commits: 6
plan_head_before: 04bdce18b0463c99b13fc706c59a5387317d2c29
plan_head_after: 5dcd59a580cf11d2d28634a7c575653c753cb04c
requirements-completed: [AUD-04]
requirements-partial: []
key-files:
  created: [fixtures/qmix/qmix_variants.inc, fixtures/qmix/qmix_variants.py, fixtures/qmix/qmix_variants.expected.json, docs/spec/audio-mixer-variants.md]
  modified: [fixtures/qmix/qmix.S, scripts/build-qmix-fixture.sh, fixtures/manifest.json, core/CMakeLists.txt, runner/CMakeLists.txt, fixtures/qmix/qmix_judge.py, docs/spec/audio-mixer-run.md, docs/spec/rsp-corpus-refusals.tsv, docs/evidence/phase13-bases.txt, scripts/check-test-inventory.sh, scripts/preflight-regexes.txt]
key-decisions:
  - "Variant ROM fits the unchanged plan 14-03 observer: four commands V05 (step 0.5), V20 (2.0), V125 (1.25), VLP (looping) on the base settings addresses S1, S2, S2U, S3 and the base outputs OUT0 to OUT3, all four played on the base AI sequence, so the eleven MI AI observation rows of the cases document hold unchanged and no observer edit is needed (core sources untouched)."
  - "Each command has two channels (slot 0 16-bit, slot 1 8-bit hard-left, base volume table entries 0 and 1), so both index shifts (pos >> 13, pos >> 12) are exercised per step value; small core only (limit written)."
  - "Looping waveforms carry 64 authored continuation bytes after the length (byte length+i = byte length-loop+(i mod loop)) because the mixer reads its 64-byte window as it is and applies the loop only at the next window fetch; this yields a seamless-loop hand rule, checked against the model's window mechanics. A zeroed-continuation case shows frames 10 (slot 1) and 12 (slot 0) depend on the overread."
  - "Variant waveforms live at 0x00106000 (stride 0x100), outside every base region; the base waveforms are not copied by the variant ROM."
  - "judge_record and pin_lines gained an optional table argument (default the base expected file and REGRESSION_PINS), so --check and --check-controls are byte-for-byte the same logic; --check-variants adds the guest variant word and the untouched OUTU region rows."
  - "The variant regression pins are asserted by repo.qmix-variants-check (the base precedent), so a Phase 15 profile-text change must re-record them next to the base pins."
deviations:
  - "Commit trailer: the executor brief asks for Co-Authored-By: Claude Sonnet 5.5; the commits carry Co-Authored-By: Claude Opus 5.5, the model that executed them (same as plans 14-01 to 14-06)."
  - "[Rule 3 - Blocking] gov.manifest.repo rejected the first draft of the new row (M-SCHEMA-LENGTH: expected.source 272 characters, maximum 256). The parenthetical about importing the model was dropped from that field before the row was committed (222 characters); harness.rdp-oracle-authority and gov.manifest.repo then passed. Never committed in the failing form."
  - "RED was 15 of 17 cases, not every case: step-1.25-refetch is pure hand arithmetic (no variant module call) and base-bytes-guard checks the base model, so both pass against the empty variant module by design."
  - "Two looping waveforms (16-bit and 8-bit) instead of the minimum one, so the loop wrap is shown with both index shifts (three and four loop subtractions)."
  - "Preflight did not print a final '[preflight] PASS': linux-compile failed only with the accepted F-143 error (runner/tests/test_state_runner.c:2531, -Werror=format-truncation), triggered because core/CMakeLists.txt changed since origin/main; core/tests/test_qmix_observer.c is in cmds.txt and produced no diagnostic. The stages it prevented were run by hand: labels (phase13 43/43, phase14 21/21), cheap (24 of 24 passed); ucode-linux-preprocess would skip (no change under fixtures/ucode or scripts/build-ucode.sh)."
verification:
  - "RED (empty variant module, before any expected file or document): 'qmix variants selftest FAIL (15 of 17 cases)': every anchor case NotImplementedError 'empty variant module', expected-file and basis-rows FileNotFoundError (qmix_variants.expected.json), document-rows FileNotFoundError (audio-mixer-variants.md); step-1.25-refetch and base-bytes-guard ok"
  - "GREEN: 'qmix variants selftest PASS (17 cases)' and 'qmix model selftest PASS (20 cases)'; no model correction was needed (qmix_model.py and qmix.expected.json unchanged since 04bdce1: git diff --quiet)"
  - "Mixer variants expectations commit: c2449a980c3dbed575661b8a83ddaf8be78163f0 (four files alone), recorded in docs/evidence/phase13-bases.txt by 248495a; it is an ancestor of 2fe9800, the first commit touching qmix.S or build-qmix-fixture.sh"
  - "Task 1 verify lines: V1 (both selftests, record line, ancestry) ok; V2 (base expected, layout, waves, cases doc unchanged since 88904a5) ok"
  - "Base ROM sha256 before and after the guest edit: phase14-qmix-s32k 539e2ab04403bd403c914bcb42d422a2951ed220dbb626214c75d1144414401e and phase14-qmix-wrong-sample-s32k bbce43ea423a6c29d283e22da10516d65dc59066f504b56b8e7bc654b3a9a92c, equal; variants ROM 958aef2b75a1f8ca0c69269e30315d0ead7525f5127b6da07d0a877ddf9a78ed, 14968 bytes"
  - "Task 2: manifest 69 entries; git diff 04bdce1 HEAD of fixtures/manifest.json and rsp-corpus-refusals.tsv shows 0 removed lines; repo.qmix-qualify, repo.qmix-model-selftest, repo.qmix-variants-selftest, gov.manifest.repo, harness.rdp-oracle-authority: 5 of 5 passed"
  - "Task 3 first variant run (si-v3-s32k, 0.19 s native): 'qmix variants record PASS' with every row PASS: completed, refusal count 0, kernel idle pc, done magic, 4 activations each with MI AI pending, 11 guest MI AI observations, outputs V05/V20/V125/VLP, OUTU neighbors and region, positions (guest copy and RDRAM), filter state (DMEM and guest copy), packets 0 to 3 bytes and metadata, SP DMA, IMEM destinations, JR targets, spans, R_VARIANT; VER-07 classes a, b, c, all present (observations only). No triage needed; nothing for 14-09"
  - "Doctored-copy self-test: 'PASS doctored copy (one RDRAM output byte of V05) is flagged by the row 'output V05 (OUT0)' [output V05 (OUT0)]' and 'PASS doctored copy (one packet byte of OUT3) is flagged by the row 'packet 3 (OUT3) bytes' [packet 3 (OUT3) bytes]'"
  - "Second observer run byte-identical record (cmp); pins asserted afterwards all 'matches the recorded pin'"
  - "Counts confirmed with ctest -N -R: ^repo\\.qmix- 8, ^repo\\.qmix-variants-selftest$ 1, ^unit\\.core\\.qmix\\.variants-observe$ 1, ^repo\\.qmix-variants-check$ 2; all 75 preflight regex rows 0 mismatches; 'test inventory PASS preset=gate count=418'; ctest -N Total Tests 418; -L phase14: 21 of 21 passed"
  - "Task 4: repo.ucode-refusal-scan and gov.claims.repo passed; build-ucode.sh --check-tracked 'no tracked file has a corpus or segment digest'; pii-scan --tree findings=0; plan-lint findings=0; grep -c 'regression pin' docs/spec/audio-mixer-run.md 17 (base pin lines unchanged)"
  - "Preflight --no-replay --phase-dir (base origin/main 04bdce1, load 3.56): oracle-authority, ctest-counts (75 rows, 0 mismatches), guards, host-load, head-ci (04bdce1 success), timeout-audit (271, 0 too low), pii, digest-sweep (2362 shared lines, 0 differences) ok; linux-compile FAILED with the accepted F-143 error only; labels and cheap run by hand ok; post-gate-replay skipped by --no-replay (no ci.yml step reads a qmix file)"
---

# Phase 14 Plan 07: mixer resampling variants (AUD-04, trailing) Summary

The resampling variants of AUD-04 (steps 0.5, 2.0 and 1.25 and two looping waveforms) match an
expectation that was committed before their ROM existed. The pinned mixer was driven by the
authored guest on `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k`, and the first run passed every
contract row. No triage, fix plan or cut was needed. Claim wording: unmodified libdragon RSP
microcode at a pinned commit, driven by an authored guest.

## What was built

- **Expectation (c2449a9, committed alone):** `fixtures/qmix/qmix_variants.inc` holds the authored
  constants and waveforms. `fixtures/qmix/qmix_variants.py` imports `qmix_model` unchanged and
  replays its `update_and_fetch`, `run_command`, lanes, filter and DMA shape on the variant inputs.
  Its 17-case selftest covers:
  - hand index sequences for every step value, over all 40 frames of both slots
  - the mid-call window refetch with a one-byte lead (V125, frame 26)
  - the loop wrap: position `0x00040000` after call 1, then 3 or 4 subtractions down to `0x00010000`; the stored position `0x00020000` is again past the length
  - the overread dependence
  - positions, hand frame rows, safe-input rules, both accumulator policies and both VMACF alignments, and the filter fixed point
  - an untouched OUTU region
  - the base-bytes guard
  - literal file equality

  `docs/spec/audio-mixer-variants.md` writes all of this as arithmetic.
- **Guest and ROM (2fe9800, 335d8d3):** the `QMIX_VARIANTS` path in `fixtures/qmix/qmix.S` sits
  behind `.ifdef`. The base ROMs rebuild byte-identical. The builder has a third stem, and the
  manifest gains one appended build-only row (`qmix-variants-rom`).
- **Run and judge (5dcd59a):** `qmix_judge.py --check-variants`, `unit.core.qmix.variants-observe`
  and `repo.qmix-variants-check`. The commit also adds the variant pins (asserted) and one ledger
  row for the new waveform-window RDRAM span.

## Variant results

| Variant | Result |
|---------|--------|
| V05 (step 0.5, OUT0) | PASS (RDRAM, packet 0, positions 0x00028000 / 0x00014000) |
| V20 (step 2.0, OUT1) | PASS (RDRAM, packet 1, positions 0x000A0000 / 0x00050000) |
| V125 (step 1.25, OUT2) | PASS (RDRAM, packet 2, positions 0x00064000 / 0x00032000) |
| VLP (looping, OUT3) | PASS (RDRAM, packet 3, positions 0x00020000 / 0x00020000) |

Refusal count 0, MI AI pending at all four activations, the eleven observation rows equal to the
base table. The doctored-copy self-test flags a changed output byte and a changed packet byte.

## Orchestrator actions

- Push (the executor did not push). Plan 14-08 reads the three new names on hosted gate-macos and
  gate-linux, plus the cross-host identity of `phase14-qmix-variants-s32k` (958aef2b..., 14968 bytes).
- AUD-04 stays under requirements-partial: REQUIREMENTS and ROADMAP are untouched by this executor.
- Nothing goes to 14-09, and the cut rule was not triggered.

## Traps for later plans

- A Phase 15 profile-text change moves the variant pins (`VARIANT_REGRESSION_PINS` in
  `qmix_judge.py` and the "Variant regression pins" section of `docs/spec/audio-mixer-run.md`)
  together with the base pins. Re-record both, with the reason.
- `repo.qmix-variants-check` needs `build/gate/qmix-records/variants.json`, written by its own
  fixture setup. `^repo\.qmix-` now counts 8.
- The manifest `expected.source` field has a 256-character maximum (gov.manifest.repo).
- Any default-base preflight hits F-143 at linux-compile while `core/CMakeLists.txt` differs from
  origin/main.

## Self-Check: PASSED

All created files exist. Commits c2449a9, 248495a, 526836b, 2fe9800, 335d8d3 and 5dcd59a are
ancestors of HEAD.
