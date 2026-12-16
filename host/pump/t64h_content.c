/*
 * The shared host content module (Phase 25, plan 25-02). See t64h_content.h.
 *
 * RED stub: the allocator is moved from the SDL shell, but admission is not implemented
 * yet. The retail-retry case exercises t64h_admit_content and must fail until the demo-
 * to-retail policy lands.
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

t64_status t64h_admit_content(const t64_host_allocator *allocator, const uint8_t *bytes,
                              size_t length, t64_machine **machine_out,
                              char profile_id_out[T64_PROFILE_TEXT_CAPACITY]) {
  (void)allocator;
  (void)bytes;
  (void)length;
  if (machine_out != NULL) {
    *machine_out = NULL;
  }
  if (profile_id_out != NULL) {
    profile_id_out[0] = '\0';
  }
  return T64_STATUS_INVALID_ARGUMENT;
}
