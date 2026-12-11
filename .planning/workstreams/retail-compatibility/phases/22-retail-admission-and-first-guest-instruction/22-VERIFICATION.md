---
phase: 22-retail-admission-and-first-guest-instruction
verified: 2026-12-11T05:39:44Z
status: human_needed
score: 7/8 must-haves verified
covered_files: [".gitignore", ".planning/workstreams/retail-compatibility/phases/22-retail-admission-and-first-guest-instruction/22-01-PLAN.md", ".planning/workstreams/retail-compatibility/phases/22-retail-admission-and-first-guest-instruction/22-01-SUMMARY.md", ".planning/workstreams/retail-compatibility/phases/22-retail-admission-and-first-guest-instruction/22-02-PLAN.md", ".planning/workstreams/retail-compatibility/phases/22-retail-admission-and-first-guest-instruction/22-02-SUMMARY.md", ".planning/workstreams/retail-compatibility/phases/22-retail-admission-and-first-guest-instruction/22-03-PLAN.md", ".planning/workstreams/retail-compatibility/phases/22-retail-admission-and-first-guest-instruction/22-03-SUMMARY.md", ".planning/workstreams/retail-compatibility/phases/22-retail-admission-and-first-guest-instruction/22-04-PLAN.md", ".planning/workstreams/retail-compatibility/phases/22-retail-admission-and-first-guest-instruction/22-04-SUMMARY.md", ".planning/workstreams/retail-compatibility/phases/22-retail-admission-and-first-guest-instruction/22-05-PLAN.md", ".planning/workstreams/retail-compatibility/phases/22-retail-admission-and-first-guest-instruction/22-05-SUMMARY.md", "core/CMakeLists.txt", "core/t64_internal.h", "core/t64_machine.c", "core/t64_prefix.h", "core/t64_retail_boot_pins.h", "core/t64_rom.c", "core/tests/test_profile_v27.c", "core/tests/test_retail_admission.c", "core/tests/test_retail_boot.c", "core/tests/test_retail_profile.c", "docs/spec/profile-membership-sites.txt", "scripts/build-retail-fixture.py", "scripts/check-retail-boot.sh", "scripts/check-test-inventory.sh", "scripts/list-membership-sites.py", "scripts/tests/test_retail_check.py", "scripts/tests/test_retail_probe.py", "tools/retail-probe/CMakeLists.txt", "tools/retail-probe/t64_retail_probe.c", "tools/retail-probe/t64_retail_probe_common.c", "tools/retail-probe/t64_retail_probe_common.h", "tools/retail-probe/test_retail_probe_format.c"]
covered_digest: "v4:sha256:be743a60d3d3662eaaa3b0811582363fa0b3c1e21fb7efafea13ad8183f99f5d"
behavior_unverified: 1
overrides_applied: 0
behavior_unverified_items:
  - truth: "An owner-held canonical retail .z64 whose IPL3 CRC matches the production CIC table is admitted through the public path and its first IPL3 instruction retires (admission ok, retired true)."
    test: "Run `T64_RETAIL_ROM=<owner ROM> sh scripts/check-retail-boot.sh` and read `.planning/local/retail/last.json`."
    expected: "One compact JSON line with \"admission\":\"ok\", \"cic\" set to one of 6101/6102/6103/6105/6106, \"entry_pc\":2747269184, \"retired\":true, \"stalled\":false, \"stop\":\"instruction\"; script exits 0 and prints retail-boot: PASS."
    why_human: "The retail ROM is owner-held and must not enter Git or CI. Automated tests prove the admission/entry/retirement mechanism only with an authored .z64 through the internal caller-table seam; the public production-table success path has no non-private input."
human_verification:
  - test: "With an owner-held canonical US retail .z64, run `T64_RETAIL_ROM=<path> sh scripts/check-retail-boot.sh`."
    expected: "Exit 0 and `retail-boot: PASS`; the ignored 0600 receipt at .planning/local/retail/last.json has \"admission\":\"ok\", a published CIC label, entry_pc 2747269184 (0xA4000040), a non-null first_pc/first_opcode/first_tick with first_tick 1, \"retired\":true and \"stalled\":false."
    why_human: "The real image is rights-bearing and private; it cannot be committed or exercised in CI, and the public-table success branch is otherwise unreachable from authored data."
---

# Phase 22: Retail admission and first guest instruction Verification Report

**Phase Goal:** Recognize and admit a canonical retail `.z64` under a new local-only profile and execute the first guest instruction of its IPL3.
**Verified:** 2026-12-11T05:39:44Z
**Status:** human_needed
**Re-verification:** No — initial verification

## Goal Achievement

### Observable Truths

| # | Truth | Status | Evidence |
| - | ----- | ------ | -------- |
| 1 | The retail id `ntsc-cart-4m-retail-local-v1` resolves to descriptor 15 / model 22 / state 27 with a stable, distinct canonical hash, and the four existing si-v3 descriptors plus `T64_SI_V3_FAMILY_COMMON_FIELDS` are unchanged. | ✓ VERIFIED | `core/t64_retail_boot_pins.h` defines the id; `core/t64_machine.c:1477` defines the additive descriptor on the separate `T64_SI_V3_RETAIL_FAMILY_COMMON_FIELDS`; `unit.core.retail-profile` (`case_identity`, `case_hash_distinct`) passes; `git diff e3cde46a -- core/t64_machine.c` shows no removal from the shared family macro or existing descriptors. |
| 2 | `t64_machine_create` accepts the canonical retail descriptor and refuses a forged descriptor 15 or altered retail policy fields with `T64_STATUS_INVALID_ARGUMENT`. | ✓ VERIFIED | `core/t64_machine.c:3328`/`:3357` gates; `unit.core.retail-profile` `case_create_refusals` (forged descriptor 15, altered `boot_status`, descriptor 14 carrying the retail id) passes. |
| 3 | `t64_has_si_v27_profile` is true for 14/22/27 and 15/22/27 only; state 28 stays false; descriptor-14-only capabilities stay false for descriptor 15; create allocates the same family storage. | ✓ VERIFIED | `core/t64_internal.h:1442`; `core/tests/test_profile_v27.c:69` row expects `si_v27`/`si_profile` true; `is_ai_family_profile` includes `is_retail_profile` (`core/t64_machine.c:1856`); `unit.core.profile.v27-*` and `unit.core.retail-profile` pass. |
| 4 | JPEG admission refuses wrong byte order, non-canonical length, non-`N` category, non-`E` destination, unknown CIC and overlapping storage with `T64_STATUS_INVALID_ROM` and no state change (machine digest, content digest, size, header, profile hash, allocator counts). | ✓ VERIFIED | `core/t64_rom.c:207` classifier; retail branch at `core/t64_machine.c:3674` runs before `t64_rom_candidate_prepare`; `unit.core.retail-admission` `case_classifier`, `case_canonical_lengths`, `case_refusal_matrix` pass. |
| 5 | The public admission path passes only the five-entry production CIC table; the authored fixture is refused publicly. | ✓ VERIFIED | `t64_machine_admit_rom` fetches `t64_rom_cic_production_table` (`core/t64_machine.c:3734`); table holds exactly 0x6170A4A1/6101, 0x90BB6CB5/6102, 0x0B050EE0/6103, 0x98BC2C86/6105, 0xACC8580A/6106; `unit.core.retail-admission` `case_production_table`, `case_seam_and_public_refusal` and `unit.core.retail-boot` `case_file_fixture` pass. |
| 6 | `prepare_retail_entry` copies `[0x40,0x1000)` to DMEM 0x40, sets entry PC 0xA4000040 and writes no boot-info block; the first retirement is the authored opcode at tick 1 under an instruction-count request of 1. | ✓ VERIFIED | `core/t64_machine.c:2746` and dispatch at `:2862`; `unit.core.retail-boot` `case_entry`/`case_file_fixture` assert CPU_ENTRY value 0xA4000040, DMEM window equality, first retirement tick 1/pc 0xA4000040/opcode 0x24080001, exactly one retirement; `case_stall` asserts a no-retirement unsupported stop is stalled. |
| 7 | The probe reads fd 0 only, emits one compact sanitized JSON line, classifies no-retirement as stalled; the check script uses `T64_RETAIL_ROM` only and writes an ignored 0600 receipt; no retail ROM, path, hash or raw log is tracked. | ✓ VERIFIED | `tools/retail-probe/t64_retail_probe.c` reads `STDIN_FILENO` only and accepts no path; formatter/decoder in `t64_retail_probe_common.c`; `scripts/check-retail-boot.sh`; `.gitignore` has `.planning/local/`; `unit.tool.retail-probe-format`, `harness.retail.probe`, `harness.retail.check` pass; manual run produced one line with `"admission":"invalid_rom"`, exit 1, and a 0600 receipt; PII/rights tree scans clean. |
| 8 | An owner-held canonical retail ROM matching the production CIC table is admitted through the public path and its first IPL3 instruction retires. | ⚠️ PRESENT_BEHAVIOR_UNVERIFIED | The mechanism is present and wired, but the public-table success path has no automated input (the authored fixture CRC is deliberately absent from the production table). Documented as manual-only in `22-VALIDATION.md`; see Human Verification. |

**Score:** 7/8 truths verified (1 present, behavior-unverified)

### Required Artifacts

| Artifact | Expected | Status | Details |
| -------- | -------- | ------ | ------- |
| `core/t64_retail_boot_pins.h` | retail id, boot route/status, ROM bounds, entry constants | ✓ VERIFIED | All constants present, including 4194304/67108864, 0xA4000040, 0xFC0, 1,000,000, 30,000. |
| `core/t64_machine.c` | descriptor 15, family macro, lookup, predicates, create gates, version lists, admission branch, `prepare_retail_entry` | ✓ VERIFIED | Confirmed at lines 1342, 1477, 1827-1856, 2487-2543, 2746, 2862, 3169, 3328-3359, 3674; 15u added to every v5-v14 serialization/validation group. |
| `core/t64_internal.h` | widened `t64_has_si_v27_profile`, CIC/classifier declarations | ✓ VERIFIED | Lines 272-290, 1442-1448, 2422-2434. |
| `core/t64_rom.c` | CRC-32, canonical lengths, five-row production table, classifier | ✓ VERIFIED | Lines 127, 145, 163, 207, 245; CRC known-answer 0xCBF43926 tested. |
| `core/tests/test_retail_profile.c` | identity, create gate, predicate, hash pin | ✓ VERIFIED | `unit.core.retail-profile` passes. |
| `core/tests/test_retail_admission.c` | CRC, classifier, public refusal, refusal matrix | ✓ VERIFIED | `unit.core.retail-admission` passes with an independent bit-by-bit CRC reference. |
| `core/tests/test_retail_boot.c` | DMEM copy, first (pc, opcode, tick), file fixture, stall/bounds | ✓ VERIFIED | `unit.core.retail-boot` passes; `T64_TEST_RETAIL_ROM_PATH` set in CMake. |
| `scripts/build-retail-fixture.py` | stdlib-only deterministic 4 MiB generator under `build/fixtures` | ✓ VERIFIED | Generated fixture is 4194304 bytes; refuses `/tmp/out.z64` with exit 2; no URL/network/pinned IPL3 references. |
| `tools/retail-probe/*` | fd-0 probe, shared decode/format, component test | ✓ VERIFIED | `t64-retail-probe` and `unit.tool.retail-probe-format` built and passing. |
| `scripts/check-retail-boot.sh` | env-only path, stdin pipe, ignored 0600 receipt | ✓ VERIFIED | Manual run exited 1 on the fixture, wrote mode `-rw-------` receipt with no path/slash; `harness.retail.check` passes. |
| `.gitignore` | `.planning/local/` ignored | ✓ VERIFIED | Line 6; `git check-ignore` confirms receipt and fixture are ignored. |

### Key Link Verification

| From | To | Via | Status | Details |
| ---- | -- | --- | ------ | ------- |
| `T64_RETAIL_PROFILE_ID` | `t64_profile_lookup` | id branch | ✓ WIRED | `core/t64_machine.c:3168`. |
| `is_retail_profile` | `t64_machine_create` gate | refusal before allocation | ✓ WIRED | `:3328`; tested. |
| `is_retail_profile` | `is_ai_family_profile` | create-time storage select | ✓ WIRED | `:1856`. |
| `t64_machine_admit_rom` | `t64_internal_admit_rom_with_cic_table` | production table | ✓ WIRED | `:3739-3742`. |
| retail admission | `prepare_retail_entry` | `reset_guest_state` | ✓ WIRED | `:2862-2863`. |
| `prepare_retail_entry` | DMEM 0x40 / PC 0xA4000040 | memcpy + boot record | ✓ WIRED | `:2746-2772`; tested. |
| `STDIN_FILENO` | probe classify/admit/run | bounded read | ✓ WIRED | `t64_retail_probe.c`; tested. |
| `T64_RETAIL_ROM` | shell stdin redirect → probe fd 0 | wrapper | ✓ WIRED | `scripts/check-retail-boot.sh:58`. |
| probe stdout | `.planning/local/retail/last.json` | ignored receipt | ✓ WIRED | `:53-58`; tested 0600 and ignored. |

### Data-Flow Trace (Level 4)

| Artifact | Data Variable | Source | Produces Real Data | Status |
| -------- | ------------- | ------ | ------------------ | ------ |
| Retail profile descriptor | `profile` | `t64_profile_lookup` → static descriptor | Yes | ✓ FLOWING |
| Admission classifier | `metadata`/class | real ROM bytes from caller | Yes | ✓ FLOWING |
| Boot entry | DMEM window | `machine->image_storage.data[0x40..0x1000)` | Yes | ✓ FLOWING |
| Probe trace JSON | `run` outcome | `t64_machine_trace_drain` CPU_ENTRY/CPU_RETIREMENT | Yes | ✓ FLOWING (authored image via internal seam; public success path pending human) |
| Receipt | JSON line | probe stdout redirect | Yes | ✓ FLOWING |

### Behavioral Spot-Checks

| Behavior | Command | Result | Status |
| -------- | ------- | ------ | ------ |
| Focused retail lane | `ctest --preset gate -R '^(unit\.core\.retail|unit\.tool\.retail|harness\.retail)'` | 6/6 passed after rebuilding `t64_core` and all retail targets from current sources | ✓ PASS |
| Probe refusal shape | `t64-retail-probe < build/fixtures/retail-synthetic.z64` | one line, `"admission":"invalid_rom"`, exit 1 | ✓ PASS |
| Empty input | probe with empty stdin | exit 2, no stdout | ✓ PASS (harness.retail.probe) |
| Oversize input | 64 MiB + 1 in-memory image | `"admission":"oversize"`, exit 1 | ✓ PASS (harness.retail.probe) |
| Wrapper unset env | `env -u T64_RETAIL_ROM sh scripts/check-retail-boot.sh` | usage message, exit 2 | ✓ PASS |
| Wrapper refused fixture | `T64_RETAIL_ROM=<fixture> sh scripts/check-retail-boot.sh` | `retail-boot: FAIL`, exit 1, 0600 ignored receipt | ✓ PASS |
| Fixture size/generator | `wc -c build/fixtures/retail-synthetic.z64`; generator to `/tmp` | 4194304 bytes; exit 2 outside build/fixtures | ✓ PASS |

### Probe Execution

No phase-declared `scripts/*/tests/probe-*.sh` exists; Step 7c is not applicable. The retail probe binary was executed directly in the spot-checks above.

### Requirements Coverage

| Requirement | Source Plan | Description | Status | Evidence |
| ----------- | ----------- | ----------- | ------ | -------- |
| BOOT-10 | 22-01, 22-02, 22-05 | Canonical big-endian retail `.z64` validated (size, header, CIC/boot variant, region) and admitted under a new local-only retail profile using its own IPL3 via an HLE boot path; no protected firmware distributed. | ✓ SATISFIED (public production-CIC success path pending human) | Profile, CRC/classifier, transactional refusal matrix, public five-entry table, wrapper and privacy scans all verified; `unit.core.retail-profile`, `unit.core.retail-admission`, `harness.retail.check`. |
| BOOT-11 | 22-03, 22-04, 22-05 | First guest instruction of the retail ROM's IPL3 executed and recorded (PC, opcode, guest tick) under a bounded run. | ✓ SATISFIED for the authored fixture; real-ROM run deferred to human | `unit.core.retail-boot`, `unit.tool.retail-probe-format`, `harness.retail.probe`; bounded 1,000,000 ticks / 30,000 ms pinned. |

Both requirement IDs from the ROADMAP are claimed by plan frontmatter and covered by tests. No orphaned phase-22 requirement IDs exist in `REQUIREMENTS.md`.

### Anti-Patterns Found

None. No `TBD`/`FIXME`/`XXX`/`TODO`/`HACK`/`PLACEHOLDER` markers in any file modified by this phase; no stub returns, hardcoded empty data, or placeholder components on the retail path.

### Human Verification Required

### 1. Owner-held retail ROM reaches the first IPL3 instruction

**Test:** With an owner-held canonical US retail `.z64`, run `T64_RETAIL_ROM=<path> sh scripts/check-retail-boot.sh`.
**Expected:** Exit 0 and `retail-boot: PASS`; the ignored 0600 receipt at `.planning/local/retail/last.json` contains `"admission":"ok"`, a published CIC label (6101/6102/6103/6105/6106), `"entry_pc":2747269184`, a non-null `first_pc`/`first_opcode` with `first_tick:1`, `"retired":true`, `"stalled":false`.
**Why human:** The ROM is rights-bearing and private and must not enter Git or CI. Automated tests prove the full admission/entry/retirement mechanism only with an authored image through the internal caller-table seam; the production-table success branch has no non-private input. This is the manual-only verification already recorded in `22-VALIDATION.md`.

### Gaps Summary

No code gaps found. Every automated must-have is present, wired, and passing (6/6 retail tests plus focused lane). The single open item is the phase's declared manual-only verification: the public admission success path and first-instruction retirement for an actual owner-held retail ROM have not been executed here. It is recorded as behavior-unverified and routed to human verification rather than silently passed.

---

_Verified: 2026-12-11T05:39:44Z_
_Verifier: Claude (gsd-verifier)_
