# =============================================================================
# djinterp - root CMakeLists
#
#   The build/test config tree mirrors inc/, src/, and tests/ exactly.  A
# given module's headers, sources, tests, and CMakeLists are all reachable
# at the same relative path under those four roots:
#
#     <root>/inc/djinterp/core/container/array/array.hpp
#     <root>/src/djinterp/core/container/array/...               (if any)
#     <root>/tests/djinterp/core/container/array/array_tests.hpp
#     <root>/build/cmake/config/testing/djinterp/core/container/array/CMakeLists.txt
#
#   The exe lands at the same relative path under bin/:
#     <root>/bin/<arch>-<Config>/testing/djinterp/core/container/array/array_tests.exe
#
#
#   GENERATOR / TOOLSET
#
#   Configure (from project root):
#
#     cmake -G "Visual Studio 17 2022" -A x64 -T ClangCL ^
#           -S build/cmake/config ^
#           -B build/cmake/msvs
#     cmake --build build/cmake/msvs --config Debug
#
#   In cmake-gui:
#     Source:   <root>/build/cmake/config
#     Build:    <root>/build/cmake/msvs
#     Toolset:  ClangCL  (leave blank for default MSVC)
#
#
#   AGGREGATE TARGETS
#
#   Any directory in the testing tree may be turned into an aggregate
# meta-target by giving it a CMakeLists.txt that calls
# djinterp_add_test_subtree(<name>).  The aggregate depends on every test
# exe defined in any descendant directory.  Aggregates compose freely; the
# same leaf may belong to many aggregates at different depths.  See
# djinterp_module.cmake for the full description.
# =============================================================================

cmake_minimum_required(VERSION 3.21)

# the version, from inc/djinterp/c/dversion.h, the one place that states it
# (three levels up is the project root)
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/../../../inc/djinterp/c/dversion.h"
     _djinterp_version_lines
     REGEX "^#define D_VERSION_(MAJOR|MINOR|PATCH) +[0-9]+")
foreach(_line IN LISTS _djinterp_version_lines)
    if(_line MATCHES "^#define D_VERSION_(MAJOR|MINOR|PATCH) +([0-9]+)")
        set(_djinterp_version_${CMAKE_MATCH_1} "${CMAKE_MATCH_2}")
    endif()
endforeach()
if( (NOT DEFINED _djinterp_version_MAJOR) OR
    (NOT DEFINED _djinterp_version_MINOR) OR
    (NOT DEFINED _djinterp_version_PATCH) )
    message(FATAL_ERROR
            "djinterp: inc/djinterp/c/dversion.h states no version")
endif()
set(_djinterp_version
    "${_djinterp_version_MAJOR}.${_djinterp_version_MINOR}")
set(_djinterp_version "${_djinterp_version}.${_djinterp_version_PATCH}")

project(djinterp
        LANGUAGES C CXX
        VERSION   ${_djinterp_version})
message(STATUS "djinterp ${PROJECT_VERSION}")

# c/filesys builds on POSIX where the target is POSIX, on Win32 where it is
# Windows, and otherwise on ISO C alone, where a call that needs the system
# fails with ENOSYS. Its headers choose by env when they are compiled; this
# says the same when the build is configured (decision 4 of the filesystem
# register, ruled 2026.11.04).
if( (NOT WIN32) AND
    ( (NOT UNIX) OR (CMAKE_SYSTEM_NAME STREQUAL "WASI") ) )
    message(STATUS "djinterp: ${CMAKE_SYSTEM_NAME} is neither POSIX nor "
                   "Windows: c/filesys builds on its ISO C backend, where a "
                   "call that needs the system fails with ENOSYS")
endif()


# -----------------------------------------------------------------------------
# 0. resolve the project root and well-known subtrees
# -----------------------------------------------------------------------------
#   This file lives at <root>/build/cmake/config/CMakeLists.txt, so the
# project root is three levels up.  All other roots are derived from it.
get_filename_component(DJINTERP_PROJECT_ROOT
                       "${CMAKE_CURRENT_SOURCE_DIR}/../../.."
                       ABSOLUTE)

set(DJINTERP_PROJECT_ROOT "${DJINTERP_PROJECT_ROOT}"
    CACHE PATH "Absolute path to the djinterp project root" FORCE)

set(DJINTERP_INC_ROOT     "${DJINTERP_PROJECT_ROOT}/inc"   CACHE PATH "" FORCE)
set(DJINTERP_SRC_ROOT     "${DJINTERP_PROJECT_ROOT}/src"   CACHE PATH "" FORCE)
set(DJINTERP_TESTS_ROOT   "${DJINTERP_PROJECT_ROOT}/tests" CACHE PATH "" FORCE)
set(DJINTERP_BIN_ROOT     "${DJINTERP_PROJECT_ROOT}/bin"   CACHE PATH "" FORCE)
set(DJINTERP_CONFIG_ROOT  "${CMAKE_CURRENT_SOURCE_DIR}"    CACHE PATH "" FORCE)


# -----------------------------------------------------------------------------
# 1. wire in the helper module
# -----------------------------------------------------------------------------
#   djinterp_module.cmake lives next to this CMakeLists.  We add the current
# source dir to CMAKE_MODULE_PATH so include(djinterp_module) resolves -
# this also makes the module available to every subdirectory CMakeLists in
# case they need to call its functions explicitly.
list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}")
include(djinterp_module)


# -----------------------------------------------------------------------------
# 2. enable CTest
# -----------------------------------------------------------------------------
#   Each test exe registers itself as a CTest test (via add_test) inside
# djinterp_add_test_executable.  Run them all from the build dir with:
#     ctest --output-on-failure -C Debug
include(CTest)


# -----------------------------------------------------------------------------
# 3. the libraries: one a module, each defined once under build/cmake/djinterp/
# -----------------------------------------------------------------------------
#   djinterp_c_runtime is linked into every test and program; the others are
# linked by the leaves that use them.
#   A 32-bit POSIX system's off_t and time_t are 32 bits wide unless the build
# asks for wider ones, and c/filesys asserts that it has (file_common.h, 6.4.1).
# Asked for the whole tree, since leaves compile those sources too, and so that
# every unit has the two types alike. runtime.cmake asks for whoever links it.
if (UNIX AND NOT APPLE AND CMAKE_SIZEOF_VOID_P EQUAL 4)
    add_compile_definitions(_FILE_OFFSET_BITS=64 _TIME_BITS=64)
endif()
set(DJINTERP_LIBRARY_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/../djinterp")
include("${DJINTERP_LIBRARY_ROOT}/library.cmake")
include("${DJINTERP_LIBRARY_ROOT}/runtime.cmake")
include("${DJINTERP_LIBRARY_ROOT}/filesys.cmake")
include("${DJINTERP_LIBRARY_ROOT}/document.cmake")
include("${DJINTERP_LIBRARY_ROOT}/sync.cmake")
include("${DJINTERP_LIBRARY_ROOT}/crypto.cmake")
include("${DJINTERP_LIBRARY_ROOT}/dynload.cmake")
include("${DJINTERP_LIBRARY_ROOT}/test.cmake")
include("${DJINTERP_LIBRARY_ROOT}/net.cmake")
include("${DJINTERP_LIBRARY_ROOT}/standards.cmake")
include("${DJINTERP_LIBRARY_ROOT}/log_codes.cmake")
# these take what is left of their folders, so they come after the rest
include("${DJINTERP_LIBRARY_ROOT}/core.cmake")
include("${DJINTERP_LIBRARY_ROOT}/parse.cmake")
include("${DJINTERP_LIBRARY_ROOT}/interp.cmake")
include("${DJINTERP_LIBRARY_ROOT}/jit.cmake")
include("${DJINTERP_LIBRARY_ROOT}/render.cmake")
include("${DJINTERP_LIBRARY_ROOT}/chart.cmake")
# desc's describers link desc's units, which the core holds, so after it
include("${DJINTERP_LIBRARY_ROOT}/desc_of.cmake")
# math's expression language, where DJINTERP_MATH_LIBRARY asks for it; its djin
# links the interpreter, so after that
include("${DJINTERP_LIBRARY_ROOT}/math.cmake")

# -----------------------------------------------------------------------------
# 3a. the nested modules: their manifests, and their own libraries
# -----------------------------------------------------------------------------
#   A folder below a module is a module of its own once a manifest under
# build/cmake/djinterp/modules/ declares it (rulings 51 and 52; 85). The
# testing tree's labels and the libraries read them: manifest.cmake says
# how.
include("${DJINTERP_LIBRARY_ROOT}/manifest.cmake")
djinterp_load_modules()

# -----------------------------------------------------------------------------
# 3b. what is installed: once every library is made, and before the testing
# tree, whose install leaf asks
# -----------------------------------------------------------------------------
include("${DJINTERP_LIBRARY_ROOT}/install.cmake")


# -----------------------------------------------------------------------------
# 4. recurse into the testing tree
# -----------------------------------------------------------------------------
#   The testing tree mirrors tests/ exactly: testing/djinterp/<rel>/...
# Each directory either calls djinterp_add_test_executable() (leaf) or
# djinterp_add_test_subtree() (aggregate).  Recursion is handled by the
# subtree helper, so this root only needs to enter the top of the tree.
#   -DBUILD_TESTING=OFF leaves the tree out and builds the libraries alone,
# which is what an install wants.
if(BUILD_TESTING)
    add_subdirectory(testing)
    djinterp_add_module_test_targets()
endif()


# -----------------------------------------------------------------------------
# 5. the benchmarks (off by default)
# -----------------------------------------------------------------------------
#   tests/bench holds timing programs, not tests: they report figures and
# never fail.  -DDJINTERP_BUILD_BENCHMARKS=ON builds them, best with
# -DCMAKE_BUILD_TYPE=RelWithDebInfo, since their figures are meant at -O2
# (Release is -O3 with GCC and Clang).
option(DJINTERP_BUILD_BENCHMARKS "build the benchmarks under tests/bench" OFF)
if(DJINTERP_BUILD_BENCHMARKS)
    add_subdirectory(bench)
endif()
