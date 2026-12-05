#!/usr/bin/env python3
"""Behavioral checks for Phase 16's authored build and first-attempt contract.

These checks use a temporary stub for the SDK's included n64.mk target. They
exercise the checked-in Makefile gate without compiling or launching the private
candidate ROM.
"""

from __future__ import annotations

import hashlib
import json
import os
import pathlib
import subprocess
import tempfile
import unittest


ROOT = pathlib.Path(__file__).resolve().parents[2]
MAKEFILE = ROOT / "fixtures/phase16/Makefile"
CONTRACT = ROOT / "fixtures/phase16/contract.json"
RUN_BINDING = ROOT / "fixtures/phase16/run-binding.json"
FIRST_ATTEMPT = ROOT / "docs/evidence/phase16-first-attempt.json"


def read_json(path: pathlib.Path) -> dict:
    return json.loads(path.read_text(encoding="utf-8"))


class Phase16MakefileBehavior(unittest.TestCase):
    def run_sdk_target(self, header: pathlib.Path | None) -> subprocess.CompletedProcess[str]:
        with tempfile.TemporaryDirectory(prefix="t64-p16-header-") as temporary:
            work = pathlib.Path(temporary)
            sdk = work / "sdk"
            include = sdk / "include"
            include.mkdir(parents=True)
            (include / "n64.mk").write_text(
                ".PHONY: libdragon-guest.z64\n"
                "libdragon-guest.z64:\n"
                "\t@echo SDK_RECIPE_HEADER=$(N64_ROM_HEADER)\n",
                encoding="utf-8",
            )

            command = ["make", "--no-print-directory", "-f", str(MAKEFILE), "libdragon-guest.z64"]
            command.extend([f"N64_INST={sdk}"])
            if header is not None:
                command.append(f"N64_ROM_HEADER={header}")
            env = os.environ.copy()
            env.pop("N64_INST", None)
            env.pop("N64_ROM_HEADER", None)
            return subprocess.run(
                command,
                cwd=work,
                env=env,
                capture_output=True,
                text=True,
                check=False,
            )

    def test_missing_custom_header_is_refused_before_sdk_recipe(self) -> None:
        result = self.run_sdk_target(None)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("N64_ROM_HEADER is required", result.stderr)
        self.assertNotIn("SDK_RECIPE_HEADER=", result.stdout + result.stderr)

    def test_empty_custom_header_is_refused_before_sdk_recipe(self) -> None:
        with tempfile.TemporaryDirectory(prefix="t64-p16-empty-header-") as temporary:
            empty = pathlib.Path(temporary) / "empty.z64"
            empty.touch()
            result = self.run_sdk_target(empty)
        self.assertNotEqual(result.returncode, 0)
        self.assertIn("existing nonempty regular file", result.stderr)
        self.assertNotIn("SDK_RECIPE_HEADER=", result.stdout + result.stderr)

    def test_nonempty_custom_header_reaches_sdk_recipe_variable(self) -> None:
        with tempfile.TemporaryDirectory(prefix="t64-p16-valid-header-") as temporary:
            header = pathlib.Path(temporary) / "custom-header.z64"
            header.write_bytes(b"reviewed custom boot header")
            result = self.run_sdk_target(header)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn(f"SDK_RECIPE_HEADER={header}", result.stdout)


class Phase16ContractBehavior(unittest.TestCase):
    def test_independent_guest_expectation_and_candidate_case_remain_sealed(self) -> None:
        contract = read_json(CONTRACT)
        expected = contract["expected"]
        transcript = expected["transcript"].encode("ascii")
        self.assertEqual(expected["assertion"]["lhs"] * expected["assertion"]["rhs"], expected["assertion"]["result"])
        self.assertEqual(transcript, b"tendies64 libdragon 21\n")
        self.assertEqual(len(transcript), expected["bytes"])
        self.assertEqual(hashlib.sha256(transcript).hexdigest(), expected["sha256"])
        self.assertIn("not derived from a runner observation", expected["source"])

        cases = contract["cases"]
        self.assertEqual([case["id"] for case in cases], [
            "registered-hello-entry-control",
            "standard-libdragon-first-attempt",
        ])
        candidate = cases[1]
        self.assertEqual(candidate["guest_tick_cap"], 600000)
        self.assertEqual(candidate["wall_ms"], 30000)
        self.assertEqual(candidate["artifact"]["distribution"], ["local-only"])
        self.assertFalse(candidate["artifact"]["registered"])
        self.assertIsNone(candidate["artifact"]["runtime_profile_id"])
        self.assertEqual(contract["completion"]["symbol"], "t64_phase16_completion_break")
        self.assertEqual(contract["completion"]["break_code"], 13)

    def test_saved_first_attempt_preserves_prelaunch_refusal_without_guest_pass(self) -> None:
        contract = read_json(CONTRACT)
        binding = read_json(RUN_BINDING)
        attempt = read_json(FIRST_ATTEMPT)
        result = attempt["raw_result"]
        classification = attempt["classification"]

        self.assertTrue(attempt["single_attempt"])
        self.assertEqual(attempt["attempt_number"], 1)
        self.assertEqual(attempt["case_id"], "standard-libdragon-first-attempt")
        self.assertEqual(attempt["boot"], binding["boot"])
        self.assertEqual(attempt["expected"], contract["expected"])
        self.assertEqual(attempt["result_validation"]["accepted"], True)
        self.assertEqual(result["schema_version"], 2)
        self.assertEqual((result["outcome"], result["detail"]), ("harness-error", "refusal"))
        self.assertEqual((result["guest_stop"]["kind"], result["guest_tick"], result["instruction_count"]),
                         ("refused", "0", "0"))
        self.assertEqual(classification["class"], "prelaunch-exact-fixture-identity-refusal")
        self.assertTrue(classification["within_size_limit"])
        self.assertEqual(classification["input_snapshot"], "not-reached")
        self.assertEqual(classification["runner_launch"], "not-started")
        self.assertEqual(classification["guest_progress"], "none")
        self.assertEqual(classification["guest_result"], "not-produced")
        self.assertEqual(classification["guest_capture"], "not-produced")
        self.assertEqual(attempt["supervisor_process"]["exit_code"], 1)
        self.assertFalse(attempt["raw_output_hashes"]["meta"]["present"])
        self.assertFalse(attempt["raw_output_hashes"]["guest_capture"]["present"])
        self.assertEqual(attempt["phase17_handoff"]["guest_boot_path_observed"], False)


if __name__ == "__main__":
    unittest.main(verbosity=2)
