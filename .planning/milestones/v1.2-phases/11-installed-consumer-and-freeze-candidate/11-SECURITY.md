---
phase: "11"
slug: installed-consumer-and-freeze-candidate
status: verified
threats_open: 0
asvs_level: 1
block_on: high
created: "2026-12-02"
audited_source: 84bebfc
---

# Phase 11 — Security

> Retroactive per-phase security record (plan 15-10, CARRY-02): threat register, class closure, accepted
> risks and audit trail. Written after the phase was archived; a bounded, table-driven closure, not a
> per-id deep audit.

Sampling rule: every threat class has at least one spot-verified id; every plan has at least min(2, its id count) spot-verified ids; every critical or high severity id is individually verified

Method: every threat id of the threat_model tables of the 29 archived plan files of Phase 11 is listed once
(an id named by several plans, such as the package-install id, is one row naming its plans). Ids are
grouped into threat classes; each class has one closure row naming the shared mitigation and the enforcing
test or check. A spot-verified id carries a file and line, or a CTest name with its registration line,
read at the audited source 84bebfc during this task; procedural mitigations are verified against the archived
record line that recorded them. Every other id is DEFERRED: it is not verified and is covered by its
class row only.

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| Public C API | Host calls into the core through tendies64/t64_machine.h | Caller structs, struct_size, blobs, callbacks |
| Installed package | Consumer built only against the relocated install prefix | Headers, archive, CMake config files |
| Oracle-bound and closed files | Bound tests and the authority record during the SHAPE codemod | Test sources, pins, corpus hashes |
| Published repository | Public commits, evidence documents and claims | Commit content (PII, paths, protected material) |
| CI and qualification | Hosted gate and the private Phase 11 qualification record | Workflow, raw logs, records under build/ |

## Threat Classes

| Class | Threat class | Ids | Shared mitigation | Enforcing test or check | Spot-verified ids |
|-------|--------------|-----|-------------------|-------------------------|-------------------|
| A | Information disclosure / published records, pushed commits and protected content | 8 | PII and rights scans before every commit and push; raw logs stay under the ignored build/ tree | gov.pii.repo (tools/rights/CMakeLists.txt:30), gov.rights.repo (tools/rights/CMakeLists.txt:18), preflight pii step (scripts/preflight.sh:745) | T-11-24, T-11-30, T-11-37, T-11-45, T-11-57 |
| B | Tampering / oracle-bound files, bound tests and sealed pins during the SHAPE codemod | 12 | edits proven in scratch clones first, one compiling commit per group, oracle-bound corpus hashed by the authority checker | harness.rdp-oracle-authority (runner/CMakeLists.txt:1232); scripts/codemod-phase11.py:1144 (--scratch-root rule) | T-11-02, T-11-14, T-11-59, T-11-60, T-11-61, T-11-62, T-11-23 |
| C | Elevation of privilege / owner approval scope and the oracle authority record | 3 | orchestrator-only authority edits, --require-approved stays refused, any hunk outside the approved categories stops for the owner | scripts/check-rdp-oracle-authority.py:1153 (--require-approved); harness.rdp-oracle-authority (runner/CMakeLists.txt:1232) | T-11-03, T-11-22, T-11-25 |
| D | Tampering, spoofing and disclosure / installed package and consumer independence | 12 | the consumer builds only against a relocated install prefix; symbol prefix, include guard, absolute-path and undefined-set checks | repo.abi-prefix (tools/abi/CMakeLists.txt:86), repo.consumer-include-guard (tools/abi/CMakeLists.txt:170), install.abs-paths (tools/abi/CMakeLists.txt:309), install.abi-symbols (tools/abi/CMakeLists.txt:248), installed.controls.* (tools/abi/CMakeLists.txt:582) | T-11-17, T-11-27, T-11-28, T-11-31, T-11-33, T-11-38, T-11-68 |
| E | Tampering / ABI identity, header and library skew, and the freeze record | 10 | ABI version handshake before allocation, classified status constants, four goldens recomputed by the freeze-record check | unit.core.api.handshake (core/CMakeLists.txt:1217), repo.abi-status-classes, repo.abi-freeze-record (tools/abi/CMakeLists.txt:272) | T-11-04, T-11-20, T-11-39, T-11-51, T-11-69 |
| F | Tampering, denial of service and elevation / public API entry points under a hostile caller | 16 | validate-then-act prologues, struct_size floors and min copies, NOT_READY table, reentrancy refusal, poison only at defect sites, sanitizer and TSan lanes | unit.core.api.* (core/CMakeLists.txt:1122-1223), installed.consumer.ops-* and installed.consumer.sequence (tools/abi/CMakeLists.txt:477), scripts/check-install.sh:27 and :849 (sanitize and tsan lanes) | T-11-07, T-11-08, T-11-11, T-11-16, T-11-21, T-11-35, T-11-42, T-11-43, T-11-48, T-11-64, T-11-66 |
| G | Repudiation / evidence, controls, claims and provenance records | 7 | qualification records bound to their inputs with a verify mode that refuses rehearsals; claims checked for tier, not_claimed and reserved words | harness.phase11-qualification (runner/CMakeLists.txt:1139), gov.claims.repo (tools/claims/CMakeLists.txt:9), gov.provenance.repo (tools/provenance/CMakeLists.txt:17) | T-11-53, T-11-56 |
| H | Denial of service / hosted gate time | 1 | job time limits in the workflow and the G4 reversal rule (a cold run above the limit triggers a trim plan) | .github/workflows/ci.yml:74 (gate-macos timeout-minutes 15) | T-11-47 |
| I | Tampering / package installs | 1 | no package manager install; no dependency manifest or lockfile is tracked | git log over the whole history for dependency manifests and lockfiles: 0 commits | T-11-SC |

## Threat Register

| Threat ID | Plans | Category | Component | Severity | Disposition | Class | Status | Evidence at 84bebfc |
|-----------|-------|----------|-----------|----------|-------------|-------|--------|-------------|
| T-11-01 | 11-01 | Information disclosure | PIN-IMPACT.md LibFuturo section, preflight output | medium | mitigate | A | DEFERRED (not verified: covered by class row A only) | - |
| T-11-02 | 11-01 | Tampering | oracle-bound files during the probe | high | mitigate | B | verified | procedural, recorded: 11-01-SUMMARY.md:168 (git diff --quiet exit 0 on core, runner, tools, tests, the oracle checker and docs/evidence at the Task 2 commit); the oracle-bound corpus is still hashed by harness.rdp-oracle-authority (runner/CMakeLists.txt:1232) |
| T-11-03 | 11-01 | Elevation of privilege | owner approval scope | high | mitigate | C | verified | procedural, recorded: 11-01-SUMMARY.md:39 (owner answer A, approval not widened, DR-27); 11-14-SUMMARY.md:50 (the one category (c) hunk is the approved one) |
| T-11-SC | 11-01 to 11-29 (29 plans) | Tampering | package installs | low | accept | I | verified | git log over the whole history of dependency manifests and lockfiles (package.json, requirements*.txt, Cargo, pyproject, go.mod, Gemfile, vcpkg, conan): 0 commits; git ls-files: 0 such files |
| T-11-04 | 11-02 | Tampering | header/library skew | high | mitigate | E | verified | unit.core.api.abi-version (core/CMakeLists.txt:1122), unit.core.api.handshake (core/CMakeLists.txt:1217), installed.controls.doctored-header-abi and -size (tools/abi/CMakeLists.txt:582) |
| T-11-05 | 11-02 | Repudiation | status classification | medium | mitigate | E | DEFERRED (not verified: covered by class row E only) | - |
| T-11-06 | 11-02 | Denial of service | C++ host include | low | mitigate | E | DEFERRED (not verified: covered by class row E only) | - |
| T-11-07 | 11-03 | Elevation of privilege | reentrant call from an allocator callback | high | mitigate | F | verified | core/t64_machine.c:3271 and :3318-3323 (in_call set and cleared around callbacks); unit.core.api.reentrant (core/CMakeLists.txt:1153) |
| T-11-08 | 11-03 | Denial of service | caller-triggered poison | high | mitigate | F | verified | unit.core.api.refusals-never-poison (core/CMakeLists.txt:1151); unit.core.api.defect-sites (core/CMakeLists.txt:1157) |
| T-11-09 | 11-03 | Information disclosure | outputs written by a refused or defect call | medium | mitigate | F | DEFERRED (not verified: covered by class row F only) | - |
| T-11-10 | 11-03 | Tampering | sealed-body pins | medium | mitigate | B | DEFERRED (not verified: covered by class row B only) | - |
| T-11-11 | 11-04 | Denial of service | use after unload | high | mitigate | F | verified | unit.core.api.not-ready-table (core/CMakeLists.txt:1192); installed.consumer.ops-unload (tools/abi/CMakeLists.txt:477) |
| T-11-12 | 11-04 | Tampering | storage release on unload | medium | mitigate | F | DEFERRED (not verified: covered by class row F only) | - |
| T-11-13 | 11-04 | Information disclosure | output_status | low | mitigate | F | DEFERRED (not verified: covered by class row F only) | - |
| T-11-14 | 11-05 | Tampering | oracle-bound files | high | mitigate | B | verified | scripts/codemod-phase11.py:31 and :1144 (--scratch-root is the one recorded exception); scripts/check-api-init.py:558 (EXPECTED_CORPUS_PATHS read from the authority checker); harness.rdp-oracle-authority (runner/CMakeLists.txt:1232) |
| T-11-15 | 11-05 | Tampering | runner semantics | medium | mitigate | B | DEFERRED (not verified: covered by class row B only) | - |
| T-11-59 | 11-06 | Tampering | test semantics of core/tests group A | medium | mitigate | B | verified | procedural, recorded: 11-06-SUMMARY.md:64 (group regex, ctest -L unit and the full gate 268 of 268 before the commit) |
| T-11-60 | 11-07 | Tampering | test semantics of core/tests group B | medium | mitigate | B | verified | procedural, recorded: 11-07-SUMMARY.md:66 (group regex 21 of 21, full gate 268 of 268) |
| T-11-61 | 11-08 | Tampering | test semantics of core/tests group C | medium | mitigate | B | verified | procedural, recorded: 11-08-SUMMARY.md:67 (group regex 20 of 20, full gate 268 of 268) |
| T-11-62 | 11-09 | Tampering | test semantics of core/tests group D | medium | mitigate | B | verified | procedural, recorded: 11-09-SUMMARY.md:67 (group regex 41 of 41, full gate 268 of 268) |
| T-11-16 | 11-10 | Denial of service | silent zero struct_size at the flip | medium | mitigate | F | verified | repo.api-init-guard (tools/abi/CMakeLists.txt:57) and repo.api-init-guard-selftest (tools/abi/CMakeLists.txt:71) |
| T-11-17 | 11-11 | Tampering | symbol interposition of core internals by a host | high | mitigate | D | verified | repo.abi-prefix (tools/abi/CMakeLists.txt:86); installed.controls.symbol-collision (tools/abi/CMakeLists.txt:582) |
| T-11-18 | 11-11 | Repudiation | vendored SoftFloat modification | medium | mitigate | G | DEFERRED (not verified: covered by class row G only) | - |
| T-11-19 | 11-11 | Tampering | checker weakened while adapting to the rename | medium | mitigate | B | DEFERRED (not verified: covered by class row B only) | - |
| T-11-20 | 11-12 | Tampering | header/library skew | high | mitigate | E | verified | unit.core.api.handshake (core/CMakeLists.txt:1217); unit.core.api.abi-major-rule (core/CMakeLists.txt:1131) |
| T-11-63 | 11-12 | Tampering | the DEV-11-01 window (bound tests unbuildable in the shared tree) | medium | mitigate | B | DEFERRED (not verified: covered by class row B only) | - |
| T-11-21 | 11-13 | Information disclosure / Tampering | short or long caller structs | high | mitigate | F | verified | unit.core.api.struct-size (core/CMakeLists.txt:1223); installed.consumer.ops-struct-size (tools/abi/CMakeLists.txt:477) |
| T-11-22 | 11-14 | Elevation of privilege | scripts/check-rdp-oracle-authority.py and the authority record | high | mitigate | C | verified | scripts/check-rdp-oracle-authority.py:1153 (--require-approved mode); harness.rdp-oracle-authority (runner/CMakeLists.txt:1232); 11-14-SUMMARY.md:64 (only the pin line of the checker changed, trusted decision pins None) |
| T-11-23 | 11-14 | Tampering | bound-file test semantics | high | mitigate | B | verified | procedural, recorded: 11-14-SUMMARY.md:101 (patch re-proven unchanged in a marked clone at the 11-13 head) and :64 (per-hunk token check, 110 hunks) |
| T-11-24 | 11-15 | Information disclosure | pushed commits | high | mitigate | A | verified | scripts/preflight.sh:745 (pii step: tree and origin/main..HEAD range); gov.pii.repo (tools/rights/CMakeLists.txt:30) |
| T-11-25 | 11-15 | Elevation of privilege | bound commit scope | high | mitigate | C | verified | procedural, recorded: 11-15-SUMMARY.md:28 (independent hunk classification by reverse transform) and :80 (17/92/1 hunks re-derived) |
| T-11-26 | 11-15 | Tampering | shared build tree | medium | mitigate | B | DEFERRED (not verified: covered by class row B only) | - |
| T-11-27 | 11-16 | Information disclosure | installed config files and archive | high | mitigate | D | verified | scripts/check-install.sh:162 (relocation fails when a file still names the original install path); install.abs-paths (tools/abi/CMakeLists.txt:309) |
| T-11-28 | 11-16 | Tampering | consumer independence (supply chain of headers) | high | mitigate | D | verified | repo.consumer-include-guard (tools/abi/CMakeLists.txt:170) and its selftest (tools/abi/CMakeLists.txt:182) |
| T-11-29 | 11-16 | Spoofing | header/library identity | medium | mitigate | D | DEFERRED (not verified: covered by class row D only) | - |
| T-11-30 | 11-16 | Information disclosure | pushed commits | high | mitigate | A | verified | scripts/preflight.sh:745 (pii step); gov.pii.repo (tools/rights/CMakeLists.txt:30) |
| T-11-31 | 11-17 | Information disclosure / Tampering | host clock or entropy leaking into the core | high | mitigate | D | verified | install.abi-symbols (tools/abi/CMakeLists.txt:248; archive-level undefined set compared with docs/abi/installed-undefined.txt, comment at :328) |
| T-11-32 | 11-17 | Tampering | allowlist widening | medium | mitigate | D | DEFERRED (not verified: covered by class row D only) | - |
| T-11-33 | 11-17 | Information disclosure | absolute paths in installed files or archive strings | high | mitigate | D | verified | install.abs-paths (tools/abi/CMakeLists.txt:309) |
| T-11-34 | 11-17 | Tampering | ABI drift between source and installed headers | medium | mitigate | D | DEFERRED (not verified: covered by class row D only) | - |
| T-11-35 | 11-18 | Tampering | hostile state and save blobs through the installed API | high | mitigate | F | verified | installed.consumer.ops-state and installed.consumer.ops-save (tools/abi/CMakeLists.txt:477) |
| T-11-36 | 11-18 | Repudiation | expected values derived from the producer | medium | mitigate | G | DEFERRED (not verified: covered by class row G only) | - |
| T-11-37 | 11-18 | Information disclosure | protected content in tests | high | mitigate | A | verified | tools/abi/CMakeLists.txt:396 (the consumer ROM is the authored composite fixture under the ignored build/ tree); git ls-files of *.z64, *.n64, *.v64: 0; gov.rights.repo (tools/rights/CMakeLists.txt:18) |
| T-11-38 | 11-19 | Tampering | symbol interposition | high | mitigate | D | verified | installed.controls.symbol-collision (tools/abi/CMakeLists.txt:582) |
| T-11-39 | 11-19 | Spoofing | doctored header | high | mitigate | E | verified | installed.controls.doctored-header-abi and installed.controls.doctored-header-size (tools/abi/CMakeLists.txt:582) |
| T-11-40 | 11-19 | Information disclosure | source tree visible to the consumer | medium | mitigate | D | DEFERRED (not verified: covered by class row D only) | - |
| T-11-41 | 11-19 | Tampering | host timing influencing results | medium | mitigate | D | DEFERRED (not verified: covered by class row D only) | - |
| T-11-42 | 11-20 | Tampering | refused calls with side effects | high | mitigate | F | verified | installed.consumer.sequence (tools/abi/CMakeLists.txt:477), tests/installed-consumer/ops.c:771 (admission_unchanged); docs/evidence/phase11-qualification.md:88 (1,285 digests verified, 0 refusals without a digest check) |
| T-11-43 | 11-20 | Elevation of privilege / DoS | memory errors reachable by a host | high | mitigate | F | verified | scripts/check-install.sh:27-29 (sanitize lane, -fsanitize=address,undefined -fno-sanitize-recover=all); docs/evidence/phase11-qualification.md:88-89 (shipped and instrumented, failures=0, no sanitizer report); lane not re-run here |
| T-11-44 | 11-20 | Tampering | data races between instances | medium | mitigate | F | DEFERRED (not verified: covered by class row F only) | - |
| T-11-45 | 11-21 | Information disclosure | pushed commits and install logs | high | mitigate | A | verified | scripts/preflight.sh:745 (pii step); gov.pii.repo (tools/rights/CMakeLists.txt:30) |
| T-11-46 | 11-21 | Repudiation | controls passing for the wrong reason | medium | mitigate | G | DEFERRED (not verified: covered by class row G only) | - |
| T-11-47 | 11-21 | Denial of service | hosted gate over its 900 s limit | medium | mitigate | H | verified | .github/workflows/ci.yml:74 (gate-macos timeout-minutes 15); ci.yml:20 (gate-linux 10) |
| T-11-48 | 11-22 | Denial of service | hostile state blob overflow in the Z product path | medium | mitigate | F | verified | core/t64_state.c:1567 (state_z_products_bounded); core/tests/test_state_import_v26.c:1434 (boundary case); unit.core.state.import-v26-hostile (core/CMakeLists.txt:1779) |
| T-11-49 | 11-22 | Repudiation | contract text versus behavior | medium | mitigate | E | DEFERRED (not verified: covered by class row E only) | - |
| T-11-50 | 11-22 | Information disclosure | new docs | low | mitigate | A | DEFERRED (not verified: covered by class row A only) | - |
| T-11-51 | 11-23 | Tampering | silent ABI change after the candidate bind | high | mitigate | E | verified | repo.abi-freeze-record (tools/abi/CMakeLists.txt:272) and repo.abi-freeze-selftest (tools/abi/CMakeLists.txt:294) |
| T-11-52 | 11-23 | Repudiation | undocumented amendment | medium | mitigate | E | DEFERRED (not verified: covered by class row E only) | - |
| T-11-53 | 11-24 | Repudiation | evidence bound to the wrong inputs | high | mitigate | G | verified | scripts/qualify-phase11.py:47 (--verify RECORD) and :53 (rehearsal refused as final); harness.phase11-qualification (runner/CMakeLists.txt:1139) |
| T-11-54 | 11-24 | Information disclosure | raw logs | medium | mitigate | A | DEFERRED (not verified: covered by class row A only) | - |
| T-11-55 | 11-24 | Spoofing | rehearsal presented as final | medium | mitigate | G | DEFERRED (not verified: covered by class row G only) | - |
| T-11-56 | 11-25 | Repudiation | over-claiming (compatibility, accuracy, final ABI) | high | mitigate | G | verified | gov.claims.repo (tools/claims/CMakeLists.txt:9); docs/claims/phase11.md:92 (not_claimed list) |
| T-11-57 | 11-25 | Information disclosure | evidence documents and pushed commits | high | mitigate | A | verified | scripts/preflight.sh:745 (pii step); gov.pii.repo (tools/rights/CMakeLists.txt:30) |
| T-11-58 | 11-25 | Spoofing | exceptions presented as approvals | medium | mitigate | G | DEFERRED (not verified: covered by class row G only) | - |
| T-11-64 | 11-26 | Tampering | defect branches in output drain/status | low | mitigate | F | verified | unit.core.api.defect-sites (core/CMakeLists.txt:1157) |
| T-11-65 | 11-26 | Repudiation | public header text bound by the freeze record | medium | mitigate | E | DEFERRED (not verified: covered by class row E only) | - |
| T-11-66 | 11-27 | Tampering | t64_machine_advance request/result overlapping instance memory | medium | mitigate | F | verified | tests/installed-consumer/ops.c:984 (advance_aliased) and tests/installed-consumer/sequence.c:828; installed.consumer.ops-advance (tools/abi/CMakeLists.txt:477) |
| T-11-67 | 11-27 | Information disclosure | struct_size read from a garbage pointer | low | mitigate | F | DEFERRED (not verified: covered by class row F only) | - |
| T-11-68 | 11-28 | Spoofing | version control matching text that also appears for a missing package | medium | mitigate | D | verified | installed.controls.version-mismatch-minor and installed.controls.missing-package (tools/abi/CMakeLists.txt:582) |
| T-11-69 | 11-29 | Repudiation | contract text bound by the freeze record | medium | mitigate | E | verified | procedural, recorded: 11-29-SUMMARY.md:105 and :151 (each sentence read against the named code lines before the bind); repo.abi-freeze-record (tools/abi/CMakeLists.txt:272) |

*Status: verified, partial or missing for a spot-verified id; DEFERRED for an id not verified by this
record. Severity: critical > high > medium > low. Mitigation text of each id: its plan's threat_model.*

## Accepted Risks Log

| Risk ID | Threat Ref | Rationale (restated from the plan) | Accepted By | Date |
|---------|------------|------------------------------------|-------------|------|
| AR-11-01 | T-11-SC | no npm, pip or cargo install; the act image is already on disk | Plan disposition (accept) | 2026-12-02 |

No transfer disposition appears in the Phase 11 threat models.

## Open Threats

None. No spot-verified id is partial or missing, and no high or critical id is open. Open threats
are listed here, never waived.

## Batched for the owner

None. No escalation needs an owner stop.

## Deferred verification

28 ids are DEFERRED (not verified): each is medium or low severity, is not needed by the sampling rule
and is covered by its class row only. They are carried into docs/evidence/phase15-carry.md and the
CARRY-02 line of the Phase 15 close record as deferred verification, never as verified.

| Class | Deferred ids | Reason |
|-------|--------------|--------|
| A | T-11-01, T-11-50, T-11-54 | bounded closure of plan 15-10: not spot-verified, covered by class row A only |
| B | T-11-10, T-11-15, T-11-19, T-11-63, T-11-26 | bounded closure of plan 15-10: not spot-verified, covered by class row B only |
| D | T-11-29, T-11-32, T-11-34, T-11-40, T-11-41 | bounded closure of plan 15-10: not spot-verified, covered by class row D only |
| E | T-11-05, T-11-06, T-11-49, T-11-52, T-11-65 | bounded closure of plan 15-10: not spot-verified, covered by class row E only |
| F | T-11-09, T-11-12, T-11-13, T-11-44, T-11-67 | bounded closure of plan 15-10: not spot-verified, covered by class row F only |
| G | T-11-18, T-11-36, T-11-46, T-11-55, T-11-58 | bounded closure of plan 15-10: not spot-verified, covered by class row G only |

## Security Audit Trail

| Audit Date | Threat ids | Classes | Spot-verified | High or critical (all verified) | Deferred | Open | Run By |
|------------|-----------|---------|---------------|---------------------------------|----------|------|--------|
| 2026-12-02 | 70 | 9 | 42 | 30 | 28 | 0 | plan 15-10 executor (retroactive, bounded, audited source 84bebfc) |

Checks re-run for this record at the audited source: every CTest name cited in this record plus the
unit.core.api., host.pump. and installed.consumer.ops- families, in one ctest invocation of the gate
build (75 names with their fixture setups, 75 passed, 28.91 s), sh scripts/pii-scan.sh --tree (0
findings), and the git log and git ls-files queries named in the rows. Not re-run: the sanitizer and TSan lanes of scripts/check-install.sh
(their results are cited from the qualification record), mutant re-kills and the closed qualifiers' native
stages. Procedural mitigations are verified by the archived record line that recorded them, not by a
re-run of the procedure.

42 of 70 ids are spot-verified with no partial or missing row and no high or critical id open; 28 rows are DEFERRED and are not counted as secured evidence.

Verdict: secured
