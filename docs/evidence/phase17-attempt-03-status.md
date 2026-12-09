# Phase 17 attempt 03 status

**Status: not passed.** The corrected local invocation launched the guest and produced a real, bounded `t64.real-run` v1 result, but the guest did not complete. Host status is `ok`; guest verdict is `fail`. The observer recorded a stage2 DMA mismatch. No transcript, ELF handoff, or code-13 completion was observed.

## What ran

The supervisor was invoked exactly once with the reviewed corrected argv: one mode selector (`--real-run-v1`), the pinned fixture ID `phase16-libdragon-guest` and ROM digest `bdc226f0…`, the bound 54-byte input, and no `--capture-out`. The supervisor forked the runner child (child exit 0) and finalized a valid envelope (`report_valid: true`). Limits were unchanged: 30,000 ms wall, 600,000 guest ticks, 4,096 log limit.

## Observed guest progress

- `prepared-ipl3-entry` at tick 0, PC `0xffffffffa4000040`.
- `ipl3-first-retire` at tick 1, PC `0xffffffffa4000040`, instruction `3044d236`.
- 528,942 retired instructions by the 600,000-tick bound; trace not lost.
- Earliest observer failure: `stage2-dma-mismatch` at tick 528973, PC `0xffffffffa4000140`, opcode `0x2442ffff` (`addiu v0, v0, -1`). The observed bus read is `0x04000144` (SP DMEM) with value `0xaca2000c`; the DMA observation is cart `0x10001150` (stage2 data offset 4432), DRAM `0x803ffb78` (stage2 entry), length register null.
- Stop kind `unsupported`; no `completion`; guest log is zero bytes, so the expected 23-byte transcript was not produced.

This is not a refusal: unlike attempts 01 and 02, the guest actually executed. It is still non-passing because the Phase 17 contract requires the ordered stage2/ELF milestones, the expected transcript, and the code-13 completion event.

## Evidence

The portable receipt is [phase17-attempt-03.json](phase17-attempt-03.json). Local intent, canonical input, result, run metadata, checker streams, exit status, and process observation remain under ignored `build/phase17/attempt-03/`; the pre-use scans are under ignored `build/phase17/preflight-plan12-verify/`.

The supervisor's internal strict checker (`t64-result-check real-run REPORT CHILD CAPTURE`) accepted the report before the envelope was finalized. A standalone recheck of the saved envelope alone returns `R-V1-INVALID` because `report_valid: true` requires the companion child report and capture, which the supervisor's default workset cleanup removed. This is a recheck limitation, not a schema failure. The supervisor exited 1 because the strict checker accepted the report and the guest verdict is `fail`.

Attempts 01 and 02 are unchanged. Current-tree PII, rights, provenance, executable, ROM, binding, and candidate-free admission checks passed before launch. The nine historical private-path matches remain the same old workstation links; no credentials, email, or ROM payload were found, and no history was rewritten.

## Next action

Plan 12 records exactly one invocation, and the run did not fail before launch, so there is no retry here. A following plan must independently review this receipt and the exact guest failure before any requirement or phase status changes. Phase 17 requirements stay partial/open and Phase 18 stays gated.
