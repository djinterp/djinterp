"""gen_c_math.stumpff - the text of stumpff.h (chunk 77, step 55, T4).

One module of scripts/gen_c_math_float.py, which runs them all; see it."""

from .common import (banner)
from .circular import (circ_floor_two_over_pi)
from .exp_d import (exp_d_literal)
from .stumpff_first import (stumpff_first)


# -----------------------------------------------------------------------------
# stumpff.h
# -----------------------------------------------------------------------------
# The double family's Stumpff functions c0 to c7, as ruling 15 places them
# with the sine and cosine (step 55, T4, the last of its three parts; S515).
# Every value is computed in a big float of 256 bits, from the series where
# |z| < 4 and from the cosine and sine of sqrt(z), or the hyperbolic cosine
# and sine of sqrt(-z), where |z| >= 4; the square root is a sum of doubles
# within 2^-231, each part reduced by circular.h's fixed path. Since chunk 81
# a first phase in pairs of doubles comes first (stumpff_first.py, S607),
# and the big float computes where it does not decide.

STUMPFF_COUNT = 8         # c0 to c7


def stumpff_two_over_pi_limbs():
    """2/pi 2^224, rounded down, as sixteen 16-bit limbs, the lowest first."""
    v = circ_floor_two_over_pi(224)
    limbs = [(v >> (16 * i)) & 0xFFFF for i in range(16)]
    assert v >> 256 == 0
    rows, row = [], []
    for i, x in enumerate(limbs):
        row.append("0x%04xul" % x)
        if len(row) == 6:
            rows.append(", ".join(row))
            row = []
    if row:
        rows.append(", ".join(row))
    return (",\n          ").join(rows)


def stumpff_ln2_128():
    """ln2/128 as the double nearest it, from integers alone."""
    from fractions import Fraction
    # ln 2 = sum over k of 1/(k 2^k), to 200 bits with its tail bounded
    bits = 200
    one = 1 << bits
    total, k, term = 0, 1, one // 2
    while term:
        total += term // k
        k += 1
        term //= 2
    lo = Fraction(total - 2 * k, one * 128)
    hi = Fraction(total + 2 * k, one * 128)
    a = exp_d_literal_of(lo)
    b = exp_d_literal_of(hi)
    assert a == b, (a, b)
    return a


def exp_d_literal_of(q):
    """the double nearest the fraction q > 0, as a literal."""
    from fractions import Fraction
    e = 0
    while q >= 2:
        q /= 2
        e += 1
    while q < 1:
        q *= 2
        e -= 1
    m = q * (1 << 52)
    n = int(m)
    r = m - n
    if r > Fraction(1, 2) or (r == Fraction(1, 2) and n % 2 == 1):
        n += 1
    if n == 1 << 53:
        n //= 2
        e += 1
    return exp_d_literal(n, e - 52)


STUMPFF_HEAD = r"""
/*
TABLE OF CONTENTS
=================
1.  THE BIG FLOAT: big_float.h's
    -----------------------------
2.  THE SQUARE ROOT AS DOUBLES
    --------------------------
    1.  The rest, in fixed point
    2.  sqrt|z|, exact to 2^-231
3.  THE PARTS OF THE CLOSED FORMS
    -----------------------------
    1.  The circle: cos s, sin s and sin^2(s/2)
    2.  The hyperbola: cosh s and sinh s
4.  THE FIRST PHASE, IN PAIRS OF DOUBLES
    ------------------------------------
    1.  The constants
    2.  A value and its bound, and the rounding test
    3.  The series, where |z| < 4
    4.  The circle, where 4 <= z < 2^52
    5.  The hyperbola, where -2^18 <= z <= -4
    6.  The first phase of c_k, and of c_0 to c_(n-1)
5.  THE STUMPFF FUNCTIONS
    ---------------------
    1.  The series, where |z| < 4
    2.  The closed forms, where |z| >= 4
    3.  stumpff and stumpff_each
*/

#ifndef DJINTERP_C_MATH_REAL_STUMPFF_H
#define DJINTERP_C_MATH_REAL_STUMPFF_H 1

// std
#include <float.h>             // DBL_MIN
#include <math.h>              // NAN, INFINITY
// djinterp
#include "./big_float.h"       // dj_internal_math_big_dbl, d_internal_math_big_*
#include "./circular.h"        // d_internal_math_reduce_fixed_dbl,
                               // d_internal_math_sincos_series_dbl
#include "./dd.h"              // dj_math_dd, d_math_dd_two_sum, ...
#include "./exponential_dbl.h" // d_internal_math_exp_arg_of_dbl,
                               // d_internal_math_exp_pair2_dbl
#include "./fixed_point.h"       // d_internal_math_exp_fixed_*_dbl,
                               // d_internal_math_exp_series_dbl
#include "./float_order.h"     // d_internal_math_binade_of_dbl
#include "./math_common.h"     // D_CONSTEXPR_CPP14_INLINE, D_MATH_FN_KERNEL,
                               // D_MATH_DBL_EVAL_WIDE
"""

STUMPFF_BODY = r"""

//==============================================================================
// 1.  THE BIG FLOAT
//==============================================================================
// big_float.h's: the big float of 256 bits on integers alone, its products,
// sums, quotients and rounding, which circular.h's tangent shares (chunk 78).


//==============================================================================
// 2.  THE SQUARE ROOT AS DOUBLES
//==============================================================================
// Where |z| >= 4, s = sqrt|z| is needed to 2^-231 of itself absolutely,
// however large: the circle's functions take s modulo 2 pi, and s reaches
// 2^512. It is kept as a sum of doubles, each reduced exactly by
// circular.h's fixed path: z' = |z| 2^-2p in [1, 4) by an exact scaling; s0,
// the double near sqrt z' by Newton's step from (z' + 1)/2; then, while
// the rest r = z' - (s0 + ... + sn)^2 exceeds 2^-(231 + p) of 2 s0, the
// next part r / (2 s0), and r less twice its product with each part before
// and its square. Each product is exact as a pair (dd.h's two_product, both
// parts used), and r is held in fixed point, to 2^-816, each double added
// exactly but for its bits under 2^-816: a size fixed beforehand, whatever
// the bits. A product below 2^-(p + 300) is left out: it moves r by less
// than 2^-(p + 290) in all, and no product formed falls low enough for its
// rest to be subnormal. Each part times 2^p is s's.


// 2.1    The rest, in fixed point
//------------------------------------------------------------------------------

// dj_internal_math_rest_dbl
//   struct: the square root's rest, in two's complement: the sum of limb[i]
// 2^(16 i), less 2^832 where limb[51] is 2^15 or more, times 2^-816. The
// rest stays below 2^-40 in magnitude.
struct dj_internal_math_rest_dbl
{
    unsigned long limb[52];
};

// d_internal_math_rest_add_dbl
//   _r + _x, |_x| below 2^-40: _x's bits exactly, but for those under
// 2^-816, which are dropped, so that its magnitude is truncated.
D_MATH_FN_KERNEL struct dj_internal_math_rest_dbl
d_internal_math_rest_add_dbl(
    struct dj_internal_math_rest_dbl _r,
    double                           _x
)
{
    // _x's significand fills limbs 12 to 15 of its big float, limb k's bit
    // 0 at 2^(16 k + exponent - 256): at bit 16 k + exponent + 560 of the
    // rest, which is at most 815 - 16 below 2^-40
    const struct dj_internal_math_big_dbl b = d_internal_math_big_of_dbl(_x);
    unsigned long add[52] = { 0 };
    unsigned long carry   = 0;
    int k = 0;
    int i = 0;

    if (d_internal_math_big_is_zero_dbl(b))
    {
        return _r;
    }

    for (k = 12; k < 16; ++k)
    {
        const int at = ((16 * k) + b.exponent) + 560;

        if (at >= 0)
        {
            const int q = at / 16;
            const int o = at % 16;

            if (q < 52)
            {
                add[q] |= (b.limb[k] << o) & 0xFFFFul;
            }

            if ( (o > 0) && ((q + 1) < 52) )
            {
                add[q + 1] |= b.limb[k] >> (16 - o);
            }
        }
        else if (at > -16)
        {
            add[0] |= b.limb[k] >> (-at);
        }
    }

    // the sum, or the difference, modulo 2^832
    for (i = 0; i < 52; ++i)
    {
        if (!b.negative)
        {
            const unsigned long v = (_r.limb[i] + add[i]) + carry;

            _r.limb[i] = v & 0xFFFFul;
            carry      = v >> 16;
        }
        else
        {
            const unsigned long need = add[i] + carry;

            carry      = (_r.limb[i] < need) ? 1ul
                                             : 0ul;
            _r.limb[i] = (_r.limb[i] + (carry << 16)) - need;
        }
    }

    return _r;
}

// d_internal_math_rest_value_dbl
//   _r's value, within 2^-47 of itself relatively: its top 64 bits from its
// top limb that is not 0, the rest dropped, rounded once to a double.
D_MATH_FN_KERNEL double
d_internal_math_rest_value_dbl(
    struct dj_internal_math_rest_dbl _r
)
{
    const bool negative = (_r.limb[51] >= 0x8000ul);
    double m = 0.0;
    int    t = 51;
    int    i = 0;

    // the magnitude: for a negative value, 2^832 less it, by the
    // complement and 1
    if (negative)
    {
        unsigned long carry = 1;

        for (i = 0; i < 52; ++i)
        {
            const unsigned long v = ((~_r.limb[i]) & 0xFFFFul) + carry;

            _r.limb[i] = v & 0xFFFFul;
            carry      = v >> 16;
        }
    }

    while ( (t >= 0) && (_r.limb[t] == 0ul) )
    {
        --t;
    }

    if (t < 0)
    {
        return 0.0;
    }

    // limbs t to t - 3, each exact in the sum but the last, which rounds
    for (i = t; i > (t - 4); --i)
    {
        m = (m * 65536.0) + (double)d_internal_math_big_limb_dbl(_r.limb, 52,
                                                                 i);
    }

    m = d_internal_math_exp_times_pow2_dbl(m, (16 * (t - 3)) - 816);

    return negative ? -m
                    : m;
}


// 2.2    sqrt|z|, exact to 2^-231
//------------------------------------------------------------------------------

// dj_internal_math_sqrt_parts_dbl
//   struct: s = sqrt|z| as count doubles, the largest first, within 2^-231
// of s; s0, the first, its double within a few ulps.
struct dj_internal_math_sqrt_parts_dbl
{
    double part[24];
    int    count;
};

// d_internal_math_sqrt_parts_dbl
//   sqrt(_a) as parts, 4 <= _a <= DBL_MAX; see above.
D_MATH_FN_KERNEL struct dj_internal_math_sqrt_parts_dbl
d_internal_math_sqrt_parts_dbl(
    double _a
)
{
    struct dj_internal_math_sqrt_parts_dbl result = { { 0.0 }, 0 };
    struct dj_internal_math_rest_dbl       r      = { { 0 } };
    const struct dj_internal_math_binade_dbl b =
        d_internal_math_binade_of_dbl(_a);
    // z' = a 2^-2p in [1, 4), exactly: 2p is at most 1022
    const int    p = b.exponent / 2;
    const double z = _a * d_internal_math_exp_pow2_dbl(-2 * p);
    double s0 = (z + 1.0) * 0.5;
    int    i  = 0;
    int    n  = 0;

    // Newton's step: a quotient and a sum, which no compiler fuses
    for (i = 0; i < 7; ++i)
    {
        s0 = (s0 + (z / s0)) * 0.5;
    }

    {
        // r = z' - s0^2, exactly: s0^2 within a factor 2 of z', so z' - its
        // high part is exact
        const struct dj_math_dd sq = d_math_dd_two_product(s0, s0);

        r = d_internal_math_rest_add_dbl(r, z - sq.high);
        r = d_internal_math_rest_add_dbl(r, -sq.low);
    }

    result.part[0] = s0;
    result.count   = 1;

    {
        // the rest's target, 2^-(231 + p) of 2 s0, and the least product kept
        const double target = d_internal_math_exp_pow2_dbl(-(231 + p)) *
                              (2.0 * s0);
        const double least  = d_internal_math_exp_pow2_dbl(-(300 + p));

        for (n = 1; n < 24; ++n)
        {
            const double rv = d_internal_math_rest_value_dbl(r);
            double       sn = 0.0;

            if ( (rv < target) && (rv > -target) )
            {
                break;
            }

            sn = rv / (2.0 * s0);

            // r less 2 sn (s0 + ... + s(n-1)) and sn^2
            for (i = 0; i <= n; ++i)
            {
                const double a = (i < n) ? (2.0 * result.part[i])
                                         : sn;
                const double m = a * sn;

                if ( (m >= least) || (m <= -least) )
                {
                    const struct dj_math_dd pr = d_math_dd_two_product(a, sn);

                    r = d_internal_math_rest_add_dbl(r, -pr.high);
                    r = d_internal_math_rest_add_dbl(r, -pr.low);
                }
            }

            result.part[n] = sn;
            result.count   = n + 1;
        }
    }

    // each part times 2^p, exactly: p is at most 511, and no part falls
    // below 2^-(300 + p)
    for (i = 0; i < result.count; ++i)
    {
        result.part[i] = result.part[i] * d_internal_math_exp_pow2_dbl(p);
    }

    return result;
}


//==============================================================================
// 3.  THE PARTS OF THE CLOSED FORMS
//==============================================================================
// Where |z| >= 4, c0 and c1 come from s = sqrt|z|: cos s and sin s / s for
// z > 0, cosh s and sinh s / s for z < 0, and every other c_k from them by
// the recurrence c_(k+2) = (c_k - 1/k!) / (-z), unrolled: c_k = (c_b - the
// first m terms of c_b's series) / (-z)^m, b = k mod 2, k = b + 2 m. For an
// even k and z > 0, c0 - 1 is taken as -2 sin^2(s/2), which keeps its
// accuracy where cos s is near 1.

// dj_internal_math_stumpff_base_dbl
//   struct: what every c_k is made of where |z| >= 4.
struct dj_internal_math_stumpff_base_dbl
{
    struct dj_internal_math_big_dbl c0;       // cos s or cosh s
    struct dj_internal_math_big_dbl c1;       // sin s / s or sinh s / s
    struct dj_internal_math_big_dbl less1;    // c0 - 1
    struct dj_internal_math_big_dbl minus_z;  // -z
    struct dj_internal_math_big_dbl inverse;  // 1 / (-z)
};


// 3.1    The circle: cos s, sin s and sin^2(s/2)
//------------------------------------------------------------------------------
// s's angle in quarter turns, modulo 4, is the sum of its parts': each from
// circular.h's fixed path, within 1 + 2^-11 units of 2^-224 (S511), or,
// below 2^-60, the part times 2/pi in fixed point. Halved, it is s/2's
// angle modulo pi, which is all sin(s/2) cos(s/2), sin^2(s/2) and so sin s
// and cos s need: q, the quarter turn nearest it, and t = g pi/2, |g| <=
// 1/2; sin t and cos t by circular.h's last phase's series.

// d_internal_math_two_over_pi_fixed_dbl
//   2/pi 2^224, rounded down, its limbs written by the generator.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_fixed_dbl
d_internal_math_two_over_pi_fixed_dbl(void)
{
    const struct dj_internal_math_exp_fixed_dbl result =
        { { @TWO_OVER_PI_LIMBS@ } };

    return result;
}

// d_internal_math_stumpff_circle_dbl
//   cos s, sin s / s and cos s - 1 for s the sum of _s's parts, s >= 2.
D_MATH_FN_KERNEL struct dj_internal_math_stumpff_base_dbl
d_internal_math_stumpff_circle_dbl(
    struct dj_internal_math_sqrt_parts_dbl _s,
    struct dj_internal_math_big_dbl       _big_s
)
{
    struct dj_internal_math_stumpff_base_dbl result =
        { { { 0 }, 0, false }, { { 0 }, 0, false }, { { 0 }, 0, false },
          { { 0 }, 0, false }, { { 0 }, 0, false } };
    struct dj_internal_math_exp_fixed_dbl u    = { { 0 } };
    struct dj_internal_math_exp_fixed_dbl four = { { 0 } };
    int i = 0;

    four.limb[14] = 4ul;

    // u: the angle in quarter turns, each part's added with 4 more, so
    // that u stays positive; the whole taken modulo 4 at the end
    for (i = 0; i < _s.count; ++i)
    {
        const double x  = _s.part[i];
        const double ax = (x < 0.0) ? -x : x;

        if (ax >= d_internal_math_exp_pow2_dbl(-60))
        {
            const struct dj_internal_math_fixed_angle_dbl a =
                d_internal_math_reduce_fixed_dbl(x);

            u = d_internal_math_exp_fixed_add_dbl(u, four);
            u.limb[14] += (unsigned long)a.quadrant;
            u = a.negative ? d_internal_math_exp_fixed_sub_dbl(u, a.f)
                           : d_internal_math_exp_fixed_add_dbl(u, a.f);
        }
        else
        {
            // x 2/pi, the part's bits below 2^-224 dropped
            const struct dj_internal_math_exp_fixed_dbl f =
                d_internal_math_exp_fixed_mul_dbl(
                    d_internal_math_exp_fixed_of_dbl(ax),
                    d_internal_math_two_over_pi_fixed_dbl());

            u = d_internal_math_exp_fixed_add_dbl(u, four);
            u = (x < 0.0) ? d_internal_math_exp_fixed_sub_dbl(u, f)
                          : d_internal_math_exp_fixed_add_dbl(u, f);
        }

        d_internal_math_exp_fixed_carry_dbl(u.limb, 16);
    }

    u.limb[14] = u.limb[14] % 4ul;
    u.limb[15] = 0ul;

    {
        // v = u / 2, s/2's angle in quarter turns modulo 2; q the nearest
        // quarter turn and g the rest, |g| <= 1/2
        struct dj_internal_math_exp_fixed_dbl v    = { { 0 } };
        struct dj_internal_math_exp_fixed_dbl half = { { 0 } };
        struct dj_internal_math_exp_fixed_dbl g    = { { 0 } };
        unsigned long q    = 0;
        bool          down = false;

        for (i = 0; i < 16; ++i)
        {
            v.limb[i] = ((u.limb[i] >> 1) |
                         (((i < 15) ? u.limb[i + 1] : 0ul) << 15)) & 0xFFFFul;
        }

        q         = v.limb[14];
        v.limb[14] = 0ul;
        half.limb[13] = 0x8000ul;

        if (d_internal_math_exp_fixed_less_dbl(half, v))
        {
            struct dj_internal_math_exp_fixed_dbl one = { { 0 } };

            one.limb[14] = 1ul;
            g    = d_internal_math_exp_fixed_sub_dbl(one, v);
            q    = q + 1ul;
            down = true;
        }
        else
        {
            g = v;
        }

        {
            const struct dj_internal_math_exp_fixed_dbl t =
                d_internal_math_exp_fixed_mul_dbl(
                    g, d_internal_math_half_pi_fixed_dbl());
            const struct dj_internal_math_big_dbl st =
                d_internal_math_big_of_fixed_dbl(
                    d_internal_math_sincos_series_dbl(t, false), false, 0);
            const struct dj_internal_math_big_dbl ct =
                d_internal_math_big_of_fixed_dbl(
                    d_internal_math_sincos_series_dbl(t, true), false, 0);
            const struct dj_internal_math_big_dbl one =
                d_internal_math_big_of_dbl(1.0);
            // with a = s/2 = q pi/2 + (down ? -t : t): for an even q,
            // sin a = +-sin t and cos a = +-cos t; for an odd one, sin a =
            // +-cos t and cos a = -+sin t
            const bool odd = ((q % 2ul) == 1ul);
            const struct dj_internal_math_big_dbl sin2 =
                odd ? d_internal_math_big_mul_dbl(ct, ct)
                    : d_internal_math_big_mul_dbl(st, st);
            // sin s = 2 sin a cos a: + 2 sin t cos t for q even and t up,
            // the sign flipping with each of odd and down
            const struct dj_internal_math_big_dbl sc =
                d_internal_math_big_scale_dbl(
                    d_internal_math_big_mul_dbl(st, ct), 1);
            const struct dj_internal_math_big_dbl sin_s =
                (odd != down) ? d_internal_math_big_neg_dbl(sc)
                              : sc;

            result.less1 = d_internal_math_big_neg_dbl(
                               d_internal_math_big_scale_dbl(sin2, 1));
            result.c0    = d_internal_math_big_add_dbl(one, result.less1);
            result.c1    = d_internal_math_big_div_dbl(sin_s, _big_s);
        }
    }

    return result;
}


// 3.2    The hyperbola: cosh s and sinh s
//------------------------------------------------------------------------------
// e^s and e^-s for s in [2, 1100] as exp's last phase forms e^x: s in
// fixed point from its parts; n the integer nearest s / (ln2/128); r = s -
// n ln2/128, |r| < 2^-8; e^r and e^-r by exp's series; times 2^(j/128)
// from exp's table and 2^e, n = 128 e + j, or for e^-s, -n's.

// d_internal_math_stumpff_hyperbola_dbl
//   cosh s, sinh s / s and cosh s - 1 for s the sum of _s's parts, 2 <= s
// <= 1100.
D_MATH_FN_KERNEL struct dj_internal_math_stumpff_base_dbl
d_internal_math_stumpff_hyperbola_dbl(
    struct dj_internal_math_sqrt_parts_dbl _s,
    struct dj_internal_math_big_dbl       _big_s
)
{
    struct dj_internal_math_stumpff_base_dbl result =
        { { { 0 }, 0, false }, { { 0 }, 0, false }, { { 0 }, 0, false },
          { { 0 }, 0, false }, { { 0 }, 0, false } };
    struct dj_internal_math_exp_fixed_dbl plus  = { { 0 } };
    struct dj_internal_math_exp_fixed_dbl minus = { { 0 } };
    int i = 0;

    // s in fixed point: each part's bits below 2^-224 dropped
    for (i = 0; i < _s.count; ++i)
    {
        const double x = _s.part[i];

        if (x > 0.0)
        {
            plus = d_internal_math_exp_fixed_add_dbl(
                       plus, d_internal_math_exp_fixed_of_dbl(x));
        }
        else
        {
            minus = d_internal_math_exp_fixed_add_dbl(
                        minus, d_internal_math_exp_fixed_of_dbl(-x));
        }
    }

    {
        const struct dj_internal_math_exp_fixed_dbl s =
            d_internal_math_exp_fixed_sub_dbl(plus, minus);
        // n, the integer nearest s / (ln2/128): a quotient and a sum, which
        // no compiler fuses
        const double shift = d_internal_math_exp_pow2_dbl(52) * 1.5;
        const double n     = ((_s.part[0] / @LN2_128@) + shift) - shift;
        const struct dj_internal_math_exp_fixed_dbl c =
            d_internal_math_exp_ln2_times_dbl(n);
        const bool below = d_internal_math_exp_fixed_less_dbl(s, c);
        const struct dj_internal_math_exp_fixed_dbl r =
            below ? d_internal_math_exp_fixed_sub_dbl(c, s)
                  : d_internal_math_exp_fixed_sub_dbl(s, c);
        const long nn = (long)n;
        const int  j  = (int)(nn % 128);
        const int  e  = (int)(nn / 128);
        // -n = 128 e2 + j2
        const int  j2 = (j == 0) ? 0
                                 : (128 - j);
        const int  e2 = (j == 0) ? -e
                                 : (-e - 1);
        const struct dj_internal_math_exp_fixed_dbl up =
            d_internal_math_exp_fixed_mul_dbl(
                d_internal_math_exp_fixed_read_dbl(60 + (57 * j), 57, 0),
                d_internal_math_exp_series_dbl(r, below));
        const struct dj_internal_math_exp_fixed_dbl down =
            d_internal_math_exp_fixed_mul_dbl(
                d_internal_math_exp_fixed_read_dbl(60 + (57 * j2), 57, 0),
                d_internal_math_exp_series_dbl(r, !below));
        const struct dj_internal_math_big_dbl big =
            d_internal_math_big_of_fixed_dbl(up, false, e);
        const struct dj_internal_math_big_dbl lesser =
            d_internal_math_big_of_fixed_dbl(down, false, e2);
        const struct dj_internal_math_big_dbl one =
            d_internal_math_big_of_dbl(1.0);

        result.c0    = d_internal_math_big_scale_dbl(
                           d_internal_math_big_add_dbl(big, lesser), -1);
        result.less1 = d_internal_math_big_sub_dbl(result.c0, one);
        result.c1    = d_internal_math_big_div_dbl(
                           d_internal_math_big_scale_dbl(
                               d_internal_math_big_sub_dbl(big, lesser), -1),
                           _big_s);
    }

    return result;
}


@FIRST@
//==============================================================================
// 5.  THE STUMPFF FUNCTIONS
//==============================================================================
// c_k(z) = the sum over j of (-z)^j / (k + 2 j)!, c0(z) = cos sqrt z and
// c1(z) = sin sqrt z / sqrt z for z > 0, cosh and sinh of sqrt(-z) for z <
// 0, c_k(z) = 1/k! - z c_(k+2)(z): the functions of Kepler's problem in
// universal variables, for 0 <= k <= 7. Each is first computed by the first
// phase (section 4), and where it does not decide in the big float and
// rounded once.


// 5.1    The series, where |z| < 4
//------------------------------------------------------------------------------
// The terms from 1/k!, each the last times -z and divided by (k + 2 j + 1)
// (k + 2 j + 2), the positive and the negative summed apart, until a term
// falls 280 bits below the first: some 40 terms at |z| near 4.

// d_internal_math_stumpff_series_dbl
//   c_k(_z) in the big float, |_z| < 4, 0 <= _k <= 7.
D_MATH_FN_KERNEL struct dj_internal_math_big_dbl
d_internal_math_stumpff_series_dbl(
    int    _k,
    double _z
)
{
    const struct dj_internal_math_big_dbl minus_z =
        d_internal_math_big_of_dbl(-_z);
    struct dj_internal_math_big_dbl term  = d_internal_math_big_of_dbl(1.0);
    struct dj_internal_math_big_dbl plus  = { { 0 }, 0, false };
    struct dj_internal_math_big_dbl minus = { { 0 }, 0, false };
    int first = 0;
    int i     = 0;
    int j     = 0;

    for (i = 2; i <= _k; ++i)
    {
        term = d_internal_math_big_div_small_dbl(term, (unsigned long)i);
    }

    plus  = term;
    first = term.exponent;

    for (j = 0; j < 64; ++j)
    {
        const unsigned long d = (unsigned long)((_k + (2 * j)) + 1) *
                                (unsigned long)((_k + (2 * j)) + 2);

        term = d_internal_math_big_div_small_dbl(
                   d_internal_math_big_mul_dbl(term, minus_z), d);

        if ( d_internal_math_big_is_zero_dbl(term) ||
             (term.exponent < (first - 280)) )
        {
            break;
        }

        if (term.negative)
        {
            minus = d_internal_math_big_add_dbl(
                        minus, d_internal_math_big_neg_dbl(term));
        }
        else
        {
            plus = d_internal_math_big_add_dbl(plus, term);
        }
    }

    return d_internal_math_big_sub_dbl(plus, minus);
}


// 5.2    The closed forms, where |z| >= 4
//------------------------------------------------------------------------------

// d_internal_math_stumpff_base_of_dbl
//   the closed forms' parts for _z, 4 <= |_z|, z <= DBL_MAX, -1100^2 <= z.
D_MATH_FN_KERNEL struct dj_internal_math_stumpff_base_dbl
d_internal_math_stumpff_base_of_dbl(
    double _z
)
{
    const struct dj_internal_math_sqrt_parts_dbl s =
        d_internal_math_sqrt_parts_dbl((_z < 0.0) ? -_z : _z);
    struct dj_internal_math_big_dbl big_s = { { 0 }, 0, false };
    struct dj_internal_math_stumpff_base_dbl result =
        { { { 0 }, 0, false }, { { 0 }, 0, false }, { { 0 }, 0, false },
          { { 0 }, 0, false }, { { 0 }, 0, false } };
    int i = 0;

    // s from its parts, the least first
    for (i = s.count - 1; i >= 0; --i)
    {
        big_s = d_internal_math_big_add_dbl(
                     big_s, d_internal_math_big_of_dbl(s.part[i]));
    }

    result = (_z > 0.0) ? d_internal_math_stumpff_circle_dbl(s, big_s)
                        : d_internal_math_stumpff_hyperbola_dbl(s, big_s);
    result.minus_z = d_internal_math_big_of_dbl(-_z);
    result.inverse = d_internal_math_big_div_dbl(
                         d_internal_math_big_of_dbl(1.0), result.minus_z);

    return result;
}

// d_internal_math_stumpff_closed_dbl
//   c_k from _base, 0 <= _k <= 7: c_b less the first m terms of c_b's series,
// for k = b + 2 m, times (1 / (-z))^m; for an even k, from c0 - 1 and the
// terms from the second.
D_MATH_FN_KERNEL struct dj_internal_math_big_dbl
d_internal_math_stumpff_closed_dbl(
    struct dj_internal_math_stumpff_base_dbl _base,
    int                                      _k
)
{
    const int b = _k % 2;
    const int m = _k / 2;
    struct dj_internal_math_big_dbl d    = (b == 0) ? _base.less1
                                                     : _base.c1;
    struct dj_internal_math_big_dbl term = d_internal_math_big_of_dbl(1.0);
    int j = 0;

    if (_k == 0)
    {
        return _base.c0;
    }

    // term j = (-z)^j / (b + 2 j)!: the first, for an odd k, is 1; for an
    // even one, c0 - 1 already holds it
    for (j = 0; j < m; ++j)
    {
        if (j > 0)
        {
            const unsigned long q = (unsigned long)((b + (2 * j)) - 1) *
                                    (unsigned long)(b + (2 * j));

            term = d_internal_math_big_div_small_dbl(
                       d_internal_math_big_mul_dbl(term, _base.minus_z), q);
        }

        if ( (b == 1) || (j > 0) )
        {
            d = d_internal_math_big_sub_dbl(d, term);
        }
    }

    for (j = 0; j < m; ++j)
    {
        d = d_internal_math_big_mul_dbl(d, _base.inverse);
    }

    return d;
}


// 5.3    stumpff and stumpff_each
//------------------------------------------------------------------------------
// NaN gives NaN, and so does a k outside [0, 7]; c_k(0) = 1/k!; c_k(-inf)
// = +inf, and so for z < -1100^2, where every c_k overflows; c0(+inf) is
// NaN, cos sqrt z having no limit, and c_k(+inf) = +0 for k >= 1.

// d_internal_math_stumpff_special_dbl
//   whether _z needs no computation, and then c_k(_z) in *_value.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_math_stumpff_special_dbl(
    int     _k,
    double  _z,
    double* _value
)
{
    if ( (_z != _z) || (_k < 0) || (_k > 7) )
    {
        *_value = (double)NAN;

        return true;
    }

    if (_z < -1210000.0)
    {
        *_value = (double)INFINITY;

        return true;
    }

    if (_z > DBL_MAX)
    {
        *_value = (_k == 0) ? (double)NAN
                            : 0.0;

        return true;
    }

    return false;
}

// d_math_stumpff_dbl
//   c_k(_z), the Stumpff function, for 0 <= _k <= 7, correctly rounded where
// the computation's bound decides: the first phase's, where it decides
// (section 4), and the big float's elsewhere (proofs/stumpff_bounds.py):
// before its one rounding the value lies within 2^-210 of itself, or, for
// c0, c1 and c2 where z >= 4, within 2^-216 of itself over |cos s|, |sin s|
// or 1 - cos s, s = sqrt z; at c0's zero below 4, 2^-192. See section 5.3
// for the special values.
D_CONSTEXPR_CPP14_INLINE double
d_math_stumpff_dbl(
    int    _k,
    double _z
)
{
    double value = 0.0;

    D_MATH_DBL_REFUSE(_z);

    if (d_internal_math_stumpff_special_dbl(_k, _z, &value))
    {
        return value;
    }

#if !D_MATH_DBL_EVAL_WIDE
    if (d_internal_math_stumpff_one1_dbl(_k, _z, &value))
    {
        return value;
    }
#endif  // !D_MATH_DBL_EVAL_WIDE

    if ( (_z < 4.0) && (_z > -4.0) )
    {
        return d_internal_math_big_round_dbl(
                   d_internal_math_stumpff_series_dbl(_k, _z));
    }

#if !D_MATH_DBL_EVAL_WIDE
    return d_internal_math_big_round_dbl(
               d_internal_math_stumpff_closed_dbl(
                   d_internal_math_stumpff_base_of_dbl(_z), _k));
#else
    // the square root's exact sums need double evaluated as double
    return (double)NAN;
#endif  // !D_MATH_DBL_EVAL_WIDE
}

// d_math_stumpff_each_dbl
//   c_0(_z) to c_(_count - 1)(_z) in _c[0] to _c[_count - 1], each as
// stumpff gives it, from one square root and one reduction: the first
// phase's, and the big float's for each value it does not decide; the count
// written, 0 where _count is outside [1, 8].
D_CONSTEXPR_CPP14_INLINE int
d_math_stumpff_each_dbl(
    double  _z,
    int     _count,
    double* _c
)
{
    int decided = 0;
    int k       = 0;

    D_MATH_DBL_REFUSE(_z);

    if ( (_count < 1) || (_count > 8) )
    {
        return 0;
    }

    if (d_internal_math_stumpff_special_dbl(0, _z, &_c[0]))
    {
        for (k = 0; k < _count; ++k)
        {
            (void)d_internal_math_stumpff_special_dbl(k, _z, &_c[k]);
        }

        return _count;
    }

#if !D_MATH_DBL_EVAL_WIDE
    decided = d_internal_math_stumpff_each1_dbl(_z, _count, _c);

    if (decided == ((1 << _count) - 1))
    {
        return _count;
    }
#endif  // !D_MATH_DBL_EVAL_WIDE

    if ( (_z < 4.0) && (_z > -4.0) )
    {
        for (k = 0; k < _count; ++k)
        {
            if ((decided & (1 << k)) == 0)
            {
                _c[k] = d_internal_math_big_round_dbl(
                            d_internal_math_stumpff_series_dbl(k, _z));
            }
        }

        return _count;
    }

#if !D_MATH_DBL_EVAL_WIDE
    {
        const struct dj_internal_math_stumpff_base_dbl base =
            d_internal_math_stumpff_base_of_dbl(_z);

        for (k = 0; k < _count; ++k)
        {
            if ((decided & (1 << k)) == 0)
            {
                _c[k] = d_internal_math_big_round_dbl(
                            d_internal_math_stumpff_closed_dbl(base, k));
            }
        }
    }
#else
    for (k = 0; k < _count; ++k)
    {
        _c[k] = (double)NAN;
    }
#endif  // !D_MATH_DBL_EVAL_WIDE

    return _count;
}
"""

STUMPFF_TAIL = r"""

#endif  // DJINTERP_C_MATH_REAL_STUMPFF_H
"""


def stumpff():
    lines = [
        "The double family's Stumpff functions c0 to c7 (step 55, T4, ruling",
        "15), the last part of the sine and cosine's work in 6a (chunk 77).",
        "  GENERATED by scripts/gen_c_math_float.py: edit the generator, not this",
        "file.",
        "",
        "  stumpff(k, z) gives c_k(z) = the sum over j of (-z)^j / (k + 2 j)!,",
        "for 0 <= k <= 7: c0(z) = cos sqrt z and c1(z) = sin sqrt z / sqrt z",
        "for z > 0, cosh and sinh of sqrt(-z) for z < 0, and c_k(z) = 1/k! - z",
        "c_(k+2)(z), the functions of Kepler's problem in universal variables;",
        "stumpff_each(z, n, c) gives c0 to c(n-1) at once. Each value is",
        "computed first in pairs of doubles with a bound on its error, and",
        "rounded where the bound allows, every value but some four in 10^5",
        "where |z| < 4, 4 <= z < 2^52 or -2^18 <= z <= -4 (chunk 81);",
        "else in a big float of 256 bits - from the series where |z| < 4,",
        "from cos and sin, or cosh and sinh, of s = sqrt|z| where |z| >= 4, s a",
        "sum of doubles within 2^-231 and each part reduced by",
        "circular.h's fixed path - and rounded once: correctly rounded where",
        "that computation's bound decides, which is every argument but one",
        "lying within the bound of a rounding midpoint; none is known.",
        "Every function is double arithmetic and integers alone - no long",
        "double and no C library - and a constant expression from C++14, and",
        "its results are the same bits wherever it compiles, in a build that",
        "fuses a multiply and an add among them; where double is evaluated",
        "wider than double, a 32-bit x87, they refuse to compile, as",
        "reduce_half_pi does.",
    ]
    text = banner("stumpff.h", lines, "2026.12.05", "2026.12.22")
    text += "\n" + STUMPFF_HEAD
    body = STUMPFF_BODY.replace("@FIRST@", stumpff_first())
    body = body.replace("@TWO_OVER_PI_LIMBS@", stumpff_two_over_pi_limbs())
    body = body.replace("@LN2_128@", stumpff_ln2_128())
    assert "@" not in body.replace("@param", ""), "a placeholder left"
    text += body
    text += STUMPFF_TAIL
    return text
