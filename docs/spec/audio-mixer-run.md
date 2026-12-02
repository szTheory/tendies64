# Mixer to the audio interface: the run, its controls and the observed ledger (AUD-04, AUD-05)

Status: recorded by Phase 14 plan 03, the first run of the mixer guest on the core. Claim wording, exactly:

unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest

Nothing is claimed about libdragon software, games, audio quality, accuracy or hardware compatibility.
Evidence tier: authored-scope software interface. The expectations are the ones of
`docs/spec/audio-mixer-cases.md` and `fixtures/qmix/qmix.expected.json`, committed in the mixer expectations
commit (`docs/evidence/phase13-bases.txt`) before the guest, the builder, the observer and this run existed. This
document holds no expectation: the run numbers it records are regression pins in the labelled section below.

## Run identity

| Item | Value |
|------|-------|
| ROMs (build-only manifest rows, never committed or uploaded) | `qmix-rom` (accepted), `qmix-wrong-sample-rom` (control) |
| Profile of the claim | `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k` (provisional v1.3 family id) |
| Earlier id of the RED control | `ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k` |
| Observer | `core/tests/test_qmix_observer.c` (`unit.core.qmix.observe`, fixture `t64_qmix_results`) |
| Judge | `fixtures/qmix/qmix_judge.py` (`repo.qmix-check`, `repo.qmix-controls`); imports `qmix_model` and reads the expected file unchanged |
| Records | three JSON files under the build tree (`qmix-records/main.json`, `wrong-sample.json`, `legacy.json`); never evidence uploads, never tracked |

The observer advances the machine one guest tick at a time and drains the AI packets through the public observer
API after every tick (the packet queue holds two packets, research C6). Independently of the guest it samples every
SP DMA descriptor that becomes active (bank, destination, length, RDRAM span, RSP PC and halt state, and whether an
IMEM destination ever covers the PC while the RSP runs), every JR the RSP retires (site and target), every refused RSP
attempt (tick, PC and reason kind; no instruction word is recorded), the RSP halt transitions, every AI descriptor
activation with the MI AI pending bit at that tick, and the VER-07 in-flight classes at every tick. After the
completion break it reads the output buffers, the neighbors of the unaligned buffer, the settings-block positions and
the DMEM filter state directly from the machine.

## Compare points and result

Both compare points of `docs/spec/audio-mixer-cases.md` are judged by exact byte equality, never a tolerance:

- RDRAM output bytes of the five commands (A1 into OUT0, A2 into OUT1, A2B into OUT2 after the settings round trip,
  A3 into OUT3 with the silent ninth channel on the large core, A2U into the unaligned OUTU), the OUTU neighbor before
  (preserved) and after (the model's copy of frame 8), the positions stored back (the guest's copy after each command
  and the observer's read of the four settings blocks after completion) and the DMEM filter state (observer read and
  guest copy): every row PASS on the family id.
- AI packets copied through the public observer API (the bytes the raw-capture bundle would carry): four packets, in
  descriptor order OUT0, OUT1, OUT2, OUT3, each 160 bytes equal to the expected packet bytes, 40 frames, rate
  48,681,812 / 4224, two channels, 16 bits, s16be: every row PASS.
- AUD-05: the four AI descriptor activations (the start of OUT0 from idle and the promotions of OUT1, OUT2 and OUT3)
  each have MI AI pending set at the activation tick, and the guest's eleven MI AI and AI status observations equal
  the family column of the cases document: every row PASS.
- The first RSP halt after the kernel starts is at PC 0x18 (the kernel idle point of plan 13-15); the guest finished
  its schedule (done magic, no timeout marker).

## Observed summary

- Refusal count: 0 on the accepted ROM, the wrong-sample ROM and the earlier id.
- Resource-limit yields: 0 (the observer never waited on the packet queue).
- IMEM-destination SP DMA descriptors once the kernel runs: one, the kernel overlay path loading the mixer text to IMEM
  offset 0x288 (2712 bytes) with the RSP running at PC 0x248 (observation of this run, not a pin and not asserted by any test); the destination does not contain the PC at issue and no
  tick of the transfer had the PC inside it. The guest's boot load of the kernel text (IMEM offset 0, 648 bytes) runs
  with the RSP halted. The mixer itself issued no IMEM-destination DMA. Every IMEM destination was checked against the
  `ACTIVE_IMEM_WRITE` exclusion; none covered the PC.
- JR targets: the mixer's JR sites lie in the overlay text and all targets lie inside the loaded text 0x288 to 0xd1f;
  the kernel's JR targets lie inside the kernel text or the overlay text.
- SP DMA RDRAM spans after kernel start: all inside RDRAM and 8-aligned (settings blocks, waveform windows, output rows,
  the queue, the overlay data and text, the scratch header).
- No compressed-audio command was sent.

- VER-07 in-flight classes: (a) present, (b) present, (c) present, co-occurrence present

Class (a) is an SP DMA descriptor active while the RSP halted flag is clear, (b) the AI active with a second
descriptor queued (descriptor count 2), (c) the MI AI pending bit set. Plan 14-05 reads the line above first. The tick
counts are regression pins below.

## Controls

| Control | Required result | Observed |
|---------|-----------------|----------|
| Doctored record, one RDRAM output byte | flagged | flagged by the row `output A1 (OUT0)` |
| Doctored record, one packet byte | flagged | flagged by the row `packet 1 (OUT1) bytes` |
| Doctored record, only the MI AI pending field of activation 1 cleared | exactly one FAIL, `MI AI pending at activation 1`, every other row PASS | exactly that one FAIL |
| Wrong-sample ROM (one sample of channel 0 changed) | the accepted-ROM checker reports FAIL | FAIL for A1, A2, A3 and A2U outputs and packets 0, 1 and 3; A2B unchanged, as the cases document says |
| Accepted ROM on the earlier si-v2-s32k id | first FAIL line `FAIL kernel idle pc: got 0x14, want 0x18`, completed and refusal count PASS, every AUD-05 row FAIL | exactly that: the kernel stops at its first BREAK before any AI write, the guest's boot wait runs out (timeout marker 3) and reaches the completion break, no AI activation occurs |

The compressed-audio refusal control is not planned (plan 14-02 context; decision 2 says dropping it is not a cut).

## Limits

- A3 uses a silent ninth channel: it proves the large mixer core is selected and runs; VMACF alignment is not proven.
- The active-PC IMEM overwrite is excluded (`ACTIVE_IMEM_WRITE`).
- SP DMA arbitration is software policy (`sp-dma-beat-priority-v1`), unqualified against hardware.
- SP DMA register read-back is not modelled.
- The 8 KiB AI address carry is not modelled; the buffers avoid the condition.
- VADPCM and stereo-flag waveforms refuse or are excluded; the compressed-audio command is never sent.
- The runner raw-capture bundle is not used for the mixer (it needs both a video and an audio stream and is bound to
  the Phase 8 audio profile): recorded as a limit, not a gap; the observer packet API is the capture.
- Runner state import is state 25 only.
- The AUD-05 start interrupt is software policy where the cited text is silent (the idle case), unqualified against
  hardware.

## Regression pins (never expectations)

Each line below was recorded from the passing run of the accepted ROM and is asserted separately by `repo.qmix-check`.

- regression pin (recorded on a provisional id; re-recorded as behavior lands in Phase 15; never cross-phase evidence): completion tick 1436658
- regression pin (recorded on a provisional id; re-recorded as behavior lands in Phase 15; never cross-phase evidence): AI activation ticks 568763, 785682, 1002601 and 1219520
- regression pin (recorded on a provisional id; re-recorded as behavior lands in Phase 15; never cross-phase evidence): in-flight tick counts (a) 3078, (b) 646442, (c) 216969, all three 500
- regression pin (recorded on a provisional id; re-recorded as behavior lands in Phase 15; never cross-phase evidence): first co-occurrence tick 573077
- regression pin (recorded on a provisional id; re-recorded as behavior lands in Phase 15; never cross-phase evidence): SP DMA descriptor count 85
- regression pin (recorded on a provisional id; re-recorded as behavior lands in Phase 15; never cross-phase evidence): bank-conflict stalls IMEM 339 and DMEM 61, DMA queue-full stalls 0
- regression pin (recorded on a provisional id; re-recorded as behavior lands in Phase 15; never cross-phase evidence): final machine digest d97138e09ddf26138644b134ce8278c5d76f0fb612dfc1c3272281bde932fd60

## Variant regression pins (never expectations)

The resampling variants ROM `phase14-qmix-variants-s32k` of plan 14-07 (expectation
`docs/spec/audio-mixer-variants.md`, `fixtures/qmix/qmix_variants.expected.json`, committed before the ROM
existed) passed every contract row of `repo.qmix-variants-check` on its first run on
`ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k`: RDRAM output, packet bytes and metadata of V05, V20, V125 and
VLP, positions, filter state, the eleven MI AI observations, MI AI pending at each of the four activations,
refusal count 0, and the doctored-copy self-test flags one changed output byte and one changed packet byte.
Each line below was recorded from that run and is asserted separately by `repo.qmix-variants-check`; the base
pin lines above are unchanged.

- regression pin (recorded on a provisional id; re-recorded as behavior lands in Phase 15; never cross-phase evidence): variants completion tick 1436589
- regression pin (recorded on a provisional id; re-recorded as behavior lands in Phase 15; never cross-phase evidence): variants AI activation ticks 568693, 785612, 1002531 and 1219450
- regression pin (recorded on a provisional id; re-recorded as behavior lands in Phase 15; never cross-phase evidence): variants in-flight tick counts (a) 2284, (b) 646869, (c) 216970, all three 480
- regression pin (recorded on a provisional id; re-recorded as behavior lands in Phase 15; never cross-phase evidence): variants first co-occurrence tick 572580
- regression pin (recorded on a provisional id; re-recorded as behavior lands in Phase 15; never cross-phase evidence): variants SP DMA descriptor count 58
- regression pin (recorded on a provisional id; re-recorded as behavior lands in Phase 15; never cross-phase evidence): variants bank-conflict stalls IMEM 339 and DMEM 48, DMA queue-full stalls 0
- regression pin (recorded on a provisional id; re-recorded as behavior lands in Phase 15; never cross-phase evidence): variants final machine digest 2d6b87b8d71c2a5f3f902d36ca4d10f8c462dfa329b3be041afe60a147cda9aa
