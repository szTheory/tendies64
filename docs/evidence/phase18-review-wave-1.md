# Phase 18 wave-1 independent review (long-form contract, mode, and first qualifying run)

Status: complete. This record contains the independent scratch-clone
re-derivation, the qualifying-receipt checks, the routed findings, and one
explicit verdict.

This record is an independent review of the committed Phase 18 tracer slice
(plan 18-01). It follows from commands and committed source and evidence, not
from the author's narration. It was produced in an ignored scratch clone
extracted with `git archive HEAD`; the shared source tree was not modified.

## Reviewed identity

- Reviewed HEAD: `211ae8c4bdeed07e1199d01009b253a21c81f766`
  (`docs(18-01): complete long-form qualifying contract plan`).
- Phase 18 code base: `c07a45277e78e4e2ae9c8a6625d01e260074838e`
  (`docs(phase-18): add validation strategy`).
- Reviewed functional commits before the planning closeout:
  - `7ffe555` accept the long-form 3,125,000-tick qualifying bound
  - `8cd9499f954882af9305372feb44620ad58209a8` pre-register the contract and
    eight-class inventory
  - `4d87091` add the explicit `--qualifying-long-form` supervisor/child/checker
    mode
  - `944628197f455171de7ac3454dd8ddb58b32e408` preserve one qualifying run
    receipt

## Scratch-clone re-derivation

The reviewed tree was extracted with:

```
mkdir -p build/phase18/review-wave-1
git archive HEAD | tar -x -C build/phase18/review-wave-1
```

No tracked source outside the ignored scratch and build directories was
touched.

### Sealed Phase 16/17 identities (re-hashed in the scratch tree)

| File | Observed sha256 | Required |
|---|---|---|
| `fixtures/phase16/contract.json` | `ac00a0de09ffe5cde68b741a6060b956d346f77a1efb0c2f5bdb59852768940a` | match |
| `fixtures/phase16/run-binding.json` | `c855ddb236b3a3fefb890fa5bfc3c0934c62cc76dd43f5b8d9e6205f07c70b96` | match |
| `fixtures/phase17/run-binding.json` | `dbcc7f2345486867cd3a42b85b517b2d863858faf2274b1636a3f04f081f679c` | match |
| `fixtures/phase17/run-binding.sha256` | `e82634d82c3a05bb041c9ba7c30e9d5dce706350574b8e003cbcb15ae9bf9032` | unchanged |

Result: pass. All three sealed identities equal the pinned values and are
byte-identical to the reviewed tree.

### Pre-registration ordering

Commands and observations:

```
git log --format=%H -1 -- fixtures/phase18/contract.json
  -> 8cd9499f954882af9305372feb44620ad58209a8
git log --format=%H -1 -- docs/evidence/phase18-qualifying-run.json
  -> 944628197f455171de7ac3454dd8ddb58b32e408
git merge-base --is-ancestor 8cd9499 9446281
  -> exit 0 (contract commit IS an ancestor of the qualifying-run receipt commit)
```

The preflight receipt (`docs/evidence/phase18-preflight.json`, candidate
invocation 1 of 2) is in the same post-contract commit `9446281`, so both the
preflight and the recorded run are descendants of the contract commit.

The contract's 50 ms arithmetic is self-contained and pre-registered:
`62,500,000 Hz` model RSP clock, `16 ns` per tick, `50,000,000 ns / 16 ns =
3,125,000` ticks. The contract records the Phase 17 diagnostic completion
(`1,124,127` ticks, `17.986 ms`) as a measured reference only; the bound is the
exact quotient of the stated target, not a value fitted to the Phase 18 run.
The bound is also below the pre-existing `4,000,000`-tick long cap.

Result: pass.

### Parser suite (scratch build)

```
cmake -S build/phase18/review-wave-1 -B build/phase18/review-wave-1-build \
  -G Ninja -DCMAKE_BUILD_TYPE=Release -DT64_WERROR=ON
cmake --build build/phase18/review-wave-1-build --target test_real_run_v1
ctest --test-dir build/phase18/review-wave-1-build --no-tests=error \
  --output-on-failure -R '^runner\.real-run-v1$'
```

Observed: `1/1 Test #414 runner.real-run-v1 ... Passed 0.01 sec`, 100% tests
passed; the binary prints `1..106` (106 cases). The five new long-form cases
are present: the constant equals `3,125,000`, a 3,125,000 qualifying pass is
accepted, a 3,125,000 pass without completion is rejected, and both
qualifying-run `allow_*` flags are rejected.

Result: pass.

### Long-form source wiring (read from the `c07a452..HEAD` diff)

The long-form selector is wired at every site the plan names:

- `runner/t64_supervisor.c`: `--qualifying-long-form` parse (mutually exclusive
  with `--diagnostic`, refused outside `--real-run-v1` and in test mode); the
  binding requires `bound == T64_REAL_RUN_V1_GUEST_TICKS_LONGFORM` (3,125,000);
  the expected-init dispatch selects the long-form factory; the child argv
  carries the flag; both internal checker call sites forward `long_form`.
- `runner/t64_real.c`: the production child parses
  `--qualifying-long-form` (requires `--real-run-v1`, refuses `--diagnostic`)
  and selects the long-form expected init at both expected-init sites.
- `runner/t64_result_check.c`: the standalone checker accepts both long-form
  argv shapes (report only, and report/child/capture) and selects the
  long-form expected init.
- `runner/t64_phase17_observe.c`: `t64_phase18_expected_init_longform`
  delegates to the single `expected_init_from` factory with
  `(qualifying=true, allow_longer=false, 3125000, 30000)`, so the sealed
  Phase 17 pins are not duplicated.
- `runner/t64_real_run_v1.c`: the qualifying clause of `expected_valid`
  accepts exactly `600000` or `3125000` and still refuses both `allow_*` flags
  on any qualifying run.
- Row cap: the `real_run_mode` guard is widened to exempt only
  `long_form && bound == 3,125,000`. The live `--real-run-v1` path additionally
  constrains the bound through the explicit binding rule and the child's
  parse-time ceiling (`4,000,000`), and the expected init fixes the bound at
  `3,125,000`.

Result: pass.

## Findings

No blocking finding was identified in the tracer code or the pre-registered
identity chain.

Non-blocking observations (no action required by this plan; recorded so they
are not silently dropped):

1. The widened row-cap exemption in `runner/t64_real_run_mode` is consistent
   with the pre-existing branch there, but `--real-run-v1` dispatch enters
   `real_phase17_supervise`, not `real_run_mode`. The bound safety invariant
   still holds in the live path via the binding rule, the long-form expected
   contract, and the child parse ceiling. This is a redundancy, not a defect;
   any cleanup belongs to a later plan, not this review.
2. The preflight (candidate invocation 1) did not retain its child report and
   capture because it did not set `T64_REAL_KEEP_WORKSET`; its receipt records
   that limitation explicitly and preserves the validated outer result. This
   is disclosed honestly, so it is not a blocker for the tracer review.

## Qualifying-receipt checks

Source: `docs/evidence/phase18-qualifying-run.json` (sha256
`4dda7fab4f4f4255eb29e96bbf61eaec65317d01d527fa73577acd8a7b69800f` for the
referenced run result is recorded inside; the receipt itself is committed as
shown above).

| Check | Observed in the receipt | Required | Result |
|---|---|---|---|
| host status | `observations.host_status = ok` | ok | pass |
| report valid | `observations.report_valid = true` | true | pass |
| guest verdict | `observations.guest_verdict = pass` | pass | pass |
| qualifying | `qualifying = true` | true | pass |
| break code | `observations.break_code = 13` | 13 | pass |
| transcript bytes / sha | `23` / `96d7cb0584792a14719128b35d2ce224367d1ad6c395daf21d9c2a6a88a18563` | 23 / `96d7cb05…` | pass |
| transcript text | `tendies64 libdragon 21\n` (contract expected) | exact | pass |
| guest bound / ticks | `3125000` / `1124127` | bound 3,125,000, completion below it | pass |
| completion pc / opcode | `ffffffff8000e9a8` / `000d000d` | sealed pins | pass |

The exact transcript text is the contract's pre-registered expected literal;
the run receipt records its byte count and digest, and both match.

Candidate-invocation accounting is honest: `candidate_invocations = 2` at the
receipt top level, with `invocation_count = 1` under
`invocation_count_scope = "recorded-run"`. The preflight is labelled
"candidate invocation 1 of 2" in `docs/evidence/phase18-preflight.json`
(sha256 `60e293712e6596c0fcf490f28666e3e608b0111ca36077c95801044670d9364c`,
matching the receipt's recorded digest), and the recorded run is candidate
invocation 2.

Both wrong-direction launches are recorded as refused with zero guest ticks:

| Direction | Recorded outcome |
|---|---|
| `--qualifying-long-form --bound 600000` | `host_status = refused`, `guest_verdict = not-observed`, `stop_kind = refused`, `guest_ticks = 0` |
| no flag with `--bound 3125000` | `host_status = refused`, `guest_verdict = not-observed`, `stop_kind = refused`, `guest_ticks = 0` |

The standalone checker accepted the long-form report
(`standalone_checker.classification = ok`, exit 0).

## Sealed-path and diagnostic-path integrity

```
git diff --stat c07a452..HEAD -- fixtures/phase16 fixtures/phase17
  -> (empty)
```

No Phase 16/17 fixture and no `fixtures/phase17/run-binding.sha256` changed
between the Phase 18 base and the reviewed HEAD. The sealed `600000` constant
(`T64_REAL_RUN_V1_GUEST_TICKS`), the `4,000,000` long cap, and the three valid
expected-init modes (sealed / diagnostic / long-form) are unchanged in
behavior for their existing callers; the long-form mode is additive.

## Scans

- `sh scripts/pii-scan.sh --tree`: `findings=0`.
- `sh scripts/rights-scan.sh --tree`: clean (no findings).
- `sh scripts/check-provenance.sh`: clean.

The record uses repo-relative paths only and contains no private absolute
path, host name, or e-mail address.

## Verdict

Verdict: PASS

The tracer's pre-registration ordering, sealed identities, parser behavior,
long-form wiring, refusal directions, and preserved candidate-invocation
accounting are independently re-derived and consistent. No blocker was found;
the two observations above are non-blocking and are routed to this record for
later cleanup rather than hidden.

No guest, emulator, hosted run, push, tag, or release was performed by this
review.
