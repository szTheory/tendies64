# Domain Pitfalls: v1.4 libdragon ROM Runner

**Domain:** Headless execution and qualification of one libdragon-built N64 ROM  
**Researched:** 2026-12-04  
**Scope:** Runner qualification, rights and provenance, CI cost, and v1.3 close debt. This is a read-only research lens; no ROM, toolchain package, emulator test, or hardware was run.

## Evidence Labels and Confidence

- **Owner decision / stop:** project policy in `AGENTS.md`, `.planning/ROADMAP.md`, and `.planning/AUTONOMY.md`.
- **Primary-source fact:** official libdragon, GNU, FSF, or GitHub documentation cited below. Web-derived conclusions are **MEDIUM** confidence after primary-source cross-check; check mutable versions again when planning.
- **Code observation:** current tracked Tendies64 source and documentation, **HIGH** confidence for the inspected revision; this is not a test result.
- **Measured fact:** a saved v1.3 milestone record, not a new measurement.
- **Inference:** implication of the facts for v1.4.
- **Recommendation:** proposed guard or cut; not an owner decision.
- **Unknown:** must be resolved from the exact pinned SDK/toolchain, built ROM, or current plan.

## Critical Pitfalls

### 1. A boot or a `PASS` string is mistaken for a qualified guest result

**What goes wrong:** A ROM reaches its entry point or prints a success-looking line, and the runner reports pass even though the intended work did not finish, the test did not execute, or a boot/harness fault was misclassified.

**Why it happens:** The official libdragon README describes building and running ROMs and recommends emulator “Homebrew mode”; it does not define a Tendies64 machine-readable pass/fail contract. A guest-controlled string is only one observation, not proof that all expected work completed.

**Consequences:** The headline “libdragon ROM passes” becomes ambiguous, and a false green can contaminate CI, claims, or later performance work.

**Prevention:** Use one project-authored, pinned guest with a small result protocol. A pass requires a valid boot, actual guest progress, the exact expected record, the guest's explicit terminal completion, and no timeout, unsupported-operation, or harness error. Keep separate outcomes for boot failure, guest failure, timeout, missing result, unsupported CPU/OS behavior, and harness failure. Commit the independent expected record before the first emulator run. Add controls for missing completion, wrong test ID/result, and an altered expected value.

**Test/evidence boundary:** The record qualifies only that ROM hash, profile ID, emulator build ID, result protocol, and named cases. It does not qualify libdragon generally, games, other regions, hardware accuracy, or real-time behavior.

**Detection:** A pass without a terminal guest event, nonzero progress, exact result bytes, or a reached test inventory is a harness defect. Do not count it as a guest pass.

**Prior art:** [libdragon README, “Getting started: how to build/run a ROM” and “stable vs preview”](https://github.com/n64brew/libdragon#readme); [Installing libdragon, Overview and Options 1–3](https://github.com/n64brew/libdragon/wiki/Installing-libdragon).

### 2. The root SDK license is treated as the whole ROM's rights record

**What goes wrong:** The upstream root says Unlicense, so the ROM is assumed clear, despite linked Newlib/libgcc/libdragon objects, generated runtime code, IPL3, tools, or embedded assets having distinct terms or origins.

**Why it happens:** The current official libdragon repository has an Unlicense root notice, while its official toolchain release labels the GCC toolchain GPLv3 and separately lists GCC, Newlib, Binutils, GDB, and other dependencies. The GCC Runtime Library Exception applies only to files whose license headers carry that exception and depends on an eligible compilation process; it does not classify every linked object.

**Consequences:** An unreviewed ROM may enter source control, public CI artifacts, or a release. A source hash proves identity, not rights.

**Prevention:** Before the first link/run, pin the SDK commit and exact toolchain package or source revisions; audit the package's provenance and hooks before use; retain the linker map and the exact object/archive members and ROM sections actually selected; identify the IPL3, libraries, generated code, and all embedded assets. Keep a per-file/component rights row and the generated-ROM closure. Reuse the already approved IPL3 only at its exact pin and with its approved recipe. Do not infer a D4 exception from being able to link a library.

**Test/evidence boundary:** Until the closure is documented, stop at that dependency/artifact. Do not commit, run in public CI, upload, or redistribute an uncleared ROM. If an item is outside D4's copy allowlist or its status is unclear, preserve the owner stop and batch that exact item; do not quietly broaden the allowlist.

**Detection:** Compare the linker map and ROM contents against the audited manifest. Any unlisted selected object, section, boot image, or asset blocks use/publication of that artifact.

**Prior art:** [libdragon LICENSE.md, root license notice](https://github.com/n64brew/libdragon/blob/trunk/LICENSE.md); [libdragon toolchain release V16.2.0-37360615130, dependency/version list and license summary](https://github.com/n64brew/libdragon/releases/tag/toolchain-continuous-prerelease); [GCC Runtime Library Exception 3.1 FAQ, “How the Exception Works”](https://www.gnu.org/licenses/gcc-exception-3.1-faq.html).

### 3. The existing known-fixture runner is widened into an arbitrary ROM loader

**What goes wrong:** To make the libdragon guest run, a known-fixture admission check is relaxed to accept caller-selected ROMs or unbounded ELF files.

**Why it happens:** “ROM runner” sounds generic, but current real mode is fixture-qualified. `runner/t64_real.c` resolves a fixture by bytes/hash, binds its profile and expected payload, and rejects anything outside that set; `runner/t64_real_fixture.c` contains the known fixture table. This is a code observation, not a pass result.

**Consequences:** Rights checks, identity, size limits, result expectations, and refusal behavior can be bypassed. New ELF parsing also adds an untrusted-input surface that current ROM admission tests do not cover.

**Prevention:** Add one explicit fixture/profile path for the authored ROM, with its input hash, size cap, expected result, boot route, and refusal behavior. Preserve old fixture and profile identities. Prefer a standard byte-order N64 ROM as the admitted machine input; retain ELF/map files as build provenance. If direct ELF admission is a real requirement, define a separate bounded parser and profile contract rather than treating ELF as a ROM implicitly.

**Test/evidence boundary:** Test valid admission through the actual runner seam and malformed/truncated/oversized/wrong-profile refusal with unchanged machine state and no guest progress. A build-only success or parser-unit test does not establish the complete runner path.

**Detection:** Any fixture/profile acceptance controlled only by a caller-supplied hash, missing content binding, missing profile lookup, or partial state change on refusal is a blocker.

**Prior art:** Tendies64 `runner/t64_real.c` and `runner/t64_real_fixture.c` (current code observation); project policy `AGENTS.md` sections “Product and engineering direction” and “Evidence and current-state rules”.

### 4. New profile evidence inherits si-v3 limits without making them visible

**What goes wrong:** The new ROM reuses the si-v3 family, and documentation implies the real runner supports state-27 export because a format-pair helper recognizes `(27, v3)`.

**Why it happens:** The v1.3 audit records that the runner state export branch is dead: the known-fixture runner refuses every si-v3 fixture. Core state-27 coverage is complete, but that is not runner-level evidence. The current code also keeps profile identity separate from `T64_BUILD_ID`; a profile hash is not meant to identify a source revision.

**Consequences:** Claims about runner state, profile support, or exact tested code exceed what the accepted consumer can reach. Trying to fix this by changing locked v1.3 descriptor hashes would corrupt prior identity evidence.

**Prevention:** Decide whether state export is actually part of v1.4. If yes, prove the exact accepted profile through the runner and add a reachable positive/negative export case. If no, correct the overstatement in `docs/spec/state-container.md` and keep runner state-27 outside the claim. Do not add state import/export just to clear bookkeeping. Keep machine-profile digest, ROM hash, source revision, and build identity as distinct fields. Do not inject HEAD/build identity into profile serialization.

**Test/evidence boundary:** Core-level state import/export is not runner evidence. Preserve all registered v1.3 profile bytes; for a new profile, test hash, serialization, admission, and known-ID construction across every behavior-bearing field.

**Detection:** A profile with stale policy text, a newly supported profile with no identity mutation coverage, or a claim that cites only the state-format helper is incomplete.

**Prior art:** v1.3 audit `W1`, `W2`, and `W5` in `.planning/milestones/v1.3-MILESTONE-AUDIT.md`; `docs/profile-limits.md`; `docs/spec/state-container.md`; `scripts/digest-sweep.py`.

### 5. A moving SDK branch or a toolchain version label is used as the build identity

**What goes wrong:** A `trunk` checkout, floating Docker tag, or package called “latest” is used to rebuild the ROM, but the reported evidence binds only to the project commit or an SDK version string.

**Why it happens:** Official libdragon guidance offers prebuilt and source-built toolchain routes, and official releases are updated separately from the SDK branch. As observed on 2026-12-04, the current n64brew release page named toolchain release V16.2.0-37360615130 (2026-10-06), while noting 531 commits to `trunk` since that release. GCC also documents path-prefix and random-seed options as reproducibility aids; flags alone do not establish byte equality.

**Consequences:** A different SDK, toolchain, IPL3, compiler flag, or packaging tool can silently change the ROM and the guest's instruction/OS requirements.

**Prevention:** Pin SDK commit, toolchain asset version and digest, host/container image digest, build recipe, environment, compiler/linker/packer versions, flags, IPL3 digest, and expected output hashes. Record both ELF and final canonical ROM SHA-256. If separate host builds are claimed equivalent, compare the actual outputs and reports; do not infer equality from common source or reproducibility flags.

**Test/evidence boundary:** A reproducible build claim needs a second independent build of the same pinned inputs and byte comparison. Otherwise state only that this exact artifact was built and run.

**Detection:** Any moving branch/tag, unpinned download, missing host-tool identity, or changed ROM hash without a new receipt invalidates the qualified-run link.

**Prior art:** [Installing libdragon, Options 1–3](https://github.com/n64brew/libdragon/wiki/Installing-libdragon); [libdragon toolchain release V16.2.0-37360615130](https://github.com/n64brew/libdragon/releases/tag/toolchain-continuous-prerelease); [GCC manual, “Overall Options” (`-ffile-prefix-map`) and “Developer Options” (`-frandom-seed`)](https://gcc.gnu.org/onlinedocs/gcc/Overall-Options.html), [Developer Options](https://gcc.gnu.org/onlinedocs/gcc/Developer-Options.html).

### 6. Toolchain setup is added to every gate job without measuring its cost

**What goes wrong:** The source-built MIPS compiler and SDK are rebuilt in each CI platform/job, blowing the cold gate budget or forcing late timeouts.

**Why it happens:** The official libdragon installation guide says source-building the toolchain can take about an hour or more and require 7 GB peak disk; it describes the library build itself as about a minute. v1.3's actual cold hosted macOS gate was 689 seconds against a 750-second cap, leaving 61 seconds on that run. These are historical/official measurements, not a forecast of v1.4.

**Consequences:** Hosted retries, unstable evidence, or pressure to drop required tests; unnecessary duplicate toolchain setup across matrix jobs.

**Prevention:** Prefer the official prebuilt toolchain only after its exact archive/package has passed source, digest, package-hook, and license audit. Pin any container by digest. Build the SDK and ROM once per required job; do not rebuild for each test. Add CI jobs only for a distinct recurring failure class. Measure toolchain download/install, ROM build, runner suite, and setup separately before deciding whether to cache or share. If one artifact must pass between jobs, its upload and retention need a rights decision first.

**Test/evidence boundary:** Preserve the current cold macOS cap (750 s) and each new test's `COST` and lane when it exceeds 10 seconds. Local `act`/preflight is useful evidence but does not replace authenticated hosted Linux/macOS evidence.

**Detection:** A projection without per-step timings, duplicate build/setup, timeouts shorter than measured test costs, or missing cache/source digest is an early warning.

**Prior art:** [Installing libdragon, “Overview” and “Option 3: compile and install the toolchain from sources”](https://github.com/n64brew/libdragon/wiki/Installing-libdragon); v1.3 audit `GATE-05` in `.planning/milestones/v1.3-MILESTONE-AUDIT.md`; `.planning/AUTONOMY.md`, section 2.

### 7. Hosted run retention is mistaken for durable evidence or permission to upload a ROM

**What goes wrong:** The run ID or temporary GitHub artifact is the only retained copy of the tested artifact/result, or a ROM is uploaded because the workflow already uploads logs.

**Why it happens:** GitHub Actions artifacts are explicit workflow uploads and current public-repository artifact/log retention defaults to 90 days (configurable from 1 to 90 days). Attestation must also be explicitly requested and points at a selected artifact. Neither makes the uploaded content rights-clear.

**Consequences:** Evidence expires or can no longer be checked, while a rights-bearing ROM may become publicly downloadable.

**Prevention:** Save a portable qualification receipt binding source revision, build ID, profile, exact ROM SHA-256, expected contract digest, command, hosted run IDs, and separate outcome counts. Retain the exact tested artifact/binding under the project's approved local evidence path when rights allow; never relabel a later binary as the tested one. Keep the public smoke lane authored-only. Do not upload third-party diagnostic ROMs/results without the applicable owner rights decision.

**Test/evidence boundary:** A result receipt without the exact artifact or an authorized reproducible recipe is a weaker retrospective record, not a replayable qualification. Attestations establish provenance claims, not correctness or rights.

**Detection:** An artifact path in a workflow allowlist, output packager, or retention archive that can include a ROM/ELF must be reviewed against D2 and the per-file rights manifest before the first hosted run.

**Prior art:** [GitHub Actions Docs, “Store and share data with workflow artifacts,” uploading and retention sections](https://docs.github.com/en/actions/tutorials/store-and-share-data); [GitHub Docs, public repository artifact/log retention](https://docs.github.com/en/organizations/managing-organization-settings/configuring-the-retention-period-for-github-actions-artifacts-and-logs-in-your-organization); [Using artifact attestations to establish provenance for builds](https://docs.github.com/en/actions/how-tos/secure-your-work/use-artifact-attestations/use-artifact-attestations).

## Moderate Pitfalls

### 1. Expanding to all libdragon tests under the banner of one-ROM support

**What goes wrong:** The milestone accumulates a broad upstream test corpus, several ROMs, multiple boot/region/save profiles, and extra CPU/RDP/RSP semantics before the first minimal guest works.

**Prevention:** Start with one project-authored guest, one pinned ROM, one boot/profile, and a refusal ledger. Keep libdragon's own tests as a separate local-only investigation until each ROM, asset, boot dependency, expected result, and publication path has a per-file rights row and D2 is resolved for any public diagnostic lane. Never clone N64 repositories; follow the project's pinned-file acquisition rule.

### 2. A changed shared machine rule breaks old profile guests

**What goes wrong:** A tuple/version predicate changes to make the new guest boot, but a committed v1.3 or earlier guest using the family was written under the old interpretation.

**Prevention:** Before any shared core change, enumerate every committed guest/test that exercises the affected profile family. Capture which behavior each consumes, retain the old profile's semantics or register a new profile, and run the cheap affected-owner cohort before broad qualification. The v1.3 retrospective records this exact class of regression after a family edge-rule update.

**Boundary:** A green new ROM does not establish older-profile compatibility. Keep digest and guest evidence per profile.

### 3. CPU/OS scope turns into a compatibility promise

**What goes wrong:** The minimum instructions and OS initialization needed by one guest are described as “libdragon support” or broad game compatibility.

**Prevention:** Let the first actual guest and the refusal ledger define the smallest subset. Name accepted profile policies, pin unsupported operations and their effects, and state explicitly that only the authored ROM and reached cases are covered. Use a new additive profile when semantics differ; preserve prior identities and ABI rules.

**Boundary:** Running a compiler-built program proves one path through fetched CPU/OS behavior; it does not establish that all SDK code or titles run.

### 4. Whole historical security debt is re-opened because 63 rows are marked deferred

**What goes wrong:** The team tries to verify all deferred Phase 11/12 security IDs even though the v1.3 carry record says they were medium/low, not required by the sampling rule, and had no open threats at the audited source.

**Prevention:** Treat those 63 rows as disclosed historical non-verification, never as verified. Run a focused security review for the new ROM/ELF admission, tool/package use, result parser, and any changed input path. Revisit old rows only when the v1.4 change touches their threat surface or new evidence raises severity.

## Phase-Specific Warnings

| Phase topic | Likely pitfall | Mitigation |
|---|---|---|
| SDK/toolchain intake | `n64brew/libdragon` source, prebuilt compiler, package install hooks, and generated ROM have different rights/provenance | Audit the precise source or release archive and all executed package hooks before use; never clone the repository; record exact digests and component owners |
| First guest | Writing many CPU fixes before testing a real built ROM | After rights/source preflight, build one minimal authored ROM and attempt a bounded actual run early; preserve first refusal and trace facts |
| Profile/boot | “Open IPL3” is treated as one universal identity or as permission for another boot image | Bind exact IPL3 hash, recipe, profile/region/boot route; reuse only the documented D3-approved pin |
| ELF/ROM admission | A loader accepts raw ELF sections without a separate input contract | Recommend standard `.z64` input, with ELF/map as provenance; if ELF is admitted, bound every segment/table and test transactional refusal |
| New core semantics | Legacy si-v3 guest behavior is changed without enumerating consumers | List every committed guest on the affected IDs and use additive IDs for changed semantics |
| Qualification | Test count passes while cases never execute or terminal result is absent | Lock an exact inventory and a reached guest-progress/result protocol with wrong-result, missing-result, timeout, and malformed-input controls |
| Sanitizers | ASan evidence for old code is reported as evidence for new ROM parsing | Use a fresh ASan/UBSan build for the changed core/parser and the owning malformed-input cases; stale `build/asan` is not evidence |
| Public CI/release | External tests or ROMs are uploaded under ordinary artifact handling | Preserve D2/D4/D5/D6/D7/D8 stops; authored-only smoke after rights audit; no release/tag while D6 is open |

## Sources

External sources below are official primary sources unless labeled otherwise. Confidence is MEDIUM per the research confidence classifier and source cross-check; recheck mutable releases during phase planning.

| Source | Relevant section/version | Public URL |
|---|---|---|
| libdragon README | n64brew/libdragon `trunk`, “Getting started: how to build/run a ROM”; “stable vs preview”; accessed 2026-12-04 | https://github.com/n64brew/libdragon#readme |
| Installing libdragon | n64brew/libdragon Wiki; edited 2026-10-05; “Overview”, “Option 1”, “Option 2”, “Option 3” | https://github.com/n64brew/libdragon/wiki/Installing-libdragon |
| libdragon toolchain release | V16.2.0-37360615130, released 2026-10-06; versions/dependencies and GPLv3 summary | https://github.com/n64brew/libdragon/releases/tag/toolchain-continuous-prerelease |
| libdragon license | `LICENSE.md`, n64brew/libdragon `trunk`, root license notice | https://github.com/n64brew/libdragon/blob/trunk/LICENSE.md |
| GCC Runtime Library Exception FAQ | Version 3.1; “How the Exception Works” and covered files | https://www.gnu.org/licenses/gcc-exception-3.1-faq.html |
| GCC manual | Current online manual; “Overall Options” (`-ffile-prefix-map`), “Developer Options” (`-frandom-seed`) | https://gcc.gnu.org/onlinedocs/gcc/Overall-Options.html ; https://gcc.gnu.org/onlinedocs/gcc/Developer-Options.html |
| GitHub Actions workflow artifacts | Current docs; “Uploading build and test artifacts”, “Configuring a custom artifact retention period” | https://docs.github.com/en/actions/tutorials/store-and-share-data |
| GitHub Actions artifact retention | Current docs; public repository bounds and default retention | https://docs.github.com/en/organizations/managing-organization-settings/configuring-the-retention-period-for-github-actions-artifacts-and-logs-in-your-organization |
| GitHub artifact attestations | Current docs; “Generating artifact attestations for your builds” | https://docs.github.com/en/actions/how-tos/secure-your-work/use-artifact-attestations/use-artifact-attestations |
| Tendies64 v1.3 close audit | Project evidence, 2026-12-02; GATE-05 and W1–W5 | `.planning/milestones/v1.3-MILESTONE-AUDIT.md` |
| Tendies64 v1.3 retrospective | Project evidence, 2026-12-02; “What Was Inefficient”, “Key Lessons” | `.planning/RETROSPECTIVE.md` |
