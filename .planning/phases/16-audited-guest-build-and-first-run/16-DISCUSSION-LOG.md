# Phase 16: Audited Guest Build and First Run - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-04
**Phase:** 16-audited-guest-build-and-first-run
**Areas discussed:** delivery boundary; source, build and artifact custody; first-run contract; carry-in ownership

---

The v1.4 owner scope, STATE.md decisions, ROADMAP.md success criteria, and the existing decision-focused v1.4 fan-out synthesis resolve the phase's product and one-way choices. No new user preference or hard-to-reverse decision was needed, so no question was presented. Repeating the existing multi-cluster fan-out would not change the recommendation or evidence plan. The remaining internal choices below are reversible and recorded in CONTEXT.md.

## the agent's Discretion

Select task-local ignored storage for generated outputs, preserve the first exact attempt outcome, and keep early verification limited to checks required to authorize and observe that attempt.

## Deferred Ideas

No new deferred ideas; existing out-of-scope boundaries are listed in CONTEXT.md.

## Decided autonomously

[auto] [Evidence storage] — Q: "Where should generated ROM and build outputs live?" → Selected: "Ignored, task-local build output; portable manifests and sanitized evidence in the repository." (reversible technical — the local storage arrangement is cheap to change)
[auto] [First attempt] — Q: "How should a refusal or incomplete first run be handled?" → Selected: "Preserve the earliest exact result and carry the reached refusal into Phase 17." (reversible technical — this retains evidence without changing the public contract)
[auto] [Verification scope] — Q: "Should this phase broaden tests or add infrastructure before observing the guest?" → Selected: "Run only the cheap rights, identity, inventory and actual-entry checks needed to authorize and capture the first attempt." (reversible technical — additional local checks are easy to add when a concrete gap appears)

## Owner decision during plan review

Plan review found that the canonical fixture manifest is pinned by an owner-gated oracle-authority check, while the project also requires a manifest entry for each ROM fixture. The owner selected a schema-conformant phase-local `fixtures/phase16/manifest.json` for the single ignored local-only candidate. The root `fixtures/manifest.json` and oracle-request identity remain unchanged; the new artifact is not registered or distributed. This choice is recorded in CONTEXT.md and implemented by Plan 16-03.

## Owner decision after SDK intake

Plan 16-01 identified the restricted error-font content in the pinned boot loader. The FFC permits some embedding and requires written permission to adapt the typeface. The owner selected a font-free build without using the font or stock IPL3, even locally. The owner directed reuse of the audited toolchain, SDK libraries and runtime, stock build and packaging tools, ELF/compression pipeline and cleared Unlicense boot sources. Dependency replacement can proceed gradually in later work.

The intake records the original mixed file identity, removal of its raw staged copy, the exact sanitized candidate, and the cleared production-configured source and linker closure. The candidate preserves ELF search, load, decompression and handoff, with a silent halt on fatal errors. Plan 16-03 adopts reviewed font-free source with provenance, builds the custom image and passes it through `N64_ROM_HEADER`. The normal packager input and final embedded boot ranges have independently recorded actual sizes and hashes. Plan 16-01 compiled no source and produced no ROM or guest result. [SDK intake evidence](../../../docs/evidence/phase16-sdk-intake.md).

## Temporary local-only font use reconsidered

The owner asked whether the font could be used for one private build and replaced before any later build. We rechecked the current 1001Fonts FFC terms: they allow font embedding in an application when the app does not offer the font for download, but separately prohibit modifying, adapting or building on the typeface without written author permission. The pinned boot source contains a derived inline glyph table; the checked-in IPL3 binary also lacks a verified source/composition record, and the exact font payload was not acquired. A local-only first build would therefore still rely on an uncleared adapted input. Keep the source-derived font-free route; revisit only if written permission or an independently cleared, unmodified font route is established. See the [font page](https://www.1001fonts.com/simple-5x8-font.html) and [FFC terms](https://www.1001fonts.com/licenses/ffc.html).

## GPL packager scope resolved

The Wave 1 review identified that the intake lock described `n64tool.c` as source-review-only while Plan 03 depended on a private packager invocation. The pinned source identifies GPL-2.0-or-later; GNU GPLv2 section 0 leaves running the program unrestricted ([GNU GPLv2](https://www.gnu.org/licenses/old-licenses/gpl-2.0.en.html)). The portable lock and build plan now allow only private local build/run with a project-owned no-payload compile-time `ipl3.h` placeholder as the sole include and the verified custom `N64_ROM_HEADER`. The SDK source and executable remain private, and the stock/default IPL3 is still excluded. The actual packager command and generated byte composition remain Plan 03 pre-use gates. The intake `ready.json` is historical and retained unchanged; its provisional fixed-size wording is superseded by the measured-size contract.
