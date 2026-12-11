#!/usr/bin/env python3
"""Generate the authored boot-steps .z64 fixture and its CIC CRC sidecar.

The output is deterministic authored test data: a 4 MiB big-endian .z64 with a
canonical header, a US game code, and a 0xFC0-byte boot stub that exercises the
retail IPL3-shaped path through the machine model:

  - RI initialization (RI_CONFIG, wait, RI_CURRENT_LOAD, RI_SELECT, RI_MODE
    reset, wait, RI_MODE standard);
  - a PI DMA of a 256-byte authored payload from ROM offset 0x1000 to RDRAM
    physical 0x400 (0x80000400), then a status poll
    until the transfer completes;
  - a checksum-style add/xor loop over 64 words of the payload;
  - an RSP halt, SP_PC = 0 and an IMEM/DMEM clear through the SP DMA path; and
  - a jump to the header boot address the canonical header names at 0x08
    (0x80001000 here). The header is the milestone target, so a hardcoded pin
    can never satisfy it by coincidence.

The stub is assembled here with a tiny MIPS III builder; only the standard
library is used. The `.crc` sidecar is the CRC-32 of the canonical entry window
[0x40, 0x1000) using the zlib polynomial. No retail content, network access or
package dependency is involved, and the generator prints no path.

The generator writes only the requested outputs under build/fixtures.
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
WINDOW_START = 0x40
WINDOW_END = 0x1000
WINDOW_BYTES = WINDOW_END - WINDOW_START
MAGIC = bytes.fromhex("80371240")
BOOT_ADDRESS = bytes.fromhex("80001000")  # the header boot address: 0x80001000
TITLE_BYTES = 20
REFUSAL_EXIT = 2

# Authored payload the stub DMAs and then checksums. Zero bytes are valid NOPs,
# so execution from 0x80000400 retires in place after the jump.
PAYLOAD_BYTES = 256
PAYLOAD_ROM_OFFSET = 0x1000

# Register numbers used by the generated stub.
R0 = 0
T0 = 8
T1 = 9
T2 = 10
T3 = 11
T4 = 12
T5 = 13
T6 = 14
T7 = 15

# Modeled device / memory addresses as KSEG1 virtual aliases of the physical
# register windows the machine decodes.
KSEG1_RI = 0xA4700000
KSEG1_PI = 0xA4600000
KSEG1_SP = 0xA4040000
KSEG1_SP_PC = 0xA4080000
KSEG1_RDRAM = 0x80000000
CHECKSUM_BASE = 0x80000400  # the DMA target; execution jumps elsewhere
BOOT_PC = 0x80001000  # the header boot address at offset 0x08
ZERO_DRAM = 0x00100000  # a zero RDRAM region used as the clear source
SP_IMEM_WINDOW = 0x1000
SP_CLEAR_LENGTH = 0x0FFF  # length field, bytes_per_line = 0x1000
WAIT_ITERATIONS = 128  # > 256 ticks at three ticks per loop iteration


def _lui(rt: int, imm: int) -> int:
    return (0x0F << 26) | (rt << 16) | (imm & 0xFFFF)


def _ori(rt: int, rs: int, imm: int) -> int:
    return (0x0D << 26) | (rs << 21) | (rt << 16) | (imm & 0xFFFF)


def _addiu(rt: int, rs: int, imm: int) -> int:
    return (0x09 << 26) | (rs << 21) | (rt << 16) | (imm & 0xFFFF)


def _andi(rt: int, rs: int, imm: int) -> int:
    return (0x0C << 26) | (rs << 21) | (rt << 16) | (imm & 0xFFFF)


def _rtype(rs: int, rt: int, rd: int, funct: int) -> int:
    return (rs << 21) | (rt << 16) | (rd << 11) | funct


def _lw(rt: int, rs: int, offset: int) -> int:
    return (0x23 << 26) | (rs << 21) | (rt << 16) | (offset & 0xFFFF)


def _sw(rt: int, rs: int, offset: int) -> int:
    return (0x2B << 26) | (rs << 21) | (rt << 16) | (offset & 0xFFFF)


def _bne(rs: int, rt: int, offset: int) -> int:
    return (0x05 << 26) | (rs << 21) | (rt << 16) | (offset & 0xFFFF)


def _jr(rs: int) -> int:
    return (rs << 21) | 0x08


def _assemble(items: list[tuple]) -> list[int]:
    """Assemble a short program of plain words, labels and branch placeholders.

    A branch placeholder is ("branch", rs, rt, label); its offset is resolved
    against the label's word index on a second pass. Labels are positions
    between instructions.
    """
    words: list[object] = []
    labels: dict[str, int] = {}
    for item in items:
        if item[0] == "label":
            labels[item[1]] = len(words)
        elif item[0] == "insn":
            words.append(item[1])
        else:  # branch placeholder
            words.append(item)
    program: list[int] = []
    for index, word in enumerate(words):
        if isinstance(word, tuple):
            _, rs, rt, label = word
            program.append(_bne(rs, rt, labels[label] - (index + 1)))
        else:
            program.append(word)
    return program


def boot_stub() -> list[int]:
    program: list[tuple] = [
        # RI initialization.
        ("insn", _lui(T0, KSEG1_RI >> 16)),
        ("insn", _ori(T1, R0, 0x40)),
        ("insn", _sw(T1, T0, 0x04)),  # RI_CONFIG = 0x40
        ("insn", _addiu(T2, R0, WAIT_ITERATIONS)),
        ("label", "wait1"),
        ("insn", _addiu(T2, T2, -1)),
        ("branch", T2, R0, "wait1"),
        ("insn", 0),  # delay slot
        ("insn", _ori(T1, R0, 0x00)),
        ("insn", _sw(T1, T0, 0x08)),  # RI_CURRENT_LOAD = 0
        ("insn", _ori(T1, R0, 0x14)),
        ("insn", _sw(T1, T0, 0x0C)),  # RI_SELECT = 0x14
        ("insn", _ori(T1, R0, 0x00)),
        ("insn", _sw(T1, T0, 0x00)),  # RI_MODE = reset
        ("insn", _addiu(T2, R0, WAIT_ITERATIONS)),
        ("label", "wait2"),
        ("insn", _addiu(T2, T2, -1)),
        ("branch", T2, R0, "wait2"),
        ("insn", 0),
        ("insn", _ori(T1, R0, 0x0E)),
        ("insn", _sw(T1, T0, 0x00)),  # RI_MODE = standard
        # PI DMA: 256 bytes from ROM 0x1000 to RDRAM 0x400 (0x80000400).
        ("insn", _lui(T0, KSEG1_PI >> 16)),
        ("insn", _lui(T1, 0x8000)),
        ("insn", _ori(T1, T1, 0x0400)),
        ("insn", _sw(T1, T0, 0x00)),  # PI_DRAM_ADDR
        ("insn", _lui(T1, 0x1000)),
        ("insn", _ori(T1, T1, 0x1000)),
        ("insn", _sw(T1, T0, 0x04)),  # PI_CART_ADDR = 0x10001000
        ("insn", _ori(T1, R0, PAYLOAD_BYTES - 1)),
        ("insn", _sw(T1, T0, 0x0C)),  # PI_WR_LEN: start
        ("label", "pi_poll"),
        ("insn", _lw(T1, T0, 0x10)),  # PI_STATUS
        ("insn", _andi(T1, T1, 0x01)),
        ("branch", T1, R0, "pi_poll"),
        ("insn", 0),
        # Checksum-style add/xor loop over 64 payload words.
        ("insn", _lui(T3, KSEG1_RDRAM >> 16)),
        ("insn", _ori(T3, T3, CHECKSUM_BASE & 0xFFFF)),
        ("insn", _addiu(T4, R0, PAYLOAD_BYTES // 4)),
        ("insn", _addiu(T5, R0, 0)),
        ("label", "sum"),
        ("insn", _lw(T6, T3, 0x00)),
        ("insn", _rtype(T5, T6, T5, 0x21)),  # addu t5, t5, t6
        ("insn", _rtype(T5, T6, T5, 0x26)),  # xor  t5, t5, t6
        ("insn", _addiu(T3, T3, 4)),
        ("insn", _addiu(T4, T4, -1)),
        ("branch", T4, R0, "sum"),
        ("insn", 0),
        # RSP halt and SP_PC = 0.
        ("insn", _lui(T0, KSEG1_SP >> 16)),
        ("insn", _ori(T1, R0, 0x0002)),
        ("insn", _sw(T1, T0, 0x10)),  # SP_STATUS: set halt
        ("insn", _lui(T0, KSEG1_SP_PC >> 16)),
        ("insn", _sw(R0, T0, 0x00)),  # SP_PC = 0
        # Clear IMEM through the SP DMA path, then poll until idle.
        ("insn", _lui(T0, KSEG1_SP >> 16)),
        ("insn", _lui(T1, ZERO_DRAM >> 16)),
        ("insn", _sw(T1, T0, 0x04)),  # SP_DRAM_ADDR
        ("insn", _ori(T1, R0, SP_IMEM_WINDOW)),
        ("insn", _sw(T1, T0, 0x00)),  # SP_MEM_ADDR = IMEM window
        ("insn", _ori(T1, R0, SP_CLEAR_LENGTH)),
        ("insn", _sw(T1, T0, 0x08)),  # SP_RD_LEN: start
        ("label", "sp_poll"),
        ("insn", _lw(T1, T0, 0x10)),  # SP_STATUS
        ("insn", _andi(T1, T1, 0x000C)),  # DMA busy | DMA full
        ("branch", T1, R0, "sp_poll"),
        ("insn", 0),
        # Start the DMEM clear, then jump at once so the transfer cannot
        # overwrite the running stub. Its completion is not required here.
        ("insn", _ori(T1, R0, 0x0000)),
        ("insn", _sw(T1, T0, 0x00)),  # SP_MEM_ADDR = DMEM window
        ("insn", _lui(T1, ZERO_DRAM >> 16)),
        ("insn", _sw(T1, T0, 0x04)),  # SP_DRAM_ADDR
        ("insn", _ori(T1, R0, SP_CLEAR_LENGTH)),
        ("insn", _sw(T1, T0, 0x08)),  # SP_RD_LEN: start DMEM clear
        # Jump across the KSEG1/KSEG0 boundary with JR: a J instruction keeps
        # the upper four PC bits and could not reach 0x80000400 from 0xA4....
        ("insn", _lui(T7, BOOT_PC >> 16)),
        ("insn", _ori(T7, T7, BOOT_PC & 0xFFFF)),
        ("insn", _jr(T7)),
        ("insn", 0),  # delay slot
    ]
    return _assemble(program)


def authored_image() -> bytes:
    """Return the exact authored 4 MiB image with the boot-steps stub."""
    image = bytearray(IMAGE_BYTES)
    image[0:4] = MAGIC
    image[0x08:0x0C] = BOOT_ADDRESS
    image[0x20:0x20 + TITLE_BYTES] = b" " * TITLE_BYTES
    image[0x3B:0x3F] = b"NSME"
    image[0x3F] = 0
    stub = boot_stub()
    stub_bytes = b"".join(word.to_bytes(4, "big") for word in stub)
    if len(stub_bytes) > WINDOW_BYTES:
        raise ValueError("boot stub does not fit the 0xFC0-byte entry window")
    image[STUB_OFFSET:STUB_OFFSET + len(stub_bytes)] = stub_bytes
    image[PAYLOAD_ROM_OFFSET:PAYLOAD_ROM_OFFSET + PAYLOAD_BYTES] = bytes(
        PAYLOAD_BYTES)
    return bytes(image)


def window_crc(image: bytes) -> int:
    return zlib.crc32(image[WINDOW_START:WINDOW_END]) & 0xFFFFFFFF


def _output_path(supplied: str, label: str) -> Path:
    candidate = Path(supplied)
    if not candidate.is_absolute():
        candidate = ROOT / candidate
    candidate = candidate.resolve()
    if candidate.parent != FIXTURE_DIR.resolve():
        raise ValueError(f"{label} must be under build/fixtures")
    return candidate


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--out", required=True, metavar="PATH")
    parser.add_argument("--crc-out", required=True, metavar="PATH")
    args = parser.parse_args(argv)

    try:
        output = _output_path(args.out, "output")
        crc_output = _output_path(args.crc_out, "CRC output")
    except (ValueError, OSError):
        print("boot-steps fixture: outputs must be under build/fixtures",
              file=sys.stderr)
        return REFUSAL_EXIT

    try:
        image = authored_image()
    except ValueError as error:
        print(f"boot-steps fixture: {error}", file=sys.stderr)
        return 1

    try:
        output.parent.mkdir(parents=True, exist_ok=True)
        output.write_bytes(image)
        crc_output.write_text(f"{window_crc(image):08x}\n", encoding="ascii")
    except OSError:
        print("boot-steps fixture: could not write the requested output",
              file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
