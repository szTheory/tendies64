# Phase 13 lens: pinned microcode corpus (UCODE-01 to UCODE-03), 2026-12-01

Labels: observed (read in code or doc); run (this session, in the scratchpad, HEAD 7716721, macOS arm64,
pinned Binutils 2.45 read-only); cited; inference; unknown. No clone or listing: only the 14 named text
files (and mirror copies) were fetched by raw URL; no upstream content was executed or put in the repository.

## 0. Headline

- The corpus builds as SYNTHESIS says: all six digests reproduced, and Linux/GCC preprocessing gives the
  same text and data bytes (run).
- The refusal scan is **larger than the roadmap assumes**: 39 instruction words are refused (kernel 0,
  mixer 11, `rdpq` 28). Lens gaps G8/G9 cover 8 of them. The other 31 (VSAR 12, VMOV 10, VRCP family 9)
  were not known, no requirement text owns RSP instruction semantics, and some accepted behaviour near
  them looks wrong (section 1, D12).
- Kernel, mixing path (`command_exec`) and the non-triangle `rdpq` code hold no refused word (run).

## 1. Decision points

### D1. Manifest and rows. Recommend appending 20 rows to `fixtures/manifest.json`, no schema change (reversible)

- 14 source rows (13 closure files plus `LICENSE.md`): ids `ucode-src-<name>`, `source.repo` `n64brew/libdragon`,
  upstream `source.path`, toolchain `libdragon@<40-hex pin>`. 6 segment rows `ucode-{queue,mixer,rdpq}-{text,data}`:
  toolchain `GNU Binutils 2.45`. All `cleared`/`cleared`, `["build-only"]`, `regression-pin`, `profile: "build-input"`
  (pattern-checked only). Count 43 to 63.
- No `path` field (allowed only with `commit`: M-BYTES-NOT-PERMITTED, `tools/manifest/t64_manifest_check.c`;
  observed). Destination derives from `source.path`. Segment `build.recipe` carries flags and a content hash of the
  authored header and builder, checked by the builder (as `source-content-sha256` in `build-boot-fixtures.sh`).
- Rights evidence: root Unlicense at the pin, no contrary file notice; contributor licensing not audited.
  Intermediates get no row; negative-control outputs are temporary and deleted (as in the boot selftest).
- Run: with 20 probe rows in a scratch copy, `t64-manifest-check --require-fixtures` gave `entries=63 errors=0`
  and `check-rdp-oracle-authority.py --expect-blocked` stayed valid.
- Alternatives: separate corpus lock file (second rights register, weaker G7); schema field for the mirror URL.
### D2. Destination. Recommend `build/fixtures/ucode/<pin>/{src,out}` (reversible)

Revision-keyed, ignored, outside the tree scans (`git ls-files --exclude-standard`; observed). Preprocessed `.s`
keeps upstream comment lines with author addresses (run), so nothing under `ucode/` may enter `build/evidence` or
an upload list. ELF and segments showed no address or path (run, counts); data holds an upstream author banner.

### D3. Admission and refusal. Recommend two anchors plus staged install (reversible)

- Membership is a literal 14-path list in the builder AND must equal the set of `ucode-src-*` rows, so shrinking
  the manifest cannot shrink the check (AUTONOMY anchoring lesson).
- Download into a `mktemp` staging directory, verify the whole set (regular file, no symlink, size, then sha256,
  no extra entry of any kind), then rename into place. A bad existing directory is refused, never repaired.
- Hermetic controls on copies, after an accepted baseline, each with its own message: wrong hash at equal size,
  short, long, missing, extra file, extra nested entry, symlink, row removed, row added. Also check that no
  tracked file's sha256 equals a corpus source or segment digest.
- Alternative: manifest as the only list (only self-consistent).
### D4. URLs and fallback. Recommend pin first, archived mirror at a DIFFERENT revision (reversible)

- Primary `raw.githubusercontent.com/n64brew/libdragon/98154dafd5ac50e74ee09a5de1035d24a53f54f0/<path>`; second
  `.../DragonMinded/libdragon/e356bf3f56f7afbf7e5246329562f145965cfdfc/<path>`. The primary pin returns **404** on
  the mirror; at `e356bf3f` all 14 files are byte-identical (run). Row `source.revision` stays the n64brew pin; the
  mirror URL is a builder constant recorded in `recipe`.
- Fall back only on transport failure; a completed download with wrong bytes fails without trying the mirror
  (AUTONOMY). HTTPS only, timeouts, size cap. Test with a fake `curl` on `PATH`; no production URL override.

### D5. Local gate, hosted CI, offline. Recommend a CMake custom command, no workflow change (reversible)

- New `scripts/build-ucode.sh`, one `add_custom_command` and target `t64-ucode` like the boot fixtures
  (`core/CMakeLists.txt` about :180-215), `add_dependencies` from consuming tests, never run by a test: that is
  "assembled once per job". `--qualify` is read-only identity checking.
- Network only when the verified set is absent; absent and offline is a hard failure, never a skip (as the IPL3
  asset). The 14 files total 292,090 bytes.
- No new `actions/cache` step: `check-ci-yml.sh` allows exactly one reviewed cache step and a fixed run-line count
  (CI-CACHE-RESTORE, CI-RUN-LINE). `ci.yml`, sha-pinned `rsp-stress.yml` and `gate.sh` stay untouched.
- Do not edit `build-boot-fixtures.sh`: the Binutils cache key hashes it (`ci.yml:31,85`) and hello rows bind its
  content. Copy the tool-stamp checks (`build-composite-fixture.sh` `verify_prerequisites`).
- Alternative: cache step (policy checker, mutants and review for about 300 KB).
### D6. Authored inputs and exact recipe. Recommend one authored header (reversible)

`fixtures/ucode/include/regdef.h` (o32: `zero AT v0 v1 a0-a3 t0-t7 s0-s7 t8 t9 k0 k1 gp sp s8 ra` to
`$0-$31`, `fp`=`$30`), written from the convention, no newlib text. Nothing else was needed (run):

    cc -E -P -x assembler-with-cpp -nostdinc -undef -D__ASSEMBLER__
       -I<authored> -I<src>/include -o <n>.s <src>/<file>.S
    mips64-elf-as -march=mips1 -mabi=32 -EB --fatal-warnings -o <n>.o <n>.s
    mips64-elf-ld -m elf32ebmip -EB -T <src>/rsp.ld --gc-sections -o <n>.elf <n>.o
    mips64-elf-objcopy -O binary -j .text <n>.elf <n>.text.bin     (and .data)

Files: `src/rspq/rsp_queue.S`, `src/audio/rsp_mixer.S`, `src/rdpq/rsp_rdpq.S`. No `NDEBUG` (with it text is
600/3296/3676, not 648/3360/3768; run). Without `__ASSEMBLER__` the build fails on `stdint.h` (run).
Unset `CPATH`/`C_INCLUDE_PATH` (inference: they bypass `-nostdinc`); log tool stderr under `ucode/`, print a
sanitized tail.

### D7. Size and prefix checks (reversible)

Text and data each at most 4096; ld also bounds data plus bss. Run: queue 648/512, mixer 3360/736 (overlay bss
ends at 0xfe8, 24 bytes spare), `rdpq` 3768/1096; both overlays begin with the kernel's 648 text and 512 data
bytes; all digests equal the SYNTHESIS table. Controls: 4097-byte input, flipped prefix byte, short overlay.

### D8. o32 control. Recommend probe source plus seeded n32 header (reversible)

An n32 header (`t0`=`$12`) builds all three **silently**, same sizes and **same data digests**; only text differs
(run). Build authored `fixtures/ucode/regcheck.S` (all 32 names) with the same header and flags, compare with
hand-written literal words, and require refusal with a temporary n32 header. Alternative: text digest only.

### D9. Cross-host identity. Recommend pinning only the six segments; both hosted gates prove it (reversible)

Run: GCC 13.5.0 (`gcc:13`, x86_64) and Ubuntu GCC 13.3.0 (act 24.04 image, aarch64), network disabled, give
preprocessed files differing from Apple clang 21 **in whitespace only**; assembled with the same macOS Binutils,
all six segments are byte-identical. Never pin `.s`, `.o`, `.elf`. Neither image has MIPS binutils, so Linux-built
assembler equality rests on hosted `gate-linux` (inference until run). Preflight (GATE-06) can repeat the image
preprocessing when ucode inputs change (Docker silent 15 s is SKIP). Alternative: a new cross-host artifact.

### D10. Refusal truth and scan design. Recommend two classifiers that must agree (reversible)

- Truth in code (observed): `core/t64_rsp.c` `t64_rsp_issue_event` and `rsp_plan_vector_memory` (:229-494;
  elements :256-331, alignment :337-341), divider `de > 7` (:777-779), VSAR (:902-923), VMOV (:1727-1744), COP0
  (:1818-1901); status mask `t64_sp.c:737-749`; DMA conflict `t64_sp.c:534-551`; DPC `t64_rdp.c:707-727`.
  Documentation: `docs/spec/rsp-instructions.md`, `rsp-profile.md`.
- (a) An authored Python table, transcribed from the spec ledger and primary encoding tables, owns mnemonics and
  fields. (b) A probe test binary puts each distinct word in IMEM on the target profile, issues one tick and
  records outcome and reason. (a) alone may repeat or miss the producer's behaviour; (b) alone cannot name or
  justify anything. "What the core refuses" is legitimately observed from the core.
- Run (preliminary): 1195 distinct words of 1944 (162+840+942), **0 disagreements** on `si-v2-s32k`. On
  `rsp-functional-v1` the kernel's DP accesses also refuse, so the new family must derive from an RDP profile.
  My table was written after reading the core, so its independence is weak.
- Controls: probe first retires a known word; a seeded reserved word is reported; dropped row, extra row and wrong
  field each fail. Alternative: C probe with a hand-kept expected list (less independent).

### D11. Ledger form. Recommend `docs/spec/rsp-corpus-refusals.tsv` (reversible, except raw bytes: one-way)

Columns: microcode, text offset, upstream label, mnemonic, field, requirement, phase, status (`open`, `closed`,
`cut`), consequence. **No raw instruction words or disassembly** (upstream-built bytes; UCODE-01). Test: `open`
plus `cut` equal probe refusals, `closed` rows retire. Not under `.planning/` (GATE-03). Probe starts on `si-v2`
and is re-pointed by the registration plan.

#### Preliminary static ledger (run). Offsets are text offsets

| uc | Refused form | n | Offsets | Code (label) | Requirement / phase |
|---|---|---|---|---|---|
| queue | none | 0 | | | |
| mixer | LQV element 2,4,..14 | 7 | 0x3ac-0x3c4 | VADPCM_DecompressMono | **unassigned**; propose cut in writing |
| mixer | VSAR raw e=8,9 | 4 | 0x3f0,0x3f4,0x428,0x42c | same | **unassigned**; same |
| rdpq | VMOV de=8..15 | 10 | 0xb08,0xb10,0xba4,0xbac,0xe10-0xe38 (step 8) | triangle assembly | VID-10 / 15 (new) |
| rdpq | VRCPH de>7 | 5 | 0xb60,0xb70,0xb80,0xb8c,0xb9c | RDPQ_Triangle_Send_Async | VID-10 / 15 (new) |
| rdpq | VRCP de>7 | 3 | 0xb78,0xb88,0xb94 | same | VID-10 / 15 (new) |
| rdpq | VRCPL de>7 | 1 | 0xb68 | same | VID-10 / 15 (new) |
| rdpq | VSAR raw e=8 | 4 | 0xb40,0xc74,0xd5c,0xd7c | triangle assembly | VID-10 / 15 (new) |
| rdpq | VSAR raw e=9 | 4 | 0xb48,0xc6c,0xd54,0xd74 | triangle assembly | VID-10 / 15 (new) |
| rdpq | LDV element 4 | 1 | 0xb4c | RDPQ_Triangle_Send_Async | VID-10 / 15 (G8) |

No branch-in-delay-slot, JALR alias or reserved scalar word. One BREAK sits in a delay slot (kernel 0x27c,
assertion path; the core handles it).

#### Register accesses and dynamic refusals (static sites run; values partly inference)

| Site | Access | Refusal | Requirement / phase |
|---|---|---|---|
| kernel 0x14 BREAK | resume PC | re-executes BREAK (`t64_rsp.c:2416-2424`) | RSP-06 / 13 |
| kernel 0x158 WriteStatus, 0x128 SwapBuffers | SP_STATUS = command data | bits 25-31 refused | RSP-06 / 13 |
| kernel DMAExec 0x214-0x244 | c0-c3 DMA; polls DMA_FULL | bank conflict | RSP-07 / 13 |
| same | overlay load into IMEM | ACTIVE_IMEM_WRITE if over PC; expected unreachable | RSP-07 / 13 (policy) |
| kernel 0x1a4,0x1d8; rdpq 0xd1c | DPC_END (c9) | END after drain | VID-08 / 15 |
| kernel 0x1c4 | DPC_START (c8) | START while busy | VID-08 / 15 |
| kernel c8, c11 reads | DP registers | DP_UNAVAILABLE on non-RDP profiles | CORE-07 / 13 |
| mixer 0x2d4 LTV | alignment | run-time refusal only | cut with VADPCM |
| JR targets, DMA RDRAM span | values | driver or data dependent | tracers, 13-15 |

RDP command refusals (G6, G7, G10, G11) are emitted data, not RSP words: VID-09 or VID-11, not scanned here.
### D12. Who implements the new items (costly to reverse once Phase 15 freezes the ids)

- **Triangle items: Phase 15, before VID-10**, about 3 numbered RSP plans: VSAR raw 8/9/10; VMOV and VRCP/H/L
  `de` low 3 bits; LDV element 4. New profiles only. Cut together with VID-10; consequence: `RDPQCmd_Triangle`
  refuses, passthrough triangles unaffected. No new state member (inference); ids are provisional until close.
- **VADPCM: cut in writing** (queue command 1, separate from `command_exec`). Consequence: VADPCM-compressed
  waveforms refuse; AUD-04's channel set must be raw 8/16-bit PCM. Phase 14 then needs no new static encoding.
  If it is kept instead, add LQV elements and VSAR to Phase 14 (about 2 plans).
- **Defects the scan cannot see** (ledger notes owned by the same plans):
  1. VSAR: the core accepts raw e=0,1,2 and WRITES `vs` into that slice (`t64_rsp.c:902-923`). The pinned
     `rsp.inc` encodes HI=8, MD=9, LO=10 with `vs`=0 (cited). Inference: guide element subscripts were read as raw
     fields (AUTONOMY notation trap); accepting 8/9 without removing the write would zero accumulator slices.
     A community article lists 0/1/2 as LO/MD/HI, a conflict: settle from guide Table 3-3 and p.315.
  2. VMOV: n64brew and the article say `de` uses bits 2..0; the article says ACC low receives all of `vt(e)`,
     while the core writes one lane (:2324-2335). Divider ACC broadcast matches for the corpus's single-lane
     sources (inference).
  Cited: n64brew "RSP/CPU Core" oldid 5539 (also byte-offset LQV element; silent on VSAR mapping) and
  emudev-org.pages.dev/2020/03/28/RSP (community). Neither is hardware proof.
- Alternatives: implement in Phase 13 (already over budget); leave unassigned (violates UCODE-03).
## 2. Facts the planner must know

- Old-profile tests pin today's refusals (`core/tests/test_rsp_multiply.c:571-579,796`, `test_rsp_transfers.c`
  about :767): gate new acceptance by a new-profile predicate in decode paths that are profile-independent today.
- `scripts/check-rsp-no-hle.py:286-306` seals RSP decode and issue bodies by hash: every RSP edit needs a reviewed
  seal update and mutation control. It also rejects identifiers containing `ucode`, `microcode`, `hle`, `task*`
  or `signature` in `t64_rsp.c` and `t64_sp.c` (:1003-1019).
- Update `docs/spec/rsp-instructions.md` rows (:53, :142) additively per profile. Upstream input is assembler
  input only; its includes are relative, with no `.include`/`.incbin` (run). New CTests need a Phase 13 block in `check-test-inventory.sh`, preflight regex counts and TIMEOUTs; expected cost
  is seconds, so no `COST` (inference).
- Run `ctest -R '^harness\.rdp-oracle-authority$'` after each manifest edit; never touch the 39 bound rows.
- Segment rows land after the authored header and builder commit. All corpus work precedes RSP behaviour.
- No upstream header text, comment, disassembly or word dump in plans, summaries, tests or evidence.

## 3. Suggested plan slices (each at most 4 tasks, about 45 minutes)

1. Fetch and admit (UCODE-01): builder fetch/verify; 14 rows; refusal and fallback controls; target and
   inventory. After GATE-06.
2. Build and identity (UCODE-02): header and recipe; size and prefix checks; 6 rows and `--qualify`; register
   control, tracked-digest check and Linux preflight hook. After 1.
3. Scan and ledger (UCODE-03): table; probe; agreement test and controls; ledger with dynamic rows, D12
   assignments and the written VADPCM cut. After 2; re-pointed at profile registration.
The first hosted pair containing 1-3 confirms Linux identity. Reserve about 3 RSP plans in Phase 15 (D12).

## 4. Owner stops
None touched: Unlicense only; D2, D4-D8 unaffected; no oracle rebind (run, D1). Vendoring upstream source would
hit the PII stop and is not proposed. Recording the D12 cut and work in the roadmap is orchestrator maintenance.

## 5. Unknowns and cheapest resolution

| Unknown | Cheapest check |
|---|---|
| Raw VSAR element mapping and write-back; VMOV ACC | Read guide Table 3-3, p.315 and appendix VMOV; hand-encode anchor words before decoding |
| Does later triangle code read ACC state the VMOV/VSAR defects change | Static def-use read of 0xb00-0xe40 in the VID-10 plan |
| Linux-built Binutils byte equality | First hosted `gate-linux` with the identity check |
| Refusals visible only when running (values, alignment, ordering) | Queue tracer (13), mixer tracer (14), triangle tracer (15) |
| Divider formula vs hardware for triangle coefficients (G14) | State in VID-10 tolerance; claim no hardware accuracy |
| Silent semantic gaps in other accepted opcodes | Not covered by any static scan; list as a limit in VER-08 |
| Contributor-level licensing of the closure | Not checkable cheaply; keep the recorded wording |
