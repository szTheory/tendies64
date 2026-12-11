---
phase: 20-prerelease-workflow-deck-esde-docs-and-claim
plan: 02
subsystem: docs
tags: [steam-deck, es-de, custom-system, documentation-checker, selftest]
requires:
  - release/tendies64-preview/README.md
  - release/tendies64-preview/run-tendies64.sh
  - docs/evidence/phase19-artifact.md
  - scripts/check-claims.sh
  - scripts/pii-scan.sh
provides:
  - docs/install/steam-deck.md
  - scripts/check-release-docs.py
affects:
  - tools/repocheck/CMakeLists.txt
  - scripts/check-test-inventory.sh
tech-stack:
  added: []
  patterns:
    - "stdlib-only Python 3 checker invoked with python3 -I -B"
    - "fenced-XML parse with a seeded-mutation selftest"
key-files:
  created:
    - docs/install/steam-deck.md
    - scripts/check-release-docs.py
  modified:
    - tools/repocheck/CMakeLists.txt
    - scripts/check-test-inventory.sh
decisions:
  - "The ES-DE entry is a distinct tendies64 system under %ROMPATH%/tendies64, not an override of the bundled n64 system."
  - "The checker treats an unparsable fenced XML block as a parse error (exit 2) and every content or shape failure as exit 1."
  - "The two new CTest names are pinned in check-test-inventory.sh; without that the gate's inventory step rejects them as unexpected tests."
metrics:
  duration: "~30m"
  completed: "2026-12-10"
status: complete
actuals:
  tokens: 4403
  tasks: 2
  commits: 2
commits: 2
plan_head_before: d2dfb0453ff30558b1f3c1d7b5c3f0e039261058
plan_head_after: 8606a1a4d91ad9545774963079429eb35d3f6d8d
requirements-completed: [REL-05]
---

# Phase 20 Plan 02: Steam Deck and ES-DE Install Document Summary

One honest document from a prerelease download to the expected demo visual, standalone and through
a distinct ES-DE custom system, with a standard-library checker that parses the XML and refuses
seeded mutations.

## What Was Built

- **`docs/install/steam-deck.md`** — the supported path: download the tarball and tarball-level
  `SHA256SUMS`, verify, extract to `~/Applications`, re-verify the packaged files, and launch
  `./run-tendies64.sh` (or `./t64h_sdl --rom demo.z64 --scale 4`). It documents the non-Steam-game
  step, the 128x96 navy `#203060` panel with the 16x16 orange `#f0c020` square at (56,40), the
  controls, the `t64 minimal host (development)` title, and the demo limits. The ES-DE section
  places the bundled demo under `~/ROMs/tendies64`, writes `~/ES-DE/custom_systems/es_systems.xml`,
  and gives one `systemList` with one `tendies64` system (`%ROMPATH%/tendies64`, `.z64 .Z64`,
  `~/Applications/tendies64-preview/t64h_sdl --rom %ROM%`, platform and theme `n64`). It states
  that this is a distinct system, not an override of the bundled `n64` system.
- **`scripts/check-release-docs.py`** — stdlib-only, `python3 -I -B`. `--steam-deck` (default)
  finds exactly one fenced `xml` block, parses it with `xml.etree.ElementTree`, and asserts the
  root, the single system, and every required element value, plus the required document facts and
  source URL, and refuses private home paths and non-allowlisted emails. `--selftest` asserts one
  good document and 12 seeded bad ones (wrong root, two systems, wrong name, missing `%ROMPATH%`,
  missing `.z64`, missing `%ROM%`, wrong platform, missing color, missing launch command, missing
  source URL, private home path, unparsable XML).
- **`tools/repocheck/CMakeLists.txt`** — registers `repo.release-docs` and
  `repo.release-docs-selftest` with `WORKING_DIRECTORY ${CMAKE_SOURCE_DIR}` and label `repo`.

## Primary-source verification

- Source: <https://gitlab.com/es-de/emulationstation-de/-/blob/master/INSTALL.md#es_systemsxml>
- Checked: 2026-12-10.
- Confirmed in the `es_systems.xml` section: a `systemList` root with `system` elements and the
  mandatory `name`, `fullname`, `path`, `extension` and `command` tags, the optional `platform`
  and `theme` tags, the custom file location `~/ES-DE/custom_systems/es_systems.xml`, `%ROMPATH%`
  expanding from the ROM directory setting, and `%ROM%` being the absolute ROM path passed to the
  command. The document and the checker were written from this source, not from memory.

## Verification Results

| Command | Result |
|---------|--------|
| `python3 -I -B scripts/check-release-docs.py --steam-deck` | PASS (exit 0) |
| `python3 -I -B scripts/check-release-docs.py --selftest` | PASS (13 cases, 0 failures) |
| `sh scripts/check-claims.sh --files docs/install/steam-deck.md` | PASS (files=1 blocks=0 errors=0) |
| `sh scripts/check-claims.sh` (implicit via scans) | not run as a full scan; file-scoped check passed |
| `sh scripts/pii-scan.sh --tree` | PASS (tree_files=2007, findings=0) |
| `sh scripts/check-test-inventory.sh --selftest` | PASS (removal_controls=11, failures=0) |

No push, tag, release, or hosted run was performed.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Pinned the two new CTest names in the reviewed inventory**
- **Found during:** Task 2
- **Issue:** Registering `repo.release-docs` and `repo.release-docs-selftest` makes the gate's
  `check-test-inventory.sh` reject them as "unexpected test", because it compares the live CTest
  set against an authored list (the same failure Phase 20 Plan 01 hit).
- **Fix:** Added both names to `PHASE20_TESTS` and updated its comment.
- **Files modified:** `scripts/check-test-inventory.sh`
- **Commit:** `8606a1a`

## Requirements Coverage

- **REL-05 (complete):** the ES-DE template is documented and verified against the current
  primary-source documentation, using the bundled demo ROM.
- **REL-04 (document half complete; verification pending):** the supported Deck command is
  documented end to end, but the requirement also asks for the owner-attested 128x96 panel and
  square-under-input confirmation, which is Phase 21 evidence. It is deliberately not checked
  complete here.

## Threat Model Coverage

- T-20-07 (ES-DE template tampering): shape read from the cited current `INSTALL.md`; the
  checker parses the XML and asserts every documented element.
- T-20-08 (Deck/ES-DE claims): scoped to one authored demo ROM, a distinct `tendies64` system,
  no reserved words, no broad-support statement.
- T-20-09 (information disclosure): tilde paths only; the PII tree scan is clean; the checker
  refuses `/home/<name>`, `/Users/<name>` and non-allowlisted emails.
- T-20-SC (package installs): no package is installed and no action is added.

## Known Stubs

None.

## Self-Check: PASSED
