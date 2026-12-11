# Phase 22: Retail admission and first guest instruction - Research

**Researched:** 2026-12-10
**Domain:** Nintendo 64 retail cartridge admission, CIC/IPL3 identification, HLE PIF boot entry, VR4300 first-instruction observation
**Confidence:** MEDIUM (HIGH on repository shapes and published N64 facts; MEDIUM on the phase's boot-address and region-field assumptions because two locked CONTEXT statements conflict with the primary documentation)

## User Constraints (from CONTEXT.md)

<user_constraints>

### Locked Decisions

#### Retail profile identity and admission
- Add a new registered profile id `ntsc-cart-4m-retail-local-v1` with descriptor version 15, machine model version 23 and state serialization version 28, alongside the existing `ntsc-cart-4m-*` ids. Existing ids and their descriptors stay byte-identical. — **Reversibility:** costly — registered profile ids are the public ABI identity and downstream evidence names them, but the addition is purely additive and a wrong name can still be corrected before any published result cites it.
- The profile reuses the existing NTSC / US / 4 MiB cartridge shape and the current `hle-pif+open-ipl3` device family. Its boot route text is `hle-pif+rom-ipl3` and its boot status text is `retail-first-instruction-local`, so the descriptor itself records that this profile runs the ROM's own IPL3 rather than the pinned open IPL3. — **Reversibility:** costly — boot_route/boot_status are part of the profile digest and any saved evidence names them.
- Admission requires: a recognized byte order (`.z64`, `.n64`, `.v64`, normalized to big-endian as today), a canonical cartridge length in {4, 8, 12, 16, 24, 32, 48, 64} MiB, a US region game code (`N` at offset 0x3B), a recognized CIC/boot variant, and the existing 4-byte-alignment and disjoint-storage rules. Every refusal returns the existing `T64_STATUS_INVALID_ROM` with state unchanged. — **Reversibility:** reversible — the accepted set is a predicate in one admission function.
- CIC/boot variant is classified by the published bootcode checksum over ROM bytes `0x40..0x1000` (6101/6102/6103/6105/6106). The classifier stores only the five published 32-bit checksum values and a label; it embeds no IPL3 code, no PIF data and no firmware. The exact checksum algorithm and values are verified against primary documentation during research, not copied from another emulator's implementation. — **Reversibility:** reversible — deleting the table returns the profile to header-only validation.
- Unknown CIC, non-US region, non-canonical length and truncation are refused rather than admitted with a warning. Refusal is the correct default for a local-only profile whose only claim is the first instruction. — **Reversibility:** reversible — a later phase can widen the accepted set under a new profile id.
- The retail profile is always compiled into the core (a profile is data, not a build option), so a later host or tool can select it. It is not listed in public docs, CLI help or the release artifact in this phase; the only consumer is a new local probe tool. — **Reversibility:** reversible — documentation and packaging are separate later changes.

#### HLE PIF boot and first instruction
- The HLE boot performs what IPL1/IPL2 do before IPL3: copy ROM bytes `0x40..0x1000` into RDRAM at physical `0x400`, write the documented PIF boot-info block into RSP DMEM `0x40`, seed the IPL3 entry registers, and set PC to `0x80000400`. The first executed instruction is therefore the ROM's own IPL3 first instruction, not a pinned open-IPL3 stub. — **Reversibility:** costly — this entry contract is the profile's meaning and any saved first-instruction record is bound to it.
- The boot-info block, entry register values (including the CIC/boot-variant seed) and the reset-type/TV-type fields come from primary documentation of the PIF->IPL3 interface. Where documentation is silent, the plan records the chosen value and its source rather than inventing a hardware claim. — **Reversibility:** costly — seeded register values change guest behavior.
- The first instruction is recorded from the existing observer trace: the first `T64_TRACE_KIND_CPU_ENTRY` record supplies the entry PC and the first `T64_TRACE_KIND_CPU_RETIREMENT` record supplies `(pc << 32) | opcode` and the retirement tick. No new trace kind, status code or public API member is added for this. — **Reversibility:** reversible — the observer surface already exists and is observer-only.
- The bounded run advances in small steps and stops at the first retirement, with a hard guest bound of 1,000,000 ticks and a wall-clock supervisor. A run that reaches the bound without a retirement is recorded as stalled, not as a pass. — **Reversibility:** reversible — the bound is a constant.
- CIC 6105 is admitted for the first-instruction milestone like the other variants. If its different boot behavior prevents a first retirement, that outcome is recorded as a stall and left to a later phase; no special-case code is added in Phase 22. — **Reversibility:** reversible — a later profile or phase can add 6105 handling.

#### Local-only operation and evidence
- A new local probe tool reads the ROM from a file descriptor or stdin (never a path argument), admits it under the retail profile, runs the bounded first-instruction check and prints one sanitized JSON line: profile id, admission status, CIC label, region label, entry PC, first PC, first opcode, first tick, retired/stalled, and the guest bound. It prints no path, no content digest and no title text. — **Reversibility:** costly — this JSON shape becomes the local receipt format that Phase 23 and the sweep extend, but it is not published.
- `scripts/check-retail-boot.sh` takes the ROM path only from `T64_RETAIL_ROM`, pipes the file to the probe, and writes the probe's JSON to an ignored local receipt under `.planning/local/retail/`. The script never echoes the path and never writes it into the receipt. `.planning/local/` is added to `.gitignore`. — **Reversibility:** costly — the privacy boundary is a project rule (PRIV-01), not a technical preference.
- No retail hash, title string or raw log is written to any tracked file. The in-memory content digest that admission already computes stays in memory and is not exported. — **Reversibility:** one-way — a committed private hash cannot be un-published.

#### Synthetic fixtures and tests
- An authored synthetic `.z64` fixture exercises the whole path without retail content: a valid header, a canonical length, and an authored 0xFC0-byte IPL3 stub at `0x40` that performs a known short instruction sequence from `0x80000400` and reads the DMEM boot-info block. Its expected entry PC, first PC, first opcode and tick come from the authored stub, not from a run. — **Reversibility:** reversible — the fixture is authored test data.
- Because the production CIC table must stay free of synthetic entries, tests use a `T64_CORE_TESTING`-gated table-injection seam: the classifier accepts a caller-supplied table in test builds and the committed production table only in release builds. — **Reversibility:** reversible — a test-only seam.
- Negative controls cover: wrong magic, non-canonical length, truncation to a non-canonical length, PAL region game code, unknown CIC, odd byte length, oversized image and overlapping storage. Each asserts `T64_STATUS_INVALID_ROM` and unchanged machine state. — **Reversibility:** reversible — tests.
- The synthetic fixture is built by a committed script into `build/` (ignored), like the other authored fixtures, and is never added to `fixtures/manifest.json` because it is not distributed. — **Reversibility:** reversible — build output.

#### Decided autonomously
- [Profile identity] Q: 'Reuse the skeleton profile or add a registered retail id?' → Selected: 'Add `ntsc-cart-4m-retail-local-v1` with new descriptor/model/state versions.' — Additive, and removing an unreleased id is local.
- [Accepted set] Q: 'Which cartridge lengths and regions are admitted?' → Selected: 'Canonical {4,8,12,16,24,32,48,64} MiB and US region only.' — The predicate is one function and can widen under a new id.
- [CIC policy] Q: 'Classify CIC or skip it?' → Selected: 'Classify with published checksum constants; refuse unknown.' — The table is five constants and can be deleted.
- [Entry point] Q: 'Enter at 0xA4000040 like the pinned warm entry, or at 0x80000400?' → Selected: '0x80000400 with an HLE PIF copy into RDRAM.' — Required by BOOT-10/11 (the ROM's own IPL3 as on hardware).
- [First-instruction source] Q: 'New API or existing trace?' → Selected: 'Existing CPU_ENTRY + CPU_RETIREMENT trace records.' — Observer-only, no ABI change.
- [Run bound] Q: 'Tick bound?' → Selected: '1,000,000 guest ticks with a wall-clock supervisor.' — A constant.
- [Probe input] Q: 'Path argument or fd/stdin?' → Selected: 'fd/stdin, no path in output.' — The runner already avoids paths for the same privacy reason.
- [Receipt location] Q: 'Tracked evidence file or ignored local file?' → Selected: 'Ignored `.planning/local/retail/`.' — PRIV-01.
- [Fixture] Q: 'Reuse an existing fixture or author a retail-shaped one?' → Selected: 'Author a synthetic retail-shaped `.z64` with an authored IPL3 stub.' — Keeps retail content out of tests.
- [Test seam] Q: 'Craft bytes to match a real checksum or inject a test table?' → Selected: '`T64_CORE_TESTING` table injection.' — Avoids embedding real checksum targets in test data.
- [Docs] Q: 'Document the profile publicly now?' → Selected: 'No; Phase 23/24 own any published wording.' — Documentation is a later reversible change.

### Claude's Discretion
- Exact probe tool name and location (`tools/retail-probe/` versus a gated `runner/` mode), the exact JSON member names, the precise boot-info word layout after research confirms it, and the synthetic stub's instruction sequence, within the recorded decisions and the plan caps.

### Deferred Ideas (OUT OF SCOPE)
- Retail ROM loading in the packaged Steam Deck host (needs a host input path and a decision about shipping a retail-capable binary) — later milestone.
- PAL/Japan region support — a new profile id when needed.
- CIC 6105 special-case boot behavior — only if the first-instruction run stalls on it.
- Save media, audio and VI behavior for retail titles — Phases 23/24 and later.
- Any public compatibility wording — Phase 24 at the earliest, and only with owner approval.

</user_constraints>

## Summary

The phase is technically tractable with the existing core, a new registered profile, one admission predicate, one prepared boot entry, one synthetic fixture and one local probe tool. No new dependency is justified: the core already has ROM order detection/normalization, transaction-safe admission, profile hashing/serialization, a VR4300 instruction engine and the exact observer trace this phase needs.

Two factual conflicts inside `22-CONTEXT.md` must be resolved before planner lock-in. First, the ROM's own IPL3 is **not** loaded into RDRAM at physical `0x400` and does **not** start at `0x80000400`. IPL2 loads ROM bytes `0x40..0x1000` into **RSP DMEM at offset `0x40`** and jumps to **`0x04000040`**, which the VR4300 sees at **`0xA4000040`**. `0x80000400` is the common value of the ROM header's **Boot Address at `0x08`**, the address where IPL3 later DMAs 1 MiB of game code and jumps to it. The repository's own open-IPL3 contract already uses DMEM `0x40` / entry `0xA4000040` (`docs/spec/boot-limits.md`, `docs/spec/rdram-boot.md`, `core/t64_machine.c:2482-2505`). Second, the region is the **destination code at `0x3E`** (`E` = North America), not the byte at `0x3B` (which is the cartridge category, `N` = Game Pak). The repository stores all four game-code bytes (`0x3B..0x3E`) in `machine->rom_game_code`, so the correct US predicate is `game_code[0] == 'N' && game_code[3] == 'E'`.

A third correction: the documented PIF -> IPL3 handoff does **not** write a boot-info block into DMEM `0x40` (that address holds IPL3 itself). The pre-IPL3 handoff data is written to **PIF-RAM word `0x24..0x27` (mapped `0xBFC007E4`)**: region nibble plus the IPL2/IPL3 seeds. Nintendo IPL3 later writes the `os*` boot flags to **RDRAM `0x80000300`** for the game; those are produced by IPL3, not consumed by it. A DMEM boot-info block exists only in **libdragon's open IPL3** (`0xA4000000`, after IPL3 runs) and must not be presented as Nintendo behavior.

A fourth fact: 48 MiB is not a documented standard Game Pak capacity; published tiers are 4, 8, 12, 16, 24, 32 and 64 MiB. The locked accepted-set includes 48. This is permissive rather than unsafe, but it cannot be defended as "canonical".

**Primary recommendation:** Follow the locked intent (recognize/admit a canonical big-endian retail image, enter the ROM's own IPL3 through an HLE PIF path, record the first `(pc, opcode, tick)`), but correct the entry to DMEM `0x40` / PC `0xA4000040`, correct the region check to destination code `0x3E`, do not write a DMEM boot-info block, and implement the CIC classifier as an IEEE CRC-32 over `[0x40,0x1000)` with five published 32-bit constants. Treat descriptor `15` / model `23` / state `28` as a full tuple-plumbing task, not a one-line descriptor addition.

## Phase Requirements

<phase_requirements>

| ID | Description | Research Support |
|----|-------------|------------------|
| BOOT-10 | Recognize and admit a canonical big-endian retail `.z64` under a new local-only retail profile using the ROM's own IPL3 and an HLE boot path; no protected PIF/IPL/firmware distributed. | Admission predicate in `t64_machine_admit_rom`; CRC-32 CIC table; canonical length/region checks; DWARF: no protected bytes. |
| BOOT-11 | Execute and record the first guest instruction of the retail ROM's IPL3 (PC, opcode, guest tick) under a bounded run. | `prepare_retail_entry` mirroring `prepare_openipl3_vr4300_entry`; existing `CPU_ENTRY`/`CPU_RETIREMENT` trace; first event at tick 1. |

</phase_requirements>

## Critical Findings and Corrections

These are the facts the planner must reconcile with the locked decisions. They are not preferences.

### F1. IPL3 enters at DMEM `0x40` / CPU `0xA4000040`, not RDRAM `0x400` / `0x80000400`

`[CITED: n64brew.dev/wiki/Initial_Program_Load]` (read this session): IPL2 "Load IPL3 from the cartridge ROM (offset 0x40-0x1000) into the RSP DMEM"; "Jump to RSP DMEM to execute IPL3"; "IPL3 is executed by the VR4300 reading the instructions from the RSP DMEM." IPL1's earlier jump is to `0x04000040` ("0x40 bytes after the start of DMEM"). After RDRAM is initialized, IPL3 "copies the second half of itself from DMEM to RDRAM (at address 0x8000'0040)" — note that is `0x80000040`, not `0x80000400`.

`[CITED: n64brew.dev/wiki/ROM_Header]`: header offset `0x08` "Boot Address — Initial PC in RDRAM. IPL3 will DMA 1 MiB of ROM code from offset 0x1000 to this address ... and then jump here to boot the ROM. The most common value for this field is 0x80000400." So `0x80000400` is the **game** entry, not the IPL3 entry.

Repository evidence agrees: `core/t64_phase17_boot_pins.h:15-16` defines `T64_PHASE17_DMEM_BYTES UINT32_C(4096)` and `T64_PHASE17_ENTRY_PC UINT32_C(0xa4000040)`; `core/t64_machine.c:2482-2505` copies `source_offset = 0x40`, `payload_length = 0xfc0`, `dmem_offset = 0x40`, `entry_pc = 0xa4000040`; `docs/spec/boot-limits.md:17-19` says bytes `[0x40, 0x1000)` are "copied to SP DMEM offset 0x40, entry PC 0xA4000040."

**Consequence:** The locked HLE paragraph and the synthetic-fixture paragraph are internally inconsistent only if read literally (writing a block at DMEM `0x40` would overwrite the IPL3 first instruction). The faithful HLE PIF path is: copy `[0x40,0x1000)` to DMEM `0x40`, set PC `0xA4000040`, seed the entry registers, execute. `0x80000400` remains useful only as the authored synthetic fixture's header Boot Address (`0x08`), which the phase does not follow to get the first IPL3 instruction.

### F2. US region is the destination code at `0x3E`, not `N` at `0x3B`

`[CITED: n64brew.dev/wiki/ROM_Header]`: offset `0x3B` size `0x4` is the Game Code, split into category (`0x3B`), unique code (`0x3C..0x3D`) and destination (`0x3E`). Category `N` = Game Pak; destination `E` = North America. The locked "US region game code (`N` at offset 0x3B)" therefore admits every Game Pak region if implemented literally.

Repository evidence: `core/t64_rom.c:103-113` parses `game_code` from `canonical[0x3b + i]` for `T64_ROM_GAME_CODE_BYTES` (`4u`, `core/t64_internal.h:93-94`), so `rom_game_code[3]` is the destination byte. `[VERIFIED: core/t64_rom.c:109-111]`.

**Consequence:** The refusal control "PAL region game code" only works if admission tests `game_code[3] != 'E'` (ideally also `game_code[0] == 'N'` to exclude 64DD/expandable/Aleck categories).

### F3. There is no pre-IPL3 DMEM boot-info block at `0x40`

`[CITED: n64brew.dev/wiki/PIF-NUS]`: "PIF writes several booting information (including the two seeds) to the PIF-RAM word at offset 0x24-0x27 (mapped at 0xBFC007E4)"; IPL2 "reads the booting information (region and CIC seeds) from PIF-RAM at 0xBFC007E4." `[CITED: n64brew.dev/wiki/Initial_Program_Load]` says nothing about a DMEM boot-info block; DMEM `0x40` is occupied by IPL3.

`[CITED: libdragon boot/README.md]`: libdragon's open IPL3 "passes some boot flags to the application in DMEM ... This is different from Nintendo IPL3 which uses special memory locations at the beginning of RDRAM" and lists the DMEM `bootinfo_t` layout (memory size, entropy, ROM type, TV type, reset type, console type, ELF offset). The RDRAM `0x80000300` `os*` flags are written **by Nintendo IPL3** for the game (`osTvType`, `osRomType`, `osRomBase`, `osResetType`, `osVersion`, `osMemSize`, `osCicId`).

**Consequence:** Do not write a DMEM `0x40` boot-info block in the retail entry. If the phase wants to model pre-IPL3 PIF state, initialize the PIF-RAM boot-info word (region + seeds) at `0x1FC007E4`, but note `core/t64_bus.c:174-187` models PIF-RAM only for the exact Phase 17 profile and leaves the PIF ROM unsupported for every profile. The first instruction does not require it.

### F4. 48 MiB is not a documented canonical cartridge size

`[CITED: Wikipedia Nintendo 64 Game Pak; size tier summaries read this session]`: commercial capacities and observed game sizes use 4, 8, 12, 16, 24, 32 and 64 MiB. 48 MiB / 384 Mbit is not corroborated as a standard Game Pak size. `[ASSUMED]` its inclusion is harmless but not defensible as "canonical." Recommend dropping it or documenting it explicitly as an accepted superset.

### F5. CIC identification is IEEE CRC-32 over `[0x40,0x1000)`

`[CITED: n64dev.org/n64crc.html]` (content read this session): `N64_HEADER_SIZE 0x40`; `N64_BC_SIZE (0x1000 - N64_HEADER_SIZE)`; CRC table polynomial `0xEDB88320`; `crc = ~0` initial and `return ~crc` final; switch on `crc32(&data[0x40], 0xFC0)`. The published values are:

| CIC | 32-bit CRC of IPL3 `[0x40,0x1000)` |
|-----|-------------------------------------|
| 6101 | `0x6170A4A1` |
| 6102 | `0x90BB6CB5` |
| 6103 | `0x0B050EE0` |
| 6105 | `0x98BC2C86` |
| 6106 | `0xACC8580A` |

`[CITED: n64brew.dev/wiki/CIC-NUS]` lists the same variants and notes NTSC/PAL pairs (6102/7101, 6103/7103, 6105/7105, 6106/7106) share IPL3, while 6101 and 7102 are distinct. This is distinct from the **IPL3 1 MiB ROM checksum** (seed + magic over `[0x1000,0x101000)`, stored at header `0x10`), which Phase 22 does not need. Computing the identification CRC requires only the user's ROM bytes; it does not require copying protected code.

### F6. CIC 6105's special behavior is later, not before the first instruction

`[CITED: n64brew.dev/wiki/CIC-NUS]`: 6105/7105 use "a more complex protection scheme which involves the RSP at boot, plus a special challenge/response security protocol that is invoked by the CPU during gameplay." The first instruction at `0xA4000040` is still the ROM's first IPL3 word; the HLE path bypasses the PIF checksum/region gate that would run in IPL2. No Phase 22 special case is needed. 6106's ciphered second half likewise does not affect its first instruction. If a 6105 first word is unsupported by the core, the correct outcome is the recorded stall the CONTEXT already specifies.

### F7. An instruction cannot retire at tick 0

`[VERIFIED: core/t64_internal.h:96]` `#define T64_CPU_BASE_ISSUE_INTERVAL_TICKS UINT64_C(1)`. `t64_cpu_schedule` calls `t64_schedule_reserve_after(..., T64_CPU_BASE_ISSUE_INTERVAL_TICKS, ...)` (`core/t64_cpu.c:2096-2099`), and `t64_schedule_reserve_after` computes `tick = machine->tick + delay` (`core/t64_scheduler.c:140-144`). Admission/reset leaves `machine->tick = 0` (`core/t64_machine.c:2468`). Dispatch sets `machine->tick = event.tick` before calling the CPU handler (`core/t64_scheduler.c:382`). Therefore the first CPU event is at tick 1 and the first retirement record's tick is **1**. An advance bounded at tick 0 dispatches nothing.

## Standard Stack

### Core (no new library)

| Component | Current Choice | Purpose | Why Standard Here |
|-----------|----------------|---------|-------------------|
| Language | C17, warnings-as-errors | Core and tools | `CMakeLists.txt:4-21`; `core/CMakeLists.txt:108-136` |
| Build | CMake >= 3.25 + Ninja, single-config | Gate build | `CMakePresets.json`; `core/CMakeLists.txt:3-6` |
| Hash | `tools/common/t64_sha256.c` | Content digest | Already used by `core/t64_rom.c:115-122` |
| CRC-32 | In-core implementation (polynomial `0xEDB88320`, init/final `~0`) | CIC identification | Standard reflected CRC-32; a 256-entry table or bitwise loop is a few lines. Do **not** add zlib for this. |
| Fixture generation | Python 3 stdlib (`binascii.crc32`, deterministic byte packing) or a small C generator | Synthetic `.z64` | Must not require the pinned libdragon asset or network (`scripts/build-boot-fixtures.sh` downloads it; the retail fixture must be independent) |
| Host probe | POSIX `read(2)` on fd 0, `clock_gettime(CLOCK_MONOTONIC)` | Local-only probe | Same fd/no-path model as `runner/t64_real.c`; host tools already use `_POSIX_C_SOURCE=200809L` (`runner/CMakeLists.txt:4-7`) |

### Alternatives Considered

| Instead of | Could Use | Tradeoff |
|------------|-----------|----------|
| In-core CRC-32 | zlib `crc32()` | New dependency and supply-chain/provenance audit for five lines; not justified. |
| Python fixture generator | MIPS Binutils + `tools/fixture/t64_rom_pack.c` | Binutils is already a qualified build dependency, but the retail fixture only needs a few authored words and padding; a Python generator is CI-independent and avoids reusing the pinned open-IPL3 asset. Either is acceptable; do not make the fixture depend on `build/fixtures/ipl3_compat.z64`. |
| `tools/retail-probe/` | Gated `runner/` mode | Root CMake globs `tools/*/CMakeLists.txt` (`CMakeLists.txt:27-36`), so a tool is additive. A runner mode would entangle a local-only probe with the supervised real-runner identity. |

**Installation:** none.

**Version verification:** no package installs. The toolchain present on this host is CMake 4.4.3, Ninja 1.13.2, Apple clang 21.0.0, Python 3.15.2, jq 1.7.1, shasum 6.02, git 2.41.0. The CI/gate path requires only CMake >= 3.25, Ninja and a C compiler.

## Package Legitimacy Audit

No external packages are added by this phase. The CIC table and CRC-32 are source constants/algorithms; the synthetic fixture uses the Python standard library. **Packages removed: none. Packages flagged: none.**

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|--------------|----------------|-----------|
| Retail ROM path acquisition | Host shell script | — | `T64_RETAIL_ROM` is read by the shell and piped to the probe; the core never opens files. |
| Byte order detection/normalization | Core (`core/t64_rom.c`) | — | Existing `detect_order`/`normalize_image`; `.z64/.n64/.v64`. |
| Retail admission predicate (length, region, CIC) | Core (`core/t64_machine.c`, `core/t64_rom.c`) | — | Must be transactional and pre-allocation, like the Phase 17 branch. |
| Candidate allocation + disjoint storage | Core (`core/t64_rom.c`) | Host allocator | Existing contract; refusal must not allocate. |
| HLE PIF entry preparation | Core (`core/t64_machine.c`) | — | Copies `[0x40,0x1000)` to DMEM `0x40`, seeds registers, sets PC `0xA4000040`. |
| Instruction execution / tick scheduling | Core (`core/t64_cpu.c`, `core/t64_scheduler.c`) | — | Deterministic; first event at tick 1. |
| Progress observation (`(pc, opcode, tick)`) | Core trace | Host probe | Existing `CPU_ENTRY`/`CPU_RETIREMENT` records. |
| Bounded run + wall-clock deadline | Host probe | — | Guest bound 1,000,000 ticks; host deadline is a host concern. |
| Sanitized receipt | Host shell + ignored local dir | `.gitignore` | No path/title/digest in output or receipt. |
| Test-only CIC table injection | Core internal seam | Tests | Production table remains the only one on the public path. |

## N64 Retail Boot Facts (with fact/inference labels)

### F8. PIF -> IPL3 handoff (facts)

- `[CITED: n64brew.dev/wiki/Initial_Program_Load]` IPL1 runs from `0xBFC00000`, copies IPL2 into IMEM at `0xA4001000`, jumps to `0xA4001000` with `sp = 0xA4001FF0`.
- IPL2 reads ROM bytes `0x40..0x1000` into **RSP DMEM**, computes a checksum over IPL3, asks PIF to verify it, and jumps to **`0x04000040`** (DMEM offset `0x40`).
- `[CITED: n64brew.dev/wiki/PIF-NUS]` PIF writes the region nibble and the two seeds to **PIF-RAM `0x24..0x27` (`0xBFC007E4`)**; a region mismatch or IPL2 checksum mismatch halts the VR4300 via NMI.
- `[CITED: n64brew.dev/wiki/Initial_Program_Load]` IPL3 runs on the VR4300 fetching from DMEM, initializes RDRAM, copies its second half to RDRAM `0x80000040` (`0x8000'0040`), DMAs 1 MiB from ROM `0x1000` to the header Boot Address (`0x08`, commonly `0x80000400`), verifies the 8-byte `0x10` checksum over the first 1 MiB after IPL3, resets RSP, clears DMEM/IMEM, and jumps to the game.

### F9. DMEM/IMEM/RDRAM address facts

- CPU KSEG1 alias: `0xA4000000 + 0x40 = 0xA4000040` maps through `t64_cpu_translate`'s mask `0x1fffffff` to physical `0x04000040`, decoded as `T64_BUS_REGION_SP_DMEM` (`core/t64_cpu.c:209-227`; `core/t64_bus.c:120-121`). `[VERIFIED: core/t64_cpu.c:227]`
- `0x80000400` maps to physical `0x00000400` (`0x80000400 & 0x1fffffff`), inside RDRAM. That is the game entry, not IPL3. `[VERIFIED: core/t64_cpu.c:227]` plus arithmetic.
- The existing open-IPL3 entry copies the payload to `machine->sp_dmem + 0x40` and sets `cpu.pc = 0xa4000040` (`core/t64_machine.c:2498-2506`). The retail entry should do the same with the ROM's own `[0x40,0x1000)` bytes.

### F10. IPL3 entry register contract (partly inference)

- `[CITED: libdragon boot/README.md]` for libdragon's own IPL3: "Register state at boot is undefined, except for the following: $sp points to the end of the available RDRAM." Libdragon's boot flags are in DMEM (`0xA4000000`), not registers.
- `[ASSUMED]` Secondary sources describe the Nintendo IPL3 registers as `s3` = ROM type, `s4` = TV type (0 PAL, 1 NTSC, 2 MPAL), `s5` = reset type (0 cold, 1 warm), `s6` = CIC seed, `s7` = IPL2 version. The two n64brew pages read this session do not state this. Treat it as unverified; record the chosen values and source in the plan.
- `[CITED: n64brew.dev/wiki/PIF-NUS]` the per-CIC seeds are `0x3F` (6101/6102/7101/7102), `0x78` (6103/7103), `0x91` (6105/7105), `0x85` (6106/7106). If the plan seeds `s6` as the CIC seed, these are the published values. The repo's existing `seed_s6_entropy` and `seed_s7_boot_info_version` names come from its prepared-seed model (`docs/spec/boot-limits.md:38-45`), not from the Nintendo register contract.
- The first instruction fetch does not depend on any GPR seed. For Phase 22 the seed choice is documentation, not a correctness gate; for Phase 23 it matters.

### F11. CIC identification facts vs inference

- **Fact:** CRC-32 (reflected, poly `0xEDB88320`, init/final `~0`) over `[0x40,0x1000)`; five values above; no protected code required. `[CITED: n64dev.org/n64crc.html]`
- **Fact:** the five variants and their NTSC/PAL pairings; 6105 has RSP/challenge behavior; 6106's second half is ciphered. `[CITED: n64brew.dev/wiki/CIC-NUS]`
- **Inference:** any canonical US retail Game Pak's IPL3 will match one of the five; 5101/7102/8303/8401/8501 and homebrew/dynamic IPL3s will not. The plan should refuse unknown values rather than fall back (n64crc's fallback to 6105 is a tool behavior, not a fact).

### F12. What the boot-info block actually is

- **No DMEM `0x40` block exists before IPL3.** `[CITED: n64brew.dev/wiki/Initial_Program_Load]` + `[CITED: n64brew.dev/wiki/PIF-NUS]`.
- **PIF-RAM `0x24..0x27`** carries region + seeds before IPL3. Exact bit layout was not found in the primary pages; the `si/cic.c`-derived reset-type/seed bit claims from search results are `[ASSUMED]` and not needed for the first instruction.
- **RDRAM `0x80000300`** `os*` flags are written by Nintendo IPL3 for the game; they are post-first-instruction.
- **DMEM `0xA4000000`** `bootinfo_t` is libdragon's open-IPL3 convention; it is not a retail behavior.

## Repository Integration Points (exact shapes)

### ROM path (`core/t64_rom.c`)

- `detect_order` recognizes big-endian `80 37 12 40`, byte-swapped `37 80 40 12`, word-reversed `40 12 37 80` (`:58-76`). `[VERIFIED: core/t64_rom.c:59-61]`
- `normalize_image` rewrites `.n64`/`.v64` to big-endian in the candidate buffer (`:78-97`).
- `parse_header` copies `header[0..63]`, `title` from `0x20`, `game_code[4]` from `0x3B`, `version` from `0x3F` (`:99-113`). `[VERIFIED: core/t64_rom.c:109-111]`
- `hash_image` computes SHA-256 over the normalized image (`:115-122`).
- `t64_rom_input_preflight` rejects NULL, length outside `[rom_min_bytes, rom_max_bytes]`, non-4-byte-aligned length, and overlapping input storage with `T64_STATUS_INVALID_ROM` (`:124-146`). `[VERIFIED: core/t64_rom.c:131-134]`
- `t64_rom_candidate_prepare` allocates distinct storage, normalizes, parses and hashes; failure paths release safely (`:148-198`).
- **Retail validation belongs before `t64_rom_candidate_prepare`**, in the `t64_machine_admit_rom` branch, so a refusal allocates nothing and leaves state unchanged.

### Machine admission (`core/t64_machine.c`)

- `t64_machine_admit_rom` rechecks the profile digest, then branches: Phase 17 exact ROM, pinned open-IPL3 asset, otherwise skeleton admission (`:3440-3526`). The retail branch is a new `else if (is_retail_profile(...))` after the pinned branch, before candidate allocation. `[VERIFIED: core/t64_machine.c:3462-3482]`
- On success it swaps image storage, copies digest/header/title/game code/version, sets `has_image`, calls `reset_guest_state`, emits `T64_TRACE_KIND_ROM_ADMITTED`, and releases the previous image (`:3496-3525`).
- `reset_guest_state` clears guest state and dispatches to `prepare_phase17_entry`, `prepare_openipl3_warm_entry`, or `prepare_openipl3_vr4300_entry` (`:2694-2706`). The retail branch is a fourth `is_retail_profile` case calling `prepare_retail_entry`. `[VERIFIED: core/t64_machine.c:2694-2706]`
- `prepare_openipl3_vr4300_entry` is the closest template: sets boot source offset/length/DMEM offset/entry PC, seed version and s3..s7 values, copies `image + 0x40` length `0xfc0` into `sp_dmem + 0x40`, calls `prepare_vr4300_software_seed` (`:2575-2607`).
- `prepare_openipl3_warm_entry` shows the same copy and entry pattern (`:2479-2517`). `[VERIFIED: core/t64_machine.c:2482-2505]`
- `prepare_vr4300_software_seed` sets s3..s7, PC, `pc_full`, CP0 fields, semantic policy version, cache/guest-device/output policy, marks boot prepared, emits `T64_TRACE_KIND_CPU_ENTRY` at the current tick, and calls `t64_cpu_schedule` (`:2520-2573`). `[VERIFIED: core/t64_machine.c:2570-2571]`
- `clear_guest_state` resets tick/instruction counters, RDRAM, DMEM/IMEM, CPU/RSP, device state and the trace ring; `t64_trace_reset` keeps `trace_enabled` (`:2642-2692`; `core/t64_trace.c:113-122`).

### Public header (`core/include/tendies64/t64_machine.h`)

- Trace kinds: `T64_TRACE_KIND_ROM_ADMITTED` 1, `CPU_ENTRY` 2, `CPU_RETIREMENT` 3 (`:67-70`). `[VERIFIED: core/include/tendies64/t64_machine.h:68-69]`
- `T64_STATUS_INVALID_ROM UINT32_C(5)` (`:117`). `[VERIFIED: core/include/tendies64/t64_machine.h:117]`
- `t64_trace_record { uint64_t tick; uint32_t device; uint32_t kind; uint64_t value; }` (`:399-404`). `[VERIFIED: core/include/tendies64/t64_machine.h:399-404]`
- `T64_TRACE_RECORD_CAPACITY 256u` (`:53`).
- `t64_machine_trace_drain` copies whole records FIFO and returns the saturated drop count (`:1020-1023`).
- ROM header API: `t64_machine_rom_size` (`:648-649`), `t64_machine_rom_header` (`:655-657`), `t64_machine_profile` (`:665-666`). A new CIC observation must not be added here.
- `T64_STOP_GUEST_TICK` 1, `T64_STOP_INSTRUCTION_COUNT` 2, `T64_STOP_FRAME_EVENT_COUNT` 3; stop reasons 1..8 (`:202-213`). `T64_STOP_INSTRUCTION_COUNT` with value 1 is the clean "advance exactly one retirement" request.
- Profile descriptor struct (`:299-368`) includes `descriptor_version`, `machine_model_version`, `state_serialization_version`, all policy text fields and the three boot digests plus `hle_seed_reset_version`.

### CPU/scheduler (`core/t64_cpu.c`, `core/t64_scheduler.c`)

- `t64_cpu_translate` accepts canonical KSEG0/KSEG1 `0x80000000..0xBFFFFFFF` and masks `0x1fffffff` (`:209-230`). `[VERIFIED: core/t64_cpu.c:227]`
- `decode_region` returns `SP_DMEM` for physical `0x04000000..0x04001000`, so `0xA4000040` fetches from `machine->sp_dmem + 0x40` (`core/t64_bus.c:120-121`, `:308-313`).
- Retirement emission: `t64_trace_emit(machine, machine->tick, T64_TRACE_DEVICE_MACHINE, T64_TRACE_KIND_CPU_RETIREMENT, ((uint64_t)pc << 32) | (uint64_t)opcode)` after the PC/PC-full update and counters (`:2589-2591`). `[VERIFIED: core/t64_cpu.c:2589-2591]`
- `t64_cpu_step` returns `T64_STATUS_RESOURCE_EXHAUSTED` if the CPU is already stopped; unsupported/exception paths may stop before a retirement (`:2156-2163`, `:2571-2580`).
- `dispatch_front` sets `machine->tick = event.tick` before the handler (`:382`), so the retirement record tick is the event tick.
- `advance_counter_bound` with `T64_STOP_INSTRUCTION_COUNT` dispatches until `instruction_count` reaches the request; at tick 1 the first retirement makes `instruction_count == 1` (`:511-575`).

### Version/tuple plumbing (the largest integration risk)

The core selects capabilities by **exact (machine_model_version, state_serialization_version) tuples**, not by profile id. A new 23/28 tuple does not inherit anything automatically.

- `t64_has_si_v27_profile` is the exact tuple 14/22/27 (`core/t64_internal.h:1423-1427`). `[VERIFIED: core/t64_internal.h:1423-1427]`
- `t64_has_vr4300_cpu_state` includes model/state pairs 3/9, 4/10, 5/11, 6/12, 7/13, 8/13, plus the RDP/VI family (`core/t64_internal.h:1766-1781`). `[VERIFIED: core/t64_internal.h:1766-1771]`
- `t64_has_t1_policy` and `t64_has_rdram_protocol_policy` likewise key on model/state or the RDP/VI family (`:1783-1798`).
- `t64_has_cpu_compat_policy`, `t64_has_cpu_compat_extension_policy`, `t64_has_rsp_functional_profile` key on model/state or the RDP/VI family (`:1800-1831`).
- `t64_has_rdp_vi_profile`, `t64_has_rdp_triangle_profile`, `t64_has_rdp_depth_profile` enumerate model/state pairs (`:1663-1764`).
- The descriptor 14 macro ends with `descriptor_version = 14u`, `machine_model_version = 22u`, `state_serialization_version = 27u` (`core/t64_machine.c:1325-1327`). `[VERIFIED: core/t64_machine.c:1325-1327]`
- Descriptor-version enumerations that a new version 15 must join: `profile_fields_are_valid` (`core/t64_machine.c:2127-2230`, version lists 5..14, 7..14, 8..14, 10..14, 11..14, 12..14) and `write_profile` (`:2272-2418`, same nested version lists). There are ~30 `descriptor_version !=/== 14u` sites in `core/t64_machine.c` and `core/t64_internal.h`.
- State 27 support is explicitly registered; there is no state 28 row: `state_container_version_for` maps only 27/26 to v3/v2 (`core/t64_state.c:124-129`); `state_version_registered` accepts 25/26/27 only (`:3000-3009`). `t64_machine_state_export` refuses profiles outside `t64_has_si_profile` (`:437-443`). A state-28 profile without new code will have state export/import refuse and will not have a v28 digest domain. `[VERIFIED: core/t64_state.c:124-129,3000-3009]`
- `docs/spec/profile-membership-sites.txt` is generated by `scripts/list-membership-sites.py` and gated by `repo.si-membership-sites`; every body mentioning a version field or family predicate is listed. Adding a predicate such as `t64_has_retail_profile` requires adding its token to `MEMBERSHIP_TOKENS` in that script and regenerating the file.
- `scripts/check-test-inventory.sh` pins the exact CTest name set per preset; every new test name must be added to the appropriate baseline list.

### PIF window (`core/t64_bus.c`)

`[VERIFIED: core/t64_bus.c:174-187]`: the Phase 17 profile alone models the 64-byte PIF RAM window `0x1FC007C0..0x1FC007FF`; the PIF ROM half `T64_PIF_BASE..T64_PIF_END` is `T64_BUS_REGION_UNSUPPORTED` for every profile. A retail IPL3 that reads `0xBFC007E4` before the first retirement would fault on that read; the first instruction itself does not. Phase 23 will likely need PIF-RAM for the retail profile; Phase 22 should record this as a known next boundary rather than silently widening the bus.

### Build and invocation

- Root CMake auto-includes `tools/*/CMakeLists.txt` (`CMakeLists.txt:27-36`), so `tools/retail-probe/CMakeLists.txt` needs no root edit.
- Core tests are plain C executables linked to `t64_core`; white-box tests include `core/t64_internal.h` (e.g., `core/tests/test_boot_entry.c:1-9`). Fixture tests depend on a custom target and receive paths through environment variables (e.g., `T64_TEST_IPL3_PATH`, `T64_BOOT_FIXTURES_DIR`; `core/CMakeLists.txt:765-791`).
- Existing fixture builders write into `build/fixtures/` and are registered as custom commands/targets (`core/CMakeLists.txt:169-204` for boot fixtures; the pattern repeats for title/composite/phase09 builders). The synthetic retail fixture should follow that pattern but **not** depend on `build/fixtures/ipl3_compat.z64` or the network.
- Runner ROM input is fd-based: the supervisor/child uses `read(fd, ...)` (`runner/t64_real.c:260-273`) and verifies identity by size/hash, not by a path passed to the guest. The probe should read fd 0 and never accept a path argument.

### Test patterns (representative)

- `core/tests/test_rom_admission.c`: tracks allocations/releases, builds canonical images, encodes byte orders, and asserts a refused admission leaves machine storage and allocator counts unchanged (`:16-100`, `check_refused_admission_unchanged`).
- `core/tests/test_phase17_admission.c`: hashes machine storage + image/video/audio storage, snapshots trace count/drop count, and checks every refusal leaves the digest, allocator counts and outputs unchanged.
- `core/tests/test_boot_entry.c`: includes `../t64_internal.h`, defines `IPL3_ENTRY_PC UINT32_C(0xa4000040)`, `IPL3_DMEM_OFFSET 0x40`, and mutates every boot/digest-bearing field to prove digest sensitivity.
- Use `T64_CHECK`/`T64_CHECK_INT` from `t64_test.h`; one executable per suite, one `add_test` name per case where a parameter selects the case.

## Architecture Patterns

### System architecture (data flow)

```
T64_RETAIL_ROM (env, local only)
        |
        v
check-retail-boot.sh  --pipe stdin-->  retail-probe (host tool)
        |                                    |
        |                                    +--> read fd 0 (bounded <= 64 MiB + 1)
        |                                    |
        |                                    +--> core: t64_machine_create(retail profile)
        |                                    |       |
        |                                    |       +--> trace_set_enabled(true)
        |                                    |       +--> admit_rom(bytes)
        |                                    |               |
        |                                    |               +--> preflight: len/alignment/disjoint
        |                                    |               +--> retail predicate: size set, dest 'E', CRC-32 CIC
        |                                    |               +--> candidate alloc + normalize + header parse + SHA-256
        |                                    |               +--> reset_guest_state -> prepare_retail_entry
        |                                    |                       |
        |                                    |                       +--> copy [0x40,0x1000) -> DMEM 0x40
        |                                    |                       +--> seed GPRs/CP0, PC=0xA4000040
        |                                    |                       +--> emit CPU_ENTRY (tick 0)
        |                                    |                       +--> schedule CPU event tick 1
        |                                    |               +--> emit ROM_ADMITTED
        |                                    +--> advance(instruction count = 1) -- tick 1 -- CPU_RETIREMENT
        |                                    +--> drain trace; first CPU_ENTRY + first CPU_RETIREMENT
        |                                    +--> print one sanitized JSON line
        v
.planning/local/retail/<receipt>.json  (ignored; no path/title/digest)
```

### Recommended project structure

```
tools/retail-probe/
├── CMakeLists.txt
└── t64_retail_probe.c          # fd 0 reader, admit, bounded advance, trace drain, JSON line
scripts/
├── build-retail-fixture.py     # deterministic synthetic .z64 generator (no network)
└── check-retail-boot.sh        # T64_RETAIL_ROM -> stdin -> probe -> ignored receipt
core/tests/
├── test_retail_admission.c     # predicate/refusal/transaction tests (injected table)
├── test_retail_boot.c          # synthetic fixture -> first (pc, opcode, tick)
└── test_retail_profile.c       # descriptor/version/predicate/hash pins
```

### Pattern 1: Prepared retail entry (mirror the existing VR4300 seed)

**What:** A new `prepare_retail_entry` copies the ROM's own `[0x40,0x1000)` to DMEM `0x40`, sets `boot.entry_pc = 0xA4000040`, seeds s3..s7 and CP0/cache/device policy, emits `CPU_ENTRY`, and schedules the first CPU event. This is `prepare_openipl3_vr4300_entry` with the ROM's own payload instead of the pinned asset, and with the CIC label stored outside the digest if the probe needs it.

**When to use:** Every retail admission and every retail `t64_machine_reset`.

**Existing reference (not proposed code):** `core/t64_machine.c:2482-2505` and `:2575-2607`.

### Pattern 2: Transactional retail validation before allocation

**What:** In `t64_machine_admit_rom`, after the profile-digest recheck, add a retail branch that calls `t64_rom_input_preflight` and then the retail predicate before `t64_rom_candidate_prepare`. Return `T64_STATUS_INVALID_ROM` on every malformed/truncated/wrong-region/unknown-CIC case.

**When to use:** Public admission and reset.

**Existing reference:** `core/t64_machine.c:3462-3494`.

### Pattern 3: Internal table-parameter seam for tests

**What:** Put the CIC classifier in an internal function that takes a caller-supplied table. The public admission path passes the five-entry production table. Tests (which already include `core/t64_internal.h`) pass an authored one-entry table whose CRC is computed independently (Python `binascii.crc32` or a known-answer vector). The public path is never test-configurable.

**When to use:** Positive synthetic-fixture admission in tests. Do not add a `T64_CORE_TESTING` macro to the single production core build; the repo's established test seams are white-box internal calls or separately compiled twins (`t64_verified_input_test`, `t64-base-diagnostic-controls`, `t64-runner-test`), and there is no existing `T64_CORE_TESTING` macro in the core.

### Anti-patterns to avoid

- **Writing a boot-info block at DMEM `0x40`:** it overwrites the first IPL3 instruction.
- **Using `0x80000400` as the IPL3 entry:** it is the header Boot Address (game entry).
- **Treating `N` at `0x3B` as the region:** it is the Game Pak category.
- **Adding descriptor 15 without adding it to `profile_fields_are_valid`/`write_profile`:** the profile hash serialization will omit fields or reject empty ones inconsistently.
- **Adding model/state 23/28 without adding the tuple to every capability predicate:** the profile will silently run the legacy CPU path.
- **Reading the ROM by path in the probe or printing any derived hash:** violates PRIV-01.
- **Committing a `.z64` or a long byte literal:** rights-scan denies the extension and flags 256+ byte-literal runs.
- **Depending on the pinned libdragon IPL3 asset for the retail fixture:** breaks CI independence and mixes open-IPL3 content into a retail-shaped fixture.

## Don't Hand-Roll

| Problem | Don't Build | Use Instead | Why |
|---------|-------------|-------------|-----|
| ROM order detection/normalization | New parser | `core/t64_rom.c` `detect_order`/`normalize_image` | Existing, tested, handles `.z64/.n64/.v64`. |
| Transactional admission | New swap/rollback | `t64_rom_candidate_prepare` + existing admit order | Allocation/release and disjoint-storage rules already proven. |
| Profile identity/hash/serialization | New registry | `t64_profile_lookup`, `t64_profile_hash`, `t64_profile_serialize` | Versioned canonical serialization; downstream evidence depends on it. |
| Progress observation | New API/status | Existing `CPU_ENTRY`/`CPU_RETIREMENT` trace | Observer-only, outside the digest, no ABI change. |
| Tick scheduling | New loop | `t64_cpu_schedule` + `t64_machine_advance` | Deterministic; first retirement at tick 1. |
| SHA-256 content digest | New hash | `t64_sha256` | Already used by admission. |
| PII/rights checks | New scanners | `scripts/pii-scan.sh`, `scripts/rights-scan.sh`, `scripts/check-provenance.sh` | Existing gate checks and waiver rules. |
| Test registration/inventory | Ad-hoc test runner | CTest + `scripts/check-test-inventory.sh` | The gate fails on an unlisted test. |
| Fixture build | New build system | CMake custom commands/targets under `build/fixtures` | Existing pattern; build-only, ignored. |

**Key insight:** Phase 22 is largely a wiring/predicate phase. The only genuinely new algorithms are CRC-32 (a few lines) and the synthetic fixture generator. Everything else already exists and is pinned.

## Common Pitfalls

### Pitfall 1: Confusing the IPL3 entry with the game Boot Address
**What goes wrong:** The plan copies IPL3 to RDRAM `0x400` and starts at `0x80000400`, records a first instruction from a non-hardware state, and cannot reconcile "the ROM's own IPL3" with the DMEM copy that the existing core and documentation describe.
**Why it happens:** `0x80000400` is the most common header Boot Address and appears in many game discussions.
**How to avoid:** Use `0xA4000040` for the IPL3 entry; keep `0x80000400` only as the synthetic header's `0x08` value. Cite `docs/spec/boot-limits.md:17-19` and `core/t64_machine.c:2482-2505`.
**Warning signs:** A plan task says "copy IPL3 into RDRAM"; a test expects `entry_pc == 0x80000400`.

### Pitfall 2: Writing DMEM `0x40` twice
**What goes wrong:** The entry copies IPL3 to DMEM `0x40` and then a "boot-info block" write overwrites the first instruction, producing a wrong/stalled run.
**How to avoid:** Do not write a DMEM boot-info block. If PIF state is modeled, use PIF-RAM `0x1FC007E4` (and note it is currently gated to Phase 17).
**Warning signs:** A `memcpy(machine->sp_dmem + 0x40, ...)` after the IPL3 copy.

### Pitfall 3: Region check accepts every Game Pak
**What goes wrong:** `game_code[0] == 'N'` is true for US, PAL and Japanese Game Paks; the "wrong-region refused" control fails to refuse a PAL ROM.
**How to avoid:** Check `game_code[3] == 'E'` (destination) and `game_code[0] == 'N'` (Game Pak).
**Warning signs:** A PAL synthetic header (`NxxP`) is admitted.

### Pitfall 4: New descriptor version without the serialization lists
**What goes wrong:** Descriptor 15 is looked up and created, but `write_profile`/`profile_fields_are_valid` do not include 15 in the version lists; the hash omits the RDP/VI/si policy fields or accepts empty text, and the pinned hash is not what a reviewer expects.
**How to avoid:** Add 15 to every `5..14`/`7..14`/`8..14`/`10..14`/`11..14`/`12..14` list in both functions; populate unused policy text with explicit non-empty values; pin the new hash.
**Warning signs:** `t64_profile_hash` succeeds with empty policy fields; the new profile hash changes when an unused policy string changes.

### Pitfall 5: New model/state tuple without capability predicates
**What goes wrong:** The retail machine is created but `t64_has_vr4300_cpu_state` / `t64_has_t1_policy` / `t64_has_rdram_protocol_policy` / CPU-compat predicates are false, so it runs the legacy CPU path and the prepared seed does not behave as the si-v3 family.
**How to avoid:** Use `docs/spec/profile-membership-sites.txt` and `scripts/list-membership-sites.py --print` as the checklist; add 23/28 wherever 22/27 appears for the capabilities the profile needs; add tests that assert each predicate true/false.
**Warning signs:** `semantic_policy_version == 1` on the retail machine; `ri_select == 1` when a T1/RDRAM protocol path was intended.

### Pitfall 6: Forged descriptor accepted
**What goes wrong:** `t64_machine_create` has explicit id/tuple gates for descriptors 12/13/14; a new descriptor 15 without a gate lets a caller construct arbitrary policy text under any id.
**How to avoid:** Add `profile->descriptor_version == 15u && !has_retail_profile_id(profile) -> T64_STATUS_INVALID_ARGUMENT`, and make `is_retail_profile` verify the canonical hash like `is_phase17_profile`.
**Warning signs:** `t64_machine_create` succeeds with a hand-built descriptor 15 whose id is not the retail id.

### Pitfall 7: State 28 is declared but unsupported
**What goes wrong:** The descriptor says state 28; `t64_machine_state_export` refuses (not a si profile) and `state_version_registered` has no 28 row, so any later state work is blocked and a reviewer flags the hollow version.
**How to avoid:** Decide explicitly: either implement state 28 as a copy of the v27 digest/container path (and add the registry row/domain) or document why Phase 22 does not export state. Prefer implementing the digest domain if the profile is in the device family.
**Warning signs:** A test calls `t64_machine_state_export` on retail and gets `INVALID_ARGUMENT`; `t64_digest_stream` has no v28 branch.

### Pitfall 8: Inventory/membership gate failures
**What goes wrong:** New tests are registered but not in `scripts/check-test-inventory.sh`; a new predicate token is added but `docs/spec/profile-membership-sites.txt` is stale.
**How to avoid:** Update both in the same commit that adds the site/test; run `scripts/list-membership-sites.py --check docs/spec/profile-membership-sites.txt` and `scripts/check-test-inventory.sh --preset gate` before the full gate.
**Warning signs:** `repo.si-membership-sites` or `test-inventory` reports one unexpected/missing name.

### Pitfall 9: Privacy leaks in the probe/script
**What goes wrong:** The script echoes `$T64_RETAIL_ROM`, `set -x` prints it, or the probe prints the title/game code/digest; the receipt under `.planning/local/` is not ignored and gets committed.
**How to avoid:** Read stdin only; never accept/print a path; no `set -x`; `umask 077`; add `.planning/local/` to `.gitignore`; run `scripts/pii-scan.sh --tree` before committing.
**Warning signs:** A receipt contains an absolute path; `git status` shows `.planning/local/`.

### Pitfall 10: Cross-contaminating the CIC table
**What goes wrong:** To make the synthetic fixture pass the public path, the plan adds a synthetic/known value to the production table or crafts bytes matching a real checksum target.
**How to avoid:** Keep the production table to the five published values; use an internal table-parameter seam in tests; assert the public path refuses the synthetic fixture (unknown CIC) as a control.
**Warning signs:** A sixth entry in the production table; a test ROM with a brute-forced CRC.

### Pitfall 11: First-instruction tick assumptions
**What goes wrong:** The test expects tick 0, or repeatedly advances to tick 1 without accounting for the current tick.
**How to avoid:** Expect tick 1; use `T64_STOP_INSTRUCTION_COUNT` value 1 from a freshly admitted machine (instruction count 0), or advance by one tick from the current tick.
**Warning signs:** An empty trace at bound 0; `TIME_REVERSED`/`LIMIT_REVERSED`.

### Pitfall 12: Network/private dependency in the synthetic fixture
**What goes wrong:** The fixture builder follows `build-boot-fixtures.sh` and downloads the libdragon asset; CI has no network and the fixture mixes open-IPL3 content.
**How to avoid:** Generate the stub from committed data only; no `curl`; no `ipl3_compat.z64` dependency.
**Warning signs:** The fixture target has a URL or a `fixtures/boot-contract.json` dependency.

### Pitfall 13: Wrong checksum algorithm
**What goes wrong:** The plan implements the IPL3 1 MiB ROM checksum (seed + magic over `[0x1000,0x101000)`, header `0x10`) instead of the identification CRC-32 over `[0x40,0x1000)`.
**How to avoid:** Implement the reflected CRC-32 with poly `0xEDB88320`, init/final `~0`, over exactly `0xFC0` bytes; test the known vector CRC32("123456789") == `0xCBF43926`.
**Warning signs:** A seed/magic table in the classifier; a checksum that changes when game data changes.

## Code Examples (existing verified excerpts, not proposed code)

### Existing prepared entry (the pattern to mirror)

`[VERIFIED: core/t64_machine.c:2482-2505]`:

```c
  machine->boot.source_offset = UINT32_C(0x40);
  machine->boot.payload_length = UINT32_C(0xfc0);
  machine->boot.dmem_offset = UINT32_C(0x40);
  machine->boot.entry_pc = UINT32_C(0xa4000040);
  ...
  (void)memcpy(machine->sp_dmem + machine->boot.dmem_offset,
               image + machine->boot.source_offset,
               machine->boot.payload_length);
  ...
  machine->cpu.pc = machine->boot.entry_pc;
```

### Existing CPU_ENTRY emission

`[VERIFIED: core/t64_machine.c:2570-2571]`:

```c
  t64_trace_emit(machine, machine->tick, T64_TRACE_DEVICE_MACHINE,
                 T64_TRACE_KIND_CPU_ENTRY, machine->cpu.pc);
```

### Existing CPU_RETIREMENT emission

`[VERIFIED: core/t64_cpu.c:2589-2591]`:

```c
  t64_trace_emit(machine, machine->tick, T64_TRACE_DEVICE_MACHINE,
                 T64_TRACE_KIND_CPU_RETIREMENT,
                 ((uint64_t)pc << 32) | (uint64_t)opcode);
```

### Trace record shape

`[VERIFIED: core/include/tendies64/t64_machine.h:399-404]`:

```c
typedef struct {
  uint64_t tick;
  uint32_t device;
  uint32_t kind;
  uint64_t value;
} t64_trace_record;
```

## State of the Art

| Old/Naive Approach | Current Correct Approach | When Changed | Impact |
|--------------------|--------------------------|--------------|--------|
| "IPL3 starts at `0x80000400`" | IPL3 starts at DMEM `0x40` (`0xA4000040`); `0x80000400` is the game Boot Address | Documented in n64brew IPL/ROM Header | Determines the first-instruction PC and the DMEM copy. |
| "Boot info block in DMEM `0x40`" | PIF-RAM `0x24..0x27` pre-IPL3; RDRAM `0x80000300` post-IPL3; DMEM `0xA4000000` only for libdragon | n64brew PIF/IPL + libdragon README | Avoids overwriting IPL3. |
| "Region byte `N` at `0x3B`" | Category at `0x3B`, destination at `0x3E` | n64brew ROM Header | Correct US/PAL refusal. |
| CRC over full ROM | CRC-32 over `[0x40,0x1000)` for CIC identification | Published tool/table | Five constants and no protected code. |
| Tick-0 retirement | First event at tick 1 | Core schedule interval 1 | Correct expected tick. |

## Runtime State Inventory

Not a rename/refactor/migration phase. Omit. (The only stateful artifacts are the ignored local receipt and build-tree fixture, both new.)

## Assumptions Log

| # | Claim | Section | Risk if Wrong |
|---|-------|---------|---------------|
| A1 | Nintendo IPL3 entry registers are s3=ROM type, s4=TV type, s5=reset type, s6=CIC seed, s7=IPL2 version. | F10 | Low for Phase 22 (first instruction fetch is independent); medium for Phase 23 behavior. Verify or record as a chosen software input. |
| A2 | 48 MiB is an acceptable accepted length. | F4 | Low (permissive), but weakens "canonical" wording. |
| A3 | A real Nintendo IPL3's first word is a supported VR4300 instruction that retires. | F6, BOOT-11 | Medium; if unsupported, the local retail run is recorded as a stall, which the CONTEXT already permits. |
| A4 | Any canonical US retail Game Pak's IPL3 matches one of the five CRC values. | F11 | Low; unknown values are refused by design. |
| A5 | The public path can remain production-table-only while tests use an internal table parameter. | Pattern 3 | Low; this is a design choice consistent with white-box tests. |
| A6 | The existing `CPU_ENTRY` record is emitted once per boot preparation and is the first record. | F7 | Low; verified in `prepare_vr4300_software_seed`, but the retail entry must emit it too. |
| A7 | 12 MiB/24 MiB retail dumps are exactly 12/24 MiB (not padded). | Standard Stack/Pitfalls | Medium; strict canonical length may refuse some padded dumps. The CONTEXT chose strict refusal. |

## Open Questions

1. **Must resolve: IPL3 entry address.**
   - What we know: Primary docs and the repo's own open-IPL3 contract use DMEM `0x40` / `0xA4000040`; `0x80000400` is the header Boot Address (game entry).
   - What's unclear: Whether the locked CONTEXT wording is a deliberate new (non-hardware) HLE model or a conflation.
   - Recommendation: Keep the locked intent but implement the hardware-faithful DMEM entry; record the CONTEXT correction with `docs/spec/boot-limits.md:17-19` and n64brew citations. If the owner insists on RDRAM `0x400`, it is a different boot model and the phase goal wording must change; do not silently do both.

2. **Must resolve: US region field.**
   - What we know: `0x3B` is the category; `0x3E` is the destination (`E` = North America).
   - Recommendation: Implement `game_code[0] == 'N' && game_code[3] == 'E'`; keep the refusal control.

3. **Must resolve: 48 MiB.**
   - What we know: Not a documented standard size.
   - Recommendation: Drop it or document it as an accepted superset; do not call it canonical.

4. **Must resolve: descriptor 15 / model 23 / state 28 scope.**
   - What we know: Capability predicates key on model/state tuples; state 28 has no registry/digest/container row; descriptor version lists are explicit.
   - Recommendation: Budget a dedicated family-plumbing plan. Add `t64_has_retail_profile`, add (23,28) to the same predicates as (22,27) for the reused device family, add descriptor 15 to all serialization/validation lists, add create-time gating, add the state-28 digest/container path or explicitly document refusal, and update `profile-membership-sites.txt`. The cheaper alternative (descriptor 15 with the existing 22/27 tuple) inherits all predicates/state support but conflicts with the locked 23/28 decision; surface it to the orchestrator before planning.

5. **Boot-info seeding.**
   - What we know: No DMEM `0x40` block; PIF-RAM and RDRAM `0x80000300` are the documented locations.
   - Recommendation: Do not seed a DMEM block. Reuse the prepared s3..s7 values as recorded software inputs; optionally initialize PIF-RAM only if the Phase 23 scope requires it. The synthetic stub should read the DMEM entry word (its own first instruction) rather than an invented block.

6. **CIC table rights/provenance.**
   - What we know: Five published 32-bit checksums, no code; the rights policy bans protected boot data and says a hash does not grant rights.
   - Recommendation: Treat the five constants as published identifiers, cite n64dev/n64brew in a comment, and keep no IPL3 bytes/PIF data. If the owner's rights reading forbids even these, the position must be resolved before planning because classification is a locked requirement.

7. **Full device family vs minimal CPU tuple.**
   - What we know: The CONTEXT says reuse the `hle-pif+open-ipl3` device family; Phase 22 only needs the CPU for one instruction.
   - Recommendation: For Phase 22, enable what the first instruction needs (VR4300 state, T1, RDRAM protocol, CPU-compat as chosen) and record the device boundary; Phase 23 can extend the tuple/predicates. If the full family is required now, plan the full 23/28 plumbing.

## Environment Availability

| Dependency | Required By | Available | Version | Fallback |
|------------|-------------|-----------|---------|----------|
| CMake | Build/gate | Yes | 4.4.3 (>= 3.25 required) | — |
| Ninja | Build/gate | Yes | 1.13.2 | Unix Makefiles (single-config required) |
| C compiler | Core/tests/tools | Yes | Apple clang 21.0.0 | gcc/clang on CI |
| Python 3 | Fixture generator, scripts | Yes | 3.15.2 | — |
| jq | Existing fixture/quality scripts | Yes | 1.7.1 | — |
| shasum/sha256sum | Fixture/digest scripts | Yes | 6.02 | gnu sha256sum |
| git | Build identity/scripts | Yes | 2.41.0 | — |
| MIPS Binutils 2.45 | Only if the fixture uses the existing assembler path | Not probed in this session; built by `scripts/build-boot-fixtures.sh` | — | Python byte generator (recommended for the retail fixture) |
| Retail ROM | Local probe run only | Owner-held, not in CI | — | No CI run; tests use the synthetic fixture and injected table |

**Missing dependencies with no fallback:** none for the code/build/test path.
**Missing dependencies with fallback:** the retail ROM (local-only by design); MIPS Binutils (avoid by generating the fixture in Python).

## Validation Architecture

### Test Framework

| Property | Value |
|----------|-------|
| Framework | CTest 3.25+ / CMake; plain C test executables with `t64_test.h` |
| Config file | `CMakePresets.json` (gate preset), `core/CMakeLists.txt` registrations |
| Quick run command | `ctest --preset gate -R '^(unit\.core\.retail|harness\.retail|repo\.(si-membership-sites|test-inventory))'` (adjust names to the new registrations) |
| Full suite command | `scripts/gate.sh` or `cmake --workflow --preset gate` |

### Phase Requirements -> Test Map

| Req ID | Behavior | Test Type | Automated Command | File Exists? |
|--------|----------|-----------|-------------------|-------------|
| BOOT-10 | CRC-32 known-answer + classifier table lookup | unit | `ctest --preset gate -R '^unit\.core\.retail\.(crc|cic)'` | ❌ Wave 0 |
| BOOT-10 | Retail predicate: canonical length, destination `E`, category `N`, unknown CIC, truncation, oversize, odd length, overlapping storage -> `INVALID_ROM`, state/allocator unchanged | unit | `ctest --preset gate -R '^unit\.core\.retail\.admission'` | ❌ Wave 0 |
| BOOT-10 | Public path refuses the synthetic fixture (unknown CIC in production table) | unit | same | ❌ Wave 0 |
| BOOT-10 | Descriptor 15/model 23/state 28 lookup, canonical hash pin, create gating, capability predicate matrix, old-profile hashes unchanged | unit | `ctest --preset gate -R '^unit\.core\.retail\.profile'` | ❌ Wave 0 |
| BOOT-11 | Synthetic fixture: entry `0xA4000040`, first `pc == 0xA4000040`, first opcode == authored word, first tick == 1, DMEM copy and post-retirement RDRAM effect | integration | `ctest --preset gate -R '^unit\.core\.retail\.boot'` | ❌ Wave 0 |
| BOOT-11 | Bound: no retirement -> stalled (guest tick bound and host deadline); exactly one retirement at instruction-count 1 | integration/unit | same | ❌ Wave 0 |
| BOOT-10/11 | Probe/script privacy: stdin use, no path in receipt, ignored directory, unset-env refusal, restrictive permissions | harness | `ctest --preset gate -R '^harness\.retail'` | ❌ Wave 0 |
| PRIV-01 (guard) | `.planning/local/` ignored; no `.z64` committed; no path/title/digest in receipt | repo/harness | `sh scripts/pii-scan.sh --tree` + `sh scripts/rights-scan.sh` + script selftest | Existing scanners; add assertions |
| All | Test inventory exact | repo | `sh scripts/check-test-inventory.sh --preset gate` | Existing; update baseline |
| All | Membership sites exact | repo | `python3 -B scripts/list-membership-sites.py --check docs/spec/profile-membership-sites.txt` | Existing; regenerate |

### Sampling Rate
- **Per task commit:** the focused retail CTest regex plus `sh -n` on the new shell script and the CRC/profile unit tests.
- **Per wave merge:** `ctest --preset gate` (or `scripts/gate.sh`) plus `scripts/pii-scan.sh --tree` and `scripts/rights-scan.sh`.
- **Phase gate:** full `scripts/gate.sh` green before `/gsd-verify-work`; the retail probe/script's real-ROM run is a local owner action, not a CI gate.

### Wave 0 Gaps
- [ ] `core/tests/test_retail_admission.c` — CRC known-answer, classifier, predicate/refusal/transaction matrix (injected table), public-path refusal control.
- [ ] `core/tests/test_retail_boot.c` — synthetic fixture -> first `(pc, opcode, tick)`, DMEM copy, stall/bound.
- [ ] `core/tests/test_retail_profile.c` — descriptor 15/model 23/state 28 identity, hash pin, create gating, predicate matrix; old profile hashes unchanged.
- [ ] `scripts/build-retail-fixture.py` + CMake custom command/target into `build/fixtures/` (no network, no pinned IPL3 asset).
- [ ] `tools/retail-probe/CMakeLists.txt` + `t64_retail_probe.c`.
- [ ] `scripts/check-retail-boot.sh` + privacy selftest; `.planning/local/` in `.gitignore`.
- [ ] `scripts/check-test-inventory.sh` baseline entries; `docs/spec/profile-membership-sites.txt` regeneration; `MEMBERSHIP_TOKENS` addition if a new predicate is introduced.

## Security Domain

`security_enforcement` is not explicitly disabled; the section is included.

### Applicable ASVS Categories

| ASVS Category | Applies | Standard Control |
|---------------|---------|-----------------|
| V2 Authentication | No | Local-only tool, no network/auth. |
| V3 Session Management | No | No sessions. |
| V4 Access Control | Yes (local boundary) | Retail profile not exposed in host CLI/docs; probe reads fd 0; receipt ignored; no path printed. |
| V5 Input Validation | Yes | ROM length/alignment/size-set, header, category/destination, CIC CRC, transactional refusal before allocation; bound stdin read at 64 MiB + 1. |
| V6 Cryptography | Yes (existing) | Reuse `t64_sha256` for content digest; CRC-32 is identification, not security; never hand-roll SHA-256. |

### Known Threat Patterns for This Stack

| Pattern | STRIDE | Standard Mitigation |
|---------|--------|---------------------|
| Malformed/truncated ROM drives out-of-bounds parse | Tampering / DoS | Existing preflight (length/alignment/disjoint) + retail size-set and CRC before any parse beyond the header. |
| Oversized stdin causes unbounded allocation | DoS | Probe reads at most `64 MiB + 1`, refuses larger before creating the machine. |
| Path/title/hash leaked into a committed file | Information Disclosure | Probe prints only labels and guest values; receipt path ignored; PII scan before commit. |
| Protected IPL3/PIF bytes embedded in source or fixture | IP/legal | Table contains five 32-bit values only; fixture stub authored and generated into `build/`; rights-scan and review. |
| Symlink/TOCTOU on the ROM path | Tampering | Shell opens `T64_RETAIL_ROM` as stdin; probe never opens a path; no temp copy. |
| Host clock affects guest determinism | Repudiation/DoS | Guest tick bound is deterministic; host deadline only aborts and reports stalled. |
| A forged descriptor enables arbitrary policy text | Tampering | Create-time descriptor 15 id/tuple gate + canonical hash check. |

## Sources

### Primary (HIGH / CITED this session)
- `https://n64brew.dev/wiki/Initial_Program_Load` — IPL1/IPL2/IPL3 flow, ROM `0x40..0x1000` to DMEM, entry `0x04000040`, RDRAM self-copy `0x80000040`, game DMA to header `0x08`, RSP reset.
- `https://n64brew.dev/wiki/PIF-NUS` — secure boot sequence, PIF-RAM boot info `0x24..0x27` (`0xBFC007E4`), region/NMI, seed table, 6105 challenge, 6106 cipher.
- `https://n64brew.dev/wiki/ROM_Header` — header offsets `0x08` Boot Address, `0x10` 8-byte check code, `0x20` title, `0x3B` game code/category, `0x3E` destination, `0x3F` version, `0x40..0x1000` IPL3 (`0xFC0`).
- `https://n64brew.dev/wiki/CIC-NUS` — variant table, 6105/7105 RSP/challenge, 6106/7106 ciphered second half, NTSC/PAL pairings.
- `https://n64dev.org/n64crc.html` — CRC-32 over `[0x40,0x1000)`, poly `0xEDB88320`, init/final `~0`, five published values.
- `https://github.com/n64brew/libdragon` `boot/README.md` (read this session) — open-IPL3 DMEM `bootinfo_t`, register state undefined except `$sp`, compat-mode RDRAM `0x80000300` flags.

### Repository (VERIFIED this session)
- `core/t64_rom.c:58-198` — order detection, normalization, header parse, SHA-256, preflight, candidate allocation.
- `core/t64_machine.c:2127-2418` — profile validation/serialization version lists; `:2465-2706` — reset/prepare entry; `:3440-3526` — admission and refusal transaction.
- `core/include/tendies64/t64_machine.h:49-53,67-70,117,202-213,299-368,399-404,1020-1023` — header/status/trace/profile/stop/ROM API.
- `core/t64_internal.h:92-96,1423-1427,1663-1831` — header sizes, tuple predicates, capability gates.
- `core/t64_cpu.c:209-230,2089-2104,2156-2163,2589-2601` — translation, schedule, stop, retirement emission.
- `core/t64_scheduler.c:140-144,382,511-594` — reserve_after tick, dispatch tick, counter/time bounds.
- `core/t64_state.c:124-129,437-443,3000-3009` — container/state version registry and export gate.
- `core/t64_bus.c:86-190` — physical decode and PIF/PIF-RAM gates.
- `docs/spec/boot-limits.md:14-45` — open-IPL3 DMEM `0x40`, entry `0xA4000040`, seed values.
- `docs/spec/rdram-boot.md:14-31` — same copy/entry statement.
- `core/tests/test_rom_admission.c`, `test_phase17_admission.c`, `test_boot_entry.c` — admission/refusal/digest/boot test patterns.
- `CMakeLists.txt:24-39`, `core/CMakeLists.txt:169-204,765-791`, `runner/CMakeLists.txt:1-7`, `CMakePresets.json` — tool auto-glob, fixture targets, test environment, presets.
- `scripts/gate.sh`, `scripts/check-test-inventory.sh`, `scripts/list-membership-sites.py`, `scripts/pii-scan.sh`, `scripts/rights-scan.sh`, `docs/policy/rights-and-fixtures.md` — gate, inventory, membership and rights/PII controls.

### Secondary (MEDIUM / ASSUMED)
- Reverse-engineering wiki/search summaries for the s3..s7 register contract (`[ASSUMED]`).
- Wikipedia/retail size summaries for the 4/8/12/16/24/32/64 MiB tiers.
- Search-summary claims about cen64/ares PIF-RAM bit fields (`[ASSUMED]`, not used for Phase 22).

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — no new dependencies; all pieces already exist.
- Architecture: HIGH for repository wiring; MEDIUM for the boot contract because the locked CONTEXT entry address and region field conflict with the primary documentation.
- Pitfalls: HIGH — the address, DMEM-block, region and tuple-plumbing pitfalls are concrete and source-backed.
- CIC facts: HIGH for the CRC-32 algorithm/range/values; MEDIUM for the entry register contract (secondary source only).
- Privacy/rights: HIGH for the existing scanner behavior; the CIC-table rights reading remains a judgment call.

**Research date:** 2026-12-10
**Valid until:** 2027-01-09 (stable documentation, but re-check n64brew if the address discussion changes; the repository shapes should be re-read at plan time).
