# Stack Research: v1.4 libdragon ROM Runner

**Project:** Tendies64  
**Scope:** One pinned, unmodified libdragon-built guest ROM, with a headless pass/fail result  
**Researched:** 2026-12-04  
**Confidence:** MEDIUM

## Recommendation

Use the official `n64brew/libdragon` stable `trunk` source at the already-established commit `98154dafd5ac50e74ee09a5de1035d24a53f54f0`, plus the official MIPS toolchain version tuple recorded in that commit's `tools/build-toolchain.sh`: GCC 16.2.0, Binutils 2.45, Newlib 4.4.0.20231231, GMP 6.3.0, MPC 1.3.1, and MPFR 4.2.1. Build the smallest authored C guest through that pin's unmodified `n64.mk` path, retaining the default production open IPL3 and compressed ELF path. Do not move to `preview` or upgrade individual toolchain components independently. The README describes `trunk` as the stable backward-compatible API line and `preview` as the line where breaking API changes may occur. [libdragon README, “Stable API” / branch guidance, commit `98154dafd5ac50e74ee09a5de1035d24a53f54f0`](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/README.md); [libdragon `tools/build-toolchain.sh`, version constants, same commit](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/tools/build-toolchain.sh).

For the one-ROM experiment, prefer the official prebuilt toolchain release only after pinning an immutable release asset and verifying its downloaded digest. It avoids a multi-hour toolchain build while retaining the upstream-tested compiler/runtime tuple. Keep the compiler, linker, binutils, `n64tool`, `n64elfcompress`, and asset tools as host build inputs; separately inventory the object members and assets that enter the output ROM. The official toolchain release is described as a continuous prerelease, so a floating “latest” URL/tag is not a reproducible input. [n64brew/libdragon toolchain release, release description and dependency versions](https://github.com/n64brew/libdragon/releases/tag/toolchain-continuous-prerelease).

The source acquisition route is a project-specific constraint: Tendies64 forbids cloning third-party N64 repositories. Before execution, derive a finite source closure from named files at the pinned raw URLs and record those inputs in the ignored build area. If this is infeasible for the SDK build, stop and resolve the acquisition policy instead of silently cloning or using a moving archive/container. The libdragon install guide's source-build route needs about 7 GB and an hour or more, so reserve that heavier route for when source-built tools or compiler provenance are needed. [libdragon Wiki, “Installing libdragon,” “Option 3: compile and install the toolchain from sources”](https://github.com/n64brew/libdragon/wiki/Installing-libdragon#option-3-compile-and-install-the-toolchain-from-sources).

## Recommended Stack

| Technology | Version / pin | Purpose | Why |
|---|---|---|---|
| libdragon stable SDK and boot assets | `n64brew/libdragon` commit `98154dafd5ac50e74ee09a5de1035d24a53f54f0` | Guest runtime, linker script, bootcode, build rules, ROM tools | Existing project pin; official stable line; default ROM path uses its production open IPL3 and ELF boot contract. |
| MIPS cross compiler | GCC 16.2.0, `mips64-elf` target | Compile the authored N64 guest and SDK | Exact upstream toolchain recipe version; target is VR4300. |
| Assembler, linker, binary utilities | Binutils 2.45 from the same toolchain recipe | Assemble/link guest ELF and inspect it | Keep tool versions paired with the upstream tested recipe. |
| C runtime | Newlib 4.4.0.20231231 | Guest libc | Version pinned by libdragon's recipe; audit actual selected archive members and notices. |
| Toolchain prerequisites | GMP 6.3.0, MPC 1.3.1, MPFR 4.2.1 | Build/runtime prerequisites for GCC | Recipe-pinned; normally host-side, not guest ROM objects. |
| libdragon ROM pipeline | Pinned `n64.mk`, `n64tool`, `n64elfcompress`, `n64sym`, and only needed asset tools | ELF-to-`.z64` output and diagnostics | Reproduces the upstream route and the intended production IPL3 + compressed ELF format. |
| Guest fixture | Minimal project-authored C program and no third-party assets | Deterministic guest pass/fail signal | Keeps the binary-rights closure small and makes unsupported CPU/OS behavior observable. |

## Build and Admission Contract

At the pinned `n64.mk`, the ordinary ROM rule compiles and links a guest ELF, optionally compresses the ELF (compression defaults on), then invokes `n64tool` to append it to a ROM with a table of contents and embedded boot code. That makes the resulting `.z64` structurally different from Tendies64's existing flat-payload fixture. [libdragon `n64.mk`, default ELF compression and `.z64` rules, commit `98154dafd5ac50e74ee09a5de1035d24a53f54f0`](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/n64.mk#L761); [same file, `.z64` rules](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/n64.mk#L826-L898).

The production IPL3 boot contract consumes ELF program headers (`PT_LOAD`), loads those segments, and transfers to the ELF entry point. It supports the libdragon compressed-ELF format; its documented constraints include segment alignment, ROM/ELF placement, and reserving the final 64 KiB of RDRAM for IPL3. Section headers are not the boot loader's contract. [libdragon `boot/README.md`, “Using IPL3” / “Libdragon IPL3”](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/boot/README.md#using-ipl3).

Add a new versioned machine profile for this route. Bind its identity to the guest ROM input, media byte order, region, 4 MiB memory choice, production IPL3 pin, compressed/uncompressed ELF route, start/handoff state, output/pass-fail contract, and current refusal policy. Admit only the pinned generated ROM for this milestone, with an explicit size ceiling and transactional rejection. This is enough for one reproducible runner target and does not promise general ELF, cartridge, libdragon, or Nintendo OS compatibility.

The existing profile `ntsc-cart-4m-openipl3-warm-v1` starts from a prepared warm entry and admits either a 4096-byte `ipl3_compat` asset or an authored flat cartridge carrying that exact payload. It does not accept the standard `n64.mk` ROM layout. Current machine code confirms the flat format check; the separate cold-startup evidence shows the older path stopped with `CPU_UNSUPPORTED` at tick 75, without a successful hello. These are code and prior-run observations, not claims about silicon or the new production IPL3 route. [Tendies64 `docs/spec/boot-limits.md`, “Input admission and prepared profile”](../../../docs/spec/boot-limits.md); [Tendies64 `core/t64_machine.c`, `openipl3_authored_flat_rom_matches` and `openipl3_asset_matches`](../../../core/t64_machine.c); [Tendies64 `docs/spec/rdram-boot.md`, “First Tier B result”](../../../docs/spec/rdram-boot.md).

## Competing Toolchain Routes

| Route | Tradeoff | Decision |
|---|---|---|
| Official prebuilt toolchain release | Fastest for one guest; provenance depends on immutable release asset, digest, and verified component tuple. | **Recommended** for v1.4, with asset digest verification before use. |
| Build GCC/Newlib/Binutils from pinned upstream version recipe | Stronger build provenance and easier local source audit; costs roughly 7 GB and an hour or more; upstream recipe itself downloads versioned tarballs without visible digest verification, so add a checksum-locked fetch step. | Use only if binary provenance or reproducibility findings make it necessary. |
| Official libdragon CLI + Docker image | Convenient multi-host workflow; adds Docker/image identity and CLI download behavior to the provenance chain, and may acquire repository inputs automatically. | Avoid for this single fixture because those moving inputs conflict with the project's tight source and asset accounting. |
| Older DragonMinded mirror / `preview` branch | May offer alternative API or release artifacts; mirror is archived and `preview` is for active API changes. | Do not select; use current `n64brew` stable pin. |

Official installation documentation describes prebuilt, Docker, and source-build paths. Its source-build path supports macOS, Linux, and Windows under WSL2 and documents the build cost above. [libdragon Wiki, “Installing libdragon,” options 1–3](https://github.com/n64brew/libdragon/wiki/Installing-libdragon).

## Reproducibility and Rights Gates

Before building, record the immutable SDK commit, exact toolchain release asset and digest (or source recipe and source digests), host environment, build commands, and the authored guest source identity. After building, retain exact ELF and ROM identities, the linker map, archive-member list, ELF program headers, ROM composition report, tool versions, and a rights manifest. Normalize workspace paths and timestamps only if the upstream build supports it without modifying guest/runtime behavior; otherwise report nondeterminism rather than hiding it.

Rights are composition-based. The root libdragon `LICENSE.md` is Unlicense, but the ROM must have its own audit for the actual linked libdragon members, Newlib archive members, libgcc members, production IPL3 bytes, guest code, and any generated resources. Host compiler/tool licenses do not automatically transfer to the output; conversely, output rights do not follow from the SDK root license. GCC's Runtime Library Exception is limited to files whose headers carry that exception. Newlib's files may have individual notices and licenses. See the detailed audit in [`lens-boot-toolchain-rights.md`](lens-boot-toolchain-rights.md).

## Failure Modes to Plan For

- **Wrong boot ABI:** treating the ELF ROM as a flat payload, using the old `ipl3_compat` handoff, or interpreting ELF section headers instead of `PT_LOAD` entries.
- **False boot success:** stopping at a screen/output snapshot instead of an explicit guest pass marker and bounded fail/timeout outcome.
- **Toolchain drift:** using floating `latest`, mixing component versions, or using the archived mirror / preview APIs.
- **Opaque dependencies:** accepting Docker or a prebuilt image without a digest, omitting source/build identities, or letting the CLI retrieve unpinned code.
- **Rights overreach:** treating Unlicense at repository root or GCC's exception as blanket permission for every generated-ROM byte.
- **Scope creep in compatibility:** labeling one exact boot as libdragon, OS, or game compatibility; a narrow test does not qualify unrelated services/devices.

## Sources

- libdragon stable README and `n64.mk`, upstream commit `98154dafd5ac50e74ee09a5de1035d24a53f54f0`: [README](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/README.md), [`n64.mk`](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/n64.mk).
- libdragon `boot/README.md`, IPL3/ELF contract at the same commit: [boot documentation](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/boot/README.md).
- libdragon Wiki, installation options (official wiki; accessed 2026-12-04): [Installing libdragon](https://github.com/n64brew/libdragon/wiki/Installing-libdragon).
- libdragon toolchain release (continuous prerelease; pin a specific asset, not the moving label): [toolchain release](https://github.com/n64brew/libdragon/releases/tag/toolchain-continuous-prerelease).
- libdragon `tools/build-toolchain.sh`, recipe versions at same upstream commit: [build script](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/tools/build-toolchain.sh).
- Current Tendies64 admission/runner constraints: [`boot-limits.md`](../../../docs/spec/boot-limits.md), [`t64_machine.c`](../../../core/t64_machine.c), [`rdram-boot.md`](../../../docs/spec/rdram-boot.md).
