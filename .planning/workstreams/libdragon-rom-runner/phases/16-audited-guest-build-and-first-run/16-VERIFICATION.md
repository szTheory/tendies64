---
phase: 16-audited-guest-build-and-first-run
verified: 2026-12-05T19:15:47Z
status: passed
score: 12/12 must-haves verified
re_verification:
  previous_status: passed
  previous_score: 12/12
  gaps_closed: []
  gaps_remaining: []
  regressions: []
covered_files:
  - ".planning/phases/16-audited-guest-build-and-first-run/16-01-PLAN.md"
  - ".planning/phases/16-audited-guest-build-and-first-run/16-01-SUMMARY.md"
  - ".planning/phases/16-audited-guest-build-and-first-run/16-02-PLAN.md"
  - ".planning/phases/16-audited-guest-build-and-first-run/16-02-SUMMARY.md"
  - ".planning/phases/16-audited-guest-build-and-first-run/16-03-PLAN.md"
  - ".planning/phases/16-audited-guest-build-and-first-run/16-03-SUMMARY.md"
  - ".planning/phases/16-audited-guest-build-and-first-run/16-04-PLAN.md"
  - ".planning/phases/16-audited-guest-build-and-first-run/16-04-SUMMARY.md"
  - ".planning/phases/16-audited-guest-build-and-first-run/16-05-PLAN.md"
  - ".planning/phases/16-audited-guest-build-and-first-run/16-05-SUMMARY.md"
  - ".planning/phases/16-audited-guest-build-and-first-run/16-06-PLAN.md"
  - ".planning/phases/16-audited-guest-build-and-first-run/16-06-SUMMARY.md"
  - ".planning/phases/16-audited-guest-build-and-first-run/16-07-PLAN.md"
  - ".planning/phases/16-audited-guest-build-and-first-run/16-07-SUMMARY.md"
  - ".planning/phases/16-audited-guest-build-and-first-run/16-08-PLAN.md"
  - ".planning/phases/16-audited-guest-build-and-first-run/16-08-SUMMARY.md"
  - "docs/evidence/phase16-first-attempt.json"
  - "docs/evidence/phase16-first-run.md"
  - "docs/evidence/phase16-guest-build.md"
  - "docs/evidence/phase16-prior-profile-roster.txt"
  - "docs/evidence/phase16-prior-sweep.json"
  - "docs/evidence/phase16-review-wave-1.json"
  - "docs/evidence/phase16-review-wave-3.json"
  - "docs/evidence/phase16-review-wave-5.json"
  - "docs/evidence/phase16-sdk-intake.md"
  - "fixtures/phase16/Makefile"
  - "fixtures/phase16/contract.json"
  - "fixtures/phase16/guest.c"
  - "fixtures/phase16/manifest.json"
  - "fixtures/phase16/run-binding.json"
  - "fixtures/phase16/sdk-lock.json"
  - "scripts/digest-sweep.py"
  - "tools/digest-sweep/t64_digest_sweep.c"
covered_digest: "v4:sha256:c56339839d11ee6cae27cb1736f9437a5deb379194c4f806e18a9be06d31a498"
behavior_unverified: 0
overrides_applied: 0
decision_coverage:
  honored: 0
  total: 0
  not_honored: []
---

# Phase 16: Audited Guest Build and First Run Verification Report

**Phase Goal:** A developer can reproduce one rights-cleared authored standard ROM and inspect its first bounded attempt through the production runner.
**Verified:** 2026-12-05T19:15:47Z
**Status:** passed
**Re-verification:** Yes — stale coverage refresh after the shared digest-sweep source changed.

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
|---|---|---|---|
| 1 | Pinned SDK source, official toolchain package, tools, and permitted local-use authority are identified before use; unresolved rights stop the affected use. | ✓ VERIFIED | sdk-lock.json and phase16-sdk-intake.md record libdragon revision 98154dafd5ac50e74ee09a5de1035d24a53f54f0, official package SHA-256 fac8e657…, tool/image identities, source relationship, scoped rights, exclusions, and fail-closed intake controls. Wave 1 receipt passes with no blockers. |
| 2 | Independent expected output, completion contract, bounds, input schedule, and complete case inventory were sealed before the build and attempt. | ✓ VERIFIED | contract.json hash matches run-binding.json and the first-attempt receipt. The contract records hand-calculated 3×7=21, the 23-byte literal, BREAK 13, a 600000 tick/30000 ms candidate cap, and exactly two ordered cases. |
| 3 | The authored guest and normal n64.mk target implement the declared assertion and completion paths with one explicit custom N64_ROM_HEADER. | ✓ VERIFIED | guest.c checks debug initialization and 3×7, emits the literal only after the assertion, and has failure BREAKs 11/12 and completion BREAK 13. Makefile requires one present, nonempty header; the build record and actual n64tool argv show the standard compressed-ELF recipe used the custom header. |
| 4 | The canonical z64, font-free header/IPL3, packaged ELF, source, recipe, and completion instruction have exact bound identities and are reproducible. | ✓ VERIFIED | phase16-guest-build.md and run-binding.json record the 131072-byte big-endian z64 (SHA-256 bdc226f0…), 5584-byte custom header, embedded IPL3 span, ELF, source, toolchain, recipe, and BREAK bytes. Read-only hashes and cmp checks match the separate offline reproduction. |
| 5 | Rights cover acquired source/package/tools, identified build inputs, actual linked members and boot objects; custody stays within the authorized local-only lane. | ✓ VERIFIED | The linked-member ledger binds 168 archive members, six boot objects, and eight tool identities; the evidence records member rights, local-only distribution, no payload path, and no conveyance. The schema checker passes and Wave 3/5 reviews report no blockers. |
| 6 | The carry-in ledger accounts for v1.3 audit and CARRY-02 rows, selects only five rows with owner scopes, and disposes the remainder; the W2 baseline covers all 29 prior profiles symmetrically. | ✓ VERIFIED | ROADMAP.md selects W1–W5 exactly: W2 is Phase 16 Plan 05, W5 is assigned to Phase 17, and W1/W3/W4 to Phase 18. Remaining audit and CARRY-02 rows have explicit dispositions. The portable sweep has 29 base and 29 head admission/digest witnesses, 2763 shared observations, zero differences, and zero head-only rows. |
| 7 | An independent Wave 1 review passed on its exact source/evidence tree before the build. | ✓ VERIFIED | Wave 1 receipt verdict is pass with no open blockers; reviewed commit/tree resolve to the recorded Git tree. |
| 8 | An independent Wave 3 pre-use review passed on the exact build, rights seal, manifest, and contract before the candidate attempt. | ✓ VERIFIED | Wave 3 receipt is pass with no open blockers and binds the run-binding and local-manifest digests. The receipt’s reviewed commit/tree resolve; its timestamp precedes the recorded candidate invocation. |
| 9 | The exact standard ROM received one bounded production-supervisor attempt, and its earliest outcome is preserved with separate guest and host meanings. | ✓ VERIFIED | The saved invocation uses --real with the bound ROM, 600000 guest ticks, and 30000 ms wall limit. The original result-v2 file hashes and validates: supervisor exit 1, harness-error/refusal, guest stop refused, tick/instruction count 0, no run.meta or guest.log. Exact size/SHA identity is absent from the compiled fixture table, so the supervisor refused before input snapshot and sibling runner launch. This is the allowed first-attempt refusal boundary; no guest pass or failure is claimed. |
| 10 | The original build can be reproduced without replacing or rerunning the first attempt. | ✓ VERIFIED | phase16-first-run.md records a separate offline reproduction. Original and reproduced ROM/header bytes compare equal; the earliest attempt directory retains one intent/result and the missing run.meta/guest.log observations. No candidate replay or rebuild was performed during this verification. |
| 11 | The first attempt precedes speculative CPU/OS changes and leaves existing public fixture identities stable. | ✓ VERIFIED | No core or runner production files changed in the Phase 16 interval. The root fixtures/manifest.json is unchanged; the candidate remains local-only, unregistered, and without a runtime profile ID. |
| 12 | An independent Wave 5 review reconciles the preserved attempt and reproduction, and all implementation-wave review gates pass at their exact evidence tips. | ✓ VERIFIED | Wave 5 receipt has 12 passing checks, no findings/open blockers, an exact first-attempt SHA-256, and matching boot identity. Wave 1, 3, and 5 reviewed commit/tree identities were checked against Git. |

**Score:** 12/12 truths verified (0 present, behavior-unverified).

### Required Artifacts

| Artifact | Expected | Status | Details |
|---|---|---|---|
| fixtures/phase16/sdk-lock.json | Exact source/toolchain lock and local-use scope | ✓ VERIFIED | Present, substantive; source revision, package identity and hash, tools, rights and exclusions are recorded. |
| docs/evidence/phase16-sdk-intake.md | Acquisition, source, executable closure and rights evidence | ✓ VERIFIED | Present, substantive; related lock identities agree. |
| fixtures/phase16/contract.json | Independent output/completion contract and case inventory | ✓ VERIFIED | Present, substantive; hash is bound to the build and first-attempt records. |
| fixtures/phase16/guest.c | Authored guest with assertion and explicit terminal paths | ✓ VERIFIED | Present; distinct failure and success paths are substantive. |
| fixtures/phase16/Makefile | Standard n64.mk target requiring explicit custom header | ✓ VERIFIED | Present; built output and recorded invocation confirm use. |
| docs/evidence/phase16-guest-build.md | Exact build recipe, tools, composition and rights evidence | ✓ VERIFIED | Present, substantive; bound hashes match retained local artifacts. |
| fixtures/phase16/manifest.json | Schema-conformant local-only fixture record | ✓ VERIFIED | Present; read-only schema check passes; one entry, no payload path. |
| fixtures/phase16/run-binding.json | Pre-run source/build/rights/ROM/boot/contract seal | ✓ VERIFIED | Present; digest matches the first-attempt receipt and cross-wave reviews. |
| docs/evidence/phase16-first-attempt.json | Portable first-result receipt | ✓ VERIFIED | Present; hash matches Wave 5 receipt and raw result/capture hashes. |
| docs/evidence/phase16-first-run.md | Actual invocation, refusal, reproduction and handoff | ✓ VERIFIED | Present, substantive; accurately classifies the prelaunch refusal. |
| docs/evidence/phase16-prior-profile-roster.txt | Exact sorted 29-ID roster | ✓ VERIFIED | Present; hash matches the portable sweep. |
| docs/evidence/phase16-prior-sweep.json | Symmetric baseline comparison and witnesses | ✓ VERIFIED | Present; 29/29 per tree, 2763 shared, zero differences/head-only. |
| scripts/digest-sweep.py | Strict roster/snapshot validation and sweep wiring | ✓ VERIFIED | Present, substantive; the Phase 17 parser delta now reads quoted local headers. The current parser still returns the exact 29 frozen IDs at both pinned Phase 16 commits; all 21 roster self-tests pass. |
| tools/digest-sweep/t64_digest_sweep.c | Public digest/admission probe used by the sweep | ✓ VERIFIED | Present; paired to the Python driver and represented in the measured baseline. |
| docs/evidence/phase16-review-wave-1.json | Independent Wave 1 gate | ✓ VERIFIED | Present; pass, no open blockers, reviewed tree matches Git. |
| docs/evidence/phase16-review-wave-3.json | Independent pre-use gate | ✓ VERIFIED | Present; pass, no open blockers, reviewed tree and binding match. |
| docs/evidence/phase16-review-wave-5.json | Final Wave 5 and cross-wave evidence gate | ✓ VERIFIED | Present; all 12 checks pass, no findings/open blockers, tree and attempt digest match. |

### Key Link Verification

The generic link matcher could not resolve several JSON-field and Makefile-to-object links textually. Each was checked against the source, exact identities, and produced artifacts.

| From | To | Via | Status | Details |
|---|---|---|---|---|
| docs/evidence/phase16-sdk-intake.md | fixtures/phase16/sdk-lock.json | Source/package identities, rights and receipt digest | WIRED | Pinned source and package identities agree. |
| fixtures/phase16/contract.json | fixtures/phase16/guest.c | Literal expectation and completion instruction | WIRED | Independent expected bytes agree with the guest output path and named BREAK 13 symbol. |
| fixtures/phase16/Makefile | fixtures/phase16/guest.c | n64.mk compilation/packaging | WIRED | guest.o is the sole object; actual standard target build produced the bound compressed ELF. |
| docs/evidence/phase16-guest-build.md | fixtures/phase16/sdk-lock.json | SDK, package, image and tool provenance | WIRED | Revision and toolchain identity match. |
| fixtures/phase16/run-binding.json | fixtures/phase16/contract.json | Contract digest and completion instruction | WIRED | Contract SHA, BREAK symbol/code/address and bytes match. |
| fixtures/phase16/run-binding.json | docs/evidence/phase16-guest-build.md | ROM digest/size and rights ledger | WIRED | ROM and evidence-ledger digests agree. |
| fixtures/phase16/run-binding.json | fixtures/phase16/manifest.json | Manifest digest and artifact identity | WIRED | SHA-256 matches; manifest entry has matching size/digest. |
| fixtures/phase16/manifest.json | fixtures/manifest.schema.json | Manifest checker/schema | WIRED | The named checker command passes with zero errors. |
| docs/evidence/phase16-guest-build.md | docs/evidence/phase16-sdk-intake.md | Loader derivation, rights and exclusions | WIRED | Shared loader identity and stock/font exclusions agree. |
| docs/evidence/phase16-first-attempt.json | fixtures/phase16/run-binding.json | ROM/build/contract/boot identities | WIRED | Digests and boot object match. |
| docs/evidence/phase16-first-attempt.json | runner/t64_supervisor.c | Production --real invocation/result-v2 | WIRED | Saved argv is the production supervisor path; source identifies and refuses unknown exact fixture identity before input preparation/launch. |
| scripts/digest-sweep.py | tools/digest-sweep/t64_digest_sweep.c | Frozen roster through public digest/admission API | WIRED | Driver compiles/uses the C probe in both pinned trees; receipt contains all witnesses. |
| docs/evidence/phase16-prior-sweep.json | docs/evidence/phase16-prior-profile-roster.txt | Equal ID sets and admission witnesses | WIRED | Roster digest and both exact 29-ID sets match. |
| docs/evidence/phase16-review-wave-1.json | fixtures/phase16/sdk-lock.json | Independent source/tool rights review | WIRED | Receipt records the exact lock/source review and passing disposition. |
| docs/evidence/phase16-review-wave-1.json | docs/evidence/phase16-prior-sweep.json | Two-tree coverage and artifact identities | WIRED | Receipt binds and accepts the 29-profile evidence. |
| docs/evidence/phase16-review-wave-3.json | fixtures/phase16/run-binding.json | Reviewed seal and exact build identities | WIRED | Binding digest and boot object match. |
| docs/evidence/phase16-review-wave-3.json | fixtures/phase16/manifest.json | Local-only artifact identity | WIRED | Manifest digest matches. |
| docs/evidence/phase16-review-wave-3.json | docs/evidence/phase16-guest-build.md | Generated composition and rights | WIRED | Reviewed ROM/header/member rights match the evidence record. |
| docs/evidence/phase16-review-wave-5.json | docs/evidence/phase16-first-attempt.json | Exact attempt receipt and result | WIRED | Receipt SHA-256 matches. |
| docs/evidence/phase16-review-wave-5.json | docs/evidence/phase16-first-run.md | Reproduction and reached-boundary handoff | WIRED | Wave 5 records a passing reproduction and exact refusal boundary. |
| docs/evidence/phase16-review-wave-5.json | docs/evidence/phase16-review-wave-3.json | Earlier review and immutable seal | WIRED | Wave 3 and Wave 5 boot identities match; both receipts pass. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
|---|---|---|---|---|
| docs/evidence/phase16-first-attempt.json | raw_result / process_status | Retained result-v2 and supervisor process capture | Yes; original 529-byte refusal result and exit status are hash-bound | ✓ FLOWING |
| docs/evidence/phase16-prior-sweep.json | base/head coverage rows | Raw probe output from each pinned tree, public profile digest, and actual ROM admission | Yes; private receipt and raw/sorted output hashes match the portable record | ✓ FLOWING |
| fixtures/phase16/guest.c | expected transcript | Independent arithmetic and literal in contract.json | Guest output was not reached in the candidate run; no capture is claimed | N/A for Phase 16’s permitted refusal outcome |

### Behavioral Spot-Checks

| Behavior | Command/evidence | Result | Status |
|---|---|---|---|
| Exact candidate outcome | Saved one-shot invocation in phase16-first-run.md; raw result/hash cross-check | Supervisor exit 1; prelaunch harness-error/refusal; guest tick/instructions 0; runner not launched | ✓ PASS as preserved first-attempt evidence |
| Build reproduction | Read-only cmp of original/reproduction z64 and custom header | Both pairs byte-identical | ✓ PASS |
| Contract, Makefile header gate, and saved-refusal contract | python3 -B scripts/tests/test_phase16_contract.py | 5 focused tests pass: literal/case seal, refusal classification, absent/empty header rejection, and valid header wiring | ✓ PASS |
| Prior-profile guard behavior | python3 -B scripts/digest-sweep.py --selftest-roster | 21 seeded checks pass, including missing/unknown/skip/stop and snapshot mutation refusals | ✓ PASS |
| Changed strict-roster registry parser | Read-only current `registry_at` check against `00fd12eabc26a86b1166d5126ff9a836f43cbf53` and `dfdc46652dd6d8b554682712a0f6d07c569081cf` | Both pinned registries match the exact 29-ID frozen roster | ✓ PASS |
| Phase-local manifest | t64-manifest-check --schema fixtures/manifest.schema.json fixtures/phase16/manifest.json | One local-only entry; zero errors | ✓ PASS |
| Result-v2 contract | build/phase16/native/runner/t64-result-check result build/phase16/first-attempt/result.json | Original saved result accepted | ✓ PASS |

The candidate was not replayed and the ROM was not rebuilt during verification. These checks validate the preserved one-shot observation and existing bytes.

### Probe Execution

No phase-declared or conventional scripts/*/tests/probe-*.sh files were found. No separate probe was required.

### Decision Coverage

No trackable decisions in CONTEXT.md. The decision-coverage gate returned `skipped: true`, `blocking: false`, `total: 0`, and `honored: 0`.

### Test Quality Audit

| Test/evidence | Linked requirement | Active | Disabled | Circular | Assertion level | Verdict |
|---|---|---:|---:|---:|---|---|
| scripts/tests/test_phase16_contract.py | TOOL-01 / RIGHTS-01 | 5 tests | 0 | No | Value and multi-step behavioral assertions | PASS |
| digest-sweep.py --selftest-roster | GATE-07 | 21 checks | 0 | No | Value/behavioral guard assertions | PASS |
| Independent guest contract plus first-attempt record | TOOL-01 / RIGHTS-01 | Contract and one actual captured invocation | 0 | No; expectation is hand arithmetic/literal authored before execution | Exact values and separate guest/host outcome | PASS |

Disabled-test and circular-output scans found no linked test issues. The first attempt did not reach guest execution; Phase 16 explicitly accepts and preserves that earliest refusal. No guest pass/failure claim is made.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
|---|---|---|---|---|
| TOOL-01 | 16-01 through 16-04, 16-06 through 16-08 | Exact stable source/toolchain, recorded recipe, canonical ROM and reviewed evidence | ✓ SATISFIED | Build record, run binding, original/reproduction hash agreement, review gates. |
| RIGHTS-01 | 16-01 through 16-04, 16-06 through 16-08 | Pre-use provenance/rights for tools, boot, linked members and generated assets; unresolved rights stop use | ✓ SATISFIED | Intake and per-member rights ledgers, local-only manifest, pre-use Wave 3 and final Wave 5 passes. |
| GATE-07 | 16-05, 16-06, 16-08 and roadmap ledger | Reconcile selected G3 rows and CARRY-02 dispositions | ✓ SATISFIED | Five selected rows with named phase/plan scopes; remaining rows explicitly disposed; 29-profile baseline passed. REQUIREMENTS.md marks GATE-07 complete. |

No Phase 16 requirement is orphaned from its plans.

### Security and Nyquist Gates

The current Phase 16 security gate is `verified`, with `threats_open: 0` at ASVS L1. The validation record is `validated`, has `nyquist_compliant: true`, and marks Wave 0 complete.

### Advisory (New Scope, Unevidenced)

None. The shared parser change was directly checked against both pinned Phase 16 registry commits and the frozen roster; it produced no new-scope blocker.

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
|---|---:|---|---|---|
| tools/digest-sweep/t64_digest_sweep.c | 179–192 | NULL returns on invalid path/open/read errors | ℹ️ Info | Intentional error exits; they do not stand in for an unimplemented result. |
| Phase 16 evidence files | — | “placeholder” references for the private compile-time IPL3 fallback | ℹ️ Info | The documented one-byte placeholder is intentionally no-payload; Wave 3/5 verify it was not packaged. |
| .planning/ROADMAP.md | 101–102 | Phase checklist leaves 16-01 and 16-02 unchecked while the phase summary says 8/8 complete | ℹ️ Info | GSD reports all eight plans complete and every summary is present; this is a roadmap tracking inconsistency, not a failed success criterion. |

No unreferenced TBD, FIXME, or XXX markers, empty implementations, hardcoded empty output props, or console-log-only implementation were found in the phase implementation files.

### Human Verification Required

No items. This is a build/evidence infrastructure phase with no user-facing interface; all Phase 16 success criteria are verifiable from the retained records.

### Gaps Summary

No unmet Phase 16 success criteria. The candidate’s earliest result is a prelaunch exact-fixture identity refusal: supervisor exit 1, guest tick 0, no runner launch. That is the outcome Phase 16 allows and requires preserving; it is not a guest pass or guest failure. The guest boot/output/completion path remains unobserved and belongs to Phase 17.

The roadmap phase heading reports 8/8 plans complete and REQUIREMENTS.md marks TOOL-01, RIGHTS-01, and GATE-07 complete. Its hand-maintained plan checklist still leaves 16-01 and 16-02 unchecked; the orchestrator can reconcile that tracking display. The stale report is refreshed against the current source and evidence. No guest replay or ROM rebuild was performed.

---

_Verified: 2026-12-05T19:15:47Z_  
_Verifier: gsd-verifier_

