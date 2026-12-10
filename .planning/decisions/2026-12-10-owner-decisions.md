# Owner decisions — 2026-12-10

Three decisions raised by the owner-supplied on-track check. Each is an owner
call; this file records options, a recommendation and cost, not a decision.
Provenance: owner-supplied cross-project advice, 2026-12-10.

## 1. Re-pin the sealed qualifying tick bound

**State.** The qualifying `guest_tick_cap` is sealed at 600,000
(`fixtures/phase16/contract.json`, `fixtures/phase17/run-binding.json`). The
diagnostic ceiling is 2,000,000. Attempt 11 measured `guest_ticks=1116477` and
stopped on the SP_RD_LEN refusal, i.e. the guest already needs ~1.86x the
qualifying cap just to reach the *current* frontier, before completion.

**Options.**
- **A. Re-pin to a measured completion tick plus margin.** Simple and honest
  only if the number is fixed from a run that completes. Risk: tuning the bound
  to the result it is meant to test.
- **B. Keep 600,000; add a separate long-form bound.** Keep 600,000 as an
  interactive-latency claim and add a second, larger bound (e.g. 4,000,000) for
  boot-to-visible qualification. The long-form bound is fixed from a documented
  latency target, not from a measured completion.
- **C. Drop the tick bound from qualification.** Use wall-clock and a
  determinism check instead. Not recommended: ticks are the deterministic unit
  the sealed evidence is built on.

**Recommendation.** B. Fix the long-form bound *before* the qualifying run from
a stated user-visible latency target (e.g. "boot to first visible frame within
N seconds of guest time"), not from the measured completion tick. Record the
600,000 interactive bound and the long-form bound side by side.

**Evidence that would justify a re-pin.** A completion tick measured in a
separate diagnostic run, a documented mapping from ticks to guest-time latency,
and an independent reviewer sign-off that the chosen bound was fixed before the
qualifying run. **Cost:** small to record, one extra verification run.

## 2. v1.5 scope: "visible output" vs more qualification

**State.** The Phase 16/17 libdragon guest prints through ISViewer text only
and can never draw video, so even a Phase 17 pass shows the owner nothing. The
one visible path today is the Phase 12 title fixture in the SDL host:
`build/host-sdl/t64h_sdl --rom build/fixtures/phase12-title-s32k.z64 --scale 4`
— a 128x96 navy panel (`203060ff`) with a 16x16 orange square (`f0c020ff`) at
neutral (56,40), moving under input. Both binaries are present.

**Options.**
- **A. v1.5 = visible output.** Make the title fixture the headline artefact,
  package and document it, and treat Phase 17 boot qualification as supporting
  evidence rather than the milestone goal.
- **B. v1.5 = completion.** Finish Phase 17 first; visible output waits.
- **C. v1.5 = adapter.** Build the libfuturo adapter on the title fixture.

**Recommendation.** A. The owner's stated goal is a human-visible result; the
title fixture already proves the render path end to end, and further Phase 17
attempts may take several more cycles with nothing on screen. Decide "visible"
deliberately: the title fixture is a synthetic test ROM, so A implies either
accepting that as the v1.5 visible artefact or scoping a real homebrew ROM with
video as the next guest. **Cost:** small for A as packaging; a new guest with
video is a real phase.

## 3. libfuturo adapter: now or after Phase 17

**State.** The fit document is pinned to `4177a43e` (158-line header). The
current header is 355 lines and now exposes `lf_load`, `lf_advance` with
RGB24 video and S16 audio, bounded work units with overshoot, frame time,
snapshots, and media copy/import — a materially better fit than the old
evaluation. It still has no N64 profile (profiles are NES/A78/GB/synthetic) and
no stable ABI or release.

**Options.**
- **A. Thin adapter prototype now** over `t64_machine_*` on the authored title.
- **B. Refresh the fit document now; prototype after Phase 17.**

**Recommendation.** B. The remaining blockers are mostly LibFuturo-side (no N64
profile; no stable ABI), so a prototype now would encode a profile that the
upstream has not defined. Refresh the written fit against the current header
first, then prototype once the visible path is settled.

- **LibFuturo-side blockers:** no N64 profile; no stable ABI/release; snapshot
  semantics are core-specific.
- **Tendies64-side blockers:** visible output currently limited to a 128x96
  synthetic fixture; no completed boot of a real application.

## 4. Performance baseline (measured 2026-12-10)

Two independent measurements:
- **Attempt-12 boot:** 1,124,127 guest ticks in 178 ms wall (`build/phase17/attempt-12/run.meta`), about 6.3M ticks/s. The tick unit is `model-rsp-cycle` (`core/t64_machine.c`).
- **`scripts/perf-baseline.py --runs 3`** (pinned, observer attached): qtrace median 0.127 s, 5,607,651 guest ticks/host second, **ratio to model time 0.090**; qmix median 0.187 s, 7,698,181 ticks/s, **ratio 0.123**. Both agree with the boot figure.

So the real-time budget is **~0.09–0.12x real time (about 8–11x slower than hardware)** with the observer attached, measured on Darwin arm64 for one build. The harness explicitly scopes this to "observer plus core ... one build on one host; not a performance, compatibility or hardware claim." What it implies: a human-visible result on a real application is realistic for correctness, but interactive real-time play is not until the interpreter is optimised; the profile shows `compress` (12.9%), profile-predicate and CP0-time functions dominating, which is where optimisation would start.


