# Phase 27 — Guest throughput and rendering attribution evidence

**Date:** 2026-12-16
**Plan:** 27-02 (LCMP-02)
**Identity reference:** `docs/evidence/phase27-identity.md` — the same authored title fixture,
admission profile and `target(120)` capture bound; the guest surfaces were proven identical
there before this measurement. This document attributes observed throughput only.

## Identity

- Admission profile: `ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k`
- Fixture class: authored title fixture, read from the ignored build tree (no path, title or
  content hash is recorded here)
- Capture bound: 120 fields; `target(120)` = 125,125,016 guest ticks
- Module build id: `t64-build-v1-a0a457801757046d2b11cd14a4fbb78b025f0b333b7ff8717cef2e57e7a15977`
- SDL host build id: the same `t64-build-v1-a0a45780…` identity as the module
- Module SHA-256: `2267a7cae2d7ed6c3898de2b4d6a217b5f1d0a4e387d86f161c7fb2d6c37a1f7`
- SDL host SHA-256: `9472607d017a062278f85a4e90528b5692615227205d79b14f896096c481ae97`

The module and the SDL host carry the same recorded build identity, so no cross-build
confound separates the two real arms.

## Arms and throttle state

| Arm | Harness | Throttle state | Repeats |
|-----|---------|----------------|---------|
| `sdl-pump-dummy` | SDL host with `SDL_VIDEO_DRIVER=dummy` and `SDL_AUDIO_DRIVER=dummy`, `--scale 1`, `--ticks target(120)` | Wall-clock paced from the SDL monotonic clock; at most 65,536 guest ticks per turn, `SDL_Delay(1)` when caught up. It cannot exceed 62.5M guest ticks/s. | 3 |
| `libretro-retroarch-null` | Libretro module under RetroArch 1.22.2 with `video_driver=null`, `audio_driver=null`, the test input driver and `--max-frames=120` | Unthrottled null frontend drivers. Observed 121 module runs from `--max-frames=120` (one extra field), recorded rather than smoothed. | 3 |
| `guest-only-floor` | `t64h_tests --case bench --ticks target(120)` in-process over the same fixture | No frontend and no presentation; the pump loop is the only throttle. | 3 |

Both real hosts ran in the same `linux/amd64` `ubuntu:24.04` container on the same fixture, so
the platform is not a confound. The in-process `libretro.perf.arms` case is a separate,
CPU-timed measurement: it reports harness CPU seconds and the first-packet / capture-tick
times that the whole-process real-host runs do not expose.

## Metrics

Medians of three repeats per arm. Guest work is reported separately from presentation; no
frontend FPS is reported as a result.

| Arm | Wall s | Guest ticks | Guest ticks/s | VI frames | VI frames/s | First packet | Capture tick | Input events | Final tick |
|-----|--------|-------------|---------------|-----------|-------------|--------------|--------------|--------------|------------|
| `sdl-pump-dummy` | 16.669 | 125,150,453 | 7,508,269 | 119 | 7.14 | not reported | 16.669 s | 0 | 125,150,453 |
| `libretro-retroarch-null` | 16.614 | 126,167,725 | 7,594,168 | 121 | 7.28 | not reported | 16.614 s | 2 | 126,167,725 |
| `guest-only-floor` | 16.351 | 125,173,760 | 7,655,532 | 119 | 7.28 | not reported | 16.351 s | 0 | 125,173,760 |

- Guest ticks/s is guest work over wall seconds, never host presentation rate.
- `guest_vi_frames/s` for the RetroArch arm is the run/field count over wall; one frame per
  call is the bound and dupe/drop is not counted.
- The SDL and floor host counters observe live pad events only. The scripted press at
  `target(20)` and release at `target(40)` reach the guest but are not counted there, so their
  `input_events` is 0; the RetroArch test driver reports its 2 driver events.
- First-packet wall time is not exposed by either whole-process real-host harness; it is
  recorded as `not reported` here and measured in-process by `libretro.perf.arms`. The process
  ends at the capture tick, so the wall time is the capture-tick time.

## Confounds

- Host load before: `1.89 1.70 1.48`; after: `1.95 1.78 1.55` (1-minute, 5-minute, 15-minute,
  as read inside the container).
- Observer state: off (module raw observers cleared; the host prints no per-frame observer).
- Scaling: none (SDL dummy; RetroArch null video).
- Audio device: null.
- Frame bound: 120 configured. The RetroArch arm observed 121 module runs; the 120-versus-121
  difference is recorded, and no cross-host ratio is published across it.
- Container image: `ubuntu:24.04`. Compiler: `gcc (Ubuntu 13.3.0-6ubuntu2~24.04.2) 13.3.0`.
- Shared host and VM/container clock: three short arms with medians; the run-to-run spread is
  visible in the per-repeat records under the ignored build tree and is not smoothed away.

## Attribution

- Both real hosts deliver about 7.51M–7.59M guest ticks/s (`0.1201x`–`0.1215x` of the 62.5M
  real-time ceiling), and the guest-only floor delivers about 7.66M (`0.1225x`). With the
  presentation path removed (null video/audio, no frontend), throughput is unchanged within the
  run-to-run spread: the bottleneck is the guest emulation path, not presentation.
- The slideshow symptom reproduces on both hosts with null sinks: about 7.1–7.3 guest VI frames/s
  on every arm. Windowing, scaling and audio do not explain it.
- The recorded `0.090x–0.123x` real-time baseline reproduces at its upper end
  (`0.1201x`–`0.1225x`). The measurement is consistent with the baseline; it does not replace it
  and no new ratio is claimed.

## Claim limits

- Attribution only. No compatibility, accuracy, performance-fix or support claim is made.
- No frontend FPS is reported as a result; the arms report guest ticks/s and guest VI frames/s.
- The `0.090x–0.123x` baseline stands. This measurement reproduces it; it does not claim the
  baseline is fixed or no longer applies.
- One shared host in one container, medians of three short arms, host load and variance
  recorded. This is not a physical Steam Deck result and no Deck performance is attributed here.
