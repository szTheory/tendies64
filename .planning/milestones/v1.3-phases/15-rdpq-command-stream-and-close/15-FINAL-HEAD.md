# Phase 15 final code head (plan 15-11, GATE-05 and decision 8)

## Final head

- Final code head: 00fd12eabc26a86b1166d5126ff9a836f43cbf53
- The head is the closing commit of plan 15-11 Task 2 ("chore(15-11): register the v1.3 ids at the Phase 15
  close (CORE-07)"). It is the last commit that changes any code, test, fixture, script, CMake or CI file.
- Proof command: `git diff --stat 00fd12eabc26a86b1166d5126ff9a836f43cbf53 HEAD`
- Rule: the output of the proof command may list only `.planning/` files (and, if the close needs them, the
  documents cited by the close). A code, test, fixture, script, CMake or CI file in the output means a new final
  head, a new warm push run and a new cold run.
- Commits of plan 15-11 up to the head: 7f7f7a4 (pins and citations; no pin moved; two CMake citations
  re-pointed), 30eca94 (companion text: the runner/CMakeLists.txt registration comment and
  docs/profile-limits.md), 00fd12e (zero provisional rows, the zero-row rule with its control, api.md history
  text).

## Local results at the final head

- Full local gate: `caffeinate -s -i sh scripts/gate.sh` at the final head, one-minute load 6.88 at start:
  `[gate] PASS`, `[gate] total 155s`, ctest 121 s, `100% tests passed out of 452`.
- Deferred mutants: plans 15-01, 15-02, 15-06 and 15-07 deferred none; every Phase 15 row was run again at the
  final head with `caffeinate -s -i python3 -B scripts/p10-mutants.py --run <ids>` (load 7.23): all 11 KILLED
  (vid08-pending-start-drop, vid08-end-after-drain-ignore, vid08-busy-clears-at-drain, vid09-noop-refused,
  vid09-detached-colour-legacy, vid10-dest-high-refused, vid10-ldv-element4-legacy, vid10-vsar-raw-writes-acc,
  vid10-acc48-high-preserved, vid10-raster-lft-legacy, vid10-raster-minor-origin). Driver controls in a second
  run: control-equivalent-depth-cap SURVIVED and control-no-compile INVALID, both as expected.
- Digest sweep against the recorded sweep base with the four si-v3 ids as extra head ids:
  `sweep: 2362 shared lines, 0 differences, 370 head-only lines`.
- `repo.provisional-profiles`: `provisional-profiles: PASS (29 registered ids, 4 descriptor 14 ids registered,
  zero rows)`.
- Inventory: 452 names (the planned total; VID-10 was not cut and fix plan 15-13 added three names).

## GATE-05 projection (read-only, latest completed hosted push)

- Run 46953853146 (push of ddeb87f, the plan 15-10 progress head; warm: "Cache hit for:
  binutils-macOS-ARM64-..."): gate-macos 506 s (Gate step 430 s, ctest 316 s, 452 of 452), gate-linux 263 s
  (Gate step 215 s, 452 of 452), both success.
- projection = 506 + 190 = 696 s against 750 s (trigger 720 s)
- The trigger is not met, so no trim plan is required. The commits from ddeb87f to the final head change
  comments, documents and one Python check only (no core, guest or test-registration change), so the warm
  sample stands for the final head.
- Phase 15 hosted seconds (the 34 names labelled phase15, read from the ctest lines of the same run): 19.62 s on
  macOS and 13.07 s on Linux, against the phase ceiling of 60 hosted seconds (not reached). Largest macOS names:
  unit.core.state.v27-dpc.cut-export 2.92 s, unit.core.qrdpq.observe 2.89 s, unit.core.qtri.observe 2.58 s,
  repo.qtri-qualify 2.18 s, repo.qrdpq-qualify 2.07 s.
- The margin is 24 s. Warm gate-macos samples on Phase 15 heads have ranged from 442 to 591 s before this one
  (review R-7), so the cold run, not this projection, decides GATE-05.

## ORCHESTRATOR-ONLY steps (not executor tasks)

The executor of plan 15-11 ran none of these steps. The orchestrator runs them in order between plan 15-11 and
plan 15-12:

1. Push the final head (00fd12eabc26a86b1166d5126ff9a836f43cbf53, with the planning commits after it) to main.
2. Wait for the push run (warm) to be green on both jobs (gate-macos and gate-linux). One rerun of the same head is
   allowed; a second failure gets a numbered fix plan and a new final head.
3. Delete the macOS Binutils cache entry: `gh cache list` to find the `binutils-macOS-ARM64-` key, then
   `gh cache delete <that key>`.
4. Dispatch `ci.yml` on main at that head: `gh workflow run ci.yml --ref main` (workflow_dispatch), and confirm
   the dispatched run's head SHA equals the final head.
5. The cold run counts only if the gate-macos log has the line
   "Cache not found for input keys: binutils-macOS-ARM64-" and a later cache save. A run without it is warm and
   does not count.
6. The value is the gate-macos job duration from the Actions API (startedAt to completedAt) against 750 s; the
   `timeout-minutes: 15` and the 750 s limit are never widened. Above 750 s: one second cold dispatch of the same
   head (delete the cache entry again first), then a numbered trim plan (T0 to T3 only; T4 and T5 are forbidden).
7. Plan 15-12 reads both runs (`gh run view <run> --json jobs` and `gh run view <run> --log --job <job>`).
8. The next free LOG F-id for the projection and cold-run rows is F-147 (no LOG row was written by plan 15-11,
   because a LOG edit after the final head is outside `.planning/`).
