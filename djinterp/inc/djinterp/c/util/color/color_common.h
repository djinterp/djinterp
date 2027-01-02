/*******************************************************************************
* djinterp [utility]                                              color_common.h
*
* Common foundation for the djinterp color module, shared verbatim by the C
* library and the C++ layer.
*   Defines the scalar helper routines (min/max/clamp/modulo) used across all
* color models, and the macro that builds a color in either language.
*   This header is pure POD/C-style code. Compiled as C or as C++ it is the
* same API at global scope, with C linkage, from C99 and C++98: a C++ unit and
* a C unit call it by the same names, on the same structs. In C every function
* is static inline, so each unit has its own copy and no source file is
* needed; in C++14 and later the kernels are also `constexpr`. The matching
* .hpp sibling (color_common.hpp) adds the C++-only ergonomic aliases and
* traits, in the `djinterp` namespace.
*
* HOW TO USE
* ----------
*   Not included directly: every color header includes it. A kernel is written
* once with the root's D_CONSTEXPR_CPP14_INLINE, or D_INLINE where it calls
* <math.h>, between the root's D_EXTERN_C_BEGIN and D_EXTERN_C_END.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. Every function takes its
* color and its operands by value and returns the result.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/util/color/color_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.20
*                                                            revised: 2026.12.27
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PORTABILITY LAYER
    -----------------
2.  SHARED CONSTANTS
    ----------------
3.  SCALAR HELPERS
    --------------
*/

#ifndef DJINTERP_C_UTIL_COLOR_COMMON_H
#define DJINTERP_C_UTIL_COLOR_COMMON_H 1

// djinterp
#include "../../djinterp.h"  // framework root
#ifdef __cplusplus
    #include "../../djinterp_cpp.h"  // D_CONSTEXPR_CPP14_INLINE
#endif  // __cplusplus


//==============================================================================
// 1.  PORTABILITY LAYER
//==============================================================================
//   Each color-math routine is written once, for both languages, with the
// root's qualifiers: D_CONSTEXPR_CPP14_INLINE, constexpr inline from C++14,
// where its statements allow a constant expression; D_INLINE where it calls
// <math.h> transcendentals (powf, cbrtf, sqrtf, trig), which are not constexpr
// before C++23. In C both are static inline, so each unit that includes a
// color header has its own copy of what it calls, no .c file is needed, and
// the C library exports no color function.
//   Every color header holds its API between the root's D_EXTERN_C_BEGIN and
// D_EXTERN_C_END: in C++ the structs and functions stay at global scope with C
// linkage, so a C++ unit names what a C unit names, and from C++98.

// D_COLOR_LITERAL
//   macro: a color of struct T from its channels: T{ ... } in C++, a C99
// compound literal, (struct T){ ... }, in C. Variadic, so it is defined only
// where the preprocessor has variadic macros.
#if D_ENV_PP_HAS_VARIADIC_MACROS
    D_ENV_PP_VARIADIC_QUIET_BEGIN
    #ifdef __cplusplus
        #define D_COLOR_LITERAL(T, ...)  T{ __VA_ARGS__ }
    #else
        #define D_COLOR_LITERAL(T, ...)  (struct T){ __VA_ARGS__ }
    #endif  // __cplusplus
    D_ENV_PP_VARIADIC_QUIET_END
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS

//   C linkage for everything below, so that C and C++ see one set of names.
D_EXTERN_C_BEGIN


//==============================================================================
// 2.  SHARED CONSTANTS
//==============================================================================

// D_COLOR_EPSILON
//   constant: tolerance for floating-point comparisons and
// near-zero guards throughout the color kernels.
#define D_COLOR_EPSILON 1e-6f


//==============================================================================
// 3.  SCALAR HELPERS
//==============================================================================

/**
 * @brief Returns the greatest of three float values.
 *
 * @param[in] _a  first value.
 * @param[in] _b  second value.
 * @param[in] _c  third value.
 * @return the maximum of _a, _b, and _c.
 */
D_CONSTEXPR_CPP14_INLINE
float
d_color_max3(
    float _a,
    float _b,
    float _c
)
{
    float max = _a;

    if (_b > max)
    {
        max = _b;
    }

    if (_c > max)
    {
        max = _c;
    }

    return max;
}

/**
 * @brief Returns the least of three float values.
 *
 * @param[in] _a  first value.
 * @param[in] _b  second value.
 * @param[in] _c  third value.
 * @return the minimum of _a, _b, and _c.
 */
D_CONSTEXPR_CPP14_INLINE
float
d_color_min3(
    float _a,
    float _b,
    float _c
)
{
    float min = _a;

    if (_b < min)
    {
        min = _b;
    }

    if (_c < min)
    {
        min = _c;
    }

    return min;
}

/**
 * @brief Clamps a value to the closed interval [0, 1].
 *
 * @param[in] _value  value to clamp.
 * @return _value constrained to [0, 1].
 */
D_CONSTEXPR_CPP14_INLINE
float
d_color_clamp_01(
    float _value
)
{
    if (_value < 0.0f)
    {
        return 0.0f;
    }

    if (_value > 1.0f)
    {
        return 1.0f;
    }

    return _value;
}

/**
 * @brief Clamps a value to the closed interval [_min, _max].
 *
 * @param[in] _value  value to clamp.
 * @param[in] _min    lower bound.
 * @param[in] _max    upper bound.
 * @return _value constrained to [_min, _max].
 */
D_CONSTEXPR_CPP14_INLINE
float
d_color_clamp_range(
    float _value,
    float _min,
    float _max
)
{
    if (_value < _min)
    {
        return _min;
    }

    if (_value > _max)
    {
        return _max;
    }

    return _value;
}

/**
 * @brief Truncated floating-point remainder (_x mod _y), constexpr-friendly so
 *        that hue arithmetic remains usable in constant expressions.
 *
 * @param[in] _x  dividend.
 * @param[in] _y  divisor (assumed non-zero).
 * @return the remainder of _x / _y with the sign of _x.
 *
 * Matches fmodf for the finite, in-range operands used by the color kernels.
 */
D_LONG_LONG_DIAG_PUSH
D_CONSTEXPR_CPP14_INLINE
float
d_color_fmodf(
    float _x,
    float _y
)
{
#if D_ENV_HAS_LONG_LONG
    return _x - (float)( (long long)(_x / _y) ) * _y;
#else
    // ISO strict C++98 has no `long long`; `long` holds every quotient the
    // color kernels produce, which is the domain this function promises
    return _x - (float)( (long)(_x / _y) ) * _y;
#endif
}
D_LONG_LONG_DIAG_POP

/**
 * @brief Absolute value of a float, constexpr-friendly.
 *
 * @param[in] _x  input value.
 * @return |_x|.
 */
D_CONSTEXPR_CPP14_INLINE
float
d_color_fabsf(
    float _x
)
{
    return (_x < 0.0f) ? -_x : _x;
}

D_EXTERN_C_END


#endif  // DJINTERP_C_UTIL_COLOR_COMMON_H
