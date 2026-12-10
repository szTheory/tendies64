# Phase 16: Audited Guest Build and First Run - Context

**Gathered:** 2026-12-04
**Status:** Plan reviewed; ready for execution

<domain>
## Phase Boundary

Reproduce one project-authored libdragon ROM in canonical big-endian z64 format using the audited stable SDK/toolchain and a custom source-derived font-free IPL3. Document source/build/artifact rights and identities, define the independent guest expectation before execution, and preserve the exact production runner's first bounded result or refusal. Phase 17 owns emulator support for the exact custom IPL3/ELF route. Any later machine change must follow a reached refusal. The candidate stays local.

</domain>

<decisions>
## Implementation Decisions

### Delivery boundary
- Use one small authored guest and the standard `.z64` output from the pinned `n64.mk` recipe with the custom header supplied through `N64_ROM_HEADER`.
- Attempt that exact artifact through the production runner and supervisor as soon as the phase's source, build, expected-result and pre-use rights checks allow it. An admission or boot refusal before guest progress is valid first-attempt evidence, not a guest pass.
- Preserve the frozen public ABI, existing result-v2 meanings and all registered profile identities. Phase 16 may record the 29-ID baseline but does not add a profile or alter machine behavior.

### Source, build and artifact custody
- Pin the stable libdragon source, matching toolchain package and digest; record every executed tool and exact build recipe.
- Complete provenance and rights checks before acquiring or using packages and tools. Record reasonably identifiable link and asset inputs before building, then inspect the actual linked members, custom IPL3/header and generated assets before executing the ROM.
- [Owner decision, 2026-12-04] Reuse the cleared toolchain, SDK libraries/runtime, `n64.mk`, ROM builder, ELF/compression pipeline, and Unlicense boot sources. Replace dependencies gradually as separate work. Build a reproducible custom boot image from the approved font-free loader candidate with its provenance and notices intact. Preserve the loader's ELF search, load, decompress and handoff behavior and use a silent halt for fatal errors.
- [Owner decision, 2026-12-04] Exclude the stock production IPL3, generated stock `ipl3.h`, raw mixed loader and restricted boot font from all use, including locally. The FFC permits some embedding but requires written permission to adapt the typeface. No such permission exists. Always give `n64tool` the verified custom header. Its compile-time `ipl3.h` may be an ignored project-owned placeholder or a verified font-free header. Record measured input header and embedded boot sizes/digests. This route supersedes the stock-header recommendation and fixed-size assumption in earlier planning records.
- [Autonomous resolution, 2026-12-05] The pinned `n64tool.c` is GPL-2.0-or-later; GNU GPLv2 permits running a local copy. Plan 03 may build/run it only in ignored private storage with a project-owned no-payload `ipl3.h` placeholder as the sole include and exactly one verified custom `N64_ROM_HEADER`. Do not convey its source or binary or use the stock/default IPL3. The generated ROM still requires the separate exact-composition review. The boot header's final size is measured; no fixed 4 KiB size is assumed.
- Keep the ROM, ELF, map and other restricted build outputs in ignored local build storage. Commit portable source, manifests and sanitized evidence only. Any unresolved right stops use of the affected artifact and requires a specific owner decision.
- [Owner decision, 2026-12-04] Record this one ignored local-only candidate in a schema-conformant `fixtures/phase16/manifest.json`; keep `fixtures/manifest.json` and its oracle-request identity unchanged. The candidate remains unregistered and outside CI and public distribution.
- Default to the local artifact lane. Do not add hosted upload or distribution behavior in this phase.

### First-run contract
- Record the independently expected output, build-bound completion event, guest-tick bound and complete case inventory before running the emulator.
- Retain the earliest admission refusal, boot refusal or terminal outcome as an immutable attempt record. Keep guest progress, guest verdict and runner/supervisor status separate; require the declared guest path and contract for a pass.
- Do not add CPU/OS behavior before this first attempt. If it refuses, preserve the exact reached operation for Phase 17.

### Carry-in ownership
- Assign all five GATE-07 selected rows to explicit plan scopes: W2's 29-ID baseline sweep in Phase 16; W1 state-export wording, W3 changed-path sanitizers, W4 active claim limits in Phase 18; and W5 descriptor policy strings in Phase 17.
- Keep every other v1.3 audit and CARRY-02 row explicitly disposed as recorded in the rolling roadmap; do not inherit the v1.3 plan-count exception.

### Decided autonomously
- [Evidence storage] Q: "Where should generated ROM and build outputs live?" → Selected: "Ignored, task-local build output; portable manifests and sanitized evidence in the repository." — This is a local storage arrangement and is cheap to change.
- [First attempt] Q: "How should a refusal or incomplete first run be handled?" → Selected: "Preserve the earliest exact result and carry the reached refusal into Phase 17." — This retains evidence without changing the public contract.
- [Verification scope] Q: "Should this phase broaden tests or add infrastructure before observing the guest?" → Selected: "Run only the cheap rights, identity, inventory and actual-entry checks needed to authorize and capture the first attempt." — Additional local checks are easy to add when a concrete gap appears.

### the agent's Discretion
- Choose small internal record layouts and task-local helper names that match existing evidence and runner patterns, provided the identity, rights, result-class and immutability requirements above remain explicit.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- The v1.3 production runner, supervisor, fixture registry and result-v2 contract provide the actual admission and bounded-attempt seam.
- Existing profile manifests and immutable evidence records provide patterns for identities and sanitized portable receipts.
- `.planning/research/v1.4-fanout/SYNTHESIS.md` and its boot/toolchain/rights lenses already compare the source, build and first-run alternatives.
- Completed Plan 16-01 records the verified named source closure and font-free loader candidate in `docs/evidence/phase16-sdk-intake.md` and `fixtures/phase16/sdk-lock.json`. The compiler, custom boot output, ROM composition and execution remain evidence gates in downstream plans.

### Established Patterns
- Keep ROM handling transactional and bounded; refusals must happen before guest progress and preserve machine state.
- Separate artifact identity from rights permission, and source/build provenance from guest outcome.
- Prefer cheap actual-consumer checks before longer gates, and retain raw local captures only when they do not expose private paths or protected bytes.

### Integration Points
- Production runner and supervisor admission/result protocol.
- Pinned libdragon `n64.mk` build recipe and the local ignored build tree.
- Fixture/rights manifests, profile registry, and the 29 existing profile digest roster.
- CI remains the existing permitted authored regression lane; the new ROM stays local pending its exact rights review.

</code_context>

<specifics>
## Specific Ideas

Reuse the owner-accepted v1.4 sequence: clear source/tool and generated-artifact rights, prepare the independent expectation, run the real standard ROM early, then let its first exact refusal determine Phase 17. The existing ABI remains frozen, and the prepared IPL3-entry boundary does not claim PIF cold boot or hardware accuracy.

</specifics>

<deferred>
## Deferred Ideas

Arbitrary ROM/ELF admission, public or hosted guest artifacts, external diagnostic ROMs, PIF cold boot, broad CPU/OS work, state-27 runner export, VID-04 oracle work, physical-console testing, and additional profiles remain outside this phase or subject to their existing decision gates.

</deferred>
