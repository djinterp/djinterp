/*******************************************************************************
* djinterp [utility]                                     color_tests_linkage.cpp
*
* The color suite, block "linkage", its C++ half: a C++ unit that reaches the
* color API through color.h, at global scope, from C++98. The functions it
* names have C linkage and the C units' names; in C each unit has its own copy
* of each, so the C half, color_tests_linkage.c, checks the colors it makes.
*
*
* requires:  C++98
* path:      /tests/djinterp/c/util/color/color_tests_linkage.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./color_tests.h"  // corresponding header
// djinterp
#include "../../../../../inc/djinterp/c/util/color/color.h"  // d_color_rgb_make


/*
d_tests_color_cpp_rgb_to_hsl
  The conversion through the header as C++ reads it.
*/
struct dj_color_hsl
d_tests_color_cpp_rgb_to_hsl(
    float _r,
    float _g,
    float _b
)
{
    return ::d_color_convert_rgb_to_hsl(::d_color_rgb_make(_r,
                                                           _g,
                                                           _b));
}
