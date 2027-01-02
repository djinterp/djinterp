/*******************************************************************************
* djinterp [math]                                                t_long_double.c
*
*   Conformance harness for what float's and double's pure bodies owe to long
* double: nothing. They reckon in long double, which is double itself with
* MSVC and on Apple's ARM64, the x87's 64 bits on other x86 targets and IEEE
* 754's 113 bits on ARM64 Linux; where its own bits would show in a result they
* carry pairs of it, so that each has the same bits on every one of these
* (S811).
*   Every function of g_rows - the real ones, the complex ones and the
* quaternion's - is called in both families at arguments drawn from
* math_tests_random.h, the same in every build: a thousand near 1, small whole
* numbers among them, and a thousand over its row's reach, from the least
* values to the largest where that is the whole range. What it returns is
* folded into one 32-bit number for each family and set, and this must be the
* number of a long double of 113 bits, which its row keeps - with a fused
* multiply-add or without. Where double is evaluated wider than its type, on a
* 32-bit x87, only float's are called.
*
*   With the argument "table" it prints the numbers this build finds, row by
* row, and with "trace <name>" one function's arguments and results, so that
* two builds' can be compared line by line. It calls none of the C library's
* long double functions, so that on x86-64 gcc builds it with MSVC's long double
* by -mlong-double-64 and with ARM64's by -mlong-double-128 - whose table is
* the one to keep.
*
*   Build (from the repo root), at any language level from C99:
*     cc -std=c99 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinc             \
*        tests/djinterp/modules/math/c/core/t_long_double.c                    \
*        -o t_long_double -lm
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/math/c/core/t_long_double.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
// std
#include <float.h>   // DBL_MAX_EXP
#include <stdio.h>   // printf
#include <string.h>  // memcpy, strcmp
// djinterp
// units under test
#include "../../../../../../inc/djinterp/modules/math/c/core/remainder.h"
#include "../../../../../../inc/djinterp/modules/math/c/quaternion/quaternion.h"
#include "../../../../../../inc/djinterp/modules/math/c/real/hyperbolic.h"
#include "../../../../../../inc/djinterp/modules/math/c/real/power.h"
#include "../../../../../../inc/djinterp/modules/math/c/real/trigonometric/tangent.h"
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t
// tests
#include "../math_tests_random.h"  // d_tests_seed, d_tests_below ...

// D_TESTS_DRAWS
//   constant: how many times each function is called for each family and set.
#define D_TESTS_DRAWS  1000

// D_TESTS_MOST
//   constant: the most values a function here takes or gives.
#define D_TESTS_MOST  9

static long g_checks   = 0;
static long g_failures = 0;


//==============================================================================
// 1.  THE FUNCTIONS
//==============================================================================

// d_tests_body
//   type: one function in one family, its arguments and results as doubles,
// which hold every float.
typedef void (*d_tests_body)(const double* _in, double* _out);

// D_TESTS_FAMILIES
//   macro: BODY(fn, S, T) for float and for double, or for float alone where
// double is evaluated wider than its type, as on a 32-bit x87, where the
// double family refuses to compile what it could not keep.
#if D_MATH_DBL_EVAL_WIDE
    #define D_TESTS_FAMILIES(BODY, fn)  BODY(fn, f, float)
#else
    #define D_TESTS_FAMILIES(BODY, fn)                                         \
        BODY(fn, f, float)                                                     \
        BODY(fn, dbl, double)
#endif

// D_TESTS_REAL, D_TESTS_REAL_2
//   macro: a pure body of one real argument, and of two.
#define D_TESTS_REAL(fn, S, T)                                                 \
static void                                                                    \
d_tests_##fn##_##S(const double* _in, double* _out)                            \
{                                                                              \
    _out[0] = (double)d_internal_math_##fn##_pure_##S((T)_in[0]);              \
                                                                               \
    return;                                                                    \
}

#define D_TESTS_REAL_2(fn, S, T)                                               \
static void                                                                    \
d_tests_##fn##_##S(const double* _in, double* _out)                            \
{                                                                              \
    _out[0] = (double)d_internal_math_##fn##_pure_##S((T)_in[0], (T)_in[1]);   \
                                                                               \
    return;                                                                    \
}

// D_TESTS_COMPLEX, D_TESTS_COMPLEX_2, D_TESTS_COMPLEX_TO_REAL
//   macro: a complex pure body of one argument, a complex function of two by
// its name, and a complex number's real pure body.
#define D_TESTS_COMPLEX(fn, S, T)                                              \
static void                                                                    \
d_tests_complex_##fn##_##S(const double* _in, double* _out)                    \
{                                                                              \
    struct dj_complex_##S z = { { (T)0, (T)0 } };                              \
                                                                               \
    z.part[0] = (T)_in[0];                                                     \
    z.part[1] = (T)_in[1];                                                     \
    z         = d_internal_complex_##fn##_pure_##S(z);                         \
    _out[0]   = (double)z.part[0];                                             \
    _out[1]   = (double)z.part[1];                                             \
                                                                               \
    return;                                                                    \
}

#define D_TESTS_COMPLEX_2(fn, name, S, T)                                      \
static void                                                                    \
d_tests_complex_##fn##_##S(const double* _in, double* _out)                    \
{                                                                              \
    struct dj_complex_##S z = { { (T)0, (T)0 } };                              \
    struct dj_complex_##S w = { { (T)0, (T)0 } };                              \
                                                                               \
    z.part[0] = (T)_in[0];                                                     \
    z.part[1] = (T)_in[1];                                                     \
    w.part[0] = (T)_in[2];                                                     \
    w.part[1] = (T)_in[3];                                                     \
    z         = name##S(z, w);                                                 \
    _out[0]   = (double)z.part[0];                                             \
    _out[1]   = (double)z.part[1];                                             \
                                                                               \
    return;                                                                    \
}

#define D_TESTS_COMPLEX_MUL(fn, S, T)                                          \
    D_TESTS_COMPLEX_2(mul, d_complex_mul_, S, T)
#define D_TESTS_COMPLEX_DIV(fn, S, T)                                          \
    D_TESTS_COMPLEX_2(div, d_complex_div_, S, T)
#define D_TESTS_COMPLEX_POW(fn, S, T)                                          \
    D_TESTS_COMPLEX_2(pow, d_internal_complex_pow_pure_, S, T)

#define D_TESTS_COMPLEX_TO_REAL(fn, S, T)                                      \
static void                                                                    \
d_tests_complex_##fn##_##S(const double* _in, double* _out)                    \
{                                                                              \
    struct dj_complex_##S z = { { (T)0, (T)0 } };                              \
                                                                               \
    z.part[0] = (T)_in[0];                                                     \
    z.part[1] = (T)_in[1];                                                     \
    _out[0]   = (double)d_internal_complex_##fn##_pure_##S(z);                 \
                                                                               \
    return;                                                                    \
}

// D_TESTS_QUATERNION
//   macro: a quaternion function by its call, which reads a and b, _in's values
// from the first and from the fifth, and t, the one at index at, and writes
// out.
#define D_TESTS_QUATERNION(fn, S, T, at, call)                                 \
static void                                                                    \
d_tests_quaternion_##fn##_##S(const double* _in, double* _out)                 \
{                                                                              \
    T        in[D_TESTS_MOST]  = { (T)0, (T)0, (T)0, (T)0, (T)0,               \
                                   (T)0, (T)0, (T)0, (T)0 };                   \
    T        out[D_TESTS_MOST] = { (T)0, (T)0, (T)0, (T)0, (T)0,               \
                                   (T)0, (T)0, (T)0, (T)0 };                   \
    const T* a                 = in;                                           \
    const T* b                 = in + 4;                                       \
    const T  t                 = (T)_in[at];                                   \
    int      i                 = 0;                                            \
                                                                               \
    for (i = 0; i < D_TESTS_MOST; ++i)                                         \
    {                                                                          \
        in[i] = (T)_in[i];                                                     \
    }                                                                          \
                                                                               \
    call;                                                                      \
    (void)a;                                                                   \
    (void)b;                                                                   \
    (void)t;                                                                   \
                                                                               \
    for (i = 0; i < D_TESTS_MOST; ++i)                                         \
    {                                                                          \
        _out[i] = (double)out[i];                                              \
    }                                                                          \
                                                                               \
    return;                                                                    \
}

#define D_TESTS_QUATERNION_MULTIPLY(fn, S, T)                                  \
    D_TESTS_QUATERNION(multiply, S, T, 0, d_quaternion_multiply_##S(out, a, b))
#define D_TESTS_QUATERNION_INVERSE(fn, S, T)                                   \
    D_TESTS_QUATERNION(inverse, S, T, 0, d_quaternion_inverse_##S(out, a))
#define D_TESTS_QUATERNION_DIVIDE(fn, S, T)                                    \
    D_TESTS_QUATERNION(divide, S, T, 0, d_quaternion_divide_##S(out, a, b))
#define D_TESTS_QUATERNION_LEFT_DIVIDE(fn, S, T)                               \
    D_TESTS_QUATERNION(left_divide, S, T, 0,                                   \
                       d_quaternion_left_divide_##S(out, a, b))
#define D_TESTS_QUATERNION_ROTATE(fn, S, T)                                    \
    D_TESTS_QUATERNION(rotate, S, T, 0, d_quaternion_rotate_##S(out, a, b))
#define D_TESTS_QUATERNION_TO_MATRIX3(fn, S, T)                                \
    D_TESTS_QUATERNION(to_matrix3, S, T, 0, d_quaternion_to_matrix3_##S(out, a))
#define D_TESTS_QUATERNION_NORM(fn, S, T)                                      \
    D_TESTS_QUATERNION(norm, S, T, 0,                                          \
                       out[0] = d_internal_quaternion_norm_pure_##S(a))
#define D_TESTS_QUATERNION_NORMALIZE(fn, S, T)                                 \
    D_TESTS_QUATERNION(normalize, S, T, 0,                                     \
                       d_internal_quaternion_normalize_pure_##S(out, a))
#define D_TESTS_QUATERNION_FROM_MATRIX3(fn, S, T)                              \
    D_TESTS_QUATERNION(from_matrix3, S, T, 0,                                  \
                       d_internal_quaternion_from_matrix3_pure_##S(out, a))
#define D_TESTS_QUATERNION_FROM_TWO_VECTORS(fn, S, T)                          \
    D_TESTS_QUATERNION(from_two_vectors, S, T, 0,                              \
                       d_internal_quaternion_from_two_vectors_pure_##S(        \
                           out, a, b))
#define D_TESTS_QUATERNION_NLERP(fn, S, T)                                     \
    D_TESTS_QUATERNION(nlerp, S, T, 8,                                         \
                       d_internal_quaternion_nlerp_pure_##S(out, a, b, t))
#define D_TESTS_QUATERNION_SLERP(fn, S, T)                                     \
    D_TESTS_QUATERNION(slerp, S, T, 8,                                         \
                       d_internal_quaternion_slerp_pure_##S(out, a, b, t))
#define D_TESTS_QUATERNION_EXP(fn, S, T)                                       \
    D_TESTS_QUATERNION(exp, S, T, 0, d_internal_quaternion_exp_pure_##S(out, a))
#define D_TESTS_QUATERNION_LOG(fn, S, T)                                       \
    D_TESTS_QUATERNION(log, S, T, 0, d_internal_quaternion_log_pure_##S(out, a))
#define D_TESTS_QUATERNION_SQRT(fn, S, T)                                      \
    D_TESTS_QUATERNION(sqrt, S, T, 0,                                          \
                       d_internal_quaternion_sqrt_pure_##S(out, a))
#define D_TESTS_QUATERNION_POW(fn, S, T)                                       \
    D_TESTS_QUATERNION(pow, S, T, 4,                                           \
                       d_internal_quaternion_pow_pure_##S(out, a, t))

D_TESTS_FAMILIES(D_TESTS_REAL, exp)
D_TESTS_FAMILIES(D_TESTS_REAL, exp2)
D_TESTS_FAMILIES(D_TESTS_REAL, expm1)
D_TESTS_FAMILIES(D_TESTS_REAL, log)
D_TESTS_FAMILIES(D_TESTS_REAL, log2)
D_TESTS_FAMILIES(D_TESTS_REAL, log10)
D_TESTS_FAMILIES(D_TESTS_REAL, log1p)
D_TESTS_FAMILIES(D_TESTS_REAL, sqrt)
D_TESTS_FAMILIES(D_TESTS_REAL, cbrt)
D_TESTS_FAMILIES(D_TESTS_REAL, sin)
D_TESTS_FAMILIES(D_TESTS_REAL, cos)
D_TESTS_FAMILIES(D_TESTS_REAL, tan)
D_TESTS_FAMILIES(D_TESTS_REAL, asin)
D_TESTS_FAMILIES(D_TESTS_REAL, acos)
D_TESTS_FAMILIES(D_TESTS_REAL, atan)
D_TESTS_FAMILIES(D_TESTS_REAL, sinh)
D_TESTS_FAMILIES(D_TESTS_REAL, cosh)
D_TESTS_FAMILIES(D_TESTS_REAL, tanh)
D_TESTS_FAMILIES(D_TESTS_REAL, asinh)
D_TESTS_FAMILIES(D_TESTS_REAL, acosh)
D_TESTS_FAMILIES(D_TESTS_REAL, atanh)
D_TESTS_FAMILIES(D_TESTS_REAL_2, pow)
D_TESTS_FAMILIES(D_TESTS_REAL_2, atan2)
D_TESTS_FAMILIES(D_TESTS_REAL_2, hypot)
D_TESTS_FAMILIES(D_TESTS_REAL_2, fmod)
D_TESTS_FAMILIES(D_TESTS_REAL_2, remainder)

D_TESTS_FAMILIES(D_TESTS_COMPLEX, exp)
D_TESTS_FAMILIES(D_TESTS_COMPLEX, log)
D_TESTS_FAMILIES(D_TESTS_COMPLEX, sqrt)
D_TESTS_FAMILIES(D_TESTS_COMPLEX, sin)
D_TESTS_FAMILIES(D_TESTS_COMPLEX, cos)
D_TESTS_FAMILIES(D_TESTS_COMPLEX, tan)
D_TESTS_FAMILIES(D_TESTS_COMPLEX, asin)
D_TESTS_FAMILIES(D_TESTS_COMPLEX, acos)
D_TESTS_FAMILIES(D_TESTS_COMPLEX, atan)
D_TESTS_FAMILIES(D_TESTS_COMPLEX, sinh)
D_TESTS_FAMILIES(D_TESTS_COMPLEX, cosh)
D_TESTS_FAMILIES(D_TESTS_COMPLEX, tanh)
D_TESTS_FAMILIES(D_TESTS_COMPLEX, asinh)
D_TESTS_FAMILIES(D_TESTS_COMPLEX, acosh)
D_TESTS_FAMILIES(D_TESTS_COMPLEX, atanh)
D_TESTS_FAMILIES(D_TESTS_COMPLEX, exp2)
D_TESTS_FAMILIES(D_TESTS_COMPLEX, log2)
D_TESTS_FAMILIES(D_TESTS_COMPLEX, log10)
D_TESTS_FAMILIES(D_TESTS_COMPLEX, log1p)
D_TESTS_FAMILIES(D_TESTS_COMPLEX, expm1)
D_TESTS_FAMILIES(D_TESTS_COMPLEX_MUL, mul)
D_TESTS_FAMILIES(D_TESTS_COMPLEX_DIV, div)
D_TESTS_FAMILIES(D_TESTS_COMPLEX_POW, pow)
D_TESTS_FAMILIES(D_TESTS_COMPLEX_TO_REAL, abs)
D_TESTS_FAMILIES(D_TESTS_COMPLEX_TO_REAL, arg)

D_TESTS_FAMILIES(D_TESTS_QUATERNION_MULTIPLY, multiply)
D_TESTS_FAMILIES(D_TESTS_QUATERNION_INVERSE, inverse)
D_TESTS_FAMILIES(D_TESTS_QUATERNION_DIVIDE, divide)
D_TESTS_FAMILIES(D_TESTS_QUATERNION_LEFT_DIVIDE, left_divide)
D_TESTS_FAMILIES(D_TESTS_QUATERNION_ROTATE, rotate)
D_TESTS_FAMILIES(D_TESTS_QUATERNION_TO_MATRIX3, to_matrix3)
D_TESTS_FAMILIES(D_TESTS_QUATERNION_NORM, norm)
D_TESTS_FAMILIES(D_TESTS_QUATERNION_NORMALIZE, normalize)
D_TESTS_FAMILIES(D_TESTS_QUATERNION_FROM_MATRIX3, from_matrix3)
D_TESTS_FAMILIES(D_TESTS_QUATERNION_FROM_TWO_VECTORS, from_two_vectors)
D_TESTS_FAMILIES(D_TESTS_QUATERNION_NLERP, nlerp)
D_TESTS_FAMILIES(D_TESTS_QUATERNION_SLERP, slerp)
D_TESTS_FAMILIES(D_TESTS_QUATERNION_EXP, exp)
D_TESTS_FAMILIES(D_TESTS_QUATERNION_LOG, log)
D_TESTS_FAMILIES(D_TESTS_QUATERNION_SQRT, sqrt)
D_TESTS_FAMILIES(D_TESTS_QUATERNION_POW, pow)


//==============================================================================
// 2.  THE TABLE
//==============================================================================

// D_TESTS_WHOLE
//   constant: the reach of a row whose second set covers the whole range.
#define D_TESTS_WHOLE  (DBL_MAX_EXP + DBL_MANT_DIG)

// how a row's arguments are drawn
enum dj_tests_kind
{
    D_TESTS_ALONE,   // each value alone
    D_TESTS_UNITS,   // two unit quaternions, and a value from 0 to 1
    D_TESTS_MATRIX,  // a unit quaternion's matrix
    D_TESTS_POWERS   // near 1 each value alone; over the reach a base of
                     // modulus 1, and an exponent whose imaginary part, a
                     // complex one's, is near 1
};

// dj_tests_row
//   struct: a function, its name and bodies, how many values it takes and
// gives, its second set's reach - exponents from -reach to reach - and how its
// arguments are drawn; and what its results fold into where long double has 113
// bits, near 1 and over the reach, for float and for double.
struct dj_tests_row
{
    const char*        name;
    d_tests_body       body[2];
    int                n_in;
    int                n_out;
    int                reach;
    enum dj_tests_kind kind;
    uint32_t           sums[2][2];
};

// D_TESTS_ROW
//   macro: a function's row, without double's body where it has none.
#if D_MATH_DBL_EVAL_WIDE
    #define D_TESTS_DOUBLE(fn)  NULL
#else
    #define D_TESTS_DOUBLE(fn)  d_tests_##fn##_dbl
#endif

#define D_TESTS_ROW(fn, n_in, n_out, reach, kind, a, b, c, d)                  \
    { #fn, { d_tests_##fn##_f, D_TESTS_DOUBLE(fn) }, (n_in), (n_out),          \
      (reach), (kind), { { a, b }, { c, d } } }

static const struct dj_tests_row g_rows[] =
{
    D_TESTS_ROW(exp, 1, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x53eb2606u, 0xe185590cu, 0xc6f977b5u, 0xcfc30d62u),
    D_TESTS_ROW(exp2, 1, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x0de78fadu, 0xa37ee968u, 0xa4e2bcf3u, 0x46e1184eu),
    D_TESTS_ROW(expm1, 1, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xe1f268fbu, 0x460ee621u, 0x8bd8a9b3u, 0xa9febc28u),
    D_TESTS_ROW(log, 1, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x712c8bc9u, 0x5b86ef0bu, 0x9a15ac72u, 0x1a319f85u),
    D_TESTS_ROW(log2, 1, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x27d45071u, 0x4770e842u, 0x716b4c60u, 0xbee3ec1cu),
    D_TESTS_ROW(log10, 1, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x4087ca76u, 0x0c4c14f3u, 0x93843800u, 0x092eccd4u),
    D_TESTS_ROW(log1p, 1, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x539bd1c4u, 0x44237886u, 0x18280c7eu, 0xca73c96au),
    D_TESTS_ROW(sqrt, 1, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x81215238u, 0x0bf13bd0u, 0x5c74496eu, 0xa99f9b08u),
    D_TESTS_ROW(cbrt, 1, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xb89a1e59u, 0x662ef7e4u, 0x16d6608eu, 0x7896748au),
    D_TESTS_ROW(sin, 1, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x7364a36cu, 0xa51aea85u, 0xf1690c13u, 0x193b439fu),
    D_TESTS_ROW(cos, 1, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xf67b46aeu, 0x2ee5abfbu, 0xe723b286u, 0xcda154b3u),
    D_TESTS_ROW(tan, 1, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xfd65ed79u, 0xeeb3393du, 0x8c436540u, 0x6ba9f5a3u),
    D_TESTS_ROW(asin, 1, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xc4b0e68au, 0xff216257u, 0x86b557d0u, 0x6f5f44dcu),
    D_TESTS_ROW(acos, 1, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x44518931u, 0x88d81862u, 0x90518ff1u, 0x1b7b1804u),
    D_TESTS_ROW(atan, 1, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x86f24c03u, 0x03c32f4bu, 0x7b26694cu, 0xbe55894fu),
    D_TESTS_ROW(sinh, 1, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xe3a0c4b1u, 0xfbcbba88u, 0xa084ffecu, 0x11c4c28cu),
    D_TESTS_ROW(cosh, 1, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xc40f0fa5u, 0xdc053cf0u, 0x699749d2u, 0xbf49088eu),
    D_TESTS_ROW(tanh, 1, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x9f0ff0eeu, 0xe117c1ecu, 0x07d76f18u, 0x08236b54u),
    D_TESTS_ROW(asinh, 1, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x39c0d5e5u, 0xe55a8d39u, 0xeca45b0cu, 0x40ea3f6bu),
    D_TESTS_ROW(acosh, 1, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xa312db17u, 0x2545ce92u, 0x1d90d720u, 0xd054b007u),
    D_TESTS_ROW(atanh, 1, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xbf15f6d7u, 0xe17eebedu, 0xa7aea8cbu, 0x10d27eabu),
    D_TESTS_ROW(pow, 2, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x8c2f7a4au, 0x7b5d1083u, 0x0de91b55u, 0x2183ce0fu),
    D_TESTS_ROW(atan2, 2, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x64ead7e6u, 0xc9514856u, 0xbfade5a0u, 0x22e2cc0cu),
    D_TESTS_ROW(hypot, 2, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x6c398bfau, 0x7c58a30fu, 0xea3ca095u, 0x48ee295du),
    D_TESTS_ROW(fmod, 2, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x81b332c1u, 0x22ec8f69u, 0xb95c71bdu, 0x4a3e931cu),
    D_TESTS_ROW(remainder, 2, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x34344075u, 0x59fa6981u, 0x952e1ad6u, 0x26c541a5u),
    D_TESTS_ROW(complex_exp, 2, 2, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x79bbe167u, 0x4fcaf1cdu, 0x73e62c83u, 0xec790cd7u),
    D_TESTS_ROW(complex_log, 2, 2, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x256dbb6cu, 0xba09a00du, 0x6ebf3c4eu, 0x3b4592f7u),
    D_TESTS_ROW(complex_sqrt, 2, 2, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xe344e2efu, 0xae832795u, 0xbf926987u, 0x4b0d7d96u),
    D_TESTS_ROW(complex_sin, 2, 2, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x66f79174u, 0x2aedfa12u, 0xfa51859cu, 0x6ff9ddfcu),
    D_TESTS_ROW(complex_cos, 2, 2, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x94851ccbu, 0x85ee5e6eu, 0xc0931238u, 0xc8480b58u),
    D_TESTS_ROW(complex_tan, 2, 2, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xf447efceu, 0x504b9e49u, 0xf0728909u, 0x59821150u),
    D_TESTS_ROW(complex_asin, 2, 2, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xc5d33eb9u, 0xaf372dd5u, 0xaa68393au, 0x9ae4d4a5u),
    D_TESTS_ROW(complex_acos, 2, 2, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xea4d607au, 0x90ed0965u, 0xfbf71429u, 0xe39c8a74u),
    D_TESTS_ROW(complex_atan, 2, 2, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xe3073ebcu, 0xcb3b75f7u, 0x5d74731eu, 0xfcb95fccu),
    D_TESTS_ROW(complex_sinh, 2, 2, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xa2512f30u, 0x81371dbeu, 0x7540d692u, 0xe66b8492u),
    D_TESTS_ROW(complex_cosh, 2, 2, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x4d2459c6u, 0xe7d23439u, 0x5653e128u, 0x0bd65654u),
    D_TESTS_ROW(complex_tanh, 2, 2, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x4f7f6a47u, 0x863177e8u, 0xf536fa77u, 0x8d654aadu),
    D_TESTS_ROW(complex_asinh, 2, 2, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x7d6f2a6fu, 0x4293670fu, 0x8751ba79u, 0xdb497100u),
    D_TESTS_ROW(complex_acosh, 2, 2, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x85b3740fu, 0x0faabc7au, 0x0a684f16u, 0xc88ac868u),
    D_TESTS_ROW(complex_atanh, 2, 2, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x2bd39546u, 0xce00bf97u, 0x6e8b1b4fu, 0xd38122dbu),
    D_TESTS_ROW(complex_exp2, 2, 2, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xee1608f7u, 0x83c104f4u, 0x639eb956u, 0x32f387dcu),
    D_TESTS_ROW(complex_log2, 2, 2, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x694fc5b4u, 0x959291b8u, 0x6126171fu, 0xdb38b2e3u),
    D_TESTS_ROW(complex_log10, 2, 2, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x010d2652u, 0x69289cf0u, 0x3b7fe44bu, 0x78f75a6eu),
    D_TESTS_ROW(complex_log1p, 2, 2, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xab836fc5u, 0xeff76113u, 0x59d9da76u, 0x08407cbfu),
    D_TESTS_ROW(complex_expm1, 2, 2, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xb59027ceu, 0x39b75e52u, 0x5ff96ceeu, 0x50d585b9u),
    D_TESTS_ROW(complex_mul, 4, 2, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x064b5806u, 0x0ee1d2afu, 0xe162f31au, 0xd6707763u),
    D_TESTS_ROW(complex_div, 4, 2, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x4d276025u, 0x44018b86u, 0x5de00c92u, 0x7e3c3bc2u),
    D_TESTS_ROW(complex_pow, 4, 2, 30, D_TESTS_POWERS,
                0xaf15039au, 0x9a02073au, 0xab6c6ae3u, 0xea74fe93u),
    D_TESTS_ROW(complex_abs, 2, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xd07082dau, 0xa5524711u, 0xfd74440du, 0x515c7fe4u),
    D_TESTS_ROW(complex_arg, 2, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x2bb8a296u, 0xc7c4c245u, 0x2bb784b6u, 0xe15edcdbu),
    D_TESTS_ROW(quaternion_multiply, 8, 4, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xbc9f4e2eu, 0x0432f74fu, 0x4971f602u, 0xe5e253d7u),
    D_TESTS_ROW(quaternion_inverse, 4, 4, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x20e91e78u, 0x53c2a35fu, 0x7d671f6eu, 0x344292bcu),
    D_TESTS_ROW(quaternion_divide, 8, 4, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x9b163b9eu, 0x9802b2c0u, 0x5af482d6u, 0x8031f59fu),
    D_TESTS_ROW(quaternion_left_divide, 8, 4, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xf4a5ccf2u, 0x6e721adbu, 0xab35bf13u, 0xd68e8a10u),
    D_TESTS_ROW(quaternion_rotate, 7, 3, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x5dcd6138u, 0xa3c840e1u, 0xb396f803u, 0xfaa4909eu),
    D_TESTS_ROW(quaternion_to_matrix3, 4, 9, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xa2f91d53u, 0x25096d63u, 0x0dbcc167u, 0xfdf15ce5u),
    D_TESTS_ROW(quaternion_norm, 4, 1, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x483b4099u, 0x6b959e5eu, 0xc2362b10u, 0x7ac66217u),
    D_TESTS_ROW(quaternion_normalize, 4, 4, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xd1794743u, 0x0e6c1876u, 0x00c9a2b3u, 0xa27ca5bdu),
    D_TESTS_ROW(quaternion_from_matrix3, 9, 4, 10, D_TESTS_MATRIX,
                0x166261e6u, 0xf6e6f307u, 0xbdf7ddb3u, 0xc7570083u),
    D_TESTS_ROW(quaternion_from_two_vectors, 8, 4, 200, D_TESTS_ALONE,
                0xe6978041u, 0x1cf67d19u, 0x81a98d18u, 0xfca97bd7u),
    D_TESTS_ROW(quaternion_nlerp, 9, 4, 10, D_TESTS_UNITS,
                0x1d28eb06u, 0xa29724beu, 0xc79a5d5du, 0x435ee620u),
    D_TESTS_ROW(quaternion_slerp, 9, 4, 10, D_TESTS_UNITS,
                0xffd3042eu, 0xf048e751u, 0x415e6f48u, 0xb45c4e07u),
    D_TESTS_ROW(quaternion_exp, 4, 4, 20, D_TESTS_ALONE,
                0x4c4183cfu, 0xb7bcffc6u, 0x8142d0f2u, 0x62794ad8u),
    D_TESTS_ROW(quaternion_log, 4, 4, D_TESTS_WHOLE, D_TESTS_ALONE,
                0xe6d79149u, 0x87b93968u, 0x1ece2f12u, 0xfcd7f569u),
    D_TESTS_ROW(quaternion_sqrt, 4, 4, D_TESTS_WHOLE, D_TESTS_ALONE,
                0x831f08b7u, 0xb2ea4a05u, 0x5b2eb1f7u, 0x22b48bafu),
    D_TESTS_ROW(quaternion_pow, 5, 4, 30, D_TESTS_POWERS,
                0xc841dd31u, 0xdbee571du, 0x3cb3f63au, 0x45f08090u)
};


//==============================================================================
// 3.  THE CHECK
//==============================================================================

// d_tests_fold
//   _sum with _value's bits folded in, the sign's half first, a byte at a time
// from the last, by Fowler, Noll and Vo's hash (FNV-1a), whose words have 32
// bits; every NaN as one.
static uint32_t
d_tests_fold(
    uint32_t _sum,
    double   _value
)
{
    const double one     = 1.0;
    uint32_t     sum     = _sum;
    uint32_t     word[2] = { 0u, 0u };
    int          last    = 0;
    int          i       = 0;
    int          k       = 0;

    // which half of a double comes last in memory: 1's sign half is not 0
    memcpy(word, &one, sizeof(word));
    last = (word[1] != 0u) ? 1 : 0;
    memcpy(word, &_value, sizeof(word));

    // a NaN's payload is the target's own
    if (_value != _value)
    {
        word[last]     = 0x7FF80000u;
        word[1 - last] = 0u;
    }

    for (i = 0; i < 2; ++i)
    {
        const uint32_t half = word[(i == 0) ? last : (1 - last)];

        for (k = 0; k < 32; k += 8)
        {
            sum = (uint32_t)((sum ^ ((half >> k) & 0xFFu)) * 16777619u);
        }
    }

    return sum;
}

// d_tests_scaled
//   (1 + _k 2^-52) 2^_e, _k below 2^52, exact where that is a double, and
// rounded once where it is subnormal.
static double
d_tests_scaled(
    long double _k,
    int         _e
)
{
    const double    m     = 1.0 + ((double)_k * d_internal_math_pow2_dbl(-52));
    const int       e     = (_e < -1000) ? -1000 : _e;
    // stored, so that a 32-bit x87 keeps no more of it than a double has
    volatile double value = (m * d_internal_math_pow2_dbl(e)) *
                            d_internal_math_pow2_dbl(_e - e);

    return value;
}

// d_tests_near
//   a value near 1: of eight, three from -1 to 1, three with magnitudes from 1
// to 16, one from 2^-30 to 2^10 and one a whole number up to 4.
static double
d_tests_near(void)
{
    const unsigned long way   = d_tests_below(8u);
    double              value = 0.0;

    if (way < 3u)
    {
        value = (double)d_tests_top(53) * d_internal_math_pow2_dbl(-53);
    }
    else if (way < 6u)
    {
        const long double k = d_tests_top(52);

        value = d_tests_scaled(k, (int)d_tests_below(4u));
    }
    else if (way < 7u)
    {
        const long double k = d_tests_top(52);

        value = d_tests_scaled(k, (int)d_tests_below(40u) - 30);
    }
    else
    {
        value = (double)d_tests_below(5u);
    }

    return (d_tests_bit() != 0u) ? -value : value;
}

// d_tests_far
//   a value of either sign whose exponent is from -_reach to _reach, or as far
// as _family has: 0 for float, 1 for double.
static double
d_tests_far(
    int _reach,
    int _family
)
{
    const int         least = (_family == 0) ? -149 : -1074;
    const int         most  = (_family == 0) ? 127 : 1023;
    const int         from  = (-_reach < least) ? least : -_reach;
    const int         to    = (_reach > most) ? most : _reach;
    const long double k     = d_tests_top(52);
    const int         e     = from +
                              (int)d_tests_below((unsigned long)(to - from) +
                                                 1u);
    const double      value = d_tests_scaled(k, e);

    return (d_tests_bit() != 0u) ? -value : value;
}

// d_tests_arguments
//   draws a call's arguments into _in, each a value of the family.
static void
d_tests_arguments(
    double*                    _in,
    const struct dj_tests_row* _row,
    int                        _family,
    int                        _set
)
{
    double unit[D_TESTS_MOST] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
                                  0.0 };
    int    i                  = 0;

    for (i = 0; i < _row->n_in; ++i)
    {
        _in[i] = (_set == 0) ? d_tests_near()
                             : d_tests_far(_row->reach, _family);
    }

    // a unit quaternion from the first four
    if ( (_row->kind == D_TESTS_UNITS) ||
         (_row->kind == D_TESTS_MATRIX) )
    {
        d_internal_quaternion_normalize_pure_dbl(unit, _in);
        memcpy(_in, unit, 4u * sizeof(_in[0]));
    }

    // a base of modulus 1, complex or a quaternion's
    if ( (_row->kind == D_TESTS_POWERS) &&
         (_set == 1) )
    {
        const size_t n = (_row->n_in == 5) ? 4u : 2u;

        memcpy(unit + 4, _in, n * sizeof(_in[0]));
        d_internal_quaternion_normalize_pure_dbl(unit, unit + 4);
        memcpy(_in, unit, n * sizeof(_in[0]));
        _in[3] = (n == 2u) ? d_tests_near() : _in[3];
    }

    // another from the next, and how far from one to the other
    if (_row->kind == D_TESTS_UNITS)
    {
        d_internal_quaternion_normalize_pure_dbl(unit, _in + 4);
        memcpy(_in + 4, unit, 4u * sizeof(_in[0]));
        _in[8] = (double)d_tests_top(20) * d_internal_math_pow2_dbl(-20);
    }

    // the first's matrix
    if (_row->kind == D_TESTS_MATRIX)
    {
        d_quaternion_to_matrix3_dbl(unit, _in);
        memcpy(_in, unit, 9u * sizeof(_in[0]));
    }

    // the family's own values
    if (_family == 0)
    {
        for (i = 0; i < _row->n_in; ++i)
        {
            const float value = (float)_in[i];

            _in[i] = (double)value;
        }
    }

    return;
}

// d_tests_sum
//   what one function's results fold into for a family and a set, 0 near 1 and
// 1 over its reach; and, where _trace, every call printed. The numbers start
// from the function's name, so that no row's depend on another's.
static uint32_t
d_tests_sum(
    const struct dj_tests_row* _row,
    int                        _family,
    int                        _set,
    bool                       _trace
)
{
    uint32_t    sum   = 2166136261u;
    uint32_t    start = 2166136261u;
    const char* c     = _row->name;
    int         i     = 0;
    int         k     = 0;

    for (c = _row->name; *c != '\0'; ++c)
    {
        start = (uint32_t)((start ^ (uint32_t)(unsigned char)*c) * 16777619u);
    }

    d_tests_seed(start, (uint32_t)((2 * _family) + _set + 1));

    // the generator's first words are near its seed's
    for (i = 0; i < 16; ++i)
    {
        (void)d_tests_step();
    }

    for (i = 0; i < D_TESTS_DRAWS; ++i)
    {
        double in[D_TESTS_MOST]  = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
                                     0.0 };
        double out[D_TESTS_MOST] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0,
                                     0.0 };

        d_tests_arguments(in, _row, _family, _set);
        _row->body[_family](in, out);

        for (k = 0; k < _row->n_out; ++k)
        {
            sum = d_tests_fold(sum, out[k]);
        }

        if (_trace)
        {
            printf("%s", (_family == 0) ? "float " : "double");

            for (k = 0; k < _row->n_in; ++k)
            {
                printf(" %.17g", in[k]);
            }

            printf(" ->");

            for (k = 0; k < _row->n_out; ++k)
            {
                printf(" %.17g", out[k]);
            }

            printf("\n");
        }
    }

    return sum;
}

int
main(int _argc, char** _argv)
{
    static const char* const families[2] = { "float", "double" };
    static const char* const sets[2]     = { "near 1", "over its reach" };
    const bool   table = ( (_argc > 1) &&
                           (strcmp(_argv[1], "table") == 0) );
    const char*  trace = ( (_argc > 2) &&
                           (strcmp(_argv[1], "trace") == 0) ) ? _argv[2] : NULL;
    size_t       r     = 0u;
    int          f     = 0;
    int          s     = 0;

    for (r = 0u; r < (sizeof(g_rows) / sizeof(g_rows[0])); ++r)
    {
        const struct dj_tests_row* row        = &g_rows[r];
        uint32_t                   sums[2][2] = { { 0u, 0u }, { 0u, 0u } };

        // one function's calls
        if ( (trace != NULL) &&
             (strcmp(trace, row->name) != 0) )
        {
            continue;
        }

        for (f = 0; f < 2; ++f)
        {
            // none where double is evaluated wider
            if (row->body[f] == NULL)
            {
                continue;
            }

            for (s = 0; s < 2; ++s)
            {
                sums[f][s] = d_tests_sum(row, f, s, (trace != NULL));
                ++g_checks;

                if ( (sums[f][s] == row->sums[f][s]) ||
                     (table) )
                {
                    continue;
                }

                ++g_failures;
                printf("  FAIL %s, %s, %s: 0x%08lx, not 0x%08lx\n", row->name,
                       families[f], sets[s], (unsigned long)sums[f][s],
                       (unsigned long)row->sums[f][s]);
            }
        }

        if (table)
        {
            printf("%s 0x%08lxu 0x%08lxu 0x%08lxu 0x%08lxu\n", row->name,
                   (unsigned long)sums[0][0], (unsigned long)sums[0][1],
                   (unsigned long)sums[1][0], (unsigned long)sums[1][1]);
        }
    }

    printf("t_long_double: %ld checks, %ld failures\n", g_checks, g_failures);

    return (g_failures == 0) ? 0 : 1;
}
