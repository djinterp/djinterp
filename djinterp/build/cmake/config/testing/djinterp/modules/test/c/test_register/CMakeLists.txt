# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/test/c/test_register/CMakeLists.txt
#
#   Test leaf for registered tests, modules/test/c/test_register.h: tests in
# C and C++ files register themselves, in two modules and blocks that gather
# tests from several files.
#   c_test_register_tests has a main of its own, which reads the records
# back, lists them, runs them and runs a part, and checks each against what
# the files say. c_test_register_main_tests is the same tests with the main
# djinterp_c_test_main supplies, run as any program of registered tests is.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.23
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/c/register")

set(_registered
    "${_tests_dir}/register_tests_a.c"
    "${_tests_dir}/register_tests_b.c"
    "${_tests_dir}/register_tests_c.cpp"
    "${_tests_dir}/register_tests_log.c")

djinterp_add_test_executable(c_test_register_tests
    SOURCES
        ${_registered}
        "${_tests_dir}/register_tests_main.c"
    INCLUDES
        "${_tests_dir}")

if (TARGET djinterp_c_test_main)
    djinterp_add_test_executable(c_test_register_main_tests
        SOURCES
            ${_registered}
        INCLUDES
            "${_tests_dir}"
        LIBRARIES
            djinterp_c_test_main)
endif()
