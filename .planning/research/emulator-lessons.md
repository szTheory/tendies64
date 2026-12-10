# Cross-emulator lessons (second brain) — 2026-12-09

Source: read-only fan-out across sibling projects in `~/projects`, four lenses:
N64-adjacent (`libfuturo`, `console-ecosystem`), small/mid emulators
(`nesturbator`, `gabbaboy`, `chip8go`, `lynxplosion`), complex consoles
(`gamecubicle`, `virtuasaturn`, `dreamblast`, `superfriendo`), and
recompilation (`earthbound-recomp`, `oddytwo`).

Re-read this before planning a phase that adds device behavior, changes a
digest, or builds an evidence harness. Ranked by how much it would have saved
this project during the Phase 17 boot-chain work.

---

## 1. A refusal is a typed, preflighted, atomic event — never a generic error
All four lenses converge here. `libfuturo` splits `LF_INVALID_ARGUMENT` /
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
status codes append-only; errors change no state. The `chip8go` counterexample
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
`virtuasaturn/.planning/wiki/emulator-lessons-2026-12.md` already distils
cross-project lessons including Tendies64; read it before the next milestone.
