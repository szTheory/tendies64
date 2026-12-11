# Phase 22: Retail admission and first guest instruction - Discussion Log

> **Audit trail only.** Do not use as input to planning, research, or execution agents.
> Decisions are captured in CONTEXT.md — this log preserves the alternatives considered.

**Date:** 2026-12-10
**Phase:** 22 - Retail admission and first guest instruction
**Areas discussed:** Retail profile identity and admission, HLE PIF boot and first
instruction, Local-only operation and evidence, Synthetic fixtures and tests
**Questions asked:** 0 (every remaining question was a reversible technical choice; the
hard-to-reverse choices were already fixed by BOOT-10, BOOT-11, PRIV-01, the v1.6 roadmap and
the owner's standing release/privacy direction)

---

## Retail profile identity and admission

| Option | Description | Selected |
|--------|-------------|----------|
| New registered id | Add `ntsc-cart-4m-retail-local-v1`, descriptor 15 / model 23 / state 28; existing ids unchanged | ✓ |
| Reuse the skeleton profile | Admit retail ROMs under `ntsc-cart-4m-skeleton` with a flag | |
| Separate build-only profile | Compile the profile only under a local build option | |

**User's choice:** Decided autonomously — the project convention is one registered id per
capability, and the addition is additive.

| Option | Description | Selected |
|--------|-------------|----------|
| Canonical sizes + US region | Accept {4,8,12,16,24,32,48,64} MiB and `N` game codes; refuse the rest | ✓ |
| Any 4-byte-multiple length | Accept 4 KiB..64 MiB and any region | |
| Header-only validation | Skip CIC and region checks in Phase 22 | |

**User's choice:** Decided autonomously — BOOT-10 names size, header, CIC and region as the
validation set; refusal is the safe default.

| Option | Description | Selected |
|--------|-------------|----------|
| Published checksum table | Five published 32-bit bootcode checksums, no code or firmware | ✓ |
| No CIC classification | Defer the boot variant to a later phase | |
| Copy another emulator's table | Import a table from an existing implementation | |

**User's choice:** Decided autonomously — the requirement asks for CIC validation; the table is
five constants and is reversible. Exact algorithm and values are verified against primary
documentation in research.

---

## HLE PIF boot and first instruction

| Option | Description | Selected |
|--------|-------------|----------|
| ROM IPL3 at 0x80000400 | HLE-copy ROM 0x40..0x1000 to RDRAM 0x400, seed boot info, enter there | ✓ |
| Reuse the pinned warm entry | Copy into DMEM and enter at 0xA4000040 as the open-IPL3 profiles do | |
| Start at the reset vector | Enter at 0xBFC00000 and model IPL1/IPL2 in software | |

**User's choice:** Decided autonomously — BOOT-10/11 require the ROM's own IPL3 through an HLE
boot path; the DMEM warm entry would not execute the retail IPL3 as on hardware.

| Option | Description | Selected |
|--------|-------------|----------|
| Existing trace records | First CPU_ENTRY + first CPU_RETIREMENT from the observer trace | ✓ |
| New public API member | Add a first-instruction field to the machine observation surface | |
| Runner-only log line | Parse the runner's text log for the first retirement | |

**User's choice:** Decided autonomously — the trace already carries `(pc << 32) | opcode` and a
tick, and it is observer-only.

| Option | Description | Selected |
|--------|-------------|----------|
| 1,000,000-tick bound | Stop at first retirement, hard guest bound plus wall-clock supervisor | ✓ |
| Unbounded until retirement | Run until an instruction retires with no guest bound | |
| Instruction-count bound | Add a per-instruction stop reason to the CPU | |

**User's choice:** Decided autonomously — a bound constant, and a stall must not be reported as a
pass.

---

## Local-only operation and evidence

| Option | Description | Selected |
|--------|-------------|----------|
| fd/stdin probe + ignored receipt | New local probe reads fd, prints sanitized JSON, script writes ignored receipt | ✓ |
| Path argument | Probe takes a ROM path and prints it in the result | |
| Tracked evidence file | Commit a sanitized receipt under `docs/evidence/` | |

**User's choice:** Decided autonomously — PRIV-01 and the owner's direction keep ROMs, paths,
hashes and logs out of Git and release assets.

---

## Synthetic fixtures and tests

| Option | Description | Selected |
|--------|-------------|----------|
| Authored retail-shaped `.z64` | Valid header, canonical size, authored 0xFC0-byte IPL3 stub | ✓ |
| Reuse the open-IPL3 fixture | Admit the existing 4 KiB fixture under the retail profile | |
| No synthetic boot | Test admission only and rely on the owner's ROM for the entry path | |

**User's choice:** Decided autonomously — the fixture must exercise admission, refusal and the
HLE entry without retail content.

| Option | Description | Selected |
|--------|-------------|----------|
| Test-only table injection | `T64_CORE_TESTING` seam supplies a synthetic CIC table | ✓ |
| Forge bytes to a real checksum | Construct synthetic bootcode matching a published checksum | |
| Skip CIC in tests | Disable CIC validation in the test build | |

**User's choice:** Decided autonomously — keeps real checksum targets out of test data and keeps
the production table clean.

---

## Decided autonomously

[auto] [Profile identity] — Q: "Reuse the skeleton profile or add a registered retail id?" → Selected: "Add `ntsc-cart-4m-retail-local-v1` with new descriptor/model/state versions." (reversible technical — additive and removable before release)
[auto] [Accepted set] — Q: "Which cartridge lengths and regions are admitted?" → Selected: "Canonical {4,8,12,16,24,32,48,64} MiB and US region only." (reversible technical — one predicate)
[auto] [CIC policy] — Q: "Classify CIC or skip it?" → Selected: "Classify with published checksum constants; refuse unknown." (reversible technical — five constants in one table)
[auto] [Entry point] — Q: "Enter at 0xA4000040 like the pinned warm entry, or at 0x80000400?" → Selected: "0x80000400 with an HLE PIF copy into RDRAM." (required by BOOT-10/11)
[auto] [First-instruction source] — Q: "New API or existing trace?" → Selected: "Existing CPU_ENTRY + CPU_RETIREMENT trace records." (reversible technical — observer-only)
[auto] [Run bound] — Q: "Tick bound?" → Selected: "1,000,000 guest ticks with a wall-clock supervisor." (reversible technical — a constant)
[auto] [Probe input] — Q: "Path argument or fd/stdin?" → Selected: "fd/stdin, no path in output." (reversible technical — the runner already avoids paths)
[auto] [Receipt location] — Q: "Tracked evidence file or ignored local file?" → Selected: "Ignored `.planning/local/retail/`." (PRIV-01)
[auto] [Fixture] — Q: "Reuse an existing fixture or author a retail-shaped one?" → Selected: "Author a synthetic retail-shaped `.z64` with an authored IPL3 stub." (reversible technical — test data)
[auto] [Test seam] — Q: "Craft bytes to match a real checksum or inject a test table?" → Selected: "`T64_CORE_TESTING` table injection." (reversible technical — test-only seam)
[auto] [Docs] — Q: "Document the profile publicly now?" → Selected: "No; Phase 23/24 own any published wording." (reversible technical — documentation is a later change)

## Post-Research Corrections (2026-12-10)

`22-RESEARCH.md` contradicted four pre-planning assumptions with primary documentation. The
orchestrator corrected `22-CONTEXT.md` before planning; no user decision was overridden.

| Assumption in this log | Correction | Source |
|------------------------|------------|--------|
| IPL3 enters at RDRAM `0x400` / PC `0x80000400` | IPL3 is loaded to RSP DMEM `0x40` and entered at `0xA4000040`; `0x80000400` is the header Boot Address at `0x08` | n64brew Initial Program Load / ROM Header; `docs/spec/boot-limits.md` |
| A PIF boot-info block is written at DMEM `0x40` | No such block exists pre-IPL3; DMEM `0x40` holds the first instruction | n64brew PIF-NUS / Initial Program Load |
| US region is `N` at `0x3B` | `0x3B` is the category (`N` = Game Pak); destination `E` at `0x3E` is North America | n64brew ROM Header |
| New model 23 / state 28 tuple | Reuse model 22 / state 27 with descriptor 15; the machine and state layout are identical to Phase 17, and a new state version would need a digest domain and container row Phase 22 does not need | `22-RESEARCH.md` F1-F5, open question 4 |

Also corrected: 48 MiB is not a documented canonical cartridge size and was dropped; the CIC
algorithm is IEEE CRC-32 (poly `0xEDB88320`, init/final `~0`) over `[0x40,0x1000)`; the first
retirement is at tick 1.

## Claude's Discretion

- Exact probe tool name and location, JSON member names, the post-research boot-info word
  layout, and the synthetic stub instruction sequence.

## Deferred Ideas

- Retail ROM loading in the packaged Steam Deck host.
- PAL/Japan region support.
- CIC 6105 special-case boot behavior.
- Save media, audio and VI behavior for retail titles.
- Public compatibility wording.
