# Phase 13 review: ABI, state, RSP and tracer cluster (plans 13-07 to 13-15, 13-17)

Reviewed head (40-hex): 87b0a929a66e0b18fac51ae05f55553520ca1687
- Phase base: e63e2fbcd01ca3bd828c6741819cf74ae35d4af9 (the parent of the first plan 13-01 commit; the same base as `13-REVIEW-gate-corpus.md`)
- Sweep base: 30bbc90359e7bcc764856058f8ea67581243d888 (`docs/evidence/phase13-bases.txt`)

Method: a history-keeping `git clone --no-hardlinks` of the head under `build/13-review/abi-rsp/src`, with the read-only build
inputs (fixtures, the pinned Binutils install tree, the host-tools record) copied in as `scripts/abi11-scratch-seed.sh --clone`
does. The `--clone` mode itself needs a staged patch to apply and compare goldens; at the reviewed head the amendment is
already committed, so there was no patch and the same steps were done by hand (clone, copy, no regeneration). Step logs and
tracer records are outside the clone tree. Nothing was edited in the shared tree except this record and the close record
(plus the hosted-evidence closure the orchestrator asked for, listed in the verdict); no `ninja -t clean`, no fixture rebuild
and no write in the shared build tree. The gate started when the load average fell to 8.89 (waited 800 s; no limit was
widened). Evidence tier: authored-scope software interface; every digest on the four provisional ids is a regression pin.

## Task 1: full gate in the clone

- `sh scripts/gate.sh` in the clone: `[gate] PASS`, total 137 s (ctest 106 s, `100% tests passed out of 397`, test inventory
  `PASS preset=gate count=397`, core-lint violations 0). The ancestor-dependent tests ran with history.
- LastTest.log copied aside outside the clone. Failing names: none.

## Task 2: ABI, state and registration

1. `git log BASE..HEAD -- core/include`: exactly one commit, 8f2a43a (`feat(abi): additive ABI 1.1 amendment ...`). Its file
   set holds every file the plan names (`t64_machine.h`, `t64_facade.h`, `core/CMakeLists.txt`, `docs/abi/layout.c`,
   `docs/abi/header.sha256`, `docs/abi/FREEZE-CANDIDATE.md`, `docs/abi/provisional-profiles.txt`, `core/t64_machine.c`,
   `docs/spec/api.md`) and also the coupled code, goldens and tests (digest, state, profile and API tests, the profile
   limits and membership lists, the preflight regex and inventory rows, the installed-consumer controls and one STATE.md
   record). The extras are the same-commit companions the amendment needs; no second commit touches the include tree.
2. Diff of that commit on `core/include`: comment text only, the minor define 0 to 1 and one new define
   `T64_STATE_CONTAINER_FORMAT_V3`. No function, struct, status or id macro changed.
3. `ctest -R '^(repo\.abi|repo\.stale|install\.|installed\.|unit\.core\.api\.)'`: 70 matched, 70 passed.
   `install.abi-1.0-consumer` passed (its action runs the two negative controls: a header of minor 1 fails the compile-time
   assertion and a changed byte fails the frozen-header hash). `sh scripts/check-stale-freeze-text.sh`:
   `files=358 findings=0`.
4. `python3 -B scripts/check-provisional-profiles.py --check`: `PASS (29 registered ids, 4 provisional rows)`; the list holds
   the four `-si-v3`, `-e4k`, `-e16k` and `-s32k` ids. No installed header contains the word provisional; the only hit in
   `core/include` is the pre-existing label in `t64_facade.h`, which is an in-tree-only runner header outside the install
   list and outside the freeze record (it carries the label since before the phase base).
5. Digest sweep (`scripts/digest-sweep.py --base <sweep base> --head WORKTREE` with the four new ids as `--head-extra-id`):
   `sweep: 2362 shared lines, 0 differences, 370 head-only lines`.
6. `ctest -R v27`: 12 of 12 passed. `scripts/p10-mutants.py --run` of the six state27 rows: all KILLED
   (`state27-active-end-omit-digest/-export/-import`, `state27-pipe-open-omit-digest/-export/-import`; load at start was
   above 8 while the gate ran, the mutants ran after it finished).
7. Header text: no comment of `t64_machine.h` or `t64_facade.h` names Phase 14 or 15; the review table of the plan 13-09
   SUMMARY still covers the comments; no header text change is needed for Phases 14 and 15.
8. Member re-check table (`docs/spec/state-container.md`): every Phase 13 to 15 behavior of the requirement lines (AUD-05
   start interrupt, mixer, VID-08 pending START and incremental END, VID-09 detached images and NoOp, VID-10 triangle,
   VER-07 export during in-flight DMA through the SP DMA descriptors, tokens and cursor row) has a row; the only new
   members are `dpc_active_end` and `dpc_pipe_open`. No later plan text names a state field the table lacks.
   Observation O-1: the runner admits a state export of state 27 but its state import stays limited to state 25 (the
   document says so). VER-07's import half in Phase 14 needs a core-level or runner import path; that is a surface item for
   the Phase 14 planner, not a missing state member.

## Task 3: RSP behavior, ordering and tracer

1. Ordering by git ancestry (short hashes): the RSP-06 expectations 90138be are an ancestor of the first run in f7e4149
   (`test_rsp_break_resume.c`); the RSP-07 policy and cases 0f47de1 are an ancestor of 07636ea (`test_rsp_dma_beat.c`); the
   tracer expectations commit 3a46b6a is an ancestor of c29b5e2 (`test_queue_tracer.c`). The oracle and expected file were
   added in 3a46b6a and are unchanged since.
2. `git diff --stat BASE HEAD` over `test_rsp_control.c`, `test_sp_dma.c` and every other old-profile RSP test file: empty.
   The 13 `EXPECTED_CORPUS_PATHS` files: none changed since the base. The first 43 manifest entries are equal (json load) to
   the base; 23 rows appended (20 earlier plus the three build-only qtrace ROM rows), none removed or changed.
3. `ctest -R '^(repo\.rsp-no-hle|unit\.core\.rsp\.|unit\.core\.sp\.|unit\.core\.qtrace\.|repo\.qtrace-)'`: 18 matched by
   `ctest -N`, 18 passed (`repo.rsp-no-hle` carries the mutation controls, 15 s).
4. The active-PC exclusion appears in the policy text (`docs/spec/rsp-dma-beat-cases.md`, four lines), REQUIREMENTS RSP-07,
   the ROADMAP Phase 13 criterion 4 (`ACTIVE_IMEM_WRITE` refusal) and the VER-08 limits: each at least once.
5. Every number recorded after a run in `docs/spec/rsp-queue-tracer.md` sits under a line starting `regression pin`
   (six lines: completion tick, stalls, refetch, the two DMEM words, final SIG_MORE, digest); the contract table and the
   oracle carry the basis labels; the break-resume and DMA-beat documents carry their cited, derived and policy labels.
6. The claim wording appears exactly in the tracer document and the refusal ledger; the searches for compatibility and
   accuracy words over the three documents and the ledger find only negations (no libdragon software, game, accuracy or
   hardware compatibility claim).
7. Tracer rerun from scratch in the clone (observer on the three ROMs, run twice): both runs byte-identical per record and
   byte-equal to the gate records; the judge `--check` passes the main record with the regression-pin lines. The earlier-id
   RED (the same ROM on `si-v2-s32k`) still fails at `boot pc: got 0x14, want 0x18` with status 0x3003.
8. `sh scripts/build-ucode.sh --check-tracked`: `no tracked file has a corpus or segment digest`. The word-literal count (the
   local scan words file, eight-hex words, over the 39 non-planning files added since the base) is 0; the e-mail-shaped
   count is 2, both the placeholder `seed@example.invalid` of `scripts/abi11-scratch-seed.sh`, which is not upstream text.
   `sh scripts/pii-scan.sh --tree`: `findings=0`; `sh scripts/rights-scan.sh`: `tree=1624 history=5927 findings=0`.

## Hosted evidence read from run 46799467617 (head 87b0a92, event push, both jobs green)

- GATE-04: inventory selftest step 2 s on gate-macos and 1 s on gate-linux (before: 61 s cold and 73 s warm, 24 s and 14 s),
  controls=5 names=397 (gate) and controls=6 names=399 (asan) on both. Recorded as F-145 in `docs/ci-reviews/LOG.md`.
- UCODE-02: the gate-linux log shows the microcode build (GNU 13.3.0, Linux-built pinned Binutils from a cache hit) and
  `repo.ucode-qualify` and `repo.ucode-build-controls` Passed, the same literal table of six sizes and digests that
  gate-macos passes. The digests are not printed; equality is by the shared table.
- Both rows are CLOSED in `13-CLOSE.md`.
- Docker: the engine answered a 15 s bounded `docker info` (server 29.5.2); the linux-compile and ucode-linux-preprocess
  stages ran or skipped as the preflight section of the SUMMARY states.

## Findings

| id | plan | observed | expected | severity | disposition |
|----|------|----------|----------|----------|-------------|
| R-1 | 13-09 | the coupled commit holds more files than the plan's list (tests, goldens, lists, one STATE.md record) | the listed file set present | info | accepted: superset, one commit, nothing missing |
| R-2 | 13-09 | `t64_facade.h` contains the word PROVISIONAL | no installed header contains it | info | accepted: in-tree-only header, outside the install list, label older than the base |
| R-3 | 13-10 | runner state import limited to state 25 | VER-07 needs import during in-flight DMA in Phase 14 | low | accepted limit: recorded for the Phase 14 planner (item 5 below) |
| R-4 | 13-16 | `--clone` mode needs a patch; none exists for a committed head | scratch clone with history | info | accepted: same steps done by hand, recorded in the method |

## Verdict

no real defect. Hosted evidence for GATE-04 and UCODE-02 was read from the job logs of run 46799467617 and recorded in
`13-CLOSE.md`; API-08 is completed by this plan's review (one coupled commit, 0-difference sweep, version-pin and consumer
tests green).

## ORCHESTRATOR-ONLY post-push items (not executor tasks)

1. PENDING: push and the hosted gate-macos and gate-linux pair for the final Phase 13 head (run 46799467617 covers 87b0a92,
   before the review and close records); one rerun of the same head allowed, a second failure gets a numbered fix plan.
2. PENDING (GATE-04, now CLOSED in `13-CLOSE.md` from run 46799467617): nothing further owed; the F-145 row is the record.
3. PENDING (UCODE-02, now CLOSED in `13-CLOSE.md` from run 46799467617): nothing further owed.
4. PENDING: the first real Docker hang, if one occurs, against the 15 s silence rule (none observed here).
5. PENDING: milestone notes for the Phase 14 and 15 planners: Phase 15 reserves about three RSP plans (ledger slots P15-A to
   P15-C); a Phase 15 wave-base file under `docs/evidence` must join the milestone qualifier's excluded files; Phase 14
   starts overlay loading and needs the observed ledger of plan 13-15 (two closed IMEM-destination rows); runner import of
   state 27 is needed for VER-07; every pin on the provisional ids is re-recorded as behavior lands.
