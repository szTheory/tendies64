---
phase: 17-exact-rom-boot-and-bounded-result
plan: "10"
subsystem: testing
tags: [phase17, local-only, attempt-02, bounded-result]
requires:
  - phase: 17 plan 09
    provides: Independent review of attempt 01 and prior-profile continuity
provides:
  - Portable receipt and local raw evidence for one corrected invocation
  - Explicit argument-validation cause and no-guest classification
affects: [phase17 qualification, phase18 gate]
tech-stack:
  added: []
  patterns: [One-use local intent with exact process/report hashes]
key-files:
  created:
    - docs/evidence/phase17-attempt-02.json
    - docs/evidence/phase17-attempt-02-status.md
  modified: []
key-decisions:
  - The owner-authorized attempt-02 used one mode selector but was still refused before child launch because required fixture identity flags were absent and --capture-out is forbidden in the v1 path.
  - The attempt authorization is consumed. No further candidate invocation is allowed without a new owner decision and separate plan.
requirements-completed: []
requirements-partial: [BOOT-05, RUN-08, RUN-09, CORE-08]
coverage:
  - id: D1
    description: "Exact pre-use pins and candidate-free refusal checks pass before the one local invocation."
    verification:
      - kind: other
        ref: "build/phase17/preflight-plan10/"
        status: pass
    human_judgment: false
  - id: D2
    description: "Attempt 02 is preserved as a strict v1 prelaunch argument refusal with no guest progress."
    verification:
      - kind: other
        ref: "docs/evidence/phase17-attempt-02.json and ignored raw files"
        status: pass
    human_judgment: false
metrics:
  duration: 32min
  completed: 2026-12-05
  commits: 1
  plan_head_before: e2faa5b467cae7f34c01a1798a6738f288c30c54
  plan_head_after: 115db2b4d4687689c3ece85941c3da3189ef2fa0
actuals:
  tasks: 2
  commits: 1
  files: 2
status: complete
---

# Phase 17 Plan 10: Corrected local attempt summary

**The one corrected invocation is preserved as a prelaunch argument-validation refusal; no guest ran.**

## Accomplishments

- Rechecked the exact executable, ROM, manifest, binding, contract, root-manifest, oracle, and rights-ledger hashes. The current-tree PII scan found zero issues; rights and provenance scans passed. The candidate-free admission control passed 208 checks with no failures and no machine advance. The host load was 7.88 immediately before launch, below the project limit.
- Used the owner's post-review authorization for exactly one local invocation in a fresh mode-0700 directory. It removed the duplicate `--real` flag and supplied only `--real-run-v1` as the mode selector. The process returned exit 2 immediately.
- Retained a structurally valid `t64.real-run` v1 refusal report; the reviewed result checker accepted it. The report records host status `refused`, guest verdict `not-observed`, zero guest ticks, zero retirements and no milestones. No child, `run.meta`, or guest capture exists.
- Independently inspected the parser path. The attempted argv omitted required `--fixture-id` and `--fixture-sha256`, and supplied `--capture-out`, which the Phase 17 v1 binding check refuses. The parser writes the refusal report and returns before the guest-launch function.
- Preserved attempt 01 unchanged. The current tree remains clean for PII, rights and provenance; the nine old history-only private-path matches remain untouched under the scanner's no-rewrite rule.

## Evidence

- Portable receipt: [phase17-attempt-02.json](../../../docs/evidence/phase17-attempt-02.json), SHA-256 `1f72d00b079c19974442b0011cbb9d249a426880dd8414f7bef3fecac6f74c45`.
- Run status: [phase17-attempt-02-status.md](../../../docs/evidence/phase17-attempt-02-status.md).
- Ignored local input, one-use intent, result, checker output, supervisor streams and process observation remain under `build/phase17/attempt-02/`. No ROM, ELF or raw attempt payload was committed.
- The strict report checker returned success for the report format; that does not make the guest verdict pass. The runner did not start.

## Issues encountered

**The corrected command was still invalid.** Source inspection shows that `--fixture-id` and `--fixture-sha256` are required in the supervisor option table (`runner/t64_supervisor.c:731-742`), the Phase 17 binding checks reject `--capture-out` (`:1077-1102`), and the parse-error path returns 2 before `real_phase17_supervise` (`:3120-3135`). The receipt records the exact argv and these source references. The one additional invocation authorized after Plan 09 is consumed; no retry was made.

The first intent-writing helper also stopped before launch after reading the wrong source-revision key. The staged input remained the only artifact in the attempt directory and matched the independently authored 54-byte schedule. The corrected intent records this setup event; the supervisor had not started.

## Next phase readiness

Plan 11 must independently review the exact attempt receipt, raw files and parser cause. Phase 17 requirements remain partial/open, and Phase 18 stays gated because neither attempt reached guest execution. Any additional candidate invocation requires a new owner decision and separate plan.

## Self-check

- Attempt 02 receipt and status are committed; the ignored result hash matches the receipt.
- The strict report checker accepted the report, while the supervisor exit and report both remain non-passing.
- No child or guest ran; attempt 01 remains unchanged; no further candidate invocation was made.

---
*Phase: 17-exact-rom-boot-and-bounded-result*
*Completed: 2026-12-05*
