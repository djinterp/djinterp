/*******************************************************************************
* djinterp [math]                                                    t_stumpff.c
*
*   Conformance harness for c/math/stumpff.h, the double family's Stumpff
* functions c0 to c7 (chunk 77, step 55):
*   - stumpff(k, z) exactly c_k(z) at 1,200 bits and more, rounded, for each
*     k at every argument of math_tests_stumpff_refs.h - random ones over
*     each path's range, the doubles nearest the zeros of c0, c1 and c2, the
*     arguments nearest a midpoint among some 4,800,000 random ones, and the
*     edges: 0 and the tiny, 4 and -4 where the path changes, the overflow
*     of each c_k and the start of its subnormal values, the largest; and
*     stumpff_each(z, 8, c) the same eight values. The longest run checked,
*     how near a midpoint the nearest value lies, is printed;
*   - stumpff_each(z, n, c) writing c0 to c(n-1) and nothing past them, for
*     each n from 1 to 8, and returning n;
*   - at four thousand random arguments over each path's range, the batch
*     the singles, bit for bit, and the inequalities the true values keep,
*     which a correct rounding keeps: c_k(z) at most 1/k! for z > 0 and at
*     least it for z < 0, |c0| and |c1| at most 1 for z > 0, and c_k not
*     below 0 for k >= 2;
*   - the first phase in pairs of doubles (chunk 81, S607): at 1,000 random
*     arguments over its ranges, each value it decides, alone and in the
*     batch, the big float's value rounded, bit for bit, and its share of
*     the values at least 99.5%; past its ranges it decides nothing;
*   - the specials: NaN and a k outside [0, 7] give NaN, a zero gives 1/k!,
*     -inf and z below -1210000 give +inf, +inf gives NaN for c0 and +0 for
*     the rest; stumpff_each with n outside [1, 8] returns 0 and writes
*     nothing.
*   Where double is evaluated wider than double, a 32-bit x87, the
* functions refuse to compile, as reduce_half_pi does: nothing is checked,
* and the harness says so.
*
*   Compiled as C++ from C++14, it checks that each function is a constant
* expression with the bits it has at run time, through each path. It needs
* no 64-bit integer - its random numbers come from math_tests_random.h, the
* same in every build - so that ISO-strict C++98 on a 32-bit target builds
* it too.
*
*   Build (from the repo root), at any language level from C99:
*     export CPATH="$(python3 scripts/ci/re_std_root.py --include)"
*     cc -std=c99 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinc             \
*        tests/djinterp/modules/math/c/real/t_stumpff.c -o t_stumpff -lm
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/math/c/real/t_stumpff.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.05
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <float.h>   // DBL_MAX, DBL_EPSILON
#include <math.h>    // ldexp, floor, isnan, INFINITY, NAN
#include <stdio.h>   // printf
#include <string.h>  // memcmp
// djinterp
// unit under test
#include "../../../../../../inc/djinterp/modules/math/c/real/stumpff.h"
// tests
#include "../math_tests_random.h"        // d_tests_seed, d_tests_top ...
#include "../math_tests_stumpff_refs.h"  // g_ref_stumpff_random ... _edges

static long g_checks   = 0;
static long g_failures = 0;

#if !D_MATH_DBL_EVAL_WIDE

static void
d_tests_expect(
    bool        _ok,
    const char* _what,
    double      _value,
    int         _line
)
{
    ++g_checks;

    // report the first few failures with what was checked, and where
    if (!_ok)
    {
        ++g_failures;

        if (g_failures <= 40)
        {
            printf("  FAIL line %d: %s (%.17g)\n", _line, _what, _value);
        }
    }

    return;
}

#define D_TESTS_EXPECT(ok, what, value)                                       \
    d_tests_expect((ok), (what), (double)(value), __LINE__)

// the number of elements of an array
#define D_TESTS_COUNT(array)                                                   \
    (sizeof(array) / sizeof((array)[0]))

// bit-for-bit, NaN equal to NaN, -0 distinct from +0
static bool
d_tests_same_dbl(double _a, double _b)
{
    return ( (memcmp(&_a, &_b, sizeof(_a)) == 0) ||
             (isnan(_a) && isnan(_b)) );
}

// a reference's double, (a 2^48 + b 2^24 + c) 2^e, or the infinity of a's
// sign where e is 1024
static double
d_tests_value(
    const struct dj_tests_circular_value* _v
)
{
    const double m = ( (((double)_v->a * 16777216.0) + (double)_v->b) *
                       16777216.0 ) + (double)_v->c;

    if (_v->e == 1024)
    {
        return (_v->a < 0) ? -(double)INFINITY
                           : (double)INFINITY;
    }

    return ldexp(m, _v->e);
}

// 1/k!, rounded, for 0 <= k <= 7: c_k(0)
static double
d_tests_inverse_factorial(
    int _k
)
{
    static const double v[8] = { 1.0, 1.0, 0.5, 1.0 / 6.0, 1.0 / 24.0,
                                 1.0 / 120.0, 1.0 / 720.0, 1.0 / 5040.0 };

    return v[_k];
}

// d_tests_group
//   one group of math_tests_stumpff_refs.h: each c_k by stumpff and by
// stumpff_each exactly the reference; at every sixteenth argument and at
// each edge, stumpff_each for each count from 1 to 8 writing those values
// and nothing past them. Prints the longest run checked.
static void
d_tests_group(
    const char*                        _name,
    const struct dj_tests_stumpff_ref* _refs,
    size_t                             _count,
    bool                               _every_count
)
{
    int    longest = 0;
    size_t i       = 0;

    for (i = 0; i < _count; ++i)
    {
        // stored, so that no compiler sees z and folds the work
        volatile double z_v = d_tests_value(&_refs[i].z);
        const double    z   = z_v;
        double          c[8];
        int             k = 0;
        int             n = 0;

        longest = (_refs[i].run > longest) ? _refs[i].run
                                           : longest;

        for (k = 0; k < 8; ++k)
        {
            D_TESTS_EXPECT(d_tests_same_dbl(d_math_stumpff_dbl(k, z),
                                            d_tests_value(&_refs[i].c[k])),
                           "stumpff correctly rounded at a reference", z);
        }

        D_TESTS_EXPECT(d_math_stumpff_each_dbl(z, 8, c) == 8,
                       "stumpff_each returns its count", z);

        for (k = 0; k < 8; ++k)
        {
            D_TESTS_EXPECT(d_tests_same_dbl(c[k],
                                            d_tests_value(&_refs[i].c[k])),
                           "stumpff_each correctly rounded at a reference",
                           z);
        }

        if ( (!_every_count) && ((i % 16) != 0) )
        {
            continue;
        }

        for (n = 1; n <= 8; ++n)
        {
            double each[9];
            bool   same = true;

            for (k = 0; k < 9; ++k)
            {
                each[k] = -7.0;
            }

            D_TESTS_EXPECT(d_math_stumpff_each_dbl(z, n, each) == n,
                           "stumpff_each returns its count", z);

            for (k = 0; k < n; ++k)
            {
                same = same && d_tests_same_dbl(each[k],
                                                d_tests_value(
                                                    &_refs[i].c[k]));
            }

            for (k = n; k < 9; ++k)
            {
                same = same && (each[k] == -7.0);
            }

            D_TESTS_EXPECT(same, "stumpff_each writes its count's values "
                                 "and nothing past them", z);
        }
    }

    printf("%s: %lu arguments, eight values each; the longest run after a "
           "round bit %d\n", _name, (unsigned long)_count, longest);

    return;
}

// d_tests_refs
//   every group of math_tests_stumpff_refs.h.
static void
d_tests_refs(void)
{
    d_tests_group("references, random", g_ref_stumpff_random,
                  D_TESTS_COUNT(g_ref_stumpff_random), false);
    d_tests_group("references near the zeros", g_ref_stumpff_near,
                  D_TESTS_COUNT(g_ref_stumpff_near), false);
    d_tests_group("references nearest a midpoint", g_ref_stumpff_hard,
                  D_TESTS_COUNT(g_ref_stumpff_hard), false);
    d_tests_group("references at the edges", g_ref_stumpff_edges,
                  D_TESTS_COUNT(g_ref_stumpff_edges), true);

    return;
}

// a random number uniform in [0, 1)
static double
d_tests_unit(void)
{
    return (double)d_tests_top(53) * (DBL_EPSILON / 2.0);
}

// d_tests_random
//   _count random arguments, a quarter over each of (-4, 4), [4, 2^64),
// [2^64, DBL_MAX] and [-2^20, -4]: the batch the singles, bit for bit, and
// the inequalities the true values keep.
static void
d_tests_random(
    long _count
)
{
    long i = 0;

    for (i = 0; i < _count; ++i)
    {
        const int    range = (int)(i % 4);
        const double u     = d_tests_unit();
        double       z     = 0.0;
        double       c[8];
        bool         same  = true;
        bool         order = true;
        int          k     = 0;

        switch (range)
        {
            case 0:
                z = (8.0 * u) - 4.0;
                break;
            case 1:
                z = ldexp(1.0 + d_tests_unit(), 2 + (int)floor(62.0 * u));
                break;
            case 2:
                z = ldexp(1.0 + d_tests_unit(), 64 + (int)floor(960.0 * u));
                break;
            default:
                z = -ldexp(1.0 + d_tests_unit(), 2 + (int)floor(18.0 * u));
                break;
        }

        (void)d_math_stumpff_each_dbl(z, 8, c);

        for (k = 0; k < 8; ++k)
        {
            const double single = d_math_stumpff_dbl(k, z);
            const double f      = d_tests_inverse_factorial(k);

            same = same && d_tests_same_dbl(single, c[k]);

            // c_k(z) = 1/k! - z c_(k+2)(z), and c_(k+2) >= 0
            order = order && ( (z > 0.0) ? (single <= f)
                                         : (single >= f) );

            if (k >= 2)
            {
                order = order && (single >= 0.0);
            }
            else if (z > 0.0)
            {
                order = order && (single <= 1.0) && (single >= -1.0);
            }
        }

        D_TESTS_EXPECT(same, "stumpff_each the singles, bit for bit, at a "
                             "random argument", z);
        D_TESTS_EXPECT(order, "the true values' inequalities kept at a "
                              "random argument", z);
    }

    printf("random arguments: %ld, the batch the singles\n", _count);

    return;
}

// d_tests_big
//   c_k(_z) by the big float alone, rounded once: the value the first phase
// must give where it decides.
static double
d_tests_big(
    int    _k,
    double _z
)
{
    if ( (_z < 4.0) && (_z > -4.0) )
    {
        return d_internal_math_big_round_dbl(
                   d_internal_math_stumpff_series_dbl(_k, _z));
    }

    return d_internal_math_big_round_dbl(
               d_internal_math_stumpff_closed_dbl(
                   d_internal_math_stumpff_base_of_dbl(_z), _k));
}

// d_tests_first_phase
//   _count random arguments, a quarter over each of (-4, 4), the tiny, [4,
// 2^52) and [-2^18, -4], the last two by binades: each value the first
// phase decides, alone (one1) and in the batch of eight (each1), the big
// float's value rounded, bit for bit, and the share each decides at least
// 99.5%; then the ranges' ends, where past them it decides nothing.
static void
d_tests_first_phase(
    long _count
)
{
    long   values  = 0;
    long   singles = 0;
    long   batches = 0;
    long   i       = 0;
    int    k       = 0;

    for (i = 0; i < _count; ++i)
    {
        const int    range = (int)(i % 4);
        const double u     = d_tests_unit();
        double       z     = 0.0;
        double       out[8];
        bool         same  = true;
        int          mask  = 0;

        switch (range)
        {
            case 0:
                z = (8.0 * u) - 4.0;
                break;
            case 1:
                z = ldexp(1.0 + d_tests_unit(), -1 - (int)floor(1069.0 * u));
                z = ((i % 8) == 1) ? z : -z;
                break;
            case 2:
                z = ldexp(1.0 + d_tests_unit(), 2 + (int)floor(50.0 * u));
                break;
            default:
                z = -ldexp(1.0 + d_tests_unit(), 2 + (int)floor(16.0 * u));
                break;
        }

        mask = d_internal_math_stumpff_each1_dbl(z, 8, out);

        for (k = 0; k < 8; ++k)
        {
            const double big = d_tests_big(k, z);
            double       one = 0.0;

            ++values;

            if (d_internal_math_stumpff_one1_dbl(k, z, &one))
            {
                ++singles;
                same = same && d_tests_same_dbl(one, big);
            }

            if ((mask & (1 << k)) != 0)
            {
                ++batches;
                same = same && d_tests_same_dbl(out[k], big);
            }
        }

        D_TESTS_EXPECT(same, "the first phase's values the big float's, "
                             "alone and in the batch", z);
    }

    D_TESTS_EXPECT((double)singles >= (0.995 * (double)values),
                   "the first phase alone decides 99.5% of the values",
                   (double)singles / (double)values);
    D_TESTS_EXPECT((double)batches >= (0.995 * (double)values),
                   "the batch's first phase decides 99.5% of the values",
                   (double)batches / (double)values);

    {
        // the last arguments in its ranges, and the first past them
        const double inside[4]  = { 4503599627370495.0, -262144.0,
                                    3.9999999999999996, -4.0 };
        const double outside[3] = { 4503599627370496.0,
                                    -262144.00000000006, 1.0e300 };
        double       out[8];
        double       one = 0.0;
        bool         ends = true;
        int          j    = 0;

        for (j = 0; j < 4; ++j)
        {
            ends = ends &&
                   (d_internal_math_stumpff_each1_dbl(inside[j], 8, out) != 0);
        }

        for (j = 0; j < 3; ++j)
        {
            ends = ends &&
                   (d_internal_math_stumpff_each1_dbl(outside[j], 8, out) == 0);

            for (k = 0; k < 8; ++k)
            {
                ends = ends &&
                       !d_internal_math_stumpff_one1_dbl(k, outside[j], &one);
            }
        }

        D_TESTS_EXPECT(ends, "the first phase computes up to its ranges' "
                             "ends and decides nothing past them", 0);
    }

    printf("first phase: %ld values at %ld random arguments; %.4f decided "
           "alone, %.4f in the batch\n", values, _count,
           (double)singles / (double)values,
           (double)batches / (double)values);

    return;
}

// d_tests_specials
//   NaN, the infinities, the zeros, a k outside [0, 7], z below -1210000,
// and stumpff_each's counts outside [1, 8].
static void
d_tests_specials(void)
{
    volatile double nan_v  = (double)NAN;
    volatile double inf_v  = (double)INFINITY;
    volatile double zero_v = 0.0;
    const double    nan_d  = nan_v;
    const double    inf_d  = inf_v;
    const double    zero_d = zero_v;
    const double    below[3] = { -1210000.0000000002, -1.0e10, -DBL_MAX };
    double          c[9];
    int             k = 0;
    int             i = 0;

    for (k = 0; k < 8; ++k)
    {
        const double f = d_tests_inverse_factorial(k);

        D_TESTS_EXPECT(isnan(d_math_stumpff_dbl(k, nan_d)),
                       "stumpff(k, NaN) is NaN", k);
        D_TESTS_EXPECT(d_tests_same_dbl(d_math_stumpff_dbl(k, zero_d), f),
                       "stumpff(k, 0) is 1/k!", k);
        D_TESTS_EXPECT(d_tests_same_dbl(d_math_stumpff_dbl(k, -zero_d), f),
                       "stumpff(k, -0) is 1/k!", k);
        D_TESTS_EXPECT(d_tests_same_dbl(d_math_stumpff_dbl(k, -inf_d),
                                        (double)INFINITY),
                       "stumpff(k, -inf) is +inf", k);
        D_TESTS_EXPECT(d_tests_same_dbl(d_math_stumpff_dbl(k, inf_d),
                                        (k == 0) ? (double)NAN
                                                 : 0.0),
                       "stumpff(k, +inf): NaN for c0, +0 for the rest", k);

        for (i = 0; i < 3; ++i)
        {
            D_TESTS_EXPECT(d_tests_same_dbl(d_math_stumpff_dbl(k, below[i]),
                                            (double)INFINITY),
                           "stumpff(k, z) is +inf below -1210000", below[i]);
        }
    }

    {
        const int bad[5] = { -1, 8, 9, 1000, -1000 };

        for (i = 0; i < 5; ++i)
        {
            D_TESTS_EXPECT(isnan(d_math_stumpff_dbl(bad[i], 0.5))    &&
                           isnan(d_math_stumpff_dbl(bad[i], 100.0))  &&
                           isnan(d_math_stumpff_dbl(bad[i], -100.0)),
                           "a k outside [0, 7] gives NaN", bad[i]);
        }
    }

    {
        const int bad[4] = { 0, -1, 9, 1000 };

        for (i = 0; i < 4; ++i)
        {
            bool untouched = true;

            for (k = 0; k < 9; ++k)
            {
                c[k] = -7.0;
            }

            D_TESTS_EXPECT(d_math_stumpff_each_dbl(2.0, bad[i], c) == 0,
                           "stumpff_each returns 0 for a count outside "
                           "[1, 8]", bad[i]);

            for (k = 0; k < 9; ++k)
            {
                untouched = untouched && (c[k] == -7.0);
            }

            D_TESTS_EXPECT(untouched, "stumpff_each writes nothing for a "
                                      "count outside [1, 8]", bad[i]);
        }
    }

    {
        const double specials[4] = { nan_d, inf_d, -inf_d, -1.0e10 };

        for (i = 0; i < 4; ++i)
        {
            bool same = true;

            D_TESTS_EXPECT(d_math_stumpff_each_dbl(specials[i], 8, c) == 8,
                           "stumpff_each returns its count at a special",
                           specials[i]);

            for (k = 0; k < 8; ++k)
            {
                same = same && d_tests_same_dbl(
                                   c[k], d_math_stumpff_dbl(k, specials[i]));
            }

            D_TESTS_EXPECT(same, "stumpff_each the singles at a special",
                           specials[i]);
        }
    }

    return;
}

#if ( defined(__cplusplus) &&                                                 \
      (__cplusplus >= 201402L) )
// d_tests_each_at
//   c_k(_z) by stumpff_each, for a constant evaluation of the batch.
static constexpr double
d_tests_each_at(
    double _z,
    int    _k
)
{
    double c[8] = { 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0 };

    (void)d_math_stumpff_each_dbl(_z, 8, c);

    return c[_k];
}

// each path, at compile time: the series; the tiny, whose c0 lies within
// 2^-110 of a midpoint; the circle, and far along it; the hyperbola, and
// its overflow; the batch, on the circle and on the series
static constexpr double g_cseries    = d_math_stumpff_dbl(2, 0.5);
static constexpr double g_ctiny      =
    d_math_stumpff_dbl(0, 1.0 / 9007199254740992.0);
static constexpr double g_ccircle    = d_math_stumpff_dbl(3, 10.0);
static constexpr double g_cfar       = d_math_stumpff_dbl(1, 1.0e300);
static constexpr double g_chyperbola = d_math_stumpff_dbl(7, -1000.0);
static constexpr double g_coverflow  = d_math_stumpff_dbl(0, -1209999.0);
static constexpr double g_ceach      = d_tests_each_at(100.0, 5);
static constexpr double g_ceach_near = d_tests_each_at(-3.5, 6);

// d_tests_constant_evaluation
//   the constants above against the same calls at run time.
static void
d_tests_constant_evaluation(void)
{
    volatile double v[8] = { 0.5, 1.0 / 9007199254740992.0, 10.0, 1.0e300,
                             -1000.0, -1209999.0, 100.0, -3.5 };

    D_TESTS_EXPECT( (d_tests_same_dbl(g_cseries,
                                      d_math_stumpff_dbl(2, v[0])))        &&
                    (d_tests_same_dbl(g_ctiny,
                                      d_math_stumpff_dbl(0, v[1])))        &&
                    (d_tests_same_dbl(g_ccircle,
                                      d_math_stumpff_dbl(3, v[2])))        &&
                    (d_tests_same_dbl(g_cfar,
                                      d_math_stumpff_dbl(1, v[3])))        &&
                    (d_tests_same_dbl(g_chyperbola,
                                      d_math_stumpff_dbl(7, v[4])))        &&
                    (d_tests_same_dbl(g_coverflow,
                                      d_math_stumpff_dbl(0, v[5])))        &&
                    (d_tests_same_dbl(g_ceach, d_tests_each_at(v[6], 5)))  &&
                    (d_tests_same_dbl(g_ceach_near,
                                      d_tests_each_at(v[7], 6))),
                    "constant evaluation agrees with the run time: "
                    "stumpff and stumpff_each, through each path", 0);

    return;
}
#endif  // C++14

#endif  // !D_MATH_DBL_EVAL_WIDE

int
main(void)
{
    // the generator's start, the word 0x2545F4914F6CDD1D
    d_tests_seed(0x2545F491u, 0x4F6CDD1Du);
#if !D_MATH_DBL_EVAL_WIDE
    d_tests_refs();
    d_tests_random(4000L);
    d_tests_first_phase(1000L);
    d_tests_specials();
#if ( defined(__cplusplus) &&                                                 \
      (__cplusplus >= 201402L) )
    d_tests_constant_evaluation();
#endif
#else
    printf("double evaluated wider than double: stumpff and stumpff_each "
           "refuse to compile; nothing checked\n");
#endif  // !D_MATH_DBL_EVAL_WIDE

    printf("t_stumpff: %ld checks, %ld failures\n", g_checks, g_failures);

    return (g_failures == 0) ? 0 : 1;
}
