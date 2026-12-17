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
#include "t64_internal.h"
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

static void make_bus_refusal(t64_trace_record *record, uint64_t tick,
                             uint32_t address, uint32_t region, uint32_t width,
                             uint32_t status) {
  (void)memset(record, 0, sizeof *record);
  record->tick = tick;
  record->device = T64_TRACE_DEVICE_BUS;
  record->kind = T64_TRACE_KIND_BUS_DEVICE_REFUSED;
  record->value = ((uint64_t)address << 32u) |
                  ((uint64_t)region << 24u) | ((uint64_t)width << 8u) |
                  (uint64_t)status;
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

static void case_milestone_boot_retirement(void) {
  t64_trace_record records[2];
  t64_retail_milestone milestone;
  char line[2048];
  static const char expected[] =
      "{\"mode\":\"milestone\","
      "\"profile\":\"ntsc-cart-4m-retail-local-v1\",\"admission\":\"ok\","
      "\"cic\":\"6102\",\"region\":\"US\",\"reason\":\"none\","
      "\"milestone\":\"ipl3_complete\",\"ipl3_complete\":true,"
      "\"boot_tick\":1234,"
      "\"boot_pc\":2147484672,\"seed_s6\":63,\"seed_s7\":1,"
      "\"entry_pc\":2751463488,\"boot_entry\":2147484672,"
      "\"retired\":true,\"retirement_count\":1,"
      "\"last_pcs\":[2147484672],\"frames\":0,\"first_frame_tick\":null,\"first_frame_width\":null,"
      "\"first_frame_height\":null,\"first_frame_stride\":null,"
      "\"first_frame_format\":null,\"first_frame_encoding\":null,"
      "\"first_frame_sequence\":null,\"last_frame_tick\":null,\"last_frame_width\":null,\"last_frame_height\":null,\"last_frame_stride\":null,\"last_frame_format\":null,\"last_frame_sequence\":null,\"audio_partial\":false,\"unsupported_pc\":null,\"unsupported_opcode\":null,\"exception_epc\":null,\"exception_cause\":null,\"exception_exccode\":null,\"exception_badvaddr\":null,\"exception_status\":null,\"stop_pc\":null,\"stop_opcode\":null,\"rdp_refusal_reason\":null,\"rdp_last_opcode_field\":null,\"stop\":\"bound\","
      "\"last_refusal_address\":null,\"last_refusal_width\":null,"
      "\"last_refusal_region\":null,\"last_refusal_status\":null,"
      "\"guest_bound\":20000000}";

  make_entry(&records[0], CASE_ENTRY_PC);
  make_retirement(&records[1], UINT64_C(1234), UINT32_C(0x80000400),
                  CASE_FIRST_OPCODE);
  t64_retail_milestone_init(&milestone);
  milestone.boot_entry_known = true;
  milestone.boot_entry = UINT32_C(0x80000400);
  t64_retail_milestone_observe(&milestone, &records[0]);
  t64_retail_milestone_observe(&milestone, &records[1]);
  milestone.seed_present = true;
  milestone.seed_s6 = UINT32_C(0x3f);
  milestone.seed_s7 = UINT32_C(1);
  milestone.stop = T64_RETAIL_MILESTONE_STOP_BOUND;
  t64_retail_milestone_finalize(&milestone);
  T64_CHECK(milestone.boot_present);
  T64_CHECK(t64_retail_milestone_complete(&milestone));
  T64_CHECK_STR(t64_retail_milestone_label(&milestone), "ipl3_complete");
  T64_CHECK_INT(milestone.boot_tick, 1234u);
  T64_CHECK_INT(t64_retail_milestone_format_json(
                    line, sizeof line, T64_RETAIL_PROFILE_ID, "ok", "6102",
                    "US", "none", &milestone,
                    T64_RETAIL_MILESTONE_TICK_BOUND),
                (int)strlen(expected));
  T64_CHECK_STR(line, expected);
}

static void make_video_info(t64_video_packet_info *info, uint64_t tick,
                            uint32_t width, uint32_t height, uint64_t sequence) {
  *info = (t64_video_packet_info)T64_VIDEO_PACKET_INFO_INIT;
  info->width = width;
  info->height = height;
  info->stride_bytes = width * UINT32_C(4);
  info->source_format = T64_VIDEO_SOURCE_RGBA5551;
  info->output_encoding = T64_VIDEO_ENCODING_RGBA8;
  info->start_tick = tick;
  info->sequence = sequence;
}

/* One drained frame after completion is the first_frame milestone; the frame
 * members carry metadata only and no pixel byte. */
static void case_milestone_first_frame(void) {
  t64_trace_record records[2];
  t64_retail_milestone milestone;
  t64_video_packet_info info = T64_VIDEO_PACKET_INFO_INIT;
  char line[2048];
  static const char expected[] =
      "{\"mode\":\"milestone\","
      "\"profile\":\"ntsc-cart-4m-retail-local-v1\",\"admission\":\"ok\","
      "\"cic\":\"6102\",\"region\":\"US\",\"reason\":\"none\","
      "\"milestone\":\"first_frame\",\"ipl3_complete\":true,"
      "\"boot_tick\":100,\"boot_pc\":2147484672,\"seed_s6\":63,\"seed_s7\":1,"
      "\"entry_pc\":2751463488,\"boot_entry\":2147484672,\"retired\":true,\"retirement_count\":1,"
      "\"last_pcs\":[2147484672],\"frames\":1,\"first_frame_tick\":200,"
      "\"first_frame_width\":320,\"first_frame_height\":240,"
      "\"first_frame_stride\":1280,\"first_frame_format\":2,"
      "\"first_frame_encoding\":1,\"first_frame_sequence\":0,\"last_frame_tick\":200,\"last_frame_width\":320,\"last_frame_height\":240,\"last_frame_stride\":1280,\"last_frame_format\":2,\"last_frame_sequence\":0,\"audio_partial\":false,"
      "\"unsupported_pc\":null,\"unsupported_opcode\":null,\"exception_epc\":null,\"exception_cause\":null,\"exception_exccode\":null,\"exception_badvaddr\":null,\"exception_status\":null,\"stop_pc\":null,\"stop_opcode\":null,\"rdp_refusal_reason\":null,\"rdp_last_opcode_field\":null,\"stop\":\"bound\",\"last_refusal_address\":null,"
      "\"last_refusal_width\":null,\"last_refusal_region\":null,"
      "\"last_refusal_status\":null,\"guest_bound\":20000000}";

  make_entry(&records[0], CASE_ENTRY_PC);
  make_retirement(&records[1], UINT64_C(100), UINT32_C(0x80000400),
                  CASE_FIRST_OPCODE);
  make_video_info(&info, UINT64_C(200), 320u, 240u, UINT64_C(0));
  t64_retail_milestone_init(&milestone);
  milestone.boot_entry_known = true;
  milestone.boot_entry = UINT32_C(0x80000400);
  t64_retail_milestone_observe(&milestone, &records[0]);
  t64_retail_milestone_observe(&milestone, &records[1]);
  t64_retail_milestone_observe_frame(&milestone, &info);
  milestone.seed_present = true;
  milestone.seed_s6 = UINT32_C(0x3f);
  milestone.seed_s7 = UINT32_C(1);
  milestone.stop = T64_RETAIL_MILESTONE_STOP_BOUND;
  t64_retail_milestone_finalize(&milestone);
  T64_CHECK_INT(milestone.frames, 1u);
  T64_CHECK(milestone.first_frame_present);
  T64_CHECK_INT(milestone.first_frame_tick, 200u);
  T64_CHECK_STR(t64_retail_milestone_label(&milestone), "first_frame");
  T64_CHECK_INT(t64_retail_milestone_format_json(
                    line, sizeof line, T64_RETAIL_PROFILE_ID, "ok", "6102",
                    "US", "none", &milestone,
                    T64_RETAIL_MILESTONE_TICK_BOUND),
                (int)strlen(expected));
  T64_CHECK_STR(line, expected);
}

/* A multi-frame sequence keeps the first packet's metadata and counts every
 * drained packet. */
static void case_milestone_frame_sequence(void) {
  t64_retail_milestone milestone;
  t64_video_packet_info first = T64_VIDEO_PACKET_INFO_INIT;
  t64_video_packet_info second = T64_VIDEO_PACKET_INFO_INIT;
  char line[2048];
  static const char head[] =
      "{\"mode\":\"milestone\","
      "\"profile\":\"ntsc-cart-4m-retail-local-v1\",\"admission\":\"ok\","
      "\"cic\":\"6102\",\"region\":\"US\",\"reason\":\"none\","
      "\"milestone\":\"first_frame\",\"ipl3_complete\":true,"
      "\"boot_tick\":100,\"boot_pc\":2147484672,\"seed_s6\":null,\"seed_s7\":null,"
      "\"entry_pc\":null,\"boot_entry\":2147484672,\"retired\":true,\"retirement_count\":1,"
      "\"last_pcs\":[2147484672],\"frames\":2,\"first_frame_tick\":200,"
      "\"first_frame_width\":320,\"first_frame_height\":240,"
      "\"first_frame_stride\":1280,\"first_frame_format\":2,"
      "\"first_frame_encoding\":1,\"first_frame_sequence\":0,\"last_frame_tick\":300,\"last_frame_width\":640,\"last_frame_height\":480,\"last_frame_stride\":2560,\"last_frame_format\":2,\"last_frame_sequence\":1,\"audio_partial\":false,"
      "\"unsupported_pc\":null,\"unsupported_opcode\":null,\"exception_epc\":null,\"exception_cause\":null,\"exception_exccode\":null,\"exception_badvaddr\":null,\"exception_status\":null,\"stop_pc\":null,\"stop_opcode\":null,\"rdp_refusal_reason\":null,\"rdp_last_opcode_field\":null,\"stop\":\"bound\",\"last_refusal_address\":null,"
      "\"last_refusal_width\":null,\"last_refusal_region\":null,"
      "\"last_refusal_status\":null,\"guest_bound\":20000000}";
  t64_trace_record retirement;
  size_t index;

  make_retirement(&retirement, UINT64_C(100), UINT32_C(0x80000400),
                  CASE_FIRST_OPCODE);
  make_video_info(&first, UINT64_C(200), 320u, 240u, UINT64_C(0));
  make_video_info(&second, UINT64_C(300), 640u, 480u, UINT64_C(1));
  t64_retail_milestone_init(&milestone);
  milestone.boot_entry_known = true;
  milestone.boot_entry = UINT32_C(0x80000400);
  t64_retail_milestone_observe(&milestone, &retirement);
  t64_retail_milestone_observe_frame(&milestone, &first);
  t64_retail_milestone_observe_frame(&milestone, &second);
  milestone.stop = T64_RETAIL_MILESTONE_STOP_BOUND;
  T64_CHECK_INT(milestone.frames, 2u);
  T64_CHECK_INT(milestone.first_frame_width, 320u);
  T64_CHECK_INT(t64_retail_milestone_format_json(
                    line, sizeof line, T64_RETAIL_PROFILE_ID, "ok", "6102",
                    "US", "none", &milestone,
                    T64_RETAIL_MILESTONE_TICK_BOUND),
                (int)strlen(head));
  T64_CHECK_STR(line, head);
  index = count_occurrences(line, "\"first_frame_width\":");
  T64_CHECK_INT(index, 1u);
}

static void case_milestone_other_retirement(void) {
  t64_trace_record records[2];
  t64_retail_milestone milestone;
  char line[2048];
  static const char expected[] =
      "{\"mode\":\"milestone\","
      "\"profile\":\"ntsc-cart-4m-retail-local-v1\",\"admission\":\"ok\","
      "\"cic\":\"6102\",\"region\":\"US\",\"reason\":\"none\","
      "\"milestone\":\"stalled\",\"ipl3_complete\":false,"
      "\"boot_tick\":null,\"boot_pc\":null,"
      "\"seed_s6\":null,\"seed_s7\":null,"
      "\"entry_pc\":2751463488,\"boot_entry\":2147484672,\"retired\":true,\"retirement_count\":1,"
      "\"last_pcs\":[2751463488],\"frames\":0,\"first_frame_tick\":null,\"first_frame_width\":null,"
      "\"first_frame_height\":null,\"first_frame_stride\":null,"
      "\"first_frame_format\":null,\"first_frame_encoding\":null,"
      "\"first_frame_sequence\":null,\"last_frame_tick\":null,\"last_frame_width\":null,\"last_frame_height\":null,\"last_frame_stride\":null,\"last_frame_format\":null,\"last_frame_sequence\":null,\"audio_partial\":false,\"unsupported_pc\":null,\"unsupported_opcode\":null,\"exception_epc\":null,\"exception_cause\":null,\"exception_exccode\":null,\"exception_badvaddr\":null,\"exception_status\":null,\"stop_pc\":null,\"stop_opcode\":null,\"rdp_refusal_reason\":null,\"rdp_last_opcode_field\":null,\"stop\":\"bound\","
      "\"last_refusal_address\":null,\"last_refusal_width\":null,"
      "\"last_refusal_region\":null,\"last_refusal_status\":null,"
      "\"guest_bound\":4096}";

  make_entry(&records[0], CASE_ENTRY_PC);
  make_retirement(&records[1], UINT64_C(5), CASE_ENTRY_PC, CASE_FIRST_OPCODE);
  t64_retail_milestone_init(&milestone);
  milestone.boot_entry_known = true;
  milestone.boot_entry = UINT32_C(0x80000400);
  t64_retail_milestone_observe(&milestone, &records[0]);
  t64_retail_milestone_observe(&milestone, &records[1]);
  milestone.stop = T64_RETAIL_MILESTONE_STOP_BOUND;
  t64_retail_milestone_finalize(&milestone);
  T64_CHECK(!milestone.boot_present);
  T64_CHECK(!t64_retail_milestone_complete(&milestone));
  T64_CHECK_STR(t64_retail_milestone_label(&milestone), "stalled");
  T64_CHECK_INT(t64_retail_milestone_format_json(
                    line, sizeof line, T64_RETAIL_PROFILE_ID, "ok", "6102",
                    "US", "none", &milestone, UINT64_C(4096)),
                (int)strlen(expected));
  T64_CHECK_STR(line, expected);
}

/* The completion target is the image header's boot address, not a fixed pin. A
 * retirement at the header entry completes; a retirement at the old hardcoded
 * 0x80000400 does not when the header names 0x80246000. */
static void case_milestone_header_entry_target(void) {
  t64_trace_record records[2];
  t64_retail_milestone milestone;

  make_entry(&records[0], CASE_ENTRY_PC);
  make_retirement(&records[1], UINT64_C(7), UINT32_C(0x80246000),
                  CASE_FIRST_OPCODE);
  t64_retail_milestone_init(&milestone);
  milestone.boot_entry_known = true;
  milestone.boot_entry = UINT32_C(0x80246000);
  t64_retail_milestone_observe(&milestone, &records[0]);
  t64_retail_milestone_observe(&milestone, &records[1]);
  T64_CHECK(milestone.boot_present);
  T64_CHECK_INT(milestone.boot_pc, 0x80246000u);
  T64_CHECK(t64_retail_milestone_complete(&milestone));
  T64_CHECK_STR(t64_retail_milestone_label(&milestone), "ipl3_complete");

  make_retirement(&records[1], UINT64_C(8), UINT32_C(0x80000400),
                  CASE_FIRST_OPCODE);
  t64_retail_milestone_init(&milestone);
  milestone.boot_entry_known = true;
  milestone.boot_entry = UINT32_C(0x80246000);
  t64_retail_milestone_observe(&milestone, &records[0]);
  t64_retail_milestone_observe(&milestone, &records[1]);
  T64_CHECK(!milestone.boot_present);
  T64_CHECK(!t64_retail_milestone_complete(&milestone));
  T64_CHECK_STR(t64_retail_milestone_label(&milestone), "stalled");
}

static void case_milestone_different_seed_pair(void) {
  t64_retail_milestone milestone;
  char line[2048];
  static const char expected[] =
      "{\"mode\":\"milestone\","
      "\"profile\":\"ntsc-cart-4m-retail-local-v1\",\"admission\":\"ok\","
      "\"cic\":\"6102\",\"region\":\"US\",\"reason\":\"none\","
      "\"milestone\":\"stalled\",\"ipl3_complete\":false,"
      "\"boot_tick\":null,\"boot_pc\":null,"
      "\"seed_s6\":15,\"seed_s7\":2,\"entry_pc\":null,\"boot_entry\":null,\"retired\":false,"
      "\"retirement_count\":0,\"last_pcs\":[],\"frames\":0,\"first_frame_tick\":null,\"first_frame_width\":null,"
      "\"first_frame_height\":null,\"first_frame_stride\":null,"
      "\"first_frame_format\":null,\"first_frame_encoding\":null,"
      "\"first_frame_sequence\":null,\"last_frame_tick\":null,\"last_frame_width\":null,\"last_frame_height\":null,\"last_frame_stride\":null,\"last_frame_format\":null,\"last_frame_sequence\":null,\"audio_partial\":false,\"unsupported_pc\":null,\"unsupported_opcode\":null,\"exception_epc\":null,\"exception_cause\":null,\"exception_exccode\":null,\"exception_badvaddr\":null,\"exception_status\":null,\"stop_pc\":null,\"stop_opcode\":null,\"rdp_refusal_reason\":null,\"rdp_last_opcode_field\":null,\"stop\":\"bound\","
      "\"last_refusal_address\":null,\"last_refusal_width\":null,"
      "\"last_refusal_region\":null,\"last_refusal_status\":null,"
      "\"guest_bound\":4096}";

  t64_retail_milestone_init(&milestone);
  milestone.seed_present = true;
  milestone.seed_s6 = UINT32_C(0x0f);
  milestone.seed_s7 = UINT32_C(2);
  milestone.stop = T64_RETAIL_MILESTONE_STOP_BOUND;
  T64_CHECK_INT(t64_retail_milestone_format_json(
                    line, sizeof line, T64_RETAIL_PROFILE_ID, "ok", "6102",
                    "US", "none", &milestone, UINT64_C(4096)),
                (int)strlen(expected));
  T64_CHECK_STR(line, expected);
}

static void case_milestone_refused(void) {
  t64_retail_milestone milestone;
  char line[2048];
  static const char expected[] =
      "{\"mode\":\"milestone\","
      "\"profile\":\"ntsc-cart-4m-retail-local-v1\","
      "\"admission\":\"invalid_rom\",\"cic\":null,\"region\":null,"
      "\"reason\":\"cic\",\"milestone\":\"stalled\",\"ipl3_complete\":false,"
      "\"boot_tick\":null,\"boot_pc\":null,\"seed_s6\":null,\"seed_s7\":null,"
      "\"entry_pc\":null,\"boot_entry\":null,\"retired\":false,"
      "\"retirement_count\":0,\"last_pcs\":[],\"frames\":0,\"first_frame_tick\":null,\"first_frame_width\":null,"
      "\"first_frame_height\":null,\"first_frame_stride\":null,"
      "\"first_frame_format\":null,\"first_frame_encoding\":null,"
      "\"first_frame_sequence\":null,\"last_frame_tick\":null,\"last_frame_width\":null,\"last_frame_height\":null,\"last_frame_stride\":null,\"last_frame_format\":null,\"last_frame_sequence\":null,\"audio_partial\":false,\"unsupported_pc\":null,\"unsupported_opcode\":null,\"exception_epc\":null,\"exception_cause\":null,\"exception_exccode\":null,\"exception_badvaddr\":null,\"exception_status\":null,\"stop_pc\":null,\"stop_opcode\":null,\"rdp_refusal_reason\":null,\"rdp_last_opcode_field\":null,\"stop\":null,"
      "\"last_refusal_address\":null,\"last_refusal_width\":null,"
      "\"last_refusal_region\":null,\"last_refusal_status\":null,"
      "\"guest_bound\":4096}";

  t64_retail_milestone_init(&milestone);
  T64_CHECK_INT(t64_retail_milestone_format_json(
                    line, sizeof line, T64_RETAIL_PROFILE_ID, "invalid_rom",
                    NULL, NULL, "cic", &milestone, UINT64_C(4096)),
                (int)strlen(expected));
  T64_CHECK_STR(line, expected);
}

static void case_milestone_refusal_record(void) {
  t64_trace_record record;
  t64_retail_milestone milestone;
  char line[2048];
  static const char expected[] =
      "{\"mode\":\"milestone\","
      "\"profile\":\"ntsc-cart-4m-retail-local-v1\",\"admission\":\"ok\","
      "\"cic\":\"6102\",\"region\":\"US\",\"reason\":\"none\","
      "\"milestone\":\"stalled\",\"ipl3_complete\":false,"
      "\"boot_tick\":null,\"boot_pc\":null,"
      "\"seed_s6\":null,\"seed_s7\":null,"
      "\"entry_pc\":null,\"boot_entry\":null,\"retired\":false,\"retirement_count\":0,"
      "\"last_pcs\":[],\"frames\":0,\"first_frame_tick\":null,\"first_frame_width\":null,"
      "\"first_frame_height\":null,\"first_frame_stride\":null,"
      "\"first_frame_format\":null,\"first_frame_encoding\":null,"
      "\"first_frame_sequence\":null,\"last_frame_tick\":null,\"last_frame_width\":null,\"last_frame_height\":null,\"last_frame_stride\":null,\"last_frame_format\":null,\"last_frame_sequence\":null,\"audio_partial\":false,\"unsupported_pc\":null,\"unsupported_opcode\":null,\"exception_epc\":null,\"exception_cause\":null,\"exception_exccode\":null,\"exception_badvaddr\":null,\"exception_status\":null,\"stop_pc\":null,\"stop_opcode\":null,\"rdp_refusal_reason\":null,\"rdp_last_opcode_field\":null,\"stop\":\"device_refused\","
      "\"last_refusal_address\":68157440,\"last_refusal_width\":4,"
      "\"last_refusal_region\":2,\"last_refusal_status\":19,"
      "\"guest_bound\":4096}";

  make_bus_refusal(&record, UINT64_C(7), UINT32_C(0x04100000), 2u, 4u,
                   (uint32_t)T64_STATUS_BUS_DEVICE_REFUSED);
  t64_retail_milestone_init(&milestone);
  t64_retail_milestone_observe(&milestone, &record);
  milestone.stop = T64_RETAIL_MILESTONE_STOP_DEVICE_REFUSED;
  T64_CHECK(milestone.refusal_present);
  T64_CHECK_INT(milestone.last_refusal_address, 0x04100000u);
  T64_CHECK_INT(milestone.last_refusal_width, 4u);
  T64_CHECK_INT(milestone.last_refusal_region, 2u);
  T64_CHECK_INT(milestone.last_refusal_status,
                T64_STATUS_BUS_DEVICE_REFUSED);
  T64_CHECK_STR(t64_retail_milestone_stop_label(milestone.stop),
                "device_refused");
  T64_CHECK_INT(t64_retail_milestone_format_json(
                    line, sizeof line, T64_RETAIL_PROFILE_ID, "ok", "6102",
                    "US", "none", &milestone, UINT64_C(4096)),
                (int)strlen(expected));
  T64_CHECK_STR(line, expected);
}

static void case_milestone_refusal_zero_width_region(void) {
  t64_trace_record record;
  t64_retail_milestone milestone;
  char line[2048];
  static const char expected[] =
      "{\"mode\":\"milestone\","
      "\"profile\":\"ntsc-cart-4m-retail-local-v1\",\"admission\":\"ok\","
      "\"cic\":\"6102\",\"region\":\"US\",\"reason\":\"none\","
      "\"milestone\":\"stalled\",\"ipl3_complete\":false,"
      "\"boot_tick\":null,\"boot_pc\":null,"
      "\"seed_s6\":null,\"seed_s7\":null,"
      "\"entry_pc\":null,\"boot_entry\":null,\"retired\":false,\"retirement_count\":0,"
      "\"last_pcs\":[],\"frames\":0,\"first_frame_tick\":null,\"first_frame_width\":null,"
      "\"first_frame_height\":null,\"first_frame_stride\":null,"
      "\"first_frame_format\":null,\"first_frame_encoding\":null,"
      "\"first_frame_sequence\":null,\"last_frame_tick\":null,\"last_frame_width\":null,\"last_frame_height\":null,\"last_frame_stride\":null,\"last_frame_format\":null,\"last_frame_sequence\":null,\"audio_partial\":false,\"unsupported_pc\":null,\"unsupported_opcode\":null,\"exception_epc\":null,\"exception_cause\":null,\"exception_exccode\":null,\"exception_badvaddr\":null,\"exception_status\":null,\"stop_pc\":null,\"stop_opcode\":null,\"rdp_refusal_reason\":null,\"rdp_last_opcode_field\":null,\"stop\":\"device_refused\","
      "\"last_refusal_address\":68157440,\"last_refusal_width\":0,"
      "\"last_refusal_region\":0,\"last_refusal_status\":19,"
      "\"guest_bound\":4096}";

  make_bus_refusal(&record, UINT64_C(9), UINT32_C(0x04100000), 0u, 0u,
                   (uint32_t)T64_STATUS_BUS_DEVICE_REFUSED);
  t64_retail_milestone_init(&milestone);
  t64_retail_milestone_observe(&milestone, &record);
  milestone.stop = T64_RETAIL_MILESTONE_STOP_DEVICE_REFUSED;
  T64_CHECK(milestone.refusal_present);
  T64_CHECK_INT(milestone.last_refusal_width, 0u);
  T64_CHECK_INT(milestone.last_refusal_region, 0u);
  T64_CHECK_INT(t64_retail_milestone_format_json(
                    line, sizeof line, T64_RETAIL_PROFILE_ID, "ok", "6102",
                    "US", "none", &milestone, UINT64_C(4096)),
                (int)strlen(expected));
  T64_CHECK_STR(line, expected);
}

static void case_milestone_no_refusal_record(void) {
  t64_retail_milestone milestone;
  char line[2048];
  static const char expected[] =
      "{\"mode\":\"milestone\","
      "\"profile\":\"ntsc-cart-4m-retail-local-v1\",\"admission\":\"ok\","
      "\"cic\":\"6102\",\"region\":\"US\",\"reason\":\"none\","
      "\"milestone\":\"stalled\",\"ipl3_complete\":false,"
      "\"boot_tick\":null,\"boot_pc\":null,"
      "\"seed_s6\":null,\"seed_s7\":null,"
      "\"entry_pc\":null,\"boot_entry\":null,\"retired\":false,\"retirement_count\":0,"
      "\"last_pcs\":[],\"frames\":0,\"first_frame_tick\":null,\"first_frame_width\":null,"
      "\"first_frame_height\":null,\"first_frame_stride\":null,"
      "\"first_frame_format\":null,\"first_frame_encoding\":null,"
      "\"first_frame_sequence\":null,\"last_frame_tick\":null,\"last_frame_width\":null,\"last_frame_height\":null,\"last_frame_stride\":null,\"last_frame_format\":null,\"last_frame_sequence\":null,\"audio_partial\":false,\"unsupported_pc\":null,\"unsupported_opcode\":null,\"exception_epc\":null,\"exception_cause\":null,\"exception_exccode\":null,\"exception_badvaddr\":null,\"exception_status\":null,\"stop_pc\":null,\"stop_opcode\":null,\"rdp_refusal_reason\":null,\"rdp_last_opcode_field\":null,\"stop\":\"bound\","
      "\"last_refusal_address\":null,\"last_refusal_width\":null,"
      "\"last_refusal_region\":null,\"last_refusal_status\":null,"
      "\"guest_bound\":4096}";

  t64_retail_milestone_init(&milestone);
  milestone.stop = T64_RETAIL_MILESTONE_STOP_BOUND;
  T64_CHECK(!milestone.refusal_present);
  T64_CHECK_INT(t64_retail_milestone_format_json(
                    line, sizeof line, T64_RETAIL_PROFILE_ID, "ok", "6102",
                    "US", "none", &milestone, UINT64_C(4096)),
                (int)strlen(expected));
  T64_CHECK_STR(line, expected);
}

static void case_milestone_last_pc_ring(void) {
  t64_retail_milestone milestone;
  char line[2048];
  static const char head[] =
      "{\"mode\":\"milestone\","
      "\"profile\":\"ntsc-cart-4m-retail-local-v1\",\"admission\":\"ok\","
      "\"cic\":\"6102\",\"region\":\"US\",\"reason\":\"none\","
      "\"milestone\":\"stalled\",\"ipl3_complete\":false,"
      "\"boot_tick\":null,\"boot_pc\":null,"
      "\"seed_s6\":null,\"seed_s7\":null,"
      "\"entry_pc\":null,\"boot_entry\":null,\"retired\":true,\"retirement_count\":20,"
      "\"last_pcs\":[4112,4116,4120,4124,4128,4132,4136,4140,4144,4148,"
      "4152,4156,4160,4164,4168,4172],\"frames\":0,\"first_frame_tick\":null,\"first_frame_width\":null,"
      "\"first_frame_height\":null,\"first_frame_stride\":null,"
      "\"first_frame_format\":null,\"first_frame_encoding\":null,"
      "\"first_frame_sequence\":null,\"last_frame_tick\":null,\"last_frame_width\":null,\"last_frame_height\":null,\"last_frame_stride\":null,\"last_frame_format\":null,\"last_frame_sequence\":null,\"audio_partial\":false,\"unsupported_pc\":null,\"unsupported_opcode\":null,\"exception_epc\":null,\"exception_cause\":null,\"exception_exccode\":null,\"exception_badvaddr\":null,\"exception_status\":null,\"stop_pc\":null,\"stop_opcode\":null,\"rdp_refusal_reason\":null,\"rdp_last_opcode_field\":null,\"stop\":\"bound\","
      "\"last_refusal_address\":null,\"last_refusal_width\":null,"
      "\"last_refusal_region\":null,\"last_refusal_status\":null,"
      "\"guest_bound\":5000}";
  t64_trace_record record;
  size_t index;
  int written;

  t64_retail_milestone_init(&milestone);
  for (index = 0u; index < 20u; index++) {
    make_retirement(&record, (uint64_t)index + 1u,
                    (uint32_t)(UINT32_C(0x1000) + 4u * index), 0u);
    t64_retail_milestone_observe(&milestone, &record);
  }
  milestone.stop = T64_RETAIL_MILESTONE_STOP_BOUND;
  t64_retail_milestone_finalize(&milestone);
  T64_CHECK_INT(milestone.retirement_count, 20u);
  T64_CHECK_INT(milestone.last_pc_count, 16u);
  T64_CHECK_INT(milestone.last_pcs[0], 4112u);
  T64_CHECK_INT(milestone.last_pcs[15], 4172u);
  written = t64_retail_milestone_format_json(
      line, sizeof line, T64_RETAIL_PROFILE_ID, "ok", "6102", "US", "none",
      &milestone, UINT64_C(5000));
  T64_CHECK_INT(written, (int)strlen(head));
  T64_CHECK_STR(line, head);
  T64_CHECK_INT(count_occurrences(line, "\"last_pcs\":"), 1u);
}

static void case_milestone_dropped_is_a_loss(void) {
  t64_retail_milestone milestone;
  char line[2048];
  static const char expected[] =
      "{\"mode\":\"milestone\","
      "\"profile\":\"ntsc-cart-4m-retail-local-v1\",\"admission\":\"ok\","
      "\"cic\":\"6102\",\"region\":\"US\",\"reason\":\"none\","
      "\"milestone\":\"stalled\",\"ipl3_complete\":false,"
      "\"boot_tick\":null,\"boot_pc\":null,"
      "\"seed_s6\":null,\"seed_s7\":null,"
      "\"entry_pc\":null,\"boot_entry\":null,\"retired\":false,\"retirement_count\":0,"
      "\"last_pcs\":[],\"frames\":0,\"first_frame_tick\":null,\"first_frame_width\":null,"
      "\"first_frame_height\":null,\"first_frame_stride\":null,"
      "\"first_frame_format\":null,\"first_frame_encoding\":null,"
      "\"first_frame_sequence\":null,\"last_frame_tick\":null,\"last_frame_width\":null,\"last_frame_height\":null,\"last_frame_stride\":null,\"last_frame_format\":null,\"last_frame_sequence\":null,\"audio_partial\":false,\"unsupported_pc\":null,\"unsupported_opcode\":null,\"exception_epc\":null,\"exception_cause\":null,\"exception_exccode\":null,\"exception_badvaddr\":null,\"exception_status\":null,\"stop_pc\":null,\"stop_opcode\":null,\"rdp_refusal_reason\":null,\"rdp_last_opcode_field\":null,\"stop\":\"lost\","
      "\"last_refusal_address\":null,\"last_refusal_width\":null,"
      "\"last_refusal_region\":null,\"last_refusal_status\":null,"
      "\"guest_bound\":4096}";

  t64_retail_milestone_init(&milestone);
  milestone.stop = T64_RETAIL_MILESTONE_STOP_BOUND;
  milestone.dropped = 1u;
  t64_retail_milestone_finalize(&milestone);
  T64_CHECK_INT(milestone.stop, T64_RETAIL_MILESTONE_STOP_LOST);
  T64_CHECK_INT(t64_retail_milestone_format_json(
                    line, sizeof line, T64_RETAIL_PROFILE_ID, "ok", "6102",
                    "US", "none", &milestone, UINT64_C(4096)),
                (int)strlen(expected));
  T64_CHECK_STR(line, expected);
}

/* The title mode reports title_frames only when the requested frame count was
 * drained; last-frame metadata follows every packet and stays metadata only. */
static void case_title_frames_reached(void) {
  t64_retail_milestone milestone;
  t64_video_packet_info first = T64_VIDEO_PACKET_INFO_INIT;
  t64_video_packet_info second = T64_VIDEO_PACKET_INFO_INIT;
  char line[2048];
  static const char expected[] =
      "{\"mode\":\"milestone\","
      "\"profile\":\"ntsc-cart-4m-retail-local-v1\",\"admission\":\"ok\","
      "\"cic\":\"6102\",\"region\":\"US\",\"reason\":\"none\","
      "\"milestone\":\"title_frames\",\"ipl3_complete\":false,"
      "\"boot_tick\":null,\"boot_pc\":null,\"seed_s6\":null,\"seed_s7\":null,"
      "\"entry_pc\":null,\"boot_entry\":null,\"retired\":false,\"retirement_count\":0,"
      "\"last_pcs\":[],\"frames\":2,\"first_frame_tick\":10,\"first_frame_width\":320,\"first_frame_height\":240,"
      "\"first_frame_stride\":1280,\"first_frame_format\":2,\"first_frame_encoding\":1,\"first_frame_sequence\":0,"
      "\"last_frame_tick\":20,\"last_frame_width\":640,\"last_frame_height\":480,\"last_frame_stride\":2560,\"last_frame_format\":2,\"last_frame_sequence\":1,\"audio_partial\":false,"
      "\"unsupported_pc\":null,\"unsupported_opcode\":null,\"exception_epc\":null,\"exception_cause\":null,\"exception_exccode\":null,\"exception_badvaddr\":null,\"exception_status\":null,\"stop_pc\":null,\"stop_opcode\":null,\"rdp_refusal_reason\":null,\"rdp_last_opcode_field\":null,\"stop\":\"bound\","
      "\"last_refusal_address\":null,\"last_refusal_width\":null,"
      "\"last_refusal_region\":null,\"last_refusal_status\":null,"
      "\"guest_bound\":4096}";

  make_video_info(&first, UINT64_C(10), 320u, 240u, UINT64_C(0));
  make_video_info(&second, UINT64_C(20), 640u, 480u, UINT64_C(1));
  t64_retail_milestone_init(&milestone);
  milestone.title_mode = true;
  milestone.title_target = UINT64_C(2);
  milestone.title_target_reached = true;
  t64_retail_milestone_observe_frame(&milestone, &first);
  t64_retail_milestone_observe_frame(&milestone, &second);
  milestone.stop = T64_RETAIL_MILESTONE_STOP_BOUND;
  T64_CHECK_INT(milestone.frames, 2u);
  T64_CHECK_INT(milestone.last_frame_tick, 20u);
  T64_CHECK_STR(t64_retail_milestone_label(&milestone), "title_frames");
  T64_CHECK_INT(t64_retail_milestone_format_json(
                    line, sizeof line, T64_RETAIL_PROFILE_ID, "ok", "6102",
                    "US", "none", &milestone, UINT64_C(4096)),
                (int)strlen(expected));
  T64_CHECK_STR(line, expected);
}

/* A bound stop before the target is still stalled even though a frame was
 * drained; a title run only reports title_frames when the target was met. */
static void case_title_early_bound_is_stalled(void) {
  t64_retail_milestone milestone;
  t64_video_packet_info only = T64_VIDEO_PACKET_INFO_INIT;
  char line[2048];
  static const char expected[] =
      "{\"mode\":\"milestone\","
      "\"profile\":\"ntsc-cart-4m-retail-local-v1\",\"admission\":\"ok\","
      "\"cic\":\"6102\",\"region\":\"US\",\"reason\":\"none\","
      "\"milestone\":\"stalled\",\"ipl3_complete\":false,"
      "\"boot_tick\":null,\"boot_pc\":null,\"seed_s6\":null,\"seed_s7\":null,"
      "\"entry_pc\":null,\"boot_entry\":null,\"retired\":false,\"retirement_count\":0,"
      "\"last_pcs\":[],\"frames\":1,\"first_frame_tick\":30,\"first_frame_width\":320,\"first_frame_height\":240,"
      "\"first_frame_stride\":1280,\"first_frame_format\":2,\"first_frame_encoding\":1,\"first_frame_sequence\":5,"
      "\"last_frame_tick\":30,\"last_frame_width\":320,\"last_frame_height\":240,\"last_frame_stride\":1280,\"last_frame_format\":2,\"last_frame_sequence\":5,\"audio_partial\":false,"
      "\"unsupported_pc\":null,\"unsupported_opcode\":null,\"exception_epc\":null,\"exception_cause\":null,\"exception_exccode\":null,\"exception_badvaddr\":null,\"exception_status\":null,\"stop_pc\":null,\"stop_opcode\":null,\"rdp_refusal_reason\":null,\"rdp_last_opcode_field\":null,\"stop\":\"bound\","
      "\"last_refusal_address\":null,\"last_refusal_width\":null,"
      "\"last_refusal_region\":null,\"last_refusal_status\":null,"
      "\"guest_bound\":4096}";

  make_video_info(&only, UINT64_C(30), 320u, 240u, UINT64_C(5));
  t64_retail_milestone_init(&milestone);
  milestone.title_mode = true;
  milestone.title_target = UINT64_C(2);
  milestone.title_target_reached = false;
  t64_retail_milestone_observe_frame(&milestone, &only);
  milestone.stop = T64_RETAIL_MILESTONE_STOP_BOUND;
  T64_CHECK_INT(milestone.frames, 1u);
  T64_CHECK_STR(t64_retail_milestone_label(&milestone), "stalled");
  T64_CHECK_INT(t64_retail_milestone_format_json(
                    line, sizeof line, T64_RETAIL_PROFILE_ID, "ok", "6102",
                    "US", "none", &milestone, UINT64_C(4096)),
                (int)strlen(expected));
  T64_CHECK_STR(line, expected);
}

/* Audio traffic that is observed and discarded sets audio_partial; the frame
 * metadata and label are unaffected. */
static void case_title_audio_partial(void) {
  t64_retail_milestone milestone;
  t64_video_packet_info only = T64_VIDEO_PACKET_INFO_INIT;
  char line[2048];
  static const char expected[] =
      "{\"mode\":\"milestone\","
      "\"profile\":\"ntsc-cart-4m-retail-local-v1\",\"admission\":\"ok\","
      "\"cic\":\"6102\",\"region\":\"US\",\"reason\":\"none\","
      "\"milestone\":\"title_frames\",\"ipl3_complete\":false,"
      "\"boot_tick\":null,\"boot_pc\":null,\"seed_s6\":null,\"seed_s7\":null,"
      "\"entry_pc\":null,\"boot_entry\":null,\"retired\":false,\"retirement_count\":0,"
      "\"last_pcs\":[],\"frames\":1,\"first_frame_tick\":40,\"first_frame_width\":320,\"first_frame_height\":240,"
      "\"first_frame_stride\":1280,\"first_frame_format\":2,\"first_frame_encoding\":1,\"first_frame_sequence\":0,"
      "\"last_frame_tick\":40,\"last_frame_width\":320,\"last_frame_height\":240,\"last_frame_stride\":1280,\"last_frame_format\":2,\"last_frame_sequence\":0,\"audio_partial\":true,"
      "\"unsupported_pc\":null,\"unsupported_opcode\":null,\"exception_epc\":null,\"exception_cause\":null,\"exception_exccode\":null,\"exception_badvaddr\":null,\"exception_status\":null,\"stop_pc\":null,\"stop_opcode\":null,\"rdp_refusal_reason\":null,\"rdp_last_opcode_field\":null,\"stop\":\"bound\","
      "\"last_refusal_address\":null,\"last_refusal_width\":null,"
      "\"last_refusal_region\":null,\"last_refusal_status\":null,"
      "\"guest_bound\":4096}";

  make_video_info(&only, UINT64_C(40), 320u, 240u, UINT64_C(0));
  t64_retail_milestone_init(&milestone);
  milestone.title_mode = true;
  milestone.title_target = UINT64_C(1);
  milestone.title_target_reached = true;
  milestone.audio_partial = true;
  t64_retail_milestone_observe_frame(&milestone, &only);
  milestone.stop = T64_RETAIL_MILESTONE_STOP_BOUND;
  T64_CHECK_STR(t64_retail_milestone_label(&milestone), "title_frames");
  T64_CHECK_INT(t64_retail_milestone_format_json(
                    line, sizeof line, T64_RETAIL_PROFILE_ID, "ok", "6102",
                    "US", "none", &milestone, UINT64_C(4096)),
                (int)strlen(expected));
  T64_CHECK_STR(line, expected);
}

static void case_milestone_observer_fields(void) {
  t64_trace_record record;
  t64_retail_milestone milestone;

  t64_retail_milestone_init(&milestone);
  make_entry(&record, CASE_ENTRY_PC);
  t64_retail_milestone_observe(&milestone, &record);
  (void)memset(&record, 0, sizeof record);
  record.tick = 3u;
  record.device = T64_TRACE_DEVICE_MACHINE;
  record.kind = T64_TRACE_KIND_CPU_EXCEPTION;
  record.value = UINT64_C(0xa4000100);
  t64_retail_milestone_observe(&milestone, &record);
  record.kind = T64_TRACE_KIND_CPU_EXCEPTION_STATE;
  record.value = (UINT64_C(0x20000000) << 32u) | UINT64_C(0x1c);
  t64_retail_milestone_observe(&milestone, &record);
  record.kind = T64_TRACE_KIND_CPU_EXCEPTION_BADVADDR;
  record.value = UINT64_C(0x80400000);
  t64_retail_milestone_observe(&milestone, &record);
  make_unsupported(&record, UINT64_C(4), UINT32_C(0xa4000200),
                   UINT32_C(0xdeadbeef));
  t64_retail_milestone_observe(&milestone, &record);
  T64_CHECK(milestone.entry_present);
  T64_CHECK(milestone.exception_present);
  T64_CHECK_INT(milestone.exception_epc, 0xa4000100u);
  T64_CHECK(milestone.cause_present);
  T64_CHECK_INT(milestone.exception_cause, 0x1cu);
  T64_CHECK(milestone.exccode_present);
  T64_CHECK_INT(milestone.exception_exccode, 7u);
  T64_CHECK(milestone.bad_vaddr_present);
  T64_CHECK_INT(milestone.exception_badvaddr, 0x80400000u);
  T64_CHECK(milestone.status_present);
  T64_CHECK_INT(milestone.exception_status, 0x20000000u);
  T64_CHECK(milestone.unsupported_present);
  T64_CHECK_INT(milestone.unsupported_pc, 0xa4000200u);
  T64_CHECK_INT(milestone.unsupported_opcode, 0xdeadbeefu);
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
  case_milestone_boot_retirement();
  case_milestone_first_frame();
  case_milestone_frame_sequence();
  case_milestone_other_retirement();
  case_milestone_header_entry_target();
  case_milestone_different_seed_pair();
  case_milestone_refused();
  case_milestone_refusal_record();
  case_milestone_refusal_zero_width_region();
  case_milestone_no_refusal_record();
  case_milestone_last_pc_ring();
  case_milestone_dropped_is_a_loss();
  case_title_frames_reached();
  case_title_early_bound_is_stalled();
  case_title_audio_partial();
  case_milestone_observer_fields();
  return T64_TEST_FINISH("unit.tool.retail-probe-format");
}
