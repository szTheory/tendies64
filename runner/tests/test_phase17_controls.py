#!/usr/bin/env python3
"""Candidate-free admission controls for the opt-in Phase 17 production path.

The staged runner sibling is an inert sentinel.  Every invocation must be
refused before the supervisor can start it; this file never invokes the real
runner or advances the guest.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
ROM = ROOT / "build/phase16/guest/libdragon-guest.z64"
INPUT = ROOT / "build/phase16/empty.input.json"
SUPERVISOR = ROOT / "build/phase17/local/runner/t64-supervisor"
CHECKER = ROOT / "build/phase17/local/runner/t64-result-check"
PROFILE = "ntsc-cart-4m-libdragon-fontfree-v1"
PROFILE_WRONG = "ntsc-cart-4m-libdragon-fontfree-v0"
ROM_SHA256 = "bdc226f055984aa114868afef602196c946b10d66212796d67c8b13f8661c979"
INPUT_SHA256 = "6d5593bc2d95465b44ec7ce7785e5ff7d7d53605de9b039a021bc697d226186d"
FIXTURE_ID = "phase16-libdragon-guest"
INPUT_BYTES = 54


def require(condition: bool, message: str) -> None:
    if not condition:
        raise RuntimeError(message)


def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def invoke_case(stage: Path, name: str, input_bytes: bytes, profile: str) -> None:
    case = stage / name
    case.mkdir()
    work = case / "work"
    work.mkdir()
    input_path = case / "input.json"
    input_path.write_bytes(input_bytes)
    result_path = case / "outer.json"
    meta_path = case / "run.meta"
    sentinel = case / "runner-started"
    args = [
        str(stage / "t64-supervisor"),
        "--real-run-v1",
        "--identity", "real",
        "--result", str(result_path),
        "--meta", str(meta_path),
        "--work-dir", str(work),
        "--wall-ms", "30000",
        "--bound", "600000",
        "--log-limit", "4096",
        "--fixture-id", FIXTURE_ID,
        "--fixture", str(ROM),
        "--fixture-sha256", ROM_SHA256,
        "--profile", profile,
        "--input", str(input_path),
        "--input-size", str(INPUT_BYTES),
        "--input-sha256", INPUT_SHA256,
    ]
    env = os.environ.copy()
    env["T64_PHASE17_SENTINEL"] = str(sentinel)
    completed = subprocess.run(args, cwd=ROOT, env=env, check=False,
                               capture_output=True, text=True, timeout=10)
    (case / "supervisor.stdout.log").write_text(completed.stdout, encoding="utf-8")
    (case / "supervisor.stderr.log").write_text(completed.stderr, encoding="utf-8")
    archive_root = Path(os.environ["T64_PHASE17_EVIDENCE_CASES"])
    archive = archive_root / name
    archive.mkdir(parents=True, exist_ok=True)
    for artifact in ("outer.json", "supervisor.stdout.log",
                     "supervisor.stderr.log"):
        source = case / artifact
        if source.is_file():
            shutil.copyfile(source, archive / artifact)
    require(completed.returncode in (0, 1, 2),
            f"{name}: unexpected supervisor exit {completed.returncode}")
    require(result_path.is_file(), f"{name}: missing refusal record")
    checked = subprocess.run([str(stage / "t64-result-check"), "real-run",
                              str(result_path)], cwd=ROOT, check=False,
                             capture_output=True, text=True, timeout=10)
    (case / "checker.stdout.log").write_text(checked.stdout, encoding="utf-8")
    (case / "checker.stderr.log").write_text(checked.stderr, encoding="utf-8")
    require(checked.returncode == 0,
            f"{name}: strict result checker rejected refusal: {checked.stderr}")
    outer = json.loads(result_path.read_text(encoding="utf-8"))
    require(outer["host"]["status"] == "refused",
            f"{name}: host status was not refused")
    require(outer["host"]["report_valid"] is False,
            f"{name}: refusal claims a child report")
    require(outer["guest"]["stop_kind"] == "refused",
            f"{name}: guest stop was not refused")
    progress = outer["progress"]
    require(progress is not None and progress["guest_ticks"] == "0" and
            progress["retired"] == "0" and progress["milestones"] == [] and
            progress["trace_lost"] is False,
            f"{name}: refusal claimed guest progress")
    require(not sentinel.exists(), f"{name}: inert runner sibling was launched")
    require(list(work.iterdir()) == [], f"{name}: admission created child work files")
    for artifact in ("outer.json", "supervisor.stdout.log",
                     "supervisor.stderr.log", "checker.stdout.log",
                     "checker.stderr.log"):
        source = case / artifact
        if source.is_file():
            shutil.copyfile(source, archive / artifact)


def run_default_control(binary_dir: Path, evidence: Path) -> None:
    case_name = "default-row-closed"
    archive = evidence / case_name
    archive.mkdir(parents=True, exist_ok=True)
    require((binary_dir / "t64-supervisor").is_file() and
            (binary_dir / "t64-result-check").is_file(),
            "default supervisor/checker targets must be built first")
    require(ROM.is_file() and digest(ROM.read_bytes()) == ROM_SHA256,
            "authorized local font-free Phase 17 ROM pin is unavailable")
    input_bytes = INPUT.read_bytes()
    require(len(input_bytes) == INPUT_BYTES and digest(input_bytes) == INPUT_SHA256,
            "sealed empty Phase 17 input schedule is unavailable")
    with tempfile.TemporaryDirectory(prefix="phase17-default-", dir=evidence) as temp:
        stage = Path(temp)
        shutil.copy2(binary_dir / "t64-supervisor", stage / "t64-supervisor")
        shutil.copy2(binary_dir / "t64-result-check", stage / "t64-result-check")
        sentinel_script = stage / "t64-runner-real"
        sentinel_script.write_text(
            "#!/bin/sh\nprintf started > \"$T64_PHASE17_SENTINEL\"\nexit 79\n",
            encoding="utf-8")
        sentinel_script.chmod(0o755)
        work = stage / "work"
        work.mkdir()
        result = stage / "outer.json"
        input_path = stage / "input.json"
        input_path.write_bytes(input_bytes)
        sentinel = stage / "runner-started"
        command = [
            str(stage / "t64-supervisor"), "--real", "--identity", "real",
            "--result", str(result), "--meta", str(stage / "run.meta"),
            "--work-dir", str(work), "--wall-ms", "30000", "--bound", "600000",
            "--log-limit", "4096", "--fixture-id", FIXTURE_ID,
            "--fixture", str(ROM), "--fixture-sha256", ROM_SHA256,
            "--input", str(input_path), "--input-size", str(INPUT_BYTES),
            "--input-sha256", INPUT_SHA256,
        ]
        env = os.environ.copy()
        env["T64_PHASE17_SENTINEL"] = str(sentinel)
        completed = subprocess.run(command, cwd=ROOT, env=env, check=False,
                                   capture_output=True, text=True, timeout=10)
        (archive / "supervisor.stdout.log").write_text(completed.stdout, encoding="utf-8")
        (archive / "supervisor.stderr.log").write_text(completed.stderr, encoding="utf-8")
        require(completed.returncode in (0, 1, 2),
                f"{case_name}: unexpected supervisor exit {completed.returncode}")
        require(result.is_file(), f"{case_name}: default path emitted no refusal")
        checked = subprocess.run([str(stage / "t64-result-check"), "result",
                                  str(result)], cwd=ROOT, check=False,
                                 capture_output=True, text=True, timeout=10)
        (archive / "checker.stdout.log").write_text(checked.stdout, encoding="utf-8")
        (archive / "checker.stderr.log").write_text(checked.stderr, encoding="utf-8")
        shutil.copyfile(result, archive / "outer.json")
        require(checked.returncode == 0,
                f"{case_name}: strict default checker rejected result: {checked.stderr}")
        outer = json.loads(result.read_text(encoding="utf-8"))
        require(outer["schema"] == "t64.result" and outer["schema_version"] == 2,
                f"{case_name}: default invocation changed the v2 result schema")
        require(outer["outcome"] == "harness-error" and
                outer["detail"] == "refusal" and
                outer["guest_stop"]["kind"] == "refused" and
                outer["guest_tick"] == "0" and outer["instruction_count"] == "0" and
                outer["milestones"] == [],
                f"{case_name}: default mode did not refuse without progress")
        require(not sentinel.exists(), f"{case_name}: inert runner sibling was launched")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--admission-only", action="store_true")
    parser.add_argument("--default-only", action="store_true")
    parser.add_argument("--default-binary-dir", type=Path,
                        default=ROOT / "build/phase17/native/runner")
    parser.add_argument("--evidence-dir", type=Path,
                        default=ROOT / "build/phase17/local/evidence/phase17-plan06")
    args = parser.parse_args()
    require(args.admission_only != args.default_only,
            "choose exactly one of --admission-only or --default-only")
    evidence = args.evidence_dir.resolve()
    evidence.mkdir(parents=True, exist_ok=True)
    if args.default_only:
        run_default_control(args.default_binary_dir.resolve(), evidence)
        print("PASS default-only: Phase 17 row absent; v2 refusal has zero progress; inert sibling untouched")
        return 0
    require(ROM.is_file() and digest(ROM.read_bytes()) == ROM_SHA256,
            "authorized local font-free Phase 17 ROM pin is unavailable")
    expected_input = INPUT.read_bytes()
    require(len(expected_input) == INPUT_BYTES and digest(expected_input) == INPUT_SHA256,
            "sealed empty Phase 17 input schedule is unavailable")
    require(SUPERVISOR.is_file() and CHECKER.is_file(),
            "opt-in local supervisor/checker targets must be built first")
    cases = evidence / "admission-cases"
    cases.mkdir(parents=True, exist_ok=True)
    os.environ["T64_PHASE17_EVIDENCE_CASES"] = str(cases)
    with tempfile.TemporaryDirectory(prefix="phase17-admission-", dir=evidence) as temp:
        stage = Path(temp)
        shutil.copy2(SUPERVISOR, stage / "t64-supervisor")
        shutil.copy2(CHECKER, stage / "t64-result-check")
        sentinel_script = stage / "t64-runner-real"
        sentinel_script.write_text(
            "#!/bin/sh\nprintf started > \"$T64_PHASE17_SENTINEL\"\nexit 79\n",
            encoding="utf-8")
        sentinel_script.chmod(0o755)
        invoke_case(stage, "wrong-profile", expected_input, PROFILE_WRONG)
        changed = bytearray(expected_input)
        changed[0] ^= 0x01
        invoke_case(stage, "wrong-input-content", bytes(changed), PROFILE)
        invoke_case(stage, "truncated-input", expected_input[:-1], PROFILE)
        invoke_case(stage, "oversized-input", expected_input + b"\n", PROFILE)
    print("PASS admission-only: wrong profile/content, truncated and oversized input refused; inert sibling untouched")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, RuntimeError, subprocess.SubprocessError) as error:
        print(f"FAIL phase17 admission controls: {error}", file=sys.stderr)
        raise SystemExit(1)
