---
phase: 14-mixer-to-the-audio-interface
plan: 06
subsystem: perf
tags: [perf-01, speed-baseline, regression-pins, sampling-profile, host-measurement]
status: complete
requires:
  - phase: 14-mixer-to-the-audio-interface
    provides: plan 14-03 mixer observer (build/gate/core/test_qmix_observer) and the qmix pins at docs/spec/audio-mixer-run.md:102 and :108; plan 14-05 inventory 415
  - phase: 13-corpus-and-queue-transport
    provides: queue tracer observer (build/gate/core/test_queue_tracer) and its pins at docs/spec/rsp-queue-tracer.md:190 and :195
provides:
  - scripts/perf-baseline.py (default five runs per workload, --runs, --workload, --self-check, --profile; test hooks --wrong-pin and --assume-load)
  - docs/evidence/phase14-perf.md (host measurement of one build on one host class, Darwin arm64; five-run table for qtrace and qmix; sanitized sampling profile of qmix)
affects: [14-07, 14-08]
actuals:
  tokens: 8500
  tasks: 3
  commits: 1
plan_head_before: 2ac552a1db876ed95e257b46958bba00fb897696
plan_head_after: e28fa91205b7d63bf307641ecea649be0393c8d5
requirements-completed: [PERF-01]
requirements-partial: []
key-files:
  created: [scripts/perf-baseline.py, docs/evidence/phase14-perf.md]
  modified: []
key-decisions:
  - "Exit codes: 0 numbers (or self-check PASS), 1 pin mismatch (or self-check FAIL), 2 usage, 3 host busy (load above 8), 4 a workload could not run (missing executable, ROM or IPL3, observer nonzero exit, unreadable record). A record whose 'completed' is not true is a pin mismatch (exit 1)."
  - "The self-check's pin control passes --assume-load 0 so it exercises the pin path alone on a loaded host; the load control passes --assume-load 9. Both run --runs 1 --workload qtrace. A timing line is any line starting 'timing '; either control printing one fails the self-check."
  - "--workload qtrace|qmix was added to restrict a run to one workload (the plan's '--runs N for a single tracer run' is --runs 1 --workload qtrace); --runs alone applies to both workloads, qtrace first."
  - "Profile: the slower workload is chosen by one pins-gated run of each (qmix, 0.18 s against 0.12 s). The child is held with SIGSTOP right after spawn and released after the sampler prints 'Sampling process' plus a 0.3 s settle (without the settle one attempt ended before the first sample). Self samples are computed from the call graph (count minus children) and only samples whose stack passes through the observer's main count as run samples; the loader, hold and exit samples are reported as a count. The profile run's record must match both pins before any summary is printed."
  - "Symbol sanitizing: any symbol containing a path separator or hex address, or starting '???', becomes '(unsymbolized)'; image names, offsets, addresses and pids are dropped. The raw profile (build/14-perf/profile-sample.txt) stays in the ignored build tree."
deviations:
  - "[Rule 1 - Bug] First profile design (fixed 0.5 s SIGSTOP hold, top-of-stack table with the sampler's 5-sample cutoff) put 68 percent of samples in the loader and listed only 11 symbols. Replaced before commit with the release-on-attach hold, call-graph self counts and the run-sample denominator (see key decisions). Never committed."
  - "Commit trailer: the executor brief asks for Co-Authored-By: Claude Sonnet 5.5; the commit carries Co-Authored-By: Claude Opus 5.5, the model that executed it (same as plans 14-01 to 14-05)."
  - "Load waits: the one-minute load reached 10.00 and 8.63 during the plan; the script refused (exit 3, 'host busy: load above 8, no numbers') and the run waited about 2 minutes each time. The committed numbers were taken at 4.84, the profile at 4.53."
  - "The gate observers were relinked by 'cmake --build build/gate --target test_qmix_observer test_queue_tracer' before the final measurement (the build tree was older than the plan base); no source changed and the pins matched before and after. Only the post-relink numbers are committed."
  - "Inventory guard mutation (a scratch add_test giving 416) was not run: it needs a CMake edit and reconfigure, which this plan forbids touching; the count 415 is confirmed directly."
verification:
  - "RED: python3 -B scripts/perf-baseline.py before the file existed: \"python3: can't open file '<repo>/scripts/perf-baseline.py': [Errno 2] No such file or directory\", exit 2"
  - "Task 1 single qtrace run (--runs 1 --workload qtrace, load 2.88): 'timing qtrace: runs 1, median 0.125 s, min 0.125 s, max 0.125 s, completion tick 710481, guest ticks per host second 5676782, ratio to model time 0.09083'"
  - "Task 1 verify: 'self-check PASS pin=1 load=3' (exit 0); --runs 1 --wrong-pin exit 1 with 'pin mismatch: workload qtrace field digest pinned 0000000000000000000000000000000000000000000000000000000000000001 observed 403e23686c42ef15de40a5c6e167ab3ef0472494e931096f97d8e800201b77b5' and 'no timing printed: a pin does not match'; --runs 1 --assume-load 9 exit 3 with 'host busy: load above 8, no numbers (one-minute load 9.00)'"
  - "Pin lines checked: rsp-queue-tracer.md:190 'completion tick 710481', :195 'final machine digest 403e2368...77b5'; audio-mixer-run.md:102 'completion tick 1436658', :108 'final machine digest d97138e0...fd60' (each equal to the PINS entry citing it)"
  - "Task 2: five runs each, pins matched on all ten: qtrace median 0.122 s (min 0.120, max 0.129), 5824568 guest ticks per host second, ratio to model time 0.09319; qmix median 0.182 s (min 0.178, max 0.184), 7906626, 0.12651. Profile: qmix, sample, 174 run samples of 380, top symbol t64_has_rdp_vi_profile 13.22 percent. Label and claim-wording greps 1 each; pii-scan --tree findings=0; git status showed only the two new files (no profile file)"
  - "Task 3 controls (scratch copies outside the repository, ROOT pointed at the checkout): qmix completion_tick pin 1436659 -> 'pin mismatch: workload qmix field completion_tick pinned 1436659 observed 1436658', 'no timing printed: a pin does not match', exit 1; LOAD_LIMIT 100 -> 'self-check FAIL load: exit 0, want 3', exit 1; WRONG_DIGEST equal to the real pin -> 'self-check FAIL pin: exit 0, want 1', exit 1; the real script 'self-check PASS pin=1 load=3'"
  - "Task 3 verify after the commit: git diff --quiet 2ac552a HEAD over core/CMakeLists.txt, runner/CMakeLists.txt, scripts/gate.sh, scripts/preflight.sh, scripts/preflight-regexes.txt, scripts/check-test-inventory.sh, .github/workflows/ci.yml: empty; ctest -N Total Tests 415; self-check PASS; git grep perf-baseline over *.sh, *.txt, *.yml, CMakeLists.txt and .github: no reference"
  - "Preflight --no-replay --phase-dir (default base origin/main 2ac552a, load 5.61): PASS in 92 s; oracle-authority, ctest-counts, guards, host-load, head-ci (2ac552a success), timeout-audit, pii, digest-sweep, labels, cheap ok; linux-compile and ucode-linux-preprocess skipped (no C or ucode change since 2ac552a); post-gate-replay skipped by --no-replay (no retained-evidence producer changed)"
  - "plan-lint --phase-dir: findings=0"
---

# Phase 14 Plan 06: pins-gated speed baseline (PERF-01) Summary

`scripts/perf-baseline.py` times the queue tracer and mixer observers five times each on
`ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k` and prints figures only when every run's completion
tick and final machine digest equal literal regression pins copied from the committed documents,
and only when the one-minute load is at most 8. Pins-gated numbers exist for both workloads, with
one sanitized sampling profile of the slower workload (qmix). The numbers are recorded in
`docs/evidence/phase14-perf.md` as a host measurement of one build on one host class
(`Darwin arm64`), and they cover observer plus core. They are not a performance, compatibility or
hardware claim. Nothing was added to CTest, the gate, preflight or CI; the inventory stays 415.

Claim wording, unchanged: unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest

## Results

| Workload | Median s | Min s | Max s | Guest ticks per host second | Ratio to model time |
|----------|----------|-------|-------|-----------------------------|---------------------|
| qtrace (tick 710481) | 0.122 | 0.120 | 0.129 | 5824568 | 0.09319 |
| qmix (tick 1436658) | 0.182 | 0.178 | 0.184 | 7906626 | 0.12651 |

PERF-01: complete for this plan (pins-gated numbers and one profile exist). Per the standing rules
the REQUIREMENTS checkbox is not ticked here; plan 14-08's close record does that.

## Commits

- e28fa91 feat(perf): pins-gated speed baseline for the tracer and mixer workloads (PERF-01)

## Threat mitigations

- T-14-21: the raw profile is only at build/14-perf/profile-sample.txt (ignored); the committed
  summary holds symbol names and percentages; pii-scan --tree findings=0.
- T-14-22: numbers print only after every run matches both pins; self-check and three scratch
  mutants prove the refusal paths.
- T-14-23: fixed label, `uname -sm` only, explicit observer-plus-core and no-claim sentences.
- T-14-SC: nothing installed (`sample` is part of the host OS).

## Notes for later plans

- The pins in the script move only with the document lines they cite. If Phase 15 re-pins
  `rsp-queue-tracer.md:190/195` or `audio-mixer-run.md:102/108`, the script will refuse numbers
  (exit 1) until its PINS entries and their line comments are updated from the documents.
- Each run is only 0.12 to 0.18 s, so the medians are sensitive to load; the 1 ms sampler gives
  about 170 run samples. The symbol `t64_has_rdp_vi_profile` ranking first is a sampler resolution
  of the Release build (see the evidence file caveat), not a finding.
- The script prints repository-relative paths only; observer logs and records are under
  build/14-perf.

## Self-Check: PASSED
