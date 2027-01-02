"""gen_c_math.exact_sum - the text of exact_sum.h (chunk 117): a sum of products
of any number of terms, its sign exact and its value to 448 bits; a quotient of
two such sums, rounded once; and a sum in pairs, with how far off it may be."""

from .common import FAMILIES, banner, instantiate
from .in_double import in_double, where_narrow


EXACT_SUM_HEAD = r"""
/*
TABLE OF CONTENTS
=================
1.  A SUM OF PRODUCTS, EXACTLY
    --------------------------
    1.  The limbs
    2.  The passes
    3.  What it comes to
2.  A SUM IN PAIRS, AND HOW FAR OFF IT IS
    -------------------------------------
    1.  In long double
    2.  In double
3.  A QUOTIENT OF TWO SUMS, ROUNDED ONCE
    ------------------------------------
    1.  The terms
    2.  To float
    3.  To double
    4.  To long double
*/

#ifndef DJINTERP_C_MATH_PRECISION_EXACT_SUM_H
#define DJINTERP_C_MATH_PRECISION_EXACT_SUM_H 1

// std
#include <float.h>               // LDBL_MIN, LDBL_MANT_DIG, FLT_MAX_EXP
// djinterp
#include "./big_float.h"         // dj_internal_math_big_dbl
#include "./big_functions.h"     // d_internal_math_big_rounded_*, _chosen_*
#include "./exact_arithmetic.h"  // dj_internal_math_pair_*
#include "./float_order.h"       // d_internal_math_binade_of_ldbl
#include "./math_common.h"       // D_MATH_FN_COLD
"""

EXACT_SUM_LIMBS = r"""

//==============================================================================
// 1.  A SUM OF PRODUCTS, EXACTLY
//==============================================================================
// The sign of a sum of products tells on which side of a line a point lies,
// and a sum in any fixed number of bits cannot tell it where the terms cancel.
// Here each product is exact, of four factors at most, and the sum is taken
// from the top down, 640 bits at a time: for as long as what those leave is not
// more than what may still lie below them. So any number of terms, of any
// size, has its exact sign, and is no longer at it than its cancelling asks.
// All of it is whole numbers, the same on every platform.

// 1.1    The limbs
//------------------------------------------------------------------------------

// dj_internal_math_sum_size
//   enum: how many limbs of 16 bits a sum holds at once, and how many of them
// lie above its highest term: 2^64 terms cannot fill those.
enum dj_internal_math_sum_size
{
    D_INTERNAL_MATH_SUM_LIMBS = 40,
    D_INTERNAL_MATH_SUM_ABOVE = 4
};

// dj_internal_math_sum
//   struct: what has been added of a sum of products: (-1)^negative times the
// sum of limb[i] 2^(16 (low + i)). The bits of every term at or above 2^(16
// done) were added by the passes before this one, and those at or above 2^(16
// low) are added by this one; of what lies below, top is the highest place,
// where rest says that there is anything.
struct dj_internal_math_sum
{
    long limb[D_INTERNAL_MATH_SUM_LIMBS];
    long low;
    long done;
    long top;
    int  added;      // terms since the carries were last taken
    bool begun;
    bool rest;
    bool negative;
};

// d_internal_math_sum_of_nothing
//   a sum that no pass has begun.
D_MATH_FN_KERNEL struct dj_internal_math_sum
d_internal_math_sum_of_nothing(void)
{
    const struct dj_internal_math_sum result =
        { { 0 }, 0l, 0l, 0l, 0, false, false, false };

    return result;
}

// 1.2    The passes
//------------------------------------------------------------------------------

// d_internal_math_sum_times_ldbl
//   the _count digits at _digit, of 16 bits each, the lowest first, times _x,
// which is finite and not 0: the digits of the product are put in their place,
// their number in *_count, and the power of 2 that they are to be multiplied
// by grows by _x's in *_power. Returns whether _x is negative.
D_MATH_FN_COLD bool
d_internal_math_sum_times_ldbl(
    unsigned long* _digit,
    int*           _count,
    long*          _power,
    long double    _x
)
{
    unsigned long       first[8]  = { 0 };   // _x's digits, the highest first
    unsigned long       out[36]   = { 0 };
    long double         ax        = (_x < 0.0L) ? -_x : _x;
    int                 n         = 0;
    int                 i         = 0;
    int                 k         = 0;

    // a subnormal scaled into the normal range first, exactly
    if (ax < LDBL_MIN)
    {
        ax      = ax * d_internal_math_pow2_ldbl(LDBL_MANT_DIG);
        *_power = *_power - LDBL_MANT_DIG;
    }

    {
        const struct dj_internal_math_binade_ldbl b =
            d_internal_math_binade_of_ldbl(ax);
        // in [2^15, 2^16)
        long double m = (ax / b.power) * 32768.0L;

        while (m > 0.0L)
        {
            first[n] = (unsigned long)m;
            m        = (m - (long double)first[n]) * 65536.0L;
            ++n;
        }

        *_power = (*_power + (long)(b.exponent + 1)) - (16l * (long)n);
    }

    for (i = 0; i < n; ++i)
    {
        const unsigned long y     = first[(n - 1) - i];
        unsigned long       carry = 0ul;

        for (k = 0; k < *_count; ++k)
        {
            const unsigned long v = ((_digit[k] * y) + out[i + k]) + carry;

            out[i + k] = v & 0xFFFFul;
            carry      = v >> 16;
        }

        out[i + *_count] = carry;
    }

    *_count = *_count + n;

    for (k = 0; k < *_count; ++k)
    {
        _digit[k] = out[k];
    }

    return (_x < 0.0L);
}

// d_internal_math_sum_carry
//   *_sum's limbs in [0, 2^16) again, its value the same.
D_MATH_FN_COLD void
d_internal_math_sum_carry(
    struct dj_internal_math_sum* _sum
)
{
    long carry = 0l;
    int  turn  = 0;
    int  i     = 0;

    // a second time where it came out negative: its sign turned
    for (turn = 0; turn < 2; ++turn)
    {
        carry = 0l;

        for (i = 0; i < D_INTERNAL_MATH_SUM_LIMBS; ++i)
        {
            const long v = _sum->limb[i] + carry;

            carry         = (v >= 0l) ? (v / 65536l)
                                      : -((65535l - v) / 65536l);
            _sum->limb[i] = v - (carry * 65536l);
        }

        if (carry >= 0l)
        {
            break;
        }

        // -2^(16 n) and the limbs: what they lack of 2^(16 n), negated
        for (i = 0; i < D_INTERNAL_MATH_SUM_LIMBS; ++i)
        {
            _sum->limb[i] = -_sum->limb[i];
        }

        _sum->limb[D_INTERNAL_MATH_SUM_LIMBS - 1] += 65536l;
        _sum->negative                             = !_sum->negative;
    }

    _sum->added = 0;

    return;
}

// d_internal_math_sum_add_ldbl
//   _a _b _c _d 2^_scale, each factor finite, added to *_sum: of its bits
// those that this pass adds.
D_MATH_FN_COLD void
d_internal_math_sum_add_ldbl(
    struct dj_internal_math_sum* _sum,
    long double                  _a,
    long double                  _b,
    long double                  _c,
    long double                  _d,
    int                          _scale
)
{
    const long double factor[4] = { _a, _b, _c, _d };
    unsigned long     digit[36] = { 1ul };
    unsigned long     over      = 0ul;
    long              power     = (long)_scale;
    long              place     = 0l;
    int               count     = 1;
    int               up        = 0;
    int               i         = 0;
    bool              negative  = _sum->negative;

    if ( (_a == 0.0L)  ||
         (_b == 0.0L)  ||
         (_c == 0.0L)  ||
         (_d == 0.0L) )
    {
        return;
    }

    for (i = 0; i < 4; ++i)
    {
        if ( (factor[i] != 1.0L) &&
             (d_internal_math_sum_times_ldbl(digit, &count, &power,
                                             factor[i])) )
        {
            negative = !negative;
        }
    }

    // digit[0]'s place, a multiple of 16, and how far its bits move up in it
    place = (power >= 0l) ? (power / 16l)
                          : -((15l - power) / 16l);
    up    = (int)(power - (16l * place));

    for (i = 0; i <= count; ++i)
    {
        const unsigned long v =
            ((i < count) ? (digit[i] << up) : 0ul) + over;
        const long q  = (long)(v & 0xFFFFul);
        const long at = place + (long)i;

        over = v >> 16;

        if ( (q == 0l) ||
             (at >= _sum->done) )
        {
            continue;
        }

        if (at < _sum->low)
        {
            _sum->top  = ( (_sum->rest) &&
                           (_sum->top > at) ) ? _sum->top : at;
            _sum->rest = true;
        }
        else
        {
            _sum->limb[at - _sum->low] += negative ? -q : q;
        }
    }

    _sum->added = _sum->added + 1;

    if (_sum->added == 16384)
    {
        d_internal_math_sum_carry(_sum);
    }

    return;
}

// d_internal_math_sum_again
//   whether the terms of *_sum have to be added, once more or for the first
// time: until its sign is exact, and its value within 2^-_bits of itself,
// _bits 448 at most. So
//   while (d_internal_math_sum_again(&sum, 0))
//   {
//       every term added
//   }
// gives a sum its sign. The first pass finds the highest place of any; each
// other adds what lies in the 640 bits from there down, and where that is not
// more than what may still lie below it, the next goes on from what is left.
D_MATH_FN_COLD bool
d_internal_math_sum_again(
    struct dj_internal_math_sum* _sum,
    int                          _bits
)
{
    // every place of any term is below it: 4 factors, and a scale
    const long past = 1000000000l;
    long       low  = 0l;
    int        high = D_INTERNAL_MATH_SUM_LIMBS - 1;
    int        i    = 0;

    if (!_sum->begun)
    {
        _sum->begun = true;
        _sum->low   = past;
        _sum->done  = past;

        return true;
    }

    d_internal_math_sum_carry(_sum);

    // nothing is left below
    if (!_sum->rest)
    {
        return false;
    }

    while ( (high >= 0) &&
            (_sum->limb[high] == 0l) )
    {
        --high;
    }

    // what is left is less than 2^(64 + 16 (top + 1)), and what is here
    // 2^(16 (low + high)) at least
    if ( (high >= 0) &&
         ((16l * (((_sum->low + (long)high) - _sum->top) - 1l)) >=
              (64l + (long)_bits)) )
    {
        return false;
    }

    // the next limbs: from the highest that holds anything, or may, down
    low = (((high >= 0) ? (_sum->low + (long)high) : _sum->top) +
           (long)(D_INTERNAL_MATH_SUM_ABOVE + 1)) -
          (long)D_INTERNAL_MATH_SUM_LIMBS;

    for (i = D_INTERNAL_MATH_SUM_LIMBS - 1; i >= 0; --i)
    {
        const long from = (low + (long)i) - _sum->low;

        _sum->limb[i] = ( (from >= 0l) &&
                          (from <= (long)high) ) ? _sum->limb[from] : 0l;
    }

    _sum->done = _sum->low;
    _sum->low  = low;
    _sum->rest = false;

    return true;
}

// 1.3    What it comes to
//------------------------------------------------------------------------------

// d_internal_math_sum_sign
//   the sign of a sum whose passes are over, as -1, 0 or 1.
D_MATH_FN_COLD int
d_internal_math_sum_sign(
    const struct dj_internal_math_sum* _sum
)
{
    int i = 0;

    for (i = 0; i < D_INTERNAL_MATH_SUM_LIMBS; ++i)
    {
        if (_sum->limb[i] != 0l)
        {
            return _sum->negative ? -1 : 1;
        }
    }

    return 0;
}

// d_internal_math_sum_value_dbl
//   the value of a sum whose passes are over, its first 256 bits.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_math_sum_value_dbl(
    const struct dj_internal_math_sum* _sum
)
{
    unsigned long limb[D_INTERNAL_MATH_SUM_LIMBS] = { 0 };
    int           i = 0;

    for (i = 0; i < D_INTERNAL_MATH_SUM_LIMBS; ++i)
    {
        limb[i] = (unsigned long)_sum->limb[i];
    }

    return d_internal_math_big_of_limbs_dbl(limb, D_INTERNAL_MATH_SUM_LIMBS,
                                            (int)(16l * _sum->low),
                                            _sum->negative);
}
"""

EXACT_SUM_NEAR = r"""

//==============================================================================
// 2.  A SUM IN PAIRS, AND HOW FAR OFF IT IS
//==============================================================================
// Most signs and most roundings need none of that: a pair tells them, where it
// is known how far off it may be. A value here is a pair beside its size, the
// sum of its terms' magnitudes. u being 2^-P, a product of two is off by less
// than 8 u^2 of its size more than its factors are of theirs, and a sum or a
// difference by as much more than its terms: so each needs but the number of
// steps there are from what is exact to it, which its caller knows.
// What lies below the normal numbers is off by more; but of numbers below
// reach, and of three factors at most, by far less than slack.

// 2.1    In long double
//------------------------------------------------------------------------------

// dj_internal_math_near_ldbl
//   struct: a value as a pair, and the sum of the magnitudes of the terms that
// it came from.
struct dj_internal_math_near_ldbl
{
    struct dj_internal_math_pair_ldbl value;
    long double                       size;
};

// d_internal_math_reach_ldbl
//   about 2^(E / 4), 2^E the end of long double's range: what is no larger has
// products of three well inside it.
D_CONSTEXPR_CPP14_INLINE long double
d_internal_math_reach_ldbl(void)
{
#if (LDBL_MAX_EXP >= 16384)
    return (long double)1e1200L;
#elif (LDBL_MAX_EXP >= 1024)
    return (long double)1e76L;
#else
    return d_internal_math_pow2_ldbl(LDBL_MAX_EXP / 4);
#endif
}

// d_internal_math_slack_ldbl
//   about 2^-(E / 2): more than what is lost below the normal numbers comes to.
D_CONSTEXPR_CPP14_INLINE long double
d_internal_math_slack_ldbl(void)
{
#if (LDBL_MAX_EXP >= 16384)
    return (long double)1e-2400L;
#elif (LDBL_MAX_EXP >= 1024)
    return (long double)1e-150L;
#else
    return d_internal_math_pow2_ldbl(-(LDBL_MAX_EXP / 2));
#endif
}

// d_internal_math_within_ldbl
//   whether each of the _count numbers at _x is a number, and within reach.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_math_within_ldbl(
    const long double* _x,
    int                _count
)
{
    int i = 0;

    for (i = 0; i < _count; ++i)
    {
        if (!( (_x[i] <= d_internal_math_reach_ldbl()) &&
               (_x[i] >= -d_internal_math_reach_ldbl()) ))
        {
            return false;
        }
    }

    return true;
}

// d_internal_math_coarse_ldbl
//   whether the _count numbers at _x, each within reach, are whole multiples,
// 2^16 at most, of one power of 2, as a grid's are: so a sum of 6 products of
// three such is exact as it is.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_math_coarse_ldbl(
    const long double* _x,
    int                _count
)
{
    long double most = 0.0L;
    int         i    = 0;

    for (i = 0; i < _count; ++i)
    {
        const long double size = (_x[i] < 0.0L) ? -_x[i] : _x[i];

        most = (size > most) ? size : most;
    }

    // 2^(P - 17) of it: what is added to that is rounded to such a multiple
    most = (most / LDBL_EPSILON) * 0.0000152587890625L;

    for (i = 0; i < _count; ++i)
    {
        if (((_x[i] + most) - most) != _x[i])
        {
            return false;
        }
    }

    return true;
}

// d_internal_math_near_of_ldbl
//   _p, which is exact.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_near_ldbl
d_internal_math_near_of_ldbl(
    struct dj_internal_math_pair_ldbl _p
)
{
    struct dj_internal_math_near_ldbl result = { { 0.0L, 0.0L }, 0.0L };

    result.value = _p;
    result.size  = (_p.high < 0.0L) ? -_p.high : _p.high;

    return result;
}

// d_internal_math_near_less_ldbl
//   _a - _b, two numbers, exactly.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_near_ldbl
d_internal_math_near_less_ldbl(
    long double _a,
    long double _b
)
{
    return d_internal_math_near_of_ldbl(d_internal_math_two_sum_ldbl(_a, -_b));
}

// d_internal_math_near_times_ldbl
//   _a _b, two numbers, exactly.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_near_ldbl
d_internal_math_near_times_ldbl(
    long double _a,
    long double _b
)
{
    return d_internal_math_near_of_ldbl(
        d_internal_math_product_exact_ldbl(_a, _b));
}

// d_internal_math_near_sum_ldbl
//   _a + _b, one step further off than the further of the two.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_near_ldbl
d_internal_math_near_sum_ldbl(
    struct dj_internal_math_near_ldbl _a,
    struct dj_internal_math_near_ldbl _b
)
{
    struct dj_internal_math_near_ldbl result = { { 0.0L, 0.0L }, 0.0L };

    result.value = d_internal_math_pair_sum_ldbl(_a.value, _b.value);
    result.size  = _a.size + _b.size;

    return result;
}

// d_internal_math_near_product_ldbl
//   _a _b, one step further off than the two together.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_near_ldbl
d_internal_math_near_product_ldbl(
    struct dj_internal_math_near_ldbl _a,
    struct dj_internal_math_near_ldbl _b
)
{
    struct dj_internal_math_near_ldbl result = { { 0.0L, 0.0L }, 0.0L };

    result.value = d_internal_math_pair_product_ldbl(_a.value, _b.value);
    result.size  = _a.size * _b.size;

    return result;
}

// d_internal_math_near_cross_ldbl
//   _a _d - _b _c, two steps further off than any two of them together.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_near_ldbl
d_internal_math_near_cross_ldbl(
    struct dj_internal_math_near_ldbl _a,
    struct dj_internal_math_near_ldbl _b,
    struct dj_internal_math_near_ldbl _c,
    struct dj_internal_math_near_ldbl _d
)
{
    struct dj_internal_math_near_ldbl less =
        d_internal_math_near_product_ldbl(_b, _c);

    less.value = d_internal_math_pair_negated_ldbl(less.value);

    return d_internal_math_near_sum_ldbl(
        d_internal_math_near_product_ldbl(_a, _d), less);
}

// d_internal_math_near_off_ldbl
//   how far off _v may be, _steps from what is exact.
D_CONSTEXPR_CPP14_INLINE long double
d_internal_math_near_off_ldbl(
    struct dj_internal_math_near_ldbl _v,
    long double                       _steps
)
{
    // 8 u^2, u half an epsilon
    return ((_steps * (2.0L * (LDBL_EPSILON * LDBL_EPSILON))) * _v.size) +
           d_internal_math_slack_ldbl();
}

// d_internal_math_near_sign_ldbl
//   the sign of _v, _steps from what is exact, as -1 or 1; or 0 where it cannot
// be told, and by D_CFG_MATH_LAST_PHASE at every call, or at none.
D_CONSTEXPR_CPP14_INLINE int
d_internal_math_near_sign_ldbl(
    struct dj_internal_math_near_ldbl _v,
    long double                       _steps
)
{
#if (D_CFG_MATH_LAST_PHASE == D_CFG_MATH_LAST_PHASE_ALWAYS)
    (void)_v;
    (void)_steps;

    return 0;
#else
    #if (D_CFG_MATH_LAST_PHASE == D_CFG_MATH_LAST_PHASE_NEVER)
    const long double off = 0.0L * _steps;
    #else
    const long double off = d_internal_math_near_off_ldbl(_v, _steps);
    #endif

    if (_v.value.high > off)
    {
        return 1;
    }

    return (_v.value.high < -off) ? -1 : 0;
#endif
}

// d_internal_math_near_same_ldbl
//   whether _a and _b, each of two numbers exactly, are the same; no where what
// is lost below the normal numbers may be all there is between them.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_math_near_same_ldbl(
    struct dj_internal_math_near_ldbl _a,
    struct dj_internal_math_near_ldbl _b
)
{
    return ( (_a.value.high == _b.value.high)  &&
             (_a.value.low == _b.value.low)    &&
             (_a.size > d_internal_math_slack_ldbl()) );
}

// d_internal_math_near_spare_ldbl
//   how far off _v may be in units of 2^-(P + 1) of itself, as
// d_internal_math_suffices_T asks it (big_functions.h, section 2); 2, which
// never suffices, where it may be anything.
D_CONSTEXPR_CPP14_INLINE long double
d_internal_math_near_spare_ldbl(
    struct dj_internal_math_near_ldbl _v,
    long double                       _steps
)
{
    const long double off  = d_internal_math_near_off_ldbl(_v, _steps);
    const long double size = (_v.value.high < 0.0L) ? -_v.value.high
                                                    : _v.value.high;

    // off by a quarter of itself, or not a number
    if (!((off * 4.0L) <= size))
    {
        return 2.0L;
    }

    return (off / size) * (4.0L / LDBL_EPSILON);
}

// d_internal_math_near_beside_ldbl
//   _x + _q, a number and a pair, and how far off it may be in *_spare, which
// says that of _q before, as above.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_pair_ldbl
d_internal_math_near_beside_ldbl(
    long double                       _x,
    struct dj_internal_math_pair_ldbl _q,
    long double*                      _spare
)
{
    struct dj_internal_math_near_ldbl v =
        d_internal_math_near_of_ldbl(_q);
    const long double lost = v.size * (*_spare * (0.25L * LDBL_EPSILON));

    v.value = d_internal_math_pair_sum_ldbl(
        d_internal_math_pair_of_ldbl(_x, 0.0L), _q);
    v.size  = v.size + ((_x < 0.0L) ? -_x : _x);

    {
        const long double off  = d_internal_math_near_off_ldbl(v, 1.0L) + lost;
        const long double size = (v.value.high < 0.0L) ? -v.value.high
                                                       : v.value.high;

        *_spare = ( (*_spare < 2.0L) &&
                    ((off * 4.0L) <= size) )
                      ? ((off / size) * (4.0L / LDBL_EPSILON)) : 2.0L;
    }

    return v.value;
}

// d_internal_math_near_quotient_ldbl
//   _u / _n, and how far off it may be in *_spare, as above, from how far off
// each of the two is; the quotient 0 where that is anything.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_pair_ldbl
d_internal_math_near_quotient_ldbl(
    struct dj_internal_math_near_ldbl _u,
    long double                       _u_spare,
    struct dj_internal_math_near_ldbl _n,
    long double                       _n_spare,
    long double*                      _spare
)
{
    // what the quotient itself adds: 16 u^2
    const long double own = 16.0L * LDBL_EPSILON;

    *_spare = 2.0L;

    if (!((_u_spare + _n_spare) < 1.0L))
    {
        return d_internal_math_pair_of_ldbl(0.0L, 0.0L);
    }

    *_spare = ((_u_spare + _n_spare) * 1.5L) + own;

    return d_internal_math_pair_quotient_ldbl(_u.value, _n.value);
}
"""

EXACT_SUM_TERMS = r"""

//==============================================================================
// 3.  A QUOTIENT OF TWO SUMS, ROUNDED ONCE
//==============================================================================
// The nearest value of a family to u / n, two sums of products: u and n each to
// 240 bits and more, and where their quotient lies within 2^-200 of itself of
// the midpoint m between two values, the sign of u - m n, which is a sum of
// products again (big_functions.h, section 1.6, for a sum of a few).

// 3.1    The terms
//------------------------------------------------------------------------------

// dj_internal_math_product_ldbl
//   struct: a term, the product of three factors, each finite.
struct dj_internal_math_product_ldbl
{
    long double factor[3];
};

// d_internal_math_sum_add_terms_ldbl
//   the _count terms at _term, each times _by 2^_scale, added to *_sum.
D_MATH_FN_COLD void
d_internal_math_sum_add_terms_ldbl(
    struct dj_internal_math_sum*                _sum,
    const struct dj_internal_math_product_ldbl* _term,
    int                                         _count,
    long double                                 _by,
    int                                         _scale
)
{
    int i = 0;

    for (i = 0; i < _count; ++i)
    {
        d_internal_math_sum_add_ldbl(_sum, _term[i].factor[0],
                                     _term[i].factor[1], _term[i].factor[2],
                                     _by, _scale);
    }

    return;
}

// d_internal_math_sum_of_terms_ldbl
//   the sum of the _count terms at _term, its value to 2^-_bits of itself.
D_MATH_FN_COLD struct dj_internal_math_sum
d_internal_math_sum_of_terms_ldbl(
    const struct dj_internal_math_product_ldbl* _term,
    int                                         _count,
    int                                         _bits
)
{
    struct dj_internal_math_sum sum = d_internal_math_sum_of_nothing();

    while (d_internal_math_sum_again(&sum, _bits))
    {
        d_internal_math_sum_add_terms_ldbl(&sum, _term, _count, 1.0L, 0);
    }

    return sum;
}

// dj_internal_math_halves_ldbl
//   struct: a midpoint, as the sum of part[0] 2^scale[0] and part[1]
// 2^scale[1].
struct dj_internal_math_halves_ldbl
{
    long double part[2];
    int         scale[2];
};
"""

EXACT_SUM_FAMILY = r"""
// 3.@N@    To @NAME@
//------------------------------------------------------------------------------

@WORK{@
// d_internal_math_@S@_alike
//   whether every number within _off of _x rounds to one value of the family,
// which is put in *_value: what one number tells of a family that is narrower;
// by D_CFG_MATH_LAST_PHASE at no call, or at any.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_math_@S@_alike(
    long double _x,
    long double _off,
    @T@*        _value
)
{
#if (D_CFG_MATH_LAST_PHASE == D_CFG_MATH_LAST_PHASE_ALWAYS)
    (void)_x;
    (void)_off;
    (void)_value;

    return false;
#else
    // with what the two sums here are rounded by
    const long double off  = _off + (((_x < 0.0L) ? -_x : _x) * LDBL_EPSILON);
    const @T@         from = (@T@)(_x - off);
    const @T@         to   = (@T@)(_x + off);

    *_value = from;

    return (from == to);
#endif
}
@}WORK@

// d_internal_math_@S@_halves
//   the midpoint between the two neighbours in _end, the second of them, or an
// infinity in its place, the further from 0: half of each, an infinity as the
// power of 2 after the largest finite value.
D_MATH_FN_COLD struct dj_internal_math_halves_ldbl
d_internal_math_@S@_halves(
    const @T@* _end
)
{
    struct dj_internal_math_halves_ldbl result = { { 0.0L, 0.0L }, { -1, -1 } };

    result.part[0] = (long double)_end[0];

    if ( (_end[1] <= @MAX@) &&
         (_end[1] >= -@MAX@) )
    {
        result.part[1] = (long double)_end[1];
    }
    else
    {
        // 2^(E - 1), which long double has whatever it is, and once as itself
        result.part[1]  = d_internal_math_pow2_ldbl(@EMAX@ - 1);
        result.scale[1] = 0;

        if (_end[1] < (@T@)0)
        {
            result.part[1] = -result.part[1];
        }
    }

    return result;
}

// d_internal_math_@S@_sum_quotient
//   what the _u_count terms at _u come to over what the _n_count at _n do,
// which is not 0, rounded once to the family, exactly.
D_MATH_FN_COLD @T@
d_internal_math_@S@_sum_quotient(
    const struct dj_internal_math_product_ldbl* _u,
    int                                         _u_count,
    const struct dj_internal_math_product_ldbl* _n,
    int                                         _n_count
)
{
    const struct dj_internal_math_sum u =
        d_internal_math_sum_of_terms_ldbl(_u, _u_count, 240);
    const struct dj_internal_math_sum n =
        d_internal_math_sum_of_terms_ldbl(_n, _n_count, 240);
    struct dj_internal_math_sum     left   = d_internal_math_sum_of_nothing();
    struct dj_internal_math_big_dbl middle = { { 0 }, 0, false };
    struct dj_internal_math_big_dbl q      = { { 0 }, 0, false };
    @T@                             end[2] = { (@T@)0, (@T@)0 };

    if (d_internal_math_sum_sign(&u) == 0)
    {
        return (@T@)0;
    }

    q = d_internal_math_big_div_dbl(d_internal_math_sum_value_dbl(&u),
                                    d_internal_math_sum_value_dbl(&n));

    if (!d_internal_math_@S@_big_ends(end, &middle, q))
    {
        return end[0];
    }

    {
        const struct dj_internal_math_halves_ldbl m =
            d_internal_math_@S@_halves(end);

        while (d_internal_math_sum_again(&left, 0))
        {
            d_internal_math_sum_add_terms_ldbl(&left, _u, _u_count, 1.0L, 0);
            d_internal_math_sum_add_terms_ldbl(&left, _n, _n_count, -m.part[0],
                                               m.scale[0]);
            d_internal_math_sum_add_terms_ldbl(&left, _n, _n_count, -m.part[1],
                                               m.scale[1]);
        }
    }

    return d_internal_math_@S@_big_chosen(
        end, middle,
        d_internal_math_sum_sign(&left) * d_internal_math_sum_sign(&n),
        q.negative);
}
"""

EXACT_SUM_TAIL = r"""

#endif  // DJINTERP_C_MATH_PRECISION_EXACT_SUM_H
"""


def exact_sum():
    lines = [
        "A sum of products with its exact sign, whatever its terms are and",
        "however many: what tells on which side of a line, or of a plane, a",
        "point lies; its value, and the quotient of two such sums rounded once.",
        "  GENERATED by scripts/gen_c_math_float.py: edit the generator, not this",
        "file.",
        "",
        "  The terms are added from the top down, 640 bits at a time, in whole",
        "numbers, until what they come to is more than all that is left of them",
        "could take away (section 1). It is the last phase of geometry/plane.h's",
        "and geometry/isect.h's functions: a sum in pairs, which carries how far",
        "off it may be (section 2), decides nearly every call before it, and",
        "gives the same answer.",
    ]
    text = banner("exact_sum.h", lines, "2026.12.31", "2026.12.31")
    text += "\n" + EXACT_SUM_HEAD + EXACT_SUM_LIMBS + EXACT_SUM_NEAR
    near = in_double(EXACT_SUM_NEAR[EXACT_SUM_NEAR.index("// 2.1    "):])
    text += where_narrow("\n" + near.replace("// 2.1    In double",
                                             "// 2.2    In double"))
    text += EXACT_SUM_TERMS
    for number, (suffix, ctype, prefix, prose) in enumerate(FAMILIES, 2):
        text += instantiate(EXACT_SUM_FAMILY.replace("@N@", str(number)),
                            suffix, ctype, prefix, prose)
    text += EXACT_SUM_TAIL
    return text
