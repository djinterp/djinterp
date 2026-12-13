# djinterp/test/test_counter — test leaf (recipe R1). Builds test_counter_tests and registers CTest.
#   runner (this dir) + section TUs (tests/djinterp/test).  Output dir is computed:
#   bin/<arch>-<Config>/testing/djinterp/test/test_counter/.
set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/cpp/util/counter")

file(GLOB _sources CONFIGURE_DEPENDS "${_tests_dir}/test_counter_tests_*.cpp")
list(FILTER _sources EXCLUDE REGEX "_tests_(runner|main)\.cpp$")

djinterp_add_test_executable(test_counter_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/test_counter_tests_runner.cpp"
        ${_sources}
    INCLUDES
        "${DJINTERP_INC_ROOT}/djinterp/modules/test/cpp"
        "${DJINTERP_INC_ROOT}/djinterp/modules/test/cpp/output"
        "${_tests_dir}")
