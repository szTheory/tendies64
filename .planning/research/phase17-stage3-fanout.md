# Phase 17: stage3-entry fan-out synthesis (2026-12-09)

Four independent lenses (repo evidence, N64 architecture, core scope, adversarial)
plus a direct evidence check. Written to unblock the attempt-08 stop.

## Agreed facts (all lenses)
- `0xB0001040` is the KSEG1 uncached alias of cartridge ROM offset `0x1040`
  (physical `0x10001040`, PI Domain 1). Confirmed by n64brew memory map and Ultra64 manual.
- Stock libdragon `ipl3_prod.ld:38` deliberately links `.text.stage23` to RUN from cart:
  `0xB0001040 : AT ( 0xA4001040 )`. The `AT()` value is a file-offset device so
  `objcopy -O binary` lays the section at offset `0x1040`; it is NOT a copy destination.
  `0xA4001040` physically aliases SP IMEM+0x40 and nothing copies there.
- `loader.c:263-264` states stage3 "runs directly from ROM"; disassembly shows
  `lui v0,0xb000; addiu v0,0x1040; jalr v0` at `0xb00013d0`.
- The bytes are present: ROM offset `0x1040` is `3c03a480...`, matching the reported opcode.
- **Cartridge CPU reads are already implemented** in the core:
  `decode_region` returns `T64_BUS_REGION_CARTRIDGE` for `0x10000000..0x1fc00000`
  (`core/t64_bus.c:181-183`), `region_bytes` serves them (`:305-312`), and I-cache and
  D-cache both have cartridge backing (`core/t64_cache.c:52-70,104-111`).
  So "add cart CPU reads" is ~0 LOC of speculative work.
- Attempt-08 `first_failure.bus` is a SUCCESSFUL `read32` at physical `0x10001040`
  returning `0x3c03a480`. A refused fetch could not produce that record.

## Conclusion: the reported stop is not a core cart refusal
`first_failure.tick` = 1,114,649 but the run's `guest_ticks` = 1,114,655, and the child
report carries **no** core stop reason/pc. The machine advanced six ticks past the
recorded failure, so the core did not stop at `0xB0001040`. `stop_kind:"unsupported"` is
synthesized by `observer_finish` (`runner/t64_phase17_observe.c:675-683`) from *any*
observer failure.

Two candidates for the real condition, possibly both true:
1. **Observer defect.** The stage3 milestone requires `saw_decompress_call` pinned to
   `0xb00014ec` — a cart LINK address. Stage 2 runs relocated at `0x803ffb78`, so that
   `jalr` retires at `~0x803fff14`. The comparison can never match
   (`runner/t64_phase17_observe.c:444-446`).
2. **PIF RAM refusal.** `sw v1,0x7fc(v0)` at ROM `0x1058` targets `0xbfc007fc` →
   physical `0x1fc007fc`, inside the PIF window that `decode_region` maps to
   `UNSUPPORTED` for every profile (`core/t64_bus.c:172-177`, pinned by `test_bus.c:274-275`).

## Recommendations
1. Do NOT add cartridge-region CPU reads. Already implemented; adding would be
   speculative and fails CORE-08's "first observed refusal" precondition.
2. Treat `stop_kind:"unsupported"` from this observer as unreliable. The observer must
   distinguish "milestone not recognized" from "core stopped".
3. Fix the observer's stage3 recognition: derive the relocated decompress-call PC
   (`0x803ffb78 + (0xb00014ec - 0xb0001150)` = `0x803fff14`) or identify the call by
   fingerprint, and re-verify the embedded-ELF digest gate.
4. Record the core's actual terminal stop (`t64_machine_cpu_stop_detail`) in the phase17
   child report at finalize. The generic path already does this
   (`runner/t64_real.c:1904-1922`); the phase17 path omits it (`:2510-2523`).
5. If the real refusal is PIF RAM: that is a legitimate CORE-08 trigger. ~50-150 LOC,
   reusing the SI `pif_ram` model where possible (`core/t64_si.c:223-228`), gated by
   profile id+hash — NOT the 14/22/27 tuple, which is shared with the whole si-v3 family
   (`is_phase17_profile`, `core/t64_machine.c:1702-1725`).
6. Preserve digest invariants: the trace ring is not hashed and read-only regions add no
   state, so shipped-profile digests are stable; the 29-profile sweep must stay
   `differences: 0`. Note cart fetches emit BUS_READ32 into a 256-record ring — trace
   saturation risk for the observer.
7. Tick model: cart fetch is uncached PI (two halfword reads). Do not silently charge it
   as 1 tick; that would change what the sealed bound means.

## Cheapest decisive experiment (attempt-09, diagnostic only, no core change)
Record the core stop detail + drain the trace ring around the terminal stop. That
distinguishes an observer misclassification from a real PIF-window refusal.

## Evidence annotation error
`docs/evidence/phase17-attempt-08.json` labels decimal `268439616` as `0x10000840`;
it is `0x10001040`.
