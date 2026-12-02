# Phase 13 lens: gate and process tooling plus carry-in pins (GATE-03, GATE-04, GATE-06, CARRY-01)
Date 2026-12-01, head `7716721`. Labels: OBSERVED (code), RUN (scratch clone, copied fixtures and Binutils, macOS,
load 10-35; shared tree and `build/` not written), CITED, INFERENCE, UNKNOWN.

## 1. Decision points

### D1. Destination and the readers to re-point
**Recommend:** `git mv` the three v1.2 directories (10, 11, 12) to `.planning/milestones/v1.2-phases/`, one location,
no fallback search. GSD finds archived phases only under `milestones/v<ver>-phases/` (CITED, gsd-core
`bin/lib/phase-locator.cjs:227`). Alternatives: move the machine-read records to `docs/evidence/` (cleaner, but
changes bound-input sets and doc text); keep the directories (fails GATE-03). Reversible.
Complete reader inventory (OBSERVED by grep over scripts, tools, tests, CMake, workflows, docs):

| Reader | CTest name | After move only (RUN) | Edit |
|---|---|---|---|
| `scripts/check-consumer-literals.py:72,87` | `installed.consumer.literals` | FAILS | 2 constants |
| `scripts/qualify-phase10.py:64` | `harness.phase10-qualification` (reads real file, test `:785`) | FAILS | 1 constant |
| `scripts/qualify-phase11.py:75-76` | `harness.phase11-qualification` (test `:1020`) | FAILS | 1 constant |
| `scripts/qualify-phase12.py:91-92` | `harness.phase12-qualification` (test `:1196`) | FAILS | 1 constant |
| `scripts/check-api07-evaluation.sh:126` (`find` under `.planning`), `:186` (literal in selftest) | `repo.api07-evaluation` | passes | fixed path plus selftest seed (lint) |
| `scripts/check-rsp-evidence.py:495-501` (tries `.planning/phases/05-*`, then the v1.0 archive) | `harness.rsp-evidence-ownership`, `harness.rsp-qualification` | passes | drop the phases candidate |
| `scripts/tests/test_rsp_evidence.py:41-80` (copies into `.planning/phases`) | `harness.rsp-evidence-ownership` (one method, `runner/CMakeLists.txt:176-179`) | passes | rewrite that method |
| `tools/rights/pii-history-waivers.tsv:9-10` (history paths of Phases 01 and 09, keyed by commit) | `gov.pii.*` history mode | unaffected | never edit; allowlist in the lint |

- RUN: unfixed move, 11 names selected, exactly the 4 FAILS rows failed. With 5 constant lines in 4 files changed, 10
  of 10 passed (those 4, api07, rsp ownership, both mutant-anchor names, `repo.rsp-no-hle`,
  `harness.rdp-oracle-authority`); `pii-scan.sh --range` on the move commit: 0.
- RUN: removing only the `.planning/phases` candidate from the checker makes
  `test_owned_tables_survive_milestone_archive` error, so the test must change in the same commit. New body: archive
  resolves; missing, symlinked or non-directory archive refuses. Keep the name.
- Not readers: CMake (comments only), both workflows, `check-claims.sh` and `verification-scope.mjs` (exclude
  `.planning` by prefix), qualifier exclusion and owner-metadata lists. Whole-tree rights and PII scans read
  `.planning` path-independently and must keep doing so.
- Leave the "Phase 10 PIN-IMPACT.md section 11.3" text in `composite.runner-pins.json` and the generated header
  (changing it moves bytes). Leave old docs links to `.planning/phases/` (some already stale for Phases 07-09; no
  checker seen).

### D2. The no-new-reader lint
**Recommend:** `scripts/check-planning-readers.sh --with-selftest`, CTest `repo.planning-readers`, over tracked files
in `scripts tools tests core runner host fixtures .github CMake*`: (R1) no match of
`\.planning[^A-Za-z0-9_.-]{0,12}phases` (catches `a/b`, `"a" / "b"`, `"a", "b"`); (R2) `.planning/milestones/` only on
an explicit (file, directory) allowlist: the v1.2 constants, api07, v1.0 Phase 05 in the rsp checker and test; (R3) no
`find`, `glob` or `rglob` rooted at `.planning`; (R4) waiver TSV exempt by exact path. R2 is what stops v1.3 records
(Phases 13-15) becoming gate inputs, including after a later archive. Seeds are built from fragments at run time.
Alternatives: R1 only (misses `find` and archive reads); fold into `check-ci-yml.sh` (bound, and edits move closed
pins). Reversible.

### D3. Edit order so no commit is red
1. One atomic commit (not `[skip ci]`): the move, the 4 constant files, api07, rsp checker and test, and the "stay in
   `.planning/phases/`" sentence in ROADMAP.md (v1.2 line) and AUTONOMY.md ritual. Stage renames and edits together; a
   docs-only auto-commit of the move turns four names red.
2. Next commit: lint, its CTest registration, the first `PHASE13_TESTS` block in `scripts/check-test-inventory.sh`
   (also add it to `expected_names`), label `phase13`.
Phase 13-15 records: pin tables may exist as human documents; anything machine-read lives under `docs/evidence/` or
`fixtures/`. For the Phase 15 milestone qualifier, a wave-base file under `docs/evidence/` must join its
`EXCLUDED_FILES`, or appending the audited-head line changes inputs.

### D4. Inventory selftest (GATE-04)
RUN: a PATH shim counted **717** `ctest` processes (77 s, load 29). Why: `run_mode_selftest`
(`check-test-inventory.sh:736-753`) writes one tree and runs `ctest -N` once per expected name per preset: (1+354)
gate + (1+356) asan + 5 malformed (`:763-787`). It grows with names, and each removal also rewrites the whole tree, so
work is quadratic.
**Recommend:** per preset, 1 accept control plus removals of first, middle, last, and both members of the first
adjacent prefix pair (e.g. `controls.inventory` / `controls.inventory-drift`; 21 such pairs exist), plus one
`ASAN_ONLY` name for asan; then duplicate, unexpected, disabled, empty, enumeration. Total **18** = 6 + 7 + 5. Count
`ctest` calls in `compare_inventory` and fail unless the total equals the constant, so boundedness is itself checked;
fail if no prefix pair exists. Keep message texts; the final line states `removal_controls=11 malformed_controls=5
ctest_processes=18` (no script parses it; qualifiers parse only `test inventory PASS preset=gate`).
Alternatives: keep every-name removal by splitting enumerate from judge and filtering saved output (constant `ctest`
count, but still thousands of awk/sort/comm processes, INFERENCE 10-20 s); shard by phase block (still grows). All
removals use one `comm -23` path (OBSERVED), so no distinct failure class is lost; any text claiming "every name is
removed" must change. Reversible.

Timings: `gate.sh` already prints them (no `ci.yml` or `gate.sh` edit); read with `gh run view <id> --log`, record in
`docs/ci-reviews/LOG.md`. **Before** (RUN, hosted logs):

| Run (head) | Kind | gate-macos selftest / Gate total | gate-linux selftest / total |
|---|---|---|---|
| 45939090179 (`ba99773`) | cold | 61 s / 553 s | 24 s / 257 s |
| 45937541960 (`f089171`) | warm | 73 s / 499 s | 14 s / 234 s |
| 45932117914 (`9f4e39a`) | warm | 73 s / 471 s | 14 s / 234 s |
**After:** the first pushed head with the change; compare the step line, not the job total.

### D5. One preflight (GATE-06)
**Recommend:** new `scripts/preflight.sh [--phase-dir DIR] [--no-replay] [--base REF] | --selftest` plus one data file
`scripts/preflight-regexes.txt` that every v1.3 plan appends to. Start from `preflight-phase12.sh`:
- Keep steps oracle-authority, ctest-counts, guards, host-load, head-ci, timeout-audit, pii, linux-compile,
  post-gate-replay. Merge `abi-cheap` and `host-cheap` into one `cheap` regex.
- Label check: loop over every `PHASE<NN>_TESTS` block with NN >= 13 against `ctest -N -L phaseNN -FA .`; no per-phase
  constant, so no `--phase` copy is needed.
- Add to guards: planning-readers, `check-rsp-no-hle.py` run directly (0.2 s, CITED lens), mutant `--check-anchors`.
  Add `plan-lint` when `--phase-dir` is given. No phase path literal in code.
- Bound every external call that can hang: `docker info`, `docker image inspect`, both `docker run`
  (`preflight-phase12.sh:483-530` has no bound) and `gh run list`. Use a Python helper with process-group kill (system
  `timeout` here is Homebrew; do not assume it).
- Docker rule: probes share a 15 s deadline; the compile container prints a 2 s heartbeat, so 15 s of silence means a
  hung engine while a slow unit does not; absent, silent or image not on disk gives `linux-compile SKIP (<reason>)`,
  never `ok`, never a pull; a compile error still FAILS. The final line reads `PASS (1 skip)`. After SKIP, push before
  dependent plans.
- `--selftest` (CTest `repo.preflight-selftest`, no configured build needed): stub docker that sleeps, bound shortened
  to 1 s for the test only, asserts SKIP; asserts the default is 15; run the real 15 s bound once and record elapsed
  time.
- **Old preflights stay, frozen.** They are in closed qualifiers' `TOOL_PATHS` (`qualify-phase10.py:101`, `11:127`,
  `12:153`) and hermetic tests require each file tracked and present (`test_phase10_qualification.py:779`, 11 `:1006`,
  12 `:1182`). Deleting means editing three closed qualifiers and tests; backlog it with retiring those hermetic
  tests. No gate test runs them (`sh -n` only). Their count files go stale and are not updated.
Alternative: rename Phase 12's file (same breakage). Reversible.

### D6. One plan lint and the G5 exception (GATE-06)
**Recommend:** `scripts/lint-plans.py --phase-dir DIR [DIR...] [--base REF] [--close]` (stdlib, under 5 s, run by the
orchestrator and preflight, not a gate step) and CTest `repo.plan-lint-selftest`, which lints only generated temporary
trees. The directory is always an argument, so the lint is not a `.planning/phases` reader. Rules:

| Id | Violation | Notes |
|---|---|---|
| TASKS | more than 4 lines matching `^\s*<task[ >]` | plain `<task` also counts `<tasks>` (RUN: 12-01 gives 4, real 3) |
| TOTAL / INITIAL / MILESTONE | over 15 / over 12 without `gap_closure: true` / over 40 across given dirs | 40 never excepted |
| DECIMAL, EMPTY | decimal plan id; zero plans found | |
| REQIDS | SUMMARY `requirements-completed` missing any PLAN `requirements` id | `--close`: union covers the ROADMAP phase list minus recorded deferrals |
| ORACLE | `files_modified`, or `git diff --name-only REF`, hits the 13 pins | import `EXPECTED_CORPUS_PATHS` (`check-rdp-oracle-authority.py:37-51`); the 39 manifest rows stay with that checker |
| PRIVATE | private absolute path in the phase dir | delegate to `pii-scan.sh --tree` (acts on the cwd repo, `:315`); selftest seeds it in a temp repo, string assembled at run time |
Five required seeds: TASKS, TOTAL, REQIDS, ORACLE (`core/tests/test_rdp_copy.c`), PRIVATE; plus a clean control and
exception accept/refuse controls.

**G5 exception:** `<phase dir>/13-G5-EXCEPTION.md` with one fenced `g5-exception` block: `phase`, `max_plans`,
`max_initial`, `date`, and one line per over-cap plan `<plan id> <requirement> <reason>`. The lint accepts TOTAL or
INITIAL only when: the phase matches; plans do not exceed `max_plans`; at least as many plans are listed as exceed the
cap; each listed plan's `requirements` include its cited id; and that id is in a never-cut table in the lint (Phase
13: RSP-06, RSP-07, RSP-08, UCODE-01, UCODE-02, UCODE-03, API-08, from the ROADMAP cut order). The record cannot
declare its own never-cut set, and cannot excuse TASKS, DECIMAL, ORACLE, PRIVATE or the 40 cap. Output prints "G5
exception used: N plans". Alternative: a frontmatter key per plan (self-certifying). Reversible.

### D7. CARRY-01 tests and mutants
**Recommend:** new `core/tests/test_carry_pins.c` (helpers copied from the unpinned `test_vg_gaps.c`, never included),
CTests `unit.core.carry.perspective-copies` and `unit.core.carry.video-payload`, fixture dependency and environment as
`unit.core.vg.*` (`core/CMakeLists.txt:1101-1135`); add 6 rows and one `TEST_SOURCES` entry to the shared
`scripts/p10-mutants.py` (no new mutant driver; no mutant-count pin found for Phase 10, OBSERVED).
Alternative: cases in `test_vg_gaps.c` (legal; the brief asks for new files). Reversible. No sealed body, digest
walker, pinned row or pinned file is edited.

Expected values come from: `docs/spec/rdp.md:197-203` (evaluation from the edge anchor with explicit floor division;
`floor(S*65536/W)`), `:217` (LOD from adjacent corrected differences, minimum 0.5, integer log2 level), the W0 bits
50:48 / 53:51 text, the combiner section (`:315-345`), `:275` (5551 packing), and
`docs/spec/machine-contract.md:385,433,1044` (retained slot bytes up to each length are hashed, drained slots
included). Authored texel as VG-04: `((x+1)<<11) | ((y+1)<<6) | (((x+y)&31)<<1) | 1`.

Vectors (VG-04 geometry; command words: color image `0x3f10000700005000`, scissor `0x2d00000000020020`, tile0
`0x351004000000c030` / size `0x320000000001c01c`, tile1 at TMEM word 32 `0x351004200100c030` / `0x320000000101c01c`
holding texel XOR `0x7c00`; edges W1 0, W2 `0x0004000000000000`, W3 `0x00000000ffff0000`; unlisted W4-W11 are 0;
observe pixels (1,4), (3,7), outside (6,4)=`0xa5a5`):

| Row | Profile, modes, W0 | Texture words | Expected (1,4) / (3,7) |
|---|---|---|---|
| rgba8 S | combiner-v5, `0x2f080c0000000000`, `0x0a80002000100000`, SetCombine `0xfcfffffffffcf279` | W4 `fffd000000020000`, W6 `ffff000000000000` | `384d` / `384d` |
| rgba8 T | same | W4 `0000fffd00020000`, W6 `0000ffff00000000` | `09cd` / `09cd` |
| major S | texture-v4, `0x2f000c0000000000` (affine) | W4 `0006000000020000`, W6 `0002000000000000`, W7 `0001000000000000` | `304b` / `384d` |
| major T | same | W4 `0000000600020000`, W6 `0000000200000000`, W7 `0000000100000000` | `098b` / `09cd` |
| LOD S | v4, `0x2f090c0000000000`, W0 `0x0a88002000100000` (max level 1) | W4 `0009000000020000`, W5 `0003000000000000`, W6 `fffd000000000000`, W7 `ffff000000000000` | `3c4f` / `5c47` |
| LOD T | same | W4 `0000000900020000`, W5 `0000000300000000`, W6 `0000fffd00000000`, W7 `0000ffff00000000` | `760f` / `7507` |

Hand logic: major uses dx = 1 LSB and displacement -2.5, so floor gives base-3 (texel 5) and truncation base-2 (texel
6). LOD makes S at (1,4) equal -1, next-x 262142, W = 2: floor gives a difference of exactly 131072 (level 1),
truncation 131071 (level 0).
Payload: create on the VI v9 profile, produce one retained field (copy `configure_short_vi`, tick 83); flipping
payload byte 0 and byte len-1 changes the digest, byte len does not; add the same flip after `t64_video_copy` drains
the slot (the spec says drained bytes stay hashed).

RUN: prototype passed on the clean tree (the (1,4), major and rgba8 literals were written by hand before the first
run; the two LOD (3,7) literals were derived after it and match; the drained-slot flip was not prototyped). Each
mutant, applied alone:

| Mutant | Edit | Killed by |
|---|---|---|
| rgba8 S, rgba8 T | `core/t64_rdp_tmem.c:1218-1221`: decrement replaced by `(void)remainder` | rgba8 case only |
| projection S, T | `core/t64_rdp_raster.c:556-557`, same form | LOD case only |
| texture `from_major` | `core/t64_rdp_raster.c:495`: floor replaced by `/` | major and LOD cases |
| W-5 payload | `core/t64_digest.c:843-846`: `digest_bytes` replaced by `(void)slot` | payload case only |

## 2. Facts the planner must know
- RUN: **W-5 already fails the full gate** (15 of 354: sched.matrix section goldens, state import (2 names),
  `installed.consumer.*` (9), controls.symbol-collision, pump and runner title pins; all 15 pass on the clean tree).
  Title and composite failures are recorded pins, not independent. So CARRY-01 adds a spec-derived kill; it does not
  close an unprotected hole. Record it so.
- The five floor mutants survived everything except the body seal in Phase 10 (CITED 10-REVIEW); not re-run against
  today's full suite.
- Mutant anchors must be unique: the v4 and rgba8 blocks repeat text (`p10-mutants.py` `TMEM_V4_PERSPECTIVE_HEAD`);
  `from_major` repeats in `shade_channel`, so anchor on the preceding `words[offset + 5u]` line.
  `repo.p10-mutant-anchors` enforces this; mutant `--run` is review work.
- Old Phase 10-12 native records stop verifying once their tool files change (expected). API-08 (other cluster) also
  edits `qualify-phase12.py` and its test; run GATE-03 first.
- None of the files proposed here is among the 13 pins or 39 rows; none is sealed by `check-rsp-no-hle.py`; no tracked
  file holds their sha256 (OBSERVED for existing ones).
- 5 new names, each a few seconds or less (INFERENCE). No edit to `build-boot-fixtures.sh` (the Binutils cache key).
- Pre-existing, outside the gate (RUN, scratch clone): the whole `test_rsp_evidence.py` file run directly fails its
  `--selftest` case; CTest runs only one method. Do not widen the registration.

## 3. Suggested plan slices

| Slice | Tasks (at most 4) | Depends |
|---|---|---|
| A (GATE-03) | atomic move and re-point; rsp method rewrite (same commit); readers lint with seeds, `PHASE13_TESTS` block; full gate with only Phase 13 left under phases | none |
| B (GATE-06 lint) | lint rules; G5 record parser; selftest with five seeds; register and lint Phase 13 plans | A |
| C (GATE-06 preflight) | bounded runner and SKIP; generic steps and regex file; selftest with stub docker; real run with Docker evidence or SKIP | A, B |
| D (GATE-04, CARRY-01) | bounded selftest with count assertion; before-timing ledger rows; carry test and 2 names; 6 mutant rows, anchor check and `--run` | A (block); before any core edit |
| Review (one wave plan) | scratch-clone rerun of the move selection, seeds and mutants; hosted after-timings | A-D, push |

None of these requirements is never-cut, so they must fit inside the first 15 plans.
## 4. Owner stops touched
None. No oracle rebind, rights fetch, image pull, tag, `core/include` change or paid service.
## 5. Unknowns and cheapest checks
| Unknown | Check |
|---|---|
| Full gate and hosted pair after the move (only a selection ran) | slice A full gate, then push |
| Heartbeat behaviour against a real hung Docker engine | stub in selftest; record first real run |
| GSD phase tools after the move (archive lookup read, not run) | `gsd` phase lookup for 12 right after slice A |
| Selftest seconds after the change, hosted | first pushed run |
| Linux/GCC result of the new test binary | preflight linux-compile or hosted gate-linux |
| Whether the sched.matrix and state-import goldens that catch W-5 are independent | read their provenance only if a claim cites them |
