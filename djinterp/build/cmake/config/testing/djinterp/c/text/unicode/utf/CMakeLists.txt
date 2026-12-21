# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/text/unicode/utf/CMakeLists.txt
#
#   Test leaf for c/text/unicode/utf.h, the codec, in the C spec form: the
# runner in this directory, the section translation units globbed from the
# tests tree, the codec and the sinks it writes through, and DTest's C face,
# from djinterp_c_test.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.19
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/text/unicode")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/utf_tests_*.c")

djinterp_add_test_executable(c_text_unicode_utf_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/utf_tests_runner.c"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/c/text/unicode/utf.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/sink_common.c"
    LIBRARIES
        djinterp_c_test
    INCLUDES
        "${_tests_dir}")
