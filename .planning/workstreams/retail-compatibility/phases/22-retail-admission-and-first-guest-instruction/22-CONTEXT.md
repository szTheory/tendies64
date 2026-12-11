# Phase 22: Retail admission and first guest instruction - Context

**Gathered:** 2026-12-10
**Status:** Ready for planning

<domain>
## Phase Boundary

Recognize and admit a canonical big-endian retail `.z64` under a new local-only retail profile,
enter the ROM's own IPL3 through an HLE PIF boot path, and execute and record the first guest
instruction (PC, opcode, guest tick) under a bounded run. Deliver an authored synthetic
`.z64` fixture that exercises admission, refusal and the HLE entry without any retail content.

This phase does not reach a VI frame, does not run the 37-title sweep, does not publish a claim,
and does not add retail-ROM loading to the packaged Steam Deck host. It does not distribute
PIF/IPL/firmware, and it does not commit any retail ROM, private path, hash or raw log.

</domain>

<decisions>
## Implementation Decisions

### Retail profile identity and admission
- Add a new registered profile id `ntsc-cart-4m-retail-local-v1` with descriptor version 15,
  machine model version 22 and state serialization version 27, alongside the existing
  `ntsc-cart-4m-*` ids. Existing ids and their descriptors stay byte-identical. — **Reversibility:** costly — registered profile ids are the public ABI identity and downstream evidence names them, but the addition is purely additive and a wrong name can still be corrected before any published result cites it.
- Model 22 / state 27 are reused deliberately: the retail machine is the same device family and
  state layout as the Phase 17 profile, and only the profile id, admission policy and boot entry
  differ. `t64_has_si_v27_profile` is widened to accept descriptor 15 as well as 14, and
  `t64_machine_create` gains the matching descriptor-15 id gate. This avoids a new state version,
  digest domain and container row that Phase 22 does not need. — **Reversibility:** costly — the
  widened predicate is shared by digest, state and RDP paths; it is pinned by tests.
- The profile reuses the existing NTSC / US / 4 MiB cartridge shape and the current
  `hle-pif+open-ipl3` device family. Its boot route text is `hle-pif+rom-ipl3` and its boot
  status text is `retail-first-instruction-local`, so the descriptor itself records that this
  profile runs the ROM's own IPL3 rather than the pinned open IPL3. — **Reversibility:** costly — boot_route/boot_status are part of the profile digest and any saved evidence names them.
- Admission requires: a recognized byte order (`.z64`, `.n64`, `.v64`, normalized to
  big-endian as today), a canonical cartridge length in {4, 8, 12, 16, 24, 32, 64} MiB,
  a US retail game code (`game_code[0] == 'N'` at offset 0x3B and destination `game_code[3] == 'E'`
  at offset 0x3E), a recognized CIC/boot variant, and the existing 4-byte-alignment and
  disjoint-storage rules. Every refusal returns the existing `T64_STATUS_INVALID_ROM` with state
  unchanged. — **Reversibility:** reversible — the accepted set is a predicate in one admission function.
- CIC/boot variant is classified by the published IEEE CRC-32 (reflected, polynomial
  `0xEDB88320`, initial and final `~0`) over ROM bytes `0x40..0x1000` (0xFC0 bytes). The
  classifier stores only the five published 32-bit values (`0x6170A4A1` 6101, `0x90BB6CB5`
  6102, `0x0B050EE0` 6103, `0x98BC2C86` 6105, `0xACC8580A` 6106) and a label; it embeds no
  IPL3 code, no PIF data and no firmware. Sources are recorded in `22-RESEARCH.md` (n64brew
  CIC-NUS / ROM Header, n64dev n64crc). — **Reversibility:** reversible — deleting the table
  returns the profile to header-only validation.
- Unknown CIC, non-US region, non-canonical length and truncation are refused rather than
  admitted with a warning. Refusal is the correct default for a local-only profile whose only
  claim is the first instruction. — **Reversibility:** reversible — a later phase can widen the
  accepted set under a new profile id.
- The retail profile is always compiled into the core (a profile is data, not a build option),
  so a later host or tool can select it. It is not listed in public docs, CLI help or the
  release artifact in this phase; the only consumer is a new local probe tool. — **Reversibility:** reversible — documentation and packaging are separate later changes.

### HLE PIF boot and first instruction
- The HLE boot performs what IPL1/IPL2 do before IPL3: copy ROM bytes `0x40..0x1000` into RSP
  DMEM at offset `0x40` and set PC to `0xA4000040`, which is how the VR4300 fetches the ROM's
  own IPL3 from DMEM. `0x80000400` is the ROM header Boot Address at offset `0x08` (the game
  entry IPL3 later jumps to), not the IPL3 entry; it is recorded but not followed. — **Reversibility:** costly — this entry contract is the profile's meaning and any saved first-instruction record is bound to it.
- No boot-info block is written into DMEM `0x40`: that address holds the first IPL3 instruction.
  The documented pre-IPL3 data lives in PIF-RAM `0x24..0x27` (`0xBFC007E4`), which the retail
  profile does not model in this phase. Entry registers (s3..s7 and CP0 state) reuse the
  existing prepared VR4300 seed; where the Nintendo register contract is not primary-sourced,
  the plan records the chosen values and their source as software inputs. — **Reversibility:** costly — seeded register values change guest behavior.
- The first instruction is recorded from the existing observer trace: the first
  `T64_TRACE_KIND_CPU_ENTRY` record supplies the entry PC and the first
  `T64_TRACE_KIND_CPU_RETIREMENT` record supplies `(pc << 32) | opcode` and the retirement tick.
  No new trace kind, status code or public API member is added for this. The first retirement is
  at tick 1, not tick 0. — **Reversibility:** reversible — the observer surface already exists and is observer-only.
- The bounded run advances in small steps and stops at the first retirement, with a hard guest
  bound of 1,000,000 ticks and a wall-clock supervisor. A run that reaches the bound without a
  retirement is recorded as stalled, not as a pass. — **Reversibility:** reversible — the bound is a constant.
- CIC 6105 is admitted for the first-instruction milestone like the other variants. If its
  different boot behavior prevents a first retirement, that outcome is recorded as a stall and
  left to a later phase; no special-case code is added in Phase 22. — **Reversibility:** reversible — a later profile or phase can add 6105 handling.

### Local-only operation and evidence
- A new local probe tool reads the ROM from a file descriptor or stdin (never a path argument),
  admits it under the retail profile, runs the bounded first-instruction check and prints one
  sanitized JSON line: profile id, admission status, CIC label, region label, entry PC,
  first PC, first opcode, first tick, retired/stalled, and the guest bound. It prints no path,
  no content digest and no title text. — **Reversibility:** costly — this JSON shape becomes the
  local receipt format that Phase 23 and the sweep extend, but it is not published.
- `scripts/check-retail-boot.sh` takes the ROM path only from `T64_RETAIL_ROM`, pipes the file
  to the probe, and writes the probe's JSON to an ignored local receipt under
  `.planning/local/retail/`. The script never echoes the path and never writes it into the
  receipt. `.planning/local/` is added to `.gitignore`. — **Reversibility:** costly — the
  privacy boundary is a project rule (PRIV-01), not a technical preference.
- No retail hash, title string or raw log is written to any tracked file. The in-memory content
  digest that admission already computes stays in memory and is not exported. — **Reversibility:** one-way — a committed private hash cannot be un-published.

### Synthetic fixtures and tests
- An authored synthetic `.z64` fixture exercises the whole path without retail content: a valid
  header (Boot Address `0x80000400` recorded but not followed), a canonical length, and an
  authored 0xFC0-byte IPL3 stub at `0x40` that performs a known short instruction sequence from
  DMEM `0xA4000040`. Its expected entry PC, first PC, first opcode and tick come from the
  authored stub, not from a run. — **Reversibility:** reversible — the fixture is authored test data.
- Because the production CIC table must stay free of synthetic entries, the classifier is an
  internal function that takes a caller-supplied table; the public admission path passes only the
  five production values, and white-box tests pass an authored one-entry table. No
  `T64_CORE_TESTING` macro is introduced. — **Reversibility:** reversible — a test-only seam.
- Negative controls cover: wrong magic, non-canonical length, truncation to a non-canonical
  length, PAL region game code, unknown CIC, odd byte length, oversized image and overlapping
  storage. Each asserts `T64_STATUS_INVALID_ROM` and unchanged machine state. — **Reversibility:** reversible — tests.
- The synthetic fixture is built by a committed script into `build/` (ignored), like the other
  authored fixtures, and is never added to `fixtures/manifest.json` because it is not distributed.
  — **Reversibility:** reversible — build output.

### Decided autonomously
- [Profile identity] Q: 'Reuse the skeleton profile or add a registered retail id?' → Selected: 'Add `ntsc-cart-4m-retail-local-v1` with descriptor 15 on the existing model 22 / state 27 tuple.' — Additive; no new state version or digest domain.
- [Accepted set] Q: 'Which cartridge lengths and regions are admitted?' → Selected: 'Canonical {4,8,12,16,24,32,64} MiB, category `N` and destination `E`.' — The predicate is one function and can widen under a new id.
- [CIC policy] Q: 'Classify CIC or skip it?' → Selected: 'Classify with the published IEEE CRC-32 table; refuse unknown.' — Five constants in one table.
- [Entry point] Q: 'Where does IPL3 start?' → Selected: 'DMEM offset 0x40, CPU 0xA4000040; 0x80000400 is the header Boot Address.' — Matches primary documentation and the repo's existing open-IPL3 entry.
- [Boot info] Q: 'Seed a DMEM boot-info block?' → Selected: 'No; DMEM 0x40 holds IPL3. Reuse the prepared VR4300 register seed.' — Writing there would overwrite the first instruction.
- [First-instruction source] Q: 'New API or existing trace?' → Selected: 'Existing CPU_ENTRY + CPU_RETIREMENT trace records.' — Observer-only, no ABI change.
- [Run bound] Q: 'Tick bound?' → Selected: '1,000,000 guest ticks with a wall-clock supervisor.' — A constant.
- [Probe input] Q: 'Path argument or fd/stdin?' → Selected: 'fd/stdin, no path in output.' — The runner already avoids paths for the same privacy reason.
- [Receipt location] Q: 'Tracked evidence file or ignored local file?' → Selected: 'Ignored `.planning/local/retail/`.' — PRIV-01.
- [Fixture] Q: 'Reuse an existing fixture or author a retail-shaped one?' → Selected: 'Author a synthetic retail-shaped `.z64` with an authored IPL3 stub.' — Keeps retail content out of tests.
- [Test seam] Q: 'Craft bytes to match a real checksum or inject a test table?' → Selected: 'Internal classifier with a caller-supplied table.' — Avoids embedding real checksum targets in test data.
- [Docs] Q: 'Document the profile publicly now?' → Selected: 'No; Phase 23/24 own any published wording.' — Documentation is a later reversible change.

### Claude's Discretion
- Exact probe tool name and location (`tools/retail-probe/` versus a gated `runner/` mode), the
  exact JSON member names, the precise boot-info word layout after research confirms it, and
  the synthetic stub's instruction sequence, within the recorded decisions and the plan caps.

</decisions>

<code_context>
## Existing Code Insights

### Reusable Assets
- `core/t64_rom.c`: byte-order detection and normalization (`.z64`/`.n64`/`.v64`), header parse
  (`title` 0x20, `game_code` 0x3B, `version` 0x3F), SHA-256 content digest, disjoint-storage
  candidate allocation.
- `core/t64_machine.c`: `t64_machine_admit_rom`, `reset_guest_state`, `prepare_phase17_entry`
  and `prepare_openipl3_vr4300_entry` (the two existing "prepared entry" models),
  `prepare_vr4300_software_seed`, the profile predicates and `t64_profile_lookup`.
- `core/t64_machine.c` descriptors: latest is descriptor 14 / model 22 / state 27 (Phase 17);
  the retail profile adds descriptor 15 on the same 22/27 tuple, and `t64_has_si_v27_profile`
  (plus the descriptor-version lists in `profile_fields_are_valid` / `write_profile` and the
  `t64_machine_create` gate) is widened for it.
- `core/include/tendies64/t64_machine.h`: `t64_trace_record {tick, device, kind, value}`,
  `T64_TRACE_KIND_CPU_ENTRY`, `T64_TRACE_KIND_CPU_RETIREMENT`, `t64_machine_trace_drain`,
  `t64_machine_rom_header`, `t64_machine_rom_size`, `t64_machine_profile`.
- `runner/t64_real_fixture.c`: `t64_real_fixture_profile_allowed` shows how the runner
  restricts selectable profiles to a fixture table.
- `scripts/build-boot-fixtures.sh`, `scripts/build-title-fixture.sh`: authored fixture build
  pattern into `build/` (ignored).
- `scripts/check-host.sh` and the other `scripts/check-*.sh` wrappers: the local check pattern.

### Established Patterns
- New capability ⇒ new registered profile id; never mutate a released descriptor.
- Admission is transactional: validate, allocate a distinct candidate, swap, then reset guest
  state; refusal leaves the machine unchanged.
- Observer trace is the canonical way to expose guest progress without changing the digest.
- Authored fixtures are generated into `build/` and never committed as binaries.
- Rights/PII scans run before any evidence or documentation commit; private inputs stay local.

### Integration Points
- `t64_machine_admit_rom` gains the retail validation branch.
- `reset_guest_state` gains `prepare_retail_entry` (HLE PIF copy + boot-info block + seed).
- `t64_profile_lookup` gains the new id; a new `is_retail_profile` predicate mirrors the
  existing descriptor-digest predicates.
- A new local probe tool links the core and drives admission + bounded advance + trace drain.
- `scripts/check-retail-boot.sh` and `.gitignore` complete the local-only loop.

</code_context>

<specifics>
## Specific Ideas

- The first-instruction record should be provable from authored data: the synthetic stub's first
  instruction is a known word at `0xA4000040`, and the test asserts the exact `(pc, opcode, tick)`
  triple rather than "some instruction retired".
- The probe output should be one line of JSON so a shell check can `grep` a single field without
  a parser, and so Phase 23 can append a frame field without changing the shape.
- The CIC label is part of admission metadata but the CIC checksum itself is not printed, so the
  receipt does not carry a value derived from protected bootcode.

</specifics>

<deferred>
## Deferred Ideas

- Retail ROM loading in the packaged Steam Deck host (needs a host input path and a decision
  about shipping a retail-capable binary) — later milestone.
- PAL/Japan region support — a new profile id when needed.
- CIC 6105 special-case boot behavior — only if the first-instruction run stalls on it.
- Save media, audio and VI behavior for retail titles — Phases 23/24 and later.
- Any public compatibility wording — Phase 24 at the earliest, and only with owner approval.

</deferred>
