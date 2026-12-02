# VER-07: split versus whole, export and import with microcode running and DMA in flight

Status: invariants of Phase 14 plan 05, committed before the test `core/tests/test_state_v27_microcode.c` exists
and before any VER-07 run. Claim wording, exactly:

unmodified libdragon RSP microcode at a pinned commit, driven by an authored guest

Nothing is claimed about libdragon software, games, audio quality, accuracy or hardware compatibility. Evidence
tier: authored-scope software interface. This document holds no number taken from a run: the cut ticks are found
by the test at run time and every tick it prints is a regression pin, never an expectation.

Input read first: `docs/spec/audio-mixer-run.md` records `- VER-07 in-flight classes: (a) present, (b) present, (c)
present, co-occurrence present` (plan 14-03, from the mixer run). The co-occurrence the cuts need is therefore
known to exist on the family id; the test still finds it itself and fails when it is absent.

## Scope and route

- Core level only, through the public `t64_machine_advance`, `t64_machine_digest`, `t64_machine_state_export`,
  `t64_machine_state_import`, `t64_audio_info` and `t64_audio_copy`. The test includes `core/t64_internal.h` for the
  cut-class predicates and the drain rule only (read access; it never writes machine state).
- ROMs: the queue tracer accepted ROM `phase13-qtrace-s32k` (manifest row `qtrace-rom`) and the mixer accepted ROM
  `phase14-qmix-s32k` (manifest row `qmix-rom`), both build-only, never committed. Environment: `T64_QTRACE_ROM`,
  `T64_QMIX_ROM` (the ROM paths); `T64_TEST_IPL3_PATH` is passed as for every state test.
- Profile: `ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k` (provisional v1.3 family id, state 27). Each import goes
  into a fresh machine created for the same id and admitted with the same ROM.
- Run end: the guest completion break (stop reason `GUEST_COMPLETION`) within a budget of 100,000,000 guest ticks.
  A run that does not complete fails the case.

## Compared values (every partition and every import against the whole run)

1. The machine digest (`t64_machine_digest`) after the final drain.
2. The completion tick (the machine tick at the `GUEST_COMPLETION` stop).
3. The audio packets: count, and for each packet its sequence, first sample index, first and last tick, frame
   count, rate numerator and denominator, channels, bits per sample, encoding, byte length and every byte copied
   by `t64_audio_copy`. The qtrace ROM never starts AI, so its packet list is empty in every run (compared all the
   same).
4. The drain list: for every drain, its key (below) and the packet sequences it took.
5. RDRAM output bytes. Mixer ROM: the output rows `0x00110000` to `0x00110A00` (OUT0 to OUT3, the OUTU region and
   its neighbors), the settings blocks `0x00102000` to `0x00103000` and the guest results block `0x00180000` to
   `0x00180500`. Queue tracer ROM: the DMA output `0x00110000` (64 bytes), the results block `0x00180000` (8192
   bytes) and the queue `0x00200000` (4096 bytes). Addresses are authored copies of `fixtures/qmix/qmix_layout.inc`
   and `fixtures/qtrace/qtrace_layout.inc`.
6. SP_STATUS (`machine->rsp.sp_status`), the RSP PC (`machine->rsp.pc`) and AI status (`t64_ai_read_register` of
   AI_STATUS, a read without side effect).
7. Import only: the re-export of the imported machine at the cut, byte-equal to the blob it was imported from, and
   the digest of the imported machine at the cut equal to the source machine's.

## Drain rule (identical in every run)

The AI packet queue holds two packets (`T64_AUDIO_QUEUE_CAPACITY`, research C6) and holds the machine back when full.
A packet is drained only:

- on a `RESOURCE_LIMIT` stop whose front scheduler event is the AI sample event waiting for output capacity
  (`t64_ai_event_waits_for_output_capacity` of the front event is true: the backpressure stop), and
- once at the end, after the completion stop.

Never at a partition boundary, never on a `BOUND` stop, and never on a `RESOURCE_LIMIT` stop of the per-call event
budget (that stop falls at a partition-dependent point; draining there would make the drain points depend on the
partition). A drain copies every retained packet. Its key is the tick of the blocked front event (the end drain has
the key "end"), which does not depend on where the caller's step boundaries fall. The drain lists of all runs are
asserted equal. An import run continues the drain list of the source run: drains before the cut come from the source
machine, drains after it from the imported machine. Any other `RESOURCE_LIMIT` stop is re-issued with the same
bound; a run that makes no tick progress over 1000 consecutive stops fails as stalled.

## Partitions

- whole: one advance request with the bound equal to the budget, re-issued with the same bound after every
  resource-limit stop until completion.
- one-tick: one request per guest tick (the observation pass below; it is also a compared partition).
- fixed steps of 7, 997 and 65,537 ticks: each request's bound is the previous bound plus the step.
- one window per cut: one request to `cut - 64`, then one-tick requests to `cut + 64` (64 ticks before and after the
  cut), then one request to the budget.

Step derivation (coprime with every cadence the two ROMs use). 7, 997 and 65,537 are primes, so a step is coprime
with a repeating cadence unless the cadence is a multiple of it. Repeating cadences: the RSP issue opportunity and
the CPU base issue interval are one tick (every step is coprime with 1); an SP DMA descriptor takes 12 setup
opportunities then one 8-byte beat per opportunity, so the setup period 12 is no multiple of any step, and a
descriptor of n bytes lasts 12 + n / 8 ticks without stalls (single descriptor lengths are not a repeating cadence;
the one-tick windows cover the ticks around each cut); the AI sample
period on the mixer ROM is `62,500,000 * 4224 / 48,681,812` guest ticks, a non-integer whose event gaps are 5,422
and 5,423 ticks (5,422 = 2 x 2,711; 5,423 = 11 x 17 x 29; neither is a multiple of 7, 997 or 65,537); a 40-frame
packet spans about 216,919 ticks, not an integer cadence. The steps therefore drift through the phases of these
cadences instead of landing on one phase each time.

## Cut classes

Evaluated on the machine state at a `BOUND` stop at tick t (after any drain the rule above requires), through
internal accessors:

- **class (a)**: an SP DMA descriptor in flight while the RSP runs: `machine->sp.active.valid`, `t <
  machine->sp.active.end_tick` and the RSP halt bit (`T64_RSP_STATUS_HALT` of `machine->rsp.sp_status`) clear.
- **class (b)**: the AI device active (`machine->ai.active`) with a second descriptor queued
  (`machine->ai.descriptor_count == 2`) or its sample event pending (an AI sample event in the scheduler queue
  carrying `machine->ai.event_token`). Strong form b2: `machine->ai.active` and `descriptor_count == 2`.
- **class (c)**: the MI AI pending bit set (`machine->mi_pending & T64_MI_INTERRUPT_AI`).

Required classes per ROM:

- Mixer ROM: every cut holds (a), (b) and (c) together; at least one cut holds b2 (descriptor count 2), which the
  exporter mutant below needs to be killed.
- Queue tracer ROM: every cut holds (a). The ROM never starts AI, so (b) and (c) are not required of it.

A run that offers no tick of a required class fails the test with `no cut offers class X` (X the missing class).
The control mode `require-class-b-qtrace` (not registered) demands (b) of the queue tracer ROM and must fail with
`no cut offers class b`: it proves the class assertion is live.

## Cut selection

The observation pass advances the ROM one tick at a time under the drain rule and records the ticks of each class
set:

- Queue tracer ROM: Q = ticks holding (a).
- Mixer ROM: M1 = ticks holding (a), (b) and (c); M2 = ticks holding (a), b2 and (c).

Cuts are the first, the middle (element `floor(n / 2)` of the ordered set of n ticks) and the last tick of each set
(Q for the queue tracer; M1 and M2 for the mixer, duplicates removed), so each ROM has at least three cuts. The
cut ticks are regression pins printed by the test. At each cut, in every run that stops there, the classes the ROM
requires are asserted again (on the source machine and, for import, on the imported machine): a cut that does not
hold its classes fails the test, so no case can pass without in-flight state.

## Cases (registered names `unit.core.state.v27-microcode.<case>`)

- `split-qtrace`, `split-qmix`: the observation pass, then every partition above; every compared value equals the
  whole run.
- `import-qtrace`, `import-qmix`: at every cut: advance a fresh machine to the cut (one request, the drain rule),
  assert the classes, export (buffer sized by the export call), import with flags 0 into a fresh machine of the same
  id, assert the import status OK, assert the classes on the imported machine, re-export and compare byte for byte
  with the blob, compare the digests at the cut, advance the imported machine to the end and compare every value
  with the whole run.
- `doctored-blob` (mixer ROM): at the first mixer cut in tick order whose active descriptor has at least two beats
  left (beat cursor + 16 at most the payload bytes; none such fails the case), export;
  locate the SP DMA beat cursor of the active descriptor (`machine->rsp.dma_beat_cursor`, the in-flight progress
  that completion and the moved bytes depend on on this profile) in the warm-device section by the unique
  big-endian triple (beat cursor, setup remaining, active DMA token) read from the machine, add 8 (one beat), and
  re-sign the section hashes, the declared digest and the trailer with the `resign_domain` helper pattern of
  `core/tests/test_state_v27.c` (domain `t64.state.si.27`). The undoctored blob re-signed the same way must equal
  the exported blob (so a refusal is the rule, not the signing). Required: the import is refused, or the imported
  machine completes with a final digest different from the whole run's. The end tick is not the doctored field:
  on the beat profile completion is driven by the cursor and the descriptor is zeroed at completion, so a changed
  end tick may converge without either outcome. Control mode `doctored-blob-undoctored` (not registered) runs the
  same case without the change and must fail.

## Negative controls and mutants (scripts/p10-mutants.py)

Both run only through the driver's throwaway worktree and only with load at most 8. The driver links the new test
binary `test_state_v27_microcode` and gives it `T64_QTRACE_ROM` and `T64_QMIX_ROM` from the main tree, each checked
against the SHA-256 of its manifest row before use.

| Row | Edit | Killing case | Why it kills |
|-----|------|--------------|--------------|
| `ver07-import-sp-active-omit` | `core/t64_state.c`: the importer reads the active SP DMA descriptor and does not store it | `import-qmix` | the imported machine has no active descriptor at the cut (class (a) fails on it), the re-export differs from the blob and the run diverges |
| `ver07-export-ai-queued-drop` | `core/t64_digest.c`: the AI descriptor loop stops after one descriptor | `import-qmix` | export and digest share one stream (research C7), so the digest of the whole run moves with it and split stays equal; only the import of a blob cut with two descriptors queued (a b2 cut) refuses or diverges |

Anchor uniqueness (plan 14-05 Task 1; counts over the tracked files at the invariants commit's parent):

- bare one-line texts of the research: `STATE_STORE(r, m->sp.active, descriptor);` occurs 1 time in
  `core/t64_state.c`; `for (logical = 0u; logical < ai->descriptor_count; logical++) {` occurs 1 time in
  `core/t64_digest.c`. Shorter bare forms are not unique: `STATE_STORE(r, m->sp.` occurs 2 times in
  `core/t64_state.c` and `for (logical = 0u; logical < ` occurs 3 times in `core/t64_digest.c` (the scratch anchor
  check reported both).
- anchors used, each extended with the neighboring line so that a later edit of either file cannot silently make
  them ambiguous, each occurring exactly 1 time: `  state_read_sp_descriptor(r, &descriptor);` followed by
  `  STATE_STORE(r, m->sp.active, descriptor);` (replacement: the read line alone), and
  `    hash_u32(sink, ai->sequence_exhausted ? 1u : 0u);` followed by
  `    for (logical = 0u; logical < ai->descriptor_count; logical++) {` (replacement: the same loop with the bound
  `logical < ai->descriptor_count && logical < 1u`).

## Limits

- VER-07 is proven at core level by the five `unit.core.state.v27-microcode` names. The runner import stays state 25
  only (`runner/t64_real.c` is not changed); a runner state 27 import is a new item (open item O-6).
- No state member and no state version is added. A needed member would be a blocker (decision 7), not a plan.
- SP DMA arbitration is software policy (`sp-dma-beat-priority-v1`), unqualified against hardware; the active-PC
  IMEM overwrite is excluded (`ACTIVE_IMEM_WRITE`).
- A difference found by a run is recorded as observed against expected and returned for fix plan 14-09; it is never
  patched inside plan 14-05, and no bound, budget or TIMEOUT is widened to reach equality.
