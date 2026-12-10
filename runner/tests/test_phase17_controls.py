#!/usr/bin/env python3
"""Candidate-free admission and host lifecycle controls for Phase 17.

Candidate admission invocations use inert sentinels and must refuse before
launch. Lifecycle invocations use a separate authored noncandidate test
binding and inert protocol child; they exercise production supervisor
process/report handling without invoking the Phase 17 runner or guest.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
import time
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
ROM = ROOT / "build/phase16/guest/libdragon-guest.z64"
INPUT = ROOT / "build/phase16/empty.input.json"
SUPERVISOR = ROOT / "build/phase17/local/runner/t64-supervisor"
CHECKER = ROOT / "build/phase17/local/runner/t64-result-check"
AUTHORED_RUNNER_DIR = ROOT / "build/phase17/native/runner"
AUTHORED_HELLO = ROOT / "build/fixtures/hello.z64"
AUTHORED_INPUT = ROOT / "build/fixtures/hello.input.json"
PHASE17_TEST_DIR = ROOT / "build/phase17/local/runner"
PHASE17_TEST_SUPERVISOR = PHASE17_TEST_DIR / "t64-supervisor-phase17-test"
PHASE17_TEST_CHECKER = PHASE17_TEST_DIR / "t64-result-check-phase17-test"
PHASE17_TEST_CHILD = PHASE17_TEST_DIR / "t64-phase17-test-child"
PROFILE = "ntsc-cart-4m-libdragon-fontfree-v1"
PROFILE_WRONG = "ntsc-cart-4m-libdragon-fontfree-v0"
AUTHORED_PROFILE = "ntsc-cart-4m-openipl3-warm-v1"
ROM_SHA256 = "bdc226f055984aa114868afef602196c946b10d66212796d67c8b13f8661c979"
AUTHORED_ROM_SHA256 = "fa276cc175a4e764b6fd5413193c44b51f38fd8135e33e400032827e02f27c7c"
INPUT_SHA256 = "6d5593bc2d95465b44ec7ce7785e5ff7d7d53605de9b039a021bc697d226186d"
FIXTURE_ID = "phase16-libdragon-guest"
INPUT_BYTES = 54


def require(condition: bool, message: str) -> None:
    if not condition:
        raise RuntimeError(message)


def digest(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def invoke_case(stage: Path, name: str, input_bytes: bytes, profile: str,
                fixture_bytes: bytes | None = None,
                fixture_id: str = FIXTURE_ID,
                fixture_sha256: str = ROM_SHA256,
                input_size: int = INPUT_BYTES,
                input_sha256: str = INPUT_SHA256) -> None:
    case = stage / name
    case.mkdir()
    work = case / "work"
    work.mkdir()
    input_path = case / "input.json"
    input_path.write_bytes(input_bytes)
    fixture_path = ROM
    if fixture_bytes is not None:
        fixture_path = case / "fixture.z64"
        fixture_path.write_bytes(fixture_bytes)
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
        "--fixture-id", fixture_id,
        "--fixture", str(fixture_path),
        "--fixture-sha256", fixture_sha256,
        "--profile", profile,
        "--input", str(input_path),
        "--input-size", str(input_size),
        "--input-sha256", input_sha256,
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


def run_local_v2_control(evidence: Path) -> None:
    case_name = "local-v2-refuses-phase17-row"
    archive = evidence / case_name
    archive.mkdir(parents=True, exist_ok=True)
    require(SUPERVISOR.is_file() and CHECKER.is_file(),
            "opt-in local supervisor/checker targets must be built first")
    require(ROM.is_file() and digest(ROM.read_bytes()) == ROM_SHA256,
            "authorized local font-free Phase 17 ROM pin is unavailable")
    input_bytes = INPUT.read_bytes()
    require(len(input_bytes) == INPUT_BYTES and digest(input_bytes) == INPUT_SHA256,
            "sealed empty Phase 17 input schedule is unavailable")
    with tempfile.TemporaryDirectory(prefix="phase17-local-v2-", dir=evidence) as temp:
        stage = Path(temp)
        shutil.copy2(SUPERVISOR, stage / "t64-supervisor")
        shutil.copy2(CHECKER, stage / "t64-result-check")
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
        require(result.is_file(), f"{case_name}: expected v2 refusal is missing")
        checked = subprocess.run([str(stage / "t64-result-check"), "result",
                                  str(result)], cwd=ROOT, check=False,
                                 capture_output=True, text=True, timeout=10)
        (archive / "checker.stdout.log").write_text(checked.stdout, encoding="utf-8")
        (archive / "checker.stderr.log").write_text(checked.stderr, encoding="utf-8")
        shutil.copyfile(result, archive / "outer.json")
        require(checked.returncode == 0,
                f"{case_name}: strict v2 checker rejected refusal: {checked.stderr}")
        outer = json.loads(result.read_text(encoding="utf-8"))
        require(outer["schema"] == "t64.result" and outer["schema_version"] == 2,
                f"{case_name}: v2 invocation changed result schema")
        require(outer["outcome"] == "harness-error" and
                outer["detail"] == "refusal" and
                outer["guest_stop"]["kind"] == "refused" and
                outer["guest_tick"] == "0" and
                outer["instruction_count"] == "0" and
                outer["milestones"] == [],
                f"{case_name}: legacy route did not refuse without progress")
        require(not sentinel.exists(), f"{case_name}: inert runner sibling was launched")
        require(list(work.iterdir()) == [], f"{case_name}: legacy refusal created child work files")


def run_authored_lifecycle_controls(evidence: Path) -> None:
    case_name = "authored-noncandidate-lifecycle"
    archive = evidence / case_name
    archive.mkdir(parents=True, exist_ok=True)
    test_driver = AUTHORED_RUNNER_DIR / "test_real_runner"
    runner = AUTHORED_RUNNER_DIR / "t64-runner-real"
    checker = AUTHORED_RUNNER_DIR / "t64-result-check"
    supervisor = AUTHORED_RUNNER_DIR / "t64-supervisor"
    supervisor_test = AUTHORED_RUNNER_DIR / "t64-supervisor-test"
    require(all(path.is_file() for path in
                (test_driver, runner, checker, supervisor, supervisor_test)),
            "authored noncandidate lifecycle targets must be built first")
    require(AUTHORED_HELLO.is_file() and
            digest(AUTHORED_HELLO.read_bytes()) ==
            "fa276cc175a4e764b6fd5413193c44b51f38fd8135e33e400032827e02f27c7c",
            "authored noncandidate hello ROM identity is unavailable")
    require(AUTHORED_INPUT.is_file(),
            "authored noncandidate schedule is unavailable")
    command = [str(test_driver), str(runner), str(checker), str(supervisor),
               str(supervisor_test)]
    env = os.environ.copy()
    env["T64_TEST_HELLO_PATH"] = str(AUTHORED_HELLO)
    env["T64_TEST_INPUT_PATH"] = str(AUTHORED_INPUT)
    completed = subprocess.run(command, cwd=ROOT, env=env, check=False,
                               capture_output=True, text=True, timeout=120)
    (archive / "lifecycle.stdout.log").write_text(completed.stdout,
                                                   encoding="utf-8")
    (archive / "lifecycle.stderr.log").write_text(completed.stderr,
                                                   encoding="utf-8")
    passed = re.findall(r"^ok \d+ - (.+)$", completed.stdout, re.MULTILINE)
    require(completed.returncode == 0,
            f"{case_name}: test driver exited {completed.returncode}")
    require("1..23" in completed.stdout and len(passed) == 23 and
            "not ok " not in completed.stdout,
            f"{case_name}: expected 23 passing authored lifecycle cases")
    required = (
        "actual producer exits successfully after guest completion",
        "bounded execution validates as timeout",
        "malformed canonical schedule refuses before launch",
        "nonzero child exit overrides guest pass",
        "missing child report after real output",
        "truncated child report after real output",
        "oversize child report after real output",
        "malformed child report after real output",
        "unknown child report field after real output",
        "missing log hash in an otherwise valid child report",
        "closed capture descriptor after guest report",
        "runner crash after correct guest text",
        "wall kill after correct guest text",
        "missing logical input refuses before child launch",
    )
    for marker in required:
        require(marker in completed.stdout,
                f"{case_name}: missing lifecycle assertion {marker!r}")


def run_v1_authored_lifecycle_controls(evidence: Path) -> None:
    case_name = "phase17-v1-authored-noncandidate-lifecycle"
    archive_root = evidence / case_name
    archive_root.mkdir(parents=True, exist_ok=True)
    require(all(path.is_file() for path in
                (PHASE17_TEST_SUPERVISOR, PHASE17_TEST_CHECKER,
                 PHASE17_TEST_CHILD)),
            "test-only v1 supervisor/checker/child targets must be built first")
    require(AUTHORED_HELLO.is_file() and
            digest(AUTHORED_HELLO.read_bytes()) == AUTHORED_ROM_SHA256,
            "authored noncandidate hello ROM identity is unavailable")
    input_bytes = AUTHORED_INPUT.read_bytes()
    require(len(input_bytes) == 54 and digest(input_bytes) == INPUT_SHA256,
            "authored noncandidate input schedule identity is unavailable")

    modes = (
        ("valid-nonpass", "ok", True, "fail", "unsupported"),
        ("malformed", "invalid-report", False, "not-observed", "none"),
        ("truncated", "invalid-report", False, "not-observed", "none"),
        ("oversized", "invalid-report", False, "not-observed", "none"),
        ("output-mismatch", "invalid-report", False, "not-observed", "none"),
        ("output-overflow", "output-overflow", True, "fail", "output-overflow"),
        ("guest-bound", "ok", True, "timeout", "guest-bound"),
        ("nonzero-exit", "child-exit", True, "fail", "unsupported"),
        ("signal-exit", "child-exit", False, "not-observed", "none"),
        ("wall-timeout", "wall-timeout", False, "not-observed", "none"),
    )
    with tempfile.TemporaryDirectory(prefix="phase17-v1-lifecycle-",
                                     dir=evidence) as stage_name:
        stage = Path(stage_name)
        archive_run = archive_root / f"run-{time.time_ns()}"
        archive_run.mkdir()
        shutil.copy2(PHASE17_TEST_SUPERVISOR, stage / "t64-supervisor")
        shutil.copy2(PHASE17_TEST_CHECKER, stage / "t64-result-check")
        shutil.copy2(PHASE17_TEST_CHILD, stage / "t64-runner-real")
        for mode, host, report_valid, verdict, stop_kind in modes:
            case = archive_run / mode
            case.mkdir()
            work = stage / f"work-{mode}"
            work.mkdir()
            result_path = case / "outer.json"
            meta_path = case / "run.meta"
            child_pid_path = case / "child.pid"
            command = [
                str(stage / "t64-supervisor"), "--real-run-v1-test",
                "--identity", "real", "--result", str(result_path),
                "--meta", str(meta_path), "--work-dir", str(work),
                "--wall-ms", "30000", "--bound", "64", "--log-limit", "4096",
                "--fixture-id", "hello-openipl3", "--fixture",
                str(AUTHORED_HELLO), "--fixture-sha256", AUTHORED_ROM_SHA256,
                "--profile", AUTHORED_PROFILE, "--input", str(AUTHORED_INPUT),
                "--input-size", "54", "--input-sha256", INPUT_SHA256,
            ]
            env = os.environ.copy()
            env["T64_PHASE17_TEST_CHILD_MODE"] = mode
            env["T64_REAL_KEEP_WORKSET"] = "1"
            env["T64_PHASE17_TEST_CHILD_PID_FILE"] = str(child_pid_path)
            started = time.monotonic()
            process = subprocess.Popen(command, cwd=ROOT, env=env,
                                       stdout=subprocess.PIPE,
                                       stderr=subprocess.PIPE, text=True)
            try:
                stdout, stderr = process.communicate(
                    timeout=45 if mode == "wall-timeout" else 10)
            except subprocess.TimeoutExpired:
                process.kill()
                process.communicate()
                if child_pid_path.is_file():
                    try:
                        os.kill(int(child_pid_path.read_text().strip()), 9)
                    except ProcessLookupError:
                        pass
                raise RuntimeError(f"{mode}: supervisor exceeded its test timeout")
            elapsed = time.monotonic() - started
            (case / "supervisor.stdout.log").write_text(stdout, encoding="utf-8")
            (case / "supervisor.stderr.log").write_text(stderr, encoding="utf-8")
            require(process.returncode in (0, 1, 2),
                    f"{mode}: unexpected supervisor exit {process.returncode}")
            require(result_path.is_file(), f"{mode}: missing outer report")
            outer = json.loads(result_path.read_text(encoding="utf-8"))
            require(outer["host"]["status"] == host,
                    f"{mode}: wrong host status {outer['host']['status']!r}")
            require(outer["host"]["report_valid"] is report_valid,
                    f"{mode}: wrong child report validity")
            require(outer["identity"]["profile_id"] == AUTHORED_PROFILE and
                    outer["identity"]["rom_sha256"] == AUTHORED_ROM_SHA256 and
                    outer["limits"]["qualifying"] is False,
                    f"{mode}: lifecycle case escaped its noncandidate test binding")
            require(outer["guest"]["verdict"] == verdict and
                    outer["guest"]["stop_kind"] == stop_kind,
                    f"{mode}: wrong guest verdict/stop")
            if mode == "valid-nonpass":
                require(outer["guest"]["completion"] is None,
                        "valid-nonpass: unsupported child claimed completion")
            if host not in ("ok",):
                require(outer["guest"]["verdict"] != "pass",
                        f"{mode}: adverse host status produced pass")
            if report_valid:
                require(outer["progress"] is not None,
                        f"{mode}: valid child progress was discarded")
            else:
                require(outer["progress"] is None,
                        f"{mode}: adverse report retained progress")
            if mode == "guest-bound":
                require(outer["guest"]["verdict"] == "timeout",
                        "guest-bound: outer verdict was not timeout")
                require(outer["guest"]["verdict"] != "pass",
                        "guest-bound: deterministic timeout produced pass")
                require(outer["guest"]["stop_kind"] == "guest-bound",
                        "guest-bound: stop kind was not guest-bound")
                require(outer["progress"] is not None and
                        outer["progress"]["guest_ticks"] ==
                        outer["limits"]["guest_ticks"],
                        "guest-bound: guest_ticks did not equal the bound")
                require(outer["guest"]["completion"] is None,
                        "guest-bound: timeout child claimed completion")
            if mode == "nonzero-exit":
                require(outer["host"]["child_exit"] == "17",
                        "nonzero-exit: exact child exit was not preserved")
            if mode == "signal-exit":
                require(outer["host"]["child_signal"] == "15",
                        "signal-exit: child signal was not preserved")
            if mode == "wall-timeout":
                require(29.0 <= elapsed <= 45.0,
                        f"wall-timeout: fixed wall cap elapsed {elapsed:.2f}s")
                require(outer["host"]["child_signal"] == "9",
                        "wall-timeout: SIGKILL outcome was not recorded")
                require(child_pid_path.is_file(),
                        "wall-timeout: inert child did not record its PID")
                child_pid = int(child_pid_path.read_text(encoding="utf-8").strip())
                try:
                    os.kill(child_pid, 0)
                except ProcessLookupError:
                    pass
                else:
                    raise RuntimeError("wall-timeout: child remained after supervisor reap")
                child_pid_path.unlink()

            worksets = list(work.glob("t64phase17.*"))
            require(len(worksets) == 1,
                    f"{mode}: expected one retained workset, got {len(worksets)}")
            shutil.copyfile(worksets[0] / "child-report", case / "child-report")
            shutil.copyfile(worksets[0] / "capture", case / "capture")
            shutil.rmtree(worksets[0])
            require(list(work.iterdir()) == [],
                    f"{mode}: task-owned supervisor scratch remains")

            if mode == "output-mismatch":
                captured = (case / "capture").read_bytes()
                child_report = json.loads(
                    (case / "child-report").read_text(encoding="utf-8"))
                require(outer["host"]["report_valid"] is False and
                        outer["guest"]["verdict"] != "pass" and
                        outer["guest"]["log_sha256"] == digest(captured) and
                        child_report["guest"]["log_sha256"] != digest(captured),
                        "output-mismatch: rejected child digest passed or captured bytes were not independently retained")

            checker_command = [str(stage / "t64-result-check"), "real-run",
                               str(result_path), str(case / "child-report"),
                               str(case / "capture")]
            checked = subprocess.run(checker_command, cwd=ROOT, check=False,
                                     capture_output=True, text=True, timeout=10)
            (case / "checker.stdout.log").write_text(checked.stdout,
                                                       encoding="utf-8")
            (case / "checker.stderr.log").write_text(checked.stderr,
                                                       encoding="utf-8")
            require(checked.returncode == 0,
                    f"{mode}: strict v1 checker rejected report: {checked.stderr}")

    print("PASS v1 lifecycle-only: production supervisor path handled authored nonpass, report faults, capture mismatch/overflow, exit/signal, deterministic guest-bound timeout, and fixed wall timeout/reap without guest advancement")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--admission-only", action="store_true")
    parser.add_argument("--default-only", action="store_true")
    parser.add_argument("--local-v2-only", action="store_true")
    parser.add_argument("--lifecycle-only", action="store_true")
    parser.add_argument("--default-binary-dir", type=Path,
                        default=ROOT / "build/phase17/native/runner")
    parser.add_argument("--evidence-dir", type=Path,
                        default=ROOT / "build/phase17/local/evidence/phase17-plan06")
    args = parser.parse_args()
    selected_modes = sum((args.admission_only, args.default_only,
                         args.local_v2_only, args.lifecycle_only))
    require(selected_modes <= 1,
            "choose at most one of --admission-only, --default-only, --local-v2-only, or --lifecycle-only")
    evidence = args.evidence_dir.resolve()
    evidence.mkdir(parents=True, exist_ok=True)
    all_controls = selected_modes == 0
    if args.default_only:
        run_default_control(args.default_binary_dir.resolve(), evidence)
        print("PASS default-only: Phase 17 row absent; v2 refusal has zero progress; inert sibling untouched")
        return 0
    if args.local_v2_only:
        run_local_v2_control(evidence)
        print("PASS local-v2-only: candidate row is refused by the original v2 route; inert sibling untouched")
        return 0
    if args.lifecycle_only:
        run_authored_lifecycle_controls(evidence)
        run_v1_authored_lifecycle_controls(evidence)
        print("PASS lifecycle-only: authored v2 and Phase 17 v1 noncandidate launch/reap/report cases passed")
        return 0
    if all_controls:
        run_default_control(args.default_binary_dir.resolve(), evidence)
        run_local_v2_control(evidence)
        run_authored_lifecycle_controls(evidence)
        run_v1_authored_lifecycle_controls(evidence)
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
        invoke_case(stage, "wrong-fixture-id", expected_input, PROFILE,
                    fixture_id="phase16-libdragon-guest-wrong")
        invoke_case(stage, "wrong-fixture-digest", expected_input, PROFILE,
                    fixture_sha256="0" * 64)
        rom_bytes = ROM.read_bytes()
        wrong_rom = bytearray(rom_bytes)
        wrong_rom[-1] ^= 0x01
        invoke_case(stage, "wrong-fixture-content", expected_input, PROFILE,
                    fixture_bytes=bytes(wrong_rom))
        malformed_magic = bytearray(rom_bytes)
        malformed_magic[:4] = b"\x00\x00\x00\x00"
        invoke_case(stage, "malformed-rom-magic", expected_input, PROFILE,
                    fixture_bytes=bytes(malformed_magic))
        invoke_case(stage, "truncated-fixture", expected_input, PROFILE,
                    fixture_bytes=rom_bytes[:-1])
        invoke_case(stage, "oversized-fixture", expected_input, PROFILE,
                    fixture_bytes=rom_bytes + b"\x00")
        changed = bytearray(expected_input)
        changed[0] ^= 0x01
        invoke_case(stage, "wrong-input-content", bytes(changed), PROFILE)
        invalid_input = b"not-json" + b"\x00" * (INPUT_BYTES - len("not-json"))
        invoke_case(stage, "invalid-input", invalid_input, PROFILE)
        invoke_case(stage, "wrong-input-digest", expected_input, PROFILE,
                    input_sha256="0" * 64)
        invoke_case(stage, "wrong-input-size", expected_input, PROFILE,
                    input_size=INPUT_BYTES - 1)
        invoke_case(stage, "truncated-input", expected_input[:-1], PROFILE)
        invoke_case(stage, "oversized-input", expected_input + b"\n", PROFILE)
    if all_controls:
        print("PASS all candidate-free controls: default/local v2 refusals, authored v2 and Phase 17 v1 noncandidate lifecycle matrices, and wrong identity/content/size admission refusals; inert siblings untouched")
    else:
        print("PASS admission-only: wrong profile/fixture/input identity, malformed magic, content, truncation and oversize refused; inert sibling untouched")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, RuntimeError, subprocess.SubprocessError) as error:
        print(f"FAIL phase17 admission controls: {error}", file=sys.stderr)
        raise SystemExit(1)
