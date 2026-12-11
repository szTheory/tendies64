#!/usr/bin/env python3
"""Privacy, ignore and permission controls for the local retail boot check.

The wrapper takes the image path only from T64_RETAIL_ROM, pipes the file to the
stdin-only probe and writes its sanitized JSON to an ignored 0600 receipt. This
harness asserts the unset-environment usage error, the refusal receipt, the
absence of the supplied image path and of any slash from the receipt and the
captured output, the receipt's permission bits, and that git ignores it.

Failure messages never echo the supplied image path.

Run directly or through CTest:
    test_retail_check.py --script PATH --rom PATH --root PATH
"""

from __future__ import annotations

import argparse
import json
import os
import pathlib
import stat
import subprocess
import unittest


RECEIPT_RELATIVE = pathlib.Path(".planning/local/retail/last.json")


def run_check(script: str, root: pathlib.Path, rom: str | None) -> subprocess.CompletedProcess:
    """Run the wrapper with T64_RETAIL_ROM unset or set to ``rom``."""
    env = dict(os.environ)
    env.pop("T64_RETAIL_ROM", None)
    if rom is not None:
        env["T64_RETAIL_ROM"] = rom
    return subprocess.run(
        ["sh", script],
        cwd=root,
        env=env,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        timeout=55,
        check=False,
    )


class RetailCheckContract(unittest.TestCase):
    script = ""
    rom = ""
    root = pathlib.Path()

    def setUp(self) -> None:
        self.receipt = self.root / RECEIPT_RELATIVE
        self.addCleanup(self._remove_receipt)

    def _remove_receipt(self) -> None:
        # Remove only the receipt this test may have created.
        try:
            self.receipt.unlink()
        except FileNotFoundError:
            pass

    def test_unset_environment_is_a_usage_error(self) -> None:
        completed = run_check(self.script, self.root, None)
        self.assertEqual(completed.returncode, 2, "unset T64_RETAIL_ROM must be a usage error")
        self.assertEqual(completed.stdout, b"", "the usage error prints no standard output")
        self.assertFalse(self.receipt.exists(), "no receipt is written without an image")

    def test_refused_image_produces_a_private_receipt(self) -> None:
        completed = run_check(self.script, self.root, self.rom)
        self.assertEqual(completed.returncode, 1, "the refused synthetic image must exit 1")
        self.assertEqual(completed.stdout, b"retail-boot: FAIL\n")

        self.assertTrue(self.receipt.is_file(), "the refused run must write a receipt")
        receipt_text = self.receipt.read_text(encoding="utf-8")
        document = json.loads(receipt_text)
        self.assertEqual(document["admission"], "invalid_rom")

        stdout_text = completed.stdout.decode("utf-8")
        stderr_text = completed.stderr.decode("utf-8")
        for label, text in (
            ("receipt", receipt_text),
            ("stdout", stdout_text),
            ("stderr", stderr_text),
        ):
            self.assertFalse(self.rom in text, f"the {label} must not carry the supplied image path")
            self.assertNotIn("/", text, f"the {label} must not carry a path separator")

        mode = stat.S_IMODE(self.receipt.stat().st_mode)
        self.assertEqual(mode & 0o077, 0, "the receipt must not be group or other accessible")

        # .planning may be a private submodule: its own repository owns the
        # ignore rule for local receipts. Check there when a nested .git
        # exists, and in the superproject otherwise (including a CI checkout
        # that did not initialize the submodule).
        planning_git = self.root / ".planning" / ".git"
        if planning_git.exists():
            ignored = subprocess.run(
                ["git", "-C", str(self.root / ".planning"), "check-ignore", "-q",
                 "local/retail/last.json"],
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                timeout=30,
                check=False,
            )
        else:
            ignored = subprocess.run(
                ["git", "-C", str(self.root), "check-ignore", "-q", str(RECEIPT_RELATIVE)],
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                timeout=30,
                check=False,
            )
        self.assertEqual(ignored.returncode, 0, "git must ignore the receipt")


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--script", required=True)
    parser.add_argument("--rom", required=True)
    parser.add_argument("--root", required=True)
    args = parser.parse_args()

    RetailCheckContract.script = args.script
    RetailCheckContract.rom = args.rom
    RetailCheckContract.root = pathlib.Path(args.root)
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(RetailCheckContract)
    result = unittest.TextTestRunner(verbosity=2).run(suite)
    return 0 if result.wasSuccessful() else 1


if __name__ == "__main__":
    raise SystemExit(main())
