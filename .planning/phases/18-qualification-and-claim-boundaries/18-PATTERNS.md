# Phase 18: Qualification and Claim Boundaries - Pattern Map

**Mapped:** 2026-12-10
**Files analyzed:** 22 (17 definite, 5 discretionary/optional)
**Analogs found:** 22 / 22 (all are in-tree; most modified files extend an existing branch in the same file)

**Read this first:** every analog path below is git-tracked source (checked with
`git ls-files -- <path>` this session). No gitignored build/install mirror is named.
New files have no tracked counterpart because they do not exist yet; the analog named
for each is tracked.

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|-------------------|------|-----------|----------------|---------------|
| `fixtures/phase18/contract.json` (new) | config/fixture | static contract | `fixtures/phase16/contract.json` | exact |
| `fixtures/phase18/run-binding.json` (new, optional) | config/fixture | static binding | `fixtures/phase17/run-binding.json` | exact |
| `runner/t64_real_run_v1.h` (modify) | library header | request-response | same file, sealed constants + expected struct | exact (in-place extension) |
| `runner/t64_real_run_v1.c` (modify) | parser/validator | request-response | same file, `expected_valid` + `report_valid_model` | exact (in-place extension) |
| `runner/t64_phase17_observe.c` (modify) | service/factory | transform | same file, `expected_init_from` + diagnostic entry point | exact (in-place extension) |
| `runner/t64_supervisor.c` (modify) | controller/CLI | request-response | same file, `--diagnostic` parse + binding + row-cap branches | exact (in-place extension) |
| `runner/t64_real.c` (modify) | runner child CLI | request-response | same file, option parse and `run_phase17_v1` expected-init selection | exact (in-place extension) |
| `runner/t64_result_check.c` (modify) | utility/checker | request-response | same file, `cmd_real_run_v1` + `--diagnostic` argv | exact (in-place extension) |
| `runner/t64_phase17_test_child.c` (modify) | test utility | event-driven / report emission | same file, existing mode switch | exact (in-place extension) |
| `runner/tests/test_real_run_v1.c` (modify) | test | unit | same file, diagnostic-bound test block | exact (in-place extension) |
| `runner/tests/test_phase17_controls.py` (modify) | test harness | batch / integration | same file, `run_v1_authored_lifecycle_controls` | exact (in-place extension) |
| `scripts/check-phase18-receipt.py` (new) | utility/validator | batch / transform | `scripts/check-installed-case-map.py` (shape) + `scripts/check-base-evidence.py` (strict schema) | role-match (strong) |
| `docs/evidence/phase18-qualification.json` (new) | evidence receipt | static | `docs/evidence/phase17-attempt-12.json` | role-match |
| `docs/evidence/phase18-qualification-status.md` (new) | docs/status note | static | `docs/evidence/phase17-attempt-12-status.md` | exact |
| `docs/evidence/phase18-before-sweep.json` (new) | evidence receipt | static | `docs/evidence/phase17-prior-sweep.json` | exact |
| `docs/evidence/phase18-after-sweep.json` (new) | evidence receipt | static | `docs/evidence/phase17-prior-sweep.json` | exact |
| `docs/claims/v14.md` (new) | docs/claim | static | `docs/claims/v13.md` | exact |
| `docs/profile-limits.md` (modify) | docs | static | same file, si-v3 section + limits table | exact (in-place extension) |
| `docs/spec/state-container.md` (modify) | docs | static | same file, state-27 reachability sentence | exact (in-place correction) |
| `docs/evidence/phase17-attempt-12-status.md` (modify) | docs | static | same file, "What this does and does not establish" | exact (in-place correction) |
| `scripts/digest-sweep.py` (modify) | utility | batch | same file, `portable_receipt` + argparse | exact (in-place extension) |
| `CMakePresets.json` (modify, optional) | build config | static | same file, `asan` preset | exact |
| `runner/CMakeLists.txt` (modify, optional) | build config | static | same file, `repo.claim-wording` registration | exact |
| `docs/ci-reviews/LOG.md` (modify at close) | evidence ledger | append-only | same file, Runs table + `scripts/ci-review.sh --append` | exact |
| `scripts/preflight.sh` (modify, optional) | utility/CI | batch | same file, `pf_docker_ready` / `lc_container` / `pf_skip` | exact |

## Pattern Assignments

### `fixtures/phase18/contract.json` (config/fixture, static contract)

**Analog:** `fixtures/phase16/contract.json` (tracked; 122 lines)

The Phase 16 contract is the in-tree shape for "independent expected values authored
before the run, with the inventory excluded from this file". Copy its top-level
organization and its explicit exclusion hook.

**Header / independent-expectation pattern** (lines 1-20):

```json
{
  "schema": "t64.phase16-first-run-contract",
  "schema_version": 1,
  "expected": {
    "assertion": {
      "lhs": 3,
      "operator": "multiply",
      "rhs": 7,
      "result": 21,
      "derivation": "Independent hand arithmetic: 3 groups of 7 equal 21."
    },
    "transcript": "tendies64 libdragon 21\n",
    "bytes": 23,
    "sha256": "96d7cb0584792a14719128b35d2ce224367d1ad6c395daf21d9c2a6a88a18563",
    "source": "Independent literal and hand arithmetic authored before guest execution; not derived from a runner observation."
  },
```

**Explicit inventory exclusion** (end of file, verified in `contract.json`):

```json
"attempt_policy": {
  ...
  "excluded_cases": [
    "Phase 18 qualification controls are outside this inventory."
  ]
}
```

Phase 18's contract must be additive: a new `schema` such as
`t64.phase18-qualification-contract`, a pre-registered 50 ms target and
3,125,000-tick bound, the same Phase 17 pins, and a `case_inventory` section
covering the eight classes. It must not restate or reuse the Phase 16 two-case
inventory. The `limits` shape to mirror is `fixtures/phase16/contract.json:124-127`:

```json
"limits": {
  "guest_tick_cap": 600000,
  "watchdog_ms": 30000
}
```

For Phase 18 write `guest_tick_cap: 3125000` **and** keep the 600,000 interactive
cap named separately as the non-qualifying runner capability limit.

---

### `fixtures/phase18/run-binding.json` (config/fixture, static binding)

**Analog:** `fixtures/phase17/run-binding.json` (tracked; 140 lines)

Copy the identity-chain shape, including the sealed Phase 16 hashes and the
profile/ROM/build fields. Do not edit the analog.

**Identity chain pattern** (lines 1-24):

```json
{
  "schema": "t64.phase17-run-binding",
  "schema_version": 1,
  "artifact_id": "phase16-libdragon-guest",
  "profile": {
    "id": "ntsc-cart-4m-libdragon-fontfree-v1",
    "sha256": "ee17212605ba22f9237c6499d2a13cbbc701f272ffd4b55ca5bf632fa5d943e1"
  },
  "phase16": {
    "manifest_sha256": "7163ac97f7972fc270d960d9b2d76bd3a99f86ee9e2c409e11c9b51747b5ace8",
    "run_binding_sha256": "c855ddb236b3a3fefb890fa5bfc3c0934c62cc76dd43f5b8d9e6205f07c70b96",
    "contract_sha256": "ac00a0de09ffe5cde68b741a6060b956d346f77a1efb0c2f5bdb59852768940a",
    "rights_ledger_sha256": "fe71949f6409dafe2cb252fff7bad58a40914785f286620d2b34400cd02dd4e9"
  },
```

**Bound identity pattern** (lines 93-100 and 124-127 show the same completion /
limits shape used by the contract). For Phase 18 the binding should reference
`fixtures/phase16/run-binding.json` (sha256 `c855ddb2…`), `fixtures/phase16/contract.json`
(sha256 `ac00a0de…`), `fixtures/phase17/run-binding.json` / `.sha256`
(`dbcc7f23…`), and the new `fixtures/phase18/contract.json`; it must not contain
edited copies of the sealed files.

---

### `runner/t64_real_run_v1.h` (library header, request-response) and `.c` (parser/validator)

**Analog:** the same files. This is an additive extension, not a copy of a different module.

**Sealed constants to leave byte-identical** (`runner/t64_real_run_v1.h:21-23`):

```c
#define T64_REAL_RUN_V1_GUEST_TICKS UINT64_C(600000)
#define T64_REAL_RUN_V1_GUEST_TICKS_LONG_CAP UINT64_C(4000000)
#define T64_REAL_RUN_V1_WALL_MS UINT64_C(30000)
```

Add one new constant beside them, taking the name from planner discretion:

```c
#define T64_REAL_RUN_V1_GUEST_TICKS_LONGFORM UINT64_C(3125000)
```

**Expected struct to extend, not replace** (`runner/t64_real_run_v1.h:239-259`):

```c
typedef struct {
  t64_real_run_v1_identity identity;
  bool qualifying;
  bool allow_shorter_nonqualifying_bound;
  /* Caller-config only, never serialized: a longer (diagnostic) bound above
   * T64_REAL_RUN_V1_GUEST_TICKS, up to T64_REAL_RUN_V1_GUEST_TICKS_LONG_CAP,
   * is accepted only when this is true and qualifying is false. */
  bool allow_longer_nonqualifying_bound;
  uint64_t guest_bound;
  uint64_t wall_ms;
  ...
} t64_real_run_v1_expected;
```

**Qualifying predicate to widen** (`runner/t64_real_run_v1.c:259-280`). The
current rule accepts exactly one qualifying bound:

```c
if (expected == NULL || !identity_valid(&expected->identity) ||
    expected->wall_ms != T64_REAL_RUN_V1_WALL_MS ||
    expected->guest_bound == 0u ||
    expected->guest_bound > T64_REAL_RUN_V1_GUEST_TICKS_LONG_CAP ||
    (expected->qualifying &&
     (expected->guest_bound != T64_REAL_RUN_V1_GUEST_TICKS ||
      expected->allow_shorter_nonqualifying_bound ||
      expected->allow_longer_nonqualifying_bound)) ||
    (!expected->qualifying &&
     expected->guest_bound < T64_REAL_RUN_V1_GUEST_TICKS &&
     !expected->allow_shorter_nonqualifying_bound) ||
    ...
```

Make the qualifying clause a disjunction over the two qualifying bounds while
keeping both `allow_*` flags refused on any qualifying run. Do not alter the
non-qualifying clauses.

**Pass invariant that keeps diagnostic/long-form honest** (`runner/t64_real_run_v1.c:1203-1221`):

```c
if (report->verdict == T64_REAL_RUN_V1_VERDICT_PASS &&
    (!expected->qualifying ||
     report->host_status != T64_REAL_RUN_V1_HOST_OK ||
     !report->report_valid || !process_exit_zero ||
     !full_pass_evidence(...))) {
  return false;
}
if (report->verdict == T64_REAL_RUN_V1_VERDICT_TIMEOUT &&
    (report->host_status != T64_REAL_RUN_V1_HOST_OK ||
     !report->report_valid || !process_exit_zero ||
     !report->progress_known ||
     report->guest.stop_kind != T64_REAL_RUN_V1_STOP_GUEST_BOUND ||
     report->guest_ticks != report->guest_bound ||
     report->guest.has_completion)) {
  return false;
}
```

The long-form mode is `qualifying = true`, so it can pass only through this
branch; the `--diagnostic` path (`qualifying = false`) can never pass.

---

### `runner/t64_phase17_observe.c` (service/factory, transform)

**Analog:** the same file, `expected_init_from` (lines 299-412).

The factory already takes `(qualifying, allow_longer, guest_bound, wall_ms)` and
sets every Phase 17 pin. Add a named long-form entry point instead of duplicating
the pins.

**Factory signature and pin assignment** (lines 299-301 and 358-366):

```c
static bool expected_init_from(t64_real_run_v1_expected *expected,
                               bool qualifying, bool allow_longer,
                               uint64_t guest_bound, uint64_t wall_ms) {
  ...
  expected->qualifying = qualifying;
  expected->allow_longer_nonqualifying_bound = allow_longer;
  expected->guest_bound = guest_bound;
  expected->wall_ms = wall_ms;
  expected->expected_log = expected_log;
  expected->expected_log_bytes = T64_PHASE17_RUN_EXPECTED_LOG_BYTES;
  (void)snprintf(expected->expected_log_sha256,
                 sizeof expected->expected_log_sha256, "%s",
                 T64_PHASE17_RUN_EXPECTED_LOG_SHA256);
```

**Existing entry points to mirror** (lines 402-412):

```c
bool t64_phase17_expected_init(t64_real_run_v1_expected *expected) {
  return expected_init_from(expected, true, false, T64_REAL_RUN_V1_GUEST_TICKS,
                            T64_REAL_RUN_V1_WALL_MS);
}

bool t64_phase17_expected_init_diagnostic(t64_real_run_v1_expected *expected,
                                          uint64_t guest_bound) {
  return expected_init_from(expected, false,
                            guest_bound > T64_REAL_RUN_V1_GUEST_TICKS,
                            guest_bound, T64_REAL_RUN_V1_WALL_MS);
}
```

Add, for example:

```c
bool t64_phase18_expected_init_longform(t64_real_run_v1_expected *expected) {
  return expected_init_from(expected, true, false,
                            T64_REAL_RUN_V1_GUEST_TICKS_LONGFORM,
                            T64_REAL_RUN_V1_WALL_MS);
}
```

The Phase 17 pins are unchanged: prepared entry `0xffffffffa4000040`,
transcript `tendies64 libdragon 21\n` (23 bytes, sha `96d7cb05…`),
completion PC `0xffffffff8000e9a8`, opcode `000d000d`, break 13.

---

### `runner/t64_supervisor.c` (controller/CLI, request-response)

**Analog:** the same file. Add a third mutually exclusive mode, do not turn the
`diagnostic` bool into an inference.

**Bound default and ceiling** (lines 1043-1058):

```c
if (!bad && a->bound == 0u) {
#ifdef T64_ENABLE_PHASE17_LOCAL
  a->bound = a->real_run_v1 ? T64_REAL_RUN_V1_GUEST_TICKS
                            : REAL_GUEST_TICKS;
#else
  a->bound = REAL_GUEST_TICKS;
#endif
} else if (!bad && a->bound > T64_REAL_GUEST_TICKS_CEILING) {
  bad = 1;
}
```

**Three-way selection rules to extend** (lines 1072-1101):

```c
if (!bad && a->diagnostic && !a->real_run_v1) bad = 1;
...
bad_binding = a->profile == NULL ||
    strcmp(a->profile, T64_PHASE17_RUN_PROFILE_ID) != 0 ||
    (!a->diagnostic && a->bound != T64_REAL_RUN_V1_GUEST_TICKS) ||
    (a->diagnostic &&
     (a->bound <= T64_REAL_RUN_V1_GUEST_TICKS ||
      a->bound > T64_REAL_RUN_V1_GUEST_TICKS_LONG_CAP)) ||
    a->wall_ms != T64_REAL_RUN_V1_WALL_MS ||
    a->fixture_id == NULL ||
    strcmp(a->fixture_id, "phase16-libdragon-guest") != 0 ||
    ...
```

The new mode (planner chooses the name, e.g. `--qualifying-long-form`) must be
mutually exclusive with `--diagnostic`, require `--bound 3125000`, and keep the
same profile/fixture/input/wall checks. Test both refusal directions: no flag +
3,125,000 refused, and flag + 600,000 refused.

**Expected-init dispatch to extend** (lines 1382-1398):

```c
static int real_phase17_expected_init(t64_real_run_v1_expected *expected,
                                      int diagnostic, uint64_t bound) {
#ifdef T64_PHASE17_TESTING
  (void)diagnostic;
  (void)bound;
  return t64_phase17_test_expected_init(expected) ? 1 : 0;
#else
  if (diagnostic && bound > 0u) {
    return t64_phase17_expected_init_diagnostic(expected, bound) ? 1 : 0;
  }
  (void)bound;
  return t64_phase17_expected_init(expected) ? 1 : 0;
#endif
}
```

**Row-cap guard to bypass only for the exact long-form contract** (lines 2646-2655):

```c
if (!args->diagnostic &&
    args->bound > t64_real_fixture_tick_cap(fixture_identity)) {
  /* The per-row cap is checked only after the fixture is identified: the
   * parse-time bound is the ceiling, and only a named long row may use it.
   * A diagnostic measurement may exceed the qualifying row cap up to the
   * parse-time ceiling; the row cap stays the qualifying admission cap. */
  (void)real_write_prelaunch(args->result, "harness-error", "refusal",
                             "refused", args->bound);
  goto cleanup;
}
```

Do not raise the generated row cap (`scripts/build-phase17-fixture.py:702`
enforces `0 < cap <= 600000`) and do not edit `fixtures/phase17/run-binding.json`.

---

### `runner/t64_result_check.c` (utility/checker, request-response)

**Analog:** the same file, `cmd_real_run_v1` and its argv dispatch.

**Expected-init selection** (lines 2104-2125):

```c
static int cmd_real_run_v1(const char *report_path, const char *child_path,
                           const char *capture_path, bool diagnostic,
                           uint64_t bound) {
  ...
#ifdef T64_PHASE17_TESTING
  (void)diagnostic;
  (void)bound;
  if (!t64_phase17_test_expected_init(&expected) ||
#else
  if ((diagnostic
           ? !t64_phase17_expected_init_diagnostic(&expected, bound)
           : !t64_phase17_expected_init(&expected)) ||
#endif
      !load_input(report_path, T64_REAL_RUN_V1_MAX_BYTES, &report,
                  &report_length)) {
```

**Argv dispatch to mirror** (lines 2196-2220):

```c
#ifdef T64_ENABLE_PHASE17_LOCAL
  if (strcmp(argv[1], "real-run") == 0 && argc == 3 && argv[2][0] != '-') {
    return cmd_real_run_v1(argv[2], NULL, NULL, false, 0u);
  }
  ...
  if (strcmp(argv[1], "real-run") == 0 && argc == 5 &&
      strcmp(argv[2], "--diagnostic") == 0 && argv[4][0] != '-') {
    uint64_t bound = 0u;
    if (real_run_parse_bound(argv[3], &bound)) {
      return cmd_real_run_v1(argv[4], NULL, NULL, true, bound);
    }
    return usage();
  }
  ...
#endif
```

Add a long-form argv shape (with and without child/capture) and a matching
`cmd_real_run_v1` branch selected by an explicit mode value; the standalone
checker must accept the long-form report and still refuse a pass on the
diagnostic/non-qualifying variants.

---

### `runner/t64_phase17_test_child.c` (test utility, report emission)

**Analog:** the same file's mode switch (lines 47-125).

**Existing mode shape** (lines 70-125, abridged to the load-bearing structure):

```c
if (mode == NULL) mode = "valid-nonpass";
if (strcmp(mode, "wall-timeout") == 0) {
  if (write_pid_file() != 0) return 65;
  for (;;) pause();
}
if (strcmp(mode, "malformed") == 0) {
  (void)write_all(STDERR_FILENO, short_capture, sizeof short_capture - 1u);
  return write_all(STDOUT_FILENO, "{bad", 4u) == 0 ? 0 : 66;
}
...
memset(&child, 0, sizeof child);
child.identity = expected.identity;
child.guest_bound = expected.guest_bound;
child.progress_known = true;
child.guest_ticks = 1u;
child.retired = 1u;
child.guest.stop_kind = T64_REAL_RUN_V1_STOP_UNSUPPORTED;
...
if (!t64_real_run_v1_write_child(&child, &expected, report, sizeof report,
                                &report_length)) {
  return 68;
}
```

Add a `guest-bound` branch that sets:

```c
child.guest.stop_kind = T64_REAL_RUN_V1_STOP_GUEST_BOUND;
child.guest_ticks = expected.guest_bound;
child.retired = expected.guest_bound;   /* or the nearest valid shape */
child.guest.has_completion = false;
```

and writes a valid child report plus a capture whose digest matches, so the
supervisor records `host=ok`, `verdict=timeout`, and the inventory asserts it is
**not** `pass`. This is the new supervisor-level deterministic timeout control
the parser-level `spin`/`empty-bound` cases do not provide.

---

### `runner/tests/test_real_run_v1.c` (test, unit)

**Analog:** the same file, especially `expected_init` (lines 119-162) and the
diagnostic-bound block (lines 1175-1266).

**Fixture constructor to extend** (lines 132-137):

```c
expected->qualifying = true;
expected->guest_bound = T64_REAL_RUN_V1_GUEST_TICKS;
expected->wall_ms = T64_REAL_RUN_V1_WALL_MS;
expected->expected_log = transcript;
expected->expected_log_bytes = sizeof transcript - 1u;
```

**Existing diagnostic tests to mirror** (lines 1233-1265):

```c
{
  t64_real_run_v1_expected qualifying;
  expected_init(&qualifying);
  qualifying.allow_longer_nonqualifying_bound = true;
  check("rejects a qualifying expected with the longer flag",
        !read_expected_log(positive_literal, sizeof positive_literal - 1u,
                           &qualifying, &report));
  expected_init(&qualifying);
  qualifying.guest_bound = T64_REAL_RUN_V1_GUEST_TICKS + UINT64_C(10000);
  check("rejects a qualifying expected with a longer bound",
        !read_expected_log(positive_literal, sizeof positive_literal - 1u,
                           &qualifying, &report));
}
```

Add cases for: the long-form constant value (3,125,000), a long-form report
accepted as a valid pass when the child completes with break 13, a long-form
report with `verdict=pass` but no completion rejected, and both bounds still
rejected when `allow_*` flags are set. Use the existing `replace_once` helper
(lines 164-191) to mutate canonical literals rather than hand-writing JSON.

---

### `runner/tests/test_phase17_controls.py` (test harness, batch/integration)

**Analog:** the same file, `run_v1_authored_lifecycle_controls` (lines 326-481).

**Mode matrix and supervisor invocation** (lines 341-381):

```python
modes = (
    ("valid-nonpass", "ok", True, "fail", "unsupported"),
    ("malformed", "invalid-report", False, "not-observed", "none"),
    ("truncated", "invalid-report", False, "not-observed", "none"),
    ("oversized", "invalid-report", False, "not-observed", "none"),
    ("output-mismatch", "invalid-report", False, "not-observed", "none"),
    ("output-overflow", "output-overflow", True, "fail", "output-overflow"),
    ("nonzero-exit", "child-exit", True, "fail", "unsupported"),
    ("signal-exit", "child-exit", False, "not-observed", "none"),
    ("wall-timeout", "wall-timeout", False, "not-observed", "none"),
)
...
command = [
    str(stage / "t64-supervisor"), "--real-run-v1-test",
    "--identity", "real", "--result", str(result_path),
    "--meta", str(meta_path), "--work-dir", str(work),
    "--wall-ms", "30000", "--bound", "64", "--log-limit", "4096",
    ...
]
env["T64_PHASE17_TEST_CHILD_MODE"] = mode
```

**Assertion pattern** (lines 404-433):

```python
outer = json.loads(result_path.read_text(encoding="utf-8"))
require(outer["host"]["status"] == host, ...)
require(outer["host"]["report_valid"] is report_valid, ...)
require(outer["guest"]["verdict"] == verdict and
        outer["guest"]["stop_kind"] == stop_kind, ...)
...
if host not in ("ok",):
    require(outer["guest"]["verdict"] != "pass", ...)
```

Add `("guest-bound", "ok", True, "timeout", "guest-bound")` to the modes and a
branch asserting `outer["lint"]`/limits show the non-qualifying binding and
`verdict != "pass"`. Add the exact command and observed class to the Phase 18
case inventory. Keep the script runnable with
`--lifecycle-only --evidence-dir build/phase17/local/evidence/phase18`.

**Eight-class mapping the inventory must record** (from the existing controls):

| Class | Existing control / command basis | New work in Phase 18 |
|---|---|---|
| Guest failure | `valid-nonpass` (`unsupported`) + `controls.real.unsupported-opcode` | record command + class |
| Wrong output | `output-mismatch` + parser transcript digest mismatch | record |
| Missing output/completion | `valid-nonpass` no completion + invalid-report cases | record |
| Deterministic guest-tick timeout | parser `spin`/`empty-bound` | **add `guest-bound` supervisor case** |
| Admission/execution refusal | `wrong-profile`, `wrong-fixture-*`, `wrong-input-*`, malformed ROM | record |
| Output overflow | `output-overflow` + `controls.real.output-overflow` | record |
| Malformed report | `malformed`, `truncated`, `oversized`, `output-mismatch` | record |
| Process/wall failure | `nonzero-exit`, `signal-exit`, `wall-timeout` | record |

---

### `scripts/check-phase18-receipt.py` (utility/validator, batch/transform)

**Primary analog (checker shape, selftest, seeded mutations):** `scripts/check-installed-case-map.py` (tracked; 217 lines).
**Secondary analog (strict unknown-key JSON schema):** `scripts/check-base-evidence.py` (tracked; 1361 lines).

Copy the checker conventions from the docstring through `main`:

**Docstring + usage conventions** (`check-installed-case-map.py:1-40`):

```python
#!/usr/bin/env python3
"""Case-to-CTest map of the installed consumer ...
Usage: check-installed-case-map.py [--build DIR] [--selftest]
  --build DIR   the configured build tree (default build/gate)
  --selftest    first run the seeded cases of compare(): each seeded defect
                must be reported with its own rule, the clean case with none
Exit: 0 clean, 1 findings or a failed seeded case, 2 usage error or a missing
tool or tree. Standard library only; run with `python3 -B`.
"""
```

**Seeded-defect selftest pattern** (`check-installed-case-map.py:144-179`):

```python
# One seeded defect per case: (label, listed, file, registered, rule that must
# be reported, or None for the clean case).
def seed_cases():
    ...
    return [
        ("clean", cases, cases, names, None),
        ("binary-extra-case", ..., "LISTED-NOT-IN-FILE"),
        ...
    ]

def selftest():
    failures = 0
    for label, listed, file_cases, registered, want in seed_cases():
        rules = {rule for rule, _ in compare(listed, file_cases, registered)}
        ok = (not rules) if want is None else (want in rules)
        ...
    return failures
```

**Strict schema + exact-key rejection pattern** (`check-base-evidence.py:658-703`):

```python
def validate_public_schema(receipt: object) -> None:
    """Reject unapproved public fields and aliases before any evidence is read."""
    exact(receipt, PUBLIC_RECEIPT_KEYS)
    _privacy_scan(receipt)
    if (receipt.get("schema") != "t64.phase06.final-evidence" or
            type(receipt.get("schema_version")) is not int or receipt["schema_version"] != 1 or
            ...
```

**Main/exit-code pattern** (`check-base-evidence.py:1337-1357`):

```python
def main(argv=None) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    modes = parser.add_mutually_exclusive_group(required=True)
    ...
    try:
        ...
        print(json.dumps(result, sort_keys=True, separators=(",", ":")))
        return 0
    except (OSError, Refusal, ValueError):
        print("BASE evidence refused", file=sys.stderr)
        return 2
```

The new checker must: require exact keys (unknown/duplicate refused), validate
every digest/length field, validate the eight-class inventory (all classes
present and each observed outcome matches), validate before/after sweep receipts
(29 legacy profiles, zero changed identities), validate the local-only lane and
separately labelled hosted run IDs, and reject absolute/private paths. Add a
`--selftest` that seeds one defect per rule.

---

### `docs/evidence/phase18-qualification.json` (evidence receipt, static)

**Analog:** `docs/evidence/phase17-attempt-12.json` (tracked; 145 lines).

Copy the portable-receipt shape and its separation of verdicts. Key blocks:

**Top-level status separation** (lines 1-26):

```json
{
  "schema": "t64.phase17-attempt",
  "schema_version": 1,
  "attempt_id": "phase17-attempt-12",
  "status": "completion-diagnostic",
  "diagnostic": true,
  "qualifying": false,
  "phase17_pass_claim": false,
  ...
  "host_status": "ok",
  "report_valid": true,
  "guest_verdict": "fail",
  "guest_tick_cap": 2000000,
  "wall_ms": 30000,
  "completion_tick": 1124127,
```

**Canonical observations and transcript** (lines 36-99):

```json
"guest_progress": {
  "guest_ticks": "1124127",
  "retired": "1124020",
  "trace_lost": false,
  "milestones": [
    { "name": "prepared-ipl3-entry", "pc": "ffffffffa4000040", "tick": "0" },
    ...
  ],
  "elf_entry_reached": true,
  "completion_break_reached": true
},
"transcript": {
  "bytes": 23,
  "sha256": "96d7cb0584792a14719128b35d2ce224367d1ad6c395daf21d9c2a6a88a18563",
  "text": "tendies64 libdragon 21\n",
  "expected_sha256": "96d7cb05...",
  "matches": true
},
```

**Identity and artifact hashes** (lines 106-130):

```json
"standalone_checker": {
  "command": "build/phase17/local/runner/t64-result-check real-run --diagnostic 2000000 ...",
  "exit_code": 0,
  "classification": "ok"
},
"artifacts": { "result_json_sha256": "...", "child_report_sha256": "...", "capture_sha256": "..." },
"identity": {
  "binding_sha256": "dbcc7f23...",
  "profile_id": "ntsc-cart-4m-libdragon-fontfree-v1",
  "rom_sha256": "bdc226f0...",
  ...
}
```

Phase 18's receipt should extend this with: the exact supervisor argv and mode
selectors, guest bound 3,125,000, pre-run expected contract path/sha, build
recipe and package digest (`fixtures/phase16/sdk-lock.json`), runner build,
complete eight-class inventory with exact commands/outcomes, before/after sweep
references, ASan/UBSan subset names/counts/flags/cost, hosted run IDs as
separate regression evidence, and the local-only lane statement. It must not
include private absolute paths or the raw workset.

---

### `docs/evidence/phase18-qualification-status.md` (docs/status note, static)

**Analog:** `docs/evidence/phase17-attempt-12-status.md` (tracked; 47 lines).

**Status/scope pattern** (lines 1-13):

```markdown
# Phase 17 attempt-12 status (DIAGNOSTIC completion)

**Outcome: the guest completed.** ... This is a diagnostic
measurement, not a qualifying pass: the run used the 2,000,000-tick diagnostic
ceiling, not the sealed 600,000-tick qualifying bound, so `qualifying` is false
and `phase17_pass_claim` is false.

This attempt is a DIAGNOSTIC measurement only: `--real-run-v1 --diagnostic
--bound 2000000` with the unchanged 30,000 ms wall cap and
`T64_REAL_KEEP_WORKSET=1`, run exactly once as attempt 12.
```

**"What this does and does not establish" pattern** (lines 33-42):

```markdown
## What this does and does not establish

- **Established:** the exact ROM boot path reaches the ELF entry and the guest's
  own completion break, with the exact expected transcript, deterministically,
  on the current core.
- **Not established:** a *qualifying* pass. ...
```

For Phase 18, state the qualifying pass under the 3,125,000-tick long-form
contract, the non-meeting of the 600,000-tick interactive cap, the local-only
lane, and the hosted regression IDs as separate evidence.

---

### `docs/evidence/phase18-before-sweep.json` and `phase18-after-sweep.json` (evidence receipts, static)

**Analog:** `docs/evidence/phase17-prior-sweep.json` (tracked; 348 lines).

**Portable sweep shape to copy** (lines 1-116, abridged):

```json
{
  "actual_receipt_path": "build/phase16/sweep/run-plan09-.../receipt.json",
  "actual_receipt_sha256": "9f9f6b6c...",
  "added_profiles": ["ntsc-cart-4m-libdragon-fontfree-v1"],
  "build": { "policy": { "build_type": "Release", "generator": "Ninja", ... } },
  "changed_old_profiles": 0,
  "comparison": { "differences": 0, "head_only": 0, "shared": 2763 },
  "legacy_profiles": 29,
  "phase15_base": {
    "commit": "00fd12eabc26a86b1166d5126ff9a836f43cbf53",
    "tree": "55156179222858ff87ad83ee7ec1c975f954f97f"
  },
  ...
  "profile_state_digests": [ { "admitted_digest": "...", ... } ],
}
```

Generate these with `scripts/digest-sweep.py`; do not hand-edit or overwrite
`docs/evidence/phase16-prior-sweep.json` or `phase17-prior-sweep.json`.

---

### `docs/claims/v14.md` (docs/claim, static)

**Analog:** `docs/claims/v13.md` (tracked; 150 lines).

**Claim-block pattern** (lines 40-58):

```markdown
```t64-claim
build_id: 0.0.0+t64-build-v1-96ec99e...
profile_id: ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k
tier: unit-tested
fixture_set: phase15-dpc-family
manifest_digest: sha256:7dbe9810...
pass: 9
total: 9
guest_fail: 0
boot_fail: 0
timeout: 0
missing: 0
harness_error: 0
skipped: 0
oracle_kind: hand-derived-dpc-rows
oracle_revision: dpc-pending-cases-sha256:03509225...
not_claimed: libdragon software, any game or title, accuracy against hardware, ...
statement: Tendies64 0.0.0+t64-build-v1-... on profile ...: unit-tested for ... 
```
```

For v14, the tier must be one of the six in `docs/claims/TEMPLATE.md` (likely
`self-checking-fixture` or `smoke`, planner/owner decision), the profile id is
`ntsc-cart-4m-libdragon-fontfree-v1`, and the `not_claimed` list must exclude
hardware accuracy, broad compatibility and visible output. `pass` must count a
real registered CTest/evidence result; do not reuse the v1.3 microcode wording
(see the open question / shared patterns below).

**Limits prose to mirror** (lines 121-150) — keep R-1/R-2 and the flat-only
triangle limit in `docs/profile-limits.md`, not silently in v14.

---

### `docs/profile-limits.md` (docs, static)

**Analog:** the same file. Add R-1, R-2 and the new profile section without
removing existing text.

**si-v3 section shape to extend** (lines 38-58):

```markdown
## The si-v3 family (registered at the Phase 15 close, unqualified)

`ntsc-cart-4m-openipl3-rdram-b-t1-si-v3` and its `-e4k`, `-e16k` and `-s32k` save
variants ... were registered ... They were
provisional during milestone v1.3 and were delisted at the Phase 15 close ...
The console target stays **unqualified**. State 27 holds the two members ...
SP DMA on the si-v3 family runs under the policy `sp-dma-beat-priority-v1` ...
```

Add a `## ntsc-cart-4m-libdragon-fontfree-v1` section naming: prepared IPL3
entry `0xffffffffa4000040`, guest-executed font-free IPL3 and embedded-ELF load,
ISViewer text only (no video, no audio), 4 MiB, no save device, local-only, and
the long-form qualifying bound (3,125,000 ticks / 50 ms model target).

**R-1 / R-2 wording source** (`.planning/milestones/v1.3-MILESTONE-AUDIT.md:28,54`):

```text
W4: review limits R-1 (the Phase 10 composite guest draws nothing on the family;
v27-differential compares audio and save bytes only after the first video packet)
and R-2 (the family edge rule is derived and claimed only for edge-only triangles)
are stated in planning records and code comments, not in docs/claims/v13.md or
docs/profile-limits.md
```

Grounding excerpts to cite in the new text:
- R-1: `core/tests/test_profile_v27.c:439-450` — the composite guest's audio/save
  comparison begins after the first video packet because the family edge rule
  makes the window bytes non-identical.
- R-2: `docs/spec/triangle-run.md:27` ("one flat edge-only triangle (opcode
  0x08)") and `:149-150` (scope/tolerance limits, no Z/texture/shade).

Keep the existing "Unsupported, deferred and unknown behavior" table (lines
84-96) and append the new limits there or in a nearby section; do not weaken the
existing unqualified/HLE language.

---

### `docs/spec/state-container.md` (docs, static)

**Analog:** the same file. Correct the false reachability sentence in place.

**Sentence to correct** (lines 403-405):

```markdown
... every digest recorded
on the four provisional ids is a regression pin, never cross-phase evidence. The runner
admits the pair (27, v3) for a state export; the state import of the runner stays limited
to state 25.
```

Replace with the three-part truth already grounded in code:
- the option parser accepts the v3 token;
- `state_request_admitted` has a `(27, v3)` branch (`runner/t64_real.c:1202-1217`);
- `runner/t64_real_fixture.c` admits no si-v3 profile and the requested profile
  must equal the fixture profile (`runner/t64_real.c:1311`), so the path is
  unreachable in the real runner; state-27 export/import is core-level only.

Keep the import-stays-state-25 sentence. Do not implement or remove runner
support.

---

### `docs/evidence/phase17-attempt-12-status.md` (docs, static)

**Analog:** the same file. Preserve the historical diagnostic record and correct
only the stale forward-looking sentences.

**Stale sentences to replace** (lines 38-42):

```markdown
- **Not established:** a *qualifying* pass. The completion tick (1,124,127) is
  above the sealed 600,000-tick qualifying bound, so a qualifying run needs the
  bound re-pinned first. BOOT-05 stays blocked pending that owner decision and
  independent verification. Phase 18 stays gated. No requirement is marked
  complete.
```

The correction must:
- keep the historical fact and the diagnostic verdict;
- point to `.planning/phases/17-exact-rom-boot-and-bounded-result/17-VERIFICATION.md`
  (verified 4/4) as the governing verification;
- replace "BOOT-05 stays blocked" and "Phase 18 stays gated" with the verified
  Phase 17 status and the fact that Phase 18 is the active qualification phase;
- not rewrite the observed outcome table or the "Next step" history.

Similarly, `docs/evidence/phase17-attempt-12.json` has `boot05_status` and
`phase18_gated` fields (lines 137-138). If the planner chooses to correct the
JSON record too, preserve all hashes/observations and add a correction note;
prefer a new Phase 18 receipt reference over mutating the historical attempt.

---

### `scripts/digest-sweep.py` (utility, batch)

**Analog:** the same file.

**Portable output writer to make additive** (lines 1330-1370):

```python
portable = {
    "actual_receipt_path": actual_relative,
    "actual_receipt_sha256": sha256_file(actual_path),
    ...
    "phase18_rerun": {
        "purpose": "Run from the Phase 18 HEAD; keep the full prior 29-ID roster ...",
        "command": "python3 -B scripts/digest-sweep.py --base %s --head HEAD ...",
    },
    ...
}
output_path = os.path.join(ROOT, "docs", "evidence", "phase16-prior-sweep.json")
with open(output_path, "w", encoding="utf-8", newline="") as handle:
    handle.write(json.dumps(portable, sort_keys=True, indent=2) + "\n")
os.chmod(output_path, 0o644)
```

Add `--portable-out PATH` (or copy the verified output afterwards) so Phase 18
writes `docs/evidence/phase18-before-sweep.json` and
`phase18-after-sweep.json`. Never change the hard-coded Phase 16 path's default
behavior for existing callers.

**Argparse/validation pattern** (lines 1413-1467):

```python
parser.add_argument("--portable-from")
parser.add_argument("--selftest", action="store_true")
...
if args.portable_from:
    if (args.base or args.head or args.head_extra_id or args.roster
            or args.receipt or args.allow_head_registry_superset
            or args.selftest or args.selftest_roster):
        raise SweepError("--portable-from takes no other option")
    return portable_receipt(args.portable_from)
```

Exact invocation shape to use (research-verified):

```bash
python3 -B scripts/digest-sweep.py \
  --base 00fd12eabc26a86b1166d5126ff9a836f43cbf53 \
  --head <phase18-base-or-final-commit> \
  --roster docs/evidence/phase16-prior-profile-roster.txt \
  --receipt build/phase16/sweep/run-<fresh>/receipt.json \
  --allow-head-registry-superset
```

The strict roster mode requires the fixed Phase 15 `--base`; do not pass the
Phase 18 base as `--base`.

---

### `CMakePresets.json` (build config, static; optional)

**Analog:** the same file's `asan` preset (lines 16-26).

```json
{
  "name": "asan",
  "description": "AddressSanitizer and UBSan build of everything; not part of the gate",
  "inherits": "gate",
  "binaryDir": "${sourceDir}/build/asan",
  "cacheVariables": {
    "CMAKE_BUILD_TYPE": "Debug",
    "CMAKE_C_FLAGS": "-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer",
    "CMAKE_EXE_LINKER_FLAGS": "-fsanitize=address,undefined"
  }
}
```

If a preset is added, inherit `gate`, set `binaryDir` `build/asan-phase17`, and
add `-DT64_ENABLE_PHASE17_LOCAL=ON` (the existing `asan` preset does not enable
it, so `t64_phase17_observe.c` is not compiled there). Otherwise record the
explicit configure command from the research in the receipt.

---

### `runner/CMakeLists.txt` (build config, static; optional)

**Analog:** the same file's script-test registration (lines 1560-1570) and the
parser test registration (lines 1482-1487).

```cmake
add_test(NAME repo.claim-wording
  COMMAND sh -c "python3 -B \"$1\" && python3 -B \"$1\" --selftest" sh
    ${CMAKE_SOURCE_DIR}/scripts/check-claim-wording.py)
set_tests_properties(repo.claim-wording PROPERTIES
  LABELS "runner;phase15" TIMEOUT 20 COST 0.04 ENVIRONMENT "PYTHONDONTWRITEBYTECODE=1")
```

If the new receipt checker gets a CTest name, register it at the end of the
file with `python3 -B ...` and a `--selftest` invocation, and add the name to
`scripts/check-test-inventory.sh`. Do not move existing registration lines.
`runner.real-run-v1` already exists at lines 1482-1487, so new parser cases need
no new target.

---

### `scripts/preflight.sh` (utility/CI, batch; optional)

**Analog:** the same file's act-image readiness and skip semantics
(lines 477-600).

```sh
# pf_skip REASON [STEP]: report a step this host could not run; never "ok", never a failure.
pf_skip() {
  echo "[preflight] ${2:-linux-compile} SKIP ($1)"
  PF_SKIPPED=1
}
...
if ! pf_docker_ready; then
  pf_skip "$PF_SKIP_REASON"
  return 0
fi
```

The existing script compiles in the act image via `docker run` but never invokes
`act`. If Phase 18 adds an explicit `act -l` / `act -n` step, model it on
`pf_docker_ready`/`pf_skip`: bounded, `--pull never`, and a missing Docker/act
recorded as SKIP, never a pass. If not added to the script, run the two
commands manually and bind both in the receipt; do not claim preflight ran them.

---

### `docs/ci-reviews/LOG.md` (evidence ledger, append-only)

**Analog:** the same file.

**Runs row format** (lines 41-44 and the last three rows 153-155):

```markdown
| date (UTC) | run id | sha (12) | event | conclusion | wall s | critical path s | gate-linux queue/run s | gate-macos queue/run s | slowest step |
|---|---|---|---|---|---|---|---|---|---|
| 2026-12-02 | 46959472723 | 7d44064f05a1 | workflow_dispatch | success | 694 | 692 | 4/304 | 3/689 | gate-macos/Gate 615s |
```

Append with `scripts/ci-review.sh RUN_ID --append docs/ci-reviews/LOG.md`; never
edit an existing row. Record the final cold macOS run ID and measured wall, and
the hosted regression run IDs separately from the local qualifying evidence.
Do not cite the full sanitizer lane (F-017, line 177) as the Phase 18 plan.

---

## Shared Patterns

### Additive contract, never mutate the sealed artifact
**Source:** `fixtures/phase16/contract.json` (sha `ac00a0de…`), `fixtures/phase16/run-binding.json` (sha `c855ddb2…`), `fixtures/phase17/run-binding.json` / `.sha256` (sha `dbcc7f23…`).
**Apply to:** every new fixture and runner branch.

- New files only under `fixtures/phase18/`.
- Copy sealed hashes as references; never edit the sealed files or the generated
  Phase 17 row cap (`scripts/build-phase17-fixture.py:702`).
- Keep the six output classes separate: guest verdict, guest progress, host
  status, report validity, process exit/signal, and qualification status.

### One expected-init factory, three modes
**Source:** `runner/t64_phase17_observe.c:299-412`.
**Apply to:** `t64_supervisor.c`, `t64_real.c`, `t64_result_check.c`, `t64_phase17_test_child.c`.

- The pins live only in `expected_init_from`; new modes pass `(qualifying,
  allow_longer, guest_bound, wall_ms)` into it.
- The supervisor forwards the selected mode to the child; `runner/t64_real.c`
  parses `--qualifying-long-form` and selects the factory at both the
  `run_phase17_v1` choice and the main `--real-run-v1` dispatch site.
- The sealed path passes `(true, false, 600000, 30000)`; diagnostic passes
  `(false, bound>600000, bound, 30000)`; long-form passes
  `(true, false, 3125000, 30000)`.
- Never duplicate the transcript/completion/ELF pins in a second factory.

### Non-pass invariants are enforced by the parser, not by convention
**Source:** `runner/t64_real_run_v1.c:1185-1317`.
**Apply to:** every new report shape and every control.

- A pass requires `expected->qualifying`, `host=ok`, `report_valid`, exit 0,
  no signal, full stage/transcript/completion evidence.
- A timeout requires `stop_kind=guest-bound`, `guest_ticks == guest_bound`,
  no completion, host ok, report valid, exit 0.
- A control that reaches its intended class must still assert `verdict != pass`.

### Portable receipts carry no private paths
**Source:** `docs/evidence/phase17-attempt-12.json`, `docs/evidence/phase17-prior-sweep.json`.
**Apply to:** all new evidence files.

- Record repo-relative paths, digests, u64 values as decimal strings, and exact
  argv/mode selectors.
- Raw worksets (`build/...`, `t64phase17.*`) stay local and ignored.
- Run the PII/rights/provenance scans before commit (attempt-12 `scans` block).

### Empty/negative controls never count as passes
**Source:** `scripts/check-claims.sh:385-389` (`C-ZERO-INPUT`) and
`scripts/check-installed-case-map.py` seeded defects.
**Apply to:** the receipt checker, the eight-class inventory, the sweep pair.

- A missing input, a zero-case inventory, or a missing CTest name is a finding
  or an error, not an "ok".
- Docker/act absence is a recorded SKIP.
- Every promised class must prove it ran and reached its intended outcome.

### Claim validation is mechanical and additive
**Source:** `scripts/check-claims.sh` (scans every `*.md`, validates
`t64-claim` blocks and rendered `statement`) and `tools/claims/CMakeLists.txt`
(`gov.claims.repo`).
**Apply to:** `docs/claims/v14.md` and `docs/profile-limits.md`.

- Use the exact six-tier schema and rendered sentence.
- Keep reserved words ("accurate", "compatible", "supports") out unless a
  `hardware-derived` claim with a non-empty `scope` (not applicable here).
- `scripts/check-claim-wording.py` is Phase 13–15-specific: its required
  sentence is the RSP-microcode wording and its `RECORDS` list is explicit.
  Do **not** add v14 to that list without an owner decision on a second wording
  mode; `check-claims.sh` already scans every Markdown claim block.

### Sanitizer lane: named changed-path subset, not the full lane
**Source:** `CMakePresets.json:16-26`, `scripts/expect-sanitizer.sh:1-52`,
`docs/ci-reviews/LOG.md:177` (F-017).
**Apply to:** QUAL-02 evidence.

- Configure `build/asan-phase17` with `Debug`,
  `-DT64_ENABLE_PHASE17_LOCAL=ON`, `-DT64_WERROR=ON`, and the same
  `-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer`
  flags as the `asan` preset.
- Run the 13 named tests (or the actual count after additions): `unit.classify`,
  `runner.real-run-v1`, `runner.phase17-observe`,
  `unit.core.phase17-admission`, and the `controls.real.*` subset.
- Exclude the six slow shell selftests F-017 names; record measured cost rather
  than citing the 44–45 s full lane.
- Prove detection with `scripts/expect-sanitizer.sh` against a faulty child.

### Two-tree 29-ID sweep: fixed Phase 15 base
**Source:** `scripts/digest-sweep.py:1013-1040,1413-1467`.
**Apply to:** before and after QUAL-02 receipts.

- `--base 00fd12eabc26a86b1166d5126ff9a836f43cbf53` for both runs.
- "Before" is `--head <phase18-base-commit>`; "after" is `--head <final-commit>`.
- Fresh `--receipt build/phase16/sweep/run-<fresh>/receipt.json` per run.
- `--allow-head-registry-superset`; exit 0 means zero differences.

---

## No Analog Found

No definite Phase 18 file lacks a tracked analog. Two areas are new in kind but
have strong structural analogs named above:

| File | Role | Data Flow | Reason / closest structural analog |
|------|------|-----------|-------------------------------------|
| `scripts/check-phase18-receipt.py` | utility/validator | batch | No Phase 18 receipt checker exists; use `check-installed-case-map.py` for selftest/seeded-defect shape and `check-base-evidence.py` for strict unknown-key JSON schema. |
| `fixtures/phase18/*` | config/fixture | static | No Phase 18 fixture directory exists; use the sealed Phase 16/17 fixture shapes without editing them. |

The `guest-bound` test-child mode and the long-form qualifying branch are
additive extensions inside existing files, so they need no new module.

## Metadata

**Analog search scope:** `fixtures/`, `runner/`, `runner/tests/`, `scripts/`,
`docs/claims/`, `docs/evidence/`, `docs/spec/`, `docs/ci-reviews/`, `core/tests/`,
`tools/claims/`, `CMakePresets.json`, `runner/CMakeLists.txt`.
**Files scanned:** ~30 tracked files read or targeted-grepped; 22 analog
assignments.
**Tracked-source gate:** every analog path named above returned a non-empty
`git ls-files -- <path>`; no `.gsd/capabilities` or other gitignored mirror path
was used.
**Pattern extraction date:** 2026-12-10.
