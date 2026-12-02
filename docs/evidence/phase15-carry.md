# Phase 15 carry-in record (CARRY-02, plan 15-10)

Label: carry-in closure record. Not a claim and not a run record: it records no run of the pinned
microcode, so the claim wording rule of decision 6 has nothing to apply to here; the v1.3 claims and
their limits are in `docs/claims/v13.md`.

Scope (orchestrator adjudication of the Phase 15 research, finding 7): only the open CARRY-02 items are
worked, and every item is first re-verified against the current tree. A row that was already closed is
closed by naming the line or the commit, with no edit. `core/include` is not edited for any item
(decision 9). No carry-in enters beyond the rows counted at v1.3 scoping.

## Stale-text rows (re-verified at 7ab5d55, no edit)

| Item | Closed by | Evidence command | Edit |
|------|-----------|------------------|------|
| ST-1 facade header freeze wording | `core/include/tendies64/t64_facade.h:7-9` reads "the public C API is tendies64/t64_machine.h, ABI major 1, bound at 1.0 (docs/abi/FREEZE-CANDIDATE.md) and amended additively to 1.1."; the "0.x freeze candidate" text was removed by commit 8f2a43a | `git log -S"freeze candidate" -- core/include/tendies64/t64_facade.h` lists 3f9a8bd and 8f2a43a; `git show 8f2a43a -- core/include/tendies64/t64_facade.h` removes the two 0.x lines | none (`core/include` is closed, decision 9) |
| ST-2 FREEZE-CANDIDATE "next push" sentence | removed by commit 8f2a43a (the ABI 1.1 amendment); it was added by 6bd542c | `git log -S"next push" -- docs/abi/FREEZE-CANDIDATE.md` lists 8f2a43a (one removed line) and 6bd542c (one added line); `grep -n "next push" docs/abi/FREEZE-CANDIDATE.md` prints nothing | none |
| ST-3 `docs/spec/api.md` section 2.3 control sentence | `docs/spec/api.md:94-96` name the minor, patch and major controls (`installed.controls.version-mismatch-minor`, `-patch`, `-major`); added by commit 8f2a43a | `git log -S"version-mismatch-major" -- docs/spec/api.md` lists 8f2a43a | none |
| ST-4 "nine host.pump names" in the archived Phase 12 review | accepted history: `12-REVIEW.md:403` (archived, `.planning/milestones/v1.2-phases/12-minimal-host-playable-homebrew-and-final-bind/`) says nine, eight `add_test(NAME host.pump.*)` exist in `tools/hostcheck/CMakeLists.txt`; `.planning/research/v1.3-fanout/lens-breadth.md:37` records "closed historical record ... Do not edit; note as accepted" | `grep -c 'add_test(NAME host\.pump' tools/hostcheck/CMakeLists.txt` prints 8 | none (an archived review is never edited) |

The guard `scripts/check-stale-freeze-text.sh` needs no change: no stale row remains in its scan paths.

## The three COST values (measured, no limit changed, no name added)

RED before the edit: `ctest --test-dir build/gate --show-only=json-v1` showed no COST property for any of
the three names. Method: `caffeinate -s -i ctest --test-dir build/gate -R '^<name>$'`, three runs per name
on one macOS arm64 host (the gate preset build of 7ab5d55), the maximum taken and rounded up to two
decimals. The first attempt waited the full 30 minutes without the 1-minute load falling to 8 and ran at
load 10.3 to 13.6 (12.17 to 16.08 s, 7.95 to 8.72 s and 8.45 to 11.67 s); it is recorded and not used. The
second attempt ran at load 6.2 to 7.8 and is the measurement. Hosted seconds are the Phase 14 macOS figures
of run 46836192306 (15-RESEARCH R-8). Lane: the required gate (gate preset; hosted gate-macos and
gate-linux). Every TIMEOUT literal and the sanitizer overrides are unchanged, and `ctest -N` prints 451
names before and after.

| Name | Registration | Native runs (s) | COST | Hosted macOS (s) | Hosted to native |
|------|--------------|-----------------|------|------------------|------------------|
| `runner.cpu-diagnostic` | `runner/CMakeLists.txt` (`set_tests_properties(runner.cpu-diagnostic`) | 12.42, 12.17, 12.19 | 12.42 | 47.45 | 3.82 |
| `unit.core.state.import-v26-hostile` | `core/CMakeLists.txt` (separate `set_tests_properties` after the shared one) | 6.90, 6.97, 6.80 | 6.97 | 29.28 | 4.20 |
| `runner.state-export` | `runner/CMakeLists.txt` (`set_tests_properties(runner.state-export`) | 6.33, 6.53, 6.48 | 6.53 | 22.37 | 3.43 |

`unit.core.state.import-v26-hostile`: hosted to native ratio 4.20, above the 2.5 to 3.5 rule; recorded; no
timeout changed. The research's figure of about 15 times came from a local `CTestCostData` value of 1.96 s,
which is a weighted average and not a native measurement; the idle native measurement gives 4.20.

## HR-01 and HR-02 (closed-qualifier pre-check first, then the edit)

Pre-check: a scratch clone of 7ab5d55 under the ignored build directory (`git clone --no-hardlinks`; the
Binutils install and the built fixtures copied, never linked) received both edits in one scratch commit.
There `cmake --preset gate` and the gate build passed, and `ctest -R
'^(harness\.phase12-qualification|repo\.host-policy(-selftest)?|host\.pump\.|repo\.host-|repo\.p12-mutant-anchors)'`
passed 16 of 16 (`harness.phase12-qualification` 12.22 s). `sh scripts/check-host.sh build` and `sh
scripts/check-host.sh run title-two-speeds` exited 0 and printed the comparator selftest line and both script
report lines (short at 3693938, long at 13078313). The closed Phase 12 qualifier stays green and no gate test
compares a bound hash with the edited files. `scripts/check-host-title.py` is in `TOOL_PATHS` of
`scripts/qualify-phase12.py`, so a new Phase 12 qualification run would bind the new content. The record
`docs/evidence/phase12-qualification.md` stays the record of its own qualified head and is not re-run: that
tree's bound `CMakeLists.txt` files already differ at this head after Phases 13 to 15. No disposition is
needed, and the shared tree got the same edits, byte-identical to the scratch commit.

| Item | Result | Change | Checks |
|------|--------|--------|--------|
| HR-01 | edited | `host/pump/t64h_pump.h:29` now names GUEST_COMPLETION, CPU_UNSUPPORTED and HALT as the terminal stops, matching the latch at `host/pump/t64h_pump.c:335-338`; comment only, no code change | pre-check 16 of 16 in the clone; shared tree: `harness.phase12-qualification`, `repo.host-policy`, `repo.host-policy-selftest` and the eight `host.pump.*` names 12 of 12 (with `install.setup`), the host guards and `repo.p12-mutant-anchors` 6 of 6 |
| HR-02 | edited | `scripts/check-host-title.py` `judge`: after the per-script loop every script of `SCRIPTS` must be present, else the problem line "script <name>: missing from the run set (every known script must run)"; seeded control "long script lost" in `--selftest` (a run set holding only the short script's runs) | RED on the unchanged comparator: "selftest: seed long script lost not reported by title.long.input.json: missing: []" (exit 2); GREEN after the set check: "selftest ok (seeded failures reported by key)"; same names as HR-01 green |

## The Phase 11 and Phase 12 security records

The carry item is the filing of both records with a verdict. They are filed with the archived phase
records: `.planning/milestones/v1.2-phases/11-installed-consumer-and-freeze-candidate/11-SECURITY.md` and
`.planning/milestones/v1.2-phases/12-minimal-host-playable-homebrew-and-final-bind/12-SECURITY.md`. Both use
a bounded, table-driven closure by threat class with the stated sampling rule. Every high-severity id is
individually verified (no id is rated critical), at audited source 84bebfc.

| Record | Threat ids | Classes | Spot-verified | High (all verified) | DEFERRED | Open | Verdict |
|--------|------------|---------|---------------|---------------------|----------|------|---------|
| 11-SECURITY.md | 70 | 9 | 42 | 30 | 28 | 0 | secured |
| 12-SECURITY.md | 59 | 8 | 24 | 18 | 35 | 0 | secured |

DEFERRED verification, carried as deferred and never as verified: 63 ids (28 of Phase 11, 35 of Phase 12).
Each is medium or low severity, is not needed by the sampling rule, and is covered by its class row only.
Reason: the bounded closure of plan 15-10.

| Record | Class | Deferred ids |
|--------|-------|--------------|
| 11 | A Information disclosure / published records, pushed commits and protected content | 3 |
| 11 | B Tampering / oracle-bound files, bound tests and sealed pins during the SHAPE codemod | 5 |
| 11 | D Tampering, spoofing and disclosure / installed package and consumer independence | 5 |
| 11 | E Tampering / ABI identity, header and library skew, and the freeze record | 5 |
| 11 | F Tampering, denial of service and elevation / public API entry points under a hostile caller | 5 |
| 11 | G Repudiation / evidence, controls, claims and provenance records | 5 |
| 12 | A Information disclosure / published records, pushed commits, logs and protected content | 1 |
| 12 | B Tampering / oracle and pin independence (G6) | 4 |
| 12 | C Repudiation / controls, claims and evidence records | 14 |
| 12 | D Tampering / the bound ABI, the freeze record and the amendment path | 5 |
| 12 | E Tampering, denial of service and elevation / the host pump and host isolation | 7 |
| 12 | F Tampering / authored title guest, consumer fixtures and runner caps | 3 |
| 12 | G Denial of service / hosted gate time | 1 |

Open threats: none in either record. Batched for the owner: none. Line for the CARRY-02 row of 15-CLOSE.md:
"11-SECURITY.md and 12-SECURITY.md filed, verdict secured for both; 63 ids DEFERRED verification
(28 and 35, bounded closure of plan 15-10), never counted as verified."
