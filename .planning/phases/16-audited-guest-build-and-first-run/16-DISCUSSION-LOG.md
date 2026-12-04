# Phase 16: Audited Guest Build and First Run - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-04
**Phase:** 16-audited-guest-build-and-first-run
**Areas discussed:** delivery boundary; source, build and artifact custody; first-run contract; carry-in ownership

---

The v1.4 owner scope, STATE.md decisions, ROADMAP.md success criteria, and the existing decision-focused v1.4 fan-out synthesis resolve the phase's product and one-way choices. No new user preference or hard-to-reverse decision was needed, so no question was presented. Repeating the existing multi-cluster fan-out would not change the recommendation or evidence plan. The remaining internal choices below are reversible and recorded in CONTEXT.md.

## the agent's Discretion

Select task-local ignored storage for generated outputs, preserve the first exact attempt outcome, and keep early verification limited to checks required to authorize and observe that attempt.

## Deferred Ideas

No new deferred ideas; existing out-of-scope boundaries are listed in CONTEXT.md.

## Decided autonomously

[auto] [Evidence storage] — Q: "Where should generated ROM and build outputs live?" → Selected: "Ignored, task-local build output; portable manifests and sanitized evidence in the repository." (reversible technical — the local storage arrangement is cheap to change)
[auto] [First attempt] — Q: "How should a refusal or incomplete first run be handled?" → Selected: "Preserve the earliest exact result and carry the reached refusal into Phase 17." (reversible technical — this retains evidence without changing the public contract)
[auto] [Verification scope] — Q: "Should this phase broaden tests or add infrastructure before observing the guest?" → Selected: "Run only the cheap rights, identity, inventory and actual-entry checks needed to authorize and capture the first attempt." (reversible technical — additional local checks are easy to add when a concrete gap appears)

## Owner decision during plan review

Plan review found that the canonical fixture manifest is pinned by an owner-gated oracle-authority check, while the project also requires a manifest entry for each ROM fixture. The owner selected a schema-conformant phase-local `fixtures/phase16/manifest.json` for the single ignored local-only candidate. The root `fixtures/manifest.json` and oracle-request identity remain unchanged; the new artifact is not registered or distributed. This choice is recorded in CONTEXT.md and implemented by Plan 16-03.
