#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for the tests of c/container that are a program each: what each
# container does with a size at the limit.
#
# path:      /build/cmake/config/testing/djinterp/c/container/programs/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.22
#*******************************************************************************

djinterp_add_test_programs(c
    SOURCES
        "${DJINTERP_TESTS_ROOT}/unintegrated/c/container/t_container_ckd.c"
        "${DJINTERP_TESTS_ROOT}/unintegrated/c/container/t_container_overflow.c"
    LIBRARIES
        djinterp_c_core)
