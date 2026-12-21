/*******************************************************************************
* djinterp [utility]                                               color_ycbcr.h
*
* YCbCr shared kernel for the djinterp color module.
*   Defines the YCbCr POD (full-range ITU-R BT.601) and its construction,
* validation, and clamping. Conversions to and from other models live in
* color_convert.h.
*
* HOW TO USE
* ----------
*   Make a color with d_color_ycbcr_make, check it with d_color_ycbcr_is_valid,
* and hold it in range with d_color_ycbcr_clamp; convert it with
* color_convert.h. Every function takes and returns colors by value.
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
* path:      /inc/djinterp/c/util/color/color_ycbcr.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
*/

#ifndef DJINTERP_C_UTIL_COLOR_YCBCR_H
#define DJINTERP_C_UTIL_COLOR_YCBCR_H 1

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

// dj_color_ycbcr
//   POD: YCbCr color; Y in [0, 1], Cb and Cr in [-0.5, 0.5].
struct dj_color_ycbcr
{
    float y;
    float cb;
    float cr;
};

/**
 * @brief Constructs a YCbCr color from raw channel values.
 *
 * @param[in] _y   luma in [0, 1].
 * @param[in] _cb  blue-difference chroma in [-0.5, 0.5].
 * @param[in] _cr  red-difference chroma in [-0.5, 0.5].
 * @return a dj_color_ycbcr with the given channels.
 */
D_COLOR_FN
struct dj_color_ycbcr
d_color_ycbcr_make(
    float _y,
    float _cb,
    float _cr
)
{
    return D_COLOR_LITERAL(dj_color_ycbcr,
                           _y,
                           _cb,
                           _cr);
}

/**
 * @brief Tests whether the channels lie in their canonical ranges.
 *
 * @param[in] _ycbcr  color to test.
 * @return true if Y in [0, 1] and Cb, Cr in [-0.5, 0.5], false otherwise.
 */
D_COLOR_FN
bool
d_color_ycbcr_is_valid(
    struct dj_color_ycbcr _ycbcr
)
{
    return ( (_ycbcr.y  >=  0.0f)  &&
             (_ycbcr.y  <= 1.0f)   &&
             (_ycbcr.cb >= -0.5f)  &&
             (_ycbcr.cb <= 0.5f)   &&
             (_ycbcr.cr >= -0.5f)  &&
             (_ycbcr.cr <= 0.5f) );
}

/**
 * @brief Clamps Y to [0, 1] and Cb, Cr to [-0.5, 0.5].
 *
 * @param[in] _ycbcr  color to clamp.
 * @return a dj_color_ycbcr with channels constrained to canonical ranges.
 */
D_COLOR_FN
struct dj_color_ycbcr
d_color_ycbcr_clamp(
    struct dj_color_ycbcr _ycbcr
)
{
    return d_color_ycbcr_make(d_color_clamp_01(_ycbcr.y),
                              d_color_clamp_range(_ycbcr.cb,
                                                  -0.5f,
                                                  0.5f),
                              d_color_clamp_range(_ycbcr.cr,
                                                  -0.5f,
                                                  0.5f));
}

D_COLOR_NS_CLOSE

#endif  // floor, for now


#endif  // DJINTERP_C_UTIL_COLOR_YCBCR_H
