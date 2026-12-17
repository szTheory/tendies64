#!/usr/bin/env python3
"""Authored controls for the local 37-title sweep driver (Phase 24 plan 24-01).

These are authored-content controls only, never owner images. The committed
Phase 12 title fixture must classify ``reached`` under its own pinned openIPL3
profile; a synthetic malformed image must classify ``refused`` under the retail
profile; and a forced-timeout probe stub must classify ``stalled`` with
``stall_reason`` ``timeout``. Every record and every stdout line is asserted
free of a path, the source filename and a hash-like 64-hex value.

Run directly (no arguments needed) or through CTest:
    python3 -I -B scripts/tests/test_sweep_retail_titles.py
"""

from __future__ import annotations

import json
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
import unittest


ROOT = pathlib.Path(__file__).resolve().parents[2]
DRIVER = ROOT / "scripts" / "sweep-retail-titles.py"
PROBE = ROOT / "build" / "gate" / "tools" / "retail-probe" / "t64-retail-probe"
FIXTURE = ROOT / "build" / "fixtures" / "phase12-title-s32k.z64"
PROFILE = "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k"

REQUIRED_FIELDS = {
    "label", "outcome", "reason", "milestone",
    "tick", "frames", "width", "height", "stall_reason",
}
REFUSAL_REASONS = {"order", "length", "region", "cic", "oversize"}
HASH_LIKE = re.compile(r"[0-9a-fA-F]{64}")


def run_driver(image_dir: pathlib.Path, output: pathlib.Path,
               probe: pathlib.Path = PROBE,
               extra: list[str] | None = None) -> subprocess.CompletedProcess:
    argv = [
        sys.executable, "-I", "-B", str(DRIVER),
        "--probe", str(probe),
        "--image-dir", str(image_dir),
        "--output", str(output),
    ]
    if extra:
        argv.extend(extra)
    return subprocess.run(
        argv,
        cwd=ROOT,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        timeout=180,
        check=False,
    )


class SweepContract(unittest.TestCase):
    def setUp(self) -> None:
        if not DRIVER.is_file():
            self.fail("the sweep driver is missing")
        if not PROBE.is_file():
            self.fail("the retail probe is not built")
        if not FIXTURE.is_file():
            self.fail("the authored title fixture is missing")
        self.scratch = pathlib.Path(tempfile.mkdtemp(prefix="t64-sweep-"))
        self.addCleanup(shutil.rmtree, self.scratch, True)

    def _images(self) -> pathlib.Path:
        images = self.scratch / "images"
        images.mkdir()
        return images

    def _assert_sanitized(self, records_text: str, stdout: str,
                          filename: str) -> None:
        for label, blob in (("output", records_text), ("stdout", stdout)):
            self.assertNotIn("/", blob, f"the {label} must not carry a slash")
            self.assertNotIn("\\", blob,
                             f"the {label} must not carry a separator")
            self.assertNotIn(filename, blob,
                             f"the {label} must not carry the source filename")
            self.assertIsNone(HASH_LIKE.search(blob),
                              f"the {label} must not carry a 64-hex value")

    def test_authored_fixture_classifies_reached(self) -> None:
        images = self._images()
        name = "source-image-001.z64"
        shutil.copy(FIXTURE, images / name)
        output = self.scratch / "sweep.json"

        completed = run_driver(
            images, output,
            extra=["--profile", PROFILE, "--timeout", "150"],
        )
        self.assertEqual(completed.returncode, 0,
                         completed.stderr.decode("utf-8", "replace"))
        stdout = completed.stdout.decode("utf-8")
        self.assertEqual(stdout, "title-01: reached\n",
                         "stdout prints only 'label: outcome'")

        text = output.read_text(encoding="utf-8")
        records = json.loads(text)
        self.assertEqual(len(records), 1)
        record = records[0]
        self.assertEqual(set(record), REQUIRED_FIELDS)
        self.assertEqual(record["label"], "title-01")
        self.assertEqual(record["outcome"], "reached")
        self.assertIn(record["milestone"], {"first_frame", "title_frames"})
        self.assertIsInstance(record["frames"], int)
        self.assertGreater(record["frames"], 0)
        self.assertIsNone(record["stall_reason"])

        self._assert_sanitized(text, stdout, name)

    def test_malformed_image_classifies_refused(self) -> None:
        images = self._images()
        name = "synthetic-bad-image.bin"
        (images / name).write_bytes(b"\x00" * 4096)
        output = self.scratch / "sweep.json"

        completed = run_driver(images, output, extra=["--timeout", "60"])
        self.assertEqual(completed.returncode, 0,
                         completed.stderr.decode("utf-8", "replace"))
        stdout = completed.stdout.decode("utf-8")

        text = output.read_text(encoding="utf-8")
        record = json.loads(text)[0]
        self.assertEqual(set(record), REQUIRED_FIELDS)
        self.assertEqual(record["outcome"], "refused")
        self.assertIn(record["reason"], REFUSAL_REASONS)
        self.assertEqual(record["frames"], 0)
        self.assertIsNone(record["stall_reason"])

        self._assert_sanitized(text, stdout, name)

    def test_forced_timeout_classifies_stalled(self) -> None:
        images = self._images()
        name = "slow-image.z64"
        (images / name).write_bytes(b"\x00" * 4096)
        output = self.scratch / "sweep.json"

        stub = self.scratch / "slow-probe"
        stub.write_text("#!/bin/sh\nexec sleep 30\n", encoding="utf-8")
        stub.chmod(0o755)

        completed = run_driver(
            images, output, probe=stub, extra=["--timeout", "1"],
        )
        self.assertEqual(completed.returncode, 0,
                         completed.stderr.decode("utf-8", "replace"))
        stdout = completed.stdout.decode("utf-8")
        self.assertEqual(stdout, "title-01: stalled\n")

        text = output.read_text(encoding="utf-8")
        record = json.loads(text)[0]
        self.assertEqual(record["outcome"], "stalled")
        self.assertEqual(record["stall_reason"], "timeout")
        self.assertEqual(record["frames"], 0)

        self._assert_sanitized(text, stdout, name)

    def test_labels_are_deterministic_in_sorted_order(self) -> None:
        images = self._images()
        # Deliberately reverse the creation order; discovery sorts by filename.
        (images / "b-second.z64").write_bytes(b"\x00" * 4096)
        (images / "a-first.z64").write_bytes(b"\x00" * 4096)
        output = self.scratch / "sweep.json"

        completed = run_driver(images, output, extra=["--timeout", "60"])
        self.assertEqual(completed.returncode, 0,
                         completed.stderr.decode("utf-8", "replace"))

        records = json.loads(output.read_text(encoding="utf-8"))
        self.assertEqual([record["label"] for record in records],
                         ["title-01", "title-02"])
        self.assertEqual([record["outcome"] for record in records],
                         ["refused", "refused"])
        self.assertEqual(completed.stdout.decode("utf-8"),
                         "title-01: refused\ntitle-02: refused\n")


def main() -> int:
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(SweepContract)
    result = unittest.TextTestRunner(verbosity=2).run(suite)
    return 0 if result.wasSuccessful() else 1


if __name__ == "__main__":
    raise SystemExit(main())
