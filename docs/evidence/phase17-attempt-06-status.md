# Phase 17 attempt 06 status

**Status: not passed.** The instrumented local invocation launched the guest and produced a real, bounded `t64.real-run` v1 result. Host status is `ok`; guest verdict is `fail`. The observer captured the ordered PI step-event log for the stage-2 DMA. The log shows the correct register order and then a second PI-ISSUE-shaped record at the completion tick that drives the observer step from 4 to 0 before `PI_COMPLETE`. The stage-2 DMA completion validation therefore failed on the step-state sub-check, and no transcript, ELF handoff, or code-13 completion was observed.

## What ran

The supervisor was invoked exactly once with the reviewed argv and the attempt-06 paths: one mode selector (`--real-run-v1`), the pinned fixture ID `phase16-libdragon-guest` and ROM digest `bdc226f0…`, the bound 54-byte input, and no `--capture-out`. `T64_REAL_KEEP_WORKSET=1` was set inline, so the supervisor retained its private child report and capture. The supervisor forked the runner child (child exit 0) and finalized a valid envelope (`report_valid: true`). Limits were unchanged: 30,000 ms wall, 600,000 guest ticks, 4,096 log limit. The host 1-minute load was 7.05 at the run (the run was deferred once at 11.03, above the limit of 8, and resumed at 6.56).

## Ordered step-event log (verbatim)

From the preserved child report (`build/phase17/attempt-06/t64phase17.dw3plm/child-report`), `guest.first_failure.dma.step_log`:

```
402027|w|04600000|803ffb78|0|1;402028|w|04600004|10001150|1|2;528973|i|00000000|00000001|2|3;528973|w|0460000c|00000487|3|4;529554|i|00000000|00000488|4|0;529554|c|00000000|00000001|0|0
```

| Tick | Kind | Addr | Value | From → To | Meaning |
|---|---|---|---|---|---|
| 402027 | `w` | `04600000` | `803ffb78` | 0 → 1 | PI DRAM address write; masked `003ffb78` matches the pin |
| 402028 | `w` | `04600004` | `10001150` | 1 → 2 | PI CART address write; matches the pin |
| 528973 | `i` | `00000000` | `00000001` | 2 → 3 | Stage-2 `PI_ISSUE` (token 1) |
| 528973 | `w` | `0460000c` | `00000487` | 3 → 4 | PI WR_LEN write; `0x487` = 1159, transfer `0x488` bytes |
| 529554 | `i` | `00000000` | `00000488` | 4 → 0 | Second `i`-shaped record at the completion tick (value = length `0x488`) |
| 529554 | `c` | `00000000` | `00000001` | 0 → 0 | `PI_COMPLETE` (token 1) observed at step 0 |

The transferred-RDRAM digest was `8fb676da73ed25c97a250ee7fdc1c20f1d89ca6ee400220fbabdae16dd030cd0`, equal to the sealed expected digest; `step_log_overflow` is `0` and `pi_range_read_count` is `1` (one PI_STATUS poll read).

## Classification

Deterministic classification from the log: **`other-step-machine-defect`**.

- Not `register-pin-mismatch`: the DRAM entry's TO is 1, the CART entry's TO is 2, and the first PI_ISSUE entry's TO is 3.
- Not `unexpected-pi-region-write`: the only `w` entries are the three register writes `04600000`, `04600004`, and `0460000c`; no other PI-range write appears.
- Not `length-write-issue-ordering`: the WR_LEN entry's TO is 4 and the first PI_ISSUE tick (528973) is not greater than the WR_LEN tick (528973).
- `other-step-machine-defect`: a second `i` entry appears between the WR_LEN entry and the PI_COMPLETE entry.

## Reconciling the classification with the trace

The register sequence `0>1, 1>2, 2>3, 3>4` is the clean real order, so the PI register pins are correct. The step is 0 at `PI_COMPLETE` because of the second `i`-shaped record at tick 529554, whose value is the transfer length `0x488`, not a token. The only `w` entries are the three register writes, so this is not a guest PI-register write.

The record is the scheduler's PI completion dispatch trace. In the core, `T64_PI_EVENT_COMPLETE` is `1`, the same numeric value as `T64_TRACE_KIND_PI_ISSUE`, and `T64_DEVICE_PI` equals `T64_TRACE_DEVICE_PI` (`3`). `core/t64_scheduler.c` `dispatch_front` emits a trace with the event's own device, kind, and value; the PI completion event carries kind `1` and value `(uint64_t)length` (`0x488`). The observer's PI_ISSUE branch therefore treats that completion-dispatch record as a second issue, resets `pi_write_step` to 0, and the real `PI_COMPLETE` record (kind `4`, token `1`) is then observed at step 0. This is an observer trace-classification defect, not a guest write, and it is consistent with the `other-step-machine-defect` class.

### Correction to the inherited wording

Attempt 05's status said "the PI step machine was reset to 0 before `PI_COMPLETE`" and inferred an extra PI-register write. The ordered trace does not contain an extra PI-register write: the only `w` entries are the three register writes. The reset is caused by the completion-dispatch trace being read as a second PI_ISSUE. The "reset" is real, but its mechanism is the trace-kind collision above, not a guest write.

## Provenance

The reviewed revision is `c3d4f9a0763312be29868f0335efa78515a03e06` (the current HEAD at build and run time). `core_source_sha256` is `0bfa585476c71212520bad4d9ae696b7bae75c43408d997f9f34ffcba299e657`, which equals the SHA-256 of the 40-hex HEAD revision string, per `t64_phase17_expected_init`. The build reconfigured from `.git/HEAD` after the Task 2 commit, so the configure-time revision matches HEAD. `git diff f2a1d8c..HEAD -- core/` is empty, so core behavior is unchanged.

## Observed guest progress

- `prepared-ipl3-entry` at tick 0, PC `0xffffffffa4000040`.
- `ipl3-first-retire` at tick 1, PC `0xffffffffa4000040`, instruction `3044d236`.
- 529,523 retired instructions by the 600,000-tick bound; trace not lost.
- Earliest observer failure: `stage2-dma-mismatch` at tick 529554, PC `0xffffffffa400015c`, opcode `0xbc490010`. The last bus read is `0x0400015c` (SP DMEM) with value `0xbc490010`.
- The DMA observation matches the sealed pins: cart `0x10001150`, DRAM `0x803ffb78` (KSEG0; the PI model masks it to physical `0x003ffb78`), and length register `0x487` (1159).
- Stop kind `unsupported`; no `completion`; the preserved guest capture is zero bytes, so the expected 23-byte transcript was not produced.

## Evidence

The portable receipt is [phase17-attempt-06.json](phase17-attempt-06.json). Local intent/result/meta, the canonical input, retained workset (`t64phase17.dw3plm` with `child-report` and `capture`), and checker streams remain under ignored `build/phase17/attempt-06/`.

The standalone strict checker accepted the preserved attempt-06 workset: `t64-result-check real-run result.json child-report capture` exited 0 with `ok build/phase17/attempt-06/result.json`. This is a valid non-passing envelope, not a guest pass.

### Backward compatibility

The committed `test_real_run_v1` legacy three-key `first_failure.dma` parse control passes (check 13) and asserts `has_pi_complete_probe == false` and `has_step_log == false`; all 70 v1 controls pass. This is the schema-compatibility proof. No HEAD-built strict checker was run on the attempt-04/05 envelopes, which would reject them on identity, not schema. Attempts 01–05 are unchanged; their pinned hashes were re-verified before the run.

Current-tree PII, rights, and provenance scans passed with zero findings before the run and before the commit. No history was rewritten and no requirement status changed.

## Next action

Phase 17 stays in progress. The ordered trace is captured and classified (`other-step-machine-defect`). The fix is deferred to plan 17-18; this plan diagnoses only and applies no fix. BOOT-05 stays blocked; Phase 18 stays gated.
