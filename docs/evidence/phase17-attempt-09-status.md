# Phase 17 attempt-09 status (DIAGNOSTIC measurement)

**Outcome: non-passing diagnostic, and the stop is identified.** Host status
`ok`; guest verdict `fail` (stop kind `unsupported`, an early hard stop, not a
bound stall). No Phase 17 pass is claimed and no requirement is marked complete.

This attempt is a DIAGNOSTIC measurement only: `--diagnostic --bound 2000000`
with the unchanged 30,000 ms wall cap and `T64_REAL_KEEP_WORKSET=1`. It is never
pass-eligible. It ran exactly once, after the 17-22 core-stop and trace-ring
instrumentation was rebuilt into the local targets at the reviewed revision
`8a7ff27`.

## The real terminal stop

The four-lens synthesis (`.planning/research/phase17-stage3-fanout.md`) left two
candidates: an observer misclassification of the decompress call, or a real
PIF-window store refusal. This run resolves it in favour of **the PIF-RAM store**.

With the fixed recognition the guest reached `embedded-elf-load` (decoded-ELF
digest `786caf5e…`) and `stage3-entry` (`0xb0001040`) at tick **1,114,649**. The
core then retired five stage3 instructions and, at guest tick **1,114,655**,
reported `core_stop.reason = cpu-unsupported` for PC `0xffffffffb0001058`
(opcode `0xac4307fc`, `sw $v1, 0x7fc($v0)`), 885,345 ticks short of the
2,000,000 bound.

The two facts agree exactly and are recorded separately:

| Fact | Value |
|---|---|
| `core_stop.reason` | `cpu-unsupported` |
| `core_stop.tick` / `retired` | `1114655` / `1114569` |
| `core_stop.pc` / `opcode` | `ffffffffb0001058` / `ac4307fc` |
| observer `stop_kind` | `unsupported` (a genuine core-stop mapping) |
| observer `first_failure` tick / pc / opcode | `1114655` / `ffffffffb0001058` / `ac4307fc` |
| observer `first_failure.bus` | successful `read32` at physical `0x10001058` = `0xac4307fc` |

The instruction was fetched from cartridge successfully at physical
`0x10001058`, then refused. Decoding the retired lead-up:
`lui v0, 0xbfc0` (PC `0xb0001050`), `addiu v1, zero, 8` (PC `0xb0001054`), then
`sw $v1, 0x7fc($v0)` (PC `0xb0001058`). With `v0 = 0xbfc00000`, the store target
is `0xbfc007fc` → physical **`0x1fc007fc`**, inside the PIF window that
`decode_region` maps to `UNSUPPORTED` for every profile
(`core/t64_bus.c:172-177`, pinned by `test_bus.c:274-275`).

This is **not** an observer defect and **not** a cartridge-read refusal: the same
trace shows every cartridge CPU `read32` succeeding (`0x10001040..0x10001058`),
retires the previously suspect `0x3c03a480` at `0xb0001040`, and the only
refusal is the `CPU_UNSUPPORTED` for the `sw`.

## Milestones

| Milestone | Reached | Tick | PC |
|---|---|---|---|
| prepared-ipl3-entry | yes | 0 | ffffffffa4000040 |
| ipl3-first-retire | yes | 1 | ffffffffa4000040 |
| stage2-dma | yes | 528973 | ffffffffa4000144 |
| stage2-entry | yes | 530794 | ffffffff803ffb78 |
| embedded-elf-load | **yes** | 1114649 | ffffffffb00014ec |
| stage3-entry | **yes** | 1114649 | ffffffffb0001040 |
| elf-entry | no | — | — |
| completion-break (code 13) | no | — | — |

The transcript `tendies64 libdragon 21\n` (SHA-256 `96d7cb05…`) was not
observed; `completion_tick` is `null`. `stalled` is `true` only in the coarse
no-completion sense — the guest hard-stopped before the bound
(`reached_guest_bound` is false).

## Terminal trace ring

The bounded 1024-record rolling ring was retained in the ignored workset:

- Path (ignored `build/`, never committed): `build/phase17/attempt-09/t64phase17.MlwKVb/trace-ring`
- SHA-256: `5eab87fb2caf5336f0bdb7a2dc907361c00a40468ab2e6c06c61f09d07bd8124`
- 24,231 bytes, 1,024 records.

Its final records decode to: `1114655 BUS_READ32 addr=0x10001058
value=0xac4307fc` followed immediately by `1114655 CPU_UNSUPPORTED
pc=0xb0001058 opcode=0xac4307fc`. Every preceding terminal record is a
successful cartridge fetch and retire; the ring contains no bus write to the
PIF window because the store was refused, not executed.

## Superseded: plan 17-21

Plan 17-21 (re-pin the bound from the measured tick) is **SUPERSEDED and must
not be executed**. Its measured-tick precondition halts because attempt 08
recorded `stalled: true` and `completion_tick: null` — an early hard stop, not a
completion — so no re-pin is possible. Attempt 09 makes that decisive: the guest
hard-stops at the PIF-window store at tick 1,114,655, so re-pinning the
qualifying bound to any value above it cannot produce a completion.

## Annotation correction (attempt-08 receipt left byte-identical)

`docs/evidence/phase17-attempt-08.json` labels decimal `268439616` as
`0x10000840` in `first_failure_decoded.last_observed_bus_read.address`; the
correct hex is **`0x10001040`** (the KSEG1 `0xb0001040` physical). The
correction is recorded here by note. The committed attempt-08 receipt is not
rewritten.

## Next step

A later, **core-touching** plan justified by this measured refusal: model the
PIF RAM window (physical `0x1fc00000..0x1fc007ff`) for the phase17 profile so
the `sw` to `0x1fc007fc` is served, gated by profile id+hash (not the shared
si-v3 tuple) and reusing the SI `pif_ram` model where possible (~50-150 LOC per
the stage3-fanout recommendation #5). This is a legitimate CORE-08 trigger
because it is the first observed core refusal. No core change is made by this
diagnostic plan.

## Verification

- One DIAGNOSTIC supervisor invocation (`--real-run-v1 --diagnostic
  --bound 2000000`, wall 30000, `T64_REAL_KEEP_WORKSET=1`); supervisor exit 1
  (non-pass), child exit 0, `report_valid` true, `invocation_count` 1,
  mode selectors exactly `["--real-run-v1","--diagnostic"]`, no `--capture-out`.
- Standalone recheck `t64-result-check real-run --diagnostic 2000000 REPORT
  CHILD CAPTURE` on the preserved workset: `ok`, exit 0 (not `R-V1-INVALID`).
- `test_real_run_v1` 91/91 and `test_phase17_observe` 27/27 green after the
  reconfigure+build; the configure-time revision equals HEAD `8a7ff27`.
- Attempts 01-08 re-hashed unchanged against their pins; `core/` unchanged since
  `f2a1d8c` (empty diff); PII/rights/provenance scans exit 0.
- Host load stayed at or below 8 (pre-run 2.78/3.70/4.56; post-run
  4.45/4.05/4.63).

## Unchanged requirement status

No requirement is marked complete. **BOOT-05 stays blocked**; RUN-08/RUN-09 and
CORE-08 keep their prior status; **Phase 18 stays gated**;
`phase17_pass_claim` is false.
