/* Test-only authored noncandidate binding for exercising the Phase 17 host
 * process/report path. Never included by production runner targets. */
#ifndef T64_PHASE17_TEST_BINDING_H
#define T64_PHASE17_TEST_BINDING_H

#include <stdbool.h>

#include "t64_real_run_v1.h"

#define T64_PHASE17_TEST_GUEST_BOUND UINT64_C(64)
#define T64_PHASE17_TEST_INPUT_BYTES UINT64_C(54)
#define T64_PHASE17_TEST_PROFILE_ID "ntsc-cart-4m-openipl3-warm-v1"
#define T64_PHASE17_TEST_FIXTURE_ID "hello-openipl3"
#define T64_PHASE17_TEST_ROM_SHA256 \
  "fa276cc175a4e764b6fd5413193c44b51f38fd8135e33e400032827e02f27c7c"
#define T64_PHASE17_TEST_INPUT_SHA256 \
  "6d5593bc2d95465b44ec7ce7785e5ff7d7d53605de9b039a021bc697d226186d"

bool t64_phase17_test_expected_init(t64_real_run_v1_expected *expected);

#endif
