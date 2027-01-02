# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/dtime/CMakeLists.txt
#
#   Test leaf for dtime.h's suite, in DTest's C face: the runner in this
# directory, the section translation units globbed from the tests tree (the
# spec's and those built call by call), the sources under test, and DTest's
# C face, which djinterp_c_runtime does not yet carry (a request to lane A).
#   It is built twice: as the platform has it, and with D_TIME_HAS_TIMEGM
# pre-defined to 0, so that the portable timegm runs where the platform's own
# would be taken.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.05
# revised:   2026.12.27 (built a second time, over the portable timegm)
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/dtime_tests*.c")

djinterp_add_test_executable(c_dtime_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/dtime_tests_runner.c"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/c/dtime.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/string_fn.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/memory/dmemory.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c"
    INCLUDES
        "${_tests_dir}")

djinterp_add_test_executable(c_dtime_portable_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/dtime_tests_runner.c"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/c/dtime.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/string_fn.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/memory/dmemory.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c"
    DEFINES
        D_TIME_HAS_TIMEGM=0
    INCLUDES
        "${_tests_dir}")
