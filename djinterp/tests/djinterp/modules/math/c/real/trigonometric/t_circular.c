/*******************************************************************************
* djinterp [math]                                                   t_circular.c
*
*   Conformance harness for c/math/circular.h, the double family's reduction
* by pi/2, its wrapping of an angle into one turn (chunk 69, step 55), its
* sine and cosine (chunk 71) and its tangent (chunk 78):
*   - wrap_pi and wrap_two_pi exactly the angle at 1,400 bits, rounded, at
*     every argument of math_tests_circular_refs.h - random ones over every
*     binade, the doubles nearest a multiple of pi/2, 242 whose angle lies
*     within 2^-100 of a rounding midpoint, the edges - and each path alone:
*     the fixed path's value is the reference at every argument it takes,
*     and the pair path's wherever it decides; the pair path must decline
*     each angle within 2^-100.5 of a midpoint (S513). How many each path
*     decides is printed;
*   - the same at each binade's hardest angle (math_tests_wrap_refs.h):
*     for each binade of x, the argument whose angle lies nearest a
*     rounding midpoint, which the search that leaves out no double found,
*     and wrap_pi's nearest where that lies past pi, 1,736 in all, the pair
*     path declining the 1,642 within 2^-100.5 (S558, S560);
*   - reduce_half_pi's quadrant the reference's, and its pair within 2^-102
*     of x less that many quarter turns, relatively (S512);
*   - at a million random arguments below 2^40 and two hundred thousand over
*     the whole range, each wrap the fixed path's value, bit for bit; below
*     2^31, the reduction's two paths within 2^-101 of each other;
*   - each path by name and each precision at every argument of
*     math_tests_reduce_refs.h, r to 232 bits (S563 to S566): Cody and
*     Waite's pair within 2^-103 below 2^31 and NaN from it, Payne and
*     Hanek's within 2^-102, the fixed path's word[] within 3.08 units of
*     2^-224 and its three parts within 2^-158, its pair within 2^-105, the
*     quadrant and sign the reference's; reduce_half_pi_with's options each
*     the paths' bits, word[] 0 but for the fixed precision; and, at two
*     hundred thousand random arguments, reduce_half_pi and the sine's
*     first phase reducing by the path cfg_circular.h's knobs name, which
*     tools/knobs_c76.sh sets in turn; and the same bits in every build,
*     one that fuses a multiply and an add among them (S570), at a half,
*     where Cody and Waite's k is the integer nearest x inv, and past 2^31;
*   - wrap_180 and wrap_360 against the C library's remainder and fmod,
*     which are exact, at a million random arguments and the edges (S514);
*   - the specials: NaN and the infinities give NaN, a zero's sign is kept,
*     |x| below pi is x itself for wrap_pi and x in [0, 2 pi) for
*     wrap_two_pi, x just below 0 the double nearest 2 pi;
*   - the sine and cosine, correctly rounded (chunk 71): sin_pure, cos_pure and
*     sincos exactly sin x and cos x at 1,400 bits, rounded, at every
*     argument of math_tests_sincos_refs.h - random ones over every binade
*     and each path's range, the doubles nearest k pi/2 and k pi/4, 160 at
*     which the first phase declines and the published hardest cases, the
*     edges - and each phase alone: the
*     last phase's value is the reference everywhere, and the first
*     phase's wherever it decides; the first phase must decline each value
*     within 2^-69 of a midpoint. How many it decides is printed;
*   - at two hundred thousand random arguments below 2^40 and twenty
*     thousand over the whole range, sin_pure and cos_pure the last phase's
*     value, bit for bit, and the plain sin and cos the same as they;
*   - the sine's specials: NaN and the infinities give NaN, a zero is its
*     own sine and its cosine 1, below 2^-26 sin x is x and below 2^-27
*     cos x is 1;
*   - the small arguments' path (chunk 82, S613): at 100,000 random
*     arguments from 2^-27 to pi/4's double, half by binades, half uniform,
*     the small pair at |x| the pair at (|x|, 0), its high part's bits and
*     its low part's value, for sin and cos, and each rounded alike; sin,
*     tan and sincos's sine at -|x| the negatives of theirs at |x|, cos and
*     sincos's cosine the same; and sincos each of sin and cos;
*   - the tangent, correctly rounded (chunk 78): tan_pure and the plain tan
*     exactly tan x at 1,400 bits, rounded, at every argument of
*     math_tests_tan_refs.h - random ones over every binade and [-10, 10],
*     the doubles nearest k pi/2 and k pi/2 + pi/4, 160 at which the first
*     phase declines and the published hardest cases, the edges - and each
*     phase alone: the last phase's value is the reference at every
*     argument from 2^-27, and the first phase's wherever it decides; the
*     first phase must decline each value within 2^-69 of a midpoint. How
*     many it decides is printed;
*   - at two hundred thousand random arguments below 2^40 and twenty
*     thousand over the whole range, tan_pure the last phase's value, bit
*     for bit, and the plain tan the same as it;
*   - the tangent's specials: NaN and the infinities give NaN, a zero is
*     its own tangent, below 2^-27 tan x is x, and just below 2^-26 it is
*     not.
*   Where double is evaluated wider than double, a 32-bit x87, the wraps,
* the sine and the tangent take their fixed path alone, which must give the
* same bits, and reduce_half_pi and its forms in doubles refuse to compile:
* their checks, the pair path's and the first phase's are skipped, and the
* harness says so, reduce_half_pi_fixed's kept; there the plain sin, cos
* and tan remain the C library's.
*
*   Compiled as C++ from C++14, it checks that every function is a constant
* expression with the bits it has at run time, through each path. It needs
* no 64-bit integer - its random numbers come from math_tests_random.h, the
* same in every build - so that ISO-strict C++98 on a 32-bit target builds
* it too.
*
*   Build (from the repo root), at any language level from C99:
*     cc -std=c99 -O2 -Wall -Wextra -Werror -pedantic-errors -Iinc             \
*        tests/djinterp/modules/math/c/real/trigonometric/t_circular.c -o t_circular -lm
*
*
* path:      /tests/djinterp/modules/math/c/real/trigonometric/t_circular.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.27
*                                                            revised: 2026.12.11
*******************************************************************************/
// std
#include <float.h>   // DBL_MAX, DBL_MIN, DBL_EPSILON
#include <math.h>    // remainder, fmod, ldexp, isnan, nextafter
#include <stdio.h>   // printf
#include <string.h>  // memcmp
// djinterp
// unit under test
#include "../../../../../../../inc/djinterp/modules/math/c/real/trigonometric/circular.h"
// re_std
#include "../../../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t
// tests
#include "../../math_tests_circular_refs.h"  // g_ref_circular_random ... _edges
#include "../../math_tests_random.h"         // d_tests_seed, d_tests_top ...
#include "../../math_tests_reduce_refs.h"    // g_ref_reduce
#include "../../math_tests_sincos_refs.h"    // g_ref_sincos_random ... _edges
#include "../../math_tests_tan_refs.h"       // g_ref_tan_random ... _edges
#include "../../math_tests_wrap_refs.h"      // g_ref_wrap_hardest

// the C library's exact remainder and fmod, called through volatile
// pointers, so that no compiler substitutes its own evaluation
static double (*volatile g_remainder)(double, double) = remainder;
static double (*volatile g_fmod)(double, double)      = fmod;
#if D_MATH_LIBRARY_EVERYWHERE
// and its sin, cos and tan, which the plain names are under
// D_CFG_MATH_LIBRARY 1
static double (*volatile g_sin)(double)               = sin;
static double (*volatile g_cos)(double)               = cos;
static double (*volatile g_tan)(double)               = tan;
#endif  // D_MATH_LIBRARY_EVERYWHERE

static long g_checks   = 0;
static long g_failures = 0;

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

// a reference's double, (a 2^48 + b 2^24 + c) 2^e
static double
d_tests_value(
    const struct dj_tests_circular_value* _v
)
{
    const double m = ( (((double)_v->a * 16777216.0) + (double)_v->b) *
                       16777216.0 ) + (double)_v->c;

    return ldexp(m, _v->e);
}

// a random double whose magnitude is 2^u, u uniform in [_lo, _hi), of
// either sign
static double
d_tests_log_uniform(
    double _lo,
    double _hi
)
{
    const double u = _lo + ((_hi - _lo) * ((double)d_tests_top(53) *
                                           (DBL_EPSILON / 2.0)));
    const double m = 1.0 + ((double)d_tests_top(52) * DBL_EPSILON);
    const double x = ldexp(m, (int)floor(u));

    return (d_tests_bit() != 0u) ? -x : x;
}

// pi's double and 2 pi's, each below its value
static const double g_pi_d     = 3.141592653589793;
static const double g_two_pi_d = 6.283185307179586;

// d_tests_fixed_takes
//   whether the wraps' fixed path is defined at _x for the form _upper:
// outside the turn the function returns itself, and past -2^-60.
static bool
d_tests_fixed_takes(
    double _x,
    bool   _upper
)
{
    if (_upper)
    {
        return ( (_x > g_two_pi_d) ||
                 (_x <= -(1.0 / 1152921504606846976.0)) );
    }

    return ( (_x > g_pi_d) || (_x < -g_pi_d) );
}

// d_tests_group
//   one group of math_tests_circular_refs.h: both wraps exactly the
// reference, the fixed path alone at every argument it takes, the pair path
// wherever it decides, declining where the reference says it must; and
// reduce_half_pi's quadrant and pair. Prints how many each path decides.
static void
d_tests_group(
    const char*                         _name,
    const struct dj_tests_circular_ref* _refs,
    size_t                              _count
)
{
    long   pair  = 0;
    long   fixed = 0;
    size_t i     = 0;

    for (i = 0; i < _count; ++i)
    {
        // stored, so that no compiler sees x and folds the work
        volatile double x_v = d_tests_value(&_refs[i].x);
        const double    x   = x_v;
        const double    p   = d_tests_value(&_refs[i].p);
        const double    t   = d_tests_value(&_refs[i].t);
        int             form = 0;

        D_TESTS_EXPECT(d_tests_same_dbl(d_math_wrap_pi_dbl(x), p),
                       "wrap_pi correctly rounded at a reference", x);
        D_TESTS_EXPECT(d_tests_same_dbl(d_math_wrap_two_pi_dbl(x), t),
                       "wrap_two_pi correctly rounded at a reference", x);

        for (form = 0; form < 2; ++form)
        {
            const bool   upper = (form == 1);
            const double want  = upper ? t : p;

            if (!d_tests_fixed_takes(x, upper))
            {
                continue;
            }

            D_TESTS_EXPECT(d_tests_same_dbl(
                               d_internal_math_wrap_fixed_dbl(x, upper), want),
                           "the wraps' fixed path, at every argument it "
                           "takes", x);
#if !D_MATH_DBL_EVAL_WIDE
            {
                const struct dj_internal_math_wrap_result_dbl one =
                    d_internal_math_wrap_pair_dbl(x, upper);

                D_TESTS_EXPECT( (!one.decided) ||
                                (d_tests_same_dbl(one.value, want)),
                                "the wraps' pair path, where it decides", x);
                D_TESTS_EXPECT( ((_refs[i].fixed & (upper ? 2 : 1)) == 0) ||
                                (!one.decided),
                                "the wraps' pair path declines an angle "
                                "within 2^-100.5 of a midpoint", x);
                ++(*(one.decided ? &pair : &fixed));
            }
#else
            ++fixed;
#endif  // !D_MATH_DBL_EVAL_WIDE
        }

#if !D_MATH_DBL_EVAL_WIDE
        {
            const double rh = d_tests_value(&_refs[i].rh);
            const double rl = d_tests_value(&_refs[i].rl);
            int          q  = -1;
            const struct dj_math_dd r = d_math_reduce_half_pi_dbl(x, &q);
            // the pairs' difference, each part's exact where they agree
            const double d  = (r.high - rh) + (r.low - rl);
            const double ad = (d < 0.0) ? -d : d;
            const double ar = (rh < 0.0) ? -rh : rh;

            D_TESTS_EXPECT(q == _refs[i].q,
                           "reduce_half_pi's quadrant at a reference", x);
            D_TESTS_EXPECT(ad <= (ar *
                                  (1.0 / 5070602400912917605986812821504.0)),
                           "reduce_half_pi within 2^-102 at a reference", x);
        }
#endif  // !D_MATH_DBL_EVAL_WIDE
    }

    printf("double: the wraps at %lu %s references; of the wraps the fixed "
           "path takes, the pair path decides %ld, the fixed path %ld\n",
           (unsigned long)_count, _name, pair, fixed);

    return;
}

// d_tests_refs
//   every group of math_tests_circular_refs.h.
static void
d_tests_refs(void)
{
    d_tests_group("random", g_ref_circular_random,
                  D_TESTS_COUNT(g_ref_circular_random));
    d_tests_group("near", g_ref_circular_near,
                  D_TESTS_COUNT(g_ref_circular_near));
    d_tests_group("hard", g_ref_circular_hard,
                  D_TESTS_COUNT(g_ref_circular_hard));
    d_tests_group("edge", g_ref_circular_edges,
                  D_TESTS_COUNT(g_ref_circular_edges));

    return;
}

// d_tests_hardest
//   math_tests_wrap_refs.h, each binade's hardest angle, which the search
// that leaves out no double found (S558): both wraps exactly the reference,
// the fixed path alone at every argument it takes, the pair path wherever
// it decides, declining where the reference says it must. Prints how many
// each path decides.
static void
d_tests_hardest(void)
{
    const size_t count = D_TESTS_COUNT(g_ref_wrap_hardest);
    long         pair  = 0;
    long         fixed = 0;
    size_t       i     = 0;

    for (i = 0; i < count; ++i)
    {
        const struct dj_tests_wrap_ref* r = &g_ref_wrap_hardest[i];
        // stored, so that no compiler sees x and folds the work
        volatile double x_v  = d_tests_value(&r->x);
        const double    x    = x_v;
        const double    p    = d_tests_value(&r->p);
        const double    t    = d_tests_value(&r->t);
        int             form = 0;

        D_TESTS_EXPECT(d_tests_same_dbl(d_math_wrap_pi_dbl(x), p),
                       "wrap_pi correctly rounded at a hardest angle", x);
        D_TESTS_EXPECT(d_tests_same_dbl(d_math_wrap_two_pi_dbl(x), t),
                       "wrap_two_pi correctly rounded at a hardest angle", x);

        for (form = 0; form < 2; ++form)
        {
            const bool   upper = (form == 1);
            const double want  = upper ? t : p;

            if (!d_tests_fixed_takes(x, upper))
            {
                continue;
            }

            D_TESTS_EXPECT(d_tests_same_dbl(
                               d_internal_math_wrap_fixed_dbl(x, upper), want),
                           "the wraps' fixed path, at a hardest angle", x);
#if !D_MATH_DBL_EVAL_WIDE
            {
                const struct dj_internal_math_wrap_result_dbl one =
                    d_internal_math_wrap_pair_dbl(x, upper);

                D_TESTS_EXPECT( (!one.decided) ||
                                (d_tests_same_dbl(one.value, want)),
                                "the wraps' pair path, where it decides", x);
                D_TESTS_EXPECT( ((r->fixed & (upper ? 2 : 1)) == 0) ||
                                (!one.decided),
                                "the wraps' pair path declines an angle "
                                "within 2^-100.5 of a midpoint", x);
                ++(*(one.decided ? &pair : &fixed));
            }
#else
            ++fixed;
#endif  // !D_MATH_DBL_EVAL_WIDE
        }
    }

    printf("double: the wraps at %lu hardest angles, each binade's; of the "
           "wraps the fixed path takes, the pair path decides %ld, the "
           "fixed path %ld\n", (unsigned long)count, pair, fixed);

    return;
}

// d_tests_wraps_random
//   each wrap the fixed path's value, bit for bit, at _count random
// arguments of magnitude 2^-2 to 2^_top; prints how many wraps the fixed
// path takes and how many of those the pair path decided.
static void
d_tests_wraps_random(
    long   _count,
    double _top
)
{
    long taken = 0;
    long pair  = 0;
    long i     = 0;

    for (i = 0; i < _count; ++i)
    {
        volatile double x_v = d_tests_log_uniform(-2.0, _top);
        const double    x   = x_v;
        int             form = 0;

        for (form = 0; form < 2; ++form)
        {
            const bool   upper = (form == 1);
            const double got   = upper ? d_math_wrap_two_pi_dbl(x)
                                       : d_math_wrap_pi_dbl(x);

            if (!d_tests_fixed_takes(x, upper))
            {
                D_TESTS_EXPECT(d_tests_same_dbl(got, x),
                               "a wrap is x itself inside its turn", x);
                continue;
            }

            D_TESTS_EXPECT(d_tests_same_dbl(
                               got, d_internal_math_wrap_fixed_dbl(x, upper)),
                           "a wrap is its fixed path's value", x);
            ++taken;
#if !D_MATH_DBL_EVAL_WIDE
            pair += d_internal_math_wrap_pair_dbl(x, upper).decided ? 1 : 0;
#endif  // !D_MATH_DBL_EVAL_WIDE
        }
    }

    printf("double: the wraps at %ld random arguments to 2^%.0f, each the "
           "fixed path's value; of the %ld wraps it takes, the pair path "
           "decided %ld\n", _count, _top, taken, pair);

    return;
}

#if !D_MATH_DBL_EVAL_WIDE
// d_tests_reduce_paths
//   below 2^31, the reduction's pair path and its far path within 2^-101 of
// each other, relatively, at _count random arguments from 1/2; where the
// two quadrants differ, x 2/pi lying at a half, each r is about pi/4 and
// they differ by pi/2.
static void
d_tests_reduce_paths(
    long _count
)
{
    long apart = 0;
    long i     = 0;

    for (i = 0; i < _count; ++i)
    {
        volatile double x_v = d_tests_log_uniform(-1.0, 31.0);
        const double    x   = x_v;
        const struct dj_internal_math_angle_dbl a =
            d_internal_math_reduce_pair_dbl(x);
        const struct dj_internal_math_angle_dbl b =
            d_internal_math_reduce_far_dbl(x);
        const double ar = (b.r.high < 0.0) ? -b.r.high : b.r.high;

        if (a.quadrant == b.quadrant)
        {
            const double d  = (a.r.high - b.r.high) + (a.r.low - b.r.low);
            const double ad = (d < 0.0) ? -d : d;

            D_TESTS_EXPECT(ad <= (ar * (1.0 /
                                        2535301200456458802993406410752.0)),
                           "the reduction's two paths within 2^-101", x);
        }
        else
        {
            ++apart;
            D_TESTS_EXPECT( (ar > 0.78) && (ar < 0.79),
                            "the reduction's paths apart only at a half", x);
        }
    }

    printf("double: the reduction's two paths at %ld random arguments below "
           "2^31, within 2^-101 of each other; %ld at a half, a quadrant "
           "apart\n", _count, apart);

    return;
}
#endif  // !D_MATH_DBL_EVAL_WIDE

// dj_tests_units
//   struct: a value in units of 2^-224, below 2^224 units in magnitude: the
// magnitude in seven words of 32 bits, the lowest first, each held exactly
// in a double, and the sign.
struct dj_tests_units
{
    double w[7];
    bool   negative;
};

// d_tests_units_of_words
//   seven words of 32 bits, the lowest first, of sign _negative.
static struct dj_tests_units
d_tests_units_of_words(
    const unsigned long* _words,
    bool                 _negative
)
{
    struct dj_tests_units u;
    int i = 0;

    for (i = 0; i < 7; ++i)
    {
        u.w[i] = (double)_words[i];
    }

    u.negative = _negative;

    return u;
}

// d_tests_units_of
//   _x 2^224, rounded toward 0, |_x| < 1: each word peeled from the top,
// each step exact.
static struct dj_tests_units
d_tests_units_of(
    double _x
)
{
    struct dj_tests_units u;
    double y = (_x < 0.0) ? -_x : _x;
    int    i = 0;

    for (i = 6; i >= 0; --i)
    {
        y      *= 4294967296.0;
        u.w[i]  = floor(y);
        y      -= u.w[i];
    }

    u.negative = (_x < 0.0);

    return u;
}

// d_tests_units_less
//   whether |_a| < |_b|.
static bool
d_tests_units_less(
    struct dj_tests_units _a,
    struct dj_tests_units _b
)
{
    int i = 0;

    for (i = 6; i >= 0; --i)
    {
        if (_a.w[i] != _b.w[i])
        {
            return _a.w[i] < _b.w[i];
        }
    }

    return false;
}

// d_tests_units_add
//   _a + _b, exactly, the sum below 2^224 units in magnitude.
static struct dj_tests_units
d_tests_units_add(
    struct dj_tests_units _a,
    struct dj_tests_units _b
)
{
    struct dj_tests_units s;
    double carry = 0.0;
    int    i     = 0;

    if (_a.negative == _b.negative)
    {
        for (i = 0; i < 7; ++i)
        {
            const double t = (_a.w[i] + _b.w[i]) + carry;

            carry  = (t >= 4294967296.0) ? 1.0 : 0.0;
            s.w[i] = t - (carry * 4294967296.0);
        }

        s.negative = _a.negative;

        return s;
    }

    {
        // the larger magnitude less the smaller, of the larger's sign
        const bool                  swap = d_tests_units_less(_a, _b);
        const struct dj_tests_units hi   = swap ? _b : _a;
        const struct dj_tests_units lo   = swap ? _a : _b;

        for (i = 0; i < 7; ++i)
        {
            const double t = (hi.w[i] - lo.w[i]) - carry;

            carry  = (t < 0.0) ? 1.0 : 0.0;
            s.w[i] = t + (carry * 4294967296.0);
        }

        s.negative = hi.negative;
    }

    return s;
}

// d_tests_units_value
//   _a as a double, in units: near enough for a bound.
static double
d_tests_units_value(
    struct dj_tests_units _a
)
{
    double v = 0.0;
    int    i = 0;

    for (i = 6; i >= 0; --i)
    {
        v = (v * 4294967296.0) + _a.w[i];
    }

    return _a.negative ? -v : v;
}

// d_tests_units_off
//   in units of 2^-224, how far the sum of _parts lies from a reference's
// r, |r| 2^224 = word + frac / 256, of the reference's sign: each part
// rounded toward 0 to a unit where it has bits below one, so a part that is
// not a multiple of 2^-224 adds less than a unit.
static double
d_tests_units_off(
    const double*                      _parts,
    int                                _count,
    const struct dj_tests_reduce_ref*  _ref
)
{
    struct dj_tests_units s = d_tests_units_of(_parts[0]);
    struct dj_tests_units r =
        d_tests_units_of_words(_ref->word, _ref->negative == 0);
    int i = 0;

    // r here is -(the reference's word), so that s + r is s less the word
    for (i = 1; i < _count; ++i)
    {
        s = d_tests_units_add(s, d_tests_units_of(_parts[i]));
    }

    s = d_tests_units_add(s, r);

    return d_tests_units_value(s) -
           ( ((_ref->negative != 0) ? -1.0 : 1.0) *
             ((double)_ref->frac / 256.0) );
}

// d_tests_units_r
//   |r| 2^224 of a reference, near enough for a bound.
static double
d_tests_units_r(
    const struct dj_tests_reduce_ref* _ref
)
{
    return d_tests_units_value(d_tests_units_of_words(_ref->word, false)) +
           ((double)_ref->frac / 256.0);
}

// d_tests_reduction_is_nan
//   whether a reduction's result is NaN with quadrant 0 and word[] 0.
static bool
d_tests_reduction_is_nan(
    struct dj_math_reduction_dbl _r
)
{
    int i = 0;

    for (i = 0; i < 7; ++i)
    {
        if (_r.word[i] != 0ul)
        {
            return false;
        }
    }

    return isnan(_r.part[0]) && (_r.quadrant == 0);
}

// d_tests_reduce_fixed
//   reduce_half_pi_fixed at every reference of math_tests_reduce_refs.h
// (S566): its quadrant and sign the reference's, word[] within 3.08 units of
// 2^-224 of |r| 2^224, x's own fixed form, rounded down, up to pi/4's double;
// its three parts each at most half an ulp of the one before and within
// 2^-158 of r, relatively, and x itself up to pi/4's double. It compiles,
// and gives these, where double is evaluated wider than double too.
static void
d_tests_reduce_fixed(void)
{
    const size_t count = D_TESTS_COUNT(g_ref_reduce);
    double       worst = 0.0;
    double       rel   = 0.0;
    size_t       i     = 0;

    for (i = 0; i < count; ++i)
    {
        const struct dj_tests_reduce_ref* ref = &g_ref_reduce[i];
        // stored, so that no compiler sees x and folds the work
        volatile double x_v = d_tests_value(&ref->x);
        const double    x   = x_v;
        const double    ax  = (x < 0.0) ? -x : x;
        const struct dj_math_reduction_dbl f =
            d_math_reduce_half_pi_fixed_dbl(x);
        const struct dj_tests_units fw =
            d_tests_units_of_words(f.word, f.negative);
        const double* p  = f.part;
        const double  ur = d_tests_units_r(ref);
        const double  dw = d_tests_units_value(
                               d_tests_units_add(
                                   fw, d_tests_units_of_words(
                                           ref->word, ref->negative == 0))) -
                           ( ((ref->negative != 0) ? -1.0 : 1.0) *
                             ((double)ref->frac / 256.0) );
        const double  dt = d_tests_units_off(p, 3, ref);
        const double  adw = (dw < 0.0) ? -dw : dw;
        const double  adt = (dt < 0.0) ? -dt : dt;

        D_TESTS_EXPECT( (f.quadrant == ref->q) &&
                        (f.negative == (ref->negative != 0)),
                        "reduce_half_pi_fixed's quadrant and sign the "
                        "reference's", x);

        if (ax <= 0.7853981633974483)
        {
            bool same = true;
            int  k    = 0;

            for (k = 0; k < 7; ++k)
            {
                same = same && (f.word[k] == ref->word[k]);
            }

            D_TESTS_EXPECT( (d_tests_same_dbl(p[0], x))    &&
                            (d_tests_same_dbl(p[1], 0.0))  &&
                            (d_tests_same_dbl(p[2], 0.0)) && same,
                            "reduce_half_pi_fixed within pi/4: x itself, "
                            "its fixed form rounded down", x);
            continue;
        }

        D_TESTS_EXPECT(adw < 3.08,
                       "reduce_half_pi_fixed's word[] within 3.08 units "
                       "of 2^-224", x);
        D_TESTS_EXPECT( (adt <= (ldexp(ur, -158) + 1.0))  &&
                        ( (p[1] == 0.0) ||
                          ((p[1] < 0.0 ? -p[1] : p[1]) <=
                           ((p[0] < 0.0 ? -p[0] : p[0]) * DBL_EPSILON /
                            2.0)) )                       &&
                        ( (p[2] == 0.0) ||
                          ((p[2] < 0.0 ? -p[2] : p[2]) <=
                           ((p[1] < 0.0 ? -p[1] : p[1]) * DBL_EPSILON /
                            2.0)) ),
                        "reduce_half_pi_fixed's three parts within 2^-158 "
                        "of r, each at most half an ulp of the one before",
                        x);

        if (adw > worst)
        {
            worst = adw;
        }

        if ((adt / ur) > rel)
        {
            rel = adt / ur;
        }
    }

    printf("double: reduce_half_pi_fixed at %lu references: word[] within "
           "%.3f units of 2^-224 at worst, the three parts within 2^%.2f of "
           "r\n", (unsigned long)count, worst,
           (rel > 0.0) ? (log(rel) / log(2.0)) : -1.0e3);

    return;
}

#if !D_MATH_DBL_EVAL_WIDE
// d_tests_same_pair
//   whether two pairs are the same, bit for bit.
static bool
d_tests_same_pair(
    struct dj_math_dd _a,
    struct dj_math_dd _b
)
{
    return d_tests_same_dbl(_a.high, _b.high) &&
           d_tests_same_dbl(_a.low, _b.low);
}

// d_tests_reduction_same
//   whether two reductions are the same, bit for bit.
static bool
d_tests_reduction_same(
    struct dj_math_reduction_dbl _a,
    struct dj_math_reduction_dbl _b
)
{
    int i = 0;

    for (i = 0; i < 7; ++i)
    {
        if (_a.word[i] != _b.word[i])
        {
            return false;
        }
    }

    return d_tests_same_dbl(_a.part[0], _b.part[0])  &&
           d_tests_same_dbl(_a.part[1], _b.part[1])  &&
           d_tests_same_dbl(_a.part[2], _b.part[2])  &&
           (_a.negative == _b.negative) && (_a.quadrant == _b.quadrant);
}

// d_tests_reduce_with
//   the options' path and precision, against the paths by name, at _x
// (S564): the pair by the automatic path is Cody and Waite's way below the
// pair limit and Payne and Hanek's past it; by Payne and Hanek's, theirs;
// by the fixed path, the first two of reduce_half_pi_fixed's parts; the
// triple, its three parts; the fixed precision, all of it; any other value,
// the automatic path's pair. Each bit for bit; word[] 0 but for the fixed
// precision, and part[2] 0 for the pair.
static void
d_tests_reduce_with(
    double _x
)
{
    const double ax = (_x < 0.0) ? -_x : _x;
    const struct dj_math_reduction_dbl f = d_math_reduce_half_pi_fixed_dbl(_x);
    struct dj_math_reduction_options_dbl o = { 0, 0 };
    struct dj_math_reduction_dbl a, b, c, t, w, z;
    struct dj_math_dd want;
    int qa = 0;
    int i  = 0;
    bool zero = true;

    if (ax < (double)D_CFG_MATH_REDUCE_PAIR_LIMIT)
    {
        want = d_math_reduce_half_pi_cody_waite_dbl(_x, &qa);
    }
    else
    {
        want = d_math_reduce_half_pi_payne_hanek_dbl(_x, &qa);
    }

    o.path      = D_CFG_MATH_REDUCE_PATH_AUTOMATIC;
    o.precision = D_CFG_MATH_REDUCE_PRECISION_PAIR;
    a = d_math_reduce_half_pi_with_dbl(_x, o);
    o.path = D_CFG_MATH_REDUCE_PATH_PAYNE_HANEK;
    b = d_math_reduce_half_pi_with_dbl(_x, o);
    o.path = D_CFG_MATH_REDUCE_PATH_FIXED;
    c = d_math_reduce_half_pi_with_dbl(_x, o);
    o.path      = D_CFG_MATH_REDUCE_PATH_PAYNE_HANEK;
    o.precision = D_CFG_MATH_REDUCE_PRECISION_TRIPLE;
    t = d_math_reduce_half_pi_with_dbl(_x, o);
    o.path      = D_CFG_MATH_REDUCE_PATH_AUTOMATIC;
    o.precision = D_CFG_MATH_REDUCE_PRECISION_FIXED;
    w = d_math_reduce_half_pi_with_dbl(_x, o);
    o.path      = 7;
    o.precision = 9;
    z = d_math_reduce_half_pi_with_dbl(_x, o);

    for (i = 0; i < 7; ++i)
    {
        zero = zero && (a.word[i] == 0ul) && (b.word[i] == 0ul) &&
               (c.word[i] == 0ul) && (t.word[i] == 0ul);
    }

    {
        int qb = 0;
        const struct dj_math_dd ph =
            d_math_reduce_half_pi_payne_hanek_dbl(_x, &qb);

        D_TESTS_EXPECT( (d_tests_same_dbl(a.part[0], want.high))  &&
                        (d_tests_same_dbl(a.part[1], want.low))   &&
                        (a.quadrant == qa)                        &&
                        (d_tests_same_dbl(b.part[0], ph.high))    &&
                        (d_tests_same_dbl(b.part[1], ph.low))     &&
                        (b.quadrant == qb),
                        "reduce_half_pi_with's pair by the automatic path "
                        "and by Payne and Hanek's, those paths' bits", _x);
    }

    D_TESTS_EXPECT( (d_tests_same_dbl(c.part[0], f.part[0]))  &&
                    (d_tests_same_dbl(c.part[1], f.part[1]))  &&
                    (c.quadrant == f.quadrant)                &&
                    (d_tests_same_dbl(a.part[2], 0.0))        &&
                    (d_tests_same_dbl(b.part[2], 0.0))        &&
                    (d_tests_same_dbl(c.part[2], 0.0)) && zero,
                    "reduce_half_pi_with's pair by the fixed path, the "
                    "fixed path's first two parts; part[2] and word[] 0",
                    _x);
    D_TESTS_EXPECT( (d_tests_same_dbl(t.part[0], f.part[0]))  &&
                    (d_tests_same_dbl(t.part[1], f.part[1]))  &&
                    (d_tests_same_dbl(t.part[2], f.part[2]))  &&
                    (t.quadrant == f.quadrant)                &&
                    (t.negative == f.negative)                &&
                    (d_tests_reduction_same(w, f))            &&
                    (d_tests_reduction_same(z, a)),
                    "reduce_half_pi_with's triple and fixed precisions, "
                    "the fixed path's; any other value, the automatic "
                    "pair", _x);

    {
        int qk = 0;
        const struct dj_math_dd k = d_math_reduce_half_pi_dbl(_x, &qk);
        struct dj_math_reduction_options_dbl ko =
            { D_CFG_MATH_REDUCE_PATH, D_CFG_MATH_REDUCE_PRECISION_PAIR };
        const struct dj_math_reduction_dbl kw =
            d_math_reduce_half_pi_with_dbl(_x, ko);

        D_TESTS_EXPECT( (d_tests_same_dbl(k.high, kw.part[0]))  &&
                        (d_tests_same_dbl(k.low, kw.part[1]))   &&
                        (qk == kw.quadrant),
                        "reduce_half_pi takes the path its knobs name: "
                        "reduce_half_pi_with's by D_CFG_MATH_REDUCE_PATH",
                        _x);
    }

    return;
}

// d_tests_reduce_paths_refs
//   each path by name at every reference of math_tests_reduce_refs.h
// (S563): reduce_half_pi_cody_waite's pair within 2^-103 of r below 2^31,
// and NaN past it; reduce_half_pi_payne_hanek's within 2^-102 at any x;
// the fixed path's pair within 2^-105; reduce_half_pi's within 2^-102, each
// with the reference's quadrant; and reduce_half_pi_with's options against
// them (d_tests_reduce_with). Prints the worst of each, relatively.
static void
d_tests_reduce_paths_refs(void)
{
    const size_t count = D_TESTS_COUNT(g_ref_reduce);
    double       worst[4] = { 0.0, 0.0, 0.0, 0.0 };
    long         cw    = 0;
    size_t       i     = 0;
    int          k     = 0;

    for (i = 0; i < count; ++i)
    {
        const struct dj_tests_reduce_ref* ref = &g_ref_reduce[i];
        volatile double x_v = d_tests_value(&ref->x);
        const double    x   = x_v;
        const double    ax  = (x < 0.0) ? -x : x;
        const double    ur  = d_tests_units_r(ref);
        int             q[4] = { 0, 0, 0, 0 };
        struct dj_math_dd pr[4];
        // the bound of each, relatively: 2^-103, 2^-102, 2^-105, 2^-102
        const int bound[4] = { -103, -102, -105, -102 };
        static const char* const name[4] =
        {
            "reduce_half_pi_cody_waite within 2^-103 of r",
            "reduce_half_pi_payne_hanek within 2^-102 of r",
            "the fixed path's pair within 2^-105 of r",
            "reduce_half_pi within 2^-102 of r"
        };

        {
            struct dj_math_reduction_options_dbl o =
                { D_CFG_MATH_REDUCE_PATH_FIXED,
                  D_CFG_MATH_REDUCE_PRECISION_PAIR };
            const struct dj_math_reduction_dbl fp =
                d_math_reduce_half_pi_with_dbl(x, o);

            pr[0] = d_math_reduce_half_pi_cody_waite_dbl(x, &q[0]);
            pr[1] = d_math_reduce_half_pi_payne_hanek_dbl(x, &q[1]);
            pr[2].high = fp.part[0];
            pr[2].low  = fp.part[1];
            q[2]       = fp.quadrant;
            pr[3] = d_math_reduce_half_pi_dbl(x, &q[3]);
        }

        d_tests_reduce_with(x);

        if (!(ax < 2147483648.0))
        {
            D_TESTS_EXPECT( (isnan(pr[0].high)) && (q[0] == 0),
                            "reduce_half_pi_cody_waite past 2^31: NaN, "
                            "quadrant 0", x);
        }

        for (k = 0; k < 4; ++k)
        {
            double parts[2];
            double off = 0.0;

            if ( (k == 0) && !(ax < 2147483648.0) )
            {
                continue;
            }

            parts[0] = pr[k].high;
            parts[1] = pr[k].low;
            off      = d_tests_units_off(parts, 2, ref);
            off      = (off < 0.0) ? -off : off;

            if (ax <= 0.7853981633974483)
            {
                D_TESTS_EXPECT( (d_tests_same_dbl(pr[k].high, x))   &&
                                (d_tests_same_dbl(pr[k].low, 0.0))  &&
                                (q[k] == 0),
                                "each path within pi/4: x itself, "
                                "quadrant 0", x);
                continue;
            }

            cw += (k == 0) ? 1 : 0;
            D_TESTS_EXPECT( (q[k] == ref->q) &&
                            (off <= (ldexp(ur, bound[k]) + 2.0)),
                            name[k], x);

            if ((off / ur) > worst[k])
            {
                worst[k] = off / ur;
            }
        }
    }

    printf("double: the reduction's paths at %lu references (Cody and "
           "Waite's at %ld below 2^31): within 2^%.2f, 2^%.2f, 2^%.2f and, "
           "by the knobs, 2^%.2f of r\n", (unsigned long)count, cw,
           log(worst[0]) / log(2.0), log(worst[1]) / log(2.0),
           log(worst[2]) / log(2.0), log(worst[3]) / log(2.0));

    return;
}

// d_tests_reduce_knobs
//   at _count random arguments, the path each user of the reduction takes
// is the one the knobs name (cfg_circular.h, S563): reduce_half_pi's pair
// and the sine's first phase's reduction, bit for bit; reduce_half_pi_with
// at each option, against the paths by name. Prints the knobs.
static void
d_tests_reduce_knobs(
    long _count
)
{
    long near = 0;
    long i    = 0;

    for (i = 0; i < _count; ++i)
    {
        volatile double x_v = d_tests_log_uniform(-0.5,
                                                  ((i % 2) == 0) ? 32.0
                                                                 : 1023.99);
        const double    x   = x_v;
        const double    ax  = (x < 0.0) ? -x : x;
        int             q   = 0;
        int             qp  = 0;
        const struct dj_math_dd r = d_math_reduce_half_pi_dbl(x, &q);
        struct dj_math_dd       p = { 0.0, 0.0 };
        const struct dj_internal_math_angle_dbl s =
            d_internal_math_sincos_angle_dbl(x);
        struct dj_internal_math_angle_dbl e = { { 0.0, 0.0 }, 0 };

        if (ax <= 0.7853981633974483)
        {
            continue;
        }

#if (D_CFG_MATH_REDUCE_PATH == D_CFG_MATH_REDUCE_PATH_FIXED)
        {
            struct dj_math_reduction_options_dbl o =
                { D_CFG_MATH_REDUCE_PATH_FIXED,
                  D_CFG_MATH_REDUCE_PRECISION_PAIR };
            const struct dj_math_reduction_dbl f =
                d_math_reduce_half_pi_with_dbl(x, o);

            p.high = f.part[0];
            p.low  = f.part[1];
            qp     = f.quadrant;
        }
#elif (D_CFG_MATH_REDUCE_PATH == D_CFG_MATH_REDUCE_PATH_PAYNE_HANEK)
        p = d_math_reduce_half_pi_payne_hanek_dbl(x, &qp);
#else
        p = (ax < (double)D_CFG_MATH_REDUCE_PAIR_LIMIT)
            ? d_math_reduce_half_pi_cody_waite_dbl(x, &qp)
            : d_math_reduce_half_pi_payne_hanek_dbl(x, &qp);
#endif  // D_CFG_MATH_REDUCE_PATH

        D_TESTS_EXPECT( (d_tests_same_pair(r, p)) && (q == qp),
                        "reduce_half_pi takes the path its knobs name", x);

        e.r        = p;
        e.quadrant = qp;
#if (D_CFG_MATH_REDUCE_PATH == D_CFG_MATH_REDUCE_PATH_AUTOMATIC)
        if (ax < (double)D_CFG_MATH_REDUCE_NEAR_LIMIT)
        {
            const struct dj_internal_math_angle_dbl n =
                d_internal_math_reduce_near_dbl(x);

            if (n.quadrant >= 0)
            {
                e = n;
                ++near;
            }
        }
#endif  // D_CFG_MATH_REDUCE_PATH is the automatic path

        D_TESTS_EXPECT( (d_tests_same_pair(s.r, e.r)) &&
                        (s.quadrant == e.quadrant),
                        "the sine's first phase reduces by the path its "
                        "knobs name", x);

        if ((i % 16) == 0)
        {
            d_tests_reduce_with(x);
        }
    }

    printf("double: the knobs (path %d, pair limit %.0f, near limit %.0f, "
           "first phase %d) at %ld random arguments: each user's path the "
           "one they name, the sine's near path at %ld\n",
           (int)D_CFG_MATH_REDUCE_PATH,
           (double)D_CFG_MATH_REDUCE_PAIR_LIMIT,
           (double)D_CFG_MATH_REDUCE_NEAR_LIMIT,
           (int)D_CFG_MATH_SINCOS_FIRST_PHASE, _count, near);

    return;
}
#endif  // !D_MATH_DBL_EVAL_WIDE

#if !D_MATH_DBL_EVAL_WIDE
// d_tests_reduce_every_build
//   the pair paths' bits in every build, one that fuses a multiply and an
// add among them (S570), at two arguments where chunk 75's differed there:
// x 2/pi just below a half and x inv just above it, where Cody and Waite's
// k is the integer nearest x inv, quadrant 3 and r a hair past -pi/4; and
// Payne and Hanek's at -10^22, its pair within 2^-110 of r.
static void
d_tests_reduce_every_build(void)
{
    volatile double         half = 1087134412.9418426;
    volatile double         far  = -1.0e22;
    int                     q1   = 0;
    int                     q2   = 0;
    const struct dj_math_dd r1   =
        d_math_reduce_half_pi_cody_waite_dbl(half, &q1);
    const struct dj_math_dd r2   =
        d_math_reduce_half_pi_payne_hanek_dbl(far, &q2);

    D_TESTS_EXPECT( (q1 == 3)                                           &&
                    (d_tests_same_dbl(r1.high, -0.7853981871584796))    &&
                    (d_tests_same_dbl(r1.low, -1.565211386590048e-17))  &&
                    (q2 == 1)                                           &&
                    (d_tests_same_dbl(r2.high, -0.5506189342358097))    &&
                    (d_tests_same_dbl(r2.low, 7.985621383147488e-18)),
                    "reduce_half_pi's pair paths: the same bits in every "
                    "build, at a half and past 2^31", 0);

    return;
}
#endif  // !D_MATH_DBL_EVAL_WIDE

// d_tests_reduce_specials
//   NaN and the infinities give NaN, quadrant 0, from every form and
// precision; a zero keeps its sign; Cody and Waite's way gives NaN from
// 2^31 and r below it.
static void
d_tests_reduce_specials(void)
{
    volatile double inf_v = DBL_MAX;
    const double    inf   = inf_v * 2.0;
    const double    nan_  = inf - inf;
    const double    bad[3] = { nan_, inf, -inf };
    int             i     = 0;

    for (i = 0; i < 3; ++i)
    {
        D_TESTS_EXPECT(d_tests_reduction_is_nan(
                           d_math_reduce_half_pi_fixed_dbl(bad[i])),
                       "reduce_half_pi_fixed of NaN or an infinity: NaN, "
                       "quadrant 0", bad[i]);
#if !D_MATH_DBL_EVAL_WIDE
        {
            int q1 = -1;
            int q2 = -1;
            int p  = 0;
            const struct dj_math_dd a =
                d_math_reduce_half_pi_cody_waite_dbl(bad[i], &q1);
            const struct dj_math_dd b =
                d_math_reduce_half_pi_payne_hanek_dbl(bad[i], &q2);
            bool all = (isnan(a.high)) && (q1 == 0) &&
                       (isnan(b.high)) && (q2 == 0);

            for (p = 1; p <= 3; ++p)
            {
                struct dj_math_reduction_options_dbl o =
                    { D_CFG_MATH_REDUCE_PATH_AUTOMATIC, 0 };

                o.precision = p;
                all = all && d_tests_reduction_is_nan(
                                 d_math_reduce_half_pi_with_dbl(bad[i], o));
            }

            D_TESTS_EXPECT(all, "each path and precision of NaN or an "
                                "infinity: NaN, quadrant 0", bad[i]);
        }
#endif  // !D_MATH_DBL_EVAL_WIDE
    }

    {
        const struct dj_math_reduction_dbl z =
            d_math_reduce_half_pi_fixed_dbl(-0.0);

        D_TESTS_EXPECT( (d_tests_same_dbl(z.part[0], -0.0))  &&
                        (!z.negative) && (z.quadrant == 0)   &&
                        (z.word[0] == 0ul) && (z.word[6] == 0ul),
                        "reduce_half_pi_fixed of -0: -0, not negative", 0);
    }

#if !D_MATH_DBL_EVAL_WIDE
    {
        int qa = -1;
        int qb = -1;
        const struct dj_math_dd a =
            d_math_reduce_half_pi_cody_waite_dbl(2147483648.0, &qa);
        const struct dj_math_dd b =
            d_math_reduce_half_pi_cody_waite_dbl(2147483647.9999998, &qb);
        int qc = -1;
        const struct dj_math_dd c =
            d_math_reduce_half_pi_payne_hanek_dbl(2147483647.9999998, &qc);

        const double d = (b.high - c.high) + (b.low - c.low);

        D_TESTS_EXPECT( (isnan(a.high)) && (qa == 0) && (!isnan(b.high))  &&
                        (qb == qc)                                        &&
                        ( ((d < 0.0) ? -d : d) <=
                          ldexp((c.high < 0.0) ? -c.high : c.high, -100) ),
                        "reduce_half_pi_cody_waite: NaN at 2^31, r just "
                        "below it", 0);
    }
#endif  // !D_MATH_DBL_EVAL_WIDE

    return;
}

// d_tests_degrees_one
//   wrap_180 and wrap_360 at _x against remainder and fmod, which are exact.
static void
d_tests_degrees_one(
    double _x
)
{
    const double r = g_remainder(_x, 360.0);
    const double f = g_fmod(_x, 360.0);
    const double w = (f < 0.0) ? (f + 360.0) : f;

    D_TESTS_EXPECT(d_tests_same_dbl(d_math_wrap_180_dbl(_x),
                                    (r == -180.0) ? 180.0 : r),
                   "wrap_180 is the remainder by 360, -180 taken as 180",
                   _x);
    D_TESTS_EXPECT(d_tests_same_dbl(d_math_wrap_360_dbl(_x),
                                    (w == 360.0) ? 0.0 : w),
                   "wrap_360 is the angle in [0, 360), rounded once", _x);

    return;
}

// d_tests_degrees
//   the degree wraps at a million random arguments, random patterns among
// them, and at the edges.
static void
d_tests_degrees(void)
{
    static const double edges[] =
    {
        0.0, -0.0, 180.0, -180.0, 360.0, -360.0, 540.0, -540.0, 720.0,
        -1.0e-300, 1.0e-300, -4.9406564584124654e-324, 179.99999999999997,
        -179.99999999999997, 359.99999999999994, -359.99999999999994,
        1.0e22, -1.0e22, 1.7976931348623157e308, -1.7976931348623157e308
    };
    size_t i = 0;
    long   k = 0;

    for (i = 0; i < D_TESTS_COUNT(edges); ++i)
    {
        d_tests_degrees_one(edges[i]);
    }

    for (k = 0; k < 1000000; ++k)
    {
        volatile double x_v = 0.0;

        if ((k % 4) == 0)
        {
            double pattern = 0.0;

            d_tests_pattern_d(&pattern, 0);
            x_v = pattern;

            if (!( (x_v <= DBL_MAX) && (x_v >= -DBL_MAX) ))
            {
                continue;
            }
        }
        else
        {
            x_v = d_tests_log_uniform(-60.0, ((k % 4) == 1) ? 12.0 : 1023.0);
        }

        d_tests_degrees_one(x_v);
    }

    printf("double: wrap_180 and wrap_360 at a million random arguments and "
           "%lu edges, against remainder and fmod\n",
           (unsigned long)D_TESTS_COUNT(edges));

    return;
}

// d_tests_specials
//   NaN and the infinities; the zeros; the turns' ends; x just below 0.
static void
d_tests_specials(void)
{
    volatile double inf_v = DBL_MAX;
    const double    inf   = inf_v * 2.0;
    const double    nan_  = inf - inf;
    const double    least = 4.9406564584124654e-324;
    const double    above = nextafter(g_pi_d, 4.0);
    const double    above2 = nextafter(g_two_pi_d, 7.0);

    D_TESTS_EXPECT( (isnan(d_math_wrap_pi_dbl(nan_)))      &&
                    (isnan(d_math_wrap_pi_dbl(inf)))       &&
                    (isnan(d_math_wrap_pi_dbl(-inf)))      &&
                    (isnan(d_math_wrap_two_pi_dbl(nan_)))  &&
                    (isnan(d_math_wrap_two_pi_dbl(inf)))   &&
                    (isnan(d_math_wrap_two_pi_dbl(-inf)))  &&
                    (isnan(d_math_wrap_180_dbl(nan_)))     &&
                    (isnan(d_math_wrap_180_dbl(inf)))      &&
                    (isnan(d_math_wrap_360_dbl(-inf))),
                    "NaN and the infinities give NaN", 0);
    D_TESTS_EXPECT( (d_tests_same_dbl(d_math_wrap_pi_dbl(0.0), 0.0))        &&
                    (d_tests_same_dbl(d_math_wrap_pi_dbl(-0.0), -0.0))      &&
                    (d_tests_same_dbl(d_math_wrap_two_pi_dbl(0.0), 0.0))    &&
                    (d_tests_same_dbl(d_math_wrap_two_pi_dbl(-0.0), -0.0))  &&
                    (d_tests_same_dbl(d_math_wrap_180_dbl(-0.0), -0.0))     &&
                    (d_tests_same_dbl(d_math_wrap_360_dbl(0.0), 0.0)),
                    "a zero's sign is kept", 0);
    D_TESTS_EXPECT( (d_tests_same_dbl(d_math_wrap_pi_dbl(g_pi_d), g_pi_d))    &&
                    (d_tests_same_dbl(d_math_wrap_pi_dbl(-g_pi_d), -g_pi_d))  &&
                    (d_math_wrap_pi_dbl(above) < 0.0)                         &&
                    (d_math_wrap_pi_dbl(-above) > 0.0)                        &&
                    (d_tests_same_dbl(d_math_wrap_two_pi_dbl(g_two_pi_d),
                                      g_two_pi_d))                            &&
                    (d_math_wrap_two_pi_dbl(above2) < 1.0e-15)                &&
                    (d_tests_same_dbl(d_math_wrap_two_pi_dbl(-least),
                                      g_two_pi_d))                            &&
                    (d_tests_same_dbl(d_math_wrap_two_pi_dbl(-1.0e-300),
                                      g_two_pi_d)),
                    "the turns' ends, and x just below 0", 0);
    D_TESTS_EXPECT( (d_tests_same_dbl(d_math_wrap_180_dbl(-180.0), 180.0))   &&
                    (d_tests_same_dbl(d_math_wrap_180_dbl(540.0), 180.0))    &&
                    (d_tests_same_dbl(d_math_wrap_180_dbl(-540.0), 180.0))   &&
                    (d_tests_same_dbl(d_math_wrap_360_dbl(-1.0e-300), 0.0))  &&
                    (d_tests_same_dbl(d_math_wrap_360_dbl(-360.0), -0.0))    &&
                    (d_tests_same_dbl(d_math_wrap_360_dbl(370.0), 10.0)),
                    "the degree wraps' ends", 0);
#if !D_MATH_DBL_EVAL_WIDE
    {
        int q1 = -1;
        int q2 = -1;
        int q3 = -1;
        const struct dj_math_dd a = d_math_reduce_half_pi_dbl(nan_, &q1);
        const struct dj_math_dd b = d_math_reduce_half_pi_dbl(-inf, &q2);
        const struct dj_math_dd c = d_math_reduce_half_pi_dbl(0.75, &q3);

        D_TESTS_EXPECT( (isnan(a.high)) && (q1 == 0)      &&
                        (isnan(b.high)) && (q2 == 0)      &&
                        (d_tests_same_dbl(c.high, 0.75))  &&
                        (d_tests_same_dbl(c.low, 0.0)) && (q3 == 0),
                        "reduce_half_pi: NaN for NaN and an infinity, x "
                        "itself within pi/4", 0);
    }
#endif  // !D_MATH_DBL_EVAL_WIDE

    return;
}

// d_tests_sincos_group
//   one group of math_tests_sincos_refs.h: sin_pure, cos_pure and sincos
// exactly the reference; the last phase alone the reference at every argument;
// the first phase the reference wherever it decides, declining where the
// reference says it must. Prints how many the first phase decides.
static void
d_tests_sincos_group(
    const char*                       _name,
    const struct dj_tests_sincos_ref* _refs,
    size_t                            _count
)
{
    long   first   = 0;
    long   tried   = 0;
    size_t i       = 0;

    for (i = 0; i < _count; ++i)
    {
        const double x  = d_tests_value(&_refs[i].x);
        const double s  = d_tests_value(&_refs[i].s);
        const double c  = d_tests_value(&_refs[i].c);
        const double ax = (x < 0.0) ? -x : x;
        double ss = 0.0;
        double cc = 0.0;
        int    k  = 0;

        d_math_sincos_dbl(x, &ss, &cc);
        D_TESTS_EXPECT(
            (d_tests_same_dbl(d_internal_math_sin_pure_dbl(x), s))  &&
            (d_tests_same_dbl(d_internal_math_cos_pure_dbl(x), c))  &&
            (d_tests_same_dbl(ss, s)) && (d_tests_same_dbl(cc, c)),
            "sin_pure, cos_pure and sincos the reference", x);

        for (k = 0; k < 2; ++k)
        {
            const bool   cosine = (k == 1);
            const double want   = cosine ? c : s;

            // below 2^-26 sin x is x, below 2^-27 cos x is 1: no phase
            if (ax < (cosine ? (1.0 / 134217728.0) : (1.0 / 67108864.0)))
            {
                continue;
            }

            D_TESTS_EXPECT(d_tests_same_dbl(
                               d_internal_math_sincos_last_dbl(x, cosine),
                               want),
                           "the last phase alone the reference", x);
#if !D_MATH_DBL_EVAL_WIDE
            {
                const struct dj_internal_math_sincos_result one =
                    d_internal_math_sincos_first_dbl(
                        d_internal_math_sincos_angle_dbl(x), cosine);
                const bool must = ((_refs[i].hard & (cosine ? 2 : 1)) != 0);

                ++tried;
                first += one.decided ? 1 : 0;
                D_TESTS_EXPECT( (!one.decided) ||
                                (d_tests_same_dbl(one.value, want)),
                                "the first phase, where it decides, the "
                                "reference", x);
                D_TESTS_EXPECT( (!must) || (!one.decided),
                                "the first phase declines within 2^-69 of "
                                "a midpoint", x);
            }
#endif  // !D_MATH_DBL_EVAL_WIDE
        }
    }

    printf("  sin and cos, %-7s %4lu arguments: the first phase decides %ld "
           "of %ld\n", _name, (unsigned long)_count, first, tried);

    return;
}

// d_tests_sincos_refs
//   every group of math_tests_sincos_refs.h.
static void
d_tests_sincos_refs(void)
{
    d_tests_sincos_group("random", g_ref_sincos_random,
                         D_TESTS_COUNT(g_ref_sincos_random));
    d_tests_sincos_group("near", g_ref_sincos_near,
                         D_TESTS_COUNT(g_ref_sincos_near));
    d_tests_sincos_group("hard", g_ref_sincos_hard,
                         D_TESTS_COUNT(g_ref_sincos_hard));
    d_tests_sincos_group("edges", g_ref_sincos_edges,
                         D_TESTS_COUNT(g_ref_sincos_edges));

    return;
}

// d_tests_sincos_random
//   sin_pure and cos_pure the last phase's value, bit for bit, at _count random
// arguments of magnitude 2^-26 to 2^_top; the plain sin and cos the same as
// they; prints how many the first phase decided.
static void
d_tests_sincos_random(
    long   _count,
    double _top
)
{
    long decided = 0;
    long tried   = 0;
    long i       = 0;

    for (i = 0; i < _count; ++i)
    {
        const double x  = d_tests_log_uniform(-26.0, _top);
        const double s  = d_internal_math_sin_pure_dbl(x);
        const double c  = d_internal_math_cos_pure_dbl(x);
        const double ls = d_internal_math_sincos_last_dbl(x, false);
        const double lc = d_internal_math_sincos_last_dbl(x, true);

        D_TESTS_EXPECT( (d_tests_same_dbl(s, ls)) && (d_tests_same_dbl(c, lc)),
                        "sin_pure and cos_pure the last phase's value", x);
#if !D_MATH_DBL_EVAL_WIDE
#if !D_MATH_LIBRARY_EVERYWHERE
        D_TESTS_EXPECT( (d_tests_same_dbl(d_math_sin_dbl(x), s)) &&
                        (d_tests_same_dbl(d_math_cos_dbl(x), c)),
                        "the plain sin and cos are sin_pure and cos_pure", x);
#else
        // under D_CFG_MATH_LIBRARY 1, the library's (S536)
        D_TESTS_EXPECT( (d_tests_same_dbl(d_math_sin_dbl(x), g_sin(x))) &&
                        (d_tests_same_dbl(d_math_cos_dbl(x), g_cos(x))),
                        "the plain sin and cos are the library's under "
                        "D_CFG_MATH_LIBRARY 1", x);
#endif  // !D_MATH_LIBRARY_EVERYWHERE
        {
            const struct dj_internal_math_angle_dbl a =
                d_internal_math_sincos_angle_dbl(x);

            tried   += 2;
            decided += d_internal_math_sincos_first_dbl(a, false).decided ?
                       1 : 0;
            decided += d_internal_math_sincos_first_dbl(a, true).decided ?
                       1 : 0;
        }
#endif  // !D_MATH_DBL_EVAL_WIDE
    }

    printf("  sin and cos at %ld random arguments to 2^%.0f: the first phase "
           "decides %ld of %ld\n", _count, _top, decided, tried);

    return;
}

// d_tests_sincos_small
//   the small arguments' path (S613): at _count random arguments from 2^-27
// to pi/4's double, half by binades, half uniform, the small pair at |x| the
// pair d_internal_math_sincos_pair_dbl gives at (|x|, 0) - its high part's
// bits and its low part's value, a zero's sign aside - for sin and cos, and
// each rounded alike; sin, tan and sincos's sine at -|x| the negatives of
// theirs at |x|, cos and sincos's cosine the same, sincos each of sin and
// cos. Where double is evaluated wider than double, only the last.
static void
d_tests_sincos_small(
    long _count
)
{
    const double pio4 = 884279719003555.0 / 1125899906842624.0;
    long         i    = 0;

    for (i = 0; i < _count; ++i)
    {
        const double u = (double)d_tests_top(53) * (DBL_EPSILON / 2.0);
        const double a = ((i % 2) == 0)
                         ? fabs(d_tests_log_uniform(-27.0, 0.0))
                         : ((1.0 / 134217728.0) +
                            (u * (pio4 - (1.0 / 134217728.0))));
        bool         same = true;
        double       s0   = 0.0;
        double       c0   = 0.0;
        double       s1   = 0.0;
        double       c1   = 0.0;

        if (a > pio4)
        {
            continue;
        }

#if !D_MATH_DBL_EVAL_WIDE
        {
            int k = 0;

            for (k = 0; k < 2; ++k)
            {
                const struct dj_math_dd p =
                    d_internal_math_sincos_small_pair_dbl(a, k == 1);
                const struct dj_math_dd q =
                    d_internal_math_sincos_pair_dbl(
                        d_internal_math_circ_dd_dbl(a, 0.0), k == 1, 1.0);
                const struct dj_internal_math_sincos_result r =
                    d_internal_math_sincos_decide_dbl(p);
                const struct dj_internal_math_sincos_result t =
                    d_internal_math_sincos_decide_dbl(q);

                same = same && d_tests_same_dbl(p.high, q.high)      &&
                       (p.low == q.low) && (r.decided == t.decided)  &&
                       ( (!r.decided) || d_tests_same_dbl(r.value, t.value) );
            }
        }
#endif  // !D_MATH_DBL_EVAL_WIDE

        d_math_sincos_dbl(a, &s0, &c0);
        d_math_sincos_dbl(-a, &s1, &c1);
        same = same                                                   &&
               d_tests_same_dbl(d_internal_math_sin_pure_dbl(-a),
                                -d_internal_math_sin_pure_dbl(a))     &&
               d_tests_same_dbl(d_internal_math_cos_pure_dbl(-a),
                                d_internal_math_cos_pure_dbl(a))      &&
               d_tests_same_dbl(d_internal_math_tan_pure_dbl(-a),
                                -d_internal_math_tan_pure_dbl(a))     &&
               d_tests_same_dbl(s0, d_internal_math_sin_pure_dbl(a))  &&
               d_tests_same_dbl(c0, d_internal_math_cos_pure_dbl(a))  &&
               d_tests_same_dbl(s1, -s0) && d_tests_same_dbl(c1, c0);

        D_TESTS_EXPECT(same, "the small pair the pair at (|x|, 0), and the "
                             "signs of sin, cos, tan and sincos", a);
    }

    return;
}

// d_tests_sincos_specials
//   NaN and the infinities give NaN; a zero is its own sine, of its sign,
// and its cosine 1; below 2^-26 sin x is x, below 2^-27 cos x is 1.
static void
d_tests_sincos_specials(void)
{
    const double inf = DBL_MAX * 2.0;
    double s = 0.0;
    double c = 0.0;

    D_TESTS_EXPECT( (isnan(d_internal_math_sin_pure_dbl(inf - inf)))  &&
                    (isnan(d_internal_math_cos_pure_dbl(inf - inf)))  &&
                    (isnan(d_internal_math_sin_pure_dbl(inf)))        &&
                    (isnan(d_internal_math_cos_pure_dbl(-inf))),
                    "NaN and the infinities give NaN", 0);
    d_math_sincos_dbl(-inf, &s, &c);
    D_TESTS_EXPECT( (isnan(s)) && (isnan(c)),
                    "sincos of an infinity: NaN and NaN", 0);
    D_TESTS_EXPECT( (d_tests_same_dbl(d_internal_math_sin_pure_dbl(0.0),
                                      0.0))   &&
                    (d_tests_same_dbl(d_internal_math_sin_pure_dbl(-0.0),
                                      -0.0))  &&
                    (d_tests_same_dbl(d_internal_math_cos_pure_dbl(-0.0), 1.0)),
                    "a zero: its own sine, of its sign; its cosine 1", 0);
    d_math_sincos_dbl(-0.0, &s, &c);
    D_TESTS_EXPECT( (d_tests_same_dbl(s, -0.0)) && (d_tests_same_dbl(c, 1.0)),
                    "sincos of -0: -0 and 1", 0);
    D_TESTS_EXPECT( (d_tests_same_dbl(d_internal_math_sin_pure_dbl(-1.0e-300),
                                      -1.0e-300))  &&
                    (d_tests_same_dbl(d_internal_math_sin_pure_dbl(DBL_MIN),
                                      DBL_MIN))    &&
                    (d_tests_same_dbl(d_internal_math_cos_pure_dbl(1.0e-300),
                                      1.0))        &&
                    (d_tests_same_dbl(d_internal_math_cos_pure_dbl(-7.0e-9),
                                      1.0)),
                    "tiny arguments: sin x is x, cos x is 1", 0);

    return;
}

// d_tests_tan_group
//   one group of math_tests_tan_refs.h: tan_pure and the plain tan exactly
// the reference; the last phase alone the reference at every argument from
// 2^-27; the first phase the reference wherever it decides, declining where
// the reference says it must. Prints how many the first phase decides.
static void
d_tests_tan_group(
    const char*                    _name,
    const struct dj_tests_tan_ref* _refs,
    size_t                         _count
)
{
    long   first = 0;
    long   tried = 0;
    size_t i     = 0;

    for (i = 0; i < _count; ++i)
    {
        const double x  = d_tests_value(&_refs[i].x);
        const double t  = d_tests_value(&_refs[i].t);
        const double ax = (x < 0.0) ? -x : x;

        D_TESTS_EXPECT(d_tests_same_dbl(d_internal_math_tan_pure_dbl(x), t),
                       "tan_pure the reference", x);
#if ( (!D_MATH_DBL_EVAL_WIDE) && (!D_MATH_LIBRARY_EVERYWHERE) )
        D_TESTS_EXPECT(d_tests_same_dbl(d_math_tan_dbl(x), t),
                       "the plain tan the reference", x);
#endif  // !D_MATH_DBL_EVAL_WIDE && !D_MATH_LIBRARY_EVERYWHERE

        // below 2^-27 tan x is x: no phase
        if (ax < (1.0 / 134217728.0))
        {
            continue;
        }

        D_TESTS_EXPECT(d_tests_same_dbl(d_internal_math_tan_last_dbl(x), t),
                       "the tangent's last phase alone the reference", x);
#if !D_MATH_DBL_EVAL_WIDE
        {
            const struct dj_internal_math_sincos_result one =
                d_internal_math_tan_first_dbl(
                    d_internal_math_sincos_angle_dbl(x));

            ++tried;
            first += one.decided ? 1 : 0;
            D_TESTS_EXPECT( (!one.decided) ||
                            (d_tests_same_dbl(one.value, t)),
                            "the tangent's first phase, where it decides, "
                            "the reference", x);
            D_TESTS_EXPECT( (_refs[i].hard == 0) || (!one.decided),
                            "the tangent's first phase declines within "
                            "2^-69 of a midpoint", x);
        }
#endif  // !D_MATH_DBL_EVAL_WIDE
    }

    printf("  tan, %-7s %4lu arguments: the first phase decides %ld of "
           "%ld\n", _name, (unsigned long)_count, first, tried);

    return;
}

// d_tests_tan_refs
//   every group of math_tests_tan_refs.h.
static void
d_tests_tan_refs(void)
{
    d_tests_tan_group("random", g_ref_tan_random,
                      D_TESTS_COUNT(g_ref_tan_random));
    d_tests_tan_group("near", g_ref_tan_near, D_TESTS_COUNT(g_ref_tan_near));
    d_tests_tan_group("hard", g_ref_tan_hard, D_TESTS_COUNT(g_ref_tan_hard));
    d_tests_tan_group("edges", g_ref_tan_edges,
                      D_TESTS_COUNT(g_ref_tan_edges));

    return;
}

// d_tests_tan_random
//   tan_pure the last phase's value, bit for bit, at _count random arguments
// of magnitude 2^-27 to 2^_top; the plain tan the same as it; prints how
// many the first phase decided.
static void
d_tests_tan_random(
    long   _count,
    double _top
)
{
    long decided = 0;
    long tried   = 0;
    long i       = 0;

    for (i = 0; i < _count; ++i)
    {
        const double x = d_tests_log_uniform(-27.0, _top);
        const double t = d_internal_math_tan_pure_dbl(x);

        D_TESTS_EXPECT(d_tests_same_dbl(t, d_internal_math_tan_last_dbl(x)),
                       "tan_pure the last phase's value", x);
#if !D_MATH_DBL_EVAL_WIDE
#if !D_MATH_LIBRARY_EVERYWHERE
        D_TESTS_EXPECT(d_tests_same_dbl(d_math_tan_dbl(x), t),
                       "the plain tan is tan_pure", x);
#else
        // under D_CFG_MATH_LIBRARY 1, the library's (S536)
        D_TESTS_EXPECT(d_tests_same_dbl(d_math_tan_dbl(x), g_tan(x)),
                       "the plain tan is the library's under "
                       "D_CFG_MATH_LIBRARY 1", x);
#endif  // !D_MATH_LIBRARY_EVERYWHERE
        ++tried;
        decided += d_internal_math_tan_first_dbl(
                       d_internal_math_sincos_angle_dbl(x)).decided ? 1 : 0;
#endif  // !D_MATH_DBL_EVAL_WIDE
    }

    printf("  tan at %ld random arguments to 2^%.0f: the first phase "
           "decides %ld of %ld\n", _count, _top, decided, tried);

    return;
}

// d_tests_tan_specials
//   NaN and the infinities give NaN; a zero is its own tangent, of its
// sign; below 2^-27 tan x is x, and from 2^-27 not always.
static void
d_tests_tan_specials(void)
{
    const double inf = DBL_MAX * 2.0;

    D_TESTS_EXPECT( (isnan(d_internal_math_tan_pure_dbl(inf - inf)))  &&
                    (isnan(d_internal_math_tan_pure_dbl(inf)))        &&
                    (isnan(d_internal_math_tan_pure_dbl(-inf))),
                    "the tangent of NaN and the infinities: NaN", 0);
    D_TESTS_EXPECT( (d_tests_same_dbl(d_internal_math_tan_pure_dbl(0.0),
                                      0.0)) &&
                    (d_tests_same_dbl(d_internal_math_tan_pure_dbl(-0.0),
                                      -0.0)),
                    "a zero is its own tangent, of its sign", 0);
    D_TESTS_EXPECT( (d_tests_same_dbl(d_internal_math_tan_pure_dbl(-1.0e-300),
                                      -1.0e-300))  &&
                    (d_tests_same_dbl(d_internal_math_tan_pure_dbl(DBL_MIN),
                                      DBL_MIN))    &&
                    (d_tests_same_dbl(d_internal_math_tan_pure_dbl(7.0e-9),
                                      7.0e-9)),
                    "tiny arguments: tan x is x", 0);
    // just below 2^-26, x^3/3 passes half an ulp: tan x is the next double
    D_TESTS_EXPECT(d_internal_math_tan_pure_dbl(1.4901161193847655e-08) >
                   1.4901161193847655e-08,
                   "below 2^-26 the tangent may round past x", 0);

    return;
}

#if ( defined(__cplusplus) &&                                                 \
      (__cplusplus >= 201402L) )
// the wraps as constant expressions: by the pair path, by the far pair
// path, by the fixed path (a hard argument, which the pair path declines,
// and the hardest angle of all, 0x1.b16df69b18624p+437's, S558), and in
// degrees
static constexpr double g_cwrap_pair    = d_math_wrap_pi_dbl(1000.0);
static constexpr double g_cwrap_far     = d_math_wrap_two_pi_dbl(-1.0e22);
static constexpr double g_cwrap_hard    =
    d_math_wrap_pi_dbl(1297464926182694.5);
static constexpr double g_cwrap_hardest =
    d_math_wrap_two_pi_dbl(6.008784808096727e+131);
static constexpr double g_cwrap_180   = d_math_wrap_180_dbl(-5400.5);
static constexpr double g_cwrap_360   = d_math_wrap_360_dbl(-1.0e-300);

// the sine and cosine as constant expressions: up to pi/4, by the near
// path, the pairs' path and the far path, and by the last phase (an
// argument whose cosine the first phase declines); sincos through a
// function that a constant can call
static constexpr double g_csin_small = d_internal_math_sin_pure_dbl(0.5);
static constexpr double g_csin_near  = d_internal_math_sin_pure_dbl(-10.0);
static constexpr double g_ccos_pair  = d_internal_math_cos_pure_dbl(20000000.0);
static constexpr double g_ccos_far   = d_internal_math_cos_pure_dbl(1.0e300);
static constexpr double g_ccos_last  =
    d_internal_math_cos_pure_dbl(-224327.826881815);

static constexpr double
d_tests_sincos_sum(
    double _x
)
{
    double s = 0.0;
    double c = 0.0;

    d_math_sincos_dbl(_x, &s, &c);

    return s + c;
}

static constexpr double g_csincos = d_tests_sincos_sum(3.0);

// the tangent as constant expressions: up to pi/4, by the near path, the
// pairs' path and the far path, by the last phase (the published hardest
// tangent, which the first phase declines), and the plain tan
static constexpr double g_ctan_small = d_internal_math_tan_pure_dbl(0.5);
static constexpr double g_ctan_near  = d_internal_math_tan_pure_dbl(-10.0);
static constexpr double g_ctan_pair  = d_internal_math_tan_pure_dbl(2.0e7);
static constexpr double g_ctan_far   = d_internal_math_tan_pure_dbl(1.0e300);
static constexpr double g_ctan_last  =
    d_internal_math_tan_pure_dbl(2.0004333457237025e+205);
static constexpr double g_ctan_plain = d_math_tan_dbl(1.5);

#if !D_MATH_DBL_EVAL_WIDE
// dj_tests_reduced
//   struct: reduce_half_pi's results, as one value a constant can hold.
struct dj_tests_reduced
{
    double high;
    double low;
    int    quadrant;
};

static constexpr dj_tests_reduced
d_tests_reduce_c(
    double _x
)
{
    int               q = 0;
    const dj_math_dd  r = d_math_reduce_half_pi_dbl(_x, &q);
    dj_tests_reduced  result = { 0.0, 0.0, 0 };

    result.high     = r.high;
    result.low      = r.low;
    result.quadrant = q;

    return result;
}

static constexpr dj_tests_reduced g_creduce_pair = d_tests_reduce_c(-7.5);
static constexpr dj_tests_reduced g_creduce_far  = d_tests_reduce_c(1.0e300);

// d_tests_reduce_path_c
//   a path by name's results: Cody and Waite's way (_path 0) or Payne and
// Hanek's (1).
static constexpr dj_tests_reduced
d_tests_reduce_path_c(
    double _x,
    int    _path
)
{
    int               q = 0;
    const dj_math_dd  r = (_path == 0)
        ? d_math_reduce_half_pi_cody_waite_dbl(_x, &q)
        : d_math_reduce_half_pi_payne_hanek_dbl(_x, &q);
    dj_tests_reduced  result = { 0.0, 0.0, 0 };

    result.high     = r.high;
    result.low      = r.low;
    result.quadrant = q;

    return result;
}

static constexpr dj_tests_reduced g_creduce_cw = d_tests_reduce_path_c(
                                                     1.0e9, 0);
static constexpr dj_tests_reduced g_creduce_ph = d_tests_reduce_path_c(
                                                     -1.0e22, 1);
// x inv just above a half, where a build that fused chose the other k
static constexpr dj_tests_reduced g_creduce_tie = d_tests_reduce_path_c(
                                                      1087134412.9418426, 0);
static constexpr dj_math_reduction_options_dbl g_ctriple =
    { D_CFG_MATH_REDUCE_PATH_AUTOMATIC, D_CFG_MATH_REDUCE_PRECISION_TRIPLE };
static constexpr dj_math_reduction_dbl g_creduce_triple =
    d_math_reduce_half_pi_with_dbl(-1.0e22, g_ctriple);
#endif  // !D_MATH_DBL_EVAL_WIDE

// the fixed path's reduction, which compiles wherever the wraps do
static constexpr dj_math_reduction_dbl g_creduce_fixed =
    d_math_reduce_half_pi_fixed_dbl(1.0e300);

// d_tests_constant_evaluation
//   the constants are the run time's results, bit for bit: the arguments
// are read through volatiles, so the calls below are not folded.
static void
d_tests_constant_evaluation(void)
{
    volatile double pair = 1000.0;
    volatile double far  = -1.0e22;
    volatile double hard = 1297464926182694.5;
    volatile double most = 6.008784808096727e+131;
    volatile double deg  = -5400.5;
    volatile double tiny = -1.0e-300;
    volatile double v[6] = { 0.5, -10.0, 20000000.0, 1.0e300,
                             -224327.826881815, 3.0 };

    D_TESTS_EXPECT( (d_tests_same_dbl(g_cwrap_pair,
                                      d_math_wrap_pi_dbl(pair))) &&
                    (d_tests_same_dbl(g_cwrap_far,
                                      d_math_wrap_two_pi_dbl(far))) &&
                    (d_tests_same_dbl(g_cwrap_hard,
                                      d_math_wrap_pi_dbl(hard))) &&
                    (d_tests_same_dbl(g_cwrap_hardest,
                                      d_math_wrap_two_pi_dbl(most))) &&
                    (d_tests_same_dbl(g_cwrap_180, d_math_wrap_180_dbl(deg))) &&
                    (d_tests_same_dbl(g_cwrap_360, d_math_wrap_360_dbl(tiny))),
                    "constant evaluation agrees with the run time: the "
                    "wraps, through each path", 0);
    D_TESTS_EXPECT( (d_tests_same_dbl(g_csin_small,
                                      d_internal_math_sin_pure_dbl(v[0])))  &&
                    (d_tests_same_dbl(g_csin_near,
                                      d_internal_math_sin_pure_dbl(v[1])))  &&
                    (d_tests_same_dbl(g_ccos_pair,
                                      d_internal_math_cos_pure_dbl(v[2])))  &&
                    (d_tests_same_dbl(g_ccos_far,
                                      d_internal_math_cos_pure_dbl(v[3])))  &&
                    (d_tests_same_dbl(g_ccos_last,
                                      d_internal_math_cos_pure_dbl(v[4])))  &&
                    (d_tests_same_dbl(g_csincos, d_tests_sincos_sum(v[5]))),
                    "constant evaluation agrees with the run time: the "
                    "sine and cosine, through each path", 0);
    {
        volatile double w[6] = { 0.5, -10.0, 2.0e7, 1.0e300,
                                 2.0004333457237025e+205, 1.5 };

        D_TESTS_EXPECT(
            (d_tests_same_dbl(g_ctan_small,
                              d_internal_math_tan_pure_dbl(w[0])))  &&
            (d_tests_same_dbl(g_ctan_near,
                              d_internal_math_tan_pure_dbl(w[1])))  &&
            (d_tests_same_dbl(g_ctan_pair,
                              d_internal_math_tan_pure_dbl(w[2])))  &&
            (d_tests_same_dbl(g_ctan_far,
                              d_internal_math_tan_pure_dbl(w[3])))  &&
            (d_tests_same_dbl(g_ctan_last,
                              d_internal_math_tan_pure_dbl(w[4])))  &&
            (d_tests_same_dbl(g_ctan_plain, d_internal_math_tan_pure_dbl(w[5]))),
            "constant evaluation agrees with the run time: the tangent, "
            "through each path", 0);
    }
#if !D_MATH_DBL_EVAL_WIDE
    {
        volatile double a = -7.5;
        volatile double b = 1.0e300;
        const dj_tests_reduced ra = d_tests_reduce_c(a);
        const dj_tests_reduced rb = d_tests_reduce_c(b);

        D_TESTS_EXPECT( (d_tests_same_dbl(g_creduce_pair.high, ra.high))  &&
                        (d_tests_same_dbl(g_creduce_pair.low, ra.low))    &&
                        (g_creduce_pair.quadrant == ra.quadrant)          &&
                        (d_tests_same_dbl(g_creduce_far.high, rb.high))   &&
                        (d_tests_same_dbl(g_creduce_far.low, rb.low))     &&
                        (g_creduce_far.quadrant == rb.quadrant),
                        "constant evaluation agrees with the run time: "
                        "reduce_half_pi, by each path", 0);
    }
    {
        volatile double a = 1.0e9;
        volatile double b = -1.0e22;
        volatile double c = 1087134412.9418426;
        const dj_tests_reduced ra = d_tests_reduce_path_c(a, 0);
        const dj_tests_reduced rb = d_tests_reduce_path_c(b, 1);
        const dj_tests_reduced rc = d_tests_reduce_path_c(c, 0);

        D_TESTS_EXPECT( (d_tests_same_dbl(g_creduce_cw.high, ra.high))   &&
                        (d_tests_same_dbl(g_creduce_cw.low, ra.low))     &&
                        (g_creduce_cw.quadrant == ra.quadrant)           &&
                        (d_tests_same_dbl(g_creduce_ph.high, rb.high))   &&
                        (d_tests_same_dbl(g_creduce_ph.low, rb.low))     &&
                        (g_creduce_ph.quadrant == rb.quadrant)           &&
                        (d_tests_same_dbl(g_creduce_tie.high, rc.high))  &&
                        (d_tests_same_dbl(g_creduce_tie.low, rc.low))    &&
                        (g_creduce_tie.quadrant == rc.quadrant)          &&
                        (d_tests_reduction_same(
                             g_creduce_triple,
                             d_math_reduce_half_pi_with_dbl(b, g_ctriple))),
                        "constant evaluation agrees with the run time: "
                        "the paths by name, at a half, and the triple", 0);
    }
#endif  // !D_MATH_DBL_EVAL_WIDE
    {
        volatile double a = 1.0e300;
        const dj_math_reduction_dbl f = d_math_reduce_half_pi_fixed_dbl(a);
        bool same = (d_tests_same_dbl(g_creduce_fixed.part[0], f.part[0]))  &&
                    (d_tests_same_dbl(g_creduce_fixed.part[1], f.part[1]))  &&
                    (d_tests_same_dbl(g_creduce_fixed.part[2], f.part[2]))  &&
                    (g_creduce_fixed.negative == f.negative)                &&
                    (g_creduce_fixed.quadrant == f.quadrant);
        int  i    = 0;

        for (i = 0; i < 7; ++i)
        {
            same = same && (g_creduce_fixed.word[i] == f.word[i]);
        }

        D_TESTS_EXPECT(same, "constant evaluation agrees with the run time: "
                             "reduce_half_pi_fixed", 0);
    }

    return;
}
#endif  // C++14

int
main(void)
{
    // the generator's start, the word 0x2545F4914F6CDD1D
    d_tests_seed(0x2545F491u, 0x4F6CDD1Du);
#if D_MATH_DBL_EVAL_WIDE
    printf("double evaluated wider than double: the wraps and the sine take "
           "their fixed path alone; reduce_half_pi, the pair path and the "
           "first phase not checked\n");
#endif  // D_MATH_DBL_EVAL_WIDE
    d_tests_refs();
    d_tests_hardest();
    d_tests_wraps_random(1000000L, 40.0);
    d_tests_wraps_random(200000L, 1023.99);
#if !D_MATH_DBL_EVAL_WIDE
    d_tests_reduce_paths(1000000L);
#endif  // !D_MATH_DBL_EVAL_WIDE
    d_tests_reduce_fixed();
#if !D_MATH_DBL_EVAL_WIDE
    d_tests_reduce_paths_refs();
    d_tests_reduce_knobs(200000L);
    d_tests_reduce_every_build();
#endif  // !D_MATH_DBL_EVAL_WIDE
    d_tests_reduce_specials();
    d_tests_degrees();
    d_tests_specials();
    d_tests_sincos_refs();
    d_tests_sincos_random(200000L, 40.0);
    d_tests_sincos_random(20000L, 1023.99);
    d_tests_sincos_specials();
    d_tests_sincos_small(100000L);
    d_tests_tan_refs();
    d_tests_tan_random(200000L, 40.0);
    d_tests_tan_random(20000L, 1023.99);
    d_tests_tan_specials();
#if ( defined(__cplusplus) &&                                                 \
      (__cplusplus >= 201402L) )
    d_tests_constant_evaluation();
#endif

    printf("t_circular: %ld checks, %ld failures\n", g_checks, g_failures);

    return (g_failures == 0) ? 0 : 1;
}
