# Phase 17 attempt-08 status (DIAGNOSTIC measurement)

**Outcome: non-passing diagnostic.** Host status `ok`; guest verdict `fail`
(stop kind `unsupported`, an early hard stop, not a bound stall). No Phase 17
pass is claimed and no requirement is marked complete.

This attempt is a DIAGNOSTIC measurement only, run under the owner's explicit
authorization to raise the sealed qualifying guest bound for one measurement
run and re-pin it from the result. It uses `--diagnostic --bound 2000000` with
the unchanged 30,000 ms wall cap and is never pass-eligible: a nonqualifying
report cannot reach verdict `pass` in either the supervisor or the strict
checker.

## What was measured

The guest made genuine forward progress past the sealed 600,000-tick qualifying
bound. It completed the ELF-load DMA sequence and reached the sealed
`stage3-entry` address `0xb0001040` at tick **1,114,649**, where the core
reported `unsupported-execution` for instruction word `0x3c03a480`
(`lui $v1, 0xa480`). The run stopped at **1,114,655** guest ticks with
**1,114,564** retired instructions — **885,345** ticks short of the 2,000,000
diagnostic bound.

| Milestone | Reached | Tick | PC |
|---|---|---|---|
| prepared-ipl3-entry | yes | 0 | ffffffffa4000040 |
| ipl3-first-retire | yes | 1 | ffffffffa4000040 |
| stage2-dma | yes | 528973 | ffffffffa4000144 |
| stage2-entry | yes | 530794 | ffffffff803ffb78 |
| embedded-elf-load | no | — | — |
| stage3-entry | no (attempted, unsupported) | 1114649 (attempt) | ffffffffb0001040 |
| elf-entry | no | — | — |
| completion-break (code 13) | no | — | — |

The transcript `tendies64 libdragon 21\n` (SHA-256 `96d7cb05…`) was not
observed. No code-13 completion exists.

`completion_tick` is `null`. `stalled` is `true` only in the coarse sense that
no completion was reached; the detailed `no_completion` object records that the
guest hard-stopped at `0xb0001040` before the bound (`reached_guest_bound` is
false). It did not run to 2,000,000 and was not truncated by the bound.

## Why this matters for the re-pin

The sealed 600,000-tick qualifying bound is not what truncates the guest. The
guest reaches the stage3-entry address at 1,114,649 and then dies on
`unsupported-execution` at `0xb0001040` (KSEG1). Re-pinning the qualifying
bound alone — to any value above 1,114,649 — will still not produce a
completion, because the guest never executes past that address.

The next gap-closure work (plan 17-21 or a follow-on) must decide whether
execution from the stage3-entry address `0xb0001040` is expected for this
profile and, if so, how the core should handle it. The measured facts this
receipt supplies for that decision are the per-milestone ticks, the stop PC
`0xffffffffb0001040`, the attempted word `0x3c03a480`, the retired count, and
the exact ELF-load DMA sequence ending at tick 574794.

## Verification

- One DIAGNOSTIC supervisor invocation (`--real-run-v1 --diagnostic
  --bound 2000000`, wall 30000) with `T64_REAL_KEEP_WORKSET=1`; supervisor
  exit 1 (non-pass), child exit 0, `report_valid` true.
- Standalone recheck `t64-result-check real-run --diagnostic 2000000 REPORT
  CHILD CAPTURE` on the preserved workset: `ok`, exit 0 (not `R-V1-INVALID`).
- `test_real_run_v1` 78/78 (including the new diagnostic controls and the
  legacy three-key dma control) and `test_phase17_observe` 21/21 (including
  the diagnostic expected builder).
- Attempts 01-07 re-hashed unchanged against their pins; `core/` unchanged
  since `f2a1d8c`; PII/rights/provenance scans exit 0.

## Next action

Do not re-pin on this measurement alone and do not replay this command
blindly. Use the measured stage3-entry hard stop to scope the next gap-closure
plan. Phase 17 stays in progress; BOOT-05 stays blocked; Phase 18 stays gated.
