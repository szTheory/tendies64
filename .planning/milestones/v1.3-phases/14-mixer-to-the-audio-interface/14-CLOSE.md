# Phase 14 close record

Hosted evidence of run 46836192306 (workflow ci, event push, head 02e883efa12ee3d51b5c410ccb6bee01addb5330, gate-linux job 143305116737 and gate-macos job 143305116908 both success) was read from the two job logs with `gh run view --log --job`. That head contains every code, test, fixture and CMake change of plans 14-01 to 14-07; the commits after it carry the review record, this close record, the SUMMARY bookkeeping and a one-line observation label in `docs/spec/audio-mixer-run.md` (docs only). An id below is CLOSED only where both job logs show the named lines; a PENDING line would become 'CLOSED: ID - evidence' only after the hosted gate-macos and gate-linux job logs of a head containing its evidence are read. Each CLOSED id sits in requirements-completed of the owning SUMMARYs (AUD-05: 14-01, 14-03, 14-04; AUD-04: 14-02, 14-03, 14-04, 14-07, 14-08; VER-07: 14-05, 14-08; PERF-01: 14-06, 14-08).

CLOSED: AUD-04 - run 46836192306 (head 02e883e): on gate-linux (GNU 13.3.0, T64_WERROR ON, 418 of 418, `[gate] PASS`) and gate-macos (Darwin arm64, 418 of 418, `[gate] PASS`) the eight mixer names passed: unit.core.qmix.observe (Linux 7.16 s, macOS 3.37 s, TIMEOUT 20), repo.qmix-qualify, repo.qmix-check, repo.qmix-controls, repo.qmix-model-selftest, repo.qmix-variants-selftest, unit.core.qmix.variants-observe (1.62 s, 0.47 s) and repo.qmix-variants-check; the gate-linux log shows `Building C object core/CMakeFiles/test_qmix_observer.dir/tests/test_qmix_observer.c.o` and its link (the observer that also runs the variants ROM) and no compiler warning or error line; local evidence: review records 14-REVIEW-audio.md and 14-REVIEW-state-perf.md
CLOSED: AUD-05 - run 46836192306 (head 02e883e): the eight unit.core.ai.start-interrupt names (idle-start, enable-after-queue, queued-behind-active, refused-write, completion-to-idle, pause-resume, ack-keeps-others, legacy-unchanged) passed on gate-linux and gate-macos (0.01 to 0.03 s, TIMEOUT 30), and repo.qmix-check, which holds the mixer activation rows with MI AI pending, passed on both; the gate-linux log shows `Building C object core/CMakeFiles/test_ai_start_interrupt.dir/tests/test_ai_start_interrupt.c.o` and its link with no compiler diagnostic
CLOSED: VER-07 - run 46836192306 (head 02e883e): the five unit.core.state.v27-microcode names passed on gate-linux and gate-macos below TIMEOUT 30 (split-qtrace 5.33 s Linux and 3.70 s macOS, split-qmix 9.65 and 6.92, import-qtrace 6.87 and 6.09, import-qmix 9.83 and 7.12, doctored-blob 3.79 and 2.85); the gate-linux log shows `Building C object core/CMakeFiles/test_state_v27_microcode.dir/tests/test_state_v27_microcode.c.o` and `Linking C executable core/test_state_v27_microcode` with no compiler diagnostic; local evidence: both VER-07 mutants KILLED in the review clone (14-REVIEW-state-perf.md)
CLOSED: PERF-01 - pins-gated numbers in docs/evidence/phase14-perf.md for qtrace and qmix (five runs each, every run matching its completion-tick and digest pins), the wrong-pin control refused numbers (exit 1, no timing line), the self-check passes, and no CMake, gate, preflight or CI file names the script (no gate test)

Variants: plan 14-07 ran and was not cut. The resampling variants (steps 0.5, 2.0 and 1.25 and two looping waveforms) passed every contract row on their first run; the inventory is 418, the manifest 69 entries and the phase has 8 plan files (14-01 to 14-08), so no fix plan 14-09 exists.

Named set: no narrowing under open item O-4. No blocker survived a fix plan, so the whole named set stays: A1, A2, A2B (the settings round trip), A3 and A2U (the unaligned output).

The A3 limit: A3 is committed with a silent ninth channel. That proves the large (32 channel) mixer core runs and does not prove the VMACF alignment of the large core; the vendor guide was not fetched (adjudication Q1). If a later source settles it, a core fix is a new numbered plan.

Limits carried to the Phase 15 VER-08 close:
- the active-PC IMEM overwrite is excluded (ACTIVE_IMEM_WRITE);
- SP DMA arbitration (sp-dma-beat-priority-v1) is software policy;
- SP DMA register read-back is not modelled;
- the 8 KiB AI address carry is not modelled;
- VADPCM and stereo-flag waveforms refuse or are excluded;
- runner raw capture is not used for the mixer;
- runner state import is state 25 only (a runner state 27 import is open item O-6);
- the AUD-05 idle start is an interpretation of secondary text (n64brew revision 5924), software policy, unqualified against hardware.

Every tick, count and digest recorded on the provisional si-v3 ids in this phase is a regression pin, never cross-phase evidence; a Phase 15 profile-text change moves the base and variant mixer pins, the VER-07 cut ticks and the PERF-01 pins together. Claim wording: unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest. Nothing is claimed about libdragon software, games, audio quality, accuracy or hardware compatibility.
