/*******************************************************************************
* djinterp [utility]                                                 color_hsv.h
*
* HSV shared kernel for the djinterp color module.
*   Defines the HSV POD and its construction, validation, and clamping.
* Conversions to and from other models live in color_convert.h.
*
* HOW TO USE
* ----------
*   Make a color with d_color_hsv_make, check it with d_color_hsv_is_valid, and
* hold it in range with d_color_hsv_clamp; convert it with color_convert.h.
* Every function takes and returns colors by value.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. Every function takes its
* color and its operands by value and returns the result.
*
* CONFIGURATION
* -------------
*   D_COLOR_HEADER_ONLY: defined, every function is static inline in each unit
* that includes the module and the color_*.c files are not needed; undefined
* (the default), the functions are inline and each .c emits the one external
* definition C linking needs.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/color/color_hsv.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
*/

#ifndef DJINTERP_C_UTIL_COLOR_HSV_H
#define DJINTERP_C_UTIL_COLOR_HSV_H 1

// the floor, for now: its C++ face is empty below C++11, rather than an
// error (README rule 5). The owner's ruling: compile at every level first;
// port to C++98 only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if ( (!D_ENV_LANG_USING_CPP) ||                                         \
      (D_ENV_LANG_IS_CPP11_OR_HIGHER) )

// djinterp
#include "../../djinterp.h"  // framework root
#include "./color_common.h"  // D_COLOR_NS_OPEN, D_COLOR_FN, D_COLOR_LITERAL


D_COLOR_NS_OPEN

// dj_color_hsv
//   POD: HSV color; h in [0, 360), s and v in [0, 1].
struct dj_color_hsv
{
    float h;
    float s;
    float v;
};

/**
 * @brief Constructs an HSV color from raw channel values.
 *
 * @param[in] _h  hue in degrees.
 * @param[in] _s  saturation in [0, 1].
 * @param[in] _v  value in [0, 1].
 * @return a dj_color_hsv with the given channels.
 */
D_COLOR_FN
struct dj_color_hsv
d_color_hsv_make(
    float _h,
    float _s,
    float _v
)
{
    return D_COLOR_LITERAL(dj_color_hsv,
                           _h,
                           _s,
                           _v);
}

/**
 * @brief Tests whether the channels lie in their canonical ranges.
 *
 * @param[in] _hsv  color to test.
 * @return true if h in [0, 360) and s, v in [0, 1], false otherwise.
 */
D_COLOR_FN
bool
d_color_hsv_is_valid(
    struct dj_color_hsv _hsv
)
{
    return ( (_hsv.h >= 0.0f)   &&
             (_hsv.h < 360.0f)  &&
             (_hsv.s >= 0.0f)   &&
             (_hsv.s <= 1.0f)   &&
             (_hsv.v >= 0.0f)   &&
             (_hsv.v <= 1.0f) );
}

/**
 * @brief Wraps hue into [0, 360) and clamps s, v to [0, 1].
 *
 * @param[in] _hsv  color to clamp.
 * @return a canonicalized dj_color_hsv.
 */
D_COLOR_FN
struct dj_color_hsv
d_color_hsv_clamp(
    struct dj_color_hsv _hsv
)
{
    float h = d_color_fmodf(_hsv.h,
                            360.0f);

    if (h < 0.0f)
    {
        h += 360.0f;
    }

    return d_color_hsv_make(h,
                            d_color_clamp_01(_hsv.s),
                            d_color_clamp_01(_hsv.v));
}

D_COLOR_NS_CLOSE

#endif  // floor, for now


#endif  // DJINTERP_C_UTIL_COLOR_HSV_H
