"""gen_c_math.big_functions - the text of big_functions.h (chunk 113): the
elementary functions in big_float.h's 256 bits, and the last phase, which works
a real function out again in them where its pair cannot tell which of two values
is the nearer (S816)."""

from .common import FAMILIES, banner, instantiate
from .in_double import in_double


def _ln2(bits):
    """floor-ish of ln 2 times 2^bits, by 18 atanh(1/26) - 2 atanh(1/4801) + 8
    atanh(1/8749), forty bits further than is kept."""
    def atanh(n):
        term = (1 << (bits + 40)) // n
        total, k = term, 1
        while term:
            term //= n * n
            k += 2
            total += term // k
        return total
    return (18 * atanh(26) - 2 * atanh(4801) + 8 * atanh(8749)) >> 40


def _pi(bits):
    """floor-ish of pi times 2^bits, by Machin's 16 atan(1/5) - 4 atan(1/239),
    forty bits further than is kept."""
    def atan(n):
        term = (1 << (bits + 40)) // n
        total, k, sign = term, 1, -1
        while term:
            term //= n * n
            k += 2
            total += sign * (term // k)
            sign = -sign
        return total
    return (16 * atan(5) - 4 * atan(239)) >> 40


def _limbs(value):
    """the sixteen 16-bit limbs of a 256-bit value, the lowest first."""
    return ", ".join("0x%04Xul" % ((value >> (16 * i)) & 0xFFFF)
                     for i in range(16))


# ln 2 in (1/2, 1) and pi/4 in (1/2, 1), 256 bits after the point
LN2 = _ln2(256)
QUARTER_PI = _pi(256) >> 2
assert LN2 >> 255 == 1 and QUARTER_PI >> 255 == 1


BIG_FUNCTIONS_HEAD = r"""
/*
TABLE OF CONTENTS
=================
1.  THE ELEMENTARY FUNCTIONS IN 256 BITS
    ------------------------------------
    1.  To and from a long double
    2.  The square root and the exponential
    3.  The sine and the cosine
    4.  The angle and the logarithm
    5.  The hyperbolic functions, and the one that is asked for
    6.  Exact sums, and what is left at a midpoint
2.  THE LAST PHASE
    --------------
    1.  To float
    2.  To double
    3.  To long double
*/

#ifndef DJINTERP_C_MATH_PRECISION_BIG_FUNCTIONS_H
#define DJINTERP_C_MATH_PRECISION_BIG_FUNCTIONS_H 1

// std
#include <float.h>             // LDBL_MANT_DIG, LDBL_EPSILON, FLT_MAX_EXP
#include <math.h>              // HUGE_VAL
// djinterp
#include "../config/c/cfg_precision.h"  // D_CFG_MATH_LAST_PHASE
#include "./big_float.h"         // d_internal_math_big_*
#include "./float_order.h"       // d_internal_math_pow2_*
#include "./math_common.h"       // D_MATH_FN_KERNEL
#include "./exact_arithmetic.h"  // d_internal_math_round_pair_*
#include "./sqrt.h"              // d_internal_math_sqrt_pure_ldbl
#include "./trigonometric_kernels.h"  // the digits of 2/pi
"""

BIG_FUNCTIONS_BODY = r"""

//==============================================================================
// 1.  THE ELEMENTARY FUNCTIONS IN 256 BITS
//==============================================================================
// What decides where a pair of long doubles cannot: the elementary functions
// on big_float.h's numbers, some 240 bits of each value right, on integers but
// for a first approximation in long double, one of a few thousand, on a grid of
// 2^-30, which every long double rounds alike: so that all 256 bits are the same
// wherever they are computed. A kernel whose pair lies too near the middle of two neighbours, or
// whose terms have cancelled past the pairs, is worked out again with these
// (S816), as each of exponential_dbl.h's functions is in its last phase.

// 1.1    To and from a long double
//------------------------------------------------------------------------------

// d_internal_math_big_of_ldbl
//   _x exactly, _x finite: its significand's 16-bit digits, eight at most, each
// step exact.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_of_ldbl(
    long double _x
)
{
    unsigned long digit[8] = { 0 };
    long double   ax       = (_x < 0.0L) ? -_x : _x;
    int           off      = 0;
    int           i        = 0;

    if (ax == 0.0L)
    {
        const struct dj_internal_math_big_dbl zero = { { 0 }, 0, false };

        return zero;
    }

    // a subnormal scaled into the normal range first, exactly
    if (ax < LDBL_MIN)
    {
        ax  = ax * d_internal_math_pow2_ldbl(LDBL_MANT_DIG);
        off = LDBL_MANT_DIG;
    }

    {
        const struct dj_internal_math_binade_ldbl b =
            d_internal_math_binade_of_ldbl(ax);
        // in [2^15, 2^16)
        long double m = (ax / b.power) * 32768.0L;

        for (i = 7; i >= 0; --i)
        {
            digit[i] = (unsigned long)m;
            m        = (m - (long double)digit[i]) * 65536.0L;
        }

        return d_internal_math_big_of_limbs_dbl(digit, 8,
                                                (b.exponent - off) - 127,
                                                (_x < 0.0L));
    }
}

// d_internal_math_big_of_pair_ldbl
//   (_p.high + _p.low) 2^_exponent, exactly where the two lie within 256 bits.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_of_pair_ldbl(
    struct dj_internal_math_pair_ldbl _p,
    int                               _exponent
)
{
    return d_internal_math_big_scale_dbl(
        d_internal_math_big_add_dbl(d_internal_math_big_of_ldbl(_p.high),
                                    d_internal_math_big_of_ldbl(_p.low)),
        _exponent);
}

// dj_internal_math_big_pair_ldbl
//   struct: a big number as a pair of long doubles times 2^exponent.
struct dj_internal_math_big_pair_ldbl
{
    struct dj_internal_math_pair_ldbl value;     // value.high in [1, 2]
    int                               exponent;
};

@BIG_PAIR@// d_internal_math_big_snug_dbl
//   _w to 232 bits, to the nearest: a value that has as many bits or fewer, and
// was found to within 2^-234 of itself, is that value again, so that a midpoint
// between two of a family's values is one. A long double of 113 bits needs as
// many: e^(2^-113) is a midpoint but for 2^-227.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_snug_dbl(
    struct dj_internal_math_big_dbl _w
)
{
    // half of the last bit kept
    unsigned long carry = 0x80ul;
    int           i     = 0;

    if (d_internal_math_big_is_zero_dbl(_w))
    {
        return _w;
    }

    for (i = 1; i < 16; ++i)
    {
        const unsigned long v = _w.limb[i] + carry;

        _w.limb[i] = v & 0xFFFFul;
        carry      = v >> 16;
    }

    _w.limb[0] = 0ul;
    _w.limb[1] = _w.limb[1] & 0xFF00ul;

    // up to the next power of 2: every limb is 0
    if (carry != 0ul)
    {
        _w.limb[15] = 0x8000ul;
        ++_w.exponent;
    }

    return _w;
}

// d_internal_math_big_to_pair_ldbl
//   _w's 232 bits (snug, above) as a pair times a power of 2 whose rounding is
// that number's own, to any precision that long double holds: the high part the
// sum rounded, and the low part's last bit set where anything lies below it. 0
// is 0.
D_MATH_FN_COLD struct dj_internal_math_big_pair_ldbl
d_internal_math_big_to_pair_ldbl(
    struct dj_internal_math_big_dbl _w
)
{
    const struct dj_internal_math_big_dbl w = d_internal_math_big_snug_dbl(_w);
    struct dj_internal_math_big_pair_ldbl result = { { 0.0L, 0.0L }, 0 };
    long double high   = 0.0L;
    long double low    = 0.0L;
    bool        sticky = false;
    int         k      = 0;

    if (d_internal_math_big_is_zero_dbl(w))
    {
        return result;
    }

    // its first bits, and as many again
    for (k = 0; k < LDBL_MANT_DIG; ++k)
    {
        high = (2.0L * high) +
               (long double)d_internal_math_big_bit_dbl(w, 255 - k);
        low  = (2.0L * low) +
               (long double)d_internal_math_big_bit_dbl(
                   w, (255 - LDBL_MANT_DIG) - k);
    }

    for (k = 0; k < (256 - (2 * LDBL_MANT_DIG)); ++k)
    {
        sticky = ( (sticky) ||
                   (d_internal_math_big_bit_dbl(w, k) != 0ul) );
    }

    // what lies below, in the last bit
    if ( (sticky) &&
         (d_internal_math_big_bit_dbl(
              w, 256 - (2 * LDBL_MANT_DIG)) == 0ul) )
    {
        low = low + 1.0L;
    }

    high = (high * LDBL_EPSILON);
    low  = ((low * LDBL_EPSILON) * LDBL_EPSILON) * 0.5L;

    if (w.negative)
    {
        high = -high;
        low  = -low;
    }

    result.value    = d_internal_math_two_sum_ldbl(high, low);
    result.exponent = w.exponent - 1;

    return result;
}

@BIG_TO_PAIR@// 1.2    The square root and the exponential
//------------------------------------------------------------------------------

// d_internal_math_big_dot_dbl
//   _a _b + _c _d.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_dot_dbl(
    struct dj_internal_math_big_dbl _a,
    struct dj_internal_math_big_dbl _b,
    struct dj_internal_math_big_dbl _c,
    struct dj_internal_math_big_dbl _d
)
{
    return d_internal_math_big_add_dbl(d_internal_math_big_mul_dbl(_a, _b),
                                       d_internal_math_big_mul_dbl(_c, _d));
}

// d_internal_math_big_one_dbl
//   1.
D_MATH_FN_KERNEL struct dj_internal_math_big_dbl
d_internal_math_big_one_dbl(void)
{
    const unsigned long one[1] = { 1ul };

    return d_internal_math_big_of_limbs_dbl(one, 1, 0, false);
}

// d_internal_math_big_lead_ldbl
//   _w's first 24 bits as a long double, exact in any, truncated, times 2^-*_e,
// *_e its binade: in [1, 2), or 0 for 0.
D_MATH_FN_COLD long double
d_internal_math_big_lead_ldbl(
    struct dj_internal_math_big_dbl _w,
    int*                            _e
)
{
    long double value = 0.0L;
    int         k     = 0;

    for (k = 0; k < 24; ++k)
    {
        value = (2.0L * value) +
                (long double)d_internal_math_big_bit_dbl(_w, 255 - k);
    }

    *_e   = _w.exponent - 1;
    value = value * 0.00000011920928955078125L;

    return _w.negative ? -value : value;
}

// d_internal_math_big_whole_ldbl
//   an integer within 1 of _v, the nearest where |_v| is below 2^(P - 2): _v
// itself where it can have no fraction bit.
D_MATH_FN_KERNEL long double
d_internal_math_big_whole_ldbl(
    long double _v
)
{
    const long double magic = 1.5L / LDBL_EPSILON;
    const long double a     = (_v < 0.0L) ? -_v : _v;
    const long double whole = (a < (1.0L / LDBL_EPSILON))
                                  ? ((a + magic) - magic)
                                  : a;

    return (_v < 0.0L) ? -whole : whole;
}

// d_internal_math_big_guess_dbl
//   _v, below 2^10 in magnitude, to the nearest multiple of 2^-30: the same
// whatever long double is, where _v is one of a few thousand values none of which
// lies midway to within its own error.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_guess_dbl(
    long double _v
)
{
    return d_internal_math_big_of_ldbl(
        d_internal_math_big_whole_ldbl(_v * 1073741824.0L) *
        0.000000000931322574615478515625L);
}

// d_internal_math_big_nearest_dbl
//   the integer nearest _w, |_w| below 2^20, a half away from 0.
D_MATH_FN_COLD int
d_internal_math_big_nearest_dbl(
    struct dj_internal_math_big_dbl _w
)
{
    struct dj_internal_math_big_dbl w = _w;
    int                             n = 0;
    int                             k = 0;

    w.negative = false;
    w          = d_internal_math_big_add_dbl(
        w, d_internal_math_big_of_ldbl(0.5L));

    for (k = 0; k < w.exponent; ++k)
    {
        n = (2 * n) + (int)d_internal_math_big_bit_dbl(w, 255 - k);
    }

    return _w.negative ? -n : n;
}

// d_internal_math_big_sqrt_dbl
//   the square root of _w, _w >= 0, within 2^-252 of itself, and exact where it
// has 232 bits or fewer: 1 / sqrt by four of Newton's steps, y (3 - w y^2) / 2,
// from that of _w's first eleven bits, then w y, one more step to the root
// itself, and its 232 bits where their square is _w.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_sqrt_dbl(
    struct dj_internal_math_big_dbl _w
)
{
    int         e    = 0;
    int         half = 0;
    int         i    = 0;
    long double m    = d_internal_math_big_lead_ldbl(_w, &e);

    if (d_internal_math_big_is_zero_dbl(_w))
    {
        return _w;
    }

    // w = m 4^half, m in [1, 4)
    half = (e - (((e % 2) + 2) % 2)) / 2;
    m    = (e == (2 * half)) ? m : (2.0L * m);
    // the middle of its 2^-10
    m    = ((long double)(int)(m * 1024.0L) + 0.5L) / 1024.0L;

    {
        const struct dj_internal_math_big_dbl w =
            d_internal_math_big_scale_dbl(_w, -2 * half);
        const struct dj_internal_math_big_dbl one =
            d_internal_math_big_one_dbl();
        struct dj_internal_math_big_dbl y =
            d_internal_math_big_guess_dbl(1.0L /
                                          d_internal_math_sqrt_pure_ldbl(m));
        struct dj_internal_math_big_dbl s = w;

        for (i = 0; i < 4; ++i)
        {
            // y + y (1 - w y^2) / 2
            const struct dj_internal_math_big_dbl rest =
                d_internal_math_big_sub_dbl(
                    one, d_internal_math_big_mul_dbl(
                             w, d_internal_math_big_mul_dbl(y, y)));

            y = d_internal_math_big_add_dbl(
                y, d_internal_math_big_scale_dbl(
                       d_internal_math_big_mul_dbl(y, rest), -1));
        }

        s = d_internal_math_big_mul_dbl(w, y);
        s = d_internal_math_big_add_dbl(
            s, d_internal_math_big_scale_dbl(
                   d_internal_math_big_mul_dbl(
                       y, d_internal_math_big_sub_dbl(
                              w, d_internal_math_big_mul_dbl(s, s))), -1));
        y = d_internal_math_big_snug_dbl(s);

        return d_internal_math_big_scale_dbl(
            d_internal_math_big_is_zero_dbl(d_internal_math_big_sub_dbl(
                w, d_internal_math_big_mul_dbl(y, y))) ? y : s, half);
    }
}

// d_internal_math_big_expm1_small_dbl
//   e^_r - 1, |_r| <= 1/2, within 2^-240 of itself: Taylor's sum of _r 2^-8, 21
// terms, then e^2a - 1 = (e^a - 1)(2 + e^a - 1) eight times.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_expm1_small_dbl(
    struct dj_internal_math_big_dbl _r
)
{
    const struct dj_internal_math_big_dbl one = d_internal_math_big_one_dbl();
    const struct dj_internal_math_big_dbl two =
        d_internal_math_big_scale_dbl(one, 1);
    const struct dj_internal_math_big_dbl r =
        d_internal_math_big_scale_dbl(_r, -8);
    struct dj_internal_math_big_dbl t = one;
    int n = 0;

    // 1 + r / 2 (1 + r / 3 (...)), and times r
    for (n = 21; n >= 2; --n)
    {
        t = d_internal_math_big_add_dbl(
            one, d_internal_math_big_div_small_dbl(
                     d_internal_math_big_mul_dbl(r, t), (unsigned long)n));
    }

    t = d_internal_math_big_mul_dbl(r, t);

    for (n = 0; n < 8; ++n)
    {
        t = d_internal_math_big_mul_dbl(t, d_internal_math_big_add_dbl(two, t));
    }

    return t;
}

// d_internal_math_big_ln2_dbl, d_internal_math_big_half_pi_dbl
//   ln 2 and pi/2, truncated to 256 bits.
D_MATH_FN_KERNEL struct dj_internal_math_big_dbl
d_internal_math_big_ln2_dbl(void)
{
    const struct dj_internal_math_big_dbl result =
        { { @LN2@ }, 0, false };

    return result;
}

D_MATH_FN_KERNEL struct dj_internal_math_big_dbl
d_internal_math_big_half_pi_dbl(void)
{
    const struct dj_internal_math_big_dbl result =
        { { @HALFPI@ }, 1, false };

    return result;
}

// d_internal_math_big_split_dbl
//   _x = k ln 2 + *_r, k the integer nearest _x / ln 2, returned, for |_x|
// below 2^20.
D_MATH_FN_COLD int
d_internal_math_big_split_dbl(
    struct dj_internal_math_big_dbl* _r,
    struct dj_internal_math_big_dbl  _x
)
{
    int               e = 0;
    const long double m = d_internal_math_big_lead_ldbl(_x, &e);
    // |x| below 2^-2 is its own rest
    const long double v = ( (e < -2) ||
                            (m == 0.0L) )
                              ? 0.0L
                              : ((m * d_internal_math_pow2_ldbl(e)) *
                                 1.442695040888963407359924681001892137L);
    const int         k = (v < 0.0L) ? -(int)(0.5L - v) : (int)(v + 0.5L);

    *_r = (k == 0) ? _x
                   : d_internal_math_big_sub_dbl(
                         _x, d_internal_math_big_mul_dbl(
                                 d_internal_math_big_ln2_dbl(),
                                 d_internal_math_big_of_ldbl((long double)k)));

    return k;
}

// d_internal_math_big_exp_dbl
//   e^_x, |_x| below 2^20, within 2^-235 of itself.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_exp_dbl(
    struct dj_internal_math_big_dbl _x
)
{
    struct dj_internal_math_big_dbl r = _x;
    const int k = d_internal_math_big_split_dbl(&r, _x);

    return d_internal_math_big_scale_dbl(
        d_internal_math_big_add_dbl(d_internal_math_big_one_dbl(),
                                    d_internal_math_big_expm1_small_dbl(r)),
        k);
}

// d_internal_math_big_exp_far_dbl
//   e^_x, or past 65536 either way e^65536 or e^-65536: 2^94548, past every
// family's range times the least sine of an angle and the least part of a
// direction that its values have, some 2^-66000 for a long double's.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_exp_far_dbl(
    struct dj_internal_math_big_dbl _x
)
{
    return d_internal_math_big_exp_dbl(
        (_x.exponent > 16)
            ? d_internal_math_big_of_ldbl(_x.negative ? -65536.0L : 65536.0L)
            : _x);
}

// d_internal_math_big_expm1_dbl
//   e^_x - 1, |_x| below 2^20, within 2^-235 of itself.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_expm1_dbl(
    struct dj_internal_math_big_dbl _x
)
{
    const struct dj_internal_math_big_dbl one = d_internal_math_big_one_dbl();
    struct dj_internal_math_big_dbl r = _x;
    const int k = d_internal_math_big_split_dbl(&r, _x);
    const struct dj_internal_math_big_dbl t =
        d_internal_math_big_expm1_small_dbl(r);

    // (1 + t) 2^k - 1
    return (k == 0) ? t
                    : d_internal_math_big_sub_dbl(
                          d_internal_math_big_scale_dbl(
                              d_internal_math_big_add_dbl(one, t), k), one);
}

// 1.3    The sine and the cosine
//------------------------------------------------------------------------------

// dj_internal_math_big_two_dbl
//   struct: two big numbers: a sine and a cosine, or the parts of a complex
// number.
struct dj_internal_math_big_two_dbl
{
    struct dj_internal_math_big_dbl part[2];
};

// d_internal_math_big_two_over_pi_limb_dbl
//   the 16 bits of 2/pi from its bit 16 _j + 1 on, 0 for a negative _j: of the
// digits of 24 bits that long double's reduction reads.
D_MATH_FN_COLD unsigned long
d_internal_math_big_two_over_pi_limb_dbl(
    int _j
)
{
    const int           i = (_j < 0) ? -2 : ((2 * _j) / 3);
    const int           o = (2 * _j) - (3 * i);
    const unsigned long a =
        (unsigned long)d_internal_math_two_over_pi_digit_ldbl(i);
    const unsigned long b =
        (unsigned long)d_internal_math_two_over_pi_digit_ldbl(i + 1);

    if (_j < 0)
    {
        return 0ul;
    }

    // bytes o and o + 1 of the two digits'
    return (o == 0) ? (a >> 8)
                    : ((o == 1) ? (a & 0xFFFFul)
                                : (((a & 0xFFul) << 8) | (b >> 16)));
}

// d_internal_math_big_turn_dbl
//   the least t with |_x| < 2^(16 t).
D_MATH_FN_COLD int
d_internal_math_big_turn_dbl(
    struct dj_internal_math_big_dbl _x
)
{
    const int shift = ((_x.exponent % 16) + 16) % 16;

    return ((_x.exponent - shift) / 16) + ((shift != 0) ? 1 : 0);
}

// d_internal_math_big_reduce_dbl
//   _x _c = n pi/2 + *_r, |*_r| <= pi/4, n mod 4 returned, by Payne and Hanek's
// method: _x's 256 bits times _turns, 40 limbs of c / (pi/2) from its limb t -
// 18 on, t _x's d_internal_math_big_turn_dbl and limb j its bits 16 j + 1 to 16
// j + 16, from where a product is no multiple of 4 to 352 bits past the point.
D_MATH_FN_COLD int
d_internal_math_big_reduce_dbl(
    struct dj_internal_math_big_dbl* _r,
    struct dj_internal_math_big_dbl  _x,
    const unsigned long*             _turns
)
{
    // the columns 2^0, 2^-16 ... 2^-352, column c of weight 2^(-16 c)
    unsigned long column[24]   = { 0 };
    // the fraction, its limbs the lowest first
    unsigned long fraction[23] = { 0 };
    // |_x| 2^(-16 t) = the sum of the limbs of _x shifted down, limb i of
    // weight 2^(16 (i - 17))
    const int     down     = (16 * d_internal_math_big_turn_dbl(_x)) -
                             _x.exponent;
    bool          negative = _x.negative;
    int           quadrant = 0;
    int           i        = 0;
    int           c        = 0;

    // limb i times limb j weighs 2^(16 (i - 18 + t - j)): in column c where j =
    // c + i - 18 + t. A product's high half goes a column up
    for (i = 0; i < 17; ++i)
    {
        const unsigned long low  =
            d_internal_math_big_limb_dbl(_x.limb, 16, i - 1);
        const unsigned long here = d_internal_math_big_limb_dbl(_x.limb, 16, i);
        // _x's bits from 16 (i - 1) + down on, sixteen of them
        const unsigned long v = ((low >> down) | (here << (16 - down))) &
                                0xFFFFul;

        for (c = 0; c < 24; ++c)
        {
            const unsigned long p = v * _turns[c + i];

            column[c] += p & 0xFFFFul;

            if (c > 0)
            {
                column[c - 1] += p >> 16;
            }
        }
    }

    for (c = 23; c > 0; --c)
    {
        column[c - 1] += column[c] >> 16;
        column[c]      = column[c] & 0xFFFFul;
    }

    quadrant = (int)(column[0] & 3ul);

    // past a half: the next turn, less the rest
    if ((column[1] & 0x8000ul) != 0ul)
    {
        unsigned long carry = 1ul;

        for (c = 23; c > 0; --c)
        {
            const unsigned long v = (0xFFFFul - column[c]) + carry;

            column[c] = v & 0xFFFFul;
            carry     = v >> 16;
        }

        quadrant = (quadrant + 1) % 4;
        negative = (!negative);
    }

    for (c = 1; c < 24; ++c)
    {
        fraction[23 - c] = column[c];
    }

    *_r = d_internal_math_big_mul_dbl(
        d_internal_math_big_of_limbs_dbl(fraction, 23, -368, negative),
        d_internal_math_big_half_pi_dbl());

    // -x is -n quarters less the rest
    return _x.negative ? ((4 - quadrant) % 4) : quadrant;
}

// d_internal_math_big_quadrant_dbl
//   the sine and the cosine, in that order, of _quadrant pi/2 + _r, |_r| at
// most 1: Taylor's sums, 28 terms, then the quadrant.
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_math_big_quadrant_dbl(
    struct dj_internal_math_big_dbl _r,
    int                             _quadrant
)
{
    const struct dj_internal_math_big_dbl one = d_internal_math_big_one_dbl();
    const struct dj_internal_math_big_dbl minus =
        d_internal_math_big_neg_dbl(d_internal_math_big_mul_dbl(_r, _r));
    struct dj_internal_math_big_dbl s = one;
    struct dj_internal_math_big_dbl c = one;
    struct dj_internal_math_big_two_dbl result = { { one, one } };
    int k = 0;

    for (k = 28; k >= 1; --k)
    {
        s = d_internal_math_big_add_dbl(
            one, d_internal_math_big_div_small_dbl(
                     d_internal_math_big_mul_dbl(minus, s),
                     (unsigned long)((2 * k) * ((2 * k) + 1))));
        c = d_internal_math_big_add_dbl(
            one, d_internal_math_big_div_small_dbl(
                     d_internal_math_big_mul_dbl(minus, c),
                     (unsigned long)(((2 * k) - 1) * (2 * k))));
    }

    s = d_internal_math_big_mul_dbl(_r, s);

    // the quadrants: sin, cos, -sin, -cos, and the cosine a quarter on
    result.part[0] = ((_quadrant % 2) == 0) ? s : c;
    result.part[1] = ((_quadrant % 2) == 0) ? c : s;

    if (_quadrant >= 2)
    {
        result.part[0] = d_internal_math_big_neg_dbl(result.part[0]);
    }

    if ( (_quadrant == 1) ||
         (_quadrant == 2) )
    {
        result.part[1] = d_internal_math_big_neg_dbl(result.part[1]);
    }

    return result;
}

// d_internal_math_big_sin_cos_dbl
//   the sine and the cosine of _x, in that order, each within 2^-235 of itself
// where _x is exact.
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_math_big_sin_cos_dbl(
    struct dj_internal_math_big_dbl _x
)
{
    struct dj_internal_math_big_dbl r = _x;
    unsigned long turns[40] = { 0 };
    int           t         = 0;
    int           quadrant  = 0;
    int           i         = 0;

    // below 1/2 as it is
    if (_x.exponent >= 0)
    {
        t = d_internal_math_big_turn_dbl(_x);

        for (i = 0; i < 40; ++i)
        {
            turns[i] = d_internal_math_big_two_over_pi_limb_dbl((t - 18) + i);
        }

        quadrant = d_internal_math_big_reduce_dbl(&r, _x, turns);
    }

    return d_internal_math_big_quadrant_dbl(r, quadrant);
}

// 1.4    The angle and the logarithm
//------------------------------------------------------------------------------

// d_internal_math_big_odd_series_dbl
//   _t less _t^3 / 3 and on, atan _t, or where _all with every sign +, atanh _t:
// twelve terms, for |_t| below 2^-11.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_odd_series_dbl(
    struct dj_internal_math_big_dbl _t,
    bool                            _all
)
{
    const struct dj_internal_math_big_dbl one = d_internal_math_big_one_dbl();
    const struct dj_internal_math_big_dbl square =
        d_internal_math_big_mul_dbl(_t, _t);
    const struct dj_internal_math_big_dbl step =
        _all ? square : d_internal_math_big_neg_dbl(square);
    struct dj_internal_math_big_dbl sum =
        d_internal_math_big_div_small_dbl(one, 23ul);
    int k = 0;

    for (k = 21; k >= 1; k -= 2)
    {
        sum = d_internal_math_big_add_dbl(
            (k == 1) ? one
                     : d_internal_math_big_div_small_dbl(one, (unsigned long)k),
            d_internal_math_big_mul_dbl(step, sum));
    }

    return d_internal_math_big_mul_dbl(_t, sum);
}

// d_internal_math_big_ratio_atan_dbl
//   atan(_n / _d), 0 <= _n <= _d and _d not 0, within 2^-235 of itself: the
// quotient's own series where it is below 2^-11, and otherwise the angle a of the
// middle of the quotient's 2^-12, one of 4096, and the rest, atan((n cos a - d sin
// a) / (d cos a + n sin a)).
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_ratio_atan_dbl(
    struct dj_internal_math_big_dbl _n,
    struct dj_internal_math_big_dbl _d
)
{
    int               en = 0;
    int               ed = 0;
    const long double n  = d_internal_math_big_lead_ldbl(_n, &en);
    const long double d  = d_internal_math_big_lead_ldbl(_d, &ed);
    // the first bits' quotient, no nearer an integer than 2^-24 unless it is one
    const long double u  = ((en - ed) < -64)
        ? 0.0L
        : ((n / d) * d_internal_math_pow2_ldbl((en - ed) + 12));

    if ( (d_internal_math_big_is_zero_dbl(_n)) ||
         (u < 2.0L) )
    {
        return d_internal_math_big_odd_series_dbl(
            d_internal_math_big_div_dbl(_n, _d), false);
    }

    {
        const int i = (u < 4095.0L) ? (int)u : 4095;
        const struct dj_internal_math_big_dbl a = d_internal_math_big_guess_dbl(
            d_internal_math_atan_reduced_ldbl(
                ((long double)i + 0.5L) / 4096.0L, 0.0L, 0, false).high);
        const struct dj_internal_math_big_two_dbl w =
            d_internal_math_big_sin_cos_dbl(a);

        return d_internal_math_big_add_dbl(
            a, d_internal_math_big_odd_series_dbl(
                   d_internal_math_big_div_dbl(
                       d_internal_math_big_sub_dbl(
                           d_internal_math_big_mul_dbl(_n, w.part[1]),
                           d_internal_math_big_mul_dbl(_d, w.part[0])),
                       d_internal_math_big_add_dbl(
                           d_internal_math_big_mul_dbl(_d, w.part[1]),
                           d_internal_math_big_mul_dbl(_n, w.part[0]))),
                   false));
    }
}

// d_internal_math_big_beside_dbl
//   _w, or 2^-230 of itself nearer 0 where _side is below 0 and farther from it
// where it is above: a value's first term where what follows is too little for
// 256 bits, so that a midpoint there is not taken for the value.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_beside_dbl(
    struct dj_internal_math_big_dbl _w,
    int                             _side
)
{
    const struct dj_internal_math_big_dbl tail =
        d_internal_math_big_scale_dbl(_w, -230);

    return (_side < 0) ? d_internal_math_big_sub_dbl(_w, tail)
                       : ((_side > 0) ? d_internal_math_big_add_dbl(_w, tail)
                                      : _w);
}

// d_internal_math_big_below_dbl
//   _w, or where _tiny a little nearer 0 (beside, above), as a sine and an
// arc-tangent of an argument below 2^-100 lie from it.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_below_dbl(
    struct dj_internal_math_big_dbl _w,
    bool                            _tiny
)
{
    return d_internal_math_big_beside_dbl(_w, _tiny ? -1 : 0);
}

// d_internal_math_big_side_dbl
//   the side of _w that _tail lies on, for the one above: 1 where they have one
// sign, -1 where not, and 0 where either is 0.
D_MATH_FN_COLD int
d_internal_math_big_side_dbl(
    struct dj_internal_math_big_dbl _w,
    struct dj_internal_math_big_dbl _tail
)
{
    return ( (d_internal_math_big_is_zero_dbl(_w)) ||
             (d_internal_math_big_is_zero_dbl(_tail)) )
               ? 0
               : ((_w.negative == _tail.negative) ? 1 : -1);
}

// d_internal_math_big_atan2_dbl
//   atan2(_y, _x), not both 0, within 2^-235 of itself; a zero is +0.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_atan2_dbl(
    struct dj_internal_math_big_dbl _y,
    struct dj_internal_math_big_dbl _x
)
{
    const bool below = _y.negative;
    const bool left  = _x.negative;
    const struct dj_internal_math_big_dbl y =
        below ? d_internal_math_big_neg_dbl(_y) : _y;
    const struct dj_internal_math_big_dbl x =
        left ? d_internal_math_big_neg_dbl(_x) : _x;
    const struct dj_internal_math_big_dbl quarter =
        d_internal_math_big_half_pi_dbl();
    struct dj_internal_math_big_dbl a = quarter;

    // the angle from the nearer axis
    if (d_internal_math_big_less_dbl(x, y))
    {
        const struct dj_internal_math_big_dbl t =
            d_internal_math_big_ratio_atan_dbl(x, y);

        a = left ? d_internal_math_big_add_dbl(quarter, t)
                 : d_internal_math_big_sub_dbl(quarter, t);
    }
    else
    {
        a = d_internal_math_big_ratio_atan_dbl(y, x);

        if (left)
        {
            a = d_internal_math_big_sub_dbl(
                d_internal_math_big_scale_dbl(quarter, 1), a);
        }
    }

    return below ? d_internal_math_big_neg_dbl(a) : a;
}

// d_internal_math_big_log1p_small_dbl
//   log(1 + _t), 1 + _t from 1/2 to 2, within 2^-235 of itself: twice atanh of
// d / (2 + d), d = _t where |_t| is below 2^-11, and otherwise d = (1 + t) e^-l -
// 1, with l the logarithm at the middle of _t's 2^-12, one of 6144.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_log1p_small_dbl(
    struct dj_internal_math_big_dbl _t
)
{
    const struct dj_internal_math_big_dbl two =
        d_internal_math_big_scale_dbl(d_internal_math_big_one_dbl(), 1);
    int               e = 0;
    const long double m = d_internal_math_big_lead_ldbl(_t, &e);
    struct dj_internal_math_big_dbl l = _t;
    struct dj_internal_math_big_dbl d = _t;

    if (d_internal_math_big_is_zero_dbl(_t))
    {
        return _t;
    }

    if (e < -11)
    {
        l = d_internal_math_big_sub_dbl(_t, _t);
    }
    else
    {
        // t to its 2^-12, toward 0, and half of that on
        const long double t   = m * d_internal_math_pow2_ldbl(e);
        const long double c   = ((long double)(int)(t * 4096.0L) +
                                 ((t < 0.0L) ? -0.5L : 0.5L)) / 4096.0L;
        // 2 atanh(s), s = c / (2 + c), by its series
        const long double s   = c / (2.0L + c);
        const long double s2  = s * s;
        long double       sum = 0.0L;
        int               k   = 0;

        for (k = 41; k >= 1; k -= 2)
        {
            sum = (sum * s2) + (1.0L / (long double)k);
        }

        l = d_internal_math_big_guess_dbl(2.0L * (s * sum));

        {
            // e^-l - 1 = q, and d = t + q + t q
            const struct dj_internal_math_big_dbl q =
                d_internal_math_big_expm1_dbl(d_internal_math_big_neg_dbl(l));

            d = d_internal_math_big_add_dbl(
                d_internal_math_big_add_dbl(_t, q),
                d_internal_math_big_mul_dbl(_t, q));
        }
    }

    return d_internal_math_big_add_dbl(
        l, d_internal_math_big_scale_dbl(
               d_internal_math_big_odd_series_dbl(
                   d_internal_math_big_div_dbl(
                       d, d_internal_math_big_add_dbl(two, d)), true), 1));
}

// d_internal_math_big_log_dbl
//   log _x, _x > 0, within 2^-235 of itself but where _x lies beside 1, as near
// as _x's own error is then: _x = m 2^k, m from 1/sqrt(2) to sqrt(2).
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_log_dbl(
    struct dj_internal_math_big_dbl _x
)
{
    int               e = 0;
    const long double v = d_internal_math_big_lead_ldbl(_x, &e);
    const int         k = (v > 1.4142135623730950488L) ? (e + 1) : e;
    const struct dj_internal_math_big_dbl l =
        d_internal_math_big_log1p_small_dbl(
            d_internal_math_big_sub_dbl(d_internal_math_big_scale_dbl(_x, -k),
                                        d_internal_math_big_one_dbl()));

    return (k == 0) ? l
                    : d_internal_math_big_add_dbl(
                          l, d_internal_math_big_mul_dbl(
                                 d_internal_math_big_ln2_dbl(),
                                 d_internal_math_big_of_ldbl((long double)k)));
}

// d_internal_math_big_log1p_dbl
//   log(1 + _t), _t > -1, within 2^-235 of itself.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_log1p_dbl(
    struct dj_internal_math_big_dbl _t
)
{
    // |t| below 1/2
    return (_t.exponent < 0)
               ? d_internal_math_big_log1p_small_dbl(_t)
               : d_internal_math_big_log_dbl(
                     d_internal_math_big_add_dbl(d_internal_math_big_one_dbl(),
                                                 _t));
}

// 1.5    The hyperbolic functions, and the one that is asked for
//------------------------------------------------------------------------------

// d_internal_math_big_sinh_cosh_dbl
//   the hyperbolic sine and cosine of _x, in that order: of e = e^|x| - 1, (e +
// e / (1 + e)) / 2 and 1 + e^2 / (2 (1 + e)), whose terms have one sign.
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_math_big_sinh_cosh_dbl(
    struct dj_internal_math_big_dbl _x
)
{
    const struct dj_internal_math_big_dbl one = d_internal_math_big_one_dbl();
    const bool negative = _x.negative;
    const struct dj_internal_math_big_dbl e = d_internal_math_big_expm1_dbl(
        negative ? d_internal_math_big_neg_dbl(_x) : _x);
    const struct dj_internal_math_big_dbl q = d_internal_math_big_div_dbl(
        e, d_internal_math_big_add_dbl(one, e));
    const struct dj_internal_math_big_dbl s = d_internal_math_big_scale_dbl(
        d_internal_math_big_add_dbl(e, q), -1);
    struct dj_internal_math_big_two_dbl result = { { s, s } };

    result.part[0] = negative ? d_internal_math_big_neg_dbl(s) : s;
    result.part[1] = d_internal_math_big_add_dbl(
        one, d_internal_math_big_scale_dbl(d_internal_math_big_mul_dbl(e, q),
                                           -1));

    return result;
}

// d_internal_math_big_asinh_dbl
//   asinh _x: log(1 + x + x^2 / (1 + sqrt(1 + x^2))), x >= 0, and odd.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_asinh_dbl(
    struct dj_internal_math_big_dbl _x
)
{
    const struct dj_internal_math_big_dbl one = d_internal_math_big_one_dbl();
    const bool negative = _x.negative;
    const struct dj_internal_math_big_dbl x =
        negative ? d_internal_math_big_neg_dbl(_x) : _x;
    const struct dj_internal_math_big_dbl square =
        d_internal_math_big_mul_dbl(x, x);
    const struct dj_internal_math_big_dbl l = d_internal_math_big_log1p_dbl(
        d_internal_math_big_add_dbl(
            x, d_internal_math_big_div_dbl(
                   square,
                   d_internal_math_big_add_dbl(
                       one, d_internal_math_big_sqrt_dbl(
                                d_internal_math_big_add_dbl(one, square))))));

    return negative ? d_internal_math_big_neg_dbl(l) : l;
}

// d_internal_math_big_atanh_dbl
//   atanh _x: log(1 + 2x / (1 - x)) / 2, x >= 0, and odd.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_atanh_dbl(
    struct dj_internal_math_big_dbl _x
)
{
    const bool negative = _x.negative;
    const struct dj_internal_math_big_dbl x =
        negative ? d_internal_math_big_neg_dbl(_x) : _x;
    const struct dj_internal_math_big_dbl l = d_internal_math_big_scale_dbl(
        d_internal_math_big_log1p_dbl(d_internal_math_big_div_dbl(
            d_internal_math_big_scale_dbl(x, 1),
            d_internal_math_big_sub_dbl(d_internal_math_big_one_dbl(), x))),
        -1);

    return negative ? d_internal_math_big_neg_dbl(l) : l;
}

// d_internal_math_big_cathetus_dbl
//   sqrt((1 - _x)(1 + _x)), |_x| at most 1; or sqrt((_x - 1)(_x + 1)), |_x| 1 or
// more, where _hyperbolic.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_cathetus_dbl(
    struct dj_internal_math_big_dbl _x,
    bool                            _hyperbolic
)
{
    const struct dj_internal_math_big_dbl one = d_internal_math_big_one_dbl();
    const struct dj_internal_math_big_dbl less = d_internal_math_big_sub_dbl(
        one, _x);

    return d_internal_math_big_sqrt_dbl(d_internal_math_big_mul_dbl(
        _hyperbolic ? d_internal_math_big_neg_dbl(less) : less,
        d_internal_math_big_add_dbl(one, _x)));
}

// dj_internal_math_big_function
//   enum: the function that d_internal_math_big_value_ldbl is asked for.
enum dj_internal_math_big_function
{
    D_INTERNAL_MATH_BIG_EXP,
    D_INTERNAL_MATH_BIG_EXP2,
    D_INTERNAL_MATH_BIG_EXPM1,
    D_INTERNAL_MATH_BIG_LOG,
    D_INTERNAL_MATH_BIG_LOG2,
    D_INTERNAL_MATH_BIG_LOG10,
    D_INTERNAL_MATH_BIG_LOG1P,
    D_INTERNAL_MATH_BIG_POW,
    D_INTERNAL_MATH_BIG_SIN,
    D_INTERNAL_MATH_BIG_COS,
    D_INTERNAL_MATH_BIG_TAN,
    D_INTERNAL_MATH_BIG_ASIN,
    D_INTERNAL_MATH_BIG_ACOS,
    D_INTERNAL_MATH_BIG_ATAN,
    D_INTERNAL_MATH_BIG_ATAN2,
    D_INTERNAL_MATH_BIG_SINH,
    D_INTERNAL_MATH_BIG_COSH,
    D_INTERNAL_MATH_BIG_TANH,
    D_INTERNAL_MATH_BIG_ASINH,
    D_INTERNAL_MATH_BIG_ACOSH,
    D_INTERNAL_MATH_BIG_ATANH
};

// d_internal_math_big_value_ldbl
//   the function _which of _x, or of _x and _y in its own order, both finite and
// within its domain, its value finite and not 0; pow's _x > 0.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_value_ldbl(
    enum dj_internal_math_big_function _which,
    long double                        _x,
    long double                        _y
)
{
    const struct dj_internal_math_big_dbl one = d_internal_math_big_one_dbl();
    const struct dj_internal_math_big_dbl x = d_internal_math_big_of_ldbl(_x);
    const struct dj_internal_math_big_dbl y = d_internal_math_big_of_ldbl(_y);
    struct dj_internal_math_big_two_dbl two = { { one, one } };

    switch (_which)
    {
        case D_INTERNAL_MATH_BIG_EXP:
            return d_internal_math_big_exp_dbl(x);

        case D_INTERNAL_MATH_BIG_EXP2:
            return d_internal_math_big_exp_dbl(
                d_internal_math_big_mul_dbl(x, d_internal_math_big_ln2_dbl()));

        case D_INTERNAL_MATH_BIG_EXPM1:
            return d_internal_math_big_expm1_dbl(x);

        case D_INTERNAL_MATH_BIG_LOG:
            return d_internal_math_big_log_dbl(x);

        case D_INTERNAL_MATH_BIG_LOG2:
            return d_internal_math_big_div_dbl(d_internal_math_big_log_dbl(x),
                                               d_internal_math_big_ln2_dbl());

        case D_INTERNAL_MATH_BIG_LOG10:
            return d_internal_math_big_div_dbl(
                d_internal_math_big_log_dbl(x),
                d_internal_math_big_log_dbl(
                    d_internal_math_big_of_ldbl(10.0L)));

        case D_INTERNAL_MATH_BIG_LOG1P:
            return d_internal_math_big_log1p_dbl(x);

        case D_INTERNAL_MATH_BIG_POW:
            return d_internal_math_big_exp_dbl(d_internal_math_big_mul_dbl(
                y, d_internal_math_big_log_dbl(x)));

        case D_INTERNAL_MATH_BIG_SIN:
            return d_internal_math_big_sin_cos_dbl(x).part[0];

        case D_INTERNAL_MATH_BIG_COS:
            return d_internal_math_big_sin_cos_dbl(x).part[1];

        case D_INTERNAL_MATH_BIG_ASIN:
            return d_internal_math_big_atan2_dbl(
                x, d_internal_math_big_cathetus_dbl(x, false));

        case D_INTERNAL_MATH_BIG_ACOS:
            return d_internal_math_big_atan2_dbl(
                d_internal_math_big_cathetus_dbl(x, false), x);

        case D_INTERNAL_MATH_BIG_ATAN:
            return d_internal_math_big_atan2_dbl(x, one);

        case D_INTERNAL_MATH_BIG_ATAN2:
        {
            const struct dj_internal_math_big_dbl a =
                d_internal_math_big_atan2_dbl(x, y);

            // a tiny one below y / x, which may lie on a midpoint
            return d_internal_math_big_below_dbl(a, (a.exponent < -100));
        }

        case D_INTERNAL_MATH_BIG_SINH:
            return d_internal_math_big_sinh_cosh_dbl(x).part[0];

        case D_INTERNAL_MATH_BIG_COSH:
            return d_internal_math_big_sinh_cosh_dbl(x).part[1];

        case D_INTERNAL_MATH_BIG_ASINH:
            return d_internal_math_big_asinh_dbl(x);

        case D_INTERNAL_MATH_BIG_ACOSH:
            // log(1 + ((x - 1) + sqrt((x - 1)(x + 1))))
            return d_internal_math_big_log1p_dbl(d_internal_math_big_add_dbl(
                d_internal_math_big_sub_dbl(x, one),
                d_internal_math_big_cathetus_dbl(x, true)));

        case D_INTERNAL_MATH_BIG_ATANH:
            return d_internal_math_big_atanh_dbl(x);

        default:
            break;
    }

    // the tangents, a sine over its cosine
    two = (_which == D_INTERNAL_MATH_BIG_TAN)
              ? d_internal_math_big_sin_cos_dbl(x)
              : d_internal_math_big_sinh_cosh_dbl(x);

    return d_internal_math_big_div_dbl(two.part[0], two.part[1]);
}

// 1.6    Exact sums, and what is left at a midpoint
//------------------------------------------------------------------------------
// A quotient, a root or a sum of products may lie exactly midway between two
// neighbours, or as near it as its smallest term, and then no number of bits
// tells which is the nearer. The terms themselves do: each a product, exact
// here, and what they come to less the midpoint's has a sign that is exact too.

// dj_internal_math_big_terms_dbl
//   struct: the terms of a sum, 24 at most, each of no more than 240 bits.
struct dj_internal_math_big_terms_dbl
{
    struct dj_internal_math_big_dbl term[24];
    int                             count;
};

// d_internal_math_big_no_terms_dbl
//   a sum of no terms.
D_MATH_FN_KERNEL struct dj_internal_math_big_terms_dbl
d_internal_math_big_no_terms_dbl(void)
{
    const struct dj_internal_math_big_terms_dbl result =
        { { { { 0 }, 0, false } }, 0 };

    return result;
}

// d_internal_math_big_put_dbl
//   _t, one more term of *_sum.
D_MATH_FN_KERNEL void
d_internal_math_big_put_dbl(
    struct dj_internal_math_big_terms_dbl* _sum,
    struct dj_internal_math_big_dbl        _t
)
{
    _sum->term[_sum->count] = _t;
    _sum->count             = _sum->count + 1;

    return;
}

// d_internal_math_big_first_dbl
//   _w's first 112 bits.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_first_dbl(
    struct dj_internal_math_big_dbl _w
)
{
    struct dj_internal_math_big_dbl result = _w;
    int                             i      = 0;

    for (i = 0; i < 9; ++i)
    {
        result.limb[i] = 0;
    }

    return result;
}

// d_internal_math_big_put_product_dbl
//   _wide _factor, exactly, as two terms of *_sum: _wide's first 112 bits and
// its rest, which must have 116 at most, times _factor, of 114 at most - a long
// double's product or square by a midpoint, whatever long double is.
D_MATH_FN_COLD void
d_internal_math_big_put_product_dbl(
    struct dj_internal_math_big_terms_dbl* _sum,
    struct dj_internal_math_big_dbl        _wide,
    struct dj_internal_math_big_dbl        _factor
)
{
    const struct dj_internal_math_big_dbl first =
        d_internal_math_big_first_dbl(_wide);

    d_internal_math_big_put_dbl(_sum,
                                d_internal_math_big_mul_dbl(first, _factor));
    d_internal_math_big_put_dbl(
        _sum, d_internal_math_big_mul_dbl(
                  d_internal_math_big_sub_dbl(_wide, first), _factor));

    return;
}

// d_internal_math_big_put_square_dbl
//   _y^2, or -_y^2 where _minus, exactly, as three terms of *_sum, _y of 228 bits
// at most: its first 112's square, twice their product by the rest, and the
// rest's.
D_MATH_FN_COLD void
d_internal_math_big_put_square_dbl(
    struct dj_internal_math_big_terms_dbl* _sum,
    struct dj_internal_math_big_dbl        _y,
    bool                                   _minus
)
{
    const struct dj_internal_math_big_dbl first =
        d_internal_math_big_first_dbl(_y);
    const struct dj_internal_math_big_dbl rest =
        d_internal_math_big_sub_dbl(_y, first);
    const struct dj_internal_math_big_dbl a =
        _minus ? d_internal_math_big_neg_dbl(first) : first;
    const struct dj_internal_math_big_dbl b =
        _minus ? d_internal_math_big_neg_dbl(rest) : rest;

    d_internal_math_big_put_dbl(_sum, d_internal_math_big_mul_dbl(a, first));
    d_internal_math_big_put_dbl(
        _sum, d_internal_math_big_scale_dbl(
                  d_internal_math_big_mul_dbl(a, rest), 1));
    d_internal_math_big_put_dbl(_sum, d_internal_math_big_mul_dbl(b, rest));

    return;
}

// d_internal_math_big_total_dbl
//   what the terms of _sum come to: its sign exact, 0 for an exact 0, and its
// value within 2^-240 of itself. The largest and any within 2^5 of it are added
// first, exactly, for as long as there is one, so that whatever cancels is gone
// before the rest, too small by then to take the sign away, is added.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_total_dbl(
    struct dj_internal_math_big_terms_dbl _sum
)
{
    const struct dj_internal_math_big_dbl zero = { { 0 }, 0, false };
    int                                   most = 0;
    int                                   like = 0;
    int                                   i    = 0;

    while (like >= 0)
    {
        most = 0;
        like = -1;

        for (i = 1; i < _sum.count; ++i)
        {
            if (d_internal_math_big_less_dbl(_sum.term[most], _sum.term[i]))
            {
                most = i;
            }
        }

        for (i = 0; i < _sum.count; ++i)
        {
            if ( (i != most)                                         &&
                 (!d_internal_math_big_is_zero_dbl(_sum.term[i]))    &&
                 (_sum.term[i].exponent >=
                      (_sum.term[most].exponent - 5)) )
            {
                like = i;
            }
        }

        if (like >= 0)
        {
            _sum.term[most] = d_internal_math_big_add_dbl(_sum.term[most],
                                                          _sum.term[like]);
            _sum.term[like] = zero;
        }
    }

    for (i = 0; i < _sum.count; ++i)
    {
        if (i != most)
        {
            _sum.term[most] = d_internal_math_big_add_dbl(_sum.term[most],
                                                          _sum.term[i]);
        }
    }

    return _sum.term[most];
}

// d_internal_math_big_sign_dbl
//   the sign of what the terms of _sum come to, as -1, 0 or 1, exact.
D_MATH_FN_COLD int
d_internal_math_big_sign_dbl(
    struct dj_internal_math_big_terms_dbl _sum
)
{
    const struct dj_internal_math_big_dbl total =
        d_internal_math_big_total_dbl(_sum);

    return d_internal_math_big_is_zero_dbl(total) ? 0
                                                  : (total.negative ? -1 : 1);
}

// d_internal_math_big_over_dbl
//   what the terms of _u come to over the sum of the squares of the _count
// numbers at _y, 4 at most and not all 0; over nothing where _count is 0.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_big_over_dbl(
    struct dj_internal_math_big_terms_dbl  _u,
    const struct dj_internal_math_big_dbl* _y,
    int                                    _count
)
{
    const struct dj_internal_math_big_dbl u = d_internal_math_big_total_dbl(_u);
    struct dj_internal_math_big_dbl n = { { 0 }, 0, false };
    int                             i = 0;

    for (i = 0; i < _count; ++i)
    {
        n = d_internal_math_big_add_dbl(
            n, d_internal_math_big_mul_dbl(_y[i], _y[i]));
    }

    return ( (_count == 0) ||
             (d_internal_math_big_is_zero_dbl(u)) )
               ? u : d_internal_math_big_div_dbl(u, n);
}

// d_internal_math_big_left_dbl
//   the sign of that quotient less _m, a midpoint, as -1, 0 or 1, exact: of _u's
// terms less _m times each square, 16 of _u's at most.
D_MATH_FN_COLD int
d_internal_math_big_left_dbl(
    struct dj_internal_math_big_terms_dbl  _u,
    const struct dj_internal_math_big_dbl* _y,
    int                                    _count,
    struct dj_internal_math_big_dbl        _m
)
{
    const struct dj_internal_math_big_dbl minus =
        d_internal_math_big_neg_dbl(_m);
    int i = 0;

    if (_count == 0)
    {
        d_internal_math_big_put_dbl(&_u, minus);
    }

    for (i = 0; i < _count; ++i)
    {
        d_internal_math_big_put_product_dbl(
            &_u, d_internal_math_big_mul_dbl(_y[i], _y[i]), minus);
    }

    return d_internal_math_big_sign_dbl(_u);
}
"""

BIG_FUNCTIONS_LAST = r"""

//==============================================================================
// 2.  THE LAST PHASE
//==============================================================================
// Each real function computes its value once in the working type (math_common.h,
// section 4.3) or, long double's, in long double, as a pair good to some
// 2^-(P + 26) of itself, P that type's precision, and rounds it to its family.
// Where such a pair lies as near the middle between two neighbours it
// cannot tell which of them is the nearer, and the function is worked out again
// here, in 256 bits, and rounded from those: so the value is the exact one
// correctly rounded, on every platform (S816). D_CFG_MATH_LAST_PHASE
// (cfg_precision.h) says when: where a pair cannot tell, by default; never, which
// leaves the pairs' rounding; or always, which the tests hold the others to. One
// call in some 2^16 goes the longer way where a family is as wide as the type
// it is computed in, fewer where it is narrower, at 150 to 1,000 times the
// time.

// d_internal_math_spare_ldbl
//   2^-16: with it, what decides (below) takes a pair to be off by no more than
// 2^-(P + 17) of itself; the functions' are 500 times as near.
D_CONSTEXPR_CPP14_INLINE long double
d_internal_math_spare_ldbl(void)
{
    return 0.0000152587890625L;
}
"""

# the same in double (S833)
BIG_FUNCTIONS_SPARE = "\n" + in_double(BIG_FUNCTIONS_LAST[
    BIG_FUNCTIONS_LAST.index("// d_internal_math_spare_ldbl"):])

BIG_FUNCTIONS_FAMILY = r"""
// 2.@N@    To @NAME@
//------------------------------------------------------------------------------

@WORK{@
// d_internal_math_@S@_decides
//   whether _p, finite, rounds to the family as every value within 2^-(P + 1)
// _spare of it does, P long double's precision; past a _spare of 1 it never
// does. Where the family is as wide as long double, a midpoint lies half a last
// place from the high part, and the low part must not reach it, moved by as much
// either way; where it is narrower a midpoint is a long double, and lies that
// near only as the high part itself, or the next, which the sums at either end
// tell.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_math_@S@_decides(
    struct dj_internal_math_pair_ldbl _p,
    long double                       _spare
)
{
    if (!(_spare <= 1.0L))
    {
        return false;
    }

#if (@P@ == LDBL_MANT_DIG)
    {
        const long double size   = (_p.high < 0.0L) ? -_p.high : _p.high;
        // 2^-(P + 1), and 2^-20 of it for the roundings here
        const long double unit   = LDBL_EPSILON * 0.2500002384185791015625L;
        const long double margin = size * (unit * _spare);

        return ( ((_p.high + (_p.low + margin)) == _p.high) &&
                 ((_p.high + (_p.low - margin)) == _p.high) );
    }
#else
    {
        const long double margin = ((_p.high < 0.0L) ? -_p.high : _p.high) *
                                   ((LDBL_EPSILON * 0.5L) * _spare);

        // no midpoint is that near
        if ( (_p.low > margin) ||
             (_p.low < -margin) )
        {
            return true;
        }

        {
            const struct dj_internal_math_pair_ldbl under =
                d_internal_math_two_sum_ldbl(_p.high, _p.low - margin);
            const struct dj_internal_math_pair_ldbl over =
                d_internal_math_two_sum_ldbl(_p.high, _p.low + margin);

            return (d_internal_math_@S@_round_pair(under.high, under.low) ==
                    d_internal_math_@S@_round_pair(over.high, over.low));
        }
    }
#endif
}

// d_internal_math_@S@_suffices
//   whether _p, off by less than 2^-(P + 1) _spare of itself, may be rounded as
// it is: where it decides (above), and by D_CFG_MATH_LAST_PHASE never or always.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_math_@S@_suffices(
    struct dj_internal_math_pair_ldbl _p,
    long double                       _spare
)
{
#if (D_CFG_MATH_LAST_PHASE == D_CFG_MATH_LAST_PHASE_NEEDED)
    return d_internal_math_@S@_decides(_p, _spare);
#else
    (void)_p;
    (void)_spare;

    return (D_CFG_MATH_LAST_PHASE == D_CFG_MATH_LAST_PHASE_NEVER);
#endif
}
@}WORK@

// d_internal_math_@S@_big_rounded
//   _w rounded once to the family, to nearest, ties to even, into the subnormals
// and past the largest finite value too: _w's 232 bits (snug, section 1.1).
D_MATH_FN_COLD @T@
d_internal_math_@S@_big_rounded(
    struct dj_internal_math_big_dbl _w
)
{
    const struct dj_internal_math_big_dbl w = d_internal_math_big_snug_dbl(_w);
    // the bits the family has there: fewer below its normal range
    const int keep  = (w.exponent < @EMIN@)
                          ? (@P@ - (@EMIN@ - w.exponent))
                          : @P@;
    const int down  = w.exponent - keep;
    @T@       value = (@T@)0;
    bool      odd   = false;
    bool      rest  = false;
    int       k     = 0;

    // past the largest finite value, or under half the least
    if ( (w.exponent > @EMAX@)                ||
         (keep < 0)                           ||
         (d_internal_math_big_is_zero_dbl(w)) )
    {
        value = (w.exponent > @EMAX@) ? (@T@)HUGE_VAL
                                      : (@T@)0;

        return w.negative ? -value : value;
    }

    for (k = 0; k < keep; ++k)
    {
        odd   = (d_internal_math_big_bit_dbl(w, 255 - k) != 0ul);
        value = (value + value) + (odd ? (@T@)1 : (@T@)0);
    }

    for (k = 254 - keep; k >= 0; --k)
    {
        rest = ( (rest) ||
                 (d_internal_math_big_bit_dbl(w, k) != 0ul) );
    }

    if ( (d_internal_math_big_bit_dbl(w, 255 - keep) != 0ul) &&
         ( (rest) ||
           (odd) ) )
    {
        value += (@T@)1;
    }

    // up to the power of 2 past the largest finite value
    if ( (w.exponent == @EMAX@) &&
         (value == ((@T@)2 / @EPS@)) )
    {
        value = (@T@)HUGE_VAL;
    }
    else
    {
        // in two halves, both exact
        value = (value * d_internal_math_@S@_pow2(down / 2)) *
                d_internal_math_@S@_pow2(down - (down / 2));
    }

    return w.negative ? -value : value;
}

// d_internal_math_@S@_big_ends
//   whether _q, not 0, lies within 2^-200 of itself of a midpoint, *_middle, the
// two neighbours in _end, the one nearer 0 first; otherwise _end[0] is _q
// rounded.
D_MATH_FN_COLD bool
d_internal_math_@S@_big_ends(
    @T@*                             _end,
    struct dj_internal_math_big_dbl* _middle,
    struct dj_internal_math_big_dbl  _q
)
{
    const struct dj_internal_math_big_dbl off =
        d_internal_math_big_scale_dbl(_q, -200);
    struct dj_internal_math_big_dbl past = d_internal_math_big_one_dbl();

    _end[0] = d_internal_math_@S@_big_rounded(
        d_internal_math_big_sub_dbl(_q, off));
    _end[1] = d_internal_math_@S@_big_rounded(
        d_internal_math_big_add_dbl(_q, off));

    if (_end[0] == _end[1])
    {
        return false;
    }

    // an infinity as the power of 2 after the largest finite value
    if ( (_end[1] <= @MAX@) &&
         (_end[1] >= -@MAX@) )
    {
        past = d_internal_math_big_of_ldbl((long double)_end[1]);
    }
    else
    {
        past          = d_internal_math_big_scale_dbl(past, @EMAX@);
        past.negative = _q.negative;
    }

    *_middle = d_internal_math_big_scale_dbl(
        d_internal_math_big_add_dbl(
            d_internal_math_big_of_ldbl((long double)_end[0]), past), -1);

    return true;
}

// d_internal_math_@S@_big_chosen
//   the one of _end's two that is the nearer, _left the sign of the exact value
// less their _middle, _negative that of the value; the even one of an exact
// midpoint.
D_MATH_FN_COLD @T@
d_internal_math_@S@_big_chosen(
    const @T@*                      _end,
    struct dj_internal_math_big_dbl _middle,
    int                             _left,
    bool                            _negative
)
{
    if (_left == 0)
    {
        return d_internal_math_@S@_big_rounded(_middle);
    }

    return ((_left < 0) == _negative) ? _end[1]
                                      : _end[0];
}

// d_internal_math_@S@_big_quotient
//   what the terms of _u, 16 at most, come to over the sum of the squares of the
// _count numbers at _y, 4 at most and not all 0, or over nothing where _count is
// 0, rounded once to the family, exactly (S817): in 256 bits, and within 2^-200
// of a midpoint by the sign of what is left there, which is 0 on it alone.
D_MATH_FN_COLD @T@
d_internal_math_@S@_big_quotient(
    struct dj_internal_math_big_terms_dbl  _u,
    const struct dj_internal_math_big_dbl* _y,
    int                                    _count
)
{
    const struct dj_internal_math_big_dbl q =
        d_internal_math_big_over_dbl(_u, _y, _count);
    struct dj_internal_math_big_dbl middle = { { 0 }, 0, false };
    @T@ end[2] = { (@T@)0, (@T@)0 };

    if ( (d_internal_math_big_is_zero_dbl(q)) ||
         (!d_internal_math_@S@_big_ends(end, &middle, q)) )
    {
        return end[0];
    }

    return d_internal_math_@S@_big_chosen(
        end, middle, d_internal_math_big_left_dbl(_u, _y, _count, middle),
        q.negative);
}

@WORK{@
// d_internal_math_@S@_settled
//   _p, the function _which of _x, or of _x and _y, as a pair good to 2^-(P +
// 17) of itself, rounded once to the family: as it is where that suffices, and
// otherwise the function worked out again in 256 bits.
D_MATH_FN_KERNEL @T@
d_internal_math_@S@_settled(
    struct dj_internal_math_pair_ldbl  _p,
    enum dj_internal_math_big_function _which,
    long double                        _x,
    long double                        _y
)
{
    if (d_internal_math_@S@_suffices(_p, d_internal_math_spare_ldbl()))
    {
        return d_internal_math_@S@_round_pair(_p.high, _p.low);
    }

    return d_internal_math_@S@_big_rounded(
        d_internal_math_big_value_ldbl(_which, _x, _y));
}
@}WORK@
"""

BIG_FUNCTIONS_TAIL = r"""

#endif  // DJINTERP_C_MATH_PRECISION_BIG_FUNCTIONS_H
"""


def big_functions():
    lines = [
        "The elementary functions in big_float.h's 256 bits, and the last phase",
        "of the C core's real functions, which is their work: exp, exp2, expm1,",
        "log, log2, log10, log1p, pow, sin, cos, tan, asin, acos, atan, atan2,",
        "sinh, cosh, tanh, asinh, acosh and atanh.",
        "  GENERATED by scripts/gen_c_math_float.py: edit the generator, not this",
        "file.",
        "",
        "  Each function is within 2^-238 of itself, in whole numbers but for a",
        "first guess, one of a few thousand that every long double gives alike, so",
        "that its 256 bits are the same wherever it compiles, and is a constant",
        "expression from C++14. A value is then rounded to its first 232 bits,",
        "which makes an exact result exact again, and from those once to its",
        "family. So a real function of the C core is the exact value correctly",
        "rounded (S816), but where that lies within 2^-232 of itself of the middle",
        "between two values of the family and not on it: with a double, a chance",
        "of one in some 2^179. A value whose first term may be such a middle and",
        "whose next is too little for 256 bits is moved to that one's side (beside,",
        "section 1.4).",
        "",
        "  Sums of products, their quotients and their roots are exact here",
        "(section 1.6): one that lies on the middle between two values, or beside",
        "it, is told by the sign of what its terms leave there, so that the complex",
        "and the quaternion's algebra is the exact value rounded once, whatever",
        "finite operands it has (S817, S818).",
    ]
    text = banner("big_functions.h", lines, "2026.12.25", "2026.12.31")
    text += "\n" + BIG_FUNCTIONS_HEAD
    # a number in 256 bits as a pair of doubles too (S833)
    body = BIG_FUNCTIONS_BODY
    for mark in ("@BIG_PAIR@", "@BIG_TO_PAIR@"):
        head = body[:body.index(mark)]
        body = body.replace(mark, in_double(
            head[head.rindex("\n// d") + 1:]))
    text += body.replace("@LN2@", _limbs(LN2)).replace(
        "@HALFPI@", _limbs(QUARTER_PI))
    text += BIG_FUNCTIONS_LAST + BIG_FUNCTIONS_SPARE
    for number, (suffix, ctype, prefix, prose) in enumerate(FAMILIES, 1):
        text += instantiate(BIG_FUNCTIONS_FAMILY.replace("@N@", str(number)),
                            suffix, ctype, prefix, prose)
    text += BIG_FUNCTIONS_TAIL
    return text
