# v1.4 Guest Runner Contract Research

**Lens:** Guest execution, core/host seam, CPU/OS prerequisites, bounded pass/fail reporting  
**Researched:** 2026-12-04  
**Confidence:** MEDIUM for libdragon source facts and existing Tendies64 seams; LOW for unbuilt/unexecuted ROM behavior and exact minimum CPU/OS scope.

## Recommendation

Implement v1.4 as a new **standard libdragon IPL3 + ELF guest boot profile** that consumes one exact, pinned, unmodified output of the official libdragon `n64.mk` build. Keep the existing host/runner/core/supervisor split. A guest-aware boot profile must run the real guest-visible IPL3/ROM/ELF path and test `main`, not have the host extract and preload ELF segments. Begin with a deliberately small authored C guest that calls libdragon's emulator logging path to emit a fixed transcript, then reaches an explicit build-bound completion loop. Classify only an exact fixture/build/profile, exact output and completion observation as PASS.

This preserves a useful, concrete claim: one named software guest ran through this exact boot route. It avoids implying that the result qualifies the whole libdragon API or hardware fidelity. It also exercises the default compressed ELF path that `n64.mk` selects unless the build overrides `N64_ROM_ELFCOMPRESS`.

## Evidence and Boundaries

### Owner decisions

- Tendies64 has one canonical deterministic machine separated from host clocks, files, physical-input mapping, presentation and durable storage; output channels and guest time remain distinct. CPU, RSP, RDP, VI, audio, boot and peripheral behavior must be observable at meaningful boundaries. See `AGENTS.md` and `.planning/PROJECT.md`.
- The first profile is a delivery slice, not a permanent compatibility ceiling. Every support statement names exact machine/region/boot/expansion/peripheral assumptions and evidence tier. ROMs, IPL3 and linked guest artifacts require explicit provenance and rights review; a hash proves identity only. See `AGENTS.md` and `.planning/AUTONOMY.md`.
- The v1.4 roadmap target is a pinned unmodified libdragon-built ROM that boots and reports pass/fail headlessly; it explicitly includes a new IPL3/ELF admission profile, CPU/OS gap investigation, toolchain/binary-rights audit and performance work only if measured. Release/tag remains gated on the unresolved D6 decision. See `.planning/ROADMAP.md`.
- v1.3 only executes selected unmodified libdragon RSP microcode from an authored guest; this is not evidence that libdragon software runs. The prior microcode work's source pin is `n64brew/libdragon` commit `98154dafd5ac50e74ee09a5de1035d24a53f54f0`. See `.planning/milestones/v1.3-MILESTONE-AUDIT.md` and `.planning/research/v1.3-fanout/SYNTHESIS.md`.

### Official libdragon facts

The project reads the official stable `n64brew/libdragon` `trunk` source at SHA `98154dafd5ac50e74ee09a5de1035d24a53f54f0`. At research time that revision is the repository's current `trunk` head. Pin it rather than depending on moving branch state. [Official libdragon README, pinned source](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/README.md).

The official build rules select target `mips64-elf`; compile C/C++ with VR4300 O64 flags and GCC's GNU C17/C++17 modes; link `-ldragon -lm -ldragonsys`; and default to compression level 1 for the linked ELF before `n64tool` creates the `.z64`. Those are build defaults at this source pin, not observed outputs of a test build. [Pinned `n64.mk`, compiler flags and `.z64` rule](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/n64.mk#L13).

The official boot README says the standard IPL3 scans for an ELF, loads ELF `PT_LOAD` segments into RDRAM, supports compressed ELF, and then calls the entry point. It calls out a reserved final 64 KiB of RDRAM and boot flags in SP DMEM. The standard IPL3 is embedded by default; `ipl3_compat` is a separate flat-image route. [Pinned `boot/README.md`, standard boot and ELF layout](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/boot/README.md#L101).

The official entrypoint sets GP and COP0 Status (including CU1, FR, KX, SX, UX), reads boot flags from SP DMEM, installs the assert callback, invokes global constructors, calls `main(0, 0)`, and loops at `_abort` if `main` returns. Source itself is the strongest reference for this implementation detail. [Pinned `src/entrypoint.S`, `_start` and `_abort`](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/src/entrypoint.S#L18).

Two official library files define constructor functions: `__init_cop1` accesses COP1 FCR31; `__init_interrupts` clears/masks MI interrupt sources and modifies COP0 Status. Presence in source does **not** prove either function survives linker garbage collection into the selected test ROM. Inspect the exact build's map, symbols, constructor list, and disassembly before assigning required CPU/device semantics. [Pinned `src/n64sys.c`, `__init_cop1`](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/src/n64sys.c#L260), [pinned `src/interrupt.c`, `__init_interrupts`](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/src/interrupt.c#L702).

For the guest's observable output, libdragon's official Debugging Support API states that logging can go through the emulator feature and that logging writes to `stderr` (for example with `debugf`). The pinned `src/debug.c` maps emulator logging to ISViewer. Its stable API docs identify themselves as generated 2026-09-14 by Doxygen 1.9.8, so use the October source pin where details differ. [Debugging Support API, “Logging”](https://libdragon.dev/ref/group__debug.html), [pinned `src/debug.c`](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/src/debug.c).

The toolchain script at the pin lists Binutils 2.45, GCC 16.2.0 and Newlib 4.4.0.20231231 and builds `mips64-elf`. This is source-level provenance; it does not alone establish rights to redistribute every resulting executable or transitive linked object. [Pinned `tools/build-toolchain.sh`](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/tools/build-toolchain.sh#L48).

### Existing Tendies64 seams

**Code observations:**

- `core/include/tendies64/t64_machine.h` exposes profile lookup/hash/create, raw-byte ROM admission, bounded machine advance, snapshots and observation APIs. The header says the core does not call back into the host during execution; allocation is host-owned. ABI is 1.1.
- `runner/t64_real.c` is the current real-guest driver. It reads/validates a fixture, requires its digest to map to a registered row/profile, verifies the pinned IPL3 payload, creates/admit the machine, advances under guest ticks and captures trace/output. Current max fixture size is 1 MiB, current fixture route is warm open-IPL3 and the hello completion contract is linked to `BREAK` at the authored completion PC.
- `runner/t64_real_fixture.c` is an exact fixture allow-list: unknown bytes are refused before guest launch. It holds exact whole-ROM digest/size, profile digest/ID, tick cap, completion PC and expected transcript digest/length.
- `runner/t64_supervisor.c`, `runner/t64_real_result.c`, and `docs/spec/result-protocol.md` already establish separate runner and supervisor, canonical machine-readable results, closed outcome/detail enumerations, a guest-time bound distinct from wall-clock backstop, and explicit `unsupported-execution`. Result v2 has milestone names tailored to the current IPL3-loader-hello fixture, not generic libdragon startup.
- `docs/spec/boot-limits.md` and the current boot profile document a prepared warm entry and exact narrow execution contract, not standard libdragon ELF boot or a qualified cold reset path.

**Inference:** Most of the result/report, fixture identity, process isolation, capture, hashing and deterministic core/host separation can be reused. The boot route, exact fixture and completion/milestone vocabulary cannot be presented as if already covered. New profile descriptor, reset/boot policy, ROM asset identity and state serialization are needed if guest execution state changes. Keep public ABI 1.x frozen unless the actual API requires a separately justified change; a profile and a result schema are independent version boundaries.

## Core/Host Contract

| Concern | Host / supervisor | Deterministic core / guest |
|---------|-------------------|---------------------------|
| Build files and ROM path | Reads a regular file, checks size and exact whole-ROM digest, confirms manifest/rights/build identity. No guest-visible path. | Receives immutable ROM byte span only. No host filesystem, host wall clock, stdout, UI or native process access. |
| Boot | Chooses the exact registered cold profile and asks the core to admit bytes. It does not pre-extract ELF or set entrypoint registers. | Starts from the documented profile reset; CPU executes the pinned guest IPL3 and performs guest-visible reads, writes, decompression and handoff. |
| Time | Supplies deterministic tick bounds/slice limits; wall backstop is separate diagnostic/host failure. | Machine tick and device scheduling advance by documented rules; behavior cannot read host time. |
| CPU/OS gap | Reports exact first refusal/exception and its bound identity. It does not “fix” output in the runner. | Implements only semantics the exact guest reaches; exception/unsupported state is observable before mutation or trap according to the core contract. |
| Output | Captures byte stream, count, cap, digest and report using bounded host resources; supervisor verifies all. | Guest produces output through libdragon debug/ISViewer path; core models it as a guest-visible device channel. |
| PASS | Verifies exact source/build/profile/ROM and transcript plus build-bound completion observation. | Guest reaches the explicit completion boundary after emitting the expected final transcript. |

### Boot and handoff recommendation

The standard `n64.mk` route is the right first target because the milestone says a libdragon-built ROM boots and because the official build defaults to the standard IPL3 with compressed ELF. Keep the complete ROM as the machine's cartridge bytes; the core's new profile should bind the IPL3 source/full-byte identity, embedded payload identity, boot policy, ROM size class, region/timing assumptions and state format. Advance the actual IPL3 CPU path. Do not reimplement the ELF loader on the host and call that an IPL3 boot. If early evidence shows this is too large, a warm-entry CPU guest may be a useful interim experiment, but label it separately and do not count it as v1.4 boot acceptance.

Existing `t64_machine_admit_rom` accepts bytes rather than paths, matching the owner boundary. The current API can remain unchanged if the new profile describes the exact ROM boot contract and the generic API already accepts its length; inspect the profile/size constraints first. Current runner's 1 MiB fixture ceiling and existing profile ROM limits may need a deliberate new bound; the actual standard ROM size is unknown until the authorized build occurs. Avoid raising every general limit preemptively.

### Candidate guest and completion contract

Use an authored, unmodified guest source with the smallest ordinary libdragon setup that reaches `main` and writes one fixed byte string over `debugf`/stderr with `DEBUG_FEATURE_LOG_EMU`. Include a distinct final pass/fail token only after the test's own assertions complete. End at a named self-loop (or equivalent explicit terminal instruction sequence) in the linked image; bind its address/opcode from the exact unstripped build map/symbol data to the fixture manifest and whole ROM digest.

Runner PASS conditions:

1. The supervisor accepted the exact ROM, build, profile and IPL3 identities and their rights/provenance manifest.
2. The core reports actual cold IPL3 entry; core-observed loader activity reaches the linked ELF entrypoint and required libdragon startup/main boundary.
3. No guest exception, unsupported instruction/device action, output overflow, unexpected early stop, or report/host error occurred.
4. The captured byte sequence and digest exactly equal the fixture's transcript, including exact newline and encoding policy.
5. The machine reaches the exact completion PC/opcode bound to this built ROM after the transcript. A generic self-loop or returning to libdragon `_abort` alone is not a pass.
6. The stop occurs before the fixed guest-tick bound; the report passes independent supervisor validation.

If the host must stop on output rather than a code location, the test's final token can be the completion contract only if no expected guest work follows it and that fact is bound to the authored source/build. A machine-readable `pass` still means this fixture-specific guest contract passed. It never means hardware-accurate or broadly compatible.

## CPU/OS Gaps: What to Include, What to Defer

| Requirement | Initial status | Decision rule |
|-------------|----------------|---------------|
| Standard cold reset, SP DMEM boot flags, CPU entry into libdragon IPL3 | Required by goal; not established by current warm profile | Build the new profile and verify exact source-defined startup assumptions against core reset/boot state. The first run's first PC/state trace decides concrete deltas. |
| VR4300 O64 execution and standard C startup | Likely needed; build-generated instructions are not yet inspected | Inspect ELF entry and actual retired instruction sequence. Add each reached CPU operation with precise results and trace coverage. |
| COP0 Status and related startup state | Required in the official entrypoint (`mtc0` status with CU1/FR/KX/SX/UX), but current profile behavior still needs match checking | Trace instruction and resulting state; implement only profile-relevant status semantics. Do not infer complete CP0/MMU compatibility. |
| COP1 FCR31 access | Candidate only: official source has a constructor accessing it | Check whether `__init_cop1` is in this guest's linked constructor list; if so, model exact FCR31 operations. If absent, defer. Do not implement floating-point arithmetic only because CU1 is enabled. |
| MI/COP0 interrupt init | Candidate only: official source has a constructor that clears MI masks and sets status bits | Verify linked constructor and exact operations. Model only required MI register semantics and deterministic interrupt state; timer/interrupt service paths are separate conditional requirements. |
| Constructors and Newlib/libgcc helpers | Candidate and likely actual dependencies, not known before link | Inspect link map and disassembly; file first missing instruction or symbol. Prefer keep test simple and execute actual linked startup. Avoid host stubs that fabricate constructors' side effects. |
| Debug `stderr` / ISViewer | Required if using recommended oracle | Test the official init/log call path through the existing ISViewer model; pin output bytes and overflow behavior. |
| Threads, mutexes, task scheduler | Not needed by the proposed one-thread fixture | Defer. Add only when a selected pinned guest creates threads and a named test requires deterministic scheduling semantics. |
| Timers, callback interrupts, exception recovery | Not needed for minimal log-and-complete test unless constructors/library actually reach them | Defer. A guest exception is a machine-readable failure/refusal, not a reason to emulate recovery. |
| RDP/VI/video, AI/audio, Joybus/controllers, save devices, filesystem | Not needed for the proposed test | Defer; they are separate guest API capabilities and peripheral/device profiles. |

The official API pages describe interrupts as initialized before `main`, exception handlers as receiving hardware exception details, and debug logs as an emulator logging path. They provide API intent, not proof that every routine is linked or that Tendies64 currently implements the relevant access correctly. [Interrupt Controller API, “Detailed Description”](https://libdragon.dev/ref/group__interrupt.html), [Exception Handler API](https://libdragon.dev/ref/group__exceptions.html), [Debugging Support API, “Logging”](https://libdragon.dev/ref/group__debug.html).

## Alternatives and Tradeoffs

| Approach | Tradeoff | Recommendation |
|----------|----------|----------------|
| Execute standard ROM IPL3 and compressed ELF path | More CPU/device/startup work; the milestone tests what it claims, including the default boot route. | **Choose this.** It is the only compared route that establishes standard libdragon IPL3+ELF boot. Start with one small guest and actual trace. |
| Host parses/extracts ELF and seeds RDRAM / jumps to ELF entry | Simpler first execution; bypasses IPL3, ROM reads, loader, decompression, DMEM boot flags and handoff. | Do not call this ROM boot. Use only as a separately named CPU smoke if needed for diagnosis. |
| Build `ipl3_compat` flat output | Could reuse the existing flat-image loader and reduce new boot scope; it tests a different build/startup path from standard `n64.mk`. | Not the v1.4 acceptance path. Preserve as a separately labeled legacy profile only if it has independent value. |
| Disable ELF compression for first ROM | Removes compressed ELF path while staying in the standard linker/ELF route; changes default n64.mk coverage. | Keep level-1 compression for the candidate. If decompression alone blocks early bring-up, create a temporary diagnostic build but keep it out of acceptance. |
| Use output marker as only completion signal | Minimal integration; marker could be partial/stale or emitted before guest completion. | Require exact output plus explicit, build-bound completion or formally make the last marker itself the guest's terminal assertion. Never accept arbitrary output/spins. |

## Build and Evidence Order

1. **Close the artifact route first.** Use the pinned `n64brew/libdragon` source and exact build script; inventory and hash all archives, executables, libraries, assets and transitive linked objects. Record each license/permission and public-CI decision. Do not fetch/execute a protected ROM or binary. Current source `tools/build-toolchain.sh` names Binutils 2.45, GCC 16.2.0 and Newlib 4.4.0.20231231. Each external source/archive and generated tool needs its own provenance/license record.
2. **Build a tiny authored guest early in the first v1.4 phase.** Keep the source in the project and generated ROM in task/project build output, not a tracked binary. Record the source commit, build flags, tool hashes, linker map/symbols, complete ROM size/digest, embedded IPL3 source/hash, and rights inventory. This resolves the current 1 MiB-ceiling/ROM-shape uncertainty.
3. **Derive the executed requirements from the exact artifact.** Examine ELF/load flags and compression marker, linked symbol/constructor list, startup disassembly, `main`, debug path and completion address. Compare against existing core profile/reset/CPU/device behavior. Do not speculate from a high-level library API alone.
4. **Register a new exact fixture and profile.** Bind whole ROM digest/size, exact source revision/build identity, IPL3 asset/payload digest, profile digest, expected output digest/length, guest tick cap and terminal PC/opcode. New boot/state semantics use a new profile descriptor/version rather than changing prior identity. Keep raw bytes and report sizes bounded.
5. **Implement one observed semantic gap at a time.** Preserve refusal-before-mutation; record first unsupported/refused operation with PC/tick/opcode/address and prior trusted retire count. Re-run the same pinned guest only after understanding and fixing the refusal.
6. **Extend result grammar independently from the C ABI.** Prefer new `t64.result` schema version for standard IPL3/ELF/machine-startup milestones; leave old schema's `hello-*` milestone meaning byte-for-byte stable. Report precise `unsupported-execution`, guest bound, guest exception, wrong output, output overflow and host/process/report failure. Validate closed enums, identities, transcript, counts and milestone order in the independent supervisor.
7. **Produce positive and negative results without widening claims.** A positive run requires exact expected output and completion. Controls should include malformed/wrong-digest fixture refusal, wrong output, guest bound, unsupported instruction, guest exception, output cap and runner/report fault. Negative controls validate classification, not guest compatibility.
8. **Make performance/release a separate gate.** Measure only the same exact guest/build/profile with a named host and repeatable settings. Do not invent PERF-02 from a smoke run. No tag/release until owner decisions D6/D7 and rights/release gates are actually cleared.

## Result Contract Proposal

Current project v2 already has many useful classifications: `pass`, `guest-fail`, `boot-fail`, `timeout`, `missing-fixture`, `harness-error`; guest stop kinds include authored completion, bound, unsupported execution and output overflow. It also has a separate supervisor, identity fields and bounded reports. Keep those principles and precedence. But v2 milestone set and final completion PC are explicitly tailored to the hello fixture; forcing standard ELF events into `hello-entry`/`hello-completion` would make evidence misleading. A new result schema version should define closed milestones such as `ipl3-entry`, `elf-found`, `elf-load-complete`, `libdragon-entry`, `main-entry`, `guest-completion` with profile-specific ordered expectations. Alternatively, a single profile-qualified milestone list may fit v2 only after a compatibility design proves old strict consumers remain valid. Since the supervisor currently rejects unknown fields/versions, do not silently add optional fields.

Keep classifications precise:

- **PASS:** exact positive fixture match and authored completion.
- **guest-fail:** guest reports a failure token or emits a wrong/extra transcript at the authored completion boundary.
- **boot-fail:** no application output/startup, or the core reports an unsupported execution before completion; retain a closed reason.
- **timeout:** deterministic guest tick bound reached without success or failure terminal assertion.
- **harness-error:** host wall backstop, child/supervisor/process/report error, or invalid host capture. A wall-clock kill is never guest timeout.
- **missing-fixture/refusal:** exact fixture absent, unknown, wrong digest, disallowed profile, rights/build manifest incomplete, or malformed input refused before launch; follow existing status/result semantics for whether this is a harness refusal or missing fixture.

Do not let an invalid/partial runner report produce guest PASS. Preserve exact whole-ROM and output digests and independent verification. Omit host path/wall-clock details from canonical result fields. Include the exact evidence tier as narrowly qualified guest-execution smoke.

## Unknowns Requiring Phase Research or Build Evidence

| Unknown | Why it matters | Resolve by |
|---------|---------------|------------|
| Size and exact layout of a minimal default-compressed `.z64` | Current real runner rejects ROMs over 1 MiB; current boot profile has narrow size limits. Increasing a common limit can widen parser exposure. | Build the exact authored test ROM after rights/toolchain route is cleared; inspect size and n64tool layout. |
| Which constructors and library objects link into the guest | Source-defined `__init_cop1`, `__init_interrupts`, newlib formatting and libdragon debug functions may or may not survive archive selection/GC. | Inspect pinned build map, constructor tables, `nm`, disassembly and first execution trace. |
| Actual core reset/ROM access semantics versus IPL3 requirements | Current boot is prepared warm-entry; there is no evidence here of a complete cold boot path. | Compare official pinned IPL3 behavior against current source state; execute first attempt and log first refusal without external ROMs. |
| Binary/toolchain rights and reproducibility | Package versions and repository license do not settle all source/archive/license obligations or exact build binary provenance. | Audit every downloaded archive and linked artifact and record where it may be used; no public CI or redistribution until resolved. |
| Boot-time required RAM and profile assumptions | Boot README reserves last 64 KiB and sets boot flags; RDRAM/region/entry-state must match exact profile. | Bind these to profile and source-backed tests; don't infer a general 4 MiB/8 MiB support claim. |
| Output path and final byte semantics | The guest log API documents stderr/ISViewer, but runner capture and `debug_init` exact calls need a real build/run. | Validate the captured raw byte stream, exact line endings, byte counts, digest and overflow. |
| D6 release channel/version and D7 naming | Required before publication; unrelated to technical guest PASS. | Keep no tag/release by default; resolve at milestone close under project roadmap. |

## Scope Guard

A passing unmodified libdragon-built test means only that the exact registered guest binary completed its exact startup/logging contract under the exact Tendies64 profile and build. It does not establish N64 hardware accuracy, all libdragon runtime APIs, all libdragon applications, commercial ROM compatibility, any other ROM, another IPL3/CIC/region, additional RAM, physical peripheral support, or release rights. Keep all those claims separate and evidence-qualified.

## Sources

- **Official project title:** *libdragon*, official `n64brew/libdragon` `trunk` source SHA `98154dafd5ac50e74ee09a5de1035d24a53f54f0`: [README](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/README.md), [build rules `n64.mk`](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/n64.mk), [boot README](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/boot/README.md), [entrypoint source](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/src/entrypoint.S), [COP1 init](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/src/n64sys.c), [interrupt init](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/src/interrupt.c), [debug source](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/src/debug.c), [toolchain script](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/tools/build-toolchain.sh).
- **Official API documentation:** libdragon stable API [Debugging Support](https://libdragon.dev/ref/group__debug.html), [Interrupt Controller](https://libdragon.dev/ref/group__interrupt.html), and [Exception Handler](https://libdragon.dev/ref/group__exceptions.html); pages state Doxygen 1.9.8, generation date 2026-09-14.
- **Project source seams and policy:** `runner/t64_real.c`, `runner/t64_real_fixture.c`, `runner/t64_supervisor.c`, `runner/t64_real_result.c`, `core/include/tendies64/t64_machine.h`, `docs/spec/result-protocol.md`, `docs/spec/boot-limits.md`, `.planning/PROJECT.md`, `.planning/ROADMAP.md`, `.planning/AUTONOMY.md`, v1.3 milestone audit, retrospective, and v1.3 fan-out synthesis.
