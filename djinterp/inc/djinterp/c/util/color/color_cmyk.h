/*******************************************************************************
* djinterp [utility]                                                color_cmyk.h
*
* CMYK shared kernel for the djinterp color module.
*   Defines the CMYK POD and its construction, validation, and clamping.
* Conversions to and from other models live in color_convert.h.
*
* HOW TO USE
* ----------
*   Make a color with d_color_cmyk_make, check it with d_color_cmyk_is_valid,
* and hold it in range with d_color_cmyk_clamp; convert it with color_convert.h.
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
* path:      /inc/djinterp/c/util/color/color_cmyk.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
*/

#ifndef DJINTERP_C_UTIL_COLOR_CMYK_H
#define DJINTERP_C_UTIL_COLOR_CMYK_H 1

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

// dj_color_cmyk
//   POD: CMYK color, channels in [0, 1].
struct dj_color_cmyk
{
    float c;
    float m;
    float y;
    float k;
};

/**
 * @brief Constructs a CMYK color from raw channel values.
 *
 * @param[in] _c  cyan channel.
 * @param[in] _m  magenta channel.
 * @param[in] _y  yellow channel.
 * @param[in] _k  key (black) channel.
 * @return a dj_color_cmyk with the given channels.
 */
D_COLOR_FN
struct dj_color_cmyk
d_color_cmyk_make(
    float _c,
    float _m,
    float _y,
    float _k
)
{
    return D_COLOR_LITERAL(dj_color_cmyk,
                           _c,
                           _m,
                           _y,
                           _k);
}

/**
 * @brief Tests whether all channels lie within [0, 1].
 *
 * @param[in] _cmyk  color to test.
 * @return true if every channel is in range, false otherwise.
 */
D_COLOR_FN
bool
d_color_cmyk_is_valid(
    struct dj_color_cmyk _cmyk
)
{
    return ( (_cmyk.c >= 0.0f)  &&
             (_cmyk.c <= 1.0f)  &&
             (_cmyk.m >= 0.0f)  &&
             (_cmyk.m <= 1.0f)  &&
             (_cmyk.y >= 0.0f)  &&
             (_cmyk.y <= 1.0f)  &&
             (_cmyk.k >= 0.0f)  &&
             (_cmyk.k <= 1.0f) );
}

/**
 * @brief Clamps each channel to [0, 1].
 *
 * @param[in] _cmyk  color to clamp.
 * @return a dj_color_cmyk with channels constrained to [0, 1].
 */
D_COLOR_FN
struct dj_color_cmyk
d_color_cmyk_clamp(
    struct dj_color_cmyk _cmyk
)
{
    return d_color_cmyk_make(d_color_clamp_01(_cmyk.c),
                             d_color_clamp_01(_cmyk.m),
                             d_color_clamp_01(_cmyk.y),
                             d_color_clamp_01(_cmyk.k));
}

D_COLOR_NS_CLOSE

#endif  // floor, for now


#endif  // DJINTERP_C_UTIL_COLOR_CMYK_H
