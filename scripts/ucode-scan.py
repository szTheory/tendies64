#!/usr/bin/env python3
"""Static refusal scan of the three pinned RSP microcode text segments (plan 13-06, UCODE-03).

The segments are built from the pinned sources by scripts/build-ucode.sh and live only under the
ignored build tree. This script never prints or tracks an instruction word: it prints counts and
refusal rows named by label, mnemonic and field only. Raw words are written to files under
build/ucode-scan (ignored) for the core probe (core/tests/test_ucode_scan.c) to read.

Two classifiers must agree: the authored table (scripts/ucode_decode_table.py, transcribed from the
specification) and the probe, which puts each distinct word into IMEM on the target profile and
records what the core does. The ledger docs/spec/rsp-corpus-refusals.tsv owns the requirement,
phase, status and consequence of every refused encoding and register access.

Modes (several may be given, they run in order):
  --extract    read the three text segments, check sizes (648, 3360, 3768), write the distinct words
               and the per-microcode offset list, print counts only
  --classify   apply the authored table to every word: per-microcode totals and refused-by-spec
               counts; exits 1 on any unclassified word or a count other than the regression pin
  --empty-table  with --classify: use the empty table (the RED run; every word is unclassified)
  --agree      compare the probe output (T64_UCODE_PROBE_OUT) with the table; exit 1 on any
               disagreement or any distinct word missing from the probe output
  --ledger     enforce the ledger rules against the probe refusals
  --selftest   controls on SYNTHETIC inputs (no corpus needed)

Exit codes: 0 pass, 1 a finding, 2 usage or missing input. Standard library only; run with
`python3 -B`.
"""

import glob
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)

import ucode_decode_table as table  # noqa: E402

# microcode name used in the ledger, source segment stem, text size in bytes
MICROCODES = (
    ("kernel", "rsp_queue", 648),
    ("mixer", "rsp_mixer", 3360),
    ("rdpq", "rsp_rdpq", 3768),
)
EXPECT_TOTAL_WORDS = 1944
# Regression pins of the pinned bytes (observed from the build, never an independent fact).
PIN_DISTINCT_WORDS = 1195
# regression pins; rdpq moved from 28 to 8 and the total from 39 to 19 with plan 15-06 (the table
# follows the family rows of docs/spec/rsp-family-decode-cases.md: 20 P15-B and P15-C words accepted);
# rdpq moved from 8 to 0, mixer from 11 to 7 and the total from 19 to 7 with plan 15-07 (row V1 of
# docs/spec/rsp-family-accumulator-cases.md: VSAR raw 8 and 9 accepted, which also accepts the four
# mixer VSAR words of the cut compressed-audio routine, orchestrator adjudication 2)
PIN_REFUSED = {"kernel": 0, "mixer": 7, "rdpq": 0}
PIN_REFUSED_TOTAL = 7

SCAN_DIR = os.path.join(ROOT, "build", "ucode-scan")
WORDS_FILE = os.path.join(SCAN_DIR, "words.txt")
BY_OFFSET_FILE = os.path.join(SCAN_DIR, "words-by-offset.tsv")
LEDGER_FILE = os.path.join(ROOT, "docs", "spec", "rsp-corpus-refusals.tsv")

LEDGER_COLUMNS = ("microcode", "text offset", "upstream label", "mnemonic", "field",
                  "requirement", "phase", "status", "consequence")
STATUSES = ("open", "closed", "cut")
# plan 15-07 recorded correction (orchestrator adjudication 2): a cut row whose consequence begins with
# this marker is outside the equation and must have no probe refusal, like a closed row
INCIDENTAL = "cut, incidentally accepted"
KINDS = ("REGISTER", "RESEARCH")


def say(msg):
    print(msg)


def fail(msg):
    print("ucode-scan: FINDING: " + msg, file=sys.stderr)


# --- segments -------------------------------------------------------------------------------

def find_out_dir():
    pins = sorted(glob.glob(os.path.join(ROOT, "build", "fixtures", "ucode", "*", "out")))
    pins = [p for p in pins if os.path.isdir(p)]
    if len(pins) != 1:
        raise SystemExit("ucode-scan: expected exactly one built segment directory, found %d (run "
                         "scripts/build-ucode.sh --build)" % len(pins))
    return pins[0]


def load_segments(out_dir):
    """Return {microcode: [word, ...]} from the three text segments, checking the sizes."""
    segs = {}
    for name, stem, size in MICROCODES:
        path = os.path.join(out_dir, stem + ".text.bin")
        if not os.path.isfile(path):
            raise SystemExit("ucode-scan: missing segment %s.text.bin" % stem)
        data = open(path, "rb").read()
        if len(data) != size:
            raise SystemExit("ucode-scan: %s text is %d bytes, expected %d" % (stem, len(data), size))
        segs[name] = list(struct.unpack(">%dI" % (size // 4), data))
    return segs


def distinct_words(segs):
    seen = []
    have = set()
    for name, _, _ in MICROCODES:
        for w in segs[name]:
            if w not in have:
                have.add(w)
                seen.append(w)
    return sorted(seen)


def classify_all(segs, classify):
    """Return {(microcode, offset): verdict}."""
    out = {}
    for name, _, _ in MICROCODES:
        for i, w in enumerate(segs[name]):
            out[(name, i * 4)] = classify(w)
    return out


def hexw(w):
    return "%08x" % w


# --- modes ----------------------------------------------------------------------------------

def mode_extract():
    segs = load_segments(find_out_dir())
    total = sum(len(v) for v in segs.values())
    if total != EXPECT_TOTAL_WORDS:
        fail("word total %d, expected %d" % (total, EXPECT_TOTAL_WORDS))
        return 1
    words = distinct_words(segs)
    os.makedirs(SCAN_DIR, exist_ok=True)
    with open(WORDS_FILE, "w") as f:
        for w in words:
            f.write(hexw(w) + "\n")
    with open(BY_OFFSET_FILE, "w") as f:
        for name, _, _ in MICROCODES:
            for i, w in enumerate(segs[name]):
                f.write("%s\t0x%x\t%s\n" % (name, i * 4, hexw(w)))
    say("ucode-scan extract: %d words in total (kernel %d, mixer %d, rdpq %d), %d distinct" % (
        total, len(segs["kernel"]), len(segs["mixer"]), len(segs["rdpq"]), len(words)))
    if len(words) != PIN_DISTINCT_WORDS:
        fail("distinct word count %d differs from the regression pin %d" % (len(words), PIN_DISTINCT_WORDS))
        return 1
    return 0


def mode_classify(empty):
    segs = load_segments(find_out_dir())
    cls = table.classify_empty if empty else table.classify
    verdicts = classify_all(segs, cls)
    rc = 0
    refused_total = 0
    unspecified_total = 0
    unclassified = 0
    for name, _, _ in MICROCODES:
        counts = {}
        for (n, _off), v in verdicts.items():
            if n == name:
                counts[v.status] = counts.get(v.status, 0) + 1
        refused = counts.get(table.REFUSED, 0)
        refused_total += refused
        unspecified_total += counts.get(table.UNSPECIFIED, 0)
        unclassified += counts.get(table.UNCLASSIFIED, 0)
        say("ucode-scan classify %s: %d words, %d accepted, %d refused-by-spec, %d unspecified, "
            "%d unclassified" % (name, len(segs[name]), counts.get(table.ACCEPTED, 0), refused,
                                 counts.get(table.UNSPECIFIED, 0), counts.get(table.UNCLASSIFIED, 0)))
        if not empty and refused != PIN_REFUSED[name]:
            fail("%s refused-by-spec %d differs from the regression pin %d" % (name, refused, PIN_REFUSED[name]))
            rc = 1
    say("ucode-scan classify: refused-by-spec total %d, unspecified %d, unclassified %d" % (
        refused_total, unspecified_total, unclassified))
    if unclassified:
        fail("%d words are unclassified" % unclassified)
        rc = 1
    if unspecified_total:
        fail("%d words hit forms the specification is silent about; each needs a written row" % unspecified_total)
        rc = 1
    if not empty and refused_total != PIN_REFUSED_TOTAL:
        fail("refused-by-spec total %d differs from the regression pin %d" % (refused_total, PIN_REFUSED_TOTAL))
        rc = 1
    return rc


def read_probe(path):
    """Return {word: (outcome, reason)} from the probe output file."""
    probe = {}
    with open(path) as f:
        for line in f:
            line = line.rstrip("\n")
            if not line:
                continue
            cols = line.split("\t")
            if len(cols) != 3 or len(cols[0]) != 8 or cols[1] not in ("accepted", "refused"):
                raise SystemExit("ucode-scan: malformed probe line")
            probe[int(cols[0], 16)] = (cols[1], cols[2])
    return probe


def check_agree(words, probe, classify):
    """Return a list of finding messages (never a word)."""
    msgs = []
    missing = 0
    disagree = 0
    for w in words:
        if w not in probe:
            missing += 1
            continue
        v = classify(w)
        predicted = "refused" if v.status == table.REFUSED else "accepted"
        if predicted != probe[w][0]:
            disagree += 1
            msgs.append("disagreement: table says %s (%s %s), probe says %s (%s)" % (
                predicted, v.mnemonic, v.field, probe[w][0], probe[w][1]))
    if missing:
        msgs.append("%d distinct words are missing from the probe output" % missing)
    if disagree:
        msgs.insert(0, "%d disagreements between the table and the probe" % disagree)
    return msgs


def probe_path():
    p = os.environ.get("T64_UCODE_PROBE_OUT")
    if not p or not os.path.isfile(p):
        raise SystemExit("ucode-scan: T64_UCODE_PROBE_OUT is unset or the probe output is missing "
                         "(run unit.core.ucode.probe first)")
    return p


def mode_agree():
    segs = load_segments(find_out_dir())
    words = distinct_words(segs)
    probe = read_probe(probe_path())
    msgs = check_agree(words, probe, table.classify)
    refused = sum(1 for w in words if probe.get(w, ("", ""))[0] == "refused")
    say("ucode-scan agree: %d distinct words, %d probe-refused distinct words, %d findings" % (
        len(words), refused, len(msgs)))
    for m in msgs:
        fail(m)
    return 1 if msgs else 0


# --- ledger ---------------------------------------------------------------------------------

def parse_ledger(text):
    """Return (rows, errors); a row is a dict keyed by LEDGER_COLUMNS."""
    rows, errors = [], []
    for n, line in enumerate(text.split("\n"), 1):
        if not line or line.startswith("#"):
            continue
        cols = line.split("\t")
        if len(cols) != len(LEDGER_COLUMNS):
            errors.append("ledger line %d has %d columns, expected %d" % (n, len(cols), len(LEDGER_COLUMNS)))
            continue
        row = dict(zip(LEDGER_COLUMNS, cols))
        row["_line"] = n
        if row["status"] not in STATUSES:
            errors.append("ledger line %d has status outside the vocabulary" % n)
        if not row["consequence"].strip():
            errors.append("ledger line %d has an empty consequence" % n)
        if not row["requirement"].strip() or not row["phase"].strip():
            errors.append("ledger line %d has an empty requirement or phase" % n)
        rows.append(row)
    return rows, errors


def raw_word_findings(text):
    import re
    out = []
    for n, line in enumerate(text.split("\n"), 1):
        if re.search(r"(?<![0-9A-Za-z])(0x)?[0-9a-fA-F]{8}(?![0-9A-Za-z])", line):
            out.append("ledger line %d holds an eight-hex-digit token (a raw word?)" % n)
    return out


def _incidental(row):
    return row["status"] == "cut" and row["consequence"].startswith(INCIDENTAL)


def check_ledger(rows, errors, text, segs, probe, classify):
    """Return a list of finding messages."""
    msgs = list(errors) + raw_word_findings(text)
    refused = {}
    for name, _, _ in MICROCODES:
        for i, w in enumerate(segs[name]):
            if probe.get(w, ("accepted", ""))[0] == "refused":
                refused[(name, i * 4)] = classify(w)
    seen = set()
    for row in rows:
        kind = row["mnemonic"]
        if kind in KINDS:
            continue
        try:
            key = (row["microcode"], int(row["text offset"], 16))
        except ValueError:
            msgs.append("ledger line %d has a text offset that is not hexadecimal" % row["_line"])
            continue
        if key in seen:
            msgs.append("ledger line %d repeats a row for the same word" % row["_line"])
        seen.add(key)
        if row["status"] == "closed" or _incidental(row):
            if key in refused:
                msgs.append("ledger line %d is closed but the probe still refuses its word" % row["_line"])
            continue
        if key not in refused:
            msgs.append("ledger line %d has no matching probe refusal" % row["_line"])
            continue
        v = refused[key]
        if kind != v.mnemonic or row["field"] != v.field:
            msgs.append("ledger line %d field mismatch: row says %s %s, the table says %s %s" % (
                row["_line"], kind, row["field"], v.mnemonic, v.field))
    open_cut = {k for k in seen}
    for key in sorted(refused):
        if key not in open_cut:
            msgs.append("missing ledger row for a refused word of %s at offset 0x%x" % key)
    return msgs


def mode_ledger():
    segs = load_segments(find_out_dir())
    probe = read_probe(probe_path())
    if not os.path.isfile(LEDGER_FILE):
        raise SystemExit("ucode-scan: the ledger file is missing")
    text = open(LEDGER_FILE).read()
    rows, errors = parse_ledger(text)
    msgs = check_ledger(rows, errors, text, segs, probe, table.classify)
    n_refused = sum(1 for r in rows if r["mnemonic"] not in KINDS and r["status"] != "closed"
                    and not _incidental(r))
    say("ucode-scan ledger: %d rows (%d refused-word rows open or cut), %d findings" % (
        len(rows), n_refused, len(msgs)))
    for m in msgs:
        fail(m)
    return 1 if msgs else 0


# --- selftest -------------------------------------------------------------------------------

def _enc_cop2_vector(funct, e=0, de=0, vt=0, vd=0):
    return (18 << 26) | (1 << 25) | (e << 21) | (vt << 16) | (de << 11) | (vd << 6) | funct


def _enc_vmem(opcode, sub, e=0, base=0, vt=0, off=0):
    return (opcode << 26) | (base << 21) | (vt << 16) | (sub << 11) | (e << 7) | off


def selftest():
    errors = []

    def expect(cond, what):
        if not cond:
            errors.append(what)

    # controls on the table: a known retired word and a known refused word
    good = table.classify(_enc_cop2_vector(0x10))      # VADD, element 0
    expect(good.status == table.ACCEPTED, "known supported word is not accepted")
    bad = table.classify(_enc_cop2_vector(0x1D, e=8), family=False)   # VSAR raw element 8, earlier id
    expect(bad.status == table.REFUSED and bad.mnemonic == "VSAR" and bad.field == "raw-element=8",
           "known refused VSAR raw element 8 is not refused with its field on an earlier id")
    expect(table.classify(_enc_cop2_vector(0x1D, e=8)).status == table.ACCEPTED,
           "VSAR raw element 8 not accepted on the family")
    expect(table.classify(_enc_cop2_vector(0x1D, e=11)).status == table.REFUSED,
           "VSAR raw element 11 not refused on the family")
    expect(table.classify(_enc_cop2_vector(0x1D, e=2)).status == table.ACCEPTED, "VSAR element 2 not accepted")
    expect(table.classify(_enc_vmem(50, 4, e=2)).status == table.REFUSED, "LQV element 2 not refused")
    expect(table.classify(_enc_vmem(50, 3, e=8)).status == table.ACCEPTED, "LDV element 8 not accepted")
    expect(table.classify(_enc_vmem(50, 3, e=4), family=False).status == table.REFUSED,
           "LDV element 4 not refused on an earlier id")
    expect(table.classify(_enc_vmem(50, 3, e=4)).status == table.ACCEPTED,
           "LDV element 4 not accepted on the family")
    expect(table.classify(_enc_cop2_vector(0x33, de=9), family=False).status == table.REFUSED,
           "VMOV destination 9 not refused on an earlier id")
    expect(table.classify(_enc_cop2_vector(0x33, de=9)).status == table.ACCEPTED,
           "VMOV destination 9 not accepted on the family")
    expect(table.classify_empty(0).status == table.UNCLASSIFIED, "the empty table classifies a word")

    # synthetic segments (words built from fields, never copied from the corpus)
    sizes = {"kernel": 6, "mixer": 6, "rdpq": 6}
    reserved = _enc_cop2_vector(0x12)                   # reserved vector function: the seeded reserved word
    filler = _enc_cop2_vector(0x10)
    segs = {
        "kernel": [filler] * 6,
        "mixer": [filler, _enc_vmem(50, 4, e=2), filler, filler, _enc_cop2_vector(0x1D, e=9), filler],
        "rdpq": [filler, filler, _enc_cop2_vector(0x33, de=17), filler, reserved, filler],
    }
    del sizes

    def run_probe(words):
        probe = {}
        for w in words:
            v = table.classify(w)
            probe[w] = ("refused" if v.status == table.REFUSED else "accepted", "synthetic")
        return probe

    words = distinct_words(segs)
    probe = run_probe(words)
    expect(not check_agree(words, probe, table.classify), "agreement fails on a consistent probe")
    refused_list = [(n, o) for n in segs for o, w in enumerate(segs[n]) if table.classify(w).status == table.REFUSED]
    expect(("rdpq", 4) in refused_list, "seeded reserved word is not in the refused list")
    probe_bad = dict(probe)
    probe_bad[reserved] = ("accepted", "synthetic")
    expect(any("disagreement" in m for m in check_agree(words, probe_bad, table.classify)),
           "a probe disagreement does not fail")
    probe_short = {w: v for w, v in probe.items() if w != reserved}
    expect(any("missing" in m for m in check_agree(words, probe_short, table.classify)),
           "a word missing from the probe does not fail")

    hdr = "# synthetic\n"
    base_rows = [
        "mixer\t0x4\tLabelA\tLQV\telement=2\tnone\tnone\tcut\tcut with the routine",
        "mixer\t0x10\tLabelA\tVSAR\traw-element=9\tnone\tnone\tcut\tcut, incidentally accepted, never executed",
        "rdpq\t0x8\tLabelB\tVMOV\tdestination=17\tVID-10\t15\topen\tslot",
        "rdpq\t0x10\tLabelB\tCOP2-VECTOR\tfunction=18\tVID-10\t15\topen\tslot",
        "kernel\t0x0\tLabelC\tREGISTER\tbreak resume\tRSP-06\t13\topen\tregister row",
    ]
    # the synthetic offsets above are byte offsets of the synthetic words (4 bytes each)
    rows_ok = [r.replace("\t0x4\t", "\t0x4\t") for r in base_rows]

    def ledger(rows_text):
        text = hdr + "\n".join(rows_text) + "\n"
        rows, errs = parse_ledger(text)
        return check_ledger(rows, errs, text, segs, probe, table.classify)

    expect(ledger(rows_ok) == [], "a correct synthetic ledger fails: %r" % ledger(rows_ok))
    dropped = ledger(rows_ok[1:])
    expect(any("missing ledger row" in m for m in dropped), "a dropped ledger row does not fail")
    extra = ledger(rows_ok + ["mixer\t0x0\tLabelA\tLQV\telement=2\tnone\tnone\tcut\tcut with the routine"])
    expect(any("no matching probe refusal" in m for m in extra), "an extra ledger row does not fail")
    wrong = ledger([rows_ok[0].replace("element=2", "element=4")] + rows_ok[1:])
    expect(any("field mismatch" in m for m in wrong), "a wrong field does not fail")
    closed_still = ledger([rows_ok[0].replace("\tcut\t", "\tclosed\t")] + rows_ok[1:])
    expect(any("closed but the probe still refuses" in m for m in closed_still),
           "a closed row with a live refusal does not fail")
    retired_probe = dict(probe)
    retired_probe[segs["mixer"][1]] = ("accepted", "synthetic")
    text = hdr + "\n".join([rows_ok[0].replace("\tcut\t", "\tclosed\t")] + rows_ok[1:]) + "\n"
    rows, errs = parse_ledger(text)
    retired = check_ledger(rows, errs, text, segs, retired_probe, table.classify)
    expect(retired == [], "a closed row does not retire its entry: %r" % retired)
    live_incidental = dict(probe)
    live_incidental[segs["mixer"][4]] = ("refused", "synthetic")
    text = hdr + "\n".join(rows_ok) + "\n"
    rows, errs = parse_ledger(text)
    live = check_ledger(rows, errs, text, segs, live_incidental, lambda w: table.classify(w, family=False))
    expect(any("closed but the probe still refuses" in m for m in live),
           "an incidentally accepted cut row with a live refusal does not fail")
    plain_cut = ledger([rows_ok[0], rows_ok[1].replace("cut, incidentally accepted, never executed",
                                                       "cut with the routine")] + rows_ok[2:])
    expect(any("no matching probe refusal" in m for m in plain_cut),
           "a plain cut row for an accepted word does not fail")
    badvocab = ledger([rows_ok[0].replace("\tcut\t", "\tmaybe\t")] + rows_ok[1:])
    expect(any("vocabulary" in m for m in badvocab), "a status outside the vocabulary does not fail")
    cols = ledger([rows_ok[0] + "\textra"] + rows_ok[1:])
    expect(any("columns" in m for m in cols), "a tenth column does not fail")
    raw = ledger([rows_ok[0].replace("LabelA", "deadbeef")] + rows_ok[1:])
    expect(any("raw word" in m for m in raw), "a raw eight-hex-digit token does not fail")

    for e in errors:
        fail("selftest: " + e)
    if errors:
        return 1
    say("ucode-scan selftest PASS (18 controls)")
    return 0


def main(argv):
    modes = [a for a in argv if a.startswith("--")]
    known = {"--extract", "--classify", "--empty-table", "--agree", "--ledger", "--selftest"}
    if not modes or any(m not in known for m in modes):
        print(__doc__, file=sys.stderr)
        return 2
    empty = "--empty-table" in modes
    rc = 0
    for m in modes:
        if m == "--extract":
            rc |= mode_extract()
        elif m == "--classify":
            rc |= mode_classify(empty)
        elif m == "--agree":
            rc |= mode_agree()
        elif m == "--ledger":
            rc |= mode_ledger()
        elif m == "--selftest":
            rc |= selftest()
    return 1 if rc else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
