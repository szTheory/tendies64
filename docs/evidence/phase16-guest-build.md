# Phase 16 local guest build and byte-composition evidence

**Status:** one private, local-only standard libdragon ROM was built with the reviewed source-derived font-free IPL3 path. The ROM and all toolchain products remain ignored under `build/phase16/guest/`. Neither the guest nor the supervisor was executed. This record does not authorize a first run; Plan 16-07 must review this exact build and binding first.

## Review and input identity

The prerequisite review receipt is [`phase16-review-wave-1.json`](phase16-review-wave-1.json). Its passing review binds commit `0cf8f5f34cae9ac3bc4ea7575f91146e61629a35` and tree `16b7f3d61517f89efea600a3563f314c8c13b082`; both were checked against the local Git objects, and the reviewed commit is an ancestor of this build. Its accepted boot route is `source-derived-fontfree` with loader SHA-256 `9bbb77bf6d978a13c3f0b169968e259ae87b478c350bbd854f0275c5286c0552`. The root `fixtures/manifest.json` remains byte-identical to the reviewed base.

The pinned SDK is `n64brew/libdragon` revision `98154dafd5ac50e74ee09a5de1035d24a53f54f0`; [`fixtures/phase16/sdk-lock.json`](../../fixtures/phase16/sdk-lock.json) is the source, package and tool lock. Its SHA-256 is recorded in the ignored build logs. The allowlisted source set was rehashed before staging: 336 approved identities, plus the source-fetch receipt SHA-256 `ff4f1b7b65a820efca32856093550cafb47630521647820932dcaf891812a3e1`. The guest is authored at `fixtures/phase16/guest.c`, 1,263 bytes, SHA-256 `72519becb9a37a70c8a8e9cdfe7d111e14d843d267f03ea852b571bb4140d726`, from repository commit `3f24c2589c1d8efad957cafd5b67974ab63f965d`. Its project Makefile is 758 bytes, SHA-256 `ee8c7d2d41327a19d34b2a1c80f056da2a50aace767a8c6cbf0c5886be8e4a31`.

## Offline build lane and reproducible staging

The build ran in the already-cached `catthehacker/ubuntu:act-24.04` image by immutable ID `sha256:7d95db24dde3481619581f7e0b06b1aaa57d1aab2cf0e1da0521c5309a308212` (`linux/amd64`, repository digest `catthehacker/ubuntu@sha256:51fdb5d2f9f4c747cf3966512cd691a090792517d77a22b33b928fad231ff790`). Containers used `--pull=never --network=none --platform linux/amd64 --read-only --tmpfs /tmp:rw,noexec,nosuid,nodev --cap-drop=ALL --security-opt=no-new-privileges --memory=8g --cpus=4 --pids-limit=256`; reviewed SDK/toolchain mounts were read-only and only ignored `/work` output was writable. No network, pull, host installation or host package changes were used.

The official toolchain package in ignored intake is release `90302202`, asset `564528692`, 105,106,762 bytes, SHA-256 `fac8e6572493a66468b7d45df41b042f90b1a630ec96aa218bd5fb1f320a0a4d`. It contains GCC 16.2.0, Binutils 2.45 and Newlib 4.4.0.20231231. The cross compiler SHA-256 is `69b0982faffa31a1ec38a881048427cd9b011cd23f3356050a393d588419dfff`; image host GCC/G++ are 13.3.0 and Make is 4.3. The package is GPLv3 and is used only privately in the local build lane; no package or compiler/tool binaries are conveyed.

The ignored build recipe [`build-phase16-guest.sh`](../../build/phase16/guest/build-phase16-guest.sh) rehashes the intake before copying it into a fresh stage, rejects all stock/default boot and external boot-font paths, copies only the reviewed candidate to `sdk/boot/loader.c`, and builds `PROD=1 all`. Its SHA-256 is `79830732acf2a4ddb3c1973944599f8de1b41eea2266b65940518e28dd0ad45d`. The exact successful ROM invocation is preserved in [`package-phase16-guest.sh`](../../build/phase16/guest/package-phase16-guest.sh), SHA-256 `7805e8092cb5387f0a96b3440849803267497c040f35fff6782d89df157991de`:

```sh
cd /work
N64_INST=/work/prefix N64_GCCPREFIX=/opt/libdragon \
  make -j1 V=1 -f /work/guest-source/Makefile \
  BUILD_DIR=. SOURCE_DIR=/work/guest-source \
  N64_ROM_HEADER=/work/fontfree-ipl3.z64 \
  N64_TOOL=/work/prefix/bin/n64tool \
  N64_BACKTRACE_FILE_PREFIX=phase16 libdragon-guest.z64
```

The guarded packager wrapper checks exactly one complete `--header` argument, the fixed reviewed path and its expected digest immediately before invoking the private binary. A dry run checked all three conditional recipe branches for one such header; only the no-DFS/no-MSYM branch ran. No guest or supervisor command was issued.

## Font-free boot input and generated IPL3

The source-derived loader is 11,217 bytes, SHA-256 `9bbb77bf6d978a13c3f0b169968e259ae87b478c350bbd854f0275c5286c0552`; its staged copy has the same bytes. Its pinned original is Git blob `ba9bc92feecefdc87b5de15610ff92f656b1c689`, SHA-256 `305f3708fad6aec4da5b1c81a57d800fc30b91383d2983531e51721df16f1b75`, 15,885 bytes. The original mixed file was not staged or compiled. The reviewed transformation deletes the IPL3 error-glyph table, message drawing path and fatal screen, replacing visible failure with a silent halt; the ELF search, load, decompression and handoff code remains. The original boot font was identified as a rights-bearing source asset in intake and is excluded. No adapted glyph table, stock production IPL3, generated stock `tools/ipl3.h`, or boot-font asset entered the staged build.

The pinned production makefile and linker script are `boot/Makefile` blob `57680fcdc3514127b2a8c7b9a48c81d908aae02b` and `boot/ipl3_prod.ld`. The successful recipe compiled exactly six objects: `ipl3.c`, `minidragon.c`, `rdram.c`, `ique_trampoline.S`, `entropy.c`, and the reviewed overlay `loader.c`; the map and ELF are retained. Compiler options included `-march=vr4300 -mtune=vr4300 -DN64 -Os -ffreestanding -nostdlib -ffunction-sections -G0 -mabi=32 -mgp32 -mfp32 -msingle-float -DNDEBUG`; linking used `-Wl,-Tipl3_prod.ld -Wl,--gc-sections` and the same six objects. The pinned output command was `mips64-elf-objcopy -O binary build/ipl3.elf bin/ipl3_prod.z64`.

The generated custom header `fontfree-ipl3.z64` is 5,584 bytes, SHA-256 `227b557741d3c958ffb5918602d90490dc0b3dba990b3d9cc4bf48f9b0239ee9`; its first four bytes are the big-endian N64 magic `80371240`. The boot ELF is 11,176 bytes, SHA-256 `80a94e273ea5561309cbee6c0554dd57fdb42517857cb32c8791f7259dc68f15`; map is 7,276 bytes, SHA-256 `991cfa9aeb033d83d526637aceb67cbf9bf7e151faee456706c9897996d0d483`.

The actual ELF placement and resulting binary ranges are in `build/phase16/guest/logs/boot-elf-readelf.txt`, `boot-elf-nm.txt`, `boot-elf-disassembly.txt`, and `logs/rom-composition-audit.json`. The linked sections are `.text.dmem` VMA `0xa4000000`, ELF offset `0x1000`, size `0xa8c`; `.text.signature` VMA `0xa4000ff8`, offset `0x1ff8`, size 8; `.text.ique` VMA `0xb0001000`, LMA `0xa4001000`, offset `0x2000`, size `0x40`; `.text.stage23` VMA `0xb0001040`, LMA `0xa4001040`, offset `0x2040`, size `0x590`. The binary ranges measured by the independent composition pass are:

| Range in custom header | Bytes | SHA-256 |
| --- | ---: | --- |
| IPL3 DMEM stage including cartridge header, offset 0 | 2,700 | `f492f8a48164f2dba7bd3f6357534fd2a92f2d9dfd9aba42fae943ebdc36c8f5` |
| IPL3 signature, offset 4,088 | 8 | `72a42df47baa33ba70d61f0bdc6cff6d4044fd1327961376b2053207e2f68d2d` |
| iQue trampoline, offset 4,096 | 64 | `78bb63e497adbaeb45eb6a0e20b34ff77c9671333a8db149918803ab83f9c016` |
| loader stage 2/3, offset 4,160 | 1,424 | `22272476012555f62d16c8caa9c54549d030b3edd1ab059070df10941bcff418` |

The derived IPL3 payload span copied into the packaged ROM is offset 64, 5,520 bytes, SHA-256 `9d1321cfa543df2b4979f7129340dd45ae28a836b8ea3b934c41f5990a173631`. The production link emitted the warning `cannot find entry symbol _start; not setting start address`, and the loader object emitted an unused `io_read8` warning. The assembler also emitted float-register notices from the pinned `rdram.c`. These warnings are retained in raw logs. The ELF entry metadata warning is not treated as a boot/runtime result: this plan inspected section layout and the generated bytes only.

## Private packager, exact header gate and ROM composition

The local `n64tool.c` source is pinned at SDK blob `ae8ac1a6e3a731c8fa8cf03f332e82869451d83c`, SHA-256 `cdd6dca2fa4b9d71895a439000cbd23b132bbd25d8b8cff22fb09e019c846f7e`; its GPL-2.0-or-later terms permit running it locally, but the source and executable stay private/ignored. The packager was compiled with the existing pinned SDK Makefile flags (`-Wno-unused-result` included); the compiled executable SHA-256 is `e7fb4cbaedea1373cb92510cf8fa86d9b6094086d438c48633e4ad8aabf4f7b4`. Its `ipl3.h` dependency file and independent inventory show the sole include was the project-authored 52-byte no-payload placeholder `/work/placeholder/ipl3.h`, SHA-256 `f033a708c96ee6d2c08e6f15323006b771baf7c10f4e72a8597c6997c47bda09`. That one zero byte is a compile-time fallback only; the real header was explicitly supplied and all ROM boot bytes came from the custom header.

Before packager use, the pinned `n64.mk` `N64_ROM_HEADER` hook and fully expanded target command were inspected. Absent and empty header variables failed at make parse with status 2. The wrapper rejected a substituted path, a byte-mutated custom header, and a duplicate `--header` with status 86; all refused output paths remained absent. Results are in `logs/header-refusal-status.txt`; no packager ran during those negative controls. The actual recorded `n64tool` argument vector was:

```json
["--title","Made with libdragon","--header","/work/fontfree-ipl3.z64","--toc","--output","libdragon-guest.z64","--align","256","libdragon-guest.elf.stripped","--align","8","libdragon-guest.elf.sym","--align","8"]
```

The title is the pinned `n64.mk` default because it overrides the guest Makefile's pre-include title assignment. The packager source writes the title at header offset `0x20`, category `N` at `0x3b`, and region `00` at `0x3e` when a custom header is supplied; these are the only 20 changed header-prefix bytes. Every other byte in the 5,584-byte packaged prefix matches the supplied file. The two-entry TOC begins at offset 5,584 and is 1,024 bytes; the compressed stripped ELF begins at 6,656 (256-byte aligned), and the symbol table at 86,072 (8-byte aligned). The gap from 6,608 to 6,656 is 48 zero bytes. The remaining 12,986 bytes to the 131,072-byte ROM size are zero padding. The ROM has magic `80371240` and SHA-256 `bdc226f055984aa114868afef602196c946b10d66212796d67c8b13f8661c979`.

| Retained output | Bytes | SHA-256 |
| --- | ---: | --- |
| Unstripped guest ELF | 520,600 | `5c5b73bda02f540d3c074f6d3352ea8d4bde327836ac24d7a16c432c4fcb9cc1` |
| Compressed stripped ELF in packager | 79,416 | `2e3e989912ece003292b2829c2758a7fba6b253f6d7d65a6b17464d876e542c1` |
| Generated symbol table | 32,014 | `c43a2accf42f38fb19fa453caacedf75ba2bf39be540d106a6c6eeab884694da` |
| Link map | 481,692 | `1296a27ea6bec1c2f699ff7093e39136db7dbadc2f9b59282b34cf8df8cd5cb0` |
| Packaged header prefix | 5,584 | `c60c55adba794918e7a787016cdd197b3b0794b4de1000869a6ae3b75be1f93f` |
| Embedded IPL3 span at ROM offset 64 | 5,520 | `9d1321cfa543df2b4979f7129340dd45ae28a836b8ea3b934c41f5990a173631` |
| N64 ROM | 131,072 | `bdc226f055984aa114868afef602196c946b10d66212796d67c8b13f8661c979` |

## Linked member closure and rights

The pinned link map, compiler-generated dependency files, actual archives, extracted object-member hashes and SDK lock were reconciled in ignored `build/phase16/guest/logs/linked-member-ledger.json` (158,616 bytes; SHA-256 `6a2d320c175f4819ac412747bf746425533fe1ca9042987a43bada76d549a197`) and human-readable `linked-members.md` (50,458 bytes; SHA-256 `37869dc88c867226167aa818707a178a35bc1deeb3e116a92c4b33b53bd469fc`). The machine ledger contains each selected archive member's object size and SHA-256 plus the exact source identity where source is present; Newlib members are tied to their exact packaged archive identity. It also names the four toolchain startup objects and the authored guest object. This local ledger is retained with the generated ROM; the portable manifest stays local-only and has no payload path.

The guest ELF selected 168 archive members: 45 libdragon/linked-system members under the pinned root Unlicense, 2 FatFs members under `src/fatfs/License.md`, and 121 Newlib 4.4.0 members from the exact GPLv3 toolchain package. Four additional startup objects (`crti.o`, `crtbegin.o`, `crtend.o`, `crtn.o`) are from that same package; the fifth direct object is authored `guest.o`. All have local-use authority for this private build, and nothing is conveyed. The linker map names each selected libdragon member; the detailed identity/rights table covers every member. The `libm.a`, `libstdc++.a`, and `libgcc.a` archives were loaded by the link command but contributed zero members. The full SDK archive contains compiled modules that were not selected, including the RDPQ built-in monogram/at01 font module; its source and font assets are separately identified in the pinned lock and intake notice review.

One separate SDK graphics fallback is present in the guest executable: `graphics.o` includes `include/font.h`'s 2,048-byte monochrome `__font_data` array, and `graphics_draw_character` plus `graphics_draw_text` are linked. The exact header is pinned by the lock at SHA-256 `6ec3191b3c0c6e72eaf62b48a808d5a55c02d08ee2118756e3cf7114befdf210` and covered by the SDK root Unlicense in this source tree. It is distinct from the excluded IPL3 error glyphs, external boot-font asset, and unlinked RDPQ CC0 font module. Thus “font-free” here describes the generated boot image and its error-display path; it does not claim that the separate libdragon guest runtime contains no generic graphics font.

`n64elfcompress -c 1` generated the compressor stub from the pinned `src/compress/lz4_dec_fast.S`; the compressed ELF carries the `PT_N64_DECOMP` vendor program header and it is included in the same 79,416-byte packager input. The exact generated source/member and all other linked members are represented in the locked source closure and local ledger. The `n64elfcompress` executable is 286,168 bytes, SHA-256 `dd5449e39e123aa994d4d3ff812d8cec7001ce1b1d448536cf86745f218a9d70`; `n64sym` is 51,432 bytes, SHA-256 `45d692518aa7e59bb16d8809720c489032d45f1f50222efa035fc78759a6b3ab`. These and the GPL packager remain private and ignored.

## Completion boundary and retained warnings

The independently authored contract is `fixtures/phase16/contract.json`; its authoring revision is `723f040be95bb8b7d512eab99a7e89f9c4aa391b`. Its expected transcript is exactly `tendies64 libdragon 21\n` (23 bytes, SHA-256 `96d7cb0584792a14719128b35d2ce224367d1ad6c395daf21d9c2a6a88a18563`). The linked ELF has one global function symbol `t64_phase16_completion_break` at `0x8000e9a8`, file offset `0xf9a8`; its four bytes are `000d000d`, disassembled as `break 0xd` (contract success code 13). It is 4-byte aligned and inside the executable `PT_LOAD` at file offset `0x1400`, virtual/physical address `0x80000400`, file size `0x1d178`, memory size `0x1d930`.

The normal target's compressed ELF is also bound to that exact instruction. Its `PT_N64_DECOMP` helper and compressed load are recorded by `guest-compressed-elf-readelf.txt`. The load at file offset `0x270`, length `0x133c6` (78,790 bytes), has guest virtual address `0x8000a310`, physical destination `0x80000400`, and memory size `0x1d930`. The private audit helper `audit-compressed-completion.py` (SHA-256 `9d5b926a8cdf28494eb65521f3a705967973e61dfd5af08d00539a14211258d7`) decodes that raw LZ4 block with a small standard-library parser and compares all 119,160 decoded bytes with the original executable `PT_LOAD` (SHA-256 `786caf5e964232250c5da3351f5e49bed17fdcc85f9b33ca6d9db0f62544205f`). It confirms the same BREAK bytes at segment offset `0xe5a8` and ELF offset `0xf9a8`; the full result is `logs/compressed-completion-audit.json`, SHA-256 `66284cced05ac70af055a59d11b309018a50a17a7f047399afbdfc558a0db563`. This seals an expected completion event only; it is not evidence that execution reached it.

## Phase-local manifest and pre-run binding

[`fixtures/phase16/manifest.json`](../../fixtures/phase16/manifest.json) contains exactly one `phase16-libdragon-guest` entry, with no payload path, `phase16-unassigned` label, null runtime profile ID in the binding, and `distribution: ["local-only"]`. Its exact SHA-256 is `7163ac97f7972fc270d960d9b2d76bd3a99f86ee9e2c409e11c9b51747b5ace8`. The existing checker command passed with status 0:

```sh
build/gate/tools/manifest/t64-manifest-check --schema fixtures/manifest.schema.json fixtures/phase16/manifest.json
```

The checker binary SHA-256 is `977592bfdd046834a4e2467d9bf56e2c38b84ba7776b24c7148ff5446f12459c`; output was `manifest: entries=1 permitted=0 present=0 skipped=0 errors=0` followed by `ok fixtures/phase16/manifest.json`. The repository-root `fixtures/manifest.json` is unchanged from its reviewed base, and the existing oracle pin/registered inputs were not modified.

[`fixtures/phase16/run-binding.json`](../../fixtures/phase16/run-binding.json) binds this manifest and contract to the exact source commit/content, pinned SDK and local image, private tool identities, authored font-free loader, custom header and embedded IPL3 span, generated ROM/ELF/symbol bytes, TOC offsets, full member-rights ledger, the independent transcript, empty input schedule, exact two-case inventory and completion instruction. `rights.ledger_sha256` binds this complete portable evidence file. `generate-phase16-binding.py` writes that one-way digest after the evidence text is final; the ignored generation helper SHA-256 is `2d5c8af950df78ea354df421412b725d1a351e6c81086106f00be36371ef524a`.

The fail-closed private verifier is `verify-phase16-seal.py`, SHA-256 `44e469503021204ecaf3a9be026c4b9048173e936893379dc5fc1afd4f265f0c`. It reconciles the local manifest, contract, source, boot and ROM bytes, packaged ELF and symbols, per-member rights, and unique executable completion instruction. The control driver `exercise-seal-refusals.py` (SHA-256 `33a5b0d920ab0fe4cb19328880f9f155e9033ce878ba95f91260630540507261`) built nine isolated disposable trees under a task-temporary directory, confirmed each failed at its intended guard, then removed the trees. Baseline verification passed. The individual outcomes are retained in `logs/seal-refusal-results.json` (1,965 bytes, SHA-256 `63387ec33b49c7350f8e85dc9b7f52e3150b86727b569943eb588021ac6777e2`):

| Mutation | Refusal reported |
| --- | --- |
| Changed custom header bytes | `custom-header-input` |
| Changed embedded boot bytes | `embedded-boot-span` |
| Changed ROM payload bytes | `rom-compressed-elf-bytes` |
| Removed a linked member | `linked-member-count` |
| Marked a member right unresolved | `linked-member-rights` |
| Widened manifest distribution | `distribution-lane` |
| Added an entry payload path | `manifest-payload-path` |
| Changed manifest bytes after sealing | `sealed-manifest-digest` |
| Shifted completion PC | `completion-pc` |

All nine were refused with nonzero status; the report records each result. The source-derived header, ROM, ELF and all other generated payloads remain ignored and local-only. No guest or supervisor was launched for these controls.

Raw commands and warnings remain under ignored `build/phase16/guest/logs/`. Two corrected build attempts are documented there: a first host-only `-Werror` build of the upstream packager failed on its existing ignored-result warnings; the pinned SDK `tools` Makefile flags fixed that without source edits. A first guest link passed `LDFLAGS=-t`, which overrode `n64.mk` target flags and caused unresolved references; the normal pinned target without that override completed. One initial dry-run assertion expected only the active make branch, although GNU make prints all conditional branches; it was corrected to assert that each branch carries the same single custom header. The final normal recipe completed and produced the hashes above.

The ignored evidence also retains `tool-identities.txt`, full boot/build/link/compression logs, compile dependency files, exact argv, header refusal records, ELF symbol/disassembly/readelf reports, ROM composition audit, and the machine-readable per-member ledger. There is no guest run output, emulator result, or supervisor evidence for this plan.
