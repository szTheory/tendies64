#ifndef T64_RETAIL_BOOT_PINS_H
#define T64_RETAIL_BOOT_PINS_H

#include <stdint.h>

#define T64_RETAIL_PROFILE_ID "ntsc-cart-4m-retail-local-v1"
#define T64_RETAIL_BOOT_ROUTE "hle-pif+rom-ipl3"
#define T64_RETAIL_BOOT_STATUS "retail-first-instruction-local"
#define T64_RETAIL_ROM_ORDER_POLICY "canonical-z64-big-endian-v1"
#define T64_RETAIL_ROM_MIN_BYTES UINT32_C(4194304)
#define T64_RETAIL_ROM_MAX_BYTES UINT32_C(67108864)
#define T64_RETAIL_ENTRY_PC UINT32_C(0xa4000040)
#define T64_RETAIL_SOURCE_OFFSET UINT32_C(0x40)
#define T64_RETAIL_PAYLOAD_LENGTH UINT32_C(0xfc0)
#define T64_RETAIL_DMEM_OFFSET UINT32_C(0x40)
#define T64_RETAIL_GUEST_TICK_BOUND UINT64_C(1000000)
#define T64_RETAIL_WALL_MS UINT32_C(30000)

/* Phase 23 long-run milestone mode. The milestone completion target is the
 * admitted image's header boot address at offset 0x08 (machine->boot.
 * boot_entry_pc), never this fixed value; a retirement at 0x80000400 is only a
 * completion when the header actually names it. T64_RETAIL_BOOT_PC is kept as
 * the historical authored-fixture jump target and the falsification reference.
 * The milestone advances in 64-tick chunks so one chunk cannot overflow the
 * 256-record trace ring between drains, and carries its own larger guest and
 * wall bounds. */
#define T64_RETAIL_BOOT_PC UINT32_C(0x80000400)
#define T64_RETAIL_MILESTONE_CHUNK_TICKS UINT64_C(64)
#define T64_RETAIL_MILESTONE_TICK_BOUND UINT64_C(20000000)
#define T64_RETAIL_MILESTONE_WALL_MS UINT32_C(300000)
#define T64_RETAIL_MILESTONE_LAST_PCS 16u
#define T64_RETAIL_MILESTONE_BOUND_MAX UINT64_C(100000000)

/* Phase 23 CIC-6102 register seed. These are published CIC-6102 software
 * inputs recorded on the prepared VR4300 seed, not hardware measurements. A
 * wrong seed silently fails the IPL3 checksum, so the values are named here
 * and asserted by the retail entry test. The seed is falsifiable from the
 * milestone receipt: a stall whose last retirement PCs sit in the checksum
 * loop, with no retirement at T64_RETAIL_BOOT_PC, means the seed or the boot
 * sequence is wrong. */
#define T64_RETAIL_SEED_S6_ENTROPY UINT32_C(0x3f)
#define T64_RETAIL_SEED_S7_BOOT_INFO_VERSION UINT32_C(1)

/* The retail profile runs the ROM's own IPL3, so no pinned asset, payload or
 * boot-policy digest exists. The three unused digest fields are defined zero. */
#define T64_RETAIL_ZERO_SHA256_BYTES                                         \
  {                                                                          \
    0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u,                  \
        0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u,              \
        0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u,              \
        0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u, 0x00u               \
  }

#endif
