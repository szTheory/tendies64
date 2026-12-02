#!/usr/bin/env python3
"""Independent checker of the Phase 15 rdpq stream case (VID-09).

Claim wording: unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest

The checker restates the protocol contract of docs/spec/rdpq-stream-cases.md as arithmetic: which
overlay handlers pass a command word through unchanged and how the rewriting handlers change it, how
the staged words reach the RDRAM RDP buffer and which DPC writes that makes, and the fill-cycle pixels
the stream leaves in the RGBA16 target. Its only input is fixtures/qrdpq/qrdpq_layout.inc (parsed, the
same file the guest includes). It imports only the Python standard library, nothing from the
repository, and shares no code with the core. No number in it comes from an emulator run, upstream
bytes, a digest or a core helper.

Modes:
  --selftest-anchors  the hand-derived anchor rows only (written out in the cases document)
  --selftest          the anchors, then byte equality of --emit with fixtures/qrdpq/qrdpq.stream.json
                      and fixtures/qrdpq/qrdpq.expected.json, the label rules and the run-set rule
  --emit stream|expected
                      print the named literal file to standard output

The functions are importable (main guard), so the plan 15-04 judge reuses them unchanged.
"""

from __future__ import annotations

import argparse
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
LAYOUT_PATH = os.path.join(HERE, "qrdpq_layout.inc")
STREAM_PATH = os.path.join(HERE, "qrdpq.stream.json")
EXPECTED_PATH = os.path.join(HERE, "qrdpq.expected.json")

CLAIM = "unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest"
PROFILE = "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k"
LEGACY_PROFILE = "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k"
FIRST_FAIL_LEGACY = "FAIL kernel idle pc: got 0x14, want 0x18"
STANDARD_MODULES = ("__future__", "argparse", "json", "os", "re", "sys")
M32 = 0xFFFFFFFF


class CheckerError(Exception):
    """An authored input outside the scope the contract covers."""


# ---- the guest schedule (queue order; each stem names QR_Q_<stem>_W<n> in the layout) ----------

BATCH_A = (
    "SOM1", "DETACH", "ZIMG", "NOOP", "CIMG", "SCISSOREX",
    "SYNCLOAD", "SYNCPIPE", "SYNCTILE", "KEYGB", "KEYR", "CONVERT", "PRIMDEPTH",
    "TEXIMG", "TILE0", "TILE1", "TILESIZE", "LOADTILE", "LOADBLOCK", "LOADTLUT",
    "FOG", "BLEND", "ENV", "COMBINE", "TRI",
    "SOM2", "SCISSOR", "FILLCOLOR", "CLEAR", "SYNCFULL",
)
BATCH_B = ("FILL32", "RECTEX", "SYNCFULL")
QUEUE_WORDS = {"TRI": 8}

# ---- the overlay command ids used, with the handler kind the contract assigns them ------------

COMMANDS = {
    0xC0: ("NoOp", "passthrough"),
    0xC2: ("FillRectangle with exclusive bounds", "rect_ex"),
    0xC8: ("filled triangle", "triangle"),
    0xD2: ("SetScissor with exclusive bounds", "scissor_ex"),
    0xD6: ("SetFillColor with a 32-bit colour", "fill32"),
    0xE6: ("SyncLoad", "passthrough"),
    0xE7: ("SyncPipe", "passthrough"),
    0xE8: ("SyncTile", "passthrough"),
    0xE9: ("SyncFull", "syncfull"),
    0xEA: ("SetKeyGB", "passthrough"),
    0xEB: ("SetKeyR", "passthrough"),
    0xEC: ("SetConvert", "passthrough"),
    0xED: ("SetScissor", "passthrough"),
    0xEE: ("SetPrimDepth", "passthrough"),
    0xEF: ("SetOtherModes", "som"),
    0xF0: ("LoadTLUT", "passthrough"),
    0xF2: ("SetTileSize", "passthrough"),
    0xF3: ("LoadBlock", "passthrough"),
    0xF4: ("LoadTile", "passthrough"),
    0xF5: ("SetTile", "passthrough"),
    0xF6: ("FillRectangle", "passthrough"),
    0xF7: ("SetFillColor", "passthrough"),
    0xF8: ("SetFogColor", "passthrough"),
    0xF9: ("SetBlendColor", "passthrough"),
    0xFB: ("SetEnvColor", "passthrough"),
    0xFC: ("SetCombine", "passthrough"),
    0xFD: ("SetTextureImage", "fixup"),
    0xFE: ("SetZImage", "fixup"),
    0xFF: ("SetColorImage", "color_image"),
}

# every 8-byte pure-passthrough id of the overlay command table, and the one left out of the run set
PASSTHROUGH8 = (0xC0, 0xE6, 0xE7, 0xE8, 0xEA, 0xEB, 0xEC, 0xED, 0xEE, 0xF0, 0xF1, 0xF2, 0xF3, 0xF4,
                0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFB, 0xFC)
EXCLUDED = {0xF1: "debug command: RDP opcode 0x31 has no row in docs/spec/rdp.md and is refused "
                  "as an unsupported opcode (refusal 3)"}


# ---- layout parser --------------------------------------------------------------------------


def _eval(expr, values, where):
    tokens = re.findall(r"[+-]|[^+\-\s]+", expr)
    total = 0
    sign = 1
    want_term = True
    for token in tokens:
        if token in ("+", "-"):
            if want_term:
                raise CheckerError("%s: operator where a term is expected" % where)
            sign = 1 if token == "+" else -1
            want_term = True
            continue
        if not want_term:
            raise CheckerError("%s: two terms without an operator" % where)
        if re.fullmatch(r"0[xX][0-9A-Fa-f]+|[1-9][0-9]*|0", token):
            value = int(token, 0)
        elif token in values:
            value = values[token]
        else:
            raise CheckerError("%s: unknown term %r" % (where, token))
        total += sign * value
        want_term = False
    if want_term:
        raise CheckerError("%s: empty or dangling expression" % where)
    return total


def parse_layout(text=None):
    """Parse qrdpq_layout.inc: only comment lines and '.equ NAME, VALUE' lines are allowed."""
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
            raise CheckerError("layout line %d is not '.equ NAME, VALUE'" % number)
        name, expr = match.groups()
        if name in values:
            raise CheckerError("layout name %s is defined twice" % name)
        values[name] = _eval(expr, values, "layout line %d" % number)
    return values


# ---- contract -------------------------------------------------------------------------------
# CONTRACT-START


def _need(lay, name, value, what):
    if lay[name] != value:
        raise CheckerError("%s: layout %s = 0x%X, contract gives 0x%X" % (what, name, lay[name], value))
    return value


def ovl_text_bytes(lay):
    """The rdpq text segment carries the kernel text first; the overlay text is the rest."""
    value = lay["QR_RDPQ_TEXT_BYTES"] - lay["QR_KERNEL_TEXT_BYTES"]
    if value % 8:
        raise CheckerError("overlay text length %d is not a multiple of 8" % value)
    return _need(lay, "QR_OVL_TEXT_BYTES", value, "overlay text bytes")


def ovl_data_bytes(lay):
    """The rdpq data segment carries the kernel data first; the overlay data is the rest."""
    value = lay["QR_RDPQ_DATA_BYTES"] - lay["QR_KERNEL_DATA_BYTES"]
    return _need(lay, "QR_OVL_DATA_BYTES", value, "overlay data bytes")


def ovl_data_dma(lay):
    """The kernel loads ((top << 4) | 15) + 1 data bytes, top being the table entry's top byte."""
    data = ovl_data_bytes(lay)
    dma = ((lay["QR_OVL_DATA_TOP"] << 4) | 15) + 1
    if not data <= dma < data + 16:
        raise CheckerError("table entry top byte %d does not cover %d bytes" % (lay["QR_OVL_DATA_TOP"], data))
    _need(lay, "QR_OVL_DATA_DMA_BYTES", dma, "overlay data DMA bytes")
    if lay["QR_OVL_DATA_DMA_WORDS"] * 4 != dma or lay["QR_OVL_DATA_WORDS"] * 4 != data:
        raise CheckerError("overlay data word counts disagree with the byte counts")
    if lay["QR_DMEM_OVL_DATA"] + data != lay["QR_DMEM_DATA_END"]:
        raise CheckerError("overlay data does not end at the pinned data end")
    if lay["QR_DMEM_OVL_DATA"] + dma > lay["QR_DMEM_CMD_STAGING"]:
        raise CheckerError("the overlay data DMA reaches the staging buffer")
    return (dma, dma - data)


def header_w3(lay):
    """Header +12: text length minus one; +14: the command base (the kernel indexes in bytes)."""
    text_m1 = _need(lay, "QR_OVL_TEXT_LEN_M1", ovl_text_bytes(lay) - 1, "text length minus one")
    base = _need(lay, "QR_OVL_CMD_BASE", (lay["QR_OVL_FIRST_CMD"] << 1) & 0x1FE, "command base")
    if lay["QR_IMEM_OVL_TEXT"] + ovl_text_bytes(lay) != lay["QR_IMEM_TEXT_END"]:
        raise CheckerError("overlay text does not end at the pinned text end")
    return _need(lay, "QR_OVL_HEADER_W3", (text_m1 << 16) | base, "header word 3")


def table_entry(lay):
    """Overlay table entry for overlay index 1: the DMA top byte, then the RDRAM data address."""
    ovl_data_dma(lay)
    return (lay["QR_OVL_DATA_TOP"] << 24) | lay["QR_PHYS_OVL_DATA"]


def idmap_patch(lay):
    """The command id's top nibble indexes the id map; ids 0xC0..0xFF use nibbles 0xC..0xF."""
    first = lay["QR_OVL_FIRST_CMD"] >> 4
    if first != 0xC:
        raise CheckerError("the overlay's first command id is not 0xC0")
    image = _need(lay, "QR_IMAGE_IDMAP_CF",
                  lay["QR_DMEM_OVERLAY_IDMAP"] + first - lay["QR_IMAGE_BASE"], "id map image offset")
    word = 0
    for _nibble in range(0xC, 0x10):
        word = (word << 8) | 1
    return (image, _need(lay, "QR_IMAGE_IDMAP_CF_WORD", word, "id map word"))


def image_offsets_ok(lay):
    base = lay["QR_IMAGE_BASE"]
    pairs = (
        ("QR_IMAGE_DUMMY", lay["QR_DMEM_OVERLAY_TABLE"]),
        ("QR_IMAGE_TABLE_ID1", lay["QR_DMEM_OVERLAY_TABLE"] + 4),
        ("QR_IMAGE_DYN0", lay["QR_DMEM_RDPQ_DYN_BUFFERS"]),
        ("QR_IMAGE_DYN1", lay["QR_DMEM_RDPQ_DYN_BUFFERS"] + 4),
        ("QR_IMAGE_CURRENT", lay["QR_DMEM_RDPQ_CURRENT"]),
        ("QR_IMAGE_SENTINEL", lay["QR_DMEM_RDPQ_SENTINEL"]),
        ("QR_IMAGE_RDRAM_PTR", lay["QR_DMEM_RDRAM_PTR"]),
    )
    if base != lay["QR_DMEM_OVERLAY_TABLE"]:
        return False
    if base + lay["QR_STATE_WORDS"] * 4 <= lay["QR_DMEM_RDRAM_PTR"]:
        return False
    return all(lay[name] == dmem - base for name, dmem in pairs)


def rgba5551(color):
    """RGBA8888 to RGBA5551: the top five bits of red, green and blue, the top bit of alpha."""
    red, green, blue, alpha = (color >> 24) & 0xFF, (color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF
    return ((red >> 3) << 11) | ((green >> 3) << 6) | ((blue >> 3) << 1) | (alpha >> 7)


def fill_color_words(color, bitdepth):
    """The SetFillColor the overlay sends for a 32-bit colour: unchanged on a 32-bit target
    (bitdepth 3), otherwise RGBA5551 in both halves."""
    if bitdepth == 3:
        return (0xF7000000, color & M32)
    half = rgba5551(color)
    return (0xF7000000, (half << 16) | half)


def new_state(lay):
    """The overlay's cached state at the first command: everything the kernel state image carries
    (zero other modes, fill colour and bitdepth; the kernel's initial scissor) and an all-zero
    address lookup table (overlay saved state, never written by this guest)."""
    return {
        "other_modes": (0, 0),
        "scissor": (lay["QR_KERNEL_SCISSOR_W0"], lay["QR_KERNEL_SCISSOR_W1"]),
        "fill": 0,
        "bitdepth": 0,
        "address_table": {0: 0},
    }


def _fill_or_copy(state):
    return bool((state["other_modes"][0] >> 16) & 0x20)


def _scissor(state, w0, w1):
    state["scissor"] = (w0, w1)
    if _fill_or_copy(state):
        return (w0, (w1 - 0x1000) & M32), "fill or copy cycle: XL - 0x1000 (one quarter pixel)"
    return (w0, w1), "one- or two-cycle: bounds unchanged"


def _fixup(state, address):
    slot = address >> 26
    if slot not in state["address_table"]:
        raise CheckerError("lookup slot 0x%X is outside the authored scope" % slot)
    return (address + state["address_table"][slot]) & M32


def _pack(w0, w1):
    return ((w0 & M32) << 32) | (w1 & M32)


def handler_words(lay, state, words):
    """The RDP words one queued command leaves in the staging buffer: [(word, label, arithmetic)]."""
    w0, w1 = words[0], words[1]
    cid = w0 >> 24
    if cid not in COMMANDS:
        raise CheckerError("command id 0x%02X is outside the run set" % cid)
    _name, kind = COMMANDS[cid]
    if len(words) != (8 if kind == "triangle" else 2):
        raise CheckerError("command id 0x%02X has %d queued words" % (cid, len(words)))
    out = []
    if kind in ("passthrough", "syncfull"):
        out.append((_pack(w0, w1), "literal", "passthrough: the queued word unchanged"))
    elif kind == "som":
        state["other_modes"] = (w0 & 0x00FFFFFF, w1)
        out.append((_pack(0xEF000000 | state["other_modes"][0], w1), "derived",
                    "cached with the top byte zeroed; sent with 0xEF in the top byte"))
        (s0, s1), note = _scissor(state, *state["scissor"])
        out.append((_pack(s0, s1), "derived", "the cached scissor re-emitted after SetOtherModes; " + note))
    elif kind == "scissor_ex":
        (s0, s1), note = _scissor(state, w0 ^ 0x3F000000, w1)
        out.append((_pack(s0, s1), "derived", "0xD2 xor 0x3F = 0xED; cached; " + note))
    elif kind == "fill32":
        state["fill"] = w1
        f0, f1 = fill_color_words(w1, state["bitdepth"])
        out.append((_pack(f0, f1), "derived", "colour 0x%08X cached; bitdepth %d: %s" % (
            w1, state["bitdepth"], "unchanged" if state["bitdepth"] == 3 else "RGBA5551 0x%04X in both halves"
            % rgba5551(w1))))
    elif kind == "color_image":
        state["bitdepth"] = (w0 >> 19) & 3
        out.append((_pack(w0 | 0xF0000000, _fixup(state, w1)), "derived",
                    "bitdepth (a0 >> 19) & 3 = %d cached; address + lookup slot 0 (0)" % state["bitdepth"]))
        f0, f1 = fill_color_words(state["fill"], state["bitdepth"])
        out.append((_pack(f0, f1), "derived", "SetFillColor from the colour cache 0x%08X at bitdepth %d" % (
            state["fill"], state["bitdepth"])))
    elif kind == "fixup":
        out.append((_pack(w0 | 0xF0000000, _fixup(state, w1)), "derived", "address + lookup slot 0 (0)"))
    elif kind == "rect_ex":
        a0 = w0
        note = "one- or two-cycle: bounds unchanged"
        if _fill_or_copy(state):
            a0 = (a0 - 0x4004) & M32
            note = "fill or copy cycle: XL and YL - 1 pixel (a0 - 0x4004)"
        out.append((_pack(a0 ^ 0x34000000, w1), "derived", note + "; 0xC2 xor 0x34 = 0xF6"))
    elif kind == "triangle":
        mip = (state["other_modes"][0] >> 24) & 0x38
        first = w0 | (mip << 16)
        for i in range(0, 8, 2):
            word = _pack(first if i == 0 else words[i], words[i + 1])
            label = "literal" if word == _pack(words[i], words[i + 1]) else "derived"
            out.append((word, label, "triangle passthrough: byte 1 ORed with the cached mode bits "
                        "(0x%02X)" % mip if i == 0 else "triangle passthrough: copied unchanged"))
    return out


def rect_span(word):
    """Whole-pixel span of a fill-cycle FillRectangle word, lower-right inclusive: (x0, y0, x1, y1)."""
    return (((word >> 12) & 0xFFF) >> 2, (word & 0xFFF) >> 2,
            ((word >> 44) & 0xFFF) >> 2, ((word >> 32) & 0xFFF) >> 2)


def triangle_rows(word):
    """Rows [YH, YL) of a triangle's first word (YL bits 32..45, YH bits 0..13, 11.2 format)."""
    return ((word & 0x3FFF) >> 2, ((word >> 32) & 0x3FFF) >> 2)


def queued_commands(lay, wrong=False):
    """[(batch, stem, words)] in queue order, the words read from the layout."""
    out = []
    for batch, stems in ((1, BATCH_A), (2, BATCH_B)):
        for stem in stems:
            words = tuple(lay["QR_Q_%s_W%d" % (stem, i)] for i in range(QUEUE_WORDS.get(stem, 2)))
            if wrong and stem == "FILL32":
                words = (words[0], lay["QR_Q_FILL32_WRONG_W1"])
            out.append((batch, stem, words))
    return out


def build_stream(lay, wrong=False):
    """Every word the overlay leaves in the RDRAM RDP buffer, in buffer order."""
    state = new_state(lay)
    base = lay["QR_PHYS_RDPBUF0"]
    entries = []
    for batch, stem, words in queued_commands(lay, wrong):
        queued = [_pack(words[i], words[i + 1]) for i in range(0, len(words), 2)]
        for word, label, note in handler_words(lay, state, words):
            index = len(entries)
            entries.append({
                "index": index, "addr": base + 8 * index, "word": word, "label": label,
                "batch": batch, "source": stem, "command": COMMANDS[words[0] >> 24][0],
                "queued": queued, "arithmetic": note,
            })
    return entries


def render(lay, stream, inclusive_scissor=False):
    """Fill-cycle pixels of the target after the stream (rows of RGBA16 values)."""
    width, height, target = lay["QR_TARGET_WIDTH"], lay["QR_TARGET_HEIGHT"], lay["QR_PHYS_TARGET"]
    if width * height * 2 != lay["QR_TARGET_BYTES"]:
        raise CheckerError("target size disagrees with its byte count")
    pixels = [[lay["QR_TARGET_FILL"] & 0xFFFF] * width for _y in range(height)]
    image = cycle = fill = scissor = None
    for entry in stream:
        word = entry["word"]
        opcode = (word >> 56) & 0x3F
        if opcode == 0x3F:
            image = ((word >> 53) & 7, (word >> 51) & 3, ((word >> 32) & 0x3FF) + 1, word & 0x03FFFFFF)
        elif opcode == 0x2F:
            cycle = (word >> 52) & 3
        elif opcode == 0x2D:
            scissor = ((word >> 44) & 0xFFF, (word >> 32) & 0xFFF, (word >> 12) & 0xFFF, word & 0xFFF)
        elif opcode == 0x37:
            fill = word & M32
        elif opcode == 0x08:
            top, bottom = triangle_rows(word)
            if top < bottom:
                raise CheckerError("a triangle with rows is outside the authored scope")
        elif opcode == 0x36:
            if cycle != 3 or image != (0, 2, width, target) or fill is None or scissor is None:
                raise CheckerError("a FillRectangle outside the authored fill-cycle RGBA16 target")
            x0, y0, x1, y1 = rect_span(word)
            sxh, syh, sxl, syl = scissor
            if inclusive_scissor:
                sx1, sy1 = sxl >> 2, syl >> 2
            else:
                sx1, sy1 = (sxl - 1) >> 2, (syl - 1) >> 2
            x0, y0 = max(x0, sxh >> 2), max(y0, syh >> 2)
            x1, y1 = min(x1, sx1, width - 1), min(y1, sy1, height - 1)
            for y in range(y0, y1 + 1):
                for x in range(x0, x1 + 1):
                    pixels[y][x] = (fill >> 16) if x % 2 == 0 else (fill & 0xFFFF)
    return pixels


def row_hex(pixels, y):
    return "".join("%04x" % value for value in pixels[y])


def _signed(value):
    value &= M32
    return value - (1 << 32) if value & 0x80000000 else value


def dpc_model(lay, wrong=False):
    """The kernel's send path: per queued command one DMA of the staged words and one call of the
    append (or, when the buffer has no room, the buffer switch and then set-buffer) routine; the
    SyncFull handler sends with the ongoing flag clear and sets it afterwards."""
    state = new_state(lay)
    current, sentinel = lay["QR_INIT_RDP_CURRENT"], lay["QR_INIT_RDP_SENTINEL"]
    dyn = [lay["QR_INIT_DYN0"], lay["QR_INIT_DYN1"]]
    ongoing = 0
    writes = []
    start = end = None
    buffer_words = []
    syncfull_ends = []
    for _batch, _stem, words in queued_commands(lay, wrong):
        emitted = handler_words(lay, state, words)
        size = 8 * len(emitted)
        syncfull = words[0] >> 24 == 0xE9
        if syncfull:
            ongoing = 0
        if _signed(sentinel - size) >= _signed(current):
            dest, switch = current, False
        else:
            dest, switch = dyn[1], True
            dyn = [dyn[1], dyn[0]]
            sentinel = dest + lay["QR_RDPBUF_SIZE"]
        if dest != lay["QR_PHYS_RDPBUF0"] + 8 * len(buffer_words):
            raise CheckerError("send at 0x%08X is not contiguous in the first buffer" % dest)
        buffer_words.extend(word for word, _label, _note in emitted)
        if switch:
            ongoing = 0
            writes.append(("END", current))
            writes.append(("START", dest))
            start = dest
        current = dest + size
        if not ongoing:
            writes.append(("END", current))
            end = current
        if syncfull:
            ongoing = 0x40
            syncfull_ends.append(end)
    return {
        "first_writes": writes[:3], "writes": writes, "start": start, "end_final": end,
        "end_syncfull1": syncfull_ends[0], "syncfull_ends": syncfull_ends, "current_final": current,
        "words": buffer_words,
    }


def _hex32(value):
    return "0x%08X" % value


def stream_document(lay):
    entries = build_stream(lay)
    model = dpc_model(lay)
    if [entry["word"] for entry in entries] != model["words"]:
        raise CheckerError("the send model and the handler stream disagree")
    return {
        "schema": "t64.qrdpq-stream.v1",
        "claim": CLAIM,
        "note": ("Every RDP word the rdpq overlay must leave in the RDRAM RDP buffer, in buffer order. "
                 "label literal: a passthrough word equal to the queued word; label derived: a word "
                 "of a rewriting handler, arithmetic in docs/spec/rdpq-stream-cases.md. Emitted by "
                 "fixtures/qrdpq/qrdpq_checker.py from fixtures/qrdpq/qrdpq_layout.inc; no value comes "
                 "from an emulator run."),
        "profile": PROFILE,
        "buffer": _hex32(lay["QR_PHYS_RDPBUF0"]),
        "word_count": len(entries),
        "words": [{
            "index": entry["index"], "addr": _hex32(entry["addr"]), "word": "0x%016X" % entry["word"],
            "label": entry["label"], "batch": entry["batch"], "command": entry["command"],
            "source": entry["source"], "queued": ["0x%016X" % word for word in entry["queued"]],
            "arithmetic": entry["arithmetic"],
        } for entry in entries],
    }


def expected_document(lay):
    stream = build_stream(lay)
    pixels = render(lay, stream)
    wrong_stream = build_stream(lay, wrong=True)
    wrong_pixels = render(lay, wrong_stream)
    model = dpc_model(lay)
    anchors = (0, 8, 23, 31)
    sync_index = [entry["index"] for entry in stream if entry["word"] >> 56 == 0xE9]
    status_idle = 0x080
    syncfulls = []
    for number, (index, end) in enumerate(zip(sync_index, model["syncfull_ends"]), 1):
        ident = lay["QR_SYNCPOINT_ID%d" % number]
        syncfulls.append({
            "index": number,
            "stream_index": index,
            "mi_dp_pending": _hex32(lay["QR_MI_DP_BIT"]),
            "mi_dp_after_ack": _hex32(0),
            "sp_signals": _hex32(lay["QR_SP_SIGNAL_MASK"]),
            "sp_signals_after_clear": _hex32(0),
            "syncfull_state": [_hex32(0xE9000000), _hex32(0), _hex32(ident), _hex32(lay["QR_SYNCPOINT_PAD"])],
            "dpc": {"start": _hex32(model["start"]), "end": _hex32(end), "current": _hex32(end),
                    "status": "0x%03X" % status_idle},
            "basis": "hand-derived",
        })
    wrong_index = [entry["index"] for entry in wrong_stream if entry["source"] == "FILL32"][0]
    after = lay["QR_PHYS_RDPBUF0"] + 8 * len(stream)
    return {
        "schema": "t64.qrdpq-expected.v1",
        "claim": CLAIM,
        "note": ("Every row carries basis hand-derived (arithmetic in docs/spec/rdpq-stream-cases.md) "
                 "or checker (fixtures/qrdpq/qrdpq_checker.py from fixtures/qrdpq/qrdpq_layout.inc). "
                 "No value comes from an emulator run; tick fields are not expectations."),
        "profile": PROFILE,
        "judge_rows_first": ["completed", "refusal count", "kernel idle pc"],
        "completed": True,
        "refusal_count": 0,
        "kernel_idle_pc": "0x%03X" % lay["QR_SYM_WAKEUP"],
        "results_block": {
            "addr": _hex32(lay["QR_PHYS_RESULTS"]), "variant": lay["QR_VARIANT_MAIN"],
            "timeout_marker": 0, "done_magic": _hex32(lay["QR_DONE_MAGIC"]), "basis": "hand-derived",
        },
        "rdp_buffer": {
            "start": _hex32(lay["QR_PHYS_RDPBUF0"]), "end": _hex32(model["end_final"]),
            "word_count": len(stream), "words": "fixtures/qrdpq/qrdpq.stream.json",
            "after": {"addr": _hex32(after), "hex": "%08x" % lay["QR_RDPBUF_FILL"], "basis": "hand-derived"},
        },
        "dpc_writes_first_send": [{"register": name, "value": _hex32(value)} for name, value in model["first_writes"]],
        "dp_interrupt_count": len(sync_index),
        "syncfulls": syncfulls,
        "final_dpc": {"start": _hex32(model["start"]), "end": _hex32(model["end_final"]),
                      "current": _hex32(model["current_final"]), "status": "0x%03X" % status_idle,
                      "basis": "hand-derived"},
        "target": {
            "addr": _hex32(lay["QR_PHYS_TARGET"]), "width": lay["QR_TARGET_WIDTH"],
            "height": lay["QR_TARGET_HEIGHT"], "format": "RGBA16",
            "rows": [{"y": y, "hex": row_hex(pixels, y), "basis": "hand-derived" if y in anchors else "checker"}
                     for y in range(lay["QR_TARGET_HEIGHT"])],
        },
        "guards": [
            {"name": "before", "addr": _hex32(lay["QR_PHYS_TARGET"] - 4), "hex": "%08x" % lay["QR_GUARD_BEFORE"],
             "basis": "hand-derived"},
            {"name": "after", "addr": _hex32(lay["QR_PHYS_TARGET"] + lay["QR_TARGET_BYTES"]),
             "hex": "%08x" % lay["QR_GUARD_AFTER"], "basis": "hand-derived"},
        ],
        "controls": {
            "wrong_literal": {
                "symbol": "QRDPQ_WRONG_LITERAL", "stream_index": wrong_index,
                "word": "0x%016X" % wrong_stream[wrong_index]["word"],
                "inner_row_8": row_hex(wrong_pixels, 8), "basis": "hand-derived",
            },
            "earlier_id": {"profile": LEGACY_PROFILE, "first_fail": FIRST_FAIL_LEGACY,
                           "basis": "hand-derived"},
        },
    }


# CONTRACT-END
# ---- selftest -------------------------------------------------------------------------------


def _w(pairs):
    return None if pairs is None else [(w >> 32, w & M32) for w in pairs]


def _apply(lay, stems_words, om_first=None):
    """Run the handler for the given queued commands from a fresh state; returns (w0, w1) pairs."""
    state = new_state(lay)
    if state is None:
        return None
    out = []
    for words in stems_words:
        emitted = handler_words(lay, state, words)
        if emitted is None:
            return None
        out.extend((w >> 32, w & M32) for w, _label, _note in emitted)
    return out


def anchor_cases(lay):
    """Hand-derived anchor rows (docs/spec/rdpq-stream-cases.md, section 'Anchor rows')."""
    clear_row = "0001" * 32
    inner_row = "0001" * 8 + "f801" * 16 + "0001" * 8
    wrong_row = "0001" * 8 + "07c1" * 16 + "0001" * 8

    def pixels(wrong=False):
        stream = build_stream(lay, wrong)
        return None if stream is None else render(lay, stream)

    def row(y, wrong=False):
        image = pixels(wrong)
        return None if image is None else row_hex(image, y)

    def scissor_reading_independent():
        stream = build_stream(lay)
        if stream is None:
            return None
        a = render(lay, stream)
        b = render(lay, stream, inclusive_scissor=True)
        return None if a is None or b is None else a == b

    def dpc(key):
        model = dpc_model(lay)
        return None if model is None else model.get(key)

    def stream_lengths():
        stream = build_stream(lay)
        if stream is None:
            return None
        sync = [entry["index"] for entry in stream if entry["word"] >> 56 == 0xE9]
        return (sync[0] + 1, len(stream)) if sync else None

    def sync_count():
        stream = build_stream(lay)
        return None if stream is None else sum(1 for e in stream if e["word"] >> 56 == 0xE9)

    som1 = (0xEF000000, 0x00000000)
    som_fill = (0xEF300000, 0x00000000)
    scissor_ex = (0xD2000000, 0x00080080)
    rect = (0xC2060060, 0x00020020)
    return [
        ("segment sizes: overlay text 3768 - 648 = 3120 bytes", lambda: ovl_text_bytes(lay), 3120),
        ("segment sizes: overlay data 1096 - 512 = 584 bytes", lambda: ovl_data_bytes(lay), 584),
        ("overlay data DMA ((36 << 4) | 15) + 1 = 592 bytes, 8 past the data",
         lambda: ovl_data_dma(lay), (592, 8)),
        ("overlay header word 3: (3120 - 1) << 16 | 0xC0 * 2 = 0x0C2F0180",
         lambda: header_w3(lay), 0x0C2F0180),
        ("overlay table entry for id 1: 36 << 24 | 0x00100A00 = 0x24100A00",
         lambda: table_entry(lay), 0x24100A00),
        ("id map: nibbles 0xC..0xF at DMEM 0x054..0x057 = image 0x04C, word 0x01010101",
         lambda: idmap_patch(lay), (0x04C, 0x01010101)),
        ("every state image offset equals its DMEM offset - 8", lambda: image_offsets_ok(lay), True),
        ("RGBA5551 doubled: 0xFF0000FF -> 0xF801F801",
         lambda: fill_color_words(0xFF0000FF, 2), (0xF7000000, 0xF801F801)),
        ("RGBA5551 doubled: 0x00FF00FF -> 0x07C107C1",
         lambda: fill_color_words(0x00FF00FF, 2), (0xF7000000, 0x07C107C1)),
        ("RGBA5551 doubled: 0x08080880 -> 0x08430843",
         lambda: fill_color_words(0x08080880, 2), (0xF7000000, 0x08430843)),
        ("RGBA5551 doubled: the zero cache -> 0", lambda: fill_color_words(0, 1), (0xF7000000, 0)),
        ("fill colour on a 32-bit target passes 0x12345678 unchanged",
         lambda: fill_color_words(0x12345678, 3), (0xF7000000, 0x12345678)),
        ("SetColorImage RGBA16 width 32, zero cache: image word, then the fill word 0",
         lambda: _apply(lay, [(0xFF10001F, 0x00110000)]),
         [(0xFF10001F, 0x00110000), (0xF7000000, 0x00000000)]),
        ("SetColorImage detached I8 at 0x00800000: bitdepth 1, fill word 0",
         lambda: _apply(lay, [(0xFF880000, 0x00800000)]),
         [(0xFF880000, 0x00800000), (0xF7000000, 0x00000000)]),
        ("SetColorImage after SetFillColor32 0xFF0000FF on RGBA16: fill word 0xF801F801",
         lambda: _apply(lay, [(0xD6000000, 0xFF0000FF), (0xFF10001F, 0x00110000)])[-1:]
         if _apply(lay, [(0xD6000000, 0xFF0000FF)]) is not None else None,
         [(0xF7000000, 0xF801F801)]),
        ("SetOtherModes one-cycle: 0xEF word, then the kernel's initial scissor unchanged",
         lambda: _apply(lay, [som1]), [(0xEF000000, 0), (0xED000000, 0x00001000)]),
        ("SetScissorEx in one-cycle: 0xD2 -> 0xED, bounds unchanged",
         lambda: _apply(lay, [som1, scissor_ex])[-1:] if _apply(lay, [som1]) is not None else None,
         [(0xED000000, 0x00080080)]),
        ("SetOtherModes fill: 0xEF word, then the cached scissor with XL 0x080 - 1 = 0x07F",
         lambda: _apply(lay, [som1, scissor_ex, som_fill])[-2:]
         if _apply(lay, [som1]) is not None else None,
         [(0xEF300000, 0), (0xED000000, 0x0007F080)]),
        ("FillRectangle exclusive in fill: a0 - 0x4004, 0xC2 -> 0xF6",
         lambda: _apply(lay, [som_fill, rect])[-1:] if _apply(lay, [som1]) is not None else None,
         [(0xF605C05C, 0x00020020)]),
        ("FillRectangle exclusive in one-cycle: bounds unchanged, 0xC2 -> 0xF6",
         lambda: _apply(lay, [som1, rect])[-1:] if _apply(lay, [som1]) is not None else None,
         [(0xF6060060, 0x00020020)]),
        ("inner rectangle pixel span x 8..23, y 8..23",
         lambda: rect_span(0xF605C05C00020020), (8, 8, 23, 23)),
        ("clear pixel span x 0..31, y 0..31", lambda: rect_span(0xF607C07C00000000), (0, 0, 31, 31)),
        ("passthrough triangle rows [YH, YL) = [0, 0): empty",
         lambda: triangle_rows(0xC800000000000000), (0, 0)),
        ("pixel row 0: clear colour 0x0001 at x 0..31", lambda: row(0), clear_row),
        ("pixel row 8: 0x0001 at x 0..7 and 24..31, 0xF801 at x 8..23", lambda: row(8), inner_row),
        ("pixel row 23: as row 8", lambda: row(23), inner_row),
        ("pixel row 31: clear colour 0x0001 at x 0..31", lambda: row(31), clear_row),
        ("wrong-literal control, pixel row 8: 0x07C1 at x 8..23", lambda: row(8, True), wrong_row),
        ("scissor edge reading: inclusive and exclusive give the same pixels",
         scissor_reading_independent, True),
        ("stream length: 37 words to SyncFull 1, 40 in all", stream_lengths, (37, 40)),
        ("DP interrupt count = SyncFull words in the stream = 2", sync_count, 2),
        ("DPC END at SyncFull 1 = 0x00300000 + 37 * 8 = 0x00300128",
         lambda: dpc("end_syncfull1"), 0x00300128),
        ("final DPC END = 0x00300000 + 40 * 8 = 0x00300140", lambda: dpc("end_final"), 0x00300140),
        ("DPC writes of the first send: END 0 (zero bytes), START 0x00300000, END 0x00300010",
         lambda: dpc("first_writes"),
         [("END", 0x00000000), ("START", 0x00300000), ("END", 0x00300010)]),
    ]


def full_cases(lay):
    def file_equal(path, kind):
        doc = stream_document(lay) if kind == "stream" else expected_document(lay)
        if doc is None:
            return None
        with open(path, encoding="utf-8") as handle:
            return handle.read() == _dump(doc)

    def labels_ok():
        stream = build_stream(lay)
        if stream is None:
            return None
        for entry in stream:
            if entry["label"] not in ("literal", "derived"):
                return False
            if entry["label"] == "literal" and entry["word"] not in entry["queued"]:
                return False
        return True

    def run_set():
        stream = build_stream(lay)
        if stream is None:
            return None
        sent = set(entry["word"] >> 56 for entry in stream)
        queued = set(entry["queued"][0] >> 56 for entry in stream)
        wanted = set(PASSTHROUGH8) - set(EXCLUDED)
        return wanted <= (sent & queued) and not (set(EXCLUDED) & queued)

    def imports_ok():
        with open(os.path.abspath(__file__), encoding="utf-8") as handle:
            names = re.findall(r"^(?:from|import)\s+([A-Za-z_][A-Za-z0-9_]*)", handle.read(), re.M)
        return sorted(set(names)) == sorted(STANDARD_MODULES)

    return anchor_cases(lay) + [
        ("every stream word is labelled literal or derived; a literal word equals a queued word",
         labels_ok, True),
        ("run set: every pure-passthrough 8-byte id is queued and sent, except the excluded 0xF1",
         run_set, True),
        ("imports: the Python standard library only", imports_ok, True),
        ("fixtures/qrdpq/qrdpq.stream.json equals --emit stream byte for byte",
         lambda: file_equal(STREAM_PATH, "stream"), True),
        ("fixtures/qrdpq/qrdpq.expected.json equals --emit expected byte for byte",
         lambda: file_equal(EXPECTED_PATH, "expected"), True),
    ]


def _fmt(value):
    if isinstance(value, int) and not isinstance(value, bool):
        return "0x%X" % value
    if isinstance(value, tuple):
        return "(" + ", ".join(_fmt(v) for v in value) + ")"
    if isinstance(value, list):
        return "[" + ", ".join(_fmt(v) for v in value) + "]"
    return repr(value)


def selftest(anchors_only):
    lay = parse_layout()
    cases = anchor_cases(lay) if anchors_only else full_cases(lay)
    failed = 0
    for name, func, want in cases:
        try:
            got = func()
        except (CheckerError, TypeError, KeyError, IndexError, ValueError, OSError) as exc:
            got = "error: %s" % exc
        if got == want:
            print("ok   %s" % name)
        else:
            failed += 1
            print("FAIL %s: got %s, want %s" % (name, _fmt(got), _fmt(want)))
    label = "anchors" if anchors_only else "selftest"
    if failed:
        print("qrdpq checker %s: %d of %d FAILED" % (label, failed, len(cases)))
        return 1
    print("qrdpq checker %s: PASS (%d cases)" % (label, len(cases)))
    return 0


def _dump(obj):
    return json.dumps(obj, indent=1) + "\n"


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--selftest-anchors", action="store_true")
    group.add_argument("--selftest", action="store_true")
    group.add_argument("--emit", choices=("stream", "expected"))
    args = parser.parse_args(argv)
    if args.selftest_anchors:
        return selftest(True)
    if args.selftest:
        return selftest(False)
    lay = parse_layout()
    doc = stream_document(lay) if args.emit == "stream" else expected_document(lay)
    if doc is None:
        print("qrdpq checker: nothing to emit", file=sys.stderr)
        return 1
    sys.stdout.write(_dump(doc))
    return 0


if __name__ == "__main__":
    sys.exit(main())
