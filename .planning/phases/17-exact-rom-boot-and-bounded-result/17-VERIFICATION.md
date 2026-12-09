---
phase: 17-exact-rom-boot-and-bounded-result
verified: 2026-12-09T07:57:56Z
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
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-16-PLAN.md"
  - ".planning/phases/17-exact-rom-boot-and-bounded-result/17-16-SUMMARY.md"
  - "core/t64_machine.c"
  - "core/t64_phase17_boot_pins.h"
  - "core/tests/test_phase17_admission.c"
  - "docs/evidence/phase17-attempt-03-status.md"
  - "docs/evidence/phase17-attempt-03.json"
  - "docs/evidence/phase17-attempt-04-status.md"
  - "docs/evidence/phase17-attempt-04.json"
  - "docs/evidence/phase17-attempt-05-status.md"
  - "docs/evidence/phase17-attempt-05.json"
  - "docs/evidence/phase17-prior-sweep.json"
  - "docs/evidence/phase17-review-attempt-03.json"
  - "docs/spec/real-run-protocol.md"
  - "fixtures/phase17/boot-policy.json"
  - "fixtures/phase17/run-binding.json"
  - "runner/t64_phase17_observe.c"
  - "runner/t64_phase17_observe.h"
  - "runner/t64_real_run_v1.c"
  - "runner/t64_real_run_v1.h"
  - "runner/tests/test_phase17_observe.c"
  - "runner/tests/test_real_run_v1.c"
covered_digest: "v4:sha256:8c7191ce1e78db5e157e96c151db964e43ffa54ce6ac8093d572302e471c4603"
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
    reason: "Attempt 05 (the instrumented diagnostic run) launched the guest and reached prepared-ipl3-entry (tick 0) and ipl3-first-retire (tick 1). The stage-2 DMA transfer itself is correct: the observed transferred-RDRAM digest 8fb676da… equals the sealed expected digest, and cart 0x10001150 / dram 0x803ffb78 / length register 0x487 match the pins. But the observer's completion validation rejected the transfer on the step-state sub-check: pi_write_step was 0 at PI_COMPLETE where the observer requires 4. The run stopped at stage2-dma-mismatch (tick 529554, PC 0xffffffffa400015c, opcode 0xbc490010) and never reached stage2-entry, embedded-elf-load, stage3-entry, elf-entry, the 23-byte transcript, or the code-13 completion. Guest verdict is fail and stop_kind is unsupported. The ELF-handoff clause of the criterion is unmet."
    artifacts:
      - path: "build/phase17/attempt-05/result.json"
        issue: "Raw t64.real-run v1 envelope: host.status ok, report_valid true, child exit 0; guest.verdict fail; only prepared-ipl3-entry and ipl3-first-retire milestones; first_failure stage2-dma-mismatch at tick 529554 with dma.step 0, dma.length_register 1159 (0x487), transfer_sha256 == expected_sha256; completion null; capture 0 bytes."
      - path: "docs/evidence/phase17-attempt-05.json"
        issue: "Portable receipt honestly records phase17_pass_claim false and guest_boot_or_completion_claim false; it cannot supply the missing ELF handoff, transcript, or completion."
      - path: "runner/t64_phase17_observe.c"
        issue: "The step-state sub-check rejects the correct transfer (pi_write_step 0 vs required 4). The guest binary performs no PI-register write between the WR_LEN store and PI_COMPLETE, so the synthetic Case-C 'extra PI-region write' reset mechanism is not evidenced in the real trace; the actual reset/ordering cause is not established from source."
    missing:
      - "Determine, from the actual trace, why pi_write_step is 0 at PI_COMPLETE: capture the ordered BUS/PI trace records (and the observer step transitions) between the WR_LEN write and PI_COMPLETE for a single instrumented run."
      - "Correct the observer step machine (or, if the trace shows a real guest PI write, record and justify it) so the correct stage-2 transfer is accepted."
      - "Reach and observe embedded-elf-load, stage3-entry, and elf-entry at the pinned PCs with the decoded-ELF digest 786caf5e…."
      - "Produce the independently expected 23-byte transcript 'tendies64 libdragon 21\\n' (SHA-256 96d7cb05…) and the code-13 completion at 0x8000e9a8 within the 600,000-tick cap."
---

# Phase 17: Exact ROM Boot and Bounded Result Verification Report

**Phase Goal:** A developer can run the exact authored standard ROM through the guest-executed font-free IPL3 and its embedded ELF under one named profile, with a decisive guest result within a deterministic bound.
**Verified:** 2026-12-09T07:57:56Z
**Status:** gaps_found
**Re-verification:** Yes — third verification; after the 17-16 PI-completion isolation round (attempt 05).

## Goal Achievement

The phase goal is a conjunction: admit the exact ROM under the named additive profile, execute the guest font-free IPL3, hand off to the embedded ELF through the guest loader, and obtain a decisive bounded guest result. Attempts 03–05 establish admission, prepared IPL3 entry, IPL3 execution, a correctly issued and byte-correct stage-2 DMA transfer, and a bounded, decisive `fail`. The guest still never leaves the IPL3: the observer's completion validation rejects the transfer on `pi_write_step`, and there is no ELF handoff, transcript, or completion. The goal is not achieved.

This third verification confirms that cycle 2 (17-16) did real diagnostic work: it separated the two sub-checks of the PI-completion validation with raw, deterministic evidence. It also confirms that the isolation is narrower than the status prose implies: the evidence proves *which* sub-check failed, not *why* the step state is 0. The cause remains unverified, and the summary/status wording ("the PI step machine was reset to 0 before PI_COMPLETE") asserts a mechanism that the guest source/binary does not contain.

### Observable Truths

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | Criterion 1: The supervised production runner admits the exact ROM under one additive NTSC/cartridge/4 MiB profile, and guest-visible progress shows the named prepared IPL3-entry state, execution of the exact custom font-free IPL3, and handoff to the packaged ELF through the guest loader. | ✗ FAILED (partial) | Admission and prepared entry are real: raw `build/phase17/attempt-05/result.json` identity matches ROM `bdc226f0…`, profile `ntsc-cart-4m-libdragon-fontfree-v1`, binding `dbcc7f23…`, boot policy `ce07ed07…`; observer emitted `prepared-ipl3-entry` (tick 0, PC `ffffffffa4000040`) and `ipl3-first-retire` (tick 1, instruction `3044d236`). The stage-2 DMA is byte-correct: `transfer_sha256 == expected_sha256 == 8fb676da…`, `transfer_unavailable: 0`, cart `0x10001150`, dram `0x803ffb78`, length register `0x487`. But `first_failure.dma.step` is `0` where the observer requires `4`; the run stopped at `stage2-dma-mismatch` (tick 529554). No `stage2-entry`, `embedded-elf-load`, `stage3-entry`, `elf-entry`, transcript, or completion. |
| 2 | Criterion 2: Changed-content or wrong-digest, malformed, truncated, oversized and wrong-profile fixtures reaching the production admission path are refused before guest progress and leave machine state unchanged. | ✓ VERIFIED | `core/t64_machine.c` admission runs the pinned Phase 17 preflight and exact `phase17_rom_matches` before any swap; `core/tests/test_phase17_admission.c` asserts refusal leaves allocation counts, trace counts, digest, and ROM size unchanged. Executed here: `checks=208 failures=0` on the native build. `core/` is unchanged since `f2a1d8c`, so this behavior is the previously verified behavior. |
| 3 | Criterion 3: The supervised run reports a pass only when independently expected output and a build-bound completion event both occur within a guest-tick cap. The versioned contract reports guest progress, guest verdict and host/runner status separately and preserves existing result meanings, including v2. | ✓ VERIFIED | `docs/spec/real-run-protocol.md` and `runner/t64_real_run_v1.c` require the ordered milestones, pinned values, transcript byte/SHA match, and code-13 completion for pass; host/guest/progress are separate fields. Executed here: `test_real_run_v1` 70/70 including the legacy three-key dma parse control (check 13). Raw attempt-05 envelope reports host `ok` with guest `fail`, not a pass; the standalone strict checker returns `ok` (a valid non-passing envelope). |
| 4 | Criterion 4: Any CPU or OS change traces to the first reached refusal and an independently checked, reached operation. Changed machine behavior is isolated to the new profile, whose boot and device policy strings identify the actual behavior. Older profile identities, behavior and ABI remain stable. | ✓ VERIFIED | The new descriptor is additive and gated by `is_phase17_profile`; Phase 17 core changes are exactly `4267c1c`, `109d26e`, `f2a1d8c`, and `git diff f2a1d8c..HEAD -- core/` is empty (no core change in 17-13…17-16). `docs/evidence/phase17-prior-sweep.json`: 29 legacy profiles, 29 unchanged profile digests, 29 unchanged admitted-state digests, 0 changed, 1 added, 0 removed, status pass. |

**Score:** 3/4 truths verified (0 present, behavior-unverified).

### Deferred Items

None. The remaining gap is the Phase 17 guest boot itself; Phase 18 is qualification and claim boundaries, not guest execution.

### Required Artifacts

| Artifact | Expected | Status | Details |
|----------|----------|--------|---------|
| `core/t64_machine.c` | Additive descriptor, exact preflight, prepared-entry route | ✓ VERIFIED | Present and gated; unchanged since `f2a1d8c`. |
| `core/t64_phase17_boot_pins.h` | Exact ROM/prefix/payload/policy pins | ✓ VERIFIED | Values match `fixtures/phase17/boot-policy.json`, `run-binding.json`, and the live ROM hash. |
| `fixtures/phase17/boot-policy.json` | Independently specified policy and prepared ranges | ✓ VERIFIED | Boot route/status, 131072-byte ROM, prepared entry PC, remaining cartridge range. |
| `core/tests/test_phase17_admission.c` | Public API and refusal evidence harness | ✓ VERIFIED | Executed: 208 checks / 0 failures. |
| `fixtures/phase17/run-binding.json` | Sealed profile/build/contract/candidate identity | ✓ VERIFIED | SHA-256 `dbcc7f23…` matches pins and raw result identity; stage2 data offset 4432, 1160 bytes, digest `8fb676da…`. |
| `docs/spec/real-run-protocol.md` | Public v1 contract and pass invariants | ✓ VERIFIED | Closed schema, bounds, pass rule, host/guest separation, v2 non-interference. |
| `runner/t64_real_run_v1.c` | Bounded writer/parser and pass invariants | ✓ VERIFIED | 70/70 independent controls pass; additive dma keys are allowed-but-optional and the legacy three-key shape parses. |
| `runner/tests/test_real_run_v1.c` | Positive and negative sealed-report controls | ✓ VERIFIED | Executed: 70 tests pass, including the legacy dma control. |
| `runner/t64_supervisor.c` | Production opt-in bounded supervisor | ✓ VERIFIED | Exactly one candidate invocation, one mode selector, no `--capture-out`; `T64_REAL_KEEP_WORKSET=1` retained the attempt-05 workset; child exit 0. |
| `runner/t64_real.c` | Verified descriptor child runner | ✓ VERIFIED | Child created and exited 0 per raw result. |
| `runner/t64_phase17_observe.c` | Guest trace observer, milestone emission, PI-completion probe | ✓ VERIFIED (instrumentation) / unresolved behavior | The 17-16 probe records step, transfer availability, observed digest, and expected digest before the check (confirmed by source and by the raw envelope). The step-state check still rejects a byte-correct transfer; the underlying step-machine cause is unresolved (see Gaps Summary). |
| `runner/t64_phase17_observe.h` | Observer probe fields | ✓ VERIFIED | Probe fields present and wired. |
| `runner/tests/test_phase17_observe.c` | Synthetic regression for the real trace order and both PI-completion sub-cases | ✓ VERIFIED | Executed: 14/14 pass, including Case C (step-state, check 10) and Case D (transfer-digest, check 11). Note Case C models the step reset with an extra write to `0x04600010`, a mechanism the real guest binary does not perform. |
| `runner/t64_result_check.c` | Strict v1 checker | ✓ VERIFIED | HEAD-built checker accepts the attempt-05 workset (`ok`, exit 0) and rejects the attempt-04 envelope on identity (`R-V1-INVALID`, exit 1). |
| `docs/evidence/phase17-review-attempt-03.json` | Independent attempt-03 review and gating `next_step` | ✓ VERIFIED | `next_step: observer-correction`, review verdict `pass`, attempt verdict `fail`. |
| `docs/evidence/phase17-attempt-04.json` | Portable receipt for attempt 04 | ✓ VERIFIED | Present, substantive, honest non-passing classification; preserved workset and standalone recheck recorded; checker binary hash `b5527f0c…`. |
| `docs/evidence/phase17-attempt-05.json` | Instrumented attempt receipt | ✓ VERIFIED | Present, substantive; records `sub_reason: step-state`, observed 0, expected 4, digest equality, provenance, and backward-compat evidence; `phase17_pass_claim: false`. |
| `docs/evidence/phase17-prior-sweep.json` | Portable 29-profile continuity | ✓ VERIFIED | 29/29 descriptor and admitted-state digests unchanged, 1 added, 0 differences. |

### Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| `runner/t64_phase17_observe.c` | `core/t64_pi.c` | PI DRAM 24-bit mask and the `0x0460000c` start_dma trigger | WIRED | Observer masks `0x803ffb78` to `0x003ffb78`; the PI model stores the masked register. |
| `runner/t64_phase17_observe.c` | `build/phase17/t64_phase17_run_v1_pins.h` | `T64_PHASE17_RUN_STAGE2_TRANSFER_SHA256` at completion | WIRED | Raw envelope's `expected_sha256` equals the sealed pin; probe hash equals it. |
| `runner/t64_real_run_v1.c` | `build/phase17/t64_phase17_run_v1_pins.h` | Serializes the pinned expected digest as `first_failure.dma.expected_sha256` | WIRED | Raw envelope carries `expected_sha256`. |
| `docs/evidence/phase17-attempt-05.json` | `docs/evidence/phase17-attempt-04.json` | Preserved attempt-04 workset remains a valid standalone recheck after the additive schema change | WIRED | Reconstructed `b5527f0c…` checker returns `ok`; HEAD checker rejects attempt-04 on identity only. |
| `core/t64_machine.c` | `core/t64_phase17_boot_pins.h` | Fixed checked ROM hash, prefix, payload, policy | WIRED | Compile-time pins used in descriptor and admission. |
| `runner/t64_supervisor.c` | `runner/t64_real.c` | Paired binaries and verified inherited descriptors | WIRED | Child forked, exit 0 observed. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| `runner/t64_phase17_observe.c` | `first_failure.dma.transfer_sha256`, `.step` | Machine RDRAM read at completion; observer step state | Yes — digest read from the machine equals the sealed pin; step is the observer's live state (0) | ✓ FLOWING (diagnostic) |
| `runner/t64_real_run_v1.c` | `first_failure.dma.*` | Observer child report | Yes — raw envelope round-trips step/digests; standalone checker accepts | ✓ FLOWING |
| ELF handoff data (`embedded-elf-load`, transcript, completion) | — | Would require stage2-entry and beyond | No — guest never reached it | ✗ DISCONNECTED (expected gap) |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Admission refusal/state-unchanged | `T64_TEST_IPL3_PATH=build/fixtures/ipl3_compat.z64 build/phase17/native/core/test_phase17_admission --candidate build/phase16/guest/libdragon-guest.z64` | `checks=208 failures=0` | ✓ PASS |
| v1 pass/refusal contract controls | `build/phase17/local/runner/test_real_run_v1` | `1..70`, exit 0 | ✓ PASS |
| Legacy three-key dma parse control | `test_real_run_v1` check 13 | `ok 13 - accepts a legacy dma object with only the three original keys` | ✓ PASS |
| Observer PI-completion sub-case regression | `build/phase17/local/runner/test_phase17_observe` | `1..14`, exit 0 (checks 10, 11 pass) | ✓ PASS |
| Raw result is canonical v1 with separate host/guest | inspect `build/phase17/attempt-05/result.json` | host `ok`, guest `fail`, two milestones, completion null | ✓ PASS |
| Transferred digest equals sealed pin in raw evidence | `jq` over attempt-05 result | `transfer == expected == 8fb676da…`, `transfer_unavailable=0` | ✓ PASS |
| Standalone strict recheck of attempt-05 workset | `t64-result-check real-run build/phase17/attempt-05/result.json <child> <capture>` | `ok build/phase17/attempt-05/result.json`, exit 0 | ✓ PASS |
| HEAD checker rejects attempt-04 on identity (not schema) | `t64-result-check real-run build/phase17/attempt-04/result.json <child> <capture>` | `R-V1-INVALID … identity … mismatch`, exit 1 | ✓ PASS (expected) |
| Reconstructed preserved checker on attempt-04 | `build/phase17/attempt-05/tools/t64-result-check.b5527f0c real-run …attempt-04…` | `ok`, exit 0; binary SHA-256 `b5527f0c…` | ✓ PASS (corroborating) |
| Attempts 01–04 unchanged | `shasum -a 256` vs receipt pins | all match (see Immutability below) | ✓ PASS |
| `core/` untouched since the reviewed core revision | `git diff f2a1d8c..HEAD -- core/` | empty | ✓ PASS |
| Provenance binding | `sha256("4ec8066…")` vs receipt | `952b1bc6…` == `core_source_sha256`; `reviewed_revision` == `4ec8066…` | ✓ PASS |

### Probe Execution

Not applicable — no `probe-*.sh` scripts are declared by the phase or present under `scripts/*/tests/`.

### Requirements Coverage

| Requirement | Source Plan(s) | Description | Status | Evidence |
|-------------|----------------|-------------|--------|----------|
| BOOT-05 | 17-01, 17-02, 17-03, 17-05…17-12, 17-14, 17-15, 17-16 | Production runner admits only the exact canonical ROM under one additive named profile and executes its production IPL3/embedded-ELF path from a named prepared IPL3-entry state; no host-loaded ELF or PIF claim. | **BLOCKED** | Admission, prepared IPL3-entry, IPL3 execution, and a byte-correct stage-2 transfer are observed, but the ELF handoff was never observed. `phase17_pass_claim: false`; no `embedded-elf-load`; no completion. |
| RUN-08 | 17-01, 17-02, 17-03, 17-05…17-12 | Wrong, malformed, oversized, or wrong-profile content is refused before guest progress and leaves machine state unchanged. | SATISFIED (not marked complete) | Admission preflight + `test_phase17_admission` 208/0; refusal leaves allocation, trace, digest, and size unchanged. |
| RUN-09 | 17-04…17-12, 17-15, 17-16 | Guest-tick bound and versioned guest-result contract requiring independently expected output plus explicit terminal completion; guest progress, guest verdict, host/runner failures separate. | SATISFIED (not marked complete) | `docs/spec/real-run-protocol.md`, `t64_real_run_v1.c`, `test_real_run_v1` 70/70; raw envelope separates host `ok` from guest `fail`; additive fields backward-compatible (legacy three-key control). |
| CORE-08 | 17-01…17-03, 17-05…17-14 | CPU/OS behavior added for the guest is justified by its first observed refusal, isolated to a new profile, and shipped profile behavior is unchanged. | SATISFIED (not marked complete) | Additive profile-gated descriptor; core changed only in `4267c1c`, `109d26e`, `f2a1d8c`, none since; prior sweep 29/29 digests unchanged, 0 differences. |

No orphaned requirements: `REQUIREMENTS.md` maps only BOOT-05, RUN-08, RUN-09, and CORE-08 to Phase 17, and every plan claims at least one of them. `REQUIREMENTS.md` still shows all four unchecked and `Pending` in traceability; no requirement is marked complete.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| `docs/evidence/phase17-attempt-05-status.md` | 19 | States "The PI step machine was reset to 0 before `PI_COMPLETE`" as an established mechanism | ℹ️ Info / interpretation | The raw evidence establishes only that the step value was 0; it does not establish a reset mechanism. The guest binary performs no PI-register write between the `WR_LEN` store (`0xa4000144`) and `PI_COMPLETE`, so the reset-by-extra-write mechanism encoded in synthetic Case C is not evidenced. Wording overstates the diagnosis. |
| `runner/t64_phase17_observe.c` | 26 | Hardcoded expected transcript literal | ℹ️ Info | Intentional sealed expectation; the protocol requires the caller-pinned transcript. Not a stub. |
| `runner/tests/test_phase17_observe.c` | 262–268 | Case C resets the step via a write to `0x04600010` | ℹ️ Info | Valid synthetic coverage of the diagnostic, but it does not model the real guest trace (no such write exists). It proves the probe records step-state, not the cause of attempt 05. |

No unreferenced `TBD`/`FIXME`/`XXX` debt markers were found in the phase-modified source or evidence files.

### Human Verification Required

None. The remaining gap is a deterministic guest/observer behavior gap, not a human-judgment item. An independent review of the attempt-05 receipt is still outstanding and is the natural next gap-closure plan; this verification is not that review.

### Gaps Summary

The phase goal is not achieved. The production runner, additive profile, exact-ROM admission, v1 contract, and prior-profile continuity are implemented and verified. Cycle 2 (17-16) did genuine diagnostic work: the instrumented observer, run once as attempt 05, deterministically separated the two PI-completion sub-checks — the transferred-RDRAM digest matched the sealed `8fb676da…` pin (so the digest sub-check passed), and the step-state sub-check failed with `pi_write_step` 0 where 4 is required. The plan changed no sealed pin, no `core/` behavior, no prior attempt, and marked no requirement complete; it did not smuggle in a fix or a pass claim.

But the isolation is narrower than the status prose implies. The evidence proves *which* sub-check failed, not *why* the step state is 0. I disassembled the executed IPL3 from `build/phase16/guest/sdk/boot/build/ipl3.elf` and traced the stage-1 path: it writes `PI_DRAM_ADDR` (`0xa4000128`), `PI_CART_ADDR` (`0xa400012c`), and `PI_WR_LEN` (`0xa4000144`), then only clears caches, writes DMEM boot flags, and polls `PI_STATUS` (a read) until the transfer completes. There is no PI-register write between the `WR_LEN` store and `PI_COMPLETE`, so the "extra PI-region write resets the step machine" mechanism encoded in synthetic Case C is not present in the real trace. The actual reason the observer's step is 0 is therefore not established from source; the summary/status claim of a "reset" is an interpretation, not verified fact.

**Next concrete condition for the next gap-closure plan:** capture the ordered trace (all `T64_TRACE_DEVICE_BUS` `BUS_WRITE32` records in the PI range and all `T64_TRACE_DEVICE_PI` records, with the observer's step transitions) for a single instrumented run between the `WR_LEN` write and `PI_COMPLETE`. That observation alone distinguishes the remaining candidate classes: (a) the length write's `BUS_WRITE32` being processed before the `PI_ISSUE` record (an observer ordering defect), (b) an unexpected PI-range write resetting the step (none is present in the guest binary), or (c) another step-machine defect. Do not assert a cause before that trace is in hand.

### Disclosed Limitations and Review Notes

1. **Cycle 2 diagnostic value is real but partial.** 17-16 was explicitly diagnose-only. The raw envelope (`step` 0, `transfer_sha256 == expected_sha256`) is deterministic proof that the digest sub-check passed and the step sub-check failed. It did not fix anything (core untouched, observer change is probe-only, no sealed pin changed) and did not claim a pass (`phase17_pass_claim: false`). It did not determine the root cause of the step state.
2. **Backward compatibility (RUN-09) — I rely on the committed legacy control, not the reconstruction.** The HEAD-built `test_real_run_v1` passes 70/70 including `ok 13 - accepts a legacy dma object with only the three original keys`; this is reproducible from committed source and directly exercises the new parser against the legacy three-key `first_failure.dma` shape. The executor's disclosed deviation is real and consistent: the HEAD checker rejects the preserved attempt-04 envelope on *identity* (`R-V1-INVALID`, exit 1, verified here), and the reconstructed preserved checker (binary SHA-256 `b5527f0c…`, byte-identical to the attempt-04 receipt's recorded `reviewed_inputs.binaries.checker.sha256`) returns `ok`. The reconstruction is corroborating but weaker evidence because it is an uncommitted local artifact whose build provenance rests on the executor's stated reconstruction; the hash equality makes it credible, but the committed control is the independent proof of schema compatibility.
3. **CORE-08 isolation holds.** `git diff f2a1d8c..HEAD -- core/` is empty; the only Phase 17 core commits are `4267c1c`, `109d26e`, and `f2a1d8c`, all additive/profile-gated. The gap-closure round (17-13…17-16) changed no `core/` file (0 files). The 29-profile prior sweep reports 29/29 unchanged descriptor and admitted-state digests, 0 differences, 1 added.
4. **Immutability verified.** Attempt 01 receipt `93db5a96…`; attempt 02 `1f72d00b…`; attempt 03 receipt `84fd9f1b…`, status `001b989f…`, raw result `7b62735a…`; attempt 04 receipt `be549f3f…`, status `91e09fbb…`, raw result `c23e5a44…`, prelaunch refusal `2557dfa2…` — all match their pins. Attempt 05 raw envelope `aa2f63d8…` matches its receipt.
5. **Provenance is sound, not stale.** Attempt 05 records `reviewed_revision` `4ec8066…` (the build/run-time HEAD) and `core_source_sha256` `952b1bc6…`, which equals `sha256("4ec8066…")` exactly as `t64_phase17_expected_init` defines it. Later evidence/metadata commits necessarily advance HEAD, but the binding is to the build-time revision, which is the correct semantics; the attempt-04 stale configure-time `d4bc83c…` value does not recur.
6. **No requirement marked complete.** `REQUIREMENTS.md` shows BOOT-05, RUN-08, RUN-09, and CORE-08 all unchecked and `Pending`; BOOT-05 stays blocked; Phase 18 stays gated.

---

_Verified: 2026-12-09T07:57:56Z_
_Verifier: Claude (gsd-verifier)_
