/*******************************************************************************
* djinterp [utility]                                     color_rgba_u8_tests.hpp
*
* The C++ face of an 8-bit color (cpp/util/color/color_rgba_u8.hpp), in DTest's
* C face (modules/test/c/test_suite.h), so that it runs from C++14, that face's
* floor: that it is the C struct, and that what it answers is what the C
* functions do. What those answer is their own suite's to check
* (tests/djinterp/c/util/color/color_tests.h).
*
*
* requires:  C++14 <--> C++26
* path:      /tests/djinterp/cpp/util/color/color_rgba_u8_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  The faces (color_rgba_u8_tests.cpp)
2.  SPEC
    ----
    1.  The provider
         1.  tests_color_rgba_u8_spec
*/

#ifndef DJINTERP_TESTS_CPP_UTIL_COLOR_RGBA_U8_TESTS_HPP
#define DJINTERP_TESTS_CPP_UTIL_COLOR_RGBA_U8_TESTS_HPP 1

// djinterp
#include "../../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    The faces (color_rgba_u8_tests.cpp)
//------------------------------------------------------------------------------
bool
tests_color_rgba_u8_type();

bool
tests_color_rgba_u8_asked();

bool
tests_color_rgba_u8_text();


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
// 2.1.1
/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
inline
const struct dj_test_module_spec*
tests_color_rgba_u8_spec()
{
    // each row a test, what it is, and nothing asked of it
    static const struct dj_test_case_spec FACES[] =
    {
        D_TEST_CASE(tests_color_rgba_u8_type,
                    "the C struct, given where that is asked for"),
        D_TEST_CASE(tests_color_rgba_u8_asked,
                    "what the C functions answer, for another color as "
                    "well as for itself"),
        D_TEST_CASE(tests_color_rgba_u8_text,
                    "a color as text, and back")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "face",
          "the C struct with what can be asked of it",
          FACES,
          D_ARRAY_COUNT(FACES) }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "color_rgba_u8",
        "cpp/util/color: an 8-bit color as a value",
        BLOCKS,
        D_ARRAY_COUNT(BLOCKS)
    };

    return &MODULE;
}

NS_END  // testing
NS_END  // djinterp


#endif  // DJINTERP_TESTS_CPP_UTIL_COLOR_RGBA_U8_TESTS_HPP
