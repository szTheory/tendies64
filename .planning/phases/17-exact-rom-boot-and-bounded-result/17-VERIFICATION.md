---
phase: 17-exact-rom-boot-and-bounded-result
verified: 2026-12-09T04:25:00Z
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
  - "core/t64_isviewer.c"
  - "core/t64_machine.c"
  - "core/t64_phase17_boot_pins.h"
  - "core/tests/test_phase17_admission.c"
  - "docs/evidence/phase17-attempt-02.json"
  - "docs/evidence/phase17-attempt-03-status.md"
  - "docs/evidence/phase17-attempt-03.json"
  - "docs/evidence/phase17-attempt.json"
  - "docs/evidence/phase17-prior-sweep.json"
  - "docs/evidence/phase17-review-attempt-02.json"
  - "docs/evidence/phase17-review-wave-1.json"
  - "docs/evidence/phase17-review-wave-3.json"
  - "docs/evidence/phase17-review-wave-5.json"
  - "docs/evidence/phase17-review-wave-7.json"
  - "docs/spec/real-run-protocol.md"
  - "fixtures/phase17/boot-policy.json"
  - "fixtures/phase17/run-binding.json"
  - "runner/t64_phase17_observe.c"
  - "runner/t64_real.c"
  - "runner/t64_real_fixture.c"
  - "runner/t64_real_run_v1.c"
  - "runner/t64_result_check.c"
  - "runner/t64_supervisor.c"
  - "runner/tests/test_real_run_v1.c"
  - "scripts/build-phase17-fixture.py"
covered_digest: "v4:sha256:d0a7ceb8249ef5b816e9a82a7ac4632eeb21ae30c00e5420e709762bf8f59182"
behavior_unverified: 0
overrides_applied: 0
gaps:
  - truth: "Guest-visible progress shows the named prepared IPL3-entry state, execution of the exact custom font-free IPL3, and handoff to the packaged ELF through the guest loader."
    status: partial
    reason: "Attempt 03 launched the guest and reached prepared-ipl3-entry (tick 0) and ipl3-first-retire (tick 1) with the pinned first instruction 0x3044d236, then stopped at a stage2-dma-mismatch at tick 528973 after 528,942 retired instructions. No stage2-entry, embedded-elf-load, stage3-entry, elf-entry, completion-break, expected transcript, or code-13 completion occurred. Raw guest verdict is fail; stop_kind unsupported."
    artifacts:
      - path: "build/phase17/attempt-03/result.json"
        issue: "Raw t64.real-run v1 envelope: host.status ok, guest.verdict fail, only two milestones, first_failure stage2-dma-mismatch at tick 528973, completion null, log_bytes 0."
      - path: "docs/evidence/phase17-attempt-03.json"
        issue: "Portable receipt honestly records guest_verdict fail and phase17_pass_claim false; it cannot supply the missing ELF handoff, transcript, or completion."
    missing:
      - "Correct the guest/IPL3 stage2 DMA path so the PI transfer length register matches and the guest reaches stage2-entry (expected cart 0x10001150, DRAM 0x803ffb78, length 0x488)."
      - "Reach and observe embedded-elf-load, stage3-entry, elf-entry, and completion-break at the pinned PCs with the decoded-ELF digest."
      - "Produce the independently expected 23-byte transcript 'tendies64 libdragon 21\\n' and the code-13 completion within the guest-tick cap."
---

# Phase 17: Exact ROM Boot and Bounded Result Verification Report

**Phase Goal:** A developer can run the exact authored standard ROM through the guest-executed font-free IPL3 and its embedded ELF under one named profile, with a decisive guest result within a deterministic bound.
**Verified:** 2026-12-09T04:25:00Z
**Status:** gaps_found
**Re-verification:** No — initial verification

## Goal Achievement

The phase goal is a conjunction: admit the exact ROM under the named additive profile, execute the guest font-free IPL3, hand off to the embedded ELF through the guest loader, and obtain a decisive bounded guest result. Attempt 03 establishes the first two links (admission, prepared IPL3 entry, and IPL3 execution) but never reaches the embedded-ELF handoff or a completion. The guest result is a bounded, decisive `fail`, not a pass. The goal is therefore not achieved.

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | The supervised production runner admits the exact ROM under one additive NTSC/cartridge/4 MiB profile, and guest-visible progress shows the prepared IPL3-entry state, execution of the exact custom font-free IPL3, and handoff to the packaged ELF through the guest loader. | ✗ FAILED (partial) | Admission and prepared entry are real: raw `result.json` identity matches ROM `bdc226f0…`, profile `ntsc-cart-4m-libdragon-fontfree-v1`, and the observer emitted `prepared-ipl3-entry` (tick 0, PC `ffffffffa4000040`) and `ipl3-first-retire` (tick 1, instruction `3044d236`). But the run stopped at `stage2-dma-mismatch` (tick 528973, PC `ffffffffa4000140`, opcode `2442ffff`); there is no `embedded-elf-load`, no ELF handoff, no transcript, and no completion. |
| 2 | Changed-content, wrong-digest, malformed, truncated, oversized and wrong-profile fixtures reaching the production admission path are refused before guest progress and leave machine state unchanged. | ✓ VERIFIED | `core/t64_machine.c` `t64_machine_admit_rom` runs the pinned Phase 17 preflight and exact `phase17_rom_matches` before any swap; `core/tests/test_phase17_admission.c` asserts refusal leaves allocation counts, trace counts, digest, and ROM size unchanged. Executed: no-candidate `103 checks / 0 failures`, candidate path `208 checks / 0 failures`. |
| 3 | The supervised run reports a pass only when independently expected output and a build-bound completion event both occur within a guest-tick cap; the versioned contract reports guest progress, guest verdict and host/runner status separately and preserves v2. | ✓ VERIFIED | `docs/spec/real-run-protocol.md` and `runner/t64_real_run_v1.c` require all eight ordered milestones, the pinned first-seven values, transcript byte/SHA match, and the code-13 completion for pass; host/guest/progress are separate fields. Executed `test_real_run_v1`: 69/69 pass, including "rejects a pass missing a required stage", "rejects an absent completion record", "rejects a pass whose capture bytes differ from its report", and v2/short-bound controls. The actual run correctly reported host `ok` with guest `fail`, not a pass. |
| 4 | Any CPU or OS change traces to the first reached refusal and an independently checked, reached operation; changed machine behavior is isolated to the new profile whose boot/device policy strings identify the actual behavior; older profile identities, behavior and ABI remain stable. | ✓ VERIFIED | The new descriptor is additive (`core/t64_machine.c` `ntsc_cart_4m_libdragon_fontfree_v1_profile`) with boot route `prepared-libdragon-fontfree-ipl3` and status `prepared-rdram-b-t1-libdragon-fontfree-v1`; preparation is gated by `is_phase17_profile`. No CPU or exception source changed in the phase interval; the only other core delta is adding the new ID to the ISViewer family. `docs/evidence/phase17-prior-sweep.json`: 29 legacy profiles, 29 unchanged descriptor digests, 29 unchanged admitted-state digests, 1 added, 0 removed, 0 differences. Wave 1/3/5/7 independent reviews pass. |

**Score:** 3/4 truths verified (0 present, behavior-unverified).

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `core/t64_machine.c` | Additive descriptor, exact preflight, prepared-entry route | ✓ VERIFIED | Descriptor present and gated; `phase17_rom_matches` and `prepare_phase17_entry` wired into admission/reset. |
| `core/t64_phase17_boot_pins.h` | Exact ROM/prefix/payload/policy pins | ✓ VERIFIED | Values match `fixtures/phase17/boot-policy.json`, `run-binding.json`, and the live ROM hash. |
| `fixtures/phase17/boot-policy.json` | Independently specified policy and prepared ranges | ✓ VERIFIED | Boot route/status, 131072-byte ROM, 5584-byte prefix, 5520-byte IPL3 payload, prepared entry, seed. |
| `core/tests/test_phase17_admission.c` | Public API and refusal evidence harness | ✓ VERIFIED | 103 and 208 checks pass; covers wrong content, malformed, truncated, oversized, wrong-profile, forged descriptor, state unchanged. |
| `fixtures/phase17/run-binding.json` | Sealed profile/build/contract/candidate identity | ✓ VERIFIED | SHA-256 `dbcc7f23…` matches pins and raw result identity. |
| `scripts/build-phase17-fixture.py` | Fixed-input generator and parity check | ✓ VERIFIED | Validates fixed records, rights, ROM bytes, profile hash before emitting a row. |
| `runner/t64_real_fixture.c` | Local row consumer guarded at compile time | ✓ VERIFIED | Row included only under `#ifdef T64_ENABLE_PHASE17_LOCAL`; normal tables closed. |
| `docs/spec/real-run-protocol.md` | Public v1 contract and pass invariants | ✓ VERIFIED | Closed schema, bounds, pass rule, host/guest separation, v2 non-interference. |
| `runner/t64_real_run_v1.c` | Bounded writer/parser and pass invariants | ✓ VERIFIED | 69/69 independent controls pass. |
| `runner/tests/test_real_run_v1.c` | Positive and negative sealed-report controls | ✓ VERIFIED | Executed; 69 tests pass. |
| `runner/t64_supervisor.c` | Production opt-in bounded supervisor | ✓ VERIFIED | Exactly one invocation, one mode selector, no `--capture-out`; child exit 0, envelope finalized. |
| `runner/t64_real.c` | Verified descriptor child runner | ✓ VERIFIED | Child created and exited 0 per raw result and process observation. |
| `runner/t64_phase17_observe.c` | Guest trace observer and milestone emission | ✓ VERIFIED | Emits milestones from trace records, hashes RDRAM, detects ELF magic; produced the two observed milestones and the real stage2 mismatch. |
| `runner/t64_result_check.c` | Strict v1 checker | ✓ VERIFIED | Supervisor-internal checker accepted the envelope; standalone envelope-only recheck is limited (see Disclosed Limitations). |
| `docs/evidence/phase17-attempt-03.json` | Portable receipt for attempt 03 | ✓ VERIFIED | Present, substantive, honest non-passing classification; hashes match live artifacts. |
| `docs/evidence/phase17-attempt-03-status.md` | Human-readable result and next action | ✓ VERIFIED | Accurately states host `ok`, guest `fail`, no transcript/ELF/completion. |
| `docs/evidence/phase17-review-wave-1.json` | Independent Wave 1 gate | ✓ VERIFIED | Verdict pass, no open blockers. |
| `docs/evidence/phase17-review-wave-3.json` | Independent binding/contract gate | ✓ VERIFIED | Verdict pass, CR-01 resolved, no open blockers. |
| `docs/evidence/phase17-review-wave-5.json` | Independent pre-use gate | ✓ VERIFIED | Verdict pass, no open blockers. |
| `docs/evidence/phase17-review-wave-7.json` | Independent attempt and continuity review | ✓ VERIFIED | Verdict pass, `phase_status: blocked`, no open blockers. |
| `docs/evidence/phase17-review-attempt-02.json` | Independent attempt-02 review | ✓ VERIFIED | Verdict pass; `guest_qualification: blocked; guest execution and boot remain unobserved`; `phase18_released: false`. |
| `docs/evidence/phase17-prior-sweep.json` | Portable 29-profile continuity | ✓ VERIFIED | 29/29 descriptor and admitted-state digests unchanged, 1 added, 0 differences. |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| `docs/evidence/phase17-attempt-03.json` | `docs/evidence/phase17-review-attempt-02.json` | Reuses reviewed source/ROM/profile/executable/rights identities | WIRED | Cited hashes match the reviewed receipts and live binaries. |
| `docs/evidence/phase17-attempt-03.json` | `docs/spec/real-run-protocol.md` | Applies strict v1 contract, separates host/guest | WIRED | Raw envelope is canonical `t64.real-run` v1 with separate `host`, `guest.verdict`, and `progress`. |
| `core/t64_machine.c` | `core/t64_phase17_boot_pins.h` | Fixed checked ROM hash, prefix, payload, policy | WIRED | Compile-time pins used in descriptor and admission. |
| `core/tests/test_phase17_admission.c` | `core/t64_machine.c` | Production lookup/create/admit/reset | WIRED | Test exercises the production API and passes. |
| `scripts/build-phase17-fixture.py` | `fixtures/phase17/run-binding.json` | Fixed source paths and binding seal | WIRED | Generator validates the binding and profile hash. |
| `runner/t64_real_fixture.c` | `scripts/build-phase17-fixture.py` | Compile-time inclusion of generated row | WIRED | `#include <t64_phase17_fixture.inc>` under the local guard. |
| `runner/t64_supervisor.c` | `runner/t64_real.c` | Paired binaries and verified inherited descriptors | WIRED | Child forked, exit 0 observed. |
| `runner/t64_real.c` | `runner/t64_phase17_observe.c` | Prepared machine trace and guest observations | WIRED | Observer produced the observed milestones and first failure. |
| `runner/t64_result_check.c` | `runner/t64_real_run_v1.c` | Closed v1 validation beside v2 | WIRED | Checker binary built against the v1 library. |
| `runner/t64_real_run_v1.c` | `docs/spec/real-run-protocol.md` | Closed schema, fields, pass rules | WIRED | Tests mirror the documented pass invariants. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| `runner/t64_phase17_observe.c` | `child.stages[]`, `child.guest.first_failure` | Machine trace records (CPU entry/retirement, bus, PI) | Yes — raw result carries tick 0/1 milestones and tick 528973 mismatch | ✓ FLOWING (partial chain) |
| `runner/t64_supervisor.c` | `report.guest.verdict`, `report.host.status` | Validated child report + capture | Yes — host `ok`, guest `fail`, report_valid true | ✓ FLOWING |
| `docs/evidence/phase17-attempt-03.json` | receipt fields | Local intent/result/meta/process files | Yes — cited hashes match live files | ✓ FLOWING |
| ELF handoff data (`embedded-elf-load`, transcript) | — | Would require stage2-entry and beyond | No — guest never reached it | ✗ DISCONNECTED (expected gap) |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Profile digest matches binding | `test_phase17_admission --profile-sha256` | `ee17212605ba22f9237c6499d2a13cbbc701f272ffd4b55ca5bf632fa5d943e1` | ✓ PASS |
| Admission refusal/state-unchanged | `test_phase17_admission` | `checks=103 failures=0` | ✓ PASS |
| Exact-ROM prepared candidate path | `T64_TEST_IPL3_PATH=… test_phase17_admission --candidate …` | `checks=208 failures=0` | ✓ PASS |
| v1 pass/refusal contract controls | `test_real_run_v1` | `69/69` pass | ✓ PASS |
| Raw result is canonical v1 with separate host/guest | inspect `build/phase17/attempt-03/result.json` | host `ok`, guest `fail`, two milestones, completion null | ✓ PASS |
| Standalone strict recheck of saved envelope | `t64-result-check real-run build/phase17/attempt-03/result.json` | `R-V1-INVALID … report, child, identity, or capture mismatch` | ✗ LIMITATION (companion files removed; see below) |
| Attempt 01/02 unchanged | `shasum -a 256` vs receipt pins | `93db5a96…`, `1f72d00b…` match | ✓ PASS |

### Probe Execution

Not applicable — no `probe-*.sh` scripts are declared by the phase or present under `scripts/*/tests/`.

### Requirements Coverage

| Requirement | Source Plan(s) | Description | Status | Evidence |
|-------------|----------------|-------------|--------|----------|
| BOOT-05 | 17-01, 17-02, 17-03, 17-05, 17-06, 17-07, 17-08, 17-09, 17-10, 17-11, 17-12 | Production runner admits only the exact canonical ROM under one additive named profile and executes its production IPL3/embedded-ELF path from a named prepared IPL3-entry state; no host-loaded ELF or PIF claim. | BLOCKED (partial) | Admission, prepared IPL3-entry, and IPL3 execution observed; embedded-ELF handoff never observed. `docs/evidence/phase17-attempt-03.json` `phase17_pass_claim: false`; no `embedded-elf-load` milestone. |
| RUN-08 | 17-01, 17-02, 17-03, 17-05, 17-06, 17-07, 17-08, 17-09, 17-10, 17-11, 17-12 | Wrong, malformed, oversized, or wrong-profile content is refused before guest progress and leaves machine state unchanged. | SATISFIED | `core/t64_machine.c` admission preflight + `test_phase17_admission` 208/0 checks; refusal leaves allocation, trace, digest, and size unchanged. |
| RUN-09 | 17-04, 17-05, 17-06, 17-07, 17-08, 17-09, 17-10, 17-11, 17-12 | Guest-tick bound and versioned guest-result contract requiring independently expected output plus explicit terminal completion; guest progress, guest verdict, host/runner failures separate. | SATISFIED | `docs/spec/real-run-protocol.md`, `runner/t64_real_run_v1.c`, `test_real_run_v1` 69/69; raw envelope separates host `ok` from guest `fail`; v2 controls pass. |
| CORE-08 | 17-01, 17-02, 17-03, 17-05, 17-06, 17-07, 17-08, 17-09, 17-10, 17-11, 17-12 | CPU/OS behavior added for the guest is justified by its first observed refusal, isolated to a new profile, and shipped profile behavior is unchanged. | SATISFIED | Additive descriptor and profile-gated preparation; no CPU/exception source change; ISViewer delta limited to the new ID; prior sweep 29/29 digests unchanged, 0 differences; wave reviews pass. |

No orphaned requirements: `REQUIREMENTS.md` maps only BOOT-05, RUN-08, RUN-09, and CORE-08 to Phase 17, and every plan claims at least one of them.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| `runner/t64_phase17_observe.c` | 23 | Hardcoded expected transcript literal | ℹ️ Info | Intentional sealed expectation; the protocol requires the caller-pinned transcript. Not a stub. |
| `docs/evidence/phase17-attempt-03.json` | — | `report_valid: true` not independently recheckable from the portable receipt | ⚠️ Warning | Workset cleanup removed the companion child report/capture, so the saved envelope alone returns `R-V1-INVALID`. Does not create a false pass (verdict is `fail`). |

No `TBD`/`FIXME`/`XXX` debt markers were found in phase-modified files.

### Disclosed Limitations and Review Notes

1. **Workset cleanup removed the companion child report and capture.** The supervisor's default cleanup removed its private child report and capture, so a standalone `t64-result-check real-run` on the saved envelope returns `R-V1-INVALID` (reproduced locally: exit 1). The classification rests on the envelope's self-reported `report_valid: true` plus the supervisor-internal checker that accepted it before finalizing. This weakens independent re-validation of the envelope but does not invalidate the fact that the guest launched and failed: the raw result, run metadata (`wait_status: 0`, `wall_ms: 110`), process observation, intent, input, and all cited hashes are present and consistent. Because the verdict is `fail`, no pass is being over-claimed. A future run that needs standalone checker evidence should set `T64_REAL_KEEP_WORKSET=1`.
2. **Attempts 01 and 02 are unchanged.** Current hashes `93db5a96…` (attempt 01, prelaunch `invalid-report`) and `1f72d00b…` (attempt 02, prelaunch `refused`) match the attempt-03 receipt's `prior_attempts_immutable` block and their last-touching commits precede Plan 12.
3. **This verification is not the independent guest-outcome review.** Plan 12 explicitly defers independent review of the attempt-03 receipt to a following plan. This report verifies goal achievement from the committed code and local raw evidence; it does not substitute for that review and does not mark any requirement complete on the receipt alone. BOOT-05 remains blocked regardless.

### Human Verification Required

None beyond the separate independent attempt-03 receipt review already scheduled as a following plan. All automated controls executed here pass; the phase gap is a deterministic guest-behavior gap, not a human-judgment item.

### Gaps Summary

The phase goal is not achieved. The production runner, additive profile, exact-ROM admission, v1 contract, and prior-profile continuity are all implemented and verified. Attempt 03 is the first real guest launch: it reached the prepared IPL3 entry and executed the exact custom font-free IPL3's first instruction, then hit a stage2 DMA mismatch at tick 528973 after 528,942 retired instructions. It produced no transcript, no embedded-ELF handoff, and no code-13 completion; the guest verdict is `fail`. Success criterion 1 is therefore failed on its ELF-handoff clause, and BOOT-05 is blocked. The next work must correct the stage2 DMA path so the guest reaches `stage2-entry`, loads the embedded ELF, runs `elf-entry`, emits `tendies64 libdragon 21\n`, and completes with the code-13 BREAK within the 600,000-tick cap.

---

_Verified: 2026-12-09T04:25:00Z_
_Verifier: Claude (gsd-verifier)_
