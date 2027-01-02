#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for modules/math/cpp: every face's test, each a program, found
# afresh by each configure. The expression language's link what it parses with,
# expression core v2, which djinterp_c_parse holds; the rest need libm alone.
#
# path:      /build/cmake/config/testing/djinterp/modules/math/cpp/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.24
#*******************************************************************************

file(GLOB_RECURSE _programs CONFIGURE_DEPENDS
    "${DJINTERP_TESTS_ROOT}/djinterp/modules/math/cpp/t_*_face.cpp"
    "${DJINTERP_TESTS_ROOT}/djinterp/modules/math/cpp/test*.cpp")

# optimized in every build, as the script builds them: they check hundreds of
# millions of values
add_compile_options($<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-O2>)

#   cl's objects hold 65,279 sections unless told otherwise, and it gives each
# function one or more: the expression language's tests, unoptimized, come near.
# And its programs have 1 MB of stack, where Linux gives 8: a third derivative
# in the calculus test is an expression of 200 KB, which each function hands on
# by value.
if(MSVC)
    add_compile_options(/bigobj)
    add_link_options(/STACK:8388608)
endif()

djinterp_add_test_programs(cpp_math
    SOURCES
        ${_programs}
    LIBRARIES
        djinterp_c_parse)
