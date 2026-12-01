# Lens: breadth items for v1.3 (EXP-01, PERF-01, conditional conformance, carry-ins)

Date 2026-12-01. Read-only; nothing built or run. Labels: OBSERVED (repo read), SOURCE (external), INFERENCE, UNKNOWN.

## 1. Verdict
1. No separate breadth phase. Fold about 6-8 small plans into the microcode phases; keep phase capacity for microcode.
2. Move EXP-01 to v1.4. No known v1.3 consumer, and it is far larger than the earlier "cheap" estimate.
3. PERF-01 first: one script, no new CTest name. Recorded test costs suggest well below model real time, which bounds microcode test size.
4. Drop the conditional phase. Replace ACC-02 with a 2-plan item (published RSP vector check data). Move VID-04 to Out of Scope until D5.
5. Pin DEF-W1-01 and W-5 before any core edit. Close T1, T2, T5, T6 and draft VALIDATION files by disposition.
6. Hidden blocker: `harness.phase12-qualification` asserts the live record is ABI 1.0, so the first additive minor turns the gate red unless fixed first.

## 2. Premise checks
| Premise | Status | Evidence |
|---|---|---|
| Expansion Pak is cheap machine-side (v1.2 roadmap lens) | False | OBSERVED, section 3.2 |
| An additive profile is a quiet change | False | OBSERVED: `docs/spec/api.md` section 13 says additive profiles raise the ABI minor; `scripts/qualify-phase12.py` `freeze_binding` requires abi 1.0 / package 1.0.0; `scripts/tests/test_phase12_qualification.py` calls it on the real record (about lines 1086, 1209). Not run |
| Any `core/include` edit costs a minor (fan-out brief) | False for the facade | OBSERVED: api.md 2.4, only `t64_machine.h` is installed; `t64_facade.h` is outside the contract but is a build input (build id moves) |
| v1.3 carry list is complete | False | OBSERVED: T1 (Phase 9 origin, "deferred beyond v1.2") is counted in the Phase 12 G3 figure of 5 but absent from STATE.md deferred row and ROADMAP |
| No throughput has been measured | Confirmed | OBSERVED: v1.2-REQUIREMENTS "No throughput is measured (PERF-01 is later)" |
| ACC-02 is a ready fallback | Unproven as worded; one concrete narrow source exists | section 3.4 |
| v1.3 microcode needs 8 MiB | UNKNOWN, likely not | INFERENCE: libdragon targets the 4 MiB base console; confirm from the chosen ROM's link map and runtime allocations |

## 3. Findings and options

### 3.1 Carry-ins
G3 age: T1/T2/T5/T6 date from v1.1 (Phase 9). If still open at v1.3 close they are older than two milestones: close or move to Out of Scope now. DEF-W1-01, W-5, W-8, text and HR items date from v1.2 (not yet forced). VID-04 dates from v1.1: same forced choice.

| Item | Still real? (OBSERVED unless noted) | Cost / risk | Must be first? | Disposition |
|---|---|---|---|---|
| DEF-W1-01 | Yes per records: `core/t64_rdp_tmem.c:1218-1221`, `core/t64_rdp_raster.c:495`, `:556-557` match; five mutants survived all but the `repo.rsp-no-hle` seal (10-REVIEW W1-01). Survival not re-run | 1 plan, tests and mutant rows only. Put cases in unbound `core/tests/test_vg_gaps.c`; combiner/texture/blender/triangle test files are oracle-bound inputs | Yes: rdpq work is likely to edit these sealed bodies; derive literals from `docs/spec/rdp.md`, not from the code | Close |
| W-5 | Code intact (`core/t64_digest.c` about 840); no flip test found. INFERENCE: title final-digest pins and export hash checks probably already kill the mutant | 1 task: one mutant row; add a flip case only if it survives | Yes, before any digest-walker edit | Close |
| W-8 | Yes: `core/tests/test_api_surface.c` prints NOT EXERCISED at minor 0 | 1-2 plans (list below). Risk: red gate | Before the first additive change, same plan wave | Close if any profile is added; otherwise stays dormant with that trigger |
| `t64_facade.h` line 8 "0.x freeze candidate" | Yes | trivial; build id moves; the stale-text guard exempts this file | Ride the first core edit | Close |
| FREEZE-CANDIDATE.md "hosted pair ... next push" | Yes | prose only (check recomputes the block) | Ride the amendment | Close |
| api.md 2.3 names only minor and patch controls | Yes; `version-mismatch-major` exists in `tests/installed-consumer/controls.tsv` | trivial | Ride the amendment | Close |
| 12-REVIEW "nine host.pump names" | Yes: 8 `add_test` names registered | closed historical record | No | Do not edit; note as accepted |
| Three tests without COST (`runner.cpu-diagnostic` 19.8 s, `import-v26-hostile` 10.9 s, `runner.state-export` 10.3 s in local CTestCostData) | Yes | 1 task; CMake edits are build inputs | No; bundle | Close (G4 positive) |
| HR-01 pump latches HALT, comment omits it (`host/pump/t64h_pump.h:29`, `.c:335-339`) | Yes | comment only | No | Close in the bundle |
| HR-02 comparator does not require both scripts (`scripts/check-host-title.py` `judge`) | Yes | few lines plus one seeded case; the file is in Phase 12 TOOL_PATHS (check old-record verify) | No | Close in the bundle |
| W-3 no SECURITY.md for 11 and 12 | Yes | 1 plan; add files, move nothing | Early: microcode adds untrusted-input surface | Close with one combined pass over C API, package and host script reader, filed per phase |
| 11/12-VALIDATION `status: draft` | Yes | retro validation may add gate tests | No | Out of Scope: superseded by VERIFICATION |
| T1 split `unit.core.state.import` (181 s, largest test) | Yes | moves a pinned Phase 9 case inventory | No | Out of Scope; reopen only on a G4 breach |
| T2 replay driver duplication (`t64_replay_play` vs runner loop) | Yes | 1-2 plans; moves runner identity and Phase 9 binary closure | No | Out of Scope: no defect; copy is acceptable under house rules |
| T5 generic `host-error` for recorder caps | Yes (`docs/spec/replay.md` still says "a Phase 11 item": fix that text) | protocol and checker change | No | Out of Scope; trigger: a microcode replay hits a cap |
| T6 `T64_REAL_KEEP_WORKSET` (`runner/t64_supervisor.c:1140`) | Yes | gating broke two Phase 8 tests; file is in `qualify-audio.py` bound list. INFERENCE: low security effect (retains files only) | No | Out of Scope; one documentation line |
| W-1, W-2, W-6, W-7, S-05, I-05, stale `preflight-phase11-regexes.txt` rows, title VI polling | Bookkeeping or bound limits | none worth a plan | No | Accept or Out of Scope; G3 count then ends at 0-1 |

W-8 / first 1.1 roster: copy the 1.0 header into a committed compat directory with hash equal to `docs/abi/header.sha256` before bumping; build a consumer against it, run it on the 1.1 library; decouple the Phase 12 qualifier test (and check Phase 11's) from the live record, for example by reading the bound record from its commit; move `test_api_surface.c:24` (asserts minor 0), `version-mismatch-minor` (requests 1.1, becomes valid) and `-patch` 1.0.5, package version in `core/CMakeLists.txt`, api.md 2.x, header hash, amendment row. Alternative: argue a profile-only change needs no minor because no golden moves (the `repo.abi-freeze-record` check may allow it, but api.md section 13 says otherwise). Do not take that shortcut.

### 3.2 EXP-01 Expansion Pak
Touch list (OBSERVED):
- Registry: new id(s), validation that ties descriptor 13 to the four si-v2 ids, `T64_BASE_RAM_BYTES` used by every descriptor and by the authored-entry bound (`core/t64_machine.c` about 1831).
- RDRAM protocol: `T64_RDRAM_PROTOCOL_SLOT_COUNT 2` (2 MiB slots); 8 MiB needs 4. The digest (`t64_digest.c` about 167) and importer loop over the constant, so raising it naively changes every existing digest. Must become per-profile.
- Hard 4 MiB predicates: `t64_rdram.c:543` refuses RI_MODE reset otherwise; `t64_sp.c:21` and `t64_warm_devices.c:27` (warm-only); absent probe at 0x00400000 in `t64_bus.c`.
- Identity: new descriptor/model/state version (likely 27); version-membership sites (`docs/spec/profile-membership-sites.txt`, 90 lines; many version comparisons in `t64_machine.c` and `t64_internal.h`).
- State size (INFERENCE from `docs/spec/state-container.md`): stem 10.5 MB grows by 8 MiB (RAM 4, memory coverage 2, hidden depth 2) to about 18.9 MB. The 12 MiB derived bound becomes about 21-22 MiB; runner tests pass 16 MiB artifact maxima; core 64 MiB and runner 32 MiB ceilings hold. State tests hash twice the data under sanitizers (G4).
- Runner/consumer/seals: manifest rows, guest, digest sweep, `repo.rsp-no-hle` bodies.
- Public ABI: no struct change (`rdram_bytes`, `expansion_bytes` exist); decide their meaning. Costs the 1.1 roster above.

SOURCE facts:
- https://n64brew.dev/wiki/RDRAM (community wiki, current page): 4 MiB plus 4 MiB; IPL3 stores size at 0x80000318 (0x800003F0 for CIC 6105); `osGetMemSize` probes in 1 MiB steps from 0xA0300000; ninth bit is RDP/VI only; 2 MiB modules use even device ids.
- https://n64brew.dev/wiki/RDRAM_Interface: up to 8 MiB responds; unmapped reads zero in theory, hardware shows patterned nonzero words; accesses at 0x800000 and above set RI_ERROR Over. Do not model these without a requirement; never change 4 MiB id behavior.
- https://github.com/n64brew/libdragon/blob/98154dafd5ac50e74ee09a5de1035d24a53f54f0/boot/rdram.c and `ipl3.c`, `loader_compat.c` (read through a summarizing fetch): chip ids step by 2, absent chip detected by MODE readback, +2 MiB per chip; COMPAT writes the size to 0x80000318; loader places stage2 and stack relative to it. So the pinned guest boot code, not the emulator, writes the value; the model needs only correct register behavior.

Options: (A) keep in v1.3: about 9-12 plans, nearly a phase, orthogonal to microcode proof. (B) ride along if microcode needs a new profile family: saves one membership pass, but couples two causes of digest change and enlarges every microcode state test. (C, recommended) v1.4 beside commercial-shaped boot, which actually exercises size handoff per CIC. If v1.3 touches the RDRAM or digest code anyway, require only that new code reads slot count from the profile. Anti-patterns: flipping size on an existing id; a runtime "expansion" flag outside the profile hash; poking 0x80000318 from the host.

### 3.3 PERF-01, smallest honest design
- Existing signal (INFERENCE, rough): `host.pump.title-two-speeds` 3.1 s for 33.5 M ticks is about 10.8 M ticks/s, 0.17 of 62.5 M; `runner.title-two-run` about 0.12 (assuming two short runs). CTest cost under unknown parallel load, including startup and digests.
- Tool: `scripts/bench.py`, standard library, drives existing Release (`gate` preset, -O3) binaries. Not a CTest, not in gate or hosted CI.
- Workloads: title short (3,693,938 ticks), title long (13,078,313), composite (599,357); add the microcode guest when it exists.
- Output constant: final digest and completion tick must equal committed pins and the build id must match, else no number is written. Pins are runner/consumer-recorded: fit for constancy, not correctness evidence.
- Method: serial, one warm-up discarded, 7 runs, median and min/max; record load, OS/arch class, compiler, build id; no hostname or paths.
- Report separately: end-to-end process latency; throughput (ticks/s and instructions/s where the result record has them) and "model-time ratio" at 62.5 MHz. A short/long slope estimates fixed overhead (different content, so label it). Never call it real time: one tick is a model RSP cycle at CPU:RSP 1:1.
- Bottleneck: one OS sampling profile of the long run, top symbols saved. That alone decides whether PERF-02 is promoted.
- No thresholds, no code instrumentation. One plan; one re-run task at close.

### 3.4 Conditional conformance / ACC-02
| Candidate | Rights | Hardware provenance | Verdict |
|---|---|---|---|
| PeterLemon/N64 `RSPTest/CP2/*/*.asm` at 7085543e4a19d8c539fc9e0a4d2869e788b4ed4b: literal result, accumulator and flag check tables (VMULF read; 22 CP2 operation directories with asm) | Unlicense at repo root (read). Directories also hold `N64_BOOTCODE.BIN` and fonts of undocumented origin: copy numbers only; no ROM, binary or build | README: "I only test with a real N64 using a 64drive Cartridge". Repo-level attestation, no capture log | Use |
| thelemmy/nemu64-test at 9a8b9f7d94ee2f6f57d7feed70c98c22cdc30e6c and lemmy-64/n64-systemtest at 196f5421173220eb2f63a7a99c64795dc0ea0698 | MIT (read) | Source comments mention real hardware; READMEs give no capture provenance | Already the private lane. Public vectors would be "results derived" under D2 stop; do not route around via the deprecated predecessor |
| Dillonb/n64-tests | no licence detected | none read | Reject |
| parallel-rdp suites | D5 plus audit | emulator oracle, not hardware | VID-04 only |
| RDP/VI/AI hardware captures with clear rights | none found in two searches | | Say none |

Material claim improved: RSP vector semantics (what rspq, rdpq and mixer depend on) gain a third-party hardware-attested tier for the covered operations only. Which operations the chosen microcode uses and which are uncovered (VMACU/VMADH-class coverage not verified) must be listed. A native vector test before microcode runs is also the cheapest defect finder. No other ACC-02 item is concrete: drop the phase.

## 4. Recommendation: requirements, order, plans
| ID | Testable sentence | Tier |
|---|---|---|
| PERF-01 | A script reports latency, throughput and model-time ratio for named workloads only when digest and tick equal their pins, adds no gate name, and saves one profile. | local measurement |
| CARRY-01 | Each of the five perspective/major-edge floor mutants is killed by a behavioral test with expected values derived from the spec, with no core edit. | unit-tested |
| CARRY-02 | Removing the retained video packet payload from the digest walker is killed by a named test. | unit-tested |
| ACC-02 | A native test reproduces the transcribed CP2 check tables at the pinned commit for every transcribed operation, with per-file rights rows and a stated uncovered list; mismatches are recorded, not tuned away silently. | third-party hardware-attested published vectors |
| CARRY-03 (conditional) | A consumer compiled against the pinned 1.0 header creates and runs against the 1.1 library, and the gate holds no live ABI 1.0 assertion from a closed phase. | software interface |
| CARRY-04 | COST, HR-01, HR-02, stale text and one security pass are closed. | repo checks |
| CARRY-05 | T1, T2, T5, T6, draft VALIDATION, VID-04 and EXP-01 each have a recorded disposition and reopening trigger. | record only (no plan) |

Order: PERF-01 baseline, CARRY-01/02, ACC-02 (all before core edits), then microcode; CARRY-03 with the first profile registration; CARRY-04 text items ride existing core/ABI commits; PERF re-run at close.
Plans: PERF 1, CARRY-01/02 1-2, ACC-02 2, CARRY-03 1-2, CARRY-04 2; total 7-9, all inside the first and last microcode phases. If microcode fills 3 phases, cut in this order: draft security pass, ACC-02 second plan.

## 5. Risks, adversarial pass, cheap checks
- ACC-02 self-confirmation: repository author may have derived tables from the same documents as our VU reference; a pass is weak confirmation, a failure is signal. Never call it our hardware measurement. Kill criterion: if transcribed tables cannot be tied to the compare code unambiguously, drop.
- Fixing a vector mismatch edits sealed RSP bodies and may move digests: schedule before microcode pins exist.
- CARRY-01 tautology: expected values copied from current output. Require spec derivation and mutant kills.
- PERF: noisy laptop, loaded host, cherry-picked workload; idle polling in the title inflates throughput relative to microcode. Report each workload separately.
- Throughput risk: at about 0.15 of model rate, 1 guest second costs about 7 s native and far more under sanitizers. Microcode guests should be bounded in ticks before they enter the gate.
- Unattended stalls: ABI bump turning the Phase 12 harness red; a new manifest row or bound-test edit needing the orchestrator-only oracle rebind; rsp-no-hle seals; moved pins in closed qualifiers.
- My EXP-01 deferral fails if the chosen libdragon corpus allocates beyond 4 MiB, or if v1.4 then pays a second full membership pass.
- Cross-lens: the composite family caps ROMs at 0x00401000 bytes (4 MiB plus 4 KiB, `T64_VR4300_OPENIPL3_ROM_LIMIT`, OBSERVED); check the microcode ROM fits, including audio assets.
- Cheap falsifiers, in a scratch clone: (1) set minor to 1 with the record steps and run only the two qualifier tests; (2) re-apply the five floor mutants and the W-5 mutant; (3) hand-check one VMULF table against the VU reference; (4) five serial title-long timings; (5) link map of the candidate microcode ROM versus 4 MiB and the ROM cap.

## 6. Owner decisions (real stops only)
- D5 (local RDP oracle). Default: unanswered means no; VID-04 is Out of Scope for v1.3, no conditional phase. If granted later it needs its own audit, corpus and adapter; schedule after microcode.
- D2 (nemu64-derived public vectors). Default: unchanged, private only. ACC-02 does not need it.
- Not an owner stop: moving EXP-01 and removing the conditional phase are rolling-roadmap changes; record the rationale.

## 7. Unverified for planning
- Whether the five DEF-W1-01 mutants and the W-5 mutant survive on today's tree.
- That the Phase 12 harness fails on 1.1 (read from code only); whether Phase 11/09/10 harnesses also pin live facts a new profile or edit moves.
- Which existing binary prints tick and digest for exactly one workload run (candidate: `t64h_tests --case script`).
- Compare-code semantics and full operation coverage of the PeterLemon CP2 tables; whether copied numeric tables need a `fixtures/manifest.json` row or only a provenance record (a manifest row interacts with oracle pins).
- libdragon memory needs and ROM size for the chosen corpus; its per-file licences (other lens).
- Whether the pinned compat IPL3 binary behaves as the source summary says for four chips (matters only for EXP-01).
