---
phase: 13-corpus-and-queue-transport
plan: 14
subsystem: rsp
tags: [rsp-08, tracer, authored-guest, oracle, expectations-first]
status: complete
requires:
  - phase: 13-corpus-and-queue-transport
    provides: plan 13-05 built queue kernel segments, plan 13-11 sp-break-resume-v1, plan 13-12 sp-dma-beat-priority-v1
provides:
  - fixtures/qtrace/qtrace_oracle.py (expectations, success checker, control checkers, coverage assertions, results decoder, --selftest)
  - docs/spec/rsp-queue-tracer.md (setup contract, command list, IMEM descriptor destination log, expected table, sweep, controls)
  - authored guest, linker script and layout include; scripts/build-qtrace-fixture.sh (--build, --qualify)
  - three build-only ROM manifest rows and target t64-phase13-qtrace-fixture; repo.qtrace-oracle-selftest, repo.qtrace-qualify
affects: [13-15, 13-16]
actuals:
  tokens: 70000
  tasks: 4
  commits: 4
plan_head_before: 4ec54282491b5659707619306f84f2b4092d2d17
plan_head_after: bd908dec1c35f1a417298c6c49ade07bf09ddd92
requirements-completed: []
requirements-partial: [RSP-08]
key-files:
  created: [fixtures/qtrace/qtrace_layout.inc, fixtures/qtrace/qtrace_oracle.py, fixtures/qtrace/qtrace.expected.json, docs/spec/rsp-queue-tracer.md, fixtures/qtrace/qtrace.S, fixtures/qtrace/qtrace.ld, scripts/build-qtrace-fixture.sh]
  modified: [fixtures/manifest.json, core/CMakeLists.txt, runner/CMakeLists.txt, scripts/check-test-inventory.sh, scripts/preflight-regexes.txt, docs/evidence/phase13-bases.txt]
key-decisions:
  - "Every expected status is derived from SP_STATUS write words by apply_write() in the oracle and asserted equal to the committed literals 0x3003, 0x3283/0x3083, 0x3303/0x3103."
  - "The results block layout is the single include qtrace_layout.inc; the oracle parses it, so the guest and the expectations cannot disagree about an address."
  - "RSP-08 stays partial: this plan authors the tracer, plan 13-15 runs it."
---

# Phase 13 Plan 14: queue tracer authoring Summary

An authored CPU guest, its independent oracle with the expectations, three build-only ROMs (accepted, wrong-overlay
control, single-flush control) and the builder exist, with the expectations committed before the guest or any run. **No
run of the pinned microcode on the core happened in this plan.** The ROMs were only assembled, linked and packed.

## Commits

| Task | Commit | Subject |
|------|--------|---------|
| 1 | 3a46b6a | test(13-14): RSP-08 tracer expectations commit (oracle, layout, expected table, document) |
| 2 | 3039f32 | feat(13-14): authored queue tracer guest, linker script and ROM builder |
| 3 | 086aa80 | feat(13-14): three build-only tracer ROM manifest rows, fixture target and two CTest names |
| 4 | bd908de | docs(13-14): record the tracer expectations commit for the ordering proof |

Expectations commit (recorded in `docs/evidence/phase13-bases.txt`): `3a46b6acc5c01647a4a457880fb55ab047d3cb57`.

## Task 1: RED and GREEN

RED: with the file absent, `git show HEAD:fixtures/qtrace/qtrace_oracle.py` exits 128 (the plan's HEAD=error case); with
every oracle function replaced by one that raises, the selftest reported `qtrace oracle selftest FAIL (24 case(s))`
(all 24 cases failed). GREEN: `qtrace oracle selftest PASS` (24 cases: good sample passes; wrong-overlay sample FAILs the
accepted-ROM checker and passes its own control checker; a missing edge, three edges, SIG2 left set, the wrong cycle 1
word, a nonzero RDRAM-out second half, and coverage samples missing before, inside, after or a bank all FAIL; the
single-flush control passes only when a second write is lost). `grep -c -i` for the corpus BREAK word prints 0 for the
document and the oracle. `sh scripts/pii-scan.sh --tree`: 0 findings.

## Expected table as committed (protocol contract, SIG_MORE masked)

Boot idle 0x3003, SP_PC 0x018. Cycle 1 (set-SIG0 word 0x06000400 only): 0x3283 with MI SP pending, 0x3083 after the CPU
write 0x2008. Cycle 2 (0x06001200 only): 0x3303, then 0x3103, SP_PC 0x018. Wrong overlay id 0x10000000: no edge, SIG0
clear, 0x3003, SP_PC 0x27C, BREAK at IMEM 0x280 by fields, re-halt at 0x27C after another flush, and the accepted-ROM
success checker reports FAIL. Sweep: 256 offsets, each exactly two edges then HALT, BROKE, PC 0x018, SIG2 clear.
Pins (tick counts, digests, stall counts, refetch count, DMEM 0x0E0 and 0x058, final SIG_MORE) are named in the oracle
as regression pins with no values and are in no pass criterion.

## IMEM descriptor destinations (ledger rows from plan 13-12)

Logged in the document: the guest text load goes to IMEM 0x000 while the RSP is halted (no beat can cover a PC), and the
queue DMA in goes to IMEM 0x800 while the PC is below 0x288. The `ACTIVE_IMEM_WRITE` refusal is therefore expected
never to occur; arbitration stalls appear as outcome none with stall reason 5 or 6, and the refusal counter reads 0.

## Task 2: guest and builder (not run)

The three ROMs build and differ pairwise (cmp); a second build gives identical SHA-256 (deterministic). The builder
generates the symbol include from nm of the kernel ELF into the staging directory and fails when `wakeup` is not 0x018,
`assertion_failed` not 0x27C, or any of five table symbols differs from its contract offset; it also runs
`build-ucode.sh --qualify` and requires the completion symbol to be a break. `sh scripts/build-ucode.sh --check-tracked`
passes (no tracked file carries kernel bytes). The disassembly of the guest was reviewed by hand (setup copies, the
three DMA transfers, the two batches, the sweep sled at 0x80000ABC to 0x80000EBC, edge poll, completion break).

## Task 3: manifest rows and checks

Manifest 63 to 66 entries (added lines only), rows qtrace-rom, qtrace-wrong-overlay-rom, qtrace-single-flush-rom
(profile `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k`, build-only). `harness.rdp-oracle-authority` passed right after
the append. `gov.manifest.repo` first failed on the toolchain pin rule (M-TOOLCHAIN-PIN) because the rows listed the
kernel segments as toolchain items; the toolchain list now holds only `GNU Binutils 2.45` and the segment digests live in
the recipe text. Verify run: five names pass (repo.qtrace-oracle-selftest, repo.qtrace-qualify,
harness.rdp-oracle-authority, gov.manifest.repo, gov.manifest.require-fixtures), inventory `count=394`, and the 86 names
of the gov, repo and harness families pass.

## Task 4: ordering proof and preflight

The expectations commit is an ancestor of every commit touching `qtrace.S` or the builder; `git diff` of the oracle,
the expected file and the document from that commit to HEAD is empty (no later edit of an expectation file);
`grep -rl qtrace core/tests` prints nothing. `sh scripts/preflight.sh --no-replay --base HEAD --phase-dir ...`
(run after the commits): `[preflight] PASS`; digest-sweep ok (`2362 shared lines`), guards, ctest-counts, head-ci,
timeout-audit, pii, labels and cheap ok; host-load WARN (load 13). Skipped inside it: linux-compile (no C change since
BASE), ucode-linux-preprocess (no change under fixtures/ucode or build-ucode.sh), post-gate-replay (`--no-replay`).

## Deviations from Plan

1. **[Rule 1] Manifest toolchain rule.** See Task 3: the toolchain list was corrected after `gov.manifest.repo` failed;
   the digests of the two kernel segments are in the recipe instead.
2. **Layout constants file.** `qtrace_layout.inc` is also parsed by the oracle (selftest checks the contract addresses),
   which the plan listed only as an assembler include.
3. **RSP-08 partial.** The plan frontmatter lists RSP-08, but only the authoring is delivered; the run is plan 13-15.
4. Files outside the plan list: none. `fixtures/qtrace/qtrace.ld` and `docs/evidence/phase13-bases.txt` are in the list.

## Notes for plan 13-15 (traps)

- The guest is assemble-only checked; poll loops are bounded (timeouts only matter when something is wrong). A beat that
  covers the PC wedges permanently by design; a stall is outcome none with stall reason 5 or 6.
- Observer inputs: the 8 KiB results block at RDRAM 0x00180000 (`decode_results`), IMEM 0x800..0x83F, DMEM 0x0E4 and
  0x008..0x047, RDRAM 0x00110000 (64 bytes), IMEM 0x280 (word), plus per-offset B-write and idle-window ticks and
  per-bank stall counts for `check_coverage`.
- The sweep edge poll starts after flush B; the single-flush control loses a second write only if the RSP idles before B.

## Wording and limits

Claim wording: unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest. No upstream byte or
text is in a tracked file (BREAK is checked by fields; labels and numeric offsets only). The coverage assertions and the
self-branch precondition are software policy.

## Pending ORCHESTRATOR-ONLY items

Push of the four commits and the SUMMARY commit; hosted gate pair for the head; the observer test and the run are plan
13-15. GATE-04 and UCODE-02 are untouched and stay partial until plan 13-16's 13-CLOSE.md. STATE.md and ROADMAP.md not
edited.

## Known Stubs

None.

## Threat Flags

None. The ROMs are build-only local outputs; no new runtime surface.

## Self-Check: PASSED

Files present (oracle, include, expected file, document, guest, linker script, builder); commits 3a46b6a, 3039f32,
086aa80, bd908de are ancestors of HEAD; `git status --short` clean after the SUMMARY commit.
