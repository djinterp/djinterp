# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/test/c/test_pattern/CMakeLists.txt
#
#   Test leaf for patterns (modules/test/c/test_pattern.h):
# c_test_pattern_tests, registered tests of each directive, the regexes and
# variables, the patterns that cannot be read, the options and the check as
# a run records it, linking djinterp_c_test_text.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.27
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/c/pattern")

if ( (TARGET djinterp_c_test_main) AND
     (TARGET djinterp_c_test_text) )
    djinterp_add_test_executable(c_test_pattern_tests
        SOURCES
            "${_tests_dir}/pattern_tests.c"
        LIBRARIES
            djinterp_c_test_main
            djinterp_c_test_text)
endif()
