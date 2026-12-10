# Cross-emulator lessons (second brain) — 2026-12-09

Source: read-only fan-out across the owner's other emulator projects, four
lenses: N64-adjacent adapter work, small/mid console cores, complex console
cores, and recompilation approaches. Project identities are deliberately not
named here.

Re-read this before planning a phase that adds device behavior, changes a
digest, or builds an evidence harness. Ranked by how much it would have saved
this project during the Phase 17 boot-chain work.

---

## 1. A refusal is a typed, preflighted, atomic event — never a generic error
All four lenses converge here. One adapter contract splits `LF_INVALID_ARGUMENT` /
`LF_UNSUPPORTED` / `LF_LIMIT_EXCEEDED` / `LF_RESOURCE_EXHAUSTED` and requires a
documented postcondition per status. VirtuaSaturn's SCU distinguishes
`SCU_UNADMITTED` / `SCU_ACCESS_WIDTH` / `SCU_WRITE_PROTECTED` /
`SCU_UNIMPLEMENTED`, validate-then-mutate, device state untouched.
Lynxplosion keeps a refusal ring and documents that a repeated call at the
same request consumes nothing.

**Why it matters here.** Phase 17 spent six cycles reconstructing *why* a
opaque `T64_STATUS_BUS_DEVICE_REFUSED` fired. A typed refusal at the device
seam would have answered it in one run.

**Apply.** At each new device window, preflight and return a stable sub-reason
carrying `{pc, physical address, access kind, value}` before any latch
mutates. The first refusal must be repeatable and leave the machine
byte-identical.

## 2. Model the narrowest shape the observed guest actually uses
Dreamcast's entire "DMA" is one fixed Maple descriptor with a hard-coded
validation, refusing everything else. VirtuaSaturn marks SCU DMA *not
modelled* and substitutes a single 4-byte copy on a diagnostic profile.
GameCube records the first unsupported operation and shrinks the guest rather
than faking a service.

**Apply.** For SP DMA: latch the three registers, bounds-check the span, copy,
set completion, count a refusal on a bad span. No descriptor chains, no RSP
instruction execution, no queue arbitration — unless a reachable refusal
proves they are needed.

## 3. Keep an explicit capability envelope with a stated reopening condition
SuperFriendo's `docs/capability-envelope.md` lists each unmodelled boundary as
`not_tested` with the exact named guest/profile that would reopen it.
VirtuaSaturn keeps a committed first-failing-run ledger.

**Apply.** One row per unmodelled boundary (address/register, current typed
refusal, reopening condition). SP DMA, PIF ROM fetch, and cart in-place
execute are rows. This converts "the guest hit it" from an incident into a
checklist lookup — the mechanical form of CORE-08.

## 4. A digest is a declared field ledger, not "hash the struct"
Lynx and GabbaBoy both use a versioned, fixed-order, little-endian stream with
an explicit include/exclude ledger; Nesturbator keeps one shared key list for
writer, comparator and self-test. EarthBound goes further: layered per-domain
subhashes (CPU / PPU / APU / DMA / controllers) so a mismatch names the
subsystem.

**Apply.** Write `docs/state-fields.md` + a machine-checked ledger that fails
on doc/code divergence. Domain-tag the digest. Decide explicitly whether
in-flight DMA descriptors, RSP latches, PIF RAM bytes and MI latches are in —
these are the fields people forget.

## 5. Pin digests with a write-once ledger and a reverse-apply check
GabbaBoy's baseline has **no update mode**: a change lands in a dedicated
`baseline:` commit touching nothing under `src/`; every changed line needs a
row with old/new value, reason, evidence class and approver; the checker
reverse-applies the rows and must reproduce the frozen hash.

**Apply.** Same protocol for `t64` canonical digests. Pin power-on,
post-PIF, first-cart-instruction, first-DMA-complete and per-frame digests.
Without this, "rebaseline the hash" becomes the default and the evidence
value collapses.

## 6. Determinism tests must be able to fail
Five controls used across the siblings: (1) same binary, two processes,
identical digest; (2) flip one input byte / seed / cycle count and require the
digest to *change* (sensitivity — proves equality is not vacuous); (3) edit one
pinned digit and require the comparator to reject it; (4) restore a checkpoint
into an instance poisoned with `0xA5` so an unserialized field shows; (5)
interleave two instances at different boot stages to catch shared state.

Also: chunk-invariance — run N cycles monolithically vs in irregular slices,
require identical state. Oddytwo proves this as an API property.

**Apply.** Add all five plus chunk-invariance. Label digests
"repeatability, not accuracy" wherever they are printed.

## 7. Oracle-first; never regenerate the expected value from the system under test
EarthBound commits the reference before the engine first runs against it and
records "no constant was changed after seeing this result". GameCube commits
the independent literal oracle and its generator before product code. Libfuturo:
"an observed value is never copied into the oracle."

**Apply.** Author every new expected digest/refusal from documentation or
pinned source, commit it, then run. On mismatch: keep the claim at its prior
confidence and change the implementation — not the expectation — unless a new
independent source justifies it.

## 8. Evidence machinery can eat the project
Libfuturo's adversarial review: retain only identity fields that drive a
concrete compatibility or diagnostic decision — apply a "field → caller branch
or check" test. Console-ecosystem: "evidence machinery can consume the work it
is meant to protect."

**Apply.** For each new diagnostic field, name the refusing operation or caller
branch it guards. If there is none, do not add it.

## 9. Declare the startup tier and tag every boot value with a provenance class
No sibling claims firmware boot it did not do. GabbaBoy is explicitly bootless
with a `post_boot[]` table where every cell is `HW_TEST | PANDOCS | ORACLE |
POLICY | HEADER_DERIVED`, and a checker parses the doc. SuperFriendo
clean-rooms the SPC700 IPL from the documented protocol, labelled "not
byte-equivalent, no Nintendo bytes". Lynx declares `startup_tier = A` and that
it is not power-on evidence.

**Apply.** Add `startup_tier` to `t64_get_info` (`hle_pif` / `open_ipl3` /
`direct_cart_entry`) and print it from the runner. A PIF RAM *window* is a
modelled device, not PIF firmware — never let it imply cold-console boot.

## 10. Refuse before mutating; a rejected operation leaves prior state usable
Universal. Lynx validates the whole BS93 object before touching the instance;
Nesturbator validates and swaps pointers only after success; GabbaBoy refuses
restore before parsing the body, leaving the destination untouched.

**Apply.** Preflight admission against the profile descriptor before mutating
machine state. If a new path cannot be made non-mutating yet, gate it behind a
new profile and return unsupported elsewhere rather than weakening the old
contract.

## 11. Capabilities are profile flags, not scattered string compares
GameCube holds one descriptor row per profile with capability bits; behavior
reads the flags, never the profile id. A new profile adds exactly one
observable boundary on the previous.

**Apply.** Derive capability flags once at create and have the device read the
flag. Add SP-DMA capability on a **new** profile revision (new hash,
`revises:` pointer, same-commit fan-out to every pinned expectation), leaving
`...-v1` and its digests untouched.

## 12. Core hygiene worth copying
No I/O or allocation in the core; caller-owned buffers; every public struct
begins with a size; integer-only timing (a no-float text scan in CI); output
buffers must not alias the instance; ABI version separate from release;
status codes append-only; errors change no state. One small-core counterexample
shows the cost of skipping this: panics in the core, an off-by-one bounds
check, an unseeded global RNG, and arithmetic bugs that survive because the
tests assert the wrong variable.

---

## Immediate application to Phase 17 (the SP_DMA stop)

1. **Split the refusal.** Give the SP device typed sub-reasons
   (`SP_QUEUE_FULL`, `SP_SPAN_INVALID`, `SP_RSP_NOT_ADMITTED`,
   `SP_ACCESS_WIDTH`, `SP_UNADMITTED`) preflighted before any register latches.
   Attempt 11 would then read the cause directly instead of reconstructing it
   from an ordered trace. This is the single highest-leverage change.
2. **Model the narrow shape only** if the trace confirms the DMEM clear: one
   memory-row transfer, no RSP execution.
3. **Put the capability on a new profile revision**, not a change to `-v1`.
4. **Keep the SP trace as observation**, separate from the digest, and give it
   a mutation control that proves it can fail.
5. **If the answer is RSP microcode**, stop and open a scope conversation —
   do not stub a service to advance the boot chain.

## Also worth importing
A sibling project keeps a living cross-project lessons wiki that already
includes Tendies64; the owner can point to it directly.

---

# Owner-supplied cross-project advice, 2026-12-09 — verified dispositions

Provenance: owner passed a read-only meta-analysis of ~20 sibling emulator
projects. Verified against this repo's git and planning records by three
read-only subagent lenses the same day. Recorded as hypotheses checked, not as
authority.

## Confirmed (with evidence)
- **Documentation dominates.** 923 `docs` vs 353 `feat` commits all-time
  (~2.6x). ~52% of the last 30 days' commits touch `.planning/`; the five most
  frequently changed non-source files are STATE.md (310), ROADMAP.md (299),
  docs/ci-reviews/LOG.md (104), AUTONOMY.md (57), a PIN-IMPACT.md (46).
- **No release ever shipped.** `git tag` has only three lightweight phase-09
  tags; no version tags, no dist/release dirs. v1.0–v1.3 audits say so
  explicitly.
- **Phase 17 is 28 plans against a 15-plan cap**, with no recorded exception
  (AUTONOMY.md:601, ROADMAP.md:259 G5).
- **STATE.md contradicts itself**: "25 of 25" vs 28 plan files; "20 executed
  plans" vs 36 planned; status simultaneously `verifying`, `EXECUTING` and
  "Plan 17-27 halted".
- **192 unpushed commits.** origin/main was last pushed at the v1.3 close
  (2026-12-02); all of Phase 16 and 17 is local-only.
- **Test code is ~3.7x production source** (139,994 vs 67,421 lines);
  `scripts/` alone is 83k lines.
- **`build/` is 37 GB** (private-base-diagnostic 20G, gate 5.1G). Gitignored.
- **The full gate has in fact been red.** It stops at `test-inventory`:
  "unexpected test: runner.real-run-v1". `scripts/check-test-inventory.sh`
  registers phases 01–15 only; no Phase 16 or 17 names were ever added. The
  "green gate" cited in earlier summaries did not include v1.4 tests.
- **Stale worktree** in a leftover /tmp worktree (detached, 2026-12-09).

## Adopted
1. **End with something visible.** After the current boot path reaches the ELF
   entry, pivot to a human-visible result before more qualification ceremony.
2. **Diagnosis lane.** Keep bounded local runs as the fast diagnostic lane;
   do not require a rights-clean evidence bundle for every investigation.
3. **Log the last N events, not the first N.** 17-27 already converted the SP
   log to a bounded tail ring with a drop counter — adopt the same shape for
   any future observer log.
4. **Real-time budget.** Set an explicit throughput target and measure it;
   current rate is ~0.1x real time with the observer attached.
5. **Process brakes.** Cap evidence ceremony; fix inside the step rather than
   spawning a prerequisite plan (already applied once: the `real_run_parse_bound`
   guard was fixed directly instead of planning a cycle).
6. **Hygiene.** Push (owner decides when), prune the 37 GB build tree, remove
   the stale worktree, reconcile STATE.md counts.

## Adapted
- **Claim ladder / evidence tiers** — already present in spirit
  (typed refusal, `first_failure`/`core_stop`, 29-profile digest sweep). Keep,
  but stop letting the ladder drive plan count.
- **Adapter fit** — the pinned upstream checkout has moved; refresh the fit
  document before trusting it. Prototype a thin adapter on the authored ROM
  once the boot path is visible.

## Rejected / not applicable
- **"Use released reference-emulator binaries as oracles."** Conflicts with
  this project's provenance rules for anything evidential; acceptable only as
  an uncommitted triage aid.
- **"Ban attempt quotas / qualification campaigns" wholesale** — the bounded
  local-run discipline is working; what needs to stop is *plan per attempt*,
  not measurement.

## Not verified
- Perf figures (0.09–0.13x real time) were not independently measured here.
- The sibling projects' internal claims were not audited; only this repo's
  facts were checked.

## Immediate blocker at time of writing
`scripts/gate.sh` fails at `test-inventory` because Phase 16/17 CTest names
were never registered in `scripts/check-test-inventory.sh`. This is
pre-existing and unrelated to the SP zero-read work, but it means the gate
cannot pass until the inventory is extended for v1.4.

## Owner-supplied cross-project advice, 2026-12-10 — verified on-track check

Provenance: owner-supplied follow-up meta-analysis (outside read of planning
records and git history only). Every countable claim was re-checked against
this repo on 2026-12-10 and matched; the disposition below is this project's.

Confirmed on re-check: 2 unpushed commits (`origin/main` at `ec3c975`); `build/`
is 1.2 GB; Phase 17 has 28 plans against the 15-plan cap; since 2026-12-09 the
commit mix is 42 docs / 10 feat / 6 fix / 4 test; attempt 11 measured
`guest_ticks=1116477`; the sealed qualifying cap is 600,000 while the
diagnostic ceiling is 2,000,000; the libfuturo fit document is still pinned to
`4177a43e`; the sibling LibFuturo header has since grown from 158 to 355 lines.

High-signal takeaways adopted into future milestone work:
1. **Stop "plan per attempt".** Plan 17-28 is the last per-attempt plan; run
   attempt 12 and any immediate follow-ups under one bounded interactive
   session with the owner's standing local-run authorization, and record one
   outcome record per attempt instead of a new plan. Keep the 15-plan cap
   meaningful by requiring an explicit recorded exception if a phase exceeds
   it; do not let the cap be silently exceeded again.
2. **Prioritise owner-visible output over more qualification ceremony.** The
   Phase 16/17 guest is ISViewer text only; even a Phase 17 pass shows no
   picture. The visible path today is the Phase 12 title fixture in the SDL
   host. Decide the v1.5 "visible output" scope before Phase 18 rather than by
   default.
3. **State performance as a measured number, not an adjective.** Measured
   2026-12-10 with `scripts/perf-baseline.py --runs 3`: qtrace 0.090x and qmix
   0.123x of model time (5.6–7.7M guest ticks/host second) with the observer
   attached, on Darwin arm64 for one build. Quote that range, with the
   harness's own scope caveat, instead of "~0.1x".
4. **Refresh the adapter fit against the current header before prototyping.**
   The LibFuturo API now exposes RGB24 video, S16 audio, bounded work units,
   frame time and snapshots, but still has no N64 profile and no stable ABI;
   the blockers are mostly LibFuturo-side (no N64 profile), not Tendies64-side.

Not reopened: the bounded local-run discipline, the sealed bindings, D1–D8,
the no-tag/no-release rule, and the CORE-08 profile-isolation rule.
