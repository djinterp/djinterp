/*******************************************************************************
* djinterp [utility]                                              color_common.h
*
* Common foundation for the djinterp color module, shared verbatim by the C
* library and the C++ layer.
*   Defines the language-portable qualifier macros that let every color-math
* kernel be written exactly once, plus the scalar helper routines
* (min/max/clamp/modulo) used across all color models.
*   This header is pure POD/C-style code. When compiled as C++ it is pulled into
* the `djinterp` namespace and its kernels become `constexpr`; when compiled as
* C it provides the same routines with `static inline` linkage at global scope.
* The matching .hpp sibling (color_common.hpp) adds the C++-only ergonomic
* aliases and traits.
*
* HOW TO USE
* ----------
*   Not included directly: every color header includes it. A kernel is written
* once with D_COLOR_FN, or D_COLOR_FN_RT where it calls <math.h>, between
* D_COLOR_NS_OPEN and D_COLOR_NS_CLOSE, and builds a value with D_COLOR_LITERAL.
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
* path:      /inc/djinterp/c/util/color/color_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.20
*                                                            revised: 2026.12.21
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
    #include "../../djinterp_cpp.h"  // NS_DJINTERP, NS_END,
                                     // D_CONSTEXPR_CPP14_INLINE
#endif  // __cplusplus


//==============================================================================
// 1.  PORTABILITY LAYER
//==============================================================================
//   The macros below are the whole trick behind the shared kernel. Each
// color-math routine is written once with them, and resolves to the right
// qualifiers in each language: D_COLOR_FN is constexpr inline in C++14 and
// inline in C and older C++; D_COLOR_FN_RT is inline in both, for math that
// calls <math.h> transcendentals (powf, cbrtf, sqrtf, trig), which are not
// constexpr before C++23.
//   The C bodies live here in the headers, so C++ and inlining C callers use
// them directly. For a compiled C library each module ships a .c that
// declares its prototypes again; under C99's inline rules that emits exactly
// one external definition of each function, so calls that are not inlined
// and taken addresses resolve. D_COLOR_HEADER_ONLY makes them static inline
// instead, and the .c files are not needed.

// D_COLOR_NS_OPEN
//   macro: opens the djinterp namespace in C++; nothing in C.
#ifdef __cplusplus
    #define D_COLOR_NS_OPEN  NS_DJINTERP
#else
    #define D_COLOR_NS_OPEN
#endif  // __cplusplus

// D_COLOR_NS_CLOSE
//   macro: closes what D_COLOR_NS_OPEN opened.
#ifdef __cplusplus
    #define D_COLOR_NS_CLOSE  NS_END
#else
    #define D_COLOR_NS_CLOSE
#endif  // __cplusplus

// D_COLOR_FN
//   macro: a kernel valid in a constant expression: the root's
// D_CONSTEXPR_CPP14_INLINE in C++, as C++14's relaxed constexpr allows the
// kernels' statements; inline in C, or static inline with
// D_COLOR_HEADER_ONLY.
#if defined(__cplusplus)
    #define D_COLOR_FN  D_CONSTEXPR_CPP14_INLINE
#elif defined(D_COLOR_HEADER_ONLY)
    #define D_COLOR_FN  static inline
#else
    #define D_COLOR_FN  inline
#endif

// D_COLOR_FN_RT
//   macro: a kernel that calls <math.h>, and so runs only at run time: inline,
// or static inline in C with D_COLOR_HEADER_ONLY.
#if defined(__cplusplus)
    #define D_COLOR_FN_RT  D_INLINE
#elif defined(D_COLOR_HEADER_ONLY)
    #define D_COLOR_FN_RT  static inline
#else
    #define D_COLOR_FN_RT  inline
#endif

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

D_COLOR_NS_OPEN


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
D_COLOR_FN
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
D_COLOR_FN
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
D_COLOR_FN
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
D_COLOR_FN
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
D_COLOR_FN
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
D_COLOR_FN
float
d_color_fabsf(
    float _x
)
{
    return (_x < 0.0f) ? -_x : _x;
}

D_COLOR_NS_CLOSE


#endif  // DJINTERP_C_UTIL_COLOR_COMMON_H
