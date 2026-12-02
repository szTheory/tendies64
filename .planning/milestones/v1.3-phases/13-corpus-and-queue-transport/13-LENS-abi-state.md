# Phase 13 lens: ABI 1.1, profile family and state (API-08, CORE-07)

2026-12-01, HEAD 7716721. Labels: code = observed-in-code, run = executed here, cited, inf = inference,
unk = unknown. "Run" means a scratchpad `git archive` copy (re-`git init`ed) with ABI minor 1, package
1.1.0, one record row and `freeze --write`; macOS only, host load 14-31; full build, then 99 selected
CTest names. No profile id was seeded. Repo untouched except this file.

## 1. Decision points

### A1. What the 1.1 amendment edits in the public header
**Recommend:** exactly one header edit for the whole milestone: `T64_ABI_VERSION_MINOR` 0 to 1, one new
constant `T64_STATE_CONTAINER_FORMAT_V3 "t64.state-container.v3"` (beside V1/V2), and the export comment
extended to state 27. No profile id macros (none exist; ids are lookup strings). No function, struct,
status or kind. Same commit also fixes the "0.x freeze candidate" sentence of `t64_facade.h:7-8`.
- Alternative: define the v3 string in `runner/` only (header diff is the minor alone). Alternative:
  add id macros (rejected: new public surface, no consumer).
- Why: V1/V2 are in the installed header (`t64_machine.h:696,710`, code); the header hash covers every
  byte, so any later header text change is ABI 1.2 (`check-abi.py` freeze, code). "No function or struct
  change" still allows new object-like defines, but each adds a `layout.c` pin (constants 190 to 191)
  (`parse_public_layout`, code). api.md section 13 does not list "new constant" as a class (code): name it
  in the amendment row. AUTONOMY allows `core/include` edits only for this amendment, so the facade text
  (CARRY-02, Phase 15) must ride here or be deferred.
- Reversibility: one-way (bound golden).

### A2. Mechanics, versions, files
**Recommend:** ABI 1.1, package 1.1.0 (`SameMajorVersion`), `project(VERSION 0.0.0)` unchanged, no tag, no
release; one dated row; all four new ids registered in that same commit (section 13 ties id and minor).
Record in STATE.md that 1.1.0 follows the 2026-11-26 identity-only decision under api.md section 14.
- Files: `core/include/tendies64/t64_machine.h`, `t64_facade.h` (comment); `core/CMakeLists.txt:160`;
  `docs/abi/{layout.c,header.sha256,FREEZE-CANDIDATE.md}` (row, block, prose "1.0" and "hosted pair ...
  next push"); symbols and status classes unchanged; `docs/spec/api.md` 2.1, 2.2, 2.3 (refused 1.2 and
  1.1.5, major control missing from text), 10.4, 13, 14, 15 (drop "cannot be exercised"), 16;
  `core/tests/test_api_surface.c:24,72`; `controls.tsv:18-20`; the tests of A4.
- `host/CMakeLists.txt:21` and the consumer keep requesting 1.0 (positive evidence).
- Order (trap): edit header and package; `layout --write`; **add the dated row first**; build, install;
  `freeze --write`. `--write` copies the row count into `amendments:` (`check-abi.py:1061`, code). Any
  other dated table row in the record counts too (`AMENDMENT_ROW_RE:718`). `check-abi.py` itself needs
  no change: bound_minor 0 plus 1 row equals minor 1 (run: findings=0, freeze selftest 37/37).
- Proof pattern: staged patch proven in a scratch clone before the commit, as the Phase 12 bind did.
- Alternative: amendment commit first, registration second (breaks section 13 wording). Reversibility: one-way.

### A3. Proving a 1.0-header consumer against the 1.1 library
**Recommend:** commit the bound header as `tests/abi-1.0/include/tendies64/t64_machine.h` (bytes of
`git show 03ccb01:...`, sha256 `4524c0c3...8020c3` for the file as listed in today's `header.sha256`) plus a
small `tests/abi-1.0/compat10.c`; a new `check-install.sh` action compiles it with a plain `cc -I` of the
frozen directory only and links the installed 1.1 archive. Assert: compile-time `T64_ABI_VERSION ==
0x00010000`; `t64_abi_version() == 0x00010001`; create with 1.0 accepted; composite case on si-v2 reaches
the pinned digest; lookup and create of a new id by string; create with 1.2 refused. Controls: hash check of
the frozen header; building the same file against the installed header fails the compile-time assert.
- Alternative: compile all current consumer sources against the old header. Alternative: ship a prebuilt
  1.0 object (not portable across the two hosts, a committed binary).
- Run: current consumer sources against the 1.0 header link to the 1.1 library; `composite` 25/25 with
  equal final digest; `smoke` fails only its equality handshake (`smoke.c:43`); `ops-handshake` fails.
  So the old behaviour holds, and the compat program must not assert equality of the two versions.
- Placement trap: `check-install.sh:621` globs `tests/installed-consumer/*.c` for `plain-cc`, so a second
  `main` there breaks it (code). `check-api-init.py` and provenance passed with the header copy under
  `tests/` (run). Not in `T64_BUILD_ID` globs (code). Reversibility: reversible.

### A4. Decoupling order (b)
**Recommend:** test-only, committed green at ABI 1.0 before the amendment, after (or with) the GATE-03
re-point because the same two files change. Leave `qualify-phase11/12.py` rules alone unless GATE-03 must
edit their paths: move every live-record assertion into the hermetic scratch repo. The live record stays
held by `repo.abi-freeze-record`.
- Alternative: unregister the closed Phase 10-12 qualifier harnesses (also saves about 50 s of gate;
  needs inventory edits; coordinate with the gate cluster). Alternative: teach `freeze_binding` "bound
  record or descendant" (edits a closed tool). Alternative: commit a snapshot of the 1.0 record.
- Reversibility: reversible.

Pins that move with ABI 1.1 (all **run** unless noted):

| CTest | Pin | Fix | When |
|---|---|---|---|
| `harness.phase12-qualification` | `test_phase12...py:1087` and `:1208-1215` call `freeze_binding()` on the live record (`qualify-phase12.py:169-171,488`: 1.0 only, no row after bind) | scratch repo | before |
| `harness.phase11-qualification` | `test_phase11...py:1034` live `amendments == "0"` (new; not in the lenses) | drop or scratch | before |
| `unit.core.api.handshake` | `test_api_struct_size.c:117` `T64_ABI_VERSION - 1u` becomes 1.0, accepted | explicit major-0 value | before |
| `installed.consumer.ops-handshake` | `ops.c:405` same arithmetic | same | before |
| `unit.core.api.abi-version` | `test_api_surface.c:24` literal minor 0 | 1 | with bump |
| `unit.core.api.abi-major-rule` | `:72` `version_of(1,0)`; older-minor branch now runs (W-8) | derive | with bump |
| `installed.controls.version-mismatch-minor` | requests 1.1 | 1.2 | with bump |
| `installed.controls.version-mismatch-patch` | requests 1.0.5 | 1.1.5 | with bump |

Passed at 1.1: `repo.abi*`, `repo.stale*`, `install.*`, `api04.*`, `host.*`, `doctored-header-abi`,
mismatch-major, Phase 10 qualifier. `harness.phase09-qualification` failed only because the scratch copy
has no git history (`test_phase09_gcc13_closure_units` ancestor check): not an ABI pin (inf).

### C1. Family, ids, versions
**Recommend:** `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3`, `-e4k`, `-e16k`, `-s32k`; descriptor 14, machine
model 22, state 27, domain `t64.state.si.27`, container word 3. Register first as a behaviour-identical
copy of si-v2, then change behaviour behind one capability predicate per policy.
- Alternative: keep descriptor 13 (no struct change, fewer serialization sites; breaks the one-number
  convention and the "13 means si-v2 ids" create rule, `t64_machine.c:2803`). Alternative: stem id only
  (later save ids would cost ABI 1.2).
- No descriptor member may be added (struct change), so policies are named in existing 64-byte texts:
  `boot_status`, `sp_register_policy`, `dma_visibility_policy` (RSP-07 policy name and version),
  `sp_model_version` if RSP semantics need it, `ai_policy`, `rdp_work_policy`. Change each text in the
  commit that implements it (honest; moves new-id hashes thrice while provisional). Alternative: final
  strings at registration (stable hashes, claims behaviour not yet there).
- Reversibility: reversible while provisional; one-way at close.

### C2. Provisional marking and its removal
**Recommend:** data file `docs/abi/provisional-profiles.txt` (four ids), a rule in api.md section 13 ("a
listed id's descriptor, hash and digests may change; delisting fixes them; never re-added"), written in the
amendment commit, and a small repo check (each row is a registered id; Phase 15 close requires zero rows,
then adds the ids to the sweep's shipped list). Mention in `docs/profile-limits.md`.
- Rejected: marker in the id (renames everything at close); marker in a descriptor text (removal moves
  profile hash and every digest at close); the word in the header (`check-stale-freeze-text.sh:17` fails
  any "provisional" in an installed header, code).
- Reversibility: reversible. Without the written exception, section 13 freezes digests at registration.

### C3. State-moving fields for the whole milestone
**Recommend:** two new members, both in the RDP block, both given range rules and digest/export/import rows
in Phase 13, read by behaviour in Phase 15. (inf from the sources below)

| New member (v27 only) | Why | Evidence |
|---|---|---|
| `rdp.dpc_active_end` u32 | END reads the written/pending value while CURRENT follows the running transfer, so the running END needs its own latch. Pending START stays in `dpc_start`; pending flags reuse `dpc_start_valid`/`dpc_end_valid`. Incremental END after drain moves this latch | cited n64brew RDP Interface; code `t64_rdp.c:679,711,726` |
| `rdp.dpc_pipe_open` bool | BUSY (bit 6) and PIPE_BUSY stay set after drain until SyncFull completes; `rdpq` polls bit 6 as "SyncFull ongoing" (`rsp_rdpq.S:532`). Today bit 6 drops when words drain, before the fence completes | cited; code `dpc_status_value`, `finish_if_idle` |

Importer: bool; END aligned and in range for the XBUS bit; `current <= active_end`; the idle/in-flight
event rule (`t64_state.c:2640`) must allow "pipe open, idle, no event". `set_refusal` and reset clear both.
One conditional member: if the RSP cluster picks an alternating DMA arbitration, add `rsp` grant bit. The
recommended "beat commits, instruction stalls" policy needs none.

Verified as needing **no** new member:

| Item | Why |
|---|---|
| BREAK resume, incl. delay slot; SP_PC write discarding a pending branch | `pc`, `delay_slot_pending`, `delay_target`, `branch_bubble_pending` exist (`t64_rsp.c:2416`) |
| Status unused bits; set+clear keeps prior | stateless (`t64_sp.c:740`) |
| SP DMA under arbitration | active/pending descriptors, setup, beat cursor, tokens, `stall_slots` exist (`t64_sp.c:534-551`) |
| SP DMA register read-back (hardware returns live pointers, RDLEN 0xFF8 after; cited) | no `mfc0` of those registers in the 12 microcode source and include files read; not seen in `rspq.c`, `rdpq.c`, `audio.c`. Record as a limit; adding it later needs separate read-back latches |
| AUD-05 AI start interrupt, from idle too | MI pending is already state; raise at `submit_dma` activate, `activate_queued_descriptor` and promotion in `t64_ai_event` (`t64_ai.c:121,221,575`). Resume from pause is not a start. **AUD-05 moves no state.** AI 8 KiB carry bug stays unmodelled (it would need a latch) |
| Mixer (LQV elements, DMA while storing, DP_CLOCK under profiling only) | stateless or existing counters |
| Partial RDP command across END | keep refusal, or wait without consuming; neither needs state |
| Detach images, RDP NoOp, LDV element 4, triangles | existing members; but the depth-address import rule (`t64_state.c:1816`) refuses a Z image at 0x00800000 and must widen for v27 |
| New scheduler event kinds | none, so the importer's closed handler table is unchanged |

Reversibility: costly, not one-way, while ids are provisional (layout, decoder, mutants and pins redone
once inside version 27; no second version).

### C4. Unchanged-id sweep and new-member completeness (d)
**Recommend:** before any core edit, extend `digest-sweep.py`: add the four si-v2 ids to `SHIPPED_IDS`
(today 21, so si-v2 is **not compared at all**), name both families in the export-line coverage
(`SI_IDS = SHIPPED_IDS[-4:]` at :90 would silently shift), add the composite and title ROMs to both
candidate lists. Base = full 40-hex Wave 0 commit; new ids as `--head-extra-id`; run each core wave in all
three phases; require 0 differences. It is not a CTest: put it in the one preflight. Gate pins for si-v2
(composite, title, installed consumer) stay the second witness.
- Registration differential: same authored guests on si-v2 and si-v3 give equal video, audio and save
  bytes before any behaviour change.
- New names: `unit.core.digest.v27-completeness` (flip every v27 member, both new ones included),
  `v27-strip-differential` against v26 (needs a second "new span" level beside `hash_u32_new`), profile
  identity under descriptor 14 (every text and version mutation changes the hash; pinned id refuses other
  bytes), predicate matrix over 29 ids, export/import round trip with non-zero injected new members,
  `docs/spec/state-mutants-v27.txt`, and mutants that omit each member from digest, export and import.
- Alternative: copy all v26 test binaries (costly under sanitizers); prefer parameterizing. Reversible.

## 2. Facts the planner must know

- `state_container_version_for` returns **1** for any state other than 26 (`t64_state.c:123`): 27 needs 3.
- Registry, domain and parse sites are exact-tuple: `state_version_registered`, `state_domain_for`
  (`t64_state.c:2956-2972`), `state_read_rdp*`, digest `has_v26_state`, hidden-depth sidecar. Add a "has
  depth-state" predicate covering v26 and v27.
- Descriptor 14 must join every version list: text validation and `write_profile` (`t64_machine.c:1880-1920,
  2077-2127`; omission silently drops fields from the hash), create/storage tuples (`2796-3000`), id helpers
  and lookup (`1462-1516, 2471-2640`), `t64_isviewer.c`, literal tuples in `t64_internal.h`.
- `list-membership-sites.py:28` finds only listed tokens: add the v27 and capability predicate names, then
  regenerate (90 lines today) for `repo.si-membership-sites`.
- Runner: closed format set and pairing (`t64_real.c:1195,2548`, `t64_supervisor.c:677`); add (27, V3); state
  import stays 25-only. New `fixtures/state/decode_container_v3.py`; leave v1/v2 decoders as they are.
- `test_profile_v26.c:647` uses `...-si-v3` as an **unregistered** id. By reading it still passes (pinned id
  with other bytes is refused), but rename it. `:409` lists 14 as a foreign version for si-v2: still foreign.
- Behaviour edits to `write_rsp_status`, `t64_rsp_issue_event`, SP, RDP and AI bodies move
  `check-rsp-no-hle.py` seals; registration alone should not (inf).
- New CTest names need their own inventory block and label; not `phase11`/`phase12` (label equality checks).
- Appended manifest rows: run `harness.rdp-oracle-authority` at once. No pinned oracle file is touched here.
- GATE-03 overlap: both qualifier tests also read the real PIN-IMPACT.md under `.planning/phases`
  (`:1196` in Phase 12) and assert `TOOL_PATHS` exist, including old preflight scripts (GATE-06 hazard).
- Provisional covers digests too: Phase 13/14 pins on new ids will move again with Phase 15 DPC work.
  Do not use them as cross-phase evidence; re-record, labelled regression pins.

## 3. Plan slices (max 4 tasks, about 45 minutes)

1. **Decouple** (after GATE-03 re-point): both qualifier tests; the two `- 1u` sites; prove with a scratch
   1.1 seed. Green at 1.0.
2. **Baselines** (parallel-safe in content, serial in tree): sweep extension and recorded base; frozen 1.0
   header, `compat10.c` and hash control, green against the 1.0 library.
3. **Dormant plumbing** (after 2): v27 and capability predicates, descriptor-14 lists, membership tokens;
   sweep 0 differences.
4. **Coupled commit** (after 1 and 3): four lookup rows, v27 digest domain, amendment and goldens, version
   pins, api.md, provisional list and check, facade text; scratch-clone proof, installed suite, si-v2/si-v3
   differential. State export may still refuse the new ids here.
5. **State 27** (after 4 and the arbitration decision): two members, digest, export, import, rules, container
   v3, decoder, completeness and mutants.
6. **Surfaces** (after 5): runner (27, V3), profile identity and predicate matrix, profile limits, inventory.

Plan 4 is the largest; if it exceeds the cap, move api.md and the provisional check into plan 3, never the
goldens. Behaviour plans (RSP-06/07) start after 5.

## 4. Owner stops

None. API-08 and api.md section 14 already authorize the minor bump; D2, D4-D8 and the oracle rebind are
untouched; no tag or release. 15 libdragon text files (12 microcode closure files and `rspq.c`, `rdpq.c`,
`audio.c`) were fetched one by one, by raw URL at `98154daf`, into an empty scratchpad directory; the
closure-file sha256 prefixes matched the corpus lens table; nothing from them was executed.

## 5. Unknowns and cheapest check

| Unknown | Check |
|---|---|
| Any pin that fails only with a registered v3 id | none seeded here; run the full gate on plan 4's scratch clone |
| Full-gate, Linux and history-dependent results at 1.1 | same clone via `git clone` (keeps history) plus the act-image compile |
| Exact wording of the n64brew RDP/AI/RSP statements (read through a summarizing fetch, 2026-12-01) | re-read and quote the pages in the VID-08/AUD-05/RSP-06 specs |
| AI "from idle": the page says the IRQ fires when a DMA starts, and says nothing separate about idle | record as interpretation of the cited text |
| START written while START_PENDING; when exactly pipe-open sets; CPU DPC writes with SyncFull outstanding | VID cluster, Phase 15; software policy, no further member expected |
| DMA arbitration choice (decides the conditional member) | RSP cluster decision before slice 5 |
| `check-state-field-use.py` rows for the two members | run `--check` in slice 5 |
