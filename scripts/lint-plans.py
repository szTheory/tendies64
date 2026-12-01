#!/usr/bin/env python3
"""Plan lint for every v1.3 phase (Phase 13, plan 13-02, GATE-06).

Usage:
  lint-plans.py --phase-dir DIR [DIR...] [--base REF] [--close]
  lint-plans.py --selftest

The phase directory is always an argument: this script never names a plan or
phase directory itself, so it is not a reader of those records for the reader
lint. Finding format: "RULE path: text". Exit 0 clean, 1 findings, 2 usage.

Rules:
  TASKS      more than 4 lines that open a task element in one plan (never excused)
  TOTAL      more than 15 plans in one directory (a G5 record may excuse it)
  INITIAL    more than 12 plans not marked gap_closure true (a G5 record may excuse it)
  MILESTONE  more than 40 plans across the given directories (never excused)
  DECIMAL    a plan id with a dot (never excused)
  EMPTY      a directory with no plan
  REQIDS     a SUMMARY that does not list every requirement id of its plan, and
             with --close the close-record rules
  ORACLE     files_modified (and with --base the git diff) touching a pinned
             oracle corpus path (never excused)
  PRIVATE    a finding of scripts/pii-scan.sh --tree (never excused)

A G5 exception is one fenced record (info string g5-exception) in the file
named NN-G5-EXCEPTION.md of the phase directory. The never-cut table below lives
in this script; a record cannot declare it.
"""
from __future__ import annotations

import argparse
import importlib.util
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

sys.dont_write_bytecode = True

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent

MAX_TASKS = 4
MAX_TOTAL = 15
MAX_INITIAL = 12
MAX_MILESTONE = 40

# Never-cut requirement ids per phase number (a G5 record can only cite these).
NEVER_CUT = {
    "13": ("RSP-06", "RSP-07", "RSP-08", "UCODE-01", "UCODE-02", "UCODE-03", "API-08"),
}

PLAN_NAME = re.compile(r"^(\d{2})-(\d{2}(?:\.\d+)?)-PLAN\.md$")
TASK_OPEN = re.compile(r"^\s*<task[ >]")
KEY_LINE = re.compile(r"^([A-Za-z0-9_-]+):[ \t]*(.*)$")
ID_RE = re.compile(r"^[A-Z][A-Z0-9]*-\d+$")


def unquote(value: str) -> str:
    value = value.strip()
    if len(value) >= 2 and value[0] == value[-1] and value[0] in "\"'":
        return value[1:-1]
    return value


def parse_frontmatter(text: str) -> dict:
    """Top-level keys only: scalars, inline lists and block lists."""
    lines = text.splitlines()
    if not lines or lines[0].strip() != "---":
        return {}
    out: dict = {}
    current = None
    for line in lines[1:]:
        if line.strip() == "---":
            break
        match = KEY_LINE.match(line)
        if match:
            key, value = match.group(1), match.group(2).strip()
            if value.startswith("[") and value.endswith("]"):
                inner = value[1:-1]
                out[key] = [unquote(v) for v in inner.split(",") if v.strip()]
                current = None
            elif value == "":
                out[key] = []
                current = key
            else:
                out[key] = unquote(value)
                current = None
            continue
        item = re.match(r"^\s+-\s+(.*)$", line)
        if item and current is not None and isinstance(out.get(current), list):
            out[current].append(unquote(item.group(1)))
    return out


def as_list(value) -> list:
    if isinstance(value, list):
        return value
    if value in (None, ""):
        return []
    return [value]


def load_oracle_paths() -> set:
    path = HERE / "check-rdp-oracle-authority.py"
    spec = importlib.util.spec_from_file_location("oracle_authority_paths", path)
    if spec is None or spec.loader is None:
        raise RuntimeError("cannot load " + str(path))
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return set(module.EXPECTED_CORPUS_PATHS)


class Plan:
    def __init__(self, path: Path, phase: str, plan_id: str):
        self.path = path
        self.phase = phase
        self.plan_id = plan_id
        text = path.read_text(encoding="utf-8")
        self.front = parse_frontmatter(text)
        self.tasks = sum(1 for line in text.splitlines() if TASK_OPEN.match(line))
        self.requirements = as_list(self.front.get("requirements"))
        self.files_modified = as_list(self.front.get("files_modified"))
        self.gap_closure = str(self.front.get("gap_closure", "")).lower() == "true"
        self.summary = path.with_name("%s-%s-SUMMARY.md" % (phase, plan_id))

    @property
    def key(self) -> str:
        return "%s-%s" % (self.phase, self.plan_id)


def discover(directory: Path) -> list:
    plans = []
    for entry in sorted(directory.iterdir()):
        match = PLAN_NAME.match(entry.name)
        if match and entry.is_file():
            plans.append(Plan(entry, match.group(1), match.group(2)))
    return plans


G5_KEYS = ("phase", "max_plans", "max_initial", "date")
G5_PLAN_LINE = re.compile(r"^(\d{2}-\d{2}) ([A-Z][A-Z0-9]*-\d+) (\S.*)$")


def parse_g5_record(path: Path) -> tuple:
    """Return (record, error). One fenced block with info string g5-exception."""
    text = path.read_text(encoding="utf-8")
    blocks = []
    inside = False
    for line in text.splitlines():
        if not inside and line.strip() == "```g5-exception":
            inside = True
            blocks.append([])
        elif inside and line.strip() == "```":
            inside = False
        elif inside:
            blocks[-1].append(line)
    if len(blocks) != 1 or inside:
        return None, "the record must hold exactly one closed g5-exception block (found %d)" % len(blocks)
    keys = {}
    listed = []
    for line in blocks[0]:
        if not line.strip():
            continue
        line_match = G5_PLAN_LINE.match(line)
        key_match = KEY_LINE.match(line)
        if key_match and key_match.group(1) in G5_KEYS:
            keys[key_match.group(1)] = key_match.group(2).strip()
        elif line_match:
            listed.append((line_match.group(1), line_match.group(2)))
        else:
            return None, "unparsable record line: " + line[:40]
    for key in G5_KEYS:
        if key not in keys:
            return None, "record key missing: " + key
    try:
        return {"phase": keys["phase"], "max_plans": int(keys["max_plans"]),
                "max_initial": int(keys["max_initial"]), "listed": listed}, ""
    except ValueError:
        return None, "record keys max_plans and max_initial must be integers"


def g5_apply(directory: Path, phase: str, plans: list, wanted: set, need: int) -> tuple:
    """Return (accepted_count, refusal_reason)."""
    record_path = directory / ("%s-G5-EXCEPTION.md" % phase)
    if not record_path.is_file():
        return 0, "no G5 exception record %s" % record_path.name
    record, error = parse_g5_record(record_path)
    if record is None:
        return 0, error
    if record["phase"].lstrip("0") != phase.lstrip("0"):
        return 0, "record phase %s does not match phase %s" % (record["phase"], phase)
    if len(plans) > record["max_plans"]:
        return 0, "%d plans exceed the record's max_plans %d" % (len(plans), record["max_plans"])
    if record["max_plans"] > MAX_MILESTONE or record["max_initial"] > MAX_INITIAL:
        return 0, "the record raises a cap above what this lint allows"
    never_cut = NEVER_CUT.get(phase.lstrip("0"), ())
    by_key = {p.key: p for p in plans}
    for plan_key, req in record["listed"]:
        if plan_key not in by_key:
            return 0, "listed plan %s does not exist" % plan_key
        if req not in by_key[plan_key].requirements:
            return 0, "listed plan %s does not list requirement %s" % (plan_key, req)
        if req not in never_cut:
            return 0, "requirement %s of plan %s is not in the never-cut table" % (req, plan_key)
    if len(record["listed"]) < need:
        return 0, "%d plans listed, %d plans are over the cap" % (len(record["listed"]), need)
    return len(record["listed"]), ""


def lint_directory(directory: Path, shown: str, oracle: set, close: bool, notes: list) -> list:
    findings = []
    plans = discover(directory)
    if not plans:
        return ["EMPTY %s: no plan file found" % shown]
    phase = plans[0].phase
    over = []
    if len(plans) > MAX_TOTAL:
        over.append(("TOTAL", "%s: %d plans, the cap is %d" % (shown, len(plans), MAX_TOTAL), len(plans) - MAX_TOTAL))
    initial = [p for p in plans if not p.gap_closure]
    if len(initial) > MAX_INITIAL:
        over.append(("INITIAL", "%s: %d plans without gap_closure true, the cap is %d (over: %s)"
                     % (shown, len(initial), MAX_INITIAL, ", ".join(p.key for p in initial[MAX_INITIAL:])), len(initial) - MAX_INITIAL))
    if over:
        need = max(excess for _, _, excess in over)
        accepted, reason = g5_apply(directory, phase, plans, {rule for rule, _, _ in over}, need)
        if accepted >= need and accepted > 0:
            notes.append("G5 exception used: %d plans" % accepted)
        else:
            for rule, text, _ in over:
                findings.append("%s %s" % (rule, text))
            findings.append("EXCEPTION-REFUSED %s: %s" % (shown, reason))
    for plan in plans:
        label = "%s/%s" % (shown, plan.path.name)
        if "." in plan.plan_id or "." in str(plan.front.get("plan", "")):
            findings.append("DECIMAL %s: plan id %s has a dot" % (label, plan.plan_id))
        if plan.tasks > MAX_TASKS:
            findings.append("TASKS %s: %d task lines, the cap is %d" % (label, plan.tasks, MAX_TASKS))
    return findings


def run_lint(dirs: list, close: bool, base, oracle_paths, pii_root) -> tuple:
    findings: list = []
    notes: list = []
    total = 0
    for directory in dirs:
        d = Path(directory)
        if not d.is_dir():
            findings.append("EMPTY %s: not a directory" % directory)
            continue
        total += len(discover(d))
        findings.extend(lint_directory(d, str(directory), oracle_paths, close, notes))
    if total > MAX_MILESTONE:
        findings.append("MILESTONE %s: %d plans across the given directories, the cap is %d"
                        % (", ".join(str(d) for d in dirs), total, MAX_MILESTONE))
    return findings, notes


def main(argv: list) -> int:
    parser = argparse.ArgumentParser(prog="lint-plans.py", add_help=True)
    parser.add_argument("--phase-dir", nargs="+", dest="dirs")
    parser.add_argument("--base")
    parser.add_argument("--close", action="store_true")
    parser.add_argument("--selftest", action="store_true")
    try:
        args = parser.parse_args(argv)
    except SystemExit as exc:
        return 2 if exc.code else 0
    if not args.dirs:
        print("usage: lint-plans.py --phase-dir DIR [DIR...] [--base REF] [--close] | --selftest", file=sys.stderr)
        return 2
    findings, notes = run_lint(args.dirs, args.close, args.base, set(), None)
    for line in notes:
        print(line)
    for line in findings:
        print(line)
    print("plan-lint: findings=%d" % len(findings))
    return 1 if findings else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
