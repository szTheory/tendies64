---
phase: 17-exact-rom-boot-and-bounded-result
verified: 2026-12-09T16:00:45Z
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
  - "build/phase17/attempt-06/result.json"
  - "build/phase17/t64_phase17_run_v1_pins.h"
  - "core/include/tendies64/t64_machine.h"
  - "core/t64_digest.c"
  - "core/t64_internal.h"
  - "core/t64_pi.c"
  - "core/t64_scheduler.c"
  - "core/tests/test_phase17_admission.c"
  - "docs/evidence/phase17-attempt-06-status.md"
  - "docs/evidence/phase17-attempt-06.json"
  - "docs/evidence/phase17-prior-sweep.json"
  - "docs/spec/real-run-protocol.md"
  - "fixtures/phase17/boot-policy.json"
  - "fixtures/phase17/run-binding.json"
  - "runner/t64_phase17_observe.c"
  - "runner/t64_phase17_observe.h"
  - "runner/t64_real_run_v1.c"
  - "runner/t64_real_run_v1.h"
  - "runner/tests/test_phase17_observe.c"
  - "runner/tests/test_real_run_v1.c"
covered_digest: "v4:sha256:01d93434bcb5afb439b63b91ad2da9e830c4e0c9aed308ad6e178c9601ba3d4e"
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
    reason: "Attempt 06 (the instrumented diagnostic run) reached prepared-ipl3-entry (tick 0) and ipl3-first-retire (tick 1), and the stage-2 DMA transfer is byte-correct: the observed transferred-RDRAM digest equals the sealed expected digest 8fb676da…, cart 0x10001150, dram 0x803ffb78, length register 0x487. The ordered step log shows the clean register order 0>1,1>2,2>3,3>4. But a scheduler completion-dispatch trace record (device 3 == T64_TRACE_DEVICE_PI, kind 1 == T64_TRACE_KIND_PI_ISSUE, value 0x488) is misread by the observer as a second PI_ISSUE and resets pi_write_step to 0 before PI_COMPLETE, so the step-state sub-check fails. The run stops at stage2-dma-mismatch (tick 529554) and never reaches stage2-entry, embedded-elf-load, stage3-entry, elf-entry, the 23-byte transcript, or the code-13 completion. The ELF-handoff clause is unmet; this is not a pass."
    artifacts:
      - path: "build/phase17/attempt-06/result.json"
        issue: "Raw t64.real-run v1 envelope: host.status ok, report_valid true, child exit 0; guest.verdict fail; only prepared-ipl3-entry and ipl3-first-retire; first_failure stage2-dma-mismatch at tick 529554 with dma.step 0, the step_log showing the 4>0 completion-dispatch record, transfer_sha256 == expected_sha256; completion null; capture 0 bytes."
      - path: "runner/t64_phase17_observe.c"
        issue: "The observer's PI_ISSUE branch (lines 499-522) treats the scheduler completion-dispatch record as a second PI_ISSUE and resets pi_write_step to 0; the step-state check at PI_COMPLETE then fails."
      - path: "docs/evidence/phase17-attempt-06.json"
        issue: "Honest non-passing receipt; it records the root cause but cannot supply the missing ELF handoff, transcript, or completion."
    missing:
      - "Fix the observer (runner/) so the scheduler completion-dispatch record is not treated as a PI_ISSUE — either ignore a PI-device/kind-1 record once pi_issued is true, or derive the stage-2 DMA milestone from machine state at PI_COMPLETE (digest + latched registers + WR_LEN retirement)."
      - "Re-run one bounded attempt (17-18) and reach embedded-elf-load, stage3-entry, elf-entry at the pinned PCs with the decoded-ELF digest 786caf5e…."
      - "Produce the independently expected 23-byte transcript 'tendies64 libdragon 21\\n' (SHA-256 96d7cb05…) and the code-13 completion at 0x8000e9a8 within the 600,000-tick cap."
advisory: []
behavior_unverified_items: []
coincidental_reliance_items: []
---

# Phase 17: Exact ROM Boot and Bounded Result Verification Report

**Phase Goal:** A developer can run the exact authored standard ROM through the guest-executed font-free IPL3 and its embedded ELF under one named profile, with a decisive guest result within a deterministic bound.
**Verified:** 2026-12-09T16:00:45Z
**Status:** gaps_found
**Re-verification:** Yes — fourth verification; after the 17-17 ordered-trace diagnosis (attempt 06).

## Goal Achievement

The phase goal is a conjunction: admit the exact ROM under the named additive profile, execute the guest font-free IPL3, hand off to the embedded ELF through the guest loader, and obtain a decisive bounded guest result. Attempts 03–06 establish admission, prepared IPL3 entry, IPL3 execution, a correctly issued and byte-correct stage-2 DMA transfer, and a bounded, decisive `fail`. The guest still never leaves the IPL3: the observer's completion validation rejects the transfer on `pi_write_step`, and there is no ELF handoff, transcript, or completion. The goal is not achieved.

This fourth verification independently confirms the root cause that 17-17 recorded. The `step_log` in the raw attempt-06 envelope is reproduced verbatim below and the collision is confirmed from the core source, not from the SUMMARY:

```
402027|w|04600000|803ffb78|0|1;402028|w|04600004|10001150|1|2;528973|i|00000000|00000001|2|3;528973|w|0460000c|00000487|3|4;529554|i|00000000|00000488|4|0;529554|c|00000000|00000001|0|0
```

Format is `TICK|KIND|ADDR|VAL|FROM|TO`. The four register writes advance the step cleanly `0→1→2→3→4`; the transferred-RDRAM digest still equals the sealed `8fb676da…`. At the completion tick (529554) a second `i`-kind record with value `0x488` drives the step `4→0`, so the PI_COMPLETE check sees step 0 where it requires 4. The second record is **not** a guest write (the only `w` records are the three register writes). It is the scheduler's PI completion-dispatch trace, and the trace encoding collides.

### Observable Truths (roadmap success criteria)

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| 1 | Criterion 1: The supervised production runner admits the exact ROM under one additive NTSC/cartridge/4 MiB profile, and guest-visible progress shows the named prepared IPL3-entry state, execution of the exact custom font-free IPL3, and handoff to the packaged ELF through the guest loader. | ✗ FAILED | Admission and prepared entry are real: raw `build/phase17/attempt-06/result.json` identity matches ROM `bdc226f0…`, profile `ntsc-cart-4m-libdragon-fontfree-v1` (`ee172126…`), binding `dbcc7f23…`, boot policy `ce07ed07…`; observer emitted `prepared-ipl3-entry` (tick 0, PC `ffffffffa4000040`) and `ipl3-first-retire` (tick 1, instruction `3044d236`). The stage-2 DMA is byte-correct: `transfer_sha256 == expected_sha256 == 8fb676da…`, `transfer_unavailable: 0`, cart `0x10001150`, dram `0x803ffb78`, length register `0x487`. But `first_failure.dma.step` is `0` where the observer requires `4`; the run stopped at `stage2-dma-mismatch` (tick 529554). No `stage2-entry`, `embedded-elf-load`, `stage3-entry`, `elf-entry`, transcript, or completion. The ELF-handoff clause is unmet. |
| 2 | Criterion 2: Changed-content or wrong-digest, malformed, truncated, oversized and wrong-profile fixtures reaching the production admission path are refused before guest progress and leave machine state unchanged. | ✓ VERIFIED | `core/t64_machine.c` admission runs the pinned Phase 17 preflight and exact `phase17_rom_matches` before any swap; `core/tests/test_phase17_admission.c` asserts refusal leaves allocation counts, trace counts, digest, and ROM size unchanged. Executed here: `unit.core.phase17-candidate-preparation: checks=208 failures=0`. `core/` is unchanged since `f2a1d8c`, so this is the previously verified behavior. |
| 3 | Criterion 3: The supervised run reports a pass only when independently expected output and a build-bound completion event both occur within a guest-tick cap. The versioned contract reports guest progress, guest verdict and host/runner status separately and preserves existing result meanings, including v2. | ✓ VERIFIED | `docs/spec/real-run-protocol.md` and `runner/t64_real_run_v1.c` require the ordered milestones, pinned values, transcript byte/SHA match, and code-13 completion for pass; host/guest/progress are separate fields. Executed here: `test_real_run_v1` 70/70 including the legacy three-key dma parse control (check 13). Raw attempt-06 envelope reports host `ok` with guest `fail`, not a pass; the standalone strict checker returns `ok` (a valid non-passing envelope). |
| 4 | Criterion 4: Any CPU or OS change traces to the first reached refusal and an independently checked, reached operation. Changed machine behavior is isolated to the new profile, whose boot and device policy strings identify the actual behavior. Older profile identities, behavior and ABI remain stable. | ✓ VERIFIED | The new descriptor is additive and gated by `is_phase17_profile`; Phase 17 core changes are exactly `4267c1c`, `109d26e`, `f2a1d8c`, and `git diff f2a1d8c..HEAD -- core/` is empty (no core change in 17-13…17-17). `docs/evidence/phase17-prior-sweep.json`: 29 legacy profiles, 29 unchanged profile digests, 29 unchanged admitted-state digests, 0 changed, 1 added, 0 removed, status pass. |

**Score:** 3/4 truths verified (0 present, behavior-unverified).

### 17-17 Diagnostic Must-Haves (plan-level)

The 17-17 plan was a diagnose-only gap-closure plan. Its own must-haves are all met; they do not change the phase verdict because they deliver diagnosis, not the ELF handoff.

| # | Truth | Status | Evidence |
|---|-------|--------|----------|
| D1 | The observer records, in an additive optional v1 field, the ordered PI step-event log with tick, address/token, value, pre/post step, a PI-range read count, and an overflow marker. | ✓ VERIFIED | Raw envelope `guest.first_failure.dma` carries `step_log` (verbatim above), `step_log_overflow: "0"`, `pi_range_read_count: "1"`. `runner/t64_real_run_v1.h` declares `T64_REAL_RUN_V1_STEP_LOG_SIZE 2048u` and the additive fields. |
| D2 | A synthetic regression drives the real-order stage-2 sequence and asserts the 0>1,1>2,2>3,3>4 and PI_COMPLETE 4>4 transitions, and the resetting case's return to 0; RED then GREEN. | ✓ VERIFIED | `build/phase17/local/runner/test_phase17_observe` runs 16/16, including `ok 11 - records the resetting write in the step-event log` and `ok 13 - records the ordered PI step-event log`. RED commit `d56fff6` adds only the header fields and the failing assertions (observer/serializer untouched); GREEN commit `c3d4f9a` instruments the observer. |
| D3 | The additive fields are backward-compatible: the committed legacy three-key dma parse control passes, and the remaining v1 contract controls stay green. | ✓ VERIFIED | `test_real_run_v1` 70/70, including `ok 13 - accepts a legacy dma object with only the three original keys` (asserts `has_pi_complete_probe == false` and `has_step_log == false`). `failure_dma_keys` (required) is unchanged; the new keys were added only to `failure_dma_allowed_keys`. |
| D4 | One bounded attempt-06 records the raw step-event log verbatim, the overflow marker, the observed 0 vs expected 4, and a deterministic classification, without changing any sealed pin, prior attempt, core/device behavior, or requirement status. | ✓ VERIFIED | Raw envelope and receipt agree verbatim on `step_log`; `diagnosis.classification: "other-step-machine-defect"`, `observed_step_final: 0`, `expected_step: 4`; `core_source_sha256` equals `sha256("c3d4f9a…")`; `git diff f2a1d8c..HEAD -- core/` empty; prior attempts rehashed unchanged; `REQUIREMENTS.md` all unchecked. |

## Root Cause Assessment (independently confirmed)

The executor's collision claim is **confirmed** from source, not accepted from the SUMMARY:

- **Enum collision.** `T64_PI_EVENT_COMPLETE` is `1` (`core/t64_internal.h:103`), the same numeric value as `T64_TRACE_KIND_PI_ISSUE` (`core/include/tendies64/t64_machine.h:83`). `T64_DEVICE_PI` is `3` (`core/t64_internal.h:101`), the same value as `T64_TRACE_DEVICE_PI` (`core/include/tendies64/t64_machine.h:60`).
- **Emission site.** `t64_pi_write_register` schedules the completion event as `t64_schedule_reserve_after(machine, delay, T64_DEVICE_PI, T64_PI_EVENT_COMPLETE, (uint64_t)length, token, t64_pi_complete, …)` (`core/t64_pi.c:114-116`), so the event tuple is `(device=3, kind=1, value=0x488, token=1)`. `dispatch_front` then emits `t64_trace_emit(machine, event.tick, event.device, event.kind, event.value)` **before** calling the handler (`core/t64_scheduler.c:385-386`). The resulting trace record is `(device=3, kind=1, value=0x488)` — numerically indistinguishable from a PI_ISSUE record.
- **The real records.** The genuine PI_ISSUE is emitted by `t64_pi_write_register` with `T64_TRACE_KIND_PI_ISSUE` and value = token `1` (`core/t64_pi.c:141-142`). The genuine completion is emitted by `t64_pi_complete` with `T64_TRACE_KIND_PI_COMPLETE` (4) and value = token `1` (`core/t64_pi.c:342-343`). The handler-emitted completion record arrives *after* the dispatch record at the same tick.
- **Observer handling.** `runner/t64_phase17_observe.c:499-522` treats every `device==T64_TRACE_DEVICE_PI && kind==T64_TRACE_KIND_PI_ISSUE` record as a PI issue. The first (real) issue matches and sets step 3; the second (completion dispatch) fails the match because `pi_issued` is already true, and the `else` branch sets `pi_write_step = 0`. The completion record then arrives at step 0 and the `pi_write_step != 4u` check fails.

This is a runner-side trace-classification defect, not a guest PI-register write. The guest performs no extra write: the log's only `w` entries are the three PI register writes. The inherited attempt-05 wording ("the PI step machine was reset to 0") was correct about the observed state but wrong about the mechanism; the attempt-06 status correctly replaces it with the trace-kind collision.

## 17-18 Fix Guidance (evidence-limited)

The concrete defect is the numeric collision between the scheduler's generic dispatch trace and the PI trace-kind namespace. Two loci can fix it:

- **Runner-side (recommended).** The observer must not treat the completion-dispatch record as a PI_ISSUE. Minimal options: (a) only the first PI-device/kind-1 record is a PI_ISSUE; once `pi_issued` is true, a further kind-1 record is the completion dispatch and must not reset the step; or (b) the 17-17 plan's own design assessment — derive the stage-2 DMA milestone from machine state at PI_COMPLETE (transferred-RDRAM digest == sealed pin, latched masked DRAM/cart/length registers, and the `WR_LEN` store retirement at the pinned PC), removing the write-sequence counter's ordering fragility. Either is confined to `runner/` and touches no core trace, queue, digest, ABI, or shipped-profile evidence.
- **Core-side (higher risk).** Give the completion event a distinct trace kind/device or suppress the generic dispatch trace for it. The evidence weighs against this:
  - The trace ring is **not** part of `t64_machine_digest`: `core/t64_digest.c` never references the trace, and `core/tests/test_digest_trace.c` (`test_trace_fifo_drain_and_same_digest_as_untraced`) and `core/tests/test_determinism.c:390` assert traced and untraced digests are equal. So a trace-emission-only core change would **not** perturb the canonical machine/admitted digests.
  - But the scheduler queue **is** hashed: `hash_event` hashes `event->device`, `event->kind`, `event->value`, and `event->token` (`core/t64_digest.c:115-121`, `495-502`). A core fix that changes `T64_PI_EVENT_COMPLETE`'s numeric value to dodge the collision would change `t64_machine_digest` wherever a PI completion event is queued, and would also change the state export and the handler table. That is a real canonical-digest perturbation.
  - Any trace-emission change would still alter the trace stream itself — which is evidence consumed by the observer and by core trace tests (`record_count == 5`, same-tick order) — for every profile that completes a PI transfer, including shipped profiles.

The evidence therefore supports the runner-side fix as the safer one. Do not change the core trace-kind or event-kind encoding to resolve a Phase 17 observer classification bug unless the trace change is separately justified and its evidence impact is accepted.

## Deferred Items

None. The remaining gap is the Phase 17 guest boot itself; Phase 18 is qualification and claim boundaries, not guest execution.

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
| `docs/spec/real-run-protocol.md` | Public v1 contract and pass invariants | ✓ VERIFIED | Closed schema, bounds, pass rule, host/guest separation, v2 non-interference; now lists the additive allowed-but-optional dma keys. |
| `runner/t64_real_run_v1.c` | Bounded writer/parser and pass invariants | ✓ VERIFIED | 70/70 independent controls pass; additive dma keys are allowed-but-optional and the legacy three-key shape parses. |
| `runner/tests/test_real_run_v1.c` | Positive and negative sealed-report controls | ✓ VERIFIED | Executed: 70 tests pass, including the legacy dma control and the new-field round-trip. |
| `runner/t64_supervisor.c` | Production opt-in bounded supervisor | ✓ VERIFIED | Exactly one candidate invocation, one mode selector, no `--capture-out`; `T64_REAL_KEEP_WORKSET=1` retained the attempt-06 workset; child exit 0. |
| `runner/t64_real.c` | Verified descriptor child runner | ✓ VERIFIED | Child created and exited 0 per raw result. |
| `runner/t64_phase17_observe.c` | Guest trace observer, milestone emission, PI-completion probe, ordered step log | ✓ VERIFIED (instrumentation) / unresolved behavior | The 17-17 log records every PI-range write, PI_ISSUE, and completion from the live step state. The step-state check still rejects a byte-correct transfer because the completion-dispatch record is misread as a second issue (see Root Cause Assessment). |
| `runner/t64_phase17_observe.h` | Observer probe and step-log fields | ✓ VERIFIED | Step-log buffer, length, overflow, and read counter present and wired. |
| `runner/tests/test_phase17_observe.c` | Synthetic regression for the real trace order, the resetting write, and both PI-completion sub-cases | ✓ VERIFIED | Executed: 16/16 pass, including checks 10, 11, 12, 13. |
| `runner/t64_result_check.c` | Strict v1 checker | ✓ VERIFIED | HEAD-built checker accepts the attempt-06 workset (`ok`, exit 0). |
| `docs/evidence/phase17-attempt-06.json` | Instrumented attempt receipt | ✓ VERIFIED | Present, substantive; records the raw `step_log`, the deterministic classification, the collision evidence, provenance, and backward-compat evidence; `phase17_pass_claim: false`. |
| `docs/evidence/phase17-attempt-06-status.md` | Human-readable trace finding | ✓ VERIFIED | Quotes the raw log verbatim, reconciles the classification, and explicitly corrects the inherited "reset" wording. |
| `docs/evidence/phase17-prior-sweep.json` | Portable 29-profile continuity | ✓ VERIFIED | 29/29 descriptor and admitted-state digests unchanged, 1 added, 0 differences. |

## Key Link Verification

| From | To | Via | Status | Details |
|------|----|-----|--------|---------|
| `runner/t64_phase17_observe.c` | `core/t64_pi.c` | PI DRAM 24-bit mask and the `0x0460000c` start_dma trigger | WIRED | Observer masks `0x803ffb78` to `0x003ffb78`; the PI model stores the masked register. |
| `runner/t64_phase17_observe.c` | `build/phase17/t64_phase17_run_v1_pins.h` | `T64_PHASE17_RUN_STAGE2_TRANSFER_SHA256` at completion | WIRED | Raw envelope's `expected_sha256` equals the sealed pin; probe hash equals it. |
| `runner/t64_real_run_v1.c` | `build/phase17/t64_phase17_run_v1_pins.h` | Serializes the pinned expected digest as `first_failure.dma.expected_sha256` | WIRED | Raw envelope carries `expected_sha256`; the pin file is unchanged in 17-17. |
| `runner/t64_phase17_observe.c` | `core/t64_scheduler.c` | The observer reads `T64_TRACE_DEVICE_PI`/`T64_TRACE_KIND_PI_ISSUE` records that `dispatch_front` emits | WIRED (and this is the defect) | The collision is confirmed at `dispatch_front`; the wiring is correct, the classification is not. |
| `docs/evidence/phase17-attempt-06.json` | `build/phase17/attempt-06/result.json` | Receipt records the raw envelope hash and verbatim step log | WIRED | Raw hash `b019fe9c…` matches the receipt; `step_log` strings are identical. |
| `core/t64_machine.c` | `core/t64_phase17_boot_pins.h` | Fixed checked ROM hash, prefix, payload, policy | WIRED | Compile-time pins used in descriptor and admission. |
| `runner/t64_supervisor.c` | `runner/t64_real.c` | Paired binaries and verified inherited descriptors | WIRED | Child forked, exit 0 observed. |

## Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|----------|---------------|--------|--------------------|--------|
| `runner/t64_phase17_observe.c` | `first_failure.dma.step_log`, `.step`, `.transfer_sha256` | Machine trace stream and RDRAM read at completion | Yes — the log is the live trace order; the digest is read from the machine and equals the sealed pin | ✓ FLOWING (diagnostic) |
| `runner/t64_real_run_v1.c` | `first_failure.dma.*` | Observer child report | Yes — raw envelope round-trips step/log/digests; standalone checker accepts | ✓ FLOWING |
| ELF handoff data (`embedded-elf-load`, transcript, completion) | — | Would require stage2-entry and beyond | No — guest never reached it | ✗ DISCONNECTED (expected gap) |

## Behavioral Spot-Checks

| Behavior | Command | Result | Status |
|----------|---------|--------|--------|
| Admission refusal/state-unchanged | `T64_TEST_IPL3_PATH=build/fixtures/ipl3_compat.z64 build/phase17/native/core/test_phase17_admission --candidate build/phase16/guest/libdragon-guest.z64` | `checks=208 failures=0` | ✓ PASS |
| v1 pass/refusal contract controls | `build/phase17/local/runner/test_real_run_v1` | `1..70`, exit 0 | ✓ PASS |
| Legacy three-key dma parse control | `test_real_run_v1` check 13 | `ok 13 - accepts a legacy dma object with only the three original keys` | ✓ PASS |
| New-field round-trip and outer/child convergence | `test_real_run_v1` checks 6, 7 | `ok 6`, `ok 7` | ✓ PASS |
| Observer ordered-log and resetting-write regression | `build/phase17/local/runner/test_phase17_observe` | `1..16`, exit 0 (checks 11, 13 pass) | ✓ PASS |
| Raw result is canonical v1 with separate host/guest | inspect `build/phase17/attempt-06/result.json` | host `ok`, guest `fail`, two milestones, completion null | ✓ PASS |
| Transferred digest equals sealed pin in raw evidence | `jq` over attempt-06 result | `transfer == expected == 8fb676da…`, `transfer_unavailable=0` | ✓ PASS |
| Standalone strict recheck of attempt-06 workset | `t64-result-check real-run build/phase17/attempt-06/result.json <child> <capture>` | `ok build/phase17/attempt-06/result.json`, exit 0 | ✓ PASS |
| Step log records the clean register order and the 4>0 completion dispatch | inspect raw `step_log` | `0>1,1>2,2>3,3>4`, then `i` `4>0` (value `0x488`), then `c` `0>0` | ✓ PASS (confirms the defect) |
| Root-cause collision in core source | grep `T64_PI_EVENT_COMPLETE`/`T64_TRACE_KIND_PI_ISSUE`, read `dispatch_front` | `1 == 1`, `3 == 3`; `dispatch_front` emits `event.device/kind/value` before the handler | ✓ CONFIRMED |
| Attempts 01–05 unchanged | `shasum -a 256` vs receipt pins | all match (see Immutability below) | ✓ PASS |
| `core/` untouched since the reviewed core revision | `git diff f2a1d8c..HEAD -- core/` and `git diff fff8dc0..HEAD -- core/` | empty | ✓ PASS |
| Provenance binding | `sha256("c3d4f9a…")` vs receipt | `0bfa5854…` == `core_source_sha256`; `reviewed_revision` == `c3d4f9a…` | ✓ PASS |

## Probe Execution

Not applicable — no `probe-*.sh` scripts are declared by the phase or present under `scripts/*/tests/`.

## Requirements Coverage

| Requirement | Source Plan(s) | Description | Status | Evidence |
|-------------|----------------|-------------|--------|----------|
| BOOT-05 | 17-01, 17-02, 17-03, 17-05…17-12, 17-14, 17-15, 17-16, 17-17 | Production runner admits only the exact canonical ROM under one additive named profile and executes its production IPL3/embedded-ELF path from a named prepared IPL3-entry state; no host-loaded ELF or PIF claim. | **BLOCKED** | Admission, prepared IPL3-entry, IPL3 execution, and a byte-correct stage-2 transfer are observed, but the ELF handoff was never observed. `phase17_pass_claim: false`; no `embedded-elf-load`; no completion. 17-17 diagnosed the blocker but applied no fix. |
| RUN-08 | 17-01, 17-02, 17-03, 17-05…17-12 | Wrong, malformed, oversized, or wrong-profile content is refused before guest progress and leaves machine state unchanged. | SATISFIED (not marked complete) | Admission preflight + `test_phase17_admission` 208/0; refusal leaves allocation, trace, digest, and size unchanged. |
| RUN-09 | 17-04…17-12, 17-15, 17-16, 17-17 | Guest-tick bound and versioned guest-result contract requiring independently expected output plus explicit terminal completion; guest progress, guest verdict, host/runner failures separate. | SATISFIED (not marked complete) | `docs/spec/real-run-protocol.md`, `t64_real_run_v1.c`, `test_real_run_v1` 70/70; raw envelope separates host `ok` from guest `fail`; additive fields backward-compatible (legacy three-key control). |
| CORE-08 | 17-01…17-03, 17-05…17-14, 17-17 | CPU/OS behavior added for the guest is justified by its first observed refusal, isolated to a new profile, and shipped profile behavior is unchanged. | SATISFIED (not marked complete) | Additive profile-gated descriptor; core changed only in `4267c1c`, `109d26e`, `f2a1d8c`, none since; prior sweep 29/29 digests unchanged, 0 differences. |

No orphaned requirements: `REQUIREMENTS.md` maps only BOOT-05, RUN-08, RUN-09, and CORE-08 to Phase 17, and every plan claims at least one of them. `REQUIREMENTS.md` still shows all four unchecked and `Pending` in traceability; no requirement is marked complete.

## Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|------|------|---------|----------|--------|
| `runner/t64_phase17_observe.c` | 499-522 | PI_ISSUE branch treats the scheduler completion-dispatch record as a second issue | 🛑 Blocker (root cause of criterion 1) | Resets `pi_write_step` to 0 before `PI_COMPLETE`; rejects a byte-correct transfer. |
| `runner/t64_real_run_v1.c` | 508-562 | Parser accepts a dma object whose only fields are the new additive ones (relaxed rule) | ℹ️ Info | Implemented per the plan; source-verified, but no dedicated executing control isolates the new-only shape (the round-trip fixture also sets the legacy values). |
| `docs/evidence/phase17-attempt-06.json` | diagnosis | Classification label `other-step-machine-defect` is the plan's closed-set catch-all | ℹ️ Info | The label is accurate; the receipt's `second_issue_evidence` and the status md explain the actual trace-kind collision. |

No unreferenced `TBD`/`FIXME`/`XXX` debt markers were found in the phase-modified source or evidence files.

## Human Verification Required

None. The remaining gap is a deterministic guest/observer behavior gap, not a human-judgment item. An independent review of the attempt-06 receipt is still outstanding and is the natural next gap-closure plan; **this verification is not that review**.

## Gaps Summary

The phase goal is not achieved. The production runner, additive profile, exact-ROM admission, v1 contract, and prior-profile continuity are implemented and verified. The 17-17 diagnosis did genuine work: the ordered step-event log in the raw attempt-06 envelope deterministically identifies the record that drives the step from 4 to 0, and the root cause is now confirmed independently from the core source — the scheduler's generic `dispatch_front` trace for the PI completion event uses the event's own `(device, kind, value)` tuple, whose device 3 and kind 1 collide numerically with `T64_TRACE_DEVICE_PI` and `T64_TRACE_KIND_PI_ISSUE`. The guest performs no extra PI-register write; the collision is an observer classification defect, not a guest or device-model defect.

17-17 respected its diagnose-only constraints: no `core/` change, no sealed-pin change, no guest change, no prior-attempt change, no observer step-mutation change (only logging added, with the same verdict), and no requirement marked complete. The additive `step_log`/`step_log_overflow`/`pi_range_read_count` fields are allowed-but-optional; the committed legacy three-key dma parse control proves backward schema compatibility, and the plan's decision to skip an identity-bound recheck of older envelopes is sound because that recheck would fail on identity, not schema.

The remaining condition for 17-18 is a runner-side fix: make the observer stop treating the completion-dispatch record as a PI_ISSUE (or derive the stage-2 DMA milestone from machine state at PI_COMPLETE), then re-run one bounded attempt to reach `embedded-elf-load`, `stage3-entry`, `elf-entry`, the 23-byte transcript, and the code-13 completion. The evidence supports the runner-side locus: a core trace-emission change would not perturb the canonical machine digests (the trace ring is excluded from `t64_machine_digest`) but would alter the trace stream that is evidence for every profile; a core event-kind change would perturb canonical digests because the scheduler queue is hashed. BOOT-05 stays blocked and Phase 18 stays gated.

## Disclosed Limitations and Review Notes

1. **Root cause is established, but the fix is not applied.** The collision is confirmed from `core/t64_internal.h`, `core/include/tendies64/t64_machine.h`, `core/t64_pi.c`, `core/t64_scheduler.c`, and the observer source. This verification confirms the diagnosis; it does not fix it and is not the independent review of the attempt-06 receipt.
2. **Backward compatibility (RUN-09).** The committed legacy three-key control is reproducible from source and directly exercises the new parser against the pre-extension `first_failure.dma` shape; the HEAD-built checker accepts attempt-06 (its own build). The symmetric new-only dma round-trip is implemented in the parser/writer but is not isolated by a dedicated executing control; it is verified by source inspection.
3. **CORE-08 isolation holds.** `git diff f2a1d8c..HEAD -- core/` is empty; the only Phase 17 core commits are `4267c1c`, `109d26e`, and `f2a1d8c`, all additive/profile-gated. 17-17 changed 0 core files. The 29-profile prior sweep reports 29/29 unchanged descriptor and admitted-state digests, 0 differences, 1 added.
4. **Immutability verified.** Attempt 01 receipt `93db5a96…`; attempt 02 `1f72d00b…`; attempt 03 receipt `84fd9f1b…`, status `001b989f…`, raw result `7b62735a…`; attempt 04 receipt `be549f3f…`, status `91e09fbb…`, raw result `c23e5a44…`; attempt 05 raw envelope `aa2f63d8…` — all match their pins. Attempt 06 raw envelope `b019fe9c…` matches its receipt.
5. **Provenance is sound.** Attempt 06 records `reviewed_revision` `c3d4f9a…` (the build/run-time HEAD) and `core_source_sha256` `0bfa5854…`, which equals `sha256("c3d4f9a…")` exactly as `t64_phase17_expected_init` defines it. Later evidence/metadata commits necessarily advance HEAD; the binding is to the build-time revision, which is the correct semantics.
6. **No requirement marked complete.** `REQUIREMENTS.md` shows BOOT-05, RUN-08, RUN-09, and CORE-08 all unchecked and `Pending`; BOOT-05 stays blocked; Phase 18 stays gated.
7. **Independent attempt-06 receipt review is outstanding.** It is the natural next gap-closure plan and is not this verification.

---

_Verified: 2026-12-09T16:00:45Z_
_Verifier: Claude (gsd-verifier)_
