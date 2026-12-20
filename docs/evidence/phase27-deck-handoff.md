# Phase 27 — Steam Deck owner-attested receipt (template)

**Status:** template, not a result. No Deck run has been performed by the project and no field
below is filled in. The physical Deck run is the owner's stop.

**Scope:** one short smoke through the existing Nintendo 64 ES-DE entries with the packaged
Tendies64 Libretro core. Developer preview / host adapter over the deterministic Tendies64
machine; no compatibility, accuracy, performance or support claim.

## Rules

- Record only what the owner observed. Gaps are `not reported`, never inferred.
- Title and gameplay stay open until the owner attests file select and controllable gameplay.
- A screenshot, logo or frame count is not acceptance. Evidence sources are named, not pasted.
- Keep ROMs, titles, hashes, private paths and raw logs out of this file.

## Bounded control before the smoke

A bounded offscreen control separates frontend setup from `retro_run` progress
without a physical run. It is not a qualification and never closes Phase 27.

- Run `sh scripts/deck-control.sh CORE IMAGE [LOG]`. It writes the control
  config, applies it with `--appendconfig` after the frontend config, bounds the
  run at 600 s with SIGTERM, and prints the verdict.
- The config it applies: `video_driver = "null"`,
  `audio_driver = "null"`, `audio_enable = "false"`, `input_driver = "test"`,
  `config_save_on_exit = "false"`, passed with `--appendconfig` after the base
  config.
- Launch the packaged core with `--max-frames=1 --max-frames-ss --verbose
  --log-file <path>` under an outer 600 s bound that sends SIGTERM, not
  SIGKILL.
- `--max-frames` counts presented frames, not `retro_run` calls; the retail
  image's first field is at guest tick ~241M (run ~232), so a one-frame bound
  needs a few hundred runs.
- `failed_to_start_audio_driver` is a frontend log line that appears even with
  null or disabled audio and is not fatal on its own.

Read the `[libretro] summary runs=` line in the log:

- `runs > 0` and a clean exit: the frontend drove the core; the physical smoke
  can proceed.
- `runs = 0`: the core loaded but was never advanced; frontend setup.
- no summary line: the process was killed before unload or the frontend never
  reached the core; frontend setup.

## Automated boot timing on the packaged route

In verbose mode the core emits one DEBUG frontend log line per presented frame
(`run`, `tick`, `nonblack`, `hash`) through the frontend log callback; the
module still reads no clock, no environment and writes no file. `scripts/deck-measure.py`
launches the frontend with that log, timestamps the frame lines, and prints:

- `first_non_black`: run, guest tick, wall seconds, frame hash;
- `title`: run, guest tick, wall seconds, frame hash (the title field is
  `--title-tick 865577775` by default, or an exact `--title-hash`).

Run it on the Deck with the staged candidate:

```sh
python3 -I -B scripts/deck-measure.py \
  --core <path-to>/tendies64_libretro.so \
  --image <path-to>/<image> \
  --retroarch <flatpak-wrapper> \
  --title-hash 2eab39d170b05834 \
  --bound 900
```

It prints `first_non_black`, then `title_tick` (the first frame at or past
the title tick) and `title_confirmed` only when the supplied `--title-hash`
matches. Without a hash the result is `title-tick-only`, never a confirmed
title; a tick match is progress, not an image confirmation.
The candidate that carries this line is module
`d1edad038d236d176b781ebdf13ff9ea89b6144b876df85c9888d0b797904291`.

Reference on the linux/amd64 container route with the private image: first
non-black at run 133 (tick 138,680,226, hash `4dc2c93133728064`) after 38 s;
title at run 832 (tick 867,533,444, hash `2eab39d170b05834`) after 435 s. A black screen at a lower run count
is an under-run, not a rendering verdict; if the log reports non-black frames
while the display stays black, the frontend presentation path is the suspect.

## Byte order is part of the route

The frame line now carries the accepted VI packet's sequence and start tick
(`seq`, `pkt`), and the title is confirmed only by the supplied frame hash.

The Deck measurement's title hash differed from the reference. A 16-bit
byte-swapped copy of the same image reproduces the Deck's numbers exactly
(first non-black run 242, packet tick 250,379,780, hash `4dc2c931…`; title
packet tick 880,175,694, hash `59eab635…`), while the reference-order copy
gives run 133, packet tick 138,680,226, hash `4dc2c931…` and title hash
`2eab39d1…`. The save import is `ok` in both.

So the staged image's byte order changes the guest boot path in this emulator.
A Deck measurement or smoke must stage the same byte order as the reference
route; normalizing ROM byte order inside the core is a separate compatibility
item. Candidate with the packet-identifying line: module
`63386804b69de2c999074af16d75ee462901a26bb84066dee9948717895e0613`.

## Receipt

- **date:** not reported
- **deck_steamos:** not reported
- **es_de_version:** not reported
- **retroarch_kind_version:** not reported
- **core_sha256:** not reported
- **custom_xml_sha256:** not reported
- **single_n64_system_no_duplicate_library:** not reported
- **mupen64plus_next_present_default:** not reported
- **tendies64_selectable:** not reported
- **load_success:** not reported
- **time_to_first_visible_frame:** not reported
- **visible_frame_rate:** not reported
- **colours_geometry_glance:** not reported
- **pad_name:** not reported
- **input_reached_guest:** not reported
- **view_menu_result:** not reported
- **es_de_returned:** not reported
- **audio:** not reported
- **save_relaunch:** not reported
- **screenshot_source:** not reported
- **title_status:** not reported
- **gameplay_status:** not reported

## Field meaning

- `date` — the local date of the run.
- `deck_steamos` — the Deck model and SteamOS build.
- `es_de_version` — the ES-DE version that launched the entry.
- `retroarch_kind_version` — Flatpak or AppImage, and the RetroArch version.
- `core_sha256` — the installed `tendies64_libretro.so` SHA-256, checked against the package
  `SHA256SUMS`.
- `custom_xml_sha256` — the SHA-256 of the custom `es_systems.xml`.
- `single_n64_system_no_duplicate_library` — one `n64` system and no duplicate game library.
- `mupen64plus_next_present_default` — whether Mupen64Plus-Next is still present and is the
  default emulator.
- `tendies64_selectable` — whether the Tendies64 command appears as a selectable emulator.
- `load_success` — whether the core loaded the selected image.
- `time_to_first_visible_frame` — rough wall time to the first visible frame.
- `visible_frame_rate` — rough visible frame rate, as observed.
- `colours_geometry_glance` — a glance at colours and geometry, not a pixel proof.
- `pad_name` — the pad name the frontend reported.
- `input_reached_guest` — whether controller input reached the guest.
- `view_menu_result` — what View+Menu did.
- `es_de_returned` — whether ES-DE returned after quit.
- `audio` — what was heard, if anything.
- `save_relaunch` — the save/relaunch result, if tested.
- `screenshot_source` — where a screenshot came from, if any; never acceptance.
- `title_status` — title-level status, open until attested.
- `gameplay_status` — controllable-gameplay status, open until attested.

## Local pre-checks (no container, no network)

```sh
sh scripts/check-libretro.sh run deck-handoff --systems ~/ES-DE/custom_systems/es_systems.xml
sh scripts/check-libretro.sh run deck-receipt
```
