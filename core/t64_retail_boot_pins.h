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
/* A retail boot reaches its first RDP commands well past the default bound:
 * the Super Mario 64 (USA) owner image starts the graphics task around 126M
 * ticks and the first field follows. The default stays short for quick
 * checks; --bound may extend a deep run up to this cap. */
#define T64_RETAIL_MILESTONE_BOUND_MAX UINT64_C(500000000)

/* Phase 23 CIC-6102 register seed. These are published CIC-6102 software
 * inputs recorded on the prepared VR4300 seed, not hardware measurements. A
 * wrong seed silently fails the IPL3 checksum, so the values are named here
 * and asserted by the retail entry test. The seed is falsifiable from the
 * milestone receipt: a stall whose last retirement PCs sit in the checksum
 * loop, with no retirement at T64_RETAIL_BOOT_PC, means the seed or the boot
 * sequence is wrong. */
#define T64_RETAIL_SEED_S6_ENTROPY UINT32_C(0x3f)
#define T64_RETAIL_SEED_S7_BOOT_INFO_VERSION UINT32_C(1)

/* Post-IPL1/IPL2 entry state (plan 23-13, Task 2). These are software inputs
 * that model what the PIF/IPL2 leave before the ROM's own IPL3 runs, not
 * hardware measurements:
 *
 *   - the stack pointer sits at the top of the profile's 4 MiB RDRAM minus a
 *     documented 16-byte frame, so IPL3's RI-refresh stores land in real RDRAM;
 *   - the RI select holds the RX/TX value IPL2 programs (nonzero, not the
 *     reset value), and the RDRAM protocol is already running standard mode
 *     with a known config, so IPL3's pre-initialized path can read and refresh.
 *
 * Falsification: a stall whose last retirement PCs sit in the RI init/refresh
 * path, an address error at the stack, or a refused RI_MODE write means the
 * seed is wrong and must be re-derived. Phase 17 and the pinned open-IPL3 seeds
 * are not touched. */
#define T64_RETAIL_ENTRY_SP UINT32_C(0x803ffff0)
#define T64_RETAIL_RI_SELECT UINT32_C(0x00000014)
#define T64_RETAIL_RI_CONFIG UINT32_C(0x00000040)
#define T64_RETAIL_RI_CURRENT_LOAD UINT32_C(0x00000000)
#define T64_RETAIL_RI_MODE_STANDARD UINT32_C(0x0000000e)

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
