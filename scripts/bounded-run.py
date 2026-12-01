#!/usr/bin/env python3
"""Bounded process-group runner (Phase 13, plan 13-02, GATE-06).

Usage: bounded-run.py [--deadline S] [--silence S] -- CMD...

Starts CMD in its own session, forwards its combined output, and kills the whole
process group with SIGKILL when the total time passes --deadline (exit 124) or
when no output byte arrives for --silence seconds (exit 125). After a kill it
checks the group is empty and prints one line "bounded-run: killed
(deadline|silence)". Otherwise the exit status is the command's. A command that
closes its output but leaves a child behind in the group is cleaned up too.
"""
from __future__ import annotations

import os
import selectors
import signal
import subprocess
import sys
import time

sys.dont_write_bytecode = True


def group_empty(pgid: int, wait: float = 2.0) -> bool:
    end = time.monotonic() + wait
    while time.monotonic() < end:
        try:
            os.killpg(pgid, 0)
        except ProcessLookupError:
            return True
        except PermissionError:
            pass
        time.sleep(0.02)
    return False


def kill_group(process: subprocess.Popen) -> bool:
    try:
        os.killpg(process.pid, signal.SIGKILL)
    except (ProcessLookupError, PermissionError):
        pass
    try:
        process.wait(timeout=2)
    except subprocess.TimeoutExpired:
        pass
    return group_empty(process.pid)


def main(argv: list) -> int:
    deadline = None
    silence = None
    args = list(argv)
    while args and args[0] != "--":
        flag = args.pop(0)
        if flag in ("--deadline", "--silence") and args:
            try:
                value = float(args.pop(0))
            except ValueError:
                value = -1.0
            if value <= 0:
                print("bounded-run: %s needs a positive number" % flag, file=sys.stderr)
                return 2
            if flag == "--deadline":
                deadline = value
            else:
                silence = value
        else:
            print("usage: bounded-run.py [--deadline S] [--silence S] -- CMD...", file=sys.stderr)
            return 2
    if not args or args[0] != "--" or len(args) < 2:
        print("usage: bounded-run.py [--deadline S] [--silence S] -- CMD...", file=sys.stderr)
        return 2
    command = args[1:]
    try:
        process = subprocess.Popen(command, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE,
                                   stderr=subprocess.STDOUT, start_new_session=True)
    except OSError as exc:
        print("bounded-run: cannot start %s: %s" % (command[0], exc), file=sys.stderr)
        return 127
    start = time.monotonic()
    last_output = start
    selector = selectors.DefaultSelector()
    selector.register(process.stdout, selectors.EVENT_READ)
    open_pipe = True
    killed = None
    out = sys.stdout.buffer
    while True:
        now = time.monotonic()
        if deadline is not None and now - start >= deadline:
            killed = "deadline"
            break
        if silence is not None and now - last_output >= silence:
            killed = "silence"
            break
        if not open_pipe and process.poll() is not None:
            break
        limits = [0.1]
        if deadline is not None:
            limits.append(max(0.0, start + deadline - now))
        if silence is not None:
            limits.append(max(0.0, last_output + silence - now))
        events = selector.select(timeout=max(0.0, min(limits))) if open_pipe else []
        if not open_pipe:
            time.sleep(0.02)
        for _ in events:
            chunk = os.read(process.stdout.fileno(), 65536)
            if chunk:
                last_output = time.monotonic()
                out.write(chunk)
                out.flush()
            else:
                selector.unregister(process.stdout)
                open_pipe = False
    empty = kill_group(process)
    if killed:
        print("bounded-run: killed (%s)%s" % (killed, "" if empty else " but the process group is not empty"))
        sys.stdout.flush()
        return 124 if killed == "deadline" else 125
    returncode = process.returncode if process.returncode is not None else 1
    return returncode if returncode >= 0 else 128 - returncode


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
