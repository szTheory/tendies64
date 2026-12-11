#!/usr/bin/env python3
"""Generate the authored synthetic retail-shaped .z64 fixture.

The output is deterministic authored test data: a 4 MiB big-endian .z64 with a
canonical header, a US game code and an authored 0xFC0-byte boot stub whose
first instruction is ADDIU t0, zero, 1 (0x24080001) followed by zero bytes.
No retail content, network access or package dependency is used, and the file
is never added to the fixture manifest or committed.

The generator writes only the requested output under build/fixtures.
"""

from __future__ import annotations

import argparse
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FIXTURE_DIR = ROOT / "build" / "fixtures"
IMAGE_BYTES = 4_194_304
STUB_OFFSET = 0x40
FIRST_WORD = 0x24080001  # ADDIU t0, zero, 1
MAGIC = bytes.fromhex("80371240")
BOOT_ADDRESS = bytes.fromhex("80000400")  # 0x80000400, recorded not followed
GAME_CODE = b"NSME"
TITLE_BYTES = 20
REFUSAL_EXIT = 2
WINDOW_START = 0x40
WINDOW_END = 0x1000
CRC_PATCH_OFFSET = 0x800  # window offset; inside the zero region, never executed
# ADDIU t0, zero, 1 ; J 0x00000040 ; NOP -- a safe self-loop for the milestone
# run, so a bounded chunk loop retires NOPs instead of walking past DMEM.
LOOP_WORDS = (0x24080001, 0x09000010, 0x00000000)


def authored_image() -> bytes:
    """Return the exact authored 4 MiB image (Phase 22, unknown CIC)."""
    image = bytearray(IMAGE_BYTES)
    image[0:4] = MAGIC
    image[0x08:0x0C] = BOOT_ADDRESS
    image[0x20:0x20 + TITLE_BYTES] = b" " * TITLE_BYTES
    image[0x3B:0x3F] = GAME_CODE
    image[0x3F] = 0
    image[STUB_OFFSET:STUB_OFFSET + 4] = FIRST_WORD.to_bytes(4, "big")
    return bytes(image)


def _crc32(data: bytes) -> int:
    return zlib.crc32(data) & 0xFFFFFFFF


def _solve_patch(window: bytearray, target: int, offset: int) -> bytes:
    """Return window bytes with four bytes at offset making its CRC32 target.

    CRC32 is affine, so patch the four bytes with the unique delta whose
    linear CRC contribution equals the required difference. Only the authored
    window is changed; no external content is involved.
    """
    base = bytearray(window)
    base[offset:offset + 4] = b"\x00\x00\x00\x00"
    base_crc = _crc32(base)
    columns = []
    for bit in range(32):
        probe = bytearray(base)
        probe[offset + bit // 8] ^= 1 << (bit % 8)
        columns.append(_crc32(probe) ^ base_crc)
    rhs = target ^ base_crc

    rows = []
    for row_bit in range(32):
        mask = 0
        for column in range(32):
            if (columns[column] >> row_bit) & 1:
                mask |= 1 << column
        rows.append([mask, (rhs >> row_bit) & 1])
    pivot_row = [-1] * 32
    row = 0
    for column in range(32):
        selected = None
        for candidate in range(row, 32):
            if (rows[candidate][0] >> column) & 1:
                selected = candidate
                break
        if selected is None:
            continue
        rows[row], rows[selected] = rows[selected], rows[row]
        pivot_row[column] = row
        for other in range(32):
            if other != row and ((rows[other][0] >> column) & 1):
                rows[other][0] ^= rows[row][0]
                rows[other][1] ^= rows[row][1]
        row += 1
    if row != 32:
        raise ValueError("CRC patch matrix is not invertible")
    solution = 0
    for column in range(32):
        if pivot_row[column] >= 0 and rows[pivot_row[column]][1]:
            solution |= 1 << column
    for bit in range(32):
        if (solution >> bit) & 1:
            base[offset + bit // 8] ^= 1 << (bit % 8)
    if _crc32(bytes(base)) != target:
        raise ValueError("CRC patch did not converge")
    return bytes(base)


def milestone_image(cic_crc: int) -> bytes:
    """Return an admitted (published-CIC-CRC) authored image with a self-loop.

    Only the CRC of the authored window matches a published CIC identifier; no
    IPL3, PIF or firmware bytes are stored. A retirement at the entry PC still
    never reaches the header boot address, so the milestone stays stalled.
    """
    image = bytearray(authored_image())
    for index, word in enumerate(LOOP_WORDS):
        image[STUB_OFFSET + 4 * index:STUB_OFFSET + 4 * index + 4] = (
            word.to_bytes(4, "big"))
    window = bytearray(image[WINDOW_START:WINDOW_END])
    image[WINDOW_START:WINDOW_END] = _solve_patch(window, cic_crc,
                                                  CRC_PATCH_OFFSET)
    return bytes(image)


def _output_path(supplied: str) -> Path:
    candidate = Path(supplied)
    if not candidate.is_absolute():
        candidate = ROOT / candidate
    candidate = candidate.resolve()
    if candidate.parent != FIXTURE_DIR.resolve():
        raise ValueError("output must be under build/fixtures")
    return candidate


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", required=True, metavar="PATH")
    parser.add_argument(
        "--milestone", action="store_true",
        help="emit the admitted self-loop variant for the milestone probe")
    parser.add_argument(
        "--cic-hex", default="90bb6cb5", metavar="HEX",
        help="32-bit CIC window CRC the milestone variant matches")
    args = parser.parse_args(argv)

    try:
        output = _output_path(args.out)
    except (ValueError, OSError):
        print("retail fixture: output must be under build/fixtures",
              file=sys.stderr)
        return REFUSAL_EXIT

    if args.milestone:
        try:
            crc = int(args.cic_hex, 16)
            if len(args.cic_hex) != 8 or crc < 0 or crc > 0xFFFFFFFF:
                raise ValueError
        except ValueError:
            print("retail fixture: --cic-hex must be eight hex digits",
                  file=sys.stderr)
            return REFUSAL_EXIT
        try:
            image = milestone_image(crc)
        except ValueError as error:
            print(f"retail fixture: {error}", file=sys.stderr)
            return 1
    else:
        image = authored_image()

    try:
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_bytes(image)
    except OSError:
        print("retail fixture: could not write the requested output",
              file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
