---
phase: 13-corpus-and-queue-transport
plan: 09
subsystem: abi
tags: [abi-1.1, profile-family, si-v3, state-27, provisional-ids, coupled-commit]
status: complete
requires:
  - phase: 13-corpus-and-queue-transport
    provides: plan 13-06 ucode probe, plan 13-07 scratch seed and decoupled qualifiers, plan 13-08 sweep, frozen 1.0 consumer, dormant v27 predicates and the provisional-list check
provides:
  - ABI 1.1 and package 1.1.0 with one new constant T64_STATE_CONTAINER_FORMAT_V3 in one coupled commit (8f2a43a)
  - four registered provisional ids ntsc-cart-4m-openipl3-rdram-b-t1-si-v3 and -e4k, -e16k, -s32k (descriptor 14, model 22, state 27, container word 3, domain t64.state.si.27)
  - state 27 plumbing (container version map, domain, registry row, depth-state predicate) as a behavior-identical copy of state 26
  - unit.core.profile.v27-registry and unit.core.profile.v27-differential
  - scripts/abi11-scratch-seed.sh --clone mode (history-keeping proof of a staged patch)
affects: [13-10, 13-11, 13-16, 14, 15]
actuals:
  tokens: 24000
  tasks: 4
  commits: 1
plan_head_before: b80161ce9ade57377ea52da6aff1e8fd92e20d27
plan_head_after: 8f2a43a5ea2c34124513176b7d06addedeb146ed
requirements-completed: []
requirements-partial: [API-08, CORE-07]
key-files:
  created: []
  modified: [core/include/tendies64/t64_machine.h, core/include/tendies64/t64_facade.h, core/CMakeLists.txt, core/t64_machine.c, core/t64_state.c, core/t64_digest.c, core/t64_internal.h, core/t64_isviewer.c, core/tests/test_profile_v26.c, core/tests/test_profile_v27.c, core/tests/test_api_surface.c, core/tests/test_ucode_scan.c, tests/installed-consumer/controls.tsv, docs/abi/layout.c, docs/abi/header.sha256, docs/abi/FREEZE-CANDIDATE.md, docs/abi/provisional-profiles.txt, docs/spec/api.md, docs/spec/state-container.md, docs/spec/rsp-corpus-refusals.tsv, docs/spec/profile-membership-sites.txt, docs/profile-limits.md, scripts/list-membership-sites.py, scripts/abi11-scratch-seed.sh, scripts/check-test-inventory.sh, scripts/preflight-regexes.txt, .planning/STATE.md]
key-decisions:
  - "API-08 and CORE-07 stay partial: API-08 is verified in plan 16 and CORE-07 closes in plan 10 (the two state members)."
  - "State 27 reads the v26 layout through one shared depth-state predicate (t64_has_si_depth_state_profile); the exact tuples still pick the digest domain, the container word and the registry row."
  - "The three DP register read rows of the refusal ledger (offsets 0x178, 0x1e0, 0x1ec) are all set to closed, since the new family derives from an RDP-capable profile."
---

# Phase 13 Plan 09: ABI 1.1 amendment and the provisional si-v3 family Summary

The one `core/include` edit of the milestone landed as one coupled commit: ABI 1.1 (package 1.1.0), one new
constant, and four provisional ids registered as behavior-identical copies of si-v2. The staged patch was proven in
a history-keeping scratch clone first (goldens byte-equal, full gate 372 of 372, preflight PASS) and then in the
shared tree (full gate PASS, preflight PASS). The sweep with the four new ids shows 0 differences.

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1-4 (coupled) | 8f2a43a | feat(abi): additive ABI 1.1 amendment and the v1.3 provisional profile family (API-08, CORE-07) |

`git log --oneline -1 -- core/include` shows 8f2a43a; the commit carries all five anchor files (header, header.sha256,
provisional list, core/t64_machine.c, api.md). Tasks 1 to 3 staged without committing; the diff was saved outside the
repository after each task (`build/13-patch/after-task1.diff`, `after-task2.diff`, `after-task3.diff`, `staged.diff`).

## Task 1: registry tracer (RED then GREEN)

- RED (ids unregistered), first failing assertion of `unit.core.profile.v27-registry`:
  `core/tests/test_profile_v27.c:185: CHECK_INT failed: t64_profile_lookup(v3_id, &v3) got 2 want 0` (status 2 is
  UNKNOWN_PROFILE), once per id; `v27-differential` first failed at the `open_lane` check for the si-v3-s32k machine.
- GREEN: all four ids resolve with the tuple 14/22/27 (literals of the plan); the si-v2 ids keep 13/21/26; each new profile
  hash differs from the si-v2 hash of the same save selection; each id creates a machine; near misses (`...-si-v3x`,
  `...-si-v3-s32`) stay unknown.
- Differential (authored composite and title ROMs, on si-v2-s32k and si-v3-s32k, bounds 4096, 262144, 1048576 and 4194304,
  the first authored input events of the two fixture input files queued): the SHA-256 folded over every drained video
  packet, audio packet and the save bytes is equal on the two lanes at every bound, as are the packet counts, stop
  status, stop reason and stop tick; the state digests differ. Observed (regression pin, not independent): composite
  ends at tick 599357 (stop reason 8) with 3 video and 2 audio packets; title reaches tick 3674787 (stop reason 6) with 2
  video packets, no audio. The equality of the two lanes is the expectation (design requirement: identical copy), never a
  recorded value.
- The unregistered `-si-v3` string of `test_profile_v26.c` was renamed to `-si-v3x` before registration.
- Sweep (`--head-extra-id` for the four ids): `sweep: 2362 shared lines, 0 differences, 370 head-only lines`.
- Probe re-pointed to si-v3-s32k: `unit.core.ucode.probe` and `repo.ucode-refusal-scan` pass (0 disagreements); the three DP
  register read ledger rows are closed.
- Membership list regenerated: every changed line is a site this task edited; one new token
  `t64_has_si_depth_state_profile` was added to `scripts/list-membership-sites.py`.

## Task 2: header review, header edits, record

Whole-milestone header text review (every comment or define of `t64_machine.h` and `t64_facade.h` that names a version, a
profile id, a state or container number, 1.0, a freeze candidate, or a policy or Phase 14-15 behavior):

| Location | Old text | New text or decision |
|----------|----------|----------------------|
| t64_machine.h banner | "the ABI bound at 1.0 by ... FREEZE-CANDIDATE.md" | ABI major 1, bound at 1.0 and amended once, additively, to 1.1 (the minor adds the state 27 container format string only) |
| ABI version block comment | generic (no number) | unchanged: names no value |
| `T64_ABI_VERSION_MINOR` | `UINT32_C(0)` | `UINT32_C(1)` |
| status comments with plan references (Save, State import) | plan 09-04, 09-05, 09-09 labels | unchanged: history labels, no changed fact |
| descriptor field comments v5 to v12 | "Descriptor v12 fields ... Older descriptor hashes ignore them" | unchanged: they state the first descriptor that carries each field and stay true for 13 and 14 |
| version members (`descriptor_version` and neighbours) | no value named | unchanged |
| create check-order comment | rule stated with the macros | unchanged: true at 1.1, no number |
| state export comment | states 25 and 26 | extended to state 27 (container version 3, the si-v3 profiles) |
| `T64_STATE_CONTAINER_FORMAT` (v1) | string | unchanged |
| container v2 comment | "only the v1 and v2 pairs" | rewritten: v2 with 26, v3 with 27, every other pair refused; `T64_STATE_CONTAINER_FORMAT_V3` added |
| state import comment | "same build ... version, profile and content" | unchanged: no number |
| output and video comments ("RDP/VI profile") | profile kind, no id | unchanged |
| SP, RSP, DPC and AI policy names | stored as profile data, never in the header | unchanged: no header text names a policy value, so Phase 14-15 policy texts change descriptor data only |
| `T64_STATE_REASON_*` and rule macros | closed vocabulary | unchanged. Assumption recorded for plan 13-10: the two new state members must reuse the existing reason and rule values (a new value would force ABI 1.2) |
| t64_facade.h lines 6 to 8 | "a 0.x freeze candidate bound by Phase 11 (final ABI bind at the end of Phase 12)" | "ABI major 1, bound at 1.0 (docs/abi/FREEZE-CANDIDATE.md) and amended additively to 1.1" |

No installed header holds the word provisional (`sh scripts/check-stale-freeze-text.sh`: files=351 findings=0).

Record order as staged: (1) header and package edits; (2) `check-abi.py layout --write` (constants 190 to 191, minor pin 1,
`T64_ABI_VERSION` pin 65537, one `sizeof(T64_STATE_CONTAINER_FORMAT_V3) == 23u` pin); (3) the dated amendment row (2026-12-01,
names `T64_STATE_CONTAINER_FORMAT_V3`, "defect evidence: none: additive") added to the record BEFORE the build; (4) build and
`install.setup`; (5) `check-abi.py freeze --write` ("abi 1.1, package 1.1.0, amendments 1, headers 1"). Version pins moved:
`test_api_surface.c` (minor literal 1; `T64_ABI_VERSION` derived from the macros), `controls.tsv` rows
(requests 1.2 and 1.1.5 in the argument, `expected` and `detail` columns; the major row's detail names 1.1.0).
Verification: 74 names (`repo.abi*`, `repo.stale*`, `unit.core.api.*`, `install.*`, `installed.*`, `api04.*`) passed on the
1.1 tree, including `install.abi-1.0-consumer` (the library-minor branch of the frozen 1.0-header consumer now runs).

## Task 3: written exception and lists

- `docs/abi/provisional-profiles.txt` holds exactly four rows (`... :: v1.3 family, provisional until the Phase 15 close`).
- `docs/spec/api.md`: section 2.1 (minor 1, 0x00010001), 2.2 (older minor accepted and exercised, 1.2 refused), 2.3
  (package 1.1.0; 1.2 and 1.1.5 refused; the major control named), 10.4 (`.v3`), 13 (new-constant class note and the
  written exception: a listed id's descriptor, hash and digests may change, delisting fixes them, never re-added), 14
  (1.1 amendment, owner decision of 2026-11-26), 15 ("cannot be exercised" removed, provisional limit added), 16 (rows).
  Hand check: section 13 contains "Written exception for provisional ids" and section 14 contains "ABI 1.1 and package 1.1.0
  follow the owner decision of 2026-11-26".
- `docs/profile-limits.md` names the family as provisional and unqualified; `docs/spec/state-container.md` names container
  version 3 (one paragraph, outside the plan's list); `.planning/STATE.md` has one decision line (direct Edit, no helper).
- `repo.provisional-profiles`, `repo.docs`, `repo.docs-selftest` passed; `sh scripts/pii-scan.sh --tree` findings=0.

## Task 4: scratch proof and the commit

- `scripts/abi11-scratch-seed.sh --clone DIR PATCH`: history-keeping `git clone`, copied read-only inputs, `git apply --binary`,
  then layout --write, build, install, freeze --write, and a byte comparison of `header.sha256`, `layout.c` and the record
  with the staged copies: printed `clone ready` (goldens byte-equal).
- Full gate in the clone (372 names, none excluded, no limit widened): first run 370 of 372; the two failures were
  scratch artifacts, not the ABI: `gov.rights.repo` (a Finder `.DS_Store` untracked in the clone root) and `gov.pii.repo`
  (step logs written inside the clone, naming the build prefix). The helper now writes the step logs beside the clone and
  excludes `.DS_Store`. Second clone: `[gate] PASS` (372 of 372, ctest 153 s).
- The eight names that fail on a bare 1.1 seed all pass on the new minor: `harness.phase11-qualification`,
  `harness.phase12-qualification`, `unit.core.api.handshake`, `installed.consumer.ops-handshake`, `unit.core.api.abi-version`,
  `unit.core.api.abi-major-rule`, `installed.controls.version-mismatch-minor`, `installed.controls.version-mismatch-patch`
  (plus `version-mismatch-major`). Research assumption A6 holds: no name beyond the eight failed with a registered v3 id;
  `harness.phase09-qualification` (history-dependent) passed in the clone.
- A scratch commit in the clone ran `sh scripts/preflight.sh --no-replay --base HEAD --phase-dir ...`: PASS (digest-sweep
  2362 shared lines, ctest-counts 33 rows 0 mismatches, timeout audit 0 too low).
- Shared tree: `sh scripts/gate.sh` `[gate] PASS` (155 s) before the commit; after the commit
  `sh scripts/preflight.sh --no-replay --base HEAD --phase-dir ...` PASS (linux-compile skipped: no C change since BASE, per the
  F-143 decision); `ctest -N -L phase13` lists 19 names (the earlier names plus the two new v27 names).
- Count rows: `scripts/preflight-regexes.txt` gained five rows (v27-registry 1, v27-differential 1, the Task 1, 2 and 3 verify
  regexes 10, 25 and 3); `scripts/check-test-inventory.sh` gained the two names (inventory count 372).

## Deviations from Plan

### Auto-fixed Issues

**1. [Rule 3 - Blocking] Scratch clone logs and a Finder file tripped the clone's own rights and PII gate names**
- **Found during:** Task 4 (first scratch full gate)
- **Issue:** `gov.rights.repo` and `gov.pii.repo` scan untracked files of the clone root; the helper wrote `seed-logs/` there and a
  `.DS_Store` appeared.
- **Fix:** the `--clone` mode writes logs to `DIR.logs` and adds `.DS_Store` to the clone's `.git/info/exclude`; the proof was
  rerun in a new clone.
- **Files modified:** scripts/abi11-scratch-seed.sh
- **Commit:** 8f2a43a (the helper is part of the coupled set)

### Other differences

- The ledger had three DP register read rows (not one); all three are closed.
- `core/CMakeLists.txt`: the v27 test target depends on the composite and title fixture targets (needed by the differential).
- A new membership token `t64_has_si_depth_state_profile` in `scripts/list-membership-sites.py` (the plan allowed a new token).
- The preflight on the committed head was run after the commit (orchestrator instruction for F-143) and, on the exact content
  before it, in the scratch clone after a scratch commit; both PASS.
- Files outside the plan's list: `docs/spec/state-container.md` (one paragraph) and the comment of the abi-major-rule case in
  `core/tests/test_api_surface.c` (stale "NOT EXERCISED" text).

## Limits and notes for later plans

- State 27 export works (the sweep prints an export hash for the four ids) and the readers parse the v26 layout for the 14/22/27
  tuple, but no import round trip of a state 27 blob, no runner (27, V3) pairing and no V3 decoder exist yet; state 27 is not
  exercised by the state import or export tests. Plan 13-10 adds the members, the decoder and those tests.
- COST and TIMEOUT of the two new names are measured under host load (differential about 1.5 to 1.8 s; COST 2, TIMEOUT 60).
- Plan 13-10 must reuse existing `T64_STATE_REASON_*` and rule values for the two new members: a new header value is ABI 1.2.

## Pending ORCHESTRATOR-ONLY items

Push of 8f2a43a and the SUMMARY commit; the hosted `gate-macos` and `gate-linux` pair for this head (the Linux compile of the
preflight is skipped locally by the F-143 decision, so the hosted Linux job is the authority); no tag, no release.

## Known Stubs

None.

## Threat Flags

None. The only new surface is one constant and four registered ids behind the existing pinned-profile checks.

## Self-Check: PASSED
