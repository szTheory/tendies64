# Phase 18 wave-2 independent review (negative controls, before continuity, changed-path sanitizer)

Status: in progress. This record re-derives the wave-3 evidence from the
committed tree and the built lanes the harnesses read, records the exact
commands and observed values, and ends with one explicit verdict.

This review covers the QUAL-01 negative controls (plan 18-03), the before
29-ID continuity sweep (plan 18-04), and the changed-path ASan/UBSan subset
(plan 18-05). It is an independent review: the executables were rebuilt and
the suites were re-run against the reviewed tree, not accepted from the
producing plans' narration.

## Reviewed identity

- Reviewed HEAD: `90222ce` (`docs(18-05): complete the changed-path sanitizer
  subset plan`).
- Control evidence: `docs/evidence/phase18-controls.json` at `edb656e` (plan
  18-03), byte-identical to HEAD.
- Before sweep evidence: `docs/evidence/phase18-before-sweep.json` at
  `7a81c0c` (plan 18-04), byte-identical to HEAD.
- Sanitizer evidence: `docs/evidence/phase18-sanitizer.json` at `a49bd03`
  (plan 18-05), byte-identical to HEAD.

## Method and one deviation

The review rebuilt and re-ran the exact lanes the committed harnesses read:
`build/phase17/local` (plain and test-only supervisor/checker plus the Phase
17 test child), `build/phase17/native` (authored noncandidate lane), and
`build/asan-phase18` (the `asan-phase18` preset). It did **not** extract a
separate scratch clone. Deviation from the wave-1 pattern: both suites
hard-code repository-root `build/phase17/...` paths
(`runner/tests/test_phase17_controls.py` lines 26-36), so a scratch
extraction would have exercised a tree the harness does not read. Building
the exact committed-tree lanes is the faithful independent re-exercise;
source identity is pinned by the reviewed HEAD and the per-file hashes below.

## Controls review (QUAL-01, eight classes)

Hash check against HEAD:

```
shasum -a 256 docs/evidence/phase18-controls.json
  -> fe4a4073f6f2b5c2ad2ba745ee1f68cbcdee153f7500eab8546e56de7e6ca9ae
git show HEAD:docs/evidence/phase18-controls.json | shasum -a 256
  -> fe4a4073f6f2b5c2ad2ba745ee1f68cbcdee153f7500eab8546e56de7e6ca9ae
shasum -a 256 fixtures/phase18/case-inventory.json
  -> 80bbbe4f2b88d89dc20e1db90507abaf93548f38d780cb0a2f435dbae55d4315
git show HEAD:fixtures/phase18/case-inventory.json | shasum -a 256
  -> 80bbbe4f2b88d89dc20e1db90507abaf93548f38d780cb0a2f435dbae55d4315
```

Class map: the eight inventory classes and the eight control records are a
one-to-one set; no class is missing or duplicated, and no `observed`
`guest_verdict` is `pass`. The remaining difference is intentional: the map
uses the exercised control ids from `test_phase17_controls.py`, while the
pre-registered inventory named provisional ids for two classes
(`guest-failure` → `controls.real.unsupported-opcode` versus the exercised
`v1-lifecycle:valid-nonpass`; `admission-or-execution-refusal` →
`v1-lifecycle:admission-refusals` versus `v1-admission:refusals`). The
observed outcome classes are identical, so this is a naming difference, not a
coverage gap.

| Class | Observed host | Observed verdict | Stop kind | Pass |
|---|---|---|---|---|
| guest-failure | ok | fail | unsupported | no |
| wrong-output | invalid-report | not-observed | none | no |
| missing-output-or-completion | ok | fail | unsupported | no |
| deterministic-guest-tick-timeout | ok | timeout | guest-bound | no |
| admission-or-execution-refusal | refused | not-observed | refused | no |
| output-overflow | output-overflow | fail | output-overflow | no |
| malformed-report | invalid-report | not-observed | none | no |
| process-or-wall-time-harness-failure | child-exit | fail | unsupported | no |

Build (reviewed tree, `-DT64_WERROR=ON`):

```
cmake -S . -B build/phase17/local -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DT64_WERROR=ON -DT64_ENABLE_PHASE17_LOCAL=ON
cmake --build build/phase17/local --target t64-supervisor t64-result-check \
  t64-supervisor-phase17-test t64-result-check-phase17-test \
  t64-phase17-test-child
cmake -S . -B build/phase17/native -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DT64_WERROR=ON
cmake --build build/phase17/native --target test_real_runner t64-runner-real \
  t64-result-check t64-supervisor t64-supervisor-test
```

All configure/build steps exited 0. The canonical input schedule was written
and checked:

```
printf '%s\n' '{"events":[],"schema":"t64.input","schema_version":1}' \
  > build/phase16/empty.input.json
  -> 54 bytes, sha256 6d5593bc2d95465b44ec7ce7785e5ff7d7d53605de9b039a021bc697d226186d
```

Suites (re-built lanes, fresh evidence directory):

```
python3 -B runner/tests/test_phase17_controls.py --admission-only \
  --evidence-dir build/phase17/local/evidence/phase18
  -> exit 0, "PASS admission-only", 13 refusal cases
python3 -B runner/tests/test_phase17_controls.py --lifecycle-only \
  --evidence-dir build/phase17/local/evidence/phase18
  -> exit 0, "PASS lifecycle-only", 33.42 s
```

The admission suite still runs its refusal cases: the 13 archived
`admission-cases/*/outer.json` reports were re-read and all are
`host_status = refused`, `guest_verdict = not-observed`,
`stop_kind = refused`.

Lifecycle observations were re-read from the fresh archived `outer.json`
reports (not from the suite's exit code):

| Mode | Host | Verdict | Stop | report_valid | guest_ticks / bound | qualifying |
|---|---|---|---|---|---|---|
| valid-nonpass | ok | fail | unsupported | true | 1 / 64 | false |
| output-mismatch | invalid-report | not-observed | none | false | - / 64 | false |
| guest-bound | ok | timeout | guest-bound | true | 64 / 64 | false |
| output-overflow | output-overflow | fail | output-overflow | true | 1 / 64 | false |
| malformed | invalid-report | not-observed | none | false | - / 64 | false |
| truncated | invalid-report | not-observed | none | false | - / 64 | false |
| oversized | invalid-report | not-observed | none | false | - / 64 | false |
| nonzero-exit | child-exit | fail | unsupported | true | 1 / 64 | false |
| signal-exit | child-exit | not-observed | none | false | - / 64 | false |
| wall-timeout | wall-timeout | not-observed | none | false | - / 64 | false |

Guest-bound row: `guest_verdict = timeout`, `stop_kind = guest-bound`,
`progress.guest_ticks = 64 == limits.guest_ticks = 64`, `completion = null`,
`limits.qualifying = false`. It is a non-pass supervisor-level deterministic
timeout, as the plan requires.

Result: pass. Every class reaches its intended class and none yields a pass.
