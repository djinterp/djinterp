/*******************************************************************************
* djinterp [c][wasm]                                                      math.h
*
* What IEEE 754 itself defines exactly (sqrt, floor, ceil, trunc, fabs,
* and fmod, the exact remainder) and the classifying macros. Nothing
* transcendental is declared, so a build that reaches for libm's exp, log or
* sin fails here, by name, rather than taking an approximation that differs
* from one platform to the next.
*
*
* path:      /inc/djinterp/c/modules/wasm/libc/math.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.11.18
*******************************************************************************/

#ifndef DJINTERP_C_WASM_LIBC_MATH_H
#define DJINTERP_C_WASM_LIBC_MATH_H 1

#ifdef __cplusplus
extern "C" {
#endif

#define HUGE_VAL  (__builtin_huge_val())
#define INFINITY  (__builtin_inff())
#define NAN       (__builtin_nanf(""))

#define isnan(x)    (__builtin_isnan(x))
#define isinf(x)    (__builtin_isinf(x))
#define isfinite(x) (__builtin_isfinite(x))
#define signbit(x)  (__builtin_signbit(x))

double sqrt(double _x);
double floor(double _x);
double ceil(double _x);
double trunc(double _x);
double fabs(double _x);
double fmod(double _x, double _y);
float  sqrtf(float _x);
float  floorf(float _x);
float  ceilf(float _x);
float  truncf(float _x);
float  fabsf(float _x);

#ifdef __cplusplus
}
#endif

#endif  // DJINTERP_C_WASM_LIBC_MATH_H
