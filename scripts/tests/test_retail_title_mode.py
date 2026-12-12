#!/usr/bin/env python3
"""Authored title-fixture title-run harness (Phase 23 plan 23-07, BOOT-12).

The probe is run in bounded title mode on the committed authored Phase 12 title
fixture, admitted under the fixture's own pinned openIPL3 profile, and prints
exactly one sanitized JSON line. This is automated infrastructure evidence over
authored content: it is not a real-image or owner-title claim. The owner's
visual title confirmation belongs to the plan that owns a display.

The harness asserts a positive frame count, numeric last-frame geometry, and no
path, title label, hash or pixel payload in the line.

Run directly or through CTest:
    test_retail_title_mode.py --probe PATH --rom PATH
"""

from __future__ import annotations

import argparse
import json
import pathlib
import subprocess
import unittest


PROFILE = "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k"
TITLE_MILESTONES = {"first_frame", "title_frames"}
PIXEL_PAYLOAD_KEYS = (
    "pixels",
    "pixel_data",
    "frame_pixels",
    "rgb",
    "base64",
    "payload",
    "image_data",
)


def run_probe(probe: str, data: bytes) -> subprocess.CompletedProcess:
    return subprocess.run(
        [probe, "--milestone", "title", "--until-frames", "1",
         "--profile", PROFILE],
        input=data,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        timeout=110,
        check=False,
    )


class TitleModeContract(unittest.TestCase):
    probe = ""
    rom = pathlib.Path()

    def test_authored_fixture_drains_a_frame(self) -> None:
        completed = run_probe(self.probe, self.rom.read_bytes())
        self.assertEqual(completed.returncode, 0,
                         "the authored title run must exit 0")

        stdout = completed.stdout.decode("utf-8")
        lines = stdout.splitlines()
        self.assertEqual(len(lines), 1, "stdout must be exactly one line")
        line = lines[0]
        document = json.loads(line)

        self.assertEqual(document["profile"], PROFILE)
        self.assertIn(document["milestone"], TITLE_MILESTONES)
        self.assertIsInstance(document["frames"], int)
        self.assertNotIsInstance(document["frames"], bool)
        self.assertGreater(document["frames"], 0,
                           "the title run must count a frame")
        if document["milestone"] == "title_frames":
            self.assertGreater(document["last_frame_width"], 0,
                               "last-frame width must be non-zero")
            self.assertGreater(document["last_frame_height"], 0,
                               "last-frame height must be non-zero")

        # Privacy: no path separator, no title label (the stable title_frames
        # label is the one permitted occurrence), no hash-like value and no
        # pixel payload key.
        self.assertNotIn("/", line, "the line must not carry a slash")
        self.assertNotIn("title", line.replace("title_frames", ""),
                         "the line must not carry a title label")
        self.assertNotIn("digest", line)
        self.assertNotIn("sha256", line)
        for key in PIXEL_PAYLOAD_KEYS:
            self.assertNotIn(f'"{key}"', line,
                             "the line must not carry a pixel payload key")

        # stdout carries the sanitized line only; stderr is empty on success.
        self.assertEqual(completed.stderr, b"",
                         "a successful title run writes no stderr")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--probe", required=True)
    parser.add_argument("--rom", required=True)
    args = parser.parse_args()

    TitleModeContract.probe = args.probe
    TitleModeContract.rom = pathlib.Path(args.rom)
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(TitleModeContract)
    result = unittest.TextTestRunner(verbosity=2).run(suite)
    return 0 if result.wasSuccessful() else 1


if __name__ == "__main__":
    raise SystemExit(main())
