# Tendies64 developer preview

This is a developer preview of the minimal Tendies64 host. It plays one authored demo ROM and
does not run commercial games. The preview exists to validate the Linux and Steam Deck install
and launch path before the general-compatibility milestone.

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

## Expected result

A 128x96 navy `#203060` panel with a 16x16 orange `#f0c020` square starting at (56,40). The
window title is `t64 minimal host (development)`.

## Checksum

The tarball ships `SHA256SUMS`, covering every packaged file. Extract the tarball, enter
`tendies64-preview`, then run `sha256sum -c SHA256SUMS`.

## Limits

- Authored demo ROM only; no commercial-game compatibility.
- No accuracy, hardware, performance or broad-support claim.
- The Steam Deck check is owner-attested in the later phase.

## License

The authored project is Apache-2.0. The SDL3 and IPL3 notices are in `NOTICE`.
