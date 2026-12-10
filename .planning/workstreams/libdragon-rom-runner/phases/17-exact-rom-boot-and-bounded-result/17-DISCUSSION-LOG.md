# Phase 17: Exact ROM Boot and Bounded Result - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-05
**Phase:** 17-exact-rom-boot-and-bounded-result
**Areas discussed:** Local ROM admission and custody, IPL3-to-ELF boot path, bounded result and controls

---

## Local ROM admission and custody

| Option | Description | Selected |
|--------|-------------|----------|
| Runtime-load a manifest path | Read a user-supplied manifest in the supervisor; flexible but adds path, parser, mutation-race, and cross-binding surface. | |
| Generate a local-only exact row | Derive the compiled lookup row from the already approved phase-local manifest plus a new fixed Phase 17 profile/boot/contract binding. | ✓ |
| Handwrite a compiled row | Small runtime change, but duplicates manifest identity and needs a strict parity gate. | |

**User's choice:** Carry forward the explicit owner decision to use the Phase 16 local-only manifest while keeping the root manifest and oracle identity pinned. Codex selected the generated fixed-input row as the implementation recommendation.
**Notes:** The admission lens found the exact refusal in `runner/t64_supervisor.c` size/SHA lookup and confirmed the phase manifest itself has no runtime profile (`phase16-unassigned`). The adversarial check required the generator to validate fixed manifest/binding hashes, ROM size/SHA, and local-only rights, and to avoid any arbitrary runtime manifest path.

---

## IPL3-to-ELF boot path

| Option | Description | Selected |
|--------|-------------|----------|
| Add one exact profile and follow reached operations | Use the named prepared IPL3-entry state, execute the candidate IPL3 in the guest, and only add machine behavior after an observed refusal. | ✓ |
| Host-load the ELF | Bypasses the ROM's IPL3 behavior and does not meet the Phase 17 goal. | |
| Broaden CPU/OS boot behavior up front | Speculative changes risk older profiles and violate the refusal-led scope. | |

**User's choice:** The roadmap's accepted scope is one additive profile running the exact ROM through its guest IPL3 and packaged ELF; existing profile identities remain stable.
**Notes:** The pinned libdragon boot README documents ELF search/load/decompression and handoff. Research identified the prepared entry `0xa4000040` and an already supported first `ANDI` instruction. The adversarial review found that a new profile descriptor alone is insufficient: `core/t64_machine.c` also needs a profile-specific exact ROM/boot admission and preparation path. It warned that the 5,520-byte payload must not be copied wholesale into DMEM, where the existing path copies 4,032 bytes. Bind the measured ranges/transfers instead. No user-owned scope or rights stop is crossed by this route.

---

## Bounded result and controls

| Option | Description | Selected |
|--------|-------------|----------|
| Strict `t64.real-run` v1 envelope | Keep result-v2 intact and add separately versioned progress, guest verdict, and host/supervisor status. | ✓ |
| Replace the flat v2 result with v3 | One record, but entails a broader migration and risks changing old result meanings. | |
| Pair v2 with an unversioned sidecar | Leaves v2 intact but can misstate outcomes if the sidecar is absent or stale. | |

**User's choice:** Preserve existing result-v2 meanings; the roadmap requires a versioned result contract with separate guest progress, guest verdict, and host/runner status.
**Notes:** The recommendation keeps v2 as an unchanged inner/adjacent contract and adds a strict phase-specific envelope. It requires exact output plus the build-bound completion event within 600,000 guest ticks, with the 30,000 ms watchdog separately reported. Tests must distinguish changed-digest, malformed, truncated, oversized, wrong-profile, guest timeout, wall timeout, output overflow, child failure, and malformed report; failed core admission must also leave machine state unchanged.

---

## Decision-focused research synthesis and adversarial check

Three read-only lenses compared the exact admission path, the IPL3/profile path, and result/negative-control options. The synthesized recommendation is a fixed-input local generated fixture row plus a new phase-specific profile and boot binding, reached through a prepared IPL3-entry state, with v2-compatible result reporting under a strict new envelope. A separate adversarial pass confirmed no new owner decision is required, but tightened the plan: a table row alone does not clear the core machine's fixed open-IPL3 recognizer; use a dedicated profile-specific path and distinguish 5,584-byte header input, 5,520-byte embedded IPL3 span, and the prior 4,032-byte DMEM copy. Do not change CPU/OS behavior before the exact candidate reaches a refusal.

## the agent's Discretion

- Exact Phase 17 profile identifier and policy strings, derived from existing conventions and checked against actual behavior.
- Smallest local build-time generator seam and test organization, with no new runtime dependency.

## Deferred Ideas

- General runtime manifest loading, arbitrary ROM/ELF admission, hosted candidate runs, stock/font-derived IPL3, PIF cold boot, external diagnostic suites, physical testing, oracle work, broad CPU/OS support, and additional profiles.
