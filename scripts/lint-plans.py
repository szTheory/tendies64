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


CLOSE_LINE = re.compile(r"^(PENDING|CLOSED|DEFERRED): ([A-Z][A-Z0-9]*-\d+) - (\S.*)$")


def roadmap_ids(roadmap: Path, phase: str) -> tuple:
    """Requirement ids of the phase block of the roadmap (found from the directory argument)."""
    if not roadmap.is_file():
        return None, "roadmap file not found next to the directory tree"
    inside = False
    for line in roadmap.read_text(encoding="utf-8").splitlines():
        head = re.match(r"^###\s+Phase\s+(\d+)\b", line)
        if head:
            inside = head.group(1).lstrip("0") == phase.lstrip("0")
            continue
        if inside and line.startswith("**Requirements**:"):
            return [i.strip() for i in line.split(":", 1)[1].split(",") if i.strip()], ""
    return None, "no requirements line for phase %s in the roadmap" % phase


def close_findings(directory: Path, shown: str, phase: str, completed_ids: set, partial_ids: set) -> list:
    findings = []
    records = sorted(directory.glob("*-CLOSE.md"))
    if len(records) != 1:
        return ["REQIDS %s: %d close records match *-CLOSE.md, exactly one is required" % (shown, len(records))]
    state = {"PENDING": set(), "CLOSED": set(), "DEFERRED": set()}
    for line in records[0].read_text(encoding="utf-8").splitlines():
        match = CLOSE_LINE.match(line)
        if match:
            state[match.group(1)].add(match.group(2))
    partial_only = partial_ids - completed_ids
    for ident in sorted(partial_only):
        if ident in state["CLOSED"]:
            findings.append("REQIDS %s: %s has a CLOSED line but is still only under requirements-partial" % (shown, ident))
        elif ident not in state["PENDING"] and ident not in state["DEFERRED"]:
            findings.append("REQIDS %s: %s is only under requirements-partial and has no PENDING line" % (shown, ident))
    for ident in sorted(state["PENDING"] & completed_ids):
        findings.append("REQIDS %s: %s has a PENDING line and is also listed in requirements-completed" % (shown, ident))
    wanted, error = roadmap_ids(directory.resolve().parent.parent / "ROADMAP.md", phase)
    if wanted is None:
        findings.append("REQIDS %s: %s" % (shown, error))
    else:
        covered = completed_ids | state["PENDING"] | state["DEFERRED"]
        for ident in wanted:
            if ident not in covered:
                findings.append("REQIDS %s: roadmap requirement %s is in no SUMMARY requirements-completed, "
                                "has no PENDING line and no DEFERRED line" % (shown, ident))
    return findings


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
                     % (shown, len(initial), MAX_INITIAL, ", ".join(p.key for p in initial[MAX_INITIAL:])),
                     len(initial) - MAX_INITIAL))
    if over:
        need = max(excess for _, _, excess in over)
        accepted, reason = g5_apply(directory, phase, plans, {rule for rule, _, _ in over}, need)
        if accepted >= need and accepted > 0:
            notes.append("G5 exception used: %d plans" % accepted)
        else:
            for rule, text, _ in over:
                findings.append("%s %s" % (rule, text))
            findings.append("EXCEPTION-REFUSED %s: %s" % (shown, reason))
    completed_ids: set = set()
    partial_ids: set = set()
    for plan in plans:
        label = "%s/%s" % (shown, plan.path.name)
        if "." in plan.plan_id or "." in str(plan.front.get("plan", "")):
            findings.append("DECIMAL %s: plan id %s has a dot" % (label, plan.plan_id))
        if plan.tasks > MAX_TASKS:
            findings.append("TASKS %s: %d task lines, the cap is %d" % (label, plan.tasks, MAX_TASKS))
        hit = sorted(set(plan.files_modified) & oracle)
        if hit:
            findings.append("ORACLE %s: files_modified names pinned oracle path(s): %s" % (label, ", ".join(hit)))
        if plan.summary.is_file():
            front = parse_frontmatter(plan.summary.read_text(encoding="utf-8"))
            done = set(as_list(front.get("requirements-completed")))
            part = set(as_list(front.get("requirements-partial")))
            completed_ids |= done
            partial_ids |= part
            for ident in plan.requirements:
                if ident not in done and ident not in part:
                    findings.append("REQIDS %s/%s: requirement %s of the plan is in neither requirements-completed "
                                    "nor requirements-partial" % (shown, plan.summary.name, ident))
    if close:
        findings.extend(close_findings(directory, shown, phase, completed_ids, partial_ids))
    return findings


def pii_findings(root: Path) -> list:
    script = root / "scripts" / "pii-scan.sh"
    if not script.is_file():
        return ["PRIVATE %s: scripts/pii-scan.sh is missing" % root.name]
    try:
        result = subprocess.run(["sh", "scripts/pii-scan.sh", "--tree"], cwd=root, capture_output=True,
                                text=True, timeout=120)
    except subprocess.TimeoutExpired:
        return ["PRIVATE %s: pii-scan --tree timed out" % root.name]
    out = []
    for line in result.stdout.splitlines():
        if line.startswith("RULE "):
            out.append("PRIVATE pii-scan: " + line)
    if result.returncode not in (0, 1):
        out.append("PRIVATE pii-scan: harness error, exit %d" % result.returncode)
    elif result.returncode == 1 and not out:
        out.append("PRIVATE pii-scan: exit 1 without a RULE line")
    return out


def base_oracle_findings(base: str, oracle: set) -> list:
    result = subprocess.run(["git", "diff", "--name-only", base], cwd=ROOT, capture_output=True, text=True)
    if result.returncode != 0:
        return ["ORACLE git diff: cannot diff against %s" % base]
    hit = sorted(set(result.stdout.split()) & oracle)
    return ["ORACLE git diff %s: pinned oracle path changed: %s" % (base, p) for p in hit]


def run_lint(dirs: list, close: bool, base, oracle_paths: set, pii_root) -> tuple:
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
    if base:
        findings.extend(base_oracle_findings(base, oracle_paths))
    if pii_root is not None:
        findings.extend(pii_findings(Path(pii_root)))
    return findings, notes


# ---- selftest: only generated temporary trees, never a real phase directory ----

def _write(path: Path, text: str) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text, encoding="utf-8")


def _plan(directory: Path, num: int, reqs: list, tasks: int = 3, files: list = None) -> None:
    lines = ["---", "phase: 13-test", "plan: %02d" % num, "requirements: [%s]" % ", ".join(reqs)]
    lines.append("files_modified:")
    for name in (files or ["scripts/example.py"]):
        lines.append("  - " + name)
    lines += ["---", "", "<tasks>"]
    lines += ['<task type="auto">', "</task>"] * tasks
    lines += ["</tasks>", ""]
    _write(directory / ("13-%02d-PLAN.md" % num), "\n".join(lines))


def _summary(directory: Path, num: int, completed: list, partial: list) -> None:
    lines = ["---", "phase: 13-test", "plan: %02d" % num,
             "requirements-completed: [%s]" % ", ".join(completed)]
    if partial:
        lines.append("requirements-partial: [%s]" % ", ".join(partial))
    lines += ["---", ""]
    _write(directory / ("13-%02d-SUMMARY.md" % num), "\n".join(lines))


G5_REAL = [("13", "RSP-06"), ("14", "RSP-07"), ("15", "RSP-08"), ("16", "UCODE-01")]


def _g5_tree(directory: Path, cited: list, max_plans: int = 17, dropped: int = None, extra_req=None) -> None:
    for num in range(1, 17):
        reqs = ["G-%d" % num]
        for plan_no, ident in G5_REAL:
            if int(plan_no) == num:
                reqs = [ident] + (extra_req or [])
        _plan(directory, num, reqs)
    lines = ["# record", "", "```g5-exception", "phase: 13", "max_plans: %d" % max_plans,
             "max_initial: 12", "date: 2026-01-01"]
    entries = ["13-%s %s reason text" % (plan_no, ident) for plan_no, ident in cited]
    if dropped is not None:
        del entries[dropped]
    lines += entries + ["```", ""]
    _write(directory / "13-G5-EXCEPTION.md", "\n".join(lines))


def _case_tree(base: Path, name: str, with_scan: bool) -> Path:
    """tmp/NAME/mid/13-test is the phase directory, tmp/NAME/ROADMAP.md the roadmap."""
    root = base / name
    directory = root / "mid" / "13-test"
    directory.mkdir(parents=True)
    if with_scan:
        subprocess.run(["git", "init", "-q"], cwd=root, check=True)
        (root / "scripts").mkdir()
        shutil.copy(HERE / "pii-scan.sh", root / "scripts" / "pii-scan.sh")
    return directory


def _roadmap(directory: Path, ids: list) -> None:
    _write(directory.parent.parent / "ROADMAP.md",
           "### Phase 13: Test\n**Goal**: x\n**Requirements**: %s\n" % ", ".join(ids))


def selftest() -> int:
    oracle = load_oracle_paths()
    results = []

    def check(kind: str, label: str, ok: bool, detail: str) -> None:
        results.append(ok)
        print("%s %s %s: %s" % (kind, label, "ok" if ok else "FAIL", detail))

    def rules(findings: list) -> set:
        return {f.split(" ", 1)[0] for f in findings}

    with tempfile.TemporaryDirectory(prefix="lintplans-") as tmp:
        base = Path(tmp)

        d = _case_tree(base, "tasks", False)
        _plan(d, 1, ["A-1"], tasks=5)
        found, _ = run_lint([str(d)], False, None, oracle, None)
        check("seed", "TASKS", rules(found) == {"TASKS"}, "rules=" + ",".join(sorted(rules(found))))

        d = _case_tree(base, "total", False)
        for num in range(1, 17):
            _plan(d, num, ["A-%d" % num])
        found, _ = run_lint([str(d)], False, None, oracle, None)
        check("seed", "TOTAL", "TOTAL" in rules(found) and rules(found) <= {"TOTAL", "INITIAL", "EXCEPTION-REFUSED"},
              "rules=" + ",".join(sorted(rules(found))))

        d = _case_tree(base, "reqids", False)
        _plan(d, 1, ["A-1", "A-2"])
        _summary(d, 1, ["A-1"], [])
        found, _ = run_lint([str(d)], False, None, oracle, None)
        check("seed", "REQIDS", rules(found) == {"REQIDS"}, "rules=" + ",".join(sorted(rules(found))))

        d = _case_tree(base, "oracle", False)
        _plan(d, 1, ["A-1"], files=["core/tests/test_rdp_copy.c"])
        found, _ = run_lint([str(d)], False, None, oracle, None)
        check("seed", "ORACLE", rules(found) == {"ORACLE"}, "rules=" + ",".join(sorted(rules(found))))

        d = _case_tree(base, "private", True)
        _plan(d, 1, ["A-1"])
        private = "/Us" + "ers/" + "someone" + "/work"
        _write(d.parent.parent / "note.txt", "path " + private + "\n")
        found, _ = run_lint([str(d)], False, None, oracle, d.parent.parent)
        check("seed", "PRIVATE", rules(found) == {"PRIVATE"}, "rules=" + ",".join(sorted(rules(found))))

        d = _case_tree(base, "clean", True)
        _plan(d, 1, ["A-1", "B-2"])
        _summary(d, 1, ["A-1"], ["B-2"])
        _write(d / "13-CLOSE.md", "PENDING: B-2 - hosted evidence is owed\n")
        _roadmap(d, ["A-1", "B-2"])
        plain, _ = run_lint([str(d)], False, None, oracle, d.parent.parent)
        closed, _ = run_lint([str(d)], True, None, oracle, d.parent.parent)
        check("control", "clean", not plain and not closed, "per-plan %d findings, --close %d findings" % (len(plain), len(closed)))

        d = _case_tree(base, "partial", False)
        _plan(d, 1, ["A-1"])
        _summary(d, 1, [], ["A-1"])
        _write(d / "13-CLOSE.md", "# no entries\n")
        _roadmap(d, ["A-1"])
        plain, _ = run_lint([str(d)], False, None, oracle, None)
        closed, _ = run_lint([str(d)], True, None, oracle, None)
        check("control", "requirements-partial", not plain and rules(closed) == {"REQIDS"},
              "per-plan %d findings, --close rules=%s" % (len(plain), ",".join(sorted(rules(closed)))))

        d = _case_tree(base, "pendingdone", False)
        _plan(d, 1, ["A-1"])
        _summary(d, 1, ["A-1"], [])
        _write(d / "13-CLOSE.md", "PENDING: A-1 - reason\n")
        _roadmap(d, ["A-1"])
        plain, _ = run_lint([str(d)], False, None, oracle, None)
        closed, _ = run_lint([str(d)], True, None, oracle, None)
        check("control", "pending-and-completed", not plain and rules(closed) == {"REQIDS"},
              "per-plan %d findings, --close rules=%s" % (len(plain), ",".join(sorted(rules(closed)))))

        d = _case_tree(base, "g5ok", False)
        _g5_tree(d, G5_REAL)
        found, notes = run_lint([str(d)], False, None, oracle, None)
        check("g5", "accept", not found and notes == ["G5 exception used: 4 plans"], "notes=%s findings=%d" % (notes, len(found)))

        def refuse(label: str, directory: Path, expect_text: str) -> None:
            found, notes = run_lint([str(directory)], False, None, oracle, None)
            text = "\n".join(found)
            ok = (not notes and {"TOTAL", "INITIAL", "EXCEPTION-REFUSED"} <= rules(found) and expect_text in text)
            check("g5", label, ok, "rules=%s" % ",".join(sorted(rules(found))))

        d = _case_tree(base, "g5a", False)
        _g5_tree(d, G5_REAL[:3] + [("16", "GATE-9")], extra_req=["GATE-9"])
        refuse("refuse-not-never-cut", d, "never-cut table")

        d = _case_tree(base, "g5b", False)
        _g5_tree(d, G5_REAL, max_plans=15)
        refuse("refuse-over-max-plans", d, "max_plans")

        d = _case_tree(base, "g5c", False)
        _g5_tree(d, [("13", "RSP-08")] + G5_REAL[1:])
        refuse("refuse-missing-requirement", d, "does not list requirement")

        d = _case_tree(base, "g5d", False)
        _g5_tree(d, G5_REAL, dropped=3)
        refuse("refuse-line-removed", d, "plans listed")

    passed = all(results) and len(results) == 13
    print("plan-lint selftest %s: %d of %d cases" % ("PASS" if passed else "FAIL", sum(results), len(results)))
    return 0 if passed else 1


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
    if args.selftest:
        return selftest()
    if not args.dirs:
        print("usage: lint-plans.py --phase-dir DIR [DIR...] [--base REF] [--close] | --selftest", file=sys.stderr)
        return 2
    findings, notes = run_lint(args.dirs, args.close, args.base, load_oracle_paths(), ROOT)
    for line in notes:
        print(line)
    for line in findings:
        print(line)
    print("plan-lint: findings=%d" % len(findings))
    return 1 if findings else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
