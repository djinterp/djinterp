/*******************************************************************************
* djinterp [utility]                                     color_tests_linkage.cpp
*
* The color suite, block "linkage", its C++ half: a C++ unit that reaches the
* color API through color.h, at global scope, from C++98. With C linkage the
* functions it names are the ones the C units name, so the address it takes
* is the C unit's and the colors it makes are the C library's; the C half,
* color_tests_linkage.c, checks both.
*
*
* requires:  C++98
* path:      /tests/djinterp/c/util/color/color_tests_linkage.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./color_tests.h"  // corresponding header
// djinterp
#include "../../../../../inc/djinterp/c/util/color/color.h"  // d_color_rgb_make


bool
d_tests_color_cpp_same_rgb_make(
    struct dj_color_rgb (*_c_make)(float,
                                   float,
                                   float)
)
{
    return (_c_make == &::d_color_rgb_make);
}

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
