#!/usr/bin/env python3
"""Independent model of the pinned mixer for the Phase 14 mixer guest (AUD-04).

The expected PCM of fixtures/qmix/qmix.expected.json is derived here from two sources only:
(a) the layout and mixing description of the pinned mixer source and of the pinned queue kernel
include files, read locally in the ignored corpus directory and never reproduced (channel record,
command words, settings block, filter state, per-call frame split, sample window, lane fold), and
(b) the vector arithmetic rows of docs/spec/rsp-instructions.md (VMULF, VMACF, VMUDL, VMUDM, VMADM,
VADDC) and the SP DMA shape rules of docs/spec/rsp-profile.md (low three address bits ignored,
bytes per row ((length & 0xfff) | 7) + 1). The model reads only the authored inputs
fixtures/qmix/qmix_layout.inc and fixtures/qmix/qmix_waves.inc, imports only the Python standard
library, shares no code with the core, reads no ROM, record or emulator output, and writes nothing.
Only --selftest also reads the committed expected file and docs/spec/audio-mixer-cases.md, to
compare them with the model.

Claim wording: unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest.
Nothing is claimed about libdragon software, games, audio quality, accuracy or hardware
compatibility.

Labels: every row of the expected file carries basis "hand-derived" (written out as arithmetic in
docs/spec/audio-mixer-cases.md) or "model" (this program). Values recorded from a run are
regression pins, live elsewhere and never enter this file.

Modes:
  --selftest-anchors  hand anchors H1 to H7, step units, segment sizes, safe-input rules, both
                      accumulator policies, both VMACF alignments, the filter fixed point, the
                      hand rows and the schedule rules
  --selftest          everything of --selftest-anchors plus byte equality with the committed
                      expected file; prints "qmix model selftest PASS"
  --emit              print the expected JSON document (the committed file is this output)

The functions are importable (main guard) so a later file can reuse them unchanged.
"""

from __future__ import annotations

import argparse
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
LAYOUT_PATH = os.path.join(HERE, "qmix_layout.inc")
WAVES_PATH = os.path.join(HERE, "qmix_waves.inc")
EXPECTED_PATH = os.path.join(HERE, "qmix.expected.json")
DOC_PATH = os.path.join(REPO, "docs", "spec", "audio-mixer-cases.md")
SCHEMA = "t64.qmix-expected.v1"
CLAIM = "unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest"

COMMAND_NAMES = ("A1", "A2", "A2B", "A3", "A2U")
COMMAND_SETS = {
    "A1": "QMIX-A1",
    "A2": "QMIX-A2",
    "A2B": "QMIX-A2, second consecutive command on the same settings block",
    "A3": "QMIX-A3",
    "A2U": "QMIX-A2, output pointer 4 mod 8",
}
COMMAND_CHANNELS = {"A1": 1, "A2": 3, "A2B": 3, "A3": 9, "A2U": 3}
OUTPUT_NAMES = {"A1": "OUT0", "A2": "OUT1", "A2B": "OUT2", "A3": "OUT3", "A2U": "OUTU"}
SETTINGS_NAMES = {"A1": "S1", "A2": "S2", "A2B": "S2", "A3": "S3", "A2U": "S2U"}
PLAYED = ("A1", "A2", "A2B", "A3")
POLICIES = ("preserve", "sign-extend")
ALIGNMENTS = ("bit16", "bit0")
CANONICAL = ("preserve", "bit16")  # the ledger rows of docs/spec/rsp-instructions.md

# Segment sizes as pinned by repo.ucode-qualify and research R-ENTRY (asserted against the layout).
CITED_KERNEL_TEXT, CITED_KERNEL_DATA = 648, 512
CITED_MIXER_TEXT, CITED_MIXER_DATA = 3360, 736
CITED_OVL_TEXT, CITED_OVL_DATA = 2712, 224

# Hand anchor rows of research R-EXACT (literal arithmetic results, docs/spec/audio-mixer-cases.md).
H6_RAMP = (1513, 2840, 4003, 5023)

# Hand-derived frame rows: (command, frame) -> (left, right, anchor id). Arithmetic in the cases
# document; the selftest asserts that the model reproduces each one.
HAND_FRAMES = {
    ("A1", 0): (0x0C00, 0x1000, "A1-F0"),
    ("A1", 1): (0x0001, 0x0002, "A1-F1"),
    ("A1", 2): (0xFFFF, 0xFFFF, "A1-F2"),
    ("A1", 3): (0x3000, 0x4000, "A1-F3"),
    ("A2", 3): (0xDF9D, 0x6000, "A2-F3"),
    ("A2", 4): (0x1800, 0x0000, "A2-F4"),
    ("A2", 5): (0xE800, 0x0000, "A2-F5"),
    ("A2U", 3): (0xDF9D, 0x6000, "A2U-F3"),
    ("A2U", 4): (0x1800, 0x0000, "A2U-F4"),
    ("A2U", 5): (0xE800, 0x0000, "A2U-F5"),
    ("A3", 4): (0x1800, 0x0000, "A3-F4"),
    ("A3", 5): (0xE800, 0x0000, "A3-F5"),
}

# Hand-derived MI AI pending and AI status observations of the guest schedule (cases document,
# section "Guest schedule"). si_v3 is the v1.3 family with the AUD-05 start interrupt; legacy is
# the Phase 8 falling-edge rule of every earlier id.
MI_AI_ROWS = (
    (0, "after AI_LEN of OUT0 (start from idle)", 4, 0, 0x40000000),
    (1, "after AI_LEN of OUT1 (queued behind OUT0)", 4, 0, 0xC0000000),
    (2, "after the not-full wait (OUT0 done, OUT1 promoted)", 4, 4, 0x40000000),
    (3, "after the AI_STATUS acknowledge", 0, 0, 0x40000000),
    (4, "after AI_LEN of OUT2 (queued behind OUT1)", 0, 0, 0xC0000000),
    (5, "after the not-full wait (OUT1 done, OUT2 promoted)", 4, 4, 0x40000000),
    (6, "after the AI_STATUS acknowledge", 0, 0, 0x40000000),
    (7, "after AI_LEN of OUT3 (queued behind OUT2)", 0, 0, 0xC0000000),
    (8, "after the not-full wait (OUT2 done, OUT3 promoted)", 4, 4, 0x40000000),
    (9, "after the AI_STATUS acknowledge", 0, 0, 0x40000000),
    (10, "after the idle wait (OUT3 done, completion into idle)", 0, 0, 0x00000000),
)


class ModelError(Exception):
    """An input or a derived state outside the contract the model restates."""


# ---- MODEL BEGIN ------------------------------------------------------------------------------

MASK16 = 0xFFFF
MASK32 = 0xFFFFFFFF
MASK48 = (1 << 48) - 1
HI48 = MASK48 ^ MASK32
ALPHA = 0xE076          # filter coefficient, 0.16 fixed point
ONE_M_ALPHA = 0x1F8A    # 1 - alpha; ALPHA + ONE_M_ALPHA == 0x10000
POS_FRAC_BITS = 12
FLAG_16BIT = 1 << 2
FLAG_STEREO = 1 << 3
MAX_CHANNELS = 32
LANES = 8
FRAMES_PER_CALL = 32
GROUP_FRAMES = 8
SMALL_CORE_MAX = 8
OUTPUT_AREA_BYTES = 128
RDRAM_MODEL_BYTES = 0x00200000


# -- authored inputs ----------------------------------------------------------------------------

def _eval(expr, values, where):
    total = 0
    for term in expr.split("+"):
        token = term.strip()
        if re.fullmatch(r"-?(0x[0-9A-Fa-f]+|0|[1-9][0-9]*)", token):
            total += int(token, 0)
        elif token in values:
            total += values[token]
        else:
            raise ModelError("%s: cannot evaluate %r" % (where, token))
    return total


def parse_layout(text=None):
    """Parse qmix_layout.inc: only comment lines and '.equ NAME, VALUE' lines are allowed."""
    if text is None:
        with open(LAYOUT_PATH, encoding="utf-8") as handle:
            text = handle.read()
    values = {}
    for number, line in enumerate(text.splitlines(), 1):
        stripped = line.strip()
        if not stripped or stripped.startswith("#"):
            continue
        match = re.fullmatch(r"\.equ\s+([A-Z][A-Z0-9_]*),\s*(.+)", stripped)
        if not match:
            raise ModelError("layout line %d is not '.equ NAME, VALUE'" % number)
        name, expr = match.groups()
        if name in values:
            raise ModelError("layout name %s is defined twice" % name)
        values[name] = _eval(expr, values, "layout line %d" % number)
    return values


def parse_waves(text=None, wrong_sample=False):
    """Parse qmix_waves.inc into {label: (kind, [values])}.

    kind is "hword" (signed 16-bit as read by the mixer is applied later) or "byte". The single
    conditional block takes its .ifdef branch only when wrong_sample is True (the control ROM)."""
    if text is None:
        with open(WAVES_PATH, encoding="utf-8") as handle:
            text = handle.read()
    labels = {}
    order = []
    current = None
    stack = []
    for number, line in enumerate(text.splitlines(), 1):
        stripped = re.sub(r"/\*.*?\*/", "", line.split("#", 1)[0]).strip()
        if not stripped:
            continue
        if stripped.startswith(".ifdef"):
            symbol = stripped.split()[1]
            if symbol != "QMIX_WRONG_SAMPLE":
                raise ModelError("waves line %d: unknown symbol %s" % (number, symbol))
            stack.append(bool(wrong_sample))
            continue
        if stripped == ".else":
            if not stack:
                raise ModelError("waves line %d: .else without .ifdef" % number)
            stack[-1] = not stack[-1]
            continue
        if stripped == ".endif":
            if not stack:
                raise ModelError("waves line %d: .endif without .ifdef" % number)
            stack.pop()
            continue
        if not all(stack):
            continue
        if re.fullmatch(r"[a-z_][a-z0-9_]*:", stripped):
            current = stripped[:-1]
            if current in labels:
                raise ModelError("waves label %s is defined twice" % current)
            labels[current] = [None, []]
            order.append(current)
            continue
        if stripped == ".balign 8":
            continue
        match = re.fullmatch(r"\.(hword|byte)\s+(.+)", stripped)
        if not match or current is None:
            raise ModelError("waves line %d is not understood" % number)
        kind, body = match.groups()
        if labels[current][0] not in (None, kind):
            raise ModelError("waves label %s mixes .hword and .byte" % current)
        labels[current][0] = kind
        for item in body.split(","):
            value = int(item.strip(), 0)
            if kind == "hword" and not -0x8000 <= value <= 0xFFFF:
                raise ModelError("waves line %d: halfword out of range" % number)
            if kind == "byte" and not 0 <= value <= 0xFF:
                raise ModelError("waves line %d: byte out of range" % number)
            labels[current][1].append(value)
    if stack:
        raise ModelError("waves: unterminated .ifdef")
    return {name: (labels[name][0], labels[name][1]) for name in order}


def _hword_bytes(values):
    return b"".join((v & MASK16).to_bytes(2, "big") for v in values)


class Inputs:
    """The authored inputs as one object (layout values, tables, waveforms, commands)."""

    def __init__(self, layout, waves):
        self.layout = layout
        self.waves = waves
        L = layout
        self.global_volume = L["MX_GLOBAL_VOLUME"]
        self.vol_l = [v & MASK16 for v in waves["mx_volumes_l"][1]]
        self.vol_r = [v & MASK16 for v in waves["mx_volumes_r"][1]]
        self.xvol_l = [s16(v) for v in waves["mx_xvol_l"][1]]
        self.xvol_r = [s16(v) for v in waves["mx_xvol_r"][1]]
        for table in (self.vol_l, self.vol_r, self.xvol_l, self.xvol_r):
            if len(table) != MAX_CHANNELS:
                raise ModelError("a volume table does not hold 32 entries")
        self.channels = []
        for c in range(L["MX_WAVE_COUNT"]):
            kind, values = waves["mx_wave%d" % c]
            data = _hword_bytes(values) if kind == "hword" else bytes(values)
            self.channels.append({
                "index": c,
                "kind": kind,
                "data": data,
                "wave": L["MX_CH%d_WAVE" % c],
                "bytes": L["MX_CH%d_BYTES" % c],
                "flags": L["MX_CH%d_FLAGS" % c],
                "step": L["MX_CH%d_STEP" % c],
                "len": L["MX_CH%d_LEN" % c],
            })
        self.settings = [
            ("S1", L["MX_PHYS_S1"], L["MX_S1_RECORDS"]),
            ("S2", L["MX_PHYS_S2"], L["MX_S2_RECORDS"]),
            ("S2U", L["MX_PHYS_S2U"], L["MX_S2U_RECORDS"]),
            ("S3", L["MX_PHYS_S3"], L["MX_S3_RECORDS"]),
        ]
        if L["MX_CMD_COUNT"] != len(COMMAND_NAMES):
            raise ModelError("the layout does not list five commands")
        self.commands = []
        for k, name in enumerate(COMMAND_NAMES):
            self.commands.append({
                "order": k,
                "name": name,
                "w0": L["MX_CMD%d_W0" % k],
                "w1": L["MX_CMD%d_W1" % k],
                "out": L["MX_CMD%d_OUT" % k],
                "settings": L["MX_CMD%d_SETTINGS" % k],
            })


def load_inputs(wrong_sample=False):
    return Inputs(parse_layout(), parse_waves(wrong_sample=wrong_sample))


# -- lane arithmetic (docs/spec/rsp-instructions.md rows, restated) -------------------------------

def s16(value):
    value &= MASK16
    return value - 0x10000 if value & 0x8000 else value


def s32(value):
    value &= MASK32
    return value - (1 << 32) if value & 0x80000000 else value


def sx48(value):
    value &= MASK48
    return value - (1 << 48) if value & (1 << 47) else value


def clamp16(value):
    if value < -0x8000:
        return -0x8000
    if value > 0x7FFF:
        return 0x7FFF
    return value


def lane_small(sample, xvol):
    """One channel in one lane (VMULF): signed clamp of (2 * s * x + 0x8000) >> 16."""
    return clamp16((2 * sample * xvol + 0x8000) >> 16)


def lane_large(samples, xvols):
    """Up to four channels in one lane (VMULF then VMACF, bit-0 alignment): joint rounding."""
    return clamp16((2 * sum(s * x for s, x in zip(samples, xvols)) + 0x8000) >> 16)


def fold(lanes):
    """VADDC fold with the q1, h2 and e4 selectors: unsigned 16-bit sum, wrapping."""
    return s16(sum(lanes) & MASK16)


def filter_step(xvol, chvol):
    """VMUDM by alpha then VMADM by 1 - alpha, for non-negative inputs below 2^15."""
    return clamp16((xvol * ALPHA + chvol * ONE_M_ALPHA) >> 16)


def chvol_of(volume, global_volume):
    """VMUDL of the channel volume by the global volume, both unsigned: (v * g) >> 16."""
    product = (volume & MASK16) * (global_volume & MASK16)
    if product >= 1 << 31:
        raise ModelError("volume * global volume is not below 2^31")
    return product >> 16


def sample16(hword):
    return s16(hword)


def sample8(byte):
    """An 8-bit sample lands in the high byte of a halfword whose low byte is zero."""
    return s16((byte & 0xFF) << 8)


def sample_index(pos, is16):
    """Positions are byte offsets with 12 fraction bits: 16-bit index pos >> 13, 8-bit pos >> 12."""
    return pos >> (POS_FRAC_BITS + 1) if is16 else pos >> POS_FRAC_BITS


class Lane:
    """One lane's 48-bit accumulator under a stated policy for ACC47..32 and a VMACF alignment.

    policy "preserve": VMUDL, VMUDM and VMADM replace or add into ACC31..0 and keep ACC47..32,
    as the ledger rows say. policy "sign-extend": the same operations act on the whole sign-extended
    48-bit value. align "bit16": VMACF adds product[30:0] || 0 to ACC47..16 modulo 2^32 and keeps
    ACC15..0 (the ledger row). align "bit0": VMACF adds 2 * product to the 48-bit value."""

    def __init__(self, policy, align):
        if policy not in POLICIES or align not in ALIGNMENTS:
            raise ModelError("unknown accumulator policy or alignment")
        self.policy = policy
        self.align = align
        self.acc = 0

    def _low(self, low32):
        if self.policy == "preserve":
            self.acc = (self.acc & HI48) | (low32 & MASK32)
        else:
            self.acc = s32(low32) & MASK48

    def vmulf(self, s, t):
        self.acc = (2 * s16(s) * s16(t) + 0x8000) & MASK48
        return clamp16(sx48(self.acc) >> 16)

    def vmacf(self, s, t):
        product = s16(s) * s16(t)
        if self.align == "bit0":
            self.acc = (self.acc + 2 * product) & MASK48
        else:
            high = ((self.acc >> 16) + ((product << 1) & MASK32)) & MASK32
            self.acc = (high << 16) | (self.acc & MASK16)
        return clamp16(sx48(self.acc) >> 16)

    def vmudl(self, s, t):
        product = (s & MASK16) * (t & MASK16)
        low32 = (0xFFFF0000 if product & 0x80000000 else 0) | ((product >> 16) & MASK16)
        self._low(low32)
        return clamp16(sx48(self.acc))

    def vmudm(self, s, t):
        product = s16(s) * (t & MASK16)
        if self.policy == "preserve":
            self.acc = (self.acc & HI48) | (product & MASK32)
        else:
            self.acc = product & MASK48
        return clamp16(sx48(self.acc) >> 16)

    def vmadm(self, s, t):
        product = s16(s) * (t & MASK16)
        if self.policy == "preserve":
            low = ((self.acc & MASK32) + (product & MASK32)) & MASK32
            self.acc = (self.acc & HI48) | low
        else:
            self.acc = (self.acc + product) & MASK48
        return clamp16(sx48(self.acc) >> 16)


# -- RDRAM as the guest leaves it before the first command ---------------------------------------

class Memory:
    """Model RDRAM with a defined-byte mask: the mixer may read only bytes the guest authored."""

    def __init__(self):
        self.data = bytearray(RDRAM_MODEL_BYTES)
        self.defined = bytearray(RDRAM_MODEL_BYTES)

    def _range(self, addr, count):
        if addr < 0 or count < 0 or addr + count > RDRAM_MODEL_BYTES:
            raise ModelError("RDRAM range 0x%x+%d is outside the model" % (addr, count))

    def write(self, addr, data):
        self._range(addr, len(data))
        self.data[addr:addr + len(data)] = data
        self.defined[addr:addr + len(data)] = b"\x01" * len(data)

    def read(self, addr, count):
        self._range(addr, count)
        if self.defined[addr:addr + count].count(1) != count:
            raise ModelError("read of an RDRAM byte the guest never wrote near 0x%x" % addr)
        return bytes(self.data[addr:addr + count])

    def u32(self, addr):
        return int.from_bytes(self.read(addr, 4), "big")


def settings_block(inputs, records):
    L = inputs.layout
    block = bytearray(L["MX_SETTINGS_BYTES"])
    block[0:64] = _hword_bytes(inputs.vol_l)
    block[64:128] = _hword_bytes(inputs.vol_r)
    for c in range(records):
        ch = inputs.channels[c]
        offset = L["MX_RECORDS_OFFSET"] + L["MX_RECORD_BYTES"] * c
        words = (0, ch["step"], ch["len"], 0, ch["wave"], ch["flags"])
        block[offset:offset + 24] = b"".join(w.to_bytes(4, "big") for w in words)
    return bytes(block)


def guest_memory(inputs):
    """The RDRAM bytes the guest writes before the first command (cases document, guest steps)."""
    L = inputs.layout
    mem = Memory()
    for ch in inputs.channels:
        base = L["MX_PHYS_WAVES"] + ch["index"] * L["MX_WAVE_STRIDE"]
        mem.write(base, bytes(L["MX_WAVE_STRIDE"]))
        mem.write(base, ch["data"])
    for _, addr, records in inputs.settings:
        mem.write(addr, settings_block(inputs, records))
    fill = L["MX_OUT_FILL"].to_bytes(4, "big") * (L["MX_OUT_REGION_BYTES"] // 4)
    for name in ("MX_PHYS_OUT0", "MX_PHYS_OUT1", "MX_PHYS_OUT2", "MX_PHYS_OUT3", "MX_PHYS_OUTU_REGION"):
        mem.write(L[name], fill)
    mem.write(L["MX_PHYS_OUTU"] - 4, L["MX_NEIGHBOR_BEFORE"].to_bytes(4, "big"))
    mem.write(L["MX_PHYS_OUTU"] + L["MX_BUF_BYTES"], L["MX_NEIGHBOR_AFTER"].to_bytes(4, "big"))
    return mem


# -- the mixer command ---------------------------------------------------------------------------

class Report:
    """Rule observations collected during a render (empty lists mean every rule held)."""

    def __init__(self):
        self.sign_violations = []     # (command, frame, channel, sample)
        self.filter_mismatches = []   # (command, group end frame, side, channel, state, chvol)
        self.group_ends = []          # (command, frame)


class Rsp:
    """The state that persists across commands: lane accumulators, DMEM filter state, DMEM output area."""

    def __init__(self, inputs, policy, align):
        self.lanes = [Lane(policy, align) for _ in range(LANES)]
        self.xvol_l = list(inputs.xvol_l)   # patched into the overlay data copy by the guest
        self.xvol_r = list(inputs.xvol_r)
        self.outarea = [None] * OUTPUT_AREA_BYTES


def dma_shape(raw_length):
    return ((raw_length & 0x0FFF) | 7) + 1


def update_and_fetch(mem, records, channel_count, frames, window_bytes):
    """Point-sample every configured channel for one call (the resampling description).

    The end of the waveform is tested at the start of the call and each time the position leaves
    the current sample window (a 64-byte RDRAM window fetched from the position aligned down to 8
    bytes); between those tests the window is read as it is (the authored zero overread)."""
    buffer = [[0] * MAX_CHANNELS for _ in range(frames)]
    window_end = window_bytes << POS_FRAC_BITS
    for c in range(channel_count):
        pos, step, length, loop, addr, flags = records[c]
        if addr == 0:
            continue
        if flags & FLAG_STEREO:
            raise ModelError("stereo-flag waveforms are excluded from the named set")
        is16 = bool(flags & FLAG_16BIT)
        ticks = frames
        frame = 0
        while True:
            ended = False
            while not pos < length:
                if loop == 0:
                    ended = True
                    break
                pos = (pos - loop) & MASK32
            if ended:
                break
            byte_offset = pos >> POS_FRAC_BITS
            rdram = (addr + byte_offset) & MASK32
            window = mem.read(rdram & 0x00FFFFF8, window_bytes)
            lead = rdram & 7
            rebase = ((byte_offset - lead) << POS_FRAC_BITS) & MASK32
            local = (pos - rebase) & MASK32
            while ticks > 0 and s32(local) < window_end:
                index = local >> POS_FRAC_BITS
                if is16:
                    index &= ~1
                    value = s16((window[index] << 8) | window[index + 1])
                else:
                    value = sample8(window[index])
                buffer[frame][c] = value
                frame += 1
                local = (local + step) & MASK32
                ticks -= 1
            pos = (local + rebase) & MASK32
            if ticks <= 0:
                break
        records[c][0] = pos
    return buffer


def mixer_call(rsp, name, buffer, frames, channel_count, outptr, xl, xr, chl, chr_, report, frame_base):
    """Volume, pan, lane fold and the one-tap filter after every group of up to 8 frames."""
    vectors = 1 if channel_count <= SMALL_CORE_MAX else MAX_CHANNELS // LANES
    frame = 0
    remaining = frames
    while True:
        count = remaining if remaining < GROUP_FRAMES else GROUP_FRAMES
        for _ in range(count):
            samples = buffer[frame]
            out = []
            for xs in (xl, xr):
                lanes = []
                for lane in range(LANES):
                    acc = rsp.lanes[lane]
                    value = acc.vmulf(samples[lane], xs[lane])
                    for v in range(1, vectors):
                        value = acc.vmacf(samples[lane + LANES * v], xs[lane + LANES * v])
                    lanes.append(value)
                out.append(fold(lanes))
            at = outptr + 4 * frame
            rsp.outarea[at:at + 4] = list((out[0] & MASK16).to_bytes(2, "big") + (out[1] & MASK16).to_bytes(2, "big"))
            frame += 1
        last = frame - 1
        report.group_ends.append((name, frame_base + last))
        for c in range(channel_count):
            if chr_[c] != 0 and buffer[last][c] < 0:
                report.sign_violations.append((name, frame_base + last, c, buffer[last][c]))
        for xs, ch, side in ((xl, chl, "left"), (xr, chr_, "right")):
            for v in range(vectors):
                for lane in range(LANES):
                    c = lane + LANES * v
                    acc = rsp.lanes[lane]
                    acc.vmudm(xs[c], ALPHA)
                    xs[c] = acc.vmadm(ch[c], ONE_M_ALPHA)
                    if xs[c] != ch[c]:
                        report.filter_mismatches.append((name, frame_base + last, side, c, xs[c], ch[c]))
        remaining -= GROUP_FRAMES
        if remaining <= 0:
            return


def run_command(inputs, rsp, mem, command, report):
    """One mixer command: settings in, setup, calls of at most 32 frames, filter state, settings out."""
    L = inputs.layout
    name = command["name"]
    global_volume = command["w0"] & MASK16
    frames = (command["w1"] >> 16) & MASK16
    channel_count = command["w1"] & MASK16
    settings = command["settings"]
    block = bytearray(mem.read(settings, L["MX_SETTINGS_BYTES"]))
    vol_l = [int.from_bytes(block[2 * c:2 * c + 2], "big") for c in range(MAX_CHANNELS)]
    vol_r = [int.from_bytes(block[64 + 2 * c:66 + 2 * c], "big") for c in range(MAX_CHANNELS)]
    records = []
    for c in range(MAX_CHANNELS):
        offset = L["MX_RECORDS_OFFSET"] + L["MX_RECORD_BYTES"] * c
        records.append([int.from_bytes(block[offset + 4 * i:offset + 4 * i + 4], "big") for i in range(6)])
    chl = [0] * MAX_CHANNELS
    chr_ = [0] * MAX_CHANNELS
    for v in range(MAX_CHANNELS // LANES):
        for vols, out in ((vol_l, chl), (vol_r, chr_)):
            for lane in range(LANES):
                c = lane + LANES * v
                out[c] = rsp.lanes[lane].vmudl(vols[c], global_volume)
    xl = list(rsp.xvol_l)
    xr = list(rsp.xvol_r)
    left = frames
    out_ptr = command["out"]
    frame_base = 0
    while left > 0:
        unaligned = 1 if out_ptr & 7 else 0
        count = FRAMES_PER_CALL - unaligned
        if not left > count:
            count = left
        outptr = 0
        if unaligned:
            rsp.outarea[0:8] = list(mem.read(out_ptr & 0x00FFFFF8, 8))
            outptr = 4
        left -= count
        buffer = update_and_fetch(mem, records, channel_count, count, L["MX_SAMPLE_WINDOW"])
        mixer_call(rsp, name, buffer, count, channel_count, outptr, xl, xr, chl, chr_, report, frame_base)
        length = count * 4
        size = dma_shape(length - 1)
        if size > OUTPUT_AREA_BYTES or None in rsp.outarea[0:size]:
            raise ModelError("%s: output DMA would carry an undefined DMEM byte" % name)
        mem.write(out_ptr & 0x00FFFFF8, bytes(rsp.outarea[0:size]))
        out_ptr += length
        frame_base += count
    rsp.xvol_l = xl
    rsp.xvol_r = xr
    for c in range(MAX_CHANNELS):
        offset = L["MX_RECORDS_OFFSET"] + L["MX_RECORD_BYTES"] * c
        block[offset:offset + 24] = b"".join((w & MASK32).to_bytes(4, "big") for w in records[c])
    mem.write(settings, bytes(block))
    return {"chvol_l": chl, "chvol_r": chr_, "frames": frames, "channels": channel_count}


class Run:
    def __init__(self, inputs, mem, rsp, report, positions, setups):
        self.inputs = inputs
        self.mem = mem
        self.rsp = rsp
        self.report = report
        self.positions = positions
        self.setups = setups

    def output(self, name):
        command = self.inputs.commands[COMMAND_NAMES.index(name)]
        return self.mem.read(command["out"], self.inputs.layout["MX_BUF_BYTES"])

    def fingerprint(self):
        parts = [self.output(name) for name in COMMAND_NAMES]
        L = self.inputs.layout
        parts.append(self.mem.read(L["MX_PHYS_OUTU"] - 4, 4))
        parts.append(self.mem.read(L["MX_PHYS_OUTU"] + L["MX_BUF_BYTES"], 4))
        parts.append(repr(self.positions).encode())
        parts.append(repr((self.rsp.xvol_l, self.rsp.xvol_r)).encode())
        return b"".join(parts)


def run_sequence(inputs, policy=CANONICAL[0], align=CANONICAL[1]):
    """The five commands in guest order on one model RSP (state carried between commands)."""
    L = inputs.layout
    mem = guest_memory(inputs)
    rsp = Rsp(inputs, policy, align)
    report = Report()
    positions = {}
    setups = {}
    for command in inputs.commands:
        setups[command["name"]] = run_command(inputs, rsp, mem, command, report)
        base = command["settings"] + L["MX_RECORDS_OFFSET"]
        positions[command["name"]] = [
            mem.u32(base + L["MX_RECORD_BYTES"] * c) for c in range(COMMAND_CHANNELS[command["name"]])
        ]
    return Run(inputs, mem, rsp, report, positions, setups)


# -- rules of the authored set --------------------------------------------------------------------

def check_inputs(inputs):
    """Schedule, layout and safe-input rules of the cases document; returns a list of failures."""
    L = inputs.layout
    bad = []

    def need(condition, text):
        if not condition:
            bad.append(text)

    g = inputs.global_volume
    for c in range(MAX_CHANNELS):
        for side, vol, x in (("left", inputs.vol_l[c], inputs.xvol_l[c]), ("right", inputs.vol_r[c], inputs.xvol_r[c])):
            need(vol * g < 1 << 31, "channel %d %s volume * global is not below 2^31" % (c, side))
            if vol * g < 1 << 31:
                need(chvol_of(vol, g) == x, "channel %d %s patched filter state differs from the effective volume" % (c, side))
                need(chvol_of(vol, g) <= 0x7FFE, "channel %d %s effective volume is above 0x7FFE" % (c, side))
    for ch in inputs.channels:
        c = ch["index"]
        is16 = ch["flags"] == L["MX_FLAGS16"]
        need(ch["flags"] in (L["MX_FLAGS16"], L["MX_FLAGS8"]), "channel %d flags are not mono 8 or 16 bit" % c)
        need(ch["kind"] == ("hword" if is16 else "byte"), "channel %d data kind differs from its flags" % c)
        need(ch["wave"] == L["MX_PHYS_WAVES"] + c * L["MX_WAVE_STRIDE"], "channel %d waveform address" % c)
        need(ch["wave"] % 8 == 0, "channel %d waveform is not 8-aligned" % c)
        need(len(ch["data"]) == ch["bytes"], "channel %d byte count differs from its data" % c)
        need(ch["bytes"] % 4 == 0, "channel %d byte count is not a word multiple" % c)
        need(ch["bytes"] + L["MX_SAMPLE_WINDOW"] <= L["MX_WAVE_STRIDE"], "channel %d lacks 64 zero bytes after it" % c)
        need(ch["len"] == ch["bytes"] << POS_FRAC_BITS, "channel %d length is not its byte count << 12" % c)
        need(ch["step"] == (L["MX_STEP16"] if is16 else L["MX_STEP8"]), "channel %d step is not 1.0 in its unit" % c)
    for command in inputs.commands:
        name = command["name"]
        need(command["w0"] == L["MX_CMD_MIX_BASE"] | g, "%s word 0" % name)
        need(command["w1"] == (L["MX_FRAMES"] << 16) | COMMAND_CHANNELS[name], "%s word 1" % name)
        need(command["settings"] % 8 == 0, "%s settings block is not 8-aligned" % name)
        want_mod = 4 if name == "A2U" else 0
        need(command["out"] % 8 == want_mod, "%s output alignment" % name)
    need(L["MX_CMD4_OUT"] == L["MX_PHYS_OUTU"], "the unaligned command does not write OUTU")
    need(L["MX_BUF_BYTES"] == 4 * L["MX_FRAMES"], "a buffer is not 40 stereo frames")
    need(L["MX_BUF_BYTES"] % 8 == 0, "the AI length is not a multiple of 8")
    need(L["MX_FRAMES"] > FRAMES_PER_CALL, "the render does not cross one 32-frame call")
    d, b = L["MX_DACRATE"], L["MX_BITRATE"]
    need(b != 0 and d + 1 >= 66 * (b + 1), "the AI rate pair breaks DACRATE + 1 >= 66 * (BITRATE + 1)")
    need(L["MX_FRAMES"] * L["MX_TICKS_PER_SECOND"] * (d + 1) >= 4 * L["MX_CMD_BUDGET_TICKS"] * L["MX_AI_CLOCK_HZ"],
         "one buffer does not play for four times the authored command budget")
    for k in range(4):
        addr = L["MX_CMD%d_OUT" % k]
        need(((addr + L["MX_BUF_BYTES"]) & 0x3FFF) != 0x2000, "OUT%d meets the 8 KiB carry condition" % k)
    need(L["MX_OVL_HEADER_W3"] == (L["MX_OVL_TEXT_LEN_M1"] << 16) | L["MX_OVL_CMD_BASE"], "header word +12")
    need(L["MX_OVL_DATA_TOP"] == L["MX_OVL_DATA_BYTES"] // 16 - 1, "overlay table top byte")
    need(L["MX_OVL_TEXT_LEN_M1"] == L["MX_OVL_TEXT_BYTES"] - 1, "text length minus one")
    need(L["MX_OVL_TEXT_BYTES"] % 8 == 0, "overlay text is not a DMA multiple of 8")
    need(L["MX_OVL_DATA_WORDS"] * 4 == L["MX_OVL_DATA_BYTES"], "overlay data word count")
    need(L["MX_OVL_TEXT_WORDS"] * 4 == L["MX_OVL_TEXT_BYTES"], "overlay text word count")
    need(L["MX_DMEM_XVOL_L"] - L["MX_DMEM_OVL_DATA"] == L["MX_XVOL_OFFSET"], "filter state offset")
    need(L["MX_DMEM_XVOL_R"] - L["MX_DMEM_XVOL_L"] == MAX_CHANNELS * 2, "right filter state offset")
    need(L["MX_XVOL_OFFSET"] + L["MX_XVOL_BYTES"] <= L["MX_OVL_DATA_BYTES"], "filter state inside the data")
    need(L["MX_DMEM_SETTINGS_END"] - L["MX_DMEM_SETTINGS"] == L["MX_SETTINGS_BYTES"], "settings size")
    need(L["MX_RECORDS_OFFSET"] + MAX_CHANNELS * L["MX_RECORD_BYTES"] == L["MX_SETTINGS_BYTES"], "record layout")
    regions = [(L["MX_PHYS_WAVES"], L["MX_WAVE_COUNT"] * L["MX_WAVE_STRIDE"], "waves")]
    regions += [(addr, L["MX_SETTINGS_BYTES"], name) for name, addr, _ in inputs.settings]
    for name in ("MX_PHYS_OUT0", "MX_PHYS_OUT1", "MX_PHYS_OUT2", "MX_PHYS_OUT3", "MX_PHYS_OUTU_REGION"):
        regions.append((L[name], L["MX_OUT_REGION_BYTES"], name))
    regions += [(L["MX_PHYS_OVL_DATA"], L["MX_OVL_DATA_BYTES"], "overlay data"),
                (L["MX_PHYS_OVL_TEXT"], L["MX_OVL_TEXT_BYTES"], "overlay text"),
                (L["MX_PHYS_XVOL_SAVE"], L["MX_XVOL_BYTES"], "saved-state scratch")]
    regions.sort()
    for (a0, n0, t0), (a1, _, t1) in zip(regions, regions[1:]):
        need(a0 + n0 <= a1, "regions %s and %s overlap" % (t0, t1))
    need(L["MX_PHYS_OUTU"] - 4 >= L["MX_PHYS_OUTU_REGION"], "OUTU neighbor before is outside its region")
    need(L["MX_PHYS_OUTU"] + L["MX_BUF_BYTES"] + 4 <= L["MX_PHYS_OUTU_REGION"] + L["MX_OUT_REGION_BYTES"],
         "OUTU neighbor after is outside its region")
    return bad


def hand_positions(inputs):
    """Positions after each command: start + 40 * step (step 1.0, no loop, no end reached)."""
    frames = inputs.layout["MX_FRAMES"]
    want = {}
    for name in COMMAND_NAMES:
        starts = 2 if name == "A2B" else 1
        want[name] = [starts * frames * inputs.channels[c]["step"] for c in range(COMMAND_CHANNELS[name])]
    return want

# ---- MODEL END --------------------------------------------------------------------------------


# -- expected document ----------------------------------------------------------------------------

def _hex(data):
    return data.hex()


def _addr(value):
    return "0x%08X" % value


def expected(inputs=None):
    if inputs is None:
        inputs = load_inputs()
    L = inputs.layout
    run = run_sequence(inputs, *CANONICAL)
    hand_pos = hand_positions(inputs)
    commands = []
    for command in inputs.commands:
        name = command["name"]
        data = run.output(name)
        frames = []
        for k in range(L["MX_FRAMES"]):
            left = data[4 * k:4 * k + 2].hex()
            right = data[4 * k + 2:4 * k + 4].hex()
            row = {"frame": k, "left": left, "right": right, "basis": "model"}
            if (name, k) in HAND_FRAMES:
                row["basis"] = "hand-derived"
                row["anchor"] = HAND_FRAMES[(name, k)][2]
            frames.append(row)
        positions = [
            {"channel": c, "value": "0x%08X" % value, "basis": "hand-derived"}
            for c, value in enumerate(hand_pos[name])
        ]
        calls = [31, 9] if name == "A2U" else [32, 8]
        commands.append({
            "order": command["order"],
            "name": name,
            "set": COMMAND_SETS[name],
            "settings": SETTINGS_NAMES[name],
            "settings_addr": _addr(command["settings"]),
            "output": OUTPUT_NAMES[name],
            "output_addr": _addr(command["out"]),
            "channels": COMMAND_CHANNELS[name],
            "core": "small" if COMMAND_CHANNELS[name] <= SMALL_CORE_MAX else "large",
            "calls": calls,
            "words": [_addr(command["w0"]), _addr(command["w1"]), _addr(command["out"]), _addr(command["settings"])],
            "frames": frames,
            "positions_after": positions,
        })
    outu = L["MX_PHYS_OUTU"]
    neighbors = [
        {"name": "before", "addr": _addr(outu - 4), "hex": _hex(run.mem.read(outu - 4, 4)), "basis": "hand-derived",
         "why": "the authored neighbor word, preserved by the unaligned first call"},
        {"name": "after", "addr": _addr(outu + L["MX_BUF_BYTES"]), "hex": _hex(run.mem.read(outu + L["MX_BUF_BYTES"], 4)),
         "basis": "model", "why": "overwritten by the second call: 9 frames are 36 bytes, the DMA moves 40"},
    ]
    filter_rows = [
        {"side": "left", "dmem": "0x%03X" % L["MX_DMEM_XVOL_L"], "hex": _hword_bytes(run.rsp.xvol_l).hex(), "basis": "hand-derived"},
        {"side": "right", "dmem": "0x%03X" % L["MX_DMEM_XVOL_R"], "hex": _hword_bytes(run.rsp.xvol_r).hex(), "basis": "hand-derived"},
    ]
    meta = []
    packets = []
    for order, name in enumerate(PLAYED):
        command = inputs.commands[COMMAND_NAMES.index(name)]
        meta.append({
            "order": order, "buffer": OUTPUT_NAMES[name], "addr": _addr(command["out"]),
            "byte_length": L["MX_BUF_BYTES"], "frames": L["MX_BUF_BYTES"] // 4, "channels": 2,
            "bits_per_sample": 16, "encoding": "s16be", "rate_numerator": L["MX_AI_CLOCK_HZ"],
            "rate_denominator": L["MX_DACRATE"] + 1, "basis": "hand-derived",
        })
        packets.append({
            "order": order, "buffer": OUTPUT_NAMES[name], "source": "the RDRAM output of command %s" % name,
            "hex": _hex(run.output(name)), "basis": "model",
        })
    observations = [
        {"index": i, "point": point, "mi_ai_si_v3": v3, "mi_ai_legacy": legacy,
         "ai_status": "0x%08X" % status, "basis": "hand-derived"}
        for i, point, v3, legacy, status in MI_AI_ROWS
    ]
    return {
        "schema": SCHEMA,
        "claim": CLAIM,
        "note": "Every row carries basis hand-derived (arithmetic in docs/spec/audio-mixer-cases.md) or model "
                "(fixtures/qmix/qmix_model.py). No value comes from an emulator run; tick fields are not expectations.",
        "frames_per_command": L["MX_FRAMES"],
        "global_volume": "0x%04X" % L["MX_GLOBAL_VOLUME"],
        "commands": commands,
        "outu_neighbors": neighbors,
        "filter_state_after_last_command": filter_rows,
        "packet_metadata": meta,
        "packet_bytes": packets,
        "mi_ai_observations": observations,
    }


def _flat(value):
    return isinstance(value, dict) and all(not isinstance(v, (dict, list)) for v in value.values())


def _dump(value, indent=0):
    pad = " " * indent
    if isinstance(value, dict):
        items = ["%s %s: %s" % (pad, json.dumps(k), _dump(v, indent + 1)) for k, v in value.items()]
        return "{\n" + ",\n".join(items) + "\n" + pad + "}"
    if isinstance(value, list):
        if value and all(_flat(item) for item in value):
            return "[\n" + ",\n".join(pad + " " + json.dumps(item) for item in value) + "\n" + pad + "]"
        if all(not isinstance(item, (dict, list)) for item in value):
            return json.dumps(value)
        return "[\n" + ",\n".join(pad + " " + _dump(item, indent + 1) for item in value) + "\n" + pad + "]"
    return json.dumps(value)


def expected_text(inputs=None):
    return _dump(expected(inputs)) + "\n"


def rows(document):
    """Every flat dict inside a list of the expected document (the rows that carry a basis)."""
    found = []

    def walk(value):
        if isinstance(value, list):
            for item in value:
                if _flat(item):
                    found.append(item)
                else:
                    walk(item)
        elif isinstance(value, dict):
            for item in value.values():
                walk(item)

    walk(document)
    return found


# -- selftest -------------------------------------------------------------------------------------

def _eq(got, want, what):
    if got != want:
        raise AssertionError("%s: got %r want %r" % (what, got, want))


def anchor_cases():
    def segment_sizes():
        L = parse_layout()
        _eq(L["MX_KERNEL_TEXT_BYTES"], CITED_KERNEL_TEXT, "kernel text bytes")
        _eq(L["MX_KERNEL_DATA_BYTES"], CITED_KERNEL_DATA, "kernel data bytes")
        _eq(L["MX_MIXER_TEXT_BYTES"], CITED_MIXER_TEXT, "mixer text bytes")
        _eq(L["MX_MIXER_DATA_BYTES"], CITED_MIXER_DATA, "mixer data bytes")
        _eq(L["MX_MIXER_TEXT_BYTES"] - L["MX_KERNEL_TEXT_BYTES"], CITED_OVL_TEXT, "overlay text = 3360 - 648")
        _eq(L["MX_MIXER_DATA_BYTES"] - L["MX_KERNEL_DATA_BYTES"], CITED_OVL_DATA, "overlay data = 736 - 512")
        _eq(L["MX_OVL_TEXT_BYTES"], CITED_OVL_TEXT, "overlay text bytes")
        _eq(L["MX_OVL_DATA_BYTES"], CITED_OVL_DATA, "overlay data bytes")
        _eq(L["MX_IMEM_OVL_TEXT"], CITED_KERNEL_TEXT, "overlay text IMEM start = kernel text prefix")
        _eq(L["MX_DMEM_OVL_DATA"], CITED_KERNEL_DATA, "overlay data DMEM start = kernel data prefix")
        _eq(L["MX_IMEM_TEXT_END"], CITED_MIXER_TEXT, "mixer text end")
        _eq(L["MX_DMEM_DATA_END"], CITED_MIXER_DATA, "mixer data end")
        _eq(L["MX_OVL_TEXT_LEN_M1"], 2711, "text length minus one")
        _eq(L["MX_OVL_DATA_TOP"], 13, "table entry top byte")
        _eq(L["MX_TEXT_LEN_M1"], CITED_KERNEL_TEXT - 1, "kernel text DMA length")
        _eq(L["MX_DATA_LEN_M1"], CITED_KERNEL_DATA - 1, "kernel data DMA length")

    def h1():
        _eq(lane_small(0x2000, 0x3000), 0x0C00, "H1")
        _eq(lane_small(0x2000, 0x1000), 0x0400, "H1b")
        _eq(Lane("preserve", "bit16").vmulf(0x2000, 0x3000), 0x0C00, "H1 through the lane accumulator")

    def h2():
        _eq(lane_small(3, 0x4000), 2, "H2 (1.5 rounds up)")

    def h3():
        _eq(lane_small(-3, 0x4000), -1, "H3 (-1.5 rounds up toward zero)")

    def h4():
        _eq(lane_small(sample8(0x40), 0x3000), 0x1800, "H4")
        _eq(lane_small(sample8(0xC0), 0x3000), -0x1800, "H4 negative")

    def h5():
        _eq(lane_small(0x7FFF, 0x7FFE), 0x7FFD, "H5 lane")
        _eq(fold([0x7FFD, 0x7FFD]), -6, "H5 wrap, not saturation")

    def h6():
        x = 0
        ramp = []
        for _ in range(4):
            x = filter_step(x, 0x3000)
            ramp.append(x)
        _eq(tuple(ramp), H6_RAMP, "H6 ramp (model anchor only, no ramp row is claimed)")

    def h7():
        _eq(chvol_of(0x6000, 0x8000), 0x3000, "H7")
        _eq(chvol_of(0x2000, 0x8000), 0x1000, "H7b")

    def joint_rounding():
        _eq(lane_large([3, 3], [0x4000, 0x4000]), 3, "large core rounds a lane jointly")
        _eq(lane_small(3, 0x4000) + lane_small(3, 0x4000), 4, "per-channel rounding would give 4")

    def step_units():
        L = parse_layout()
        _eq(L["MX_STEP16"], 0x2000, "16-bit step 1.0")
        _eq(L["MX_STEP8"], 0x1000, "8-bit step 1.0")
        for k in range(80):
            _eq(sample_index(k * L["MX_STEP16"], True), k, "16-bit index after %d steps" % k)
            _eq(sample_index(k * L["MX_STEP8"], False), k, "8-bit index after %d steps" % k)
        _eq(sample_index(2 * 0x1000, True), 1, "0x1000 on a 16-bit channel is step 0.5")

    def inputs_and_schedule():
        bad = check_inputs(load_inputs())
        if bad:
            raise AssertionError("; ".join(bad))

    def safe_inputs():
        run = run_sequence(load_inputs(), *CANONICAL)
        if run.report.sign_violations:
            raise AssertionError("last-frame sign rule broken: %r" % run.report.sign_violations[:4])
        _eq(len(run.report.group_ends) > 0, True, "groups observed")

    def accumulator_policies():
        inputs = load_inputs()
        base = run_sequence(inputs, "preserve", "bit16").fingerprint()
        _eq(run_sequence(inputs, "sign-extend", "bit16").fingerprint() == base, True,
            "PCM equal under preserve and sign-extend for ACC47..32")

    def vmacf_alignments():
        inputs = load_inputs()
        for policy in POLICIES:
            a = run_sequence(inputs, policy, "bit16")
            b = run_sequence(inputs, policy, "bit0")
            _eq(a.output("A3") == b.output("A3"), True, "A3 PCM equal under VMACF bit 16 and bit 0 (%s)" % policy)
            _eq(a.fingerprint() == b.fingerprint(), True, "whole sequence equal under both alignments (%s)" % policy)

    def filter_fixed_point():
        run = run_sequence(load_inputs(), *CANONICAL)
        if run.report.filter_mismatches:
            raise AssertionError("filter left its fixed point: %r" % run.report.filter_mismatches[:4])
        ends = [frame for name, frame in run.report.group_ends if name == "A2U"]
        _eq(ends, [7, 15, 23, 30, 38, 39], "unaligned group ends (calls of 31 and 9)")
        ends = [frame for name, frame in run.report.group_ends if name == "A1"]
        _eq(ends, [7, 15, 23, 31, 39], "aligned group ends (calls of 32 and 8)")

    def hand_rows():
        inputs = load_inputs()
        run = run_sequence(inputs, *CANONICAL)
        for (name, k), (left, right, label) in sorted(HAND_FRAMES.items()):
            data = run.output(name)
            _eq((int.from_bytes(data[4 * k:4 * k + 2], "big"), int.from_bytes(data[4 * k + 2:4 * k + 4], "big")),
                (left, right), "hand row %s" % label)
        _eq(run.positions, hand_positions(inputs), "positions after each command")
        _eq(run.rsp.xvol_l, inputs.xvol_l, "left filter state after the last command")
        _eq(run.rsp.xvol_r, inputs.xvol_r, "right filter state after the last command")
        _eq(run.output("A2U"), run.output("A2"), "A2U equals A2 (same inputs, filter at its fixed point)")
        L = inputs.layout
        _eq(run.mem.read(L["MX_PHYS_OUTU"] - 4, 4), L["MX_NEIGHBOR_BEFORE"].to_bytes(4, "big"), "OUTU word before kept")
        _eq(run.mem.read(L["MX_PHYS_OUTU"] + L["MX_BUF_BYTES"], 4), run.output("A2U")[32:36],
            "OUTU word after carries frame 8 (36-byte call, 40-byte DMA)")

    def wrong_sample_differs():
        a = run_sequence(load_inputs(), *CANONICAL)
        b = run_sequence(load_inputs(wrong_sample=True), *CANONICAL)
        for name in ("A1", "A2", "A3", "A2U"):
            _eq(a.output(name) != b.output(name), True, "the wrong-sample control changes %s" % name)
        _eq(a.output("A2B") == b.output("A2B"), True, "A2B reads samples 40 to 79 only, so it is unchanged")

    return [
        ("segment-sizes", segment_sizes), ("H1", h1), ("H2", h2), ("H3", h3), ("H4", h4), ("H5", h5),
        ("H6", h6), ("H7", h7), ("joint-rounding", joint_rounding), ("step-units", step_units),
        ("inputs-and-schedule", inputs_and_schedule), ("safe-inputs", safe_inputs),
        ("accumulator-policies", accumulator_policies), ("vmacf-alignments", vmacf_alignments),
        ("filter-fixed-point", filter_fixed_point), ("hand-rows", hand_rows),
        ("wrong-sample-differs", wrong_sample_differs),
    ]


def full_cases():
    def expected_file():
        with open(EXPECTED_PATH, encoding="utf-8") as handle:
            text = handle.read()
        _eq(text == expected_text(), True, "qmix.expected.json equals the model output byte for byte")

    def basis_rows():
        with open(EXPECTED_PATH, encoding="utf-8") as handle:
            document = json.load(handle)
        found = rows(document)
        _eq(len(found) > 0, True, "rows present")
        for row in found:
            if row.get("basis") not in ("hand-derived", "model"):
                raise AssertionError("row without a hand-derived or model basis: %r" % row)

    def document_rows():
        with open(DOC_PATH, encoding="utf-8") as handle:
            doc = handle.read()
        _eq(CLAIM in doc, True, "claim wording on one line")
        for _, _, label in HAND_FRAMES.values():
            _eq(label in doc, True, "cases document lists hand row %s" % label)

    return [("expected-file", expected_file), ("basis-rows", basis_rows), ("document-rows", document_rows)]


def selftest(anchors_only):
    cases = anchor_cases() + ([] if anchors_only else full_cases())
    failed = 0
    for name, fn in cases:
        try:
            fn()
        except Exception as exc:  # every case reports, none stops the others
            failed += 1
            print("FAIL %s: %s: %s" % (name, type(exc).__name__, exc))
        else:
            print("ok   %s" % name)
    label = "qmix model selftest-anchors" if anchors_only else "qmix model selftest"
    if failed:
        print("%s FAIL (%d of %d cases)" % (label, failed, len(cases)))
        return 1
    print("%s PASS (%d cases)" % (label, len(cases)))
    return 0


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--selftest-anchors", action="store_true")
    group.add_argument("--selftest", action="store_true")
    group.add_argument("--emit", action="store_true")
    args = parser.parse_args(argv)
    if args.selftest_anchors:
        return selftest(True)
    if args.selftest:
        return selftest(False)
    sys.stdout.write(expected_text())
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
