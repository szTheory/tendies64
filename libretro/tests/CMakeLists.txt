# The headless test suite of the separate libretro project (Phase 25, plan 25-01).
#
# The top-level include(CTest) already called enable_testing(), so this file does
# not. Names are dotted (libretro.*) and stay outside the root CTest inventory:
# scripts/check-test-inventory.sh pins the root set and this separate project is
# run with `ctest --test-dir build/libretro-module`.
#
# The test executable links the module's object library (so it calls the exact
# ABI translation units) and the host's independent SHA-256 helper under
# host/tests/ for the later header-body digest case.
add_executable(t64_libretro_tests
  t64_libretro_test.c
  "${T64L_REPO_ROOT}/host/tests/t64h_sha256.c"
  $<TARGET_OBJECTS:t64_libretro_objects>)
target_include_directories(t64_libretro_tests PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/.."
  "${T64L_REPO_ROOT}/host/pump"
  "${T64L_REPO_ROOT}/host/tests")
target_link_libraries(t64_libretro_tests PRIVATE tendies64::core)
target_compile_options(t64_libretro_tests PRIVATE
  -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wstrict-prototypes
  -Wmissing-prototypes -Wundef -Wvla -Wcast-qual -Wformat=2 -Wwrite-strings
  -Werror)

add_test(NAME libretro.abi.version COMMAND t64_libretro_tests --case abi.version)
set_tests_properties(libretro.abi.version PROPERTIES
  LABELS "libretro;phase25"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 60
  COST 0.10)

foreach(t64l_abi_case system-info av-info unsupported env)
  add_test(NAME libretro.abi.${t64l_abi_case}
    COMMAND t64_libretro_tests --case abi.${t64l_abi_case})
  set_tests_properties(libretro.abi.${t64l_abi_case} PROPERTIES
    LABELS "libretro;phase25"
    WORKING_DIRECTORY "${T64L_REPO_ROOT}"
    TIMEOUT 60
    COST 0.20)
endforeach()

add_test(NAME libretro.header.provenance COMMAND t64_libretro_tests --case header.provenance)
set_tests_properties(libretro.header.provenance PROPERTIES
  LABELS "libretro;phase25"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 60
  COST 0.10)

add_test(NAME libretro.info.fields COMMAND t64_libretro_tests --case info.fields)
set_tests_properties(libretro.info.fields PROPERTIES
  LABELS "libretro;phase25"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 60
  COST 0.10)

add_test(NAME libretro.load.run COMMAND t64_libretro_tests --case load.run)
set_tests_properties(libretro.load.run PROPERTIES
  LABELS "libretro;phase25"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 60
  COST 0.10)

# Reload after unload and the two-level teardown.
add_test(NAME libretro.lifecycle.reload
  COMMAND t64_libretro_tests --case lifecycle.reload)
set_tests_properties(libretro.lifecycle.reload PROPERTIES
  LABELS "libretro;phase25"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 60
  COST 0.10)

# Every entry point before init and after deinit is a safe no-op.
add_test(NAME libretro.lifecycle.safe
  COMMAND t64_libretro_tests --case lifecycle.safe)
set_tests_properties(libretro.lifecycle.safe PROPERTIES
  LABELS "libretro;phase25"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 60
  COST 0.10)

# A failed load leaves no machine and a valid load after a failure works; the
# demo-to-retail retry runs exactly once and keeps the existing refusal label.
add_test(NAME libretro.lifecycle.failed-load
  COMMAND t64_libretro_tests --case lifecycle.failed-load)
set_tests_properties(libretro.lifecycle.failed-load PROPERTIES
  LABELS "libretro;phase25"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 120
  COST 0.20)

add_test(NAME libretro.content.admission
  COMMAND t64_libretro_tests --case content.admission)
set_tests_properties(libretro.content.admission PROPERTIES
  LABELS "libretro;phase25"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 120
  COST 0.30)

# The cumulative rational target and the one-frame-per-run sequence.
add_test(NAME libretro.frame.target
  COMMAND t64_libretro_tests --case frame.target)
set_tests_properties(libretro.frame.target PROPERTIES
  LABELS "libretro;phase25"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 60
  COST 0.10)

add_test(NAME libretro.frame.advance
  COMMAND t64_libretro_tests --case frame.advance)
set_tests_properties(libretro.frame.advance PROPERTIES
  LABELS "libretro;phase25"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 120
  COST 0.30)

# The authored XRGB8888 words, tight pitch, per-packet geometry and refusals.
add_test(NAME libretro.video.swizzle
  COMMAND t64_libretro_tests --case video.swizzle)
set_tests_properties(libretro.video.swizzle PROPERTIES
  LABELS "libretro;phase25"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 60
  COST 0.20)

# The dupe decision, the drop count and the one-callback-per-run sequence.
add_test(NAME libretro.video.dupe
  COMMAND t64_libretro_tests --case video.dupe)
set_tests_properties(libretro.video.dupe PROPERTIES
  LABELS "libretro;phase25"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 120
  COST 0.40)

# Two fresh 300-run passes: stop reason, tick, raw packet sequence and digest.
# The pass cost is the guest emulation of 600 fields, so the timeout is literal
# and generous but never widened after a failed run.
add_test(NAME libretro.video.determinism
  COMMAND t64_libretro_tests --case video.determinism)
set_tests_properties(libretro.video.determinism PROPERTIES
  LABELS "libretro;phase25"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 2400
  COST 700.0)

# The compare case reads the committed fixture through the lane script, so the
# authored colours and geometry live in fixtures/title/title.expected.json, not
# hardcoded in tracked C.
add_test(NAME libretro.video.compare
  COMMAND sh "${T64L_REPO_ROOT}/scripts/check-libretro.sh" run video-sdl-compare)
set_tests_properties(libretro.video.compare PROPERTIES
  LABELS "libretro;phase25"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 300
  COST 5.0)

# The ten-cycle LeakSanitizer proof is a wave-boundary cost of minutes inside a
# linux/amd64 container, not a focused check. It stays out of scripts/gate.sh.
add_test(NAME libretro.lifecycle.lsan
  COMMAND sh "${T64L_REPO_ROOT}/scripts/check-libretro.sh" run lifecycle-lsan)
set_tests_properties(libretro.lifecycle.lsan PROPERTIES
  LABELS "libretro;phase25"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 900
  COST 120.0)

add_test(NAME libretro.load.path
  COMMAND sh "${T64L_REPO_ROOT}/scripts/check-libretro.sh" run load-path)
set_tests_properties(libretro.load.path PROPERTIES
  LABELS "libretro;phase25"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 60
  COST 0.20)

# The pcm.S two-packet staging: byte-exact swapped pairs, metadata and framing.
add_test(NAME libretro.audio.convert
  COMMAND t64_libretro_tests --case audio.convert)
set_tests_properties(libretro.audio.convert PROPERTIES
  LABELS "libretro;phase26"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 60
  COST 0.10)

# The identity fast path, the carried-phase resample and the overflow/refusal set.
add_test(NAME libretro.audio.framing
  COMMAND t64_libretro_tests --case audio.framing)
set_tests_properties(libretro.audio.framing PROPERTIES
  LABELS "libretro;phase26"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 60
  COST 0.20)

# The cumulative target, the 735/736 per-run delta and the bounded 300-run total.
# 300 fields of guest emulation: literal, generous timeout, never widened after a
# failed run (compare libretro.video.determinism at COST 700 for 600 fields).
add_test(NAME libretro.audio.pacing
  COMMAND t64_libretro_tests --case audio.pacing)
set_tests_properties(libretro.audio.pacing PROPERTIES
  LABELS "libretro;phase26"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 2400
  COST 350.0)

# The pure RetroPad-to-raw table, the analog pass-through and the mapped IDs.
add_test(NAME libretro.input.table
  COMMAND t64_libretro_tests --case input.table)
set_tests_properties(libretro.input.table PROPERTIES
  LABELS "libretro;phase26"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 60
  COST 0.10)

# The change-only pump hook: one event per change, QUEUE_FULL retry and an
# all-zero read that enqueues nothing.
add_test(NAME libretro.input.queue
  COMMAND t64_libretro_tests --case input.queue)
set_tests_properties(libretro.input.queue PROPERTIES
  LABELS "libretro;phase26"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 60
  COST 0.30)

# The save shadow: the SAVE_RAM surface, the blank fill, the run-0 import and
# the every-run export ordering.
add_test(NAME libretro.save.shadow
  COMMAND t64_libretro_tests --case save.shadow)
set_tests_properties(libretro.save.shadow PROPERTIES
  LABELS "libretro;phase26"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 120
  COST 0.30)

# The retail 512-byte EEPROM exposure and the hidden -e4k guest-write proof.
add_test(NAME libretro.save.retail-descriptor
  COMMAND t64_libretro_tests --case save.retail-descriptor)
set_tests_properties(libretro.save.retail-descriptor PROPERTIES
  LABELS "libretro;phase26"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 120
  COST 0.20)

# The pre-seed, guest-write and two-cycle .srm round-trip. In-process here; the
# real two-process relaunch is plan 26-05's lane contract.
add_test(NAME libretro.save.roundtrip
  COMMAND t64_libretro_tests --case save.roundtrip)
set_tests_properties(libretro.save.roundtrip PROPERTIES
  LABELS "libretro;phase26"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 300
  COST 5.0)

# ---- Guest identity, headless and in-process (Phase 27, plan 27-01) --------
#
# The same fixture, admission profile, target(n) script, stop bound and capture
# tick through the SDL pump and the libretro fake frontend in one executable
# built from the same PIC core objects. 120 fields of guest emulation on both
# paths plus the ordered comparison; the timeout is literal and generous and is
# never widened after a failed run (compare libretro.video.determinism).
add_test(NAME libretro.compare.identity
  COMMAND t64_libretro_tests --case compare.identity)
set_tests_properties(libretro.compare.identity PROPERTIES
  LABELS "libretro;phase27"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 2400
  COST 700.0)

# The controlled-divergence proof: the same two paths with one hidden test
# perturbation (terminal after run 10) must be named, never passed, and the
# unperturbed comparison must still agree.
add_test(NAME libretro.compare.divergence
  COMMAND t64_libretro_tests --case compare.divergence)
set_tests_properties(libretro.compare.divergence PROPERTIES
  LABELS "libretro;phase27"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 2400
  COST 700.0)

# The three-arm in-process measurement (Phase 27, plan 27-02): the SDL pump with
# recording sinks, the libretro module behind the fake frontend with raw
# observers, and the libretro module with null raw observers (the guest-only
# floor). 360 fields of guest emulation; the timeout is literal and generous and
# is never widened after a failed run (compare libretro.video.determinism).
add_test(NAME libretro.perf.arms
  COMMAND t64_libretro_tests --case perf.arms)
set_tests_properties(libretro.perf.arms PROPERTIES
  LABELS "libretro;phase27"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 2400
  COST 700.0)

# The real-host three-arm report (Phase 27, plan 27-02): both real hosts in one
# linux/amd64 container, three repeats each, medians and the confound record.
# The `perf` label keeps it out of the default focused suite
# (`ctest -LE 'lane|perf'`); it is never a step of scripts/gate.sh or hosted CI.
add_test(NAME libretro.perf.report
  COMMAND sh "${T64L_REPO_ROOT}/scripts/check-libretro.sh" run perf-report)
set_tests_properties(libretro.perf.report PROPERTIES
  LABELS "libretro;phase27;perf"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  RUN_SERIAL TRUE
  TIMEOUT 3600
  COST 300.0)

# ---- The Deck handoff (Phase 27, plan 27-04, LDECK-01) ----------------------
#
# Both cases are local-only: the full n64 override transform with xmllint and
# python3 -I, and the install-doc plus owner-attested receipt validation. No
# container, no network, no lane label, and never a step of scripts/gate.sh or
# hosted CI. The physical Deck run stays the owner's stop.
add_test(NAME libretro.deck.handoff
  COMMAND sh "${T64L_REPO_ROOT}/scripts/check-libretro.sh" run deck-handoff)
set_tests_properties(libretro.deck.handoff PROPERTIES
  LABELS "libretro;phase27"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 60
  COST 0.20)

add_test(NAME libretro.deck.receipt
  COMMAND sh "${T64L_REPO_ROOT}/scripts/check-libretro.sh" run deck-receipt)
set_tests_properties(libretro.deck.receipt PROPERTIES
  LABELS "libretro;phase27"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 60
  COST 0.10)

# The Linux ELF audit is a wave-boundary cost of minutes, not a focused check.
add_test(NAME libretro.exports
  COMMAND sh "${T64L_REPO_ROOT}/scripts/check-libretro.sh" run exports)
set_tests_properties(libretro.exports PROPERTIES
  LABELS "libretro;phase25"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  TIMEOUT 600
  COST 60.0)

# ---- The isolated RetroArch lane (Phase 26, plan 26-05, LRAL-01) -----------
#
# These cases run the pinned frontend inside a linux/amd64 container against the
# Linux ELF module, download the artifact (bootstrap), write ignored evidence and
# delete the tree (reverse). The `lane` label keeps them out of the default full
# suite (`ctest -LE lane`); they are never a step of scripts/gate.sh or hosted
# CI. RUN_SERIAL and the DEPENDS chain keep the stateful cases ordered so a full
# suite cannot delete the tree before the proof.
add_test(NAME libretro.lane.bootstrap
  COMMAND sh "${T64L_REPO_ROOT}/scripts/check-libretro.sh" run lane-bootstrap)
set_tests_properties(libretro.lane.bootstrap PROPERTIES
  LABELS "libretro;phase26;lane"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  RUN_SERIAL TRUE
  TIMEOUT 3600
  COST 120.0)

add_test(NAME libretro.lane.contract
  COMMAND sh "${T64L_REPO_ROOT}/scripts/check-libretro.sh" run lane-contract)
set_tests_properties(libretro.lane.contract PROPERTIES
  LABELS "libretro;phase26;lane"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  RUN_SERIAL TRUE
  DEPENDS "libretro.lane.bootstrap"
  TIMEOUT 900
  COST 60.0)

add_test(NAME libretro.lane.video
  COMMAND sh "${T64L_REPO_ROOT}/scripts/check-libretro.sh" run lane-video)
set_tests_properties(libretro.lane.video PROPERTIES
  LABELS "libretro;phase26;lane"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  RUN_SERIAL TRUE
  DEPENDS "libretro.lane.contract"
  TIMEOUT 600
  COST 60.0)

add_test(NAME libretro.lane.isolation
  COMMAND sh "${T64L_REPO_ROOT}/scripts/check-libretro.sh" run lane-isolation)
set_tests_properties(libretro.lane.isolation PROPERTIES
  LABELS "libretro;phase26;lane"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  RUN_SERIAL TRUE
  DEPENDS "libretro.lane.contract"
  TIMEOUT 600
  COST 60.0)

add_test(NAME libretro.lane.receipt
  COMMAND sh "${T64L_REPO_ROOT}/scripts/check-libretro.sh" run lane-receipt)
set_tests_properties(libretro.lane.receipt PROPERTIES
  LABELS "libretro;phase26;lane"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  RUN_SERIAL TRUE
  DEPENDS "libretro.lane.video;libretro.lane.isolation"
  TIMEOUT 120
  COST 5.0)

add_test(NAME libretro.lane.reverse
  COMMAND sh "${T64L_REPO_ROOT}/scripts/check-libretro.sh" run lane-reverse)
set_tests_properties(libretro.lane.reverse PROPERTIES
  LABELS "libretro;phase26;lane"
  WORKING_DIRECTORY "${T64L_REPO_ROOT}"
  RUN_SERIAL TRUE
  DEPENDS "libretro.lane.receipt"
  TIMEOUT 120
  COST 1.0)
