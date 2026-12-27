#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for c/text/numeric/number_text.h, in the C spec form: the runner in
# this directory, the sections found in the tests tree, the source under test
# with the one it stands on, and DTest's C face, from djinterp_c_test.
#
#
# path:      /build/cmake/config/testing/djinterp/c/text/numeric/number_text/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
#                                                            revised: 2026.12.25
#*******************************************************************************

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/text/numeric")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/number_text_tests_*.c")

djinterp_add_test_executable(c_text_numeric_number_text_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/number_text_tests_runner.c"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/c/text/float_text.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/text/numeric/number_text.c"
    LIBRARIES
        djinterp_c_test
    INCLUDES
        "${_tests_dir}")
