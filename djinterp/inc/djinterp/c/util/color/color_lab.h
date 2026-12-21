/*******************************************************************************
* djinterp [utility]                                                 color_lab.h
*
* CIE XYZ and CIE L*a*b* shared kernel for the djinterp color module.
*   XYZ is the device-independent hub through which L*a*b* conversions route, so
* both PODs and the shared lab transfer helpers live together here. Cross-model
* conversions live in color_convert.h.
*
*   The D65 white point and the lab_f / lab_f_inv helpers are defined here
* because they are intrinsic to the xyz<->lab relationship and are shared by the
* conversion kernels.
*
* HOW TO USE
* ----------
*   Make an XYZ or L*a*b* color with d_color_xyz_make or d_color_lab_make, check
* and clamp it as the other models do, and convert through color_convert.h; the
* D65 white point and the lab transfer helpers are the conversions' own.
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
* path:      /inc/djinterp/c/util/color/color_lab.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.20
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  POD TYPES
    ---------
2.  CONSTRUCTION
    ------------
3.  D65 WHITE POINT
    ---------------
4.  LAB TRANSFER HELPERS
    --------------------
5.  VALIDATION & CLAMPING
    ---------------------
*/

#ifndef DJINTERP_C_UTIL_COLOR_LAB_H
#define DJINTERP_C_UTIL_COLOR_LAB_H 1

// the floor, for now: its C++ face is empty below C++11, rather than an
// error (README rule 5). The owner's ruling: compile at every level first;
// port to C++98 only where something needs it.
#include "../../../env/env.h"  // D_ENV_LANG_*
#if ( (!D_ENV_LANG_USING_CPP) ||                                         \
      (D_ENV_LANG_IS_CPP11_OR_HIGHER) )

// std
#include <math.h>  // fabs
// djinterp
#include "../../djinterp.h"  // framework root
#include "./color_common.h"  // D_COLOR_NS_OPEN, D_COLOR_FN, D_COLOR_LITERAL


D_COLOR_NS_OPEN


//==============================================================================
// 1.  POD TYPES
//==============================================================================

// dj_color_xyz
//   POD: CIE 1931 XYZ tristimulus color (D65, sRGB primaries).
struct dj_color_xyz
{
    float x;
    float y;
    float z;
};

// dj_color_lab
//   POD: CIE L*a*b* color; L* in [0, 100], a*/b* ~ [-128, 127].
struct dj_color_lab
{
    float l;
    float a;
    float b;
};


//==============================================================================
// 2.  CONSTRUCTION
//==============================================================================

/**
 * @brief Constructs an XYZ color from raw tristimulus values.
 *
 * @param[in] _x  X tristimulus value.
 * @param[in] _y  Y tristimulus value.
 * @param[in] _z  Z tristimulus value.
 * @return a dj_color_xyz with the given values.
 */
D_COLOR_FN
struct dj_color_xyz
d_color_xyz_make(
    float _x,
    float _y,
    float _z
)
{
    return D_COLOR_LITERAL(dj_color_xyz,
                           _x,
                           _y,
                           _z);
}

/**
 * @brief Constructs a L*a*b* color from raw channel values.
 *
 * @param[in] _l  lightness L*.
 * @param[in] _a  green-red a*.
 * @param[in] _b  blue-yellow b*.
 * @return a dj_color_lab with the given channels.
 */
D_COLOR_FN
struct dj_color_lab
d_color_lab_make(
    float _l,
    float _a,
    float _b
)
{
    return D_COLOR_LITERAL(dj_color_lab,
                           _l,
                           _a,
                           _b);
}


//==============================================================================
// 3.  D65 WHITE POINT
//==============================================================================

// D_COLOR_XYZ_WHITE_X
//   constant: X of the D65 illuminant's white point, sRGB's reference white.
#define D_COLOR_XYZ_WHITE_X 0.95047f

// D_COLOR_XYZ_WHITE_Y
//   constant: Y of the D65 white point.
#define D_COLOR_XYZ_WHITE_Y 1.00000f

// D_COLOR_XYZ_WHITE_Z
//   constant: Z of the D65 white point.
#define D_COLOR_XYZ_WHITE_Z 1.08883f


//==============================================================================
// 4.  LAB TRANSFER HELPERS
//==============================================================================

/**
 * @brief Forward L*a*b* nonlinearity f(t). Runtime-only (uses cube root via
 *        powf).
 *
 * @param[in] _t  normalized tristimulus ratio.
 * @return f(_t) per the CIE L*a*b* definition.
 */
D_COLOR_FN_RT
float
d_color_lab_f(
    float _t
)
{
    const float delta        = 6.0f / 29.0f;
    const float delta_cubed  = delta * delta * delta;

    if (_t > delta_cubed)
    {
        return powf(_t,
                    1.0f / 3.0f);
    }

    return _t / (3.0f * delta * delta) + 4.0f / 29.0f;
}

/**
 * @brief Inverse L*a*b* nonlinearity f^-1(t).
 *
 * @param[in] _t  value in f-space.
 * @return f^-1(_t) per the CIE L*a*b* definition.
 */
D_COLOR_FN_RT
float
d_color_lab_f_inv(
    float _t
)
{
    const float delta = 6.0f / 29.0f;

    if (_t > delta)
    {
        return _t * _t * _t;
    }

    return 3.0f * delta * delta * (_t - 4.0f / 29.0f);
}


//==============================================================================
// 5.  VALIDATION & CLAMPING
//==============================================================================

/**
 * @brief Tests whether all tristimulus values are non-negative.
 *
 * @param[in] _xyz  color to test.
 * @return true if x, y, z are all >= 0, false otherwise.
 */
D_COLOR_FN
bool
d_color_xyz_is_valid(
    struct dj_color_xyz _xyz
)
{
    return ( (_xyz.x >= 0.0f)  &&
             (_xyz.y >= 0.0f)  &&
             (_xyz.z >= 0.0f) );
}

/**
 * @brief Tests whether L* lies within [0, 100].
 *
 * @param[in] _lab  color to test.
 * @return true if L* is in range, false otherwise.
 */
D_COLOR_FN
bool
d_color_lab_is_valid(
    struct dj_color_lab _lab
)
{
    return ( (_lab.l >= 0.0f) &&
             (_lab.l <= 100.0f) );
}

/**
 * @brief Clamps each tristimulus value to be non-negative.
 *
 * @param[in] _xyz  color to clamp.
 * @return a dj_color_xyz with non-negative values.
 */
D_COLOR_FN
struct dj_color_xyz
d_color_xyz_clamp(
    struct dj_color_xyz _xyz
)
{
    return d_color_xyz_make((_xyz.x < 0.0f) ? 0.0f : _xyz.x,
                            (_xyz.y < 0.0f) ? 0.0f : _xyz.y,
                            (_xyz.z < 0.0f) ? 0.0f : _xyz.z);
}

/**
 * @brief Clamps L* to [0, 100] and a*, b* to [-128, 127].
 *
 * @param[in] _lab  color to clamp.
 * @return a dj_color_lab with channels constrained to canonical ranges.
 */
D_COLOR_FN
struct dj_color_lab
d_color_lab_clamp(
    struct dj_color_lab _lab
)
{
    return d_color_lab_make(d_color_clamp_range(_lab.l,
                                                0.0f,
                                                100.0f),
                            d_color_clamp_range(_lab.a,
                                                -128.0f,
                                                127.0f),
                            d_color_clamp_range(_lab.b,
                                                -128.0f,
                                                127.0f));
}

D_COLOR_NS_CLOSE

#endif  // floor, for now


#endif  // DJINTERP_C_UTIL_COLOR_LAB_H
