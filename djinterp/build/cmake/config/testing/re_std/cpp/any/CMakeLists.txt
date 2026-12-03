# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/re_std/cpp/any/CMakeLists.txt
#
#   Test leaf for re_std/cpp/any, in DTest's C face: the runner in this
# directory, the suite's files from the tests tree (its helpers and its nine
# blocks, one a file), and DTest's C face, which djinterp_c_runtime does not
# carry. re_std's any headers are header-only. The target takes re_std's
# name, as re_std's function suite does.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.23
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/re_std/cpp/any")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/test_*.cpp")

djinterp_add_test_executable(re_std_any_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/any_tests_runner.cpp"
        "${_tests_dir}/restd_any_tests.cpp"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c"
    INCLUDES
        "${_tests_dir}")
