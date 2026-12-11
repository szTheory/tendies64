---
phase: 19-linux-artifact-and-distribution-cleared-demo
verified: 2026-12-11T00:37:07Z
status: passed
score: 4/4 success criteria verified
covered_files:
  - .planning/workstreams/steam-deck-preview/phases/19-linux-artifact-and-distribution-cleared-demo/19-01-PLAN.md
  - .planning/workstreams/steam-deck-preview/phases/19-linux-artifact-and-distribution-cleared-demo/19-01-SUMMARY.md
  - .planning/workstreams/steam-deck-preview/phases/19-linux-artifact-and-distribution-cleared-demo/19-02-PLAN.md
  - .planning/workstreams/steam-deck-preview/phases/19-linux-artifact-and-distribution-cleared-demo/19-02-SUMMARY.md
  - .planning/workstreams/steam-deck-preview/phases/19-linux-artifact-and-distribution-cleared-demo/19-03-PLAN.md
  - .planning/workstreams/steam-deck-preview/phases/19-linux-artifact-and-distribution-cleared-demo/19-03-SUMMARY.md
  - .planning/workstreams/steam-deck-preview/phases/19-linux-artifact-and-distribution-cleared-demo/19-04-PLAN.md
  - .planning/workstreams/steam-deck-preview/phases/19-linux-artifact-and-distribution-cleared-demo/19-04-SUMMARY.md
  - docs/evidence/phase19-artifact.md
  - docs/evidence/phase19-sdl3-redistribution.md
  - fixtures/manifest.json
  - release/tendies64-preview/NOTICE
  - release/tendies64-preview/README.md
  - release/tendies64-preview/run-tendies64.sh
  - scripts/release/build-linux.sh
  - scripts/release/check-demo-row.py
  - scripts/release/linux-preflight.sh
  - scripts/release/sdl3.lock
  - scripts/release/verify-artifact.sh
covered_digest: "v4:sha256:a759d626371e88fa59d8cf9f764244b95fad95c33439074ad6f7cc6aac27f9fa"
behavior_unverified: 0
overrides_applied: 0
---

# Phase 19: Linux Artifact and Distribution-Cleared Demo Verification Report

**Phase Goal:** Produce a reproducible Linux x86_64 artifact of the title-fixture host with a
distribution-cleared demo ROM and all notices.
**Verified:** 2026-12-11T00:37:07Z
**Status:** passed
**Re-verification:** No — initial verification

## Goal Achievement

### Observable Truths (Roadmap Success Criteria)

| # | Truth | Status | Evidence |
| --- | ----- | ------ | -------- |
| 1 | Pinned recipe builds `t64_core`, host and demo ROM on Linux x86_64 with statically linked SDL3 from an audited pinned source; URL, digest, version and zlib notice recorded | ✓ VERIFIED | `scripts/release/sdl3.lock` lines 12-17 (`SDL3_VERSION=3.4.10`, official URL, `SDL3_LICENSE=Zlib`, full SHA-256 `12b34280…2785`); `scripts/release/build-linux.sh:196-214` builds SDL3 static and asserts the four backends; `build/release/build-info.txt` records `uname=Linux … x86_64`, `sdl3_sha256=12b34280…2785`, `title_rom_sha256=dfe77f58…`; ELF `DT_NEEDED` parsed from the packaged `t64h_sdl` is only `libm.so.6`, `libc.so.6` (no `libSDL3`); `--verify-lock` passes on the cached archive; one-hex mutation of `SDL3_SHA256` exits 1 |
| 2 | Artifact contains host, demo ROM, launcher, README, LICENSE/NOTICE and `SHA256SUMS`; `ldd` shows no missing library on a SteamOS-like image | ✓ VERIFIED | `build/release/dist/tendies64-preview-linux-x86_64-v1.5.0-preview.1.tar.gz` (1,867,562 bytes, SHA-256 `fa42bfb2…1f8d`) lists exactly 8 entries: `tendies64-preview/`, `LICENSE`, `NOTICE`, `README.md`, `SHA256SUMS`, `demo.z64`, `run-tendies64.sh`, `t64h_sdl`; `shasum -a 256 -c SHA256SUMS` inside the extracted artifact: all 6 OK; `file` reports ELF 64-bit LSB x86-64; only base `libc`/`libm` NEEDED, so no missing library; default `--scale 4` (host/sdl/t64h_sdl_main.c:16) |
| 3 | Demo ROM has a new manifest row and rights record permitting release distribution; build-only `phase12-title-s32k` row is not reused | ✓ VERIFIED | `fixtures/manifest.json` `phase12-title-demo-release`: `distribution: ["artifact"]`, `source_rights: authored-here`, `binary_rights: cleared`, digest `dfe77f58…`, size 7568, notices name Apache-2.0, Zlib, Unlicense; canonical JSON hash of the `phase12-title-s32k` row is identical at `045f694^`, `045f694` and `HEAD` (`e1e7129…2585`); `python3 -I -B scripts/release/check-demo-row.py` prints `phase19-demo-row: PASS dfe77f58… 7568` |
| 4 | Local smoke launch shows expected 128x96 navy panel and 16x16 orange square, with no private path or hostname in the artifact | ✓ VERIFIED | `build/release/logs/smoke.out` ends `[host-sdl] PASS`; `build/release/logs/title-oracle.out` `checks=281 failures=0`; committed oracle `fixtures/title/title.expected.json` constants: `width 128`, `height 96`, `background_rgba 203060ff`, `square_rgba f0c020ff`, `square_size 16`, `start_x 56`, `start_y 40`, `neutral_frame.sha256 8227044b…79d3`; README states the same values; `strings` of packaged `t64h_sdl`: 0 hits for `/Users/`, `/home/`, `/root/`, `/Volumes/` and 0 for the repo root; text payload and evidence docs contain no private path/hostname/email; `pii-scan --tree` findings=0 |

**Score:** 4/4 success criteria verified (0 present, behavior-unverified)

### Required Artifacts

| Artifact | Expected | Status | Details |
| -------- | -------- | ------ | ------- |
| `scripts/release/sdl3.lock` | Pinned SDL3 version/URL/digest/license/backends | ✓ VERIFIED | All six keys present, digest 64 lowercase hex beginning `12b34280`, ending `2785` |
| `scripts/release/build-linux.sh` | Linux build, smoke, package, verify driver | ✓ VERIFIED | 401 lines; subcommands `--fetch-sdl3/--verify-lock/--build/--package/--smoke/--verify/--all`; verified SDL3 before extraction; deterministic tar/gzip and two-run digest equality |
| `scripts/release/linux-preflight.sh` | Runs the build in ubuntu:24.04 linux/amd64 | ✓ VERIFIED | 2,717 bytes; used for the recorded `--all` runs |
| `scripts/release/verify-artifact.sh` | Independent inventory/checksum/ELF/ROM/path/launch verifier | ✓ VERIFIED | 111 lines; rejects unsafe entries, verifies SHA256SUMS, readelf/ldd, manifest ROM identity, private paths, and packaged-launcher rc 124 |
| `scripts/release/check-demo-row.py` | Identity/rights checker | ✓ VERIFIED | Runs clean; negative controls enforced by code (distribution, digest, rights, notice families) |
| `release/tendies64-preview/run-tendies64.sh` | POSIX launcher | ✓ VERIFIED | `sh -n` clean, mode 0755, resolves `SELF_DIR`, execs `t64h_sdl --rom demo.z64 "$@"` |
| `release/tendies64-preview/README.md` | Install/launch/controls/expected/checksum/limits/license | ✓ VERIFIED | 44 lines; colors, controls, checksum order, limits all present |
| `release/tendies64-preview/NOTICE` | Apache-2.0 + zlib SDL3 + Unlicense IPL3 | ✓ VERIFIED | Full zlib text, SPDX `Zlib`, `Copyright (C) 1997-2026 Sam Lantinga`, URL and SHA-256; Apache-2.0 and Unlicense statements |
| `docs/evidence/phase19-sdl3-redistribution.md` | Static-redistribution assessment | ✓ VERIFIED | Records new use, notice duty, exact URL/digest/version/flags/backends, NOTICE location; original audit unedited |
| `docs/evidence/phase19-artifact.md` | Phase artifact evidence | ✓ VERIFIED | Binds source revision, artifact/binary/ROM identities, SDL3 identity, oracle digest and limits; matches actual artifact values |
| `build/release/dist/tendies64-preview-linux-x86_64-v1.5.0-preview.1.tar.gz` | The phase artifact (ignored build output) | ✓ VERIFIED | Present, digest and size match `build-info.txt` and `review.json` |

### Key Link Verification

| From | To | Via | Status | Details |
| ---- | -- | --- | ------ | ------- |
| `scripts/release/build-linux.sh` | `scripts/release/sdl3.lock` | digest verification before extraction | ✓ WIRED | `fetch_sdl3` calls `verify_lock_format` and compares the cached/downloaded archive digest (`build-linux.sh:116-141`) |
| `scripts/release/linux-preflight.sh` | `scripts/release/build-linux.sh` | container exec | ✓ WIRED | `--all` runs recorded exit 0 in the scratch and main trees |
| `host/CMakeLists.txt` | scratch prefix (core + SDL3) | `CMAKE_PREFIX_PATH` | ✓ WIRED | `build-linux.sh:226-235` configures host with `-DT64H_SDL=ON -DCMAKE_PREFIX_PATH=$PREFIX` |
| `fixtures/manifest.json` `phase12-title-demo-release` | `fixtures/title/title_oracle.py` revision | `expected.revision` | ✓ WIRED | Row revision is `sha256:26ec0fb8…7de8` |
| packaged `demo.z64` | `phase12-title-demo-release` row | verifier SHA-256/size | ✓ WIRED | Matches `dfe77f58…` / 7568 |
| packaged launcher | packaged binary and ROM | `SELF_DIR` exec | ✓ WIRED | Verifier launches `./run-tendies64.sh` under dummy drivers to rc 124 |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
| -------- | ------------- | ------ | ------------------ | ------ |
| `release/tendies64-preview/README.md` expected result | panel/square/colors | `fixtures/title/title.expected.json` (committed oracle) | Yes — values match `constants` exactly | ✓ FLOWING |
| artifact `demo.z64` | ROM bytes | `scripts/build-title-fixture.sh --build` authored recipe | Yes — digest equals the manifest row | ✓ FLOWING |
| `docs/evidence/phase19-artifact.md` identities | digest/size values | `build/release/build-info.txt` + `review.json` | Yes — values match the artifact on disk | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
| -------- | ------- | ------ | ------ |
| Demo row identity/rights | `python3 -I -B scripts/release/check-demo-row.py` | `phase19-demo-row: PASS dfe77f58… 7568` | ✓ PASS |
| SDL3 lock digest pin | `sh scripts/release/build-linux.sh --verify-lock` | cached archive digest matches the lock | ✓ PASS |
| Lock tamper refusal | mutated one hex digit, `--fetch-sdl3` | exit 1 (`does not begin 12b34280`) | ✓ PASS |
| Artifact checksums | `shasum -a 256 -c SHA256SUMS` in extracted artifact | 6/6 OK | ✓ PASS |
| Static SDL3 link | ELF `DT_NEEDED` parse of packaged `t64h_sdl` | only `libm.so.6`, `libc.so.6` | ✓ PASS |
| Manifest/oracle gate | `ctest --test-dir build/gate -R manifest` | 4/4 passed | ✓ PASS |
| Packaged launcher execution | Linux-container run recorded in `verify-artifact.sh`/`review.json` | rc 124 (still running at 3 s) | ? SKIP on macOS — recorded container result used; native Deck run is Phase 21 by design |

### Probe Execution

No phase-declared or conventional `scripts/*/tests/probe-*.sh` probes exist for this phase.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
| ----------- | ----------- | ----------- | ------ | -------- |
| REL-01 | 19-01, 19-04 | Reproducible Linux x86_64 build, static SDL3, license/notice recorded | ✓ SATISFIED | Lock, build driver, build-info, ELF NEEDED, redistribution evidence |
| REL-02 | 19-03, 19-04 | Artifact contains host/ROM/launcher/README/LICENSE/NOTICE/SHA256SUMS, runs without installed SDL3 | ✓ SATISFIED | 8-entry tarball, SHA256SUMS verified, static link confirmed, launcher rc 124 |
| DEMO-01 | 19-02, 19-04 | New manifest row and rights record permitting release; build-only row not reused | ✓ SATISFIED | `phase12-title-demo-release` `["artifact"]`; build-only row hash unchanged |

### Anti-Patterns Found

| File | Line | Pattern | Severity | Impact |
| ---- | ---- | ------- | -------- | ------ |
| `scripts/release/verify-artifact.sh` | 27 | `tmp.XXXXXX` matched the `XXX` grep | ℹ️ Info | Not a debt marker — `mktemp` template only |

No `TBD`/`FIXME`/`XXX`, `TODO`/`HACK`/`PLACEHOLDER`, stub returns, or hardcoded-empty data found
in the phase implementation files. `git status --porcelain` is clean.

### Gaps Summary

None. All four roadmap success criteria are observably true in the committed tree and the
on-disk artifact. Two documented, non-blocking observations:

1. `build/release/review/review.json` records the scratch-tree `scripts/gate.sh` as exit 1 with
   `required: false` — the `git archive` scratch tree has no manifest source history, so the
   history-dependent fixture check cannot run there; the authoritative main-tree gate passed
   (`[gate] PASS`, 455 tests). This is documented in `19-04-SUMMARY.md`.
2. The tarball and binary digests differ between the phase artifact and the independent rebuild
   because embedded build paths differ; the demo ROM digest matches exactly and no bit-identical
   rebuild is claimed. This matches the phase's stated limit and the roadmap wording
   "reproducible ... from a pinned recipe".

The actual Steam Deck launch and visual confirmation are Phase 21 owner-attested evidence by
design (19-CONTEXT.md, 19-04 plan) and are not treated as a Phase 19 gap.

---

_Verified: 2026-12-11T00:37:07Z_
_Verifier: Claude (gsd-verifier)_
