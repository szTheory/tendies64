#!/usr/bin/env python3
"""Provisional profile list check (plan 13-08, CORE-07).

The descriptor 14 ids of milestone v1.3 are provisional until the milestone
closes. docs/abi/provisional-profiles.txt lists them, one row per id:

    ID :: reason

This check reads the profile descriptors of core/t64_machine.c (each
`t64_profile_descriptor NAME = { ... }` block: the profile_id string and the
descriptor version, which is either an explicit `.descriptor_version = N` or
the one of the `#define` macro the block expands) and enforces:

  1. every row names a registered id, and no id is listed twice;
  2. every registered id whose descriptor version is 14 is listed;
  3. a row that does not parse, or a descriptor block whose id or descriptor
     version cannot be read, is an error (the check fails closed);
  4. at least one descriptor block is read (an empty parse is an error).

The Phase 15 close requires the list to have zero rows; delisting moves no
digest, because the list is documentation read only by this check and by the
digest sweep wrapper of scripts/preflight.sh.

Modes:
  --check      check the repository files (default when no mode is given)
  --selftest   run the synthetic cases (an unregistered row fails, an unlisted
               descriptor 14 id fails, an empty list with no descriptor 14 id
               passes, parse errors fail)

Exit codes: 0 pass, 1 a finding, 2 usage. Standard library only; run with
python3 -B.
"""

from __future__ import annotations

import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
REGISTRY = "core/t64_machine.c"
LIST_FILE = "docs/abi/provisional-profiles.txt"
PROVISIONAL_DESCRIPTOR = 14

_BLOCK = re.compile(
    r"t64_profile_descriptor\s+(\w+)\s*=\s*\{(.*?)\};", re.DOTALL
)
_MACRO = re.compile(
    r"^[ \t]*#define[ \t]+(\w+)((?:[^\n\\]|\\\n|\\.)*)", re.MULTILINE
)
_ID = re.compile(r'\.profile_id\s*=\s*"([^"]*)"')
_VERSION = re.compile(r"\.descriptor_version\s*=\s*(\d+)u?\b")
_ROW = re.compile(r"^([A-Za-z0-9][A-Za-z0-9._-]*) :: (\S.*)$")


def registry_ids(text: str) -> tuple[dict[str, int], list[str]]:
    """Map every registered id to its descriptor version; also the errors."""

    macro_versions: dict[str, int] = {}
    for match in _MACRO.finditer(text):
        found = _VERSION.search(match.group(2))
        if found:
            macro_versions[match.group(1)] = int(found.group(1))
    ids: dict[str, int] = {}
    errors: list[str] = []
    for match in _BLOCK.finditer(text):
        name, body = match.group(1), match.group(2)
        id_match = _ID.search(body)
        if not id_match:
            errors.append("descriptor %s has no readable profile_id" % name)
            continue
        version = _VERSION.search(body)
        number = int(version.group(1)) if version else None
        if number is None:
            for token in re.findall(r"\b[A-Za-z_]\w*\b", body):
                if token in macro_versions:
                    number = macro_versions[token]
                    break
        if number is None:
            errors.append(
                "descriptor %s (%s): no readable descriptor version"
                % (name, id_match.group(1))
            )
            continue
        if id_match.group(1) in ids:
            errors.append("registered id listed twice in the registry: %s" % id_match.group(1))
            continue
        ids[id_match.group(1)] = number
    if not ids and not errors:
        errors.append("no profile descriptor was read from %s" % REGISTRY)
    return ids, errors


def list_rows(text: str) -> tuple[list[str], list[str]]:
    rows: list[str] = []
    errors: list[str] = []
    for number, line in enumerate(text.splitlines(), 1):
        stripped = line.strip()
        if not stripped or stripped.startswith("#"):
            continue
        match = _ROW.match(stripped)
        if not match:
            errors.append("%s line %d: row is not 'ID :: reason'" % (LIST_FILE, number))
            continue
        rows.append(match.group(1))
    return rows, errors


def judge(registry_text: str, list_text: str) -> list[str]:
    ids, problems = registry_ids(registry_text)
    rows, row_errors = list_rows(list_text)
    problems += row_errors
    seen: set[str] = set()
    for row in rows:
        if row in seen:
            problems.append("row listed twice: %s" % row)
        seen.add(row)
        if row not in ids:
            problems.append("row is not a registered id: %s" % row)
    for profile_id, version in sorted(ids.items()):
        if version == PROVISIONAL_DESCRIPTOR and profile_id not in seen:
            problems.append(
                "registered descriptor %d id is not listed: %s"
                % (PROVISIONAL_DESCRIPTOR, profile_id)
            )
    return problems


def check() -> int:
    registry = (ROOT / REGISTRY).read_text(encoding="utf-8")
    listing = (ROOT / LIST_FILE).read_text(encoding="utf-8")
    problems = judge(registry, listing)
    for problem in problems:
        print("provisional-profiles: FAIL: " + problem)
    if problems:
        return 1
    ids, _ = registry_ids(registry)
    rows, _ = list_rows(listing)
    print(
        "provisional-profiles: PASS (%d registered ids, %d provisional rows)"
        % (len(ids), len(rows))
    )
    return 0


_SYNTH_REGISTRY = """
#define FAMILY_A_FIELDS \\
    .descriptor_version = 13u, \\
    .machine_model_version = 21u,
#define FAMILY_B_FIELDS \\
    .descriptor_version = 14u, \\
    .machine_model_version = 22u,
static const t64_profile_descriptor a_profile = {
    .profile_id = "synthetic-a", FAMILY_A_FIELDS};
static const t64_profile_descriptor b_profile = {
    .profile_id = "synthetic-b", FAMILY_B_FIELDS};
static const t64_profile_descriptor c_profile = {
    .profile_id = "synthetic-c", .descriptor_version = 14u,
    .machine_model_version = 22u};
"""
_SYNTH_NO_14 = _SYNTH_REGISTRY.replace("14u", "13u")


def selftest() -> int:
    header = "# header\n\n"
    cases = [
        ("empty list, no descriptor 14 id", _SYNTH_NO_14, header, True),
        ("empty list, descriptor 14 ids registered", _SYNTH_REGISTRY, header, False),
        (
            "unregistered row",
            _SYNTH_NO_14,
            header + "synthetic-z :: reason\n",
            False,
        ),
        (
            "one of two descriptor 14 ids unlisted",
            _SYNTH_REGISTRY,
            header + "synthetic-b :: reason\n",
            False,
        ),
        (
            "all descriptor 14 ids listed",
            _SYNTH_REGISTRY,
            header + "synthetic-b :: reason\nsynthetic-c :: reason\n",
            True,
        ),
        (
            "row of a descriptor 13 id is allowed (registered)",
            _SYNTH_NO_14,
            header + "synthetic-a :: reason\n",
            True,
        ),
        (
            "duplicate row",
            _SYNTH_NO_14,
            header + "synthetic-a :: r\nsynthetic-a :: r\n",
            False,
        ),
        ("malformed row", _SYNTH_NO_14, header + "synthetic-a\n", False),
        ("no descriptor read", "int x;\n", header, False),
        (
            "unreadable descriptor version",
            'static const t64_profile_descriptor q = { .profile_id = "q" };',
            header,
            False,
        ),
    ]
    ok = True
    for name, registry, listing, expect_pass in cases:
        passed = not judge(registry, listing)
        verdict = passed == expect_pass
        print("selftest: %s: %s" % (name, "ok" if verdict else "WRONG"))
        ok = ok and verdict
    ids, errors = registry_ids(_SYNTH_REGISTRY)
    macro_ok = (
        ids == {"synthetic-a": 13, "synthetic-b": 14, "synthetic-c": 14} and not errors
    )
    print("selftest: macro and explicit descriptor versions read: %s" % ("ok" if macro_ok else "WRONG"))
    ok = ok and macro_ok
    real, real_errors = registry_ids((ROOT / REGISTRY).read_text(encoding="utf-8"))
    real_ok = (
        not real_errors
        and len(real) >= 25
        and real.get("ntsc-cart-4m-openipl3-rdram-b-t1-si-v2") == 13
    )
    print("selftest: the real registry parses (%d ids): %s" % (len(real), "ok" if real_ok else "WRONG"))
    ok = ok and real_ok
    print("selftest: %s" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


def main(argv: list[str]) -> int:
    modes = [a for a in argv if a in ("--check", "--selftest")]
    if len(modes) != len(argv) or len(set(argv)) != len(argv):
        print("usage: check-provisional-profiles.py [--check] [--selftest]", file=sys.stderr)
        return 2
    status = 0
    if "--selftest" in modes:
        status = max(status, selftest())
    if "--check" in modes or not modes:
        status = max(status, check())
    return status


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
