# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/util/sink_common/CMakeLists.txt
#
#   Test leaf for c/util/sink_common.h's spans, in the C spec form: the runner
# in this directory, the section translation units globbed from the tests
# tree, the source under test, and DTest's C face, from djinterp_c_test.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.19
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/util")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/sink_common_tests_*.c")

djinterp_add_test_executable(c_util_sink_common_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/sink_common_tests_runner.c"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/sink_common.c"
    LIBRARIES
        djinterp_c_test
    INCLUDES
        "${_tests_dir}")
