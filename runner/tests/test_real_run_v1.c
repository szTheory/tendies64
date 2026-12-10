#include "t64_real_run_v1.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "t64_sha256.h"

#define DIGEST_A "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
#define DIGEST_B "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"
#define DIGEST_C "cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc"
#define DIGEST_D "dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd"
#define DIGEST_E "eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee"
#define DIGEST_F "ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff"
#define DIGEST_0 "0000000000000000000000000000000000000000000000000000000000000000"
#define DIGEST_1 "1111111111111111111111111111111111111111111111111111111111111111"
#define DIGEST_2 "2222222222222222222222222222222222222222222222222222222222222222"
#define LOG_SHA "96d7cb0584792a14719128b35d2ce224367d1ad6c395daf21d9c2a6a88a18563"
#define EMPTY_SHA "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
/* Mirrors T64_PHASE17_RUN_STAGE2_TRANSFER_SHA256. This test links only the v1
 * library and deliberately does not include the generated Phase 17 pins. */
#define TRANSFER_SHA \
  "8fb676da73ed25c97a250ee7fdc1c20f1d89ca6ee400220fbabdae16dd030cd0"

/* The additive ordered SP register/DMA trace, in the observer's wire shape:
 * TICK|KIND|ADDR|VAL|0|0 entries joined by ';'. */
#define SP_TRACE_LOG                                                          \
  "1116461|w|04040000|a4001000|0|0;1116463|w|04040004|003f8000|0|0;"          \
  "1116466|w|0404000c|0001f3ff|0|0;1116466|i|00000000|0000000a|0|0;"          \
  "1116472|w|04040000|a4000010|0|0;1116475|w|04040004|00802000|0|0;"          \
  "1116477|r|00000008|00000013|0|0"

/* The additive core_stop object, in canonical key order. */
#define CORE_STOP_JSON                                                        \
  "\"core_stop\":{\"opcode\":\"00000000\",\"pc\":\"ffffffffb0001058\","      \
  "\"reason\":\"cpu-unsupported\",\"retired\":\"3\",\"tick\":\"5\"},"
/* A present stage2-dma failure in canonical key order. */
#define FIRST_FAILURE_JSON                                                    \
  "{\"bus\":null,\"cause\":null,"                                             \
  "\"dma\":{\"cart_address\":\"1048576\",\"dram_address\":\"0\","             \
  "\"length_register\":\"1159\"},\"epc\":null,"                               \
  "\"kind\":\"stage2-dma-mismatch\",\"opcode\":null,\"pc\":null,"             \
  "\"tick\":\"5\"}"

#define ID_JSON \
  "{\"binding_sha256\":\"" DIGEST_D "\",\"boot_policy_sha256\":\"" DIGEST_C \
  "\",\"core_build_sha256\":\"" DIGEST_F "\",\"core_source_sha256\":\"" DIGEST_0 \
  "\",\"input_sha256\":\"" DIGEST_E "\",\"profile_id\":\"phase17-test-profile\",\"profile_sha256\":\"" DIGEST_B \
  "\",\"rom_sha256\":\"" DIGEST_A "\",\"runner_build_sha256\":\"" DIGEST_1 \
  "\",\"runner_source_sha256\":\"" DIGEST_2 "\"}"

#define MILESTONES_JSON \
  "[{\"name\":\"prepared-ipl3-entry\",\"pc\":\"ffffffffa4000040\",\"tick\":\"0\"}," \
  "{\"instruction\":\"3044d236\",\"name\":\"ipl3-first-retire\",\"pc\":\"ffffffffa4000040\",\"tick\":\"1\"}," \
  "{\"cart_address\":\"1048576\",\"dram_address\":\"0\",\"length\":\"4096\",\"name\":\"stage2-dma\",\"pc\":\"ffffffffa4000080\",\"tick\":\"4\"}," \
  "{\"name\":\"stage2-entry\",\"pc\":\"ffffffffa4000100\",\"tick\":\"8\"}," \
  "{\"elf_sha256\":\"" DIGEST_C "\",\"name\":\"embedded-elf-load\",\"pc\":\"ffffffffa4000200\",\"tick\":\"20\"}," \
  "{\"name\":\"stage3-entry\",\"pc\":\"ffffffffa4000300\",\"tick\":\"30\"}," \
  "{\"name\":\"elf-entry\",\"pc\":\"ffffffff80000400\",\"tick\":\"40\"}," \
  "{\"break_code\":\"13\",\"name\":\"completion-break\",\"opcode\":\"000d000d\",\"pc\":\"ffffffff80001234\",\"tick\":\"53\"}]"

#define PASS_PROGRESS \
  "{\"guest_ticks\":\"53\",\"milestones\":" MILESTONES_JSON \
  ",\"retired\":\"40\",\"trace_lost\":false}"
#define PASS_COMPLETION \
  "{\"break_code\":\"13\",\"opcode\":\"000d000d\",\"pc\":\"ffffffff80001234\",\"tick\":\"53\"}"
#define PASS_CHILD_GUEST \
  "{\"completion\":" PASS_COMPLETION ",\"first_failure\":null,\"log_bytes\":\"23\",\"log_sha256\":\"" LOG_SHA \
  "\",\"stop_kind\":\"break\"}"
#define PASS_GUEST \
  "{\"completion\":" PASS_COMPLETION ",\"first_failure\":null,\"log_bytes\":\"23\",\"log_sha256\":\"" LOG_SHA \
  "\",\"stop_kind\":\"break\",\"verdict\":\"pass\"}"

static const char child_literal[] =
    "{\"guest\":" PASS_CHILD_GUEST ",\"guest_bound\":\"600000\",\"identity\":"
    ID_JSON ",\"progress\":" PASS_PROGRESS
    ",\"schema\":\"t64.real-run-child\",\"schema_version\":1}\n";

static const char positive_literal[] =
    "{\"guest\":" PASS_GUEST
    ",\"host\":{\"child_exit\":\"0\",\"child_signal\":null,\"report_valid\":true,\"status\":\"ok\"},\"identity\":"
    ID_JSON ",\"limits\":{\"guest_ticks\":\"600000\",\"qualifying\":true,\"wall_ms\":\"30000\"},\"progress\":"
    PASS_PROGRESS ",\"schema\":\"t64.real-run\",\"schema_version\":1}\n";

static unsigned test_number;
static unsigned failure_count;

static void check(const char *name, bool condition) {
  test_number++;
  printf("%s %u - %s\n", condition ? "ok" : "not ok", test_number, name);
  if (!condition) {
    failure_count++;
  }
}

static bool read_expected_log(const char *bytes, size_t length,
                              const t64_real_run_v1_expected *expected,
                              t64_real_run_v1_report *out) {
  return t64_real_run_v1_read((const uint8_t *)bytes, length, expected,
                               (const uint8_t *)child_literal,
                               sizeof child_literal - 1u,
                               expected->expected_log,
                               expected->expected_log_bytes, out);
}

static void sha_text(const uint8_t *bytes, size_t length, char output[65]) {
  uint8_t digest[T64_SHA256_DIGEST_SIZE];
  t64_sha256_ctx hash;
  static const uint8_t empty[1] = {0u};
  if (bytes == NULL) {
    bytes = empty;
  }
  t64_sha256_init(&hash);
  t64_sha256_update(&hash, bytes, length);
  t64_sha256_final(&hash, digest);
  t64_sha256_hex(digest, output);
}

static void expected_init(t64_real_run_v1_expected *expected) {
  static const uint8_t transcript[] = "tendies64 libdragon 21\n";
  memset(expected, 0, sizeof *expected);
  (void)strcpy(expected->identity.rom_sha256, DIGEST_A);
  (void)strcpy(expected->identity.profile_id, "phase17-test-profile");
  (void)strcpy(expected->identity.profile_sha256, DIGEST_B);
  (void)strcpy(expected->identity.boot_policy_sha256, DIGEST_C);
  (void)strcpy(expected->identity.binding_sha256, DIGEST_D);
  (void)strcpy(expected->identity.input_sha256, DIGEST_E);
  (void)strcpy(expected->identity.core_build_sha256, DIGEST_F);
  (void)strcpy(expected->identity.core_source_sha256, DIGEST_0);
  (void)strcpy(expected->identity.runner_build_sha256, DIGEST_1);
  (void)strcpy(expected->identity.runner_source_sha256, DIGEST_2);
  expected->qualifying = true;
  expected->guest_bound = T64_REAL_RUN_V1_GUEST_TICKS;
  expected->wall_ms = T64_REAL_RUN_V1_WALL_MS;
  expected->expected_log = transcript;
  expected->expected_log_bytes = sizeof transcript - 1u;
  (void)strcpy(expected->expected_log_sha256, LOG_SHA);
  (void)strcpy(expected->expected_boot_stages[0].pc,
               "ffffffffa4000040");
  (void)strcpy(expected->expected_boot_stages[1].pc,
               "ffffffffa4000040");
  (void)strcpy(expected->expected_boot_stages[1].detail.instruction,
               "3044d236");
  (void)strcpy(expected->expected_boot_stages[2].pc,
               "ffffffffa4000080");
  expected->expected_boot_stages[2].detail.dma.cart_address = 1048576u;
  expected->expected_boot_stages[2].detail.dma.dram_address = 0u;
  expected->expected_boot_stages[2].detail.dma.length = 4096u;
  (void)strcpy(expected->expected_boot_stages[3].pc,
               "ffffffffa4000100");
  (void)strcpy(expected->expected_boot_stages[4].pc,
               "ffffffffa4000200");
  (void)strcpy(expected->expected_boot_stages[4].detail.elf_sha256,
               DIGEST_C);
  (void)strcpy(expected->expected_boot_stages[5].pc,
               "ffffffffa4000300");
  (void)strcpy(expected->expected_boot_stages[6].pc,
               "ffffffff80000400");
  (void)strcpy(expected->completion_pc, "ffffffff80001234");
  (void)strcpy(expected->completion_opcode, "000d000d");
  expected->completion_break_code = 13u;
}

static bool replace_once(const char *source, size_t source_length,
                         const char *before, const char *after,
                         char *destination, size_t destination_size,
                         size_t *destination_length) {
  const char *at = NULL;
  size_t before_length = strlen(before);
  size_t after_length = strlen(after);
  size_t i;
  for (i = 0u; i + before_length <= source_length; i++) {
    if (memcmp(source + i, before, before_length) == 0) {
      at = source + i;
      break;
    }
  }
  if (at == NULL || source_length - before_length > destination_size ||
      after_length > destination_size - (source_length - before_length)) {
    return false;
  }
  {
    size_t prefix = (size_t)(at - source);
    size_t suffix = source_length - prefix - before_length;
    size_t staged_length = prefix + after_length + suffix;
    /* Stage through a separate buffer: some callers replace in place, and a
     * longer replacement would make the suffix copy overlap the insertion. */
    char staged[T64_REAL_RUN_V1_MAX_BYTES + 64u];
    if (staged_length > sizeof staged) {
      return false;
    }
    memcpy(staged, source, prefix);
    memcpy(staged + prefix, after, after_length);
    memcpy(staged + prefix + after_length, at + before_length, suffix);
    memcpy(destination, staged, staged_length);
    *destination_length = staged_length;
  }
  return true;
}

static bool rejects_matching_boot_stage_change(
    const t64_real_run_v1_expected *expected, const char *before,
    const char *after) {
  char changed_child[T64_REAL_RUN_V1_MAX_BYTES];
  char changed_outer[T64_REAL_RUN_V1_MAX_BYTES];
  size_t changed_child_length = 0u;
  size_t changed_outer_length = 0u;
  t64_real_run_v1_report report;
  if (!replace_once(child_literal, sizeof child_literal - 1u, before, after,
                    changed_child, sizeof changed_child,
                    &changed_child_length) ||
      !replace_once(positive_literal, sizeof positive_literal - 1u, before,
                    after, changed_outer, sizeof changed_outer,
                    &changed_outer_length)) {
    return false;
  }
  return !t64_real_run_v1_read(
      (const uint8_t *)changed_outer, changed_outer_length, expected,
      (const uint8_t *)changed_child, changed_child_length,
      expected->expected_log, expected->expected_log_bytes, &report);
}

static bool make_valid_nonpass(const char *name,
                               const t64_real_run_v1_expected *expected,
                               t64_real_run_v1_report *report,
                               const uint8_t **capture,
                               size_t *capture_length,
                               char *child_output, size_t child_capacity,
                               size_t *child_output_length,
                               char *bytes, size_t capacity,
                               size_t *length) {
  static const uint8_t empty_capture[1] = {0u};
  static const uint8_t wrong_capture[] = "incorrect transcript\n";
  static const uint8_t partial_capture[] = "partial output";
  static uint8_t overflow_capture[T64_REAL_RUN_V1_MAX_LOG_BYTES];
  t64_real_run_v1_child child;
  const uint8_t *child_bytes = NULL;
  size_t child_length = 0u;
  *capture = expected->expected_log;
  *capture_length = expected->expected_log_bytes;
  if (!t64_real_run_v1_read_child((const uint8_t *)child_literal,
                                  sizeof child_literal - 1u, expected, &child)) {
    return false;
  }
  if (!read_expected_log(positive_literal, sizeof positive_literal - 1u,
                         expected, report)) {
    return false;
  }
  if (strcmp(name, "guest-timeout") == 0) {
    report->verdict = T64_REAL_RUN_V1_VERDICT_TIMEOUT;
    report->guest.stop_kind = T64_REAL_RUN_V1_STOP_GUEST_BOUND;
    report->guest.log_bytes = 0u;
    (void)strcpy(report->guest.log_sha256, EMPTY_SHA);
    *capture = empty_capture;
    *capture_length = 0u;
    report->guest.has_completion = false;
    report->guest_ticks = report->guest_bound;
    report->retired = 500u;
    report->stage_count = T64_REAL_RUN_V1_MAX_STAGES - 1u;
    child.guest.stop_kind = T64_REAL_RUN_V1_STOP_GUEST_BOUND;
    child.guest.log_bytes = 0u;
    (void)strcpy(child.guest.log_sha256, EMPTY_SHA);
    child.guest.has_completion = false;
    memset(&report->guest.first_failure, 0,
           sizeof report->guest.first_failure);
    report->guest.first_failure.present = true;
    report->guest.first_failure.kind = T64_REAL_RUN_V1_FAILURE_GUEST_BOUND;
    report->guest.first_failure.tick = report->guest_bound;
    child.guest.first_failure = report->guest.first_failure;
    child.guest_ticks = child.guest_bound;
    child.retired = 500u;
    child.stage_count = T64_REAL_RUN_V1_MAX_STAGES - 1u;
  } else if (strcmp(name, "wrong-transcript-fail") == 0) {
    report->verdict = T64_REAL_RUN_V1_VERDICT_FAIL;
    report->guest.log_bytes = sizeof wrong_capture - 1u;
    sha_text(wrong_capture, sizeof wrong_capture - 1u,
             report->guest.log_sha256);
    *capture = wrong_capture;
    *capture_length = sizeof wrong_capture - 1u;
  } else if (strcmp(name, "lost-trace-fail") == 0) {
    report->verdict = T64_REAL_RUN_V1_VERDICT_FAIL;
    report->trace_lost = true;
    child.trace_lost = true;
  } else if (strcmp(name, "child-exit") == 0) {
    report->verdict = T64_REAL_RUN_V1_VERDICT_FAIL;
    report->host_status = T64_REAL_RUN_V1_HOST_CHILD_EXIT;
    report->child_exit = 7u;
    report->has_child_exit = true;
  } else if (strcmp(name, "child-signal") == 0) {
    report->verdict = T64_REAL_RUN_V1_VERDICT_NOT_OBSERVED;
    report->host_status = T64_REAL_RUN_V1_HOST_CHILD_EXIT;
    report->report_valid = false;
    report->has_child_exit = false;
    report->child_exit = 0u;
    report->has_child_signal = true;
    report->child_signal = 11u;
    report->progress_known = false;
    report->guest_ticks = 0u;
    report->retired = 0u;
    report->stage_count = 0u;
    report->trace_lost = false;
    report->guest.stop_kind = T64_REAL_RUN_V1_STOP_NONE;
    report->guest.log_bytes = 0u;
    (void)strcpy(report->guest.log_sha256, EMPTY_SHA);
    *capture = empty_capture;
    *capture_length = 0u;
    report->guest.has_completion = false;
  } else if (strcmp(name, "output-overflow") == 0) {
    report->verdict = T64_REAL_RUN_V1_VERDICT_FAIL;
    report->host_status = T64_REAL_RUN_V1_HOST_OUTPUT_OVERFLOW;
    report->guest.stop_kind = T64_REAL_RUN_V1_STOP_OUTPUT_OVERFLOW;
    report->guest.has_completion = false;
    report->guest.log_bytes = T64_REAL_RUN_V1_MAX_LOG_BYTES;
    memset(overflow_capture, 'x', sizeof overflow_capture);
    sha_text(overflow_capture, sizeof overflow_capture,
             report->guest.log_sha256);
    *capture = overflow_capture;
    *capture_length = sizeof overflow_capture;
    report->guest_ticks = 52u;
    report->retired = 39u;
    report->stage_count = T64_REAL_RUN_V1_MAX_STAGES - 1u;
    child.guest.stop_kind = T64_REAL_RUN_V1_STOP_OUTPUT_OVERFLOW;
    child.guest.has_completion = false;
    child.guest.log_bytes = report->guest.log_bytes;
    (void)strcpy(child.guest.log_sha256, report->guest.log_sha256);
    child.guest_ticks = report->guest_ticks;
    child.retired = report->retired;
    child.stage_count = report->stage_count;
  } else if (strcmp(name, "wall-timeout") == 0) {
    report->verdict = T64_REAL_RUN_V1_VERDICT_NOT_OBSERVED;
    report->host_status = T64_REAL_RUN_V1_HOST_WALL_TIMEOUT;
    report->report_valid = false;
    report->has_child_exit = false;
    report->child_exit = 0u;
    report->has_child_signal = true;
    report->child_signal = 15u;
    report->progress_known = false;
    report->guest_ticks = 0u;
    report->retired = 0u;
    report->stage_count = 0u;
    report->trace_lost = false;
    report->guest.stop_kind = T64_REAL_RUN_V1_STOP_NONE;
    report->guest.log_bytes = sizeof partial_capture - 1u;
    sha_text(partial_capture, sizeof partial_capture - 1u,
             report->guest.log_sha256);
    *capture = partial_capture;
    *capture_length = sizeof partial_capture - 1u;
    report->guest.has_completion = false;
  } else if (strcmp(name, "prelaunch-refusal") == 0) {
    report->verdict = T64_REAL_RUN_V1_VERDICT_NOT_OBSERVED;
    report->host_status = T64_REAL_RUN_V1_HOST_REFUSED;
    report->report_valid = false;
    report->has_child_exit = false;
    report->has_child_signal = false;
    report->progress_known = true;
    report->guest_ticks = 0u;
    report->retired = 0u;
    report->stage_count = 0u;
    report->trace_lost = false;
    report->guest.stop_kind = T64_REAL_RUN_V1_STOP_REFUSED;
    report->guest.log_bytes = 0u;
    (void)strcpy(report->guest.log_sha256, EMPTY_SHA);
    *capture = empty_capture;
    *capture_length = 0u;
    report->guest.has_completion = false;
  } else if (strcmp(name, "invalid-report") == 0) {
    report->verdict = T64_REAL_RUN_V1_VERDICT_NOT_OBSERVED;
    report->host_status = T64_REAL_RUN_V1_HOST_INVALID_REPORT;
    report->report_valid = false;
    report->progress_known = false;
    report->guest_ticks = 0u;
    report->retired = 0u;
    report->stage_count = 0u;
    report->trace_lost = false;
    report->guest.stop_kind = T64_REAL_RUN_V1_STOP_NONE;
    report->guest.log_bytes = 0u;
    (void)strcpy(report->guest.log_sha256, EMPTY_SHA);
    *capture = empty_capture;
    *capture_length = 0u;
    report->guest.has_completion = false;
  } else if (strcmp(name, "io-error") == 0) {
    report->verdict = T64_REAL_RUN_V1_VERDICT_NOT_OBSERVED;
    report->host_status = T64_REAL_RUN_V1_HOST_IO_ERROR;
    report->report_valid = false;
    report->has_child_exit = false;
    report->has_child_signal = false;
    report->progress_known = false;
    report->guest_ticks = 0u;
    report->retired = 0u;
    report->stage_count = 0u;
    report->trace_lost = false;
    report->guest.stop_kind = T64_REAL_RUN_V1_STOP_NONE;
    report->guest.log_bytes = 0u;
    (void)strcpy(report->guest.log_sha256, EMPTY_SHA);
    *capture = empty_capture;
    *capture_length = 0u;
    report->guest.has_completion = false;
  } else {
    return false;
  }
  if (report->report_valid) {
    if (!t64_real_run_v1_write_child(&child, expected, child_output,
                                      child_capacity,
                                      child_output_length)) {
      return false;
    }
    child_bytes = (const uint8_t *)child_output;
    child_length = *child_output_length;
  } else {
    *child_output_length = 0u;
  }
  if (!t64_real_run_v1_write(report, expected, child_bytes, child_length,
                              *capture, *capture_length,
                              bytes, capacity, length)) {
    (void)fprintf(stderr, "cannot encode nonpass fixture: %s\n", name);
    return false;
  }
  return true;
}

int main(void) {
  t64_real_run_v1_expected expected;
  t64_real_run_v1_child child;
  t64_real_run_v1_report report;
  char output[T64_REAL_RUN_V1_MAX_BYTES];
  char changed[T64_REAL_RUN_V1_MAX_BYTES + 32u];
  size_t output_length = 0u;
  size_t changed_length = 0u;
  size_t i;
  expected_init(&expected);

  check("independent child literal is accepted",
        t64_real_run_v1_read_child((const uint8_t *)child_literal,
                                    sizeof child_literal - 1u, &expected,
                                    &child));
  check("child writer emits accepted canonical round trip",
        t64_real_run_v1_write_child(&child, &expected, output, sizeof output,
                                     &output_length) &&
            t64_real_run_v1_read_child((const uint8_t *)output, output_length,
                                        &expected, &child));
  check("independent supervisor literal is accepted",
        read_expected_log(positive_literal, sizeof positive_literal - 1u,
                          &expected, &report));
  check("supervisor writer emits accepted canonical round trip",
        t64_real_run_v1_write(&report, &expected,
                               (const uint8_t *)child_literal,
                               sizeof child_literal - 1u, expected.expected_log,
                               expected.expected_log_bytes, output,
                               sizeof output, &output_length) &&
            read_expected_log(output, output_length, &expected, &report));
  {
    static const uint8_t empty_capture[1] = {0u};
    t64_real_run_v1_child failed_child = child;
    t64_real_run_v1_report failed_report;
    t64_real_run_v1_report pass_report;
    char failed_child_bytes[T64_REAL_RUN_V1_MAX_BYTES];
    char failed_outer_bytes[T64_REAL_RUN_V1_MAX_BYTES];
    char mutated[T64_REAL_RUN_V1_MAX_BYTES];
    size_t failed_child_length = 0u;
    size_t failed_outer_length = 0u;
    size_t mutated_length = 0u;
    t64_real_run_v1_first_failure *failure;

    check("failure fixture starts from a valid supervisor pass",
          read_expected_log(positive_literal, sizeof positive_literal - 1u,
                            &expected, &pass_report));
    failed_child.progress_known = true;
    failed_child.guest_ticks = 5u;
    failed_child.retired = 3u;
    failed_child.trace_lost = false;
    failed_child.stage_count = 0u;
    failed_child.guest.stop_kind = T64_REAL_RUN_V1_STOP_UNSUPPORTED;
    failed_child.guest.has_completion = false;
    failed_child.guest.log_bytes = 0u;
    (void)strcpy(failed_child.guest.log_sha256, EMPTY_SHA);
    failure = &failed_child.guest.first_failure;
    memset(failure, 0, sizeof *failure);
    failure->present = true;
    failure->kind = T64_REAL_RUN_V1_FAILURE_COMPLETION_EXCEPTION;
    failure->tick = 5u;
    failure->has_pc = true;
    (void)strcpy(failure->pc, "ffffffff80001230");
    failure->has_opcode = true;
    (void)strcpy(failure->opcode, "0000000d");
    failure->has_cause = true;
    failure->cause = 36u;
    failure->has_epc = true;
    (void)strcpy(failure->epc, "ffffffff80001230");
    failure->has_bus = true;
    failure->bus_kind = T64_REAL_RUN_V1_BUS_WRITE32;
    failure->bus_address = UINT32_C(0x0460000c);
    failure->bus_value = UINT32_C(0x00000487);
    failure->has_dma_dram_address = true;
    failure->dma_dram_address = 0u;
    failure->has_dma_cart_address = true;
    failure->dma_cart_address = UINT32_C(0x00100000);
    failure->has_dma_length_register = true;
    failure->dma_length_register = UINT32_C(0x00000487);
    failure->has_pi_complete_probe = true;
    failure->pi_complete_step = 2u;
    failure->pi_complete_transfer_unavailable = false;
    (void)strcpy(failure->pi_complete_transfer_sha, DIGEST_A);
    (void)strcpy(failure->pi_complete_expected_sha, TRANSFER_SHA);
    failure->has_step_log = true;
    (void)strcpy(failure->step_log,
                 "2|w|04600000|803ffb78|0|1;3|w|04600004|00100000|1|2;"
                 "4|i|00000000|00000063|2|3;5|w|0460000c|00000487|3|4");
    failure->step_log_overflow = false;
    failure->pi_range_read_count = 2u;
    failure->has_sp_step_log = true;
    (void)strcpy(failure->sp_step_log, SP_TRACE_LOG);
    failure->sp_step_log_overflow = false;
    failure->sp_range_read_count = 2u;

    failed_report = pass_report;
    failed_report.progress_known = true;
    failed_report.guest_ticks = 5u;
    failed_report.retired = 3u;
    failed_report.trace_lost = false;
    failed_report.stage_count = 0u;
    failed_report.verdict = T64_REAL_RUN_V1_VERDICT_FAIL;
    failed_report.guest = failed_child.guest;
    failed_report.guest_ticks = failed_child.guest_ticks;
    failed_report.retired = failed_child.retired;
    failed_report.has_child_exit = true;
    failed_report.child_exit = 0u;

    {
      const bool wrote_child = t64_real_run_v1_write_child(
          &failed_child, &expected, failed_child_bytes,
          sizeof failed_child_bytes, &failed_child_length);
      const bool read_child = wrote_child && t64_real_run_v1_read_child(
          (const uint8_t *)failed_child_bytes, failed_child_length,
          &expected, &child);
      check("bounded first failure serializes and reads with guest status",
            read_child && child.guest.first_failure.present &&
                child.guest.first_failure.cause == 36u &&
                child.guest.first_failure.has_epc &&
                child.guest.first_failure.has_pi_complete_probe &&
                child.guest.first_failure.pi_complete_step == 2u &&
                !child.guest.first_failure.pi_complete_transfer_unavailable &&
                strcmp(child.guest.first_failure.pi_complete_transfer_sha,
                       DIGEST_A) == 0 &&
                strcmp(child.guest.first_failure.pi_complete_expected_sha,
                       TRANSFER_SHA) == 0 &&
                child.guest.first_failure.has_step_log &&
                strcmp(child.guest.first_failure.step_log,
                       "2|w|04600000|803ffb78|0|1;3|w|04600004|00100000|1|2;"
                       "4|i|00000000|00000063|2|3;5|w|0460000c|00000487|3|4") ==
                    0 &&
                !child.guest.first_failure.step_log_overflow &&
                child.guest.first_failure.pi_range_read_count == 2u &&
                child.guest.first_failure.has_sp_step_log &&
                strcmp(child.guest.first_failure.sp_step_log,
                       SP_TRACE_LOG) == 0 &&
                !child.guest.first_failure.sp_step_log_overflow &&
                child.guest.first_failure.sp_range_read_count == 2u &&
                child.guest.stop_kind == T64_REAL_RUN_V1_STOP_UNSUPPORTED);
    }
    check("supervisor binds first failure to the companion child",
          t64_real_run_v1_write(
              &failed_report, &expected,
              (const uint8_t *)failed_child_bytes, failed_child_length,
              empty_capture, 0u, failed_outer_bytes,
              sizeof failed_outer_bytes, &failed_outer_length) &&
              t64_real_run_v1_read(
                  (const uint8_t *)failed_outer_bytes, failed_outer_length,
                  &expected, (const uint8_t *)failed_child_bytes,
                  failed_child_length, empty_capture, 0u, &report) &&
              report.guest.first_failure.has_dma_length_register &&
              report.guest.first_failure.has_pi_complete_probe &&
              report.guest.first_failure.pi_complete_step == 2u &&
              !report.guest.first_failure.pi_complete_transfer_unavailable &&
              strcmp(report.guest.first_failure.pi_complete_transfer_sha,
                     DIGEST_A) == 0 &&
              strcmp(report.guest.first_failure.pi_complete_expected_sha,
                     TRANSFER_SHA) == 0 &&
              report.guest.first_failure.has_step_log &&
              strcmp(report.guest.first_failure.step_log,
                     "2|w|04600000|803ffb78|0|1;3|w|04600004|00100000|1|2;"
                     "4|i|00000000|00000063|2|3;5|w|0460000c|00000487|3|4") ==
                  0 &&
              !report.guest.first_failure.step_log_overflow &&
              report.guest.first_failure.pi_range_read_count == 2u &&
              report.guest.first_failure.has_sp_step_log &&
              strcmp(report.guest.first_failure.sp_step_log,
                     SP_TRACE_LOG) == 0 &&
              !report.guest.first_failure.sp_step_log_overflow &&
              report.guest.first_failure.sp_range_read_count == 2u &&
              report.host_status == T64_REAL_RUN_V1_HOST_OK &&
              report.verdict == T64_REAL_RUN_V1_VERDICT_FAIL);
    check("pass cannot carry a first-failure record",
          (pass_report.guest.first_failure = failed_child.guest.first_failure,
           !t64_real_run_v1_write(
               &pass_report, &expected, (const uint8_t *)child_literal,
               sizeof child_literal - 1u, expected.expected_log,
               expected.expected_log_bytes, output, sizeof output,
               &output_length)));
    check("child reader requires the explicit null first-failure member",
          replace_once(child_literal, sizeof child_literal - 1u,
                       "\"first_failure\":null,", "", mutated,
                       sizeof mutated, &mutated_length) &&
              !t64_real_run_v1_read_child(
                  (const uint8_t *)mutated, mutated_length, &expected,
                  &child));

    check("rejects child whose first-failure details disagree with outer",
          replace_once(failed_child_bytes, failed_child_length,
                       "ffffffff80001230", "ffffffff80001231", mutated,
                       sizeof mutated, &mutated_length) &&
              !t64_real_run_v1_read(
                  (const uint8_t *)failed_outer_bytes, failed_outer_length,
                  &expected, (const uint8_t *)mutated, mutated_length,
                  empty_capture, 0u, &report));
    check("rejects oversized first-failure Cause value",
          replace_once(failed_child_bytes, failed_child_length,
                       "\"cause\":\"36\"",
                       "\"cause\":\"4294967296\"", mutated,
                       sizeof mutated, &mutated_length) &&
              !t64_real_run_v1_read_child(
                  (const uint8_t *)mutated, mutated_length, &expected,
                  &child));
    check("rejects unknown first-failure kind",
          replace_once(failed_child_bytes, failed_child_length,
                       "completion-exception-mismatch", "mystery-exception",
                       mutated, sizeof mutated, &mutated_length) &&
              !t64_real_run_v1_read_child(
                  (const uint8_t *)mutated, mutated_length, &expected,
                  &child));

    /* Test C: an SP trace requires both companions and printable content. */
    check("rejects an SP trace without its overflow companion",
          replace_once(failed_child_bytes, failed_child_length,
                       "\"sp_step_log_overflow\":\"0\",", "", mutated,
                       sizeof mutated, &mutated_length) &&
              !t64_real_run_v1_read_child(
                  (const uint8_t *)mutated, mutated_length, &expected,
                  &child));
    check("rejects an SP trace without its read-count companion",
          replace_once(failed_child_bytes, failed_child_length,
                       "\"sp_range_read_count\":\"2\",", "", mutated,
                       sizeof mutated, &mutated_length) &&
              !t64_real_run_v1_read_child(
                  (const uint8_t *)mutated, mutated_length, &expected,
                  &child));
    check("rejects SP companions without the log",
          replace_once(failed_child_bytes, failed_child_length,
                       "\"sp_step_log\":\"" SP_TRACE_LOG "\",", "", mutated,
                       sizeof mutated, &mutated_length) &&
              !t64_real_run_v1_read_child(
                  (const uint8_t *)mutated, mutated_length, &expected,
                  &child));
    check("rejects an SP log overflow other than 0 or 1",
          replace_once(failed_child_bytes, failed_child_length,
                       "\"sp_step_log_overflow\":\"0\"",
                       "\"sp_step_log_overflow\":\"2\"", mutated,
                       sizeof mutated, &mutated_length) &&
              !t64_real_run_v1_read_child(
                  (const uint8_t *)mutated, mutated_length, &expected,
                  &child));
    check("rejects a non-printable byte in the SP log",
          replace_once(failed_child_bytes, failed_child_length, "1116461",
                       "111646\x7f", mutated, sizeof mutated,
                       &mutated_length) &&
              !t64_real_run_v1_read_child(
                  (const uint8_t *)mutated, mutated_length, &expected,
                  &child));

    /* Test D: the outer-to-child bind covers all three SP values, so an
     * altered trace cannot cross the layer boundary. */
    check("rejects a child SP log that differs from the outer",
          replace_once(failed_child_bytes, failed_child_length, "1116461",
                       "1116462", mutated, sizeof mutated,
                       &mutated_length) &&
              !t64_real_run_v1_read(
                  (const uint8_t *)failed_outer_bytes, failed_outer_length,
                  &expected, (const uint8_t *)mutated, mutated_length,
                  empty_capture, 0u, &report));
    check("rejects a child SP overflow that differs from the outer",
          replace_once(failed_child_bytes, failed_child_length,
                       "\"sp_step_log_overflow\":\"0\"",
                       "\"sp_step_log_overflow\":\"1\"", mutated,
                       sizeof mutated, &mutated_length) &&
              !t64_real_run_v1_read(
                  (const uint8_t *)failed_outer_bytes, failed_outer_length,
                  &expected, (const uint8_t *)mutated, mutated_length,
                  empty_capture, 0u, &report));
    check("rejects a child SP read count that differs from the outer",
          replace_once(failed_child_bytes, failed_child_length,
                       "\"sp_range_read_count\":\"2\"",
                       "\"sp_range_read_count\":\"3\"", mutated,
                       sizeof mutated, &mutated_length) &&
              !t64_real_run_v1_read(
                  (const uint8_t *)failed_outer_bytes, failed_outer_length,
                  &expected, (const uint8_t *)mutated, mutated_length,
                  empty_capture, 0u, &report));

    /* Test E: a full PI step log and a full SP step log still fit the bounded
     * report and round-trip. */
    {
      t64_real_run_v1_child big = failed_child;
      size_t big_length = 0u;
      memset(big.guest.first_failure.step_log, 'a',
             T64_REAL_RUN_V1_STEP_LOG_SIZE - 1u);
      big.guest.first_failure.step_log[T64_REAL_RUN_V1_STEP_LOG_SIZE - 1u] =
          '\0';
      memset(big.guest.first_failure.sp_step_log, 'b',
             T64_REAL_RUN_V1_SP_STEP_LOG_SIZE - 1u);
      big.guest.first_failure
          .sp_step_log[T64_REAL_RUN_V1_SP_STEP_LOG_SIZE - 1u] = '\0';
      big.guest.first_failure.step_log_overflow = false;
      big.guest.first_failure.sp_step_log_overflow = false;
      check("bounds a full PI log and a full SP log within the report",
            t64_real_run_v1_write_child(&big, &expected, output,
                                         sizeof output, &big_length) &&
                t64_real_run_v1_read_child((const uint8_t *)output,
                                            big_length, &expected, &child) &&
                child.guest.first_failure.has_sp_step_log &&
                strlen(child.guest.first_failure.step_log) ==
                    T64_REAL_RUN_V1_STEP_LOG_SIZE - 1u &&
                strlen(child.guest.first_failure.sp_step_log) ==
                    T64_REAL_RUN_V1_SP_STEP_LOG_SIZE - 1u);
    }
  }
  {
    /* The additive ordered SP trace is allowed-but-optional inside the dma
     * diagnostic. This literal is canonical JSON (sorted dma keys) carrying
     * the three companion keys together; before the extension the reader
     * rejects sp_* as unknown dma keys. */
    static const char sp_child[] =
        "{\"guest\":{\"completion\":null,\"first_failure\":{\"bus\":null,"
        "\"cause\":null,\"dma\":{\"cart_address\":\"1048576\","
        "\"dram_address\":\"0\",\"length_register\":\"1159\","
        "\"sp_range_read_count\":\"2\",\"sp_step_log\":\"" SP_TRACE_LOG "\","
        "\"sp_step_log_overflow\":\"0\"},\"epc\":null,"
        "\"kind\":\"stage2-dma-mismatch\",\"opcode\":null,\"pc\":null,"
        "\"tick\":\"5\"},\"log_bytes\":\"0\",\"log_sha256\":\"" EMPTY_SHA
        "\",\"stop_kind\":\"unsupported\"},\"guest_bound\":\"600000\","
        "\"identity\":" ID_JSON ",\"progress\":{\"guest_ticks\":\"5\","
        "\"milestones\":[],\"retired\":\"3\",\"trace_lost\":false},"
        "\"schema\":\"t64.real-run-child\",\"schema_version\":1}\n";
    check("accepts an ordered SP trace inside the dma diagnostic",
          t64_real_run_v1_read_child((const uint8_t *)sp_child,
                                     sizeof sp_child - 1u, &expected, &child));
  }
  {
    /* The preserved attempt-04 envelope's dma object carries exactly the three
     * original keys. The additive diagnostic must be allowed-but-optional so
     * that report still parses. */
    static const char legacy_dma_child[] =
        "{\"guest\":{\"completion\":null,\"first_failure\":{\"bus\":null,"
        "\"cause\":null,\"dma\":{\"cart_address\":\"1048576\","
        "\"dram_address\":\"0\",\"length_register\":\"1159\"},"
        "\"epc\":null,\"kind\":\"stage2-dma-mismatch\",\"opcode\":null,"
        "\"pc\":null,\"tick\":\"5\"},\"log_bytes\":\"0\","
        "\"log_sha256\":\"" EMPTY_SHA "\",\"stop_kind\":\"unsupported\"},"
        "\"guest_bound\":\"600000\",\"identity\":" ID_JSON ","
        "\"progress\":{\"guest_ticks\":\"5\",\"milestones\":[],"
        "\"retired\":\"3\",\"trace_lost\":false},"
        "\"schema\":\"t64.real-run-child\",\"schema_version\":1}\n";
    check("accepts a legacy dma object with only the three original keys",
          t64_real_run_v1_read_child(
              (const uint8_t *)legacy_dma_child,
              sizeof legacy_dma_child - 1u, &expected, &child) &&
              !child.guest.first_failure.has_pi_complete_probe &&
              !child.guest.first_failure.has_step_log &&
              !child.guest.first_failure.has_sp_step_log &&
              !child.guest.has_core_stop &&
              child.guest.first_failure.dma_length_register ==
                  UINT32_C(0x00000487));
  }
  {
    /* Tests A-D: the additive core_stop object and the distinct observer-error
     * stop kind. Each literal is canonical JSON so the RED failures are the
     * semantic rejections (unknown key / unknown stop name), not syntax. */
    static const char core_child[] =
        "{\"guest\":{\"completion\":null," CORE_STOP_JSON "\"first_failure\":" FIRST_FAILURE_JSON
        ",\"log_bytes\":\"0\",\"log_sha256\":\"" EMPTY_SHA
        "\",\"stop_kind\":\"unsupported\"},"
        "\"guest_bound\":\"600000\",\"identity\":" ID_JSON ","
        "\"progress\":{\"guest_ticks\":\"5\",\"milestones\":[],"
        "\"retired\":\"3\",\"trace_lost\":false},"
        "\"schema\":\"t64.real-run-child\",\"schema_version\":1}\n";
    char mutated[T64_REAL_RUN_V1_MAX_BYTES];
    size_t mutated_length = 0u;
    t64_real_run_v1_child core_child_parsed;

    /* Test A: round-trip and allowed-but-optional null/absent forms. */
    check("parses an additive core_stop object",
          t64_real_run_v1_read_child((const uint8_t *)core_child,
                                     sizeof core_child - 1u, &expected,
                                     &core_child_parsed) &&
              core_child_parsed.guest.has_core_stop &&
              core_child_parsed.guest.core_stop.reason == 7u &&
              core_child_parsed.guest.core_stop.tick == 5u &&
              core_child_parsed.guest.core_stop.retired == 3u &&
              core_child_parsed.guest.core_stop.has_pc &&
              core_child_parsed.guest.core_stop.pc == UINT32_C(0xb0001058) &&
              core_child_parsed.guest.core_stop.has_opcode &&
              core_child_parsed.guest.core_stop.opcode == 0u);
    check("writer round-trips the core_stop object",
          t64_real_run_v1_read_child((const uint8_t *)core_child,
                                     sizeof core_child - 1u, &expected,
                                     &core_child_parsed) &&
              t64_real_run_v1_write_child(&core_child_parsed, &expected, output,
                                          sizeof output, &output_length) &&
              t64_real_run_v1_read_child((const uint8_t *)output,
                                          output_length, &expected, &child) &&
              child.guest.has_core_stop &&
              child.guest.core_stop.reason == 7u &&
              child.guest.core_stop.has_pc &&
              child.guest.core_stop.pc == UINT32_C(0xb0001058));
    check("accepts a null core_stop member",
          replace_once(core_child, sizeof core_child - 1u, CORE_STOP_JSON,
                       "\"core_stop\":null,", mutated, sizeof mutated,
                       &mutated_length) &&
              t64_real_run_v1_read_child((const uint8_t *)mutated,
                                          mutated_length, &expected, &child) &&
              !child.guest.has_core_stop);
    check("accepts an omitted core_stop member",
          replace_once(core_child, sizeof core_child - 1u, CORE_STOP_JSON, "",
                       mutated, sizeof mutated, &mutated_length) &&
              t64_real_run_v1_read_child((const uint8_t *)mutated,
                                          mutated_length, &expected, &child) &&
              !child.guest.has_core_stop);

    /* Test B: malformed core_stop objects are rejected. */
    check("rejects a core_stop with an unknown key",
          replace_once(core_child, sizeof core_child - 1u,
                       "\"core_stop\":{\"opcode\"",
                       "\"core_stop\":{\"extra\":\"0\",\"opcode\"", mutated,
                       sizeof mutated, &mutated_length) &&
              !t64_real_run_v1_read_child((const uint8_t *)mutated,
                                           mutated_length, &expected, &child));
    check("rejects a core_stop missing reason",
          replace_once(core_child, sizeof core_child - 1u,
                       "\"reason\":\"cpu-unsupported\",", "", mutated,
                       sizeof mutated, &mutated_length) &&
              !t64_real_run_v1_read_child((const uint8_t *)mutated,
                                           mutated_length, &expected, &child));
    check("rejects a core_stop missing tick",
          replace_once(core_child, sizeof core_child - 1u,
                       "\"retired\":\"3\",\"tick\":\"5\"}", "\"retired\":\"3\"}",
                       mutated, sizeof mutated, &mutated_length) &&
              !t64_real_run_v1_read_child((const uint8_t *)mutated,
                                           mutated_length, &expected, &child));
    check("rejects a core_stop with an unknown reason",
          replace_once(core_child, sizeof core_child - 1u,
                       "\"reason\":\"cpu-unsupported\"", "\"reason\":\"mystery\"",
                       mutated, sizeof mutated, &mutated_length) &&
              !t64_real_run_v1_read_child((const uint8_t *)mutated,
                                           mutated_length, &expected, &child));
    check("rejects a core_stop PC that is not 16 hex",
          replace_once(core_child, sizeof core_child - 1u,
                       "\"pc\":\"ffffffffb0001058\"", "\"pc\":\"b0001058\"",
                       mutated, sizeof mutated, &mutated_length) &&
              !t64_real_run_v1_read_child((const uint8_t *)mutated,
                                           mutated_length, &expected, &child));
    check("rejects a core_stop opcode that is not 8 hex",
          replace_once(core_child, sizeof core_child - 1u,
                       "\"opcode\":\"00000000\"", "\"opcode\":\"0\"", mutated,
                       sizeof mutated, &mutated_length) &&
              !t64_real_run_v1_read_child((const uint8_t *)mutated,
                                           mutated_length, &expected, &child));

    /* Test C: observer-error is a distinct stop kind and never pass-eligible. */
    check("parses a distinct observer-error stop kind",
          replace_once(core_child, sizeof core_child - 1u,
                       "\"stop_kind\":\"unsupported\"",
                       "\"stop_kind\":\"observer-error\"", mutated,
                       sizeof mutated, &mutated_length) &&
              t64_real_run_v1_read_child((const uint8_t *)mutated,
                                          mutated_length, &expected,
                                          &core_child_parsed) &&
              core_child_parsed.guest.stop_kind ==
                  T64_REAL_RUN_V1_STOP_OBSERVER_ERROR &&
              core_child_parsed.guest.stop_kind !=
                  T64_REAL_RUN_V1_STOP_UNSUPPORTED);
    check("observer-error requires a first_failure",
          replace_once(core_child, sizeof core_child - 1u, FIRST_FAILURE_JSON,
                       "null", mutated, sizeof mutated, &mutated_length) &&
              replace_once(mutated, mutated_length,
                           "\"stop_kind\":\"unsupported\"",
                           "\"stop_kind\":\"observer-error\"", mutated,
                           sizeof mutated, &mutated_length) &&
              !t64_real_run_v1_read_child((const uint8_t *)mutated,
                                           mutated_length, &expected, &child));
    {
      t64_real_run_v1_report observer_report;
      t64_real_run_v1_child observer_child;
      check("observer-error is never pass-eligible",
            read_expected_log(positive_literal, sizeof positive_literal - 1u,
                              &expected, &observer_report) &&
                replace_once(core_child, sizeof core_child - 1u,
                             "\"stop_kind\":\"unsupported\"",
                             "\"stop_kind\":\"observer-error\"", mutated,
                             sizeof mutated, &mutated_length) &&
                t64_real_run_v1_read_child((const uint8_t *)mutated,
                                            mutated_length, &expected,
                                            &observer_child) &&
                (observer_report.guest = observer_child.guest,
                 observer_report.verdict = T64_REAL_RUN_V1_VERDICT_PASS,
                 !t64_real_run_v1_write(
                     &observer_report, &expected, NULL, 0u,
                     expected.expected_log, expected.expected_log_bytes, output,
                     sizeof output, &output_length)));
    }
  }

  {
    static const uint8_t changed_capture[] = "tendies64 libdragon 20\n";
    check("rejects a pass whose capture bytes differ from its report",
          !t64_real_run_v1_read((const uint8_t *)positive_literal,
                                 sizeof positive_literal - 1u, &expected,
                                 (const uint8_t *)child_literal,
                                 sizeof child_literal - 1u,
                                 changed_capture,
                                 sizeof changed_capture - 1u, &report));
    check("writer rejects a forged report digest without matching capture",
          !t64_real_run_v1_write(&report, &expected,
                                  (const uint8_t *)child_literal,
                                  sizeof child_literal - 1u, changed_capture,
                                  sizeof changed_capture - 1u, output,
                                  sizeof output, &output_length));
  }
  check("rejects a pass with no companion child report",
        !t64_real_run_v1_read((const uint8_t *)positive_literal,
                               sizeof positive_literal - 1u, &expected, NULL, 0u,
                               expected.expected_log,
                               expected.expected_log_bytes, &report));
  {
    size_t changed_child_length = 0u;
    bool made = replace_once(child_literal, sizeof child_literal - 1u,
                             "3044d236", "3044d237", changed,
                             sizeof changed, &changed_child_length);
    bool child_is_individually_valid = made &&
        t64_real_run_v1_read_child((const uint8_t *)changed,
                                    changed_child_length, &expected, &child);
    check("rejects outer pass detached from valid child observations",
          child_is_individually_valid &&
              !t64_real_run_v1_read((const uint8_t *)positive_literal,
                                     sizeof positive_literal - 1u, &expected,
                                     (const uint8_t *)changed,
                                     changed_child_length,
                                     expected.expected_log,
                                     expected.expected_log_bytes, &report));
  }

#define REJECT_REPLACEMENT(label, before, after)                                  \
  do {                                                                            \
    bool made = replace_once(positive_literal, sizeof positive_literal - 1u,     \
                             (before), (after), changed, sizeof changed,         \
                             &changed_length);                                    \
    check((label), made && !read_expected_log(                                    \
                              changed, changed_length, &expected, &report));       \
  } while (0)

#define REJECT_BOOT_STAGE_CHANGE(label, before, after)                           \
  check((label), rejects_matching_boot_stage_change(&expected, (before),         \
                                                     (after)))

  REJECT_REPLACEMENT("rejects wrong schema", "t64.real-run", "t64.real-rUn");
  REJECT_REPLACEMENT("rejects wrong version", "schema_version\":1",
                     "schema_version\":2");
  REJECT_REPLACEMENT("rejects duplicate root key", "\"schema\":\"t64.real-run\"",
                     "\"schema\":\"t64.real-run\",\"schema\":\"t64.real-run\"");
  REJECT_REPLACEMENT("rejects an unknown root key", "\"schema_version\":1}",
                     "\"schema_version\":1,\"z\":0}");
  REJECT_REPLACEMENT("rejects missing first-failure member",
                     "\"first_failure\":null,", "");
  REJECT_REPLACEMENT("rejects wrong ROM identity", "\"rom_sha256\":\"" DIGEST_A,
                     "\"rom_sha256\":\"" DIGEST_B);
  REJECT_REPLACEMENT("rejects wrong input identity", "\"input_sha256\":\"" DIGEST_E,
                     "\"input_sha256\":\"" DIGEST_F);
  REJECT_REPLACEMENT("rejects reordered stage names",
                     "\"name\":\"prepared-ipl3-entry\"",
                     "\"name\":\"stage2-entry\"");
  REJECT_BOOT_STAGE_CHANGE(
      "rejects matching child and outer with wrong prepared-entry PC",
      "{\"name\":\"prepared-ipl3-entry\",\"pc\":\"ffffffffa4000040\",\"tick\":\"0\"}",
      "{\"name\":\"prepared-ipl3-entry\",\"pc\":\"ffffffffa4000041\",\"tick\":\"0\"}");
  REJECT_BOOT_STAGE_CHANGE(
      "rejects matching child and outer with wrong first-retire PC",
      "{\"instruction\":\"3044d236\",\"name\":\"ipl3-first-retire\",\"pc\":\"ffffffffa4000040\",\"tick\":\"1\"}",
      "{\"instruction\":\"3044d236\",\"name\":\"ipl3-first-retire\",\"pc\":\"ffffffffa4000041\",\"tick\":\"1\"}");
  REJECT_BOOT_STAGE_CHANGE(
      "rejects matching child and outer with wrong first-retire instruction",
      "{\"instruction\":\"3044d236\",\"name\":\"ipl3-first-retire\",\"pc\":\"ffffffffa4000040\",\"tick\":\"1\"}",
      "{\"instruction\":\"3044d237\",\"name\":\"ipl3-first-retire\",\"pc\":\"ffffffffa4000040\",\"tick\":\"1\"}");
  REJECT_BOOT_STAGE_CHANGE(
      "rejects matching child and outer with wrong DMA observation PC",
      "{\"cart_address\":\"1048576\",\"dram_address\":\"0\",\"length\":\"4096\",\"name\":\"stage2-dma\",\"pc\":\"ffffffffa4000080\",\"tick\":\"4\"}",
      "{\"cart_address\":\"1048576\",\"dram_address\":\"0\",\"length\":\"4096\",\"name\":\"stage2-dma\",\"pc\":\"ffffffffa4000081\",\"tick\":\"4\"}");
  REJECT_BOOT_STAGE_CHANGE(
      "rejects matching child and outer with wrong DMA cart address",
      "{\"cart_address\":\"1048576\",\"dram_address\":\"0\",\"length\":\"4096\",\"name\":\"stage2-dma\",\"pc\":\"ffffffffa4000080\",\"tick\":\"4\"}",
      "{\"cart_address\":\"1048577\",\"dram_address\":\"0\",\"length\":\"4096\",\"name\":\"stage2-dma\",\"pc\":\"ffffffffa4000080\",\"tick\":\"4\"}");
  REJECT_BOOT_STAGE_CHANGE(
      "rejects matching child and outer with wrong DMA DRAM address",
      "{\"cart_address\":\"1048576\",\"dram_address\":\"0\",\"length\":\"4096\",\"name\":\"stage2-dma\",\"pc\":\"ffffffffa4000080\",\"tick\":\"4\"}",
      "{\"cart_address\":\"1048576\",\"dram_address\":\"1\",\"length\":\"4096\",\"name\":\"stage2-dma\",\"pc\":\"ffffffffa4000080\",\"tick\":\"4\"}");
  REJECT_BOOT_STAGE_CHANGE(
      "rejects matching child and outer with wrong DMA length",
      "{\"cart_address\":\"1048576\",\"dram_address\":\"0\",\"length\":\"4096\",\"name\":\"stage2-dma\",\"pc\":\"ffffffffa4000080\",\"tick\":\"4\"}",
      "{\"cart_address\":\"1048576\",\"dram_address\":\"0\",\"length\":\"4097\",\"name\":\"stage2-dma\",\"pc\":\"ffffffffa4000080\",\"tick\":\"4\"}");
  REJECT_BOOT_STAGE_CHANGE(
      "rejects matching child and outer with wrong stage2-entry PC",
      "{\"name\":\"stage2-entry\",\"pc\":\"ffffffffa4000100\",\"tick\":\"8\"}",
      "{\"name\":\"stage2-entry\",\"pc\":\"ffffffffa4000101\",\"tick\":\"8\"}");
  REJECT_BOOT_STAGE_CHANGE(
      "rejects matching child and outer with wrong embedded-ELF PC",
      "{\"elf_sha256\":\"" DIGEST_C "\",\"name\":\"embedded-elf-load\",\"pc\":\"ffffffffa4000200\",\"tick\":\"20\"}",
      "{\"elf_sha256\":\"" DIGEST_C "\",\"name\":\"embedded-elf-load\",\"pc\":\"ffffffffa4000201\",\"tick\":\"20\"}");
  REJECT_BOOT_STAGE_CHANGE(
      "rejects matching child and outer with wrong embedded-ELF digest",
      "{\"elf_sha256\":\"" DIGEST_C "\",\"name\":\"embedded-elf-load\",\"pc\":\"ffffffffa4000200\",\"tick\":\"20\"}",
      "{\"elf_sha256\":\"" DIGEST_D "\",\"name\":\"embedded-elf-load\",\"pc\":\"ffffffffa4000200\",\"tick\":\"20\"}");
  REJECT_BOOT_STAGE_CHANGE(
      "rejects matching child and outer with wrong stage3-entry PC",
      "{\"name\":\"stage3-entry\",\"pc\":\"ffffffffa4000300\",\"tick\":\"30\"}",
      "{\"name\":\"stage3-entry\",\"pc\":\"ffffffffa4000301\",\"tick\":\"30\"}");
  REJECT_BOOT_STAGE_CHANGE(
      "rejects matching child and outer with wrong ELF-entry PC",
      "{\"name\":\"elf-entry\",\"pc\":\"ffffffff80000400\",\"tick\":\"40\"}",
      "{\"name\":\"elf-entry\",\"pc\":\"ffffffff80000401\",\"tick\":\"40\"}");
  REJECT_REPLACEMENT("rejects a wrapped u64 counter", "\"guest_ticks\":\"53\"",
                     "\"guest_ticks\":\"18446744073709551616\"");
  REJECT_REPLACEMENT("rejects a noncanonical u64 counter",
                     "\"guest_ticks\":\"53\"", "\"guest_ticks\":\"053\"");
  REJECT_REPLACEMENT("rejects a mismatched guest bound",
                     "\"guest_ticks\":\"600000\"",
                     "\"guest_ticks\":\"599999\"");
  REJECT_REPLACEMENT("rejects a bad completion PC",
                     "\"pc\":\"ffffffff80001234\"",
                     "\"pc\":\"ffffffff80001235\"");
  REJECT_REPLACEMENT("rejects a bad completion opcode",
                     "\"opcode\":\"000d000d\"",
                     "\"opcode\":\"000d000c\"");
  REJECT_REPLACEMENT("rejects a bad BREAK code", "\"break_code\":\"13\"",
                     "\"break_code\":\"12\"");
  REJECT_REPLACEMENT("rejects missing expected transcript bytes",
                     "\"log_bytes\":\"23\"", "\"log_bytes\":\"0\"");
  REJECT_REPLACEMENT("rejects mismatched transcript digest", LOG_SHA, DIGEST_C);
  REJECT_REPLACEMENT("rejects trace loss on a proposed pass",
                     "\"trace_lost\":false", "\"trace_lost\":true");
  REJECT_REPLACEMENT("rejects output overflow status paired with pass",
                     "\"status\":\"ok\"", "\"status\":\"output-overflow\"");
  REJECT_REPLACEMENT("rejects host timeout contradicting a pass",
                     "\"status\":\"ok\"", "\"status\":\"wall-timeout\"");
  REJECT_REPLACEMENT("rejects report-valid contradiction",
                     "\"report_valid\":true", "\"report_valid\":false");
  REJECT_REPLACEMENT("rejects a nonzero child exit on pass",
                     "\"child_exit\":\"0\"", "\"child_exit\":\"7\"");
  REJECT_REPLACEMENT("rejects a child signal on pass",
                     "\"child_exit\":\"0\",\"child_signal\":null",
                     "\"child_exit\":null,\"child_signal\":\"11\"");
  REJECT_REPLACEMENT("rejects an oversized counter", "\"retired\":\"40\"",
                     "\"retired\":\"18446744073709551616\"");
  {
    bool made = replace_once(positive_literal, sizeof positive_literal - 1u,
                             PASS_PROGRESS, "null", changed, sizeof changed,
                             &changed_length);
    check("rejects a pass with unobservable progress",
          made && !read_expected_log(changed, changed_length, &expected, &report));
  }
  {
    static const char first_stage[] =
        "{\"name\":\"prepared-ipl3-entry\",\"pc\":\"ffffffffa4000040\",\"tick\":\"0\"},";
    bool made = replace_once(positive_literal, sizeof positive_literal - 1u,
                             first_stage, "", changed, sizeof changed,
                             &changed_length);
    check("rejects a pass missing a required stage",
          made && !read_expected_log(changed, changed_length, &expected, &report));
  }
  {
    bool made = replace_once(positive_literal, sizeof positive_literal - 1u,
                             PASS_COMPLETION, "null", changed,
                             sizeof changed, &changed_length);
    check("rejects an absent completion record",
          made && !read_expected_log(changed, changed_length, &expected, &report));
  }

  check("rejects truncated outer JSON",
        !read_expected_log(positive_literal, sizeof positive_literal - 2u,
                           &expected, &report));
  {
    uint8_t oversized[T64_REAL_RUN_V1_MAX_BYTES + 1u];
    memset(oversized, ' ', sizeof oversized);
    memcpy(oversized, positive_literal, sizeof positive_literal - 1u);
    check("rejects overlong report before parsing",
          !t64_real_run_v1_read(oversized, sizeof oversized, &expected,
                                 (const uint8_t *)child_literal,
                                 sizeof child_literal - 1u,
                                 expected.expected_log,
                                 expected.expected_log_bytes, &report));
  }
  check("rejects wrong expected transcript digest",
        (expected.expected_log_sha256[0] = '0',
         !read_expected_log(positive_literal, sizeof positive_literal - 1u,
                            &expected, &report)));
  expected_init(&expected);

  {
    static const char *const nonpasses[] = {
        "guest-timeout", "wrong-transcript-fail", "lost-trace-fail",
        "child-exit", "child-signal", "output-overflow", "wall-timeout",
        "prelaunch-refusal", "invalid-report", "io-error"};
    for (i = 0u; i < sizeof nonpasses / sizeof nonpasses[0]; i++) {
      char child_output[T64_REAL_RUN_V1_MAX_BYTES];
      size_t child_output_length = 0u;
      const uint8_t *capture = NULL;
      size_t capture_length = 0u;
      bool encoded = make_valid_nonpass(nonpasses[i], &expected, &report,
                                        &capture, &capture_length,
                                        child_output, sizeof child_output,
                                        &child_output_length,
                                        output, sizeof output, &output_length);
      bool accepted = encoded && t64_real_run_v1_read(
                                     (const uint8_t *)output, output_length,
                                     &expected,
                                     child_output_length > 0u
                                         ? (const uint8_t *)child_output
                                         : NULL,
                                     child_output_length,
                                     capture, capture_length, &report);
      char label[96];
      (void)snprintf(label, sizeof label, "accepts consistent %s nonpass",
                     nonpasses[i]);
      check(label, accepted && report.verdict != T64_REAL_RUN_V1_VERDICT_PASS);
    }
  }

  {
    t64_real_run_v1_expected local = expected;
    t64_real_run_v1_report local_report;
    t64_real_run_v1_child local_child;
    char local_child_bytes[T64_REAL_RUN_V1_MAX_BYTES];
    size_t local_child_length = 0u;
    local.qualifying = false;
    local.allow_shorter_nonqualifying_bound = true;
    local.guest_bound = 500u;
    if (read_expected_log(positive_literal, sizeof positive_literal - 1u,
                          &expected, &local_report) &&
        t64_real_run_v1_read_child((const uint8_t *)child_literal,
                                    sizeof child_literal - 1u, &expected,
                                    &local_child)) {
      local_report.qualifying = false;
      local_report.guest_bound = 500u;
      local_child.guest_bound = 500u;
      if (!t64_real_run_v1_write_child(&local_child, &local,
                                        local_child_bytes,
                                        sizeof local_child_bytes,
                                        &local_child_length)) {
        check("shorter nonqualifying child fixture encodes", false);
        return 1;
      }
      check("shorter nonqualifying control cannot pass",
            !t64_real_run_v1_write(&local_report, &local,
                                    (const uint8_t *)local_child_bytes,
                                    local_child_length,
                                    local.expected_log,
                                    local.expected_log_bytes, output,
                                    sizeof output, &output_length));
      local_report.verdict = T64_REAL_RUN_V1_VERDICT_FAIL;
      check("allows explicit shorter nonqualifying control as nonpass",
            t64_real_run_v1_write(&local_report, &local,
                                  (const uint8_t *)local_child_bytes,
                                  local_child_length, local.expected_log,
                                  local.expected_log_bytes, output, sizeof output,
                                  &output_length) &&
                t64_real_run_v1_read((const uint8_t *)output, output_length,
                                      &local,
                                      (const uint8_t *)local_child_bytes,
                                      local_child_length, local.expected_log,
                                      local.expected_log_bytes, &local_report) &&
                local_report.verdict == T64_REAL_RUN_V1_VERDICT_FAIL);
    } else {
      check("shorter nonqualifying control cannot pass", false);
      check("allows explicit shorter nonqualifying control as nonpass", false);
    }
  }

  {
    t64_real_run_v1_expected diagnostic;
    t64_real_run_v1_report diagnostic_report;
    char longer[24];
    char child_buffer[T64_REAL_RUN_V1_MAX_BYTES];
    char step_buffer[T64_REAL_RUN_V1_MAX_BYTES];
    char qual_buffer[T64_REAL_RUN_V1_MAX_BYTES];
    char outer_buffer[T64_REAL_RUN_V1_MAX_BYTES];
    char pass_buffer[T64_REAL_RUN_V1_MAX_BYTES];
    size_t child_length = 0u;
    size_t step_length = 0u;
    size_t qual_length = 0u;
    size_t outer_length = 0u;
    size_t pass_length = 0u;
    const uint64_t longer_bound =
        T64_REAL_RUN_V1_GUEST_TICKS + UINT64_C(10000);
    bool built;
    expected_init(&diagnostic);
    diagnostic.qualifying = false;
    diagnostic.allow_longer_nonqualifying_bound = true;
    diagnostic.guest_bound = longer_bound;
    (void)snprintf(longer, sizeof longer, "\"%llu\"",
                   (unsigned long long)longer_bound);
    check("longer diagnostic bound is strictly above the qualifying pin",
          longer_bound > T64_REAL_RUN_V1_GUEST_TICKS &&
              longer_bound <= T64_REAL_RUN_V1_GUEST_TICKS_LONG_CAP);
    built = replace_once(child_literal, sizeof child_literal - 1u, "\"600000\"",
                         longer, child_buffer, sizeof child_buffer,
                         &child_length) &&
            replace_once(positive_literal, sizeof positive_literal - 1u,
                         "\"600000\"", longer, step_buffer, sizeof step_buffer,
                         &step_length) &&
            replace_once(step_buffer, step_length, "\"qualifying\":true",
                         "\"qualifying\":false", qual_buffer,
                         sizeof qual_buffer, &qual_length) &&
            replace_once(qual_buffer, qual_length, "\"verdict\":\"pass\"",
                         "\"verdict\":\"fail\"", outer_buffer,
                         sizeof outer_buffer, &outer_length);
    check("accepts a longer nonqualifying diagnostic as a valid nonpass",
          built &&
              t64_real_run_v1_read((const uint8_t *)outer_buffer, outer_length,
                                   &diagnostic, (const uint8_t *)child_buffer,
                                   child_length, diagnostic.expected_log,
                                   diagnostic.expected_log_bytes,
                                   &diagnostic_report) &&
              diagnostic_report.verdict == T64_REAL_RUN_V1_VERDICT_FAIL);
    check("rejects a pass verdict on a nonqualifying diagnostic",
          built &&
              replace_once(outer_buffer, outer_length, "\"verdict\":\"fail\"",
                           "\"verdict\":\"pass\"", pass_buffer,
                           sizeof pass_buffer, &pass_length) &&
              !t64_real_run_v1_read((const uint8_t *)pass_buffer, pass_length,
                                    &diagnostic, (const uint8_t *)child_buffer,
                                    child_length, diagnostic.expected_log,
                                    diagnostic.expected_log_bytes,
                                    &diagnostic_report));
  }

  {
    t64_real_run_v1_expected qualifying;
    expected_init(&qualifying);
    qualifying.allow_longer_nonqualifying_bound = true;
    check("rejects a qualifying expected with the longer flag",
          !read_expected_log(positive_literal, sizeof positive_literal - 1u,
                             &qualifying, &report));
    expected_init(&qualifying);
    qualifying.guest_bound = T64_REAL_RUN_V1_GUEST_TICKS + UINT64_C(10000);
    check("rejects a qualifying expected with a longer bound",
          !read_expected_log(positive_literal, sizeof positive_literal - 1u,
                             &qualifying, &report));
  }

  {
    t64_real_run_v1_expected longform;
    t64_real_run_v1_report longform_report;
    char child_buffer[T64_REAL_RUN_V1_MAX_BYTES];
    char outer_buffer[T64_REAL_RUN_V1_MAX_BYTES];
    size_t child_length = 0u;
    size_t outer_length = 0u;
    bool built;
    check("long-form bound constant is 3,125,000 ticks",
          T64_REAL_RUN_V1_GUEST_TICKS_LONGFORM == UINT64_C(3125000) &&
              T64_REAL_RUN_V1_GUEST_TICKS_LONGFORM >
                  T64_REAL_RUN_V1_GUEST_TICKS &&
              T64_REAL_RUN_V1_GUEST_TICKS_LONGFORM <=
                  T64_REAL_RUN_V1_GUEST_TICKS_LONG_CAP);
    built = replace_once(child_literal, sizeof child_literal - 1u, "\"600000\"",
                         "\"3125000\"", child_buffer, sizeof child_buffer,
                         &child_length) &&
            replace_once(positive_literal, sizeof positive_literal - 1u,
                         "\"600000\"", "\"3125000\"", outer_buffer,
                         sizeof outer_buffer, &outer_length);
    expected_init(&longform);
    longform.guest_bound = T64_REAL_RUN_V1_GUEST_TICKS_LONGFORM;
    check("accepts a long-form qualifying pass at 3,125,000 ticks",
          built &&
              t64_real_run_v1_read((const uint8_t *)outer_buffer, outer_length,
                                   &longform, (const uint8_t *)child_buffer,
                                   child_length, longform.expected_log,
                                   longform.expected_log_bytes,
                                   &longform_report) &&
              longform_report.verdict == T64_REAL_RUN_V1_VERDICT_PASS);
    check("rejects a 3,125,000 pass without completion",
          built &&
              replace_once(outer_buffer, outer_length, PASS_COMPLETION, "null",
                           changed, sizeof changed, &changed_length) &&
              !t64_real_run_v1_read((const uint8_t *)changed, changed_length,
                                    &longform, (const uint8_t *)child_buffer,
                                    child_length, longform.expected_log,
                                    longform.expected_log_bytes,
                                    &longform_report));
    expected_init(&longform);
    longform.guest_bound = T64_REAL_RUN_V1_GUEST_TICKS_LONGFORM;
    longform.allow_longer_nonqualifying_bound = true;
    check("rejects a long-form qualifying expected with the longer flag",
          built &&
              !t64_real_run_v1_read((const uint8_t *)outer_buffer, outer_length,
                                    &longform, (const uint8_t *)child_buffer,
                                    child_length, longform.expected_log,
                                    longform.expected_log_bytes,
                                    &longform_report));
    expected_init(&longform);
    longform.guest_bound = T64_REAL_RUN_V1_GUEST_TICKS_LONGFORM;
    longform.allow_shorter_nonqualifying_bound = true;
    check("rejects a long-form qualifying expected with the shorter flag",
          built &&
              !t64_real_run_v1_read((const uint8_t *)outer_buffer, outer_length,
                                    &longform, (const uint8_t *)child_buffer,
                                    child_length, longform.expected_log,
                                    longform.expected_log_bytes,
                                    &longform_report));
  }

  {
    t64_real_run_v1_expected diagnostic;
    expected_init(&diagnostic);
    diagnostic.qualifying = false;
    diagnostic.allow_longer_nonqualifying_bound = true;
    diagnostic.guest_bound = T64_REAL_RUN_V1_GUEST_TICKS_LONG_CAP + 1u;
    check("rejects a diagnostic bound above the long cap",
          !read_expected_log(positive_literal, sizeof positive_literal - 1u,
                             &diagnostic, &report));
    expected_init(&diagnostic);
    diagnostic.qualifying = false;
    diagnostic.guest_bound = T64_REAL_RUN_V1_GUEST_TICKS + UINT64_C(10000);
    check("rejects a longer nonqualifying bound without the flag",
          !read_expected_log(positive_literal, sizeof positive_literal - 1u,
                             &diagnostic, &report));
    check("diagnostic bounds derive from the pinned constants",
          T64_REAL_RUN_V1_GUEST_TICKS_LONG_CAP == UINT64_C(4000000) &&
              T64_REAL_RUN_V1_GUEST_TICKS + UINT64_C(10000) <=
                  T64_REAL_RUN_V1_GUEST_TICKS_LONG_CAP);
  }

  printf("1..%u\n", test_number);
  return failure_count == 0u ? 0 : 1;
}
