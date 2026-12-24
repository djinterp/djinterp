#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for modules/math/cpp: every face's test, each a program, found
# afresh by each configure. They need libm alone.
#
# path:      /build/cmake/config/testing/djinterp/modules/math/cpp/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.22
#*******************************************************************************

file(GLOB_RECURSE _programs CONFIGURE_DEPENDS
    "${DJINTERP_TESTS_ROOT}/djinterp/modules/math/cpp/t_*_face.cpp"
    "${DJINTERP_TESTS_ROOT}/djinterp/modules/math/cpp/test*.cpp")

# optimized in every build, as the script builds them: they check hundreds of
# millions of values
add_compile_options($<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-O2>)

djinterp_add_test_programs(cpp_math
    SOURCES
        ${_programs})
