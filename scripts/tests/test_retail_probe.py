#!/usr/bin/env python3
"""Privacy and shape controls for the local-only retail probe.

Every invocation asserts that standard output is exactly one compact JSON line
with the fixed allowed key set and that no path, title, digest or slash leaks.
The probe reads an image from standard input only; this harness never passes a
path to it.

Run directly or through CTest:
    test_retail_probe.py --probe PATH --rom PATH
"""

from __future__ import annotations

import argparse
import json
import pathlib
import subprocess
import unittest


PROFILE = "ntsc-cart-4m-retail-local-v1"
GUEST_BOUND = 1_000_000
ALLOWED_KEYS = {
    "profile",
    "admission",
    "cic",
    "region",
    "reason",
    "entry_pc",
    "first_pc",
    "first_opcode",
    "first_tick",
    "retired",
    "stalled",
    "stop",
    "guest_bound",
}
REASON_LABELS = {"none", "order", "length", "region", "cic", "oversize"}
FORBIDDEN_TEXTS = ("/", "title", "digest", "sha256")


def run_probe(probe: str, data: bytes) -> subprocess.CompletedProcess:
    return subprocess.run(
        [probe],
        input=data,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        timeout=55,
        check=False,
    )


class ProbeContract(unittest.TestCase):
    probe = ""
    rom = pathlib.Path()

    def parse_single_line(self, completed: subprocess.CompletedProcess) -> dict:
        """Assert one compact JSON line with the allowed key set, return it."""
        stdout = completed.stdout.decode("utf-8")
        lines = stdout.splitlines()
        self.assertEqual(len(lines), 1, "stdout must be exactly one line")
        line = lines[0]
        document = json.loads(line)
        self.assertEqual(set(document), ALLOWED_KEYS)
        self.assertNotIn(": ", line)
        self.assertNotIn(", ", line)
        for forbidden in FORBIDDEN_TEXTS:
            self.assertNotIn(forbidden, line)
        self.assertEqual(document["profile"], PROFILE)
        self.assertEqual(document["guest_bound"], GUEST_BOUND)
        self.assertIn(document["reason"], REASON_LABELS)
        return document

    def test_fixture_is_refused_with_a_sanitized_line(self) -> None:
        image = self.rom.read_bytes()
        completed = run_probe(self.probe, image)
        self.assertEqual(completed.returncode, 1)
        document = self.parse_single_line(completed)
        self.assertEqual(document["admission"], "invalid_rom")
        # The authored fixture has a canonical header and length, so its only
        # refusal is the unknown CIC, not an order or length fault.
        self.assertEqual(document["reason"], "cic")
        self.assertIs(document["retired"], False)
        self.assertIs(document["stalled"], False)
        self.assertIsNone(document["entry_pc"])
        self.assertIsNone(document["first_pc"])
        self.assertIsNone(document["first_opcode"])
        self.assertIsNone(document["first_tick"])
        self.assertIsNone(document["stop"])

    def test_one_byte_is_refused(self) -> None:
        completed = run_probe(self.probe, b"\x00")
        self.assertEqual(completed.returncode, 1)
        document = self.parse_single_line(completed)
        self.assertEqual(document["admission"], "invalid_rom")
        self.assertEqual(document["reason"], "length")
        self.assertIs(document["retired"], False)
        self.assertIs(document["stalled"], False)

    def test_oversize_image_is_refused(self) -> None:
        # Generated in memory; never committed as a fixture.
        data = b"\x00" * (64 * 1024 * 1024 + 1)
        completed = run_probe(self.probe, data)
        self.assertEqual(completed.returncode, 1)
        document = self.parse_single_line(completed)
        self.assertEqual(document["admission"], "oversize")
        self.assertEqual(document["reason"], "oversize")
        self.assertIs(document["retired"], False)
        self.assertIs(document["stalled"], False)
        self.assertIsNone(document["entry_pc"])
        self.assertIsNone(document["first_pc"])
        self.assertIsNone(document["stop"])

    def test_empty_stdin_is_a_usage_error(self) -> None:
        completed = run_probe(self.probe, b"")
        self.assertEqual(completed.returncode, 2)
        self.assertEqual(completed.stdout, b"")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--probe", required=True)
    parser.add_argument("--rom", required=True)
    args = parser.parse_args()

    ProbeContract.probe = args.probe
    ProbeContract.rom = pathlib.Path(args.rom)
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(ProbeContract)
    result = unittest.TextTestRunner(verbosity=2).run(suite)
    return 0 if result.wasSuccessful() else 1


if __name__ == "__main__":
    raise SystemExit(main())
