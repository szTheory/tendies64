#!/usr/bin/env python3
"""Independent rational model of the Phase 15 triangle case (VID-10, plan 15-08).

Claim wording: unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest

The model computes, from the three vertex inputs of fixtures/qtri/qtri_layout.inc (parsed, the same file
the guest includes), in exact rational arithmetic (fractions.Fraction):
  - the edge-only RDP triangle packet (raw opcode 0x08): YL, YM, YH, the left flag, XL, XH, XM and the
    three inverse slopes DxLDy, DxHDy, DxMDy, packed in the field positions of the RDP triangle layout
    as cited in docs/spec/rdp.md (SGI RDP command summary tables 12-15, patent 6,556,197 figures 65-76,
    recorded in the Phase 7 raw contract) with Y as 14-bit s11.2 and the X and slope pairs as signed
    32-bit Q16 (the D-11 policy named in docs/spec/rdp.md);
  - the covered pixel set by the 16-sample rule that docs/spec/rdp.md states as the core's own raster
    policy (samples at 1/8, 3/8, 5/8, 7/8; Y half-open [YH, YL); X left-inclusive, right-exclusive;
    a pixel is written when at least one sample is covered);
  - the per-field tolerance of the packet words, from the written error analysis of the pinned routine's
    reciprocal in docs/spec/triangle-reference.md.
It imports only the Python standard library, nothing from the repository, and shares no code with the
core; it is never derived from core/t64_rdp.c or core/t64_rdp_raster.c or from any emulator or
renderer. No number in it comes from an emulator run, upstream bytes, a digest or a core helper.

Modes:
  --selftest-anchors  the hand-derived anchor rows only (written out in docs/spec/triangle-reference.md)
  --selftest          the anchors, the layout contract, the import rule and byte equality of --emit
                      with fixtures/qtri/qtri.expected.json
  --emit              print the expected file to standard output

The functions are importable (main guard), so a later judge can reuse them unchanged.
"""

from __future__ import annotations

import argparse
import json
import os
import re
import sys
from fractions import Fraction

HERE = os.path.dirname(os.path.abspath(__file__))
LAYOUT_PATH = os.path.join(HERE, "qtri_layout.inc")
EXPECTED_PATH = os.path.join(HERE, "qtri.expected.json")

CLAIM = "unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest"
PROFILE = "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k"
LEGACY_PROFILE = "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k"
FIRST_FAIL_LEGACY = "FAIL kernel idle pc: got 0x14, want 0x18"
STANDARD_MODULES = ("__future__", "argparse", "fractions", "json", "os", "re", "sys")
M32 = 0xFFFFFFFF
Q16 = 1 << 16
EDGE_OPCODE = 0x08

# Error analysis input (docs/spec/triangle-reference.md, assumption T-A1): the first reciprocal
# estimate is within this relative distance of 2^31 / EY.
DELTA_MAX = Fraction(1, 256)


class ModelError(Exception):
    """An authored input outside the scope the model covers."""


# ---- layout parser ----------------------------------------------------------------------------


def _eval(expr, values, where):
    tokens = re.findall(r"[+-]|[^+\-\s]+", expr)
    total = 0
    sign = 1
    want_term = True
    for token in tokens:
        if token in ("+", "-"):
            if want_term:
                raise ModelError("%s: operator where a term is expected" % where)
            sign = 1 if token == "+" else -1
            want_term = True
            continue
        if not want_term:
            raise ModelError("%s: two terms without an operator" % where)
        if re.fullmatch(r"0[xX][0-9A-Fa-f]+|[1-9][0-9]*|0", token):
            value = int(token, 0)
        elif token in values:
            value = values[token]
        else:
            raise ModelError("%s: unknown term %r" % (where, token))
        total += sign * value
        want_term = False
    if want_term:
        raise ModelError("%s: empty or dangling expression" % where)
    return total


def parse_layout(text=None):
    """Parse qtri_layout.inc: only comment lines and '.equ NAME, VALUE' lines are allowed."""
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


# ---- edge words (the cited layout) -------------------------------------------------------------


def _check_vertex(v):
    x, y = v
    if not (isinstance(x, int) and isinstance(y, int)):
        raise ModelError("vertex %r is not two integers (quarter pixels)" % (v,))
    if not (-8192 <= x <= 8191 and -8192 <= y <= 8191):
        raise ModelError("vertex %r is outside signed 13.2" % (v,))
    if y % 4:
        raise ModelError("vertex %r: Y is not a whole pixel (outside the model's scope)" % (v,))


def sort_vertices(vertices):
    """Sort by Y; equal Y is outside the model's scope (no horizontal edge)."""
    if len(vertices) != 3:
        raise ModelError("a triangle has three vertices")
    for v in vertices:
        _check_vertex(v)
    ordered = sorted(vertices, key=lambda v: v[1])
    if ordered[0][1] == ordered[1][1] or ordered[1][1] == ordered[2][1]:
        raise ModelError("two vertices share a Y (outside the model's scope)")
    return ordered


def edges(vertices):
    """Exact edge description in pixels: top Y, mid Y, low Y, the left flag, X and inverse slopes."""
    v1, v2, v3 = sort_vertices(vertices)
    hx, hy = v3[0] - v1[0], v3[1] - v1[1]
    mx, my = v2[0] - v1[0], v2[1] - v1[1]
    lx, ly = v3[0] - v2[0], v3[1] - v2[1]
    cross = mx * hy - hx * my
    if cross == 0:
        raise ModelError("degenerate triangle (collinear vertices)")
    # The middle vertex right of the major edge H makes H the left end of every span: left flag 1.
    lft = 1 if cross > 0 else 0
    return {
        "sorted": (v1, v2, v3),
        "H": (hx, hy), "M": (mx, my), "L": (lx, ly),
        "cross": cross,
        "lft": lft,
        "YH": Fraction(v1[1], 4), "YM": Fraction(v2[1], 4), "YL": Fraction(v3[1], 4),
        "XH": Fraction(v1[0], 4), "XM": Fraction(v1[0], 4), "XL": Fraction(v2[0], 4),
        "DxHDy": Fraction(hx, hy), "DxMDy": Fraction(mx, my), "DxLDy": Fraction(lx, ly),
    }


def q16(value, name):
    raw = value * Q16
    if raw.denominator != 1:
        raise ModelError("%s = %s is not exact in Q16 (outside the model's scope)" % (name, value))
    raw = int(raw)
    if not -(1 << 31) <= raw < (1 << 31):
        raise ModelError("%s = %s does not fit signed 32-bit Q16" % (name, value))
    return raw & M32


def s11_2(value):
    raw = value * 4
    if raw.denominator != 1 or not -(1 << 13) <= raw < (1 << 13):
        raise ModelError("Y %s is not a 14-bit s11.2 value" % value)
    return int(raw) & 0x3FFF


def edge_packet(vertices):
    """The four words of the edge-only packet (raw opcode 0x08, level 0, tile 0)."""
    e = edges(vertices)
    yl, ym, yh = s11_2(e["YL"]), s11_2(e["YM"]), s11_2(e["YH"])
    w0 = (EDGE_OPCODE << 56) | (e["lft"] << 55) | (yl << 32) | (ym << 16) | yh
    w1 = (q16(e["XL"], "XL") << 32) | q16(e["DxLDy"], "DxLDy")
    w2 = (q16(e["XH"], "XH") << 32) | q16(e["DxHDy"], "DxHDy")
    w3 = (q16(e["XM"], "XM") << 32) | q16(e["DxMDy"], "DxMDy")
    return {"edges": e, "words": [w0, w1, w2, w3]}


# ---- coverage (the 16-sample rule docs/spec/rdp.md states as the core's own policy) --------------

SAMPLE_OFFSETS = (Fraction(1, 8), Fraction(3, 8), Fraction(5, 8), Fraction(7, 8))


def _span(e, sy):
    """Left and right X of the span at sample height sy (None outside [YH, YL))."""
    if not (e["YH"] <= sy < e["YL"]):
        return None
    major = e["XH"] + e["DxHDy"] * (sy - e["YH"])
    if sy < e["YM"]:
        minor = e["XM"] + e["DxMDy"] * (sy - e["YH"])
    else:
        minor = e["XL"] + e["DxLDy"] * (sy - e["YM"])
    return (major, minor) if e["lft"] else (minor, major)


def sample_covered(e, sx, sy):
    span = _span(e, sy)
    return span is not None and span[0] <= sx < span[1]


def pixel_samples(e, x, y):
    return sum(1 for oy in SAMPLE_OFFSETS for ox in SAMPLE_OFFSETS
               if sample_covered(e, x + ox, y + oy))


def covered_pixels(vertices, width, height):
    e = edges(vertices)
    return [(x, y) for y in range(height) for x in range(width) if pixel_samples(e, x, y)]


def row_sets(vertices, width, height):
    pixels = covered_pixels(vertices, width, height)
    return [tuple(x for x, y in pixels if y == row) for row in range(height)]


def row_distances(vertices, width, height):
    """Per pixel row: the least distance from any of its samples to a decision boundary (the Y bounds
    for every sample, and the two span ends for samples inside [YH, YL))."""
    e = edges(vertices)
    result = []
    for y in range(height):
        best = None
        for oy in SAMPLE_OFFSETS:
            sy = y + oy
            cands = [abs(sy - e["YH"]), abs(sy - e["YL"])]
            span = _span(e, sy)
            if span is not None:
                for x in range(width):
                    for ox in SAMPLE_OFFSETS:
                        sx = x + ox
                        cands.append(abs(sx - span[0]))
                        cands.append(abs(sx - span[1]))
            low = min(cands)
            best = low if best is None else min(best, low)
        result.append(best)
    return result


# ---- colours and the combiner word ---------------------------------------------------------------


def rgba5551(color):
    """RGBA8888 to RGBA5551: top five bits of R, G, B; alpha bit set at 128 or above (docs/spec/rdp.md)."""
    r, g, b, a = (color >> 24) & 0xFF, (color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF
    return ((r >> 3) << 11) | ((g >> 3) << 6) | ((b >> 3) << 1) | (1 if a >= 128 else 0)


def combine_word(rgb, alpha):
    """SetCombine (wire byte 0xFC) with the same (A, B, C, D) selectors in both cycles, at the bit
    positions of the Phase 7 raw contract (SGI table 19)."""
    ra, rb, rc, rd = rgb
    aa, ab, ac, ad = alpha
    hi = (0xFC << 24) | (ra << 20) | (rc << 15) | (aa << 12) | (ac << 9) | (ra << 5) | rc
    lo = ((rb << 28) | (rb << 24) | (aa << 21) | (ac << 18) | (rd << 15) | (ab << 12)
          | (ad << 9) | (rd << 6) | (ab << 3) | ad)
    return (hi << 32) | lo


def xy_word(v):
    return ((v[0] & 0xFFFF) << 16) | (v[1] & 0xFFFF)


# ---- tolerance (docs/spec/triangle-reference.md, error analysis) --------------------------------


def _ceil(q):
    return -((-q.numerator) // q.denominator)


def _floor(q):
    return q.numerator // q.denominator


def slope_interval(ex, ey, delta=DELTA_MAX):
    """Derived integer interval of (routine slope - exact slope) in units of 2^-16, for an edge with
    EX, EY in quarter pixels (EY > 0)."""
    if ey <= 0:
        raise ModelError("EY must be positive after sorting")
    if ex == 0:
        return (0, 0)
    s = Fraction(ex, ey)
    bmin = 2 * (1 - delta) - Q16 * delta * delta
    bmax = 4 * (1 + delta)
    if bmin <= 0:
        raise ModelError("first-estimate bound too wide for the analysis")
    tail = Fraction(abs(ex), Q16)
    if s > 0:
        lo = _floor(s * bmin - 1 - tail) + 1
        hi = _ceil(s * bmax) - 1
    else:
        lo = _floor(s * bmax - 1) + 1
        hi = _ceil(s * bmin + tail) - 1
    return (lo, hi)


def tolerances(vertices):
    e = edges(vertices)
    out = {"YL": 0, "YM": 0, "YH": 0, "lft": 0, "XL": 0, "XH": 0, "XM": 0}
    intervals = {}
    for name, key in (("DxHDy", "H"), ("DxMDy", "M"), ("DxLDy", "L")):
        lo, hi = slope_interval(*e[key])
        intervals[name] = (lo, hi)
        out[name] = max(abs(lo), abs(hi))
    return out, intervals


# ---- the guest's inputs, the layout contract ------------------------------------------------------


def guest_vertices(lay, wrong=False):
    a = (lay["QT_VTX_A_X"], lay["QT_VTX_A_Y"])
    b = (lay["QT_VTX_B_X"] + (lay["QT_WRONG_B_DX"] if wrong else 0), lay["QT_VTX_B_Y"])
    c = (lay["QT_VTX_C_X"], lay["QT_VTX_C_Y"])
    return (a, b, c)


def contract_rows(lay):
    """Each authored word of the layout restated from its parts."""
    a, b, c = guest_vertices(lay)
    bw = guest_vertices(lay, wrong=True)[1]
    som = (lay["QT_Q_SOM1_W0"] << 32) | lay["QT_Q_SOM1_W1"]
    return [
        ("vertex A word", lay["QT_Q_TD1_XY"], xy_word(a)),
        ("vertex B word", lay["QT_Q_TD2_XY"], xy_word(b)),
        ("vertex C word", lay["QT_Q_TD3_XY"], xy_word(c)),
        ("wrong vertex B word", lay["QT_Q_TD2_XY_WRONG"], xy_word(bw)),
        ("slot 1 field", lay["QT_TRI_SLOT1"], 0x000),
        ("slot 2 field", lay["QT_TRI_SLOT2"], 0x020),
        ("slot 3 field", lay["QT_TRI_SLOT3"], 0x040),
        ("triangle command low half (opcode 0x08, tile 0)", lay["QT_Q_TRI_W0"] & 0xFFFF, 0x0800),
        ("triangle command id", lay["QT_Q_TRI_W0"] >> 24, 0xDE),
        ("triangle-data command id", lay["QT_Q_TD_CMD"] >> 24, 0xDF),
        ("SetCombine word", (lay["QT_Q_COMBINE_W0"] << 32) | lay["QT_Q_COMBINE_W1"],
         combine_word((15, 15, 31, 3), (7, 7, 7, 3))),
        ("SetPrimColor word", (lay["QT_Q_PRIM_W0"] << 32) | lay["QT_Q_PRIM_W1"],
         (0xFA << 56) | lay["QT_PRIM_RGBA"]),
        ("triangle colour RGBA5551", lay["QT_TRI_COLOUR16"], rgba5551(lay["QT_PRIM_RGBA"])),
        ("clear colour (both halves)", lay["QT_FILL_COLOR"],
         (lay["QT_CLEAR_COLOUR16"] << 16) | lay["QT_CLEAR_COLOUR16"]),
        ("SetOtherModes cycle type one-cycle", (som >> 52) & 3, 0),
        ("SetOtherModes dither selects disabled (3, 3)", (som >> 36) & 0xF, 0xF),
        ("SetOtherModes other bits zero", som & ~((0xFF << 56) | (0xF << 36)) & ((1 << 64) - 1), 0),
        ("SetOtherModes fill cycle type", (lay["QT_Q_SOMFILL_W0"] >> 20) & 3, 3),
        ("SetColorImage RGBA16 and width", lay["QT_Q_CIMG_W0"],
         (0xFF << 24) | (0 << 21) | (2 << 19) | (lay["QT_TARGET_WIDTH"] - 1)),
        ("SetColorImage address", lay["QT_Q_CIMG_W1"], lay["QT_PHYS_TARGET"]),
        ("scissor bounds 16.0 by 16.0 (10.2)", lay["QT_Q_SCISSOREX_W1"],
         ((lay["QT_TARGET_WIDTH"] * 4) << 12) | (lay["QT_TARGET_HEIGHT"] * 4)),
        ("clear inclusive bounds 15.0 by 15.0 (10.2)", lay["QT_Q_CLEAR_W0"],
         (0xF6 << 24) | (((lay["QT_TARGET_WIDTH"] - 1) * 4) << 12) | ((lay["QT_TARGET_HEIGHT"] - 1) * 4)),
        ("target bytes", lay["QT_TARGET_BYTES"], lay["QT_TARGET_WIDTH"] * lay["QT_TARGET_HEIGHT"] * 2),
    ]


def contract_ok(lay):
    return all(got == want for _name, got, want in contract_rows(lay))


# ---- the RDP buffer position of the packet (handler rules of docs/spec/rdpq-stream-cases.md) ---------

# (queued stem, RDP words the overlay leaves in the buffer, reason)
STREAM = (
    ("SOM1", 2, "SetOtherModes: the mode word, then the cached scissor re-emitted"),
    ("CIMG", 2, "SetColorImage: the image word, then SetFillColor from the colour cache"),
    ("SCISSOREX", 1, "SetScissor with exclusive bounds: one SetScissor word, cached"),
    ("SOMFILL", 2, "SetOtherModes: the mode word, then the cached scissor re-emitted"),
    ("SCISSOR", 1, "passthrough"),
    ("FILLCOLOR", 1, "passthrough"),
    ("CLEAR", 1, "passthrough"),
    ("SOM2", 2, "SetOtherModes: the mode word, then the cached scissor re-emitted"),
    ("COMBINE", 1, "passthrough"),
    ("PRIM", 1, "SetPrimColor: saved, then passed through"),
    ("TD1", 0, "triangle data: stored in DMEM only"),
    ("TD2", 0, "triangle data: stored in DMEM only"),
    ("TD3", 0, "triangle data: stored in DMEM only"),
    ("TRI", 4, "triangle: the assembled edge-only packet, 32 bytes"),
    ("SYNCFULL", 1, "passthrough of the SyncFull word"),
)


def packet_index():
    index = 0
    for stem, count, _reason in STREAM:
        if stem == "TRI":
            return index
        index += count
    raise ModelError("no triangle in the stream")


def stream_words():
    return sum(count for _stem, count, _reason in STREAM)


# ---- documents ----------------------------------------------------------------------------------------


def _frac(q):
    return str(q)


def _hex64(value):
    return "0x%016X" % value


def target_rows(lay, vertices):
    w, h = lay["QT_TARGET_WIDTH"], lay["QT_TARGET_HEIGHT"]
    covered = set(covered_pixels(vertices, w, h))
    colour, clear = lay["QT_TRI_COLOUR16"], lay["QT_CLEAR_COLOUR16"]
    rows = []
    for y in range(h):
        rows.append("".join("%04x" % (colour if (x, y) in covered else clear) for x in range(w)))
    return rows


def packet_document(vertices):
    p = edge_packet(vertices)
    e = p["edges"]
    tol, intervals = tolerances(vertices)
    w = p["words"]

    def field(name, raw, value, unit):
        entry = {"name": name, "raw": raw, "value": value, "unit": unit, "tolerance_lsb": tol[name]}
        if name in intervals:
            entry["derived_interval_lsb"] = list(intervals[name])
        return entry

    return [
        {"index": 0, "word": _hex64(w[0]), "fields": [
            {"name": "opcode", "raw": "0x08", "value": "8", "unit": "raw opcode", "tolerance_lsb": 0},
            field("lft", "%d" % e["lft"], "%d" % e["lft"], "flag"),
            field("YL", "0x%04X" % s11_2(e["YL"]), _frac(e["YL"]), "pixel, s11.2"),
            field("YM", "0x%04X" % s11_2(e["YM"]), _frac(e["YM"]), "pixel, s11.2"),
            field("YH", "0x%04X" % s11_2(e["YH"]), _frac(e["YH"]), "pixel, s11.2"),
        ]},
        {"index": 1, "word": _hex64(w[1]), "fields": [
            field("XL", "0x%08X" % (w[1] >> 32), _frac(e["XL"]), "pixel, Q16"),
            field("DxLDy", "0x%08X" % (w[1] & M32), _frac(e["DxLDy"]), "pixel per row, Q16"),
        ]},
        {"index": 2, "word": _hex64(w[2]), "fields": [
            field("XH", "0x%08X" % (w[2] >> 32), _frac(e["XH"]), "pixel, Q16"),
            field("DxHDy", "0x%08X" % (w[2] & M32), _frac(e["DxHDy"]), "pixel per row, Q16"),
        ]},
        {"index": 3, "word": _hex64(w[3]), "fields": [
            field("XM", "0x%08X" % (w[3] >> 32), _frac(e["XM"]), "pixel, Q16"),
            field("DxMDy", "0x%08X" % (w[3] & M32), _frac(e["DxMDy"]), "pixel per row, Q16"),
        ]},
    ]


def expected_document(lay):
    if not contract_ok(lay):
        return None
    verts = guest_vertices(lay)
    wrong = guest_vertices(lay, wrong=True)
    p = edge_packet(verts)
    pw = edge_packet(wrong)
    w, h = lay["QT_TARGET_WIDTH"], lay["QT_TARGET_HEIGHT"]
    start = lay["QT_PHYS_RDPBUF0"]
    idx = packet_index()
    count = stream_words()
    distances = row_distances(verts, w, h)
    tgt = lay["QT_PHYS_TARGET"]
    return {
        "schema": "t64.qtri-expected.v1",
        "claim": CLAIM,
        "note": ("Emitted by fixtures/qtri/qtri_model.py from fixtures/qtri/qtri_layout.inc in exact rational "
                 "arithmetic; the tolerance, the guard band and the hand rows are derived in "
                 "docs/spec/triangle-reference.md. No value comes from an emulator run. Authored independent "
                 "model, partly independent: same layout source family as the core's spec; never hardware "
                 "truth."),
        "profile": PROFILE,
        "judge_rows_first": ["completed", "refusal count", "kernel idle pc"],
        "completed": True,
        "refusal_count": 0,
        "kernel_idle_pc": "0x018",
        "dp_interrupt_count": 1,
        "results_block": {
            "addr": "0x%08X" % lay["QT_PHYS_RESULTS"], "variant": lay["QT_VARIANT_MAIN"],
            "timeout_marker": 0, "done_magic": "0x%08X" % lay["QT_DONE_MAGIC"], "basis": "hand-derived",
        },
        "vertices_quarter_pixels": {
            "sent": [list(v) for v in verts],
            "sorted_by_y": [list(v) for v in edge_packet(verts)["edges"]["sorted"]],
            "cross_mx_hy_minus_hx_my": p["edges"]["cross"],
        },
        "packet": {
            "opcode": "0x08",
            "words": packet_document(verts),
            "pass_rule": "each field: |observed raw - model raw| <= tolerance_lsb; Y fields, lft and opcode exact",
            "basis": "model",
        },
        "rdp_buffer": {
            "start": "0x%08X" % start,
            "packet_index": idx,
            "packet_addr": "0x%08X" % (start + 8 * idx),
            "word_count": count,
            "final_dpc_end": "0x%08X" % (start + 8 * count),
            "basis": "derived (handler rules of docs/spec/rdpq-stream-cases.md)",
        },
        "target": {
            "addr": "0x%08X" % tgt, "width": w, "height": h, "format": "RGBA16",
            "colour": "0x%04X" % lay["QT_TRI_COLOUR16"], "cleared": "0x%04X" % lay["QT_CLEAR_COLOUR16"],
            "written_count": len(covered_pixels(verts, w, h)),
            "guard_band": "0",
            "rows": [{"y": y, "hex": row} for y, row in enumerate(target_rows(lay, verts))],
            "basis": "model",
        },
        "row_min_sample_distance": [_frac(d) for d in distances],
        "guards": [
            {"name": "before", "addr": "0x%08X" % (tgt - 4), "hex": "%08x" % lay["QT_GUARD_BEFORE"],
             "basis": "hand-derived"},
            {"name": "after", "addr": "0x%08X" % (tgt + lay["QT_TARGET_BYTES"]),
             "hex": "%08x" % lay["QT_GUARD_AFTER"], "basis": "hand-derived"},
        ],
        "controls": {
            "wrong_vertex": {
                "symbol": "QTRI_WRONG_VERTEX",
                "vertex_b": list(wrong[1]),
                "words": [_hex64(x) for x in pw["words"]],
                "first_differing_word": next(i for i in range(4) if pw["words"][i] != p["words"][i]),
                "written_count": len(covered_pixels(wrong, w, h)),
                "basis": "model",
            },
            "earlier_id": {"profile": LEGACY_PROFILE, "first_failing_row": FIRST_FAIL_LEGACY,
                           "basis": "hand-derived"},
        },
    }


# ---- selftest -----------------------------------------------------------------------------------------

R7 = ((32, 0), (0, 16), (32, 32))
RIGHT = ((8, 0), (0, 16), (32, 32))
MIRROR = ((0, 0), (32, 16), (0, 32))


def _r(lo, hi):
    return tuple(range(lo, hi + 1))


def anchor_cases():
    """Hand-derived rows (arithmetic in docs/spec/triangle-reference.md)."""

    def words(v):
        return tuple(edge_packet(v)["words"])

    return [
        ("R-7 triangle words W0..W3", lambda: words(R7),
         (0x0800002000100000, 0x0000000000020000, 0x0008000000000000, 0x00080000FFFE0000)),
        ("R-7 triangle rows 0..7 (8 by 8)", lambda: row_sets(R7, 8, 8),
         [(6, 7), _r(4, 7), _r(2, 7), _r(0, 7), _r(0, 7), _r(2, 7), _r(4, 7), (6, 7)]),
        ("R-7 triangle written pixels in 16 by 16", lambda: len(covered_pixels(R7, 16, 16)), 40),
        ("R-7 triangle least sample distance, rows 0..8", lambda: row_distances(R7, 16, 16)[:9],
         [Fraction(1, 8)] * 9),
        ("right triangle words W0..W3", lambda: words(RIGHT),
         (0x0800002000100000, 0x0000000000020000, 0x000200000000C000, 0x00020000FFFF8000)),
        ("right triangle rows 0..7 (8 by 8)", lambda: row_sets(RIGHT, 8, 8),
         [(1, 2), _r(1, 3), _r(0, 4), _r(0, 4), _r(0, 5), _r(2, 6), _r(4, 7), (6, 7)]),
        ("mirrored triangle words W0..W3", lambda: words(MIRROR),
         (0x0880002000100000, 0x00080000FFFE0000, 0x0000000000000000, 0x0000000000020000)),
        ("mirrored triangle rows 0..7 (8 by 8)", lambda: row_sets(MIRROR, 8, 8),
         [(0, 1), _r(0, 3), _r(0, 5), _r(0, 7), _r(0, 7), _r(0, 5), _r(0, 3), (0, 1)]),
        ("wrong-vertex words W0..W3 (B moved to (8, 16))",
         lambda: words(((32, 0), (8, 16), (32, 32))),
         (0x0800002000100000, 0x0002000000018000, 0x0008000000000000, 0x00080000FFFE8000)),
        ("slope interval DxMDy, EX -32, EY 16", lambda: slope_interval(-32, 16), (-9, -2)),
        ("slope interval DxLDy, EX 32, EY 16", lambda: slope_interval(32, 16), (1, 8)),
        ("slope interval DxHDy, EX 0, EY 32", lambda: slope_interval(0, 32), (0, 0)),
        ("SetCombine primitive word", lambda: combine_word((15, 15, 31, 3), (7, 7, 7, 3)),
         0xFCFFFFFFFFFDF6FB),
        ("RGBA5551 of 0x00FF00FF", lambda: rgba5551(0x00FF00FF), 0x07C1),
        ("packet position in the RDP buffer (words before it, words in all)",
         lambda: (packet_index(), stream_words()), (14, 19)),
    ]


def full_cases(lay):
    def file_equal():
        doc = expected_document(lay)
        if doc is None:
            return None
        with open(EXPECTED_PATH, encoding="utf-8") as handle:
            return handle.read() == _dump(doc)

    def imports_ok():
        with open(os.path.abspath(__file__), encoding="utf-8") as handle:
            names = re.findall(r"^(?:from|import)\s+([A-Za-z_][A-Za-z0-9_]*)", handle.read(), re.M)
        return sorted(set(names)) == sorted(STANDARD_MODULES)

    def bad_contract():
        return [name for name, got, want in contract_rows(lay) if got != want]

    return anchor_cases() + [
        ("layout contract: every authored word equals its restated parts", bad_contract, []),
        ("guest triangle is the R-7 triangle", lambda: guest_vertices(lay), R7),
        ("imports: the Python standard library only", imports_ok, True),
        ("fixtures/qtri/qtri.expected.json equals --emit byte for byte", file_equal, True),
    ]


def _fmt(value):
    if isinstance(value, bool):
        return repr(value)
    if isinstance(value, int):
        return "0x%X" % value
    if isinstance(value, Fraction):
        return str(value)
    if isinstance(value, tuple):
        return "(" + ", ".join(_fmt(v) for v in value) + ")"
    if isinstance(value, list):
        return "[" + ", ".join(_fmt(v) for v in value) + "]"
    return repr(value)


def selftest(anchors_only):
    cases = anchor_cases() if anchors_only else full_cases(parse_layout())
    failed = 0
    for name, func, want in cases:
        try:
            got = func()
        except (ModelError, TypeError, KeyError, IndexError, ValueError, OSError,
                ZeroDivisionError, StopIteration) as exc:
            got = "error: %s" % exc
        if got == want:
            print("ok   %s" % name)
        else:
            failed += 1
            print("FAIL %s: got %s, want %s" % (name, _fmt(got), _fmt(want)))
    label = "anchors" if anchors_only else "selftest"
    if failed:
        print("qtri model %s: %d of %d FAILED" % (label, failed, len(cases)))
        return 1
    print("qtri model %s: PASS (%d cases)" % (label, len(cases)))
    return 0


def _dump(obj):
    return json.dumps(obj, indent=1) + "\n"


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--selftest-anchors", action="store_true")
    group.add_argument("--selftest", action="store_true")
    group.add_argument("--emit", action="store_true")
    args = parser.parse_args(argv)
    if args.selftest_anchors:
        return selftest(True)
    if args.selftest:
        return selftest(False)
    doc = expected_document(parse_layout())
    if doc is None:
        print("qtri model: the layout contract fails; nothing to emit", file=sys.stderr)
        return 1
    sys.stdout.write(_dump(doc))
    return 0


if __name__ == "__main__":
    sys.exit(main())
