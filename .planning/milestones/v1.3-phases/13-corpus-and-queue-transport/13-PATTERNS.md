# Phase 13: Corpus and Queue Transport - Pattern Map

**Mapped:** 2026-12-01
**Files analyzed:** 54 classification rows covering about 65 paths (20 new, 32 modified or regenerated, 2 read-only or unchanged)
**Analogs found:** 50 / 54 rows (exact or role match); 4 rows have no analog or a partial match (see No Analog Found, which also lists 2 concepts with no file yet)

**Sources:** `13-CONTEXT.md` (locked decisions) and `13-RESEARCH.md` (consolidates the four LENS reports; the reports were not re-opened).
**Verification:** every analog path is git-tracked (`git ls-files`). Line numbers are from the working tree at HEAD `a621936`. Paths are repo-relative. No upstream third-party bytes or text are quoted.

---

## Verified Traps (read before planning)

Checked in the tree while mapping. Items marked **differs** correct the research text.

1. **rgba8 perspective rows need their own head anchor.** `core/t64_rdp_tmem.c:1129` (first copy) has `!t64_rdp_tmem_validate_triangle(...)` as head line 2; `:1199` (rgba8 copy) has `!t64_has_rdp_combiner_profile(machine) ||`. `TMEM_V4_PERSPECTIVE_HEAD` (`scripts/p10-mutants.py:116`) matches only the first copy. The floor lines are identical in both (`:1218-1221` for rgba8), so an anchor that starts at the floor lines is not unique.
2. **Projection rows use different text.** **Differs:** the function is `project_texture_q16` (`core/t64_rdp_raster.c:539`); it writes `w`, not `w_q16`, with single-line corrections at `:556-557`.
3. **`from_major` occurs twice in `core/t64_rdp_raster.c`:** `:472` in `shade_channel` (`:463`) and `:495` in `texture_channel_q16` (`:483`). The existing `vg05-shade-trunc` anchor is unique only because of `words[9], words[11], (unsigned)shift`. The texture anchor needs the `dy` line at `:494`: `words[offset + 5u], words[offset + 7u], shift`.
4. **Manifest `source.repo` must be a URL.** **Differs:** `fixtures/manifest.schema.json:30-38` requires `^https://github\.com/...$`; write `https://github.com/n64brew/libdragon`, not `n64brew/libdragon`. Rows also need `rights_evidence` and `notices` (`:21`).
5. **No top-level `path` on build-only rows.** `tools/manifest/t64_manifest_check.c:374-393` refuses a top-level `path` unless `commit` is in `distribution`. The upstream path goes in `source.path`.
6. **`state_domain_for` falls back to the state 25 domain** (`core/t64_state.c:2968-2970`). Without an explicit v27 branch, si-v3 exports the v25 domain text.
7. **`state_container_version_for` returns 1 for every state except 26** (`core/t64_state.c:123-126`). 27 must map to 3; the comment at `:118-122` also becomes false.
8. **`digest-sweep.py` slices the last four ids:** `scripts/digest-sweep.py:90` `SI_IDS = SHIPPED_IDS[-4:]`. Appending si-v2 ids at the end of `SHIPPED_IDS` (`:67-88`) silently moves the slice.
9. **Unregistered `-si-v3` string:** `core/tests/test_profile_v26.c:647` (the only tracked use). Rename it before the registration commit.
10. **"provisional" in installed headers:** `scripts/check-stale-freeze-text.sh:17-20` fails any such word under `core/include/tendies64/`. The only exemption is `t64_facade.h` by exact name (`:48`); its stale sentence at `:6-8` still changes.
11. **Old preflight returns 1 without Docker:** `scripts/preflight-phase12.sh:483-485`. The new `scripts/preflight.sh` prints `linux-compile SKIP (<reason>)`. Keep the Phase 10-12 preflights frozen (closed qualifiers list them).
12. **A bounded-process helper exists:** `scripts/build-qualified-cpu-diagnostic.py:60-90` (`start_new_session=True` at `:64`, `os.killpg` at `:76`). Use it for Docker and `gh`; do not rely on the host `timeout`.
13. **Seals pin RSP body digests:** `scripts/check-rsp-no-hle.py:112-120` (reviewed function sets), `:306` and `:319-323` (whitespace-stripped body SHA-256). Any body edit needs a reviewed digest and a mutation control.
14. **ABI pin sites:** `core/tests/test_api_struct_size.c:117` and `tests/installed-consumer/ops.c:405` use `T64_ABI_VERSION - 1u` (fix first). `core/tests/test_api_surface.c:24` (literal minor 0) and `:72` (`version_of(1u, 0u)`) change with the bump. `:119` sits under the `MINOR > 0u` guard (`:117`) and stays valid at minor 1.
15. **Frozen 1.0 digest:** `docs/abi/header.sha256:1` = `4524c0c3...8020c3  include/tendies64/t64_machine.h`. The `tests/abi-1.0/` copy must match it byte for byte; take it from the tree before the coupled commit.
16. **Test-name contract:** `runner/CMakeLists.txt:176-179` runs `RspEvidenceTests.test_owned_tables_survive_milestone_archive` (`scripts/tests/test_rsp_evidence.py:41`). The GATE-03 rewrite keeps the method name.
17. **Mutant kill regex:** `scripts/p10-mutants.py:99` matches `test_<name>.c:<line>: CHECK failed` (or `CHECK_INT`), so new carry tests must use the shared `T64_CHECK` macros (`tests/t64_test.h:21-44`).

---

## File Classification

Status: **new**, **mod** (edited), **regen** (tool-generated). Match: exact = same role and flow; role = same role, different flow; partial or none = listed under No Analog Found.

| File | Status | Role | Data Flow | Closest Analog (file:lines) | Match |
|------|--------|------|-----------|-----------------------------|-------|
| `scripts/check-planning-readers.sh` | new | lint script | batch scan | `scripts/check-consumer-includes.sh:1-30` | role |
| `scripts/lint-plans.py` | new | plan lint | batch read | none (`.planning/phases/12-minimal-host-playable-homebrew-and-final-bind/12-01-PLAN.md:1-12`) | partial |
| `scripts/preflight.sh` | new | preflight runner | local checks | `scripts/preflight-phase12.sh:120-125, 615-625` | exact |
| `scripts/preflight-regexes.txt` | new | count table | data | `scripts/preflight-phase12-regexes.txt:1-8` | exact |
| `scripts/build-ucode.sh` | new | fetch, verify, stage | file-I/O | `scripts/build-boot-fixtures.sh:215-235, 649-666` | role |
| `fixtures/ucode/include/regdef.h` | new | o32 register header | transform | none (`fixtures/rsp/rsp-smoke.S:16-20`) | partial |
| `fixtures/ucode/regcheck.S` | new | o32 register probe | transform | `fixtures/rsp/rsp-smoke.S` | role |
| `core/tests/test_carry_pins.c` | new | spec-derived unit test | unit | `core/tests/test_vg_gaps.c:1167-1214` | exact |
| `core/tests/test_rsp_dma_beat.c` | new | device unit test (SP DMA) | event-driven | `core/tests/test_sp_dma.c:210-287` | exact |
| `core/tests/test_rsp_*.c` (RSP-06 cases) | new | device unit test | request-response | `core/tests/test_sp_dma.c:288-404` | role |
| tracer observer test (`core/tests/`) | new | public-API test | event-driven | `core/tests/test_sp_dma.c:1756-1790` | role |
| `docs/spec/rsp-corpus-refusals.tsv` | new | refusal ledger | data | `tests/installed-consumer/controls.tsv:1-5` | role |
| `docs/abi/provisional-profiles.txt` | new | id list | data | `docs/abi/status-classes.txt:1-8, 27-29` | role |
| `tests/abi-1.0/include/tendies64/t64_machine.h` | new | frozen 1.0 header | file copy | none (`docs/abi/header.sha256:1`) | partial |
| `tests/abi-1.0/compat10.c` | new | 1.0 consumer | request-response | `tests/installed-consumer/smoke.c`; `scripts/check-install.sh:620-626` | role |
| `fixtures/state/decode_container_v3.py` | new | independent decoder | transform | `fixtures/state/decode_container_v2.py:1-20, 136-137` | exact |
| `docs/spec/state-mutants-v27.txt` | new | mutant rows | data | `docs/spec/state-mutants-v26.txt:1-30` | exact |
| tracer guest source (`fixtures/<name>/`) | new | authored CPU guest | event-driven | `fixtures/title/title.S`; `fixtures/composite/composite.ld:1-6` | role |
| tracer builder (`scripts/build-<name>-fixture.sh`) | new | build script | file-I/O | `scripts/build-composite-fixture.sh:97-124, 162-172` | exact |
| `<phase dir>/13-G5-EXCEPTION.md` | new | fenced record | data | none | none |
| `core/CMakeLists.txt` | mod | build and CTest | build | self: `:174-204, 402-459, 1101-1137, 1398-1406` | exact |
| `runner/CMakeLists.txt` | mod | repo CTest | build | self: `:176-190, 214-234, 960-963` | exact |
| `scripts/check-test-inventory.sh` | mod | inventory gate | batch | self: `:245, 279, 359, 478-487, 622-640, 720-748` | exact |
| `scripts/p10-mutants.py` | mod | mutant table | batch | self: `:73-87, 99, 116, 348-395` | exact |
| `scripts/digest-sweep.py` | mod | digest sweep | batch | self: `:67-90, 385-425, 493` | exact |
| `scripts/list-membership-sites.py` | mod | membership tokens | batch | self: `:28-45` | exact |
| `docs/spec/profile-membership-sites.txt` | regen | membership sites | data | self (90 lines) | exact |
| `scripts/check-rsp-no-hle.py` | mod | RSP seal | batch | self: `:112-148, 306-323` | exact |
| `scripts/check-install.sh` | mod | installed checks | request-response | self: `:612-626, 696-702, 1012-1016` | exact |
| `fixtures/manifest.json` | mod (20 rows) | fixture manifest | data | self: `:36-56` | exact |
| `core/include/tendies64/t64_machine.h` | mod | public header | header | self: `:2, 42-46, 696-710` | exact |
| `core/include/tendies64/t64_facade.h` | mod | facade header | header | self: `:1-8` | exact |
| `core/t64_machine.c` | mod | profile registry | data | self: `:1164-1254, 2472-2478` | exact |
| `core/t64_internal.h` | mod | predicates | predicate | self: `:1401-1410, 1590-1600` | exact |
| `core/t64_state.c` | mod | state container | transform | self: `:123-126, 1805-1818, 2956-2971` | exact |
| `core/t64_digest.c` | mod | state digest | transform | self: `:316-353` | exact |
| `core/t64_rdp.c` | mod | RDP decode | command | self: `:471-476` | exact |
| `core/t64_sp.c` | mod | SP DMA, registers | event-driven | self: `:298, 456-559, 762-770, 856-870` | exact |
| `core/t64_rsp.c` | mod | RSP core | event-driven | self: `:1446-1480, 2130-2195, 2416-2424` | exact |
| `runner/t64_real.c` | mod | runner pairing | data | self: `:1189-1204, 2548-2549` | exact |
| `runner/t64_supervisor.c` | mod | runner pairing | data | self: `:654` | exact |
| `core/tests/test_profile_v26.c` | mod | profile test | test | self: `:647` | exact |
| `core/tests/test_api_surface.c`, `test_api_struct_size.c`, `tests/installed-consumer/ops.c` | mod | ABI pins | test | self: `:24, 72, 117-119`; `:117`; `:405` | exact |
| `scripts/qualify-phase10.py`, `qualify-phase11.py`, `qualify-phase12.py`, `check-consumer-literals.py`, `check-api07-evaluation.sh`, `check-rsp-evidence.py` | mod | closed-phase re-points | batch | self: `:64`; `:75-76`; `:91-92`; `:72, 87`; `:186`; `:495-501` | exact |
| `scripts/tests/test_rsp_evidence.py` | mod | RSP evidence test | test | self: `:41-80` | exact |
| `docs/abi/FREEZE-CANDIDATE.md` | mod | ABI record | record | self: `:136-153, 240-241` | exact |
| `docs/abi/layout.c`, `docs/abi/header.sha256` | regen | ABI record | generated | self: `layout.c:1-9`; `header.sha256:1` | exact |
| `docs/spec/api.md` | mod | API spec | docs | self: `:693` (section 13), `:744` (section 14) | exact |
| `docs/spec/state-container.md` | mod | state spec | docs | self: `:199` | exact |
| `docs/spec/rsp-profile.md`, `docs/spec/rsp-instructions.md` | mod | RSP spec | docs | self: `rsp-profile.md:47-63, 85-131`; `rsp-instructions.md:16` | exact |
| `docs/ci-reviews/LOG.md` | mod | CI timing log | record | self: `:43-45` | exact |
| `.planning/ROADMAP.md`, `AUTONOMY.md`, `REQUIREMENTS.md` | mod | planning text | docs | RESEARCH contradictions 2-3 | n/a |
| `scripts/check-rdp-oracle-authority.py` | read-only | fail-closed gate | batch | `:37-51` (13 pinned paths) | exact |
| `scripts/build-boot-fixtures.sh` | must not change | build script | file-I/O | `:10-12, 36-50, 205-235` | exact |

---

## Pattern Assignments

### A. CTest registration, labels and inventory

**Unit test binary with `--case` names** (`core/CMakeLists.txt:1101-1110`, `test_vg_gaps`):

```cmake
add_executable(test_vg_gaps tests/test_vg_gaps.c)
target_include_directories(test_vg_gaps PRIVATE
  "${CMAKE_SOURCE_DIR}/tests"
  "${CMAKE_CURRENT_SOURCE_DIR}"
  "${CMAKE_SOURCE_DIR}/tools/common")
target_link_libraries(test_vg_gaps PRIVATE t64_core t64_sha256)
t64_target_warnings(test_vg_gaps)
add_dependencies(test_vg_gaps t64-rdp-fill-fixture)
add_test(NAME unit.core.vg.decal-equality
  COMMAND test_vg_gaps --case decal-equality)
```

**Label and COST** (`core/CMakeLists.txt:925-928`; COST only for a test over 10 s, gate G4):

```cmake
set_tests_properties(unit.core.api.abi-version PROPERTIES
  LABELS "unit;phase11"
  TIMEOUT 30
  COST 1)
```

Phase 13 labels: `"unit;phase13"` for core names; `"repo;phase13"` or `"runner;phase13"` for scripts (`tools/abi/CMakeLists.txt:1-4` uses `"repo;phase11"`). Never reuse `phase10`-`phase12` (label equality checks).

**Inventory block** (`scripts/check-test-inventory.sh:359`, `:478-487`): one name per line, closing quote on the last name; `expected_names` concatenates every block in one `printf`. Add `PHASE13_TESTS` and `"$PHASE13_TESTS"` there. The label step in `scripts/preflight-phase12.sh:195-228` is the template for `phase13`.

**Count table** (`scripts/preflight-phase12-regexes.txt:1-8`): `<expected count><TAB><regex>`, raised by the owning plan in the same commit.

Phase 13 registration sites: `core/CMakeLists.txt` (two `add_executable`, `add_test` per name, the `t64-ucode` target); `runner/CMakeLists.txt` (`repo.planning-readers`, `repo.plan-lint-selftest`, `repo.preflight-selftest`).

### B. Core unit tests

**B1. `core/tests/test_carry_pins.c` <- `core/tests/test_vg_gaps.c`** (exact). The header (`:1-18`) states the contract: hand-derived literals from the cited spec, no production helper or emulator output, and a same-setup wrong-value control in each case. Vector shape (`:1167-1183`):

```c
static void case_perspective_floor(void) {
  static const struct {
    const char *name;
    uint64_t base_int;
    uint64_t base_frac;
    uint16_t floor_word;
    uint16_t truncated_word;
  } vectors[] = {
      /* S = -131073, T = 0, W = 131072 */
      {"S lane", UINT64_C(0xfffd000000020000), UINT64_C(0xffff000000000000),
       0x384du, 0x404fu},
```

Control (`:1211-1214`): `write_be16(observed, covered_a)`, `write_be16(wrong, vectors[i].truncated_word)`, then `T64_CHECK_INT(first_difference(...), SIZE_MAX)`. Copy the `authored_texel` helper (`:1068-1071`) and `first_difference` (`:176`); do not include the file. `main` (`:1448-1465`) is the `cases[]` table with `--list-cases` and `--case`. The LOD (3,7) literals stay labelled as regression pins unless re-derived.

**B2. `core/tests/test_rsp_dma_beat.c` <- `core/tests/test_sp_dma.c`** (exact). Per-case `static bool ..._test(void)` with `fixture_create_profile` (`:135`), `fixture_enable_synthetic_image` (`:158`), `advance_to` and `bytes_equal` helpers, and a named array in `main` (`:1756-1790`). Expectation pattern (`:216-218`, `:259-262`):

```c
  bool setup_ok = fixture_create_profile(
      &value, "ntsc-cart-4m-openipl3-rsp-functional-v1");
  ...
    passed = advance_to(value.machine, UINT64_C(12)) &&
             value.machine->sp.active.valid &&
             value.machine->rsp.dma_setup_remaining == 0u &&
```

**B3. `tests/abi-1.0/compat10.c`** (role). `scripts/check-install.sh:620-626` compiles every `tests/installed-consumer/*.c` with one plain `cc` line, skipping `collision.c` and `smoke_main.c`. Keep `compat10.c` under `tests/abi-1.0/` so the glob does not take it; add the new action beside `plain-cc` (`:696-702`, dispatch `:1012-1016`).

**B4. Identity and predicate tests:** `core/tests/test_profile_v26.c:887` (`case_v26_identity`) and `:16-18` (predicate matrix over the registered ids) are the templates for the v27 completeness and matrix cases.

### C. Mutant rows (CARRY-01) - `scripts/p10-mutants.py`

Row shape (`:348-361`, `vg04-floor-off-s`): `id`, `tag`, `expect`, `title`, `edits` (`(path, anchor, replacement)` tuples), `kill` (built by `own_check` at `:102` or `matrix_check` at `:107`), `record`.

```python
        "edits": [
            (
                "core/t64_rdp_tmem.c",
                TMEM_V4_PERSPECTIVE_HEAD + TMEM_V4_S_FLOOR + TMEM_V4_T_FLOOR,
                TMEM_V4_PERSPECTIVE_HEAD + "    (void)s_remainder;\n" + TMEM_V4_T_FLOOR,
            )
        ],
        "kill": [own_check("test_vg_gaps", ["--case", "perspective-floor"])],
```

`TEST_SOURCES` (`:73-87`) gains `"test_carry_pins": "core/tests/test_carry_pins.c"`. `check_anchors` (`:655`) needs each anchor to occur exactly once and each source to be tracked. Verified: `python3 -B scripts/p10-mutants.py --check-anchors` exits 0 on the current tree.

| Mutant | Location | Anchor note |
|--------|----------|-------------|
| rgba8 S, T | `core/t64_rdp_tmem.c:1218-1221`; head `:1199-1200` | start at the rgba8 head (trap 1) |
| projection S, T | `core/t64_rdp_raster.c:556-557` in `project_texture_q16` (`:539`) | single-line `w` form (trap 2) |
| texture `from_major` | `core/t64_rdp_raster.c:495` in `texture_channel_q16` (`:483`) | `dy` line `:494` with `words[offset + 5u]` (trap 3) |
| W-5 payload digest | `core/t64_digest.c:843-846` | `machine->video_packets +` line `:844` is unique |

### D. Corpus fetch and staged build

**D1. `scripts/build-ucode.sh` <- `scripts/build-boot-fixtures.sh`** (role). Fetch, verify, then move (`:223-235`): the second URL is tried only after a transport failure, the hash is checked before the rename, and a bad existing archive is refused (`:217`), not repaired.

```sh
        for binutils_source_url in "$BINUTILS_URL" "$BINUTILS_MIRROR_URL"; do
            if curl --fail --location --silent --show-error --proto '=https' --tlsv1.2 \
                --connect-timeout 10 --max-time 60 \
                --output "$download" "$binutils_source_url"; then
                binutils_fetched=true
                break
            fi
        done
        [ "$(sha256_file "$download")" = "$BINUTILS_SHA256" ] || \
            die 'downloaded Binutils source does not match its official release hash'
        mv "$download" "$archive"
```

Hash helper: `sha256_file` (`:47-50`) over `sha256_stream` (`:36-44`, shasum or sha256sum). Staging (`run_build`, `:649-666`): `mktemp -d`, `trap cleanup EXIT HUP INT TERM`, verify, then install. The ucode builder uses the same shape with whole-set verification.

**D2. RSP assembler and linker flags** (`scripts/build-rsp-smoke.sh:174-175`): `"$AS" -32 -mips3 -EB ... fixtures/rsp/rsp-smoke.S` and `"$LD" -m elf32ebmip -EB -T fixtures/rsp/rsp-smoke.ld`. The ucode recipe uses the o32 mips1 flags from RESEARCH R-UCODE02; keep the linker form.

**D3. Manifest identity check** (`scripts/build-composite-fixture.sh:162-172`): `jq` over `.entries[]` compares the built sha256 and size with the row. Use it for the six segment rows, which carry no path.

**D4. CMake target** (`core/CMakeLists.txt:434-451`, the title fixture): `add_custom_command(OUTPUT ... COMMAND sh scripts/build-title-fixture.sh --build DEPENDS ...)`, `add_custom_target(...)`, `add_dependencies(<target> t64-boot-fixtures)`. Copy for `t64-ucode`. Custom targets are not ALL (`core/CMakeLists.txt:204`, `:227`, `:449`); reach `t64-ucode` from a test through `add_dependencies` as `core/CMakeLists.txt:457` does for `test_tracer`.

### E. Manifest rows - `fixtures/manifest.json`

Row to copy (`:36-56`, `openipl3-compat-asset`): `id`, `source` (`repo`, `revision`, `path`), `build` (`recipe`, `toolchain`), `sha256`, `size`, `profile`, `source_rights`, `binary_rights`, `distribution`, `rights_evidence`, `notices`, `expected`. For the 14 ucode source rows: `profile: "build-input"` (`fixtures/manifest.schema.json:57` pattern allows it), `expected.kind: "regression-pin"` (enum at `:77-82`), `distribution: ["build-only"]`, `binary_rights: "cleared"`, and `source.path` set to the upstream path. The 6 segment rows follow the same keys with the authored tracer's build recipe.

Checker rules: `tools/manifest/t64_manifest_check.c:330-400` (`check_entry`), `:388-392` (`M-BYTES-NOT-PERMITTED`). After each append run `harness.rdp-oracle-authority` (`runner/CMakeLists.txt:960-963`).

### F. Oracle authority, planning lint and preflight

**F1. `scripts/check-rdp-oracle-authority.py`** (read-only gate). `EXPECTED_CORPUS_PATHS` (`:37-51`) pins 13 files; `_verify_corpus` (`:295`) hashes them with `git hash-object` and checks the bound manifest rows. Do not add ucode paths to the corpus set.

**F2. `scripts/check-planning-readers.sh` <- `scripts/check-consumer-includes.sh`** (role). Its header (`:1-30`) defines the three modes (scan the repo, `--root DIR`, `--selftest` with seeded copies), a `RULE path:line: text` finding format, and an exit-code contract. Reuse it; the readers lint takes no path argument.

**F3. `scripts/preflight.sh` <- `scripts/preflight-phase12.sh`** (exact). Step runner (`:120-130`) and the ordered list (`:615-625`):

```sh
step() {
  _pf_name=$1
  shift
  if "$@"; then
    :
  else
    echo "[preflight] $_pf_name FAILED"
    exit 1
  fi
```

Replace the Docker `return 1` (`:483-485`) with a SKIP line; bound each `docker` and `gh` call with F4.

**F4. Bounded call** (`scripts/build-qualified-cpu-diagnostic.py:60-90`, `run`): `subprocess.Popen(..., start_new_session=True)` (`:64`), a deadline loop, `os.killpg(process.pid, signal.SIGKILL)` (`:76`), then a group-empty check. Use it for `docker info`, `docker image inspect`, both `docker run` calls and `gh run list`, with a 2 s heartbeat and 15 s silence.

**F5. GATE-03 re-points (verified):** `scripts/check-consumer-literals.py:72, 87`; `scripts/qualify-phase10.py:64`; `qualify-phase11.py:75`; `qualify-phase12.py:91`; `scripts/check-api07-evaluation.sh:186`; `scripts/check-rsp-evidence.py:500`; `scripts/tests/test_rsp_evidence.py:43`. The archive convention is `.planning/milestones/v1.1-phases/` (tracked, 180 files); the target `v1.2-phases/` does not exist yet.

### G. Spec and ABI record formats

**G1. `docs/spec/state-mutants-v27.txt` <- `docs/spec/state-mutants-v26.txt`** (exact). Rows: `name :: STATUS :: REASON :: section id :: RULE` (e.g. `:30`: `v26-depth-address-beyond-ram :: STATE_RANGE :: FIELD_RANGE :: 8 :: ADDR_RANGE`).

**G2. `docs/abi/provisional-profiles.txt` <- `docs/abi/status-classes.txt`** (role). Header block of `:1-8` states the row format; rows such as `:27` (`T64_STATUS_OK :: 0 :: ok :: n/a :: ...`). One row per provisional id; a repo check requires each row to be a registered id.

**G3. `docs/spec/rsp-corpus-refusals.tsv`** (role). TSV convention: comment lines, then TAB columns (`tests/installed-consumer/controls.tsv:1-5`; `tools/rights/pii-history-waivers.tsv:1-4`). No raw instruction words.

**G4. Amendment log** (`docs/abi/FREEZE-CANDIDATE.md:240-241`): `| date | golden | change | defect evidence | consumer suite run | new minor |`. Procedure (`:136-153`): header and package edit, `layout --write`, dated row first, build and install, `freeze --write`. `scripts/check-abi.py:718` (`AMENDMENT_ROW_RE`) counts every dated row.

**G5. Installed header** (`core/include/tendies64/t64_machine.h`): `:2` ("bound at 1.0"), `:42-46` (major 1, minor 0), `:696` (V1), `:700-710` (V2 comment and define). The V3 constant goes beside V2; the comment that says only 1/25 and 2/26 pair must change. `t64_facade.h:1` is PROVISIONAL (exempt by name); `:6-8` is the stale sentence.

**G6. Frozen 1.0 copy:** `tests/abi-1.0/` bytes must match `docs/abi/header.sha256:1`. The negative control compiles the same file against the installed 1.1 header and expects the compile-time assert to fail (RESEARCH R-API08b).

### H. Profile family, state 27, container V3

**H1. Descriptor family** (`core/t64_machine.c:1164-1254`): `T64_SI_V2_FAMILY_COMMON_FIELDS` holds the version tuple (`:1220-1222`, 13/21/26) and text fields (`boot_status`, `sp_model_version` at `:1182`). Four rows, each `static const t64_profile_descriptor ... = { .struct_size, .profile_id, .save_kind, T64_SI_V2_FAMILY_COMMON_FIELDS};` (`:1231-1254`). Copy for `T64_SI_V3_FAMILY_COMMON_FIELDS` (14/22/27) and the `-si-v3`, `-e4k`, `-e16k`, `-s32k` rows; extend the id strings at `:2472-2478`. Text fields are 64 bytes (`T64_PROFILE_TEXT_CAPACITY`, `core/include/tendies64/t64_machine.h:49`); change each in the commit that implements the behavior.

**H2. Exact-tuple predicates** (`core/t64_internal.h:1401-1410`):

```c
static inline bool t64_has_si_v26_profile(const t64_machine *machine) {
  return machine != NULL && machine->profile.descriptor_version == 13u &&
         machine->profile.machine_model_version == 21u &&
         machine->profile.state_serialization_version == 26u;
}
/* SI device family: the exact 12/20/25 tuple or the exact 13/21/26 tuple. */
static inline bool t64_has_si_profile(const t64_machine *machine) {
  return t64_has_si_v25_profile(machine) || t64_has_si_v26_profile(machine);
}
```

Add `t64_has_si_v27_profile` (14/22/27) and extend `t64_has_si_profile` (settles DP reach, per CONTEXT).

**H3. Plumbing that must learn 27:** `core/t64_state.c:123-126` (container map), `:2956-2964` (`state_version_registered`, `STATE_VERSION_REGISTERED_V26` pattern), `:2968-2970` (`state_domain_for`, trap 6); `core/t64_digest.c:316-321` (`has_v26_state`, `has_v25_framing`) and `:347-353` (hidden depth table; add a "has depth-state" predicate for 26 and 27); `runner/t64_real.c:1189-1204` and `:2548-2549` (closed pairing and format set); `runner/t64_supervisor.c:654`.

**H4. State 27 widenings:** the v26 depth scalars and their rule (`core/t64_state.c:1816-1818`, `(depth_address & UINT32_C(7)) == 0u`) and the SetZImage refusal (`core/t64_rdp.c:471-476`, `(word & UINT64_C(0x00fffffffc000000)) != 0u`). Add a version-27 branch beside each; leave the v26 branch unchanged.

**H5. Decoder** (`fixtures/state/decode_container_v3.py` <- `fixtures/state/decode_container_v2.py`): docstring (`:1-20`) explains the one-file-per-version rule; `expected_container_version` (`:136-137`) is the pairing rule. Do not edit the v1 or v2 decoders.

**H6. Spec:** add a "## Container v3 (state 27)" section beside "## Container v2 (state 26)" (`docs/spec/state-container.md:199`).

### I. RSP behavior (RSP-06, RSP-07)

**I1. DMA preflight split** (`core/t64_sp.c:456-559`; the callers are `core/t64_rsp.c:2130, 2158, 2195`). The preflight returns one status for three causes. The exclusion that stays is the ACTIVE_IMEM_WRITE refusal (`core/t64_sp.c:545`, helper `:298`):

```c
  if ((machine->rsp.sp_status & T64_RSP_STATUS_HALT) == 0u &&
      descriptor->imem && descriptor->dram_to_sp &&
      rsp_pc_overlaps_dma_beat(internal_offset,
                               machine->rsp.pc & UINT32_C(0x00000fff))) {
    machine->rsp_observed_refusal_reason =
        T64_RSP_REFUSAL_ACTIVE_IMEM_WRITE;
```

The bank-conflict stall and refusal assignments to split: `core/t64_rsp.c:1473-1476`, `:2147-2152`, `:2181-2184`. The exclusion text goes into REQUIREMENTS RSP-07, the ROADMAP criterion and the VER-08 limits (CONTEXT).

**I2. SP_STATUS write** (`core/t64_sp.c:762-770`, `write_rsp_status(machine, command, origin)`): bits decoded at `:765-766`; `t64_rsp_validate_status_command` at `:770`. The RSP-06 mask (bits 25-31 ignored) goes before the validator; the raw word stays in the trace.

**I3. SP_PC write** (`core/t64_sp.c:860-870`): gated by `t64_has_rsp_functional_profile(machine)`; a running write refuses with `T64_RSP_REFUSAL_RUNNING_PC_WRITE` (`:861-865`); an accepted halted write sets `rsp.pc` (`:868`). RSP-06 clears the delay flags here for new ids.

**I4. BREAK** (`core/t64_rsp.c:2416-2424`): sets HALT and BROKE, clears delay flags when `was_delay_slot`, raises the SP interrupt when INTR_BREAK is set. RSP-06 changes the PC for new ids; the legacy PC rule is documented at `docs/spec/rsp-profile.md:60-63`.

**I5. Seals:** `scripts/check-rsp-no-hle.py` reviewed sets (`:112-120` DMA API, `:133-148` status and SP functions) and digests (`:306` `t64_rsp_issue_event`, `:319-323` SP DMA, status and write functions). `repo.rsp-no-hle` (COST 48, `runner/CMakeLists.txt:182-190`) fails until the digest is reviewed.

**I6. Spec text:** `docs/spec/rsp-profile.md:47-63` (SP control; the BREAK sentence at `:60` becomes legacy-only), `:85-131` (DMA conflict policy), `docs/spec/rsp-instructions.md:16` (BREAK row).

**I7. Old-profile pins (do not edit):** `core/tests/test_rsp_control.c:1733-1866`.

### J. Digest sweep and membership

**J1. `scripts/digest-sweep.py:67-90`**: `SHIPPED_IDS` (21 ids, the si-v1 four last) and `SI_IDS = SHIPPED_IDS[-4:]` (`:90`). Keep `SI_IDS` on si-v1 after inserting si-v2 ids (trap 8). New ids enter through `--head-extra-id` (`:493`).

**J2. `scripts/list-membership-sites.py:28-45`** (`MEMBERSHIP_TOKENS`, a tuple of token strings ending with `"t64_has_si_v25_profile"`, `"t64_has_si_v26_profile"`). Add the v27 predicate and any new version field, then regenerate `docs/spec/profile-membership-sites.txt` with `python3 -B scripts/list-membership-sites.py --print`. `repo.si-membership-sites` (`runner/CMakeLists.txt:214-217`) runs `--check`.

### K. Tracer guest and builder

**K1. Guest and linker:** `fixtures/title/title.S` and `title.ld` (authored CPU guest); `fixtures/composite/composite.ld:1-6` (`ENTRY(_start)`, `__t64_rom_clock`, `__t64_rom_crc2`).

**K2. Builder:** `scripts/build-composite-fixture.sh:97-124` (`build_variant`: `as -32 -mips3 -EB`, `ld -m elf32ebmip -EB -T`, `objcopy -O binary`, completion symbol must be a `break`, `t64_rom_pack`), `:162-172` (manifest identity). Keep `--build` and `--qualify`.

**K3. RSP words:** `fixtures/rsp/rsp-smoke.S:5-6` (`.set mips3`, `.set noreorder`) and the `.macro RSP_*` packers (`:16-20`) that emit raw `.word` encodings. The queue tracer's expected words and `regcheck.S` use this style.

**K4. Observer:** `core/tests/test_sp_dma.c:1756-1790` (`--rsp-tracer` named subset) shows the public-API shape.

### L. Process records

**L1. Hosted timings** (`docs/ci-reviews/LOG.md:43-45`): header `| date (UTC) | run id | sha (12) | event | conclusion | wall s | critical path s | gate-linux queue/run s | gate-macos queue/run s | slowest step |`. GATE-04 "before" rows go here; the "after" row needs a pushed head (RESEARCH contradiction 7).

---

## Shared Patterns

### Exact-tuple predicate gating
**Source:** `core/t64_internal.h:1401-1410`, `:1590-1600` (`t64_has_rsp_functional_profile`)
**Apply to:** every new behavior (RSP-06, RSP-07, state 27 rules, DP reach). New behavior sits behind a new predicate; legacy tuples keep their results.

### CTest names, labels and the inventory block
**Source:** `core/CMakeLists.txt:925-928`, `scripts/check-test-inventory.sh:245-363, 478-487`, `scripts/preflight-phase12.sh:195-228`
**Apply to:** every new name: one `PHASE13_TESTS` entry, the `phase13` label, and a count row in `scripts/preflight-regexes.txt`.

### Fail-closed fetch, verify, then move
**Source:** `scripts/build-boot-fixtures.sh:215-235, 649-666`
**Apply to:** `scripts/build-ucode.sh` (second URL only after transport failure and only for pinned-hash bytes; refuse, never repair).

### Seeded-tree selftests for lint scripts
**Source:** `scripts/check-consumer-includes.sh:1-30`, `scripts/check-stale-freeze-text.sh` (`--selftest`)
**Apply to:** `scripts/check-planning-readers.sh` (five seeds and a clean control) and `scripts/lint-plans.py` (`repo.plan-lint-selftest` on generated temp trees).

### Unique mutant anchors and bounded external calls
**Source:** `scripts/p10-mutants.py:655-690` (`check_anchors`); `scripts/build-qualified-cpu-diagnostic.py:60-90`
**Apply to:** every CARRY-01 row (traps 1-3) and the preflight's Docker and `gh` probes (F4).

---

## No Analog Found

| File | Role | Data Flow | Reason |
|------|------|-----------|--------|
| `<phase dir>/13-G5-EXCEPTION.md` | record | data | No fenced record exists. Use RESEARCH R-GATE06 (one fenced `g5-exception` block). |
| `scripts/lint-plans.py` | plan lint | batch read | No plan lint exists. Input shape: PLAN frontmatter (`12-01-PLAN.md:1-12`: `files_modified`, `requirements`, `<task` count); finding format from `check-consumer-includes.sh`. |
| `fixtures/ucode/include/regdef.h` | o32 header | transform | No o32 header in the tree. Names and `fp` = `$30` per RESEARCH R-UCODE02; macro style from `fixtures/rsp/rsp-smoke.S:16-20`. |
| `tests/abi-1.0/include/tendies64/t64_machine.h` | frozen copy | file copy | Byte copy of the 1.0 header; check against `docs/abi/header.sha256:1`. |
| tracer guest ROM contents | authored CPU guest | event-driven | No queue-driving guest exists. Build shape from `fixtures/title/title.S`; protocol from RESEARCH R-RSP08 (not from upstream text). |
| upstream microcode fetch (14 files) | fetched source | file-I/O | No existing microcode fetcher; reuse D1 only. |

---

## Metadata

**Analog search scope:** `core/`, `core/tests/`, `runner/`, `scripts/`, `scripts/tests/`, `tools/abi/`, `tools/manifest/`, `tests/installed-consumer/`, `fixtures/` (manifest, rsp, title, composite, state), `docs/spec/`, `docs/abi/`, `docs/ci-reviews/`, `.planning/milestones/`.
**Files read or grepped:** about 45 tracked files. Read-only: no builds, no network, no commits.
**Check run:** `python3 -B scripts/p10-mutants.py --check-anchors` (exit 0).
**Pattern extraction date:** 2026-12-01
