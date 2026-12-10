# Phase 17: Exact ROM Boot and Bounded Result — Pattern Map

**Mapped:** 2026-12-05  
**Files analyzed:** 14 likely existing/new paths  
**Analogs found:** 14 / 14

## File Classification

| New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|-------------------|------|-----------|----------------|---------------|
| `fixtures/phase17/run-binding.json` and optional `contract.json` | config/evidence model | batch transform, static input | `fixtures/phase16/run-binding.json`, `fixtures/phase16/contract.json` | role match |
| `scripts/build-phase17-fixture.py` (or equivalent fixed-input generator) | utility | file I/O, transform | `scripts/build-phase09-admit-fixture.sh` | role match |
| `scripts/tests/test_phase17_fixture.py` | test | batch/file I/O | `scripts/tests/test_phase16_contract.py` | close match |
| `runner/t64_real_fixture.c` and `runner/CMakeLists.txt` | registry/config | compile-time table and lookup | existing `fixtures[]` table and target wiring | exact |
| `core/t64_machine.c` | deterministic machine/model | in-memory state transition | existing profile descriptor, ROM recognizer, prepare-entry path | exact for structure; new boot ranges have no exact analog |
| `core/tests/test_boot_entry.c` | test | stateful API/refusal | `check_refused_admission_unchanged` | exact |
| `core/tests/test_profile_v27.c` or a new profile matrix test | test | table-driven batch | existing 29-row profile matrix | exact |
| `runner/t64_real.c` | guest runner/observer | event-driven stream | trace observer and bounded guest execution | exact |
| `runner/t64_real_run_v1.c/.h` (new versioned envelope) | result serializer | transform/file I/O | `runner/t64_real_result.c/.h` | role match; v1 envelope is new |
| `runner/t64_real_run_check.c` (or isolated v1 checker) | validator | request/response | strict v2 `validate_real_result` in `runner/t64_result_check.c` | role match |
| `runner/t64_supervisor.c` | controller | file I/O, process lifecycle | `real_fixture_identify_path` and prelaunch order | exact |
| `runner/tests/test_real_run_v1.c` (new parser test) | test | process/file I/O | `runner/tests/test_result_v2.c` | close match |
| `runner/tests/test_real_controls.c` | test | process/file I/O, hostile controls | existing mutation and refusal controls | exact |
| `runner/tests/test_real_runner.c` | integration test | process/event stream | `integration.open-ipl3-hello` consumer | exact |
| `docs/evidence/phase17-review-wave-*.json` and attempt record | evidence/config | immutable review records | `docs/evidence/phase16-review-wave-1.json` and `phase16-first-attempt.json` | close match |

The paths for new generator and v1 result files are examples for planning; the planner can choose names that preserve these boundaries. Keep generated candidate rows and ROM bytes in ignored local build storage. Do not change the root fixture manifest or feed the candidate to hosted guest tests.

## Pattern Assignments

### Fixed local inputs and generated fixture row

**Inputs:** `fixtures/phase17/run-binding.json`, optional `contract.json`; generator under `scripts/`; tests under `scripts/tests/`.

**Data model analog:** `fixtures/phase16/run-binding.json:1-46` stores distinct boot ranges, byte counts, hashes, and loader identity. `fixtures/phase16/manifest.json:26-42` separates ROM identity, profile placeholder, rights state, local-only distribution, and notices. Phase 17 should add a new binding instead of editing either Phase 16 record.

**Generator analog:** `scripts/build-phase09-admit-fixture.sh:48-80` refuses missing/non-regular assets and checks sizes, SHA-256, tool receipts, and pinned source inputs before building. Reuse the fail-closed precondition style only; do not copy its Binutils or asset-building path. The Phase 17 generator must accept fixed repository-owned manifest/binding paths, verify both input hashes plus ROM size/digest and local-only rights, then emit only the compile-time row for the explicitly local target.

**Test analog:** `scripts/tests/test_phase16_contract.py:27-59` uses `TemporaryDirectory`, a stub SDK include, controlled environment variables, and subprocess calls to test a build gate without compiling or launching the candidate. Its assertions at `:85-138` verify the independent transcript, immutable binding, and prelaunch refusal classification. Use temp-owned paths and clean them automatically; tests should mutate manifest/binding identity, schema, size/hash, and rights fields and prove no row is emitted on refusal.

**Key restriction:** no runtime manifest path or general manifest loader. A hash establishes bytes, not permission; keep font/IPL3 rights checks separate from digest verification.

### Runner fixture registry and supervisor

**Analog:** `runner/t64_real_fixture.c:10-18` starts a file-local, compile-time table. `:183-216` performs closed size+SHA and id+SHA lookups; `:219-244` exposes bounded row properties. Add the generated row through an isolated local target or generated source include so default and hosted targets cannot see it. Keep identity lookup closed and preserve existing rows.

**Admission order:** `runner/t64_supervisor.c:1519-1559` opens with `O_NOFOLLOW`, requires a bounded regular file, hashes it, and does the exact table lookup. `:1868-1905` rejects an unknown identity before snapshotting schedule input or launching the child. Preserve that ordering for changed, malformed, truncated, oversized, and wrong-profile candidate controls.

**Build wiring analog:** `runner/CMakeLists.txt:611-642` separates production and test runner twins; `:668-679` wires the test supervisor. `:681-716` registers control cases with an explicit fixture directory and timeout; `:1238-1256` makes the positive integration target and its inputs explicit. Candidate-enabled wiring must be a local-only target, with no candidate path in the default hosted tests.

### Profile-specific deterministic boot path

**Profile descriptor analog:** `core/t64_machine.c:115-165` defines a complete profile descriptor with exact route/status, device policies, versions, and asset/payload/policy hashes. The new profile should be additive and fully named; use the same descriptor/hash discipline without modifying earlier IDs or policy strings.

**Recognizer and prepare analog:** `core/t64_machine.c:2000-2004` dispatches known openIPL3 asset recognition; `:2370-2409` prepares one existing entry state and copies `payload_length` bytes into DMEM; `:2411-2440` shows a separate CPU profile preparation. Preserve these paths. The legacy copy is exactly `0xfc0` bytes from ROM offset `0x40` to DMEM offset `0x40`; do not replace it with the candidate’s 5,520-byte payload. The candidate needs its own ranges/transfers and prepared state, each tied to the new profile.

**Admission transaction analog:** `core/t64_machine.c:3291-3314` performs profile integrity and pinned asset checks before mutation/allocation; `:3315-3344` prepares the new ROM candidate and only then commits storage and resets guest state. Keep every new refusal before commit.

**Public surface:** keep this behavior inside the existing core implementation/private structures unless the existing ABI rules explicitly allow an additive change. Do not widen public headers or change ABI layout for this phase.

### Core refusal and profile continuity tests

**State-preservation analog:** `core/tests/test_boot_entry.c:70-87` hashes machine storage before and after refused admission and checks status, allocator attempts/releases, and outstanding storage. `:1394-1422` exercises overlap, invalid pointer, changed payload and follow-up refusal cases. Reuse the helper pattern directly for candidate core-admission failures; supervisor-only refusals do not prove machine state is unchanged.

**Profile matrix analog:** `core/tests/test_profile_v27.c:653-706` defines an explicit expected matrix; `:717-762` checks each registered id and asserts the matrix covers exactly 29 profiles. Add the new id separately or update the table intentionally while preserving a pre-change baseline for the old 29 identities. `core/CMakeLists.txt:1257-1285` shows how to register split identity and matrix cases.

### Guest progress, result envelope, and supervisor outcomes

**Observer analog:** `runner/t64_real.c:328-350` bounds the milestone array and records kind/tick/PC. `:424-506` derives milestones from machine trace records and device completions. Extend the observable path for the new IPL3/loader/ELF handoff only from actual guest events; do not have the host load the ELF or fabricate milestones.

**Serializer analog:** `runner/t64_real_result.c:38-53` rejects inconsistent prelaunch data; `:56-124` writes a fixed key order, stringified counters, and schema version 2. A separate `t64.real-run` v1 serializer should follow bounded writer and consistency-check patterns, while leaving this v2 producer and the accepted v2 meaning untouched.

**Checker analog:** `runner/t64_result_check.c:51-57,957-989` uses an explicit closed key list and exact schema/version check. `:1026-1063` binds fixture/profile/boot hashes; `:1132-1154` restricts null identities to zero-progress prelaunch cases; `:1192-1238` keeps tick-bound, completion, output and pass outcomes distinct. The new envelope needs equally strict status-consistency rules, but a separate checker/version boundary avoids changing v2 semantics.

**Result test analog:** `runner/tests/test_result_v2.c:12-40` starts with independently authored canonical structural JSON and calls the checker as a subprocess. New v1 parser tests should mutate each field/status combination and reject unknown keys, wrong schema/version, contradictory host/guest statuses, malformed or truncated data, wrong output, missing completion, and out-of-bound ticks. Keep expected output independent of any candidate observation.

### Runner control and integration tests

**Control analog:** `runner/tests/test_real_controls.c:99-228` expresses one expected failure class per row: incomplete guest bound, wrong transcript, unsupported instruction, output overflow, unknown fixture, missing fixture and invalid input. `:276-303` makes a changed/truncated temp copy, while `:492-622` launches the production supervisor in a bounded process and validates report, capture, progress, and identity. Extend the case table for every required refusal; assert zero guest ticks/instructions/milestones and distinguish guest timeout from wall timeout, child failure, overflow and malformed report.

**Positive integration analog:** `runner/tests/test_real_runner.c:757-797` prepares verified read-only descriptors, launches the actual runner, checks exact captured output and invokes the strict checker. `:799-825` proves a lower guest bound cannot become a pass. The Phase 17 candidate test should be a separate explicit one-run local integration gate behind its committed review evidence; never make it part of a repeatable test loop or hosted target.

## Shared Patterns

### Deterministic identity and refusal

Keep raw ROM bytes, profile policy and guest state in the core. Keep file access, digesting, build identity and wall-clock lifecycle in the supervisor. Require all failed core admissions to leave machine digest and allocator state unchanged, and all prelaunch supervisor failures to report zero guest progress.

### Rights and candidate custody

Carry forward the font-free candidate. Exclude the adapted stock font and default generated IPL3 while permission is absent. The generated fixture row and raw candidate stay ignored/local; do not add them to root manifest, hosted tests or distribution. Use fixed inputs and bind source identity, boot range identities, profile hash, expected transcript and completion event before the one retry.

### Reviews and evidence

`docs/evidence/phase16-review-wave-1.json:1-39` records base/reviewed commit and tree identities, reviewer independence, and scratch `git archive` evidence. Follow that structure for each implementation wave: review committed changes in a scratch clone, retain changed paths and exact hashes, and do not let the candidate run until the pre-use wave review passes. Bind the sole attempt receipt to those reviewed identities.

### Test hygiene and timing

Use temp-owned directories and remove outputs on every path. Keep ordinary unit/control tests offline and candidate-free. Register CTest tests with explicit dependencies, environment, labels, and limits as shown in `runner/CMakeLists.txt`; confirm regex selection with `ctest -N -R` and derive timeouts from measured runs before enclosing them in longer gates.

## No Exact Analog Found

| File/behavior | Closest analog | Gap |
|---------------|----------------|-----|
| Candidate’s 5,520-byte ROM-backed IPL3 ranges and profile-specific prepared state | `core/t64_machine.c:2370-2440` | Existing path prepares a different pinned 4,032-byte payload; implement the candidate route additively and retain the old path. |
| `t64.real-run` v1 | `runner/t64_real_result.c` and `runner/t64_result_check.c` v2 logic | No existing v1 envelope separates guest verdict from supervisor status; define strict semantics and tests in a separate version boundary. |
| Local generated Phase 17 row from the phase-local manifest plus sealed binding | `runner/t64_real_fixture.c` static table | Existing rows are compiled directly; no general manifest runtime loader exists or should be added. |

## Metadata

**Analog search scope:** `core/`, `runner/`, `fixtures/phase16/`, `scripts/`, `docs/evidence/`.  
**Tracked analogs verified with `git ls-files`:** all source and evidence paths cited above are tracked.  
**Pattern extraction date:** 2026-12-05
