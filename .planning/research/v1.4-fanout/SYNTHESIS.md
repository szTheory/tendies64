# v1.4 Fan-out Synthesis: libdragon Guest Runner

**Research date:** 2026-12-04  
**Status:** Recommendation only. This report does not approve v1.4 requirements, phases, publication, or a release.  
**Candidate:** One rights-cleared libdragon-built N64 ROM produces a bounded headless pass/fail result through Tendies64's real runner.

## Executive Recommendation

Recommend a narrow integration proof: build one project-authored diagnostic guest with a pinned stable libdragon SDK and a separately pinned MIPS toolchain; use the ordinary, unmodified n64.mk package output as a standard ROM; run it through Tendies64's production runner and independent supervisor; and require an independently specified guest assertion, exact output, and an explicit terminal completion event. This addresses a real evidence gap after v1.3 while avoiding claims of generic headless novelty or a broad libdragon runtime.

Use exact whole-ROM allowlisting and an additive profile for the standard production-IPL3/compressed-ELF route. The current Tendies64 fixture/profile is a prepared warm-entry flat-payload route, so it cannot simply be relabeled as a standard n64.mk ROM. Start production IPL3 execution from a clearly named prepared IPL3-entry state; do not claim PIF/console cold boot. Feed canonical ROM bytes to the machine and let guest IPL3 perform ROM-visible ELF loading. Keep the ELF, map, symbols, and link inventory as provenance and inspection material; do not extract/load ELF on the host. The profile identifies machine behavior; the fixture/build manifest separately identifies ROM, tools, expected result, and rights.

Make substantive boot/CPU/OS changes conditional on the first compliant guest trace. If the guest already passes, drop unnecessary core work; if it refuses, implement only the observed requirement. Do not substitute upstream tests, an unpinned package, a host-side loader, or a weaker expected result if the route fails. If a compliant source/tool/package path or complete generated-ROM rights record cannot be established, stop the candidate and return to the owner decision batch.

The single-ROM result is software execution evidence for one exact ROM, Tendies64 build, profile, and test contract. It does not demonstrate hardware accuracy, broad libdragon or game compatibility, real-time performance, that developers will switch, or unmet market demand. Ares-64 already documents a headless N64 test runner, so the narrow value claim is inspectable, reproducible profile/build/content evidence—not generic headless testing.

## Evidence Ledger

| Evidence class | Finding and boundary |
|---|---|
| **Owner direction** | Tendies64 aims for an accurate, useful N64 emulator with one deterministic machine, host/core separation, rights review, additive profiles, and exact evidence-bound support statements. The rolling roadmap names v1.4 as a pinned libdragon ROM runner and allows PERF-02 only if measured. These are scope directions, not approval of this exact guest, profile, or phase plan. (Tendies64 Project Instructions, “Product and engineering direction” and “Evidence and current-state rules”; Rolling Roadmap, v1.4 NEAR row and G1–G8.) |
| **Primary-source fact** | At libdragon commit 98154dafd5ac50e74ee09a5de1035d24a53f54f0, stable n64.mk targets mips64-elf, defaults to compressed ELF, and packages the linked image into a standard ROM. The boot README describes IPL3 loading ELF PT_LOAD segments. See [pinned n64.mk](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/n64.mk), [pinned boot README, “Using IPL3”](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/boot/README.md), and [pinned README, stable/preview guidance](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/README.md). |
| **Primary-source fact** | The pinned recipe lists GCC 16.2.0, Binutils 2.45, Newlib 4.4.0.20231231, GMP 6.3.0, MPC 1.3.1, and MPFR 4.2.1. The official toolchain release is a continuous prerelease; exact matching asset identity/digest remains to be selected. The source-build guide estimates about an hour or more and 7 GB peak disk. See [pinned toolchain recipe](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/tools/build-toolchain.sh), [toolchain release](https://github.com/n64brew/libdragon/releases/tag/toolchain-continuous-prerelease), and [Installing libdragon, options 1–3](https://github.com/n64brew/libdragon/wiki/Installing-libdragon). |
| **Primary-source fact** | libdragon documents emulator logging through stderr/debugf, not a universal PASS/FAIL convention. Its startup source runs constructors before main and may reach COP0/COP1/MI behavior; source presence alone does not prove these objects survive into this guest. See [Debugging Support API, “Logging”](https://libdragon.dev/ref/group__debug.html), and the pinned [entrypoint source](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/src/entrypoint.S), [COP1 init](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/src/n64sys.c), and [interrupt init](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/src/interrupt.c). |
| **Code observation** | The current real runner hashes and admits a closed exact-fixture table, uses a 1 MiB fixture ceiling, and qualifies a warm open-IPL3 flat payload; its completion and result-v2 milestones are tailored to the existing hello path. This is source/spec inspection, not an executed v1.4 result. The current boot specification explicitly distinguishes prepared warm entry from normal libdragon ELF boot. |
| **Code observation** | The result v2 contract separates guest-tick timeout from host wall backstop and supports guest failure, boot failure, missing fixture, harness error, unsupported execution, and output overflow. Its milestone vocabulary is not generic libdragon startup. The frozen public C API/ABI must not be expanded unless a real consumer gap is shown. |
| **Measurement / saved project fact** | The v1.3 final hosted pair passed 452/452 tests; the cold macOS gate took 689 seconds against the 750-second GATE-05 ceiling. That single run leaves 61 seconds of observed margin, not a stable budget. The milestone used 38 of 40 plans and one documented 17-plan phase exception. Sources: v1.3 Milestone Audit, “Evidence” and tech-debt list; Tendies64 Retrospective, v1.3 “What Was Inefficient” and “Cost Observations.” |
| **Inference** | A standard packaged ROM plus a trustworthy guest verdict is the actual seam. It is not just increasing the ROM size cap. One exact guest can expose whether the selected IPL3, loader, startup, and output path work; it cannot establish broad support. |
| **Recommendation** | Use one project-authored guest whose assertion tests a small independently expected behavior, through the normal .z64 path. Commit the expectation before the emulator run. Use the exact artifact and first refusal to define later work. |
| **Unknown** | The exact toolchain asset, compliant source-acquisition closure, package hooks, generated-ROM rights, selected test assertion/result bytes, final IPL3-entry state, link/constructor closure, first refusal, actual fixture size, and v1.4 cold CI time are unverified. No user research or adoption evidence was found. |

## Reconciled Decision Points

| Decision | Recommendation | Alternative and tradeoff |
|---|---|---|
| **What user value does v1.4 claim?** | Describe a profile-bound integration and evidence-contract proof. The project direction is to qualify support one exact profile at a time; an unmet market gap is not established. | “First thing an outside developer could run” and “headless testing is novel” overstate the evidence. ares-64 documents scriptable headless N64 testing with emulated-time waits and separate outcomes; see [ares-64 README_JS.md, “Headless testing (ares-test)”](https://github.com/HailToDodongo/ares-64/blob/imgui/README_JS.md). |
| **Which guest?** | One project-authored diagnostic guest, authored to test one small behavior with an independent expectation and an explicit terminal result. Build it unchanged through libdragon; use no third-party assets. | An upstream test ROM could offer an existing oracle but D2 blocks public use/results for external diagnostic ROMs absent documented rights, and its actual linked/output closure is unknown. A greeting-only guest is a useful boot control but not a meaningful behavioral pass/fail test. |
| **What machine input?** | Canonical standard N64 ROM bytes from n64.mk. Bind an exact ROM digest, size and fixture row. Keep ELF/map/symbol files as build evidence. | Raw ELF execution creates a new host-specific parser/loader contract and bypasses ROM-visible IPL3 behavior. Defer unless a named consumer requires a separate ELF mode. |
| **What boot claim?** | Execute the production IPL3 and its ELF search/load path from an explicitly named prepared IPL3-entry state. Call out that PIF/console cold boot is not established. | A host-loaded ELF or prepared main entry is only a separate CPU smoke; it cannot qualify standard ROM boot. Full PIF/console startup broadens the goal and lacks current evidence. |
| **Does it need a new profile?** | Yes for the standard packaged-ROM route: current code inspection says the existing registered warm profile accepts a different flat payload/compatibility IPL3 path. Preserve the old profile. New descriptor fields cover only machine-affecting boot/memory/region/refusal policy; bind ROM/build separately. | Reusing or mutating the old profile would change its meaning and frozen digest. The profile ID should not absorb ROM hash or T64_BUILD_ID. |
| **How much CPU/OS work?** | None planned in advance beyond the profile/fixture seam. Read the exact map, constructor list and first run; add only semantics that the pinned guest reaches and the core refuses or misexecutes. | A broad “libdragon OS” effort is unsupported by one guest and can exceed the phase and CI budget. Threading, timers, RDP/VI, audio, peripherals, saves, filesystem and interrupt services are deferred unless the selected case demonstrably uses them. |
| **How does PASS work?** | Require exact fixture/build/profile identity, a source-backed expected case inventory, exact bounded output, a unique build-bound completion observation, and a valid supervisor report. Keep guest fail, boot/unsupported, guest-tick timeout, missing/invalid result, fixture refusal and host/harness failure distinct. | Entry, a log string, screenshot, normal exit, or absence of a FAIL string is insufficient. Host wall timeout is not guest timeout. |
| **Result schema and ABI?** | Keep ABI 1.1 frozen. Prefer a new result-schema version with closed libdragon milestones if v2 cannot represent the new route without changing hello-* meanings; make that a runner/report boundary, not a public C ABI break. | A profile-qualified compatible extension is possible only after old strict consumers are shown to accept it. Do not silently add optional fields to the currently closed grammar. |
| **Toolchain?** | Prefer one official prebuilt toolchain asset only after immutable release identity, digest, exact component tuple, origin, hooks and rights are reviewed. Pin SDK commit and toolchain separately. | A source-built compiler costs roughly an hour or more and 7 GB peak disk; use as a bounded fallback if provenance needs it, not on every gate. Docker/CLI adds image and automatic-fetch identities; avoid for the one-fixture first route. |
| **How to acquire sources?** | Use a finite, named, hash-checked source closure at the pinned revision in ignored build output. If the official SDK cannot be acquired within the no-clone N64-repository rule, stop and resolve the policy. | Do not clone the repository, use a moving archive/container, or allow a CLI to fetch unpinned sources implicitly. |
| **Where can artifacts run or be retained?** | Complete per-artifact rights/provenance before use. Keep the authored ROM local if the audit cannot justify public CI or retention. Decide public artifact flow only after the exact source/link/output ledger exists. | A source hash, root Unlicense, package GPL label, or attestation is not a rights decision. D2 specifically keeps upstream external diagnostic ROMs/results out of public lanes unless owner rights are documented; it does not automatically approve a generated authored ROM. |
| **State export / performance?** | Exclude runner state-27 export unless a selected consumer needs it. Keep PERF-02 out unless a named measurement can change a decision. | Do not implement state export or add qrdpq/triangle workloads solely to clear old debt or fill a benchmark matrix. |
| **Release?** | Follow D6 default: no software release or tag. Local implementation and authorized CI are not blocked. D7 still blocks public branding/listings. | Release channel/versioning remains an owner decision; this report does not invent an approval. |

### Rights and Provenance Gate

The source/toolchain gate is a pre-use stop. Before obtaining or executing a package, review exact source/archive identities, URLs, hashes, provenance, installer hooks and licenses. Before building, inventory the authored source, pinned SDK files, toolchain and host tools. After linking, inspect the linker map, exact selected members and embedded bytes. The generated-ROM ledger must identify at least:

- the authored guest and its inputs;
- exact libdragon archive members and their notices;
- exact Newlib and libgcc members, source/header notices and applicable exception conditions;
- the embedded production IPL3 bytes and their provenance/permission;
- generated data/assets and the tools that create or embed them;
- host tools separately from bytes incorporated into the ELF or ROM;
- final ELF and canonical ROM hashes, lengths, map, composition report and intended use/retention lane.

The libdragon root declares Unlicense, but n64tool.c has its own source license and embeds IPL3 data; Newlib is per-file licensed; the GCC Runtime Library Exception applies to covered files under its stated conditions. Do not infer the output ROM's permission from any one of these facts. See [libdragon LICENSE.md at the pinned source](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/LICENSE.md), [pinned n64tool.c](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/tools/n64tool.c), [Newlib COPYING.NEWLIB](https://sourceware.org/git/?p=newlib-cygwin.git;a=blob;f=newlib/COPYING.NEWLIB), and [GCC Runtime Library Exception FAQ v3.1](https://www.gnu.org/licenses/gcc-exception-3.1-faq.html).

The existing D3 decision pins/reviews the compatibility IPL3 route used by earlier work. Do not treat that decision as blanket clearance of the distinct production IPL3 bytes embedded by the normal libdragon n64tool path. Audit the exact production asset and recipe; if it falls outside the documented pin/permission, preserve the rights stop and batch that exact question. No ROM, package, repository clone, test, hardware action, or paid access was used in this research.

## Candidate Feature Scope

| Table stakes for this slice | Differentiators worth preserving | Anti-features |
|---|---|---|
| Standard exact .z64 fixture; one named profile; guest-time and output bounds; explicit guest assertion/result protocol; progress separate from terminal verdict; guest outcome separate from host status; rights and build manifest; reproducible artifact receipt; precise unsupported/refusal path; negative controls for wrong fixture/result, missing result, timeout and host failure. | A result that independently binds profile, build, ROM, boot asset, toolchain and expected-result digest; same guest through C API and runner if current ABI already supports the route; repeat-run equality for the evidence actually claimed. | Generic “libdragon support”; arbitrary ROM allowlist; unbounded ELF parser; host preloader called boot; screenshot/log/normal exit as PASS; public upstream test corpus; commercial ROMs; full OS; all regions, 8 MiB, saves, accessories, 64DD, renderer, A/V playback, debugger or scripting framework in the first slice. |

Treat A/V as optional separate evidence. Existing raw-capture machinery can be reused if a concrete test requires it and rights permit retention, but A/V is not the test verdict or proof of hardware output. Treat replay equality as a consistency check, not an independent oracle. Do not add a public scripting surface for one guest.

## Candidate Work Groups (Not Approved Phases)

The dependency order below is a planning suggestion only. The owner must confirm requirements and roadmap later.

### A. Pre-use and First Guest Attempt

Resolve an exact stable SDK pin, matching toolchain asset or justified source-build route, acquisition method and rights ledger before use. Select one small authored assertion and commit its independently expected result before emulator execution. Build normal compressed-ELF n64.mk output only after pre-use checks; record tool versions, commands, map, symbols, source/object closure, production IPL3 and ROM identity. Attempt the exact ROM through the actual production runner early and save the first refusal or terminal result.

**Failure modes:** using floating latest, hidden package fetches, cloning a third-party N64 repository, using unclear IPL3/runtime bytes, assuming a root license clears all output, building a guest whose only result is a greeting, or doing months of speculative CPU work before the first run.

**Conditional exit:** if the source route or artifact rights cannot pass, halt the candidate and return to the owner batch. If the exact guest already passes the available boot route, drop speculative core changes and reassess whether the remaining result/manifest work warrants v1.4.

### B. Standard ROM Profile and Observed Semantics

Register one exact fixture and an additive NTSC/cartridge/4 MiB profile for the standard ROM path. Explicitly name its prepared IPL3-entry state, production IPL3 identity, ROM byte order, loader/compression policy and refusals. Keep the old warm profile and descriptor bytes stable. Run guest IPL3 and loader behavior from ROM bytes; do not extract ELF on the host. Inspect the built guest's actual entry, constructors, instructions, output path and memory usage. Implement one observed missing behavior at a time with refusal-before-mutation and a trace of the first refusal.

The set of CPU/device implementation changes is conditional; the need for a new exact fixture/profile is established by the format mismatch. Use source-derived tests for profile hash/serialization/admission and preserve every existing profile ID. New profile identity identifies machine policy; ROM, source revision, toolchain, expected result and T64_BUILD_ID are separate evidence fields.

**Failure modes:** broadening existing profile semantics; calling prepared IPL3 state a cold PIF boot; skipping IPL3 via host ELF loading; implementing constructors or interrupts not present in the linked guest; misclassifying a guest exception as a test assertion; or accepting any loop as completion.

### C. Result Contract, Qualification and Close

Keep result-v2 semantics unchanged. If libdragon milestones cannot be represented unambiguously, version the runner result schema with closed startup/milestone names and strict supervisor validation. Require exact expected transcript and terminal PC/opcode or a source-defined final assertion whose completion meaning is bound to this build. Keep guest timeout tied to the deterministic tick bound and host wall backstop in the harness status.

Exercise the real runner and supervisor with positive and negative controls: exact fixture pass; wrong profile/digest; malformed, truncated and oversized input; explicit guest failure; wrong or missing output; incomplete result; guest tick bound; unsupported instruction/device; output overflow; malformed runner report; and process/wall-time failure. Record case inventory and expected result before the first emulated run. Keep only output needed by the claim, and retain/upload the ROM only where its rights permit it.

**Failure modes:** relying on a helper-only test, accepting unexecuted cases, combining host and guest outcomes, changing expected values after observing emulator output, uploading a ROM because workflow artifacts are convenient, or claiming repeatable build equality without comparing independent builds.

## v1.3 Debt Disposition

The v1.3 audit records 22/22 requirements, 3/3 phases, 22/22 integration links and 4/4 flows as complete, status tech_debt accepted. Its 15 debt bullets are not 15 v1.4 requirements. Recommendations below do not rewrite the v1.3 audit.

| Audit debt | v1.4 disposition | Bounded action / evidence |
|---|---|---|
| F-143 local Linux compile is strict on aarch64; hosted Linux is authority | **Defer redesign; preserve evidence limit.** | Use an already audited supported runner image and act for local wiring/compile preflight when available; hosted Linux remains authority. Do not claim the old aarch64 route equals hosted Linux. |
| Phase 13 had 17 plans under recorded G5 exception; v1.3 used 38/40 total | **Out of scope as historical exception.** | No remediation; do not inherit the exception or count it as extra v1.4 budget. |
| PERF-01 covers qtrace/qmix, not qrdpq/triangles | **Defer.** | PERF-02 only if a measured, named guest workload answers a decision. Keep emulation throughput separate from build/setup/CI time. |
| qmix source.revision is stale; SHA is binding | **Defer unless qmix is reused.** | Correct narrow metadata only if v1.4 cites/reuses that evidence; do not relabel or rebuild the fixture. |
| W1 runner state export for state 27 is unreachable; state-container docs overstate it | **Exclude state-export implementation; correct any active overstatement.** | If runner state export becomes a chosen consumer requirement, add reachable positive and refusal controls; otherwise do not widen state surface for bookkeeping. |
| W2 digest sweep not based on current 29 registered IDs | **Must before profile/behavior changes and at close.** | Rebase sweep on 29 IDs, add the v1.4 profile under an additive ID, and prove old registered bytes/behavior remain stable. |
| W3 no fresh v1.3 ASan preset evidence; build/asan is stale | **Must if core/admission/parser changes.** | Fresh sanitizer build on changed code and its hostile-input controls. No blanket fuzz campaign. |
| W4 R-1/R-2 limitations absent from active claims/profile limits; dated wording | **Must correct active claims/limits used by v1.4. Bulk cleanup deferred.** | State exact composite/state and edge-only-triangle bounds; correct only active docs whose meaning is live. Leave the historical 31-file/86-line sweep out. |
| Claim coverage list has 11 hand-selected records and no hosted IDs in the v1.3 claim file | **Must for the new claim.** | Verify complete current claim inventory; record actual hosted run IDs and tested artifact identities in the v1.4 evidence record. A bounded old receipt correction is optional; no old ROM rerun. |
| W5 descriptor AI/RDP policy strings inherit si-v2 names | **Must for new profile; freeze old descriptors.** | New descriptor names the exact policy versions. Never place source HEAD or build identity in profile hash. |
| 28 judgment-tier prohibitions are unverified, human verification non-blocking | **Defer / non-blocking.** | Keep disclosure; no physical test or unapproved third-party input follows from it. |
| 31 files/86 lines with dated “provisional/re-recorded” language | **Defer broad sweep; fix active rows only.** | Under G3 text staleness is counted once, not once per file. If this is a live carry-in, classify it once and keep broad cleanup out. |
| 63 Phase 11/12 security IDs remain DEFERRED | **Out of scope for blanket re-audit; focused review is required on the new surface.** | Review ROM admission, tool/package path, report parser and changed runner input. Do not call old IDs verified. They are older than two milestones and need explicit out-of-scope disposition under G3. |
| Two gate scripts read archived planning records | **Defer unless a path changes.** | Repoint and test only if v1.4 moves the archive or changes those readers. |
| abi11-scratch-seed.sh is a throwaway helper | **Defer / out of scope.** | Remove only if it breaks a gate or is directly touched; not a ROM-runner requirement. |

### G3 Count and Plan Budget

The audit summary lists 15 debt bullets but does not label each as an open warning-level or carry-in row. Therefore the exact G3 count cannot be derived by counting audit bullets and is not asserted here. The candidate direct set is four rows: W2, W3 when the core/admission path changes, W4 active claim/limits, and W5 for the new descriptor. W1's live documentation correction and the single text-staleness row are additional possible entries; there is room for at most one of them if the four direct rows remain. Before final requirements, reclassify every audit/CARRY-02 row, close any pre-planning corrections, count text staleness once, and give each included row an owning plan or move it out of scope. If the live W1 correction plus text-staleness both remain separate, the candidate set exceeds G3's five-row cap; one must be closed or explicitly moved out, not hidden inside a combined phase.

G5 allows at most three phases, 12 initial and 15 total plans per phase, four tasks and about 45 minutes per plan, with 30–36 plans as the target range and 40 as the hard ceiling. v1.3's 38/40 and 17-plan exception are historical. Plan only the observed profile/result work; leave room for defect-fix plans. Do not turn the 30–36 target into filler or spend the 40 ceiling because it exists.

## Cheap Falsifier Before Detailed Requirement Commitment

The cheap pre-requirement falsifier is a source-only comparison of the pinned n64.mk output and existing runner admission/result seams. The fan-out already did it: the standard production-IPL3/compressed-ELF ROM is not the current prepared-warm flat-payload fixture contract. This falsifies reusing the old profile unchanged and supports one additive exact profile/fixture; it does not show whether production IPL3, constructors, C startup or the result path will execute successfully.

Then, only after source/tool/provenance and rights pre-use checks pass, G8 requires the early actual guest attempt in the first implementation phase: build one tiny authored guest using pinned normal n64.mk, inspect its ROM/map/link closure, and send that exact artifact through the production runner before planning broad CPU/OS implementation. A pass eliminates unnecessary core changes; a refusal supplies the narrow next requirement; an unresolvable source or rights route falsifies the candidate. This was not performed in research: no tools, ROM, package, build or run were acquired or used here.

## CI, Verification and Evidence Lessons

- Preserve the 750-second cold macOS gate. The recorded 689-second v1.3 run had only 61 seconds before the cap; the spread across saved runs makes that non-durable headroom. New v1.4 cold costs are unknown.
- Do not source-build GCC/Binutils/Newlib in every hosted job. Prefer one audited digest-pinned package; measure install, SDK/guest build, runner and setup separately. A source build is about an hour and 7 GB peak; do not assume a warm tool cache proves the cold job.
- Local-first before hosted: run project rights/provenance and PII scans, workflow/manifest/profile/test-inventory checks, regex counts and relevant cheap startup through the actual consumer. Use act against an already audited Linux image for Linux preflight; it cannot establish hosted macOS or authenticated hosted evidence.
- Reuse existing evidence only where the touched owner is unchanged. A profile/behavior change requires the 29-ID digest sweep; a changed parser/core path requires fresh sanitizer coverage. Keep old guest evidence and digests as regression guards, not broad claims.
- Any new test over 10 seconds needs COST and a named lane. Do not add matrices, jobs, caches, concurrency or cross-job ROM uploads until measured critical-path data justifies them. A ROM transfer or hosted artifact is a separate rights/publication decision.
- Bind the portable qualification receipt to SDK/toolchain digests, source revision, build ID, profile ID and descriptor, exact ROM/IPL3, expected-result digest, command, guest bound, canonical output, hosted run IDs, and distinct guest/harness outcomes. A CI run ID or attestation is not correctness, rights, or durable artifact retention.
- Expected output and case inventory precede the first emulator run. An emulator-derived value is a regression pin, not an independent expectation. Run the actual runner, report parser, supervisor and final output dispatch; a unit helper or count of discovered tests is not proof that cases ran.
- At close, the milestone audit at final HEAD is authoritative. Check every old guest affected by shared behavior changes; do not repeat unrelated historical phase suites solely for bookkeeping.

## Rolling Roadmap

These horizons are recommendations for the later rolling roadmap, not approved milestone changes.

| Horizon | Candidate outcome | Dependencies | Promotion evidence / gates |
|---|---|---|---|
| **NEXT — v1.4, one SDK-built guest** | One authored, rights-cleared normal .z64 reaches an exact headless guest result under one named profile. | Pinned stable SDK/toolchain; compliant source route; exact production IPL3 permissions; full output closure; G3 re-triage. | Source/tool/build/artifact identities; audited map and generated-ROM rights ledger; independent expected case and terminal signal; actual runner/supervisor success and negative controls; profile digest continuity; hosted records only for artifacts/lane permitted by rights. |
| **NEAR — v1.5, refusal-led breadth** | Add a second guest or behavior cluster only when v1.4's refusal ledger and a named consumer identify a meaningful next case. | v1.4 runner/result path and specific observed gap; additive profile IDs where behavior differs. | A distinct reached operation and independent expectation; previous guest/result continuity; fresh sanitizer/digest evidence for changed code. No guest-count quota. |
| **MID — v1.6+, commercial-shaped paths** | Consider HLE boot variants, 8 MiB, large ROMs, FlashRAM/accessories or an optional private lane only when an identified guest needs them. | Prior refusal evidence; primary-source-backed boot/device rules; a lawful fixture route. | Exact new profiles and affected-guest evidence; rights audit; preserve earlier profile IDs. D8 blocks owner-held/commercial-ROM lanes until separately decided. |
| **LONG — evidence-triggered breadth** | PAL/MPAL/RTC, 64DD, JIT/GPU, RDP differential work, external diagnostics or LibFuturo adapter only with named use. | Concrete guest/consumer, source-backed requirements, cost and rights route. | Independent expectations; additive-profile and old-profile continuity; measured speed/lockstep evidence where relevant. D2 governs public external diagnostics; D5 gates oracle work; rights and physical-testing stops remain. |

## Owner Decision Batch for Later Confirmation

No new owner approval is recorded in this synthesis. Existing project decisions remain: the working name is Tendies64; the public repository and Apache-2.0 license are established; the ABI is frozen; D3 covers the reviewed compat IPL3 pin/recipe; D6 defaults to no release/tag; D7 blocks branding; D8 blocks a private commercial-ROM lane; physical-console testing and protected input remain stopped.

When requirements and roadmap are prepared, present one compact batch:

1. **Proceed or defer the narrow v1.4 proof?** Recommend proceed only as one authored standard-ROM integration proof, with no demand, hardware-accuracy or general compatibility claim. If the owner sees no value in this evidence gap, defer rather than build a generic runner for parity.
2. **Artifact lane after rights review?** Recommend local-only until the exact package, production IPL3, linked members and output closure are cleared. Public CI or artifact retention requires a completed rights record and a policy-compatible route; no permission is inferred here. Upstream third-party test ROMs stay outside public lanes under D2 unless documented rights change that gate.
3. **Runner state export?** Recommend exclude state-27 runner export; correct active wording that currently implies it is reachable. Add it only if a concrete consumer needs it.
4. **Release at close?** No decision needed to continue implementation. Keep no tag/release unless the owner resolves D6 by then; D7 still excludes branding/listings.

Profile ID, exact result schema, guest test operation and toolchain asset are implementation/planning choices to settle with evidence; they are not new owner approvals. Project.md's current-milestone label is stale relative to State.md's “v1.3 complete; next v1.4” position and can be corrected as routine milestone initialization.

## Sources

### Project Records

- Tendies64 Project Instructions — “Product and engineering direction,” “Autonomous GSD development,” and “Evidence and current-state rules.”
- Tendies64 Project Definition — “Core Value,” validated profile/evidence limitations, current milestone and out-of-scope sections.
- Autonomous Operation Policy — §§1–4; G3–G8; local-first CI rule; source acquisition and explicit stops.
- Rolling Roadmap — v1.4 NEAR row, G1–G8, D2–D8, phase/plan caps and promotion evidence.
- Project State — “Current Position,” “Current focus,” and v1.3 historical decisions.
- v1.3 Milestone Audit — audit status, evidence, debt list and notes for next milestone.
- Tendies64 Retrospective — v1.3 plan count, regression lessons, GATE-05 and execution-cost observations.

### External Primary Sources and Prior Art

- *libdragon*, commit 98154dafd5ac50e74ee09a5de1035d24a53f54f0: [README, stable/preview guidance](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/README.md), [n64.mk, ELF compression and ROM rules](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/n64.mk), [boot README, “Using IPL3” and ELF format](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/boot/README.md), [entrypoint.S](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/src/entrypoint.S), [n64sys.c](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/src/n64sys.c), [interrupt.c](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/src/interrupt.c), [debug.c](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/src/debug.c), and [tools/build-toolchain.sh](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/tools/build-toolchain.sh).
- *Installing libdragon*, official wiki, “Overview” and options 1–3 (edited 2026-10-05): [installation guide](https://github.com/n64brew/libdragon/wiki/Installing-libdragon).
- *libdragon toolchain continuous prerelease*, release V16.2.0-37360615130 (2026-10-06), release description and component versions: [release page](https://github.com/n64brew/libdragon/releases/tag/toolchain-continuous-prerelease).
- *libdragon LICENSE.md*, pinned root notice: [license file](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/LICENSE.md); *n64tool.c*, source license and IPL3 inclusion: [tool source](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/tools/n64tool.c).
- *GCC Runtime Library Exception Rationale and FAQ*, version 3.1, “How the Exception Works” and covered libraries: [GNU/FSF FAQ](https://www.gnu.org/licenses/gcc-exception-3.1-faq.html).
- *Newlib COPYING.NEWLIB*, per-file license guidance: [official sourceware tree](https://sourceware.org/git/?p=newlib-cygwin.git;a=blob;f=newlib/COPYING.NEWLIB).
- *Debugging Support*, libdragon stable API, “Logging,” Doxygen 1.9.8 generated 2026-09-14: [API page](https://libdragon.dev/ref/group__debug.html).
- *ares-64 README_JS.md*, “Headless testing (ares-test)”: [prior-art documentation](https://github.com/HailToDodongo/ares-64/blob/imgui/README_JS.md). This is a developer fork's documented behavior, not evidence about upstream Ares or user demand.
