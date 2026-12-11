---
phase: 22-retail-admission-and-first-guest-instruction
plan: 05
subsystem: scripts
tags: [retail-boot, environment-only-path, ignored-receipt, privacy, phase-gate]

# Dependency graph
requires:
  - phase: 22-retail-admission-and-first-guest-instruction
    plan: 04
    provides: the stdin-only retail probe and its compact sanitized JSON line
provides:
  - scripts/check-retail-boot.sh, an environment-only ROM path piped to the probe with an ignored 0600 receipt
  - harness.retail.check, the no-path/ignore/permission contract harness
  - .planning/local/ ignore entry and the final six-name Phase 22 gate roster
affects: [22 evidence path, Phase 23 receipt extension]

actuals:
  tokens: 2829
  tasks: 3
  commits: 3
  plan_head_before: 7403ceedc853419ad074df25381b61ef657b9825
  plan_head_after: cebf43a6c2ce0c24afe551bd3194c9be3ba143b2

tech-stack:
  added: []
  patterns:
    - "T64_RETAIL_ROM is the only path input; it is read once into a shell variable and never echoed"
    - "The probe receives the image on stdin, and stdout alone lands in an ignored receipt"
    - "umask 077 plus a fresh receipt make the local result mode 0600; .planning/local/ is git-ignored"
    - "Only retail-boot PASS/FAIL is printed; exit status is the probe's 0/1/2"
    - "The harness asserts absence-of-path as booleans so a failure never echoes the fixture path"

key-files:
  created:
    - scripts/check-retail-boot.sh
    - scripts/tests/test_retail_check.py
  modified:
    - .gitignore
    - tools/retail-probe/CMakeLists.txt
    - scripts/check-test-inventory.sh
    - tools/retail-probe/t64_retail_probe.c

key-decisions:
  - "The wrapper removes a stale receipt before writing so the new file is always created under umask 077 rather than inheriting an older mode."
  - "Probe stderr is discarded by the wrapper; the receipt and terminal show only the sanitized JSON line and the PASS/FAIL decision."
  - "The gate run exposed an uninitialized-public-struct finding in the plan 22-04 probe; both declarations were moved to their T64_*_INIT forms."

requirements-completed: [BOOT-10, BOOT-11]

coverage:
  - id: D1
    description: "T64_RETAIL_ROM unset or naming a non-regular file exits 2 without printing a path; a missing probe exits 2."
    requirement: BOOT-10
    verification:
      - kind: automated
        ref: "ctest -R '^harness\\.retail\\.check$' (unset case)"
        status: pass
    human_judgment: false
  - id: D2
    description: "The refused synthetic image exits 1 and writes .planning/local/retail/last.json with admission invalid_rom, mode 0600, ignored by git, with no path or slash in the receipt or output."
    requirement: BOOT-11
    verification:
      - kind: automated
        ref: "ctest -R '^harness\\.retail\\.check$'"
        status: pass
    human_judgment: false
  - id: D3
    description: "All six Phase 22 CTest names pass, the inventory and membership checks are exact, and the PII and rights tree scans are clean."
    requirement: BOOT-11
    verification:
      - kind: automated
        ref: "scripts/gate.sh PASS"
        status: pass
    human_judgment: false

duration: 6min
completed: 2026-12-11
status: complete
---

# Phase 22 Plan 05: Environment-Only Local Retail Check and Ignored Receipt Summary

**The local wrapper reads the image path only from `T64_RETAIL_ROM`, pipes the file to the stdin-only probe, and leaves a 0600 sanitized receipt in an ignored directory while printing only PASS or FAIL**

## Performance

- **Duration:** ~6 min
- **Tasks:** 3
- **Files modified:** 6 (2 created, 4 modified)
- **Gate:** `scripts/gate.sh` PASS (465 tests, PII and rights tree scans clean)

## Accomplishments

- Added `scripts/check-retail-boot.sh` as POSIX sh: `set -eu`, `LC_ALL=C`, `umask 077`, no `set -x`. It reads `T64_RETAIL_ROM` once, refuses an unset/empty value or a non-regular/unreadable file with exit 2 and no path in the message, resolves `T64_BUILD_DIR` (default `build/gate`) and the probe, removes any stale receipt, pipes the file to the probe on stdin, and writes stdout to `.planning/local/retail/last.json`. It prints only `retail-boot: PASS` or `retail-boot: FAIL` and exits with the probe's status.
- The wrapper never echoes, logs or passes the path to the probe. Probe stderr is discarded so the terminal and receipt carry only the sanitized line.
- Added `.planning/local/` to `.gitignore`, so no receipt, ROM, path, hash or raw log can be committed.
- Added `scripts/tests/test_retail_check.py`: unset environment exits 2 with no receipt; the refused fixture exits 1 with a parsed `invalid_rom` receipt; the receipt and captured stdout/stderr carry neither the supplied path nor any `/`; the receipt's `mode & 0o077` is zero; `git check-ignore` succeeds. Failure messages never echo the fixture path.
- Registered `harness.retail.check` in `tools/retail-probe/CMakeLists.txt` (`LABELS runner;phase22`, `TIMEOUT 60`, `PYTHONDONTWRITEBYTECODE=1`) and added it to `PHASE22_TESTS`.
- Verified the exact six-name Phase 22 roster, the inventory, the membership check, PII tree scan and rights tree scan, then the full gate.

## Task Commits

Each task was committed atomically:

1. **Task 1: Environment path to ignored receipt** - `9b853ef6` (feat)
2. **Task 2: No-path, ignore and permission harness** - `4676868d` (test)
3. **Task 3: Phase gate and privacy scans** - `cebf43a6` (fix: probe init forms surfaced by the gate)

**Plan metadata:** committed separately (docs: complete plan)

_Plan head before execution: `7403ceedc853419ad074df25381b61ef657b9825`._

## Files Created/Modified

- `scripts/check-retail-boot.sh` - env-only path, stdin pipe, ignored 0600 receipt, PASS/FAIL
- `scripts/tests/test_retail_check.py` - unset, refusal, no-path/no-slash, mode and ignore controls
- `.gitignore` - `.planning/local/`
- `tools/retail-probe/CMakeLists.txt` - `harness.retail.check` registration
- `scripts/check-test-inventory.sh` - `harness.retail.check` in `PHASE22_TESTS`
- `tools/retail-probe/t64_retail_probe.c` - `T64_HOST_ALLOCATOR_INIT` and `T64_STOP_REQUEST_INIT` at declaration

## Decisions Made

- A stale receipt is removed before the new probe run, so the file is always created under `umask 077` and cannot inherit a wider mode from an earlier run.
- Probe stderr is discarded by the wrapper: the receipt and terminal show only the sanitized JSON line and the PASS/FAIL decision, so a raw log never surfaces.
- The harness compares path presence as booleans rather than `assertIn`/`assertNotIn` on the path string, so a failure message cannot echo the fixture path.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 1 - Bug] Initialized the probe's public structs at declaration**
- **Found during:** Task 3 (phase gate)
- **Issue:** `scripts/gate.sh` failed `repo.api-init-guard`: `tools/retail-probe/t64_retail_probe.c` declared `t64_host_allocator allocator` and `t64_stop_request request` without an initializer, which the Phase 11 API-init guard rejects.
- **Fix:** Declared both with `T64_HOST_ALLOCATOR_INIT` and `T64_STOP_REQUEST_INIT`; removed the now-redundant later assignments.
- **Files modified:** `tools/retail-probe/t64_retail_probe.c`
- **Commit:** `cebf43a6`

## Known Stubs

None.

## Threat Flags

None - the change narrows surface: the path stays in the shell, only stdin crosses to the probe, and the receipt is ignored and 0600.

## Issues Encountered

- The first full gate run was red on `repo.api-init-guard` because of the plan 22-04 probe declarations; fixed as above and the rerun was fully green.

## User Setup Required

None - the owner's real-ROM run remains the manual evidence row and is not automated here.

## Next Phase Readiness

- The local-only loop is complete: `T64_RETAIL_ROM=... sh scripts/check-retail-boot.sh` exercises the owner-held image without any path entering Git or the receipt.
- Phase 23 can extend the receipt shape; the producer stays the single compact-JSON owner.
- No blockers.

---

*Phase: 22-retail-admission-and-first-guest-instruction*
*Completed: 2026-12-11*

## Self-Check: PASSED

- FOUND: scripts/check-retail-boot.sh
- FOUND: scripts/tests/test_retail_check.py
- FOUND: 9b853ef6, 4676868d, cebf43a6
- GATE: scripts/gate.sh PASS
