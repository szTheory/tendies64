#!/usr/bin/env python3
"""Re-derive the lost Phase 16 audit artifacts from surviving pinned inputs.

Seven ignored Phase 16 audit logs were deleted with the build tree. The inputs
they audited survive and still match their committed/documented identities, so
this script re-derives the logs deterministically and writes them back under
build/phase16/guest/logs/. It also restores the byte-identical reproduction
copy of the font-free IPL3 header.

It refuses unless every surviving input matches its documented SHA-256, so a
drifted input cannot be silently re-baselined. Run with python3 -B.

The three binutils text logs are produced separately by rederive-toolchain.sh
(they need the pinned MIPS toolchain inside the pinned container).
"""

from __future__ import annotations

import hashlib
import json
import os
import pathlib
import sys

ROOT = pathlib.Path(__file__).resolve().parents[2]
GUEST = ROOT / "build/phase16/guest"
LOGS = GUEST / "logs"

# Documented identities of the surviving inputs (docs/evidence/phase16-guest-build.md).
BOOT_ELF_SHA = "80a94e273ea5561309cbee6c0554dd57fdb42517857cb32c8791f7259dc68f15"
GUEST_ELF_SHA = "5c5b73bda02f540d3c074f6d3352ea8d4bde327836ac24d7a16c432c4fcb9cc1"
GUEST_MAP_SHA = "1296a27ea6bec1c2f699ff7093e39136db7dbadc2f9b59282b34cf8df8cd5cb0"
HEADER_SHA = "227b557741d3c958ffb5918602d90490dc0b3dba990b3d9cc4bf48f9b0239ee9"
ROM_SHA = "bdc226f055984aa114868afef602196c946b10d66212796d67c8b13f8661c979"
STRIPPED_SHA = "2e3e989912ece003292b2829c2758a7fba6b253f6d7d65a6b17464d876e542c1"
DECODED_SHA = "786caf5e964232250c5da3351f5e49bed17fdcc85f9b33ca6d9db0f62544205f"

ROM_SIZE = 131072
PREFIX_BYTES = 5584
TOC_OFFSET, TOC_BYTES = 5584, 1024
ALIGN_FROM, ALIGN_TO = 6608, 6656
COMPRESSED_OFFSET, COMPRESSED_BYTES = 0x1A00, 79416
SYMBOLS_OFFSET, SYMBOLS_BYTES = 86072, 32014
TRAILING_FROM = 118086
LZ4_OFFSET, LZ4_BYTES = 0x270, 0x133C6
DECODED_BYTES = 119160
PT_LOAD_OFFSET, PT_LOAD_BYTES = 0x1400, 0x1D178


def sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def fail(message: str) -> None:
    print(f"rederive: REFUSED: {message}", file=sys.stderr)
    raise SystemExit(1)


def read(path: pathlib.Path) -> bytes:
    if not path.is_file():
        fail(f"missing surviving input: {path.relative_to(ROOT)}")
    return path.read_bytes()


def verify(name: str, data: bytes, expected: str) -> None:
    actual = sha(data)
    if actual != expected:
        fail(f"{name} identity drifted: {actual} != {expected}")


def lz4_block(src: bytes) -> bytes:
    """Decode one raw LZ4 block (no frame header), as n64elfcompress emits."""
    out = bytearray()
    index, length = 0, len(src)
    while index < length:
        token = src[index]
        index += 1
        literal = token >> 4
        if literal == 15:
            while True:
                extra = src[index]
                index += 1
                literal += extra
                if extra != 255:
                    break
        out += src[index:index + literal]
        index += literal
        if index >= length:
            break
        offset = src[index] | (src[index + 1] << 8)
        index += 2
        match = token & 0x0F
        if match == 15:
            while True:
                extra = src[index]
                index += 1
                match += extra
                if extra != 255:
                    break
        match += 4
        start = len(out) - offset
        if start < 0 or offset == 0:
            fail("malformed LZ4 back-reference")
        for step in range(match):
            out.append(out[start + step])
    return bytes(out)


def ar_members(path: pathlib.Path) -> dict[str, bytes]:
    """Return {member_name: bytes} for a GNU ar archive."""
    data = path.read_bytes()
    if data[:8] != b"!<arch>\n":
        fail(f"not an ar archive: {path.name}")
    members: dict[str, bytes] = {}
    long_names = b""
    index = 8
    while index + 60 <= len(data):
        header = data[index:index + 60]
        raw_name = header[:16].decode("ascii", "replace")
        size_field = header[48:58].decode("ascii").strip()
        index += 60
        if not size_field.isdigit():
            fail(f"bad ar header in {path.name}")
        size = int(size_field)
        body = data[index:index + size]
        index += size + (size & 1)
        name = raw_name.rstrip()
        if name == "//":
            long_names = body
            continue
        if name in {"/", "/SYM64/"}:
            continue
        if name.startswith("/") and name[1:].isdigit():
            start = int(name[1:])
            end = long_names.find(b"/\n", start)
            name = long_names[start:end].decode("ascii")
        members[name.rstrip("/")] = body
    return members


def restore_reproduction_header() -> None:
    source = GUEST / "fontfree-ipl3.z64"
    target = ROOT / "build/phase16/reproduction/fontfree-ipl3.z64"
    data = read(source)
    verify("fontfree-ipl3.z64", data, HEADER_SHA)
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(data)
    print(f"wrote {target.relative_to(ROOT)} ({len(data)} bytes)")


def composition_audit() -> None:
    rom = read(GUEST / "libdragon-guest.z64")
    verify("libdragon-guest.z64", rom, ROM_SHA)
    if len(rom) != ROM_SIZE:
        fail("ROM size differs")
    binding = json.loads(read(ROOT / "fixtures/phase16/run-binding.json"))
    toc = rom[TOC_OFFSET:TOC_OFFSET + TOC_BYTES]
    symbols = rom[SYMBOLS_OFFSET:SYMBOLS_OFFSET + SYMBOLS_BYTES]
    compressed = rom[COMPRESSED_OFFSET:COMPRESSED_OFFSET + COMPRESSED_BYTES]
    verify("ROM compressed ELF range", compressed, binding["elf"]["compressed"]["sha256"])
    if rom[ALIGN_FROM:ALIGN_TO] != bytes(ALIGN_TO - ALIGN_FROM):
        fail("alignment padding is not zero")
    if rom[TRAILING_FROM:ROM_SIZE] != bytes(ROM_SIZE - TRAILING_FROM):
        fail("trailing padding is not zero")
    record = {
        "rom": {"bytes": len(rom), "sha256": sha(rom), "magic": rom[:4].hex()},
        "header_input": binding["boot"]["header_input"],
        "packaged_header_prefix": binding["boot"]["packaged_header"],
        "ipl3_payload": binding["boot"]["ipl3_payload"],
        "rompack": {
            "toc": {
                "offset": TOC_OFFSET,
                "bytes": TOC_BYTES,
                "sha256": sha(toc),
                "entries": [
                    {"name": "libdragon-guest.elf.stripped", "offset": ALIGN_TO},
                    {"name": "libdragon-guest.elf.sym", "offset": SYMBOLS_OFFSET},
                ],
            },
            "symbols": {
                "offset": SYMBOLS_OFFSET,
                "bytes": SYMBOLS_BYTES,
                "sha256": sha(symbols),
            },
            "alignment_padding": {
                "from": ALIGN_FROM,
                "to": ALIGN_TO,
                "bytes": ALIGN_TO - ALIGN_FROM,
                "all_zero": True,
            },
            "trailing_padding": {
                "from": TRAILING_FROM,
                "to": ROM_SIZE,
                "bytes": ROM_SIZE - TRAILING_FROM,
                "all_zero": True,
            },
            "compressed_elf": {
                "offset": COMPRESSED_OFFSET,
                "bytes": COMPRESSED_BYTES,
                "sha256": sha(compressed),
            },
        },
    }
    write_json("rom-composition-audit.json", record)


def compressed_audit() -> None:
    stripped = read(GUEST / "libdragon-guest.elf.stripped")
    verify("libdragon-guest.elf.stripped", stripped, STRIPPED_SHA)
    original = read(GUEST / "libdragon-guest.elf")
    verify("libdragon-guest.elf", original, GUEST_ELF_SHA)
    decoded = lz4_block(stripped[LZ4_OFFSET:LZ4_OFFSET + LZ4_BYTES])
    verify("decoded compressed segment", decoded, DECODED_SHA)
    if len(decoded) != DECODED_BYTES:
        fail("decoded segment length differs")
    segment = original[PT_LOAD_OFFSET:PT_LOAD_OFFSET + PT_LOAD_BYTES]
    if decoded != segment:
        fail("decoded segment does not equal the original executable PT_LOAD")
    record = {
        "decoded_equals_original_segment": True,
        "decoded_segment_sha256": sha(decoded),
        "decoded_segment_bytes": len(decoded),
        "pc": "0x8000e9a8",
        "instruction_bytes": "000d000d",
        "break_code": 13,
    }
    write_json("compressed-completion-audit.json", record)


def member_ledger() -> None:
    mapping = read(GUEST / "libdragon-guest.map").decode("utf-8", "replace")
    verify("libdragon-guest.map", (GUEST / "libdragon-guest.map").read_bytes(), GUEST_MAP_SHA)
    references: set[tuple[str, str]] = set()
    for match in __import__("re").finditer(r"([^\s()]+\.a)\(([^)]+)\)", mapping):
        references.add((match.group(1), match.group(2)))
    archive_paths: dict[str, pathlib.Path] = {}
    for archive in sorted({path for path, _ in references}):
        if archive.startswith("/work/"):
            local = GUEST / "work" / archive[len("/work/"):]
        elif "/opt/libdragon/" in archive:
            tail = archive.split("/opt/libdragon/", 1)[1]
            local = GUEST / "intake/toolchain/opt/libdragon" / tail
        else:
            fail(f"unrecognized archive path in link map: {archive}")
        local = pathlib.Path(os.path.normpath(local))
        if not local.is_file():
            fail(f"referenced archive is missing: {local.relative_to(ROOT)}")
        archive_paths[archive] = local
    archives = []
    members = []
    for archive in sorted(archive_paths):
        path = archive_paths[archive]
        body = path.read_bytes()
        table = ar_members(path)
        archives.append({
            "path": str(path.relative_to(GUEST)),
            "bytes": len(body),
            "sha256": sha(body),
        })
        for _, name in sorted(reference for reference in references if reference[0] == archive):
            if name not in table:
                fail(f"member {name} not found in {path.name}")
            members.append({
                "archive": str(path.relative_to(GUEST)),
                "member": name,
                "bytes": len(table[name]),
                "sha256": sha(table[name]),
            })
    guest_object = GUEST / "work/guest.o"
    dependency = read(GUEST / "work/guest.d").decode("utf-8", "replace")
    sources = sorted({
        token for token in dependency.replace("\\", " ").split()
        if token.startswith("/work/") and token.endswith((".c", ".h", ".s"))
    })
    record = {
        "schema": "t64.phase16-linked-member-ledger",
        "schema_version": 1,
        "guest_object": {
            "path": "work/guest.o",
            "bytes": guest_object.stat().st_size,
            "sha256": sha(read(guest_object)),
        },
        "archives": archives,
        "members": members,
        "dependency_sources": sources,
        "counts": {"archives": len(archives), "members": len(members)},
    }
    write_json("linked-member-ledger.json", record)
    lines = [
        "# Phase 16 linked-member ledger",
        "",
        "Re-derived from the surviving pinned link map, archives and dependency",
        "file after the original ignored logs were lost with the build tree.",
        "",
        f"- archives: {len(archives)}",
        f"- selected members: {len(members)}",
        f"- guest object: `work/guest.o` {record['guest_object']['bytes']} bytes",
        "",
        "| archive | member | bytes | sha256 |",
        "| --- | --- | ---: | --- |",
    ]
    for item in members:
        lines.append(
            f"| `{item['archive']}` | `{item['member']}` | {item['bytes']} | `{item['sha256']}` |"
        )
    LOGS.mkdir(parents=True, exist_ok=True)
    (LOGS / "linked-members.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    print(f"wrote logs/linked-member-ledger.json ({len(members)} members)")


def write_json(name: str, record: dict) -> None:
    LOGS.mkdir(parents=True, exist_ok=True)
    text = json.dumps(record, indent=2, sort_keys=True) + "\n"
    (LOGS / name).write_text(text, encoding="utf-8")
    print(f"wrote logs/{name} ({len(text.encode())} bytes, sha256 {sha(text.encode())})")


def main() -> int:
    restore_reproduction_header()
    composition_audit()
    compressed_audit()
    member_ledger()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
