# v1.4 Evidence and v1.3 Debt Lens

**Lens:** libdragon ROM Runner — qualification, CI/local-first cost, exact evidence, and carry-in triage  
**Researched:** 2026-12-04  
**Candidate goal:** A pinned, unmodified libdragon-built ROM boots and reports pass/fail headlessly, with a new named boot/profile path and only the CPU/OS behavior needed by that guest.  
**Confidence:** HIGH for project-state/code observations and saved v1.3 measurements; MEDIUM for current upstream/toolchain facts from official documentation.  
**Boundary:** Read-only. No third-party repository was cloned; no package, ROM, or protected binary was downloaded, run, or compiled; no tests or hardware were used.

## Recommendation

Keep v1.4 to one internally authored diagnostic guest, built with a pinned stable libdragon SDK/toolchain, admitted as one exact standard N64 ROM under one additive profile, and run to an explicit machine-readable terminal result. Treat its ELF and map as build/provenance inputs, not as console machine media; if raw ELF execution is actually required, define it as a separate bounded admission contract before planning. Keep upstream `libdragon/tests` ROMs and other externally authored diagnostic ROMs out of public CI and public result uploads while D2 remains unresolved. A public authored smoke route may continue only after its full source, boot, linked-object, and generated-ROM closure passes the project's rights review.

Use a pinned official prebuilt MIPS toolchain package or container only after its package provenance, hashes, install hooks, exact component versions, and license closure are audited. The official libdragon guide estimates a source-built toolchain at about an hour and 7 GB peak disk, compared with about a minute for the libdragon library build. Rebuilding that toolchain inside every gate job is a poor fit for the existing 750-second cold macOS gate. Source-building remains a fallback if no acceptable prebuilt input is available, but should be a bounded one-time toolchain preparation, not a repeated PR-gate cost.

The milestone should not claim “libdragon support” or hardware accuracy. It can claim that one specific build of Tendies64 ran one specific rights-cleared libdragon-built authored ROM under one profile and returned the expected guest result. New code touching core admission or guest execution needs the 29-profile digest sweep re-based at the relevant close and a fresh ASan/UBSan lane for the changed core and parser. Close the narrow v1.3 claim/document discrepancies that affect those claims; defer unrelated historical cleanup.

## Decision and Tradeoff Matrix

| Decision | Recommendation | Alternative | Tradeoff / boundary |
|---|---|---|---|
| Guest corpus | One project-authored test guest built with libdragon | Upstream libdragon test suite | The upstream suite adds independent expectations but broadens rights, assets, CPU/OS scope, and plan count. Keep it local only until per-ROM rights are reviewed and D2 authorizes any public use/results. |
| Machine input | Canonical `.z64`/ROM bytes; ELF/map remain provenance | Load raw ELF in the emulator | A standard ROM follows console-visible media and current ROM admission. Direct ELF adds host-only executable semantics and a new parser; use it only if a named consumer needs it and give it a separate admission/profile contract. |
| SDK versioning | Pin stable `n64brew/libdragon` commit and the exact toolchain release/asset separately | Floating `trunk`, preview, or “latest” | Upstream says stable aims to preserve application compatibility while preview can change APIs. Current release notes show source and toolchain releases are not the same moving object; bind both. |
| Toolchain path | Hash-pinned official prebuilt package/container after pre-use audit | Build GCC/Newlib/Binutils from source in every CI job | Prebuilt saves substantial wall time but shifts work to package provenance, install-hook, and rights audit. Rebuilding from source improves provenance but is documented as roughly an hour and 7 GB peak disk; avoid doing it in each gate. |
| Public CI | Authored guest only, after full rights closure; preserve existing public authored smoke lane | Publish upstream ROMs/results | D2 blocks public external diagnostic ROM lanes and artifacts. Do not interpret a repository-level Unlicense or a hash as permission. |
| Host matrix | First measure one actual runner path; use the existing host gates and add only distinct host-side guest coverage | Rebuild the whole N64 toolchain on every host for every run | A shared ROM artifact can reduce duplicate compile cost but is itself an upload/publication path and is not automatically allowed. If rights and D2 do not authorize transfer, keep the new path local or build/run inside one bounded gate lane. |
| Evidence identity | Bind `profile_id`, ROM SHA-256, `build_id`, source revision, toolchain/SDK digests, expected-result digest, and exact run receipts separately | Treat profile hash or Git SHA as the complete identity | Machine profile, content, executable, toolchain, and test expectation identify different things; collapsing them hides change. |

## Evidence Contract for a Passing ROM

The first passing claim should bind the following tuple. Missing one element narrows or invalidates the claim; do not infer it from an adjacent record.

| Evidence item | Required record | What it establishes |
|---|---|---|
| Guest source | Source commit/files, provenance, author, and rights row for every source/asset | Identity and permitted use of the authored test guest; not CPU correctness |
| SDK/toolchain | libdragon commit; toolchain archive/container digest; GCC, Newlib, Binutils and package versions; package origin and pre-use audit; install/build commands and flags | Which producer created the artifact; a version string alone is insufficient |
| Boot/runtime closure | Exact IPL3 hash and recipe; link map; selected object/archive members and included sections; embedded resource inventory; per-file license/rights record | What code/data is in the ROM; root SDK license alone is insufficient |
| Built artifact | ELF and final byte-order-canonical ROM SHA-256, byte length, header/profile expectations, and proof that the executed file is these bytes | Exact input to the emulator; an ELF hash is not a ROM hash |
| Machine profile | Stable profile ID and full behavior-bearing descriptor, TV/region, RAM, media, boot route, IPL3 identity, policy versions and intended limits | Exact model configuration; not a code revision or hardware qualification |
| Expected result | Independently authored result contract/digest and exact case inventory, committed before the run | The oracle/denominator; never derive the expected result from the current emulator output |
| Run | `T64_BUILD_ID`, source revision, profile ID, ROM SHA-256, command, output bytes/digest, guest progress/terminal state, time/resource bounds, and CI run ID per platform | That this exact runner build reached and classified this exact guest input |
| Outcome classes | Separate boot failure, guest failure, timeout, missing/invalid result, unsupported CPU/OS, harness failure, and pass; include missing/skipped counts | A PASS means every required case reached its terminal check; it cannot hide an unexecuted case |
| Retention | Sanitized portable receipt plus exact tested artifact/binding retained only where rights allow | Future audit/replay boundary; GitHub run IDs alone are temporary evidence |

### Minimum Negative Controls

- Valid setup and one real instruction/progress event through the production runner entrypoint before exercising refusal paths.
- Wrong profile, wrong ROM digest, malformed/truncated/oversized input, and refusal before guest execution, with the machine state unchanged.
- Guest test failure, missing terminal marker, malformed result record, wrong expected value, timeout, and process/harness failure each classify as their own non-pass outcome.
- Exact inventory mutation proving the checker detects an omitted required case; a CTest name count or a self-comparing result walker is not enough.
- If any shared core behavior changes, an affected-owner cohort for all committed guests on those profile IDs before the full gate.

**Evidence tier:** The result is software execution evidence for one ROM/profile/build. It is not physical-console qualification, a comparison against silicon, broad game compatibility, a result for every SDK app, or an independent oracle unless the expected values genuinely come from primary documentation/hand derivation independent of the emulator.

## Local-First and CI Cost Plan

**Saved measurement:** v1.3's cold hosted macOS gate was 689 seconds against the 750-second GATE-05 cap, with the cache-miss line. That leaves 61 seconds on that run, not a stable allowance. The v1.3 hosted pair passed 452/452 tests on its recorded head; later pushes were also green. The official libdragon installation guide documents source-building the MIPS toolchain as a long operation (about an hour or more, with 7 GB peak disk). These observations make per-job source toolchain builds especially risky.

**Recommended order before hosted qualification:**

1. Run the repository's quick rights/provenance, PII, workflow, manifest, exact-source, test-inventory, plan and CTest-regex checks. Review all selected ROM/tool inputs before acquisition and all install hooks before first use.
2. In an isolated ignored workspace, assemble/build one authored ROM with the exact pinned inputs. Save the build command, compiler and linker identities, map, ELF/ROM hashes, and composition/rights closure. Inspect the result before execution.
3. Run one bounded actual guest through the production runner path, then the low-cost wrong-result/refusal controls. This catches command/entrypoint mistakes before long gates, consistent with AUTONOMY's first-use rule.
4. Reproduce Linux CI locally with the already-audited runner image via `act` (`act -l`/`-n` plus the supported architecture path). Treat it as preflight only; authenticated hosted Linux and macOS results remain the evidence for hosted claims.
5. Read current per-step and cold-cache timings, register `COST` for any new test above 10 seconds, compare each CTest/wrapper timeout with measured test times, then run the one required cold hosted pair. Inspect CI/CD critical path and append the run/efficiency record afterward.

Avoid adding independent test jobs, broad matrices, caches, or concurrency before the measurement shows a real critical-path bottleneck. If the official package is downloaded each run, pin and verify its digest before unpacking. If a build artifact moves between jobs, decide rights and D2 coverage before enabling upload; GitHub Actions artifacts are explicitly uploaded and public repository retention defaults to 90 days (configurable 1–90 days), so they are not a durable archive or an implicit publication approval.

## v1.3 Close Debt Against the v1.4 Goal

The v1.3 audit is **accepted `tech_debt`**, not a failed milestone: 22/22 requirements, 3/3 phases, 22/22 integration links and 4/4 flows passed in the recorded audit. Keep that distinction; do not reopen all historical work. The table below uses **MUST**, **CONDITIONAL**, **DEFER**, and **OUT OF SCOPE** for v1.4 planning, not as retrospective changes to v1.3.

| v1.3 audit item | v1.4 disposition | Why / bounded action |
|---|---|---|
| F-143: local `linux-compile` remains strict on the aarch64 container; hosted gate-linux is authority | **DEFER historical redesign; MUST honor evidence boundary** | Keep the recorded limitation. For a new Linux-specific tool/runner step, use an `act`/actual target-image preflight when available and hosted Linux as the authority. Do not claim this existing aarch64 compile is equivalent to hosted Linux; do not force an emulated architecture unless the task needs it and cost is measured. |
| Phase 13 used 17 plans under recorded G5 exception; 38/40 milestone plans used | **OUT OF SCOPE** | Historical exception is accepted; no code fix exists. Do not inherit an exception. v1.4 gets at most 3 phases, 12 initial/15 total plans per phase, 4 tasks/about 45 minutes per plan, target 30–36 and hard cap 40 total. |
| PERF-01 has only qtrace/qmix, no qrdpq/triangle workload | **DEFER** | Candidate makes PERF-02 conditional on measurement, not a promise. Do not add benchmark workloads solely to complete v1.3's earlier performance matrix. If v1.4 measures a named ROM, report it separately from CI setup/queue/build time and keep output identical. |
| qmix fixture `source.revision` stale; SHA-256 is binding and repo qualifier passes | **DEFER unless reused** | If v1.4 uses qmix evidence/source record, correct the source-revision metadata in a bounded evidence-only edit and preserve the original fixture bytes. Otherwise do not relabel/rebuild qmix or re-run its qualification. |
| W1: runner's `(27,V3)` export branch is dead because runner refuses all si-v3 profiles; state-container docs overstate it; core coverage complete | **CONDITIONAL MUST RESOLVE** | State whether runner state export is in v1.4. If yes, add a reachable positive test through the accepted si-v3/new-profile fixture and a refusal control. If no, correct the current spec wording and exclude runner state export from v1.4 claims. Do not widen the fixture allowlist or add state import/export just to clear the debt. |
| W2: digest sweep not re-based on 29 registered IDs after delisting | **MUST** | Re-base the sweep before behavior/profile changes and rerun at the final profile registration/close. Require prior registered profile behavior/bytes unchanged, except explicitly versioned new IDs. Add any v1.4 ID to the new-family evidence without rewriting earlier pins. The per-guest v1.3 pins are only regression guards, not a digest sweep. |
| W3: no ASan preset evidence for v1.3 core; `build/asan` is stale | **MUST for v1.4 core/admission changes** | The candidate adds ROM/ELF and boot-sensitive paths; run a fresh sanitizer build on the changed core parser and its bounded hostile-input cases. Do not call stale ASan output current evidence. Scope to touched code; this does not authorize an unbounded sanitizer/fuzz campaign. |
| W4 R-1/R-2 limits are in plan/code comments, not both final claims/profile limits | **MUST before citing v1.3 claims** | Publish the bounded composite/state limitation and exact flat edge-only triangle rule in active claims/profile-limit docs that v1.4 references. Don't imply inherited profile-wide RDP accuracy. The existing claim already names the flat case, but the audit's stated source boundary still needs a clear claim/limits summary. |
| W4: 31 files/86 lines retain dated “provisional/re-recorded” language | **DEFER bulk cleanup; MUST fix active v1.4 source docs** | Correct only the live claims, limits, or API/profile docs used for v1.4 where current registration status affects meaning. No mass text sweep through archived plans/reviews; preserve historical statements as historical. |
| W4: claim-check `RECORDS` is hand-curated; v1.3 claims lack hosted run IDs in-file | **MUST for the new claim; narrow v1.3 receipt correction is useful** | For v1.4, enumerate the full claim set mechanically or test the claim checker against the complete current records; put the authenticated hosted run IDs in the claim/evidence record, not only an unrelated log. A bounded link/receipt correction for v1.3 is reasonable if the same file is touched, but it does not require rerunning the old ROM. |
| W5: descriptor AI/RDP policy strings inherit si-v2 wording | **MUST for the new profile; freeze old descriptors** | New descriptors must name the actual selected policy/version. Keep registered v1.3 profile strings/digests immutable unless there is an explicit new ID. The “profile hash does not distinguish v1.3 heads” is not itself a defect: profile hash identifies machine configuration, while build identity identifies production code. Never put HEAD into the profile digest. |
| 28 judgment-tier prohibitions unverified; `human_verification` non-blocking owner-attested | **DEFER / non-blocking** | AUTONOMY explicitly treats human-needed review as non-blocking and never a must-have. Record limitations as non-authoritative. This does not authorize physical testing, third-party ROM use, or owner risk acceptance. |
| Two gate scripts read archived Phase 12/13 records | **DEFER unless a path changes** | Existing repo lint allows these readers. If v1.4 moves/removes an archive or edits those scripts, repoint and test the actual reader path in that narrow change; do not move phase directories as cleanup. |
| 63 Phase 11/12 security IDs marked DEFERRED, never verified (28 + 35) | **DEFER historical rows; MUST review new input surface** | The carry record states all were medium/low, not required by its sampling rule, with zero open threats at the audited source. Keep them labeled deferred. Review the new ROM/ELF admission, package/install path, result parser and changed runner boundaries; do not convert the 63 into a blanket v1.4 re-audit. |
| `scripts/abi11-scratch-seed.sh` remains in tree | **DEFER / OUT OF SCOPE** | A throwaway tool is cleanup debt, not part of ROM-runner success. Remove only if it is an active gate/source-scan issue or the file is directly touched; do not spend a plan budget on it by itself. |

### Carry-in Lessons Beyond the Audit Rows

- **Measured:** A behavior change to the v1.3 RDP family altered a committed earlier-profile guest in Phase 15; a test correction was not listed in the originating fix plan. **Recommendation:** enumerate affected committed guest consumers before each shared behavior change and name every test edit in the fix plan.
- **Measured/project record:** Phase-specific verification digests stale when later phases edit covered core. **Recommendation:** the milestone audit at final HEAD is authoritative; retain unaffected prior qualification and verify the precise delta rather than replaying all historical phases.
- **Recorded practice:** expected PCM/pixels/protocol facts were committed before emulator runs; emulator-recorded pins are regression pins. **Recommendation:** do the same for the ROM completion protocol and any exact result bytes.
- **Audit lesson:** no new state should rely on a helper-only control. Exercise the full production runner/collector/verifier entrypoints and its last output dispatch.

## Owner Stops and Scope Boundaries

| Decision | v1.4 handling |
|---|---|
| **D2** public external diagnostic ROM/results | Do not include upstream test ROMs, third-party test outputs, or their uploaded artifacts in public CI without documented owner rights. A project-authored guest is a different candidate path but still needs complete linked-binary/asset rights review; if its use/publication is treated as external diagnostic use, default to local-only until D2 is decided. |
| **D4** copying code outside ISC/MIT/BSD-3/Unlicense allowlist | No code copy from out-of-list dependencies without owner decision. Do not treat compilation, package installation, or linking as blanket permission to copy or publish. |
| **D5** Angrylion-Plus oracle / derived expected data | Do not use or copy oracle material. Use project-authored expectations from cited primary documents or independent arithmetic; no RDP differential claim. |
| **D6** release channel and versioning | Research/build/qualify locally and through existing CI; no release or version tag. A release candidate is a planning note only until D6 is resolved. |
| **D7** working-name clearance | No branding, logos, or store listing. Keep the project name in internal engineering documentation as already selected. |
| **D8** private commercial-ROM lane | No owner-held/commercial ROMs or derived private results. Not needed for this authored fixture. |
| Hardware / protected files | No physical-console measurement. No retail PIF/CIC/ROM/save/firmware data or unapproved test fixtures. |

## Gaps for Phase-Specific Research

1. The exact libdragon stable commit, toolchain release asset digest, package hooks, and host/container identity are not yet selected. Choose an exact matching pair; do not rely on the moving `trunk`/latest release relationship.
2. The official source acquisition method must obey the no-clone N64 rule while supplying the files needed to build the SDK. Determine whether a pinned official source archive is acceptable under the project's named-file/hash policy, inventory it for binary assets, and reject unreviewed submodules or embedded ROMs. Do not infer that “not a git clone” means rights-cleared.
3. The actual ROM linker closure and license notices are unknown until a build exists; this includes any GCC runtime code in the target binary, Newlib, libdragon components, tools that embed data, and the selected IPL3.
4. Required VR4300 instructions, exception behavior, boot route, libdragon startup/OS calls, and result transport are unknown until the authored guest is built and the refusal ledger is observed.
5. Whether v1.4 expects runner state-27 export is unresolved; choose explicitly before planning tests around it.
6. Current hosted cold timings for the new package/ROM build are unmeasured. Preserve GATE-05's 750-second cap and only revise a cost plan from measured per-step data, not a single warm estimate.

## Sources and Evidence Basis

### Official primary sources (external)

| Title and version | Relevant section/page | URL | Confidence |
|---|---|---|---|
| libdragon README, n64brew/libdragon `trunk` (accessed 2026-12-04) | “Getting started: how to build/run a ROM”; “stable vs preview”; SDK/toolchain overview | https://github.com/n64brew/libdragon#readme | MEDIUM |
| Installing libdragon, n64brew/libdragon Wiki (edited 2026-10-05) | “Overview”; prebuilt toolchain, Docker/CLI, and source-build options | https://github.com/n64brew/libdragon/wiki/Installing-libdragon | MEDIUM |
| libdragon toolchain release V16.2.0-37360615130 (2026-10-06) | Release description: GCC/Newlib/Binutils/GDB versions, dependencies, GPLv3 note, commits-to-trunk count | https://github.com/n64brew/libdragon/releases/tag/toolchain-continuous-prerelease | MEDIUM |
| libdragon `LICENSE.md`, n64brew/libdragon `trunk` | Root Unlicense notice | https://github.com/n64brew/libdragon/blob/trunk/LICENSE.md | MEDIUM |
| GCC Runtime Library Exception FAQ, v3.1 | “How the Exception Works”; covered file notices and eligible compilation | https://www.gnu.org/licenses/gcc-exception-3.1-faq.html | MEDIUM |
| GCC manual, current online edition | `Overall Options` (`-ffile-prefix-map`) and `Developer Options` (`-frandom-seed`) | https://gcc.gnu.org/onlinedocs/gcc/Overall-Options.html ; https://gcc.gnu.org/onlinedocs/gcc/Developer-Options.html | MEDIUM |
| GitHub Actions Docs, current edition | “Store and share data with workflow artifacts”; upload/retention sections | https://docs.github.com/en/actions/tutorials/store-and-share-data | MEDIUM |
| GitHub Docs, current edition | Public repository workflow artifact/log retention limits | https://docs.github.com/en/organizations/managing-organization-settings/configuring-the-retention-period-for-github-actions-artifacts-and-logs-in-your-organization | MEDIUM |
| GitHub Docs, current edition | “Using artifact attestations to establish provenance for builds” | https://docs.github.com/en/actions/how-tos/secure-your-work/use-artifact-attestations/use-artifact-attestations | MEDIUM |

### Project records and code observations

| Evidence | Basis / confidence |
|---|---|
| `.planning/ROADMAP.md`, candidate NEAR horizon and G1–G8 / D2–D8 | Project-owned candidate and decision-gate status; HIGH as a record of current planning, not a new owner decision. |
| `.planning/AUTONOMY.md`, sections 1–4 and v1.3 execution rules | Current owner workflow, CI local-first requirements, explicit stops, plan caps; HIGH. |
| `.planning/milestones/v1.3-MILESTONE-AUDIT.md` | 22/22 requirements, green 452/452 hosted pair, 689/750-second cold macOS gate, and listed accepted debt; HIGH as saved project evidence. |
| `.planning/RETROSPECTIVE.md`, v1.3 section | Behavior-change regression and plan/evidence lessons; HIGH as saved historical record. |
| `runner/t64_real.c`, `runner/t64_real_fixture.c` | Exact fixture/profile/content admission and state-request code; HIGH as source observation, not execution evidence. |
| `docs/profile-limits.md`, `docs/claims/v13.md`, `docs/spec/state-container.md` | Current profile/claim wording and known state/profile limits; HIGH as current tracked text, not proof that every statement was exercised. |
