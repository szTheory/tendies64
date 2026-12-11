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


def authored_image() -> bytes:
    """Return the exact authored 4 MiB image."""
    image = bytearray(IMAGE_BYTES)
    image[0:4] = MAGIC
    image[0x08:0x0C] = BOOT_ADDRESS
    image[0x20:0x20 + TITLE_BYTES] = b" " * TITLE_BYTES
    image[0x3B:0x3F] = GAME_CODE
    image[0x3F] = 0
    image[STUB_OFFSET:STUB_OFFSET + 4] = FIRST_WORD.to_bytes(4, "big")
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
    args = parser.parse_args(argv)

    try:
        output = _output_path(args.out)
    except (ValueError, OSError):
        print("retail fixture: output must be under build/fixtures",
              file=sys.stderr)
        return REFUSAL_EXIT

    try:
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_bytes(authored_image())
    except OSError:
        print("retail fixture: could not write the requested output",
              file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
