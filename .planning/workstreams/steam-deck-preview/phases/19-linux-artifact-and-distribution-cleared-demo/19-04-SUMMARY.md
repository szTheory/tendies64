---
phase: 19-linux-artifact-and-distribution-cleared-demo
plan: 19-04
status: complete
requirements: [REL-01, REL-02, DEMO-01]
commits: ["bad3ffb"]
plan_head_before: "22ce57f"
plan_head_after: "bad3ffb"
---

# 19-04 SUMMARY — Independent artifact review

## What was done

- Extracted `git archive HEAD` into `build/release/review/src` and rebuilt the artifact with
  `scripts/release/linux-preflight.sh --all`.
- Ran the independent verifier on the rebuilt artifact.
- Ran the full gate in the main tree (authoritative) and the rights, provenance, claims, docs
  and PII scans.
- Compared the phase artifact with the scratch rebuild.
- Wrote `build/release/review/review.json` (ignored) and `docs/evidence/phase19-artifact.md`
  (tracked).

## Results

- Scratch rebuild: `phase19-artifact: PASS
  1a35799b7e5fba4bfd871d3cd59f455125cf93db35e3a01128e6d8b89f723478 1889586`.
- Main-tree gate: `[gate] PASS`, 455 tests, 200 s.
- Scans: rights 0, provenance 0, claims 0, docs ok, PII 0.
- Phase artifact: `fa42bfb2…`, 1,867,562 bytes; binary `6a4e7137…`; ROM `dfe77f58…`, 7,568.
- Scratch artifact: `1a35799b…`, 1,889,586 bytes; binary `b91981e2…`; ROM `dfe77f58…`, 7,568.
- `tarball_match: false`, `binary_match: false` (embedded build paths differ); the demo ROM
  digest matches exactly. No bit-identical rebuild is claimed.
- Maximum GLIBC symbol version: `GLIBC_2.38` (proxy; Deck run is Phase 21 owner evidence).
- Verdict: pass.

## Deviations

1. The scratch-tree gate cannot complete its history-dependent checks because the `git archive`
   tree has no manifest source revisions. The authoritative full gate was run in the main tree;
   the scratch failure is recorded in `review.json` as non-required and environmental.
2. The independent rebuild's tarball and binary digests differ from the phase artifact because
   the build paths differ; the verifier and ROM digest match. No bit-identical claim is made.

## Notes

- Phase 19 is complete: REL-01, REL-02 and DEMO-01 are marked complete.
- Phase 20 owns the release workflow, Deck/ES-DE docs and claim; Phase 21 publishes.
