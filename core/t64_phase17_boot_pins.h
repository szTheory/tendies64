#ifndef T64_PHASE17_BOOT_PINS_H
#define T64_PHASE17_BOOT_PINS_H

#include <stdint.h>

#define T64_PHASE17_PROFILE_ID "ntsc-cart-4m-libdragon-fontfree-v1"
#define T64_PHASE17_BOOT_ROUTE "prepared-libdragon-fontfree-ipl3"
#define T64_PHASE17_BOOT_STATUS \
  "prepared-rdram-b-t1-libdragon-fontfree-v1"
#define T64_PHASE17_ROM_ORDER_POLICY "canonical-z64-big-endian-v1"
#define T64_PHASE17_ROM_BYTES UINT32_C(131072)
#define T64_PHASE17_PACKAGED_PREFIX_BYTES UINT32_C(5584)
#define T64_PHASE17_PAYLOAD_ROM_OFFSET UINT32_C(64)
#define T64_PHASE17_PAYLOAD_BYTES UINT32_C(5520)
#define T64_PHASE17_DMEM_BYTES UINT32_C(4096)
#define T64_PHASE17_ENTRY_PC UINT32_C(0xa4000040)
#define T64_PHASE17_PHYSICAL_ENTRY UINT32_C(0x04000040)

/* Phase 16 run-binding.json: SHA-256 of the packaged ROM [0, 5584) prefix. */
#define T64_PHASE17_ASSET_SHA256_BYTES                                       \
  {                                                                          \
    0xc6u, 0x0cu, 0x55u, 0xadu, 0xbau, 0x79u, 0x49u, 0x18u,                  \
        0xe7u, 0xa7u, 0x87u, 0x01u, 0x6cu, 0xddu, 0x19u, 0x7bu,              \
        0x3bu, 0x07u, 0x94u, 0xb4u, 0xdeu, 0x10u, 0x00u, 0x86u,              \
        0x9au, 0x6au, 0xe3u, 0xb7u, 0x5bu, 0xe1u, 0xf9u, 0x3fu               \
  }

/* Phase 16 run-binding.json: SHA-256 of the IPL3 payload ROM [64, 5584). */
#define T64_PHASE17_PAYLOAD_SHA256_BYTES                                     \
  {                                                                          \
        0x9du, 0x13u, 0x21u, 0xcfu, 0xa5u, 0x43u, 0xdfu, 0x2bu,                  \
        0x49u, 0x79u, 0xf7u, 0x12u, 0x93u, 0x40u, 0xddu, 0x45u,                \
        0xaeu, 0x28u, 0xa8u, 0x36u, 0xb8u, 0xeau, 0x3bu, 0x93u,              \
        0x4cu, 0x1fu, 0x59u, 0x90u, 0x0au, 0x17u, 0x36u, 0x31u               \
  }

/* Phase 16 run-binding.json: exact full canonical z64 identity. */
#define T64_PHASE17_ROM_SHA256_BYTES                                         \
  {                                                                          \
    0xbdu, 0xc2u, 0x6cu, 0xf0u, 0x55u, 0x98u, 0x4au, 0xa1u,                  \
        0x14u, 0x86u, 0x8au, 0xfeu, 0xf6u, 0x02u, 0x19u, 0x6cu,              \
        0x94u, 0x6bu, 0x10u, 0xd6u, 0x62u, 0x12u, 0x79u, 0x6du,              \
        0x67u, 0xc8u, 0xb1u, 0x3fu, 0x86u, 0x61u, 0xc9u, 0x79u               \
  }

/* SHA-256 of the exact fixtures/phase17/boot-policy.json bytes. */
#define T64_PHASE17_BOOT_POLICY_SHA256_BYTES                                 \
  {                                                                          \
    0xceu, 0x07u, 0xedu, 0x07u, 0x56u, 0xf4u, 0xefu, 0x87u,                  \
        0x99u, 0xa9u, 0x63u, 0x94u, 0x1fu, 0x13u, 0x6cu, 0x1eu,              \
        0x86u, 0x64u, 0xacu, 0xb1u, 0x1fu, 0xf5u, 0xc1u, 0x6bu,              \
        0xc5u, 0xf1u, 0x3eu, 0xfcu, 0x52u, 0x1eu, 0x36u, 0x4bu               \
  }

#endif
