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
add_library(t64_libretro_objects OBJECT t64_libretro.c)
set_target_properties(t64_libretro_objects PROPERTIES POSITION_INDEPENDENT_CODE ON)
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

if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
