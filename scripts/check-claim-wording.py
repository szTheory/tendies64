#!/usr/bin/env python3
"""Claim-wording check of the Phase 13 to 15 run records (plan 15-10, VER-08, decision 6).

Every record listed in RECORDS must carry, on one line, the exact wording

    unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest

and must not say "libdragon runs" anywhere, nor carry an affirmative "libdragon software"
sentence: a sentence that names libdragon software passes only when it also carries a
negation word (never, not, no, nothing, none or nor). Inside a t64-claim block each line is judged
alone: the `not_claimed:` line is a negated list by its key, every other block line needs a
negation word of its own. Outside the blocks a paragraph's wrapped lines are joined before the
sentences are split, so a negation on the line before still counts.

  check-claim-wording.py              check the records of RECORDS at the repository root
  check-claim-wording.py --selftest   seeded cases in temporary files

Standard library only; run with `python3 -B`. Exit codes: 0 pass, 1 a finding (one line
"claim-wording: <file>: <reason>" per finding), 2 usage or an unreadable record. No absolute
path is printed.
"""

import os
import re
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
WORDING = "unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest"

# The Phase 13 to 15 records that record a run of the pinned microcode, plus the v1.3 claims file.
RECORDS = (
    "docs/spec/rsp-queue-tracer.md",
    "docs/spec/state-microcode-cases.md",
    "docs/spec/audio-mixer-run.md",
    "docs/spec/audio-mixer-variants.md",
    "docs/spec/audio-interface.md",
    "docs/evidence/phase14-perf.md",
    "docs/spec/rdpq-run.md",
    "docs/spec/rdpq-stream-cases.md",
    "docs/spec/triangle-reference.md",
    "docs/spec/triangle-run.md",
    "docs/claims/v13.md",
)

NEGATION = re.compile(r"\b(never|not|no|nothing|none|nor)\b", re.IGNORECASE)
SOFTWARE = "libdragon software"


def split_blocks(lines):
    """(prose lines with claim-block lines blanked, claim-block lines)."""
    prose, block, inside = [], [], False
    for line in lines:
        if not inside and line == "```t64-claim":
            inside = True
            prose.append("")
        elif inside and line == "```":
            inside = False
            prose.append("")
        elif inside:
            block.append(line)
            prose.append("")
        else:
            prose.append(line)
    return prose, block


def sentences_with(lines, phrase):
    """The sentences of the prose lines that contain the phrase; wrapped lines are joined."""
    found = []
    for paragraph in re.split(r"\n\s*\n", "\n".join(lines)):
        joined = " ".join(line.strip() for line in paragraph.splitlines())
        for sentence in re.split(r"(?<=[.;!?])\s+", joined):
            if phrase in sentence:
                found.append(sentence)
    return found


def check_text(text):
    """Return the list of reasons the text fails (empty when it passes)."""
    reasons = []
    lines = text.splitlines()
    if not any(WORDING in line for line in lines):
        reasons.append("no line carries the exact claim wording")
    for number, line in enumerate(lines, start=1):
        if "libdragon runs" in line:
            reasons.append("line %d says 'libdragon runs'" % number)
    prose, block = split_blocks(lines)
    for sentence in sentences_with(prose, SOFTWARE):
        if NEGATION.search(sentence) is None:
            reasons.append("an affirmative '%s' sentence: %s" % (SOFTWARE, sentence[:80]))
    for line in block:
        if SOFTWARE in line and not line.startswith("not_claimed: ") and NEGATION.search(line) is None:
            reasons.append("an affirmative '%s' claim-block line: %s" % (SOFTWARE, line[:80]))
    return reasons


def selftest():
    good = "Claim wording: %s.\nNothing is claimed about libdragon software or games.\n" % WORDING
    cases = (
        ("good record passes", good, True),
        ("wording missing fails", "A record of a run.\n", False),
        ("wording wrapped over two lines fails",
         "Claim wording: unmodified libdragon RSP microcode at a pinned commit,\n"
         "driven by an authored guest.\n", False),
        ("'libdragon runs' fails", good + "Here libdragon runs on the core.\n", False),
        ("affirmative 'libdragon software' line fails", good + "The core runs libdragon software.\n", False),
        ("negated 'libdragon software' line passes",
         good + "The record never claims libdragon software.\n", True),
        ("negated sentence wrapped over two lines passes",
         "Claim wording: %s. Nothing is\nclaimed about libdragon software.\n" % WORDING, True),
        ("not_claimed line of a claim block passes",
         good + "```t64-claim\nnot_claimed: libdragon software, games\n```\n", True),
        ("affirmative claim-block line fails",
         good + "```t64-claim\nfixture_set: libdragon software\n```\n", False),
    )
    failures = []
    with tempfile.TemporaryDirectory() as tmp:
        for index, (name, text, should_pass) in enumerate(cases):
            path = os.path.join(tmp, "case%d.md" % index)
            with open(path, "w", encoding="utf-8") as handle:
                handle.write(text)
            with open(path, "r", encoding="utf-8") as handle:
                reasons = check_text(handle.read())
            if (not reasons) != should_pass:
                failures.append("%s: got %s" % (name, "pass" if not reasons else "; ".join(reasons)))
    problems = check_records(RECORDS)
    if not RECORDS or problems:
        failures.append("the real record list does not pass: %s" % ("; ".join(problems) or "RECORDS is empty"))
    return failures, len(cases) + 1


def check_records(records):
    problems = []
    for relative in records:
        path = os.path.join(ROOT, relative)
        try:
            with open(path, "r", encoding="utf-8") as handle:
                text = handle.read()
        except OSError:
            problems.append("%s: unreadable" % relative)
            continue
        for reason in check_text(text):
            problems.append("%s: %s" % (relative, reason))
    return problems


def main(argv):
    if argv == ["--selftest"]:
        failures, count = selftest()
        for failure in failures:
            print("claim-wording: selftest FAIL %s" % failure)
        if failures:
            return 1
        print("claim-wording: selftest ok (%d cases)" % count)
        return 0
    if argv:
        print("usage: check-claim-wording.py [--selftest]", file=sys.stderr)
        return 2
    problems = check_records(RECORDS)
    for problem in problems:
        print("claim-wording: %s" % problem)
    if problems:
        return 1
    print("claim-wording: ok (%d records)" % len(RECORDS))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
