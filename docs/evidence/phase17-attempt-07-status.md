# Phase 17 attempt 07 status

**Status: not passed.** The fixed-observer local invocation launched the guest and produced a real, bounded `t64.real-run` v1 result. Host status is `ok`; guest verdict is `timeout` (stop kind `guest-bound`). The 17-18 observer fix held: the stage-2 DMA completion passed and the guest advanced past it to `stage2-entry` at the pinned PC `0x803ffb78`. The guest then began the ELF-load DMA sequence and was still executing in the stage-2 loader when the 600,000-tick guest bound was reached. No transcript, ELF entry, or code-13 completion was observed.

## What ran

The supervisor was invoked exactly once with the reviewed argv and the attempt-07 paths: one mode selector (`--real-run-v1`), the pinned fixture ID `phase16-libdragon-guest` and ROM digest `bdc226f0…`, the bound 54-byte input, and no `--capture-out`. `T64_REAL_KEEP_WORKSET=1` was set inline, so the supervisor retained its private child report and capture. The supervisor forked the runner child (child exit 0) and finalized a valid envelope (`report_valid: true`). Limits were unchanged: 30,000 ms wall, 600,000 guest ticks, 4,096 log limit. The host 1-minute load was 3.48 at the run (all readings were below the limit of 8; no deferral was required).

## The observer fix held

The step-event log at the completion tick is the proof. From the preserved child report (`build/phase17/attempt-07/t64phase17.H0SlEP/child-report`), `guest.first_failure.dma.step_log` (truncated to the stage-2 DMA):

```
402027|w|04600000|803ffb78|0|1;402028|w|04600004|10001150|1|2;528973|i|00000000|00000001|2|3;528973|w|0460000c|00000487|3|4;529554|d|00000000|00000488|4|4;529554|c|00000000|00000001|4|4;...
```

| Tick | Kind | Addr | Value | From → To | Meaning |
|---|---|---|---|---|---|
| 402027 | `w` | `04600000` | `803ffb78` | 0 → 1 | PI DRAM address write; masked `003ffb78` matches the pin |
| 402028 | `w` | `04600004` | `10001150` | 1 → 2 | PI CART address write; matches the pin |
| 528973 | `i` | `00000000` | `00000001` | 2 → 3 | Stage-2 `PI_ISSUE` (token 1) |
| 528973 | `w` | `0460000c` | `00000487` | 3 → 4 | PI WR_LEN write; `0x487` = 1159, transfer `0x488` bytes |
| 529554 | `d` | `00000000` | `00000488` | 4 → 4 | Completion dispatch — logged as a **non-resetting** `d` entry, step preserved at 4 |
| 529554 | `c` | `00000000` | `00000001` | 4 → 4 | `PI_COMPLETE` (token 1) observed at step **4** |

This is exactly the behavior the 17-18 fix introduced: the scheduler's PI completion dispatch is no longer misread as a second `PI_ISSUE`, so `pi_write_step` stays at 4 and the stage-2 DMA completion gate passes. The transferred-RDRAM digest is `8fb676da73ed25c97a250ee7fdc1c20f1d89ca6ee400220fbabdae16dd030cd0`, equal to the sealed expected digest.

## Guest progress (honest outcome)

The guest reached four of the eight contract milestones in order:

| # | Milestone | Tick | PC |
|---|---|---|---|
| 1 | `prepared-ipl3-entry` | 0 | `0xffffffffa4000040` |
| 2 | `ipl3-first-retire` | 1 | `0xffffffffa4000040` (instruction `3044d236`) |
| 3 | `stage2-dma` | 528973 | `0xffffffffa4000144` (cart `0x10001150`, dram `0x003ffb78` masked, length `0x488`) |
| 4 | `stage2-entry` | 530794 | `0xffffffff803ffb78` |

After `stage2-entry` the guest issued four more PI DMA transfers (tokens 2–5) that load the embedded-ELF segments. The last is the large transfer from cart `0x10001c70` to dram `0x8000a310`, length register `0x133c5` (`0x133c6` bytes), which completed at tick 574794. From there to the bound the guest kept retiring instructions (599,935 retired) at PC `0xffffffff803ff918`, opcode `0x00801025`, in the stage-2 loader.

The guest did **not** reach `embedded-elf-load` (decoded-ELF digest `786caf5e…`), `stage3-entry`, `elf-entry` (`0x80000400`), the 23-byte transcript `tendies64 libdragon 21\n` (SHA-256 `96d7cb05…`), or the code-13 completion at `0x8000e9a8` within the deterministic 600,000-tick bound. `stop_kind` is `guest-bound`; `completion` is null; the preserved capture is zero bytes.

Per the v1 contract, this is a valid `timeout` verdict: host status `ok`, valid child report, known progress, `stop_kind` `guest-bound`, observed ticks equal to the guest bound, and no completion. It is not a pass and not a wall timeout.

## Classification

**Non-passing: the blocker moved from an observer classification defect to the guest not completing the ELF handoff within the pinned bound.**

- The 17-18 observer fix is confirmed: stage-2 DMA completion passes, and `stage2-entry` is reached at the pinned PC.
- The guest performs the ELF-load DMA sequence and is still executing in the stage-2 loader at the bound. Whether it would complete with more ticks is unknown; the pinned qualifying bound is 600,000 ticks and must not be widened.
- This is a new real condition, not a replay of this command. It becomes evidence for a further gap-closure plan.

## Provenance

The reviewed revision is `a12a4c49049ee0f2c6b96afd9a0c3b3ba0f203af` (the current HEAD at build and run time). `core_source_sha256` is `c3bc5d33f3d1f2fcce92eaa722f8721d5a3e3671c513199baa851c11e1603fd6`, which equals the SHA-256 of the 40-hex HEAD revision string, per `t64_phase17_expected_init`. The rebuilt `t64-supervisor` and `t64-runner-real` embed `a12a4c49…` as `T64_SOURCE_REVISION`. `git diff f2a1d8c..HEAD -- core/` is empty, so core behavior is unchanged.

## Evidence

The portable receipt is [phase17-attempt-07.json](phase17-attempt-07.json). Local intent/result/meta, the canonical input, the retained workset (`t64phase17.H0SlEP` with `child-report` and `capture`), and the checker streams remain under ignored `build/phase17/attempt-07/`.

The standalone strict checker accepted the preserved attempt-07 workset: `t64-result-check real-run result.json child-report capture` exited 0 with `ok build/phase17/attempt-07/result.json`. This is a valid non-passing envelope, not `R-V1-INVALID`, and not a guest pass.

### Backward compatibility

The committed `test_real_run_v1` legacy three-key `first_failure.dma` parse control passes (check 13) and asserts `has_pi_complete_probe == false` and `has_step_log == false`; all 70 v1 controls pass. This is the schema-compatibility proof. No HEAD-built strict checker was run on the attempt-04/05 envelopes, which would reject them on identity, not schema. Attempts 01–06 are unchanged; their pinned hashes were re-verified before the run.

Current-tree PII, rights, and provenance scans passed with zero findings before the run and before the commit. No history was rewritten and no requirement status changed.

## Next action

Phase 17 stays in progress. The observer classification defect is fixed and the guest now reaches `stage2-entry` and begins the ELF-load DMA sequence, but it does not complete the handoff within the pinned 600,000-tick bound. The next gap-closure plan should investigate whether the stage-2 loader makes forward progress (decompression) or stalls after the large ELF-load DMA, using the captured `step_log` and PC/opcode facts. Do not widen the bound or replay this command blindly. BOOT-05 stays blocked; Phase 18 stays gated.
