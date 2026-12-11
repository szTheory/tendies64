#!/usr/bin/env python3
"""Check the Steam Deck install document and its ES-DE XML block.

    python3 -I -B scripts/check-release-docs.py --steam-deck
    python3 -I -B scripts/check-release-docs.py --selftest

--steam-deck (the default) reads docs/install/steam-deck.md from the
repository root derived from this script's path. It finds exactly one fenced
xml block, parses it with xml.etree.ElementTree, and asserts the documented
ES-DE system shape and the required Steam Deck facts. Every failed check
prints one line; exit 0 is clean, 1 is a failed check, and 2 is a read or
parse error.

--selftest writes a temporary good document and seeded bad documents and
asserts that the good document passes and each bad document fails.
"""

import re
import sys
import tempfile
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DOC = ROOT / "docs" / "install" / "steam-deck.md"
SOURCE_URL = (
    "https://gitlab.com/es-de/emulationstation-de/-/blob/master/INSTALL.md#es_systemsxml"
)

REQUIRED_STRINGS = (
    "128x96",
    "#203060",
    "16x16",
    "#f0c020",
    "(56,40)",
    "./run-tendies64.sh",
    "Add a Non-Steam Game",
    "custom_systems",
    SOURCE_URL,
)

# Private paths are assembled at run time so this source file carries no
# literal private path for the repository PII scan.
PRIVATE_PATTERNS = (
    re.compile("/" + "home" + r"/[A-Za-z0-9._-]+"),
    re.compile("/" + "Users" + r"/[A-Za-z0-9._-]+"),
)

EMAIL_RE = re.compile(r"[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z][A-Za-z]+")


def email_ok(match):
    local, _, domain = match.partition("@")
    local = local.lower()
    domain = domain.lower()
    if local == "noreply":
        return True
    if domain == "users.noreply.github.com":
        return True
    parts = domain.split(".")
    if len(parts) >= 2 and parts[-2] == "example" and parts[-1] in ("com", "org", "net"):
        return True
    if parts[-1] in ("invalid", "test", "example"):
        return True
    if parts[-1] in ("png", "jpg", "jpeg", "gif", "svg", "webp", "ico"):
        return True
    return False


def xml_block(text):
    """Return (block_text, errors) for exactly one fenced xml block."""
    lines = text.splitlines()
    blocks = []
    i = 0
    while i < len(lines):
        line = lines[i].strip()
        if line == "```xml":
            body = []
            i += 1
            while i < len(lines) and lines[i].strip() != "```":
                body.append(lines[i])
                i += 1
            if i >= len(lines):
                return None, ["xml: unterminated fenced xml block"]
            blocks.append("\n".join(body))
        i += 1
    if not blocks:
        return None, ["xml: no fenced xml block"]
    if len(blocks) > 1:
        return None, ["xml: expected exactly one fenced xml block, found %d" % len(blocks)]
    return blocks[0], []


def child_text(system, tag, errors):
    node = system.find(tag)
    if node is None or node.text is None:
        errors.append("xml: system is missing the mandatory <%s> tag" % tag)
        return None
    return node.text.strip()


def check_xml(block, errors):
    try:
        root = ET.fromstring(block)
    except ET.ParseError as exc:
        return "xml: the fenced block does not parse: %s" % exc
    if root.tag != "systemList":
        errors.append("xml: root tag is %r, expected 'systemList'" % root.tag)
        return None
    systems = [child for child in root if child.tag == "system"]
    if len(systems) != 1:
        errors.append("xml: expected exactly one <system>, found %d" % len(systems))
        return None
    system = systems[0]

    name = child_text(system, "name", errors)
    if name is not None and name != "tendies64":
        errors.append("xml: <name> is %r, expected 'tendies64'" % name)

    fullname = child_text(system, "fullname", errors)
    if fullname is not None and "Tendies64 Developer Preview" not in fullname:
        errors.append("xml: <fullname> does not contain 'Tendies64 Developer Preview'")

    path = child_text(system, "path", errors)
    if path is not None and "%ROMPATH%/tendies64" not in path:
        errors.append("xml: <path> does not contain '%ROMPATH%/tendies64'")

    extension = child_text(system, "extension", errors)
    if extension is not None and ".z64" not in extension:
        errors.append("xml: <extension> does not contain '.z64'")

    command = child_text(system, "command", errors)
    if command is not None:
        if "%ROM%" not in command:
            errors.append("xml: <command> does not contain %ROM%")
        if "t64h_sdl" not in command:
            errors.append("xml: <command> does not contain 't64h_sdl'")

    platform = child_text(system, "platform", errors)
    if platform is not None and platform != "n64":
        errors.append("xml: <platform> is %r, expected 'n64'" % platform)
    return None


def check_text(text):
    """Return (errors, parse_error_line)."""
    errors = []
    for required in REQUIRED_STRINGS:
        if required not in text:
            errors.append("doc: required text is missing: %s" % required)

    for pattern in PRIVATE_PATTERNS:
        if pattern.search(text):
            errors.append("doc: contains a private home path")

    for match in EMAIL_RE.finditer(text):
        if not email_ok(match.group(0)):
            errors.append("doc: contains an email that is not on the allowlist")
            break

    block, block_errors = xml_block(text)
    if block_errors:
        errors.extend(block_errors)
        return errors, None
    parse_error = check_xml(block, errors)
    return errors, parse_error


def check_file(path):
    """Return (errors, parse_error_line); read failures raise OSError."""
    text = Path(path).read_text(encoding="utf-8")
    return check_text(text)


def report(errors, parse_error):
    for line in errors:
        print("FAIL " + line)
    if parse_error:
        print("FAIL " + parse_error)
    return 2 if parse_error else (1 if errors else 0)


def selftest():
    good = "\n".join(
        [
            "# Good document",
            "",
            "Panel 128x96 navy #203060, square 16x16 orange #f0c020 at (56,40).",
            "Run ./run-tendies64.sh and add it with Add a Non-Steam Game.",
            "The custom_systems file is documented at",
            SOURCE_URL,
            "",
            "```xml",
            '<?xml version="1.0"?>',
            "<systemList>",
            "  <system>",
            "    <name>tendies64</name>",
            "    <fullname>Tendies64 Developer Preview</fullname>",
            "    <path>%ROMPATH%/tendies64</path>",
            "    <extension>.z64 .Z64</extension>",
            "    <command>~/Applications/tendies64-preview/t64h_sdl --rom %ROM%</command>",
            "    <platform>n64</platform>",
            "    <theme>n64</theme>",
            "  </system>",
            "</systemList>",
            "```",
            "",
        ]
    )

    def replace(old, new):
        if old not in good:
            raise AssertionError("selftest seed target missing: %r" % old)
        return good.replace(old, new, 1)

    private_path = "/" + "home" + "/" + "jane" + "/roms"

    cases = (
        ("good document", good, 0),
        ("wrong root", replace("<systemList>", "<systems>").replace("</systemList>", "</systems>"), 1),
        (
            "two systems",
            replace(
                "</systemList>",
                "  <system><name>second</name><fullname>Second</fullname>"
                "<path>%ROMPATH%/second</path><extension>.z64</extension>"
                "<command>t64h_sdl --rom %ROM%</command><platform>n64</platform></system>\n"
                "</systemList>",
            ),
            1,
        ),
        ("wrong name", replace("<name>tendies64</name>", "<name>n64</name>"), 1),
        (
            "missing %ROMPATH%",
            replace("<path>%ROMPATH%/tendies64</path>", "<path>~/tendies64</path>"),
            1,
        ),
        (
            "missing .z64",
            replace("<extension>.z64 .Z64</extension>", "<extension>.n64 .N64</extension>"),
            1,
        ),
        (
            "missing %ROM%",
            replace("--rom %ROM%", "--rom demo.z64"),
            1,
        ),
        (
            "wrong platform",
            replace("<platform>n64</platform>", "<platform>snes</platform>"),
            1,
        ),
        ("missing color", replace("#203060", "navy"), 1),
        (
            "missing launch command",
            replace("./run-tendies64.sh", "the launcher"),
            1,
        ),
        ("missing source URL", replace(SOURCE_URL, "the ES-DE documentation"), 1),
        ("private home path", good + "See " + private_path + " for details.\n", 1),
        (
            "unparsable xml",
            replace("</systemList>", ""),
            2,
        ),
    )

    failures = 0
    with tempfile.TemporaryDirectory(prefix="check-release-docs.") as tmp:
        for name, text, expected in cases:
            path = Path(tmp) / "case.md"
            path.write_text(text, encoding="utf-8")
            try:
                errors, parse_error = check_file(path)
                code = report(errors, parse_error)
            except OSError as exc:
                print("FAIL %s: %s" % (name, exc))
                failures += 1
                continue
            if code == expected:
                print("ok %s (exit %d)" % (name, code))
            else:
                print("FAIL %s: exit %d, expected %d" % (name, code, expected))
                failures += 1

    print("check-release-docs selftest: cases=%d failures=%d" % (len(cases), failures))
    return 0 if failures == 0 else 1


def main(argv):
    args = argv[1:]
    if args == ["--selftest"]:
        return selftest()
    if args not in ([], ["--steam-deck"]):
        print("usage: check-release-docs.py [--steam-deck | --selftest]", file=sys.stderr)
        return 2
    try:
        errors, parse_error = check_file(DOC)
    except OSError as exc:
        print("FAIL doc: cannot read %s: %s" % (DOC, exc))
        return 2
    code = report(errors, parse_error)
    if code == 0:
        print("ok")
    return code


if __name__ == "__main__":
    sys.exit(main(sys.argv))
