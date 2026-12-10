# Phase 16: Audited Guest Build and First Run - Research

**Researched:** 2026-12-04  
**Status:** Complete for planning; no SDK/toolchain package, ROM, or other guest input was acquired or used.

## Recommendation

Keep the phase's first slice to one authored C guest, the pinned stable libdragon source, the official GCC toolchain package, the normal `n64.mk` `.z64` recipe, its rights/composition ledger, and one bounded attempt through the existing supervised runner. Do not add CPU/OS behavior or a profile before that attempt. Record any admission/boot refusal exactly and carry the reached requirement into Phase 17.

The current candidate source pin is `n64brew/libdragon` trunk at `98154dafd5ac50e74ee09a5de1035d24a53f54f0`. The GitHub API reports this as trunk HEAD, committed 2026-10-05; the project page identifies `trunk` as the stable branch. This confirms the project fan-out's selected pin is still the current stable head. The original `DragonMinded/libdragon` repository was archived 2026-10-01, so new provenance records should name `n64brew/libdragon` as the source location.

The latest published official toolchain release remains `toolchain-continuous-prerelease`, generated 2026-09-15 from the archived `DragonMinded/libdragon/trunk`. It lists GCC 16.2.0, Binutils 2.45, Newlib 4.4.0.20231231, and GDB 16.2, and declares the toolchain GPLv3. The official GitHub release metadata currently exposes a digest for each downloadable asset. The Linux arm64/aarch64 `.deb` assets share SHA-256 `271a6f10c891b316a4e47959698cc7d9a8da1261ca3aa13edea0c82de22bc4b4` (104,141,826 bytes); the Linux amd64/x86_64 `.deb` assets share SHA-256 `fac8e6572493a66468b7d45df41b042f90b1a630ec96aa218bd5fb1f320a0a4d` (105,106,762 bytes). These are published release identities, not a locally verified download. Before acquisition/use, record the exact platform asset, provider, release identity, digest, GPLv3 notice, purpose, and one-phase lifetime; after acquisition, verify local bytes before extraction or execution.

The release metadata alone does not establish that the toolchain package, current stable source, every generated ROM member, and the production IPL3 form a cleared combination. Compare the package's own source/build metadata with the selected libdragon pin. Audit actual library/runtime link members, the selected IPL3 bytes, generated assets, and the authored source before running the image. The root source license is Unlicense, but the repository also contains component notices (including FatFs and build-tool dependencies); do not treat the root license as a complete linked-output inventory. The older D3 review for `ipl3_compat.z64` does not automatically clear the distinct production IPL3 output.

## Source and Build Path

- The pinned `n64.mk` `.z64` recipe builds an ELF, emits symbols, strips a copy of the ELF, compresses the stripped image, and invokes `n64tool` to write the ROM. The default path includes the libdragon IPL3 unless `N64_ROM_HEADER` overrides it. A filesystem image changes the members and layout; omit it for the smallest guest unless the independent contract requires an asset.
- `n64tool.c` is GPL-2.0-or-later and defaults to the `ipl3.h` byte array. The executable is a build tool and must be recorded as such; do not copy it into Tendies64. Its generated IPL3 and every other linked/output member still need their own exact source and rights record.
- The official source repository is stable `trunk`, while preview is the branch where breaking development first lands. Keep the source commit, toolchain package, tool identities, command line, environment, map, symbols, ELF and canonical `.z64` digest in the build receipt.
- The current workstation is Darwin arm64. Existing Docker/act images include Linux amd64 and arm64 variants. The amd64 toolchain package can be used inside the already-present amd64 `catthehacker/ubuntu:act-24.04` image if that is the selected local route; do not fetch a new image just to build this fixture. Record the actual image digest and package digest. Whether the exact phase build should use amd64 or arm64 is an execution choice; preserve the Linux job's required `act` architecture policy for the separate CI preflight.
- Keep downloaded package, extracted toolchain, ROM, ELF, map, symbols, and raw run captures under an ignored phase-local build directory. Commit only sanitized manifests, authored source, the independent expectation, and portable receipts.

## Existing Runner Boundary

- `runner/t64_real.c` caps the real-runner ROM input at 1 MiB. `runner/t64_real_fixture.c` admits exact size/SHA identities with an associated existing profile; the supervisor independently loads the bounded fixture and resolves its exact identity.
- The current positive hello fixture is a prepared warm-entry flat payload under `ntsc-cart-4m-openipl3-warm-v1`. The standard libdragon output is a different artifact with production IPL3 and a compressed-ELF package. It is not in the current exact fixture table, and no additive profile exists yet.
- Therefore, a Phase 16 first attempt may refuse at exact fixture admission before guest progress. The code observation predicts the likely boundary but is not the actual result; preserve the command, exact ROM/build identity, supervisor report and first refusal from the real attempt. Do not call this a guest pass or a production-IPL3 execution result.
- Existing real-runner rows default to a deterministic 600,000 guest-tick cap; named longer rows may use up to 4,000,000. Keep Phase 16's first-attempt bound within the default unless the new guest contract and measured need justify otherwise. The supervisor's wall limit remains a host failure backstop, separate from guest timeout.
- Before running, store the independently expected transcript, the exact build-bound completion event and the full attempted-case inventory. The guest should produce a tiny authored output through libdragon's debug path, then reach an explicit completion marker only if Phase 17's route runs it. A normal `main` return or host process exit is not a guest pass.

## Carry-In Planning

Give the five GATE-07 selected rows named plan scopes: W2's baseline sweep over all 29 currently registered profile IDs in Phase 16; W5's new descriptor policy strings in Phase 17; W1's state-27 documentation correction, W3's changed-path sanitizer evidence, and W4's active R-1/R-2 claim limits in Phase 18. Keep non-selected audit and CARRY-02 rows explicitly disposed. Reuse the fixed v1.2/v1.3 archive paths.

## Verification Guidance

1. Before any package use, verify provider/release identity, published digest, license and intended purpose. Verify actual package bytes before extracting them. Do not acquire or execute the package if provenance or rights remain unresolved.
2. Before building, audit the pinned SDK source closure and toolchain's executable/license inventory. Commit or otherwise seal the independent authored expectation and case inventory before any emulator execution.
3. Before guest use, compare the linker map, `n64tool` inputs and ROM contents against the per-member rights ledger, including the exact production IPL3 and generated assets. Hashes establish identity, not permission.
4. Use the actual production runner and supervisor, not a host-side ELF loader. Retain the first outcome and distinguish admission refusal, guest progress, guest verdict and harness status.
5. Keep the new guest local. Existing authored CI may run separately; a local ROM or its derived result must not be added to public CI/artifacts unless the exact lane and composition are cleared.
6. Phase 16 does not change profile or core behavior, but records the pre-change 29-ID profile baseline. Later behavior/profile changes require the planned close sweep and fresh changed-path sanitizers.

## Primary Sources

- [n64brew/libdragon repository](https://github.com/n64brew/libdragon) — official project page; README describes stable `trunk` and preview branch.
- [Pinned stable `n64.mk`](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/n64.mk) — exact `.z64` recipe and tool inputs.
- [Pinned `tools/n64tool.c`](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/tools/n64tool.c) — GPL-2.0-or-later tool notice and default IPL3 behavior.
- [Pinned root `LICENSE.md`](https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/LICENSE.md) — root Unlicense; per-component notice audit is still required.
- [Official libdragon toolchain release](https://github.com/DragonMinded/libdragon/releases/tag/toolchain-continuous-prerelease) — package/component versions and GPLv3 declaration.
- [Official GitHub release API record](https://api.github.com/repos/DragonMinded/libdragon/releases/tags/toolchain-continuous-prerelease) — asset names, sizes and published SHA-256 digests; the selected download still requires local hash verification.
- Repository observations: `runner/t64_real.c`, `runner/t64_real_fixture.c`, `runner/t64_supervisor.c`, and `fixtures/manifest.json` at the current Tendies64 HEAD.

## Evidence Limits and Unknowns

- The asset digest is from GitHub release metadata; no toolchain binary was downloaded or executed during research.
- The exact package/source build relationship and per-component license closure have not yet been audited against acquired bytes.
- No generated ROM exists yet, so its exact size, linked members, embedded IPL3 digest, assets, rights lane and reproducibility remain unknown.
- No emulator attempt occurred. The predicted exact-fixture refusal remains an inference until the actual supervised run.
