/*
 * The shared host content module (Phase 25, plan 25-02). See t64h_content.h.
 *
 * The allocator is the SDL shell's, moved verbatim. The admission policy tries the demo
 * profile first and retries the retail profile exactly once, only on a demo
 * T64_STATUS_INVALID_ROM refusal; every other refusal is final. A refusal destroys the
 * machine built along the way, so no block outlives a final refusal.
 */
#include "t64h_content.h"

#include <stdlib.h>

bool t64h_allocate(void *context, size_t size, size_t alignment, t64_host_storage *out) {
  size_t align = alignment;
  uint8_t *raw;
  uintptr_t aligned;

  (void)context;
  if (out == NULL || size == 0u || alignment == 0u || (alignment & (alignment - 1u)) != 0u) {
    return false;
  }
  if (align < sizeof(void *)) {
    align = sizeof(void *);
  }
  raw = (uint8_t *)malloc(size + align + sizeof(void *));
  if (raw == NULL) {
    return false;
  }
  aligned = ((uintptr_t)raw + sizeof(void *) + align - 1u) / align * align;
  ((void **)aligned)[-1] = raw;
  out->data = (void *)aligned;
  out->capacity = size;
  out->alignment = align;
  return true;
}

void t64h_release(void *context, t64_host_storage storage) {
  (void)context;
  if (storage.data != NULL) {
    free(((void **)storage.data)[-1]);
  }
}

/* Copy a fixed profile id into the caller buffer, bounded and terminated. */
static void copy_profile_id(char out[T64_PROFILE_TEXT_CAPACITY], const char *id) {
  size_t i = 0u;

  while (id[i] != '\0' && i + 1u < T64_PROFILE_TEXT_CAPACITY) {
    out[i] = id[i];
    i++;
  }
  out[i] = '\0';
}

/* Create a machine for profile and admit the bytes. On any refusal the machine is
 * destroyed and *machine_out is NULL, so a caller that retries starts from nothing. */
static t64_status admit_under(const t64_host_allocator *allocator,
                              const t64_profile_descriptor *profile, const uint8_t *bytes,
                              size_t length, t64_machine **machine_out) {
  t64_status status = t64_machine_create(
      &(t64_machine_create_info)T64_MACHINE_CREATE_INFO_INIT(allocator, profile), machine_out);

  if (status != T64_STATUS_OK) {
    *machine_out = NULL;
    return status;
  }
  status = t64_machine_admit_rom(*machine_out, bytes, length);
  if (status != T64_STATUS_OK) {
    t64_machine_destroy(*machine_out);
    *machine_out = NULL;
  }
  return status;
}

t64_status t64h_admit_content(const t64_host_allocator *allocator, const uint8_t *bytes,
                              size_t length, t64_machine **machine_out,
                              char profile_id_out[T64_PROFILE_TEXT_CAPACITY]) {
  const t64_profile_descriptor *profile = NULL;
  t64_status status;

  if (machine_out == NULL) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  *machine_out = NULL;
  if (profile_id_out != NULL) {
    profile_id_out[0] = '\0';
  }
  /* Reject before any lookup or allocation: a zero or over-bound length and a NULL
   * pointer or allocator are INVALID_ARGUMENT, never an INVALID_ROM retry. */
  if (allocator == NULL || bytes == NULL || length == 0u || length > T64H_MAX_CONTENT_BYTES) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  status = t64_profile_lookup(T64H_DEMO_PROFILE_ID, &profile);
  if (status != T64_STATUS_OK || profile == NULL) {
    return status;
  }
  status = admit_under(allocator, profile, bytes, length, machine_out);
  if (status == T64_STATUS_INVALID_ROM) {
    status = t64_profile_lookup(T64H_RETAIL_PROFILE_ID, &profile);
    if (status != T64_STATUS_OK || profile == NULL) {
      return status;
    }
    status = admit_under(allocator, profile, bytes, length, machine_out);
    if (status == T64_STATUS_OK && profile_id_out != NULL) {
      copy_profile_id(profile_id_out, T64H_RETAIL_PROFILE_ID);
    }
    return status;
  }
  if (status == T64_STATUS_OK && profile_id_out != NULL) {
    copy_profile_id(profile_id_out, T64H_DEMO_PROFILE_ID);
  }
  return status;
}

t64_status t64h_admit_content_as(const t64_host_allocator *allocator,
                                 const char *profile_id, const uint8_t *bytes,
                                 size_t length, t64_machine **machine_out,
                                 char profile_id_out[T64_PROFILE_TEXT_CAPACITY]) {
  const t64_profile_descriptor *profile = NULL;
  t64_status status;

  if (machine_out == NULL) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  *machine_out = NULL;
  if (profile_id_out != NULL) {
    profile_id_out[0] = '\0';
  }
  /* Reject before any lookup or allocation: same argument rows as the shared
   * policy, plus a NULL or empty profile id. */
  if (allocator == NULL || bytes == NULL || profile_id == NULL ||
      profile_id[0] == '\0' || length == 0u ||
      length > T64H_MAX_CONTENT_BYTES) {
    return T64_STATUS_INVALID_ARGUMENT;
  }
  status = t64_profile_lookup(profile_id, &profile);
  if (status != T64_STATUS_OK || profile == NULL) {
    return status;
  }
  status = admit_under(allocator, profile, bytes, length, machine_out);
  if (status == T64_STATUS_OK && profile_id_out != NULL) {
    copy_profile_id(profile_id_out, profile_id);
  }
  return status;
}

