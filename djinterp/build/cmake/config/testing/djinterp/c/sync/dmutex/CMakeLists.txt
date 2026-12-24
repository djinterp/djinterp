# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/sync/dmutex/CMakeLists.txt
#
#   Test leaf for c/sync/dmutex.h, in DTest's C face: the runner
# in this directory, the section translation units globbed from the tests
# tree, the sources under test, and DTest's C face, which
# djinterp_c_runtime does not carry, so the leaf compiles it. The suite is
# built twice: with the timed locks the system has, and with them turned off,
# which is what a system without them (macOS) compiles.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.06
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/sync")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/dmutex_tests*.c")

set(_sources
    "${CMAKE_CURRENT_SOURCE_DIR}/dmutex_tests_runner.c"
    ${_sections}
    "${DJINTERP_SRC_ROOT}/djinterp/c/sync/dmutex.c"
    "${DJINTERP_SRC_ROOT}/djinterp/c/dtime.c"
    "${DJINTERP_SRC_ROOT}/djinterp/c/string_fn.c"
    "${DJINTERP_SRC_ROOT}/djinterp/c/memory/dmemory.c"
    "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c")

djinterp_add_test_executable(c_dmutex_tests
    SOURCES
        ${_sources}
    INCLUDES
        "${_tests_dir}")

djinterp_add_test_executable(c_dmutex_polled_tests
    SOURCES
        ${_sources}
    DEFINES
        D_INTERNAL_MUTEX_HAS_TIMEOUTS=0
    INCLUDES
        "${_tests_dir}")
