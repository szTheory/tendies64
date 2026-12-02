#!/usr/bin/env python3
"""Expectation of the Phase 14 mixer resampling variants (AUD-04, plan 14-07).

The variant PCM of fixtures/qmix/qmix_variants.expected.json is derived by the base model
fixtures/qmix/qmix_model.py, imported UNCHANGED: its position logic (any step, the 64-byte sample
window, the end of the waveform and loop subtraction), the lane arithmetic, the fold, the filter and the
output DMA shape. This file adds only the variant inputs: it reads fixtures/qmix/qmix_variants.inc
(authored constants and waveforms) and, through the imported model, the base layout and volume table
(fixtures/qmix/qmix_layout.inc, fixtures/qmix/qmix_waves.inc). It imports only the Python standard
library and the base model, shares no code with the core, reads no ROM, record or emulator output and
writes nothing. Only --selftest also reads the committed variants expected file, the base expected file
(the base-bytes guard) and docs/spec/audio-mixer-variants.md.

Claim wording: unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest.
Nothing is claimed about libdragon software, games, audio quality, accuracy or hardware compatibility.

Labels: every row of the expected file carries basis "hand-derived" (written out as arithmetic in
docs/spec/audio-mixer-variants.md) or "model" (the imported base model). Values recorded from a run
are regression pins, live elsewhere and never enter this file.

Modes:
  --selftest   hand anchors per step value and at the loop wrap, the safe-input rules, both
               accumulator policies, the filter fixed point, the base-bytes guard (the base model
               still emits fixtures/qmix/qmix.expected.json byte for byte) and byte equality with the
               committed variants expected file; prints "qmix variants selftest PASS"
  --emit       print the variants expected JSON document (the committed file is this output)

The functions are importable (main guard) so the judge can reuse them unchanged.
"""

from __future__ import annotations

import argparse
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, HERE)
sys.dont_write_bytecode = True
import qmix_model as model  # noqa: E402  (imported unchanged)

VARIANTS_PATH = os.path.join(HERE, "qmix_variants.inc")
EXPECTED_PATH = os.path.join(HERE, "qmix_variants.expected.json")
DOC_PATH = os.path.join(REPO, "docs", "spec", "audio-mixer-variants.md")
SCHEMA = "t64.qmix-variants-expected.v1"
CLAIM = model.CLAIM

COMMAND_NAMES = ("V05", "V20", "V125", "VLP")
COMMAND_SETS = {
    "V05": "QMIX-V05, step 0.5",
    "V20": "QMIX-V20, step 2.0",
    "V125": "QMIX-V125, step 1.25",
    "VLP": "QMIX-VLP, looping waveforms",
}
SETTINGS_NAMES = {"V05": "S1", "V20": "S2", "V125": "S2U", "VLP": "S3"}
SETTINGS_KEYS = {"S1": "MX_PHYS_S1", "S2": "MX_PHYS_S2", "S2U": "MX_PHYS_S2U", "S3": "MX_PHYS_S3"}
OUTPUT_NAMES = {"V05": "OUT0", "V20": "OUT1", "V125": "OUT2", "VLP": "OUT3"}
OUTPUT_KEYS = {"OUT0": "MX_PHYS_OUT0", "OUT1": "MX_PHYS_OUT1", "OUT2": "MX_PHYS_OUT2", "OUT3": "MX_PHYS_OUT3"}
SLOTS = 2
LOOPED = ("VLP",)

# ---- hand anchors (literal; arithmetic in docs/spec/audio-mixer-variants.md) ------------------------

# Steps by command and slot (slot 0 16-bit, slot 1 8-bit), as named in research C2's units.
HAND_STEPS = {
    "V05": (0x1000, 0x0800),
    "V20": (0x4000, 0x2000),
    "V125": (0x2800, 0x1400),
    "VLP": (0x2000, 0x2000),
}
# Non-looping index rule: frame k reads sample floor(k * num / den) (the step as a ratio of samples).
HAND_RATIO = {"V05": (1, 2), "V20": (2, 1), "V125": (5, 4)}
# The first ten sample indices of every channel, written out by hand.
HAND_FIRST_INDICES = {
    ("V05", 0): (0, 0, 1, 1, 2, 2, 3, 3, 4, 4),
    ("V05", 1): (0, 0, 1, 1, 2, 2, 3, 3, 4, 4),
    ("V20", 0): (0, 2, 4, 6, 8, 10, 12, 14, 16, 18),
    ("V20", 1): (0, 2, 4, 6, 8, 10, 12, 14, 16, 18),
    ("V125", 0): (0, 1, 2, 3, 5, 6, 7, 8, 10, 11),
    ("V125", 1): (0, 1, 2, 3, 5, 6, 7, 8, 10, 11),
    ("VLP", 0): (0, 1, 2, 3, 4, 5, 6, 7, 8, 9),
    ("VLP", 1): (0, 2, 4, 6, 8, 10, 12, 14, 16, 18),
}
# Looping channels: (length in samples, loop length in samples, samples per frame); frame k reads
# n = k * per_frame when n < length, else length - loop + ((n - length) mod loop) (a seamless loop).
HAND_LOOP = {0: (12, 8, 1), 1: (20, 12, 2)}
# Looping sample indices of frames 10 to 19 and 30 to 39, written out by hand.
HAND_LOOP_INDICES = {
    0: {10: 10, 11: 11, 12: 4, 13: 5, 19: 11, 20: 4, 30: 6, 31: 7, 32: 8, 35: 11, 36: 4, 39: 7},
    1: {9: 18, 10: 8, 11: 10, 15: 18, 16: 8, 30: 12, 31: 14, 32: 16, 36: 12, 39: 18},
}
# The loop wrap at the start of the second call: (position after call 1, subtractions, position used).
HAND_WRAP = {0: (0x00040000, 3, 0x00010000), 1: (0x00040000, 4, 0x00010000)}
# Positions stored back after each command (slot 0, slot 1).
HAND_POSITIONS = {
    "V05": (0x00028000, 0x00014000),
    "V20": (0x000A0000, 0x00050000),
    "V125": (0x00064000, 0x00032000),
    "VLP": (0x00020000, 0x00020000),
}
# The 16-bit step 1.25 channel leaves its first window after frame 25: frame 26 is fetched from byte 65.
HAND_REFETCH = ("V125", 0, 26, 0x00041000)
# Hand-derived frame rows: (command, frame) -> (left, right, anchor id).
HAND_FRAMES = {
    ("V05", 0): (0x2400, 0x1000, "V05-F0"),
    ("V05", 1): (0x2400, 0x1000, "V05-F1"),
    ("V05", 2): (0x0001, 0x0002, "V05-F2"),
    ("V05", 4): (0xFFFF, 0xFFFF, "V05-F4"),
    ("V20", 0): (0x2400, 0x1000, "V20-F0"),
    ("V20", 1): (0x0001, 0x0002, "V20-F1"),
    ("V125", 26): (0xF400, 0x1000, "V125-F26"),
    ("VLP", 12): (0x4800, 0x4000, "VLP-F12"),
    ("VLP", 36): (0x4800, 0x4000, "VLP-F36"),
}


class VariantError(Exception):
    """An input or a derived state outside the variant contract."""


# ---- VARIANT MODEL BEGIN --------------------------------------------------------------------------

def parse_variants(text=None):
    """Parse qmix_variants.inc into (values, waves): '.equ' constants and labelled data lists."""
    if text is None:
        with open(VARIANTS_PATH, encoding="utf-8") as handle:
            text = handle.read()
    values = {}
    waves = {}
    current = None
    pushed = False
    for number, line in enumerate(text.splitlines(), 1):
        stripped = line.strip()
        if not stripped or stripped.startswith("#"):
            continue
        match = re.fullmatch(r"\.equ\s+([A-Z][A-Z0-9_]*),\s*(.+)", stripped)
        if match:
            name, expr = match.groups()
            if name in values:
                raise VariantError("variants name %s is defined twice" % name)
            try:
                values[name] = model._eval(expr, values, "variants line %d" % number)
            except model.ModelError as exc:
                raise VariantError(str(exc))
            continue
        if stripped == ".pushsection .rodata":
            if pushed:
                raise VariantError("variants line %d: nested .pushsection" % number)
            pushed = True
            continue
        if stripped == ".popsection":
            if not pushed:
                raise VariantError("variants line %d: .popsection without .pushsection" % number)
            pushed = False
            continue
        if stripped == ".balign 8":
            continue
        if re.fullmatch(r"[a-z_][a-z0-9_]*:", stripped):
            if not pushed:
                raise VariantError("variants line %d: data label outside .rodata" % number)
            current = stripped[:-1]
            if current in waves:
                raise VariantError("variants label %s is defined twice" % current)
            waves[current] = [None, []]
            continue
        match = re.fullmatch(r"\.(hword|byte)\s+(.+)", stripped)
        if not match or current is None or not pushed:
            raise VariantError("variants line %d is not understood" % number)
        kind, body = match.groups()
        if waves[current][0] not in (None, kind):
            raise VariantError("variants label %s mixes .hword and .byte" % current)
        waves[current][0] = kind
        for item in body.split(","):
            value = int(item.strip(), 0)
            if kind == "hword" and not -0x8000 <= value <= 0xFFFF:
                raise VariantError("variants line %d: halfword out of range" % number)
            if kind == "byte" and not 0 <= value <= 0xFF:
                raise VariantError("variants line %d: byte out of range" % number)
            waves[current][1].append(value)
    if pushed:
        raise VariantError("variants: unterminated .pushsection")
    return values, {name: (kind, data) for name, (kind, data) in waves.items()}


class VariantInputs:
    """The base inputs (layout, volume table, filter state) plus the variant channels and commands."""

    def __init__(self, base, values, waves):
        self.base = base
        self.layout = base.layout          # what model.run_command reads (settings and window sizes)
        self.values = values
        self.waves = waves
        self.xvol_l = base.xvol_l          # what model.Rsp reads (the patched filter state)
        self.xvol_r = base.xvol_r
        V = values
        self.channels = {}
        for v, name in enumerate(COMMAND_NAMES):
            for s in range(SLOTS):
                key = "MV_V%d_S%d_" % (v, s)
                kind, data = waves["mv_v%d_s%d" % (v, s)]
                raw = model._hword_bytes(data) if kind == "hword" else bytes(data)
                self.channels[(name, s)] = {
                    "command": name, "slot": s, "kind": kind, "data": raw,
                    "wave": V[key + "WAVE"], "bytes": V[key + "BYTES"], "flags": V[key + "FLAGS"],
                    "step": V[key + "STEP"], "len": V[key + "LEN"], "loop": V[key + "LOOP"],
                    "index": 2 * v + s,
                }
        if V["MV_CMD_COUNT"] != len(COMMAND_NAMES):
            raise VariantError("the variants include does not list four commands")
        self.commands = []
        for k, name in enumerate(COMMAND_NAMES):
            self.commands.append({
                "order": k, "name": name,
                "w0": V["MV_CMD%d_W0" % k], "w1": V["MV_CMD%d_W1" % k],
                "out": V["MV_CMD%d_OUT" % k], "settings": V["MV_CMD%d_SETTINGS" % k],
            })


def load_variant_inputs(text=None):
    values, waves = parse_variants(text)
    return VariantInputs(model.load_inputs(), values, waves)


def settings_block(inputs, name):
    """The 896-byte settings block of one variant command: the base volume table and two records."""
    L = inputs.layout
    block = bytearray(L["MX_SETTINGS_BYTES"])
    block[0:64] = model._hword_bytes(inputs.base.vol_l)
    block[64:128] = model._hword_bytes(inputs.base.vol_r)
    for s in range(SLOTS):
        ch = inputs.channels[(name, s)]
        offset = L["MX_RECORDS_OFFSET"] + L["MX_RECORD_BYTES"] * s
        words = (0, ch["step"], ch["len"], ch["loop"], ch["wave"], ch["flags"])
        block[offset:offset + 24] = b"".join(w.to_bytes(4, "big") for w in words)
    return bytes(block)


def guest_memory(inputs, zero_continuation=False):
    """The RDRAM bytes the variant guest writes before the first command (variants document)."""
    L = inputs.layout
    V = inputs.values
    mem = model.Memory()
    for ch in inputs.channels.values():
        base = V["MV_PHYS_WAVES"] + ch["index"] * V["MV_WAVE_STRIDE"]
        mem.write(base, bytes(V["MV_WAVE_STRIDE"]))
        data = ch["data"]
        if zero_continuation and ch["loop"]:
            keep = ch["len"] >> model.POS_FRAC_BITS
            data = data[:keep] + bytes(len(data) - keep)
        mem.write(base, data)
    for command in inputs.commands:
        mem.write(command["settings"], settings_block(inputs, command["name"]))
    fill = L["MX_OUT_FILL"].to_bytes(4, "big") * (L["MX_OUT_REGION_BYTES"] // 4)
    for key in ("MX_PHYS_OUT0", "MX_PHYS_OUT1", "MX_PHYS_OUT2", "MX_PHYS_OUT3", "MX_PHYS_OUTU_REGION"):
        mem.write(L[key], fill)
    mem.write(L["MX_PHYS_OUTU"] - 4, L["MX_NEIGHBOR_BEFORE"].to_bytes(4, "big"))
    mem.write(L["MX_PHYS_OUTU"] + L["MX_BUF_BYTES"], L["MX_NEIGHBOR_AFTER"].to_bytes(4, "big"))
    return mem


def channel_trace(inputs, name, zero_continuation=False):
    """Replay the resampling of one command with the base model's update_and_fetch, call by call.

    Returns (samples, positions after each call): samples[k][s] is the value slot s supplies to frame k.
    The calls are 32 and 8 frames (aligned output, model rule 2)."""
    L = inputs.layout
    mem = guest_memory(inputs, zero_continuation)
    command = inputs.commands[COMMAND_NAMES.index(name)]
    channel_count = command["w1"] & model.MASK16
    frames = (command["w1"] >> 16) & model.MASK16
    records = []
    block = mem.read(command["settings"], L["MX_SETTINGS_BYTES"])
    for c in range(model.MAX_CHANNELS):
        offset = L["MX_RECORDS_OFFSET"] + L["MX_RECORD_BYTES"] * c
        records.append([int.from_bytes(block[offset + 4 * i:offset + 4 * i + 4], "big") for i in range(6)])
    samples = []
    after = []
    left = frames
    while left > 0:
        count = min(left, model.FRAMES_PER_CALL)
        buffer = model.update_and_fetch(mem, records, channel_count, count, L["MX_SAMPLE_WINDOW"])
        samples.extend([row[:SLOTS] for row in buffer])
        after.append(tuple(records[s][0] for s in range(SLOTS)))
        left -= count
    return samples, after


class VariantRun:
    def __init__(self, inputs, mem, rsp, report, positions):
        self.inputs = inputs
        self.mem = mem
        self.rsp = rsp
        self.report = report
        self.positions = positions

    def output(self, name):
        command = self.inputs.commands[COMMAND_NAMES.index(name)]
        return self.mem.read(command["out"], self.inputs.layout["MX_BUF_BYTES"])

    def fingerprint(self):
        parts = [self.output(name) for name in COMMAND_NAMES]
        L = self.inputs.layout
        parts.append(self.mem.read(L["MX_PHYS_OUTU"] - 4, L["MX_BUF_BYTES"] + 8))
        parts.append(repr(self.positions).encode())
        parts.append(repr((self.rsp.xvol_l, self.rsp.xvol_r)).encode())
        return b"".join(parts)


def run_variants(inputs, policy=model.CANONICAL[0], align=model.CANONICAL[1]):
    """The four variant commands in guest order on one model RSP (the base model's run_command)."""
    L = inputs.layout
    mem = guest_memory(inputs)
    rsp = model.Rsp(inputs, policy, align)
    report = model.Report()
    positions = {}
    for command in inputs.commands:
        model.run_command(inputs, rsp, mem, command, report)
        base = command["settings"] + L["MX_RECORDS_OFFSET"]
        positions[command["name"]] = [mem.u32(base + L["MX_RECORD_BYTES"] * s) for s in range(SLOTS)]
    return VariantRun(inputs, mem, rsp, report, positions)


def check_variant_inputs(inputs):
    """Schedule, layout and safe-input rules of the variants document; returns a list of failures."""
    L = inputs.layout
    V = inputs.values
    bad = []

    def need(condition, text):
        if not condition:
            bad.append(text)

    need(V["MV_FRAMES"] == L["MX_FRAMES"], "variant render length differs from the base 40 frames")
    need(V["MV_SLOTS"] == SLOTS, "variant slot count")
    need(V["MV_WAVE_COUNT"] == len(inputs.channels), "variant waveform count")
    need(V["MV_VARIANT_ID"] not in (L["MX_VARIANT_MAIN"], L["MX_VARIANT_WRONG"]), "variant id collides")
    need(V["MV_STEP16_HALF"] == L["MX_STEP16"] // 2 and V["MV_STEP8_HALF"] == L["MX_STEP8"] // 2, "step 0.5 units")
    need(V["MV_STEP16_DOUBLE"] == 2 * L["MX_STEP16"] and V["MV_STEP8_DOUBLE"] == 2 * L["MX_STEP8"], "step 2.0 units")
    need(V["MV_STEP16_5_4"] == L["MX_STEP16"] * 5 // 4 and V["MV_STEP8_5_4"] == L["MX_STEP8"] * 5 // 4, "step 1.25 units")
    named = {"V05": (V["MV_STEP16_HALF"], V["MV_STEP8_HALF"]), "V20": (V["MV_STEP16_DOUBLE"], V["MV_STEP8_DOUBLE"]),
             "V125": (V["MV_STEP16_5_4"], V["MV_STEP8_5_4"]), "VLP": (L["MX_STEP16"], V["MV_STEP8_DOUBLE"])}
    frames = V["MV_FRAMES"]
    for (name, s), ch in sorted(inputs.channels.items()):
        tag = "%s slot %d" % (name, s)
        is16 = s == 0
        need(ch["flags"] == (L["MX_FLAGS16"] if is16 else L["MX_FLAGS8"]), "%s flags" % tag)
        need(ch["kind"] == ("hword" if is16 else "byte"), "%s data kind differs from its flags" % tag)
        need(ch["wave"] == V["MV_PHYS_WAVES"] + ch["index"] * V["MV_WAVE_STRIDE"], "%s waveform address" % tag)
        need(ch["wave"] % 8 == 0, "%s waveform is not 8-aligned" % tag)
        need(len(ch["data"]) == ch["bytes"], "%s byte count differs from its data" % tag)
        need(ch["bytes"] % 4 == 0, "%s byte count is not a word multiple" % tag)
        need(ch["bytes"] + L["MX_SAMPLE_WINDOW"] <= V["MV_WAVE_STRIDE"], "%s lacks 64 zero bytes after it" % tag)
        need(ch["step"] == HAND_STEPS[name][s] == named[name][s], "%s step differs from its named value" % tag)
        need(ch["len"] % (1 << model.POS_FRAC_BITS) == 0, "%s length is not whole bytes" % tag)
        if name in LOOPED:
            length = ch["len"] >> model.POS_FRAC_BITS
            loop = ch["loop"] >> model.POS_FRAC_BITS
            need(0 < ch["loop"] <= ch["len"] and ch["loop"] % (1 << model.POS_FRAC_BITS) == 0, "%s loop length" % tag)
            need(ch["bytes"] == length + L["MX_SAMPLE_WINDOW"], "%s data is not length + 64 continuation bytes" % tag)
            if is16:
                need(length % 2 == 0 and loop % 2 == 0, "%s 16-bit length or loop is odd" % tag)
            need(all(ch["data"][length + i] == ch["data"][length - loop + (i % loop)]
                     for i in range(L["MX_SAMPLE_WINDOW"]) if length + i < len(ch["data"])),
                 "%s continuation bytes do not repeat the loop" % tag)
        else:
            need(ch["loop"] == 0, "%s loops" % tag)
            need(ch["len"] == ch["bytes"] << model.POS_FRAC_BITS, "%s length is not its byte count << 12" % tag)
            need(frames * ch["step"] <= ch["len"], "%s reaches the end of its waveform" % tag)
    for command in inputs.commands:
        name = command["name"]
        k = command["order"]
        need(command["w0"] == L["MX_CMD_MIX_BASE"] | inputs.base.global_volume, "%s word 0" % name)
        need(command["w1"] == (frames << 16) | SLOTS, "%s word 1" % name)
        need(command["out"] == L[OUTPUT_KEYS[OUTPUT_NAMES[name]]], "%s output is not the base %s" % (name, OUTPUT_NAMES[name]))
        need(command["settings"] == L[SETTINGS_KEYS[SETTINGS_NAMES[name]]], "%s settings block" % name)
        need(command["out"] % 8 == 0 and command["settings"] % 8 == 0, "%s alignment" % name)
        need(((command["out"] + L["MX_BUF_BYTES"]) & 0x3FFF) != 0x2000, "%s output meets the 8 KiB carry condition" % name)
        need(k == COMMAND_NAMES.index(name), "%s order" % name)
    for c in range(SLOTS):
        need(inputs.base.vol_l[c] * inputs.base.global_volume < 1 << 31, "slot %d left volume" % c)
        need(inputs.base.vol_r[c] * inputs.base.global_volume < 1 << 31, "slot %d right volume" % c)
    regions = [(V["MV_PHYS_WAVES"], V["MV_WAVE_COUNT"] * V["MV_WAVE_STRIDE"], "variant waves")]
    regions += [(L[key], L["MX_SETTINGS_BYTES"], key) for key in SETTINGS_KEYS.values()]
    for key in ("MX_PHYS_OUT0", "MX_PHYS_OUT1", "MX_PHYS_OUT2", "MX_PHYS_OUT3", "MX_PHYS_OUTU_REGION"):
        regions.append((L[key], L["MX_OUT_REGION_BYTES"], key))
    regions += [(L["MX_PHYS_OVL_DATA"], L["MX_OVL_DATA_BYTES"], "overlay data"),
                (L["MX_PHYS_OVL_TEXT"], L["MX_OVL_TEXT_BYTES"], "overlay text"),
                (L["MX_PHYS_XVOL_SAVE"], L["MX_XVOL_BYTES"], "saved-state scratch"),
                (L["MX_PHYS_RESULTS"], L["MX_RESULTS_WORDS"] * 4, "results")]
    regions.sort()
    for (a0, n0, t0), (a1, _, t1) in zip(regions, regions[1:]):
        need(a0 + n0 <= a1, "regions %s and %s overlap" % (t0, t1))
    return bad

# ---- VARIANT MODEL END ----------------------------------------------------------------------------


def hand_index(name, slot, k):
    """The hand rule: the sample index frame k reads (non-looping ratio or seamless loop)."""
    if name in LOOPED:
        length, loop, per_frame = HAND_LOOP[slot]
        n = k * per_frame
        return n if n < length else length - loop + ((n - length) % loop)
    num, den = HAND_RATIO[name]
    return (k * num) // den


def authored_sample(inputs, name, slot, index):
    ch = inputs.channels[(name, slot)]
    if ch["kind"] == "hword":
        return model.s16(int.from_bytes(ch["data"][2 * index:2 * index + 2], "big"))
    return model.sample8(ch["data"][index])


# -- expected document ----------------------------------------------------------------------------

def _addr(value):
    return "0x%08X" % value


def expected(inputs=None):
    if inputs is None:
        inputs = load_variant_inputs()
    L = inputs.layout
    run = run_variants(inputs, *model.CANONICAL)
    commands = []
    for command in inputs.commands:
        name = command["name"]
        data = run.output(name)
        frames = []
        for k in range(L["MX_FRAMES"]):
            row = {"frame": k, "left": data[4 * k:4 * k + 2].hex(), "right": data[4 * k + 2:4 * k + 4].hex(),
                   "basis": "model"}
            if (name, k) in HAND_FRAMES:
                row["basis"] = "hand-derived"
                row["anchor"] = HAND_FRAMES[(name, k)][2]
            frames.append(row)
        slots = []
        for s in range(SLOTS):
            ch = inputs.channels[(name, s)]
            slots.append({"slot": s, "kind": "16-bit" if s == 0 else "8-bit", "step": "0x%04X" % ch["step"],
                          "length": _addr(ch["len"]), "loop": _addr(ch["loop"]), "wave_addr": _addr(ch["wave"]),
                          "basis": "hand-derived"})
        commands.append({
            "order": command["order"],
            "name": name,
            "set": COMMAND_SETS[name],
            "settings": SETTINGS_NAMES[name],
            "settings_addr": _addr(command["settings"]),
            "output": OUTPUT_NAMES[name],
            "output_addr": _addr(command["out"]),
            "channels": SLOTS,
            "core": "small",
            "calls": [32, 8],
            "words": [_addr(command["w0"]), _addr(command["w1"]), _addr(command["out"]), _addr(command["settings"])],
            "slots": slots,
            "frames": frames,
            "positions_after": [{"channel": s, "value": "0x%08X" % HAND_POSITIONS[name][s], "basis": "hand-derived"}
                                for s in range(SLOTS)],
        })
    outu = L["MX_PHYS_OUTU"]
    neighbors = [
        {"name": "before", "addr": _addr(outu - 4), "hex": "%08x" % L["MX_NEIGHBOR_BEFORE"], "basis": "hand-derived",
         "why": "the authored neighbor word; no variant command writes the OUTU region"},
        {"name": "after", "addr": _addr(outu + L["MX_BUF_BYTES"]), "hex": "%08x" % L["MX_NEIGHBOR_AFTER"],
         "basis": "hand-derived", "why": "the authored neighbor word; no variant command writes the OUTU region"},
    ]
    outu_region = {"addr": _addr(outu), "bytes": L["MX_BUF_BYTES"],
                   "hex": ("%08x" % L["MX_OUT_FILL"]) * (L["MX_BUF_BYTES"] // 4), "basis": "hand-derived",
                   "why": "the authored fill; the variant ROM sends no command into OUTU"}
    filter_rows = [
        {"side": "left", "dmem": "0x%03X" % L["MX_DMEM_XVOL_L"], "hex": model._hword_bytes(inputs.xvol_l).hex(),
         "basis": "hand-derived"},
        {"side": "right", "dmem": "0x%03X" % L["MX_DMEM_XVOL_R"], "hex": model._hword_bytes(inputs.xvol_r).hex(),
         "basis": "hand-derived"},
    ]
    meta = []
    packets = []
    for order, name in enumerate(COMMAND_NAMES):
        command = inputs.commands[order]
        meta.append({
            "order": order, "buffer": OUTPUT_NAMES[name], "addr": _addr(command["out"]),
            "byte_length": L["MX_BUF_BYTES"], "frames": L["MX_BUF_BYTES"] // 4, "channels": 2,
            "bits_per_sample": 16, "encoding": "s16be", "rate_numerator": L["MX_AI_CLOCK_HZ"],
            "rate_denominator": L["MX_DACRATE"] + 1, "basis": "hand-derived",
        })
        packets.append({"order": order, "buffer": OUTPUT_NAMES[name],
                        "source": "the RDRAM output of command %s" % name, "hex": run.output(name).hex(),
                        "basis": "model"})
    observations = [
        {"index": i, "point": point, "mi_ai_si_v3": v3, "mi_ai_legacy": legacy,
         "ai_status": "0x%08X" % status, "basis": "hand-derived"}
        for i, point, v3, legacy, status in model.MI_AI_ROWS
    ]
    return {
        "schema": SCHEMA,
        "claim": CLAIM,
        "note": "Every row carries basis hand-derived (arithmetic in docs/spec/audio-mixer-variants.md) or model "
                "(fixtures/qmix/qmix_model.py imported unchanged by fixtures/qmix/qmix_variants.py). No value comes "
                "from an emulator run; tick fields are not expectations.",
        "frames_per_command": L["MX_FRAMES"],
        "global_volume": "0x%04X" % inputs.base.global_volume,
        "variant_id": inputs.values["MV_VARIANT_ID"],
        "commands": commands,
        "outu_neighbors": neighbors,
        "outu_region": outu_region,
        "filter_state_after_last_command": filter_rows,
        "packet_metadata": meta,
        "packet_bytes": packets,
        "mi_ai_observations": observations,
    }


def expected_text(inputs=None):
    return model._dump(expected(inputs)) + "\n"


# -- selftest -------------------------------------------------------------------------------------

_eq = model._eq


def selftest_cases():
    def rules():
        bad = check_variant_inputs(load_variant_inputs())
        if bad:
            raise AssertionError("; ".join(bad))

    def index_case(name):
        def case():
            inputs = load_variant_inputs()
            samples, _ = channel_trace(inputs, name)
            for s in range(SLOTS):
                _eq(tuple(hand_index(name, s, k) for k in range(10)), HAND_FIRST_INDICES[(name, s)],
                    "%s slot %d first ten indices (hand rule)" % (name, s))
                got = [samples[k][s] for k in range(len(samples))]
                want = [authored_sample(inputs, name, s, hand_index(name, s, k)) for k in range(len(samples))]
                _eq(got, want, "%s slot %d: the model's samples are the hand index sequence" % (name, s))
        return case

    def refetch_with_lead():
        name, s, frame, pos = HAND_REFETCH
        _eq(frame * HAND_STEPS[name][s], pos, "frame 26 position 26 * 0x2800")
        _eq((pos >> model.POS_FRAC_BITS) & 7, 1, "frame 26 starts one byte into its 8-byte line")
        _eq((frame - 1) * HAND_STEPS[name][s] < 64 << model.POS_FRAC_BITS <= pos, True,
            "frame 25 is the last one inside the first 64-byte window")
        _eq(model.sample_index(pos, True), 32, "frame 26 reads halfword 32")

    def loop_wrap():
        inputs = load_variant_inputs()
        samples, after = channel_trace(inputs, "VLP")
        for s in range(SLOTS):
            ch = inputs.channels[("VLP", s)]
            for k, index in HAND_LOOP_INDICES[s].items():
                _eq(hand_index("VLP", s, k), index, "VLP slot %d frame %d hand index" % (s, k))
            want = [authored_sample(inputs, "VLP", s, hand_index("VLP", s, k)) for k in range(len(samples))]
            _eq([row[s] for row in samples], want, "VLP slot %d: the model's samples are the seamless loop" % s)
            before, count, used = HAND_WRAP[s]
            _eq(after[0][s], before, "VLP slot %d position after call 1 (past the length, wrap deferred)" % s)
            _eq(before - count * ch["loop"], used, "VLP slot %d: %d subtractions of the loop length" % (s, count))
            _eq(before - (count - 1) * ch["loop"] >= ch["len"] > used, True,
                "VLP slot %d: exactly %d subtractions bring the position below the length" % (s, count))
            _eq(after[1][s], HAND_POSITIONS["VLP"][s], "VLP slot %d position after the command" % s)
            _eq(after[1][s] >= ch["len"], True, "VLP slot %d stored position is past the length again" % s)

    def overread_read():
        inputs = load_variant_inputs()
        real, _ = channel_trace(inputs, "VLP")
        zero, _ = channel_trace(inputs, "VLP", zero_continuation=True)
        _eq(real[:10] == zero[:10], True, "frames 0 to 9 read inside both lengths and do not depend on the continuation")
        _eq(real[10][1] != zero[10][1], True, "frame 10 of slot 1 reads continuation byte 20 (the window is read as it is)")
        _eq(real[12][0] != zero[12][0], True, "frame 12 of slot 0 reads continuation halfword 12 (the window is read as it is)")

    def positions():
        inputs = load_variant_inputs()
        run = run_variants(inputs)
        for name in COMMAND_NAMES:
            _eq(tuple(run.positions[name]), HAND_POSITIONS[name], "positions after %s" % name)
            if name not in LOOPED:
                _eq(HAND_POSITIONS[name], tuple(40 * HAND_STEPS[name][s] for s in range(SLOTS)),
                    "%s positions are 40 * step" % name)

    def hand_rows():
        run = run_variants(load_variant_inputs())
        for (name, k), (left, right, label) in sorted(HAND_FRAMES.items()):
            data = run.output(name)
            _eq((int.from_bytes(data[4 * k:4 * k + 2], "big"), int.from_bytes(data[4 * k + 2:4 * k + 4], "big")),
                (left, right), "hand row %s" % label)

    def safe_inputs():
        run = run_variants(load_variant_inputs())
        if run.report.sign_violations:
            raise AssertionError("last-frame sign rule broken: %r" % run.report.sign_violations[:4])
        for name in COMMAND_NAMES:
            ends = [frame for n, frame in run.report.group_ends if n == name]
            _eq(ends, [7, 15, 23, 31, 39], "%s group ends (calls of 32 and 8)" % name)

    def accumulator_policies():
        inputs = load_variant_inputs()
        base = run_variants(inputs, "preserve", "bit16").fingerprint()
        for policy in model.POLICIES:
            for align in model.ALIGNMENTS:
                _eq(run_variants(inputs, policy, align).fingerprint() == base, True,
                    "PCM equal under %s and VMACF %s" % (policy, align))

    def filter_fixed_point():
        inputs = load_variant_inputs()
        run = run_variants(inputs)
        if run.report.filter_mismatches:
            raise AssertionError("filter left its fixed point: %r" % run.report.filter_mismatches[:4])
        _eq(run.rsp.xvol_l, inputs.xvol_l, "left filter state after the last command")
        _eq(run.rsp.xvol_r, inputs.xvol_r, "right filter state after the last command")

    def outu_untouched():
        inputs = load_variant_inputs()
        run = run_variants(inputs)
        L = inputs.layout
        region = run.mem.read(L["MX_PHYS_OUTU"] - 4, L["MX_BUF_BYTES"] + 8)
        want = (L["MX_NEIGHBOR_BEFORE"].to_bytes(4, "big") + L["MX_OUT_FILL"].to_bytes(4, "big") * (L["MX_BUF_BYTES"] // 4)
                + L["MX_NEIGHBOR_AFTER"].to_bytes(4, "big"))
        _eq(region == want, True, "the OUTU region keeps its fill and neighbors")

    def base_bytes_guard():
        with open(model.EXPECTED_PATH, encoding="utf-8") as handle:
            text = handle.read()
        _eq(text == model.expected_text(), True, "the base model still emits qmix.expected.json byte for byte")

    def expected_file():
        with open(EXPECTED_PATH, encoding="utf-8") as handle:
            text = handle.read()
        _eq(text == expected_text(), True, "qmix_variants.expected.json equals the variant output byte for byte")

    def basis_rows():
        with open(EXPECTED_PATH, encoding="utf-8") as handle:
            document = json.load(handle)
        found = model.rows(document)
        _eq(len(found) > 0, True, "rows present")
        for row in found:
            if row.get("basis") not in ("hand-derived", "model"):
                raise AssertionError("row without a hand-derived or model basis: %r" % row)

    def document_rows():
        with open(DOC_PATH, encoding="utf-8") as handle:
            doc = handle.read()
        _eq(CLAIM in doc, True, "claim wording on one line")
        for _, _, label in HAND_FRAMES.values():
            _eq(label in doc, True, "variants document lists hand row %s" % label)
        for name in COMMAND_NAMES:
            for value in HAND_POSITIONS[name]:
                _eq("0x%08X" % value in doc, True, "variants document lists position 0x%08X" % value)

    return [
        ("variant-rules", rules), ("step-0.5-indices", index_case("V05")), ("step-2.0-indices", index_case("V20")),
        ("step-1.25-indices", index_case("V125")), ("step-1.25-refetch", refetch_with_lead),
        ("loop-wrap", loop_wrap), ("loop-overread", overread_read), ("positions-after", positions),
        ("hand-rows", hand_rows), ("safe-inputs", safe_inputs), ("accumulator-policies", accumulator_policies),
        ("filter-fixed-point", filter_fixed_point), ("outu-untouched", outu_untouched),
        ("base-bytes-guard", base_bytes_guard), ("expected-file", expected_file), ("basis-rows", basis_rows),
        ("document-rows", document_rows),
    ]


def selftest():
    cases = selftest_cases()
    failed = 0
    for name, fn in cases:
        try:
            fn()
        except Exception as exc:  # every case reports, none stops the others
            failed += 1
            print("FAIL %s: %s: %s" % (name, type(exc).__name__, exc))
        else:
            print("ok   %s" % name)
    if failed:
        print("qmix variants selftest FAIL (%d of %d cases)" % (failed, len(cases)))
        return 1
    print("qmix variants selftest PASS (%d cases)" % len(cases))
    return 0


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--selftest", action="store_true")
    group.add_argument("--emit", action="store_true")
    args = parser.parse_args(argv)
    if args.selftest:
        return selftest()
    sys.stdout.write(expected_text())
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
