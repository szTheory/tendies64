#include "t64_internal.h"
#include "t64_rsp_divider.h"

#include <limits.h>
#include <string.h>

#define T64_RSP_STATUS_HALT UINT32_C(0x00000001)
#define T64_RSP_STATUS_BROKE UINT32_C(0x00000002)
#define T64_RSP_STATUS_INTR_BREAK UINT32_C(0x00000040)
#define T64_RSP_DMEM_BASE UINT32_C(0x04000000)
#define T64_RSP_DP_REGISTER_BASE UINT32_C(0x04100000)

static t64_status t64_rsp_issue_event(t64_machine *machine,
                                      const t64_event *event);

static t64_status t64_rsp_schedule_next(t64_machine *machine) {
  t64_event_reservation reservation;
  uint64_t token;
  t64_status status;

  if (machine->rsp.issue_sequence == UINT64_MAX) {
    return T64_STATUS_SEQUENCE_EXHAUSTED;
  }
  token = machine->rsp.issue_sequence + UINT64_C(1);
  status = t64_schedule_reserve_after(
      machine, UINT64_C(1), T64_DEVICE_SP, T64_SP_EVENT_RSP_ISSUE,
      UINT64_C(0), token, t64_rsp_issue_event, &reservation);
  if (status != T64_STATUS_OK) {
    return status;
  }
  status = t64_schedule_commit(machine, &reservation);
  if (status != T64_STATUS_OK) {
    return status;
  }
  machine->rsp.issue_sequence = token;
  machine->rsp.next_issue_tick = reservation.event.tick;
  return T64_STATUS_OK;
}

t64_status t64_rsp_ensure_opportunity(t64_machine *machine) {
  if (machine == NULL || !t64_has_rsp_functional_profile(machine)) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  if (!machine->has_image) {
    return T64_STATUS_NOT_READY;
  }
  if (machine->rsp.next_issue_tick > machine->tick) {
    return T64_STATUS_OK;
  }
  return t64_rsp_schedule_next(machine);
}

static uint32_t rsp_read_imem_word(const t64_machine *machine,
                                   uint32_t address) {
  const uint8_t *bytes = machine->sp_imem + (size_t)address;

  return ((uint32_t)bytes[0] << 24) | ((uint32_t)bytes[1] << 16) |
         ((uint32_t)bytes[2] << 8) | (uint32_t)bytes[3];
}

static uint16_t rsp_read_vector_element(const t64_machine *machine,
                                       uint32_t vector, uint32_t lane) {
  const uint8_t *bytes = machine->rsp.vector[vector] + (size_t)(lane * 2u);

  return (uint16_t)(((uint16_t)bytes[0] << 8) | (uint16_t)bytes[1]);
}

static void rsp_write_vector_element(t64_machine *machine, uint32_t vector,
                                     uint32_t lane, uint16_t value) {
  uint8_t *bytes = machine->rsp.vector[vector] + (size_t)(lane * 2u);

  bytes[0] = (uint8_t)(value >> 8);
  bytes[1] = (uint8_t)value;
}

static int32_t rsp_signed16(uint16_t value) {
  return (value & UINT16_C(0x8000)) != 0u
             ? (int32_t)value - INT32_C(65536)
             : (int32_t)value;
}

static uint32_t rsp_sign_extend16(uint16_t value) {
  return (value & UINT16_C(0x8000)) != 0u
             ? UINT32_C(0xffff0000) | (uint32_t)value
             : (uint32_t)value;
}

static bool rsp_signed_less32(uint32_t left, uint32_t right) {
  bool left_negative = (left & UINT32_C(0x80000000)) != 0u;
  bool right_negative = (right & UINT32_C(0x80000000)) != 0u;

  if (left_negative != right_negative) {
    return left_negative;
  }
  return left < right;
}

static uint32_t rsp_arithmetic_shift_right32(uint32_t value,
                                             uint32_t amount) {
  uint32_t shifted;

  if (amount == 0u) {
    return value;
  }
  shifted = value >> amount;
  if ((value & UINT32_C(0x80000000)) != 0u) {
    shifted |= UINT32_MAX << (32u - amount);
  }
  return shifted;
}

typedef struct {
  bool valid;
  bool load;
  uint32_t memory_count;
  uint16_t memory_address[16];
  uint8_t memory_value[16];
  uint32_t write_count;
  uint8_t write_register[16];
  uint8_t write_byte[16];
  uint8_t write_memory_index[16];
  uint8_t write_transform[16];
  uint32_t write_register_mask;
  uint32_t read_register_mask;
} rsp_vector_memory_plan;

enum {
  RSP_VECTOR_BYTE_DIRECT = 0,
  RSP_VECTOR_BYTE_PACKED_HIGH = 1,
  RSP_VECTOR_BYTE_UNSIGNED_HIGH = 2,
  RSP_VECTOR_BYTE_UNSIGNED_LOW = 3,
  RSP_VECTOR_BYTE_ZERO = 4
};

typedef struct {
  uint32_t source_a;
  uint32_t source_b;
  uint32_t destination;
  uint16_t values[8];
  uint64_t accumulators[8];
  uint16_t vco;
  uint16_t vcc;
  uint8_t vce;
  bool reads_source_a;
  bool reads_source_b;
  bool writes_vco;
  bool writes_vcc;
  bool writes_vce;
} rsp_vector_effect;

typedef struct {
  uint32_t destination_vector;
  uint32_t destination_lane;
  uint16_t destination_value;
  uint16_t accumulator_values[8];
  uint32_t divider_input;
  uint32_t divider_result;
  bool divider_high_valid;
} rsp_divider_effect;

static bool rsp_select_vector_lane(uint32_t element, uint32_t lane,
                                   uint32_t *source_lane_out) {
  uint32_t source_lane;

  if (source_lane_out == NULL || element > UINT32_C(15) ||
      lane > UINT32_C(7)) {
    return false;
  }
  if (element == 0u) {
    source_lane = lane;
  } else if ((element & UINT32_C(0x0e)) == 2u) {
    source_lane = (element & UINT32_C(1)) + (lane & UINT32_C(6));
  } else if ((element & UINT32_C(0x0c)) == 4u) {
    source_lane = (element & UINT32_C(3)) + (lane & UINT32_C(4));
  } else if ((element & UINT32_C(0x08)) != 0u) {
    source_lane = element & UINT32_C(7);
  } else {
    return false;
  }
  *source_lane_out = source_lane;
  return true;
}

static bool rsp_vector_memory_add_address(rsp_vector_memory_plan *plan,
                                          uint32_t address,
                                          uint32_t *index_out) {
  uint32_t index;

  if (plan == NULL || index_out == NULL || plan->memory_count >= 16u) {
    return false;
  }
  index = plan->memory_count++;
  plan->memory_address[index] = (uint16_t)(address & UINT32_C(0x0fff));
  *index_out = index;
  return true;
}

static bool rsp_vector_memory_add_load_byte(rsp_vector_memory_plan *plan,
                                            uint32_t reg, uint32_t byte,
                                            uint32_t memory_index,
                                            uint32_t transform) {
  uint32_t index;

  if (plan == NULL || reg >= 32u || byte >= 16u || memory_index >= 16u ||
      transform > RSP_VECTOR_BYTE_ZERO || plan->write_count >= 16u) {
    return false;
  }
  index = plan->write_count++;
  plan->write_register[index] = (uint8_t)reg;
  plan->write_byte[index] = (uint8_t)byte;
  plan->write_memory_index[index] = (uint8_t)memory_index;
  plan->write_transform[index] = (uint8_t)transform;
  plan->write_register_mask |= UINT32_C(1) << reg;
  return true;
}

static bool rsp_vector_memory_add_store_byte(rsp_vector_memory_plan *plan,
                                             uint32_t address,
                                             uint32_t value) {
  uint32_t index;

  if (!rsp_vector_memory_add_address(plan, address, &index)) {
    return false;
  }
  plan->memory_value[index] = (uint8_t)value;
  return true;
}

static bool rsp_plan_vector_memory(const t64_machine *machine,
                                   uint32_t instruction,
                                   rsp_vector_memory_plan *plan) {
  uint32_t operation = instruction >> 26;
  uint32_t base_register = (instruction >> 21) & UINT32_C(0x1f);
  uint32_t vector_register = (instruction >> 16) & UINT32_C(0x1f);
  uint32_t subopcode = (instruction >> 11) & UINT32_C(0x1f);
  uint32_t element = (instruction >> 7) & UINT32_C(0x0f);
  uint32_t raw_offset = instruction & UINT32_C(0x7f);
  uint32_t offset = (raw_offset & UINT32_C(0x40)) != 0u
                        ? raw_offset | UINT32_C(0xffffff80)
                        : raw_offset;
  uint32_t offset_scale;
  uint32_t address;
  uint32_t size;
  uint32_t index;
  uint32_t register_base;
  uint32_t rotation;
  bool load;

  if (machine == NULL || plan == NULL ||
      (operation != UINT32_C(0x32) && operation != UINT32_C(0x3a))) {
    return false;
  }
  (void)memset(plan, 0, sizeof *plan);
  load = operation == UINT32_C(0x32);
  plan->load = load;
  switch (subopcode) {
  case 0u:
    offset_scale = 0u;
    size = 1u;
    break;
  case 1u:
    offset_scale = 1u;
    size = 2u;
    break;
  case 2u:
    offset_scale = 2u;
    size = 4u;
    if ((element & UINT32_C(3)) != 0u || element > 12u) {
      return false;
    }
    break;
  case 3u:
    offset_scale = 3u;
    size = 8u;
    if (element != 0u && element != 8u &&
        !(load && element == 4u && t64_has_rsp_ldv_element_policy(machine))) {
      return false;
    }
    break;
  case 4u:
  case 5u:
    offset_scale = 4u;
    size = 0u;
    if (element != 0u) {
      return false;
    }
    break;
  case 6u:
  case 7u:
    offset_scale = 3u;
    size = 8u;
    if (element != 0u) {
      return false;
    }
    break;
  case 8u:
    offset_scale = 4u;
    size = 8u;
    if (element != 0u) {
      return false;
    }
    break;
  case 9u:
    offset_scale = 4u;
    size = 4u;
    if (element != 0u && element != 8u) {
      return false;
    }
    break;
  case 10u:
    /* LWC2 subopcode 10 is reserved; SWC2 subopcode 10 is SWV. */
    if (load) {
      return false;
    }
    offset_scale = 4u;
    size = 16u;
    if ((element & UINT32_C(1)) != 0u || element > 14u) {
      return false;
    }
    break;
  case 11u:
    offset_scale = 4u;
    size = 16u;
    if ((element & UINT32_C(1)) != 0u || element > 14u) {
      return false;
    }
    break;
  default:
    return false;
  }
  address = (machine->rsp.gpr[base_register] + (offset << offset_scale)) &
            UINT32_C(0x0fff);
  /* Guide Table3-1 leaves other packed/transpose alignments undefined.
   * This profile refuses them rather than inventing their memory effects. */
  if ((subopcode == 8u && (address & UINT32_C(15)) > 1u) ||
      (subopcode == 9u && (address & UINT32_C(15)) > 3u) ||
      (subopcode >= 10u && (address & UINT32_C(15)) != 0u)) {
    return false;
  }

  if (subopcode <= 3u) {
    for (index = 0u; index < size; index++) {
      uint32_t memory_index;
      uint32_t vector_byte = element + index;
      uint32_t memory_address = address + index;

      if (load) {
        if (vector_byte >= UINT32_C(16)) {
          break; /* a load truncates at the vector end; it never wraps */
        }
        if (!rsp_vector_memory_add_address(plan, memory_address,
                                          &memory_index) ||
            !rsp_vector_memory_add_load_byte(
                plan, vector_register, vector_byte, memory_index,
                RSP_VECTOR_BYTE_DIRECT)) {
          return false;
        }
      } else if (!rsp_vector_memory_add_store_byte(
                     plan, memory_address,
                     machine->rsp.vector[vector_register][vector_byte &
                                                          UINT32_C(0x0f)])) {
        return false;
      }
    }
    if (!load) {
      plan->read_register_mask |= UINT32_C(1) << vector_register;
    }
  } else if (subopcode == 4u || subopcode == 5u) {
    uint32_t count = subopcode == 4u
                         ? UINT32_C(16) - (address & UINT32_C(15))
                         : address & UINT32_C(15);
    uint32_t aligned_address = address & UINT32_C(0x0ff0);
    uint32_t vector_start = subopcode == 4u ? 0u : UINT32_C(16) - count;

    for (index = 0u; index < count; index++) {
      uint32_t memory_index;
      uint32_t memory_address = subopcode == 4u
                                    ? address + index
                                    : aligned_address + index;
      uint32_t vector_byte = vector_start + index;

      if (load) {
        if (!rsp_vector_memory_add_address(plan, memory_address,
                                          &memory_index) ||
            !rsp_vector_memory_add_load_byte(
                plan, vector_register, vector_byte, memory_index,
                RSP_VECTOR_BYTE_DIRECT)) {
          return false;
        }
      } else if (!rsp_vector_memory_add_store_byte(
                     plan, memory_address,
                     machine->rsp.vector[vector_register][vector_byte])) {
        return false;
      }
    }
    if (!load) {
      plan->read_register_mask |= UINT32_C(1) << vector_register;
    }
  } else if (subopcode >= 6u && subopcode <= 9u) {
    uint32_t source_step = subopcode == 8u ? 2u :
                           subopcode == 9u ? 4u : 1u;
    uint32_t lane_count = subopcode == 9u ? 4u : 8u;
    uint32_t destination_lane = subopcode == 9u ? element / 2u : 0u;
    uint32_t transform = subopcode == 6u
                             ? RSP_VECTOR_BYTE_PACKED_HIGH
                             : RSP_VECTOR_BYTE_UNSIGNED_HIGH;

    for (index = 0u; index < lane_count; index++) {
      uint32_t memory_index;
      uint32_t memory_address = address + index * source_step;
      uint32_t lane = destination_lane + index;

      if (load) {
        if (!rsp_vector_memory_add_address(plan, memory_address,
                                          &memory_index) ||
            !rsp_vector_memory_add_load_byte(
                plan, vector_register, lane * 2u, memory_index, transform) ||
            !rsp_vector_memory_add_load_byte(
                plan, vector_register, lane * 2u + 1u, memory_index,
                subopcode == 6u ? RSP_VECTOR_BYTE_ZERO
                                : RSP_VECTOR_BYTE_UNSIGNED_LOW)) {
          return false;
        }
      } else {
        uint16_t value = rsp_read_vector_element(machine, vector_register,
                                                lane);
        uint32_t byte_value;

        if (subopcode == 6u) {
          byte_value = value >> 8;
        } else if (subopcode == 7u) {
          byte_value = (value >> 7) & UINT32_C(0xff);
        } else {
          byte_value = (value >> 7) & UINT32_C(0xff);
        }
        if (!rsp_vector_memory_add_store_byte(plan, memory_address,
                                             byte_value)) {
          return false;
        }
      }
    }
    if (!load) {
      plan->read_register_mask |= UINT32_C(1) << vector_register;
    }
  } else {
    register_base = vector_register & UINT32_C(0x18);
    rotation = element / 2u;
    if (subopcode == 10u || subopcode == 11u) {
      uint32_t aligned_address = address & UINT32_C(0x0ff0);

      for (index = 0u; index < 8u; index++) {
        uint32_t selected_register =
            register_base | ((index + rotation) & UINT32_C(7));
        uint32_t lane = subopcode == 10u
                            ? (index + rotation) & UINT32_C(7)
                            : index;

        if (load) {
          uint32_t high_index;
          uint32_t low_index;

          if (!rsp_vector_memory_add_address(plan,
                                             aligned_address + index * 2u,
                                             &high_index) ||
              !rsp_vector_memory_add_address(plan,
                                             aligned_address + index * 2u + 1u,
                                             &low_index) ||
              !rsp_vector_memory_add_load_byte(
                  plan, selected_register, lane * 2u, high_index,
                  RSP_VECTOR_BYTE_DIRECT) ||
              !rsp_vector_memory_add_load_byte(
                  plan, selected_register, lane * 2u + 1u, low_index,
                  RSP_VECTOR_BYTE_DIRECT)) {
            return false;
          }
        } else {
          uint16_t value = rsp_read_vector_element(machine,
                                                  selected_register, lane);

          if (!rsp_vector_memory_add_store_byte(
                  plan, aligned_address + index * 2u, value >> 8) ||
              !rsp_vector_memory_add_store_byte(
                  plan, aligned_address + index * 2u + 1u, value)) {
            return false;
          }
        }
        plan->read_register_mask |= UINT32_C(1) << selected_register;
      }
    }
  }
  if (load) {
    plan->read_register_mask |= plan->write_register_mask;
  }
  plan->valid = true;
  return true;
}

static uint8_t rsp_vector_memory_loaded_byte(
    const rsp_vector_memory_plan *plan, uint32_t write_index) {
  uint32_t memory_index = plan->write_memory_index[write_index];
  uint32_t value = plan->memory_value[memory_index];

  switch (plan->write_transform[write_index]) {
  case RSP_VECTOR_BYTE_PACKED_HIGH:
    return (uint8_t)value;
  case RSP_VECTOR_BYTE_UNSIGNED_HIGH:
    return (uint8_t)(value >> 1);
  case RSP_VECTOR_BYTE_UNSIGNED_LOW:
    return (uint8_t)((value & UINT32_C(1)) << 7);
  case RSP_VECTOR_BYTE_ZERO:
    return 0u;
  default:
    return (uint8_t)value;
  }
}

static uint64_t rsp_ready_tick_after(uint64_t tick, uint64_t delay) {
  return tick > UINT64_MAX - delay ? UINT64_MAX : tick + delay;
}

static bool rsp_decode_vadd(const t64_machine *machine, uint32_t instruction,
                            uint32_t *source_a_out,
                            uint32_t *source_b_out,
                            uint32_t *destination_out,
                            uint16_t result_out[8],
                            uint64_t accumulator_out[8]) {
  uint32_t rs = (instruction >> 21) & UINT32_C(0x1f);
  uint32_t function = instruction & UINT32_C(0x3f);
  uint32_t operation = instruction >> 26;
  uint32_t element_code = rs & UINT32_C(0x0f);
  uint32_t source_a = (instruction >> 11) & UINT32_C(0x1f);
  uint32_t source_b = (instruction >> 16) & UINT32_C(0x1f);
  uint32_t destination = (instruction >> 6) & UINT32_C(0x1f);
  uint32_t lane;

  if (machine == NULL || source_a_out == NULL || source_b_out == NULL ||
      destination_out == NULL || result_out == NULL ||
      accumulator_out == NULL || operation != UINT32_C(0x12) ||
      (rs & UINT32_C(0x10)) == 0u || function != UINT32_C(0x10)) {
    return false;
  }
  for (lane = 0u; lane < 8u; lane++) {
    uint32_t source_lane;
    int32_t left;
    int32_t right;
    int32_t sum;

    if (!rsp_select_vector_lane(element_code, lane, &source_lane)) {
      return false;
    }
    left = rsp_signed16(
        rsp_read_vector_element(machine, source_a, lane));
    right = rsp_signed16(
        rsp_read_vector_element(machine, source_b, source_lane));
    sum = left + right +
          (int32_t)((machine->rsp.vco >> lane) & UINT16_C(1));
    if (sum > INT32_C(32767)) {
      result_out[lane] = UINT16_C(0x7fff);
    } else if (sum < -INT32_C(32768)) {
      result_out[lane] = UINT16_C(0x8000);
    } else {
      result_out[lane] = (uint16_t)sum;
    }
    accumulator_out[lane] =
        (machine->rsp.accumulator[lane] & ~UINT64_C(0xffff)) |
        (uint64_t)(uint16_t)sum;
  }
  *source_a_out = source_a;
  *source_b_out = source_b;
  *destination_out = destination;
  return true;
}

static void rsp_commit_vadd(t64_machine *machine, uint32_t destination,
                            const uint16_t results[8],
                            const uint64_t accumulator_results[8],
                            uint64_t ready_tick) {
  uint32_t lane;

  for (lane = 0u; lane < 8u; lane++) {
    rsp_write_vector_element(machine, destination, lane, results[lane]);
    machine->rsp.accumulator[lane] = accumulator_results[lane];
    machine->rsp.accumulator_ready_tick[lane] = ready_tick;
  }
  machine->rsp.vector_ready_tick[destination] = ready_tick;
  machine->rsp.vco = 0u;
}

static bool rsp_decode_vector_basic(const t64_machine *machine,
                                    uint32_t instruction,
                                    rsp_vector_effect *effect) {
  uint32_t operation = instruction >> 26;
  uint32_t element = (instruction >> 21) & UINT32_C(0x1f);
  uint32_t function = instruction & UINT32_C(0x3f);
  uint32_t source_a = (instruction >> 11) & UINT32_C(0x1f);
  uint32_t source_b = (instruction >> 16) & UINT32_C(0x1f);
  uint32_t destination = (instruction >> 6) & UINT32_C(0x1f);
  uint16_t vco;
  uint32_t lane;

  if (machine == NULL || effect == NULL || operation != UINT32_C(0x12) ||
      (element & UINT32_C(0x10)) == 0u) {
    return false;
  }
  vco = machine->rsp.vco;
  element &= UINT32_C(0x0f);
  switch (function) {
  case UINT32_C(0x11): /* VSUB */
  case UINT32_C(0x13): /* VABS */
  case UINT32_C(0x14): /* VADDC */
  case UINT32_C(0x15): /* VSUBC */
  case UINT32_C(0x28): /* VAND */
  case UINT32_C(0x29): /* VNAND */
  case UINT32_C(0x2a): /* VOR */
  case UINT32_C(0x2b): /* VNOR */
  case UINT32_C(0x2c): /* VXOR */
  case UINT32_C(0x2d): /* VNXOR */
    break;
  default:
    return false;
  }

  (void)memset(effect, 0, sizeof *effect);
  effect->source_a = source_a;
  effect->source_b = source_b;
  effect->destination = destination;
  effect->reads_source_a = true;
  effect->reads_source_b = true;
  effect->vco = machine->rsp.vco;
  effect->vcc = machine->rsp.vcc;
  effect->vce = machine->rsp.vce;

  for (lane = 0u; lane < 8u; lane++) {
    uint32_t source_lane;
    uint16_t a_bits;
    uint16_t b_bits;
    int32_t a_signed;
    int32_t b_signed;
    uint16_t result;
    uint16_t accumulator_value;

    if (!rsp_select_vector_lane(element, lane, &source_lane)) {
      return false;
    }
    a_bits = rsp_read_vector_element(machine, source_a, lane);
    b_bits = rsp_read_vector_element(machine, source_b, source_lane);
    a_signed = rsp_signed16(a_bits);
    b_signed = rsp_signed16(b_bits);
    switch (function) {
    case UINT32_C(0x11): { /* VSUB */
      int32_t difference = a_signed - b_signed -
                           (int32_t)((vco >> lane) & UINT16_C(1));
      if (difference > INT32_C(32767)) {
        result = UINT16_C(0x7fff);
      } else if (difference < -INT32_C(32768)) {
        result = UINT16_C(0x8000);
      } else {
        result = (uint16_t)difference;
      }
      accumulator_value = (uint16_t)difference;
      effect->vco = 0u;
      effect->writes_vco = true;
      break;
    }
    case UINT32_C(0x13): { /* VABS */
      int32_t magnitude = a_signed < 0 ? -b_signed :
                          a_signed == 0 ? 0 : b_signed;
      accumulator_value = (uint16_t)magnitude;
      if (magnitude > INT32_C(32767)) {
        result = UINT16_C(0x7fff);
      } else if (magnitude < -INT32_C(32768)) {
        result = UINT16_C(0x8000);
      } else {
        result = (uint16_t)magnitude;
      }
      break;
    }
    case UINT32_C(0x14): { /* VADDC */
      uint32_t sum = (uint32_t)a_bits + (uint32_t)b_bits;
      result = (uint16_t)sum;
      if (sum > UINT32_C(0xffff)) {
        effect->vco |= (uint16_t)(UINT16_C(1) << lane);
      } else {
        effect->vco &=
            (uint16_t)~(uint16_t)(UINT16_C(1) << lane);
      }
      /* The operation listing on printed p.237 explicitly clears VCO's
       * upper half.  This follows that instruction-specific listing despite
       * the overview on printed p.37 describing upper bits as not-equal. */
      effect->vco &= UINT16_C(0x00ff);
      effect->writes_vco = true;
      break;
    }
    case UINT32_C(0x15): { /* VSUBC */
      result = (uint16_t)(a_bits - b_bits);
      effect->vco &= (uint16_t)~(uint16_t)(UINT16_C(1) << lane);
      effect->vco &=
          (uint16_t)~(uint16_t)(UINT16_C(1) << (lane + 8u));
      if (a_bits < b_bits) {
        effect->vco |= (uint16_t)(UINT16_C(1) << lane);
      }
      if (a_bits != b_bits) {
        effect->vco |= (uint16_t)(UINT16_C(1) << (lane + 8u));
      }
      effect->writes_vco = true;
      break;
    }
    case UINT32_C(0x28):
      result = (uint16_t)(a_bits & b_bits);
      break;
    case UINT32_C(0x29):
      result = (uint16_t)~(uint16_t)(a_bits & b_bits);
      break;
    case UINT32_C(0x2a):
      result = (uint16_t)(a_bits | b_bits);
      break;
    case UINT32_C(0x2b):
      result = (uint16_t)~(uint16_t)(a_bits | b_bits);
      break;
    case UINT32_C(0x2c):
      result = (uint16_t)(a_bits ^ b_bits);
      break;
    case UINT32_C(0x2d):
      result = (uint16_t)~(uint16_t)(a_bits ^ b_bits);
      break;
    default:
      return false;
    }
    if (function != UINT32_C(0x11) && function != UINT32_C(0x13)) {
      accumulator_value = result;
    }
    effect->values[lane] = result;
    effect->accumulators[lane] =
        (machine->rsp.accumulator[lane] & ~UINT64_C(0xffff)) |
        (uint64_t)accumulator_value;
  }
  return true;
}

static void rsp_commit_vector_effect(t64_machine *machine,
                                     const rsp_vector_effect *effect,
                                     uint64_t ready_tick) {
  uint32_t lane;

  for (lane = 0u; lane < 8u; lane++) {
    rsp_write_vector_element(machine, effect->destination, lane,
                             effect->values[lane]);
    machine->rsp.accumulator[lane] = effect->accumulators[lane];
    machine->rsp.accumulator_ready_tick[lane] = ready_tick;
  }
  machine->rsp.vector_ready_tick[effect->destination] = ready_tick;
  if (effect->writes_vco) {
    machine->rsp.vco = effect->vco;
  }
  if (effect->writes_vcc) {
    machine->rsp.vcc = effect->vcc;
  }
  if (effect->writes_vce) {
    machine->rsp.vce = effect->vce;
  }
}

static bool rsp_decode_divider(const t64_machine *machine,
                               uint32_t instruction,
                               rsp_divider_effect *effect) {
  uint32_t operation = instruction >> 26;
  uint32_t selector = (instruction >> 21) & UINT32_C(0x1f);
  uint32_t element = selector & UINT32_C(0x0f);
  uint32_t source = (instruction >> 16) & UINT32_C(0x1f);
  uint32_t destination_element = (instruction >> 11) & UINT32_C(0x1f);
  uint32_t destination = (instruction >> 6) & UINT32_C(0x1f);
  uint32_t function = instruction & UINT32_C(0x3f);
  uint32_t source_lane = element & UINT32_C(7);
  uint16_t scalar_input;
  uint32_t lane;
  t64_rsp_divider_state previous;
  t64_rsp_divider_state next;

  if (machine == NULL || effect == NULL || operation != UINT32_C(0x12) ||
      (selector & UINT32_C(0x10)) == 0u ||
      (destination_element > 7u &&
       !(t64_has_rsp_dest_element_policy(machine) &&
         destination_element <= 15u && function <= UINT32_C(0x36)))) {
    return false;
  }
  switch (function) {
  case UINT32_C(0x30): /* VRCP */
  case UINT32_C(0x31): /* VRCPL */
  case UINT32_C(0x32): /* VRCPH */
  case UINT32_C(0x34): /* VRSQ */
  case UINT32_C(0x35): /* VRSQL */
  case UINT32_C(0x36): /* VRSQH */
    break;
  default:
    return false;
  }

  (void)memset(effect, 0, sizeof *effect);
  effect->destination_vector = destination;
  effect->destination_lane = destination_element & UINT32_C(7);
  previous.input = machine->rsp.divider_input;
  previous.result = machine->rsp.divider_result;
  previous.high_valid = machine->rsp.divider_high_valid;
  scalar_input = rsp_read_vector_element(machine, source, source_lane);
  if (!t64_rsp_divider_step(function, scalar_input, &previous, &next,
                            &effect->destination_value)) {
    return false;
  }
  effect->divider_input = next.input;
  effect->divider_result = next.result;
  effect->divider_high_valid = next.high_valid;

  for (lane = 0u; lane < 8u; lane++) {
    effect->accumulator_values[lane] = scalar_input;
  }
  return true;
}

#define RSP_ACCUMULATOR_MASK UINT64_C(0x0000ffffffffffff)

static int64_t rsp_signed48(uint64_t value) {
  uint64_t magnitude;

  value &= RSP_ACCUMULATOR_MASK;
  if ((value & (UINT64_C(1) << 47)) == 0u) {
    return (int64_t)value;
  }
  magnitude = ((~value) & RSP_ACCUMULATOR_MASK) + UINT64_C(1);
  return -(int64_t)magnitude;
}

static uint16_t rsp_clamp_signed_accumulator(uint64_t value,
                                             uint32_t field_shift) {
  uint32_t field_sign_bit = field_shift + UINT32_C(15);
  uint32_t upper_width = UINT32_C(48) - field_sign_bit;
  uint64_t upper_mask = (UINT64_C(1) << upper_width) - UINT64_C(1);
  uint64_t upper = (value & RSP_ACCUMULATOR_MASK) >> field_sign_bit;

  if (upper == 0u || upper == upper_mask) {
    return (uint16_t)(value >> field_shift);
  }
  return (value & (UINT64_C(1) << 47)) != 0u ? UINT16_C(0x8000)
                                              : UINT16_C(0x7fff);
}

static uint16_t rsp_clamp_unsigned_accumulator(uint64_t value,
                                               uint32_t field_shift) {
  uint64_t upper =
      (value & RSP_ACCUMULATOR_MASK) >> (field_shift + UINT32_C(16));

  if ((value & (UINT64_C(1) << 47)) != 0u) {
    return 0u;
  }
  return upper != 0u ? UINT16_C(0xffff)
                     : (uint16_t)(value >> field_shift);
}

static bool rsp_decode_vector_multiply(const t64_machine *machine,
                                       uint32_t instruction,
                                       rsp_vector_effect *effect) {
  uint32_t operation = instruction >> 26;
  uint32_t selector = (instruction >> 21) & UINT32_C(0x1f);
  uint32_t element = selector & UINT32_C(0x0f);
  uint32_t source_a = (instruction >> 11) & UINT32_C(0x1f);
  uint32_t source_b = (instruction >> 16) & UINT32_C(0x1f);
  uint32_t destination = (instruction >> 6) & UINT32_C(0x1f);
  uint32_t function = instruction & UINT32_C(0x3f);
  uint32_t lane;

  if (machine == NULL || effect == NULL || operation != UINT32_C(0x12) ||
      (selector & UINT32_C(0x10)) == 0u) {
    return false;
  }
  switch (function) {
  case UINT32_C(0x00): /* VMULF */
  case UINT32_C(0x01): /* VMULU */
  case UINT32_C(0x02): /* VRNDP */
  case UINT32_C(0x03): /* VMULQ */
  case UINT32_C(0x04): /* VMUDL */
  case UINT32_C(0x05): /* VMUDM */
  case UINT32_C(0x06): /* VMUDN */
  case UINT32_C(0x07): /* VMUDH */
  case UINT32_C(0x08): /* VMACF */
  case UINT32_C(0x09): /* VMACU */
  case UINT32_C(0x0a): /* VRNDN */
  case UINT32_C(0x0b): /* VMACQ */
  case UINT32_C(0x0c): /* VMADL */
  case UINT32_C(0x0d): /* VMADM */
  case UINT32_C(0x0e): /* VMADN */
  case UINT32_C(0x0f): /* VMADH */
  case UINT32_C(0x1d): /* VSAR */
    break;
  default:
    return false;
  }

  (void)memset(effect, 0, sizeof *effect);
  effect->source_a = source_a;
  effect->source_b = source_b;
  effect->destination = destination;
  effect->vco = machine->rsp.vco;
  effect->vcc = machine->rsp.vcc;
  effect->vce = machine->rsp.vce;
  effect->reads_source_a = true;
  effect->reads_source_b = true;

  if (function == UINT32_C(0x1d)) {
    uint32_t slice_shift;
    bool slice_read_only = false;
    if (element == 0u) {
      slice_shift = 32u;
    } else if (element == 1u) {
      slice_shift = 16u;
    } else if (element == 2u) {
      slice_shift = 0u;
    } else if (t64_has_rsp_vsar_raw_policy(machine) && element >= 8u &&
               element <= 10u) {
      /* Family raw 8, 9, 10: read the high, middle or low slice and write
       * no slice; VS is not read (accumulator cases row V1). */
      slice_shift = 32u - 16u * (element - 8u);
      slice_read_only = true;
      effect->reads_source_a = false;
    } else {
      return false;
    }
    effect->reads_source_b = false;
    for (lane = 0u; lane < 8u; lane++) {
      uint64_t accumulator = machine->rsp.accumulator[lane] &
                            RSP_ACCUMULATOR_MASK;
      uint64_t slice_mask = UINT64_C(0xffff) << slice_shift;
      effect->values[lane] = (uint16_t)(accumulator >> slice_shift);
      effect->accumulators[lane] =
          slice_read_only
              ? accumulator
              : (accumulator & ~slice_mask) |
                    ((uint64_t)rsp_read_vector_element(machine, source_a,
                                                       lane)
                     << slice_shift);
    }
    return true;
  }

  if (!rsp_select_vector_lane(element, 0u, &lane)) {
    return false;
  }
  for (lane = 0u; lane < 8u; lane++) {
    uint32_t source_lane;
    uint16_t source_a_bits;
    uint16_t source_b_bits;
    int32_t signed_a;
    int32_t signed_b;
    int32_t signed_product;
    uint32_t unsigned_product;
    uint64_t accumulator = machine->rsp.accumulator[lane] &
                           RSP_ACCUMULATOR_MASK;
    uint64_t next_accumulator = accumulator;
    uint16_t result = 0u;

    if (!rsp_select_vector_lane(element, lane, &source_lane)) {
      return false;
    }
    source_a_bits = rsp_read_vector_element(machine, source_a, lane);
    source_b_bits = rsp_read_vector_element(machine, source_b, source_lane);
    signed_a = rsp_signed16(source_a_bits);
    signed_b = rsp_signed16(source_b_bits);
    signed_product = signed_a * signed_b;
    unsigned_product = (uint32_t)source_a_bits * (uint32_t)source_b_bits;

    if (function <= UINT32_C(0x0f) && (function & UINT32_C(0x04)) != 0u &&
        t64_has_rsp_acc48_policy(machine)) {
      /* Family rule A1 of the accumulator cases: VMUDL/VMADL (u*u) >> 16,
       * VMUDM/VMADM s*u, VMUDN/VMADN u*s, VMUDH/VMADH (s*s) << 16, replacing
       * or adding into the whole signed 48-bit lane modulo 2^48. */
      int64_t term;
      uint64_t window;

      switch (function & UINT32_C(0x03)) {
      case 0u:
        term = (int64_t)(unsigned_product >> 16);
        break;
      case 1u:
        term = (int64_t)signed_a * (int64_t)source_b_bits;
        break;
      case 2u:
        term = (int64_t)source_a_bits * (int64_t)signed_b;
        break;
      default:
        term = (int64_t)signed_product * INT64_C(65536);
        break;
      }
      if (function >= UINT32_C(0x0c)) {
        term += rsp_signed48(accumulator);
      }
      next_accumulator = (uint64_t)term & RSP_ACCUMULATOR_MASK;
      if ((function & UINT32_C(0x01)) != 0u) {
        /* M and H forms: signed clamp of ACC47..16. */
        result = rsp_clamp_signed_accumulator(next_accumulator, 16u);
      } else {
        /* L and N forms: ACC15..0 while ACC47..16 fits 16 signed bits,
         * else 0x0000 (negative) or 0xffff (positive). */
        window = next_accumulator >> 31;
        if (window == 0u || window == UINT64_C(0x1ffff)) {
          result = (uint16_t)next_accumulator;
        } else {
          result = (next_accumulator & (UINT64_C(1) << 47)) != 0u
                       ? UINT16_C(0x0000)
                       : UINT16_C(0xffff);
        }
      }
      effect->values[lane] = result;
      effect->accumulators[lane] = next_accumulator;
      continue;
    }

    switch (function) {
    case UINT32_C(0x00): /* VMULF */
    case UINT32_C(0x01): { /* VMULU */
      int64_t rounded_product =
          (int64_t)signed_product * INT64_C(2) + INT64_C(0x8000);
      next_accumulator = (uint64_t)rounded_product &
                         RSP_ACCUMULATOR_MASK;
      result = function == UINT32_C(0x00)
                   ? rsp_clamp_signed_accumulator(next_accumulator, 16u)
                   : rsp_clamp_unsigned_accumulator(next_accumulator, 16u);
      break;
    }
    case UINT32_C(0x08): /* VMACF */
    case UINT32_C(0x09): { /* VMACU */
      uint32_t high = (uint32_t)(accumulator >> 16);
      uint32_t product_doubled = (uint32_t)signed_product * UINT32_C(2);
      high += product_doubled;
      next_accumulator = ((uint64_t)high << 16) |
                         (accumulator & UINT64_C(0xffff));
      result = function == UINT32_C(0x08)
                   ? rsp_clamp_signed_accumulator(next_accumulator, 16u)
                   : rsp_clamp_unsigned_accumulator(next_accumulator, 16u);
      break;
    }
    case UINT32_C(0x04): { /* VMUDL: unsigned low partial product */
      uint32_t partial_high = unsigned_product >> 16;
      uint32_t partial =
          (partial_high & UINT32_C(0x8000)) != 0u
              ? partial_high | UINT32_C(0xffff0000)
              : partial_high;
      next_accumulator = (accumulator & UINT64_C(0xffff00000000)) | partial;
      result = rsp_clamp_signed_accumulator(next_accumulator, 0u);
      break;
    }
    case UINT32_C(0x05): { /* VMUDM: signed x unsigned middle product */
      int32_t product = signed_a * (int32_t)source_b_bits;
      next_accumulator = (accumulator & UINT64_C(0xffff00000000)) |
                         (uint64_t)(uint32_t)product;
      result = rsp_clamp_signed_accumulator(next_accumulator, 16u);
      break;
    }
    case UINT32_C(0x06): { /* VMUDN: unsigned x signed middle product */
      int32_t product = (int32_t)source_a_bits * signed_b;
      next_accumulator = (accumulator & UINT64_C(0xffff00000000)) |
                         (uint64_t)(uint32_t)product;
      result = rsp_clamp_signed_accumulator(next_accumulator, 0u);
      break;
    }
    case UINT32_C(0x07): { /* VMUDH: signed high partial product */
      uint32_t high_partial = (uint32_t)signed_product & UINT32_C(0xffff0000);
      next_accumulator = (accumulator & UINT64_C(0xffff00000000)) |
                         (uint64_t)high_partial;
      result = rsp_clamp_signed_accumulator(next_accumulator, 16u);
      break;
    }
    case UINT32_C(0x0c): { /* VMADL: unsigned low partial accumulate */
      uint32_t low32 = (uint32_t)accumulator + (unsigned_product >> 16);
      next_accumulator = (accumulator & UINT64_C(0xffff00000000)) | low32;
      result = rsp_clamp_signed_accumulator(next_accumulator, 0u);
      break;
    }
    case UINT32_C(0x0d): { /* VMADM: signed x unsigned middle accumulate */
      int32_t product = signed_a * (int32_t)source_b_bits;
      uint32_t low32 = (uint32_t)accumulator + (uint32_t)product;
      next_accumulator = (accumulator & UINT64_C(0xffff00000000)) | low32;
      result = rsp_clamp_signed_accumulator(next_accumulator, 16u);
      break;
    }
    case UINT32_C(0x0e): { /* VMADN: unsigned x signed middle accumulate */
      int32_t product = (int32_t)source_a_bits * signed_b;
      uint32_t low32 = (uint32_t)accumulator + (uint32_t)product;
      next_accumulator = (accumulator & UINT64_C(0xffff00000000)) | low32;
      result = rsp_clamp_signed_accumulator(next_accumulator, 0u);
      break;
    }
    case UINT32_C(0x0f): { /* VMADH: signed high partial accumulate */
      uint32_t product_high =
          (uint32_t)signed_product & UINT32_C(0xffff0000);
      uint32_t low32 = (uint32_t)accumulator + product_high;
      next_accumulator = (accumulator & UINT64_C(0xffff00000000)) | low32;
      result = rsp_clamp_signed_accumulator(next_accumulator, 16u);
      break;
    }
    case UINT32_C(0x02): /* VRNDP */
    case UINT32_C(0x0a): { /* VRNDN */
      int64_t signed_accumulator = rsp_signed48(accumulator);
      bool should_add = function == UINT32_C(0x02)
                            ? signed_accumulator >= INT64_C(0)
                            : signed_accumulator < INT64_C(0);
      int64_t rounding_term = (int64_t)signed_b;
      if ((source_a & UINT32_C(1)) != 0u) {
        rounding_term *= INT64_C(65536);
      }
      if (should_add) {
        next_accumulator =
            (accumulator + (uint64_t)rounding_term) &
            RSP_ACCUMULATOR_MASK;
      }
      result = rsp_clamp_signed_accumulator(next_accumulator, 16u);
      effect->reads_source_a = false;
      break;
    }
    case UINT32_C(0x03): { /* VMULQ */
      int32_t quantized = rsp_signed16((uint16_t)signed_product);
      if (signed_product < 0) {
        quantized += INT32_C(32);
      }
      next_accumulator =
          (accumulator & UINT64_C(0xffff)) |
          ((uint64_t)(uint32_t)quantized << 16);
      result = (uint16_t)(rsp_clamp_signed_accumulator(
                              next_accumulator, 17u) &
                          UINT16_C(0xfff0));
      break;
    }
    case UINT32_C(0x0b): { /* VMACQ */
      int64_t signed_accumulator = rsp_signed48(accumulator);
      bool bit21 = (accumulator & (UINT64_C(1) << 21)) != 0u;
      if (!bit21 && signed_accumulator < INT64_C(0)) {
        next_accumulator =
            (accumulator + (UINT64_C(32) << 16)) &
            RSP_ACCUMULATOR_MASK;
      } else if (!bit21 && signed_accumulator > INT64_C(0)) {
        next_accumulator =
            (accumulator - (UINT64_C(32) << 16)) &
            RSP_ACCUMULATOR_MASK;
      }
      result = (uint16_t)(rsp_clamp_signed_accumulator(
                              next_accumulator, 17u) &
                          UINT16_C(0xfff0));
      effect->reads_source_a = false;
      effect->reads_source_b = false;
      break;
    }
    default:
      return false;
    }
    effect->values[lane] = result;
    effect->accumulators[lane] = next_accumulator & RSP_ACCUMULATOR_MASK;
  }
  return true;
}

static bool rsp_decode_vector_compare(const t64_machine *machine,
                                      uint32_t instruction,
                                      rsp_vector_effect *effect) {
  uint32_t operation = instruction >> 26;
  uint32_t selector = (instruction >> 21) & UINT32_C(0x1f);
  uint32_t element = selector & UINT32_C(0x0f);
  uint32_t source_a = (instruction >> 11) & UINT32_C(0x1f);
  uint32_t source_b = (instruction >> 16) & UINT32_C(0x1f);
  uint32_t destination = (instruction >> 6) & UINT32_C(0x1f);
  uint32_t function = instruction & UINT32_C(0x3f);
  uint16_t old_vco;
  uint16_t old_vcc;
  uint8_t old_vce;
  uint16_t vco;
  uint16_t vcc;
  uint8_t vce;
  uint32_t lane;

  if (machine == NULL || effect == NULL || operation != UINT32_C(0x12) ||
      (selector & UINT32_C(0x10)) == 0u) {
    return false;
  }
  switch (function) {
  case UINT32_C(0x20): /* VLT */
  case UINT32_C(0x21): /* VEQ */
  case UINT32_C(0x22): /* VNE */
  case UINT32_C(0x23): /* VGE */
  case UINT32_C(0x24): /* VCL */
  case UINT32_C(0x25): /* VCH */
  case UINT32_C(0x26): /* VCR */
  case UINT32_C(0x27): /* VMRG */
    break;
  default:
    return false;
  }
  if (!rsp_select_vector_lane(element, 0u, &lane)) {
    return false;
  }

  old_vco = machine->rsp.vco;
  old_vcc = machine->rsp.vcc;
  old_vce = machine->rsp.vce;
  vco = function == UINT32_C(0x22) || function == UINT32_C(0x27)
            ? old_vco
            : 0u;
  vcc = function == UINT32_C(0x27) ? old_vcc : 0u;
  vce = function == UINT32_C(0x27) ? old_vce : 0u;
  (void)memset(effect, 0, sizeof *effect);
  effect->source_a = source_a;
  effect->source_b = source_b;
  effect->destination = destination;
  effect->vco = old_vco;
  effect->vcc = old_vcc;
  effect->vce = old_vce;
  effect->reads_source_a = true;
  effect->reads_source_b = true;

  for (lane = 0u; lane < 8u; lane++) {
    uint32_t source_lane;
    uint16_t a_bits;
    uint16_t b_bits;
    int32_t a_signed;
    int32_t b_signed;
    uint16_t result;
    bool select_a = false;

    if (!rsp_select_vector_lane(element, lane, &source_lane)) {
      return false;
    }
    a_bits = rsp_read_vector_element(machine, source_a, lane);
    b_bits = rsp_read_vector_element(machine, source_b, source_lane);
    a_signed = rsp_signed16(a_bits);
    b_signed = rsp_signed16(b_bits);

    switch (function) {
    case UINT32_C(0x20): /* VLT */
      select_a = a_signed < b_signed ||
                 (a_bits == b_bits && ((old_vco >> lane) & 1u) != 0u &&
                  ((old_vce >> lane) & 1u) == 0u);
      if (select_a) {
        vcc |= (uint16_t)(UINT16_C(1) << lane);
      }
      vco = 0u;
      vce = 0u;
      break;
    case UINT32_C(0x21): /* VEQ */
      select_a = a_bits == b_bits && ((old_vce >> lane) & 1u) != 0u;
      if (select_a) {
        vcc |= (uint16_t)(UINT16_C(1) << lane);
      }
      vco = 0u;
      vce = 0u;
      break;
    case UINT32_C(0x22): /* VNE */
      select_a = a_bits != b_bits || ((old_vce >> lane) & 1u) == 0u;
      if (select_a) {
        vcc |= (uint16_t)(UINT16_C(1) << lane);
      }
      /* The operation-specific Appendix pseudocode clears VCO_i only. */
      vco &= (uint16_t)~(uint16_t)(UINT16_C(1) << lane);
      vce = 0u;
      break;
    case UINT32_C(0x23): /* VGE */
      select_a = a_signed > b_signed ||
                 (a_bits == b_bits &&
                  ((((old_vco >> lane) & 1u) == 0u) ||
                   ((old_vce >> lane) & 1u) != 0u));
      if (select_a) {
        vcc |= (uint16_t)(UINT16_C(1) << lane);
      }
      vco = 0u;
      vce = 0u;
      break;
    case UINT32_C(0x24): { /* VCL: consume VCH's flags */
      bool le = ((old_vcc >> lane) & 1u) != 0u;
      bool ge = ((old_vcc >> (lane + 8u)) & 1u) != 0u;
      bool clip_equal = ((old_vco >> (lane + 8u)) & 1u) == 0u;
      bool sign = ((old_vco >> lane) & 1u) != 0u;

      if (sign) {
        uint32_t unsigned_sum = (uint32_t)a_bits + (uint32_t)b_bits;
        uint16_t sum = (uint16_t)unsigned_sum;
        bool carry = unsigned_sum > UINT32_C(0xffff);
        bool lane_vce = ((old_vce >> lane) & 1u) != 0u;

        if (clip_equal) {
          le = (!lane_vce && sum == 0u && !carry) ||
               (lane_vce && (sum == 0u || !carry));
        }
        result = le ? (uint16_t)(UINT16_C(0) - b_bits) : a_bits;
      } else {
        int32_t difference = a_signed - b_signed;
        if (clip_equal) {
          ge = difference >= 0;
        }
        result = ge ? b_bits : a_bits;
      }
      vcc &= (uint16_t)~(uint16_t)((UINT16_C(1) << lane) |
                                   (UINT16_C(1) << (lane + 8u)));
      if (le) {
        vcc |= (uint16_t)(UINT16_C(1) << lane);
      }
      if (ge) {
        vcc |= (uint16_t)(UINT16_C(1) << (lane + 8u));
      }
      effect->values[lane] = result;
      effect->accumulators[lane] =
          (machine->rsp.accumulator[lane] & ~UINT64_C(0xffff)) | result;
      continue;
    }
    case UINT32_C(0x25): { /* VCH: produce clip-chain flags */
      bool sign = ((a_bits ^ b_bits) & UINT16_C(0x8000)) != 0u;
      bool le;
      bool ge;
      bool equal;
      bool lane_vce = false;

      if (sign) {
        int32_t sum = a_signed + b_signed;
        ge = b_signed < 0;
        le = sum <= 0;
        lane_vce = sum == -1;
        equal = sum == 0;
        result = le ? (uint16_t)(UINT16_C(0) - b_bits) : a_bits;
      } else {
        int32_t difference = a_signed - b_signed;
        le = b_signed < 0;
        ge = difference >= 0;
        equal = difference == 0;
        result = ge ? b_bits : a_bits;
      }
      if (le) {
        vcc |= (uint16_t)(UINT16_C(1) << lane);
      }
      if (ge) {
        vcc |= (uint16_t)(UINT16_C(1) << (lane + 8u));
      }
      if (!equal) {
        vco |= (uint16_t)(UINT16_C(1) << (lane + 8u));
      }
      if (sign) {
        vco |= (uint16_t)(UINT16_C(1) << lane);
      }
      if (lane_vce) {
        vce |= (uint8_t)(UINT8_C(1) << lane);
      }
      effect->values[lane] = result;
      effect->accumulators[lane] =
          (machine->rsp.accumulator[lane] & ~UINT64_C(0xffff)) | result;
      continue;
    }
    case UINT32_C(0x26): { /* VCR: one-complement low clip */
      bool sign = ((a_bits ^ b_bits) & UINT16_C(0x8000)) != 0u;
      bool le;
      bool ge;

      if (sign) {
        int32_t sum = a_signed + b_signed + 1;
        ge = b_signed < 0;
        le = sum <= 0;
        result = le ? (uint16_t)~b_bits : a_bits;
      } else {
        int32_t difference = a_signed - b_signed;
        le = b_signed < 0;
        ge = difference >= 0;
        result = ge ? b_bits : a_bits;
      }
      if (le) {
        vcc |= (uint16_t)(UINT16_C(1) << lane);
      }
      if (ge) {
        vcc |= (uint16_t)(UINT16_C(1) << (lane + 8u));
      }
      effect->values[lane] = result;
      effect->accumulators[lane] =
          (machine->rsp.accumulator[lane] & ~UINT64_C(0xffff)) | result;
      continue;
    }
    case UINT32_C(0x27): /* VMRG */
      select_a = ((old_vcc >> lane) & 1u) != 0u;
      result = select_a ? a_bits : b_bits;
      effect->values[lane] = result;
      effect->accumulators[lane] =
          (machine->rsp.accumulator[lane] & ~UINT64_C(0xffff)) | result;
      continue;
    default:
      return false;
    }
    result = select_a ? a_bits : b_bits;
    effect->values[lane] = result;
    effect->accumulators[lane] =
        (machine->rsp.accumulator[lane] & ~UINT64_C(0xffff)) | result;
  }

  effect->vco = vco;
  effect->vcc = vcc;
  effect->vce = vce;
  if (function != UINT32_C(0x27)) {
    effect->writes_vco = true;
    effect->writes_vcc = true;
    effect->writes_vce = true;
  }
  return true;
}

static t64_status t64_rsp_issue_event(t64_machine *machine,
                                      const t64_event *event) {
  uint32_t pc;
  uint32_t instruction;
  uint32_t operation;
  uint32_t rs;
  uint32_t rt;
  uint32_t rd;
  uint32_t element;
  uint32_t vector_source;
  uint32_t vector_target;
  uint32_t vector_result;
  uint32_t store_address = 0u;
  uint32_t store_value = 0u;
  uint32_t store_width = 0u;
  uint16_t vector_results[8];
  uint64_t accumulator_results[8];
  bool write_gpr = false;
  bool write_vector = false;
  bool write_vmov = false;
  bool write_vector_result = false;
  bool write_divider_state = false;
  bool vector_memory_transfer = false;
  bool write_vu_control = false;
  bool write_dmem_word = false;
  bool is_break = false;
  bool is_vnop = false;
  bool is_branch = false;
  bool branch_taken = false;
  bool load_dmem_word = false;
  bool is_store = false;
  bool is_load_or_cop_move = false;
  bool was_delay_slot = false;
  bool pair_vadd = false;
  uint32_t gpr_destination = 0u;
  uint32_t gpr_value = 0u;
  uint32_t vector_destination = 0u;
  uint32_t vector_element = 0u;
  uint32_t vmov_destination = 0u;
  uint32_t vmov_destination_lane = 0u;
  uint16_t vmov_value = 0u;
  uint16_t vector_value = 0u;
  uint32_t scalar_read_mask = 0u;
  uint32_t vector_read_mask = 0u;
  uint32_t scalar_write_delay = 0u;
  uint32_t vector_write_delay = 0u;
  uint32_t load_address = 0u;
  uint32_t load_value = 0u;
  uint32_t load_width = 0u;
  uint32_t cp0_register = 0u;
  uint32_t cp0_value = 0u;
  uint32_t cp0_dp_address = 0u;
  bool cp0_dp_access = false;
  bool cp0_dma_write = false;
  t64_rsp_dma_admission dma_admission = {0};
  t64_status dma_admission_status = T64_STATUS_OK;
  uint32_t vu_control_register = 0u;
  uint32_t vu_control_value = 0u;
  rsp_vector_memory_plan vector_memory_plan = {0};
  bool read_cp0 = false;
  bool write_cp0 = false;
  bool guest_self_halt = false;
  uint32_t branch_target = 0u;
  uint32_t pair_pc = 0u;
  uint32_t pair_instruction = 0u;
  uint32_t pair_source_a = 0u;
  uint32_t pair_source_b = 0u;
  uint32_t pair_destination = 0u;
  uint16_t pair_vector_results[8];
  uint64_t pair_accumulator_results[8];
  rsp_vector_effect vector_effect = {0};
  rsp_divider_effect divider_effect = {0};
  bool vector_effect_valid = false;
  bool supported = false;
  bool dma_active;
  bool dma_conflict;
  t64_rsp_dma_step dma_step;
  t64_status dma_status;
  t64_status status;

  if (machine == NULL || event == NULL || event->device != T64_DEVICE_SP ||
      event->kind != T64_SP_EVENT_RSP_ISSUE) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  if (!t64_has_rsp_functional_profile(machine) ||
      event->token != machine->rsp.issue_sequence) {
    return T64_STATUS_OK;
  }
  machine->rsp_observed_tick = machine->tick;
  machine->rsp_observation_valid = false;
  machine->rsp_observed_pc = 0u;
  machine->rsp_observed_opcode = 0u;
  machine->rsp_observed_outcome = T64_RSP_ATTEMPT_NONE;
  machine->rsp_observed_ready_tick = 0u;
  machine->rsp_observed_second_pc = 0u;
  machine->rsp_observed_second_opcode = 0u;
  machine->rsp_observed_stall_reason = 0u;
  machine->rsp_observed_refusal_reason = T64_RSP_REFUSAL_NONE;
  machine->rsp_observed_dma_action = 0u;
  dma_active = t64_sp_rsp_dma_active(machine);
  if ((machine->rsp.sp_status & T64_RSP_STATUS_HALT) != 0u) {
    if (!dma_active) {
      return T64_STATUS_OK;
    }
    dma_status =
        t64_sp_rsp_dma_preflight(machine, false, false, &dma_step);
    if (dma_status != T64_STATUS_OK) {
      return dma_status;
    }
    status = t64_rsp_schedule_next(machine);
    if (status != T64_STATUS_OK) {
      return status;
    }
    t64_sp_rsp_dma_commit(machine, &dma_step);
    machine->rsp_observed_outcome = T64_RSP_ATTEMPT_NONE;
    return T64_STATUS_OK;
  }
  was_delay_slot = machine->rsp.delay_slot_pending;
  if (machine->rsp.branch_bubble_pending && !was_delay_slot) {
    dma_status =
        t64_sp_rsp_dma_preflight(machine, false, false, &dma_step);
    if (dma_status != T64_STATUS_OK &&
        dma_status != T64_STATUS_BUS_DEVICE_REFUSED) {
      return dma_status;
    }
    dma_conflict = dma_status == T64_STATUS_BUS_DEVICE_REFUSED;
    status = t64_rsp_schedule_next(machine);
    if (status != T64_STATUS_OK) {
      return status;
    }
    if (dma_conflict) {
      if (machine->rsp_observed_refusal_reason == T64_RSP_REFUSAL_NONE) {
        machine->rsp_observed_refusal_reason = T64_RSP_REFUSAL_BANK_CONFLICT;
      }
      machine->rsp_observed_outcome = T64_RSP_ATTEMPT_REFUSED;
      machine->rsp_observed_stall_reason = T64_RSP_STALL_BANK_CONFLICT;
      machine->rsp.stall_slots++;
      return T64_STATUS_OK;
    }
    t64_sp_rsp_dma_commit(machine, &dma_step);
    machine->rsp.branch_bubble_pending = false;
    machine->rsp.stall_slots++;
    machine->rsp_observed_pc = machine->rsp.pc & UINT32_C(0x00000fff);
    machine->rsp_observed_stall_reason = T64_RSP_STALL_BRANCH_BUBBLE;
    return T64_STATUS_OK;
  }
  pc = machine->rsp.pc & UINT32_C(0x00000fff);
  if ((pc & UINT32_C(3)) != 0u || pc > T64_SP_BANK_BYTES - 4u) {
    machine->rsp_observation_valid = false;
    machine->rsp_observed_outcome = T64_RSP_ATTEMPT_REFUSED;
    return T64_STATUS_OK;
  }
  instruction = rsp_read_imem_word(machine, pc);
  operation = instruction >> 26;
  rs = (instruction >> 21) & UINT32_C(0x1f);
  rt = (instruction >> 16) & UINT32_C(0x1f);
  rd = (instruction >> 11) & UINT32_C(0x1f);
  element = (instruction >> 7) & UINT32_C(0x0f);
  machine->rsp_observed_pc = pc;
  machine->rsp_observed_opcode = instruction;
  machine->rsp_observed_outcome = T64_RSP_ATTEMPT_NONE;
  machine->rsp_observation_valid = true;

  if (instruction == 0u) {
    supported = true;
  } else if (operation == UINT32_C(0x08) ||
             operation == UINT32_C(0x09)) {
    uint32_t immediate = rsp_sign_extend16((uint16_t)instruction);

    write_gpr = rt != 0u;
    gpr_destination = rt;
    gpr_value = machine->rsp.gpr[rs] + immediate;
    scalar_read_mask |= UINT32_C(1) << rs;
    scalar_write_delay = UINT32_C(1);
    supported = true;
  } else if (operation == UINT32_C(0x00)) {
    uint32_t function = instruction & UINT32_C(0x3f);
    uint32_t shift = (instruction >> 6) & UINT32_C(0x1f);
    uint32_t left = machine->rsp.gpr[rs];
    uint32_t right = machine->rsp.gpr[rt];
    bool valid = false;

    if (function == UINT32_C(0x0d)) {
      is_break = true;
      supported = true;
    } else if (function == UINT32_C(0x08) ||
               function == UINT32_C(0x09)) {
      bool is_link = function == UINT32_C(0x09);

      valid = rt == 0u && shift == 0u &&
              (is_link || rd == 0u);
      if (is_link && rd == rs) {
        valid = false;
      }
      if ((left & UINT32_C(3)) != 0u) {
        valid = false;
      }
      if (valid) {
        is_branch = true;
        branch_taken = true;
        branch_target = left & UINT32_C(0x00000ffc);
        scalar_read_mask |= UINT32_C(1) << rs;
        if (is_link) {
          write_gpr = rd != 0u;
          gpr_destination = rd;
          gpr_value = (pc + UINT32_C(8)) & UINT32_C(0x00000ffc);
        }
        supported = !was_delay_slot;
      }
    } else if (function == UINT32_C(0x00) ||
               function == UINT32_C(0x02) ||
               function == UINT32_C(0x03)) {
      valid = rs == 0u;
      if (valid) {
        if (function == UINT32_C(0x00)) {
          gpr_value = right << shift;
        } else if (function == UINT32_C(0x02)) {
          gpr_value = right >> shift;
        } else {
          gpr_value = rsp_arithmetic_shift_right32(right, shift);
        }
      }
    } else if (function == UINT32_C(0x04) ||
               function == UINT32_C(0x06) ||
               function == UINT32_C(0x07)) {
      valid = shift == 0u;
      if (valid) {
        uint32_t amount = left & UINT32_C(0x1f);

        if (function == UINT32_C(0x04)) {
          gpr_value = right << amount;
        } else if (function == UINT32_C(0x06)) {
          gpr_value = right >> amount;
        } else {
          gpr_value = rsp_arithmetic_shift_right32(right, amount);
        }
      }
    } else if (function == UINT32_C(0x20) ||
               function == UINT32_C(0x21) ||
               function == UINT32_C(0x22) ||
               function == UINT32_C(0x23) ||
               function == UINT32_C(0x24) ||
               function == UINT32_C(0x25) ||
               function == UINT32_C(0x26) ||
               function == UINT32_C(0x27) ||
               function == UINT32_C(0x2a) ||
               function == UINT32_C(0x2b)) {
      valid = shift == 0u;
      if (valid) {
        switch (function) {
        case UINT32_C(0x20):
        case UINT32_C(0x21):
          gpr_value = left + right;
          break;
        case UINT32_C(0x22):
        case UINT32_C(0x23):
          gpr_value = left - right;
          break;
        case UINT32_C(0x24):
          gpr_value = left & right;
          break;
        case UINT32_C(0x25):
          gpr_value = left | right;
          break;
        case UINT32_C(0x26):
          gpr_value = left ^ right;
          break;
        case UINT32_C(0x27):
          gpr_value = ~(left | right);
          break;
        case UINT32_C(0x2a):
          gpr_value = rsp_signed_less32(left, right) ? 1u : 0u;
          break;
        case UINT32_C(0x2b):
          gpr_value = left < right ? 1u : 0u;
          break;
        default:
          break;
        }
      }
    }
    if (valid && function != UINT32_C(0x08) &&
        function != UINT32_C(0x09) && function != UINT32_C(0x0d)) {
      write_gpr = rd != 0u;
      gpr_destination = rd;
      scalar_read_mask |= UINT32_C(1) << rt;
      if (function != UINT32_C(0x00) && function != UINT32_C(0x02) &&
          function != UINT32_C(0x03)) {
        scalar_read_mask |= UINT32_C(1) << rs;
      }
      scalar_write_delay = UINT32_C(1);
      supported = true;
    }
  } else if (operation == UINT32_C(0x0c) ||
             operation == UINT32_C(0x0d) ||
             operation == UINT32_C(0x0e)) {
    uint32_t immediate = instruction & UINT32_C(0xffff);
    uint32_t left = machine->rsp.gpr[rs];

    if (operation == UINT32_C(0x0c)) {
      gpr_value = left & immediate;
    } else if (operation == UINT32_C(0x0d)) {
      gpr_value = left | immediate;
    } else {
      gpr_value = left ^ immediate;
    }
    write_gpr = rt != 0u;
    gpr_destination = rt;
    scalar_read_mask |= UINT32_C(1) << rs;
    scalar_write_delay = UINT32_C(1);
    supported = true;
  } else if (operation == UINT32_C(0x0f) && rs == 0u) {
    write_gpr = rt != 0u;
    gpr_destination = rt;
    gpr_value = (instruction & UINT32_C(0xffff)) << 16;
    scalar_write_delay = UINT32_C(1);
    supported = true;
  } else if (operation == UINT32_C(0x0a) ||
             operation == UINT32_C(0x0b)) {
    uint32_t left = machine->rsp.gpr[rs];
    uint32_t immediate = rsp_sign_extend16((uint16_t)instruction);

    gpr_value = (operation == UINT32_C(0x0a)
                     ? rsp_signed_less32(left, immediate)
                     : left < immediate)
                    ? 1u
                    : 0u;
    write_gpr = rt != 0u;
    gpr_destination = rt;
    scalar_read_mask |= UINT32_C(1) << rs;
    scalar_write_delay = UINT32_C(1);
    supported = true;
  } else if (operation == UINT32_C(0x12) && rs == UINT32_C(4) &&
             (element & UINT32_C(1)) == 0u && element <= UINT32_C(14) &&
             (instruction & UINT32_C(0x7f)) == 0u) {
    write_vector = true;
    vector_destination = rd;
    vector_element = element;
    vector_value = (uint16_t)machine->rsp.gpr[rt];
    vector_read_mask |= UINT32_C(1) << rd;
    scalar_read_mask |= UINT32_C(1) << rt;
    vector_write_delay = UINT32_C(4);
    is_load_or_cop_move = true;
    is_store = true;
    supported = true;
  } else if (operation == UINT32_C(0x12) &&
             (rs == UINT32_C(2) || rs == UINT32_C(6)) &&
             (instruction & UINT32_C(0x7f)) == 0u && rd <= 2u) {
    vu_control_register = rd;
    if (rs == UINT32_C(2)) {
      if (rd == 0u) {
        gpr_value = machine->rsp.vco;
      } else if (rd == 1u) {
        gpr_value = machine->rsp.vcc;
      } else {
        gpr_value = machine->rsp.vce;
      }
      /* VU moves sign-extend their 16-bit result into the scalar GPR. */
      gpr_value = rsp_sign_extend16((uint16_t)gpr_value);
      write_gpr = rt != 0u;
      gpr_destination = rt;
      scalar_write_delay = UINT32_C(3);
      is_load_or_cop_move = true;
      is_store = true;
    } else {
      write_vu_control = true;
      vu_control_value = machine->rsp.gpr[rt];
      scalar_read_mask |= UINT32_C(1) << rt;
      is_load_or_cop_move = true;
      is_store = true;
    }
    supported = true;
  } else if (operation == UINT32_C(0x12) && rs == 0u &&
             (element & UINT32_C(1)) == 0u && element <= UINT32_C(14) &&
             (instruction & UINT32_C(0x7f)) == 0u) {
    int32_t signed_value =
        rsp_signed16(rsp_read_vector_element(machine, rd, element / 2u));

    write_gpr = rt != 0u;
    gpr_destination = rt;
    gpr_value = (uint32_t)signed_value;
    vector_read_mask |= UINT32_C(1) << rd;
    scalar_write_delay = UINT32_C(3);
    is_load_or_cop_move = true;
    is_store = true;
    supported = true;
  } else if (operation == UINT32_C(0x12) && (rs & UINT32_C(0x10)) != 0u &&
             (instruction & UINT32_C(0x3f)) == UINT32_C(0x33)) {
    uint32_t element_code = rs & UINT32_C(0x0f);
    uint32_t selected_source_lane;
    uint32_t destination_vector = (instruction >> 6) & UINT32_C(0x1f);

    if ((rd <= 7u ||
         (t64_has_rsp_dest_element_policy(machine) && rd <= 15u)) &&
        rsp_select_vector_lane(element_code, rd & UINT32_C(7),
                               &selected_source_lane)) {
      write_vmov = true;
      vmov_destination = destination_vector;
      vmov_destination_lane = rd & UINT32_C(7);
      vmov_value = rsp_read_vector_element(machine, rt, selected_source_lane);
      vector_read_mask |= (UINT32_C(1) << rt) |
                          (UINT32_C(1) << destination_vector);
      vector_write_delay = UINT32_C(4);
      is_store = true;
      supported = true;
    }
  } else if (rsp_decode_vadd(machine, instruction, &vector_source,
                             &vector_target, &vector_result,
                             vector_results, accumulator_results)) {
    write_vector_result = true;
    vector_read_mask |= (UINT32_C(1) << vector_source) |
                        (UINT32_C(1) << vector_target);
    vector_destination = vector_result;
    vector_write_delay = UINT32_C(4);
    supported = true;
  } else if (rsp_decode_vector_basic(machine, instruction, &vector_effect)) {
    write_vector_result = true;
    vector_effect_valid = true;
    if (vector_effect.reads_source_a) {
      vector_read_mask |= UINT32_C(1) << vector_effect.source_a;
    }
    if (vector_effect.reads_source_b) {
      vector_read_mask |= UINT32_C(1) << vector_effect.source_b;
    }
    vector_destination = vector_effect.destination;
    vector_write_delay = UINT32_C(4);
    supported = true;
  } else if (rsp_decode_vector_multiply(machine, instruction,
                                       &vector_effect)) {
    write_vector_result = true;
    vector_effect_valid = true;
    if (vector_effect.reads_source_a) {
      vector_read_mask |= UINT32_C(1) << vector_effect.source_a;
    }
    if (vector_effect.reads_source_b) {
      vector_read_mask |= UINT32_C(1) << vector_effect.source_b;
    }
    vector_destination = vector_effect.destination;
    vector_write_delay = UINT32_C(4);
    supported = true;
  } else if (operation == UINT32_C(0x12) &&
             (rs & UINT32_C(0x10)) != 0u &&
             (instruction & UINT32_C(0x3f)) == UINT32_C(0x37)) {
    /* VNOP retires the fetched instruction without changing vector state. */
    is_vnop = true;
    supported = true;
  } else if (rsp_decode_vector_compare(machine, instruction,
                                      &vector_effect)) {
    write_vector_result = true;
    vector_effect_valid = true;
    if (vector_effect.reads_source_a) {
      vector_read_mask |= UINT32_C(1) << vector_effect.source_a;
    }
    if (vector_effect.reads_source_b) {
      vector_read_mask |= UINT32_C(1) << vector_effect.source_b;
    }
    vector_destination = vector_effect.destination;
    vector_write_delay = UINT32_C(4);
    supported = true;
  } else if (rsp_decode_divider(machine, instruction, &divider_effect)) {
    write_vector = true;
    write_vector_result = true;
    write_divider_state = true;
    vector_destination = divider_effect.destination_vector;
    vector_element = divider_effect.destination_lane * UINT32_C(2);
    vector_value = divider_effect.destination_value;
    vector_read_mask |= UINT32_C(1) << rt;
    vector_write_delay = UINT32_C(4);
    supported = true;
  } else if ((operation == UINT32_C(0x32) ||
              operation == UINT32_C(0x3a)) &&
             rsp_plan_vector_memory(machine, instruction,
                                    &vector_memory_plan)) {
    vector_memory_transfer = true;
    vector_read_mask |= vector_memory_plan.read_register_mask;
    vector_write_delay = UINT32_C(4);
    is_load_or_cop_move = true;
    is_store = true;
    supported = true;
  } else if (operation == UINT32_C(0x10) &&
             (rs == UINT32_C(0) || rs == UINT32_C(4))) {
    uint32_t control_bits = instruction & UINT32_C(0x7ff);

    cp0_register = rd;
    if (control_bits == 0u && cp0_register >= UINT32_C(8) &&
        cp0_register <= UINT32_C(15)) {
      if (!t64_has_rdp_vi_profile(machine)) {
        machine->rsp_observed_refusal_reason =
            T64_RSP_REFUSAL_DP_UNAVAILABLE;
      } else {
        cp0_dp_access = true;
        cp0_dp_address = T64_RSP_DP_REGISTER_BASE +
                         (cp0_register - UINT32_C(8)) * UINT32_C(4);
        if (rs == UINT32_C(0)) {
          status = t64_rdp_read_register(machine, cp0_dp_address,
                                          &cp0_value);
          if (status == T64_STATUS_OK) {
            write_gpr = rt != 0u;
            gpr_destination = rt;
            gpr_value = cp0_value;
            scalar_write_delay = UINT32_C(3);
            is_load_or_cop_move = true;
            is_store = true;
            supported = true;
          } else {
            cp0_dp_access = false;
            machine->rsp_observed_refusal_reason =
                T64_RSP_REFUSAL_DP_UNAVAILABLE;
          }
        } else {
          write_cp0 = true;
          cp0_value = machine->rsp.gpr[rt];
          scalar_read_mask |= UINT32_C(1) << rt;
          is_load_or_cop_move = true;
          is_store = true;
          supported = true;
        }
      }
    } else if (control_bits == 0u && cp0_register <= UINT32_C(7)) {
      if (rs == UINT32_C(0)) {
        status = t64_sp_peek_register(
            machine, T64_SP_REGISTER_BASE + cp0_register * UINT32_C(4),
            &cp0_value);
        if (status == T64_STATUS_OK) {
          read_cp0 = true;
          write_gpr = rt != 0u;
          gpr_destination = rt;
          gpr_value = cp0_value;
          scalar_write_delay = UINT32_C(3);
          is_load_or_cop_move = true;
          is_store = true;
          supported = true;
        }
      } else if (cp0_register == UINT32_C(5) ||
                 cp0_register == UINT32_C(6)) {
        machine->rsp_observed_refusal_reason =
            T64_RSP_REFUSAL_CP0_READ_ONLY;
      } else if (cp0_register == UINT32_C(7) &&
                 machine->rsp.gpr[rt] != 0u) {
        machine->rsp_observed_refusal_reason =
            T64_RSP_REFUSAL_CP0_INVALID_VALUE;
      } else {
        write_cp0 = true;
        cp0_value = machine->rsp.gpr[rt];
        if (cp0_register == UINT32_C(4) &&
            t64_rsp_validate_status_command(
                machine, cp0_value, T64_RSP_STATUS_ORIGIN_GUEST) !=
                T64_STATUS_OK) {
          write_cp0 = false;
          machine->rsp_observed_refusal_reason =
              T64_RSP_REFUSAL_CP0_INVALID_VALUE;
        } else {
          guest_self_halt = cp0_register == UINT32_C(4) &&
                            (cp0_value & UINT32_C(0x2)) != 0u &&
                            (machine->rsp.sp_status &
                             T64_RSP_STATUS_HALT) == 0u;
          scalar_read_mask |= UINT32_C(1) << rt;
          is_load_or_cop_move = true;
          is_store = true;
          supported = true;
        }
      }
    }
  } else if (operation == UINT32_C(0x04) ||
             operation == UINT32_C(0x05) ||
             operation == UINT32_C(0x06) ||
             operation == UINT32_C(0x07) ||
             operation == UINT32_C(0x01)) {
    uint32_t immediate = instruction & UINT32_C(0xffff);
    uint32_t offset = rsp_sign_extend16((uint16_t)immediate) << 2;
    uint32_t left = machine->rsp.gpr[rs];
    uint32_t right = machine->rsp.gpr[rt];
    bool valid = true;

    is_branch = true;
    if (operation == UINT32_C(0x04)) {
      branch_taken = left == right;
      scalar_read_mask |= (UINT32_C(1) << rs) | (UINT32_C(1) << rt);
    } else if (operation == UINT32_C(0x05)) {
      branch_taken = left != right;
      scalar_read_mask |= (UINT32_C(1) << rs) | (UINT32_C(1) << rt);
    } else if (operation == UINT32_C(0x06)) {
      valid = rt == 0u;
      branch_taken = rsp_signed_less32(left, 0u) || left == 0u;
      scalar_read_mask |= UINT32_C(1) << rs;
    } else if (operation == UINT32_C(0x07)) {
      valid = rt == 0u;
      branch_taken = !rsp_signed_less32(left, 0u) && left != 0u;
      scalar_read_mask |= UINT32_C(1) << rs;
    } else {
      switch (rt) {
      case UINT32_C(0):
        branch_taken = rsp_signed_less32(left, 0u);
        break;
      case UINT32_C(1):
        branch_taken = !rsp_signed_less32(left, 0u);
        break;
      case UINT32_C(16):
        branch_taken = rsp_signed_less32(left, 0u);
        write_gpr = true;
        gpr_destination = UINT32_C(31);
        gpr_value = (pc + UINT32_C(8)) & UINT32_C(0x00000ffc);
        break;
      case UINT32_C(17):
        branch_taken = !rsp_signed_less32(left, 0u);
        write_gpr = true;
        gpr_destination = UINT32_C(31);
        gpr_value = (pc + UINT32_C(8)) & UINT32_C(0x00000ffc);
        break;
      default:
        valid = false;
        break;
      }
      if ((rt == UINT32_C(16) || rt == UINT32_C(17)) &&
          rs == UINT32_C(31)) {
        valid = false;
      }
      scalar_read_mask |= UINT32_C(1) << rs;
    }
    branch_target = branch_taken
                        ? (pc + UINT32_C(4) + offset) &
                              UINT32_C(0x00000ffc)
                        : (pc + UINT32_C(8)) & UINT32_C(0x00000ffc);
    supported = valid && !was_delay_slot;
  } else if (operation == UINT32_C(0x02) ||
             operation == UINT32_C(0x03)) {
    uint32_t target = instruction & UINT32_C(0x03ffffff);

    is_branch = true;
    branch_taken = true;
    /* MIPS high address bits are above the 12-bit IMEM PC domain. */
    branch_target = (target << 2) & UINT32_C(0x00000ffc);
    if (operation == UINT32_C(0x03)) {
      write_gpr = true;
      gpr_destination = UINT32_C(31);
      gpr_value = (pc + UINT32_C(8)) & UINT32_C(0x00000ffc);
    }
    supported = !was_delay_slot;
  } else if (operation == UINT32_C(0x20) ||
             operation == UINT32_C(0x21) ||
             operation == UINT32_C(0x23) ||
             operation == UINT32_C(0x24) ||
             operation == UINT32_C(0x25)) {
    uint32_t immediate = rsp_sign_extend16((uint16_t)instruction);
    uint32_t effective_address = machine->rsp.gpr[rs] + immediate;
    bool sign_extend = false;

    if (operation == UINT32_C(0x20) || operation == UINT32_C(0x24)) {
      load_width = 1u;
      sign_extend = operation == UINT32_C(0x20);
    } else if (operation == UINT32_C(0x21) ||
               operation == UINT32_C(0x25)) {
      load_width = 2u;
      sign_extend = operation == UINT32_C(0x21);
    } else {
      load_width = 4u;
    }
    load_address = effective_address & UINT32_C(0x00000fff);
    load_value = 0u;
    for (uint32_t byte = 0u; byte < load_width; byte++) {
      uint32_t address = (load_address + byte) & UINT32_C(0x00000fff);

      load_value = (load_value << 8) | (uint32_t)machine->sp_dmem[address];
    }
    if (sign_extend && load_width == 1u &&
        (load_value & UINT32_C(0x80)) != 0u) {
      load_value |= UINT32_C(0xffffff00);
    } else if (sign_extend && load_width == 2u &&
               (load_value & UINT32_C(0x8000)) != 0u) {
      load_value |= UINT32_C(0xffff0000);
    }
    write_gpr = rt != 0u;
    gpr_destination = rt;
    gpr_value = load_value;
    scalar_read_mask |= UINT32_C(1) << rs;
    scalar_write_delay = UINT32_C(3);
    load_dmem_word = true;
    is_load_or_cop_move = true;
    is_store = true;
    supported = true;
  } else if (operation == UINT32_C(0x28) ||
             operation == UINT32_C(0x29) ||
             operation == UINT32_C(0x2b)) {
    uint32_t immediate = rsp_sign_extend16((uint16_t)instruction);
    uint32_t effective_address = machine->rsp.gpr[rs] + immediate;

    store_width = operation == UINT32_C(0x28)
                      ? 1u
                      : (operation == UINT32_C(0x29) ? 2u : 4u);
    store_address = effective_address & UINT32_C(0x00000fff);
    store_value = machine->rsp.gpr[rt];
    write_dmem_word = true;
    scalar_read_mask |= (UINT32_C(1) << rs) | (UINT32_C(1) << rt);
    is_store = true;
    is_load_or_cop_move = true;
    supported = true;
  }
  if (supported && !guest_self_halt && !is_break && !is_branch &&
      !write_vector_result && !write_vmov && !is_vnop && !was_delay_slot) {
    uint32_t pair_vector_mask;
    bool vector_register_conflict = false;

    pair_pc = (pc + UINT32_C(4)) & UINT32_C(0x00000fff);
    pair_instruction = rsp_read_imem_word(machine, pair_pc);
    if (rsp_decode_vadd(machine, pair_instruction, &pair_source_a,
                        &pair_source_b, &pair_destination,
                        pair_vector_results, pair_accumulator_results)) {
      pair_vector_mask = (UINT32_C(1) << pair_source_a) |
                         (UINT32_C(1) << pair_source_b) |
                         (UINT32_C(1) << pair_destination);
      if (write_vector &&
          (pair_vector_mask & (UINT32_C(1) << vector_destination)) != 0u) {
        vector_register_conflict = true;
      }
      if ((vector_read_mask & (UINT32_C(1) << pair_destination)) != 0u) {
        vector_register_conflict = true;
      }
      if (vector_memory_transfer && vector_memory_plan.load &&
          (pair_vector_mask & vector_memory_plan.write_register_mask) != 0u) {
        vector_register_conflict = true;
      }
      /* VADD consumes and clears VCO; do not pair it across a VCO write. */
      if (write_vu_control && vu_control_register == 0u) {
        vector_register_conflict = true;
      }
      if (!vector_register_conflict) {
        pair_vadd = true;
        machine->rsp_observed_second_pc = pair_pc;
        machine->rsp_observed_second_opcode = pair_instruction;
      }
    }
  }
  cp0_dma_write = write_cp0 &&
                  (cp0_register == UINT32_C(2) ||
                   cp0_register == UINT32_C(3));
  if (!supported) {
    machine->rsp_observed_outcome = T64_RSP_ATTEMPT_REFUSED;
    if (machine->rsp_observed_refusal_reason == T64_RSP_REFUSAL_NONE) {
      machine->rsp_observed_refusal_reason =
          T64_RSP_REFUSAL_UNSUPPORTED_OPCODE;
    }
    if (!dma_active) {
      return T64_STATUS_OK;
    }
    dma_status =
        t64_sp_rsp_dma_preflight(machine, true, false, &dma_step);
    if (dma_status != T64_STATUS_OK &&
        dma_status != T64_STATUS_BUS_DEVICE_REFUSED) {
      return dma_status;
    }
    dma_conflict = dma_status == T64_STATUS_BUS_DEVICE_REFUSED;
    status = t64_rsp_schedule_next(machine);
    if (status != T64_STATUS_OK) {
      return status;
    }
    if (!dma_conflict) {
      t64_sp_rsp_dma_commit(machine, &dma_step);
      if (machine->rsp_observed_stall_reason ==
        T64_RSP_STALL_BANK_CONFLICT) {
        /* sp-dma-beat-priority-v1: stall, do not classify the word yet. */
        machine->rsp_observed_outcome = T64_RSP_ATTEMPT_NONE;
        machine->rsp_observed_refusal_reason = T64_RSP_REFUSAL_NONE;
        machine->rsp_observed_stall_reason = T64_RSP_STALL_BANK_CONFLICT;
        machine->rsp.stall_slots++;
      }
    } else {
      machine->rsp.stall_slots++;
    }
    return T64_STATUS_OK;
  }

  {
    uint64_t ready_tick = 0u;
    uint32_t stall_reason = 0u;
    uint32_t reg;

    for (reg = 0u; reg < UINT32_C(32); reg++) {
      if ((scalar_read_mask & (UINT32_C(1) << reg)) != 0u &&
          machine->rsp.scalar_ready_tick[reg] > ready_tick) {
        ready_tick = machine->rsp.scalar_ready_tick[reg];
        stall_reason = T64_RSP_STALL_SCALAR_READY;
      }
      if ((vector_read_mask & (UINT32_C(1) << reg)) != 0u &&
          machine->rsp.vector_ready_tick[reg] > ready_tick) {
        ready_tick = machine->rsp.vector_ready_tick[reg];
        stall_reason = T64_RSP_STALL_VECTOR_READY;
      }
      if (pair_vadd &&
          ((reg == pair_source_a || reg == pair_source_b) &&
           machine->rsp.vector_ready_tick[reg] > ready_tick)) {
        ready_tick = machine->rsp.vector_ready_tick[reg];
        stall_reason = T64_RSP_STALL_VECTOR_READY;
      }
    }
    if (is_store && machine->rsp.memory_access_ready_tick > ready_tick) {
      ready_tick = machine->rsp.memory_access_ready_tick;
      stall_reason = T64_RSP_STALL_LOAD_STORE;
    }
    if (ready_tick > machine->tick) {
      dma_status = t64_sp_rsp_dma_preflight(
          machine, true,
          write_dmem_word || load_dmem_word || vector_memory_transfer,
          &dma_step);
      if (dma_status != T64_STATUS_OK &&
          dma_status != T64_STATUS_BUS_DEVICE_REFUSED) {
        return dma_status;
      }
      dma_conflict = dma_status == T64_STATUS_BUS_DEVICE_REFUSED;
      status = t64_rsp_schedule_next(machine);
      if (status != T64_STATUS_OK) {
        return status;
      }
      if (!dma_conflict) {
        t64_sp_rsp_dma_commit(machine, &dma_step);
      } else {
        machine->rsp_observed_refusal_reason =
            T64_RSP_REFUSAL_BANK_CONFLICT;
        machine->rsp_observed_outcome = T64_RSP_ATTEMPT_REFUSED;
      }
      machine->rsp_observed_ready_tick = ready_tick;
      machine->rsp_observed_stall_reason =
          dma_conflict || machine->rsp_observed_stall_reason ==
                              T64_RSP_STALL_BANK_CONFLICT
              ? T64_RSP_STALL_BANK_CONFLICT
              : stall_reason;
      machine->rsp.stall_slots++;
      return T64_STATUS_OK;
    }
  }

  dma_status = t64_sp_rsp_dma_preflight(
      machine, true,
      write_dmem_word || load_dmem_word || vector_memory_transfer,
      &dma_step);
  if (dma_status != T64_STATUS_OK &&
      dma_status != T64_STATUS_BUS_DEVICE_REFUSED) {
    return dma_status;
  }
  dma_conflict = dma_status == T64_STATUS_BUS_DEVICE_REFUSED;
  if (!dma_conflict && cp0_dma_write) {
    dma_admission_status = t64_sp_rsp_dma_admission_preflight(
        machine, cp0_register == UINT32_C(2), cp0_value,
        cp0_register * UINT32_C(4), &dma_step, &dma_admission);
  }
  if (!is_break || dma_active) {
    status = t64_rsp_schedule_next(machine);
    if (status != T64_STATUS_OK) {
      machine->rsp_observed_outcome = T64_RSP_ATTEMPT_REFUSED;
      return status;
    }
  }
  if (dma_conflict) {
    if (machine->rsp_observed_refusal_reason == T64_RSP_REFUSAL_NONE) {
      machine->rsp_observed_refusal_reason = T64_RSP_REFUSAL_BANK_CONFLICT;
    }
    machine->rsp_observed_outcome = T64_RSP_ATTEMPT_REFUSED;
    machine->rsp_observed_stall_reason = T64_RSP_STALL_BANK_CONFLICT;
    machine->rsp.stall_slots++;
    return T64_STATUS_OK;
  }
  if (machine->rsp_observed_stall_reason ==
        T64_RSP_STALL_BANK_CONFLICT) {
    /* sp-dma-beat-priority-v1: the beat commits, nothing retires, the whole
     * instruction is fetched and decoded again at the next opportunity. */
    t64_sp_rsp_dma_commit(machine, &dma_step);
    machine->rsp_observed_outcome = T64_RSP_ATTEMPT_NONE;
    machine->rsp_observed_refusal_reason = T64_RSP_REFUSAL_NONE;
    machine->rsp_observed_stall_reason = T64_RSP_STALL_BANK_CONFLICT;
    machine->rsp.stall_slots++;
    return T64_STATUS_OK;
  }
  if (cp0_dma_write && dma_admission_status != T64_STATUS_OK) {
    if (t64_has_rsp_dma_beat_policy(machine) &&
        dma_admission.refusal_reason == T64_RSP_REFUSAL_DMA_QUEUE_FULL) {
      /* Full queue: the due DMA step commits and the write is retried. */
      t64_sp_rsp_dma_commit(machine, &dma_step);
      machine->rsp_observed_outcome = T64_RSP_ATTEMPT_NONE;
      machine->rsp_observed_refusal_reason = T64_RSP_REFUSAL_NONE;
      machine->rsp_observed_stall_reason = T64_RSP_STALL_DMA_QUEUE_FULL;
      machine->rsp.stall_slots++;
      return T64_STATUS_OK;
    }
    machine->rsp_observed_outcome = T64_RSP_ATTEMPT_REFUSED;
    t64_sp_rsp_dma_admission_refuse(machine, &dma_admission);
    return dma_admission_status == T64_STATUS_BUS_DEVICE_REFUSED
               ? T64_STATUS_OK
               : dma_admission_status;
  }
  t64_sp_rsp_dma_commit(machine, &dma_step);

  if (read_cp0) {
    status = t64_machine_bus_read(
        machine, T64_SP_REGISTER_BASE + cp0_register * UINT32_C(4), 4u,
        &cp0_value);
    if (status != T64_STATUS_OK) {
      machine->rsp_observed_outcome = T64_RSP_ATTEMPT_REFUSED;
      return status;
    }
    gpr_value = cp0_value;
  }
  if (vector_memory_transfer && vector_memory_plan.load) {
    uint32_t byte;

    for (byte = 0u; byte < vector_memory_plan.memory_count; byte++) {
      uint32_t byte_value = 0u;

      status = t64_machine_bus_read(
          machine,
          T64_RSP_DMEM_BASE +
              (uint32_t)vector_memory_plan.memory_address[byte],
          1u, &byte_value);
      if (status != T64_STATUS_OK) {
        machine->rsp_observed_outcome = T64_RSP_ATTEMPT_REFUSED;
        return status;
      }
      vector_memory_plan.memory_value[byte] = (uint8_t)byte_value;
    }
  }
  if (load_dmem_word) {
    load_value = 0u;
    for (uint32_t byte = 0u; byte < load_width; byte++) {
      uint32_t address = (load_address + byte) & UINT32_C(0x00000fff);
      uint32_t byte_value = 0u;

      status = t64_machine_bus_read(machine, T64_RSP_DMEM_BASE + address, 1u,
                                    &byte_value);
      if (status != T64_STATUS_OK) {
        machine->rsp_observed_outcome = T64_RSP_ATTEMPT_REFUSED;
        return status;
      }
      load_value = (load_value << 8) | (byte_value & UINT32_C(0xff));
    }
    if (load_width == 1u && (load_value & UINT32_C(0x80)) != 0u &&
        (operation == UINT32_C(0x20))) {
      load_value |= UINT32_C(0xffffff00);
    } else if (load_width == 2u &&
               (load_value & UINT32_C(0x8000)) != 0u &&
               operation == UINT32_C(0x21)) {
      load_value |= UINT32_C(0xffff0000);
    }
    gpr_value = load_value;
  }
  if (write_cp0) {
    if (cp0_dma_write) {
      t64_sp_rsp_dma_admission_commit(machine, &dma_admission);
    } else if (cp0_dp_access) {
      status = t64_rdp_write_register(machine, cp0_dp_address, cp0_value);
      if (status != T64_STATUS_OK) {
        machine->rsp_observed_outcome = T64_RSP_ATTEMPT_REFUSED;
        if (machine->rsp_observed_refusal_reason == T64_RSP_REFUSAL_NONE) {
          if (status == T64_STATUS_BUS_DEVICE_REFUSED &&
              (cp0_register == UINT32_C(10) ||
               cp0_register >= UINT32_C(12))) {
            machine->rsp_observed_refusal_reason =
                T64_RSP_REFUSAL_CP0_READ_ONLY;
          } else if (status == T64_STATUS_BUS_DEVICE_REFUSED) {
            machine->rsp_observed_refusal_reason =
                T64_RSP_REFUSAL_CP0_INVALID_VALUE;
          } else {
            machine->rsp_observed_refusal_reason =
                T64_RSP_REFUSAL_DP_UNAVAILABLE;
          }
        }
        return status == T64_STATUS_BUS_DEVICE_REFUSED ? T64_STATUS_OK
                                                       : status;
      }
    } else if (cp0_register == UINT32_C(4)) {
      status = t64_sp_rsp_guest_status_write(machine, cp0_value);
      if (status != T64_STATUS_OK) {
        machine->rsp_observed_outcome = T64_RSP_ATTEMPT_REFUSED;
        if (machine->rsp_observed_refusal_reason == T64_RSP_REFUSAL_NONE) {
          machine->rsp_observed_refusal_reason =
              T64_RSP_REFUSAL_CP0_INVALID_VALUE;
        }
        return status == T64_STATUS_BUS_DEVICE_REFUSED ? T64_STATUS_OK
                                                       : status;
      }
    } else {
      status = t64_machine_bus_write(
          machine, T64_SP_REGISTER_BASE + cp0_register * UINT32_C(4), 4u,
          cp0_value);
      if (status != T64_STATUS_OK) {
        machine->rsp_observed_outcome = T64_RSP_ATTEMPT_REFUSED;
        if (machine->rsp_observed_refusal_reason == T64_RSP_REFUSAL_NONE) {
          machine->rsp_observed_refusal_reason =
              T64_RSP_REFUSAL_UNSUPPORTED_OPCODE;
        }
        return status == T64_STATUS_BUS_DEVICE_REFUSED ? T64_STATUS_OK
                                                       : status;
      }
    }
  }
  if (write_vu_control) {
    if (vu_control_register == 0u) {
      machine->rsp.vco = (uint16_t)vu_control_value;
    } else if (vu_control_register == 1u) {
      machine->rsp.vcc = (uint16_t)vu_control_value;
    } else {
      machine->rsp.vce = (uint8_t)vu_control_value;
    }
  }

  if (write_gpr) {
    machine->rsp.gpr[gpr_destination] = gpr_value;
    if (scalar_write_delay != 0u) {
      machine->rsp.scalar_ready_tick[gpr_destination] =
          rsp_ready_tick_after(machine->tick, scalar_write_delay);
    }
  }
  if (write_vector) {
    rsp_write_vector_element(machine, vector_destination,
                             vector_element / 2u, vector_value);
    if (vector_write_delay != 0u) {
      machine->rsp.vector_ready_tick[vector_destination] =
          rsp_ready_tick_after(machine->tick, vector_write_delay);
    }
  }
  if (write_vmov) {
    rsp_write_vector_element(machine, vmov_destination,
                             vmov_destination_lane, vmov_value);
    machine->rsp.vector_ready_tick[vmov_destination] =
        rsp_ready_tick_after(machine->tick, vector_write_delay);
    machine->rsp.accumulator[vmov_destination_lane] =
        (machine->rsp.accumulator[vmov_destination_lane] &
         ~UINT64_C(0xffff)) |
        (uint64_t)vmov_value;
    machine->rsp.accumulator_ready_tick[vmov_destination_lane] =
        rsp_ready_tick_after(machine->tick, vector_write_delay);
  }
  if (vector_memory_transfer && vector_memory_plan.load) {
    uint32_t index;

    for (index = 0u; index < vector_memory_plan.write_count; index++) {
      uint32_t reg = vector_memory_plan.write_register[index];
      uint32_t byte = vector_memory_plan.write_byte[index];

      machine->rsp.vector[reg][byte] =
          rsp_vector_memory_loaded_byte(&vector_memory_plan, index);
    }
    for (index = 0u; index < 32u; index++) {
      if ((vector_memory_plan.write_register_mask &
           (UINT32_C(1) << index)) != 0u) {
        machine->rsp.vector_ready_tick[index] =
            rsp_ready_tick_after(machine->tick, vector_write_delay);
      }
    }
  }
  if (write_vector_result && write_divider_state) {
    uint64_t ready_tick =
        rsp_ready_tick_after(machine->tick, vector_write_delay);
    uint32_t lane;

    for (lane = 0u; lane < 8u; lane++) {
      machine->rsp.accumulator[lane] =
          (machine->rsp.accumulator[lane] & ~UINT64_C(0xffff)) |
          (uint64_t)divider_effect.accumulator_values[lane];
      machine->rsp.accumulator_ready_tick[lane] = ready_tick;
    }
    machine->rsp.divider_input = divider_effect.divider_input;
    machine->rsp.divider_result = divider_effect.divider_result;
    machine->rsp.divider_high_valid = divider_effect.divider_high_valid;
  } else if (write_vector_result) {
    uint64_t ready_tick =
        rsp_ready_tick_after(machine->tick, vector_write_delay);
    if (vector_effect_valid) {
      rsp_commit_vector_effect(machine, &vector_effect, ready_tick);
    } else {
      rsp_commit_vadd(machine, vector_result, vector_results,
                      accumulator_results, ready_tick);
    }
  }
  if (pair_vadd) {
    rsp_commit_vadd(machine, pair_destination, pair_vector_results,
                    pair_accumulator_results,
                    rsp_ready_tick_after(machine->tick, UINT64_C(4)));
  }
  if (write_dmem_word) {
    for (uint32_t byte = 0u; byte < store_width; byte++) {
      uint32_t address = (store_address + byte) & UINT32_C(0x00000fff);
      uint32_t shift = (store_width - byte - 1u) * 8u;
      uint32_t byte_value = (store_value >> shift) & UINT32_C(0xff);

      status = t64_machine_bus_write(machine, T64_RSP_DMEM_BASE + address, 1u,
                                     byte_value);
      if (status != T64_STATUS_OK) {
        machine->rsp_observed_outcome = T64_RSP_ATTEMPT_REFUSED;
        return status;
      }
    }
  }
  if (vector_memory_transfer && !vector_memory_plan.load) {
    uint32_t byte;

    for (byte = 0u; byte < vector_memory_plan.memory_count; byte++) {
      status = t64_machine_bus_write(
          machine,
          T64_RSP_DMEM_BASE +
              (uint32_t)vector_memory_plan.memory_address[byte],
          1u, vector_memory_plan.memory_value[byte]);
      if (status != T64_STATUS_OK) {
        machine->rsp_observed_outcome = T64_RSP_ATTEMPT_REFUSED;
        return status;
      }
    }
  }
  if (is_load_or_cop_move) {
    machine->rsp.memory_access_ready_tick =
        rsp_ready_tick_after(machine->tick, UINT64_C(3));
  }
  if (is_break) {
    machine->rsp.sp_status |= T64_RSP_STATUS_HALT | T64_RSP_STATUS_BROKE;
    if (t64_has_rsp_resume_policy(machine)) {
      /* sp-break-resume-v1: continue at the next architectural PC. */
      machine->rsp.pc = was_delay_slot
                            ? machine->rsp.delay_target & UINT32_C(0x00000ffc)
                            : (pc + UINT32_C(4)) & UINT32_C(0x00000ffc);
      machine->rsp.delay_slot_pending = false;
      machine->rsp.branch_bubble_pending = false;
    } else if (was_delay_slot) {
      machine->rsp.delay_slot_pending = false;
      machine->rsp.branch_bubble_pending = false;
    }
    if ((machine->rsp.sp_status & T64_RSP_STATUS_INTR_BREAK) != 0u) {
      t64_mi_set_pending(machine, UINT32_C(1));
    }
  } else if (is_branch) {
    machine->rsp.delay_slot_pending = true;
    machine->rsp.branch_bubble_pending = branch_taken;
    machine->rsp.delay_target = branch_target;
    machine->rsp.pc = (pc + UINT32_C(4)) & UINT32_C(0x00000ffc);
  } else if (was_delay_slot) {
    machine->rsp.delay_slot_pending = false;
    machine->rsp.pc = machine->rsp.delay_target & UINT32_C(0x00000ffc);
  } else {
    machine->rsp.pc = (pc + (pair_vadd ? UINT32_C(8) : UINT32_C(4))) &
                      UINT32_C(0x00000ffc);
  }
  machine->rsp.retired_instructions += pair_vadd ? UINT64_C(2) : UINT64_C(1);
  machine->rsp_observed_outcome = T64_RSP_ATTEMPT_RETIRED;
  if (!is_break &&
      (machine->rsp.sp_status & T64_RSP_STATUS_SINGLE_STEP) != 0u) {
    machine->rsp.sp_status |= T64_RSP_STATUS_HALT;
  }
  return T64_STATUS_OK;
}

t64_status t64_rsp_start(t64_machine *machine) {
  t64_status status;

  if (machine == NULL) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  if (!t64_has_rsp_functional_profile(machine)) {
    return T64_STATUS_BUS_DEVICE_REFUSED;
  }
  if (!machine->has_image) {
    return T64_STATUS_NOT_READY;
  }
  status = t64_rsp_ensure_opportunity(machine);
  if (status == T64_STATUS_OK) {
    machine->rsp.sp_status &= ~T64_RSP_STATUS_HALT;
  }
  return status;
}

/* The closed handler table of the state importer (plan 09-09) maps a queued
 * (SP, RSP_ISSUE) event back to the file-static issue handler through this one
 * accessor; no existing body or linkage changes. */
t64_event_handler_fn t64_rsp_issue_event_handler(void) {
  return t64_rsp_issue_event;
}
