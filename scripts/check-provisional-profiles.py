#!/usr/bin/env python3
"""Provisional profile list check (plan 13-08, CORE-07; closed by plan 15-11).

The descriptor 14 ids of milestone v1.3 were provisional until the Phase 15
close, when they were registered. docs/abi/provisional-profiles.txt keeps its
header; a row would read:

    ID :: reason

This check reads the profile descriptors of core/t64_machine.c (each
`t64_profile_descriptor NAME = { ... }` block: the profile_id string or a
string macro from a quoted local header, and the descriptor version, which is
either an explicit `.descriptor_version = N` or the one of the `#define` macro
the block expands) and enforces:

  1. every row names a registered id, and no id is listed twice;
  2. the list has zero rows: the v1.3 ids (descriptor version 14) were
     registered at the Phase 15 close, so no id is provisional (before the
     close this rule read 'every registered descriptor 14 id is listed');
  3. a row that does not parse, or a descriptor block whose id or descriptor
     version cannot be read, is an error (the check fails closed);
  4. at least one descriptor block is read (an empty parse is an error).

Delisting moved no digest, because the list is documentation read only by
this check and by the digest sweep wrapper of scripts/preflight.sh.

Modes:
  --check      check the repository files (default when no mode is given)
  --selftest   run the synthetic cases (an empty list passes with or without
               descriptor 14 ids, one row in a closed list fails, an
               unregistered row fails, parse errors fail)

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
_ID = re.compile(r'\.profile_id\s*=\s*(?:"([^"]*)"|([A-Za-z_]\w*))')
_VERSION = re.compile(r"\.descriptor_version\s*=\s*(\d+)u?\b")
_STRING_MACRO = re.compile(
    r'^[ \t]*#define[ \t]+(\w+)[ \t]+"([^"]*)"[ \t]*$', re.MULTILINE
)
_INCLUDE = re.compile(r'^[ \t]*#include[ \t]+"([^"]+)"', re.MULTILINE)
_ROW = re.compile(r"^([A-Za-z0-9][A-Za-z0-9._-]*) :: (\S.*)$")


def registry_ids(text: str, included_text: str = "") -> tuple[dict[str, int], list[str]]:
    """Map every registered id to its descriptor version; also the errors."""

    macro_text = text + "\n" + included_text
    macro_versions: dict[str, int] = {}
    macro_strings = {
        match.group(1): match.group(2) for match in _STRING_MACRO.finditer(macro_text)
    }
    for match in _MACRO.finditer(macro_text):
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
        profile_id = id_match.group(1)
        if profile_id is None:
            profile_id = macro_strings.get(id_match.group(2))
        if not profile_id:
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
                % (name, profile_id)
            )
            continue
        if profile_id in ids:
            errors.append("registered id listed twice in the registry: %s" % profile_id)
            continue
        ids[profile_id] = number
    if not ids and not errors:
        errors.append("no profile descriptor was read from %s" % REGISTRY)
    return ids, errors


def registry_source() -> tuple[str, str]:
    """Read the registry plus its quoted local headers for macro identities."""

    root = ROOT.resolve()
    path = (root / REGISTRY).resolve()
    registry = path.read_text(encoding="utf-8")
    pending = [path]
    visited = {path}
    included: list[str] = []
    while pending:
        current = pending.pop()
        source = registry if current == path else current.read_text(encoding="utf-8")
        for match in _INCLUDE.finditer(source):
            candidate = (current.parent / match.group(1)).resolve()
            if root not in candidate.parents or not candidate.is_file() or candidate in visited:
                continue
            visited.add(candidate)
            pending.append(candidate)
            included.append(candidate.read_text(encoding="utf-8"))
    return registry, "\n".join(included)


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


def judge(registry_text: str, list_text: str, included_text: str = "") -> list[str]:
    ids, problems = registry_ids(registry_text, included_text)
    rows, row_errors = list_rows(list_text)
    problems += row_errors
    seen: set[str] = set()
    for row in rows:
        if row in seen:
            problems.append("row listed twice: %s" % row)
        seen.add(row)
        if row not in ids:
            problems.append("row is not a registered id: %s" % row)
    if rows:
        problems.append(
            "the list has %d rows; it closed with zero rows at the Phase 15 close "
            "(the descriptor %d ids are registered, not provisional)"
            % (len(rows), PROVISIONAL_DESCRIPTOR)
        )
    return problems


def check() -> int:
    registry, included_text = registry_source()
    listing = (ROOT / LIST_FILE).read_text(encoding="utf-8")
    problems = judge(registry, listing, included_text)
    for problem in problems:
        print("provisional-profiles: FAIL: " + problem)
    if problems:
        return 1
    ids, _ = registry_ids(registry, included_text)
    rows, _ = list_rows(listing)
    closed = sum(1 for version in ids.values() if version == PROVISIONAL_DESCRIPTOR)
    print(
        "provisional-profiles: PASS (%d registered ids, %d descriptor %d ids registered, "
        "zero rows)" % (len(ids), closed, PROVISIONAL_DESCRIPTOR)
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
_SYNTH_HEADER = '#define SYNTHETIC_ID "synthetic-id"\n'
_SYNTH_NO_14 = _SYNTH_REGISTRY.replace("14u", "13u")
# One descriptor 14 id (synthetic-b): a list naming it satisfies the pre-close
# rule, so the closed-list control below is decided by the zero-row rule alone.
_SYNTH_ONE_14 = _SYNTH_REGISTRY.replace(
    '"synthetic-c", .descriptor_version = 14u', '"synthetic-c", .descriptor_version = 13u'
)


def selftest() -> int:
    header = "# header\n\n"
    cases = [
        ("empty list, no descriptor 14 id", _SYNTH_NO_14, header, True),
        ("empty list, descriptor 14 ids registered", _SYNTH_REGISTRY, header, True),
        (
            "profile id defined in an included header",
            'static const t64_profile_descriptor macro_profile = { '
            '.profile_id = SYNTHETIC_ID, .descriptor_version = 13u };',
            header,
            True,
            _SYNTH_HEADER,
        ),
        (
            "one row in a closed list",
            _SYNTH_ONE_14,
            header + "synthetic-b :: reason\n",
            False,
        ),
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
            "all descriptor 14 ids listed (a closed list has no rows)",
            _SYNTH_REGISTRY,
            header + "synthetic-b :: reason\nsynthetic-c :: reason\n",
            False,
        ),
        (
            "row of a registered descriptor 13 id (a closed list has no rows)",
            _SYNTH_NO_14,
            header + "synthetic-a :: reason\n",
            False,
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
    for name, registry, listing, expect_pass, *includes in cases:
        passed = not judge(registry, listing, includes[0] if includes else "")
        verdict = passed == expect_pass
        print("selftest: %s: %s" % (name, "ok" if verdict else "WRONG"))
        ok = ok and verdict
    _, macro_version_errors = registry_ids(
        'static const t64_profile_descriptor q = { .profile_id = SYNTHETIC_ID };',
        _SYNTH_HEADER,
    )
    macro_version_diagnostic_ok = any(
        "(synthetic-id): no readable descriptor version" in error
        for error in macro_version_errors
    )
    print(
        "selftest: macro profile ID retained in descriptor-version error: %s"
        % ("ok" if macro_version_diagnostic_ok else "WRONG")
    )
    ok = ok and macro_version_diagnostic_ok
    ids, errors = registry_ids(_SYNTH_REGISTRY)
    macro_ok = (
        ids == {"synthetic-a": 13, "synthetic-b": 14, "synthetic-c": 14} and not errors
    )
    print("selftest: macro and explicit descriptor versions read: %s" % ("ok" if macro_ok else "WRONG"))
    ok = ok and macro_ok
    real_text, included_text = registry_source()
    real, real_errors = registry_ids(real_text, included_text)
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
