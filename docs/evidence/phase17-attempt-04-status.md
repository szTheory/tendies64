# Phase 17 attempt 04 status

**Status: not passed.** The corrected-observer local invocation launched the guest and produced a real, bounded `t64.real-run` v1 result, but the guest did not complete. Host status is `ok`; guest verdict is `fail`. The observer accepted the stage-2 DMA issue and the length register, then recorded a `stage2-dma-mismatch` at the PI completion validation. No transcript, ELF handoff, or code-13 completion was observed.

## What ran

The supervisor was invoked with the reviewed corrected argv and the attempt-04 paths: one mode selector (`--real-run-v1`), the pinned fixture ID `phase16-libdragon-guest` and ROM digest `bdc226f0…`, the bound 54-byte input, and no `--capture-out`. `T64_REAL_KEEP_WORKSET=1` was set inline, so the supervisor retained its private child report and capture. The supervisor forked the runner child (child exit 0) and finalized a valid envelope (`report_valid: true`). Limits were unchanged: 30,000 ms wall, 600,000 guest ticks, 4,096 log limit.

One earlier supervisor call was refused before launch because the profile token was mistyped as `ntsc-car-4m-libdragon-fontfree-v1`. It wrote a refused envelope with no child and exited 2. That refusal is preserved as `build/phase17/attempt-04/prelaunch-refusal.result.json` and was not replayed; the corrected invocation above is the one candidate launch.

## Observed guest progress

- `prepared-ipl3-entry` at tick 0, PC `0xffffffffa4000040`.
- `ipl3-first-retire` at tick 1, PC `0xffffffffa4000040`, instruction `3044d236`.
- 529,523 retired instructions by the 600,000-tick bound; trace not lost.
- Earliest observer failure: `stage2-dma-mismatch` at tick 529554, PC `0xffffffffa400015c`, opcode `0xbc490010` (`cache 0x12, 0x10($a0)`). The last bus read is `0x0400015c` (SP DMEM) with value `0xbc490010`.
- The DMA observation now matches the sealed pins: cart `0x10001150` (stage2 data offset 0x1150), DRAM `0x803ffb78` (KSEG0; the PI model masks it to physical `0x003ffb78`), and length register `0x487` (1159). Attempt 03 recorded a null length register.
- The failure tick equals the PI_ISSUE tick (528973) plus the 581-tick PI duration for a 0x488-byte transfer, so the failure is at the PI completion validation, not at the issue point.
- Stop kind `unsupported`; no `completion`; the preserved guest capture is zero bytes, so the expected 23-byte transcript was not produced.

The corrected observer therefore did what Plan 14 intended: it recognized the real stage-2 DMA. The run now stops at a later, new point — the completion validation — which is the next gap-closure target. The local v1 protocol records only the earliest mismatch, so this receipt does not isolate whether the PI step-state check or the transferred-RDRAM digest check differed at completion. The cartridge source span hashes to the sealed transfer digest `8fb676da…` and the PI device-model copy is deterministic.

## Evidence

The portable receipt is [phase17-attempt-04.json](phase17-attempt-04.json). Local intent, canonical input, result, run metadata, retained workset (`t64phase17.kgpqmJ` with `child-report` and `capture`), checker streams, exit status, process observation, and the preserved prelaunch refusal remain under ignored `build/phase17/attempt-04/`; the pre-use scans are under ignored `build/phase17/preflight-plan15-verify/`.

The standalone strict checker accepted the preserved workset: `t64-result-check real-run result.json child-report capture` exited 0 with `ok build/phase17/attempt-04/result.json`. This is a valid non-passing envelope, not a guest pass. The `T64_REAL_KEEP_WORKSET=1` flag resolved the attempt-03 limitation where an envelope-only recheck returned `R-V1-INVALID`.

Attempts 01, 02, and 03 are unchanged. Current-tree PII, rights, provenance, executable, ROM, binding, and candidate-free admission checks passed before launch. No history was rewritten and no requirement status changed.

## Next action

Phase 17 stays in progress. A further gap-closure plan must investigate the PI completion validation — the PI step state and the transferred-RDRAM digest — before any requirement or phase status changes. BOOT-05 stays blocked; Phase 18 stays gated.
