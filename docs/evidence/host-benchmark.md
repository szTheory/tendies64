# Host benchmark — guest execution vs SDL presentation

**Date:** 2026-12-11
**Workload:** the authored title ROM for 4,000,000 guest ticks.
**Runner:** `sh scripts/bench-host.sh` (guest-only via `t64h_tests --case bench`; SDL total via
`t64h_sdl_smoke --bench` with dummy drivers).

## Results on the planning host (macOS arm64, M5 Pro)

| Path | Guest ticks | CPU seconds | Ticks/s | Video |
|------|-------------|-------------|---------|-------|
| Guest-only (fake clock, no SDL) | 4,063,232 | 0.358 | 11,342,048 | 3 |
| SDL total (dummy drivers, presentation included) | 4,063,687 | 0.374 | 10,854,242 | 3 frames |

Presentation overhead on this host is about 4% (0.016 CPU s over 4.06M ticks). The guest
execution path dominates.

## Deck baseline

The owner measured about **2.92M guest ticks/s** on the Steam Deck with SDL presentation
(preview.3: `3.0 FPS, 2.92M ticks/s`). That is the initial baseline for this benchmark.

## Interpretation

- On the M5 Pro, SDL presentation is a small fraction of the total; the guest interpreter is the
  bottleneck.
- The Deck's 2.92M ticks/s is therefore primarily guest execution on the Deck's CPU, not SDL.
  Profiling should target the core advance path (fetch/decode/execute, memory access, device
  stepping), not the host blit.
- The benchmark is the fixed workload for measuring changes: run it before and after an
  optimization and compare ticks/s with the same ROM and tick target.
- A profile can be taken with `sample`/Instruments on `t64h_tests --case bench` (macOS) or
  `perf record` on Linux; the existing `scripts/perf-baseline.py` shows the same shape
  (`compress`, profile predicate and CP0 time functions dominating the interpreter).

## Next

The retail-compatibility milestone uses this benchmark as the performance baseline while it
adds retail admission and the first observable boot milestone. The 37-title sweep follows once
the build accepts retail cartridges.
