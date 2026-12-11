#include "tendies64/t64_machine.h"

#include "t64_internal.h"
#include "t64_phase17_boot_pins.h"
#include "t64_retail_boot_pins.h"
#include "t64_sha256.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#ifndef T64_BUILD_ID
#define T64_BUILD_ID "unavailable"
#endif
#ifndef T64_SOURCE_REVISION
#define T64_SOURCE_REVISION "unrecorded"
#endif

#define T64_BASE_RAM_BYTES UINT32_C(4194304)
static const t64_profile_descriptor ntsc_cart_4m_profile = {
    .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
    .profile_id = "ntsc-cart-4m-skeleton",
    .console_target = "NUS-CPU-03",
    .console_qualification = "unqualified-target",
    .tv_standard = T64_TV_NTSC,
    .region = T64_REGION_US,
    .media_kind = T64_MEDIA_CARTRIDGE,
    .rdram_bytes = T64_BASE_RAM_BYTES,
    .expansion_bytes = 0u,
    .peripheral_flags = 0u,
    .save_kind = T64_SAVE_NONE,
    .boot_route = "hle-pif+open-ipl3",
    .boot_status = "unimplemented",
    .guest_tick_unit = "model-rsp-cycle",
    .cpu_rsp_ratio_numerator = 1u,
    .cpu_rsp_ratio_denominator = 1u,
    .synchronization_quantum = 1u,
    .timing_tier = "skeleton-atomic",
    .scheduler_version = "fifo-v1",
    .pi_model_version = "pi_dma_skeleton_v1",
    .sp_model_version = "sp_dma_skeleton_v1",
    .rom_min_bytes = 4096u,
    .rom_max_bytes = 67108864u,
    .event_queue_capacity = 256u,
    .sequence_width_bits = 64u,
    .advance_event_budget = 4096u,
    .pi_duration_base_ticks = 1u,
    .pi_duration_bytes_divisor = 2u,
    .sp_duration_base_rsp_cycles = 12u,
    .sp_duration_bytes_divisor = 8u,
    .rom_order_policy = "all-known-orders-to-big-endian-v1",
    .event_order_policy = "tick-sequence-fifo-v1",
    .queue_exhaustion_policy = "reject-before-mutation-v1",
    .sequence_exhaustion_policy = "reject-before-mutation-v1",
    .advance_budget_policy = "bounded-4096-events-v1",
    .guest_time_bound_policy = "inclusive-idle-advance-v1",
    .halt_precedence_policy = "halt-at-bound-wins-v1",
    .pi_register_policy = "pi-register-skeleton-v1",
    .sp_register_policy = "sp-register-skeleton-v1",
    .device_error_policy = "sticky-pi-error-v1",
    .dma_cancel_policy = "token-match-complete-once-v1",
    .dma_visibility_policy = "atomic-source-at-completion-v1",
    .descriptor_version = 1u,
    .machine_model_version = 1u,
    .state_serialization_version = 5u,
};

#define T64_OPENIPL3_ASSET_SHA256_BYTES                                      \
  {                                                                          \
    0xf5u, 0x22u, 0xdbu, 0x2eu, 0x31u, 0xa7u, 0x01u, 0xf8u,                  \
        0x25u, 0x97u, 0xf3u, 0x99u, 0xe7u, 0x6du, 0x55u, 0xc9u,              \
        0x48u, 0x77u, 0x60u, 0xd0u, 0x15u, 0xafu, 0xf9u, 0xd9u,              \
        0x01u, 0x76u, 0xb4u, 0x63u, 0xaeu, 0x39u, 0xa0u, 0x68u               \
  }
#define T64_OPENIPL3_PAYLOAD_SHA256_BYTES                                    \
  {                                                                          \
    0xf7u, 0x16u, 0xa9u, 0x0bu, 0x1du, 0x36u, 0xecu, 0x42u,                  \
        0x53u, 0xd0u, 0x96u, 0x79u, 0x07u, 0x91u, 0x25u, 0x6du,              \
        0x35u, 0x43u, 0x45u, 0x5eu, 0x54u, 0x47u, 0x3au, 0x75u,              \
        0x5fu, 0xf8u, 0xc3u, 0xd1u, 0x19u, 0x9bu, 0x15u, 0xd5u               \
  }
#define T64_OPENIPL3_FLAT_ENTRY_POLICY "exact-source-or-flat-payload-z64-v2"
#define T64_OPENIPL3_ROM_LIMIT UINT32_C(0x00100000)
#define T64_VR4300_OPENIPL3_ROM_LIMIT UINT32_C(0x00401000)
#define T64_OPENIPL3_AUTHORED_PAYLOAD_OFFSET UINT32_C(0x00001000)
#define T64_OPENIPL3_POLICY_SHA256_BYTES                                     \
  {                                                                          \
    0xb7u, 0x21u, 0x56u, 0xeau, 0xaau, 0xe1u, 0x11u, 0x71u,                  \
        0xcau, 0x5fu, 0x02u, 0x64u, 0x2au, 0xf4u, 0xdcu, 0x52u,              \
        0x6bu, 0x90u, 0x23u, 0x11u, 0xddu, 0x8cu, 0xc1u, 0x95u,              \
        0x1du, 0x14u, 0xcau, 0xb5u, 0xc1u, 0x32u, 0x58u, 0x64u               \
  }
#define T64_VR4300_OPENIPL3_POLICY_SHA256_BYTES                              \
  {                                                                          \
    0x8fu, 0xf4u, 0xebu, 0x70u, 0xb3u, 0x07u, 0xf9u, 0x74u,                  \
        0x98u, 0x2au, 0x1au, 0x49u, 0x9bu, 0x3du, 0xb1u, 0xcdu,              \
        0xb2u, 0x70u, 0x9eu, 0x50u, 0xcau, 0xcau, 0xffu, 0x75u,              \
        0xfbu, 0x10u, 0x66u, 0x6bu, 0x4cu, 0x5fu, 0xcau, 0x49u               \
  }
#define T64_VR4300_OPENIPL3_FLAT_ENTRY_POLICY \
  "exact-source-or-flat-payload-z64-cpu-4m-v1"
#define T64_RDRAM_A_T1_POLICY_SHA256_BYTES                                   \
  {                                                                          \
    0x2fu, 0xe0u, 0x00u, 0xd9u, 0x0du, 0x86u, 0x1cu, 0x77u,                  \
        0xd5u, 0xaau, 0x6fu, 0xc8u, 0x45u, 0x02u, 0xdeu, 0xb4u,              \
        0x84u, 0xadu, 0x4fu, 0x84u, 0x3au, 0x2eu, 0x08u, 0xefu,              \
        0xe6u, 0xdeu, 0xa0u, 0x0bu, 0x2fu, 0x6bu, 0x29u, 0xe5u               \
  }
#define T64_RDRAM_B_T1_POLICY_SHA256_BYTES                                   \
  {                                                                          \
    0x58u, 0xa2u, 0xa1u, 0x4eu, 0x78u, 0xbeu, 0x81u, 0xabu,                  \
        0x98u, 0xc4u, 0x38u, 0x7eu, 0x9bu, 0x26u, 0xabu, 0xa7u,              \
        0x1du, 0xc8u, 0x7fu, 0x73u, 0x46u, 0x45u, 0x1bu, 0x30u,              \
        0xb7u, 0x74u, 0xe2u, 0xeau, 0xe1u, 0xdcu, 0x5fu, 0x01u               \
  }

static const t64_profile_descriptor ntsc_cart_4m_openipl3_warm_profile = {
    .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
    .profile_id = "ntsc-cart-4m-openipl3-warm-v1",
    .console_target = "NUS-CPU-03",
    .console_qualification = "unqualified-target",
    .tv_standard = T64_TV_NTSC,
    .region = T64_REGION_US,
    .media_kind = T64_MEDIA_CARTRIDGE,
    .rdram_bytes = T64_BASE_RAM_BYTES,
    .expansion_bytes = 0u,
    .peripheral_flags = 0u,
    .save_kind = T64_SAVE_NONE,
    .boot_route = "hle-pif+open-ipl3",
    .boot_status = "prepared-warm-entry-partial",
    .guest_tick_unit = "model-rsp-cycle",
    .cpu_rsp_ratio_numerator = 1u,
    .cpu_rsp_ratio_denominator = 1u,
    .synchronization_quantum = 1u,
    .timing_tier = "partial-warm-entry",
    .scheduler_version = "tick-sequence-fifo-v1",
    .pi_model_version = "pi_dma_bounded_cart_v1",
    .sp_model_version = "sp_dma_bounded_warm_v1",
    .rom_min_bytes = 4096u,
    .rom_max_bytes = T64_OPENIPL3_ROM_LIMIT,
    .event_queue_capacity = 256u,
    .sequence_width_bits = 64u,
    .advance_event_budget = 4096u,
    .pi_duration_base_ticks = 1u,
    .pi_duration_bytes_divisor = 2u,
    .sp_duration_base_rsp_cycles = 12u,
    .sp_duration_bytes_divisor = 8u,
    .rom_order_policy = T64_OPENIPL3_FLAT_ENTRY_POLICY,
    .event_order_policy = "tick-sequence-fifo-v1",
    .queue_exhaustion_policy = "reject-before-mutation-v1",
    .sequence_exhaustion_policy = "reject-before-mutation-v1",
    .advance_budget_policy = "bounded-4096-events-v1",
    .guest_time_bound_policy = "inclusive-idle-advance-v1",
    .halt_precedence_policy = "halt-at-bound-wins-v1",
    .pi_register_policy = "bounded-pi-register-and-cart-dma-v1",
    .sp_register_policy = "bounded-sp-register-reset-and-dma-v1",
    .device_error_policy = "sticky-pi-error-v1",
    .dma_cancel_policy = "token-match-complete-once-v1",
    .dma_visibility_policy = "atomic-source-at-completion-v1",
    .descriptor_version = 2u,
    .machine_model_version = 2u,
    .state_serialization_version = 8u,
    .asset_sha256 = T64_OPENIPL3_ASSET_SHA256_BYTES,
    .payload_sha256 = T64_OPENIPL3_PAYLOAD_SHA256_BYTES,
    .boot_policy_sha256 = T64_OPENIPL3_POLICY_SHA256_BYTES,
    .hle_seed_reset_version = 1u,
};

static const t64_profile_descriptor ntsc_cart_4m_openipl3_vr4300_profile = {
    .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
    .profile_id = "ntsc-cart-4m-openipl3-vr4300-v1",
    .console_target = "NUS-CPU-03",
    .console_qualification = "unqualified-target-software-seed",
    .tv_standard = T64_TV_NTSC,
    .region = T64_REGION_US,
    .media_kind = T64_MEDIA_CARTRIDGE,
    .rdram_bytes = T64_BASE_RAM_BYTES,
    .expansion_bytes = 0u,
    .peripheral_flags = 0u,
    .save_kind = T64_SAVE_NONE,
    .boot_route = "hle-pif+open-ipl3",
    .boot_status = "prepared-vr4300-entry-partial",
    .guest_tick_unit = "model-rsp-cycle",
    .cpu_rsp_ratio_numerator = 1u,
    .cpu_rsp_ratio_denominator = 1u,
    .synchronization_quantum = 1u,
    .timing_tier = "instruction-step-model-policy",
    .scheduler_version = "tick-sequence-fifo-v1",
    .pi_model_version = "pi_dma_bounded_cart_v1",
    .sp_model_version = "sp_dma_bounded_warm_v1",
    .rom_min_bytes = 4096u,
    .rom_max_bytes = T64_VR4300_OPENIPL3_ROM_LIMIT,
    .event_queue_capacity = 256u,
    .sequence_width_bits = 64u,
    .advance_event_budget = 4096u,
    .pi_duration_base_ticks = 1u,
    .pi_duration_bytes_divisor = 2u,
    .sp_duration_base_rsp_cycles = 12u,
    .sp_duration_bytes_divisor = 8u,
    .rom_order_policy = T64_VR4300_OPENIPL3_FLAT_ENTRY_POLICY,
    .event_order_policy = "tick-sequence-fifo-v1",
    .queue_exhaustion_policy = "reject-before-mutation-v1",
    .sequence_exhaustion_policy = "reject-before-mutation-v1",
    .advance_budget_policy = "bounded-4096-events-v1",
    .guest_time_bound_policy = "inclusive-idle-advance-v1",
    .halt_precedence_policy = "halt-at-bound-wins-v1",
    .pi_register_policy = "bounded-pi-register-and-cart-dma-v1",
    .sp_register_policy = "bounded-sp-register-reset-and-dma-v1",
    .device_error_policy = "sticky-pi-error-v1",
    .dma_cancel_policy = "token-match-complete-once-v1",
    .dma_visibility_policy = "atomic-source-at-completion-v1",
    .descriptor_version = 3u,
    .machine_model_version = 3u,
    .state_serialization_version = 9u,
    .asset_sha256 = T64_OPENIPL3_ASSET_SHA256_BYTES,
    .payload_sha256 = T64_OPENIPL3_PAYLOAD_SHA256_BYTES,
    .boot_policy_sha256 = T64_VR4300_OPENIPL3_POLICY_SHA256_BYTES,
    .hle_seed_reset_version = 2u,
};

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_vr4300_compat_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-vr4300-compat-v1",
        .console_target = "NUS-CPU-03",
        .console_qualification = "unqualified-target-software-seed",
        .tv_standard = T64_TV_NTSC,
        .region = T64_REGION_US,
        .media_kind = T64_MEDIA_CARTRIDGE,
        .rdram_bytes = T64_BASE_RAM_BYTES,
        .expansion_bytes = 0u,
        .peripheral_flags = 0u,
        .save_kind = T64_SAVE_NONE,
        .boot_route = "hle-pif+open-ipl3",
        .boot_status = "prepared-vr4300-compat-entry-partial",
        .guest_tick_unit = "model-rsp-cycle",
        .cpu_rsp_ratio_numerator = 1u,
        .cpu_rsp_ratio_denominator = 1u,
        .synchronization_quantum = 1u,
        .timing_tier = "versioned-vr4300-software-compatibility",
        .scheduler_version = "tick-sequence-fifo-v1",
        .pi_model_version = "pi_dma_bounded_cart_v1",
        .sp_model_version = "sp_dma_bounded_warm_v1",
        .rom_min_bytes = 4096u,
        .rom_max_bytes = T64_VR4300_OPENIPL3_ROM_LIMIT,
        .event_queue_capacity = 256u,
        .sequence_width_bits = 64u,
        .advance_event_budget = 4096u,
        .pi_duration_base_ticks = 1u,
        .pi_duration_bytes_divisor = 2u,
        .sp_duration_base_rsp_cycles = 12u,
        .sp_duration_bytes_divisor = 8u,
        .rom_order_policy = T64_VR4300_OPENIPL3_FLAT_ENTRY_POLICY,
        .event_order_policy = "tick-sequence-fifo-v1",
        .queue_exhaustion_policy = "reject-before-mutation-v1",
        .sequence_exhaustion_policy = "reject-before-mutation-v1",
        .advance_budget_policy = "bounded-4096-events-v1",
        .guest_time_bound_policy = "inclusive-idle-advance-v1",
        .halt_precedence_policy = "halt-at-bound-wins-v1",
        .pi_register_policy = "bounded-pi-register-and-cart-dma-v1",
        .sp_register_policy = "bounded-sp-register-reset-and-dma-v1",
        .device_error_policy = "sticky-pi-error-v1",
        .dma_cancel_policy = "token-match-complete-once-v1",
        .dma_visibility_policy = "atomic-source-at-completion-v1",
        .descriptor_version = 3u,
        .machine_model_version = 4u,
        .state_serialization_version = 10u,
        .asset_sha256 = T64_OPENIPL3_ASSET_SHA256_BYTES,
        .payload_sha256 = T64_OPENIPL3_PAYLOAD_SHA256_BYTES,
        .boot_policy_sha256 = T64_VR4300_OPENIPL3_POLICY_SHA256_BYTES,
        .hle_seed_reset_version = 2u,
};

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_vr4300_compat_v2_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-vr4300-compat-v2",
        .console_target = "NUS-CPU-03",
        .console_qualification = "unqualified-target-software-seed",
        .tv_standard = T64_TV_NTSC,
        .region = T64_REGION_US,
        .media_kind = T64_MEDIA_CARTRIDGE,
        .rdram_bytes = T64_BASE_RAM_BYTES,
        .expansion_bytes = 0u,
        .peripheral_flags = 0u,
        .save_kind = T64_SAVE_NONE,
        .boot_route = "hle-pif+open-ipl3",
        .boot_status = "prepared-vr4300-compat-v2-entry-partial",
        .guest_tick_unit = "model-rsp-cycle",
        .cpu_rsp_ratio_numerator = 1u,
        .cpu_rsp_ratio_denominator = 1u,
        .synchronization_quantum = 1u,
        .timing_tier = "versioned-vr4300-software-compatibility-v2",
        .scheduler_version = "tick-sequence-fifo-v1",
        .pi_model_version = "pi_dma_bounded_cart_v1",
        .sp_model_version = "sp_dma_bounded_warm_v1",
        .rom_min_bytes = 4096u,
        .rom_max_bytes = T64_VR4300_OPENIPL3_ROM_LIMIT,
        .event_queue_capacity = 256u,
        .sequence_width_bits = 64u,
        .advance_event_budget = 4096u,
        .pi_duration_base_ticks = 1u,
        .pi_duration_bytes_divisor = 2u,
        .sp_duration_base_rsp_cycles = 12u,
        .sp_duration_bytes_divisor = 8u,
        .rom_order_policy = T64_VR4300_OPENIPL3_FLAT_ENTRY_POLICY,
        .event_order_policy = "tick-sequence-fifo-v1",
        .queue_exhaustion_policy = "reject-before-mutation-v1",
        .sequence_exhaustion_policy = "reject-before-mutation-v1",
        .advance_budget_policy = "bounded-4096-events-v1",
        .guest_time_bound_policy = "inclusive-idle-advance-v1",
        .halt_precedence_policy = "halt-at-bound-wins-v1",
        .pi_register_policy = "bounded-pi-register-and-cart-dma-v1",
        .sp_register_policy = "bounded-sp-register-reset-and-dma-v1",
        .device_error_policy = "sticky-pi-error-v1",
        .dma_cancel_policy = "token-match-complete-once-v1",
        .dma_visibility_policy = "atomic-source-at-completion-v1",
        .descriptor_version = 3u,
        .machine_model_version = 5u,
        .state_serialization_version = 11u,
        .asset_sha256 = T64_OPENIPL3_ASSET_SHA256_BYTES,
        .payload_sha256 = T64_OPENIPL3_PAYLOAD_SHA256_BYTES,
        .boot_policy_sha256 = T64_VR4300_OPENIPL3_POLICY_SHA256_BYTES,
        .hle_seed_reset_version = 2u,
};

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rsp_functional_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-rsp-functional-v1",
        .console_target = "NUS-CPU-03",
        .console_qualification = "unqualified-target-software-seed",
        .tv_standard = T64_TV_NTSC,
        .region = T64_REGION_US,
        .media_kind = T64_MEDIA_CARTRIDGE,
        .rdram_bytes = T64_BASE_RAM_BYTES,
        .expansion_bytes = 0u,
        .peripheral_flags = 0u,
        .save_kind = T64_SAVE_NONE,
        .boot_route = "hle-pif+open-ipl3",
        .boot_status = "prepared-rsp-functional-entry-unqualified",
        .guest_tick_unit = "model-rsp-cycle",
        .cpu_rsp_ratio_numerator = 1u,
        .cpu_rsp_ratio_denominator = 1u,
        .synchronization_quantum = 1u,
        .timing_tier = "functional-rsp-issue-model-policy-v1",
        .scheduler_version = "tick-sequence-fifo-v1",
        .pi_model_version = "pi_dma_bounded_cart_v1",
        .sp_model_version = "rsp-functional-issue-dma-divider-integer-v1",
        .rom_min_bytes = 4096u,
        .rom_max_bytes = T64_VR4300_OPENIPL3_ROM_LIMIT,
        .event_queue_capacity = 256u,
        .sequence_width_bits = 64u,
        .advance_event_budget = 4096u,
        .pi_duration_base_ticks = 1u,
        .pi_duration_bytes_divisor = 2u,
        .sp_duration_base_rsp_cycles = 12u,
        .sp_duration_bytes_divisor = 8u,
        .rom_order_policy = T64_VR4300_OPENIPL3_FLAT_ENTRY_POLICY,
        .event_order_policy = "tick-sequence-fifo-v1",
        .queue_exhaustion_policy = "reject-before-mutation-v1",
        .sequence_exhaustion_policy = "reject-before-mutation-v1",
        .advance_budget_policy = "bounded-4096-events-v1",
        .guest_time_bound_policy = "inclusive-idle-advance-v1",
        .halt_precedence_policy = "halt-at-bound-wins-v1",
        .pi_register_policy = "bounded-pi-register-and-cart-dma-v1",
        .sp_register_policy = "rsp-issue-status-dma-policy-v1",
        .device_error_policy = "sticky-pi-error-v1",
        .dma_cancel_policy = "token-match-complete-once-v1",
        .dma_visibility_policy = "rsp-one-beat-per-issue-v1",
        .descriptor_version = 3u,
        .machine_model_version = 6u,
        .state_serialization_version = 12u,
        .asset_sha256 = T64_OPENIPL3_ASSET_SHA256_BYTES,
        .payload_sha256 = T64_OPENIPL3_PAYLOAD_SHA256_BYTES,
        .boot_policy_sha256 = T64_VR4300_OPENIPL3_POLICY_SHA256_BYTES,
        .hle_seed_reset_version = 2u,
};

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_a_t1_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-rdram-a-t1-v1",
        .console_target = "NUS-CPU-03",
        .console_qualification = "unqualified-target-software-seed",
        .tv_standard = T64_TV_NTSC,
        .region = T64_REGION_US,
        .media_kind = T64_MEDIA_CARTRIDGE,
        .rdram_bytes = T64_BASE_RAM_BYTES,
        .expansion_bytes = 0u,
        .peripheral_flags = 0u,
        .save_kind = T64_SAVE_NONE,
        .boot_route = "hle-pif+open-ipl3",
        .boot_status = "prepared-rdram-a-t1-entry-partial",
        .guest_tick_unit = "model-rsp-cycle",
        .cpu_rsp_ratio_numerator = 1u,
        .cpu_rsp_ratio_denominator = 1u,
        .synchronization_quantum = 1u,
        .timing_tier = "t1-instruction-cost-v1",
        .scheduler_version = "tick-sequence-fifo-v1",
        .pi_model_version = "pi_dma_bounded_cart_v1",
        .sp_model_version = "rsp-functional-issue-dma-divider-integer-v1",
        .rom_min_bytes = 4096u,
        .rom_max_bytes = T64_VR4300_OPENIPL3_ROM_LIMIT,
        .event_queue_capacity = 256u,
        .sequence_width_bits = 64u,
        .advance_event_budget = 4096u,
        .pi_duration_base_ticks = 1u,
        .pi_duration_bytes_divisor = 2u,
        .sp_duration_base_rsp_cycles = 12u,
        .sp_duration_bytes_divisor = 8u,
        .rom_order_policy = T64_VR4300_OPENIPL3_FLAT_ENTRY_POLICY,
        .event_order_policy = "tick-sequence-fifo-v1",
        .queue_exhaustion_policy = "reject-before-mutation-v1",
        .sequence_exhaustion_policy = "reject-before-mutation-v1",
        .advance_budget_policy = "bounded-4096-events-v1",
        .guest_time_bound_policy = "inclusive-idle-advance-v1",
        .halt_precedence_policy = "halt-at-bound-wins-v1",
        .pi_register_policy = "bounded-pi-register-and-cart-dma-v1",
        .sp_register_policy = "rsp-issue-status-dma-policy-v1",
        .device_error_policy = "sticky-pi-error-v1",
        .dma_cancel_policy = "token-match-complete-once-v1",
        .dma_visibility_policy = "rsp-one-beat-per-issue-v1",
        .descriptor_version = 4u,
        .machine_model_version = 7u,
        .state_serialization_version = 13u,
        .asset_sha256 = T64_OPENIPL3_ASSET_SHA256_BYTES,
        .payload_sha256 = T64_OPENIPL3_PAYLOAD_SHA256_BYTES,
        .boot_policy_sha256 = T64_RDRAM_A_T1_POLICY_SHA256_BYTES,
        .hle_seed_reset_version = 3u,
};

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_b_t1_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-rdram-b-t1-v1",
        .console_target = "NUS-CPU-03",
        .console_qualification = "unqualified-target-software-seed",
        .tv_standard = T64_TV_NTSC,
        .region = T64_REGION_US,
        .media_kind = T64_MEDIA_CARTRIDGE,
        .rdram_bytes = T64_BASE_RAM_BYTES,
        .expansion_bytes = 0u,
        .peripheral_flags = 0u,
        .save_kind = T64_SAVE_NONE,
        .boot_route = "hle-pif+open-ipl3",
        .boot_status = "prepared-rdram-b-t1-entry-partial",
        .guest_tick_unit = "model-rsp-cycle",
        .cpu_rsp_ratio_numerator = 1u,
        .cpu_rsp_ratio_denominator = 1u,
        .synchronization_quantum = 1u,
        .timing_tier = "t1-instruction-cost-v1",
        .scheduler_version = "tick-sequence-fifo-v1",
        .pi_model_version = "pi_dma_bounded_cart_v1",
        .sp_model_version = "rsp-functional-issue-dma-divider-integer-v1",
        .rom_min_bytes = 4096u,
        .rom_max_bytes = T64_VR4300_OPENIPL3_ROM_LIMIT,
        .event_queue_capacity = 256u,
        .sequence_width_bits = 64u,
        .advance_event_budget = 4096u,
        .pi_duration_base_ticks = 1u,
        .pi_duration_bytes_divisor = 2u,
        .sp_duration_base_rsp_cycles = 12u,
        .sp_duration_bytes_divisor = 8u,
        .rom_order_policy = T64_VR4300_OPENIPL3_FLAT_ENTRY_POLICY,
        .event_order_policy = "tick-sequence-fifo-v1",
        .queue_exhaustion_policy = "reject-before-mutation-v1",
        .sequence_exhaustion_policy = "reject-before-mutation-v1",
        .advance_budget_policy = "bounded-4096-events-v1",
        .guest_time_bound_policy = "inclusive-idle-advance-v1",
        .halt_precedence_policy = "halt-at-bound-wins-v1",
        .pi_register_policy = "bounded-pi-register-and-cart-dma-v1",
        .sp_register_policy = "rsp-issue-status-dma-policy-v1",
        .device_error_policy = "sticky-pi-error-v1",
        .dma_cancel_policy = "token-match-complete-once-v1",
        .dma_visibility_policy = "rsp-one-beat-per-issue-v1",
        .descriptor_version = 4u,
        .machine_model_version = 8u,
        .state_serialization_version = 13u,
        .asset_sha256 = T64_OPENIPL3_ASSET_SHA256_BYTES,
        .payload_sha256 = T64_OPENIPL3_PAYLOAD_SHA256_BYTES,
        .boot_policy_sha256 = T64_RDRAM_B_T1_POLICY_SHA256_BYTES,
        .hle_seed_reset_version = 3u,
};

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_b_t1_rdp_vi_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-v2",
        .console_target = "NUS-CPU-03",
        .console_qualification = "unqualified-target-software-seed",
        .tv_standard = T64_TV_NTSC,
        .region = T64_REGION_US,
        .media_kind = T64_MEDIA_CARTRIDGE,
        .rdram_bytes = T64_BASE_RAM_BYTES,
        .expansion_bytes = 0u,
        .peripheral_flags = 0u,
        .save_kind = T64_SAVE_NONE,
        .boot_route = "hle-pif+open-ipl3",
        .boot_status = "prepared-rdram-b-t1-rdp-vi-v2",
        .guest_tick_unit = "model-rsp-cycle",
        .cpu_rsp_ratio_numerator = 1u,
        .cpu_rsp_ratio_denominator = 1u,
        .synchronization_quantum = 1u,
        .timing_tier = "t1-instruction-cost-v1",
        .scheduler_version = "tick-sequence-fifo-v1",
        .pi_model_version = "pi_dma_bounded_cart_v1",
        .sp_model_version = "rsp-functional-issue-dma-divider-integer-v1",
        .rom_min_bytes = 4096u,
        .rom_max_bytes = T64_VR4300_OPENIPL3_ROM_LIMIT,
        .event_queue_capacity = 256u,
        .sequence_width_bits = 64u,
        .advance_event_budget = 4096u,
        .pi_duration_base_ticks = 1u,
        .pi_duration_bytes_divisor = 2u,
        .sp_duration_base_rsp_cycles = 12u,
        .sp_duration_bytes_divisor = 8u,
        .rom_order_policy = T64_VR4300_OPENIPL3_FLAT_ENTRY_POLICY,
        .event_order_policy = "tick-sequence-fifo-v1",
        .queue_exhaustion_policy = "reject-before-mutation-v1",
        .sequence_exhaustion_policy = "reject-before-mutation-v1",
        .advance_budget_policy = "bounded-4096-events-v1",
        .guest_time_bound_policy = "inclusive-idle-advance-v1",
        .halt_precedence_policy = "halt-at-bound-wins-v1",
        .pi_register_policy = "bounded-pi-register-and-cart-dma-v1",
        .sp_register_policy = "rsp-issue-status-dma-policy-v1",
        .device_error_policy = "sticky-pi-error-v1",
        .dma_cancel_policy = "token-match-complete-once-v1",
        .dma_visibility_policy = "rsp-one-beat-per-issue-v1",
        .rdp_work_policy = "dpc-fetch-effect-tmem-copy-row-event-1tick-v3",
        .vi_clock_policy = "rsp62500000-ntsc48681812-rational-v1",
        .rdp_noise_policy = "xorshift32-seed-1-v1",
        .rdp_undefined_color_policy = "zero-color-v1",
        .vi_output_policy = "rgba5551-nearest-no-filter-rgba8-two-packet-v1",
        .descriptor_version = 6u,
        .machine_model_version = 11u,
        .state_serialization_version = 16u,
        .asset_sha256 = T64_OPENIPL3_ASSET_SHA256_BYTES,
        .payload_sha256 = T64_OPENIPL3_PAYLOAD_SHA256_BYTES,
        .boot_policy_sha256 = T64_RDRAM_B_T1_POLICY_SHA256_BYTES,
        .hle_seed_reset_version = 3u,
};

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_b_t1_rdp_triangle_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-triangle-v3",
        .console_target = "NUS-CPU-03",
        .console_qualification = "unqualified-target-software-seed",
        .tv_standard = T64_TV_NTSC,
        .region = T64_REGION_US,
        .media_kind = T64_MEDIA_CARTRIDGE,
        .rdram_bytes = T64_BASE_RAM_BYTES,
        .expansion_bytes = 0u,
        .peripheral_flags = 0u,
        .save_kind = T64_SAVE_NONE,
        .boot_route = "hle-pif+open-ipl3",
        .boot_status = "prepared-rdram-b-t1-rdp-triangle-v3",
        .guest_tick_unit = "model-rsp-cycle",
        .cpu_rsp_ratio_numerator = 1u,
        .cpu_rsp_ratio_denominator = 1u,
        .synchronization_quantum = 1u,
        .timing_tier = "t1-instruction-cost-v1",
        .scheduler_version = "tick-sequence-fifo-v1",
        .pi_model_version = "pi_dma_bounded_cart_v1",
        .sp_model_version = "rsp-functional-issue-dma-divider-integer-v1",
        .rom_min_bytes = 4096u,
        .rom_max_bytes = T64_VR4300_OPENIPL3_ROM_LIMIT,
        .event_queue_capacity = 256u,
        .sequence_width_bits = 64u,
        .advance_event_budget = 4096u,
        .pi_duration_base_ticks = 1u,
        .pi_duration_bytes_divisor = 2u,
        .sp_duration_base_rsp_cycles = 12u,
        .sp_duration_bytes_divisor = 8u,
        .rom_order_policy = T64_VR4300_OPENIPL3_FLAT_ENTRY_POLICY,
        .event_order_policy = "tick-sequence-fifo-v1",
        .queue_exhaustion_policy = "reject-before-mutation-v1",
        .sequence_exhaustion_policy = "reject-before-mutation-v1",
        .advance_budget_policy = "bounded-4096-events-v1",
        .guest_time_bound_policy = "inclusive-idle-advance-v1",
        .halt_precedence_policy = "halt-at-bound-wins-v1",
        .pi_register_policy = "bounded-pi-register-and-cart-dma-v1",
        .sp_register_policy = "rsp-issue-status-dma-policy-v1",
        .device_error_policy = "sticky-pi-error-v1",
        .dma_cancel_policy = "token-match-complete-once-v1",
        .dma_visibility_policy = "rsp-one-beat-per-issue-v1",
        .rdp_work_policy = "dpc-fetch-effect-tmem-copy-triangle-row-event-1tick-v4",
        .vi_clock_policy = "rsp62500000-ntsc48681812-rational-v1",
        .rdp_noise_policy = "xorshift32-seed-1-v1",
        .rdp_undefined_color_policy = "zero-color-v1",
        .vi_output_policy = "rgba5551-nearest-no-filter-rgba8-two-packet-v1",
        .rdp_triangle_policy =
            "triangle-twos-complement-q16-logical-coverage-mask-v1",
        .descriptor_version = 7u,
        .machine_model_version = 12u,
        .state_serialization_version = 17u,
        .asset_sha256 = T64_OPENIPL3_ASSET_SHA256_BYTES,
        .payload_sha256 = T64_OPENIPL3_PAYLOAD_SHA256_BYTES,
        .boot_policy_sha256 = T64_RDRAM_B_T1_POLICY_SHA256_BYTES,
        .hle_seed_reset_version = 3u,
};

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_b_t1_rdp_texture_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-texture-v4",
        .console_target = "NUS-CPU-03",
        .console_qualification = "unqualified-target-software-seed",
        .tv_standard = T64_TV_NTSC,
        .region = T64_REGION_US,
        .media_kind = T64_MEDIA_CARTRIDGE,
        .rdram_bytes = T64_BASE_RAM_BYTES,
        .expansion_bytes = 0u,
        .peripheral_flags = 0u,
        .save_kind = T64_SAVE_NONE,
        .boot_route = "hle-pif+open-ipl3",
        .boot_status = "prepared-rdram-b-t1-rdp-texture-v4",
        .guest_tick_unit = "model-rsp-cycle",
        .cpu_rsp_ratio_numerator = 1u,
        .cpu_rsp_ratio_denominator = 1u,
        .synchronization_quantum = 1u,
        .timing_tier = "t1-instruction-cost-v1",
        .scheduler_version = "tick-sequence-fifo-v1",
        .pi_model_version = "pi_dma_bounded_cart_v1",
        .sp_model_version = "rsp-functional-issue-dma-divider-integer-v1",
        .rom_min_bytes = 4096u,
        .rom_max_bytes = T64_VR4300_OPENIPL3_ROM_LIMIT,
        .event_queue_capacity = 256u,
        .sequence_width_bits = 64u,
        .advance_event_budget = 4096u,
        .pi_duration_base_ticks = 1u,
        .pi_duration_bytes_divisor = 2u,
        .sp_duration_base_rsp_cycles = 12u,
        .sp_duration_bytes_divisor = 8u,
        .rom_order_policy = T64_VR4300_OPENIPL3_FLAT_ENTRY_POLICY,
        .event_order_policy = "tick-sequence-fifo-v1",
        .queue_exhaustion_policy = "reject-before-mutation-v1",
        .sequence_exhaustion_policy = "reject-before-mutation-v1",
        .advance_budget_policy = "bounded-4096-events-v1",
        .guest_time_bound_policy = "inclusive-idle-advance-v1",
        .halt_precedence_policy = "halt-at-bound-wins-v1",
        .pi_register_policy = "bounded-pi-register-and-cart-dma-v1",
        .sp_register_policy = "rsp-issue-status-dma-policy-v1",
        .device_error_policy = "sticky-pi-error-v1",
        .dma_cancel_policy = "token-match-complete-once-v1",
        .dma_visibility_policy = "rsp-one-beat-per-issue-v1",
        .rdp_work_policy =
            "dpc-fetch-effect-tmem-copy-triangle-texture-row-event-1tick-v5",
        .vi_clock_policy = "rsp62500000-ntsc48681812-rational-v1",
        .rdp_noise_policy = "xorshift32-seed-1-v1",
        .rdp_undefined_color_policy = "zero-color-v1",
        .vi_output_policy = "rgba5551-nearest-no-filter-rgba8-two-packet-v1",
        .rdp_triangle_policy =
            "triangle-twos-complement-q16-logical-coverage-texture-policy-v1",
        .descriptor_version = 7u,
        .machine_model_version = 13u,
        .state_serialization_version = 18u,
        .asset_sha256 = T64_OPENIPL3_ASSET_SHA256_BYTES,
        .payload_sha256 = T64_OPENIPL3_PAYLOAD_SHA256_BYTES,
        .boot_policy_sha256 = T64_RDRAM_B_T1_POLICY_SHA256_BYTES,
        .hle_seed_reset_version = 3u,
};

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_b_t1_rdp_combiner_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-combiner-v5",
        .console_target = "NUS-CPU-03",
        .console_qualification = "unqualified-target-software-seed",
        .tv_standard = T64_TV_NTSC,
        .region = T64_REGION_US,
        .media_kind = T64_MEDIA_CARTRIDGE,
        .rdram_bytes = T64_BASE_RAM_BYTES,
        .expansion_bytes = 0u,
        .peripheral_flags = 0u,
        .save_kind = T64_SAVE_NONE,
        .boot_route = "hle-pif+open-ipl3",
        .boot_status = "prepared-rdram-b-t1-rdp-combiner-v5",
        .guest_tick_unit = "model-rsp-cycle",
        .cpu_rsp_ratio_numerator = 1u,
        .cpu_rsp_ratio_denominator = 1u,
        .synchronization_quantum = 1u,
        .timing_tier = "t1-instruction-cost-v1",
        .scheduler_version = "tick-sequence-fifo-v1",
        .pi_model_version = "pi_dma_bounded_cart_v1",
        .sp_model_version = "rsp-functional-issue-dma-divider-integer-v1",
        .rom_min_bytes = 4096u,
        .rom_max_bytes = T64_VR4300_OPENIPL3_ROM_LIMIT,
        .event_queue_capacity = 256u,
        .sequence_width_bits = 64u,
        .advance_event_budget = 4096u,
        .pi_duration_base_ticks = 1u,
        .pi_duration_bytes_divisor = 2u,
        .sp_duration_base_rsp_cycles = 12u,
        .sp_duration_bytes_divisor = 8u,
        .rom_order_policy = T64_VR4300_OPENIPL3_FLAT_ENTRY_POLICY,
        .event_order_policy = "tick-sequence-fifo-v1",
        .queue_exhaustion_policy = "reject-before-mutation-v1",
        .sequence_exhaustion_policy = "reject-before-mutation-v1",
        .advance_budget_policy = "bounded-4096-events-v1",
        .guest_time_bound_policy = "inclusive-idle-advance-v1",
        .halt_precedence_policy = "halt-at-bound-wins-v1",
        .pi_register_policy = "bounded-pi-register-and-cart-dma-v1",
        .sp_register_policy = "rsp-issue-status-dma-policy-v1",
        .device_error_policy = "sticky-pi-error-v1",
        .dma_cancel_policy = "token-match-complete-once-v1",
        .dma_visibility_policy = "rsp-one-beat-per-issue-v1",
        .rdp_work_policy =
            "dpc-tmem-copy-triangle-texture-combiner-row-v6",
        .vi_clock_policy = "rsp62500000-ntsc48681812-rational-v1",
        .rdp_noise_policy = "xorshift32-seed-1-v1",
        .rdp_undefined_color_policy = "zero-color-v1",
        .vi_output_policy = "rgba5551-nearest-no-filter-rgba8-two-packet-v1",
        .rdp_triangle_policy =
            "triangle-twos-complement-q16-logical-coverage-texture-policy-v1",
        .rdp_combiner_policy =
            "rgba8-floor255-clamp-feedback-noise1-pixel-zero-v1",
        .descriptor_version = 8u,
        .machine_model_version = 14u,
        .state_serialization_version = 19u,
        .asset_sha256 = T64_OPENIPL3_ASSET_SHA256_BYTES,
        .payload_sha256 = T64_OPENIPL3_PAYLOAD_SHA256_BYTES,
        .boot_policy_sha256 = T64_RDRAM_B_T1_POLICY_SHA256_BYTES,
        .hle_seed_reset_version = 3u,
};

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_b_t1_rdp_blender_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-blender-v6",
        .console_target = "NUS-CPU-03",
        .console_qualification = "unqualified-target-software-seed",
        .tv_standard = T64_TV_NTSC,
        .region = T64_REGION_US,
        .media_kind = T64_MEDIA_CARTRIDGE,
        .rdram_bytes = T64_BASE_RAM_BYTES,
        .expansion_bytes = 0u,
        .peripheral_flags = 0u,
        .save_kind = T64_SAVE_NONE,
        .boot_route = "hle-pif+open-ipl3",
        .boot_status = "prepared-rdram-b-t1-rdp-blender-v6",
        .guest_tick_unit = "model-rsp-cycle",
        .cpu_rsp_ratio_numerator = 1u,
        .cpu_rsp_ratio_denominator = 1u,
        .synchronization_quantum = 1u,
        .timing_tier = "t1-instruction-cost-v1",
        .scheduler_version = "tick-sequence-fifo-v1",
        .pi_model_version = "pi_dma_bounded_cart_v1",
        .sp_model_version = "rsp-functional-issue-dma-divider-integer-v1",
        .rom_min_bytes = 4096u,
        .rom_max_bytes = T64_VR4300_OPENIPL3_ROM_LIMIT,
        .event_queue_capacity = 256u,
        .sequence_width_bits = 64u,
        .advance_event_budget = 4096u,
        .pi_duration_base_ticks = 1u,
        .pi_duration_bytes_divisor = 2u,
        .sp_duration_base_rsp_cycles = 12u,
        .sp_duration_bytes_divisor = 8u,
        .rom_order_policy = T64_VR4300_OPENIPL3_FLAT_ENTRY_POLICY,
        .event_order_policy = "tick-sequence-fifo-v1",
        .queue_exhaustion_policy = "reject-before-mutation-v1",
        .sequence_exhaustion_policy = "reject-before-mutation-v1",
        .advance_budget_policy = "bounded-4096-events-v1",
        .guest_time_bound_policy = "inclusive-idle-advance-v1",
        .halt_precedence_policy = "halt-at-bound-wins-v1",
        .pi_register_policy = "bounded-pi-register-and-cart-dma-v1",
        .sp_register_policy = "rsp-issue-status-dma-policy-v1",
        .device_error_policy = "sticky-pi-error-v1",
        .dma_cancel_policy = "token-match-complete-once-v1",
        .dma_visibility_policy = "rsp-one-beat-per-issue-v1",
        .rdp_work_policy = "dpc-tmem-tri-texture-comb-blender-row-v7",
        .vi_clock_policy = "rsp62500000-ntsc48681812-rational-v1",
        .rdp_noise_policy = "xorshift32-seed-1-v1",
        .rdp_undefined_color_policy = "zero-color-v1",
        .vi_output_policy = "rgba5551-rgba8888-nearest-no-filter-rgba8-two-packet-v1",
        .rdp_triangle_policy =
            "triangle-twos-complement-q16-logical-coverage-texture-policy-v1",
        .rdp_combiner_policy = "rgb8-a5-unity32-floor-sidecar-v1",
        .descriptor_version = 9u,
        .machine_model_version = 15u,
        .state_serialization_version = 20u,
        .asset_sha256 = T64_OPENIPL3_ASSET_SHA256_BYTES,
        .payload_sha256 = T64_OPENIPL3_PAYLOAD_SHA256_BYTES,
        .boot_policy_sha256 = T64_RDRAM_B_T1_POLICY_SHA256_BYTES,
        .hle_seed_reset_version = 3u,
};

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_b_t1_rdp_depth_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-depth-v7",
        .console_target = "NUS-CPU-03",
        .console_qualification = "unqualified-target-software-seed",
        .tv_standard = T64_TV_NTSC,
        .region = T64_REGION_US,
        .media_kind = T64_MEDIA_CARTRIDGE,
        .rdram_bytes = T64_BASE_RAM_BYTES,
        .expansion_bytes = 0u,
        .peripheral_flags = 0u,
        .save_kind = T64_SAVE_NONE,
        .boot_route = "hle-pif+open-ipl3",
        .boot_status = "prepared-rdram-b-t1-rdp-depth-v7",
        .guest_tick_unit = "model-rsp-cycle",
        .cpu_rsp_ratio_numerator = 1u,
        .cpu_rsp_ratio_denominator = 1u,
        .synchronization_quantum = 1u,
        .timing_tier = "t1-instruction-cost-v1",
        .scheduler_version = "tick-sequence-fifo-v1",
        .pi_model_version = "pi_dma_bounded_cart_v1",
        .sp_model_version = "rsp-functional-issue-dma-divider-integer-v1",
        .rom_min_bytes = 4096u,
        .rom_max_bytes = T64_VR4300_OPENIPL3_ROM_LIMIT,
        .event_queue_capacity = 256u,
        .sequence_width_bits = 64u,
        .advance_event_budget = 4096u,
        .pi_duration_base_ticks = 1u,
        .pi_duration_bytes_divisor = 2u,
        .sp_duration_base_rsp_cycles = 12u,
        .sp_duration_bytes_divisor = 8u,
        .rom_order_policy = T64_VR4300_OPENIPL3_FLAT_ENTRY_POLICY,
        .event_order_policy = "tick-sequence-fifo-v1",
        .queue_exhaustion_policy = "reject-before-mutation-v1",
        .sequence_exhaustion_policy = "reject-before-mutation-v1",
        .advance_budget_policy = "bounded-4096-events-v1",
        .guest_time_bound_policy = "inclusive-idle-advance-v1",
        .halt_precedence_policy = "halt-at-bound-wins-v1",
        .pi_register_policy = "bounded-pi-register-and-cart-dma-v1",
        .sp_register_policy = "rsp-issue-status-dma-policy-v1",
        .device_error_policy = "sticky-pi-error-v1",
        .dma_cancel_policy = "token-match-complete-once-v1",
        .dma_visibility_policy = "rsp-one-beat-per-issue-v1",
        .rdp_work_policy =
            "dpc-fetch-effect-tmem-copy-tri-tex-comb-blend-depth-row-v8",
        .vi_clock_policy = "rsp62500000-ntsc48681812-rational-v1",
        .rdp_noise_policy = "xorshift32-seed-1-v1",
        .rdp_undefined_color_policy = "zero-color-v1",
        .vi_output_policy =
            "rgba5551-rgba8888-nearest-no-filter-rgba8-two-packet-v1",
        .rdp_triangle_policy =
            "triangle-twos-complement-q16-logical-coverage-texture-policy-v1",
        .rdp_combiner_policy = "rgb8-a5-unity32-floor-sidecar-v1",
        .rdp_depth_policy =
            "z-q16-floor8192-cfloor-p15s3-dzmax-eq-icvg-xlu-decal-h2-v1",
        .descriptor_version = 10u,
        .machine_model_version = 16u,
        .state_serialization_version = 21u,
        .asset_sha256 = T64_OPENIPL3_ASSET_SHA256_BYTES,
        .payload_sha256 = T64_OPENIPL3_PAYLOAD_SHA256_BYTES,
        .boot_policy_sha256 = T64_RDRAM_B_T1_POLICY_SHA256_BYTES,
        .hle_seed_reset_version = 3u,
};

/* Plan 07-09 changes VI timing and geometry without changing the descriptor
 * field layout.  Keep descriptor v10 and add a new model/state identity. */
static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_b_t1_rdp_vi_v8_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-v8",
        .console_target = "NUS-CPU-03",
        .console_qualification = "unqualified-target-software-seed",
        .tv_standard = T64_TV_NTSC,
        .region = T64_REGION_US,
        .media_kind = T64_MEDIA_CARTRIDGE,
        .rdram_bytes = T64_BASE_RAM_BYTES,
        .expansion_bytes = 0u,
        .peripheral_flags = 0u,
        .save_kind = T64_SAVE_NONE,
        .boot_route = "hle-pif+open-ipl3",
        .boot_status = "prepared-rdram-b-t1-rdp-vi-scanout-v8",
        .guest_tick_unit = "model-rsp-cycle",
        .cpu_rsp_ratio_numerator = 1u,
        .cpu_rsp_ratio_denominator = 1u,
        .synchronization_quantum = 1u,
        .timing_tier = "t1-instruction-cost-v1",
        .scheduler_version = "tick-sequence-fifo-v1",
        .pi_model_version = "pi_dma_bounded_cart_v1",
        .sp_model_version = "rsp-functional-issue-dma-divider-integer-v1",
        .rom_min_bytes = 4096u,
        .rom_max_bytes = T64_VR4300_OPENIPL3_ROM_LIMIT,
        .event_queue_capacity = 256u,
        .sequence_width_bits = 64u,
        .advance_event_budget = 4096u,
        .pi_duration_base_ticks = 1u,
        .pi_duration_bytes_divisor = 2u,
        .sp_duration_base_rsp_cycles = 12u,
        .sp_duration_bytes_divisor = 8u,
        .rom_order_policy = T64_VR4300_OPENIPL3_FLAT_ENTRY_POLICY,
        .event_order_policy = "tick-sequence-fifo-v1",
        .queue_exhaustion_policy = "reject-before-mutation-v1",
        .sequence_exhaustion_policy = "reject-before-mutation-v1",
        .advance_budget_policy = "bounded-4096-events-v1",
        .guest_time_bound_policy = "inclusive-idle-advance-v1",
        .halt_precedence_policy = "halt-at-bound-wins-v1",
        .pi_register_policy = "bounded-pi-register-and-cart-dma-v1",
        .sp_register_policy = "rsp-issue-status-dma-policy-v1",
        .device_error_policy = "sticky-pi-error-v1",
        .dma_cancel_policy = "token-match-complete-once-v1",
        .dma_visibility_policy = "rsp-one-beat-per-issue-v1",
        .rdp_work_policy =
            "dpc-fetch-effect-tmem-copy-tri-tex-comb-blend-depth-row-v8",
        .vi_clock_policy =
            "rsp62500000-ntsc48681812-halfline-rational-v2",
        .rdp_noise_policy = "xorshift32-seed-1-v1",
        .rdp_undefined_color_policy = "zero-color-v1",
        .vi_output_policy =
            "rgba5551-rgba8888-rawrw-q10step-serrate2-nextfield-nf-v2",
        .rdp_triangle_policy =
            "triangle-twos-complement-q16-logical-coverage-texture-policy-v1",
        .rdp_combiner_policy = "rgb8-a5-unity32-floor-sidecar-v1",
        .rdp_depth_policy =
            "z-q16-floor8192-cfloor-p15s3-dzmax-eq-icvg-xlu-decal-h2-v1",
        .descriptor_version = 10u,
        .machine_model_version = 17u,
        .state_serialization_version = 22u,
        .asset_sha256 = T64_OPENIPL3_ASSET_SHA256_BYTES,
        .payload_sha256 = T64_OPENIPL3_PAYLOAD_SHA256_BYTES,
        .boot_policy_sha256 = T64_RDRAM_B_T1_POLICY_SHA256_BYTES,
        .hle_seed_reset_version = 3u,
};

/* Plan 07-10 adds the named integer VI filter pipeline while preserving the
 * v8 descriptor layout and every earlier profile's identity. */
static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_b_t1_rdp_vi_filter_v9_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id =
            "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-filter-v9",
        .console_target = "NUS-CPU-03",
        .console_qualification = "unqualified-target-software-seed",
        .tv_standard = T64_TV_NTSC,
        .region = T64_REGION_US,
        .media_kind = T64_MEDIA_CARTRIDGE,
        .rdram_bytes = T64_BASE_RAM_BYTES,
        .expansion_bytes = 0u,
        .peripheral_flags = 0u,
        .save_kind = T64_SAVE_NONE,
        .boot_route = "hle-pif+open-ipl3",
        .boot_status = "prepared-rdram-b-t1-rdp-vi-filter-v9",
        .guest_tick_unit = "model-rsp-cycle",
        .cpu_rsp_ratio_numerator = 1u,
        .cpu_rsp_ratio_denominator = 1u,
        .synchronization_quantum = 1u,
        .timing_tier = "t1-instruction-cost-v1",
        .scheduler_version = "tick-sequence-fifo-v1",
        .pi_model_version = "pi_dma_bounded_cart_v1",
        .sp_model_version = "rsp-functional-issue-dma-divider-integer-v1",
        .rom_min_bytes = 4096u,
        .rom_max_bytes = T64_VR4300_OPENIPL3_ROM_LIMIT,
        .event_queue_capacity = 256u,
        .sequence_width_bits = 64u,
        .advance_event_budget = 4096u,
        .pi_duration_base_ticks = 1u,
        .pi_duration_bytes_divisor = 2u,
        .sp_duration_base_rsp_cycles = 12u,
        .sp_duration_bytes_divisor = 8u,
        .rom_order_policy = T64_VR4300_OPENIPL3_FLAT_ENTRY_POLICY,
        .event_order_policy = "tick-sequence-fifo-v1",
        .queue_exhaustion_policy = "reject-before-mutation-v1",
        .sequence_exhaustion_policy = "reject-before-mutation-v1",
        .advance_budget_policy = "bounded-4096-events-v1",
        .guest_time_bound_policy = "inclusive-idle-advance-v1",
        .halt_precedence_policy = "halt-at-bound-wins-v1",
        .pi_register_policy = "bounded-pi-register-and-cart-dma-v1",
        .sp_register_policy = "rsp-issue-status-dma-policy-v1",
        .device_error_policy = "sticky-pi-error-v1",
        .dma_cancel_policy = "token-match-complete-once-v1",
        .dma_visibility_policy = "rsp-one-beat-per-issue-v1",
        .rdp_work_policy =
            "dpc-fetch-effect-tmem-copy-tri-tex-comb-blend-depth-row-v8",
        .vi_clock_policy =
            "rsp62500000-ntsc48681812-halfline-rational-v2",
        .rdp_noise_policy = "xorshift32-seed-1-v1",
        .rdp_undefined_color_policy = "zero-color-v1",
        .vi_output_policy =
            "5551-8888-aa53mdtl-q8f-df3-dvmed-bq20f-gd16r8-sqrt255-pcspan-v3",
        .rdp_triangle_policy =
            "triangle-twos-complement-q16-logical-coverage-texture-policy-v1",
        .rdp_combiner_policy = "rgb8-a5-unity32-floor-sidecar-v1",
        .rdp_depth_policy =
            "z-q16-floor8192-cfloor-p15s3-dzmax-eq-icvg-xlu-decal-h2-v1",
        .descriptor_version = 10u,
        .machine_model_version = 18u,
        .state_serialization_version = 23u,
        .asset_sha256 = T64_OPENIPL3_ASSET_SHA256_BYTES,
        .payload_sha256 = T64_OPENIPL3_PAYLOAD_SHA256_BYTES,
        .boot_policy_sha256 = T64_RDRAM_B_T1_POLICY_SHA256_BYTES,
        .hle_seed_reset_version = 3u,
};

/* Plan 08-01 adds raw AI DMA/PCM to the accepted v9 composite machine. */
static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_b_t1_rdp_vi_filter_v9_ai_v1_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id =
            "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-filter-v9-ai-v1",
        .console_target = "NUS-CPU-03",
        .console_qualification = "unqualified-target-software-seed",
        .tv_standard = T64_TV_NTSC,
        .region = T64_REGION_US,
        .media_kind = T64_MEDIA_CARTRIDGE,
        .rdram_bytes = T64_BASE_RAM_BYTES,
        .expansion_bytes = 0u,
        .peripheral_flags = 0u,
        .save_kind = T64_SAVE_NONE,
        .boot_route = "hle-pif+open-ipl3",
        .boot_status = "prepared-rdram-b-t1-rdp-vi-filter-v9-ai-v1",
        .guest_tick_unit = "model-rsp-cycle",
        .cpu_rsp_ratio_numerator = 1u,
        .cpu_rsp_ratio_denominator = 1u,
        .synchronization_quantum = 1u,
        .timing_tier = "t1-instruction-cost-v1",
        .scheduler_version = "tick-sequence-fifo-v1",
        .pi_model_version = "pi_dma_bounded_cart_v1",
        .sp_model_version = "rsp-functional-issue-dma-divider-integer-v1",
        .rom_min_bytes = 4096u,
        .rom_max_bytes = T64_VR4300_OPENIPL3_ROM_LIMIT,
        .event_queue_capacity = 256u,
        .sequence_width_bits = 64u,
        .advance_event_budget = 4096u,
        .pi_duration_base_ticks = 1u,
        .pi_duration_bytes_divisor = 2u,
        .sp_duration_base_rsp_cycles = 12u,
        .sp_duration_bytes_divisor = 8u,
        .rom_order_policy = T64_VR4300_OPENIPL3_FLAT_ENTRY_POLICY,
        .event_order_policy = "tick-sequence-fifo-v1",
        .queue_exhaustion_policy = "reject-before-mutation-v1",
        .sequence_exhaustion_policy = "reject-before-mutation-v1",
        .advance_budget_policy = "bounded-4096-events-v1",
        .guest_time_bound_policy = "inclusive-idle-advance-v1",
        .halt_precedence_policy = "halt-at-bound-wins-v1",
        .pi_register_policy = "bounded-pi-register-and-cart-dma-v1",
        .sp_register_policy = "rsp-issue-status-dma-policy-v1",
        .device_error_policy = "sticky-pi-error-v1",
        .dma_cancel_policy = "token-match-complete-once-v1",
        .dma_visibility_policy = "rsp-one-beat-per-issue-v1",
        .rdp_work_policy =
            "dpc-fetch-effect-tmem-copy-tri-tex-comb-blend-depth-row-v8",
        .vi_clock_policy =
            "rsp62500000-ntsc48681812-halfline-rational-v2",
        .rdp_noise_policy = "xorshift32-seed-1-v1",
        .rdp_undefined_color_policy = "zero-color-v1",
        .vi_output_policy =
            "5551-8888-aa53mdtl-q8f-df3-dvmed-bq20f-gd16r8-sqrt255-pcspan-v3",
        .rdp_triangle_policy =
            "triangle-twos-complement-q16-logical-coverage-texture-policy-v1",
        .rdp_combiner_policy = "rgb8-a5-unity32-floor-sidecar-v1",
        .rdp_depth_policy =
            "z-q16-floor8192-cfloor-p15s3-dzmax-eq-icvg-xlu-decal-h2-v1",
        .ai_policy = "fetched-rdram-stereo-s16be-rational-62500000-v1",
        .descriptor_version = 11u,
        .machine_model_version = 19u,
        .state_serialization_version = 24u,
        .asset_sha256 = T64_OPENIPL3_ASSET_SHA256_BYTES,
        .payload_sha256 = T64_OPENIPL3_PAYLOAD_SHA256_BYTES,
        .boot_policy_sha256 = T64_RDRAM_B_T1_POLICY_SHA256_BYTES,
        .hle_seed_reset_version = 3u,
};

/*
 * Phase 9 composite family (descriptor 12, model 20, state 25): the Phase 8
 * machine plus the SI/PIF standard controller and an explicit save device
 * selected by save_kind. The four ids share one body; only profile_id and
 * save_kind differ. A registered id keeps its descriptor under ABI 1.0
 * (docs/spec/api.md section 13).
 */
#define T64_SI_FAMILY_COMMON_FIELDS \
        .console_target = "NUS-CPU-03", \
        .console_qualification = "unqualified-target-software-seed", \
        .tv_standard = T64_TV_NTSC, \
        .region = T64_REGION_US, \
        .media_kind = T64_MEDIA_CARTRIDGE, \
        .rdram_bytes = T64_BASE_RAM_BYTES, \
        .expansion_bytes = 0u, \
        .peripheral_flags = T64_PERIPHERAL_STANDARD_CONTROLLER_PORT0, \
        .boot_route = "hle-pif+open-ipl3", \
        .boot_status = "prepared-rdram-b-t1-rdp-vi-filter-v9-ai-v1", \
        .guest_tick_unit = "model-rsp-cycle", \
        .cpu_rsp_ratio_numerator = 1u, \
        .cpu_rsp_ratio_denominator = 1u, \
        .synchronization_quantum = 1u, \
        .timing_tier = "t1-instruction-cost-v1", \
        .scheduler_version = "tick-sequence-fifo-v1", \
        .pi_model_version = "pi_dma_bounded_cart_v1", \
        .sp_model_version = "rsp-functional-issue-dma-divider-integer-v1", \
        .rom_min_bytes = 4096u, \
        .rom_max_bytes = T64_VR4300_OPENIPL3_ROM_LIMIT, \
        .event_queue_capacity = 256u, \
        .sequence_width_bits = 64u, \
        .advance_event_budget = 4096u, \
        .pi_duration_base_ticks = 1u, \
        .pi_duration_bytes_divisor = 2u, \
        .sp_duration_base_rsp_cycles = 12u, \
        .sp_duration_bytes_divisor = 8u, \
        .rom_order_policy = T64_VR4300_OPENIPL3_FLAT_ENTRY_POLICY, \
        .event_order_policy = "tick-sequence-fifo-v1", \
        .queue_exhaustion_policy = "reject-before-mutation-v1", \
        .sequence_exhaustion_policy = "reject-before-mutation-v1", \
        .advance_budget_policy = "bounded-4096-events-v1", \
        .guest_time_bound_policy = "inclusive-idle-advance-v1", \
        .halt_precedence_policy = "halt-at-bound-wins-v1", \
        .pi_register_policy = "bounded-pi-register-and-cart-dma-v1", \
        .sp_register_policy = "rsp-issue-status-dma-policy-v1", \
        .device_error_policy = "sticky-pi-error-v1", \
        .dma_cancel_policy = "token-match-complete-once-v1", \
        .dma_visibility_policy = "rsp-one-beat-per-issue-v1", \
        .rdp_work_policy = \
            "dpc-fetch-effect-tmem-copy-tri-tex-comb-blend-depth-row-v8", \
        .vi_clock_policy = \
            "rsp62500000-ntsc48681812-halfline-rational-v2", \
        .rdp_noise_policy = "xorshift32-seed-1-v1", \
        .rdp_undefined_color_policy = "zero-color-v1", \
        .vi_output_policy = \
            "5551-8888-aa53mdtl-q8f-df3-dvmed-bq20f-gd16r8-sqrt255-pcspan-v3", \
        .rdp_triangle_policy = \
            "triangle-twos-complement-q16-logical-coverage-texture-policy-v1", \
        .rdp_combiner_policy = "rgb8-a5-unity32-floor-sidecar-v1", \
        .rdp_depth_policy = \
            "z-q16-floor8192-cfloor-p15s3-dzmax-eq-icvg-xlu-decal-h2-v1", \
        .ai_policy = "fetched-rdram-stereo-s16be-rational-62500000-v1", \
        .si_policy = "si-hle-joybus-wire-v1", \
        .save_policy = "save-explicit-eeprom4k16k-sram32k-busy6ms-v1", \
        .descriptor_version = 12u, \
        .machine_model_version = 20u, \
        .state_serialization_version = 25u, \
        .asset_sha256 = T64_OPENIPL3_ASSET_SHA256_BYTES, \
        .payload_sha256 = T64_OPENIPL3_PAYLOAD_SHA256_BYTES, \
        .boot_policy_sha256 = T64_RDRAM_B_T1_POLICY_SHA256_BYTES, \
        .hle_seed_reset_version = 3u,

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_b_t1_si_v1_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1",
        .save_kind = T64_SAVE_NONE,
        T64_SI_FAMILY_COMMON_FIELDS};

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_b_t1_si_v1_e4k_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-e4k",
        .save_kind = T64_SAVE_EEPROM_4K,
        T64_SI_FAMILY_COMMON_FIELDS};

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_b_t1_si_v1_e16k_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-e16k",
        .save_kind = T64_SAVE_EEPROM_16K,
        T64_SI_FAMILY_COMMON_FIELDS};

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_b_t1_si_v1_s32k_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-s32k",
        .save_kind = T64_SAVE_SRAM_32K,
        T64_SI_FAMILY_COMMON_FIELDS};

/*
 * Phase 10 composite family (descriptor 13, model 21, state 26; plan 10-09):
 * the descriptor 12 machine with RDP depth active, under four new registered
 * ids. The body equals T64_SI_FAMILY_COMMON_FIELDS except the version tuple
 * and boot_status, which names this family; no descriptor 12 field changes,
 * so the four si-v1 profile hashes stay pinned.
 */
#define T64_SI_V2_FAMILY_COMMON_FIELDS \
        .console_target = "NUS-CPU-03", \
        .console_qualification = "unqualified-target-software-seed", \
        .tv_standard = T64_TV_NTSC, \
        .region = T64_REGION_US, \
        .media_kind = T64_MEDIA_CARTRIDGE, \
        .rdram_bytes = T64_BASE_RAM_BYTES, \
        .expansion_bytes = 0u, \
        .peripheral_flags = T64_PERIPHERAL_STANDARD_CONTROLLER_PORT0, \
        .boot_route = "hle-pif+open-ipl3", \
        .boot_status = "prepared-rdram-b-t1-si-v2", \
        .guest_tick_unit = "model-rsp-cycle", \
        .cpu_rsp_ratio_numerator = 1u, \
        .cpu_rsp_ratio_denominator = 1u, \
        .synchronization_quantum = 1u, \
        .timing_tier = "t1-instruction-cost-v1", \
        .scheduler_version = "tick-sequence-fifo-v1", \
        .pi_model_version = "pi_dma_bounded_cart_v1", \
        .sp_model_version = "rsp-functional-issue-dma-divider-integer-v1", \
        .rom_min_bytes = 4096u, \
        .rom_max_bytes = T64_VR4300_OPENIPL3_ROM_LIMIT, \
        .event_queue_capacity = 256u, \
        .sequence_width_bits = 64u, \
        .advance_event_budget = 4096u, \
        .pi_duration_base_ticks = 1u, \
        .pi_duration_bytes_divisor = 2u, \
        .sp_duration_base_rsp_cycles = 12u, \
        .sp_duration_bytes_divisor = 8u, \
        .rom_order_policy = T64_VR4300_OPENIPL3_FLAT_ENTRY_POLICY, \
        .event_order_policy = "tick-sequence-fifo-v1", \
        .queue_exhaustion_policy = "reject-before-mutation-v1", \
        .sequence_exhaustion_policy = "reject-before-mutation-v1", \
        .advance_budget_policy = "bounded-4096-events-v1", \
        .guest_time_bound_policy = "inclusive-idle-advance-v1", \
        .halt_precedence_policy = "halt-at-bound-wins-v1", \
        .pi_register_policy = "bounded-pi-register-and-cart-dma-v1", \
        .sp_register_policy = "rsp-issue-status-dma-policy-v1", \
        .device_error_policy = "sticky-pi-error-v1", \
        .dma_cancel_policy = "token-match-complete-once-v1", \
        .dma_visibility_policy = "rsp-one-beat-per-issue-v1", \
        .rdp_work_policy = \
            "dpc-fetch-effect-tmem-copy-tri-tex-comb-blend-depth-row-v8", \
        .vi_clock_policy = \
            "rsp62500000-ntsc48681812-halfline-rational-v2", \
        .rdp_noise_policy = "xorshift32-seed-1-v1", \
        .rdp_undefined_color_policy = "zero-color-v1", \
        .vi_output_policy = \
            "5551-8888-aa53mdtl-q8f-df3-dvmed-bq20f-gd16r8-sqrt255-pcspan-v3", \
        .rdp_triangle_policy = \
            "triangle-twos-complement-q16-logical-coverage-texture-policy-v1", \
        .rdp_combiner_policy = "rgb8-a5-unity32-floor-sidecar-v1", \
        .rdp_depth_policy = \
            "z-q16-floor8192-cfloor-p15s3-dzmax-eq-icvg-xlu-decal-h2-v1", \
        .ai_policy = "fetched-rdram-stereo-s16be-rational-62500000-v1", \
        .si_policy = "si-hle-joybus-wire-v1", \
        .save_policy = "save-explicit-eeprom4k16k-sram32k-busy6ms-v1", \
        .descriptor_version = 13u, \
        .machine_model_version = 21u, \
        .state_serialization_version = 26u, \
        .asset_sha256 = T64_OPENIPL3_ASSET_SHA256_BYTES, \
        .payload_sha256 = T64_OPENIPL3_PAYLOAD_SHA256_BYTES, \
        .boot_policy_sha256 = T64_RDRAM_B_T1_POLICY_SHA256_BYTES, \
        .hle_seed_reset_version = 3u,

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_b_t1_si_v2_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2",
        .save_kind = T64_SAVE_NONE,
        T64_SI_V2_FAMILY_COMMON_FIELDS};

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_b_t1_si_v2_e4k_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-e4k",
        .save_kind = T64_SAVE_EEPROM_4K,
        T64_SI_V2_FAMILY_COMMON_FIELDS};

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_b_t1_si_v2_e16k_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-e16k",
        .save_kind = T64_SAVE_EEPROM_16K,
        T64_SI_V2_FAMILY_COMMON_FIELDS};

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_b_t1_si_v2_s32k_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k",
        .save_kind = T64_SAVE_SRAM_32K,
        T64_SI_V2_FAMILY_COMMON_FIELDS};

/*
 * Phase 13 composite family (descriptor 14, model 22, state 27; plan 13-09): a
 * behavior-identical copy of the si-v2 body under four new ids. Only the version
 * tuple and boot_status, which names this family, differ from
 * T64_SI_V2_FAMILY_COMMON_FIELDS; no descriptor 13 field changes, so the four
 * si-v2 profile hashes stay pinned. Later plans change behavior behind named
 * policies of this family only.
 */
#define T64_SI_V3_FAMILY_COMMON_FIELDS(boot_route_value, boot_status_value,   \
                                      rom_min_value, rom_max_value,           \
                                      rom_order_value, asset_sha_value,       \
                                      payload_sha_value, policy_sha_value,    \
                                      seed_version_value)                     \
        .console_target = "NUS-CPU-03", \
        .console_qualification = "unqualified-target-software-seed", \
        .tv_standard = T64_TV_NTSC, \
        .region = T64_REGION_US, \
        .media_kind = T64_MEDIA_CARTRIDGE, \
        .rdram_bytes = T64_BASE_RAM_BYTES, \
        .expansion_bytes = 0u, \
        .peripheral_flags = T64_PERIPHERAL_STANDARD_CONTROLLER_PORT0, \
        .boot_route = boot_route_value, \
        .boot_status = boot_status_value, \
        .guest_tick_unit = "model-rsp-cycle", \
        .cpu_rsp_ratio_numerator = 1u, \
        .cpu_rsp_ratio_denominator = 1u, \
        .synchronization_quantum = 1u, \
        .timing_tier = "t1-instruction-cost-v1", \
        .scheduler_version = "tick-sequence-fifo-v1", \
        .pi_model_version = "pi_dma_bounded_cart_v1", \
        .sp_model_version = "rsp-functional-issue-dma-divider-sp-dma-beat-priority-v1", \
        .rom_min_bytes = rom_min_value, \
        .rom_max_bytes = rom_max_value, \
        .event_queue_capacity = 256u, \
        .sequence_width_bits = 64u, \
        .advance_event_budget = 4096u, \
        .pi_duration_base_ticks = 1u, \
        .pi_duration_bytes_divisor = 2u, \
        .sp_duration_base_rsp_cycles = 12u, \
        .sp_duration_bytes_divisor = 8u, \
        .rom_order_policy = rom_order_value, \
        .event_order_policy = "tick-sequence-fifo-v1", \
        .queue_exhaustion_policy = "reject-before-mutation-v1", \
        .sequence_exhaustion_policy = "reject-before-mutation-v1", \
        .advance_budget_policy = "bounded-4096-events-v1", \
        .guest_time_bound_policy = "inclusive-idle-advance-v1", \
        .halt_precedence_policy = "halt-at-bound-wins-v1", \
        .pi_register_policy = "bounded-pi-register-and-cart-dma-v1", \
        .sp_register_policy = "rsp-issue-status-dma-sp-break-resume-v1", \
        .device_error_policy = "sticky-pi-error-v1", \
        .dma_cancel_policy = "token-match-complete-once-v1", \
        .dma_visibility_policy = "rsp-one-beat-per-issue-v1", \
        .rdp_work_policy = \
            "dpc-fetch-effect-tmem-copy-tri-tex-comb-blend-depth-row-v8", \
        .vi_clock_policy = \
            "rsp62500000-ntsc48681812-halfline-rational-v2", \
        .rdp_noise_policy = "xorshift32-seed-1-v1", \
        .rdp_undefined_color_policy = "zero-color-v1", \
        .vi_output_policy = \
            "5551-8888-aa53mdtl-q8f-df3-dvmed-bq20f-gd16r8-sqrt255-pcspan-v3", \
        .rdp_triangle_policy = \
            "triangle-twos-complement-q16-logical-coverage-texture-policy-v1", \
        .rdp_combiner_policy = "rgb8-a5-unity32-floor-sidecar-v1", \
        .rdp_depth_policy = \
            "z-q16-floor8192-cfloor-p15s3-dzmax-eq-icvg-xlu-decal-h2-v1", \
        .ai_policy = "fetched-rdram-stereo-s16be-rational-62500000-v1", \
        .si_policy = "si-hle-joybus-wire-v1", \
        .save_policy = "save-explicit-eeprom4k16k-sram32k-busy6ms-v1", \
        .descriptor_version = 14u, \
        .machine_model_version = 22u, \
        .state_serialization_version = 27u, \
        .asset_sha256 = asset_sha_value, \
        .payload_sha256 = payload_sha_value, \
        .boot_policy_sha256 = policy_sha_value, \
        .hle_seed_reset_version = seed_version_value,

/*
 * Phase 22 retail family (descriptor 15, model 22, state 27; plan 22-01): the
 * same field list and policies as T64_SI_V3_FAMILY_COMMON_FIELDS, with
 * descriptor version 15. The descriptor version stays a literal in this macro
 * body so the provisional-profile parser can read the registered version.
 * Keeping the four si-v3 descriptors on their own macro leaves them
 * byte-identical.
 */
#define T64_SI_V3_RETAIL_FAMILY_COMMON_FIELDS(                               \
    boot_route_value, boot_status_value, rom_min_value, rom_max_value,        \
    rom_order_value, asset_sha_value, payload_sha_value, policy_sha_value,    \
    seed_version_value)                                                       \
        .console_target = "NUS-CPU-03", \
        .console_qualification = "unqualified-target-software-seed", \
        .tv_standard = T64_TV_NTSC, \
        .region = T64_REGION_US, \
        .media_kind = T64_MEDIA_CARTRIDGE, \
        .rdram_bytes = T64_BASE_RAM_BYTES, \
        .expansion_bytes = 0u, \
        .peripheral_flags = T64_PERIPHERAL_STANDARD_CONTROLLER_PORT0, \
        .boot_route = boot_route_value, \
        .boot_status = boot_status_value, \
        .guest_tick_unit = "model-rsp-cycle", \
        .cpu_rsp_ratio_numerator = 1u, \
        .cpu_rsp_ratio_denominator = 1u, \
        .synchronization_quantum = 1u, \
        .timing_tier = "t1-instruction-cost-v1", \
        .scheduler_version = "tick-sequence-fifo-v1", \
        .pi_model_version = "pi_dma_bounded_cart_v1", \
        .sp_model_version = "rsp-functional-issue-dma-divider-sp-dma-beat-priority-v1", \
        .rom_min_bytes = rom_min_value, \
        .rom_max_bytes = rom_max_value, \
        .event_queue_capacity = 256u, \
        .sequence_width_bits = 64u, \
        .advance_event_budget = 4096u, \
        .pi_duration_base_ticks = 1u, \
        .pi_duration_bytes_divisor = 2u, \
        .sp_duration_base_rsp_cycles = 12u, \
        .sp_duration_bytes_divisor = 8u, \
        .rom_order_policy = rom_order_value, \
        .event_order_policy = "tick-sequence-fifo-v1", \
        .queue_exhaustion_policy = "reject-before-mutation-v1", \
        .sequence_exhaustion_policy = "reject-before-mutation-v1", \
        .advance_budget_policy = "bounded-4096-events-v1", \
        .guest_time_bound_policy = "inclusive-idle-advance-v1", \
        .halt_precedence_policy = "halt-at-bound-wins-v1", \
        .pi_register_policy = "bounded-pi-register-and-cart-dma-v1", \
        .sp_register_policy = "rsp-issue-status-dma-sp-break-resume-v1", \
        .device_error_policy = "sticky-pi-error-v1", \
        .dma_cancel_policy = "token-match-complete-once-v1", \
        .dma_visibility_policy = "rsp-one-beat-per-issue-v1", \
        .rdp_work_policy = \
            "dpc-fetch-effect-tmem-copy-tri-tex-comb-blend-depth-row-v8", \
        .vi_clock_policy = \
            "rsp62500000-ntsc48681812-halfline-rational-v2", \
        .rdp_noise_policy = "xorshift32-seed-1-v1", \
        .rdp_undefined_color_policy = "zero-color-v1", \
        .vi_output_policy = \
            "5551-8888-aa53mdtl-q8f-df3-dvmed-bq20f-gd16r8-sqrt255-pcspan-v3", \
        .rdp_triangle_policy = \
            "triangle-twos-complement-q16-logical-coverage-texture-policy-v1", \
        .rdp_combiner_policy = "rgb8-a5-unity32-floor-sidecar-v1", \
        .rdp_depth_policy = \
            "z-q16-floor8192-cfloor-p15s3-dzmax-eq-icvg-xlu-decal-h2-v1", \
        .ai_policy = "fetched-rdram-stereo-s16be-rational-62500000-v1", \
        .si_policy = "si-hle-joybus-wire-v1", \
        .save_policy = "save-explicit-eeprom4k16k-sram32k-busy6ms-v1", \
        .descriptor_version = 15u, \
        .machine_model_version = 22u, \
        .state_serialization_version = 27u, \
        .asset_sha256 = asset_sha_value, \
        .payload_sha256 = payload_sha_value, \
        .boot_policy_sha256 = policy_sha_value, \
        .hle_seed_reset_version = seed_version_value,

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_b_t1_si_v3_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3",
        .save_kind = T64_SAVE_NONE,
        T64_SI_V3_FAMILY_COMMON_FIELDS(
            "hle-pif+open-ipl3", "prepared-rdram-b-t1-si-v3", 4096u,
            T64_VR4300_OPENIPL3_ROM_LIMIT,
            T64_VR4300_OPENIPL3_FLAT_ENTRY_POLICY,
            T64_OPENIPL3_ASSET_SHA256_BYTES,
            T64_OPENIPL3_PAYLOAD_SHA256_BYTES,
            T64_RDRAM_B_T1_POLICY_SHA256_BYTES, 3u)};

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_b_t1_si_v3_e4k_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-e4k",
        .save_kind = T64_SAVE_EEPROM_4K,
        T64_SI_V3_FAMILY_COMMON_FIELDS(
            "hle-pif+open-ipl3", "prepared-rdram-b-t1-si-v3", 4096u,
            T64_VR4300_OPENIPL3_ROM_LIMIT,
            T64_VR4300_OPENIPL3_FLAT_ENTRY_POLICY,
            T64_OPENIPL3_ASSET_SHA256_BYTES,
            T64_OPENIPL3_PAYLOAD_SHA256_BYTES,
            T64_RDRAM_B_T1_POLICY_SHA256_BYTES, 3u)};

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_b_t1_si_v3_e16k_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-e16k",
        .save_kind = T64_SAVE_EEPROM_16K,
        T64_SI_V3_FAMILY_COMMON_FIELDS(
            "hle-pif+open-ipl3", "prepared-rdram-b-t1-si-v3", 4096u,
            T64_VR4300_OPENIPL3_ROM_LIMIT,
            T64_VR4300_OPENIPL3_FLAT_ENTRY_POLICY,
            T64_OPENIPL3_ASSET_SHA256_BYTES,
            T64_OPENIPL3_PAYLOAD_SHA256_BYTES,
            T64_RDRAM_B_T1_POLICY_SHA256_BYTES, 3u)};

static const t64_profile_descriptor
    ntsc_cart_4m_openipl3_rdram_b_t1_si_v3_s32k_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k",
        .save_kind = T64_SAVE_SRAM_32K,
        T64_SI_V3_FAMILY_COMMON_FIELDS(
            "hle-pif+open-ipl3", "prepared-rdram-b-t1-si-v3", 4096u,
            T64_VR4300_OPENIPL3_ROM_LIMIT,
            T64_VR4300_OPENIPL3_FLAT_ENTRY_POLICY,
            T64_OPENIPL3_ASSET_SHA256_BYTES,
            T64_OPENIPL3_PAYLOAD_SHA256_BYTES,
            T64_RDRAM_B_T1_POLICY_SHA256_BYTES, 3u)};

static const t64_profile_descriptor
    ntsc_cart_4m_libdragon_fontfree_v1_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = T64_PHASE17_PROFILE_ID,
        .save_kind = T64_SAVE_NONE,
        T64_SI_V3_FAMILY_COMMON_FIELDS(
            T64_PHASE17_BOOT_ROUTE, T64_PHASE17_BOOT_STATUS,
            T64_PHASE17_ROM_BYTES, T64_PHASE17_ROM_BYTES,
            T64_PHASE17_ROM_ORDER_POLICY, T64_PHASE17_ASSET_SHA256_BYTES,
            T64_PHASE17_PAYLOAD_SHA256_BYTES,
            T64_PHASE17_BOOT_POLICY_SHA256_BYTES, 4u)};

/* Phase 22 retail profile (descriptor 15, model 22, state 27; plan 22-01): the
 * ROM's own IPL3 at DMEM 0x40 / PC 0xA4000040. No pinned asset, payload or
 * boot-policy digest exists, so the three digest fields are zero. The four
 * existing si-v3 descriptors and T64_SI_V3_FAMILY_COMMON_FIELDS are unchanged.
 * Plan 23-05 gives the retail profile its advertised EEPROM 4 Kbit save device
 * (save_kind T64_SAVE_EEPROM_4K); the policy text and every other descriptor
 * field stay unchanged. */
static const t64_profile_descriptor
    ntsc_cart_4m_retail_local_v1_profile = {
        .struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE,
        .profile_id = T64_RETAIL_PROFILE_ID,
        .save_kind = T64_SAVE_EEPROM_4K,
        T64_SI_V3_RETAIL_FAMILY_COMMON_FIELDS(
            T64_RETAIL_BOOT_ROUTE, T64_RETAIL_BOOT_STATUS,
            T64_RETAIL_ROM_MIN_BYTES, T64_RETAIL_ROM_MAX_BYTES,
            T64_RETAIL_ROM_ORDER_POLICY, T64_RETAIL_ZERO_SHA256_BYTES,
            T64_RETAIL_ZERO_SHA256_BYTES, T64_RETAIL_ZERO_SHA256_BYTES, 3u)};

static const uint8_t openipl3_asset_sha256[T64_DIGEST_SIZE] =
    T64_OPENIPL3_ASSET_SHA256_BYTES;
static const uint8_t openipl3_payload_sha256[T64_DIGEST_SIZE] =
    T64_OPENIPL3_PAYLOAD_SHA256_BYTES;
static const uint8_t openipl3_policy_sha256[T64_DIGEST_SIZE] =
    T64_OPENIPL3_POLICY_SHA256_BYTES;
static const uint8_t vr4300_openipl3_policy_sha256[T64_DIGEST_SIZE] =
    T64_VR4300_OPENIPL3_POLICY_SHA256_BYTES;

static size_t bounded_text_length(const char *text, size_t capacity) {
  size_t length = 0u;

  while (length < capacity && text[length] != '\0') {
    length++;
  }
  return length;
}

static bool bounded_text_equal(const char *left, size_t left_capacity,
                               const char *right, size_t right_capacity) {
  size_t left_length;
  size_t right_length;

  if (left == NULL || right == NULL) {
    return false;
  }
  left_length = bounded_text_length(left, left_capacity);
  right_length = bounded_text_length(right, right_capacity);
  return left_length == right_length &&
         memcmp(left, right, left_length) == 0;
}

static bool has_openipl3_profile_id(const t64_profile_descriptor *profile) {
  static const char profile_id[] = "ntsc-cart-4m-openipl3-warm-v1";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_vr4300_openipl3_profile_id(
    const t64_profile_descriptor *profile) {
  static const char profile_id[] = "ntsc-cart-4m-openipl3-vr4300-v1";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_vr4300_compat_profile_id(
    const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-vr4300-compat-v1";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_vr4300_compat_v2_profile_id(
    const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-vr4300-compat-v2";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_rsp_functional_profile_id(
    const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-rsp-functional-v1";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_rdram_a_t1_profile_id(
    const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-a-t1-v1";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_rdram_b_t1_profile_id(
    const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-v1";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_rdp_vi_profile_id(const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-v2";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_rdp_vi_v8_profile_id(const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-v8";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_rdp_vi_filter_v9_profile_id(
    const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-filter-v9";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_rdp_vi_filter_v9_ai_v1_profile_id(
    const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-filter-v9-ai-v1";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool is_ai_profile(const t64_profile_descriptor *profile) {
  return profile != NULL && profile->descriptor_version == 11u &&
         has_rdp_vi_filter_v9_ai_v1_profile_id(profile);
}

/* Phase 9 composite family ids (descriptor 12): the stem has no save device;
 * the suffixed ids select EEPROM 4 Kbit, EEPROM 16 Kbit or SRAM 32 KiB. */
static bool has_si_profile_id(const t64_profile_descriptor *profile) {
  static const char profile_id[] = "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_si_e4k_profile_id(const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-e4k";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_si_e16k_profile_id(const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-e16k";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_si_s32k_profile_id(const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-s32k";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_si_family_profile_id(const t64_profile_descriptor *profile) {
  return has_si_profile_id(profile) || has_si_e4k_profile_id(profile) ||
         has_si_e16k_profile_id(profile) || has_si_s32k_profile_id(profile);
}

static bool is_si_profile(const t64_profile_descriptor *profile) {
  return profile != NULL && profile->descriptor_version == 12u &&
         has_si_family_profile_id(profile);
}

/* Phase 10 composite family ids (descriptor 13, plan 10-09): the same four
 * save selections under the si-v2 names. */
static bool has_si_v2_profile_id(const t64_profile_descriptor *profile) {
  static const char profile_id[] = "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_si_v2_e4k_profile_id(const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-e4k";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_si_v2_e16k_profile_id(const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-e16k";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_si_v2_s32k_profile_id(const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_si_v2_family_profile_id(
    const t64_profile_descriptor *profile) {
  return has_si_v2_profile_id(profile) || has_si_v2_e4k_profile_id(profile) ||
         has_si_v2_e16k_profile_id(profile) ||
         has_si_v2_s32k_profile_id(profile);
}

static bool is_si_v2_profile(const t64_profile_descriptor *profile) {
  return profile != NULL && profile->descriptor_version == 13u &&
         has_si_v2_family_profile_id(profile);
}

/* Phase 13 composite family ids (descriptor 14, plan 13-09): the same four
 * save selections under the si-v3 names. */
static bool has_si_v3_profile_id(const t64_profile_descriptor *profile) {
  static const char profile_id[] = "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_si_v3_e4k_profile_id(const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-e4k";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_si_v3_e16k_profile_id(const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-e16k";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_si_v3_s32k_profile_id(const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_si_v3_family_profile_id(
    const t64_profile_descriptor *profile) {
  return has_si_v3_profile_id(profile) || has_si_v3_e4k_profile_id(profile) ||
         has_si_v3_e16k_profile_id(profile) ||
         has_si_v3_s32k_profile_id(profile);
}

static bool has_phase17_profile_id(const t64_profile_descriptor *profile) {
  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            T64_PHASE17_PROFILE_ID,
                            sizeof T64_PHASE17_PROFILE_ID);
}

bool is_phase17_profile(const t64_profile_descriptor *profile) {
  uint8_t candidate_digest[T64_DIGEST_SIZE];
  uint8_t canonical_digest[T64_DIGEST_SIZE];

  if (profile == NULL || profile->descriptor_version != 14u ||
      profile->machine_model_version != 22u ||
      profile->state_serialization_version != 27u ||
      !has_phase17_profile_id(profile) ||
      t64_profile_hash(profile, candidate_digest) != T64_STATUS_OK ||
      t64_profile_hash(&ntsc_cart_4m_libdragon_fontfree_v1_profile,
                       canonical_digest) != T64_STATUS_OK) {
    return false;
  }
  return memcmp(candidate_digest, canonical_digest,
                sizeof candidate_digest) == 0;
}

static bool is_si_v3_profile(const t64_profile_descriptor *profile) {
  return profile != NULL && profile->descriptor_version == 14u &&
         has_si_v3_family_profile_id(profile);
}

/* Phase 22 retail profile (plan 22-01): the additive descriptor 15 identity.
 * The canonical-hash check mirrors is_phase17_profile so a hand-built
 * descriptor 15 with the right id but altered policy fields is not this
 * profile. */
static bool has_retail_profile_id(const t64_profile_descriptor *profile) {
  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            T64_RETAIL_PROFILE_ID,
                            sizeof T64_RETAIL_PROFILE_ID);
}

bool t64i_is_retail_profile(const t64_profile_descriptor *profile) {
  uint8_t candidate_digest[T64_DIGEST_SIZE];
  uint8_t canonical_digest[T64_DIGEST_SIZE];

  if (profile == NULL || profile->descriptor_version != 15u ||
      profile->machine_model_version != 22u ||
      profile->state_serialization_version != 27u ||
      !has_retail_profile_id(profile) ||
      t64_profile_hash(profile, candidate_digest) != T64_STATUS_OK ||
      t64_profile_hash(&ntsc_cart_4m_retail_local_v1_profile,
                       canonical_digest) != T64_STATUS_OK) {
    return false;
  }
  return memcmp(candidate_digest, canonical_digest,
                sizeof candidate_digest) == 0;
}

/* The AI and composite families share the inherited device storage. */
static bool is_ai_family_profile(const t64_profile_descriptor *profile) {
  return is_ai_profile(profile) || is_si_profile(profile) ||
         is_si_v2_profile(profile) || is_si_v3_profile(profile) ||
         is_phase17_profile(profile) || t64i_is_retail_profile(profile);
}

static bool has_rdp_triangle_profile_id(
    const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-triangle-v3";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_rdp_texture_profile_id(
    const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-texture-v4";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_rdp_combiner_profile_id(
    const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-combiner-v5";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_rdp_blender_profile_id(
    const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-blender-v6";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_rdp_depth_profile_id(
    const t64_profile_descriptor *profile) {
  static const char profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-depth-v7";

  return profile != NULL &&
         bounded_text_equal(profile->profile_id,
                            sizeof profile->profile_id,
                            profile_id, sizeof profile_id);
}

static bool has_pinned_openipl3_profile_id(
    const t64_profile_descriptor *profile) {
  return has_openipl3_profile_id(profile) ||
         has_vr4300_openipl3_profile_id(profile) ||
         has_vr4300_compat_profile_id(profile) ||
         has_vr4300_compat_v2_profile_id(profile) ||
         has_rsp_functional_profile_id(profile) ||
         has_rdram_a_t1_profile_id(profile) ||
         has_rdram_b_t1_profile_id(profile) ||
         has_rdp_vi_profile_id(profile) ||
         has_rdp_vi_v8_profile_id(profile) ||
         has_rdp_vi_filter_v9_profile_id(profile) ||
         has_rdp_vi_filter_v9_ai_v1_profile_id(profile) ||
         has_si_family_profile_id(profile) ||
         has_si_v2_family_profile_id(profile) ||
         has_si_v3_family_profile_id(profile) ||
         has_rdp_triangle_profile_id(profile) ||
         has_rdp_texture_profile_id(profile) ||
         has_rdp_combiner_profile_id(profile) ||
         has_rdp_blender_profile_id(profile) ||
         has_rdp_depth_profile_id(profile);
}

static bool is_openipl3_profile(const t64_profile_descriptor *profile) {
  uint8_t candidate_digest[T64_DIGEST_SIZE];
  uint8_t canonical_digest[T64_DIGEST_SIZE];

  if (profile == NULL || profile->descriptor_version != 2u ||
      !has_openipl3_profile_id(profile) ||
      t64_profile_hash(profile, candidate_digest) != T64_STATUS_OK ||
      t64_profile_hash(&ntsc_cart_4m_openipl3_warm_profile,
                       canonical_digest) != T64_STATUS_OK) {
    return false;
  }
  return memcmp(candidate_digest, canonical_digest,
                sizeof candidate_digest) == 0;
}

static bool is_vr4300_openipl3_profile(
    const t64_profile_descriptor *profile) {
  uint8_t candidate_digest[T64_DIGEST_SIZE];
  uint8_t canonical_digest[T64_DIGEST_SIZE];

  if (profile == NULL || profile->descriptor_version != 3u ||
      !has_vr4300_openipl3_profile_id(profile) ||
      t64_profile_hash(profile, candidate_digest) != T64_STATUS_OK ||
      t64_profile_hash(&ntsc_cart_4m_openipl3_vr4300_profile,
                       canonical_digest) != T64_STATUS_OK) {
    return false;
  }
  return memcmp(candidate_digest, canonical_digest,
                sizeof candidate_digest) == 0;
}

static bool is_vr4300_compat_profile(
    const t64_profile_descriptor *profile) {
  const t64_profile_descriptor *canonical =
      has_vr4300_compat_v2_profile_id(profile)
          ? &ntsc_cart_4m_openipl3_vr4300_compat_v2_profile
          : &ntsc_cart_4m_openipl3_vr4300_compat_profile;
  uint8_t candidate_digest[T64_DIGEST_SIZE];
  uint8_t canonical_digest[T64_DIGEST_SIZE];

  if (profile == NULL || profile->descriptor_version != 3u ||
      (!has_vr4300_compat_profile_id(profile) &&
       !has_vr4300_compat_v2_profile_id(profile)) ||
      t64_profile_hash(profile, candidate_digest) != T64_STATUS_OK ||
      t64_profile_hash(canonical, canonical_digest) != T64_STATUS_OK) {
    return false;
  }
  return memcmp(candidate_digest, canonical_digest,
                sizeof candidate_digest) == 0;
}

static bool is_rsp_functional_profile(
    const t64_profile_descriptor *profile) {
  uint8_t candidate_digest[T64_DIGEST_SIZE];
  uint8_t canonical_digest[T64_DIGEST_SIZE];

  if (profile == NULL || profile->descriptor_version != 3u ||
      !has_rsp_functional_profile_id(profile) ||
      t64_profile_hash(profile, candidate_digest) != T64_STATUS_OK ||
      t64_profile_hash(&ntsc_cart_4m_openipl3_rsp_functional_profile,
                       canonical_digest) != T64_STATUS_OK) {
    return false;
  }
  return memcmp(candidate_digest, canonical_digest,
                sizeof candidate_digest) == 0;
}

static bool is_rdram_a_t1_profile(
    const t64_profile_descriptor *profile) {
  uint8_t candidate_digest[T64_DIGEST_SIZE];
  uint8_t canonical_digest[T64_DIGEST_SIZE];

  if (profile == NULL || profile->descriptor_version != 4u ||
      !has_rdram_a_t1_profile_id(profile) ||
      t64_profile_hash(profile, candidate_digest) != T64_STATUS_OK ||
      t64_profile_hash(&ntsc_cart_4m_openipl3_rdram_a_t1_profile,
                       canonical_digest) != T64_STATUS_OK) {
    return false;
  }
  return memcmp(candidate_digest, canonical_digest,
                sizeof candidate_digest) == 0;
}

static bool is_rdram_b_t1_profile(
    const t64_profile_descriptor *profile) {
  uint8_t candidate_digest[T64_DIGEST_SIZE];
  uint8_t canonical_digest[T64_DIGEST_SIZE];
  const t64_profile_descriptor *canonical;

  if (profile == NULL ||
      ((!has_rdram_b_t1_profile_id(profile) ||
        profile->descriptor_version != 4u) &&
       (!has_rdp_vi_profile_id(profile) ||
        profile->descriptor_version != 6u) &&
       (!has_rdp_triangle_profile_id(profile) ||
        profile->descriptor_version != 7u) &&
       (!has_rdp_texture_profile_id(profile) ||
        profile->descriptor_version != 7u) &&
       (!has_rdp_combiner_profile_id(profile) ||
        profile->descriptor_version != 8u) &&
       (!has_rdp_blender_profile_id(profile) ||
        profile->descriptor_version != 9u) &&
       (!has_rdp_depth_profile_id(profile) ||
        profile->descriptor_version != 10u) &&
       (!has_rdp_vi_v8_profile_id(profile) ||
        profile->descriptor_version != 10u) &&
       (!has_rdp_vi_filter_v9_profile_id(profile) ||
        profile->descriptor_version != 10u) &&
       (!has_rdp_vi_filter_v9_ai_v1_profile_id(profile) ||
        profile->descriptor_version != 11u) &&
       (!has_si_family_profile_id(profile) ||
        profile->descriptor_version != 12u) &&
       (!has_si_v2_family_profile_id(profile) ||
        profile->descriptor_version != 13u) &&
       (!has_si_v3_family_profile_id(profile) ||
        profile->descriptor_version != 14u) &&
       (!has_phase17_profile_id(profile) ||
        profile->descriptor_version != 14u))) {
    return false;
  }
  if (has_phase17_profile_id(profile)) {
    canonical = &ntsc_cart_4m_libdragon_fontfree_v1_profile;
  } else if (has_si_v3_profile_id(profile)) {
    canonical = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v3_profile;
  } else if (has_si_v3_e4k_profile_id(profile)) {
    canonical = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v3_e4k_profile;
  } else if (has_si_v3_e16k_profile_id(profile)) {
    canonical = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v3_e16k_profile;
  } else if (has_si_v3_s32k_profile_id(profile)) {
    canonical = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v3_s32k_profile;
  } else if (has_si_v2_profile_id(profile)) {
    canonical = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v2_profile;
  } else if (has_si_v2_e4k_profile_id(profile)) {
    canonical = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v2_e4k_profile;
  } else if (has_si_v2_e16k_profile_id(profile)) {
    canonical = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v2_e16k_profile;
  } else if (has_si_v2_s32k_profile_id(profile)) {
    canonical = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v2_s32k_profile;
  } else if (has_si_profile_id(profile)) {
    canonical = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v1_profile;
  } else if (has_si_e4k_profile_id(profile)) {
    canonical = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v1_e4k_profile;
  } else if (has_si_e16k_profile_id(profile)) {
    canonical = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v1_e16k_profile;
  } else if (has_si_s32k_profile_id(profile)) {
    canonical = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v1_s32k_profile;
  } else if (has_rdp_depth_profile_id(profile)) {
    canonical = &ntsc_cart_4m_openipl3_rdram_b_t1_rdp_depth_profile;
  } else if (has_rdp_vi_filter_v9_ai_v1_profile_id(profile)) {
    canonical =
        &ntsc_cart_4m_openipl3_rdram_b_t1_rdp_vi_filter_v9_ai_v1_profile;
  } else if (has_rdp_vi_filter_v9_profile_id(profile)) {
    canonical =
        &ntsc_cart_4m_openipl3_rdram_b_t1_rdp_vi_filter_v9_profile;
  } else if (has_rdp_vi_v8_profile_id(profile)) {
    canonical = &ntsc_cart_4m_openipl3_rdram_b_t1_rdp_vi_v8_profile;
  } else if (has_rdp_blender_profile_id(profile)) {
    canonical = &ntsc_cart_4m_openipl3_rdram_b_t1_rdp_blender_profile;
  } else if (has_rdp_combiner_profile_id(profile)) {
    canonical = &ntsc_cart_4m_openipl3_rdram_b_t1_rdp_combiner_profile;
  } else if (has_rdp_texture_profile_id(profile)) {
    canonical = &ntsc_cart_4m_openipl3_rdram_b_t1_rdp_texture_profile;
  } else if (has_rdp_triangle_profile_id(profile)) {
    canonical = &ntsc_cart_4m_openipl3_rdram_b_t1_rdp_triangle_profile;
  } else if (has_rdp_vi_profile_id(profile)) {
    canonical = &ntsc_cart_4m_openipl3_rdram_b_t1_rdp_vi_profile;
  } else {
    canonical = &ntsc_cart_4m_openipl3_rdram_b_t1_profile;
  }
  if (
      t64_profile_hash(profile, candidate_digest) != T64_STATUS_OK ||
      t64_profile_hash(canonical, canonical_digest) != T64_STATUS_OK) {
    return false;
  }
  return memcmp(candidate_digest, canonical_digest,
                sizeof candidate_digest) == 0;
}

static bool is_vr4300_cpu_profile(const t64_profile_descriptor *profile) {
  return is_vr4300_openipl3_profile(profile) ||
         is_vr4300_compat_profile(profile) ||
         is_rsp_functional_profile(profile) ||
         is_rdram_a_t1_profile(profile) ||
         is_rdram_b_t1_profile(profile) || is_phase17_profile(profile);
}

static bool is_pinned_openipl3_profile(
    const t64_profile_descriptor *profile) {
  return is_openipl3_profile(profile) ||
         is_vr4300_cpu_profile(profile);
}

static uint32_t read_be32(const uint8_t *bytes) {
  return ((uint32_t)bytes[0] << 24) | ((uint32_t)bytes[1] << 16) |
         ((uint32_t)bytes[2] << 8) | (uint32_t)bytes[3];
}

static bool openipl3_source_asset_matches(const uint8_t *bytes,
                                          size_t length) {
  t64_sha256_ctx context;
  uint8_t digest[T64_DIGEST_SIZE];

  if (bytes == NULL || length != 4096u) {
    return false;
  }
  t64_sha256_init(&context);
  t64_sha256_update(&context, bytes, length);
  t64_sha256_final(&context, digest);
  return memcmp(digest, openipl3_asset_sha256, sizeof digest) == 0;
}

static bool openipl3_authored_flat_rom_matches(
    const t64_profile_descriptor *profile, const uint8_t *bytes,
    size_t length) {
  static const uint8_t z64_magic[4] = {0x80u, 0x37u, 0x12u, 0x40u};
  t64_sha256_ctx context;
  uint8_t digest[T64_DIGEST_SIZE];
  uint32_t entry_pc;
  uint32_t load_bytes;
  uint32_t physical_entry;
  uint32_t rom_limit;
  size_t flat_length;

  if (profile == NULL) {
    return false;
  }
  rom_limit = is_vr4300_cpu_profile(profile)
                  ? T64_VR4300_OPENIPL3_ROM_LIMIT
                  : T64_OPENIPL3_ROM_LIMIT;

  if (bytes == NULL || length <= T64_OPENIPL3_AUTHORED_PAYLOAD_OFFSET ||
      length > (size_t)rom_limit || (length & 3u) != 0u ||
      memcmp(bytes, z64_magic, sizeof z64_magic) != 0) {
    return false;
  }
  t64_sha256_init(&context);
  t64_sha256_update(&context, bytes + UINT32_C(0x40), UINT32_C(0x0fc0));
  t64_sha256_final(&context, digest);
  if (memcmp(digest, openipl3_payload_sha256, sizeof digest) != 0) {
    return false;
  }

  entry_pc = read_be32(bytes + UINT32_C(0x08));
  load_bytes = read_be32(bytes + UINT32_C(0x10));
  physical_entry = entry_pc & UINT32_C(0x1fffffff);
  flat_length = length - (size_t)T64_OPENIPL3_AUTHORED_PAYLOAD_OFFSET;
  return (entry_pc & UINT32_C(0xe0000000)) == UINT32_C(0x80000000) &&
         (entry_pc & UINT32_C(3)) == 0u && load_bytes > 0u &&
         (size_t)load_bytes == flat_length &&
         physical_entry < T64_BASE_RAM_BYTES &&
         (uint64_t)physical_entry + (uint64_t)load_bytes <=
             (uint64_t)T64_BASE_RAM_BYTES;
}

static bool openipl3_asset_matches(const t64_profile_descriptor *profile,
                                  const uint8_t *bytes, size_t length) {
  return openipl3_source_asset_matches(bytes, length) ||
         openipl3_authored_flat_rom_matches(profile, bytes, length);
}

static bool phase17_rom_matches(const uint8_t *bytes, size_t length) {
  static const uint8_t z64_magic[4] = {0x80u, 0x37u, 0x12u, 0x40u};
  static const uint8_t asset_sha256[T64_DIGEST_SIZE] =
      T64_PHASE17_ASSET_SHA256_BYTES;
  static const uint8_t payload_sha256[T64_DIGEST_SIZE] =
      T64_PHASE17_PAYLOAD_SHA256_BYTES;
  static const uint8_t rom_sha256[T64_DIGEST_SIZE] =
      T64_PHASE17_ROM_SHA256_BYTES;
  t64_sha256_ctx context;
  uint8_t digest[T64_DIGEST_SIZE];

  if (bytes == NULL || length != (size_t)T64_PHASE17_ROM_BYTES ||
      memcmp(bytes, z64_magic, sizeof z64_magic) != 0) {
    return false;
  }

  t64_sha256_init(&context);
  t64_sha256_update(&context, bytes, length);
  t64_sha256_final(&context, digest);
  if (memcmp(digest, rom_sha256, sizeof digest) != 0) {
    return false;
  }

  t64_sha256_init(&context);
  t64_sha256_update(&context, bytes, T64_PHASE17_PACKAGED_PREFIX_BYTES);
  t64_sha256_final(&context, digest);
  if (memcmp(digest, asset_sha256, sizeof digest) != 0) {
    return false;
  }

  t64_sha256_init(&context);
  t64_sha256_update(&context,
                    bytes + T64_PHASE17_PAYLOAD_ROM_OFFSET,
                    T64_PHASE17_PAYLOAD_BYTES);
  t64_sha256_final(&context, digest);
  return memcmp(digest, payload_sha256, sizeof digest) == 0;
}

typedef struct {
  uint8_t *bytes;
  size_t offset;
  t64_sha256_ctx *hash;
} profile_writer;

static bool profile_text_is_valid(const char *text, size_t capacity) {
  size_t length = bounded_text_length(text, capacity);

  return length > 0u && length < capacity;
}

static bool profile_fields_are_valid(const t64_profile_descriptor *profile) {
#define T64_PROFILE_TEXT_OK(field)                                            \
  profile_text_is_valid(profile->field, sizeof profile->field)
  return profile != NULL && T64_PROFILE_TEXT_OK(profile_id) &&
         T64_PROFILE_TEXT_OK(console_target) &&
         T64_PROFILE_TEXT_OK(console_qualification) &&
         T64_PROFILE_TEXT_OK(boot_route) && T64_PROFILE_TEXT_OK(boot_status) &&
         T64_PROFILE_TEXT_OK(guest_tick_unit) &&
         T64_PROFILE_TEXT_OK(timing_tier) &&
         T64_PROFILE_TEXT_OK(scheduler_version) &&
         T64_PROFILE_TEXT_OK(pi_model_version) &&
         T64_PROFILE_TEXT_OK(sp_model_version) &&
         T64_PROFILE_TEXT_OK(rom_order_policy) &&
         T64_PROFILE_TEXT_OK(event_order_policy) &&
         T64_PROFILE_TEXT_OK(queue_exhaustion_policy) &&
         T64_PROFILE_TEXT_OK(sequence_exhaustion_policy) &&
         T64_PROFILE_TEXT_OK(advance_budget_policy) &&
         T64_PROFILE_TEXT_OK(guest_time_bound_policy) &&
         T64_PROFILE_TEXT_OK(halt_precedence_policy) &&
         T64_PROFILE_TEXT_OK(pi_register_policy) &&
         T64_PROFILE_TEXT_OK(sp_register_policy) &&
         T64_PROFILE_TEXT_OK(device_error_policy) &&
         T64_PROFILE_TEXT_OK(dma_cancel_policy) &&
         T64_PROFILE_TEXT_OK(dma_visibility_policy) &&
         /* Descriptors v5-v12 serialize the RDP/VI policy fields. Keep
          * the pre-v5 and unknown-version legacy byte layout unchanged. */
         ((profile->descriptor_version != 5u &&
           profile->descriptor_version != 6u &&
           profile->descriptor_version != 7u &&
           profile->descriptor_version != 8u &&
           profile->descriptor_version != 9u &&
           profile->descriptor_version != 10u &&
           profile->descriptor_version != 11u &&
           profile->descriptor_version != 12u &&
           profile->descriptor_version != 13u &&
           profile->descriptor_version != 14u &&
           profile->descriptor_version != 15u) ||
          (T64_PROFILE_TEXT_OK(rdp_work_policy) &&
           T64_PROFILE_TEXT_OK(vi_clock_policy) &&
           T64_PROFILE_TEXT_OK(rdp_noise_policy) &&
           T64_PROFILE_TEXT_OK(rdp_undefined_color_policy) &&
           T64_PROFILE_TEXT_OK(vi_output_policy))) &&
         ((profile->descriptor_version != 7u &&
           profile->descriptor_version != 8u &&
           profile->descriptor_version != 9u &&
           profile->descriptor_version != 10u &&
           profile->descriptor_version != 11u &&
           profile->descriptor_version != 12u &&
           profile->descriptor_version != 13u &&
           profile->descriptor_version != 14u &&
           profile->descriptor_version != 15u) ||
          T64_PROFILE_TEXT_OK(rdp_triangle_policy)) &&
         ((profile->descriptor_version != 8u &&
           profile->descriptor_version != 9u &&
           profile->descriptor_version != 10u &&
           profile->descriptor_version != 11u &&
           profile->descriptor_version != 12u &&
           profile->descriptor_version != 13u &&
           profile->descriptor_version != 14u &&
           profile->descriptor_version != 15u) ||
          T64_PROFILE_TEXT_OK(rdp_combiner_policy)) &&
         ((profile->descriptor_version != 10u &&
           profile->descriptor_version != 11u &&
           profile->descriptor_version != 12u &&
           profile->descriptor_version != 13u &&
           profile->descriptor_version != 14u &&
           profile->descriptor_version != 15u) ||
          T64_PROFILE_TEXT_OK(rdp_depth_policy)) &&
         ((profile->descriptor_version != 11u &&
           profile->descriptor_version != 12u &&
           profile->descriptor_version != 13u &&
           profile->descriptor_version != 14u &&
           profile->descriptor_version != 15u) ||
          T64_PROFILE_TEXT_OK(ai_policy)) &&
         ((profile->descriptor_version != 12u &&
           profile->descriptor_version != 13u &&
           profile->descriptor_version != 14u &&
           profile->descriptor_version != 15u) ||
          (T64_PROFILE_TEXT_OK(si_policy) &&
           T64_PROFILE_TEXT_OK(save_policy) &&
           /* Descriptors 12, 13 and 14 validate the numeric fields that older
            * versions only hash: a registered save device, only the standard
            * controller on port 0, and one quantum at a 1:1 ratio. */
           profile->save_kind <= T64_SAVE_SRAM_32K &&
           (profile->peripheral_flags &
            ~T64_PERIPHERAL_STANDARD_CONTROLLER_PORT0) == 0u &&
           profile->synchronization_quantum == 1u &&
           profile->cpu_rsp_ratio_numerator == 1u &&
           profile->cpu_rsp_ratio_denominator == 1u)) &&
         (profile->tv_standard == T64_TV_NTSC ||
          profile->tv_standard == T64_TV_PAL) &&
         (profile->region == T64_REGION_US ||
          profile->region == T64_REGION_EUROPE) &&
         profile->media_kind != 0u && profile->rdram_bytes > 0u &&
         profile->cpu_rsp_ratio_numerator > 0u &&
         profile->cpu_rsp_ratio_denominator > 0u &&
         profile->synchronization_quantum > 0u &&
         profile->rom_min_bytes >= 4096u &&
         profile->rom_max_bytes >= profile->rom_min_bytes &&
         profile->event_queue_capacity > 0u &&
         profile->sequence_width_bits > 0u &&
         profile->sequence_width_bits <= 64u &&
         profile->advance_event_budget > 0u &&
         profile->pi_duration_bytes_divisor > 0u &&
         profile->sp_duration_bytes_divisor > 0u &&
         profile->descriptor_version > 0u &&
         profile->machine_model_version > 0u &&
         profile->state_serialization_version > 0u;
#undef T64_PROFILE_TEXT_OK
}

static void profile_writer_bytes(profile_writer *writer, const uint8_t *bytes,
                                 size_t length) {
  if (writer->bytes != NULL) {
    (void)memcpy(writer->bytes + writer->offset, bytes, length);
  }
  if (writer->hash != NULL) {
    t64_sha256_update(writer->hash, bytes, length);
  }
  writer->offset += length;
}

static void profile_writer_u32(profile_writer *writer, uint32_t value) {
  uint8_t bytes[4];

  bytes[0] = (uint8_t)(value >> 24);
  bytes[1] = (uint8_t)(value >> 16);
  bytes[2] = (uint8_t)(value >> 8);
  bytes[3] = (uint8_t)value;
  profile_writer_bytes(writer, bytes, sizeof bytes);
}

static void profile_writer_text(profile_writer *writer, const char *text,
                                size_t capacity) {
  size_t length = bounded_text_length(text, capacity);

  profile_writer_u32(writer, (uint32_t)length);
  profile_writer_bytes(writer, (const uint8_t *)text, length);
}

static void write_openipl3_boot_metadata(
    profile_writer *writer, const t64_profile_descriptor *profile) {
  profile_writer_bytes(writer, profile->asset_sha256,
                       sizeof profile->asset_sha256);
  profile_writer_bytes(writer, profile->payload_sha256,
                       sizeof profile->payload_sha256);
  profile_writer_bytes(writer, profile->boot_policy_sha256,
                       sizeof profile->boot_policy_sha256);
  profile_writer_u32(writer, profile->hle_seed_reset_version);
}

static void write_profile(profile_writer *writer,
                          const t64_profile_descriptor *profile) {
  static const uint8_t domain[] = {'T', '6', '4', 'P', 'D', 'E', 'S', 'C'};

  profile_writer_bytes(writer, domain, sizeof domain);
  profile_writer_u32(writer, T64_PROFILE_SERIALIZATION_VERSION);
  profile_writer_text(writer, profile->profile_id,
                      sizeof profile->profile_id);
  profile_writer_text(writer, profile->console_target,
                      sizeof profile->console_target);
  profile_writer_text(writer, profile->console_qualification,
                      sizeof profile->console_qualification);
  profile_writer_u32(writer, profile->tv_standard);
  profile_writer_u32(writer, profile->region);
  profile_writer_u32(writer, profile->media_kind);
  profile_writer_u32(writer, profile->rdram_bytes);
  profile_writer_u32(writer, profile->expansion_bytes);
  profile_writer_u32(writer, profile->peripheral_flags);
  profile_writer_u32(writer, profile->save_kind);
  profile_writer_text(writer, profile->boot_route, sizeof profile->boot_route);
  profile_writer_text(writer, profile->boot_status,
                      sizeof profile->boot_status);
  profile_writer_text(writer, profile->guest_tick_unit,
                      sizeof profile->guest_tick_unit);
  profile_writer_u32(writer, profile->cpu_rsp_ratio_numerator);
  profile_writer_u32(writer, profile->cpu_rsp_ratio_denominator);
  profile_writer_u32(writer, profile->synchronization_quantum);
  profile_writer_text(writer, profile->timing_tier,
                      sizeof profile->timing_tier);
  profile_writer_text(writer, profile->scheduler_version,
                      sizeof profile->scheduler_version);
  profile_writer_text(writer, profile->pi_model_version,
                      sizeof profile->pi_model_version);
  profile_writer_text(writer, profile->sp_model_version,
                      sizeof profile->sp_model_version);
  profile_writer_u32(writer, profile->rom_min_bytes);
  profile_writer_u32(writer, profile->rom_max_bytes);
  profile_writer_u32(writer, profile->event_queue_capacity);
  profile_writer_u32(writer, profile->sequence_width_bits);
  profile_writer_u32(writer, profile->advance_event_budget);
  profile_writer_u32(writer, profile->pi_duration_base_ticks);
  profile_writer_u32(writer, profile->pi_duration_bytes_divisor);
  profile_writer_u32(writer, profile->sp_duration_base_rsp_cycles);
  profile_writer_u32(writer, profile->sp_duration_bytes_divisor);
  profile_writer_text(writer, profile->rom_order_policy,
                      sizeof profile->rom_order_policy);
  profile_writer_text(writer, profile->event_order_policy,
                      sizeof profile->event_order_policy);
  profile_writer_text(writer, profile->queue_exhaustion_policy,
                      sizeof profile->queue_exhaustion_policy);
  profile_writer_text(writer, profile->sequence_exhaustion_policy,
                      sizeof profile->sequence_exhaustion_policy);
  profile_writer_text(writer, profile->advance_budget_policy,
                      sizeof profile->advance_budget_policy);
  profile_writer_text(writer, profile->guest_time_bound_policy,
                      sizeof profile->guest_time_bound_policy);
  profile_writer_text(writer, profile->halt_precedence_policy,
                      sizeof profile->halt_precedence_policy);
  profile_writer_text(writer, profile->pi_register_policy,
                      sizeof profile->pi_register_policy);
  profile_writer_text(writer, profile->sp_register_policy,
                      sizeof profile->sp_register_policy);
  profile_writer_text(writer, profile->device_error_policy,
                      sizeof profile->device_error_policy);
  profile_writer_text(writer, profile->dma_cancel_policy,
                      sizeof profile->dma_cancel_policy);
  profile_writer_text(writer, profile->dma_visibility_policy,
                      sizeof profile->dma_visibility_policy);
  profile_writer_u32(writer, profile->descriptor_version);
  profile_writer_u32(writer, profile->machine_model_version);
  profile_writer_u32(writer, profile->state_serialization_version);
  if (profile->descriptor_version == 2u) {
    write_openipl3_boot_metadata(writer, profile);
  } else if (profile->descriptor_version == 3u) {
    /* Descriptor v3 explicitly carries all pinned boot metadata as well. */
    write_openipl3_boot_metadata(writer, profile);
  } else if (profile->descriptor_version == 4u) {
    /* Descriptor v4 binds the T1 boot-policy variants independently. */
    write_openipl3_boot_metadata(writer, profile);
  } else if (profile->descriptor_version == 5u ||
             profile->descriptor_version == 6u ||
             profile->descriptor_version == 7u ||
             profile->descriptor_version == 8u ||
             profile->descriptor_version == 9u ||
             profile->descriptor_version == 10u ||
             profile->descriptor_version == 11u ||
             profile->descriptor_version == 12u ||
             profile->descriptor_version == 13u ||
             profile->descriptor_version == 14u ||
             profile->descriptor_version == 15u) {
    /* Descriptors v5-v15 bind the RDP/VI software model and policies. */
    write_openipl3_boot_metadata(writer, profile);
    profile_writer_text(writer, profile->rdp_work_policy,
                        sizeof profile->rdp_work_policy);
    profile_writer_text(writer, profile->vi_clock_policy,
                        sizeof profile->vi_clock_policy);
    profile_writer_text(writer, profile->rdp_noise_policy,
                        sizeof profile->rdp_noise_policy);
    profile_writer_text(writer, profile->rdp_undefined_color_policy,
                        sizeof profile->rdp_undefined_color_policy);
    profile_writer_text(writer, profile->vi_output_policy,
                        sizeof profile->vi_output_policy);
    if (profile->descriptor_version == 7u ||
        profile->descriptor_version == 8u ||
        profile->descriptor_version == 9u ||
        profile->descriptor_version == 10u ||
        profile->descriptor_version == 11u ||
        profile->descriptor_version == 12u ||
        profile->descriptor_version == 13u ||
        profile->descriptor_version == 14u ||
        profile->descriptor_version == 15u) {
      profile_writer_text(writer, profile->rdp_triangle_policy,
                          sizeof profile->rdp_triangle_policy);
    }
    if (profile->descriptor_version == 8u ||
        profile->descriptor_version == 9u ||
        profile->descriptor_version == 10u ||
        profile->descriptor_version == 11u ||
        profile->descriptor_version == 12u ||
        profile->descriptor_version == 13u ||
        profile->descriptor_version == 14u ||
        profile->descriptor_version == 15u) {
      profile_writer_text(writer, profile->rdp_combiner_policy,
                          sizeof profile->rdp_combiner_policy);
    }
    if (profile->descriptor_version == 10u ||
        profile->descriptor_version == 11u ||
        profile->descriptor_version == 12u ||
        profile->descriptor_version == 13u ||
        profile->descriptor_version == 14u ||
        profile->descriptor_version == 15u) {
      profile_writer_text(writer, profile->rdp_depth_policy,
                          sizeof profile->rdp_depth_policy);
    }
    if (profile->descriptor_version == 11u ||
        profile->descriptor_version == 12u ||
        profile->descriptor_version == 13u ||
        profile->descriptor_version == 14u ||
        profile->descriptor_version == 15u) {
      profile_writer_text(writer, profile->ai_policy,
                          sizeof profile->ai_policy);
    }
    if (profile->descriptor_version == 12u ||
        profile->descriptor_version == 13u ||
        profile->descriptor_version == 14u ||
        profile->descriptor_version == 15u) {
      profile_writer_text(writer, profile->si_policy,
                          sizeof profile->si_policy);
      profile_writer_text(writer, profile->save_policy,
                          sizeof profile->save_policy);
    }
  }
}

static size_t profile_serialized_size(const t64_profile_descriptor *profile) {
  profile_writer writer = {NULL, 0u, NULL};

  write_profile(&writer, profile);
  return writer.offset;
}

static bool range_disjoint_from_object(t64_address_range candidate,
                                       const void *object, size_t size) {
  t64_address_range object_range;

  return t64_internal_make_range(object, size, &object_range) &&
         !t64_internal_ranges_overlap(candidate, object_range);
}

static bool machine_storage_disjoint_from_inputs(
    t64_address_range storage_range,
    const t64_host_allocator *allocator,
    const t64_profile_descriptor *profile, t64_machine **machine_out) {
  return range_disjoint_from_object(storage_range, allocator,
                                    sizeof *allocator) &&
         range_disjoint_from_object(storage_range, profile, sizeof *profile) &&
         range_disjoint_from_object(storage_range, machine_out,
                                    sizeof *machine_out);
}

static void release_bad_machine_storage(
    const t64_host_allocator *allocator, t64_host_storage storage,
    size_t required, const t64_profile_descriptor *profile,
    t64_machine **machine_out) {
  t64_address_range returned_range;
  t64_address_range requested_range;

  if (storage.data != NULL && allocator->release != NULL &&
      t64_internal_make_range(storage.data, storage.capacity,
                              &returned_range) &&
      t64_internal_make_range(storage.data, required, &requested_range) &&
      machine_storage_disjoint_from_inputs(returned_range, allocator, profile,
                                           machine_out) &&
      machine_storage_disjoint_from_inputs(requested_range, allocator,
                                           profile, machine_out)) {
    allocator->release(allocator->context, storage);
  }
}

void t64_machine_reset_execution_state(t64_machine *machine) {
  t64_pi_reset_machine_state(machine);
  t64_sp_reset_machine_state(machine);
  machine->tick = 0u;
  machine->instruction_count = 0u;
  machine->frame_event_count = 0u;
  machine->sticky_error_status = T64_STATUS_OK;
  machine->halted = false;
  machine->queue_head = 0u;
  machine->queue_count = 0u;
  machine->next_sequence = 0u;
  machine->sequence_exhausted = false;
}

static t64_status prepare_openipl3_warm_entry(t64_machine *machine) {
  const uint8_t *image = (const uint8_t *)machine->image_storage.data;

  machine->boot.source_offset = UINT32_C(0x40);
  machine->boot.payload_length = UINT32_C(0xfc0);
  machine->boot.dmem_offset = UINT32_C(0x40);
  machine->boot.entry_pc = UINT32_C(0xa4000040);
  machine->boot.boot_entry_pc = UINT32_C(0);
  machine->boot.seed_reset_version = UINT32_C(1);
  machine->boot.seed_s3_rom_type = UINT32_C(0);
  machine->boot.seed_s4_tv_type = UINT32_C(1);
  machine->boot.seed_s5_reset_type = UINT32_C(1);
  machine->boot.seed_s6_entropy = UINT32_C(0);
  machine->boot.seed_s7_boot_info_version = UINT32_C(1);
  (void)memcpy(machine->boot.asset_sha256, openipl3_asset_sha256,
               sizeof machine->boot.asset_sha256);
  (void)memcpy(machine->boot.payload_sha256, openipl3_payload_sha256,
               sizeof machine->boot.payload_sha256);
  (void)memcpy(machine->boot.policy_sha256, openipl3_policy_sha256,
               sizeof machine->boot.policy_sha256);
  (void)memcpy(machine->sp_dmem + machine->boot.dmem_offset,
               image + machine->boot.source_offset,
               machine->boot.payload_length);
  machine->cpu.gpr[19] = machine->boot.seed_s3_rom_type;
  machine->cpu.gpr[20] = machine->boot.seed_s4_tv_type;
  machine->cpu.gpr[21] = machine->boot.seed_s5_reset_type;
  machine->cpu.gpr[22] = machine->boot.seed_s6_entropy;
  machine->cpu.gpr[23] = machine->boot.seed_s7_boot_info_version;
  machine->cpu.pc = machine->boot.entry_pc;
  machine->cache.policy_version = UINT32_C(1);
  machine->guest_devices.policy_version = T64_WARM_DEVICE_POLICY_VERSION;
  machine->guest_devices.mi_version = 0u;
  machine->guest_devices.ri_select = 1u;
  machine->guest_devices.mi_version_known = true;
  machine->guest_devices.ri_select_known = true;
  machine->output.policy_version = T64_ISVIEWER_POLICY_VERSION;
  machine->boot.prepared = true;
  t64_trace_emit(machine, machine->tick, T64_TRACE_DEVICE_MACHINE,
                 T64_TRACE_KIND_CPU_ENTRY, machine->cpu.pc);
  return t64_cpu_schedule(machine);
}

static t64_status prepare_vr4300_software_seed(
    t64_machine *machine, bool t1_policy, bool rdram_protocol_policy) {
  machine->cpu.gpr[19] = machine->boot.seed_s3_rom_type;
  machine->cpu.gpr[20] = machine->boot.seed_s4_tv_type;
  machine->cpu.gpr[21] = machine->boot.seed_s5_reset_type;
  machine->cpu.gpr[22] = machine->boot.seed_s6_entropy;
  machine->cpu.gpr[23] = machine->boot.seed_s7_boot_info_version;
  machine->cpu.pc = machine->boot.entry_pc;
  machine->cpu.pc_full = t64_cpu_canonical_address(machine->cpu.pc);
  /*
   * Prepared software seed, not a cold-reset or NUS-CPU-03 measurement.
   * Config fixed fields/positions follow NEC U10504EJ7V0UMJ1 §5.4.6,
   * pp.151-153; the VR4300 implementation identifier follows §5.4.5, p.151.
   */
  machine->cpu.cp0[1] = UINT32_C(31); /* Random, selected prepared boundary. */
  machine->cpu.cp0[6] = UINT32_C(0);  /* Wired. */
  machine->cpu.cp0[12] = UINT32_C(0x34000000); /* CU0/CU1/FR; kernel. */
  machine->cpu.cp0[15] = UINT32_C(0x00000b00); /* PRId Imp 0x0b, Rev 0. */
  machine->cpu.cp0[16] = UINT32_C(0x7006e463);
  /* Count=Compare=0, phase=0, and no initial equality latch. */
  machine->cpu.cp0[9] = UINT32_C(0);
  machine->cpu.cp0[11] = UINT32_C(0);
  machine->cpu.last_pc_full = t64_cpu_canonical_address(0u);
  machine->cpu.delay_slot_pc_full = t64_cpu_canonical_address(0u);
  machine->cpu.delay_target_full = t64_cpu_canonical_address(0u);
  machine->cpu.stop_pc_full = t64_cpu_canonical_address(0u);
  machine->cpu.attempt_outcome = T64_CPU_ATTEMPT_NONE;
  machine->cpu.semantic_policy_version =
      t64_has_cpu_compat_extension_policy(machine) ? UINT32_C(3)
      : t64_has_cpu_compat_policy(machine) ? UINT32_C(2) : UINT32_C(1);
  machine->cpu.cp2_transfer_latch = UINT64_C(0);
  machine->cpu.count_sync_tick = machine->tick;
  machine->cpu.count_half_clock_phase = UINT32_C(0);
  machine->cpu.count_compare_deadline = UINT64_MAX;
  machine->cpu.count_equality_latch_generation = UINT64_C(0);
  machine->cpu.count_equality_latched = false;
  machine->cpu.linked_physical_address = UINT32_C(0);
  machine->cpu.linked_width = UINT32_C(0);
  machine->cpu.linked_valid = false;
  machine->cpu.fcr0 = UINT32_C(0x00000b00);
  machine->cpu.fcr31 = UINT32_C(0);
  machine->cache.policy_version = UINT32_C(2);
  machine->guest_devices.policy_version = T64_WARM_DEVICE_POLICY_VERSION;
  machine->guest_devices.mi_version = 0u;
  machine->guest_devices.ri_select =
      t1_policy ? (rdram_protocol_policy ? 0u : 5u) : 1u;
  machine->guest_devices.mi_version_known = true;
  machine->guest_devices.ri_select_known = true;
  machine->output.policy_version = T64_ISVIEWER_POLICY_VERSION;
  machine->boot.prepared = true;
  t64_trace_emit(machine, machine->tick, T64_TRACE_DEVICE_MACHINE,
                 T64_TRACE_KIND_CPU_ENTRY, machine->cpu.pc);
  return t64_cpu_schedule(machine);
}

static t64_status prepare_openipl3_vr4300_entry(t64_machine *machine) {
  const uint8_t *image = (const uint8_t *)machine->image_storage.data;
  bool t1_policy = t64_has_t1_policy(machine);
  bool rdram_protocol_policy = t64_has_rdram_protocol_policy(machine);

  machine->boot.source_offset = UINT32_C(0x40);
  machine->boot.payload_length = UINT32_C(0xfc0);
  machine->boot.dmem_offset = UINT32_C(0x40);
  machine->boot.entry_pc = UINT32_C(0xa4000040);
  machine->boot.boot_entry_pc = UINT32_C(0);
  machine->boot.seed_reset_version = t1_policy ? UINT32_C(3) : UINT32_C(2);
  machine->boot.seed_s3_rom_type = UINT32_C(0);
  machine->boot.seed_s4_tv_type = UINT32_C(1);
  machine->boot.seed_s5_reset_type = UINT32_C(1);
  machine->boot.seed_s6_entropy = UINT32_C(0);
  machine->boot.seed_s7_boot_info_version = UINT32_C(1);
  (void)memcpy(machine->boot.asset_sha256, openipl3_asset_sha256,
               sizeof machine->boot.asset_sha256);
  (void)memcpy(machine->boot.payload_sha256, openipl3_payload_sha256,
               sizeof machine->boot.payload_sha256);
  if (t1_policy) {
    (void)memcpy(machine->boot.policy_sha256,
                 machine->profile.boot_policy_sha256,
                 sizeof machine->boot.policy_sha256);
  } else {
    (void)memcpy(machine->boot.policy_sha256, vr4300_openipl3_policy_sha256,
                 sizeof machine->boot.policy_sha256);
  }
  (void)memcpy(machine->sp_dmem + machine->boot.dmem_offset,
               image + machine->boot.source_offset,
               machine->boot.payload_length);
  return prepare_vr4300_software_seed(machine, t1_policy,
                                      rdram_protocol_policy);
}

/* Read one canonical big-endian 32-bit header word. The retail admission path
 * has already required at least T64_RETAIL_ROM_MIN_BYTES, so the header window
 * is in bounds. */
static uint32_t read_canonical_be32(const uint8_t *bytes, uint32_t offset) {
  return ((uint32_t)bytes[offset] << 24u) |
         ((uint32_t)bytes[offset + 1u] << 16u) |
         ((uint32_t)bytes[offset + 2u] << 8u) | (uint32_t)bytes[offset + 3u];
}

/* Phase 22 retail entry (plan 22-03, BOOT-11): do what IPL1/IPL2 do before the
 * ROM's own IPL3. Copy exactly the [0x40,0x1000) window into RSP DMEM at 0x40
 * and enter at 0xA4000040. DMEM 0x40 holds the first IPL3 instruction, so no
 * boot-info block is written there (T-22-07). The prepared VR4300 seed values
 * are recorded as software inputs, not hardware measurements; s6 is the
 * published CIC-6102 entropy seed and s7 the boot-info version. */
static t64_status prepare_retail_entry(t64_machine *machine) {
  const uint8_t *image = (const uint8_t *)machine->image_storage.data;
  bool t1_policy = t64_has_t1_policy(machine);
  bool rdram_protocol_policy = t64_has_rdram_protocol_policy(machine);

  machine->boot.source_offset = T64_RETAIL_SOURCE_OFFSET;
  machine->boot.payload_length = T64_RETAIL_PAYLOAD_LENGTH;
  machine->boot.dmem_offset = T64_RETAIL_DMEM_OFFSET;
  machine->boot.entry_pc = T64_RETAIL_ENTRY_PC;
  /* The canonical header's boot address at offset 0x08 is the game entry this
   * image's IPL3 will jump to. It is the only valid milestone completion
   * target; 0xA4000040 above is the IPL3 entry, not the game entry. */
  machine->boot.boot_entry_pc = read_canonical_be32(image, UINT32_C(0x08));
  machine->boot.seed_reset_version = t1_policy ? UINT32_C(3) : UINT32_C(2);
  machine->boot.seed_s3_rom_type = UINT32_C(0);
  machine->boot.seed_s4_tv_type = UINT32_C(1);
  machine->boot.seed_s5_reset_type = UINT32_C(1);
  machine->boot.seed_s6_entropy = T64_RETAIL_SEED_S6_ENTROPY;
  machine->boot.seed_s7_boot_info_version =
      T64_RETAIL_SEED_S7_BOOT_INFO_VERSION;
  (void)memcpy(machine->boot.asset_sha256, machine->profile.asset_sha256,
               sizeof machine->boot.asset_sha256);
  (void)memcpy(machine->boot.payload_sha256, machine->profile.payload_sha256,
               sizeof machine->boot.payload_sha256);
  (void)memcpy(machine->boot.policy_sha256,
               machine->profile.boot_policy_sha256,
               sizeof machine->boot.policy_sha256);
  (void)memcpy(machine->sp_dmem + machine->boot.dmem_offset,
               image + machine->boot.source_offset,
               machine->boot.payload_length);
  {
    t64_status status =
        prepare_vr4300_software_seed(machine, t1_policy, rdram_protocol_policy);
    t64_rdram_protocol_state *protocol;
    if (status != T64_STATUS_OK) {
      return status;
    }
    /* Post-IPL1/IPL2 entry state (plan 23-13, Task 2): IPL2 leaves a stack at
     * the top of RDRAM and a running RDRAM protocol, so IPL3's pre-initialized
     * RI-refresh path can store. Software inputs, not hardware measurements;
     * only the retail route is seeded, never Phase 17 or pinned open-IPL3. */
    machine->cpu.gpr[29] = T64_RETAIL_ENTRY_SP;
    machine->guest_devices.ri_select = T64_RETAIL_RI_SELECT;
    machine->guest_devices.ri_select_known = true;
    protocol = &machine->guest_devices.rdram_protocol;
    protocol->ri_config = T64_RETAIL_RI_CONFIG;
    protocol->ri_config_known = true;
    protocol->ri_config_tick = machine->tick;
    protocol->ri_current_load = T64_RETAIL_RI_CURRENT_LOAD;
    protocol->ri_current_load_known = true;
    protocol->ri_current_load_deadline_tick = machine->tick;
    protocol->ri_mode = T64_RETAIL_RI_MODE_STANDARD;
    protocol->ri_mode_known = true;
    protocol->ri_mode_tick = machine->tick;
    protocol->ri_mode_deadline_tick = machine->tick;
    return T64_STATUS_OK;
  }
}

static t64_status prepare_phase17_entry(t64_machine *machine) {
  const uint8_t *image = (const uint8_t *)machine->image_storage.data;

  machine->boot.source_offset = 0u;
  machine->boot.payload_length = T64_PHASE17_DMEM_BYTES;
  machine->boot.dmem_offset = 0u;
  machine->boot.entry_pc = T64_PHASE17_ENTRY_PC;
  machine->boot.boot_entry_pc = UINT32_C(0);
  machine->boot.seed_reset_version = 4u;
  machine->boot.seed_s3_rom_type = 0u;
  machine->boot.seed_s4_tv_type = 1u;
  machine->boot.seed_s5_reset_type = 1u;
  machine->boot.seed_s6_entropy = 0u;
  machine->boot.seed_s7_boot_info_version = 1u;
  (void)memcpy(machine->boot.asset_sha256, machine->profile.asset_sha256,
               sizeof machine->boot.asset_sha256);
  (void)memcpy(machine->boot.payload_sha256, machine->profile.payload_sha256,
               sizeof machine->boot.payload_sha256);
  (void)memcpy(machine->boot.policy_sha256,
               machine->profile.boot_policy_sha256,
               sizeof machine->boot.policy_sha256);
  (void)memcpy(machine->sp_dmem + machine->boot.dmem_offset, image,
               machine->boot.payload_length);

  /* Reuse the existing RDRAM B/T1 software seed. The only new operation is
   * the named, exact Phase 17 ROM-to-DMEM preparation above. */
  return prepare_vr4300_software_seed(machine, true, true);
}

/*
 * Clears every guest-derived member to its post-admission starting value,
 * before the boot entry is prepared. Admission, public reset and public unload
 * share it; only the first two follow it with a boot entry.
 */
static void clear_guest_state(t64_machine *machine) {
  t64_machine_reset_execution_state(machine);
  (void)memset(machine->ram, 0, machine->profile.rdram_bytes);
  if (t64_has_rdp_triangle_profile(machine)) {
    (void)memset(machine->rdp_triangle_coverage, 0,
                 T64_RDP_TRIANGLE_COVERAGE_BYTES);
  }
  if (t64_has_rdp_blender_profile(machine)) {
    (void)memset(machine->rdp_memory_coverage, 0,
                 T64_RDP_MEMORY_COVERAGE_BYTES(machine->profile.rdram_bytes));
  }
  if (t64_has_rdp_depth_profile(machine)) {
    (void)memset(machine->rdp_depth_hidden, 0,
                 T64_RDP_DEPTH_HIDDEN_BYTES(machine->profile.rdram_bytes));
  }
  (void)memset(machine->sp_dmem, 0, sizeof machine->sp_dmem);
  (void)memset(machine->sp_imem, 0, sizeof machine->sp_imem);
  (void)memset(&machine->cpu, 0, sizeof machine->cpu);
  (void)memset(&machine->rsp, 0, sizeof machine->rsp);
  if (t64_has_rsp_functional_profile(machine)) {
    machine->rsp.sp_status = T64_RSP_STATUS_HALT;
  }
  /* The diagnostic RSP observation of the previous run does not survive a
     replacement, as the state commit clears it (plan 09-10, review L1 IN-05). */
  machine->rsp_observed_pc = 0u;
  machine->rsp_observed_opcode = 0u;
  machine->rsp_observed_second_pc = 0u;
  machine->rsp_observed_second_opcode = 0u;
  machine->rsp_observed_tick = 0u;
  machine->rsp_observed_ready_tick = 0u;
  machine->rsp_observed_dma_cursor = 0u;
  machine->rsp_observed_stall_reason = 0u;
  machine->rsp_observed_refusal_reason = 0u;
  machine->rsp_observed_dma_action = 0u;
  machine->rsp_observed_outcome = 0u;
  machine->rsp_observation_valid = false;
  (void)memset(&machine->boot, 0, sizeof machine->boot);
  (void)memset(&machine->cache, 0, sizeof machine->cache);
  (void)memset(&machine->guest_devices, 0, sizeof machine->guest_devices);
  (void)memset(&machine->output, 0, sizeof machine->output);
  t64_rdp_reset_machine_state(machine);
  t64_vi_reset_machine_state(machine);
  t64_ai_reset_machine_state(machine);
  t64_si_reset_machine_state(machine);
  t64_save_reset_machine_state(machine);
  machine->output_drain_cursor = 0u;
  machine->mi_pending = 0u;
  machine->mi_mask = 0u;
  machine->mi_irq_line = false;
  t64_trace_reset(machine);
}

static t64_status reset_guest_state(t64_machine *machine) {
  clear_guest_state(machine);
  if (t64i_is_retail_profile(&machine->profile)) {
    return prepare_retail_entry(machine);
  }
  if (is_phase17_profile(&machine->profile)) {
    return prepare_phase17_entry(machine);
  }
  if (is_openipl3_profile(&machine->profile)) {
    return prepare_openipl3_warm_entry(machine);
  }
  if (is_vr4300_cpu_profile(&machine->profile)) {
    return prepare_openipl3_vr4300_entry(machine);
  }
  return T64_STATUS_OK;
}

const char *t64_build_identity(void) { return T64_BUILD_ID; }

const char *t64_source_revision(void) { return T64_SOURCE_REVISION; }

uint32_t t64_abi_version(void) { return T64_ABI_VERSION; }

/*
 * The one function that sets the poisoned flag (plan 11-03, DR-10). It takes
 * a const pointer because const entries (t64_machine_digest and
 * t64_machine_state_export) find internal defects too. The poisoned member is
 * the one machine member a const entry may write: the instance lives in host
 * storage the core allocated writable, the flag is outside the digest and the
 * state container, and the address goes through uintptr_t so the cast is not a
 * qualifier-dropping pointer cast. Idempotent; never called for a caller fault.
 */
t64_status t64_internal_defect(const t64_machine *machine) {
  if (machine != NULL) {
    t64_machine *writable = (t64_machine *)(uintptr_t)machine;

    writable->poisoned = 1u;
  }
  return T64_STATUS_INTERNAL_DEFECT;
}

void t64_test_force_defect(t64_machine *machine) {
  (void)t64_internal_defect(machine);
}

t64_status t64_machine_is_poisoned(const t64_machine *machine,
                                   uint32_t *poisoned_out) {
  t64_address_range output_range;

  if (machine == NULL || poisoned_out == NULL ||
      !t64_internal_make_range(poisoned_out, sizeof *poisoned_out,
                               &output_range) ||
      !t64_internal_observation_range_is_disjoint(machine, output_range)) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  *poisoned_out = machine->poisoned != 0u ? 1u : 0u;
  return T64_STATUS_OK;
}

t64_status t64_profile_lookup(const char *profile_id,
                              const t64_profile_descriptor **profile_out) {
  static const char skeleton_profile_id[] = "ntsc-cart-4m-skeleton";
  static const char warm_profile_id[] = "ntsc-cart-4m-openipl3-warm-v1";
  static const char vr4300_profile_id[] =
      "ntsc-cart-4m-openipl3-vr4300-v1";
  static const char vr4300_compat_profile_id[] =
      "ntsc-cart-4m-openipl3-vr4300-compat-v1";

  static const char vr4300_compat_v2_profile_id[] =
      "ntsc-cart-4m-openipl3-vr4300-compat-v2";
  static const char rsp_functional_profile_id[] =
      "ntsc-cart-4m-openipl3-rsp-functional-v1";
  static const char rdram_a_t1_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-a-t1-v1";
  static const char rdram_b_t1_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-v1";
  static const char rdp_vi_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-v2";
  static const char rdp_triangle_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-triangle-v3";
  static const char rdp_texture_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-texture-v4";
  static const char rdp_combiner_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-combiner-v5";
  static const char rdp_blender_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-blender-v6";
  static const char rdp_depth_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-depth-v7";
  static const char rdp_vi_v8_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-v8";
  static const char rdp_vi_filter_v9_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-filter-v9";
  static const char rdp_vi_filter_v9_ai_v1_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-filter-v9-ai-v1";
  static const char si_v1_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1";
  static const char si_v1_e4k_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-e4k";
  static const char si_v1_e16k_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-e16k";
  static const char si_v1_s32k_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v1-s32k";
  static const char si_v2_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2";
  static const char si_v2_e4k_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-e4k";
  static const char si_v2_e16k_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-e16k";
  static const char si_v2_s32k_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k";
  static const char si_v3_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3";
  static const char si_v3_e4k_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-e4k";
  static const char si_v3_e16k_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-e16k";
  static const char si_v3_s32k_profile_id[] =
      "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3-s32k";
  static const char phase17_profile_id[] = T64_PHASE17_PROFILE_ID;
  static const char retail_profile_id[] = T64_RETAIL_PROFILE_ID;

  if (profile_out == NULL) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  *profile_out = NULL;
  if (profile_id == NULL || profile_id[0] == '\0') {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         skeleton_profile_id, sizeof skeleton_profile_id)) {
    *profile_out = &ntsc_cart_4m_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         warm_profile_id, sizeof warm_profile_id)) {
    *profile_out = &ntsc_cart_4m_openipl3_warm_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         vr4300_profile_id, sizeof vr4300_profile_id)) {
    *profile_out = &ntsc_cart_4m_openipl3_vr4300_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         vr4300_compat_profile_id,
                         sizeof vr4300_compat_profile_id)) {
    *profile_out = &ntsc_cart_4m_openipl3_vr4300_compat_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         vr4300_compat_v2_profile_id,
                         sizeof vr4300_compat_v2_profile_id)) {
    *profile_out = &ntsc_cart_4m_openipl3_vr4300_compat_v2_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         rsp_functional_profile_id,
                         sizeof rsp_functional_profile_id)) {
    *profile_out = &ntsc_cart_4m_openipl3_rsp_functional_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         rdram_a_t1_profile_id,
                         sizeof rdram_a_t1_profile_id)) {
    *profile_out = &ntsc_cart_4m_openipl3_rdram_a_t1_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         rdram_b_t1_profile_id,
                         sizeof rdram_b_t1_profile_id)) {
    *profile_out = &ntsc_cart_4m_openipl3_rdram_b_t1_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         rdp_vi_profile_id,
                         sizeof rdp_vi_profile_id)) {
    *profile_out = &ntsc_cart_4m_openipl3_rdram_b_t1_rdp_vi_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         rdp_triangle_profile_id,
                         sizeof rdp_triangle_profile_id)) {
    *profile_out =
        &ntsc_cart_4m_openipl3_rdram_b_t1_rdp_triangle_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         rdp_texture_profile_id,
                         sizeof rdp_texture_profile_id)) {
    *profile_out =
        &ntsc_cart_4m_openipl3_rdram_b_t1_rdp_texture_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         rdp_combiner_profile_id,
                         sizeof rdp_combiner_profile_id)) {
    *profile_out =
        &ntsc_cart_4m_openipl3_rdram_b_t1_rdp_combiner_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         rdp_blender_profile_id,
                         sizeof rdp_blender_profile_id)) {
    *profile_out =
        &ntsc_cart_4m_openipl3_rdram_b_t1_rdp_blender_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         rdp_depth_profile_id,
                         sizeof rdp_depth_profile_id)) {
    *profile_out =
        &ntsc_cart_4m_openipl3_rdram_b_t1_rdp_depth_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         rdp_vi_v8_profile_id,
                         sizeof rdp_vi_v8_profile_id)) {
    *profile_out = &ntsc_cart_4m_openipl3_rdram_b_t1_rdp_vi_v8_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         rdp_vi_filter_v9_profile_id,
                         sizeof rdp_vi_filter_v9_profile_id)) {
    *profile_out =
        &ntsc_cart_4m_openipl3_rdram_b_t1_rdp_vi_filter_v9_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         rdp_vi_filter_v9_ai_v1_profile_id,
                         sizeof rdp_vi_filter_v9_ai_v1_profile_id)) {
    *profile_out =
        &ntsc_cart_4m_openipl3_rdram_b_t1_rdp_vi_filter_v9_ai_v1_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         si_v1_profile_id, sizeof si_v1_profile_id)) {
    *profile_out = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v1_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         si_v1_e4k_profile_id,
                         sizeof si_v1_e4k_profile_id)) {
    *profile_out = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v1_e4k_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         si_v1_e16k_profile_id,
                         sizeof si_v1_e16k_profile_id)) {
    *profile_out = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v1_e16k_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         si_v1_s32k_profile_id,
                         sizeof si_v1_s32k_profile_id)) {
    *profile_out = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v1_s32k_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         si_v2_profile_id, sizeof si_v2_profile_id)) {
    *profile_out = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v2_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         si_v2_e4k_profile_id,
                         sizeof si_v2_e4k_profile_id)) {
    *profile_out = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v2_e4k_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         si_v2_e16k_profile_id,
                         sizeof si_v2_e16k_profile_id)) {
    *profile_out = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v2_e16k_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         si_v2_s32k_profile_id,
                         sizeof si_v2_s32k_profile_id)) {
    *profile_out = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v2_s32k_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         si_v3_profile_id, sizeof si_v3_profile_id)) {
    *profile_out = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v3_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         si_v3_e4k_profile_id,
                         sizeof si_v3_e4k_profile_id)) {
    *profile_out = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v3_e4k_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         si_v3_e16k_profile_id,
                         sizeof si_v3_e16k_profile_id)) {
    *profile_out = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v3_e16k_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         si_v3_s32k_profile_id,
                         sizeof si_v3_s32k_profile_id)) {
    *profile_out = &ntsc_cart_4m_openipl3_rdram_b_t1_si_v3_s32k_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         phase17_profile_id, sizeof phase17_profile_id)) {
    *profile_out = &ntsc_cart_4m_libdragon_fontfree_v1_profile;
    return T64_STATUS_OK;
  }
  if (bounded_text_equal(profile_id, T64_PROFILE_TEXT_CAPACITY,
                         retail_profile_id, sizeof retail_profile_id)) {
    *profile_out = &ntsc_cart_4m_retail_local_v1_profile;
    return T64_STATUS_OK;
  }
  return T64_STATUS_UNKNOWN_PROFILE;
}

t64_status t64_profile_hash(const t64_profile_descriptor *profile,
                            uint8_t digest_out[T64_DIGEST_SIZE]) {
  profile_writer writer = {NULL, 0u, NULL};
  t64_sha256_ctx context;

  if (digest_out == NULL || profile == NULL) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  /* DR-06: a descriptor below the v1 size is refused before it is read. The
   * hash reads named members only, so a larger caller descriptor contributes
   * exactly its v1 members. */
  if (profile->struct_size < T64_PROFILE_DESCRIPTOR_V1_SIZE) {
    return T64_STATUS_STRUCT_TOO_SMALL;
  }
  if (!profile_fields_are_valid(profile)) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  t64_sha256_init(&context);
  writer.hash = &context;
  write_profile(&writer, profile);
  t64_sha256_final(&context, digest_out);
  return T64_STATUS_OK;
}

t64_status t64_profile_serialize(const t64_profile_descriptor *profile,
                                 uint8_t *bytes_out, size_t capacity,
                                 size_t *length_out) {
  profile_writer writer;
  t64_address_range profile_range;
  t64_address_range length_range;
  t64_address_range bytes_range;
  size_t required;

  if (length_out == NULL || profile == NULL) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  /* DR-06: a descriptor below the v1 size is refused before it is read. The
   * serialization reads named members only and the overlap checks use the v1
   * size, so a larger caller descriptor contributes exactly its v1 members. */
  if (profile->struct_size < T64_PROFILE_DESCRIPTOR_V1_SIZE) {
    return T64_STATUS_STRUCT_TOO_SMALL;
  }
  if (!profile_fields_are_valid(profile) ||
      !t64_internal_make_range(profile, sizeof *profile, &profile_range) ||
      !t64_internal_make_range(length_out, sizeof *length_out,
                               &length_range) ||
      t64_internal_ranges_overlap(profile_range, length_range)) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  required = profile_serialized_size(profile);
  if (required > T64_PROFILE_SERIALIZED_MAX_BYTES) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  if (bytes_out != NULL &&
      (!t64_internal_make_range(bytes_out, capacity, &bytes_range) ||
       t64_internal_ranges_overlap(bytes_range, profile_range) ||
       t64_internal_ranges_overlap(bytes_range, length_range))) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  if (bytes_out == NULL || capacity < required) {
    *length_out = required;
    return T64_STATUS_BUFFER_TOO_SMALL;
  }
  writer.bytes = bytes_out;
  writer.offset = 0u;
  writer.hash = NULL;
  write_profile(&writer, profile);
  *length_out = writer.offset;
  return T64_STATUS_OK;
}

/*
 * ABI rule of create (DR-02): the caller's major must equal the library major
 * and, while the major is 0, the minor must be equal too; after a major bump a
 * caller minor at most the library minor is accepted.
 */
static bool abi_version_is_accepted(uint32_t caller_version) {
  uint32_t caller_major = caller_version >> 16;
  uint32_t caller_minor = caller_version & UINT32_C(0xffff);

  if (caller_major != T64_ABI_VERSION_MAJOR) {
    return false;
  }
  if (caller_major == 0u) {
    return caller_minor == T64_ABI_VERSION_MINOR;
  }
  return caller_minor <= T64_ABI_VERSION_MINOR;
}

t64_status t64_machine_create(const t64_machine_create_info *info,
                              t64_machine **machine_out) {
  /* Every storage record the core hands to the allocate callback carries
   * struct_size (the core is the caller of t64_host_storage, DR-06). */
  t64_host_storage storage = T64_HOST_STORAGE_EMPTY;
  t64_host_storage video_storage = T64_HOST_STORAGE_EMPTY;
  t64_host_storage audio_storage = T64_HOST_STORAGE_EMPTY;
  const t64_host_allocator *allocator;
  const t64_profile_descriptor *profile;
  t64_address_range allocation_range;
  t64_address_range video_range;
  t64_address_range audio_range;
  uint8_t profile_digest[T64_DIGEST_SIZE];
  size_t total_size;
  size_t coverage_offset = 0u;
  size_t memory_coverage_offset = 0u;
  size_t depth_hidden_offset = 0u;
  size_t save_offset = 0u;
  size_t save_bytes = 0u;
  size_t alignment = _Alignof(max_align_t);
  t64_machine *machine;

  /* DR-05 order: machine_out, info, the info size, the ABI version, then the
   * allocator and profile sizes, then the checks that precede this plan; every
   * refusal comes before any allocation. */
  if (machine_out == NULL) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  *machine_out = NULL;
  if (info == NULL) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  if (info->struct_size < T64_MACHINE_CREATE_INFO_V1_SIZE) {
    return T64_STATUS_STRUCT_TOO_SMALL;
  }
  if (!abi_version_is_accepted(info->abi_version)) {
    return T64_STATUS_ABI_MISMATCH;
  }
  allocator = info->allocator;
  profile = info->profile;
  if (allocator == NULL || profile == NULL) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  if (allocator->struct_size < T64_HOST_ALLOCATOR_V1_SIZE ||
      profile->struct_size < T64_PROFILE_DESCRIPTOR_V1_SIZE) {
    return T64_STATUS_STRUCT_TOO_SMALL;
  }
  if (allocator->allocate == NULL ||
      allocator->release == NULL || !profile_fields_are_valid(profile) ||
      profile->event_queue_capacity > T64_EVENT_QUEUE_CAPACITY ||
      t64_profile_hash(profile, profile_digest) != T64_STATUS_OK) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  if (has_pinned_openipl3_profile_id(profile) &&
      !is_pinned_openipl3_profile(profile)) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  if (has_phase17_profile_id(profile) && !is_phase17_profile(profile)) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  /* Phase 22 retail profile (plan 22-01): the retail id must carry the
   * canonical retail descriptor bytes, and descriptor 15 is accepted only
   * under the retail id (T-22-01). */
  if (has_retail_profile_id(profile) && !t64i_is_retail_profile(profile)) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  /* Older descriptor versions hash save_kind and peripheral_flags but have no
   * device behind them; a non-zero value is refused before any allocation. */
  if (profile->descriptor_version < 12u &&
      (profile->peripheral_flags != 0u || profile->save_kind != 0u)) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  /* The family tuple selects device storage by registered id; a descriptor 12
   * under any other id cannot create a machine. */
  if (profile->descriptor_version == 12u &&
      !has_si_family_profile_id(profile)) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  /* The same rule for descriptor 13 (plan 10-09): its ring storage and depth
   * sidecar follow the registered si-v2 id, so any other id is refused before
   * anything is allocated. */
  if (profile->descriptor_version == 13u &&
      !has_si_v2_family_profile_id(profile)) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  /* And for descriptor 14 (plan 13-09): the si-v3 ids, nothing else. */
  if (profile->descriptor_version == 14u &&
      !has_si_v3_family_profile_id(profile) &&
      !has_phase17_profile_id(profile)) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  /* And for descriptor 15 (plan 22-01): the retail id, nothing else. */
  if (profile->descriptor_version == 15u &&
      !has_retail_profile_id(profile)) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  total_size = (size_t)profile->rdram_bytes;
  if ((profile->machine_model_version == 12u &&
       profile->state_serialization_version == 17u) ||
      (profile->machine_model_version == 13u &&
       profile->state_serialization_version == 18u) ||
      (profile->machine_model_version == 14u &&
       profile->state_serialization_version == 19u) ||
      (profile->machine_model_version == 15u &&
       profile->state_serialization_version == 20u) ||
      (profile->machine_model_version == 16u &&
       profile->state_serialization_version == 21u) ||
      (profile->machine_model_version == 17u &&
       profile->state_serialization_version == 22u) ||
      (profile->machine_model_version == 18u &&
       profile->state_serialization_version == 23u) ||
      is_ai_family_profile(profile)) {
    const size_t coverage_alignment = _Alignof(uint16_t);
    size_t padding = (coverage_alignment - total_size % coverage_alignment) %
                     coverage_alignment;
    if (total_size > SIZE_MAX - padding) {
      return T64_STATUS_INVALID_ARGUMENT;
    }
    total_size += padding;
    coverage_offset = total_size;
    if (total_size > SIZE_MAX - T64_RDP_TRIANGLE_COVERAGE_BYTES) {
      return T64_STATUS_INVALID_ARGUMENT;
    }
    total_size += T64_RDP_TRIANGLE_COVERAGE_BYTES;
    if ((profile->machine_model_version == 15u &&
         profile->state_serialization_version == 20u) ||
        (profile->machine_model_version == 16u &&
         profile->state_serialization_version == 21u) ||
        (profile->machine_model_version == 17u &&
         profile->state_serialization_version == 22u) ||
        (profile->machine_model_version == 18u &&
         profile->state_serialization_version == 23u) ||
        is_ai_family_profile(profile)) {
      memory_coverage_offset = total_size;
      if (total_size > SIZE_MAX -
                           T64_RDP_MEMORY_COVERAGE_BYTES(
                               profile->rdram_bytes)) {
        return T64_STATUS_INVALID_ARGUMENT;
      }
      total_size += T64_RDP_MEMORY_COVERAGE_BYTES(profile->rdram_bytes);
    }
    if ((profile->machine_model_version == 16u &&
         profile->state_serialization_version == 21u) ||
        (profile->machine_model_version == 17u &&
         profile->state_serialization_version == 22u) ||
        (profile->machine_model_version == 18u &&
         profile->state_serialization_version == 23u) ||
        is_ai_family_profile(profile)) {
      depth_hidden_offset = total_size;
      if (total_size > SIZE_MAX -
                           T64_RDP_DEPTH_HIDDEN_BYTES(profile->rdram_bytes)) {
        return T64_STATUS_INVALID_ARGUMENT;
      }
      total_size += T64_RDP_DEPTH_HIDDEN_BYTES(profile->rdram_bytes);
    }
  }
  /* The save device storage is one more trailing region of the same single
   * allocation, sized by the profile save_kind alone and aligned to 8. */
  save_bytes = t64_save_storage_bytes(profile->save_kind);
  if (save_bytes != 0u) {
    const size_t save_alignment = 8u;
    size_t padding = (save_alignment - total_size % save_alignment) %
                     save_alignment;

    if (total_size > SIZE_MAX - padding) {
      return T64_STATUS_INVALID_ARGUMENT;
    }
    total_size += padding;
    save_offset = total_size;
    if (total_size > SIZE_MAX - save_bytes) {
      return T64_STATUS_INVALID_ARGUMENT;
    }
    total_size += save_bytes;
  }
  if (total_size > SIZE_MAX - sizeof(t64_machine)) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  total_size += sizeof(t64_machine);
  storage.struct_size = T64_HOST_STORAGE_V1_SIZE;
  if (!allocator->allocate(allocator->context, total_size, alignment,
                           &storage)) {
    return T64_STATUS_ALLOCATION_FAILED;
  }
  if (!t64_internal_storage_range(storage, total_size, alignment,
                                  &allocation_range) ||
      !machine_storage_disjoint_from_inputs(allocation_range, allocator,
                                            profile, machine_out) ||
      !range_disjoint_from_object(allocation_range, info, sizeof *info)) {
    release_bad_machine_storage(allocator, storage, total_size, profile,
                                machine_out);
    return T64_STATUS_BAD_STORAGE;
  }
  machine = (t64_machine *)storage.data;
  (void)memset(machine, 0, sizeof *machine);
  if ((profile->machine_model_version == 11u &&
       profile->state_serialization_version == 16u) ||
      (profile->machine_model_version == 12u &&
       profile->state_serialization_version == 17u) ||
      (profile->machine_model_version == 13u &&
       profile->state_serialization_version == 18u) ||
      (profile->machine_model_version == 14u &&
       profile->state_serialization_version == 19u) ||
      (profile->machine_model_version == 15u &&
       profile->state_serialization_version == 20u) ||
      (profile->machine_model_version == 16u &&
       profile->state_serialization_version == 21u) ||
      (profile->machine_model_version == 17u &&
       profile->state_serialization_version == 22u) ||
      (profile->machine_model_version == 18u &&
       profile->state_serialization_version == 23u) ||
      is_ai_family_profile(profile)) {
    video_storage.struct_size = T64_HOST_STORAGE_V1_SIZE;
    if (!allocator->allocate(allocator->context,
                             T64_VIDEO_QUEUE_STORAGE_BYTES, alignment,
                             &video_storage)) {
      allocator->release(allocator->context, storage);
      return T64_STATUS_ALLOCATION_FAILED;
    }
    if (!t64_internal_storage_range(video_storage,
                                   T64_VIDEO_QUEUE_STORAGE_BYTES, alignment,
                                   &video_range) ||
        !range_disjoint_from_object(video_range, storage.data, total_size) ||
        !range_disjoint_from_object(video_range, allocator,
                                    sizeof *allocator) ||
        !range_disjoint_from_object(video_range, profile, sizeof *profile) ||
        !range_disjoint_from_object(video_range, machine_out,
                                    sizeof *machine_out)) {
      allocator->release(allocator->context, video_storage);
      allocator->release(allocator->context, storage);
      return T64_STATUS_BAD_STORAGE;
    }
    (void)memset(video_storage.data, 0, T64_VIDEO_QUEUE_STORAGE_BYTES);
    machine->video_storage = video_storage;
    machine->video_packets = (uint8_t *)video_storage.data;
  }
  if (is_ai_family_profile(profile)) {
    audio_storage.struct_size = T64_HOST_STORAGE_V1_SIZE;
    if (!allocator->allocate(allocator->context,
                             T64_AUDIO_QUEUE_STORAGE_BYTES, alignment,
                             &audio_storage)) {
      if (video_storage.data != NULL) {
        allocator->release(allocator->context, video_storage);
      }
      allocator->release(allocator->context, storage);
      return T64_STATUS_ALLOCATION_FAILED;
    }
    if (!t64_internal_storage_range(audio_storage,
                                    T64_AUDIO_QUEUE_STORAGE_BYTES, alignment,
                                    &audio_range) ||
        !range_disjoint_from_object(audio_range, storage.data, total_size) ||
        !range_disjoint_from_object(audio_range, allocator,
                                    sizeof *allocator) ||
        !range_disjoint_from_object(audio_range, profile, sizeof *profile) ||
        !range_disjoint_from_object(audio_range, machine_out,
                                    sizeof *machine_out) ||
        !range_disjoint_from_object(audio_range, video_storage.data,
                                    T64_VIDEO_QUEUE_STORAGE_BYTES)) {
      allocator->release(allocator->context, audio_storage);
      if (video_storage.data != NULL) {
        allocator->release(allocator->context, video_storage);
      }
      allocator->release(allocator->context, storage);
      return T64_STATUS_BAD_STORAGE;
    }
    (void)memset(audio_storage.data, 0, T64_AUDIO_QUEUE_STORAGE_BYTES);
    machine->audio_storage = audio_storage;
    machine->audio_packets = (uint8_t *)audio_storage.data;
  }
  /* The copies keep the known (v1) members only, so their struct_size is the
   * v1 size whatever the caller's larger size was. */
  machine->allocator = *allocator;
  machine->allocator.struct_size = T64_HOST_ALLOCATOR_V1_SIZE;
  machine->machine_storage = storage;
  (void)memcpy(&machine->profile, profile, sizeof machine->profile);
  machine->profile.struct_size = T64_PROFILE_DESCRIPTOR_V1_SIZE;
  (void)memcpy(machine->profile_digest, profile_digest,
               sizeof machine->profile_digest);
  machine->ram = (uint8_t *)storage.data + sizeof *machine;
  (void)memset(machine->ram, 0, profile->rdram_bytes);
  if ((profile->machine_model_version == 12u &&
       profile->state_serialization_version == 17u) ||
      (profile->machine_model_version == 13u &&
       profile->state_serialization_version == 18u) ||
      (profile->machine_model_version == 14u &&
       profile->state_serialization_version == 19u) ||
      (profile->machine_model_version == 15u &&
       profile->state_serialization_version == 20u) ||
      (profile->machine_model_version == 16u &&
       profile->state_serialization_version == 21u) ||
      (profile->machine_model_version == 17u &&
       profile->state_serialization_version == 22u) ||
      (profile->machine_model_version == 18u &&
       profile->state_serialization_version == 23u) ||
      is_ai_family_profile(profile)) {
    machine->rdp_triangle_coverage =
        (uint16_t *)(machine->ram + coverage_offset);
    (void)memset(machine->rdp_triangle_coverage, 0,
                 T64_RDP_TRIANGLE_COVERAGE_BYTES);
    if ((profile->machine_model_version == 15u &&
         profile->state_serialization_version == 20u) ||
        (profile->machine_model_version == 16u &&
         profile->state_serialization_version == 21u) ||
        (profile->machine_model_version == 17u &&
         profile->state_serialization_version == 22u) ||
        (profile->machine_model_version == 18u &&
         profile->state_serialization_version == 23u) ||
        is_ai_family_profile(profile)) {
      machine->rdp_memory_coverage =
          machine->ram + memory_coverage_offset;
      (void)memset(machine->rdp_memory_coverage, 0,
                   T64_RDP_MEMORY_COVERAGE_BYTES(profile->rdram_bytes));
    }
    if ((profile->machine_model_version == 16u &&
         profile->state_serialization_version == 21u) ||
        (profile->machine_model_version == 17u &&
         profile->state_serialization_version == 22u) ||
        (profile->machine_model_version == 18u &&
         profile->state_serialization_version == 23u) ||
        is_ai_family_profile(profile)) {
      machine->rdp_depth_hidden = machine->ram + depth_hidden_offset;
      (void)memset(machine->rdp_depth_hidden, 0,
                   T64_RDP_DEPTH_HIDDEN_BYTES(profile->rdram_bytes));
    }
  }
  if (save_bytes != 0u) {
    machine->save.bytes = machine->ram + save_offset;
    t64_save_reset_machine_state(machine);
  }
  *machine_out = machine;
  return T64_STATUS_OK;
}

void t64_machine_destroy(t64_machine *machine) {
  t64_host_allocator allocator;
  t64_host_storage machine_storage;
  t64_host_storage video_storage;
  t64_host_storage audio_storage;

  if (machine == NULL) {
    return;
  }
  allocator = machine->allocator;
  machine_storage = machine->machine_storage;
  video_storage = machine->video_storage;
  audio_storage = machine->audio_storage;
  /* Destroy works on a poisoned instance and has no poison guard; the in-call
   * flag turns a call made from one of the release callbacks into a refusal
   * for as long as the instance memory is still valid. */
  machine->in_call = 1u;
  if (machine->has_image) {
    allocator.release(allocator.context, machine->image_storage);
  }
  if (video_storage.data != NULL) {
    allocator.release(allocator.context, video_storage);
  }
  if (audio_storage.data != NULL) {
    allocator.release(allocator.context, audio_storage);
  }
  allocator.release(allocator.context, machine_storage);
}

t64_status t64_internal_admit_rom_with_cic_table(
    t64_machine *machine, const uint8_t *bytes, size_t length,
    const t64_cic_entry *table, size_t table_count) {
  t64_rom_candidate candidate;
  t64_host_storage previous;
  uint8_t current_profile_digest[T64_DIGEST_SIZE];
  t64_status status;

  T64_ENTRY_GUARD(machine);
  if (table == NULL || table_count == 0u) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  if (t64_profile_hash(&machine->profile, current_profile_digest) !=
          T64_STATUS_OK ||
      memcmp(current_profile_digest, machine->profile_digest,
             sizeof current_profile_digest) != 0 ||
      (has_phase17_profile_id(&machine->profile) &&
       !is_phase17_profile(&machine->profile)) ||
      (has_retail_profile_id(&machine->profile) &&
       !t64i_is_retail_profile(&machine->profile)) ||
      (has_pinned_openipl3_profile_id(&machine->profile) &&
       !is_pinned_openipl3_profile(&machine->profile))) {
    /* create stored the profile digest and refused a pinned or retail id with
     * other bytes, so a mismatch here means instance memory no longer holds
     * what create put there: a defect (AMBIG-A, DR-11), found before any state
     * change or allocation. */
    return t64_internal_defect(machine);
  }
  if (is_phase17_profile(&machine->profile)) {
    status = t64_rom_input_preflight(
        &machine->profile, bytes, length, machine->machine_storage,
        machine->image_storage, machine->has_image, NULL);
    if (status != T64_STATUS_OK) {
      return status;
    }
    if (!phase17_rom_matches(bytes, length)) {
      return T64_STATUS_INVALID_ROM;
    }
  } else if (is_pinned_openipl3_profile(&machine->profile)) {
    status = t64_rom_input_preflight(
        &machine->profile, bytes, length, machine->machine_storage,
        machine->image_storage, machine->has_image, NULL);
    if (status != T64_STATUS_OK) {
      return status;
    }
    if (!openipl3_asset_matches(&machine->profile, bytes, length)) {
      return T64_STATUS_INVALID_ROM;
    }
  } else if (t64i_is_retail_profile(&machine->profile)) {
    /* Retail admission (plan 22-02): canonical length, recognized order,
     * category/destination and a published CIC CRC, all before the candidate
     * allocation. Every refusal precedes the first write. */
    status = t64_rom_input_preflight(
        &machine->profile, bytes, length, machine->machine_storage,
        machine->image_storage, machine->has_image, NULL);
    if (status != T64_STATUS_OK) {
      return status;
    }
    if (t64_rom_retail_classify_with_table(bytes, length, table, table_count,
                                           NULL, NULL) != T64_RETAIL_ROM_OK) {
      return T64_STATUS_INVALID_ROM;
    }
  }
  /* The candidate allocation (and its failure-path release) are allocator
   * callbacks made on behalf of this instance: core/t64_rom.c receives the
   * allocator, not the instance, so the in-call flag is raised here. */
  machine->in_call = 1u;
  status = t64_rom_candidate_prepare(
      &machine->allocator, &machine->profile, bytes, length,
      machine->machine_storage, machine->image_storage, machine->has_image,
      &candidate);
  machine->in_call = 0u;
  if (status != T64_STATUS_OK) {
    return status;
  }

  previous = machine->image_storage;
  machine->image_storage = candidate.storage;
  machine->image_length = candidate.length;
  (void)memcpy(machine->content_digest, candidate.digest,
               sizeof machine->content_digest);
  (void)memcpy(machine->rom_header, candidate.header,
               sizeof machine->rom_header);
  (void)memcpy(machine->rom_title, candidate.title,
               sizeof machine->rom_title);
  (void)memcpy(machine->rom_game_code, candidate.game_code,
               sizeof machine->rom_game_code);
  machine->rom_version = candidate.version;
  machine->has_image = true;
  candidate.owns_storage = false;
  status = reset_guest_state(machine);
  t64_trace_emit(machine, machine->tick, T64_TRACE_DEVICE_MACHINE,
                 T64_TRACE_KIND_ROM_ADMITTED, (uint64_t)candidate.length);
  machine->in_call = 1u;
  t64_rom_candidate_discard(&machine->allocator, &candidate);
  if (previous.data != NULL) {
    machine->allocator.release(machine->allocator.context, previous);
  }
  machine->in_call = 0u;
  if (status != T64_STATUS_OK) {
    /* The image was already swapped in and the guest state is partly reset,
     * so the instance cannot return to its previous state: a defect (DR-11).
     * Every host allocation was released above, so destroy stays exact. */
    return t64_internal_defect(machine);
  }
  return status;
}

t64_status t64_machine_admit_rom(t64_machine *machine, const uint8_t *bytes,
                                 size_t length) {
  size_t table_count = 0u;
  /* The public path can never supply another table: authored fixtures are
   * reachable only through t64_internal_admit_rom_with_cic_table. */
  const t64_cic_entry *table = t64_rom_cic_production_table(&table_count);

  return t64_internal_admit_rom_with_cic_table(machine, bytes, length, table,
                                               table_count);
}

/*
 * Public reset (plan 11-04): the sequence admit_rom runs after the image swap,
 * on the image that is already admitted. reset_guest_state clears the guest
 * state and prepares the same boot entry, and the admission record is emitted
 * as admission does, so the instance is bit for bit what the first admission
 * of the same image left. Reset calls neither allocator callback, so the
 * in-call flag stays down. Every refusal precedes the first write; a failing
 * reset_guest_state has already touched state that cannot be rolled back, so
 * it is a defect that poisons (DR-11), as in admission.
 */
t64_status t64_machine_reset(t64_machine *machine) {
  t64_status status;

  T64_ENTRY_GUARD(machine);
  if (!machine->has_image) {
    return T64_STATUS_NOT_READY;
  }
  status = reset_guest_state(machine);
  t64_trace_emit(machine, machine->tick, T64_TRACE_DEVICE_MACHINE,
                 T64_TRACE_KIND_ROM_ADMITTED, (uint64_t)machine->image_length);
  if (status != T64_STATUS_OK) {
    return t64_internal_defect(machine);
  }
  return T64_STATUS_OK;
}

/*
 * Public unload (plan 11-04): the admitted image goes back to the host and the
 * instance returns to the state of an instance that never admitted one. The
 * guest state is cleared as for a replacement, without a boot entry; the
 * image-derived members (storage, size, header, title, game code, version and
 * content digest) are cleared; has_image goes down first, so every entry that
 * needs an image answers NOT_READY from here on. The one allocator callback
 * (the release of the image storage) runs with the in-call flag raised, so a
 * call made from inside it is refused. Profile and allocator are kept, and a
 * later admission equals a first admission.
 */
t64_status t64_machine_unload(t64_machine *machine) {
  t64_host_storage image;

  T64_ENTRY_GUARD(machine);
  if (!machine->has_image) {
    return T64_STATUS_NOT_READY;
  }
  image = machine->image_storage;
  clear_guest_state(machine);
  machine->has_image = false;
  machine->image_storage.data = NULL;
  machine->image_storage.capacity = 0u;
  machine->image_storage.alignment = 0u;
  machine->image_length = 0u;
  (void)memset(machine->content_digest, 0, sizeof machine->content_digest);
  (void)memset(machine->rom_header, 0, sizeof machine->rom_header);
  (void)memset(machine->rom_title, 0, sizeof machine->rom_title);
  (void)memset(machine->rom_game_code, 0, sizeof machine->rom_game_code);
  machine->rom_version = 0u;
  machine->in_call = 1u;
  machine->allocator.release(machine->allocator.context, image);
  machine->in_call = 0u;
  return T64_STATUS_OK;
}

t64_status t64_machine_advance(t64_machine *machine,
                               const t64_stop_request *request,
                               t64_stop_result *result_out) {
  t64_stop_request local_request;
  t64_stop_result local_result;
  t64_address_range request_range;
  t64_address_range result_range;
  uint32_t request_size;
  uint32_t result_size;
  t64_status status;

  T64_ENTRY_GUARD(machine);
  /* Plan 11-27 (finding F-20-A): the spans of the request and of the result
   * are judged first, as every other entry that takes a struct does, so a
   * struct that wraps or overlaps the instance's own storage (the machine, the
   * admitted image, the packet storages) is refused before either struct_size
   * is read and before the admission answer, and nothing is read from or
   * written to it. The known v1 sizes give the spans: the caller's struct_size
   * is not known yet. */
  if (machine == NULL || request == NULL || result_out == NULL ||
      !t64_internal_make_range(request, sizeof *request, &request_range) ||
      !t64_internal_observation_range_is_disjoint(machine, request_range) ||
      !t64_internal_make_range(result_out, sizeof *result_out, &result_range) ||
      !t64_internal_observation_range_is_disjoint(machine, result_range)) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  /* DR-06: a request or a result below its v1 size is refused before any state
   * change and before the not-admitted answer, with the result untouched. The
   * request is read through a local of the known layout (at most
   * min(caller, known) bytes), and the result is computed in a local and copied
   * out after struct_size only on success, so a larger caller struct keeps its
   * struct_size and its trailing bytes. */
  request_size = request->struct_size;
  result_size = result_out->struct_size;
  if (request_size < T64_STOP_REQUEST_V1_SIZE ||
      result_size < T64_STOP_RESULT_V1_SIZE) {
    return T64_STATUS_STRUCT_TOO_SMALL;
  }
  if (!machine->has_image) {
    return T64_STATUS_NOT_READY;
  }
  (void)memset(&local_request, 0, sizeof local_request);
  (void)memcpy(&local_request, request,
               request_size < sizeof local_request ? (size_t)request_size
                                                   : sizeof local_request);
  (void)memset(&local_result, 0, sizeof local_result);
  local_result.struct_size = result_size;
  status = t64_scheduler_advance(machine, &local_request, &local_result);
  if (status == T64_STATUS_OK) {
    t64_internal_copy_out(result_out, result_size, &local_result,
                          sizeof local_result);
  }
  return status;
}

t64_status t64_machine_content_digest(
    const t64_machine *machine, uint8_t digest_out[T64_DIGEST_SIZE]) {
  t64_address_range output_range;

  T64_ENTRY_GUARD(machine);
  if (machine == NULL || digest_out == NULL ||
      !t64_internal_make_range(digest_out, T64_DIGEST_SIZE, &output_range) ||
      !t64_internal_observation_range_is_disjoint(machine, output_range)) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  if (!machine->has_image) {
    return T64_STATUS_NOT_READY;
  }
  (void)memcpy(digest_out, machine->content_digest,
               sizeof machine->content_digest);
  return T64_STATUS_OK;
}

t64_status t64_machine_rom_size(const t64_machine *machine,
                                size_t *size_out) {
  t64_address_range output_range;

  T64_ENTRY_GUARD(machine);
  if (machine == NULL || size_out == NULL ||
      !t64_internal_make_range(size_out, sizeof *size_out, &output_range) ||
      !t64_internal_observation_range_is_disjoint(machine, output_range)) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  if (!machine->has_image) {
    return T64_STATUS_NOT_READY;
  }
  *size_out = machine->image_length;
  return T64_STATUS_OK;
}

t64_status t64_machine_rom_header(const t64_machine *machine,
                                  uint8_t *header_out, size_t capacity,
                                  size_t *length_out) {
  t64_address_range length_range;
  t64_address_range header_range;

  T64_ENTRY_GUARD(machine);
  if (machine == NULL || length_out == NULL ||
      (header_out == NULL && capacity != 0u) ||
      !t64_internal_make_range(length_out, sizeof *length_out, &length_range) ||
      !t64_internal_observation_range_is_disjoint(machine, length_range)) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  if (header_out != NULL) {
    if (!t64_internal_make_range(header_out, capacity, &header_range) ||
        t64_internal_ranges_overlap(header_range, length_range) ||
        !t64_internal_observation_range_is_disjoint(machine, header_range)) {
      return T64_STATUS_INVALID_ARGUMENT;
    }
  }
  if (!machine->has_image) {
    return T64_STATUS_NOT_READY;
  }
  if (header_out == NULL || capacity < T64_ROM_HEADER_BYTES) {
    *length_out = T64_ROM_HEADER_BYTES;
    return T64_STATUS_BUFFER_TOO_SMALL;
  }
  *length_out = T64_ROM_HEADER_BYTES;
  (void)memcpy(header_out, machine->rom_header, T64_ROM_HEADER_BYTES);
  return T64_STATUS_OK;
}

t64_status t64_machine_profile(
    const t64_machine *machine, const t64_profile_descriptor **profile_out) {
  T64_ENTRY_GUARD(machine);
  if (profile_out == NULL) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  *profile_out = NULL;
  *profile_out = &machine->profile;
  return T64_STATUS_OK;
}

t64_status t64_machine_cpu_stop_detail(
    const t64_machine *machine, t64_cpu_stop_detail *detail_out) {
  t64_address_range output_range;
  t64_cpu_stop_detail detail;
  uint32_t caller_size;

  T64_ENTRY_GUARD(machine);
  if (machine == NULL || detail_out == NULL ||
      !t64_internal_make_range(detail_out, sizeof *detail_out, &output_range) ||
      !t64_internal_observation_range_is_disjoint(machine, output_range)) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  /* DR-06: the span is judged first (a hostile pointer is never read), then a
   * struct_size below the v1 size is refused before the state checks, with the
   * struct untouched. */
  caller_size = detail_out->struct_size;
  if (caller_size < T64_CPU_STOP_DETAIL_V1_SIZE) {
    return T64_STATUS_STRUCT_TOO_SMALL;
  }
  if (!machine->has_image || !machine->cpu.stopped) {
    return T64_STATUS_NOT_READY;
  }
  /* The record is built in a zeroed local and copied out after struct_size,
   * which stays the caller's (DR-06). */
  (void)memset(&detail, 0, sizeof detail);
  detail.struct_size = caller_size;
  detail.retired_instructions = machine->cpu.retired_instructions;
  detail.pc = machine->cpu.stop_pc;
  detail.opcode = machine->cpu.stop_opcode;
  t64_internal_copy_out(detail_out, caller_size, &detail, sizeof detail);
  return T64_STATUS_OK;
}
