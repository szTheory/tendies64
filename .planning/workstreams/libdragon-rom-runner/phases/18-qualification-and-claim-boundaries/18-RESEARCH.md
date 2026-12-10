# Phase 18: Qualification and Claim Boundaries - Research

**Researched:** 2026-12-10
**Domain:** Evidence qualification for a C N64 emulator (runner bounds, negative-control taxonomy, profile continuity, sanitizers, claims)
**Confidence:** HIGH for code and file facts; MEDIUM for CI/cost behavior (depends on a future hosted run)

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions
- Keep the sealed 600,000-tick interactive cap and its three sealed files unchanged; add a separate Phase 18 long-form qualifying contract at 3,125,000 ticks, derived from a stated 50 ms model guest-time target (62.5 MHz RSP cycle, 16 ns per tick), then make one qualifying guest run. — **Reversibility:** costly — the new sealed contract and receipt become the claim's identity, and changing the number later requires a new contract, a new run and a re-review; the existing sealed hashes are deliberately left untouched.
- The long-form contract lives in new `fixtures/phase18/` files and new runner constants/branches; do not edit `fixtures/phase16/contract.json`, `fixtures/phase16/run-binding.json`, `fixtures/phase17/run-binding.json` or `run-binding.sha256`. — **Reversibility:** costly — editing those files breaks the sealed hashes ac00a0de, c855ddb2 and dbcc7f23 and supersedes every attempt receipt that records them.
- The claim states a qualifying pass only under the long-form 3,125,000-tick contract; it also states that the artifact does not meet the 600,000-tick interactive cap, which remains a runner capability limit. — **Reversibility:** costly — a public claim is a contract with readers; withdrawing or narrowing it needs a correction and re-review.
- The 50 ms target is pre-registered in the Phase 18 contract before the qualifying run; the run is not used to choose or adjust it. — **Reversibility:** one-way — the memo's tuning risk is that a bound fitted to the observed completion cannot support the claim; pre-registration is the evidence that it was not.

### Evidence receipt and case inventory (locked)
- Write a new schema-checked portable receipt `docs/evidence/phase18-qualification.json` (plus a status note) that binds ROM/IPL3, authored source revision, SDK/toolchain (including `fixtures/phase16/sdk-lock.json` and the package digest), build recipe, profile/descriptor, pre-run expected contract, runner build, exact argv and mode selectors, guest bound, canonical observations, the complete case inventory and actual hosted run IDs.
- Record the exact supervisor argv, mode selectors and relevant environment in the receipt; prose commands are not a binding.
- Build the Phase 18 case inventory before any qualifying run; `fixtures/phase16/contract.json` explicitly excludes Phase 18 qualification controls, so do not reuse its two-case inventory as the Phase 18 inventory.
- Keep the guest lane local-only. Identify hosted regression jobs by their actual run IDs as separate evidence; do not present them as guest execution.

### Negative controls (QUAL-01) (locked)
- Map all eight classes to named exercised controls and record each control's exact command and outcome: guest failure, wrong output, missing output or completion, deterministic guest-tick timeout, admission or execution refusal, output overflow, malformed report, and process/wall-time harness failure.
- Add a v1 supervisor-level guest-bound timeout control; the existing timeout control is parser-level only.
- Register the production v1 supervisor admission/lifecycle controls or bind them explicitly as manual evidence with archived outputs and exact commands; do not claim gate coverage that does not exist.
- Every exercised control must reach its intended class and none may yield a pass.

### Continuity, sanitizers and CI (QUAL-02) (locked)
- Run a before sweep at the Phase 18 base and an after sweep at close over all 29 registered profile IDs; record portable receipts showing 29 legacy profiles and zero changed old-profile identities or digests.
- Obtain fresh ASan/UBSan evidence for the changed core/admission/parser/runner paths on a named changed-path subset and lane; record exact CTest names, counts, flags and measured cost. Do not present the historically full sanitizer cost as the plan.
- Run cheap actual-entry checks and `scripts/preflight.sh` (including the local Linux `act` preflight) before hosted CI; Docker absence is a recorded SKIP, not a pass.
- Measure the cold macOS gate on the final head after the final push and keep it at or below 750 seconds; if measured cost exceeds the gate, narrow or move eligible work before push while retaining every required control.
- At close, audit final HEAD, confirm main is green and triage open PRs.

### Claims and documentation corrections (CLAIM-01) (locked)
- Add R-1 to the active claims and `docs/profile-limits.md`: the Phase 10 composite guest draws no pixels on the si-v3 family, and the v27 differential compares audio/save bytes only after the first video packet.
- Add R-2 to `docs/profile-limits.md` (and keep it in the claims): triangle evidence covers the edge-only flat opcode `0x08` only, with no Z, texture or shaded case, within the stated tolerance, and is not hardware-qualified.
- Add a `ntsc-cart-4m-libdragon-fontfree-v1` section to `docs/profile-limits.md` naming its actual behavior: prepared IPL3 entry `0xffffffffa4000040`, guest-executed font-free IPL3 and embedded-ELF load, ISViewer text only (no video, no audio), 4 MiB, no save device, local-only, and the long-form qualifying bound.
- Correct the state-27 wording to the code's actual reachability: the runner's option parser accepts the v3 token and `state_request_admitted` has a `(27, v3)` branch, but `runner/t64_real_fixture.c` admits no si-v3 profile, so the path is unreachable in the real runner; state-27 export/import is core-level only. Do not implement or remove runner support.
- Add a new `docs/claims/v14.md` claim block for the exact artifact/ROM/profile/build/evidence tier. It is validated by `scripts/check-claims.sh`, which scans every Markdown claim block, and is deliberately NOT added to `scripts/check-claim-wording.py` RECORDS because that guard's hard-coded required sentence is the Phase 13-15 RSP-microcode wording; keep reserved words out and do not imply hardware accuracy, broad compatibility or visible output.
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

### Deferred Ideas (OUT OF SCOPE)
Runner state-27 export/import implementation, hosted guest execution, hardware-accuracy or broad-compatibility claims, visible-video output, v1.5 scope, LibFuturo adapter work, performance optimisation, D2/D5/D6/D8 owner decisions, and the bulk dated-text cleanup remain outside this phase.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description (REQUIREMENTS.md) | Research Support |
|----|-------------------------------|------------------|
| EVID-01 | The result record binds the exact ROM, source revision, toolchain/build, machine profile, expected-result contract, and runner build; expected values are recorded independently before the first emulator run. | Receipt field map below grounded in `fixtures/phase16/run-binding.json`, `fixtures/phase16/sdk-lock.json`, `fixtures/phase17/run-binding.json`, `runner/t64_phase17_observe.c`, and the new `fixtures/phase18/contract.json`; checker recommendation `scripts/check-phase18-receipt.py`. |
| QUAL-01 | Negative controls prove that wrong expected output, missing completion, guest timeout, refusal, and harness failure cannot produce a pass or be conflated with one another. | Eight-class control map below; existing controls in `runner/tests/test_phase17_controls.py`, `runner/tests/test_real_run_v1.c`, `runner/tests/test_real_controls.c`, `runner/tests/test_classify.c`, `tests/controls/matrix.tsv`; new v1 `guest-bound` mode required. |
| QUAL-02 | Profile identity checks are rebased on all 29 registered IDs, and changed core/admission/parser paths receive fresh ASan/UBSan evidence before qualification. | Strict sweep command from `scripts/digest-sweep.py:1413-1449` and portable receipt builder; changed-path sanitizer subset below; preflight/act and hosted cold-gate measurement below. |
| CLAIM-01 | Active claims and profile limits correct the applicable v1.3 R-1/R-2 debt and name the new profile's actual behavior; claims are limited to the exact software artifact and evidence and do not imply hardware accuracy or broad compatibility. | R-1 grounded at `core/tests/test_profile_v27.c:439-450`; R-2 grounded at `docs/spec/triangle-run.md:27,149-150`; v1.3 audit text at `.planning/milestones/v1.3-MILESTONE-AUDIT.md:28,54`; docs surfaces below. |
</phase_requirements>

## Summary

Phase 18 is an additive **evidence-and-bounds** phase, not a new-emulator-feature phase. The guest already completes diagnostically at tick 1,124,127 (17.99 ms of model time at 16 ns/tick) with the exact 23-byte transcript and code-13 break. What is missing is a *qualifying* contract that the current code will accept, a complete negative-control inventory, fresh changed-path sanitizer evidence, before/after 29-ID continuity receipts, and corrected claims/spec text.

The central code fact is that the existing v1 contract hard-codes the qualifying bound to exactly 600,000 ticks. `runner/t64_real_run_v1.c:265-280` rejects any `qualifying` expected object whose `guest_bound != T64_REAL_RUN_V1_GUEST_TICKS`, and `runner/t64_supervisor.c:1093-1100` repeats the rule at CLI parse. A 3,125,000-tick "qualifying" run is therefore impossible without an additive code change in five places: the bound constant, the expected-init factory, the parser's `expected_valid`, the supervisor/runner selection, and the standalone result checker. The owner decision already anticipated this ("new runner constants/branches") and forbids touching the sealed 600,000 path or the three sealed fixture hashes.

Three documentation statements are false against the code and must be corrected, not implemented: the state-container spec says the runner admits `(27, v3)` exports while no si-v3 profile is in the real-runner fixture table; the attempt-12 status note still says BOOT-05 is blocked and Phase 18 is gated although Phase 17 verified 4/4; and `docs/profile-limits.md` / the active claims lack the labeled R-1/R-2 limits. There is also a tooling mismatch to resolve deliberately: `scripts/preflight.sh` does **not** invoke `act`; it compiles in the act image via `docker run`. `act` 0.2.99 and the pinned image are present, so an explicit `act -l`/`act -n` step can be added and recorded rather than claimed implicitly.

**Primary recommendation:** add a separately named long-form qualifying mode (`3125000` ticks, `qualifying=true`, same Phase 17 pins, same 30,000 ms wall), keep every sealed 600,000 artifact byte-identical, bind the run in a new schema-checked receipt, and validate all eight outcome classes through the production v1 supervisor with an explicit `guest-bound` test-child mode. Run the strict 29-ID sweep twice (`--head <phase18-base>` and `--head <final>`), with `--base` fixed to the Phase 15 head as the driver requires.

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Guest-tick bound enforcement and terminal stop | Runner child (`runner/t64_real.c`, `runner/t64_phase17_observe.c`) | Core machine (advance/stop) | The child owns `guest_ticks`, the step loop, and completion detection; the core only reports stops. |
| Admission / wall / process lifecycle | Runner supervisor (`runner/t64_supervisor.c`) | Child process | The supervisor owns prelaunch refusal, deadline, signals, and host status. |
| Report parsing and outcome classification | Pure parser (`runner/t64_real_run_v1.c`) | Legacy classifier (`runner/t64_classify.c`) | Both are pure validation layers; the v1 parser is the Phase 17/18 contract, the six-outcome classifier is the older `t64.result` path. |
| Expected values and pins | Expected-init factory (`runner/t64_phase17_observe.c` + new Phase 18 init) | Fixtures (`fixtures/phase16`, `fixtures/phase17`, new `fixtures/phase18`) | Expected values must be committed before the run and live in runner constants/fixture files, not in the report. |
| Receipt binding | Evidence docs + new checker script | Build/CI metadata | The receipt is a portable projection; raw captures stay local and ignored. |
| Profile continuity | Sweep driver (`scripts/digest-sweep.py`) | Core profile registry | Continuity is a two-tree deterministic build comparison, not a guest claim. |
| Claims and limits | Docs (`docs/claims`, `docs/profile-limits.md`, `docs/spec/state-container.md`) | Claim checkers | Claims are checked mechanically; the wording must match reached evidence. |
| CI/lane evidence | Preflight + `act` + hosted CI | `docs/ci-reviews/LOG.md` | Hosted runs prove regression jobs only; the guest lane stays local. |

## Standard Stack

This phase adds **no new external packages**. It uses the repository's existing C17/CMake/CTest/Python-stdlib toolchain.

### Core
| Tool / File | Version / Identity | Purpose | Why Standard Here |
|-------------|--------------------|---------|-------------------|
| C17 (`cc`) | Apple clang 21.0.0 locally; gcc via `ghcr.io/catthehacker/ubuntu:act-24.04` | Runner/parser/test code | Existing project language and gate compiler. |
| CMake | 4.4.3 local | Configure/build/presets | Existing `CMakePresets.json` gate/asan presets. |
| Ninja | 1.13.2 | Generator | Gate preset generator. |
| CTest | with CMake | Registered test inventory | All evidence tests are CTest names. |
| Python 3 | 3.15.2 local, stdlib only, `-B` | Sweep, controls, receipt checker | Existing pattern (`digest-sweep.py`, `test_phase17_controls.py`). |
| `runner/t64_real_run_v1.h/.c` | v1 schema, 8192-byte cap | Bound, verdict, host-status model | The only pass-eligible contract. |
| `runner/t64_phase17_observe.c` | Phase 17 pins + expected init | Independent expected values | Already pins the exact boot path, transcript and completion. |

### Supporting
| Tool / File | Purpose | When to Use |
|-------------|---------|-------------|
| `scripts/digest-sweep.py` | Two-tree 29-ID continuity | Before and after Phase 18. |
| `scripts/preflight.sh` | Local Linux act-image compile, inventory, PII, timeout audit | Before any push. |
| `act` 0.2.99 + pinned act image | Workflow parse/wiring preflight | Explicit `act -l` / `act -n` before push (see contradiction C7). |
| `scripts/check-claims.sh` (via `gov.claims.repo`) | Repo-wide `t64-claim` schema/rendering | Every claim/doc change. |
| `scripts/check-claim-wording.py` (via `repo.claim-wording`) | Phase 13–15 wording guard | See contradiction C6 before registering `v14.md`. |
| `scripts/expect-sanitizer.sh` | Proves a sanitizer failure is detected | Sanitizer lane self-control. |
| `docs/ci-reviews/LOG.md` + `ci-review.sh` | Hosted Runs ledger | After each hosted run. |

### Alternatives Considered
| Instead of | Could Use | Tradeoff |
|------------|-----------|----------|
| A second `qualifying` bound in the v1 schema | A new `schema_version: 2` real-run protocol | A schema bump forces every reader/writer and sealed golden to change; the `limits.qualifying` + `guest_ticks` pair already distinguishes the two contracts, so widen v1 additively. |
| A new Phase 18 profile/probe | Reuse the Phase 17 profile | A new profile would move 29-ID continuity and add identity surface with no guest benefit. |
| Registering the manual v1 lifecycle matrix in the gate | Binding it as manual evidence | The phase17-local build is OFF by default (`runner/CMakeLists.txt:9-10`); registering it would change CI cost and the test inventory. Bind manually or register a local-only test, and say which. |

**Installation:** none. No `npm`/`pip`/`cargo` dependency is added by this phase.

## Package Legitimacy Audit

No external packages are installed in Phase 18. All scripts are Python standard library only and all builds use the already-audited local toolchain (`fixtures/phase16/sdk-lock.json`). The Package Legitimacy Gate is therefore **N/A**; no package is added, removed, or re-pinned.

## Architecture Patterns

### System Architecture Diagram

```
 fixtures/phase18/contract.json (pre-registered 50 ms / 3,125,000 ticks)
 fixtures/phase16/*, fixtures/phase17/run-binding.json (sealed, read-only)
                │
                ▼
 supervisor (t64_supervisor.c) ── admission: ROM digest/profile/input/contract/mode
                │                      │ refusal ──► host=refused, stop=refused (no pass)
                ▼
 child runner (t64_real.c run_phase17_v1) ── expected init (pins + bound)
                │
                ▼
 core machine advance (deterministic guest ticks) ── stops: break / guest-bound /
                │                                      unsupported / output-overflow
                ▼
 child report (t64.real-run-child) + stderr capture
                │
                ▼
 parser/validator (t64_real_run_v1.c) ── identity, limits, milestone order, transcript,
                │                          completion, host status/verdict invariants
                ▼
 supervisor outer report (t64.real-run) ── host status + verdict (pass only if qualifying)
                │
        ┌───────┴────────┐
        ▼                ▼
 portable receipt     raw workset (local, ignored)
 docs/evidence/       build/phase17/... (never committed)
 phase18-qualification.json
        │
        ├── 8-class case inventory (each class reached, none pass)
        ├── before/after 29-ID sweep receipts
        ├── changed-path ASan/UBSan subset result
        └── hosted regression run IDs (separate evidence, not guest execution)
```

### Recommended Project Structure (new/changed files)
```
fixtures/phase18/
├── contract.json            # pre-registered 50 ms target, long-form bound, expectations, case inventory ref
└── (optional) run-binding.json  # additive binding referencing sealed phase17 + long-form limits

runner/
├── t64_real_run_v1.h/.c     # add long-form constant; accept second qualifying bound; unit tests
├── t64_phase17_observe.c    # add long-form expected-init factory (same pins, bound 3125000)
├── t64_supervisor.c         # add long-form mode; admission + checker plumbing
├── t64_result_check.c       # add long-form report validation
└── tests/
    ├── test_real_run_v1.c   # parser cases for both qualifying bounds
    └── test_phase17_controls.py  # add guest-bound mode; archive evidence

core/tests/test_profile_v27.c # read-only grounding for R-1 (no edit expected)
docs/spec/state-container.md  # correct the (27,v3) overstatement
docs/evidence/phase18-qualification.json + status note
docs/evidence/phase18-before-sweep.json / phase18-after-sweep.json (portable)
docs/claims/v14.md
docs/profile-limits.md
scripts/check-phase18-receipt.py   # schema checker + selftest
scripts/digest-sweep.py            # optional additive --portable-out
```

### Pattern 1: Additive contract, never mutate the sealed artifact
**What:** Add a new mode/bound/fixture file; leave the 600,000-tick path, `fixtures/phase16/contract.json`, `fixtures/phase16/run-binding.json`, `fixtures/phase17/run-binding.json` and `run-binding.sha256` byte-identical.
**When to use:** Every change in this phase.
**Example (verified values):**
```c
/* runner/t64_real_run_v1.h:21-23 — current sealed constants (unchanged) */
#define T64_REAL_RUN_V1_GUEST_TICKS UINT64_C(600000)
#define T64_REAL_RUN_V1_GUEST_TICKS_LONG_CAP UINT64_C(4000000)
#define T64_REAL_RUN_V1_WALL_MS UINT64_C(30000)
```
Add, in the same header, a new constant (name is planner discretion):
```c
#define T64_REAL_RUN_V1_GUEST_TICKS_LONGFORM UINT64_C(3125000)
```
Then change only the qualifying predicate so both qualifying bounds are accepted while the nonqualifying rules stay:
```c
/* current rule (runner/t64_real_run_v1.c:269-272) */
(expected->qualifying &&
 (expected->guest_bound != T64_REAL_RUN_V1_GUEST_TICKS ||
  expected->allow_shorter_nonqualifying_bound ||
  expected->allow_longer_nonqualifying_bound))
```
must become a disjunction that accepts `LONGFORM` for the new mode and still refuses `allow_*` on any qualifying run.

### Pattern 2: One expected-init factory, three modes
**What:** `expected_init_from(...)` at `runner/t64_phase17_observe.c:298-400` already takes `(qualifying, allow_longer, guest_bound, wall_ms)`. Add a named long-form entry point rather than duplicating pins:
```c
bool t64_phase18_expected_init_longform(t64_real_run_v1_expected *expected) {
  return expected_init_from(expected, true, false,
                            T64_REAL_RUN_V1_GUEST_TICKS_LONGFORM,
                            T64_REAL_RUN_V1_WALL_MS);
}
```
The pins are the same Phase 17 values: prepared entry `0xffffffffa4000040`, transcript `tendies64 libdragon 21\n` (23 bytes, sha `96d7cb05…`), completion PC `0x8000e9a8`, opcode `000d000d`, break 13.

### Pattern 3: Select the mode explicitly; infer nothing at runtime
**What:** The supervisor should carry a three-value mode (`sealed-600k`, `diagnostic`, `longform-qualifying`), not a bool `diagnostic`. Current parse rejects `(!diagnostic && bound != 600000)` and `(diagnostic && bound <= 600000)` (`runner/t64_supervisor.c:1097-1100`). The long-form must be a new branch, mutually exclusive with `--diagnostic`, requiring `bound == 3125000`, and it must bypass the fixture row cap check at `runner/t64_supervisor.c:2646-2653` only for that exact contract.
**Why:** The fixture row cap is intentionally 600,000 (`scripts/build-phase17-fixture.py:702` requires `0 < cap <= 600000`); raising it would change generated Phase 17 metadata and blur the interactive limit.

### Anti-Patterns to Avoid
- **Editing the sealed binding/contract files** to change the cap: breaks the ac00a0de/c855ddb2/dbcc7f23 hashes and every attempt receipt.
- **Reusing the diagnostic path for the qualifying run:** `full_pass_evidence` and `report_valid_model` only allow `pass` when `expected->qualifying` (`runner/t64_real_run_v1.c:1203-1211`); a diagnostic completion stays `fail`.
- **Claiming the guest ran on hosted CI:** the lane is local-only; hosted IDs are regression evidence.
- **Reporting `act` as run when only `docker run` compiled in the act image:** they are different commands.
- **Treating `--base <phase18-base>` as the sweep base:** strict roster mode requires the fixed Phase 15 head.

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| Guest-tick bound / pass gating | A new ad-hoc run wrapper | Existing `t64_real_run_v1` expected/parser + supervisor | It already encodes determinism, milestone order, transcript digest, and non-pass invariants. |
| JSON parsing/validation | `jq`/ad-hoc regex parsing in the receipt checker | Existing `t64_json`/`t64_jsonw` C helpers and Python `json` with strict key checks | Canonical JSON, u64 strings, duplicate/unknown key rejection already exist. |
| Profile continuity | A fresh one-off digest script | `scripts/digest-sweep.py` strict roster mode | It normalizes build identity, seals the fixture snapshot, and checks all 29 IDs. |
| Claim schema/rendering | A bespoke claim parser | `scripts/check-claims.sh` + `TEMPLATE.md` rendering | The rendered `statement` is checked byte-for-byte. |
| Sanitizer failure detection | A bare `ctest` invocation | `scripts/expect-sanitizer.sh` as the lane control + the `asan` preset | Proves a sanitizer report is actually recognized. |
| Receipt validation | A prose-only status note | A `scripts/check-*-evidence.py`-style checker with selftest and mutations | Makes the receipt schema-checked and reviewable. |

**Key insight:** every “new” capability this phase needs is already a seam in the repo; the work is to widen it additively and prove the classes, not to invent a second evidence system.

## Runtime State Inventory

Not a rename/refactor/migration phase. Omit.

## Common Pitfalls

### Pitfall 1: Assuming the 3,125,000 bound is accepted today
**What goes wrong:** a plan writes `--bound 3125000` and expects `qualifying=true`, but the supervisor refuses it (`(!diagnostic && bound != 600000)`) or the parser rejects the report.
**Why it happens:** the qualifying predicate is exact equality to 600,000 (`runner/t64_real_run_v1.c:269-272`, `runner/t64_supervisor.c:1097-1100`).
**How to avoid:** make the code changes first, add a parser unit case for both bounds, and run the long-form mode end to end before writing the receipt.
**Warning signs:** `host.status=refused`, `guest_tick=0`, or the standalone checker returning a non-zero exit.

### Pitfall 2: Raising the generated Phase 17 row cap
**What goes wrong:** changing `fixtures/phase17/run-binding.json` or the generator to 3,125,000 breaks the sealed Phase 17 identity and the generator's own guard.
**Why it happens:** `scripts/build-phase17-fixture.py:702` enforces `0 < cap <= 600000`.
**How to avoid:** leave the row and binding untouched; add the long-form contract as a new explicit mode/constant.
**Warning signs:** the generator check fails; sealed hashes no longer match.

### Pitfall 3: Running the sweep with `--base <phase18-base>`
**What goes wrong:** the strict roster mode refuses with “strict prior-profile sweep base must be the exact Phase 15 code head” (`scripts/digest-sweep.py:1021`).
**Why it happens:** continuity is defined against the archived Phase 15 base, not the phase start.
**How to avoid:** for “before” use `--base 00fd12eabc26a86b1166d5126ff9a836f43cbf53 --head <phase18-base-commit>`; for “after” use the same `--base` and `--head <final-commit>`.
**Warning signs:** exit 2 with the base error.

### Pitfall 4: Overwriting the Phase 17 sweep receipt
**What goes wrong:** `--portable-from` writes to `docs/evidence/phase16-prior-sweep.json` unconditionally (`scripts/digest-sweep.py:1365`).
**Why it happens:** the portable builder predates Phase 18.
**How to avoid:** add an additive `--portable-out PATH` (or copy the output into Phase 18-named files after verifying its `actual_receipt_sha256`); never replace the Phase 17 receipt.
**Warning signs:** `git status` shows `docs/evidence/phase16-prior-sweep.json` modified.

### Pitfall 5: Claiming gate coverage for manual controls
**What goes wrong:** the Phase 17 v1 lifecycle matrix is not registered in CTest and the phase17-local build is OFF by default (`runner/CMakeLists.txt:9-10`); saying it is “in the gate” is false.
**Why it happens:** the controls live in `runner/tests/test_phase17_controls.py`, a manual script.
**How to avoid:** bind the exact commands and archived outputs as manual evidence, or register a local-only CTest and say so; the receipt must distinguish the two.

### Pitfall 6: Sanitizing the wrong build
**What goes wrong:** `ctest --preset asan` builds the default tree, where `t64_phase17_observe.c` is not compiled (`runner/CMakeLists.txt:745` gate: only under `T64_ENABLE_PHASE17_LOCAL`).
**Why it happens:** the asan preset inherits gate and does not enable the Phase 17 local option.
**How to avoid:** configure a separate `asan` + `-DT64_ENABLE_PHASE17_LOCAL=ON` build and run the named changed-path subset there.

### Pitfall 7: Misstating the state-27 reachability
**What goes wrong:** the spec sentence “The runner admits the pair (27, v3) for a state export” (`docs/spec/state-container.md:403-405`) is repeated in the claim.
**Why it happens:** the option parser and `state_request_admitted` do accept the pair, but no si-v3 profile is in the real-runner fixture table, so the path is unreachable.
**How to avoid:** state the three-part truth: parser accepts, `state_request_admitted` has the branch, the real-runner profile admission never admits an si-v3 id; state-27 export/import is core-level only.

### Pitfall 8: Treating “cold macOS gate” as a local measurement
**What goes wrong:** the 750 s bound is a hosted cold-run property; a warm local gate is not evidence.
**Why it happens:** the cost is dominated by CI setup and the Binutils build.
**How to avoid:** measure the final head’s hosted cold run (the Phase 15 cold run was 689 s, run 46959472723) and record the actual run ID and timing; if over, narrow/move work before the push.

## Code Examples

### Verified bound and outcome model
```c
/* Source: runner/t64_real_run_v1.h:21-23 (read this session) */
#define T64_REAL_RUN_V1_GUEST_TICKS UINT64_C(600000)
#define T64_REAL_RUN_V1_GUEST_TICKS_LONG_CAP UINT64_C(4000000)
#define T64_REAL_RUN_V1_WALL_MS UINT64_C(30000)
```
```c
/* Source: runner/t64_real_run_v1.h:87-97 (stop kinds) */
T64_REAL_RUN_V1_STOP_NONE = 0,
T64_REAL_RUN_V1_STOP_REFUSED,
T64_REAL_RUN_V1_STOP_GUEST_BOUND,
T64_REAL_RUN_V1_STOP_BREAK,
T64_REAL_RUN_V1_STOP_UNSUPPORTED,
T64_REAL_RUN_V1_STOP_OUTPUT_OVERFLOW,
T64_REAL_RUN_V1_STOP_OBSERVER_ERROR
```
```c
/* Source: runner/t64_real_run_v1.h:222-237 (verdict + host status) */
typedef enum {
  T64_REAL_RUN_V1_VERDICT_NOT_OBSERVED = 0,
  T64_REAL_RUN_V1_VERDICT_PASS,
  T64_REAL_RUN_V1_VERDICT_FAIL,
  T64_REAL_RUN_V1_VERDICT_TIMEOUT
} t64_real_run_v1_verdict;
typedef enum {
  T64_REAL_RUN_V1_HOST_OK = 0,
  T64_REAL_RUN_V1_HOST_REFUSED,
  T64_REAL_RUN_V1_HOST_WALL_TIMEOUT,
  T64_REAL_RUN_V1_HOST_CHILD_EXIT,
  T64_REAL_RUN_V1_HOST_INVALID_REPORT,
  T64_REAL_RUN_V1_HOST_OUTPUT_OVERFLOW,
  T64_REAL_RUN_V1_HOST_IO_ERROR
} t64_real_run_v1_host_status;
```

### The long-form arithmetic (hand-checked)
```
62.5 MHz RSP model cycle  -> 16 ns per tick
50 ms target              -> 50,000,000 ns / 16 ns = 3,125,000 ticks
observed completion       -> 1,124,127 ticks * 16 ns = 17.986 ms
headroom                  -> 3,125,000 / 1,124,127 = 2.78x (32.0 ms spare)
existing long cap         -> 4,000,000 ticks covers 3,125,000
```

### Strict 29-ID sweep (exact shape)
```bash
# "before": head is the Phase 18 base commit
python3 -B scripts/digest-sweep.py \
  --base 00fd12eabc26a86b1166d5126ff9a836f43cbf53 \
  --head <phase18-base-commit> \
  --roster docs/evidence/phase16-prior-profile-roster.txt \
  --receipt build/phase16/sweep/run-<fresh-before>/receipt.json \
  --allow-head-registry-superset
# "after": same base/roster, head is the final commit
python3 -B scripts/digest-sweep.py \
  --base 00fd12eabc26a86b1166d5126ff9a836f43cbf53 \
  --head <final-commit> \
  --roster docs/evidence/phase16-prior-profile-roster.txt \
  --receipt build/phase16/sweep/run-<fresh-after>/receipt.json \
  --allow-head-registry-superset
```
The driver requires a fresh `build/phase16/sweep/run-*/receipt.json` per run (`scripts/digest-sweep.py:1013-1020`). Exit 0 = 0 differences; exit 1 = differences.

### Changed-path sanitizer configure (recommended lane)
```bash
cmake -S . -B build/asan-phase17 -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug \
  -DT64_WERROR=ON \
  -DT64_ENABLE_PHASE17_LOCAL=ON \
  -DCMAKE_C_FLAGS="-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer" \
  -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined"
cmake --build build/asan-phase17 -j4
ctest --test-dir build/asan-phase17 -j4 --output-on-failure \
  -R '^(unit\.classify|runner\.real-run-v1|runner\.phase17-observe|unit\.core\.phase17-admission|controls\.real\.(empty-halt|empty-bound|wrong-transcript|unsupported-opcode|output-overflow|identity-mismatch|input-partition|source-replaced|open-ipl3-source-replaced))$'
```
These names are from the actual gate discovery (`ctest -N`: `unit.classify` #345, `runner.real-run-v1` #414, `unit.core.phase17-admission` #19, and 27 `controls.real.*` names). `runner.phase17-observe` exists only in a `T64_ENABLE_PHASE17_LOCAL=ON` build.

## State of the Art

| Old Approach | Current Approach | When Changed | Impact |
|--------------|------------------|--------------|--------|
| One sealed 600,000-tick qualifying bound | Sealed interactive cap + additive long-form qualifying contract | Phase 18 (owner decision 2026-12-10) | A completion at 1,124,127 ticks can be qualified without moving the interactive limit. |
| Ad-hoc digest sweep | Strict 29-roster two-tree sweep with portable receipt | Phase 16–17 | Continuity is mechanically checkable; Phase 18 reruns it. |
| Full sanitizer lane treated as the plan | Named changed-path subset | Phase 18 | Keeps cost low while covering changed code (F-017 measured the full lane 44–45 s). |
| Hosted guest execution assumed | Local-only guest lane + hosted regression IDs | v1.4 rights decision | The receipt must separate guest qualification from hosted regression. |

**Deprecated/outdated in this repo:** the state-container sentence claiming the runner exposes `(27, v3)`; the attempt-12 status sentences saying BOOT-05 is blocked / Phase 18 gated.

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | The 50 ms target / 3,125,000-tick derivation is the owner-approved value (from CONTEXT, not independently measured this session). | Bounds | A wrong target invalidates the claim's pre-registration. |
| A2 | A new explicit long-form mode (rather than accepting 3,125,000 in the existing non-diagnostic path) is the intended “new branch” shape. | Bounds | The planner may choose a different name/mechanism; the requirement is only that it is additive and pre-registered. |
| A3 | Phase 18 will push and produce a new hosted cold macOS run; the 689 s Phase 15 figure is an older run, not this phase's measurement. | CI | Without a new run, criterion 3's cold-gate measurement cannot be satisfied. |
| A4 | The `act` workflow preflight can be run explicitly with the installed `act` 0.2.99 and pinned image. | CI | If `act` cannot run the workflow, the preflight stays the docker compile plus `act -l/-n`, and the receipt says so. |
| A5 | No core source change is required in Phase 18; if one occurs, the sanitizer subset must add the touched core tests. | QUAL-02 | Under-covering changed core paths invalidates the sanitizer claim. |

## Open Questions (RESOLVED)

1. **Should `docs/claims/v14.md` be added to `check-claim-wording.py` RECORDS?**
   - **RESOLVED:** No. The v14 claim is covered by `scripts/check-claims.sh`, which scans every Markdown claim block and renders its statement; the decision and its rationale are recorded in `docs/claims/v14.md` prose (plan 18-08 Task 3). `RECORDS` stays Phase 13-15-specific.
   - What we know: `RECORDS` (`scripts/check-claim-wording.py:32-44`) requires every listed file to carry the exact line `unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest` (`WORDING`, line 29). The v14 claim is about a libdragon-built ROM, not an RSP-microcode run.
   - What's unclear: whether the owner wants the RSP wording in v14 or a second wording mode.
   - Recommendation: do **not** add v14 blindly. `scripts/check-claims.sh` already scans every `*.md` and validates the `t64-claim` block/rendering. If the owner insists on the wording guard, add a per-record wording or a guest-specific check and record the decision. Flag to the planner as a decision, not an implementation detail.

2. **How to select the long-form contract: a new flag name.**
   - **RESOLVED:** Use `--qualifying-long-form`, mutually exclusive with `--diagnostic`, requiring `--bound 3125000`, with both refusal directions tested (plan 18-01 Tasks 2 and 4).
   - What we know: the supervisor already has `--real-run-v1`, `--diagnostic`, `--bound`, `--wall-ms`.
   - What's unclear: `--long-form`, `--qualifying-long-form`, or `--real-run-v1-longform` (Claude's discretion).
   - Recommendation: pick one, make it mutually exclusive with `--diagnostic`, require `--bound 3125000`, and test both refusal directions (no flag + 3125000 refused; flag + 600000 refused).

3. **Can the manual v1 lifecycle matrix be registered without changing CI cost?**
   - **RESOLVED:** Bind it as manual evidence with `gate_registered: false`, exact commands, and archived JSON; do not add it to the default gate (plan 18-03 Task 2).
   - What we know: `T64_ENABLE_PHASE17_LOCAL` defaults OFF; the phase17 test targets exist only in that build; `test_phase17_controls.py` is manual.
   - What's unclear: whether Phase 18 wants a local-only CTest name in the inventory.
   - Recommendation: bind as manual evidence with exact commands and archived JSON; if registered, register under the phase17-local build only and record that the gate/CI does not run it.

4. **Where do Phase 18 portable sweep receipts live?**
   - **RESOLVED:** Add an additive `--portable-out PATH` option and write `docs/evidence/phase18-before-sweep.json` and `docs/evidence/phase18-after-sweep.json`; keep `docs/evidence/phase16-prior-sweep.json` byte-identical (plan 18-04).
   - What we know: `--portable-from` writes only `docs/evidence/phase16-prior-sweep.json` (`scripts/digest-sweep.py:1365`).
   - What's unclear: whether to extend the driver or copy outputs.
   - Recommendation: add an additive `--portable-out` option and two Phase 18 files; keep the Phase 17 receipt unchanged.

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|-------------|-----------|---------|----------|
| cmake | Builds/sweeps | ✓ | 4.4.3 | — |
| ninja | Builds/sweeps | ✓ | 1.13.2 | — |
| Apple clang (cc) | Local gate build | ✓ | 21.0.0 | — |
| gcc via act image | Linux compile preflight | ✓ | image `act-24.04` present | Hosted gate-linux remains authoritative |
| Python 3 | Sweep/controls/receipt | ✓ | 3.15.2 | — |
| Docker | `preflight.sh` Linux compile | ✓ | 29.5.2 | Docker absence is a recorded SKIP |
| act | Workflow preflight | ✓ | 0.2.99 | `act -l`/`-n` only if full run is undesirable |
| gh | Hosted run IDs / CI status | ✓ | 2.106.1 | Read `docs/ci-reviews/LOG.md` |
| build/gate | Gate/CTest | ✓ | 454 tests discovered | Reconfigure if missing |
| build/asan | Full sanitizer preset | ✗ | — | Configure `build/asan-phase17` (phase18-local) |
| build/phase17/local | Manual v1 controls | partial | supervisor/checker present; test-only targets not built | Rebuild with `T64_ENABLE_PHASE17_LOCAL=ON` and the phase17-test targets |

**Missing dependencies with no fallback:** none blocking.

**Missing dependencies with fallback:** `build/asan` / `build/asan-phase17` (configure), phase17 test-only binaries (build), hosted run (must be produced by the phase).

## Validation Architecture

> `workflow.nyquist_validation` is `true` in `.planning/config.json`; this section is required.

### Test Framework
| Property | Value |
|----------|-------|
| Framework | CTest (CMake 4.4.3) + Python stdlib harnesses |
| Config file | `CMakePresets.json` (`gate`, `asan`); CTest registrations in `runner/CMakeLists.txt` |
| Quick run command | `ctest --test-dir build/gate -j4 -R '^(unit\.classify|runner\.real-run-v1|runner\.phase17-observe|unit\.core\.phase17-admission|controls\.real\.(empty-halt|empty-bound|wrong-transcript|unsupported-opcode|output-overflow|identity-mismatch))$'` |
| Full suite command | `sh scripts/gate.sh` (454/454 at the Phase 17 verification head) |

### Evidence Layers (what each layer proves)
1. **Parser/unit layer:** `runner.real-run-v1` (`runner/tests/test_real_run_v1.c`) and `unit.classify` (`runner/tests/test_classify.c`) prove the wire grammar and outcome precedence.
2. **Production-supervisor control layer:** `controls.real.*` (`runner/tests/test_real_controls.c`) prove admission, refusal, output overflow, and report faults through the real supervisor/checker with authored fixtures.
3. **Manual v1 lifecycle layer:** `runner/tests/test_phase17_controls.py` proves the Phase 17 supervisor admission/lifecycle matrix (noncandidate binding + inert child). Not CTest-registered today.
4. **Guest qualification layer:** one long-form run through the production supervisor/runner; raw workset local, portable receipt committed.
5. **Continuity layer:** strict 29-ID sweep before/after.
6. **Sanitizer layer:** changed-path ASan/UBSan subset in a `T64_ENABLE_PHASE17_LOCAL=ON` build.
7. **CI layer:** preflight + `act` + hosted gate-linux/gate-macos; cold macOS ≤750 s.
8. **Claims/docs layer:** `gov.claims.repo`, `repo.claim-wording`, new receipt checker, and doc-grep assertions (state-container wording, R-1/R-2 present, v14 claim block).

### Eight-Class Negative-Control Map (QUAL-01)
| Required class | Existing control | Exact evidence / command basis | New work |
|---|---|---|---|
| Guest failure | v1 `unsupported` non-pass; `controls.real.unsupported-opcode` | `test_phase17_controls.py` `valid-nonpass` mode; `runner/tests/test_real_controls.c` | Record command + observed class |
| Wrong output | `output-mismatch` mode; transcript digest mismatch in parser | `test_phase17_controls.py` asserts captured bytes differ from child digest and no pass | Record |
| Missing output or completion | `valid-nonpass` (no completion); missing child report | `test_phase17_controls.py`; `test_real_run_v1.c` `invalid-report` cases | Record |
| Deterministic guest-tick timeout | Parser-level `spin`/`empty-bound` + v1 `timeout` validator | `tests/controls/matrix.tsv` (`spin`→timeout); `runner/t64_real_run_v1.c:1213-1221` | **Add `guest-bound` test-child mode + supervisor-level case** |
| Admission or execution refusal | `wrong-profile`, `wrong-fixture-id`, `wrong-fixture-digest`, `wrong-input-*`, malformed/truncated/oversized ROM | `test_phase17_controls.py` admission cases; `test_real_run_v1.c` `prelaunch-refusal` | Record |
| Output overflow | `output-overflow` mode + `controls.real.output-overflow` | `test_phase17_controls.py`; `test_real_controls.c` | Record |
| Malformed report | `malformed`, `truncated`, `oversized`, `output-mismatch` modes | `test_phase17_controls.py`; `test_real_run_v1.c` `invalid-report` | Record |
| Process/wall-time harness failure | `nonzero-exit`, `signal-exit`, `wall-timeout` modes | `test_phase17_controls.py` asserts child exit/signal and reaped wall kill | Record |

The new `guest-bound` test-child mode must produce a valid child report with `stop_kind=guest-bound`, `guest_ticks == guest_bound`, no completion, so the supervisor emits `host=ok`, `verdict=timeout`; the inventory asserts it is **not** `pass`.

### Changed-Path Sanitizer Subset (QUAL-02)
- **Lane:** `build/asan-phase17`, `Debug`, `-DT64_ENABLE_PHASE17_LOCAL=ON`, `-DT64_WERROR=ON`, flags `-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer` (same flags as the `asan` preset, plus the local option).
- **Names (count = 13 when all exist):** `unit.classify`, `runner.real-run-v1`, `runner.phase17-observe`, `unit.core.phase17-admission`, `controls.real.empty-halt`, `controls.real.empty-bound`, `controls.real.wrong-transcript`, `controls.real.unsupported-opcode`, `controls.real.output-overflow`, `controls.real.identity-mismatch`, `controls.real.input-partition`, `controls.real.source-replaced`, `controls.real.open-ipl3-source-replaced`; plus any new long-form/receipt test names.
- **Exclusions:** do not include the six slow shell selftests that dominate the full lane (F-017: `gov.rights.selftest`, `controls.suite-truncated`, `controls.suite-dropped`, `controls.inventory-drift`, `controls.suite`, `gov.provenance.selftest`).
- **Cost recording:** record exact configure/build/ctest wall seconds, `-j4`, host identity, and the test count. Do not cite the full 44–45 s lane as the plan.
- **Control:** run `scripts/expect-sanitizer.sh` against a faulty child to prove the report is recognized.

### Phase Requirements → Test Map
| Req ID | Behavior | Test Type | Automated / Evidence command | File Exists? |
|--------|----------|-----------|------------------------------|--------------|
| EVID-01 | Receipt binds all identities/contract/argv/observations/hosted IDs | schema/integration | `python3 -B scripts/check-phase18-receipt.py docs/evidence/phase18-qualification.json` | ❌ Wave 0 (new checker) |
| EVID-01 | Report wire accepts both qualifying bounds and rejects malformed | unit | `ctest --test-dir build/gate -R '^runner\.real-run-v1$'` | ✅ (extend cases) |
| QUAL-01 | Eight classes reach intended class, none pass | integration/manual | `T64_PHASE17_TEST_CHILD_MODE=... python3 -B runner/tests/test_phase17_controls.py --lifecycle-only --evidence-dir build/phase17/local/evidence/phase18` | ✅ script; ❌ guest-bound mode |
| QUAL-01 | Parser/outcome precedence | unit | `ctest --test-dir build/gate -R '^(unit\.classify|runner\.real-run-v1)$'` | ✅ |
| QUAL-02 | 29 prior IDs unchanged before/after | integration | `python3 -B scripts/digest-sweep.py ...` (two runs, exit 0) | ✅ driver; ❌ phase18 receipt names |
| QUAL-02 | Changed-path ASan/UBSan | sanitizer | `ctest --test-dir build/asan-phase17 -R '<subset>' -j4` | ❌ Wave 0 (configure lane) |
| QUAL-02 | Local Linux preflight + act | CI local | `sh scripts/preflight.sh --phase-dir .planning/phases/18-qualification-and-claim-boundaries`, `act -l`, `act -n` | ✅ tools; ❌ explicit act step |
| QUAL-02 | Cold macOS gate ≤750 s | hosted | `gh run view <id>` / `docs/ci-reviews/LOG.md` Runs row | ❌ Wave 0 (produce run) |
| CLAIM-01 | Claim schema/rendering and wording | repo checks | `ctest --test-dir build/gate -R '^(gov\.claims\.repo|repo\.claim-wording)$'` | ✅; ❌ v14 decision (C6) |
| CLAIM-01 | R-1/R-2 and profile section present; state-27 corrected | doc check | new `scripts/check-phase18-docs.py` or receipt checker assertions | ❌ Wave 0 |

### Sampling Rate
- **Per task commit:** the relevant unit/repo check (`runner.real-run-v1`, `unit.classify`, `gov.claims.repo`, `repo.claim-wording`) plus `python3 -B scripts/check-phase18-receipt.py --selftest`.
- **Per wave merge:** independent review in a scratch clone (`git archive`), then the named gate subset.
- **Phase gate:** `sh scripts/gate.sh` green (expected 454 + new names), `scripts/digest-sweep.py` both runs exit 0, sanitizer subset green, hosted main green.

### Wave 0 Gaps
- [ ] `scripts/check-phase18-receipt.py` — schema + selftest + mutation controls; register a CTest name.
- [ ] `fixtures/phase18/contract.json` — pre-registered 50 ms/3,125,000 contract + case inventory reference.
- [ ] Long-form expected-init and parser test cases in `runner/tests/test_real_run_v1.c`.
- [ ] `guest-bound` mode in `runner/t64_phase17_test_child.c` and the lifecycle matrix.
- [ ] `build/asan-phase17` configure + named subset (not present).
- [ ] Phase 18 portable sweep output (driver extension or copy step).
- [ ] `docs/claims/v14.md` + `docs/profile-limits.md` R-1/R-2/profile section + state-container/attempt-12 corrections.
- [ ] Hosted run IDs (no Phase 18 run exists yet; last LOG row is 2026-12-02, run 46959472723, 689 s).

## Security Domain

`security_enforcement` is enabled (ASVS level 1).

### Applicable ASVS Categories
| ASVS Category | Applies | Standard Control |
|---------------|---------|------------------|
| V2 Authentication | no | No auth surface. |
| V3 Session Management | no | No sessions. |
| V4 Access Control | no | No multi-user access control. |
| V5 Input Validation | yes | `t64_real_run_v1` bounded canonical JSON (8192-byte cap, unknown/duplicate key refusal); ROM/input digest and profile admission in the supervisor. |
| V6 Cryptography | yes | Internal SHA-256 (`t64_sha256`) for digests; no new crypto and no hand-rolled primitives. |

### Known Threat Patterns for this stack
| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| Malformed/oversized child report accepted | Tampering / DoS | Canonical JSON + 8192-byte cap + exact-key checks; controls `malformed`/`truncated`/`oversized`. |
| Forged pass from an adverse host state | Tampering | `report_valid_model` cross-checks host status, verdict, exit/signal, progress, completion, transcript digest. |
| Private absolute paths in the portable receipt | Information Disclosure | Portable receipts use repo-relative paths; raw worksets stay ignored; PII scan before commit. |
| Path traversal in evidence/leaf paths | Tampering | `--state-export` leaf length/extension checks and artifact preflight; keep the new receipt checker lexical. |
| A control silently not running | Repudiation (false coverage) | Inventory asserts every promised case ran and its observed class; no “green process” substitute. |

## Sources

### Primary (HIGH confidence — files read this session)
- `runner/t64_real_run_v1.h:21-23,87-97,222-237,259-280` — bounds, stop/verdict/host enums, expected struct.
- `runner/t64_real_run_v1.c:259-306,1185-1317,1511-1522` — expected validity, report invariants, limits parsing.
- `runner/t64_real.c:1202-1217,1287-1328,2712-2718` — state-27 admission branch, fixture/profile admission, ceiling.
- `runner/t64_real_fixture.c:13-184,213-227` and `runner/t64_real_fixture.h:9-16` — fixture table (no si-v3), caps.
- `runner/t64_supervisor.c:1043-1101,1830-1835,1955-1965,2195-2238,2320-2400,2640-2655` — bound defaults/validation, expected init, verdict logic, row-cap refusal.
- `runner/t64_phase17_observe.c:298-420` — expected-init factory and Phase 17 pins.
- `runner/t64_phase17_test_child.c:49-125` — existing modes (no `guest-bound`).
- `runner/t64_result_check.c:2105-2125,2205-2218` — standalone checker modes.
- `runner/t64_classify.h` — six-outcome/detail enums.
- `scripts/build-phase17-fixture.py:697-716` — generated row cap `0 < cap <= 600000`.
- `scripts/digest-sweep.py:162,1013-1040,1137,1220-1375,1413-1449` — PHASE15_BASE, strict base, portable output path, Phase 18 rerun command.
- `scripts/preflight.sh:76-81,477-599` — act image and docker-run compile.
- `scripts/check-claim-wording.py:29,32-44,79-95` — required wording and RECORDS.
- `docs/spec/state-container.md:403-405,456-461` — the (27,v3) overstatement and the v25/v26 admission text.
- `docs/evidence/phase17-attempt-12-status.md:36-41` — stale “BOOT-05 stays blocked / Phase 18 stays gated”.
- `.planning/milestones/v1.3-MILESTONE-AUDIT.md:28,54` — R-1/R-2 wording.
- `core/tests/test_profile_v27.c:439-450` — R-1 grounding.
- `docs/spec/triangle-run.md:27,149-150` — R-2 grounding.
- `fixtures/phase16/run-binding.json`, `fixtures/phase16/sdk-lock.json`, `fixtures/phase16/manifest.json`, `fixtures/phase17/run-binding.json` — receipt identities.
- `docs/evidence/phase17-attempt-12.json`, `docs/evidence/phase17-prior-sweep.json` — receipt/sweep patterns.
- `docs/ci-reviews/LOG.md` — last hosted cold run 46959472723 (689 s), F-017 sanitizer cost.
- `CMakePresets.json`, `runner/CMakeLists.txt:9-10,745-840,1483-1487` — presets and test registration.
- `ctest -N` discovery — 454 tests; exact names listed above.

### Secondary (MEDIUM confidence)
- `.planning/decisions/2026-12-10-owner-decisions.md` — 50 ms/3,125,000 arithmetic and 178 ms attempt-12 wall measurement.

### Tertiary (LOW confidence)
- None. The only forward-looking claims (hosted cost, `act` outcome) are tagged `[ASSUMED]` in the Assumptions Log.

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — no packages; all tools confirmed installed and existing seams read.
- Architecture: HIGH — the bound/pass gating and admission paths were read directly; the long-form gap is explicit in code.
- Pitfalls: HIGH for code contradictions (state-27, attempt-12 status, sealed cap); MEDIUM for CI cost and `act`.
- Claims/docs: HIGH for R-1/R-2 grounding; MEDIUM for the `check-claim-wording.py` registration decision (open question C6).

**Research date:** 2026-12-10
**Valid until:** 2027-01-09 (30 days; re-check hosted CI and the exact Phase 18 head before execution).

## Contradictions and Corrections (roadmap/requirements vs code)

These are deliberate findings for the planner; each is grounded in a file read this session.

- **C1 — The long-form qualifying bound is unreachable in current code.** `runner/t64_real_run_v1.c:269-272` requires `qualifying -> guest_bound == 600000`; `runner/t64_supervisor.c:1097-1100` repeats it; `runner/t64_supervisor.c:2646-2653` refuses any non-diagnostic bound above the row cap; the generated row cap is 600,000 (`scripts/build-phase17-fixture.py:702`). The owner decision's “new runner constants/branches” is therefore mandatory, not optional.
- **C2 — “Before sweep at the Phase 18 base” cannot use `--base`.** `scripts/digest-sweep.py:1021` requires `base == PHASE15_BASE` (`00fd12eabc26a86b1166d5126ff9a836f43cbf53`). Interpret “at the Phase 18 base” as `--head <phase18-base-commit>` with the fixed Phase 15 `--base`.
- **C3 — The portable sweep builder overwrites the Phase 17 file.** `scripts/digest-sweep.py:1365` hard-codes `docs/evidence/phase16-prior-sweep.json`. Add an output option or copy; do not mutate the Phase 17 receipt.
- **C4 — The state-container spec overstates runner reachability.** `docs/spec/state-container.md:403-405`: “The runner admits the pair (27, v3) for a state export” contradicts `runner/t64_real_fixture.c:13-184` (no si-v3 profile), `runner/t64_real.c:1311` (requested profile must equal the fixture profile), and `runner/t64_real.c:1202-1217` (the `(27,v3)` branch exists but is unreachable). Correct to parser-accepts / branch-exists / real-runner-unreachable; state-27 is core-level only.
- **C5 — The attempt-12 status note is stale.** `docs/evidence/phase17-attempt-12-status.md:40-41`: “BOOT-05 stays blocked … Phase 18 stays gated. No requirement is marked complete.” Phase 17 is verified passed 4/4 (`17-VERIFICATION.md`). Correct while preserving the historical diagnostic sentence.
- **C6 — `check-claim-wording.py` is Phase 13–15-specific.** `WORDING` (`scripts/check-claim-wording.py:29`) is the RSP-microcode sentence, required in every `RECORDS` file. A v14 libdragon-guest claim does not carry it. Do not add v14 to that list without a wording-mode decision; `check-claims.sh` already scans all Markdown.
- **C7 — Preflight does not invoke `act`.** `scripts/preflight.sh` compiles in the act image via `docker run` (`:477-599`); it never calls `act`. `act` 0.2.99 and the image are installed/present, so run `act -l`/`act -n` explicitly and record both, instead of claiming the preflight did it.
- **C8 — The v1 timeout control is parser-level only.** The eight-class requirement needs a supervisor-level deterministic guest-tick timeout; `runner/t64_phase17_test_child.c:71-119` has no `guest-bound` mode. Add one and assert `verdict=timeout`, not `pass`.
- **C9 — ROADMAP “qualifying jobs” wording vs local-only lane.** Criterion 2 says hosted run IDs identify “the qualifying jobs”; the owner decision keeps the guest lane local-only. The receipt must label hosted IDs as regression evidence and the local run as the qualifying evidence.
- **C10 — The full ASan lane is not the changed-path plan.** `CMakePresets.json` asan builds the default tree, where `t64_phase17_observe.c` is not compiled (`runner/CMakeLists.txt:745`). Use a `T64_ENABLE_PHASE17_LOCAL=ON` asan configure and the named subset; F-017 measured the full lane at 44–45 s.

## RESEARCH COMPLETE
