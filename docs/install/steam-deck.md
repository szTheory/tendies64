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

The artifact must stay extracted at `~/Applications/tendies64-preview`. The ES-DE launch command
in this document points at that exact directory.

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

## ES-DE custom system

Place an image that passes admission (such as the bundled `demo.z64`) in the ES-DE ROM directory
under a `tendies64` directory, for example `~/ROMs/tendies64/demo.z64` when `~/ROMs` is the ROM
directory configured in ES-DE.

Create `~/ES-DE/custom_systems/es_systems.xml` and add this system entry:

```xml
<?xml version="1.0"?>
<systemList>
  <system>
    <name>tendies64</name>
    <fullname>Tendies64 Developer Preview</fullname>
    <path>%ROMPATH%/tendies64</path>
    <extension>.z64 .Z64</extension>
    <command>~/Applications/tendies64-preview/t64h_sdl --rom %ROM%</command>
    <platform>n64</platform>
    <theme>n64</theme>
  </system>
</systemList>
```

This is a distinct `tendies64` system under `%ROMPATH%/tendies64`, not an override of the bundled
`n64` system. It adds one system to the custom file and changes no bundled N64 handling. The
command launches any admitted image placed in that directory; the extracted artifact must remain
at `~/Applications/tendies64-preview` for the command to resolve.

Shape verification: the entry was checked on 2026-12-10 against the current ES-DE `INSTALL.md`,
section `es_systems.xml`, at
<https://gitlab.com/es-de/emulationstation-de/-/blob/master/INSTALL.md#es_systemsxml>. That
section documents a `systemList` root with `system` elements and the mandatory `name`,
`fullname`, `path`, `extension` and `command` tags, plus the optional `platform` and `theme`
tags. It also documents that `%ROMPATH%` expands to the ROM directory setting and that `%ROM%`
is replaced by the absolute path to the selected ROM, both as used above.

## Limits

- Developer preview: the advertised content is the authored demo ROM.
- The host accepts `--rom PATH` for any image that passes admission; no compatibility list,
  support statement, guarantee or claim is made, and no claim covers commercial games or general
  ROM compatibility.
- No saves and no real-game audio or video.
- No accuracy, hardware, performance or broad-support statement.
- The Steam Deck result is owner-attested in Phase 21; this document records the supported path,
  not a measured Deck result.
- ES-DE is documented for launching an admitted image through the `tendies64` system; it makes no
  compatibility statement.

## Sources

- ES-DE `INSTALL.md`, section `es_systems.xml`:
  <https://gitlab.com/es-de/emulationstation-de/-/blob/master/INSTALL.md#es_systemsxml>,
  checked 2026-12-10.
- The packaged `README.md`, `run-tendies64.sh` and `SHA256SUMS` inside the artifact, and
  `docs/evidence/phase19-artifact.md`.
