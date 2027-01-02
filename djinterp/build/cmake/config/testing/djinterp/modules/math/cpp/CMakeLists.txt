#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for modules/math/cpp: every face's test, each a program, found
# afresh by each configure. The expression language's link what it parses with,
# expression core v2, which djinterp_c_parse holds; the rest need libm alone.
#   Where the build makes djinterp_cpp_math (build/cmake/djinterp/math.cmake),
# the language's tests that can be built with it compiled once, which say so in
# their banners, link that, each compiled in seconds; the others, which are of
# what a program does not call, keep the language in its headers.
#
# path:      /build/cmake/config/testing/djinterp/modules/math/cpp/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.25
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

if (TARGET djinterp_cpp_math)
    set(_compiled "")
    foreach (_program IN LISTS _programs)
        file(STRINGS "${_program}" _says
             REGEX "D_CFG_MATH_EXPR_COMPILED=1" LIMIT_COUNT 1)
        if (_says)
            list(APPEND _compiled "${_program}")
        endif()
    endforeach()
    list(REMOVE_ITEM _programs ${_compiled})
    djinterp_add_test_programs(cpp_math
        SOURCES
            ${_compiled}
        LIBRARIES
            djinterp_cpp_math)

    # the djin's test runs scripts, by the interpreter's C++, which is in no
    # library: the leaf compiles it, as the interpreter's own does
    file(GLOB _interpreter CONFIGURE_DEPENDS
        "${DJINTERP_SRC_ROOT}/djinterp/modules/interp/cpp/*.cpp")
    target_sources(cpp_math_math_djin_face_tests PRIVATE ${_interpreter})
endif()

djinterp_add_test_programs(cpp_math
    SOURCES
        ${_programs}
    LIBRARIES
        djinterp_c_parse)
