/*******************************************************************************
* djinterp [math]                                              t_big_functions.c
*
*   Conformance harness for the C core's last phase: a function whose pair of
* long doubles leaves in doubt which of two values is the nearer is worked out
* again in 256 bits, and rounded once from those (S816 to S818).
*   Three things are held to it. The 256 bits themselves: every real, complex
* and quaternion function at a hundred arguments from math_tests_random.h, all
* bits folded into one number for each function, which must be the one it
* keeps - so they are the same whatever long double is, with a fused multiply-
* add or without. Then the pure functions of all three families against the
* 256-bit value rounded, call by call, at the same draws and at 1/2, 1, pi/2 and
* the like and their neighbours, where a reduction turns: whatever a pair
* decides by itself is what the 256 bits say; with the knob at never, which has
* no last phase, within one step of it. And the cases that no number of bits
* decides: products and quotients that are a midpoint, or beside one by a term
* 2^-200 or less of it, where the terms must tell; zeros that a quaternion's
* power and its slerp reach exactly; angles of a tiny quotient, which lie below
* it. And the ends of the range: the border of the subnormals, a power's turns
* past P bits and by the least value, infinite parts beside the largest. And the
* test that says whether a pair may be rounded as it is: no for a pair that its
* bound can take past a midpoint, and yes for one that it cannot (S843).
*
*   With the argument "table" it prints the numbers this build finds.
*
*   Build (from the repo root), at any language level from C99, and with
* -mlong-double-64 or -mlong-double-128 on x86-64, for another long double, or
* -DD_CFG_MATH_LAST_PHASE=1 or 3 for another last phase:
*     cc -std=c99 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinc             \
*        tests/djinterp/modules/math/c/precision/t_big_functions.c             \
*        -o t_big_functions -lm
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/math/c/precision/t_big_functions.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.31
*******************************************************************************/
// std
#include <float.h>   // FLT_EPSILON, DBL_EPSILON, LDBL_EPSILON ...
#include <stdio.h>   // printf
#include <string.h>  // strcmp
// djinterp
// units under test
#include "../../../../../../inc/djinterp/modules/math/c/precision/big_functions.h"
#include "../../../../../../inc/djinterp/modules/math/c/quaternion/quaternion.h"
#include "../../../../../../inc/djinterp/modules/math/c/real/hyperbolic.h"
#include "../../../../../../inc/djinterp/modules/math/c/real/power.h"
#include "../../../../../../inc/djinterp/modules/math/c/real/trigonometric/tangent.h"
// re_std
#include "../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t
// tests
#include "../math_tests_random.h"  // d_tests_seed, d_tests_below ...

// D_TESTS_DRAWS
//   constant: how many times each function's 256 bits are folded, and each pure
// function is called.
#define D_TESTS_DRAWS  100

static long g_checks   = 0;
static long g_failures = 0;

// D_TESTS_EXPECT
//   macro: counts one check and, where _condition is false, a failure.
#define D_TESTS_EXPECT(_condition, _text)                                      \
    do                                                                         \
    {                                                                          \
        ++g_checks;                                                            \
                                                                               \
        if (!(_condition))                                                     \
        {                                                                      \
            ++g_failures;                                                      \
            printf("  FAIL line %d: %s\n", __LINE__, _text);                   \
        }                                                                      \
    }                                                                          \
    while (0)


//==============================================================================
// 1.  THE DRAWS
//==============================================================================

// d_tests_value
//   a value of either sign from 2^_least to 2^(_most + 1), 53 bits of it drawn,
// so that every long double holds it.
static long double
d_tests_value(
    int _least,
    int _most
)
{
    const long double k = d_tests_top(52);
    const int         e = _least +
                          (int)d_tests_below((unsigned long)(_most - _least) +
                                             1u);
    const long double v = (1.0L + (k * d_internal_math_pow2_ldbl(-52))) *
                          d_internal_math_pow2_ldbl(e);

    return (d_tests_bit() != 0u) ? -v : v;
}

// g_special
//   values where a reduction or a change of formula turns.
static const long double g_special[] =
{
    0.25L, 0.5L, 0.75L, 1.0L, 1.5L, 2.0L, 2.5L, 3.0L, 4.0L, 8.0L, 10.0L,
    0.693147180559945309417232121458176568L,
    0.707106781186547524400844362104849039L,
    0.785398163397448309615660845819875721L,
    1.414213562373095048801688724209698079L,
    1.570796326794896619231321691639751442L
};

// D_TESTS_BESIDE
//   constant: how many values lie beside them: each itself and its neighbours,
// of either sign.
#define D_TESTS_BESIDE  (6 * (int)(sizeof(g_special) / sizeof(g_special[0])))

// d_tests_start
//   starts the generator from a name, so that no function's draws depend on
// another's.
static void
d_tests_start(
    const char* _name
)
{
    uint32_t    start = 2166136261u;
    const char* c     = _name;
    int         i     = 0;

    for (c = _name; *c != '\0'; ++c)
    {
        start = (uint32_t)((start ^ (uint32_t)(unsigned char)*c) * 16777619u);
    }

    d_tests_seed(start, 1u);

    // the generator's first words are near its seed's
    for (i = 0; i < 16; ++i)
    {
        (void)d_tests_step();
    }

    return;
}


//==============================================================================
// 2.  THE BITS
//==============================================================================

// d_tests_fold
//   _sum with every bit of _w folded in: its sixteen limbs, its exponent and
// its sign, a byte at a time, by Fowler, Noll and Vo's hash (FNV-1a).
static uint32_t
d_tests_fold(
    uint32_t                        _sum,
    struct dj_internal_math_big_dbl _w
)
{
    // the exponent from 0, whatever a negative one's bits are
    const unsigned long e   = (unsigned long)(_w.exponent + 1048576);
    uint32_t            sum = _sum;
    int                 i   = 0;

    for (i = 0; i < 16; ++i)
    {
        sum = (uint32_t)((sum ^ (uint32_t)(_w.limb[i] & 0xFFu)) * 16777619u);
        sum = (uint32_t)((sum ^ (uint32_t)(_w.limb[i] >> 8)) * 16777619u);
    }

    for (i = 0; i < 24; i += 8)
    {
        sum = (uint32_t)((sum ^ (uint32_t)((e >> i) & 0xFFu)) * 16777619u);
    }

    return (uint32_t)((sum ^ (_w.negative ? 1u : 0u)) * 16777619u);
}

// dj_tests_bits
//   struct: a function's name, its number in its header's enum, and what its
// bits fold into.
struct dj_tests_bits
{
    const char* name;
    int         which;
    uint32_t    sum;
};

static const struct dj_tests_bits g_real[] =
{
    { "exp", D_INTERNAL_MATH_BIG_EXP, 0x069bc4d8u },
    { "exp2", D_INTERNAL_MATH_BIG_EXP2, 0xe56f455fu },
    { "expm1", D_INTERNAL_MATH_BIG_EXPM1, 0xb5972698u },
    { "log", D_INTERNAL_MATH_BIG_LOG, 0x636a1547u },
    { "log2", D_INTERNAL_MATH_BIG_LOG2, 0xe04632d4u },
    { "log10", D_INTERNAL_MATH_BIG_LOG10, 0x6d860ae9u },
    { "log1p", D_INTERNAL_MATH_BIG_LOG1P, 0x6fbdf893u },
    { "pow", D_INTERNAL_MATH_BIG_POW, 0x2eeec647u },
    { "sin", D_INTERNAL_MATH_BIG_SIN, 0xdb43350au },
    { "cos", D_INTERNAL_MATH_BIG_COS, 0xacf21014u },
    { "tan", D_INTERNAL_MATH_BIG_TAN, 0x5bee5920u },
    { "asin", D_INTERNAL_MATH_BIG_ASIN, 0x0dd76f57u },
    { "acos", D_INTERNAL_MATH_BIG_ACOS, 0xd855d4c1u },
    { "atan", D_INTERNAL_MATH_BIG_ATAN, 0x82506a7eu },
    { "atan2", D_INTERNAL_MATH_BIG_ATAN2, 0xe9409ed1u },
    { "sinh", D_INTERNAL_MATH_BIG_SINH, 0xbfdf9b83u },
    { "cosh", D_INTERNAL_MATH_BIG_COSH, 0x9c64cacfu },
    { "tanh", D_INTERNAL_MATH_BIG_TANH, 0xed8eebbeu },
    { "asinh", D_INTERNAL_MATH_BIG_ASINH, 0xf0db4d66u },
    { "acosh", D_INTERNAL_MATH_BIG_ACOSH, 0x58662598u },
    { "atanh", D_INTERNAL_MATH_BIG_ATANH, 0x40d07e68u }
};

static const struct dj_tests_bits g_complex[] =
{
    { "complex exp", D_INTERNAL_COMPLEX_BIG_EXP, 0x08a7e92du },
    { "complex log", D_INTERNAL_COMPLEX_BIG_LOG, 0x0d3aace9u },
    { "complex sqrt", D_INTERNAL_COMPLEX_BIG_SQRT, 0xb37ff3beu },
    { "complex sin", D_INTERNAL_COMPLEX_BIG_SIN, 0x5cb9a949u },
    { "complex cos", D_INTERNAL_COMPLEX_BIG_COS, 0xb6b432f6u },
    { "complex tan", D_INTERNAL_COMPLEX_BIG_TAN, 0x66100020u },
    { "complex asin", D_INTERNAL_COMPLEX_BIG_ASIN, 0x5ffee3a3u },
    { "complex acos", D_INTERNAL_COMPLEX_BIG_ACOS, 0xe63eae05u },
    { "complex atan", D_INTERNAL_COMPLEX_BIG_ATAN, 0xcc4e3dc9u },
    { "complex sinh", D_INTERNAL_COMPLEX_BIG_SINH, 0xaa1586c7u },
    { "complex cosh", D_INTERNAL_COMPLEX_BIG_COSH, 0x457c9800u },
    { "complex tanh", D_INTERNAL_COMPLEX_BIG_TANH, 0x813493bcu },
    { "complex asinh", D_INTERNAL_COMPLEX_BIG_ASINH, 0x3cae92d5u },
    { "complex acosh", D_INTERNAL_COMPLEX_BIG_ACOSH, 0xef977bd0u },
    { "complex atanh", D_INTERNAL_COMPLEX_BIG_ATANH, 0x358bfc66u },
    { "complex pow", D_INTERNAL_COMPLEX_BIG_POW, 0x9ead2af5u },
    { "complex exp2", D_INTERNAL_COMPLEX_BIG_EXP2, 0x1b29159au },
    { "complex log2", D_INTERNAL_COMPLEX_BIG_LOG2, 0x1c1d0d97u },
    { "complex log10", D_INTERNAL_COMPLEX_BIG_LOG10, 0x3603d3d0u },
    { "complex log1p", D_INTERNAL_COMPLEX_BIG_LOG1P, 0x97582919u },
    { "complex expm1", D_INTERNAL_COMPLEX_BIG_EXPM1, 0x459a91c6u }
};

static const struct dj_tests_bits g_quaternion[] =
{
    { "quaternion norm", D_INTERNAL_QUATERNION_BIG_NORM, 0x822078bbu },
    { "quaternion normalize", D_INTERNAL_QUATERNION_BIG_NORMALIZE,
      0x28edc735u },
    { "quaternion from_matrix3", D_INTERNAL_QUATERNION_BIG_FROM_MATRIX3,
      0x12b193a6u },
    { "quaternion from_two_vectors", D_INTERNAL_QUATERNION_BIG_FROM_TWO_VECTORS,
      0xb63ea02eu },
    { "quaternion from_axis", D_INTERNAL_QUATERNION_BIG_FROM_AXIS,
      0xa31eb5a5u },
    { "quaternion from_unit_axis", D_INTERNAL_QUATERNION_BIG_FROM_UNIT_AXIS,
      0xd8ed9312u },
    { "quaternion nlerp", D_INTERNAL_QUATERNION_BIG_NLERP, 0xd38e9d91u },
    { "quaternion slerp", D_INTERNAL_QUATERNION_BIG_SLERP, 0xf402d07cu },
    { "quaternion exp", D_INTERNAL_QUATERNION_BIG_EXP, 0x9281fbabu },
    { "quaternion log", D_INTERNAL_QUATERNION_BIG_LOG, 0x4ea8d2b9u },
    { "quaternion sqrt", D_INTERNAL_QUATERNION_BIG_SQRT, 0xd6419ddbu },
    { "quaternion pow", D_INTERNAL_QUATERNION_BIG_POW, 0x686b52dfu }
};

// d_tests_is_unit
//   whether the real function _which takes values from -1 to 1 alone.
static bool
d_tests_is_unit(
    enum dj_internal_math_big_function _which
)
{
    return ( (_which == D_INTERNAL_MATH_BIG_ASIN)  ||
             (_which == D_INTERNAL_MATH_BIG_ACOS)  ||
             (_which == D_INTERNAL_MATH_BIG_ATANH) );
}

// d_tests_in_domain
//   _x, or a value near it within the domain of the real function _which.
static long double
d_tests_in_domain(
    enum dj_internal_math_big_function _which,
    long double                        _x
)
{
    const long double x = _x;
    const long double a = (x < 0.0L) ? -x : x;

    // from -1 to 1, and atanh's infinities not among them
    if (d_tests_is_unit(_which))
    {
        const long double u = (a > 1.0L) ? (1.0L / x) : x;

        return ( (_which == D_INTERNAL_MATH_BIG_ATANH) &&
                 (a == 1.0L) )
                   ? (u / 2.0L)
                   : u;
    }

    switch (_which)
    {
        case D_INTERNAL_MATH_BIG_LOG:
        case D_INTERNAL_MATH_BIG_LOG2:
        case D_INTERNAL_MATH_BIG_LOG10:
        case D_INTERNAL_MATH_BIG_POW:
            return a;

        case D_INTERNAL_MATH_BIG_LOG1P:
            return (x > -1.0L) ? x : a;

        case D_INTERNAL_MATH_BIG_ACOSH:
            return (a >= 1.0L) ? a : (1.0L / d_internal_math_pow2_ldbl(-3));

        default:
            break;
    }

    return x;
}

// d_tests_real_argument
//   a drawn argument within the domain of the real function _which.
static long double
d_tests_real_argument(
    enum dj_internal_math_big_function _which
)
{
    return d_tests_in_domain(
        _which, d_tests_value(-40, d_tests_is_unit(_which) ? -1 : 8));
}

// d_tests_real_bits
//   what the bits of the real function _row fold into.
static uint32_t
d_tests_real_bits(
    const struct dj_tests_bits* _row
)
{
    const enum dj_internal_math_big_function which =
        (enum dj_internal_math_big_function)_row->which;
    uint32_t sum = 2166136261u;
    int      i   = 0;

    d_tests_start(_row->name);

    for (i = 0; i < D_TESTS_DRAWS; ++i)
    {
        const long double x = d_tests_real_argument(which);
        const long double y = d_tests_value(-8, 5);

        sum = d_tests_fold(sum, d_internal_math_big_value_ldbl(which, x, y));
    }

    return sum;
}

// d_tests_complex_bits
//   the same of a complex one.
static uint32_t
d_tests_complex_bits(
    const struct dj_tests_bits* _row
)
{
    uint32_t sum = 2166136261u;
    int      i   = 0;

    d_tests_start(_row->name);

    for (i = 0; i < D_TESTS_DRAWS; ++i)
    {
        struct dj_complex_ldbl z = { { 0.0L, 0.0L } };
        struct dj_complex_ldbl w = { { 0.0L, 0.0L } };
        struct dj_internal_math_big_two_dbl value =
            { { { { 0 }, 0, false }, { { 0 }, 0, false } } };

        z.part[0] = d_tests_value(-30, 5);
        z.part[1] = d_tests_value(-30, 5);
        w.part[0] = d_tests_value(-8, 5);
        w.part[1] = d_tests_value(-8, 5);

        // a whole power, and one far past any fraction bit
        if ((i % 4) == 0)
        {
            w.part[0] = (long double)(1 + (int)d_tests_below(40u));
            w.part[1] = 0.0L;
        }
        else if ((i % 4) == 1)
        {
            w.part[0] = d_tests_value(50, 58);
            w.part[1] = 0.0L;
        }

        value = d_internal_complex_big_value_ldbl(
            (enum dj_internal_complex_big)_row->which, z, w);
        sum   = d_tests_fold(sum, value.part[0]);
        sum   = d_tests_fold(sum, value.part[1]);
    }

    return sum;
}

// d_tests_quaternion_bits
//   and of a quaternion's.
static uint32_t
d_tests_quaternion_bits(
    const struct dj_tests_bits* _row
)
{
    const struct dj_internal_math_big_dbl zero = { { 0 }, 0, false };
    uint32_t sum = 2166136261u;
    int      i   = 0;
    int      k   = 0;

    d_tests_start(_row->name);

    for (i = 0; i < D_TESTS_DRAWS; ++i)
    {
        long double a[9] = { 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, 0.0L,
                             0.0L };
        long double b[9] = { 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, 0.0L,
                             0.0L };
        struct dj_internal_math_big_dbl out[4] = { zero, zero, zero, zero };

        for (k = 0; k < 9; ++k)
        {
            a[k] = d_tests_value(-20, 3);
            b[k] = d_tests_value(-20, 3);
        }

        d_internal_quaternion_big_value_ldbl(
            out, (enum dj_internal_quaternion_big)_row->which, a, b,
            d_tests_value(-6, ((i % 4) == 0) ? 200 : 3));

        for (k = 0; k < 4; ++k)
        {
            sum = d_tests_fold(sum, out[k]);
        }
    }

    return sum;
}

// d_tests_bits
//   every function's bits against its number, or where _table those printed.
static void
d_tests_bits(
    bool _table
)
{
    const size_t reals       = sizeof(g_real) / sizeof(g_real[0]);
    const size_t complexes   = sizeof(g_complex) / sizeof(g_complex[0]);
    const size_t quaternions = sizeof(g_quaternion) / sizeof(g_quaternion[0]);
    size_t       r           = 0u;

    for (r = 0u; r < (reals + complexes + quaternions); ++r)
    {
        const struct dj_tests_bits* row =
            (r < reals) ? &g_real[r]
                        : ((r < (reals + complexes))
                               ? &g_complex[r - reals]
                               : &g_quaternion[(r - reals) - complexes]);
        const uint32_t sum =
            (r < reals) ? d_tests_real_bits(row)
                        : ((r < (reals + complexes))
                               ? d_tests_complex_bits(row)
                               : d_tests_quaternion_bits(row));

        if (_table)
        {
            printf("%s 0x%08lxu\n", row->name, (unsigned long)sum);

            continue;
        }

        ++g_checks;

        if (sum != row->sum)
        {
            ++g_failures;
            printf("  FAIL %s's 256 bits: 0x%08lx, not 0x%08lx\n", row->name,
                   (unsigned long)sum, (unsigned long)row->sum);
        }
    }

    return;
}


//==============================================================================
// 3.  THE PURE FUNCTIONS AGAINST THEM
//==============================================================================

// D_TESTS_FAMILIES
//   macro: BODY(S, T) for each family, but double where it is evaluated wider
// than its type, as on a 32-bit x87, where that family refuses to compile what
// it could not keep.
#if D_MATH_DBL_EVAL_WIDE
    #define D_TESTS_FAMILIES(BODY)                                             \
        BODY(f, float)                                                         \
        BODY(ldbl, long double)
#else
    #define D_TESTS_FAMILIES(BODY)                                             \
        BODY(f, float)                                                         \
        BODY(dbl, double)                                                      \
        BODY(ldbl, long double)
#endif

// D_TESTS_SETTLED
//   constant: whether there is a last phase to settle what the pairs leave.
#if (D_CFG_MATH_LAST_PHASE == D_CFG_MATH_LAST_PHASE_NEVER)
    #define D_TESTS_SETTLED  0
#else
    #define D_TESTS_SETTLED  1
#endif

// d_tests_as_S
//   whether _value is _want: the same bits but for a zero's sign, or with no
// last phase a neighbour's.
#if !D_TESTS_SETTLED
    #define D_TESTS_AS(S, T)                                                   \
    static bool                                                                \
    d_tests_as_##S(                                                            \
        T _value,                                                              \
        T _want                                                                \
    )                                                                          \
    {                                                                          \
        return ( (_value == _want)                      ||                     \
                 (_value == d_math_next_up_##S(_want))  ||                     \
                 (_value == d_math_next_down_##S(_want)) );                    \
    }
#else
    #define D_TESTS_AS(S, T)                                                   \
    static bool                                                                \
    d_tests_as_##S(                                                            \
        T _value,                                                              \
        T _want                                                                \
    )                                                                          \
    {                                                                          \
        return (_value == _want);                                              \
    }
#endif

D_TESTS_FAMILIES(D_TESTS_AS)

// d_tests_beside_S
//   the _i-th of the values beside the special ones, _i from 0.
#define D_TESTS_BESIDE_OF(S, T)                                                \
static T                                                                       \
d_tests_beside_##S(                                                            \
    int _i                                                                     \
)                                                                              \
{                                                                              \
    const int i = _i % D_TESTS_BESIDE;                                         \
    const T   v = (T)g_special[i / 6];                                         \
    const T   w = ((i % 3) == 0)                                               \
                      ? v                                                      \
                      : (((i % 3) == 1) ? d_math_next_up_##S(v)                \
                                        : d_math_next_down_##S(v));            \
                                                                               \
    return ((i % 6) < 3) ? w : -w;                                             \
}

D_TESTS_FAMILIES(D_TESTS_BESIDE_OF)

// D_TESTS_ONE, D_TESTS_TWO
//   macro: one family's pure function of one argument, or two, at every draw
// and at every value beside a special one.
#define D_TESTS_ONE(fn, FN, S, T)                                              \
    d_tests_start(#fn " " #S);                                                 \
                                                                               \
    for (i = 0; i < (D_TESTS_DRAWS + D_TESTS_BESIDE); ++i)                     \
    {                                                                          \
        const T x = (i < D_TESTS_DRAWS)                                        \
                        ? (T)d_tests_real_argument(D_INTERNAL_MATH_BIG_##FN)   \
                        : (T)d_tests_in_domain(                                \
                              D_INTERNAL_MATH_BIG_##FN,                        \
                              (long double)d_tests_beside_##S(i));             \
                                                                               \
        D_TESTS_EXPECT(                                                        \
            d_tests_as_##S(d_internal_math_##fn##_pure_##S(x),                 \
                           d_internal_math_big_rounded_##S(                    \
                               d_internal_math_big_value_ldbl(                 \
                                   D_INTERNAL_MATH_BIG_##FN, (long double)x,   \
                                   0.0L))),                                    \
            #S " " #fn);                                                       \
    }

#define D_TESTS_TWO(fn, FN, S, T)                                              \
    d_tests_start(#fn " " #S);                                                 \
                                                                               \
    for (i = 0; i < (D_TESTS_DRAWS + (4 * D_TESTS_BESIDE)); ++i)               \
    {                                                                          \
        const T x = (i < D_TESTS_DRAWS)                                        \
                        ? (T)d_tests_real_argument(D_INTERNAL_MATH_BIG_##FN)   \
                        : (T)d_tests_in_domain(                                \
                              D_INTERNAL_MATH_BIG_##FN,                        \
                              (long double)d_tests_beside_##S(i));             \
        const T y = (i < D_TESTS_DRAWS)                                        \
                        ? (T)d_tests_value(-8, 3)                              \
                        : d_tests_beside_##S(                                  \
                              (i / D_TESTS_BESIDE) + (i * 37));                \
                                                                               \
        D_TESTS_EXPECT(                                                        \
            d_tests_as_##S(d_internal_math_##fn##_pure_##S(x, y),              \
                           d_internal_math_big_rounded_##S(                    \
                               d_internal_math_big_value_ldbl(                 \
                                   D_INTERNAL_MATH_BIG_##FN, (long double)x,   \
                                   (long double)y))),                          \
            #S " " #fn);                                                       \
    }

#define D_TESTS_REAL(S, T)                                                     \
static void                                                                    \
d_tests_real_##S(void)                                                         \
{                                                                              \
    int i = 0;                                                                 \
                                                                               \
    D_TESTS_ONE(exp, EXP, S, T)                                                \
    D_TESTS_ONE(exp2, EXP2, S, T)                                              \
    D_TESTS_ONE(expm1, EXPM1, S, T)                                            \
    D_TESTS_ONE(log, LOG, S, T)                                                \
    D_TESTS_ONE(log2, LOG2, S, T)                                              \
    D_TESTS_ONE(log10, LOG10, S, T)                                            \
    D_TESTS_ONE(log1p, LOG1P, S, T)                                            \
    D_TESTS_ONE(sin, SIN, S, T)                                                \
    D_TESTS_ONE(cos, COS, S, T)                                                \
    D_TESTS_ONE(tan, TAN, S, T)                                                \
    D_TESTS_ONE(asin, ASIN, S, T)                                              \
    D_TESTS_ONE(acos, ACOS, S, T)                                              \
    D_TESTS_ONE(atan, ATAN, S, T)                                              \
    D_TESTS_ONE(sinh, SINH, S, T)                                              \
    D_TESTS_ONE(cosh, COSH, S, T)                                              \
    D_TESTS_ONE(tanh, TANH, S, T)                                              \
    D_TESTS_ONE(asinh, ASINH, S, T)                                            \
    D_TESTS_ONE(acosh, ACOSH, S, T)                                            \
    D_TESTS_ONE(atanh, ATANH, S, T)                                            \
    D_TESTS_TWO(pow, POW, S, T)                                                \
    D_TESTS_TWO(atan2, ATAN2, S, T)                                            \
                                                                               \
    return;                                                                    \
}

D_TESTS_FAMILIES(D_TESTS_REAL)

// D_TESTS_COMPLEX_ONE
//   macro: one family's pure complex function at every draw, part by part.
#define D_TESTS_COMPLEX_ONE(fn, FN, S, T)                                      \
    d_tests_start("complex " #fn " " #S);                                      \
                                                                               \
    for (i = 0; i < (D_TESTS_DRAWS + D_TESTS_BESIDE); ++i)                     \
    {                                                                          \
        const bool drawn = (i < D_TESTS_DRAWS);                                \
        struct dj_complex_##S  z  = { { (T)0, (T)0 } };                        \
        struct dj_complex_ldbl z2 = { { 0.0L, 0.0L } };                        \
        struct dj_internal_math_big_two_dbl want =                             \
            { { { { 0 }, 0, false }, { { 0 }, 0, false } } };                  \
                                                                               \
        z.part[0]  = drawn ? (T)d_tests_value(-20, 3)                          \
                           : d_tests_beside_##S(i);                            \
        z.part[1]  = drawn ? (T)d_tests_value(-20, 3)                          \
                           : d_tests_beside_##S(5 + (i * 37));                 \
        z2.part[0] = (long double)z.part[0];                                   \
        z2.part[1] = (long double)z.part[1];                                   \
        want = d_internal_complex_big_value_ldbl(D_INTERNAL_COMPLEX_BIG_##FN,  \
                                                 z2, z2);                      \
        z    = d_internal_complex_##fn##_pure_##S(z);                          \
        D_TESTS_EXPECT(                                                        \
            (d_tests_as_##S(z.part[0], d_internal_math_big_rounded_##S(        \
                                           want.part[0]))) &&                  \
            (d_tests_as_##S(z.part[1], d_internal_math_big_rounded_##S(        \
                                           want.part[1]))),                    \
            #S " complex " #fn);                                               \
    }

// D_TESTS_COMPLEX_POW
//   macro: one family's pure complex power, of a base on either axis and off
// both to a real exponent and to a complex one.
#define D_TESTS_COMPLEX_POW(S, T)                                              \
static void                                                                    \
d_tests_complex_pow_##S(void)                                                  \
{                                                                              \
    int i = 0;                                                                 \
                                                                               \
    for (i = 0; i < (6 * D_TESTS_BESIDE); ++i)                                 \
    {                                                                          \
        const int axis = i / (2 * D_TESTS_BESIDE);                             \
        struct dj_complex_##S  z  = { { (T)0, (T)0 } };                        \
        struct dj_complex_##S  w  = { { (T)0, (T)0 } };                        \
        struct dj_complex_ldbl z2 = { { 0.0L, 0.0L } };                        \
        struct dj_complex_ldbl w2 = { { 0.0L, 0.0L } };                        \
        struct dj_internal_math_big_two_dbl want =                             \
            { { { { 0 }, 0, false }, { { 0 }, 0, false } } };                  \
                                                                               \
        z.part[0]  = (axis == 1) ? (T)0 : d_tests_beside_##S(7 + (i * 29));    \
        z.part[1]  = (axis == 0) ? (T)0 : d_tests_beside_##S(5 + (i * 37));    \
        w.part[0]  = d_tests_beside_##S(i);                                    \
        w.part[1]  = ((i % (2 * D_TESTS_BESIDE)) < D_TESTS_BESIDE)             \
                         ? (T)0                                                \
                         : d_tests_beside_##S(11 + (i * 41));                  \
        z2.part[0] = (long double)z.part[0];                                   \
        z2.part[1] = (long double)z.part[1];                                   \
        w2.part[0] = (long double)w.part[0];                                   \
        w2.part[1] = (long double)w.part[1];                                   \
        want = d_internal_complex_big_value_ldbl(D_INTERNAL_COMPLEX_BIG_POW,   \
                                                 z2, w2);                      \
        z    = d_internal_complex_pow_pure_##S(z, w);                          \
        D_TESTS_EXPECT(                                                        \
            (d_tests_as_##S(z.part[0], d_internal_math_big_rounded_##S(        \
                                           want.part[0]))) &&                  \
            (d_tests_as_##S(z.part[1], d_internal_math_big_rounded_##S(        \
                                           want.part[1]))),                    \
            #S " complex pow");                                                \
    }                                                                          \
                                                                               \
    return;                                                                    \
}

D_TESTS_FAMILIES(D_TESTS_COMPLEX_POW)

#define D_TESTS_COMPLEX(S, T)                                                  \
static void                                                                    \
d_tests_complex_##S(void)                                                      \
{                                                                              \
    int i = 0;                                                                 \
                                                                               \
    D_TESTS_COMPLEX_ONE(exp, EXP, S, T)                                        \
    D_TESTS_COMPLEX_ONE(log, LOG, S, T)                                        \
    D_TESTS_COMPLEX_ONE(sqrt, SQRT, S, T)                                      \
    D_TESTS_COMPLEX_ONE(sin, SIN, S, T)                                        \
    D_TESTS_COMPLEX_ONE(cos, COS, S, T)                                        \
    D_TESTS_COMPLEX_ONE(tan, TAN, S, T)                                        \
    D_TESTS_COMPLEX_ONE(asin, ASIN, S, T)                                      \
    D_TESTS_COMPLEX_ONE(acos, ACOS, S, T)                                      \
    D_TESTS_COMPLEX_ONE(atan, ATAN, S, T)                                      \
    D_TESTS_COMPLEX_ONE(sinh, SINH, S, T)                                      \
    D_TESTS_COMPLEX_ONE(cosh, COSH, S, T)                                      \
    D_TESTS_COMPLEX_ONE(tanh, TANH, S, T)                                      \
    D_TESTS_COMPLEX_ONE(asinh, ASINH, S, T)                                    \
    D_TESTS_COMPLEX_ONE(acosh, ACOSH, S, T)                                    \
    D_TESTS_COMPLEX_ONE(atanh, ATANH, S, T)                                    \
    D_TESTS_COMPLEX_ONE(exp2, EXP2, S, T)                                      \
    D_TESTS_COMPLEX_ONE(log2, LOG2, S, T)                                      \
    D_TESTS_COMPLEX_ONE(log10, LOG10, S, T)                                    \
    D_TESTS_COMPLEX_ONE(log1p, LOG1P, S, T)                                    \
    D_TESTS_COMPLEX_ONE(expm1, EXPM1, S, T)                                    \
    d_tests_complex_pow_##S();                                                 \
                                                                               \
    return;                                                                    \
}

D_TESTS_FAMILIES(D_TESTS_COMPLEX)

// D_TESTS_QUATERNION_ONE
//   macro: one family's quaternion function, as CALL calls it on out, a, b and
// t, at every draw, against its 256-bit value of the operands LEFT and RIGHT,
// each of its N parts by the terms at a midpoint.
#define D_TESTS_QUATERNION_ONE(FN, N, CALL, LEFT, RIGHT, S, T)                 \
    d_tests_start("quaternion " #FN " " #S);                                   \
                                                                               \
    for (i = 0; i < D_TESTS_DRAWS; ++i)                                        \
    {                                                                          \
        T           a[9]   = { (T)0, (T)0, (T)0, (T)0, (T)0, (T)0, (T)0, (T)0, \
                               (T)0 };                                         \
        T           b[9]   = { (T)0, (T)0, (T)0, (T)0, (T)0, (T)0, (T)0, (T)0, \
                               (T)0 };                                         \
        T           out[9] = { (T)0, (T)0, (T)0, (T)0, (T)0, (T)0, (T)0, (T)0, \
                               (T)0 };                                         \
        long double wa[9]  = { 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, \
                               0.0L };                                         \
        long double wb[9]  = { 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, \
                               0.0L };                                         \
        struct dj_internal_math_big_dbl want[4] = { zero, zero, zero, zero };  \
        T    t    = (T)0;                                                      \
        bool same = true;                                                      \
                                                                               \
        for (k = 0; k < 9; ++k)                                                \
        {                                                                      \
            a[k]  = (T)d_tests_value(-6, 1);                                   \
            b[k]  = (T)d_tests_value(-6, 1);                                   \
            wa[k] = (long double)a[k];                                         \
            wb[k] = (long double)b[k];                                         \
        }                                                                      \
                                                                               \
        t = (T)d_tests_value(-4, 1);                                           \
        CALL;                                                                  \
                                                                               \
        if (D_INTERNAL_QUATERNION_BIG_##FN >                                   \
            D_INTERNAL_QUATERNION_BIG_TO_MATRIX3)                              \
        {                                                                      \
            d_internal_quaternion_big_value_ldbl(                              \
                want, D_INTERNAL_QUATERNION_BIG_##FN, LEFT, RIGHT,             \
                (long double)t);                                               \
        }                                                                      \
                                                                               \
        for (k = 0; k < (N); ++k)                                              \
        {                                                                      \
            same = ( (same) &&                                                 \
                     (d_tests_as_##S(                                          \
                         out[k], d_internal_quaternion_big_part_##S(           \
                                     D_INTERNAL_QUATERNION_BIG_##FN,           \
                                     (size_t)k, LEFT, RIGHT,                   \
                                     want[k % 4]))) );                         \
        }                                                                      \
                                                                               \
        D_TESTS_EXPECT(same, #S " quaternion " #FN);                           \
    }

#define D_TESTS_QUATERNION(S, T)                                               \
static void                                                                    \
d_tests_quaternion_##S(void)                                                   \
{                                                                              \
    const struct dj_internal_math_big_dbl zero = { { 0 }, 0, false };          \
    int i = 0;                                                                 \
    int k = 0;                                                                 \
                                                                               \
    D_TESTS_QUATERNION_ONE(MULTIPLY, 4,                                        \
        d_quaternion_multiply_##S(out, a, b), wa, wb, S, T)                    \
    D_TESTS_QUATERNION_ONE(DIVIDE, 4,                                          \
        d_quaternion_divide_##S(out, a, b), wa, wb, S, T)                      \
    D_TESTS_QUATERNION_ONE(LEFT_DIVIDE, 4,                                     \
        d_quaternion_left_divide_##S(out, b, a), wa, wb, S, T)                 \
    D_TESTS_QUATERNION_ONE(INVERSE, 4,                                         \
        d_quaternion_inverse_##S(out, b), wa, wb, S, T)                        \
    D_TESTS_QUATERNION_ONE(ROTATE, 3,                                          \
        d_quaternion_rotate_##S(out, b, a), wa, wb, S, T)                      \
    D_TESTS_QUATERNION_ONE(TO_MATRIX3, 9,                                      \
        d_quaternion_to_matrix3_##S(out, b), wa, wb, S, T)                     \
    D_TESTS_QUATERNION_ONE(NORM, 1,                                            \
        out[0] = d_internal_quaternion_norm_pure_##S(b), wa, wb, S, T)         \
    D_TESTS_QUATERNION_ONE(NORMALIZE, 4,                                       \
        d_internal_quaternion_normalize_pure_##S(out, b), wa, wb, S, T)        \
    D_TESTS_QUATERNION_ONE(FROM_MATRIX3, 4,                                    \
        d_internal_quaternion_from_matrix3_pure_##S(out, b), wa, wb, S, T)     \
    D_TESTS_QUATERNION_ONE(FROM_TWO_VECTORS, 4,                                \
        d_internal_quaternion_from_two_vectors_pure_##S(out, a, b), wa, wb,    \
        S, T)                                                                  \
    D_TESTS_QUATERNION_ONE(FROM_AXIS, 4,                                       \
        d_internal_quaternion_from_axis_angle_pure_##S(out, a, t), wa, wb,     \
        S, T)                                                                  \
    D_TESTS_QUATERNION_ONE(FROM_UNIT_AXIS, 4,                                  \
        d_internal_quaternion_from_unit_axis_angle_pure_##S(out, a, t), wa,    \
        wb, S, T)                                                              \
    D_TESTS_QUATERNION_ONE(NLERP, 4,                                           \
        d_internal_quaternion_nlerp_pure_##S(out, a, b, t), wa, wb, S, T)      \
    D_TESTS_QUATERNION_ONE(SLERP, 4,                                           \
        d_internal_quaternion_slerp_pure_##S(out, a, b, t), wa, wb, S, T)      \
    D_TESTS_QUATERNION_ONE(EXP, 4,                                             \
        d_internal_quaternion_exp_pure_##S(out, b), wa, wb, S, T)              \
    D_TESTS_QUATERNION_ONE(LOG, 4,                                             \
        d_internal_quaternion_log_pure_##S(out, b), wa, wb, S, T)              \
    D_TESTS_QUATERNION_ONE(SQRT, 4,                                            \
        d_internal_quaternion_sqrt_pure_##S(out, b), wa, wb, S, T)             \
    D_TESTS_QUATERNION_ONE(POW, 4,                                             \
        d_internal_quaternion_pow_pure_##S(out, b, t), wa, wb, S, T)           \
                                                                               \
    return;                                                                    \
}

D_TESTS_FAMILIES(D_TESTS_QUATERNION)


//==============================================================================
// 4.  WHERE NO NUMBER OF BITS DECIDES
//==============================================================================

// D_TESTS_HARD
//   macro: one family's: E its epsilon, P its precision, and FAR an exponent
// whose powers' squares it holds.
#define D_TESTS_HARD(S, T, E, P, LEAST, FAR)                                   \
static void                                                                    \
d_tests_hard_##S(void)                                                         \
{                                                                              \
    const T one = (T)1;                                                        \
    int     k   = 0;                                                           \
                                                                               \
    /* (a + b i) / (1 + d i): a + b d just past a midpoint, or on it, less */  \
    /* d^2 of it, so below it however small d is */                            \
    for (k = ((P) / 2) + 1; k <= (FAR); k += ((FAR) / 6) + 1)                  \
    {                                                                          \
        const T d = d_internal_math_pow2_##S(-k);                              \
        struct dj_complex_##S z = { { (T)0, (T)0 } };                          \
        struct dj_complex_##S w = { { (T)0, (T)0 } };                          \
        struct dj_complex_##S q = { { (T)0, (T)0 } };                          \
                                                                               \
        z.part[0] = one + (E);                                                 \
        z.part[1] = ((E) / (T)2) / d;                                          \
        w.part[0] = one;                                                       \
        w.part[1] = d;                                                         \
        q         = d_complex_div_##S(z, w);                                   \
        D_TESTS_EXPECT(q.part[0] == (one + (E)),                               \
                       #S " a quotient below a midpoint, its odd neighbour");  \
        z.part[0] = one + ((T)2 * (E));                                        \
        z.part[1] = -z.part[1];                                                \
        q         = d_complex_div_##S(z, w);                                   \
        D_TESTS_EXPECT(q.part[0] == (one + (E)),                               \
                       #S " and from the even side");                          \
    }                                                                          \
                                                                               \
    /* (2^h + 1)(2^(P - h) + 1), of P + 1 bits, a midpoint, and a term more */ \
    {                                                                          \
        const T h    = d_internal_math_pow2_##S((P) / 2);                      \
        const T g    = d_internal_math_pow2_##S((P) - ((P) / 2));              \
        const T even = (h * g) + (h + g);                                      \
        const T tiny = d_internal_math_pow2_##S(-(FAR));                       \
        struct dj_complex_##S z = { { (T)0, (T)0 } };                          \
        struct dj_complex_##S w = { { (T)0, (T)0 } };                          \
        T       p[4] = { (T)0, (T)0, (T)0, (T)0 };                             \
        T       q[4] = { (T)0, (T)0, (T)0, (T)0 };                             \
        T       r[4] = { (T)0, (T)0, (T)0, (T)0 };                             \
                                                                               \
        z.part[0] = h + one;                                                   \
        w.part[0] = g + one;                                                   \
        z.part[1] = tiny;                                                      \
        w.part[1] = -tiny;                                                     \
        D_TESTS_EXPECT(d_complex_mul_##S(z, w).part[0] == (even + (T)2),       \
                       #S " a product above a midpoint");                      \
        w.part[1] = tiny;                                                      \
        D_TESTS_EXPECT(d_complex_mul_##S(z, w).part[0] == even,                \
                       #S " a product below a midpoint");                      \
        p[3] = h + one;                                                        \
        q[3] = g + one;                                                        \
        p[1] = tiny;                                                           \
        q[1] = -tiny;                                                          \
        d_quaternion_multiply_##S(r, p, q);                                    \
        D_TESTS_EXPECT(r[3] == (even + (T)2),                                  \
                       #S " a quaternion's above");                            \
        q[1] = tiny;                                                           \
        d_quaternion_multiply_##S(r, p, q);                                    \
        D_TESTS_EXPECT(r[3] == even, #S " a quaternion's below");              \
    }                                                                          \
                                                                               \
    /* the angle of 3/2 the least value is less than that, so nearer 1 */      \
    {                                                                          \
        const T y = (T)3 * (LEAST);                                            \
                                                                               \
        D_TESTS_EXPECT(                                                        \
            d_internal_math_atan2_pure_##S(y, (T)2) == (LEAST),                \
            #S " atan2 below a midpoint");                                     \
        D_TESTS_EXPECT(                                                        \
            d_internal_math_atan2_pure_##S(-y, (T)2) == -(LEAST),              \
            #S " atan2 the same below the axis");                              \
    }                                                                          \
                                                                               \
    /* and so is a sine by 3/4 a midpoint of a tiny angle */                   \
    {                                                                          \
        const T    scale   = d_internal_math_pow2_##S(-120);                   \
        const T    axis[3] = { (T)0.75, (T)0, (T)-0.75 };                      \
        const T    want    = ((T)0.75 + ((E) / (T)2)) * scale;                 \
        T          r[4]    = { (T)0, (T)0, (T)0, (T)0 };                       \
                                                                               \
        d_internal_quaternion_from_unit_axis_angle_pure_##S(                   \
            r, axis, ((T)2 * scale) * (one + (E)));                            \
        D_TESTS_EXPECT( (r[0] == want) && (r[1] == (T)0) &&                    \
                        (r[2] == -want) && (r[3] == one),                      \
                        #S " a tiny rotation below a midpoint");               \
    }                                                                          \
                                                                               \
    /* log(-1 + d i) is d^2 / 2 */                                             \
    {                                                                          \
        const T d = d_internal_math_pow2_##S(-(FAR) / 2);                      \
        struct dj_complex_##S z = { { (T)-2, d } };                            \
                                                                               \
        D_TESTS_EXPECT(d_internal_complex_log1p_pure_##S(z).part[0] ==         \
                           ((d * d) / (T)2),                                   \
                       #S " log1p beside the unit circle");                    \
    }                                                                          \
                                                                               \
    /* a third of a turn, 60 degrees from 1: its powers' and slerps' zeros */  \
    {                                                                          \
        const T h[4]   = { (T)0.5, (T)0.5, (T)0.5, (T)0.5 };                   \
        const T id[4]  = { (T)0, (T)0, (T)0, one };                            \
        const T ax[4]  = { one, one, one, (T)0 };                              \
        const T v[3]   = { one, (T)2, (T)3 };                                  \
        T       u[4]   = { (T)0, (T)0, (T)0, (T)0 };                           \
        T       r[4]   = { (T)0, (T)0, (T)0, (T)0 };                           \
                                                                               \
        d_internal_quaternion_normalize_pure_##S(u, ax);                       \
        d_internal_quaternion_pow_pure_##S(r, h, (T)1.5);                      \
        D_TESTS_EXPECT( (r[0] == u[0]) && (r[1] == u[1]) &&                    \
                        (r[2] == u[2]) && (r[3] == (T)0),                      \
                        #S " q^(3/2) is a half turn");                         \
        d_internal_quaternion_pow_pure_##S(r, h, (T)3);                        \
        D_TESTS_EXPECT( (r[0] == (T)0) && (r[1] == (T)0) &&                    \
                        (r[2] == (T)0) && (r[3] == -one),                      \
                        #S " q^3 is -1");                                      \
        d_internal_quaternion_pow_pure_##S(r, h, (T)-1.5);                     \
        D_TESTS_EXPECT( (r[0] == -u[0]) && (r[1] == -u[1]) &&                  \
                        (r[2] == -u[2]) && (r[3] == (T)0),                     \
                        #S " q^(-3/2) is one the other way");                  \
        d_internal_quaternion_slerp_pure_##S(r, id, h, (T)1.5);                \
        D_TESTS_EXPECT( (r[0] == u[0]) && (r[1] == u[1]) &&                    \
                        (r[2] == u[2]) && (r[3] == (T)0),                      \
                        #S " slerp half as far again");                        \
        d_internal_quaternion_slerp_pure_##S(r, id, h, (T)3);                  \
        D_TESTS_EXPECT( (r[0] == (T)0) && (r[1] == (T)0) &&                    \
                        (r[2] == (T)0) && (r[3] == -one),                      \
                        #S " slerp three times as far");                       \
        d_quaternion_rotate_##S(r, h, v);                                      \
        D_TESTS_EXPECT( (r[0] == (T)3) && (r[1] == one) && (r[2] == (T)2),     \
                        #S " it turns the axes about");                        \
    }                                                                          \
                                                                               \
    /* a whole power of a number on a diagonal, past P bits: 4 more than a */  \
    /* multiple of 8, eight of which are a turn */                             \
    {                                                                          \
        const T root = d_internal_math_sqrt_pure_##S((T)0.5);                  \
        const T n    = d_internal_math_pow2_##S((P) + 1);                      \
        struct dj_complex_##S z = { { (T)0, (T)0 } };                          \
        struct dj_complex_##S w = { { (T)0, (T)0 } };                          \
                                                                               \
        z.part[0] = root;                                                      \
        z.part[1] = root;                                                      \
        w.part[0] = n + (n * (E));                                             \
        D_TESTS_EXPECT(                                                        \
            (d_internal_complex_pow_pure_##S(z, w).part[0] < (T)0) &&          \
            (d_internal_complex_pow_pure_##S(z, w).part[1] == (T)0),           \
            #S " a diagonal's power past every fraction bit");                 \
    }                                                                          \
                                                                               \
    return;                                                                    \
}

D_TESTS_HARD(f, float, FLT_EPSILON, FLT_MANT_DIG, (FLT_MIN * FLT_EPSILON), 60)
#if !D_MATH_DBL_EVAL_WIDE
D_TESTS_HARD(dbl, double, DBL_EPSILON, DBL_MANT_DIG, (DBL_MIN * DBL_EPSILON),
             480)
#endif
D_TESTS_HARD(ldbl, long double, LDBL_EPSILON, LDBL_MANT_DIG,
             (LDBL_MIN * LDBL_EPSILON), 480)


//==============================================================================
// 5.  THE ENDS OF THE RANGE
//==============================================================================

// D_TESTS_ENDS
//   macro: one family's: E its epsilon, P its precision, LEAST, LOW and HIGH
// its least value, its least normal one and its largest, and TOP the exponent
// past that. Where the exact value is a midpoint but for a tail far below it,
// the tail's side decides.
#define D_TESTS_ENDS(S, T, E, P, LEAST, LOW, HIGH, TOP)                        \
static void                                                                    \
d_tests_ends_##S(void)                                                         \
{                                                                              \
    const T one   = (T)1;                                                      \
    const T three = (T)3 * (LEAST);                                            \
    struct dj_complex_##S z = { { (T)0, (T)0 } };                              \
    struct dj_complex_##S w = { { (T)0, (T)0 } };                              \
    struct dj_complex_##S r = { { (T)0, (T)0 } };                              \
    T       q[4] = { (T)0, (T)0, (T)0, (T)0 };                                 \
    T       u[4] = { (T)0, (T)0, (T)0, (T)0 };                                 \
    T       v[4] = { (T)0, (T)0, (T)0, (T)0 };                                 \
                                                                               \
    /* x (1 + y^2), x the largest subnormal and y^2 all but half its last */   \
    /* place: a value rounded up to LOW and back, not twice */                 \
    z.part[0] = (LOW) - (LEAST);                                               \
    z.part[1] = d_internal_math_sqrt_pure_##S((E) / (T)2) *                    \
                (one - d_internal_math_pow2_##S(-20));                         \
    D_TESTS_EXPECT(d_internal_complex_tanh_pure_##S(z).part[0] == z.part[0],   \
                   #S " tanh of the largest subnormal");                       \
    D_TESTS_EXPECT(d_internal_complex_atan_pure_##S(z).part[0] == z.part[0],   \
                   #S " atan of the largest subnormal");                       \
                                                                               \
    /* a tail below 3/2 of the least value */                                  \
    z.part[0] = one;                                                           \
    z.part[1] = three;                                                         \
    D_TESTS_EXPECT(                                                            \
        d_tests_as_##S(d_internal_complex_sqrt_pure_##S(z).part[1], (LEAST)),  \
        #S " sqrt below a midpoint");                                          \
    D_TESTS_EXPECT(                                                            \
        d_tests_as_##S(d_internal_complex_atan_pure_##S(z).part[1], (LEAST)),  \
        #S " atan below a midpoint");                                          \
    z.part[0] = -one;                                                          \
    D_TESTS_EXPECT(                                                            \
        d_tests_as_##S(d_internal_complex_sqrt_pure_##S(z).part[0], (LEAST)),  \
        #S " sqrt below one left of 0");                                       \
    z.part[0] = three;                                                         \
    z.part[1] = one;                                                           \
    D_TESTS_EXPECT(                                                            \
        d_tests_as_##S(d_internal_complex_atanh_pure_##S(z).part[0], (LEAST)), \
        #S " atanh below a midpoint");                                         \
    q[1] = three;                                                              \
    q[3] = one;                                                                \
    d_internal_quaternion_sqrt_pure_##S(u, q);                                 \
    D_TESTS_EXPECT( (d_tests_as_##S(u[1], (LEAST))) && (u[3] == one),          \
                    #S " a quaternion's root below a midpoint");               \
                                                                               \
    /* a power's turns: whole past P bits, and the least there are */          \
    z.part[0] = -one;                                                          \
    z.part[1] = (T)0;                                                          \
    w.part[0] = d_internal_math_pow2_##S((P) + 1) - (T)6;                      \
    r         = d_internal_complex_pow_pure_##S(z, w);                         \
    D_TESTS_EXPECT( (r.part[0] == one) && (r.part[1] == (T)0),                 \
                    #S " (-1)^(2^(P + 1) - 6)");                               \
    w.part[1] = one;                                                           \
    r         = d_internal_complex_pow_pure_##S(z, w);                         \
    D_TESTS_EXPECT( (r.part[0] > (T)0.04) && (r.part[0] < (T)0.05) &&          \
                    (r.part[1] == (T)0),                                       \
                    #S " (-1)^(2^(P + 1) - 6 + i)");                           \
    w.part[0] = (LEAST);                                                       \
    w.part[1] = (T)0;                                                          \
    r         = d_internal_complex_pow_pure_##S(z, w);                         \
    D_TESTS_EXPECT( (r.part[0] == one) && (r.part[1] == three),                \
                    #S " -1 to the least power");                              \
    z.part[0] = (T)0;                                                          \
    z.part[1] = one;                                                           \
    r         = d_internal_complex_pow_pure_##S(z, w);                         \
    D_TESTS_EXPECT( (r.part[0] == one) && (r.part[1] == ((T)2 * (LEAST))),     \
                    #S " i to the least power");                               \
    q[1] = (T)0;                                                               \
    q[2] = one;                                                                \
    q[3] = (T)0;                                                               \
    d_internal_quaternion_pow_pure_##S(u, q, (LEAST));                         \
    D_TESTS_EXPECT( (u[2] == ((T)2 * (LEAST))) && (u[3] == one),               \
                    #S " k to the least power");                               \
                                                                               \
    /* an infinity by a sine of 2^(2 EMIN) of it is one too, and an */         \
    /* infinite exponent beside the largest value leaves no NaN alone */       \
    z.part[0] = (LOW);                                                         \
    w.part[0] = (T)0;                                                          \
    w.part[1] = -d_internal_math_pow2_##S(P);                                  \
    r         = d_internal_complex_pow_pure_##S(z, w);                         \
    D_TESTS_EXPECT( (r.part[0] > (HIGH)) &&                                    \
                    ( (r.part[1] < -(HIGH)) ||                                 \
                      ( (!D_TESTS_SETTLED) &&                                  \
                        (r.part[1] == (T)0) ) ),                               \
                    #S " an infinite power beside its axis");                  \
    z.part[0] = (T)0.5;                                                        \
    z.part[1] = (T)1.5;                                                        \
    w.part[0] = d_internal_math_infinity_##S();                           \
    w.part[1] = (HIGH);                                                        \
    r         = d_internal_complex_pow_pure_##S(z, w);                         \
    D_TESTS_EXPECT( (r.part[0] > (HIGH)) || (r.part[0] < -(HIGH)),             \
                    #S " a power infinite beside the largest");                \
                                                                               \
    /* e to an angle of any size about an axis: the same about each */         \
    q[2] = d_internal_math_pow2_##S((TOP) - 4) * (T)3;                         \
    d_internal_quaternion_exp_pure_##S(u, q);                                  \
    q[0] = q[2];                                                               \
    q[2] = (T)0;                                                               \
    d_internal_quaternion_exp_pure_##S(v, q);                                  \
    D_TESTS_EXPECT( (d_tests_as_##S(u[2], v[0])) &&                            \
                    (d_tests_as_##S(u[3], v[3])),                              \
                    #S " a rotation by an angle past every digit");            \
                                                                               \
    return;                                                                    \
}

D_TESTS_ENDS(f, float, FLT_EPSILON, FLT_MANT_DIG, (FLT_MIN * FLT_EPSILON),
             FLT_MIN, FLT_MAX, FLT_MAX_EXP)
#if !D_MATH_DBL_EVAL_WIDE
D_TESTS_ENDS(dbl, double, DBL_EPSILON, DBL_MANT_DIG, (DBL_MIN * DBL_EPSILON),
             DBL_MIN, DBL_MAX, DBL_MAX_EXP)
#endif
D_TESTS_ENDS(ldbl, long double, LDBL_EPSILON, LDBL_MANT_DIG,
             (LDBL_MIN * LDBL_EPSILON), LDBL_MIN, LDBL_MAX, LDBL_MAX_EXP)

// D_TESTS_TAILS
//   macro: one family's: values whose first term is the middle between two of
// the family's, and whose next is some 2^-2D of it, past what 256 bits hold
// but for a float's: E its epsilon, P its precision, d = 2^-D, D + P odd. Each
// is drawn so that the side of the next term is the odd neighbour's, which a
// tie would not take: 3/2 (1 + E) and 3/2 (1 + 3 E) lie between 3/2 + E and + 2
// E, and between 3/2 + 4 E and + 5 E.
#define D_TESTS_TAILS(S, T, E, P, D)                                           \
static void                                                                    \
d_tests_tails_##S(void)                                                        \
{                                                                              \
    const T one   = (T)1;                                                      \
    const T d     = d_internal_math_pow2_##S(-(D));                            \
    const T first = d * (one + (E));                                           \
    const T third = d * (one + ((T)3 * (E)));                                  \
    const T under = d * ((T)1.5 + (E));                                        \
    const T over  = d * ((T)1.5 + ((T)5 * (E)));                               \
    struct dj_complex_##S z = { { (T)0, (T)0 } };                              \
    struct dj_complex_##S w = { { (T)0, (T)0 } };                              \
    T a[4] = { (T)0, (T)0, (T)0, (T)0 };                                       \
    T b[4] = { (T)0, (T)0, (T)0, (T)0 };                                       \
    T q[4] = { (T)0, (T)0, (T)0, (T)0 };                                       \
                                                                               \
    /* 1 or -1, and d (1 + 3 E) beside it, to the power 3/2: past the tie */   \
    w.part[0] = (T)1.5;                                                        \
    z.part[0] = one;                                                           \
    z.part[1] = third;                                                         \
    D_TESTS_EXPECT(                                                            \
        d_tests_as_##S(d_internal_complex_pow_pure_##S(z, w).part[1], over),   \
        #S " a power's lesser part");                                          \
    /* left of 0 its angle cancels past what a pair holds */                   \
    z.part[0] = -one;                                                          \
    D_TESTS_EXPECT(                                                            \
        (!D_TESTS_SETTLED) ||                                                  \
        (d_tests_as_##S(d_internal_complex_pow_pure_##S(z, w).part[0],         \
                        -over)),                                               \
        #S " a power's lesser part, left of 0");                               \
    a[1] = third;                                                              \
    a[3] = one;                                                                \
    d_internal_quaternion_pow_pure_##S(q, a, (T)1.5);                          \
    D_TESTS_EXPECT(d_tests_as_##S(q[1], over),                                 \
                   #S " a quaternion's power");                                \
                                                                               \
    /* sinh x sin y, x the greater, past it, and -sin x sinh y short of it */  \
    z.part[0] = (T)1.5 * d_internal_math_pow2_##S(-((D) / 2));                 \
    z.part[1] = (third / d) * d_internal_math_pow2_##S(-((D) - ((D) / 2)));    \
    D_TESTS_EXPECT(                                                            \
        d_tests_as_##S(d_internal_complex_cosh_pure_##S(z).part[1], over),     \
        #S " cosh's imaginary part");                                          \
    z.part[1] = (first / d) * d_internal_math_pow2_##S(-((D) - ((D) / 2)));    \
    D_TESTS_EXPECT(                                                            \
        d_tests_as_##S(d_internal_complex_cos_pure_##S(z).part[1], -under),    \
        #S " cos's imaginary part");                                           \
                                                                               \
    /* x + y^2 / 2 - x^2 / 2 and x - y^2 / 2 + x^2 / 2, y^2 / 2 half a last */ \
    /* place of x: x itself both */                                            \
    z.part[0] = first;                                                         \
    z.part[1] = d_internal_math_pow2_##S(-((((D) + (P)) - 1) / 2));            \
    D_TESTS_EXPECT(                                                            \
        d_tests_as_##S(d_internal_complex_log1p_pure_##S(z).part[0], first),   \
        #S " log1p's real part");                                              \
    D_TESTS_EXPECT(                                                            \
        d_tests_as_##S(d_internal_complex_expm1_pure_##S(z).part[0], first),   \
        #S " expm1's real part");                                              \
                                                                               \
    /* half as far again as from 1 to 1 + d (1 + E) j, by the arc and by */    \
    /* the line made of length 1: short of it */                               \
    a[1] = (T)0;                                                               \
    b[1] = first;                                                              \
    b[3] = one;                                                                \
    d_internal_quaternion_slerp_pure_##S(q, a, b, (T)1.5);                     \
    D_TESTS_EXPECT(d_tests_as_##S(q[1], under), #S " slerp past its end");     \
    d_internal_quaternion_nlerp_pure_##S(q, a, b, (T)1.5);                     \
    D_TESTS_EXPECT(d_tests_as_##S(q[1], under), #S " nlerp past its end");     \
                                                                               \
    /* the turn from (1, -d (1 + E), 0) to (1, d E / 2, 0), by half of it */   \
    a[0] = one;                                                                \
    a[1] = -first;                                                             \
    a[2] = (T)0;                                                               \
    b[0] = one;                                                                \
    b[1] = (d * (E)) / (T)2;                                                   \
    b[2] = (T)0;                                                               \
    d_internal_quaternion_from_two_vectors_pure_##S(q, a, b);                  \
    D_TESTS_EXPECT( (d_tests_as_##S(q[2], first / (T)2)) &&                    \
                    (q[3] == one),                                             \
                    #S " two vectors a tiny angle apart");                     \
                                                                               \
    return;                                                                    \
}

D_TESTS_TAILS(f, float, FLT_EPSILON, FLT_MANT_DIG, 81)
#if !D_MATH_DBL_EVAL_WIDE
D_TESTS_TAILS(dbl, double, DBL_EPSILON, DBL_MANT_DIG, 400)
#endif
D_TESTS_TAILS(ldbl, long double, LDBL_EPSILON, LDBL_MANT_DIG,
              (401 - (LDBL_MANT_DIG % 2)))

// d_tests_quad
//   a long double of 113 bits has such values of one argument too: 1 + u + u^2
// / 2, u half its epsilon, and the like, whose next term 232 bits still hold.
static void
d_tests_quad(void)
{
#if (LDBL_MANT_DIG == 113)
    const long double u = LDBL_EPSILON / 2.0L;

    D_TESTS_EXPECT(d_tests_as_ldbl(d_internal_math_exp_pure_ldbl(u),
                                   1.0L + LDBL_EPSILON),
                   "ldbl exp(eps / 2) is above a midpoint");
    D_TESTS_EXPECT(d_tests_as_ldbl(
                       d_internal_math_cosh_pure_ldbl(
                           d_internal_math_pow2_ldbl(-56)),
                       1.0L + LDBL_EPSILON),
                   "ldbl cosh(2^-56) is above a midpoint");
    D_TESTS_EXPECT(d_tests_as_ldbl(
                       d_internal_math_expm1_pure_ldbl(LDBL_EPSILON),
                       LDBL_EPSILON * (1.0L + LDBL_EPSILON)),
                   "ldbl expm1(eps) is above a midpoint");
    D_TESTS_EXPECT(d_tests_as_ldbl(
                       d_internal_math_pow_pure_ldbl(
                           1.0L + (3.0L * LDBL_EPSILON), 0.5L),
                       1.0L + LDBL_EPSILON),
                   "ldbl (1 + 3 eps)^(1/2) is below a midpoint");
#endif

    return;
}


//==============================================================================
// 6.  C++: CONSTANT EXPRESSIONS
//==============================================================================
// The last phase in constant evaluation, from C++14: a value that takes it is
// the run time's.

// a pair of the working type whose high part is just below 2 and whose low part
// is _share of half its last place: with a bound of 2^-(P + 3) of itself, a
// quarter of that half place, whether its rounding is taken as decided
#define D_TESTS_BOUND(S, T, K, EPS)                                            \
static bool                                                                    \
d_tests_decided_##S(                                                           \
    T _share                                                                   \
)                                                                              \
{                                                                              \
    struct dj_internal_math_pair_##K pair = { (T)0, (T)0 };                    \
                                                                               \
    pair.high = (T)2 - EPS;                                                    \
    pair.low  = _share * (EPS / (T)2);                                         \
                                                                               \
    return d_internal_math_decides_##S(pair, (T)0.25);                         \
}                                                                              \
                                                                               \
static void                                                                    \
d_tests_bound_##S(void)                                                        \
{                                                                              \
    D_TESTS_EXPECT( (d_tests_decided_##S((T)0.0))   &&                         \
                    (d_tests_decided_##S((T)0.74))  &&                         \
                    (d_tests_decided_##S((T)-0.74)),                           \
                    #S " a pair that its bound leaves on its side");           \
    D_TESTS_EXPECT( (!d_tests_decided_##S((T)0.76))   &&                       \
                    (!d_tests_decided_##S((T)0.79))   &&                       \
                    (!d_tests_decided_##S((T)-0.76))  &&                       \
                    (!d_tests_decided_##S((T)-0.79)),                          \
                    #S " a pair that its bound may take past a midpoint");     \
                                                                               \
    return;                                                                    \
}

#if !D_MATH_DBL_EVAL_WIDE
D_TESTS_BOUND(dbl, double, dbl, DBL_EPSILON)
#endif
D_TESTS_BOUND(ldbl, long double, ldbl, LDBL_EPSILON)

#if ( defined(__cplusplus) &&                                                  \
      (__cplusplus >= 201402L) )
// dj_tests_four
//   struct: a quaternion as a constant expression returns it.
struct dj_tests_four
{
    float part[4];
};

// d_tests_half_turn
//   function: the third of a turn (1/2, 1/2, 1/2, 1/2) to the power 3/2, whose
// w 256 bits alone find to be 0.
constexpr struct dj_tests_four
d_tests_half_turn(void)
{
    const float          q[4]   = { 0.5f, 0.5f, 0.5f, 0.5f };
    struct dj_tests_four result = { { 0.0f, 0.0f, 0.0f, 0.0f } };

    d_internal_quaternion_pow_pure_f(result.part, q, 1.5f);

    return result;
}

static_assert(d_tests_half_turn().part[3] == 0.0f,
              "q^(3/2) is a half turn in a constant expression too");
#endif

int
main(int _argc, char** _argv)
{
    const bool table = ( (_argc > 1) &&
                         (strcmp(_argv[1], "table") == 0) );

    d_tests_bits(table);

    if (table)
    {
        return 0;
    }

    d_tests_real_f();
    d_tests_complex_f();
    d_tests_quaternion_f();
#if !D_MATH_DBL_EVAL_WIDE
    d_tests_real_dbl();
    d_tests_complex_dbl();
    d_tests_quaternion_dbl();
#endif
    d_tests_real_ldbl();
    d_tests_complex_ldbl();
    d_tests_quaternion_ldbl();

    d_tests_ends_f();
#if !D_MATH_DBL_EVAL_WIDE
    d_tests_ends_dbl();
#endif
    d_tests_ends_ldbl();
    d_tests_tails_f();
#if !D_MATH_DBL_EVAL_WIDE
    d_tests_tails_dbl();
#endif
    d_tests_tails_ldbl();
    d_tests_quad();
#if !D_MATH_DBL_EVAL_WIDE
    d_tests_bound_dbl();
#endif
    d_tests_bound_ldbl();

    // with no last phase these are what the pairs make of them
#if D_TESTS_SETTLED
    d_tests_hard_f();
#if !D_MATH_DBL_EVAL_WIDE
    d_tests_hard_dbl();
#endif
    d_tests_hard_ldbl();
#else
    (void)d_tests_hard_f;
#if !D_MATH_DBL_EVAL_WIDE
    (void)d_tests_hard_dbl;
#endif
    (void)d_tests_hard_ldbl;
#endif

    printf("t_big_functions: %ld checks, %ld failures\n", g_checks,
           g_failures);

    return (g_failures == 0) ? 0 : 1;
}
