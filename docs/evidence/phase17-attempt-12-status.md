# Phase 17 attempt-12 status (DIAGNOSTIC completion)

**Outcome: the guest completed.** After the plan-17-27 per-beat zero-read model,
the exact libdragon guest booted through IPL3, stage 2, stage 3, the embedded
ELF load and `elf-entry`, printed the exact expected transcript, and reached the
contract completion break (code 13) at tick 1,124,127. This is a diagnostic
measurement, not a qualifying pass: the run used the 2,000,000-tick diagnostic
ceiling, not the sealed 600,000-tick qualifying bound, so `qualifying` is false
and `phase17_pass_claim` is false.

This attempt is a DIAGNOSTIC measurement only: `--real-run-v1 --diagnostic
--bound 2000000` with the unchanged 30,000 ms wall cap and
`T64_REAL_KEEP_WORKSET=1`, run exactly once as attempt 12.

## Observed outcome

| Fact | Value |
|---|---|
| host status / report valid | `ok` / `true` |
| guest stop kind | `break` (no `core_stop`, no `first_failure`) |
| completion tick / retired | `1124127` / `1124020` |
| completion PC / opcode | `ffffffff8000e9a8` / `000d000d` |
| break code | `13` |
| transcript | `tendies64 libdragon 21\n` (23 bytes, SHA-256 `96d7cb05…`) |
| standalone checker | `ok` (exit 0) |

Reached milestones, in order: `prepared-ipl3-entry` (0), `ipl3-first-retire`
(1), `stage2-dma` (528973), `stage2-entry` (530794), `embedded-elf-load`
(1114649), `stage3-entry` (1114649), `elf-entry` (1121103),
`completion-break` (1124127). The former `SP_RD_LEN` stop at tick 1,116,477 was
passed; the zero-read model cleared it and the guest ran to completion.

## What this does and does not establish

- **Established:** the exact ROM boot path reaches the ELF entry and the guest's
  own completion break, with the exact expected transcript, deterministically,
  on the current core.
- **Not established:** a *qualifying* pass. The completion tick (1,124,127) is
  above the sealed 600,000-tick interactive cap, so a qualifying run needs the
  bound pinned under the Phase 18 long-form contract. The diagnostic attempt
  itself did not mark a requirement complete.

**Later status.** Phase 17 was later verified 4/4 against BOOT-05, RUN-08,
RUN-09 and CORE-08 in
`.planning/phases/17-exact-rom-boot-and-bounded-result/17-VERIFICATION.md`
(status passed); that verification is the governing record. Phase 18 is the
active qualification phase. The diagnostic observation above remains the
historical record.

## Next step

The owner decided the Phase 18 long-form qualifying bound
(`.planning/decisions/2026-12-10-owner-decisions.md`); the qualifying long-form
run is Phase 18 work. Do not replay attempt 12.
