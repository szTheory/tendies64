#!/usr/bin/env python3
"""Pins-gated speed baseline for the queue tracer and mixer workloads (PERF-01, plan 14-06).

Standard library only; run with python3 -B. Not a test: this script is not registered with
CTest and is not called by scripts/gate.sh, scripts/preflight.sh or the CI workflow.

For each named workload the existing observer executable runs the accepted ROM on the named
profile, exactly as its CTest registration does, while the host wall time from process start to
exit is measured. Numbers are printed ONLY when every run's completion tick and final machine
digest, read from the observer record, equal the literal pins below. The pins are regression pins
copied from committed documents (never expectations); a mismatch prints the mismatch, no timing,
and exits 1. The script also refuses numbers when the one-minute load average is above 8.

The figures cover observer plus core (the observers step the machine one guest tick at a time),
measured on one build on one host class. They are not a performance, compatibility or hardware
claim, and no threshold is applied to them.

Usage:
  python3 -B scripts/perf-baseline.py                  five runs of each workload
  python3 -B scripts/perf-baseline.py --runs N         N runs of each workload
                                      [--workload qtrace|qmix]
  python3 -B scripts/perf-baseline.py --profile        one sampled run of the slower workload
  python3 -B scripts/perf-baseline.py --self-check     prove the two refusal paths

Test hooks (used by --self-check, accepted by hand):
  --wrong-pin       replace the qtrace digest pin in memory with a different 64-hex value
  --assume-load L   use L instead of os.getloadavg()[0]

Exit codes: 0 numbers printed (or self-check PASS), 1 pin mismatch (or self-check FAIL),
2 usage error, 3 host busy (load above 8, no numbers), 4 a workload could not run.
"""

import argparse
import json
import os
import re
import shutil
import signal
import statistics
import subprocess
import sys
import time
from pathlib import Path

# Literal pin table. Every pin is a regression pin copied from a committed document line named in
# the comment after it; a moved behavior moves its pin there first, never here from a run.
PINS = {
    "qtrace": {
        "observer": "build/gate/core/test_queue_tracer",
        "rom": "build/fixtures/phase13-qtrace-s32k.z64",
        "profile": "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k",
        "budget": 100000000,  # core/CMakeLists.txt:1262 (unit.core.qtrace.observe --budget)
        "completion_tick": 710481,  # docs/spec/rsp-queue-tracer.md:190
        "digest": "403e23686c42ef15de40a5c6e167ab3ef0472494e931096f97d8e800201b77b5",  # docs/spec/rsp-queue-tracer.md:195
    },
    "qmix": {
        "observer": "build/gate/core/test_qmix_observer",
        "rom": "build/fixtures/phase14-qmix-s32k.z64",
        "profile": "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k",
        "budget": 100000000,  # core/CMakeLists.txt:1290 (unit.core.qmix.observe --budget)
        "completion_tick": 1436658,  # docs/spec/audio-mixer-run.md:102
        "digest": "d97138e09ddf26138644b134ce8278c5d76f0fb612dfc1c3272281bde932fd60",  # docs/spec/audio-mixer-run.md:108
    },
}

MODEL_TICKS_PER_SECOND = 62500000
LOAD_LIMIT = 8.0
DEFAULT_RUNS = 5
LABEL = "host measurement of one build on one host class"
SCOPE_SENTENCE = (
    "These figures cover observer plus core (the observer steps the machine one guest tick at a "
    "time) for one build on one host; they are not a performance, compatibility or hardware claim."
)
TIMING_PREFIX = "timing "
WRONG_DIGEST = "0" * 63 + "1"
IPL3_REL = "build/fixtures/ipl3_compat.z64"
OUT_DIR_REL = "build/14-perf"
SAMPLER_SETTLE_SECONDS = 0.3

EXIT_OK = 0
EXIT_MISMATCH = 1
EXIT_BUSY = 3
EXIT_RUN = 4

ROOT = Path(__file__).resolve().parent.parent


def emit(line=""):
    print(line, flush=True)


def host_class():
    try:
        out = subprocess.run(["uname", "-sm"], check=True, capture_output=True, text=True).stdout
    except (OSError, subprocess.CalledProcessError):
        return "unknown"
    return out.strip() or "unknown"


def check_load(assume):
    """Return True when the host is quiet enough; print the refusal and return False otherwise."""
    if assume is not None:
        load = assume
    else:
        try:
            load = os.getloadavg()[0]
        except (AttributeError, OSError):
            emit("host busy: load average unavailable, no numbers")
            return False
    if load > LOAD_LIMIT:
        emit("host busy: load above 8, no numbers (one-minute load %.2f)" % load)
        return False
    return True


def run_once(name, pins, index, out_dir):
    """Run one observer process; return (seconds, record) or raise SystemExit(EXIT_RUN)."""
    observer = ROOT / pins["observer"]
    rom = ROOT / pins["rom"]
    for rel, path in ((pins["observer"], observer), (pins["rom"], rom), (IPL3_REL, ROOT / IPL3_REL)):
        if not path.is_file():
            emit("cannot run %s: missing %s (build the gate preset first)" % (name, rel))
            raise SystemExit(EXIT_RUN)
    record = out_dir / ("%s-run%d.json" % (name, index))
    log = out_dir / ("%s-run%d.log" % (name, index))
    if record.exists():
        record.unlink()
    cmd = [str(observer), "--rom", str(rom), "--profile", pins["profile"], "--out", str(record),
           "--budget", str(pins["budget"])]
    env = dict(os.environ)
    env["T64_TEST_IPL3_PATH"] = str(ROOT / IPL3_REL)
    with open(log, "wb") as sink:
        start = time.perf_counter_ns()
        proc = subprocess.run(cmd, cwd=str(ROOT), env=env, stdout=sink, stderr=subprocess.STDOUT)
        elapsed = time.perf_counter_ns() - start
    if proc.returncode != 0:
        emit("cannot run %s: observer exit %d (log under %s)" % (name, proc.returncode, OUT_DIR_REL))
        raise SystemExit(EXIT_RUN)
    try:
        data = json.loads(record.read_text())
    except (OSError, ValueError):
        emit("cannot run %s: unreadable record under %s" % (name, OUT_DIR_REL))
        raise SystemExit(EXIT_RUN)
    return elapsed / 1e9, data


def observed_fields(data):
    pins_obj = data.get("pins") if isinstance(data.get("pins"), dict) else {}
    return {
        "completed": data.get("completed"),
        "completion_tick": data.get("completion_tick"),
        "digest": pins_obj.get("digest"),
    }


def mismatches(name, pins, data):
    seen = observed_fields(data)
    found = []
    if seen["completed"] is not True:
        found.append("pin mismatch: workload %s field completed pinned True observed %r" % (name, seen["completed"]))
    for field in ("completion_tick", "digest"):
        if seen[field] != pins[field]:
            found.append("pin mismatch: workload %s field %s pinned %s observed %s"
                         % (name, field, pins[field], seen[field]))
    return found


def measure(table, names, runs):
    out_dir = ROOT / OUT_DIR_REL
    out_dir.mkdir(parents=True, exist_ok=True)
    results = {}
    for name in names:
        times = []
        for index in range(1, runs + 1):
            seconds, data = run_once(name, table[name], index, out_dir)
            bad = mismatches(name, table[name], data)
            if bad:
                for line in bad:
                    emit(line)
                emit("no timing printed: a pin does not match")
                raise SystemExit(EXIT_MISMATCH)
            times.append(seconds)
        results[name] = times
    return results


def report(table, results):
    lines = ["%s (uname -sm: %s)" % (LABEL, host_class())]
    for name, times in results.items():
        tick = table[name]["completion_tick"]
        median = statistics.median(times)
        lines.append(
            "%s%s: runs %d, median %.3f s, min %.3f s, max %.3f s, completion tick %d, "
            "guest ticks per host second %.0f, ratio to model time %.5f"
            % (TIMING_PREFIX, name, len(times), median, min(times), max(times), tick,
               tick / median, (tick / MODEL_TICKS_PER_SECOND) / median))
    lines.append(SCOPE_SENTENCE)
    return lines


# --- sampling profile --------------------------------------------------------------------------

PERF_ROW = re.compile(r"^\s*(?P<pct>\d+(?:\.\d+)?)%\s+(?:\S+\s+)*?\[[.k]\]\s+(?P<sym>.+?)\s*$")
HEX_TOKEN = re.compile(r"0x[0-9A-Fa-f]+")


def clean_symbol(sym):
    """Keep a symbol name only: drop offsets, addresses, file names and anything path-like."""
    sym = sym.strip()
    sym = re.sub(r"\s*\+\s*\d+$", "", sym)
    sym = re.sub(r"\s+\[[^\]]*\]$", "", sym)
    sym = re.sub(r"\s+[A-Za-z0-9_.-]+\.[ch]:\d+$", "", sym)
    if "/" in sym or "\\" in sym or HEX_TOKEN.search(sym) or sym.startswith("???") or not sym:
        return "(unsymbolized)"
    return sym


GRAPH_NODE = re.compile(r"^(?P<prefix>[ +!:|]*)(?P<count>\d+) (?P<rest>.*)$")


def summarize_sample(text):
    """Call graph of a macOS sample report -> ([(symbol, percent)], run samples, all samples).

    A node's self count is its count minus the counts of its children (samples whose top of
    stack is that node). Only samples whose stack passes through the observer's main function
    count as run samples (samples taken while the process was held in the loader before release
    do not); self counts of run samples are summed per symbol name and given as a percent of the
    run samples.
    """
    lines = text.splitlines()
    try:
        start = lines.index("Call graph:") + 1
    except ValueError:
        return [], 0, 0
    selfs = {}
    totals = {"all": 0, "run": 0}
    stack = []  # [depth, count, child_sum, symbol or None for a thread root, inside main]

    def finish(node):
        depth, count, child_sum, sym, in_main = node
        if sym is not None and in_main and count > child_sum:
            selfs[sym] = selfs.get(sym, 0) + count - child_sum
            totals["run"] += count - child_sum

    for line in lines[start:]:
        if not line.strip():
            break
        m = GRAPH_NODE.match(line)
        if not m:
            break
        depth = len(m.group("prefix"))
        count = int(m.group("count"))
        rest = m.group("rest")
        while stack and stack[-1][0] >= depth:
            finish(stack.pop())
        if stack:
            stack[-1][2] += count
            sym = clean_symbol(rest.split("  (in ", 1)[0])
            in_main = stack[-1][4] or sym == "main"
        else:
            totals["all"] += count
            sym = None
            in_main = False
        stack.append([depth, count, 0, sym, in_main])
    while stack:
        finish(stack.pop())
    if totals["run"] == 0:
        return [], 0, totals["all"]
    ranked = sorted(selfs.items(), key=lambda kv: (-kv[1], kv[0]))
    return [(sym, 100.0 * count / totals["run"]) for sym, count in ranked], totals["run"], totals["all"]


def summarize_perf(text):
    """perf report --stdio --sort symbol output -> [(symbol, percent)]."""
    merged = {}
    for line in text.splitlines():
        if line.lstrip().startswith("#"):
            continue
        m = PERF_ROW.match(line)
        if m:
            sym = clean_symbol(m.group("sym"))
            merged[sym] = merged.get(sym, 0.0) + float(m.group("pct"))
    ranked = sorted(merged.items(), key=lambda kv: (-kv[1], kv[0]))
    return ranked, None, None


def start_observer(name, pins, out_dir, tag):
    observer = ROOT / pins["observer"]
    rom = ROOT / pins["rom"]
    record = out_dir / ("%s-%s.json" % (name, tag))
    cmd = [str(observer), "--rom", str(rom), "--profile", pins["profile"], "--out", str(record),
           "--budget", str(pins["budget"])]
    env = dict(os.environ)
    env["T64_TEST_IPL3_PATH"] = str(ROOT / IPL3_REL)
    return cmd, env, record


def profile(table, assume_load):
    if not check_load(assume_load):
        return EXIT_BUSY
    sampler = shutil.which("sample")
    perf = shutil.which("perf")
    if sampler is None and perf is None:
        emit("profile: SKIP (neither sample nor perf exists; nothing installed)")
        return EXIT_OK
    # One pins-gated run of each workload decides which one is slower.
    results = measure(table, list(table), 1)
    slower = max(results, key=lambda n: results[n][0])
    pins = table[slower]
    out_dir = ROOT / OUT_DIR_REL
    cmd, env, record = start_observer(slower, pins, out_dir, "profile")
    if record.exists():
        record.unlink()
    if sampler is not None:
        tool = "sample"
        raw = out_dir / "profile-sample.txt"
        if raw.exists():
            raw.unlink()
        # The child is held by SIGSTOP right after it starts and released (SIGCONT) as soon as the
        # sampler reports that it is sampling (plus a short settle), so the run is sampled from near
        # its start; samples outside the observer main (loader, the hold, exit) are counted apart.
        duration = max(2, int(results[slower][0] * 2) + 2)
        with open(out_dir / "profile-observer.log", "wb") as log:
            child = subprocess.Popen(cmd, cwd=str(ROOT), env=env, stdout=log, stderr=subprocess.STDOUT)
            smp = None
            try:
                os.kill(child.pid, signal.SIGSTOP)
                smp = subprocess.Popen([sampler, str(child.pid), str(duration), "1", "-mayDie", "-file", str(raw)],
                                       stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
                for line in smp.stdout:
                    if line.startswith("Sampling process"):
                        break
                # The sampler announces itself slightly before its first sample; a short hold
                # keeps a run of a few tenths of a second from ending before sampling starts.
                time.sleep(SAMPLER_SETTLE_SECONDS)
            finally:
                os.kill(child.pid, signal.SIGCONT)
            rc = child.wait()
            if smp is not None:
                smp.communicate()
        text = raw.read_text(errors="replace") if raw.exists() else ""
        ranked, total, every = summarize_sample(text)
    else:
        tool = "perf"
        raw = out_dir / "profile-perf.data"
        report_txt = out_dir / "profile-perf-report.txt"
        with open(out_dir / "profile-observer.log", "wb") as log:
            rc = subprocess.run([perf, "record", "-F", "999", "-o", str(raw), "--"] + cmd, cwd=str(ROOT),
                                env=env, stdout=log, stderr=subprocess.STDOUT).returncode
        rep = subprocess.run([perf, "report", "--stdio", "--no-children", "--sort", "symbol", "-i", str(raw)],
                             cwd=str(ROOT), capture_output=True, text=True)
        report_txt.write_text(rep.stdout)
        ranked, total, every = summarize_perf(rep.stdout)
    if rc != 0:
        emit("cannot profile %s: observer exit %d" % (slower, rc))
        return EXIT_RUN
    try:
        data = json.loads(record.read_text())
    except (OSError, ValueError):
        emit("cannot profile %s: unreadable record under %s" % (slower, OUT_DIR_REL))
        return EXIT_RUN
    bad = mismatches(slower, pins, data)
    if bad:
        for line in bad:
            emit(line)
        emit("no profile summary printed: a pin does not match")
        return EXIT_MISMATCH
    if not ranked:
        emit("profile: %s produced no symbol rows (raw output kept under %s)" % (tool, OUT_DIR_REL))
        return EXIT_RUN
    emit("%s (uname -sm: %s)" % (LABEL, host_class()))
    emit("profile: workload %s, sampler %s, pins matched, raw profile kept under %s only" % (slower, tool, OUT_DIR_REL))
    if total:
        emit("profile: %d run samples (stack inside the observer main) of %d samples in total; the rest"
             " lie outside main (loader start-up, including the hold for the sampler to attach, and exit)"
             % (total, every))
        emit("profile: top 15 symbols by self samples (symbol name, percent of run samples)")
    else:
        emit("profile: top 15 symbols (symbol name, percent of samples)")
    for sym, pct in ranked[:15]:
        emit("  %6.2f%%  %s" % (pct, sym))
    return EXIT_OK


# --- self-check ----------------------------------------------------------------------------------

def self_check():
    script = str(Path(__file__).resolve())
    controls = (
        # The pin control pins the load to a quiet value so it exercises the pin path alone.
        ("pin", ["--runs", "1", "--workload", "qtrace", "--wrong-pin", "--assume-load", "0"],
         EXIT_MISMATCH, "pin mismatch"),
        ("load", ["--runs", "1", "--workload", "qtrace", "--assume-load", "9"],
         EXIT_BUSY, "host busy: load above 8, no numbers"),
    )
    codes = {}
    for control, extra, want, needle in controls:
        proc = subprocess.run([sys.executable, "-B", script] + extra, cwd=str(ROOT),
                              capture_output=True, text=True)
        code = proc.returncode
        out = proc.stdout + proc.stderr
        if code != want:
            emit("self-check FAIL %s: exit %d, want %d" % (control, code, want))
            return EXIT_MISMATCH
        if needle not in out:
            emit("self-check FAIL %s: exit %d but no '%s' line" % (control, code, needle))
            return EXIT_MISMATCH
        if any(line.startswith(TIMING_PREFIX) for line in out.splitlines()):
            emit("self-check FAIL %s: a timing line was printed" % control)
            return EXIT_MISMATCH
        codes[control] = code
    emit("self-check PASS pin=%d load=%d" % (codes["pin"], codes["load"]))
    return EXIT_OK


def main(argv):
    parser = argparse.ArgumentParser(description="Pins-gated speed baseline (PERF-01); not a test.")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--self-check", action="store_true", help="prove the wrong-pin and load refusals")
    mode.add_argument("--profile", action="store_true", help="one sampled run of the slower workload")
    parser.add_argument("--runs", type=int, default=DEFAULT_RUNS, help="runs per workload (default 5)")
    parser.add_argument("--workload", choices=sorted(PINS), help="run one workload only")
    parser.add_argument("--wrong-pin", action="store_true", help="test hook: wrong qtrace digest pin")
    parser.add_argument("--assume-load", type=float, help="test hook: use this load instead of the host's")
    args = parser.parse_args(argv)
    if args.runs < 1:
        parser.error("--runs must be at least 1")

    table = {name: dict(entry) for name, entry in PINS.items()}
    if args.wrong_pin:
        table["qtrace"]["digest"] = WRONG_DIGEST

    if args.self_check:
        return self_check()
    if args.profile:
        return profile(table, args.assume_load)

    # The load check runs once, before any workload run.
    if not check_load(args.assume_load):
        return EXIT_BUSY
    names = [args.workload] if args.workload else ["qtrace", "qmix"]
    results = measure(table, names, args.runs)
    for line in report(table, results):
        emit(line)
    return EXIT_OK


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
