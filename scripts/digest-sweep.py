#!/usr/bin/env python3
"""Two-tree digest sweep driver (plan 10-02, research correction C4).

The 09-10 comparison of the 17 pre-Phase-9 ids was an ad hoc harness that was
never committed. This driver is its committed, re-runnable replacement. It

  1. extracts a BASE commit and a HEAD tree (a ref or the working tree) into
     scratch directories under build/10-sweep (git archive; never the main
     build/gate tree and never build/fixtures),
  2. rewrites the set(T64_BUILD_ID ...) line of core/CMakeLists.txt in each
     scratch copy to one fixed string so the build identity, which enters the
     packet-bearing digests, cannot differ between the trees,
  3. builds only the t64_core and t64_sha256 targets there (Ninja, Release,
     T64_WERROR=ON: the cache variables of the gate preset),
  4. compiles tools/digest-sweep/t64_digest_sweep.c against each tree's library
     and headers and runs it with the same build/fixtures directory,
  5. sorts both outputs by id, ROM and checkpoint and compares them line by
     line.

Usage:
  python3 -B scripts/digest-sweep.py --base COMMIT --head REF|WORKTREE
                                     [--head-extra-id ID ...]
  python3 -B scripts/digest-sweep.py --base COMMIT --head REF
                                     --roster PATH --receipt build/phase16/sweep/INVOCATION/receipt.json
                                     [--allow-head-registry-superset]
  python3 -B scripts/digest-sweep.py --selftest
  python3 -B scripts/digest-sweep.py --selftest-roster
  python3 -B scripts/digest-sweep.py --portable-from build/phase16/sweep/INVOCATION/receipt.json
                                     [--portable-out PATH]

--base accepts only a full 40-hex lowercase commit id that resolves to a
commit; HEAD, branch and tag names and short hashes are refused (exit 2), so a
wave base can never silently move. --head accepts any ref, or WORKTREE for the
current working tree including uncommitted edits (tracked files and untracked
files that are not ignored). --head-extra-id adds ids to the HEAD list only
(the four ids registered by later Phase 10 plans); the BASE list is always the
25 shipped ids (17 earlier, four si-v1, four si-v2).

--roster enables symmetric strict comparison against one sorted, unique roster
whose IDs must equal the Phase 15 base registry. Phase 16 requires exact head
registry equality. Phase 18 can opt into a head registry superset while keeping
the same full prior roster. Strict mode requires --receipt, refuses
--head-extra-id, and uses a shared manifest-pinned fixture snapshot.

Output: "sweep: N shared lines, D differences, H head-only lines". N counts
lines identical in both trees, D counts keys whose line differs plus keys
present only in BASE, H counts keys present only in HEAD. The report goes to
build/gate/10-sweep/<base12>-<head12|worktree>.txt, each tree's sorted output
to build/10-sweep/<role>-<label>/sweep.txt.

Exit codes: 0 no difference, 1 at least one difference, 2 usage, an invalid
base, a build failure or a failed coverage check. Standard library only; run
with `python3 -B`. No absolute path is printed.
"""

import argparse
import concurrent.futures
import hashlib
import importlib.util
import json
import os
import re
import shutil
import subprocess
import sys
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SWEEP_ROOT = "build/10-sweep"
REPORT_ROOT = "build/gate/10-sweep"
PHASE16_SWEEP_ROOT = "build/phase16/sweep"
PORTABLE_DEFAULT_OUTPUT = os.path.join("docs", "evidence", "phase16-prior-sweep.json")
FIXTURES = "build/fixtures"
FIXTURE_MANIFEST = "fixtures/manifest.json"
SWEEP_SOURCE = "tools/digest-sweep/t64_digest_sweep.c"
PROFILE_REGISTRY = "core/t64_machine.c"
FORCED_BUILD_ID = "t64-build-v1-sweep"
BUILD_ID_LINE = 'set(T64_BUILD_ID "t64-build-v1-${T64_BUILD_FINGERPRINT}")'
BUILD_ID_FORCED_LINE = 'set(T64_BUILD_ID "%s")' % FORCED_BUILD_ID
CORE_CMAKE = "core/CMakeLists.txt"
BASE_PATTERN = re.compile(r"^[0-9a-f]{40}$")
SHA256_PATTERN = re.compile(r"^[0-9a-f]{64}$")
PROFILE_ID_PATTERN = re.compile(r"^[a-z0-9][a-z0-9-]{0,63}$")

# The 25 ids registered at the plan 13-08 base: 17 pre-Phase-9 ids (the ai-v1
# id is the 17th), the four si-v1 ids and the four si-v2 ids.
SHIPPED_IDS = [
    "ntsc-cart-4m-skeleton",
    "ntsc-cart-4m-openipl3-warm-v1",
    "ntsc-cart-4m-openipl3-vr4300-v1",
    "ntsc-cart-4m-openipl3-vr4300-compat-v1",
    "ntsc-cart-4m-openipl3-vr4300-compat-v2",
    "ntsc-cart-4m-openipl3-rsp-functional-v1",
    "ntsc-cart-4m-openipl3-rdram-a-t1-v1",
    "ntsc-cart-4m-openipl3-rdram-b-t1-v1",
    "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-v2",
    "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-triangle-v3",
    "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-texture-v4",
    "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-combiner-v5",
    "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-blender-v6",
    "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-depth-v7",
    "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-v8",
    "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-filter-v9",
    "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-filter-v9-ai-v1",
    "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1",
    "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-e4k",
    "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-e16k",
    "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-s32k",
    "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2",
    "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-e4k",
    "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-e16k",
    "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k",
]
# The two export-line families, each named by its ids (never by a slice of the
# list: the list grows at the end).
SI_IDS = [i for i in SHIPPED_IDS if "-si-v1" in i]
SI_V2_IDS = [i for i in SHIPPED_IDS if "-si-v2" in i]

# The names the two export-line families must have (plan 13-08). The assertion
# compares the slice constants to these literals so a list that grows at the
# end can never silently move a slice onto the wrong family.
EXPECTED_SI_V1_IDS = [
    "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1",
    "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-e4k",
    "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-e16k",
    "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-s32k",
]

# Candidate ROM files of the fixtures directory (the sweep program also tries
# one generated authored image); recorded with their SHA-256 in the report.
FIXTURE_FILES = [
    "ipl3_compat.z64",
    "hello.z64",
    "rdp-fill.z64",
    "audio-pcm.z64",
    "phase09-admit-si-v1.z64",
    "phase09-admit-e4k.z64",
    "phase09-admit-e16k.z64",
    "phase09-admit-s32k.z64",
    "phase10-composite-s32k.z64",
    "phase12-title-s32k.z64",
]
STRICT_FIXTURE_ENTRIES = {
    "ipl3_compat.z64": "openipl3-compat-asset",
    "hello.z64": "hello-openipl3",
    "rdp-fill.z64": "rdp-fill",
    "audio-pcm.z64": "audio-pcm-literal",
    "phase09-admit-si-v1.z64": "phase09-admit-si-v1",
    "phase09-admit-e4k.z64": "phase09-admit-e4k",
    "phase09-admit-e16k.z64": "phase09-admit-e16k",
    "phase09-admit-s32k.z64": "phase09-admit-s32k",
    "phase10-composite-s32k.z64": "phase10-composite-s32k",
    "phase12-title-s32k.z64": "phase12-title-s32k",
}
AUTHORED_CANDIDATE = "authored-4k"
EXPECTED_DESCRIPTOR_14_IDS = [
    "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3",
    "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-e16k",
    "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-e4k",
    "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k",
]
ARCHIVED_PHASE15_VERIFY = ".planning/milestones/v1.3-phases/15-rdpq-command-stream-and-close/15-VERIFICATION.md"
ARCHIVED_PHASE15_HEAD = ".planning/milestones/v1.3-phases/15-rdpq-command-stream-and-close/15-FINAL-HEAD.md"
PHASE15_BASE = "00fd12eabc26a86b1166d5126ff9a836f43cbf53"

# The gate warning flags of core/CMakeLists.txt t64_target_warnings, used to
# compile the sweep program next to the libraries built by CMake.
SWEEP_FLAGS = (
    "-O2 -std=c17 -Wall -Wextra -Wpedantic -Wshadow -Wconversion "
    "-Wstrict-prototypes -Wmissing-prototypes -Wundef -Wvla -Wcast-qual "
    "-Wformat=2 -Wwrite-strings -Werror"
).split()


class SweepError(Exception):
    """A usage, base, build or coverage problem (exit 2)."""


EXPECTED_SI_V2_IDS = [i.replace("-si-v1", "-si-v2") for i in EXPECTED_SI_V1_IDS]


def constant_problems():
    """The slice constants must name their ids; return the problems found."""
    problems = []
    if SI_IDS != EXPECTED_SI_V1_IDS:
        problems.append("SI_IDS is not the four si-v1 ids by name")
    if len(set(SHIPPED_IDS)) != len(SHIPPED_IDS):
        problems.append("SHIPPED_IDS holds a duplicate")
    if SI_V2_IDS != EXPECTED_SI_V2_IDS:
        problems.append("SI_V2_IDS is not the four si-v2 ids by name")
    if len(SHIPPED_IDS) != 25:
        problems.append("SHIPPED_IDS has %d ids, expected 25" % len(SHIPPED_IDS))
    return problems


def log(message):
    print(message, flush=True)


def write_private_text(path, text):
    os.makedirs(os.path.dirname(path), mode=0o700, exist_ok=True)
    with open(path, "w", encoding="utf-8", newline="") as handle:
        handle.write(text)
    os.chmod(path, 0o600)


def scrub(text):
    return text.replace(ROOT, "<root>")


def git(args, check=False, text=True, input_bytes=None):
    return subprocess.run(
        ["git"] + args,
        cwd=ROOT,
        capture_output=True,
        text=text,
        input=input_bytes,
        check=check,
    )


def run(command, cwd, timeout=1800):
    return subprocess.run(
        command,
        cwd=cwd,
        capture_output=True,
        text=True,
        timeout=timeout,
        check=False,
    )


# ---------------------------------------------------------------------------
# tree sources


def resolve_base(value):
    """The base must be a full lowercase 40-hex commit id that exists."""
    if not BASE_PATTERN.match(value):
        raise SweepError("base must be a 40-hex commit id")
    done = git(["cat-file", "-e", value + "^{commit}"])
    if done.returncode != 0:
        raise SweepError("base must be a 40-hex commit id that names a commit")
    return value


def resolve_head(value):
    if value == "WORKTREE":
        return "WORKTREE"
    done = git(["rev-parse", "--verify", "--quiet", value + "^{commit}"])
    commit = done.stdout.strip()
    if done.returncode != 0 or not BASE_PATTERN.match(commit):
        raise SweepError("head must be a ref that names a commit, or WORKTREE")
    return commit


def tree_dir(role, label, sweep_root=SWEEP_ROOT):
    return os.path.join(ROOT, sweep_root, "%s-%s" % (role, label))


def force_build_id(path):
    """Rewrite the build identity line of one scratch copy of the core CMake file."""
    cmake = os.path.join(path, CORE_CMAKE)
    with open(cmake, "r", encoding="utf-8") as handle:
        text = handle.read()
    if text.count(BUILD_ID_LINE) != 1:
        raise SweepError("the build identity line of %s is not unique" % CORE_CMAKE)
    with open(cmake, "w", encoding="utf-8") as handle:
        handle.write(text.replace(BUILD_ID_LINE, BUILD_ID_FORCED_LINE))


def extract_commit(commit, source):
    """git archive of one commit into a clean scratch source directory."""
    shutil.rmtree(source, ignore_errors=True)
    os.makedirs(source)
    archive = subprocess.Popen(
        ["git", "archive", "--format=tar", commit],
        cwd=ROOT,
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
    )
    unpack = subprocess.run(
        ["tar", "-xf", "-", "-C", source],
        stdin=archive.stdout,
        capture_output=True,
        check=False,
    )
    archive.stdout.close()
    archive.wait()
    if archive.returncode != 0 or unpack.returncode != 0:
        raise SweepError("git archive of %s failed" % commit[:12])
    force_build_id(source)


def worktree_files():
    """Tracked files plus untracked files that are not ignored, that exist."""
    done = git(["ls-files", "-z", "--cached", "--others", "--exclude-standard"],
               text=False)
    if done.returncode != 0:
        raise SweepError("git ls-files failed")
    names = [n.decode("utf-8") for n in done.stdout.split(b"\0") if n]
    return sorted(
        n for n in set(names)
        if os.path.isfile(os.path.join(ROOT, n)) and not os.path.islink(os.path.join(ROOT, n))
    )


def sync_worktree(source):
    """Copy the working tree into the scratch source, touching only changed files.

    Unchanged files keep their modification time so the incremental build of an
    earlier WORKTREE run is reused.
    """
    names = worktree_files()
    wanted = set(names)
    os.makedirs(source, exist_ok=True)
    for directory, _dirs, files in os.walk(source):
        for name in files:
            relative = os.path.relpath(os.path.join(directory, name), source)
            if relative not in wanted:
                os.remove(os.path.join(directory, name))
    for relative in names:
        with open(os.path.join(ROOT, relative), "rb") as handle:
            data = handle.read()
        if relative == CORE_CMAKE:
            text = data.decode("utf-8")
            if text.count(BUILD_ID_LINE) != 1:
                raise SweepError("the build identity line of %s is not unique" % CORE_CMAKE)
            data = text.replace(BUILD_ID_LINE, BUILD_ID_FORCED_LINE).encode("utf-8")
        target = os.path.join(source, relative)
        if os.path.isfile(target):
            with open(target, "rb") as handle:
                if handle.read() == data:
                    continue
        os.makedirs(os.path.dirname(target), exist_ok=True)
        with open(target, "wb") as handle:
            handle.write(data)
        shutil.copymode(os.path.join(ROOT, relative), target)


def prepare_tree(role, spec, sweep_root=SWEEP_ROOT):
    """Extract (or sync) and build one tree; return its scratch directory.

    spec is a 40-hex commit id, "WORKTREE", or ("edit", commit, relative, old,
    new) for the selftest's seeded tree (a commit with one text edit).
    """
    if isinstance(spec, tuple):
        _kind, commit, _relative, _old, _new = spec
        label = "seeded"
    else:
        commit = spec
        label = "worktree" if spec == "WORKTREE" else spec[:12]
    base = tree_dir(role, label, sweep_root)
    source = os.path.join(base, "src")
    build = os.path.join(base, "build")
    stamp = os.path.join(base, "stamp.txt")
    stamp_text = "%s %s\n" % (repr(spec), FORCED_BUILD_ID)
    if spec == "WORKTREE":
        sync_worktree(source)
    else:
        reuse = (
            os.path.isfile(stamp)
            and open(stamp, "r", encoding="utf-8").read() == stamp_text
            and os.path.isfile(os.path.join(build, "core", "libt64_core.a"))
        )
        if not reuse:
            shutil.rmtree(base, ignore_errors=True)
            extract_commit(commit, source)
            if isinstance(spec, tuple):
                apply_seed(source, spec)
    os.makedirs(base, exist_ok=True)
    started = time.time()
    done = run(["cmake", "-S", source, "-B", build, "-G", "Ninja",
                "-DCMAKE_BUILD_TYPE=Release", "-DT64_WERROR=ON"], ROOT)
    if done.returncode == 0:
        done = run(["cmake", "--build", build, "--target", "t64_core",
                    "t64_sha256", "--parallel", "4"], ROOT)
    if done.returncode != 0:
        tail = "\n".join(scrub(done.stderr + done.stdout).strip().split("\n")[-8:])
        raise SweepError("build of the %s tree %s failed:\n%s" % (role, label, tail))
    if spec != "WORKTREE":
        with open(stamp, "w", encoding="utf-8") as handle:
            handle.write(stamp_text)
    log("step build %s-%s %.1f" % (role, label, time.time() - started))
    return base


def apply_seed(source, spec):
    """The selftest's seeded edit: one text replacement in the scratch copy."""
    _kind, _commit, relative, old, new = spec
    path = os.path.join(source, relative)
    with open(path, "r", encoding="utf-8") as handle:
        text = handle.read()
    if text.count(old) != 1:
        raise SweepError("the seeded edit anchor is not unique in %s" % relative)
    with open(path, "w", encoding="utf-8") as handle:
        handle.write(text.replace(old, new))


# ---------------------------------------------------------------------------
# sweep program


def run_sweep(base, ids, fixtures=FIXTURES, strict=False):
    """Compile the sweep program against one tree, run it, return sorted lines."""
    source = os.path.join(base, "src")
    program = os.path.join(base, "sweep")
    ids_file = os.path.join(base, "ids.txt")
    with open(ids_file, "w", encoding="utf-8") as handle:
        handle.write("\n".join(ids) + "\n")
    compiled = run(
        ["cc"] + SWEEP_FLAGS
        + ["-I", os.path.join(source, "core", "include"),
           "-I", os.path.join(source, "tools", "common"),
           "-o", program, os.path.join(ROOT, SWEEP_SOURCE),
           os.path.join(base, "build", "core", "libt64_core.a"),
           os.path.join(base, "build", "tools", "common", "libt64_sha256.a")],
        ROOT,
    )
    if compiled.returncode != 0:
        tail = "\n".join(scrub(compiled.stderr).strip().split("\n")[-8:])
        raise SweepError("the sweep program does not compile against %s:\n%s"
                         % (os.path.basename(base), tail))
    command = [program, "--fixtures", fixtures, "--ids", ids_file]
    if strict:
        command.append("--profile-digests")
    started = time.time()
    done = run(command, ROOT)
    if strict:
        write_private_text(os.path.join(base, "raw.stdout.txt"), done.stdout)
        write_private_text(os.path.join(base, "raw.stderr.txt"), done.stderr)
    if done.returncode != 0:
        raise SweepError("the sweep program failed in %s (exit %d)"
                         % (os.path.basename(base), done.returncode))
    lines = sorted_lines(done.stdout.split("\n"))
    with open(os.path.join(base, "sweep.txt"), "w", encoding="utf-8") as handle:
        handle.write("\n".join(lines) + "\n")
    if strict:
        os.chmod(os.path.join(base, "sweep.txt"), 0o600)
    log("step sweep %s %.1f" % (os.path.basename(base), time.time() - started))
    return lines


def parse_line(line):
    """Return (sort key, comparison key, value) of one output line."""
    tokens = line.split()
    if tokens and tokens[0] == "profile" and len(tokens) == 3:
        return ((tokens[1], "profile", 0, 0), (tokens[1], "profile"), tokens[2])
    if tokens and tokens[0] == "candidate" and len(tokens) == 4:
        return (("", "candidate", 0, 0), ("candidate", tokens[1]),
                " ".join(tokens[2:]))
    if tokens and tokens[0] == "build" and len(tokens) == 2:
        return (("", "build", 0, 0), ("build",), tokens[1])
    if tokens and tokens[0] == "skip" and len(tokens) == 4:
        return (tokens[1], tokens[2], -1, 0), tuple(tokens[:3]), tokens[3]
    if tokens and tokens[0] == "stop" and len(tokens) == 7:
        tick = int(tokens[3])
        return (tokens[1], tokens[2], tick, 1), tuple(tokens[:4]), " ".join(tokens[4:])
    if len(tokens) == 3 and tokens[1] == "export":
        return (tokens[0], "export", 0, 0), (tokens[0], "export"), tokens[2]
    if len(tokens) == 4 and tokens[2].isdigit():
        return (tokens[0], tokens[1], int(tokens[2]), 2), tuple(tokens[:3]), tokens[3]
    raise SweepError("unrecognized sweep line: %s" % line[:80])


def sorted_lines(raw):
    """The output sorted by id, ROM and checkpoint (numeric tick order)."""
    rows = [(parse_line(line)[0], line) for line in raw if line.strip()]
    rows.sort(key=lambda row: row[0])
    return [line for _key, line in rows]


def coverage_problems(lines, ids):
    """Every id must have at least one admitted ROM with a digest line."""
    admitted = set()
    exports = set()
    for line in lines:
        tokens = line.split()
        if len(tokens) == 3 and tokens[1] == "export":
            exports.add(tokens[0])
        elif len(tokens) == 4 and tokens[2].isdigit():
            admitted.add(tokens[0])
    problems = ["id %s has no admitted ROM" % i for i in ids if i not in admitted]
    problems += ["id %s has no export line" % i for i in SI_IDS + SI_V2_IDS
                 if i in ids and i not in exports]
    return problems


# ---------------------------------------------------------------------------
# comparison


def compare(base_lines, head_lines):
    """Return (shared, differences, head_only, detail lines)."""
    base = {}
    for line in base_lines:
        _sort, key, value = parse_line(line)
        base[key] = (value, line)
    head = {}
    for line in head_lines:
        _sort, key, value = parse_line(line)
        head[key] = (value, line)
    shared = 0
    differences = 0
    head_only = 0
    detail = []
    for key in sorted(set(base) | set(head), key=lambda k: parse_line(
            (base.get(k) or head.get(k))[1])[0]):
        if key in base and key in head:
            if base[key][0] == head[key][0]:
                shared += 1
            else:
                differences += 1
                detail.append("< " + base[key][1])
                detail.append("> " + head[key][1])
        elif key in base:
            differences += 1
            detail.append("< " + base[key][1])
        else:
            head_only += 1
            detail.append("+ " + head[key][1])
    return shared, differences, head_only, detail


def fixture_records():
    rows = []
    for name in FIXTURE_FILES:
        path = os.path.join(ROOT, FIXTURES, name)
        if os.path.isfile(path):
            with open(path, "rb") as handle:
                rows.append("# fixture %s %s" % (name, hashlib.sha256(handle.read()).hexdigest()))
        else:
            rows.append("# fixture %s missing" % name)
    return rows


def write_report(name, summary, detail):
    os.makedirs(os.path.join(ROOT, REPORT_ROOT), exist_ok=True)
    path = os.path.join(ROOT, REPORT_ROOT, name)
    with open(path, "w", encoding="utf-8") as handle:
        handle.write(summary + "\n")
        handle.write("\n".join(fixture_records()) + "\n")
        handle.write("\n".join(detail) + ("\n" if detail else ""))
    return path


def sha256_file(path):
    digest = hashlib.sha256()
    with open(path, "rb") as handle:
        for block in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest()


def sha256_bytes(value):
    return hashlib.sha256(value).hexdigest()


def sha256_json(value):
    encoded = json.dumps(value, sort_keys=True, separators=(",", ":"),
                         ensure_ascii=True).encode("ascii")
    return hashlib.sha256(encoded).hexdigest()


def write_private_json(path, value):
    write_private_text(path, json.dumps(value, sort_keys=True, indent=2) + "\n")


def checked_path(path, description):
    candidate = os.path.realpath(path if os.path.isabs(path)
                                 else os.path.join(ROOT, path))
    if os.path.commonpath([ROOT, candidate]) != ROOT:
        raise SweepError("%s must stay inside the repository" % description)
    return candidate


def checked_portable_out(value):
    """Validate an explicit portable-output destination; return its absolute path.

    The destination is additive evidence for one Phase 18-style receipt. It must
    be a nonempty repository-relative ``.json`` path beneath an existing
    directory, and it may never be absolute or traverse out of the repository.
    """
    if not value:
        raise SweepError("--portable-out requires a nonempty destination path")
    if os.path.isabs(value):
        raise SweepError("--portable-out must be repository-relative, not absolute")
    normalized = os.path.normpath(value)
    if (normalized in ("", ".") or normalized == ".."
            or normalized.startswith(".." + os.sep)):
        raise SweepError("--portable-out must not traverse outside the repository")
    if not normalized.endswith(".json"):
        raise SweepError("--portable-out destination must be a .json file")
    parent = os.path.dirname(normalized) or "."
    parent_path = os.path.join(ROOT, parent)
    if not os.path.isdir(parent_path):
        raise SweepError("--portable-out parent directory does not exist under the repository")
    candidate = os.path.realpath(os.path.join(ROOT, normalized))
    if os.path.commonpath([ROOT, os.path.realpath(parent_path)]) != ROOT:
        raise SweepError("--portable-out parent must stay inside the repository")
    if os.path.commonpath([ROOT, candidate]) != ROOT:
        raise SweepError("--portable-out destination must stay inside the repository")
    return candidate


def source_file_at(commit, relative):
    done = git(["show", commit + ":" + relative])
    if done.returncode != 0:
        raise SweepError("cannot read %s at %s" % (relative, commit[:12]))
    return done.stdout


def registry_at(commit):
    module_path = os.path.join(ROOT, "scripts", "check-provisional-profiles.py")
    spec = importlib.util.spec_from_file_location("check_provisional_profiles",
                                                 module_path)
    if spec is None or spec.loader is None:
        raise SweepError("cannot load the registered profile parser")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    registry = source_file_at(commit, PROFILE_REGISTRY)
    pending = [PROFILE_REGISTRY]
    visited = {PROFILE_REGISTRY}
    included = []
    while pending:
        relative = pending.pop()
        source = registry if relative == PROFILE_REGISTRY else source_file_at(commit, relative)
        for match in module._INCLUDE.finditer(source):
            header = os.path.normpath(os.path.join(
                os.path.dirname(relative), match.group(1)))
            if (header == ".." or header.startswith("../") or
                    header.startswith("/") or header in visited):
                continue
            visited.add(header)
            done = git(["show", commit + ":" + header])
            if done.returncode == 0:
                pending.append(header)
                included.append(done.stdout)
    ids, problems = module.registry_ids(registry, "\n".join(included))
    if problems:
        raise SweepError("profile registry at %s: %s" %
                         (commit[:12], "; ".join(problems[:4])))
    return ids


def registry_set_problems(roster, base_registry, head_registry,
                          allow_head_superset=False):
    """Return exact base and symmetric candidate registry violations."""
    problems = []
    roster_set = set(roster)
    base_ids = set(base_registry)
    head_ids = set(head_registry)
    if len(roster) != len(roster_set):
        problems.append("roster contains duplicate IDs")
    if roster != sorted(roster):
        problems.append("roster IDs are not sorted")
    if len(roster) != 29:
        problems.append("roster count is not 29")
    if base_ids != roster_set:
        problems.append("roster differs from base registry (missing=%s, extra=%s)" %
                        (sorted(base_ids - roster_set), sorted(roster_set - base_ids)))
    descriptor_14 = sorted(profile_id for profile_id, version in base_registry.items()
                           if version == 14)
    if descriptor_14 != EXPECTED_DESCRIPTOR_14_IDS:
        problems.append("base descriptor-14 set differs from the four si-v3 IDs")
    if allow_head_superset:
        if not roster_set.issubset(head_ids):
            problems.append("head registry is missing prior IDs: %s" %
                            sorted(roster_set - head_ids))
    elif head_ids != roster_set:
        problems.append("head registry is not the exact prior roster (missing=%s, extra=%s)" %
                        (sorted(roster_set - head_ids), sorted(head_ids - roster_set)))
    return problems


def check_roster_authority(roster, base, head, allow_head_superset):
    base_registry = registry_at(base)
    head_registry = registry_at(head)
    base_ids = sorted(base_registry)
    problems = registry_set_problems(roster, base_registry, head_registry,
                                     allow_head_superset)
    if problems:
        raise SweepError("; ".join(problems))
    descriptor_14 = sorted(profile_id for profile_id, version in base_registry.items()
                           if version == 14)
    head_ids = sorted(head_registry)

    verify_path = os.path.join(ROOT, ARCHIVED_PHASE15_VERIFY)
    final_head_path = os.path.join(ROOT, ARCHIVED_PHASE15_HEAD)
    try:
        verify_text = open(verify_path, "r", encoding="utf-8").read()
        final_head_text = open(final_head_path, "r", encoding="utf-8").read()
    except OSError as error:
        raise SweepError("archived Phase 15 roster verification is unavailable") from error
    if not re.search(r"29 registered ids, 4 descriptor 14 ids registered", verify_text):
        raise SweepError("archived Phase 15 verification does not attest the 29/4 roster")
    if PHASE15_BASE not in final_head_text:
        raise SweepError("archived Phase 15 final-head record does not pin the selected base")
    return {
        "base_registry_count": len(base_ids),
        "head_registry_count": len(head_ids),
        "descriptor_14_ids": descriptor_14,
        "head_registry_policy": "superset" if allow_head_superset else "exact",
        "archive_verification_sha256": sha256_file(verify_path),
        "archive_final_head_sha256": sha256_file(final_head_path),
    }


def fixture_pins():
    path = os.path.join(ROOT, FIXTURE_MANIFEST)
    try:
        with open(path, "r", encoding="utf-8") as handle:
            manifest = json.load(handle)
    except (OSError, json.JSONDecodeError) as error:
        raise SweepError("fixture manifest cannot be read") from error
    if manifest.get("schema") != "t64.manifest" or manifest.get("schema_version") != 1:
        raise SweepError("fixture manifest schema is not the pinned v1 contract")
    entries = {}
    for entry in manifest.get("entries", []):
        entry_id = entry.get("id")
        if entry_id in entries:
            raise SweepError("fixture manifest repeats entry %s" % entry_id)
        entries[entry_id] = entry
    pins = []
    for filename in FIXTURE_FILES:
        entry_id = STRICT_FIXTURE_ENTRIES.get(filename)
        entry = entries.get(entry_id)
        if entry is None:
            raise SweepError("fixture manifest is missing %s for %s" %
                             (entry_id, filename))
        if (entry.get("source_rights") not in ("authored-here", "cleared")
                or entry.get("binary_rights") not in ("authored-here", "cleared")
                or "build-only" not in entry.get("distribution", [])):
            raise SweepError("fixture %s is not rights-cleared for the local build-only lane"
                             % filename)
        expected_sha = entry.get("sha256")
        expected_size = entry.get("size")
        if not isinstance(expected_sha, str) or not SHA256_PATTERN.fullmatch(expected_sha):
            raise SweepError("fixture manifest has no valid SHA-256 pin for %s" % filename)
        if not isinstance(expected_size, int) or expected_size <= 0:
            raise SweepError("fixture manifest has no valid byte size for %s" % filename)
        original = os.path.join(ROOT, FIXTURES, filename)
        if not os.path.isfile(original) or os.path.islink(original):
            raise SweepError("fixture %s is missing or is not a regular file" % filename)
        actual_size = os.path.getsize(original)
        actual_sha = sha256_file(original)
        if actual_size != expected_size or actual_sha != expected_sha:
            raise SweepError("fixture %s differs from its existing manifest pin" % filename)
        pins.append({
            "name": filename,
            "manifest_entry_id": entry_id,
            "size_bytes": expected_size,
            "sha256": expected_sha,
            "source_rights": entry["source_rights"],
            "binary_rights": entry["binary_rights"],
            "distribution": entry["distribution"],
        })
    if list(STRICT_FIXTURE_ENTRIES) != FIXTURE_FILES:
        raise SweepError("strict fixture candidate map differs from the legacy candidate set")
    source_path = os.path.join(ROOT, SWEEP_SOURCE)
    with open(source_path, "r", encoding="utf-8") as handle:
        source = handle.read()
    candidate_block = re.search(
        r"static\s+const\s+char\s+\*const\s+candidates\[\]\s*=\s*\{(.*?)\s*\};",
        source, re.S)
    if candidate_block is None:
        raise SweepError("digest-sweep C candidate table was not found")
    candidates_seen = re.findall(r'"([^"\n]+)"', candidate_block.group(1))
    if candidates_seen != FIXTURE_FILES + [AUTHORED_CANDIDATE]:
        raise SweepError("digest-sweep C candidates differ from the pinned ten plus authored memory candidate")
    return pins, sha256_file(path), source


def make_fixture_snapshot(invocation_dir, pins):
    snapshot_dir = os.path.join(invocation_dir, "fixtures")
    os.makedirs(snapshot_dir, mode=0o700)
    records = []
    for pin in pins:
        source = os.path.join(ROOT, FIXTURES, pin["name"])
        target = os.path.join(snapshot_dir, pin["name"])
        shutil.copyfile(source, target)
        os.chmod(target, 0o400)
        if (os.path.getsize(target) != pin["size_bytes"]
                or sha256_file(target) != pin["sha256"]):
            raise SweepError("shared fixture snapshot changed while copying %s" % pin["name"])
        records.append(dict(pin))
    snapshot_hash = sha256_json(records)
    problems = fixture_snapshot_problems(pins, records, snapshot_hash)
    if problems:
        raise SweepError("fixture snapshot: " + "; ".join(problems))
    return snapshot_dir, records, snapshot_hash


def fixture_snapshot_problems(expected_records, observed_records, observed_digest):
    """Check exact pinned membership, per-file metadata, and canonical snapshot digest."""
    problems = []
    expected_by_name = {}
    observed_by_name = {}
    for record in expected_records:
        name = record.get("name")
        if not name or name in expected_by_name:
            problems.append("expected fixture records contain a missing or duplicate name")
            continue
        expected_by_name[name] = record
    for record in observed_records:
        name = record.get("name")
        if not name or name in observed_by_name:
            problems.append("observed fixture records contain a missing or duplicate name")
            continue
        observed_by_name[name] = record
    expected_names = set(expected_by_name)
    observed_names = set(observed_by_name)
    if expected_names != observed_names:
        problems.append("fixture snapshot membership differs (missing=%s, extra=%s)" %
                        (sorted(expected_names - observed_names),
                         sorted(observed_names - expected_names)))
    for name in sorted(expected_names & observed_names):
        if expected_by_name[name] != observed_by_name[name]:
            problems.append("fixture snapshot pin differs for " + name)
    expected_digest = sha256_json(expected_records)
    if observed_digest != expected_digest:
        problems.append("fixture snapshot digest differs from the manifest pins")
    return problems


def verify_fixture_snapshot(snapshot_dir, pins, expected_snapshot_digest):
    """Re-read the shared files immediately before either probe consumes them."""
    observed = []
    for pin in pins:
        path = os.path.join(snapshot_dir, pin["name"])
        if not os.path.isfile(path) or os.path.islink(path):
            return ["fixture snapshot is missing or non-regular: " + pin["name"]]
        record = dict(pin)
        record["size_bytes"] = os.path.getsize(path)
        record["sha256"] = sha256_file(path)
        observed.append(record)
    problems = fixture_snapshot_problems(pins, observed, expected_snapshot_digest)
    return problems


def strict_output(lines, ids):
    """Validate strict public hash rows, unique keys, and admitted tick-zero witnesses."""
    expected = set(ids)
    observed = set()
    comparison_keys = set()
    duplicate_keys = []
    malformed = []
    profiles = {}
    admitted = {}
    candidate = None
    build_id = None
    for line in lines:
        tokens = line.split()
        if not tokens:
            continue
        if tokens[0] == "candidate":
            if len(tokens) != 4 or tokens[1] != AUTHORED_CANDIDATE:
                malformed.append("invalid authored candidate record")
                continue
            key = ("candidate", tokens[1])
            if key in comparison_keys:
                duplicate_keys.append("candidate authored record")
            comparison_keys.add(key)
            try:
                size_bytes = int(tokens[2])
            except ValueError:
                malformed.append("invalid authored candidate byte size")
                continue
            if size_bytes != 4096 or not SHA256_PATTERN.fullmatch(tokens[3]):
                malformed.append("invalid authored candidate size or digest")
            candidate = {"name": tokens[1], "size_bytes": size_bytes,
                         "sha256": tokens[3]}
            continue
        if tokens[0] == "build":
            if len(tokens) != 2:
                malformed.append("invalid build identity record")
                continue
            key = ("build",)
            if key in comparison_keys:
                duplicate_keys.append("build identity")
            comparison_keys.add(key)
            build_id = tokens[1]
            continue
        if tokens[0] == "profile-error":
            malformed.append("public profile hash failed for %s" %
                             (tokens[1] if len(tokens) > 1 else "unknown id"))
            continue
        if tokens[0] == "profile":
            if len(tokens) != 3:
                malformed.append("invalid public profile digest row")
                continue
            profile_id = tokens[1]
            observed.add(profile_id)
            key = (profile_id, "profile")
            if key in comparison_keys:
                duplicate_keys.append("profile " + profile_id)
            comparison_keys.add(key)
            if not SHA256_PATTERN.fullmatch(tokens[2]):
                malformed.append("invalid public profile digest for " + profile_id)
            if profile_id in profiles:
                duplicate_keys.append("profile " + profile_id)
            profiles[profile_id] = tokens[2]
            continue
        try:
            _sort, key, _value = parse_line(line)
        except (SweepError, ValueError) as error:
            malformed.append(str(error))
            continue
        if key in comparison_keys:
            duplicate_keys.append(" ".join(str(part) for part in key))
        comparison_keys.add(key)
        if tokens[0] in ("skip", "stop"):
            if len(tokens) < 2:
                malformed.append("row has no profile id")
                continue
            profile_id = tokens[1]
        else:
            profile_id = tokens[0]
        observed.add(profile_id)
        if profile_id not in expected:
            malformed.append("unexpected observed profile id " + profile_id)
            continue
        if len(tokens) == 4 and tokens[2].isdigit():
            if not SHA256_PATTERN.fullmatch(tokens[3]):
                malformed.append("invalid checkpoint digest for " + profile_id)
            elif int(tokens[2]) == 0:
                if tokens[1] not in FIXTURE_FILES + [AUTHORED_CANDIDATE]:
                    malformed.append("tick-zero witness uses an unknown fixture for " + profile_id)
                admitted.setdefault(profile_id, (tokens[1], tokens[3]))
        elif len(tokens) == 3 and tokens[1] == "export":
            if not SHA256_PATTERN.fullmatch(tokens[2]):
                malformed.append("invalid export digest for " + profile_id)

    unexpected = sorted(observed - expected)
    missing_observed = sorted(expected - observed)
    missing_profiles = sorted(expected - set(profiles))
    missing_admissions = sorted(expected - set(admitted))
    coverage = []
    for profile_id in ids:
        witness = admitted.get(profile_id)
        coverage.append({
            "id": profile_id,
            "profile_sha256": profiles.get(profile_id),
            "admitted_fixture": witness[0] if witness else None,
            "admitted_digest": witness[1] if witness else None,
        })
    problems = []
    if unexpected:
        problems.append("unexpected observed ids: " + ", ".join(unexpected))
    if missing_observed:
        problems.append("ids with no observation: " + ", ".join(missing_observed))
    if missing_profiles:
        problems.append("ids with no public profile digest: " + ", ".join(missing_profiles))
    if missing_admissions:
        problems.append("ids with no admitted tick-zero digest: " + ", ".join(missing_admissions))
    if duplicate_keys:
        problems.append("duplicate comparison keys: " + ", ".join(sorted(set(duplicate_keys))))
    if malformed:
        problems.append("malformed observations: " + "; ".join(malformed[:8]))
    if candidate is None:
        problems.append("authored in-memory candidate digest is missing")
    if build_id != FORCED_BUILD_ID:
        problems.append("observed build identity is not the normalized sweep id")
    return {
        "coverage": coverage,
        "observed_ids": sorted(observed),
        "missing_observed_ids": missing_observed,
        "missing_profile_ids": missing_profiles,
        "missing_admission_ids": missing_admissions,
        "unexpected_ids": unexpected,
        "duplicate_keys": sorted(set(duplicate_keys)),
        "malformed": malformed,
        "authored_candidate": candidate,
        "normalized_build_id": build_id,
        "problems": problems,
    }


def source_tree_identity(commit):
    tree = git(["rev-parse", commit + "^{tree}"]).stdout.strip()
    return {"commit": commit, "tree": tree}


def original_build_identity(commit):
    source = source_file_at(commit, CORE_CMAKE)
    matches = re.findall(r'^set\(T64_BUILD_ID "([^"]+)"\)$', source, re.M)
    if len(matches) != 1:
        raise SweepError("original build identity expression is not unique at %s" % commit[:12])
    return {
        "source_expression": matches[0],
        "fingerprint_algorithm": "SHA-256 of the CMake T64_BUILD_MANIFEST input list",
        "normalized_packet_build_id": FORCED_BUILD_ID,
    }


def host_tool_identities():
    records = []
    for name, version_args in (("cmake", ["--version"]), ("ninja", ["--version"]),
                               ("cc", ["--version"]), ("git", ["--version"]),
                               ("tar", ["--version"]), ("python3", ["--version"])):
        executable = shutil.which(name)
        if executable is None or not os.path.isfile(executable):
            raise SweepError("required host tool is unavailable: %s" % name)
        done = run([executable] + version_args, ROOT, timeout=30)
        if done.returncode != 0:
            raise SweepError("cannot identify host tool %s" % name)
        output = (done.stdout + done.stderr).strip().splitlines()
        records.append({
            "name": name,
            "version": output[0] if output else "unknown",
            "sha256": sha256_file(executable),
        })
    return records


def strict_tree_result(role, spec, ids, fixtures, sweep_root):
    base = prepare_tree(role, spec, sweep_root)
    lines = run_sweep(base, ids, fixtures=fixtures, strict=True)
    parsed = strict_output(lines, ids)
    parsed["artifacts"] = {
        "probe_sha256": sha256_file(os.path.join(base, "sweep")),
        "core_archive_sha256": sha256_file(
            os.path.join(base, "build", "core", "libt64_core.a")),
        "probe_source_sha256": sha256_file(os.path.join(ROOT, SWEEP_SOURCE)),
        "raw_stdout_sha256": sha256_file(os.path.join(base, "raw.stdout.txt")),
        "sorted_output_sha256": sha256_file(os.path.join(base, "sweep.txt")),
    }
    parsed["raw_output"] = os.path.relpath(os.path.join(base, "raw.stdout.txt"), ROOT)
    parsed["sorted_output"] = os.path.relpath(os.path.join(base, "sweep.txt"), ROOT)
    parsed["source"] = source_tree_identity(spec)
    parsed["build_identity"] = original_build_identity(spec)
    return lines, parsed


def initialize_invocation(receipt_value):
    receipt_path = checked_path(receipt_value, "receipt path")
    receipt_relative = os.path.relpath(receipt_path, ROOT)
    prefix = PHASE16_SWEEP_ROOT + os.sep
    if not receipt_relative.startswith(prefix) or os.path.basename(receipt_relative) != "receipt.json":
        raise SweepError("receipt must be receipt.json inside a fresh build/phase16/sweep invocation directory")
    invocation_dir = os.path.dirname(receipt_path)
    if os.path.exists(invocation_dir):
        raise SweepError("strict sweep invocation directory must be fresh")
    os.makedirs(os.path.dirname(invocation_dir), mode=0o700, exist_ok=True)
    os.makedirs(invocation_dir, mode=0o700)
    os.chmod(invocation_dir, 0o700)
    return invocation_dir, receipt_path, receipt_relative


def sweep_pair_strict(base, head, roster, roster_path, receipt_value,
                      allow_head_superset=False, invocation_argv=None):
    if base != PHASE15_BASE:
        raise SweepError("strict prior-profile sweep base must be the exact Phase 15 code head")
    invocation_dir, receipt_path, receipt_relative = initialize_invocation(receipt_value)
    roster_file = checked_path(roster_path, "roster path")
    roster_relative = os.path.relpath(roster_file, ROOT)
    source_hash = sha256_file(os.path.join(ROOT, SWEEP_SOURCE))
    roster_hash = sha256_file(roster_file)
    receipt = {
        "schema": "t64.phase16-prior-sweep.v1",
        "status": "running",
        "phase15_base": PHASE15_BASE,
        "roster": {"path": roster_relative, "sha256": roster_hash,
                   "count": len(roster), "ids": roster},
        "source": {"base": source_tree_identity(base), "head": source_tree_identity(head),
                   "probe_source_sha256": source_hash},
        "build_policy": {
            "generator": "Ninja", "build_type": "Release", "werror": True,
            "targets": ["t64_core", "t64_sha256"], "parallel_jobs": 4,
            "normalized_packet_build_id": FORCED_BUILD_ID,
            "probe_flags": SWEEP_FLAGS,
        },
        "fixture_manifest_sha256": None,
        "fixture_snapshot_sha256": None,
        "fixtures": [],
        "base": {"coverage": []},
        "head": {"coverage": []},
        "comparison": {"shared": 0, "differences": 0, "head_only": 0},
        "invocation": {
            "argv": invocation_argv or [], "receipt": receipt_relative,
            "local_only": True,
        },
        "future_ownership": {
            "phase17": "W5 descriptor ownership remains with Phase 17",
            "phase18": ["W1 qualification", "W3 qualification", "W4 documentation"],
        },
    }

    def save(status, failure=None):
        receipt["status"] = status
        if failure is not None:
            receipt["failure"] = failure
        write_private_json(receipt_path, receipt)

    try:
        authority = check_roster_authority(roster, base, head, allow_head_superset)
        receipt["roster_authority"] = authority
        pins, manifest_hash, _source = fixture_pins()
        receipt["fixture_manifest_sha256"] = manifest_hash
        snapshot, snapshot_records, snapshot_hash = make_fixture_snapshot(invocation_dir, pins)
        snapshot_problems = verify_fixture_snapshot(snapshot, pins, snapshot_hash)
        if snapshot_problems:
            raise SweepError("pre-use fixture snapshot: " + "; ".join(snapshot_problems))
        receipt["fixtures"] = snapshot_records
        receipt["fixture_snapshot_sha256"] = snapshot_hash
        receipt["fixture_snapshot_path"] = os.path.relpath(snapshot, ROOT)
        receipt["authored_candidate"] = {
            "name": AUTHORED_CANDIDATE, "size_bytes": 4096,
            "source_sha256": source_hash,
            "generated_in_memory": True,
        }
        sweep_root = os.path.relpath(os.path.join(invocation_dir, "trees"), ROOT)
        snapshot_path = os.path.relpath(snapshot, ROOT)
        with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:
            base_job = pool.submit(strict_tree_result, "base", base, roster,
                                   os.path.join(ROOT, snapshot_path), sweep_root)
            head_job = pool.submit(strict_tree_result, "head", head, roster,
                                   os.path.join(ROOT, snapshot_path), sweep_root)
            base_lines, base_result = base_job.result()
            head_lines, head_result = head_job.result()
        base_result["coverage_check"] = strict_output(base_lines, roster)["problems"]
        head_result["coverage_check"] = strict_output(head_lines, roster)["problems"]
        receipt["base"] = base_result
        receipt["head"] = head_result
        shared, differences, head_only, detail = compare(base_lines, head_lines)
        receipt["comparison"] = {
            "shared": shared, "differences": differences, "head_only": head_only,
        }
        receipt["raw_output_hashes_sorted"] = [
            {"role": role, "sha256": result["artifacts"]["raw_stdout_sha256"]}
            for role, result in (("base", base_result), ("head", head_result))
        ]
        receipt["host_tools"] = host_tool_identities()
        coverage_problems_all = base_result["coverage_check"] + head_result["coverage_check"]
        if coverage_problems_all:
            receipt["coverage_problems"] = coverage_problems_all
            save("coverage_failed")
            for issue in coverage_problems_all:
                log("coverage: " + issue)
            return {"status": "coverage_failed", "differences": differences,
                    "head_only": head_only, "receipt": receipt_relative}
        if differences or head_only:
            receipt["differences"] = detail
            save("comparison_failed")
            log("sweep: %d shared lines, %d differences, %d head-only lines" %
                (shared, differences, head_only))
            for line in detail[:12]:
                log(line)
            return {"status": "comparison_failed", "differences": differences,
                    "head_only": head_only, "receipt": receipt_relative}
        save("pass")
        log("sweep: %d shared lines, 0 differences, 0 head-only lines" % shared)
        return {"status": "pass", "differences": 0, "head_only": 0,
                "receipt": receipt_relative}
    except (SweepError, OSError, ValueError, json.JSONDecodeError) as error:
        save("failed", scrub(str(error)))
        raise


def committed_file_sha256(commit, relative):
    done = git(["show", commit + ":" + relative], text=False)
    if done.returncode != 0:
        raise SweepError("cannot read committed source %s at %s" %
                         (relative, commit[:12]))
    return sha256_bytes(done.stdout)


def portable_receipt(actual_receipt_path, output_path=None):
    """Validate the private run against its artifacts and write portable evidence."""
    destination = (checked_portable_out(output_path) if output_path is not None
                   else os.path.join(ROOT, PORTABLE_DEFAULT_OUTPUT))
    actual_path = checked_path(actual_receipt_path, "actual receipt path")
    actual_relative = os.path.relpath(actual_path, ROOT)
    if not actual_relative.startswith(PHASE16_SWEEP_ROOT + os.sep):
        raise SweepError("actual receipt must be under ignored build/phase16/sweep")
    try:
        with open(actual_path, "r", encoding="utf-8") as handle:
            actual = json.load(handle)
    except (OSError, json.JSONDecodeError) as error:
        raise SweepError("actual private receipt cannot be read") from error
    if actual.get("schema") != "t64.phase16-prior-sweep.v1" or actual.get("status") != "pass":
        raise SweepError("actual private receipt is not a passing strict roster run")
    if actual.get("phase15_base") != PHASE15_BASE:
        raise SweepError("actual receipt does not bind the exact Phase 15 code head")
    roster_record = actual.get("roster", {})
    roster = roster_record.get("ids", [])
    if roster_record.get("path") != "docs/evidence/phase16-prior-profile-roster.txt":
        raise SweepError("actual receipt names a different roster file")
    roster_file = os.path.join(ROOT, roster_record["path"])
    current_roster = read_roster(roster_record["path"])
    if (current_roster != roster or len(roster) != 29
            or sha256_file(roster_file) != roster_record.get("sha256")):
        raise SweepError("actual receipt roster differs from the committed Phase 15 roster")

    source = actual.get("source", {})
    base_source = source.get("base", {})
    head_source = source.get("head", {})
    base = base_source.get("commit")
    head = head_source.get("commit")
    if base != PHASE15_BASE or not BASE_PATTERN.fullmatch(head or ""):
        raise SweepError("actual source commit identities are invalid")
    if (source_tree_identity(base) != base_source
            or source_tree_identity(head) != head_source):
        raise SweepError("actual source tree identity differs from Git")
    authority = check_roster_authority(
        roster, base, head,
        actual.get("roster_authority", {}).get("head_registry_policy") == "superset")
    if actual.get("roster_authority") != authority:
        raise SweepError("actual receipt registry/archive authority differs from source")

    pins, manifest_hash, _probe_source = fixture_pins()
    if actual.get("fixture_manifest_sha256") != manifest_hash:
        raise SweepError("actual fixture manifest differs from the current pinned manifest")
    if actual.get("fixtures") != pins:
        raise SweepError("actual fixture record set differs from the manifest pins")
    invocation_dir = os.path.dirname(actual_path)
    snapshot_dir = os.path.join(invocation_dir, "fixtures")
    snapshot_hash = actual.get("fixture_snapshot_sha256")
    snapshot_problems = verify_fixture_snapshot(snapshot_dir, pins, snapshot_hash)
    if snapshot_problems:
        raise SweepError("actual shared fixture snapshot: " + "; ".join(snapshot_problems))

    driver_source_sha = committed_file_sha256(head, "scripts/digest-sweep.py")
    probe_source_sha = committed_file_sha256(head, SWEEP_SOURCE)
    if probe_source_sha != source.get("probe_source_sha256"):
        raise SweepError("actual probe source digest differs from its committed source revision")
    role_results = {}
    role_lines = {}
    for role, commit in (("base", base), ("head", head)):
        result = actual.get(role, {})
        if result.get("source") != source.get(role):
            raise SweepError("%s role source identity differs from the run header" % role)
        expected_build_identity = original_build_identity(commit)
        if result.get("build_identity") != expected_build_identity:
            raise SweepError("%s original build identity differs from source" % role)
        if result.get("normalized_build_id") != FORCED_BUILD_ID:
            raise SweepError("%s packet-bearing build identity is not normalized" % role)
        raw_path = checked_path(result.get("raw_output", ""), "%s raw output" % role)
        sorted_path = checked_path(result.get("sorted_output", ""), "%s sorted output" % role)
        with open(raw_path, "r", encoding="utf-8") as handle:
            raw_text = handle.read()
        raw_lines = raw_text.splitlines()
        parsed = strict_output(sorted_lines(raw_lines), roster)
        if parsed["problems"]:
            raise SweepError("%s raw output failed strict validation: %s" %
                             (role, "; ".join(parsed["problems"])))
        if result.get("coverage") != parsed["coverage"]:
            raise SweepError("%s receipt coverage differs from its raw output" % role)
        if result.get("coverage_check"):
            raise SweepError("%s receipt contains a failed coverage check" % role)
        normalized = "\n".join(sorted_lines(raw_lines)) + "\n"
        with open(sorted_path, "r", encoding="utf-8") as handle:
            if handle.read() != normalized:
                raise SweepError("%s sorted output differs from raw output" % role)
        tree_dirname = os.path.dirname(raw_path)
        probe_path = os.path.join(tree_dirname, "sweep")
        core_path = os.path.join(tree_dirname, "build", "core", "libt64_core.a")
        artifacts = result.get("artifacts", {})
        observed_artifacts = {
            "probe_sha256": sha256_file(probe_path),
            "core_archive_sha256": sha256_file(core_path),
            "probe_source_sha256": probe_source_sha,
            "raw_stdout_sha256": sha256_file(raw_path),
            "sorted_output_sha256": sha256_file(sorted_path),
        }
        if artifacts != observed_artifacts:
            raise SweepError("%s probe/core/output hashes differ from the actual artifacts" % role)
        if result.get("authored_candidate") != parsed["authored_candidate"]:
            raise SweepError("%s authored in-memory candidate record differs from raw output" % role)
        role_results[role] = result
        role_lines[role] = raw_lines

    shared, differences, head_only, detail = compare(role_lines["base"], role_lines["head"])
    comparison = {"shared": shared, "differences": differences,
                  "head_only": head_only}
    if comparison != actual.get("comparison") or differences or head_only:
        raise SweepError("actual raw outputs do not match the passing comparison summary")
    expected_raw_hashes = [
        {"role": role, "sha256": role_results[role]["artifacts"]["raw_stdout_sha256"]}
        for role in ("base", "head")
    ]
    if actual.get("raw_output_hashes_sorted") != expected_raw_hashes:
        raise SweepError("actual raw output hash ledger is not sorted or does not match files")
    host_tools = actual.get("host_tools", [])
    if sorted(tool.get("name") for tool in host_tools) != sorted(
            ["cmake", "ninja", "cc", "git", "tar", "python3"]):
        raise SweepError("actual host tool identity set is incomplete")
    if actual.get("build_policy", {}).get("normalized_packet_build_id") != FORCED_BUILD_ID:
        raise SweepError("actual build policy does not retain the normalized packet build ID")

    descriptor_14 = authority["descriptor_14_ids"]
    authored_candidate = role_results["base"]["authored_candidate"]
    if role_results["head"]["authored_candidate"] != authored_candidate:
        raise SweepError("the two probes did not use identical authored candidate bytes")
    raw_hashes = [
        {"role": role,
         "sha256": role_results[role]["artifacts"]["raw_stdout_sha256"]}
        for role in ("base", "head")
    ]
    sorted_hashes = [
        {"role": role,
         "sha256": role_results[role]["artifacts"]["sorted_output_sha256"]}
        for role in ("base", "head")
    ]
    def portable_role(role):
        result = role_results[role]
        return {
            "source": result["source"],
            "original_build_identity": result["build_identity"],
            "normalized_packet_build_id": result["normalized_build_id"],
            "native_core_archive_sha256": result["artifacts"]["core_archive_sha256"],
            "probe_binary_sha256": result["artifacts"]["probe_sha256"],
            "probe_source_sha256": result["artifacts"]["probe_source_sha256"],
            "raw_output_sha256": result["artifacts"]["raw_stdout_sha256"],
            "sorted_output_sha256": result["artifacts"]["sorted_output_sha256"],
            "coverage": result["coverage"],
        }

    portable = {
        "schema": "t64.phase16-prior-sweep.portable.v1",
        "status": "pass",
        "claim_scope": "Pre-change profile descriptor and machine digest continuity for the exact Phase 15 registered roster; not a hardware accuracy or compatibility claim.",
        "authority": {
            "phase15_base_commit": PHASE15_BASE,
            "roster_count": len(roster),
            "descriptor_14_ids": descriptor_14,
            "archive_verification_sha256": authority["archive_verification_sha256"],
            "archive_final_head_sha256": authority["archive_final_head_sha256"],
            "head_registry_policy": authority["head_registry_policy"],
        },
        "roster": {
            "path": roster_record["path"],
            "sha256": roster_record["sha256"],
            "ids": roster,
        },
        "source_revisions": {
            "base": base_source,
            "head": head_source,
            "sweep_driver": {
                "path": "scripts/digest-sweep.py",
                "commit": head,
                "sha256": driver_source_sha,
            },
            "probe_source": {
                "path": SWEEP_SOURCE,
                "commit": head,
                "sha256": probe_source_sha,
            },
        },
        "build": {
            "policy": actual["build_policy"],
            "host_tools": host_tools,
            "normalized_packet_build_id": FORCED_BUILD_ID,
        },
        "fixtures": {
            "manifest_path": FIXTURE_MANIFEST,
            "manifest_sha256": manifest_hash,
            "snapshot_sha256": snapshot_hash,
            "snapshot_custody": "Private ignored build/phase16/sweep output; the portable record carries manifest pins, not ROM bytes.",
            "files": pins,
            "authored_candidate": {
                "name": authored_candidate["name"],
                "size_bytes": authored_candidate["size_bytes"],
                "sha256": authored_candidate["sha256"],
                "generated_in_memory": True,
                "probe_source_sha256": probe_source_sha,
            },
        },
        "base": portable_role("base"),
        "head": portable_role("head"),
        "raw_output_hashes_sorted": raw_hashes,
        "sorted_output_hashes_sorted": sorted_hashes,
        "comparison": comparison,
        "legacy_profiles": len(roster),
        "changed_old_profiles": differences,
        "phase15_base": dict(base_source),
        "reviewed_head": dict(head_source),
        "checks": {
            "source_and_tree_identities": "pass",
            "phase15_roster_and_four_descriptor14_ids": "pass",
            "same_manifest_pinned_fixture_snapshot": "pass",
            "public_profile_hash_and_tick_zero_admission_for_each_id_on_each_tree": "pass",
            "unique_observation_keys_and_exact_id_sets": "pass",
            "normalized_build_identity": "pass",
            "comparison": "pass",
        },
        "invocation": {
            "argv": ["python3", "-B", "scripts/digest-sweep.py"] +
                    actual.get("invocation", {}).get("argv", []),
            "actual_receipt": actual_relative,
            "actual_receipt_sha256": sha256_file(actual_path),
            "private_raw_logs_directory": os.path.relpath(invocation_dir, ROOT),
        },
        "phase18_rerun": {
            "purpose": "Run from the Phase 18 HEAD; keep the full prior 29-ID roster and allow only a registry superset.",
            "command": "python3 -B scripts/digest-sweep.py --base %s --head HEAD --roster %s --receipt build/phase16/sweep/run-<fresh-invocation>/receipt.json --allow-head-registry-superset" %
                       (PHASE15_BASE, roster_record["path"]),
        },
        "future_ownership": {
            "phase17": "W5 descriptor ownership remains with Phase 17.",
            "phase18": ["W1 qualification", "W3 qualification", "W4 documentation"],
        },
    }
    with open(destination, "w", encoding="utf-8", newline="") as handle:
        handle.write(json.dumps(portable, sort_keys=True, indent=2) + "\n")
    os.chmod(destination, 0o644)
    log("portable receipt: PASS (29 IDs per tree, 0 differences)")
    return 0


def sweep_pair(base_spec, head_spec, head_extra, cache=None):
    """Build, run and compare two trees; return (shared, differences, head_only)."""
    base_ids = list(SHIPPED_IDS)
    head_ids = list(SHIPPED_IDS) + [i for i in head_extra if i not in SHIPPED_IDS]
    with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:
        base_job = pool.submit(prepare_tree, "base", base_spec)
        head_job = pool.submit(prepare_tree, "head", head_spec)
        base_dir = base_job.result()
        head_dir = head_job.result()
    with concurrent.futures.ThreadPoolExecutor(max_workers=2) as pool:
        if cache is not None and base_dir in cache:
            base_lines = cache[base_dir]
            head_job = pool.submit(run_sweep, head_dir, head_ids)
        else:
            base_job = pool.submit(run_sweep, base_dir, base_ids)
            head_job = pool.submit(run_sweep, head_dir, head_ids)
            base_lines = base_job.result()
            if cache is not None:
                cache[base_dir] = base_lines
        head_lines = head_job.result()
    problems = coverage_problems(base_lines, base_ids)
    if problems:
        raise SweepError("coverage: " + "; ".join(problems[:4]))
    shared, differences, head_only, detail = compare(base_lines, head_lines)
    base_name = base_spec[:12] if isinstance(base_spec, str) else base_spec[1][:12]
    if isinstance(head_spec, tuple):
        head_name = "seeded"
    elif head_spec == "WORKTREE":
        head_name = "worktree"
    else:
        head_name = head_spec[:12]
    summary = "sweep: %d shared lines, %d differences, %d head-only lines" % (
        shared, differences, head_only)
    write_report("%s-%s.txt" % (base_name, head_name), summary, detail)
    log(summary)
    for line in detail[:12]:
        log(line)
    return shared, differences, head_only


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__,
                                     formatter_class=argparse.RawTextHelpFormatter)
    parser.add_argument("--base")
    parser.add_argument("--head")
    parser.add_argument("--head-extra-id", action="append", default=[])
    parser.add_argument("--roster")
    parser.add_argument("--receipt")
    parser.add_argument("--allow-head-registry-superset", action="store_true")
    parser.add_argument("--portable-from")
    parser.add_argument("--portable-out")
    parser.add_argument("--selftest", action="store_true")
    parser.add_argument("--selftest-roster", action="store_true")
    try:
        args = parser.parse_args(argv)
    except SystemExit as error:
        return 2 if error.code not in (0, None) else 0
    try:
        problems = constant_problems()
        if problems:
            raise SweepError("constants: " + "; ".join(problems))
        if args.portable_from:
            if (args.base or args.head or args.head_extra_id or args.roster
                    or args.receipt or args.allow_head_registry_superset
                    or args.selftest or args.selftest_roster):
                raise SweepError("--portable-from takes no other option except --portable-out")
            return portable_receipt(args.portable_from, args.portable_out)
        if args.portable_out:
            raise SweepError("--portable-out requires --portable-from")
        if args.selftest:
            if (args.base or args.head or args.head_extra_id or args.roster
                    or args.receipt or args.allow_head_registry_superset
                    or args.selftest_roster):
                raise SweepError("--selftest takes no other option")
            return selftest()
        if args.selftest_roster:
            if (args.base or args.head or args.head_extra_id or args.roster
                    or args.receipt or args.allow_head_registry_superset):
                raise SweepError("--selftest-roster takes no other option")
            return selftest_roster()
        if args.roster or args.receipt:
            if not args.roster or not args.receipt:
                raise SweepError("--roster and --receipt must be used together")
            if args.head_extra_id:
                raise SweepError("--roster cannot be combined with --head-extra-id")
            if not args.base or not args.head:
                raise SweepError("strict roster mode requires --base COMMIT --head REF")
            base = resolve_base(args.base)
            head = resolve_head(args.head)
            roster = read_roster(args.roster)
            result = sweep_pair_strict(
                base, head, roster, args.roster, args.receipt,
                allow_head_superset=args.allow_head_registry_superset,
                invocation_argv=argv,
            )
            if result["status"] == "coverage_failed":
                return 2
            return 1 if result["differences"] or result["head_only"] else 0
        if args.allow_head_registry_superset:
            raise SweepError("--allow-head-registry-superset requires --roster and --receipt")
        if not args.base or not args.head:
            raise SweepError("usage: --base COMMIT --head REF|WORKTREE")
        base = resolve_base(args.base)
        head = resolve_head(args.head)
        _shared, differences, _head_only = sweep_pair(base, head, args.head_extra_id)
    except SweepError as error:
        log("error: " + str(error))
        return 2
    return 1 if differences else 0


def parse_roster_lines(lines):
    """Parse a sorted, unique explicit profile ID roster."""
    roster = []
    seen = set()
    for number, raw in enumerate(lines, 1):
        profile_id = raw.strip()
        if not profile_id or profile_id.startswith("#"):
            continue
        if not PROFILE_ID_PATTERN.fullmatch(profile_id):
            raise SweepError("roster line %d is not a profile ID" % number)
        if profile_id in seen:
            raise SweepError("roster repeats profile ID %s" % profile_id)
        seen.add(profile_id)
        roster.append(profile_id)
    if not roster:
        raise SweepError("roster is empty")
    if roster != sorted(roster):
        raise SweepError("roster IDs must be sorted")
    return roster


def read_roster(path):
    roster_path = checked_path(path, "roster path")
    if not os.path.isfile(roster_path) or os.path.islink(roster_path):
        raise SweepError("roster path must name a regular repository file")
    try:
        with open(roster_path, "r", encoding="utf-8") as handle:
            return parse_roster_lines(handle)
    except (OSError, UnicodeError) as error:
        raise SweepError("roster cannot be read as UTF-8") from error


def selftest_roster():
    """Assert that strict roster and fixture snapshot guards fail closed."""
    ok = True
    def check(name, condition):
        nonlocal ok
        log("selftest-roster: %s: %s" % (name, "PASS" if condition else "FAIL"))
        ok = ok and condition

    ids = read_roster(os.path.join("docs", "evidence",
                                   "phase16-prior-profile-roster.txt"))
    check("sorted unique roster parsing",
          parse_roster_lines(ids) == ids and len(ids) == 29)
    try:
        parse_roster_lines(["profile-a", "profile-a"])
        duplicate_refused = False
    except SweepError:
        duplicate_refused = True
    check("duplicate roster ID refused", duplicate_refused)
    try:
        parse_roster_lines(["profile-b", "profile-a"])
        unordered_refused = False
    except SweepError:
        unordered_refused = True
    check("unsorted roster refused", unordered_refused)

    synthetic_registry = {profile_id: 13 for profile_id in ids}
    for profile_id in EXPECTED_DESCRIPTOR_14_IDS:
        synthetic_registry[profile_id] = 14
    check("exact base and head registries accepted",
          not registry_set_problems(ids, synthetic_registry,
                                    dict(synthetic_registry), False))
    missing_si_v3 = EXPECTED_DESCRIPTOR_14_IDS[0]
    missing_base = dict(synthetic_registry)
    del missing_base[missing_si_v3]
    check("missing si-v3 base ID refused",
          bool(registry_set_problems(ids, missing_base,
                                     dict(synthetic_registry), False)))
    missing_head = dict(synthetic_registry)
    del missing_head[missing_si_v3]
    check("missing si-v3 head ID refused",
          bool(registry_set_problems(ids, synthetic_registry,
                                     missing_head, False)))
    substituted = dict(synthetic_registry)
    del substituted[missing_si_v3]
    substituted["unknown-profile-v1"] = 14
    check("unknown registry substitution refused",
          bool(registry_set_problems(ids, substituted,
                                     dict(synthetic_registry), False)))
    superset = dict(synthetic_registry)
    superset["new-phase18-profile-v1"] = 15
    check("head-only registry extra refused in Phase 16",
          bool(registry_set_problems(ids, synthetic_registry, superset, False)))
    check("Phase 18 head registry superset accepted",
          not registry_set_problems(ids, synthetic_registry, superset, True))

    def digest(label):
        return hashlib.sha256(label.encode("ascii")).hexdigest()

    def synthetic_lines(roster, no_admission=None, omit_ids=None,
                        unknown_substitution=False):
        no_admission = no_admission or {}
        omit_ids = set(omit_ids or ())
        lines = ["build %s" % FORCED_BUILD_ID,
                 "candidate authored-4k 4096 %s" % digest("authored")]
        for profile_id in roster:
            if profile_id in omit_ids:
                continue
            lines.append("profile %s %s" %
                         (profile_id, digest("profile:" + profile_id)))
            if profile_id in no_admission:
                mode = no_admission[profile_id]
                if mode == "skip":
                    lines.append("skip %s audio-pcm.z64 refused" % profile_id)
                else:
                    lines.append("stop %s audio-pcm.z64 16 1 2 0" % profile_id)
                continue
            lines.append("%s audio-pcm.z64 0 %s" %
                         (profile_id, digest("admit:" + profile_id)))
            lines.append("%s audio-pcm.z64 16 %s" %
                         (profile_id, digest("tick16:" + profile_id)))
        if unknown_substitution:
            unknown = "unknown-profile-v1"
            lines.append("profile %s %s" % (unknown, digest("profile:" + unknown)))
            lines.append("%s audio-pcm.z64 0 %s" %
                         (unknown, digest("admit:" + unknown)))
        return lines

    full_lines = synthetic_lines(ids)
    full_result = strict_output(full_lines, ids)
    check("complete public digest and admission rows accepted",
          not full_result["problems"] and len(full_result["coverage"]) == 29)
    malformed_candidate = list(full_lines)
    candidate_index = next(i for i, line in enumerate(malformed_candidate)
                           if line.startswith("candidate authored-4k "))
    malformed_candidate[candidate_index] = "candidate authored-4k not-a-size %s" % digest("authored")
    check("malformed in-memory candidate identity refused",
          bool(strict_output(malformed_candidate, ids)["malformed"]))
    base_missing_result = strict_output(
        synthetic_lines(ids, omit_ids={missing_si_v3}), ids)
    head_missing_result = strict_output(
        synthetic_lines(ids, omit_ids={missing_si_v3}), ids)
    check("omitted si-v3 output refused on either tree",
          bool(base_missing_result["missing_profile_ids"])
          and bool(head_missing_result["missing_admission_ids"]))

    no_admission = synthetic_lines(
        ids, no_admission={EXPECTED_DESCRIPTOR_14_IDS[0]: "skip",
                           EXPECTED_DESCRIPTOR_14_IDS[1]: "stop"})
    no_admission_result = strict_output(no_admission, ids)
    check("skip and stop without tick-zero witness refused",
          set(no_admission_result["missing_admission_ids"]) ==
          set(EXPECTED_DESCRIPTOR_14_IDS[:2]))

    duplicated = full_lines + [next(line for line in full_lines
                                    if line.startswith(ids[0] + " audio-pcm.z64 0 "))]
    duplicate_result = strict_output(duplicated, ids)
    check("duplicate comparison row refused", bool(duplicate_result["duplicate_keys"]))
    substituted_lines = synthetic_lines(ids, omit_ids={missing_si_v3},
                                        unknown_substitution=True)
    substituted_result = strict_output(substituted_lines, ids)
    check("unknown observed ID cannot substitute for prior ID",
          missing_si_v3 in substituted_result["missing_profile_ids"]
          and "unknown-profile-v1" in substituted_result["unexpected_ids"])

    base_lines = full_lines
    changed_profile_lines = list(full_lines)
    profile_prefix = "profile %s " % ids[0]
    profile_index = next(i for i, line in enumerate(changed_profile_lines)
                         if line.startswith(profile_prefix))
    changed_profile_lines[profile_index] = profile_prefix + digest("changed-profile")
    changed_profile_diffs = compare(base_lines, changed_profile_lines)[1]
    changed_checkpoint_lines = list(full_lines)
    checkpoint_prefix = "%s audio-pcm.z64 16 " % ids[0]
    checkpoint_index = next(i for i, line in enumerate(changed_checkpoint_lines)
                            if line.startswith(checkpoint_prefix))
    changed_checkpoint_lines[checkpoint_index] = checkpoint_prefix + digest("changed-tick")
    changed_checkpoint_diffs = compare(base_lines, changed_checkpoint_lines)[1]
    check("changed profile descriptor digest differs",
          changed_profile_diffs > 0)
    check("changed checkpoint digest differs",
          changed_checkpoint_diffs > 0)
    head_extra_lines = full_lines + [
        "profile new-phase18-profile-v1 %s" % digest("new profile"),
    ]
    head_extra_result = strict_output(head_extra_lines, ids)
    check("one-sided observed extra refused",
          bool(head_extra_result["unexpected_ids"])
          and compare(base_lines, head_extra_lines)[2] > 0)

    expected = [{"name": "fixture.z64", "size_bytes": 4,
                 "sha256": "a" * 64}]
    mutated = [{"name": "fixture.z64", "size_bytes": 4,
                "sha256": "b" * 64}]
    check("mutated fixture pin refused",
          bool(fixture_snapshot_problems(expected, mutated, sha256_json(expected))))
    check("mutated fixture snapshot digest refused",
          bool(fixture_snapshot_problems(expected, expected, digest("wrong snapshot"))))
    check("exact fixture snapshot accepted",
          not fixture_snapshot_problems(expected, expected, sha256_json(expected)))
    log("selftest-roster: %s" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


# The seeded edit of the selftest: one character of the digest domain string of
# state version 20, which only the rdp-blender-v6 id hashes. The edit is made
# in the scratch copy of the head tree; the working tree is never touched.
SEED_FILE = "core/t64_digest.c"
SEED_OLD = '"t64.state.rdp.vi.blender.20"'
SEED_NEW = '"t64.state.rdp.vi.blender.2X"'
SEED_IDS = {"ntsc-cart-4m-openipl3-rdram-b-t1-rdp-blender-v6"}


def line_id(line):
    tokens = line.split()
    return tokens[1] if tokens and tokens[0] in ("skip", "stop") else tokens[0]


def selftest():
    """Prove that the sweep reports no difference for identical trees, reports
    a difference confined to the right ids for a seeded digest edit, and
    refuses a symbolic base. Exit 0 only when all three hold."""
    head = git(["rev-parse", "HEAD"]).stdout.strip()
    resolve_base(head)
    cache = {}
    ok = True

    shared, differences, _head_only = sweep_pair(head, head, [], cache)
    if differences == 0 and shared > 0:
        log("selftest: identical trees 0 differences (%d shared lines)" % shared)
    else:
        log("selftest: FAIL identical trees reported %d differences" % differences)
        ok = False

    seeded = ("edit", head, SEED_FILE, SEED_OLD, SEED_NEW)
    report = os.path.join(ROOT, REPORT_ROOT, "%s-seeded.txt" % head[:12])
    _shared, differences, _head_only = sweep_pair(head, seeded, [], cache)
    with open(report, "r", encoding="utf-8") as handle:
        changed = {line_id(l[2:]) for l in handle.read().split("\n")
                   if l.startswith(("< ", "> "))}
    if differences > 0 and changed and changed <= SEED_IDS:
        log("selftest: seeded edit detected (%d differences, only the ids of state version 20)"
            % differences)
    else:
        log("selftest: FAIL seeded edit gave %d differences in %d ids"
            % (differences, len(changed)))
        ok = False

    done = subprocess.run(
        [sys.executable, "-B", os.path.join(ROOT, "scripts", "digest-sweep.py"),
         "--base", "HEAD", "--head", "HEAD"],
        cwd=ROOT, capture_output=True, text=True, check=False)
    if done.returncode == 2 and "base must be a 40-hex commit id" in done.stdout:
        log("selftest: symbolic base refused with exit 2")
    else:
        log("selftest: FAIL symbolic base exit %d" % done.returncode)
        ok = False

    invalid_destinations = [
        "", "/tmp/portable.json", "../portable.json",
        "docs/evidence", "docs/evidence/portable.txt",
        "no/such/directory/portable.json",
    ]
    refused = 0
    for value in invalid_destinations:
        try:
            checked_portable_out(value)
        except SweepError as error:
            if "portable" in str(error).lower():
                refused += 1
    if refused == len(invalid_destinations):
        log("selftest: invalid portable destinations refused (%d)"
            % refused)
    else:
        log("selftest: FAIL only %d of %d portable destinations refused"
            % (refused, len(invalid_destinations)))
        ok = False

    log("selftest: %s" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
