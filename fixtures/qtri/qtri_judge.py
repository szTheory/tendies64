#!/usr/bin/env python3
"""Judge of the triangle observer records (Phase 15, plan 15-09, VID-10).

Claim wording: unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest

This file holds no expectation. Every expected value comes from fixtures/qtri/qtri.expected.json, read
unchanged, and from fixtures/qtri/qtri_model.py (imported unchanged; it parses
fixtures/qtri/qtri_layout.inc). The model, the hand rows, the written tolerance and the expected file were
committed before the triangle guest existed (the qtri model and expectations commits are recorded in
docs/evidence/phase13-bases.txt). This module only maps the observer record written by
core/tests/test_qtri_observer.c onto those values and prints one line per criterion, in a fixed order:
'PASS <row>' or 'FAIL <row>: got <x>, want <y>'.

The field positions below are the cited layout of docs/spec/triangle-reference.md (the Phase 7 raw
contract word table); they are checked against the expected file's own words before any record is judged.

Values recorded from a run (the packet fields' differences from the model, ticks, counts, the digest,
observer DPC samples and the IMEM destinations) are printed only on lines beginning 'regression pin';
they never decide a PASS row.

Modes:
  --check RECORD                       judge the record of the accepted ROM on the v1.3 family;
                                       exit 1 on any FAIL row or regression pin drift
  --check-controls MAIN WRONG LEGACY   prove the doctored copies of MAIN are flagged by their own rows,
                                       WRONG fails the accepted-ROM judge and LEGACY is RED in the way
                                       named in advance; exit 1 when a control is not satisfied
"""

from __future__ import annotations

import argparse
import copy
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
sys.dont_write_bytecode = True
import qtri_model as model  # noqa: E402  (imported unchanged)

RECORD_SCHEMA = "t64.qtri-record.v1"
FAMILY_PROFILE = model.PROFILE
IDLE_ROW = "kernel idle pc"

# Field positions of the edge packet (cited layout; docs/spec/triangle-reference.md, "Sources"):
# (word index, field name, high bit, width, signed). Y fields are 14-bit s11.2, the X and slope fields
# signed 32-bit Q16 (the D-11 policy).
FIELD_BITS = {
    "opcode": (0, 61, 6, False),
    "lft": (0, 55, 1, False),
    "YL": (0, 45, 14, False),
    "YM": (0, 29, 14, False),
    "YH": (0, 13, 14, False),
    "XL": (1, 63, 32, True),
    "DxLDy": (1, 31, 32, True),
    "XH": (2, 63, 32, True),
    "DxHDy": (2, 31, 32, True),
    "XM": (3, 63, 32, True),
    "DxMDy": (3, 31, 32, True),
}
# The fixed print order: the opcode and the left flag, the Y fields, the X fields, the three slopes.
FIELD_ORDER = ("opcode", "lft", "YL", "YM", "YH", "XL", "XH", "XM", "DxLDy", "DxHDy", "DxMDy")


class JudgeError(Exception):
    """The expected file and the field positions disagree (never a run result)."""


def load_expected():
    with open(model.EXPECTED_PATH, encoding="utf-8") as handle:
        return json.load(handle)


def _field(word, name):
    _index, high, width, signed = FIELD_BITS[name]
    raw = (word >> (high - width + 1)) & ((1 << width) - 1)
    value = raw - (1 << width) if signed and raw >> (width - 1) else raw
    return raw, value, width


def _field_mask(name):
    _index, high, width, _signed = FIELD_BITS[name]
    return ((1 << width) - 1) << (high - width + 1)


def expected_fields(exp):
    """{name: (word index, raw, signed value, tolerance)} from the expected file, cross-checked."""
    fields = {}
    words = {}
    for entry in exp["packet"]["words"]:
        words[entry["index"]] = int(entry["word"], 16)
        for f in entry["fields"]:
            name = f["name"]
            if name not in FIELD_BITS or FIELD_BITS[name][0] != entry["index"]:
                raise JudgeError("expected field %s is not at a known position of word %d"
                                 % (name, entry["index"]))
            raw, value, _width = _field(words[entry["index"]], name)
            if raw != int(f["raw"], 0):
                raise JudgeError("expected field %s raw %s disagrees with its word %s"
                                 % (name, f["raw"], entry["word"]))
            fields[name] = (entry["index"], raw, value, int(f["tolerance_lsb"]))
    if set(fields) != set(FIELD_BITS):
        raise JudgeError("expected file fields %r differ from the cited positions" % sorted(fields))
    return fields, words


def _u32(hex_text, offset):
    if not hex_text or len(hex_text) < (offset + 4) * 2:
        return None
    return int(hex_text[offset * 2:offset * 2 + 8], 16)


def _h32(value):
    return "missing" if value is None else "0x%08X" % value


def packet_words(obj):
    """The four packet words the observer located, or None."""
    words = ((obj.get("packet") or {}).get("words")) or ""
    if len(words) != 64:
        return None
    return [int(words[16 * i:16 * i + 16], 16) for i in range(4)]


def field_differences(obj, exp=None):
    """{name: observed raw minus model raw in LSB of the field} for the located packet, or None."""
    exp = exp or load_expected()
    fields, _words = expected_fields(exp)
    got = packet_words(obj)
    if got is None:
        return None
    out = {}
    for name in FIELD_ORDER:
        index, _raw, value, _tol = fields[name]
        _graw, gvalue, _width = _field(got[index], name)
        out[name] = gvalue - value
    return out


def _describe_row(hex_row, cleared):
    """'0x07c1 at x 6,7; rest 0x0001' for one RGBA16 row in hex."""
    values = {}
    for x in range(len(hex_row) // 4):
        pixel = hex_row[4 * x:4 * x + 4]
        values.setdefault(pixel, []).append(x)
    parts = []
    for pixel in sorted(values):
        if pixel == cleared:
            continue
        parts.append("0x%s at x %s" % (pixel, ",".join(str(x) for x in values[pixel])))
    parts.append("rest 0x%s" % cleared if cleared in values else "no 0x%s" % cleared)
    return "; ".join(parts)


def judge_record(obj):
    """The accepted-ROM judge: a list of (row, None) for PASS or (row, (got, want)) for FAIL."""
    exp = load_expected()
    lay = model.parse_layout()
    fields, words = expected_fields(exp)
    rows = []
    block = obj.get("results_block") or ""

    def row(name, failure):
        rows.append((name, failure))

    # judge_rows_first of the expected file: completed, refusal count, kernel idle pc (in that order).
    if exp["judge_rows_first"] != ["completed", "refusal count", IDLE_ROW]:
        raise JudgeError("judge_rows_first %r" % exp["judge_rows_first"])
    row("completed", None if obj.get("completed") is exp["completed"] else
        ("completed %r, stop reason %r" % (obj.get("completed"), obj.get("stop_reason")),
         json.dumps(exp["completed"])))
    ref = obj.get("refusals") or {}
    count = ref.get("count")
    row("refusal count", None if count == exp["refusal_count"] else
        ("%r (kinds %r, first RSP %r, RDP %r)" % (count, ref.get("kinds"), ref.get("first"), ref.get("rdp")),
         "%d" % exp["refusal_count"]))
    halt = obj.get("first_halt")
    want_pc = int(exp["kernel_idle_pc"], 16)
    if halt is None:
        row(IDLE_ROW, ("no halt", "0x%x" % want_pc))
    else:
        row(IDLE_ROW, None if halt.get("pc") == want_pc else ("0x%x" % halt.get("pc"), "0x%x" % want_pc))

    rb = exp["results_block"]
    got = (_u32(block, lay["R_VARIANT"]), _u32(block, lay["R_TIMEOUT"]), _u32(block, lay["R_DONE"]))
    want = (rb["variant"], rb["timeout_marker"], int(rb["done_magic"], 16))
    row("guest schedule done (variant, no timeout marker, done magic)", None if got == want else
        ("variant %r, timeout marker %r, done %s" % (got[0], got[1], _h32(got[2])),
         "variant %d, timeout marker %d, done %s" % (want[0], want[1], _h32(want[2]))))

    # The packet: its position in the RDP buffer, then field by field.
    buf = exp["rdp_buffer"]
    packet = obj.get("packet") or {}
    got_pos = (packet.get("index"), packet.get("addr"), packet.get("count"))
    want_pos = (buf["packet_index"], int(buf["packet_addr"], 16), 1)
    row("one triangle packet in the RDP buffer, at index %d (%s)" % (buf["packet_index"], buf["packet_addr"]),
        None if got_pos == want_pos else
        ("index %r, address %s, %r triangle command words" % (
            got_pos[0], "missing" if got_pos[1] is None else "0x%08X" % got_pos[1], got_pos[2]),
         "index %d, address %s, 1 triangle command word" % (want_pos[0], buf["packet_addr"])))
    got_words = packet_words(obj)
    for name in FIELD_ORDER:
        index, raw, value, tol = fields[name]
        _wi, high, width, signed = FIELD_BITS[name]
        label = "%s (word %d bits %d..%d)" % (name, index, high, high - width + 1)
        digits = (width + 3) // 4
        want_text = "0x%0*X" % (digits, raw)
        if got_words is None:
            row(label, ("no packet", want_text))
            continue
        graw, gvalue, _w = _field(got_words[index], name)
        diff = gvalue - value
        if tol == 0:
            row(label + " exact", None if diff == 0 else
                ("0x%0*X (%+d LSB)" % (digits, graw, diff), want_text + " exactly"))
        else:
            row(label + " within %d LSB" % tol, None if abs(diff) <= tol else
                ("0x%0*X (%+d LSB)" % (digits, graw, diff), "%s within %d LSB" % (want_text, tol)))
    rest_mask = ~sum(_field_mask(n) for n in FIELD_BITS if FIELD_BITS[n][0] == 0) & ((1 << 64) - 1)
    want_rest = words[0] & rest_mask
    if got_words is None:
        row("word 0 level, tile and reserved bits exact", ("no packet", "0x%016X" % want_rest))
    else:
        got_rest = got_words[0] & rest_mask
        row("word 0 level, tile and reserved bits exact", None if got_rest == want_rest else
            ("0x%016X" % got_rest, "0x%016X" % want_rest))

    # The pixels: every row of the 16 by 16 target exactly (guard band 0), then the guard words.
    target = exp["target"]
    width = target["width"]
    cleared = target["cleared"][2:].lower()
    pix = (obj.get("pixels") or {}).get("hex") or ""
    row_chars = width * 4
    for want_row in target["rows"]:
        y = want_row["y"]
        got_row = pix[y * row_chars:(y + 1) * row_chars]
        name = "pixel row %d" % y
        if got_row == want_row["hex"]:
            row(name, None)
        elif len(got_row) != row_chars:
            row(name, ("%d bytes" % (len(got_row) // 2), _describe_row(want_row["hex"], cleared)))
        else:
            first = [x for x in range(width) if got_row[4 * x:4 * x + 4] != want_row["hex"][4 * x:4 * x + 4]][0]
            row(name, ("%s (first difference at x %d)" % (_describe_row(got_row, cleared), first),
                       _describe_row(want_row["hex"], cleared)))
    pixels = obj.get("pixels") or {}
    for guard in exp["guards"]:
        got_guard = pixels.get("guard_" + guard["name"])
        row("guard %s at %s unchanged" % (guard["name"], guard["addr"]),
            None if got_guard == guard["hex"] else (got_guard or "missing", guard["hex"]))

    dp = obj.get("dp_interrupts") or {}
    row("DP interrupt count", None if dp.get("count") == exp["dp_interrupt_count"] else
        ("%r" % dp.get("count"), "%d" % exp["dp_interrupt_count"]))

    # Final DPC rows: END at the end of the stream, CURRENT there too (the stream consumed), and the
    # word after the stream keeps the authored fill of the buffer.
    final = (obj.get("dpc_samples") or {}).get("final") or {}
    want_end = int(buf["final_dpc_end"], 16)
    for key in ("end", "current"):
        got_value = final.get(key)
        row("final DPC %s (observer)" % key.upper(), None if got_value == want_end else
            (_h32(got_value), _h32(want_end)))
    window = (obj.get("rdp_buffer") or {}).get("window") or ""
    offset = want_end - int(buf["start"], 16)
    got_after = window[offset * 2:offset * 2 + 8] if len(window) >= offset * 2 + 8 else None
    want_after = "%08x" % lay["QT_RDPBUF_FILL"]
    row("RDP buffer word after the stream at %s keeps the authored fill" % _h32(want_end),
        None if got_after == want_after else (got_after or "missing", want_after))

    dmas = obj.get("sp_dma") or []
    covering = [d for d in dmas if d.get("imem") and d.get("dram_to_sp") and (
        d.get("pc_covered_running_ticks") or
        (not d.get("rsp_halted") and
         d["internal_start"] <= d["rsp_pc"] < d["internal_start"] + d["payload_bytes"]))]
    row("every IMEM destination outside the PC at issue",
        None if dmas and not covering else
        ("no descriptor logged" if not dmas else
         "%d covering (first at tick %r, destination 0x%x, PC 0x%x)" % (
             len(covering), covering[0]["tick"], covering[0]["internal_start"], covering[0]["rsp_pc"]),
         "none while the RSP runs"))
    text_end = lay["QT_IMEM_TEXT_END"]
    jrs = obj.get("jr_targets") or []
    outside = [j for j in jrs if not 0 <= j["target"] < text_end]
    row("JR targets inside the loaded text",
        None if jrs and not outside and obj.get("jr_overflow") == 0 else
        ("%d targets, %d outside, overflow %r" % (len(jrs), len(outside), obj.get("jr_overflow")),
         "every target below 0x%x" % text_end))
    limit = obj.get("rdram_bytes") or 0
    first_run = obj.get("rsp_first_run_tick") or 0
    issued = [d for d in dmas if first_run and d["tick"] >= first_run]
    bad_spans = [d for d in issued if d["dram_start"] % 8 or d["dram_end"] > limit or
                 d["dram_end"] <= d["dram_start"]]
    row("SP DMA RDRAM spans after kernel start inside RDRAM and 8-aligned",
        None if issued and not bad_spans else
        ("%d descriptors, %d bad spans" % (len(issued), len(bad_spans)), "at least one, none bad"))
    row("SP DMA log complete", None if obj.get("sp_dma_overflow") == 0 and dmas else
        ("%d logged, overflow %r" % (len(dmas), obj.get("sp_dma_overflow")), "every descriptor logged"))
    return rows


def observed_lines(obj):
    """Run values printed for the record; every line begins 'regression pin' and none is asserted."""
    lines = []
    head = "regression pin observation (not asserted, never an expectation): "
    diffs = field_differences(obj)
    if diffs is not None:
        lines.append(head + "packet field differences from the model in LSB: " +
                     ", ".join("%s %+d" % (name, diffs[name]) for name in FIELD_ORDER))
    for number, s in enumerate(((obj.get("dpc_samples") or {}).get("syncfull")) or [], 1):
        lines.append(head + "DPC at SyncFull completion %d: START 0x%08X END 0x%08X CURRENT 0x%08X "
                     "STATUS 0x%03X" % (number, s["start"], s["end"], s["current"], s["status"]))
    for number, s in enumerate((obj.get("dp_interrupts") or {}).get("edges") or [], 1):
        lines.append(head + "MI DP rising edge %d: DPC CURRENT 0x%08X STATUS 0x%03X, SP status & 0x300 = "
                     "0x%03X" % (number, s["current"], s["status"], s["sp_status"] & 0x300))
    imem = sorted(set((d["internal_start"], d["payload_bytes"], d["rsp_pc"], bool(d["rsp_halted"]))
                      for d in obj.get("sp_dma") or [] if d.get("imem") and d.get("dram_to_sp")))
    for start, length, pc, halted in imem:
        lines.append(head + "IMEM destination 0x%03X length %d, PC at issue 0x%03X, RSP %s" % (
            start, length, pc, "halted" if halted else "running"))
    jrs = obj.get("jr_targets") or []
    if jrs:
        lines.append(head + "%d distinct JR or JALR (PC, target) pairs, targets 0x%03X..0x%03X" % (
            len(jrs), min(j["target"] for j in jrs), max(j["target"] for j in jrs)))
    counts = obj.get("rdp_counts") or {}
    lines.append(head + "RDP commands %r, fills %r, SyncFull completions %r" % (
        counts.get("commands"), counts.get("fills"), counts.get("fullsyncs")))
    return lines


# Regression pins of the accepted ROM on the provisional si-v3-s32k id, recorded after the first
# passing run (plan 15-09). They are never expectations: they are asserted separately from the contract
# rows and re-recorded with a reason when behaviour lands (never cross-phase evidence). The field
# differences are the observed raw minus the model raw; the contract rows above judge them against the
# written tolerance, the pin only detects a change.
REGRESSION_PINS = {
    "completion_tick": 560060,
    "syncfull_ticks": [559758],
    "dp_interrupt_ticks": [559758],
    "sp_dma_count": 32,
    "digest": "a3306f5e217b04edae24807472460c2082e83ab59fcf0818f49e448589178a04",
    "field_differences_lsb": {"opcode": 0, "lft": 0, "YL": 0, "YM": 0, "YH": 0, "XL": 0, "XH": 0, "XM": 0,
                              "DxLDy": 6, "DxHDy": 0, "DxMDy": -7},
}


def pin_lines(obj, table=None):
    """Lines that all begin 'regression pin'; the second value says whether a recorded pin drifted."""
    if table is None:
        table = REGRESSION_PINS
    pins = dict(obj.get("pins") or {})
    diffs = field_differences(obj)
    if diffs is not None:
        pins["field_differences_lsb"] = dict((name, diffs[name]) for name in FIELD_ORDER)
    lines = []
    drift = 0
    assert_pins = obj.get("profile") == FAMILY_PROFILE and table
    for key in sorted(k for k in pins if k != "label"):
        got = pins[key]
        if assert_pins and key in table:
            want = table[key]
            if got == want:
                lines.append("regression pin %s = %s (matches the recorded pin)" % (
                    key, json.dumps(got, sort_keys=True)))
            else:
                drift += 1
                lines.append("regression pin DRIFT %s: recorded %s, observed %s (a pin, not an "
                             "expectation: re-record it with the reason)" % (
                                 key, json.dumps(want, sort_keys=True), json.dumps(got, sort_keys=True)))
        else:
            lines.append("regression pin %s = %s (recorded on this run, %s)" % (
                key, json.dumps(got, sort_keys=True), obj.get("profile")))
    return lines, drift


def render(rows):
    lines = []
    for name, failure in rows:
        if failure is None:
            lines.append("PASS %s" % name)
        else:
            lines.append("FAIL %s: got %s, want %s" % (name, failure[0], failure[1]))
    return lines


def _load(path):
    with open(path, encoding="utf-8") as handle:
        return json.load(handle)


def run_check(path):
    obj = _load(path)
    if obj.get("schema") != RECORD_SCHEMA:
        print("FAIL record schema: got %r, want %r" % (obj.get("schema"), RECORD_SCHEMA))
        return 1
    rows = judge_record(obj)
    for line in render(rows):
        print(line)
    bad = sum(1 for _, failure in rows if failure is not None)
    print("qtri record %s" % ("FAIL (%d criteria)" % bad if bad else "PASS"))
    print("regression pin section: values recorded from a run on a provisional id, asserted apart from "
          "the contract rows above; they are pins, never expectations")
    for line in observed_lines(obj):
        print(line)
    lines, drift = pin_lines(obj)
    for line in lines:
        print(line)
    return 1 if bad or drift else 0


def legacy_verdict(obj):
    """(ok, reason): the earlier id is RED only in the way named in advance in the reference document."""
    exp = load_expected()
    named = exp["controls"]["earlier_id"]["first_failing_row"]
    rows = judge_record(obj)
    fails = [line for line in render(rows) if line.startswith("FAIL")]
    status = dict((name, failure is None) for name, failure in rows)
    problems = []
    if obj.get("profile") != exp["controls"]["earlier_id"]["profile"]:
        problems.append("profile %r" % obj.get("profile"))
    if named != model.FIRST_FAIL_LEGACY:
        problems.append("the expected file and the model name different rows")
    if not fails or fails[0] != named:
        problems.append("first FAIL line %r" % (fails[0] if fails else None))
    for name in ("completed", "refusal count"):
        if not status.get(name):
            problems.append("%s not PASS" % name)
    return not problems, "; ".join(problems)


def run_controls(main_path, wrong_path, legacy_path):
    main_obj, wrong_obj, legacy_obj = (_load(path) for path in (main_path, wrong_path, legacy_path))
    exp = load_expected()
    fields, _words = expected_fields(exp)
    results = []

    main_rows = judge_record(main_obj)
    results.append(("the undoctored main record is not flagged",
                    all(failure is None for _, failure in main_rows)))
    base = set(name for name, failure in main_rows if failure is not None)
    names = [name for name, _ in main_rows]

    def doctor(change):
        """Flagged row names of a doctored copy of MAIN, or None when MAIN cannot be doctored."""
        doctored = copy.deepcopy(main_obj)
        try:
            change(doctored)
        except (KeyError, IndexError, TypeError, ValueError):
            return None
        return [name for name, failure in judge_record(doctored) if failure is not None]

    # One slope beyond its tolerance: DxLDy set to the model value plus the tolerance plus one LSB.
    slope = "DxLDy"
    s_index, s_raw, s_value, s_tol = fields[slope]
    slope_row = [n for n in names if n.startswith(slope + " ")][0]

    def slope_beyond(obj):
        words = obj["packet"]["words"]
        word = int(words[16 * s_index:16 * s_index + 16], 16)
        _i, high, width, _signed = FIELD_BITS[slope]
        shift = high - width + 1
        raw = (s_value + s_tol + 1) & ((1 << width) - 1)
        word = (word & ~(((1 << width) - 1) << shift)) | (raw << shift)
        obj["packet"]["words"] = words[:16 * s_index] + "%016x" % word + words[16 * s_index + 16:]

    pixel_row = "pixel row 3"
    count_row = "DP interrupt count"

    def one_pixel(obj):
        width = exp["target"]["width"]
        raw = bytearray(bytes.fromhex(obj["pixels"]["hex"]))
        raw[2 * (3 * width + 9) + 1] ^= 0x02
        obj["pixels"]["hex"] = bytes(raw).hex()

    def interrupt_count(obj):
        obj["dp_interrupts"]["count"] = obj["dp_interrupts"]["count"] + 1

    flagged = doctor(slope_beyond)
    results.append(("doctored record (%s = model + %d LSB, one beyond its tolerance) gives exactly one FAIL, "
                    "'%s' [%s]" % (slope, s_tol + 1, slope_row, ", ".join(flagged or [])),
                    flagged == [slope_row]))
    flagged = doctor(one_pixel)
    results.append(("doctored record (one pixel, x 9 y 3) gives exactly one FAIL, '%s' [%s]"
                    % (pixel_row, ", ".join(flagged or [])), flagged == [pixel_row]))
    flagged = doctor(interrupt_count)
    results.append(("doctored record (DP interrupt count plus one, nothing else) gives exactly one FAIL, "
                    "'%s' [%s]" % (count_row, ", ".join(flagged or [])), flagged == [count_row]))

    wrong_word = exp["controls"]["wrong_vertex"]["first_differing_word"]
    xl_row = [n for n in names if n.startswith("XL (word %d " % wrong_word)][0]
    wrong_flagged = [name for name, failure in judge_record(wrong_obj) if failure is not None]
    results.append(("wrong vertex: the accepted-ROM judge reports FAIL, including '%s' [%s]"
                    % (xl_row, ", ".join(wrong_flagged)),
                    bool(wrong_flagged) and xl_row in wrong_flagged))

    ok, why = legacy_verdict(legacy_obj)
    results.append(("earlier id: first FAIL line '%s', completed and refusal count PASS%s"
                    % (exp["controls"]["earlier_id"]["first_failing_row"], " [%s]" % why if why else ""),
                    ok))
    bad = 0
    for name, ok in results:
        print("%s %s" % ("PASS" if ok else "FAIL", name))
        bad += 0 if ok else 1
    print("qtri controls %s" % ("FAIL (%d)" % bad if bad else "PASS"))
    return 1 if bad else 0


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--check")
    parser.add_argument("--check-controls", nargs=3, metavar=("MAIN", "WRONG", "LEGACY"))
    args = parser.parse_args(argv)
    if args.check:
        return run_check(args.check)
    if args.check_controls:
        return run_controls(*args.check_controls)
    parser.print_usage(sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
