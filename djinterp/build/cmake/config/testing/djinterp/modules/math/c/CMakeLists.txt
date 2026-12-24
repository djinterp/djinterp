#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for modules/math/c: every harness, each a program, found afresh by
# each configure. They need libm alone.
#
# path:      /build/cmake/config/testing/djinterp/modules/math/c/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.22
#*******************************************************************************

file(GLOB_RECURSE _programs CONFIGURE_DEPENDS
    "${DJINTERP_TESTS_ROOT}/djinterp/modules/math/c/t_*.c")

# optimized in every build, as the script builds them: they check hundreds of
# millions of values
add_compile_options($<$<NOT:$<C_COMPILER_ID:MSVC>>:-O2>)

djinterp_add_test_programs(c_math
    SOURCES
        ${_programs})
