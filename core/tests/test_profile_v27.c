/*
 * Predicate matrix of the descriptor 14 tuple (Phase 13, plan 13-08, CORE-07).
 *
 * v27-predicates: synthetic machine structs carry a (descriptor, machine model,
 * state serialization) tuple; no registered id is needed because the predicates
 * read only machine->profile. The expected values are literals written below
 * from the tuple rule of the plan: each version predicate matches exactly one
 * tuple and nothing else, t64_has_si_profile is the union of the three SI
 * tuples (12/20/25, 13/21/26, 14/22/27), and the two capability predicates
 * (RSP resume policy, RSP DMA beat policy) match only the exact 14/22/27
 * tuple. A neighbour that differs in one word of the tuple matches nothing
 * new. The capability predicates have no call site and no registered id yet.
 *
 * Expected values are literals written here, never read back from the
 * production predicates.
 */
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "t64_internal.h"
#include "t64_test.h"

typedef struct {
  const char *name;
  uint32_t descriptor;
  uint32_t model;
  uint32_t state;
  bool si_v25;
  bool si_v26;
  bool si_v27;
  bool si_profile;
  bool resume_policy;
  bool dma_beat_policy;
} tuple_row;

static const tuple_row rows[] = {
    /* name           desc model state  v25    v26    v27    si     resume dma */
    {"v25 tuple",     12u, 20u, 25u, true,  false, false, true,  false, false},
    {"v26 tuple",     13u, 21u, 26u, false, true,  false, true,  false, false},
    {"v27 tuple",     14u, 22u, 27u, false, false, true,  true,  true,  true},
    {"state 26",      14u, 22u, 26u, false, false, false, false, false, false},
    {"model 21",      14u, 21u, 27u, false, false, false, false, false, false},
    {"descriptor 13", 13u, 22u, 27u, false, false, false, false, false, false},
    {"state 28",      14u, 22u, 28u, false, false, false, false, false, false},
    {"descriptor 15", 15u, 22u, 27u, false, false, false, false, false, false},
    {"v25 state 26",  12u, 20u, 26u, false, false, false, false, false, false},
    {"v26 model 20",  13u, 20u, 26u, false, false, false, false, false, false},
    {"all zero",      0u,  0u,  0u,  false, false, false, false, false, false},
};

static void case_v27_predicates(void) {
  t64_machine *machine = (t64_machine *)calloc(1u, sizeof *machine);
  size_t index;

  T64_CHECK(machine != NULL);
  if (machine == NULL) {
    return;
  }
  for (index = 0u; index < sizeof rows / sizeof rows[0]; index++) {
    const tuple_row *row = &rows[index];

    machine->profile.descriptor_version = row->descriptor;
    machine->profile.machine_model_version = row->model;
    machine->profile.state_serialization_version = row->state;
    fprintf(stderr, "tuple %s (%u,%u,%u)\n", row->name,
            (unsigned)row->descriptor, (unsigned)row->model,
            (unsigned)row->state);
    T64_CHECK_INT(t64_has_si_v25_profile(machine), row->si_v25);
    T64_CHECK_INT(t64_has_si_v26_profile(machine), row->si_v26);
    T64_CHECK_INT(t64_has_si_v27_profile(machine), row->si_v27);
    T64_CHECK_INT(t64_has_si_profile(machine), row->si_profile);
    T64_CHECK_INT(t64_has_rsp_resume_policy(machine), row->resume_policy);
    T64_CHECK_INT(t64_has_rsp_dma_beat_policy(machine), row->dma_beat_policy);
  }
  /* NULL machine: every predicate is false. */
  T64_CHECK_INT(t64_has_si_v25_profile(NULL), 0);
  T64_CHECK_INT(t64_has_si_v26_profile(NULL), 0);
  T64_CHECK_INT(t64_has_si_v27_profile(NULL), 0);
  T64_CHECK_INT(t64_has_si_profile(NULL), 0);
  T64_CHECK_INT(t64_has_rsp_resume_policy(NULL), 0);
  T64_CHECK_INT(t64_has_rsp_dma_beat_policy(NULL), 0);
  free(machine);
}

int main(int argc, char **argv) {
  if (argc == 2 && strcmp(argv[1], "--list-cases") == 0) {
    printf("v27-predicates\n");
    return 0;
  }
  if (argc == 3 && strcmp(argv[1], "--case") == 0) {
    if (strcmp(argv[2], "v27-predicates") == 0) {
      case_v27_predicates();
      return T64_TEST_FINISH("unit.core.profile.v27-predicates");
    }
    fprintf(stderr, "unknown case: %s\n", argv[2]);
    return 2;
  }
  if (argc != 1) {
    fprintf(stderr, "usage: %s [--list-cases|--case NAME]\n", argv[0]);
    return 2;
  }
  case_v27_predicates();
  return T64_TEST_FINISH("unit.core.profile.v27");
}
