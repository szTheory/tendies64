# v1.3 lens: microcode corpus, rights and buildability (2026-12-01)

## 1. Verdict

The premise holds, and it is cheaper than the roadmap assumes. Use unmodified libdragon `rspq`, `mixer`
and `rdpq` RSP microcode from `n64brew/libdragon` at `98154dafd5ac50e74ee09a5de1035d24a53f54f0`, the commit
already pinned for IPL3 and the trunk head today. Fetch 13 hash-pinned source files (plus LICENSE.md) at
fixture-build time. Build them with a host C preprocessor, the pinned Binutils 2.45 and one authored o32
`regdef.h`. Drive them with an authored CPU-side assembly driver. No GCC, newlib, libdragon CPU runtime,
vendored source, blobs, D4 or D5 is needed. Do not commit the sources: 12 of them carry author email
addresses, which the repository PII scan rejects and which AUTONOMY treats as an owner stop.
Mixer first, rdpq second. Assembly has not been tried (this lens ran no builds); that is the first check.

## 2. Premise checks

| Premise | Status | Evidence |
|---|---|---|
| libdragon microcode is under a licence on the allowlist | Confirmed at repository level | SOURCE: root LICENSE.md at the pin is the Unlicense. OBSERVED: none of the 13 closure files has a licence, copyright or third-party-origin notice, only author lines. A search of the subjects and bodies of 64 commits touching them for origin and licence keywords found no ported-from statement. |
| "Per-file" licence can be confirmed from the files | False as worded | No file carries its own licence text. Rights evidence per row has to be "root Unlicense at the pinned revision, no contrary file notice". INFERENCE: no contributor agreement was looked for. |
| Closure is entirely libdragon | False | OBSERVED: `include/rsp.inc` does `#include <regdef.h>`, which libdragon does not ship. SOURCE: newlib 4.4.0 `newlib/libc/machine/mips/machine/regdef.h` is a BSD-3-style header (two non-libdragon copyright holders). Replace it with an authored header. |
| Building needs the libdragon GCC and newlib toolchain (G4, v1.2 lenses) | False for microcode | OBSERVED: `n64.mk` uses GCC only as preprocessor plus assembler and linker driver (`-march=mips1 -mabi=32 -Wa,--fatal-warnings -nostartfiles -Trsp.ld --gc-sections`), then objcopy of `.text` and `.data`. `tools/build-toolchain.sh` pins Binutils 2.45, the project's version, and patches GCC only. Vector opcodes are assembler macros in `rsp.inc`. |
| Plain GNU as is enough | False | OBSERVED: `rsp.inc` and `rdpq_macros.h` use cpp `#define`, `#include` and `##` token pasting. A C preprocessor is required. The project already requires a host `cc`. |
| libdragon upstream is archived and unowned (v1.2 host lens) | Stale | SOURCE: `DragonMinded/libdragon` is archived (head `e356bf3f`); `n64brew/libdragon` is not archived, pushed 2026-10-05, and its head commits repoint links to the new repository. All 14 closure files have identical blob ids in both, so the archived repo is a ready mirror. |
| Upstream ships prebuilt ucode blobs that could be vendored | False | OBSERVED: the tree listing has no `.bin`, `.o` or `.elf` file; `boot/bin` holds only three IPL3 images. |
| A new manifest row forces the oracle-request rebind | False for appends | OBSERVED: `scripts/check-rdp-oracle-authority.py` pins 39 rows by id and hash; "rows appended later are outside this request". The manifest has 43 rows. |
| An identity rebind is pre-approved if v1.3 needs one | False | OBSERVED: STATE.md approvals name v1.2 manifest rows (2026-11-23) and specific Phase 11 test edits (2026-11-25). Neither covers v1.3. |
| DP registers are reachable from RSP code (needed by rspq/rdpq) | Profile-dependent | OBSERVED: `core/t64_rsp.c` refuses COP0 8..15 unless `t64_has_rdp_vi_profile`. Use a composite profile; the RSP functional profile refuses them. |

## 3. The closure and how it builds

All at `98154daf...`; sha256 computed from `git show` of each file. None was executed or assembled.

| File | Needed for | sha256 |
|---|---|---|
| `include/rsp.inc` | all | `486640e47580369f8db4175fa6bcc04baef0ff23387bfa1fb6c2c5dd8c77f5ff` |
| `include/rsp_queue.inc` | all | `68be661007f579f104b39d20e72af7d03f0ca39f9f57646e15ff48048fa815fd` |
| `include/rsp_dma.inc` | all | `846ffc931a5e6573d57d7e38598d9319e7902096a467c19d17243bad0f229a47` |
| `include/rsp_assert.inc` | all | `ff315b8dbcb5690a79cc538824f21005fac7434ddc857563b89fdf69bd507070` |
| `include/rspq_constants.h` | all | `8230892aa2a64c53e965d154d0f0b4a7ab4a213ac6e9ab3baf1e098ecc92de20` |
| `include/rdpq_constants.h` | all | `0ce89e235a5ed8c92999e68ef041fa10e7c4ea095dd31885224dd3b45b3a3e8e` |
| `rsp.ld` | all | `fb330e6819dd6cfd67f5272b0715bc8be317f44a88c55c583bbf9c3a4805f411` |
| `src/rspq/rsp_queue.S` | kernel alone | `f0c12632a295e66d9d5670c7ba50f30525abb2bb016a00deaaf285b11c4354b7` |
| `src/audio/rsp_mixer.S` | mixer | `4d9cd2e324a3d0ed461ee3d2880071a125058d2e24841af9ec9220b060ca9cd6` |
| `src/rdpq/rsp_rdpq.S` | rdpq | `cd9fd0f52d76f2c8c752d7ace56f6153ec887e992138fcf03b0e8e36affc7693` |
| `include/rsp_rdpq.inc` | rdpq | `5e1d6bd1e57701b5bb89c8923c8146c5ca20eaabbd3764feabd02f5993b5ef19` |
| `include/rsp_rdpq_tri.inc` | rdpq | `e1e17fd686a1e2800b0a7eaafe1c43a309a86705e54afa869de86a257b351716` |
| `include/rdpq_macros.h` | rdpq | `6c1ee24daa618cdca631dbc57bcb32f982a6c2c30bfa42f5d03ba81355c57cc5` |
| `LICENSE.md` | rights | `88d9b4eb60579c191ec391ca04c16130572d7eedc4a86daa58bf28c6e14c9bcd` |

No generated tables or external data files are included; constant data is inline `.data`. Excluded on
purpose: `rsp_crash.S`, Opus ucode, GL and other `preview` branch ucode, all of `tools/`. OBSERVED:
`tools/audioconv64/vadpcm` is MPL-2.0 host code and must never enter the closure. The RSP VADPCM decoder
inside `rsp_mixer.S` is described by its commit (`e148e2db`) as written by the committer against an
independently reverse-engineered format; v1.3 need not drive that command.

Build route (INFERENCE until run):
`cc -E -P -x assembler-with-cpp -nostdinc -undef -D__ASSEMBLER__ -I<fetched> -I<authored>` then
`mips64-elf-as -march=mips1 -mabi=32 -EB --fatal-warnings`, `mips64-elf-ld -T rsp.ld --gc-sections`,
`objcopy -O binary -j .text` and `-j .data`. Keep upstream's default of asserts on (no `NDEBUG`) and pin
the exact define set.

Trap: newlib's `regdef.h` selects register numbers with `#if _MIPS_SIM==_ABIN32 || ...`. A host
preprocessor defines none of these, so the test reads `0==0` and silently picks the n32 numbering
(`t0` = `$12`). The authored header must be o32 only, and a disassembly check must assert `t0` = `$8`.

## 4. Options

| Option | Pros | Cons | Verdict |
|---|---|---|---|
| A. Fetch pinned source at build time into `build/`, assemble, authored driver | Real corpus; same pattern as IPL3 and Binutils; no copy, no PII, no D4; flat | Network at fixture build; needs host cpp | **Recommend** |
| B. Vendor source into the repo | Offline, reviewable diffs | 12 files contain emails (P-EMAIL on tree and history; waivers cover history only); copy policy needs SPDX headers, `LICENSES/Unlicense.txt`, copies.json rows, so files become "adapted" | Reject unless A fails; would need email removal before the first commit ever holds them |
| C. Vendor or commit prebuilt blobs | No assembler step | Upstream publishes none; a locally made blob has weaker provenance than the recipe; binary-in-repo rules | Reject |
| D. Full libdragon ROM (GCC, newlib, libdragon C runtime) | Most retail-shaped; upstream CPU driver | Heavy toolchain (G4); newlib, libgcc and bundled third-party code make binary rights mixed and likely need D4; large unqualified CPU, interrupt and cache surface | Reject for v1.3; v1.4 candidate |
| E. Authored original microcode | Fully controlled | Not a real corpus; self-confirming | Reject as the corpus |

CPU side under A: author it in MIPS assembly. The driver must (1) keep a RDRAM image of the linked data
segment and patch `rsp_queue_t` fields (queue pointer, RDP buffers, overlay table) and the overlay header
(text and state RDRAM addresses, text size, command base); (2) load kernel text and data through SP DMA,
plus the dummy overlay header; (3) set signals and DP registers as `rspq_init` does; (4) write commands,
set SIG_MORE, clear halt; (5) wait, then consume output (AI DMA, framebuffer). OBSERVED: the kernel loads
overlays itself by DMA, so that path stays real. The mixer needs one 16-byte command (global volume,
sample and channel counts, output address, settings address). INFERENCE: 250-400 lines for the shared part.
Generate DMEM offsets from linked symbols and constants from the fetched headers; do not retype them.
Prior art in the repo: the authored title and pcm guests, and `linked_symbol` in the boot script.

Other corpora:

| Corpus | Licence seen | Assessment |
|---|---|---|
| `HailToDodongo/tiny3d` (`2f509c4`) | MIT (LICENSE) | Real third-party rspq overlay with committed `.S`. Needs libdragon `preview`; its generator RSPL is Apache-2.0 (D4, only if regenerating). Per-file audit not done. v1.4+ candidate. |
| `PeterLemon/N64` (`7085543`) | Unlicense (LICENSE) | RSP test programs, different assembler (bass). Directories ship `N64_BOOTCODE.BIN` (4032 bytes). INFERENCE: retail boot code that the root licence cannot clear. Never wholesale-clone; text files only, case by case. |
| `HackerN64/F3DEX3` (`91a8528`) | No root licence file seen | README: modified F3DEX2. Treat as Nintendo-derived; forbidden. Same for any F3D or aspMain decompilation. |
| `lemmy-64/n64-systemtest` (`196f542`) | MIT | Rust test ROM, not a microcode corpus. |

Nothing recommended needs D4. D5 is unrelated to the corpus. D2 is unaffected.

## 5. Recommendation

### Manifest and provenance

- No schema change. No `provenance/copies.json` row and no `LICENSES/` addition, because nothing is copied.
- Append (G7) one row per fetched file (14), each with repo, 40-hex revision, path, sha256, size,
  `source_rights` and `binary_rights` `cleared`, `distribution: ["build-only"]`, expected kind
  `regression-pin`, toolchain pin of the form `libdragon@<revision>` (matches the pin regex by reading).
  Make these rows the only lock list the fetch script reads.
- Append one row per linked ucode (kernel, mixer, rdpq) and per generated ROM including negative controls.
  Recipe records the cpp flags; the toolchain array pins Binutils 2.45 only, since the pattern needs an
  exact version and host `cc` varies. Output sha equality across both hosts binds the result.
- About 20-23 appended rows. Run `ctest -R '^harness\.rdp-oracle-authority$'` after each manifest edit.
- Never edit one of the 39 bound rows (this includes both IPL3 rows) or a bound authored input
  (`core/tests/test_rdp*.c`, `test_vi.c`, `test_video_output.c`, `runner/tests/test_rdp_video.c`,
  `fixtures/rdp/fill.S`, `docs/spec/rdp-vi-cases.json`, `scripts/check-rdp-vi-cases.py`). New v1.3 tests,
  including any DEF-W1-01 pins, go in new files. Put this in every plan.
- Guest source commit precedes the commit adding rows (existing `source.revision` convention).

### Candidate requirements

| ID | Requirement (testable) | Evidence tier |
|---|---|---|
| UCODE-01 | The fetch step admits exactly the manifest-listed libdragon files at the pinned revision and refuses a wrong hash, size, missing or extra file, with no upstream bytes tracked by git. | Rights and identity; seeded negatives |
| UCODE-02 | Kernel, mixer and rdpq build with the pinned Binutils, a host preprocessor and authored headers to identical `.text` and `.data` sha256 on macOS/Clang and Linux/GCC, each segment at most 4 KiB. | Regression pin; two hosts |
| UCODE-03 | Each overlay's kernel prefix of text and data equals the standalone kernel byte for byte, the DMEM banner sits at the generated offset, and a register-numbering control rejects n32 names. | Upstream invariant (the check its CPU code makes) |
| UCODE-04 | An authored driver boots the unmodified kernel on a named composite profile and completes noop, jump, call/return and syncpoint commands, with a wrong-overlay-id control failing. | Authored scope |
| UCODE-05 | The unmodified mixer produces PCM equal to an expectation committed before the first emulator run, and the AI capture matches it. | Spec-derived from documented ucode interface; not hardware truth |
| UCODE-06 | The unmodified rdpq overlay emits an RDP command stream equal to an authored literal for mode and passthrough commands and renders fill rectangles to expected pixels. | Authored expectation |
| UCODE-07 | One `RDPQ_Triangle` case is recorded and labelled regression-pin unless an independent expectation exists. | Regression pin |
| UCODE-08 | Claims text says "unmodified libdragon RSP microcode at a pinned revision, authored driver", never libdragon or game compatibility. | Claims gate |

Order: 01, 02, 03, then 04, 05, then 06, 07; 08 at close. About 9-11 plans for corpus, driver and mixer
(one phase), and the rdpq cases fit a second phase shared with the RDP-path lens. Emulator defects the
corpus exposes are separate numbered plans; reserve capacity for them.

## 6. Risks and adversarial pass

- **Cheap falsifier (first task, under about 30 min, before roadmap commitment if possible):** in a scratch
  directory, fetch the 14 files, add the o32 `regdef.h`, preprocess with Apple clang and with GCC in the
  Linux image, assemble and link; compare hashes, segment sizes and the kernel-prefix invariant; then
  disassemble and decode every instruction against `docs/spec/rsp-instructions.md`. Failure of the cpp or
  gas step changes the plan immediately.
- cpp portability: the sources use `#` assembly comments inside cpp input. A scan found no comment line
  that parses as a directive, but Clang and GCC may still differ on `$`, apostrophes, or `__ASSEMBLER__`
  under `-undef`. Fallback: one pinned preprocessing route (container or a built `cpp`), which adds cost.
- Byte identity with an upstream GCC build is not established (driver may pass other assembler flags).
  Claim "built from pinned source", not "identical to upstream binaries".
- Opcode coverage: mixer and rdpq use LPV, LUV, LQV, LRV, LTV, SRV, VRCP/VRCPH/VRCPL, VMOV, CFC2 and
  multiply-accumulate forms, all listed in the ledger as families (OBSERVED by name scan only). COP0 DMA,
  SP status and DP registers 8, 9, 11 and 12 are used. Semantics (XBUS, DPC valid bits, DP_CLOCK) belong
  to the RDP-path lens.
- Self-confirming evidence: ucode hashes are our own pins; a driver and oracle both written from the same
  reading of `rspq.c` and `rsp_mixer.S` can share a misunderstanding; pixels or PCM captured from the
  emulator must never become expectations (G6). Choose mixer inputs (preset volume state, simple steps)
  that make fixed-point results hand-derivable, and commit the oracle first.
- Driver drift: the authored driver is not libdragon's CPU runtime, so races, high-priority switching and
  block recording stay unexercised unless named. Scope them out explicitly.
- Supply chain: upstream moved organisations once. Verify hashes, cache fetched files keyed by them, and
  allow only the archived mirror as second URL. Never execute fetched content; assembler input only.
- Privacy: an executor that pastes upstream headers into a fixture, plan, summary or evidence file will
  trip the PII scan, and history hits are an unattended-run stall. State "no upstream header text" in plans;
  keep ELF files (debug paths) and sources out of uploaded evidence.
- Stall risks: any edit to a bound oracle input or bound manifest row needs an owner answer that does not
  exist yet.

## 7. Owner decisions

None required for the recommended route. Optional, to batch:

1. Identity-only rebind approval for v1.3. Default if unanswered: none; append rows and add new test files.
2. Ever vendoring upstream source with author addresses. Default: never; fetch at build time.

## 8. Unverified items for planning

- Preprocess, assemble and link were not run. Segment sizes, cross-host equality and `--fatal-warnings`
  under standalone `as` are unknown.
- Full text of `rsp.inc` and `rdpq_macros.h` was searched and sampled, not read line by line; absence of
  unattributed third-party material is not provable. Contributor-level licensing was not audited.
- Whether any existing test fixes the manifest row count; CI cache needs for fetched files.
- `rdpq` CPU-side initial state (mode, scissor, lookup addresses) needed beyond `rsp_queue_t`; only
  headers of `rdpq.c` init were located.
- `RDPQ_Triangle` independent expectation route.
- tiny3d per-file audit; identity of PeterLemon's boot code binary (not inspected).
- The GSD research-store cache was not written, to keep the repository read-only.

## Handling note (rights stop, disclosed)

While reviewing `PeterLemon/N64`, a size-listing git command on a blob-filtered scratch clone began lazily
downloading file contents, including at least one 4032-byte `N64_BOOTCODE.BIN`. I stopped the processes and
deleted that clone. Its bytes were not opened, hashed, executed or copied; nothing entered the repository.
Planning tasks should list that repository with names only (never `ls-tree -l`) or use the web view.

## Sources

- https://github.com/n64brew/libdragon at `98154dafd5ac50e74ee09a5de1035d24a53f54f0` (LICENSE.md, README,
  n64.mk, rsp.ld, tools/build-toolchain.sh, the closure files, parts of rspq.c, rdpq.c, mixer.c, commit log)
- https://github.com/DragonMinded/libdragon at `e356bf3f` (blob ids, repository metadata)
- https://sourceware.org/git/newlib-cygwin.git tag `newlib-4.4.0` (`26f7004`, regdef headers)
- https://github.com/HailToDodongo/tiny3d , https://github.com/HailToDodongo/rspl (licence files, listings)
- https://github.com/PeterLemon/N64 (LICENSE, listing), https://github.com/HackerN64/F3DEX3 (README),
  https://github.com/lemmy-64/n64-systemtest (LICENSE)
