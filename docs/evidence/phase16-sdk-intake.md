# Phase 16 SDK and Toolchain Intake

**Status:** The official package was acquired into ignored intake after the identity and local-use gate was recorded. Its byte digest, package metadata, paths and links were checked; data-only extraction and one bounded compiler identity smoke passed. No SDK build, ROM build, or guest has run.

## Selected source and release

- Stable SDK source: [`n64brew/libdragon`](https://github.com/n64brew/libdragon), `trunk` at `98154dafd5ac50e74ee09a5de1035d24a53f54f0`.
- Official package: DragonMinded/libdragon release `90302202`, tag `toolchain-continuous-prerelease`, asset `564528692`, `gcc-toolchain-mips64-amd64.deb`.
- Exact download URL: <https://github.com/DragonMinded/libdragon/releases/download/toolchain-continuous-prerelease/gcc-toolchain-mips64-amd64.deb>
- Published size and SHA-256: `105106762` bytes; `fac8e6572493a66468b7d45df41b042f90b1a630ec96aa218bd5fb1f320a0a4d`.
- The official release names GCC 16.2.0, Binutils 2.45, Newlib 4.4.0.20231231, GDB 16.2, GMP 6.3.0, MPC 1.3.1, and MPFR 4.2.1, and states that the toolchain is GPLv3. The exact official release, workflow-run and compare JSON responses are retained under ignored `build/phase16/intake/`.

## Source/build relationship

The release page's `target_commitish=trunk` is a moving branch name, not an immutable build pin. The release description says it was generated from the DragonMinded stable `trunk` on 2026-09-15. The matching successful official `Build-Native` workflow run is run `34909605681` (workflow `46486397`), with immutable `head_sha=e356bf3f56f7afbf7e5246329562f145965cfdfc`; the release name includes that run ID. The run completed successfully on the `trunk` push.

The current selected `n64brew/libdragon` source is a descendant of that exact build-source commit: the official compare API reports `e356bf3f...` as the merge base and `98154daf...` as exactly two commits ahead. The pinned `tools/build-toolchain.sh` blob is identical at both commits (`e1e5046967fb23a4715ef3cb2c556c6f3efbeb4c`). The only intervening changes are repository URL/documentation text in `README.md` and URL/changelog strings in the toolchain workflow. No toolchain version, target, configuration, or patch changes occurred between the release build source and selected SDK pin. The toolchain build script's target default is `mips64-elf`; the selected `.deb` and existing local runner image are both `amd64` host artifacts.

This closes the source/recipe identity question using official release and Actions metadata plus commit/blob identity, without treating the mutable `trunk` name itself as a pin. Package bytes were not acquired until this provenance and the private local-use rights decision below had been written to the lock and evidence files.

## Local-use rights and scope

The official release identifies this as GPLv3. GNU GPLv3 section 2 explicitly grants permission to run an unmodified program and allows running covered works that are not conveyed. The planned use is private local host tooling for compiler identity qualification and the Phase 16 local guest build. The package will not be installed on the host, committed, uploaded, included in public CI, published, or redistributed. Retain the package and extracted objects only under the ignored `build/phase16/intake/` directory through Phase 16 verification, then remove them. The package control field says `License: GPL`; its control archive contains only `control` and `md5sums`, with no maintainer scripts. There is no standalone COPYING/copyright file in the payload, so the official release's explicit GPLv3 statement is the version-specific license evidence. Local private execution passed this gate; any later distribution or generated artifact requires its own rights review.

## Existing offline image

Use only the image already present on this machine: `catthehacker/ubuntu:act-24.04`, local image ID `sha256:7d95db24dde3481619581f7e0b06b1aaa57d1aab2cf0e1da0521c5309a308212`, `linux/amd64`, repository digest `catthehacker/ubuntu@sha256:51fdb5d2f9f4c747cf3966512cd691a090792517d77a22b33b928fad231ff790`. Local OCI labels identify provider `catthehacker` and source revision `b84b223032d1cab44ba75d0d2b5bd790046c63ac`. The OCI source URL label has an extra path segment; the exact revision exists in the provider's public [`docker_images` repository](https://github.com/catthehacker/docker_images). Use the already-present image by immutable ID with network disabled and pulls disabled; do not export or publish it.

## Package inspection, extraction and identity smoke

Before archive inspection, the downloaded package measured exactly `105106762` bytes with SHA-256 `fac8e6572493a66468b7d45df41b042f90b1a630ec96aa218bd5fb1f320a0a4d`. A disposable copy was changed at byte zero; its hash `c846a6bb51aa44a3b57180125465b006b2ea22a91b0ae7cb14a1adae6b0261eb` failed the expected-digest comparison before any archive reader or extraction command was invoked, and the copy was removed.

Package inspection used `/usr/bin/dpkg-deb` version `1.22.6 (amd64)` with SHA-256 `fc9dde782ca8309b65ab92e61d13318bf463cd1aa71daa8967b87b81b48b63d2` from the immutable local image. Control metadata says package `gcc-toolchain-mips64`, version `16.2.0.34909605681`, architecture `amd64`, installed size `367231` KiB, maintainer `N64 Brew Community`, and license `GPL`. The control archive lists only `control` and `md5sums`: no `preinst`, `postinst`, `prerm`, `postrm`, or other maintainer script is present.

The payload inventory contains 2,386 entries: 135 directories, 2,227 regular files, 18 hard links, and 6 symbolic links. Every member path is relative and traversal-free; all link targets are relative, traversal-free and resolve to listed package members. The top-level payload is confined to `./etc`, `./opt`, and `./usr`. The full control report, payload listing, executable-mode path list, and ELF runtime review are kept in ignored intake files.

Only after this inspection, `dpkg-deb --extract` (data archive only; no package installation or maintainer hooks) extracted to ignored `build/phase16/intake/toolchain/`. The compiler path is `build/phase16/intake/toolchain/opt/libdragon/bin/mips64-elf-gcc`, mode `-rwxr-xr-x`, SHA-256 `69b0982faffa31a1ec38a881048427cd9b011cd23f3356050a393d588419dfff`. ELF review showed interpreter `/lib64/ld-linux-x86-64.so.2` and `libc.so.6`; the `cc1` compiler subprocess additionally needs image libraries `libz.so.1`, `libzstd.so.1`, and `libm.so.6`. These paths belong to the pinned Linux image; the host received no toolchain installation. The review utility is GNU `readelf` 2.42 from the image, SHA-256 `64c58e15274bbbb5153f31078e455e9e77ee5f51489e709bba5bb788ce9df2b0`.

The only package executable started was the identity smoke target. It ran in the pinned image by immutable ID with `--pull=never`, `--network=none`, read-only root and toolchain mounts, no capabilities, non-root UID, 1 CPU, 512 MiB, 32 PIDs, and a 10 second timeout per invocation:

```sh
/opt/libdragon/bin/mips64-elf-gcc -dumpmachine
/opt/libdragon/bin/mips64-elf-gcc --version
```

Output was `mips64-elf` and `mips64-elf-gcc (GCC) 16.2.0`. No compiler source input was compiled; no ROM or guest was produced or executed. All task containers used `--rm` and exited; the temporary noexec `/tmp` mounts are gone. The one exited container visible in Docker inventory predates this task and was left untouched.

The machine-specific package, extracted tree, raw API metadata and command reports remain ignored and local under `build/phase16/intake/`. `fixtures/phase16/sdk-lock.json` and `build/phase16/intake/package-check.json` hold the portable and machine-verifiable receipt. The package is cleared for private local use; the following sections record the scoped source closure and the separate generated-output gates.

## Pinned source closure and rights

The selected tree API returned 801 entries with no gitlinks. Only named files from the pinned commit were fetched; no repository clone or archive was used. The receipt at `build/phase16/intake/sdk/source-fetch-receipt.tsv` contains 342 upstream path/blob/SHA-256/size identities and has SHA-256 `ff4f1b7b65a820efca32856093550cafb47630521647820932dcaf891812a3e1`. It records the original `boot/loader.c` identity even though its mixed raw bytes were removed after deriving a sanitized fontless copy. The staged source set contains 341 verified upstream files plus the derived loader below; no font asset, generated upstream boot header, or IPL3 binary is retained.

The ordinary libdragon source, public headers, module makefiles, linker scripts, and exact `n64sym` and `n64elfcompress` dependency closure are pinned in `fixtures/phase16/sdk-lock.json`. Non-IPL3 source inputs are cleared for private local build use under the following notices:

| Source group | Governing notice and local-use result |
| --- | --- |
| libdragon root and boot code | Root `LICENSE.md` is The Unlicense. The boot code files below have no separate boot license path in the pinned tree or conflicting source-header notice. |
| FatFs | `src/fatfs/License.md`; local use is permitted, with notice retention required on redistribution. |
| Opus | BSD 3-Clause notices embedded in `src/audio/opus/**`; local use is permitted, with notice conditions applying to redistribution. |
| libxm | WTFPL v2 notices in the source files; local use is permitted. |
| `src/regs.S` | Cygnus Support's permissive permission notice; local use is permitted, with the notice retained on redistribution. |
| libdragon built-in fonts | `src/rdpq/rdpq_font_builtin.c` contains monogram and at01 data. The pinned `examples/fontgallery/assets/monogram.txt` and `at01.txt` notices identify those as CC0. These SDK fonts are separate from the boot error font; no TTF files were acquired. |
| `n64sym` | The Unlicense. It is staged as a planned local host tool and was not built or run. |
| `n64elfcompress` dependencies | The tool is Unlicensed. Its inputs include LZ4 BSD-2, APultra and libdivsufsort permissive notices, Shrinkler's pinned tool license, `stb_ds.h` public-domain option, and the LGPL-2.1-or-later `mips_elf.h`. They are staged for private local use only; the host tools were not built or run. |
| `n64tool` | GPL-2.0-or-later source; GNU GPLv2 section 0 leaves running the program unrestricted. Plan 01 did not build or run it. Private local build/run is cleared only for Plan 03's ignored tool path with the project-owned no-payload `ipl3.h` placeholder as the sole include and one verified custom `N64_ROM_HEADER`; do not convey the SDK source/tool binary or use stock/default IPL3 bytes. Exact ROM composition remains a separate pre-use gate. |

The source-byte allowlist is recorded in ignored `build/phase16/intake/ready.json`. All 336 allowlisted source, recipe, header, linker, and dependency paths match their recorded SHA-256 values. Disposable inventory copies verified refusal of a missing required path, an unexpected font asset path, and a changed source digest. This receipt clears the scoped source inputs only; it does not clear any generated boot or ROM bytes, linked member composition, or guest execution.

## Boot source route and stock IPL3 stop

The pinned `boot/Makefile` blob is `57680fcdc3514127b2a8c7b9a48c81d908aae02b`. With `PROD=1`, its source objects are `boot/ipl3.c`, `boot/minidragon.c`, `boot/rdram.c`, `boot/ique_trampoline.S`, `boot/entropy.c`, and `boot/loader.c`; its linker script is `boot/ipl3_prod.ld`. It adds `NDEBUG`, so the included `boot/debug.h` makes `debugf` empty and `usb_init` a no-op; the production object list does not include `boot/debug.c`. The pinned source/header/link files were fetched and blob-verified, except the original mixed `loader.c` described below. Their individual blob identities are in the lock file.

The original `boot/loader.c` identity is Git blob `ba9bc92feecefdc87b5de15610ff92f656b1c689`, 15,885 bytes, SHA-256 `305f3708fad6aec4da5b1c81a57d800fc30b91383d2983531e51721df16f1b75`. That file mixes Unlicense source with a small inline error-font table and a text-rendering path. Its raw staged copy was removed and will not be committed or used. The ignored derived candidate at `build/phase16/intake/sdk-fontfree/boot/loader.c` removes the glyph table, message strings and drawing path, replacing fatal display with a no-display halt; its SHA-256 is `9bbb77bf6d978a13c3f0b169968e259ae87b478c350bbd854f0275c5286c0552` (11,217 bytes). The candidate was only inspected and hashed; it has not been compiled or run.

There is an upstream documentation mismatch to preserve in the review. `boot/assets/README.md` (blob `576587779b410e7185d3f43dc21797f5980737df`) calls `boot/assets/font.png` (metadata-only blob `2c85be884778987f20b41ca3d510f30a4d79d6ac`) Simple 5x8 by Atom596 under 1001Fonts FFC. `boot/assets/Makefile` (blob `612345c860b0e858d4b83871842e9b7b3c4e9bdd`) describes generating `font.h` from that PNG and converter `font_conv.py` (metadata-only blob `3bd75a87122bbd00773ddc062b4a257260829aa3`). However, the pinned production Makefile and source include scan have no dependency or include for that generated header. The source tree's checked-in `boot/bin/ipl3_prod.z64` (blob `1702dfb90f9c8c624bc8f5a36c112817b85cde2c`, 6,344 bytes) has no recorded generated-content relationship to the pinned sources. Therefore the stock binary and generated `tools/ipl3.h` (blob `aaf03988d68c455d689f74b5e24e54996df3606e`) remain excluded. The font license allows local app embedding only when the application does not distribute the font file, but forbids adapting the typeface without written author permission. The owner selected the source-derived fontless route, so no permission request is needed unless the stock binary route is reopened.

The pinned `n64.mk` blob is `4024c610b3477d871e2aae6d13c232be17e24cbe`, SHA-256 `7a3aa19e4d2f4aa145b503bf757d59eadb908c6b984c99a4d729f909cf8b7a43`. Its actual hook is `N64_ROM_HEADER` at line 84; there is no `N64_HEADERPATH` variable in this revision. `tools/n64tool.c` is blob `ae8ac1a6e3a731c8fa8cf03f332e82869451d83c`, SHA-256 `cdd6dca2fa4b9d71895a439000cbd23b132bbd25d8b8cff22fb09e019c846f7e`. Its GPL-2.0-or-later source permits running a local copy (GNU GPLv2 section 0); Plan 01 did not build or run it. Plan 03 permits private local execution only after supplying a project-owned no-payload `ipl3.h` placeholder as the sole such input and exactly one verified custom `N64_ROM_HEADER`; neither the SDK source nor tool binary is conveyed. When `--header` is present, the packager copies that input instead of its `default_ipl3` symbol. The placeholder must never provide packaged boot bytes. The earlier private `ready.json` records the intake-time proposal and is retained unchanged; its provisional 4 KiB wording is superseded by Plan 03's measured-size/no-fixed-size contract. No stub or custom header exists yet. Plan 03 must verify the actual custom IPL3/ROM composition before use.

This owner-selected route leaves no open package/source-rights decision for Plan 01: the pinned non-IPL3 sources and sanitized fontless boot candidate are ready for later local build review. The stock production IPL3 and any resulting ROM remain blocked; the custom generated bytes still require the Plan 03 gate. No guest or ROM build was started.

## Exact pre-acquisition evidence sources

- [Official release JSON](https://api.github.com/repos/DragonMinded/libdragon/releases/90302202)
- [Official successful toolchain workflow run](https://api.github.com/repos/DragonMinded/libdragon/actions/runs/34909605681)
- [Official comparison of the package build source and selected stable SDK](https://api.github.com/repos/n64brew/libdragon/compare/e356bf3f56f7afbf7e5246329562f145965cfdfc...98154dafd5ac50e74ee09a5de1035d24a53f54f0)
- [Pinned toolchain build script at package build revision](https://github.com/n64brew/libdragon/blob/e356bf3f56f7afbf7e5246329562f145965cfdfc/tools/build-toolchain.sh) and [selected SDK revision](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/tools/build-toolchain.sh)
- [GNU GPLv3](https://www.gnu.org/licenses/gpl-3.0.en.html), section 2.

The complete structured identities and rights decision are in [`fixtures/phase16/sdk-lock.json`](../../fixtures/phase16/sdk-lock.json). The ignored package and extracted tree will be retained through Phase 16 verification only and then removed.
