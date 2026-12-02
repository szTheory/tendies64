---
phase: 14-mixer-to-the-audio-interface
plan: 03
subsystem: audio-mixer
tags: [aud-04, aud-05, rsp-mixer, observer, judge, controls, regression-pins, ledger]
status: complete
requires:
  - phase: 14-mixer-to-the-audio-interface
    provides: plan 14-01 (AUD-05 start raise on the si-v3 family), plan 14-02 (model, expected file, cases document, guest, both ROMs)
  - phase: 13-corpus-and-queue-transport
    provides: the queue tracer observer and judge pattern, the ledger REGISTER row form of plan 13-15
provides:
  - core/tests/test_qmix_observer.c (--rom, --profile, --out, --budget; one-tick sampling, packet drain, one build-tree record)
  - fixtures/qmix/qmix_judge.py (--check, --check-controls; imports qmix_model, reads qmix.expected.json unchanged)
  - unit.core.qmix.observe (fixture setup t64_qmix_results), repo.qmix-check, repo.qmix-controls (inventory 410)
  - docs/spec/audio-mixer-run.md (run identity, observed summary, VER-07 line, controls, limits, labelled pins)
  - docs/spec/rsp-corpus-refusals.tsv (two Phase 14 IMEM rows closed, four observed REGISTER rows appended)
affects: [14-04, 14-05, 14-06, 14-07, 14-08]
actuals:
  tokens: 16614
  tasks: 4
  commits: 1
plan_head_before: 3d99af949c47f949577b5db951e2d147243078d6
plan_head_after: 660360df49008df92a602a4cf55d1befec0c2d08
requirements-completed: [AUD-04, AUD-05]
requirements-partial: []
key-files:
  created: [core/tests/test_qmix_observer.c, fixtures/qmix/qmix_judge.py, docs/spec/audio-mixer-run.md]
  modified: [core/CMakeLists.txt, runner/CMakeLists.txt, scripts/check-test-inventory.sh, scripts/preflight-regexes.txt, docs/spec/rsp-corpus-refusals.tsv]
key-decisions:
  - "The judge's 'kernel idle pc' row reads the first RSP running-to-halted transition after the RSP first runs, and the 'completed' row is the observer's completion break only; the guest's own done magic and timeout marker are a separate row placed after it, so the earlier id's first FAIL is the row named in advance."
  - "AUD-05 rows (for the earlier-id control) are the four observer rows 'MI AI pending at activation N' plus the guest's observation rows 0 and 1 (the cases document's AUD-05 rows)."
  - "The IMEM-destination check excludes descriptors that start while the RSP is halted (boot loads) and additionally counts every tick an IMEM descriptor is active with the RSP running and the PC inside its destination; the DMA-span row is scoped to descriptors that start once the kernel runs (the boot loader's warm-zero transfers above RDRAM come earlier and are not the kernel's)."
  - "Mixer DMA spans in the ledger are classified by RDRAM region (settings, waveforms, outputs), not by PC at activation: the mixer issues DMA through the kernel's helper, so no descriptor starts with the PC in the overlay text."
  - "The doctored-record controls require the specific row to be newly flagged against the undoctored record, so a failing MAIN cannot satisfy them trivially."
deviations:
  - "Task order: the --check-controls mode was written with the judge in Task 1 (all four tasks land in the one commit the plan asks for). Its TDD RED was shown by feeding it records that must fail: MAIN given as WRONG and LEGACY reports 'qmix controls FAIL (2)'; the legacy record given as MAIN fails the three doctored controls; the first doctored-byte form passed trivially on a failing MAIN and was tightened before the commit (see key decisions)."
  - "Preflight ordering: the plan's preflight was run before the commit and stopped at the pii stage because origin/main..HEAD was empty (P-ZERO-SCANNED on a zero-commit range); it was re-run after the commit (below)."
  - "Commit trailer: the executor brief asks for Co-Authored-By: Claude Sonnet 5.5; the commit carries Co-Authored-By: Claude Opus 5.5, the model that executed it, as the system attribution instruction says (same conflict as 14-01 and 14-02)."
verification:
  - "Precondition: tree clean at 3d99af9, load 6.75, mixer expectations commit 88904a5 an ancestor of HEAD; git diff of qmix_model.py, qmix.expected.json, qmix_layout.inc, qmix_waves.inc and audio-mixer-cases.md against 88904a5 empty before and after the run"
  - "Task 1 RED (si-v2-s32k): first FAIL 'FAIL kernel idle pc: got 0x14, want 0x18'; PASS completed; PASS refusal count; all four 'MI AI pending at activation' rows FAIL (missing), guest observations 0 and 1 FAIL (MI AI 0); the plan's verify command exit 0"
  - "Task 1 family run (si-v3-s32k): 58 PASS rows, 0 FAIL, 'qmix record PASS', four VER-07 classes present"
  - "Task 2 verify: ctest -R '^(unit\\.core\\.qmix\\.observe|repo\\.qmix-check)$' 2 of 2 passed (observer 1.03 s native for three runs)"
  - "Task 3 verify: 3 of 3 passed; 'test inventory PASS preset=gate count=410'; ctest -N -R counts 1, 2, 2, 3, 5, 1, 1 for the seven qmix rows; grep VER-07 line 1; grep '^- regression pin' 7"
  - "Task 4: repo.ucode-refusal-scan, repo.rsp-no-hle, repo.si-membership-sites, repo.p10-mutant-anchors, harness.rdp-oracle-authority, gov.claims.repo, gov.rights.repo, repo.qmix-model-selftest, repo.qmix-qualify passed (11 with fixture setups); build-ucode.sh --check-tracked PASS; pii-scan findings=0; lint-plans findings=0; Total Tests 410; ledger rows all nine columns"
  - "Preflight --no-replay --phase-dir (default base origin/main 3d99af9, after the commit): oracle-authority, ctest-counts (69 rows, 0 mismatches), guards, host-load (WARN 20.9), head-ci, timeout-audit (263, 0 too low), pii, digest-sweep (2362 shared lines, 0 differences) ok; linux-compile FAILED only with the accepted F-143 aarch64 error in runner/tests/test_state_runner.c:2531 (xargs ran every unit; core/tests/test_qmix_observer.c compiled under the Ubuntu cc with -Werror and no diagnostic); it stopped ucode-linux-preprocess, labels and cheap"
  - "Preflight --no-replay --base HEAD: PASS; ucode-linux-preprocess ok, labels ok (phase14: 13 tests match the block), cheap ok (24 names); linux-compile skipped (no C change since HEAD); post-gate-replay skipped by --no-replay (no retained-evidence producer changed)"
---

# Phase 14 Plan 03: Mixer run, controls and observed ledger (AUD-04, AUD-05) Summary

The unmodified pinned mixer, loaded as overlay 1 by the pinned queue kernel's own overlay path and driven by the
authored guest, produced RDRAM output and AI packet bytes equal to the expectation committed before the run, for all
five commands, on the first run on the family id. No refusal, no stall, no triage needed. Each AI descriptor
activation had MI AI pending set. The earlier id is RED in exactly the way named in advance.

Claim wording, unchanged: unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1-4 | 660360d | test(audio): unmodified mixer to AI capture on the v1.3 family (AUD-04) |

The plan asks for one commit holding the observer, judge, registrations, inventory, regex rows, run document and
ledger. `git show --name-only` lists `core/tests/test_qmix_observer.c` and `docs/spec/rsp-corpus-refusals.tsv`
together. No expectation file, no core/*.c file, no guest file and no manifest row changed.

## Task 1: RED on the earlier id (ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k)

- First FAIL line: `FAIL kernel idle pc: got 0x14, want 0x18`. This is the row named in advance.
- `PASS completed`, `PASS refusal count`.
- Observed first halt: tick 564985, PC 0x14, SP status 0x3003. The kernel stops at its first BREAK, the guest's boot
  wait runs out (timeout marker 3, `MX_TO_BOOT_IDLE`) and the guest reaches the completion break with no AI write.
- AUD-05 rows: `FAIL MI AI pending at activation 0..3: got missing, want set` (no activation occurs), `FAIL guest MI AI
  observation 0: got MI AI 0, AI status 0x00000000, want MI AI 4, AI status 0x40000000`, the same for observation 1
  (want 0xC0000000). No `PASS MI AI pending at activation` line.

## Task 1: the family run (ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k), full judge output

```
PASS completed
PASS refusal count
PASS kernel idle pc
PASS guest schedule done (done magic, no timeout marker)
PASS AI activation count
PASS MI AI pending at activation 0
PASS MI AI pending at activation 1
PASS MI AI pending at activation 2
PASS MI AI pending at activation 3
PASS AI activation 0 buffer and order (OUT0)
PASS AI activation 1 buffer and order (OUT1)
PASS AI activation 2 buffer and order (OUT2)
PASS AI activation 3 buffer and order (OUT3)
PASS guest MI AI observation 0 (after AI_LEN of OUT0 (start from idle))
PASS guest MI AI observation 1 (after AI_LEN of OUT1 (queued behind OUT0))
PASS guest MI AI observation 2 (after the not-full wait (OUT0 done, OUT1 promoted))
PASS guest MI AI observation 3 (after the AI_STATUS acknowledge)
PASS guest MI AI observation 4 (after AI_LEN of OUT2 (queued behind OUT1))
PASS guest MI AI observation 5 (after the not-full wait (OUT1 done, OUT2 promoted))
PASS guest MI AI observation 6 (after the AI_STATUS acknowledge)
PASS guest MI AI observation 7 (after AI_LEN of OUT3 (queued behind OUT2))
PASS guest MI AI observation 8 (after the not-full wait (OUT2 done, OUT3 promoted))
PASS guest MI AI observation 9 (after the AI_STATUS acknowledge)
PASS guest MI AI observation 10 (after the idle wait (OUT3 done, completion into idle))
PASS output A1 (OUT0)
PASS output A2 (OUT1)
PASS output A2B (OUT2)
PASS output A3 (OUT3)
PASS output A2U (OUTU)
PASS OUTU neighbor before (0x00110800)
PASS OUTU neighbor after (0x001108A4)
PASS positions after A1 (guest copy)
PASS positions after A2 (guest copy)
PASS positions after A2B (guest copy)
PASS positions after A3 (guest copy)
PASS positions after A2U (guest copy)
PASS settings S1 positions in RDRAM after completion (last command A1)
PASS settings S2 positions in RDRAM after completion (last command A2B)
PASS settings S2U positions in RDRAM after completion (last command A2U)
PASS settings S3 positions in RDRAM after completion (last command A3)
PASS filter state left (DMEM 0x250, read by the observer)
PASS filter state right (DMEM 0x290, read by the observer)
PASS filter state (guest copy)
PASS packet count
PASS packet order (descriptor sequence increasing)
PASS packet 0 (OUT0) bytes
PASS packet 0 (OUT0) frames, rate and format
PASS packet 1 (OUT1) bytes
PASS packet 1 (OUT1) frames, rate and format
PASS packet 2 (OUT2) bytes
PASS packet 2 (OUT2) frames, rate and format
PASS packet 3 (OUT3) bytes
PASS packet 3 (OUT3) frames, rate and format
PASS packet overflow
PASS SP DMA log complete
PASS every IMEM destination outside the PC at issue
PASS JR targets inside the loaded text
PASS SP DMA RDRAM spans after kernel start inside RDRAM and 8-aligned
observation VER-07 class a: present
observation VER-07 class b: present
observation VER-07 class c: present
observation VER-07 class all: present
qmix record PASS
```

## Task 2: triage note (decision 3)

All rows PASS, the refusal count is 0 on all three records and the run did not stall (resource-limit yields 0, the
guest's timeout marker 0, done magic present). No category 1, 2 or 3 finding, so there is no correction commit, no guest
fix and nothing for fix plan 14-09 from AUD-04 or AUD-05. Each criterion and what it covers:

- A1 (QMIX-A1, small core, OUT0), A2 (QMIX-A2, three channels with the wrap row, OUT1), A2B (second command after the
  settings round trip, OUT2), A3 (nine channels on the large core with the silent ninth channel, OUT3), A2U (unaligned
  output, OUTU, with the 4 preceding bytes preserved and the model's word after): RDRAM bytes PASS.
- Packets 0 to 3 (OUT0 to OUT3, the bytes the raw-capture bundle would carry): bytes, 40 frames, rate 48,681,812 /
  4224, two channels, 16 bits, s16be, descriptor order: PASS.
- Positions stored back (guest copy after each command and the observer's read of S1, S2, S2U and S3), the DMEM filter
  state (observer and guest copy): PASS.
- AUD-05: MI AI pending set at all four activations (OUT0 from idle at the AI_LEN write, then the three promotions);
  the guest's eleven observations equal the family column: PASS.
- Ledger checks: the one IMEM destination issued with the RSP running (the overlay text load to IMEM 0x288, 2712 bytes,
  PC 0x248) does not cover the PC at issue or on any tick of the transfer; every JR target lies inside the loaded text;
  every SP DMA span after kernel start lies inside RDRAM and is 8-aligned.

VER-07 in-flight class result of the family record:

- VER-07 in-flight classes: (a) present, (b) present, (c) present, co-occurrence present

Per class (tick counts and first ticks are regression pins): (a) SP DMA active with the RSP running, 3078 ticks, first
tick 565054; (b) AI active with two descriptors, 646442 ticks, first tick 573017; (c) MI AI pending set, 216969 ticks,
first tick 568763; all three at once, 500 ticks, first tick 573077 (inside schedule step 7, A2B mixing while OUT0 plays,
OUT1 queued and MI AI pending not yet acknowledged). No class is absent, so no VER-07 blocker is routed to 14-09; plan
14-05 can read the line in docs/spec/audio-mixer-run.md.

## Task 3: controls

| Control | Verdict |
|---------|---------|
| Undoctored main record | not flagged |
| Doctored record, one RDRAM output byte (OUT0 byte 17) | flagged by `output A1 (OUT0)` |
| Doctored record, one packet byte (packet 1 byte 42) | flagged by `packet 1 (OUT1) bytes` |
| Doctored record, only `mi_ai_pending` of activation 1 cleared | exactly one FAIL, `MI AI pending at activation 1`; every other row PASS |
| Wrong-sample ROM | accepted-ROM checker FAIL: outputs A1, A2, A3, A2U and packets 0, 1, 3 (A2B unchanged, as predicted by the cases document) |
| Accepted ROM on si-v2-s32k | first FAIL `FAIL kernel idle pc: got 0x14, want 0x18`, completed and refusal count PASS, every AUD-05 row FAIL |

`repo.qmix-controls` prints `qmix controls PASS`. Controls of the controls (run by hand): MAIN given as WRONG and
LEGACY gives `qmix controls FAIL (2)`; the legacy record given as MAIN fails the undoctored and the three doctored
controls.

Regression pins (recorded on the provisional si-v3-s32k id; asserted by `repo.qmix-check` in a separate section whose
lines all begin `regression pin`; never expectations): completion tick 1436658; AI activation ticks 568763, 785682,
1002601, 1219520; in-flight tick counts (a) 3078, (b) 646442, (c) 216969, all 500; first co-occurrence tick 573077;
SP DMA descriptor count 85; bank-conflict stalls IMEM 339, DMEM 61, queue-full 0; final digest
d97138e09ddf26138644b134ce8278c5d76f0fb612dfc1c3272281bde932fd60.

## Task 4: ledger and limits

- The kernel and mixer rows `IMEM descriptor destination of every later DMA (log it in the Phase 14 tracer)` moved to
  closed with the note `observed by plan 14-03; no destination covered the PC at issue`.
- Appended under the comment line naming 2026-12-02, the profile and `observed refusals: none`: the guest boot text load
  (IMEM 0, 648 bytes, RSP halted), the kernel overlay text load (IMEM 0x288, 2712 bytes, RSP running at PC 0x248), the
  mixer JR targets (5 sites in the overlay text, 4 distinct targets 0x58c to 0x618, all inside 0x288 to 0xd1f) and the
  mixer DMA RDRAM spans (settings 896 bytes in and out, waveform windows 64 bytes in, output rows 8 to 128 bytes, all
  inside RDRAM and 8-aligned). No instruction word.
- The kernel n/a JR-target and DMA-span rows stay open for Phase 15; no mixer cut row and the LTV row are unchanged
  (the diff touches only the two Phase 14 rows plus appended lines).
- docs/spec/audio-mixer-run.md carries the decision 9 limits: ACTIVE_IMEM_WRITE excluded, SP DMA arbitration is
  software policy, SP DMA register read-back not modelled, 8 KiB AI address carry not modelled, VADPCM and stereo-flag
  waveforms refuse or are excluded, the runner raw-capture bundle is not used for the mixer (a limit, not a gap),
  runner state import is state 25 only, A3 does not prove VMACF alignment.

## For the orchestrator

- Push 660360d and the SUMMARY commit. Then read hosted gate-macos and gate-linux for `unit.core.qmix.observe`,
  `repo.qmix-check` and `repo.qmix-controls` and for the Linux compile of `core/tests/test_qmix_observer.c` (open item
  O-7); plan 14-04 records it.
- AUD-04 and AUD-05 stay in requirements-partial; REQUIREMENTS and ROADMAP are not ticked here.
- Nothing is routed to fix plan 14-09 by this plan: no FAIL row, no refusal, no stall, no absent VER-07 class.

## Traps for later plans

- The observer finishes the accepted ROM in about 0.2 s and the earlier-id run in about 0.5 s natively (the earlier
  id runs to the guest's boot timeout at tick 5364982); `unit.core.qmix.observe` is COST 2, TIMEOUT 20.
- For VER-07 (14-05): the co-occurrence window is ticks 573077 to 577131 (500 ticks with all three classes); class (a)
  has 3078 ticks over the whole run and is the scarce one. Promotions happen at the last sample tick of the previous
  packet (activation tick equals the previous packet's last tick).
- The mixer issues its SP DMA through the kernel's helper code, so the RSP PC at descriptor start is in kernel text
  (below 0x288) even for mixer transfers; classify mixer DMA by RDRAM region, not by PC.
- The boot loader issues SP DMA with RDRAM spans above 4 MiB (warm-zero source) before the kernel starts; any span
  check must start at the record's `rsp_first_run_tick`.
- A preflight with the default base on a head equal to origin/main fails pii with P-ZERO-SCANNED (empty
  origin/main..HEAD); commit first, then run it.
- `REGRESSION_PINS` in the judge is asserted only for the family profile; a profile-text change in Phase 15 moves the
  digest and the ticks and must be re-recorded under labelled lines with the reason.

## Known Stubs

None.

## Self-Check: PASSED

core/tests/test_qmix_observer.c, fixtures/qmix/qmix_judge.py and docs/spec/audio-mixer-run.md exist; 660360d is an
ancestor of HEAD; the five expectation inputs are unchanged against 88904a5.
