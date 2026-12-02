# Milestones

## v1.3 Real Microcode (Shipped: 2026-12-02)

**Phases completed:** 3 phases, 38 plans, 55 tasks

22 requirements satisfied. Audit status tech_debt (accepted). Planning completion, not a software release: no tag, no release channel (D6).

**Key accomplishments:**
- Pinned, unmodified libdragon RSP microcode (queue kernel, mixer, rdpq) built from named files at a fixed commit and driven by authored guests, on four additive si-v3 profile ids (descriptor 14, model 22, state 27), with ABI 1.1.
- Queue transport and tracer: 256 phase offsets judged against expectations committed before the guest; plan 13-17 fixed a guest coverage defect.
- Mixer to the audio interface: expected samples through AI raw capture, AI start interrupt policy, state 27 microcode round trip, and a first speed baseline (PERF-01).
- rdpq command stream through DPC to checked pixels (VID-08/09), and an RSP-assembled triangle compared with an independent model within a written tolerance (VID-10); plan 15-13 fixed the family triangle edge rule.
- Bounded claims and limits (VER-08), the cold macOS gate at 689 s of 750 s (GATE-05), carry-ins closed (CARRY-02), and the new ids no longer provisional.

---

## v1.2 Embeddable and Playable (Shipped: 2026-11-26)

**Phases completed:** 3 phases (10-12), 68 plans, 219 tasks. 14 requirements satisfied (GATE-01/02, VID-07, CORE-06, VER-06, RUN-07, VER-05, API-01..07); VID-04 stays deferred. Planning completion, not a software release: no tag, no release channel (D6).

**Key accomplishments:**

- Phase 10 closed every state-changing carry-in before the freeze: per-row oracle pins (one identity-only rebind), RDP depth under four new si-v2 ids with one state 26 / container v2 bump (shipped ids byte-identical, digest sweep 1599 lines, 0 differences), VG-01..05 pinned from hand-derived literals, a composite end-to-end guest through the supervised runner, and the macOS gate inside a 15-minute limit.
- Phase 11 delivered the public instance API (poison and in-call guards, `struct_size` handshakes, 47 status classes), an installed package and an independent installed consumer (relocation, collision, doctored-header and version controls, a host-shaped loop, generators, sanitizer and TSan lanes), then a bound freeze candidate (header, layout, symbol, undefined-symbol goldens and a machine-read record).
- Phase 12 added a pure-C host pump with an optional SDL3 shell, an authored 128x96 playable title run through the runner, the installed consumer and the pump (240 Hz and 3 Hz byte-equal), a written LibFuturo evaluation ("no adapter now") and the final ABI bind at 1.0 (package 1.0.0 as an ABI identity) in one coupled commit.
- Final Phase 12 qualification record `20261127T033336673294Z-40b7d2d9` (15 stages, SDL lane pass, 12 of 12 mutants killed); hosted pair green at the qualified head (gate-macos 559 s warm, gate-linux 286 s, 354 names); cold gate-macos 606 s of 900 s (F-142).

**Closeout:** audit `tech_debt` accepted under AUTONOMY (`milestones/v1.2-MILESTONE-AUDIT.md`). Known verification overrides: phase verifications of Phases 10 and 11 read `stale` (later phases changed their covered core files by design; integration was re-verified at the head by the milestone audit), judgment-tier prohibitions and the Phase 12 owner checklist are owner-attested non-blocking, 8 deferred-item notes acknowledged. Phase directories 10-12 stay in `.planning/phases/` because live gate scripts read their PIN-IMPACT records by path.

---

## v1.1 Observable Machine (Shipped: 2026-11-20)

**Phases completed:** 3 phases, 30 plans, 42 tasks

**Key accomplishments:**
- A CPU-authored RDP fill now travels through scheduled machine effects and the actual headless runner into an independently checked raw VI frame.
- Incremental DPC fetch, raster effects, counters, and FullSync fences now share one transport path across CPU MMIO and fetched RSP accesses on the composite profile.
- Fetched TMEM loads and copy-mode texture rectangles now produce bounded, independently checked RDRAM pixels.
- Descriptor-12 composite profile family with four validated ids, a digest sink seam that leaves all 17 legacy digests byte-identical, a v25 sectioned walker equal to the v24 stream once stripped, a closed event ledger with same-tick FIFO pins, and an isolated, derived refresh of the eight sealed AI/bus guard pins.
- Per-row tick cap and transcript pin, a bounded supervisor argv, six authored admit ROMs through the real supervised runner on all four new ids, a private no-clobber artifact publisher with the exact RLIMIT_FSIZE rule proven at its boundary byte, isolated gate and rights-scanner rows, a fail-closed qualifier stub with an exact upload allowlist, the case inventory checker and a claim skeleton. No behavior claim is made.
- A shared scheduler capacity rule with a profile-gated store budget, a modeled SI with a 64-byte PIF RAM, a total bounded joybus parser, a strictly-after input latch and digest section 10, proven end to end by an authored pad-poll ROM through the real supervised runner, with the reviewed-source guard refreshed in its own isolated commit. The collector, `ci.yml`, the hosted pair and the FH freeze are the decimal plan 09-03.1.
- The real Phase 9 qualifier (emit, scan, retained-run verify, native, hosted collection and final verifier), the combined upload contract widened by exactly one reviewed sibling, the exact-match CI landing for both jobs, one real hosted pair verified end to end through a native rehearsal on the first attempt, cross-platform controls built from its two committed records, and the `phase09-fh` freeze. Reaching a green hosted pair cost three candidate cycles because three Linux-only defects from earlier plans surfaced on the first hosted Linux build of the Phase 9 code.
- EEPROM 4 and 16 Kbit exact-length commands on joybus channel 4 with a stored busy deadline compared at the SI execute tick, an SRAM window with aligned word access and PI DMA, profile-only selection with three provisional refusal statuses, digest section 11, five authored ROMs whose transcripts equal an independent oracle through the real supervised runner, and the reviewed-source guard refreshed in its own isolated commit.
- A provisional core API that imports and exports exactly 512, 2,048 or 32,768 save bytes in RAW, SWAP16 or WORDREV32 under an exact nine-row refusal order with bit-identical refusal postconditions and an observer-only import generation, an authored SRAM roundtrip ROM, and runner flags that import through a verified descriptor and export through the no-clobber publisher only after a pass, with exported leaves limited to scanner-denied extensions.
- One authored matrix binary orders every in-scope device through the single tick-then-sequence scheduler under coincident, partition, interleave, resource-limit, MI-producer and Count-wrap schedules, five non-equivalent K5 mutants and two supplemental ones are killed at their named comparators out of tree while an equivalent control survives and a compile control is invalid, the quantum is shown bound through the profile digest, and state content is frozen at F1 with 58 section goldens and a 67-member audit, all with no production source change.
- One authored ROM, driven by an independently authored input script, is recorded through the real supervised runner into a private t64.replay whose ops equal independent literals, and the same file replays to every recorded checkpoint digest and the end digest with a match report; the parser and the report are closed and capped before allocation, replay is bound to profile, build, content and save_init with separate named refusals before any guest advance, and the submission tick is proven to matter, with no core source, qualifier, ci.yml, check script, gate, scanner or guard changed.
- A versioned 6.35 MB state container is exported by size query then copy-out from the canonical walker (planning pass plus emit pass, observer cursors outside the digest), confirmed field by field by two independent decoders, published as a private 0600 file by the real supervised runner under the raised file-size limit, and guarded by six mutants and an isolated reviewed-source row.
- A validate-then-apply state importer (closed handler table, 600-byte machine-owned scratch, one reader per section in two modes) round-trips an SI-read-in-flight state exactly, refuses 79 crafted hash-valid blobs each with its own closed reason while leaving the machine bit-identical, and reaches the runner through the verified-input path with the one-producer option matrix.
- Sixteen device boundaries round-trip and continue equal under partitions with reached assertions and perturbation controls, a mid-tick stop of the all-devices workload resumes to the uninterrupted run, 52 named structure-aware mutants and five reader-rule removals each reach their own refusal, a seeded sweep and campaign and fourteen hostile states leave only closed refusals or bounded advances, and a 72-row field-use audit with a seeded self-test gates every state member used as an index.

---

## v1.0 Verified Headless Core (Shipped: 2026-11-15)

Planning completion only. Six phases,73 source plans and48 assigned requirements complete. Verified
closeout with zero acknowledged overrides. **No software release or tag:**
release channel/versioning remains an owner decision.

- A single deterministic machine, transactional ROM admission and six-outcome
  runner with rights, privacy, provenance and determinism gates.
- A project-authored ROM boots through the pinned rights-cleared open IPL3,
  with exact reproducible authored artifacts compared across both hosted lanes.
- Scoped VR4300 CPU and fetched low-level RSP behavior, independent expected
  values, refusal/determinism controls and complete inherited test inventories.
- Separate cold RDRAM A/B and instruction-granular T1 profiles, with bounded
  machine claims and explicit hardware qualification limits.
- Source-complete local BASE classifications tied to original exact executable,
  context and classifier evidence. Classification does not mean every test passes.
- Verified milestone integration and archive continuity; cheap real-consumer
  positive checks and source-seal preflights recorded as required lessons.

[Audit](milestones/v1.0-MILESTONE-AUDIT.md),
[roadmap](milestones/v1.0-ROADMAP.md),
[requirements](milestones/v1.0-REQUIREMENTS.md),
[original phase records](milestones/v1.0-phases/),
[lessons](RETROSPECTIVE.md).

The25 requirements assigned to Phases7–11 remain open:24 pending and one partial. Existing physical,
protected-content/public external CI, oracle, copy and release stops remain
in force. One early private invocation retains a disclosed missing-executable
gap; later separately qualified evidence does not repair or relabel it.
