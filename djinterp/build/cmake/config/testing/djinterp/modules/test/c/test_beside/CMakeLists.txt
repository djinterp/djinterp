# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/test/c/test_beside/CMakeLists.txt
#
#   Test leaf for tests beside the code, test_register.h's D_TEST_BESIDE: a
# production source with its tests, which register in this build, which
# defines D_TESTING, and one built with D_CFG_TEST_ENABLED 0, whose tests
# are checked and not built. Its main says the run holds the first two
# only, then runs them.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.23
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/c/beside")

djinterp_add_test_executable(c_test_beside_tests
    SOURCES
        "${_tests_dir}/beside_tests_on.c"
        "${_tests_dir}/beside_tests_off.c"
        "${_tests_dir}/beside_tests_main.c"
    INCLUDES
        "${_tests_dir}")
