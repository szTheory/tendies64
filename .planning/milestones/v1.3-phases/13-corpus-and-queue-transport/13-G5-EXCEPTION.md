# Phase 13 G5 plan-budget exception

Recorded 2026-12-01 by the Phase 13 planning pass. Phase 13 plans 13-01 to 13-16 are all planned in
one pass (the decision of the planning request), so plans 13-13 to 13-16 are above the 12-plan
initial cap and plan 13-16 is above the 15-plan total cap. Plan 13-17 is an unwritten defect
reserve and is not part of this record. The 4-task cap, the no-decimal rule, the pinned-oracle
rule, the private-path rule and the 40-plan milestone cap are never excused by this record.

The exception covers the initial-set overrun for plans 13-13 to 13-16; the research suggestion of a
later gap_closure pass was not taken, because gap_closure is for verification gaps, not for planning
arithmetic.

Each line below names one over-cap plan, one never-cut requirement id that the plan's
`requirements` frontmatter also lists, and the reason. The never-cut list itself lives in
`scripts/lint-plans.py` (plan 13-02); this record cannot declare it.

```g5-exception
phase: 13
max_plans: 17
max_initial: 12
date: 2026-12-01
13-13 UCODE-01 independent review of the corpus cluster (UCODE-01 to UCODE-03) and the gate cluster, in scratch clones
13-14 RSP-08 queue tracer authoring: authored guest, oracle and expectations committed before any run
13-15 RSP-08 queue tracer run on the new profile with coverage assertions and controls
13-16 API-08 independent review of the ABI, state and RSP clusters and the tracer, with the full gate in a scratch clone
```
