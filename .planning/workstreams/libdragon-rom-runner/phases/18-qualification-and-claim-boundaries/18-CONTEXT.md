# Phase 18: Qualification and Claim Boundaries - Context

**Gathered:** 2026-12-10
**Status:** Ready for planning

<domain>
## Phase Boundary

Qualify and bound the v1.4 libdragon guest result: exercise every outcome class as a distinct non-pass, bind a complete portable receipt to the exact artifact, build, profile, contract and runner, repeat the 29-profile continuity sweep before and after, obtain fresh changed-path ASan/UBSan evidence, run cheap entry checks and the local Linux `act` preflight before hosted CI, keep the cold macOS gate within 750 seconds, and correct the active claims and profile limits (R-1, R-2, new profile behavior, state-27 wording). The guest lane stays local-only; hosted regression jobs are separately identified evidence. This is not new guest support, hardware accuracy, broad compatibility, visible video output, or a release/tag.

</domain>

<decisions>
## Implementation Decisions

### Qualifying bound and claim stance
- Keep the sealed 600,000-tick interactive cap and its three sealed files unchanged; add a separate Phase 18 long-form qualifying contract at 3,125,000 ticks, derived from a stated 50 ms model guest-time target (62.5 MHz RSP cycle, 16 ns per tick), then make one qualifying guest run. — **Reversibility:** costly — the new sealed contract and receipt become the claim's identity, and changing the number later requires a new contract, a new run and a re-review; the existing sealed hashes are deliberately left untouched.
- The long-form contract lives in new `fixtures/phase18/` files and new runner constants/branches; do not edit `fixtures/phase16/contract.json`, `fixtures/phase16/run-binding.json`, `fixtures/phase17/run-binding.json` or `run-binding.sha256`. — **Reversibility:** costly — editing those files breaks the sealed hashes ac00a0de, c855ddb2 and dbcc7f23 and supersedes every attempt receipt that records them.
- The claim states a qualifying pass only under the long-form 3,125,000-tick contract; it also states that the artifact does not meet the 600,000-tick interactive cap, which remains a runner capability limit. — **Reversibility:** costly — a public claim is a contract with readers; withdrawing or narrowing it needs a correction and re-review.
- The 50 ms target is pre-registered in the Phase 18 contract before the qualifying run; the run is not used to choose or adjust it. — **Reversibility:** one-way — the memo's tuning risk is that a bound fitted to the observed completion cannot support the claim; pre-registration is the evidence that it was not.

### Evidence receipt and case inventory
- Write a new schema-checked portable receipt `docs/evidence/phase18-qualification.json` (plus a status note) that binds ROM/IPL3, authored source revision, SDK/toolchain (including `fixtures/phase16/sdk-lock.json` and the package digest), build recipe, profile/descriptor, pre-run expected contract, runner build, exact argv and mode selectors, guest bound, canonical observations, the complete case inventory and actual hosted run IDs.
- Record the exact supervisor argv, mode selectors and relevant environment in the receipt; prose commands are not a binding.
- Build the Phase 18 case inventory before any qualifying run; `fixtures/phase16/contract.json` explicitly excludes Phase 18 qualification controls, so do not reuse its two-case inventory as the Phase 18 inventory.
- Keep the guest lane local-only. Identify hosted regression jobs by their actual run IDs as separate evidence; do not present them as guest execution.

### Negative controls (QUAL-01)
- Map all eight classes to named exercised controls and record each control's exact command and outcome: guest failure, wrong output, missing output or completion, deterministic guest-tick timeout, admission or execution refusal, output overflow, malformed report, and process/wall-time harness failure.
- Add a v1 supervisor-level guest-bound timeout control; the existing timeout control is parser-level only.
- Register the production v1 supervisor admission/lifecycle controls or bind them explicitly as manual evidence with archived outputs and exact commands; do not claim gate coverage that does not exist.
- Every exercised control must reach its intended class and none may yield a pass.

### Continuity, sanitizers and CI (QUAL-02)
- Run a before sweep at the Phase 18 base and an after sweep at close over all 29 registered profile IDs; record portable receipts showing 29 legacy profiles and zero changed old-profile identities or digests.
- Obtain fresh ASan/UBSan evidence for the changed core/admission/parser/runner paths on a named changed-path subset and lane; record exact CTest names, counts, flags and measured cost. Do not present the historically full sanitizer cost as the plan.
- Run cheap actual-entry checks and `scripts/preflight.sh` (including the local Linux `act` preflight) before hosted CI; Docker absence is a recorded SKIP, not a pass.
- Measure the cold macOS gate on the final head after the final push and keep it at or below 750 seconds; if measured cost exceeds the gate, narrow or move eligible work before push while retaining every required control.
- At close, audit final HEAD, confirm main is green and triage open PRs.

### Claims and documentation corrections (CLAIM-01)
- Add R-1 to the active claims and `docs/profile-limits.md`: the Phase 10 composite guest draws no pixels on the si-v3 family, and the v27 differential compares audio/save bytes only after the first video packet.
- Add R-2 to `docs/profile-limits.md` (and keep it in the claims): triangle evidence covers the edge-only flat opcode `0x08` only, with no Z, texture or shaded case, within the stated tolerance, and is not hardware-qualified.
- Add a `ntsc-cart-4m-libdragon-fontfree-v1` section to `docs/profile-limits.md` naming its actual behavior: prepared IPL3 entry `0xffffffffa4000040`, guest-executed font-free IPL3 and embedded-ELF load, ISViewer text only (no video, no audio), 4 MiB, no save device, local-only, and the long-form qualifying bound.
- Correct the state-27 wording to the code's actual reachability: the runner's option parser accepts the v3 token and `state_request_admitted` has a `(27, v3)` branch, but `runner/t64_real_fixture.c` admits no si-v3 profile, so the path is unreachable in the real runner; state-27 export/import is core-level only. Do not implement or remove runner support.
- Add a new `docs/claims/v14.md` claim block for the exact artifact/ROM/profile/build/evidence tier. The v14 block is validated by `scripts/check-claims.sh` (`gov.claims.repo`) and the existing `repo.claim-wording` check continues to pass unchanged; it is deliberately NOT added to `scripts/check-claim-wording.py` RECORDS because that guard's hard-coded required sentence is the Phase 13-15 RSP-microcode wording and would fail a libdragon guest. Reversal: add v14 to RECORDS only if a guest wording mode is added later. Keep reserved words out and do not imply hardware accuracy, broad compatibility or visible output.
- Resolve the stale `docs/evidence/phase17-attempt-12-status.md` 'BOOT-05 stays blocked' and 'Phase 18 stays gated' sentences against the verified Phase 17 status, preserving the historical record and pointing to the governing verification.

### Decided autonomously
- [Receipt] Q: 'Extend the attempt-12 receipt or write a new Phase 18 receipt?' → Selected: 'Write a new `docs/evidence/phase18-qualification.json` that references attempt 12 and the qualifying run.' — Adding a new evidence file is reversible; no published contract or sealed identity changes.
- [Controls] Q: 'Where should new negative controls live?' → Selected: 'Extend the existing runner/core control harnesses and register or bind them explicitly; add no new dependency.' — Test-file layout is local and cheap to change.
- [Sweep] Q: 'Reuse the Phase 17 sweep receipt or rerun?' → Selected: 'Rerun before and after over the 29 registered IDs.' — A rerun only adds evidence and leaves prior receipts intact.
- [Hosted evidence] Q: 'Should the guest run on hosted CI?' → Selected: 'No; keep the local-only lane and use hosted regression job IDs as separate evidence.' — This follows the existing rights/local-only decision and changes no artifact.
- [Claim location] Q: 'Correct `docs/claims/v13.md` in place or add `docs/claims/v14.md`?' → Selected: 'Add `docs/claims/v14.md` for the new artifact and correct the live limits in `docs/profile-limits.md`; preserve the v1.3 block.' — New docs are additive and reversible.
- [Bound arithmetic] Q: 'Which clock converts ticks to guest time?' → Selected: '62.5 MHz model RSP cycle (16 ns per tick), as the code and prior evidence state.' — Correcting arithmetic before writing changes no artifact.

### Claude's Discretion
- Exact plan slicing, control naming, receipt schema field names, sanitizer subset composition and hosted-job selection, within the plan caps and evidence rules.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `runner/t64_real_run_v1.c` / `.h`: qualifying and diagnostic bounds (`GUEST_TICKS`, `GUEST_TICKS_LONG_CAP`), strict parser and pass invariants.
- `runner/t64_phase17_observe.c`: sealed expected contract and the `t64_phase17_expected_init_diagnostic` pattern for a bound-only variant.
- `runner/t64_supervisor.c`, `runner/t64_real.c`, `runner/t64_real_fixture.c`: supervisor admission, profile pairing and exact fixture registry.
- `runner/t64_result_check.c` and `runner/tests/test_real_run_v1.c`: standalone checker and parser/control matrix.
- `runner/tests/test_phase17_controls.py`: production v1 supervisor admission and lifecycle controls (manual today).
- `tests/controls/matrix.tsv`, `runner/tests/test_classify.c`, `runner/tests/test_real_controls.c`: synthetic and real-core outcome matrix.
- `scripts/digest-sweep.py`, `scripts/preflight.sh`, `scripts/expect-sanitizer.sh`, `CMakePresets.json` (`gate`, `asan`): sweep, preflight, sanitizer and gate seams.
- `fixtures/phase16/manifest.json`, `contract.json`, `sdk-lock.json`, `fixtures/phase17/run-binding.json`: exact source, toolchain, recipe, contract and profile identities.
- `docs/evidence/phase17-attempt-12.json`, `phase17-prior-sweep.json`: portable receipt and sweep patterns.

### Established Patterns
- Additive profiles and contracts; preserve registered identities and sealed hashes.
- Expected values committed before the run; emulator-observed values labelled regression pins.
- Guest verdict, guest progress and host/runner status kept separate; non-qualifying bounds can never pass.
- Portable evidence records avoid private paths; raw captures stay local and ignored.
- Cheap consistency checks and local Linux `act` precede hosted CI; the cold macOS gate is bounded.

### Integration Points
- New `fixtures/phase18/` contract and binding to the existing runner bound and expected-init seams.
- Phase 18 receipt to the existing manifest, sdk-lock, run-binding and attempt-12 artifacts.
- New claim block to `scripts/check-claim-wording.py` and `scripts/check-claims.sh`.
- Profile-limits and state-container corrections to the live documentation surface.

</code_context>

<specifics>
## Specific Ideas

The owner chose the additive long-form bound on 2026-12-10: keep the sealed 600,000-tick interactive cap untouched and add a separate 3,125,000-tick qualifying contract derived from a 50 ms guest-time target. The measured completion is 1,124,127 ticks (17.99 ms); 3,125,000 ticks is 2.78x that, leaving 32 ms of headroom. The existing long cap is 4,000,000 ticks, so no cap change is needed.

Use these project records: `.planning/ROADMAP.md` Phase 18 and the carry-in ledger; `.planning/REQUIREMENTS.md` EVID-01/QUAL-01/QUAL-02/CLAIM-01; `.planning/decisions/2026-12-10-owner-decisions.md`; `.planning/phases/17-exact-rom-boot-and-bounded-result/17-VERIFICATION.md`; `docs/evidence/phase17-attempt-12.json`; `docs/evidence/phase17-prior-sweep.json`; `fixtures/phase16/manifest.json`, `contract.json`, `sdk-lock.json`; `fixtures/phase17/run-binding.json`; `docs/spec/real-run-protocol.md`; `docs/spec/state-container.md`; `docs/claims/v13.md`; `docs/profile-limits.md`; `docs/ci-reviews/LOG.md`.

</specifics>

<deferred>
## Deferred Ideas

Runner state-27 export/import implementation, hosted guest execution, hardware-accuracy or broad-compatibility claims, visible-video output, v1.5 scope, LibFuturo adapter work, performance optimisation, D2/D5/D6/D8 owner decisions, and the bulk dated-text cleanup remain outside this phase.

</deferred>
