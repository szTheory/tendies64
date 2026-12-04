---
gsd_state_version: "1.0"
milestone: v1.4
milestone_name: Libdragon ROM Runner
status: planning
last_updated: "2026-12-04T18:34:20.686Z"
last_activity: 2026-12-04
progress:
  total_phases: 0
  completed_phases: 0
  total_plans: 0
  completed_plans: 0
  percent: 0
---

# Project State

## Project Reference

See: .planning/PROJECT.md (updated 2026-12-04)

**Core value:** Every Tendies64 support claim is backed by evidence: a named profile, a pinned build and a reproducible, rights-cleared guest result.
**Current focus:** v1.4 Libdragon ROM Runner — scope one rights-cleared, authored standard ROM through the production supervised runner with a bounded guest result.

## Current Position

Phase: Not started (defining requirements)
Plan: —
Status: Defining requirements
Last activity: 2026-12-04 — Milestone v1.4 started


## Performance Metrics

- v1.1 (closed 2026-11-20): 3 phases (7–9) and 30 plans complete; Phase 9 had 13 plans. Plan 07-13 and VID-04 descoped to v1.2. Planning completion, not a software release.
- Historical v1.0: 6 phases and 73 source plans complete. This is planning completion, not a software release.
- Prior phase plan counts: 1: 13; 2: 8; 3: 13; 4: 20; 5: 10; 6: 9.
- Execution timing: not established for v1.1. Historical evidence remains in [v1.0 phase records](milestones/v1.0-phases/).

Per-plan timings and decisions for Phases 9-12: [state history](milestones/v1.2-STATE-HISTORY.md).

## Accumulated Context

### Decisions

- v1.1 retains Phases 7 → 8 → 9: RDP/VI, AI/raw capture, then controller/save/state/replay. Eight v1.2 requirements and the v2 outline remain deferred.
- Phase 7 starts with a cleared authored DP fill → RDRAM → VI → actual runner raw-frame path, independently calculated pixels and a wrong-pixel control before the full suite. Remaining required RDP modes and VID-04 are still required.
- AI interrupt acceptance follows the cited `ai_full` 1→0 queue transition, not an interrupt per submission/start. Authored PCM proves transport without a new RSP microcode promise.
- Apply the approved [compatibility policy](../docs/spec/cpu-compatibility.md): preserve existing identities/bytes where semantics are unchanged; version concrete changes without a profile per device or version per fix.
- CORE-02 remains partial from the verified scheduler foundation; Phase 9 owns completion across all in-scope devices. API/ABI freeze and installed independent consumer stay in Phase 10.

- Phase 8 qualified 2026-11-19 on commit 3a41734 (run 44549490908): tier unit-tested, authored scope only; see docs/evidence/phase08-audio.md and docs/claims/phase08.md. The Phase 7 oracle-request re-pin (commit 15fd8d1) changed only identity hashes of authored inputs; after the automated oversight check denied it the work stopped, and the owner approved it in conversation on 2026-11-19 ("yes follow ur recs"). `local_decision` stays blocked and publication not-authorized; this note grants no oracle, rights or publication authority.
- Post-Phase-8 follow-ups: cache the pinned Binutils build in CI (docs/ci-reviews/LOG.md F-096), the duplicate rsp-no-hle run (F-097), and the supervisor's ~68 KiB per-file capture limit before larger frames can be captured (docs/spec/raw-capture.md).
- Phase 9 follow-up (K1): The shipped Phase 8 descriptor 11 profile has RDP depth inactive because the depth predicate is guarded by descriptor version 10; Phase 9 preserves this on descriptor 12; no Phase 9 requirement needs depth and no Phase 9 claim mentions it.

- v1.2 roadmap (2026-11-23): three phases. Phase 10 closes the carry-ins that change state, descriptors or digests (VID-07, CORE-06, VER-06, RUN-07, GATE-01) before the freeze; Phase 11 proves the C-ABI through a clean installed package and only then freezes it (VER-05, API-01..04); Phase 12 builds the optional SDL3 host, the rights-cleared playable title and the LibFuturo evaluation on the frozen API (API-05..07). This supersedes the earlier note that placed the API freeze and installed consumer in Phase 10; they are now Phase 11. VID-04 stays unmapped until the owner decides D5.

- Phase 9 closed 2026-11-20 on source d3211e9 (tag phase09-f2; hosted run 44795894664; tiers unit-tested and regression-pinned, authored scope only). Accepted deviation DEV-17: hosted gate-macos cold projection 673 s exceeds the 600 s job limit (warm 487 s inside 540 s; cold is a projection that matters only on a Binutils cache miss). Follow-ups for the next qualification cycle (docs/ci-reviews/LOG.md F-111, F-114): start unit.core.state.import first by CTest cost (~40 s macOS), drop the duplicated audio-records step (~42 s macOS), raise gate-macos timeout-minutes to 15; ci.yml is bound source so these ride the next requalification.

- Post-close note (2026-11-20): controls.real.raw-capture-target-errors (Phase 8 control) failed once in a local full gate at host load ~15 and passed alone three times and in a full re-run (224/224); treat as a load-dependent flake to watch (build/gate/08-04-evidence accumulates about 2,400 retained run directories). Phase directories moved to .planning/milestones/v1.1-phases/; docs/evidence text paths still name the old location.

- v1.2 fan-out (2026-11-23, five read-only lenses; reports in research/v1.2-fanout/): Phase 10 carries GATE-02 and GATE-01 first, then VER-06, then VID-07 and CORE-06 as one identity/state bump under new profile ids (shipped ids stay byte-identical), then RUN-07; Phase 11 ends with a bound freeze candidate and the final ABI bind moves to the end of Phase 12; API-06 is the authored route A (libdragon research only); SDL3 is link-only, off by default, non-gating; CORE-06's old premise was stale because plan 09-10 already carries the combiner and coverage members.
- Owner approval 2026-11-23 (answer "Per-row binding + standing approval"): Phase 10 changes the oracle check to per-row pins (GATE-02); until it lands, identity-only rebinds of the Phase 7 oracle request are approved for all v1.2 manifest rows (reproduce the old pinned hash first, change only manifest identities and the derived request hash and PINNED_REQUEST_SHA256, keep local_decision blocked, orchestrator task only). No oracle, rights or publication authority is granted.

- v1.3 roadmap (2026-12-01): three phases. Phase 13 (corpus and queue transport; 12 requirements) does gate and process tooling and carry-in pins, then the corpus fetch, build and refusal scan, then qualifier decoupling, the ABI 1.1 amendment and one profile family, then RSP behavior with the queue tracer last. Phase 14 takes the mixer to the Audio Interface (AUD-04, AUD-05, VER-07, PERF-01). Phase 15 takes the rdpq command stream and the close (VID-08..10, VER-08, GATE-05, CARRY-02). Plan caps, guardrails G1-G8 and the cut order are in ROADMAP.md.

- Owner answer 2026-12-01 (answer "follow ur recs" to the v1.3 start report): run gsd-plan-checker and gsd-integration-checker on Sonnet under the Claude runtime (config `model_overrides`, Codex unchanged). No oracle-request rebind approval was recommended or given, so the default stands: none for v1.3.

- Phase 13 planned 2026-12-01 (16 plans, single pass under the recorded G5 exception in the phase directory; plan checker passed on the third round). Orchestrator rule: GATE-04 and UCODE-02 are copied to `requirements-partial`, and their REQUIREMENTS.md checkbox and traceability row stay Pending, until plan 16's close record marks them CLOSED with hosted evidence. VADPCM is cut in writing (ledger, plan 06); n64-systemtest is never fetched (classifier denied one read; BREAK delay-slot cases other than the cited ones are software policy).

#### Owner approvals and resolved stops (recorded in earlier milestones; none applies to v1.3)

- Superseded 2026-11-23 by the v1.2 oracle-pin approval below. Phase 9 oracle-request rebinds: owner approved in conversation on 2026-11-19 (answer "Yes, rebind per milestone") identity-only rebinds of the Phase 7 oracle request whenever Phase 9 manifest rows move the fixture manifest hash (same scope as 15fd8d1). Each rebind reproduces the old pinned hash first, changes only manifest identities, the derived request hash and PINNED_REQUEST_SHA256, and keeps local_decision blocked. This grants no oracle, rights or publication authority. First Phase 9 rebind: manifest sha256 23b34424...4972, request 4200bb02...5500.
- Owner approval 2026-11-25 (answer "Approve call-site-only rebind", Phase 11 plan-phase): Phase 11 may perform an identity-only, orchestrator-only rebind of the Phase 7 oracle request after API call-site-only edits to the nine bound test files (core/tests/test_rdp{,_copy,_triangles,_texture,_combiner,_blender,_depth}.c, test_vi.c, test_video_output.c, runner/tests/test_rdp_video.c): reproduce the old pinned hash first, change only those call sites and the derived hashes and PINNED_REQUEST_SHA256, keep local_decision blocked, isolate in one commit. No oracle, rights or publication authority granted.
  - Planner note 2026-11-25 (plan check item I-1; not owner text, the approval above is unchanged): the approval says "nine" and lists ten paths. Phase 11 reads it as nine API-using files edited (the seven test_rdp files, test_vi.c, test_video_output.c) and runner/tests/test_rdp_video.c listed but not edited (it needs no call-site change and keeps its hash); recorded as DR-27 in plan 11-01 and applied by plan 11-14.
- Owner approval 2026-11-25 (answer "A: Extend approval to this initializer", Phase 11 execution, plan 11-01 checkpoint): the 2026-11-25 call-site-only rebind approval also covers the single value-neutral initializer update core/tests/test_rdp.c:486 (t64_host_storage image = {NULL, 0u, 0u} becomes {0}), same identity-only, orchestrator-only, one-isolated-commit, local_decision-blocked terms; no expected value, check, case name, sizeof pin or control-flow edit in any bound file is covered. t64_host_storage keeps its leading struct_size.
- RESOLVED 2026-11-25 (orchestrator): the two P-PRIVATE-PATH hits in the unpublished commit that added 11-26-PLAN.md were repaired by rebuilding the unpublished range 517fe00..HEAD without the path (final tree byte-identical, no pushed commit touched; AUTONOMY section 2 local-repair rule); no waiver needed. The old SHAs quoted in the 11-26 records were re-pointed.
- Owner decision 2026-11-26 (answer "Bind ABI 1.0 / package 1.0.0", Phase 12 plan check): the Phase 12 final ABI bind sets ABI major 1 and the installed CMake package version 1.0.0 as ABI identity constants, not a release version: project(VERSION), tags, the release channel and release naming (D6) stay unselected, no tag, no release. The bind record states this; the owner may choose release versioning independently later.
- GATE-03 (plan 13-01, 2026-12-01): the Phase 10-12 records moved to `.planning/milestones/v1.2-phases/` in one commit with every reader re-pointed; `repo.planning-readers` (scripts/check-planning-readers.sh, five seeded styles, allowlist table) rejects new readers of the planning directory, so Phase 13-15 records never become gate inputs.
- ABI 1.1 and package 1.1.0 (plan 13-09, 2026-12-01): the additive amendment of Phase 13 follows the owner decision of 2026-11-26 (identity constants only, docs/spec/api.md section 14): project(VERSION), tags, the release channel and release naming stay unselected, no tag, no release. The four descriptor 14 ids (si-v3 family) are registered as provisional ids until the Phase 15 close (docs/abi/provisional-profiles.txt; written exception in api.md section 13).

- v1.4 fan-out (2026-12-04; owner accepted the candidate scope): one project-authored, rights-cleared libdragon guest through the standard ROM packaging and production IPL3/ELF path, using a named prepared IPL3-entry profile and the production supervised runner. Require independent expected guest output plus an explicit bounded completion event; keep guest verdict, guest progress, and host status separate. Extend CPU/OS behavior only from the first compliant guest refusal. This is one exact software integration result, not hardware accuracy, broad compatibility, or market-gap evidence. See [fan-out synthesis](research/v1.4-fanout/SYNTHESIS.md).
- v1.4 carry-in recommendation: re-triage all v1.3 audit rows against G3 before requirements; the exact count is not established. Candidate carry-ins are W2 digest sweep, W3 fresh sanitizer for changed paths, W4 active claim-limit corrections, and W5 new-profile policy strings; keep W1 state export deferred unless the runner needs it. Limit the milestone to five G3 rows, each with a plan or explicit disposition. The first guest attempt follows source/tool/package provenance and complete generated-ROM rights closure; do not substitute upstream diagnostic ROMs or broaden D2/D4 authority.

### Pending Todos

None. v1.3 carry-ins and their dispositions are in the Deferred Items table.

### Standing gates (not blockers; none stops v1.3)

- VID-04: D5 Angrylion-Plus authority is unresolved (owner/legal); parallel-rdp needs a per-file/asset rights audit. This blocks that differential acceptance, not permitted authored/native RDP/VI work. Do not execute/use/copy oracle material until applicable gates resolve; authored tests cannot substitute for it.
- D2: external diagnostic public CI/results remain blocked on documented owner rights. Existing qualified local-only routes retain their exact limits.
- D4: keep the existing copy allowlist until owner authorization changes it.
- D6: releases wait for owner-selected channel/versioning. No software release or version tag is implied by this milestone.
- D7: name remains uncleared; no branding, logos or store listings.
- Protected inputs/publication and physical-console measurement retain the explicit stops in [AUTONOMY.md](AUTONOMY.md). No new hardware qualification or broad compatibility claim.
- Oracle request: no rebind approval exists for v1.3. Keep the 39 pinned manifest rows and 13 pinned files unchanged; append rows and add new test files.
- Third-party N64 repositories are never cloned; fetch named text files by raw URL at a pinned commit (v1.3 fan-out rights incident).

## Deferred Items

| Category | Item | Status | Deferred At | Milestone |
|----------|------|--------|-------------|-----------|
| Integration | Public API/ABI freeze, installed consumer, minimal host, playable homebrew, LibFuturo evaluation | Done: Phases 11–12 (VER-05, API-01..07), ABI bound at 1.0 | v1.1 activation | v1.2 (closed 2026-11-26) |
| v1.2 carry-ins | DEF-W1-01, W-5, W-8, stale text, three missing COST rows, HR-01, HR-02, Phase 11-12 security records | Scheduled: CARRY-01, API-08, CARRY-02 | v1.2 close (2026-11-27) | v1.3 |
| Out of scope (age rule G3) | T1 state-import test split, T2 replay-driver duplication, T5 recorder failure names, T6 `T64_REAL_KEEP_WORKSET`, draft 11/12 VALIDATION files | Dropped at v1.3 scoping; reopen only on a concrete trigger (gate budget breach, a microcode replay hitting a cap, a defect) | v1.3 scoping (2026-12-01) | none |
| Owner review | Phase 12 owner checklist, nine recorded exceptions (G4, G5, D6 note on 1.0 numbers, others), eight deferred-item notes acknowledged | Pending owner; none an approval | v1.2 close (2026-11-27) | owner batch 2 |
| RDP oracle | VID-04 differential oracle evidence (Plan 07-13) | Out of scope until owner D5 decision and parallel-rdp rights audit | v1.1 close (2026-11-20) | none |
| Breadth | EXP-01 Expansion Pak (trigger: a guest that needs 8 MiB), ACC-02 published RSP vector checks (trigger: a safe per-file route or a vector mismatch), VID-11 one-cycle rectangles and copy alpha compare | Backlog | v1.3 scoping (2026-12-01) | v1.4+ |

## Session Continuity

Last session: 2026-12-04T17:20:41.293Z
Stopped at: Session resumed, proceeding to resume
Resume file: None

Historical closeout: [v1.0 roadmap](milestones/v1.0-ROADMAP.md), [audit](milestones/v1.0-MILESTONE-AUDIT.md), [lessons](RETROSPECTIVE.md).

## Operator Next Steps


- Start the next milestone with /gsd-new-milestone


## Resolved local privacy stop

The owner approved sanitation of the single unpublished evidence commit.
The document-only amendment preserved public history. Original failed gate and
exact tested artifacts remain retained locally; full privacy and the final gate
pass. This approval applies to that specific repair, not future private values.

### Blockers

None.
