---
phase: 13-corpus-and-queue-transport
plan: 08
subsystem: baselines
tags: [digest-sweep, abi-1.0, dormant-predicates, provisional-list, preflight]
status: complete
requires:
  - phase: 13-corpus-and-queue-transport
    provides: plan 13-03 carry pins, plan 13-07 scratch seed and decoupled qualifiers
provides:
  - digest sweep over 25 ids and the composite and title ROMs against a recorded 40-hex base
  - tests/abi-1.0 frozen header, own hash line and compat10.c; CTest install.abi-1.0-consumer
  - t64_has_si_v27_profile, t64_has_rsp_resume_policy, t64_has_rsp_dma_beat_policy (dormant), t64_has_si_profile extended
  - repo.provisional-profiles with an empty list file; preflight digest-sweep step
affects: [13-09, 13-10, 15]
actuals:
  tokens: 60000
  tasks: 4
  commits: 7
plan_head_before: 30bbc90359e7bcc764856058f8ea67581243d888
plan_head_after: d72b407cdab4f48b999aaca0d58a73ac65384d25
requirements-completed: []
requirements-partial: [API-08, CORE-07]
key-files:
  created: [docs/evidence/phase13-bases.txt, tests/abi-1.0/include/tendies64/t64_machine.h, tests/abi-1.0/header.sha256, tests/abi-1.0/compat10.c, core/tests/test_profile_v27.c, scripts/check-provisional-profiles.py, docs/abi/provisional-profiles.txt]
  modified: [scripts/digest-sweep.py, tools/digest-sweep/t64_digest_sweep.c, scripts/check-install.sh, tools/abi/CMakeLists.txt, core/t64_internal.h, core/CMakeLists.txt, runner/CMakeLists.txt, scripts/list-membership-sites.py, docs/spec/profile-membership-sites.txt, scripts/check-test-inventory.sh, scripts/preflight.sh, scripts/preflight-regexes.txt]
key-decisions:
  - "Descriptor-14 version lists in core/t64_machine.c move to plan 13-09 (an unreachable edit cannot be tested here); plan 13-09 owns them."
  - "The sweep slices SI_IDS and SI_V2_IDS by name filter and a constants assertion compares them to literal id lists, so the list can grow at the end without shifting a family."
  - "API-08 and CORE-07 stay partial: plan 13-09 closes API-08 (bump), plans 13-09 and 13-10 close CORE-07."
---

# Phase 13 Plan 08: Baselines before the first behavior edit Summary

The instruments that judge "earlier ids unchanged" and "a 1.0 consumer still runs" now exist and are green: a digest sweep over
all 25 shipped ids, a frozen 1.0-header consumer against the installed archive, dormant v27 predicates and a provisional-list
check. No id, state version or behavior was added.

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1 | 57da545 | docs(13-08): record the digest sweep base commit |
| 1 | 29ce92c | test(13-08): digest sweep compares the si-v2 ids and the composite and title ROMs |
| 2 | 590473b | test(13-08): frozen ABI 1.0 header consumer against the installed archive |
| 2 | 736cc13 | fix(13-08): compat10 initializes its create-info at the declaration |
| 3 | 893d512 | test(13-08): v27 predicate matrix, red on the SI union for the descriptor 14 tuple |
| 3 | cb13a19 | feat(13-08): dormant v27 and RSP capability predicates, provisional profile list check |
| 4 | d72b407 | feat(13-08): preflight digest-sweep step over the recorded base |

## Task 1: sweep (tracer)

- Base recorded before any core edit: `30bbc90359e7bcc764856058f8ea67581243d888` (the dispatch HEAD, parent of the base-record
  commit), in `docs/evidence/phase13-bases.txt`.
- RED of the slice shift: with the four si-v2 ids appended to `SHIPPED_IDS` and `SI_IDS = SHIPPED_IDS[-4:]` left alone, the slice
  silently names the si-v2 ids; no existing check noticed (the export coverage would still be satisfied). The added assertion
  `constant_problems()` (SI_IDS equals the four si-v1 ids by name) failed at once: `error: constants: SI_IDS is not the four
  si-v1 ids by name`, exit 2. The selftest was not run on the shifted state (it builds two trees for nothing).
- GREEN: `SI_IDS` and `SI_V2_IDS` are both pinned by name; export-line coverage names both families (eight export lines seen);
  the composite and title ROMs are in both candidate lists (one C source feeds both trees).
- `--selftest`: PASS (identical trees 0 differences, seeded edit detected in 80 differences confined to the state version 20 id,
  symbolic base refused). Sweep at the base against the working tree: `sweep: 2362 shared lines, 0 differences, 0 head-only
  lines` (about 1599 shared lines for the 21 earlier ids and the old ROM list).

## Task 2: frozen 1.0 header consumer

- `tests/abi-1.0/include/tendies64/t64_machine.h` is byte-identical to the bound header (sha256 `4524c0c3...f8020c3`);
  `tests/abi-1.0/header.sha256` holds its own line, equal to the live record line but never reading it.
- `sh scripts/check-install.sh abi10` output: 7 compat10 checks (compile-time ABI 1.0 assertion, runtime version equals the installed
  header's, si-v2-s32k lookup, create 1.0 accepted, composite ROM completes, final digest equals the pin, create 1.2 refused with
  ABI_MISMATCH), `compat10 PASS`.
- Negative control: a copy of the frozen header with minor 1 fails to compile with `error: 't64_compat10_header_is_abi_1_0'
  declared as an array with a negative size`; a copy with one appended byte fails the hash check.
- CTest `install.abi-1.0-consumer` passes (0.25 s; install.setup fixture). `ls tests/installed-consumer/*.c | grep -c compat10` is 0,
  so the plain-cc glob of the other consumer does not take the file. The library-minor-1 branch (lookup and create of the new id by
  string) is compiled out at 1.0 and runs when plan 13-09 raises the minor. The composite digest is the runner-recorded pin read from
  `t64c_composite.h`, labelled as such, not independent.

## Task 3: predicates and provisional check

- RED (before the predicates): legacy tuples and neighbours green (36 checks); the first failing assertion was
  `test_profile_v27.c:74: t64_has_si_profile(machine) got 0 want 1` for the tuple (14,22,27). The three new predicates could not be
  called before they existed (a compile failure is not RED), so their columns were added with the GREEN commit; expectations are
  literals in the table.
- GREEN: 14/22/27 satisfies `t64_has_si_v27_profile`, `t64_has_si_profile`, `t64_has_rsp_resume_policy`, `t64_has_rsp_dma_beat_policy`;
  v25, v26 and the neighbours (14,22,26), (14,21,27), (13,22,27), (14,22,28), (15,22,27) keep their results. NULL machine false for all.
- `docs/spec/profile-membership-sites.txt` differs by three added site lines (the three new predicates) and the extended token list
  of `t64_has_si_profile`; `repo.si-membership-sites` passes.
- `repo.provisional-profiles` (`--check --selftest`): 10 synthetic cases, the real registry parses 25 ids, 0 rows, PASS.
- Ordering change recorded: the descriptor-14 version lists of `core/t64_machine.c` move to plan 13-09.
- Guard: `git diff --quiet HEAD -- core/t64_machine.c core/t64_state.c core/t64_digest.c core/t64_rsp.c core/t64_sp.c core/include` exits 0.

## Task 4: preflight

`sh scripts/preflight.sh --no-replay --base HEAD --phase-dir .planning/phases/13-corpus-and-queue-transport` ended `[preflight]
PASS` (103 s): `[preflight] digest-sweep ok (2362 shared lines)`, guards (including check-api-init, plan lint 0 findings), ctest-counts
28 rows 0 mismatches, labels, cheap, pii. `scripts/check-test-inventory.sh --preset gate`: `test inventory PASS preset=gate count=370`.

## Deviations from Plan

- **[Rule 1 - Bug] compat10.c create-info without initializer.** The first preflight run failed `check-api-init.py` on an uninitialized
  `t64_machine_create_info`; fixed at the declaration (commit 736cc13). The linux-compile step was verified with `--base HEAD`
  after committing every C change (orchestrator decision on F-143).
- The RED of Task 3 covers the SI union only (see above); the new predicate columns arrived with the GREEN commit.
- The skip and fail branches of the preflight digest-sweep step for a missing base record were written to the plan text but not
  exercised (the base file exists).

## Pending ORCHESTRATOR-ONLY items

Push of the local commits and the hosted gate run. Note for the Phase 15 planner: `docs/evidence/phase13-bases.txt` must join the
milestone qualifier's EXCLUDED_FILES.

## Known Stubs

None.

## Threat Flags

None.

## Self-Check: PASSED
