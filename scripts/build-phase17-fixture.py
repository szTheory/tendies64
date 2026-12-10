#!/usr/bin/env python3
"""Validate the fixed Phase 17 local fixture inputs and emit one metadata row.

The command accepts no input paths.  Its only generated output is a C
initializer under ignored build/phase17 storage; the ROM itself is never
copied or serialized by this program.
"""

from __future__ import annotations

import argparse
import hashlib
import json
import os
import re
import stat
import subprocess
import sys
import tempfile
from pathlib import Path, PurePosixPath
from typing import Any


ROOT = Path(__file__).resolve().parents[1]
OUTPUT_REL = "build/phase17/t64_phase17_fixture.inc"
PINS_OUTPUT_REL = "build/phase17/t64_phase17_run_v1_pins.h"
PHASE16_MANIFEST_SHA256 = "7163ac97f7972fc270d960d9b2d76bd3a99f86ee9e2c409e11c9b51747b5ace8"
PHASE16_BINDING_SHA256 = "c855ddb236b3a3fefb890fa5bfc3c0934c62cc76dd43f5b8d9e6205f07c70b96"
PHASE16_CONTRACT_SHA256 = "ac00a0de09ffe5cde68b741a6060b956d346f77a1efb0c2f5bdb59852768940a"
PHASE16_ROM_SHA256 = "bdc226f055984aa114868afef602196c946b10d66212796d67c8b13f8661c979"
PHASE16_RIGHTS_LEDGER_SHA256 = "fe71949f6409dafe2cb252fff7bad58a40914785f286620d2b34400cd02dd4e9"
PHASE16_MEMBER_LEDGER_SHA256 = "474ea31377c701ca988f44275ebff0fe328c25829ecceab98d8c61e41e5d2e36"
PHASE16_MEMBER_LEDGER_MD_SHA256 = "02634b8f9b9d35702d3e77faa3636373e27b45ef5994080adb8688ee5d4b4969"
PHASE16_COMPOSITION_SHA256 = "a0c9002733fc9d990a95c6f61598248a988a7de162c4f367279de0206c54c245"
PHASE16_COMPRESSED_AUDIT_SHA256 = "e38f69fb696662724e7c960f8ce75ce0d718a2a15fa8eed303704fcc1074056b"
PHASE16_BOOT_NM_SHA256 = "11943e7192831def9fb6f74a863a1376c5ef8c5e82f96c63cedd8f0b6a45b9a7"
PHASE16_BOOT_DISASSEMBLY_SHA256 = "206da35d2628a096880d87be7ddd4515d2b37e620a846e2d6cde3f779b598298"
PHASE16_GUEST_READELF_SHA256 = "5abbe8c8798e5b148eda00e1a873dc7c6a4f5bf2ad6c4d0bcecdfbc3e22f459f"
PHASE17_BOOT_POLICY_SHA256 = "ce07ed0756f4ef8799a963941f136c1e8664acb11ff5c16bc5f13efc521e364b"
PHASE17_WAVE1_PROFILE_SHA256 = "b5156d83b3132bc1e836ec0b15458b032e3ce22e4c062fa206e1337bf5143b86"
PHASE17_WAVE1_REVIEW_SHA256 = "f9afd7f19e1c1ffb16edc03837e65d42c1bbb559132e8691149516c4e71e321b"
PHASE17_PROFILE_SHA256 = "ee17212605ba22f9237c6499d2a13cbbc701f272ffd4b55ca5bf632fa5d943e1"
PHASE17_OLD_CORE_PAYLOAD_SHA256 = "9d1321cfa543df2b4979f7129340dd45ae28a836b8ea3b934c1f59900a173631"
PHASE17_EXPECTED_CORE_PAYLOAD_SHA256 = "9d1321cfa543df2b4979f7129340dd45ae28a836b8ea3b934c41f5990a173631"
PHASE17_OLD_CORE_ROM_SHA256 = "bdc26cf055984aa114868afef602196c946b10d66212796d67c8b13f8661c979"
PHASE17_EXPECTED_CORE_ROM_SHA256 = "bdc226f055984aa114868afef602196c946b10d66212796d67c8b13f8661c979"
PHASE17_WAVE1_HEADER_SHA256 = "8fe8d6c253b4f837a328347fb3329cf521c743ea0d5b806bc79abad721b71816"
ROOT_MANIFEST_SHA256 = "7dbe981010ece3cad7afe6191129f9a9499d4be8f8f20c4ba253b6ca654c67fc"
ROM_SIZE = 131072
ROM_MAGIC = bytes.fromhex("80371240")


FIXED_LIMITS = {
    "fixtures/phase16/manifest.json": 16_384,
    "fixtures/phase16/run-binding.json": 32_768,
    "fixtures/phase16/contract.json": 32_768,
    "fixtures/phase16/guest.c": 16_384,
    "fixtures/phase17/boot-policy.json": 16_384,
    "fixtures/phase17/run-binding.json": 16_384,
    "fixtures/phase17/run-binding.sha256": 65,
    "docs/evidence/phase17-review-wave-1.json": 32_768,
    "docs/evidence/phase17-review-pin-correction.json": 16_384,
    "docs/evidence/phase17-review-wave-3.json": 32_768,
    "core/t64_phase17_boot_pins.h": 16_384,
    "core/tests/test_phase17_admission.c": 65_536,
    "fixtures/manifest.json": 256_000,
    "build/phase16/guest/libdragon-guest.z64": ROM_SIZE,
    "build/phase16/guest/fontfree-ipl3.z64": 5_584,
    "build/phase16/reproduction/fontfree-ipl3.z64": 5_584,
    "build/phase16/guest/logs/rom-composition-audit.json": 32_768,
    "build/phase16/guest/logs/boot-elf-nm.txt": 32_768,
    "build/phase16/guest/logs/boot-elf-disassembly.txt": 128_000,
    "build/phase16/guest/logs/guest-elf-readelf.txt": 65_536,
    "build/phase16/guest/logs/compressed-completion-audit.json": 16_384,
    "build/phase16/guest/logs/linked-member-ledger.json": 256_000,
    "build/phase16/guest/logs/linked-members.md": 100_000,
}


class Refusal(Exception):
    """An input, identity, rights, or output precondition failed."""


def _fail(message: str) -> None:
    raise Refusal(message)


def _read_fixed(root: Path, relative: str) -> bytes:
    """Read one fixed relative regular file without following symlinks."""
    limit = FIXED_LIMITS.get(relative)
    if limit is None:
        _fail("internal fixed-path table is incomplete")
    pure = PurePosixPath(relative)
    if pure.is_absolute() or any(part in ("", ".", "..") for part in pure.parts):
        _fail("internal fixed path is unsafe")

    flags = os.O_RDONLY | getattr(os, "O_CLOEXEC", 0)
    directory_flags = flags | getattr(os, "O_DIRECTORY", 0) | getattr(os, "O_NOFOLLOW", 0)
    nofollow = getattr(os, "O_NOFOLLOW", 0)
    root_path = Path(root).resolve(strict=True)
    fd = os.open(root_path, directory_flags)
    try:
        for part in pure.parts[:-1]:
            next_fd = os.open(part, directory_flags, dir_fd=fd)
            os.close(fd)
            fd = next_fd
        file_fd = os.open(pure.parts[-1], flags | nofollow, dir_fd=fd)
    except OSError as error:
        _fail(f"required fixed file is missing or unsafe: {relative} ({error.strerror})")
    finally:
        os.close(fd)

    try:
        info = os.fstat(file_fd)
        if not stat.S_ISREG(info.st_mode) or info.st_size > limit:
            _fail(f"fixed file is not regular or exceeds its bound: {relative}")
        chunks: list[bytes] = []
        remaining = limit + 1
        while remaining:
            chunk = os.read(file_fd, min(65_536, remaining))
            if not chunk:
                break
            chunks.append(chunk)
            remaining -= len(chunk)
        content = b"".join(chunks)
        if len(content) > limit or len(content) != info.st_size:
            _fail(f"fixed file changed or exceeds its bound: {relative}")
        return content
    finally:
        os.close(file_fd)


def _json(data: bytes, label: str) -> dict[str, Any]:
    def unique_pairs(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
        result: dict[str, Any] = {}
        for key, value in pairs:
            if key in result:
                _fail(f"duplicate JSON key in {label}")
            result[key] = value
        return result

    try:
        value = json.loads(data.decode("utf-8"), object_pairs_hook=unique_pairs)
    except (UnicodeDecodeError, json.JSONDecodeError) as error:
        _fail(f"malformed JSON in {label}: {error}")
    if not isinstance(value, dict):
        _fail(f"expected a JSON object in {label}")
    return value


def _sha(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def _require(condition: bool, message: str) -> None:
    if not condition:
        _fail(message)


def _expect_keys(actual: dict[str, Any], names: set[str], label: str) -> None:
    _require(set(actual) == names, f"{label} has missing or unexpected fields")


def _read_text(inputs: dict[str, bytes], relative: str) -> str:
    try:
        return inputs[relative].decode("utf-8")
    except UnicodeDecodeError:
        _fail(f"expected UTF-8 text in {relative}")


def _parse_pins(header: str) -> dict[str, Any]:
    def string_pin(name: str) -> str:
        match = re.search(
            rf'^#define {name}(?:[ \t]*\\\n)?[ \t]*"([a-z0-9-]+)"$',
            header,
            re.MULTILINE,
        )
        if not match:
            _fail(f"missing or malformed core pin {name}")
        return match.group(1)

    def integer_pin(name: str) -> int:
        match = re.search(rf"^#define {name} UINT32_C\((0x[0-9a-f]+|\d+)\)$", header, re.MULTILINE)
        if not match:
            _fail(f"missing or malformed core pin {name}")
        return int(match.group(1), 0)

    def byte_array_pin(name: str) -> bytes:
        match = re.search(rf"#define {name}_BYTES\s*\\?\s*\{{(.*?)\}}", header, re.DOTALL)
        if not match:
            _fail(f"missing or malformed core pin {name}")
        values = re.findall(r"0x([0-9a-f]{2})u", match.group(1))
        if len(values) != 32:
            _fail(f"core pin {name} is not exactly 32 bytes")
        return bytes(int(value, 16) for value in values)

    return {
        "profile_id": string_pin("T64_PHASE17_PROFILE_ID"),
        "boot_route": string_pin("T64_PHASE17_BOOT_ROUTE"),
        "boot_status": string_pin("T64_PHASE17_BOOT_STATUS"),
        "rom_bytes": integer_pin("T64_PHASE17_ROM_BYTES"),
        "packaged_prefix_bytes": integer_pin("T64_PHASE17_PACKAGED_PREFIX_BYTES"),
        "payload_rom_offset": integer_pin("T64_PHASE17_PAYLOAD_ROM_OFFSET"),
        "payload_bytes": integer_pin("T64_PHASE17_PAYLOAD_BYTES"),
        "dmem_bytes": integer_pin("T64_PHASE17_DMEM_BYTES"),
        "entry_pc": integer_pin("T64_PHASE17_ENTRY_PC"),
        "physical_entry": integer_pin("T64_PHASE17_PHYSICAL_ENTRY"),
        "asset_sha256": byte_array_pin("T64_PHASE17_ASSET_SHA256"),
        "payload_sha256": byte_array_pin("T64_PHASE17_PAYLOAD_SHA256"),
        "rom_sha256": byte_array_pin("T64_PHASE17_ROM_SHA256"),
        "boot_policy_sha256": byte_array_pin("T64_PHASE17_BOOT_POLICY_SHA256"),
    }


def _verify_profile_binary(root: Path) -> None:
    executable = root / "build/phase17/native/core/test_phase17_admission"
    try:
        info = executable.lstat()
    except OSError:
        _fail("reviewed Phase 17 profile caller is unavailable")
    if not stat.S_ISREG(info.st_mode):
        _fail("reviewed Phase 17 profile caller is not a regular file")
    try:
        result = subprocess.run(
            [str(executable), "--profile-sha256"],
            cwd=root,
            stdin=subprocess.DEVNULL,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            text=True,
            timeout=10,
            check=False,
        )
    except (OSError, subprocess.TimeoutExpired) as error:
        _fail(f"reviewed Phase 17 profile caller failed: {error}")
    _require(result.returncode == 0, "reviewed Phase 17 profile caller returned failure")
    _require(result.stdout == PHASE17_PROFILE_SHA256 + "\n", "reviewed profile hash differs")


def _verify_correction_review(
    root: Path,
    receipt_bytes: bytes,
    header_sha256: str,
    admission_test_sha256: str,
    profile_sha256: str,
    *,
    verify_git: bool,
) -> dict[str, Any]:
    receipt = _json(receipt_bytes, "Phase 17 pin-correction review")
    _expect_keys(receipt, {
        "schema", "schema_version", "prior_review", "pin_mismatches", "correction",
        "reviewed_commit", "reviewed_tree", "reviewer", "verdict", "findings",
        "open_blockers", "changed_paths", "source_sha256", "profile_sha256",
    }, "Phase 17 pin-correction review")
    _require(receipt.get("schema") == "t64.phase17-pin-correction-review" and
             receipt.get("schema_version") == 1 and
             receipt.get("prior_review") == {
                 "path": "docs/evidence/phase17-review-wave-1.json",
                 "sha256": "f9afd7f19e1c1ffb16edc03837e65d42c1bbb559132e8691149516c4e71e321b",
                 "profile_sha256": PHASE17_WAVE1_PROFILE_SHA256,
             } and
             receipt.get("pin_mismatches") == [
                 {
                     "file": "core/t64_phase17_boot_pins.h",
                     "macro": "T64_PHASE17_PAYLOAD_SHA256_BYTES",
                     "prior_sha256": PHASE17_OLD_CORE_PAYLOAD_SHA256,
                     "expected_sha256": PHASE17_EXPECTED_CORE_PAYLOAD_SHA256,
                 },
                 {
                     "file": "core/t64_phase17_boot_pins.h",
                     "macro": "T64_PHASE17_ROM_SHA256_BYTES",
                     "prior_sha256": PHASE17_OLD_CORE_ROM_SHA256,
                     "expected_sha256": PHASE17_EXPECTED_CORE_ROM_SHA256,
                 },
             ] and
             receipt.get("correction") == {
                 "disposition": "corrected-mismatched-profile-pins",
                 "source_sha256": header_sha256,
                 "profile_sha256": PHASE17_PROFILE_SHA256,
             } and
             receipt.get("reviewer") == "independent Codex core reviewer" and
             receipt.get("verdict") == "pass" and
             receipt.get("findings") == [] and receipt.get("open_blockers") == [] and
             receipt.get("changed_paths") == [
                 "core/t64_phase17_boot_pins.h",
                 "core/tests/test_phase17_admission.c",
             ] and
             receipt.get("profile_sha256") == PHASE17_PROFILE_SHA256 and
             profile_sha256 == PHASE17_PROFILE_SHA256,
             "pin-correction review does not approve the exact corrected profile")
    sources = receipt.get("source_sha256")
    _require(isinstance(sources, dict) and
             set(sources) == {
                 "core/t64_phase17_boot_pins.h",
                 "core/tests/test_phase17_admission.c",
             } and
             sources.get("core/t64_phase17_boot_pins.h") == header_sha256 and
             sources.get("core/tests/test_phase17_admission.c") == admission_test_sha256,
             "pin-correction review does not bind both reviewed source files")
    commit = receipt.get("reviewed_commit")
    tree = receipt.get("reviewed_tree")
    _require(isinstance(commit, str) and re.fullmatch(r"[0-9a-f]{40}", commit) is not None and
             isinstance(tree, str) and re.fullmatch(r"[0-9a-f]{40}", tree) is not None,
             "pin-correction review lacks a full commit and tree identity")
    if verify_git:
        commands = [
            ["git", "cat-file", "-e", f"{commit}^{{commit}}"],
            ["git", "rev-parse", f"{commit}^{{tree}}"],
            ["git", "show", f"{commit}:core/t64_phase17_boot_pins.h"],
            ["git", "show", f"{commit}:core/tests/test_phase17_admission.c"],
            ["git", "log", "--format=%T", "HEAD"],
        ]
        try:
            present, tree_result, header_result, test_result, history = [
                subprocess.run(command, cwd=root, stdin=subprocess.DEVNULL,
                               stdout=subprocess.PIPE, stderr=subprocess.PIPE,
                               timeout=30, check=False)
                for command in commands
            ]
        except (OSError, subprocess.TimeoutExpired) as error:
            _fail(f"pin-correction review commit could not be verified: {error}")
        # The reviewed commit SHA can be orphaned by a history rewrite that
        # changes no content; the review binds a tree and source digests. Require
        # the reviewed commit's tree to appear in HEAD's history instead of the
        # pre-rewrite SHA being an ancestor, and still hash both reviewed sources.
        _require(present.returncode == 0 and tree_result.returncode == 0 and
                 tree_result.stdout.strip() == tree.encode("ascii") and
                 history.returncode == 0 and
                 tree.encode("ascii") in history.stdout.splitlines() and
                 header_result.returncode == 0 and
                 _sha(header_result.stdout) == header_sha256 and
                 test_result.returncode == 0 and
                 _sha(test_result.stdout) == sources["core/tests/test_phase17_admission.c"],
                 "pin-correction review tree is not in this history or reviewed sources differ")
    return receipt


def _expected_binding(
    root: Path,
    inputs: dict[str, bytes],
    profile_sha256: str,
    *,
    verify_review_git: bool,
) -> dict[str, Any]:
    phase16 = _json(inputs["fixtures/phase16/run-binding.json"], "Phase 16 run-binding")
    contract = _json(inputs["fixtures/phase16/contract.json"], "Phase 16 contract")
    policy = _json(inputs["fixtures/phase17/boot-policy.json"], "Phase 17 boot policy")
    review = _json(inputs["docs/evidence/phase17-review-wave-1.json"], "Phase 17 review receipt")
    composition = _json(
        inputs["build/phase16/guest/logs/rom-composition-audit.json"],
        "Phase 16 ROM composition audit",
    )
    rom = inputs["build/phase16/guest/libdragon-guest.z64"]

    _require(_sha(inputs["fixtures/phase16/manifest.json"]) == PHASE16_MANIFEST_SHA256,
             "Phase 16 manifest identity changed")
    _require(_sha(inputs["fixtures/phase16/run-binding.json"]) == PHASE16_BINDING_SHA256,
             "Phase 16 binding identity changed")
    _require(_sha(inputs["docs/evidence/phase17-review-wave-1.json"])
             == PHASE17_WAVE1_REVIEW_SHA256,
             "original Phase 17 review receipt identity changed")
    _require(_sha(inputs["fixtures/phase16/contract.json"]) == PHASE16_CONTRACT_SHA256,
             "Phase 16 contract identity changed")
    _require(_sha(inputs["fixtures/manifest.json"]) == ROOT_MANIFEST_SHA256,
             "root fixture manifest identity changed")
    _require(_sha(inputs["fixtures/phase17/boot-policy.json"]) == PHASE17_BOOT_POLICY_SHA256,
             "Phase 17 boot policy identity changed")
    _require(_sha(inputs["build/phase16/guest/logs/rom-composition-audit.json"])
             == PHASE16_COMPOSITION_SHA256, "retained ROM composition evidence changed")
    _require(_sha(inputs["build/phase16/guest/logs/boot-elf-nm.txt"]) == PHASE16_BOOT_NM_SHA256 and
             _sha(inputs["build/phase16/guest/logs/boot-elf-disassembly.txt"])
             == PHASE16_BOOT_DISASSEMBLY_SHA256 and
             _sha(inputs["build/phase16/guest/logs/guest-elf-readelf.txt"])
             == PHASE16_GUEST_READELF_SHA256,
             "retained linker and ELF records changed")
    _require(_sha(inputs["build/phase16/guest/logs/linked-member-ledger.json"])
             == PHASE16_MEMBER_LEDGER_SHA256, "retained linked-member rights ledger changed")
    _require(_sha(inputs["build/phase16/guest/logs/linked-members.md"])
             == PHASE16_MEMBER_LEDGER_MD_SHA256, "retained linked-member rights report changed")

    manifest = _json(inputs["fixtures/phase16/manifest.json"], "Phase 16 manifest")
    entry = manifest.get("entries", [None])[0]
    _require(manifest.get("schema") == "t64.manifest" and
             manifest.get("schema_version") == 1 and
             len(manifest.get("entries", [])) == 1 and isinstance(entry, dict),
             "Phase 16 manifest is not the pinned one-row local record")
    _require(entry.get("id") == "phase16-libdragon-guest" and
             entry.get("profile") == "phase16-unassigned" and
             entry.get("source_rights") == "authored-here" and
             entry.get("binary_rights") == "cleared" and
             entry.get("distribution") == ["local-only"] and
             "path" not in entry and "payload_path" not in entry,
             "Phase 16 local rights or unassigned profile changed")

    _require(phase16.get("schema") == "t64.phase16-pre-run-binding" and
             phase16.get("schema_version") == 1 and
             phase16.get("artifact_id") == "phase16-libdragon-guest" and
             phase16.get("manifest_sha256") == PHASE16_MANIFEST_SHA256 and
             phase16.get("contract_sha256") == PHASE16_CONTRACT_SHA256,
             "Phase 16 binding no longer identifies its reviewed inputs")
    _require(phase16.get("rights", {}).get("ledger_sha256") == PHASE16_RIGHTS_LEDGER_SHA256 and
             phase16.get("rights", {}).get("binary_status") == "cleared" and
             phase16.get("rights", {}).get("source_status") == "authored-here" and
             phase16.get("rights", {}).get("distribution") == ["local-only"] and
             phase16.get("rights", {}).get("toolchain_and_tool_binaries_conveyed") is False,
             "Phase 16 rights evidence does not authorize this local-only row")

    source = phase16["source"]
    source_bytes = inputs["fixtures/phase16/guest.c"]
    _require(entry.get("source") == {
        "repo": source.get("repo"),
        "revision": source.get("revision"),
        "path": source.get("path"),
    }, "Phase 16 manifest and run-binding source identities differ")
    _require(_sha(source_bytes) == source.get("sha256") and
             len(source_bytes) == source.get("bytes") and
             source.get("path") == "fixtures/phase16/guest.c" and
             source.get("repo") == "https://github.com/szTheory/tendies64",
             "authored guest source identity differs from the sealed binding")

    _require(policy.get("schema") == "t64.phase17-boot-policy" and
             policy.get("schema_version") == 1 and
             policy.get("qualification") == "unqualified-target-software-seed" and
             policy.get("rom", {}).get("sha256") == PHASE16_ROM_SHA256 and
             policy.get("rom", {}).get("bytes") == ROM_SIZE,
             "Phase 17 policy does not identify the exact local ROM and seed tier")
    _require(review.get("verdict") == "pass" and review.get("findings") == [] and
             review.get("open_blockers") == [] and
             review.get("profile_sha256") == PHASE17_WAVE1_PROFILE_SHA256 and
             review.get("boot_policy_sha256") == PHASE17_BOOT_POLICY_SHA256 and
             review.get("source_sha256", {}).get("core/t64_phase17_boot_pins.h") ==
             PHASE17_WAVE1_HEADER_SHA256,
             "original Phase 17 review receipt no longer matches its reviewed profile")
    _require(profile_sha256 == PHASE17_PROFILE_SHA256,
             "compiled Phase 17 profile differs from its reviewed identity")
    correction_review_bytes = inputs["docs/evidence/phase17-review-pin-correction.json"]
    correction_review = _verify_correction_review(
        root, correction_review_bytes,
        _sha(inputs["core/t64_phase17_boot_pins.h"]),
        _sha(inputs["core/tests/test_phase17_admission.c"]), profile_sha256,
        verify_git=verify_review_git,
    )
    _require(PHASE17_PROFILE_SHA256.encode("ascii") in
             inputs["core/tests/test_phase17_admission.c"],
             "Phase 17 admission test does not pin the corrected profile hash")

    binding16 = phase16["boot"]
    rom_record = phase16["rom"]
    expected_rom = _sha(rom)
    _require(len(rom) == ROM_SIZE and rom[:4] == ROM_MAGIC and
             expected_rom == PHASE16_ROM_SHA256 and
             rom_record.get("bytes") == ROM_SIZE and
             rom_record.get("magic") == ROM_MAGIC.hex() and
             rom_record.get("sha256") == expected_rom and
             entry.get("size") == ROM_SIZE and entry.get("sha256") == expected_rom,
             "fixed local z64 ROM size, magic, or full digest differs")

    header_input = inputs["build/phase16/guest/fontfree-ipl3.z64"]
    reproduction_header = inputs["build/phase16/reproduction/fontfree-ipl3.z64"]
    _require(len(header_input) == 5584 and
             _sha(header_input) == binding16["header_input"]["sha256"] and
             header_input == reproduction_header,
             "retained font-free header inputs do not match the Phase 16 binding")
    packaged = rom[:5584]
    payload_start = binding16["ipl3_payload"]["offset"]
    payload_end = payload_start + binding16["ipl3_payload"]["bytes"]
    payload = rom[payload_start:payload_end]
    _require(len(packaged) == binding16["packaged_header"]["bytes"] and
             _sha(packaged) == binding16["packaged_header"]["sha256"] and
             len(payload) == binding16["ipl3_payload"]["bytes"] and
             _sha(payload) == binding16["ipl3_payload"]["sha256"],
             "packaged header or IPL3 payload differs from the immutable Phase 16 record")
    allowed_header_changes = set(range(0x20, 0x20 + 20)) | {0x3B, 0x3E}
    changes = {index for index, pair in enumerate(zip(header_input, packaged))
               if pair[0] != pair[1]}
    _require(changes <= allowed_header_changes and len(changes) == 20 and
             packaged[0x20:0x34] == b"Made with libdragon\0" and
             packaged[0x3B] == ord("N") and packaged[0x3E] == 0 and
             phase16.get("metadata_writes", {}).get("changed_byte_count") == 20 and
             phase16.get("metadata_writes", {}).get("other_header_bytes_match") is True,
             "packaged header contains unrecorded metadata changes")

    ranges = binding16["boot_ranges"]
    _require(len(ranges) == 4, "Phase 16 boot range inventory changed")
    for span in ranges:
        offset = span["offset"]
        end = offset + span["bytes"]
        _require(end <= len(header_input) and _sha(header_input[offset:end]) == span["sha256"],
                 f"measured Phase 16 boot range differs: {span.get('name', 'unknown')}")

    composition_rom = composition.get("rom", {})
    composition_header = composition.get("header_input", {})
    composition_packaged = composition.get("packaged_header_prefix", {})
    composition_payload = composition.get("ipl3_payload", {})
    pack = composition.get("rompack", {})
    compressed = pack.get("compressed_elf", {})
    _require(composition_rom.get("bytes") == ROM_SIZE and
             composition_rom.get("sha256") == expected_rom and
             composition_rom.get("magic") == ROM_MAGIC.hex() and
             composition_header == binding16["header_input"] and
             composition_packaged == binding16["packaged_header"] and
             composition_payload == binding16["ipl3_payload"],
             "retained composition record differs from the Phase 16 binding")

    toc = pack.get("toc", {})
    symbols = pack.get("symbols", {})
    alignment = pack.get("alignment_padding", {})
    trailing = pack.get("trailing_padding", {})
    _require(toc.get("offset") == 5584 and toc.get("bytes") == 1024 and
             _sha(rom[5584:5584 + 1024]) == toc.get("sha256") and
             toc.get("entries") == [
                 {"name": "libdragon-guest.elf.stripped", "offset": 6656},
                 {"name": "libdragon-guest.elf.sym", "offset": 86072},
             ], "ROM table of contents differs from the retained layout")
    _require(symbols.get("offset") == 86072 and symbols.get("bytes") == 32014 and
             _sha(rom[86072:86072 + 32014]) == symbols.get("sha256"),
             "ROM symbol table differs from the retained layout")
    _require(alignment.get("from") == 6608 and alignment.get("to") == 6656 and
             alignment.get("bytes") == 48 and alignment.get("all_zero") is True and
             rom[6608:6656] == bytes(48), "ROM alignment padding differs from the retained layout")
    _require(trailing.get("from") == 118086 and trailing.get("to") == ROM_SIZE and
             trailing.get("bytes") == 12986 and trailing.get("all_zero") is True and
             rom[118086:] == bytes(12986), "ROM trailing padding differs from the retained layout")

    stage2_data = rom[0x1150:0x1150 + 0x488]
    stage2_descriptor = rom[0x1148:0x1150]
    _require(len(stage2_descriptor) == 8 and
             int.from_bytes(stage2_descriptor[:4], "big") == 0x488 and
             stage2_descriptor[4:] == bytes(4) and
             len(stage2_data) == 0x488 and
             _sha(stage2_data) == _sha(rom[0x1150:0x1150 + 0x488]),
             "stage 2 descriptor or data range differs")
    nm = _read_text(inputs, "build/phase16/guest/logs/boot-elf-nm.txt")
    disassembly = _read_text(inputs, "build/phase16/guest/logs/boot-elf-disassembly.txt")
    for expected_line in (
        "00000488 A __stage2_size",
        "b0001040 T stage3",
        "b0001148 T __stage2_start",
        "b0001150 T stage2",
    ):
        _require(expected_line in nm.splitlines(), "retained linker symbols do not match stage 2 contract")
    _require(re.search(r"b0001148:\s+00000488\s+\.word\s+0x488", disassembly) is not None,
             "retained disassembly does not bind the stage 2 descriptor")

    compressed_offset = compressed.get("offset")
    compressed_bytes = compressed.get("bytes")
    _require(compressed_offset == 0x1A00 and
             compressed_bytes == phase16["elf"]["compressed"]["bytes"] and
             compressed.get("sha256") == phase16["elf"]["compressed"]["sha256"] and
             _sha(rom[compressed_offset:compressed_offset + compressed_bytes]) == compressed["sha256"],
             "ROM-embedded compressed ELF range differs from its sealed identity")
    compressed_audit_bytes = inputs["build/phase16/guest/logs/compressed-completion-audit.json"]
    _require(_sha(compressed_audit_bytes) == PHASE16_COMPRESSED_AUDIT_SHA256,
             "retained compressed-ELF audit identity changed")
    compressed_audit = _json(compressed_audit_bytes, "compressed completion audit")
    _require(compressed_audit.get("decoded_equals_original_segment") is True and
             compressed_audit.get("decoded_segment_sha256") == phase16["elf"]["decoded_load_sha256"] and
             compressed_audit.get("pc") == "0x8000e9a8" and
             compressed_audit.get("instruction_bytes") == "000d000d" and
             compressed_audit.get("break_code") == 13,
             "compressed ELF audit no longer binds the independent completion instruction")

    guest_readelf = _read_text(inputs, "build/phase16/guest/logs/guest-elf-readelf.txt")
    _require("Entry point address:               0x80000400" in guest_readelf,
             "retained guest ELF entry point differs")
    cases = contract.get("cases")
    _require(isinstance(cases, list) and len(cases) == 2 and
             all(isinstance(case, dict) for case in cases),
             "Phase 16 contract case inventory is malformed")
    candidate_case = cases[1]
    _require(contract.get("schema") == "t64.phase16-first-run-contract" and
             contract.get("schema_version") == 1 and
             contract["expected"] == phase16["expected"] and
             contract["input_schedule"] == phase16["input_schedule"] and
             candidate_case.get("id") == "standard-libdragon-first-attempt" and
             candidate_case.get("artifact", {}).get("id") == "phase16-libdragon-guest" and
             candidate_case.get("guest_tick_cap") == 600000 and
             candidate_case.get("wall_ms") == 30000 and
             candidate_case.get("artifact", {}).get("distribution") == ["local-only"] and
             candidate_case.get("artifact", {}).get("registered") is False and
             candidate_case.get("artifact", {}).get("runtime_profile_id") is None,
             "independent Phase 16 first-run contract differs")

    _require(_sha(contract["expected"]["transcript"].encode("ascii")) ==
             contract["expected"]["sha256"] and
             len(contract["expected"]["transcript"].encode("ascii")) == 23 and
             contract["completion"].get("break_code") == 13 and
             contract["completion"].get("symbol") == "t64_phase16_completion_break" and
             contract["boot"].get("route") == "source-derived-fontfree",
             "expected output or completion contract is not independently pinned")

    pins = _parse_pins(_read_text(inputs, "core/t64_phase17_boot_pins.h"))
    _require(pins["profile_id"] == policy["profile_id"] and
             pins["boot_route"] == policy["boot_route"] and
             pins["boot_status"] == policy["boot_status"] and
             pins["rom_bytes"] == ROM_SIZE and
             pins["packaged_prefix_bytes"] == 5584 and
             pins["payload_rom_offset"] == 64 and
             pins["payload_bytes"] == 5520 and
             pins["dmem_bytes"] == 4096 and
             pins["entry_pc"] == 0xA4000040 and
             pins["physical_entry"] == 0x04000040 and
             pins["asset_sha256"].hex() == binding16["packaged_header"]["sha256"] and
             pins["payload_sha256"].hex() == binding16["ipl3_payload"]["sha256"] and
             pins["rom_sha256"].hex() == expected_rom and
             pins["boot_policy_sha256"].hex() == PHASE17_BOOT_POLICY_SHA256,
             "compiled core pins differ from the sealed Phase 16 and Phase 17 records")

    input_bytes = contract["input_schedule"]["utf8"].encode("utf-8")
    _require(len(input_bytes) == 54 and _sha(input_bytes) == contract["input_schedule"]["sha256"] and
             contract["input_schedule"].get("events") == [],
             "input schedule is not the exact pinned empty schedule")

    expected = {
        "schema": "t64.phase17-run-binding",
        "schema_version": 1,
        "artifact_id": phase16["artifact_id"],
        "profile": {"id": policy["profile_id"], "sha256": profile_sha256},
        "phase16": {
            "manifest_sha256": PHASE16_MANIFEST_SHA256,
            "run_binding_sha256": PHASE16_BINDING_SHA256,
            "contract_sha256": PHASE16_CONTRACT_SHA256,
            "rights_ledger_sha256": PHASE16_RIGHTS_LEDGER_SHA256,
        },
        "boot_policy": {
            "path": "fixtures/phase17/boot-policy.json",
            "sha256": PHASE17_BOOT_POLICY_SHA256,
        },
        "correction_review_sha256": _sha(correction_review_bytes),
        "source": {**source, "rights": "authored-here"},
        "rom": {**rom_record, "order": "canonical-z64-big-endian"},
        "boot": {
            "route": policy["boot_route"],
            "phase16_route": binding16["route"],
            "header_input": binding16["header_input"],
            "packaged_header": binding16["packaged_header"],
            "ipl3_payload": binding16["ipl3_payload"],
            "boot_ranges": ranges,
            "stage2": {
                "descriptor_offset": 0x1148,
                "descriptor_bytes": 8,
                "data_offset": 0x1150,
                "data_bytes": 0x488,
                "sha256": _sha(stage2_data),
                "entry_pc": "0x803ffb78",
            },
            "loader_stage3_entry": "0xb0001040",
            "elf_entry": "0x80000400",
            "compressed_elf": {
                "rom_offset": compressed_offset,
                "bytes": compressed_bytes,
                "sha256": compressed["sha256"],
                "decoded_load_sha256": phase16["elf"]["decoded_load_sha256"],
            },
        },
        "completion": {
            "symbol": phase16["completion"]["symbol"],
            "pc": phase16["completion"]["pc"],
            "instruction_bytes": phase16["completion"]["instruction_bytes"],
            "break_code": phase16["completion"]["break_code"],
            "file_offset": phase16["completion"]["file_offset"],
            "compressed_content_verified": phase16["completion"]["compressed_content_verified"],
        },
        "expected": contract["expected"],
        "input_schedule": contract["input_schedule"],
        "limits": {
            "guest_tick_cap": candidate_case["guest_tick_cap"],
            "watchdog_ms": candidate_case["wall_ms"],
        },
        "rights": {
            "source_status": phase16["rights"]["source_status"],
            "binary_status": phase16["rights"]["binary_status"],
            "ledger_sha256": phase16["rights"]["ledger_sha256"],
            "member_ledger_json_sha256": phase16["rights"]["member_ledger_json_sha256"],
            "member_ledger_markdown_sha256": phase16["rights"]["member_ledger_markdown_sha256"],
            "distribution": phase16["rights"]["distribution"],
            "toolchain_and_tool_binaries_conveyed": phase16["rights"]["toolchain_and_tool_binaries_conveyed"],
        },
    }

    binding_bytes = inputs["fixtures/phase17/run-binding.json"]
    seal_bytes = inputs["fixtures/phase17/run-binding.sha256"]
    _require(re.fullmatch(rb"[0-9a-f]{64}\n", seal_bytes) is not None and
             _sha(binding_bytes).encode("ascii") + b"\n" == seal_bytes,
             "Phase 17 binding or its lowercase SHA-256 sidecar changed")
    binding = _json(binding_bytes, "Phase 17 run-binding")
    _expect_keys(binding, set(expected), "Phase 17 run-binding")
    _require(binding == expected, "Phase 17 run-binding differs from the fixed records")
    return expected


def _initializer(binding: dict[str, Any]) -> bytes:
    profile = binding["profile"]
    rom = binding["rom"]
    completion = binding["completion"]
    expected = binding["expected"]
    cap = binding["limits"]["guest_tick_cap"]
    pc = int(completion["pc"], 16)
    values = (rom["sha256"], profile["id"], profile["sha256"], expected["sha256"])
    _require(all(re.fullmatch(r"[a-z0-9-]+|[0-9a-f]{64}", value) for value in values),
             "row contains a value that cannot be safely escaped")
    _require(1 <= expected["bytes"] <= 4096 and 0 < cap <= 600000 and
             pc == 0x8000E9A8 and binding["rights"]["distribution"] == ["local-only"],
             "row values exceed the local candidate contract")

    def c_string(value: str) -> str:
        return json.dumps(value, ensure_ascii=True)

    row = (
        "/* Exact local-only Phase 17 metadata; no ROM bytes are embedded. */\n"
        "{\"phase16-libdragon-guest\", "
        f"{c_string(rom['sha256'])}, {rom['bytes']}u, "
        f"{c_string(profile['id'])}, {c_string(profile['sha256'])}, "
        f"UINT32_C(0x{pc:08x}), true, UINT64_C({cap}), "
        f"{expected['bytes']}u, {c_string(expected['sha256'])}}},\n"
    )
    return row.encode("ascii")


def _run_v1_pins_header(root: Path, inputs: dict[str, bytes], binding: dict[str, Any]) -> bytes:
    """Emit compile-time pins from the sealed binding and Wave 3 review.

    The header is generated only after validate_tree has checked the fixed
    source, ROM, rights, profile and review chain. It carries metadata only.
    """
    review = _json(inputs["docs/evidence/phase17-review-wave-3.json"],
                   "Phase 17 Wave 3 review receipt")
    repair = review.get("repair_review")
    _require(review.get("implementation_wave") == 3 and
             review.get("verdict") == "pass" and
             review.get("open_blockers") == [] and
             isinstance(repair, dict) and
             repair.get("reviewed_commit") == "f4d3daf8a95a61045c50499b204fa5bc0c936649" and
             repair.get("reviewed_tree") == "29783430f3313594df115f17a3cf4d1ea39ab5ed" and
             repair.get("completion_remains_pinned") is True,
             "Wave 3 review receipt is not the independently reviewed Plan 05 result")
    _require(review.get("evidence_hashes", {}).get("run_binding_sha256") ==
             _sha(inputs["fixtures/phase17/run-binding.json"]),
             "Wave 3 review receipt does not pin the current Phase 17 binding")

    profile = binding["profile"]
    policy = binding["boot_policy"]
    stage2 = binding["boot"]["stage2"]
    compressed = binding["boot"]["compressed_elf"]
    completion = binding["completion"]
    expected = binding["expected"]
    audit = _json(inputs["build/phase16/guest/logs/compressed-completion-audit.json"],
                  "compressed completion audit")
    decoded_bytes = audit.get("decoded_segment_bytes")
    _require(audit.get("decoded_segment_sha256") == compressed["decoded_load_sha256"] and
             isinstance(decoded_bytes, int) and 0 < decoded_bytes <= 4 * 1024 * 1024,
             "decoded ELF evidence does not match the sealed load digest")

    disassembly = _read_text(inputs, "build/phase16/guest/logs/boot-elf-disassembly.txt")
    required_instructions = (
        "a4000144:\taca2000c",
        "b00011b8:\t8ca50000",
        "b00014ec:\t0220f809",
        "b0001040 <stage3>",
    )
    _require(all(instruction in disassembly for instruction in required_instructions),
             "reviewed boot disassembly no longer contains the pinned boot observations")

    rom = inputs["build/phase16/guest/libdragon-guest.z64"]
    first_instruction = int.from_bytes(rom[64:68], "big")
    _require(first_instruction == 0x3044D236,
             "the reviewed prepared IPL3 entry instruction changed")
    _require(stage2.get("descriptor_offset") == 0x1148 and
             stage2.get("descriptor_bytes") == 8 and
             stage2.get("data_offset") == 0x1150 and
             stage2.get("data_bytes") == 0x488 and
             stage2.get("entry_pc") == "0x803ffb78" and
             compressed.get("rom_offset") == 0x1a00 and
             completion.get("pc") == "0x8000e9a8" and
             completion.get("instruction_bytes") == "000d000d" and
             completion.get("break_code") == 13,
             "the sealed route differs from the independently reviewed boot evidence")

    binding_sha = _sha(inputs["fixtures/phase17/run-binding.json"])
    values = {
        "ROM_SHA256": binding["rom"]["sha256"],
        "PROFILE_ID": profile["id"],
        "PROFILE_SHA256": profile["sha256"],
        "BOOT_POLICY_SHA256": policy["sha256"],
        "BINDING_SHA256": binding_sha,
        "INPUT_SHA256": binding["input_schedule"]["sha256"],
        "EXPECTED_LOG_SHA256": expected["sha256"],
        "DECODED_ELF_SHA256": compressed["decoded_load_sha256"],
        "STAGE2_TRANSFER_SHA256": stage2["sha256"],
    }
    _require(re.fullmatch(r"[a-z0-9-]+", values["PROFILE_ID"]) is not None and
             all(re.fullmatch(r"[0-9a-f]{64}", value)
                 for name, value in values.items() if name != "PROFILE_ID"),
             "a generated Phase 17 digest pin is malformed")
    lines = [
        "/* Generated from the sealed Phase 17 binding and independent Wave 3 review. */",
        "#ifndef T64_PHASE17_RUN_V1_PINS_H",
        "#define T64_PHASE17_RUN_V1_PINS_H",
    ]
    for name, value in values.items():
        macro = "T64_PHASE17_RUN_" + name
        lines.append(f"#define {macro} \"{value}\"")
    lines.extend([
        f"#define T64_PHASE17_RUN_EXPECTED_LOG_BYTES {expected['bytes']}u",
        f"#define T64_PHASE17_RUN_INPUT_BYTES {binding['input_schedule']['bytes']}u",
        f"#define T64_PHASE17_RUN_DECODED_ELF_BYTES {decoded_bytes}u",
        f"#define T64_PHASE17_RUN_COMPLETION_PC UINT32_C(0x{int(completion['pc'], 16):08x})",
        f"#define T64_PHASE17_RUN_COMPLETION_OPCODE \"{completion['instruction_bytes']}\"",
        f"#define T64_PHASE17_RUN_COMPLETION_BREAK_CODE UINT64_C({completion['break_code']})",
        "#define T64_PHASE17_RUN_PREPARED_PC UINT32_C(0xa4000040)",
        "#define T64_PHASE17_RUN_FIRST_RETIRE_PC UINT32_C(0xa4000040)",
        f"#define T64_PHASE17_RUN_FIRST_RETIRE_OPCODE UINT32_C(0x{first_instruction:08x})",
        "#define T64_PHASE17_RUN_STAGE2_DMA_PC UINT32_C(0xa4000144)",
        "#define T64_PHASE17_RUN_STAGE2_DMA_DRAM UINT32_C(0x003ffb78)",
        "#define T64_PHASE17_RUN_STAGE2_DMA_CART UINT32_C(0x10001150)",
        f"#define T64_PHASE17_RUN_STAGE2_DMA_BYTES UINT32_C(0x{stage2['data_bytes']:x})",
        "#define T64_PHASE17_RUN_STAGE2_ENTRY_PC UINT32_C(0x803ffb78)",
        "#define T64_PHASE17_RUN_ELF_MAGIC_PC UINT32_C(0xb00011b8)",
        "#define T64_PHASE17_RUN_ELF_MAGIC_CART UINT32_C(0x10001a00)",
        "#define T64_PHASE17_RUN_ELF_DECOMPRESS_CALL_PC UINT32_C(0xb00014ec)",
        "#define T64_PHASE17_RUN_STAGE3_ENTRY_PC UINT32_C(0xb0001040)",
        "#define T64_PHASE17_RUN_ELF_ENTRY_PC UINT32_C(0x80000400)",
        "#endif",
        "",
    ])
    return "\n".join(lines).encode("ascii")


def validate_tree(
    root: Path,
    *,
    verify_profile: bool = False,
    verify_review_git: bool = False,
) -> bytes:
    """Validate the fixed tree and return metadata-only initializer bytes."""
    inputs = {relative: _read_fixed(root, relative) for relative in FIXED_LIMITS}
    if verify_profile:
        _verify_profile_binary(root)
    profile = _json(inputs["fixtures/phase17/run-binding.json"], "Phase 17 run-binding").get("profile")
    _require(isinstance(profile, dict) and profile.get("sha256") == PHASE17_PROFILE_SHA256,
             "Phase 17 binding has no reviewed profile identity")
    try:
        binding = _expected_binding(
            root, inputs, profile["sha256"], verify_review_git=verify_review_git
        )
        return _initializer(binding)
    except Refusal:
        raise
    except (IndexError, KeyError, TypeError, ValueError, OverflowError) as error:
        _fail(f"fixed records are malformed or incomplete ({type(error).__name__})")


def _output_path(root: Path, output: str | Path) -> Path:
    root = Path(root).resolve(strict=True)
    supplied = Path(output)
    candidate = supplied if supplied.is_absolute() else root / supplied
    expected = root / OUTPUT_REL
    if candidate != expected:
        _fail(f"output must be exactly {OUTPUT_REL}")
    return expected


def _open_output_parent(root: Path) -> tuple[int, Path]:
    root = Path(root).resolve(strict=True)
    flags = os.O_RDONLY | getattr(os, "O_CLOEXEC", 0) | getattr(os, "O_DIRECTORY", 0) | getattr(os, "O_NOFOLLOW", 0)
    current_fd = os.open(root, flags)
    current_path = root
    try:
        for part in ("build", "phase17"):
            try:
                next_fd = os.open(part, flags, dir_fd=current_fd)
            except FileNotFoundError:
                os.mkdir(part, mode=0o755, dir_fd=current_fd)
                next_fd = os.open(part, flags, dir_fd=current_fd)
            os.close(current_fd)
            current_fd = next_fd
            current_path /= part
        return current_fd, current_path
    except Exception:
        os.close(current_fd)
        raise


def _remove_generated(root: Path) -> None:
    parent_fd, parent_path = _open_output_parent(root)
    try:
        for name in ("t64_phase17_fixture.inc", "t64_phase17_run_v1_pins.h"):
            try:
                info = os.stat(name, dir_fd=parent_fd, follow_symlinks=False)
            except FileNotFoundError:
                continue
            if stat.S_ISDIR(info.st_mode):
                _fail("generated include path unexpectedly names a directory")
            os.unlink(name, dir_fd=parent_fd)
    finally:
        os.close(parent_fd)


def _write_generated(root: Path, filename: str, content: bytes) -> None:
    parent_fd, parent_path = _open_output_parent(root)
    temporary_name = ""
    try:
        file_fd, temporary_name = tempfile.mkstemp(prefix=".t64-phase17-", dir=parent_path)
        try:
            os.fchmod(file_fd, 0o644)
            view = memoryview(content)
            while view:
                written = os.write(file_fd, view)
                view = view[written:]
            os.fsync(file_fd)
        finally:
            os.close(file_fd)
        os.replace(temporary_name, filename,
                   src_dir_fd=parent_fd, dst_dir_fd=parent_fd)
        os.fsync(parent_fd)
    except Exception:
        if temporary_name:
            try:
                os.unlink(temporary_name, dir_fd=parent_fd)
            except OSError:
                pass
        raise
    finally:
        os.close(parent_fd)


def _check_existing_output(root: Path, relative: str, expected: bytes) -> None:
    output = Path(root).resolve(strict=True) / relative
    try:
        info = output.lstat()
    except FileNotFoundError:
        return
    if not stat.S_ISREG(info.st_mode):
        _remove_generated(root)
        _fail("existing generated include is not a regular file")
    try:
        existing = output.read_bytes()
    except OSError:
        _remove_generated(root)
        _fail("existing generated include could not be read")
    if existing != expected:
        _remove_generated(root)
        _fail("existing generated include is stale; stale row removed")


def generate_output(
    root: Path,
    output: str | Path,
    *,
    verify_profile: bool = False,
    verify_review_git: bool = False,
) -> None:
    """Validate first, then atomically replace the sole ignored output."""
    _output_path(root, output)
    try:
        row = validate_tree(
            root, verify_profile=verify_profile, verify_review_git=verify_review_git
        )
    except Refusal:
        _remove_generated(root)
        raise
    try:
        inputs = {name: _read_fixed(root, name) for name in FIXED_LIMITS}
        profile = _json(inputs["fixtures/phase17/run-binding.json"],
                        "Phase 17 run-binding").get("profile")
        if not isinstance(profile, dict):
            _fail("Phase 17 run-binding profile is missing")
        binding = _expected_binding(root, inputs, profile["sha256"],
                                    verify_review_git=verify_review_git)
        pins_header = _run_v1_pins_header(root, inputs, binding)
        _write_generated(root, "t64_phase17_fixture.inc", row)
        _write_generated(root, "t64_phase17_run_v1_pins.h", pins_header)
    except (OSError, Refusal):
        _remove_generated(root)
        raise


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--check", action="store_true", help="validate all fixed inputs and check generated parity")
    group.add_argument("--output", metavar="OUTPUT", help="write the metadata-only generated include")
    args = parser.parse_args(argv)

    try:
        if args.output is not None:
            _output_path(ROOT, args.output)
        if args.check:
            try:
                row = validate_tree(ROOT, verify_profile=True, verify_review_git=True)
            except Refusal:
                _remove_generated(ROOT)
                raise
            inputs = {name: _read_fixed(ROOT, name) for name in FIXED_LIMITS}
            profile = _json(inputs["fixtures/phase17/run-binding.json"],
                            "Phase 17 run-binding").get("profile")
            if not isinstance(profile, dict):
                _fail("Phase 17 run-binding profile is missing")
            binding = _expected_binding(ROOT, inputs, profile["sha256"],
                                        verify_review_git=True)
            pins_header = _run_v1_pins_header(ROOT, inputs, binding)
            _check_existing_output(ROOT, OUTPUT_REL, row)
            _check_existing_output(ROOT, PINS_OUTPUT_REL, pins_header)
            print("phase17 fixture: fixed records, local ROM, rights, and metadata parity verified")
        else:
            generate_output(ROOT, args.output, verify_profile=True, verify_review_git=True)
            print(f"phase17 fixture: wrote metadata-only row and run-v1 pins under build/phase17")
        return 0
    except Refusal as error:
        print(f"phase17 fixture: refused: {error}", file=sys.stderr)
        return 1
    except OSError as error:
        print(f"phase17 fixture: I/O failure: {error}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
