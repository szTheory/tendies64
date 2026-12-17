#!/usr/bin/env python3
"""Controls for the Phase 9 harness guards and the fail-closed qualifier stub.

Cases are listed with --list-cases, run with --selftest (every case, verbose)
or one at a time with --case NAME. No builds and no nested CTest run here.
"""

from __future__ import annotations

import ast
import builtins
import copy
import hashlib
import importlib.util
import json
import os
import re
import shutil
import subprocess
import sys
import stat
import tempfile
import unittest
import warnings
import zipfile
from unittest import mock
from io import BytesIO
from pathlib import Path


_SCRIPT_ROOT = Path(__file__).resolve().parents[2]
_WORKING_ROOT = Path.cwd().resolve()
if (_SCRIPT_ROOT / "scripts/gate.sh").is_file():
    ROOT = _SCRIPT_ROOT
elif (_WORKING_ROOT / "scripts/gate.sh").is_file():
    ROOT = _WORKING_ROOT
else:
    ROOT = _SCRIPT_ROOT

# Every case of this file, in the order --list-cases prints them. The
# dispatcher below only runs names listed in this tuple.
CASE_NAMES: tuple[str, ...] = (
    "gate-junit-hook-private-phase09",
    "stub-modes-refuse",
    "hosted-rows-pinned-independently",
    "row-observation-refuses-each-field",
    "projection-closed-key-set-and-context",
    "upload-layouts-exactly-three",
    "rdp-native-junit-roots",
    "phase09-sibling-scan-context",
    "platform-pair-compare-invariants",
    "native-command-plan-and-private-root",
    "phase09-gcc13-closure-units",
    "native-record-rejects-failed-truncated-or-stale",
    "hosted-context-and-api-zip-bound",
    "hosted-record-rejects-entry-smoke-or-missing-platform",
    "rehearsal-flag-and-pending-sources",
    "final-evidence-cli-dispatch",
    "real-pair-accepted-and-context-bound",
    "real-pair-invariant-mutations",
    "real-pair-public-scan-mutations",
    "zero-case-inventory-refused",
    "inventory-shape-refused",
    "public-members-exact-allowlist",
    "public-member-private-suffix-refused",
    "public-member-state-magic-refused",
    "public-member-symlink-or-nested-refused",
    "source-paths-exist-and-cover-guards",
    "no-undefined-global-names",
    "case-checker-selftest-and-mismatch",
    "f2-identity-pins",
    "claims-final-blocks",
)

# Named subsets run by the dedicated CTest names (no new logic, only grouping).
SUITES: dict[str, tuple[str, ...]] = {
    "stub": ("stub-modes-refuse", "zero-case-inventory-refused",
             "inventory-shape-refused"),
    "hosted-rows": ("hosted-rows-pinned-independently",
                    "row-observation-refuses-each-field",
                    "projection-closed-key-set-and-context"),
    "upload-contract": ("upload-layouts-exactly-three", "rdp-native-junit-roots",
                        "phase09-sibling-scan-context"),
    "collector": ("platform-pair-compare-invariants", "native-command-plan-and-private-root",
                  "phase09-gcc13-closure-units",
                  "native-record-rejects-failed-truncated-or-stale",
                  "hosted-context-and-api-zip-bound",
                  "hosted-record-rejects-entry-smoke-or-missing-platform",
                  "rehearsal-flag-and-pending-sources", "final-evidence-cli-dispatch"),
    "collect-real": ("real-pair-accepted-and-context-bound", "real-pair-invariant-mutations",
                     "real-pair-public-scan-mutations"),
    "allowlist": ("public-members-exact-allowlist",
                  "public-member-private-suffix-refused",
                  "public-member-state-magic-refused",
                  "public-member-symlink-or-nested-refused"),
    "f2": ("f2-identity-pins", "claims-final-blocks"),
}

QUALIFIER = ROOT / "scripts/qualify-phase09.py"
INVENTORY = ROOT / "docs/spec/phase09-cases.json"
_SPEC = importlib.util.spec_from_file_location("t64_qualify_phase09", QUALIFIER)
assert _SPEC is not None and _SPEC.loader is not None
qualify = importlib.util.module_from_spec(_SPEC)
_SPEC.loader.exec_module(qualify)


def _undefined_global_names(path: Path) -> dict[str, int]:
    """Names loaded somewhere in a script that no statement ever binds."""
    tree = ast.parse(path.read_text(encoding="utf-8"))
    bound = set(dir(builtins)) | {"__file__", "__name__"}
    for node in ast.walk(tree):
        if isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef, ast.ClassDef)):
            bound.add(node.name)
            if not isinstance(node, ast.ClassDef):
                args = node.args
                for arg in (*args.posonlyargs, *args.args, *args.kwonlyargs):
                    bound.add(arg.arg)
                if args.vararg:
                    bound.add(args.vararg.arg)
                if args.kwarg:
                    bound.add(args.kwarg.arg)
        elif isinstance(node, ast.Lambda):
            args = node.args
            for arg in (*args.posonlyargs, *args.args, *args.kwonlyargs):
                bound.add(arg.arg)
            if args.vararg:
                bound.add(args.vararg.arg)
            if args.kwarg:
                bound.add(args.kwarg.arg)
        elif isinstance(node, ast.Import):
            bound.update((alias.asname or alias.name).split(".")[0] for alias in node.names)
        elif isinstance(node, ast.ImportFrom):
            bound.update(alias.asname or alias.name for alias in node.names)
        elif isinstance(node, ast.ExceptHandler) and node.name:
            bound.add(node.name)
        elif isinstance(node, ast.Name) and isinstance(node.ctx, (ast.Store, ast.Del)):
            bound.add(node.id)
    missing: dict[str, int] = {}
    for node in ast.walk(tree):
        if isinstance(node, ast.Name) and isinstance(node.ctx, ast.Load) \
                and node.id not in bound:
            missing.setdefault(node.id, node.lineno)
    return missing

# A placeholder root: no real checkout path appears in this file.
PLACEHOLDER_ROOT = "/r"

# ---- synthetic evidence helpers --------------------------------------------
# Shared by the hosted-rows suite and the later suites. Every value below is
# built here from labels; nothing is copied from a real record.

ORACLE = ROOT / "fixtures/pad/poll_oracle.py"
ROW_KEYS = ("row_id", "ctest", "fixture_id", "fixture_sha256", "profile_id",
            "profile_hash", "input_sha256", "expected_outcome", "expected_detail",
            "log_bytes", "log_sha256")
ROW_SCENARIOS = {"accepted-baseline": "baseline", "shifted-script": "shifted",
                 "neutral-script": "neutral", "wrong-rom": "wrong-rom"}
HEX64 = re.compile(r"^[0-9a-f]{64}$")
SYNTHETIC_STARTS = (500000, 521200, 542400, 563600)
SYNTHETIC_COMPLETION = 600000
SYNTHETIC_SHA = "1" * 40


def _digest(label: str) -> str:
    return hashlib.sha256(label.encode("utf-8")).hexdigest()


def _v2_record(row: dict, *, guest_tick: int = SYNTHETIC_COMPLETION,
               label: str = "synthetic", state_label: str = "shared-state") -> dict:
    """A result record in the exact v2 field shape that matches one authored row."""
    if row["expected_outcome"] == "harness-error":
        return {
            "build_id": None,
            "counts": {"log_bytes": "0", "log_bytes_total": "0"},
            "detail": row["expected_detail"],
            "evidence_kind": "guest-execution",
            "evidence_tier": "smoke",
            "fixture_id": None,
            "fixture_sha256": None,
            "guest_stop": {"bound_tick": "1000000", "kind": "refused"},
            "guest_tick": "0",
            "input_digest": None,
            "instruction_count": "0",
            "ipl3_payload_sha256": None,
            "ipl3_sha256": None,
            "log_sha256": None,
            "milestones": [],
            "outcome": row["expected_outcome"],
            "profile_digest": None,
            "profile_id": None,
            "schema": "t64.result",
            "schema_version": 2,
            "source_revision": None,
            "state_digest": None,
        }
    return {
        "build_id": "t64-build-v1-" + _digest(label + " core build"),
        "counts": {"log_bytes": str(row["log_bytes"]),
                   "log_bytes_total": str(row["log_bytes"])},
        "detail": row["expected_detail"],
        "evidence_kind": "guest-execution",
        "evidence_tier": "smoke",
        "fixture_id": row["fixture_id"],
        "fixture_sha256": row["fixture_sha256"],
        "guest_stop": {"bound_tick": "1000000", "kind": "authored-completion"},
        "guest_tick": str(guest_tick),
        "input_digest": row["input_sha256"],
        "instruction_count": "590000",
        "ipl3_payload_sha256": _digest("synthetic payload"),
        "ipl3_sha256": _digest("synthetic ipl3"),
        "log_sha256": row["log_sha256"],
        "milestones": [
            {"guest_tick": "0", "kind": "ipl3-entry", "pc": "ffffffffa4000040"},
            {"guest_tick": str(guest_tick), "kind": "hello-completion",
             "pc": "ffffffff800005a8"},
        ],
        "outcome": row["expected_outcome"],
        "profile_digest": row["profile_hash"],
        "profile_id": row["profile_id"],
        "schema": "t64.result",
        "schema_version": 2,
        "source_revision": SYNTHETIC_SHA,
        "state_digest": _digest(state_label + " state " + row["row_id"]),
    }


def _synthetic_summary(platform: str = "linux", label: str = "synthetic",
                       source_revision: str = SYNTHETIC_SHA) -> dict:
    """The accepted observations of one platform, as the suite reader returns them."""
    observations = []
    for row in qualify.HOSTED_ROWS:
        tick = 0 if row["expected_outcome"] == "harness-error" else SYNTHETIC_COMPLETION
        record = _v2_record(row, guest_tick=tick, label=label)
        observations.append(qualify.row_observation(record, row["input_sha256"], row))
    return {
        "platform": platform,
        "source_revision": source_revision,
        "observations": observations,
        "timing": {"poll_starts": list(SYNTHETIC_STARTS),
                   "completion_tick": SYNTHETIC_COMPLETION},
        "producer": {
            "source_revision": source_revision,
            "core_build_id": "t64-build-v1-" + _digest(label + " core build"),
            "runner_build_id": "t64-runner-v1-" + _digest(label + " runner build"),
            "real_runner_sha256": _digest(label + " runner"),
            "supervisor_sha256": _digest(label + " supervisor"),
            "checker_sha256": _digest(label + " checker"),
            "test_binary_sha256": _digest(label + " test binary"),
            "core_library_sha256": _digest(label + " core library"),
        },
        "execution": {
            "suite": "hosted",
            "ctests": ["runner.pad-poll", "controls.real.pad-wrong-value"],
            "command_sha256": _digest(label + " command"),
            "last_test_sha256": _digest(label + " last test"),
            "junit_sha256": _digest(label + " junit"),
            "return_code": 0, "status": "pass", "timed_out": False,
        },
        "inventory": qualify.inventory_snapshot(INVENTORY.read_bytes(), "hosted"),
    }


def _synthetic_projection(job: str = "gate-linux", platform: str | None = None,
                          label: str = "synthetic", run: str = "4242",
                          attempt: str = "1") -> dict:
    if platform is None:
        platform = "macos" if job == "gate-macos" else "linux"
    workflow_sha = None if job == "local" else SYNTHETIC_SHA
    return qualify._projection(
        _synthetic_summary(platform, label), job=job, workflow_sha=workflow_sha,
        run_id=None if job == "local" else run,
        attempt=None if job == "local" else attempt)


def _context(job: str = "gate-linux", run: str = "4242", attempt: str = "1") -> dict:
    local = job == "local"
    return {"job": job, "sha": None if local else SYNTHETIC_SHA,
            "run": None if local else run, "attempt": None if local else attempt}


def _write_public(directory: Path, projection: dict) -> Path:
    directory.mkdir(parents=True, exist_ok=True)
    payload = json.dumps(projection, sort_keys=True, separators=(",", ":")).encode() + b"\n"
    target = directory / "manifest.json"
    target.write_bytes(payload)
    target.chmod(0o644)
    return directory


def _oracle(scenario: str, flag: str) -> bytes:
    done = subprocess.run([sys.executable, "-B", str(ORACLE), "--scenario", scenario, flag],
                          capture_output=True, check=True)
    return done.stdout


_RDP_MODULE = None


def _rdp():
    """The shared RDP/VI qualifier module, loaded by path once."""
    global _RDP_MODULE
    if _RDP_MODULE is None:
        spec = importlib.util.spec_from_file_location("t64_qualify_rdp_vi_for_phase09",
                                                      ROOT / "scripts/qualify-rdp-vi.py")
        assert spec is not None and spec.loader is not None
        module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
        _RDP_MODULE = module
    return _RDP_MODULE


def _runner_table_row(fixture_id: str) -> tuple[str, str, str]:
    """(sha256, profile id, profile hash) of one runner/t64_real_fixture.c row."""
    text = (ROOT / "runner/t64_real_fixture.c").read_text(encoding="utf-8")
    found = re.search(r'\{"' + re.escape(fixture_id) +
                      r'",\s*"([0-9a-f]{64})",\s*\d+u,\s*"([^"]+)",\s*"([0-9a-f]{64})"', text)
    assert found is not None, fixture_id
    return found.group(1), found.group(2), found.group(3)



# ---- hard limits of the shared native stage (plan 09-10, L4 CR-01 and IN-01) ----
#
# The literals are the reviewed pins. A change of any limit in
# scripts/qualify-rdp-vi.py or scripts/qualify-phase09.py fails the pinned check
# until the pin is edited here, with its derivation recorded in 09-REVIEW-FIX.md.
# The relations hold whatever the values are: each limit is a kill deadline, so
# a limit under the real cost of a stage fails every native qualification
# closed (the 600 s wrapper of Phase 7 did, once the ASan state-import test
# needed more than 600 s alone).
NATIVE_LIMIT_PINS: dict[str, float] = {
    "gate": 600.0,
    "asan_configure": 120.0,
    "asan_build": 600.0,
    "asan_full_ctest": 4200.0,
    "gcc13": 300.0,
    "outer": 5940,
    "record_max": 4200,
    "full_matrix": 300,
}
# The cheap preflight (selftest) and the source-snapshot checks run inside the
# outer limit next to the five stage commands.
NATIVE_OUTER_OVERHEAD_SECONDS = 120
# The wrapper leaves room for the largest per-test TIMEOUT to fire first, so a
# hung test is reported by its own deadline and not by the wrapper's kill.
NATIVE_WRAPPER_MARGIN_SECONDS = 600
# The largest TIMEOUT registered in the CMake text (the phase-27 libretro perf
# and lane cases run for up to an hour); the parse must find it so it cannot
# silently find none.
EXPECTED_LARGEST_REGISTERED_TIMEOUT = 3600


def _tracked_cmake_lists() -> list[Path]:
    """The CMakeLists.txt files git tracks: an untracked copy of the repository (an agent
    worktree, an extracted archive) under the working directory cannot move the result
    (plan 09-10, re-check R3 RC-05)."""
    listed = subprocess.run(["git", "ls-files", "-z", "--", "*CMakeLists.txt"], cwd=ROOT,
                            capture_output=True, check=True, timeout=30).stdout
    names = sorted(name for name in listed.decode("utf-8").split("\0") if name)
    assert len(names) >= 8, "git lists too few CMakeLists.txt files"
    return [ROOT / name for name in names]


def _registered_ctest_timeouts() -> list[int]:
    """Every `TIMEOUT <seconds>` registered by a tracked CMakeLists.txt of the repository."""
    found: list[int] = []
    for path in _tracked_cmake_lists():
        relative = path.relative_to(ROOT).parts
        # CMake comments are not registrations
        text = "\n".join(line.split("#", 1)[0]
                         for line in path.read_text(encoding="utf-8").splitlines())
        literal = re.findall(r"\bTIMEOUT\s+([0-9]+)\b", text)
        # A TIMEOUT given by a variable would escape the parse: every mention must be a literal.
        assert len(re.findall(r"\bTIMEOUT\b", text)) == len(literal), (
            f"{'/'.join(relative)}: a TIMEOUT is not a literal number")
        found.extend(int(value) for value in literal)
    return found


def _native_limits(plan: list[dict]) -> dict[str, float]:
    rdp = _rdp()
    steps = {item["label"]: item for item in plan}
    return {
        "gate": rdp.NATIVE_GATE_TIMEOUT_SECONDS,
        "asan_configure": rdp.NATIVE_ASAN_CONFIGURE_TIMEOUT_SECONDS,
        "asan_build": rdp.NATIVE_ASAN_BUILD_TIMEOUT_SECONDS,
        "asan_full_ctest": rdp.NATIVE_ASAN_FULL_CTEST_TIMEOUT_SECONDS,
        "gcc13": rdp.NATIVE_GCC13_TIMEOUT_SECONDS,
        "outer": steps["shared-native-gates"]["timeout_seconds"],
        "record_max": qualify.NATIVE_SHARED_RECORD_MAX_TIMEOUT_SECONDS,
        "full_matrix": steps[qualify.FULL_MATRIX_LABEL]["timeout_seconds"],
    }


def native_limit_problems(limits: dict[str, float], registered: list[int]) -> list[str]:
    """The reasons a set of native stage limits is unsound; empty when sound."""
    problems: list[str] = []
    for name, pinned in NATIVE_LIMIT_PINS.items():
        if limits.get(name) != pinned:
            problems.append(f"{name} limit {limits.get(name)} differs from its reviewed pin {pinned}")
    stages = ("gate", "asan_configure", "asan_build", "asan_full_ctest", "gcc13")
    total = sum(limits[name] for name in stages)
    if limits["outer"] < total + NATIVE_OUTER_OVERHEAD_SECONDS:
        problems.append(f"outer limit {limits['outer']} is below the five stage limits "
                        f"{total} plus {NATIVE_OUTER_OVERHEAD_SECONDS}")
    if limits["record_max"] < max(limits[name] for name in stages):
        problems.append(f"record bound {limits['record_max']} is below the largest stage limit")
    if limits["asan_full_ctest"] < max(registered) + NATIVE_WRAPPER_MARGIN_SECONDS:
        problems.append(f"asan full CTest limit {limits['asan_full_ctest']} does not exceed "
                        f"the largest registered TIMEOUT {max(registered)} by "
                        f"{NATIVE_WRAPPER_MARGIN_SECONDS}")
    return problems


def runner_build_input_gaps(cmake_text: str) -> list[str]:
    """Runner files that t64-runner-real compiles or includes but the build id omits.

    T64_RUNNER_BUILD_INPUTS feeds the runner build identity string
    (t64-runner-v1-...); a source or header missing from it can change without
    changing the identity (plan 09-10, L4 IN-03).
    """
    listed_block = re.search(r"set\(T64_RUNNER_BUILD_INPUTS\n(.*?)\)\n", cmake_text, re.DOTALL)
    assert listed_block is not None, "T64_RUNNER_BUILD_INPUTS is missing"
    # Plan 17-27: the Phase 17 runner files are appended to the build id when
    # T64_ENABLE_PHASE17_LOCAL is on. The guard models the union of both
    # configurations, so it must read the conditional list(APPEND) too; an
    # unconditional omission from either block is still a gap.
    listed_text = listed_block.group(1) + "".join(
        match.group(1)
        for match in re.finditer(
            r"list\(APPEND T64_RUNNER_BUILD_INPUTS\n(.*?)\)\n", cmake_text, re.DOTALL
        )
    )
    listed = set(re.findall(r"\$\{CMAKE_CURRENT_SOURCE_DIR\}/([A-Za-z0-9_.]+)",
                            listed_text))
    target = re.search(r"add_executable\(t64-runner-real\s+([^)]*)\)", cmake_text)
    assert target is not None, "t64-runner-real is missing"
    pending = target.group(1).split()
    # a static library of the runner directory that t64-runner-real links
    links = re.search(r"target_link_libraries\(t64-runner-real PRIVATE\s+([^)]*)\)", cmake_text)
    assert links is not None
    for library in links.group(1).split():
        found = re.search(r"add_library\(" + re.escape(library) + r" STATIC ([A-Za-z0-9_.]+)\)",
                          cmake_text)
        if found is not None:
            pending.append(found.group(1))
    seen: set[str] = set()
    while pending:
        name = pending.pop()
        if name in seen or not (ROOT / "runner" / name).is_file():
            continue
        seen.add(name)
        pending.extend(re.findall(r'^#include "([A-Za-z0-9_.]+)"',
                                  (ROOT / "runner" / name).read_text(encoding="utf-8"),
                                  flags=re.MULTILINE))
    return sorted(seen - listed)


def retained_scope_gaps(source_text: str, header_text: str) -> list[str]:
    """Where a retaining runner test would still lose its evidence at process exit.

    The hosted collector reads the retained run directories of a runner test after
    that process has exited, by the path its marker line names. The per-process
    scope of runner/tests/t64_test_tree.h removes its tree at exit unless the test
    called t64_test_scope_keep() after retaining (plan 09-10 Task 6: without the
    call the hosted "Emit authored Phase 9 evidence" step refused on both jobs,
    run 44776046324). Reports the source when the call does not stand between
    retain_run_evidence() and the marker line, and the header when its cleanup does
    not honor the flag.
    """
    gaps: list[str] = []
    marker = source_text.find("private phase09 runner evidence retained at")
    retain = source_text.find("retain_run_evidence(out->dir")
    keep = source_text.find("t64_test_scope_keep();", max(retain, 0))
    if marker < 0 or retain < 0 or not retain < keep < marker:
        gaps.append("source: t64_test_scope_keep() does not stand between the retain call "
                    "and the marker line")
    cleanup = re.search(r"static inline void t64_test_scope_cleanup\(void\) \{(.*?)\n\}\n",
                        header_text, re.DOTALL)
    if cleanup is None or "t64_scope_keep" not in cleanup.group(1) or \
            "static inline void t64_test_scope_keep(void)" not in header_text:
        gaps.append("header: the scope cleanup does not honor t64_scope_keep")
    return gaps


def _write_synthetic_step(directory: Path, item: dict, stdout: bytes, *,
                          environment: dict | None = None) -> None:
    """An original command record shaped like the one _run_saved_stage saves."""
    directory.mkdir(parents=True, exist_ok=True)
    (directory / "stdout.log").write_bytes(stdout)
    (directory / "stderr.log").write_bytes(b"")
    expected = {"PYTHONDONTWRITEBYTECODE": "1", **item["environment"]}
    (directory / "command.json").write_text(json.dumps({
        "argv": item["command"], "cwd": str(ROOT),
        "env": expected if environment is None else environment,
        "timeout_seconds": item["timeout_seconds"]}))
    (directory / "process.json").write_text(json.dumps({
        "return_code": 0, "timed_out": False, "timeout_seconds": item["timeout_seconds"],
        "stdout_bytes": len(stdout), "stderr_bytes": 0,
        "stdout_sha256": hashlib.sha256(stdout).hexdigest(),
        "stderr_sha256": hashlib.sha256(b"").hexdigest()}))


def _synthetic_junit(path: Path, checks: int, *, extra: str = "", count: int = 1,
                     status: str = "run", failures: int = 0, totals: int = 1) -> None:
    """A CTest JUnit of the importer test with the check total in its output."""
    total_line = f"unit.core.state.import: checks={checks} failures={failures}\n"
    case = ("<testcase name=\"unit.core.state.import\" classname=\"unit.core.state.import\" "
            f"time=\"1\" status=\"{status}\">" + extra +
            "<system-out>fuzz-campaign: iterations 12\n" + total_line * totals +
            "</system-out></testcase>")
    path.write_text("<?xml version=\"1.0\"?><testsuite name=\"(empty)\" tests=\"1\">"
                    + case * count + "</testsuite>")


# ---- F2 identity pins (plan 09-11, D-06, D-43, T-09-83) -----------------------
#
# The literals below are the F2 freeze of Phase 9: the four profile ids and their
# lengths (typed by hand from the D-43 stem and suffixes), the four profile hashes,
# every authored Phase 9 fixture row, the transcript and input pins, the replay golden
# and oracle digests, the case inventory digest and the claim shape. Each class is
# compared with an independent carrier by f2_identity_problems: the runner row table,
# fixtures/manifest.json, the oracle scripts run here, the golden and input file
# bytes, the inventory file bytes and the test inventory script. A changed literal in
# any class is refused by its own comparator; changing one is a declared
# qualification reset (a new native and hosted cycle), never a silent edit.
F2_PIN_KEYS = ("profile_ids", "id_lengths", "profile_sha256", "fixtures", "transcripts",
               "inputs", "replay_golden", "oracle_sha256", "inventory_sha256",
               "claim_block_count", "claim_pairs", "claim_tiers", "claim_counted")
F2_PINS: dict = {
    "profile_ids": (
        "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1",
        "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-e4k",
        "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-e16k",
        "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-s32k",
    ),
    "id_lengths": (38, 42, 43, 43),
    "profile_sha256": {
        "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1":
            "661b161dfee9a10857efe3f98d840c09f05cbf0492dfde59e8ec44190dabb6d5",
        "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-e4k":
            "e8dcb8dc80f2d1efabe83ac0fd8b98c8211622750b70ff142e667b0023f63ce1",
        "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-e16k":
            "22837f619e9537c3c678fbb484747177cbaee93b0bdbfa80d72ac028fda74f3f",
        "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-s32k":
            "52c47d606e2a0b4dce7a743327082c505ea6f062648cf37349f6e50ca398e87a",
    },
    "fixtures": {
        "phase09-admit-e16k": {
            "sha256": "f0fbe7d56aa06bbd0bc9eff1961b3985bbcf104264bf7203040ea9194b510588",
            "size": 4264, "profile_id": "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-e16k"},
        "phase09-admit-e4k": {
            "sha256": "5015baa4127a56dca9322a453bd2880ead9c3beb08f3f3dd83aada26f8272d18",
            "size": 4264, "profile_id": "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-e4k"},
        "phase09-admit-long-si-v1": {
            "sha256": "6e803800afe03de0604ceb541deabee9a1db1a3a7d6ea397d90d8537c3f77e33",
            "size": 4280, "profile_id": "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1"},
        "phase09-admit-s32k": {
            "sha256": "73344e3f57c93b715147a0430714c86d46f6f7929c14556f8c0511d7791d2df8",
            "size": 4264, "profile_id": "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-s32k"},
        "phase09-admit-si-v1": {
            "sha256": "b3a97e238137feece98b4b39e2f76973a531500c35b39470bfcd6cd23ae67460",
            "size": 4264, "profile_id": "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1"},
        "phase09-admit-wrong-si-v1": {
            "sha256": "1220f8a1230ac83b28601028e8b1ecca84bbc89e8d78c3284a8af8fe51f6f29a",
            "size": 4264, "profile_id": "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1"},
        "phase09-eeprom-rw-e16k-v1": {
            "sha256": "af3267db49012adeb032d7dd5ca95b4dd8397abb4b8559696a852ab7f2236812",
            "size": 5584, "profile_id": "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-e16k"},
        "phase09-eeprom-rw-e4k-v1": {
            "sha256": "0f3cf3c72a0312d90c915f5d148817f9d5f201b96f1575abbc96a81e389be0e9",
            "size": 5584, "profile_id": "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-e4k"},
        "phase09-eeprom-rw-wrong-e4k-v1": {
            "sha256": "4cab313efe535b2c690d9b2e786d7ac3a3e6b8b39cb490e46b27e417dc339cec",
            "size": 5584, "profile_id": "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-e4k"},
        "phase09-pad-poll-si-v1": {
            "sha256": "29a005be19b2f86e866d00cfb3ab2f8aac39e376d85a5e5d24e78c113a80dab6",
            "size": 4688, "profile_id": "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1"},
        "phase09-pad-poll-wrong-si-v1": {
            "sha256": "84bacc101384d52b109a4c41e4b4fac340143a89ad79a4fc4460c5890923a8f6",
            "size": 4688, "profile_id": "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1"},
        "phase09-replay-mix-si-v1": {
            "sha256": "79c59149052719baa7080c22d44a21c8d924add1f45b16ced31bb9810bf37df0",
            "size": 4616, "profile_id": "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1"},
        "phase09-save-roundtrip-s32k": {
            "sha256": "ec744b26449cafbc73fb5c0e8ebaceb58573cfd224bb8e30adae361927f977eb",
            "size": 5000, "profile_id": "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-s32k"},
        "phase09-sram-rw-s32k-v1": {
            "sha256": "9616bd3bfa3d27deed4dcefe206df0b2dc3269424a14bc831210ce0cb8ac07db",
            "size": 4808, "profile_id": "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-s32k"},
        "phase09-sram-rw-wrong-s32k-v1": {
            "sha256": "783f46337a32a61a5e1b3683bac30474674dfdf11fd2aebcad166dd2b753ce67",
            "size": 4808, "profile_id": "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-s32k"},
    },
    "transcripts": {
        "admit-0": {
            "bytes": 20, "sha256": "5fc4d0d36f6eb18aeaa37457e14d3020e14614b97b9e94c6c219f6036624fbc9",
            "oracle": ("literal", "t64 phase09 admit 0\n"),
            "rows": ("phase09-admit-long-si-v1", "phase09-admit-si-v1", "phase09-admit-wrong-si-v1")},
        "admit-1": {
            "bytes": 20, "sha256": "bd084623780adfd35591144d77f299f3107a3399fe536230c6c891ed7de4f015",
            "oracle": ("literal", "t64 phase09 admit 1\n"),
            "rows": ("phase09-admit-e4k",)},
        "admit-2": {
            "bytes": 20, "sha256": "c8ba071062fca5ba87baf198de9cf41bf387fa286754844410b644907eaa2bba",
            "oracle": ("literal", "t64 phase09 admit 2\n"),
            "rows": ("phase09-admit-e16k",)},
        "admit-3": {
            "bytes": 20, "sha256": "6a0845a8f00f0078e2dc05dddb9daf4ff66430dd2c74010054759107ab25130f",
            "oracle": ("literal", "t64 phase09 admit 3\n"),
            "rows": ("phase09-admit-s32k",)},
        "pad-baseline": {
            "bytes": 68, "sha256": "715aa3854b455dc9fd8e038e1aa27e5d200ea311acbfd032930cdc760498d3f6",
            "oracle": ("fixtures/pad/poll_oracle.py", "baseline"),
            "rows": ("phase09-pad-poll-si-v1", "phase09-pad-poll-wrong-si-v1")},
        "pad-shifted": {
            "bytes": 68, "sha256": "4c78899114ba1e1d4111c02a84a059e3943d6c3d00208c533bbc3e7faeb07910",
            "oracle": ("fixtures/pad/poll_oracle.py", "shifted"),
            "rows": ()},
        "pad-neutral": {
            "bytes": 68, "sha256": "caf55c819271e372f4e4185520a49ed74c36d79c870bfa30d1dbc064c9f9f137",
            "oracle": ("fixtures/pad/poll_oracle.py", "neutral"),
            "rows": ()},
        "pad-wrong-rom": {
            "bytes": 68, "sha256": "07de0176dbe67a8c313b1871e019b588d00793e8a4002fae4ce3f6cecf333315",
            "oracle": ("fixtures/pad/poll_oracle.py", "wrong-rom"),
            "rows": ()},
        "save-eeprom-4k": {
            "bytes": 191, "sha256": "03891120e98176bc11f8d9f6cde6278ff33ef0ebe9018d2f24ce083b3d2c6502",
            "oracle": ("fixtures/save/save_oracle.py", "eeprom-4k"),
            "rows": ("phase09-eeprom-rw-e4k-v1", "phase09-eeprom-rw-wrong-e4k-v1")},
        "save-eeprom-16k": {
            "bytes": 192, "sha256": "d9a5bf956cce18ea6bc3fd563ae060d7dda3f8554a881b62214ccf89a7f4ca95",
            "oracle": ("fixtures/save/save_oracle.py", "eeprom-16k"),
            "rows": ("phase09-eeprom-rw-e16k-v1",)},
        "save-eeprom-wrong-4k": {
            "bytes": 191, "sha256": "87609f3fa10ce472755b3b501cfb80a457c16be2c20e536b190b8e2002598a7c",
            "oracle": ("fixtures/save/save_oracle.py", "eeprom-wrong-4k"),
            "rows": ()},
        "save-sram-32k": {
            "bytes": 101, "sha256": "52b0f1caee3ec470f4217236ce6f3da94e6ff1c15fd93143a68f7364b732a026",
            "oracle": ("fixtures/save/save_oracle.py", "sram-32k"),
            "rows": ("phase09-sram-rw-s32k-v1", "phase09-sram-rw-wrong-s32k-v1")},
        "save-sram-wrong-32k": {
            "bytes": 101, "sha256": "29174dfa593b7e9b6cc9e979ff7312e1fc39b5fc41ef9b280e8833dfe049f06c",
            "oracle": ("fixtures/save/save_oracle.py", "sram-wrong-32k"),
            "rows": ()},
        "roundtrip-baseline": {
            "bytes": 144, "sha256": "649b62940ace25d9e4c31e12381f38df779a5bbef90dcf0baf1be1458e6b75c4",
            "oracle": ("fixtures/save/roundtrip_oracle.py", "baseline"),
            "rows": ("phase09-save-roundtrip-s32k",)},
        "roundtrip-swap16-as-raw": {
            "bytes": 144, "sha256": "3717361f6b106331021025e25a738598b01a52bffb68bd33507b0ec948369128",
            "oracle": ("fixtures/save/roundtrip_oracle.py", "swap16-as-raw"),
            "rows": ()},
        "replay-mix": {
            "bytes": 72, "sha256": "b16f6575b5f94bee4018f7ef12ad0ca0e1c8134a033479b78e7d8527d20eabe2",
            "oracle": ("fixtures/replay/mix_oracle.py", None),
            "rows": ("phase09-replay-mix-si-v1",)},
    },
    "inputs": {
        "pad-baseline": {"sha256": "e70838a961dfa08c13d9baf4cbf48fb8e3d14029c348a6e0181771b93ca8d1ba", "row": "accepted-baseline"},
        "pad-shifted": {"sha256": "4c830af94b3e98080f2e1b5da75581599a2523fe2df60d45b06beabc0f35c979", "row": "shifted-script"},
        "pad-neutral": {"sha256": "6d5593bc2d95465b44ec7ce7785e5ff7d7d53605de9b039a021bc697d226186d", "row": "neutral-script"},
        "pad-wrong-rom": {"sha256": "330be83d0a0bf653375cdb71a5332ac82a6bc2f077e3c63a38b634d91b0a56f2", "row": "wrong-rom"},
        "replay-mix": {"sha256": "e61dcd21ca31d936142622e6ece22f6689f2eed816f2fb4bd50d5efca6a4acbf", "path": "fixtures/replay/mix.input.json"},
    },
    "replay_golden": {"path": "runner/tests/replay_mix_golden.h",
                      "sha256": "3004debb649da008a662f84f5657a42962c6a020e19ab12098d0529e3443d490"},
    "oracle_sha256": {
        "fixtures/pad/poll_oracle.py":
            "a5e7c143d9a093572037f8acbb29d7c66f844baee6ee94a39c72c442c4c8cfe2",
        "fixtures/save/save_oracle.py":
            "a004436952b41eed65d565eb52085548103a353aedc0159b421f70b11cd34600",
        "fixtures/save/roundtrip_oracle.py":
            "e12ce2f5c8171c0aa3aa4dda6193499a30e4d29bdfb1f7827d8fb7d8a76fcc51",
        "fixtures/replay/mix_oracle.py":
            "70188af9c254722517ec5537e5071641c82220f9ed452ca5a32332f9fb77ce97",
        "fixtures/state/decode_container.py":
            "e02a755112851f0ef137573d50562c0e17a0dd538c1335b7bb5bc8b1376011c8",
    },
    "inventory_sha256": "3f490463f872e1c72d7ac61cbe260be4fbd3cb7f39f3f1d68c1e4d2d5eb49bdf",
    "claim_block_count": 10,
    # (profile id, fixture set) of the ten claim blocks of docs/claims/phase09.md, in order.
    "claim_pairs": (
        ("ntsc-cart-4m-openipl3-rdram-b-t1-si-v1", "phase09-pad-poll"),
        ("ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-e4k", "phase09-eeprom-rw"),
        ("ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-e16k", "phase09-eeprom-rw"),
        ("ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-s32k", "phase09-sram-rw"),
        ("ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-s32k", "phase09-save-roundtrip"),
        ("ntsc-cart-4m-openipl3-rdram-b-t1-si-v1", "phase09-save-refusals"),
        ("ntsc-cart-4m-openipl3-rdram-b-t1-si-v1", "phase09-scheduler-order"),
        ("ntsc-cart-4m-openipl3-rdram-b-t1-si-v1", "phase09-state-roundtrip"),
        ("ntsc-cart-4m-openipl3-rdram-b-t1-si-v1", "phase09-replay-mix-goldens"),
        ("ntsc-cart-4m-openipl3-rdram-b-t1-si-v1", "phase09-replay-format"),
    ),
    "claim_tiers": ("unit-tested", "regression-pinned"),
    # The counted unit of each block (plan 09-11, T-09-85): blocks 1 to 5 count the accepted
    # authored ROM row that reported pass in the real runner, blocks 6 to 10 count registered
    # CTest names that some suite of docs/spec/phase09-cases.json lists. Other tests a block
    # mentions (for example repo.sched-k5-anchors, a registered name no suite lists) are
    # supporting tests in its prose and are not counted.
    "claim_counted": {
        1: ["phase09-pad-poll-si-v1"],
        2: ["phase09-eeprom-rw-e4k-v1"],
        3: ["phase09-eeprom-rw-e16k-v1"],
        4: ["phase09-sram-rw-s32k-v1"],
        5: ["phase09-save-roundtrip-s32k"],
        6: ["unit.core.save.device", "unit.core.save.import-export"],
        7: ["unit.core.sched.matrix", "unit.core.sched.ledger",
            "unit.core.sched.characterize-fifo", "unit.core.profile.quantum-identity"],
        8: ["unit.core.digest.sink-legacy-identity", "unit.core.digest.v25-reference",
            "unit.core.digest.v25-strip-differential", "unit.core.state.export",
            "unit.core.state.import", "runner.state-export", "harness.state-field-use-audit"],
        9: ["runner.replay-mix"],
        10: ["unit.replay.suite"],
    },
}

_F2_RUNNER_ROW = re.compile(
    r'\{"(?P<id>phase09-[a-z0-9-]+)",\s*"(?P<sha256>[0-9a-f]{64})",\s*(?P<size>\d+)u,\s*'
    r'"(?P<profile_id>[a-z0-9-]+)",\s*"(?P<profile_sha256>[0-9a-f]{64})",\s*'
    r'UINT32_C\(0x[0-9a-f]+\),\s*(?:true|false),\s*[A-Za-z0-9_]+,\s*(?P<log_bytes>\d+)u,\s*'
    r'(?:"(?P<log_sha256>[0-9a-f]{64})"|NULL)\}')
_F2_ORACLE_CACHE: dict[tuple[str, str, str], tuple[int, str, str, int]] = {}


def _f2_digest(root: Path, relative: str) -> str:
    return hashlib.sha256((root / relative).read_bytes()).hexdigest()


def _f2_runner_rows(root: Path) -> dict[str, dict[str, str]]:
    text = (root / "runner/t64_real_fixture.c").read_text(encoding="utf-8")
    return {found.group("id"): found.groupdict() for found in _F2_RUNNER_ROW.finditer(text)}


def _f2_manifest_rows(root: Path) -> dict[str, dict]:
    manifest = json.loads((root / "fixtures/manifest.json").read_text(encoding="utf-8"))
    return {entry["id"]: entry for entry in manifest["entries"]
            if entry["id"].startswith("phase09-")}


def _f2_oracle(root: Path, script: str, scenario: str | None) -> tuple[int, str, str, int]:
    """(--bytes, --sha256, sha256 over the printed text, printed length) of one oracle
    scenario, each oracle flag run once."""
    key = (str(root), script, scenario or "")
    if key not in _F2_ORACLE_CACHE:
        base = [sys.executable, "-B", str(root / script)]
        if scenario is not None:
            base += ["--scenario", scenario]

        def run(flag: str) -> bytes:
            return subprocess.run(base + [flag], capture_output=True, check=True).stdout

        printed = run("--print")
        _F2_ORACLE_CACHE[key] = (int(run("--bytes")), run("--sha256").decode().strip(),
                                 hashlib.sha256(printed).hexdigest(), len(printed))
    return _F2_ORACLE_CACHE[key]


def f2_inventory_ctest_names(root: Path) -> set[str]:
    """Every CTest name some suite of the case inventory lists."""
    inventory = json.loads((root / "docs/spec/phase09-cases.json").read_text(encoding="utf-8"))
    return {name for suite in inventory["suites"].values() for name in suite["ctest"]}


def f2_registered_names(root: Path) -> set[str]:
    """The Phase 9 rows and the baseline lists of scripts/check-test-inventory.sh."""
    text = (root / "scripts/check-test-inventory.sh").read_text(encoding="utf-8")
    names: set[str] = set()
    for found in re.finditer(r"^([A-Z][A-Z0-9_]*)='([^']*)'", text, re.M):
        if found.group(1) == "PHASE09_TESTS" or found.group(1).startswith("BASELINE_"):
            names.update(found.group(2).split())
    return names


def f2_identity_problems(pins: dict, root: Path = ROOT) -> list[str]:
    """Every disagreement of the pin table with its carriers, one 'class: text' each."""
    out: list[str] = []
    ids = tuple(pins["profile_ids"])
    # profile_ids and id_lengths: typed by hand, checked against the sources.
    if len(ids) != 4 or len(set(ids)) != 4:
        out.append(f"profile_ids: expected four distinct ids, got {len(ids)}")
    machine = (root / "core/t64_machine.c").read_text(encoding="utf-8")
    runner_text = "".join(path.read_text(encoding="utf-8")
                          for path in sorted((root / "runner").glob("*.c")))
    for pid in ids:
        if len(pid) > 63:
            out.append(f"profile_ids: {pid} is longer than 63 characters")
        if f'"{pid}"' not in machine:
            out.append(f"profile_ids: {pid} is not a string literal of core/t64_machine.c")
        if f'"{pid}"' not in runner_text:
            out.append(f"profile_ids: {pid} is not a string literal of the runner sources")
    if tuple(pins["id_lengths"]) != tuple(len(pid) for pid in ids):
        out.append(f"id_lengths: pinned {tuple(pins['id_lengths'])} but the ids measure "
                   f"{tuple(len(pid) for pid in ids)}")
    # profile_sha256: the runner row table carries the literal next to the id.
    rows = _f2_runner_rows(root)
    if set(pins["profile_sha256"]) != set(ids):
        out.append("profile_sha256: pinned ids "
                   f"{sorted(pins['profile_sha256'])} differ from the profile_ids table")
    for pid in ids:
        pinned = pins["profile_sha256"].get(pid)
        held = {row["profile_sha256"] for row in rows.values() if row["profile_id"] == pid}
        if pinned is None:
            out.append(f"profile_sha256: no pinned hash for {pid}; the runner table holds "
                       f"{sorted(held)}")
        elif held != {pinned}:
            out.append(f"profile_sha256: {pid} pinned {pinned} but the runner table holds "
                       f"{sorted(held)}")
    # fixtures: the pinned set equals the manifest phase09- rows and the runner rows.
    manifest = _f2_manifest_rows(root)
    pinned_fixtures = pins["fixtures"]
    for fid in sorted(set(manifest) - set(pinned_fixtures)):
        out.append(f"fixtures: manifest row {fid} is not pinned")
    for fid in sorted(set(pinned_fixtures) - set(manifest)):
        out.append(f"fixtures: pinned id {fid} is not a manifest row")
    for fid in sorted(set(rows) - set(pinned_fixtures)):
        out.append(f"fixtures: runner row {fid} is not pinned")
    for fid, pin in sorted(pinned_fixtures.items()):
        for carrier, row in (("manifest", manifest.get(fid)), ("runner", rows.get(fid))):
            if row is None:
                continue
            have = (row["sha256"], int(row["size"]),
                    row["profile"] if carrier == "manifest" else row["profile_id"])
            if have != (pin["sha256"], pin["size"], pin["profile_id"]):
                out.append(f"fixtures: {fid} pinned {(pin['sha256'], pin['size'], pin['profile_id'])}"
                           f" but the {carrier} row holds {have}")
        if pin["profile_id"] not in ids:
            out.append(f"fixtures: {fid} names profile {pin['profile_id']} outside the id table")
    # transcripts: each pin equals the oracle output, the hash of its printed text and the
    # runner row log pin of every row that names it.
    covered: set[str] = set()
    for key, pin in sorted(pins["transcripts"].items()):
        source = pin["oracle"]
        if source[0] == "literal":
            text = source[1].encode("utf-8")
            have = (len(text), hashlib.sha256(text).hexdigest(), hashlib.sha256(text).hexdigest(),
                    len(text))
        else:
            have = _f2_oracle(root, source[0], source[1])
        if (have[0] != pin["bytes"] or have[3] != pin["bytes"] or have[1] != pin["sha256"]
                or have[2] != pin["sha256"]):
            out.append(f"transcripts: {key} pinned ({pin['bytes']}, {pin['sha256']}) but the oracle "
                       f"prints {have}")
        holders = {fid for fid, row in rows.items()
                   if row["log_sha256"] == pin["sha256"] and int(row["log_bytes"]) == pin["bytes"]}
        if holders != set(pin["rows"]):
            out.append(f"transcripts: {key} is the log pin of runner rows {sorted(holders)} but "
                       f"the table names {sorted(pin['rows'])}")
        covered.update(pin["rows"])
    for fid, row in sorted(rows.items()):
        if row["log_sha256"] and fid not in covered:
            out.append(f"transcripts: runner row {fid} has a log pin that no transcript pin names")
    # inputs: the pad scripts are carried by the qualifier rows, the replay script by its file.
    hosted = {row["row_id"]: row for row in qualify.HOSTED_ROWS}
    for key, pin in sorted(pins["inputs"].items()):
        if "row" in pin:
            have = hosted.get(pin["row"], {}).get("input_sha256")
        else:
            have = _f2_digest(root, pin["path"])
        if have != pin["sha256"]:
            out.append(f"inputs: {key} pinned {pin['sha256']} but the carrier holds {have}")
    replay_inputs = [pin for pin in pins["inputs"].values() if "path" in pin]
    for pin in replay_inputs:
        checked = subprocess.run(
            [sys.executable, "-B", str(root / "fixtures/replay/mix_oracle.py"),
             "--check-input", str(root / pin["path"])], capture_output=True, check=False)
        if checked.returncode != 0:
            out.append(f"inputs: the replay oracle refuses {pin['path']}")
    # replay_golden, oracle_sha256 and inventory_sha256 equal the file bytes.
    golden = pins["replay_golden"]
    if not golden or _f2_digest(root, golden["path"]) != golden["sha256"]:
        out.append(f"replay_golden: {golden.get('path')} pinned {golden.get('sha256')} but the file "
                   f"holds {_f2_digest(root, golden['path']) if golden else None}")
    for path, digest in sorted(pins["oracle_sha256"].items()):
        if _f2_digest(root, path) != digest:
            out.append(f"oracle_sha256: {path} pinned {digest} but the file holds "
                       f"{_f2_digest(root, path)}")
    if not pins["oracle_sha256"]:
        out.append("oracle_sha256: no oracle script is pinned")
    if _f2_digest(root, "docs/spec/phase09-cases.json") != pins["inventory_sha256"]:
        out.append(f"inventory_sha256: pinned {pins['inventory_sha256']} but docs/spec/"
                   f"phase09-cases.json holds {_f2_digest(root, 'docs/spec/phase09-cases.json')}")
    # claim shape: pairs, tiers and counted names (the counts live in the claims case).
    pairs = tuple(tuple(pair) for pair in pins["claim_pairs"])
    counted = pins["claim_counted"]
    if len(pairs) != pins["claim_block_count"] or len(set(pairs)) != len(pairs):
        out.append(f"claim_block_count: {pins['claim_block_count']} blocks but {len(pairs)} "
                   f"pairs ({len(set(pairs))} distinct)")
    if any(pair[0] not in ids for pair in pairs):
        out.append("claim_pairs: a profile id is outside the id table")
    if set(pins["claim_tiers"]) != {"unit-tested", "regression-pinned"}:
        out.append(f"claim_tiers: {sorted(pins['claim_tiers'])} is not the set unit-tested and "
                   "regression-pinned")
    if sorted(counted) != list(range(1, pins["claim_block_count"] + 1)):
        out.append(f"claim_counted: keys {sorted(counted)} are not the block numbers 1 to "
                   f"{pins['claim_block_count']}")
    in_suite = f2_inventory_ctest_names(root)
    registered = f2_registered_names(root)
    for number, names in sorted(counted.items()):
        if not names or len(set(names)) != len(names):
            out.append(f"claim_counted: block {number} counts {len(names)} names, empty or repeated")
        for name in names:
            if number <= 5:
                row = pinned_fixtures.get(name)
                if row is None or name not in manifest:
                    out.append(f"claim_counted: block {number} counts {name}, not a pinned "
                               "manifest row")
                elif number <= len(pairs) and row["profile_id"] != pairs[number - 1][0]:
                    out.append(f"claim_counted: block {number} counts {name} of profile "
                               f"{row['profile_id']} outside its pair {pairs[number - 1]}")
            else:
                if name not in in_suite:
                    out.append(f"claim_counted: block {number} counts {name}, which no suite of "
                               "docs/spec/phase09-cases.json lists")
                if name not in registered:
                    out.append(f"claim_counted: block {number} counts {name}, which is not a "
                               "registered Phase 9 or baseline test name")
    return out


# ---- final claim blocks (plan 09-11, K11, D-42, T-09-85) ---------------------------
#
# docs/claims/phase09.md holds ten real t64-claim blocks. claims_final_problems compares
# them with the F2 pins and with the claims checker; the controls of the case change one
# thing at a time and require the matching message. The statement is rendered here from the
# docs/claims/TEMPLATE.md sentence, independently of scripts/check-claims.sh.
CLAIM_KEYS = ("build_id", "profile_id", "tier", "fixture_set", "manifest_digest", "pass",
              "total", "guest_fail", "boot_fail", "timeout", "missing", "harness_error",
              "skipped", "oracle_kind", "oracle_revision", "not_claimed", "statement")
CLAIM_COUNT_KEYS = ("guest_fail", "boot_fail", "timeout", "missing", "harness_error", "skipped")
CLAIM_PHRASE = {"smoke": "smoke-tested", "regression-pinned": "regression-pinned",
                "unit-tested": "unit-tested"}
CLAIM_REGRESSION_PINNED_BLOCKS = (9,)
CLAIM_NOT_CLAIMED_PHRASES = ("other builds", "other profiles and fixture sets",
                             "unexercised behavior", "commercial software")
# Per block: oracle kind, oracle revision prefix and the F2 pin the revision carries.
CLAIM_ORACLES = {
    1: ("authored-transcript-literal", "pad-poll-transcript-sha256:",
        ("transcripts", "pad-baseline", "sha256")),
    2: ("authored-transcript-literal", "eeprom-rw-e4k-transcript-sha256:",
        ("transcripts", "save-eeprom-4k", "sha256")),
    3: ("authored-transcript-literal", "eeprom-rw-e16k-transcript-sha256:",
        ("transcripts", "save-eeprom-16k", "sha256")),
    4: ("authored-transcript-literal", "sram-rw-transcript-sha256:",
        ("transcripts", "save-sram-32k", "sha256")),
    5: ("authored-transform-vectors", "save-roundtrip-transcript-sha256:",
        ("transcripts", "roundtrip-baseline", "sha256")),
    6: ("authored-literal-expectations", "phase09-cases-sha256:", ("inventory_sha256",)),
    7: ("authored-literal-expectations", "phase09-cases-sha256:", ("inventory_sha256",)),
    8: ("authored-reference-decoder-and-literals", "state-decoder-sha256:",
        ("oracle_sha256", "fixtures/state/decode_container.py")),
    9: ("independently-authored-input-script-and-golden-digests", "replay-golden-sha256:",
        ("replay_golden", "sha256")),
    10: ("authored-literal-expectations", "phase09-cases-sha256:", ("inventory_sha256",)),
}
_CLAIM_RESERVED = re.compile(r"\b(accurate|compatible|supports)\b", re.I)
_CLAIM_PROJECT_LINE = re.compile(r"^\s*(?:[-*+>]\s*)*Tendies64 ")
_CLAIM_BUILD = re.compile(r"^0\.0\.0\+t64-build-v1-[0-9a-f]{64}$")


# ---- Phase 9 claim blocks: manifest binding (plan 10-03 Task 4, GATE-02 follow-up) --------
#
# The ten claim blocks name the fixture manifest of the Phase 9 qualification, not the live
# file: a later phase appends authored rows, which must not move any closed claim. The
# constants below pin that manifest by its whole-file digest (the value of every block's
# manifest_digest) and by a canonical per-row view of the 39 rows it held, so a changed,
# removed or duplicated Phase-9-era row is still refused by content. This is an identity-binding
# refinement of plan 10-03, parallel to the GATE-02 per-row oracle pins; no claim, tier, count,
# oracle revision or F2 literal changes, so it is not a qualification reset. The constants sit
# outside F2_PINS and F2_PIN_KEYS on purpose. See PIN-IMPACT.md "Phase 9 claim binding".
PHASE09_CLAIM_MANIFEST_SHA256 = "b75864fdf4404a4691bfed12ccaceaca22879e60ea739ef3cf89ca1eee6e80e0"
PHASE09_CLAIM_MANIFEST_VIEW_SHA256 = (
    "beb2b1c8b209480199ce53d0ce30c51887bfb0769d7a6d522fd7bbe7bf2aec5f")
# The ids of the rows that manifest held, in its order; the view is built in this order.
PHASE09_CLAIM_MANIFEST_IDS = (
    "nemu64-test-base", "openipl3-compat-asset", "openipl3-compat-payload", "hello-openipl3",
    "hello-empty-break", "hello-wrong-text", "hello-empty-loop", "hello-incomplete-loop",
    "hello-unsupported", "hello-output-overflow", "t64-authored-rsp-smoke",
    "t64-authored-rsp-smoke-wrong-result", "t64-authored-rsp-smoke-unsupported-opcode",
    "t64-authored-rsp-smoke-missing-break", "t64-authored-rsp-smoke-altered-delay",
    "t64-authored-rsp-smoke-same-bank-wrap", "nintendo-pif-boot-rom",
    "commercial-cartridge-roms", "hello-openipl3-rdram-a-t1", "hello-openipl3-rdram-b-t1",
    "rdp-fill", "rdp-fill-payload", "audio-pcm-literal", "audio-pcm-wrong-sample",
    "phase09-admit-si-v1", "phase09-admit-e4k", "phase09-admit-e16k", "phase09-admit-s32k",
    "phase09-admit-wrong-si-v1", "phase09-admit-long-si-v1", "phase09-pad-poll-si-v1",
    "phase09-pad-poll-wrong-si-v1", "phase09-replay-mix-si-v1", "phase09-eeprom-rw-e4k-v1",
    "phase09-eeprom-rw-e16k-v1", "phase09-eeprom-rw-wrong-e4k-v1", "phase09-sram-rw-s32k-v1",
    "phase09-sram-rw-wrong-s32k-v1", "phase09-save-roundtrip-s32k",
)


def claim_manifest_problems(manifest_bytes: bytes) -> list[str]:
    """Disagreements of a manifest with the Phase 9 qualification manifest, one
    'claims-final: manifest ...' each. Rows are looked up by id (never by position); rows whose
    id is not pinned (later phases) are ignored."""
    try:
        data = json.loads(manifest_bytes.decode("utf-8"))
    except (UnicodeDecodeError, ValueError):
        return ["claims-final: manifest is not valid JSON"]
    if not isinstance(data, dict) or not isinstance(data.get("entries"), list):
        return ["claims-final: manifest has no entries list"]
    version = data.get("schema_version")
    if data.get("schema") != "t64.manifest" or version != 1 or isinstance(version, bool):
        return ["claims-final: manifest schema or schema_version differs from t64.manifest 1"]
    pinned = set(PHASE09_CLAIM_MANIFEST_IDS)
    held: dict[str, list] = {}
    for entry in data["entries"]:
        if isinstance(entry, dict) and isinstance(entry.get("id"), str) and entry["id"] in pinned:
            held.setdefault(entry["id"], []).append(entry)
    out: list[str] = []
    for row_id in PHASE09_CLAIM_MANIFEST_IDS:
        count = len(held.get(row_id, []))
        if count != 1:
            out.append(f"claims-final: manifest holds the Phase 9 row {row_id} {count} times "
                       "instead of once")
    if out:
        return out
    view = {"schema": data["schema"], "schema_version": version,
            "entries": [held[row_id][0] for row_id in PHASE09_CLAIM_MANIFEST_IDS]}
    try:
        encoded = json.dumps(view, sort_keys=True, separators=(",", ":"), ensure_ascii=True,
                             allow_nan=False).encode("ascii")
    except ValueError:
        return ["claims-final: manifest rows are not canonical JSON"]
    digest = hashlib.sha256(encoded).hexdigest()
    if digest != PHASE09_CLAIM_MANIFEST_VIEW_SHA256:
        out.append(f"claims-final: manifest per-row view {digest} differs from the pinned "
                   f"Phase 9 view {PHASE09_CLAIM_MANIFEST_VIEW_SHA256}")
    return out


def claim_blocks(text: str) -> tuple[list[tuple[dict[str, str], int, int]], int]:
    """The real t64-claim blocks as (keys, opening line, closing line) and the number of
    example fences (line numbers are zero-based indexes)."""
    blocks: list[tuple[dict[str, str], int, int]] = []
    examples = 0
    state = None
    current: dict[str, str] = {}
    start = 0
    for number, line in enumerate(text.split("\n")):
        if state is None:
            if line == "```t64-claim":
                state, current, start = "real", {}, number
            elif line == "```t64-claim-example":
                state = "example"
                examples += 1
        elif line == "```":
            if state == "real":
                blocks.append((current, start, number))
            state = None
        elif state == "real":
            key, _, value = line.partition(": ")
            current[key] = value
    return blocks, examples


def claim_statement(block: dict[str, str]) -> str:
    return (f"Tendies64 {block['build_id']} on profile {block['profile_id']}: "
            f"{CLAIM_PHRASE[block['tier']]} for {block['fixture_set']} @ "
            f"{block['manifest_digest']} ({block['pass']}/{block['total']}; "
            f"missing {block['missing']}, skipped {block['skipped']}, timeout {block['timeout']}, "
            f"harness-error {block['harness_error']}, guest-fail {block['guest_fail']}, "
            f"boot-fail {block['boot_fail']}). Oracle: {block['oracle_kind']} "
            f"{block['oracle_revision']}. Not claimed: {block['not_claimed']}.")


def claim_with(text: str, index: int, **changes) -> str:
    """The text with block INDEX (1-based) changed; its statement is rendered again unless
    the caller gives one."""
    lines = text.split("\n")
    blocks, _ = claim_blocks(text)
    keys, start, end = blocks[index - 1]
    keys = dict(keys)
    keys.update({name: str(value) for name, value in changes.items()})
    if "statement" not in changes:
        keys["statement"] = claim_statement(keys)
    lines[start + 1:end] = [f"{name}: {keys[name]}" for name in CLAIM_KEYS]
    return "\n".join(lines)


def claim_without(text: str, index: int) -> str:
    lines = text.split("\n")
    _, start, end = claim_blocks(text)[0][index - 1]
    del lines[start:end + 1]
    return "\n".join(lines)


def _claim_checker(text: str, root: Path) -> list[str]:
    """Run scripts/check-claims.sh on the text; its RULE lines and a summary mismatch."""
    with tempfile.TemporaryDirectory(prefix="t64-claims-final.") as scratch:
        target = Path(scratch) / "phase09.md"
        target.write_text(text, encoding="utf-8")
        done = subprocess.run(["sh", str(root / "scripts/check-claims.sh"), "--files", str(target)],
                              capture_output=True, text=True, check=False, cwd=root)
    found = [f"check-claims: {line.split(' ', 2)[1]} {line.split(': ', 1)[-1]}"
             for line in done.stdout.splitlines() if line.startswith("RULE ")]
    expected = f"claims: files=1 blocks={len(claim_blocks(text)[0])} errors=0"
    if done.returncode != 0 or expected not in done.stdout.splitlines():
        found.append(f"check-claims: exit {done.returncode}, no summary line '{expected}'")
    return found


def claims_final_problems(text: str, pins: dict, root: Path = ROOT, *,
                          run_checker: bool = True) -> list[str]:
    """Every disagreement of the claim file with the pins, one 'claims-final: text' each."""
    out: list[str] = []
    blocks, examples = claim_blocks(text)
    lines = text.split("\n")
    if len(blocks) != pins["claim_block_count"]:
        out.append(f"claims-final: {len(blocks)} real blocks but {pins['claim_block_count']} "
                   "expected")
    if examples:
        out.append(f"claims-final: {examples} example fence(s) remain")
    pairs = [(keys.get("profile_id"), keys.get("fixture_set")) for keys, _, _ in blocks]
    if len(set(pairs)) != len(pairs):
        out.append("claims-final: a (profile id, fixture set) pair is duplicated")
    if pairs != [tuple(pair) for pair in pins["claim_pairs"]]:
        out.append(f"claims-final: the pairs {pairs} differ from the pinned pairs")
    manifest_digest = "sha256:" + PHASE09_CLAIM_MANIFEST_SHA256
    if len({keys.get("build_id") for keys, _, _ in blocks}) > 1:
        out.append("claims-final: the blocks name different build ids")
    previous_end = -1
    for number, (keys, start, end) in enumerate(blocks, 1):
        label = f"block {number}"
        if tuple(keys) != CLAIM_KEYS:
            out.append(f"claims-final: {label} keys {tuple(keys)} differ from the closed key list")
            previous_end = end
            continue
        if not _CLAIM_BUILD.match(keys["build_id"]):
            out.append(f"claims-final: {label} build_id {keys['build_id']} is not a t64 build id")
        if keys["profile_id"] not in pins["profile_ids"]:
            out.append(f"claims-final: {label} profile {keys['profile_id']} is outside the id table")
        wanted = ("regression-pinned" if number in CLAIM_REGRESSION_PINNED_BLOCKS
                  else "unit-tested")
        if keys["tier"] not in pins["claim_tiers"]:
            out.append(f"claims-final: {label} tier {keys['tier']} is outside the pinned tiers")
        elif keys["tier"] != wanted:
            out.append(f"claims-final: {label} tier {keys['tier']} but {wanted} is required")
        counted = pins["claim_counted"].get(number, [])
        try:
            passed, total = int(keys["pass"]), int(keys["total"])
        except ValueError:
            out.append(f"claims-final: {label} pass or total is not an integer")
            passed = total = -1
        if passed != total:
            out.append(f"claims-final: {label} pass {passed} differs from total {total}")
        if total != len(counted):
            out.append(f"claims-final: {label} total {total} differs from the counted list "
                       f"length {len(counted)}")
        if any(keys[name] != "0" for name in CLAIM_COUNT_KEYS):
            out.append(f"claims-final: {label} has a non-zero count besides pass")
        if keys["manifest_digest"] != manifest_digest:
            out.append(f"claims-final: {label} manifest_digest {keys['manifest_digest']} differs "
                       f"from {manifest_digest}")
        kind, prefix, path = CLAIM_ORACLES[number]
        pin = pins
        for step in path:
            pin = pin[step]
        if (keys["oracle_kind"], keys["oracle_revision"]) != (kind, prefix + pin):
            out.append(f"claims-final: {label} oracle {keys['oracle_kind']} "
                       f"{keys['oracle_revision']} differs from {kind} {prefix}{pin}")
        for phrase in CLAIM_NOT_CLAIMED_PHRASES:
            if phrase not in keys["not_claimed"]:
                out.append(f"claims-final: {label} not_claimed lacks '{phrase}'")
        try:
            rendered = claim_statement(keys)
        except KeyError:
            rendered = ""
        if keys["statement"] != rendered:
            out.append(f"claims-final: {label} statement differs from the template rendering")
        prose = "\n".join(lines[previous_end + 1:start])
        for name in counted:
            if name not in prose:
                out.append(f"claims-final: the prose before {label} does not name the counted "
                           f"unit {name}")
        if number > 5:
            for name in counted:
                if name not in f2_inventory_ctest_names(root):
                    out.append(f"claims-final: {label} counts {name}, which no suite of "
                               "docs/spec/phase09-cases.json lists")
        previous_end = end
    inside = {number for _, start, end in blocks for number in range(start, end + 1)}
    for number, line in enumerate(lines):
        found = _CLAIM_RESERVED.search(line)
        if found:
            out.append(f"claims-final: reserved word '{found.group(1)}' on line {number + 1}")
        if number not in inside and _CLAIM_PROJECT_LINE.match(line):
            out.append(f"claims-final: line {number + 1} starts with the project name")
    try:
        out.extend(claim_manifest_problems((root / "fixtures/manifest.json").read_bytes()))
    except OSError:
        out.append("claims-final: manifest fixtures/manifest.json is unreadable")
    if run_checker:
        out.extend(_claim_checker(text, root))
    return out


class Phase09Qualification(unittest.TestCase):
    def test_gate_junit_hook_private_phase09(self) -> None:
        """The N2 arm admits one more private directory and nothing else."""
        gate = (ROOT / "scripts/gate.sh").read_text(encoding="utf-8")
        self.assertIn('if [ -n "${T64_GATE_JUNIT_OUT:-}" ]; then', gate)
        block = re.search(r'  case "\$T64_GATE_JUNIT_OUT" in\n.*?\n  esac\n', gate, re.S)
        self.assertIsNotNone(block)
        assert block is not None
        root = PLACEHOLDER_ROOT
        cases = (
            # Accepted: the Phase 9 private directory, and the Phase 8 one.
            (f"{root}/build/gate/09-11-phase09-private/run/junit.xml", 0),
            (f"{root}/build/gate/08-05-audio-private/run/junit.xml", 0),
            # Refused: a `..` component in the middle and at the end.
            (f"{root}/build/gate/09-11-phase09-private/../x.xml", 2),
            (f"{root}/build/gate/09-11-phase09-private/a/..", 2),
            # Refused: outside both private directories, including near misses.
            (f"{root}/build/gate/other/junit.xml", 2),
            (f"{root}/build/gate/09-11-phase09-privatex/junit.xml", 2),
            (f"{root}/build/gate/09-11-phase09-private", 2),
        )
        failures = []
        for value, expected in cases:
            script = 'ROOT="$1"; T64_GATE_JUNIT_OUT="$2"\n' + block.group(0)
            result = subprocess.run(["sh", "-c", script, "sh", root, value],
                                    capture_output=True, text=True, check=False)
            print(f"gate hook {value} -> exit {result.returncode} (want {expected})",
                  file=sys.stderr)
            if result.returncode != expected:
                failures.append((value, result.returncode, expected))
        self.assertEqual(failures, [])
        # Both private arms are present exactly once; the run lines of the
        # hook and the plain branch are unchanged.
        self.assertEqual(gate.count('"$ROOT"/build/gate/08-05-audio-private/*)'), 1)
        self.assertEqual(gate.count('"$ROOT"/build/gate/09-11-phase09-private/*)'), 1)
        self.assertIn(
            'step ctest ctest --preset gate --output-junit "$T64_GATE_JUNIT_OUT"', gate)
        self.assertIn('step ctest ctest --preset gate\nfi', gate)

    # ---- evidence modes ----------------------------------------------------

    def _run_qualifier(self, *arguments: str) -> subprocess.CompletedProcess:
        return subprocess.run([sys.executable, "-B", str(QUALIFIER), *arguments],
                              capture_output=True, text=True, check=False, cwd=ROOT)

    def test_stub_modes_refuse(self) -> None:
        """No mode exits 0 without evidence; each refusal follows an accepted run."""
        accepted = self._run_qualifier("--help")
        self.assertEqual(accepted.returncode, 0, accepted.stderr)
        # No mode at all is a usage error, never a success.
        none = self._run_qualifier()
        self.assertNotEqual(none.returncode, 0)
        (ROOT / "build").mkdir(exist_ok=True)
        with tempfile.TemporaryDirectory(prefix="t64-p09-modes.") as tmp, \
                tempfile.TemporaryDirectory(prefix="t64-p09-empty.", dir=ROOT / "build") as empty:
            root = Path(tmp)
            # Accepted baseline in the same setup: a real projection passes the scan.
            good = _write_public(root / "good", _synthetic_projection("local"))
            (root / "empty-public").mkdir()
            baseline = self._run_qualifier("--scan-pii", "--job", "local", "--out", str(good))
            self.assertEqual(baseline.returncode, 0, baseline.stderr)
            self.assertIn("strict public allowlist and PII scan passed", baseline.stdout)
            refused = {
                "emit": self._run_qualifier(
                    "--emit-hosted", "--job", "local", "--build", empty,
                    "--suite", "hosted", "--artifact-prefix", "t64-p09-none",
                    "--out", str(root / "emit-out")),
                "verify-record": self._run_qualifier(
                    "--verify-record", str(root / "absent-run"),
                    "--build", str(ROOT / "build/gate"),
                    "--last-test", str(root / "LastTest.log"),
                    "--junit", str(root / "junit.xml")),
                "scan": self._run_qualifier(
                    "--scan-pii", "--job", "local", "--out", str(root / "empty-public")),
            }
            needles = {"emit": "does not select exactly one",
                       "verify-record": "retained run directory is missing or unsafe",
                       "scan": "no manifest.json"}
            for name, result in refused.items():
                self.assertEqual(result.returncode, 1, (name, result.stdout, result.stderr))
                self.assertIn("refused original evidence", result.stderr, name)
                self.assertIn(needles[name], result.stderr, name)
                self.assertEqual(result.stdout, "", name)
            # The native, hosted-collection and final modes refuse bad context.
            missing = str(root / "missing.json")
            context = ["--repo", "szTheory/tendies64", "--sha", "d" * 40, "--run", "5",
                       "--attempt", "1"]
            for label, mode, needle in (
                    ("native", ["--native", "--sha", "d" * 40, "--out", str(root / "native")],
                     "native source SHA must exactly match"),
                    ("collect", ["--collect-hosted", *context, "--native-record", missing,
                                 "--out", str(root / "public")],
                     "exact repository/SHA/run/attempt"),
                    ("verify", ["--verify-evidence", *context, "--native-record", missing,
                                "--hosted-record", missing],
                     "hosted record is outside the private qualification tree")):
                result = self._run_qualifier(*mode)
                self.assertEqual(result.returncode, 1, (label, result.stdout, result.stderr))
                self.assertIn("refused original evidence", result.stderr, label)
                self.assertIn(needle, result.stderr, label)
                self.assertEqual(result.stdout, "", label)
            # The baseline is still accepted after every refusal.
            again = self._run_qualifier("--scan-pii", "--job", "local", "--out", str(good))
            self.assertEqual(again.returncode, 0, again.stderr)

    # ---- authored rows, observations and the public projection --------------

    def test_hosted_rows_pinned_independently(self) -> None:
        """Every row is pinned from the oracle, the manifest and the runner table."""
        rows = qualify.HOSTED_ROWS
        self.assertEqual(len(rows), 5)
        # The retained run directories the rows read must outlive the test process
        # (Task 6): accepted baseline first, then each condition removed in turn.
        header = (ROOT / "runner/tests/t64_test_tree.h").read_text(encoding="utf-8")
        retaining = [path for path in sorted((ROOT / "runner/tests").glob("*.c"))
                     if "private phase09 runner evidence retained at"
                     in path.read_text(encoding="utf-8")]
        self.assertEqual([path.name for path in retaining], ["test_pad_poll.c"])
        pad_poll = retaining[0].read_text(encoding="utf-8")
        self.assertEqual(retained_scope_gaps(pad_poll, header), [])
        self.assertEqual(len(retained_scope_gaps(
            pad_poll.replace("t64_test_scope_keep();", "", 1), header)), 1)
        self.assertEqual(len(retained_scope_gaps(
            pad_poll, header.replace("t64_scope_keep ||", "", 1))), 1)
        self.assertEqual(len(retained_scope_gaps(
            pad_poll, header.replace("static inline void t64_test_scope_keep(void)",
                                     "static inline void t64_test_scope_keep_x(void)", 1))), 1)
        manifest = json.loads((ROOT / "fixtures/manifest.json").read_text(encoding="utf-8"))
        manifest_rows = {entry["id"]: entry for entry in manifest["entries"]}
        keys: set[tuple[str, str]] = set()
        ids: set[str] = set()
        for row in rows:
            self.assertEqual(tuple(row), ROW_KEYS, row.get("row_id"))
            for name in ("fixture_sha256", "profile_hash", "input_sha256", "log_sha256"):
                self.assertRegex(row[name], HEX64, f"{row['row_id']} {name}")
            key = (row["fixture_id"], row["input_sha256"])
            self.assertNotIn(key, keys, f"duplicate (fixture_id, input_sha256) for {row['row_id']}")
            self.assertNotIn(row["row_id"], ids)
            keys.add(key)
            ids.add(row["row_id"])
            self.assertIn(row["ctest"], ("runner.pad-poll", "controls.real.pad-wrong-value"))
            scenario = ROW_SCENARIOS.get(row["row_id"])
            if scenario is not None:
                transcript = _oracle(scenario, "--print")
                self.assertEqual(row["log_bytes"], int(_oracle(scenario, "--bytes")), scenario)
                self.assertEqual(row["log_bytes"], len(transcript), scenario)
                self.assertEqual(row["log_sha256"], _oracle(scenario, "--sha256").decode().strip())
                # A second, independent hash over the literal oracle text.
                self.assertEqual(row["log_sha256"], hashlib.sha256(transcript).hexdigest())
                # Fixture and profile identity match the manifest and the runner table.
                self.assertIn(row["fixture_id"], manifest_rows)
                self.assertEqual(row["fixture_sha256"], manifest_rows[row["fixture_id"]]["sha256"])
                self.assertEqual(row["profile_id"], manifest_rows[row["fixture_id"]]["profile"])
                table = _runner_table_row(row["fixture_id"])
                self.assertEqual((row["fixture_sha256"], row["profile_id"], row["profile_hash"]),
                                 table, row["row_id"])
            else:
                # The replacement row: no transcript, an unregistered altered copy.
                self.assertEqual(row["row_id"], "replacement-refused")
                self.assertEqual(row["log_bytes"], 0)
                self.assertEqual(row["log_sha256"], hashlib.sha256(b"").hexdigest())
                self.assertEqual((row["expected_outcome"], row["expected_detail"]),
                                 ("harness-error", "refusal"))
                self.assertNotIn(row["fixture_id"], manifest_rows)
                baseline = next(item for item in rows if item["row_id"] == "accepted-baseline")
                table = _runner_table_row(baseline["fixture_id"])
                self.assertEqual((row["profile_id"], row["profile_hash"]), table[1:])
                # The altered copy is the built baseline ROM with its last byte flipped.
                rom = (ROOT / "build/fixtures/phase09-pad-poll-si-v1.z64").read_bytes()
                self.assertEqual(hashlib.sha256(rom).hexdigest(), baseline["fixture_sha256"])
                altered = rom[:-1] + bytes([rom[-1] ^ 1])
                self.assertEqual(row["fixture_sha256"], hashlib.sha256(altered).hexdigest())
                self.assertNotEqual(row["fixture_sha256"], baseline["fixture_sha256"])
        self.assertEqual([row["row_id"] for row in rows[:1]], ["accepted-baseline"])
        self.assertEqual(rows[0]["ctest"], "runner.pad-poll")
        self.assertTrue(all(row["ctest"] == "controls.real.pad-wrong-value" for row in rows[1:]))
        self.assertEqual((qualify.POLL_PAIR_MIN_TICKS, qualify.POLL_HANDSHAKE_TICKS),
                         (21067, 16971))

    def test_row_observation_refuses_each_field(self) -> None:
        """A matching v2 record is accepted; each changed field is refused by name."""
        rows = qualify.HOSTED_ROWS
        for row in rows:
            observation = qualify.row_observation(_v2_record(row, guest_tick=0 if
                                                  row["expected_outcome"] == "harness-error"
                                                  else 600001), row["input_sha256"], row)
            self.assertEqual(set(observation) >= {"guest_tick", "state_digest"}, True)
        pass_row, guest_fail_row, refusal_row = rows[0], rows[1], rows[-1]
        other = _digest("another value")
        mutations = (
            ("outcome", lambda r: r.__setitem__("outcome", "harness-error")),
            ("detail", lambda r: r.__setitem__("detail", "refusal")),
            ("log_bytes", lambda r: r["counts"].__setitem__("log_bytes", "67")),
            ("log_sha256", lambda r: r.__setitem__("log_sha256", other)),
            ("fixture_id", lambda r: r.__setitem__("fixture_id", "phase09-admit-si-v1")),
            ("fixture_sha256", lambda r: r.__setitem__("fixture_sha256", other)),
            ("profile_id", lambda r: r.__setitem__("profile_id", "other-profile")),
            ("profile_hash", lambda r: r.__setitem__("profile_digest", other)),
            ("input_sha256", lambda r: r.__setitem__("input_digest", other)),
            ("guest_tick", lambda r: r.__setitem__("guest_tick", "0")),
            ("guest_tick", lambda r: r.__setitem__("guest_tick", "not-a-number")),
        )
        for row in (pass_row, guest_fail_row):
            self.assertIsInstance(qualify.row_observation(
                _v2_record(row), row["input_sha256"], row)["guest_tick"], int)
            for name, change in mutations:
                record = copy.deepcopy(_v2_record(row))
                change(record)
                with self.assertRaises(qualify.Refusal, msg=(row["row_id"], name)) as caught:
                    qualify.row_observation(record, row["input_sha256"], row)
                self.assertIn(f"result {name} differs", str(caught.exception),
                              (row["row_id"], name))
                # The same row is still accepted in the same setup.
                self.assertEqual(qualify.row_observation(
                    _v2_record(row), row["input_sha256"], row)["guest_tick"],
                    SYNTHETIC_COMPLETION)
            # The retained input script is bound too.
            with self.assertRaises(qualify.Refusal) as caught:
                qualify.row_observation(_v2_record(row), other, row)
            self.assertIn("input_sha256", str(caught.exception))
        # The refusal row: the recorded refusal outcome, detail and guest tick 0.
        accepted = qualify.row_observation(_v2_record(refusal_row), refusal_row["input_sha256"],
                                           refusal_row)
        self.assertEqual(accepted["guest_tick"], 0)
        for name, change in (
                ("outcome", lambda r: r.__setitem__("outcome", "pass")),
                ("detail", lambda r: r.__setitem__("detail", "positive-match")),
                ("guest_tick", lambda r: r.__setitem__("guest_tick", "5")),
                ("fixture_id", lambda r: r.__setitem__("fixture_id", pass_row["fixture_id"]))):
            record = copy.deepcopy(_v2_record(refusal_row))
            change(record)
            with self.assertRaises(qualify.Refusal, msg=name) as caught:
                qualify.row_observation(record, refusal_row["input_sha256"], refusal_row)
            self.assertIn(f"result {name} differs", str(caught.exception), name)
            self.assertEqual(qualify.row_observation(
                _v2_record(refusal_row), refusal_row["input_sha256"], refusal_row)["guest_tick"], 0)
        # A record that is not the v2 shape is refused before any field is read.
        for change in (lambda r: r.__setitem__("schema_version", 1),
                       lambda r: r.__setitem__("schema", "t64.other")):
            record = copy.deepcopy(_v2_record(pass_row))
            change(record)
            with self.assertRaises(qualify.Refusal) as caught:
                qualify.row_observation(record, pass_row["input_sha256"], pass_row)
            self.assertIn("v2 shape", str(caught.exception))

    def test_projection_closed_key_set_and_context(self) -> None:
        """The projection has exactly the public keys and is bound to its context."""
        host = qualify._host_platform()
        job = "gate-macos" if host == "macos" else "gate-linux"
        projection = _synthetic_projection(job, platform=host)
        self.assertEqual(set(projection), qualify.PUBLIC_KEYS)
        self.assertEqual([row["row_id"] for row in projection["rows"]],
                         [row["row_id"] for row in qualify.HOSTED_ROWS])
        self.assertEqual(projection["platform"], host)
        for row, public in zip(qualify.HOSTED_ROWS, projection["rows"]):
            self.assertEqual({k: v for k, v in public.items()
                              if k not in ("guest_tick", "state_digest")}, row)
        context = _context(job)
        self.assertIs(qualify.public_projection(projection, context), projection)
        # The local entry path is accepted with no run identity at all.
        local = _synthetic_projection("local", platform=host)
        self.assertIs(qualify.public_projection(local, _context("local")), local)

        def refuse(value: dict, expected: dict, needle: str, label: str) -> None:
            with self.assertRaises(qualify.Refusal, msg=label) as caught:
                qualify.public_projection(value, expected)
            self.assertIn(needle, str(caught.exception), label)
            # The accepted baseline is still accepted in the same setup.
            self.assertIs(qualify.public_projection(projection, context), projection)

        extra = copy.deepcopy(projection)
        extra["extra"] = 1
        refuse(extra, context, "unknown or missing top-level fields", "extra key")
        missing = copy.deepcopy(projection)
        del missing["timing"]
        refuse(missing, context, "unknown or missing top-level fields", "missing key")
        short = copy.deepcopy(projection)
        short["rows"] = short["rows"][:-1]
        refuse(short, context, "rows differ", "missing row")
        longer = copy.deepcopy(projection)
        longer["rows"].append(dict(longer["rows"][0], row_id="extra-row"))
        refuse(longer, context, "rows differ", "extra row")
        duplicated = copy.deepcopy(projection)
        duplicated["rows"][1] = copy.deepcopy(duplicated["rows"][0])
        refuse(duplicated, context, "rows differ", "duplicated row")
        zero = copy.deepcopy(projection)
        zero["rows"] = []
        refuse(zero, context, "zero rows", "zero rows")
        refuse(projection, dict(context, job="gate-linux" if job == "gate-macos" else "gate-macos"),
               "exact supplied run context", "wrong job")
        refuse(projection, dict(context, sha="2" * 40), "exact supplied run context", "wrong SHA")
        refuse(projection, dict(context, run="9999"), "exact supplied run context", "wrong run")
        refuse(projection, dict(context, attempt="2"), "exact supplied run context",
               "wrong attempt")
        no_run = copy.deepcopy(projection)
        no_run["run_id"] = None
        refuse(no_run, context, "missing its exact run and attempt", "hosted record without run")
        no_attempt = copy.deepcopy(projection)
        no_attempt["run_attempt"] = None
        refuse(no_attempt, context, "missing its exact run and attempt",
               "hosted record without attempt")
        entry_with_run = copy.deepcopy(local)
        entry_with_run["run_id"] = "7"
        with self.assertRaises(qualify.Refusal) as caught:
            qualify.public_projection(entry_with_run, _context("local"))
        self.assertIn("unexpectedly claims a hosted run", str(caught.exception))
        other_platform = "linux" if host == "macos" else "macos"
        wrong_platform = copy.deepcopy(projection)
        wrong_platform["platform"] = other_platform
        refuse(wrong_platform, context, "platform does not match the exact workflow job",
               "platform swapped")
        unsupported = copy.deepcopy(projection)
        unsupported["platform"] = "windows"
        refuse(unsupported, context, "host platform is unsupported", "unsupported platform")

    # ---- shared upload contract ---------------------------------------------

    @staticmethod
    def _layout_fixture(script: Path, job: str, sha: str, run: str, attempt: str,
                        out: Path) -> None:
        done = subprocess.run(
            [sys.executable, "-B", str(script), "--layout-fixture", "--job", job,
             "--sha", sha, "--run", run, "--attempt", attempt, "--out", str(out)],
            capture_output=True, text=True, check=False, cwd=ROOT)
        assert done.returncode == 0, done.stderr

    def _combined_members(self, root: Path, job: str, sha: str, run: str,
                          attempt: str) -> tuple[list[str], dict[str, bytes]]:
        """Directories and files of the third layout for one job (synthetic)."""
        phase09 = root / "phase09-fixture"
        audio = root / "audio-fixture"
        self._layout_fixture(Path(__file__).resolve(), job, sha, run, attempt, phase09)
        self._layout_fixture(ROOT / "scripts/tests/test_audio_qualification.py", job, sha,
                             run, attempt, audio)
        boot = {"schema": "t64.boot-evidence", "schema_version": 1, "commit_sha": sha,
                "run_id": run, "run_attempt": attempt, "job_name": job, "result": {}}
        files = {f"{job}.json": json.dumps(boot, sort_keys=True).encode()}
        for name in ("manifest.json", "inventory.json", "observation.json", "raw-export.json"):
            files[f"rdp-vi/{job}/{name}"] = b"{}\n"
        files[f"audio/{job}/manifest.json"] = (audio / "manifest.json").read_bytes()
        files[f"phase09/{job}/manifest.json"] = (phase09 / "manifest.json").read_bytes()
        dirs = ["rdp-vi", f"rdp-vi/{job}", "audio", f"audio/{job}", "phase09", f"phase09/{job}"]
        return dirs, files

    @staticmethod
    def _zip_bytes(dirs: list[str], files: dict[str, bytes], *, duplicate: str | None = None,
                   symlink: str | None = None) -> bytes:
        buffer = BytesIO()
        with warnings.catch_warnings():
            warnings.simplefilter("ignore")
            with zipfile.ZipFile(buffer, "w", compression=zipfile.ZIP_DEFLATED) as archive:
                for name in sorted(dirs):
                    archive.writestr(name + "/", b"")
                for name in sorted(files):
                    archive.writestr(name, files[name])
                if duplicate is not None:
                    archive.writestr(duplicate, files[duplicate])
                if symlink is not None:
                    link = zipfile.ZipInfo(symlink)
                    link.create_system = 3
                    link.external_attr = (stat.S_IFLNK | 0o777) << 16
                    archive.writestr(link, b"gate-linux.json")
        return buffer.getvalue()

    def test_upload_layouts_exactly_three(self) -> None:
        """Boot and raw, plus audio, plus audio and phase09 are the only layouts."""
        rdp = _rdp()
        job, other = "gate-linux", "gate-macos"
        sha, run, attempt = "a" * 40, "4242", "1"
        with tempfile.TemporaryDirectory(prefix="t64-p09-upload.") as tmp:
            root = Path(tmp)
            dirs, files = self._combined_members(root, job, sha, run, attempt)
            (root / "other").mkdir()
            _, other_files = self._combined_members(root / "other", other, sha, run, attempt)
            counter = [0]

            def extract(archive: bytes, label: str) -> Path:
                counter[0] += 1
                destination = root / f"out-{counter[0]}-{label}"
                rdp._safe_extract_upload(archive, destination, job)
                return destination

            def layout(include_audio: bool, include_phase09: bool,
                       raw: bool = True) -> tuple[list[str], dict[str, bytes]]:
                keep_dirs, keep_files = [], {}
                for name in files:
                    top = name.split("/")[0]
                    if top == "audio" and not include_audio:
                        continue
                    if top == "phase09" and not include_phase09:
                        continue
                    if top == "rdp-vi" and not raw:
                        continue
                    keep_files[name] = files[name]
                for name in dirs:
                    top = name.split("/")[0]
                    if (top == "audio" and not include_audio) or \
                            (top == "phase09" and not include_phase09) or \
                            (top == "rdp-vi" and not raw):
                        continue
                    keep_dirs.append(name)
                return keep_dirs, keep_files

            # The three layouts are accepted.
            for label, (audio, phase09) in (("legacy", (False, False)), ("audio", (True, False)),
                                            ("phase09", (True, True))):
                d, f = layout(audio, phase09)
                destination = extract(self._zip_bytes(d, f), label)
                self.assertTrue((destination / f"{job}.json").is_file(), label)
                self.assertEqual((destination / "phase09" / job / "manifest.json").is_file(),
                                 phase09, label)

            def refuse(archive: bytes, needle: str, label: str) -> None:
                with self.assertRaises(rdp.Refusal, msg=label) as caught:
                    extract(archive, "refused")
                self.assertIn(needle, str(caught.exception), label)
                # The accepted baseline is still accepted in the same setup.
                d, f = layout(True, True)
                accepted = extract(self._zip_bytes(d, f), "again")
                self.assertTrue((accepted / "phase09" / job / "manifest.json").is_file(), label)

            contract = "differ from the combined CI upload contract"
            d, f = layout(False, True)
            refuse(self._zip_bytes(d, f), contract, "phase09 without audio")
            d, f = layout(True, True, raw=False)
            refuse(self._zip_bytes(d, f), contract, "phase09 without raw members")
            d, f = layout(True, True)
            refuse(self._zip_bytes(d, dict(f, **{"unexpected.txt": b"x"})),
                   "unexpected or special file", "extra member")
            refuse(self._zip_bytes(d, f, duplicate=f"phase09/{job}/manifest.json"),
                   "duplicate or empty members", "duplicate member")
            refuse(self._zip_bytes(d, dict(f, **{"../escape.json": b"{}"})),
                   "traversal", "traversal member")
            moved = {name: data for name, data in f.items() if not name.startswith("phase09/")}
            moved[f"phase09/{other}/manifest.json"] = f[f"phase09/{job}/manifest.json"]
            refuse(self._zip_bytes(d + [f"phase09/{other}"], moved),
                   "unexpected", "phase09 manifest under the other job")
            wrong_job = dict(f)
            wrong_job[f"phase09/{job}/manifest.json"] = other_files[f"phase09/{other}/manifest.json"]
            refuse(self._zip_bytes(d, wrong_job),
                   "combined phase09 manifest failed its exact hosted context and privacy checks",
                   "phase09 manifest content for the other job")
            refuse(self._zip_bytes(d, dict(f, **{f"phase09/{job}/extra.json": b"{}"})),
                   "unexpected or special file", "extra file inside the phase09 directory")
            refuse(self._zip_bytes(d, f, symlink="unexpected-link"),
                   "symlink or encrypted member", "symlink member")

    def test_rdp_native_junit_roots(self) -> None:
        """The private JUnit predicate admits exactly the two private roots."""
        rdp = _rdp()
        roots = rdp.NATIVE_JUNIT_PRIVATE_ROOTS
        self.assertEqual(tuple(Path(root).relative_to(ROOT).as_posix() for root in roots),
                         ("build/gate/08-05-audio-private", "build/gate/09-11-phase09-private"))
        audio_root = ROOT / "build/gate/08-05-audio-private"
        phase09_root = ROOT / "build/gate/09-11-phase09-private"
        created = []
        for root in (audio_root, phase09_root):
            if not root.exists():
                root.mkdir(parents=True, mode=0o700)
                created.append(root)
        stem = f"t64-p09-junit-{os.getpid()}"
        existing = phase09_root / f"{stem}-existing.xml"
        link = phase09_root / f"{stem}-link.xml"
        try:
            existing.write_text("x", encoding="utf-8")
            link.symlink_to(existing)
            fresh_audio = audio_root / f"{stem}-fresh.xml"
            fresh_phase09 = phase09_root / f"{stem}-fresh.xml"
            self.assertTrue(rdp._native_junit_path_ok(str(fresh_audio)))
            self.assertTrue(rdp._native_junit_path_ok(str(fresh_phase09)))
            refused = (
                ("relative path", f"build/gate/09-11-phase09-private/{stem}.xml"),
                ("existing path", str(existing)),
                ("symlink", str(link)),
                ("outside both roots", str(ROOT / "build/gate/other" / f"{stem}.xml")),
                ("dot-dot component", f"{phase09_root}/../{stem}.xml"),
                ("dot-dot inside a root", f"{phase09_root}/sub/../{stem}.xml"),
                ("sibling prefix", f"{phase09_root}x/{stem}.xml"),
            )
            for label, value in refused:
                self.assertFalse(rdp._native_junit_path_ok(value), label)
                # The accepted fresh path is still accepted in the same setup.
                self.assertTrue(rdp._native_junit_path_ok(str(fresh_phase09)), label)
        finally:
            link.unlink(missing_ok=True)
            existing.unlink(missing_ok=True)
            for root in created:
                shutil.rmtree(root, ignore_errors=True)

    def test_phase09_sibling_scan_context(self) -> None:
        """The layout fixture passes the scan with its own context, not another."""
        sha, run, attempt = "b" * 40, "777", "2"
        with tempfile.TemporaryDirectory(prefix="t64-p09-scan.") as tmp:
            out = Path(tmp) / "fixture"
            self._layout_fixture(Path(__file__).resolve(), "gate-macos", sha, run, attempt, out)
            self.assertEqual([entry.name for entry in out.iterdir()], ["manifest.json"])

            def scan(job: str = "gate-macos", sha_: str = sha, run_: str = run,
                     attempt_: str = attempt) -> subprocess.CompletedProcess:
                return self._run_qualifier("--scan-pii", "--job", job, "--sha", sha_,
                                           "--run", run_, "--attempt", attempt_, "--out", str(out))

            accepted = scan()
            self.assertEqual(accepted.returncode, 0, accepted.stderr)
            for label, changed in (("job", {"job": "gate-linux"}), ("sha", {"sha_": "c" * 40}),
                                   ("run", {"run_": "778"}), ("attempt", {"attempt_": "3"})):
                refused = scan(**changed)
                self.assertEqual(refused.returncode, 1, label)
                self.assertIn("refused original evidence", refused.stderr, label)
                self.assertTrue(
                    "exact supplied run context" in refused.stderr or
                    "does not match the exact workflow job" in refused.stderr, (label, refused.stderr))
                self.assertEqual(scan().returncode, 0, label)


    # ---- collector, native record and rehearsal ------------------------------

    def _pair(self, **changes) -> dict[str, dict]:
        """Two manifests that differ exactly where real records differ by build."""
        linux = _synthetic_projection("gate-linux", label="linux build")
        macos = _synthetic_projection("gate-macos", label="macos build")
        for name, change in changes.items():
            change(linux if name.startswith("linux") else macos)
        return {"gate-linux": linux, "gate-macos": macos}

    def test_platform_pair_compare_invariants(self) -> None:
        """Build identities may differ; every authored and model-time value may not."""
        accepted = self._pair()
        # The stand-in is deliberately not an identical copy of one record.
        self.assertNotEqual(accepted["gate-linux"]["producer"], accepted["gate-macos"]["producer"])
        self.assertNotEqual(accepted["gate-linux"]["execution"]["command_sha256"],
                            accepted["gate-macos"]["execution"]["command_sha256"])
        qualify.compare_hosted_pair(accepted)

        def refuse(label: str, needle: str, change) -> None:
            pair = self._pair()
            change(pair["gate-macos"])
            with self.assertRaises(qualify.Refusal, msg=label) as caught:
                qualify.compare_hosted_pair(pair)
            self.assertIn(needle, str(caught.exception), label)
            qualify.compare_hosted_pair(self._pair())

        for index in (0, 1, 3, 4):
            row = qualify.HOSTED_ROWS[index]["row_id"]
            for field, value in (("log_sha256", _digest("other transcript")), ("log_bytes", 67),
                                 ("fixture_sha256", _digest("other fixture")),
                                 ("profile_hash", _digest("other profile")),
                                 ("input_sha256", _digest("other input")),
                                 ("expected_outcome", "other-outcome"), ("expected_detail", "other")):
                refuse(f"{row} {field}", f"rows[{index}].{field}",
                       lambda m, i=index, f=field, v=value: m["rows"][i].__setitem__(f, v))
        for index in (0, 1, 2, 3):
            refuse(f"state digest {index}", f"rows[{index}].state_digest",
                   lambda m, i=index: m["rows"][i].__setitem__("state_digest", _digest("x")))
            refuse(f"guest tick {index}", f"rows[{index}].guest_tick",
                   lambda m, i=index: m["rows"][i].__setitem__("guest_tick", 123456))
        for index in range(qualify.POLL_COUNT):
            refuse(f"poll start {index}", f"timing.poll_starts[{index}]",
                   lambda m, i=index: m["timing"]["poll_starts"].__setitem__(
                       i, m["timing"]["poll_starts"][i] + 1))
        refuse("completion tick", "timing.completion_tick",
               lambda m: m["timing"].__setitem__("completion_tick", 600001))
        refuse("missing row", "rows", lambda m: m["rows"].pop())
        refuse("evidence mode", "evidence_mode",
               lambda m: m.__setitem__("evidence_mode", "entry-path-validation"))
        refuse("source revision", "source_revision",
               lambda m: m.__setitem__("source_revision", "2" * 40))
        refuse("run id", "run_id", lambda m: m.__setitem__("run_id", "9999"))
        refuse("attempt", "run_attempt", lambda m: m.__setitem__("run_attempt", "2"))
        refuse("execution status", "execution.status",
               lambda m: m["execution"].__setitem__("status", "fail"))
        refuse("inventory", "inventory",
               lambda m: m["inventory"].__setitem__("case_count", 99))
        with self.assertRaises(qualify.Refusal) as caught:
            qualify.compare_hosted_pair({"gate-linux": accepted["gate-linux"]})
        self.assertIn("both named platform jobs", str(caught.exception))
        twice = {"gate-linux": accepted["gate-linux"],
                 "gate-macos": copy.deepcopy(accepted["gate-linux"])}
        with self.assertRaises(qualify.Refusal) as caught:
            qualify.compare_hosted_pair(twice)
        self.assertIn("one manifest per platform job", str(caught.exception))
        qualify.compare_hosted_pair(accepted)

    def test_native_command_plan_and_private_root(self) -> None:
        """The plan names every inventory suite on both builds under the private root."""
        suites = list(json.loads(INVENTORY.read_text(encoding="utf-8"))["suites"])
        self.assertGreaterEqual(len(suites), 5)
        normal_junit = qualify.PRIVATE_ROOT / "unit/normal-junit.xml"
        plan = qualify._native_command_plan("09-unit", normal_junit)
        expected = (["shared-native-gates"] + [f"normal-inventory-{name}" for name in suites]
                    + [f"asan-inventory-{name}" for name in suites]
                    + ["normal-source-body-check", "asan-source-body-check",
                       "normal-state-import-full-matrix"])
        self.assertEqual([item["label"] for item in plan], expected)
        shared = plan[0]
        self.assertEqual(shared["command"][-1], "--native")
        self.assertEqual(shared["timeout_seconds"], NATIVE_LIMIT_PINS["outer"])
        self.assertEqual(shared["environment"], {"T64_GATE_JUNIT_OUT": str(normal_junit)})
        build_dirs = {"normal": str((ROOT / "build/gate").resolve()),
                      "asan": str((ROOT / "build/asan").resolve())}
        for item in plan[1:-3]:
            kind, _, suite = item["label"].partition("-inventory-")
            command = item["command"]
            self.assertEqual(command[command.index("--build") + 1], build_dirs[kind])
            self.assertEqual(command[command.index("--suite") + 1], suite)
            self.assertEqual(command[command.index("--artifact-prefix") + 1], f"09-unit-{kind}")
            self.assertNotIn("--run", command)
            self.assertEqual(item["timeout_seconds"], 720)
        for item, kind in zip(plan[-3:-1], ("normal", "asan")):
            self.assertEqual(item["command"][-1], build_dirs[kind])
            self.assertEqual(item["command"][-2], "--build")
        # The full continuation matrix (plan 09-10, L4 WR-01): the last step, one
        # CTest of the normal tree with the matrix variable in its recorded
        # environment, its own fresh JUnit beside the gate's.
        matrix = plan[-1]
        self.assertEqual(matrix["command"], [
            "ctest", "--test-dir", build_dirs["normal"], "--no-tests=error",
            "-R", r"^unit\.core\.state\.import$", "--output-junit",
            str(normal_junit.parent / "normal-state-import-full-matrix-junit.xml")])
        self.assertEqual(matrix["environment"], {"T64_STATE_MATRIX_FULL": "1"})
        self.assertEqual(matrix["timeout_seconds"], NATIVE_LIMIT_PINS["full_matrix"])
        # The pinned limits and the relations every limit must satisfy, with the
        # control that the check fails on an unauthorized change of each.
        limits = _native_limits(plan)
        registered = _registered_ctest_timeouts()
        self.assertGreaterEqual(len(registered), 40, "the TIMEOUT parse found too few names")
        self.assertEqual(max(registered), EXPECTED_LARGEST_REGISTERED_TIMEOUT)
        self.assertEqual(native_limit_problems(limits, registered), [])

        def unsound(label: str, needle: str, changed: dict, extra: list[int] | None = None) -> None:
            found = native_limit_problems(dict(limits, **changed), registered + (extra or []))
            self.assertTrue(any(needle in problem for problem in found), (label, found))
            self.assertEqual(native_limit_problems(limits, registered), [], label)

        for name in NATIVE_LIMIT_PINS:
            unsound(f"{name} raised by one", "differs from its reviewed pin",
                    {name: limits[name] + 1})
            unsound(f"{name} lowered by one", "differs from its reviewed pin",
                    {name: limits[name] - 1})
        # the limits before the fix (Phase 7 values): the wrapper is killed by a
        # registered TIMEOUT it was meant to outlive, and the outer limit is
        # below the sum of its stages
        unsound("limits before plan 09-10", "does not exceed the largest registered TIMEOUT",
                {"asan_full_ctest": 600.0, "outer": 2400, "record_max": 2400,
                 "asan_build": 600.0, "gcc13": 120.0})
        unsound("a later TIMEOUT raise outgrows the wrapper", "does not exceed the largest registered TIMEOUT",
                {}, extra=[int(limits["asan_full_ctest"]) - NATIVE_WRAPPER_MARGIN_SECONDS + 1])
        unsound("outer below the stage sum", "outer limit",
                {"outer": sum(limits[name] for name in (
                    "gate", "asan_configure", "asan_build", "asan_full_ctest", "gcc13"))})
        unsound("record bound below the largest stage", "record bound",
                {"record_max": limits["asan_full_ctest"] - 1})
        for label, prefix, junit in (
                ("outside the private root", "09-unit", ROOT / "build/gate/other/j.xml"),
                ("relative path", "09-unit", Path("build/gate/09-11-phase09-private/j.xml")),
                ("unsafe prefix", "09-un it", normal_junit),
                ("prefix without the phase marker", "08-unit", normal_junit),
                ("path escaping the root", "09-unit", qualify.PRIVATE_ROOT / "../j.xml")):
            with self.assertRaises(qualify.Refusal, msg=label) as caught:
                qualify._native_command_plan(prefix, junit)
            self.assertIn("native artifact prefix is malformed", str(caught.exception), label)
            self.assertEqual(len(qualify._native_command_plan("09-unit", normal_junit)), len(plan))

    def test_phase09_gcc13_closure_units(self) -> None:
        """The closure covers every changed C unit and keeps its compile policy."""
        head = subprocess.run(["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True,
                              text=True, check=True).stdout.strip()
        self.assertRegex(qualify.PHASE09_SOURCE_BASE, r"^[0-9a-f]{40}$")
        ancestor = subprocess.run(["git", "merge-base", "--is-ancestor",
                                   qualify.PHASE09_SOURCE_BASE, head], cwd=ROOT, check=False)
        self.assertEqual(ancestor.returncode, 0)
        required = qualify._required_gcc_units(head)
        for unit in ("core/t64_si.c", "core/t64_joybus.c", "core/tests/test_si.c",
                     "runner/tests/test_pad_poll.c"):
            self.assertIn(unit, required)
        self.assertEqual(required, sorted(set(required)))
        rdp = qualify._rdp_helpers()
        sources = sorted(set(required) | {"runner/t64_real.c", "runner/t64_supervisor.c"})
        command = rdp._gcc13_closure_command(sources, qualify.EXPECTED_GCC13_IMAGE)
        self.assertEqual(qualify._validate_gcc13_closure(sources, command, head), sources)

        def refuse(label: str, needle: str, closure, passed) -> None:
            with self.assertRaises(qualify.Refusal, msg=label) as caught:
                qualify._validate_gcc13_closure(closure, passed, head)
            self.assertIn(needle, str(caught.exception), label)
            self.assertEqual(qualify._validate_gcc13_closure(sources, command, head), sources)

        trimmed = [u for u in sources if u != "core/t64_si.c"]
        refuse("dropped unit", "omits required", trimmed,
               rdp._gcc13_closure_command(trimmed, qualify.EXPECTED_GCC13_IMAGE))
        wrong_image = rdp._gcc13_closure_command(sources, "sha256:" + "0" * 64)
        refuse("image differs", "differs from its exact source unit set", sources, wrong_image)
        # With a builder that agrees with the mutated command, the policy checks fire.
        script_index = command.index("sh") + 2

        def edited(old: str, new: str) -> list[str]:
            changed = list(command)
            self.assertIn(old, changed[script_index])
            changed[script_index] = changed[script_index].replace(old, new)
            return changed

        for label, needle, built in (
                ("frame flag absent", "core frame limit",
                 edited("-Wframe-larger-than=2048", "")),
                ("real testing define absent", "testing define",
                 edited("-DT64_REAL_RUNNER_TESTING", "-DT64_REAL")),
                ("supervisor testing define absent", "testing define",
                 edited("-DT64_SUPERVISOR_TESTING", "-DT64_SUPERVISOR"))):
            fake = mock.Mock()
            fake._gcc13_closure_command = lambda units, image, built=built: built
            with mock.patch.object(qualify, "_rdp_helpers", return_value=fake):
                with self.assertRaises(qualify.Refusal, msg=label) as caught:
                    qualify._validate_gcc13_closure(sources, built, head)
            self.assertIn(needle, str(caught.exception), label)
            self.assertEqual(qualify._validate_gcc13_closure(sources, command, head), sources)

    def _native_record(self, sha: str, *, rehearsal: bool = False) -> dict:
        inventory = qualify._inventory_summary(INVENTORY.read_bytes())
        suites = list(json.loads(INVENTORY.read_text(encoding="utf-8"))["suites"])
        return {
            "schema": "t64.phase09-native-qualification", "schema_version": 1,
            "evidence_mode": "native-qualification", "status": "complete",
            "rehearsal": rehearsal, "source_sha": sha,
            "source_snapshot": {"commit_sha": sha, "inputs": [], "absent_pending": []},
            "excluded_owner_metadata": [
                {"path": path, "present": True, "dirty_status": "", "size_bytes": 1,
                 "sha256": _digest(path)} for path in qualify.OWNER_METADATA_PATHS],
            "inventory": inventory,
            "normal_full_ctest_junit_path": "/private/normal-full-ctest-junit.xml",
            "shared_native_path": "/private/native",
            "shared_native_record_sha256": _digest("shared"),
            "shared_native_tree_manifest": [{"path": "source-binding.json"}],
            "shared_native_closure": {"units": ["core/t64_si.c"], "gcc13_command": ["docker", "run"]},
            "steps_path": "/private/steps",
            "suites": {"normal": {"inventory_suites": suites}, "asan": {"inventory_suites": suites}},
            "output_path": "/private/native-out",
        }

    def test_native_record_rejects_failed_truncated_or_stale(self) -> None:
        """A complete record passes; each stale, failed or truncated part is refused."""
        sha = "c" * 40
        record = self._native_record(sha)
        snapshot = record["source_snapshot"]
        qualify._validate_native_record_header(record, sha, expected_snapshot=snapshot)

        def refuse(label: str, needle: str, change, **kwargs) -> None:
            value = copy.deepcopy(record)
            change(value)
            with self.assertRaises(qualify.Refusal, msg=label) as caught:
                qualify._validate_native_record_header(
                    value, kwargs.pop("sha", sha), expected_snapshot=snapshot, **kwargs)
            self.assertIn(needle, str(caught.exception), label)
            qualify._validate_native_record_header(record, sha, expected_snapshot=snapshot)

        refuse("schema", "smoke-only, incomplete", lambda r: r.__setitem__("schema", "t64.other"))
        refuse("status", "smoke-only, incomplete", lambda r: r.__setitem__("status", "failed"))
        refuse("mode", "smoke-only, incomplete",
               lambda r: r.__setitem__("evidence_mode", "entry-path-validation"))
        refuse("source SHA", "smoke-only, incomplete", lambda r: None, sha="d" * 40)
        refuse("source snapshot", "source inputs differ",
               lambda r: r["source_snapshot"].__setitem__("commit_sha", "e" * 40))
        refuse("inventory", "authored case denominator",
               lambda r: r["inventory"].__setitem__("case_count", r["inventory"]["case_count"] - 1))
        refuse("suite not in the inventory", "suite that is not in the authored inventory",
               lambda r: r["suites"]["asan"]["inventory_suites"].append("ghost-suite"))
        refuse("missing build", "smoke-only, incomplete",
               lambda r: r["suites"].pop("asan"))
        # Pending sources: refused without the rehearsal flag, accepted with it.
        pending = copy.deepcopy(record)
        pending["source_snapshot"]["absent_pending"] = ["scripts/build-save-fixtures.sh"]
        with self.assertRaises(qualify.Refusal) as caught:
            qualify._validate_native_record_header(
                pending, sha, expected_snapshot=pending["source_snapshot"])
        self.assertIn("rehearsal", str(caught.exception))
        pending["rehearsal"] = True
        qualify._validate_native_record_header(
            pending, sha, expected_snapshot=pending["source_snapshot"], rehearsal=True)
        # Process originals: exit status, truncated output, retained tree, missing step.
        with tempfile.TemporaryDirectory(prefix="t64-p09-native.") as tmp:
            directory = Path(tmp) / "step"
            directory.mkdir()
            command = ["tool", "--exact", "argv"]
            stdout = b"finished successfully\n"
            (directory / "stdout.log").write_bytes(stdout)
            (directory / "stderr.log").write_bytes(b"")
            (directory / "command.json").write_text(json.dumps({
                "argv": command, "cwd": str(ROOT), "env": {}, "timeout_seconds": 5}))
            process = {"return_code": 0, "timed_out": False, "timeout_seconds": 5,
                       "stdout_bytes": len(stdout), "stderr_bytes": 0,
                       "stdout_sha256": _digest("x"), "stderr_sha256": _digest("y")}
            process["stdout_sha256"] = hashlib.sha256(stdout).hexdigest()
            process["stderr_sha256"] = hashlib.sha256(b"").hexdigest()
            process_path = directory / "process.json"
            process_path.write_text(json.dumps(process))
            qualify._verify_process_record(directory, command, max_timeout=10)
            retained = qualify._tree_manifest(directory)
            (directory / "stdout.log").write_bytes(stdout[:-3])
            with self.assertRaises(qualify.Refusal) as caught:
                qualify._verify_process_record(directory, command, max_timeout=10)
            self.assertIn("changed or truncated", str(caught.exception))
            self.assertNotEqual(qualify._tree_manifest(directory), retained)
            (directory / "stdout.log").write_bytes(stdout)
            self.assertEqual(qualify._tree_manifest(directory), retained)
            for changed, needle in ((dict(process, return_code=1), "absent, stale, or failed"),
                                    (dict(process, timed_out=True), "absent, stale, or failed")):
                process_path.write_text(json.dumps(changed))
                with self.assertRaises(qualify.Refusal) as caught:
                    qualify._verify_process_record(directory, command, max_timeout=10)
                self.assertIn(needle, str(caught.exception))
            process_path.write_text(json.dumps(process))
            qualify._verify_process_record(directory, command, max_timeout=10)
            with self.assertRaises(qualify.Refusal) as caught:
                qualify._tree_manifest(Path(tmp) / "missing-step")
            self.assertIn("missing or unsafe", str(caught.exception))
            qualify._verify_process_record(directory, command, max_timeout=10)
        self._full_matrix_step_controls()

    def _full_matrix_step_controls(self) -> None:
        """The full continuation matrix step (plan 09-10, L4 WR-01) is bound and can fail."""
        with tempfile.TemporaryDirectory(prefix="t64-p09-matrix.") as tmp, \
                mock.patch.object(qualify, "PRIVATE_ROOT", Path(tmp)):
            private = Path(tmp)
            sampled = private / "normal-full-ctest-junit.xml"
            _synthetic_junit(sampled, 31026)
            plan = qualify._native_command_plan("09-unit", sampled)
            matrix = plan[-1]
            junit = Path(matrix["command"][-1])
            # the stdout of the real step (ctest 4.4.3, build/gate/09-10-g3/fx-21b-real-ctest-stdout.txt)
            passed = (b"Test project build/gate\n    Start 64: unit.core.state.import\n"
                      b"1/1 Test #64: unit.core.state.import ...........   Passed   64.27 sec\n\n"
                      b"100% tests passed out of 1\n\nTotal Test time (real) =  64.27 sec\n")
            older = passed.replace(b"passed out of 1", b"passed, 0 tests failed out of 1")
            steps = private / "steps"

            def verify_all(omit: str | None = None) -> None:
                for item in plan:
                    if item["label"] == omit:
                        continue
                    qualify._verify_native_step(steps / item["label"], item, sampled)

            for item in plan:
                label = item["label"]
                if "-inventory-" in label:
                    stdout = f"validated nonempty {label.partition('-inventory-')[2]} phase09 case inventory\n".encode()
                elif "source-body-check" in label:
                    stdout = b"PASS: rsp-no-hle sources_scanned=1\n"
                elif label == "normal-state-import-full-matrix":
                    stdout = passed
                else:
                    stdout = b"shared stage\n"
                _write_synthetic_step(steps / label, item, stdout)
            _synthetic_junit(junit, 52000)
            verify_all()  # the accepted baseline: every step, the matrix step included
            qualify._verify_full_matrix_step(older, junit, sampled)  # the older CTest wording

            def refuse(label: str, needle: str, edit) -> None:
                undo = edit()
                with self.assertRaises(qualify.Refusal, msg=label) as caught:
                    verify_all()
                self.assertIn(needle, str(caught.exception), label)
                undo()
                verify_all()

            def edit_text(path: Path, data: bytes):
                before = path.read_bytes()
                path.write_bytes(data)
                return lambda: path.write_bytes(before)

            step = steps / "normal-state-import-full-matrix"

            def drop_step():
                moved = private / "moved-step"
                step.rename(moved)
                return lambda: moved.rename(step)

            def drop_environment():
                path = step / "command.json"
                before = path.read_text()
                record = json.loads(before)
                record["env"] = {"PYTHONDONTWRITEBYTECODE": "1"}
                path.write_text(json.dumps(record))
                return lambda: path.write_text(before)

            refuse("omitted step", "required original file is unavailable", drop_step)
            refuse("matrix variable not recorded", "original owning command", drop_environment)

            def edit_stdout(data: bytes):
                undo_out = edit_text(step / "stdout.log", data)
                process = json.loads((step / "process.json").read_text())
                before = (step / "process.json").read_text()
                process["stdout_bytes"] = len(data)
                process["stdout_sha256"] = hashlib.sha256(data).hexdigest()
                (step / "process.json").write_text(json.dumps(process))
                return lambda: (undo_out(), (step / "process.json").write_text(before))

            refuse("CTest did not pass", "did not pass its one CTest",
                   lambda: edit_stdout(b"0% tests passed, 1 tests failed out of 1\n"))
            refuse("CTest ran a different count", "did not pass its one CTest",
                   lambda: edit_stdout(passed.replace(b"out of 1", b"out of 2")))
            refuse("JUnit missing", "missing or outside the private root",
                   lambda: (junit.rename(junit.with_suffix(".moved")),
                            lambda: junit.with_suffix(".moved").rename(junit))[1])
            refuse("sampled run in place of the full matrix", "no more checks",
                   lambda: (edit_text(junit, sampled.read_bytes())))
            refuse("failure element", "does not record one passed",
                   lambda: (_synthetic_junit(junit, 52000, extra="<failure message=\"x\"/>"),
                            lambda: _synthetic_junit(junit, 52000))[1])
            refuse("skipped element", "does not record one passed",
                   lambda: (_synthetic_junit(junit, 52000, extra="<skipped/>"),
                            lambda: _synthetic_junit(junit, 52000))[1])
            refuse("two cases", "does not record one passed",
                   lambda: (_synthetic_junit(junit, 52000, count=2),
                            lambda: _synthetic_junit(junit, 52000))[1])
            # the remaining conditions of the marker (plan 09-10, re-check R3 RC-03), each
            # refused after the accepted baseline of the same setup: the real JUnit inside
            # the private root passes
            qualify._verify_full_matrix_step(passed, junit, sampled)
            refuse("case not run", "does not record one passed",
                   lambda: (_synthetic_junit(junit, 52000, status="notrun"),
                            lambda: _synthetic_junit(junit, 52000))[1])
            refuse("check total with failures", "lacks the unit.core.state.import check total",
                   lambda: (_synthetic_junit(junit, 52000, failures=3),
                            lambda: _synthetic_junit(junit, 52000))[1])
            refuse("two check totals", "lacks the unit.core.state.import check total",
                   lambda: (_synthetic_junit(junit, 52000, totals=2),
                            lambda: _synthetic_junit(junit, 52000))[1])
            # a valid original outside the private root, and a symlink inside it to a valid
            # original: only the location and the link condition refuse them
            with tempfile.TemporaryDirectory(prefix="t64-p09-outside.") as outside_dir:
                outside = Path(outside_dir) / "junit.xml"
                _synthetic_junit(outside, 52000)
                self.assertFalse(qualify._under(outside, private))
                with self.assertRaises(qualify.Refusal, msg="JUnit outside the root") as caught:
                    qualify._verify_full_matrix_step(passed, outside, sampled)
                self.assertIn("outside the private root", str(caught.exception))
            link = private / "linked-junit.xml"
            link.symlink_to(junit)
            self.assertTrue(qualify._under(link, private) and link.is_file())
            with self.assertRaises(qualify.Refusal, msg="JUnit symlink") as caught:
                qualify._verify_full_matrix_step(passed, link, sampled)
            self.assertIn("outside the private root", str(caught.exception))
            link.unlink()
            qualify._verify_full_matrix_step(passed, junit, sampled)

    def test_hosted_context_and_api_zip_bound(self) -> None:
        """The API record, ZIP bytes and binding file all name the exact attempt."""
        sha, run, attempt, job = "c" * 40, "123", "1", "gate-linux"
        archive = b"bounded synthetic archive bytes"
        digest = "sha256:" + hashlib.sha256(archive).hexdigest()
        artifact = {"id": 401, "name": f"t64-authored-evidence-{sha}-{run}-{attempt}-{job}",
                    "expired": False, "size_in_bytes": len(archive), "digest": digest,
                    "workflow_run": {"id": 123, "head_sha": sha}}
        binding = {"artifact_id": "401", "commit_sha": sha, "run_id": run, "run_attempt": attempt,
                   "job_name": job, "archive_digest": digest, "archive_bytes": len(archive)}
        kwargs = dict(repo="szTheory/tendies64", sha=sha, run=run, attempt=attempt, job=job)
        self.assertIs(qualify._verify_artifact_download(artifact, binding, archive, **kwargs),
                      artifact)

        def refuse(label: str, needle: str, art=artifact, bind=binding, data=archive) -> None:
            with self.assertRaises(qualify.Refusal, msg=label) as caught:
                qualify._verify_artifact_download(art, bind, data, **kwargs)
            self.assertIn(needle, str(caught.exception), label)
            self.assertIs(qualify._verify_artifact_download(artifact, binding, archive, **kwargs),
                          artifact)

        identity = "API identity differs from the exact attempt"
        refuse("name", identity, art=dict(artifact, name=artifact["name"].replace("-1-", "-2-")))
        refuse("expired", identity, art=dict(artifact, expired=True))
        refuse("size", identity, art=dict(artifact, size_in_bytes=2 * 1024 * 1024))
        refuse("digest format", identity, art=dict(artifact, digest="sha1:abc"))
        refuse("workflow run id", identity,
               art=dict(artifact, workflow_run={"id": 124, "head_sha": sha}))
        refuse("head SHA", identity,
               art=dict(artifact, workflow_run={"id": 123, "head_sha": "d" * 40}))
        refuse("id type", identity, art=dict(artifact, id=True))
        refuse("binding field", "binding differs from its original ZIP",
               bind=dict(binding, run_attempt="2"))
        refuse("binding key set", "binding differs from its original ZIP",
               bind=dict(binding, extra="x"))
        refuse("archive bytes", "length or API digest differs", data=archive + b"x",
               bind=dict(binding, archive_bytes=len(archive) + 1))
        # The hosted context check binds repository, SHA, run, attempt, job and platform.
        projection = _synthetic_projection(job, run=run, attempt=attempt)
        context = dict(repo="szTheory/tendies64", sha=SYNTHETIC_SHA, run=run, attempt=attempt,
                       job=job)
        self.assertIs(qualify._validate_hosted_context(projection, **context), projection)
        for label, changed, needle in (
                ("repository", {"repo": "other/repo"}, "exact repository, SHA, run, attempt"),
                ("SHA", {"sha": "e" * 40}, "exact supplied run context"),
                ("run", {"run": "124"}, "exact supplied run context"),
                ("attempt", {"attempt": "2"}, "exact supplied run context"),
                ("job", {"job": "gate-macos"}, "exact supplied run context")):
            with self.assertRaises(qualify.Refusal, msg=label) as caught:
                qualify._validate_hosted_context(projection, **dict(context, **changed))
            self.assertIn(needle, str(caught.exception), label)
            self.assertIs(qualify._validate_hosted_context(projection, **context), projection)
        swapped = copy.deepcopy(projection)
        swapped["platform"] = "macos"
        with self.assertRaises(qualify.Refusal) as caught:
            qualify._validate_hosted_context(swapped, **context)
        self.assertIn("platform does not match the exact workflow job", str(caught.exception))
        self.assertIs(qualify._validate_hosted_context(projection, **context), projection)

    def test_hosted_record_rejects_entry_smoke_or_missing_platform(self) -> None:
        """A hosted record must be complete hosted evidence for both platforms."""
        sha = "c" * 40
        base = {
            "schema": "t64.phase09-hosted-collection", "schema_version": 1,
            "evidence_mode": "hosted-gate", "status": "complete", "rehearsal": False,
            "repo": "szTheory/tendies64", "sha": sha, "run": "123", "attempt": "1",
            "jobs": ["gate-linux", "gate-macos"],
            "source_snapshot": {"absent_pending": []}, "excluded_owner_metadata": [],
            "native_record_path": "/private/native-record.json",
            "native_record_sha256": _digest("native"),
            "archive_bindings": [{}, {}],
            "collection_path": "/private/collection", "downloads_path": "/private/downloads",
            "combined_path": "/private/combined", "pii_input_path": "/private/pii-upload-layout",
            "collector_command_path": "/private/collector-command",
            "public_output_path": "/private/public",
        }
        kwargs = dict(repo="szTheory/tendies64", sha=sha, run="123", attempt="1")
        self.assertIs(qualify._validate_hosted_record_header(base, **kwargs), base)

        def refuse(label: str, needle: str, value: dict, **more) -> None:
            with self.assertRaises(qualify.Refusal, msg=label) as caught:
                qualify._validate_hosted_record_header(value, **dict(kwargs, **more))
            self.assertIn(needle, str(caught.exception), label)
            self.assertIs(qualify._validate_hosted_record_header(base, **kwargs), base)

        incomplete = "missing exact context, platforms, or private originals"
        refuse("entry smoke", incomplete, dict(base, evidence_mode="entry-path-validation"))
        refuse("one platform", incomplete, dict(base, jobs=["gate-linux"]))
        refuse("status", incomplete, dict(base, status="partial"))
        refuse("wrong SHA", incomplete, dict(base, sha="d" * 40))
        refuse("wrong run", incomplete, dict(base), run="124")
        refuse("missing path", incomplete, {k: v for k, v in base.items() if k != "pii_input_path"})
        refuse("native binding", incomplete, dict(base, native_record_sha256="short"))
        refuse("one binding", incomplete, dict(base, archive_bindings=[{}]))
        pending = dict(base, source_snapshot={"absent_pending": ["scripts/k5-mutants.py"]})
        refuse("pending without rehearsal", "rehearsal", pending)
        rehearsal_record = dict(pending, rehearsal=True)
        self.assertIs(qualify._validate_hosted_record_header(
            rehearsal_record, rehearsal=True, **kwargs), rehearsal_record)
        refuse("final record passed as rehearsal", "rehearsal", dict(base), rehearsal=True)

    def test_rehearsal_flag_and_pending_sources(self) -> None:
        """The final tuple is data; pending files gate final evidence, not rehearsal."""
        literal = (
            "CMakeLists.txt", "core", "runner", "tools/manifest", "tools/rights", "fixtures",
            "scripts/check-phase09-cases.py", "scripts/check-rsp-no-hle.py",
            "scripts/check-test-inventory.sh", "scripts/check-ci-yml.sh",
            "scripts/rights-scan.sh", "scripts/pii-scan.sh", "scripts/check-provenance.sh",
            "scripts/check-claims.sh", "scripts/gate.sh", "scripts/list-membership-sites.py",
            "docs/spec/profile-membership-sites.txt", "scripts/qualify-phase09.py",
            "scripts/tests/test_phase09_qualification.py", "scripts/tests/test_rsp_no_hle.py",
            "docs/spec/phase09-cases.json", ".github/workflows/ci.yml",
            "scripts/build-phase09-admit-fixture.sh", "scripts/build-pad-fixture.sh",
            "scripts/collect-boot-evidence.sh", "scripts/qualify-rdp-vi.py",
            "scripts/qualify-audio.py", "scripts/check-audio-cases.py",
            "scripts/build-boot-fixtures.sh",
            "scripts/build-save-fixtures.sh", "scripts/build-replay-fixture.sh",
            "scripts/check-state-field-use.py", "scripts/k5-mutants.py",
            "docs/spec/state-field-rules.txt", "docs/spec/state-mutants.txt",
        )
        self.assertEqual(qualify.SOURCE_PATHS + tuple(qualify.PENDING_SOURCE_PATHS), literal)
        self.assertEqual(qualify.PENDING_SOURCE_PATHS, {
            "scripts/build-save-fixtures.sh": "09-04",
            "scripts/build-replay-fixture.sh": "09-07",
            "scripts/check-state-field-use.py": "09-09",
            "scripts/k5-mutants.py": "09-06",
            "docs/spec/state-field-rules.txt": "09-09.1",
            "docs/spec/state-mutants.txt": "09-09.1",
        })
        tracked = subprocess.run(["git", "ls-files", "--", *qualify.SOURCE_PATHS], cwd=ROOT,
                                 capture_output=True, text=True, check=True).stdout.split()
        for relative in qualify.SOURCE_PATHS:
            self.assertTrue(any(item == relative or item.startswith(relative + "/")
                                for item in tracked), f"{relative} is not tracked")
        head = subprocess.run(["git", "rev-parse", "HEAD"], cwd=ROOT, capture_output=True,
                              text=True, check=True).stdout.strip()
        snapshot = qualify._source_snapshot(head, require_clean=False)
        present = [name for name in qualify.PENDING_SOURCE_PATHS if (ROOT / name).exists()]
        self.assertEqual(snapshot["absent_pending"],
                         sorted(set(qualify.PENDING_SOURCE_PATHS) - set(present)))
        self.assertIsInstance(snapshot["absent_pending"], list)
        # The gate: absent pending files refuse final evidence, a rehearsal passes.
        with self.assertRaises(qualify.Refusal) as caught:
            qualify._rehearsal_gate(["scripts/k5-mutants.py"], False)
        self.assertIn("pending source paths are absent", str(caught.exception))
        self.assertIn("rehearsal and not final evidence",
                      qualify._rehearsal_gate(["scripts/k5-mutants.py"], True))
        self.assertIsNone(qualify._rehearsal_gate([], False))
        # --rehearsal belongs to three modes only.
        for mode in (["--scan-pii", "--job", "local", "--out", "x"],
                     ["--emit-hosted", "--job", "local", "--build", "x", "--suite", "hosted",
                      "--artifact-prefix", "p", "--out", "o"],
                     ["--verify-record", "x", "--build", "b", "--last-test", "l", "--junit", "j"]):
            result = self._run_qualifier(*mode, "--rehearsal")
            self.assertEqual(result.returncode, 2, mode)
            self.assertIn("--rehearsal is only valid with", result.stderr, mode)
        accepted = self._run_qualifier("--verify-evidence", "--rehearsal")
        self.assertEqual(accepted.returncode, 2)
        self.assertNotIn("--rehearsal is only valid with", accepted.stderr)

    def test_final_evidence_cli_dispatch(self) -> None:
        """Every mode reaches its final entry through main, not only through helpers."""
        calls: list[tuple] = []
        ctx = ["--repo", "szTheory/tendies64", "--sha", "c" * 40, "--run", "123",
               "--attempt", "1"]

        def run_main(*arguments: str) -> tuple[int, str]:
            import io
            from contextlib import redirect_stderr, redirect_stdout
            out, err = io.StringIO(), io.StringIO()
            with mock.patch.object(sys, "argv", ["qualify-phase09.py", *arguments]), \
                    redirect_stdout(out), redirect_stderr(err):
                try:
                    code = qualify.main()
                except SystemExit as exit_:
                    code = int(exit_.code)
            return code, out.getvalue() + err.getvalue()

        def native(sha, out, *, rehearsal=False):
            calls.append(("native", sha, str(out), rehearsal))
            return Path("/private/native-record.json")

        def collect(repo, sha, run, attempt, native_path, out, *, rehearsal=False):
            calls.append(("collect", repo, sha, run, attempt, str(native_path), str(out), rehearsal))
            return Path("/private/hosted-record.json")

        def verify(path, *, repo, sha, run, attempt, native_path, rehearsal=False):
            calls.append(("verify", str(path), repo, sha, run, attempt, str(native_path), rehearsal))
            return {}

        with mock.patch.object(qualify, "_native_qualify", native), \
                mock.patch.object(qualify, "_collect_hosted", collect), \
                mock.patch.object(qualify, "_verify_hosted_record", verify):
            code, text = run_main("--native", "--sha", "c" * 40, "--out", "o", "--rehearsal")
            self.assertEqual(code, 0, text)
            self.assertIn("native qualification passed", text)
            self.assertIn("rehearsal", text)
            code, text = run_main("--collect-hosted", *ctx, "--native-record", "n.json",
                                  "--out", "p")
            self.assertEqual(code, 0, text)
            self.assertIn("exact hosted artifacts collected", text)
            code, text = run_main("--verify-evidence", *ctx, "--native-record", "n.json",
                                  "--hosted-record", "h.json", "--rehearsal")
            self.assertEqual(code, 0, text)
            self.assertIn("complete native, ASan, GCC13, and both hosted platform records verified",
                          text)
            self.assertIn("rehearsal and not final evidence", text)
            code, text = run_main("--verify-evidence", *ctx, "--native-record", "n.json",
                                  "--hosted-record", "h.json")
            self.assertEqual(code, 0, text)
            self.assertNotIn("not final evidence", text)
        self.assertEqual([call[0] for call in calls], ["native", "collect", "verify", "verify"])
        self.assertEqual(calls[0], ("native", "c" * 40, "o", True))
        self.assertEqual(calls[1][-1], False)
        self.assertEqual(calls[2][-1], True)
        self.assertEqual(calls[3][-1], False)
        # Missing context is a usage error, never a success.
        for label, arguments, needle in (
                ("native without out", ["--native", "--sha", "c" * 40], "--native requires"),
                ("collect without native record",
                 ["--collect-hosted", *ctx, "--out", "p"], "--collect-hosted requires"),
                ("verify without hosted record",
                 ["--verify-evidence", *ctx, "--native-record", "n.json"],
                 "--verify-evidence requires"),
                ("verify without context", ["--verify-evidence"], "--verify-evidence requires")):
            code, text = run_main(*arguments)
            self.assertEqual(code, 2, label)
            self.assertIn(needle, text, label)
        # With real missing records the final mode refuses with its own message.
        result = self._run_qualifier("--verify-evidence", *ctx, "--native-record",
                                     str(ROOT / "missing-native.json"), "--hosted-record",
                                     str(ROOT / "missing-hosted.json"))
        self.assertEqual(result.returncode, 1)
        self.assertIn("hosted record is outside the private qualification tree", result.stderr)


    # ---- the first real hosted pair -------------------------------------------

    PAIR_FILE = ROOT / "docs/evidence/phase09-first-hosted-pair.json"

    def _real_pair(self) -> dict:
        pair = json.loads(self.PAIR_FILE.read_text(encoding="utf-8"))
        self.assertEqual(pair["schema"], "t64.phase09-first-hosted-pair")
        self.assertEqual(pair["status"], "rehearsal")
        self.assertEqual(set(pair["manifests"]), {"gate-linux", "gate-macos"})
        return pair

    @staticmethod
    def _real_rows(pair: dict) -> tuple:
        """The authored rows the pair was made against (later plans append rows only)."""
        return tuple({key: value for key, value in row.items()
                      if key not in ("guest_tick", "state_digest")}
                     for row in pair["manifests"]["gate-linux"]["rows"])

    @staticmethod
    def _real_context(pair: dict, job: str) -> dict:
        return {"job": job, "sha": pair["sha"], "run": pair["run"], "attempt": pair["attempt"]}

    def test_real_pair_accepted_and_context_bound(self) -> None:
        """The two committed public records are accepted only with their own context."""
        pair = self._real_pair()
        rows = self._real_rows(pair)
        self.assertEqual(rows, qualify.HOSTED_ROWS[:len(rows)])
        # The recorded state digests belong to source revision 2db1be4d only (plan
        # 09-10 widened the composite family stream, re-check R1 RC-04): the rows
        # the comparison reads carry neither the digest nor the guest tick, and the
        # evidence text states the scope.
        for row in rows:
            self.assertNotIn("state_digest", row)
            self.assertNotIn("guest_tick", row)
        spec = (ROOT / "docs/spec/si-pif-controller.md").read_text(encoding="utf-8")
        self.assertIn("Scope of the recorded state digests.", spec)
        self.assertIn("valid for source revision `2db1be4d`", spec)
        self.assertIn("superseded by the pair of plan 09-11", spec)
        linux, macos = pair["manifests"]["gate-linux"], pair["manifests"]["gate-macos"]
        with tempfile.TemporaryDirectory(prefix="t64-p09-real.") as tmp:
            root = Path(tmp)
            directories = {job: _write_public(root / job, pair["manifests"][job])
                           for job in pair["manifests"]}
            for job, directory in directories.items():
                self.assertEqual(qualify.scan_public_members(
                    directory, self._real_context(pair, job), rows=rows), pair["manifests"][job])

            def refuse(label: str, where: str, **changes) -> None:
                context = dict(self._real_context(pair, where), **changes)
                with self.assertRaises(qualify.Refusal, msg=label) as caught:
                    qualify.scan_public_members(directories[where], context, rows=rows)
                self.assertIn("exact supplied run context", str(caught.exception), label)
                self.assertEqual(qualify.scan_public_members(
                    directories[where], self._real_context(pair, where), rows=rows),
                    pair["manifests"][where])

            for job in directories:
                refuse(f"{job} SHA", job, sha="e" * 40)
                refuse(f"{job} run", job, run=str(int(pair["run"]) + 1))
                refuse(f"{job} attempt", job, attempt=str(int(pair["attempt"]) + 1))
            refuse("job", "gate-linux", job="gate-macos")
            # The two platforms swapped: each directory holds the other platform's record.
            swapped = {"gate-linux": _write_public(root / "swap-linux", macos),
                       "gate-macos": _write_public(root / "swap-macos", linux)}
            for job, directory in swapped.items():
                with self.assertRaises(qualify.Refusal, msg=f"swapped {job}"):
                    qualify.scan_public_members(directory, self._real_context(pair, job),
                                                rows=rows)
        qualify.compare_hosted_pair(pair["manifests"])
        # A copied record cannot stand in for the second platform: the real build
        # identities and binary hashes differ.
        for key in ("core_build_id", "runner_build_id", "real_runner_sha256", "supervisor_sha256",
                    "checker_sha256", "test_binary_sha256", "core_library_sha256"):
            self.assertNotEqual(linux["producer"][key], macos["producer"][key], key)
        self.assertEqual(linux["platform"], "linux")
        self.assertEqual(macos["platform"], "macos")
        self.assertEqual(linux["source_revision"], pair["sha"])
        self.assertEqual(macos["source_revision"], pair["sha"])
        for job in pair["artifacts"]:
            artifact = pair["artifacts"][job]
            self.assertRegex(artifact["archive_digest"], r"^sha256:[0-9a-f]{64}$")
            self.assertGreater(artifact["archive_bytes"], 0)

    @staticmethod
    def _compared_leaves(manifest: dict):
        """(path, getter-path tokens) of every scalar the pair comparison reads."""
        def walk(value, tokens):
            if isinstance(value, dict):
                for key in sorted(value):
                    yield from walk(value[key], tokens + [key])
            elif isinstance(value, list):
                for index, item in enumerate(value):
                    yield from walk(item, tokens + [index])
            else:
                yield tokens
        compared = {key: manifest[key] for key in (
            "schema", "schema_version", "evidence_mode", "workflow_sha", "source_revision",
            "run_id", "run_attempt", "rows", "timing", "inventory")}
        compared["execution"] = {key: manifest["execution"][key]
                                 for key in ("return_code", "status", "timed_out")}
        yield from walk(compared, [])

    @staticmethod
    def _token_path(tokens: list) -> str:
        text = ""
        for token in tokens:
            text += f"[{token}]" if isinstance(token, int) else (f".{token}" if text else token)
        return text

    def test_real_pair_invariant_mutations(self) -> None:
        """Every compared field of the real pair, changed on one side only, is refused."""
        pair = self._real_pair()
        accepted = pair["manifests"]
        qualify.compare_hosted_pair(accepted)
        leaves = list(self._compared_leaves(accepted["gate-macos"]))
        self.assertGreater(len(leaves), 60)
        names = {self._token_path(tokens) for tokens in leaves}
        for needed in ("rows[0].log_sha256", "rows[3].state_digest", "rows[1].guest_tick",
                       "timing.poll_starts[0]", "timing.poll_starts[3]", "timing.completion_tick",
                       "evidence_mode", "source_revision", "run_id", "run_attempt",
                       "execution.status", "inventory.case_count"):
            self.assertIn(needed, names)

        def changed(value):
            if isinstance(value, bool):
                return not value
            if isinstance(value, int):
                return value + 1
            if value is None:
                return "changed"
            if isinstance(value, str) and re.fullmatch(r"[0-9a-f]+", value):
                return value[:-1] + ("0" if value[-1] != "0" else "1")
            return value + "x"

        for side in ("gate-linux", "gate-macos"):
            for tokens in leaves:
                pair_copy = copy.deepcopy(accepted)
                target = pair_copy[side]
                for token in tokens[:-1]:
                    target = target[token]
                target[tokens[-1]] = changed(target[tokens[-1]])
                path = self._token_path(tokens)
                with self.assertRaises(qualify.Refusal, msg=(side, path)) as caught:
                    qualify.compare_hosted_pair(pair_copy)
                self.assertIn(f"disagree on {path}", str(caught.exception), (side, path))
        # A row missing on one side is a length difference of the rows.
        short = copy.deepcopy(accepted)
        short["gate-macos"]["rows"].pop()
        with self.assertRaises(qualify.Refusal) as caught:
            qualify.compare_hosted_pair(short)
        self.assertIn("disagree on rows (length)", str(caught.exception))
        qualify.compare_hosted_pair(accepted)

    def test_real_pair_public_scan_mutations(self) -> None:
        """The strict public scan refuses every extra, private or unsafe member."""
        pair = self._real_pair()
        rows = self._real_rows(pair)
        job = "gate-macos"
        context = self._real_context(pair, job)
        manifest_bytes = (json.dumps(pair["manifests"][job], sort_keys=True,
                                     separators=(",", ":")) + "\n").encode()
        with tempfile.TemporaryDirectory(prefix="t64-p09-real-scan.") as tmp:
            root = Path(tmp)
            baseline = _write_public(root / "baseline", pair["manifests"][job])
            self.assertEqual(qualify.scan_public_members(baseline, context, rows=rows),
                             pair["manifests"][job])

            def fresh(name: str, data: bytes | None = None) -> Path:
                directory = root / name
                directory.mkdir()
                (directory / "manifest.json").write_bytes(manifest_bytes if data is None else data)
                return directory

            def refuse(label: str, directory: Path, needle: str) -> None:
                with self.assertRaises(qualify.Refusal, msg=label) as caught:
                    qualify.scan_public_members(directory, context, rows=rows)
                self.assertIn(needle, str(caught.exception), label)
                self.assertEqual(qualify.scan_public_members(baseline, context, rows=rows),
                                 pair["manifests"][job])

            extra = fresh("extra")
            (extra / "notes.txt").write_text("x", encoding="utf-8")
            refuse("extra member", extra, "unexpected member")
            private = fresh("private")
            (private / "state.sta").write_bytes(b"private")
            refuse("private suffix", private, "private-suffix member")
            linked = fresh("linked")
            (linked / "alias.json").symlink_to(linked / "manifest.json")
            refuse("symlink", linked, "symlink")
            nested = fresh("nested")
            (nested / "inner").mkdir()
            refuse("nested directory", nested, "nested directory")
            refuse("state magic", fresh("magic", b"T64STATE" + manifest_bytes),
                   "state container magic")
            home = "/" + "Users" + "/" + "someone" + "/run"
            polluted = json.loads(manifest_bytes)
            polluted["where"] = home
            refuse("local path", fresh("path", json.dumps(polluted).encode()), "local path")
            refuse("oversize", fresh("oversize", manifest_bytes + b" " * (17 * 1024)),
                   "bounded size")

    def _inventory(self) -> dict:
        return json.loads(INVENTORY.read_text(encoding="utf-8"))

    def _write(self, directory: Path, value: object) -> Path:
        path = directory / "inventory.json"
        path.write_text(json.dumps(value), encoding="utf-8")
        return path

    def test_zero_case_inventory_refused(self) -> None:
        """An inventory with no suites, no cases or no binaries is refused."""
        summary = qualify.validate_case_inventory(INVENTORY)
        # Later plans add suites as data rows; the summary must count exactly
        # the suites of the committed inventory and keep the two original ones.
        suites = self._inventory()["suites"]
        self.assertEqual(summary["suites"], len(suites))
        self.assertTrue({"identity", "mechanism"} <= set(suites))
        self.assertGreater(summary["cases"], 0)
        with tempfile.TemporaryDirectory(prefix="t64-p09-inv.") as tmp:
            directory = Path(tmp)
            base = self._inventory()
            zero_suites = dict(base, suites={})
            with self.assertRaises(qualify.Refusal) as caught:
                qualify.validate_case_inventory(self._write(directory, zero_suites))
            self.assertIn("zero suites", str(caught.exception))
            no_binaries = json.loads(json.dumps(base))
            no_binaries["suites"]["identity"]["binaries"] = []
            with self.assertRaises(qualify.Refusal) as caught:
                qualify.validate_case_inventory(self._write(directory, no_binaries))
            self.assertIn("binaries", str(caught.exception))
            all_empty = json.loads(json.dumps(base))
            for suite in all_empty["suites"].values():
                for binary in suite["binaries"]:
                    binary["cases"] = []
            with self.assertRaises(qualify.Refusal) as caught:
                qualify.validate_case_inventory(self._write(directory, all_empty))
            self.assertIn("cases", str(caught.exception))
            # The committed inventory is still accepted in the same setup.
            self.assertEqual(qualify.validate_case_inventory(INVENTORY), summary)

    def test_inventory_shape_refused(self) -> None:
        """Each malformed shape is refused with its own message."""
        self.assertGreater(qualify.validate_case_inventory(INVENTORY)["cases"], 0)

        def mutate(change) -> dict:
            value = json.loads(json.dumps(self._inventory()))
            change(value)
            return value

        cases = (
            ("wrong schema id", lambda v: v.__setitem__("schema", "t64.audio-case-inventory"),
             "schema"),
            ("wrong version", lambda v: v.__setitem__("schema_version", 2), "schema"),
            ("empty ctest list", lambda v: v["suites"]["identity"].__setitem__("ctest", []),
             "ctest"),
            ("empty cases list",
             lambda v: v["suites"]["identity"]["binaries"][0].__setitem__("cases", []),
             "cases"),
            ("duplicate case",
             lambda v: v["suites"]["identity"]["binaries"][0]["cases"].append(
                 v["suites"]["identity"]["binaries"][0]["cases"][0]),
             "duplicate"),
            ("duplicate ctest name",
             lambda v: v["suites"]["identity"]["ctest"].append(
                 v["suites"]["identity"]["ctest"][0]),
             "duplicate"),
            ("unsafe binary path",
             lambda v: v["suites"]["identity"]["binaries"][0].__setitem__(
                 "path", "../core/test_si_profile"),
             "path"),
            ("absolute binary path",
             lambda v: v["suites"]["identity"]["binaries"][0].__setitem__(
                 "path", "/core/test_si_profile"),
             "path"),
            ("suite is not an object", lambda v: v["suites"].__setitem__("identity", []),
             "suite"),
            ("non-string case",
             lambda v: v["suites"]["identity"]["binaries"][0]["cases"].append(7),
             "cases"),
        )
        with tempfile.TemporaryDirectory(prefix="t64-p09-inv.") as tmp:
            directory = Path(tmp)
            for label, change, needle in cases:
                path = self._write(directory, mutate(change))
                with self.assertRaises(qualify.Refusal, msg=label) as caught:
                    qualify.validate_case_inventory(path)
                self.assertIn(needle, str(caught.exception), label)
            # Not JSON at all is also a refusal, never an exception of another type.
            bad = directory / "inventory.json"
            bad.write_text("{not json", encoding="utf-8")
            with self.assertRaises(qualify.Refusal):
                qualify.validate_case_inventory(bad)

    # ---- public member allowlist -------------------------------------------

    MANIFEST = json.dumps({"schema": "t64.phase09-qualification",
                           "schema_version": 1}).encode("utf-8")

    def _public_dir(self, root: Path, name: str, manifest: bytes | None = None) -> Path:
        directory = root / name
        directory.mkdir()
        (directory / "manifest.json").write_bytes(
            self.MANIFEST if manifest is None else manifest)
        return directory

    def test_public_members_exact_allowlist(self) -> None:
        """Exactly one regular manifest.json is accepted; anything else is not."""
        with tempfile.TemporaryDirectory(prefix="t64-p09-pub.") as tmp:
            root = Path(tmp)
            accepted = self._public_dir(root, "accepted")
            value = qualify.scan_public_members(accepted)
            self.assertEqual(value["schema"], "t64.phase09-qualification")
            extra = self._public_dir(root, "extra")
            (extra / "notes.txt").write_text("x", encoding="utf-8")
            with self.assertRaises(qualify.Refusal) as caught:
                qualify.scan_public_members(extra)
            self.assertIn("unexpected member", str(caught.exception))
            missing = root / "missing"
            missing.mkdir()
            with self.assertRaises(qualify.Refusal) as caught:
                qualify.scan_public_members(missing)
            self.assertIn("no manifest.json", str(caught.exception))
            renamed = root / "renamed"
            renamed.mkdir()
            (renamed / "other.json").write_bytes(self.MANIFEST)
            with self.assertRaises(qualify.Refusal) as caught:
                qualify.scan_public_members(renamed)
            self.assertIn("unexpected member", str(caught.exception))
            absent = root / "absent"
            with self.assertRaises(qualify.Refusal) as caught:
                qualify.scan_public_members(absent)
            self.assertIn("absent or unsafe", str(caught.exception))
            # The baseline is still accepted after the refusals.
            self.assertEqual(qualify.scan_public_members(accepted), value)

    def test_public_member_private_suffix_refused(self) -> None:
        with tempfile.TemporaryDirectory(prefix="t64-p09-pub.") as tmp:
            root = Path(tmp)
            baseline = self._public_dir(root, "baseline")
            self.assertEqual(qualify.scan_public_members(baseline)["schema_version"], 1)
            for index, name in enumerate(("x.sta", "y.rpl", "z.sav", "e.eep", "s.sra",
                                          "r.z64", "UPPER.STA")):
                directory = self._public_dir(root, f"case{index}")
                (directory / name).write_bytes(b"private")
                with self.assertRaises(qualify.Refusal, msg=name) as caught:
                    qualify.scan_public_members(directory)
                self.assertIn("private-suffix member", str(caught.exception), name)

    def test_public_member_state_magic_refused(self) -> None:
        with tempfile.TemporaryDirectory(prefix="t64-p09-pub.") as tmp:
            root = Path(tmp)
            baseline = self._public_dir(root, "baseline")
            self.assertEqual(qualify.scan_public_members(baseline)["schema_version"], 1)
            magic = self._public_dir(root, "magic", b"T64STATE" + self.MANIFEST)
            with self.assertRaises(qualify.Refusal) as caught:
                qualify.scan_public_members(magic)
            self.assertIn("state container magic", str(caught.exception))
            # Local paths and personal identifiers are built at run time so no
            # literal of either shape is committed in this file.
            home = "/" + "Users" + "/" + "someone" + "/run"
            path_manifest = json.dumps({"schema": "t64.phase09-qualification",
                                        "where": home}).encode("utf-8")
            pathdir = self._public_dir(root, "path", path_manifest)
            with self.assertRaises(qualify.Refusal) as caught:
                qualify.scan_public_members(pathdir)
            self.assertIn("local path", str(caught.exception))
            address = "someone" + "@" + "example" + "." + "org"
            email_manifest = json.dumps({"schema": "t64.phase09-qualification",
                                         "who": address}).encode("utf-8")
            emaildir = self._public_dir(root, "email", email_manifest)
            with self.assertRaises(qualify.Refusal) as caught:
                qualify.scan_public_members(emaildir)
            self.assertIn("personal identifier", str(caught.exception))
            oversize = self._public_dir(root, "oversize", b"{" + b" " * (17 * 1024) + b"}")
            with self.assertRaises(qualify.Refusal) as caught:
                qualify.scan_public_members(oversize)
            self.assertIn("bounded", str(caught.exception))

    def test_public_member_symlink_or_nested_refused(self) -> None:
        with tempfile.TemporaryDirectory(prefix="t64-p09-pub.") as tmp:
            root = Path(tmp)
            baseline = self._public_dir(root, "baseline")
            self.assertEqual(qualify.scan_public_members(baseline)["schema_version"], 1)
            nested = self._public_dir(root, "nested")
            (nested / "sub").mkdir()
            with self.assertRaises(qualify.Refusal) as caught:
                qualify.scan_public_members(nested)
            self.assertIn("nested directory", str(caught.exception))
            linked = root / "linked"
            linked.mkdir()
            target = root / "elsewhere.json"
            target.write_bytes(self.MANIFEST)
            (linked / "manifest.json").symlink_to(target)
            with self.assertRaises(qualify.Refusal) as caught:
                qualify.scan_public_members(linked)
            self.assertIn("symlink", str(caught.exception))
            link_dir = root / "link-dir"
            link_dir.symlink_to(baseline)
            with self.assertRaises(qualify.Refusal) as caught:
                qualify.scan_public_members(link_dir)
            self.assertIn("absent or unsafe", str(caught.exception))

    # ---- bound sources and names -------------------------------------------

    def test_source_paths_exist_and_cover_guards(self) -> None:
        paths = qualify.SOURCE_PATHS
        self.assertEqual(len(paths), len(set(paths)), "duplicate source path")
        for guard in ("scripts/qualify-rdp-vi.py", "scripts/collect-boot-evidence.sh",
                      "scripts/qualify-audio.py", "scripts/check-audio-cases.py",
                      "scripts/build-boot-fixtures.sh", "scripts/build-pad-fixture.sh",
                      "scripts/build-phase09-admit-fixture.sh",
                      "scripts/check-rsp-no-hle.py", "scripts/check-test-inventory.sh",
                      "scripts/check-ci-yml.sh", "scripts/rights-scan.sh",
                      "scripts/pii-scan.sh", "scripts/check-provenance.sh",
                      "scripts/check-claims.sh", "scripts/gate.sh",
                      "scripts/check-phase09-cases.py", "scripts/qualify-phase09.py",
                      "scripts/tests/test_phase09_qualification.py",
                      "scripts/list-membership-sites.py",
                      "docs/spec/profile-membership-sites.txt",
                      "docs/spec/phase09-cases.json", ".github/workflows/ci.yml",
                      "core", "runner", "tools/rights", "tools/manifest", "fixtures"):
            self.assertIn(guard, paths)
        # The runner build identity covers every runner file t64-runner-real
        # compiles or includes (L4 IN-03), with the control that an omitted
        # header is found.
        cmake_text = (ROOT / "runner/CMakeLists.txt").read_text(encoding="utf-8")
        self.assertEqual(runner_build_input_gaps(cmake_text), [])
        for omitted in ("t64_verified_input.h", "t64_input.c", "t64_real_result.h"):
            entry = "  ${CMAKE_CURRENT_SOURCE_DIR}/" + omitted + "\n"
            self.assertIn(entry, cmake_text)
            self.assertEqual(runner_build_input_gaps(cmake_text.replace(entry, "", 1)),
                             [omitted])
        # Plan 17-27: the conditional Phase 17 append is read too, so dropping a
        # header from it is still reported as a gap.
        phase17_entry = "    ${CMAKE_CURRENT_SOURCE_DIR}/t64_phase17_observe.h\n"
        self.assertIn(phase17_entry, cmake_text)
        self.assertEqual(
            runner_build_input_gaps(cmake_text.replace(phase17_entry, "", 1)),
            ["t64_phase17_observe.h"],
        )
        in_git = subprocess.run(["git", "rev-parse", "--is-inside-work-tree"], cwd=ROOT,
                                capture_output=True, text=True, check=False)
        for relative in paths:
            self.assertFalse(Path(relative).is_absolute() or ".." in Path(relative).parts,
                             relative)
            self.assertTrue((ROOT / relative).exists(), f"{relative} is missing")
            if in_git.returncode == 0:
                tracked = subprocess.run(["git", "ls-files", "--", relative], cwd=ROOT,
                                         capture_output=True, text=True, check=False)
                self.assertTrue(tracked.stdout.strip(), f"{relative} is not tracked in git")

    def test_no_undefined_global_names(self) -> None:
        for relative in ("scripts/qualify-phase09.py", "scripts/check-phase09-cases.py",
                         "scripts/tests/test_phase09_qualification.py"):
            self.assertEqual(_undefined_global_names(ROOT / relative), {},
                             f"{relative} loads names it never defines")

    def test_case_checker_selftest_and_mismatch(self) -> None:
        Phase09CaseChecker().check(self)

    def test_f2_identity_pins(self) -> None:
        """The F2 identity table agrees with every independent carrier (D-06, D-43)."""
        self.assertEqual(tuple(F2_PINS), F2_PIN_KEYS)
        baseline = f2_identity_problems(F2_PINS)
        self.assertEqual(baseline, [], "\n".join(baseline))

        def flip(value: str) -> str:
            return ("0" if value[0] != "0" else "1") + value[1:]

        def refused(label: str, mutate) -> None:
            pins = copy.deepcopy(F2_PINS)
            mutate(pins)
            problems = f2_identity_problems(pins)
            self.assertTrue(any(line.startswith(label + ":") for line in problems),
                            f"the {label} control was not refused: {problems}")
            # The accepted baseline of the same setup still holds after each refusal.
            self.assertEqual(f2_identity_problems(F2_PINS), [])

        def first(table: dict) -> str:
            return sorted(table)[0]

        def mutate_profile_hash(pins: dict) -> None:
            key = first(pins["profile_sha256"])
            pins["profile_sha256"][key] = flip(pins["profile_sha256"][key])

        def mutate_fixture_hash(pins: dict) -> None:
            key = first(pins["fixtures"])
            pins["fixtures"][key]["sha256"] = flip(pins["fixtures"][key]["sha256"])

        def drop_fixture(pins: dict) -> None:
            del pins["fixtures"][first(pins["fixtures"])]

        def add_fixture(pins: dict) -> None:
            pins["fixtures"]["phase09-added-row"] = dict(pins["fixtures"][first(pins["fixtures"])])

        def mutate_transcript(pins: dict) -> None:
            key = first(pins["transcripts"])
            pins["transcripts"][key]["sha256"] = flip(pins["transcripts"][key]["sha256"])

        def mutate_pad_input(pins: dict) -> None:
            key = "pad-baseline"
            pins["inputs"][key]["sha256"] = flip(pins["inputs"][key]["sha256"])

        def mutate_replay_input(pins: dict) -> None:
            key = "replay-mix"
            pins["inputs"][key]["sha256"] = flip(pins["inputs"][key]["sha256"])

        def mutate_golden(pins: dict) -> None:
            pins["replay_golden"]["sha256"] = flip(pins["replay_golden"]["sha256"])

        def mutate_oracle(pins: dict) -> None:
            key = first(pins["oracle_sha256"])
            pins["oracle_sha256"][key] = flip(pins["oracle_sha256"][key])

        def mutate_inventory(pins: dict) -> None:
            pins["inventory_sha256"] = flip(pins["inventory_sha256"])

        def drop_id(pins: dict) -> None:
            pins["profile_ids"] = pins["profile_ids"][:-1]

        def change_length(pins: dict) -> None:
            lengths = list(pins["id_lengths"])
            lengths[3] -= 1
            pins["id_lengths"] = tuple(lengths)

        def unlisted_counted_name(pins: dict) -> None:
            # Registered in PHASE09_TESTS, listed by no inventory suite.
            pins["claim_counted"][7] = [
                "repo.sched-k5-anchors" if name == "unit.core.sched.ledger" else name
                for name in pins["claim_counted"][7]]

        refused("profile_sha256", mutate_profile_hash)
        refused("fixtures", mutate_fixture_hash)
        refused("fixtures", drop_fixture)
        refused("fixtures", add_fixture)
        refused("transcripts", mutate_transcript)
        refused("inputs", mutate_pad_input)
        refused("inputs", mutate_replay_input)
        refused("replay_golden", mutate_golden)
        refused("oracle_sha256", mutate_oracle)
        refused("inventory_sha256", mutate_inventory)
        refused("profile_ids", drop_id)
        refused("id_lengths", change_length)
        refused("claim_counted", unlisted_counted_name)

    def test_claims_final_blocks(self) -> None:
        """docs/claims/phase09.md holds exactly the ten pinned claim blocks (K11, T-09-85)."""
        text = (ROOT / "docs/claims/phase09.md").read_text(encoding="utf-8")
        baseline = claims_final_problems(text, F2_PINS)
        self.assertEqual(baseline, [], "\n".join(baseline))

        def refused(label: str, needle: str, mutated: str, pins: dict | None = None) -> None:
            problems = claims_final_problems(mutated, pins if pins is not None else F2_PINS)
            self.assertTrue(any(needle in line for line in problems),
                            f"the {label} control was not refused with '{needle}': {problems}")
            # The accepted baseline of the same setup still holds after each refusal.
            self.assertEqual(claims_final_problems(text, F2_PINS), [])

        blocks, _ = claim_blocks(text)
        not_claimed = blocks[0][0]["not_claimed"]
        refused("reserved word", "reserved word 'accurate'",
                claim_with(text, 1, not_claimed=not_claimed + ", accurate timing"))
        statement = blocks[1][0]["statement"]
        refused("statement byte", "statement differs from the template rendering",
                claim_with(text, 2, statement=statement[:40] + "X" + statement[41:]))
        refused("duplicated pair", "pair is duplicated",
                claim_with(text, 3, profile_id=blocks[1][0]["profile_id"]))
        refused("tier smoke", "tier smoke is outside the pinned tiers",
                claim_with(text, 4, tier="smoke"))
        refused("pass differs from total", "pass 0 differs from total 1",
                claim_with(text, 1, **{"pass": 0}))
        refused("total differs from counted", "total 2 differs from the counted list length 1",
                claim_with(text, 1, **{"pass": 2, "total": 2}))
        moved = copy.deepcopy(F2_PINS)
        moved["claim_counted"][7] = ["repo.sched-k5-anchors" if name == "unit.core.sched.ledger"
                                     else name for name in moved["claim_counted"][7]]
        refused("counted name outside every suite",
                "counts repo.sched-k5-anchors, which no suite of docs/spec/phase09-cases.json lists",
                text, moved)
        refused("block removed", "9 real blocks but 10 expected", claim_without(text, 10))
        refused("block manifest digest", "block 1 manifest_digest",
                claim_with(text, 1, manifest_digest="sha256:" + "0" * 64))
        self._claims_manifest_binding_controls(text)

    def _claims_manifest_binding_controls(self, text: str) -> None:
        """The claim blocks name the manifest of the Phase 9 qualification (plan 10-03,
        Task 4): rows appended or moved later leave them accepted, while any change, removal
        or duplication of a Phase-9-era row is refused. Each case runs against a private
        scratch root that holds only the two files claims_final_problems reads."""
        original = (ROOT / "fixtures/manifest.json").read_bytes()
        manifest = json.loads(original)
        rows = manifest["entries"]

        def encoded(data: object) -> bytes:
            return (json.dumps(data, indent=2, ensure_ascii=True) + "\n").encode("utf-8")

        def problems_for(raw: bytes) -> list[str]:
            with tempfile.TemporaryDirectory(prefix="t64-claims-manifest.") as scratch:
                root = Path(scratch)
                (root / "fixtures").mkdir()
                (root / "docs/spec").mkdir(parents=True)
                (root / "fixtures/manifest.json").write_bytes(raw)
                shutil.copy2(INVENTORY, root / "docs/spec/phase09-cases.json")
                return claims_final_problems(text, F2_PINS, root, run_checker=False)

        def mutated(change) -> bytes:
            data = copy.deepcopy(manifest)
            change(data)
            return encoded(data)

        def accepted(label: str, raw: bytes) -> None:
            # A subtest per control: one failing control must not hide the others.
            with self.subTest(f"accepted: {label}"):
                found = problems_for(raw)
                self.assertEqual(found, [], f"the {label} control was refused: {found}")
                print(f"claims-final control accepted {label}")

        def refused_manifest(label: str, raw: bytes) -> None:
            with self.subTest(f"refused: {label}"):
                found = problems_for(raw)
                self.assertTrue(any("claims-final:" in line for line in found),
                                f"the {label} control was not refused: {found}")
                # Only manifest lines: a setup error elsewhere must not pass as a refusal.
                self.assertTrue(all("manifest" in line for line in found),
                                f"the {label} control was refused for another reason: {found}")
                print(f"claims-final control refused {label}: {found[0]}")

        def row(data: dict, row_id: str) -> dict:
            found = [entry for entry in data["entries"] if entry["id"] == row_id]
            self.assertEqual(len(found), 1, row_id)
            return found[0]

        accepted("unmodified scratch copy", original)

        # An unrelated authored row appended by text, so every existing byte stays.
        tail = "\n  ]\n}\n"
        self.assertTrue(original.decode("utf-8").endswith(tail))
        probe = copy.deepcopy(rows[-1])
        probe["id"] = "phase10-binding-probe"
        body = "\n".join("    " + line for line in json.dumps(probe, indent=2).splitlines())
        appended = original.decode("utf-8")[:-len(tail)] + ",\n" + body + tail
        self.assertEqual(len(json.loads(appended)["entries"]), len(rows) + 1)
        accepted("appended row", appended.encode("utf-8"))

        def rdp_fill_last(data: dict) -> None:
            moved = row(data, "rdp-fill")
            data["entries"] = [entry for entry in data["entries"] if entry is not moved] + [moved]
        accepted("rdp-fill moved to the end", mutated(rdp_fill_last))
        accepted("every row reversed",
                 mutated(lambda data: data.update(entries=list(reversed(data["entries"])))))

        def change(row_id: str, key: str, value):
            return lambda data: row(data, row_id).update({key: value(row(data, row_id)[key])})

        def flip(value: str) -> str:
            return ("1" if value[0] == "0" else "0") + value[1:]

        refused_manifest("phase09-save-roundtrip-s32k sha256 changed",
                         mutated(change("phase09-save-roundtrip-s32k", "sha256", flip)))
        refused_manifest("hello-openipl3 size changed",
                         mutated(change("hello-openipl3", "size", lambda size: size + 1)))
        refused_manifest("phase09-admit-si-v1 profile changed",
                         mutated(change("phase09-admit-si-v1", "profile", lambda name: name + "x")))

        def remove(row_id: str):
            return lambda data: data.update(
                entries=[entry for entry in data["entries"] if entry["id"] != row_id])
        refused_manifest("phase09-save-roundtrip-s32k removed",
                         mutated(remove("phase09-save-roundtrip-s32k")))
        refused_manifest("hello-openipl3 removed", mutated(remove("hello-openipl3")))

        def rename_clone(data: dict) -> None:
            original_row = row(data, "rdp-fill")
            clone = copy.deepcopy(original_row)
            clone["id"] = "rdp-fill-clone"
            data["entries"][data["entries"].index(original_row)] = clone
        refused_manifest("rdp-fill replaced by its own bytes under another id",
                         mutated(rename_clone))
        refused_manifest("rdp-fill duplicated",
                         mutated(lambda data: data["entries"].append(copy.deepcopy(
                             row(data, "rdp-fill")))))

        def altered_copy_first(data: dict) -> None:
            first = row(data, "rdp-fill")
            altered = copy.deepcopy(first)
            altered["sha256"] = flip(altered["sha256"])
            data["entries"].insert(data["entries"].index(first), altered)
        refused_manifest("rdp-fill altered copy before the original", mutated(altered_copy_first))

        refused_manifest("schema_version changed",
                         mutated(lambda data: data.update(schema_version=2)))
        refused_manifest("schema_version as a boolean",
                         mutated(lambda data: data.update(schema_version=True)))
        refused_manifest("schema changed", mutated(lambda data: data.update(schema="t64.other")))
        refused_manifest("no rows", mutated(lambda data: data.update(entries=[])))
        refused_manifest("entries not a list", mutated(lambda data: data.update(entries="rows")))
        refused_manifest("invalid json", b"{")
        refused_manifest("not an object", b"[]")


def _run_checker(build: Path, inventory: Path, suite: str) -> subprocess.CompletedProcess[str]:
    env = dict(os.environ)
    env["PYTHONDONTWRITEBYTECODE"] = "1"
    return subprocess.run(
        [sys.executable, "-B", str(ROOT / "scripts/check-phase09-cases.py"),
         "--build", str(build), "--suite", suite, "--inventory", str(inventory)],
        capture_output=True, text=True, check=False, env=env)


class Phase09CaseChecker:
    """The inventory checker, driven against a tiny generated build directory."""

    SUITE = "stubsuite"
    CASES = ["alpha", "beta", "gamma"]

    def _write_stub(self, path: Path, cases: list[str]) -> None:
        body = "#!/bin/sh\n" + "".join(
            f'[ "$1" = --list-cases ] && echo {name}\n' for name in cases) + "exit 0\n"
        path.write_text(body, encoding="utf-8")
        path.chmod(0o755)

    def _write_inventory(self, path: Path, cases: list[str]) -> None:
        path.write_text(json.dumps({
            "schema": "t64.phase09-case-inventory",
            "schema_version": 1,
            "suites": {self.SUITE: {
                "ctest": ["stub.one"],
                "binaries": [{"path": "core/test_stub", "cases": cases}],
            }},
        }, indent=2), encoding="utf-8")

    def check(self, tc: unittest.TestCase) -> None:
        checker = ROOT / "scripts/check-phase09-cases.py"
        env = dict(os.environ)
        env["PYTHONDONTWRITEBYTECODE"] = "1"
        selftest = subprocess.run(
            [sys.executable, "-B", str(checker), "--selftest"],
            capture_output=True, text=True, check=False, env=env)
        tc.assertEqual(selftest.returncode, 0, selftest.stderr)
        with tempfile.TemporaryDirectory(prefix="t64-p09-chk.") as tmp:
            root = Path(tmp)
            source = root / "src"
            build = root / "build"
            (source).mkdir()
            (source / "CMakeLists.txt").write_text(
                "cmake_minimum_required(VERSION 3.25)\nproject(stubs NONE)\n"
                "enable_testing()\nadd_test(NAME stub.one COMMAND true)\n",
                encoding="utf-8")
            configured = subprocess.run(
                ["cmake", "-S", str(source), "-B", str(build)],
                capture_output=True, text=True, check=False)
            tc.assertEqual(configured.returncode, 0, configured.stderr)
            (build / "core").mkdir()
            stub = build / "core/test_stub"
            inventory = root / "inventory.json"

            def attempt(stub_cases: list[str], inventory_cases: list[str]):
                self._write_stub(stub, stub_cases)
                self._write_inventory(inventory, inventory_cases)
                return _run_checker(build, inventory, self.SUITE)

            # Accepted baseline in the same setup.
            baseline = attempt(self.CASES, self.CASES)
            tc.assertEqual(baseline.returncode, 0, baseline.stdout + baseline.stderr)
            tc.assertIn("validated nonempty stubsuite", baseline.stdout)
            prefix = "Phase09 case inventory error"
            # One case added to the inventory: the stub no longer matches.
            added = attempt(self.CASES, self.CASES + ["delta"])
            tc.assertEqual(added.returncode, 1)
            tc.assertIn(prefix, added.stderr)
            tc.assertIn("source-derived cases differ from inventory", added.stderr)
            tc.assertIn("'delta'", added.stderr)
            # One case removed from the stub.
            removed = attempt(self.CASES[:-1], self.CASES)
            tc.assertEqual(removed.returncode, 1)
            tc.assertIn("source-derived cases differ from inventory", removed.stderr)
            tc.assertIn("got ['alpha', 'beta']", removed.stderr)
            # Two cases swapped: the order is part of the contract.
            swapped = attempt(["beta", "alpha", "gamma"], self.CASES)
            tc.assertEqual(swapped.returncode, 1)
            tc.assertIn("source-derived cases differ from inventory", swapped.stderr)
            tc.assertIn("got ['beta', 'alpha', 'gamma']", swapped.stderr)
            # A duplicate in the stub's own list.
            duplicate = attempt(["alpha", "beta", "beta"], ["alpha", "beta", "gamma"])
            tc.assertEqual(duplicate.returncode, 1)
            tc.assertIn("case list is empty or duplicated", duplicate.stderr)
            # A wrong schema id and a missing suite are refused with their own text.
            self._write_stub(stub, self.CASES)
            wrong = json.loads(inventory.read_text(encoding="utf-8"))
            self._write_inventory(inventory, self.CASES)
            wrong = json.loads(inventory.read_text(encoding="utf-8"))
            wrong["schema"] = "t64.audio-case-inventory"
            inventory.write_text(json.dumps(wrong), encoding="utf-8")
            schema = _run_checker(build, inventory, self.SUITE)
            tc.assertEqual(schema.returncode, 1)
            tc.assertIn("unsupported phase09 case inventory schema", schema.stderr)
            self._write_inventory(inventory, self.CASES)
            unknown = _run_checker(build, inventory, "no-such-suite")
            tc.assertEqual(unknown.returncode, 1)
            tc.assertIn("unknown suite: no-such-suite", unknown.stderr)
            # The accepted baseline still passes after the refusals.
            again = attempt(self.CASES, self.CASES)
            tc.assertEqual(again.returncode, 0, again.stdout + again.stderr)


def _layout_fixture_main(argv: list[str]) -> int:
    """Write the synthetic phase09 sibling of an archive-layout control."""
    import argparse

    parser = argparse.ArgumentParser(description="write a synthetic archive-layout fixture")
    parser.add_argument("--job", choices=("gate-linux", "gate-macos"), required=True)
    parser.add_argument("--sha", required=True)
    parser.add_argument("--run", required=True)
    parser.add_argument("--attempt", required=True)
    parser.add_argument("--out", type=Path, required=True)
    args = parser.parse_args(argv)
    platform = "linux" if args.job == "gate-linux" else "macos"
    value = qualify._projection(
        _synthetic_summary(platform, source_revision=args.sha), job=args.job,
        workflow_sha=args.sha, run_id=args.run, attempt=args.attempt)
    qualify.public_projection(value, {"job": args.job, "sha": args.sha, "run": args.run,
                                      "attempt": args.attempt})
    args.out.mkdir(parents=True, exist_ok=False)
    (args.out / "manifest.json").write_text(
        json.dumps(value, sort_keys=True, separators=(",", ":")) + "\n", encoding="utf-8")
    print("phase09 qualification: wrote test-only synthetic archive-layout fixture")
    return 0


def main() -> int:
    args = sys.argv[1:]
    if args and args[0] == "--layout-fixture":
        return _layout_fixture_main(args[1:])
    if args == ["--list-cases"]:
        print("\n".join(CASE_NAMES))
        return 0
    if args == ["--selftest"]:
        for name in CASE_NAMES:
            print(f"case reached: {name}")
        sys.argv = [sys.argv[0], "-v"]
        unittest.main(verbosity=2)
        return 0
    selected: tuple[str, ...] | None = None
    if len(args) == 2 and args[0] == "--case" and args[1] in CASE_NAMES:
        selected = (args[1],)
    elif len(args) == 2 and args[0] == "--suite" and args[1] in SUITES:
        selected = SUITES[args[1]]
    if selected is not None:
        suite = unittest.TestSuite(
            [Phase09Qualification("test_" + name.replace("-", "_")) for name in selected])
        for name in selected:
            print(f"case reached: {name}")
        result = unittest.TextTestRunner(verbosity=2).run(suite)
        return 0 if result.wasSuccessful() else 1
    print("usage: test_phase09_qualification.py "
          "--list-cases | --selftest | --case NAME | --suite NAME",
          file=sys.stderr)
    return 2


if __name__ == "__main__":
    raise SystemExit(main())
