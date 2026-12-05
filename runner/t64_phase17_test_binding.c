#include "t64_phase17_test_binding.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "t64_sha256.h"
#include "tendies64/t64_facade.h"
#include "tendies64/t64_machine.h"

#ifndef T64_RUNNER_BUILD_ID
#error "test binding requires a test runner build identity"
#endif
#ifndef T64_RUNNER_SOURCE_SHA256
#error "test binding requires a runner source identity"
#endif

bool t64_phase17_test_expected_init(t64_real_run_v1_expected *expected) {
  const char *core_build;
  const char *revision;
  uint8_t digest[T64_SHA256_DIGEST_SIZE];
  t64_sha256_ctx hash;
  char hex[T64_SHA256_HEX_SIZE];
  size_t i;
  static const char empty_sha[] =
      "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";
  static const char test_policy_sha[] =
      "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa";
  static const char test_binding_sha[] =
      "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb";
  static const char test_elf_sha[] =
      "cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc";
  static const char *const stage_pcs[T64_REAL_RUN_V1_EXPECTED_BOOT_STAGES] = {
      "ffffffff80000000", "ffffffff80000004", "ffffffff80000008",
      "ffffffff8000000c", "ffffffff80000010", "ffffffff80000014",
      "ffffffff80000018"};
  const size_t runner_prefix = sizeof "t64-runner-v1-" - 1u;

  if (expected == NULL) return false;
  memset(expected, 0, sizeof *expected);
  core_build = t64_build_identity();
  revision = t64_source_revision();
  if (core_build == NULL || strlen(core_build) != 13u + 64u ||
      strncmp(core_build, "t64-build-v1-", 13u) != 0 || revision == NULL ||
      strlen(revision) != 40u ||
      strncmp(T64_RUNNER_BUILD_ID, "t64-runner-v1-", runner_prefix) != 0 ||
      strlen(T64_RUNNER_BUILD_ID) != runner_prefix + 64u ||
      strlen(T64_RUNNER_SOURCE_SHA256) != 64u) {
    return false;
  }
  for (i = 0u; i < 64u; i++) {
    const char build = T64_RUNNER_BUILD_ID[runner_prefix + i];
    const char source = T64_RUNNER_SOURCE_SHA256[i];
    if (!((build >= '0' && build <= '9') || (build >= 'a' && build <= 'f')) ||
        !((source >= '0' && source <= '9') ||
          (source >= 'a' && source <= 'f'))) {
      return false;
    }
  }

  (void)snprintf(expected->identity.rom_sha256,
                 sizeof expected->identity.rom_sha256, "%s",
                 T64_PHASE17_TEST_ROM_SHA256);
  (void)snprintf(expected->identity.profile_id,
                 sizeof expected->identity.profile_id, "%s",
                 T64_PHASE17_TEST_PROFILE_ID);
  (void)snprintf(expected->identity.profile_sha256,
                 sizeof expected->identity.profile_sha256, "%s",
                 "d8c12cb2a00410a2153ca62da318166f3ca029dea8e3d6b9c841262cb8203c71");
  (void)snprintf(expected->identity.boot_policy_sha256,
                 sizeof expected->identity.boot_policy_sha256, "%s",
                 test_policy_sha);
  (void)snprintf(expected->identity.binding_sha256,
                 sizeof expected->identity.binding_sha256, "%s",
                 test_binding_sha);
  (void)snprintf(expected->identity.input_sha256,
                 sizeof expected->identity.input_sha256, "%s",
                 T64_PHASE17_TEST_INPUT_SHA256);
  (void)snprintf(expected->identity.core_build_sha256,
                 sizeof expected->identity.core_build_sha256, "%s",
                 core_build + 13u);
  t64_sha256_init(&hash);
  t64_sha256_update(&hash, revision, strlen(revision));
  t64_sha256_final(&hash, digest);
  t64_sha256_hex(digest, hex);
  (void)snprintf(expected->identity.core_source_sha256,
                 sizeof expected->identity.core_source_sha256, "%s", hex);
  (void)snprintf(expected->identity.runner_build_sha256,
                 sizeof expected->identity.runner_build_sha256, "%s",
                 &T64_RUNNER_BUILD_ID[runner_prefix]);
  (void)snprintf(expected->identity.runner_source_sha256,
                 sizeof expected->identity.runner_source_sha256, "%s",
                 T64_RUNNER_SOURCE_SHA256);

  expected->qualifying = false;
  expected->allow_shorter_nonqualifying_bound = true;
  expected->guest_bound = T64_PHASE17_TEST_GUEST_BOUND;
  expected->wall_ms = T64_REAL_RUN_V1_WALL_MS;
  (void)snprintf(expected->expected_log_sha256,
                 sizeof expected->expected_log_sha256, "%s", empty_sha);
  for (i = 0u; i < T64_REAL_RUN_V1_EXPECTED_BOOT_STAGES; i++) {
    (void)snprintf(expected->expected_boot_stages[i].pc,
                   sizeof expected->expected_boot_stages[i].pc, "%s",
                   stage_pcs[i]);
  }
  (void)snprintf(
      expected->expected_boot_stages[T64_REAL_RUN_V1_STAGE_IPL3_FIRST_RETIRE]
          .detail.instruction,
      sizeof expected->expected_boot_stages[
                 T64_REAL_RUN_V1_STAGE_IPL3_FIRST_RETIRE]
          .detail.instruction,
      "%s", "00000000");
  expected->expected_boot_stages[T64_REAL_RUN_V1_STAGE_STAGE2_DMA]
      .detail.dma.dram_address = UINT64_C(0x1000);
  expected->expected_boot_stages[T64_REAL_RUN_V1_STAGE_STAGE2_DMA]
      .detail.dma.cart_address = UINT64_C(0x2000);
  expected->expected_boot_stages[T64_REAL_RUN_V1_STAGE_STAGE2_DMA]
      .detail.dma.length = UINT64_C(4);
  (void)snprintf(
      expected->expected_boot_stages[T64_REAL_RUN_V1_STAGE_EMBEDDED_ELF_LOAD]
          .detail.elf_sha256,
      sizeof expected->expected_boot_stages[
                 T64_REAL_RUN_V1_STAGE_EMBEDDED_ELF_LOAD]
          .detail.elf_sha256,
      "%s", test_elf_sha);
  (void)snprintf(expected->completion_pc, sizeof expected->completion_pc,
                 "%s", "ffffffff80000100");
  (void)snprintf(expected->completion_opcode,
                 sizeof expected->completion_opcode, "%s", "000d000d");
  expected->completion_break_code = UINT64_C(13);
  return true;
}
