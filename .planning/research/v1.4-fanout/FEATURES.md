# Feature Landscape: v1.4 libdragon ROM Runner

**Domain:** Headless execution and test reporting for a libdragon-built Nintendo 64 ROM  
**Researched:** 2026-12-04  
**Overall confidence:** MEDIUM

## Scope and evidence labels

- **Owner direction:** the rolling roadmap names v1.4 as a pinned, unmodified libdragon-built ROM that boots and reports pass/fail headlessly, with a new IPL3/ELF admission profile. Toolchain and complete ROM rights are promotion conditions. It does not promise all libdragon applications. See `.planning/ROADMAP.md`, Rolling Roadmap.
- **Code observation (read-only, not executed):** the existing real runner is a smoke/qualification runner over a closed fixture table. It admits exact fixture identities and profile IDs; only the original hello row is pass-eligible by default. It needs an exact authored completion PC/BREAK, boot milestones and matching transcript for `pass`. An unknown fixture/profile is refused. See `runner/t64_real_fixture.c`, `runner/t64_real.c::run_real`, and `runner/t64_supervisor.c::parse_args`.
- **Code observation:** the active loader contract is a prepared warm profile with the exact pinned 4 KiB compatibility IPL3 asset, a flat payload, a 1 MiB ceiling and an authored cartridge. It explicitly does not qualify normal libdragon ELF boot, cold boot or general cartridge compatibility. See `docs/spec/boot-limits.md`.
- **Code observation:** the v1.3 audit says the state-27 runner export path is dead because no `si-v3` profile is admitted; runner state import remains state 25 only. Core state coverage does not imply real-runner support. See `.planning/milestones/v1.3-MILESTONE-AUDIT.md` W1 and `docs/spec/state-container.md`, Runner Surface.
- **Official source facts:** libdragon `n64.mk` turns a linked ELF into a `.z64`; it strips/compresses the ELF, creates symbol data, invokes `n64tool`, and can add DFS/MSYM data. `n64tool` defaults to libdragon's IPL3. The default path is materially different from Tendies64's current flat warm loader. Sources: [libdragon n64.mk](https://github.com/n64brew/libdragon/blob/trunk/n64.mk), [libdragon n64tool](https://github.com/n64brew/libdragon/blob/trunk/tools/n64tool.c).
- **Official source facts:** libdragon's debug documentation offers optional emulator logging (`DEBUG_FEATURE_LOG_EMU`) and gives `stderr`/`debugf` as a logging route; it describes log transport, not a universal PASS/FAIL result schema. This is a bounded observation of docs reviewed, not a claim that no convention exists in a specific test ROM. Source: [Debugging Support, libdragon API Reference](https://libdragon.dev/ref/group__debug.html), generated 2026-09-14.
- **Inference:** the key v1.4 seam is the packaged ROM's IPL3/compressed-ELF boot and C-runtime path, plus a trustworthy guest verdict. It is not merely accepting a larger `.z64` file.
- **Unknown:** the exact stable libdragon commit/toolchain, a rights-cleared test ROM and linked-binary closure, and the selected guest's machine-readable success/failure convention have not been pinned or run in this research.

## Table Stakes

Features users need for the runner to be useful and for its result to be interpretable.

| Feature | Why Expected | Complexity | Notes |
|---------|--------------|------------|-------|
| Run the normal libdragon package path under one named profile | A libdragon user supplies the ROM emitted by libdragon's build, not a hand-flattened payload. | High | Pin the libdragon source and toolchain, ROM bytes, IPL3, boot policy and exact profile digest. Start with NTSC cartridge, 4 MiB RDRAM and no optional devices. Keep the old warm profile identity unchanged. |
| Headless, deterministic guest-time execution | Automated use cannot depend on a window, sound card, sleep duration or machine load. | Medium | Keep guest-tick bound separate from the host wall backstop. `timeout` means the guest reached its declared guest-time bound; wall expiry, process death, malformed report and output I/O failures are host/harness errors. |
| A documented guest test verdict contract | A ROM that starts or prints text has not necessarily passed its test. | High | Pass only on a positive terminal result recognized by a pinned adapter for the selected guest, with expected test counts/results satisfied. Explicit guest failure is `fail`; an absent or unsupported boot path is a boot/support result; reaching guest bound is `timeout`. Do not assume `debugf` itself provides a verdict. |
| Progress and terminal result separated | A useful report distinguishes “never entered the app,” “entered and advanced,” “test completed,” and “test failed.” | Medium | Retain guest milestones, guest tick and retired instruction count as observations. Progress is not pass. A missing completion marker after progress is incomplete or timeout according to the bound, never success from normal host exit. |
| Host status separated from guest outcome | A host runner crash or report parser defect says nothing about the guest's correctness. | Medium | Report a guest verdict only when the child report and captures are valid. Preserve setup/refusal, wall-backstop, signal, nonzero runner exit, no-result and invalid-capture detail as host/harness status. Existing `t64.result` v2 has the relevant distinctions but encodes host failures in its `outcome=harness-error`; preserve semantics if adding a clearer versioned presentation. |
| Identity-bound, machine-readable evidence | Users must be able to reproduce what the result applies to. | Medium | Bind profile ID/digest, core and runner build/source identity, ROM SHA-256, IPL3/source payload identity, toolchain and guest/test-adapter identity, input digest and guest bound. Reuse the project's canonical report rules; avoid host path or wall-time fields in canonical guest evidence. |
| Rights and untrusted-input handling | Toolchain output may contain code and assets beyond libdragon's own source. ROMs remain untrusted inputs. | High | Keep per-file/source/revision/build-recipe and output-composition records. Audit the exact IPL3, libdragon archive members, newlib/libgcc/libm, generated tools, optional assets and notices before use/publication. A toolchain package's license label does not by itself settle output-ROM rights. |
| A clear unsupported/execution refusal path | A narrow emulator profile will encounter instructions, devices and boot operations it does not model. | Medium | Preserve the first refusal and progress evidence; classify unsupported execution separately from a known guest assertion failure. Never silently widen to another profile. |

## Differentiators

| Feature | Value Proposition | Complexity | Notes |
|---------|-------------------|------------|-------|
| Evidence bound to profile, build, ROM, boot image and result adapter | The result says exactly which Tendies64 machine/profile and guest contract passed. | Medium | This is the defensible product distinction beside mature emulators; it is not evidence that users will switch. |
| Same guest can run through the canonical C API and headless runner | Homebrew developers can test both the CLI and an independent embedder against the same guest-time contract. | Medium | Use only if the unchanged installed consumer can exercise the new profile without ABI break. Do not duplicate the machine core in the runner. |
| Deterministic replay or repeated-run equality attached to a result | Makes failures reproducible and helps developers compare partitions or input schedules. | Medium | The API already has replay primitives; defer if adding this would widen the boot/ELF slice. A run digest alone is not an independent oracle. |
| Optional raw A/V capture with guest timing | Developers can inspect output streams without binding test verdict to host presentation. | Medium | Existing `docs/spec/raw-capture.md` already defines an opt-in local bundle with profile/build/content/input identities. Use it only when the chosen guest actually produces both streams and rights permit retaining them. |

**Positioning check:** headless ROM testing itself is not a gap. The HailToDodongo `ares-64` README documents `ares-test`, a no-window/no-GPU/no-audio JavaScript CLI that controls ROM lifecycle, emulated-time waits, input, screenshots, audio recording and ISViewer logs. Its README shows a screenshot hash assertion. That is read-only prior art, not a claim about upstream Ares or a reason to copy its code. Source: [ares-64 README](https://github.com/HailToDodongo/ares-64), “Headless testing (`ares-test`).”

## Anti-Features

| Anti-Feature | Why Avoid | What to Do Instead |
|--------------|-----------|-------------------|
| “Runs libdragon games” or general N64 compatibility from one ROM | One execution covers one compiled path, profile and result adapter. | State the exact ROM/toolchain/profile/build/result and name unexercised behavior. Promote more guests/profiles only with separate evidence. |
| Treat boot, entry to `main`, a screenshot, normal process exit or nonempty log as `pass` | These can all happen before a test completes or while it fails. | Require an explicit positive guest result and an adapter that validates the selected guest's completion and expected cases. |
| Parse generic `PASS`/`FAIL` strings as an SDK-wide convention | The official debug docs describe logging, not a universal test protocol; logs may include partial, stale or diagnostic lines. | Pin a guest-specific protocol (or source-backed expected transcript) and add parser controls for malformed, incomplete and contradictory records. |
| Fold host failures into guest `fail` or guest `timeout` | Wall-time/process/report failures do not establish guest behavior; guest timeout is specifically guest-time-bound. | Keep host status and guest outcome as separate dimensions; keep build/rights/setup refusal before guest start. |
| Use captured A/V to define pass implicitly | Rendering/audio capture, image quality, host playback and test correctness are different observations. | Keep raw video/audio opt-in and separately hashed/timed; compare to an independent oracle only for a named test requirement. |
| Generic unrestricted ROM ingestion in public CI | Arbitrary guest bytes and linked assets can be rights-bearing or malicious. | Pin one rights-cleared fixture for qualification; treat any later user-supplied local run as untrusted input and disclose its evidence tier. |
| Add graphics, audio playback, GUI, controller UI, 64DD, Expansion Pak, commercial ROM support, or a debugger to the first runner slice | These multiply device, timing, rights and result-surface scope before the core IPL3/ELF route is established. | Run headlessly with no host A/V devices; capture guest streams only as evidence when already supported. |
| Copy ares, another emulator, or another N64 project's runner implementation | It conflicts with the one canonical Tendies64 core and brings separate licensing and maintenance costs. | Implement a small host adapter around the existing C API and runner/supervisor boundaries, with provenance for any copied helper. |

## Feature Dependencies

```text
Pinned libdragon source/toolchain + rights closure
  → reproducible .z64/ELF package and source/binary identities
  → named open-IPL3/ELF boot profile and bounded admission
  → real app-entry/progress observations
  → selected guest's pass/fail protocol and fixture-specific adapter
  → machine-readable result with distinct guest verdict and host status
  → optional raw A/V/replay evidence (only if independently useful)
```

An unknown or undocumented guest verdict convention blocks qualification of the “reports pass/fail” claim, but not a boot-only smoke probe. The source audit and minimal successful actual boot should precede broad CPU/OS work, as the project retrospective recommends for outside-code integrations.

## MVP Recommendation

1. Pin the stable libdragon source revision, toolchain, linker/build recipe, default IPL3 and the exact output fixture; complete the source, linked-library and asset rights audit before guest use.
2. Add one additive, named profile for the normal libdragon packaged-ROM loader path. Keep it limited to NTSC, cartridge, 4 MiB, no saves/accessories/Expansion Pak, no DSO/DFS dependency unless the chosen test requires it.
3. Select one rights-cleared, unmodified libdragon-built test ROM with a source-backed, deterministic pass/fail signal. Record its independent expected result before running it. The specific guest and signal remain open pending a pinned-tree audit.
4. Produce one bounded headless run with exact ROM/toolchain/profile/build identity; retain entry/progress, guest-time stop, guest verdict, host status and captured guest log as separate fields. Add one recognized guest-fail control, one guest-bound timeout control and one host/harness-error control.
5. Repeat the same guest with the same profile/input/bound and require equality for the claimed canonical observations. Do not require screenshot or audio playback for this first vertical slice.

**A single-ROM claim:** it proves only that the exact tested ROM bytes, produced by the recorded toolchain/build, reached the recognized result under the one named Tendies64 build/profile and bounds, with the listed observations matching their independent expectations. It does not prove that all libdragon binaries, C runtime APIs, CPU instructions, RSP/RDP/audio features, other regions/boot profiles, all games, or real hardware behave correctly. A boot or screenshot alone proves less still.

Defer broad libdragon test-suite coverage until individual ROM identities, result formats, generated binaries and rights are audited. If no upstream guest has a usable pass/fail signal, keep the boot probe explicitly smoke-tier and resolve the result protocol as a separate scoped decision rather than manufacturing a pass condition.

## Sources

- Owner roadmap and scope: `.planning/ROADMAP.md`, “Rolling Roadmap”; `.planning/AUTONOMY.md`, §§2 and 4.
- Current runner behavior: `runner/t64_real_fixture.c`; `runner/t64_real.c::run_real`; `runner/t64_supervisor.c::parse_args`; `docs/spec/boot-limits.md`; `docs/spec/result-protocol.md`, “Real guest results: t64.result v2”; `docs/spec/raw-capture.md`.
- v1.3 limits: `.planning/milestones/v1.3-MILESTONE-AUDIT.md`, W1.
- libdragon README, stable/preview and usage: [n64brew/libdragon README](https://github.com/n64brew/libdragon), sections “Getting started” and “Libdragon stable vs preview.”
- libdragon ROM build: [n64.mk at trunk](https://github.com/n64brew/libdragon/blob/trunk/n64.mk), `%.z64` rule; [n64tool at trunk](https://github.com/n64brew/libdragon/blob/trunk/tools/n64tool.c), usage and ROM assembly.
- libdragon debug output: [Debugging Support, API Reference](https://libdragon.dev/ref/group__debug.html), logging features; retrieved 2026-12-04.
- Toolchain/output caution: [libdragon build-toolchain.sh](https://github.com/DragonMinded/libdragon/blob/trunk/tools/build-toolchain.sh), pinned GCC/Newlib/Binutils inputs; [libdragon releases](https://github.com/DragonMinded/libdragon/releases), toolchain components and license label. These pages do not decide a generated ROM's complete rights.
- Prior art: [HailToDodongo/ares-64 README](https://github.com/HailToDodongo/ares-64), “Headless testing (`ares-test`)”; read-only, not run.

