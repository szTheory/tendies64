---
phase: "12"
slug: minimal-host-playable-homebrew-and-final-bind
status: verified
threats_open: 0
asvs_level: 1
block_on: high
created: "2026-12-02"
audited_source: 84bebfc
---

# Phase 12 — Security

> Retroactive per-phase security record (plan 15-10, CARRY-02): threat register, class closure, accepted
> risks and audit trail. Written after the phase was archived; a bounded, table-driven closure, not a
> per-id deep audit.

Sampling rule: every threat class has at least one spot-verified id; every plan has at least min(2, its id count) spot-verified ids; every critical or high severity id is individually verified

Method: every threat id of the threat_model tables of the 18 archived plan files of Phase 12 is listed once
(an id named by several plans, such as the package-install id, is one row naming its plans). Ids are
grouped into threat classes; each class has one closure row naming the shared mitigation and the enforcing
test or check. A spot-verified id carries a file and line, or a CTest name with its registration line,
read at the audited source 84bebfc during this task; procedural mitigations are verified against the archived
record line that recorded them. Every other id is DEFERRED: it is not verified and is covered by its
class row only.

## Trust Boundaries

| Boundary | Description | Data Crossing |
|----------|-------------|---------------|
| Title oracle and guest | Authored oracle and title guest, independent of the runner | Expected frames, audio, save, transcript |
| Host pump | Host loop driving the installed API with scripted input | Input scripts, video packets, clock values |
| Bound ABI 1.0 | The freeze record and its goldens after the bind | Header, symbols, layout, status classes |
| Published repository | Public commits, evidence documents and claims | Commit content (PII, paths, protected material) |
| CI and qualification | Hosted gate and the private Phase 12 qualification record | Workflow, raw logs, records under build/ |

## Threat Classes

| Class | Threat class | Ids | Shared mitigation | Enforcing test or check | Spot-verified ids |
|-------|--------------|-----|-------------------|-------------------------|-------------------|
| A | Information disclosure / published records, pushed commits, logs and protected content | 8 | PII and rights scans before every commit and push; ROMs and raw logs stay under the ignored build/ tree; private records mode 0700 | gov.pii.repo (tools/rights/CMakeLists.txt:30), gov.rights.repo (tools/rights/CMakeLists.txt:18), preflight pii step (scripts/preflight.sh:745) | T-12-01, T-12-07, T-12-17, T-12-33, T-12-39, T-12-46, T-12-50 |
| B | Tampering / oracle and pin independence (G6) | 8 | expectations come only from the authored oracle; runner and consumer pins are labelled not independent | harness.title-oracle (runner/CMakeLists.txt:1051), installed.consumer.literals (tools/abi/CMakeLists.txt:414), scripts/check-host-title.py:42-43 | T-12-04, T-12-08, T-12-11, T-12-15 |
| C | Repudiation / controls, claims and evidence records | 15 | controls pass only on their own comparator text; claims checked for tier, not_claimed and reserved words; qualification records refuse rehearsals | gov.claims.repo (tools/claims/CMakeLists.txt:9), harness.phase12-qualification (runner/CMakeLists.txt:1156) | T-12-49 |
| D | Tampering / the bound ABI, the freeze record and the amendment path | 11 | every golden recomputed, minor-plus-rows rule, stale-text guard, staged bind proven in a scratch clone | repo.abi-freeze-record (tools/abi/CMakeLists.txt:272), repo.abi-freeze-selftest (tools/abi/CMakeLists.txt:294), repo.stale-freeze-text (tools/abi/CMakeLists.txt:101) | T-12-37, T-12-52, T-12-42, T-12-54, T-12-45, T-12-56 |
| E | Tampering, denial of service and elevation / the host pump and host isolation | 10 | host built only against the moved prefix, include and isolation guards, SDL policy, pump caps and stall rule pinned by unit cases | host.pump.* (tools/hostcheck/CMakeLists.txt:18-125), repo.host-include-guard (:141), repo.host-isolation (:169), repo.host-policy (:186) | T-12-22, T-12-24, T-12-28 |
| F | Tampering / authored title guest, consumer fixtures and runner caps | 4 | authored guest idioms only, consumer include check, runner caps unchanged | repo.consumer-include-guard (tools/abi/CMakeLists.txt:170), scripts/check-consumer-includes.sh | T-12-14 |
| G | Denial of service / hosted gate time | 2 | job time limits in the workflow and the G4 reversal rule | .github/workflows/ci.yml:74 (gate-macos timeout-minutes 15) | T-12-19 |
| H | Tampering / package installs | 1 | no package manager install; no dependency manifest or lockfile is tracked | git log over the whole history for dependency manifests and lockfiles: 0 commits | T-12-SC |

## Threat Register

| Threat ID | Plans | Category | Component | Severity | Disposition | Class | Status | Evidence at 84bebfc |
|-----------|-------|----------|-----------|----------|-------------|-------|--------|-------------|
| T-12-01 | 12-01 | Information disclosure | PIN-IMPACT.md LibFuturo section and preflight output | medium | mitigate | A | verified | git grep of LIBFUTURO_DIR outside .planning: no tracked file writes a path value; scripts/preflight.sh:745 (pii step); gov.pii.repo (tools/rights/CMakeLists.txt:30) |
| T-12-02 | 12-01 | Tampering | decision record drift between oracle and guest | medium | mitigate | B | DEFERRED (not verified: covered by class row B only) | - |
| T-12-03 | 12-01 | Repudiation | G4 exception read as an approval | low | mitigate | C | DEFERRED (not verified: covered by class row C only) | - |
| T-12-SC | 12-01 to 12-18 (18 plans) | Tampering | package installs | low | accept/mitigate | H | verified | git log over the whole history of dependency manifests and lockfiles (package.json, requirements*.txt, Cargo, pyproject, go.mod, Gemfile, vcpkg, conan): 0 commits; git ls-files: 0 such files |
| T-12-04 | 12-02 | Tampering | oracle independence (G6) | high | mitigate | B | verified | harness.title-oracle (runner/CMakeLists.txt:1051, --selftest plus --check of fixtures/title/title.expected.json) |
| T-12-05 | 12-02 | Tampering | malformed or ambiguous input script | medium | mitigate | B | DEFERRED (not verified: covered by class row B only) | - |
| T-12-06 | 12-02 | Repudiation | a blank screen passing as a frame | medium | mitigate | B | DEFERRED (not verified: covered by class row B only) | - |
| T-12-07 | 12-03 | Information disclosure | a ROM or payload committed by mistake | high | mitigate | A | verified | git ls-files of *.z64, *.n64, *.v64: 0; gov.rights.repo (tools/rights/CMakeLists.txt:18) |
| T-12-08 | 12-03 | Tampering | probe output used as an expectation (G6) | high | mitigate | B | verified | scripts/check-host-title.py:42-43 (expectations read only from title.expected.json and the labelled pins file); no probe output tracked (git ls-files) |
| T-12-09 | 12-03 | Tampering | oracle-authority request drift | medium | mitigate | B | DEFERRED (not verified: covered by class row B only) | - |
| T-12-10 | 12-03 | Elevation of privilege | unqualified guest idiom (handler, TLB, delay loop) | medium | mitigate | F | DEFERRED (not verified: covered by class row F only) | - |
| T-12-11 | 12-04 | Tampering | runner-recorded pins presented as independent (G6) | high | mitigate | B | verified | fixtures/title/title.runner-pins.json:6 and :13 (labels 'consumer-recorded pin, not independent' and 'runner-recorded pin, not independent'); docs/claims/phase12.md:151 (pins listed as not independent) |
| T-12-12 | 12-04 | Repudiation | a control passing for an unrelated reason | medium | mitigate | C | DEFERRED (not verified: covered by class row C only) | - |
| T-12-13 | 12-04 | Denial of service | runner cap or raw-capture limit hit | medium | mitigate | F | DEFERRED (not verified: covered by class row F only) | - |
| T-12-14 | 12-05 | Tampering | consumer independence (source-tree leak) | high | mitigate | F | verified | repo.consumer-include-guard (tools/abi/CMakeLists.txt:170) and its selftest (:182) |
| T-12-15 | 12-05 | Tampering | recorded pins presented as independent (G6) | high | mitigate | B | verified | installed.consumer.literals (tools/abi/CMakeLists.txt:414; scripts/check-consumer-literals.py) |
| T-12-16 | 12-05 | Tampering | save import of a malformed image | low | accept | F | DEFERRED (not verified: covered by class row F only) | - |
| T-12-17 | 12-06 | Information disclosure | pushed commits, ROMs and logs | high | mitigate | A | verified | scripts/preflight.sh:745 (pii step); gov.pii.repo (tools/rights/CMakeLists.txt:30); gov.rights.repo (tools/rights/CMakeLists.txt:18) |
| T-12-18 | 12-06 | Repudiation | controls passing for the wrong reason | medium | mitigate | C | DEFERRED (not verified: covered by class row C only) | - |
| T-12-19 | 12-06 | Denial of service | hosted gate over its 900 s limit | medium | mitigate | G | verified | .github/workflows/ci.yml:74 (gate-macos timeout-minutes 15) and :20 (gate-linux 10) |
| T-12-20 | 12-07 | Tampering | oversized video packet vs host buffer | medium | mitigate | E | DEFERRED (not verified: covered by class row E only) | - |
| T-12-21 | 12-07 | Denial of service | backpressure loop that never ends | medium | mitigate | E | DEFERRED (not verified: covered by class row E only) | - |
| T-12-22 | 12-07 | Tampering | host reaching core internals | high | mitigate | E | verified | repo.host-include-guard (tools/hostcheck/CMakeLists.txt:141) and repo.host-include-guard-selftest (:154) |
| T-12-23 | 12-07 | Tampering | SDL leaking into the core (SC3) | medium | mitigate | E | DEFERRED (not verified: covered by class row E only) | - |
| T-12-24 | 12-08 | Tampering | hostile or oversized input script (ASVS V5) | medium | mitigate | E | verified | host/pump/t64h_script.h:29-30 (65,536-byte and 4,096-event caps); host.pump.script (tools/hostcheck/CMakeLists.txt:125) |
| T-12-25 | 12-08 | Denial of service | event queue exhaustion | low | mitigate | E | DEFERRED (not verified: covered by class row E only) | - |
| T-12-26 | 12-08 | Tampering | frame copy overrun (ASVS V5) | medium | mitigate | E | DEFERRED (not verified: covered by class row E only) | - |
| T-12-27 | 12-08 | Repudiation | a speed claim derived from the pump | low | mitigate | C | DEFERRED (not verified: covered by class row C only) | - |
| T-12-28 | 12-09 | Tampering | vendoring or fetching SDL by accident (D4, ASVS V14) | high | mitigate | E | verified | repo.host-policy (tools/hostcheck/CMakeLists.txt:186) and repo.host-policy-selftest (:199) |
| T-12-29 | 12-09 | Information disclosure | local paths in lane logs | medium | mitigate | A | DEFERRED (not verified: covered by class row A only) | - |
| T-12-30 | 12-09 | Repudiation | branding or product name in host strings (D7) | medium | mitigate | E | DEFERRED (not verified: covered by class row E only) | - |
| T-12-31 | 12-09 | Elevation of privilege | SDL lane leaking into the required gate | medium | mitigate | E | DEFERRED (not verified: covered by class row E only) | - |
| T-12-32 | 12-09 | Repudiation | smoke read as rendering correctness | low | mitigate | C | DEFERRED (not verified: covered by class row C only) | - |
| T-12-33 | 12-10 | Information disclosure | sibling checkout path or private details | medium | mitigate | A | verified | git grep of LIBFUTURO_DIR outside .planning: no path value written; gov.pii.repo (tools/rights/CMakeLists.txt:30) |
| T-12-34 | 12-10 | Repudiation | a support claim from the evaluation | medium | mitigate | C | DEFERRED (not verified: covered by class row C only) | - |
| T-12-35 | 12-10 | Tampering | an adapter shaping the core API | medium | mitigate | D | DEFERRED (not verified: covered by class row D only) | - |
| T-12-36 | 12-11 | Tampering | an ergonomics wish passed off as a defect | medium | mitigate | D | DEFERRED (not verified: covered by class row D only) | - |
| T-12-37 | 12-11 | Tampering | a silent edit of a bound element | high | mitigate | D | verified | repo.abi-freeze-record (tools/abi/CMakeLists.txt:272) |
| T-12-38 | 12-11 | Repudiation | an untriggered slot leaving changes | low | mitigate | C | DEFERRED (not verified: covered by class row C only) | - |
| T-12-39 | 12-12 | Information disclosure | pushed commits and SDL lane logs | high | mitigate | A | verified | scripts/preflight.sh:745 (pii step); gov.pii.repo (tools/rights/CMakeLists.txt:30) |
| T-12-40 | 12-12 | Repudiation | a weak pump test that cannot fail | medium | mitigate | C | DEFERRED (not verified: covered by class row C only) | - |
| T-12-41 | 12-12 | Denial of service | hosted gate over its 900 s limit | medium | mitigate | G | DEFERRED (not verified: covered by class row G only) | - |
| T-12-52 | 12-13 | Tampering | a generalized rule that accepts a wrong minor (bound or candidate) | high | mitigate | D | verified | repo.abi-freeze-selftest (tools/abi/CMakeLists.txt:294) |
| T-12-53 | 12-13 | Tampering | a stale or line-wrapped "provisional" site missed by a one-line grep | medium | mitigate | D | DEFERRED (not verified: covered by class row D only) | - |
| T-12-42 | 12-14 | Tampering | a layout or symbol change slipping into the bind | high | mitigate | D | verified | repo.abi-freeze-record (tools/abi/CMakeLists.txt:272) recomputes every golden |
| T-12-43 | 12-14 | Repudiation | 1.0 read as a release or a D6 decision | medium | mitigate | C | DEFERRED (not verified: covered by class row C only) | - |
| T-12-44 | 12-14 | Denial of service | version controls passing for the wrong reason after the move | medium | mitigate | C | DEFERRED (not verified: covered by class row C only) | - |
| T-12-54 | 12-14 | Tampering | a partial or unproven bind commit (interrupted staged state) | high | mitigate | D | verified | procedural, recorded: 12-14-SUMMARY.md:63 (one commit of exactly the 10 staging files) and :74 (staged bind proven by a full gate in a scratch clone) |
| T-12-45 | 12-15 | Tampering | stale "provisional" text regressing after the bind | low | mitigate | D | verified | repo.stale-freeze-text (tools/abi/CMakeLists.txt:101) and repo.stale-freeze-text-selftest (:113) |
| T-12-55 | 12-15 | Tampering | a relabel edit moving a sealed body, a __LINE__ value or a bound block line | medium | mitigate | D | DEFERRED (not verified: covered by class row D only) | - |
| T-12-56 | 12-16 | Tampering | a bound-API defect "fixed" by editing the header or the test after the bind | high | mitigate | D | verified | procedural, recorded: 12-16-SUMMARY.md:13 and :117 (verification-only case, passed on its first run, no defect row); unit.core.api.abi-major-rule (core/CMakeLists.txt:1131), install.abi-1.0-consumer (tools/abi/CMakeLists.txt:512) |
| T-12-57 | 12-16 | Repudiation | the Linux version-control run silently absent | medium | mitigate | C | DEFERRED (not verified: covered by class row C only) | - |
| T-12-58 | 12-16 | Denial of service | a major-version control passing for an unrelated reason | medium | mitigate | C | DEFERRED (not verified: covered by class row C only) | - |
| T-12-46 | 12-17 | Information disclosure | private qualification logs | high | mitigate | A | verified | scripts/qualify-phase12.py:1129 (private root created with mode 0o700); scripts/qualify-phase12.py:10 (no symlink) |
| T-12-47 | 12-17 | Repudiation | a rehearsal presented as final evidence, or an SDL skip presented as a pass | medium | mitigate | C | DEFERRED (not verified: covered by class row C only) | - |
| T-12-48 | 12-17 | Tampering | a stale bound input after the record | medium | mitigate | D | DEFERRED (not verified: covered by class row D only) | - |
| T-12-49 | 12-18 | Repudiation | over-claiming (compatibility, real-time, rendering, LibFuturo, stability beyond the record, an SDL skip read as SC2 closed) | high | mitigate | C | verified | gov.claims.repo (tools/claims/CMakeLists.txt:9); docs/claims/phase12.md:104, :151 and :193 (not_claimed lists) |
| T-12-50 | 12-18 | Information disclosure | evidence documents and pushed commits | high | mitigate | A | verified | scripts/preflight.sh:745 (pii step); gov.pii.repo (tools/rights/CMakeLists.txt:30) |
| T-12-51 | 12-18 | Spoofing | exceptions or the owner checklist presented as approvals or attestations | medium | mitigate | C | DEFERRED (not verified: covered by class row C only) | - |

*Status: verified, partial or missing for a spot-verified id; DEFERRED for an id not verified by this
record. Severity: critical > high > medium > low. Mitigation text of each id: its plan's threat_model.*

## Accepted Risks Log

| Risk ID | Threat Ref | Rationale (restated from the plan) | Accepted By | Date |
|---------|------------|------------------------------------|-------------|------|
| AR-12-01 | T-12-SC | no npm, pip, cargo or system package is installed; the act image is already on disk | Plan disposition (accept) | 2026-12-02 |
| AR-12-02 | T-12-16 | the image is the consumer's own export of the authored guest; import refusals are already tested by ops-save | Plan disposition (accept) | 2026-12-02 |

No transfer disposition appears in the Phase 12 threat models.

## Open Threats

None. No spot-verified id is partial or missing, and no high or critical id is open. Open threats
are listed here, never waived.

## Batched for the owner

None. No escalation needs an owner stop.

## Deferred verification

35 ids are DEFERRED (not verified): each is medium or low severity, is not needed by the sampling rule
and is covered by its class row only. They are carried into docs/evidence/phase15-carry.md and the
CARRY-02 line of the Phase 15 close record as deferred verification, never as verified.

| Class | Deferred ids | Reason |
|-------|--------------|--------|
| A | T-12-29 | bounded closure of plan 15-10: not spot-verified, covered by class row A only |
| B | T-12-02, T-12-05, T-12-06, T-12-09 | bounded closure of plan 15-10: not spot-verified, covered by class row B only |
| C | T-12-03, T-12-12, T-12-18, T-12-27, T-12-32, T-12-34, T-12-38, T-12-40, T-12-43, T-12-44, T-12-57, T-12-58, T-12-47, T-12-51 | bounded closure of plan 15-10: not spot-verified, covered by class row C only |
| D | T-12-35, T-12-36, T-12-53, T-12-55, T-12-48 | bounded closure of plan 15-10: not spot-verified, covered by class row D only |
| E | T-12-20, T-12-21, T-12-23, T-12-25, T-12-26, T-12-30, T-12-31 | bounded closure of plan 15-10: not spot-verified, covered by class row E only |
| F | T-12-10, T-12-13, T-12-16 | bounded closure of plan 15-10: not spot-verified, covered by class row F only |
| G | T-12-41 | bounded closure of plan 15-10: not spot-verified, covered by class row G only |

## Security Audit Trail

| Audit Date | Threat ids | Classes | Spot-verified | High or critical (all verified) | Deferred | Open | Run By |
|------------|-----------|---------|---------------|---------------------------------|----------|------|--------|
| 2026-12-02 | 59 | 8 | 24 | 18 | 35 | 0 | plan 15-10 executor (retroactive, bounded, audited source 84bebfc) |

Checks re-run for this record at the audited source: every CTest name cited in this record plus the
unit.core.api., host.pump. and installed.consumer.ops- families, in one ctest invocation of the gate
build (75 names with their fixture setups, 75 passed, 28.91 s), sh scripts/pii-scan.sh --tree (0
findings), and the git log and git ls-files queries named in the rows. Not re-run: the sanitizer and TSan lanes of scripts/check-install.sh
(their results are cited from the qualification record), mutant re-kills and the closed qualifiers' native
stages. Procedural mitigations are verified by the archived record line that recorded them, not by a
re-run of the procedure.

24 of 59 ids are spot-verified with no partial or missing row and no high or critical id open; 35 rows are DEFERRED and are not counted as secured evidence.

Verdict: secured
