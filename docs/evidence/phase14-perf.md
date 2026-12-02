# Phase 14 speed baseline (PERF-01): host measurement of one build on one host class

Label: host measurement of one build on one host class. Not a test, not a gate, no threshold.

Workloads: unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest (the qtrace and qmix ROMs of plans 13-15 and 14-02).

The figures below measure observer plus core: each observer (`test_queue_tracer` for qtrace,
`test_qmix_observer` for qmix) steps the machine one guest tick at a time and samples state every
tick, so most host time is observer work around the core, not the core alone. They were taken on
one host and are neither a performance claim nor a compatibility claim nor a hardware claim; they
say nothing about any other build, host or workload, about real-time playback or about console
timing.

## How the numbers were produced

- Script: `python3 -B scripts/perf-baseline.py` (standard library only; not registered with CTest
  and not called by `scripts/gate.sh`, `scripts/preflight.sh` or the CI workflow).
- Host class (`uname -sm` only): `Darwin arm64`.
- Build: the `gate` preset (Release, `T64_WERROR=ON`), observers and ROMs built from head
  `2ac552a1db876ed95e257b46958bba00fb897696` (the plan 14-06 base; this plan changes no core,
  observer, fixture or build file).
- Profile id: `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k`; budget 100000000, as the
  `unit.core.qtrace.observe` and `unit.core.qmix.observe` registrations use.
- Wall time is measured from process start to process exit around each observer run
  (`time.perf_counter_ns`), five runs per workload. Guest ticks per host second is the completion
  tick over the median seconds; the ratio to model time is the completion tick over 62500000
  ticks per second, divided by the median seconds.
- Gate on numbers: the script prints a figure only when every run's record says `completed`, and
  its completion tick and final machine digest equal the literal pins in the script; a mismatch
  prints the mismatch and no timing and exits 1. It refuses numbers when the one-minute load
  average is above 8 (exit 3). One measurement attempt in this plan met a one-minute load of 8.63
  and was refused by the script; the host was then left to settle and the run below was taken at
  a one-minute load of 4.84.

### Pins (regression pins, never expectations)

The pins are recorded on a provisional id and move with the documents they are copied from; they
are not cross-phase evidence.

| Workload | Field | Pin | Copied from |
|----------|-------|-----|-------------|
| qtrace | completion tick | 710481 | `docs/spec/rsp-queue-tracer.md:190` |
| qtrace | final machine digest | `403e23686c42ef15de40a5c6e167ab3ef0472494e931096f97d8e800201b77b5` | `docs/spec/rsp-queue-tracer.md:195` |
| qmix | completion tick | 1436658 | `docs/spec/audio-mixer-run.md:102` |
| qmix | final machine digest | `d97138e09ddf26138644b134ce8278c5d76f0fb612dfc1c3272281bde932fd60` | `docs/spec/audio-mixer-run.md:108` |

## Five-run measurement (all pins matched on every run)

| Workload | Runs | Median s | Min s | Max s | Completion tick | Guest ticks per host second | Ratio to model time |
|----------|------|----------|-------|-------|-----------------|-----------------------------|---------------------|
| qtrace | 5 | 0.122 | 0.120 | 0.129 | 710481 | 5824568 | 0.09319 |
| qmix | 5 | 0.182 | 0.178 | 0.184 | 1436658 | 7906626 | 0.12651 |

The script's own output lines for this run:

```text
host measurement of one build on one host class (uname -sm: Darwin arm64)
timing qtrace: runs 5, median 0.122 s, min 0.120 s, max 0.129 s, completion tick 710481, guest ticks per host second 5824568, ratio to model time 0.09319
timing qmix: runs 5, median 0.182 s, min 0.178 s, max 0.184 s, completion tick 1436658, guest ticks per host second 7906626, ratio to model time 0.12651
These figures cover observer plus core (the observer steps the machine one guest tick at a time) for one build on one host; they are not a performance, compatibility or hardware claim.
```

## One sampling profile (sanitized summary)

`python3 -B scripts/perf-baseline.py --profile`: one pins-gated run of each workload chose the
slower one (qmix); one further qmix run was sampled with the platform sampler (macOS `sample`,
1 ms interval) and its record matched both pins. The raw profile stays in the ignored build tree
only; the summary below keeps symbol names and percentages and drops every path, address, process
id, host name and user name.

The run lasts about 0.18 s, so the profile is small: 174 of 380 samples have a stack inside the
observer's `main` (the run samples); the remainder lie outside `main` (loader start-up, including
the short hold that lets the sampler attach before the run starts, and process exit). Percentages
are of the run samples, by self samples (top of stack). Symbol names are as the sampler resolved
them from the Release build; inlining and code folding can place one function's samples under
another name, so this list locates time and does not name causes.

| Self % of run samples | Symbol |
|-----------------------|--------|
| 13.22 | `t64_has_rdp_vi_profile` |
| 10.92 | `compress` |
| 6.90 | `t64i_rdp_memory_coverage_invalidate` |
| 6.32 | `cpu_instruction_exception` |
| 4.60 | `t64i_cp0_synchronize_guest_time` |
| 4.60 | `t64i_cpu_step` |
| 4.02 | `t64i_schedule_check_capacity` |
| 3.45 | `is_branch_instruction` |
| 3.45 | `t64i_scheduler_advance` |
| 2.87 | `execute_integer` |
| 2.87 | `t64i_rdram_filter_read` |
| 2.87 | `t64i_schedule_commit` |
| 2.30 | `t64_audio_info` |
| 1.72 | `event_can_dispatch` |
| 1.72 | `main` |

## Limits

- One build, one host, one load window; no repeat across hosts, compilers or build types.
- Observer plus core only; the observers' per-tick sampling is part of every figure.
- No threshold, no gate and no claim follow from these figures. PERF-01 asks for the baseline
  script, pins-gated numbers and one profile, and that is all this file records.
