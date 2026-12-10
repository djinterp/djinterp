# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/test/c/compress/test_compress/CMakeLists.txt
#
#   Test leaf for DTest's C compression helpers, test.compress's
# c/compress/test_compress.h, in the C spec form: the runner in this
# directory and the section translation units globbed from the tests tree.
# The helpers are header-only; the compress kernel and its sinks are the
# runtime's, and DTest's C face is djinterp_c_test.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.09
# =============================================================================
set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/c/compress")
file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/test_compress_tests_*.c")
djinterp_add_test_executable(c_test_compress_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/test_compress_tests_runner.c"
        ${_sections}
    LIBRARIES
        djinterp_c_test
    INCLUDES
        "${_tests_dir}")
