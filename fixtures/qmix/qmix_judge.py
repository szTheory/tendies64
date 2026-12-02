#!/usr/bin/env python3
"""Judge of the mixer observer records (Phase 14, plan 14-03, AUD-04 and AUD-05).

This file holds no expectation. Every expected value comes from fixtures/qmix/qmix.expected.json,
read unchanged, and the layout offsets from fixtures/qmix/qmix_model.py (imported unchanged; it
parses fixtures/qmix/qmix_layout.inc). Both were committed before any run of the mixer (the model
and expectations commits are recorded in docs/evidence/phase13-bases.txt). This module only maps
the observer record written by core/tests/test_qmix_observer.c onto those values and prints one
line per criterion, in a fixed order: 'PASS <row>' or 'FAIL <row>: got <x>, want <y>'.

The VER-07 in-flight classes are printed as 'observation VER-07 class (a|b|c|all): present|absent'
lines and are never pass criteria. Values recorded from a run are printed only on lines beginning
'regression pin'; they never decide a PASS row.

Modes:
  --check RECORD                       judge the record of the accepted ROM on the v1.3 family;
                                       exit 1 on any FAIL row or regression pin drift
  --check-controls MAIN WRONG LEGACY   prove the doctored copies of MAIN are flagged, WRONG fails
                                       the accepted-ROM checker and LEGACY is RED in the way named
                                       in advance; exit 1 when a control is not satisfied
  --check-variants RECORD              judge the record of the resampling variants ROM (plan 14-07)
                                       against fixtures/qmix/qmix_variants.expected.json (read
                                       unchanged; the variant module fixtures/qmix/qmix_variants.py is
                                       imported unchanged) with the same rows as --check plus the
                                       guest variant word and the untouched OUTU region, then prove a
                                       doctored copy of RECORD is flagged; exit 1 on any FAIL row, a
                                       doctored copy that is not flagged or a regression pin drift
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
import qmix_model as model  # noqa: E402  (imported unchanged)
import qmix_variants as variants  # noqa: E402  (imported unchanged)

RECORD_SCHEMA = "t64.qmix-record.v1"
FAMILY_PROFILE = "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k"
# The first RSP halt after the kernel starts is the kernel's idle point (the plan 13-15 rule, the
# pinned kernel symbol MX_SYM_WAKEUP of the layout): with the family's break-resume policy the PC
# rests on the wakeup label.
IDLE_ROW = "kernel idle pc"
LEGACY_FIRST_FAIL = "FAIL kernel idle pc: got 0x14, want 0x18"


def load_expected():
    with open(model.EXPECTED_PATH, encoding="utf-8") as handle:
        return json.load(handle)


def _u32(hex_text, offset):
    return int(hex_text[offset * 2:offset * 2 + 8], 16)


def _frames_hex(command):
    return "".join(frame["left"] + frame["right"] for frame in command["frames"])


def _first_diff(got_hex, want_hex, label=None):
    """First differing byte as (got, want) text; label(offset) names its place."""
    got = bytes.fromhex(got_hex)
    want = bytes.fromhex(want_hex)
    if len(got) != len(want):
        return ("%d bytes" % len(got), "%d bytes" % len(want))
    bad = [i for i in range(len(want)) if got[i] != want[i]]
    if not bad:
        return None
    first = bad[0]
    where = label(first) if label else "byte %d" % first
    return ("0x%02x at %s (%d differing bytes)" % (got[first], where, len(bad)),
            "0x%02x" % want[first])


def _frame_label(offset):
    frame, rest = divmod(offset, 4)
    return "frame %d %s byte %d" % (frame, "left" if rest < 2 else "right", rest % 2)


def judge_record(obj, exp=None):
    """The accepted-ROM checker: a list of (row, None) for PASS or (row, (got, want)) for FAIL.

    exp is the expected document (default: fixtures/qmix/qmix.expected.json); the variants check
    passes fixtures/qmix/qmix_variants.expected.json, which has the same row shapes."""
    if exp is None:
        exp = load_expected()
    lay = model.parse_layout()
    rows = []
    block = obj.get("results_block") or ""

    def row(name, failure):
        rows.append((name, failure))

    row("completed", None if obj.get("completed") is True else
        ("completed %r, stop reason %r" % (obj.get("completed"), obj.get("stop_reason")), "true"))
    ref = obj.get("refusals") or {}
    count = ref.get("count")
    row("refusal count", None if count == 0 else
        ("%r (kinds %r, first %r)" % (count, ref.get("kinds"), ref.get("first")), "0"))
    halt = obj.get("first_halt")
    want_pc = lay["MX_SYM_WAKEUP"]
    if halt is None:
        row(IDLE_ROW, ("no halt", "0x%x" % want_pc))
    else:
        row(IDLE_ROW, None if halt.get("pc") == want_pc else
            ("0x%x" % halt.get("pc"), "0x%x" % want_pc))

    done = _u32(block, lay["R_DONE"]) if block else None
    marker = _u32(block, lay["R_TIMEOUT"]) if block else None
    row("guest schedule done (done magic, no timeout marker)",
        None if done == lay["MX_DONE_MAGIC"] and marker == 0 else
        ("done 0x%08x, timeout marker %r" % (done or 0, marker), "done 0x%08x, marker 0"
         % lay["MX_DONE_MAGIC"]))

    starts = obj.get("ai_starts") or []
    played = exp["packet_metadata"]
    row("AI activation count", None if len(starts) == len(played) else
        ("%d" % len(starts), "%d" % len(played)))
    for index in range(len(played)):
        name = "MI AI pending at activation %d" % index
        if index >= len(starts):
            row(name, ("missing", "set"))
        else:
            row(name, None if starts[index].get("mi_ai_pending") is True else ("clear", "set"))
    for index, start in enumerate(starts[:len(played)]):
        want_addr = int(played[index]["addr"], 16)
        name = "AI activation %d buffer and order (%s)" % (index, played[index]["buffer"])
        ok = (start.get("address") == want_addr and start.get("length") == played[index]["byte_length"]
              and start.get("from_idle") is (index == 0))
        row(name, None if ok else
            ("address 0x%x length %r from idle %r" % (start.get("address") or 0, start.get("length"),
                                                       start.get("from_idle")),
             "address 0x%x length %d from idle %r" % (want_addr, played[index]["byte_length"],
                                                      index == 0)))

    for obs in exp["mi_ai_observations"]:
        index = obs["index"]
        at = lay["R_AI_BASE"] + lay["R_AI_STRIDE"] * index
        got_mi = _u32(block, at) if block else None
        got_st = _u32(block, at + 4) if block else None
        want_st = int(obs["ai_status"], 16)
        name = "guest MI AI observation %d (%s)" % (index, obs["point"])
        row(name, None if got_mi == obs["mi_ai_si_v3"] and got_st == want_st else
            ("MI AI %r, AI status 0x%08x" % (got_mi, got_st or 0),
             "MI AI %d, AI status 0x%08x" % (obs["mi_ai_si_v3"], want_st)))

    outputs = {o.get("addr"): o.get("hex") for o in (obj.get("rdram") or {}).get("outputs") or []}
    for command in exp["commands"]:
        addr = int(command["output_addr"], 16)
        name = "output %s (%s)" % (command["name"], command["output"])
        got = outputs.get(addr)
        want = _frames_hex(command)
        if got is None:
            row(name, ("missing", "%d bytes" % (len(want) // 2)))
        else:
            row(name, _first_diff(got, want, label=_frame_label))

    rdram = obj.get("rdram") or {}
    for neighbor in exp["outu_neighbors"]:
        key = "outu_" + neighbor["name"]
        got = rdram.get(key)
        name = "OUTU neighbor %s (%s)" % (neighbor["name"], neighbor["addr"])
        row(name, None if got == neighbor["hex"] else (got, neighbor["hex"]))

    for k, command in enumerate(exp["commands"]):
        base = lay["R_CMD_BASE"] + lay["R_CMD_STRIDE"] * k + lay["R_CMD_POS"]
        got = [_u32(block, base + 4 * p["channel"]) if block else None for p in command["positions_after"]]
        want = [int(p["value"], 16) for p in command["positions_after"]]
        name = "positions after %s (guest copy)" % command["name"]
        row(name, None if got == want else
            (" ".join("0x%08x" % (g or 0) for g in got), " ".join("0x%08x" % w for w in want)))

    # The settings blocks in RDRAM after completion, read by the observer: the last command on each.
    last_on = {}
    for command in exp["commands"]:
        last_on[int(command["settings_addr"], 16)] = command
    blocks = {b.get("addr"): b.get("positions") for b in rdram.get("settings_positions") or []}
    for addr in sorted(last_on):
        command = last_on[addr]
        positions = blocks.get(addr)
        want = [int(p["value"], 16) for p in command["positions_after"]]
        got = None if positions is None else [positions[p["channel"]] for p in command["positions_after"]]
        name = "settings %s positions in RDRAM after completion (last command %s)" % (
            command["settings"], command["name"])
        row(name, None if got == want else
            ("missing" if got is None else " ".join("0x%08x" % g for g in got),
             " ".join("0x%08x" % w for w in want)))

    filt = obj.get("dmem_filter_state") or {}
    for side in exp["filter_state_after_last_command"]:
        got = filt.get(side["side"])
        name = "filter state %s (DMEM %s, read by the observer)" % (side["side"], side["dmem"])
        row(name, None if got == side["hex"] else _first_diff(got or "", side["hex"]) or ("?", "?"))
    guest_filter = block[lay["R_XVOL"] * 2:(lay["R_XVOL"] + lay["MX_XVOL_BYTES"]) * 2] if block else ""
    want_filter = "".join(side["hex"] for side in exp["filter_state_after_last_command"])
    row("filter state (guest copy)", None if guest_filter == want_filter else
        _first_diff(guest_filter, want_filter) or ("?", "?"))

    packets = obj.get("packets") or []
    row("packet count", None if len(packets) == len(played) else
        ("%d" % len(packets), "%d" % len(played)))
    sequences = [p.get("sequence") for p in packets]
    row("packet order (descriptor sequence increasing)",
        None if sequences == sorted(sequences) and len(set(sequences)) == len(sequences) else
        (repr(sequences), "strictly increasing"))
    for meta, body in zip(played, exp["packet_bytes"]):
        index = meta["order"]
        tag = "packet %d (%s)" % (index, meta["buffer"])
        if index >= len(packets):
            row(tag + " bytes", ("missing", "%d bytes" % meta["byte_length"]))
            row(tag + " frames, rate and format", ("missing", "present"))
            continue
        packet = packets[index]
        row(tag + " bytes", _first_diff(packet.get("hex") or "", body["hex"], label=_frame_label))
        got_meta = (packet.get("frame_count"), packet.get("byte_length"), packet.get("rate_numerator"),
                    packet.get("rate_denominator"), packet.get("channels"),
                    packet.get("bits_per_sample"), packet.get("encoding"))
        want_meta = (meta["frames"], meta["byte_length"], meta["rate_numerator"],
                     meta["rate_denominator"], meta["channels"], meta["bits_per_sample"],
                     1 if meta["encoding"] == "s16be" else None)
        row(tag + " frames, rate and format", None if got_meta == want_meta else
            ("frames %r bytes %r rate %r/%r channels %r bits %r encoding %r" % got_meta,
             "frames %r bytes %r rate %r/%r channels %r bits %r encoding %r" % want_meta))
    row("packet overflow", None if obj.get("packet_overflow") == 0 else
        ("%r" % obj.get("packet_overflow"), "0"))

    dmas = obj.get("sp_dma") or []
    row("SP DMA log complete", None if obj.get("sp_dma_overflow") == 0 and dmas else
        ("%d logged, overflow %r" % (len(dmas), obj.get("sp_dma_overflow")), "every descriptor logged"))
    covering = [d for d in dmas if d.get("imem") and d.get("dram_to_sp") and (
        d.get("pc_covered_running_ticks") or
        (not d.get("rsp_halted") and
         d["internal_start"] <= d["rsp_pc"] < d["internal_start"] + d["payload_bytes"]))]
    row("every IMEM destination outside the PC at issue",
        None if not covering else
        ("%d covering (first at tick %r, destination 0x%x, PC 0x%x)" % (
            len(covering), covering[0]["tick"], covering[0]["internal_start"], covering[0]["rsp_pc"]),
         "none while the RSP runs"))
    text_end = lay["MX_IMEM_TEXT_END"]
    jrs = obj.get("jr_targets") or []
    outside = [j for j in jrs if not 0 <= j["target"] < text_end]
    row("JR targets inside the loaded text",
        None if jrs and not outside and obj.get("jr_overflow") == 0 else
        ("%d targets, %d outside, overflow %r" % (len(jrs), len(outside), obj.get("jr_overflow")),
         "every target below 0x%x" % text_end))
    # Spans of the descriptors that became active once the kernel ran (the kernel and the mixer
    # issue them; the boot loader's and the guest's own boot transfers come before).
    limit = obj.get("rdram_bytes") or 0
    first_run = obj.get("rsp_first_run_tick") or 0
    issued = [d for d in dmas if first_run and d["tick"] >= first_run]
    bad_spans = [d for d in issued if d["dram_start"] % 8 or d["dram_end"] > limit or
                 d["dram_end"] <= d["dram_start"]]
    row("SP DMA RDRAM spans after kernel start inside RDRAM and 8-aligned",
        None if issued and not bad_spans else
        ("%d descriptors, %d bad spans" % (len(issued), len(bad_spans)), "at least one, none bad"))
    return rows


def classes(obj):
    cls = obj.get("inflight_classes") or {}
    out = []
    for tag, key in (("a", "a_sp_dma_while_rsp_runs"), ("b", "b_ai_two_descriptors"),
                     ("c", "c_mi_ai_pending"), ("all", "all_three")):
        out.append((tag, bool((cls.get(key) or {}).get("present"))))
    return out


# Regression pins of the accepted ROM on the provisional si-v3-s32k id (plan 14-03, recorded after
# the first passing run of the mixer). They are never expectations: they are asserted separately from
# the contract rows and re-recorded as behavior lands in Phase 15 (never cross-phase evidence).
REGRESSION_PINS = {
    "completion_tick": 1436658,
    "ai_start_ticks": [568763, 785682, 1002601, 1219520],
    "inflight_ticks": {"a": 3078, "b": 646442, "c": 216969, "all": 500},
    "first_cooccurrence_tick": 573077,
    "sp_dma_count": 85,
    "stalls_imem": 339,
    "stalls_dmem": 61,
    "stalls_queue_full": 0,
    "digest": "d97138e09ddf26138644b134ce8278c5d76f0fb612dfc1c3272281bde932fd60",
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


def run_check(path):
    with open(path, encoding="utf-8") as handle:
        obj = json.load(handle)
    if obj.get("schema") != RECORD_SCHEMA:
        print("FAIL record schema: got %r, want %r" % (obj.get("schema"), RECORD_SCHEMA))
        return 1
    rows = judge_record(obj)
    for line in render(rows):
        print(line)
    bad = sum(1 for _, failure in rows if failure is not None)
    for tag, present in classes(obj):
        print("observation VER-07 class %s: %s" % (tag, "present" if present else "absent"))
    print("qmix record %s" % ("FAIL (%d criteria)" % bad if bad else "PASS"))
    lines, drift = pin_lines(obj)
    print("regression pin section: values recorded from a run on a provisional id, asserted apart from "
          "the contract rows above; they are pins, never expectations")
    for line in lines:
        print(line)
    return 1 if bad or drift else 0


def aud05_rows(names):
    return [n for n in names if n.startswith("MI AI pending at activation ")
            or n.startswith("guest MI AI observation 0 ") or n.startswith("guest MI AI observation 1 ")]


def legacy_verdict(obj):
    """(ok, reason): the earlier id is RED only in the way named in advance."""
    rows = judge_record(obj)
    lines = render(rows)
    fails = [line for line in lines if line.startswith("FAIL")]
    status = dict((name, failure is None) for name, failure in rows)
    aud05 = aud05_rows([name for name, _ in rows])
    problems = []
    if not fails or fails[0] != LEGACY_FIRST_FAIL:
        problems.append("first FAIL line %r" % (fails[0] if fails else None))
    for name in ("completed", "refusal count"):
        if not status.get(name):
            problems.append("%s not PASS" % name)
    passed = [name for name in aud05 if status.get(name)]
    if not aud05 or passed:
        problems.append("AUD-05 rows passing: %r" % passed)
    return not problems, "; ".join(problems)


def run_controls(main_path, wrong_path, legacy_path):
    objs = []
    for path in (main_path, wrong_path, legacy_path):
        with open(path, encoding="utf-8") as handle:
            objs.append(json.load(handle))
    main_obj, wrong_obj, legacy_obj = objs
    results = []

    main_rows = judge_record(main_obj)
    results.append(("the undoctored main record is not flagged",
                    all(failure is None for _, failure in main_rows)))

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

    def output_byte(obj):
        out0 = obj["rdram"]["outputs"][0]
        out0["hex"] = flip(out0["hex"], 17, 0x01)

    def packet_byte(obj):
        obj["packets"][1]["hex"] = flip(obj["packets"][1]["hex"], 42, 0x80)

    def pending_bit(obj):
        if obj["ai_starts"][1]["mi_ai_pending"] is not True:
            raise ValueError("activation 1 is not set in MAIN")
        obj["ai_starts"][1]["mi_ai_pending"] = False

    base = set(name for name, failure in main_rows if failure is not None)
    flagged = doctor(output_byte)
    results.append(("doctored record (one RDRAM output byte) is flagged by the row 'output A1 (OUT0)' "
                    "[%s]" % ", ".join(flagged or []),
                    flagged is not None and "output A1 (OUT0)" in set(flagged) - base))
    flagged = doctor(packet_byte)
    results.append(("doctored record (one packet byte) is flagged by the row 'packet 1 (OUT1) bytes' "
                    "[%s]" % ", ".join(flagged or []),
                    flagged is not None and "packet 1 (OUT1) bytes" in set(flagged) - base))
    flagged = doctor(pending_bit)
    results.append(("doctored record (MI AI pending at activation 1 cleared, nothing else) gives exactly "
                    "one FAIL, 'MI AI pending at activation 1', every other row PASS [%s]"
                    % ", ".join(flagged or []), flagged == ["MI AI pending at activation 1"]))

    wrong_flagged = [name for name, failure in judge_record(wrong_obj) if failure is not None]
    results.append(("wrong sample: the accepted-ROM checker reports FAIL [%s]" % ", ".join(wrong_flagged),
                    bool(wrong_flagged)))

    ok, why = legacy_verdict(legacy_obj)
    results.append(("earlier id: first FAIL line '%s', completed and refusal count PASS, every AUD-05 "
                    "row FAIL%s" % (LEGACY_FIRST_FAIL, " [%s]" % why if why else ""), ok))
    bad = 0
    for name, ok in results:
        print("%s %s" % ("PASS" if ok else "FAIL", name))
        bad += 0 if ok else 1
    print("qmix controls %s" % ("FAIL (%d)" % bad if bad else "PASS"))
    return 1 if bad else 0


# Regression pins of the variants ROM on the provisional si-v3-s32k id (plan 14-07, recorded after the
# first passing run of the variants). Never expectations; asserted apart from the contract rows and
# re-recorded as behavior lands in Phase 15 (never cross-phase evidence).
VARIANT_REGRESSION_PINS = {
    "completion_tick": 1436589,
    "ai_start_ticks": [568693, 785612, 1002531, 1219450],
    "inflight_ticks": {"a": 2284, "b": 646869, "c": 216970, "all": 480},
    "first_cooccurrence_tick": 572580,
    "sp_dma_count": 58,
    "stalls_imem": 339,
    "stalls_dmem": 48,
    "stalls_queue_full": 0,
    "digest": "2d6b87b8d71c2a5f3f902d36ca4d10f8c462dfa329b3be041afe60a147cda9aa",
}


def load_variants_expected():
    with open(variants.EXPECTED_PATH, encoding="utf-8") as handle:
        return json.load(handle)


def judge_variants(obj):
    """The variants checker: the --check rows on the variants expectation plus two variant rows."""
    exp = load_variants_expected()
    lay = model.parse_layout()
    rows = judge_record(obj, exp)
    block = obj.get("results_block") or ""
    got = _u32(block, lay["R_VARIANT"]) if block else None
    rows.append(("guest variant word (R_VARIANT)", None if got == exp["variant_id"] else
                 ("%r" % got, "%d" % exp["variant_id"])))
    region = exp["outu_region"]
    outputs = {o.get("addr"): o.get("hex") for o in (obj.get("rdram") or {}).get("outputs") or []}
    got = outputs.get(int(region["addr"], 16))
    rows.append(("OUTU region keeps the authored fill (%s)" % region["addr"],
                 None if got == region["hex"] else
                 ("missing", "%d bytes" % region["bytes"]) if got is None else
                 _first_diff(got, region["hex"], label=_frame_label) or ("?", "?")))
    return rows


def variants_doctored(obj):
    """(name, ok) results of the doctored-copy self-test of the variants record."""
    exp = load_variants_expected()
    base = set(name for name, failure in judge_variants(obj) if failure is not None)
    results = []
    first = exp["commands"][0]
    row_name = "output %s (%s)" % (first["name"], first["output"])
    doctored = copy.deepcopy(obj)
    flagged = None
    try:
        out = [o for o in doctored["rdram"]["outputs"] if o["addr"] == int(first["output_addr"], 16)][0]
        raw = bytearray(bytes.fromhex(out["hex"]))
        raw[17] ^= 0x01
        out["hex"] = bytes(raw).hex()
        flagged = [name for name, failure in judge_variants(doctored) if failure is not None]
    except (KeyError, IndexError, TypeError, ValueError):
        pass
    results.append(("doctored copy (one RDRAM output byte of %s) is flagged by the row '%s' [%s]"
                    % (first["name"], row_name, ", ".join(flagged or [])),
                    flagged is not None and row_name in set(flagged) - base))
    last = exp["packet_metadata"][-1]
    row_name = "packet %d (%s) bytes" % (last["order"], last["buffer"])
    doctored = copy.deepcopy(obj)
    flagged = None
    try:
        packet = doctored["packets"][last["order"]]
        raw = bytearray(bytes.fromhex(packet["hex"]))
        raw[42] ^= 0x80
        packet["hex"] = bytes(raw).hex()
        flagged = [name for name, failure in judge_variants(doctored) if failure is not None]
    except (KeyError, IndexError, TypeError, ValueError):
        pass
    results.append(("doctored copy (one packet byte of %s) is flagged by the row '%s' [%s]"
                    % (last["buffer"], row_name, ", ".join(flagged or [])),
                    flagged is not None and row_name in set(flagged) - base))
    return results


def run_check_variants(path):
    with open(path, encoding="utf-8") as handle:
        obj = json.load(handle)
    if obj.get("schema") != RECORD_SCHEMA:
        print("FAIL record schema: got %r, want %r" % (obj.get("schema"), RECORD_SCHEMA))
        return 1
    rows = judge_variants(obj)
    for line in render(rows):
        print(line)
    bad = sum(1 for _, failure in rows if failure is not None)
    for tag, present in classes(obj):
        print("observation VER-07 class %s: %s" % (tag, "present" if present else "absent"))
    print("qmix variants record %s" % ("FAIL (%d criteria)" % bad if bad else "PASS"))
    doctor_bad = 0
    for name, ok in variants_doctored(obj):
        print("%s %s" % ("PASS" if ok else "FAIL", name))
        doctor_bad += 0 if ok else 1
    print("qmix variants doctored-copy self-test %s" % ("FAIL (%d)" % doctor_bad if doctor_bad else "PASS"))
    lines, drift = pin_lines(obj, VARIANT_REGRESSION_PINS)
    print("regression pin section: values recorded from a run on a provisional id, asserted apart from "
          "the contract rows above; they are pins, never expectations")
    for line in lines:
        print(line)
    return 1 if bad or doctor_bad or drift else 0


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--check")
    parser.add_argument("--check-controls", nargs=3, metavar=("MAIN", "WRONG", "LEGACY"))
    parser.add_argument("--check-variants")
    args = parser.parse_args(argv)
    if args.check:
        return run_check(args.check)
    if args.check_controls:
        return run_controls(*args.check_controls)
    if args.check_variants:
        return run_check_variants(args.check_variants)
    parser.print_usage(sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
