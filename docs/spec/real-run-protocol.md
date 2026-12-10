# `t64.real-run` v1 protocol

## Purpose and authority

This protocol records one bounded local guest run. It is separate from
[`t64.result` v1/v2](result-protocol.md): it does not change those schemas,
their parser, or their meanings. The normalized child report records facts
available to the runner. The supervisor report adds process and watchdog
observations and a guest verdict. The child cannot assert a pass.

The caller supplies a sealed expected contract to the parser and writer. It
pins every identity value, the guest and wall limits, an independently authored
transcript byte string and its SHA-256, the first seven boot-stage values, and
the completion PC, opcode and BREAK code. The library hashes the caller's
expected transcript and checks the supplied digest before accepting any
report. SHA-256 establishes byte identity; it does not establish rights or
provenance.

The supervisor must calculate `guest.log_bytes` and `guest.log_sha256` from its
own capture, independently of the child report. A Plan 06 supervisor may report
a guest pass only after its captured bytes match the sealed expected transcript
exactly and the parsed child observations satisfy this protocol. A child-supplied
digest alone is never pass evidence.

## Encoding and bounds

Both records are UTF-8 canonical JSON: object keys sort in unsigned byte order,
there is no insignificant whitespace, and exactly one LF terminates the
record. The parser rejects noncanonical encodings, malformed UTF-8, duplicate
keys, unknown keys, missing keys, and any input longer than 8192 bytes before
JSON parsing. Every unsigned 64-bit counter is a JSON string in canonical
`0|[1-9][0-9]*` form and must fit u64. Schema versions are JSON integer `1`.
Digests are exactly 64 lowercase hexadecimal characters. PCs are 16 lowercase
hex characters; instruction words and opcodes are 8 lowercase hex characters.

The pinned qualifying limits are `guest_ticks="600000"` and
`wall_ms="30000"`. A local nonqualifying run may use a smaller positive guest
bound only when the caller explicitly allows that bound, or, for a local
diagnostic measurement only, a larger guest bound up to `4000000` only when the
caller explicitly allows that longer nonqualifying bound. Every nonqualifying
run still uses the independent 30,000 ms wall limit and is never pass-eligible;
a shorter or longer nonqualifying run cannot pass.

## Shared identity

`identity` is a closed object with exactly these required fields:

| Field | Meaning |
|---|---|
| `binding_sha256` | Phase 17 sealed ROM/build binding digest |
| `boot_policy_sha256` | Exact boot-policy digest |
| `core_build_sha256` | Core build identity digest |
| `core_source_sha256` | Core source identity digest |
| `input_sha256` | Exact input-schedule digest |
| `profile_id` | Exact machine profile identifier, `[A-Za-z0-9._-]{1,64}` |
| `profile_sha256` | Exact profile digest |
| `rom_sha256` | Exact ROM content digest |
| `runner_build_sha256` | Runner/supervisor build identity digest |
| `runner_source_sha256` | Runner/supervisor source identity digest |

Each field must equal the corresponding value in the caller's expected
contract. None is nullable, including on a valid prelaunch refusal: the
attempted identity comes from the sealed invocation, while progress remains
zero.

## Child report: `t64.real-run-child` version 1

The child report has exactly the following top-level members:

```json
{"guest":{"completion":null,"first_failure":null,"log_bytes":"23","log_sha256":"…64 lowercase hex…","stop_kind":"break"},"guest_bound":"600000","identity":{},"progress":{},"schema":"t64.real-run-child","schema_version":1}
```

`guest` has the five preserved keys `completion`, `first_failure`,
`log_bytes`, `log_sha256`, and `stop_kind`, plus the allowed-but-optional
`core_stop`. `first_failure` is required and is `null` when no observer
failure was recorded, including a successful pass and host outcomes where guest
progress is unavailable. Otherwise it is a bounded object with exactly these
members:

```json
{"bus":{"address":"73400332","kind":"write32","value":"1159"},"cause":"36","dma":{"cart_address":"1048576","dram_address":"0","length_register":"1159"},"epc":"ffffffff80001230","kind":"completion-exception-mismatch","opcode":"0000000d","pc":"ffffffff80001230","tick":"5"}
```

The `kind` is one of `first-retirement-mismatch`, `stage2-dma-mismatch`,
`completion-exception-mismatch`, `completion-instruction-mismatch`,
`trace-lost`, `guest-bound`, `unsupported-execution`, or
`observer-invariant`. `tick` is a canonical u64 string. The `pc`, `opcode`,
and `epc` fields are null or fixed-width lowercase hex strings. `cause` is null
or a u32 represented as a canonical decimal string. `bus` is null or an object
with a `read32` or `write32` `kind` and the observed u32 `address` and `value`.
`dma` is null or an object. The three legacy keys `cart_address`,
`dram_address`, and `length_register` are required, and each value is
independently nullable; a non-null value is a u32 decimal string and
`length_register` preserves the raw PI register word, not an inferred transfer
size. Null means that the observer had no value for that field. The additive
PI-completion diagnostic adds the allowed-but-optional keys `step`,
`transfer_unavailable`, `transfer_sha256`, and `expected_sha256`. The additive
ordered-trace diagnostic adds the allowed-but-optional keys `step_log`,
`step_log_overflow`, and `pi_range_read_count`: `step_log` is a bounded
printable-ASCII string of `TICK|KIND|ADDR|VAL|FROM|TO` entries joined by `;`
(at most 2048 bytes), `step_log_overflow` is `0` or `1`, and
`pi_range_read_count` is a u64 decimal string. The additive ordered SP-trace
diagnostic adds the allowed-but-optional keys `sp_step_log`,
`sp_step_log_overflow`, and `sp_range_read_count` inside the same `dma` object:
`sp_step_log` is a bounded printable-ASCII string of six-field
`TICK|KIND|ADDR|VAL|0|0` entries joined by `;` (at most 1536 bytes), matching the
PI writer shape with zero from/to fields. The kinds are `w`/`R` for SP register
writes/reads, `i`/`c`/`p`/`x` for SP issue/complete/promote/drop, and `r` for an
SP refusal carrying the register offset as ADDR and the refusal status as VAL.
The log is a bounded tail: when it is full, older entries are dropped so the
newest entries survive. `sp_range_read_count` counts every SP-range read,
`sp_step_log` records only the first such read, and `sp_step_log_overflow` is
`0` or `1`, `1` when one or more older entries were dropped to retain the tail
of the log. `sp_range_read_count` is a u64 decimal
string. A report that omits any additive key is accepted; when `sp_step_log` is
present, `sp_step_log_overflow` and `sp_range_read_count` must also be present,
and the log must contain only printable ASCII (0x20..0x7e). Objects still reject
unknown keys or missing required keys. The record is bounded by the same
8192-byte report limit.

The observer records the earliest known mismatch and never replaces it with a
later event. It includes CPU retirement, Cause/EPC, bus read/write, and PI
register values when those facts were available. These details explain a nonpass result;
they do not change `stop_kind`, host status, or guest verdict. Only this local
Phase 17 result protocol is extended. The separate `t64.result` v1/v2 records
and the core v2 ABI are unchanged. The local strict reader requires
`first_failure`, so pre-extension local v1 reports are not accepted.

`completion` is null or `{ "break_code": "13", "opcode": "000d000d",
"pc": "ffffffff80001234", "tick": "53" }` with the pinned values supplied
by the caller. `stop_kind` is one of `none`, `guest-bound`, `break`,
`unsupported`, `output-overflow`, or `observer-error`. `refused` is reserved for
the supervisor's valid prelaunch branch and is not a child observation.
`observer-error` means the observer failed to validate the run; it is never
pass-eligible and is documented with `first_failure` and `core_stop`
below. A report that omits `core_stop`, or carries it as null, is accepted.

`core_stop` is an allowed-but-optional object that records the machine's
authoritative terminal stop independently of the observer's validation
outcome. When present and non-null it has exactly these members:

| Field | Meaning |
|---|---|
| `reason` | required; one of `bound`, `instruction-count`, `frame-event-count`, `halt`, `quiescent`, `resource-limit`, `cpu-unsupported`, or `guest-completion` |
| `tick` | required; the stop tick as a canonical u64 string |
| `retired` | required; the retired-instruction count as a canonical u64 string |
| `pc` | nullable; when non-null, 16 lowercase hex characters |
| `opcode` | nullable; when non-null, 8 lowercase hex characters |

An observer validation failure (`observer-error`) records the same stop via
`core_stop` so a reader can separate the two facts; a genuine core terminal
stop records `core_stop` and maps `stop_kind` from the core reason
(`guest-bound`, `unsupported`, or `break`). A `core_stop` that carried an
unknown reason name, a missing required member, or a malformed `pc`/`opcode`
is rejected. A `stop_kind` of `observer-error` requires a present
`first_failure` and can never reach a pass verdict.

For the Phase 17 font-free guest, the authored assembly in
`fixtures/phase16/guest.c` says `break 13`; the exact build record in
`docs/evidence/phase16-guest-build.md` pins the disassembly at
`0xffffffff8000e9a8` to word `000d000d` (`break 0xd`). In this
report, `break_code="13"` names that authored assembler operand. It is not the
CPU exception code. In this pinned assembler encoding, operand 13 occupies
word bits 25:16 and BREAK funct `0x0d` occupies the low six bits, so
`(13 << 16) | 0x0d` is `0x000d000d`. `core/t64_cpu.c` recognizes BREAK by the
low funct and enters exception code 9; `core/t64_exception.c` therefore writes
Cause.ExcCode as `9 << 2` (`0x24`) and records EPC with BD clear for this
non-delay-slot case.
The Phase 17 observer requires the paired exception and exception-state trace
records, the pinned EPC and Cause fields, and a bus read that fetches the exact
`000d000d` instruction. The binding's code/opcode pair alone cannot produce a
completion observation.

`progress` is null when the child cannot provide verified progress. Otherwise
it is a closed object with `guest_ticks`, `milestones`, `retired`, and
`trace_lost`. Milestone ticks are nondecreasing, no later than `guest_ticks`,
and stage names are unique and ordered. There are at most eight milestones.
`retired` cannot exceed `guest_ticks`.
An incomplete sequence is valid nonpass evidence; only the supervisor parser
requires all eight in order for pass.

Each milestone has `name`, `pc`, and `tick`. Four discriminants require extra
fields; all other discriminants reject them:

| `name` | Additional required fields |
|---|---|
| `prepared-ipl3-entry` | none |
| `ipl3-first-retire` | `instruction`, one 8-digit lowercase hex word |
| `stage2-dma` | `cart_address`, `dram_address`, and positive `length`; canonical u64 strings, addresses at most 32 bits and length at most 64 MiB |
| `stage2-entry` | none |
| `embedded-elf-load` | `elf_sha256`, a lowercase SHA-256 digest |
| `stage3-entry` | none |
| `elf-entry` | none |
| `completion-break` | `break_code`, `opcode`; the PC and tick are the shared event fields |

For a qualifying pass, the caller's expected contract also pins the `pc` of
each of the first seven milestones, the first-retired instruction, all three
stage 2 DMA values, and the embedded ELF load digest. These values come from
the exact sealed boot binding and independently reviewed boot evidence. The
observed ticks remain run facts. A child and supervisor that repeat the same
syntactically valid but unexpected milestone values cannot produce pass.
Partial nonpass reports may retain reached observations without matching all
the expected milestones.

When `completion` is present, exactly one final `completion-break` milestone
must match its PC, tick, opcode, and BREAK code. A `break` stop requires that
completion record; other stop kinds cannot claim one.

## Supervisor report: `t64.real-run` version 1

The supervisor report has exactly `guest`, `host`, `identity`, `limits`,
`progress`, `schema`, and `schema_version`. `identity` has the shared form.
`limits` is exactly `{ "guest_ticks": u64-string, "qualifying": boolean,
"wall_ms": u64-string }` and must match the caller's expected contract.
`progress` has the child's form and meaning. `guest` adds `verdict` to the
child guest object, including the same `first_failure`; it is one of
`not-observed`, `pass`, `fail`, or `timeout`.

`host` has exactly `child_exit`, `child_signal`, `report_valid`, and `status`.
Exit and signal are null when unobserved and otherwise canonical u64 strings;
they cannot both be present. `report_valid` means the normalized child report
was parsed and validated, independently of whether the child process exited
successfully. When it is true, the C outer reader and writer require the
companion child report bytes and compare its identity, progress, milestones,
stop, completion, and first-failure details with the supervisor envelope. A
pass also requires the child's log claim, supervisor capture, and expected
transcript pin to agree.
`status` is one of `ok`, `refused`, `wall-timeout`, `child-exit`,
`invalid-report`, `output-overflow`, or `io-error`.

| Host status | Required consistency |
|---|---|
| `ok` | A valid child report and observed exit 0; a guest timeout is allowed here and is distinct from the wall watchdog. |
| `refused` | No child process observation or valid child report; `not-observed`/`refused`, known zero counters, no milestones, no output, no completion. |
| `wall-timeout` | Invalid/unavailable child report, nonzero observed signal, unknown progress, and `not-observed`/`none`. |
| `child-exit` | Nonzero exit or signal. A separately validated child report may retain progress, but its verdict must be `fail`; otherwise progress and guest observations are unknown. |
| `invalid-report` | No valid report or progress; guest verdict is `not-observed`. An observed normal exit may be recorded. |
| `output-overflow` | Valid report and exit 0 with known progress; guest verdict is `fail` and stop is `output-overflow`. |
| `io-error` | No valid report or process observation; progress and guest observations are unknown. |

Unknown progress is represented only as `progress: null`; its counters and
milestones are not inferred. The supervisor can still retain partial bytes it
captured before a timeout or child failure. The C outer `read` and `write`
interfaces require both the captured byte span and, when `report_valid` is
true, the companion child report. They compare the capture's length and
SHA-256 with `guest`, so a report cannot validate by repeating its own digest.
For an explicit valid refusal, progress is an object containing zero
ticks, zero retired instructions, `trace_lost: false`, and an empty milestone
list; the refusal also has empty captured output and the SHA-256 of zero bytes.

## Guest verdict and pass rule

`timeout` is a valid guest observation only when host status is `ok`, the child
report is valid, progress is known, `stop_kind` is `guest-bound`, observed
ticks equal the guest bound, and no completion is present. It is never a wall
timeout.

`pass` is accepted only when all of these hold:

1. All ten identity fields and both limits exactly match the caller's sealed
   expected contract. A nonqualifying shorter or longer bound — including a
   diagnostic measurement — is never pass-eligible.
2. Host status is `ok`, the child report is valid, and the observed child exit
   is zero with no signal.
3. Progress is known, has no lost trace, stays within the guest bound, and has
   exactly these eight milestones in order: `prepared-ipl3-entry`,
   `ipl3-first-retire`, `stage2-dma`, `stage2-entry`, `embedded-elf-load`,
   `stage3-entry`, `elf-entry`, `completion-break`.
4. The first seven milestone PCs and their route-specific instruction, DMA,
   and embedded ELF values match the caller's sealed expectations. Guest stop
   is `break`; its completion PC, opcode, BREAK code, and tick match the
   expected contract and the final milestone. `first_failure` is `null`. The
   completion and observed guest ticks are within the bound.
5. Supervisor-captured log byte count and SHA-256 match the independently
   authored expected transcript. The expected transcript SHA is recomputed by
   the library; the caller must recompute the observed digest from its capture.

Thus a missing/reordered milestone, trace loss, wrong input or identity,
wrong/missing completion, transcript mismatch, guest timeout, wall timeout,
refusal, invalid child, abnormal exit, output overflow, or host I/O error cannot
produce pass. The library provides bounded serialization and validation only;
it does not launch a process, read a ROM, execute a guest, or advance machine
state.
