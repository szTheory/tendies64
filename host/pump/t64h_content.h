/*
 * The shared host content module (Phase 25, plan 25-02, decisions D-23, D-24, D-28,
 * D-31). One aligned allocator and one content-admission policy, so the optional SDL
 * shell, the host tests and the libretro module cannot drift.
 *
 * Pure C99 on the installed package: this header and its implementation include only
 * <stdbool.h> <stddef.h> <stdint.h> and <tendies64/t64_machine.h>
 * (scripts/check-host-includes.sh guards it). It reads no host clock, file, entropy or
 * thread; the caller owns the content bytes.
 *
 * The allocator is the SDL shell's, moved verbatim: aligned by arithmetic over malloc,
 * with the raw pointer kept in the word before the block the core sees, and a floor of
 * sizeof(void *) on the alignment. The admission policy is the shell's as well: try
 * the demo profile first, and retry the retail profile exactly once, only when the demo
 * admission answered T64_STATUS_INVALID_ROM. Every other refusal is final. Admission
 * normalizes the z64, n64 and v64 byte orders by content (the core's detect_order), so
 * no caller needs to know the order.
 */
#ifndef T64H_CONTENT_H
#define T64H_CONTENT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include <tendies64/t64_machine.h>

/* The largest content the host admits: 64 MiB, the same bound the SDL shell's file read
 * uses. A zero length and a length over this bound are T64_STATUS_INVALID_ARGUMENT and
 * never reach a profile lookup, so they never trigger the retail retry. */
#define T64H_MAX_CONTENT_BYTES (64u * 1024u * 1024u)

/* The shipped profile ids: the demo profile admission tries first and the retail
 * profile it retries once. They are the exact CONTEXT strings; the values must not
 * change (they are the selected profile identity). */
#define T64H_DEMO_PROFILE_ID "ntsc-cart-4m-openipl3-rdram-b-t1-si-v2-s32k"
#define T64H_RETAIL_PROFILE_ID "ntsc-cart-4m-retail-local-v1"

/* The aligned allocator the core calls through the host allocator callbacks. Returns
 * false for a NULL output, a zero size, a zero alignment or a non-power-of-two
 * alignment, or when malloc fails. The returned address is aligned to at least
 * max(alignment, sizeof(void *)). */
bool t64h_allocate(void *context, size_t size, size_t alignment, t64_host_storage *out);

/* Release a block t64h_allocate returned. A NULL data pointer is ignored. */
void t64h_release(void *context, t64_host_storage storage);

/* The allocator callbacks above as a ready host allocator (context NULL). */
#define T64H_DEFAULT_ALLOCATOR T64_HOST_ALLOCATOR_INIT(t64h_allocate, t64h_release, NULL)

/* Admit content under the demo profile, or retry once under the retail profile when the
 * demo admission answered T64_STATUS_INVALID_ROM.
 *
 * Refusals: a NULL allocator, a NULL bytes pointer or a zero or over-T64H_MAX_CONTENT_BYTES
 * length is T64_STATUS_INVALID_ARGUMENT before any lookup; an unknown profile or a
 * machine-create failure is final; a demo admission status other than
 * T64_STATUS_INVALID_ROM is final. On success *machine_out is the admitted machine and
 * profile_id_out holds the selected profile id. On a final refusal *machine_out is NULL
 * and profile_id_out is empty; the demo or retail machine built along the way is
 * destroyed, so every block is released through the allocator. */
t64_status t64h_admit_content(const t64_host_allocator *allocator, const uint8_t *bytes,
                              size_t length, t64_machine **machine_out,
                              char profile_id_out[T64_PROFILE_TEXT_CAPACITY]);

/* Admit content under one explicit profile id (no demo-then-retail retry).
 *
 * Refusals match t64h_admit_content: a NULL allocator, a NULL bytes pointer, a
 * NULL or empty profile id, or a zero or over-T64H_MAX_CONTENT_BYTES length is
 * T64_STATUS_INVALID_ARGUMENT before any allocation; an unknown profile or a
 * machine-create/admission failure is final. On success *machine_out is the
 * admitted machine and profile_id_out holds the given id. The hidden libretro
 * test admission override is the only caller; the SDL path keeps
 * t64h_admit_content's demo-then-retail order unchanged. */
t64_status t64h_admit_content_as(const t64_host_allocator *allocator,
                                 const char *profile_id, const uint8_t *bytes,
                                 size_t length, t64_machine **machine_out,
                                 char profile_id_out[T64_PROFILE_TEXT_CAPACITY]);

#endif /* T64H_CONTENT_H */
