#!/usr/bin/env python3
"""Judge of the rdpq observer records (Phase 15, plan 15-04, VID-09).

Claim wording: unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest

This file holds no expectation. Every expected value comes from fixtures/qrdpq/qrdpq.stream.json and
fixtures/qrdpq/qrdpq.expected.json, read unchanged, and the results-block offsets from
fixtures/qrdpq/qrdpq_checker.py (imported unchanged; it parses fixtures/qrdpq/qrdpq_layout.inc). All
three were committed before any run of the rdpq overlay (the checker and expectations commits are
recorded in docs/evidence/phase13-bases.txt). This module only maps the observer record written by
core/tests/test_qrdpq_observer.c onto those values and prints one line per criterion, in a fixed
order: 'PASS <row>' or 'FAIL <row>: got <x>, want <y>'.

Values recorded from a run are printed only on lines beginning 'regression pin'; they never decide a
PASS row. Lines beginning 'observation' are informative and never pass criteria.

Modes:
  --check RECORD                       judge the record of the accepted ROM on the v1.3 family;
                                       exit 1 on any FAIL row or regression pin drift
  --check-controls MAIN WRONG LEGACY   prove the doctored copies of MAIN are flagged by their own rows,
                                       WRONG fails the accepted-ROM checker and LEGACY is RED in the
                                       way named in advance; exit 1 when a control is not satisfied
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
import qrdpq_checker as checker  # noqa: E402  (imported unchanged)

RECORD_SCHEMA = "t64.qrdpq-record.v1"
FAMILY_PROFILE = checker.PROFILE
IDLE_ROW = "kernel idle pc"


def load_literals():
    with open(checker.STREAM_PATH, encoding="utf-8") as handle:
        stream = json.load(handle)
    with open(checker.EXPECTED_PATH, encoding="utf-8") as handle:
        expected = json.load(handle)
    return stream, expected


def _u32(hex_text, offset):
    if not hex_text or len(hex_text) < (offset + 4) * 2:
        return None
    return int(hex_text[offset * 2:offset * 2 + 8], 16)


def _u64(hex_text, offset):
    if not hex_text or len(hex_text) < (offset + 8) * 2:
        return None
    return int(hex_text[offset * 2:offset * 2 + 16], 16)


def _h32(value):
    return "missing" if value is None else "0x%08X" % value


def _first_pixel_diff(got_hex, want_hex, width, first_y=0):
    """First differing RGBA16 pixel as (got, want) text, or None; rows are counted from first_y."""
    if len(got_hex) != len(want_hex):
        return ("%d bytes" % (len(got_hex) // 2), "%d bytes" % (len(want_hex) // 2))
    bad = [i for i in range(0, len(want_hex), 4) if got_hex[i:i + 4] != want_hex[i:i + 4]]
    if not bad:
        return None
    pixel = bad[0] // 4
    return ("0x%s at x %d y %d (%d differing pixels)" % (got_hex[bad[0]:bad[0] + 4], pixel % width,
                                                        first_y + pixel // width, len(bad)),
            "0x%s" % want_hex[bad[0]:bad[0] + 4])


def judge_record(obj):
    """The accepted-ROM checker: a list of (row, None) for PASS or (row, (got, want)) for FAIL."""
    stream, exp = load_literals()
    lay = checker.parse_layout()
    rows = []
    block = obj.get("results_block") or ""

    def row(name, failure):
        rows.append((name, failure))

    # judge_rows_first of the expected file: completed, refusal count, kernel idle pc (in that order).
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

    buf = obj.get("rdp_buffer") or {}
    window = buf.get("window") or ""
    for entry in stream["words"]:
        index = entry["index"]
        name = "RDP buffer word %d at %s (%s, %s, %s)" % (index, entry["addr"], entry["label"],
                                                          entry["command"], entry["source"])
        got_word = _u64(window, 8 * index)
        want_word = int(entry["word"], 16)
        row(name, None if got_word == want_word else
            ("missing" if got_word is None else "0x%016X" % got_word, "0x%016X" % want_word))
    after = exp["rdp_buffer"]["after"]
    offset = int(after["addr"], 16) - int(exp["rdp_buffer"]["start"], 16)
    got_after = window[offset * 2:offset * 2 + 8] if len(window) >= offset * 2 + 8 else None
    row("RDP buffer word after the stream at %s keeps the fill" % after["addr"],
        None if got_after == after["hex"] else (got_after or "missing", after["hex"]))

    target = exp["target"]
    width = target["width"]
    pix = (obj.get("pixels") or {}).get("hex") or ""
    row_chars = width * 4
    for want_row in target["rows"]:
        if want_row["basis"] != "hand-derived":
            continue
        y = want_row["y"]
        got_row = pix[y * row_chars:(y + 1) * row_chars]
        name = "pixel row %d (hand-derived anchor)" % y
        row(name, _first_pixel_diff(got_row, want_row["hex"], width, y))
    want_all = "".join(r["hex"] for r in target["rows"])
    row("target pixels (%d by %d RGBA16 at %s)" % (width, target["height"], target["addr"]),
        _first_pixel_diff(pix, want_all, width))
    pixels = obj.get("pixels") or {}
    for guard in exp["guards"]:
        got_guard = pixels.get("guard_" + guard["name"])
        row("guard %s at %s unchanged" % (guard["name"], guard["addr"]),
            None if got_guard == guard["hex"] else (got_guard or "missing", guard["hex"]))

    dp = obj.get("dp_interrupts") or {}
    row("DP interrupt count", None if dp.get("count") == exp["dp_interrupt_count"] else
        ("%r" % dp.get("count"), "%d" % exp["dp_interrupt_count"]))

    mask = lay["QR_SP_SIGNAL_MASK"]
    for sf in exp["syncfulls"]:
        k = sf["index"]
        base = lay["R_SF_BASE"] + lay["R_SF_STRIDE"] * (k - 1)
        got_mi = _u32(block, base + lay["R_SF_MI_DP"])
        row("MI DP pending at SyncFull %d (guest read after the bounded wait)" % k,
            None if got_mi == int(sf["mi_dp_pending"], 16) else (_h32(got_mi), sf["mi_dp_pending"]))
        got_ack = _u32(block, base + lay["R_SF_MI_DP_AFTER_ACK"])
        row("MI DP after the acknowledge at SyncFull %d" % k,
            None if got_ack == int(sf["mi_dp_after_ack"], 16) else (_h32(got_ack), sf["mi_dp_after_ack"]))
        got_sp = _u32(block, base + lay["R_SF_SP_STATUS"])
        got_sig = None if got_sp is None else got_sp & mask
        row("SP signals at SyncFull %d (status & 0x%X: SIG1 SyncFull, SIG2 syncpoint)" % (k, mask),
            None if got_sig == int(sf["sp_signals"], 16) else (_h32(got_sig), sf["sp_signals"]))
        got_sp = _u32(block, base + lay["R_SF_SP_STATUS_AFTER"])
        got_sig = None if got_sp is None else got_sp & mask
        row("SP signals after the clears at SyncFull %d" % k,
            None if got_sig == int(sf["sp_signals_after_clear"], 16) else
            (_h32(got_sig), sf["sp_signals_after_clear"]))
        got_state = [_u32(block, base + lay["R_SF_STATE"] + 4 * i) for i in range(4)]
        want_state = [int(w, 16) for w in sf["syncfull_state"]]
        row("SyncFull state after batch %d (syncpoint id, guest copy)" % k,
            None if got_state == want_state else
            (" ".join(_h32(w) for w in got_state), " ".join(sf["syncfull_state"])))
        got_dpc = [_u32(block, base + lay[key]) for key in
                   ("R_SF_DPC_START", "R_SF_DPC_END", "R_SF_DPC_CURRENT", "R_SF_DPC_STATUS")]
        want_dpc = [int(sf["dpc"][key], 16) for key in ("start", "end", "current", "status")]
        row("DPC START, END, CURRENT and STATUS after SyncFull %d (guest read)" % k,
            None if got_dpc == want_dpc else
            (" ".join(_h32(w) for w in got_dpc), " ".join(_h32(w) for w in want_dpc)))
    last_state = "".join("%08x" % int(w, 16) for w in exp["syncfulls"][-1]["syncfull_state"])
    row("SyncFull state in RDRAM at completion (observer read)",
        None if obj.get("syncfull_state") == last_state else (obj.get("syncfull_state"), last_state))

    final = (obj.get("dpc_samples") or {}).get("final") or {}
    for key in ("start", "end", "current", "status"):
        want_value = int(exp["final_dpc"][key], 16)
        got_value = final.get(key)
        row("final DPC %s (observer)" % key.upper(), None if got_value == want_value else
            (_h32(got_value), _h32(want_value)))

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
    text_end = lay["QR_IMEM_TEXT_END"]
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


def observations(obj):
    """Informative lines; never pass criteria and never expectations."""
    lines = []
    samples = (obj.get("dpc_samples") or {}).get("syncfull") or []
    for number, s in enumerate(samples, 1):
        lines.append("observation DPC at SyncFull completion %d (observer): START 0x%08X END 0x%08X "
                     "CURRENT 0x%08X STATUS 0x%03X" % (number, s["start"], s["end"], s["current"],
                                                       s["status"]))
    for number, s in enumerate((obj.get("dp_interrupts") or {}).get("edges") or [], 1):
        lines.append("observation MI DP rising edge %d (observer): DPC CURRENT 0x%08X STATUS 0x%03X, "
                     "SP status & 0x300 = 0x%03X" % (number, s["current"], s["status"],
                                                     s["sp_status"] & 0x300))
    imem = sorted(set((d["internal_start"], d["payload_bytes"], d["rsp_pc"], bool(d["rsp_halted"]))
                      for d in obj.get("sp_dma") or [] if d.get("imem") and d.get("dram_to_sp")))
    for start, length, pc, halted in imem:
        lines.append("observation IMEM destination 0x%03X length %d, PC at issue 0x%03X, RSP %s" % (
            start, length, pc, "halted" if halted else "running"))
    counts = obj.get("rdp_counts") or {}
    lines.append("observation RDP commands %r, fills %r, SyncFull completions %r" % (
        counts.get("commands"), counts.get("fills"), counts.get("fullsyncs")))
    return lines


# Regression pins of the accepted ROM on the provisional si-v3-s32k id, recorded after the first
# passing run (plan 15-04). They are never expectations: they are asserted separately from the contract
# rows and re-recorded with a reason when behaviour lands (never cross-phase evidence).
REGRESSION_PINS = {
    "completion_tick": 565699,
    "syncfull_ticks": [564381, 565418],
    "dp_interrupt_ticks": [564381, 565418],
    "sp_dma_count": 58,
    "digest": "9c176ad5cf078a0584fd10d7bee907429558439525a34bdf5614668d60f9c04c",
}


def pin_lines(obj, table=None):
    """Lines that all begin 'regression pin'; the second value says whether a recorded pin drifted."""
    if table is None:
        table = REGRESSION_PINS
    pins = obj.get("pins") or {}
    lines = []
    drift = 0
    assert_pins = obj.get("profile") == FAMILY_PROFILE and table
    for key in sorted(k for k in pins if k != "label"):
        got = pins[key]
        if assert_pins and key in table:
            want = table[key]
            if got == want:
                lines.append("regression pin %s = %s (matches the recorded pin)" % (key, json.dumps(got)))
            else:
                drift += 1
                lines.append("regression pin DRIFT %s: recorded %s, observed %s (a pin, not an "
                             "expectation: re-record it with the reason)" % (key, json.dumps(want),
                                                                            json.dumps(got)))
        else:
            lines.append("regression pin %s = %s (recorded on this run, %s)" % (
                key, json.dumps(got), obj.get("profile")))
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
    for line in observations(obj):
        print(line)
    print("qrdpq record %s" % ("FAIL (%d criteria)" % bad if bad else "PASS"))
    lines, drift = pin_lines(obj)
    print("regression pin section: values recorded from a run on a provisional id, asserted apart from "
          "the contract rows above; they are pins, never expectations")
    for line in lines:
        print(line)
    return 1 if bad or drift else 0


def legacy_verdict(obj):
    """(ok, reason): the earlier id is RED only in the way named in advance in the cases document."""
    _stream, exp = load_literals()
    named = exp["controls"]["earlier_id"]["first_fail"]
    rows = judge_record(obj)
    fails = [line for line in render(rows) if line.startswith("FAIL")]
    status = dict((name, failure is None) for name, failure in rows)
    problems = []
    if obj.get("profile") != exp["controls"]["earlier_id"]["profile"]:
        problems.append("profile %r" % obj.get("profile"))
    if named != checker.FIRST_FAIL_LEGACY:
        problems.append("the expected file and the checker name different rows")
    if not fails or fails[0] != named:
        problems.append("first FAIL line %r" % (fails[0] if fails else None))
    for name in ("completed", "refusal count"):
        if not status.get(name):
            problems.append("%s not PASS" % name)
    return not problems, "; ".join(problems)


def run_controls(main_path, wrong_path, legacy_path):
    main_obj, wrong_obj, legacy_obj = (_load(path) for path in (main_path, wrong_path, legacy_path))
    stream, exp = load_literals()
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

    def flip(hex_text, offset, mask):
        raw = bytearray(bytes.fromhex(hex_text))
        raw[offset] ^= mask
        return bytes(raw).hex()

    word_row = [n for n in names if n.startswith("RDP buffer word 5 ")][0]
    pixel_row = "pixel row 8 (hand-derived anchor)"
    count_row = "DP interrupt count"

    def buffer_word(obj):
        obj["rdp_buffer"]["window"] = flip(obj["rdp_buffer"]["window"], 8 * 5 + 7, 0x01)

    def one_pixel(obj):
        width = exp["target"]["width"]
        obj["pixels"]["hex"] = flip(obj["pixels"]["hex"], 2 * (8 * width + 9) + 1, 0x02)

    def interrupt_count(obj):
        obj["dp_interrupts"]["count"] = obj["dp_interrupts"]["count"] + 1

    flagged = doctor(buffer_word)
    results.append(("doctored record (one RDP buffer word) is flagged by the row '%s' [%s]"
                    % (word_row, ", ".join(flagged or [])),
                    flagged is not None and word_row in set(flagged) - base))
    flagged = doctor(one_pixel)
    results.append(("doctored record (one pixel, x 9 y 8) is flagged by the row '%s' [%s]"
                    % (pixel_row, ", ".join(flagged or [])),
                    flagged is not None and pixel_row in set(flagged) - base))
    flagged = doctor(interrupt_count)
    results.append(("doctored record (DP interrupt count plus one, nothing else) gives exactly one FAIL, "
                    "'%s' [%s]" % (count_row, ", ".join(flagged or [])), flagged == [count_row]))

    wrong_index = exp["controls"]["wrong_literal"]["stream_index"]
    wrong_row = [n for n in names if n.startswith("RDP buffer word %d " % wrong_index)][0]
    wrong_flagged = [name for name, failure in judge_record(wrong_obj) if failure is not None]
    results.append(("wrong literal: the accepted-ROM checker reports FAIL, including '%s' [%s]"
                    % (wrong_row, ", ".join(wrong_flagged)),
                    bool(wrong_flagged) and wrong_row in wrong_flagged))

    ok, why = legacy_verdict(legacy_obj)
    results.append(("earlier id: first FAIL line '%s', completed and refusal count PASS%s"
                    % (exp["controls"]["earlier_id"]["first_fail"], " [%s]" % why if why else ""), ok))
    bad = 0
    for name, ok in results:
        print("%s %s" % ("PASS" if ok else "FAIL", name))
        bad += 0 if ok else 1
    print("qrdpq controls %s" % ("FAIL (%d)" % bad if bad else "PASS"))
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
