/*******************************************************************************
* djinterp [wasm]                                                         math.h
*
* What IEEE 754 itself defines exactly (sqrt, floor, ceil, trunc, fabs,
* and fmod, the exact remainder) and the classifying macros. Nothing
* transcendental is declared, so a build that reaches for libm's exp, log or
* sin fails here, by name, rather than taking an approximation that differs
* from one platform to the next.
*
* HOW TO USE
* ----------
*   A unit compiled with the wasm32 kit's flags (build/wasm/build.sh
* --cflags, or wasm.mk's DJINTERP_WASM_CFLAGS) has this folder on
* -isystem, so it includes <math.h> as C's own; the program links the
* kit's archive, libdjinterp_wasm_libc.a.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99 <--> C23
* path:      /inc/djinterp/modules/wasm/c/libc/math.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_WASM_LIBC_MATH_H
#define DJINTERP_C_WASM_LIBC_MATH_H 1

#ifdef __cplusplus
extern "C" {
#endif  // __cplusplus

// HUGE_VAL
//   constant: a double too large to hold, as a result overflows to.
#define HUGE_VAL  (__builtin_huge_val())

// INFINITY
//   constant: a float infinity.
#define INFINITY  (__builtin_inff())

// NAN
//   constant: a quiet float NaN.
#define NAN       (__builtin_nanf(""))

// isnan
//   macro: nonzero when x is a NaN.
#define isnan(x)    (__builtin_isnan(x))

// isinf
//   macro: nonzero when x is an infinity.
#define isinf(x)    (__builtin_isinf(x))

// isfinite
//   macro: nonzero when x is neither an infinity nor a NaN.
#define isfinite(x) (__builtin_isfinite(x))

// signbit
//   macro: nonzero when x's sign bit is set.
#define signbit(x)  (__builtin_signbit(x))

/**
 * @brief As C's: the square root.
 *
 * @param[in] _x  the value.
 * @return its square root; NaN for a value below 0.
 */
double
sqrt(
    double _x
);

/**
 * @brief As C's: the largest whole number not above `_x`.
 *
 * @param[in] _x  the value.
 * @return that number.
 */
double
floor(
    double _x
);

/**
 * @brief As C's: the smallest whole number not below `_x`.
 *
 * @param[in] _x  the value.
 * @return that number.
 */
double
ceil(
    double _x
);

/**
 * @brief As C's: `_x` cut toward 0.
 *
 * @param[in] _x  the value.
 * @return the whole number nearest `_x` and no larger in magnitude.
 */
double
trunc(
    double _x
);

/**
 * @brief As C's: the absolute value.
 *
 * @param[in] _x  the value.
 * @return `_x` without its sign.
 */
double
fabs(
    double _x
);

/**
 * @brief As C's: `_x` - n * `_y`, for the n that is `_x` / `_y` cut toward 0,
 *        exactly.
 *
 * @param[in] _x  the dividend.
 * @param[in] _y  the divisor.
 * @return the remainder, with the sign of `_x`; NaN, with EDOM, for a `_y` of 0
 *         or an infinite `_x`.
 */
double
fmod(
    double _x,
    double _y
);

/**
 * @brief As C's: sqrt for a float.
 *
 * @param[in] _x  the value.
 * @return its square root; NaN for a value below 0.
 */
float
sqrtf(
    float _x
);

/**
 * @brief As C's: floor for a float.
 *
 * @param[in] _x  the value.
 * @return the largest whole number not above `_x`.
 */
float
floorf(
    float _x
);

/**
 * @brief As C's: ceil for a float.
 *
 * @param[in] _x  the value.
 * @return the smallest whole number not below `_x`.
 */
float
ceilf(
    float _x
);

/**
 * @brief As C's: trunc for a float.
 *
 * @param[in] _x  the value.
 * @return `_x` cut toward 0.
 */
float
truncf(
    float _x
);

/**
 * @brief As C's: fabs for a float.
 *
 * @param[in] _x  the value.
 * @return `_x` without its sign.
 */
float
fabsf(
    float _x
);

#ifdef __cplusplus
}
#endif  // __cplusplus


#endif  // DJINTERP_C_WASM_LIBC_MATH_H
