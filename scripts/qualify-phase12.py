#!/usr/bin/env python3
"""Phase 12 qualifier: a thin delta over scripts/qualify-phase11.py.

Provenance: everything but the constants, the stage table, the artifact list and
the bound-record binding below is a copy of scripts/qualify-phase11.py (kept
unmodified), which is a delta of scripts/qualify-phase10.py and so on down to the
helpers of scripts/qualify-phase09.py and the bounded process-group runner of
scripts/qualify-rdp-vi.py: the Refusal class, the bounded file readers, the git
helper, the source snapshot (clean tree, sorted input manifest with SHA-256 per
file), the private-root handling (mode 0700, no symlink) and the one-writer record
file. Nothing from a closed Phase 7 to 11 qualifier is imported, edited or
re-verified here. Standard library only. Licensed under the repository license
(Apache-2.0).

What this qualifier binds is only what Phase 12 changed, on the tree after the
final ABI bind (plan 12-14), its text settle (12-15) and its proofs (12-16):

  * the Wave 0 base and every later base, read as literal 40-hex values from the
    "- <label>: <40-hex>" lines of PIN-IMPACT.md (Wave 0 base, Host base, Bind
    base, Qualification base; a ref name, HEAD, a short hash, a duplicate or a
    missing line is refused; never HEAD);
  * the bound source inputs: every file changed since the Wave 0 base plus the
    stage tools below, excluding planning and CI-ledger metadata (.planning/ and
    docs/ci-reviews/LOG.md) and the three Phase 12 evidence documents
    (docs/claims/phase12.md, docs/evidence/phase12-qualification.md and
    docs/evidence/phase12-host-manual.md), which cite the record or are filled by
    the owner afterwards, so a verify after their commit stays valid;
  * the Phase 12 test inventory: the PHASE12_TESTS block of
    scripts/check-test-inventory.sh against the ctest -N -L phase12 selection;
  * the tested artifact identity: the build ids embedded in the libraries and
    runners the stages exercised (core, runner, ASan core, the host test binary)
    and in the archive that a fresh `git archive` build installed, with the
    consumer that linked it; one build id is shared by the core, the installed
    core, the installed consumer and the host tests;
  * the bound record: the four golden hashes of docs/abi/FREEZE-CANDIDATE.md
    (header manifest, public symbols, layout pins, status classes) as the record
    block states them and as the golden files hash today, at ABI 1.0, package
    1.0.0 and bound_minor 0 (a candidate block is refused as not the bound record);
  * the stage table: the CI scanner, the inventory check, the owner-gated oracle
    authority check (blocked, not approved), the cheap ABI and install names, the
    phase12 label suite with JUnit (the title through the runner, the installed
    consumer and the pump, the host guards), the host build and pump names, the
    full gate, the sanitizer lanes against the shipped and the instrumented
    library, the two-thread TSan lane, the fresh archive lane (a consumer that
    requests 1.0), the digest sweep against the Wave 0 base, the freeze check, the
    local mutant run of the pump and the title, and the optional SDL lane.

The SDL lane stage records one of two distinct statuses: "pass" (the lane printed
"[host-sdl] PASS") or "skipped" (the lane printed its recorded skip line). A skip
never fails the record and is never recorded as a pass, and the record states
that the ROADMAP success-criterion-2 virtual-joystick clause is closed only by
"pass" (field sc2_virtual_joystick). The lane is self-checking host glue under
SDL's dummy drivers: it makes no claim about rendering, timing or audio fidelity.

Evidence tier recorded: "unit-tested, authored scope". A record makes no claim of
hardware accuracy, no claim of oracle comparison, no claim of a release, no
real-time claim and no claim of a LibFuturo adapter; final_abi states only that the
record is bound at ABI 1.0 as docs/abi/FREEZE-CANDIDATE.md states. It says that the
authored Phase 12 tests and lanes passed on the recorded source and artifacts.

Modes:
  --native [--rehearsal]    run every stage and write one private record
  --verify RECORD [--rehearsal]
                            re-check a record against the current tree

The record, its per-stage logs and the JUnit files stay under
build/gate/12-qualification-private; raw logs contain local paths and are never
committed. Only a sanitized summary of the final record is committed (plan
12-18). A rehearsal record is labelled and is refused as final evidence.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import signal
import subprocess
import sys
import time
import xml.etree.ElementTree as ET
from datetime import datetime, timezone
from pathlib import Path
from typing import Any


ROOT = Path(__file__).resolve().parents[1]
PRIVATE_SUBPATH = "build/gate/12-qualification-private"
PIN_IMPACT_SUBPATH = (".planning/milestones/v1.2-phases/12-minimal-host-playable-homebrew-and-final-bind/"
                      "PIN-IMPACT.md")
INVENTORY_SUBPATH = "scripts/check-test-inventory.sh"
CASES_SUBPATH = "tests/installed-consumer/cases.txt"
FREEZE_RECORD_SUBPATH = "docs/abi/FREEZE-CANDIDATE.md"
SCHEMA = "t64.phase12-qualification"
SCHEMA_VERSION = 1
RECORD_NAME = "record.json"
TIER = "unit-tested, authored scope"
# Phase 12 claims: hardware accuracy, oracle comparison, a release, real-time play and a
# LibFuturo adapter stay false. final_abi is the one true value and means only that the
# record is bound at ABI 1.0 (package 1.0.0, an ABI identity and not a release version) as
# docs/abi/FREEZE-CANDIDATE.md states; it is no stable-ABI promise beyond that record and no
# release. A record whose claims differ from this table, in value or in type, is refused.
CLAIMS = {"hardware_accuracy": False, "oracle_comparison": False, "release": False,
          "real_time": False, "libfuturo_adapter": False, "final_abi": True}
REHEARSAL_STATEMENT = "this result is a rehearsal and not final evidence"
HEX40 = re.compile(r"[0-9a-f]{40}")
SHA256_RE = re.compile(r"[0-9a-f]{64}")
CORE_BUILD_RE = re.compile(rb"t64-build-v1-[0-9a-f]{64}")
RUNNER_BUILD_RE = re.compile(rb"t64-runner-v1-[0-9a-f]{64}")
EMPTY_SHA256 = hashlib.sha256(b"").hexdigest()
RECORD_MAX_BYTES = 16 * 1024 * 1024
JUNIT_MAX_BYTES = 8 * 1024 * 1024

# Wave base labels of PIN-IMPACT.md "Wave bases". The Wave 0 base is required by
# every record; a final record also requires every later label (the host base is
# recorded by plan 12-06, the bind base by 12-12 and the qualification base, the
# audited head, by plan 12-18).
WAVE0_LABEL = "Wave 0 base"
BASE_LABELS = (WAVE0_LABEL, "Host base", "Bind base", "Qualification base")
QUALIFICATION_LABEL = "Qualification base"

# Planning and CI-ledger metadata: committed after the audited head, never an
# input of any build or test, hence excluded from the bound inputs and from the
# dirty check (the OWNER_METADATA_PATHS idea of the Phase 8 qualifier). The three
# Phase 12 evidence documents join them: the claims and the qualification summary
# cite the record, so they are written after it and cannot be bound by it (W-9), and
# the owner fills the manual checklist later (human-needed, non-blocking) without
# invalidating the record; no build or test reads them. The closed Phase 11 documents
# are not excluded: they stay bound history.
EVIDENCE_DOCS = ("docs/claims/phase12.md", "docs/evidence/phase12-qualification.md",
                 "docs/evidence/phase12-host-manual.md")
EXCLUDED_PREFIXES = (".planning/",)
EXCLUDED_FILES = ("docs/ci-reviews/LOG.md", *EVIDENCE_DOCS)

# The Phase 12 tools and stage entry points: bound even when they are unchanged
# since the Wave 0 base, because a stage result is only as good as its tool. The
# freeze record and its four goldens are listed so that they stay bound even if a
# later plan reverts them to their Wave 0 content.
TOOL_PATHS = (
    "CMakeLists.txt", "CMakePresets.json", ".github/workflows/ci.yml",
    "scripts/gate.sh", "scripts/check-ci-yml.sh", "scripts/check-test-inventory.sh",
    "scripts/check-rdp-oracle-authority.py", "scripts/check-install.sh",
    "scripts/check-abi.py", "scripts/digest-sweep.py", "tools/digest-sweep/t64_digest_sweep.c",
    "tests/installed-consumer/cases.txt",
    "docs/abi/FREEZE-CANDIDATE.md", "docs/abi/header.sha256", "docs/abi/public-symbols.txt",
    "docs/abi/layout.c", "docs/abi/status-classes.txt",
    "scripts/build-title-fixture.sh", "fixtures/title/title_oracle.py",
    "scripts/check-host.sh", "scripts/check-host-includes.sh", "scripts/check-host-isolation.sh",
    "scripts/check-host-policy.sh", "scripts/check-host-title.py",
    "scripts/check-api07-evaluation.sh", "scripts/p12-mutants.py",
    "scripts/preflight-phase12.sh", "scripts/preflight-phase12-regexes.txt",
    "scripts/qualify-phase12.py", "scripts/tests/test_phase12_qualification.py",
)

# The four goldens of the freeze record: block key, golden file (plans 11-23 and 12-14).
FREEZE_GOLDENS = (
    ("header_sha256", "docs/abi/header.sha256"),
    ("public_symbols_sha256", "docs/abi/public-symbols.txt"),
    ("layout_sha256", "docs/abi/layout.c"),
    ("status_classes_sha256", "docs/abi/status-classes.txt"),
)
FRESH_PREFIX = "build/gate/fresh-archive/prefix with space"
# The bound record (plan 12-14): ABI 1.0 as an ABI identity, package 1.0.0, bound minor 0. A
# candidate block (no bound_minor) is refused as not the bound record; the amendment log has
# exactly the rows made before the bind (candidate_amendments) and none after it, because a
# row after the bind raises the minor and so the abi_version above 1.0.
BOUND_ABI_VERSION = "1.0"
BOUND_PACKAGE_VERSION = "1.0.0"
BOUND_MINOR = "0"
AMENDMENT_ROW_RE = re.compile(r"^\|\s*\d{4}-\d{2}-\d{2}\s*\|", re.MULTILINE)
# CTest adds the setup tests of the fixtures a selected test requires (install.setup and
# installed.consumer.build carry the label phase11), so a real run of the label phase12 reports
# these two names in its JUnit besides the PHASE12_TESTS block; any other name is refused.
FIXTURE_CLOSURE = ("install.setup", "installed.consumer.build")
# The SDL lane (scripts/check-host.sh sdl) prints one of two verdict lines; they are distinct
# statuses of the record, never merged, and only a pass closes the ROADMAP success-criterion-2
# virtual-joystick clause. A skip never fails a record and is never recorded as a pass.
SDL_PASS_LINE = "[host-sdl] PASS"
SDL_SKIP_LINE = ("[host-sdl] SKIP: SDL3 >= 3.2.0 not found (link-only system package; "
                 "this lane installs nothing)")
SDL_STATUS_PASS = "pass"
SDL_STATUS_SKIPPED = "skipped"
SC2_CLOSED = "closed"
SC2_NOT_CLOSED = "not closed (skipped)"
# The pump and title mutant table of scripts/p12-mutants.py: 12 mutants, every one killed by its
# named test, and the two controls (an equivalent edit survives, a non-compiling edit is invalid).
MUTANT_COUNT = 12
MUTANT_CONTROLS = {"P12-C-EQUIV": "SURVIVED", "P12-C-INVALID": "INVALID"}

# Artifact files whose embedded build id is the tested artifact identity
# (T64_BUILD_ID hashes production content and build policy; AUTONOMY section 2).
# installed_core is the archive that cmake --install put into the prefix of the
# fresh-archive lane (a `git archive HEAD` tree built outside the repository) and
# installed_consumer the independent consumer that linked it: the identity of what
# was installed and run (PATTERNS assignment 27).
ARTIFACTS = (
    ("core", "build/gate/core/libt64_core.a", CORE_BUILD_RE),
    ("runner_real", "build/gate/runner/t64-runner-real", RUNNER_BUILD_RE),
    ("runner_test", "build/gate/runner/t64-runner-test", RUNNER_BUILD_RE),
    ("asan_core", "build/asan/core/libt64_core.a", CORE_BUILD_RE),
    ("installed_core", f"{FRESH_PREFIX}/lib/libt64_core.a", CORE_BUILD_RE),
    ("installed_consumer", "build/gate/fresh-archive/consumer/t64c", CORE_BUILD_RE),
    ("host_tests", "build/gate/host-check/t64h_tests", CORE_BUILD_RE),
)
# host_tests is the standalone host project's test binary (scripts/check-host.sh build): it
# links the installed core of the gate tree's install check, so it embeds that archive's id.
# Artifacts that must carry the same build id when a record names both: the fresh
# archive was configured exactly as the gate (T64_BUILD_ID hashes production
# content and build policy, not paths), the consumer links the installed archive, and the
# host tests link the installed core of the gate tree. With all four named, one build id is
# shared by the core, the installed core, the installed consumer and the host tests.
SAME_BUILD_ID = (("core", "installed_core"), ("installed_core", "installed_consumer"),
                 ("core", "host_tests"))

# Measured limits: see _stage_table for the derivation of each limit.
PYTHON = "python3"
# The scanner selftest had 138 cases when ci.yml, check-ci-yml.sh and gate.sh
# became final for Phase 10 (Phase 10 PIN-IMPACT section 10.3); no Phase 11 or Phase 12
# plan edited them, and it may only grow.
CI_SELFTEST_MIN_CASES = 138
# Lines the digest sweep compares between the 21 shipped ids at the Phase 12 Wave 0
# base and at HEAD (Phase 10 PIN-IMPACT sections 2.1, 2.2 and 7; the sweeps of Phase 11
# and of plans 12-14 and 12-16 print the same count): 1599 shared lines. A smaller
# number would mean the sweep silently covers fewer ROMs, ids or checkpoints.
SWEEP_SHARED_LINES = 1599
# The sanitizer lanes run the call-sequence generator for this many steps (the
# default of check-install.sh sanitize; PIN-IMPACT plan 11-20 Task 2).
SANITIZE_STEPS = 20000
# The composite digest every thread of the TSan lane must reach: a runner-recorded
# pin (Phase 10 PIN-IMPACT section 11.3), not an independent value (PIN-IMPACT plan 11-18).
COMPOSITE_DIGEST = "97f270274d456e883ceaa11f100f92c7fbf3150e89031fa51164e79991f1267c"


class Refusal(ValueError):
    """Raised when evidence is missing, changed or unbound."""


def _require(condition: bool, message: str) -> None:
    if not condition:
        raise Refusal(message)


def _sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _read(path: Path, limit: int = 64 * 1024 * 1024) -> bytes:
    try:
        metadata = path.lstat()
    except OSError as error:
        raise Refusal(f"required file is unavailable: {path.name}") from error
    if path.is_symlink() or not path.is_file() or metadata.st_size > limit:
        raise Refusal(f"file is not a bounded regular file: {path.name}")
    return path.read_bytes()


def _json(path: Path, limit: int = RECORD_MAX_BYTES) -> Any:
    try:
        return json.loads(_read(path, limit))
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        raise Refusal(f"JSON is malformed: {path.name}") from error


def _under(path: Path, parent: Path) -> bool:
    try:
        path.resolve().relative_to(parent.resolve())
        return True
    except (OSError, ValueError):
        return False


def _private_root() -> Path:
    return ROOT / PRIVATE_SUBPATH


def _git(args: list[str]) -> bytes:
    try:
        result = subprocess.run(["git", *args], cwd=ROOT, capture_output=True,
                                timeout=60, check=False)
    except (OSError, subprocess.TimeoutExpired) as error:
        raise Refusal("cannot inspect the selected source inputs") from error
    if result.returncode != 0:
        raise Refusal("cannot inspect the selected source inputs")
    return result.stdout


def _git_ok(args: list[str]) -> bool:
    try:
        return subprocess.run(["git", *args], cwd=ROOT, capture_output=True,
                              timeout=60, check=False).returncode == 0
    except (OSError, subprocess.TimeoutExpired):
        return False


def _head() -> str:
    head = _git(["rev-parse", "HEAD"]).decode("ascii").strip()
    _require(HEX40.fullmatch(head) is not None, "HEAD is not a 40-hex commit id")
    return head


def _excluded(path: str) -> bool:
    return path.startswith(EXCLUDED_PREFIXES) or path in EXCLUDED_FILES


# ---- wave bases ---------------------------------------------------------------

def read_bases(pin_impact: Path, *, final: bool) -> dict[str, str]:
    """The literal 40-hex wave bases of PIN-IMPACT.md; never HEAD, never a ref.

    The Wave 0 base is always required. A final record also requires the later
    labels. Every present label must occur on exactly one line of the exact form
    "- <label>: <40 lowercase hex>" and name a commit that is an ancestor of HEAD.
    """
    text = _read(pin_impact, 4 * 1024 * 1024).decode("utf-8", errors="strict")
    head = _head()
    required = BASE_LABELS if final else (WAVE0_LABEL,)
    bases: dict[str, str] = {}
    checked: set[str] = set()
    for label in BASE_LABELS:
        lines = [line for line in text.splitlines() if line.startswith(f"- {label}:")]
        if not lines:
            _require(label not in required, f"PIN-IMPACT.md has no '- {label}:' line")
            continue
        _require(len(lines) == 1,
                 f"PIN-IMPACT.md has {len(lines)} '- {label}:' lines; exactly one is required")
        found = re.fullmatch(rf"- {re.escape(label)}: ([0-9a-f]{{40}})", lines[0])
        _require(found is not None,
                 f"the '- {label}:' line is not a 40 lowercase hex literal "
                 "(HEAD, a ref name or a short hash is refused)")
        assert found is not None
        sha = found.group(1)
        if sha not in checked:
            _require(_git_ok(["cat-file", "-e", sha + "^{commit}"]),
                     f"the '{label}' value is not a commit of this repository")
            _require(_git_ok(["merge-base", "--is-ancestor", sha, head]),
                     f"the '{label}' commit is not an ancestor of HEAD")
            checked.add(sha)
        bases[label] = sha
    return bases


def _changed_between(first: str, second: str) -> list[str]:
    raw = _git(["diff", "--name-only", "-z", "--no-renames", first, second])
    return sorted(item.decode("utf-8", errors="strict") for item in raw.split(b"\0") if item)


# ---- source snapshot ----------------------------------------------------------

def source_snapshot(base: str) -> dict[str, Any]:
    """The clean-tree manifest of the bound inputs: changed since base plus tools."""
    _require(HEX40.fullmatch(base) is not None, "the snapshot base is not a 40-hex literal")
    head = _head()
    status = _git(["status", "--porcelain=v1", "-z", "--untracked-files=all", "--", ".",
                   *(f":(exclude){item.rstrip('/')}" for item in
                     (*EXCLUDED_PREFIXES, *EXCLUDED_FILES))])
    _require(not status,
             "the working tree has uncommitted or untracked source inputs; commit them first")
    raw = _git(["diff", "--name-status", "-z", "--no-renames", base, head])
    fields = [item.decode("utf-8", errors="strict") for item in raw.split(b"\0") if item]
    _require(len(fields) % 2 == 0, "source delta listing is malformed")
    changed: set[str] = set()
    deleted: set[str] = set()
    for code, path in zip(fields[0::2], fields[1::2]):
        if _excluded(path):
            continue
        (deleted if code.startswith("D") else changed).add(path)
    bound = sorted((changed | set(TOOL_PATHS)) - deleted)
    entries = []
    for relative in bound:
        path = ROOT / relative
        try:
            metadata = path.lstat()
        except OSError as error:
            raise Refusal(f"bound source input is absent: {relative}") from error
        _require(path.is_file() and not path.is_symlink(),
                 f"bound source input is not a regular file: {relative}")
        data = _read(path)
        entries.append({
            "path": relative,
            "mode": "100755" if metadata.st_mode & 0o111 else "100644",
            "size_bytes": len(data),
            "sha256": _sha(data),
        })
    encoded = json.dumps(entries, sort_keys=True, separators=(",", ":")).encode()
    return {
        "base": base,
        "excluded": {"prefixes": list(EXCLUDED_PREFIXES), "files": list(EXCLUDED_FILES)},
        "input_count": len(entries),
        "input_manifest_sha256": _sha(encoded),
        "inputs": entries,
        "deleted": sorted(deleted),
        "dirty_status_sha256": _sha(status),
    }


def qualification_drift(bases: dict[str, str]) -> list[str]:
    """Non-planning paths changed between the qualification base and HEAD."""
    base = bases.get(QUALIFICATION_LABEL)
    if base is None:
        return []
    return [path for path in _changed_between(base, _head()) if not _excluded(path)]


# ---- test inventory -----------------------------------------------------------

def phase12_tests() -> list[str]:
    """The names of the PHASE12_TESTS block of scripts/check-test-inventory.sh."""
    text = _read(ROOT / INVENTORY_SUBPATH, 4 * 1024 * 1024).decode("utf-8", errors="strict")
    found = re.search(r"^PHASE12_TESTS='([^']*)'", text, flags=re.MULTILINE)
    _require(found is not None, "no PHASE12_TESTS block in scripts/check-test-inventory.sh")
    assert found is not None
    names = [line for line in found.group(1).split("\n") if line]
    _require(bool(names) and len(names) == len(set(names)),
             "the PHASE12_TESTS block is empty or lists a name twice")
    _require(all(re.fullmatch(r"[A-Za-z0-9._-]+", name) is not None for name in names),
             "the PHASE12_TESTS block holds a malformed test name")
    return names


def label_names() -> list[str]:
    """The names ctest -N -L phase12 selects in the gate build, without the fixture closure.

    -FA . stops CTest from adding the setup tests of the fixtures the selected tests require
    (install.setup and installed.consumer.build carry the label phase11, not phase12), so the
    selection equals the PHASE12_TESTS block as the preflight label check reads it. The
    closure of a real run is FIXTURE_CLOSURE.
    """
    try:
        done = subprocess.run(
            ["ctest", "--test-dir", "build/gate", "-N", "-L", "phase12", "-FA", "."], cwd=ROOT,
            capture_output=True, timeout=60, check=False)
    except (OSError, subprocess.TimeoutExpired) as error:
        raise Refusal("cannot list the phase12 CTest selection") from error
    _require(done.returncode == 0, "ctest -N -L phase12 failed; configure build/gate first")
    text = done.stdout.decode("utf-8", errors="replace")
    names = re.findall(r"^\s*Test\s+#\d+:\s+(\S+)\s*$", text, flags=re.MULTILINE)
    total = re.search(r"^Total Tests: ([0-9]+)$", text, flags=re.MULTILINE)
    _require(total is not None and int(total.group(1)) == len(names),
             "ctest -N -L phase12 output is inconsistent")
    return sorted(names)


def inventory_snapshot() -> dict[str, Any]:
    """The PHASE12_TESTS block against the label selection; they must agree."""
    names = phase12_tests()
    labelled = label_names()
    _require(sorted(names) == labelled,
             "the CTest label phase12 selects different names than the PHASE12_TESTS block")
    return {
        "names": sorted(names),
        "count": len(names),
        "label_count": len(labelled),
        "names_sha256": _sha("\n".join(sorted(names)).encode() + b"\n"),
    }


# ---- artifact identity --------------------------------------------------------

def artifact_identity(names: list[str]) -> dict[str, Any]:
    """The build ids embedded in the named artifacts, which the stages exercised.

    Two artifacts of SAME_BUILD_ID that are both named must carry the same id: the
    archive that a fresh export installed equals the gate's archive (the build id
    hashes production content and build policy, not paths), and the consumer that
    linked it carries the same id.
    """
    known = {name for name, _, _ in ARTIFACTS}
    _require(set(names) <= known, "a stage names an unknown artifact")
    found: dict[str, Any] = {}
    for name, relative, pattern in ARTIFACTS:
        if name not in names:
            continue
        data = _read(ROOT / relative, 512 * 1024 * 1024)
        ids = sorted({item.decode("ascii") for item in pattern.findall(data)})
        _require(len(ids) == 1, f"artifact {relative} does not embed exactly one build id")
        found[name] = {"path": relative, "build_id": ids[0]}
    for first, second in SAME_BUILD_ID:
        if first in found and second in found:
            _require(found[first]["build_id"] == found[second]["build_id"],
                     f"artifacts {first} and {second} carry different build ids")
    return found


# ---- freeze candidate -----------------------------------------------------------

def freeze_binding() -> dict[str, Any]:
    """The machine-read block of the freeze record and the hashes of its four goldens.

    Each golden file must hash to the value the block states (the same compare as
    repo.abi-freeze-record), so the record binds the goldens that the bound
    inputs hold. A malformed, missing or doubled block is refused. The block must be the
    bound record of plan 12-14: ABI 1.0, package 1.0.0, bound_minor 0, and
    candidate_amendments equal to the dated rows of the amendment log, which are all made
    before the bind (a row after it raises the minor, and so the abi_version above 1.0). A
    candidate block (no bound_minor) is refused as not the bound record.
    """
    raw = _read(ROOT / FREEZE_RECORD_SUBPATH, 1024 * 1024)
    text = raw.decode("utf-8", errors="strict")
    blocks = re.findall(r"^```freeze-record\n(.*?)^```$", text, flags=re.MULTILINE | re.DOTALL)
    _require(len(blocks) == 1, "the freeze record does not hold exactly one machine-read block")
    block: dict[str, str] = {}
    holes: list[str] = []
    for line in blocks[0].splitlines():
        key, separator, value = line.partition(": ")
        _require(separator == ": " and bool(key) and bool(value) and
                 re.fullmatch(r"[a-z0-9_]+", key) is not None,
                 "the freeze record block holds a malformed line")
        if key == "padding_hole":
            holes.append(value)
            continue
        _require(key not in block, f"the freeze record block states {key} twice")
        block[key] = value
    goldens: dict[str, Any] = {}
    for key, relative in FREEZE_GOLDENS:
        stated = block.get(key, "")
        _require(SHA256_RE.fullmatch(stated) is not None,
                 f"the freeze record block has no SHA-256 for {key}")
        actual = _sha(_read(ROOT / relative))
        _require(actual == stated,
                 f"the golden {relative} hashes to {actual}, the freeze record block states {stated}")
        goldens[key] = {"path": relative, "sha256": actual}
    for key in ("abi_version", "package_version", "amendments", "public_function_count",
                "status_count", "stop_reason_count", "layout_structs", "layout_members",
                "layout_constants", "padding_holes"):
        _require(key in block, f"the freeze record block lacks {key}")
    _require("bound_minor" in block and "candidate_amendments" in block,
             "the freeze record is not the bound record: its block lacks bound_minor and "
             "candidate_amendments (a candidate block is refused)")
    _require(block["abi_version"] == BOUND_ABI_VERSION,
             f"the freeze record is not the bound record: abi_version {block['abi_version']}, "
             f"the bound record is {BOUND_ABI_VERSION}")
    _require(block["package_version"] == BOUND_PACKAGE_VERSION,
             f"the freeze record is not the bound record: package_version "
             f"{block['package_version']}, the bound record is {BOUND_PACKAGE_VERSION}")
    _require(block["bound_minor"] == BOUND_MINOR,
             f"the freeze record is not the bound record: bound_minor {block['bound_minor']}, "
             f"the bound record is {BOUND_MINOR}")
    rows = len(AMENDMENT_ROW_RE.findall(text))
    _require(re.fullmatch(r"[0-9]+", block["amendments"]) is not None and
             re.fullmatch(r"[0-9]+", block["candidate_amendments"]) is not None and
             int(block["amendments"]) == rows and int(block["candidate_amendments"]) == rows,
             f"the freeze record block states amendments {block['amendments']} and "
             f"candidate_amendments {block['candidate_amendments']}, the amendment log holds "
             f"{rows} dated row(s) made before the bind")
    _require(re.fullmatch(r"[0-9]+", block["padding_holes"]) is not None and
             int(block["padding_holes"]) == len(holes),
             "the freeze record block states a padding hole count that its rows do not match")
    return {"record": FREEZE_RECORD_SUBPATH, "record_sha256": _sha(raw), "block": block,
            "goldens": goldens, "padding_hole_rows": sorted(holes)}


def cross_checks(commit: str, stages: list[dict[str, Any]], identity: dict[str, Any]) -> None:
    """Facts that tie a lane's own output to the record: the archived commit and the build id."""
    for stage in stages:
        if stage.get("name") != "fresh-archive":
            continue
        details = stage.get("details", {}).get("0", {})
        _require(details.get("archive_commit") == commit,
                 "the fresh-archive lane archived a commit other than the recorded one")
        if "installed_core" in identity:
            _require(details.get("build_id") == identity["installed_core"]["build_id"],
                     "the fresh-archive lane's build id differs from the installed archive's")


# ---- stage table --------------------------------------------------------------

def _command(argv: list[str], limit: int, measured: float, *, expect: int = 0,
             marker: str | None = None, check: str | None = None,
             env: dict[str, str] | None = None) -> dict[str, Any]:
    return {"argv": argv, "expect_exit": expect, "limit_seconds": limit,
            "measured_seconds": measured, "marker": marker, "check": check,
            "env": dict(env or {})}


def _stage(name: str, derivation: str, commands: list[dict[str, Any]],
           artifacts: tuple[str, ...] = ()) -> dict[str, Any]:
    """A stage; artifacts names the ARTIFACTS entries whose identity it produces."""
    return {"name": name, "derivation": derivation, "commands": commands,
            "artifacts": list(artifacts),
            "limit_seconds": sum(item["limit_seconds"] for item in commands)}


def _gate_env() -> dict[str, str]:
    """The environment scripts/gate.sh exports before its CTest step."""
    return {
        "T64_REQUIRE_FIXTURES": "0",
        "T64_BOOT_FIXTURES_DIR": "{root}/build/fixtures",
        "T64_BOOT_CONTRACT_PATH": "{root}/fixtures/boot-contract.json",
        "T64_TEST_IPL3_PATH": "{root}/build/fixtures/ipl3_compat.z64",
    }


def _stage_table(bases: dict[str, str]) -> list[dict[str, Any]]:
    """Every stage with its commands, markers and limits (cheap stages first).

    A limit is a kill deadline: at least 2 times the largest measured seconds of
    the command, native or under the sanitizer, on the shared host (the F-108
    and F-112 lessons; a limit under the real cost fails every qualification
    closed, as the 600 s wrapper of Phase 7 once did). The measured value sits
    beside each limit, in the record as well, and the hermetic tests enforce the
    factor, so a limit cannot drift below its derivation unnoticed. The CI scanner,
    inventory and oracle figures are the Phase 10 measurements (0.03 s and 2 s,
    0.6 to 1 s, 0.09 s; plan 10-17): no Phase 11 or Phase 12 plan edited those tools.
    The lane figures are Phase 11 measurements (PIN-IMPACT "Install steps" and "Freeze
    steps", host load 3 to 19); the Phase 12 stages carry the native seconds measured
    in plan 12-17 (host load 4 to 9; PIN-IMPACT "Qualification steps") and the gate
    figures of plans 12-14 and 12-16 (PIN-IMPACT "Bind steps").
    """
    wave0 = bases[WAVE0_LABEL]
    gate_env = _gate_env()
    abi_regex = r"^(repo\.abi|install\.|api04\.)"
    abi_ctest = ["ctest", "--preset", "gate", "-R", abi_regex, "--no-tests=error"]
    suite_ctest = ["ctest", "--preset", "gate", "-L", "phase12", "--no-tests=error",
                   "--output-junit", "{record}/phase12-junit.xml"]
    host_ctest = ["ctest", "--preset", "gate", "-R", r"^host\.pump\.", "--no-tests=error"]
    return [
        _stage(
            "ci-scanner",
            "CI workflow scanner and its 138-case selftest (F-115): measured 0.03 s and 2 s natively; limits of 30 s and 60 s cover interpreter and shell start on a loaded host",
            [
                _command(["sh", "scripts/check-ci-yml.sh"], 30, 0.03,
                         marker=r"^check-ci-yml: ok$"),
                _command(["sh", "scripts/check-ci-yml.sh", "--selftest"], 60,
                         2.0, check="ci-selftest",
                         marker=r"^check-ci-yml selftest: cases=[0-9]+ failures=0$"),
            ]),
        _stage(
            "inventory",
            "exact test inventory of the gate preset (the PHASE12_TESTS block is part of it): measured 0.6 to 1 s natively in Phase 11 and 3.1 s wall at host load 12 to 27 in plan 12-17 (354 names); limit 60 s",
            [_command(["sh", "scripts/check-test-inventory.sh", "--preset", "gate"],
                      60, 3.1, check="inventory",
                      marker=r"^test inventory PASS preset=gate count=[0-9]+$")]),
        _stage(
            "oracle",
            "owner-gated oracle request stays blocked (Phase 10 PIN-IMPACT section 8; no Phase 11 or Phase 12 plan changes it): measured 0.09 s per run natively, limit 30 s covers interpreter start on a loaded host",
            [
                _command([PYTHON, "-B", "scripts/check-rdp-oracle-authority.py",
                          "--expect-blocked"], 30, 0.09, expect=0,
                         marker=r"blocked: no oracle operation is authorized"),
                _command([PYTHON, "-B", "scripts/check-rdp-oracle-authority.py",
                          "--require-approved"], 30, 0.09, expect=2,
                         marker=r"no pinned competent owner/legal decision"),
            ]),
        _stage(
            "abi-cheap",
            "the build of the gate preset (incremental: measured 2.6 s natively, load 3; the 600 s limit also covers a rebuild after core edits) and the cheap-first ABI, install and API-04 names (the preflight abi-cheap step with the install fixture): measured 4.5 s wall in Phase 11 and 19.4 s wall at host load 12 to 27 in plan 12-17 (the api04 names sum 38.6 s of CPU), so 120 s is 6.2 times the larger",
            [
                _command(["cmake", "--build", "--preset", "gate"], 600, 2.6),
                _command(abi_ctest, 120, 19.4, env=gate_env, marker=r"^100% tests passed"),
            ]),
        _stage(
            "phase12-suite",
            "the 25 Phase 12 CTest names with JUnit on the gate preset plus the two fixture setups CTest adds (install.setup and installed.consumer.build): the title through the runner, the installed consumer and the pump, the host guards, the API-07 evaluation guard, the two bind-proof names and this qualifier's own hermetic test; measured 19.1 s wall and 62.3 s summed for 27 names at host load 7 to 9 in plan 12-17, so 180 s is 9.4 times",
            [_command(suite_ctest, 180, 19.1, env=gate_env,
                      marker=r"^100% tests passed", check="junit:phase12-junit.xml")]),
        _stage(
            "host",
            "the standalone host project built against the moved prefix of the install check (check-host.sh build: measured 0.72 s wall natively) and the host.pump names with their install fixture (measured 7.75 s wall for 9 names at load 5 to 7, plan 12-17), so 60 s is 83 times and 120 s is 15 times; the stage names the host test binary whose embedded installed-core build id must equal the core's",
            [
                _command(["sh", "scripts/check-host.sh", "build"], 60, 0.72,
                         marker=r"^check-host: build ok: host/ linked against the moved prefix$"),
                _command(host_ctest, 120, 7.75, env=gate_env, marker=r"^100% tests passed"),
            ],
            artifacts=("host_tests",)),
        _stage(
            "sdl-lane",
            "the optional local SDL3 lane (check-host.sh sdl, never a CTest name or a workflow step): a virtual gamepad through the mapping table and the title through the pump into a window and an audio stream under SDL's dummy drivers, measured 2.1 s wall on an incremental build in plan 12-17 (SDL 3.4.10 from the Homebrew core formula) and 2.0 s in plan 12-09; the limit of 180 s also covers a cold configure and build of host/ with the shell. The verdict is one of two distinct statuses: pass (the line [host-sdl] PASS) or skipped (the recorded skip line); a skip never fails the record, is never recorded as a pass and leaves the SC2 virtual-joystick clause not closed",
            [_command(["sh", "scripts/check-host.sh", "sdl"], 180, 2.1,
                      marker=r"^\[host-sdl\] (PASS|SKIP: SDL3 >= 3\.2\.0 not found .*)$",
                      check="sdl-lane")]),
        _stage(
            "gate",
            "the full gate (scripts/gate.sh): measured 148 s at load 7 to 9 in plan 12-16 (353 names), 163 s of CTest and 248 s in all in the cold scratch clone of plan 12-14 at load 10 to 17 (351 names; the cold Binutils fixture build is part of that figure), and 156 s in Phase 11, so 600 s is 2.4 times the largest",
            [_command(["sh", "scripts/gate.sh"], 600, 248,
                      marker=r"^\[gate\] PASS$", check="gate")],
            artifacts=("core", "runner_real", "runner_test")),
        _stage(
            "sanitize-shipped",
            "AddressSanitizer and UBSan in the consumer against the shipped Release archive, every case of cases.txt, the sequence at 20,000 steps (check-install.sh sanitize shipped; PIN-IMPACT plan 11-20 Task 2): measured 54 s and 59 s over two runs at load 5 to 19, so 300 s is 5.1 times",
            [_command(["sh", "scripts/check-install.sh", "sanitize", "shipped"], 300, 59,
                      marker=r"^check-install: sanitize shipped ok: ",
                      check="sanitize:shipped")]),
        _stage(
            "sanitize-instrumented",
            "AddressSanitizer and UBSan in the library (cmake --preset asan, the t64_core target, install) and in the consumer, every case, the sequence at 20,000 steps with a machine digest every 8th burst (check-install.sh sanitize instrumented; plan 11-20 Task 2): measured 288 s and 299 s over two runs at load 5 to 19 (the instrumented machine digest costs about 0.35 s), so 1200 s is 4.0 times",
            [_command(["sh", "scripts/check-install.sh", "sanitize", "instrumented"], 1200,
                      299, marker=r"^check-install: sanitize instrumented ok: ",
                      check="sanitize:instrumented")],
            artifacts=("asan_core",)),
        _stage(
            "tsan",
            "two threads, one instance each, under ThreadSanitizer in library and consumer (check-install.sh tsan; plan 11-20 Task 3): measured 5.4 s in all (library 2 s, consumer 1 s, run 2 s), so 120 s is 22 times and covers a cold configure of the whole tree on a loaded host",
            [_command(["sh", "scripts/check-install.sh", "tsan"], 120, 5.4,
                      marker=r"^check-install: tsan ok: two threads, one instance each, no ThreadSanitizer report",
                      check="tsan")]),
        _stage(
            "fresh-archive",
            "git archive of HEAD built outside the repository as the gate preset configures it, only t64_core, installed into a prefix with a space, the consumer (which requests tendies64 1.0) smoke and composite cases against it (check-install.sh fresh-archive; plan 11-24 Task 1): measured 3.3 s and 4 s in all (library 3 s, consumer under 1 s) at load 3, so 120 s is 30 times and covers a loaded host",
            [_command(["sh", "scripts/check-install.sh", "fresh-archive"], 120, 4,
                      marker=r"^check-install: fresh-archive ok: ", check="fresh-archive")],
            artifacts=("installed_core", "installed_consumer")),
        _stage(
            "sweep",
            "digest sweep of the 21 shipped ids against the Wave 0 base (two tree builds and two sweeps in parallel): measured 41 s and 60.6 s at load 8.5 in Phase 10 (PIN-IMPACT section 7), 62 s at load 4.6 to 5.6 in plan 12-16 and 64 s at load 10 to 17 in plan 12-14, all with 1599 shared lines and 0 differences (the bind moves no behavior), so 300 s is 4.7 times the largest",
            [_command([PYTHON, "-B", "scripts/digest-sweep.py", "--base", wave0, "--head",
                       "HEAD"], 300, 64, check="sweep",
                      marker=r"^sweep: [0-9]+ shared lines")]),
        _stage(
            "freeze",
            "the bound record recomputed from the prefix that the fresh-archive stage installed (check-abi.py freeze; the same check as repo.abi-freeze-record on a fresh install): measured 0.11 s natively, limit 60 s covers interpreter, nm and one cc probe on a loaded host",
            [_command([PYTHON, "-B", "scripts/check-abi.py", "freeze", "--record",
                       FREEZE_RECORD_SUBPATH, "--prefix", FRESH_PREFIX], 60, 0.2,
                      marker=r"^check-abi: freeze findings=0$", check="freeze")]),
        _stage(
            "mutants",
            "the local mutant run of the host pump and the title (scripts/p12-mutants.py --run: 12 mutants in a throwaway worktree under build/12-mutants, each killed by its named host test, plus the equivalent and the non-compiling control; it needs a clean tree): measured 37 s in the plan 12-12 review clone and 54.2 s wall at load 5 to 7 in plan 12-17, so 240 s is 4.4 times the larger",
            [_command([PYTHON, "-B", "scripts/p12-mutants.py", "--run"], 240, 54.2,
                      marker=r"^P12-C-INVALID INVALID INVALID ", check="mutants")]),
    ]


def sdl_summary(stages: list[dict[str, Any]]) -> dict[str, str]:
    """The SDL lane's recorded status and the SC2 virtual-joystick field it implies.

    Read from the sdl-lane stage's own details (re-derived from its retained log at verify),
    so a skipped lane is "skipped" with "not closed (skipped)", never a pass, and only a
    lane that printed its pass line makes the field "closed".
    """
    found = [stage for stage in stages if isinstance(stage, dict) and
             stage.get("name") == "sdl-lane"]
    _require(len(found) == 1, "the stage list has no single sdl-lane stage")
    details = found[0].get("details", {})
    details = details.get("0") if isinstance(details, dict) else None
    _require(isinstance(details, dict) and
             details.get("status") in (SDL_STATUS_PASS, SDL_STATUS_SKIPPED),
             "the sdl-lane stage records neither pass nor skipped")
    status = details["status"]
    return {"status": status,
            "sc2_virtual_joystick": SC2_CLOSED if status == SDL_STATUS_PASS else SC2_NOT_CLOSED}


def _artifact_names(table: list[dict[str, Any]]) -> list[str]:
    return sorted({name for stage in table for name in stage["artifacts"]})


# ---- bounded process runner ---------------------------------------------------

def _group_exists(group: int) -> bool:
    try:
        os.killpg(group, 0)
        return True
    except ProcessLookupError:
        return False
    except PermissionError:
        return True


def _signal_group(group: int, selected: int) -> None:
    try:
        os.killpg(group, selected)
    except ProcessLookupError:
        pass


def _wait_group_empty(group: int, seconds: float) -> bool:
    deadline = time.monotonic() + seconds
    while _group_exists(group):
        if time.monotonic() >= deadline:
            return False
        time.sleep(0.01)
    return True


def run_bounded(argv: list[str], *, timeout_seconds: float,
                env_delta: dict[str, str] | None = None) -> dict[str, Any]:
    """Run one command in its own process group with a hard deadline."""
    _require(os.name == "posix", "bounded process-group cleanup requires a POSIX host")
    environment = os.environ.copy()
    environment["PYTHONDONTWRITEBYTECODE"] = "1"
    environment.update(env_delta or {})
    started = time.monotonic()
    timed_out = False
    return_code: int | None = None
    stdout = b""
    stderr = b""
    group_empty = True
    process: subprocess.Popen[bytes] | None = None
    try:
        process = subprocess.Popen(argv, cwd=ROOT, env=environment, stdout=subprocess.PIPE,
                                   stderr=subprocess.PIPE, start_new_session=True)
        try:
            stdout, stderr = process.communicate(timeout=timeout_seconds)
        except subprocess.TimeoutExpired:
            timed_out = True
            _signal_group(process.pid, signal.SIGTERM)
            try:
                stdout, stderr = process.communicate(timeout=0.5)
            except subprocess.TimeoutExpired:
                _signal_group(process.pid, signal.SIGKILL)
                try:
                    stdout, stderr = process.communicate(timeout=2.0)
                except subprocess.TimeoutExpired as error:
                    stdout = error.stdout or b""
                    stderr = error.stderr or b""
            group_empty = _wait_group_empty(process.pid, 0.5)
            if not group_empty:
                _signal_group(process.pid, signal.SIGKILL)
                group_empty = _wait_group_empty(process.pid, 1.0)
        else:
            return_code = process.returncode
            if _group_exists(process.pid):
                _signal_group(process.pid, signal.SIGTERM)
                group_empty = _wait_group_empty(process.pid, 0.2)
                if not group_empty:
                    _signal_group(process.pid, signal.SIGKILL)
                    group_empty = _wait_group_empty(process.pid, 1.0)
    except OSError as error:
        stderr = str(error).encode("utf-8", errors="replace")
        return_code = 127
    if process is not None and return_code is None:
        try:
            process.wait(timeout=0.5)
        except subprocess.TimeoutExpired:
            pass
        return_code = process.returncode
    if not group_empty:
        stderr += b"process group remained after bounded termination\n"
    return {"return_code": return_code, "timed_out": timed_out,
            "seconds": round(time.monotonic() - started, 2),
            "stdout": stdout, "stderr": stderr, "process_group_empty": group_empty}


# ---- per-command checks -------------------------------------------------------

def junit_problems(data: bytes, expected: list[str]) -> dict[str, Any]:
    """Every expected CTest name ran once and passed; the count equals the block."""
    try:
        root = ET.fromstring(data)
    except ET.ParseError as error:
        raise Refusal("JUnit is malformed") from error
    cases = list(root.iter("testcase"))
    names = [case.attrib.get("name", "") for case in cases]
    _require(len(names) == len(set(names)), "JUnit lists a test case twice")
    missing = sorted(set(expected) - set(names))
    extra = sorted(set(names) - set(expected))
    _require(not missing, "JUnit lacks the Phase 12 test(s): " + ", ".join(missing[:4]))
    _require(not extra, "JUnit lists a test outside the Phase 12 inventory: " + ", ".join(extra[:4]))
    _require(len(names) == len(expected),
             f"JUnit has {len(names)} testcases, the PHASE12_TESTS block names {len(expected)}")
    seconds: dict[str, float] = {}
    for case in cases:
        name = case.attrib["name"]
        _require(case.attrib.get("status") == "run" and
                 not any(child.tag in {"failure", "error", "skipped"} for child in case),
                 f"JUnit records {name} as failed, skipped or not run")
        try:
            seconds[name] = round(float(case.attrib.get("time", "")), 3)
        except ValueError as error:
            raise Refusal(f"JUnit time of {name} is not a number") from error
    return {"testcases": len(names), "seconds": dict(sorted(seconds.items())),
            "seconds_sum": round(sum(seconds.values()), 2)}


def gate_details(stdout: bytes) -> dict[str, Any]:
    """The per-step seconds of the gate summary and the CTest wall seconds."""
    text = stdout.decode("utf-8", errors="replace")
    _require(re.search(r"^\[gate\] PASS$", text, flags=re.MULTILINE) is not None,
             "the gate did not print its PASS line")
    steps = {name: int(sec) for name, sec in
             re.findall(r"^\[gate\]   ([a-z0-9-]+) ([0-9]+)s$", text, flags=re.MULTILINE)}
    for required in ("build", "test-inventory", "ctest", "core-lint"):
        _require(required in steps, f"the gate summary lacks the {required} step")
    total = re.findall(r"^\[gate\] total ([0-9]+)s$", text, flags=re.MULTILINE)
    wall = re.findall(r"^Total Test time \(real\) =\s+([0-9.]+) sec$", text, flags=re.MULTILINE)
    _require(len(total) == 1 and len(wall) == 1, "the gate output lacks its total or CTest wall")
    return {"steps": dict(sorted(steps.items())), "gate_total_seconds": int(total[0]),
            "ctest_wall_seconds": float(wall[0])}


def _ci_selftest_details(stdout: bytes) -> dict[str, Any]:
    text = stdout.decode("utf-8", errors="replace")
    found = re.findall(r"^check-ci-yml selftest: cases=([0-9]+) failures=0$", text,
                       flags=re.MULTILINE)
    _require(len(found) == 1, "the CI scanner selftest printed no clean summary line")
    _require(int(found[0]) >= CI_SELFTEST_MIN_CASES,
             f"the CI scanner selftest ran {found[0]} cases, fewer than {CI_SELFTEST_MIN_CASES}")
    return {"cases": int(found[0])}


def _inventory_details(stdout: bytes) -> dict[str, Any]:
    text = stdout.decode("utf-8", errors="replace")
    found = re.findall(r"^test inventory PASS preset=gate count=([0-9]+)$", text,
                       flags=re.MULTILINE)
    _require(len(found) == 1 and int(found[0]) > 0, "the test inventory check did not pass")
    return {"count": int(found[0])}


def _sweep_details(stdout: bytes) -> dict[str, Any]:
    text = stdout.decode("utf-8", errors="replace")
    found = re.findall(r"^sweep: ([0-9]+) shared lines, ([0-9]+) differences, "
                       r"([0-9]+) head-only lines$", text, flags=re.MULTILINE)
    _require(len(found) == 1, "the sweep printed no summary line")
    shared, differences, head_only = (int(value) for value in found[0])
    _require(differences == 0, f"the digest sweep reports {differences} differences")
    _require(head_only == 0, f"the digest sweep reports {head_only} head-only lines")
    _require(shared == SWEEP_SHARED_LINES,
             f"the digest sweep compared {shared} lines, the pinned coverage is {SWEEP_SHARED_LINES}")
    return {"shared_lines": shared, "differences": differences, "head_only_lines": head_only}


def _cases_listed() -> list[str]:
    """The case names of tests/installed-consumer/cases.txt (lines that start with a letter)."""
    text = _read(ROOT / CASES_SUBPATH, 1024 * 1024).decode("utf-8", errors="strict")
    cases = sorted(line for line in text.splitlines()
                   if re.fullmatch(r"[a-z][a-z0-9-]*", line) is not None)
    _require(bool(cases) and len(cases) == len(set(cases)),
             "tests/installed-consumer/cases.txt lists no case or a case twice")
    return cases


def _sanitize_details(stdout: bytes, mode: str) -> dict[str, Any]:
    """The sanitizer lane of check-install.sh: every case ok, the instrumented side proven."""
    _require(mode in ("shipped", "instrumented"), "unknown sanitizer lane mode")
    text = stdout.decode("utf-8", errors="replace")
    _require(re.search(r"^check-install: sanitize [a-z]+: case [a-z0-9-]+ FAILED", text,
                       flags=re.MULTILINE) is None, f"the {mode} sanitizer lane reports a failed case")
    cases = re.findall(rf"^check-install: sanitize {mode}: case ([a-z0-9-]+) ok, ", text,
                       flags=re.MULTILINE)
    _require(sorted(cases) == _cases_listed(),
             f"the {mode} sanitizer lane did not run exactly the cases of cases.txt")
    refs = re.findall(rf"^check-install: sanitize {mode}: AddressSanitizer runtime references: "
                      r"archive ([0-9]+), consumer ([0-9]+)$", text, flags=re.MULTILINE)
    _require(len(refs) == 1, f"the {mode} sanitizer lane printed no runtime reference line")
    archive, consumer = (int(value) for value in refs[0])
    _require(consumer > 0, f"the {mode} lane's consumer is not instrumented")
    if mode == "shipped":
        _require(archive == 0, "the shipped lane's archive is instrumented, not as shipped")
    else:
        _require(archive > 0, "the instrumented lane's archive is not instrumented")
    ok = re.findall(rf"^check-install: sanitize {mode} ok: every case of cases.txt, sequence "
                    r"with --steps ([0-9]+) --digest-stride ([0-9]+), [0-9]+ s in all$", text,
                    flags=re.MULTILINE)
    _require(len(ok) == 1, f"the {mode} sanitizer lane printed no clean summary line")
    steps, stride = (int(value) for value in ok[0])
    _require(steps == SANITIZE_STEPS,
             f"the {mode} sanitizer lane ran {steps} sequence steps, the pinned run is {SANITIZE_STEPS}")
    return {"cases": len(cases), "archive_asan_references": archive,
            "consumer_asan_references": consumer, "sequence_steps": steps,
            "digest_stride": stride}


def _tsan_details(stdout: bytes) -> dict[str, Any]:
    text = stdout.decode("utf-8", errors="replace")
    refs = re.findall(r"^check-install: tsan: ThreadSanitizer runtime references: "
                      r"archive ([0-9]+), consumer ([0-9]+)$", text, flags=re.MULTILINE)
    _require(len(refs) == 1, "the TSan lane printed no runtime reference line")
    archive, consumer = (int(value) for value in refs[0])
    _require(archive > 0 and consumer > 0,
             "the TSan lane's library and consumer must both be instrumented")
    digests = re.findall(r"^check-install: tsan ok: .* both digests ([0-9a-f]{64});", text,
                         flags=re.MULTILINE)
    _require(len(digests) == 1 and digests[0] == COMPOSITE_DIGEST,
             "the TSan lane's thread digests differ from the pinned composite digest")
    return {"archive_tsan_references": archive, "consumer_tsan_references": consumer,
            "digest": digests[0]}


def _fresh_archive_details(stdout: bytes) -> dict[str, Any]:
    text = stdout.decode("utf-8", errors="replace")
    archived = re.findall(r"^check-install: fresh-archive: archive of ([0-9a-f]{40}) "
                          r"\(([0-9]+) files\)", text, flags=re.MULTILINE)
    _require(len(archived) == 1, "the fresh-archive lane did not name the archived commit")
    ids = re.findall(r"^check-install: fresh-archive: installed archive build id "
                     r"(t64-build-v1-[0-9a-f]{64})$", text, flags=re.MULTILINE)
    _require(len(ids) == 1, "the fresh-archive lane printed no installed build id")
    cases = sorted(re.findall(r"^check-install: fresh-archive: case ([a-z0-9-]+) ok \(", text,
                              flags=re.MULTILINE))
    _require(cases == ["composite", "smoke"],
             "the fresh-archive lane did not run exactly the smoke and composite cases")
    return {"archive_commit": archived[0][0], "archive_files": int(archived[0][1]),
            "build_id": ids[0], "cases": cases}


def _freeze_details(stdout: bytes) -> dict[str, Any]:
    """The freeze check's summary line must equal the machine-read block of the record."""
    text = stdout.decode("utf-8", errors="replace")
    found = re.findall(r"^abi-freeze: headers=([0-9]+) abi=([0-9.]+) package=([0-9.]+) "
                       r"symbols=([0-9]+) layout=([0-9]+)/([0-9]+)/([0-9]+) holes=([0-9]+) "
                       r"statuses=([0-9]+) stop_reasons=([0-9]+)$", text, flags=re.MULTILINE)
    _require(len(found) == 1, "the freeze check printed no summary line")
    headers, abi, package, symbols, structs, members, constants, holes, statuses, stops = found[0]
    block = freeze_binding()["block"]
    printed = {"abi_version": abi, "package_version": package,
               "public_function_count": symbols, "layout_structs": structs,
               "layout_members": members, "layout_constants": constants,
               "padding_holes": holes, "status_count": statuses, "stop_reason_count": stops}
    for key, value in printed.items():
        _require(block.get(key) == value,
                 f"the freeze check measured {key} {value}, the record block states {block.get(key)}")
    _require(headers == "1", f"the installed tree holds {headers} headers, the candidate has one")
    return {"printed": printed, "headers": int(headers)}


def _sdl_details(stdout: bytes) -> dict[str, Any]:
    """The SDL lane's verdict: exactly one of "pass" and "skipped", never merged.

    pass: the line "[host-sdl] PASS" with the lane's own smoke lines (version, the two dummy
    drivers, the mapping rows all matched, title, blit, frames, audio). skipped: exactly the
    recorded skip line. Neither verdict, both, a [host-sdl] FAIL line or a missing smoke
    line is refused, so a skip is never recorded as a pass and a found SDL3 with a failing
    smoke never records anything.
    """
    text = stdout.decode("utf-8", errors="replace")
    lines = [line for line in text.splitlines() if line.startswith("[host-sdl]")]
    _require(not any(line.startswith("[host-sdl] FAIL") for line in lines),
             "the SDL lane reports a failed smoke")
    passed = [line for line in lines if line == SDL_PASS_LINE]
    skipped = [line for line in lines if line.startswith("[host-sdl] SKIP")]
    _require(len(passed) + len(skipped) == 1,
             "the SDL lane printed neither or both of its pass and skip verdict lines")
    if skipped:
        _require(skipped[0] == SDL_SKIP_LINE,
                 "the SDL lane's skip line is not the recorded skip line")
        return {"status": SDL_STATUS_SKIPPED, "skip_line": skipped[0],
                "sc2_virtual_joystick": SC2_NOT_CLOSED}
    required = {"sdl_version": r"^\[host-sdl\] sdl ([0-9]+\.[0-9]+\.[0-9]+)$",
                "video_driver": r"^\[host-sdl\] video-driver (dummy)$",
                "audio_driver": r"^\[host-sdl\] audio-driver (dummy)$",
                "mapping_rows": r"^\[host-sdl\] mapping rows ([0-9]+/[0-9]+)$",
                "frames": r"^\[host-sdl\] frames ([0-9]+)$"}
    found: dict[str, str] = {}
    for key, pattern in required.items():
        values = re.findall(pattern, text, flags=re.MULTILINE)
        _require(len(values) == 1, f"the SDL lane printed no clean {key.replace('_', ' ')} line")
        found[key] = values[0]
    for line in ("title ok", "blit ok", "audio ok"):
        _require(f"[host-sdl] {line}" in lines,
                 f"the SDL lane did not print its '{line}' smoke line")
    matched, total = (int(value) for value in found["mapping_rows"].split("/"))
    _require(matched == total and total > 0, "the SDL lane's mapping rows did not all match")
    _require(int(found["frames"]) > 0, "the SDL lane's smoke presented no frame")
    return {"status": SDL_STATUS_PASS, "skip_line": None, "sdl_version": found["sdl_version"],
            "mapping_rows": found["mapping_rows"], "frames": int(found["frames"]),
            "sc2_virtual_joystick": SC2_CLOSED}


def _mutants_details(stdout: bytes) -> dict[str, Any]:
    """The mutant table of scripts/p12-mutants.py --run: 12 mutants killed, both controls as expected."""
    text = stdout.decode("utf-8", errors="replace")
    rows = re.findall(r"^(P12-[A-Z0-9-]+) (KILLED|SURVIVED|INVALID) (KILLED|SURVIVED|INVALID) "
                      r"([0-9.]+) (\S+)$", text, flags=re.MULTILINE)
    mutants = {ident: (expected, result, killer) for ident, expected, result, _, killer in rows
               if re.fullmatch(r"P12-[PT][0-9]{2}", ident)}
    controls = {ident: result for ident, expected, result, _, _ in rows
                if ident in MUTANT_CONTROLS and expected == result}
    _require(len(mutants) == MUTANT_COUNT,
             f"the mutant run listed {len(mutants)} mutants, the pinned table has {MUTANT_COUNT}")
    survivors = sorted(ident for ident, (expected, result, _) in mutants.items()
                       if expected != "KILLED" or result != "KILLED")
    _require(not survivors, "the mutant run did not kill: " + ", ".join(survivors[:4]))
    _require(controls == MUTANT_CONTROLS,
             "the mutant run's two controls (equivalent survives, non-compiling invalid) differ")
    return {"mutants": len(mutants), "killed": len(mutants),
            "killing_tests": {ident: killer for ident, (_, _, killer) in sorted(mutants.items())},
            "controls": dict(sorted(controls.items()))}


def command_details(spec: dict[str, Any], stdout: bytes, stderr: bytes,
                    directory: Path) -> dict[str, Any] | None:
    """Pass marker and special checks of one command; the details it adds."""
    if spec["marker"] is not None:
        _require(re.search(spec["marker"].encode(), stdout + b"\n" + stderr,
                           flags=re.MULTILINE) is not None,
                 f"the command output lacks its pass marker: {spec['marker']}")
    check = spec["check"]
    if check is None:
        return None
    if check == "gate":
        return gate_details(stdout)
    if check == "ci-selftest":
        return _ci_selftest_details(stdout)
    if check == "inventory":
        return _inventory_details(stdout)
    if check == "sweep":
        return _sweep_details(stdout)
    if check.startswith("sanitize:"):
        return _sanitize_details(stdout, check.partition(":")[2])
    if check == "tsan":
        return _tsan_details(stdout)
    if check == "fresh-archive":
        return _fresh_archive_details(stdout)
    if check == "freeze":
        return _freeze_details(stdout)
    if check == "sdl-lane":
        return _sdl_details(stdout)
    if check == "mutants":
        return _mutants_details(stdout)
    if check.startswith("junit:"):
        data = _read(directory / check.partition(":")[2], JUNIT_MAX_BYTES)
        return {**junit_problems(data, [*phase12_tests(), *FIXTURE_CLOSURE]),
                "junit_sha256": _sha(data)}
    raise Refusal(f"unknown command check: {check}")


# ---- records ------------------------------------------------------------------

def _expand_text(value: str, directory: Path) -> str:
    return value.replace("{record}", str(directory)).replace("{root}", str(ROOT))


def _expand(argv: list[str], directory: Path) -> list[str]:
    return [_expand_text(item, directory) for item in argv]


def _expand_env(env: dict[str, str], directory: Path) -> dict[str, str]:
    return {name: _expand_text(value, directory) for name, value in env.items()}


def _private_root_ready() -> Path:
    root = _private_root()
    root.parent.mkdir(parents=True, exist_ok=True)
    if root.exists() or root.is_symlink():
        _require(root.is_dir() and not root.is_symlink(), "the private root is unsafe")
        _require(root.lstat().st_mode & 0o077 == 0,
                 "the private root is accessible to other users")
    else:
        root.mkdir(mode=0o700)
        root.chmod(0o700)
    return root


def _write_private(path: Path, payload: bytes) -> None:
    with path.open("xb") as stream:
        stream.write(payload)
    path.chmod(0o600)


def _utc_now() -> str:
    return datetime.now(timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")


def _load() -> list[float]:
    try:
        return [round(value, 2) for value in os.getloadavg()]
    except OSError:
        return []


def _platform() -> str:
    if sys.platform == "darwin":
        return "macos"
    if sys.platform.startswith("linux"):
        return "linux"
    raise Refusal("the host platform is unsupported")


def native_qualify(*, rehearsal: bool) -> Path:
    """Run every stage in order and write one private record (never on failure)."""
    final = not rehearsal
    bases = read_bases(ROOT / PIN_IMPACT_SUBPATH, final=final)
    head = _head()
    snapshot = source_snapshot(bases[WAVE0_LABEL])
    drift = qualification_drift(bases) if final else []
    _require(not drift, "bound paths changed since the qualification base: " + ", ".join(drift[:4]))
    inventory = inventory_snapshot()
    freeze = freeze_binding()
    table = _stage_table(bases)
    root = _private_root_ready()
    stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")
    directory = root / f"{stamp}-{head[:8]}"
    _require(not directory.exists() and not directory.is_symlink(),
             "the record directory already exists")
    directory.mkdir(mode=0o700)
    steps_dir = directory / "steps"
    steps_dir.mkdir(mode=0o700)
    started = _utc_now()
    load_start = _load()
    started_clock = time.monotonic()
    stages: list[dict[str, Any]] = []
    for stage in table:
        stage_record: dict[str, Any] = {
            "name": stage["name"], "derivation": stage["derivation"],
            "artifacts": stage["artifacts"],
            "limit_seconds": stage["limit_seconds"], "commands": [], "details": {}}
        for index, spec in enumerate(stage["commands"]):
            outcome = run_bounded(_expand(spec["argv"], directory),
                                  timeout_seconds=spec["limit_seconds"],
                                  env_delta=_expand_env(spec["env"], directory))
            stem = f"{stage['name']}.{index}"
            _write_private(steps_dir / f"{stem}.stdout.log", outcome["stdout"])
            _write_private(steps_dir / f"{stem}.stderr.log", outcome["stderr"])
            _require(outcome["timed_out"] is False and outcome["process_group_empty"] is True,
                     f"stage {stage['name']} command {index} timed out or left a process group "
                     f"(limit {spec['limit_seconds']} s)")
            _require(outcome["return_code"] == spec["expect_exit"],
                     f"stage {stage['name']} command {index} exited {outcome['return_code']}, "
                     f"expected {spec['expect_exit']} (see {PRIVATE_SUBPATH}/{directory.name}/steps)")
            details = command_details(spec, outcome["stdout"], outcome["stderr"], directory)
            if details is not None:
                stage_record["details"][str(index)] = details
            stage_record["commands"].append({
                "argv": spec["argv"], "env": spec["env"], "expect_exit": spec["expect_exit"],
                "limit_seconds": spec["limit_seconds"],
                "measured_seconds": spec["measured_seconds"], "marker": spec["marker"],
                "check": spec["check"], "return_code": outcome["return_code"],
                "timed_out": False, "seconds": outcome["seconds"],
                "stdout_bytes": len(outcome["stdout"]), "stdout_sha256": _sha(outcome["stdout"]),
                "stderr_bytes": len(outcome["stderr"]), "stderr_sha256": _sha(outcome["stderr"]),
            })
            _require(outcome["seconds"] <= spec["limit_seconds"],
                     f"stage {stage['name']} command {index} ran over its limit")
        stage_record["seconds"] = round(sum(c["seconds"] for c in stage_record["commands"]), 2)
        stages.append(stage_record)
        _require(source_snapshot(bases[WAVE0_LABEL]) == snapshot,
                 f"source inputs changed during stage {stage['name']}")
        print(f"qualify-phase12: stage {stage['name']} ok "
              f"({stage_record['seconds']} s of {stage['limit_seconds']} s)", flush=True)
    identity = artifact_identity(_artifact_names(table))
    cross_checks(head, stages, identity)
    _require(freeze_binding() == freeze, "the freeze record or a golden changed during the run")
    sdl = sdl_summary(stages)
    record = {
        "schema": SCHEMA, "schema_version": SCHEMA_VERSION, "status": "complete",
        "record_id": directory.name, "rehearsal": bool(rehearsal),
        "statement": REHEARSAL_STATEMENT if rehearsal else None,
        "tier": TIER, "claims": dict(CLAIMS),
        "commit_sha": head, "wave_bases": bases,
        "qualification_drift_paths": drift,
        "source_snapshot": snapshot, "inventory": inventory,
        "freeze_record": freeze,
        "artifact_identity": identity,
        "stages": stages,
        "sdl_lane_status": sdl["status"],
        "sc2_virtual_joystick": sdl["sc2_virtual_joystick"],
        "host": {"platform": _platform(), "load_start": load_start, "load_end": _load()},
        "started_utc": started, "finished_utc": _utc_now(),
        "total_seconds": round(time.monotonic() - started_clock, 2),
    }
    _require(source_snapshot(bases[WAVE0_LABEL]) == snapshot,
             "source inputs changed before the record could be sealed")
    payload = json.dumps(record, sort_keys=True, separators=(",", ":")).encode() + b"\n"
    _write_private(directory / RECORD_NAME, payload)
    return directory / RECORD_NAME


def _verify_stage(stage: Any, expected: dict[str, Any], directory: Path) -> None:
    name = expected["name"]
    _require(isinstance(stage, dict) and stage.get("name") == name and
             stage.get("limit_seconds") == expected["limit_seconds"] and
             stage.get("derivation") == expected["derivation"] and
             stage.get("artifacts") == expected["artifacts"] and
             isinstance(stage.get("commands"), list) and
             len(stage["commands"]) == len(expected["commands"]) and
             isinstance(stage.get("details"), dict),
             f"stage {name} differs from the stage table")
    seconds = 0.0
    for index, (got, spec) in enumerate(zip(stage["commands"], expected["commands"])):
        _require(isinstance(got, dict) and got.get("argv") == spec["argv"] and
                 got.get("env") == spec["env"] and got.get("expect_exit") == spec["expect_exit"] and
                 got.get("limit_seconds") == spec["limit_seconds"] and
                 got.get("measured_seconds") == spec["measured_seconds"] and
                 got.get("marker") == spec["marker"] and got.get("check") == spec["check"],
                 f"stage {name} command {index} differs from the stage table")
        _require(got.get("return_code") == spec["expect_exit"] and got.get("timed_out") is False,
                 f"stage {name} command {index} failed or timed out")
        took = got.get("seconds")
        _require(isinstance(took, (int, float)) and not isinstance(took, bool) and
                 0 <= took <= spec["limit_seconds"],
                 f"stage {name} command {index} ran over its limit")
        seconds += took
        stem = f"{name}.{index}"
        for stream in ("stdout", "stderr"):
            data = _read(directory / "steps" / f"{stem}.{stream}.log")
            _require(got.get(f"{stream}_bytes") == len(data) and
                     got.get(f"{stream}_sha256") == _sha(data),
                     f"stage {name} command {index} {stream} log was changed or truncated")
        stdout = _read(directory / "steps" / f"{stem}.stdout.log")
        stderr = _read(directory / "steps" / f"{stem}.stderr.log")
        details = command_details(spec, stdout, stderr, directory)
        _require(stage["details"].get(str(index)) == details if details is not None
                 else str(index) not in stage["details"],
                 f"stage {name} command {index} details differ from its retained output")
    _require(stage.get("seconds") == round(seconds, 2),
             f"stage {name} seconds differ from the sum of its commands")


def verify_record(path: Path, *, rehearsal: bool) -> dict[str, Any]:
    """Re-check a record against the current tree and its own retained logs."""
    _require(not path.is_symlink(), "the record path is a symlink")
    path = path.resolve()
    _require(_under(path, _private_root()) and path.name == RECORD_NAME and path.is_file(),
             "the record is outside the private qualification root")
    record = _json(path)
    _require(isinstance(record, dict) and record.get("schema") == SCHEMA and
             record.get("schema_version") == SCHEMA_VERSION and
             record.get("status") == "complete" and
             record.get("record_id") == path.parent.name,
             "the record is not a complete Phase 12 qualification record")
    recorded_rehearsal = record.get("rehearsal")
    _require(isinstance(recorded_rehearsal, bool), "the record lacks its rehearsal label")
    _require(not (recorded_rehearsal and not rehearsal),
             "a rehearsal record is not final evidence; it is refused as final")
    _require(not (rehearsal and not recorded_rehearsal),
             "a final record was presented as a rehearsal")
    _require(record.get("statement") == (REHEARSAL_STATEMENT if rehearsal else None),
             "the record statement differs from its rehearsal label")
    # Every claim must be the JSON boolean the table states, by identity: 0 == False and
    # 1 == True in Python, so a plain dict comparison would accept a record that says
    # release 0 or final_abi 1 (a defect of the Phase 10 copy that the claims-pinned case
    # of the hermetic test showed). final_abi is the one true claim (bound at ABI 1.0).
    claims = record.get("claims")
    _require(record.get("tier") == TIER and isinstance(claims, dict) and
             sorted(claims) == sorted(CLAIMS) and
             all(claims[key] is value for key, value in CLAIMS.items()),
             f"the record tier or claims differ from '{TIER}' without hardware, oracle, "
             "release, real-time or LibFuturo-adapter claims and with final_abi true only "
             "as the ABI 1.0 binding")
    commit = record.get("commit_sha")
    _require(isinstance(commit, str) and HEX40.fullmatch(commit) is not None and
             _git_ok(["merge-base", "--is-ancestor", commit, _head()]),
             "the recorded commit is malformed or not an ancestor of HEAD")
    bases = read_bases(ROOT / PIN_IMPACT_SUBPATH, final=not rehearsal)
    _require(record.get("wave_bases") == bases, "the recorded wave bases differ from PIN-IMPACT.md")
    drift = qualification_drift(bases) if not rehearsal else []
    _require(not drift, "bound paths changed since the qualification base: " + ", ".join(drift[:4]))
    _require(record.get("qualification_drift_paths") == drift,
             "the recorded qualification drift differs from the current tree")
    snapshot = source_snapshot(bases[WAVE0_LABEL])
    _require(record.get("source_snapshot") == snapshot,
             "bound source inputs differ from the recorded snapshot")
    _require(record.get("inventory") == inventory_snapshot(),
             "the Phase 12 test inventory differs from the recorded one")
    table = _stage_table(bases)
    stages = record.get("stages")
    _require(isinstance(stages, list), "the record lacks its stage list")
    recorded_names = [item.get("name") if isinstance(item, dict) else None for item in stages]
    wanted = [item["name"] for item in table]
    missing = [name for name in wanted if name not in recorded_names]
    _require(not missing, "the record lacks stage(s): " + ", ".join(missing))
    _require(recorded_names == wanted, "the record stage list differs from the stage table")
    for stage, expected in zip(stages, table):
        _verify_stage(stage, expected, path.parent)
    identity = artifact_identity(_artifact_names(table))
    _require(record.get("artifact_identity") == identity,
             "the tested artifact identity differs from the recorded build ids")
    cross_checks(commit, stages, identity)
    _require(record.get("freeze_record") == freeze_binding(),
             "the freeze record or one of its four goldens differs from the recorded binding")
    sdl = sdl_summary(stages)
    _require(record.get("sdl_lane_status") == sdl["status"] and
             record.get("sc2_virtual_joystick") == sdl["sc2_virtual_joystick"],
             "the recorded SDL lane status or sc2_virtual_joystick field differs from the lane's "
             "own retained output")
    return record


# ---- command line -------------------------------------------------------------

def _relative(path: Path) -> str:
    try:
        return path.resolve().relative_to(ROOT.resolve()).as_posix()
    except ValueError:
        return path.name


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawDescriptionHelpFormatter)
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument("--native", action="store_true",
                      help="run every stage and write one private record")
    mode.add_argument("--verify", type=Path, metavar="RECORD",
                      help="re-check a record against the current tree")
    parser.add_argument("--rehearsal", action="store_true",
                        help="label a rehearsal record (native) or accept one (verify); "
                             "a rehearsal is never final evidence")
    args = parser.parse_args()
    try:
        if args.native:
            record = native_qualify(rehearsal=args.rehearsal)
            print("qualify-phase12: native qualification passed; private record at "
                  f"{_relative(record)}")
            summary = _json(record)
        else:
            summary = verify_record(args.verify, rehearsal=args.rehearsal)
            print("qualify-phase12: record verified against the current tree: "
                  f"{_relative(args.verify)}")
        print(f"qualify-phase12: sdl-lane status: {summary['sdl_lane_status']}; "
              f"sc2_virtual_joystick: {summary['sc2_virtual_joystick']}")
        if args.rehearsal:
            print(f"qualify-phase12: {REHEARSAL_STATEMENT}")
        return 0
    except (OSError, UnicodeDecodeError, json.JSONDecodeError, Refusal, KeyError,
            TypeError, ValueError, AssertionError, subprocess.TimeoutExpired) as error:
        print(f"qualify-phase12: refused original evidence: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
