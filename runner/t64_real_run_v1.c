#include "t64_real_run_v1.h"

#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "t64_json.h"
#include "t64_jsonw.h"
#include "t64_sha256.h"

#define ARRAY_LEN(a) (sizeof(a) / sizeof((a)[0]))
#define MAX_BREAK_CODE UINT64_C(0xfffff)

static const char *const identity_keys[] = {
    "binding_sha256", "boot_policy_sha256", "core_build_sha256",
    "core_source_sha256", "input_sha256", "profile_id",
    "profile_sha256", "rom_sha256", "runner_build_sha256",
    "runner_source_sha256"};
static const char *const limit_keys[] = {"guest_ticks", "qualifying", "wall_ms"};
static const char *const progress_keys[] = {
    "guest_ticks", "milestones", "retired", "trace_lost"};
/* The additive core_stop diagnostic is allowed-but-optional: an omitted member
 * (or an explicit null) is accepted, and the five preserved keys stay required. */
static const char *const guest_allowed_keys[] = {
    "completion", "core_stop", "first_failure", "log_bytes", "log_sha256",
    "stop_kind"};
static const char *const guest_required_keys[] = {
    "completion", "first_failure", "log_bytes", "log_sha256", "stop_kind"};
static const char *const outer_guest_allowed_keys[] = {
    "completion", "core_stop", "first_failure", "log_bytes", "log_sha256",
    "stop_kind", "verdict"};
static const char *const outer_guest_required_keys[] = {
    "completion", "first_failure", "log_bytes", "log_sha256", "stop_kind",
    "verdict"};
static const char *const completion_keys[] = {
    "break_code", "opcode", "pc", "tick"};
static const char *const first_failure_keys[] = {
    "bus", "cause", "dma", "epc", "kind", "opcode", "pc", "tick"};
static const char *const failure_bus_keys[] = {"address", "kind", "value"};
/* The legacy dma keys stay required so a report that omits the object shape
 * is still refused; the PI-completion diagnostic keys are additive and
 * optional, keeping the preserved attempt-04 envelope parseable. */
static const char *const failure_dma_keys[] = {
    "cart_address", "dram_address", "length_register"};
static const char *const failure_dma_allowed_keys[] = {
    "cart_address", "dram_address", "expected_sha256", "length_register",
    "pi_range_read_count", "sp_range_read_count", "sp_step_log",
    "sp_step_log_overflow", "step", "step_log", "step_log_overflow",
    "transfer_sha256", "transfer_unavailable"};
static const char *const host_keys[] = {
    "child_exit", "child_signal", "report_valid", "status"};
static const char *const child_keys[] = {
    "guest", "guest_bound", "identity", "progress", "schema",
    "schema_version"};
static const char *const outer_keys[] = {
    "guest", "host", "identity", "limits", "progress", "schema",
    "schema_version"};
static const char *const base_stage_keys[] = {"name", "pc", "tick"};
static const char *const instruction_stage_keys[] = {
    "instruction", "name", "pc", "tick"};
static const char *const dma_stage_keys[] = {
    "cart_address", "dram_address", "length", "name", "pc", "tick"};
static const char *const elf_stage_keys[] = {
    "elf_sha256", "name", "pc", "tick"};
static const char *const completion_stage_keys[] = {
    "break_code", "name", "opcode", "pc", "tick"};

static const char *const stage_names[] = {
    "prepared-ipl3-entry", "ipl3-first-retire", "stage2-dma",
    "stage2-entry", "embedded-elf-load", "stage3-entry", "elf-entry",
    "completion-break"};
static const char *const stop_names[] = {
    "none", "refused", "guest-bound", "break", "unsupported",
    "output-overflow", "observer-error"};
/* Indexed by the core T64_STOP_REASON_* value (0..8). The writer indexes this
 * table by core_stop.reason, which the valid-model invariant bounds to 1..8. */
static const char *const core_stop_reason_names[] = {
    "none", "bound", "instruction-count", "frame-event-count", "halt",
    "quiescent", "resource-limit", "cpu-unsupported", "guest-completion"};
static const char *const core_stop_keys[] = {
    "opcode", "pc", "reason", "retired", "tick"};
static const char *const failure_names[] = {
    "none", "first-retirement-mismatch", "stage2-dma-mismatch",
    "completion-exception-mismatch", "completion-instruction-mismatch",
    "trace-lost", "guest-bound", "unsupported-execution",
    "observer-invariant"};
static const char *const failure_bus_names[] = {"none", "read32", "write32"};
static const char *const verdict_names[] = {
    "not-observed", "pass", "fail", "timeout"};
static const char *const host_names[] = {
    "ok", "refused", "wall-timeout", "child-exit", "invalid-report",
    "output-overflow", "io-error"};
static const char empty_sha256[] =
    "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855";

const char *t64_real_run_v1_stage_name(t64_real_run_v1_stage_kind kind) {
  if ((unsigned)kind >= ARRAY_LEN(stage_names)) {
    return NULL;
  }
  return stage_names[(unsigned)kind];
}

static size_t cstr_len(const char *s, size_t capacity) {
  size_t i;
  for (i = 0u; i < capacity; i++) {
    if (s[i] == '\0') {
      return i;
    }
  }
  return capacity;
}

static bool lower_hex_bytes(const char *s, size_t length) {
  size_t i;
  for (i = 0u; i < length; i++) {
    if (!((s[i] >= '0' && s[i] <= '9') ||
          (s[i] >= 'a' && s[i] <= 'f'))) {
      return false;
    }
  }
  return true;
}

/* Parse a validated lowercase hex string into its low 32 bits. A 16-digit pc
 * is the sign-extended 32-bit address the observer emits; the high digits are
 * discarded. */
static uint32_t hex_u32(const char *s, size_t digits) {
  uint32_t value = 0u;
  size_t i;
  for (i = 0u; i < digits; i++) {
    const char c = s[i];
    value = (value << 4) | (uint32_t)(c <= '9' ? c - '0' : c - 'a' + 10);
  }
  return value;
}

static bool digest_cstr(const char *s) {
  return s != NULL && cstr_len(s, T64_REAL_RUN_V1_DIGEST_SIZE) == 64u &&
         lower_hex_bytes(s, 64u);
}

static bool hex_cstr(const char *s, size_t text_size, size_t digits) {
  return s != NULL && digits + 1u <= text_size &&
         cstr_len(s, text_size) == digits && lower_hex_bytes(s, digits);
}

/* A diagnostic trace log must be printable ASCII and NUL-terminated within its
 * capacity. This keeps a raw binary/control byte from entering a committed
 * receipt through an escaped-but-nonprintable JSON string. */
static bool printable_cstr(const char *s, size_t capacity) {
  size_t i;
  if (s == NULL) {
    return false;
  }
  for (i = 0u; i < capacity; i++) {
    const unsigned char c = (unsigned char)s[i];
    if (c == 0u) {
      return true;
    }
    if (c < 0x20u || c > 0x7eu) {
      return false;
    }
  }
  return false;
}

static bool profile_id_cstr(const char *s) {
  size_t i;
  size_t length;
  if (s == NULL) {
    return false;
  }
  length = cstr_len(s, T64_REAL_RUN_V1_PROFILE_ID_SIZE);
  if (length == 0u || length > 64u) {
    return false;
  }
  for (i = 0u; i < length; i++) {
    char c = s[i];
    if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
          (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-')) {
      return false;
    }
  }
  return true;
}

static bool identity_valid(const t64_real_run_v1_identity *identity) {
  return identity != NULL && digest_cstr(identity->rom_sha256) &&
         profile_id_cstr(identity->profile_id) &&
         digest_cstr(identity->profile_sha256) &&
         digest_cstr(identity->boot_policy_sha256) &&
         digest_cstr(identity->binding_sha256) &&
         digest_cstr(identity->input_sha256) &&
         digest_cstr(identity->core_build_sha256) &&
         digest_cstr(identity->core_source_sha256) &&
         digest_cstr(identity->runner_build_sha256) &&
         digest_cstr(identity->runner_source_sha256);
}

static bool identity_equal(const t64_real_run_v1_identity *a,
                           const t64_real_run_v1_identity *b) {
  return strcmp(a->rom_sha256, b->rom_sha256) == 0 &&
         strcmp(a->profile_id, b->profile_id) == 0 &&
         strcmp(a->profile_sha256, b->profile_sha256) == 0 &&
         strcmp(a->boot_policy_sha256, b->boot_policy_sha256) == 0 &&
         strcmp(a->binding_sha256, b->binding_sha256) == 0 &&
         strcmp(a->input_sha256, b->input_sha256) == 0 &&
         strcmp(a->core_build_sha256, b->core_build_sha256) == 0 &&
         strcmp(a->core_source_sha256, b->core_source_sha256) == 0 &&
         strcmp(a->runner_build_sha256, b->runner_build_sha256) == 0 &&
         strcmp(a->runner_source_sha256, b->runner_source_sha256) == 0;
}

static bool sha_for_bytes(const uint8_t *bytes, size_t length, char output[65]) {
  static const uint8_t empty[1] = {0u};
  uint8_t digest[T64_SHA256_DIGEST_SIZE];
  t64_sha256_ctx hash;
  if (length > 0u && bytes == NULL) {
    return false;
  }
  if (bytes == NULL) {
    bytes = empty;
  }
  t64_sha256_init(&hash);
  t64_sha256_update(&hash, bytes, length);
  t64_sha256_final(&hash, digest);
  t64_sha256_hex(digest, output);
  return true;
}

static bool expected_boot_stage_valid(
    const t64_real_run_v1_stage_expectation *stage, size_t index) {
  if (stage == NULL ||
      !hex_cstr(stage->pc, sizeof stage->pc, 16u)) {
    return false;
  }
  switch (index) {
  case T64_REAL_RUN_V1_STAGE_IPL3_FIRST_RETIRE:
    return hex_cstr(stage->detail.instruction,
                    sizeof stage->detail.instruction, 8u);
  case T64_REAL_RUN_V1_STAGE_STAGE2_DMA:
    return stage->detail.dma.dram_address <= UINT32_MAX &&
           stage->detail.dma.cart_address <= UINT32_MAX &&
           stage->detail.dma.length > 0u &&
           stage->detail.dma.length <= T64_REAL_RUN_V1_MAX_DMA_BYTES;
  case T64_REAL_RUN_V1_STAGE_EMBEDDED_ELF_LOAD:
    return digest_cstr(stage->detail.elf_sha256);
  case T64_REAL_RUN_V1_STAGE_PREPARED_IPL3_ENTRY:
  case T64_REAL_RUN_V1_STAGE_STAGE2_ENTRY:
  case T64_REAL_RUN_V1_STAGE_STAGE3_ENTRY:
  case T64_REAL_RUN_V1_STAGE_ELF_ENTRY:
    return true;
  case T64_REAL_RUN_V1_STAGE_COMPLETION_BREAK:
    break;
  }
  return false;
}

static bool expected_valid(const t64_real_run_v1_expected *expected) {
  char digest[65];
  char opcode[9];
  uint64_t encoded;
  int count;
  size_t i;
  if (expected == NULL || !identity_valid(&expected->identity) ||
      expected->wall_ms != T64_REAL_RUN_V1_WALL_MS ||
      expected->guest_bound == 0u ||
      expected->guest_bound > T64_REAL_RUN_V1_GUEST_TICKS_LONG_CAP ||
      (expected->qualifying &&
       ((expected->guest_bound != T64_REAL_RUN_V1_GUEST_TICKS &&
         expected->guest_bound != T64_REAL_RUN_V1_GUEST_TICKS_LONGFORM) ||
        expected->allow_shorter_nonqualifying_bound ||
        expected->allow_longer_nonqualifying_bound)) ||
      (!expected->qualifying &&
       expected->guest_bound < T64_REAL_RUN_V1_GUEST_TICKS &&
       !expected->allow_shorter_nonqualifying_bound) ||
      (!expected->qualifying &&
       expected->guest_bound > T64_REAL_RUN_V1_GUEST_TICKS &&
       !expected->allow_longer_nonqualifying_bound) ||
      (!expected->qualifying && expected->allow_longer_nonqualifying_bound &&
       expected->guest_bound <= T64_REAL_RUN_V1_GUEST_TICKS) ||
      expected->expected_log_bytes > T64_REAL_RUN_V1_MAX_LOG_BYTES ||
      (expected->expected_log_bytes > 0u && expected->expected_log == NULL) ||
      expected->expected_log_sha256[64] != '\0' ||
      !digest_cstr(expected->expected_log_sha256) ||
      !hex_cstr(expected->completion_pc, sizeof expected->completion_pc, 16u) ||
      !hex_cstr(expected->completion_opcode,
                sizeof expected->completion_opcode, 8u) ||
      expected->completion_break_code != 13u) {
    return false;
  }
  for (i = 0u; i < T64_REAL_RUN_V1_EXPECTED_BOOT_STAGES; i++) {
    if (!expected_boot_stage_valid(&expected->expected_boot_stages[i], i)) {
      return false;
    }
  }
  if (!sha_for_bytes(expected->expected_log, expected->expected_log_bytes,
                     digest) ||
      strcmp(digest, expected->expected_log_sha256) != 0) {
    return false;
  }
  /* MIPS BREAK places its code in bits 25:16 and funct 0x0d in bits 5:0.
   * Check the opcode pin against the independently sealed source code. */
  encoded = (expected->completion_break_code << 16) | UINT64_C(0x0d);
  count = snprintf(opcode, sizeof opcode, "%08" PRIx64, encoded);
  return count == 8 && strcmp(opcode, expected->completion_opcode) == 0;
}

static bool node_string(const t64_json_node *node, char *out, size_t capacity) {
  if (node == NULL || node->type != T64_JSON_STRING || capacity == 0u ||
      node->len >= capacity || memchr(node->str, '\0', node->len) != NULL) {
    return false;
  }
  memcpy(out, node->str, node->len);
  out[node->len] = '\0';
  return true;
}

static bool node_u64(const t64_json_node *object, const char *key,
                     uint64_t *out) {
  return t64_json_u64_string(t64_json_get(object, key), out) != 0;
}

static bool node_bool(const t64_json_node *object, const char *key,
                      bool *out) {
  const t64_json_node *node = t64_json_get(object, key);
  if (node == NULL || node->type != T64_JSON_BOOL) {
    return false;
  }
  *out = node->num != 0;
  return true;
}

static bool check_exact_keys(const t64_json_node *object,
                             const char *const *keys, size_t key_count) {
  return t64_json_check_keys(object, keys, key_count, keys, key_count, NULL) ==
         T64_JSON_KEYS_OK;
}

static int string_index(const t64_json_node *node, const char *const *names,
                        size_t count) {
  size_t i;
  if (node == NULL || node->type != T64_JSON_STRING) {
    return -1;
  }
  for (i = 0u; i < count; i++) {
    size_t length = strlen(names[i]);
    if (node->len == length && memcmp(node->str, names[i], length) == 0) {
      return (int)i;
    }
  }
  return -1;
}

static bool parse_identity(const t64_json_node *object,
                           t64_real_run_v1_identity *identity) {
  return check_exact_keys(object, identity_keys, ARRAY_LEN(identity_keys)) &&
         node_string(t64_json_get(object, "rom_sha256"),
                     identity->rom_sha256, sizeof identity->rom_sha256) &&
         node_string(t64_json_get(object, "profile_id"), identity->profile_id,
                     sizeof identity->profile_id) &&
         node_string(t64_json_get(object, "profile_sha256"),
                     identity->profile_sha256,
                     sizeof identity->profile_sha256) &&
         node_string(t64_json_get(object, "boot_policy_sha256"),
                     identity->boot_policy_sha256,
                     sizeof identity->boot_policy_sha256) &&
         node_string(t64_json_get(object, "binding_sha256"),
                     identity->binding_sha256,
                     sizeof identity->binding_sha256) &&
         node_string(t64_json_get(object, "input_sha256"),
                     identity->input_sha256, sizeof identity->input_sha256) &&
         node_string(t64_json_get(object, "core_build_sha256"),
                     identity->core_build_sha256,
                     sizeof identity->core_build_sha256) &&
         node_string(t64_json_get(object, "core_source_sha256"),
                     identity->core_source_sha256,
                     sizeof identity->core_source_sha256) &&
         node_string(t64_json_get(object, "runner_build_sha256"),
                     identity->runner_build_sha256,
                     sizeof identity->runner_build_sha256) &&
         node_string(t64_json_get(object, "runner_source_sha256"),
                     identity->runner_source_sha256,
                     sizeof identity->runner_source_sha256) &&
         identity_valid(identity);
}

static bool parse_completion(const t64_json_node *node,
                             t64_real_run_v1_guest_observation *guest) {
  if (node == NULL || node->type == T64_JSON_NULL) {
    guest->has_completion = false;
    return node != NULL;
  }
  if (!check_exact_keys(node, completion_keys, ARRAY_LEN(completion_keys)) ||
      !node_u64(node, "break_code", &guest->break_code) ||
      !node_string(t64_json_get(node, "opcode"), guest->completion_opcode,
                   sizeof guest->completion_opcode) ||
      !node_string(t64_json_get(node, "pc"), guest->completion_pc,
                   sizeof guest->completion_pc) ||
      !node_u64(node, "tick", &guest->completion_tick) ||
      !hex_cstr(guest->completion_pc, sizeof guest->completion_pc, 16u) ||
      !hex_cstr(guest->completion_opcode, sizeof guest->completion_opcode, 8u) ||
      guest->break_code > MAX_BREAK_CODE) {
    return false;
  }
  guest->has_completion = true;
  return true;
}

static bool parse_optional_u64_node(const t64_json_node *node, bool *present,
                                    uint64_t *value) {
  if (node == NULL || present == NULL || value == NULL) {
    return false;
  }
  if (node->type == T64_JSON_NULL) {
    *present = false;
    *value = 0u;
    return true;
  }
  *present = true;
  return t64_json_u64_string(node, value) != 0;
}

static bool parse_optional_string_node(const t64_json_node *node,
                                       bool *present, char *output,
                                       size_t capacity) {
  if (node == NULL || present == NULL || output == NULL || capacity == 0u) {
    return false;
  }
  if (node->type == T64_JSON_NULL) {
    *present = false;
    output[0] = '\0';
    return true;
  }
  *present = true;
  return node_string(node, output, capacity);
}

/* Additive members may be absent entirely (a pre-extension report) or present
 * as null; both mean "no value". */
static bool parse_optional_u64_member(const t64_json_node *object,
                                      const char *key, bool *present,
                                      uint64_t *value) {
  const t64_json_node *node;
  if (object == NULL || key == NULL || present == NULL || value == NULL) {
    return false;
  }
  node = t64_json_get(object, key);
  if (node == NULL) {
    *present = false;
    *value = 0u;
    return true;
  }
  return parse_optional_u64_node(node, present, value);
}

static bool parse_optional_string_member(const t64_json_node *object,
                                         const char *key, bool *present,
                                         char *output, size_t capacity) {
  const t64_json_node *node;
  if (object == NULL || key == NULL || present == NULL || output == NULL ||
      capacity == 0u) {
    return false;
  }
  node = t64_json_get(object, key);
  if (node == NULL) {
    *present = false;
    output[0] = '\0';
    return true;
  }
  return parse_optional_string_node(node, present, output, capacity);
}

static bool parse_first_failure(const t64_json_node *node,
                                t64_real_run_v1_first_failure *failure) {
  const t64_json_node *bus;
  const t64_json_node *dma;
  uint64_t value;
  int index;
  if (node == NULL || failure == NULL) {
    return false;
  }
  memset(failure, 0, sizeof *failure);
  if (node->type == T64_JSON_NULL) {
    return true;
  }
  if (!check_exact_keys(node, first_failure_keys,
                        ARRAY_LEN(first_failure_keys))) {
    return false;
  }
  index = string_index(t64_json_get(node, "kind"), failure_names,
                       ARRAY_LEN(failure_names));
  if (index <= T64_REAL_RUN_V1_FAILURE_NONE ||
      !node_u64(node, "tick", &failure->tick) ||
      !parse_optional_string_node(t64_json_get(node, "pc"),
                                  &failure->has_pc, failure->pc,
                                  sizeof failure->pc) ||
      !parse_optional_string_node(t64_json_get(node, "opcode"),
                                  &failure->has_opcode, failure->opcode,
                                  sizeof failure->opcode) ||
      !parse_optional_u64_node(t64_json_get(node, "cause"),
                               &failure->has_cause, &value) ||
      value > UINT32_MAX ||
      !parse_optional_string_node(t64_json_get(node, "epc"),
                                  &failure->has_epc, failure->epc,
                                  sizeof failure->epc)) {
    return false;
  }
  failure->present = true;
  failure->kind = (t64_real_run_v1_failure_kind)index;
  failure->cause = (uint32_t)value;

  bus = t64_json_get(node, "bus");
  if (bus == NULL) return false;
  if (bus->type != T64_JSON_NULL) {
    int bus_index = string_index(t64_json_get(bus, "kind"),
                                 failure_bus_names,
                                 ARRAY_LEN(failure_bus_names));
    if (!check_exact_keys(bus, failure_bus_keys,
                          ARRAY_LEN(failure_bus_keys)) ||
        bus_index <= T64_REAL_RUN_V1_BUS_NONE ||
        !node_u64(bus, "address", &value) || value > UINT32_MAX) {
      return false;
    }
    failure->bus_kind = (t64_real_run_v1_bus_kind)bus_index;
    failure->bus_address = (uint32_t)value;
    if (!node_u64(bus, "value", &value) || value > UINT32_MAX) {
      return false;
    }
    failure->bus_value = (uint32_t)value;
    failure->has_bus = true;
  }

  dma = t64_json_get(node, "dma");
  if (dma == NULL) return false;
  if (dma->type != T64_JSON_NULL) {
    bool has_unavailable = false;
    bool has_transfer_sha = false;
    bool has_expected_sha = false;
    bool has_step_log = false;
    bool has_overflow = false;
    bool has_count = false;
    bool has_sp_log = false;
    bool has_sp_overflow = false;
    bool has_sp_count = false;
    uint64_t sp_overflow_value = 0u;
    if (t64_json_check_keys(dma, failure_dma_allowed_keys,
                            ARRAY_LEN(failure_dma_allowed_keys),
                            failure_dma_keys, ARRAY_LEN(failure_dma_keys),
                            NULL) != T64_JSON_KEYS_OK) {
      return false;
    }
    if (!parse_optional_u64_node(t64_json_get(dma, "dram_address"),
                                 &failure->has_dma_dram_address, &value) ||
        (failure->has_dma_dram_address && value > UINT32_MAX)) {
      return false;
    }
    failure->dma_dram_address = (uint32_t)value;
    if (!parse_optional_u64_node(t64_json_get(dma, "cart_address"),
                                 &failure->has_dma_cart_address, &value) ||
        (failure->has_dma_cart_address && value > UINT32_MAX)) {
      return false;
    }
    failure->dma_cart_address = (uint32_t)value;
    if (!parse_optional_u64_node(t64_json_get(dma, "length_register"),
                                 &failure->has_dma_length_register, &value) ||
        (failure->has_dma_length_register && value > UINT32_MAX)) {
      return false;
    }
    failure->dma_length_register = (uint32_t)value;
    if (!parse_optional_u64_member(dma, "step",
                                   &failure->has_pi_complete_probe, &value) ||
        (failure->has_pi_complete_probe && value > UINT8_MAX)) {
      return false;
    }
    failure->pi_complete_step = (uint8_t)value;
    if (!parse_optional_u64_member(dma, "transfer_unavailable",
                                   &has_unavailable, &value) ||
        (has_unavailable && value > 1u)) {
      return false;
    }
    failure->pi_complete_transfer_unavailable = has_unavailable && value != 0u;
    if (!parse_optional_string_member(
            dma, "transfer_sha256", &has_transfer_sha,
            failure->pi_complete_transfer_sha,
            sizeof failure->pi_complete_transfer_sha) ||
        (has_transfer_sha &&
         !digest_cstr(failure->pi_complete_transfer_sha))) {
      return false;
    }
    if (!parse_optional_string_member(
            dma, "expected_sha256", &has_expected_sha,
            failure->pi_complete_expected_sha,
            sizeof failure->pi_complete_expected_sha) ||
        (has_expected_sha &&
         !digest_cstr(failure->pi_complete_expected_sha))) {
      return false;
    }
    if (!parse_optional_string_member(dma, "step_log", &has_step_log,
                                      failure->step_log,
                                      sizeof failure->step_log) ||
        !parse_optional_u64_member(dma, "step_log_overflow", &has_overflow,
                                   &value) ||
        (has_overflow && value > 1u)) {
      return false;
    }
    failure->step_log_overflow = has_overflow && value != 0u;
    if (!parse_optional_u64_member(dma, "pi_range_read_count", &has_count,
                                   &value)) {
      return false;
    }
    failure->pi_range_read_count = value;
    failure->has_step_log = has_step_log;
    if (!parse_optional_string_member(dma, "sp_step_log", &has_sp_log,
                                      failure->sp_step_log,
                                      sizeof failure->sp_step_log) ||
        !parse_optional_u64_member(dma, "sp_step_log_overflow",
                                   &has_sp_overflow, &sp_overflow_value) ||
        (has_sp_overflow && sp_overflow_value > 1u) ||
        !parse_optional_u64_member(dma, "sp_range_read_count", &has_sp_count,
                                   &failure->sp_range_read_count)) {
      return false;
    }
    failure->has_sp_step_log = has_sp_log;
    failure->sp_step_log_overflow = has_sp_overflow && sp_overflow_value != 0u;
    /* A dma object must carry at least one legacy value, the PI-completion
     * probe, the PI trace log, or the SP trace log. */
    if (!failure->has_dma_dram_address && !failure->has_dma_cart_address &&
        !failure->has_dma_length_register &&
        !failure->has_pi_complete_probe && !failure->has_step_log &&
        !failure->has_sp_step_log) {
      return false;
    }
    if (failure->has_pi_complete_probe) {
      /* A probe always records the step and the expected digest, and records
       * the observed digest exactly when the hash was computable. */
      if (!has_unavailable || !has_expected_sha ||
          has_transfer_sha == failure->pi_complete_transfer_unavailable) {
        return false;
      }
    } else if (has_unavailable || has_transfer_sha || has_expected_sha) {
      return false;
    }
    /* The trace log's two companion members travel with it. */
    if (failure->has_step_log) {
      if (!has_overflow || !has_count) {
        return false;
      }
    } else if (has_overflow || has_count) {
      return false;
    }
    /* The SP trace log's two companions travel with it, and the log must be
     * printable ASCII. */
    if (failure->has_sp_step_log) {
      if (!has_sp_overflow || !has_sp_count ||
          !printable_cstr(failure->sp_step_log,
                          sizeof failure->sp_step_log)) {
        return false;
      }
    } else if (has_sp_overflow || has_sp_count) {
      return false;
    }
  }
  return true;
}

/* Parse the additive core_stop object. An absent member or an explicit null
 * leaves has_core_stop false. A present object requires exactly the five
 * documented keys, a known core reason (1..8), and tick/retired; pc/opcode are
 * nullable but, when non-null, must be the documented fixed-width lowercase
 * hex. */
static bool parse_core_stop(const t64_json_node *node, bool *has_core_stop,
                            t64_real_run_v1_core_stop *core_stop) {
  bool has_pc = false;
  bool has_opcode = false;
  char pc_text[T64_REAL_RUN_V1_PC_SIZE];
  char opcode_text[T64_REAL_RUN_V1_OPCODE_SIZE];
  int index;
  if (has_core_stop == NULL || core_stop == NULL) {
    return false;
  }
  *has_core_stop = false;
  memset(core_stop, 0, sizeof *core_stop);
  if (node == NULL || node->type == T64_JSON_NULL) {
    return true;
  }
  if (!check_exact_keys(node, core_stop_keys, ARRAY_LEN(core_stop_keys))) {
    return false;
  }
  index = string_index(t64_json_get(node, "reason"), core_stop_reason_names,
                       ARRAY_LEN(core_stop_reason_names));
  if (index <= 0 ||
      !node_u64(node, "tick", &core_stop->tick) ||
      !node_u64(node, "retired", &core_stop->retired) ||
      !parse_optional_string_node(t64_json_get(node, "pc"), &has_pc, pc_text,
                                  sizeof pc_text) ||
      (has_pc && !hex_cstr(pc_text, sizeof pc_text, 16u)) ||
      !parse_optional_string_node(t64_json_get(node, "opcode"), &has_opcode,
                                  opcode_text, sizeof opcode_text) ||
      (has_opcode && !hex_cstr(opcode_text, sizeof opcode_text, 8u))) {
    return false;
  }
  core_stop->reason = (uint32_t)index;
  core_stop->has_pc = has_pc;
  if (has_pc) {
    core_stop->pc = hex_u32(pc_text, 16u);
  }
  core_stop->has_opcode = has_opcode;
  if (has_opcode) {
    core_stop->opcode = hex_u32(opcode_text, 8u);
  }
  *has_core_stop = true;
  return true;
}

static bool parse_guest(const t64_json_node *node, bool with_verdict,
                        t64_real_run_v1_guest_observation *guest,
                        t64_real_run_v1_verdict *verdict) {
  const char *const *allowed =
      with_verdict ? outer_guest_allowed_keys : guest_allowed_keys;
  const char *const *required =
      with_verdict ? outer_guest_required_keys : guest_required_keys;
  size_t allowed_count = with_verdict ? ARRAY_LEN(outer_guest_allowed_keys)
                                      : ARRAY_LEN(guest_allowed_keys);
  size_t required_count = with_verdict ? ARRAY_LEN(outer_guest_required_keys)
                                       : ARRAY_LEN(guest_required_keys);
  int index;
  memset(guest, 0, sizeof *guest);
  if (t64_json_check_keys(node, allowed, allowed_count, required,
                          required_count, NULL) != T64_JSON_KEYS_OK ||
      !parse_completion(t64_json_get(node, "completion"), guest) ||
      !parse_core_stop(t64_json_get(node, "core_stop"), &guest->has_core_stop,
                       &guest->core_stop) ||
      !parse_first_failure(t64_json_get(node, "first_failure"),
                           &guest->first_failure) ||
      !node_u64(node, "log_bytes", &guest->log_bytes) ||
      !node_string(t64_json_get(node, "log_sha256"), guest->log_sha256,
                   sizeof guest->log_sha256) ||
      !digest_cstr(guest->log_sha256) ||
      guest->log_bytes > T64_REAL_RUN_V1_MAX_LOG_BYTES) {
    return false;
  }
  index = string_index(t64_json_get(node, "stop_kind"), stop_names,
                       ARRAY_LEN(stop_names));
  if (index < 0) {
    return false;
  }
  guest->stop_kind = (t64_real_run_v1_stop_kind)index;
  if (with_verdict) {
    index = string_index(t64_json_get(node, "verdict"), verdict_names,
                         ARRAY_LEN(verdict_names));
    if (index < 0) {
      return false;
    }
    *verdict = (t64_real_run_v1_verdict)index;
  }
  return true;
}

static bool parse_stage(const t64_json_node *node,
                        t64_real_run_v1_stage *stage) {
  const t64_json_node *name = t64_json_get(node, "name");
  const char *const *keys = base_stage_keys;
  size_t key_count = ARRAY_LEN(base_stage_keys);
  int index = string_index(name, stage_names, ARRAY_LEN(stage_names));
  if (index < 0) {
    return false;
  }
  stage->kind = (t64_real_run_v1_stage_kind)index;
  if (stage->kind == T64_REAL_RUN_V1_STAGE_IPL3_FIRST_RETIRE) {
    keys = instruction_stage_keys;
    key_count = ARRAY_LEN(instruction_stage_keys);
  } else if (stage->kind == T64_REAL_RUN_V1_STAGE_STAGE2_DMA) {
    keys = dma_stage_keys;
    key_count = ARRAY_LEN(dma_stage_keys);
  } else if (stage->kind == T64_REAL_RUN_V1_STAGE_EMBEDDED_ELF_LOAD) {
    keys = elf_stage_keys;
    key_count = ARRAY_LEN(elf_stage_keys);
  } else if (stage->kind == T64_REAL_RUN_V1_STAGE_COMPLETION_BREAK) {
    keys = completion_stage_keys;
    key_count = ARRAY_LEN(completion_stage_keys);
  }
  if (!check_exact_keys(node, keys, key_count) ||
      !node_string(t64_json_get(node, "pc"), stage->pc, sizeof stage->pc) ||
      !hex_cstr(stage->pc, sizeof stage->pc, 16u) ||
      !node_u64(node, "tick", &stage->tick)) {
    return false;
  }
  switch (stage->kind) {
  case T64_REAL_RUN_V1_STAGE_IPL3_FIRST_RETIRE:
    return node_string(t64_json_get(node, "instruction"),
                       stage->detail.instruction,
                       sizeof stage->detail.instruction) &&
           hex_cstr(stage->detail.instruction,
                    sizeof stage->detail.instruction, 8u);
  case T64_REAL_RUN_V1_STAGE_STAGE2_DMA:
    return node_u64(node, "dram_address", &stage->detail.dma.dram_address) &&
           node_u64(node, "cart_address", &stage->detail.dma.cart_address) &&
           node_u64(node, "length", &stage->detail.dma.length) &&
           stage->detail.dma.dram_address <= UINT32_MAX &&
           stage->detail.dma.cart_address <= UINT32_MAX &&
           stage->detail.dma.length > 0u &&
           stage->detail.dma.length <= T64_REAL_RUN_V1_MAX_DMA_BYTES;
  case T64_REAL_RUN_V1_STAGE_EMBEDDED_ELF_LOAD:
    return node_string(t64_json_get(node, "elf_sha256"),
                       stage->detail.elf_sha256,
                       sizeof stage->detail.elf_sha256) &&
           digest_cstr(stage->detail.elf_sha256);
  case T64_REAL_RUN_V1_STAGE_COMPLETION_BREAK:
    return node_u64(node, "break_code",
                    &stage->detail.completion.break_code) &&
           stage->detail.completion.break_code <= MAX_BREAK_CODE &&
           node_string(t64_json_get(node, "opcode"),
                       stage->detail.completion.opcode,
                       sizeof stage->detail.completion.opcode) &&
           hex_cstr(stage->detail.completion.opcode,
                    sizeof stage->detail.completion.opcode, 8u);
  case T64_REAL_RUN_V1_STAGE_PREPARED_IPL3_ENTRY:
  case T64_REAL_RUN_V1_STAGE_STAGE2_ENTRY:
  case T64_REAL_RUN_V1_STAGE_STAGE3_ENTRY:
  case T64_REAL_RUN_V1_STAGE_ELF_ENTRY:
    return true;
  }
  return false;
}

static bool parse_progress(const t64_json_node *node, bool *known,
                           uint64_t *guest_ticks, uint64_t *retired,
                           bool *trace_lost, size_t *stage_count,
                           t64_real_run_v1_stage stages[
                               T64_REAL_RUN_V1_MAX_STAGES]) {
  const t64_json_node *item;
  size_t i = 0u;
  if (node == NULL) {
    return false;
  }
  if (node->type == T64_JSON_NULL) {
    *known = false;
    *guest_ticks = 0u;
    *retired = 0u;
    *trace_lost = false;
    *stage_count = 0u;
    return true;
  }
  if (!check_exact_keys(node, progress_keys, ARRAY_LEN(progress_keys)) ||
      !node_u64(node, "guest_ticks", guest_ticks) ||
      !node_u64(node, "retired", retired) ||
      !node_bool(node, "trace_lost", trace_lost)) {
    return false;
  }
  {
    const t64_json_node *array = t64_json_get(node, "milestones");
    if (array == NULL || array->type != T64_JSON_ARRAY ||
        array->count > T64_REAL_RUN_V1_MAX_STAGES) {
      return false;
    }
    *stage_count = array->count;
    for (item = array->first; item != NULL; item = item->next) {
      if (i >= T64_REAL_RUN_V1_MAX_STAGES || !parse_stage(item, &stages[i])) {
        return false;
      }
      i++;
    }
  }
  *known = true;
  return true;
}

static bool parse_schema(const t64_json_node *root, const char *name) {
  const t64_json_node *schema = t64_json_get(root, "schema");
  const t64_json_node *version = t64_json_get(root, "schema_version");
  return root != NULL && root->type == T64_JSON_OBJECT &&
         schema != NULL && schema->type == T64_JSON_STRING &&
         schema->len == strlen(name) &&
         memcmp(schema->str, name, schema->len) == 0 && version != NULL &&
         version->type == T64_JSON_INT && version->num == 1;
}

static bool parse_document(const uint8_t *bytes, size_t length,
                           t64_json_doc *doc) {
  t64_json_limits limits;
  t64_json_error error;
  char canonical[T64_REAL_RUN_V1_MAX_BYTES];
  size_t canonical_length = 0u;
  t64_jsonw writer;
  if (bytes == NULL || length == 0u || length > T64_REAL_RUN_V1_MAX_BYTES) {
    return false;
  }
  t64_json_limits_default(&limits);
  limits.max_input = T64_REAL_RUN_V1_MAX_BYTES;
  if (t64_json_parse(bytes, length, &limits, doc, &error) != 0) {
    return false;
  }
  t64_jsonw_init(&writer, canonical, sizeof canonical);
  if (t64_jsonw_node(&writer, doc->root) != T64_JSONW_OK ||
      t64_jsonw_finish(&writer, &canonical_length) != T64_JSONW_OK ||
      canonical_length != length || memcmp(canonical, bytes, length) != 0) {
    t64_json_free(doc);
    return false;
  }
  return true;
}

static bool identity_matches(const t64_real_run_v1_identity *identity,
                             const t64_real_run_v1_expected *expected) {
  return identity_valid(identity) &&
         identity_equal(identity, &expected->identity);
}

static bool progress_and_guest_valid(
    const t64_real_run_v1_expected *expected,
    const t64_real_run_v1_identity *identity, uint64_t guest_bound,
    bool progress_known, uint64_t guest_ticks, uint64_t retired,
    bool trace_lost, size_t stage_count,
    const t64_real_run_v1_stage stages[T64_REAL_RUN_V1_MAX_STAGES],
    const t64_real_run_v1_guest_observation *guest, bool allow_refused) {
  size_t i;
  int previous_kind = -1;
  uint64_t previous_tick = 0u;
  int completion_stage = -1;
  if (!identity_matches(identity, expected) ||
      guest_bound != expected->guest_bound ||
      guest->stop_kind >= ARRAY_LEN(stop_names) ||
      (guest->has_core_stop &&
       (guest->core_stop.reason == 0u ||
        (unsigned)guest->core_stop.reason >=
            ARRAY_LEN(core_stop_reason_names))) ||
      guest->log_bytes > T64_REAL_RUN_V1_MAX_LOG_BYTES ||
      !digest_cstr(guest->log_sha256) ||
      stage_count > T64_REAL_RUN_V1_MAX_STAGES) {
    return false;
  }
  {
    const t64_real_run_v1_first_failure *failure = &guest->first_failure;
    if (!failure->present) {
      if (failure->kind != T64_REAL_RUN_V1_FAILURE_NONE || failure->tick != 0u ||
          failure->has_pc || failure->pc[0] != '\0' || failure->has_opcode ||
          failure->opcode[0] != '\0' || failure->has_cause ||
          failure->cause != 0u || failure->has_epc || failure->epc[0] != '\0' ||
          failure->has_bus || failure->bus_address != 0u ||
          failure->bus_kind != T64_REAL_RUN_V1_BUS_NONE ||
          failure->bus_value != 0u || failure->has_dma_dram_address ||
          failure->has_dma_cart_address || failure->has_dma_length_register ||
          failure->dma_dram_address != 0u || failure->dma_cart_address != 0u ||
          failure->dma_length_register != 0u ||
          failure->has_pi_complete_probe ||
          failure->pi_complete_step != 0u ||
          failure->pi_complete_transfer_unavailable ||
          failure->pi_complete_transfer_sha[0] != '\0' ||
          failure->pi_complete_expected_sha[0] != '\0' ||
          failure->has_step_log || failure->step_log[0] != '\0' ||
          failure->step_log_overflow || failure->pi_range_read_count != 0u ||
          failure->has_sp_step_log || failure->sp_step_log[0] != '\0' ||
          failure->sp_step_log_overflow ||
          failure->sp_range_read_count != 0u) {
        return false;
      }
    } else {
      if (!progress_known ||
          failure->kind <= T64_REAL_RUN_V1_FAILURE_NONE ||
          (unsigned)failure->kind >= ARRAY_LEN(failure_names) ||
          failure->tick > guest_ticks || guest->has_completion ||
          guest->stop_kind == T64_REAL_RUN_V1_STOP_NONE ||
          guest->stop_kind == T64_REAL_RUN_V1_STOP_REFUSED ||
          guest->stop_kind == T64_REAL_RUN_V1_STOP_BREAK ||
          (failure->has_pc &&
           !hex_cstr(failure->pc, sizeof failure->pc, 16u)) ||
          (!failure->has_pc && failure->pc[0] != '\0') ||
          (failure->has_opcode &&
           !hex_cstr(failure->opcode, sizeof failure->opcode, 8u)) ||
          (!failure->has_opcode && failure->opcode[0] != '\0') ||
          (failure->has_epc &&
           !hex_cstr(failure->epc, sizeof failure->epc, 16u)) ||
          (!failure->has_epc && failure->epc[0] != '\0') ||
          (!failure->has_cause && failure->cause != 0u) ||
          (!failure->has_bus &&
           (failure->bus_kind != T64_REAL_RUN_V1_BUS_NONE ||
            failure->bus_address != 0u || failure->bus_value != 0u)) ||
          (failure->has_bus &&
           (failure->bus_kind <= T64_REAL_RUN_V1_BUS_NONE ||
            (unsigned)failure->bus_kind >= ARRAY_LEN(failure_bus_names))) ||
          (!failure->has_dma_dram_address &&
           failure->dma_dram_address != 0u) ||
          (!failure->has_dma_cart_address &&
           failure->dma_cart_address != 0u) ||
          (!failure->has_dma_length_register &&
           failure->dma_length_register != 0u) ||
          (!failure->has_pi_complete_probe &&
           (failure->pi_complete_step != 0u ||
            failure->pi_complete_transfer_unavailable ||
            failure->pi_complete_transfer_sha[0] != '\0' ||
            failure->pi_complete_expected_sha[0] != '\0')) ||
          (failure->has_pi_complete_probe &&
           (!digest_cstr(failure->pi_complete_expected_sha) ||
            (failure->pi_complete_transfer_unavailable
                 ? failure->pi_complete_transfer_sha[0] != '\0'
                 : !digest_cstr(failure->pi_complete_transfer_sha)))) ||
          (!failure->has_step_log &&
           (failure->step_log[0] != '\0' || failure->step_log_overflow ||
            failure->pi_range_read_count != 0u)) ||
          (!failure->has_sp_step_log &&
           (failure->sp_step_log[0] != '\0' ||
            failure->sp_step_log_overflow ||
            failure->sp_range_read_count != 0u)) ||
          (failure->has_sp_step_log &&
           !printable_cstr(failure->sp_step_log,
                           sizeof failure->sp_step_log)) ||
          (failure->kind == T64_REAL_RUN_V1_FAILURE_GUEST_BOUND &&
           (guest->stop_kind != T64_REAL_RUN_V1_STOP_GUEST_BOUND ||
            guest_ticks != guest_bound)) ||
          (failure->kind == T64_REAL_RUN_V1_FAILURE_TRACE_LOST &&
           !trace_lost) ||
          (failure->kind != T64_REAL_RUN_V1_FAILURE_GUEST_BOUND &&
           guest->stop_kind == T64_REAL_RUN_V1_STOP_GUEST_BOUND) ||
          (failure->kind == T64_REAL_RUN_V1_FAILURE_FIRST_RETIREMENT &&
           (!failure->has_pc || !failure->has_opcode)) ||
          (failure->kind == T64_REAL_RUN_V1_FAILURE_COMPLETION_EXCEPTION &&
           (!failure->has_epc && !failure->has_cause)) ||
          (failure->kind == T64_REAL_RUN_V1_FAILURE_COMPLETION_INSTRUCTION &&
           (!failure->has_pc || !failure->has_opcode))) {
        return false;
      }
    }
  }
  if (!progress_known) {
    return guest_ticks == 0u && retired == 0u && !trace_lost &&
           stage_count == 0u && guest->stop_kind == T64_REAL_RUN_V1_STOP_NONE &&
           !guest->has_completion;
  }
  if (guest_ticks > guest_bound || retired > guest_ticks ||
      (stage_count > 0u && stages == NULL)) {
    return false;
  }
  if ((guest->stop_kind == T64_REAL_RUN_V1_STOP_UNSUPPORTED &&
       !guest->first_failure.present) ||
      (guest->stop_kind == T64_REAL_RUN_V1_STOP_OBSERVER_ERROR &&
       !guest->first_failure.present) ||
      (guest->stop_kind == T64_REAL_RUN_V1_STOP_GUEST_BOUND &&
       (!guest->first_failure.present ||
        guest->first_failure.kind != T64_REAL_RUN_V1_FAILURE_GUEST_BOUND))) {
    return false;
  }
  for (i = 0u; i < stage_count; i++) {
    const t64_real_run_v1_stage *stage = &stages[i];
    if ((unsigned)stage->kind >= ARRAY_LEN(stage_names) ||
        !hex_cstr(stage->pc, sizeof stage->pc, 16u) ||
        stage->tick < previous_tick || stage->tick > guest_ticks ||
        (int)stage->kind <= previous_kind) {
      return false;
    }
    if (stage->kind == T64_REAL_RUN_V1_STAGE_IPL3_FIRST_RETIRE &&
        !hex_cstr(stage->detail.instruction,
                  sizeof stage->detail.instruction, 8u)) {
      return false;
    }
    if (stage->kind == T64_REAL_RUN_V1_STAGE_STAGE2_DMA &&
        (stage->detail.dma.dram_address > UINT32_MAX ||
         stage->detail.dma.cart_address > UINT32_MAX ||
         stage->detail.dma.length == 0u ||
         stage->detail.dma.length > T64_REAL_RUN_V1_MAX_DMA_BYTES)) {
      return false;
    }
    if (stage->kind == T64_REAL_RUN_V1_STAGE_EMBEDDED_ELF_LOAD &&
        !digest_cstr(stage->detail.elf_sha256)) {
      return false;
    }
    if (stage->kind == T64_REAL_RUN_V1_STAGE_COMPLETION_BREAK) {
      completion_stage = (int)i;
      if (!hex_cstr(stage->detail.completion.opcode,
                    sizeof stage->detail.completion.opcode, 8u) ||
          stage->detail.completion.break_code > MAX_BREAK_CODE) {
        return false;
      }
    }
    previous_kind = (int)stage->kind;
    previous_tick = stage->tick;
  }
  if (guest->has_completion) {
    if (!hex_cstr(guest->completion_pc, sizeof guest->completion_pc, 16u) ||
        !hex_cstr(guest->completion_opcode,
                  sizeof guest->completion_opcode, 8u) ||
        guest->break_code > MAX_BREAK_CODE ||
        guest->completion_tick > guest_ticks || completion_stage < 0) {
      return false;
    }
    {
      const t64_real_run_v1_stage *stage = &stages[(size_t)completion_stage];
      if (stage->tick != guest->completion_tick ||
          strcmp(stage->pc, guest->completion_pc) != 0 ||
          strcmp(stage->detail.completion.opcode,
                 guest->completion_opcode) != 0 ||
          stage->detail.completion.break_code != guest->break_code ||
          (size_t)completion_stage + 1u != stage_count) {
        return false;
      }
    }
  } else if (completion_stage >= 0) {
    return false;
  }
  if ((guest->stop_kind == T64_REAL_RUN_V1_STOP_BREAK) !=
      guest->has_completion) {
    return false;
  }
  if (guest->stop_kind == T64_REAL_RUN_V1_STOP_GUEST_BOUND &&
      guest_ticks != guest_bound) {
    return false;
  }
  if (guest->stop_kind == T64_REAL_RUN_V1_STOP_REFUSED) {
    return allow_refused && guest_ticks == 0u && retired == 0u && !trace_lost &&
           stage_count == 0u && guest->log_bytes == 0u &&
           strcmp(guest->log_sha256, empty_sha256) == 0 &&
           !guest->has_completion;
  }
  return true;
}

static bool full_pass_evidence(const t64_real_run_v1_expected *expected,
                              bool progress_known, uint64_t guest_ticks,
                              uint64_t retired, bool trace_lost,
                              size_t stage_count,
                              const t64_real_run_v1_stage stages[
                                  T64_REAL_RUN_V1_MAX_STAGES],
                              const t64_real_run_v1_guest_observation *guest) {
  size_t i;
  if (!progress_known || trace_lost || stage_count != T64_REAL_RUN_V1_MAX_STAGES ||
      guest_ticks == 0u || guest_ticks > expected->guest_bound || retired == 0u ||
      guest->stop_kind != T64_REAL_RUN_V1_STOP_BREAK ||
      guest->first_failure.present ||
      guest->log_bytes != expected->expected_log_bytes ||
      strcmp(guest->log_sha256, expected->expected_log_sha256) != 0 ||
      !guest->has_completion ||
      strcmp(guest->completion_pc, expected->completion_pc) != 0 ||
      strcmp(guest->completion_opcode, expected->completion_opcode) != 0 ||
      guest->break_code != expected->completion_break_code ||
      guest->completion_tick > expected->guest_bound ||
      guest_ticks != guest->completion_tick) {
    return false;
  }
  for (i = 0u; i < T64_REAL_RUN_V1_EXPECTED_BOOT_STAGES; i++) {
    const t64_real_run_v1_stage *observed = &stages[i];
    const t64_real_run_v1_stage_expectation *pinned =
        &expected->expected_boot_stages[i];
    if ((size_t)observed->kind != i ||
        strcmp(observed->pc, pinned->pc) != 0) {
      return false;
    }
    switch (i) {
    case T64_REAL_RUN_V1_STAGE_IPL3_FIRST_RETIRE:
      if (strcmp(observed->detail.instruction,
                 pinned->detail.instruction) != 0) {
        return false;
      }
      break;
    case T64_REAL_RUN_V1_STAGE_STAGE2_DMA:
      if (observed->detail.dma.dram_address !=
              pinned->detail.dma.dram_address ||
          observed->detail.dma.cart_address !=
              pinned->detail.dma.cart_address ||
          observed->detail.dma.length != pinned->detail.dma.length) {
        return false;
      }
      break;
    case T64_REAL_RUN_V1_STAGE_EMBEDDED_ELF_LOAD:
      if (strcmp(observed->detail.elf_sha256,
                 pinned->detail.elf_sha256) != 0) {
        return false;
      }
      break;
    case T64_REAL_RUN_V1_STAGE_PREPARED_IPL3_ENTRY:
    case T64_REAL_RUN_V1_STAGE_STAGE2_ENTRY:
    case T64_REAL_RUN_V1_STAGE_STAGE3_ENTRY:
    case T64_REAL_RUN_V1_STAGE_ELF_ENTRY:
      break;
    case T64_REAL_RUN_V1_STAGE_COMPLETION_BREAK:
      return false;
    }
  }
  for (i = 0u; i < T64_REAL_RUN_V1_MAX_STAGES; i++) {
    if ((unsigned)stages[i].kind != i) {
      return false;
    }
  }
  return true;
}

static bool report_valid_model(const t64_real_run_v1_report *report,
                               const t64_real_run_v1_expected *expected) {
  const bool process_exit_zero = report->has_child_exit &&
                                 report->child_exit == 0u &&
                                 !report->has_child_signal;
  const bool progress_ok = progress_and_guest_valid(
      expected, &report->identity, report->guest_bound,
      report->progress_known, report->guest_ticks, report->retired,
      report->trace_lost, report->stage_count, report->stages,
      &report->guest, true);
  if (!progress_ok || report->qualifying != expected->qualifying ||
      report->wall_ms != expected->wall_ms ||
      report->host_status >= ARRAY_LEN(host_names) ||
      report->verdict >= ARRAY_LEN(verdict_names) ||
      (report->has_child_exit && report->has_child_signal) ||
      (report->has_child_signal && report->child_signal == 0u)) {
    return false;
  }
  if (report->verdict == T64_REAL_RUN_V1_VERDICT_PASS &&
      (!expected->qualifying ||
       report->host_status != T64_REAL_RUN_V1_HOST_OK ||
       !report->report_valid || !process_exit_zero ||
       !full_pass_evidence(expected, report->progress_known,
                           report->guest_ticks, report->retired,
                           report->trace_lost, report->stage_count,
                           report->stages, &report->guest))) {
    return false;
  }
  if (report->verdict == T64_REAL_RUN_V1_VERDICT_TIMEOUT &&
      (report->host_status != T64_REAL_RUN_V1_HOST_OK ||
       !report->report_valid || !process_exit_zero ||
       !report->progress_known ||
       report->guest.stop_kind != T64_REAL_RUN_V1_STOP_GUEST_BOUND ||
       report->guest_ticks != report->guest_bound ||
       report->guest.has_completion)) {
    return false;
  }
  if (report->verdict == T64_REAL_RUN_V1_VERDICT_NOT_OBSERVED &&
      report->guest.has_completion) {
    return false;
  }
  if ((report->guest.stop_kind == T64_REAL_RUN_V1_STOP_REFUSED) !=
      (report->host_status == T64_REAL_RUN_V1_HOST_REFUSED)) {
    return false;
  }
  if (report->verdict == T64_REAL_RUN_V1_VERDICT_FAIL &&
      report->guest.stop_kind == T64_REAL_RUN_V1_STOP_NONE) {
    return false;
  }
  switch (report->host_status) {
  case T64_REAL_RUN_V1_HOST_OK:
    if (!report->report_valid || !process_exit_zero) {
      return false;
    }
    if (report->verdict == T64_REAL_RUN_V1_VERDICT_NOT_OBSERVED &&
        (report->progress_known ||
         report->guest.stop_kind != T64_REAL_RUN_V1_STOP_NONE)) {
      return false;
    }
    if (report->verdict == T64_REAL_RUN_V1_VERDICT_FAIL &&
        !report->progress_known) {
      return false;
    }
    if (report->verdict == T64_REAL_RUN_V1_VERDICT_TIMEOUT &&
        report->guest.stop_kind != T64_REAL_RUN_V1_STOP_GUEST_BOUND) {
      return false;
    }
    if (report->verdict == T64_REAL_RUN_V1_VERDICT_PASS &&
        report->guest.stop_kind != T64_REAL_RUN_V1_STOP_BREAK) {
      return false;
    }
    break;
  case T64_REAL_RUN_V1_HOST_REFUSED:
    if (report->report_valid || report->has_child_exit ||
        report->has_child_signal || !report->progress_known ||
        report->guest_ticks != 0u || report->retired != 0u ||
        report->trace_lost || report->stage_count != 0u ||
        report->verdict != T64_REAL_RUN_V1_VERDICT_NOT_OBSERVED ||
        report->guest.stop_kind != T64_REAL_RUN_V1_STOP_REFUSED ||
        report->guest.log_bytes != 0u ||
        strcmp(report->guest.log_sha256, empty_sha256) != 0) {
      return false;
    }
    break;
  case T64_REAL_RUN_V1_HOST_WALL_TIMEOUT:
    if (report->report_valid || !report->has_child_signal ||
        report->has_child_exit || report->progress_known ||
        report->verdict != T64_REAL_RUN_V1_VERDICT_NOT_OBSERVED ||
        report->guest.stop_kind != T64_REAL_RUN_V1_STOP_NONE) {
      return false;
    }
    break;
  case T64_REAL_RUN_V1_HOST_CHILD_EXIT:
    if (!(report->has_child_signal ||
          (report->has_child_exit && report->child_exit != 0u))) {
      return false;
    }
    if (report->report_valid) {
      if (!report->progress_known ||
          report->verdict != T64_REAL_RUN_V1_VERDICT_FAIL) {
        return false;
      }
    } else if (report->progress_known ||
               report->verdict != T64_REAL_RUN_V1_VERDICT_NOT_OBSERVED) {
      return false;
    }
    break;
  case T64_REAL_RUN_V1_HOST_INVALID_REPORT:
    if (report->report_valid || report->progress_known ||
        report->verdict != T64_REAL_RUN_V1_VERDICT_NOT_OBSERVED ||
        (report->has_child_signal && !report->has_child_exit) ||
        (report->has_child_exit && report->child_exit != 0u)) {
      return false;
    }
    break;
  case T64_REAL_RUN_V1_HOST_OUTPUT_OVERFLOW:
    if (!report->report_valid || !process_exit_zero ||
        !report->progress_known ||
        report->verdict != T64_REAL_RUN_V1_VERDICT_FAIL ||
        report->guest.stop_kind != T64_REAL_RUN_V1_STOP_OUTPUT_OVERFLOW) {
      return false;
    }
    break;
  case T64_REAL_RUN_V1_HOST_IO_ERROR:
    if (report->report_valid || report->progress_known ||
        report->verdict != T64_REAL_RUN_V1_VERDICT_NOT_OBSERVED ||
        report->has_child_exit || report->has_child_signal) {
      return false;
    }
    break;
  }
  return true;
}

static bool child_valid_model(const t64_real_run_v1_child *child,
                              const t64_real_run_v1_expected *expected) {
  return child != NULL && progress_and_guest_valid(
                              expected, &child->identity, child->guest_bound,
                              child->progress_known, child->guest_ticks,
                              child->retired, child->trace_lost,
                              child->stage_count, child->stages, &child->guest,
                              false);
}

static bool capture_matches_guest(
    const t64_real_run_v1_guest_observation *guest, const uint8_t *capture,
    size_t capture_length) {
  char digest[65];
  return guest != NULL && capture_length <= T64_REAL_RUN_V1_MAX_LOG_BYTES &&
         (capture_length == 0u || capture != NULL) &&
         guest->log_bytes == (uint64_t)capture_length &&
         sha_for_bytes(capture, capture_length, digest) &&
         strcmp(guest->log_sha256, digest) == 0;
}

static bool stage_equal(const t64_real_run_v1_stage *a,
                        const t64_real_run_v1_stage *b) {
  if (a->kind != b->kind || a->tick != b->tick || strcmp(a->pc, b->pc) != 0) {
    return false;
  }
  switch (a->kind) {
  case T64_REAL_RUN_V1_STAGE_IPL3_FIRST_RETIRE:
    return strcmp(a->detail.instruction, b->detail.instruction) == 0;
  case T64_REAL_RUN_V1_STAGE_STAGE2_DMA:
    return a->detail.dma.dram_address == b->detail.dma.dram_address &&
           a->detail.dma.cart_address == b->detail.dma.cart_address &&
           a->detail.dma.length == b->detail.dma.length;
  case T64_REAL_RUN_V1_STAGE_EMBEDDED_ELF_LOAD:
    return strcmp(a->detail.elf_sha256, b->detail.elf_sha256) == 0;
  case T64_REAL_RUN_V1_STAGE_COMPLETION_BREAK:
    return a->detail.completion.break_code == b->detail.completion.break_code &&
           strcmp(a->detail.completion.opcode,
                  b->detail.completion.opcode) == 0;
  case T64_REAL_RUN_V1_STAGE_PREPARED_IPL3_ENTRY:
  case T64_REAL_RUN_V1_STAGE_STAGE2_ENTRY:
  case T64_REAL_RUN_V1_STAGE_STAGE3_ENTRY:
  case T64_REAL_RUN_V1_STAGE_ELF_ENTRY:
    return true;
  }
  return false;
}

static bool first_failure_equal(const t64_real_run_v1_first_failure *a,
                                const t64_real_run_v1_first_failure *b) {
  return a->present == b->present && a->kind == b->kind &&
         a->tick == b->tick && a->has_pc == b->has_pc &&
         strcmp(a->pc, b->pc) == 0 && a->has_opcode == b->has_opcode &&
         strcmp(a->opcode, b->opcode) == 0 &&
         a->has_cause == b->has_cause && a->cause == b->cause &&
         a->has_epc == b->has_epc && strcmp(a->epc, b->epc) == 0 &&
         a->has_bus == b->has_bus && a->bus_kind == b->bus_kind &&
         a->bus_address == b->bus_address &&
         a->bus_value == b->bus_value &&
         a->has_dma_dram_address == b->has_dma_dram_address &&
         a->dma_dram_address == b->dma_dram_address &&
         a->has_dma_cart_address == b->has_dma_cart_address &&
         a->dma_cart_address == b->dma_cart_address &&
         a->has_dma_length_register == b->has_dma_length_register &&
         a->dma_length_register == b->dma_length_register &&
         a->has_pi_complete_probe == b->has_pi_complete_probe &&
         a->pi_complete_step == b->pi_complete_step &&
         a->pi_complete_transfer_unavailable ==
             b->pi_complete_transfer_unavailable &&
         strcmp(a->pi_complete_transfer_sha,
                b->pi_complete_transfer_sha) == 0 &&
         strcmp(a->pi_complete_expected_sha,
                b->pi_complete_expected_sha) == 0 &&
         a->has_step_log == b->has_step_log &&
         strcmp(a->step_log, b->step_log) == 0 &&
         a->step_log_overflow == b->step_log_overflow &&
         a->pi_range_read_count == b->pi_range_read_count &&
         a->has_sp_step_log == b->has_sp_step_log &&
         strcmp(a->sp_step_log, b->sp_step_log) == 0 &&
         a->sp_step_log_overflow == b->sp_step_log_overflow &&
         a->sp_range_read_count == b->sp_range_read_count;
}

static bool core_stop_equal(const t64_real_run_v1_core_stop *a,
                            const t64_real_run_v1_core_stop *b) {
  return a->tick == b->tick && a->reason == b->reason &&
         a->has_pc == b->has_pc && a->pc == b->pc &&
         a->has_opcode == b->has_opcode && a->opcode == b->opcode &&
         a->retired == b->retired;
}

static bool guest_child_equal(const t64_real_run_v1_guest_observation *child,
                              const t64_real_run_v1_guest_observation *outer,
                              bool require_log_match) {
  if (child->stop_kind != outer->stop_kind ||
      child->has_core_stop != outer->has_core_stop ||
      !core_stop_equal(&child->core_stop, &outer->core_stop) ||
      child->has_completion != outer->has_completion ||
      !first_failure_equal(&child->first_failure, &outer->first_failure)) {
    return false;
  }
  if (require_log_match &&
      (child->log_bytes != outer->log_bytes ||
       strcmp(child->log_sha256, outer->log_sha256) != 0)) {
    return false;
  }
  return !child->has_completion ||
         (child->completion_tick == outer->completion_tick &&
          child->break_code == outer->break_code &&
          strcmp(child->completion_pc, outer->completion_pc) == 0 &&
          strcmp(child->completion_opcode, outer->completion_opcode) == 0);
}

static bool child_matches_report(const t64_real_run_v1_child *child,
                                const t64_real_run_v1_report *report) {
  size_t i;
  if (!identity_equal(&child->identity, &report->identity) ||
      child->guest_bound != report->guest_bound ||
      child->progress_known != report->progress_known ||
      child->guest_ticks != report->guest_ticks ||
      child->retired != report->retired ||
      child->trace_lost != report->trace_lost ||
      child->stage_count != report->stage_count ||
      !guest_child_equal(&child->guest, &report->guest,
                         report->verdict == T64_REAL_RUN_V1_VERDICT_PASS)) {
    return false;
  }
  for (i = 0u; i < child->stage_count; i++) {
    if (!stage_equal(&child->stages[i], &report->stages[i])) {
      return false;
    }
  }
  return true;
}

static bool child_binding_valid(const uint8_t *child_bytes,
                                size_t child_length,
                                const t64_real_run_v1_report *report,
                                const t64_real_run_v1_expected *expected) {
  t64_real_run_v1_child child;
  bool parsed = t64_real_run_v1_read_child(child_bytes, child_length,
                                            expected, &child);
  if (!report->report_valid) {
    return !parsed;
  }
  return parsed && child_matches_report(&child, report);
}

static bool parse_progress_node(const t64_json_node *node, bool *known,
                                uint64_t *guest_ticks, uint64_t *retired,
                                bool *trace_lost, size_t *stage_count,
                                t64_real_run_v1_stage stages[
                                    T64_REAL_RUN_V1_MAX_STAGES]) {
  return parse_progress(node, known, guest_ticks, retired, trace_lost,
                        stage_count, stages);
}

bool t64_real_run_v1_read_child(const uint8_t *bytes, size_t length,
                                const t64_real_run_v1_expected *expected,
                                t64_real_run_v1_child *out) {
  t64_json_doc doc = {0};
  const t64_json_node *root;
  const t64_json_node *progress;
  const t64_json_node *guest;
  bool valid = false;
  t64_real_run_v1_child result = {0};
  if (!expected_valid(expected) || out == NULL ||
      !parse_document(bytes, length, &doc)) {
    return false;
  }
  root = doc.root;
  progress = t64_json_get(root, "progress");
  guest = t64_json_get(root, "guest");
  if (parse_schema(root, "t64.real-run-child") &&
      check_exact_keys(root, child_keys, ARRAY_LEN(child_keys)) &&
      parse_identity(t64_json_get(root, "identity"), &result.identity) &&
      node_u64(root, "guest_bound", &result.guest_bound) &&
      parse_progress_node(progress, &result.progress_known,
                          &result.guest_ticks, &result.retired,
                          &result.trace_lost, &result.stage_count,
                          result.stages) &&
      parse_guest(guest, false, &result.guest,
                  &(t64_real_run_v1_verdict){
                      T64_REAL_RUN_V1_VERDICT_NOT_OBSERVED}) &&
      child_valid_model(&result, expected)) {
    *out = result;
    valid = true;
  }
  t64_json_free(&doc);
  return valid;
}

static bool parse_limits(const t64_json_node *node,
                         const t64_real_run_v1_expected *expected,
                         bool *qualifying, uint64_t *guest_bound,
                         uint64_t *wall_ms) {
  return check_exact_keys(node, limit_keys, ARRAY_LEN(limit_keys)) &&
         node_u64(node, "guest_ticks", guest_bound) &&
         node_bool(node, "qualifying", qualifying) &&
         node_u64(node, "wall_ms", wall_ms) &&
         *guest_bound == expected->guest_bound &&
         *wall_ms == expected->wall_ms &&
         *qualifying == expected->qualifying;
}

static bool parse_optional_u64(const t64_json_node *object, const char *key,
                               bool *present, uint64_t *value) {
  const t64_json_node *node = t64_json_get(object, key);
  if (node == NULL) {
    return false;
  }
  if (node->type == T64_JSON_NULL) {
    *present = false;
    *value = 0u;
    return true;
  }
  *present = true;
  return t64_json_u64_string(node, value) != 0;
}

bool t64_real_run_v1_read(const uint8_t *bytes, size_t length,
                           const t64_real_run_v1_expected *expected,
                           const uint8_t *child_bytes,
                           size_t child_length,
                           const uint8_t *capture, size_t capture_length,
                           t64_real_run_v1_report *out) {
  t64_json_doc doc = {0};
  const t64_json_node *root;
  const t64_json_node *host;
  int host_index;
  t64_real_run_v1_report result = {0};
  bool valid = false;
  if (!expected_valid(expected) || out == NULL ||
      (child_length > 0u && child_bytes == NULL) ||
      capture_length > T64_REAL_RUN_V1_MAX_LOG_BYTES ||
      (capture_length > 0u && capture == NULL) ||
      !parse_document(bytes, length, &doc)) {
    return false;
  }
  root = doc.root;
  host = t64_json_get(root, "host");
  if (parse_schema(root, "t64.real-run") &&
      check_exact_keys(root, outer_keys, ARRAY_LEN(outer_keys)) &&
      parse_identity(t64_json_get(root, "identity"), &result.identity) &&
      parse_limits(t64_json_get(root, "limits"), expected,
                   &result.qualifying, &result.guest_bound,
                   &result.wall_ms) &&
      parse_progress_node(t64_json_get(root, "progress"),
                          &result.progress_known, &result.guest_ticks,
                          &result.retired, &result.trace_lost,
                          &result.stage_count, result.stages) &&
      parse_guest(t64_json_get(root, "guest"), true, &result.guest,
                  &result.verdict) &&
      check_exact_keys(host, host_keys, ARRAY_LEN(host_keys)) &&
      node_bool(host, "report_valid", &result.report_valid) &&
      parse_optional_u64(host, "child_exit", &result.has_child_exit,
                         &result.child_exit) &&
      parse_optional_u64(host, "child_signal", &result.has_child_signal,
                         &result.child_signal)) {
    host_index = string_index(t64_json_get(host, "status"), host_names,
                              ARRAY_LEN(host_names));
    if (host_index >= 0) {
      result.host_status = (t64_real_run_v1_host_status)host_index;
      if (report_valid_model(&result, expected) &&
          child_binding_valid(child_bytes, child_length, &result, expected) &&
          capture_matches_guest(&result.guest, capture, capture_length)) {
        *out = result;
        valid = true;
      }
    }
  }
  t64_json_free(&doc);
  return valid;
}

static bool write_key(t64_jsonw *writer, const char *key) {
  return t64_jsonw_key(writer, key, strlen(key)) == T64_JSONW_OK;
}

static bool write_string(t64_jsonw *writer, const char *value) {
  return t64_jsonw_string(writer, value, strlen(value)) == T64_JSONW_OK;
}

static bool write_u64(t64_jsonw *writer, uint64_t value) {
  char text[20];
  int length = snprintf(text, sizeof text, "%" PRIu64, value);
  return length > 0 && (size_t)length < sizeof text &&
         t64_jsonw_string(writer, text, (size_t)length) == T64_JSONW_OK;
}

static bool write_identity(t64_jsonw *writer,
                           const t64_real_run_v1_identity *identity) {
  return t64_jsonw_begin_object(writer) == T64_JSONW_OK &&
         write_key(writer, "binding_sha256") &&
         write_string(writer, identity->binding_sha256) &&
         write_key(writer, "boot_policy_sha256") &&
         write_string(writer, identity->boot_policy_sha256) &&
         write_key(writer, "core_build_sha256") &&
         write_string(writer, identity->core_build_sha256) &&
         write_key(writer, "core_source_sha256") &&
         write_string(writer, identity->core_source_sha256) &&
         write_key(writer, "input_sha256") &&
         write_string(writer, identity->input_sha256) &&
         write_key(writer, "profile_id") && write_string(writer, identity->profile_id) &&
         write_key(writer, "profile_sha256") &&
         write_string(writer, identity->profile_sha256) &&
         write_key(writer, "rom_sha256") && write_string(writer, identity->rom_sha256) &&
         write_key(writer, "runner_build_sha256") &&
         write_string(writer, identity->runner_build_sha256) &&
         write_key(writer, "runner_source_sha256") &&
         write_string(writer, identity->runner_source_sha256) &&
         t64_jsonw_end_object(writer) == T64_JSONW_OK;
}

static bool write_completion(t64_jsonw *writer,
                             const t64_real_run_v1_guest_observation *guest) {
  if (!guest->has_completion) {
    return t64_jsonw_null(writer) == T64_JSONW_OK;
  }
  return t64_jsonw_begin_object(writer) == T64_JSONW_OK &&
         write_key(writer, "break_code") && write_u64(writer, guest->break_code) &&
         write_key(writer, "opcode") &&
         write_string(writer, guest->completion_opcode) &&
         write_key(writer, "pc") && write_string(writer, guest->completion_pc) &&
         write_key(writer, "tick") && write_u64(writer, guest->completion_tick) &&
         t64_jsonw_end_object(writer) == T64_JSONW_OK;
}

static bool write_optional_u64(t64_jsonw *writer, bool present,
                               uint64_t value) {
  return present ? write_u64(writer, value)
                 : t64_jsonw_null(writer) == T64_JSONW_OK;
}

static bool write_optional_string(t64_jsonw *writer, bool present,
                                  const char *value) {
  return present ? write_string(writer, value)
                 : t64_jsonw_null(writer) == T64_JSONW_OK;
}

static bool write_first_failure(
    t64_jsonw *writer, const t64_real_run_v1_first_failure *failure) {
  const bool has_dma = failure->has_dma_dram_address ||
                       failure->has_dma_cart_address ||
                       failure->has_dma_length_register ||
                       failure->has_pi_complete_probe ||
                       failure->has_step_log ||
                       failure->has_sp_step_log;
  if (!failure->present) {
    return t64_jsonw_null(writer) == T64_JSONW_OK;
  }
  if (t64_jsonw_begin_object(writer) != T64_JSONW_OK ||
      !write_key(writer, "bus")) {
    return false;
  }
  if (failure->has_bus) {
    if (t64_jsonw_begin_object(writer) != T64_JSONW_OK ||
        !write_key(writer, "address") ||
        !write_u64(writer, failure->bus_address) ||
        !write_key(writer, "kind") ||
        !write_string(writer, failure_bus_names[(unsigned)failure->bus_kind]) ||
        !write_key(writer, "value") || !write_u64(writer, failure->bus_value) ||
        t64_jsonw_end_object(writer) != T64_JSONW_OK) {
      return false;
    }
  } else if (t64_jsonw_null(writer) != T64_JSONW_OK) {
    return false;
  }
  if (!write_key(writer, "cause") ||
      !write_optional_u64(writer, failure->has_cause, failure->cause) ||
      !write_key(writer, "dma")) {
    return false;
  }
  if (has_dma) {
    if (t64_jsonw_begin_object(writer) != T64_JSONW_OK ||
        !write_key(writer, "cart_address") ||
        !write_optional_u64(writer, failure->has_dma_cart_address,
                            failure->dma_cart_address) ||
        !write_key(writer, "dram_address") ||
        !write_optional_u64(writer, failure->has_dma_dram_address,
                            failure->dma_dram_address) ||
        !write_key(writer, "expected_sha256") ||
        !write_optional_string(writer, failure->has_pi_complete_probe,
                               failure->pi_complete_expected_sha) ||
        !write_key(writer, "length_register") ||
        !write_optional_u64(writer, failure->has_dma_length_register,
                            failure->dma_length_register) ||
        !write_key(writer, "pi_range_read_count") ||
        !write_optional_u64(writer, failure->has_step_log,
                            failure->pi_range_read_count) ||
        !write_key(writer, "sp_range_read_count") ||
        !write_optional_u64(writer, failure->has_sp_step_log,
                            failure->sp_range_read_count) ||
        !write_key(writer, "sp_step_log") ||
        !write_optional_string(writer, failure->has_sp_step_log,
                               failure->sp_step_log) ||
        !write_key(writer, "sp_step_log_overflow") ||
        !write_optional_u64(writer, failure->has_sp_step_log,
                            failure->sp_step_log_overflow ? 1u : 0u) ||
        !write_key(writer, "step") ||
        !write_optional_u64(writer, failure->has_pi_complete_probe,
                            (uint64_t)failure->pi_complete_step) ||
        !write_key(writer, "step_log") ||
        !write_optional_string(writer, failure->has_step_log,
                               failure->step_log) ||
        !write_key(writer, "step_log_overflow") ||
        !write_optional_u64(writer, failure->has_step_log,
                            failure->step_log_overflow ? 1u : 0u) ||
        !write_key(writer, "transfer_sha256") ||
        !write_optional_string(
            writer,
            failure->has_pi_complete_probe &&
                !failure->pi_complete_transfer_unavailable,
            failure->pi_complete_transfer_sha) ||
        !write_key(writer, "transfer_unavailable") ||
        !write_optional_u64(writer, failure->has_pi_complete_probe,
                            failure->pi_complete_transfer_unavailable ? 1u : 0u) ||
        t64_jsonw_end_object(writer) != T64_JSONW_OK) {
      return false;
    }
  } else if (t64_jsonw_null(writer) != T64_JSONW_OK) {
    return false;
  }
  return write_key(writer, "epc") &&
         write_optional_string(writer, failure->has_epc, failure->epc) &&
         write_key(writer, "kind") &&
         write_string(writer, failure_names[(unsigned)failure->kind]) &&
         write_key(writer, "opcode") &&
         write_optional_string(writer, failure->has_opcode, failure->opcode) &&
         write_key(writer, "pc") &&
         write_optional_string(writer, failure->has_pc, failure->pc) &&
         write_key(writer, "tick") && write_u64(writer, failure->tick) &&
         t64_jsonw_end_object(writer) == T64_JSONW_OK;
}

static bool write_core_stop(t64_jsonw *writer,
                            const t64_real_run_v1_guest_observation *guest) {
  char pc_text[T64_REAL_RUN_V1_PC_SIZE];
  char opcode_text[T64_REAL_RUN_V1_OPCODE_SIZE];
  int length;
  if (!guest->has_core_stop) {
    return t64_jsonw_null(writer) == T64_JSONW_OK;
  }
  if (guest->core_stop.has_pc) {
    length = snprintf(pc_text, sizeof pc_text, "%016" PRIx64,
                      (uint64_t)(int64_t)(int32_t)guest->core_stop.pc);
    if (length != 16) return false;
  }
  if (guest->core_stop.has_opcode) {
    length = snprintf(opcode_text, sizeof opcode_text, "%08" PRIx32,
                      guest->core_stop.opcode);
    if (length != 8) return false;
  }
  return t64_jsonw_begin_object(writer) == T64_JSONW_OK &&
         write_key(writer, "opcode") &&
         write_optional_string(writer, guest->core_stop.has_opcode,
                               opcode_text) &&
         write_key(writer, "pc") &&
         write_optional_string(writer, guest->core_stop.has_pc, pc_text) &&
         write_key(writer, "reason") &&
         write_string(writer,
                      core_stop_reason_names[(unsigned)guest->core_stop.reason]) &&
         write_key(writer, "retired") &&
         write_u64(writer, guest->core_stop.retired) &&
         write_key(writer, "tick") && write_u64(writer, guest->core_stop.tick) &&
         t64_jsonw_end_object(writer) == T64_JSONW_OK;
}

static bool write_guest(t64_jsonw *writer,
                        const t64_real_run_v1_guest_observation *guest,
                        bool with_verdict,
                        t64_real_run_v1_verdict verdict) {
  return t64_jsonw_begin_object(writer) == T64_JSONW_OK &&
         write_key(writer, "completion") && write_completion(writer, guest) &&
         write_key(writer, "core_stop") && write_core_stop(writer, guest) &&
         write_key(writer, "first_failure") &&
         write_first_failure(writer, &guest->first_failure) &&
         write_key(writer, "log_bytes") && write_u64(writer, guest->log_bytes) &&
         write_key(writer, "log_sha256") && write_string(writer, guest->log_sha256) &&
         write_key(writer, "stop_kind") &&
         write_string(writer, stop_names[(unsigned)guest->stop_kind]) &&
         (!with_verdict ||
          (write_key(writer, "verdict") &&
           write_string(writer, verdict_names[(unsigned)verdict]))) &&
         t64_jsonw_end_object(writer) == T64_JSONW_OK;
}

static bool write_stage(t64_jsonw *writer,
                        const t64_real_run_v1_stage *stage) {
  if (t64_jsonw_begin_object(writer) != T64_JSONW_OK) {
    return false;
  }
  switch (stage->kind) {
  case T64_REAL_RUN_V1_STAGE_IPL3_FIRST_RETIRE:
    return write_key(writer, "instruction") &&
           write_string(writer, stage->detail.instruction) &&
           write_key(writer, "name") &&
           write_string(writer, stage_names[(unsigned)stage->kind]) &&
           write_key(writer, "pc") && write_string(writer, stage->pc) &&
           write_key(writer, "tick") && write_u64(writer, stage->tick) &&
           t64_jsonw_end_object(writer) == T64_JSONW_OK;
  case T64_REAL_RUN_V1_STAGE_STAGE2_DMA:
    return write_key(writer, "cart_address") &&
           write_u64(writer, stage->detail.dma.cart_address) &&
           write_key(writer, "dram_address") &&
           write_u64(writer, stage->detail.dma.dram_address) &&
           write_key(writer, "length") && write_u64(writer, stage->detail.dma.length) &&
           write_key(writer, "name") &&
           write_string(writer, stage_names[(unsigned)stage->kind]) &&
           write_key(writer, "pc") && write_string(writer, stage->pc) &&
           write_key(writer, "tick") && write_u64(writer, stage->tick) &&
           t64_jsonw_end_object(writer) == T64_JSONW_OK;
  case T64_REAL_RUN_V1_STAGE_EMBEDDED_ELF_LOAD:
    return write_key(writer, "elf_sha256") &&
           write_string(writer, stage->detail.elf_sha256) &&
           write_key(writer, "name") &&
           write_string(writer, stage_names[(unsigned)stage->kind]) &&
           write_key(writer, "pc") && write_string(writer, stage->pc) &&
           write_key(writer, "tick") && write_u64(writer, stage->tick) &&
           t64_jsonw_end_object(writer) == T64_JSONW_OK;
  case T64_REAL_RUN_V1_STAGE_COMPLETION_BREAK:
    return write_key(writer, "break_code") &&
           write_u64(writer, stage->detail.completion.break_code) &&
           write_key(writer, "name") &&
           write_string(writer, stage_names[(unsigned)stage->kind]) &&
           write_key(writer, "opcode") &&
           write_string(writer, stage->detail.completion.opcode) &&
           write_key(writer, "pc") && write_string(writer, stage->pc) &&
           write_key(writer, "tick") && write_u64(writer, stage->tick) &&
           t64_jsonw_end_object(writer) == T64_JSONW_OK;
  case T64_REAL_RUN_V1_STAGE_PREPARED_IPL3_ENTRY:
  case T64_REAL_RUN_V1_STAGE_STAGE2_ENTRY:
  case T64_REAL_RUN_V1_STAGE_STAGE3_ENTRY:
  case T64_REAL_RUN_V1_STAGE_ELF_ENTRY:
    return write_key(writer, "name") &&
           write_string(writer, stage_names[(unsigned)stage->kind]) &&
           write_key(writer, "pc") && write_string(writer, stage->pc) &&
           write_key(writer, "tick") && write_u64(writer, stage->tick) &&
           t64_jsonw_end_object(writer) == T64_JSONW_OK;
  }
  return false;
}

static bool write_progress(t64_jsonw *writer, bool known,
                           uint64_t guest_ticks, uint64_t retired,
                           bool trace_lost, size_t stage_count,
                           const t64_real_run_v1_stage stages[
                               T64_REAL_RUN_V1_MAX_STAGES]) {
  size_t i;
  if (!known) {
    return t64_jsonw_null(writer) == T64_JSONW_OK;
  }
  if (t64_jsonw_begin_object(writer) != T64_JSONW_OK ||
      !write_key(writer, "guest_ticks") || !write_u64(writer, guest_ticks) ||
      !write_key(writer, "milestones") ||
      t64_jsonw_begin_array(writer) != T64_JSONW_OK) {
    return false;
  }
  for (i = 0u; i < stage_count; i++) {
    if (!write_stage(writer, &stages[i])) {
      return false;
    }
  }
  return t64_jsonw_end_array(writer) == T64_JSONW_OK &&
         write_key(writer, "retired") && write_u64(writer, retired) &&
         write_key(writer, "trace_lost") &&
         t64_jsonw_bool(writer, trace_lost ? 1 : 0) == T64_JSONW_OK &&
         t64_jsonw_end_object(writer) == T64_JSONW_OK;
}

static bool writer_capacity(t64_jsonw *writer, char *bytes_out,
                            size_t capacity) {
  return bytes_out != NULL && capacity > 0u &&
         (t64_jsonw_init(writer, bytes_out,
                         capacity < T64_REAL_RUN_V1_MAX_BYTES
                             ? capacity
                             : T64_REAL_RUN_V1_MAX_BYTES),
          true);
}

bool t64_real_run_v1_write_child(const t64_real_run_v1_child *child,
                                  const t64_real_run_v1_expected *expected,
                                  char *bytes_out, size_t capacity,
                                  size_t *length_out) {
  t64_jsonw writer;
  t64_real_run_v1_child roundtrip;
  if (!expected_valid(expected) || !child_valid_model(child, expected) ||
      length_out == NULL ||
      !writer_capacity(&writer, bytes_out, capacity)) {
    return false;
  }
  if (t64_jsonw_begin_object(&writer) != T64_JSONW_OK ||
      !write_key(&writer, "guest") ||
      !write_guest(&writer, &child->guest, false,
                   T64_REAL_RUN_V1_VERDICT_NOT_OBSERVED) ||
      !write_key(&writer, "guest_bound") || !write_u64(&writer, child->guest_bound) ||
      !write_key(&writer, "identity") || !write_identity(&writer, &child->identity) ||
      !write_key(&writer, "progress") ||
      !write_progress(&writer, child->progress_known, child->guest_ticks,
                      child->retired, child->trace_lost, child->stage_count,
                      child->stages) ||
      !write_key(&writer, "schema") ||
      !write_string(&writer, "t64.real-run-child") ||
      !write_key(&writer, "schema_version") ||
      t64_jsonw_int(&writer, 1) != T64_JSONW_OK ||
      t64_jsonw_end_object(&writer) != T64_JSONW_OK ||
      t64_jsonw_finish(&writer, length_out) != T64_JSONW_OK) {
    return false;
  }
  return t64_real_run_v1_read_child((const uint8_t *)bytes_out, *length_out,
                                     expected, &roundtrip);
}

bool t64_real_run_v1_write(const t64_real_run_v1_report *report,
                            const t64_real_run_v1_expected *expected,
                            const uint8_t *child_bytes,
                            size_t child_length,
                            const uint8_t *capture, size_t capture_length,
                            char *bytes_out, size_t capacity,
                            size_t *length_out) {
  t64_jsonw writer;
  t64_real_run_v1_report roundtrip;
  size_t limited_capacity = capacity < T64_REAL_RUN_V1_MAX_BYTES
                                ? capacity
                                : T64_REAL_RUN_V1_MAX_BYTES;
  if (report == NULL || !expected_valid(expected) ||
      !report_valid_model(report, expected) ||
      (child_length > 0u && child_bytes == NULL) ||
      !child_binding_valid(child_bytes, child_length, report, expected) ||
      !capture_matches_guest(&report->guest, capture, capture_length) ||
      length_out == NULL ||
      !writer_capacity(&writer, bytes_out, limited_capacity) ||
      t64_jsonw_begin_object(&writer) != T64_JSONW_OK ||
      !write_key(&writer, "guest") ||
      !write_guest(&writer, &report->guest, true, report->verdict) ||
      !write_key(&writer, "host") ||
      t64_jsonw_begin_object(&writer) != T64_JSONW_OK ||
      !write_key(&writer, "child_exit") ||
      (report->has_child_exit
           ? !write_u64(&writer, report->child_exit)
           : t64_jsonw_null(&writer) != T64_JSONW_OK) ||
      !write_key(&writer, "child_signal") ||
      (report->has_child_signal
           ? !write_u64(&writer, report->child_signal)
           : t64_jsonw_null(&writer) != T64_JSONW_OK) ||
      !write_key(&writer, "report_valid") ||
      t64_jsonw_bool(&writer, report->report_valid ? 1 : 0) != T64_JSONW_OK ||
      !write_key(&writer, "status") ||
      !write_string(&writer, host_names[(unsigned)report->host_status]) ||
      t64_jsonw_end_object(&writer) != T64_JSONW_OK ||
      !write_key(&writer, "identity") || !write_identity(&writer, &report->identity) ||
      !write_key(&writer, "limits") ||
      t64_jsonw_begin_object(&writer) != T64_JSONW_OK ||
      !write_key(&writer, "guest_ticks") || !write_u64(&writer, report->guest_bound) ||
      !write_key(&writer, "qualifying") ||
      t64_jsonw_bool(&writer, report->qualifying ? 1 : 0) != T64_JSONW_OK ||
      !write_key(&writer, "wall_ms") || !write_u64(&writer, report->wall_ms) ||
      t64_jsonw_end_object(&writer) != T64_JSONW_OK ||
      !write_key(&writer, "progress") ||
      !write_progress(&writer, report->progress_known, report->guest_ticks,
                      report->retired, report->trace_lost, report->stage_count,
                      report->stages) ||
      !write_key(&writer, "schema") || !write_string(&writer, "t64.real-run") ||
      !write_key(&writer, "schema_version") ||
      t64_jsonw_int(&writer, 1) != T64_JSONW_OK ||
      t64_jsonw_end_object(&writer) != T64_JSONW_OK ||
      t64_jsonw_finish(&writer, length_out) != T64_JSONW_OK) {
    return false;
  }
  return t64_real_run_v1_read((const uint8_t *)bytes_out, *length_out,
                               expected, child_bytes, child_length, capture,
                               capture_length, &roundtrip);
}
