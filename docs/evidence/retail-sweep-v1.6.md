# Tendies64 v1.6 local retail sweep

**Date:** 2026-12-14. One local-only pass over the staged 37-title set with the
frame-level retail probe (`--milestone title --until-frames 1 --bound 500000000`).
Titles are stable local labels; the label-to-file map stays local and is not published.

## Outcomes

| Outcome | Count |
|---------|-------|
| reached | 5 |
| stalled | 23 |
| refused | 9 |
| total | 37 |

## Stall reasons

| Stall reason | Count |
|--------------|-------|
| bound | 8 |
| cpu_unsupported | 11 |
| lost | 4 |

## Per-title records

| Label | Outcome | Milestone | Tick | Frames | Reason |
|-------|---------|-----------|------|--------|--------|
| title-01 | stalled | stalled |  | 0 | cpu_unsupported |
| title-02 | refused | stalled |  | 0 | region |
| title-03 | stalled | stalled |  | 0 | bound |
| title-04 | stalled | stalled |  | 0 | cpu_unsupported |
| title-05 | reached | title_frames | 11513182 | 1 |  |
| title-06 | stalled | stalled |  | 0 | cpu_unsupported |
| title-07 | stalled | stalled |  | 0 | cpu_unsupported |
| title-08 | stalled | stalled |  | 0 | bound |
| title-09 | stalled | stalled |  | 0 | cpu_unsupported |
| title-10 | stalled | stalled |  | 0 | cpu_unsupported |
| title-11 | refused | stalled |  | 0 | region |
| title-12 | stalled | stalled |  | 0 | bound |
| title-13 | stalled | stalled |  | 0 | cpu_unsupported |
| title-14 | refused | stalled |  | 0 | region |
| title-15 | refused | stalled |  | 0 | region |
| title-16 | refused | stalled |  | 0 | region |
| title-17 | stalled | stalled |  | 0 | cpu_unsupported |
| title-18 | stalled | stalled |  | 0 | lost |
| title-19 | reached | title_frames | 8739191 | 1 |  |
| title-20 | refused | stalled |  | 0 | length |
| title-21 | stalled | stalled |  | 0 | cpu_unsupported |
| title-22 | stalled | stalled |  | 0 | cpu_unsupported |
| title-23 | refused | stalled |  | 0 | region |
| title-24 | stalled | stalled |  | 0 | bound |
| title-25 | stalled | stalled |  | 0 | bound |
| title-26 | stalled | stalled |  | 0 | lost |
| title-27 | reached | title_frames | 50470434 | 1 |  |
| title-28 | stalled | stalled |  | 0 | bound |
| title-29 | stalled | stalled |  | 0 | bound |
| title-30 | refused | stalled |  | 0 | region |
| title-31 | refused | stalled |  | 0 | region |
| title-32 | reached | title_frames | 240995404 | 1 |  |
| title-33 | stalled | stalled |  | 0 | bound |
| title-34 | stalled | stalled |  | 0 | lost |
| title-35 | stalled | stalled |  | 0 | cpu_unsupported |
| title-36 | reached | title_frames | 10030925 | 1 |  |
| title-37 | stalled | stalled |  | 0 | lost |

## Limits

- One local-only profile (`ntsc-cart-4m-retail-local-v1`); software evidence only.
- The milestone is frame-level: `reached` means a VI frame was produced, not that the
  title is interactive or playable. The Phase 23 candidate evidence shows the retail
  title loop stalls at the logo after the first frames.
- No hardware accuracy, performance, broad-compatibility or public support statement.
- No ROM, path, title label, hash or raw log is included.
