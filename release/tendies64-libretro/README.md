# Tendies64 Libretro developer preview

This is a developer preview of the Tendies64 Libretro core. The core is a host adapter over the
deterministic Tendies64 machine; it is not a general N64 emulator. No compatibility, accuracy,
performance or support claim is made, and no claim covers commercial games or general ROM
compatibility. Save states are not supported.

## Install

Copy `tendies64_libretro.so` and `tendies64_libretro.info` into the RetroArch cores directory your
frontend searches. On a Steam Deck this may be
`~/.var/app/org.libretro.RetroArch/config/retroarch/cores` for the Flatpak frontend or
`~/.config/retroarch/cores` for an AppImage. The `.info` is metadata only; do not edit a global
`libretro_info_path`.

## Verify

Extract the tarball and verify the packaged files:

```sh
sha256sum -c SHA256SUMS
```

Any tarball-level digest is published separately beside the tarball and is not part of the
in-package `SHA256SUMS`.

## Limits

- Developer preview / host adapter over the deterministic Tendies64 machine.
- No compatibility, accuracy, performance or support claim.
- Save states are unsupported.
- The Steam Deck result is owner-attested; it is not inferred here.

## License

The authored project is Apache-2.0 (see `LICENSE`). The vendored `libretro/libretro.h` MIT notice
and the MIT license text (`LICENSES/MIT.txt`) are recorded in `NOTICE`.
