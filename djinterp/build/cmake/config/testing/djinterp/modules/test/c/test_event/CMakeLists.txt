# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/test/c/test_event/CMakeLists.txt
#
#   Test leaf for modules/test/c/test_event.h, the observation record, the
# lifecycle alphabet and its dispatch table, in the C spec form: the runner in
# this directory and the section translation units globbed from the tests
# tree. It compiles DTest's C face, test_suite.c and test_event.c, which
# djinterp_c_runtime does not carry.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.24
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/c")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/test_event_tests_*.c")

djinterp_add_test_executable(c_test_event_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/test_event_tests_runner.c"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_event.c"
    INCLUDES
        "${_tests_dir}")
