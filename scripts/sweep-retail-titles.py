#!/usr/bin/env python3
"""Local 37-title sweep driver (Phase 24 plan 24-01, COMPAT-10).

Drives the local retail probe over one directory of owner-held images and emits
one sanitized JSON record per title. The probe is the existing stdin-only
t64-retail-probe run as ``--milestone title --until-frames 1 --bound <bound>``.

Privacy boundary (T-24-01):
  - a record carries only a stable label, an outcome, a refusal/stall reason,
    the milestone label and numeric frame metadata;
  - no path, filename, title, hash or raw log is ever written or printed;
  - the image path is opened here and passed to the probe on standard input
    only, exactly like the local wrapper;
  - progress prints ``label: outcome`` only;
  - the default output is the ignored local tree, created under umask 077.

Classification:
  - ``reached``  the probe reports first_frame/title_frames with frames > 0;
  - ``refused``  admission refused (reason order/length/region/cic/oversize);
  - ``stalled``  otherwise, including a per-title wall timeout.

Standard library only; safe under ``python3 -I -B``.
"""

from __future__ import annotations

import argparse
import json
import os
import pathlib
import re
import subprocess
import sys


# Suffixes treated as candidate images. Decompression and exotic containers are
# deliberately out of scope: the probe admits a raw image on standard input.
IMAGE_SUFFIXES = frozenset(
    {".z64", ".n64", ".v64", ".rom", ".bin", ".img", ".dat"}
)

# Refusal reasons the probe may report for an image it will not admit.
REFUSAL_REASONS = frozenset({"order", "length", "region", "cic", "oversize"})

# Stable probe labels that mean a frame-level milestone was observed.
REACHED_MILESTONES = frozenset({"first_frame", "title_frames"})

# A stable label/reason token: lowercase ASCII, digits and underscore only.
TOKEN = re.compile(r"[a-z0-9_]{1,32}\Z")
HASH_LIKE = re.compile(r"[0-9a-fA-F]{64}")


def _token(value: object, fallback: str) -> str:
    """Return a stable token, or the fallback for anything unexpected."""
    if isinstance(value, str) and TOKEN.match(value):
        return value
    return fallback


def _positive_int(value: object) -> int | None:
    """Return a non-negative integer (bool excluded), else None."""
    if isinstance(value, bool) or not isinstance(value, int):
        return None
    if value < 0:
        return None
    return value


def _pick(document: dict, names: tuple[str, ...]) -> int | None:
    for name in names:
        number = _positive_int(document.get(name))
        if number is not None:
            return number
    return None


def discover_images(image_dir: pathlib.Path) -> list[pathlib.Path]:
    """List candidate images in a deterministic (filename-sorted) order."""
    images = [
        path
        for path in image_dir.iterdir()
        if path.is_file() and path.suffix.lower() in IMAGE_SUFFIXES
    ]
    images.sort(key=lambda path: path.name)
    return images


def load_label_map(path: pathlib.Path) -> dict[pathlib.Path, str]:
    """Load an optional JSON map of filename -> stable label.

    The file stays local and is never written to the output. Entries are
    resolved inside ``image_dir`` and must name a regular file.
    """
    document = json.loads(path.read_text(encoding="utf-8"))
    if not isinstance(document, dict):
        raise ValueError("the label map must be a JSON object")
    mapping: dict[pathlib.Path, str] = {}
    labels: set[str] = set()
    for name, label in document.items():
        if not isinstance(name, str) or not isinstance(label, str):
            raise ValueError("label map names and labels must be strings")
        if label in labels:
            raise ValueError("the label map has a duplicate label")
        labels.add(label)
        mapping[pathlib.Path(name)] = label
    return mapping


def assign_labels(
    images: list[pathlib.Path], label_map: dict[pathlib.Path, str] | None
) -> list[tuple[str, pathlib.Path]]:
    """Pair each image with a stable local label, deterministically."""
    if label_map is None:
        width = max(2, len(str(len(images))))
        return [
            (f"title-{index:0{width}d}", path)
            for index, path in enumerate(images, start=1)
        ]
    paired = [
        (label_map[path.name], path) for path in images if path.name in label_map
    ]
    paired.sort(key=lambda item: item[0])
    return paired


def run_probe(
    probe: pathlib.Path, image: pathlib.Path, bound: int, timeout: float,
    profile: str | None,
) -> tuple[dict | None, str | None]:
    """Pipe one image to the probe. Returns (document, stall_reason).

    A document is None only on a timeout or a tool failure; both become a
    stalled record with a stable stall_reason, never a raw log.
    """
    argv = [
        str(probe),
        "--milestone", "title",
        "--until-frames", "1",
        "--bound", str(bound),
    ]
    if profile is not None:
        argv.extend(["--profile", profile])
    try:
        with image.open("rb") as handle:
            completed = subprocess.run(
                argv,
                stdin=handle,
                stdout=subprocess.PIPE,
                stderr=subprocess.DEVNULL,
                timeout=timeout,
                check=False,
            )
    except subprocess.TimeoutExpired:
        return None, "timeout"
    except OSError:
        return None, "tool_failure"

    lines = [
        line for line in completed.stdout.decode("utf-8", "replace").splitlines()
        if line.strip()
    ]
    if not lines:
        return None, "tool_failure"
    try:
        document = json.loads(lines[-1])
    except json.JSONDecodeError:
        return None, "tool_failure"
    if not isinstance(document, dict):
        return None, "tool_failure"
    return document, None


def classify(document: dict | None, stall_reason: str | None) -> dict:
    """Build one sanitized record from the probe document."""
    if document is None:
        return {
            "label": "",
            "outcome": "stalled",
            "reason": "none",
            "milestone": "stalled",
            "tick": None,
            "frames": 0,
            "width": None,
            "height": None,
            "stall_reason": stall_reason or "tool_failure",
        }

    admission = _token(document.get("admission"), "none")
    reason = _token(document.get("reason"), "none")
    milestone = _token(document.get("milestone"), "stalled")
    frames = _pick(document, ("frames",)) or 0
    tick = _pick(document, ("first_frame_tick", "last_frame_tick"))
    width = _pick(document, ("first_frame_width", "last_frame_width"))
    height = _pick(document, ("first_frame_height", "last_frame_height"))

    if reason in REFUSAL_REASONS or admission in ("invalid_rom", "oversize"):
        outcome = "refused"
        stall = None
    elif milestone in REACHED_MILESTONES and frames > 0:
        outcome = "reached"
        stall = None
    else:
        outcome = "stalled"
        stall = _token(document.get("stop"), "no_evidence")

    return {
        "label": "",
        "outcome": outcome,
        "reason": reason,
        "milestone": milestone,
        "tick": tick,
        "frames": frames,
        "width": width,
        "height": height,
        "stall_reason": stall,
    }


def assert_sanitized(records: list[dict]) -> None:
    """Fail closed if any record could carry a path, separator or hash."""
    text = json.dumps(records)
    if "/" in text or "\\" in text:
        raise SystemExit("sweep: refusing to emit a path separator")
    if HASH_LIKE.search(text):
        raise SystemExit("sweep: refusing to emit a hash-like value")


def write_records(path: pathlib.Path, records: list[dict]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    temporary = path.with_name(path.name + ".tmp")
    with temporary.open("w", encoding="utf-8") as handle:
        json.dump(records, handle, indent=2, sort_keys=True)
        handle.write("\n")
    os.replace(temporary, path)


def positive_int(text: str) -> int:
    value = int(text)
    if value < 1:
        raise argparse.ArgumentTypeError("must be positive")
    return value


def positive_float(text: str) -> float:
    value = float(text)
    if value <= 0:
        raise argparse.ArgumentTypeError("must be positive")
    return value


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--probe", required=True,
                        help="path to the built t64-retail-probe")
    parser.add_argument("--image-dir", required=True,
                        help="directory of local images (never printed)")
    parser.add_argument("--output", required=True,
                        help="sanitized JSON output path")
    parser.add_argument("--bound", type=positive_int, default=500_000_000,
                        help="probe guest-tick bound (default 500000000)")
    parser.add_argument("--timeout", type=positive_float, default=600.0,
                        help="per-title wall timeout in seconds (default 600)")
    parser.add_argument("--profile", default=None,
                        help="optional probe profile id for an authored fixture")
    parser.add_argument("--label-map", default=None,
                        help="optional local JSON map of filename -> label")
    args = parser.parse_args(argv)

    # Create the output (and any temporary) private to this user.
    os.umask(0o077)

    probe = pathlib.Path(args.probe)
    image_dir = pathlib.Path(args.image_dir)
    output = pathlib.Path(args.output)

    if not probe.is_file() or not os.access(probe, os.X_OK):
        print("sweep: the probe is not an executable file", file=sys.stderr)
        return 2
    if not image_dir.is_dir():
        print("sweep: the image directory is not a directory", file=sys.stderr)
        return 2

    label_map = None
    if args.label_map is not None:
        try:
            label_map = load_label_map(pathlib.Path(args.label_map))
        except (OSError, ValueError, json.JSONDecodeError):
            print("sweep: the label map is unreadable or invalid",
                  file=sys.stderr)
            return 2

    images = discover_images(image_dir)
    paired = assign_labels(images, label_map)
    if not paired:
        print("sweep: no candidate images found", file=sys.stderr)
        return 2

    records: list[dict] = []
    for label, image in paired:
        document, stall = run_probe(
            probe, image, args.bound, args.timeout, args.profile
        )
        record = classify(document, stall)
        record["label"] = label
        records.append(record)
        print(f"{label}: {record['outcome']}")

    assert_sanitized(records)
    write_records(output, records)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
