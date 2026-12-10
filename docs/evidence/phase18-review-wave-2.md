# Phase 18 wave-2 independent review (negative controls, before continuity, changed-path sanitizer)

Status: complete. This record re-derives the wave-3 evidence from the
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

## Before 29-ID continuity sweep

Assertions against `docs/evidence/phase18-before-sweep.json`:

| Field | Observed | Required |
|---|---|---|
| `legacy_profiles` | 29 | 29 |
| `changed_old_profiles` | 0 | 0 |
| `comparison.differences` | 0 | 0 |
| `comparison.shared` | 2763 | > 0 |
| `comparison.head_only` | 0 | 0 |
| `roster.ids` | 29 | 29 |
| `phase15_base.commit` | `00fd12eabc26a86b1166d5126ff9a836f43cbf53` | fixed Phase 15 head |
| `reviewed_head.commit` | `c07a45277e78e4e2ae9c8a6625d01e260074838e` | Phase 18 base |

The Phase 17 receipt is untouched:

```
shasum -a 256 docs/evidence/phase16-prior-sweep.json
  -> ac10c43824795c10a0ccca32a1dc2f7111819668c9ff6025449ee795ed882064
git show HEAD:docs/evidence/phase16-prior-sweep.json | shasum -a 256
  -> ac10c43824795c10a0ccca32a1dc2f7111819668c9ff6025449ee795ed882064
```

`docs/evidence/phase17-prior-sweep.json` is likewise unchanged
(`34b41ee6f803dabaa757bcbe626591110f95415e9fef5aa6ce794a6dec285726` in both
the working tree and HEAD).

Result: pass. The sweep covers all 29 roster IDs with zero changed old
profiles and zero differences, and no sealed receipt moved.

## Changed-path sanitizer review

Record assertions against `docs/evidence/phase18-sanitizer.json`:

| Field | Observed | Required |
|---|---|---|
| `lane.t64_enable_phase17_local` | true | true |
| `lane.t64_werror` | true | true |
| `subset.count` | 13 | 13 |
| `subset.passed` / `subset.failed` | 13 / 0 | 13 / 0 |
| `detection_control.detected` | true | true |
| `claims.hardware_accuracy` / `broad_compatibility` / `visible_video_output` | false / false / false | no overclaim |

The 13 names include `runner.phase17-observe`; the record states the subset
cost and explicitly does not present the historical full-lane cost as this
plan's cost.

Independent rebuild and re-run:

```
cmake --preset asan-phase18
  -> T64_ENABLE_PHASE17_LOCAL:BOOL=ON, T64_WERROR:BOOL=ON, CMAKE_BUILD_TYPE=Debug
cmake --build build/asan-phase18 --target test_classify test_real_controls \
  test_input test_fixture_descriptor test_real_runner sanitizer_fault
ctest --test-dir build/asan-phase18 -N -R '^runner\.phase17-observe$'
  -> 1 test discovered
ctest --test-dir build/asan-phase18 -j4 --no-tests=error --output-on-failure \
  -R '^(unit\.classify|runner\.real-run-v1|runner\.phase17-observe|unit\.core\.phase17-admission|controls\.real\.(empty-halt|empty-bound|wrong-transcript|unsupported-opcode|output-overflow|identity-mismatch|input-partition|source-replaced|open-ipl3-source-replaced))$'
  -> 100% tests passed out of 13, 6.46 s wall
sh scripts/expect-sanitizer.sh build/asan-phase18/core/sanitizer_fault
  -> exit 0, "expected report and nonzero child exit observed; no-report and zero-exit controls rejected", 0.28 s
```

The recorded costs (configure 0.72 s, build 2.9 s, subset 6.32 s, detection
0.13 s) are the producing run's measurements; the replay here measured 6.46 s
and 0.28 s on the same model of dev host. The small spread is host-load
variation, and every value is a measured subset cost, not the ~44-45 s full
lane. The record does not misstate what was run.

Result: pass. The lane enables the Phase 17 local build, the subset is
exactly the 13 named tests at 13/13, and the detection control proves a real
sanitizer failure is recognized.

## Scans

- `sh scripts/pii-scan.sh --tree`: `findings=0`.
- `sh scripts/rights-scan.sh --tree`: clean.
- `sh scripts/check-provenance.sh`: clean.

This record uses repo-relative paths only and contains no private absolute
path, host name, or e-mail address.

## Verdict

Verdict: PASS

All eight QUAL-01 classes reach their intended class with no pass, the
guest-bound timeout is independently confirmed as `timeout`/`guest-bound` at
the bound and non-qualifying, the before sweep is 29 IDs with 0 changed and 0
differences with the Phase 17 receipt byte-identical, and the sanitizer
subset is 13/13 with a working detection control. No blocker was found and no
finding is unowned.

No guest, emulator, hosted run, push, tag, or release was performed by this
review.
