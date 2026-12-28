/*******************************************************************************
* djinterp [utility]                                       color_tests_linkage.c
*
* The color suite, block "linkage": the color API seen from C++, through the
* C++ half, color_tests_linkage.cpp. Its functions keep C linkage there, at
* global scope, so a C++ unit names what a C unit names, and makes the same
* colors.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/color/color_tests_linkage.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "./color_tests.h"  // corresponding header
// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_REQUIRE
#include "../../../../../inc/djinterp/c/util/color/color.h"  // d_color_rgb_make


/*
d_tests_color_linkage_same_value
  The colors a C++ unit makes are a C unit's.
  Tests the following:
  - a make and a conversion called from C++ give what they give from C
*/
bool
d_tests_color_linkage_same_value(void)
{
    const struct dj_color_hsl from_cpp = d_tests_color_cpp_rgb_to_hsl(0.25f,
                                                                      0.5f,
                                                                      1.0f);
    const struct dj_color_hsl from_c   =
        d_color_convert_rgb_to_hsl(d_color_rgb_make(0.25f,
                                                    0.5f,
                                                    1.0f));

    D_TEST_REQUIRE(from_cpp.h == from_c.h);
    D_TEST_REQUIRE(from_cpp.s == from_c.s);
    D_TEST_REQUIRE(from_cpp.l == from_c.l);

    return true;
}
