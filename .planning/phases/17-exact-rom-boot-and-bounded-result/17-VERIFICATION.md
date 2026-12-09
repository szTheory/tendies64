---
phase: 17-exact-rom-boot-and-bounded-result
verified: 2026-12-09T17:00:25Z
status: gaps_found
score: 3/4 must-haves verified
covered_files:
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-01-PLAN.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-01-SUMMARY.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-02-PLAN.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-02-SUMMARY.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-03-PLAN.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-03-SUMMARY.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-04-PLAN.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-04-SUMMARY.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-05-PLAN.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-05-SUMMARY.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-06-PLAN.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-06-SUMMARY.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-07-PLAN.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-07-SUMMARY.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-08-PLAN.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-08-SUMMARY.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-09-PLAN.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-09-SUMMARY.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-10-PLAN.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-10-SUMMARY.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-11-PLAN.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-11-SUMMARY.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-12-PLAN.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-12-SUMMARY.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-13-PLAN.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-13-SUMMARY.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-14-PLAN.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-14-SUMMARY.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-15-PLAN.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-15-SUMMARY.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-16-PLAN.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-16-SUMMARY.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-17-PLAN.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-17-SUMMARY.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-18-PLAN.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-18-SUMMARY.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-19-PLAN.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-19-SUMMARY.md"
  - "build/phase17/attempt-07/result.json"
  - "build/phase17/attempt-07/t64phase17.H0SlEP/child-report"
  - "build/phase17/t64_phase17_run_v1_pins.h"
  - "core/include/tendies64/t64_machine.h"
  - "core/t64_digest.c"
  - "core/t64_internal.h"
  - "core/t64_machine.c"
  - "core/t64_phase17_boot_pins.h"
  - "core/t64_pi.c"
  - "core/t64_scheduler.c"
  - "core/tests/test_phase17_admission.c"
  - "docs/evidence/phase17-attempt-07-status.md"
  - "docs/evidence/phase17-attempt-07.json"
  - "docs/evidence/phase17-prior-sweep.json"
  - "docs/spec/real-run-protocol.md"
  - "fixtures/phase17/boot-policy.json"
  - "fixtures/phase17/run-binding.json"
  - "runner/t64_phase17_observe.c"
  - "runner/t64_phase17_observe.h"
  - "runner/t64_real.c"
  - "runner/t64_real_run_v1.c"
  - "runner/t64_real_run_v1.h"
  - "runner/t64_result_check.c"
  - "runner/t64_supervisor.c"
  - "runner/tests/test_phase17_observe.c"
  - "runner/tests/test_real_run_v1.c"
covered_digest: "v4:sha256:de7675346ee8de6dde3e3a578965926daf95261acd4635ca365c3bf82ada6ada"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: gaps_found
  previous_score: 3/4
  gaps_closed:
    - "Observer PI-completion classification defect (the completion-dispatch record no longer resets pi_write_step; the stage-2 DMA completion now passes and stage2-entry is reached)"
  gaps_remaining:
    - "Success criterion 1: guest-visible handoff to the packaged ELF through the guest loader (and the expected 23-byte transcript plus code-13 completion) within the pinned bound."
  regressions: []
gaps:
  - truth: "Success criterion 1: the supervised production runner admits the exact ROM under one additive NTSC/cartridge/4 MiB profile, and guest-visible progress shows the named prepared IPL3-entry state, execution of the exact custom font-free IPL3, and handoff to the packaged ELF through the guest loader."
    status: failed
    reason: "Admission, prepared IPL3 entry, IPL3 execution, a byte-correct stage-2 DMA, stage2-entry at the pinned PC, and the loader's ELF-load DMA sequence are all observed. But the guest does not complete the handoff: it never reaches embedded-elf-load, stage3-entry, elf-entry, the 23-byte transcript, or the code-13 completion. At the 600,000-tick bound it is still executing a verified decompression loop at PC 0x803ff918 in code loaded by the ELF-load DMA. The ELF-handoff clause is unmet; this is not a pass."
    artifacts:
      - path: "build/phase17/attempt-07/result.json"
        issue: "Raw t64.real-run v1 envelope: host.status ok, report_valid true, child exit 0; guest.verdict timeout, stop_kind guest-bound; milestones prepared-ipl3-entry (tick 0), ipl3-first-retire (tick 1), stage2-dma (tick 528973, transfer_sha256 == sealed 8fb676da…), stage2-entry (tick 530794, PC 0x803ffb78); retired 599935; completion null; capture 0 bytes. first_failure guest-bound at tick 600000, PC 0xffffffff803ff918, opcode 0x00801025."
      - path: "docs/evidence/phase17-attempt-07.json"
        issue: "Honest non-passing receipt; it records the new frontier but cannot supply the missing ELF handoff, transcript, or completion."
      - path: "runner/t64_phase17_observe.c"
        issue: "No defect: the 17-18 fix is present and working (see Observer Fix Confirmation). The remaining gap is guest runtime, not observer classification."
    missing:
      - "Determine, with runner-side instrumentation or an owner-approved diagnostic, whether the stage-2 loader's decompression at PC 0x803ff918 makes forward progress to completion and at what guest tick the ELF handoff (embedded-elf-load, stage3-entry, elf-entry) is reached. Do not widen the sealed 600,000-tick bound without that evidence."
      - "If the loader completes only beyond the pinned bound, treat the bound as an owner/scope decision (it is a sealed qualifying limit), not a code fix."
      - "Reach and record embedded-elf-load (decoded-ELF digest 786caf5e…), stage3-entry (0xb0001040), elf-entry (0x80000400), the 23-byte transcript 'tendies64 libdragon 21\\n' (SHA-256 96d7cb05…), and the code-13 completion at 0x8000e9a8."
advisory: []
behavior_unverified_items: []
coincidental_reliance_items: []
decision_coverage:
  honored: 0
  total: 0
  not_honored: []
---

# Phase 17: Exact ROM Boot and Bounded Result Verification Report

**Phase Goal:** A developer can run the exact authored standard ROM through the guest-executed font-free IPL3 and its embedded ELF under one named profile, with a decisive guest result within a deterministic bound.
**Verified:** 2026-12-09T17:00:25Z
**Status:** gaps_found
**Re-verification:** Yes — fifth verification; after the 17-18 observer fix and the 17-19 attempt-07 run.

## Goal Achievement

The phase goal is a conjunction: admit the exact ROM under the named additive profile, execute the guest font-free IPL3, hand off to the embedded ELF through the guest loader, and obtain a decisive bounded guest result. Attempt 07 establishes admission, prepared IPL3 entry, IPL3 execution, a byte-correct stage-2 DMA, `stage2-entry` at the pinned PC, and the loader's ELF-load DMA sequence. The guest still does not reach the embedded ELF: at the 600,000-tick bound it is executing a verified decompression loop in code the loader DMA'd in, and `embedded-elf-load`, `stage3-entry`, `elf-entry`, the transcript, and the code-13 completion were never observed. The goal is not achieved.

The 17-18 observer fix is genuinely fixed and the frontier moved. This report confirms both from the raw envelope and source, not from any SUMMARY.

### Observable Truths (roadmap success criteria)

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | Criterion 1: The supervised production runner admits the exact ROM under one additive NTSC/cartridge/4 MiB profile, and guest-visible progress shows the named prepared IPL3-entry state, execution of the exact custom font-free IPL3, and handoff to the packaged ELF through the guest loader. | ✗ FAILED | Admission and prepared entry are real: raw `build/phase17/attempt-07/result.json` identity matches ROM `bdc226f0…`, profile `ntsc-cart-4m-libdragon-fontfree-v1` (`ee172126…`), binding `dbcc7f23…`, boot policy `ce07ed07…`, input `6d5593bc…`. Observer emitted `prepared-ipl3-entry` (tick 0, PC `ffffffffa4000040`) and `ipl3-first-retire` (tick 1, instruction `3044d236`). The stage-2 DMA is byte-correct: `transfer_sha256 == expected_sha256 == 8fb676da…`, cart `0x10001150`, dram `0x003ffb78`, length `0x488`, step 4. The guest reached `stage2-entry` at the pinned PC `0xffffffff803ffb78` (tick 530794) and issued four more ELF-load DMAs (tokens 2–5). But there is no `embedded-elf-load`, `stage3-entry`, `elf-entry`, transcript, or completion; the run is guest-bound at tick 600000. The ELF-handoff clause is unmet. |
| 2 | Criterion 2: Changed-content or wrong-digest, malformed, truncated, oversized and wrong-profile fixtures reaching the production admission path are refused before guest progress and leave machine state unchanged. | ✓ VERIFIED | `core/t64_machine.c` admission runs the pinned Phase 17 preflight and exact `phase17_rom_matches` before any swap; `core/tests/test_phase17_admission.c` asserts refusal leaves allocation counts, trace counts, digest, and ROM size unchanged. Executed here: `unit.core.phase17-candidate-preparation: checks=208 failures=0`. `core/` is unchanged since `f2a1d8c`, so this is the previously verified behavior. |
| 3 | Criterion 3: The supervised run reports a pass only when independently expected output and a build-bound completion event both occur within a guest-tick cap. The versioned contract reports guest progress, guest verdict and host/runner status separately and preserves existing result meanings, including v2. | ✓ VERIFIED | `docs/spec/real-run-protocol.md` and `runner/t64_real_run_v1.c` require all eight ordered milestones, pinned values, transcript byte/SHA match, and code-13 completion for pass; host/guest/progress are separate fields. Executed here: `test_real_run_v1` 70/70 including the legacy three-key dma parse control (check 13). The attempt-07 envelope is a valid non-passing report: host `ok`, guest `timeout`; the standalone strict checker returns `ok` (exit 0). |
| 4 | Criterion 4: Any CPU or OS change traces to the first reached refusal and an independently checked, reached operation. Changed machine behavior is isolated to the new profile, whose boot and device policy strings identify the actual behavior. Older profile identities, behavior and ABI remain stable. | ✓ VERIFIED | The new descriptor is additive and gated by `is_phase17_profile`; Phase 17 core changes are exactly `4267c1c`, `109d26e`, `f2a1d8c`, and `git diff f2a1d8c..HEAD -- core/` is empty (no core change in 17-13…17-19). `docs/evidence/phase17-prior-sweep.json`: status `pass`, `differences: 0` across the 29 registered profiles. |

**Score:** 3/4 truths verified (0 present, behavior-unverified).

### 17-18 and 17-19 Plan Must-Haves (current frontier plans)

The latest gap-closure plans were checked directly. They are met; they do not change the phase verdict because they deliver a diagnosis and a run, not the ELF handoff.

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| P1 | The observer no longer treats the scheduler PI completion-dispatch record as a second `PI_ISSUE`: it leaves `pi_write_step` at 4 and records a distinct non-resetting `'d'` entry. | ✓ VERIFIED | `git show cea6c07 -- runner/t64_phase17_observe.c` adds the `else if (observer->pi_issued)` arm calling `step_log_add(..., 'd', 0, value, step, step)`. Raw `step_log` shows `529554|d|00000000|00000488|4|4` then `529554|c|00000000|00000001|4|4`. |
| P2 | The stage-2 DMA milestone is derived at `PI_COMPLETE` from latched machine state (masked DRAM `0x003ffb78`, cart `0x10001150`, length `0x487`) plus the unchanged sealed transferred-RDRAM digest, not from the write-sequence counter. | ✓ VERIFIED | `git show cea6c07` replaces the `pi_write_step != 4u` gate with the latched `pi_has_dram`/masked-DRAM/`pi_has_cart`/cart/`pi_has_length_register`/length checks; the digest check is unchanged. The raw transfer digest equals the sealed pin and the milestone passed. |
| P3 | Specificity survives: wrong length, wrong DRAM, wrong cart, wrong PC, and digest mismatch are still rejected; Cases A–E and the v1 controls stay green. | ✓ VERIFIED (with a noted coverage nuance) | `test_phase17_observe` 18/18 (including Case E checks 14–15) and `test_real_run_v1` 70/70. Wrong length (Case B) and digest mismatch (Case D) are directly exercised; wrong cart/DRAM are rejected at issue-match (step ≠ 2 → `fail_observation` STAGE2_DMA) and wrong PC leaves `pi_dma_pc_retired` unset, so no `stage2-dma` milestone is emitted. Those three are source-verified but not each isolated by a named test (see Anti-Patterns ℹ️). |
| P4 | The fix is confined to `runner/`; no core, profile, pin, serializer, or spec change; no requirement marked complete. | ✓ VERIFIED | `git diff f2a1d8c..HEAD -- core/` empty; `git show --stat cea6c07` and `0a237f1` touch only `runner/`; `REQUIREMENTS.md` and `ROADMAP.md` still show Phase 17 open. |
| P5 | One bounded attempt-07 with the fixed observer and `T64_REAL_KEEP_WORKSET=1` produces a valid envelope whose preserved workset passes the standalone checker, records the honest guest outcome, and leaves prior attempts unchanged. | ✓ VERIFIED | Raw envelope `fd4d480a…`; child report `00de7148…`; capture 0 bytes; standalone checker `ok` exit 0; `guest_verdict timeout`; attempts 01–06 hashes unchanged (see Immutability). |

## Observer Fix Confirmation (independent, from source and raw log)

The 17-18 defect and its fix are confirmed from the code and the raw step log, not from the SUMMARY:

- **The fix is present.** `git show cea6c07` changes only `runner/t64_phase17_observe.c`: the PI_ISSUE branch now splits into a matched-issue arm, a new `else if (observer->pi_issued)` completion-dispatch arm (logs `'d'` with `from == to`, no step mutation), and the unchanged pre-issue arm. The completion gate no longer consults `pi_write_step`.
- **The raw log proves it held.** At the completion tick the scheduler dispatch is `529554|d|00000000|00000488|4|4` and the real `PI_COMPLETE` is `529554|c|00000000|00000001|4|4`; the step stays at 4, so the stage-2 DMA completion gate passes. This is exactly the record that drove `4→0` in attempt 06.
- **No `core/` change.** `git diff f2a1d8c..HEAD -- core/` is empty and `git diff a12a4c4..HEAD -- core/` is empty. The fix is runner-only.

## New-Frontier Assessment (real, not an artifact)

The frontier was checked against the ROM, not accepted from prose:

- **PC mapping.** PC `0x803ff918` maps to ROM offset `0x1acc` through the token-3 ELF-load DMA (`dram 0x803ff8e0 <- cart 0x10001a94`, 448 bytes). The four bytes there are `00801025` = `or $v0, $a0, $zero`, matching the recorded opcode. The code is real and loaded by the loader's DMA sequence.
- **The code is a decompression loop.** Disassembly of the loaded segment (entry `0x803ff8e0`) shows an outer loop `0x803ff8f0…0x803ffa0c` that reads input at `a0`, advances `a0` every iteration (at least +1 for the control byte, plus the match length), copies output via `LDL/LDR/SDL/SDR` (8 bytes per iteration), and terminates when `a0 >= a1`. A helper at `0x803ffa40` polls `PI_STATUS` (`0xa4600010`) and waits while the input pointer is not yet within the DMA'd region.
- **It is not waiting after the last DMA.** The last ELF-load transfer (token 5, cart `0x10001c70` → dram `0x8000a310`, `0x133c6` bytes) completed at tick 574794. After completion `PI_STATUS` is not busy, so the wait helper returns immediately and the decompressor processes the buffer; 25,206 ticks remained to the bound.
- **It is executing, not faulting.** `retired` is 599,935 of 600,000 ticks (the CPU retires on nearly every tick), `stop_kind` is `guest-bound` (not `unsupported-execution`), `first_failure.epc`/`cause` are null, and no CPU exception was recorded.
- **Conclusion (bounded).** The evidence shows genuine, forward-progressing decompression in the stage-2 loader, not a stalled wait, an unimplemented instruction, or a device fault. It does **not** prove the handoff completes with more ticks. The decompressed ELF is 119,160 bytes; the copy loop is roughly one instruction per output byte, and only ~25,206 ticks were available after the last DMA, so a completion estimate beyond the bound is plausible but unmeasured. A precise determination needs the next plan's instrumentation (or an owner-approved diagnostic), not a blind bound change.

## Bound Assessment (is the pinned bound the right lever?)

The bound is sealed at 600,000 guest ticks and the run correctly returns a decisive `timeout` (`guest-bound`). The evidence supports that the guest is progressing through a real decompression and that the bound is what truncates it; it does **not** prove the loader would finish given more ticks. Therefore:

- The pinned bound is plausibly the truncating lever, but widening it is an **owner/scope decision**, not a code fix. The bound is a sealed qualifying limit in `fixtures/phase17/run-binding.json` and `docs/spec/real-run-protocol.md`; changing it changes the contract.
- No core/device fix is indicated. The PI model behaves correctly (the DMA completes and the digest is byte-correct), and the loader executes real code.

Do not widen the bound without the measurement the next plan should produce.

## Deferred Items

None. The remaining gap is the Phase 17 guest boot itself; Phase 18 is qualification and claim boundaries, not guest execution, so it cannot absorb this gap.

## Advisory (New Scope, Unevidenced)

None. No new-scope, unevidenced findings were raised in this re-verification.

## Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `core/t64_machine.c` | Additive descriptor, exact preflight, prepared-entry route | ✓ VERIFIED | Present and gated; unchanged since `f2a1d8c`. |
| `core/t64_phase17_boot_pins.h` | Exact ROM/prefix/payload/policy pins | ✓ VERIFIED | Values match `fixtures/phase17/boot-policy.json`, `run-binding.json`, and the live ROM hash. |
| `fixtures/phase17/boot-policy.json` | Independently specified policy and prepared ranges | ✓ VERIFIED | Boot route/status, 131072-byte ROM, prepared entry PC, remaining cartridge range; SHA-256 `ce07ed07…`. |
| `fixtures/phase17/run-binding.json` | Sealed profile/build/contract/candidate identity | ✓ VERIFIED | SHA-256 `dbcc7f23…` matches pins and raw result identity; stage2 data offset 4432, 1160 bytes, digest `8fb676da…`. |
| `core/tests/test_phase17_admission.c` | Public API and refusal evidence harness | ✓ VERIFIED | Executed: 208 checks / 0 failures. |
| `docs/spec/real-run-protocol.md` | Public v1 contract and pass invariants | ✓ VERIFIED | Closed schema, bounds, pass rule, host/guest separation, v2 non-interference; additive dma keys are allowed-but-optional. |
| `runner/t64_real_run_v1.c` | Bounded writer/parser and pass invariants | ✓ VERIFIED | 70/70 independent controls pass; additive dma keys are allowed-but-optional and the legacy three-key shape parses. |
| `runner/tests/test_real_run_v1.c` | Positive and negative sealed-report controls | ✓ VERIFIED | Executed: 70 tests pass, including the legacy dma control and the new-field round-trip. |
| `runner/t64_supervisor.c` | Production opt-in bounded supervisor | ✓ VERIFIED | Exactly one candidate invocation, one mode selector, no `--capture-out`; `T64_REAL_KEEP_WORKSET=1` retained the attempt-07 workset; child exit 0. |
| `runner/t64_real.c` | Verified descriptor child runner | ✓ VERIFIED | Child created and exited 0 per raw result. |
| `runner/t64_phase17_observe.c` | Guest trace observer, milestone emission, PI-completion probe, ordered step log, completion-dispatch classification | ✓ VERIFIED | The 17-18 fix is present: post-issue kind-1 records are logged as non-resetting `'d'` entries and the completion gate is derived from latched machine state. |
| `runner/t64_phase17_observe.h` | Observer probe and step-log fields | ✓ VERIFIED | Step-log buffer, length, overflow, and read counter present and wired. |
| `runner/tests/test_phase17_observe.c` | Synthetic regression for the real trace order, the resetting write, the completion-dispatch record, and both PI-completion sub-cases | ✓ VERIFIED | Executed: 18/18 pass, including checks 14 and 15 (Case E). |
| `runner/t64_result_check.c` | Strict v1 checker | ✓ VERIFIED | HEAD-built checker accepts the attempt-07 workset (`ok`, exit 0). |
| `docs/evidence/phase17-attempt-07.json` | Fixed-observer attempt receipt | ✓ VERIFIED | Present, substantive; records the raw envelope hash, the honest timeout, the standalone checker, provenance, and backward-compat evidence; `phase17_pass_claim: false`. |
| `docs/evidence/phase17-attempt-07-status.md` | Human-readable outcome and next action | ✓ VERIFIED | Quotes the raw step log, reconciles the classification, and states the bound is not widened. |
| `docs/evidence/phase17-prior-sweep.json` | Portable 29-profile continuity | ✓ VERIFIED | status `pass`, `differences: 0`; prior profile identities unchanged. |

## Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| `runner/t64_phase17_observe.c` | `core/t64_pi.c` | PI DRAM 24-bit mask and the `0x0460000c` start_dma trigger | WIRED | Observer masks `0x803ffb78` to `0x003ffb78`; the PI model stores the masked register. |
| `runner/t64_phase17_observe.c` | `build/phase17/t64_phase17_run_v1_pins.h` | `T64_PHASE17_RUN_STAGE2_TRANSFER_SHA256` and the latched DMA pins at completion | WIRED | Raw envelope's `expected_sha256` equals the sealed pin; the probe hash equals it; the latched cart/dram/length match the pins. |
| `runner/t64_real_run_v1.c` | `build/phase17/t64_phase17_run_v1_pins.h` | Serializes the pinned expected digest as `first_failure.dma.expected_sha256` | WIRED | Raw envelope carries `expected_sha256`; the pin file is unchanged. |
| `runner/t64_phase17_observe.c` | `core/t64_scheduler.c` | The observer reads `T64_TRACE_DEVICE_PI`/`T64_TRACE_KIND_PI_ISSUE` records that `dispatch_front` emits | WIRED | The completion-dispatch record is now classified as `'d'` (non-resetting), not a second issue. |
| `docs/evidence/phase17-attempt-07.json` | `build/phase17/attempt-07/result.json` | Receipt records the raw envelope hash and verbatim step log | WIRED | Raw hash `fd4d480a…` matches the receipt; `step_log` strings are identical to the child report. |
| `core/t64_machine.c` | `core/t64_phase17_boot_pins.h` | Fixed checked ROM hash, prefix, payload, policy | WIRED | Compile-time pins used in descriptor and admission. |
| `runner/t64_supervisor.c` | `runner/t64_real.c` | Paired binaries and verified inherited descriptors | WIRED | Child forked, exit 0 observed. |

## Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| `runner/t64_phase17_observe.c` | `first_failure.dma.step_log`, `.step`, `.transfer_sha256` | Machine trace stream and RDRAM read at completion | Yes — the log is the live trace order; the digest is read from the machine and equals the sealed pin | ✓ FLOWING |
| `runner/t64_real_run_v1.c` | `first_failure.dma.*`, `progress.milestones` | Observer child report | Yes — raw envelope round-trips step/log/digests/milestones; standalone checker accepts | ✓ FLOWING |
| ELF handoff data (`embedded-elf-load`, transcript, completion) | — | Would require stage3-entry and beyond | No — the guest never reached it | ✗ DISCONNECTED (expected gap) |

## Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Admission refusal/state-unchanged | `T64_TEST_IPL3_PATH=build/fixtures/ipl3_compat.z64 build/phase17/native/core/test_phase17_admission --candidate build/phase16/guest/libdragon-guest.z64` | `checks=208 failures=0` | ✓ PASS |
| v1 pass/refusal contract controls | `build/phase17/local/runner/test_real_run_v1` | `1..70`, exit 0 | ✓ PASS |
| Legacy three-key dma parse control | `test_real_run_v1` check 13 | `ok 13 - accepts a legacy dma object with only the three original keys` | ✓ PASS |
| Observer ordered-log, resetting-write, and completion-dispatch regression | `build/phase17/local/runner/test_phase17_observe` | `1..18`, exit 0 (checks 14, 15 pass) | ✓ PASS |
| Standalone strict recheck of attempt-07 workset | `t64-result-check real-run result.json child-report capture` | `ok build/phase17/attempt-07/result.json`, exit 0 | ✓ PASS |
| Raw result is canonical v1 with separate host/guest | inspect `build/phase17/attempt-07/result.json` | host `ok`, guest `timeout`, four milestones, completion null | ✓ PASS |
| Transferred digest equals sealed pin in raw evidence | inspect attempt-07 `first_failure.dma` | `transfer == expected == 8fb676da…`, `step 4`, `transfer_unavailable 0` | ✓ PASS |
| Step log records the non-resetting completion dispatch | inspect raw `step_log` | `…|3|4;529554|d|…|4|4;529554|c|…|4|4;…` | ✓ PASS (fix held) |
| PC at the bound maps to a real decompression loop | map `0x803ff918` → ROM `0x1acc`; disassemble the token-3 segment | bytes `00801025`; outer loop `0x803ff8f0…0x803ffa0c`, input pointer advances, wait helper at `0x803ffa40` | ✓ CONFIRMED (frontier is real) |
| Attempts 01–06 unchanged | `shasum -a 256` vs receipt pins | all match (see Immutability) | ✓ PASS |
| `core/` untouched since the reviewed core revision | `git diff f2a1d8c..HEAD -- core/` and `git diff a12a4c4..HEAD -- core/` | empty | ✓ PASS |
| Provenance binding | `sha256("a12a4c49…")` vs receipt | `c3bc5d33…` == `core_source_sha256`; `reviewed_revision` == `a12a4c49…` | ✓ PASS |

## Probe Execution

Not applicable — no `probe-*.sh` scripts are declared by the phase or present under `scripts/*/tests/`.

## Test Quality Audit

| Test File | Linked Req | Active | Skipped | Circular | Assertion Level | Verdict |
|-----------|-----------|--------|---------|----------|-----------------|---------|
| `core/tests/test_phase17_admission.c` | BOOT-05, RUN-08, CORE-08 | 208 checks | 0 | No | Behavioral (state unchanged after refusal) | ✓ PASS |
| `runner/tests/test_real_run_v1.c` | RUN-09 | 70 checks | 0 | No | Value/behavioral (pass/refusal/legacy parse) | ✓ PASS |
| `runner/tests/test_phase17_observe.c` | BOOT-05, RUN-09 | 18 checks | 0 | No | Behavioral (trace replay, step preservation, digest) | ✓ PASS |

**Disabled tests on requirements:** 0 → no BLOCKER.
**Circular patterns detected:** 0 → no BLOCKER.
**Insufficient assertions:** 0 → no WARNING. (Note: wrong cart/DRAM/PC are covered by the observer's issue-match and retirement-gate logic, not each by a dedicated named case; see Anti-Patterns ℹ️.)

## Requirements Coverage

| Requirement | Source Plan(s) | Description | Status | Evidence |
|-------------|----------------|-------------|--------|----------|
| BOOT-05 | 17-01, 17-02, 17-03, 17-05…17-12, 17-14…17-19 | Production runner admits only the exact canonical ROM under one additive named profile and executes its production IPL3/embedded-ELF path from a named prepared IPL3-entry state; no host-loaded ELF or PIF claim. | **BLOCKED** | Admission, prepared IPL3-entry, IPL3 execution, a byte-correct stage-2 transfer, and stage2-entry are observed, but the ELF handoff was never observed. `phase17_pass_claim: false`; no `embedded-elf-load`; no completion. |
| RUN-08 | 17-01, 17-02, 17-03, 17-05…17-12 | Wrong, malformed, oversized, or wrong-profile content is refused before guest progress and leaves machine state unchanged. | SATISFIED (not marked complete) | Admission preflight + `test_phase17_admission` 208/0; refusal leaves allocation, trace, digest, and size unchanged. |
| RUN-09 | 17-04…17-12, 17-15…17-19 | Guest-tick bound and versioned guest-result contract requiring independently expected output plus explicit terminal completion; guest progress, guest verdict, host/runner failures separate. | SATISFIED (not marked complete) | `docs/spec/real-run-protocol.md`, `t64_real_run_v1.c`, `test_real_run_v1` 70/70; raw envelope separates host `ok` from guest `timeout`; additive fields backward-compatible (legacy three-key control). |
| CORE-08 | 17-01…17-03, 17-05…17-19 | CPU/OS behavior added for the guest is justified by its first observed refusal, isolated to a new profile, and shipped profile behavior is unchanged. | SATISFIED (not marked complete) | Additive profile-gated descriptor; core changed only in `4267c1c`, `109d26e`, `f2a1d8c`, none since; prior sweep status `pass`, `differences: 0`. |

No orphaned requirements: `REQUIREMENTS.md` maps only BOOT-05, RUN-08, RUN-09, and CORE-08 to Phase 17, and every plan claims at least one of them. `REQUIREMENTS.md` still shows all four unchecked and `Pending`; no requirement is marked complete.

## Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| `runner/t64_phase17_observe.c` | 517-524 | New `else if (observer->pi_issued)` arm classifies a post-issue kind-1 PI record as a completion dispatch | ℹ️ Info (intended fix) | Correctly preserves the step at 4 and logs `'d'`; verified by Case E and the raw log. |
| `runner/tests/test_phase17_observe.c` | 178-366 | Wrong cart/DRAM/PC are rejected by the issue-match and retirement-gate logic but not each isolated by a dedicated named case | ℹ️ Info | Specificity is preserved by source-verified logic; wrong length (Case B) and digest mismatch (Case D) are directly exercised. Not a blocker. |
| `runner/t64_real_run_v1.c` | 508-562 | Parser accepts a dma object whose only fields are the new additive ones (relaxed rule) | ℹ️ Info | Implemented per plan; the round-trip fixture also sets the legacy values, so the new-only shape is source-verified only. |

No unreferenced `TBD`/`FIXME`/`XXX` debt markers were found in the phase-modified source or evidence files.

## Human Verification Required

None. The remaining gap is a deterministic guest runtime/observer behavior gap, not a human-judgment item, and the phase is infrastructure/tooling with no user-facing surface. **An independent review of the attempt-07 receipt is still outstanding and is the natural next gap-closure plan; this verification is not that review.**

## Gaps Summary

The phase goal is not achieved. The production runner, additive profile, exact-ROM admission, v1 contract, and prior-profile continuity are implemented and verified. The 17-18 observer fix is genuinely fixed: the scheduler completion-dispatch record is now a non-resetting `'d'` entry, `PI_COMPLETE` is evaluated at step 4, and the byte-correct stage-2 DMA completion passes. The fix is confined to `runner/`; `core/` is untouched since `f2a1d8c`, and the five rejections remain enforced by the issue-match, WR_LEN, retirement-gate, and digest checks.

Attempt 07 moved the frontier from an observer classification defect to a real guest-runtime condition. The guest reached `stage2-entry` at the pinned PC `0x803ffb78`, issued the loader's ELF-load DMA sequence (ending with a `0x133c6`-byte transfer completed at tick 574794), and was still executing a verified decompression loop at PC `0x803ff918` when the 600,000-tick bound was reached. The PC maps to real code loaded by the token-3 DMA, the loop advances its input pointer and copies output, the PI is no longer busy after the last DMA, and the CPU retires on nearly every tick with no exception or unsupported instruction. This is genuine forward-progressing decompression, not a stall — but completion-with-more-ticks is not proven.

The remaining condition is an owner/scope and observation question, not a core fix: the next plan should instrument the decompressor's forward progress (runner-side) or run an owner-approved diagnostic to measure the guest tick at which `embedded-elf-load`/`stage3-entry`/`elf-entry` would be reached. If completion lies beyond the sealed 600,000-tick bound, widening that bound is an owner/scope decision. BOOT-05 stays blocked and Phase 18 stays gated.

## Disclosed Limitations and Review Notes

1. **The frontier is real but completion is unproven.** The PC `0x803ff918` maps to ROM offset `0x1acc` and disassembles to a decompression loop; the input pointer advances and the PI is not busy after tick 574794. This establishes forward progress, not a stall. It does not establish that the loader completes given more ticks; that requires instrumentation or an owner-approved diagnostic, which this verification did not run.
2. **The bound was not tested.** No run with a widened bound was performed; the sealed 600,000-tick bound is untouched. The completion-tick estimate (~120k–200k decompression instructions against ~25k ticks available after the last DMA) is a static estimate, not a measured result.
3. **Backward compatibility (RUN-09).** The committed legacy three-key control (check 13) is reproducible from source and exercises the parser against the pre-extension shape; `test_real_run_v1` 70/70. The symmetric new-only dma round-trip is implemented and source-verified but not isolated by a dedicated executing control.
4. **CORE-08 isolation holds.** `git diff f2a1d8c..HEAD -- core/` is empty; the only Phase 17 core commits are `4267c1c`, `109d26e`, and `f2a1d8c`, all additive/profile-gated. The 29-profile prior sweep reports status `pass`, `differences: 0`.
5. **Immutability verified.** Attempt 01 receipt `93db5a96…`; attempt 02 `1f72d00b…`; attempt 03 receipt `84fd9f1b…`, status `001b989f…`, raw result `7b62735a…`; attempt 04 receipt `be549f3f…`, status `91e09fbb…`, raw result `c23e5a44…`; attempt 05 raw envelope `aa2f63d8…`; attempt 06 receipt `ab5d1266…`, status `c48d76ff…`, raw result `b019fe9c…` — all match their pins. Attempt 07 raw envelope `fd4d480a…` matches its receipt.
6. **Provenance is sound.** Attempt 07 records `reviewed_revision` `a12a4c49…` (the build/run-time HEAD) and `core_source_sha256` `c3bc5d33…`, which equals `sha256("a12a4c49…")` exactly as `t64_phase17_expected_init` defines it. Later docs/metadata commits necessarily advance HEAD; the binding is to the build-time revision, which is the correct semantics.
7. **No requirement marked complete.** `REQUIREMENTS.md` shows BOOT-05, RUN-08, RUN-09, and CORE-08 all unchecked and `Pending`; `ROADMAP.md` shows Phase 17 unchecked; Phase 18 has no plans and stays gated.
8. **Independent attempt-07 receipt review is outstanding.** It is the natural next gap-closure plan and is not this verification.
9. **Decision coverage:** no trackable decisions in `17-CONTEXT.md` (gate skipped, `total: 0`).

---

_Verified: 2026-12-09T17:00:25Z_
_Verifier: Claude (gsd-verifier)_
