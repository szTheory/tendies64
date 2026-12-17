# Phase 27 — Headless guest identity evidence

**Date:** 2026-12-16
**Plan:** 27-01 (LCMP-01)
**Method:** one fixture, one admission profile, one shared stop/capture bound and one
`target(n)` schedule, run through two in-process paths in a single test executable built
from the same position-independent core objects: a raw `t64h_pump` with an injected clock
and recording sinks, and the libretro module behind the fake frontend. RetroArch is not
part of this experiment; no frontend, window, host clock or file I/O enters either path.

## Identity

- Core build id: `t64-build-v1-fcd771ae34c7b1289d204487c8ff0431ddfb1418cc6a51fdf8b34a03fc0e32e5`
- Admission profile: `ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k` (the shared demo profile)
- Fixture class: authored title fixture, read from the ignored build tree (no path, title
  or content hash is recorded here)
- Shared stop/capture run: 120 fields
- Capture tick (`target(120)`): 125,125,016 guest ticks
- Scripted input: one press sampled at run 20 and released at run 40 on both paths, queued
  at the same `target(n)` boundaries (`target(19)` = 19,811,461 and `target(39)` =
  40,665,631 guest ticks)
- Final `t64_machine_digest` (both paths):
  `fa63b40728ceda07c93207e18f44dd4c0e7717f57dbdb3d1cadcce8941c9757a`
- Final guest tick (both paths): 125,125,016

## Canonical comparison surfaces

The two paths are compared in this order, and the first difference would be named rather
than passed:

1. Per run: terminal flag, stop reason and guest tick.
2. Ordered video chain: run, sequence, width, height, stride, output encoding, field,
   start/end tick, packet length and the SHA-256 of the raw pre-conversion RGBA8 bytes.
3. Ordered audio chain: run, sequence, first sample index, first/last tick, rate
   numerator/denominator, frame count, channels, bits per sample, encoding, byte length and
   the SHA-256 of the raw pre-resample S16BE bytes.
4. Final `t64_machine_digest`, final guest tick, profile id and the input boundaries.

PPM, converted XRGB, post-resample audio and any surface outside this set are never
compared.

## Observed result

- Verdict: **PASS** — every canonical surface matched.
- Ordered video packets: 119 (one per field after the first capture boundary).
- Ordered audio packets: 2 (1,024 raw S16BE frames total).
- Emitted (post-resample) audio frames: 88,279, equal to the shared audio schedule at run
  120.
- First divergence: none.

## Controlled-divergence proof

The divergence case runs the same two paths, then perturbs the libretro path with the
hidden `t64l_test_set_terminal(true)` setter after run 10. The comparator names the first
divergence as the `terminal` surface at run 11 instead of passing. A second comparison
without the perturbation still reports a match, so the naming path is exercised without a
false negative.

## Records

The ignored, fixed-key records are written under the build tree with mode 0600:

- `build/libretro-compare/identity.json` — result, runs, capture_tick, profile_id,
  build_id, digest, video_packets, audio_packets, audio_frames, first_divergence.
- `build/libretro-compare/divergence.json` — result, injected_surface, run,
  expected_evidence, observed_evidence.

Neither record carries a path, title, content byte or raw log.

## Limits

This record is diagnostic. It states that the two headless paths produced the same observed
guest and core surfaces for this fixture and schedule. It makes no compatibility, accuracy,
performance or support statement, and it does not stand in for a physical Deck result or a
frontend run.
