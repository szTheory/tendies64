---
phase: 21-first-prerelease-and-deck-verification
plan: 21-01
status: complete
requirements: [REL-03, REL-05]
commits: ["d681807f"]
plan_head_before: "2165dd72"
plan_head_after: "d681807f"
---

# 21-01 SUMMARY — First prerelease published

## What was published

- Tag `v1.5.0-preview.1`, pushed to `origin`.
- Release workflow run `48689413949` — conclusion `success`.
- GitHub prerelease: https://github.com/szTheory/tendies64/releases/tag/v1.5.0-preview.1
- Artifact `tendies64-preview-linux-x86_64-v1.5.0-preview.1.tar.gz`, 1,889,283 bytes,
  SHA-256 `b547629bd32ce072768a2072833c6c1bdc39ca93273075e1e0dfbc9c949dde10`.
- Tarball-level and in-artifact `SHA256SUMS` both verify; the demo ROM digest matches the
  Phase 19 value exactly.
- The release is marked prerelease; no stable release was created.

## Verification

- `gh release view v1.5.0-preview.1 --json isPrerelease` → `true`.
- Downloaded the tarball and `SHA256SUMS`; `sha256sum -c` → `OK`.
- Extracted the artifact; all six in-artifact checksums → `OK`.
- `artifact-identity.sh` → artifact, host, demo and core identities recorded in
  `docs/evidence/phase21-release.md`.
- The CI rebuild differs from the locally tested Phase 19 artifact (build paths); the release
  notes state both identities and make no bit-identical claim.
- PII scan findings 0; claims check ok.

## Requirements

- REL-03: complete (the workflow published the prerelease).
- REL-05: complete (the ES-DE command is documented and the release is ready to exercise it).
- REL-04: **pending owner confirmation**. The owner's Deck run and the ES-DE exercise are the
  owner-attested evidence; the result template is in `docs/evidence/phase21-release.md`.

## Notes

- The release is a developer preview of one authored demo ROM. It does not run commercial
  games.
- The next milestone is the general-compatibility path for the owner's games.
