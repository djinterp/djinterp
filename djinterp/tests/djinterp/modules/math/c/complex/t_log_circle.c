/*******************************************************************************
* djinterp [math]                                                 t_log_circle.c
*
*   Conformance harness for complex_number.h's logarithm beside the unit circle,
* in all three families and both bodies. There log |z| is about
* (|z|^2 - 1) / 2, which is what is left when the squares of z's parts cancel
* against 1: down to 2^-85, from parts of 24, 53 or 64 bits.
*   At each point the exact |z|^2 - 1 is formed here in 256-bit integers
* (wide.h), and log |z| = v/2 - v^2/4, v that value, is taken from it in long
* double. The points are pairs of the family's values that lie as near the
* circle as they can, or up to two steps off it, the lesser part from one half
* down to 2^-24, both ways round and of every sign. Each body's real part is
* within the bound that complex_number.h gives it: 1 step for float's and
* double's pure body, 2 for long double's, 3 for the library one; and a step
* more for the value here, where it has no more bits than the family's.
*
*   Build (from the repo root), at any language level from C99:
*     export CPATH="$(python3 scripts/ci/re_std_root.py --include)"
*     cc -std=c99 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinc             \
*        tests/djinterp/modules/math/c/complex/t_log_circle.c -o t_log_circle  \
*        -lm
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/math/c/complex/t_log_circle.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
// std
#include <float.h>  // the families' digits and EPSILON
#include <stdio.h>  // printf
// djinterp
// unit under test
#include "../../../../../../inc/djinterp/modules/math/c/complex/complex_number.h"
// the exact reference
#include "../../../../../../inc/djinterp/modules/math/c/number/wide.h"

static long          g_checks   = 0;
static long          g_failures = 0;
static unsigned long g_state    = 2718281u;

/**
 * @brief Counts a check, and reports one of the first failures.
 *
 * @param[in] _got    the value.
 * @param[in] _want   the one expected.
 * @param[in] _bound  how far they may be apart.
 * @param[in] _what   what is checked.
 */
static void
d_tests_within(
    long double _got,
    long double _want,
    long double _bound,
    const char* _what
)
{
    const long double apart = (_got > _want) ? (_got - _want)
                                             : (_want - _got);

    ++g_checks;

    // a NaN is within nothing
    if (!(apart <= _bound))
    {
        ++g_failures;

        if (g_failures <= 40)
        {
            printf("  FAIL %s: %.21Lg, not %.21Lg\n", _what, _got, _want);
        }
    }

    return;
}

/**
 * @brief 31 random bits.
 *
 * @return the bits.
 */
static unsigned long
d_tests_random(void)
{
    g_state = ((g_state * 1103515245u) + 12345u) & 0xFFFFFFFFu;

    return g_state >> 1;
}

/**
 * @brief 2^_k as a long double.
 *
 * @param[in] _k  the exponent.
 * @return the power.
 */
static long double
d_tests_power(
    int _k
)
{
    long double result = 1.0L;
    int         left   = (_k < 0) ? -_k : _k;

    for (; left > 0; --left)
    {
        result = (_k < 0) ? (result / 2.0L) : (result * 2.0L);
    }

    return result;
}

/**
 * @brief log |z| of a point beside the unit circle, from the exact
 *        |z|^2 - 1.
 *
 * @param[in] _x     the greater part, in [1/2, 1].
 * @param[in] _y     the lesser, in (0, 1).
 * @param[in] _bits  a scale at which both are whole: they are multiples of
 *                   2^-_bits, at most 96.
 * @return the logarithm.
 */
static long double
d_tests_log_modulus(
    long double _x,
    long double _y,
    int         _bits
)
{
    // each part in words of 32 bits, whole numbers of 2^-_bits: head 2^-32,
    // and of what is left high 2^(32 - _bits) and low 2^-_bits
    const long double part[2] = { _x, _y };
    struct dj_math_wide scale = d_math_wide_from_umax(1u);
    struct dj_math_wide sum   = d_math_wide_from_umax(0u);
    struct dj_math_wide one   = d_math_wide_from_umax(1u);
    long double         v     = 0.0L;
    int                 i     = 0;

    for (i = 32; i < _bits; ++i)
    {
        (void)d_math_wide_add(&scale, scale, scale);
    }
    for (i = 0; i < (2 * _bits); ++i)
    {
        (void)d_math_wide_add(&one, one, one);
    }

    for (i = 0; i < 2; ++i)
    {
        const dj_math_umax  head = (dj_math_umax)(part[i] * d_tests_power(32));
        const long double   rest =
            (part[i] - ((long double)head * d_tests_power(-32))) *
            d_tests_power(_bits);
        const dj_math_umax  high =
            (dj_math_umax)(rest / d_tests_power(32));
        const dj_math_umax  low  =
            (dj_math_umax)(rest - ((long double)high * d_tests_power(32)));
        struct dj_math_wide word = d_math_wide_from_umax(1u);
        struct dj_math_wide a    = d_math_wide_from_umax(head);
        struct dj_math_wide b    = d_math_wide_from_umax(high);
        int                 k    = 0;

        for (k = 0; k < 32; ++k)
        {
            (void)d_math_wide_add(&word, word, word);
        }

        (void)d_math_wide_mul(&a, a, scale);
        (void)d_math_wide_mul(&b, b, word);
        (void)d_math_wide_add(&a, a, b);
        (void)d_math_wide_add(&a, a, d_math_wide_from_umax(low));
        (void)d_math_wide_mul(&a, a, a);
        (void)d_math_wide_add(&sum, sum, a);
    }

    (void)d_math_wide_sub(&sum, sum, one);
    v = d_math_wide_to_ld(sum, NULL) * d_tests_power(-2 * _bits);

    return (v / 2.0L) - ((v * v) / 4.0L);
}

// one family: T its type, S its tag, P its precision, EPS its EPSILON and PURE
// the bound of its pure body, in steps
#define D_TESTS_LOG_FAMILY(T, S, P, EPS, PURE)                                 \
static void                                                                    \
d_tests_log_point_##S(T _x, T _y, long double _want)                           \
{                                                                              \
    /* the value here has bits to spare, or a step of its own */               \
    const long double own  = ((P) + 2 <= LDBL_MANT_DIG) ? 0.0L : 1.0L;         \
    const long double size = (_want < 0.0L) ? -_want : _want;                  \
    const long double step = size * (long double)(EPS);                        \
    int               way  = 0;                                                \
                                                                               \
    /* both ways round, and of every sign */                                   \
    for (way = 0; way < 8; ++way)                                              \
    {                                                                          \
        const T x = ((way & 1) != 0) ? -_x : _x;                               \
        const T y = ((way & 2) != 0) ? -_y : _y;                               \
        const struct dj_complex_##S z = {                                      \
            { ((way & 4) != 0) ? y : x, ((way & 4) != 0) ? x : y }             \
        };                                                                     \
                                                                               \
        d_tests_within(                                                        \
            (long double)d_internal_complex_log_pure_##S(z).part[0], _want,    \
            step * ((PURE) + own), #S " log beside the circle, pure");         \
        d_tests_within(                                                        \
            (long double)d_internal_complex_log_lib_##S(z).part[0], _want,     \
            step * (3.0L + own), #S " log beside the circle, library");        \
    }                                                                          \
                                                                               \
    return;                                                                    \
}                                                                              \
                                                                               \
static void                                                                    \
d_tests_log_##S(void)                                                          \
{                                                                              \
    int trial = 0;                                                             \
                                                                               \
    for (trial = 0; trial < 20000; ++trial)                                    \
    {                                                                          \
        /* the lesser part, in [2^-(k + 1), 2^-k) */                           \
        const int   k = 1 + (trial % 24);                                      \
        T           y = (T)d_tests_random();                                   \
        T           x = (T)0;                                                  \
        long double w = 0.0L;                                                  \
        int         j = 0;                                                     \
                                                                               \
        y = (y * (T)d_tests_power(-31)) + (T)d_tests_random();                 \
        y = (y * (T)d_tests_power(-31)) + (T)1;                                \
        y = y * (T)d_tests_power(-1 - k);                                      \
        x = d_math_sqrt_##S(((T)1 - y) * ((T)1 + y));                          \
                                                                               \
        /* the nearest pair, and a step or two to either side */               \
        for (j = (trial % 5) - 2; j != 0; j += (j < 0) ? 1 : -1)               \
        {                                                                      \
            x = (j < 0) ? (x - ((EPS) / (T)2)) : (x + ((EPS) / (T)2));         \
        }                                                                      \
                                                                               \
        /* 0 is every body's 0 */                                              \
        w = d_tests_log_modulus((long double)x, (long double)y,                \
                                (((P) + k) < 32) ? 32 : ((P) + k));            \
        d_tests_log_point_##S(x, y, w);                                        \
    }                                                                          \
                                                                               \
    return;                                                                    \
}

D_TESTS_LOG_FAMILY(float,       f,    FLT_MANT_DIG,  FLT_EPSILON,  1.0L)
D_TESTS_LOG_FAMILY(double,      dbl,  DBL_MANT_DIG,  DBL_EPSILON,  1.0L)
D_TESTS_LOG_FAMILY(long double, ldbl, LDBL_MANT_DIG, LDBL_EPSILON, 2.0L)

int
main(void)
{
    d_tests_log_f();
    d_tests_log_dbl();

    // the exact squares of a wider long double, binary128, pass 256 bits
    if (LDBL_MANT_DIG <= 64)
    {
        d_tests_log_ldbl();
    }

    printf("t_log_circle: %ld checks, %ld failures\n", g_checks, g_failures);

    return (g_failures == 0) ? 0 : 1;
}
