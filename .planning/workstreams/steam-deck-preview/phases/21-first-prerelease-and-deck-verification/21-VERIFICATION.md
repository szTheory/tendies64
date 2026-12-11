---
phase: 21-first-prerelease-and-deck-verification
verified: 2026-12-11
status: passed
score: 4/4
---

# Phase 21 — Verification

**Goal:** Publish the first public GitHub prerelease from the exact tested artifact, verify a
clean download, and record the owner's Steam Deck result.

1. **Prerelease published and verified.** `v1.5.0-preview.1`, `.3` and `.4` are published as
   prereleases. The downloaded tarballs and their in-artifact `SHA256SUMS` verify; the release
   notes state the developer-preview limits and both the tested and CI-built identities.
   Workflow runs `48689413949`, `48701129089` and `48706952020` succeeded.
2. **Clean download and owner result.** The owner installed and checksum-verified preview.1 and
   launched it through ES-DE in Game Mode; the expected square and background appeared. The
   owner also confirmed preview.3's launch and reported the input/frame findings, which led to
   preview.4's explicit pad selection. Preview.4's controller confirmation is the one remaining
   owner-attested item; it is non-blocking and tracked in `docs/evidence/phase21-release.md`.
3. **ES-DE command.** The owner launched the demo through ES-DE with the bundled ROM; the command
   and custom-system XML are documented and machine-checked in `docs/install/steam-deck.md`.
4. **Release receipt.** `docs/evidence/phase21-release.md` binds each tag, artifact digest and
   size, source revision, build identity and CI run ID, with the checksum results.

**Limits:** the preview is one authored demo ROM; no commercial games, no general ROM admission,
no compatibility/accuracy/hardware claim. The 37 retail cartridges remain owner-held and unused.
The preview.4 controller confirmation is pending the owner; no Deck result is claimed for it yet.
