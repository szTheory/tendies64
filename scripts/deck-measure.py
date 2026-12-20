#!/usr/bin/env python3
"""Time the first non-black frame and the title on the packaged libretro route.

The core emits one DEBUG frontend log line per presented frame (run, tick,
non-black pixel count, frame hash); a frontend writes it in verbose mode. This
monitor launches the frontend with --verbose, timestamps the frame lines as
they appear, and reports the wall time of the first non-black frame and of the
title field. It is a
measurement, not a qualification, and it never closes a phase.

Usage:
  python3 -I -B scripts/deck-measure.py --core CORE --image IMAGE [options]

Options:
  --log PATH          frontend log path (default: ./deck-measure.log)
  --bound SECONDS     outer bound, SIGTERM (default: 900)
  --title-tick TICK   guest tick of the title field (default: 865577775)
  --title-hash HEX    optional frame hash that must match at the title
  --retroarch CMD     frontend executable (default: $RETROARCH or retroarch)

For a Flatpak frontend, set --retroarch to a wrapper script that runs
`flatpak run --command=retroarch org.libretro.RetroArch "$@"`.
"""
from __future__ import annotations

import argparse
import os
import signal
import subprocess
import sys
import tempfile
import time

FRAME_PREFIX = "[libretro] frame "
CONTROL_CONFIG = """video_driver = "null"
audio_driver = "null"
audio_enable = "false"
input_driver = "test"
input_joypad_driver = "test"
config_save_on_exit = "false"
log_verbosity = "true"
"""


def parse_frame(line: str):
    if FRAME_PREFIX not in line:
        return None
    fields = {}
    for token in line.split(FRAME_PREFIX, 1)[1].split():
        if "=" in token:
            key, value = token.split("=", 1)
            fields[key] = value
    try:
        return {
            "run": int(fields["run"]),
            "tick": int(fields["tick"]),
            "seq": int(fields.get("seq", "0")),
            "pkt": int(fields.get("pkt", "0")),
            "nonblack": int(fields["nonblack"]),
            "hash": fields["hash"],
        }
    except (KeyError, ValueError):
        return None


def main() -> int:
    parser = argparse.ArgumentParser(add_help=True)
    parser.add_argument("--core", required=True)
    parser.add_argument("--image", required=True)
    parser.add_argument("--log", default="./deck-measure.log")
    parser.add_argument("--bound", type=float, default=900.0)
    parser.add_argument("--title-tick", type=int, default=865577775)
    parser.add_argument("--title-hash", default="")
    parser.add_argument("--retroarch", default=os.environ.get("RETROARCH", "retroarch"))
    args = parser.parse_args()

    for path in (args.core, args.image):
        if not os.path.isfile(path):
            print(f"deck-measure: missing input: {path}", file=sys.stderr)
            return 2

    work = tempfile.mkdtemp(prefix="deck-measure.")
    config = os.path.join(work, "control.cfg")
    with open(config, "w", encoding="utf-8") as handle:
        handle.write(CONTROL_CONFIG)

    log = os.path.abspath(args.log)
    with open(log, "w", encoding="utf-8"):
        pass

    env = dict(os.environ)
    command = [
        args.retroarch,
        "--appendconfig",
        config,
        "-L",
        args.core,
        args.image,
        "--verbose",
        "--log-file",
        log,
    ]
    start = time.monotonic()
    process = subprocess.Popen(
        command, env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL
    )

    first_non_black = None
    title_confirmed = None
    title_tick = None
    offset = 0
    pending = ""
    deadline = start + args.bound
    try:
        while time.monotonic() < deadline:
            if os.path.getsize(log) > offset:
                with open(log, "r", encoding="utf-8", errors="replace") as handle:
                    handle.seek(offset)
                    chunk = handle.read()
                    offset = handle.tell()
                pending += chunk
                while "\n" in pending:
                    line, pending = pending.split("\n", 1)
                    frame = parse_frame(line)
                    if frame is None:
                        continue
                    wall = time.monotonic() - start
                    if first_non_black is None and frame["nonblack"] > 0:
                        first_non_black = (frame, wall)
                    if title_tick is None and frame["pkt"] >= args.title_tick:
                        title_tick = (frame, wall)
                    if (
                        args.title_hash
                        and frame["hash"] == args.title_hash
                        and title_confirmed is None
                    ):
                        title_confirmed = (frame, wall)
            if title_confirmed is not None:
                break
            if title_tick is not None and not args.title_hash:
                break
            if process.poll() is not None:
                break
            time.sleep(0.05)
    finally:
        if process.poll() is None:
            process.send_signal(signal.SIGTERM)
            try:
                process.wait(timeout=30)
            except subprocess.TimeoutExpired:
                process.kill()
                process.wait(timeout=10)

    if first_non_black is None:
        print("deck-measure: verdict=no-visible-frame")
        return 1
    frame, wall = first_non_black
    print(
        "deck-measure: first_non_black "
        f"run={frame['run']} tick={frame['tick']} seq={frame['seq']} "
        f"pkt={frame['pkt']} wall_s={wall:.3f} hash={frame['hash']}"
    )
    if title_tick is not None:
        frame, wall = title_tick
        match = "yes" if (args.title_hash and frame["hash"] == args.title_hash) else "no"
        print(
            "deck-measure: title_tick "
            f"run={frame['run']} tick={frame['tick']} seq={frame['seq']} "
            f"pkt={frame['pkt']} wall_s={wall:.3f} hash={frame['hash']} "
            f"hash_match={match}"
        )
    if title_confirmed is not None:
        frame, wall = title_confirmed
        print(
            "deck-measure: title_confirmed "
            f"run={frame['run']} tick={frame['tick']} seq={frame['seq']} "
            f"pkt={frame['pkt']} wall_s={wall:.3f} hash={frame['hash']}"
        )
        print("deck-measure: verdict=title-confirmed")
        return 0
    if title_tick is not None:
        if args.title_hash:
            print(
                "deck-measure: verdict=title-tick-only "
                f"(expected hash {args.title_hash} not seen)"
            )
        else:
            print("deck-measure: verdict=title-tick-only (no title hash supplied)")
        return 1
    print("deck-measure: verdict=visible-but-no-title")
    return 1


if __name__ == "__main__":
    raise SystemExit(main())
