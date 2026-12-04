# Architecture Patterns: v1.4 libdragon ROM Runner

**Domain:** Deterministic N64 machine core with a headless guest runner  
**Researched:** 2026-12-04  
**Confidence:** MEDIUM. Official source files are pinned and cross-checked, but the candidate ROM has not been built or executed.

## Evidence labels

- **Owner decision:** Tendies64 policy and roadmap, especially `.planning/PROJECT.md`, `.planning/AUTONOMY.md`, and `.planning/ROADMAP.md`.
- **Official source fact:** `n64brew/libdragon` at the current official `trunk` pin `98154dafd5ac50e74ee09a5de1035d24a53f54f0`, or the official libdragon Doxygen stable API pages generated 2026-09-14 by Doxygen 1.9.8.
- **Code observation:** Existing Tendies64 source/specification read locally; it describes current code, not future behavior.
- **Inference:** Consequence derived from the cited facts.
- **Recommendation:** Proposed v1.4 architecture, not an owner commitment.

## Recommended Architecture

Keep the existing separate supervisor and deterministic core, and add a distinct profile for the standard libdragon ROM path. The host admits an exact, rights-cleared, hash-pinned ROM byte span. The machine boots from the profile's documented reset state and executes the pinned official IPL3 against cartridge bytes, including its ELF search/load/decompression behavior. Guest CPU execution then enters the linked libdragon startup, constructors, and authored `main`. Guest debug output travels through the existing ISViewer observation path. A runner reports only bounded observations; an independent supervisor verifies identities, completion, output and outcome before writing canonical JSON.

```mermaid
flowchart LR
  A[Pinned libdragon source and toolchain] --> B[Authored test source]
  B --> C[Standard n64.mk ROM plus build manifest]
  C --> D[Host fixture reader and digest/rights gate]
  D --> E[Runner process: profile and raw ROM bytes]
  E --> F[Deterministic core: reset, CPU, memory and devices]
  F --> G[Guest IPL3: ROM search, ELF load and entry]
  G --> H[libdragon startup and authored main]
  H --> I[debugf / stderr to emulated ISViewer]
  I --> J[Bounded runner report and captured bytes]
  F --> J
  J --> K[Independent supervisor and canonical result]
```

**Why this route:** At the pinned source, `n64.mk` targets `mips64-elf`, passes `-march=vr4300 -mtune=vr4300 -mabi=o64`, and by default compresses a linked ELF before `n64tool` assembles the cartridge image. The boot README says the standard IPL3 searches for an ELF, loads its `PT_LOAD` segments, supports compressed ELF, and is embedded by default. `entrypoint.S` is the first application code after IPL3: it initializes GP and COP0 Status, copies boot flags, calls global constructors, then `main(0, 0)`; a returning `main` enters `_abort`'s self-loop. These are behaviors a standard libdragon-built ROM should exercise, rather than behaviors a host-side ELF extractor can stand in for. [Pinned `n64.mk`, ROM rules](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/n64.mk#L13), [pinned `boot/README.md`, “Default boot code” and ELF format](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/boot/README.md#L101), [pinned `src/entrypoint.S`, startup and return path](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/src/entrypoint.S#L18).

The v1.3 pin is still the official `n64brew/libdragon` `trunk` head observed during this research. The repository's README distinguishes stable `trunk` from preview work. Pin the chosen source and toolchain anyway; do not silently follow moving `trunk` in a build. [Official libdragon README at the pin](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/README.md).

**Current Tendies64 code observation:** `runner/t64_real.c` already hashes a bounded fixture, requires a registered exact fixture/profile identity, verifies the pinned IPL3 payload, admits the ROM through `t64_machine_admit_rom`, advances in bounded guest-time slices, and captures guest-visible observations. `runner/t64_supervisor.c` independently validates the runner report and classifies six closed outcomes. However, `runner/t64_real_fixture.c` only registers exact existing fixtures, the runner caps fixture bytes at 1 MiB, the accepted profile is the prepared warm-entry path, and completion currently keys on the authored hello fixture's `BREAK`. The real result schema v2 has closed milestone kinds for `ipl3-entry`, `loader-dma`, `hello-entry`, and `hello-completion`; it already distinguishes `authored-completion`, `guest-bound`, and `unsupported-execution`, but does not describe the standard libdragon ELF startup route. See [`runner/t64_real.c`](../../../runner/t64_real.c), [`runner/t64_real_fixture.c`](../../../runner/t64_real_fixture.c), [`docs/spec/result-protocol.md`](../../../docs/spec/result-protocol.md), and [`core/include/tendies64/t64_machine.h`](../../../core/include/tendies64/t64_machine.h).

### Component Boundaries

| Component | Responsibility | Communicates with |
|-----------|---------------|-------------------|
| Build/rights manifest | Pin libdragon revision, compiler/tool versions and hashes, build command/options, authored source revision, linked object inventory, ROM digest, and per-artifact rights/provenance. Keep generated ROMs out of source control unless a separate rights decision permits them. | Build system, fixture registry, supervisor |
| Host fixture reader | Read a bounded regular file; normalize only the documented ROM byte order; verify whole-ROM digest, profile, and manifest before launch; pass stable bytes, never a path, to the machine facade. | Supervisor, runner, core admission API |
| Runner process | Select the exact profile; construct/admit the core; advance only by guest ticks; collect trace milestones and ISViewer bytes; enforce output and guest-time bounds; publish a bounded report. | Core facade, runner-private report and capture files |
| Deterministic core | Own reset state, guest time, CPU/COP0/COP1 semantics, ROM bus reads, IPL3-visible devices and state; expose meaningful retirement, exception, unsupported-execution, loader and output boundaries. No host filesystem or wall clock. | Runner through `t64_machine` facade |
| Guest boot/startup | Execute pinned libdragon IPL3 from the admitted ROM, load its ELF as guest-visible work, then execute linked startup/constructors and test `main`. | Core CPU and machine-visible devices |
| Output observation | Route the guest's fixed debug transcript over the emulated ISViewer path; retain exact attempted and captured byte counts and a digest. | Core ISViewer, runner, supervisor |
| Independent supervisor | Revalidate runner report, captured output, fixture/build/profile identities, bounds, and outcome precedence; emit one canonical versioned result. Never trust the runner's PASS by itself. | Runner artifacts, result consumers |

### Data and Ownership Flow

1. Build a minimal test application from authored source with the pinned official libdragon/toolchain route. Use normal `n64.mk` output unchanged; record the linked inventory and rights audit. The guest should emit one fixed pass/fail transcript through libdragon debug logging and then stop at an explicit build-bound completion point. Do not patch the ROM after build.
2. The host hashes and verifies the complete ROM and manifest. The core receives bytes via its existing admission facade; it receives no filename, host clock, native file handle, or renderer.
3. The new profile starts at a clearly named cold/open-IPL3 machine state and executes guest IPL3. It must not have the host extract the ELF, prepopulate guest memory with load segments, skip constructors, or jump directly to `main`.
4. The runner advances deterministic guest time under a bound and records the first refusal with guest tick, PC/EPC, opcode/device request, and last trusted retirement. An unsupported operation or exception cannot count as progress to PASS.
5. The runner stops on a uniquely pinned guest completion boundary, guest-time bound, unsupported execution, guest exception, or host/report fault. A fixed transcript match plus the exact completion boundary is required for PASS; a generic loop or nonempty output is insufficient.
6. The supervisor verifies a canonical result against the fixture/build/profile pin, report grammar, transcript, completion observation, and bounded byte/tick counts. Host wall timeout remains a harness error; guest tick exhaustion remains timeout.

The existing `t64.result` v2 already separates guest outcome from process/report errors and supports explicit unsupported execution. Its fixed hello milestone vocabulary is too narrow for the standard ELF route. Recommendation: add a new result schema version for the new milestone vocabulary (or a formally compatible extension with profile-qualified milestone names), preserving v1/v2 meanings and strict unknown-field refusal. Do not repurpose `hello-entry` to mean libdragon `main`. Do not change the frozen public C ABI merely to add a runner-private result field; profile descriptor/state identity changes belong to the new profile, while the result protocol has its own versioning.

### CPU and OS Scope

**Official source facts:** libdragon startup runs global constructors before `main`. The pinned source defines `__init_cop1` and `__init_interrupts` as constructors; these may be pulled into the actual linked image depending on object reachability and constructor retention. The former accesses COP1 control state; the latter touches MI interrupt masks and COP0 Status. The official interrupt API documents pre-`main` interrupt initialization, and its exception API exposes EPC and register state. The compiler target is VR4300 O64. The `debugf`/stderr route is the documented emulator logging path; pinned `debug.c` implements the emulated logging feature through ISViewer. Sources: [pinned `src/n64sys.c`, `__init_cop1`](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/src/n64sys.c#L260), [pinned `src/interrupt.c`, `__init_interrupts`](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/src/interrupt.c#L702), [official libdragon Interrupt Controller API, “Detailed Description”](https://libdragon.dev/ref/group__interrupt.html), [official Exception Handler API](https://libdragon.dev/ref/group__exceptions.html), [official Debugging Support API, “Logging”](https://libdragon.dev/ref/group__debug.html).

**Recommendation:** Do not implement “the libdragon OS” as a milestone. First inspect the actual candidate ROM's ELF symbols, linker map, constructor list, disassembly, and first execution trace. Treat startup's COP0/O64 and every retained constructor as candidates; add CPU or MI/PI/interrupt behavior only when the pinned image reaches it and the existing core refuses or produces a demonstrable mismatch. Build the first guest to avoid threads, timer APIs, floating-point arithmetic, filesystem access, video/audio, controllers, saves, and exception recovery. These features do not follow from “libdragon-built”; add them only when the selected guest uses them. The API pages are the official stable docs snapshot generated 2026-09-14 by Doxygen 1.9.8; for v1.4, the pinned source at October 2026 is the implementation authority where source and docs differ.

### Observable Acceptance Boundaries

| Boundary | Observable evidence | PASS implication |
|----------|---------------------|-----------------|
| Fixture accepted | Manifest ID, whole-ROM digest/size, profile digest, pinned IPL3 source and embedded bytes all match. | Necessary, never sufficient. A digest is identity evidence, not rights clearance. |
| IPL3 starts | First CPU entry matches the profile's cold-boot contract; trace contains deterministic boot-state observations. | Necessary, not proof that the ROM's application ran. |
| ELF load/handoff | Guest-visible IPL3 ROM reads and memory writes are observed; loader reaches the pinned ELF entry with exact profile-bound load information. | Necessary for a standard route; a host shortcut fails this boundary. |
| Application startup | Expected constructors/entrypoint and `main` are reached, with no unsupported instruction or exception before them. | Necessary, not compatibility evidence for other applications. |
| Guest output | Exact bounded ISViewer byte transcript (including final LF policy) and digest match the registered fixture. | Part of the positive match, not enough alone. |
| Authored completion | Unique completion address/instruction is bound to the exact build and reached after the expected transcript. | Together with exact fixture/build identity and output establishes only this guest test PASS. |
| Failure/bounds | First refusal/exception, output overflow, guest tick exhaustion, process failure, and wall backstop have separate closed classifications. | No unresolved stop may be promoted to PASS. |
| Canonical result | Independent supervisor accepts the closed versioned report; consumers reject unknown fields or schema versions. | Machine-readable evidence for this exact fixture/profile/build only. |

An unmodified libdragon-built software test passing does **not** establish N64 hardware accuracy, silicon equivalence, broad libdragon compatibility, commercial-game compatibility, or compatibility with another IPL3/CIC/region/expansion/peripheral profile. It demonstrates only that the exact pinned test executed and met its exact registered oracle under the exact Tendies64 build/profile.

## Patterns to Follow

### Pattern 1: Whole-ROM guest boot, not host preloading

**What:** Admit immutable full ROM bytes and let guest IPL3 find/load its embedded ELF through modeled machine devices. `n64.mk`'s default ROM is ELF-based and level-1 compressed; the separate `ipl3_compat` route is explicitly for flat images.  
**When:** The goal is to qualify a standard libdragon-built cartridge ROM and its startup, not just code after a warm handoff.  
**Why:** Host extraction would skip the very IPL3, ROM accesses, loader, decompression and handoff the milestone claims. It would produce a useful CPU smoke test but a false boot claim.

### Pattern 2: Build-bound completion and exact oracle

**What:** Use a tiny authored guest that emits a fixed transcript and reaches a unique completion loop/address in its unchanged build. Bind that completion point to the ROM digest plus linker map/symbol artifact. Require exact output and that completion, and keep guest bound / exception / unsupported / host error outcomes distinct.  
**When:** The guest has no hardware exit instruction and the runner needs bounded unattended results.  
**Why:** Standard libdragon startup loops forever if `main` returns; “it stopped moving” is not a reliable success condition. The guest's explicit contract provides a positive, reproducible completion without modifying the image.

### Pattern 3: Exact-first refusal expansion

**What:** Run the actual build early, stop at its first unsupported execution/device action, log exact PC/opcode or register access, and extend only the narrow semantic gap needed to proceed. Keep the core's refusals non-mutating and deterministically observable.  
**When:** A guest crosses new startup/OS semantics, while preserving a small verified profile.  
**Why:** Compiler/linker behavior, constructor retention, and formatted-output helpers can differ from source-level expectations. A speculative general OS implementation adds scope without evidence.

### Pattern 4: Rights and provenance are build inputs

**What:** Pin the libdragon source revision and toolchain, hash downloaded source/archive contents and produced executables, inventory all linked objects/assets, and review each license/permission before public use or CI. Keep generated ROMs out of commits and public artifacts unless rights are documented.  
**When:** Reproducing third-party-built guest code or distributing test outputs.  
**Why:** The owner policy treats ROMs, firmware and linked inputs as rights-bearing; a hash identifies bytes but says nothing about permission. The repo pin and package version are not a per-object rights audit.

## Anti-Patterns to Avoid

### Anti-Pattern 1: Host-side ELF loader called “boot”

**What:** Extract the ELF from the ROM on the host, copy its segments into RDRAM, and start at its entry point.  
**Why bad:** It bypasses the pinned IPL3 and its cartridge search, compressed ELF path, DMA/ROM observations and boot handoff.  
**Instead:** Execute the whole standard ROM from the new cold-start profile; use a separately named warm CPU profile only if that narrower evidence is useful.

### Anti-Pattern 2: Making a generic hang mean PASS

**What:** Treat any spin, repeated PC or nonempty log as successful completion.  
**Why bad:** Startup faults and accidental loops look like success, and a partial or stale output can mask them.  
**Instead:** Exact build identity, transcript, required milestones and a unique build-bound completion observation must agree; retain the guest-time cap.

### Anti-Pattern 3: Turning “libdragon support” into a broad promise

**What:** Generalize from one software test to all libdragon software, or infer hardware accuracy from agreement with the emulator itself.  
**Why bad:** APIs reach very different CPU/device paths, while this single guest exercises only its linked and executed dependencies.  
**Instead:** Publish support against the exact machine/boot/region/ROM/build profile and evidence tier; name the one test and its limits.

## Scaling and Growth

| Concern | First ROM | 10 pinned authored ROMs | 1,000 ROMs |
|---------|-----------|-------------------------|------------|
| Admission | One exact digest and rights manifest. | Closed registry plus per-fixture source/build/output contract. | Indexed manifests with schema validation and separated local/public rights lanes; do not accept arbitrary ROMs. |
| Runtime | One isolated runner, guest-tick bound, output cap and independent supervisor. | Parallel only after per-run isolation, resource limits and deterministic artifact naming are shown. | Shard workloads by exact profile; preserve byte-identical canonical records independent of scheduling. |
| Semantic scope | Add only executed, independently observed CPU/device requirements. | Reuse existing semantics; split tests by profile when startup/machine assumptions differ. | Avoid merging unlike boot/expansion/peripheral profiles into a broad boolean “supported” flag. |
| Evidence | Fixture-specific positive oracle and exact report. | Per-fixture results and explicit exclusions. | Aggregate counts never replace per-fixture identities or qualification tiers. |

## Sources

- Official `n64brew/libdragon` pinned source, current `trunk` snapshot: [`README.md`](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/README.md), [`n64.mk`](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/n64.mk), [`boot/README.md`](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/boot/README.md), [`src/entrypoint.S`](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/src/entrypoint.S), [`src/n64sys.c`](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/src/n64sys.c), [`src/interrupt.c`](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/src/interrupt.c), [`src/debug.c`](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/src/debug.c), [`tools/build-toolchain.sh`](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/tools/build-toolchain.sh). Source paths and revision are primary-source citations; quoted version is the pinned repository SHA, not a claim that all dependent package releases are current.
- Official libdragon stable API pages: [Debugging Support, “Logging”](https://libdragon.dev/ref/group__debug.html), [Interrupt Controller, “Detailed Description”](https://libdragon.dev/ref/group__interrupt.html), [Exception Handler](https://libdragon.dev/ref/group__exceptions.html). These pages identify themselves as generated 2026-09-14 with Doxygen 1.9.8 and are treated as a documentation snapshot, not newer than the October pinned source.
- Tendies64 source seams read: `runner/t64_real.c`, `runner/t64_real_fixture.c`, `runner/t64_real_result.c`, `runner/t64_supervisor.c`, `core/include/tendies64/t64_machine.h`, `docs/spec/result-protocol.md`, `docs/spec/boot-limits.md`, and project-owned v1.3 audit/retrospective/research artifacts. These establish current project behavior and owner decisions, not hardware behavior.
