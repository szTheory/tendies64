---
gsd_state_version: "1.0"
milestone: v1.4
milestone_name: Libdragon ROM Runner
current_phase: 18
current_phase_name: Qualification and Claim Boundaries
status: paused
stopped_at: "Phase 18 paused at 8/15 plans on owner direction 2026-12-10 (Steam Deck prerelease work). Resume with /gsd-autonomous --from 18."
last_updated: "2026-12-10T22:02:59.002Z"
last_activity: 2026-12-10
last_activity_desc: Phase 18 execution started
state_head: d7c507dfbfee82c6f501a0c2b252eadc8a9eda43
progress:
  total_phases: 3
  completed_phases: 2
  total_plans: 51
  completed_plans: 42
  percent: 67
---

# Project State

## Project Reference

See: .planning/PROJECT.md (updated 2026-12-04)

**Core value:** Every Tendies64 support claim is backed by evidence: a named profile, a pinned build and a reproducible, rights-cleared guest result.
**Current focus:** Phase 18 — Qualification and Claim Boundaries

## Current Position

Phase: 18 (Qualification and Claim Boundaries) — EXECUTING
Plan: 9 of 15
Status: Ready to execute
Last activity: 2026-12-10 — Phase 18 execution started

Progress: [███████░░░] 67%

## Performance Metrics

- v1.4 has three phases, 36 executed plans of 36 planned. Phases 16 and 17 are complete; Phase 17 used 28 plans against a 15-plan cap (exception recorded in the plan-cap rule below); Phase 18 has not started. Target 30–36 plans, with a 40-plan milestone ceiling and at most 12 initial and 15 total per phase.
- v1.3 closed with 38 plans. Its 17-plan Phase 13 exception does not carry forward. The final v1.3 cold macOS gate ran in 689 of the 750 allowed seconds. See the [v1.3 audit](milestones/v1.3-MILESTONE-AUDIT.md) and [retrospective](RETROSPECTIVE.md).

**Per-Plan Metrics:**

| Plan | Duration | Tasks | Files |
|------|----------|-------|-------|
| Phase 16 P01 | 69m | 2 tasks | 2 files |
| Phase 16 P02 | 20m | 2 tasks | 3 files |
| Phase 16 P05 | 32m | 2 tasks | 5 files |
| Phase 16 P03 | 74m | 2 tasks | 3 files |
| Phase 16 P07 | 33m | 2 tasks | 1 file |
| Phase 16 P04 | 64m | 2 tasks | 3 files |
| Phase 17 P01 | 38m | 2 tasks | 7 files |
| Phase 17 P02 | 20m | 2 tasks | 1 file |
| Phase 17 P03 | 61m | 2 tasks | 9 files |
| Phase 17 P04 | 34m | 2 tasks | 5 files |
| Phase 17 P05 | 39m | 2 tasks | 5 files |
| Phase 17 P06 | 141m | 3 tasks | 12 files |
| Phase 17 P07 | 72m | 2 tasks | 10 files |
| Phase 17 P08 | 16m | 2 tasks | 3 files |
| Phase 17 P09 | 52m | 2 tasks | 5 files |
| Phase 17 P10 | 32m | 2 tasks | 2 files |
| Phase 17 P12 | 9min | 2 tasks | 2 files |
| Phase 17 P13 | 2min | 2 tasks | 1 files |
| Phase 17 P14 | 3min | 2 tasks | 2 files |
| Phase 17 P15 | 13min | 2 tasks | 2 files |
| Phase 17 P16 | 20min | 3 tasks | 9 files |
| Phase 17 P17 | 20min | 3 tasks | 9 files |
| Phase 17 P18 | 8min | 2 tasks | 2 files |
| Phase 17 P19 | 7min | 2 tasks | 2 files |
| Phase 17 P20 | 10min | 3 tasks | 13 files |
| Phase 17 P22 | 15 min | 3 tasks | 9 files |
| Phase 17 P23 | 4 min | 2 tasks | 2 files |
| Phase 17 P24 | 28 min | 3 tasks | 8 files |
| Phase 17 P25 | 58 min | 2 tasks | 2 files |
| Phase 18 P01 | ~25min | 4 tasks | 12 files |
| Phase 18 P02 | ~20min | 2 tasks | 1 files |
| Phase 18 P03 | ~18min | 2 tasks | 4 files |
| Phase 18 P04 | ~25min | 2 tasks | 2 files |
| Phase 18 P05 | ~5min | 2 tasks | 3 files |
| Phase 18 P06 | ~15min | 2 tasks | 1 files |
| Phase 18 P07 | ~30min | 2 tasks | 3 files |
| Phase 18 P08 | 3min | 3 tasks | 4 files |

## Accumulated Context

### Decisions

- The owner accepted one project-authored standard libdragon ROM under one additive profile. The prepared IPL3 entry and production guest loader are the boot boundary. The existing ABI, registered profile identities and result meanings remain stable. See the [accepted scope rationale](research/v1.4-fanout/SYNTHESIS.md).
- Record the independently expected output, completion event and case inventory before guest execution. Phase 16 sends the exact built ROM through the production supervisor after provenance, build-input rights and generated-ROM composition checks; an admission/boot refusal before guest progress is valid first-attempt evidence, not a guest pass. Phase 17 follows the first outcome with the production IPL3/ELF route. Any CPU/OS changes follow a reached refusal.
- GATE-07 reconciled five carry-ins, each with a named owning plan scope. They cover one live state-export documentation correction, the 29-ID digest sweep, fresh changed-path sanitizer evidence, R-1/R-2 claim limits and accurate new descriptor policy strings. State-27 runner export implementation and the bulk dated-text sweep remain outside scope. See the [carry-in ledger](ROADMAP.md#carry-in-reconciliation).
- Default to a local guest artifact lane. A hosted guest lane requires documented authorization for the exact artifact and its contents. Apply the [local-first CI rule](AUTONOMY.md#2-verification-and-ci), including Linux `act`, cheap entry checks and the 750-second cold hosted macOS gate.
- Phase 10–12 and Phase 13–15 archives are fixed at [v1.2 phase records](milestones/v1.2-phases/) and [v1.3 phase records](milestones/v1.3-phases/). Older compatibility, evidence and permission decisions are in [PROJECT.md](PROJECT.md), the [state history](milestones/v1.2-STATE-HISTORY.md) and the archived phase records. Previous oracle pin approvals were scope-bound and confer no v1.4 authority.
- [Phase 16]: Use the official GPLv3 toolchain package only for private local host-tool qualification and the approved Phase 16 local lane.
- [Phase 16]: Use pinned root-Unlicense boot sources with a sanitized fontless loader; exclude the mixed glyph content and stock generated IPL3/header.
- [Phase 16]: FFC permits application embedding when the font is not offered as a download, but still prohibits adapting the derived boot glyph table without written author permission; keep the font-free route for local builds.
- [Phase 16]: GPL-2.0-or-later permits private local execution of `n64tool` only with a project `ipl3.h` placeholder containing no IPL3 payload and the verified custom `N64_ROM_HEADER`; do not distribute the SDK source/tool or use stock/default IPL3 bytes.
- [Phase 16]: Implement the project-owned N64_ROM_HEADER route in Plan 03 and review exact generated IPL3/ROM composition before use.
- [Phase 16]: Use the independent hand calculation 3 multiplied by 7 and its exact ASCII transcript as the guest expectation.
- [Phase 16]: Require the code-13 linked completion BREAK after the declared custom font-free IPL3 and ELF handoff, with distinct initialization and assertion failure codes.
- [Phase 16]: Require a nonempty N64_ROM_HEADER while retaining the pinned n64.mk compressed-ELF recipe.
- [Phase 17]: Require the caller's expected contract to pin every fixed pre-completion boot milestone value; keep execution ticks observational.
- [Phase 17]: Preserve the sealed 0x488-byte stage 2 DMA span, including its first eight TOC0 bytes and exact 4 MiB RDRAM boundary.
- [Phase 17]: Keep the authored BREAK operand code 13 distinct from architectural MIPS ExcCode 9; completion requires the paired exception/state evidence and the exact fetched instruction word `000d000d`.
- [Phase 17]: Keep first_failure additive and local to the unreleased Phase 17 v1 protocol; preserve existing v1 verdict/status meanings and the t64.result v1/v2 and core v2 ABI.
- [Phase 17]: Preserve the documented historical P-PRIVATE-PATH findings without rewriting history. Current-tree scan is clean; nine old absolute workspace links remain in history. No credentials, email, or ROM payload was found.
- [Phase 17]: Use the exact local executable paths and corrected hashes in the additive binary rebind section of the Plan 07 receipt; the original mismatched values remain recorded there.
- [Phase 17]: Plan 08's invocation rejected duplicate `--real` and `--real-run-v1` mode flags before child launch. Plan 09 passed its independent review and retained 29-profile continuity. The owner then authorized one separately planned corrected local invocation in Plan 10 (`attempt-02`), removing the redundant `--real`; it was refused before child launch. That one-run ceiling was later superseded by the owner's standing authorization for repeated bounded local attempts within the same approved rights scope and artifact/profile/input bounds, without per-run approval.
- [Phase 17]: Plan 11 independently passed evidence-integrity review but confirmed no guest execution; Phase 17 stays in progress and Phase 18 stays gated. Plan 12 records a source-checked corrected argv with the fixture ID, ROM digest, and exact input binding, without `--capture-out`, and requires the established one-use intent field names before launch.
- [Phase 17]: Plan 12 attempt-03 launched the guest: host ok, guest fail at stage2-dma-mismatch (tick 528973), reached prepared IPL3 entry and first IPL3 retire, no transcript or completion. All four Phase 17 requirements stay partial/open; Phase 18 stays gated.
- [Phase 17]: Plan 12 recorded exactly one invocation and did not retry; independent review of the attempt-03 receipt is required before any requirement or phase status changes.
- [Phase 17]: The attempt-03 stage2-dma-mismatch is an observer-harness defect: the DRAM write-step compares the raw KSEG0 value without the 24-bit PI mask, and the PI_ISSUE trace precedes the length-write BUS_WRITE32 so pi_write_step never reaches 3 at PI_ISSUE.
- [Phase 17]: Plan 13 next_step is observer-correction; the PI device model and guest/IPL3 writes are correct; BOOT-05 stays blocked and Phase 18 stays gated.
- [Phase 17]: Plan 14 corrected the observer stage-2 DMA detection: the DRAM write is masked with 0x00ffffff and the PI step machine follows the real DRAM->CART->PI_ISSUE->LENGTH order; the synthetic regression failed first (checks 6,7,9) and passes after (12/12). BOOT-05 stays blocked and Phase 18 stays gated.
- [Phase 17]: Plan 15 attempt-04 launched the guest: host ok, guest fail at a stage2-dma-mismatch on the PI completion validation (tick 529554); the corrected observer accepted the masked DRAM, CART, PI_ISSUE, and length register 0x487.
- [Phase 17]: T64_REAL_KEEP_WORKSET=1 preserved the child report and capture, so the standalone t64-result-check real-run returned ok (exit 0) where attempt 03's envelope-only recheck returned R-V1-INVALID.
- [Phase 17]: Plan 15 marked no Phase 17 requirement complete; the remaining PI-completion sub-condition (step state vs transferred-RDRAM digest) is left to a further gap-closure plan, BOOT-05 stays blocked, and Phase 18 stays gated.
- [Phase 17]: A first supervisor call was refused before launch for a mistyped profile token; the refusal is preserved as build/phase17/attempt-04/prelaunch-refusal.result.json and the one candidate launch used the validated intent argv.
- [Phase 17]: Plan 16 instrumented the PI-completion validation; attempt 05 isolated sub_reason step-state (observed step 0, expected 4) while the transferred-RDRAM digest matched the sealed 8fb676da pin.
- [Phase 17]: The additive first_failure.dma keys are allowed-but-optional; the legacy three-key object still parses and the preserved attempt-04 workset rechecks ok with the reconstructed preserved checker b5527f0c.
- [Phase 17]: No Phase 17 requirement is marked complete; BOOT-05 stays blocked and Phase 18 stays gated. The next plan must investigate why pi_write_step is 0 at PI_COMPLETE.
- [Phase 17]: Plan 17 captured the ordered PI step-event log and classified the step-state mismatch as other-step-machine-defect: the scheduler PI completion dispatch record (kind 1 == PI_ISSUE) resets the observer step from 4 to 0 before PI_COMPLETE.
- [Phase 17]: The trace log is additive and allowed-but-optional; the legacy three-key dma object still parses and the transferred-RDRAM digest still equals the sealed 8fb676da pin.
- [Phase 17]: No Phase 17 requirement is marked complete; BOOT-05 stays blocked and Phase 18 stays gated; the fix is deferred to plan 17-18.
- [Phase 17]: Classify a post-issue kind-1 PI record as the scheduler completion dispatch: leave pi_write_step unchanged and log a non-resetting 'd' entry (from == to).
- [Phase 17]: Derive the stage-2 DMA completion milestone from latched machine state (masked DRAM, cart, length) at PI_COMPLETE; pi_write_step remains a diagnostic and the issue-order gate, and the transferred-RDRAM digest check is unchanged.
- [Phase 17]: Runner-only fix: no core/, profile, sealed-pin, serializer, or spec change. No Phase 17 requirement is marked complete; BOOT-05 stays blocked and Phase 18 stays gated.
- [Phase 17]: Attempt 07 confirmed the 17-18 observer fix: the scheduler completion dispatch is a non-resetting 'd' entry (4>4) and PI_COMPLETE is evaluated at step 4, so the stage-2 DMA completion passes.
- [Phase 17]: The guest reached stage2-entry at 0x803ffb78 and issued the ELF-load DMA sequence, but hit the 600,000-tick guest bound in the stage-2 loader (PC 0x803ff918, opcode 00801025); honest verdict is guest timeout (guest-bound), not a pass.
- [Phase 17]: No requirement marked complete: BOOT-05 stays blocked, RUN-09 and CORE-08 keep their prior status, and Phase 18 stays gated; the new condition routes to further gap closure, not a replay.
- [Phase 17]: Plan 17-20 adds a non-pass-eligible diagnostic mode: a longer nonqualifying bound (up to 4000000) is accepted only with allow_longer_nonqualifying_bound; the sealed 600000 qualifying path and wire format are unchanged.
- [Phase 17]: Attempt 08 (diagnostic, bound 2000000) measured an early hard stop, not a bound stall: the guest reached stage3-entry address 0xb0001040 at tick 1114649 and the core reported unsupported-execution (opcode 3c03a480); stopped at 1114655 ticks, 885345 short of the bound, no completion.
- [Phase 17]: Re-pinning the qualifying bound alone cannot produce a completion; the next gap is executing at 0xb0001040. No requirement marked complete; Phase 18 stays gated.
- [Phase 17]: core_stop is recorded from t64_machine_cpu_stop_detail and the stop reason/tick, absent on the UINT32_MAX sentinel so the reason-name table is never indexed out of range
- [Phase 17]: observer-error is emitted only for observer->invalid; a genuine core stop keeps its guest-bound/unsupported/break mapping
- [Phase 17]: the relocated decompress-call PC 0x803fff14 is derived from the existing pins (stage2-entry 0x803ffb78 plus the 0x10001150->0xb00014ec link delta)
- [Phase 17]: Attempt 09 resolved the stage3 stop: the real terminal stop is the core refusing the PIF-window store sw $v1,0x7fc($v0) at physical 0x1fc007fc (cpu-unsupported pc 0xb0001058 opcode ac4307fc), not an observer defect or a cartridge-read refusal; embedded-elf-load and stage3-entry were reached and core_stop agrees with first_failure.
- [Phase 17]: Plan 17-21 is superseded by attempt-09: the bound re-pin cannot yield a completion because the guest hard-stops at the PIF store; the next step is a later core-touching PIF-RAM plan gated by profile id+hash (CORE-08 first-observed-refusal trigger). No requirement marked complete.
- [Phase 17]: Plan 17-24 modeled the 64-byte PIF RAM window for ntsc-cart-4m-libdragon-fontfree-v1, gated by profile id+hash (not the shared 14/22/27 tuple), backed by si.pif_ram with no PIF bus action; candidate-path coverage moved to an unpinned test because test_phase17_admission.c is sealed by its independent review; 29-profile sweep differences 0. No requirement marked complete.
- [Phase 17]: Plan 17-25 diagnostic attempt-10: the 17-24 PIF RAM window removed the tick-1114655 stop; the guest reached tick 1116477 and hard-stopped on the SP_RD_LEN store at 0xa4040008 (T64_STATUS_BUS_DEVICE_REFUSED, offset 0x08), with SP_DMA_FULL read 0 before and after. The next CORE-08 plan must discriminate queue occupancy vs descriptor span vs RSP admission.
- [Phase 17]: Plan 17-25's plan body mistranscribes the reviewed ROM SHA-256 (…afef202196… vs sealed …afef602196…). The first supervisor call was refused before launch, preserved as a non-candidate refusal, and the single candidate launch used the sealed pin. No sealed artifact changed.
- [Phase 18]: Additive 3,125,000-tick long-form qualifying contract accepted and proven by one local guest pass; sealed 600,000 path and Phase 16/17 fixtures unchanged.
- [Phase 18]: All eight QUAL-01 classes are exercised by named controls and none yields a pass; the v1 supervisor lifecycle matrix is bound as manual evidence with `gate_registered: false`, not as gate coverage.
- [Phase 18]: A supervisor-level deterministic guest-bound timeout now exists (`T64_PHASE17_TEST_CHILD_MODE=guest-bound`), classified `timeout` with `guest_ticks == guest_bound` and no completion.
- [Phase 18]: The plain native supervisor lane required an unconditional `t64_real_run_v1.h` include to build the 18-01 long-form row-cap reference; fixed without touching sealed Phase 16/17 files.
- [Phase 18]: The strict sweep now accepts an additive `--portable-out PATH` only with `--portable-from`; the default `docs/evidence/phase16-prior-sweep.json` is unchanged for existing callers.
- [Phase 18]: The before continuity sweep from the fixed Phase 15 base `00fd12e…` to the Phase 18 base `c07a452…` observed all 29 roster IDs with 0 changed old profiles and 0 differences; the portable receipt is `docs/evidence/phase18-before-sweep.json`.
- [Phase 18]: The portable rebuild honours the strict receipt's recorded head-registry policy, so the 30-ID superset head publishes with the exact 29-ID comparison; QUAL-02 stays open pending the after sweep and sanitizer evidence.
- [Phase 18]: The wave-2 review independently rebuilt the exact committed-tree lanes and re-read fresh outer reports; it found all eight QUAL-01 classes non-pass, the guest-bound timeout confirmed, the before sweep 29/0/0 with intact Phase 16/17 receipts, and the sanitizer subset 13/13 with a working detection control. Verdict: PASS.
- [Phase 18]: The receipt validator defines the EVID-01 field set (no SPEC enumerates it) and reads the preserved contract/preflight/attempt-12 digests instead of trusting the receipt.
- [Phase 18]: v14 is validated by scripts/check-claims.sh and repo.claim-wording; it is deliberately not added to check-claim-wording.py RECORDS because that guard's sentence is the Phase 13-15 RSP-microcode wording. Reversal: a future guest wording mode.
- [Phase 18]: State-27 runner export/import is documented as parser-accepts / branch-exists / real-runner-unreachable and core-level only; no runner support implemented or removed.
- [Phase 18]: The v14 build_id is the qualifying-run core build sha and the oracle revision is the fixtures/phase18/contract.json sha; R-1 and R-2 are carried on both docs/claims/v14.md and docs/profile-limits.md with the v13 block preserved.

### Pending Todos

- Plan 17 attempt 06 completed one candidate invocation with the instrumented observer and `T64_REAL_KEEP_WORKSET=1`. Host status was ok and the guest verdict was fail at a stage2-dma-mismatch (tick 529554) with step 0. The ordered step-event log shows the clean register order `0>1, 1>2, 2>3, 3>4` and then a second `i`-shaped record `4>0` at the completion tick, classified deterministically as `other-step-machine-defect`. The transferred digest still equals the sealed `8fb676da…` pin. The preserved workset yielded a valid standalone strict recheck (ok, exit 0). No transcript, ELF handoff, or completion was observed. The fix is deferred to plan 17-18; BOOT-05 stays blocked and Phase 18 stays gated.

### Standing Gates

- D2 keeps public upstream diagnostic CI/results blocked. D4 preserves the existing copy allowlist. D5 blocks VID-04 pending oracle authority and the per-file `parallel-rdp` rights audit. No v1.4 oracle rebind is authorized.
- D6 defaults to no tag or release. D7 blocks branding and store listings. D8 blocks a private commercial-ROM lane. The physical-console, protected-content, PII and paid-service stops still apply. See [decision gates](ROADMAP.md#decision-gates).
- Use audited pinned inputs. Third-party N64 repositories are never cloned. If the exact guest route cannot clear provenance or rights, stop that candidate and batch the unresolved owner decision.

## Deferred Items

| Item | Disposition |
|------|-------------|
| State-27 runner export | Outside v1.4 implementation scope. Correct the live documentation only. |
| Oracle work, private commercial-ROM lane and physical measurements | Subject to standing gates. |
| Phase 12 controller checklist and prior judgment-tier items | Non-blocking owner-attested items. Retained with the [Phase 12 qualification evidence](../docs/evidence/phase12-qualification.md). |
| Other audit carry-ins and future profiles | See the [carry-in ledger](ROADMAP.md#carry-in-reconciliation) and [rolling roadmap](ROADMAP.md#rolling-roadmap-refreshed-2026-12-04). |

## Session Continuity

Last session: 2026-12-10T22:02:58.556Z
Stopped at: Completed 18-08-PLAN.md
Resume file: None

## Operator Next Steps

**Pushed and clean as of 2026-12-10.** `origin/main` = `15379e6`. PII scans (tree/history/range) are
0. The build tree was rebuilt after an accidental deletion and every artifact is hash-verified.
Gate now enumerates 454 tests and is fully green: 454/454 pass, `sh scripts/gate.sh` PASS.

### Ordered next steps to close v1.4

1. ~~**Fix the four gate failures.**~~ **Done (2026-12-10).** `repo.rsp-no-hle` refreshed the seven
   Phase 17 bus/SP body pins and registered `phase17_zero_read_transfer` (plus nine mutation
   controls); `repo.si-membership-sites` regenerated with the `is_phase17_profile` row;
   `harness.phase09-qualification` now reads the conditional `list(APPEND T64_RUNNER_BUILD_INPUTS)`
   block; `harness.audio-qualification` drops the `T64_ENABLE_PHASE17_LOCAL` guarded includes the
   gcc13 closure never defines. Full gate green (454/454).
2. ~~**Run attempt 12** (plan 17-28).~~ **Done (2026-12-10): the guest completed.** The exact
   libdragon guest booted through IPL3, stage 2, stage 3, the embedded ELF load and `elf-entry`,
   printed `tendies64 libdragon 21\n` (23 bytes, expected digest), and reached the contract
   completion break (code 13) at tick 1,124,127, retired 1,124,020. The former `SP_RD_LEN` stop at
   1,116,477 was passed. Evidence: `docs/evidence/phase17-attempt-12.json` and `-status.md`
   (commit `91c9ba5`). This is a **diagnostic** completion, not a qualifying pass: it used the
   2,000,000-tick diagnostic ceiling, so `qualifying` is false and `phase17_pass_claim` is false.
3. **Decide the bound (still open, not a phase gap).** The sealed 600,000-tick qualifying bound is
   below the measured completion tick (1,124,127). This is an OWNER decision and does not block
   Phase 17, which the verifier confirmed on the requirement text. Memo:
   `.planning/decisions/2026-12-10-owner-decisions.md` (recommendation: keep 600,000 as the
   interactive bound and add a long-form bound fixed from a stated latency target before any
   qualifying run).
4. ~~**Verify Phase 17.**~~ **Done (2026-12-10): passed 4/4.** `17-VERIFICATION.md` re-verified
   against BOOT-05, RUN-08, RUN-09 and CORE-08 with attempt-12 evidence; no gaps. All four
   requirements marked complete in REQUIREMENTS.md and the roadmap.
5. **Then hand Phase 18 + milestone closeout to autonomous:** `/clear` then
   `/gsd-autonomous --from 18`. Do NOT launch autonomous at Phase 17 — it would replan a phase that
   already has 28 plans (cap is 15).

### Strategic question to decide before Phase 18
The authored Phase 16/17 guest is ISViewer text only and can never show video. The repo's visible
path is the Phase 12 title fixture (`build/host-sdl/t64h_sdl --rom build/fixtures/phase12-title-s32k.z64`).
Decide deliberately whether v1.5 is "visible output" rather than letting it happen by default.
See `.planning/research/emulator-lessons.md`.

**Owner decision memos (2026-12-10):** `.planning/decisions/2026-12-10-owner-decisions.md`
covers the qualifying-bound re-pin, the v1.5 visible-output scope, and the libfuturo adapter
timing. These are decisions, not yet made.

**Plan-cap rule.** Phase 17 is at 28 plans against a 15-plan cap with no recorded exception.
Plan 17-28 is the last per-attempt plan: run attempt 12 and any immediate follow-ups in one
bounded session under the standing local-run authorization, and record one outcome per attempt
instead of a new plan. Any future phase that exceeds the cap needs an explicit recorded exception
here, not a silent overrun.

### Standing constraints
BOOT-05 stays blocked until observed and independently verified. Phase 18 stays gated. Attempts
01-11 worksets are unrecoverable (receipts survive). No tag, no release (D6).
