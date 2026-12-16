# Tendies64 developer preview on Steam Deck

This document is the supported install and launch path for the Tendies64 developer preview on a
Steam Deck. The advertised content is the authored demo ROM. The host also accepts `--rom PATH`
for any image that passes admission. No compatibility list, support statement, guarantee or
claim is made, and no claim covers commercial games or general ROM compatibility.

## Download and verify

1. Download the prerelease tarball `tendies64-preview-linux-x86_64-<tag>.tar.gz` and the
   tarball-level `SHA256SUMS` file from the GitHub prerelease. The `<tag>` is the prerelease tag,
   for example `v1.5.0-preview.1`.
2. In the download directory, verify the tarball against the tarball-level checksum:
   `sha256sum -c SHA256SUMS`.
3. Create the target directory and extract the artifact there:

   ```sh
   mkdir -p ~/Applications
   tar -xzf tendies64-preview-linux-x86_64-<tag>.tar.gz -C ~/Applications
   cd ~/Applications/tendies64-preview
   ```

4. Verify the packaged files against the checksum file inside the artifact:
   `sha256sum -c SHA256SUMS`.

The artifact must stay extracted at `~/Applications/tendies64-preview` for the host launch paths
in this document. The ES-DE Libretro handoff below uses the separate Libretro package
`tendies64-libretro-linux-x86_64-<tag>.tar.gz`, verified the same way against its `SHA256SUMS`.

## Launch

From `~/Applications/tendies64-preview`, run:

```sh
./run-tendies64.sh
```

The launcher executes the packaged host with the packaged demo ROM and passes any extra
arguments through to the host. The equivalent direct form is:

```sh
./t64h_sdl --rom demo.z64 --scale 4
```

`--scale N` sets the window scale from 1 to 8; the launcher default is 4.

## Add it as a non-Steam game

1. Switch the Deck to Desktop Mode.
2. Open Steam, choose **Games > Add a Non-Steam Game to My Library**, and select
   `run-tendies64.sh` from `~/Applications/tendies64-preview`.
3. Return to Game Mode and launch the added entry from the library.

## Controller selection

If more than one controller is connected, list the pads and pick the one you want:

```sh
./t64h_sdl --list-pads
./run-tendies64.sh --pad 1
./run-tendies64.sh --pad-name PowerA
```

`--list-pads` prints each gamepad's index, name and vendor:product. `--pad N` selects the
0-based index; `--pad-name TEXT` selects the first gamepad whose name contains TEXT
(case-insensitive). The launcher passes the flags through. The host logs the enumerated pads and
the selected pad on stderr.

## Generic image interface

The host accepts `--rom PATH` for any image that passes admission. The direct form is:

```sh
./t64h_sdl --rom /path/to/your/image.z64 --scale 4
```

The image must pass admission; the host makes no compatibility statement about any image it
accepts.

## First-instruction check (developer probe)

The package also contains `t64-retail-probe` and `check-retail-boot.sh`. This is a local-only
check, not a player: it admits one retail cartridge image under the
`ntsc-cart-4m-retail-local-v1` profile, enters the ROM's own IPL3 at DMEM `0x40` / PC
`0xA4000040`, and reports whether the first instruction retires. It renders nothing.

```sh
T64_RETAIL_ROM="$HOME/roms/your-image.z64" sh ./check-retail-boot.sh
```

It prints `retail-boot: PASS` or `FAIL` and writes one sanitized JSON line to
`${XDG_STATE_HOME:-$HOME/.local/state}/tendies64/retail/last.json` (mode 0600). The receipt holds
no path, title, content digest or raw log. Keep your own images and this receipt out of Git and
out of any release asset.

## Expected visual and controls

Expected result: a 128x96 navy `#203060` panel with a 16x16 orange `#f0c020` square starting at
(56,40). The window title is `t64 minimal host (development)`.

- D-pad or left stick: move the square two pixels.
- B: reset the square to (56,40).
- A: play one square-wave tone and increment the press count.
- Start: save and exit.

## ES-DE Libretro handoff

This is the handoff path for the packaged Libretro core. It supersedes the earlier separate
`tendies64` system. ES-DE has no command-level merge: a same-name custom system replaces the whole
bundled block, so the installed `n64` system is overridden with its full block and the Tendies64
command is appended last. Do not create a second system and do not create a duplicate game
library.

### Install the core into a searched corepath

1. Download the Libretro package `tendies64-libretro-linux-x86_64-<tag>.tar.gz` and its
   `SHA256SUMS` from the prerelease, and verify the download with `sha256sum -c SHA256SUMS`.
2. Extract the package and copy the module `tendies64_libretro.so` into a core directory the
   installed frontend searches:
   - Flatpak RetroArch: `~/.var/app/org.libretro.RetroArch/config/retroarch/cores`
   - AppImage RetroArch: `~/.config/retroarch/cores`

   Those are the only two corepaths this handoff accepts. The `.info` alongside is metadata only;
   do not edit a global `libretro_info_path`.
3. Record the installed module SHA-256 with `sha256sum tendies64_libretro.so` and check it against
   the package `SHA256SUMS`. Copy the matching `tendies64_libretro.info` alongside the module.

### Override the n64 system

Copy the full installed `n64` system block from the ES-DE `es_systems.xml`, re-list every bundled
command with its label, and append the Tendies64 command last in
`~/ES-DE/custom_systems/es_systems.xml`:

```xml
<?xml version="1.0"?>
<systemList>
  <system>
    <name>n64</name>
    <fullname>Nintendo 64</fullname>
    <path>%ROMPATH%/n64</path>
    <extension>.z64 .Z64 .n64 .N64 .v64 .V64</extension>
    <!-- every installed command re-listed with its label, for example: -->
    <command label="Mupen64Plus-Next">%EMULATOR_RETROARCH% -L %CORE_RETROARCH%/mupen64plus_next_libretro.so %ROM%</command>
    <!-- ...the owner's other installed n64 commands, each with its label... -->
    <command label="Tendies64">%EMULATOR_RETROARCH% -L %CORE_RETROARCH%/tendies64_libretro.so %ROM%</command>
  </system>
</systemList>
```

A partial block would silently drop the owner's alternative emulators, so keep every command and
every label from the installed block, keep its extension list unchanged, and append exactly one
Tendies64 command last. Do not create a second `tendies64` system.

Shape verification: ES-DE's `INSTALL.md`, section `es_systems.xml`, documents the `systemList`
root with `system` elements and the `name`, `fullname`, `path`, `extension` and `command` tags,
`%ROMPATH%` and `%ROM%` expansion, and the custom-systems directory used above
(<https://gitlab.com/es-de/emulationstation-de/-/blob/master/INSTALL.md#es_systemsxml>, checked
2026-12-10). A same-name custom system replaces the bundled block; that same-name replacement is
why the whole `n64` block is copied rather than adding one command.

Local pre-check, with no container and no network:

```sh
sh scripts/check-libretro.sh run deck-handoff --systems ~/ES-DE/custom_systems/es_systems.xml
```

### Xbox controller mapping

The Deck's Xbox layout reaches the guest through the frontend's RetroPad mapping:

- Physical A → RetroPad B → N64 A.
- Physical B → RetroPad A → N64 B.
- Physical X → RetroPad Y.
- Physical Y → RetroPad X.
- Physical LB/RB → RetroPad L/R.
- Physical LT → RetroPad L2 → N64 Z.
- Physical Menu → RetroPad Start.
- Physical View → RetroPad Select.
- Left stick → RetroPad left analog stick → N64 analog stick.
- Right stick → RetroPad right analog stick → N64 C buttons.
- D-pad → RetroPad D-pad → N64 D-pad.

### Quit

Quit is frontend-owned. Set `input_quit_gamepad_combo = "4"` (Start+Select) as a per-core
override for Tendies64, and hold both buttons for about one second. The core never implements
quit.

### Owner-attested receipt

The physical Deck run is the owner's stop. Record it in
[`docs/evidence/phase27-deck-handoff.md`](../evidence/phase27-deck-handoff.md): every field that
was not observed stays `not reported`, and title and gameplay acceptance stay open until the owner
attests file select and controllable gameplay. A screenshot, logo or frame count is not
acceptance.

## Limits

- Developer preview: the advertised content is the authored demo ROM.
- The host accepts `--rom PATH` for any image that passes admission; no compatibility list,
  support statement, guarantee or claim is made, and no claim covers commercial games or general
  ROM compatibility.
- No saves and no real-game audio or video.
- No accuracy, hardware, performance or broad-support statement.
- The Steam Deck result is owner-attested; this document records the supported path, not a
  measured Deck result. Title and gameplay acceptance stay open until the owner attests file
  select and controllable gameplay.
- ES-DE is documented for the existing `n64` system; it makes no compatibility statement. The
  core implements no quit path; the frontend owns the Start+Select chord.

## Sources

- ES-DE `INSTALL.md`, section `es_systems.xml`:
  <https://gitlab.com/es-de/emulationstation-de/-/blob/master/INSTALL.md#es_systemsxml>,
  checked 2026-12-10.
- The packaged `README.md`, `run-tendies64.sh` and `SHA256SUMS` inside the artifact, and
  `docs/evidence/phase19-artifact.md`.
- The Libretro package evidence in `docs/evidence/phase27-package.md` and the owner-attested
  receipt template in `docs/evidence/phase27-deck-handoff.md`.
