/*******************************************************************************
* djinterp [utility]                                                 color_hsl.h
*
* HSL shared kernel for the djinterp color module.
*   Defines the HSL POD and its construction, validation, and clamping.
* Conversions to and from other models live in color_convert.h.
*
* HOW TO USE
* ----------
*   Make a color with d_color_hsl_make, check it with d_color_hsl_is_valid, and
* hold it in range with d_color_hsl_clamp; convert it with color_convert.h.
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
* path:      /inc/djinterp/c/util/color/color_hsl.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
*/

#ifndef DJINTERP_C_UTIL_COLOR_HSL_H
#define DJINTERP_C_UTIL_COLOR_HSL_H 1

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

// dj_color_hsl
//   POD: HSL color; h in [0, 360), s and l in [0, 1].
struct dj_color_hsl
{
    float h;
    float s;
    float l;
};

/**
 * @brief Constructs an HSL color from raw channel values.
 *
 * @param[in] _h  hue in degrees.
 * @param[in] _s  saturation in [0, 1].
 * @param[in] _l  lightness in [0, 1].
 * @return a dj_color_hsl with the given channels.
 */
D_COLOR_FN
struct dj_color_hsl
d_color_hsl_make(
    float _h,
    float _s,
    float _l
)
{
    return D_COLOR_LITERAL(dj_color_hsl,
                           _h,
                           _s,
                           _l);
}

/**
 * @brief Tests whether the channels lie in their canonical ranges.
 *
 * @param[in] _hsl  color to test.
 * @return true if h in [0, 360) and s, l in [0, 1], false otherwise.
 */
D_COLOR_FN
bool
d_color_hsl_is_valid(
    struct dj_color_hsl _hsl
)
{
    return ( (_hsl.h >= 0.0f)   &&
             (_hsl.h < 360.0f)  &&
             (_hsl.s >= 0.0f)   &&
             (_hsl.s <= 1.0f)   &&
             (_hsl.l >= 0.0f)   &&
             (_hsl.l <= 1.0f) );
}

/**
 * @brief Wraps hue into [0, 360) and clamps s, l to [0, 1].
 *
 * @param[in] _hsl  color to clamp.
 * @return a canonicalized dj_color_hsl.
 */
D_COLOR_FN
struct dj_color_hsl
d_color_hsl_clamp(
    struct dj_color_hsl _hsl
)
{
    float h = d_color_fmodf(_hsl.h,
                            360.0f);

    if (h < 0.0f)
    {
        h += 360.0f;
    }

    return d_color_hsl_make(h,
                            d_color_clamp_01(_hsl.s),
                            d_color_clamp_01(_hsl.l));
}

D_COLOR_NS_CLOSE

#endif  // floor, for now


#endif  // DJINTERP_C_UTIL_COLOR_HSL_H
