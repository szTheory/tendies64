#!/usr/bin/env python3
"""Independent oracle for the Phase 13 queue tracer guest (RSP-08).

The expectations below are derived by hand from three sources only: the SP_STATUS
bit layout (the T64_RSP_STATUS_* definitions of core/t64_internal.h and the
write-command layout recorded in docs/spec/boot-limits.md), the protocol contract
of the pinned queue kernel as restated in docs/spec/rsp-queue-tracer.md, and the
authored constants of fixtures/qtrace/qtrace_layout.inc. Nothing in this file
reads a ROM, the core, the runner or any microcode byte: it imports only the
standard library. The success rule of the tracer is "unmodified libdragon RSP
microcode at a pinned commit, driven by an authored guest, behaves as the
protocol contract says"; the expected values were committed before any run of
the pinned microcode on the core.

Labels used for every value (the label vocabulary of the document):
  protocol contract   derived from the kernel's documented protocol and the bit layout
  cited rule          derived from a cited, committed specification row
  software policy     an authored coverage or control rule, not independently cited
  regression pin      a value recorded from a run; never an expectation, never a pass
                      criterion, kept out of every check below

Modes:
  --selftest              run the authored sample cases; prints "qtrace oracle selftest PASS"
  --write FILE            write the committed expectation file (qtrace.expected.json)
  --check FILE            exit 1 when FILE differs from the regenerated text
  --print                 print the expectation document
"""

from __future__ import annotations

import argparse
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.dirname(os.path.dirname(HERE))
LAYOUT_PATH = os.path.join(HERE, "qtrace_layout.inc")
DOC_PATH = os.path.join(REPO, "docs", "spec", "rsp-queue-tracer.md")
EXPECTED_PATH = os.path.join(HERE, "qtrace.expected.json")
SCHEMA = "t64.qtrace-expected.v1"

# ---- SP_STATUS bit layout (read side) -------------------------------------
HALT, BROKE = 0x1, 0x2
SIG0, SIG1, SIG2 = 0x80, 0x100, 0x200
SIG5, SIG6, SIG_MORE = 0x1000, 0x2000, 0x4000

IDLE_PC = 0x018            # kernel symbol wakeup (contract offset, cross-checked at build time)
ASSERT_PC = 0x27C          # kernel symbol assertion_failed
SWEEP_COUNT = 256
IDLE_RACE_WINDOW_TICKS = 6  # MFC0 at 0x004 to BREAK at 0x014 (software policy, authored coverage rule)
FLUSH_SPACING_TICKS = 11


def norm(status):
    """The tracer masks SIG_MORE (bit 0x4000) from every status comparison."""
    return status & ~SIG_MORE & 0xFFFF


def apply_write(status, word):
    """Model of an SP_STATUS command word on the signal and halt bits only.

    Write layout: bit 0 clear halt, 1 set halt, 2 clear broke, 9/10 clear/set SIG0,
    11/12 SIG1, 13/14 SIG2, 15/16 SIG3, 17/18 SIG4, 19/20 SIG5, 21/22 SIG6, 23/24 SIG7.
    The interrupt bits (3 clear, 4 set) are tracked separately by the MI model.
    """
    if word & (1 << 0):
        status &= ~HALT
    if word & (1 << 1):
        status |= HALT
    if word & (1 << 2):
        status &= ~BROKE
    for index in range(8):  # SIG0..SIG7 at read bits 7..14
        read_bit = 1 << (7 + index)
        if word & (1 << (9 + 2 * index)):
            status &= ~read_bit
        if word & (1 << (10 + 2 * index)):
            status |= read_bit
    return status


def derive():
    """Per-cycle status arithmetic as data: every value is built from write words."""
    boot = apply_write(HALT | BROKE, 0x00D2AA00)           # setup status write, BREAK idle
    c1 = apply_write(apply_write(boot, 0x06000400), 0x08004010)
    c1_after = apply_write(c1, 0x2008)
    c2 = apply_write(apply_write(c1_after, 0x06001200), 0x08004010)
    c2_after = apply_write(c2, 0x2008)
    return {"boot": norm(boot), "c1": norm(c1), "c1_after": norm(c1_after),
            "c2": norm(c2), "c2_after": norm(c2_after), "wrong_overlay": norm(boot)}


def pattern_in(count=64):
    """Authored DMA-in source: (0xA5 xor 7 i) and 0xFF."""
    return bytes((0xA5 ^ (7 * i)) & 0xFF for i in range(count))


def pattern_out(count=32):
    """Authored banner replacement: (0x5A + 3 i) and 0xFF."""
    return bytes((0x5A + 3 * i) & 0xFF for i in range(count))


def is_break(word):
    """BREAK checked by fields: opcode SPECIAL (0), function 0x0D. Never by a corpus word."""
    return (word >> 26) == 0 and (word & 0x3F) == 0x0D


def parse_layout(text=None):
    if text is None:
        with open(LAYOUT_PATH, encoding="utf-8") as handle:
            text = handle.read()
    values = {}
    for line in text.splitlines():
        match = re.match(r"\s*\.set\s+(\w+)\s*,\s*(0[xX][0-9a-fA-F]+|\d+)\s*(#.*)?$", line)
        if match:
            values[match.group(1)] = int(match.group(2), 0)
    return values


def overlay_table_expected(layout):
    table = bytearray(64)
    table[0:4] = layout["QT_PHYS_DUMMY"].to_bytes(4, "big")
    return bytes(table)


def expected():
    """The committed expectation table (labels: protocol contract unless stated)."""
    d = derive()
    layout = parse_layout()
    h = lambda value: "0x%04X" % value
    return {
        "schema": SCHEMA,
        "claim": "unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest",
        "status_mask": "SIG_MORE (0x4000) is masked from every status comparison",
        "boot_idle": {"status": h(d["boot"]), "pc": h(IDLE_PC), "dma_busy": 0,
                      "label": "protocol contract"},
        "cycle1": {"status": h(d["c1"]), "pc": h(IDLE_PC), "mi_sp_pending": 1,
                   "status_after_clear": h(d["c1_after"]), "mi_sp_after_clear": 0,
                   "pc_after_clear": h(IDLE_PC), "write_word": "0x06000400",
                   "derivation": "0x3003 + SIG0 0x80 + SIG2 0x200 = 0x3283; CPU write 0x2008 clears SIG2: 0x3083",
                   "label": "protocol contract"},
        "cycle2": {"status": h(d["c2"]), "pc": h(IDLE_PC), "mi_sp_pending": 1,
                   "status_after_clear": h(d["c2_after"]), "mi_sp_after_clear": 0,
                   "pc_after_clear": h(IDLE_PC), "write_word": "0x06001200",
                   "derivation": "0x3003 + SIG1 0x100 + SIG2 0x200 = 0x3303 (SIG0 cleared); after 0x2008: 0x3103",
                   "label": "protocol contract"},
        "memory": {"imem_0x800_0x83F": pattern_in().hex(), "dmem_0x0E4_u16": 0,
                   "overlay_table_dmem_0x008_0x047": overlay_table_expected(layout).hex(),
                   "rdram_out_64": (pattern_out() + bytes(32)).hex(),
                   "label": "protocol contract (the zero half is an expectation about unused state "
                            "fields and is a finding if a run disagrees)"},
        "sweep": {"offsets": SWEEP_COUNT, "edges_per_offset": 2, "final_halt": 1, "final_broke": 1,
                  "final_pc": h(IDLE_PC), "final_sig2": 0, "label": "protocol contract"},
        "wrong_overlay": {"command": "0x10000000", "status": h(d["wrong_overlay"]), "sig0": 0,
                          "syncpoint_edges": 0, "pc": h(ASSERT_PC),
                          "pc_precondition": "valid only after the RSP-06 self-branch row (sp-break-resume-v1)",
                          "break_at_imem_0x280": "checked by fields (opcode SPECIAL, function 0x0D)",
                          "second_flush_pc": h(ASSERT_PC), "success_checker": "FAIL",
                          "label": "protocol contract"},
        "coverage": {"idle_race_window_ticks": IDLE_RACE_WINDOW_TICKS,
                     "flush_spacing_ticks": FLUSH_SPACING_TICKS,
                     "classes": ["before", "inside", "after"],
                     "bank_conflict_stalls": {"imem": ">=1", "dmem": ">=1"},
                     "single_flush_control": "at least one offset loses its second write (edges == 1)",
                     "label": "software policy"},
        "regression_pins": {"label": "regression pin",
                            "never_expectations": True,
                            "names": ["tick counts", "digests", "stall counts", "refetch count",
                                      "DMEM 0x0E0 and 0x058 exact values", "final SIG_MORE"]},
        "omitted": ["RDP commands 0x09-0x0B", "highpri SwapBuffers", "overlay loading (first in Phase 14)"],
    }


def expected_text():
    return json.dumps(expected(), indent=2, sort_keys=True) + "\n"


# ---- results block decoding (the observer hands the 8 KiB block over) -------

def _u32(block, offset):
    return int.from_bytes(block[offset:offset + 4], "big")


def decode_results(block):
    layout = parse_layout()
    r = lambda name: _u32(block, layout[name])
    rec = {
        "variant": {0: "main", 1: "wrong-overlay", 2: "single-flush"}.get(r("R_VARIANT"), "unknown"),
        "done": r("R_DONE") == layout["QT_DONE_MAGIC"],
        "boot": {"status": r("R_BOOT_STATUS"), "pc": r("R_BOOT_PC"), "dma_busy": r("R_BOOT_DMA_BUSY")},
        "cycle1": {"status": r("R_C1_STATUS"), "pc": r("R_C1_PC"), "mi": r("R_C1_MI"),
                   "status_after": r("R_C1_STATUS_AFTER"), "pc_after": r("R_C1_PC_AFTER"),
                   "mi_after": r("R_C1_MI_AFTER")},
        "cycle2": {"status": r("R_C2_STATUS"), "pc": r("R_C2_PC"), "mi": r("R_C2_MI"),
                   "status_after": r("R_C2_STATUS_AFTER"), "pc_after": r("R_C2_PC_AFTER"),
                   "mi_after": r("R_C2_MI_AFTER")},
        "wrong": {"status": r("R_W_STATUS"), "pc": r("R_W_PC"), "mi": r("R_W_MI"),
                  "status2": r("R_W_STATUS2"), "pc2": r("R_W_PC2"), "mi2": r("R_W_MI2")},
        "sweep": [],
    }
    base = layout["R_SWEEP_BASE"]
    stride = layout["QT_SWEEP_STRIDE"]
    for index in range(layout["QT_SWEEP_COUNT"]):
        at = base + index * stride
        rec["sweep"].append({"edges": _u32(block, at), "status": _u32(block, at + 4),
                             "pc": _u32(block, at + 8)})
    return rec


# ---- success checkers -------------------------------------------------------

def _eq(failures, name, got, want):
    if got != want:
        failures.append("%s: got %s, want %s" % (name, got if got is None else hex(got) if isinstance(got, int) else got,
                                                 hex(want) if isinstance(want, int) else want))


def _check_boot(rec, failures):
    d = derive()
    boot = rec.get("boot") or {}
    _eq(failures, "boot status", norm(boot["status"]) if "status" in boot else None, d["boot"])
    _eq(failures, "boot pc", boot.get("pc"), IDLE_PC)
    _eq(failures, "boot dma busy", boot.get("dma_busy"), 0)


def _check_cycles(rec, failures):
    d = derive()
    for key, name in (("cycle1", "c1"), ("cycle2", "c2")):
        cyc = rec.get(key) or {}
        _eq(failures, key + " status", norm(cyc["status"]) if "status" in cyc else None, d[name])
        _eq(failures, key + " pc", cyc.get("pc"), IDLE_PC)
        _eq(failures, key + " mi pending", cyc.get("mi"), 1)
        _eq(failures, key + " status after clear",
            norm(cyc["status_after"]) if "status_after" in cyc else None, d[name + "_after"])
        _eq(failures, key + " mi after clear", cyc.get("mi_after"), 0)
        _eq(failures, key + " pc after clear", cyc.get("pc_after"), IDLE_PC)


def _check_memory(rec, failures):
    mem = rec.get("memory") or {}
    layout = parse_layout()
    _eq(failures, "imem 0x800..0x83F", mem.get("imem_800"), pattern_in().hex())
    _eq(failures, "dmem 0x0E4", mem.get("dmem_0e4"), 0)
    _eq(failures, "overlay table", mem.get("overlay_table"), overlay_table_expected(layout).hex())
    _eq(failures, "rdram out", mem.get("rdram_out"), (pattern_out() + bytes(32)).hex())


def _check_sweep(rec, failures, allow_lost_second=False):
    sweep = rec.get("sweep") or []
    if len(sweep) != SWEEP_COUNT:
        failures.append("sweep length: got %d, want %d" % (len(sweep), SWEEP_COUNT))
        return
    for offset, row in enumerate(sweep):
        edges = row.get("edges")
        if allow_lost_second:
            if edges not in (1, 2):
                failures.append("offset %d: edges %r not in (1, 2)" % (offset, edges))
                continue
        elif edges != 2:
            failures.append("offset %d: edges %r, want 2" % (offset, edges))
            continue
        status = norm(row.get("status", 0))
        if edges == 2 or not allow_lost_second:
            if not (status & HALT and status & BROKE):
                failures.append("offset %d: final status %s lacks HALT and BROKE" % (offset, hex(status)))
            if status & SIG2:
                failures.append("offset %d: SIG2 still set" % offset)
            if row.get("pc") != IDLE_PC:
                failures.append("offset %d: final pc %r, want 0x018" % (offset, row.get("pc")))


def check_main(rec):
    """The success checker for the accepted ROM: returns a list of failures (empty = PASS)."""
    failures = []
    if rec.get("variant") not in (None, "main"):
        failures.append("variant %r is not the accepted ROM" % rec.get("variant"))
    _check_boot(rec, failures)
    _check_cycles(rec, failures)
    _check_memory(rec, failures)
    _check_sweep(rec, failures)
    return failures


def check_single_flush(rec):
    """The control ROM without flush B: boot, cycles and memory as the main ROM; the sweep must
    lose at least one second write (edges == 1) and never produce a third edge."""
    failures = []
    _check_boot(rec, failures)
    _check_cycles(rec, failures)
    _check_memory(rec, failures)
    _check_sweep(rec, failures, allow_lost_second=True)
    if not any(row.get("edges") == 1 for row in rec.get("sweep") or []):
        failures.append("single-flush control lost no second write (coverage assertion, software policy)")
    return failures


def check_wrong_overlay(rec):
    """The wrong-overlay control behaves as the protocol contract says (the control passes);
    the main success checker must report FAIL for the same record."""
    failures = []
    d = derive()
    _check_boot(rec, failures)
    w = rec.get("wrong") or {}
    _eq(failures, "wrong status", norm(w["status"]) if "status" in w else None, d["wrong_overlay"])
    if w.get("status") is not None and norm(w["status"]) & SIG0:
        failures.append("wrong: SIG0 set (an earlier set-SIG0 write ran)")
    if w.get("status") is not None and norm(w["status"]) & SIG2:
        failures.append("wrong: a syncpoint edge appeared")
    _eq(failures, "wrong pc", w.get("pc"), ASSERT_PC)
    _eq(failures, "wrong status after second flush",
        norm(w["status2"]) if "status2" in w else None, d["wrong_overlay"])
    _eq(failures, "wrong pc after second flush", w.get("pc2"), ASSERT_PC)
    word = (rec.get("memory") or {}).get("imem_280_word")
    if word is None or not is_break(word):
        failures.append("IMEM 0x280 is not a BREAK by fields: %r" % word)
    return failures


# ---- coverage assertions (enforced by plan 13-15 from the observer's per-offset records) ----

def offset_class(b_write_tick, window_open_tick, window_close_tick):
    if b_write_tick < window_open_tick:
        return "before"
    if b_write_tick <= window_close_tick:
        return "inside"
    return "after"


def check_coverage(cov):
    """cov = {"offsets": [{"offset", "b_write_tick", "window_open_tick", "window_close_tick"}...],
              "bank_conflict_stalls": {"imem": n, "dmem": n}}"""
    failures = []
    seen = set()
    for row in cov.get("offsets") or []:
        if row["window_close_tick"] < row["window_open_tick"]:
            failures.append("offset %s: window closes before it opens" % row.get("offset"))
            continue
        seen.add(offset_class(row["b_write_tick"], row["window_open_tick"], row["window_close_tick"]))
    for cls in ("before", "inside", "after"):
        if cls not in seen:
            failures.append("coverage: no offset whose first B write lands %s the idle race window" % cls)
    banks = cov.get("bank_conflict_stalls") or {}
    for bank in ("imem", "dmem"):
        if not banks.get(bank):
            failures.append("coverage: no bank-conflict stall in the %s bank" % bank)
    return failures


# ---- selftest ---------------------------------------------------------------

def _good_main():
    d = derive()
    layout = parse_layout()
    rec = {"variant": "main",
           "boot": {"status": d["boot"] | SIG_MORE, "pc": IDLE_PC, "dma_busy": 0},
           "cycle1": {"status": d["c1"], "pc": IDLE_PC, "mi": 1, "status_after": d["c1_after"],
                      "pc_after": IDLE_PC, "mi_after": 0},
           "cycle2": {"status": d["c2"], "pc": IDLE_PC, "mi": 1, "status_after": d["c2_after"],
                      "pc_after": IDLE_PC, "mi_after": 0},
           "memory": {"imem_800": pattern_in().hex(), "dmem_0e4": 0,
                      "overlay_table": overlay_table_expected(layout).hex(),
                      "rdram_out": (pattern_out() + bytes(32)).hex()},
           "sweep": [{"edges": 2, "status": d["c2_after"], "pc": IDLE_PC} for _ in range(SWEEP_COUNT)]}
    return rec


def _wrong_overlay():
    d = derive()
    return {"variant": "wrong-overlay",
            "boot": {"status": d["boot"], "pc": IDLE_PC, "dma_busy": 0},
            "wrong": {"status": d["wrong_overlay"], "pc": ASSERT_PC, "mi": 0,
                      "status2": d["wrong_overlay"], "pc2": ASSERT_PC, "mi2": 0},
            "memory": {"imem_280_word": 0x0000000D},   # authored field-level BREAK: SPECIAL, function 0x0D
            "sweep": []}


def _good_coverage():
    rows = [{"offset": 0, "b_write_tick": 90, "window_open_tick": 100, "window_close_tick": 106},
            {"offset": 1, "b_write_tick": 102, "window_open_tick": 100, "window_close_tick": 106},
            {"offset": 2, "b_write_tick": 120, "window_open_tick": 100, "window_close_tick": 106}]
    return {"offsets": rows, "bank_conflict_stalls": {"imem": 3, "dmem": 2}}


def _case(failures_list, name, fn):
    try:
        ok = bool(fn())
    except Exception as exc:  # an oracle that raises fails the case
        print("FAIL %s (%s: %s)" % (name, type(exc).__name__, exc))
        failures_list.append(name)
        return
    print("%s %s" % ("ok  " if ok else "FAIL", name))
    if not ok:
        failures_list.append(name)


def selftest():
    bad = []
    forbidden = "0x00" + "ba" + "000d"   # no corpus instruction word may appear in a tracked file

    def mutate(rec, path, value):
        node = rec
        for key in path[:-1]:
            node = node[key]
        node[path[-1]] = value
        return rec

    _case(bad, "layout include parses and carries the contract addresses",
          lambda: parse_layout()["QT_PHYS_QUEUE"] == 0x00200000 and parse_layout()["QT_SWEEP_COUNT"] == SWEEP_COUNT
          and parse_layout()["QT_CMD_WS_SET_SIG0"] == 0x06000400 and parse_layout()["QT_CMD_WS_CLR0_SET1"] == 0x06001200)
    _case(bad, "status arithmetic derived from write words equals the committed literals",
          lambda: [derive()[k] for k in ("boot", "c1", "c1_after", "c2", "c2_after")] ==
          [0x3003, 0x3283, 0x3083, 0x3303, 0x3103])
    _case(bad, "good accepted-ROM sample passes the success checker", lambda: check_main(_good_main()) == [])
    _case(bad, "wrong-overlay sample is reported FAIL by the accepted-ROM success checker",
          lambda: check_main(_wrong_overlay()) != [])
    _case(bad, "wrong-overlay sample passes its own control checker", lambda: check_wrong_overlay(_wrong_overlay()) == [])
    _case(bad, "wrong-overlay control with PC 0x018 (no assertion path) fails",
          lambda: check_wrong_overlay(mutate(_wrong_overlay(), ["wrong", "pc"], IDLE_PC)) != [])
    _case(bad, "wrong-overlay control with SIG0 set fails",
          lambda: check_wrong_overlay(mutate(_wrong_overlay(), ["wrong", "status"], 0x3083)) != [])
    _case(bad, "wrong-overlay control whose IMEM word is not a BREAK by fields fails",
          lambda: check_wrong_overlay(mutate(_wrong_overlay(), ["memory", "imem_280_word"], 0x00000020)) != [])
    _case(bad, "sweep with one missing syncpoint edge fails",
          lambda: check_main(mutate(_good_main(), ["sweep", 17, "edges"], 1)) != [])
    _case(bad, "sweep with three syncpoint edges fails",
          lambda: check_main(mutate(_good_main(), ["sweep", 200, "edges"], 3)) != [])
    _case(bad, "sweep ending with SIG2 set fails",
          lambda: check_main(mutate(_good_main(), ["sweep", 5, "status"], 0x3283)) != [])
    _case(bad, "wrong cycle 1 status (both WriteStatus words in one cycle: 0x3303) fails",
          lambda: check_main(mutate(_good_main(), ["cycle1", "status"], 0x3303)) != [])
    _case(bad, "RDRAM out with a nonzero second half fails",
          lambda: check_main(mutate(_good_main(), ["memory", "rdram_out"],
                                    (pattern_out() + bytes([1] * 32)).hex())) != [])
    _case(bad, "coverage sample with all three classes and both banks passes",
          lambda: check_coverage(_good_coverage()) == [])
    _case(bad, "coverage sample missing the inside-the-window class fails",
          lambda: check_coverage(mutate(_good_coverage(), ["offsets", 1, "b_write_tick"], 130)) != [])
    _case(bad, "coverage sample missing the before class fails",
          lambda: check_coverage(mutate(_good_coverage(), ["offsets", 0, "b_write_tick"], 104)) != [])
    _case(bad, "coverage sample missing the after class fails",
          lambda: check_coverage(mutate(_good_coverage(), ["offsets", 2, "b_write_tick"], 101)) != [])
    _case(bad, "coverage sample without a DMEM bank-conflict stall fails",
          lambda: check_coverage(mutate(_good_coverage(), ["bank_conflict_stalls", "dmem"], 0)) != [])

    def single_good():
        rec = _good_main()
        rec["sweep"][3] = {"edges": 1, "status": 0x3103, "pc": IDLE_PC}
        return rec

    _case(bad, "single-flush control that loses a second write passes", lambda: check_single_flush(single_good()) == [])
    _case(bad, "single-flush control that loses nothing fails", lambda: check_single_flush(_good_main()) != [])

    def decode_roundtrip():
        layout = parse_layout()
        block = bytearray(8192)
        block[layout["R_BOOT_STATUS"]:layout["R_BOOT_STATUS"] + 4] = (0x7003).to_bytes(4, "big")
        at = layout["R_SWEEP_BASE"] + 7 * layout["QT_SWEEP_STRIDE"]
        block[at:at + 12] = (2).to_bytes(4, "big") + (0x3103).to_bytes(4, "big") + IDLE_PC.to_bytes(4, "big")
        rec = decode_results(bytes(block))
        return rec["boot"]["status"] == 0x7003 and rec["sweep"][7] == {"edges": 2, "status": 0x3103, "pc": IDLE_PC} \
            and len(rec["sweep"]) == SWEEP_COUNT

    _case(bad, "results block decodes at the layout offsets", decode_roundtrip)

    def file_matches():
        if not os.path.exists(EXPECTED_PATH):
            return False
        with open(EXPECTED_PATH, encoding="utf-8") as handle:
            return handle.read() == expected_text()

    _case(bad, "committed expectation file equals the regenerated text", file_matches)

    def doc_matches():
        with open(DOC_PATH, encoding="utf-8") as handle:
            doc = handle.read()
        d = derive()
        literals = ["0x%04X" % d[k] for k in ("boot", "c1", "c1_after", "c2", "c2_after")]
        return all(lit in doc for lit in literals) and "0x%03X" % ASSERT_PC in doc and "0x018" in doc

    _case(bad, "the document carries the same expected table as the oracle", doc_matches)

    def no_forbidden():
        for path in (os.path.abspath(__file__), DOC_PATH, LAYOUT_PATH):
            with open(path, encoding="utf-8") as handle:
                if forbidden.lower() in handle.read().lower():
                    return False
        return True

    _case(bad, "no corpus instruction word appears in the oracle, the include or the document", no_forbidden)
    if bad:
        print("qtrace oracle selftest FAIL (%d case(s))" % len(bad))
        return 1
    print("qtrace oracle selftest PASS")
    return 0


def main(argv):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--selftest", action="store_true")
    parser.add_argument("--write")
    parser.add_argument("--check")
    parser.add_argument("--print", action="store_true", dest="show")
    args = parser.parse_args(argv)
    if args.selftest:
        return selftest()
    if args.write:
        with open(args.write, "w", encoding="utf-8") as handle:
            handle.write(expected_text())
        return 0
    if args.check:
        with open(args.check, encoding="utf-8") as handle:
            return 0 if handle.read() == expected_text() else 1
    if args.show:
        sys.stdout.write(expected_text())
        return 0
    parser.print_usage(sys.stderr)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
