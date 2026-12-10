#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <limits.h>
#include <stdbool.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "t64_artifact_publisher.h"
#include "t64_input.h"
#include "t64_audio_observation.h"
#include "t64_raw_capture.h"
#include "t64_real_fixture.h"
#include "t64_real_result.h"
#include "t64_replay.h"
#include "t64_save_flags.h"
#include "t64_sha256.h"
#include "t64_verified_input.h"
#include "t64_video_observation.h"
#include "tendies64/t64_machine.h"
#ifdef T64_ENABLE_PHASE17_LOCAL
#include "t64_phase17_observe.h"
#include "t64_phase17_run_v1_pins.h"
#endif

#define T64_REAL_FIXTURE_MAX_BYTES (1u << 20)
#define T64_REAL_OUTPUT_CAPACITY 4096u
#define T64_REAL_TRACE_STEP UINT64_C(16)
#define T64_REAL_TRACE_DUMP_MAX_RECORDS 1024u
#define T64_REAL_TEST_MAX_ADVANCE_STEP UINT64_C(32)
#define T64_REAL_MAX_RESOURCE_YIELDS 64u
#define T64_REAL_VIDEO_MAX_BYTES (320u * 240u * 4u)
_Static_assert(sizeof(t64_video_observation) <= 4096u,
               "VI observation must remain schema-bounded");
_Static_assert(sizeof(t64_audio_observation) <= 4096u,
               "audio observation must remain schema-bounded");
#define T64_REAL_EXPECTED_ASSET_SHA256 \
  "f522db2e31a701f82597f399e76d55c9487760d015aff9d90176b463ae39a068"
#define T64_REAL_EXPECTED_PAYLOAD_SHA256 \
  "f716a90b1d36ec4253d096790791256d3543455e54473a755ff8c3d1199b15d5"
#define T64_REAL_AUDIO_PROFILE_ID \
  "ntsc-cart-4m-openipl3-rdram-b-t1-rdp-vi-filter-v9-ai-v1"
#define T64_REAL_EXPECTED_FIXTURE_SHA256 \
  "fa276cc175a4e764b6fd5413193c44b51f38fd8135e33e400032827e02f27c7c"
#define T64_REAL_HELLO_PC UINT32_C(0x80000478)
#define T64_REAL_HELLO_ENTRY_PC UINT32_C(0x80000400)
#define T64_REAL_BREAK_OPCODE UINT32_C(0x0000000d)
#ifndef T64_RUNNER_BUILD_ID
#define T64_RUNNER_BUILD_ID "t64-runner-v1-unavailable"
#endif

#ifdef T64_REAL_RUNNER_TESTING
static const char *g_test_fault;

static bool test_fault_is(const char *name) {
  return g_test_fault != NULL && strcmp(g_test_fault, name) == 0;
}
#endif

static const uint8_t expected_log[T64_REAL_LEGACY_LOG_BYTES + 1u] =
    "Tendies64 hello via open IPL3\n";

typedef struct {
  uint8_t *bytes;
  size_t length;
  uint8_t sha256[T64_SHA256_DIGEST_SIZE];
  char sha256_hex[T64_SHA256_HEX_SIZE];
} owned_bytes;

typedef struct {
  t64_real_result *result;
  uint64_t retired;
  uint32_t last_cpu_pc;
  bool have_last_cpu_pc;
  bool saw_ipl3_entry;
  bool saw_loader_dma;
  bool saw_hello_entry;
  bool saw_completion;
  uint64_t trace_records;
  uint64_t completion_tick;
  uint32_t completion_pc;
  uint32_t completion_opcode;
  bool have_video_packet;
  t64_video_observation video;
  t64_audio_observation audio;
} trace_observation;

static bool parse_u64(const char *text, uint64_t *value_out) {
  uint64_t value = 0u;
  size_t i;

  if (text == NULL || text[0] == '\0' ||
      (text[0] == '0' && text[1] != '\0')) {
    return false;
  }
  for (i = 0u; text[i] != '\0'; i++) {
    unsigned digit;
    if (text[i] < '0' || text[i] > '9') {
      return false;
    }
    digit = (unsigned)(text[i] - '0');
    if (value > (UINT64_MAX - digit) / UINT64_C(10)) {
      return false;
    }
    value = value * UINT64_C(10) + digit;
  }
  *value_out = value;
  return true;
}

static bool parse_fd(const char *text, int *fd_out) {
  uint64_t value;
  if (!parse_u64(text, &value) || value > (uint64_t)INT_MAX ||
      value <= (uint64_t)STDERR_FILENO) {
    return false;
  }
  *fd_out = (int)value;
  return true;
}

/* The numeric kinds and formats of runner/t64_save_flags.h equal the public
 * constants (the header is shared with the supervisor, which has no core
 * link). */
_Static_assert(T64_SAVE_FLAGS_KIND_EEPROM_4K == T64_SAVE_EEPROM_4K &&
                   T64_SAVE_FLAGS_KIND_EEPROM_16K == T64_SAVE_EEPROM_16K &&
                   T64_SAVE_FLAGS_KIND_SRAM_32K == T64_SAVE_SRAM_32K,
               "save flag kinds must equal the public save kinds");
_Static_assert(T64_SAVE_FLAGS_FORMAT_RAW == T64_SAVE_FORMAT_RAW &&
                   T64_SAVE_FLAGS_FORMAT_SWAP16 == T64_SAVE_FORMAT_SWAP16 &&
                   T64_SAVE_FLAGS_FORMAT_WORDREV32 ==
                       T64_SAVE_FORMAT_WORDREV32,
               "save flag formats must equal the public save formats");

/* The save request of one run (plan 09-05): the verified import descriptor,
 * the kind and format the host named, and the export leaf. Bundled so a later
 * option is one field, not one more run_real parameter. */
typedef struct {
  int import_fd;           /* -1 when no import was requested */
  bool requested;          /* kind and format were given */
  uint32_t kind;
  uint32_t kind_size;
  uint32_t format;
  const char *export_leaf; /* NULL when nothing is exported */
} save_request;

/* The replay request of one run (plan 09-07): record leaf and checkpoint
 * interval, or the verified replay descriptor and the report leaf. */
typedef struct {
  const char *record_leaf;  /* NULL when not recording */
  uint64_t interval;
  int play_fd;              /* -1 when not playing */
  const char *report_leaf;  /* NULL when not playing */
} replay_request;

/* The state export request of one run (plan 09-08): the leaf of the private
 * .sta file published at authored completion; NULL when not exporting. */
typedef struct {
  const char *leaf;
  /* The state import request (plan 09-09): the verified snapshot descriptor of
   * a state container; -1 when not importing. The child never opens a path. */
  int import_fd;
  /* The requested container format string (plan 10-15), already checked against
   * the closed set {T64_STATE_CONTAINER_FORMAT, T64_STATE_CONTAINER_FORMAT_V2,
   * T64_STATE_CONTAINER_FORMAT_V3}
   * by the option parser; NULL when not exporting. run_real pairs it with the
   * profile's state serialization version. */
  const char *format;
} state_request;

/* The closed import reason names written once to the diagnostic stream when a
 * state import is refused. The result record never carries a reason and no
 * blob byte or path is written anywhere. */
static const char *state_import_reason_name(uint32_t reason) {
  switch (reason) {
  case T64_STATE_REASON_ARG_NULL: return "arg-null";
  case T64_STATE_REASON_ARG_LENGTH: return "arg-length";
  case T64_STATE_REASON_ARG_FLAGS: return "arg-flags";
  case T64_STATE_REASON_ARG_OVERLAP_LIVE: return "arg-overlap-live";
  case T64_STATE_REASON_NOT_ADMITTED: return "not-admitted";
  case T64_STATE_REASON_MAGIC: return "magic";
  case T64_STATE_REASON_CONTAINER_VERSION: return "container-version";
  case T64_STATE_REASON_TOTAL_LENGTH: return "total-length";
  case T64_STATE_REASON_SECTION_COUNT: return "section-count";
  case T64_STATE_REASON_HEADER_FLAGS: return "header-flags";
  case T64_STATE_REASON_HEADER_RESERVED: return "header-reserved";
  case T64_STATE_REASON_TRAILER_SHA256: return "trailer-sha256";
  case T64_STATE_REASON_STATE_VERSION: return "state-version";
  case T64_STATE_REASON_PROFILE_DIGEST: return "profile-digest";
  case T64_STATE_REASON_CONTENT_DIGEST: return "content-digest";
  case T64_STATE_REASON_CONTENT_LENGTH: return "content-length";
  case T64_STATE_REASON_BUILD_ID: return "build-id";
  case T64_STATE_REASON_SECTION_ID_UNKNOWN: return "section-id-unknown";
  case T64_STATE_REASON_SECTION_ORDER: return "section-order";
  case T64_STATE_REASON_SECTION_FLAGS: return "section-flags";
  case T64_STATE_REASON_SECTION_BOUNDS: return "section-bounds";
  case T64_STATE_REASON_SECTION_OVERLAP: return "section-overlap";
  case T64_STATE_REASON_SECTION_LENGTH_EXPECTED:
    return "section-length-expected";
  case T64_STATE_REASON_SECTION_SHA256: return "section-sha256";
  case T64_STATE_REASON_SECTION_MISSING: return "section-missing";
  case T64_STATE_REASON_FIELD_RANGE: return "field-range";
  case T64_STATE_REASON_FIELD_PADDING: return "field-padding";
  case T64_STATE_REASON_FIELD_RESERVED: return "field-reserved";
  case T64_STATE_REASON_FIELD_DERIVED: return "field-derived";
  case T64_STATE_REASON_QUEUE_COUNT: return "queue-count";
  case T64_STATE_REASON_QUEUE_ORDER: return "queue-order";
  case T64_STATE_REASON_QUEUE_SEQUENCE: return "queue-sequence";
  case T64_STATE_REASON_QUEUE_TICK: return "queue-tick";
  case T64_STATE_REASON_QUEUE_KIND_UNKNOWN: return "queue-kind-unknown";
  case T64_STATE_REASON_DEVICE_EVENT_MISSING: return "device-event-missing";
  case T64_STATE_REASON_DEVICE_EVENT_EXTRA: return "device-event-extra";
  case T64_STATE_REASON_DEVICE_TOKEN_MISMATCH:
    return "device-token-mismatch";
  case T64_STATE_REASON_DEVICE_STATE_INCONSISTENT:
    return "device-state-inconsistent";
  case T64_STATE_REASON_DECLARED_DIGEST: return "declared-digest";
  case T64_STATE_REASON_OBSERVER_RANGE: return "observer-range";
  default: return "unknown";
  }
}

static bool read_snapshot(int fd, size_t max_bytes, size_t exact_size,
                          owned_bytes *output) {
  struct stat st;
  int file_flags;
  off_t offset;
  size_t total = 0u;
  t64_sha256_ctx hash;
  uint8_t extra;

  if (fd < 0 || output == NULL || fstat(fd, &st) != 0 ||
      !S_ISREG(st.st_mode) || st.st_size < 0 ||
      (uint64_t)st.st_size > (uint64_t)max_bytes ||
      (exact_size != 0u && (size_t)st.st_size != exact_size) ||
      st.st_nlink != 0) {
    return false;
  }
  file_flags = fcntl(fd, F_GETFL);
  offset = lseek(fd, 0, SEEK_CUR);
  if (file_flags < 0 || (file_flags & O_ACCMODE) != O_RDONLY || offset != 0) {
    return false;
  }
  output->length = (size_t)st.st_size;
  if (output->length == 0u) {
    return false;
  }
  output->bytes = (uint8_t *)malloc(output->length);
  if (output->bytes == NULL) {
    return false;
  }
  t64_sha256_init(&hash);
  while (total < output->length) {
    ssize_t count = read(fd, output->bytes + total, output->length - total);
    if (count < 0 && errno == EINTR) {
      continue;
    }
    if (count <= 0) {
      free(output->bytes);
      output->bytes = NULL;
      return false;
    }
    t64_sha256_update(&hash, output->bytes + total, (size_t)count);
    total += (size_t)count;
  }
  for (;;) {
    ssize_t count = read(fd, &extra, 1u);
    if (count < 0 && errno == EINTR) {
      continue;
    }
    if (count != 0) {
      free(output->bytes);
      output->bytes = NULL;
      return false;
    }
    break;
  }
  t64_sha256_final(&hash, output->sha256);
  t64_sha256_hex(output->sha256, output->sha256_hex);
  return true;
}

static bool digest_hex(const uint8_t *bytes, size_t length,
                       char output[T64_SHA256_HEX_SIZE]) {
  uint8_t digest[T64_SHA256_DIGEST_SIZE];
  t64_sha256_ctx hash;
  if (bytes == NULL || output == NULL) {
    return false;
  }
  t64_sha256_init(&hash);
  t64_sha256_update(&hash, bytes, length);
  t64_sha256_final(&hash, digest);
  t64_sha256_hex(digest, output);
  return true;
}

static bool bytes_equal_hex(const uint8_t *bytes, size_t length,
                            const char *expected) {
  char actual[T64_SHA256_HEX_SIZE];
  return digest_hex(bytes, length, actual) &&
         strcmp(actual, expected) == 0;
}

static bool allocator_allocate(void *context, size_t size, size_t alignment,
                               t64_host_storage *storage_out) {
  void *data = NULL;
  size_t host_alignment = alignment;
  (void)context;
  if (alignment < sizeof(void *)) {
    host_alignment = sizeof(void *);
  }
  if (storage_out == NULL || size == 0u || alignment == 0u ||
      posix_memalign(&data, host_alignment, size) != 0) {
    return false;
  }
  storage_out->data = data;
  storage_out->capacity = size;
  storage_out->alignment = host_alignment;
  return true;
}

static void allocator_release(void *context, t64_host_storage storage) {
  (void)context;
  free(storage.data);
}

static void format_pc(uint32_t pc, char output[17]) {
  uint64_t address = (uint64_t)(int64_t)(int32_t)pc;
  (void)snprintf(output, 17u, "%016" PRIx64, address);
}

static bool add_milestone(t64_real_result *result, const char *kind,
                          uint64_t tick, uint32_t pc) {
  t64_real_milestone *milestone;
  size_t length;
  if (result->milestone_count >= T64_REAL_RESULT_MAX_MILESTONES) {
    return false;
  }
  milestone = &result->milestones[result->milestone_count];
  length = strlen(kind);
  if (length >= sizeof milestone->kind) {
    return false;
  }
  (void)memcpy(milestone->kind, kind, length + 1u);
  milestone->guest_tick = tick;
  format_pc(pc, milestone->pc);
  result->milestone_count++;
  return true;
}

static bool observe_trace_record(trace_observation *observation,
                                 const t64_trace_record *record) {
  uint32_t pc = (uint32_t)(record->value >> 32);
  uint32_t opcode = (uint32_t)record->value;

  observation->trace_records++;
  if (observation->audio.trace_records != UINT64_MAX) {
    observation->audio.trace_records++;
  } else {
    observation->audio.trace_overflow = 1u;
  }

  if (record->device == T64_TRACE_DEVICE_BUS &&
      record->kind == T64_TRACE_KIND_BUS_WRITE32) {
    t64_audio_observation *audio = &observation->audio;
    uint32_t address = (uint32_t)(record->value >> 32);
    const bool pcm_write = address >= UINT32_C(0x00003400) &&
                           address < UINT32_C(0x00003420);
    const bool guest_mi_snapshot = address == UINT32_C(0x00003210);
    const bool ai_write =
        address == UINT32_C(0x04500000) ||
        address == UINT32_C(0x04500004) ||
        address == UINT32_C(0x04500008) ||
        address == UINT32_C(0x04500010) ||
        address == UINT32_C(0x04500014);
    if (guest_mi_snapshot) {
      audio->guest_mi_snapshot_seen = 1u;
      audio->guest_mi_snapshot = (uint32_t)record->value;
    }
    if (pcm_write || ai_write || guest_mi_snapshot) {
      if (audio->bus_write_count >= T64_AUDIO_OBSERVATION_MAX_BUS_WRITES) {
        audio->trace_overflow = 1u;
      } else {
        t64_audio_bus_write *write =
            &audio->bus_writes[audio->bus_write_count++];
        write->tick = record->tick;
        write->address = address;
        write->value = (uint32_t)record->value;
        write->kind = record->kind;
      }
    }
  }
  if (record->device == T64_TRACE_DEVICE_BUS &&
      record->kind == T64_TRACE_KIND_BUS_READ32 &&
      (uint32_t)(record->value >> 32) == UINT32_C(0x04300008) &&
      ((uint32_t)record->value & UINT32_C(0x04)) != 0u) {
    observation->audio.mi_ai_read_seen = 1u;
    observation->audio.mi_ai_read_tick = record->tick;
  }
  if (record->device == T64_TRACE_DEVICE_MACHINE &&
      observation->saw_hello_entry &&
      record->kind == T64_TRACE_KIND_CPU_EXCEPTION &&
      observation->audio.guest_first_exception_seen == 0u) {
    t64_audio_observation *audio = &observation->audio;
    audio->guest_first_exception_seen = 1u;
    audio->guest_first_exception_tick = record->tick;
    audio->guest_first_exception_epc = record->value;
    audio->guest_first_exception_preceding_tick =
        audio->guest_last_cpu_tick;
    audio->guest_first_exception_preceding_pc = audio->guest_last_cpu_pc;
  } else if (record->device == T64_TRACE_DEVICE_MACHINE &&
             observation->audio.guest_first_exception_seen != 0u &&
             record->tick == observation->audio.guest_first_exception_tick &&
             record->kind == T64_TRACE_KIND_CPU_EXCEPTION_STATE) {
    observation->audio.guest_first_exception_state = record->value;
  } else if (record->device == T64_TRACE_DEVICE_MACHINE &&
             observation->audio.guest_first_exception_seen != 0u &&
             record->tick == observation->audio.guest_first_exception_tick &&
             record->kind == T64_TRACE_KIND_CPU_EXCEPTION_MI) {
    observation->audio.guest_first_exception_mi = record->value;
  }

  if (record->device == T64_TRACE_DEVICE_MACHINE &&
      record->kind == T64_TRACE_KIND_CPU_ENTRY &&
      (uint32_t)record->value == UINT32_C(0xa4000040) &&
      !observation->saw_ipl3_entry) {
    if (!add_milestone(observation->result, "ipl3-entry", record->tick,
                       UINT32_C(0xa4000040))) {
      return false;
    }
    observation->saw_ipl3_entry = true;
  }
  if (record->device == T64_TRACE_DEVICE_MACHINE &&
      record->kind == T64_TRACE_KIND_CPU_ENTRY &&
      (uint32_t)record->value == T64_REAL_HELLO_ENTRY_PC &&
      !observation->saw_hello_entry) {
    if (!add_milestone(observation->result, "hello-entry", record->tick,
                       T64_REAL_HELLO_ENTRY_PC)) {
      return false;
    }
    observation->saw_hello_entry = true;
  }
  if (record->device == T64_TRACE_DEVICE_MACHINE &&
      record->kind == T64_TRACE_KIND_CPU_RETIREMENT) {
    observation->retired++;
    observation->last_cpu_pc = pc;
    observation->have_last_cpu_pc = true;
    observation->audio.guest_last_cpu_tick = record->tick;
    observation->audio.guest_last_cpu_pc = pc;
    if (observation->saw_hello_entry &&
        (pc < UINT32_C(0x80000400) || pc >= UINT32_C(0x80000600)) &&
        observation->audio.guest_first_escape_pc == 0u) {
      observation->audio.guest_first_escape_tick = record->tick;
      observation->audio.guest_first_escape_pc = pc;
    }
    if ((opcode >> 26) == UINT32_C(0x2b) &&
        (pc == UINT32_C(0x8000045c) ||
         (pc >= UINT32_C(0x8000047c) &&
          pc <= UINT32_C(0x800004ac)))) {
      t64_audio_observation *audio = &observation->audio;
      if (audio->sw_retirement_count >=
          T64_AUDIO_OBSERVATION_MAX_SW_RETIREMENTS) {
        audio->trace_overflow = 1u;
      } else {
        t64_audio_sw_retirement *retirement =
            &audio->sw_retirements[audio->sw_retirement_count++];
        retirement->tick = record->tick;
        retirement->pc = pc;
        retirement->opcode = opcode;
      }
    }
    if (pc == UINT32_C(0xa4000040) && !observation->saw_ipl3_entry) {
      if (!add_milestone(observation->result, "ipl3-entry", UINT64_C(0),
                         pc)) {
        return false;
      }
      observation->saw_ipl3_entry = true;
    }
    if (pc == T64_REAL_HELLO_ENTRY_PC && !observation->saw_hello_entry) {
      if (!add_milestone(observation->result, "hello-entry", record->tick,
                         pc)) {
        return false;
      }
      observation->saw_hello_entry = true;
    }
  }
  if (record->device == T64_TRACE_DEVICE_SP &&
      record->kind == T64_TRACE_KIND_SP_COMPLETE &&
      !observation->saw_loader_dma && observation->saw_ipl3_entry &&
      observation->have_last_cpu_pc) {
    if (!add_milestone(observation->result, "loader-dma", record->tick,
                       observation->last_cpu_pc)) {
      return false;
    }
    observation->saw_loader_dma = true;
  }
  if (record->device == T64_TRACE_DEVICE_PI &&
      record->kind == T64_TRACE_KIND_PI_COMPLETE &&
      !observation->saw_loader_dma && observation->saw_ipl3_entry &&
      observation->have_last_cpu_pc) {
    if (!add_milestone(observation->result, "loader-dma", record->tick,
                       observation->last_cpu_pc)) {
      return false;
    }
    observation->saw_loader_dma = true;
  }
  if (record->device == T64_TRACE_DEVICE_MACHINE &&
      record->kind == T64_TRACE_KIND_CPU_COMPLETION) {
    observation->saw_completion = true;
    observation->completion_tick = record->tick;
    observation->completion_pc = pc;
    observation->completion_opcode = opcode;
  }
  if (record->device == T64_TRACE_DEVICE_RDP &&
      record->kind == T64_TRACE_KIND_RDP_COMMAND) {
    uint8_t command_byte = (uint8_t)(record->value >> 56);
    uint32_t decoded_opcode =
        (uint32_t)(command_byte & UINT8_C(0x3f));
    if (decoded_opcode == UINT32_C(0x37)) {
      observation->video.fill_command_word = record->value;
      observation->video.fill_command_byte = command_byte;
      observation->video.fill_opcode_field = decoded_opcode;
    }
  }
  if (record->device == T64_TRACE_DEVICE_MI) {
    uint32_t pending = (uint32_t)record->value & UINT32_C(0xff);
    uint32_t mask = (uint32_t)(record->value >> 8) & UINT32_C(0xff);
    if (record->kind == T64_TRACE_KIND_MI_MASK &&
        (mask & UINT32_C(0x20)) != 0u) {
      observation->video.semantic_flags |=
          T64_VIDEO_OBSERVATION_FLAG_DP_MASK;
      observation->video.mi_mask_before_clear = mask;
    } else if (record->kind == T64_TRACE_KIND_MI_PENDING) {
      if ((pending & UINT32_C(0x20)) != 0u) {
        observation->video.semantic_flags |=
            T64_VIDEO_OBSERVATION_FLAG_DP_PENDING;
        observation->video.mi_pending_before_clear = pending;
        observation->video.mi_mask_before_clear = mask;
      } else if ((observation->video.semantic_flags &
                  T64_VIDEO_OBSERVATION_FLAG_DP_PENDING) != 0u) {
        observation->video.semantic_flags |=
            T64_VIDEO_OBSERVATION_FLAG_DP_CLEARED;
        observation->video.mi_pending_after_clear = pending;
      }
    }
  }
  return true;
}

static bool drain_trace(t64_machine *machine,
                        trace_observation *observation) {
  t64_trace_record records[T64_TRACE_RECORD_CAPACITY];
  size_t count = 0u;
  uint64_t dropped = 0u;
  bool saturated = false;
  size_t i;

  if (t64_machine_trace_drain(machine, records,
                              (uint32_t)sizeof(t64_trace_record),
                              sizeof records / sizeof records[0], &count,
                              &dropped, &saturated) != T64_STATUS_OK ||
      dropped != 0u || saturated) {
    return false;
  }
  for (i = 0u; i < count; i++) {
    if (!observe_trace_record(observation, &records[i])) {
      return false;
    }
  }
  return true;
}

static bool copy_observation_text(char *destination, size_t capacity,
                                  const char *source) {
  int length;
  if (destination == NULL || capacity == 0u || source == NULL) return false;
  length = snprintf(destination, capacity, "%s", source);
  return length >= 0 && (size_t)length < capacity;
}

static bool drain_video(t64_machine *machine,
                        trace_observation *observation,
                        uint8_t *packet_scratch, size_t packet_capacity,
                        t64_raw_capture *raw_capture) {
  for (;;) {
    t64_video_packet_info info = T64_VIDEO_PACKET_INFO_INIT;
    const bool audio_profile =
        observation->result != NULL &&
        strcmp(observation->result->profile_id,
               T64_REAL_AUDIO_PROFILE_ID) == 0;
    size_t copied = 0u;
    uint8_t *dynamic_packet = NULL;
    uint8_t *destination = packet_scratch;
    size_t destination_capacity = packet_capacity;
    t64_status status = t64_video_info(machine, &info);
    if (status == T64_STATUS_NOT_READY) return true;
    if (status != T64_STATUS_OK || info.width == 0u || info.height == 0u) {
      return false;
    }
    if (raw_capture == NULL &&
        (packet_scratch == NULL || info.packet_bytes > packet_capacity ||
         info.packet_bytes > T64_VIDEO_OBSERVATION_PACKET_CAPACITY ||
         info.source_bytes > T64_VIDEO_OBSERVATION_SOURCE_CAPACITY ||
         info.source_bytes > UINT32_MAX ||
        (!audio_profile &&
         (info.width != UINT32_C(4) || info.height != UINT32_C(3) ||
          info.packet_bytes != T64_VIDEO_OBSERVATION_PACKET_BYTES ||
          info.source_bytes != T64_VIDEO_OBSERVATION_SOURCE_BYTES)) ||
        (audio_profile &&
         (info.width > UINT32_C(12) || info.height > UINT32_C(7))))) {
      return false;
    }
    if (raw_capture != NULL) {
      if (!t64_raw_capture_check_video_packet_capacity(
              raw_capture, (uint64_t)info.packet_bytes)) {
        return false;
      }
      dynamic_packet = (uint8_t *)malloc(info.packet_bytes);
      if (dynamic_packet == NULL) return false;
      destination = dynamic_packet;
      destination_capacity = info.packet_bytes;
    } else if (destination == NULL) {
      return false;
    }
    status = t64_video_copy(machine, destination, destination_capacity,
                            &copied);
    if (status != T64_STATUS_OK || copied != info.packet_bytes) {
      free(dynamic_packet);
      return false;
    }
    if (raw_capture != NULL &&
        !t64_raw_capture_write_video(raw_capture, &info, destination,
                                     copied)) {
      free(dynamic_packet);
      return false;
    }
    if (observation->video.packets_drained != UINT32_MAX) {
      observation->video.packets_drained++;
    } else {
      free(dynamic_packet);
      return false;
    }
    if (!observation->have_video_packet) {
      t64_video_observation *video = &observation->video;
      uint32_t offset;
      uint32_t value;
      bool can_observe = info.packet_bytes <= sizeof video->packet &&
                         info.source_bytes <= sizeof video->source &&
                         info.source_bytes <= UINT32_MAX;
      if (raw_capture != NULL && !can_observe) {
        free(dynamic_packet);
        continue;
      }
      video->magic = T64_VIDEO_OBSERVATION_MAGIC;
      video->version = T64_VIDEO_OBSERVATION_VERSION;
      video->width = info.width;
      video->height = info.height;
      video->stride_bytes = info.stride_bytes;
      video->source_address = info.source_address;
      video->source_format = info.source_format;
      video->output_encoding = info.output_encoding;
      video->field = info.field;
      video->parity = info.parity;
      video->control = info.control;
      video->burst = info.burst;
      video->h_sync = info.h_sync;
      video->v_sync = info.v_sync;
      video->h_start = info.h_start;
      video->v_start = info.v_start;
      video->x_scale = info.x_scale;
      video->y_scale = info.y_scale;
      video->source_bytes = (uint32_t)info.source_bytes;
      video->packet_bytes = (uint32_t)info.packet_bytes;
      video->start_tick = info.start_tick;
      video->end_tick = info.end_tick;
      video->sequence = info.sequence;
      video->commands_completed = info.commands_completed;
      video->fullsync_completed = info.fullsync_completed;
      video->last_command_word = info.last_command_word;
      video->last_command_byte = info.last_command_byte;
      video->last_opcode_field = info.last_opcode_field;
      if (!copy_observation_text(video->profile_id,
                                 sizeof video->profile_id, info.profile_id) ||
          !copy_observation_text(video->build_id,
                                 sizeof video->build_id, info.build_id) ||
          !copy_observation_text(video->vi_clock_policy,
                                 sizeof video->vi_clock_policy,
                                 info.vi_clock_policy)) {
        return false;
      }
      memcpy(video->packet, destination, copied);
      for (offset = 0u; offset < video->source_bytes; offset += 2u) {
        if (t64_machine_bus_read(machine,
                                 video->source_address + offset, 2u,
                                 &value) != T64_STATUS_OK) {
          return false;
        }
        video->source[offset] = (uint8_t)(value >> 8);
        video->source[offset + 1u] = (uint8_t)value;
      }
      observation->have_video_packet = true;
    }
    free(dynamic_packet);
  }
}

static bool drain_audio(t64_machine *machine,
                        trace_observation *observation,
                        t64_raw_capture *raw_capture) {
  for (;;) {
    t64_audio_packet_observation *packet;
    size_t copied = 0u;
    uint8_t *dynamic_packet = NULL;
    t64_audio_packet_info info = T64_AUDIO_PACKET_INFO_INIT;
    t64_status status = t64_audio_info(machine, &info);
    if (status == T64_STATUS_NOT_READY) return true;
    if (status != T64_STATUS_OK || info.byte_length == 0u) {
      return false;
    }
    if (raw_capture != NULL) {
      if (!t64_raw_capture_check_audio_packet_capacity(
              raw_capture, (uint64_t)info.byte_length)) {
        return false;
      }
      dynamic_packet = (uint8_t *)malloc(info.byte_length);
      if (dynamic_packet == NULL) return false;
      status = t64_audio_copy(machine, dynamic_packet, info.byte_length,
                              &copied);
      if (status != T64_STATUS_OK || copied != info.byte_length ||
          !t64_raw_capture_write_audio(raw_capture, &info, dynamic_packet,
                                       copied)) {
        free(dynamic_packet);
        return false;
      }
      if (info.byte_length > T64_AUDIO_OBSERVATION_PACKET_BYTES ||
          observation->audio.packet_count >=
              T64_AUDIO_OBSERVATION_PACKET_COUNT) {
        free(dynamic_packet);
        continue;
      }
    } else if (observation->audio.packet_count >=
               T64_AUDIO_OBSERVATION_PACKET_COUNT ||
               info.struct_size != (uint32_t)sizeof info ||
               info.byte_length != T64_AUDIO_OBSERVATION_PACKET_BYTES) {
      return false;
    }
    packet = &observation->audio.packets[observation->audio.packet_count];
    packet->info = info;
    if (raw_capture == NULL) {
      status = t64_audio_copy(machine, packet->bytes, sizeof packet->bytes,
                              &copied);
      if (status != T64_STATUS_OK || copied != info.byte_length) return false;
    } else {
      memcpy(packet->bytes, dynamic_packet, info.byte_length);
      free(dynamic_packet);
    }
    observation->audio.packet_count++;
  }
}

static bool finish_video_observation(t64_machine *machine,
                                    trace_observation *observation) {
  t64_video_observation *video = &observation->video;
  uint32_t value;
  if (!observation->have_video_packet) return true;
  if (t64_machine_bus_read(machine, UINT32_C(0x04100008), 4u, &value) !=
      T64_STATUS_OK) {
    return false;
  }
  video->dpc_current = value;
  if (t64_machine_bus_read(machine, UINT32_C(0x04100004), 4u, &value) !=
      T64_STATUS_OK) {
    return false;
  }
  video->dpc_end = value;
  return true;
}

static bool video_observation_valid(const trace_observation *observation) {
  const t64_video_observation *video = &observation->video;
  const bool audio_profile =
      observation->result != NULL &&
      strcmp(observation->result->profile_id, T64_REAL_AUDIO_PROFILE_ID) == 0;
  const uint32_t all_dp_flags = T64_VIDEO_OBSERVATION_FLAG_DP_MASK |
                                T64_VIDEO_OBSERVATION_FLAG_DP_PENDING |
                                T64_VIDEO_OBSERVATION_FLAG_DP_CLEARED;
  if (audio_profile) {
    return observation->have_video_packet && video->width == 12u &&
           video->height == 7u && video->stride_bytes == 48u &&
           video->source_address == UINT32_C(0x3000) &&
           video->source_bytes == 168u && video->packet_bytes == 336u &&
           video->packets_drained >= 2u &&
           video->source_format == T64_VIDEO_SOURCE_RGBA5551 &&
           video->output_encoding == T64_VIDEO_ENCODING_RGBA8 &&
           video->end_tick - video->start_tick == UINT64_C(411) &&
           video->commands_completed == UINT64_C(6) &&
           video->fullsync_completed == UINT64_C(1) &&
           video->fill_command_word == UINT64_C(0x37000000f80107c1) &&
           video->fill_command_byte == UINT32_C(0x37) &&
           video->fill_opcode_field == UINT32_C(0x37) &&
           video->dpc_current == UINT32_C(0x3130) &&
           video->dpc_end == UINT32_C(0x3130) &&
           (video->semantic_flags & all_dp_flags) == all_dp_flags &&
           video->mi_pending_before_clear == UINT32_C(0x24) &&
           video->mi_mask_before_clear == UINT32_C(0x20) &&
           video->mi_pending_after_clear == UINT32_C(0x04);
  }
  return observation->have_video_packet && video->width == 4u &&
         video->height == 3u && video->stride_bytes == 16u &&
         video->source_address == UINT32_C(0x3000) &&
         video->source_bytes == T64_VIDEO_OBSERVATION_SOURCE_BYTES &&
         video->packet_bytes == T64_VIDEO_OBSERVATION_PACKET_BYTES &&
         video->source_format == T64_VIDEO_SOURCE_RGBA5551 &&
         video->output_encoding == T64_VIDEO_ENCODING_RGBA8 &&
         video->end_tick - video->start_tick == UINT64_C(20) &&
         video->commands_completed == UINT64_C(6) &&
         video->fullsync_completed == UINT64_C(1) &&
         video->fill_command_word == UINT64_C(0x37000000f80107c1) &&
         video->fill_command_byte == UINT32_C(0x37) &&
         video->fill_opcode_field == UINT32_C(0x37) &&
         video->dpc_current == UINT32_C(0x3130) &&
         video->dpc_end == UINT32_C(0x3130) &&
         (video->semantic_flags & all_dp_flags) == all_dp_flags &&
         video->mi_pending_before_clear == UINT32_C(0x20) &&
         video->mi_mask_before_clear == UINT32_C(0x20) &&
         video->mi_pending_after_clear == 0u;
}

static bool audio_observation_valid(const trace_observation *observation) {
  const t64_audio_observation *audio = &observation->audio;
  size_t i;
  if (audio->magic != T64_AUDIO_OBSERVATION_MAGIC ||
      audio->version != T64_AUDIO_OBSERVATION_VERSION ||
      audio->packet_count != T64_AUDIO_OBSERVATION_PACKET_COUNT ||
      audio->bus_write_count == 0u || audio->sw_retirement_count == 0u ||
      audio->trace_overflow != 0u || audio->mi_ai_read_seen == 0u ||
      audio->guest_mi_snapshot_seen == 0u ||
      (audio->guest_mi_snapshot & UINT32_C(0x04)) == 0u) {
    return false;
  }
  for (i = 0u; i < T64_AUDIO_OBSERVATION_PACKET_COUNT; i++) {
    const t64_audio_packet_info *info = &audio->packets[i].info;
    if (info->sequence != (uint64_t)i + UINT64_C(1) ||
        info->frame_count != 4u || info->byte_length != 16u ||
        info->rate_numerator != UINT64_C(48681812) ||
        info->rate_denominator != UINT64_C(1104) || info->channels != 2u ||
        info->bits_per_sample != 16u ||
        info->encoding != T64_AUDIO_ENCODING_S16BE ||
        strcmp(info->profile_id, T64_REAL_AUDIO_PROFILE_ID) != 0) {
      return false;
    }
  }
  return true;
}

/* K4: a registered row is judged by its own pin (length and SHA-256);
 * unpinned rows keep the legacy three-part comparison unchanged (length,
 * compiled hello text, SHA-256). */
static bool transcript_matches_pin(const t64_real_fixture *fixture,
                                   const uint8_t *output,
                                   size_t output_length) {
  size_t pin_bytes = 0u;
  const char *pin_sha256 = NULL;
  const bool row_pin = t64_real_fixture_log_pin(fixture, &pin_bytes,
                                                &pin_sha256);
  if (output_length != pin_bytes) return false;
  if (!row_pin && memcmp(output, expected_log, pin_bytes) != 0) return false;
  return bytes_equal_hex(output, output_length, pin_sha256);
}

static bool profile_observations_valid(
    const t64_profile_descriptor *profile,
    const trace_observation *observation) {
  const bool audio_profile =
      strcmp(profile->profile_id, T64_REAL_AUDIO_PROFILE_ID) == 0;
  const bool rdp_vi_profile =
      profile->machine_model_version == 11u ||
      profile->machine_model_version == 12u ||
      profile->machine_model_version == 13u ||
      profile->machine_model_version == 14u;
  if (audio_profile) {
    return video_observation_valid(observation) &&
           audio_observation_valid(observation);
  }
  return !rdp_vi_profile || video_observation_valid(observation);
}

static bool drain_output(t64_machine *machine, uint8_t output[4096],
                         size_t *length_io, uint64_t *total_out,
                         bool *lost_out, bool *total_exact_out) {
  t64_output_drain_result result = T64_OUTPUT_DRAIN_RESULT_INIT;
  size_t capacity;
  t64_status status;

  if (length_io == NULL || total_out == NULL || lost_out == NULL ||
      total_exact_out == NULL ||
      *length_io > T64_REAL_OUTPUT_CAPACITY) {
    return false;
  }
  capacity = *length_io < T64_REAL_OUTPUT_CAPACITY
                 ? T64_REAL_OUTPUT_CAPACITY - *length_io
                 : 0u;
  status = t64_machine_output_drain(machine, output + *length_io, capacity,
                                    &result);
  if (status != T64_STATUS_OK || result.copied_bytes > capacity ||
      result.copied_bytes > SIZE_MAX - *length_io) {
    return false;
  }
  *length_io += result.copied_bytes;
  *total_exact_out = result.total_attempted_bytes_exact;
  *total_out = result.total_attempted_bytes_exact
                   ? result.total_attempted_bytes
                   : 0u;
  *lost_out = result.lost_output;
  return true;
}

static bool write_all(int fd, const uint8_t *bytes, size_t length) {
  size_t offset = 0u;
  while (offset < length) {
    ssize_t count = write(fd, bytes + offset, length - offset);
    if (count < 0 && errno == EINTR) {
      continue;
    }
    if (count <= 0) {
      return false;
    }
    offset += (size_t)count;
  }
  return true;
}

#ifdef T64_REAL_RUNNER_TESTING
static bool write_report_missing_log_sha256(const t64_real_result *result,
                                            int fd) {
  static const char field_name[] = "\"log_sha256\":";
  char report[T64_REAL_RESULT_MAX_BYTES + 1u];
  size_t length = 0u;
  char *field;
  char *value_end;
  size_t field_offset;
  size_t removed_bytes;

  if (!t64_real_result_encode(result, report, sizeof report - 1u, &length) ||
      length >= sizeof report) {
    return false;
  }
  report[length] = '\0';
  field = strstr(report, field_name);
  if (field == NULL) {
    return false;
  }
  value_end = strchr(field + sizeof field_name - 1u, ',');
  if (value_end == NULL) {
    return false;
  }
  field_offset = (size_t)(field - report);
  removed_bytes = (size_t)(value_end + 1u - field);
  memmove(field, value_end + 1u, length - field_offset - removed_bytes);
  length -= removed_bytes;
  return write_all(fd, (const uint8_t *)report, length);
}
#endif

static void set_prelaunch_result(t64_real_result *result, const char *detail,
                                 const char *stop_kind) {
  (void)memset(result, 0, sizeof *result);
  result->prelaunch = true;
  result->guest_stop_kind[0] = '\0';
  (void)snprintf(result->guest_stop_kind, sizeof result->guest_stop_kind,
                 "%s", stop_kind);
  (void)snprintf(result->outcome, sizeof result->outcome, "harness-error");
  (void)snprintf(result->detail, sizeof result->detail, "%s", detail);
}

static int emit_prelaunch(const char *detail, const char *stop_kind,
                          uint64_t bound_tick, int exit_code) {
  t64_real_result result;
  set_prelaunch_result(&result, detail, stop_kind);
  result.bound_tick = bound_tick;
  if (!t64_real_result_write_fd(&result, STDOUT_FILENO)) {
    return 2;
  }
  return exit_code;
}

static bool valid_build_identity(const char *build_id) {
  const char prefix[] = "t64-build-v1-";
  size_t i;
  if (build_id == NULL || strlen(build_id) != sizeof prefix - 1u + 64u ||
      memcmp(build_id, prefix, sizeof prefix - 1u) != 0) {
    return false;
  }
  for (i = sizeof prefix - 1u; build_id[i] != '\0'; i++) {
    if (!((build_id[i] >= '0' && build_id[i] <= '9') ||
          (build_id[i] >= 'a' && build_id[i] <= 'f'))) {
      return false;
    }
  }
  return true;
}

static bool valid_source_revision(const char *revision) {
  size_t i;
  if (revision == NULL || strlen(revision) != 40u) {
    return false;
  }
  for (i = 0u; revision[i] != '\0'; i++) {
    if (!((revision[i] >= '0' && revision[i] <= '9') ||
          (revision[i] >= 'a' && revision[i] <= 'f'))) {
      return false;
    }
  }
  return true;
}

static bool initialize_launched_result(t64_real_result *result,
                                       const t64_profile_descriptor *profile,
                                       const t64_real_fixture *fixture,
                                       const char *fixture_sha,
                                       const char *input_sha) {
  uint8_t profile_digest[T64_DIGEST_SIZE];
  char profile_hex[T64_SHA256_HEX_SIZE];
  const char *build_id = t64_build_identity();
  const char *source_revision = t64_source_revision();
  char asset_hex[T64_SHA256_HEX_SIZE];
  char payload_hex[T64_SHA256_HEX_SIZE];

  if (profile == NULL || fixture == NULL || !valid_build_identity(build_id) ||
      !valid_source_revision(source_revision) ||
      t64_profile_hash(profile, profile_digest) != T64_STATUS_OK) {
    return false;
  }
  t64_sha256_hex(profile_digest, profile_hex);
  t64_sha256_hex(profile->asset_sha256, asset_hex);
  t64_sha256_hex(profile->payload_sha256, payload_hex);
  if (strcmp(profile->profile_id, fixture->profile_id) != 0 ||
      strcmp(profile_hex, fixture->profile_sha256) != 0 ||
      strcmp(asset_hex, T64_REAL_EXPECTED_ASSET_SHA256) != 0 ||
      strcmp(payload_hex, T64_REAL_EXPECTED_PAYLOAD_SHA256) != 0) {
    return false;
  }

  (void)memset(result, 0, sizeof *result);
  (void)snprintf(result->build_id, sizeof result->build_id, "%s", build_id);
  (void)snprintf(result->source_revision, sizeof result->source_revision, "%s",
                 source_revision);
  (void)snprintf(result->profile_id, sizeof result->profile_id, "%s",
                 profile->profile_id);
  (void)snprintf(result->profile_digest, sizeof result->profile_digest, "%s",
                 profile_hex);
  (void)snprintf(result->fixture_id, sizeof result->fixture_id, "%s",
                 fixture->id);
  (void)snprintf(result->fixture_sha256, sizeof result->fixture_sha256, "%s",
                 fixture_sha);
  (void)snprintf(result->ipl3_sha256, sizeof result->ipl3_sha256, "%s",
                 asset_hex);
  (void)snprintf(result->ipl3_payload_sha256,
                 sizeof result->ipl3_payload_sha256, "%s", payload_hex);
  (void)snprintf(result->input_digest, sizeof result->input_digest, "%s",
                 input_sha);
  result->has_input_digest = true;
  result->has_log_sha256 = false;
  result->has_state_digest = false;
  result->bound_tick = 0u;
  (void)snprintf(result->guest_stop_kind, sizeof result->guest_stop_kind,
                 "host-error");
  (void)snprintf(result->outcome, sizeof result->outcome, "harness-error");
  (void)snprintf(result->detail, sizeof result->detail, "host-error");
  return true;
}

static void set_digest(char output[T64_REAL_RESULT_HEX_SIZE],
                       const uint8_t digest[T64_DIGEST_SIZE]) {
  t64_sha256_hex(digest, output);
}

#ifdef T64_REAL_RUNNER_TESTING
/* The child write limit the supervisor sets is the declared maximum (or the
 * report cap) plus this slack; the exact and over faults write to that limit
 * and one byte beyond it (K9). */
#define T64_REAL_TEST_FSIZE_SLACK UINT64_C(65536)

static bool write_fill(int fd, uint64_t total) {
  uint8_t chunk[4096];
  (void)memset(chunk, 0xa5, sizeof chunk);
  while (total > 0u) {
    size_t length = total > sizeof chunk ? sizeof chunk : (size_t)total;
    ssize_t count = write(fd, chunk, length);
    if (count < 0 && errno == EINTR) continue;
    if (count <= 0) return false;
    total -= (uint64_t)count;
  }
  return true;
}

/* Writes raw bytes through the staged descriptor so the publisher's own cap
 * cannot mask the kernel backstop. The exact fault stops at the limit and
 * removes the stage; the over fault is ended by the kernel before it returns
 * and leaves the private stage in place. */
static bool artifact_write_limit_fault(const char *directory,
                                       uint64_t byte_cap, uint64_t total) {
  t64_artifact_publisher *publisher;
  const char *error = NULL;
  bool ok;
  publisher = t64_artifact_publisher_open(directory, "probe.sta", byte_cap,
                                          &error);
  if (publisher == NULL) return false;
  ok = write_fill(t64_artifact_publisher_stage_fd_for_test(publisher), total);
  t64_artifact_publisher_abort(publisher);
  t64_artifact_publisher_destroy(publisher);
  return ok;
}

/* Rewrites the capture descriptor from the start with `total` bytes. */
static bool capture_write_limit_fault(uint64_t total) {
  if (lseek(STDERR_FILENO, 0, SEEK_SET) < 0) return false;
  return write_fill(STDERR_FILENO, total);
}

/* Test twin only (K9): after a guest pass, publish probe.sta of exactly the
 * declared maximum with byte i equal to (i * 7 + 3) modulo 256. The production
 * runner publishes through the same publisher (a state export, a save export, a
 * replay record or a replay report, plans 09-05, 09-07 and 09-08); this probe is
 * the exact-size fault used by the file-size controls. */
static bool publish_probe_artifact(const char *directory,
                                   uint64_t byte_cap) {
  t64_artifact_publisher *publisher;
  uint8_t chunk[4096];
  uint64_t offset = 0u;
  bool ok = true;
  const char *error = NULL;
  publisher = t64_artifact_publisher_open(directory, "probe.sta", byte_cap,
                                          &error);
  if (publisher == NULL) return false;
  while (ok && offset < byte_cap) {
    size_t length = sizeof chunk;
    size_t i;
    if ((uint64_t)length > byte_cap - offset) {
      length = (size_t)(byte_cap - offset);
    }
    for (i = 0u; i < length; i++) {
      chunk[i] = (uint8_t)(((offset + (uint64_t)i) * 7u + 3u) & 0xffu);
    }
    ok = t64_artifact_publisher_write(publisher, chunk, length);
    offset += (uint64_t)length;
  }
  ok = ok && t64_artifact_publisher_finalize(publisher);
  if (!ok) t64_artifact_publisher_abort(publisher);
  t64_artifact_publisher_destroy(publisher);
  return ok;
}
#endif

/* Replay report helpers (plan 09-07). */
static void report_init(t64_replay_report *report, t64_replay_result result,
                        t64_replay_detail detail, const char *field,
                        const t64_replay *replay) {
  memset(report, 0, sizeof *report);
  report->result = result;
  report->detail = detail;
  (void)snprintf(report->field, sizeof report->field, "%s", field);
  if (replay != NULL) {
    report->has_replay_sha256 = true;
    memcpy(report->replay_sha256, t64_replay_sha256(replay),
           T64_DIGEST_SIZE);
  }
}

/* Encodes the report and publishes it through the open publisher. */
static bool publish_report(t64_artifact_publisher *publisher,
                           const t64_replay_report *report) {
  uint8_t bytes[T64_REPLAY_REPORT_MAX_BYTES + 1u];
  size_t length = 0u;
  return t64_replay_report_encode(report, bytes, sizeof bytes, &length) ==
             T64_REPLAY_REPORT_OK &&
         length <= T64_REPLAY_REPORT_MAX_BYTES &&
         t64_artifact_publisher_write(publisher, bytes, length) &&
         t64_artifact_publisher_finalize(publisher);
}

static bool leaf_extension_is(const char *leaf, const char *extension) {
  const char *dot = leaf == NULL ? NULL : strrchr(leaf, '.');
  return dot != NULL && dot != leaf && strcmp(dot + 1, extension) == 0;
}

/* The state request against the profile (plan 10-15, CORE-06): the format
 * string is paired with the profile's state serialization version. An export is
 * admitted only as (25, T64_STATE_CONTAINER_FORMAT), (26,
 * T64_STATE_CONTAINER_FORMAT_V2) or (27, T64_STATE_CONTAINER_FORMAT_V3); an
 * import is admitted for 25 only, because the runner has no state-26 or
 * state-27 import path (those imports are proven at core level).
 * A request without an export leaf or an import descriptor is always admitted.
 * The option parser has already restricted the string to the closed set, so a
 * state-24 profile, a 25/v2 pair and a 26/v1 pair all end here. */
static bool state_request_admitted(const state_request *state,
                                   uint32_t state_serialization_version) {
  if (state->import_fd >= 0 && state_serialization_version != 25u) return false;
  if (state->leaf == NULL) return true;
  if (state->format == NULL) return false;
  if (state_serialization_version == 25u) {
    return strcmp(state->format, T64_STATE_CONTAINER_FORMAT) == 0;
  }
  if (state_serialization_version == 26u) {
    return strcmp(state->format, T64_STATE_CONTAINER_FORMAT_V2) == 0;
  }
  if (state_serialization_version == 27u) {
    return strcmp(state->format, T64_STATE_CONTAINER_FORMAT_V3) == 0;
  }
  return false;
}

static int run_real(int fixture_fd, int input_fd, const char *requested_profile,
                    uint64_t guest_ticks, uint64_t advance_step,
                    int video_observation_fd, int audio_observation_fd,
                    const char *raw_capture_dir,
                    uint64_t raw_capture_max_bytes,
                    const char *artifact_dir,
                    uint64_t artifact_max_bytes,
                    const save_request *save,
                    const replay_request *replay,
                    const state_request *state) {
  static const t64_host_allocator allocator =
      T64_HOST_ALLOCATOR_INIT(allocator_allocate, allocator_release, NULL);
  owned_bytes fixture = {0};
  owned_bytes input = {0};
  t64_input_schedule *schedule = NULL;
  t64_input_error input_error;
  const t64_profile_descriptor *profile = NULL;
  const t64_real_fixture *fixture_identity = NULL;
  t64_machine *machine = NULL;
  t64_raw_capture *raw_capture = NULL;
  t64_artifact_publisher *save_publisher = NULL;
  t64_artifact_publisher *replay_publisher = NULL;
  t64_artifact_publisher *state_publisher = NULL;
  t64_replay_recorder *recorder = NULL;
  bool recorder_ended = false;
  owned_bytes replay_bytes = {0};
  t64_replay *play_replay = NULL;
  t64_replay_player *player = NULL;
  t64_replay_report replay_report;
  bool replay_report_ready = false;
  const bool playing = replay->report_leaf != NULL;
  t64_real_result result;
  trace_observation observations = {0};
  uint8_t output[T64_REAL_OUTPUT_CAPACITY] = {0};
  uint8_t *video_scratch = NULL;
  size_t output_length = 0u;
  uint64_t output_total = 0u;
  bool output_lost = false;
  bool output_total_exact = true;
  uint64_t current_tick = 0u;
  uint64_t resource_yields = 0u;
  t64_stop_result stop = T64_STOP_RESULT_INIT_WITH(UINT32_MAX, UINT64_MAX);
  t64_cpu_stop_detail stop_detail = T64_CPU_STOP_DETAIL_INIT;
  stop_detail.retired_instructions = UINT64_MAX;
  stop_detail.pc = UINT32_MAX;
  stop_detail.opcode = UINT32_MAX;
  t64_status status;
  int exit_code = 0;
  char input_digest[T64_SHA256_HEX_SIZE];
  uint8_t state_digest[T64_DIGEST_SIZE];
  uint8_t content_digest[T64_DIGEST_SIZE];
  char output_digest[T64_SHA256_HEX_SIZE];
  char content_digest_hex[T64_SHA256_HEX_SIZE];
  bool qualified_completion;

  if (!read_snapshot(fixture_fd, T64_REAL_FIXTURE_MAX_BYTES, 0u, &fixture)) {
    exit_code = emit_prelaunch("refusal", "refused", guest_ticks, 0);
    goto cleanup;
  }
  fixture_identity = t64_real_fixture_find_bytes(fixture.length,
                                                 fixture.sha256_hex);
#ifdef T64_ENABLE_PHASE17_LOCAL
  if (fixture_identity != NULL &&
      strcmp(fixture_identity->id, "phase16-libdragon-guest") == 0) {
    exit_code = emit_prelaunch("refusal", "refused", guest_ticks, 0);
    goto cleanup;
  }
#endif
  if (fixture_identity == NULL ||
      guest_ticks > t64_real_fixture_tick_cap(fixture_identity)) {
    exit_code = emit_prelaunch("refusal", "refused", guest_ticks, 0);
    goto cleanup;
  }
  if (!read_snapshot(input_fd, T64_INPUT_MAX_BYTES, 0u, &input)) {
    exit_code = emit_prelaunch("refusal", "refused", guest_ticks, 0);
    goto cleanup;
  }
  if (t64_input_parse(input.bytes, input.length, &schedule, &input_error) !=
      T64_INPUT_OK) {
    exit_code = emit_prelaunch("refusal", "refused", guest_ticks, 0);
    goto cleanup;
  }
  {
    size_t canonical_length = 0u;
    const uint8_t *canonical =
        t64_input_schedule_canonical_json(schedule, &canonical_length);
    if (canonical == NULL ||
        !digest_hex(canonical, canonical_length, input_digest)) {
      exit_code = emit_prelaunch("refusal", "refused", guest_ticks, 0);
      goto cleanup;
    }
  }
  if (strcmp(requested_profile, fixture_identity->profile_id) != 0 ||
      t64_profile_lookup(fixture_identity->profile_id, &profile) !=
          T64_STATUS_OK ||
      profile == NULL ||
      !bytes_equal_hex(fixture.bytes + 0x40u, 4032u,
                       T64_REAL_EXPECTED_PAYLOAD_SHA256)) {
    exit_code = emit_prelaunch("refusal", "refused", guest_ticks, 0);
    goto cleanup;
  }
  if (!state_request_admitted(state, profile->state_serialization_version)) {
    /* The format string is paired with the profile (plan 10-15, CORE-06): a
     * state export is admitted for state serialization version 25 with the v1
     * string and for 26 with the v2 string; a state import stays defined for
     * 25 only (the v26 import is proven at core level). Every other pair, a
     * state-24 profile included, is the existing prelaunch refusal, guest tick
     * 0. */
    exit_code = emit_prelaunch("refusal", "refused", guest_ticks, 0);
    goto cleanup;
  }
  {
    size_t i;
    t64_input_event event;
    for (i = 0u; i < t64_input_schedule_event_count(schedule); i++) {
      if (!t64_input_schedule_event(schedule, i, &event) ||
          event.tick > guest_ticks) {
        exit_code = emit_prelaunch("refusal", "refused", guest_ticks, 0);
        goto cleanup;
      }
    }
  }
  if (artifact_dir != NULL) {
    /* The directory is checked and the host's no-replace rename probed before
     * the guest starts; a refusal here is the existing prelaunch refusal. */
    const char *artifact_error = NULL;
#ifdef T64_REAL_RUNNER_TESTING
    t64_artifact_preflight_set_sync_fault_for_test(
        test_fault_is("artifact-sync-preflight"));
#endif
    if (!t64_artifact_preflight(artifact_dir, &artifact_error)) {
      exit_code = emit_prelaunch("refusal", "refused", guest_ticks, 0);
      goto cleanup;
    }
  }
  if (replay->record_leaf != NULL || playing) {
    /* Record and play (plan 09-07): the checkpoint interval is a positive
     * multiple of the slice and not above the bound; the publisher is opened
     * before the guest starts so a bad leaf or directory ends the run at tick
     * 0. Play publishes the report (a private single file) in every ending. */
    const char *publisher_error = NULL;
    if (replay->record_leaf != NULL &&
        (replay->interval < T64_REPLAY_MIN_INTERVAL ||
         replay->interval % T64_REAL_TRACE_STEP != 0u ||
         replay->interval > guest_ticks ||
         !leaf_extension_is(replay->record_leaf, "rpl"))) {
      exit_code = emit_prelaunch("refusal", "refused", guest_ticks, 0);
      goto cleanup;
    }
    if (playing && !leaf_extension_is(replay->report_leaf, "rpr")) {
      exit_code = emit_prelaunch("refusal", "refused", guest_ticks, 0);
      goto cleanup;
    }
    replay_publisher = t64_artifact_publisher_open(
        artifact_dir,
        replay->record_leaf != NULL ? replay->record_leaf : replay->report_leaf,
        replay->record_leaf != NULL ? artifact_max_bytes
                                    : (uint64_t)T64_REPLAY_REPORT_MAX_BYTES,
        &publisher_error);
    if (replay_publisher == NULL) {
      exit_code = emit_prelaunch("refusal", "refused", guest_ticks, 0);
      goto cleanup;
    }
  }
  if (playing) {
    /* The verified replay snapshot is parsed before the guest starts; a refusal
     * publishes a refused report and ends in the prelaunch refusal. */
    t64_replay_error parse_error;
    t64_replay_detail refusal = T64_REPLAY_DETAIL_ARTIFACT_INVALID;
    bool refused = !read_snapshot(replay->play_fd, T64_REPLAY_MAX_BYTES, 0u,
                                  &replay_bytes) ||
                   t64_replay_parse(replay_bytes.bytes, replay_bytes.length,
                                    &play_replay, &parse_error) !=
                       T64_REPLAY_OK;
    if (!refused && t64_input_schedule_event_count(schedule) != 0u) {
      /* The replay supplies every input: a schedule with events is refused. */
      refused = true;
      refusal = T64_REPLAY_DETAIL_INPUT_REFUSED;
    }
    if (!refused) {
      t64_replay_op end_op;
      refused = !t64_replay_op_get(play_replay,
                                   t64_replay_op_count(play_replay) - 1u,
                                   &end_op) ||
                end_op.at > guest_ticks;
    }
    if (refused) {
      report_init(&replay_report, T64_REPLAY_RESULT_REFUSED, refusal,
                  T64_REPLAY_FIELD_NONE, play_replay);
      (void)publish_report(replay_publisher, &replay_report);
      exit_code = emit_prelaunch("refusal", "refused", guest_ticks, 0);
      goto cleanup;
    }
  }
  if (!initialize_launched_result(&result, profile, fixture_identity,
                                  fixture.sha256_hex,
                                  input_digest)) {
    exit_code = emit_prelaunch("refusal", "refused", guest_ticks, 0);
    goto cleanup;
  }
  result.bound_tick = guest_ticks;
  status = t64_machine_create(
               &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(
                   &allocator, profile),
               &machine);
  if (status != T64_STATUS_OK || machine == NULL) {
    exit_code = emit_prelaunch("refusal", "refused", guest_ticks, 0);
    goto cleanup;
  }
  status = t64_machine_trace_set_enabled(machine, true);
  if (status != T64_STATUS_OK) {
    exit_code = emit_prelaunch("refusal", "refused", guest_ticks, 0);
    goto cleanup;
  }
  video_scratch = (uint8_t *)malloc(T64_REAL_VIDEO_MAX_BYTES);
  if (video_scratch == NULL) {
    exit_code = emit_prelaunch("refusal", "refused", guest_ticks, 0);
    goto cleanup;
  }
  status = t64_machine_admit_rom(machine, fixture.bytes, fixture.length);
  if (status != T64_STATUS_OK) {
    exit_code = emit_prelaunch("refusal", "refused", guest_ticks, 0);
    goto cleanup;
  }
  if (t64_machine_content_digest(machine, content_digest) != T64_STATUS_OK) {
    (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                   "host-error");
    (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
    (void)snprintf(result.detail, sizeof result.detail, "host-error");
    goto finalize;
  }
  t64_sha256_hex(content_digest, content_digest_hex);
  if (strcmp(content_digest_hex, fixture.sha256_hex) != 0) {
    (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                   "host-error");
    (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
    (void)snprintf(result.detail, sizeof result.detail, "host-error");
    goto finalize;
  }
  if (state->import_fd >= 0) {
    /* State import (plan 09-09): the verified snapshot is read with its exact
     * size from the inherited descriptor (the child never opens the caller
     * path) and imported after admission and before any advance. A refusal
     * writes the closed reason name once to the diagnostic stream, never blob
     * bytes or the path, and ends in the existing prelaunch refusal. */
    owned_bytes state_image = {0};
    t64_state_import_report import_report = T64_STATE_IMPORT_REPORT_INIT;
    bool imported = false;
    uint64_t imported_tick = 0u;
    if (read_snapshot(state->import_fd, (size_t)T64_VERIFIED_HARNESS_MAX_BYTES,
                      0u, &state_image)) {
      imported = t64_machine_state_import(machine, state_image.bytes,
                                          state_image.length, 0u,
                                          &import_report) == T64_STATUS_OK;
      if (imported) {
        /* The container header carries the guest tick of the state (the
         * importer cross-checked it with the machine core section): the loop
         * resumes from there. A state past the bound is the existing prelaunch
         * refusal, before any advance. */
        size_t at;
        for (at = 0u; at < 8u; at++) {
          imported_tick = (imported_tick << 8) | state_image.bytes[0x68u + at];
        }
        if (imported_tick > guest_ticks) {
          imported = false;
          (void)fprintf(stderr, "state-import refused: tick-above-bound\n");
        } else {
          current_tick = imported_tick;
        }
      } else {
        (void)fprintf(stderr, "state-import refused: %s\n",
                      state_import_reason_name(import_report.reason));
      }
    } else {
      (void)fprintf(stderr, "state-import refused: unreadable\n");
    }
    free(state_image.bytes);
    if (!imported) {
      exit_code = emit_prelaunch("refusal", "refused", guest_ticks, 0);
      goto cleanup;
    }
  }
  if (save->requested) {
    /* The device must be the requested kind (refused before the guest starts
     * with the existing admission-refusal path), then the verified import
     * descriptor is read with its exact size and imported in the named
     * format. The result record and the log never carry save bytes. */
    t64_save_info save_info = T64_SAVE_INFO_INIT;
    owned_bytes save_image = {0};
    bool save_ok = t64_machine_save_info(machine, save->kind, &save_info) ==
                       T64_STATUS_OK &&
                   save_info.size_bytes == save->kind_size;
    if (save_ok && save->import_fd >= 0) {
      save_ok = read_snapshot(save->import_fd, save->kind_size,
                              save->kind_size, &save_image) &&
                t64_machine_save_import(machine, save->kind, save->format,
                                        save_image.bytes,
                                        save_image.length) == T64_STATUS_OK;
    }
    free(save_image.bytes);
    if (!save_ok) {
      exit_code = emit_prelaunch("refusal", "refused", guest_ticks, 0);
      goto cleanup;
    }
  }
  if (save->export_leaf != NULL) {
    /* The publisher is opened before the guest runs (cap = the kind size) so
     * a bad leaf or directory ends the run with the publisher's own error
     * name; nothing is published unless the outcome is pass. */
    const char *publisher_error = NULL;
    save_publisher = t64_artifact_publisher_open(
        artifact_dir, save->export_leaf, (uint64_t)save->kind_size,
        &publisher_error);
    if (save_publisher == NULL) {
      (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                     "host-error");
      (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
      (void)snprintf(result.detail, sizeof result.detail, "%s",
                     publisher_error == NULL ? "host-error"
                                             : publisher_error);
      goto finalize;
    }
  }
  if (state->leaf != NULL) {
    /* The publisher is opened before the guest runs (cap = the artifact
     * maximum) so a leaf that is not a .sta file, an occupied target or any
     * publisher refusal ends the run at guest tick 0 with the closed detail
     * state-export-open; nothing is published unless the guest completes. */
    const char *publisher_error = NULL;
    if (leaf_extension_is(state->leaf, "sta")) {
      state_publisher = t64_artifact_publisher_open(
          artifact_dir, state->leaf, artifact_max_bytes, &publisher_error);
    }
    if (state_publisher == NULL) {
      (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                     "host-error");
      (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
      (void)snprintf(result.detail, sizeof result.detail,
                     "state-export-open");
      goto finalize;
    }
#ifdef T64_REAL_RUNNER_TESTING
    if (test_fault_is("artifact-sync-after-rename")) {
      t64_artifact_publisher_set_sync_faults_for_test(
          state_publisher, T64_ARTIFACT_FAULT_SYNC_AFTER_RENAME);
    }
#endif
  }
  if (playing) {
    /* Identity binding before any guest advance: profile, build, content and
     * save_init of the live machine must equal the recorded header. */
    t64_replay_live_identity live;
    const char *mismatch_field = T64_REPLAY_FIELD_NONE;
    t64_replay_bind_status bound;
    if (!t64_replay_live_identity_compose(machine, &live)) {
      (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                     "host-error");
      (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
      (void)snprintf(result.detail, sizeof result.detail, "host-error");
      goto finalize;
    }
    bound = t64_replay_bind(t64_replay_header_get(play_replay), &live,
                            &mismatch_field);
    if (bound != T64_REPLAY_BIND_OK) {
      report_init(&replay_report, T64_REPLAY_RESULT_IDENTITY_MISMATCH,
                  T64_REPLAY_DETAIL_NONE, mismatch_field, play_replay);
      (void)publish_report(replay_publisher, &replay_report);
      exit_code = emit_prelaunch("refusal", "refused", guest_ticks, 0);
      goto cleanup;
    }
    player = t64_replay_player_create(play_replay);
    if (player == NULL) {
      (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                     "host-error");
      (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
      (void)snprintf(result.detail, sizeof result.detail, "host-error");
      goto finalize;
    }
  }
  if (replay->record_leaf != NULL) {
    /* The header is composed from the live identity of the admitted machine:
     * no host path, time or user name enters the replay. */
    t64_replay_header header;
    memset(&header, 0, sizeof header);
    if (!t64_replay_live_identity_compose(machine, &header.identity) ||
        strlen(t64_source_revision()) != 40u) {
      (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                     "host-error");
      (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
      (void)snprintf(result.detail, sizeof result.detail, "host-error");
      goto finalize;
    }
    (void)snprintf(header.source_revision, sizeof header.source_revision, "%s",
                   t64_source_revision());
    recorder = t64_replay_recorder_create(&header, NULL);
    if (recorder == NULL) {
      (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                     "host-error");
      (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
      (void)snprintf(result.detail, sizeof result.detail, "host-error");
      goto finalize;
    }
  }
  if (raw_capture_dir != NULL) {
    t64_raw_capture_identity identity;
    const char *capture_error = NULL;
    size_t content_size = 0u;
    memset(&identity, 0, sizeof identity);
    if (t64_machine_rom_size(machine, &content_size) != T64_STATUS_OK) {
      (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                     "host-error");
      (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
      (void)snprintf(result.detail, sizeof result.detail, "capture-content-size");
      goto finalize;
    }
    identity.profile_id = profile->profile_id;
    identity.profile_sha256 = result.profile_digest;
    identity.descriptor_version = profile->descriptor_version;
    identity.machine_model_version = profile->machine_model_version;
    identity.state_serialization_version =
        profile->state_serialization_version;
    identity.core_build_id = t64_build_identity();
    identity.runner_build_id = T64_RUNNER_BUILD_ID;
    identity.source_revision = t64_source_revision();
    identity.content_sha256 = content_digest_hex;
    identity.content_size = (uint64_t)content_size;
    identity.fixture_id = fixture_identity->id;
    identity.fixture_sha256 = fixture.sha256_hex;
    identity.fixture_size = (uint64_t)fixture.length;
    identity.input_file_sha256 = input.sha256_hex;
    identity.input_digest = input_digest;
    identity.input_size = (uint64_t)input.length;
    raw_capture = t64_raw_capture_open(raw_capture_dir,
                                       raw_capture_max_bytes, &identity,
                                       &capture_error);
    if (raw_capture == NULL) {
      (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                     "host-error");
      (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
      (void)snprintf(result.detail, sizeof result.detail, "%s",
                     capture_error == NULL ? "capture-open" : capture_error);
      goto finalize;
    }
  }
  observations.result = &result;
  observations.audio.magic = T64_AUDIO_OBSERVATION_MAGIC;
  observations.audio.version = T64_AUDIO_OBSERVATION_VERSION;
  if (!drain_trace(machine, &observations)) {
    (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                   "host-error");
    (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
    (void)snprintf(result.detail, sizeof result.detail, "host-error");
    goto finalize;
  }
  {
    size_t i;
    t64_input_event event;
    for (i = 0u; i < t64_input_schedule_event_count(schedule); i++) {
      if (!t64_input_schedule_event(schedule, i, &event) ||
          (recorder != NULL
               ? t64_replay_recorder_queue_input(
                     recorder, machine, 0u, event.tick, event.port,
                     event.buttons, event.axis_x, event.axis_y)
               : t64_machine_queue_input(machine, event.tick, event.port,
                                         event.buttons, event.axis_x,
                                         event.axis_y)) != T64_STATUS_OK) {
        (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                       "host-error");
        (void)snprintf(result.outcome, sizeof result.outcome,
                       "harness-error");
        (void)snprintf(result.detail, sizeof result.detail, "host-error");
        goto finalize;
      }
    }
  }

  if (player != NULL) {
    /* Play: every op at tick 0 is applied before the first advance. */
    const t64_replay_step_result applied = t64_replay_player_step(
        player, machine, 0u, T64_REPLAY_STOP_NONE, &replay_report);
    if (applied != T64_REPLAY_STEP_CONTINUE) {
      replay_report_ready = true;
      (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                     "host-error");
      (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
      (void)snprintf(result.detail, sizeof result.detail, "host-error");
      goto finalize;
    }
  }
  while (current_tick < guest_ticks) {
    uint64_t target =
        guest_ticks - current_tick > advance_step
            ? current_tick + advance_step
            : guest_ticks;
    if (player != NULL) {
      /* Op-aligned stops: never advance past the next op of the replay. */
      const uint64_t next_op = t64_replay_player_next_at(player);
      if (next_op > current_tick && next_op < target) target = next_op;
    }
    if (recorder != NULL) {
      /* Op-aligned stops: never advance past the next checkpoint tick. */
      const uint64_t next_checkpoint =
          (current_tick / replay->interval + 1u) * replay->interval;
      if (next_checkpoint < target) target = next_checkpoint;
    }
    for (;;) {
      uint64_t before_records = observations.trace_records;
      uint64_t before_tick = current_tick;
      uint32_t before_audio_packets =
          raw_capture == NULL
              ? observations.audio.packet_count
              : (uint32_t)t64_raw_capture_audio_count(raw_capture);
      uint32_t before_video_packets = observations.video.packets_drained;
      status = t64_machine_advance(
          machine,
          &(t64_stop_request)T64_STOP_REQUEST_INIT(T64_STOP_GUEST_TICK, target),
          &stop);
      if (status != T64_STATUS_OK || stop.tick < current_tick ||
          stop.tick > target) {
        (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                       "host-error");
        (void)snprintf(result.outcome, sizeof result.outcome,
                       "harness-error");
        (void)snprintf(result.detail, sizeof result.detail,
                       "advance-invalid");
        goto finalize;
      }
      if (!drain_trace(machine, &observations)) {
        (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                       "host-error");
        (void)snprintf(result.outcome, sizeof result.outcome,
                       "harness-error");
        (void)snprintf(result.detail, sizeof result.detail, "trace-drain-error");
        goto finalize;
      }
      if (!drain_output(machine, output, &output_length, &output_total,
                        &output_lost, &output_total_exact)) {
        (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                       "host-error");
        (void)snprintf(result.outcome, sizeof result.outcome,
                       "harness-error");
        (void)snprintf(result.detail, sizeof result.detail, "output-drain-error");
        goto finalize;
      }
      if (!drain_audio(machine, &observations, raw_capture)) {
        (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                       "host-error");
        (void)snprintf(result.outcome, sizeof result.outcome,
                       "harness-error");
        (void)snprintf(result.detail, sizeof result.detail, "%s",
                       raw_capture == NULL
                           ? "audio-drain-error"
                           : t64_raw_capture_error(raw_capture));
        goto finalize;
      }
      if (!drain_video(machine, &observations, video_scratch,
                       T64_REAL_VIDEO_MAX_BYTES, raw_capture)) {
        (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                       "host-error");
        (void)snprintf(result.outcome, sizeof result.outcome,
                       "harness-error");
        (void)snprintf(result.detail, sizeof result.detail, "%s",
                       raw_capture == NULL
                           ? "video-drain-error"
                           : t64_raw_capture_error(raw_capture));
        goto finalize;
      }
      current_tick = stop.tick;
      if (!output_total_exact) {
        (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                       "host-error");
        (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
        (void)snprintf(result.detail, sizeof result.detail, "host-error");
        goto finalize;
      }
      if (output_lost) {
        (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                       "output-overflow");
        (void)snprintf(result.outcome, sizeof result.outcome,
                       "harness-error");
        (void)snprintf(result.detail, sizeof result.detail, "output-overflow");
        goto finalize;
      }
      if (stop.reason == T64_STOP_REASON_RESOURCE_LIMIT) {
        const bool made_progress =
            stop.tick > before_tick ||
            observations.trace_records > before_records ||
            observations.audio.packet_count > before_audio_packets ||
            observations.video.packets_drained > before_video_packets;
        resource_yields++;
        if (observations.audio.yield_count <
            T64_AUDIO_OBSERVATION_MAX_YIELDS) {
          t64_audio_yield_observation *yield =
              &observations.audio.yields[
                  observations.audio.yield_count++];
          yield->target_tick = target;
          yield->before_tick = before_tick;
          yield->reached_tick = stop.tick;
          yield->video_before = before_video_packets;
          yield->video_after = observations.video.packets_drained;
          yield->audio_before = before_audio_packets;
          yield->audio_after = observations.audio.packet_count;
        } else {
          observations.audio.trace_overflow = 1u;
        }
        if (resource_yields > T64_REAL_MAX_RESOURCE_YIELDS || !made_progress) {
          (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                         "host-error");
          (void)snprintf(result.outcome, sizeof result.outcome,
                         "harness-error");
          (void)snprintf(result.detail, sizeof result.detail, "%s",
                         resource_yields > T64_REAL_MAX_RESOURCE_YIELDS
                             ? "resource-yield-limit"
                             : "resource-yield-no-progress");
          goto finalize;
        }
        continue;
      }
      break;
    }
    if (player != NULL) {
      /* Play: the ops of the completed tick, then the terminal comparison. */
      t64_replay_stop terminal = T64_REPLAY_STOP_NONE;
      t64_replay_step_result applied = T64_REPLAY_STEP_CONTINUE;
      if (stop.reason == T64_STOP_REASON_GUEST_COMPLETION) {
        terminal = T64_REPLAY_STOP_GUEST_COMPLETION;
      } else if (stop.reason == T64_STOP_REASON_BOUND &&
                 current_tick == guest_ticks) {
        terminal = T64_REPLAY_STOP_GUEST_BOUND;
      } else if (stop.reason != T64_STOP_REASON_BOUND) {
        /* Another terminal stop is no recorded end. */
        t64_replay_player_refuse(player, current_tick,
                                 T64_REPLAY_DETAIL_ADVANCE_INVALID,
                                 &replay_report);
        applied = T64_REPLAY_STEP_FAILED;
      }
      if (applied == T64_REPLAY_STEP_CONTINUE &&
          (terminal != T64_REPLAY_STOP_NONE ||
           current_tick == t64_replay_player_next_at(player))) {
        applied = t64_replay_player_step(player, machine, current_tick,
                                         terminal, &replay_report);
      }
      if (applied == T64_REPLAY_STEP_FAILED) {
        replay_report_ready = true;
        (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                       "host-error");
        (void)snprintf(result.outcome, sizeof result.outcome,
                       "harness-error");
        (void)snprintf(result.detail, sizeof result.detail, "host-error");
        goto finalize;
      }
      if (applied == T64_REPLAY_STEP_MATCH) replay_report_ready = true;
    }
    if (stop.reason == T64_STOP_REASON_BOUND) {
      if (current_tick != target) {
        (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                       "host-error");
        (void)snprintf(result.outcome, sizeof result.outcome,
                       "harness-error");
        (void)snprintf(result.detail, sizeof result.detail, "host-error");
        goto finalize;
      }
      if (recorder != NULL && current_tick % replay->interval == 0u &&
          t64_replay_recorder_checkpoint(recorder, machine, current_tick) !=
              T64_REPLAY_OK) {
        (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                       "host-error");
        (void)snprintf(result.outcome, sizeof result.outcome,
                       "harness-error");
        (void)snprintf(result.detail, sizeof result.detail, "host-error");
        goto finalize;
      }
      if (current_tick == guest_ticks) {
        (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                       "guest-bound");
        if (output_length == 0u) {
          (void)snprintf(result.outcome, sizeof result.outcome, "boot-fail");
          (void)snprintf(result.detail, sizeof result.detail, "empty-output");
        } else {
          (void)snprintf(result.outcome, sizeof result.outcome, "timeout");
          (void)snprintf(result.detail, sizeof result.detail, "guest-bound");
        }
        break;
      }
      continue;
    }
    if (stop.reason == T64_STOP_REASON_GUEST_COMPLETION ||
        stop.reason == T64_STOP_REASON_CPU_UNSUPPORTED) {
      if (t64_machine_cpu_stop_detail(machine, &stop_detail) !=
          T64_STATUS_OK ||
          stop_detail.retired_instructions != observations.retired) {
        (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                       "host-error");
        (void)snprintf(result.outcome, sizeof result.outcome,
                       "harness-error");
        (void)snprintf(result.detail, sizeof result.detail, "host-error");
        goto finalize;
      }
      break;
    }
    (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                   "host-error");
    (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
    (void)snprintf(result.detail, sizeof result.detail,
                   "stop-reason-unexpected");
    goto finalize;
  }

  if (recorder != NULL &&
      (stop.reason == T64_STOP_REASON_GUEST_COMPLETION ||
       (stop.reason == T64_STOP_REASON_BOUND &&
        current_tick == guest_ticks))) {
    /* The record ends only at guest-completion or guest-bound. */
    recorder_ended =
        t64_replay_recorder_end(
            recorder, machine, current_tick,
            stop.reason == T64_STOP_REASON_GUEST_COMPLETION
                ? T64_REPLAY_STOP_GUEST_COMPLETION
                : T64_REPLAY_STOP_GUEST_BOUND) == T64_REPLAY_OK;
  }

  if (observations.have_video_packet &&
      !finish_video_observation(machine, &observations)) {
    (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                   "host-error");
    (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
    (void)snprintf(result.detail, sizeof result.detail, "host-error");
    goto finalize;
  }

  if ((stop.reason == T64_STOP_REASON_GUEST_COMPLETION ||
       stop.reason == T64_STOP_REASON_CPU_UNSUPPORTED) &&
      !observations.saw_hello_entry &&
      stop_detail.pc == T64_REAL_HELLO_ENTRY_PC) {
    if (!add_milestone(&result, "hello-entry", stop.tick,
                       T64_REAL_HELLO_ENTRY_PC)) {
      (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                     "host-error");
      (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
      (void)snprintf(result.detail, sizeof result.detail, "host-error");
      goto finalize;
    }
    observations.saw_hello_entry = true;
  }

  if (stop.reason == T64_STOP_REASON_GUEST_COMPLETION) {
    qualified_completion =
        fixture_identity != NULL && fixture_identity->completion_pc != 0u &&
        observations.saw_completion &&
        observations.completion_pc == fixture_identity->completion_pc &&
        observations.completion_opcode == T64_REAL_BREAK_OPCODE &&
        stop_detail.pc == fixture_identity->completion_pc &&
        stop_detail.opcode == T64_REAL_BREAK_OPCODE &&
        observations.saw_ipl3_entry && observations.saw_loader_dma &&
        observations.saw_hello_entry;
    if (qualified_completion &&
        !add_milestone(&result, "hello-completion",
                       observations.completion_tick,
                       observations.completion_pc)) {
      (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                     "host-error");
      (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
      (void)snprintf(result.detail, sizeof result.detail, "host-error");
      goto finalize;
    }
    if (qualified_completion) {
      (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                     "authored-completion");
      if (output_length == 0u) {
        (void)snprintf(result.outcome, sizeof result.outcome, "boot-fail");
        (void)snprintf(result.detail, sizeof result.detail, "empty-output");
      } else if (fixture_identity->pass_eligible &&
                 profile_observations_valid(profile, &observations) &&
                 fixture.sha256_hex[0] != '\0' &&
                 transcript_matches_pin(fixture_identity, output,
                                        output_length)) {
        (void)snprintf(result.outcome, sizeof result.outcome, "pass");
        (void)snprintf(result.detail, sizeof result.detail, "positive-match");
      } else {
        (void)snprintf(result.outcome, sizeof result.outcome, "guest-fail");
        (void)snprintf(result.detail, sizeof result.detail, "wrong-transcript");
      }
    } else {
      (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                     "unsupported-execution");
      (void)snprintf(result.outcome, sizeof result.outcome, "boot-fail");
      (void)snprintf(result.detail, sizeof result.detail,
                     "unsupported-execution");
    }
  } else if (stop.reason == T64_STOP_REASON_CPU_UNSUPPORTED) {
    (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                   "unsupported-execution");
    (void)snprintf(result.outcome, sizeof result.outcome, "boot-fail");
    (void)snprintf(result.detail, sizeof result.detail,
                   "unsupported-execution");
  }

finalize:
  observations.audio.guest_stop_tick = stop.tick;
  observations.audio.guest_stop_reason = stop.reason;
  if (observations.have_video_packet &&
      !finish_video_observation(machine, &observations)) {
    (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                   "host-error");
    (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
    (void)snprintf(result.detail, sizeof result.detail, "host-error");
  }
  result.guest_tick = stop.tick <= guest_ticks ? stop.tick : current_tick;
  result.instruction_count = observations.retired;
  if (!output_total_exact ||
      (output_total != (uint64_t)output_length &&
       strcmp(result.detail, "output-overflow") != 0)) {
    /* The log of this run is unknown, not a verified capture: a saturated
     * attempted-byte total is a lower bound, not an exact count, and a resumed
     * run whose imported observer state leaves the machine's attempted total
     * above the bytes this run drained (a state exported after the log was
     * drained, for example the runner's own published state) has a partial
     * capture that disagrees with its own total. Publish neither the saturated
     * or disagreeing value nor the partial capture as a verified log: both
     * counts zero and no digest, the closed unknown-log form the checker and
     * the supervisor accept. Zero asserts nothing about what the guest
     * emitted. */
    output_length = 0u;
    output_total = 0u;
    result.has_log_sha256 = false;
    result.log_bytes = 0u;
    result.log_bytes_total = 0u;
    (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                   "host-error");
    (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
    (void)snprintf(result.detail, sizeof result.detail, "host-error");
  } else {
    result.log_bytes = (uint64_t)output_length;
    result.log_bytes_total = output_total;
    if (result.log_bytes == result.log_bytes_total) {
      if (digest_hex(output, output_length, output_digest)) {
        (void)snprintf(result.log_sha256, sizeof result.log_sha256, "%s",
                       output_digest);
        result.has_log_sha256 = true;
      }
    } else if (strcmp(result.detail, "output-overflow") == 0) {
      if (digest_hex(output, output_length, output_digest)) {
        (void)snprintf(result.log_sha256, sizeof result.log_sha256, "%s",
                       output_digest);
        result.has_log_sha256 = true;
      }
    }
  }
  if (machine != NULL &&
      t64_machine_digest(machine, state_digest) == T64_STATUS_OK) {
    set_digest(result.state_digest, state_digest);
    result.has_state_digest = true;
  }
  if (video_observation_fd >= 0) {
    const bool observation_valid = video_observation_valid(&observations);
    const bool record_written = write_all(
        video_observation_fd, (const uint8_t *)&observations.video,
        sizeof observations.video);
    if (!observation_valid || !record_written) {
      const bool had_host_error =
          strcmp(result.guest_stop_kind, "host-error") == 0;
      (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                     "host-error");
      (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
      if (!had_host_error) {
        (void)snprintf(result.detail, sizeof result.detail, "%s",
                       record_written ? "video-observation-invalid"
                                      : "video-observation-write-error");
      }
    }
  }
  if (audio_observation_fd >= 0) {
    const bool observation_valid = audio_observation_valid(&observations);
    const bool record_written = write_all(
        audio_observation_fd, (const uint8_t *)&observations.audio,
        sizeof observations.audio);
    if (!observation_valid || !record_written) {
      const bool had_host_error =
          strcmp(result.guest_stop_kind, "host-error") == 0;
      (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                     "host-error");
      (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
      if (!had_host_error) {
        (void)snprintf(result.detail, sizeof result.detail, "%s",
                       record_written ? "audio-observation-invalid"
                                      : "audio-observation-write-error");
      }
    }
  }
#ifdef T64_REAL_RUNNER_TESTING
  if (test_fault_is("capture-closed")) {
    (void)close(STDERR_FILENO);
  } else
#endif
  if (!write_all(STDERR_FILENO, output, output_length)) {
    result.has_log_sha256 = false;
    result.log_bytes = 0u;
    result.log_bytes_total = 0u;
    result.has_state_digest = false;
    (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                   "host-error");
    (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
    (void)snprintf(result.detail, sizeof result.detail, "host-error");
  }
  if (raw_capture != NULL) {
    bool capture_ok = false;
    if (stop.reason == T64_STOP_REASON_GUEST_COMPLETION &&
        strcmp(result.guest_stop_kind, "host-error") != 0) {
      capture_ok = t64_raw_capture_finalize(
          raw_capture, result.guest_tick, result.outcome,
          result.guest_stop_kind);
    } else {
      (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                     "host-error");
      (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
      (void)snprintf(result.detail, sizeof result.detail,
                     "capture-incomplete-terminal");
    }
    if (!capture_ok) {
      (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                     "host-error");
      (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
      (void)snprintf(result.detail, sizeof result.detail, "%s",
                     t64_raw_capture_error(raw_capture));
#ifdef T64_REAL_RUNNER_TESTING
      if (test_fault_is("capture-retain-incomplete-stage") &&
          strcmp(t64_raw_capture_error(raw_capture),
                 "capture-incomplete-streams") == 0) {
        t64_raw_capture_preserve_stage_for_test(raw_capture);
      } else
#endif
      t64_raw_capture_abort(raw_capture);
    }
  }
  /* Publication is the runner's last act before it prints its record: a
   * failure the supervisor reports after this point (a non-zero exit, a kill,
   * an invalid report) leaves the published leaf next to the closed failure
   * record. docs/spec/save-media.md states which outcomes publish nothing and
   * which leave the leaf (plan 09-10, re-check R2 RC-01). */
  if (state_publisher != NULL) {
    /* State export (plan 09-08): only at authored completion without a host
     * error; every failure names its closed detail, replaces only the outcome,
     * the stop kind and the detail of the guest record, and removes the
     * private stage. The artifact maximum (at most 32 MiB) is stricter than
     * the core container ceiling, so the cap is checked before any
     * allocation; no state byte reaches the log, stdout or the record. */
    const char *failure = NULL;
    size_t state_length = 0u;
    if (stop.reason != T64_STOP_REASON_GUEST_COMPLETION ||
        strcmp(result.guest_stop_kind, "host-error") == 0) {
      failure = "state-export-incomplete-terminal";
    } else if (t64_machine_state_export(machine, NULL, 0u, &state_length) !=
               T64_STATUS_BUFFER_TOO_SMALL) {
      failure = "state-export-core";
    } else if ((uint64_t)state_length > artifact_max_bytes) {
      failure = "state-export-cap";
    } else {
      uint8_t *state_bytes = (uint8_t *)malloc(state_length);
      size_t state_written = 0u;
      if (state_bytes == NULL) {
        failure = "state-export-alloc";
      } else if (t64_machine_state_export(machine, state_bytes, state_length,
                                          &state_written) != T64_STATUS_OK ||
                 state_written != state_length) {
        failure = "state-export-core";
      } else if (!t64_artifact_publisher_write(state_publisher, state_bytes,
                                               state_written) ||
                 !t64_artifact_publisher_finalize(state_publisher)) {
        failure = "state-export-publish";
      }
      free(state_bytes);
    }
    if (failure != NULL) {
      (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                     "host-error");
      (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
      (void)snprintf(result.detail, sizeof result.detail, "%s", failure);
      t64_artifact_publisher_abort(state_publisher);
    }
  }
  if (save_publisher != NULL) {
    /* Export only after a pass outcome; every other outcome publishes nothing
     * and removes the private stage. */
    if (strcmp(result.outcome, "pass") == 0) {
      uint8_t *export_bytes = (uint8_t *)malloc((size_t)save->kind_size);
      size_t exported = 0u;
      const bool core_ok =
          export_bytes != NULL &&
          t64_machine_save_export(machine, save->kind, save->format,
                                  export_bytes, (size_t)save->kind_size,
                                  &exported) == T64_STATUS_OK &&
          exported == (size_t)save->kind_size;
      const bool export_ok =
          core_ok &&
          t64_artifact_publisher_write(save_publisher, export_bytes,
                                       exported) &&
          t64_artifact_publisher_finalize(save_publisher);
      free(export_bytes);
      if (!export_ok) {
        (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                       "host-error");
        (void)snprintf(result.outcome, sizeof result.outcome,
                       "harness-error");
        (void)snprintf(result.detail, sizeof result.detail, "%s",
                       core_ok ? t64_artifact_publisher_error(save_publisher)
                               : "host-error");
        t64_artifact_publisher_abort(save_publisher);
      }
    } else {
      t64_artifact_publisher_abort(save_publisher);
    }
  }
  if (replay_publisher != NULL) {
    /* Record: publish the finished canonical bytes only when the loop ended at
     * guest-completion or guest-bound and nothing failed; every other ending
     * removes the private stage. */
    bool published = false;
    if (recorder != NULL && recorder_ended &&
        strcmp(result.guest_stop_kind, "host-error") != 0) {
      t64_replay *finished = NULL;
      t64_replay_error finish_error;
      if (t64_replay_recorder_finish(recorder, &finished, &finish_error) ==
          T64_REPLAY_OK) {
        size_t length = 0u;
        const uint8_t *bytes = t64_replay_canonical(finished, &length);
        published = bytes != NULL &&
                    t64_artifact_publisher_write(replay_publisher, bytes,
                                                 length) &&
                    t64_artifact_publisher_finalize(replay_publisher);
        if (!published) {
          (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                         "host-error");
          (void)snprintf(result.outcome, sizeof result.outcome,
                         "harness-error");
          (void)snprintf(result.detail, sizeof result.detail, "%s",
                         t64_artifact_publisher_error(replay_publisher));
        }
      } else {
        (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                       "host-error");
        (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
        (void)snprintf(result.detail, sizeof result.detail, "host-error");
      }
      t64_replay_destroy(finished);
    }
    if (playing) {
      /* Play: the report is published in every ending (a host loop failure
       * that never reached the player is a refused report). */
      if (!replay_report_ready) {
        if (player != NULL) {
          t64_replay_player_refuse(player, current_tick,
                                   T64_REPLAY_DETAIL_ADVANCE_INVALID,
                                   &replay_report);
        } else {
          report_init(&replay_report, T64_REPLAY_RESULT_REFUSED,
                      T64_REPLAY_DETAIL_ADVANCE_INVALID, T64_REPLAY_FIELD_NONE,
                      play_replay);
          replay_report.live_tick = current_tick;
        }
      }
      published = publish_report(replay_publisher, &replay_report);
      if (!published) {
        (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                       "host-error");
        (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
        (void)snprintf(result.detail, sizeof result.detail, "%s",
                       t64_artifact_publisher_error(replay_publisher));
      }
    }
    if (!published) t64_artifact_publisher_abort(replay_publisher);
  }
#ifdef T64_REAL_RUNNER_TESTING
  if (test_fault_is("artifact-publish-probe") && artifact_dir != NULL &&
      strcmp(result.outcome, "pass") == 0 &&
      !publish_probe_artifact(artifact_dir, artifact_max_bytes)) {
    (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                   "host-error");
    (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
    (void)snprintf(result.detail, sizeof result.detail, "host-error");
  }
  if ((test_fault_is("artifact-write-limit-exact") ||
       test_fault_is("artifact-write-limit-over")) &&
      artifact_dir != NULL && strcmp(result.outcome, "pass") == 0 &&
      !artifact_write_limit_fault(
          artifact_dir, artifact_max_bytes,
          artifact_max_bytes + T64_REAL_TEST_FSIZE_SLACK +
              (test_fault_is("artifact-write-limit-over") ? 1u : 0u))) {
    (void)snprintf(result.guest_stop_kind, sizeof result.guest_stop_kind,
                   "host-error");
    (void)snprintf(result.outcome, sizeof result.outcome, "harness-error");
    (void)snprintf(result.detail, sizeof result.detail, "host-error");
  }
  if (test_fault_is("report-missing-log-sha256")) {
    if (!write_report_missing_log_sha256(&result, STDOUT_FILENO)) {
      exit_code = 2;
    }
  } else
#endif
  if (!t64_real_result_write_fd(&result, STDOUT_FILENO)) {
    exit_code = 2;
  }

cleanup:
  t64_replay_player_destroy(player);
  t64_replay_destroy(play_replay);
  free(replay_bytes.bytes);
  if (replay_publisher != NULL) {
    t64_artifact_publisher_abort(replay_publisher);
    t64_artifact_publisher_destroy(replay_publisher);
  }
  t64_replay_recorder_destroy(recorder);
  if (state_publisher != NULL) {
    t64_artifact_publisher_abort(state_publisher);
    t64_artifact_publisher_destroy(state_publisher);
  }
  if (save_publisher != NULL) {
    t64_artifact_publisher_abort(save_publisher);
    t64_artifact_publisher_destroy(save_publisher);
  }
  t64_raw_capture_destroy(raw_capture);
  if (machine != NULL) {
    t64_machine_destroy(machine);
  }
  free(video_scratch);
  t64_input_schedule_destroy(schedule);
  free(fixture.bytes);
  free(input.bytes);
  return exit_code;
}

#ifdef T64_ENABLE_PHASE17_LOCAL
/* A fixed rolling ring of the most recent trace records, used only for the
 * bounded terminal-trace diagnostic dump. Memory stays bounded regardless of
 * run length. */
typedef struct {
  t64_trace_record records[T64_REAL_TRACE_DUMP_MAX_RECORDS];
  size_t start;
  size_t count;
} phase17_trace_ring;

static void phase17_trace_ring_add(phase17_trace_ring *ring,
                                   const t64_trace_record *record) {
  size_t slot;
  if (ring == NULL || record == NULL) return;
  if (ring->count < T64_REAL_TRACE_DUMP_MAX_RECORDS) {
    slot = (ring->start + ring->count) % T64_REAL_TRACE_DUMP_MAX_RECORDS;
    ring->records[slot] = *record;
    ring->count++;
    return;
  }
  slot = ring->start;
  ring->records[slot] = *record;
  ring->start = (ring->start + 1u) % T64_REAL_TRACE_DUMP_MAX_RECORDS;
}

/* Write the retained ring tail to the diagnostic workset file named by
 * T64_REAL_TRACE_DUMP, one record per line as TICK|DEVICE|KIND|VALUE. The dump
 * is best-effort storage only: it never changes the child report, the guest
 * verdict, or the exit code, and a failure to open or write is ignored. */
static void phase17_maybe_dump_trace(const phase17_trace_ring *ring) {
  const char *path = getenv("T64_REAL_TRACE_DUMP");
  char line[96];
  int fd;
  size_t i;
  if (path == NULL || path[0] == '\0' || ring == NULL) return;
  fd = open(path, O_WRONLY | O_CREAT | O_TRUNC | O_NOFOLLOW, 0600);
  if (fd < 0) return;
  for (i = 0u; i < ring->count; i++) {
    const t64_trace_record *record =
        &ring->records[(ring->start + i) % T64_REAL_TRACE_DUMP_MAX_RECORDS];
    int length = snprintf(line, sizeof line, "%llu|%u|%u|%llu\n",
                          (unsigned long long)record->tick,
                          (unsigned)record->device, (unsigned)record->kind,
                          (unsigned long long)record->value);
    if (length <= 0 || (size_t)length >= sizeof line ||
        !write_all(fd, (const uint8_t *)line, (size_t)length)) {
      break;
    }
  }
  (void)close(fd);
}

static bool phase17_drain_trace(t64_machine *machine,
                                t64_phase17_observer *observer,
                                phase17_trace_ring *ring,
                                bool *trace_lost) {
  t64_trace_record records[T64_TRACE_RECORD_CAPACITY];
  size_t count = 0u;
  uint64_t dropped = 0u;
  bool saturated = false;
  size_t i;
  if (t64_machine_trace_drain(machine, records,
                              (uint32_t)sizeof(t64_trace_record),
                              sizeof records / sizeof records[0], &count,
                              &dropped, &saturated) != T64_STATUS_OK) {
    return false;
  }
  if (dropped != 0u || saturated) *trace_lost = true;
  for (i = 0u; i < count; i++) {
    (void)t64_phase17_observe_trace(observer, machine, &records[i]);
    phase17_trace_ring_add(ring, &records[i]);
  }
  return true;
}

static bool phase17_write_child(const t64_real_run_v1_child *child,
                                const t64_real_run_v1_expected *expected) {
  char report[T64_REAL_RUN_V1_MAX_BYTES + 1u];
  size_t length = 0u;
  return t64_real_run_v1_write_child(child, expected, report,
                                      sizeof report, &length) &&
         length <= T64_REAL_RUN_V1_MAX_BYTES &&
         write_all(STDOUT_FILENO, (const uint8_t *)report, length);
}

static void phase17_empty_child(t64_real_run_v1_child *child,
                                const t64_real_run_v1_expected *expected) {
  static const char empty_sha[] =
      "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";
  memset(child, 0, sizeof *child);
  child->identity = expected->identity;
  child->guest_bound = expected->guest_bound;
  (void)snprintf(child->guest.log_sha256, sizeof child->guest.log_sha256,
                 "%s", empty_sha);
}

static int run_phase17_v1(int fixture_fd, int input_fd,
                          const char *requested_profile,
                          uint64_t guest_ticks, bool diagnostic,
                          bool long_form) {
  static const t64_host_allocator allocator =
      T64_HOST_ALLOCATOR_INIT(allocator_allocate, allocator_release, NULL);
  t64_real_run_v1_expected expected;
  t64_real_run_v1_child child;
  t64_phase17_observer observer;
  owned_bytes fixture = {0};
  owned_bytes input = {0};
  t64_input_schedule *schedule = NULL;
  t64_input_error input_error;
  const t64_real_fixture *identity = NULL;
  const t64_profile_descriptor *profile = NULL;
  t64_machine *machine = NULL;
  t64_stop_result stop = T64_STOP_RESULT_INIT_WITH(UINT32_MAX, UINT64_MAX);
  t64_cpu_stop_detail stop_detail = T64_CPU_STOP_DETAIL_INIT;
  bool have_stop_detail = false;
  phase17_trace_ring trace_ring = {{0}, 0u, 0u};
  t64_status status;
  uint8_t output[T64_REAL_OUTPUT_CAPACITY] = {0};
  size_t output_length = 0u;
  uint64_t output_total = 0u;
  bool output_lost = false;
  bool output_total_exact = true;
  bool trace_lost = false;
  uint64_t current_tick = 0u;
  bool observer_ready = false;
  char profile_sha[T64_SHA256_HEX_SIZE];
  char boot_policy_sha[T64_SHA256_HEX_SIZE];

  if (long_form
          ? !t64_phase18_expected_init_longform(&expected)
          : diagnostic
                ? !t64_phase17_expected_init_diagnostic(&expected, guest_ticks)
                : !t64_phase17_expected_init(&expected)) {
    return 2;
  }
  phase17_empty_child(&child, &expected);
  if (guest_ticks != expected.guest_bound || requested_profile == NULL ||
      strcmp(requested_profile, expected.identity.profile_id) != 0 ||
      !read_snapshot(fixture_fd, T64_REAL_FIXTURE_MAX_BYTES,
                     131072u, &fixture) ||
      fixture.length != 131072u ||
      strcmp(fixture.sha256_hex, expected.identity.rom_sha256) != 0 ||
      (identity = t64_real_fixture_find_bytes(fixture.length,
                                               fixture.sha256_hex)) == NULL ||
      strcmp(identity->id, "phase16-libdragon-guest") != 0 ||
      strcmp(identity->profile_id, expected.identity.profile_id) != 0 ||
      !read_snapshot(input_fd, T64_INPUT_MAX_BYTES, 54u, &input) ||
      strcmp(input.sha256_hex, expected.identity.input_sha256) != 0 ||
      t64_input_parse(input.bytes, input.length, &schedule, &input_error) !=
          T64_INPUT_OK ||
      t64_input_schedule_event_count(schedule) != 0u ||
      t64_profile_lookup(requested_profile, &profile) != T64_STATUS_OK ||
      profile == NULL) {
    goto finalize;
  }
  {
    uint8_t profile_digest[T64_DIGEST_SIZE];
    if (t64_profile_hash(profile, profile_digest) != T64_STATUS_OK) goto finalize;
    t64_sha256_hex(profile_digest, profile_sha);
  }
  t64_sha256_hex(profile->boot_policy_sha256, boot_policy_sha);
  if (strcmp(profile_sha, expected.identity.profile_sha256) != 0 ||
      strcmp(boot_policy_sha, expected.identity.boot_policy_sha256) != 0) {
    goto finalize;
  }
  status = t64_machine_create(
      &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(&allocator,
                                                               profile),
      &machine);
  if (status != T64_STATUS_OK || machine == NULL ||
      t64_machine_trace_set_enabled(machine, true) != T64_STATUS_OK ||
      t64_machine_admit_rom(machine, fixture.bytes, fixture.length) !=
          T64_STATUS_OK) {
    goto finalize;
  }
  t64_phase17_observer_init(&observer, &expected);
  observer_ready = true;
  if (!phase17_drain_trace(machine, &observer, &trace_ring, &trace_lost))
    goto finalize;
  while (current_tick < expected.guest_bound) {
    const uint64_t remaining = expected.guest_bound - current_tick;
    const uint64_t target = remaining > T64_REAL_TRACE_STEP
                                ? current_tick + T64_REAL_TRACE_STEP
                                : expected.guest_bound;
    const uint64_t before_tick = current_tick;
    const uint64_t before_retired = observer.child.retired;
    status = t64_machine_advance(
        machine,
        &(t64_stop_request)T64_STOP_REQUEST_INIT(T64_STOP_GUEST_TICK, target),
        &stop);
    if (status != T64_STATUS_OK || stop.tick < current_tick ||
        stop.tick > target || !phase17_drain_trace(machine, &observer,
                                                   &trace_ring, &trace_lost) ||
        !drain_output(machine, output, &output_length, &output_total,
                      &output_lost, &output_total_exact)) {
      goto finalize;
    }
    current_tick = stop.tick;
    if (observer.saw_completion) {
      /* BREAK enters the architectural exception path in this profile rather
       * than the zero-code software-stop seam. The paired trace records pin
       * the exact event tick; do not report later work from this slice. */
      current_tick = observer.completion_tick;
      break;
    }
    if (!output_total_exact) goto finalize;
    if (output_lost) break;
    if (stop.reason == T64_STOP_REASON_RESOURCE_LIMIT) {
      if (current_tick == before_tick &&
          observer.child.retired == before_retired) break;
      continue;
    }
    if (stop.reason == T64_STOP_REASON_BOUND && current_tick == target) {
      if (current_tick == expected.guest_bound) break;
      continue;
    }
    if (stop.reason == T64_STOP_REASON_GUEST_COMPLETION ||
        stop.reason == T64_STOP_REASON_CPU_UNSUPPORTED) {
      break;
    }
    break;
  }
  if (!phase17_drain_trace(machine, &observer, &trace_ring, &trace_lost) ||
      !drain_output(machine, output, &output_length, &output_total,
                    &output_lost, &output_total_exact) ||
      !output_total_exact) {
    goto finalize;
  }
  if (observer.saw_completion) {
    current_tick = observer.completion_tick;
  }
  have_stop_detail =
      t64_machine_cpu_stop_detail(machine, &stop_detail) == T64_STATUS_OK;
  if (!t64_phase17_observer_finish(&observer, machine, output, output_length,
                                  current_tick, observer.child.retired,
                                  trace_lost, stop.reason, stop.tick,
                                  have_stop_detail ? &stop_detail : NULL,
                                  &child)) {
    goto finalize;
  }
  if (output_lost) {
    child.guest.stop_kind = T64_REAL_RUN_V1_STOP_OUTPUT_OVERFLOW;
    child.guest.has_completion = false;
    child.stage_count = child.stage_count > 0u &&
                                child.stages[child.stage_count - 1u].kind ==
                                    T64_REAL_RUN_V1_STAGE_COMPLETION_BREAK
                            ? child.stage_count - 1u
                            : child.stage_count;
    child.guest.completion_tick = 0u;
    child.guest.break_code = 0u;
    child.guest.completion_pc[0] = '\0';
    child.guest.completion_opcode[0] = '\0';
  }
  phase17_maybe_dump_trace(&trace_ring);
  if (!phase17_write_child(&child, &expected) ||
      !write_all(STDERR_FILENO, output, output_length)) {
    goto finalize;
  }  t64_machine_destroy(machine);
  t64_input_schedule_destroy(schedule);
  free(fixture.bytes);
  free(input.bytes);
  return 0;

finalize:
  if (observer_ready && machine != NULL &&
      (have_stop_detail = (t64_machine_cpu_stop_detail(machine, &stop_detail) ==
                           T64_STATUS_OK),
       t64_phase17_observer_finish(&observer, machine, output, output_length,
                                  current_tick, observer.child.retired,
                                  trace_lost, stop.reason, stop.tick,
                                  have_stop_detail ? &stop_detail : NULL,
                                  &child))) {
    if (output_lost) {
      child.guest.stop_kind = T64_REAL_RUN_V1_STOP_OUTPUT_OVERFLOW;
      child.guest.has_completion = false;
      if (child.stage_count > 0u &&
          child.stages[child.stage_count - 1u].kind ==
              T64_REAL_RUN_V1_STAGE_COMPLETION_BREAK) {
        child.stage_count--;
      }
      child.guest.completion_tick = 0u;
      child.guest.break_code = 0u;
      child.guest.completion_pc[0] = '\0';
      child.guest.completion_opcode[0] = '\0';
    }
  } else {
    phase17_empty_child(&child, &expected);
  }
  if (machine != NULL) t64_machine_destroy(machine);
  if (schedule != NULL) t64_input_schedule_destroy(schedule);
  free(fixture.bytes);
  free(input.bytes);
  phase17_maybe_dump_trace(&trace_ring);
  return phase17_write_child(&child, &expected) ? 0 : 2;
}
#endif

int main(int argc, char **argv) {
  int fixture_fd = -1;
  int input_fd = -1;
  int video_observation_fd = -1;
  int audio_observation_fd = -1;
  const char *profile_id = NULL;
  const char *raw_capture_dir = NULL;
  const char *artifact_dir = NULL;
  const char *save_kind_token = NULL;
  const char *save_format_token = NULL;
  save_request save = {-1, false, 0u, 0u, 0u, NULL};
  replay_request replay = {NULL, 0u, -1, NULL};
  state_request state = {NULL, -1, NULL};
  uint64_t artifact_max_bytes = 0u;
  uint64_t guest_ticks = 0u;
  uint64_t advance_step = T64_REAL_TRACE_STEP;
  uint64_t raw_capture_max_bytes = 0u;
  bool seen_fixture = false;
  bool seen_input = false;
  bool seen_profile = false;
  bool seen_ticks = false;
  bool seen_video_observation = false;
  bool seen_audio_observation = false;
  bool seen_raw_capture_dir = false;
  bool seen_raw_capture_max_bytes = false;
  bool seen_artifact_dir = false;
  bool seen_artifact_max_bytes = false;
  bool seen_save_import = false;
  bool seen_save_kind = false;
  bool seen_save_format = false;
  bool seen_save_export_leaf = false;
  bool seen_replay_record = false;
  bool seen_replay_interval = false;
  bool seen_replay_fd = false;
  bool seen_replay_report = false;
  bool seen_state_export = false;
  bool seen_state_format = false;
  bool seen_state_import = false;
#ifdef T64_ENABLE_PHASE17_LOCAL
  bool seen_phase17_v1 = false;
  bool seen_diagnostic = false;
  bool seen_long_form = false;
#endif
#ifdef T64_REAL_RUNNER_TESTING
  bool seen_advance_step = false;
#endif
  int i;

  if (argc < 9 || (argc % 2) == 0) {
    return emit_prelaunch("usage", "not-started", 0u, 2);
  }
  for (i = 1; i < argc; i += 2) {
    const char *option = argv[i];
    const char *value = argv[i + 1];
#ifdef T64_ENABLE_PHASE17_LOCAL
    if (strcmp(option, "--real-run-v1") == 0 && !seen_phase17_v1 &&
        strcmp(value, "1") == 0) {
      seen_phase17_v1 = true;
    } else if (strcmp(option, "--diagnostic") == 0 && !seen_diagnostic &&
               strcmp(value, "1") == 0) {
      seen_diagnostic = true;
    } else if (strcmp(option, "--qualifying-long-form") == 0 &&
               !seen_long_form && strcmp(value, "1") == 0) {
      seen_long_form = true;
    } else
#endif
    if (strcmp(option, "--fixture-fd") == 0 && !seen_fixture &&
        parse_fd(value, &fixture_fd)) {
      seen_fixture = true;
    } else if (strcmp(option, "--input-fd") == 0 && !seen_input &&
               parse_fd(value, &input_fd)) {
      seen_input = true;
    } else if (strcmp(option, "--profile") == 0 && !seen_profile &&
               t64_real_fixture_profile_allowed(value)) {
      seen_profile = true;
      profile_id = value;
    } else if (strcmp(option, "--guest-ticks") == 0 && !seen_ticks &&
               parse_u64(value, &guest_ticks) && guest_ticks > 0u &&
               guest_ticks <= T64_REAL_GUEST_TICKS_CEILING) {
      seen_ticks = true;
    } else if (strcmp(option, "--video-observation-fd") == 0 &&
               !seen_video_observation && parse_fd(value,
                                                   &video_observation_fd)) {
      struct stat observation_stat;
      int observation_flags = fcntl(video_observation_fd, F_GETFL);
      if (fstat(video_observation_fd, &observation_stat) != 0 ||
          !S_ISFIFO(observation_stat.st_mode) || observation_flags < 0 ||
          (observation_flags & O_ACCMODE) != O_WRONLY) {
        return emit_prelaunch("usage", "not-started", guest_ticks, 2);
      }
      seen_video_observation = true;
    } else if (strcmp(option, "--audio-observation-fd") == 0 &&
               !seen_audio_observation &&
               parse_fd(value, &audio_observation_fd)) {
      struct stat observation_stat;
      int observation_flags = fcntl(audio_observation_fd, F_GETFL);
      if (fstat(audio_observation_fd, &observation_stat) != 0 ||
          !S_ISFIFO(observation_stat.st_mode) || observation_flags < 0 ||
          (observation_flags & O_ACCMODE) != O_WRONLY) {
        return emit_prelaunch("usage", "not-started", guest_ticks, 2);
      }
      seen_audio_observation = true;
    } else if (strcmp(option, "--raw-capture-dir") == 0 &&
               !seen_raw_capture_dir && value[0] != '\0') {
      raw_capture_dir = value;
      seen_raw_capture_dir = true;
    } else if (strcmp(option, "--raw-capture-max-bytes") == 0 &&
               !seen_raw_capture_max_bytes &&
               parse_u64(value, &raw_capture_max_bytes)) {
      seen_raw_capture_max_bytes = true;
    } else if (strcmp(option, "--artifact-dir") == 0 && !seen_artifact_dir &&
               value[0] != '\0') {
      artifact_dir = value;
      seen_artifact_dir = true;
    } else if (strcmp(option, "--artifact-max-bytes") == 0 &&
               !seen_artifact_max_bytes &&
               parse_u64(value, &artifact_max_bytes)) {
      seen_artifact_max_bytes = true;
    } else if (strcmp(option, "--save-import-fd") == 0 && !seen_save_import &&
               parse_fd(value, &save.import_fd)) {
      seen_save_import = true;
    } else if (strcmp(option, "--save-kind") == 0 && !seen_save_kind &&
               value[0] != '\0') {
      save_kind_token = value;
      seen_save_kind = true;
    } else if (strcmp(option, "--save-format") == 0 && !seen_save_format &&
               value[0] != '\0') {
      save_format_token = value;
      seen_save_format = true;
    } else if (strcmp(option, "--save-export-leaf") == 0 &&
               !seen_save_export_leaf && value[0] != '\0') {
      save.export_leaf = value;
      seen_save_export_leaf = true;
    } else if (strcmp(option, "--replay-record") == 0 && !seen_replay_record &&
               value[0] != '\0') {
      replay.record_leaf = value;
      seen_replay_record = true;
    } else if (strcmp(option, "--replay-checkpoint-interval") == 0 &&
               !seen_replay_interval && parse_u64(value, &replay.interval)) {
      seen_replay_interval = true;
    } else if (strcmp(option, "--replay-fd") == 0 && !seen_replay_fd &&
               parse_fd(value, &replay.play_fd)) {
      seen_replay_fd = true;
    } else if (strcmp(option, "--replay-report") == 0 &&
               !seen_replay_report && value[0] != '\0') {
      replay.report_leaf = value;
      seen_replay_report = true;
    } else if (strcmp(option, "--state-export") == 0 && !seen_state_export &&
               value[0] != '\0' && strlen(value) <= 36u) {
      state.leaf = value;
      seen_state_export = true;
    } else if (strcmp(option, "--state-export-format") == 0 &&
               !seen_state_format && value[0] != '\0' &&
               strlen(value) <= 36u) {
      state.format = value;
      seen_state_format = true;
    } else if (strcmp(option, "--state-import-fd") == 0 &&
               !seen_state_import && parse_fd(value, &state.import_fd)) {
      seen_state_import = true;
#ifdef T64_REAL_RUNNER_TESTING
    } else if (strcmp(option, "--advance-step") == 0 &&
               !seen_advance_step && parse_u64(value, &advance_step) &&
               advance_step > 0u &&
               advance_step <= T64_REAL_TEST_MAX_ADVANCE_STEP) {
      seen_advance_step = true;
#endif
    } else {
      return emit_prelaunch("usage", "not-started", guest_ticks, 2);
    }
  }
  if (!seen_fixture || !seen_input || !seen_profile || !seen_ticks) {
    return emit_prelaunch("usage", "not-started", guest_ticks, 2);
  }
#ifdef T64_ENABLE_PHASE17_LOCAL
  if (seen_diagnostic && !seen_phase17_v1) {
    return emit_prelaunch("usage", "not-started", guest_ticks, 2);
  }
  if (seen_long_form && (!seen_phase17_v1 || seen_diagnostic)) {
    return emit_prelaunch("usage", "not-started", guest_ticks, 2);
  }
  if (seen_phase17_v1) {
    t64_real_run_v1_expected expected;
    t64_real_run_v1_child refused;
    if (seen_long_form
            ? !t64_phase18_expected_init_longform(&expected)
            : seen_diagnostic
                  ? !t64_phase17_expected_init_diagnostic(&expected, guest_ticks)
                  : !t64_phase17_expected_init(&expected)) {
      return 2;
    }
    if (guest_ticks != expected.guest_bound ||
        strcmp(profile_id, expected.identity.profile_id) != 0 ||
        seen_video_observation || seen_audio_observation ||
        seen_raw_capture_dir || seen_raw_capture_max_bytes ||
        seen_artifact_dir || seen_artifact_max_bytes || seen_save_import ||
        seen_save_kind || seen_save_format || seen_save_export_leaf ||
        seen_replay_record || seen_replay_interval || seen_replay_fd ||
        seen_replay_report || seen_state_export || seen_state_format ||
        seen_state_import) {
      phase17_empty_child(&refused, &expected);
      return phase17_write_child(&refused, &expected) ? 0 : 2;
    }
    return run_phase17_v1(fixture_fd, input_fd, profile_id, guest_ticks,
                          seen_diagnostic, seen_long_form);
  }
#endif
  if ((seen_raw_capture_max_bytes && !seen_raw_capture_dir) ||
      (seen_raw_capture_dir && seen_raw_capture_max_bytes &&
       (raw_capture_max_bytes == 0u ||
        raw_capture_max_bytes > T64_RAW_CAPTURE_MAX_BYTES))) {
    return emit_prelaunch("usage", "not-started", guest_ticks, 2);
  }
  if (seen_raw_capture_dir && !seen_raw_capture_max_bytes) {
    raw_capture_max_bytes = T64_RAW_CAPTURE_DEFAULT_MAX_BYTES;
  }
  /* The artifact pair is all or nothing, never defaulted, bounded, and
   * mutually exclusive with raw capture. */
  if (seen_artifact_dir != seen_artifact_max_bytes ||
      (seen_artifact_dir &&
       (artifact_max_bytes == 0u ||
        artifact_max_bytes > T64_ARTIFACT_MAX_BYTES ||
        seen_raw_capture_dir))) {
    return emit_prelaunch("usage", "not-started", guest_ticks, 2);
  }
  /* The save options repeat the supervisor's grammar before the guest starts:
   * kind and format together, at least one of import or export leaf, closed
   * tokens, an export leaf only with the artifact pair holding at least the
   * kind size and an allowed extension, and never with raw capture. */
  if (seen_save_kind || seen_save_format || seen_save_import ||
      seen_save_export_leaf) {
    if (!seen_save_kind || !seen_save_format ||
        !(seen_save_import || seen_save_export_leaf) || seen_raw_capture_dir ||
        !t64_save_flags_kind(save_kind_token, &save.kind, &save.kind_size) ||
        !t64_save_flags_format(save_format_token, &save.format) ||
        (seen_save_export_leaf &&
         (!seen_artifact_dir || artifact_max_bytes < (uint64_t)save.kind_size ||
          !t64_save_flags_leaf_extension_ok(save.export_leaf)))) {
      return emit_prelaunch("usage", "not-started", guest_ticks, 2);
    }
    save.requested = true;
  }
  /* The replay options (plan 09-07): record needs its interval and the
   * artifact pair, play needs the descriptor, the report leaf and the pair,
   * the two groups exclude each other, raw capture and the save flags. The
   * value checks (interval, leaf grammar, replay content) are prelaunch
   * refusals inside run_real. */
  if (seen_replay_record || seen_replay_interval || seen_replay_fd ||
      seen_replay_report) {
    const bool group_record = seen_replay_record || seen_replay_interval;
    const bool group_play = seen_replay_fd || seen_replay_report;
    if ((group_record && group_play) || !seen_artifact_dir ||
        seen_raw_capture_dir || save.requested ||
        (group_record && !(seen_replay_record && seen_replay_interval)) ||
        (group_play && !(seen_replay_fd && seen_replay_report))) {
      return emit_prelaunch("usage", "not-started", guest_ticks, 2);
    }
  }
  /* The state export options (plan 09-08): the leaf and the exact format
   * string come together and need the artifact pair; one run has one artifact
   * producer, so they exclude raw capture and every save and replay option.
   * The leaf extension and the publisher grammar are checked in run_real. */
  if (seen_state_export || seen_state_format) {
    if (!seen_state_export || !seen_state_format || !seen_artifact_dir ||
        seen_raw_capture_dir || seen_save_import || seen_save_kind ||
        seen_save_format || seen_save_export_leaf || seen_replay_record ||
        seen_replay_interval || seen_replay_fd || seen_replay_report ||
        (strcmp(state.format, T64_STATE_CONTAINER_FORMAT) != 0 &&
         strcmp(state.format, T64_STATE_CONTAINER_FORMAT_V2) != 0 &&
         strcmp(state.format, T64_STATE_CONTAINER_FORMAT_V3) != 0)) {
      return emit_prelaunch("usage", "not-started", guest_ticks, 2);
    }
  }
  /* The state import option (plan 09-09): one run has one artifact producer,
   * so the descriptor excludes raw capture and every save, replay and state
   * export option (the supervisor decides the same rule before any snapshot is
   * prepared; a directly started child refuses it the same way, guest tick 0,
   * before any import call). */
  if (seen_state_import &&
      (seen_raw_capture_dir || seen_save_import || seen_save_kind ||
       seen_save_format || seen_save_export_leaf || seen_replay_record ||
       seen_replay_interval || seen_replay_fd || seen_replay_report ||
       seen_state_export || seen_state_format)) {
    return emit_prelaunch("usage", "not-started", guest_ticks, 2);
  }
#ifdef T64_REAL_RUNNER_TESTING
  g_test_fault = getenv("T64_REAL_RUNNER_TEST_FAULT");
  if (g_test_fault != NULL &&
      strcmp(g_test_fault, "exit-nonzero") != 0 &&
      strcmp(g_test_fault, "capture-closed") != 0 &&
      strcmp(g_test_fault, "crash-after-output") != 0 &&
      strcmp(g_test_fault, "delay-after-output") != 0 &&
      strcmp(g_test_fault, "report-missing") != 0 &&
      strcmp(g_test_fault, "report-truncated") != 0 &&
      strcmp(g_test_fault, "report-oversize") != 0 &&
      strcmp(g_test_fault, "report-malformed") != 0 &&
      strcmp(g_test_fault, "report-unknown") != 0 &&
      strcmp(g_test_fault, "report-missing-log-sha256") != 0 &&
      strcmp(g_test_fault, "capture-short-eintr") != 0 &&
      strcmp(g_test_fault, "capture-retain-incomplete-stage") != 0 &&
      strcmp(g_test_fault, "capture-fail-write") != 0 &&
      strcmp(g_test_fault, "capture-fail-close") != 0 &&
      strcmp(g_test_fault, "capture-fail-fsync") != 0 &&
      strcmp(g_test_fault, "capture-fail-rename") != 0 &&
      strcmp(g_test_fault, "capture-missing-video") != 0 &&
      strcmp(g_test_fault, "capture-zero-video") != 0 &&
      strcmp(g_test_fault, "capture-truncate-video") != 0 &&
      strcmp(g_test_fault, "capture-precommit-barrier") != 0 &&
      strcmp(g_test_fault, "artifact-publish-probe") != 0 &&
      strcmp(g_test_fault, "artifact-write-limit-exact") != 0 &&
      strcmp(g_test_fault, "artifact-write-limit-over") != 0 &&
      strcmp(g_test_fault, "artifact-sync-preflight") != 0 &&
      strcmp(g_test_fault, "artifact-sync-after-rename") != 0 &&
      strcmp(g_test_fault, "capture-write-limit-exact") != 0 &&
      strcmp(g_test_fault, "capture-write-limit-over") != 0) {
    return emit_prelaunch("usage", "not-started", guest_ticks, 2);
  }
  if ((test_fault_is("artifact-publish-probe") ||
       test_fault_is("artifact-write-limit-exact") ||
       test_fault_is("artifact-write-limit-over") ||
       test_fault_is("artifact-sync-preflight") ||
       test_fault_is("artifact-sync-after-rename")) &&
      !seen_artifact_dir) {
    return emit_prelaunch("usage", "not-started", guest_ticks, 2);
  }
#endif
  {
    int status = run_real(fixture_fd, input_fd, profile_id, guest_ticks,
                          advance_step, video_observation_fd,
                          audio_observation_fd, raw_capture_dir,
                          raw_capture_max_bytes, artifact_dir,
                          artifact_max_bytes, &save, &replay, &state);
#ifdef T64_REAL_RUNNER_TESTING
    if (status == 0 && (test_fault_is("capture-write-limit-exact") ||
                        test_fault_is("capture-write-limit-over")) &&
        !capture_write_limit_fault(
            T64_REAL_RESULT_MAX_BYTES + T64_REAL_TEST_FSIZE_SLACK +
            (test_fault_is("capture-write-limit-over") ? 1u : 0u))) {
      return 1;
    }
    if (status == 0 && test_fault_is("exit-nonzero")) return 7;
    if (status == 0 && test_fault_is("crash-after-output")) {
      (void)raise(SIGKILL);
    }
    if (status == 0 && test_fault_is("delay-after-output")) {
      (void)sleep(3u);
    }
    if (status == 0 && test_fault_is("report-missing")) {
      if (ftruncate(STDOUT_FILENO, 0) != 0) return 1;
    } else if (status == 0 && test_fault_is("report-truncated")) {
      if (ftruncate(STDOUT_FILENO, (off_t)8) != 0) return 1;
    } else if (status == 0 && test_fault_is("report-oversize")) {
      uint8_t extra[T64_REAL_RESULT_MAX_BYTES];
      memset(extra, 'x', sizeof extra);
      if (!write_all(STDOUT_FILENO, extra, sizeof extra)) return 1;
    } else if (status == 0 && test_fault_is("report-malformed")) {
      static const uint8_t malformed[] = "{not-json}\n";
      if (ftruncate(STDOUT_FILENO, 0) != 0 ||
          lseek(STDOUT_FILENO, 0, SEEK_SET) < 0 ||
          !write_all(STDOUT_FILENO, malformed, sizeof malformed - 1u)) {
        return 1;
      }
    } else if (status == 0 && test_fault_is("report-unknown")) {
      static const uint8_t unknown[] =
          "{\"schema\":\"t64.result\",\"schema_version\":2,"
          "\"unknown\":true}\n";
      if (ftruncate(STDOUT_FILENO, 0) != 0 ||
          lseek(STDOUT_FILENO, 0, SEEK_SET) < 0 ||
          !write_all(STDOUT_FILENO, unknown, sizeof unknown - 1u)) {
        return 1;
      }
    }
#endif
    return status;
  }
}
