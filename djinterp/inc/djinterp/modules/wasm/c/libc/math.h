/*******************************************************************************
* djinterp [c][wasm]                                                      math.h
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
*   None.
*
* CONFIGURATION
* -------------
*   None.
*
*
* path:      /inc/djinterp/modules/wasm/c/libc/math.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.30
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

double
sqrt(
    double _x
);
double
floor(
    double _x
);
double
ceil(
    double _x
);
double
trunc(
    double _x
);
double
fabs(
    double _x
);
double
fmod(
    double _x,
    double _y
);
float
sqrtf(
    float _x
);
float
floorf(
    float _x
);
float
ceilf(
    float _x
);
float
truncf(
    float _x
);
float
fabsf(
    float _x
);

#ifdef __cplusplus
}
#endif  // __cplusplus

#endif  // DJINTERP_C_WASM_LIBC_MATH_H
