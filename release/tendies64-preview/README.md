# Tendies64 developer preview

This is a developer preview of the Tendies64 host. The advertised content is the authored demo
ROM. The host also accepts `--rom PATH` for any image that passes admission. No compatibility
list, support statement, guarantee or claim is made, and no claim covers commercial games or
general ROM compatibility. The preview exists to validate the Linux and Steam Deck install and
launch path before the general-compatibility milestone.

## Install and launch

1. Extract the tarball.
2. Enter the directory: `cd tendies64-preview`.
3. Verify the packaged files: `sha256sum -c SHA256SUMS`.
4. Launch: `./run-tendies64.sh`. The optional `--scale N` flag sets the window scale (1 to 8;
   the default is 4). Any tarball-level digest is published separately and is not part of
   `SHA256SUMS`.

On a Steam Deck, the launcher can be added as a non-Steam game for Game Mode.

## Controls

- D-pad or left stick: move the 16x16 square two pixels.
- B: reset the square to (56,40).
- A: play one square-wave tone and increment the press count.
- Start: save and exit.

## Controller selection

If more than one controller is connected, use `./t64h_sdl --list-pads` and select one with
`./run-tendies64.sh --pad N` or `./run-tendies64.sh --pad-name TEXT`.

## Generic image interface

The host accepts `--rom PATH` for any image that passes admission. The direct form is:

```sh
./t64h_sdl --rom /path/to/your/image.z64 --scale 4
```

The image must pass admission; the host makes no compatibility statement about any image it
accepts.

## First-instruction check (developer probe)

The package includes `t64-retail-probe` and `check-retail-boot.sh`, a local-only check that
admits a retail cartridge image under the `ntsc-cart-4m-retail-local-v1` profile, enters the
ROM's own IPL3 at DMEM `0x40` / PC `0xA4000040`, and reports whether the first instruction
retires. It does **not** play the game and does not render a frame.

```sh
T64_RETAIL_ROM="/path/to/your/image.z64" sh ./check-retail-boot.sh
```

It prints `retail-boot: PASS` or `FAIL` and writes one sanitized JSON line to
`${XDG_STATE_HOME:-$HOME/.local/state}/tendies64/retail/last.json` (mode 0600). The receipt
contains no path, title, content digest or raw log. A pass means the image was admitted and its
first IPL3 instruction retired; a stall or refusal is reported as `FAIL`.

## Expected result

A 128x96 navy `#203060` panel with a 16x16 orange `#f0c020` square starting at (56,40). The
window title is `t64 minimal host (development)`.

## Checksum

The tarball ships `SHA256SUMS`, covering every packaged file. Extract the tarball, enter
`tendies64-preview`, then run `sha256sum -c SHA256SUMS`.

## Limits

- The advertised content is the authored demo ROM; the host also accepts `--rom PATH` for any
  image that passes admission.
- No compatibility list, support statement, guarantee or claim is made, and no claim covers
  commercial games or general ROM compatibility.
- No accuracy, hardware, performance or broad-support claim.
- The Steam Deck check is owner-attested in the later phase.

## License

The authored project is Apache-2.0. The SDL3 and IPL3 notices are in `NOTICE`.
