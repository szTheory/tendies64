#!/usr/bin/env python3
"""Mutation controls for the fixed Phase 17 metadata-only fixture generator."""

from __future__ import annotations

import hashlib
import importlib.util
import json
import pathlib
import shutil
import tempfile
import unittest


ROOT = pathlib.Path(__file__).resolve().parents[2]
GENERATOR = ROOT / "scripts/build-phase17-fixture.py"
SPEC = importlib.util.spec_from_file_location("build_phase17_fixture", GENERATOR)
if SPEC is None or SPEC.loader is None:
    raise RuntimeError("cannot load Phase 17 fixture generator")
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class Phase17FixtureGeneratorBehavior(unittest.TestCase):
    def make_tree(self) -> pathlib.Path:
        temporary = tempfile.TemporaryDirectory(prefix="tendies64-p17-03-")
        self.addCleanup(temporary.cleanup)
        target = pathlib.Path(temporary.name)
        for relative in MODULE.FIXED_LIMITS:
            source = ROOT / relative
            if not source.exists():
                continue
            destination = target / relative
            destination.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(source, destination)
        header_sha = hashlib.sha256(
            (target / "core/t64_phase17_boot_pins.h").read_bytes()
        ).hexdigest()
        admission_test_sha = hashlib.sha256(
            (target / "core/tests/test_phase17_admission.c").read_bytes()
        ).hexdigest()
        review = {
            "schema": "t64.phase17-pin-correction-review",
            "schema_version": 1,
            "prior_review": {
                "path": "docs/evidence/phase17-review-wave-1.json",
                "sha256": "f9afd7f19e1c1ffb16edc03837e65d42c1bbb559132e8691149516c4e71e321b",
                "profile_sha256": MODULE.PHASE17_WAVE1_PROFILE_SHA256,
            },
            "pin_mismatches": [
                {
                    "file": "core/t64_phase17_boot_pins.h",
                    "macro": "T64_PHASE17_PAYLOAD_SHA256_BYTES",
                    "prior_sha256": MODULE.PHASE17_OLD_CORE_PAYLOAD_SHA256,
                    "expected_sha256": MODULE.PHASE17_EXPECTED_CORE_PAYLOAD_SHA256,
                },
                {
                    "file": "core/t64_phase17_boot_pins.h",
                    "macro": "T64_PHASE17_ROM_SHA256_BYTES",
                    "prior_sha256": MODULE.PHASE17_OLD_CORE_ROM_SHA256,
                    "expected_sha256": MODULE.PHASE17_EXPECTED_CORE_ROM_SHA256,
                },
            ],
            "correction": {
                "disposition": "corrected-mismatched-profile-pins",
                "source_sha256": header_sha,
                "profile_sha256": MODULE.PHASE17_PROFILE_SHA256,
            },
            "reviewed_commit": "0" * 40,
            "reviewed_tree": "0" * 40,
            "reviewer": "independent Codex core reviewer",
            "verdict": "pass",
            "findings": [],
            "open_blockers": [],
            "changed_paths": [
                "core/t64_phase17_boot_pins.h",
                "core/tests/test_phase17_admission.c",
            ],
            "source_sha256": {
                "core/t64_phase17_boot_pins.h": header_sha,
                "core/tests/test_phase17_admission.c": admission_test_sha,
            },
            "profile_sha256": MODULE.PHASE17_PROFILE_SHA256,
        }
        self.write_json(target, "docs/evidence/phase17-review-pin-correction.json", review)
        binding_path = target / "fixtures/phase17/run-binding.json"
        binding = json.loads(binding_path.read_text(encoding="utf-8"))
        binding["correction_review_sha256"] = hashlib.sha256(
            (target / "docs/evidence/phase17-review-pin-correction.json").read_bytes()
        ).hexdigest()
        self.write_json(target, "fixtures/phase17/run-binding.json", binding)
        (target / "fixtures/phase17/run-binding.sha256").write_text(
            hashlib.sha256(binding_path.read_bytes()).hexdigest() + "\n", encoding="ascii"
        )
        # The v1 pins header path (plan 17-06) requires the wave-3 receipt to pin
        # the current binding; carry the synthetic binding hash into it.
        wave3_path = target / "docs/evidence/phase17-review-wave-3.json"
        if wave3_path.is_file():
            wave3 = json.loads(wave3_path.read_text(encoding="utf-8"))
            wave3.setdefault("evidence_hashes", {})["run_binding_sha256"] = hashlib.sha256(
                binding_path.read_bytes()
            ).hexdigest()
            self.write_json(target, "docs/evidence/phase17-review-wave-3.json", wave3)
        return target

    def write_json(self, root: pathlib.Path, relative: str, value: object) -> None:
        (root / relative).write_text(json.dumps(value, indent=2) + "\n", encoding="utf-8")

    def test_valid_fixed_records_emit_only_a_metadata_initializer(self) -> None:
        tree = self.make_tree()
        include = MODULE.validate_tree(tree)
        text = include.decode("ascii")
        self.assertLess(len(include), 512)
        self.assertIn("phase16-libdragon-guest", text)
        self.assertIn(MODULE.PHASE16_ROM_SHA256, text)
        self.assertIn(MODULE.PHASE17_PROFILE_SHA256, text)
        self.assertIn("23u", text)
        self.assertNotIn("80371240", text)
        self.assertNotIn("ROM_BYTES", text)

    def test_generator_writes_the_one_fixed_output_atomically(self) -> None:
        tree = self.make_tree()
        output = tree / MODULE.OUTPUT_REL
        MODULE.generate_output(tree, MODULE.OUTPUT_REL)
        self.assertEqual(output.read_bytes(), MODULE.validate_tree(tree))
        self.assertTrue(output.is_file())
        self.assertEqual(sorted(path.name for path in output.parent.iterdir()),
                         ["t64_phase17_fixture.inc", "t64_phase17_run_v1_pins.h"])

    def test_output_path_is_not_caller_selectable(self) -> None:
        tree = self.make_tree()
        with self.assertRaises(MODULE.Refusal):
            MODULE._output_path(tree, "../candidate.z64")
        with self.assertRaises(MODULE.Refusal):
            MODULE._output_path(tree, "build/phase17/other.inc")

    def test_unexpected_cli_input_paths_are_rejected_by_argument_parser(self) -> None:
        with self.assertRaises(SystemExit) as raised:
            MODULE.main(["--check", "--rom", "/tmp/arbitrary.z64"])
        self.assertEqual(raised.exception.code, 2)

    def test_stale_binding_sidecar_is_refused(self) -> None:
        tree = self.make_tree()
        sidecar = tree / "fixtures/phase17/run-binding.sha256"
        sidecar.write_text("0" * 64 + "\n", encoding="ascii")
        with self.assertRaises(MODULE.Refusal):
            MODULE.validate_tree(tree)

    def test_corrective_review_is_mandatory_before_row_generation(self) -> None:
        tree = self.make_tree()
        review_path = tree / "docs/evidence/phase17-review-pin-correction.json"
        review_path.unlink()
        output = tree / MODULE.OUTPUT_REL
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_text("stale initializer\n", encoding="ascii")
        with self.assertRaises(MODULE.Refusal):
            MODULE.generate_output(tree, MODULE.OUTPUT_REL)
        self.assertFalse(output.exists())

    def test_corrective_review_binds_the_admission_test_source(self) -> None:
        tree = self.make_tree()
        review_path = tree / "docs/evidence/phase17-review-pin-correction.json"
        review = json.loads(review_path.read_text(encoding="utf-8"))
        review["source_sha256"]["core/tests/test_phase17_admission.c"] = "0" * 64
        self.write_json(tree, "docs/evidence/phase17-review-pin-correction.json", review)
        binding_path = tree / "fixtures/phase17/run-binding.json"
        binding = json.loads(binding_path.read_text(encoding="utf-8"))
        binding["correction_review_sha256"] = hashlib.sha256(
            review_path.read_bytes()
        ).hexdigest()
        self.write_json(tree, "fixtures/phase17/run-binding.json", binding)
        (tree / "fixtures/phase17/run-binding.sha256").write_text(
            hashlib.sha256(binding_path.read_bytes()).hexdigest() + "\n",
            encoding="ascii",
        )
        with self.assertRaises(MODULE.Refusal):
            MODULE.validate_tree(tree)

    def test_resealed_profile_escape_is_refused(self) -> None:
        tree = self.make_tree()
        binding_path = tree / "fixtures/phase17/run-binding.json"
        binding = json.loads(binding_path.read_text(encoding="utf-8"))
        binding["profile"]["id"] = 'bad";candidate'
        changed = (json.dumps(binding, indent=2) + "\n").encode("utf-8")
        binding_path.write_bytes(changed)
        (tree / "fixtures/phase17/run-binding.sha256").write_text(
            hashlib.sha256(changed).hexdigest() + "\n", encoding="ascii"
        )
        with self.assertRaises(MODULE.Refusal):
            MODULE.validate_tree(tree)

    def test_altered_rights_cannot_leave_a_stale_row(self) -> None:
        tree = self.make_tree()
        output = tree / MODULE.OUTPUT_REL
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_text("stale initializer\n", encoding="ascii")
        manifest_path = tree / "fixtures/phase16/manifest.json"
        manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        manifest["entries"][0]["distribution"] = ["public"]
        self.write_json(tree, "fixtures/phase16/manifest.json", manifest)
        with self.assertRaises(MODULE.Refusal):
            MODULE.generate_output(tree, MODULE.OUTPUT_REL)
        self.assertFalse(output.exists())

    def test_symlink_and_overlong_rom_files_are_refused(self) -> None:
        tree = self.make_tree()
        relative = "build/phase16/guest/libdragon-guest.z64"
        rom_path = tree / relative
        rom_path.unlink()
        rom_path.symlink_to(ROOT / relative)
        with self.assertRaises(MODULE.Refusal):
            MODULE.validate_tree(tree)

        rom_path.unlink()
        shutil.copyfile(ROOT / relative, rom_path)
        with rom_path.open("ab") as rom_file:
            rom_file.write(b"x")
        with self.assertRaises(MODULE.Refusal):
            MODULE.validate_tree(tree)

    def test_missing_malformed_and_unexpected_fields_are_refused(self) -> None:
        tree = self.make_tree()
        (tree / "fixtures/phase17/boot-policy.json").unlink()
        with self.assertRaises(MODULE.Refusal):
            MODULE.validate_tree(tree)

        tree = self.make_tree()
        (tree / "fixtures/phase17/run-binding.json").write_text("{\n", encoding="utf-8")
        with self.assertRaises(MODULE.Refusal):
            MODULE.validate_tree(tree)

        tree = self.make_tree()
        binding_path = tree / "fixtures/phase17/run-binding.json"
        binding = json.loads(binding_path.read_text(encoding="utf-8"))
        binding["unexpected"] = "field"
        changed = (json.dumps(binding, indent=2) + "\n").encode("utf-8")
        binding_path.write_bytes(changed)
        (tree / "fixtures/phase17/run-binding.sha256").write_text(
            hashlib.sha256(changed).hexdigest() + "\n", encoding="ascii"
        )
        with self.assertRaises(MODULE.Refusal):
            MODULE.validate_tree(tree)


if __name__ == "__main__":
    unittest.main(verbosity=2)
