# v1.3 fan-out synthesis (2026-12-01)

Five read-only lenses (corpus and rights, RSP execution paths, breadth and carry-ins, rolling
roadmap, adversarial process) ran before requirements and roadmap. Full reports sit beside this
file (`lens-*.md`). Planners should read them; this file records what was decided and why. Where
this file and a lens differ, this file wins. Lens gap lists come from reading code and sources;
nothing in them was executed.

## Checked by the orchestrator

- Falsifier run (2026-12-01, macOS, Apple clang 21 preprocessor, pinned Binutils 2.45, scratch
  only, nothing downloaded was executed): the 13 closure files plus `LICENSE.md` at
  `n64brew/libdragon` `98154dafd5ac50e74ee09a5de1035d24a53f54f0` matched the corpus lens sha256
  values. With one authored o32 `regdef.h`, `cc -E -P -x assembler-with-cpp -nostdinc -undef
  -D__ASSEMBLER__`, `as -march=mips1 -mabi=32 -EB --fatal-warnings` and `ld -T rsp.ld
  --gc-sections` all succeeded with no diagnostics.

  | Microcode | text bytes, sha256 | data bytes, sha256 |
  |---|---|---|
  | rsp_queue | 648, `71f2d919a312a7c471e904ee81bb46b389b997ab6861d9593cb4aa3a3dadc4a6` | 512, `12f20f9751b831c05b1028285a6e8778ff58dcb7b5a5decef9255ae6393d6cd5` |
  | rsp_mixer | 3360, `4fb6089871c52d4b37d8ff1b354bd6558004bd2e1aebef2925e3dbbc3f08b401` | 736, `f47d70f6e0a23cf3c6cd96718c02f31c5cf1bcacfe2e455c3fb8f8e029be42fd` |
  | rsp_rdpq | 3768, `f0e92f2c072e2eeeb4962984b4086a0c4ddbb40e4f76485ddb69284c18beeb47` | 1096, `1aca00835bad84316c16b552016f9e5a6e8da4ed39ff9c148c9bce79e9876c7e` |

  Both overlays begin with the queue kernel's full text (648 bytes) and data (512 bytes).
  Disassembly shows o32 numbering (`$8` for `t0`). Not checked: Linux/GCC preprocessor
  equality, decoding of every word against the refusal list, and any execution.
- Confirmed in tree: BREAK leaves `SP_PC` on the BREAK (`docs/spec/rsp-profile.md`); a same-bank
  SP DMA conflict refuses the whole opportunity (same file); an additive profile raises the ABI
  minor (`docs/spec/api.md` section 13); `scripts/qualify-phase12.py` `freeze_binding` requires
  the ABI 1.0 record and its hermetic test reads the live record; the 2026-11-23 oracle rebind
  approval names v1.2 only; `phases.clear` would move phase directories that scripts read by path.

## Rights incident (disclosed to the owner)

While reviewing `PeterLemon/N64`, the corpus lens ran a size listing on a blob-filtered scratch
clone. Git began downloading file contents, including at least one 4032-byte `N64_BOOTCODE.BIN`
(likely retail boot code; not identified). The lens stopped the processes and deleted the clone.
It reports the bytes were not opened, hashed, executed or copied. The orchestrator's name search
of the temporary folders and the project tree afterwards found no such file, clone or process.

Rule from now on: never clone third-party N64 repositories. Fetch named text files by raw URL at
a pinned commit, hash-checked, into an ignored directory. v1.3 uses nothing from that repository.

## What the fan-out changed

1. **v1.3 is a machine-semantics milestone with a corpus attached.** No registered profile can run
   libdragon `rspq` today (read, not run): BREAK does not advance `SP_PC`; RSP status writes with
   unused bits are refused; SP DMA against the running RSP cannot progress; DPC END after drain is
   refused and there is no pending START; `rdpq` detach images, RDP NoOp, some vector element
   loads and non-fill, non-copy rectangles are refused; AI has no DMA-start interrupt.
2. **The corpus premise holds and is cheap.** Root Unlicense, no per-file notice seen; no GCC,
   newlib, libdragon CPU runtime, blobs, D4 or D5. Upstream sources carry author addresses, so
   they are fetched into `build/` by hash and never committed.
3. **"RSP-to-AI path" was wrong wording.** The route is microcode, RDRAM, CPU-programmed AI DMA,
   capture. There is no direct RSP-to-AI path.
4. **Claim wording:** "unmodified libdragon RSP microcode at a pinned commit, driven by an
   authored guest". Never "libdragon software runs" and never game compatibility.
5. **Cut:** Expansion Pak (no v1.3 consumer, 9-12 plans, moves RDRAM slot count and state) and the
   conditional VID-04 / ACC-02 phase (no D5; the one concrete ACC-02 source is in the repository
   from the incident above). Both are backlog with triggers.
6. **Order:** queue transport, then mixer (fewest new semantics, first end-to-end output), then
   `rdpq` (largest and least bounded; a written scene cut list protects the close).
7. **One profile family, one state bump**, designed in Phase 13 for every state-moving field of
   the milestone (SP, RSP, DPC); ids stay provisional until the Phase 15 close. One additive ABI
   1.1 amendment with a 1.0-header consumer lands with the first registration; the Phase 12
   qualifier is decoupled from the live record first. No `core/include` function or struct change.
8. **SP DMA arbitration is a named software policy** (the beat commits, the conflicting
   instruction stalls one slot), recorded as unqualified against hardware. Physical measurement
   stays an owner stop.
9. **Independent expectations (G6):** protocol contracts of the microcode, hand-derived pixels and
   PCM committed before the first emulator run, cited register behaviour. Emulator-recorded pins
   are labelled regression pins. A triangle without an independent reference is a regression pin.
10. **Oracle pins:** appended manifest rows are free. Do not edit the 39 pinned rows or the 13
    pinned files; new RDP cases go in new files. No v1.3 rebind approval exists.
11. **Process:** re-point the v1.2 phase-record paths and archive the directories in Phase 13;
    replace the quadratic inventory selftest (61 of 606 cold macOS seconds); one preflight and one
    plan lint for all phases; one milestone qualifier; cold gate-macos at most 750 s; at most 12
    initial and 15 total plans per phase, 40 per milestone.
12. **Horizons:** NEAR becomes a headless libdragon-built ROM runner; commercial-shaped boot and
    the private lane move to MID. A neighbour project already documents headless ROM testing
    (ares-64 README), so that is not claimed as a gap. No demand evidence exists.

## Adjudicated differences

| Question | Lenses | Decision |
|---|---|---|
| Mixer or `rdpq` second | corpus: mixer; paths and roadmap: graphics first or swappable | mixer in Phase 14, `rdpq` in Phase 15 |
| ACC-02 | breadth: transcribe PeterLemon vector tables; roadmap: drop | drop from v1.3 (rights incident, plan budget) |
| Move v1.2 phase dirs | process: before the milestone; handoff: only by a plan | by a Phase 13 plan; `phases.clear` skipped |
| Gate limit | roadmap 720 s; process 750 s | 750 s, judged with step timings and one rerun |
| libdragon source repo | corpus: `n64brew` at the IPL3 pin; paths read the archived mirror | `n64brew` pin; archived repo only as second URL |

## Unverified items to check during planning

- Linux/GCC preprocessing gives byte-identical microcode.
- The decode scan: every instruction word against `docs/spec/rsp-instructions.md`.
- The size and layout of the CPU-side `rsp_queue_t` and overlay setup an authored driver needs.
- BREAK/`SP_PC` and SP DMA behaviour from a citable source (n64-systemtest source is a citation
  only; D2 is unchanged and no test ROM is used).
- Whether any other closed-phase harness pins a live fact that a new profile or ABI 1.1 moves.
- All gate-time estimates; hosted macOS spread has been up to about 125 s on similar code.
