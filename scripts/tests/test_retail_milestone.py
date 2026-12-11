#!/usr/bin/env python3
"""Privacy, receipt and verdict controls for the local retail milestone check.

The wrapper takes the image path only from T64_RETAIL_ROM, pipes the file to
the stdin-only probe in --milestone mode and writes its sanitized JSON to an
ignored 0600 receipt. This harness asserts the unset-environment usage error,
the admitted-stall failure, the receipt shape and permissions, the absent path
and slash, and that git ignores it. A packaged fake probe isolates the verdict
rule: a probe exit 0 is never a milestone, and a parsed success milestone with
a retired ipl3_complete ends at the diagnostic "bound" stop.

Failure messages never echo the supplied image path.

Run directly or through CTest:
    test_retail_milestone.py --script PATH --rom PATH --root PATH
"""

from __future__ import annotations

import argparse
import json
import os
import pathlib
import shutil
import stat
import subprocess
import tempfile
import unittest


RECEIPT_RELATIVE = pathlib.Path(".planning/local/retail/last.json")
GAME_CODE = "NSME"
SUCCESS_LINE = (
    '{"mode":"milestone","profile":"ntsc-cart-4m-retail-local-v1",'
    '"admission":"ok","cic":"6102","region":"US","reason":"none",'
    '"milestone":"ipl3_complete","boot_tick":1,"boot_pc":2147484672,'
    '"entry_pc":2751463488,"retired":true,"retirement_count":1,'
    '"last_pcs":[2147484672],"stop":"bound","guest_bound":20000000}\n'
)
STALLED_LINE = (
    '{"mode":"milestone","profile":"ntsc-cart-4m-retail-local-v1",'
    '"admission":"ok","cic":"6102","region":"US","reason":"none",'
    '"milestone":"stalled","boot_tick":null,"boot_pc":null,'
    '"entry_pc":2751463488,"retired":true,"retirement_count":1,'
    '"last_pcs":[2751463488],"stop":"bound","guest_bound":4096}\n'
)
# An admitted run that stopped on a refused MMIO access: the probe exits 0,
# the receipt names the refusal, and the wrapper must still print FAIL.
DEVICE_REFUSED_LINE = (
    '{"mode":"milestone","profile":"ntsc-cart-4m-retail-local-v1",'
    '"admission":"ok","cic":"6102","region":"US","reason":"none",'
    '"milestone":"stalled","boot_tick":null,"boot_pc":null,'
    '"entry_pc":2751463488,"retired":true,"retirement_count":12,'
    '"last_pcs":[2751463488],"stop":"device_refused",'
    '"last_refusal_address":68157440,"last_refusal_width":4,'
    '"last_refusal_region":9,"last_refusal_status":19,'
    '"guest_bound":4096}\n'
)
REFUSAL_MEMBERS = ("address", "width", "region", "status")


def run_wrapper(script: pathlib.Path, root: pathlib.Path, rom: str | None,
                env_extra: dict | None = None) -> subprocess.CompletedProcess:
    env = dict(os.environ)
    env.pop("T64_RETAIL_ROM", None)
    env.pop("T64_RETAIL_RECEIPT_DIR", None)
    if rom is not None:
        env["T64_RETAIL_ROM"] = rom
    if env_extra:
        env.update(env_extra)
    return subprocess.run(
        ["sh", str(script)],
        cwd=root,
        env=env,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        timeout=55,
        check=False,
    )


class MilestoneContract(unittest.TestCase):
    script = ""
    rom = ""
    root = pathlib.Path()

    def setUp(self) -> None:
        self.receipt = self.root / RECEIPT_RELATIVE
        self.addCleanup(self._remove_receipt)

    def _remove_receipt(self) -> None:
        try:
            self.receipt.unlink()
        except FileNotFoundError:
            pass

    def _make_packaged(self, body: str) -> tuple[pathlib.Path, pathlib.Path]:
        """Copy the wrapper beside a fake packaged probe in a temp tree."""
        package = pathlib.Path(tempfile.mkdtemp(prefix="t64-milestone-"))
        self.addCleanup(shutil.rmtree, package)
        scripts = package / "scripts"
        scripts.mkdir()
        wrapper = scripts / "check-retail-milestone.sh"
        shutil.copy(self.script, wrapper)
        probe = scripts / "t64-retail-probe"
        probe.write_text(body, encoding="utf-8")
        probe.chmod(0o755)
        return wrapper, package

    def _assert_private(self, label: str, text: str) -> None:
        """The sanitized receipt boundary shared by the positive and seeded
        negative cases: no image path, no path separator, no game code and no
        title/digest text."""
        self.assertFalse(self.rom in text,
                         f"the {label} must not carry the image path")
        self.assertNotIn("/", text,
                         f"the {label} must not carry a path separator")
        self.assertNotIn(GAME_CODE, text,
                         f"the {label} must not carry a game code")
        for forbidden in ("title", "digest", "sha256"):
            self.assertNotIn(forbidden, text)

    def test_unset_environment_is_a_usage_error(self) -> None:
        completed = run_wrapper(pathlib.Path(self.script), self.root, None)
        self.assertEqual(completed.returncode, 2,
                         "unset T64_RETAIL_ROM must be a usage error")
        self.assertEqual(completed.stdout, b"",
                         "the usage error prints no standard output")
        self.assertFalse(self.receipt.exists(),
                         "no receipt is written without an image")

    def test_admitted_stalled_run_is_a_private_failure(self) -> None:
        completed = run_wrapper(pathlib.Path(self.script), self.root, self.rom)
        self.assertEqual(completed.returncode, 1,
                         "a stalled admitted run must exit 1")
        self.assertEqual(completed.stdout, b"retail-milestone: FAIL\n")

        self.assertTrue(self.receipt.is_file(),
                        "the admitted run must write a receipt")
        receipt_text = self.receipt.read_text(encoding="utf-8")
        self.assertEqual(len(receipt_text.splitlines()), 1,
                         "the receipt is exactly one line")
        document = json.loads(receipt_text)
        self.assertEqual(document["mode"], "milestone")
        self.assertEqual(document["admission"], "ok")
        self.assertEqual(document["milestone"], "stalled")
        self.assertIs(document["retired"], True)
        self.assertEqual(document["stop"], "bound")
        self.assertIsNone(document["boot_pc"])
        self.assertIn("last_pcs", document)

        stdout_text = completed.stdout.decode("utf-8")
        stderr_text = completed.stderr.decode("utf-8")
        for label, text in (
            ("receipt", receipt_text),
            ("stdout", stdout_text),
            ("stderr", stderr_text),
        ):
            self._assert_private(label, text)

        mode = stat.S_IMODE(self.receipt.stat().st_mode)
        self.assertEqual(mode & 0o077, 0,
                         "the receipt must not be group or other accessible")

        planning_git = self.root / ".planning" / ".git"
        if planning_git.exists():
            ignored = subprocess.run(
                ["git", "-C", str(self.root / ".planning"), "check-ignore",
                 "-q", "local/retail/last.json"],
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                timeout=30,
                check=False,
            )
        else:
            ignored = subprocess.run(
                ["git", "-C", str(self.root), "check-ignore", "-q",
                 str(RECEIPT_RELATIVE)],
                stdout=subprocess.PIPE,
                stderr=subprocess.PIPE,
                timeout=30,
                check=False,
            )
        self.assertEqual(ignored.returncode, 0, "git must ignore the receipt")

    def test_success_milestone_prints_pass(self) -> None:
        wrapper, package = self._make_packaged(
            "#!/bin/sh\ncat >/dev/null\nprintf '%s' '" + SUCCESS_LINE + "'\n")
        completed = run_wrapper(wrapper, package, self.rom)
        self.assertEqual(completed.returncode, 0,
                         "a success milestone ending at bound must pass")
        self.assertEqual(completed.stdout, b"retail-milestone: PASS\n")
        receipt = package / RECEIPT_RELATIVE
        self.addCleanup(lambda: receipt.unlink(missing_ok=True))
        text = receipt.read_text(encoding="utf-8")
        self.assertEqual(json.loads(text)["milestone"], "ipl3_complete")
        self.assertEqual(stat.S_IMODE(receipt.stat().st_mode) & 0o077, 0)

    def test_probe_exit_zero_with_stalled_receipt_fails(self) -> None:
        wrapper, package = self._make_packaged(
            "#!/bin/sh\ncat >/dev/null\nprintf '%s' '" + STALLED_LINE + "'\n")
        completed = run_wrapper(wrapper, package, self.rom)
        self.assertEqual(completed.returncode, 1,
                         "a stalled receipt must fail even at probe exit 0")
        self.assertEqual(completed.stdout, b"retail-milestone: FAIL\n")

    def test_success_milestone_without_retirement_fails(self) -> None:
        line = SUCCESS_LINE.replace('"retired":true', '"retired":false')
        wrapper, package = self._make_packaged(
            "#!/bin/sh\ncat >/dev/null\nprintf '%s' '" + line + "'\n")
        completed = run_wrapper(wrapper, package, self.rom)
        self.assertEqual(completed.returncode, 1,
                         "ipl3_complete without a retirement must fail")

    def test_success_milestone_with_loss_stop_fails(self) -> None:
        line = SUCCESS_LINE.replace('"stop":"bound"', '"stop":"lost"')
        wrapper, package = self._make_packaged(
            "#!/bin/sh\ncat >/dev/null\nprintf '%s' '" + line + "'\n")
        completed = run_wrapper(wrapper, package, self.rom)
        self.assertEqual(completed.returncode, 1,
                         "a lost stop without a success milestone must fail")

    def test_device_refused_receipt_names_the_refusal_and_fails(self) -> None:
        # The fake probe exits 0 (the admitted stall); the wrapper is the
        # verdict authority and must not pass a device_refused run.
        wrapper, package = self._make_packaged(
            "#!/bin/sh\ncat >/dev/null\nprintf '%s' '"
            + DEVICE_REFUSED_LINE + "'\n")
        completed = run_wrapper(wrapper, package, self.rom)
        self.assertEqual(completed.returncode, 1,
                         "a device_refused receipt must exit 1")
        self.assertEqual(completed.stdout, b"retail-milestone: FAIL\n",
                         "the wrapper must never print PASS for device_refused")

        receipt = package / RECEIPT_RELATIVE
        self.addCleanup(lambda: receipt.unlink(missing_ok=True))
        text = receipt.read_text(encoding="utf-8")
        document = json.loads(text)
        self.assertEqual(document["stop"], "device_refused")
        self.assertIs(document["retired"], True)
        for member in REFUSAL_MEMBERS:
            key = f"last_refusal_{member}"
            self.assertIn(key, document, f"the receipt must report {key}")
            self.assertTrue(document[key] is None
                            or isinstance(document[key], int),
                            f"{key} must be a number or null")
        self.assertIsInstance(document["last_refusal_address"], int)
        self.assertEqual(document["last_refusal_width"], 4)
        self.assertEqual(document["last_refusal_region"], 9)
        self.assertEqual(document["last_refusal_status"], 19)
        self._assert_private("receipt", text)
        self._assert_private("stdout", completed.stdout.decode("utf-8"))
        self._assert_private("stderr", completed.stderr.decode("utf-8"))
        self.assertEqual(stat.S_IMODE(receipt.stat().st_mode) & 0o077, 0,
                         "the refusal receipt must stay 0600")

    def test_absolute_path_receipt_is_rejected(self) -> None:
        # A seeded receipt carrying an absolute path must trip the sanitizer;
        # this proves the check used above is not vacuous.
        seeded = DEVICE_REFUSED_LINE.replace(
            '"admission":"ok"',
            '"admission":"ok","image":"/opt/owner/image.z64"')
        with self.assertRaises(AssertionError):
            self._assert_private("receipt", seeded)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--script", required=True)
    parser.add_argument("--rom", required=True)
    parser.add_argument("--root", required=True)
    args = parser.parse_args()

    MilestoneContract.script = args.script
    MilestoneContract.rom = args.rom
    MilestoneContract.root = pathlib.Path(args.root)
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(MilestoneContract)
    result = unittest.TextTestRunner(verbosity=2).run(suite)
    return 0 if result.wasSuccessful() else 1


if __name__ == "__main__":
    raise SystemExit(main())
