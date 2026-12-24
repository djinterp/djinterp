#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for the tests of the C root that are a program each: the checked
# arithmetic, at each width.
#
# path:      /build/cmake/config/testing/djinterp/c/programs/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.22
#*******************************************************************************

djinterp_add_test_programs(c
    SOURCES
        "${DJINTERP_TESTS_ROOT}/unintegrated/c/t_dckdint.c"
        "${DJINTERP_TESTS_ROOT}/unintegrated/c/t_dckdint_wide.c")
