# Phase 22 plan 22-04: the local-only retail probe. It reads an image from
# standard input only, never a path, and prints one sanitized JSON line. Picked
# up by the tools glob in the root CMakeLists.txt, so the root file is not
# edited.
set(T64_RETAIL_PROBE_DEFS _POSIX_C_SOURCE=200809L)
if(APPLE)
  # _POSIX_C_SOURCE alone hides posix_memalign's Darwin declaration.
  list(APPEND T64_RETAIL_PROBE_DEFS _DARWIN_C_SOURCE)
endif()

add_executable(t64-retail-probe t64_retail_probe.c t64_retail_probe_common.c)
target_compile_definitions(t64-retail-probe PRIVATE ${T64_RETAIL_PROBE_DEFS})
target_include_directories(t64-retail-probe PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_SOURCE_DIR}/core
  ${CMAKE_SOURCE_DIR}/core/include
  ${CMAKE_SOURCE_DIR}/tools/common)
target_link_libraries(t64-retail-probe PRIVATE t64_core)
t64_target_warnings(t64-retail-probe)
add_dependencies(t64-retail-probe t64-retail-fixture)

add_test(NAME harness.retail.probe
  COMMAND python3 -B ${CMAKE_SOURCE_DIR}/scripts/tests/test_retail_probe.py
    --probe $<TARGET_FILE:t64-retail-probe>
    --rom ${CMAKE_SOURCE_DIR}/build/fixtures/retail-synthetic.z64
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
set_tests_properties(harness.retail.probe PROPERTIES
  LABELS "runner;phase22"
  TIMEOUT 60
  ENVIRONMENT "PYTHONDONTWRITEBYTECODE=1")

# The local wrapper's privacy, ignore and permission contract: unset T64_RETAIL_ROM
# is a usage error, the refused fixture writes a slash-free invalid_rom receipt
# with no permission bits for group or other, and git ignores it.
add_test(NAME harness.retail.check
  COMMAND python3 -B ${CMAKE_SOURCE_DIR}/scripts/tests/test_retail_check.py
    --script ${CMAKE_SOURCE_DIR}/scripts/check-retail-boot.sh
    --rom ${CMAKE_SOURCE_DIR}/build/fixtures/retail-synthetic.z64
    --root ${CMAKE_SOURCE_DIR})
set_tests_properties(harness.retail.check PROPERTIES
  LABELS "runner;phase22;planning"
  TIMEOUT 60
  RESOURCE_LOCK retail_receipt
  ENVIRONMENT "PYTHONDONTWRITEBYTECODE=1")

# Phase 23 plan 23-01: the milestone wrapper's privacy, permission and verdict
# contract. The admitted authored fixture stalls short of the header boot
# address, so a probe exit 0 still prints FAIL; a packaged fake probe isolates
# the parsed-success PASS path.
add_test(NAME harness.retail.milestone-check
  COMMAND python3 -B ${CMAKE_SOURCE_DIR}/scripts/tests/test_retail_milestone.py
    --script ${CMAKE_SOURCE_DIR}/scripts/check-retail-milestone.sh
    --rom ${CMAKE_SOURCE_DIR}/build/fixtures/retail-milestone.z64
    --root ${CMAKE_SOURCE_DIR})
set_tests_properties(harness.retail.milestone-check PROPERTIES
  LABELS "runner;phase23;planning"
  TIMEOUT 60
  RESOURCE_LOCK retail_receipt
  ENVIRONMENT "PYTHONDONTWRITEBYTECODE=1")

# Phase 23 plan 23-07: the bounded title run on the committed authored title
# fixture, admitted under the fixture's own pinned openIPL3 profile. Automated
# infrastructure evidence over authored content; the owner's visual title
# confirmation is the display-owning plan's gate.
add_dependencies(t64-retail-probe t64-phase12-title-fixture)
add_test(NAME harness.retail.title-mode
  COMMAND python3 -B ${CMAKE_SOURCE_DIR}/scripts/tests/test_retail_title_mode.py
    --probe $<TARGET_FILE:t64-retail-probe>
    --rom ${CMAKE_SOURCE_DIR}/build/fixtures/phase12-title-s32k.z64
  WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})
set_tests_properties(harness.retail.title-mode PROPERTIES
  LABELS "runner;phase23"
  TIMEOUT 120
  ENVIRONMENT "PYTHONDONTWRITEBYTECODE=1")

# The shared decode, exit classification and compact JSON formatter are proven
# over synthetic trace records: no production-table image and no test hook.
add_executable(test_retail_probe_format
  test_retail_probe_format.c t64_retail_probe_common.c)
target_include_directories(test_retail_probe_format PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_SOURCE_DIR}/core
  ${CMAKE_SOURCE_DIR}/core/include
  ${CMAKE_SOURCE_DIR}/tests)
target_link_libraries(test_retail_probe_format PRIVATE t64_core)
t64_target_warnings(test_retail_probe_format)

add_test(NAME unit.tool.retail-probe-format COMMAND test_retail_probe_format)
set_tests_properties(unit.tool.retail-probe-format PROPERTIES
  LABELS "unit;phase22")
