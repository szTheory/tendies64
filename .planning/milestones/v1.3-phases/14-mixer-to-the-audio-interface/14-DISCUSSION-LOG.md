# Phase 14: Mixer to the Audio Interface - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md; this log preserves how they were reached.

**Date:** 2026-12-01
**Phase:** 14-mixer-to-the-audio-interface
**Areas discussed:** channel set and expectation derivation, guest authoring scope, refusals and cut rules, AUD-05 source, VER-07, PERF-01, ABI and profiles, plan budget, claim wording, host and gate rules

---

## Method

No owner question was asked: the run is unattended and `.planning/AUTONOMY.md` directs taking the
synthesized recommendation and not re-asking choices locked in the roadmap or the fan-out synthesis.
This was one smart-discuss pass by a single agent. No fan-out lens agents were run for this phase (the
v1.3 fan-out of 2026-12-01 already covers it; its `lens-paths.md` is the main input). Nothing was built, run
or fetched during this pass. The only reads were of project files and of the pinned corpus files already in the
ignored build directory (the mixer source, read for its channel record layout, command shape, core
selection and the location of the compressed-audio instructions; nothing from it was copied). An adversarial
self-check of the draft against the roadmap, the ledger and the code followed the first draft.

## Facts established from the record (not from memory)

- The ledger holds 11 mixer refusals plus one run-time LTV row, all in the compressed-audio routine, all cut.
  A grep of the mixer source confirms the vector-table load and the element loads and VSAR reads appear only
  in that routine; the mixing path uses vector multiply, accumulate and add forms, scalar loads and stores.
- Open ledger rows that Phase 14 can resolve: two IMEM-descriptor-destination rows (phase 14) and, for the
  mixer path, observed rows for the JR targets and the DMA RDRAM spans (the n/a rows stay open for Phase 15).
- Current AI behavior raises the interrupt only on the queue's full-to-not-full transition (promotion).
  The only net change AUD-05 needs on the family is the raise at a start from idle.
- `core/t64_ai.c` has 19 sealed function bodies in `scripts/check-rsp-no-hle.py`; the SP and RSP files
  carry the identifier-word rule, the AI file does not.
- The runner import is limited to state 25 and `runner/t64_real.c` is in the closed audio qualifier's bound
  file list; the runner raw-capture check is bound to the Phase 8 audio fixture.
- `scripts/lint-plans.py` counts plan files against 15; the 9-plan budget is a record rule.

## Adversarial self-check: changes made to the draft

- Added the expectation-model independence rule (no code shared with the core, selftest against hand rows,
  exact comparison, correction-only edits, no expectation edit in a commit that edits core C).
- Made the two compare points explicit (RDRAM output and AI packets) after seeing that the runner bundle
  cannot carry the mixer ROM; the observer packet API is what the bundle copies.
- Added the 9-channel set so the large mixer core is exercised, the unaligned-output and settings round-trip
  cases (both are branches of the pinned microcode), and kept stereo-flag waveforms out.
- Replaced "cut the variants" alone with a ladder, flagging the part that goes beyond the written cut order
  (narrowing the set) as an open item with a stop for the minimal sets.
- Held the plan count at 9 with a reserved fix slot, found the lint's cap does not enforce 9, and recorded it.
- Required VER-07 cut classes to be asserted preconditions so the test cannot pass without in-flight state.
- Corrected a draft sentence that put the identifier-word rule on the AI file.
- Attacks that found nothing: VADPCM reachability from the mixing path, a need for a new state member
  (the Phase 13 re-check table already covers AUD-05 and the mixer), a header edit.

## Decided autonomously

[auto] [Expectation] - Q: "How is the expected PCM derived?" -> Selected: "authored independent model plus hand anchors and a literal expected file, committed before any guest or run; exact equality" (reversible)
[auto] [Channel set] - Q: "Which channels?" -> Selected: "A1 one 16-bit, A2 three mixed 16/8-bit with hard pan and saturation row, A3 nine channels for the large core; unit step, no loop; variants (steps 0.5, 2.0, 1.25 and loop) in one trailing plan" (reversible)
[auto] [Guest] - Q: "Guest scope?" -> Selected: "copy of the qtrace builder and guest pattern, authored only, mixer loaded by the kernel overlay path, CPU-programmed AI from KSEG1, observer packet API as the raw capture" (reversible)
[auto] [Refusals] - Q: "Which mixer refusals are resolved?" -> Selected: "none of the 11; all stay cut with VADPCM; resolve the IMEM-destination rows and add observed mixer rows" (reversible)
[auto] [Cut rule] - Q: "What happens at two failed fixes?" -> Selected: "cut the variants plan; narrow only A3, unaligned or settings round trip; stop for A1 and A2, AUD-05, VER-07, PERF-01" (reversible; the narrowing is an orchestrator addition, open item O-4)
[auto] [AUD-05] - Q: "Which source and what behavior?" -> Selected: "n64brew Audio Interface page (secondary, repo-recorded) plus the vendor header falling edge; raise at idle start, keep the promotion raise; read the page once at an oldid; unverified wording is labelled, not an owner stop" (costly after the Phase 15 close)
[auto] [VER-07] - Q: "Runner or core import for state 27?" -> Selected: "core level through the public functions; no runner edit; limit recorded" (reversible)
[auto] [PERF-01] - Q: "Script semantics and home?" -> Selected: "one script outside the gate, numbers only when digest and tick equal pins, five runs, one sampling profile with a sanitized committed summary" (reversible)
[auto] [ABI] - Q: "Header, ids, state?" -> Selected: "no header edit, no new id, no state change; a new id would need ABI 1.2 and is a blocker" (one-way record boundary)
[auto] [Budget] - Q: "Plan list?" -> Selected: "9 slots: AUD-05, model and guest, run, review A, VER-07, PERF-01, variants, review B, one reserved fix slot" (reversible)
[auto] [Host] - Q: "Load and gate rules?" -> Selected: "load above 8 waits up to 30 minutes, two attempts, never widen a limit, hosted x86_64 authoritative, one rerun of a red head" (AUTONOMY table)

## Claude's Discretion

Plan boundaries, file names, waveform and volume values, render length, DACRATE and BITRATE values and
the VER-07 cut ticks (each within the stated rules).

## Deferred Ideas

Compressed-audio (VADPCM) mixing (AUD-06); runner state 27 import; a runner raw-capture route for the mixer;
stereo-flag waveforms; the 8 KiB AI address carry; any hardware-measured audio claim.

## Orchestrator adjudication
- O-4 accepted: the requirement text says "for a named channel set", so a written cut that narrows A3, the unaligned case or the settings round trip, with the claim naming only what passed, stays inside AUD-04. A1/A2, AUD-05, VER-07 and PERF-01 blockers stop the run.
- O-5: the plan-checker holds the 9-plan budget; lint-plans keeps its caps of 15 and 12.
- O-8: GATE-03/GATE-06 ticks and the STATE focus line were done at the Phase 13 transition.
