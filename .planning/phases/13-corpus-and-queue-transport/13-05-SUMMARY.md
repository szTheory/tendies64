---
phase: 13-corpus-and-queue-transport
plan: 05
subsystem: corpus
tags: [ucode, build, o32, regdef, segment-digests, manifest, preflight]
status: complete
requires:
  - phase: 13-corpus-and-queue-transport
    provides: plan 13-04 fetched and verified source set, t64-ucode target
provides:
  - fixtures/ucode/include/regdef.h (authored o32 register names)
  - scripts/build-ucode.sh recipe, --qualify, --selftest-build, --probe-check
  - six segment manifest rows ucode-{queue,mixer,rdpq}-{text,data} (57 to 63 rows)
  - CTest repo.ucode-qualify and repo.ucode-build-controls
  - fixtures/ucode/regcheck.S and regcheck.expected (o32 probe)
  - preflight step ucode-linux-preprocess
affects: [13-06, 13-15, 13-16]
actuals:
  tokens: 45000
  tasks: 4
  commits: 6
plan_head_before: 8ba29bb8e047d4350325ae77d3727c4c3fe7e8ad
plan_head_after: 72bc5843131edfc778a1e9da568203ea377f0fac
requirements-completed: []
requirements-partial: [UCODE-02]
tech-stack:
  added: []
  patterns: ["marked recipe section whose sha256 is recorded in the rows", "controls on temporary copies, never the verified output", "hand-written expected words committed before the first assembly"]
key-files:
  created: [fixtures/ucode/include/regdef.h, fixtures/ucode/regcheck.S, fixtures/ucode/regcheck.expected]
  modified: [scripts/build-ucode.sh, fixtures/manifest.json, core/CMakeLists.txt, runner/CMakeLists.txt, scripts/check-test-inventory.sh, scripts/preflight-regexes.txt, scripts/preflight.sh]
key-decisions:
  - "The six pinned digests matched on the first build with the authored header: no digest change, no deviation."
  - "The segment rows keep the schema-required source.path (the source file the segment is built from) and carry no top-level path, so the manifest checker cannot compare them; the builder does."
  - "The recipe-section hash covers compile_one only (between two marker comments), so other builder edits do not move the rows."
metrics:
  completed: 2026-12-01
---

# Phase 13 Plan 05: Pinned microcode segments from fetched source

The queue kernel, mixer and rdpq microcode build from the fetched source with one authored o32 header and the
pinned Binutils to the six independently pinned segment digests; size, kernel-prefix and o32 controls exist.

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1 | 3d989ec | authored o32 header and fixed recipe build the pinned segments |
| 2 | aa3a555 | size and kernel-prefix checks with temporary seeded controls |
| 3 | 7f699f0 | marked recipe section and segment-row comparison in the builder |
| 3 | 858dbd1 | six segment manifest rows and the two CTest names |
| 4 | d0e4b3a | hand-written literal words of the o32 register probe (test, before any assembly) |
| 4 | 72bc584 | o32 register probe with a seeded n32 negative and the Linux preprocessing preflight step |

## Task 1 (tracer): RED then GREEN

RED: with the compile section present and `fixtures/ucode/include/regdef.h` absent, `sh scripts/build-ucode.sh --build`
failed at preprocessing: `rsp.inc:13:10: fatal error: 'regdef.h' file not found`. (A first attempt hid this behind later
tool errors because `set -e` is suppressed in a subshell inside `||`; the recipe now chains with `&&`.)
GREEN: after writing the header, `--build` then `--qualify` print six `bytes ok` lines
(queue text 648, data 512; mixer text 3360, data 736; rdpq text 3768, data 1096) and `ucode qualify PASS`.
These are compared with the literal table of the fan-out falsifier values, not with emulator output.

## Task 2: structural checks (messages)

`segment exceeds 4096 bytes`, `kernel text prefix differs`, `short overlay`, `kernel data prefix differs`; the clean copy
passes. `--selftest-build` (temporary directory under the ignored ucode tree, removed by a trap): 4097-byte input, flipped first
mixer text byte, mixer text cut to 647 bytes, flipped byte 511 of the rdpq data (last byte of the kernel data prefix region),
and a clean copy. `find build/fixtures/ucode -name '*.ctl*'` prints nothing afterwards.

## Task 3: rows and comparison

Six rows appended (append-only diff: 186 added lines, 0 removed; 63 entries). Each carries sha256 and size, profile
`build-input`, rights `cleared`, distribution `build-only`, toolchain `GNU Binutils 2.45`, regression-pin expectation, a
recipe text with the flags, the sha256 of regdef.h and the recipe-section sha256. `--qualify` compares the six built segments
with both the literal table and the rows, and the recorded header and recipe hashes with the files; `--check-tracked` also
covers the six segment digests. Right after the append: `ctest -R '^(harness.rdp-oracle-authority|gov.manifest.(repo|require-fixtures|seeds|schema-seeds))$'`
5 of 5 passed. Then the seven-name set (`repo.ucode-fetch-selftest`, `-admission`, `-qualify`, `-build-controls`,
`harness.rdp-oracle-authority`, `gov.manifest.repo`, `gov.manifest.require-fixtures`) 7 of 7 passed, and
`test inventory PASS preset=gate count=363`. The new tests measure about 0.4 s each (COST 1, TIMEOUT 20).

## Task 4: o32 probe

Hand arithmetic first (`regcheck.expected`, commit d0e4b3a before any assembly): `sw NAME,0(zero)` = 0xAC000000 + (n << 16),
n from the o32 map; register 30 line lists `s8 fp` (so `grep -c -F AC1E0000` prints 1). The probe compares by name.
RED: against a deliberately wrong header copy (ra as $30): `probe word 31 (ra) is 0xAC1E0000, expected 0xAC1F0000: the header
is not o32`. GREEN with the authored header. Seeded n32 header (t0..t3 as 12..15): `probe word 8 (t0) ... the header is not
o32` (refused). The same n32 header builds the queue kernel silently: data digest equal, text digest different (control
`n32-header-builds-queue-silently-data-equal-text-differs`), which is why both the probe and the text digests exist.
`--selftest-build`: `ucode build controls PASS (9 controls)`.

Preflight hook `ucode-linux-preprocess`: runs only when something under fixtures/ucode or scripts/build-ucode.sh differs from
BASE; act image already on disk, `--pull never --network none`, source read-only, bounded-run silence rule; whitespace runs and
blank lines collapsed; compares sha256 with the host preprocessing. Exercised on a trimmed scratch copy of the script with
`--base HEAD~7`: `ok (normalised Linux and host preprocessing of the three sources agree)`. Whitespace-collapse alone sufficed
between clang and the container gcc. With `--base HEAD` (after commit) the step reports skipped (no change since BASE).

## Verification

- `sh scripts/build-ucode.sh --build` / `--qualify`: PASS; `--selftest-build`: PASS (9 controls); `--selftest`: PASS (29).
- `cmake --build --preset gate`: passes; the final eight-name ctest run (the ucode names, repo.preflight-selftest, oracle
  authority, manifest names) 8 of 8 passed.
- `sh scripts/preflight.sh --no-replay --base HEAD --phase-dir .planning/phases/13-corpus-and-queue-transport`: `[preflight] PASS`
  (total 20 s; all steps ok, post-gate replay skipped by the flag). Base HEAD, not origin/main, because an uncommitted or
  base-relative CMake change runs the local linux-compile stage, which fails on an unrelated file (F-143, orchestrator decision).
- `sh scripts/pii-scan.sh --tree`: findings=0 before each commit.

## Deviations from Plan

None in scope. Notes: the plan's verify line for Task 4 (preflight without `--base`) was run with `--base HEAD` per the
orchestrator note; the new preflight step was therefore exercised separately as described above. The segment rows keep the
schema-required `source.path`; only the top-level `path` field is absent.

## Pending ORCHESTRATOR-ONLY items

- Hosted gate-linux equality of the six segments (Linux-built assembler): PENDING. It is not proven by this plan. UCODE-02 is
  therefore under `requirements-partial` and closes only with plan 13-16's post-push record.
- Push and hosted CI runs.

## Known Stubs

None.

## Threat Flags

None. (T-13-17 to T-13-20 mitigated as planned: probe and n32 refusal, CPATH and C_INCLUDE_PATH unset with -nostdinc -undef,
work files under the ignored out/work with sanitized log tails, size and prefix controls.)

## Self-Check: PASSED

All six commits are ancestors of HEAD; regdef.h, regcheck.S, regcheck.expected exist; 63 manifest entries.
