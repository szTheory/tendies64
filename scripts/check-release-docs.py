#!/usr/bin/env python3
"""Check the release documents: the Steam Deck install page, the v1.5 claim,
and the v1.5 release notes, against the Phase 19 artifact receipt.

    python3 -I -B scripts/check-release-docs.py --steam-deck
    python3 -I -B scripts/check-release-docs.py --claim
    python3 -I -B scripts/check-release-docs.py --notes
    python3 -I -B scripts/check-release-docs.py --notes-v16
    python3 -I -B scripts/check-release-docs.py --all
    python3 -I -B scripts/check-release-docs.py --selftest

--steam-deck (the default) reads docs/install/steam-deck.md from the repository
root derived from this script's path. It finds exactly one fenced xml block,
parses it with xml.etree.ElementTree, and asserts the documented ES-DE system
shape and the required Steam Deck facts.

--claim reads docs/claims/v15.md, requires exactly one fenced t64-claim block
and the smoke tier, and requires the surrounding prose to bind a 40-hex source
revision, a t64-build-v1-<64 hex> core identity, SDL3 3.4.10 with the digest
from scripts/release/sdl3.lock, a host binary digest and an artifact digest.
Every 64-hex digest in the prose must appear in docs/evidence/phase19-artifact.md
or equal the sha256 of fixtures/manifest.json. The file must not be listed in
the RECORDS tuple of scripts/check-claim-wording.py.

--notes reads docs/release/v1.5.0-preview.1.md and requires the artifact digest
to appear in docs/evidence/phase19-artifact.md, the documented launch, ES-DE,
visual and limit facts, and no private home path or non-allowlisted email.

--notes-v16 reads docs/release/v1.6.0-preview.1.md and requires the
demo-advertised wording, the generic `--rom PATH` interface statement, the
launch, ES-DE, visual and limit facts, no retail-capability claim, and no
private home path or non-allowlisted email.

--all runs the four document checks and exits 1 if any fails. Every failed
check prints one line with the repository-relative file and the reason; exit 0
is clean, 1 is a failed check, and 2 is a read or parse error. No absolute path
is printed.

--selftest writes temporary good and seeded bad documents and asserts that the
good ones pass and each bad one fails.
"""

import hashlib
import re
import sys
import tempfile
import xml.etree.ElementTree as ET
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DOC = ROOT / "docs" / "install" / "steam-deck.md"
CLAIM = ROOT / "docs" / "claims" / "v15.md"
NOTES = ROOT / "docs" / "release" / "v1.5.0-preview.1.md"
NOTES_V16 = ROOT / "docs" / "release" / "v1.6.0-preview.1.md"
RECEIPT = ROOT / "docs" / "evidence" / "phase19-artifact.md"
SDL3_LOCK = ROOT / "scripts" / "release" / "sdl3.lock"
WORDING = ROOT / "scripts" / "check-claim-wording.py"
MANIFEST = ROOT / "fixtures" / "manifest.json"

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
    "authored demo",
    "--rom PATH",
    "passes admission",
    "No compatibility list, support statement, guarantee or claim is made",
)

NOTES_STRINGS = (
    "./run-tendies64.sh",
    "t64h_sdl --rom %ROM%",
    "%ROMPATH%/tendies64",
    "128x96",
    "#203060",
    "16x16",
    "#f0c020",
    "(56,40)",
    "developer preview",
    "commercial games",
    "general ROM",
)

# The v1.6 notes describe the authored demo and the generic interface only.
# They must not repeat the absolute "does not run commercial games" limits of
# the earlier preview, and they must not make a retail-capability claim.
V16_STRINGS = (
    "./run-tendies64.sh",
    "t64h_sdl --rom %ROM%",
    "%ROMPATH%/tendies64",
    "128x96",
    "#203060",
    "16x16",
    "#f0c020",
    "(56,40)",
    "developer preview",
    "authored demo",
    "--rom PATH",
    "passes admission",
    "No compatibility list, support statement, guarantee or claim is made",
)

# Unambiguous positive claims the v1.6 notes must not carry. A negative
# statement such as "does not run commercial games" does not match these.
FORBIDDEN_CLAIM_PHRASES = (
    "runs commercial games",
    "plays commercial games",
    "commercial games are supported",
    "runs retail",
    "retail games are supported",
    "playable retail",
)

# Private paths are assembled at run time so this source file carries no
# literal private path for the repository PII scan.
PRIVATE_PATTERNS = (
    re.compile("/" + "home" + r"/[A-Za-z0-9._-]+"),
    re.compile("/" + "Users" + r"/[A-Za-z0-9._-]+"),
)

EMAIL_RE = re.compile(r"[A-Za-z0-9._%+-]+@[A-Za-z0-9.-]+\.[A-Za-z][A-Za-z]+")
HEX40_RE = re.compile(r"\b[0-9a-f]{40}\b")
HEX64_RE = re.compile(r"\b[0-9a-f]{64}\b")
CORE_RE = re.compile(r"t64-build-v1-([0-9a-f]{64})")
SDL3_SHA_RE = re.compile(r"^SDL3_SHA256=([0-9a-f]{64})$", re.MULTILINE)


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


def collapse(text):
    """Collapse whitespace runs so required phrases match across line wraps."""
    return re.sub(r"\s+", " ", text)


def private_and_email_errors(text, prefix):
    errors = []
    for pattern in PRIVATE_PATTERNS:
        if pattern.search(text):
            errors.append("%s: contains a private home path" % prefix)
            break
    for match in EMAIL_RE.finditer(text):
        if not email_ok(match.group(0)):
            errors.append("%s: contains an email that is not on the allowlist" % prefix)
            break
    return errors


# --------------------------------------------------------------- steam deck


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
    if name is not None and name != "n64":
        errors.append("xml: <name> is %r, expected 'n64'" % name)

    fullname = child_text(system, "fullname", errors)
    if fullname is not None and "Nintendo 64" not in fullname:
        errors.append("xml: <fullname> does not contain 'Nintendo 64'")

    path = child_text(system, "path", errors)
    if path is not None and "%ROMPATH%/n64" not in path:
        errors.append("xml: <path> does not contain '%ROMPATH%/n64'")

    extension = child_text(system, "extension", errors)
    if extension is not None and ".z64" not in extension:
        errors.append("xml: <extension> does not contain '.z64'")

    # The documented block overrides ES-DE's bundled n64 system: every bundled
    # command is re-listed with its label, and exactly one Tendies64 command is
    # appended last. ES-DE's system tags are name, fullname, path, extension and
    # command; there is no platform tag.
    commands = system.findall("command")
    if len(commands) < 2:
        errors.append("xml: the n64 block must keep the bundled commands and append Tendies64")
    tendies = [c for c in commands if c.get("label") == "Tendies64"]
    if len(tendies) != 1:
        errors.append("xml: expected exactly one command labelled 'Tendies64', found %d" % len(tendies))
    elif commands and commands[-1] is not tendies[0]:
        errors.append("xml: the Tendies64 command must be appended last")
    for command in commands:
        text = (command.text or "").strip()
        if "%ROM%" not in text:
            errors.append("xml: every <command> must contain %ROM%")
        if tendies and command is tendies[0] and "tendies64_libretro.so" not in text:
            errors.append("xml: the Tendies64 command must reference tendies64_libretro.so")
    return None


def check_steam_deck_text(text):
    """Return (errors, parse_error_line)."""
    errors = []
    flat = collapse(text)
    for required in REQUIRED_STRINGS:
        if required not in flat:
            errors.append("doc: required text is missing: %s" % required)

    errors.extend(private_and_email_errors(text, "doc"))

    block, block_errors = xml_block(text)
    if block_errors:
        errors.extend(block_errors)
        return errors, None
    parse_error = check_xml(block, errors)
    return errors, parse_error


def check_steam_deck_file(path):
    """Return (errors, parse_error_line); read failures raise OSError."""
    text = Path(path).read_text(encoding="utf-8")
    return check_steam_deck_text(text)


# -------------------------------------------------------------------- claim


def claim_block(text):
    """Return (block_text, errors) for exactly one fenced t64-claim block."""
    lines = text.splitlines()
    blocks = []
    i = 0
    while i < len(lines):
        if lines[i].strip() == "```t64-claim":
            body = []
            i += 1
            while i < len(lines) and lines[i].strip() != "```":
                body.append(lines[i])
                i += 1
            if i >= len(lines):
                return None, ["claim: unterminated fenced t64-claim block"]
            blocks.append("\n".join(body))
        i += 1
    if not blocks:
        return None, ["claim: no fenced t64-claim block"]
    if len(blocks) > 1:
        return None, ["claim: expected exactly one fenced t64-claim block, found %d" % len(blocks)]
    return blocks[0], []


def claim_prose(text):
    """The claim text with the fenced block blanked, so digests in the block do
    not count as prose."""
    lines = text.splitlines()
    prose, inside = [], False
    for line in lines:
        if not inside and line.strip() == "```t64-claim":
            inside = True
            prose.append("")
        elif inside and line.strip() == "```":
            inside = False
            prose.append("")
        elif inside:
            prose.append("")
        else:
            prose.append(line)
    return "\n".join(prose)


def block_value(block, key):
    pattern = re.compile(r"^%s: (.*)$" % re.escape(key), re.MULTILINE)
    match = pattern.search(block)
    return match.group(1).strip() if match else None


def receipt_host_digest(receipt_text):
    match = re.search(r"`t64h_sdl`.*?SHA-256 `([0-9a-f]{64})`", receipt_text, re.S)
    return match.group(1) if match else None


def receipt_artifact_digest(receipt_text):
    match = re.search(r"## Release identity.*?SHA-256: `([0-9a-f]{64})`", receipt_text, re.S)
    return match.group(1) if match else None


def records_slice(wording_text):
    start = wording_text.find("RECORDS = (")
    if start < 0:
        return None
    end = wording_text.find(")", start)
    if end < 0:
        return None
    return wording_text[start:end + 1]


def check_claim_text(text, receipt_text, sdl3_text, wording_text, manifest_sha):
    errors = []
    block, block_errors = claim_block(text)
    errors.extend(block_errors)
    if block is not None:
        tier = block_value(block, "tier")
        if tier != "smoke":
            errors.append("claim: tier is %r, expected 'smoke'" % tier)

    prose = claim_prose(text)
    if not HEX40_RE.search(prose):
        errors.append("claim: prose carries no 40-hex source revision")

    cores = CORE_RE.findall(prose)
    if not cores:
        errors.append("claim: prose carries no t64-build-v1-<64 hex> core identity")

    if "SDL3 3.4.10" not in prose:
        errors.append("claim: prose does not state SDL3 3.4.10")

    sdl3_match = SDL3_SHA_RE.search(sdl3_text)
    sdl3_sha = sdl3_match.group(1) if sdl3_match else None
    if sdl3_sha is None:
        errors.append("claim: scripts/release/sdl3.lock has no SDL3_SHA256")
    elif sdl3_sha not in prose:
        errors.append("claim: prose does not carry the SDL3 digest from sdl3.lock")

    coreless = CORE_RE.sub("", prose)
    digests = set(HEX64_RE.findall(coreless))

    host = receipt_host_digest(receipt_text)
    if host is not None and host not in digests:
        errors.append("claim: prose does not carry the host binary digest from the receipt")
    artifact = receipt_artifact_digest(receipt_text)
    if artifact is not None and artifact not in digests:
        errors.append("claim: prose does not carry the artifact digest from the receipt")
    if len(digests) < 2:
        errors.append("claim: prose carries fewer than two 64-hex digests")

    for digest in sorted(digests):
        if digest not in receipt_text and digest != manifest_sha:
            errors.append(
                "claim: digest %s does not appear in docs/evidence/phase19-artifact.md "
                "and is not the manifest digest" % digest
            )

    receipt_cores = CORE_RE.findall(receipt_text)
    if receipt_cores:
        for core in cores:
            if core not in receipt_cores:
                errors.append("claim: core identity %s disagrees with the receipt" % core)

    records = records_slice(wording_text)
    if records is None:
        errors.append("claim: cannot locate the RECORDS tuple in scripts/check-claim-wording.py")
    elif "docs/claims/v15.md" in records:
        errors.append("claim: docs/claims/v15.md is listed in check-claim-wording.py RECORDS")

    return errors


# -------------------------------------------------------------------- notes


def check_notes_text(text, receipt_text, manifest_sha):
    errors = []
    flat = collapse(text)
    for required in NOTES_STRINGS:
        if required not in flat:
            errors.append("notes: required text is missing: %s" % required)

    digests = set(HEX64_RE.findall(text))
    if not any(digest in receipt_text or digest == manifest_sha for digest in digests):
        errors.append("notes: carries no 64-hex artifact digest from the receipt")

    errors.extend(private_and_email_errors(text, "notes"))
    return errors


def check_notes_v16_text(text):
    errors = []
    flat = collapse(text)
    for required in V16_STRINGS:
        if required not in flat:
            errors.append("notes-v16: required text is missing: %s" % required)

    lowered = flat.lower()
    for phrase in FORBIDDEN_CLAIM_PHRASES:
        if phrase in lowered:
            errors.append("notes-v16: contains a retail-capability claim: %s" % phrase)

    errors.extend(private_and_email_errors(text, "notes-v16"))
    return errors


# ---------------------------------------------------------------- reporting


def report(errors, parse_error, relative):
    for line in errors:
        print("FAIL %s: %s" % (relative, line))
    if parse_error:
        print("FAIL %s: %s" % (relative, parse_error))
    return 2 if parse_error else (1 if errors else 0)


def relative(path):
    try:
        return str(Path(path).relative_to(ROOT))
    except ValueError:
        return Path(path).name


def run_steam_deck():
    try:
        errors, parse_error = check_steam_deck_file(DOC)
    except OSError as exc:
        print("FAIL %s: cannot read: %s" % (relative(DOC), exc))
        return 2
    return report(errors, parse_error, relative(DOC))


def read_shared():
    receipt_text = RECEIPT.read_text(encoding="utf-8")
    manifest_sha = hashlib.sha256(MANIFEST.read_bytes()).hexdigest()
    return receipt_text, manifest_sha


def run_claim():
    try:
        text = CLAIM.read_text(encoding="utf-8")
        sdl3_text = SDL3_LOCK.read_text(encoding="utf-8")
        wording_text = WORDING.read_text(encoding="utf-8")
        receipt_text, manifest_sha = read_shared()
    except OSError as exc:
        print("FAIL %s: cannot read: %s" % (relative(CLAIM), exc))
        return 2
    errors = check_claim_text(text, receipt_text, sdl3_text, wording_text, manifest_sha)
    return report(errors, None, relative(CLAIM))


def run_notes():
    try:
        text = NOTES.read_text(encoding="utf-8")
        receipt_text, manifest_sha = read_shared()
    except OSError as exc:
        print("FAIL %s: cannot read: %s" % (relative(NOTES), exc))
        return 2
    errors = check_notes_text(text, receipt_text, manifest_sha)
    return report(errors, None, relative(NOTES))


def run_notes_v16():
    try:
        text = NOTES_V16.read_text(encoding="utf-8")
    except OSError as exc:
        print("FAIL %s: cannot read: %s" % (relative(NOTES_V16), exc))
        return 2
    errors = check_notes_v16_text(text)
    return report(errors, None, relative(NOTES_V16))


def run_all():
    codes = (run_steam_deck(), run_claim(), run_notes(), run_notes_v16())
    if 2 in codes:
        return 2
    return 0 if all(code == 0 for code in codes) else 1


# ---------------------------------------------------------------- selftest


def selftest():
    good = "\n".join(
        [
            "# Good document",
            "",
            "Panel 128x96 navy #203060, square 16x16 orange #f0c020 at (56,40).",
            "Run ./run-tendies64.sh and add it with Add a Non-Steam Game.",
            "Advertised content is the authored demo; the host also accepts --rom PATH",
            "for any image that passes admission.",
            "No compatibility list, support statement, guarantee or claim is made.",
            "The custom_systems file is documented at",
            SOURCE_URL,
            "",
            "```xml",
            '<?xml version="1.0"?>',
            "<systemList>",
            "  <system>",
            "    <name>n64</name>",
            "    <fullname>Nintendo 64</fullname>",
            "    <path>%ROMPATH%/n64</path>",
            "    <extension>.z64 .Z64 .n64 .N64</extension>",
            '    <command label="Mupen64Plus-Next">%EMULATOR_RETROARCH% -L %CORE_RETROARCH%/mupen64plus_next_libretro.so %ROM%</command>',
            '    <command label="Tendies64">%EMULATOR_RETROARCH% -L %CORE_RETROARCH%/tendies64_libretro.so %ROM%</command>',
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
                '<command label="Tendies64">tendies64_libretro.so %ROM%</command></system>\n'
                "</systemList>",
            ),
            1,
        ),
        ("wrong name", replace("<name>n64</name>", "<name>tendies64</name>"), 1),
        (
            "missing %ROMPATH%",
            replace("<path>%ROMPATH%/n64</path>", "<path>~/n64</path>"),
            1,
        ),
        (
            "missing .z64",
            replace("<extension>.z64 .Z64 .n64 .N64</extension>", "<extension>.n64 .N64</extension>"),
            1,
        ),
        (
            "missing %ROM%",
            replace("tendies64_libretro.so %ROM%", "tendies64_libretro.so demo.z64"),
            1,
        ),
        (
            "missing bundled command",
            replace('    <command label="Mupen64Plus-Next">%EMULATOR_RETROARCH% -L %CORE_RETROARCH%/mupen64plus_next_libretro.so %ROM%</command>\n', ""),
            1,
        ),
        (
            "missing Tendies64 command",
            replace('    <command label="Tendies64">%EMULATOR_RETROARCH% -L %CORE_RETROARCH%/tendies64_libretro.so %ROM%</command>\n', ""),
            1,
        ),
        (
            "Tendies64 command not last",
            replace(
                '    <command label="Mupen64Plus-Next">%EMULATOR_RETROARCH% -L %CORE_RETROARCH%/mupen64plus_next_libretro.so %ROM%</command>\n'
                '    <command label="Tendies64">%EMULATOR_RETROARCH% -L %CORE_RETROARCH%/tendies64_libretro.so %ROM%</command>',
                '    <command label="Tendies64">%EMULATOR_RETROARCH% -L %CORE_RETROARCH%/tendies64_libretro.so %ROM%</command>\n'
                '    <command label="Mupen64Plus-Next">%EMULATOR_RETROARCH% -L %CORE_RETROARCH%/mupen64plus_next_libretro.so %ROM%</command>',
            ),
            1,
        ),
        (
            "wrong core in the Tendies64 command",
            replace("tendies64_libretro.so %ROM%", "other_libretro.so %ROM%"),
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
                errors, parse_error = check_steam_deck_file(path)
                code = report(errors, parse_error, "case.md")
            except OSError as exc:
                print("FAIL %s: %s" % (name, exc))
                failures += 1
                continue
            if code == expected:
                print("ok %s (exit %d)" % (name, code))
            else:
                print("FAIL %s: exit %d, expected %d" % (name, code))
                failures += 1

        failures += claim_selftest(tmp)
        failures += notes_selftest(tmp)
        failures += notes_v16_selftest(tmp)

    print("check-release-docs selftest: failures=%d" % failures)
    return 0 if failures == 0 else 1


def seed_claim(receipt_text):
    """A good claim document assembled from the real receipt values."""
    sdl3_text = SDL3_LOCK.read_text(encoding="utf-8")
    sdl3_sha = SDL3_SHA_RE.search(sdl3_text).group(1)
    host = receipt_host_digest(receipt_text)
    artifact = receipt_artifact_digest(receipt_text)
    demo = "dfe77f5856aa2069d7f44671770c336e0958d03e7ec2bca31b0ad89383a7d684"
    source = "a605afd9bf8c9aa5ef30d645ff9677e8ee0d8c35"
    core = "t64-build-v1-1e50dcc9d6e7120af96f2febbb5fac962df4fbf3920e458fd50545662fc11562"
    prose = "\n".join(
        [
            "# v1.5 claims",
            "",
            "Source revision: %s." % source,
            "Core build identity: %s." % core,
            "SDL3 3.4.10 with SHA-256 %s." % sdl3_sha,
            "Host binary SHA-256 %s." % host,
            "Demo ROM SHA-256 %s." % demo,
            "Artifact SHA-256 %s." % artifact,
            "",
            "```t64-claim",
            "tier: smoke",
            "manifest_digest: sha256:6a911bc9db11d355d635ab59ae00b4890d94a6c853c42505fa43aa726af91e91",
            "```",
            "",
        ]
    )
    return prose


def claim_selftest(tmp):
    failures = 0
    receipt_text, manifest_sha = read_shared()
    wording_text = WORDING.read_text(encoding="utf-8")
    sdl3_text = SDL3_LOCK.read_text(encoding="utf-8")
    good = seed_claim(receipt_text)
    bad_wording = wording_text.replace(
        "RECORDS = (",
        'RECORDS = (\n    "docs/claims/v15.md",',
        1,
    )
    absent = "0" * 64

    def run(name, text, wording=wording_text, expected=1):
        errors = check_claim_text(text, receipt_text, sdl3_text, wording, manifest_sha)
        code = 1 if errors else 0
        if code == expected:
            print("ok claim %s (exit %d)" % (name, code))
        else:
            print("FAIL claim %s: exit %d, expected %d" % (name, code, expected))
            return 1
        return 0

    if not check_claim_text(good, receipt_text, sdl3_text, wording_text, manifest_sha):
        print("ok claim good document (exit 0)")
    else:
        print("FAIL claim good document was rejected")
        failures += 1

    failures += run("missing block", good.replace("```t64-claim", "```text"))
    failures += run("wrong tier", good.replace("tier: smoke", "tier: regression-pinned"))
    failures += run(
        "missing core identity",
        good.replace(
            "t64-build-v1-1e50dcc9d6e7120af96f2febbb5fac962df4fbf3920e458fd50545662fc11562",
            "core identity",
        ),
    )
    failures += run("digest absent from receipt", good.replace(artifact_digest_for_seed(receipt_text), absent))
    failures += run("RECORDS entry", good, wording=bad_wording)
    return failures


def artifact_digest_for_seed(receipt_text):
    return receipt_artifact_digest(receipt_text)


def seed_notes(receipt_text):
    artifact = receipt_artifact_digest(receipt_text)
    return "\n".join(
        [
            "# Tendies64 v1.5.0-preview.1",
            "",
            "This is a developer preview. It does not run commercial games and does",
            "not admit general ROMs.",
            "",
            "Run `./run-tendies64.sh`, or `./t64h_sdl --rom demo.z64 --scale 4`.",
            "ES-DE uses `~/Applications/tendies64-preview/t64h_sdl --rom %ROM%` under",
            "`%ROMPATH%/tendies64`.",
            "",
            "Expected result: a 128x96 navy `#203060` panel with a 16x16 orange",
            "`#f0c020` square starting at (56,40).",
            "",
            "Artifact SHA-256 `%s`." % artifact,
            "",
        ]
    )


def notes_selftest(tmp):
    failures = 0
    receipt_text, manifest_sha = read_shared()
    good = seed_notes(receipt_text)
    private_path = "/" + "home" + "/" + "jane" + "/roms"
    absent = "0" * 64

    def run(name, text, expected=1):
        errors = check_notes_text(text, receipt_text, manifest_sha)
        code = 1 if errors else 0
        if code == expected:
            print("ok notes %s (exit %d)" % (name, code))
            return 0
        print("FAIL notes %s: exit %d, expected %d" % (name, code, expected))
        return 1

    if not check_notes_text(good, receipt_text, manifest_sha):
        print("ok notes good document (exit 0)")
    else:
        print("FAIL notes good document was rejected")
        failures += 1

    failures += run("missing launch command", good.replace("./run-tendies64.sh", "the launcher"))
    failures += run("missing ES-DE command", good.replace("t64h_sdl --rom %ROM%", "the host"))
    failures += run(
        "missing limits",
        good.replace("does not run commercial games and does", "is available and does"),
    )
    failures += run("digest absent from receipt", good.replace(receipt_artifact_digest(receipt_text), absent))
    failures += run("private path", good + "See " + private_path + ".\n")
    return failures


def seed_notes_v16():
    return "\n".join(
        [
            "# Tendies64 v1.6.0-preview.1",
            "",
            "This is a developer preview. The advertised content is the authored demo",
            "ROM. The host also accepts --rom PATH for any image that passes admission.",
            "No compatibility list, support statement, guarantee or claim is made, and",
            "no claim covers commercial games or general ROM compatibility.",
            "",
            "Run `./run-tendies64.sh`, or `./t64h_sdl --rom demo.z64 --scale 4`.",
            "ES-DE uses `~/Applications/tendies64-preview/t64h_sdl --rom %ROM%` under",
            "`%ROMPATH%/tendies64`.",
            "",
            "Expected result: a 128x96 navy `#203060` panel with a 16x16 orange",
            "`#f0c020` square starting at (56,40).",
            "",
        ]
    )


def notes_v16_selftest(tmp):
    failures = 0
    good = seed_notes_v16()
    private_path = "/" + "home" + "/" + "jane" + "/roms"

    def run(name, text, expected=1):
        errors = check_notes_v16_text(text)
        code = 1 if errors else 0
        if code == expected:
            print("ok notes-v16 %s (exit %d)" % (name, code))
            return 0
        print("FAIL notes-v16 %s: exit %d, expected %d" % (name, code, expected))
        return 1

    if not check_notes_v16_text(good):
        print("ok notes-v16 good document (exit 0)")
    else:
        print("FAIL notes-v16 good document was rejected")
        failures += 1

    failures += run(
        "missing generic interface",
        good.replace(
            "The host also accepts --rom PATH for any image that passes admission",
            "The host also accepts an image",
        ),
    )
    failures += run(
        "retail-capability claim",
        good + "It runs commercial games.\n",
    )
    failures += run(
        "missing no-claim statement",
        good.replace(
            "No compatibility list, support statement, guarantee or claim is made, and\n"
            "no claim covers commercial games or general ROM compatibility.",
            "Compatibility is not discussed.",
        ),
    )
    failures += run("missing ES-DE command", good.replace("t64h_sdl --rom %ROM%", "the host"))
    failures += run("missing demo fact", good.replace("#203060", "navy"))
    failures += run("private path", good + "See " + private_path + ".\n")
    return failures


# -------------------------------------------------------------------- main


def main(argv):
    args = argv[1:]
    if args == ["--selftest"]:
        return selftest()
    if args in ([], ["--steam-deck"]):
        code = run_steam_deck()
        if code == 0:
            print("ok")
        return code
    if args == ["--claim"]:
        code = run_claim()
        if code == 0:
            print("ok")
        return code
    if args == ["--notes"]:
        code = run_notes()
        if code == 0:
            print("ok")
        return code
    if args == ["--notes-v16"]:
        code = run_notes_v16()
        if code == 0:
            print("ok")
        return code
    if args == ["--all"]:
        code = run_all()
        if code == 0:
            print("ok")
        return code
    print(
        "usage: check-release-docs.py "
        "[--steam-deck | --claim | --notes | --notes-v16 | --all | --selftest]",
        file=sys.stderr,
    )
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
