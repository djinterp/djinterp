#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for c/text/text_writer.h, in the C spec form: the runner in this
# directory, the sections found in the tests tree, the source under test with
# the two it stands on, and DTest's C face, from djinterp_c_test.
#
#
# path:      /build/cmake/config/testing/djinterp/c/text/text_writer/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
#                                                            revised: 2026.12.25
#*******************************************************************************

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/text")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/text_writer_tests_*.c")

djinterp_add_test_executable(c_text_text_writer_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/text_writer_tests_runner.c"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/c/text/float_text.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/text/text_writer.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/sink_common.c"
    LIBRARIES
        djinterp_c_test
    INCLUDES
        "${_tests_dir}")
