#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for the tests of c/functional that are a program each: the core's
# kernels, its laws, the carriers, folds, sequences and interpolation.
#
# path:      /build/cmake/config/testing/djinterp/c/functional/programs/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.22
#*******************************************************************************

file(GLOB _programs CONFIGURE_DEPENDS
    "${DJINTERP_TESTS_ROOT}/djinterp/c/functional/t_*.c"
    "${DJINTERP_TESTS_ROOT}/djinterp/c/functional/test_*.c")

djinterp_add_test_programs(c_functional
    SOURCES
        ${_programs}
    LIBRARIES
        djinterp_c_core)
