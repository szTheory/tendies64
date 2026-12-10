---
phase: 19-linux-artifact-and-distribution-cleared-demo
plan: 19-03
status: complete
requirements: [REL-02]
commits: ["a605afd"]
plan_head_before: "45585c3"
plan_head_after: "a605afd"
---

# 19-03 SUMMARY — Launcher, README, NOTICE, tarball and verifier

## What was built

- `release/tendies64-preview/run-tendies64.sh` — POSIX launcher that resolves its own directory
  and execs `t64h_sdl --rom demo.z64 "$@"`.
- `release/tendies64-preview/README.md` — install/launch, controls, expected visual, checksum
  order and developer-preview limits.
- `release/tendies64-preview/NOTICE` — Apache-2.0, zlib (SPDX `Zlib`, copyright and full text),
  and Unlicense IPL3 notices.
- `scripts/release/build-linux.sh` — `--package` and `--verify`, deterministic tar/gzip, two-run
  digest comparison, and the artifact identity in `build-info.txt`.
- `scripts/release/verify-artifact.sh` — independent inventory, checksum, ELF/ldd/readelf, demo
  digest, private-path scan and packaged-launcher launch checks.

## Artifact

- Name: `tendies64-preview-linux-x86_64-v1.5.0-preview.1.tar.gz`
- Size: 1,867,562 bytes
- SHA-256: `fa42bfb29bf90323d115e2b25cb162adc2a046974a6311d0b068bc4ed5231f8d`
- Inventory (8): `tendies64-preview/`, `LICENSE`, `NOTICE`, `README.md`, `SHA256SUMS`,
  `demo.z64`, `run-tendies64.sh`, `t64h_sdl`.

## Verification

- `sh scripts/release/linux-preflight.sh --all` → exit 0:
  - `[host-sdl] PASS`, title oracle passed, static SDL3 confirmed;
  - package, two-run digest comparison, smoke against the staged `demo.z64`;
  - `phase19-artifact: PASS fa42bfb2… 1867562`.
- Verifier checks passed: exact inventory, no absolute/dot-dot/symlink entry, `sha256sum -c`
  inside the artifact, ELF64 x86-64, no missing library, no `libSDL3` NEEDED entry, `demo.z64`
  equals the `phase12-title-demo-release` digest/size, launcher executable and syntax-valid,
  packaged launcher ran under dummy drivers until the 3-second timeout (rc 124).
- `build-info.txt` records the artifact name, SHA-256 and size.

## Deviations

1. The first package run failed at the launch check because `t64h_sdl` was staged mode 0644;
   fixed to 0755. The full chain then passed.
2. `write_build_info` initially rewrote the artifact identity after the smoke step; it now
   includes the artifact lines when the tarball exists.

## Notes for later plans

- The artifact is ignored under `build/release/dist/` and is not uploaded in this phase.
- Phase 20 owns the tag-triggered workflow, the Deck/ES-DE docs and the claim; Phase 21
  publishes the prerelease.
