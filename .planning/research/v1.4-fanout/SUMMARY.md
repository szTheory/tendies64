# v1.4 Research Summary: One libdragon-Built Guest

**Status:** Research recommendation for owner confirmation; no v1.4 requirements or phases are approved by this report.  
**Research date:** 2026-12-04

## Executive Summary

The v1.4 opportunity is a bounded end-to-end integration proof: run one project-authored diagnostic guest, built by a pinned stable libdragon toolchain through the ordinary ROM packaging path, under Tendies64's supervised headless runner, and report an independently specified terminal result. This closes a real evidence gap after v1.3: selected unmodified libdragon RSP microcode ran from an authored guest, but no SDK-built application ROM has been shown to boot and complete. Existing evidence is code inspection and saved history; no candidate ROM was built or run in this research.

Use the canonical big-endian N64 ROM bytes emitted by libdragon n64.mk as machine input. The pinned build path embeds the production open IPL3 and compresses the linked ELF by default; it differs from Tendies64's current prepared-warm, flat-payload profile, so an additive, exact fixture/profile route is required. Run the guest-visible IPL3 and loader from an explicitly named prepared IPL3-entry state; do not host-extract the ELF or claim PIF/console cold boot. Pin source, toolchain asset, build, IPL3, ROM, result adapter and profile separately. Require exact expected output plus a build-bound terminal event, and keep guest verdict distinct from runner/host status.

The recommendation is conditional on a compliant source/tool acquisition route and a complete rights/provenance ledger for the generated ROM. Prefer a digest-pinned official prebuilt MIPS toolchain after its provenance, versions, hooks and licenses are reviewed; source-building the toolchain is a costly fallback. Audit the exact linked libdragon, Newlib, libgcc, IPL3 and generated-resource closure before use, and decide whether the authored artifact may enter public CI or must stay local. Expand CPU/OS behavior only from the actual first refusal. One passing ROM supports only that exact software artifact/profile/build/test contract; it establishes neither hardware accuracy, broad libdragon/game compatibility nor market demand. Direct prior art for headless N64 testing exists in ares-64.

## Recommendation and Rationale

Proceed to owner confirmation with one authored guest, one standard .z64 ROM, one additive NTSC/cartridge/4 MiB profile, one independent guest result contract and the existing production runner/supervisor. Reuse the deterministic core, fixture allowlist, bounded guest-time runner, ISViewer capture and independent result validation. Keep the public C ABI frozen. Use a new result schema for libdragon boot milestones if the closed v2 grammar cannot represent them without changing old meanings.

The new profile is justified by a known format/boot mismatch, not by a promise of broad SDK support: the current qualified fixture is a flat warm-entry image using a different IPL3 route, while the normal n64.mk ROM contains a production IPL3 and compressed ELF. The first guest attempt must determine which additional reset, CPU, COP0/COP1, MI, memory, C-runtime or output semantics are actually needed. If it already reaches the contract, omit speculative core work. If no policy-compliant, rights-cleared artifact route exists, stop this candidate instead of substituting an upstream test ROM or widening the claim.

## Key Findings

### Stack

- Recommended SDK: official stable n64brew/libdragon at commit 98154dafd5ac50e74ee09a5de1035d24a53f54f0; do not follow moving trunk or preview.
- Recommended toolchain tuple from the pinned recipe: GCC 16.2.0, Binutils 2.45, Newlib 4.4.0.20231231, GMP 6.3.0, MPC 1.3.1 and MPFR 4.2.1. The exact matching release asset and digest remain unselected.
- The ordinary n64.mk route creates a standard ROM, embeds production open IPL3 and compresses ELF by default. The production IPL3 reads ELF program headers (PT_LOAD); this is distinct from the existing flat warm loader.
- Rights are composition-based: record the exact selected objects, libraries, IPL3 bytes, tools and generated assets. A repository-level license or hash is insufficient.

### Features

| Table stakes | Differentiators | Anti-features |
|---|---|---|
| Exact standard ROM admission; deterministic guest-tick bound; source-backed guest pass/fail contract; progress separate from terminal verdict; host status separate from guest result; profile/build/ROM/toolchain/result identities; rights/provenance manifest; explicit refusal/unsupported path. | Inspectable result bound to one machine profile and exact artifacts; optionally run the same guest through the C API and runner if the unchanged ABI supports it; repeat-run equality as reproducibility evidence. | “Full libdragon support”; arbitrary ROM or generic ELF admission; host-side ELF preload called boot; screenshot/log/normal exit as pass; third-party corpus without rights; GUI, A/V playback, accessories, 64DD or broad OS features in the first slice. |

Headless testing itself is not a demonstrated market gap. ares-64 documents a scripted headless N64 test runner. Tendies64's defensible result is exact, auditable profile/build/content binding, not uniqueness or evidence that users will switch.

### Architecture

Keep the current host fixture reader, bounded runner, deterministic machine facade, output capture and independent supervisor. The host verifies the exact ROM/build/rights manifest and passes bytes, never a path. The guest IPL3 performs its own ROM-visible ELF search, load and handoff; the runner observes bounded progress and ISViewer bytes; the supervisor validates completion, expected transcript and outcome. Bind machine policy to the profile and ROM/test identity to a separate fixture/build manifest. Preserve all existing profile and v2 result meanings.

### Pitfalls

1. A boot milestone, “PASS” string, screenshot or non-crash is mistaken for a completed test. Require independent expected output and explicit guest completion.
2. The root SDK license is mistaken for the generated ROM's full rights. Audit actual linked members, IPL3 and resources before use or publication.
3. A fixture allowlist is widened into an arbitrary ROM/ELF loader. Admit one exact bounded ROM and reject malformed or mismatched input transactionally.
4. A moving branch, prerelease label or floating package invalidates build identity. Pin the exact SDK source, toolchain asset/digest, build flags and artifact hashes.
5. Toolchain setup is put on every CI path without cost evidence. The upstream source build is about an hour and 7 GB; v1.3's cold macOS gate already used 689 of 750 seconds.

## Candidate Work Groups

These are dependency-based suggestions, not approved phases:

1. **Pre-use gate and first guest attempt.** Select a small authored diagnostic behavior and independent expectation; close source/tool/package provenance and artifact-rights checks; build the normal ROM, inspect the actual map/linked closure, and attempt the production runner early. Stop if the source route or rights ledger cannot pass.
2. **Observed boot/profile/result path.** Add the exact standard-ROM fixture and additive profile; implement only the boot and runtime semantics observed as necessary; use precise guest/host outcome classes and a versioned result protocol. Do not add a host ELF loader or broad SDK runtime.
3. **Qualification and close.** Add wrong-result, absent-result, timeout, refusal, malformed-input and harness-error controls; run fresh sanitizer evidence on changed admission/core paths; rebase the profile digest sweep; do local-first checks and the bounded hosted gate; retain the exact tested receipt and update only active claims/limits.

## Rolling Roadmap Implications

| Horizon | Candidate scope | Promotion evidence |
|---|---|---|
| **Next: v1.4** | One authored libdragon-built standard ROM with one exact profile and supervised terminal result. | Rights-cleared source/tool/output closure; exact ROM and build identities; independent expected contract; production runner reaches completion; separate negative outcomes; profile digest and hosted evidence where eligible. |
| **Near: v1.5** | One additional guest or behavior cluster selected from v1.4's observed refusal ledger and a named consumer need. | Distinct reached behavior, independent expectation, old guest/profile continuity, fresh evidence for changed paths. No ROM-count quota. |
| **Mid: v1.6+** | Commercial-shaped boot, larger memory, saves/accessories, or a private local lane only when a rights-cleared guest requires them. | Exact profile and primary-source policy, evidence for affected old guests, rights-cleared inputs; D8 before any private commercial-ROM lane. |
| **Long** | PAL/MPAL/RTC, 64DD, JIT/GPU, external diagnostics, RDP oracle, or LibFuturo only with a concrete trigger. | Named consumer, primary sources, additive profile, independent expectations; performance or rights evidence appropriate to the item. D2/D5/D8 and physical-testing stops remain. |

## v1.3 Debt and Budget

The v1.3 audit accepted 22/22 requirements and closed as tech_debt. Its 15 debt bullets are not 15 automatic v1.4 requirements, and the audit summary does not classify every bullet as a G3 warning/carry-in. Re-triage all rows and the CARRY-02 record before final requirements.

- **Must-have when triggered:** W2 digest sweep rebased on 29 registered IDs before profile/behavior changes and at close; W3 fresh ASan/UBSan for changed core/admission/parser code; W4 active R-1/R-2 claim/profile-limit correction before reuse; W5 accurate policy strings on the new descriptor. Include the new claim's complete inventory and actual hosted run IDs.
- **Exclude by default:** W1 runner state-27 export behavior; correct any live documentation that overstates runner support, but do not implement export just to clear debt. Treat PERF-01 gaps, qmix revision metadata (unless reused), bulk 31-file dated-text cleanup, historical F-143 redesign, archived script readers and throwaway-tool cleanup as deferred or out of scope unless directly touched.
- **Keep historical disclosure, not a blanket re-audit:** 63 deferred security IDs and 28 non-blocking human-verification items. Review the new ROM/tool/parser/input surfaces only; do not label old deferred records verified.
- **G3:** a proposed four-row carry-in set is W2, W3 if core/admission changes, W4 active claim limits and W5 new-profile policy. An independently counted active-text or W1 documentation row would consume the fifth slot. The exact G3 count is unknown until re-triage; at most five rows may enter, each with an owning plan or an explicit move out of scope.
- **G4/G5:** at most three phases; 12 initial/15 total plans per phase; four tasks/about 45 minutes per plan; 30–36 plans as a target, 40 hard ceiling. Do not inherit v1.3's 17-plan exception. Keep the cold macOS gate at 750 seconds and mark tests over 10 seconds with COST and a lane.

## Cheap Falsifier Before Detailed Requirement Lock

The cheap pre-requirement falsifier is a source-only comparison of the pinned n64.mk default ROM path against the current fixture/profile and result contract. The fan-out already did this: normal output uses production IPL3 plus compressed ELF, while the accepted Tendies64 fixture path is a prepared warm, flat payload with a different compatibility IPL3. That falsifies any plan to reuse the old profile unchanged. It does not establish that the guest will boot or identify its CPU/OS needs. After pre-use rights/provenance checks pass, G8 still calls for an early actual authored-guest attempt in the first implementation phase; that experiment should set the core-work scope, but no ROM/tool was acquired or run in this research.

## Confidence and Gaps

| Area | Confidence | Limit |
|---|---|---|
| Stack | Medium | Official source pins and recipe are documented; exact matching prebuilt asset/digest and acquisition route remain open. |
| Features | Medium | Existing runner and prior art are documented; no user-demand evidence or candidate guest protocol exists. |
| Architecture | Medium | Existing seams and upstream boot source are inspected; no built ROM has established actual loader/constructor requirements. |
| Pitfalls / process | High for saved project policy and audit; medium for mutable upstream facts | G3's exact current row count and package/ROM rights are unresolved. |

Main gaps: selected toolchain asset and source acquisition method; actual generated-ROM link/resource closure and rights; the guest's independently expected behavior and terminal signal; prepared IPL3 entry state; first refusal; whether public CI artifacts are permitted; exact cold-gate cost. No hardware result, broad compatibility evidence, or market-demand evidence was generated.

## Sources

Project records: Tendies64 Project Instructions, “Product and engineering direction” and “Evidence and current-state rules”; Autonomous Operation Policy, §§1–4 and v1.3 execution rules; Rolling Roadmap, G1–G8 and D2–D8; Project State; v1.3 Milestone Audit, Evidence and “Notes for the next milestone”; Tendies64 Retrospective, v1.3 lessons and measurements.

Primary sources: [libdragon README, stable API/branch guidance at commit 98154dafd5ac50e74ee09a5de1035d24a53f54f0](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/README.md); [libdragon n64.mk, default compression and .z64 rules at the same commit](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/n64.mk); [libdragon boot README, “Using IPL3” and ELF format](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/boot/README.md); [libdragon toolchain recipe, version constants](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/tools/build-toolchain.sh); [Installing libdragon, options 1–3](https://github.com/n64brew/libdragon/wiki/Installing-libdragon); [libdragon toolchain continuous prerelease](https://github.com/n64brew/libdragon/releases/tag/toolchain-continuous-prerelease); [GCC Runtime Library Exception FAQ v3.1](https://www.gnu.org/licenses/gcc-exception-3.1-faq.html); [Newlib COPYING.NEWLIB](https://sourceware.org/git/?p=newlib-cygwin.git;a=blob;f=newlib/COPYING.NEWLIB); [libdragon Debugging Support API, “Logging,” Doxygen 1.9.8, generated 2026-09-14](https://libdragon.dev/ref/group__debug.html); [ares-64 README_JS.md, “Headless testing (ares-test)”](https://github.com/HailToDodongo/ares-64/blob/imgui/README_JS.md).
