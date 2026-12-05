---
phase: 17-exact-rom-boot-and-bounded-result
plan: "09"
subsystem: testing
tags: [phase17, profile-continuity, evidence-review, libdragon, local-only]
requires:
  - phase: 16
    provides: Exact local font-free libdragon ROM, frozen profile roster, and original attempt evidence
  - phase: 17 plan 07
    provides: Independently reviewed source and corrected executable identity seal
  - phase: 17 plan 08
    provides: Preserved sole supervisor invocation and nonpassing prelaunch outcome
provides:
  - Strict continuity receipt for the prior 29 profiles and one exact additive descriptor
  - Independent review receipt accurately classifying the sole attempt as prelaunch usage failure
affects: [phase17 qualification, phase18 gate]
actuals:
  tokens: 7931 # 31,724-character unified diff from plan_head_before through plan_head_after, divided by four
  tasks: 2
  commits: 3
plan_head_before: 9571c8b5dfdff1f881351833b82cec18c9cd6d8f
plan_head_after: a05d59b9191f048415b1c1220a77edb8bc11e514
tech-stack:
  added: []
  patterns: [Strict profile-roster comparison with a deliberate additive registry allowance, exact-commit header-macro parsing]
key-files:
  created:
    - docs/evidence/phase17-prior-sweep.json
    - docs/evidence/phase17-review-wave-7.json
  modified:
    - scripts/check-provisional-profiles.py
    - scripts/digest-sweep.py
key-decisions:
  - Keep the frozen 29-profile roster unchanged and admit only ntsc-cart-4m-libdragon-fontfree-v1 as the additive descriptor.
  - Treat the sole Plan08 invocation as a prelaunch harness usage error; its run budget is consumed and a retry needs a new owner decision.
  - Preserve the nine historical P-PRIVATE-PATH findings without history rewriting; the current tree remains clean.
  - Keep all Phase17 requirements open or partial and do not release Phase18 without actual guest/boot evidence.
patterns-established:
  - Resolve profile identity macros through local headers in registry validation against exact source commits.
  - Separate independent evidence-review verdict from the phase qualification status.
requirements-completed: []
requirements-partial: [BOOT-05, RUN-08, RUN-09, CORE-08]
coverage:
  - id: D1
    description: "The frozen prior profile roster retains all descriptor and admitted-state digests, with exactly one additive profile."
    verification:
      - kind: other
        ref: "docs/evidence/phase17-prior-sweep.json and its hashed local receipt"
        status: pass
    human_judgment: false
  - id: D2
    description: "The one-shot attempt is independently classified as a prelaunch usage failure, and the phase remains blocked."
    verification:
      - kind: other
        ref: "docs/evidence/phase17-review-wave-7.json"
        status: pass
    human_judgment: false
duration: 52min
completed: 2026-12-05
status: complete
---

# Phase 17 Plan 09: Prior-profile continuity and attempt review

**All 29 prior profile and admitted-state digests match, exactly one font-free profile is added, and the sole attempt is confirmed as a prelaunch usage failure.**

## Performance

- **Duration:** 52 minutes
- **Started:** 2026-12-05T16:22:17Z
- **Completed:** 2026-12-05T17:14:38Z
- **Tasks:** 2
- **Files modified:** 5

## Accomplishments

- Compared the frozen Phase15 roster against the committed Phase17 source using the strict 29-ID sweep with `--allow-head-registry-superset`. All 29 profile digests and all 29 admitted-state digests match; the only registry addition is `ntsc-cart-4m-libdragon-fontfree-v1`. The sweep has 2,763 shared output lines and zero differences or head-only output rows.
- Independently reviewed the exact Plan08 evidence interval `16890d0e58f9510805530f087ca8ad6cbf2622e5` to `5a87818c909c5f10b75822dbd3a73c34070e3bed`. The duplicate `--real` and `--real-run-v1` flags caused the supervisor to exit 2 during argument parsing before child creation. Only a valid legacy `t64.result` v2 usage record exists; the strict v1 report, `run.meta`, and guest capture are absent. No guest progress or pass was observed.
- Reconciled the committed Plan07 source seal (implementation wave 5) separately from the Plan08 attempt wave. The independent review matched the corrected source and executable pins, the Phase16 attempt receipt, root fixture manifest, and oracle authority/request identities.
- Fixed the profile-registry helper’s header-macro parsing gap and the resulting macro-ID diagnostic. Focused helper checks and `repo.provisional-profiles` passed; no machine behavior changed. The independent reviewer rechecked the final helper tip at `0d926eb`.

## Evidence identities

- Independent review: verdict `pass`, `open_blockers: []`, `phase_status: blocked`; Plan08 interval `16890d0e58f9510805530f087ca8ad6cbf2622e5` → `5a87818c909c5f10b75822dbd3a73c34070e3bed`, tree `60f333190950fa50b3e761b63d544468751bf737`.
- Attempt SHA-256: `93db5a96cb169aff8f9d2e66a01dd612b491b0168b58ac3ada5ca1b0b44afee1`.
- Portable continuity receipt SHA-256: `34b41ee6f803dabaa757bcbe626591110f95415e9fef5aa6ce794a6dec285726`; underlying strict 29-ID comparison receipt SHA-256: `9f9f6b6cca9dedee4d7959bf3dded473ed1a26b1550943beb334c701f4af7ca5`.
- The review receipt also records the separate Plan07 wave-5 source seal, corrected source/binary pins, Phase16 attempt receipt, and root manifest/oracle identities.

## Task Commits

1. **Task 1: Reconcile committed source and prior profile evidence** — `3217648` (`fix(17-09): parse profile IDs from local headers`)
2. **Task 2: Review the complete attempt evidence without running the candidate again** — `a05d59b` (`docs(17-09): seal attempt and continuity review`)

Follow-up diagnostic correction: `0d926eb` (`fix(17-09): report resolved profile id`). Root owns the final summary and planning-state commit.

## Files Created/Modified

- `docs/evidence/phase17-prior-sweep.json` — Portable receipt with the exact prior roster, unchanged profile/state digests, and additive registry identity.
- `docs/evidence/phase17-review-wave-7.json` — Independent review verdict, exact Plan08 evidence interval, source seal, attempt hashes, continuity hashes, and root identity pins.
- `scripts/check-provisional-profiles.py` — Resolves descriptor ID string macros from local quoted headers and tests diagnostics for macro-backed IDs.
- `scripts/digest-sweep.py` — Loads local quoted headers at the exact Git commit when comparing profile registries.
- `.planning/phases/17-exact-rom-boot-and-bounded-result/17-09-SUMMARY.md` — This plan summary.

## Decisions Made

- Keep `BOOT-05`, `RUN-08`, `RUN-09`, and `CORE-08` partial/open. A pass verdict on the evidence review does not establish guest boot, guest output, or Phase17 qualification.
- Do not retry the candidate. The single authorized supervisor invocation was consumed before guest launch; another attempt requires a new owner decision and a separate plan.
- Keep Phase18 gated until Phase17’s must-haves genuinely pass.
- Preserve the nine historical private-path scan findings as workstation absolute paths in old summaries. Current-tree PII findings remain zero; no history rewrite was made.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Updated the profile checker for header-defined profile IDs**
- **Found during:** Task 1
- **Issue:** The existing `repo.provisional-profiles` check failed closed because it could not resolve `.profile_id = T64_PHASE17_PROFILE_ID` from a quoted local header.
- **Fix:** Resolve local quoted-header string macros at the source revision being checked, and add selftests for macro-backed IDs.
- **Files modified:** `scripts/check-provisional-profiles.py`, `scripts/digest-sweep.py`
- **Verification:** Helper selftest/check passed; focused `repo.provisional-profiles` CTest passed; strict 29-ID sweep passed.
- **Committed in:** `3217648`.

**2. [Rule 1 - Bug] Kept the resolved profile ID in the descriptor-version diagnostic**
- **Found during:** Task 2 independent review
- **Issue:** The new diagnostic path printed `None` when a macro-backed profile ID had an unreadable descriptor version.
- **Fix:** Interpolate the resolved `profile_id` and add a selftest for the diagnostic.
- **Files modified:** `scripts/check-provisional-profiles.py`
- **Verification:** Helper selftest/check and focused CTest passed; the independent reviewer rechecked the committed final tip with no blockers.
- **Committed in:** `0d926eb`.

**Total deviations:** 2 auto-fixed issues. Both were limited to the registry validation helpers; machine behavior and ABI were unchanged.

## Issues Encountered

- Preflight reached the history PII scan after current-tree PII returned zero, then stopped on nine history-only `P-PRIVATE-PATH` findings: eight in `4e17508` and one in `7cfefdd`. These are old absolute workstation paths in summaries. The owner’s scoped exception remained in force; no history rewrite, push, publication, or additional candidate run occurred.
- The first fast profile/ABI batch was 14/15 because of the checker parse limitation. The failing check passed after the helper fix; the strict sweep also independently confirmed the exact 29/30 registry delta and digest continuity.

## User Setup Required

None.

## Next Phase Readiness

The Phase17 evidence-review and profile-continuity deliverables are complete. Phase17 itself remains **blocked**: the sole supervisor invocation failed before guest launch, no guest progress was observed, and the retry budget is exhausted. All four requirements remain partial/open. A new owner decision is required before any separately planned candidate retry; Phase18 is not released.

## Self-Check: PASSED

- The prior-profile receipt and independent review receipt exist and match their recorded SHA-256 identities.
- The independent review tree matches the reviewed commit; attempt and continuity hashes match the underlying evidence.
- Task commits `3217648`, `0d926eb`, and `a05d59b` are present in the execution history.
- Phase17 remains blocked, requirements remain partial/open, and Phase18 remains gated.

---
*Phase: 17-exact-rom-boot-and-bounded-result*
*Completed: 2026-12-05*
