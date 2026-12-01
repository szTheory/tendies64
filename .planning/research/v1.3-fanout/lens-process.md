# Lens: adversarial process review for v1.3 under /gsd-autonomous (2026-12-01, read-only)

Labels: OBSERVED (code, doc or hosted log read), INFERENCE, UNKNOWN. GSD paths are relative to the installed `gsd-core/`.

## 1. Verdict

1. Do not run the stock `/gsd-new-milestone` yet: step 6 moves `.planning/phases/10-12`, which live gate tests read by path. Re-point and move in one commit first.
2. The v1.2 oracle-rebind approval does not cover v1.3. Plan so that no bound input changes; ask once for a v1.3 approval.
3. Fix prompts that have no unattended answer (STATE.md `### Blockers`, research prompt, AI-SPEC keyword, `human_needed`, blocker menu) before launch.
4. Budget the gate against the worst recent cold run (731 s), not 606 s. First win: the quadratic inventory selftest (61 s of the 606 s cold job).
5. No per-phase qualifier or preflight copies. One of each, plus a seconds-long plan lint.
6. The adaptive profile now has no Opus and puts five checking roles on Haiku. Override plan-checker and integration-checker to Sonnet; make the rest deterministic.
7. Three phases, at most 12 initial plans each, one qualification per milestone.

## 2. Premise checks

| Premise | Status | Evidence (OBSERVED) |
|---|---|---|
| Cold macOS gate 606 s of 900 s | confirmed, optimistic | F-142 606 s at 354 names; F-133 731 s at 324, F-136 729 s at 329, F-139 547 s at 351. Warm 487-592 s on identical code (F-134). Runner spread exceeds the margin differences |
| 354 names | confirmed | cold run 45939090179; 254 to 354 in v1.2 |
| Standing rebind approval covers v1.3 | FALSE | STATE.md: "Until it lands [GATE-02] ... approved for all v1.2 manifest rows". GATE-02 landed. The 2026-11-25 approvals are Phase 11 only. The AUTONOMY row also says v1.2 |
| New manifest rows force a rebind | FALSE since GATE-02 | 39 rows pinned per row (manifest has 43); appended rows are free (Phase 12 added two, no rebind) |
| A rebind can still be forced | confirmed | 13 whole-file pins: `docs/spec/rdp-vi-cases.json`, `fixtures/rdp/fill.S`, `scripts/check-rdp-vi-cases.py`, `core/tests/test_rdp{,_copy,_triangles,_texture,_combiner,_blender,_depth}.c`, `test_vi.c`, `test_video_output.c`, `runner/tests/test_rdp_video.c`; plus any edit to the 39 rows |
| Gate reads phase dirs by path | confirmed | `check-consumer-literals.py` lines 72 and 87; `qualify-phase10/11/12.py` `PIN_IMPACT_SUBPATH` and their hermetic tests. `check-api07-evaluation.sh` uses `find` under `.planning`, so it survives a move |
| new-milestone moves them | confirmed | `workflows/new-milestone.md` step 6: `phases.clear --confirm`; all non-999 dirs; no skip flag in that step. `milestone complete` also archives by default |
| Local Docker unavailable | not now; still a trap | server 29.5.2 answers today. `preflight-phase12.sh` returns 1 when C changed and `docker info` fails, and the call has no time limit (hung engine hit 12-16, 12-17) |
| Host load matters | confirmed | F-125: 3 of 4 native attempts failed at wall backstops. 1-min load today 7.4 (15-min 10.1) |
| Config now Haiku/Sonnet | confirmed (resolved by tool) | Haiku xhigh: plan-checker, research-synthesizer, integration-checker, pattern-mapper, nyquist-auditor. Sonnet medium: executor, verifier, researchers, code-reviewer. Sonnet high: planner, debugger, security-auditor, roadmapper |
| 29 plans, empty `requirements-completed` | confirmed | plans 21/29/18; empty in 29 of 29 (Phase 11) and 16 of 18 (Phase 12) although every PLAN had `requirements` |
| v1.2 preflight and review rules paid off | confirmed | Runs rows 2026-11-23 on: 19, 1 red (v1.1: 20 of 89) |

## 3. Time and cost

### 3.1 Measured critical path (cold run 45939090179, seconds)

| Step | macOS | Linux | Note |
|---|---|---|---|
| job / Gate step | 606 / 553 | 306 / 257 | |
| ctest | 287 | 178 | 1130 summed per-test s on macOS, so wall is about 0.25 x sum |
| fixture-qualification (Binutils) | 133 | 1 | cold only (about 4 warm); 133-219 across samples |
| test-inventory-selftest | 61 (73 warm, F-141) | 24 | serial, outside ctest |
| audio qualification records step | 29 | 37 | repeats `repo.rsp-no-hle` (28 / 36; F-116) |
| boot-evidence-selftest / build / core-lint / lint-selftest | 22 / 19 / 19 / 8 | 11 / 26 / 13 / 3 | |

Largest macOS tests: `unit.core.state.import` 178, `harness.state-field-use-audit` 53, `runner.cpu-diagnostic` 45, `gov.pii.repo` 34, `state.import-v26-hostile` 33. The four hermetic phase qualifiers sum 88 (15+16+25+32).

### 3.2 What v1.3 adds (INFERENCE)

Hosted macOS seconds per new name in v1.2: Phase 10 2.8, Phase 11 1.9, Phase 12 3.6 (label sums). Scenario: 50 names at 4 s (+51 s wall), one qualifier (+8), inventory selftest at 404 names (+18, it grows with the square), an Expansion Pak copy of the exhaustive state matrix (+45 to +90). Total about +120 to +170 s: cold 726-776 from the 606 base, 851-901 from the 731 base. The upper case crosses the limit.

Expansion Pak is the sharpest edge. State tests hash all RDRAM per refusal row; doubling RDRAM roughly doubles them. `unit.core.state.import` already took 1,150-1,441 s under ASan against TIMEOUT 2,400 and a 3,000 s wrapper (F-110, F-112). A full 8 MB copy of that matrix would break these. Requirement: boundary rows plus one full flip test for the new profile, seconds measured before registration.

### 3.3 Speed wins, cheapest first

| # | Change | Saves (macOS / Linux) | Cost and risk |
|---|---|---|---|
| 1 | `check-test-inventory.sh --selftest`: it writes a tree and runs `ctest -N` once per name per preset (708+ spawns, about 86 ms each). Keep removal controls for first, middle, last and one prefix-colliding pair per preset, plus the 5 malformed controls | about 58 / 20 s per run | 1 task. Every removal exercises the same `comm -23` path, so no distinct failure class is lost. Check no consumer asserts the removal count (none found outside `.planning`) |
| 2 | Never edit `scripts/build-boot-fixtures.sh` (it is the cache key); new microcode build goes in a new script | avoids +133-219 s | rule only |
| 3 | Move hermetic tests of closed qualifiers (09-12) to a lane run only when their tool paths change | about 22 / 8 s wall | G4 swap; keep the live milestone qualifier in the gate |
| 4 | Drop the repeated rsp-no-hle run in the audio step | 28 / 36 s | needs the closed Phase 8 inventory digest edit; F-116 declined. Only if 1 and 3 are not enough |
| 5 | Optional lanes, never gate: PERF-01, full-corpus replay, long microcode matrices, oracle runs, any MIPS toolchain build, SDL | prevents growth | gate keeps one tracer plus one negative control per microcode path |

Context cost is the other waste: PIN-IMPACT records are 141, 275 and 163 KB, STATE.md is 70 KB and is re-read after every phase. Rules: one pin table per phase, at most about 300 lines; move v1.1/v1.2 per-plan decisions out of STATE.md at new-milestone; executor SUMMARY narrative stays short.

Wall estimate (INFERENCE, includes idle): v1.2 ran 68 plans in about 78 h (about 70 min each); 36 plans is about 42 h.

## 4. Stall sources and dispositions

| Stall | Why it bites v1.3 | Fix |
|---|---|---|
| STATE.md `### Blockers` | autonomous step 4 reads Blockers and calls the blocker menu; the section holds old approvals and a RESOLVED note (the v1.2 lens flagged the same) | move all to Decisions; leave "None" |
| Oracle rebind | rdpq work naturally appends RDP cases to bound files | new cases in new files (`rdp-ucode-cases.json`, new tests); lint plan `files_modified` against the 13 pins |
| Sealed bodies | `check-rsp-no-hle.py` seals about 230 function digests (RSP 52, SP 29, AI 20, RDP files about 160); real microcode will force fixes; DEF-W1-01 sits in sealed RDP bodies | digest refresh is routine, same commit, executor-owned, reviewer confirms no HLE; run the direct checker (0.2 s) after each core edit, not the 14-30 s test |
| PII scan | upstream copyright headers often carry contact addresses; the email rule allows only a few forms, and "a real hit is an owner stop" | scan candidate files before first use; fetch pinned into ignored `build/`, never commit, never waive. Whether libdragon files contain addresses: UNKNOWN |
| Unknown size of microcode bring-up | first real ucode will hit unimplemented behaviour; unbounded fix plans | tracer first; same refusal surviving 2 fix plans means cut that item to its fallback |
| New toolchain or corpus fetch | package audit and rights stops; planner may add a human checkpoint | decide route and fallback at roadmap time; audit recorded in discuss; no `checkpoint:` tasks |
| Docker, load, flake | see premises; F-129 harness flake | bounded checks and fixed retry counts (rows below) |
| Per-phase duplication | qualifiers 968/1,191/1,402 lines, their tests 860/1,204/1,535, preflights 512/608/639; about 70 percent of a qualifier is unchanged from the previous one (diff) | one `preflight.sh --phase N` with a data file; at most one milestone qualifier, one hermetic name; about 22 min native run once |
| ABI amendment | any `core/include` change is a 1.1 minor plus the W-8 older-consumer proof | default no header change |

### Phase-directory re-pointing (answer)

Do it before `/gsd-new-milestone`, as one orchestrator quick task, because the workflow moves the directories before any v1.3 plan exists.
1. `git mv` the three dirs to `.planning/milestones/v1.2-phases/`.
2. Same commit: change the five path constants (2 in `check-consumer-literals.py`, 1 in each of `qualify-phase10/11/12.py`). Hermetic tests follow the module constant. Single new location, no fallback search.
3. Cheap check, first in a scratch clone: `ctest -R 'harness\.phase1[012]-qualification|installed\.consumer\.literals|repo\.api07-evaluation'`, then the full gate and PII scan. Local selection under a minute (INFERENCE).
4. Evidence docs that cite old paths with a commit id stay unchanged (historical). Old native records no longer verify; they already go stale when core files change.
5. Never recreate the coupling: v1.3 machine-read records live under `docs/evidence/`; add a lint line rejecting `.planning/phases` in `scripts/`, `tools/`, `*/tests`. Then cleanup/archival is safe.
Fallback if the quick task is skipped: at new-milestone, skip step 6 `phases.clear` by hand and schedule steps 1-3 as 13-01. Note the brief's "do not move" applies to this fan-out; the move is the proposed next action, not done here.

## 5. Config risk (v1.3 versus v1.2)

| Risk | Detail | Cheap cover |
|---|---|---|
| Haiku plan-checker | misses semantic pin/rights conflicts; or invents blockers (unclassified severity counts as blocker), and 3 iterations end in a "Force proceed / Abandon" prompt | `model_overrides` `gsd-plan-checker: sonnet` (few runs per phase); deterministic plan lint runs before it |
| Haiku integration-checker | the only cross-phase wiring check at milestone audit | override to sonnet |
| Haiku nyquist auditor writes tests | `verify:post` runs validate-phase with `onError: halt`; v1.1 and v1.2 left drafts | `nyquist_validation: false` (stricter native verification exists), else override to sonnet |
| Haiku synthesizer / pattern mapper | wrong synthesis feeds requirements | orchestrator writes the fan-out synthesis; mapper is acceptable |
| Executor Sonnet medium (was high) | moving expected values to match code (seen in 07-06); same model family writes plan, code, expectation and verdict | commit literal expectations from primary documents before production code; lint flags a commit touching both expected files and `core/*.c` for review; failed plan retries once at effort high |
| No Opus anywhere; `code_review: false` | v1.2 used Opus for final audit and bind-critical plans; review exists only if planned | one numbered review plan per wave in a scratch clone, dispatched at effort high |
| AI keyword gate | `ai_integration_phase: true`; plan-phase matches words including `vector` and `embedding` in a phase goal (RSP vector unit) | set `ai_integration_phase: false` and `workflow.api_coverage_gate: false` |

Keys `model_overrides` and `effort.agent_overrides` exist in `bin/lib/model-resolver.cjs`; verify with `resolve-execution` after editing.

## 6. Rules against repeating plan sprawl and empty frontmatter

One script, `scripts/lint-plans.sh <phase-dir>`, under 5 s, run before plan-check, per plan and at phase close (not a CTest name):
1. At most 4 `<task` per PLAN; at most 12 initial plans per phase, hard stop at 15 (3 slots for fixes). A 16th item is deferred to tech debt unless a must-have; a must-have overflow is recorded as a G5 exception, never a new phase.
2. At most 3 waves, so at most 3 review plans; no decimal plans.
3. `files_modified` must not intersect the oracle pins; no `checkpoint:` task; no verify regex whose `ctest -N` count differs.
4. Every SUMMARY `requirements-completed` equals its PLAN `requirements` (GSD template rule: copy all). The orchestrator writes SUMMARYs, so it runs this in the same step; phase close fails if the union differs from the phase requirement IDs.
5. No home or temporary absolute path in the phase dir; `pii-scan.sh --tree` before each docs commit.

## 7. AUTONOMY.md additions before launch

Replace "v1.2 execution rules" with v1.3 rules (sections 3, 4, 6) and replace the disposition table's rebind row. Add:

| Prompt or state | Disposition |
|---|---|
| Oracle rebind | Do not touch the 13 pins or 39 rows. If unavoidable: use a v1.3 approval if the owner gave one (orchestrator, identity-only, isolated commit); else defer that item, continue independent work, batch the question |
| "Research before planning?" | Research first |
| No CONTEXT.md, smart-discuss tables | Run the project fan-out discuss, write CONTEXT.md, accept the synthesized recommendation |
| AI-SPEC, API-coverage, UI prompts | Skip; "AI" here means Audio Interface |
| PHASE SPLIT RECOMMENDED | Prioritize must-haves, defer the rest; never insert a phase |
| Source-audit or coverage gap | Re-plan once if must-have and under cap; else record deferral. Never "proceed anyway" on a must requirement |
| Plan-checker iterations exhausted | Orchestrator adjudicates each blocker once; fix real ones; force proceed only with zero real blockers, listed |
| validate-phase / secure-phase | Close gaps within cap; high-severity open threat stops that phase |
| `human_needed` | The prompt has no honest non-stopping answer ("All good" records a human validation; "Continue without" stops the run). So tell the verifier up front: owner-only items go under "Owner-attested, non-blocking" with status passed, as v1.2 did. Never put them in must-haves |
| `gaps_found` after one fix | Non-must: continue and record. Must-have: stop |
| Blocker menu | Fix and retry (workflow ceiling 3); then skip only if no later phase depends on it, else stop |
| Audit `gaps_found` | One gap plan; unsatisfied must requirement stops; otherwise continue |
| Cleanup / archive confirmation | Approve once the path lint passes |
| Unconfirmed per-file licence, or third-party file failing PII scan | Exclude, record, take the named fallback; no waiver, no stop |
| D4 or D5 unanswered at launch | Take the roadmap fallback; do not re-check mid-run |
| Package or toolchain audit | Record before first use; if it fails, use the fallback; no human checkpoint |
| `core/include` change | None by default; if a must requirement needs it, one additive 1.1 amendment with a 1.0-header consumer, no tag (needs owner yes, D-4 below) |
| Sealed-body digest moved | Routine refresh with review |
| Docker absent or silent for 15 s | Record SKIP; hosted gate-linux is the Linux evidence; push before dependent plans |
| 1-min load above 8 before wall-capped runs | Wait up to 30 min; at most 2 qualification attempts; then record and stop qualification only; never widen limits |
| Red hosted run | Save logs, one rerun of the same SHA; second failure gets a numbered fix plan |
| Cold-cache measurement | `gh cache delete` plus dispatch authorized once per milestone |

Also: `[skip ci]` on docs commits, and do not use `--interactive` or cross-AI flags.

## 8. Candidate requirements, order, plan count

| ID | Testable sentence | Evidence tier |
|---|---|---|
| GATE-03 | No gate test or script reads under `.planning/phases`, and the full gate passes after the v1.2 directories are archived | native and hosted gate |
| GATE-04 | The inventory selftest runs a constant number of `ctest` processes and still fails its removal, duplicate, unexpected, disabled, empty and enumeration controls | unit-tested; hosted before/after timing |
| GATE-05 | One measured cold gate-macos run at the final head is at most 750 s, with new gate names at most 20 s each and 200 summed hosted macOS seconds | measured hosted |
| GATE-06 | One preflight and one plan lint serve every v1.3 phase, finish Docker checks within 15 s with SKIP, and each seeded violation is reported | unit-tested control run |

Order: pre-milestone quick task (GATE-03) and AUTONOMY/STATE/config edits; Phase 13 opens with GATE-04 and GATE-06 (2-3 plans) before any new test; microcode tracer next; read its hosted seconds; then expand; conditional phase last. Total about 30-36 plans; process share about 3-4.

## 9. Risks and adversarial pass

- My savings are measured costs, not measured savings. Only a hosted before/after proves them, and spread (up to about 105 s warm) can hide 58 s: compare step timings, not job totals.
- Reducing removal controls weakens a literal "every name" statement; if a claim document cites it, keep the claim's wording accurate.
- The 750 s and per-name budgets are chosen, not derived; a slow runner can fail GATE-05 on unchanged code. Judge one rerun, then step timings.
- Plan caps can push real defects into tech debt. Must-haves override the cap; the record makes that visible.
- Self-confirming evidence: runner-recorded microcode output pinned as expectation; reviewer, executor and verifier sharing a model; green lint read as semantic correctness. Require expectations derived from primary documents or hand arithmetic, labelled otherwise (G6).
- Dispositions that auto-continue can bury a real gap; every auto-continue above is limited to non-must items.
- Unattended stall most likely: microcode bring-up (unknown defect count) or corpus rights collapsing. Both need a named fallback in ROADMAP.md.
- Early falsifiers: (a) scratch-clone move plus five-name selection; (b) PII and licence read of candidate corpus files; (c) assemble one microcode with the pinned tools and boot it headlessly; (d) hosted seconds of that tracer: above 20 s, or projected cold above 750 s from the 731 s base, moves the matrix to an optional lane before more tests are written.

## 10. Owner decisions (with defaults)

1. v1.3 standing identity-only oracle rebind, same terms as before, no oracle/rights/publication authority. Default: none; bound inputs stay untouched.
2. Config edits (two Haiku overrides to Sonnet, `ai_integration_phase` and `api_coverage_gate` false, `nyquist_validation` false). Default: keep config; rely on lint, orchestrator adjudication and dispositions (higher prompt risk).
3. Adopt the section 7 dispositions into AUTONOMY.md. Default: adopt only rows choosing among non-stop options; stops unchanged.
4. Pre-authorize one additive ABI 1.1 amendment. Default: no `core/include` change in v1.3.
5. D4, D5 before launch. Default: no new copy allowlist, no oracle, roadmap fallback.

## 11. Unverified for planning

- Savings from changes 1 and 3; whether any claim text depends on the full removal sweep.
- Licences, contact addresses and buildability of libdragon rspq/rdpq/mixer with the pinned Binutils (nothing fetched).
- Whether the AI-keyword match is whole-word, and how manual mode renders it under autonomous; `api_coverage_gate` firing on a corpus integration.
- Whether an Expansion Pak profile would be added to the existing state matrices.
- I did not re-read smart-discuss or complete-milestone prompts in full; the v1.2 lens covered them.
- No builds or tests were run. Hosted timings come from `gh run view` of runs 45939090179 and 45937541960.
