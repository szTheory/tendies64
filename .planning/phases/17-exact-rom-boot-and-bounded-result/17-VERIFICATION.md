---
phase: 17-exact-rom-boot-and-bounded-result
verified: 2026-12-09T06:23:25Z
status: gaps_found
score: 3/4 must-haves verified
covered_files:
  - ".planning/REQUIREMENTS.md"
  - ".planning/ROADMAP.md"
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
  - "core/t64_machine.c"
  - "core/t64_phase17_boot_pins.h"
  - "core/tests/test_phase17_admission.c"
  - "docs/evidence/phase17-attempt-03-status.md"
  - "docs/evidence/phase17-attempt-03.json"
  - "docs/evidence/phase17-attempt-04-status.md"
  - "docs/evidence/phase17-attempt-04.json"
  - "docs/evidence/phase17-prior-sweep.json"
  - "docs/evidence/phase17-review-attempt-03.json"
  - "docs/spec/real-run-protocol.md"
  - "fixtures/phase17/boot-policy.json"
  - "fixtures/phase17/run-binding.json"
  - "runner/t64_phase17_observe.c"
  - "runner/t64_real_run_v1.c"
  - "runner/tests/test_phase17_observe.c"
  - "runner/tests/test_real_run_v1.c"
covered_digest: "v4:sha256:760bd4ab768275fb359e6f20f7960fdf12aa7fb8122f1623aed259a4f93328ea"
behavior_unverified: 0
overrides_applied: 0
re_verification:
  previous_status: gaps_found
  previous_score: 3/4
  gaps_closed: []
  gaps_remaining:
    - "Success criterion 1: guest-visible handoff to the packaged ELF through the guest loader (and the expected transcript plus code-13 completion)."
  regressions: []
gaps:
  - truth: "Success criterion 1: the supervised production runner admits the exact ROM under one additive NTSC/cartridge/4 MiB profile, and guest-visible progress shows the named prepared IPL3-entry state, execution of the exact custom font-free IPL3, and handoff to the packaged ELF through the guest loader."
    status: failed
    reason: "Attempt 04, run with the corrected observer and a preserved workset, launched the guest and reached prepared-ipl3-entry (tick 0) and ipl3-first-retire (tick 1), then accepted the stage-2 DMA issue (cart 0x10001150, KSEG0 DRAM 0x803ffb78 masked to physical 0x003ffb78, length register 0x487). It stopped at stage2-dma-mismatch at tick 529554 (PC 0xffffffffa400015c, opcode 0xbc490010) at the PI completion validation. No stage2-entry, embedded-elf-load, stage3-entry, elf-entry, transcript, or code-13 completion was observed; guest verdict is fail and stop_kind is unsupported. The ELF handoff clause of the criterion is therefore unmet."
    artifacts:
      - path: "build/phase17/attempt-04/result.json"
        issue: "Raw t64.real-run v1 envelope: host.status ok, report_valid true, child exit 0; guest.verdict fail; only prepared-ipl3-entry and ipl3-first-retire milestones; first_failure stage2-dma-mismatch at tick 529554 with dma length_register 1159 (0x487); completion null; capture 0 bytes."
      - path: "docs/evidence/phase17-attempt-04.json"
        issue: "Portable receipt honestly records phase17_pass_claim false and guest_boot_or_completion_claim false; it cannot supply the missing ELF handoff, transcript, or completion."
      - path: "docs/evidence/phase17-attempt-04-status.md"
        issue: "Accurately states host ok / guest fail, no transcript, no ELF handoff, no code-13 completion, and names the PI completion validation as the next target."
    missing:
      - "Resolve the PI completion validation so the guest reaches stage2-entry: the local v1 protocol records only the earliest mismatch, so a further instrumented run must isolate whether the PI step-state check or the transferred-RDRAM digest check differed at PI_COMPLETE."
      - "Reach and observe embedded-elf-load, stage3-entry, and elf-entry at the pinned PCs with the decoded-ELF digest 786caf5e…."
      - "Produce the independently expected 23-byte transcript 'tendies64 libdragon 21\\n' (SHA-256 96d7cb05…) and the code-13 completion at 0x8000e9a8 within the 600,000-tick cap."
---

# Phase 17: Exact ROM Boot and Bounded Result Verification Report

**Phase Goal:** A developer can run the exact authored standard ROM through the guest-executed font-free IPL3 and its embedded ELF under one named profile, with a decisive guest result within a deterministic bound.
**Verified:** 2026-12-09T06:23:25Z
**Status:** gaps_found
**Re-verification:** Yes — after the 17-13/17-14/17-15 gap-closure round (attempt 04).

## Goal Achievement

The phase goal is a conjunction: admit the exact ROM under the named additive profile, execute the guest font-free IPL3, hand off to the embedded ELF through the guest loader, and obtain a decisive bounded guest result. Attempt 04 establishes admission, prepared IPL3 entry, IPL3 execution, and a correctly recognized stage-2 DMA issue. It still never reaches the embedded-ELF handoff, the expected transcript, or a completion; the guest verdict is a bounded, decisive `fail`. The goal is therefore not achieved.

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | The supervised production runner admits the exact ROM under one additive NTSC/cartridge/4 MiB profile, and guest-visible progress shows the named prepared IPL3-entry state, execution of the exact custom font-free IPL3, and handoff to the packaged ELF through the guest loader. | ✗ FAILED (partial) | Admission and prepared entry are real: raw `build/phase17/attempt-04/result.json` identity matches ROM `bdc226f0…`, profile `ntsc-cart-4m-libdragon-fontfree-v1`, and the observer emitted `prepared-ipl3-entry` (tick 0, PC `ffffffffa4000040`) and `ipl3-first-retire` (tick 1, instruction `3044d236`). The stage-2 DMA issue is now accepted with cart `0x10001150`, KSEG0 DRAM `0x803ffb78` (masked to `0x003ffb78`), and length register `0x487`. But the run stopped at `stage2-dma-mismatch` at tick 529554 (PC `ffffffffa400015c`, opcode `0xbc490010`); there is no `stage2-entry`, `embedded-elf-load`, `elf-entry`, transcript, or completion. |
| 2 | Changed-content or wrong-digest, malformed, truncated, oversized and wrong-profile fixtures reaching the production admission path are refused before guest progress and leave machine state unchanged. | ✓ VERIFIED | `core/t64_machine.c` `t64_machine_admit_rom` runs the pinned Phase 17 preflight and exact `phase17_rom_matches` before any swap; `core/tests/test_phase17_admission.c` asserts refusal leaves allocation counts, trace counts, digest, and ROM size unchanged. Executed here: candidate path `checks=208 failures=0`, exit 0. |
| 3 | The supervised run reports a pass only when independently expected output and a build-bound completion event both occur within a guest-tick cap. The versioned contract reports guest progress, guest verdict and host/runner status separately and preserves existing result meanings, including v2. | ✓ VERIFIED | `docs/spec/real-run-protocol.md` and `runner/t64_real_run_v1.c` require all eight ordered milestones, the pinned first-seven values, transcript byte/SHA match, and the code-13 completion for pass; host/guest/progress are separate fields. Executed here: `test_real_run_v1` 69/69 (local) and 60/60 (native), including controls that reject a pass missing a required stage, an absent completion, a transcript mismatch, and a short nonqualifying bound. The actual attempt 04 correctly reported host `ok` with guest `fail`, not a pass. |
| 4 | Any CPU or OS change traces to the first reached refusal and an independently checked, reached operation; changed machine behavior is isolated to the new profile whose boot/device policy strings identify the actual behavior; older profile identities, behavior and ABI remain stable. | ✓ VERIFIED | The new descriptor `core/t64_machine.c:1386` is additive, with boot route `prepared-libdragon-fontfree-ipl3` and status `prepared-rdram-b-t1-libdragon-fontfree-v1`; preparation is gated by `is_phase17_profile`. Core changes exist only in three Phase 17 commits (`4267c1c`, `109d26e`, `f2a1d8c`); `git diff f2a1d8c..HEAD -- core/` is empty, including no 17-14 change. `docs/evidence/phase17-prior-sweep.json`: 29 legacy profiles, 29 unchanged descriptor digests, 29 unchanged admitted-state digests, 0 differences, 2763 shared observations, 0 head-only, 1 added, 0 removed. |

**Score:** 3/4 truths verified (0 present, behavior-unverified).

### Deferred Items

None. The remaining gap is the Phase 17 guest boot itself; no later milestone phase addresses it (Phase 18 is qualification and claim boundaries, not guest execution).

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `core/t64_machine.c` | Additive descriptor, exact preflight, prepared-entry route | ✓ VERIFIED | Descriptor present and gated; `phase17_rom_matches` and `prepare_phase17_entry` wired into admission/reset. Unchanged since `f2a1d8c`. |
| `core/t64_phase17_boot_pins.h` | Exact ROM/prefix/payload/policy pins | ✓ VERIFIED | Values match `fixtures/phase17/boot-policy.json`, `run-binding.json`, and the live ROM hash. |
| `fixtures/phase17/boot-policy.json` | Independently specified policy and prepared ranges | ✓ VERIFIED | Boot route/status, 131072-byte ROM, prepared entry PC `0xffffffffa4000040`, remaining cartridge range. |
| `core/tests/test_phase17_admission.c` | Public API and refusal evidence harness | ✓ VERIFIED | Executed: 208 checks / 0 failures on the candidate path. |
| `fixtures/phase17/run-binding.json` | Sealed profile/build/contract/candidate identity | ✓ VERIFIED | SHA-256 `dbcc7f23…` matches pins and raw result identity; stage2 data offset 4432, 1160 bytes, digest `8fb676da…`. |
| `scripts/build-phase17-fixture.py` | Fixed-input generator and parity check | ✓ VERIFIED | Validates fixed records, rights, ROM bytes, profile hash before emitting a row. |
| `runner/t64_real_fixture.c` | Local row consumer guarded at compile time | ✓ VERIFIED | Row included only under `#ifdef T64_ENABLE_PHASE17_LOCAL`; normal tables closed. |
| `docs/spec/real-run-protocol.md` | Public v1 contract and pass invariants | ✓ VERIFIED | Closed schema, bounds, pass rule, host/guest separation, v2 non-interference. |
| `runner/t64_real_run_v1.c` | Bounded writer/parser and pass invariants | ✓ VERIFIED | 69/69 independent controls pass. |
| `runner/tests/test_real_run_v1.c` | Positive and negative sealed-report controls | ✓ VERIFIED | Executed; 69 tests pass. |
| `runner/t64_supervisor.c` | Production opt-in bounded supervisor | ✓ VERIFIED | Exactly one candidate invocation, one mode selector, no `--capture-out`; `T64_REAL_KEEP_WORKSET=1` retains the workset (`runner/t64_supervisor.c:1263-1278`). Child exit 0, envelope finalized. |
| `runner/t64_real.c` | Verified descriptor child runner | ✓ VERIFIED | Child created and exited 0 per raw result and process observation. |
| `runner/t64_phase17_observe.c` | Guest trace observer and milestone emission | ✓ VERIFIED | Corrected stage-2 DMA detection: masks the KSEG0 DRAM write with `0x00ffffff` and matches the real DRAM→CART→PI_ISSUE→LENGTH order. Produced the two observed milestones, accepted the DMA issue, and recorded the real completion validation mismatch. |
| `runner/tests/test_phase17_observe.c` | Synthetic regression for the real trace order | ✓ VERIFIED | Executed: 12/12 pass, including the real-order acceptance (check 6) and the retained length register on mismatch (check 9). |
| `runner/t64_result_check.c` | Strict v1 checker | ✓ VERIFIED | Standalone `t64-result-check real-run result.json child-report capture` returned `ok` and exit 0 on the preserved attempt-04 workset. |
| `docs/evidence/phase17-review-attempt-03.json` | Independent attempt-03 review and gating `next_step` | ✓ VERIFIED | Re-derives OBS-01/OBS-02 from source and raw evidence; records `next_step: observer-correction`, review verdict pass, attempt verdict fail, Phase 18 not released. |
| `docs/evidence/phase17-attempt-04.json` | Portable receipt for attempt 04 | ✓ VERIFIED | Present, substantive, honest non-passing classification; hashes match live artifacts; discloses the prelaunch refusal. |
| `docs/evidence/phase17-attempt-04-status.md` | Human-readable result and next action | ✓ VERIFIED | Accurately states host `ok`, guest `fail`, no transcript/ELF/completion. |
| `docs/evidence/phase17-prior-sweep.json` | Portable 29-profile continuity | ✓ VERIFIED | 29/29 descriptor and admitted-state digests unchanged, 1 added, 0 differences. |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| `docs/evidence/phase17-review-attempt-03.json` | `docs/evidence/phase17-attempt-03.json` | Re-derived facts and immutable prior-attempt pins | WIRED | Attempt-03 receipt hash `84fd9f1b…` and raw result `7b62735a…` match on disk. |
| `docs/evidence/phase17-review-attempt-03.json` | `runner/t64_phase17_observe.c` | OBS-01/OBS-02 against PI/bus trace ordering and DRAM masking | WIRED | Review pins the pre-fix observer `f53138bf…`; the fix is present in the current `d8a8fe35…` source. |
| `docs/evidence/phase17-attempt-04.json` | `docs/evidence/phase17-review-attempt-03.json` | Applies the gating `observer-correction` decision | WIRED | `next_step` is `observer-correction`; Plan 14 re-asserted it before code. |
| `docs/evidence/phase17-attempt-04.json` | `docs/spec/real-run-protocol.md` | Strict v1 contract, host/guest separation, preserved standalone recheck | WIRED | Raw envelope is canonical `t64.real-run` v1; standalone checker accepted the workset. |
| `core/t64_machine.c` | `core/t64_phase17_boot_pins.h` | Fixed checked ROM hash, prefix, payload, policy | WIRED | Compile-time pins used in descriptor and admission. |
| `core/tests/test_phase17_admission.c` | `core/t64_machine.c` | Production lookup/create/admit/reset | WIRED | Test exercises the production API and passes (208/0). |
| `scripts/build-phase17-fixture.py` | `fixtures/phase17/run-binding.json` | Fixed source paths and binding seal | WIRED | Generator validates the binding and profile hash. |
| `runner/t64_supervisor.c` | `runner/t64_real.c` | Paired binaries and verified inherited descriptors | WIRED | Child forked, exit 0 observed. |
| `runner/t64_real.c` | `runner/t64_phase17_observe.c` | Prepared machine trace and guest observations | WIRED | Observer produced the observed milestones and the real PI completion failure. |
| `runner/t64_result_check.c` | `runner/t64_real_run_v1.c` | Closed v1 validation beside v2 | WIRED | Checker binary built against the v1 library; accepted the preserved workset. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| `runner/t64_phase17_observe.c` | `child.stages[]`, `child.guest.first_failure` | Machine trace records (CPU entry/retirement, bus, PI) | Yes — raw result carries tick 0/1 milestones, the accepted DMA registers, and the tick 529554 mismatch | ✓ FLOWING (partial chain) |
| `runner/t64_supervisor.c` | `report.guest.verdict`, `report.host.status` | Validated child report + capture | Yes — host `ok`, guest `fail`, report_valid true | ✓ FLOWING |
| `docs/evidence/phase17-attempt-04.json` | receipt fields | Local intent/result/meta/process/checker files | Yes — cited hashes match live files; standalone checker exit 0 | ✓ FLOWING |
| ELF handoff data (`embedded-elf-load`, transcript) | — | Would require stage2-entry and beyond | No — guest never reached it | ✗ DISCONNECTED (expected gap) |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Admission refusal/state-unchanged | `T64_TEST_IPL3_PATH=build/fixtures/ipl3_compat.z64 test_phase17_admission --candidate build/phase16/guest/libdragon-guest.z64` | `checks=208 failures=0`, exit 0 | ✓ PASS |
| v1 pass/refusal contract controls (local) | `build/phase17/local/runner/test_real_run_v1` | `1..69`, exit 0 | ✓ PASS |
| v1 pass/refusal contract controls (native) | `build/phase17/native/runner/test_real_run_v1` | `1..60`, exit 0 | ✓ PASS |
| Corrected observer real-order regression | `build/phase17/local/runner/test_phase17_observe` | `1..12`, exit 0 | ✓ PASS |
| Raw result is canonical v1 with separate host/guest | inspect `build/phase17/attempt-04/result.json` | host `ok`, guest `fail`, two milestones, completion null | ✓ PASS |
| Standalone strict recheck of preserved workset | `build/phase17/local/runner/t64-result-check real-run build/phase17/attempt-04/result.json build/phase17/attempt-04/t64phase17.kgpqmJ/child-report build/phase17/attempt-04/t64phase17.kgpqmJ/capture` | `ok build/phase17/attempt-04/result.json`, exit 0 | ✓ PASS |
| Cartridge stage-2 source span hashes to the sealed digest | SHA-256 of ROM bytes 4432..5592 | `8fb676da…` matches the pin | ✓ PASS |
| Attempts 01/02/03 unchanged | `shasum -a 256` vs receipt pins | `93db5a96…`, `1f72d00b…`, `84fd9f1b…`, `001b989f…`, `7b62735a…`, `2d879d13…`, `39855b35…` all match | ✓ PASS |

### Probe Execution

Not applicable — no `probe-*.sh` scripts are declared by the phase or present under `scripts/*/tests/`.

### Requirements Coverage

| Requirement | Source Plan(s) | Description | Status | Evidence |
|-------------|----------------|-------------|--------|----------|
| BOOT-05 | 17-01, 17-02, 17-03, 17-05, 17-06, 17-07, 17-08, 17-09, 17-10, 17-11, 17-12, 17-14, 17-15 | Production runner admits only the exact canonical ROM under one additive named profile and executes its production IPL3/embedded-ELF path from a named prepared IPL3-entry state; no host-loaded ELF or PIF claim. | BLOCKED (partial) | Admission, prepared IPL3-entry, IPL3 execution, and the accepted stage-2 DMA issue are observed; the embedded-ELF handoff was never observed. `docs/evidence/phase17-attempt-04.json` `phase17_pass_claim: false`; no `embedded-elf-load` milestone; no completion. |
| RUN-08 | 17-01, 17-02, 17-03, 17-05, 17-06, 17-07, 17-08, 17-09, 17-10, 17-11, 17-12 | Wrong, malformed, oversized, or wrong-profile content is refused before guest progress and leaves machine state unchanged. | SATISFIED | `core/t64_machine.c` admission preflight + `test_phase17_admission` 208/0 checks; refusal leaves allocation, trace, digest, and size unchanged. |
| RUN-09 | 17-04, 17-05, 17-06, 17-07, 17-08, 17-09, 17-10, 17-11, 17-12, 17-15 | Guest-tick bound and versioned guest-result contract requiring independently expected output plus explicit terminal completion; guest progress, guest verdict, host/runner failures separate. | SATISFIED | `docs/spec/real-run-protocol.md`, `runner/t64_real_run_v1.c`, `test_real_run_v1` 69/69 and 60/60; raw envelope separates host `ok` from guest `fail`; attempt 04 preserved a standalone-valid non-passing envelope. |
| CORE-08 | 17-01, 17-02, 17-03, 17-05, 17-06, 17-07, 17-08, 17-09, 17-10, 17-11, 17-12, 17-13, 17-14 | CPU/OS behavior added for the guest is justified by its first observed refusal, isolated to a new profile, and shipped profile behavior is unchanged. | SATISFIED | Additive descriptor and profile-gated preparation; core changed only in three Phase 17 commits and not since; `core_build_sha256` is identical between attempts 03 and 04 (`edf9c522…`); prior sweep 29/29 digests unchanged, 0 differences; 17-14 touched only `runner/` files. |

No orphaned requirements: `REQUIREMENTS.md` maps only BOOT-05, RUN-08, RUN-09, and CORE-08 to Phase 17, and every plan claims at least one of them.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| `runner/t64_phase17_observe.c` | 26 | Hardcoded expected transcript literal | ℹ️ Info | Intentional sealed expectation; the protocol requires the caller-pinned transcript. Not a stub. |
| `docs/evidence/phase17-attempt-04.json` | — | `core_source_sha256` binds a stale configure-time revision | ℹ️ Info | The raw envelope's `core_source_sha256` equals SHA-256 of the string `d4bc83c773a4fd4ebbbc83d3d66bcccbe4c96a9e` (the RED test commit), while the receipt records `reviewed_revision` `b4d28d9c…` and the GREEN observer hash `d8a8fe35…`. The binary itself is the GREEN build (12/12 observer test; the raw envelope captures length register `0x487`, which the pre-fix observer could not). The stale constant is a build-metadata artifact, not a behavior or false-pass risk; the independent attempt-04 review should confirm it. |
| `docs/evidence/phase17-attempt-04.json` | — | `report_valid: true` now independently recheckable | ℹ️ Info | The attempt-03 limitation is resolved: `T64_REAL_KEEP_WORKSET=1` preserved the child report and capture, and the standalone `t64-result-check real-run` returns `ok` (exit 0), not `R-V1-INVALID`. |

No unreferenced `TBD`/`FIXME`/`XXX` debt markers were found in the phase-modified source or evidence files.

### Human Verification Required

None. All automated controls executed here pass. The remaining gap is a deterministic guest-behavior gap, not a human-judgment item.

### Gaps Summary

The phase goal is not achieved. The production runner, additive profile, exact-ROM admission, v1 contract, and prior-profile continuity are implemented and verified. The 17-13 review correctly diagnosed the attempt-03 stage-2 failure as two observer-harness defects; 17-14 fixed them with a RED-first synthetic regression (12/12 GREEN); and attempt 04, run once with the exact reviewed argv and `T64_REAL_KEEP_WORKSET=1`, is a genuine improvement: it now recognizes the masked DRAM write, the CART write, the PI_ISSUE, and the length register (`0x487`, previously null). The failure moved from the PI_ISSUE observation (tick 528973) to the PI completion validation (tick 529554), which is the next real, un-resolved condition — not an artifact of the fix. But the guest still does not reach stage2-entry, the embedded-ELF handoff, the expected transcript, or the code-13 completion; the guest verdict is `fail`. Success criterion 1 remains failed on its ELF-handoff clause, BOOT-05 remains blocked, and Phase 18 stays gated.

### Disclosed Limitations and Review Notes

1. **The gap closure is a real improvement, but it did not achieve the phase goal.** The observer correction removed a harness false-negative and exposed the next genuine refusal. It did not move the failure point artificially: the corrected observer accepts the issue and then fails at the later completion validation, which the raw envelope independently confirms (failure tick = PI_ISSUE tick 528973 + the 581-tick PI duration for a `0x488`-byte transfer). The phase goal still requires the ELF handoff and completion.
2. **The remaining sub-condition is not isolated.** The local v1 protocol records only the earliest mismatch, so attempt 04's receipt cannot say whether the PI step-state check or the transferred-RDRAM digest check differed at PI_COMPLETE. The cartridge source span hashes to the sealed digest `8fb676da…`, and the PI device-model copy is deterministic; the observer's step machine should reach the fully matched state because the length register `0x487` was captured after PI_ISSUE. A further instrumented gap-closure plan must isolate this, and an independent review of the attempt-04 receipt is still outstanding — this verification is not that review.
3. **CORE-08 isolation holds.** `17-14` changed only `runner/t64_phase17_observe.c` and `runner/tests/test_phase17_observe.c`; `git diff` since the review base is empty for `core/`, and no core commit follows `f2a1d8c`. The core build identity `edf9c522…` is identical between attempts 03 and 04, and the 29-profile prior sweep reports zero differences. The `core_source_sha256` value differs only because it hashes the configure-time git revision string; the compiled core behavior is unchanged.
4. **Immutability verified.** Attempts 01, 02, and 03 (receipts, status, raw result, run metadata, and intent) all match their pinned SHA-256 values.
5. **The prelaunch refusal is accurately disclosed and does not compromise the one-invocation claim.** The first supervisor call used a mistyped profile token `ntsc-car-4m-…`; the supervisor refused before child launch (exit 2, host `refused`, guest `not-observed`, `child_created: false`) and the refusal is preserved at `build/phase17/attempt-04/prelaunch-refusal.result.json` (SHA-256 `2557dfa2…`, matching the receipt). The single candidate launch is the corrected invocation (`candidate_invocations: 1`); the refusal never created a child, so it is not a candidate run.
6. **Requirements are not marked complete.** BOOT-05 remains blocked; RUN-08, RUN-09, and CORE-08 keep their prior satisfied status; Phase 18 stays gated.

---

_Verified: 2026-12-09T06:23:25Z_
_Verifier: Claude (gsd-verifier)_
