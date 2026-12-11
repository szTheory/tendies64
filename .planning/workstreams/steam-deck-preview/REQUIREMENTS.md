# Requirements: Tendies64 — v1.5 Steam Deck Developer Preview

**Defined:** 2026-12-10
**Core Value:** Every Tendies64 support claim is backed by evidence: a named profile, a pinned
build and a reproducible, rights-cleared guest result.

## v1 Requirements

### Release artifact

- [x] **REL-01**: A Linux x86_64 build of the `t64h_sdl` title-fixture host is produced
  reproducibly from a pinned recipe, with SDL3 statically linked from an audited pinned source
  and its license/notice recorded.
- [x] **REL-02**: The release artifact contains the host binary, the distribution-cleared
  authored demo ROM, a launcher script, README, LICENSE/NOTICE and `SHA256SUMS`; it runs on a
  SteamOS-like system without a separately installed SDL3.
- [x] **DEMO-01**: The authored demo ROM is covered by a new manifest row and rights record
  that explicitly permit release distribution (the existing `phase12-title-s32k` row is
  `build-only` and must not be reused).

### Release process

- [x] **REL-03**: A GitHub Actions workflow builds the artifact from a `v1.5.0-preview.N` tag,
  verifies the pinned dependency digests, writes `SHA256SUMS`, and creates a GitHub
  **prerelease** with the artifact and checksum; rerunning it is cheap and repeatable.
- [x] **REL-04**: The supported Steam Deck startup command is documented and verified: extract,
  launch the demo, add it as a non-Steam game, and confirm the expected 128x96 navy panel with
  the 16x16 orange square moving under input.
- [x] **REL-05**: An ES-DE custom-system command template is documented and verified against
  the current ES-DE documentation, using the bundled demo ROM.
- [x] **REL-06**: A developer-preview claim block binds the exact source revision, core build
  identity, SDL3 version/digest, host binary SHA-256 and artifact SHA-256, and states that the
  preview does not run commercial games and makes no compatibility, accuracy, hardware,
  performance or broad-support claim.
- [x] **REL-07**: Before publication, the artifact passes the rights, PII, provenance, host SDL
  lane and gate checks, and the release notes contain no private path, hostname or email.

## v2 Requirements

Deferred until the general-compatibility milestone:

- **COMPAT-01**: Arbitrary owner-supplied N64 ROM admission and a boot path (PIF/CIC/header,
  RDP/VI/audio/input/saves) that reaches gameplay for the owner's games.
- **COMPAT-02**: A useful prerelease cut when at least one owner game boots, with an honest
  compatibility report.
- **LIBRETRO-01**: A libretro core adapter after the standalone host and compatibility path
  are stable.
- **PKG-01**: AppImage and/or Flatpak packaging after the tarball path is proven.

## Out of Scope

| Feature | Reason |
|---------|--------|
| Commercial-game compatibility in v1.5 | The demo is a title fixture; general boot is the next milestone. |
| Bundling protected IPL/PIF/firmware or commercial ROMs | Rights stop; the demo uses the authored source and Unlicense IPL3 only. |
| Stable tags or stable releases | The owner authorized prereleases; stable releases remain owner-gated. |
| libretro core in v1.5 | The frame-granular model needs a deliberate adapter; later milestone. |
| Saves, real-game audio/video, ES-DE game launching beyond the demo | Not needed to prove the Deck install and release path. |

## Traceability

| Requirement | Phase | Status |
|-------------|-------|--------|
| REL-01 | Phase 19 | Complete |
| REL-02 | Phase 19 | Complete |
| DEMO-01 | Phase 19 | Complete |
| REL-03 | Phase 20 | Complete |
| REL-04 | Phase 20 | Complete |
| REL-05 | Phase 20 | Complete |
| REL-06 | Phase 20 | Complete |
| REL-07 | Phase 20 | Complete |
| REL-03, REL-04, REL-05 | Phase 21 (verification) | Pending |

**Coverage:** 8 v1 requirements, all mapped.

---
*Requirements defined: 2026-12-10*
