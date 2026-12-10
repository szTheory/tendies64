# Phase 16: Audited Guest Build and First Run - Pattern Map

**Mapped:** 2026-12-04  
**Files analyzed:** 9 likely deliverables or integration points  
**Analogs found:** 8 / 9 (several are partial because there is no libdragon C guest in the repository)

The phase documents specify behavior and boundaries, but do not name new file paths. The paths below are likely roles for planning; retain the project's existing layout where the plan chooses concrete names. Repository analogs listed here are tracked source, checked with `git ls-files`.

## File Classification

| Likely New/Modified File | Role | Data Flow | Closest Analog | Match Quality |
|---|---|---|---|---|
| `fixtures/phase16/<guest>.c` | test | event-driven | `fixtures/hello/hello.S` | role-match; guest language and SDK route differ |
| `scripts/build-phase16-libdragon-fixture.sh` | utility | batch / transform | `scripts/build-phase09-admit-fixture.sh` | role and flow match; toolchain path differs |
| `fixtures/phase16/<guest>.expected.json` and independent expectation source | test | transform | `fixtures/composite/composite_oracle.py`, `fixtures/composite/composite.expected.json` | close match |
| `fixtures/manifest.json` | config | transform | `fixtures/manifest.schema.json`, existing Phase 9 row | exact role and contract |
| Phase 16 SDK/package/member rights ledger and sanitized build receipt | config | transform | `docs/evidence/phase05-authored-rsp.md` | role-match; Phase 16 needs a broader linked-member audit |
| Phase 16 attempted-case inventory | test | batch | `tests/controls/INVENTORY`, `scripts/check-test-inventory.sh` | role-match |
| Phase 16 first-attempt receipt | test | request-response | `runner/t64_real_result.c`, `runner/t64_supervisor.c`, `docs/spec/result-protocol.md` | close result protocol; no existing immutable attempt wrapper |
| `runner/t64_real_fixture.c` (only if exact admission is extended) | model / registry | request-response | its current exact fixture table and lookup functions | exact table pattern; adding a row is not implied by this phase |
| 29-profile baseline roster/report or `scripts/digest-sweep.py` update | utility / test | batch | `scripts/digest-sweep.py`, `tools/digest-sweep/t64_digest_sweep.c` | close; current sweep omits four registered IDs |

## Pattern Assignments

### Authored guest source and independent expectation

**Guest analog:** `fixtures/hello/hello.S`  
**Expectation analog:** `fixtures/composite/composite_oracle.py` and `fixtures/composite/composite.expected.json`

The hello guest writes a short deterministic ISViewer transcript and reaches an explicit `break`; its authored bytes are visible at `fixtures/hello/hello.S` lines 33-70 and 75-86. It is only an assembly idiom, not an SDK example. The Phase 16 C guest should use the selected libdragon debug output and an explicit completion contract, not assume that returning from `main` or a host process exit means guest completion.

The composite oracle is the strongest expectation pattern (lines 1-46): it derives output from authored constants and written policy, imports only the standard library, and explicitly avoids reading the built ROM, core, runner, or build tools. Its committed JSON records the expected transcript and digest in `fixtures/composite/composite.expected.json` lines 63-68. Preserve that independence: create and seal the expected output, completion-event identity, tick bound, and full attempted-case inventory before the emulator attempt. Do not copy the composite scenario's unrelated video/audio/save data.

**No direct C/SDK analog:** no tracked Tendies64 guest uses libdragon C or `n64.mk`. Use `16-RESEARCH.md` for the selected upstream recipe; the assembly projects below are evidence-format analogs, not substitutes for it.

### Build helper and private output handling

**Analog:** `scripts/build-phase09-admit-fixture.sh`

The helper starts with `set -eu`, repository-root resolution and explicit tool locations (lines 1-21); its prerequisite checks pin the tool receipt, executable identities, versions, target formats and packer sources (48-80). Its `source_content_sha256` binds the guest, linker script, packer and builder (83-87). The builder validates linked entry/completion symbols and the packed image (97-138), writes a receipt with source, ROM, ELF, boot member and tool digests (140-160), then uses a task-local staging directory and moves only finished outputs into ignored `build/fixtures` storage (163-183).

Adapt the provenance checks, exact command/environment capture, output digesting, receipt generation and staged cleanup. Do not copy its assembler/`t64_rom_pack`/openIPL3 construction: Phase 16 chose the normal pinned libdragon `n64.mk` `.z64` route and the standard production IPL3. Keep ROM, ELF, map, package and raw captures in ignored local storage as the context specifies.

### Fixture identity and rights metadata

**Schema/policy:** `fixtures/manifest.schema.json`, `docs/policy/rights-and-fixtures.md`  
**Concrete row:** `fixtures/manifest.json` lines 715-740

The manifest schema requires source repository/revision/path, build recipe/toolchain, whole-artifact SHA-256 and size, profile, separate source/binary rights, distribution, rights evidence/notices and expected-source identity (`fixtures/manifest.schema.json` lines 20-24, 27-66, 72-89). The Phase 9 entry (manifest lines 715-740) shows the project format and explicitly describes an authored source plus separately identified embedded member, a build-only lane, and independent expected transcript.

For this artifact, follow `docs/policy/rights-and-fixtures.md` lines 20-40: rights and identity remain separate, `local-only` means retained on a maintainer machine and never committed/uploaded, and a hash alone grants no permission. Do not copy Phase 9's `build-only` distribution label: Phase 16 has chosen ignored local custody. Record the source pin, official package and digest, notices, executed tools/recipe, linked members, production IPL3 and generated assets before use. The repository row is a summary identity; use a separate composition ledger where per-member provenance and rights do not fit its bounded fields.

**Detailed evidence analog:** `docs/evidence/phase05-authored-rsp.md` lines 12-42 and 68-72 records pinned source files, qualified tool digests and actual image-composition checks before testing, then distinguishes authored source rights from the separately identified payload and keeps generated binaries out of the repository and uploads. Phase 16 must audit the actual libdragon runtime/link closure and production IPL3; the old RSP/compatibility evidence does not clear those members.

### Exact fixture admission and profile identity

**Registry:** `runner/t64_real_fixture.c` lines 10-18, 183-217;  
**Consumer:** `runner/t64_real.c` lines 1269-1307;  
**Supervisor:** `runner/t64_supervisor.c` lines 1868-1888.

`t64_real_fixture.c` binds a row to exact ROM SHA-256/size, registered profile ID/digest, completion PC, pass eligibility, tick cap and optional transcript pin. Lookup is byte-identity based (`find_bytes`, lines 183-194); allowed profile IDs come only from the table (210-216). `t64_real.c` repeats the exact fixture lookup and refuses an unknown fixture before guest progress (1269-1279), then requires the requested profile to match and the ROM's embedded payload to match the runner's pinned payload identity (1299-1307). The supervisor hashes and identifies the path before launching the runner, and emits a `harness-error` / `refusal` prelaunch result for an unknown exact fixture (1868-1880).

The standard libdragon artifact has a different production IPL3 and is not in this table, while production IPL3 execution belongs to Phase 17. Preserve the expected exact-admission refusal as Phase 16 evidence. Do not borrow the warm-entry profile identity or add a fixture row merely to force progress. If a later implementation legitimately needs a row, keep the independent manifest identity and this table's profile/completion/tick/log pins in sync; the phase decision still forbids adding a profile or changing the machine here.

### First-attempt result record

**Producer/validator:** `runner/t64_real_result.c` lines 38-53 and 111-128; `runner/t64_supervisor.c` lines 1451-1472;  
**Consumer contract:** `docs/spec/result-protocol.md` lines 470-520;  
**Integration-test analog:** `runner/tests/test_real_runner.c` lines 757-797 and 869-879.

The result encoder rejects prelaunch results that claim guest ticks, instructions, output or milestones (result encoder lines 44-53), and marks identity fields null on prelaunch output (72-94, 111-123). The supervisor stores the validated v2 result with an atomic write (1451-1459); its protocol distinguishes guest outcome from process/harness detail and preserves nulls for prelaunch identity (result protocol lines 492-520). The existing integration test demonstrates a pinned input, exact output comparison and separately checked guest progress (real-runner test lines 757-797), plus a refusal with zero captured bytes and no guest execution (869-879).

Use a fresh output path for the one authorized attempt and preserve its exact supervisor JSON, sanitized metadata, invocation identity, ROM digest, and a digest of the resulting receipt. The v2 result is atomically written, but the protocol does not make a path immutable across later invocations; keep the attempt record one-shot at the evidence layer. Because prelaunch results intentionally have null fixture identity, bind the attempted ROM ID/SHA-256/size and build receipt in the separate Phase 16 evidence record. Keep admission/boot refusal, guest progress/verdict, and supervisor status as separate fields. A refusal is evidence of the reached admission boundary, not a guest pass.

### Attempt inventory and 29-profile baseline

**Inventory analog:** `tests/controls/INVENTORY` and `scripts/check-test-inventory.sh` lines 735-816. The repository keeps an explicit sorted list and the checker compares the full registered set, rejects duplicates/missing/unexpected names, and checks the count. Use the same frozen-set approach for the attempted cases; ensure the single first attempt is named before it occurs, even if its outcome is refusal.

**Sweep analog:** `scripts/digest-sweep.py` lines 65-93, 410-423 and 484-519; `tools/digest-sweep/t64_digest_sweep.c` lines 4-27 and 296-328; `scripts/preflight.sh` lines 429-468. The C program runs each supplied registered profile ID across named candidate ROMs and reports digest checkpoints; the Python driver verifies per-ID admission coverage and records a two-tree comparison. The preflight expects zero differences against an explicitly recorded baseline.

**Important gap:** the current `SHIPPED_IDS` list in `scripts/digest-sweep.py` contains 25 IDs (lines 65-93). `scripts/check-provisional-profiles.py` currently reports 29 registered IDs, and Phase 15's verification records that count and four descriptor-14 IDs (`.planning/milestones/v1.3-phases/15-rdpq-command-stream-and-close/15-VERIFICATION.md` lines 41-42). Since the provisional list closed to zero, the default Phase 13 sweep no longer receives those four as head-only extras. For the requested Phase 16 baseline, explicitly supply/freeze all 29 IDs and prove admission coverage for every one. Do not claim the existing default sweep covers all 29; do not alter profile IDs or descriptor digests to create coverage.

## Shared Patterns

### Identity, rights and custody

Use exact source/package/tool/output identities for reproducibility, while keeping each rights decision separate. Audit the actual link map and generated members before execution, store protected outputs only in the ignored local lane, and preserve sanitized portable receipts. Hashes do not establish rights.

### Admission and result ownership

The supervisor owns host process control, verified input snapshots and the outer result; the real runner owns guest progress and guest verdict. Unknown or mismatched inputs refuse before guest progress. Keep the declared guest expectation independent of runner-recorded pins and never infer a pass from normal guest return or process success.

### Existing public/profile contract

Use the existing exact fixture/profile identity rules as the admission boundary. Phase 16 records the pre-change 29-ID baseline; it does not add a profile, widen the runner contract, alter result-v2 meanings or implement production IPL3 behavior.

## No Analog Found

| Concern | Reason |
|---|---|
| A project-owned libdragon C guest built by the upstream stable SDK recipe | All existing ROM builders use authored assembly plus project Binutils/packer; none models the selected SDK/toolchain. Follow `16-RESEARCH.md` for the exact upstream recipe. |
| A single immutable record for a first refused real-runner attempt | Result-v2 supports atomic classified outcomes, but doesn't prohibit overwriting a result path. Use a unique path and seal a separate portable attempt receipt. |
| A completed per-member rights ledger for the production libdragon IPL3 and linked runtime | Existing manifest rows summarize fixture rights, and prior receipts concern different payloads. Phase 16 must create its own closure audit before execution. |

## Metadata

**Analog search scope:** tracked files under `fixtures/`, `runner/`, `scripts/`, `tools/`, `docs/`, and `tests/`; Phase 15 close/verification records.  
**Tracked-source gate:** every code/policy analog named above is present in `git ls-files`.  
**Pattern extraction date:** 2026-12-04
