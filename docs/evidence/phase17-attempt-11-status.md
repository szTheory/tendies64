# Phase 17 attempt-11 status (DIAGNOSTIC measurement)

**Outcome: the attempt-10 terminal stop reproduced exactly, and the SP_RD_LEN
refusal is confirmed as a descriptor-span read DMA. The run's bounded child SP
log overflowed before the refusal, so the ordered refusal window is recorded
from the same run's retained trace ring rather than the child log. This is an
instrumentation limit, not a pass; no plan success claim is made.**

This attempt is a DIAGNOSTIC measurement only: `--real-run-v1 --diagnostic
--bound 2000000` with the unchanged 30,000 ms wall cap and
`T64_REAL_KEEP_WORKSET=1`, run exactly once as attempt 11 after the 17-25
ordered-trace instrumentation was rebuilt into the local targets at build-time
HEAD `e853b75` (`core_source_sha256`
`b6c90836c42a8c2764fd933f8e43a830a9e8dfa3d859b8447eede0f239e59754`).

## Reproduction

The machine reported the identical terminal stop as attempt 10:

| Fact | Value |
|---|---|
| `core_stop.reason` | `cpu-unsupported` |
| `core_stop.tick` / `retired` | `1116477` / `1116391` |
| `core_stop.pc` / `opcode` | `ffffffffb0001108` / `ac650008` |
| observer `stop_kind` | `unsupported` |
| observer `first_failure.bus` | successful `read32` at physical `0x10001108` = `0xac650008` |

The retained 1024-record trace ring is byte-identical to attempt 10's
(SHA-256 `91a44c3b…`), confirming deterministic reproduction.

## The ordered refusal window

The bounded child SP log overflowed at tick 2470, so the ordered sequence for
the refusal window is taken verbatim from the retained trace ring (ticks
1116143..1116477, which fully covers the window):

```
1116457|R|04040014|00000000   SP_DMA_FULL read -> 0
1116461|w|04040000|a4001000   SP_MEM_ADDR
1116463|w|04040004|003f8000   SP_DRAM_ADDR
1116466|i|00000000|0000000a   SP_ISSUE token 10 (prior write DMA)
1116466|w|0404000c|0001f3ff   SP_WR_LEN accepted
1116468|R|04040014|00000000   SP_DMA_FULL read -> 0
1116472|w|04040000|a4000010   SP_MEM_ADDR (DMEM + 0x10)
1116475|w|04040004|00802000   SP_DRAM_ADDR
1116477|r|00000008|00000013   SP_REFUSED offset 0x08, reason 19
```

The terminal record `1116477|4|2|81604378632` decodes to `SP_REFUSED` with
`T64_STATUS_BUS_DEVICE_REFUSED` (19) at register offset `0x08` (`SP_RD_LEN`).
The immediately preceding retirement is `addiu a1,zero,0xfef` at PC
`0xffffffffb0001104`; the store `sw $a1,0x8($a2)` at `0xffffffffb0001108`
is what the bus refused.

## Refusal arithmetic

Recomputed from the logged latches, independently of the attempt-10 receipt:

| Field | Value |
|---|---|
| SP_MEM_ADDR | `0xa4000010` (DMEM, internal start `0x10`) |
| SP_DRAM_ADDR | `0x00802000` (masked 24-bit, 8-byte aligned) |
| raw length field | `0xfef` (count field 0, skip 0) |
| bytes_per_line | `(0xfef \| 7) + 1` = `0xff0` = 4080 |
| line_count | 1 |
| payload | 4080 |
| dram_start | `0x00802000` = 8,396,800 |
| dram_end | `0x00802ff0` = 8,400,880 |
| rdram_bytes | `0x00400000` = 4,194,304 |

`dram_end` exceeds `rdram_bytes`, so `decode_descriptor` refuses the single row
at `core/t64_sp.c:106-124` on the `start_rsp_dma` path
(`core/t64_sp.c:191-196`). The attempt-10 `0xff0` arithmetic was correct and
was not edited.

## Sub-cause and exclusions

- **Sub-cause: descriptor-span.**
- **Queue-full excluded:** `dma_full` requires both the active and pending
  slots (`core/t64_sp.c:37-39`). The prior write DMA occupies the active slot
  with no completion or promotion before the refused read, the pending slot is
  free, and both `SP_DMA_FULL` reads return 0.
- **RSP admission excluded:** the Phase 17 profile is rsp-functional
  (`core/t64_internal.h:1814-1824`), so `start_dma` takes `start_rsp_dma`
  (`core/t64_sp.c:240-242`). The span check refuses at `core/t64_sp.c:191-196`
  before `t64_rsp_ensure_opportunity` at `core/t64_sp.c:202` is reached, and
  ensure_opportunity (core/t64_rsp.c:40-51) never returns
  `T64_STATUS_BUS_DEVICE_REFUSED`.

## Intent (source-grounded)

The pinned SDK intake `build/phase16/intake/sdk-fontfree/boot/loader.c`,
`stage3()` (lines 266-310), commit
`98154dafd5ac50e74ee09a5de1035d24a53f54f0`, clears the reserved RDRAM tail with
an IMEM-sourced write DMA, polls `SP_DMA_FULL`, then sets
`SP_MEM_ADDR=0xA4000010`, `SP_DRAM_ADDR=0x00802000` ("area above 8 MiB,
guaranteed empty") and issues a read DMA of `4096-16-1 = 0xfef` bytes to clear
DMEM from `0x10` to the end of the 4 KiB bank while preserving the boot flags.
The matching ROM words at offsets `0x10f8..0x1108` are
`3c050080 24a52000 ac650004 24050fef ac650008`.

## Scale: memory-like DMA

The SP engine is being used as a memory mover. The early tick-2418..2423 IMEM
request (`SP_MEM_ADDR 0x1000`, `SP_DRAM_ADDR 0x00802000`, `SP_RD_LEN 0xfff`) is
the same warm zero-source pattern, served as zeros: it is a clear of IMEM, not
a microcode load. No `SP_PC` write, no `SP_STATUS` start command, and no
microcode load appears in the retained trace. The terminal gap is a
memory-like read DMA.

The refused span `0x00802000..0x00802ff0` lies entirely above 8 MiB, so simply
widening RDRAM to 8 MiB would not change the outcome. The resolution is a
profile-gated zero-source read model analogous to
`warm_zero_source_sp_transfer`; any profile or contract change is an **owner
decision** and is not authorized by this diagnostic. A later, separately
planned change is comparable in size and risk to the 17-24 PIF RAM window.

## Instrumentation limit

The bounded 1536-byte child SP log stopped at tick 2470. Two causes are
recorded: the run performs 171,339 SP-range register reads, and the scheduler's
RSP-issue trace (`device SP, kind 2, value 0`) collided with the explicit
`SP_REFUSED` kind and filled 47 of the 52 retained entries. The refusal is
therefore visible in the trace ring, not the child log. A post-run fix
(`47613dd`) filters the zero-valued scheduler trace and adds a regression
control; it does not alter this run's measured bytes. A corrected plan should
count reads rather than logging each one, so the ordered trace reaches the
terminal refusal without overflow. Because the plan's overflow-free gate is not
met, this attempt is recorded as instrumentation-incomplete and is not
reported as a plan success.

## Verification record

- One DIAGNOSTIC candidate invocation (`--real-run-v1 --diagnostic --bound
  2000000`, wall 30000, `T64_REAL_KEEP_WORKSET=1`); supervisor exit 1
  (non-pass), child exit 0, `report_valid` true, `invocation_count` 1, mode
  selectors exactly `["--real-run-v1","--diagnostic"]`, no `--capture-out`.
- Standalone recheck `t64-result-check real-run --diagnostic 2000000 REPORT
  CHILD CAPTURE` on the preserved workset: `ok`, exit 0.
- `test_real_run_v1` 101/101 and `test_phase17_observe` 31/31 green before the
  run; the configure-time revision equals HEAD `e853b75`.
- Host load read 8.43 (held) then 6.61 (launched); both readings are in the
  receipt and the ignored `host-load.log`. `git diff eca278c..HEAD -- core/`
  was empty. Attempts 01-10 re-hashed unchanged against their pins.

## Unchanged requirement status

No requirement is marked complete. **BOOT-05 stays blocked**; RUN-08/RUN-09
and CORE-08 keep their prior status; **Phase 18 stays gated**;
`phase17_pass_claim` is false and `requirements_completed` is empty.
