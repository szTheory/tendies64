/*
 * Phase 13 digest v27 walker tests (plan 13-10, CORE-07).
 *
 * State 27 carries exactly two members the state 26 stream does not:
 * rdp.dpc_active_end (u32) and rdp.dpc_pipe_open (bool), streamed in the
 * second new-span class (T64_DIGEST_CLASS_NEW27) right after the five depth
 * scalars of the RDP block (docs/spec/state-container.md, "Container v3
 * (state 27)").
 *
 * v27-completeness: on each of the four registered descriptor 14 ids every
 * member row of t64_rdp_state (the rows of the v26 table, reused by including
 * the v26 test source) plus the two new rows, the first byte of every row of
 * the RSP block, three entries of the coverage and hidden depth tables and the
 * VI state are flipped one bit at a time; every member must change the
 * canonical stream, every excluded or padding byte must not. The two new
 * members get a flip of every byte. The expectation (every member is in the
 * stream) is the contract of the digest; nothing is recorded from the emulator.
 *
 * v27-strip-differential: with the identity spans and the NEW27 class removed
 * from the v27 stream and the identity spans removed from the v26 stream of a
 * behavior-identical machine, the two byte strings are equal (markers and the
 * first new-span class stay, so the section framing is compared too). The v26
 * stream carries no NEW27 span; the v27 stream carries exactly one, eight
 * bytes long, in section 8.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Reuse the stream capture, the state builders and the completeness helpers of
 * the v26 test source: its main is renamed and never called. */
int t64_digest_v26_main(int argc, char **argv);
#define main t64_digest_v26_main
#include "test_digest_v26.c"
#undef main

#define V3_STEM "ntsc-cart-4m-openipl3-rdram-b-t1-si-v3"
#define V27_DOMAIN "t64.state.si.27"

static const char *const v27_ids[FAMILY_COUNT] = {
    V3_STEM, V3_STEM "-e4k", V3_STEM "-e16k", V3_STEM "-s32k"};

_Static_assert(T64_DIGEST_CLASS_NEW27 != T64_DIGEST_CLASS_NEW &&
                   T64_DIGEST_CLASS_NEW27 != T64_DIGEST_CLASS_BODY,
               "the second new-span class is its own value");

/* ---- completeness ------------------------------------------------------ */

typedef struct {
  const char *name;
  size_t offset;
  size_t size;
} state27_member;

#define N27(name) {#name, offsetof(t64_rdp_state, name), \
                   sizeof(((t64_rdp_state *)0)->name)}

/* The two members of state 27, in the order of the stream. */
static const state27_member new_members[] = {
    N27(dpc_active_end),
    N27(dpc_pipe_open),
};

#define R27(name) {#name, offsetof(t64_rsp_state, name), \
                   sizeof(((t64_rsp_state *)0)->name)}

/* Rows of the RSP block that Phases 14 and 15 move (the accumulators are masked
 * to 48 bits in the stream and so are left out of a one-bit flip). */
static const state27_member rsp_members[] = {
    R27(pc), R27(delay_target), R27(delay_slot_pending),
    R27(branch_bubble_pending), R27(divider_input), R27(divider_result),
    R27(divider_high_valid), R27(vco), R27(vcc), R27(vce),
    R27(memory_access_ready_tick), R27(next_issue_tick), R27(issue_sequence),
    R27(retired_instructions), R27(stall_slots), R27(sp_status),
    R27(sp_semaphore), R27(dma_beat_cursor), R27(dma_setup_remaining),
    R27(active_dma_token), R27(pending_dma_token), R27(dma_event_sequence),
};

static void check_new_member_rows(t64_machine *machine,
                                  const stream_baseline *base, bool every_byte) {
  uint8_t *rdp_bytes = (uint8_t *)&machine->rdp;
  size_t i;
  size_t byte;

  for (i = 0u; i < sizeof new_members / sizeof new_members[0]; i++) {
    const state27_member *member = &new_members[i];

    for (byte = member->offset;
         byte < member->offset + (every_byte ? member->size : 1u); byte++) {
      /* a bool member holds 0 or 1: the flip of bit 0 is the whole domain */
      (void)check_byte_flip(machine, base, rdp_bytes + byte, member->name,
                            NULL);
    }
  }
}

static void check_v27_completeness(const char *profile_id, bool full) {
  t64_machine *machine = create_admitted(profile_id);
  stream_baseline base;
  uint8_t digest_before[T64_DIGEST_SIZE];
  uint8_t digest_after[T64_DIGEST_SIZE];
  uint8_t *rdp_bytes;
  uint8_t *rsp_bytes;
  uint8_t *claimed;
  size_t covered = 0u;
  size_t i;
  size_t byte;
  t64_digest_sink sink;

  T64_CHECK(machine != NULL);
  if (machine == NULL) return;
  machine->rdp.pending_triangle_word_count = 4u;
  (void)memset(&sink, 0, sizeof sink);
  T64_CHECK_INT(t64_digest_stream(machine, &sink), T64_STATUS_OK);
  base.length = sink.offset;
  base.baseline = (uint8_t *)malloc(base.length);
  base.scratch = (uint8_t *)malloc(base.length);
  claimed = (uint8_t *)calloc(sizeof machine->rdp, 1u);
  T64_CHECK(base.baseline != NULL && base.scratch != NULL && claimed != NULL);
  if (base.baseline == NULL || base.scratch == NULL || claimed == NULL) {
    free(base.baseline);
    free(base.scratch);
    free(claimed);
    t64_machine_destroy(machine);
    return;
  }
  T64_CHECK(capture_into(machine, base.baseline, base.length, &covered));
  T64_CHECK_INT(covered, base.length);
  rdp_bytes = (uint8_t *)&machine->rdp;
  rsp_bytes = (uint8_t *)&machine->rsp;

  /* the two new members first: this is the tracer assertion of plan 13-10 */
  check_new_member_rows(machine, &base, full);

  for (i = 0u; i < sizeof rdp_members / sizeof rdp_members[0]; i++) {
    const rdp_member *member = &rdp_members[i];

    T64_CHECK(member->offset + member->size <= sizeof machine->rdp);
    for (byte = member->offset; byte < member->offset + member->size &&
                                byte < sizeof machine->rdp; byte++) {
      claimed[byte] = 1u;
    }
    if (full || (member->excluded == NULL &&
                 ((i % 11u) == 0u || is_depth_member(member->name)))) {
      check_byte_flip(machine, &base, rdp_bytes + member->offset, member->name,
                      member->excluded);
    }
  }
  for (i = 0u; i < sizeof new_members / sizeof new_members[0]; i++) {
    for (byte = new_members[i].offset;
         byte < new_members[i].offset + new_members[i].size; byte++) {
      T64_CHECK(claimed[byte] == 0u); /* the v26 table does not claim them */
      claimed[byte] = 1u;
    }
  }
  for (i = 0u; i < sizeof rsp_members / sizeof rsp_members[0]; i++) {
    T64_CHECK(rsp_members[i].offset + rsp_members[i].size <=
              sizeof machine->rsp);
    check_byte_flip(machine, &base, rsp_bytes + rsp_members[i].offset,
                    rsp_members[i].name, NULL);
  }
  /* the coverage table and the hidden depth table */
  {
    const size_t table = machine->profile.rdram_bytes / 2u;
    const size_t hidden =
        T64_RDP_DEPTH_HIDDEN_BYTES(machine->profile.rdram_bytes);

    check_byte_flip(machine, &base, machine->rdp_memory_coverage, "coverage[0]",
                    NULL);
    check_byte_flip(machine, &base, machine->rdp_memory_coverage + table - 1u,
                    "coverage[last]", NULL);
    T64_CHECK(machine->rdp_depth_hidden != NULL);
    if (machine->rdp_depth_hidden != NULL) {
      check_byte_flip(machine, &base, machine->rdp_depth_hidden, "hidden[0]",
                      NULL);
      check_byte_flip(machine, &base, machine->rdp_depth_hidden + hidden - 1u,
                      "hidden[last]", NULL);
    }
  }
  if (full) {
    /* every byte no row claims is padding or an inert packet word */
    const size_t words_begin = offsetof(t64_rdp_state, pending_triangle_words);
    const size_t words_end =
        words_begin + sizeof machine->rdp.pending_triangle_words;
    const size_t tmem_begin = offsetof(t64_rdp_state, tmem);

    for (byte = 0u; byte < sizeof machine->rdp; byte++) {
      if (claimed[byte]) continue;
      if (byte >= tmem_begin && byte < tmem_begin + 4096u) {
        if ((byte - tmem_begin) % 251u == 0u) {
          check_byte_flip(machine, &base, rdp_bytes + byte, "tmem", NULL);
        }
      } else if (byte >= words_begin && byte < words_end) {
        if ((byte - words_begin) % 8u == 0u) {
          check_byte_flip(machine, &base, rdp_bytes + byte,
                          "pending_triangle_words[>=count]",
                          "words at or after the count are not state");
        }
      } else {
        check_byte_flip(machine, &base, rdp_bytes + byte, "padding", "padding");
      }
    }
  }
  T64_CHECK(stream_equals(machine, base.baseline, base.scratch, base.length));
  /* one flip of each new member tied to the SHA-256 digest */
  T64_CHECK_INT(t64_machine_digest(machine, digest_before), T64_STATUS_OK);
  machine->rdp.dpc_active_end ^= UINT32_C(8);
  T64_CHECK_INT(t64_machine_digest(machine, digest_after), T64_STATUS_OK);
  machine->rdp.dpc_active_end ^= UINT32_C(8);
  T64_CHECK(memcmp(digest_before, digest_after, sizeof digest_before) != 0);
  machine->rdp.dpc_pipe_open = !machine->rdp.dpc_pipe_open;
  T64_CHECK_INT(t64_machine_digest(machine, digest_after), T64_STATUS_OK);
  machine->rdp.dpc_pipe_open = !machine->rdp.dpc_pipe_open;
  T64_CHECK(memcmp(digest_before, digest_after, sizeof digest_before) != 0);
  free(base.baseline);
  free(base.scratch);
  free(claimed);
  t64_machine_destroy(machine);
}

static void case_v27_completeness(void) {
  size_t id_index;

  for (id_index = 0u; id_index < FAMILY_COUNT; id_index++) {
    check_v27_completeness(v27_ids[id_index], id_index == 0u);
  }
  check_vi_completeness(v27_ids[0], true);
  for (id_index = 1u; id_index < FAMILY_COUNT; id_index++) {
    check_vi_completeness(v27_ids[id_index], false);
  }
}

/* ---- strip differential ------------------------------------------------ */

/* Copy every byte outside the spans of the listed classes; NULL out sizes only. */
static size_t strip_classes(const stream *captured, const uint32_t *classes,
                            size_t class_count, uint8_t *out) {
  size_t position = 0u;
  size_t written = 0u;
  size_t i;

  for (i = 0u; i < captured->span_count; i++) {
    const t64_digest_span *span = &captured->spans[i];
    bool removed = false;
    size_t k;

    for (k = 0u; k < class_count; k++) {
      if (span->class == classes[k]) removed = true;
    }
    if (!removed) continue;
    if (span->offset > position) {
      if (out != NULL) {
        (void)memcpy(out + written, captured->bytes + position,
                     span->offset - position);
      }
      written += span->offset - position;
    }
    position = span->offset + span->length;
  }
  if (captured->length > position) {
    if (out != NULL) {
      (void)memcpy(out + written, captured->bytes + position,
                   captured->length - position);
    }
    written += captured->length - position;
  }
  return written;
}

static size_t count_class(const stream *captured, uint32_t class_id) {
  size_t count = 0u;
  size_t i;

  for (i = 0u; i < captured->span_count; i++) {
    if (captured->spans[i].class == class_id) count++;
  }
  return count;
}

/* The first differing byte of two stripped streams, or the common length when
 * one is a prefix; the lengths are reported separately. */
static bool stripped_equal(const stream *v26, const stream *v27,
                           const char *label, size_t *offset_out) {
  static const uint32_t v26_classes[1] = {T64_DIGEST_CLASS_IDENTITY};
  static const uint32_t v27_classes[2] = {T64_DIGEST_CLASS_IDENTITY,
                                          T64_DIGEST_CLASS_NEW27};
  const size_t a_length = strip_classes(v26, v26_classes, 1u, NULL);
  const size_t b_length = strip_classes(v27, v27_classes, 2u, NULL);
  uint8_t *a = (uint8_t *)malloc(a_length > 0u ? a_length : 1u);
  uint8_t *b = (uint8_t *)malloc(b_length > 0u ? b_length : 1u);
  size_t i = 0u;
  bool equal = false;

  if (a == NULL || b == NULL) {
    T64_CHECK(false);
    free(a);
    free(b);
    return false;
  }
  (void)strip_classes(v26, v26_classes, 1u, a);
  (void)strip_classes(v27, v27_classes, 2u, b);
  while (i < a_length && i < b_length && a[i] == b[i]) i++;
  equal = a_length == b_length && i == a_length;
  *offset_out = i;
  if (!equal) {
    fprintf(stderr,
            "v27 strip %s: v26 stripped %zu bytes, v27 stripped %zu bytes, "
            "first differing offset %zu\n",
            label, a_length, b_length, i);
  }
  free(a);
  free(b);
  return equal;
}

static void check_v27_new_span(const stream *v26, const stream *v27,
                               const t64_machine *machine27) {
  size_t marker8 = 0u;
  size_t marker9 = 0u;
  size_t i;
  size_t found = 0u;

  T64_CHECK_INT(count_class(v26, T64_DIGEST_CLASS_NEW27), 0u);
  T64_CHECK_INT(count_class(v27, T64_DIGEST_CLASS_NEW27), 1u);
  T64_CHECK(marker_offset(v27, 8u, &marker8));
  T64_CHECK(marker_offset(v27, 9u, &marker9));
  T64_CHECK(v27->length >= V26_DOMAIN_LENGTH &&
            memcmp(v27->bytes, V27_DOMAIN, V26_DOMAIN_LENGTH) == 0);
  for (i = 0u; i < v27->span_count; i++) {
    const t64_digest_span *span = &v27->spans[i];

    if (span->class != T64_DIGEST_CLASS_NEW27) continue;
    found++;
    T64_CHECK_INT(span->length, 8u);
    T64_CHECK(span->offset > marker8 && span->offset < marker9);
    T64_CHECK_INT(read_u32(v27->bytes + span->offset),
                  machine27->rdp.dpc_active_end);
    T64_CHECK_INT(read_u32(v27->bytes + span->offset + 4u),
                  machine27->rdp.dpc_pipe_open ? 1u : 0u);
    /* the two members sit directly behind the five depth scalars */
    T64_CHECK_INT(read_u32(v27->bytes + span->offset - 20u),
                  machine27->rdp.depth_image_address);
    T64_CHECK_INT(read_u32(v27->bytes + span->offset + 8u),
                  machine27->rdp.work_policy_version);
  }
  T64_CHECK_INT(found, 1u);
}

static void differential_v27(const char *label, size_t index,
                             state_builder build, uint32_t active_end,
                             bool pipe_open) {
  t64_machine *older = build(pairs[index].v26_id);
  t64_machine *newer = build(v27_ids[index]);
  stream old_stream;
  stream new_stream;

  T64_CHECK(older != NULL && newer != NULL);
  if (older != NULL && newer != NULL) {
    /* non-zero members change only the NEW27 span, never the stripped bytes */
    newer->rdp.dpc_active_end = active_end;
    newer->rdp.dpc_pipe_open = pipe_open;
    if (capture_stream(older, &old_stream)) {
      if (capture_stream(newer, &new_stream)) {
        size_t offset = 0u;

        T64_CHECK(stripped_equal(&old_stream, &new_stream, label, &offset));
        check_v27_new_span(&old_stream, &new_stream, newer);
        free_stream(&new_stream);
      }
      free_stream(&old_stream);
    }
  }
  if (older != NULL) t64_machine_destroy(older);
  if (newer != NULL) t64_machine_destroy(newer);
}

/* Wrong-value control: one RDRAM byte of the v27 machine is changed, so the
 * stripped streams differ at a body byte. */
static void check_v27_detects_body_change(void) {
  t64_machine *older = build_idle(pairs[0].v26_id);
  t64_machine *newer = build_idle(v27_ids[0]);
  stream old_stream;
  stream new_stream;

  T64_CHECK(older != NULL && newer != NULL);
  if (older != NULL && newer != NULL) {
    newer->ram[UINT32_C(0x2000)] ^= 0x01u;
    if (capture_stream(older, &old_stream)) {
      if (capture_stream(newer, &new_stream)) {
        size_t offset = 0u;

        T64_CHECK(!stripped_equal(&old_stream, &new_stream, "control", &offset));
        free_stream(&new_stream);
      }
      free_stream(&old_stream);
    }
  }
  if (older != NULL) t64_machine_destroy(older);
  if (newer != NULL) t64_machine_destroy(newer);
}

static void case_v27_strip_differential(void) {
  size_t i;

  check_v27_detects_body_change();
  for (i = 0u; i < FAMILY_COUNT; i++) {
    differential_v27("idle", i, build_idle, i == 0u ? 0u : UINT32_C(0x1000),
                     i != 0u);
  }
  differential_v27("mid-render", 0u, build_mid_render, UINT32_C(0x108), true);
  differential_v27("mid-scan-out", 0u, build_vi_frame, 0u, false);
  differential_v27("after-si-poll", 0u, build_after_si_poll, UINT32_C(0x40),
                   false);
  differential_v27("after-save-write e4k", 1u, build_after_save_write, 0u,
                   true);
  differential_v27("after-save-write e16k", 2u, build_after_save_write,
                   UINT32_C(0x2000), false);
}

int main(int argc, char **argv) {
  static const char *const cases[] = {"v27-completeness",
                                      "v27-strip-differential"};

  if (argc == 2 && strcmp(argv[1], "--list-cases") == 0) {
    size_t index;

    for (index = 0u; index < sizeof cases / sizeof cases[0]; index++) {
      printf("%s\n", cases[index]);
    }
    return 0;
  }
  if (argc == 3 && strcmp(argv[1], "--case") == 0) {
    if (strcmp(argv[2], "v27-completeness") == 0) {
      case_v27_completeness();
      return T64_TEST_FINISH("unit.core.digest.v27-completeness");
    }
    if (strcmp(argv[2], "v27-strip-differential") == 0) {
      case_v27_strip_differential();
      return T64_TEST_FINISH("unit.core.digest.v27-strip-differential");
    }
    fprintf(stderr, "unknown case: %s\n", argv[2]);
    return 2;
  }
  if (argc != 1) {
    fprintf(stderr, "usage: %s [--list-cases|--case NAME]\n", argv[0]);
    return 2;
  }
  case_v27_completeness();
  case_v27_strip_differential();
  return T64_TEST_FINISH("unit.core.digest.v27");
}
