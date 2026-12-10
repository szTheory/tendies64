# Phase 17: Exact ROM Boot and Bounded Result - Context

**Gathered:** 2026-12-05
**Status:** Ready for planning

<domain>
## Phase Boundary

Run the exact Phase 16 authored standard ROM through its source-derived font-free IPL3 and embedded ELF under one additive NTSC/cartridge/4 MiB profile. The production runner must preserve a bounded, separately reported guest and host result. Keep the ROM bytes, Phase 16 evidence, root fixture manifest, oracle identity, earlier profiles, and result-v2 meanings stable. This is not PIF cold boot, arbitrary ROM/ELF loading, hardware validation, or broad CPU/OS compatibility work.

</domain>

<decisions>
## Implementation Decisions

### Owner decisions carried forward
- Reuse the schema-conformant local candidate record at `fixtures/phase16/manifest.json`; keep `fixtures/manifest.json` and its oracle-request identity unchanged. The candidate and raw outputs stay in ignored local storage, outside hosted guest execution and distribution.
- Reuse the cleared libdragon SDK, toolchain, libraries, `n64.mk`, ROM builder, and Unlicense source-derived font-free IPL3 as a bootstrap. Replace dependencies gradually when a concrete capability justifies it. Add no dependency for this phase without a specific need and rights review.
- Keep the stock/default generated IPL3 and adapted font data excluded. Reuse the already built font-free candidate; its Phase 16 identity is 131,072 bytes with SHA-256 `bdc226f055984aa114868afef602196c946b10d66212796d67c8b13f8661c979`.

### Local candidate admission and custody
- Keep Phase 16 `manifest.json`, `run-binding.json`, first-attempt receipt, and raw result immutable. The Phase 16 manifest labels the profile `phase16-unassigned` and its binding has no `profile_id`; Phase 17 must add a separate sealed binding for the new profile instead of inferring one from that placeholder.
- Prefer a fixed-input, local-only generated exact fixture row derived from the approved phase-local manifest plus the new Phase 17 profile/boot/contract binding. Validate both source hashes, the exact ROM size and digest, and local-only rights before emission. Do not add a general runtime option that admits arbitrary manifest paths, hand-copy an unverified digest, or modify the root fixture registry.
- Keep the local generated row out of hosted candidate runs. Review the source and binding at exact identities before the one Phase 17 supervised retry.

### Guest boot and profile
- Add one new named NTSC/cartridge/4 MiB profile with exact profile, boot-policy, IPL3, and ROM identities. Preserve all existing profile IDs, hashes, policies, and behavior.
- Enter through a named prepared IPL3-entry state and execute the ROM's custom font-free IPL3. The host may use the ELF, map, and symbols as evidence, but the guest must find/load/decompress its embedded ELF and transfer to its entry point; do not host-load the ELF.
- Keep the distinct measured sizes and identities: 5,584-byte custom header input, 5,520-byte embedded IPL3 span/payload, 131,072-byte ROM, and packaged ELF. Existing open-IPL3 preparation copies 4,032 bytes into DMEM; do not replace that constant with 5,520. Model the candidate's actual ROM-backed boot ranges and transfers in a profile-specific path while leaving the existing recognizer and prepared states unchanged.
- The candidate starts at `0xa4000040`; its first word is `0x3044d236` (`ANDI a0,v0,0xd236`), already supported and covered. Do not add CPU or OS behavior before the supervised attempt reaches a specific refusal. If it refuses, change only behavior required by that reached operation and independently grounded in a primary source.
- Do not claim PIF/cold-console boot, hardware accuracy, or compatibility beyond this exact ROM, profile, build, and result.

### Result contract and controls
- Preserve `t64.result` version 2 and its existing meanings. Add a strict, separately versioned `t64.real-run` v1 envelope for the new guest path, separating guest progress, guest verdict, and runner/supervisor status. A pass requires the independent expected transcript and build-bound completion BREAK within 600,000 guest ticks; keep the 30,000 ms host watchdog independent.
- Require the exact candidate/profile path to show prepared-entry, custom IPL3 execution, ELF handoff, expected output, and completion. Exercise wrong-digest/changed-content, malformed, truncated, oversized, and wrong-profile refusals before guest progress; directly prove failed core admission leaves machine state unchanged. Keep output overflow, guest timeout, wall timeout, child failure, and malformed reports distinct and unable to produce a guest pass.
- Preserve the 29 registered profile identities and their baseline. Phase 18 owns the final repeat and fresh changed-path ASan/UBSan qualification; Phase 17 must still check that its profile changes did not alter older identities.

### Decided autonomously
- [Local admission] Q: "How should the approved phase-local identity reach the existing exact-fixture table?" → Selected: "Generate a local-only exact row from fixed manifest and Phase 17 binding inputs." — The single-candidate row is easy to remove before release, while keeping the public root registry and runtime path closed.
- [Result reporting] Q: "How should the new progress/guest/host fields fit without changing result-v2?" → Selected: "Use a strict `t64.real-run` v1 envelope and leave the `t64.result` v2 parser and meanings unchanged." — This new local contract can be revised before any release; existing v2 consumers remain stable.
- [First attempt] Q: "When should the Phase 17 candidate be retried?" → Selected: "After exact source, profile, boot, rights, and review gates pass, make one bounded supervised retry and let its first reached refusal determine any core change." — This reuses the retained ROM and avoids speculative CPU/OS edits.
- [Font rights, 2026-12-05] The owner asked whether the adapted boot font could be used temporarily in private and replaced before commitment or distribution, then delegated the rights decision. Keep the font-free route: the font-specific [1001Fonts FFC license](https://www.1001fonts.com/licenses/ffc.html) allows application embedding of the typeface when unmodified, but bars modifying or adapting it without written author permission. Keeping generated/adapted glyph data uncommitted or local does not clear that restriction. No permission is recorded.

### the agent's Discretion
- Choose the exact new profile ID and policy strings from existing naming and canonical-hash patterns; state what behavior each string names.
- Choose the smallest build-time generator seam and test partition that bind the fixed local manifest and Phase 17 record without a new runtime dependency.
- Keep each implementation/review wave within the milestone plan limits and retain all original evidence.

### Post-review owner direction (2026-12-05)
- After Plan 09 independently classified `attempt-01` as a duplicate-mode-flag usage failure before guest launch, the owner directed us to unblock the milestone and keep moving. This authorizes exactly one separately planned corrected local invocation in Plan 10, using `attempt-02` and the same reviewed font-free ROM, profile, input, and bounds. Remove the redundant `--real` argument; `--real-run-v1` already selects the real-run mode.
- Do not replay or modify `attempt-01`. At the time this direction was recorded, no further candidate invocation was authorized after `attempt-02`; the owner later superseded that one-run ceiling for local attempts within the approved scope. Preserve each result and make evidence-backed corrections. Phase 18 stays gated until an independent review confirms the Phase 17 must-haves.
- The current tree has zero PII findings. Nine history-only matches are old private absolute workspace links in summaries, with no credentials, email, or ROM payload. The owner directed us to continue if they cannot be safely removed; the scanner prohibits history rewriting, so leave those commits unchanged. No push, hosted candidate run, or publication is included.
- Superseding owner direction (2026-12-05): the attempt-02 one-run ceiling is lifted for local candidate execution within this already approved font-free ROM/profile/input/bounds and local-only rights scope. Run as many bounded local attempts as needed without per-run authorization. If repeated prelaunch failures recur, pause and independently sanity-check/fan out the plan before continuing. Rights, publication, physical-test, and out-of-scope stops remain unchanged.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `runner/t64_real_fixture.c` provides exact size/SHA fixture lookup; `runner/t64_supervisor.c` hashes the bounded regular file and refuses unknown identity before input snapshot or child launch.
- `fixtures/phase16/manifest.json`, `fixtures/phase16/run-binding.json`, and the Phase 16 build/rights records provide the reviewed local ROM and font-free boot identities.
- `runner/t64_result_check.c`, `runner/t64_real.c`, and the v2/control/runner tests provide result and supervisor seams.
- `core/t64_machine.c`, `core/tests/test_boot_entry.c`, existing profile descriptor code, and the 29-ID digest sweep provide the admission, prepared-entry, profile, and continuity patterns.

### Established Patterns
- Admit only exact canonical ROM identities; refuse before guest progress and leave state unchanged on failed machine admission.
- Add behavior through a new profile identity instead of changing registered profiles; keep full profile, boot, asset, and payload hashes distinct.
- Reuse existing JSON, build, test, and result-checking code before considering a new dependency. Run the accepted consumer path early after the cheap pre-use gates.
- Treat the Phase 16 result as a preserved prelaunch exact-fixture identity refusal, not as guest success or failure.

### Integration Points
- Local manifest/binding to the exact fixture registry and offline build configuration.
- New additive profile and profile-specific ROM/boot admission and prepared-entry path in core/runner.
- Guest-visible progress and the strict `t64.real-run` producer/checker alongside unchanged result-v2.
- CTest admission, profile, boot-entry, result, and supervisor controls; local evidence, rights, PII, and provenance scans.

</code_context>

<specifics>
## Specific Ideas

The Phase 16 first run reached only the exact size+SHA fixture lookup: supervisor exit 1, guest tick/instructions 0, no input snapshot, `run.meta`, guest log, or runner launch. Keep that original attempt intact. The next guest instruction is `ANDI` at `0xa4000040`, so first prove the new profile and custom boot path reach it before considering core changes.

Use these project records: `.planning/ROADMAP.md` Phase 17 criteria; `.planning/REQUIREMENTS.md` BOOT-05, RUN-08, RUN-09, CORE-08; `.planning/phases/16-audited-guest-build-and-first-run/16-CONTEXT.md`; `.planning/phases/16-audited-guest-build-and-first-run/16-VERIFICATION.md`; `docs/evidence/phase16-first-run.md`; `docs/evidence/phase16-guest-build.md`; `fixtures/phase16/manifest.json`; and `fixtures/phase16/run-binding.json`.

The pinned libdragon boot source describes its IPL3 RDRAM setup, ELF search/load/decompression, and entry handoff: `https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/boot/README.md`. Use it as the source for libdragon behavior, not as evidence of PIF cold boot or hardware validation.

</specifics>

<deferred>
## Deferred Ideas

Keep arbitrary ROM/ELF loading, public or hosted candidate execution, external diagnostic ROMs, stock/default IPL3 or font adaptation, PIF cold boot, physical-console tests, oracle work, broad CPU/OS compatibility, extra profiles, and D8 private commercial-ROM work outside this phase or behind their existing gates.

</deferred>
