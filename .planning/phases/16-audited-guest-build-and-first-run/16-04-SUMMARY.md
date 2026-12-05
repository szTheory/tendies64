---
phase: 16-audited-guest-build-and-first-run
plan: "04"
subsystem: build
tags: [libdragon, local-evidence, n64, rights, result-v2, z64]

requires:
  - phase: 16-01
    provides: Pinned local SDK/toolchain inputs and rights provenance.
  - phase: 16-02
    provides: Independent guest output, completion, and first-run contract.
  - phase: 16-03
    provides: Custom font-free boot header, canonical ROM, and pre-run binding.
  - phase: 16-07
    provides: Passing review for the exact Plan 03 source tree and sealed inputs.
provides:
  - A portable receipt for the one bounded candidate submission and its exact prelaunch refusal.
  - A separate offline rebuild whose header, ROM, ELF, map, symbols, and boot artifacts match the original build byte-for-byte.
  - A Phase 17 handoff naming the exact fixture-identity boundary and preserving all first-attempt evidence locally.
affects: [16-17, runner-evidence, rights]

actuals:
  tokens: 7289
  tasks: 2
  commits: 2

commits: 2
plan_head_before: b31c45d9dacababf54892f83ae75c4e7e60a1c4d
plan_head_after: c345f56cc75e89ff72fddd3a704266e815e5689e

tech-stack:
  added: []
  patterns:
    - Hash raw process evidence before classifying the first result.
    - Rebuild local-only ROMs offline into an isolated stage and compare complete canonical bytes.

key-files:
  created:
    - docs/evidence/phase16-first-attempt.json
    - docs/evidence/phase16-first-run.md
    - .planning/phases/16-audited-guest-build-and-first-run/16-04-SUMMARY.md
  modified:
    - .planning/REQUIREMENTS.md

key-decisions:
  - Preserve the first candidate refusal as the terminal attempt; do not retry or substitute an expected pass.
  - Use only the source-derived font-free boot route and retain ROM, ELF, and raw run evidence locally.
  - Use the already-corrected Plan 03 package command for the final reproduction after identifying stale assumptions in its older ignored staging driver.

patterns-established:
  - Record exact pre-run build and binding identities separately from nullable prelaunch result identities.
  - Treat admission refusal, guest progress, guest output, and completion as distinct evidence claims.

requirements-completed: [TOOL-01, RIGHTS-01]

coverage:
  - id: D1
    description: The single candidate submission and earliest result are sealed with independent process, raw-file, ROM, boot, and binding identities.
    requirement: RIGHTS-01
    verification:
      - kind: other
        ref: "t64-result-check result build/phase16/first-attempt/result.json; receipt hash, case, bounds, and boot binding assertions"
        status: pass
    human_judgment: false
  - id: D2
    description: An offline rebuild reproduces the custom header and full canonical ROM, with measured producer artifacts matching the original build.
    requirement: TOOL-01
    verification:
      - kind: other
        ref: "byte comparisons of custom header, canonical ROM, guest ELF, symbols, maps, and boot artifacts under build/phase16/reproduction"
        status: pass
      - kind: other
        ref: "phase-local and root manifest checks; rights, provenance, PII, result-v2, and frozen-surface checks"
        status: pass
    human_judgment: false

duration: 53min
completed: 2026-12-05
status: complete
---

# Phase 16 Plan 04: First Guest Attempt and Reproduction Summary

**The one bounded candidate launch was refused at exact fixture identity before guest progress, and a separate offline rebuild reproduced the bound ROM byte-for-byte.**

## Performance

- **Duration:** 53 minutes
- **Started:** 2026-12-05T04:27:01Z
- **Completed:** 2026-12-05T05:20:28Z
- **Tasks:** 2/2
- **Files modified:** 3

## Accomplishments

- Independently rechecked the passing Plan 07 review tree, binding and manifest digests, custom boot composition, candidate ROM, contract, and case inventory before use.
- Ran the registered hello-entry control through the production `--real` supervisor path. It passed at tick `530438` under its `530500` tick cap.
- Invoked the candidate supervisor exactly once with the sealed 600000 guest-tick and 30000 ms wall bounds. The supervisor exited 1 with `harness-error` / `refusal`, zero guest ticks and instructions, and no meta or guest capture. The first boundary was exact compiled-fixture identity; the runner was not launched.
- Preserved the original result SHA-256 `cfd99ff6440e0ada3b6772da350fdbeed561a20ec77f36fa78830bb6b8763e74` and all available raw-file hashes before classification. The ignored ROM, native executables, and raw evidence remain local-only.
- Rebuilt the custom font-free header and canonical ROM in a separate offline stage. Both matched the original bytes, as did the boot ELF/map and guest ELF, map, stripped ELF, and symbols.
- Passed the phase and root manifest checks, seal verifier, result checker, rights scan, provenance scan, PII scan, and frozen production-surface diff.
- Marked TOOL-01 and RIGHTS-01 complete in REQUIREMENTS.md.

## Task Commits

1. **Task 1: Submit the exact standard ROM to the production supervisor and seal the earliest result** — `e921abf` (docs)
2. **Task 2: Verify provenance, immutable custody and independent rebuild for handoff** — `c345f56` (docs)

**Plan metadata:** final documentation commit includes this summary and the completed requirement records.

## Files Created or Updated

- [phase16-first-attempt.json](../../../docs/evidence/phase16-first-attempt.json) — exact invocation, control result, candidate refusal, raw hashes, and pre-run binding.
- [phase16-first-run.md](../../../docs/evidence/phase16-first-run.md) — actual outcome, byte-identical reproduction, contract controls, limits, and Phase 17 handoff.
- [REQUIREMENTS.md](../../REQUIREMENTS.md) — marked TOOL-01 and RIGHTS-01 complete.

All private ROM, ELF, map, process, and capture evidence remains ignored under `build/phase16`; none is committed or used in public CI.

## Decisions Made

- Kept the first candidate refusal as the terminal result. A later launch would replace the earliest observation and was not performed.
- Kept the independent expected transcript and completion condition separate from runtime evidence. No guest pass, IPL3 entry, loader handoff, or completion event was observed.
- Limited the supported statement to this exact local artifact and supervisor build. The result does not establish broad compatibility, hardware accuracy, real-time behavior, or cold boot.

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Corrected stale commands in the local reproduction staging copy**
- **Found during:** Task 2 (Verify provenance, immutable custody and independent rebuild for handoff)
- **Issue:** The ignored full staging driver retained Plan 03's superseded `LDFLAGS=-t` calls, a standalone `n64tool` compile that failed under `-Werror` on pinned-source ignored-result warnings, and a dependency-file assertion aimed at the wrong directory.
- **Fix:** In a task-local copy only, removed the stale linker override, used the pinned SDK Tools Makefile's `n64tool-install` target with its configured `-Wno-unused-result`, and checked the dependency file where Make emitted it. The tracked source, original ignored driver, and original build logs were left unchanged.
- **Files modified:** `build/phase16/reproduction/build-phase16-guest.sh` (ignored local copy)
- **Verification:** The staged source inventory passed, the custom header matched, the Makefile tool build and dependency check passed, and the approved Plan 03 package driver rebuilt the ROM with its three-branch header check.
- **Recorded in:** `c345f56`

**Total deviations:** 1 local reproduction-driver correction covering 3 stale setup assumptions. No product source or frozen production surface changed.

## Issues Encountered

- The old staging driver's dry-run assertion still expected one conditional packager command although the pinned Makefile emits three. Rather than modify that old driver further, the final package step used the already-corrected Plan 03 package driver, whose three-branch check passed.
- The first detached build process ended with the tool call and left a partial stage. Its local evidence was retained; the complete build ran in managed tool sessions. No candidate guest or supervisor was launched during reproduction.

## User Setup Required

None.

## Next Phase Readiness

Phase 17 receives the exact refusal boundary and the original local ROM, custom header, ELF/map, native supervisor/runner/checker, binding, and raw result. Its next work must address candidate admission at exact fixture identity while preserving this first attempt. No guest boot-path behavior has yet been tested by this candidate run.

---
*Phase: 16-audited-guest-build-and-first-run*
*Completed: 2026-12-05*

## Self-Check: PASSED

- Both portable evidence files and this summary exist; the original result validates and its digest still matches the receipt.
- Task commits `e921abf` and `c345f56` are ancestors of the recorded plan head.
- The measured plan range contains two task commits, and TOOL-01 / RIGHTS-01 are complete in REQUIREMENTS.md.
