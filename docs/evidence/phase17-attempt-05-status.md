# Phase 17 attempt 05 status

**Status: not passed.** The instrumented local invocation launched the guest and produced a real, bounded `t64.real-run` v1 result. Host status is `ok`; guest verdict is `fail`. The run isolated the PI-completion sub-condition: the transferred-RDRAM digest matched the sealed pin, but the PI step state was `0` at `PI_COMPLETE` (expected `4`), so the stage-2 DMA completion validation failed on the step-state sub-check. No transcript, ELF handoff, or code-13 completion was observed.

## What ran

The supervisor was invoked exactly once with the reviewed argv and the attempt-05 paths: one mode selector (`--real-run-v1`), the pinned fixture ID `phase16-libdragon-guest` and ROM digest `bdc226f0…`, the bound 54-byte input, and no `--capture-out`. `T64_REAL_KEEP_WORKSET=1` was set inline, so the supervisor retained its private child report and capture. The supervisor forked the runner child (child exit 0) and finalized a valid envelope (`report_valid: true`). Limits were unchanged: 30,000 ms wall, 600,000 guest ticks, 4,096 log limit.

## Isolated PI-completion sub-condition

The instrumented observer records the completion probe before either validation check runs. From the preserved child report (`build/phase17/attempt-05/t64phase17.br01Wp/child-report`):

| Fact | Observed | Expected |
|---|---|---|
| `pi_write_step` | `0` | `4` |
| transferred-RDRAM digest | `8fb676da73ed25c97a250ee7fdc1c20f1d89ca6ee400220fbabdae16dd030cd0` | `8fb676da73ed25c97a250ee7fdc1c20f1d89ca6ee400220fbabdae16dd030cd0` |
| hash available | yes | — |

Deterministic `sub_reason`: **`step-state`** (step != 4). The transferred-RDRAM digest matched the sealed pin, so the digest sub-check passed; the step-state sub-check rejected the transfer. The PI step machine was reset to 0 before `PI_COMPLETE`, which is the next concrete condition for a later plan to investigate. This plan diagnoses only; it does not fix the guest, the PI device model, or the observer's validation logic.

## Provenance

The reviewed revision is `4ec806621f3a201252a4881f50f10dfd044c61cb` (the current HEAD at build and run time). `core_source_sha256` is `952b1bc6fe7e4fbfe845ef1dd25491b1b795868e6d3f38ca9edcb8c9310dac02`, which equals the SHA-256 of the 40-hex HEAD revision string, per `t64_phase17_expected_init`. The attempt-04 mismatch (configure-time `d4bc83c…` versus recorded `b4d28d9c…`) does not recur. `git diff f2a1d8c..HEAD -- core/` is empty, so core behavior is unchanged.

## Observed guest progress

- `prepared-ipl3-entry` at tick 0, PC `0xffffffffa4000040`.
- `ipl3-first-retire` at tick 1, PC `0xffffffffa4000040`, instruction `3044d236`.
- 529,523 retired instructions by the 600,000-tick bound; trace not lost.
- Earliest observer failure: `stage2-dma-mismatch` at tick 529554, PC `0xffffffffa400015c`, opcode `0xbc490010`. The last bus read is `0x0400015c` (SP DMEM) with value `0xbc490010`.
- The DMA observation matches the sealed pins: cart `0x10001150`, DRAM `0x803ffb78` (KSEG0; the PI model masks it to physical `0x003ffb78`), and length register `0x487` (1159).
- The failure tick equals the PI_ISSUE tick (528973) plus the 581-tick PI duration for a 0x488-byte transfer, so the failure is at the PI completion validation.
- Stop kind `unsupported`; no `completion`; the preserved guest capture is zero bytes, so the expected 23-byte transcript was not produced.

## Evidence

The portable receipt is [phase17-attempt-05.json](phase17-attempt-05.json). Local intent/result/meta, the canonical input, retained workset (`t64phase17.br01Wp` with `child-report` and `capture`), and checker streams remain under ignored `build/phase17/attempt-05/`.

The standalone strict checker accepted the preserved attempt-05 workset: `t64-result-check real-run result.json child-report capture` exited 0 with `ok build/phase17/attempt-05/result.json`. This is a valid non-passing envelope, not a guest pass.

### Backward compatibility

The preserved attempt-04 workset still rechecks `ok` with the reconstructed preserved attempt-04 checker (`b5527f0c…`, identical to the hash recorded in the attempt-04 receipt). The new v1 parser also accepts a legacy `first_failure.dma` object containing only the three original keys (`cart_address`, `dram_address`, `length_register`); `test_real_run_v1` passes 70/70, including that control.

A checker rebuilt at the current HEAD cannot accept the attempt-04 envelope because the checker's expected identity is its own compile-time core revision and runner build/source fingerprints; the rejection is an identity-binding property, not a schema regression. The receipt records this explicitly.

Attempts 01, 02, 03, and 04 are unchanged. Current-tree PII, rights, and provenance scans passed with zero findings before launch. No history was rewritten and no requirement status changed.

## Next action

Phase 17 stays in progress. A later plan must investigate why the PI step machine is not in the fully matched state at `PI_COMPLETE` before any requirement or phase status changes. BOOT-05 stays blocked; Phase 18 stays gated.
