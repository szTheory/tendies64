# Phase 13: Corpus and Queue Transport - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md; this log preserves how they were reached.

**Date:** 2026-12-01
**Phase:** 13-corpus-and-queue-transport
**Areas discussed:** gate and process tooling, microcode corpus, ABI 1.1 profiles and state, RSP behavior and queue tracer

---

## Method

No owner question was asked: `.planning/AUTONOMY.md` directs a decision-focused fan-out, one synthesized recommendation and no re-asking of choices locked in the fan-out synthesis. Four read-only research agents (one per decision cluster) wrote the `13-LENS-*.md` reports; the orchestrator synthesized CONTEXT.md; an independent adversarial pass then reviewed the draft against the reports, the roadmap and the code.

## Adversarial pass: changes made to the draft

- Redacted upstream text (a data banner with author handles) from one report before the first commit; added a no-upstream-bytes rule.
- Added the plan ceiling (17 for Phase 13, 9 for Phase 14, 14 for Phase 15) and the 12-initial rule.
- Corrected the corpus build target wiring (custom targets are not built by default) and recorded the mirror interpretation.
- Completed the header edit list (two stale comments) and the state 27 additions (SetZImage and importer depth range).
- Required the RSP-07 exclusion to be written into REQUIREMENTS, ROADMAP and the VER-08 limits.
- Added register-access ledger rows, the VADPCM backlog entry, and the regression-pin label for provisional ids and for two re-derivable literals.
- Attacks that found nothing: VADPCM cut reachability, pinned oracle hashes, extra owner stops.

## Decided autonomously

[auto] [Gate] — Q: "Where do the Phase 10-12 records move and how are readers re-pointed?" → Selected: "milestones/v1.2-phases/, one atomic commit with the re-pointing" (costly to undo: closed harnesses read the paths)
[auto] [Gate] — Q: "How is the inventory selftest bounded?" → Selected: "constant 18 ctest processes, self-asserted" (reversible)
[auto] [Gate] — Q: "One preflight and one plan lint?" → Selected: "new scripts/preflight.sh and scripts/lint-plans.py; old preflights frozen" (reversible)
[auto] [Corpus] — Q: "Manifest shape and destination?" → Selected: "20 appended rows, ignored build/fixtures/ucode" (costly to undo: manifest identities are bound later)
[auto] [Corpus] — Q: "Second URL?" → Selected: "mirror on transport failure only, hash-verified" (reversible)
[auto] [Corpus] — Q: "Ledger cut for compressed-audio words?" → Selected: "cut in writing, raw PCM channel set for AUD-04" (reversible: new-profile work can add the encodings)
[auto] [ABI] — Q: "Header edit scope and version?" → Selected: "one edit, ABI 1.1, package 1.1.0 as identity, no tag" (one-way: bound public ABI record)
[auto] [ABI] — Q: "Profile family and state?" → Selected: "si-v3 family, descriptor 14, model 22, state 27, container 3, provisional list" (one-way after the Phase 15 close)
[auto] [RSP] — Q: "BREAK, status bits, arbitration?" → Selected: "next-PC resume, bits 25-31 ignored, beat-priority policy v1, self-overwrite refusal kept" (costly after the freeze)
[auto] [RSP] — Q: "Tracer shape?" → Selected: "one authored guest ROM, offsets 0-255, two negative controls" (reversible)

## Claude's Discretion

Plan boundaries and unnamed test files.

## Deferred Ideas

Compressed-audio (VADPCM) mixing; RSP set-plus-clear status write behavior.
