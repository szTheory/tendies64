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
