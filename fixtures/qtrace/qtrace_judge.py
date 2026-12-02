#!/usr/bin/env python3
"""Judge of the queue tracer observer records (Phase 13, plan 13-15, RSP-08).

This file holds no expectation. Every expected value, the success checker, the control checkers
and the coverage rules come from fixtures/qtrace/qtrace_oracle.py, which is imported unchanged
(it was committed, with qtrace.expected.json and docs/spec/rsp-queue-tracer.md, before any run of
the pinned microcode; the expectations commit is recorded in docs/evidence/phase13-bases.txt).
This module only maps the observer record written by core/tests/test_queue_tracer.c onto those
checkers and prints one PASS or FAIL line per criterion.

Modes:
  --check RECORD                    judge the record of the accepted ROM; exit 1 on any FAIL
  --check-controls MAIN WRONG SINGLE
                                    judge the control records and prove that a doctored record
                                    of the accepted ROM is flagged; exit 1 on any FAIL
  --pins RECORD                     print the regression pin values of a record (labelled)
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
import qtrace_oracle as oracle  # noqa: E402  (imported unchanged)

OBSERVER_TICK_BUDGET = 100_000_000   # authored generous bound of the observer's run, in guest ticks
RECORD_SCHEMA = "t64.qtrace-record.v1"


def record_rec(obj):
    """Checker record: the guest's own results block (decoded at the layout offsets) plus the memory
    the observer read directly from the machine."""
    rec = oracle.decode_results(bytes.fromhex(obj["results_block"]))
    mem = obj.get("memory") or {}
    rec["memory"] = {key: mem.get(key) for key in
                     ("imem_800", "dmem_0e4", "overlay_table", "rdram_out", "imem_280_word")}
    return rec


def coverage_from_record(obj):
    rows = []
    for row in (obj.get("coverage") or {}).get("offsets") or []:
        if row.get("has_window") and row.get("has_b"):
            rows.append({"offset": row["offset"], "b_write_tick": row["b_write_tick"],
                         "window_open_tick": row["window_open_tick"],
                         "window_close_tick": row["window_close_tick"]})
    return {"offsets": rows,
            "bank_conflict_stalls": (obj.get("coverage") or {}).get("bank_conflict_stalls") or {}}


def judge_record(obj):
    """Criteria of the accepted-ROM record: a list of (name, failures)."""
    rec = record_rec(obj)
    failures = oracle.check_main(rec)
    boot = [f for f in failures if f.startswith("boot")]
    c1 = [f for f in failures if f.startswith("cycle1")]
    c2 = [f for f in failures if f.startswith("cycle2")]
    memf = [f for f in failures if f.split(" ")[0] in ("imem", "dmem", "overlay", "rdram")]
    swf = [f for f in failures if f.startswith(("offset", "sweep"))]
    other = [f for f in failures if f not in boot + c1 + c2 + memf + swf]
    cov = obj.get("coverage") or {}
    offs = cov.get("offsets") or []
    obs = ["offset %s: observer edges %r, want 2" % (r.get("offset"), r.get("edges"))
           for r in offs if r.get("edges") != 2]
    if len(offs) != oracle.SWEEP_COUNT:
        obs.append("observer offsets %d, want %d" % (len(offs), oracle.SWEEP_COUNT))
    if cov.get("cycle_edges") != 2:
        obs.append("observer cycle edges %r, want 2" % cov.get("cycle_edges"))
    obs += ["offset %s: second batch write not observed" % r.get("offset") for r in offs if not r.get("has_b")]
    refusals = obj.get("refusals") or {}
    return [
        ("boot idle (status 0x3003, pc 0x018, dma idle)", boot),
        ("cycle 1 syncpoint 0x3283 then 0x3083, pc 0x018, MI pending then clear", c1),
        ("cycle 2 syncpoint 0x3303 then 0x3103, pc 0x018", c2),
        ("memory (IMEM 0x800, DMEM 0x0E4, overlay table, RDRAM out)", memf),
        ("guest sweep records (two edges, HALT, BROKE, PC 0x018, SIG2 clear)", swf + other),
        ("observer sweep edges (independent of the guest)", obs),
        ("coverage (before, inside, after the idle window; bank stalls)",
         oracle.check_coverage(coverage_from_record(obj))),
        ("no refusal of any attempt", [] if refusals.get("count") == 0 else
         ["refusal count %r, first %r" % (refusals.get("count"), refusals.get("first"))]),
        ("guest completed (completion break, done marker)",
         [] if obj.get("completed") and rec.get("done") else
         ["completed %r, done %r" % (obj.get("completed"), rec.get("done"))]),
    ]


# Regression pins of the accepted ROM on the provisional si-v3 id (plan 13-15, recorded after the
# first passing run). They are never expectations: they are asserted separately from the contract
# criteria and re-recorded as behavior lands in Phases 14 and 15 (never cross-phase evidence).
REGRESSION_PINS = {
    "completion_tick": 710481,
    "stalls_imem": 8,
    "stalls_dmem": 6,
    "refetch_count": 14,
    "dmem_0e0": 35655760,
    "dmem_058": 35651612,
    "final_sig_more": 0,
    "digest": "403e23686c42ef15de40a5c6e167ab3ef0472494e931096f97d8e800201b77b5",
}


def judge_pins(obj):
    pins = obj.get("pins") or {}
    return [(key, want, pins.get(key)) for key, want in sorted(REGRESSION_PINS.items())]


def run_check(path):
    with open(path, encoding="utf-8") as handle:
        obj = json.load(handle)
    bad = 0
    for name, failures in judge_record(obj):
        if failures:
            bad += 1
            more = " (+%d more)" % (len(failures) - 3) if len(failures) > 3 else ""
            print("FAIL %s: %s%s" % (name, "; ".join(failures[:3]), more))
        else:
            print("PASS %s" % name)
    print("qtrace record %s" % ("FAIL (%d criteria)" % bad if bad else "PASS"))
    drift = 0
    for key, want, got in judge_pins(obj):
        if got == want:
            print("PIN regression pin %s = %s" % (key, got))
        else:
            drift += 1
            print("PIN-DRIFT regression pin %s: recorded %s, observed %s "
                  "(a pin, not an expectation: re-record it with the reason)" % (key, want, got))
    return 1 if bad or drift else 0


def run_controls(main_path, wrong_path, single_path):
    objs = []
    for path in (main_path, wrong_path, single_path):
        with open(path, encoding="utf-8") as handle:
            objs.append(json.load(handle))
    main_obj, wrong_obj, single_obj = objs
    layout = oracle.parse_layout()
    results = []

    doctored = copy.deepcopy(main_obj)
    block = bytearray(bytes.fromhex(doctored["results_block"]))
    at = layout["R_SWEEP_BASE"] + 17 * layout["QT_SWEEP_STRIDE"]
    block[at:at + 4] = (1).to_bytes(4, "big")
    doctored["results_block"] = bytes(block).hex()
    results.append(("doctored main record (one guest syncpoint edge removed) is flagged",
                    any(f for _, f in judge_record(doctored))))
    doctored = copy.deepcopy(main_obj)
    doctored["coverage"]["offsets"][40]["edges"] = 1
    results.append(("doctored main record (one observer syncpoint edge removed) is flagged",
                    any(f for _, f in judge_record(doctored))))
    results.append(("the undoctored main record is not flagged",
                    not any(f for _, f in judge_record(main_obj))))

    wrong = record_rec(wrong_obj)
    wf = oracle.check_wrong_overlay(wrong)
    results.append(("wrong overlay: no syncpoint, SIG0 clear, 0x3003, PC 0x27C, BREAK by fields, "
                    "re-halt at 0x27C" + (" [%s]" % "; ".join(wf[:3]) if wf else ""), not wf))
    results.append(("wrong overlay: the observer saw no syncpoint edge",
                    (wrong_obj.get("coverage") or {}).get("total_edges") == 0))
    results.append(("wrong overlay: the accepted-ROM success checker reports FAIL",
                    bool(oracle.check_main(wrong))))
    sf = oracle.check_single_flush(record_rec(single_obj))
    results.append(("single flush: a second write is lost (RSP halted with SIG_MORE set), no third edge"
                    + (" [%s]" % "; ".join(sf[:3]) if sf else ""), not sf))
    bad = 0
    for name, ok in results:
        print("%s %s" % ("PASS" if ok else "FAIL", name))
        bad += 0 if ok else 1
    print("qtrace controls %s" % ("FAIL (%d)" % bad if bad else "PASS"))
    return 1 if bad else 0


def print_pins(path):
    with open(path, encoding="utf-8") as handle:
        obj = json.load(handle)
    pins = obj.get("pins") or {}
    for key in sorted(pins):
        print("regression pin %s = %s" % (key, pins[key]))
    return 0


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--check")
    parser.add_argument("--check-controls", nargs=3, metavar=("MAIN", "WRONG", "SINGLE"))
    parser.add_argument("--pins")
    args = parser.parse_args(argv)
    if args.check:
        return run_check(args.check)
    if args.check_controls:
        return run_controls(*args.check_controls)
    if args.pins:
        return print_pins(args.pins)
    parser.print_usage(sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
