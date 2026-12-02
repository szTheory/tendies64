# Phase 15: rdpq Command Stream and Close - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md; this log preserves how they were reached.

**Date:** 2026-12-02
**Phase:** 15-rdpq-command-stream-and-close
**Areas discussed:** expectation derivation, DPC behaviour, the rdpq guest and detached images, refusals and the cut, the triangle reference, VER-08 claims, CARRY-02, the cold gate budget, ABI and provisional ids, plan budget and lint caps, milestone lifecycle, host and gate rules

---

## Method

No owner question was asked: the run is unattended and `.planning/AUTONOMY.md` directs taking the
synthesized recommendation and not re-asking choices locked in the roadmap or the fan-out synthesis.
This was one smart-discuss pass by a single agent. No fan-out lens agents were run for this phase (the
v1.3 fan-out of 2026-12-01 already covers it; its `lens-paths.md` and the Phase 13 and 14 records are the
main inputs). Nothing was built, run or fetched during this pass. The reads were project files, the
`rdpq` overlay source in the ignored corpus directory (read for its command table, saved-state fields and
which commands are passthrough; nothing was copied), and three read-only `gh` and `uptime` queries: the
hosted job times of the Phase 14 head and the host load. An adversarial self-check of the draft against
the roadmap, the ledger, the lint and the claims checker followed the first draft.

## Facts established from the record (not from memory)

- The ledger holds 29 `rdpq` word rows open: 28 triangle-assembly rows (19 VMOV and VRCP-family
  destination bits, 8 VSAR raw elements 8 and 9, 1 LDV element 4, all in one routine and its two helper
  labels) and 1 DPC END row (VID-08). The kernel holds three more open DPC rows (two END, one START while
  busy). Open REGISTER rows also remain for the `rdpq` IMEM destination log and the two kernel n/a rows
  (JR targets, DMA spans) that Phase 14 left for the last tracer, and one VER-08 research row.
- State 27 already carries `dpc_active_end` and `dpc_pipe_open` (plan 13-10, six mutants), plus the
  `dpc_start_valid` and `dpc_end_valid` flags, and already widens SetZImage and the importer depth rule for
  the detached Z image. The detached colour image (the `rdpq` init contract sets it as format I, 8-bit at
  the same address) is not covered; the lens notes the RDP refuses non-RGBA colour images.
- The `rdpq` overlay table has pure passthrough handlers (NoOp, sync and tile commands, scissor, fill
  colour), fixup handlers (colour and Z image, other modes, rectangle bounds), a SyncFull handler that
  holds further writing until the RDP is not busy, passthrough triangles (unaffected by the refusals) and
  the RSP-assembled triangle command (the 28 refusals).
- The core's triangle rasteriser renders only in one-cycle mode, refuses the Z-bearing opcodes and never
  draws triangles in the fill cycle (`docs/spec/rdp.md`); the shaded opcode is on the v3 raster and the
  textured opcodes on the v4 raster.
- `scripts/lint-plans.py` caps 12 initial plans (not `gap_closure`) and 15 total, and its G5 exception
  accepts only never-cut requirement ids (RSP, UCODE, API), which this phase has none of.
- Phase 13 used 17 plans and Phase 14 used 8, so the milestone is at 25; 14 more plans reach 39 of the 40
  cap.
- The `gate-macos` job of the Phase 14 head (run 46836192306, 418 names) took 515 s warm and `gate-linux`
  407 s. F-136 measured the cold Binutils cost at about 190 s, so a cold projection is about 705 s against
  the 750 s limit; the hosted macOS spread on identical code has reached about 125 s. The cold method
  (delete the macOS Binutils cache entry, dispatch `ci.yml`, read the "Cache not found" line and the job
  duration) was used in F-136, F-139 and F-142.
- The v1.2 stale-text row is partly closed already (the in-tree facade header now says amended to 1.1);
  `core/include` therefore cannot be a CARRY-02 edit target.
- `docs/abi/provisional-profiles.txt` and `scripts/check-provisional-profiles.py` already state that the list
  must have zero rows at the Phase 15 close; delisting moves no digest.
- The Phase 14 verification advisory: the PERF-01 pin table cites document line numbers, so a pin
  re-record must update the script and the cited lines together.
- `scripts/check-claims.sh` refuses the words "accurate", "compatible" and "supports" outside
  hardware-derived claims, so the VER-08 text is written with the allowed forms.

## Adversarial self-check: changes made to the draft

- First draft planned 14 plans in one pass. The lint's 12-initial cap cannot be excused for this phase's
  requirements, so the list was cut to 12 written plans with two numbers held for `gap_closure` fix plans.
- First draft had a separate cold-measurement plan. Replaced by an orchestrator step between plan 11 and
  plan 12 (the Phase 11 and 12 precedent), with the final head defined as the last commit that touches code,
  tests, fixtures, scripts, CMake or CI, proven by `git diff --stat`.
- First draft let the 28 triangle refusals be resolved one slot at a time. Changed to all-or-none: they sit
  in one routine, so a partial resolution would not make the triangle path run and would only move the
  probe count.
- First draft treated the triangle reference as "the independent model if one exists". Tightened to four
  written conditions (authored, selftest on hand rows, a tolerance derived by error analysis, committed
  before the guest), a ban on widening the tolerance after a run, and a ban on any other renderer (D5).
- Limited the VID-10 minimum to one flat edge-only triangle after finding that the rasteriser refuses fill
  cycle triangles and Z triangles; shaded became a stretch and textured is not attempted (scoping, not a cut).
- Added the pin re-record rule with a finding when a completion tick, not only a digest, moves.
- Added the cold-budget projection and a trim trigger at 720 s after seeing the 45 s margin; no limit is ever
  widened.
- Added the closed-qualifier pre-check for HR-01 and HR-02 so CARRY-02 cannot force a rebind.
- Added the VER-08 research ledger row to the rows this phase closes.
- Attacks that found nothing: a need for a new state member for the DPC rules (the existing members cover
  them), a header edit, a new profile id, a new milestone qualifier.

## Decided autonomously

[auto] [Expectation] - Q: "How is each expected value derived?" -> Selected: "cases document with cited, derived and policy rows for DPC; protocol contract, authored literals and hand-derived pixels with an independent checker for the rdpq stream; an authored rational model with a derived tolerance for the triangle; all committed before any run, ancestry proven" (reversible)
[auto] [DPC] - Q: "What changes for VID-08 and where?" -> Selected: "one predicate on the 14/22/27 tuple; pending START, incremental END and busy until SyncFull using the existing members; core-level export and import at asserted in-flight cuts; seal refresh isolated; earlier ids byte-identical" (reversible while provisional)
[auto] [Guest] - Q: "Guest scope?" -> Selected: "copy of the qmix builder and guest pattern, authored only, rdpq loaded by the kernel overlay path, CPU-side setup restated from the microcode, fill-mode clear and fill, two SyncFulls, a literal passthrough stream, a wrong-literal control, observer and judge" (reversible)
[auto] [Detached images] - Q: "How do detached images and NoOp become accepted?" -> Selected: "software policy on the family only; Z image already widened, colour image added as a stored descriptor with no memory write, NoOp as a no-effect word; importer rule widening only, no member" (reversible while provisional)
[auto] [Refusals] - Q: "Which refusals are resolved?" -> Selected: "the 4 DPC rows by VID-08; the rdpq IMEM, kernel JR and DMA rows by observation; the 28 triangle rows together or cut together; the 11 mixer rows and the LTV row stay cut; the VER-08 research row closes with the claim text" (reversible)
[auto] [VID-10] - Q: "What triangle, what reference, what cut?" -> Selected: "one flat edge-only triangle, shaded as a stretch, textured not attempted; the authored model of four conditions or else a regression pin; no other renderer; cut as a block after two failed fixes or at the cap" (reversible)
[auto] [VER-08] - Q: "Where do the claim and limits live?" -> Selected: "one milestone claims file passing check-claims plus a limits section and a wording check; exact wording; all carried limits listed" (reversible)
[auto] [CARRY-02] - Q: "How are the carry-ins closed?" -> Selected: "re-verify each, fix text outside core/include, add the three COST values without touching timeouts, HR-01 comment and HR-02 set check behind a closed-qualifier pre-check, file the two security records with the archived Phase 11 and 12 records" (reversible)
[auto] [GATE-05] - Q: "How is 750 s measured and held?" -> Selected: "cold gate-macos job duration of the final head from the Actions API, orchestrator-only cache delete and dispatch, final head defined by code changes, projection recorded at each push with a trim trigger at 720 s, one rerun then a numbered trim plan, never widen" (reversible)
[auto] [ABI] - Q: "Header, ids, state, provisional ids?" -> Selected: "no header edit, no new id, no state change; pins re-recorded in landing commits; provisional list emptied and enforced at plan 11; a registered id then keeps its digests; no tag, no release" (one-way after the close)
[auto] [Budget] - Q: "Plan list?" -> Selected: "12 written plans (VID-08, VID-09 prerequisites, VID-09 expectations and guest, VID-09 run, review, four VID-10 plans, CARRY-02 and claims, closure and final head, review and close record) and two held fix numbers" (reversible)
[auto] [Lifecycle] - Q: "What follows the phase?" -> Selected: "audit (tech_debt accepted), complete, cleanup of phases 13 to 15 only; no tag, no release" (AUTONOMY section 3)
[auto] [Host] - Q: "Load and gate rules?" -> Selected: "load above 8 waits up to 30 minutes, two attempts, caffeinate on long runs, never widen a limit, hosted x86_64 authoritative, one rerun of a red head then a numbered fix plan" (AUTONOMY table)

## Claude's Discretion

Plan boundaries, file names, fill colours, rectangle and vertex values, the cut ticks of the VID-08 state
test and the exact passthrough set (each within the stated rules).

## Deferred Ideas

VID-11 standard-mode rectangles, blits and copy alpha compare; textured and Z-bearing assembled triangles;
VID-04 and any RDP oracle; VADPCM (AUD-06); runner state 27 import; a libdragon ROM runner (v1.4); any
release or tag.

## Open items

O-1 to O-12 are listed in CONTEXT.md with their software-only defaults; none is an owner stop and none
blocks planning.
