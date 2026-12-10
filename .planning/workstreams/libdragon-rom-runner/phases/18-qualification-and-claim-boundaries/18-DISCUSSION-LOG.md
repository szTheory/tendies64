# Phase 18: Qualification and Claim Boundaries - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-10
**Phase:** 18-qualification-and-claim-boundaries
**Areas discussed:** Qualifying bound and claim stance

---

## Qualifying bound and claim stance

| Option | Description | Selected |
|--------|-------------|----------|
| Add long-form bound | Keep the sealed 600,000 interactive cap untouched. Add a separate Phase 18 qualifying contract at 3,125,000 ticks, derived from a stated 50 ms guest-time target (2.8x the measured completion). Run one qualifying guest run and claim it. Existing sealed hashes stay intact. | ✓ |
| Stay diagnostic-only | Do not add or change a bound. Keep every guest claim diagnostic and non-qualifying under the recorded 2,000,000-tick ceiling. Phase 18 completes with no qualifying pass, and no claim that the guest meets a qualifying bound. | |
| Re-pin the 600,000 cap | Replace the sealed qualifying cap with the measured completion tick plus margin. Breaks the three sealed fixture/binding hashes and carries the memo's flagged risk of tuning the bound to the result it is meant to test. | |
| Drop the tick bound | Qualify on wall-clock plus a determinism check instead of guest ticks. Contradicts the deterministic guest-tick contract and the project's separation of guest time from host clocks; not recommended. | |

**User's choice:** Add long-form bound (Recommended)
**Notes:** The exact guest completed at 1,124,127 guest ticks. The model guest tick is one RSP cycle at 62.5 MHz (16 ns), so the completion is 17.99 ms and the sealed 600,000-tick interactive cap is 9.6 ms. The long-form target is 50 ms of guest time, which is 3,125,000 ticks and 2.78x the measured completion; it is pre-registered in the Phase 18 contract before the qualifying run so it cannot be fitted to the result. The existing 4,000,000-tick long cap already covers this value. The claim must state that the artifact does not meet the 600,000-tick interactive cap.

---

## Decided autonomously

[auto] [Receipt] — Q: "Extend the attempt-12 receipt or write a new Phase 18 receipt?" → Selected: "Write a new `docs/evidence/phase18-qualification.json` that references attempt 12 and the qualifying run." (reversible technical — decided autonomously: adding a new evidence file is reversible; no published contract or sealed identity changes)
[auto] [Controls] — Q: "Where should new negative controls live?" → Selected: "Extend the existing runner/core control harnesses and register or bind them explicitly; add no new dependency." (reversible technical — decided autonomously: test-file layout is local and cheap to change)
[auto] [Sweep] — Q: "Reuse the Phase 17 sweep receipt or rerun?" → Selected: "Rerun before and after over the 29 registered IDs." (reversible technical — decided autonomously: a rerun only adds evidence and leaves prior receipts intact)
[auto] [Hosted evidence] — Q: "Should the guest run on hosted CI?" → Selected: "No; keep the local-only lane and use hosted regression job IDs as separate evidence." (reversible technical — decided autonomously: this follows the existing rights/local-only decision and changes no artifact)
[auto] [Claim location] — Q: "Correct `docs/claims/v13.md` in place or add `docs/claims/v14.md`?" → Selected: "Add `docs/claims/v14.md` for the new artifact and correct the live limits in `docs/profile-limits.md`; preserve the v1.3 block." (reversible technical — decided autonomously: new docs are additive and reversible)
[auto] [Bound arithmetic] — Q: "Which clock converts ticks to guest time?" → Selected: "62.5 MHz model RSP cycle (16 ns per tick), as the code and prior evidence state." (reversible technical — decided autonomously: correcting arithmetic before writing changes no artifact)

## Claude's Discretion

- Exact plan slicing, control naming, receipt schema field names, sanitizer subset composition and hosted-job selection, within the plan caps and evidence rules.

## Deferred Ideas

Runner state-27 export/import implementation, hosted guest execution, hardware-accuracy or broad-compatibility claims, visible-video output, v1.5 scope, LibFuturo adapter work, performance optimisation, D2/D5/D6/D8 owner decisions, and the bulk dated-text cleanup remain outside this phase.
