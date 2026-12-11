# Phase 21 — First prerelease and Deck verification evidence

**Date:** 2026-12-11
**Release:** https://github.com/szTheory/tendies64/releases/tag/v1.5.0-preview.1
**Workflow run:** 48689413949 — conclusion `success`
**Prerelease:** yes (`isPrerelease: true`); no stable release was created.

## Published artifact

- Name: `tendies64-preview-linux-x86_64-v1.5.0-preview.1.tar.gz`
- Size: 1,889,283 bytes
- SHA-256: `b547629bd32ce072768a2072833c6c1bdc39ca93273075e1e0dfbc9c949dde10`
- Tarball-level `SHA256SUMS`: verifies (`OK`)
- In-artifact `SHA256SUMS`: all six files verify (`LICENSE`, `NOTICE`, `README.md`,
  `demo.z64`, `run-tendies64.sh`, `t64h_sdl`)
- Host binary SHA-256: `442918424d780ebb7a68ce2d94a543751e53f8d1e625a25b75e55125c7313dc6`
- Demo ROM: 7,568 bytes, SHA-256
  `dfe77f5856aa2069d7f44671770c336e0958d03e7ec2bca31b0ad89383a7d684`
- Core build id: `t64-build-v1-7e5117fd5dc05d1cc0c1734897727be31ae9874e2c4944b2fe0d431d37dc48b9`

The CI rebuild is not bit-identical to the locally tested Phase 19 artifact
(`fa42bfb2…`, host `6a4e7137…`, core `1e50dcc9…`); the build paths differ. The demo ROM digest
matches exactly. The release notes state both identities and make no bit-identical claim.

## Steam Deck steps

1. Download the tarball and `SHA256SUMS` from the release.
2. In the download directory: `sha256sum -c SHA256SUMS`.
3. `mkdir -p ~/Applications`
4. `tar -xzf tendies64-preview-linux-x86_64-v1.5.0-preview.1.tar.gz -C ~/Applications`
5. `cd ~/Applications/tendies64-preview && sha256sum -c SHA256SUMS`
6. `./run-tendies64.sh`
7. To play from Game Mode, add `run-tendies64.sh` as a non-Steam game.

The full document is `docs/install/steam-deck.md`.

## ES-DE command

Place the bundled `demo.z64` under `%ROMPATH%/tendies64`, add a distinct `tendies64` system to
`~/ES-DE/custom_systems/es_systems.xml` (the exact XML is in `docs/install/steam-deck.md`), and
use:

```text
~/Applications/tendies64-preview/t64h_sdl --rom %ROM%
```

The extracted artifact must remain at `~/Applications/tendies64-preview` for the command to
resolve. ES-DE is documented only for the bundled demo.

## Expected visual

A 128x96 navy `#203060` panel with a 16x16 orange `#f0c020` square starting at (56,40). D-pad
or left stick moves the square two pixels; B resets it; A plays one square-wave tone and
increments the press count; Start saves and exits.

## Owner-attested Deck result

**Result:** owner-confirmed on a Steam Deck, Game Mode, launched through ES-DE with the bundled
demo.

- Did the demo launch? **Yes** (ES-DE launched it; the host stayed runnable).
- Was the navy panel and orange square visible? **Yes** — the expected yellow-orange square on
  the blue background.
- Did input move the square? **No controller response was observed.**
- Did the ES-DE command launch the demo? **Yes.**
- Frame rate: **about 3 FPS**; the host used nearly one CPU core for about two minutes.
- Session teardown: the Deck session terminated only the demo; ES-DE remained running.
- Notes: the 37 retail cartridges are staged for a future build; this test used only the
  bundled demo. No retail content was used, copied or committed.

**Findings to investigate:** the low frame rate and the absent controller response. These are
host-side observations, not a change to the release artifact. The owner result completes the
launch/visual evidence; the two findings are tracked separately.

REL-04 is completed by this owner-attested result. The release itself is published and
independently verified above.

## Preview.3 — controller hot-plug

- Tag `v1.5.0-preview.3`; workflow run `48701129089` — success.
- URL: https://github.com/szTheory/tendies64/releases/tag/v1.5.0-preview.3
- Artifact: 1,889,990 bytes, SHA-256
  `ce092d34ba6f7f2af415a039b0de2b7f462862e83349084dc93d9d23da830304`
- Tarball-level and in-artifact `SHA256SUMS` both verify; the demo ROM digest matches.
- Changes: gamepad hot-plug (added/removed events plus a one-second retry) and stderr
  diagnostics (FPS, ticks/s, input events, pad name). The window title stays fixed; the host
  policy check passes.
- Preview.2's workflow failed at the gate because its diagnostic changed the window title; no
  preview.2 release was created. Preview.3 is the corrected build.
- Owner Deck result for preview.3: pending (controller response and reported ticks/s).

## Preview.4 — explicit controller selection

- Tag `v1.5.0-preview.4`; workflow run `48706952020` — success.
- URL: https://github.com/szTheory/tendies64/releases/tag/v1.5.0-preview.4
- Artifact: 1,891,160 bytes, SHA-256
  `244fcf46a735ecff80fa04e42029293446c947a16e8c75841c71f23c8f9b979b`
- Tarball-level and in-artifact `SHA256SUMS` both verify.
- Changes: `--list-pads`, `--pad N`, `--pad-name TEXT`; two-pad selection, hot-plug and
  disconnect/reconnect tests; the packaged binary's `--list-pads` smoke; the guest-vs-SDL
  benchmark.
- Owner Deck result for preview.4: pending (select the PowerA pad and confirm D-pad input).

## Preview.5 — retail first-instruction probe

- Tag `v1.5.0-preview.5`; workflow run `48772401752` — success.
- URL: https://github.com/szTheory/tendies64/releases/tag/v1.5.0-preview.5
- Artifact: 2,086,602 bytes, SHA-256
  `eea7d76bc9ca166fe4c6064662de3d21836ab252b43f44c675e410f1650ce200`
- Tarball-level and in-artifact `SHA256SUMS` both verify; the demo ROM digest matches.
- Changes: packages `t64-retail-probe` and `check-retail-boot.sh` from Phase 22. The probe reads
  an image from stdin, admits it under `ntsc-cart-4m-retail-local-v1`, enters the ROM's own IPL3
  at DMEM `0x40` / PC `0xA4000040`, and reports whether the first instruction retires. The
  packaged binary is checked in the release smoke and verifier (ELF identity, empty/1-byte
  refusal, compact JSON, no private path).
- The retail probe renders nothing and does not run gameplay; the demo host is unchanged.
- Owner result for preview.5: pending (run `check-retail-boot.sh` on one owner-held image).

## Limits

Developer preview only: one authored demo ROM, no commercial games, no general ROM admission,
no saves or real-game audio/video, and no compatibility, accuracy, hardware, performance or
broad-support statement.
