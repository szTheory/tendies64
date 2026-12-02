---
phase: 13-corpus-and-queue-transport
plan: 10
subsystem: state
tags: [state-27, container-v3, digest, importer, z-image, mutants, decoder]
status: complete
requires:
  - phase: 13-corpus-and-queue-transport
    provides: plan 13-09 ABI 1.1, the four provisional si-v3 ids and the state 27 plumbing as a copy of state 26
provides:
  - state 27 members rdp.dpc_active_end (u32) and rdp.dpc_pipe_open (bool) with digest/export, import rules and reset
  - the second new-span digest class T64_DIGEST_CLASS_NEW27 and the v27 strip differential
  - SetZImage and importer depth rule widened by the detached address 0x00800000 on state 27 only
  - docs/spec/state-mutants-v27.txt, six state27-* mutants, fixtures/state/decode_container_v3.py, repo.state-decode-v3
  - runner closed format sets learn the pair (27, v3)
  - the member re-check table in docs/spec/state-container.md
affects: [13-11, 13-16, 14, 15]
actuals:
  tokens: 120000
  tasks: 4
  commits: 5
plan_head_before: 68754b5
plan_head_after: 405d5b1ec1f16419082b98f03bc4609e38c1c556
requirements-completed: [CORE-07]
requirements-partial: []
key-files:
  created: [core/tests/test_digest_v27.c, core/tests/test_state_v27.c, docs/spec/state-mutants-v27.txt, fixtures/state/decode_container_v3.py]
  modified: [core/t64_internal.h, core/t64_rdp.c, core/t64_state.c, core/t64_digest.c, core/CMakeLists.txt, core/tests/test_profile_v27.c, core/tests/test_digest_v25.c, core/tests/test_digest_v26.c, scripts/check-rsp-no-hle.py, scripts/tests/test_rsp_no_hle.py, scripts/p10-mutants.py, scripts/check-test-inventory.sh, scripts/preflight-regexes.txt, docs/spec/profile-membership-sites.txt, docs/spec/state-container.md, docs/profile-limits.md, runner/t64_real.c, runner/t64_supervisor.c, runner/tests/test_state_format_v26.c, runner/tests/test_state_runner.c]
key-decisions:
  - "The digest walker is the export walker, so a member has one stream row (digest and export) and one reader row (import); the three-way mutant split is by edit kind and killer."
  - "dpc_active_end 0 means none latched, so the 'current at most active_end' rule applies only to a non-zero latch (Phase 13 never sets it, and a v27 machine that ran RDP commands must still re-import)."
  - "set_refusal clears both members; t64_rdp_reset_machine_state is a whole-structure memset, so its body and sealed digest did not change."
---

# Phase 13 Plan 10: State 27 members, rules, container v3 surfaces Summary

State 27 now holds the two members planned for the whole milestone, `rdp.dpc_active_end` and `rdp.dpc_pipe_open`, with
digest and export rows, importer range rules, reset, a second new-span class, a widened detached Z image rule, an
independent container v3 decoder, six omit-member mutants and the member re-check table. No `core/include` edit; no
third member was found, so the plan did not stop.

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1 | b1c73bb | feat(core): state 27 members and widened z-image rules (CORE-07) |
| 2 | 5afa105 | test(core): state 27 profile identity, 29-id predicate matrix and round trip registration |
| 3 | 31b8578 | test(core): six state 27 member-omission mutants and the refreshed v26 depth anchor |
| 4 | 179e777 | feat(state): container v3 surfaces, independent decoder and the state 27 spec section |
| fix | 405d5b1 | test(runner): the unknown format string control moves from v3 to v4; v27 count row |

## Task 1 (tracer): RED then GREEN

- RED, first failed behavioural assertion of `unit.core.digest.v27-completeness` with the members not yet in the stream:
  `digest completeness: dpc_active_end is not in the canonical stream` (then `dpc_pipe_open`, for each of the four ids,
  and the two SHA-256 ties). Every other member row (RDP rows, 22 RSP rows, coverage and hidden table, VI) already passed.
- GREEN after the digest rows: 9,396 checks, 0 failures, about 1.2 s.
- Stream layout: the two words are the second new-span class (`T64_DIGEST_CLASS_NEW27`, value 4) directly behind the five
  depth scalars. Importer rules (all existing reason/rule values, no header change): END aligned to 8 and at most 4096
  with the XBUS bit else the RDRAM size (ADDR_RANGE); a non-zero latch at least `dpc_current` (LEN_LE); pipe flag 0 or 1
  (BOOL_01). A pipe open with the device idle and no event is accepted (round trip row `roundtrip-pipe-open-idle`).
- Widened rules on state 27 only: SetZImage accepts 0x00800000 (stored, no memory written) and the importer depth rule
  accepts the same single address. v26 refusal controls: `check_live_z_image(V2_STEM..., DETACHED_Z, false)` live and the
  hostile row `v26-depth-address-detached-refused` on a state 26 blob. 0x00800008, 0x00400000, 0x00700000 and unaligned
  addresses stay refused on state 27. The choice is labelled "software policy" (rdp.md is silent) in the test and the spec.
- Sealed bodies: `repo.rsp-no-hle` named exactly two labels (apply_pending_command, set_refusal). Digests refreshed by
  hand-editing `REVIEWED_BODY_DIGESTS` in the same commit; two new mutation controls
  (`RDP apply_pending_command body mutation`, `RDP set_refusal body mutation`) in `scripts/tests/test_rsp_no_hle.py`;
  the control script passes (seed count 75). Example refusal: `core/t64_rdp.c :: apply_pending_command: executable body
  changed; fetched-path review is required`. `t64_rdp_reset_machine_state` is a whole-structure memset and clears both
  members already; its body did not change, so its digest did not move (a fewer-than-planned label, not a fourth name).
- Sweep with the four ids as `--head-extra-id`: `sweep: 2362 shared lines, 0 differences, 370 head-only lines`.
- `git diff --stat -- core/include docs/spec/state-mutants-v26.txt` is empty; `git show --name-only b1c73bb` lists
  core/t64_rdp.c and scripts/check-rsp-no-hle.py together.

## Task 2

- Seven v27 names: `unit.core.digest.v27-completeness`, `v27-strip-differential`, `unit.core.profile.v27-identity`,
  `v27-predicate-matrix`, `unit.core.state.v27-roundtrip`, `v27-hostile-import`, `v27-zimage`, plus `repo.state-decode-v3`.
- Strip differential RED: with no NEW27 span the first run failed `count_class(v27, T64_DIGEST_CLASS_NEW27) got 0 want 1`
  (the v27 stream had no second-level span); GREEN with the digest rows (stripping identity and NEW27 from the v27 stream
  equals the v26 stream of a behavior-identical machine, markers and first-level new spans included; seven builders; a
  body-byte control reports a difference).
- Identity and matrix: these check behavior plan 13-09 already registered, so no production RED exists. Control: flipping
  one expected predicate of the matrix (`resume` of si-v3-s32k) made the case fail naming the id and predicate, then was
  restored. Identity: 37 text/boot fields bit-flipped, three version words at six values, save kind and peripheral flags
  per id; every change alters the hash and the registered id refuses the bytes at create; the four hashes differ from each
  other and from the si-v2 siblings; the hash equals an external SHA-256 of the serialization. No hash literal is pinned
  (provisional ids).
- Round trip: injected non-zero members survive export, import and 2,000 further ticks on all four ids and at the limits
  (END at 4 MiB, XBUS END at 4096).
- `ctest -R '^unit\.core\.(digest|profile|state)\.'`: 29 of 29 passed.
- Existing size asserts of `core/tests/test_digest_v25.c` and `test_digest_v26.c` moved from 5144 to 5152 bytes
  (sizeof t64_rdp_state with the two members); the new bytes are unclaimed there and the padding sweep proves they are
  inert on the v25 and v26 ids.

## Task 3

- `docs/spec/state-mutants-v27.txt` (13 rows) agrees with the C table name by name (compared inside
  `unit.core.state.v27-hostile-import`).
- `python3 -B scripts/p10-mutants.py --run state27-... --no-controls` (committed tree, no other p10-mutants running):
  six KILLED. digest rows killed by `test_digest_v27:v27-completeness`; export and import rows by
  `test_state_v27:v27-roundtrip`. Because the exporter is the digest walker, the "export" rows replace the streamed value
  with another member (`dpc_end`, `dpc_flush`) instead of removing the call.
- `scripts/check-state-field-use.py --check`: findings=0 (neither member is used as an index, a length or a bound, so no
  `state-field-rules.txt` row is required); `harness.state-field-use-audit` and `repo.p10-mutant-anchors` pass.
- The `v26-import-addr-unchecked` mutant anchor was updated to the new text of the widened depth check.

## Task 4

- Runner: `state_request_admitted`, the option parser and the supervisor validator accept `T64_STATE_CONTAINER_FORMAT_V3`
  paired with state 27; state import stays 25-only. Two existing controls used the v3 string as the "string outside the
  closed set" (`runner.state-format-v26` case `unknown-string-refused`, `runner.state-export` case `export-refusals`);
  they now use `t64.state-container.v4` (the control is otherwise unchanged).
- `fixtures/state/decode_container_v3.py` (new file; v1 and v2 decoders untouched): pairs (1,25), (2,26), (3,27), reports
  `dpc_active_end` and `dpc_pipe_open`. `repo.state-decode-v3` (labels runner;phase13) decodes exported si-v3 blobs of
  four ids and checks the fields, the three bad pairings and the container v2 shape of a state 26 blob.
- `docs/spec/state-container.md` has "Container v3 (state 27)" with the layout delta, the policy label and the member
  re-check table (15 behaviors, one row each); only `dpc_active_end` and `dpc_pipe_open` are new.
  `docs/profile-limits.md` has one added sentence; SP DMA register read-back is recorded as a limit.
- `sh scripts/preflight.sh --no-replay --base HEAD --phase-dir ...`: PASS (digest-sweep ok, ctest-counts, timeout-audit).
  One count row moved (`unit.core.profile.v2[67]|v27-...` 10 to 12, the two new profile names match its prefix).
- Preflight was run after committing C and CMake changes.

## Deviations from Plan

**1. [Rule 3 - Blocking] Existing tests had to follow the new facts**
- `test_digest_v25.c` and `test_digest_v26.c`: `RDP_STATE_SIZE` 5144 to 5152 (static assert).
- `runner/tests/test_state_format_v26.c`, `test_state_runner.c`: the unknown-string control string v3 to v4.
- `scripts/p10-mutants.py`: anchor of `v26-import-addr-unchecked` updated.
- Files outside the plan's list: these four plus `core/tests/test_state_v27.c`'s decode case and `core/tests/test_digest_v25.c`.

**2. Reset body unchanged.** `t64_rdp_reset_machine_state` memsets the structure; no body edit, no digest refresh, no
mutation control for it.

**3. `current <= active_end` applies to a non-zero latch only** (Phase 13 never sets the latch while `dpc_current` moves).

**4. Test names**: identity and matrix have no production RED (the behavior is plan 13-09's); the control above is the
sensitivity proof.

## Verification

- Task verify regexes: Task 1 five names pass, Task 2 29 names pass, Task 3 three names pass, Task 4 `unit.core.*v27`,
  `repo.si-membership-sites`, `repo.docs*`, `repo.state-decode-v3` pass; `sh scripts/check-test-inventory.sh --preset gate`
  prints `test inventory PASS preset=gate count=380`; `sh scripts/pii-scan.sh --tree` findings=0.
- Full gate (`sh scripts/gate.sh`) before the runner test fix: 377 of 380; the two runner failures above were this plan's
  and are fixed (both pass now); `controls.real.raw-capture-interrupted` failed with `wall-backstop` ("interruption runner
  did not reach the actual precommit barrier") while the host load was 11 to 40; it is an audio-capture control unrelated to
  state formats and was re-run twice under load with the same result. A re-run at load at most 8 is pending (see below).

## Pending ORCHESTRATOR-ONLY items

Push of the six commits; the hosted gate pair for this head. Re-run of `controls.real.raw-capture-interrupted` (and a
final `sh scripts/gate.sh`) once the host load is at most 8; if it still fails at low load it is a pre-existing
load-sensitive control, not a state 27 change.

## Notes for later plans

- Phase 15 sets the two members; set `dpc_active_end` only to aligned values at most the memory limit and keep
  `dpc_current` at most a non-zero latch, or the importer refuses the export. A new value of reason or rule would be ABI 1.2.
- Every digest recorded on the four ids is a regression pin; the digest-sweep head-only lines changed with this plan.
- The six carry mutants of plan 03 are for the orchestrator; only the `state27-*` rows were run here.

## Known Stubs

None.

## Threat Flags

None. The new surface is two importer-validated members and one validated address behind the existing pinned-profile and
domain checks.

## Self-Check: PASSED
