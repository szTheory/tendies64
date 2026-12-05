# Phase 17: Exact ROM Boot and Bounded Result - Research

**Researched:** 2026-12-05  
**Domain:** Native C emulator boot profiles, exact ROM admission, supervised guest execution, and result contracts  
**Confidence:** HIGH for repository seams and locked scope; MEDIUM for end-to-end boot behavior because the exact candidate has not been replayed

<user_constraints>
## User Constraints (from CONTEXT.md)

### Locked Decisions

### Owner decisions carried forward
- Reuse the schema-conformant local candidate record at `fixtures/phase16/manifest.json`; keep `fixtures/manifest.json` and its oracle-request identity unchanged. The candidate and raw outputs stay in ignored local storage, outside hosted guest execution and distribution.
- Reuse the cleared libdragon SDK, toolchain, libraries, `n64.mk`, ROM builder, and Unlicense source-derived font-free IPL3 as a bootstrap. Replace dependencies gradually when a concrete capability justifies it. Add no dependency for this phase without a specific need and rights review.
- Keep the stock/default generated IPL3 and adapted font data excluded. Reuse the already built font-free candidate; its Phase 16 identity is 131,072 bytes with SHA-256 `bdc226f055984aa114868afef602196c946b10d66212796d67c8b13f8661c979`.

### Local candidate admission and custody
- Keep Phase 16 `manifest.json`, `run-binding.json`, first-attempt receipt, and raw result immutable. The Phase 16 manifest labels the profile `phase16-unassigned` and its binding has no `profile_id`; Phase 17 must add a separate sealed binding for the new profile instead of inferring one from that placeholder.
- Prefer a fixed-input, local-only generated exact fixture row derived from the approved phase-local manifest plus the new Phase 17 profile/boot/contract binding. Validate both source hashes, the exact ROM size and digest, and local-only rights before emission. Do not add a general runtime option that admits arbitrary manifest paths, hand-copy an unverified digest, or modify the root fixture registry.
- Keep the local generated row out of hosted candidate runs. Review the source and binding at exact identities before the one Phase 17 supervised retry.

### Guest boot and profile
- Add one new named NTSC/cartridge/4 MiB profile with exact profile, boot-policy, IPL3, and ROM identities. Preserve all existing profile IDs, hashes, policies, and behavior.
- Enter through a named prepared IPL3-entry state and execute the ROM's custom font-free IPL3. The host may use the ELF, map, and symbols as evidence, but the guest must find/load/decompress its embedded ELF and transfer to its entry point; do not host-load the ELF.
- Keep the distinct measured sizes and identities: 5,584-byte custom header input, 5,520-byte embedded IPL3 span/payload, 131,072-byte ROM, and packaged ELF. Existing open-IPL3 preparation copies 4,032 bytes into DMEM; do not replace that constant with 5,520. Model the candidate's actual ROM-backed boot ranges and transfers in a profile-specific path while leaving the existing recognizer and prepared states unchanged.
- The candidate starts at `0xa4000040`; its first word is `0x3044d236` (`ANDI a0,v0,0xd236`), already supported and covered. Do not add CPU or OS behavior before the supervised attempt reaches a specific refusal. If it refuses, change only behavior required by that reached operation and independently grounded in a primary source.
- Do not claim PIF/cold-console boot, hardware accuracy, or compatibility beyond this exact ROM, profile, build, and result.

### Result contract and controls
- Preserve `t64.result` version 2 and its existing meanings. Add a strict, separately versioned `t64.real-run` v1 envelope for the new guest path, separating guest progress, guest verdict, and runner/supervisor status. A pass requires the independent expected transcript and build-bound completion BREAK within 600,000 guest ticks; keep the 30,000 ms host watchdog independent.
- Require the exact candidate/profile path to show prepared-entry, custom IPL3 execution, ELF handoff, expected output, and completion. Exercise wrong-digest/changed-content, malformed, truncated, oversized, and wrong-profile refusals before guest progress; directly prove failed core admission leaves machine state unchanged. Keep output overflow, guest timeout, wall timeout, child failure, and malformed reports distinct and unable to produce a guest pass.
- Preserve the 29 registered profile identities and their baseline. Phase 18 owns the final repeat and fresh changed-path ASan/UBSan qualification; Phase 17 must still check that its profile changes did not alter older identities.

### Decided autonomously
- [Local admission] Q: "How should the approved phase-local identity reach the existing exact-fixture table?" → Selected: "Generate a local-only exact row from fixed manifest and Phase 17 binding inputs." — The single-candidate row is easy to remove before release, while keeping the public root registry and runtime path closed.
- [Result reporting] Q: "How should the new progress/guest/host fields fit without changing result-v2?" → Selected: "Use a strict `t64.real-run` v1 envelope and leave the `t64.result` v2 parser and meanings unchanged." — This new local contract can be revised before any release; existing v2 consumers remain stable.
- [First attempt] Q: "When should the Phase 17 candidate be retried?" → Selected: "After exact source, profile, boot, rights, and review gates pass, make one bounded supervised retry and let its first reached refusal determine any core change." — This reuses the retained ROM and avoids speculative CPU/OS edits.

### the agent's Discretion
- Choose the exact new profile ID and policy strings from existing naming and canonical-hash patterns; state what behavior each string names.
- Choose the smallest build-time generator seam and test partition that bind the fixed local manifest and Phase 17 record without a new runtime dependency.
- Keep each implementation/review wave within the milestone plan limits and retain all original evidence.

### Deferred Ideas (OUT OF SCOPE)
Keep arbitrary ROM/ELF loading, public or hosted candidate execution, external diagnostic ROMs, stock/default IPL3 or font adaptation, PIF cold boot, physical-console tests, oracle work, broad CPU/OS compatibility, extra profiles, and D8 private commercial-ROM work outside this phase or behind their existing gates.
</user_constraints>

<phase_requirements>
## Phase Requirements

| ID | Description | Research Support |
|----|-------------|------------------|
| BOOT-05 | “The production runner admits only the exact canonical ROM fixture under one additive named profile and executes its production IPL3/embedded-ELF path from a named prepared IPL3-entry state; it does not host-load the ELF or claim PIF/cold-console boot.” [VERIFIED: `.planning/REQUIREMENTS.md:17`] | Build-time local fixture generation, additive profile, profile-specific preparation/admission, and observed guest milestones; see boot/profile seams below. |
| RUN-08 | “Wrong, malformed, oversized, or wrong-profile content is refused before guest progress and leaves machine state unchanged.” [VERIFIED: `.planning/REQUIREMENTS.md:18`] | Supervisor identity checks precede child/input work; core admission has a state-hash/allocator refusal test pattern. |
| RUN-09 | “The supervised run has a guest-tick bound and a versioned guest-result contract requiring independently expected output plus an explicit terminal completion event; guest progress, guest verdict, and host/runner failures remain separate outcomes.” [VERIFIED: `.planning/REQUIREMENTS.md:19`] | Existing fixture tick caps and closed result-v2 checker are reusable; add the separate v1 envelope and controls. |
| CORE-08 | “Any CPU or OS behavior added for the guest is justified by its first observed refusal and is isolated to a new profile where behavior differs; shipped profile behavior remains unchanged.” [VERIFIED: `.planning/REQUIREMENTS.md:20`] | Current profile predicates and admission recognizers are explicit; defer semantic additions until the single reviewed attempt reaches a concrete refusal. |
</phase_requirements>

## Summary

The Phase 16 artifact is already registered in a phase-local manifest but intentionally has no runtime profile. The exact ROM is 131,072 bytes and its manifest contains SHA-256 `bdc226f055984aa114868afef602196c946b10d66212796d67c8b13f8661c979`; its profile field is the literal `phase16-unassigned`. [VERIFIED: `fixtures/phase16/manifest.json:26-34`; exact values: `"sha256": "bdc226f055984aa114868afef602196c946b10d66212796d67c8b13f8661c979"`, `"size": 131072`, `"profile": "phase16-unassigned"`, `"distribution": ["local-only"]`.] The preserved first attempt refused at the supervisor's exact size+SHA fixture lookup before input snapshot or child launch, with zero guest ticks and instructions; it is admission evidence only, not guest evidence. [VERIFIED: `docs/evidence/phase16-first-run.md:19-23`; code order: `runner/t64_supervisor.c:1868-1905`.] Therefore planning must first add a closed, local build-time path from the phase-local manifest and new sealed binding to an exact compiled fixture row, then an additive core profile that recognizes this ROM's distinct boot layout.

The existing open-IPL3 code is a different boot path: it validates a pinned payload and copies exactly 4,032 bytes (`UINT32_C(0x0fc0)`) from ROM offset `UINT32_C(0x40)` into DMEM. The candidate's bound custom header input is 5,584 bytes with a 5,520-byte IPL3 payload span, split into explicitly hashed boot ranges. Do not widen or reinterpret the old recognizer or copy the entire candidate payload into DMEM. [VERIFIED: `core/t64_machine.c:1943-2004,2370-2391`, exact source: `t64_sha256_update(&context, bytes + UINT32_C(0x40), UINT32_C(0x0fc0));` and `machine->boot.payload_length = UINT32_C(0xfc0);`; `fixtures/phase16/run-binding.json:9-46`, exact values: `"bytes": 5584`, `"bytes": 5520`, `"offset": 0`, `"offset": 4088`, `"offset": 4096`, `"offset": 4160`.]

**Primary recommendation:** Keep the root registry, v2 result contract, and existing profiles unchanged; add the local-only generated exact row, a profile-specific ROM/boot path, and a separate strict `t64.real-run` v1 envelope. Gate the one supervised candidate retry on a committed independent pre-use review, then let its first refusal determine whether any narrowly scoped CPU/OS behavior is needed. [VERIFIED: `.planning/phases/17-exact-rom-boot-and-bounded-result/17-CONTEXT.md:22-41`.]

## Architectural Responsibility Map

| Capability | Primary Tier | Secondary Tier | Rationale |
|------------|-------------|----------------|-----------|
| Fixed manifest/binding validation and local row generation | Build/evidence tooling | Host runner | This creates a closed build input; runtime must consume only the emitted exact identity, not user-supplied manifest paths. [VERIFIED: `17-CONTEXT.md:22-24`.] |
| ROM identity and bounded file/supervisor lifecycle | Host supervisor | — | Existing supervisor hashes a regular file and looks up an exact size+digest before snapshotting input and launching a child. [VERIFIED: `runner/t64_supervisor.c:1519-1559,1868-1905`.] |
| Profile, ROM admission, deterministic guest progress, PI transfers | Canonical machine core | — | This behavior must be deterministic and profile-owned; host clocks and file custody stay outside the machine. [VERIFIED: `AGENTS.md:24-30`; `core/t64_machine.c:3291-3344`.] |
| Guest-vs-host result composition and wall watchdog | Supervisor/result checker | Guest runner | Guest tick/progress and host lifecycle are separate inputs; v2 currently reports both guest and harness outcomes in one contract. Add the outer v1 boundary without changing v2. [VERIFIED: `17-CONTEXT.md:33-35`; `runner/t64_result_check.c:81-99,957-1003`.] |

## Standard Stack

### Core

| Library/tool | Version | Purpose | Why standard |
|--------------|---------|---------|--------------|
| C | C17 | Machine/profile and supervisor implementation | Project build requires C17 with extensions disabled: `"set(CMAKE_C_STANDARD 17)"`, `"set(CMAKE_C_STANDARD_REQUIRED ON)"`, `"set(CMAKE_C_EXTENSIONS OFF)"`. [VERIFIED: `CMakeLists.txt:1-6`.] |
| CMake / CTest | Minimum 3.25; observed 4.4.3 | Native build and existing test orchestration | CMake declares minimum `3.25`; local version probe found CMake and CTest `4.4.3`. [VERIFIED: `CMakeLists.txt:1`; environment probe 2026-12-05.] |
| Project JSON and SHA-256 helpers | In-repo | Parse manifests/results and pin exact inputs | Reuse current helpers; no external library is needed for this phase. [VERIFIED: `runner/t64_result_check.c:957-1003`; `runner/t64_supervisor.c:1519-1559`; CONTEXT line quote: “Reuse existing JSON, build, test, and result-checking code before considering a new dependency.”] |
| CTest | In-repo | Unit, control, result, and accepted-consumer checks | Existing named tests cover boot entry, profiles, real controls, integration and result-v2. [VERIFIED: `core/CMakeLists.txt:765-777,989-994`; `runner/CMakeLists.txt:681-714,1238-1256,1303-1311`.] |

### Supporting

| Tool | Observed version/state | Use |
|------|------------------------|-----|
| Ninja | 1.13.2 | Existing local build generator; available in this environment. [VERIFIED: environment probe 2026-12-05.] |
| Apple Clang | 21.0.0 | Native C compiler available locally. [VERIFIED: environment probe 2026-12-05.] |
| Python | 3.15.2 | Existing project scripts/manifest tooling where required. [VERIFIED: environment probe 2026-12-05.] |
| `act`, Docker | Available on PATH | Local reproduction of Linux CI jobs when CI is run, as required by project policy. [VERIFIED: environment probe 2026-12-05; `AGENTS.md:65-68`.] |

**Installation:** None. Reuse the existing toolchain and in-repo code; CONTEXT explicitly says, “Add no dependency for this phase without a specific need and rights review.” [VERIFIED: `17-CONTEXT.md:17-19`.]

## Package Legitimacy Audit

No external packages are proposed or installed for this phase, so the package legitimacy gate does not apply. The implementation should reuse the pinned SDK/toolchain and project-owned JSON/hash helpers already in scope. [VERIFIED: `17-CONTEXT.md:17-19`; `.planning/REQUIREMENTS.md:12-13`.]

## Architecture Patterns

### System Architecture Diagram

```mermaid
flowchart LR
  M[Phase-local manifest] --> G[Fixed-input local row generator]
  B[Sealed Phase 17 binding] --> G
  G --> R[Local-only exact fixture row]
  ROM[Local candidate ROM] --> S[Supervisor: bounded regular-file hash]
  R --> S
  S -->|exact identity accepted| C[Child runner]
  S -->|unknown/malformed/oversized| H[Host refusal; no guest progress]
  C --> P[New named 4 MiB profile admission]
  P --> E[Prepared IPL3-entry state]
  E --> I[Guest executes custom font-free IPL3]
  I --> D[Guest PI reads profile-bound ROM ranges]
  D --> L[Embedded ELF search/load/decompression]
  L --> X[Guest entry, expected output, completion BREAK]
  X --> V[Guest verdict]
  C --> W[Independent host watchdog/status]
  V --> O[Strict t64.real-run v1 envelope]
  W --> O
  O --> Q[Result checker; reject inconsistent pass]
```

The architecture is a recommendation derived from the locked boundary: candidate bytes are local-only; the new row comes from fixed source records; the guest, not the host, performs its ELF load; and guest ticks remain distinct from the host watchdog. [VERIFIED: `17-CONTEXT.md:17-35`.] The pinned upstream libdragon boot README describes standard IPL3 as searching for a 256-byte-aligned ELF, loading `PT_LOAD` segments into RDRAM, invoking an ELF-stored decompressor when configured, and calling the entrypoint. This is source-level libdragon behavior, not evidence that the candidate has run or that Tendies64 models cold boot or hardware faithfully. [CITED: [pinned libdragon IPL3 README](https://raw.githubusercontent.com/n64brew/libdragon/98154dafd5ac50e74ee09a5de1035d24a53f54f0/boot/README.md), lines 2-12, 95-111.]

### Recommended Project Structure

Keep the new generator, phase-local binding, result envelope code/checker, and tests in the existing `fixtures/`, `runner/`, `core/`, and `runner/tests/` seams. Emit generated local-only compile input under ignored build storage; do not create a second committed manifest registry or change `fixtures/manifest.json`. [VERIFIED: `17-CONTEXT.md:17-24,65-69`; `runner/t64_real_fixture.c:10-18` shows the current compiled table.] Exact filenames and profile policy strings are discretionary and should follow current naming/hash conventions, not be copied from the old profile. [VERIFIED: `17-CONTEXT.md:43-46`; `core/t64_machine.c:115-165,167-217`.]

### Pattern 1: Build-time exact fixture binding

**What:** Validate the approved phase-local manifest and new sealed Phase 17 binding, then derive the local fixture row from their verified values. Build the candidate-enabled local runner from that generated row. Keep the generator inputs fixed and keep arbitrary manifest paths out of the runtime CLI. [VERIFIED: `17-CONTEXT.md:22-24`.] The schema values are verbatim: `"schema": "t64.manifest"`, `"schema_version": 1`, `"entries": [`; the candidate identity and local rights are `"sha256": "bdc226f055984aa114868afef602196c946b10d66212796d67c8b13f8661c979"`, `"size": 131072`, `"binary_rights": "cleared"`, `"distribution": ["local-only"]`. [VERIFIED: `fixtures/phase16/manifest.json:1-34`.] Preserve the Phase 16 binding's null profile rather than inferring a runtime identity: `"profile_id": null`. [VERIFIED: `fixtures/phase16/run-binding.json:255-266`.]

**When to use:** Before any local candidate admission and as a prerequisite to the independent pre-use review. Do not use this row for hosted candidate execution. [VERIFIED: `17-CONTEXT.md:22-24`.] 

**Existing consumer example:** The current supervisor calls the exact-path identity resolver and refuses an unknown row before it snapshots the input. [VERIFIED: `runner/t64_supervisor.c:1868-1905`; exact source expression: `fixture_known = real_fixture_identify_path(args->fixture, &fixture_identity, &fixture_missing);` and refusal branch `if (fixture_known != 1 || fixture_identity == NULL)`.]

### Pattern 2: Additive profile and actual ROM-backed boot ranges

**What:** Add one immutable descriptor and explicit membership/recognition/preparation branches for the candidate; leave old profile descriptors, profile hashes, and old boot copies as-is. The old payload matcher hashes `bytes + 0x40` for `0x0fc0` bytes, and old warm/VR4300 prepare copy the same length to DMEM. [VERIFIED: `core/t64_machine.c:1957-2004,2370-2391,2411-2440`; quoted values: `UINT32_C(0x0fc0)`, `.profile_id = "ntsc-cart-4m-openipl3-warm-v1"`, `.profile_id = "ntsc-cart-4m-openipl3-vr4300-v1"`.] The candidate binding separately records a 5,584-byte header input and 5,520-byte payload at offset 64, with exact ranges at ROM offsets 0, 4088, 4096, and 4160. [VERIFIED: `fixtures/phase16/run-binding.json:9-46`; verbatim values: `"bytes": 5584`, `"bytes": 5520`, `"offset": 4088`, `"offset": 4096`, `"offset": 4160`.]

The local source-derived loader comments place stage 2 in high RDRAM; its code searches cartridge space starting at `0x10001000`, fetches ELF program headers and segments with PI DMA, invokes ELF-contained decompression, and transfers to the guest entry. [VERIFIED: ignored bound source `build/phase16/intake/sdk-fontfree/boot/loader.c:10-25,132-172,177-230,260-304`; source identity is recorded at `fixtures/phase16/run-binding.json:45-46` as `"loader_path": "build/phase16/intake/sdk-fontfree/boot/loader.c"` and SHA-256 `9bbb77bf6d978a13c3f0b169968e259ae87b478c350bbd854f0275c5286c0552`. Recheck that exact source identity in the committed review because the path is ignored build storage.]

**When to use:** Keep the guest execution and PI-visible cartridge reads within the new profile. First prove the prepared entry and first already-supported instruction. Only implement a further CPU/OS/device operation after the one reviewed candidate run reaches it. [VERIFIED: `17-CONTEXT.md:28-31`; `core/tests/test_boot_entry.c:451-459` quotes `0x3044d236` and says it is `ANDI a0,v0,0xd236`; `core/tests/test_cpu_integer.c:321-323,372-373` covers ANDI and its zero-extended immediate.]

### Pattern 3: Separate guest record and supervisor envelope

**What:** Preserve the current canonical `t64.result` version 2 producer/checker and add a closed, separately versioned `t64.real-run` v1 outer contract for this path. Keep guest observations/verdict, process/supervisor status, and independent wall timeout explicit; a guest `pass` cannot override a nonzero child exit, invalid report, or host timeout. Current result-v2 has exact schema/version checks, closed enum vocabularies, and milestone/order consistency checks; current pass validation binds fixture, output, instruction retirement and completion PC. [VERIFIED: `runner/t64_real_result.c:56-124`; `runner/t64_result_check.c:81-99,957-1003,1111-1125,1208-1238`; context choice: `17-CONTEXT.md:33-35`.] The precise v1 field layout is not in existing code and is a planning design detail. [ASSUMED]

**When to use:** For new candidate-path reports and controls only; continue to accept/reject v2 exactly as before. [VERIFIED: `17-CONTEXT.md:33-40`; `runner/CMakeLists.txt:1303-1311`.]

### Anti-Patterns to Avoid

- **Widening the old recognizer:** It pins a different payload identity and 4,032-byte load path. Add a distinct predicate rather than broadening the legacy profile. [VERIFIED: `core/t64_machine.c:1943-2004,2370-2440`.]
- **Host-loading ELF or treating map/symbol files as runtime input:** Host artifacts are evidence only; the guest must perform the bound loader path. [VERIFIED: `17-CONTEXT.md:28-29`; pinned README URL above.]
- **Hand-copying a candidate row or accepting arbitrary runtime manifest paths:** Derive it from fixed validated records, preserving the root manifest and oracle identity. [VERIFIED: `17-CONTEXT.md:17,22-24`.]
- **Mixing guest failure with host failure in v2:** Keep v2 stable and test the outer envelope for contradictory, malformed, truncated, oversized, or inconsistent records. [VERIFIED: `runner/t64_result_check.c:81-99,984-1003`; `17-CONTEXT.md:33-35`.]
- **Adding speculative CPU/OS behavior:** Defer until the reviewed exact retry reaches a specific refusal. [VERIFIED: `17-CONTEXT.md:30,41`.]

## Don't Hand-Roll

| Problem | Don't build | Use instead | Why |
|---------|-------------|-------------|-----|
| JSON parsing/result validation | A new parser or permissive ad hoc checks | Existing project JSON utilities, closed key/enum checks, and manifest checker | Existing result validation already checks exact schema/version and unknown keys. [VERIFIED: `runner/t64_result_check.c:957-1003`; manifest checker receipt `fixtures/phase16/run-binding.json:239-243`.] |
| Content identity | A new hash implementation or runtime manifest override | Existing SHA-256 code, exact fixture lookup and a fixed-input generator | The supervisor streams a bounded regular file through SHA-256 before table lookup. [VERIFIED: `runner/t64_supervisor.c:1519-1559`; `runner/t64_real_fixture.c:183-195`.] |
| Boot/font assets | Adapt stock generated IPL3 or its restricted font | Reuse the already cleared custom font-free candidate; author any future needed font | The local manifest says stock/default IPL3 and restricted font are excluded. [VERIFIED: `fixtures/phase16/manifest.json:35-42`.] |
| Generic guest boot support | General ROM/ELF loader | One exact profile-specific route | Arbitrary ROM/ELF loading and broad CPU/OS compatibility are deferred. [VERIFIED: `17-CONTEXT.md:84-88`.] |

**Key insight:** The hard work is the exact agreement among bytes, profile policy, boot ranges, local rights, and observed milestones. A hash establishes artifact identity but does not grant rights; the existing project constraint says “A hash proves identity, not rights.” [VERIFIED: `AGENTS.md:35-38`.]

## Common Pitfalls

### Pitfall 1: Treating total IPL3 span as a DMEM copy length

**What goes wrong:** A 5,520-byte IPL3 span is copied into the old 4,032-byte DMEM path or treated as one contiguous stage.  
**Why it happens:** Existing warm and VR4300 profiles intentionally recognize a pinned 4,032-byte flat payload; candidate metadata separates multiple ranges.  
**How to avoid:** Add candidate-specific ranges and model where each stage executes/loads; keep the existing copy and recognition unchanged. [VERIFIED: `core/t64_machine.c:1957-2004,2370-2440`; `fixtures/phase16/run-binding.json:9-46`.]  
**Warning signs:** A new memcpy uses the entire bound span, or profile checks reuse the legacy `openipl3_asset_matches` result without candidate-specific range checks.

### Pitfall 2: Mistaking the first refusal for a boot result

**What goes wrong:** The previous supervisor refusal is reported as guest fail/pass or used to infer unsupported CPU behavior.  
**Why it happens:** The old static table lookup happens before input snapshot or child launch. [VERIFIED: `runner/t64_supervisor.c:1868-1905`; `docs/evidence/phase16-first-run.md:19-23`.]  
**How to avoid:** Preserve the original record, add the reviewed local row, and only then perform the one authorized retry.  
**Warning signs:** Nonzero guest tick or a purported loader milestone is attributed to the Phase 16 attempt.

### Pitfall 3: Passing on partial output or a host-side success

**What goes wrong:** Partial transcript, output overflow, malformed child report, or wall timeout is classified as guest pass.  
**Why it happens:** The old v2 vocabulary contains both guest and harness outcomes; its accepted completion path has strict milestones and output pins. [VERIFIED: `runner/t64_result_check.c:81-99,1208-1238`.]  
**How to avoid:** Make the outer v1 parser closed and require independently pinned output plus the exact build-bound terminal BREAK, within the guest tick cap, while separately checking host exit/watchdog status. [VERIFIED: `17-CONTEXT.md:33-35`; `fixtures/phase16/run-binding.json:166-183,215-226`.]  
**Warning signs:** Tests mutate only guest fields but never inject child exit, watchdog, truncated JSON, or over-limit output cases.

### Pitfall 4: Treating exact hash as rights evidence

**What goes wrong:** The local row is treated as publishable or hosted-eligible because bytes match.  
**Why it happens:** Identity and licensing are separate properties.  
**How to avoid:** Bind rights/custody and local-only status into generator input validation and review; retain the project rights stop. [VERIFIED: `AGENTS.md:35-38`; `fixtures/phase16/manifest.json:29-42`; `17-CONTEXT.md:22-24`.]  
**Warning signs:** Generated row lacks a trace to the rights record, or appears in hosted candidate jobs.

## Code Examples

### Exact fixture lookup before guest launch

The current supervisor uses this ordering; extend the fixture source at build time while retaining the refusal branch. [VERIFIED: `runner/t64_supervisor.c:1868-1887`.] The identifiers and refusal strings below are quoted verbatim from that source.

```c
fixture_known = real_fixture_identify_path(args->fixture,
                                           &fixture_identity,
                                           &fixture_missing);
if (fixture_known != 1 || fixture_identity == NULL) {
  /* Preserve the current prelaunch missing/refused classification. */
  goto cleanup;
}
```

### Preserve legacy payload size and hash path

The old path must remain separate. Its exact matcher expression is `t64_sha256_update(&context, bytes + UINT32_C(0x40), UINT32_C(0x0fc0));`; its prepare routine sets `.payload_length` from `UINT32_C(0xfc0)`. [VERIFIED: `core/t64_machine.c:1981-1984,2373-2391`.] Candidate-specific source ranges should be validated in its new profile branch rather than changing this constant.

## State of the Art

| Existing approach | Phase 17 approach | Reason |
|-------------------|------------------|--------|
| A committed compiled fixture table is the only exact real-fixture registry. [VERIFIED: `runner/t64_real_fixture.c:10-18`.] | Add a local build-only generated exact row from fixed manifest and sealed binding inputs. [VERIFIED: `17-CONTEXT.md:22-24`.] | Keeps the root fixture/oracle identity pinned while enabling the one local artifact. |
| `t64.result` v2 reports the current real-run result. [VERIFIED: `runner/t64_real_result.c:116-124`.] | Preserve v2; wrap the new candidate path in a separate strict v1 envelope. [VERIFIED: `17-CONTEXT.md:33-40`.] | Lets new guest/host separation evolve without rewriting existing result meanings. |

**Deprecated/outdated:** None proposed. This is an additive profile/result path, not a library modernization phase. [VERIFIED: `17-CONTEXT.md:26-35`.]

## Assumptions Log

| # | Claim | Section | Risk if wrong |
|---|-------|---------|---------------|
| A1 | The outer v1 envelope should embed or faithfully reference the unchanged v2 guest record while separately binding child/supervisor status. | Pattern 3 | If the new result shape duplicates authority or changes v2 interpretation, consumers may disagree about whether the guest passed. |
| A2 | The candidate-local CMake target can link an emitted generated fixture source without widening the normal hosted test/runtime path. | Architecture | Build wiring may require a different isolated target seam; it must still keep the row out of hosted candidate execution. |

## Open Questions

1. **What is the smallest isolated local build target for the generated row?**
   - What we know: The existing fixture table is a compiled static array and runtime paths have no manifest input. [VERIFIED: `runner/t64_real_fixture.c:10-18,183-217`; `runner/t64_supervisor.c:1519-1559`.]
   - What's unclear: Which CMake target should compile the generated row while default/hosted targets remain unchanged.
   - Recommendation: Have the planner choose a build-only target/source seam and add a control proving default targets do not contain the local row. This is discretionary, not a user blocker. [VERIFIED: `17-CONTEXT.md:43-46`.]
2. **What precise field layout should `t64.real-run` v1 use?**
   - What we know: It must be strict and separate guest progress, guest verdict, and runner/supervisor status while leaving v2 unchanged. [VERIFIED: `17-CONTEXT.md:33-40`.]
   - What's unclear: The existing code has no v1 envelope schema.
   - Recommendation: Keep one canonical source for each fact; make host timeout/exit/report validity impossible to confuse with the inner guest verdict. Lock shape in the plan before implementation. [ASSUMED]

## Environment Availability

| Dependency | Required by | Available | Version/state | Fallback |
|------------|-------------|-----------|---------------|----------|
| CMake / CTest | Native build and verification | Yes | 4.4.3 | — |
| Ninja | Native build | Yes | 1.13.2 | CMake generator alternatives already supported by project |
| C compiler | Core and runner build | Yes | Apple Clang 21.0.0 | Existing project compiler configuration |
| Python / Node | Existing scripts and GSD tooling | Yes | Python 3.15.2 / Node 26.10.0 | — |
| `act` / Docker | Reproduce Linux CI locally if CI is run | Yes | Present on PATH; no jobs launched during research | Hosted Linux job per project policy |
| Cleared Phase 16 candidate/toolchain build | Local candidate admission | Local ignored artifacts recorded | Candidate is available in ignored `build/phase16`; research did not execute it. [VERIFIED: `fixtures/phase16/run-binding.json:187-190,279-323`; `docs/evidence/phase16-first-run.md:23,31-46`.] | Rebuild from the previously approved inputs only if exact identity checks require it; retain rights review gate |

**Missing dependencies with no fallback:** None identified. No new package is required. [VERIFIED: `17-CONTEXT.md:17-19`.]

## Validation Architecture

### Test Framework

| Property | Value |
|----------|-------|
| Framework | CTest 4.4.3 with project C test executables. [VERIFIED: environment probe 2026-12-05; `core/CMakeLists.txt:765-777`.] |
| Config file | Root CMake project; `cmake_minimum_required(VERSION 3.25)`. [VERIFIED: `CMakeLists.txt:1-6`.] |
| Quick run command | `ctest --test-dir build/phase16/native -R 'unit.core.boot-entry|unit.core.profile|runner.result-v2' --output-on-failure` (proposed; not run during research). |
| Full suite command | Use the project’s existing phase/gate wrapper and local-first CI recipe; run `act` for Linux jobs before waiting on hosted CI. [VERIFIED: `AGENTS.md:65-68`; `.planning/AUTONOMY.md:429-444`.] |

### Phase Requirements → Test Map

| Req ID | Behavior | Test type | Automated command / seam | File exists? |
|--------|----------|-----------|--------------------------|--------------|
| BOOT-05 | Exact fixture, one additive profile, named prepared entry, guest IPL3/ELF path and handoff | Unit + local integration | Extend `unit.core.boot-entry`; use `integration.open-ipl3-hello` pattern with the candidate-enabled local target; exact candidate attempt is one supervised local run only after committed independent review. [VERIFIED: `core/CMakeLists.txt:765-777`; `runner/CMakeLists.txt:1238-1256`; `17-CONTEXT.md:22-24,28-30,41`. ] | Existing seams; candidate path/test absent |
| RUN-08 | Wrong digest/content, malformed, truncated, oversized and wrong-profile inputs refuse before progress; failed core admission preserves state | Unit + supervisor controls | Extend `controls.real.*`; reuse unchanged-state helper and add production-path early refusal controls. [VERIFIED: `runner/CMakeLists.txt:681-714`; `core/tests/test_boot_entry.c:70-87`. ] | Existing control harness; candidate-specific cases absent |
| RUN-09 | Guest tick cap, independent wall watchdog, strict v1 result, expected output plus completion, separated guest/host outcomes | Parser mutations + supervisor controls + local integration | Preserve `runner.result-v2`; add new result-v1 tests for wrong output/missing completion/tick timeout/wall timeout/child failure/malformed, truncated and oversized reports. [VERIFIED: `runner/CMakeLists.txt:1303-1311`; `runner/tests/test_real_controls.c:61-165`; `17-CONTEXT.md:33-35`. ] | v2 tests exist; v1 tests absent |
| CORE-08 | No speculative CPU/OS changes; isolate any reached operation to new profile and retain 29 old identities | Unit + profile identity sweep | Extend boot-entry/profile checks and v27 profile matrix; matrix currently checks 29 rows. [VERIFIED: `core/tests/test_profile_v27.c:653-706,717-761`; `core/CMakeLists.txt:1266-1289`. ] | Existing tests; new row/profile expected |

### Sampling Rate

- **Per task:** Run the smallest touched unit/control test after cheap setup and identity checks; do not run the guest candidate as part of an ordinary test loop.
- **Before candidate retry:** Commit the source/profile/boot/rights binding and independent review; perform exactly one supervised, local retry with the pre-recorded 600,000 guest-tick cap and separate 30,000 ms watchdog. [VERIFIED: `17-CONTEXT.md:22-24,33-41`; `fixtures/phase16/run-binding.json:158-163`.] 
- **Phase gate:** Run all required local phase tests and local CI reproductions; Phase 18, not Phase 17, owns the final repeat and fresh changed-path ASan/UBSan qualification. [VERIFIED: `17-CONTEXT.md:36`; `AGENTS.md:65-68`.]

### Wave 0 Gaps

- [ ] Fixed-input generator and tests for source hashes, local-only rights, exact ROM identity, and rejected mutated/malformed binding inputs.
- [ ] New profile-specific boot/admission tests for actual candidate ranges and unchanged old identity digests.
- [ ] Strict `t64.real-run` v1 parser/producer and hostile-input/status-consistency controls.
- [ ] Candidate-enabled local integration wiring excluded from hosted guest execution.
- Existing CTest infrastructure is present; no framework installation is needed. [VERIFIED: `core/CMakeLists.txt:765-777`; `runner/CMakeLists.txt:681-714,1238-1256,1303-1311`.]

## Security Domain

Security enforcement is enabled at ASVS Level 1 in `.planning/config.json`; the exact settings are `"security_enforcement": true` and `"security_asvs_level": 1`. [VERIFIED: `.planning/config.json:8-22`.] ASVS describes itself as a standard for web applications and services, while current ASVS is version 5.0.0; its category numbering differs from the legacy V2–V6 labels below. This is a native local runner, so the mapping is limited to applicable input, file and cryptographic controls rather than claiming full web-ASVS coverage. [CITED: [OWASP ASVS overview](https://asvs.owasp.org/); [ASVS 5.0.0 official requirements](https://github.com/OWASP/ASVS/blob/master/5.0/docs_en/OWASP_Application_Security_Verification_Standard_5.0.0_en.xml), where V2 is Validation and Business Logic and V11 includes Cryptography.]

| Category | Applies | Control |
|----------|---------|---------|
| Authentication (legacy template label V2) | No | No user/account authentication in this local single-user command path. |
| Session management (legacy template label V3) | No | No web session or session token. |
| Access control (legacy template label V4) | No | No remote multi-user authorization boundary; filesystem custody and hosted-run exclusion remain required. |
| Input validation (legacy template label V5; current ASVS 5 V2) | Yes | Use allow-listed schema/profile/enum values, exact size/hash, regular-file and maximum-size checks, and strict closed result keys. [VERIFIED: `runner/t64_supervisor.c:1519-1559`; `runner/t64_result_check.c:984-1003,1111-1125`; current category mapping: official ASVS 5.0.0 XML linked above.] |
| Cryptography (legacy template label V6; current ASVS 5 V11) | Yes | Reuse project SHA-256 implementation for identity; do not implement cryptography or treat the digest as rights authorization. [VERIFIED: `runner/t64_supervisor.c:1519-1559`; `AGENTS.md:35-38`; current category mapping: official ASVS 5.0.0 XML linked above.] |

### Known Threat Patterns

| Pattern | STRIDE | Mitigation |
|---------|--------|------------|
| ROM or manifest substitution between check and use | Tampering | Existing no-follow regular-file checks, bounded hashing, verified snapshot, exact identity lookup; keep fixed inputs. [VERIFIED: `runner/t64_supervisor.c:1519-1559,1889-1905`.] |
| Malformed/oversized ROM, binding or JSON report | Tampering / DoS | Enforce file caps, exact schema and field allow-list, closed enums, safe truncation/overflow behavior. [VERIFIED: `runner/t64_supervisor.c:1533-1559`; `runner/t64_result_check.c:984-1003,1111-1125`.] |
| Child exit or watchdog failure misreported as guest pass | Spoofing / Repudiation | Bind outer v1 status to child exit and independent wall watchdog; reject contradictions and malformed reports. [VERIFIED: `17-CONTEXT.md:33-35`.] |
| Restricted asset enters local or hosted build | Information disclosure / rights | Validate the rights record and local-only field; never fetch/adapt stock IPL3 or font without written rights. [VERIFIED: `fixtures/phase16/manifest.json:29-42`; `17-CONTEXT.md:17-24`.] |

## Sources

### Primary (HIGH confidence)

- `.planning/phases/17-exact-rom-boot-and-bounded-result/17-CONTEXT.md` — owner decisions, scope boundaries, exact one-run gate.
- `.planning/REQUIREMENTS.md:17-20` — Phase 17 requirement text.
- `.planning/ROADMAP.md:114-131` — phase goal and success criteria.
- `core/t64_machine.c` — existing profile identities, payload recognizers, prepared states and pre-commit admission.
- `runner/t64_supervisor.c`, `runner/t64_real_fixture.c`, `runner/t64_result_check.c` — exact identity, bounds, child results and closed validation behavior.
- `fixtures/phase16/manifest.json`, `fixtures/phase16/run-binding.json`, `docs/evidence/phase16-first-run.md` — reviewed artifact identity/composition, independent expectations, and prelaunch refusal receipt.

### Secondary (MEDIUM confidence)

- [Pinned libdragon IPL3 README](https://raw.githubusercontent.com/n64brew/libdragon/98154dafd5ac50e74ee09a5de1035d24a53f54f0/boot/README.md) — source documentation for ELF scan/load/decompression/handoff behavior; not hardware-validation evidence.
- [OWASP ASVS overview](https://asvs.owasp.org/) — current standard scope; used only to frame applicable native input/file/crypto controls.

## Project Constraints (from AGENTS.md)

- Keep the deterministic machine separate from host clocks and files, and define ownership and refused-operation effects. [VERIFIED: `AGENTS.md:24-27`; exact directive: “Keep one canonical deterministic machine implementation separate from host clocks, files, physical input mapping, presentation, and durable storage.”]
- Keep guest progress/time and device boundaries observable and separate from host presentation. [VERIFIED: `AGENTS.md:28-30`; exact directive: “Separate guest progress, guest time, raw video, raw audio and host presentation.”]
- Prefer a small dependency tree; add dependencies only for concrete capability with justified lifetime and supply-chain cost. [VERIFIED: `AGENTS.md:31-34`.]
- Treat ROM/IPL/PIF/boot data as rights-bearing and untrusted; do not use in public CI or distribute protected content without documented permission. [VERIFIED: `AGENTS.md:35-38`.]
- Tie any support statement to exact profile/build/evidence; do not claim broad compatibility or hardware accuracy from a boot or output alone. [VERIFIED: `AGENTS.md:39-42`.]
- For CI, reproduce locally first, including Linux jobs through `act`, and run cheap consistency checks before hosted runs. [VERIFIED: `AGENTS.md:65-68`.]
- Preserve explicit rights, authority, physical, publication and destructive-action stops; a source tree or planned test is not proof of passed behavior. [VERIFIED: `AGENTS.md:58-63,78-83`.]

## Metadata

**Confidence breakdown:**
- Standard stack: HIGH — current C/CMake/CTest project configuration and installed tools were inspected.
- Architecture: HIGH — in-repo identity, profile, boot, and result seams were opened; candidate end-to-end semantics remain unexecuted.
- Pitfalls: HIGH — payload-size mismatch, prelaunch refusal order and v2 validation are directly present in source and retained records.

**Research date:** 2026-12-05  
**Valid until:** 2027-01-04 for stable codebase findings; recheck tool versions and generated build availability before execution.
