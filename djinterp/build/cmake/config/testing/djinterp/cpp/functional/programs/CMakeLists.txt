#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for the tests of cpp/functional that are a program each: C++'s
# algebra, folds and quantifiers against C's, value for value, and the faces'
# laws.
#
# path:      /build/cmake/config/testing/djinterp/cpp/functional/programs/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.22
#*******************************************************************************

file(GLOB _programs CONFIGURE_DEPENDS
    "${DJINTERP_TESTS_ROOT}/djinterp/cpp/functional/test_*.cpp")

djinterp_add_test_programs(cpp_functional
    SOURCES
        ${_programs}
    LIBRARIES
        djinterp_c_core)
