#!/usr/bin/env python3
"""Check the Phase 19 distribution-cleared demo manifest row.

Exit 0 on success, 1 on a row mismatch, 2 on a missing or unreadable manifest.

Usage:
    python3 -I -B scripts/release/check-demo-row.py [MANIFEST]

MANIFEST defaults to fixtures/manifest.json relative to the repository root
derived from this script's own path.
"""

import hashlib
import json
import os
import sys

DEMO_ID = "phase12-title-demo-release"
BASE_ID = "phase12-title-s32k"
SOURCE_REVISION = "7b962961fcb8e1c1600dc84dae8a67f0c88dce26"
BASE_SHA256 = "dfe77f5856aa2069d7f44671770c336e0958d03e7ec2bca31b0ad89383a7d684"
BASE_SIZE = 7568


def fail(message):
    print("phase19-demo-row: FAIL: " + message, file=sys.stderr)
    return 1


def main(argv):
    script_dir = os.path.dirname(os.path.abspath(__file__))
    repo_root = os.path.dirname(os.path.dirname(script_dir))
    manifest_path = argv[1] if len(argv) > 1 else os.path.join(
        repo_root, "fixtures", "manifest.json")
    try:
        with open(manifest_path, "r", encoding="utf-8") as handle:
            manifest = json.load(handle)
    except (OSError, ValueError) as exc:
        print("phase19-demo-row: cannot read %s: %s" % (manifest_path, exc),
              file=sys.stderr)
        return 2

    entries = manifest.get("entries")
    if not isinstance(entries, list):
        return fail("manifest has no entries array")
    matches = [entry for entry in entries
               if isinstance(entry, dict) and entry.get("id") == DEMO_ID]
    if len(matches) != 1:
        return fail("expected exactly one %s row, found %d" % (DEMO_ID, len(matches)))
    demo = matches[0]
    bases = [entry for entry in entries
             if isinstance(entry, dict) and entry.get("id") == BASE_ID]
    if len(bases) != 1:
        return fail("expected exactly one %s row, found %d" % (BASE_ID, len(bases)))
    base = bases[0]

    if demo.get("distribution") != ["artifact"]:
        return fail("%s distribution is not [\"artifact\"]" % DEMO_ID)
    source = demo.get("source") or {}
    if source.get("revision") != SOURCE_REVISION:
        return fail("%s source revision differs" % DEMO_ID)
    if demo.get("source_rights") != "authored-here":
        return fail("%s source_rights is not authored-here" % DEMO_ID)
    if demo.get("binary_rights") != "cleared":
        return fail("%s binary_rights is not cleared" % DEMO_ID)
    if demo.get("sha256") != base.get("sha256") or demo.get("size") != base.get("size"):
        return fail("%s digest or size differs from %s" % (DEMO_ID, BASE_ID))
    if base.get("distribution") != ["build-only"]:
        return fail("%s distribution is no longer [\"build-only\"]" % BASE_ID)
    if base.get("sha256") != BASE_SHA256 or base.get("size") != BASE_SIZE:
        return fail("%s pinned digest or size changed" % BASE_ID)

    combined = json.dumps(demo.get("rights_evidence", "")) + json.dumps(
        demo.get("notices", []))
    for token in ("Apache-2.0", "Zlib", "Unlicense"):
        if token not in combined:
            return fail("rights text lacks %s" % token)

    rom_path = os.path.join(repo_root, "build", "fixtures",
                            "phase12-title-s32k.z64")
    if os.path.isfile(rom_path):
        with open(rom_path, "rb") as handle:
            data = handle.read()
        digest = hashlib.sha256(data).hexdigest()
        if digest != demo.get("sha256") or len(data) != demo.get("size"):
            return fail("built ROM does not match the row")
    else:
        digest = demo.get("sha256")

    print("phase19-demo-row: PASS %s %d" % (digest, demo.get("size")))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
