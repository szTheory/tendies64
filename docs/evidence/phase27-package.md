# Phase 27 — Libretro developer-preview package evidence

**Date:** 2026-12-16
**Scope:** the exact Linux x86_64 developer-preview Libretro package. Developer preview / host
adapter over the deterministic Tendies64 machine.

## Package identity

- Package: `tendies64-libretro-linux-x86_64-v1.7.0-preview.1.tar.gz`
- Size: 202487 bytes
- Artifact SHA-256: `1ac0c955212b4eaa9b2b10ee368f0c672d819c629ba96e689614e8dadfc94bce`
- Source revision: `8ee7ed45878afbf9419d8f8c638a1a4464d6e057`

## Contents

- `tendies64_libretro.so`
- `tendies64_libretro.info`
- `LICENSE`
- `NOTICE`
- `LICENSES/MIT.txt`
- `README.md`
- internal `SHA256SUMS` covering every staged file
- an external tarball `SHA256SUMS` beside the tarball

## Hash binding

- Module SHA-256: `2267a7cae2d7ed6c3898de2b4d6a217b5f1d0a4e387d86f161c7fb2d6c37a1f7` (equals the lane receipt `module_sha256`)
- .info SHA-256: `1d76c89e9aa7933c556eae0e139b1f4921aa0db5dd083209746068e7e7e15cb9` (equals the lane receipt `info_sha256`)

## Sanitizer precondition

- `build/libretro-lsan.json`: result `clean`, produced after `run exports` because that run
  resets the receipt `lsan` field to `pending`.
- Sanitizer build id: `t64-build-v1-13326d5101ed1e8f2264bb72e71b286df10c1beec61a2d320a0548865aa387f6` (separate from the release build id by design).

## Privacy and provenance checks

- `check-provenance.sh`: pass
- `rights-scan.sh --staging`: pass (the compiled ELF module's non-text classes are waived only
  by a generated allow row bound to its exact path and SHA-256; every other staged byte is
  scanned and fails closed)
- `pii-scan.sh --tree`: pass
- `check-claims.sh`: pass
- `gate`: pass

## No-clone audit

- Gitlink count: 1 (`.planning`)
- Tracked `third_party/` paths: 0
- RetroArch: a verified download recorded by the pinned lane SHA-256
  `7d62da9a21397d6e1b9490785cedbeafd262781b50115076736fbe8a77ef30e9`; no third-party repository is cloned.

## ELF and GLIBC ceiling

- Module: `tendies64_libretro.so` (ELF 64-bit x86-64 shared object)
- Container image: `ubuntu:24.04` (`sha256:6226d003cc97b3276d3822186efd8a17356b0c186e7210dd1fd8fc71d2ec1969`)
- gcc: `gcc (Ubuntu 13.3.0-6ubuntu2~24.04.2) 13.3.0`
- Maximum GLIBC symbol version: `GLIBC_2.14` (at most `GLIBC_2.39`)
- The bundled `libretro/libretro.h` is the vendored MIT header recorded in
  `provenance/copies.json` (notice in `NOTICE`, text in `LICENSES/MIT.txt`).

## Wording

The package is **rebuild-verified, not reproducible**: two packaging runs with sorted, zero-mtime
GNU tar flags produced the same tarball digest, but no bit-identical double build is claimed.
Developer preview / host adapter over the deterministic machine; no compatibility, accuracy,
performance or support claim; save states unsupported; Deck owner-attested.
