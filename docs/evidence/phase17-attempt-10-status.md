# Phase 17 attempt-10 status (DIAGNOSTIC measurement)

**Outcome: non-passing diagnostic; the PIF-RAM stop is gone and a new SP
register refusal is the next measured stop.** Host status `ok`; guest verdict
`fail` (stop kind `unsupported`, an early hard stop, not a bound stall). No
Phase 17 pass is claimed and no requirement is marked complete.

This attempt is a DIAGNOSTIC measurement only: `--diagnostic --bound 2000000`
with the unchanged 30,000 ms wall cap and `T64_REAL_KEEP_WORKSET=1`. It is
never pass-eligible. It ran exactly once as a candidate launch, after the
17-24 profile-gated PIF RAM window was rebuilt into the local targets at
build-time HEAD `eca278c` (`core_source_sha256` `f7e0dc60…`).

## The PIF-RAM window worked

Attempt 09 hard-stopped at guest tick 1,114,655 on `sw $v1,0x7fc($v0)` to
physical `0x1fc007fc`, which the bus refused for every profile. With the 17-24
window the same store is served. The guest **passes tick 1,114,655** and
executes 1,822 further guest ticks and 1,822 further retires before a new
terminal stop at tick **1,116,477**. No PIF-window refusal appears anywhere in
the attempt-10 trace ring.

## The new terminal stop

At guest tick 1,116,477 the machine reported:

| Fact | Value |
|---|---|
| `core_stop.reason` | `cpu-unsupported` |
| `core_stop.tick` / `retired` | `1116477` / `1116391` |
| `core_stop.pc` / `opcode` | `ffffffffb0001108` / `ac650008` |
| observer `stop_kind` | `unsupported` (a genuine core-stop mapping) |
| observer `first_failure` tick / pc / opcode | `1116477` / `ffffffffb0001108` / `ac650008` |
| observer `first_failure.bus` | successful `read32` at physical `0x10001108` = `0xac650008` |

The instruction was fetched from cartridge successfully at physical
`0x10001108`, then refused. Decoding the retired lead-up: `lui a1,0x0080`
(PC `0xb00010f8`), `addiu a1,a1,0x2000` (PC `0xb00010fc`), `sw $a1,0x4($a2)`
accepted (PC `0xb0001100`), `addiu a1,zero,0xfef` (PC `0xb0001104`), then
`sw $a1,0x8($a2)` (PC `0xb0001108`). With `a2 = 0xa4040000`, the target is
**`0xa4040008`, the SP read-DMA length register (`SP_RD_LEN`)**. The
corroborating SP writes in the same window are `0x04040000` ← `0xa4001000`
(SP_MEM_ADDR), `0x04040004` ← `0x003f8000` (SP_DRAM_ADDR), and `0x0404000c` ←
`0x001f3ff` (SP_WR_LEN, accepted at tick 1,116,466 with SP_ISSUE token 10).
Just before the refused store the guest set SP_MEM_ADDR to `0xa4000010`
(DMEM + 0x10) and SP_DRAM_ADDR to `0x00802000`, then asked for a read DMA with
length field `0xfef` (bytes-per-line form `0xff0`, one line).

The trace records exactly one refusal in the window:

```
1116477|4|2|81604378632
```

which decodes to `SP_REFUSED reason=19 (T64_STATUS_BUS_DEVICE_REFUSED)
offset=0x08`. The CPU maps the failed store to `core_stop.reason =
cpu-unsupported`. The PIF store refusal is gone.

The precise SP-DMA admission sub-cause is not distinguishable from the
retained trace alone. `SP_DMA_FULL` (`0x04040014`) read `0` both at tick
1,116,457 and again at tick 1,116,468, which makes a plain queue-full
explanation doubtful; the remaining candidates are descriptor span validation
in `decode_descriptor` and the RSP opportunity/admission check in
`start_rsp_dma`. That discrimination is the next core-diagnostic question.

## Milestones

| Milestone | Reached | Tick | PC |
|---|---|---|---|
| prepared-ipl3-entry | yes | 0 | ffffffffa4000040 |
| ipl3-first-retire | yes | 1 | ffffffffa4000040 |
| stage2-dma | yes | 528973 | ffffffffa4000144 |
| stage2-entry | yes | 530794 | ffffffff803ffb78 |
| embedded-elf-load | yes | 1114649 | ffffffffb00014ec |
| stage3-entry | yes | 1114649 | ffffffffb0001040 |
| elf-entry | no | — | — |
| completion-break (code 13) | no | — | — |

The six reached milestones are identical to attempt 09 and were reached at the
same ticks; the guest then continued past them. The transcript
`tendies64 libdragon 21` (SHA-256 `96d7cb05…`) was not observed;
`completion_tick` is `null`. `stalled` is `true` only in the coarse
no-completion sense — the guest hard-stopped before the bound
(`reached_guest_bound` is false).

## Terminal trace ring

The bounded 1024-record rolling ring was retained in the ignored workset:

- Path (ignored `build/`, never committed): `build/phase17/attempt-10/t64phase17.1ka7An/trace-ring`
- SHA-256: `91a44c3b4b0b3033323d8f46153dfcbcb2011b79e69c65e08de9aaae1fde88cb`
- 26,860 bytes, 1,024 records.

Its final records decode to `1116477 BUS_READ32 addr=0x10001108
value=0xac650008` followed by `1116477 CPU_UNSUPPORTED pc=0xb0001108
opcode=0xac650008`. Every terminal preceding record is a successful cartridge
fetch and retire.

## Prelaunch refusal and plan-hash correction

A first supervisor call was refused before launch (no child, no guest progress,
not a candidate invocation; preserved as
`build/phase17/attempt-10/prelaunch-refusal.result.json`, 1,328 bytes, SHA-256
`d584f65e…`). The cause is a one-character transcription defect in the 17-25
plan body: it gives the reviewed ROM SHA-256 as `…afef202196…`, while the
sealed pin in `fixtures/phase17/run-binding.json`, the attempt-09 receipt and
the actual file are `…afef602196…`. The single candidate launch used the
sealed pin. The plan literal should be corrected; no sealed artifact was
changed by this diagnosis.

## Next step

A bounded, core-diagnostic plan (CORE-08 trigger) that isolates why the SP
read-DMA admission refuses the `SP_RD_LEN` write at `0xa4040008` with
`T64_STATUS_BUS_DEVICE_REFUSED`, given that `SP_DMA_FULL` read `0`. Candidate
sub-causes to discriminate: DMA queue occupancy (active/pending slots),
descriptor span validation in `decode_descriptor`, or the RSP
opportunity/admission check in `start_rsp_dma`. No core change is made by this
diagnostic plan, and no requirement status changes until that plan and its
verification land.

## Verification

- One DIAGNOSTIC candidate supervisor invocation (`--real-run-v1 --diagnostic
  --bound 2000000`, wall 30000, `T64_REAL_KEEP_WORKSET=1`); supervisor exit 1
  (non-pass), child exit 0, `report_valid` true, candidate `invocation_count`
  1, mode selectors exactly `["--real-run-v1","--diagnostic"]`, no
  `--capture-out`. One earlier prelaunch refusal is preserved separately.
- Standalone recheck `t64-result-check real-run --diagnostic 2000000 REPORT
  CHILD CAPTURE` on the preserved workset: `ok`, exit 0 (not `R-V1-INVALID`).
- `test_real_run_v1` 91/91 and `test_phase17_observe` 27/27 green after the
  reconfigure+build; `test_bus` 365/365 and `test_phase17_admission` 103/103;
  the configure-time revision equals HEAD `eca278c`.
- Host load was held at or above the gate until a fresh reading of 7.88; all
  readings are recorded in the receipt and the ignored `host-load.log`.
  Attempts 01-09 re-hashed unchanged against their pins; PII/rights/provenance
  scans exit 0.

## Unchanged requirement status

No requirement is marked complete. **BOOT-05 stays blocked**; RUN-08/RUN-09
and CORE-08 keep their prior status; **Phase 18 stays gated**;
`phase17_pass_claim` is false and `requirements_completed` is empty.
