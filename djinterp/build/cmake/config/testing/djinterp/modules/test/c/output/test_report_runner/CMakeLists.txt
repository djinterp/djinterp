# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/test/c/output/test_report_runner/CMakeLists.txt
#
#   Test leaf for test.output's C runner front end, test_report_runner.h, in
# the C spec form: the runner in this directory and the section translation
# units globbed from the tests tree, over djinterp_c_test_output.
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/c/output")
file(GLOB _sections CONFIGURE_DEPENDS
     "${_tests_dir}/test_report_runner_tests_*.c")

djinterp_add_test_executable(c_test_report_runner_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/test_report_runner_tests_runner.c"
        ${_sections}
    LIBRARIES
        djinterp_c_test_output
        djinterp_c_test
    INCLUDES
        "${_tests_dir}")
