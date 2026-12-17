# The separate libretro project (Phase 25, plan 25-01, LCORE-01/LCORE-02).
#
# A sibling of host/ and tests/installed-consumer: it is never add_subdirectory'd
# by the root build, it sees the library only through find_package and the public
# header of the dedicated position-independent install prefix, and it has no
# install rule. The root CMakeLists.txt, core/CMakeLists.txt and scripts/gate.sh
# stay unchanged.
#
# PIC comes only from the separate root configure with
# -DCMAKE_POSITION_INDEPENDENT_CODE=ON. Never put -fPIC in CMAKE_C_FLAGS:
# core/CMakeLists.txt hashes c_flags, so a flag edit changes every pinned build id.
cmake_minimum_required(VERSION 3.25)
project(tendies64_libretro LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

# The repository root, for child CTest registrations that invoke the lane script.
# Under `cmake -S libretro`, CMAKE_SOURCE_DIR is <repo>/libretro, so a script path
# built from it would point at libretro/scripts instead of the repository scripts.
get_filename_component(T64L_REPO_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)

# include(CTest) calls enable_testing() and creates the build-root CTestTestfile.cmake;
# tests/CMakeLists.txt must not call enable_testing() again.
include(CTest)

find_package(tendies64 1.0 CONFIG REQUIRED)

# The object library lets the headless tests reuse the exact module translation units
# (the ABI surface) without dlopen. POSITION_INDEPENDENT_CODE is explicit because the
# module is the only consumer that requires it.
#
# The shared content module is compiled unconditionally. The pump is compiled only
# because the 300-target pump-versus-direct probe recorded pump-reuse PASS
# (25-02-SUMMARY.md); if it had recorded FALLBACK the module would carry the direct
# frame-step loop instead.
set(t64l_module_sources t64_libretro.c t64_libretro_video.c t64_libretro_audio.c
  t64_libretro_input.c t64_libretro_save.c
  "${CMAKE_CURRENT_SOURCE_DIR}/../host/pump/t64h_content.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/../host/pump/t64h_frames.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/../host/pump/t64h_input.c"
  "${CMAKE_CURRENT_SOURCE_DIR}/../host/pump/t64h_pump.c")
add_library(t64_libretro_objects OBJECT ${t64l_module_sources})
set_target_properties(t64_libretro_objects PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(t64_libretro_objects PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}"
  "${CMAKE_CURRENT_SOURCE_DIR}/../host/pump")
target_link_libraries(t64_libretro_objects PRIVATE tendies64::core)

add_library(tendies64_libretro MODULE $<TARGET_OBJECTS:t64_libretro_objects>)
set_target_properties(tendies64_libretro PROPERTIES
  PREFIX "" OUTPUT_NAME "tendies64_libretro")
# Object-library usage requirements do not propagate through $<TARGET_OBJECTS:...>,
# so the module links the core package directly. Without this line the module's
# call to t64_build_identity() is undefined at link time.
target_link_libraries(tendies64_libretro PRIVATE tendies64::core)

# The curated warning list of host/CMakeLists.txt, verbatim, with -Werror.
foreach(t64l_target t64_libretro_objects tendies64_libretro)
  target_compile_options(${t64l_target} PRIVATE
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wstrict-prototypes
    -Wmissing-prototypes -Wundef -Wvla -Wcast-qual -Wformat=2 -Wwrite-strings
    -Werror)
endforeach()

# Only the 25 RETRO_API exports keep default visibility; the module's helpers and
# the compiled host glue are hidden. --gc-sections drops the pump's unused receipt
# writer, so no file API survives in the module's undefined set (Pitfall 9).
target_compile_options(t64_libretro_objects PRIVATE
  -ffunction-sections -fdata-sections -fvisibility=hidden)
if(APPLE)
  target_link_options(tendies64_libretro PRIVATE -Wl,-dead_strip)
else()
  target_link_options(tendies64_libretro PRIVATE
    -Wl,--gc-sections -Wl,--exclude-libs,ALL)
endif()

if(BUILD_TESTING)
  # The ten-cycle lifecycle leak harness. It links the module objects into an
  # executable rather than dlopening the module, so LeakSanitizer sees every
  # allocation. The sanitizer lane configures the whole build with ASan/UBSan;
  # the native build only needs the target to exist.
  add_executable(libretro_leak_harness
    tests/t64_libretro_leak.c
    $<TARGET_OBJECTS:t64_libretro_objects>)
  target_include_directories(libretro_leak_harness PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/../host/pump")
  target_link_libraries(libretro_leak_harness PRIVATE tendies64::core)
  target_compile_options(libretro_leak_harness PRIVATE
    -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wstrict-prototypes
    -Wmissing-prototypes -Wundef -Wvla -Wcast-qual -Wformat=2 -Wwrite-strings
    -Werror)

  add_subdirectory(tests)
endif()
