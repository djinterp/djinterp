# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/re_std/cpp/numeric/CMakeLists.txt
#
#   Test leaf for re_std/cpp/numeric, in DTest's C face: the runner in this
# directory, the suite's block files from the tests tree, and DTest's C face,
# which djinterp_c_runtime does not carry. re_std's numeric headers are
# header-only. The target takes re_std's name, as re_std's any suite does.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.22
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/re_std/cpp/numeric")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/restd_numeric_tests_*.cpp")

djinterp_add_test_executable(re_std_numeric_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/numeric_tests_runner.cpp"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c"
    INCLUDES
        "${_tests_dir}")
