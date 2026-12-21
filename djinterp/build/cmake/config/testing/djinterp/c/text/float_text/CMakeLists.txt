# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/text/float_text/CMakeLists.txt
#
#   Test leaf for c/text/float_text.h, in the C spec form: the runner in this
# directory, the section translation units globbed from the tests tree, the
# source under test, and DTest's C face, from djinterp_c_test.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.19
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/text")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/float_text_tests_*.c")

djinterp_add_test_executable(c_text_float_text_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/float_text_tests_runner.c"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/c/text/float_text.c"
    LIBRARIES
        djinterp_c_test
    INCLUDES
        "${_tests_dir}")
