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
