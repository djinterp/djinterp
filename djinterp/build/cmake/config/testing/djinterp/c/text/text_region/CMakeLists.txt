# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/c/text/text_region/CMakeLists.txt
#
#   Test leaf for c/text/text_region.h, the parts of a text a program keeps
# between two markers, in the C spec form: the runner in this directory, the
# section translation units globbed from the tests tree, the source under
# test, and DTest's C face, which djinterp_c_runtime does not yet carry.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.20
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/text")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/text_region_tests_*.c")

djinterp_add_test_executable(c_text_region_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/text_region_tests_runner.c"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/c/text/text_region.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c"
    INCLUDES
        "${_tests_dir}")
