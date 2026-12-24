"""gen_c_math.big_float - the text of big_float.h (chunk 78): the big
float of 256 bits on integers alone, which stumpff.h (chunk 77, its section
1 then) and circular.h's tangent share."""

from .common import banner


BIG_FLOAT_HEAD = r"""
/*
TABLE OF CONTENTS
=================
1.  THE BIG FLOAT
    --------------
    1.  The type, and normal form
    2.  Products, sums and quotients
    3.  Rounding to a double
*/

#ifndef DJINTERP_C_MATH_PRECISION_BIG_FLOAT_H
#define DJINTERP_C_MATH_PRECISION_BIG_FLOAT_H 1

// std
#include <math.h>              // NAN, INFINITY
// djinterp
#include "./fixed_point.h"       // dj_internal_math_exp_fixed_dbl,
                               // d_internal_math_exp_pow2_dbl
#include "./float_order.h"     // d_internal_math_binade_of_dbl
#include "./math_common.h"     // D_CONSTEXPR_CPP14_INLINE, D_MATH_FN_KERNEL
"""

BIG_FLOAT_BODY = r"""

//==============================================================================
// 1.  THE BIG FLOAT
//==============================================================================
// A value of 256 bits' precision and an exponent of its own: what exponential_dbl.h's
// fixed point cannot hold, the Stumpff functions' values (stumpff.h), from
// 2^-1100 and below to 2^1600 and above, their quotients, and the tangent's
// last quotient (circular.h). Every operation is on integers alone, 16-bit
// limbs in unsigned longs, so it gives the same bits wherever it compiles,
// the x87 among them; each truncates, and its error is stated where it is
// defined (proofs/stumpff_bounds.py and proofs/tan_last.py sum them). The
// operations are kernels a translation unit compiles once however many
// callers it has (math_common.h's D_MATH_FN_KERNEL): forced inline, each call
// would take some 70 KB.


// 1.1    The type, and normal form
//------------------------------------------------------------------------------

// dj_internal_math_big_dbl
//   struct: (-1)^negative times the significand, the sum of limb[i]
// 2^(16 i), times 2^(exponent - 256); limb[15] is 2^15 or more, so that the
// value lies in [2^(exponent - 1), 2^exponent), but for 0, whose limbs are
// all 0.
struct dj_internal_math_big_dbl
{
    unsigned long limb[16];
    int           exponent;
    bool          negative;
};

// d_internal_math_big_limb_dbl
//   _z[_i], 0 outside [0, _n).
D_CONSTEXPR_CPP14_INLINE unsigned long
d_internal_math_big_limb_dbl(
    const unsigned long* _z,
    int                  _n,
    int                  _i
)
{
    return ( (_i >= 0) && (_i < _n) ) ? _z[_i]
                                      : 0ul;
}

// d_internal_math_big_of_limbs_dbl
//   the sum of _z[i] 2^(16 i), i below _n, each below 2^16, times
// 2^_scale, of sign _negative, its top 256 bits kept: truncated, below the
// exact magnitude by less than 2^-255 of it.
D_MATH_FN_KERNEL struct dj_internal_math_big_dbl
d_internal_math_big_of_limbs_dbl(
    const unsigned long* _z,
    int                  _n,
    int                  _scale,
    bool                 _negative
)
{
    struct dj_internal_math_big_dbl result = { { 0 }, 0, false };
    int top = _n - 1;
    int bit = 15;
    int low = 0;
    int q   = 0;
    int o   = 0;
    int i   = 0;

    while ( (top >= 0) && (_z[top] == 0ul) )
    {
        --top;
    }

    if (top < 0)
    {
        return result;
    }

    while ( ((_z[top] >> bit) & 1ul) == 0ul )
    {
        --bit;
    }

    // the kept bits start at bit low = p - 255 of the sum, p its top bit:
    // limb q's bits from o up, then limb q + 1's
    low = ((16 * top) + bit) - 255;
    q   = (low >= 0) ? (low / 16)
                     : -(((-low) + 15) / 16);
    o   = low - (16 * q);

    for (i = 0; i < 16; ++i)
    {
        const unsigned long a = d_internal_math_big_limb_dbl(_z, _n, q + i);
        const unsigned long b =
            d_internal_math_big_limb_dbl(_z, _n, q + i + 1);

        result.limb[i] = (o == 0) ? a
                                  : (((a >> o) | (b << (16 - o))) & 0xFFFFul);
    }

    // the kept bits times 2^low 2^scale = significand 2^(exponent - 256)
    result.exponent = (low + _scale) + 256;
    result.negative = _negative;

    return result;
}

// d_internal_math_big_of_dbl
//   _x exactly, _x finite: its integer significand m and binade e, m 2^(e -
// 52), from float_order.h's binade, each step exact.
D_MATH_FN_KERNEL struct dj_internal_math_big_dbl
d_internal_math_big_of_dbl(
    double _x
)
{
    unsigned long digit[4] = { 0 };
    double ax  = (_x < 0.0) ? -_x : _x;
    int    off = 0;
    int    i   = 0;

    if (ax == 0.0)
    {
        const struct dj_internal_math_big_dbl zero = { { 0 }, 0, false };

        return zero;
    }

    // a subnormal scaled into the normal range first, exactly
    if (ax < DBL_MIN)
    {
        ax  = ax * d_internal_math_exp_pow2_dbl(64);
        off = 64;
    }

    {
        const struct dj_internal_math_binade_dbl b =
            d_internal_math_binade_of_dbl(ax);
        // m = ax 2^(52 - e), an integer below 2^53: ax / 2^e in [1, 2),
        // then times 2^52, each exact
        double m = (ax / b.power) * d_internal_math_exp_pow2_dbl(52);

        // its 16-bit digits from the top, each division by a power of 2
        // exact, each product of a digit and a power of 2 exact
        for (i = 3; i >= 0; --i)
        {
            const double        w = d_internal_math_exp_pow2_dbl(16 * i);
            const unsigned long d = (unsigned long)(m / w);

            digit[i] = d;
            m       -= (double)d * w;
        }

        return d_internal_math_big_of_limbs_dbl(digit, 4,
                                                 (b.exponent - off) - 52,
                                                 (_x < 0.0));
    }
}

// d_internal_math_big_of_fixed_dbl
//   _f 2^(_scale - 224) of sign _negative, the fixed point of exponential_dbl.h
// times a power of 2, exactly.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_big_dbl
d_internal_math_big_of_fixed_dbl(
    struct dj_internal_math_exp_fixed_dbl _f,
    bool                                  _negative,
    int                                   _scale
)
{
    return d_internal_math_big_of_limbs_dbl(_f.limb, 16, _scale - 224,
                                             _negative);
}

// d_internal_math_big_is_zero_dbl
//   whether _w is 0.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_math_big_is_zero_dbl(
    struct dj_internal_math_big_dbl _w
)
{
    return (_w.limb[15] == 0ul);
}

// d_internal_math_big_neg_dbl
//   -_w, exactly.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_big_dbl
d_internal_math_big_neg_dbl(
    struct dj_internal_math_big_dbl _w
)
{
    _w.negative = (!_w.negative) && (!d_internal_math_big_is_zero_dbl(_w));

    return _w;
}

// d_internal_math_big_scale_dbl
//   _w 2^_e, exactly.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_big_dbl
d_internal_math_big_scale_dbl(
    struct dj_internal_math_big_dbl _w,
    int                              _e
)
{
    if (!d_internal_math_big_is_zero_dbl(_w))
    {
        _w.exponent += _e;
    }

    return _w;
}


// 1.2    Products, sums and quotients
//------------------------------------------------------------------------------

// d_internal_math_big_mul_dbl
//   _a _b: the 512-bit product of the significands, its top 256 bits kept;
// below the exact product's magnitude by less than 2^-255 of it.
D_MATH_FN_KERNEL struct dj_internal_math_big_dbl
d_internal_math_big_mul_dbl(
    struct dj_internal_math_big_dbl _a,
    struct dj_internal_math_big_dbl _b
)
{
    unsigned long column[33] = { 0 };
    int i = 0;
    int j = 0;

    if ( d_internal_math_big_is_zero_dbl(_a) ||
         d_internal_math_big_is_zero_dbl(_b) )
    {
        const struct dj_internal_math_big_dbl zero = { { 0 }, 0, false };

        return zero;
    }

    // each column takes 16 low and 16 high halves at most, below 2^21
    for (i = 0; i < 16; ++i)
    {
        for (j = 0; j < 16; ++j)
        {
            const unsigned long p = _a.limb[i] * _b.limb[j];

            column[i + j]     += p & 0xFFFFul;
            column[i + j + 1] += p >> 16;
        }
    }

    d_internal_math_exp_fixed_carry_dbl(column, 33);

    return d_internal_math_big_of_limbs_dbl(
               column, 33, (_a.exponent + _b.exponent) - 512,
               (_a.negative != _b.negative));
}

// d_internal_math_big_less_dbl
//   whether |_a| < |_b|, both normal or 0.
D_MATH_FN_KERNEL bool
d_internal_math_big_less_dbl(
    struct dj_internal_math_big_dbl _a,
    struct dj_internal_math_big_dbl _b
)
{
    int i = 0;

    if (d_internal_math_big_is_zero_dbl(_b))
    {
        return false;
    }

    if (d_internal_math_big_is_zero_dbl(_a))
    {
        return true;
    }

    if (_a.exponent != _b.exponent)
    {
        return (_a.exponent < _b.exponent);
    }

    for (i = 15; i >= 0; --i)
    {
        if (_a.limb[i] != _b.limb[i])
        {
            return (_a.limb[i] < _b.limb[i]);
        }
    }

    return false;
}

// d_internal_math_big_add_dbl
//   _a + _b: the smaller in magnitude shifted down to the larger's
// exponent, a guard limb below both, the bits under it dropped; the sum or
// difference of the magnitudes then exact, and its top 256 bits kept.
// Within 2^-255 of the result's magnitude and one unit of the guard limb of
// the larger's, 2^(e - 272), e the larger's exponent.
D_MATH_FN_KERNEL struct dj_internal_math_big_dbl
d_internal_math_big_add_dbl(
    struct dj_internal_math_big_dbl _a,
    struct dj_internal_math_big_dbl _b
)
{
    struct dj_internal_math_big_dbl big    = _a;
    struct dj_internal_math_big_dbl lesser = _b;
    unsigned long x[18] = { 0 };
    unsigned long y[18] = { 0 };
    int i = 0;

    if (d_internal_math_big_is_zero_dbl(_b))
    {
        return _a;
    }

    if (d_internal_math_big_is_zero_dbl(_a))
    {
        return _b;
    }

    if (d_internal_math_big_less_dbl(_a, _b))
    {
        big    = _b;
        lesser = _a;
    }

    // x: the larger's significand at limbs 1 to 16, limb 0 the guard and
    // limb 17 the carry; y: the smaller's, d bits lower
    for (i = 0; i < 16; ++i)
    {
        x[i + 1] = big.limb[i];
    }

    {
        const int d = big.exponent - lesser.exponent;

        if (d < 272)
        {
            const int q = d / 16;
            const int o = d % 16;

            for (i = 0; i < 17; ++i)
            {
                // the smaller's limb i - 1 + q and the next, as placed at 1
                const unsigned long a =
                    d_internal_math_big_limb_dbl(lesser.limb, 16, (i - 1) + q);
                const unsigned long b =
                    d_internal_math_big_limb_dbl(lesser.limb, 16, i + q);

                y[i] = (o == 0) ? a
                                : (((a >> o) | (b << (16 - o))) & 0xFFFFul);
            }
        }
    }

    if (big.negative == lesser.negative)
    {
        for (i = 0; i < 18; ++i)
        {
            x[i] += y[i];
        }

        d_internal_math_exp_fixed_carry_dbl(x, 18);
    }
    else
    {
        // |big| >= |small| as placed, so the difference is not negative
        unsigned long borrow = 0;

        for (i = 0; i < 18; ++i)
        {
            const unsigned long need = y[i] + borrow;

            borrow = (x[i] < need) ? 1ul
                                   : 0ul;
            x[i]   = (x[i] + (borrow << 16)) - need;
        }
    }

    return d_internal_math_big_of_limbs_dbl(x, 18, big.exponent - 272,
                                             big.negative);
}

// d_internal_math_big_sub_dbl
//   _a - _b, as big_add.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_big_dbl
d_internal_math_big_sub_dbl(
    struct dj_internal_math_big_dbl _a,
    struct dj_internal_math_big_dbl _b
)
{
    return d_internal_math_big_add_dbl(_a, d_internal_math_big_neg_dbl(_b));
}

// d_internal_math_big_div_small_dbl
//   _a / _k, 2 <= _k <= 2^16: the significand, two zero limbs below it,
// divided limb by limb from the top, each step's dividend below 2^32;
// below the exact quotient's magnitude by less than 2^-255 of it.
D_MATH_FN_KERNEL struct dj_internal_math_big_dbl
d_internal_math_big_div_small_dbl(
    struct dj_internal_math_big_dbl _a,
    unsigned long                    _k
)
{
    unsigned long q[18] = { 0 };
    unsigned long rest  = 0;
    int i = 0;

    if (d_internal_math_big_is_zero_dbl(_a))
    {
        return _a;
    }

    for (i = 17; i >= 0; --i)
    {
        const unsigned long v = (rest << 16) | ((i >= 2) ? _a.limb[i - 2]
                                                         : 0ul);

        q[i] = v / _k;
        rest = v % _k;
    }

    return d_internal_math_big_of_limbs_dbl(q, 18, _a.exponent - 288,
                                             _a.negative);
}

// d_internal_math_big_div_dbl
//   _a / _b, _b not 0: A 2^256 / B for the significands, bit by bit, the
// quotient below 2^257; below the exact quotient's magnitude by less than
// 2^-255 of it.
D_MATH_FN_KERNEL struct dj_internal_math_big_dbl
d_internal_math_big_div_dbl(
    struct dj_internal_math_big_dbl _a,
    struct dj_internal_math_big_dbl _b
)
{
    unsigned long r[17] = { 0 };
    unsigned long q[17] = { 0 };
    int i = 0;
    int n = 0;

    if (d_internal_math_big_is_zero_dbl(_a))
    {
        return _a;
    }

    // A < 2 B: the quotient's first bit, A >= B, and r = A or A - B
    for (i = 0; i < 16; ++i)
    {
        r[i] = _a.limb[i];
    }

    if (!d_internal_math_big_less_dbl(_a, d_internal_math_big_scale_dbl(
              _b, _a.exponent - _b.exponent)))
    {
        unsigned long borrow = 0;

        for (i = 0; i < 17; ++i)
        {
            const unsigned long need =
                d_internal_math_big_limb_dbl(_b.limb, 16, i) + borrow;

            borrow = (r[i] < need) ? 1ul
                                   : 0ul;
            r[i]   = (r[i] + (borrow << 16)) - need;
        }

        q[16] = 1ul;
    }

    // the 256 bits below it: r doubled, B taken away where it goes
    for (n = 255; n >= 0; --n)
    {
        unsigned long carry = 0;
        bool          goes  = false;

        for (i = 0; i < 17; ++i)
        {
            const unsigned long v = (r[i] << 1) | carry;

            r[i]  = v & 0xFFFFul;
            carry = v >> 16;
        }

        goes = (r[16] != 0ul);

        if (!goes)
        {
            goes = true;

            for (i = 15; i >= 0; --i)
            {
                if (r[i] != _b.limb[i])
                {
                    goes = (r[i] > _b.limb[i]);

                    break;
                }
            }
        }

        if (goes)
        {
            unsigned long borrow = 0;

            for (i = 0; i < 17; ++i)
            {
                const unsigned long need =
                    d_internal_math_big_limb_dbl(_b.limb, 16, i) + borrow;

                borrow = (r[i] < need) ? 1ul
                                       : 0ul;
                r[i]   = (r[i] + (borrow << 16)) - need;
            }

            q[n / 16] |= 1ul << (n % 16);
        }
    }

    // q 2^-256 times 2^(ea - eb): the quotient, A / B in (1/2, 2)
    return d_internal_math_big_of_limbs_dbl(
               q, 17, (_a.exponent - _b.exponent) - 256,
               (_a.negative != _b.negative));
}


// 1.3    Rounding to a double
//------------------------------------------------------------------------------

// d_internal_math_big_bit_dbl
//   bit _k of _w's significand, 0 below bit 0.
D_CONSTEXPR_CPP14_INLINE unsigned long
d_internal_math_big_bit_dbl(
    struct dj_internal_math_big_dbl _w,
    int                              _k
)
{
    return (_k < 0) ? 0ul
                    : ((_w.limb[_k / 16] >> (_k % 16)) & 1ul);
}

// d_internal_math_big_round_dbl
//   _w rounded once to the nearest double, ties to even: 53 bits where the
// value is normal, as many as reach 2^-1074 where it is subnormal, and the
// infinity of its sign at 2^1024 and above. The kept bits are an integer
// below 2^53, gathered exactly; the bit below and whether any lies under
// it decide the rounding; the scaling is exact.
D_MATH_FN_KERNEL double
d_internal_math_big_round_dbl(
    struct dj_internal_math_big_dbl _w
)
{
    const int e = _w.exponent;
    // the value lies in [2^(e - 1), 2^e); bits reach down to 2^-1074
    const int keep = ((e - 1) >= -1022) ? 53
                                        : (e + 1074);
    double m      = 0.0;
    bool   sticky = false;
    int    k      = 0;

    if (d_internal_math_big_is_zero_dbl(_w))
    {
        return 0.0;
    }

    if ((e - 1) >= 1024)
    {
        return _w.negative ? -(double)INFINITY
                           : (double)INFINITY;
    }

    if (keep < 0)
    {
        return _w.negative ? -0.0
                           : 0.0;
    }

    for (k = 255; k > (255 - keep); --k)
    {
        m = (2.0 * m) + (double)d_internal_math_big_bit_dbl(_w, k);
    }

    for (k = 0; k < (255 - keep); ++k)
    {
        sticky = sticky || (d_internal_math_big_bit_dbl(_w, k) != 0ul);
    }

    // the bit at 255 - keep is the half; up where any bit lies under it,
    // or where m is odd
    if ( (d_internal_math_big_bit_dbl(_w, 255 - keep) != 0ul) &&
         ( sticky ||
           ((keep > 0) && (d_internal_math_big_bit_dbl(_w, 256 - keep) != 0ul)) ) )
    {
        m += 1.0;
    }

    // rounded up to 2^1024, which is past the largest double: the infinity,
    // and no product that overflows, which no constant evaluation allows
    if ( (e == 1024) && (m == 9007199254740992.0) )
    {
        return _w.negative ? -(double)INFINITY
                           : (double)INFINITY;
    }

    {
        // m 2^(e - keep), in two steps where it is subnormal
        const double v = ((e - keep) < -1022)
            ? ((m * d_internal_math_exp_pow2_dbl((e - keep) + 1022)) *
               d_internal_math_exp_pow2_dbl(-1022))
            : d_internal_math_exp_times_pow2_dbl(m, e - keep);

        return _w.negative ? -v
                           : v;
    }
}


"""

BIG_FLOAT_TAIL = r"""

#endif  // DJINTERP_C_MATH_PRECISION_BIG_FLOAT_H
"""


def big_float():
    lines = [
        "The double family's big float: a value of 256 bits' precision and an",
        "exponent of its own, on integers alone, with its products, sums,",
        "quotients and its rounding to a double (chunk 78), for the work that",
        "exponential_dbl.h's fixed point cannot hold: the Stumpff functions'",
        "values (stumpff.h, chunk 77, where it began) and the tangent's last",
        "quotient (circular.h).",
        "  GENERATED by scripts/gen_c_math_float.py: edit the generator, not this",
        "file.",
        "",
        "  Each operation truncates, its error stated where it is defined; the",
        "rounding to a double is to nearest, ties to even, subnormals and the",
        "infinities among its results. Every function is integers alone but the",
        "conversions from and to a double, which are exact, so its results are",
        "the same bits wherever it compiles, the x87 among them, and a constant",
        "expression from C++14. Its operations are kernels a translation unit",
        "compiles once (math_common.h's D_MATH_FN_KERNEL).",
    ]
    text = banner("big_float.h", lines, "2026.12.05", "2026.12.22")
    text += "\n" + BIG_FLOAT_HEAD
    text += BIG_FLOAT_BODY
    text += BIG_FLOAT_TAIL
    return text
