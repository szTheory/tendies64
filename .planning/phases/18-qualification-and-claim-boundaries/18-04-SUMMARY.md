---
phase: 18-qualification-and-claim-boundaries
plan: 04
subsystem: evidence
tags: [n64, libdragon, sweep, continuity, qual-02, portable-receipt, evidence]
requires:
  - phase: 18-qualification-and-claim-boundaries
    provides: pre-registered contract and eight-class inventory (18-01), independent tracer review (18-02), negative controls (18-03)
  - phase: 17-exact-rom-boot-and-bounded-result
    provides: strict 29-ID roster sweep driver and fixture pinning
provides:
  - Additive --portable-out PATH option for the strict sweep driver
  - Before 29-ID continuity receipt at the Phase 18 base with zero changed profiles
affects: [18-qualification-and-claim-boundaries]
actuals:
  tokens: 15000
  tasks: 2
  commits: 2
tech-stack:
  added: []
  patterns:
    - Additive portable-output destination that never moves the existing default
    - Portable record carries the Phase 17 analog fields alongside the legacy shape
key-files:
  created:
    - docs/evidence/phase18-before-sweep.json
  modified:
    - scripts/digest-sweep.py
key-decisions:
  - "Keep docs/evidence/phase16-prior-sweep.json as the default --portable-from destination; only an explicit --portable-out writes a Phase 18-named file."
  - "Accept --portable-out only with --portable-from; refuse empty, absolute, traversing, non-.json, or missing-parent destinations lexically."
  - "Honour the strict receipt's recorded head_registry_policy (exact or superset) when rebuilding the portable record, so the Phase 18 superset run can be published without weakening the roster check."
  - "Run the before sweep with --base fixed at the Phase 15 head 00fd12e… and --head at the Phase 18 base c07a452…, as strict mode requires."
requirements-completed: []
coverage:
  - id: D1
    description: "The driver accepts an explicit portable destination only with --portable-from, refuses unsafe destinations, and keeps the existing default output."
    requirement: QUAL-02
    verification:
      - kind: unit
        ref: "python3 -B scripts/digest-sweep.py --selftest; invalid --portable-out invocation exits 2"
        status: pass
    human_judgment: false
  - id: D2
    description: "The strict sweep from the Phase 15 base to the Phase 18 base observes all 29 roster IDs with zero changed old profiles and zero differences."
    requirement: QUAL-02
    verification:
      - kind: integration
        ref: "docs/evidence/phase18-before-sweep.json: legacy_profiles 29, changed_old_profiles 0, comparison.differences 0"
        status: pass
    human_judgment: false
duration: ~25min
completed: 2026-12-10
status: complete
plan_head_before: f2e9049762197d9054c15892099e500bceb3e219
plan_head_after: 7a81c0ca57117e0dca6cc2d65e042c70252fb16a
commits: 2
---

# Phase 18 Plan 04: Before 29-ID continuity sweep Summary

**The strict roster sweep ran from the fixed Phase 15 base to the Phase 18 base and recorded 29 legacy profiles, 0 changed old-profile identities or digests, and 0 differences, written to a new Phase 18 portable receipt without touching any prior receipt.**

## Performance

- **Duration:** ~25 min (including two driver selftests and a short wait for host load to fall below 8)
- **Started:** 2026-12-10T16:15Z (approximately)
- **Completed:** 2026-12-10T16:35:33Z (last task commit)
- **Tasks:** 2
- **Files modified/created:** 2

## Accomplishments

- Added `--portable-out PATH` to `scripts/digest-sweep.py` as an additive option accepted only with `--portable-from`. It refuses empty, absolute, parent-traversing, non-`.json`, and missing-parent destinations with a `portable`-named error. Existing callers keep the hard-coded default `docs/evidence/phase16-prior-sweep.json`.
- Threaded the destination into the portable writer and extended the record with the Phase 17 analog fields: `legacy_profiles`, `changed_old_profiles`, `phase15_base {commit, tree}`, and `reviewed_head {commit, tree}`, retaining `authority`, `source_revisions`, `roster.ids`, and `comparison`.
- Ran the strict sweep with `--base 00fd12eabc26a86b1166d5126ff9a836f43cbf53 --head c07a45277e78e4e2ae9c8a6625d01e260074838e --roster docs/evidence/phase16-prior-profile-roster.txt --allow-head-registry-superset`: 2763 shared lines, 0 differences, 0 head-only lines, exit 0.
- Wrote and committed `docs/evidence/phase18-before-sweep.json` with 29 roster IDs, 0 changed old profiles, 0 differences, the fixed Phase 15 base object and the Phase 18 head object.
- Confirmed both `docs/evidence/phase16-prior-sweep.json` and `docs/evidence/phase17-prior-sweep.json` remain byte-identical to HEAD, and `sh scripts/pii-scan.sh --tree` reports 0 findings.

## Exact commands

```bash
python3 -B scripts/digest-sweep.py \
  --base 00fd12eabc26a86b1166d5126ff9a836f43cbf53 \
  --head c07a45277e78e4e2ae9c8a6625d01e260074838e \
  --roster docs/evidence/phase16-prior-profile-roster.txt \
  --receipt build/phase16/sweep/run-phase18-before/receipt.json \
  --allow-head-registry-superset

python3 -B scripts/digest-sweep.py \
  --portable-from build/phase16/sweep/run-phase18-before/receipt.json \
  --portable-out docs/evidence/phase18-before-sweep.json
```

## Portable receipt result

| Field | Observed |
|-------|----------|
| `legacy_profiles` | 29 |
| `changed_old_profiles` | 0 |
| `comparison.shared` | 2763 |
| `comparison.differences` | 0 |
| `comparison.head_only` | 0 |
| `phase15_base.commit` | `00fd12eabc26a86b1166d5126ff9a836f43cbf53` |
| `phase15_base.tree` | `55156179222858ff87ad83ee7ec1c975f954f97f` |
| `reviewed_head.commit` | `c07a45277e78e4e2ae9c8a6625d01e260074838e` |
| `reviewed_head.tree` | `fa4a9e824ac8aaedb619cb77d3c064a00fc34185` |
| `roster.ids` | 29 |
| `authority.head_registry_policy` | `superset` |

## Task Commits

1. **Task 1: Add an explicit portable sweep output path** — `9b6f4b5` (feat)
2. **Task 2: Record the before 29-ID continuity sweep** — `7a81c0c` (docs)

## Files Created/Modified

- `scripts/digest-sweep.py` — additive `--portable-out`, destination validation, Phase 17 analog fields, receipt-policy-aware portable rebuild, selftest case.
- `docs/evidence/phase18-before-sweep.json` — before continuity receipt (722 lines).

## Decisions Made

- The default portable destination is unchanged; an explicit `--portable-out` is the only way to write a Phase 18-named receipt. This preserves every existing caller and the committed Phase 16 receipt.
- Destination validation is lexical and repository-scoped before any receipt is read, so an unsafe `--portable-out` is refused even when `--portable-from` names a missing file.
- The portable rebuild reads the strict receipt's `head_registry_policy` and applies the matching authority check. The Phase 18 head is a registry superset (30 IDs, adding `ntsc-cart-4m-libdragon-fontfree-v1`), while the comparison remains the exact 29-ID roster.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking issue] Portable rebuild refused a permitted superset head registry**

- **Found during:** Task 2, building the portable record from the strict receipt.
- **Issue:** `portable_receipt()` hard-coded `check_roster_authority(..., False)`, which requires the head registry to exactly equal the 29-ID roster. The Phase 18 base registry has 30 IDs (the additive `ntsc-cart-4m-libdragon-fontfree-v1`), so the portable rebuild would have refused a sweep that the strict mode had accepted with `--allow-head-registry-superset`. The Phase 17 analog receipt records `head_registry_policy: superset`, so this was a latent gap, not a new policy change.
- **Fix:** Read `roster_authority.head_registry_policy` from the validated strict receipt and pass `True` to `check_roster_authority` only for `superset`; the exact-roster path is unchanged. The roster content, strict-base rule, comparison logic, and fixture pinning were not modified.
- **Files modified:** `scripts/digest-sweep.py`
- **Verification:** the strict sweep exited 0 with 2763 shared lines and 0 differences; the portable rebuild printed `portable receipt: PASS (29 IDs per tree, 0 differences)`; the receipt assertions and both selftests pass.
- **Committed in:** `9b6f4b5`

## Issues Encountered

- Host 1-minute load was 9.42 on entry to Task 2, above the precondition's 8.0 ceiling. Per the precondition and the prior plan's precedent, no sweep ran until a read-only monitor observed 7.14. The immediately-before run check read 6.89. No limit was widened and no run was repeated.

## Known Stubs

None.

## Threat Flags

None — one driver option and one evidence JSON; no new network, auth, or trust-boundary surface. `--portable-out` is lexical, repo-relative, and mutually exclusive with a sweep, and the Phase 16/17 receipts were hash-verified unchanged.

## Verification Results

- Task 1 exact verify: `python3 -B scripts/digest-sweep.py --selftest` exits 0 (identical trees 0 differences, seeded edit detected on only the state-20 IDs, symbolic base refused, 6/6 invalid portable destinations refused); the invalid `--portable-out ../escape.json` invocation exits 2 with a `portable` error.
- Task 2 exact verify: `--selftest` exits 0; receipt asserts `legacy_profiles 29`, `changed_old_profiles 0`, `comparison.differences 0`, the Phase 15 base commit, a `c07a452…` head, and 29 roster IDs; `docs/evidence/phase16-prior-sweep.json` SHA-256 equals `git show HEAD:…`.
- `docs/evidence/phase17-prior-sweep.json` is unchanged (never written).
- `sh scripts/pii-scan.sh --tree`: `findings=0`.
- Sweep status: `pass` with 2763 shared lines, 0 differences, 0 head-only lines.

## Next Phase Readiness

- The before continuity receipt is committed and the driver can write the later after-sweep receipt to a separate Phase 18 path.
- QUAL-02 remains open: the after sweep, fresh ASan/UBSan evidence, and the preflight/hosted checks are not part of this plan.
- No guest, emulator, hosted run, push, tag, or release was performed.

---

*Phase: 18-qualification-and-claim-boundaries*
*Completed: 2026-12-10*

## Self-Check: PASSED

- FOUND: docs/evidence/phase18-before-sweep.json
- FOUND: .planning/phases/18-qualification-and-claim-boundaries/18-04-SUMMARY.md
- FOUND: 9b6f4b5
- FOUND: 7a81c0c
