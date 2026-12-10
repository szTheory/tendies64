# Tendies64 profile limits

## Current named profile

`ntsc-cart-4m-skeleton` is a deterministic model target. Its descriptor names a
NUS-CPU-03 console target as **unqualified**, NTSC and US region, cartridge
media, 4 MiB RDRAM, no expansion, no peripherals and no save device. Its
`hle-pif+open-ipl3` boot route records intended ownership; boot is
unimplemented.

The descriptor sets `GuestTick` to one model RSP-cycle unit, a CPU:RSP ratio of
1:1 and a synchronization quantum of one model tick. These are selected model
units, not measured clock rates. The timing tier is `skeleton-atomic`, event
ordering is `fifo-v1`, and the named PI/SP policies are
`pi_dma_skeleton_v1` and `sp_dma_skeleton_v1`. Candidate durations are
`1 + N/2` model ticks for PI and `12 + payload/8` model RSP cycles for SP.
They do not model cycle-accurate arbitration or progressive DMA visibility.

The profile descriptor also records the 4 KiB to 64 MiB raw image bounds,
256-entry event queue, 64-bit event sequence, 4096-event per-advance budget,
ROM byte-order policy, queue and sequence refusal policies, register/error and
cancellation policies, and descriptor, machine and state-serialization
versions. These fields participate in a versioned canonical serialization:
UTF-8 text values use a big-endian 32-bit byte length, and numeric values use
fixed-width big-endian encoding. No padding, pointers or map iteration order
participates. The current descriptor uses state-serialization version 5 to
include PI and SP request/latch state in the `t64.state.v5` digest. Trace
capacity is observer-only and excluded from behavior identity and state digest.

Build identity is a separate `t64-build-v1-` SHA-256 fingerprint over the
project version, compiler/build settings and SHA-256 hashes of production
source, headers, and build configuration inputs. It contains no timestamp or
local path. The Git source revision is recorded separately in native test
evidence. Neither build identity nor source revision enters machine state
digest. A native result label such as “unit-tested synthetic counters” reports
only what the test exercised; it is not guest execution or hardware evidence.

## The si-v3 family (registered at the Phase 15 close, unqualified)

`ntsc-cart-4m-openipl3-rdram-b-t1-si-v3` and its `-e4k`, `-e16k` and `-s32k` save
variants (descriptor 14, machine model 22, state serialization 27) were registered
by the ABI 1.1 amendment as behavior-identical copies of the si-v2 ids. They were
provisional during milestone v1.3 and were delisted at the Phase 15 close: the descriptor,
profile hash and digests of these four ids no longer change (`docs/abi/provisional-profiles.txt`
and `docs/spec/api.md` section 13), no digest recorded on them before the close is cross-phase
evidence, and no unmodified-software, game, accuracy or hardware claim is made
for them. The console target stays **unqualified**. State 27 holds the two members
`rdp.dpc_active_end` and `rdp.dpc_pipe_open` (behavior arrives in Phase 15) and widens the Z
image address rule by the detached address `0x00800000` (software policy); SP DMA register
read-back is not modelled (`docs/spec/state-container.md`, "Container v3 (state 27)").

SP DMA on the si-v3 family runs under the policy `sp-dma-beat-priority-v1`
(`docs/spec/rsp-dma-beat-cases.md`): a due conflicting beat commits and the
instruction stalls and is fetched again. Limits: the policy is software policy,
policy-derived and unqualified against hardware; a beat that would overwrite the
instruction at the current PC is excluded and keeps the `ACTIVE_IMEM_WRITE`
refusal (a permanent wedge by design; none of the three pinned microcodes needs
it); SP DMA address and length register read-back values are not modelled.

## Measured native component evidence

`unit.core.determinism` exercises the public ROM admission, MMIO, PI/SP DMA,
MI, advance and digest paths with runtime-authored 4 KiB images. It checks
independently computed PI and SP bytes across one-shot, partitioned, isolated
and interleaved schedules, and verifies the final state digests agree for each
image. The cross-device workload completes PI and SP transfers at tick 13;
separate cases cover PI cancellation, SP active-to-pending promotion and the
pending transfer reading source bytes changed after promotion. Synthetic
counter events check guest-tick, instruction-count and frame-event stop bounds;
they do not execute guest instructions or frames.

Trace-disabled, trace-enabled and overflow runs preserve the same state digest
and expected output bytes. The overflow check observes a full 256-record ring
and exactly 49 dropped records after its fixed 300-write workload and device
events. A refused ROM replacement during active PI plus active and pending SP
work preserves content/state digests, queued descriptors and trace counters.
Each `advance` call in the test also checks that host allocation and release
counts do not change. These results characterize the current native model only;
the atomic timing, FIFO, cancellation and promotion rules remain unqualified
model choices and establish no boot or hardware behavior.

## Unsupported, deferred and unknown behavior

| Area | Current disposition | What this profile says | Evidence needed to promote it |
|---|---|---|---|
| VR4300 CPU | Unsupported | No instruction execution is implemented. | Pinned primary CPU documentation, authored instruction/exception vectors and independently checked results for the named revision. |
| PIF and IPL3 boot | Unsupported | The open-IPL3 route is intent only; no PIF bytes or boot sequence are installed. | Primary boot documentation plus a rights-cleared, identified boot input and reproducible boot-boundary evidence. |
| PI/SP timing and RDRAM arbitration | Deferred | Versioned atomic timing policies define the skeleton model; they are not hardware timings. | Primary register/arbitration specification or rights-cleared hardware traces covering request size, concurrent agents and observed completion/visibility. |
| VI scanout and AI audio | Deferred | No raw video or audio generation is implemented. | Pinned device documentation, deterministic raw-output tests and named profile/build evidence at the device boundary. |
| Hidden and undocumented register bits | Unknown | The skeleton does not claim behavior for unobserved bits. | Primary documentation or controlled, rights-cleared hardware observations with boundary and negative-control cases. |
| Expansion, peripherals and save devices | Unsupported | The profile selects none of these devices. | A separately named profile, exact device model, bounded bus/register tests and rights-cleared guest or hardware evidence where required. |
| Stable external ABI | Deferred | The C surface is provisional; ownership and refusal behavior may still evolve. | Completed lifecycle/error contracts, compatibility tests across supported consumers, and an explicit ABI/version decision. |

The console target, boot route, profile name, deterministic output, passing
tests or agreement with another emulator does not qualify the hardware target
or establish broad compatibility.

## Active limits carried from the v1.3 close

**R-1 (composite guest output on the si-v3 family).** On the si-v3 family the
Phase 10 composite guest draws no pixels: its two Z triangles produce no covered
pixel under the family edge rule, so once a video packet has been drained the
v27 differential compares audio and save bytes only, not the scan-out window.
Every other relation of the differential is unchanged, and a guest that sends no
triangle keeps the full comparison (`core/tests/test_profile_v27.c`).

**R-2 (triangle evidence scope).** Triangle evidence covers the edge-only flat
opcode `0x08` case only: no Z, texture or shaded case is claimed, the packet
fields and pixel rows pass only within the stated tolerance of
`docs/spec/triangle-run.md`, and the result is not qualified against hardware.

Both limits are also stated in the active claim `docs/claims/v14.md` `## Limits`
section; the historical `docs/claims/v13.md` block is preserved unchanged.

## The ntsc-cart-4m-libdragon-fontfree-v1 profile

`ntsc-cart-4m-libdragon-fontfree-v1` is a separate additive profile for the exact
authored libdragon guest ROM. Its console target stays **unqualified**. Its
actual behavior is:

- the prepared IPL3 entry `0xffffffffa4000040`, then the guest-executed
  font-free IPL3, stage 2, stage 3 and the embedded-ELF load, and the guest's
  own completion break (code 13);
- ISViewer text only — no video and no audio;
- 4 MiB RDRAM, no expansion, no peripherals and no save device;
- local-only distribution: the guest lane is not run on hosted CI, and the
  hosted regression jobs are separate evidence, not guest execution.

The qualifying contract for this profile is the Phase 18 long-form bound of
3,125,000 model ticks, derived from a stated 50 ms model guest-time target at
62.5 MHz (16 ns per tick). The observed completion is tick 1,124,127. The
artifact does not meet the sealed 600,000-tick interactive cap: that cap stays
unchanged as a runner capability limit and is not claimed as met here.
