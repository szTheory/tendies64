---
phase: 19-linux-artifact-and-distribution-cleared-demo
plan: 19-02
status: complete
requirements: [DEMO-01]
commits: ["045f694"]
plan_head_before: "6b6ea18"
plan_head_after: "045f694"
---

# 19-02 SUMMARY — Distribution-cleared demo row and identity checker

## What was built

- `fixtures/manifest.json` gains one new row `phase12-title-demo-release`, immediately after
  `phase12-title-s32k`, with the same authored source revision, digest
  `dfe77f5856aa2069d7f44671770c336e0958d03e7ec2bca31b0ad89383a7d684` and size 7568. Its
  `distribution` is `["artifact"]` — the schema's release-capable channel; the schema has no
  `release` value. The build-only `phase12-title-s32k` row is byte-identical and still
  `["build-only"]`.
- `scripts/release/check-demo-row.py` — a stdlib-only checker that enforces exactly one demo
  row, the artifact channel, the source revision, authored-here/cleared rights, digest/size
  equality with the build-only row, the three notice families (Apache-2.0, Zlib, Unlicense),
  and, when the built ROM exists, its digest and size. It prints
  `phase19-demo-row: PASS <sha256> <size>`.

## Verification

- `python3 -I -B scripts/release/check-demo-row.py` → `phase19-demo-row: PASS
  dfe77f5856aa2069d7f44671770c336e0958d03e7ec2bca31b0ad89383a7d684 7568`, exit 0.
- Negative control: a temporary manifest copy with the demo row's distribution changed to
  `["build-only"]` → checker exit 1.
- `ctest --test-dir build/gate -R '^harness\.rdp-oracle-authority$'` → 1/1 passed (2.15 s).
- No ROM file was added to the tree.

## Deviations

1. The first row text used lowercase "zlib" in the rights evidence; the plan's checker requires
   the SPDX identifier `Zlib`, so the row now states "zlib license (SPDX identifier Zlib)".
   No other field changed.
2. The checker accepts an optional manifest path argument so the negative control can run on a
   temporary copy without touching the tracked manifest.

## Notes for later plans

- The release artifact (plan 19-03) packages `build/fixtures/phase12-title-s32k.z64` as
  `demo.z64`; its digest and size must equal the new row.
- No push, tag, release or hosted run was performed.
