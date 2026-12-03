# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/test/c/test_common/CMakeLists.txt
#
#   Test leaf for modules/test/c/test_common.h, the DTest vocabulary, in the C
# spec form: the runner in this directory and the section translation units
# globbed from the tests tree. test_common.h is header-only, so the only source
# is DTest's C face, which djinterp_c_runtime does not carry, so the leaf
# compiles it.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.06
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/c")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/test_common_tests_*.c")

djinterp_add_test_executable(c_test_common_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/test_common_tests_runner.c"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c"
    INCLUDES
        "${_tests_dir}")
