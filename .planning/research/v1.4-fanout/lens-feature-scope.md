# Lens report: v1.4 feature scope and user-visible outcomes

**Date:** 2026-12-04  
**Lens:** Product/test contract for the libdragon ROM Runner  
**Mode:** Read-only research; no ROM was downloaded, built or run, and no project test was run.  
**Confidence:** MEDIUM overall. Repository behavior is source-reviewed but not executed in this lens; official upstream docs and prior art were checked by public web lookup. The exact test ROM, verdict convention, toolchain and output-rights closure remain unresolved.

## 1. Decision

Recommend a narrow **one-profile, one-ROM, one-result-protocol** milestone slice. Admit and run one pinned, rights-cleared libdragon-built ROM through the standard packaged-ROM/open-IPL3/compressed-ELF path on an additive NTSC cartridge/4 MiB profile. Require a source-backed guest completion and pass/fail signal; keep boot/progress/verdict, host status and optional A/V evidence distinct. Do not claim generic libdragon support from this one fixture.

The exact guest is **not yet selected**. A quick reading of the official docs established build and debug-log routes but did not establish a universal libdragon PASS/FAIL protocol or the rights of a generated ROM. The first phase planning step should audit one pinned stable tree, its test targets, linked members, embedded IPL3/assets and log/result format. If no test ROM has a stable result signal, run only a smoke-tier boot probe until a guest protocol is resolved.

## 2. Evidence ledger

| Label | Finding | Basis and confidence |
|-------|---------|----------------------|
| **Owner direction** | v1.4 is the near-term libdragon ROM Runner: a pinned, unmodified libdragon-built ROM should boot and report pass/fail headlessly; a new IPL3/ELF profile, CPU/OS gaps, toolchain route and binary-rights audit are expected. | `.planning/ROADMAP.md`, Rolling Roadmap. This is scope direction, not shipped behavior. |
| **Code observation** | Current real runner admits only byte-identified fixture rows and profiles represented in `t64_real_fixture.c`. Completion is qualified by fixture identity, pinned PC/opcode, loader/entry milestones, selected profile observations and a matching transcript. Only the original hello row is an unconditional pass-eligible row. | `runner/t64_real_fixture.c`, `runner/t64_real.c::run_real`. Read, not executed. |
| **Code observation** | Existing boot profile is a prepared warm path around an exact compatibility IPL3 payload and a flat executable image with a 1 MiB ceiling. It explicitly excludes normal libdragon ELF/C-runtime boot and general cartridge compatibility. | `docs/spec/boot-limits.md`. |
| **Code observation** | The real result contains guest outcomes (`pass`, `guest-fail`, `boot-fail`, `timeout`, `missing-fixture`) plus `harness-error`; stop kinds distinguish authored completion, guest-bound, unsupported execution, host and report errors. The supervisor independently validates the report/capture and classifies wall/process failures. The current schema still places host failure under `outcome=harness-error`. | `docs/spec/result-protocol.md`, “Real guest results: t64.result v2”; `runner/t64_supervisor.c`. |
| **Code observation** | The real runner already has optional raw A/V capture, separate video/audio streams and guest timing; the capture is local and rights-bearing output may not be committed/uploaded without review. | `docs/spec/raw-capture.md`. |
| **Official libdragon source fact** | Stable `n64.mk` creates `.z64` from a linked ELF, adds symbol data and may add DFS/MSYM payloads; it strips/compresses the ELF and calls `n64tool`, whose default IPL3 is libdragon's. | [n64.mk at trunk](https://github.com/n64brew/libdragon/blob/trunk/n64.mk); [n64tool at trunk](https://github.com/n64brew/libdragon/blob/trunk/tools/n64tool.c). Read-only, retrieved 2026-12-04. |
| **Official libdragon source fact** | Debugging Support offers optional emulator log transport and `stderr`/`debugf`; the page does not specify a universal pass/fail test protocol. | [Debugging Support, libdragon API Reference](https://libdragon.dev/ref/group__debug.html), generated 2026-09-14. Bounded to this docs page; exact selected test source remains unreviewed. |
| **Official source fact / rights limit** | libdragon README describes GCC/Newlib; `n64.mk` links `libdragon`, `libm`, and `libdragonsys`; the toolchain builder includes target libgcc/Newlib. The toolchain release page labels the GCC toolchain GPLv3. This does not alone decide the rights of the compiled output. | [libdragon README](https://github.com/n64brew/libdragon); [n64.mk](https://github.com/n64brew/libdragon/blob/trunk/n64.mk); [toolchain build script](https://github.com/DragonMinded/libdragon/blob/trunk/tools/build-toolchain.sh); [toolchain releases](https://github.com/DragonMinded/libdragon/releases). Exact binaries and archive members need audit. |
| **Prior art** | `ares-test` is already documented as a headless JS ROM testing CLI that needs no window, GPU or audio device; scripts can control emulated-time waits, input, screenshot/audio capture and ISViewer logging. | [HailToDodongo/ares-64 README](https://github.com/HailToDodongo/ares-64), “Headless testing (`ares-test`).” Read-only; not run, not upstream Ares. |
| **Inference** | v1.4's hard feature seam is normal libdragon boot/package/runtime plus an explicit guest verdict, not generic headless capability. The current warm path is not a drop-in admission path for the packaged ELF ROM. | Follows the code/source facts above; not yet validated with a ROM. |
| **Unknown** | Which stable libdragon revision/toolchain to pin; whether its own tests emit stable machine-readable verdicts; exact linked-code/IPL3/asset licenses; whether initial CI may build/run/upload the selected fixture; how large the real runtime/OS support cut is. | Needs exact pinned-tree and binary closure work. Do not promote guesses to feature requirements. |

## 3. Guest result versus host status versus A/V

These are separate evidence axes and should stay so in the user-facing result:

| Axis | Meaning | Example values/observations | Not equivalent to |
|------|---------|----------------------------|------------------|
| **Guest progress** | What the emulated guest demonstrably reached. | Boot milestone, application entry, guest tick, retired instructions, test-case count, output record. | `pass`; progress can end in a hang, exception or failed assertion. |
| **Guest verdict** | What the guest test established under its pinned contract. | `pass`, `fail`, `timeout` at the guest-time bound, `boot-fail`/unsupported, or no terminal verdict. | Host process exit code, screenshot existence, “no FAIL line seen,” or wall timeout. |
| **Host/harness status** | Whether the runner, verifier and host-side artifact handling completed correctly. | `ok`, input refusal, launch failure, wall backstop, signal/nonzero process exit, malformed report, capture/export error. | Guest fail or guest timeout. A host wall timeout must not satisfy a guest spin test. |
| **A/V evidence** | Raw output packets observed from the machine at guest ticks. | Optional video frames/audio packets with their own byte identity, metadata and tick ranges. | Test verdict, host presentation quality or hardware correctness. |

The existing v2 report already records guest ticks/milestones and has distinct guest-stop categories, but combines the host failure state into `outcome=harness-error`. A v1.4 surface should present a checked guest verdict only after valid guest evidence exists and retain host status as a separate dimension (or preserve an equivalent, documented mapping in a versioned result). A/V remains optional and separately identified. The project already distinguishes guest-tick timeout from the wall-clock backstop in `docs/spec/result-protocol.md`.

## 4. Narrow slice and acceptance boundary

Recommended sequence for phase planning:

1. **Choose one guest before implementation grows.** Inspect the pinned stable libdragon test tree and select one ROM whose source, build recipe, linked archive members, boot asset and result format can be audited. Use the ROM as input only; do not patch its test logic to manufacture a pass. If its test result is only text, freeze an adapter to the source-backed expected transcript before the first emulator run.
2. **Qualify the toolchain/package closure.** Pin the compiler/binutils/Newlib/GCC runtime, libdragon commit, `n64.mk` configuration, generated `.z64` hash, ELF/symbol sidecar identities and any DFS/MSYM inputs. Confirm the selected test's ROM is truly unmodified output. Rights-unclear output is not used in CI or published.
3. **Add one profile and loader path.** New profile identity for the standard libdragon IPL3 packaged ELF path; NTSC cartridge, 4 MiB, no optional accessories, 64DD, expansion memory or secondary assets unless the selected test proves they are required. Preserve every existing profile/result pin.
4. **Reach an actual test entry and terminal result.** Capture guest-time progress, a tested entry milestone and the test's explicit completion/result record. Add a known guest-failure input/control and an incomplete/spinning guest control to prove the verdict adapter discriminates them.
5. **Prove host failure is separate.** Exercise a host wall backstop or child/report fault independently; it must yield a host/harness status, not guest `timeout` or guest `fail`. The guest's `timeout` is only the configured guest bound.
6. **Bind evidence and repeat once.** The record identifies the exact profile, core/runner build, source revision, ROM and boot asset hashes, toolchain/build recipe, input digest and guest bound. Repeat the same run and compare only the machine-readable evidence claimed as deterministic. Leave raw A/V out unless the selected test needs it.

One ROM proves an exact guest completed its pinned checks under one exact software profile, source/build identity and bound. It can expose loader and a subset of CPU/OS needs. It does not establish broad libdragon compatibility, all code-generation/runtime behavior, other N64 profiles, general game compatibility, accurate hardware behavior, or real-time speed. A boot marker alone establishes boot/progress only; it does not establish pass.

## 5. Alternatives with tradeoffs

| Alternative | Pros | Cons | Recommendation |
|-------------|------|------|----------------|
| **One known libdragon test ROM, pinned adapter** | Small, testable end-to-end; genuine outside guest; outcome can be independently derived from source/contract. | Requires per-ROM rights audit and an existing stable verdict; coverage remains one guest. | **Choose this for qualification if a suitable test is found.** |
| **Minimal authored libdragon hello ROM** | Cheapest actual ELF/IPL3/C runtime boot probe; easiest rights and expected-log control. | The guest is not an independent CPU/runtime test; boot or greeting is not pass/fail test evidence. | Use as the first preflight/control, not as the full v1.4 pass/fail claim. |
| **Build/run libdragon's whole test collection** | Potentially broad third-party expectations; demonstrates more suite integration. | Test target semantics, fixture rights, generated ROM membership, output conventions and CPU/OS prerequisites are not established by the public docs reviewed; can exceed scope quickly. | Defer until inventory and one-ROM protocol work. |
| **Generic arbitrary ROM runner with user-defined rules** | Most flexible for local developers. | No standard guest verdict; arbitrary content and parser config enlarge rights/security/evidence surface; hard to qualify now. | Defer. Accepting arbitrary ROMs must not imply they are supported or passed. |
| **Screenshot/audio-driven pass/fail** | Useful for visual/audio integration and familiar from prior art. | Requires separate deterministic expected media, renderer/output criteria and rights; misses nonvisual test semantics; raw A/V hashes are not hardware truth. | Keep as optional future test adapter, never the default verdict. |

## 6. What could change the recommendation

- A pinned official test demonstrates a stable pass/fail/result format and a fully audited redistributable build closure; this would remove the main uncertainty and let the phase select it.
- A minimal boot ROM refuses before the first app milestone due a specific core/OS capability gap; use the observed refusal ledger to choose a bounded fix, not a speculative broad runtime rewrite.
- The only available test ROM embeds rights-unclear code/assets or has no trustworthy completion signal; preserve a boot-only smoke and defer the pass/fail feature until a suitable guest exists.
- If future use requires arbitrary local ROMs, design a separate local-run mode with explicit input-consent, safe parser bounds and an “unqualified observation” result; do not call it a test pass by default.

## 7. Open questions for planning

1. Which current stable libdragon commit and toolchain should be pinned, and is the normal build available on the project's supported hosts without a paid service or new heavy dependency?
2. Which individual test/source target creates the smallest representative ROM, and what is its exact guest result protocol?
3. What exact archive/object/asset closure is linked into that generated ROM, including IPL3 and libgcc/Newlib pieces, and what may be used in local tests, public CI and uploaded artifacts?
4. Does the selected `n64.mk` output require an external `.elf`, `.sym`, `.dfs` or overlay-description file at runtime, or is the `.z64` self-contained for the chosen case?
5. Which first refusal from app-entry execution is a true requirement for the selected test, and which should remain an explicit unsupported result?
6. Should the result record add a separate `host_status` field in a new schema or retain the existing closed `harness-error` mapping while making the distinction explicit in CLI output? Resolve before freezing result parsing, not with an ABI break.

