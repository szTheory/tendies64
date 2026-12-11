/*
 * Retail boot entry (Phase 22, plan 22-03, BOOT-11).
 *
 * White-box test of prepare_retail_entry: the ROM's own IPL3 is copied to RSP
 * DMEM at 0x40 and entered at 0xA4000040, and the first authored instruction
 * retires at tick 1. The authored image is synthetic test data; no retail ROM,
 * title, hash or raw log is printed.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "t64_internal.h"
#include "t64_retail_boot_pins.h"
#include "t64_test.h"
#include "tendies64/t64_machine.h"

#define MAX_TRACKED_ALLOCATIONS 32u
#define IMAGE_BYTES 4194304u
#define IPL3_WINDOW_OFFSET 0x40u
#define IPL3_WINDOW_BYTES 0xfc0u
#define FIRST_OPCODE UINT32_C(0x24080001) /* ADDIU t0, zero, 1 */
/* An undefined CACHE operation: the VR4300 profile stops unsupported
 * without retiring. (0x7000003f is a reserved SPECIAL2 encoding and raises
 * a reserved-instruction exception instead, so it cannot prove a stall.) */
#define UNSUPPORTED_OPCODE UINT32_C(0xbc1c0000)

typedef struct {
  void *live[MAX_TRACKED_ALLOCATIONS];
  size_t sizes[MAX_TRACKED_ALLOCATIONS];
  size_t allocation_attempts;
  size_t allocation_count;
  size_t release_count;
  size_t outstanding_count;
  size_t release_errors;
} allocator_state;

static bool test_allocate(void *context, size_t size, size_t alignment,
                          t64_host_storage *storage_out) {
  allocator_state *state = (allocator_state *)context;
  void *memory;

  if (state == NULL || storage_out == NULL || alignment == 0u) {
    return false;
  }
  state->allocation_attempts++;
  if (state->allocation_count >= MAX_TRACKED_ALLOCATIONS) {
    return false;
  }
  memory = malloc(size);
  if (memory == NULL || ((uintptr_t)memory % alignment) != 0u) {
    free(memory);
    return false;
  }
  state->live[state->allocation_count] = memory;
  state->sizes[state->allocation_count] = size;
  state->allocation_count++;
  state->outstanding_count++;
  storage_out->data = memory;
  storage_out->capacity = size;
  storage_out->alignment = alignment;
  return true;
}

static void test_release(void *context, t64_host_storage storage) {
  allocator_state *state = (allocator_state *)context;
  size_t i;

  if (state == NULL) {
    return;
  }
  for (i = 0u; i < state->allocation_count; i++) {
    if (state->live[i] == storage.data) {
      state->live[i] = NULL;
      state->release_count++;
      state->outstanding_count--;
      free(storage.data);
      return;
    }
  }
  state->release_errors++;
}

/* An authored 4 MiB .z64: canonical magic, Boot Address 0x80000400 at 0x08
 * (recorded, not followed), a space-padded title at 0x20, a US game code at
 * 0x3B..0x3E, and an authored IPL3 stub in [0x40, 0x1000) whose first word is
 * ADDIU t0, zero, 1 and whose remaining bytes are zero. */
static void fill_authored_image(uint8_t *image, size_t length,
                                uint32_t first_word) {
  size_t i;

  (void)memset(image, 0, length);
  image[0] = 0x80u;
  image[1] = 0x37u;
  image[2] = 0x12u;
  image[3] = 0x40u;
  image[0x08u] = 0x80u;
  image[0x09u] = 0x00u;
  image[0x0au] = 0x04u;
  image[0x0bu] = 0x00u;
  for (i = 0u; i < 20u; i++) {
    image[0x20u + i] = (uint8_t)' ';
  }
  image[0x3bu] = (uint8_t)'N';
  image[0x3cu] = (uint8_t)'S';
  image[0x3du] = (uint8_t)'M';
  image[0x3eu] = (uint8_t)'E';
  image[0x3fu] = 0u;
  image[IPL3_WINDOW_OFFSET] = (uint8_t)(first_word >> 24u);
  image[IPL3_WINDOW_OFFSET + 1u] = (uint8_t)(first_word >> 16u);
  image[IPL3_WINDOW_OFFSET + 2u] = (uint8_t)(first_word >> 8u);
  image[IPL3_WINDOW_OFFSET + 3u] = (uint8_t)first_word;
}

/* Apply (or undo) the .n64 byte-swapped encoding in place. */
static void encode_byte_swapped(uint8_t *image, size_t length) {
  size_t i;

  for (i = 0u; i + 1u < length; i += 2u) {
    uint8_t first = image[i];

    image[i] = image[i + 1u];
    image[i + 1u] = first;
  }
}

/* Apply (or undo) the .v64 word-reversed encoding in place. */
static void encode_word_reversed(uint8_t *image, size_t length) {
  size_t i;

  for (i = 0u; i + 3u < length; i += 4u) {
    uint8_t first = image[i];
    uint8_t second = image[i + 1u];

    image[i] = image[i + 3u];
    image[i + 1u] = image[i + 2u];
    image[i + 2u] = second;
    image[i + 3u] = first;
  }
}

/* An independent bit-by-bit CRC-32 reference (reflected, 0xEDB88320). */
static uint32_t reference_crc32(const uint8_t *bytes, size_t length) {
  uint32_t crc = UINT32_C(0xffffffff);
  size_t index;
  unsigned bit;

  for (index = 0u; index < length; index++) {
    crc ^= (uint32_t)bytes[index];
    for (bit = 0u; bit < 8u; bit++) {
      if ((crc & 1u) != 0u) {
        crc = (crc >> 1u) ^ UINT32_C(0xedb88320);
      } else {
        crc >>= 1u;
      }
    }
  }
  return ~crc;
}

static t64_machine *create_retail_machine(const t64_host_allocator *host) {
  const t64_profile_descriptor *profile = NULL;
  t64_machine *machine = NULL;

  if (t64_profile_lookup(T64_RETAIL_PROFILE_ID, &profile) != T64_STATUS_OK ||
      profile == NULL) {
    return NULL;
  }
  if (t64_machine_create(
          &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(host,
                                                                  profile),
          &machine) != T64_STATUS_OK) {
    return NULL;
  }
  return machine;
}

/* Read the generated fixture file and require exactly the canonical size. */
static uint8_t *read_fixture(const char *path) {
  FILE *file;
  long length;
  uint8_t *image = NULL;

  T64_CHECK(path != NULL);
  if (path == NULL) {
    return NULL;
  }
  file = fopen(path, "rb");
  T64_CHECK(file != NULL);
  if (file == NULL) {
    return NULL;
  }
  if (fseek(file, 0L, SEEK_END) != 0) {
    T64_CHECK(false);
    (void)fclose(file);
    return NULL;
  }
  length = ftell(file);
  T64_CHECK_INT(length, IMAGE_BYTES);
  if (length != (long)IMAGE_BYTES) {
    (void)fclose(file);
    return NULL;
  }
  rewind(file);
  image = (uint8_t *)malloc(IMAGE_BYTES);
  T64_CHECK(image != NULL);
  if (image != NULL) {
    T64_CHECK_INT(fread(image, 1u, IMAGE_BYTES, file), IMAGE_BYTES);
  }
  (void)fclose(file);
  return image;
}

static size_t drain_trace(t64_machine *machine, t64_trace_record *records) {
  size_t count = 0u;
  uint64_t dropped = 0u;
  bool saturated = false;

  T64_CHECK_INT(t64_machine_trace_drain(
                    machine, records, (uint32_t)sizeof(t64_trace_record),
                    T64_TRACE_RECORD_CAPACITY, &count, &dropped, &saturated),
                T64_STATUS_OK);
  T64_CHECK_INT(dropped, 0u);
  T64_CHECK(!saturated);
  return count;
}

static const t64_trace_record *first_of_kind(const t64_trace_record *records,
                                             size_t count, uint32_t kind) {
  size_t index;

  for (index = 0u; index < count; index++) {
    if (records[index].device == T64_TRACE_DEVICE_MACHINE &&
        records[index].kind == kind) {
      return &records[index];
    }
  }
  return NULL;
}

/* The bounded-run outcome. retired is true only when a CPU_RETIREMENT record
 * was observed; a run that stops without one is stalled, never a pass. */
typedef struct {
  t64_status status;
  uint32_t stop_reason;
  uint64_t stop_tick;
  bool retired;
  bool stalled;
  size_t retirement_count;
  uint64_t retirement_tick;
  uint32_t retirement_pc;
  uint32_t retirement_opcode;
} bounded_run;

static bounded_run run_bounded(t64_machine *machine, uint32_t stop_kind,
                               uint64_t stop_value) {
  bounded_run run;
  t64_trace_record records[T64_TRACE_RECORD_CAPACITY];
  t64_stop_request request = T64_STOP_REQUEST_INIT(stop_kind, stop_value);
  t64_stop_result result = T64_STOP_RESULT_INIT_WITH(UINT32_MAX, UINT64_MAX);
  size_t count;
  size_t index;

  (void)memset(&run, 0, sizeof run);
  run.status = t64_machine_advance(machine, &request, &result);
  run.stop_reason = result.reason;
  run.stop_tick = result.tick;
  if (run.status != T64_STATUS_OK) {
    return run;
  }
  count = drain_trace(machine, records);
  for (index = 0u; index < count; index++) {
    if (records[index].device == T64_TRACE_DEVICE_MACHINE &&
        records[index].kind == T64_TRACE_KIND_CPU_RETIREMENT) {
      if (run.retirement_count == 0u) {
        run.retirement_tick = records[index].tick;
        run.retirement_pc = (uint32_t)(records[index].value >> 32u);
        run.retirement_opcode = (uint32_t)records[index].value;
      }
      run.retirement_count++;
    }
  }
  run.retired = run.retirement_count > 0u;
  run.stalled = !run.retired;
  return run;
}

/* The retail entry's CIC-6102 seed is a named software input, asserted on the
 * machine state the guest actually sees. The seed is falsifiable from the
 * milestone receipt: if the last retirement PCs sit inside the IPL3 checksum
 * loop and no retirement reaches T64_RETAIL_BOOT_PC, the seed or the boot
 * sequence is wrong. */
static void assert_retail_seed(const t64_machine *machine) {
  T64_CHECK_INT(machine->boot.seed_s6_entropy, T64_RETAIL_SEED_S6_ENTROPY);
  T64_CHECK_INT(machine->boot.seed_s7_boot_info_version,
                T64_RETAIL_SEED_S7_BOOT_INFO_VERSION);
  T64_CHECK_INT(machine->cpu.gpr[22], T64_RETAIL_SEED_S6_ENTROPY);
  T64_CHECK_INT(machine->cpu.gpr[23], T64_RETAIL_SEED_S7_BOOT_INFO_VERSION);
  /* Post-IPL1/IPL2 state (plan 23-13, Task 2): a documented top-of-RDRAM
   * stack and a running RDRAM protocol with the RX/TX select. */
  T64_CHECK_INT(machine->cpu.gpr[29], T64_RETAIL_ENTRY_SP);
  T64_CHECK_INT(machine->guest_devices.ri_select, T64_RETAIL_RI_SELECT);
  T64_CHECK(machine->guest_devices.ri_select_known);
  T64_CHECK(machine->guest_devices.rdram_protocol.ri_config_known);
  T64_CHECK_INT(machine->guest_devices.rdram_protocol.ri_config,
                T64_RETAIL_RI_CONFIG);
  T64_CHECK(machine->guest_devices.rdram_protocol.ri_current_load_known);
  T64_CHECK(machine->guest_devices.rdram_protocol.ri_mode_known);
  T64_CHECK_INT(machine->guest_devices.rdram_protocol.ri_mode,
                T64_RETAIL_RI_MODE_STANDARD);
}

/* Admit an authored image through the internal caller-table seam with an
 * explicit canonical IPL3 window CRC, drain the admission trace, and check the
 * entry PC and the DMEM copy. The caller supplies the CRC computed over the
 * canonical (.z64) window so the .n64 and .v64 encodings of the same image
 * share one authored table row. */
static bool admit_authored_with_crc(t64_machine *machine, const uint8_t *image,
                                    uint32_t first_word, uint32_t crc) {
  t64_cic_entry authored[1];
  t64_trace_record records[T64_TRACE_RECORD_CAPACITY];
  const t64_trace_record *entry;
  size_t count;

  authored[0].crc32 = crc;
  authored[0].label = "authored";
  T64_CHECK_INT(t64_machine_trace_set_enabled(machine, true), T64_STATUS_OK);
  T64_CHECK_INT(t64_internal_admit_rom_with_cic_table(
                    machine, image, IMAGE_BYTES, authored, 1u),
                T64_STATUS_OK);
  count = drain_trace(machine, records);
  entry = first_of_kind(records, count, T64_TRACE_KIND_CPU_ENTRY);
  T64_CHECK(entry != NULL);
  if (entry != NULL) {
    T64_CHECK_INT(entry->value, T64_RETAIL_ENTRY_PC);
    T64_CHECK_INT(entry->tick, 0u);
  }
  assert_retail_seed(machine);
  T64_CHECK_INT(machine->boot.dmem_offset, T64_RETAIL_DMEM_OFFSET);
  T64_CHECK_INT(machine->boot.entry_pc, T64_RETAIL_ENTRY_PC);
  /* The normalized candidate is what the guest sees, so compare against the
   * canonical window the caller derives from the authored .z64 image. */
  T64_CHECK_INT(machine->sp_dmem[IPL3_WINDOW_OFFSET],
                (uint8_t)(first_word >> 24u));
  return entry != NULL;
}

static bool admit_authored(t64_machine *machine, const uint8_t *image,
                           uint32_t first_word) {
  return admit_authored_with_crc(
      machine, image, first_word,
      reference_crc32(image + IPL3_WINDOW_OFFSET, IPL3_WINDOW_BYTES));
}

/* The public reset re-prepares the same retail entry, so the seed survives a
 * reset exactly as it was seeded at admission. */
static void case_reset_seed(void) {
  allocator_state allocator_data = {0};
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, &allocator_data);
  uint8_t *image = (uint8_t *)malloc(IMAGE_BYTES);
  t64_machine *machine;

  T64_CHECK(image != NULL);
  if (image == NULL) {
    return;
  }
  fill_authored_image(image, IMAGE_BYTES, FIRST_OPCODE);
  machine = create_retail_machine(&host);
  T64_CHECK(machine != NULL);
  if (machine != NULL) {
    if (admit_authored(machine, image, FIRST_OPCODE)) {
      assert_retail_seed(machine);
      T64_CHECK_INT(t64_machine_reset(machine), T64_STATUS_OK);
      assert_retail_seed(machine);
      T64_CHECK_INT(machine->boot.boot_entry_pc, UINT32_C(0x80000400));
      T64_CHECK_INT(machine->cpu.pc, T64_RETAIL_ENTRY_PC);
    }
    t64_machine_destroy(machine);
  }
  T64_CHECK_INT(allocator_data.release_errors, 0u);
  T64_CHECK_INT(allocator_data.outstanding_count, 0u);
  free(image);
}

static void case_entry(void) {
  allocator_state allocator_data = {0};
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, &allocator_data);
  uint8_t *image = (uint8_t *)malloc(IMAGE_BYTES);
  t64_machine *machine;
  bounded_run run;

  T64_CHECK(image != NULL);
  if (image == NULL) {
    return;
  }
  fill_authored_image(image, IMAGE_BYTES, FIRST_OPCODE);
  machine = create_retail_machine(&host);
  T64_CHECK(machine != NULL);
  if (machine != NULL) {
    if (admit_authored(machine, image, FIRST_OPCODE)) {
      T64_CHECK_INT(machine->boot.boot_entry_pc, UINT32_C(0x80000400));
      run = run_bounded(machine, T64_STOP_INSTRUCTION_COUNT, UINT64_C(1));
      T64_CHECK_INT(run.status, T64_STATUS_OK);
      T64_CHECK_INT(run.stop_reason, T64_STOP_REASON_INSTRUCTION_COUNT);
      T64_CHECK(run.retired);
      T64_CHECK(!run.stalled);
      T64_CHECK_INT(run.retirement_count, 1u);
      T64_CHECK_INT(run.retirement_tick, 1u);
      T64_CHECK_INT(run.retirement_pc, T64_RETAIL_ENTRY_PC);
      T64_CHECK_INT(run.retirement_opcode, FIRST_OPCODE);
    }
    t64_machine_destroy(machine);
  }
  T64_CHECK_INT(allocator_data.release_errors, 0u);
  T64_CHECK_INT(allocator_data.outstanding_count, 0u);
  free(image);
}

static void case_file_fixture(void) {
  const char *path = getenv("T64_TEST_RETAIL_ROM_PATH");
  allocator_state allocator_data = {0};
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, &allocator_data);
  uint8_t *image = read_fixture(path);
  t64_machine *machine;
  bounded_run run;

  if (image == NULL) {
    return;
  }
  machine = create_retail_machine(&host);
  T64_CHECK(machine != NULL);
  if (machine != NULL) {
    if (admit_authored(machine, image, FIRST_OPCODE)) {
      run = run_bounded(machine, T64_STOP_INSTRUCTION_COUNT, UINT64_C(1));
      T64_CHECK_INT(run.status, T64_STATUS_OK);
      T64_CHECK(run.retired);
      T64_CHECK_INT(run.retirement_count, 1u);
      T64_CHECK_INT(run.retirement_tick, 1u);
      T64_CHECK_INT(run.retirement_pc, T64_RETAIL_ENTRY_PC);
      T64_CHECK_INT(run.retirement_opcode, FIRST_OPCODE);
    }
    /* The public path passes only the five published identifiers, so the
     * authored fixture's CRC is an unknown CIC and admission is refused. */
    T64_CHECK_INT(t64_machine_admit_rom(machine, image, IMAGE_BYTES),
                  T64_STATUS_INVALID_ROM);
    t64_machine_destroy(machine);
  }
  T64_CHECK_INT(allocator_data.release_errors, 0u);
  T64_CHECK_INT(allocator_data.outstanding_count, 0u);
  free(image);
}

static void case_stall(void) {
  allocator_state allocator_data = {0};
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, &allocator_data);
  uint8_t *image = (uint8_t *)malloc(IMAGE_BYTES);
  t64_machine *machine;
  bounded_run run;

  T64_CHECK(image != NULL);
  if (image == NULL) {
    return;
  }
  fill_authored_image(image, IMAGE_BYTES, UNSUPPORTED_OPCODE);
  machine = create_retail_machine(&host);
  T64_CHECK(machine != NULL);
  if (machine != NULL) {
    if (admit_authored(machine, image, UNSUPPORTED_OPCODE)) {
      run = run_bounded(machine, T64_STOP_GUEST_TICK, UINT64_C(8));
      T64_CHECK_INT(run.status, T64_STATUS_OK);
      T64_CHECK_INT(run.stop_reason, T64_STOP_REASON_CPU_UNSUPPORTED);
      T64_CHECK_INT(run.retirement_count, 0u);
      T64_CHECK(!run.retired);
      T64_CHECK(run.stalled);
    }
    t64_machine_destroy(machine);
  }
  T64_CHECK_INT(allocator_data.release_errors, 0u);
  T64_CHECK_INT(allocator_data.outstanding_count, 0u);
  free(image);
}

/* Admit one encoding, advance for exactly one instruction and assert the same
 * first CPU_ENTRY and CPU_RETIREMENT as every other encoding. */
static void assert_first_retirement(uint8_t *image, uint32_t crc,
                                    const t64_host_allocator *host) {
  t64_machine *machine = create_retail_machine(host);

  T64_CHECK(machine != NULL);
  if (machine != NULL) {
    if (admit_authored_with_crc(machine, image, FIRST_OPCODE, crc)) {
      bounded_run run =
          run_bounded(machine, T64_STOP_INSTRUCTION_COUNT, UINT64_C(1));

      T64_CHECK_INT(run.status, T64_STATUS_OK);
      T64_CHECK_INT(run.stop_reason, T64_STOP_REASON_INSTRUCTION_COUNT);
      T64_CHECK(run.retired);
      T64_CHECK(!run.stalled);
      T64_CHECK_INT(run.retirement_count, 1u);
      T64_CHECK_INT(run.retirement_tick, 1u);
      T64_CHECK_INT(run.retirement_pc, T64_RETAIL_ENTRY_PC);
      T64_CHECK_INT(run.retirement_opcode, FIRST_OPCODE);
    }
    t64_machine_destroy(machine);
  }
}

/* The same authored image in .z64, .n64 and .v64 form admits under one
 * canonical table row, and each retires the same first (pc, opcode, tick). */
static void case_cross_order(void) {
  allocator_state allocator_data = {0};
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, &allocator_data);
  uint8_t *image = (uint8_t *)malloc(IMAGE_BYTES);
  uint32_t canonical_crc;

  T64_CHECK(image != NULL);
  if (image == NULL) {
    return;
  }
  fill_authored_image(image, IMAGE_BYTES, FIRST_OPCODE);
  canonical_crc =
      reference_crc32(image + IPL3_WINDOW_OFFSET, IPL3_WINDOW_BYTES);

  assert_first_retirement(image, canonical_crc, &host); /* .z64 */
  encode_byte_swapped(image, IMAGE_BYTES);
  assert_first_retirement(image, canonical_crc, &host); /* .n64 */
  encode_byte_swapped(image, IMAGE_BYTES);
  encode_word_reversed(image, IMAGE_BYTES);
  assert_first_retirement(image, canonical_crc, &host); /* .v64 */
  encode_word_reversed(image, IMAGE_BYTES);

  T64_CHECK_INT(allocator_data.release_errors, 0u);
  T64_CHECK_INT(allocator_data.outstanding_count, 0u);
  free(image);
}

/* A byte-swapped image whose only defect is an unknown CIC reports cic, not
 * order: the header is recognized, so order handling is not the cause. */
static void case_swapped_unknown_cic(void) {
  uint8_t *image = (uint8_t *)malloc(IMAGE_BYTES);
  t64_retail_metadata metadata;
  t64_retail_refusal refusal = T64_RETAIL_REFUSAL_NONE;

  T64_CHECK(image != NULL);
  if (image == NULL) {
    return;
  }
  fill_authored_image(image, IMAGE_BYTES, FIRST_OPCODE);
  encode_byte_swapped(image, IMAGE_BYTES);
  (void)memset(&metadata, 0, sizeof metadata);
  T64_CHECK_INT(
      t64_rom_retail_classify(image, IMAGE_BYTES, &metadata, &refusal),
      T64_RETAIL_ROM_UNKNOWN_CIC);
  T64_CHECK_INT(refusal, T64_RETAIL_REFUSAL_CIC);
  T64_CHECK_STR(t64_retail_refusal_label(refusal), "cic");
  free(image);
}

/* The bounded-run constants stay pinned: 1,000,000 guest ticks and a 30,000 ms
 * host wall deadline (T-22-09). */
/* The milestone target is whatever the header names, not a hardcoded pin: an
 * authored image whose header boot address is 0x80246000 yields that value
 * while the IPL3 entry stays 0xA4000040. */
static void case_header_entry(void) {
  allocator_state allocator_data = {0};
  const t64_host_allocator host =
      T64_HOST_ALLOCATOR_INIT(test_allocate, test_release, &allocator_data);
  uint8_t *image = (uint8_t *)malloc(IMAGE_BYTES);
  t64_machine *machine;

  T64_CHECK(image != NULL);
  if (image == NULL) {
    return;
  }
  fill_authored_image(image, IMAGE_BYTES, FIRST_OPCODE);
  image[0x08u] = 0x80u;
  image[0x09u] = 0x24u;
  image[0x0au] = 0x60u;
  image[0x0bu] = 0x00u;
  machine = create_retail_machine(&host);
  T64_CHECK(machine != NULL);
  if (machine != NULL) {
    if (admit_authored(machine, image, FIRST_OPCODE)) {
      T64_CHECK_INT(machine->boot.boot_entry_pc, UINT32_C(0x80246000));
      T64_CHECK_INT(machine->boot.entry_pc, T64_RETAIL_ENTRY_PC);
      T64_CHECK_INT(machine->cpu.pc, T64_RETAIL_ENTRY_PC);
      T64_CHECK_INT(t64_machine_reset(machine), T64_STATUS_OK);
      T64_CHECK_INT(machine->boot.boot_entry_pc, UINT32_C(0x80246000));
    }
    t64_machine_destroy(machine);
  }
  T64_CHECK_INT(allocator_data.release_errors, 0u);
  T64_CHECK_INT(allocator_data.outstanding_count, 0u);
  free(image);
}

static void case_bounds(void) {
  T64_CHECK_INT(T64_RETAIL_GUEST_TICK_BOUND, UINT64_C(1000000));
  T64_CHECK_INT(T64_RETAIL_WALL_MS, UINT32_C(30000));
}

int main(void) {
  case_entry();
  case_reset_seed();
  case_file_fixture();
  case_stall();
  case_cross_order();
  case_swapped_unknown_cic();
  case_header_entry();
  case_bounds();
  return T64_TEST_FINISH("unit.core.retail-boot");
}
