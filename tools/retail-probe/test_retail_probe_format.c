/*
 * Component test for the probe's shared decode, exit classification and
 * compact JSON formatter (Phase 22 plan 22-04, Task 3). It feeds synthetic
 * CPU_ENTRY/CPU_RETIREMENT records only: no production CIC table entry and no
 * production test hook is added.
 */

#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "t64_retail_boot_pins.h"
#include "t64_retail_probe_common.h"
#include "t64_test.h"
#include "tendies64/t64_machine.h"

#define CASE_ENTRY_PC UINT32_C(0xa4000040)
#define CASE_FIRST_OPCODE UINT32_C(0x24080001)
#define CASE_FIRST_TICK UINT64_C(1)

static void make_entry(t64_trace_record *record, uint32_t pc) {
  (void)memset(record, 0, sizeof *record);
  record->tick = 0u;
  record->device = T64_TRACE_DEVICE_MACHINE;
  record->kind = T64_TRACE_KIND_CPU_ENTRY;
  record->value = (uint64_t)pc;
}

static void make_retirement(t64_trace_record *record, uint64_t tick,
                            uint32_t pc, uint32_t opcode) {
  (void)memset(record, 0, sizeof *record);
  record->tick = tick;
  record->device = T64_TRACE_DEVICE_MACHINE;
  record->kind = T64_TRACE_KIND_CPU_RETIREMENT;
  record->value = ((uint64_t)pc << 32u) | (uint64_t)opcode;
}

static void make_unsupported(t64_trace_record *record, uint64_t tick,
                             uint32_t pc, uint32_t opcode) {
  (void)memset(record, 0, sizeof *record);
  record->tick = tick;
  record->device = T64_TRACE_DEVICE_MACHINE;
  record->kind = T64_TRACE_KIND_CPU_UNSUPPORTED;
  record->value = ((uint64_t)pc << 32u) | (uint64_t)opcode;
}

static void case_retirement(void) {
  t64_trace_record records[2];
  t64_retail_run_outcome run;
  char line[512];
  static const char expected[] =
      "{\"profile\":\"ntsc-cart-4m-retail-local-v1\",\"admission\":\"ok\","
      "\"cic\":\"6102\",\"region\":\"US\",\"reason\":\"none\","
      "\"entry_pc\":2751463488,\"first_pc\":2751463488,"
      "\"first_opcode\":604504065,\"first_tick\":1,"
      "\"retired\":true,\"stalled\":false,\"stop\":\"instruction\","
      "\"guest_bound\":1000000}";

  make_entry(&records[0], CASE_ENTRY_PC);
  make_retirement(&records[1], CASE_FIRST_TICK, CASE_ENTRY_PC,
                  CASE_FIRST_OPCODE);
  T64_CHECK(t64_retail_decode_run(records, 2u, T64_RETAIL_STOP_INSTRUCTION,
                                  0u, &run));
  T64_CHECK(run.retired);
  T64_CHECK(!run.stalled);
  T64_CHECK(run.entry_present);
  T64_CHECK(run.first_present);
  T64_CHECK_INT(run.entry_pc, 2751463488u);
  T64_CHECK_INT(run.first_pc, 2751463488u);
  T64_CHECK_INT(run.first_opcode, 604504065u);
  T64_CHECK_INT(run.first_tick, 1u);
  T64_CHECK_STR(run.stop, "instruction");
  T64_CHECK_INT(t64_retail_exit_code(&run), 0);

  T64_CHECK_INT(t64_retail_format_json(line, sizeof line, T64_RETAIL_PROFILE_ID,
                                       "ok", "6102", "US", "none", &run,
                                       T64_RETAIL_GUEST_TICK_BOUND),
                (int)strlen(expected));
  T64_CHECK_STR(line, expected);
}

static void case_no_retirement(void) {
  t64_trace_record records[2];
  t64_retail_run_outcome run;
  char line[512];
  static const char expected[] =
      "{\"profile\":\"ntsc-cart-4m-retail-local-v1\",\"admission\":\"ok\","
      "\"cic\":\"6102\",\"region\":\"US\",\"reason\":\"none\","
      "\"entry_pc\":2751463488,\"first_pc\":null,"
      "\"first_opcode\":null,\"first_tick\":null,"
      "\"retired\":false,\"stalled\":true,\"stop\":\"cpu_unsupported\","
      "\"guest_bound\":1000000}";

  make_entry(&records[0], CASE_ENTRY_PC);
  make_unsupported(&records[1], UINT64_C(8), CASE_ENTRY_PC,
                   CASE_FIRST_OPCODE);
  T64_CHECK(t64_retail_decode_run(records, 2u, T64_RETAIL_STOP_CPU_UNSUPPORTED,
                                  0u, &run));
  T64_CHECK(!run.retired);
  T64_CHECK(run.stalled);
  T64_CHECK(!run.first_present);
  T64_CHECK_INT(run.entry_pc, 2751463488u);
  T64_CHECK_STR(run.stop, "cpu_unsupported");
  T64_CHECK_INT(t64_retail_exit_code(&run), 1);

  T64_CHECK_INT(t64_retail_format_json(line, sizeof line, T64_RETAIL_PROFILE_ID,
                                       "ok", "6102", "US", "none", &run,
                                       T64_RETAIL_GUEST_TICK_BOUND),
                (int)strlen(expected));
  T64_CHECK_STR(line, expected);
}

static void case_lost_records(void) {
  t64_trace_record records[2];
  t64_retail_run_outcome run;

  make_entry(&records[0], CASE_ENTRY_PC);
  make_unsupported(&records[1], UINT64_C(8), CASE_ENTRY_PC,
                   CASE_FIRST_OPCODE);
  T64_CHECK(t64_retail_decode_run(records, 2u, T64_RETAIL_STOP_CPU_UNSUPPORTED,
                                  1u, &run));
  T64_CHECK(!run.retired);
  T64_CHECK(run.stalled);
  T64_CHECK(!run.first_present);
  T64_CHECK_STR(run.stop, "lost");
  T64_CHECK_INT(t64_retail_exit_code(&run), 1);
}

/* Count non-overlapping occurrences of needle in haystack. */
static size_t count_occurrences(const char *haystack, const char *needle) {
  size_t count = 0u;
  size_t needle_length = strlen(needle);
  const char *cursor = haystack;

  while ((cursor = strstr(cursor, needle)) != NULL) {
    count++;
    cursor += needle_length;
  }
  return count;
}

/* Every line carries exactly one fixed-position "reason" member drawn from the
 * probe's stable label set (none/order/length/region/cic/oversize). Synthetic
 * trace records only: no production-table image is involved. */
static void case_reason_labels(void) {
  static const char *const labels[] = {"none",  "order", "length",
                                       "region", "cic",  "oversize"};
  t64_trace_record records[1];
  t64_retail_run_outcome run;
  char line[512];
  char expected[512];
  size_t index;

  make_entry(&records[0], CASE_ENTRY_PC);
  T64_CHECK(t64_retail_decode_run(records, 1u, T64_RETAIL_STOP_NONE, 0u, &run));
  for (index = 0u; index < sizeof labels / sizeof labels[0]; index++) {
    const char *label = labels[index];
    int written = snprintf(
        expected, sizeof expected,
        "{\"profile\":\"ntsc-cart-4m-retail-local-v1\","
        "\"admission\":\"invalid_rom\",\"cic\":null,\"region\":null,"
        "\"reason\":\"%s\",\"entry_pc\":2751463488,\"first_pc\":null,"
        "\"first_opcode\":null,\"first_tick\":null,\"retired\":false,"
        "\"stalled\":false,\"stop\":null,\"guest_bound\":1000000}",
        label);
    T64_CHECK(written > 0);
    T64_CHECK((size_t)written < sizeof expected);
    T64_CHECK_INT(t64_retail_format_json(line, sizeof line,
                                         T64_RETAIL_PROFILE_ID, "invalid_rom",
                                         NULL, NULL, label, &run,
                                         T64_RETAIL_GUEST_TICK_BOUND),
                  written);
    T64_CHECK_STR(line, expected);
    T64_CHECK_INT(count_occurrences(line, "\"reason\":"), 1u);
  }
}

int main(void) {
  case_retirement();
  case_no_retirement();
  case_lost_records();
  case_reason_labels();
  return T64_TEST_FINISH("unit.tool.retail-probe-format");
}
