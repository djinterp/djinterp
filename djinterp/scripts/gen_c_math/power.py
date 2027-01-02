"""gen_c_math.power - the text of power.h (S439).

One module of scripts/gen_c_math_float.py, which runs them all; see it."""

from .common import (FAMILIES, banner, instantiate, overload_section)
from .in_double import (kernels_in_double)
from .pow_d import (pow_d_swap)


# -----------------------------------------------------------------------------
# power.h
# -----------------------------------------------------------------------------
# As exponential.h's: kernels written once, in long double, on elementary.h's
# exact sums and products, and in double by the same text (S833), every family
# rounding once. The cube root and the
# hypotenuse are settled to the family's last bit, as elementary.h's square
# root is.

POWER_KERNELS = r"""
//==============================================================================
// 1.  THE KERNELS (long double and double)
//==============================================================================
// Every family's cube root and power are computed here: long double's in long
// double, and float's and double's by the same text in double, in the
// sections from 1.5 on, or in long double too where the target evaluates
// double wider (math_common.h, section 4.3; S833). The cube root: Newton's
// iteration to within that type's last place or two, rounded to the family,
// then the family's last bit settled exactly - by the sign of (t + h)^3 - m,
// t the candidate and t + h a midpoint beside it, from an approximation where
// its error bound decides it and otherwise from an exact sum. The cube root
// of a value of the family never lies on one of its midpoints - a midpoint
// has a bit past the family's precision, and its cube three times as many -
// so the sign is never 0, and the root is correctly rounded. The power: exp(y
// log x), the logarithm and the exponential carried in pairs to 18 bits and
// more past that type's precision, and the exact powers - the only ones that
// can lie on a midpoint - computed exactly. Nothing depends on its format
// beyond <float.h>: the text is the same for double's 53 bits, an x87's 64
// and a quad's 113.


// 1.1    The sign of a cube about a midpoint
//------------------------------------------------------------------------------
// (t + h)^3 - m = (t^3 - m) + 3t^2 h + 3t h^2 + h^3, for m in [1, 8), t near
// its cube root and h a power of 2 or its negation - half the family's gap
// above t or below it. t^2 is exact as a pair by Dekker's product, and t^3 as
// two more; c1, the first of them, lies within a factor of 2 of m, so c1 - m
// is exact (Sterbenz's lemma); h times any of them is exact. The terms summed
// in long double give the sign wherever the sum lies past its error bound;
// within it, every term is added exactly instead. The bound reaches past the
// sum only for a root within 2^(4 - P) ulp of a midpoint, P long double's
// precision.

// d_internal_math_cube_sign_exact_ldbl
//   the sign of (_t + _h)^3 - _m, from its twelve terms summed exactly.
D_CONSTEXPR_CPP14_INLINE int
d_internal_math_cube_sign_exact_ldbl(
    long double _m,
    long double _t,
    long double _h
)
{
    const struct dj_internal_math_pair_ldbl square =
        d_internal_math_product_exact_ldbl(_t, _t);
    // t^3 = t square.high + t square.low, each exactly
    const struct dj_internal_math_pair_ldbl c1 =
        d_internal_math_product_exact_ldbl(_t, square.high);
    const struct dj_internal_math_pair_ldbl c2 =
        d_internal_math_product_exact_ldbl(_t, square.low);
    // 3t^2 h = 3 (h square.high) + 3 (h square.low), and 3t h^2: each
    // tripled exactly as a pair, 2v + v
    const long double ha = _h * square.high;
    const long double hb = _h * square.low;
    const long double hh = _h * _h;
    const long double th = _t * hh;
    const struct dj_internal_math_pair_ldbl d1 =
        d_internal_math_two_sum_ldbl(ha + ha, ha);
    const struct dj_internal_math_pair_ldbl d2 =
        d_internal_math_two_sum_ldbl(hb + hb, hb);
    const struct dj_internal_math_pair_ldbl d3 =
        d_internal_math_two_sum_ldbl(th + th, th);
    struct dj_internal_math_expansion_ldbl sum = { { 0.0L }, 0 };

    sum = d_internal_math_expansion_grow_ldbl(sum, -_m);
    sum = d_internal_math_expansion_grow_ldbl(sum, c1.high);
    sum = d_internal_math_expansion_grow_ldbl(sum, c1.low);
    sum = d_internal_math_expansion_grow_ldbl(sum, c2.high);
    sum = d_internal_math_expansion_grow_ldbl(sum, c2.low);
    sum = d_internal_math_expansion_grow_ldbl(sum, d1.high);
    sum = d_internal_math_expansion_grow_ldbl(sum, d1.low);
    sum = d_internal_math_expansion_grow_ldbl(sum, d2.high);
    sum = d_internal_math_expansion_grow_ldbl(sum, d2.low);
    sum = d_internal_math_expansion_grow_ldbl(sum, d3.high);
    sum = d_internal_math_expansion_grow_ldbl(sum, d3.low);
    sum = d_internal_math_expansion_grow_ldbl(sum, hh * _h);

    if (sum.count == 0)
    {
        return 0;
    }

    return (sum.part[sum.count - 1] > 0.0L) ? 1 : -1;
}

// d_internal_math_cube_sign_ldbl
//   the sign of (_t + _h)^3 - _m: the terms summed in long double, by at most
// ten roundings, each off by at most half a last place of the terms'
// magnitudes summed, decide it where the sum lies past 16 such half places;
// the exact sum otherwise.
D_CONSTEXPR_CPP14_INLINE int
d_internal_math_cube_sign_ldbl(
    long double _m,
    long double _t,
    long double _h
)
{
    const struct dj_internal_math_pair_ldbl square =
        d_internal_math_product_exact_ldbl(_t, _t);
    const struct dj_internal_math_pair_ldbl c1 =
        d_internal_math_product_exact_ldbl(_t, square.high);
    const long double g   = c1.high - _m;
    const long double tb  = _t * square.low;
    const long double k   = _h * square.high;
    const long double hb  = _h * square.low;
    const long double th2 = (_t * _h) * _h;
    const long double h3  = (_h * _h) * _h;
    const long double sum = ((g + (3.0L * k)) +
                             ((c1.low + tb) + (3.0L * hb))) +
                            ((3.0L * th2) + h3);
    // the terms' magnitudes, summed with the factors of 3 they carry
    const long double abs_g = (g < 0.0L) ? -g : g;
    const long double abs_k = (k < 0.0L) ? -k : k;
    const long double abs_c = (c1.low < 0.0L) ? -c1.low : c1.low;
    const long double abs_t = (tb < 0.0L) ? -tb : tb;
    const long double abs_b = (hb < 0.0L) ? -hb : hb;
    const long double abs_s = (th2 < 0.0L) ? -th2 : th2;
    const long double abs_h = (h3 < 0.0L) ? -h3 : h3;
    const long double bound = ( abs_g + (3.0L * abs_k) + abs_c + abs_t +
                                (3.0L * abs_b) + (3.0L * abs_s) + abs_h ) *
                              (8.0L * LDBL_EPSILON);

    if (sum > bound)
    {
        return 1;
    }

    if (sum < -bound)
    {
        return -1;
    }

    return d_internal_math_cube_sign_exact_ldbl(_m, _t, _h);
}

// 1.2    The cube root's approximation
//------------------------------------------------------------------------------

// d_internal_math_cbrt_newton_ldbl
//   cbrt(_m), _m in [1, 8), to within a long double's last place or two: a
// quadratic within 1.6% of it, then four steps of Newton's iteration, or five
// past 64 bits, each squaring the relative error - past the format's precision.
D_CONSTEXPR_CPP14_INLINE long double
d_internal_math_cbrt_newton_ldbl(
    long double _m
)
{
    const int   steps = (LDBL_MANT_DIG > 64) ? 5 : 4;
    long double root  = 0.7625L + (_m * (0.2681L - (_m * 0.01467L)));
    int         i     = 0;

    for (i = 0; i < steps; ++i)
    {
        root = root - ((((root * root) * root) - _m) /
                       ((3.0L * root) * root));
    }

    return root;
}

// 1.3    Exact powers
//------------------------------------------------------------------------------
// x^y can be exact, or lie on a family's midpoint where no approximation can
// round it, only for x a power of 2 - 2^(e y), e y exact - or for y = n /
// 2^k past 1, x a perfect 2^k-th power: then x^y = r^n, r = x^(1/2^k), every
// square root exact. With r = m 2^e as the logarithm has it (exponential.h),
// r^n = m^n 2^(e n), and m^n lies within 2^(n/2) of 1, far from both ends
// of the range. A family's midpoint needs at most one bit past long
// double's precision, and m^(n-1) fewer bits than m^n, so m^(n-1) is then a
// long double, and m^n = m^(n-1) m is exact as a pair by Dekker's product:
// (y + y_lo) 2^k as the exponential has it, for the family's one rounding,
// into the subnormals included. k is at most 6: the 2^k-th power of an odd
// number past 1 has 2^k log2(3) bits, more than 113 from k = 7. Below 1, y =
// n / 2^k gives r^n with fewer bits than x, never on a midpoint; a negative
// y, 1 / r^|n|, is exact only for a power of 2.

// d_internal_math_is_integer_ldbl
//   whether _v is an integer: past 2^(P - 1) every long double is, and below
// it adding 2^(P - 1) and taking it away again rounds _v to one. NaN is
// none, decided before any arithmetic, which would yield a NaN: no constant
// expression under Clang.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_math_is_integer_ldbl(
    long double _v
)
{
    const long double big = 1.0L / LDBL_EPSILON;  // 2^(P - 1)
    const long double a   = (_v < 0.0L) ? -_v : _v;

    if (_v != _v)
    {
        return false;
    }

    if (a >= big)
    {
        return true;
    }

    return (((a + big) - big) == a);
}

// d_internal_math_is_odd_ldbl
//   whether _v is an odd integer: none is past 2^P.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_math_is_odd_ldbl(
    long double _v
)
{
    const long double a = (_v < 0.0L) ? -_v : _v;

    if (a >= (2.0L / LDBL_EPSILON))
    {
        return false;
    }

    return ( d_internal_math_is_integer_ldbl(a) &&
             !d_internal_math_is_integer_ldbl(a / 2.0L) );
}

// dj_internal_math_exact_power_ldbl
//   struct: whether x^y is exact, and if so x^y as (y + y_lo) 2^k.
struct dj_internal_math_exact_power_ldbl
{
    bool                                 exact;
    struct dj_internal_math_exp_split_ldbl value;
};

// d_internal_math_exact_power_of_ldbl
//   _a^_y exactly, as (y + y_lo) 2^k, where the section finds it so: _a
// positive and neither 1 nor a power of 2, _y past 1. Otherwise exact is
// false.
D_MATH_FN_KERNEL struct dj_internal_math_exact_power_ldbl
d_internal_math_exact_power_of_ldbl(
    long double _a,
    long double _y
)
{
    struct dj_internal_math_exact_power_ldbl result =
        { false, { 1.0L, 0.0L, 0 } };
    long double root = _a;
    long double n    = _y;
    long double i    = 0.0L;
    int         k    = 0;

    if (!(_y > 1.0L))
    {
        return result;
    }

    // y = n / 2^k, n an integer
    while ( (k < 6) &&
            !d_internal_math_is_integer_ldbl(n) )
    {
        n += n;
        ++k;
    }

    if (!d_internal_math_is_integer_ldbl(n))
    {
        return result;
    }

    // r = a^(1/2^k): k square roots, each exact or none is
    while (k > 0)
    {
        const long double c = d_math_sqrt_c_ldbl(root);
        const struct dj_internal_math_pair_ldbl square =
            d_internal_math_product_exact_ldbl(c, c);

        if ( (square.high != root) ||
             (square.low != 0.0L) )
        {
            return result;
        }

        root = c;
        --k;
    }

    {
        // r = m 2^e: m^n = m^(n-1) m, each power below it exact; each has a
        // bit more than the last - m is no power of 2 - so that some 113
        // steps at most are taken
        const struct dj_internal_math_log_arg_ldbl r =
            d_internal_math_log_arg_of_ldbl(root);
        long double power = r.m;

        if (r.m == 1.0L)
        {
            return result;
        }

        for (i = 1.0L; i < n; i += 1.0L)
        {
            const struct dj_internal_math_pair_ldbl p =
                d_internal_math_product_exact_ldbl(power, r.m);

            if ((i + 1.0L) >= n)
            {
                // m^n = M 2^j, M in [1/sqrt(2), sqrt(2)]: y = M, k = e n + j
                const struct dj_internal_math_log_arg_ldbl top =
                    d_internal_math_log_arg_of_ldbl(p.high);

                result.exact      = true;
                result.value.y    = top.m;
                result.value.y_lo = p.low *
                                    d_internal_math_pow2_ldbl(-top.exponent);
                result.value.k    = ((int)n * r.exponent) + top.exponent;

                return result;
            }

            if (p.low != 0.0L)
            {
                return result;
            }

            power = p.high;
        }
    }

    return result;
}

// 1.4    The root of a sum of two squares
//------------------------------------------------------------------------------
// hypot(a, b) is settled as the cube root is (section 1.1): by the sign of
// (t + h)^2 - (a^2 + b^2), t the candidate and t + h a midpoint beside it.
// a, b, t and h scaled by one power of 2 - a into [1, 2), b then no less
// than 2^-(P' + 2), P' the family's precision - every term is exact: the
// squares as pairs by Dekker's product, 2th and h^2 since h is a power of 2.
// The terms summed in long double give the sign wherever the sum lies past
// its error bound; within it, they are added exactly instead. The sign is 0
// only where the root lies on the midpoint, as a Pythagorean triple can put
// it: a^2 + b^2 is then the midpoint's square exactly.

// d_internal_math_scale_ldbl
//   _v 2^_e, by two powers of 2 of half _e each: exact where the result and
// the first product are normal, for |_e| up to 2 (LDBL_MAX_EXP - 1).
D_CONSTEXPR_CPP14_INLINE long double
d_internal_math_scale_ldbl(
    long double _v,
    int         _e
)
{
    return (_v * d_internal_math_pow2_ldbl(_e / 2)) *
           d_internal_math_pow2_ldbl(_e - (_e / 2));
}

// d_internal_math_hypot_root_ldbl
//   sqrt(_v), _v in [1, 8], to within a long double's last place or two: a
// quadratic within 1.7% of it, then as many steps of Newton's iteration, each
// of which squares the relative error and halves it, as the format's 53 bits, 64
// or 113 ask.
D_CONSTEXPR_CPP14_INLINE long double
d_internal_math_hypot_root_ldbl(
    long double _v
)
{
    const int   steps =
        (LDBL_MANT_DIG > 64) ? 5 : ((LDBL_MANT_DIG > 53) ? 4 : 3);
    long double root  = 0.5998L + (_v * (0.437L - (_v * 0.0205L)));
    int         i     = 0;

    for (i = 0; i < steps; ++i)
    {
        root = 0.5L * (root + (_v / root));
    }

    return root;
}

// d_internal_math_hypot_sign_exact_ldbl
//   the sign of (_t + _h)^2 - (a^2 + b^2), _a2 and _b2 the squares as
// Dekker's pairs, from its eight terms summed exactly.
D_CONSTEXPR_CPP14_INLINE int
d_internal_math_hypot_sign_exact_ldbl(
    struct dj_internal_math_pair_ldbl _a2,
    struct dj_internal_math_pair_ldbl _b2,
    long double                     _t,
    long double                     _h
)
{
    const struct dj_internal_math_pair_ldbl t2 =
        d_internal_math_product_exact_ldbl(_t, _t);
    struct dj_internal_math_expansion_ldbl sum = { { 0.0L }, 0 };

    sum = d_internal_math_expansion_grow_ldbl(sum, -_a2.high);
    sum = d_internal_math_expansion_grow_ldbl(sum, -_a2.low);
    sum = d_internal_math_expansion_grow_ldbl(sum, -_b2.high);
    sum = d_internal_math_expansion_grow_ldbl(sum, -_b2.low);
    sum = d_internal_math_expansion_grow_ldbl(sum, t2.high);
    sum = d_internal_math_expansion_grow_ldbl(sum, t2.low);
    sum = d_internal_math_expansion_grow_ldbl(sum, (2.0L * _t) * _h);
    sum = d_internal_math_expansion_grow_ldbl(sum, _h * _h);

    if (sum.count == 0)
    {
        return 0;
    }

    return (sum.part[sum.count - 1] > 0.0L) ? 1 : -1;
}

// d_internal_math_hypot_sign_ldbl
//   the sign of (_t + _h)^2 - (a^2 + b^2), _a2 and _b2 the squares as
// Dekker's pairs, for a in [1, 2), b in [2^-(P' + 2), a] and _h a power of
// 2 or its negation: the terms summed in long double, by seven roundings,
// each off by at most half a last place of the terms' magnitudes summed -
// t^2 and a^2 counted by their difference, which cancels - decide it where
// the sum lies past 16 such half places; the exact sum otherwise.
D_CONSTEXPR_CPP14_INLINE int
d_internal_math_hypot_sign_ldbl(
    struct dj_internal_math_pair_ldbl _a2,
    struct dj_internal_math_pair_ldbl _b2,
    long double                     _t,
    long double                     _h
)
{
    const struct dj_internal_math_pair_ldbl t2 =
        d_internal_math_product_exact_ldbl(_t, _t);
    const long double g   = t2.high - _a2.high;
    const long double th  = (2.0L * _t) * _h;
    const long double hh  = _h * _h;
    const long double sum = ((g - _b2.high) + (th + hh)) +
                            ((t2.low - _a2.low) - _b2.low);
    // the terms' magnitudes, t^2 - a^2 as g
    const long double abs_g  = (g < 0.0L) ? -g : g;
    const long double abs_th = (th < 0.0L) ? -th : th;
    const long double abs_tl = (t2.low < 0.0L) ? -t2.low : t2.low;
    const long double abs_al = (_a2.low < 0.0L) ? -_a2.low : _a2.low;
    const long double abs_bl = (_b2.low < 0.0L) ? -_b2.low : _b2.low;
    const long double bound  = ( abs_g + _b2.high + abs_th + hh + abs_tl +
                                 abs_al + abs_bl ) *
                               (8.0L * LDBL_EPSILON);

    if (sum > bound)
    {
        return 1;
    }

    if (sum < -bound)
    {
        return -1;
    }

    return d_internal_math_hypot_sign_exact_ldbl(_a2, _b2, _t, _h);
}
"""

POWER_TEMPLATE = r"""
//==============================================================================
// @SECTION@.  THE @UPPER@ FAMILY (_@S@)
//==============================================================================


// @SECTION@.1    Internal helpers
//------------------------------------------------------------------------------

// d_internal_math_@S@_cbrt_unit
//   the correctly rounded cube root of _m in [1, 8): Newton's (section 1.2),
// rounded to the family, then the last bit settled - up while the root lies
// past the midpoint above, down while it lies short of the one below, the gap
// below a power of 2 being half the gap above.
D_CONSTEXPR_CPP14_INLINE @T@
d_internal_math_@S@_cbrt_unit(
    @T@ _m
)
{
    const long double m = (long double)_m;
    @T@ root = (@T@)d_internal_math_cbrt_newton_ldbl(m);
    int tries = 0;

    for (tries = 0; tries < 3; ++tries)
    {
        const struct dj_internal_math_@S@_binade b =
            d_internal_math_@S@_binade_of(root);
        // half the gap above root, and half the gap below it
        const long double above = (long double)(b.power * @EPS@) / 2.0L;
        const long double below = (root == b.power) ? (above / 2.0L)
                                                    : above;

        if (d_internal_math_cube_sign_ldbl(m, (long double)root, above) < 0)
        {
            root = d_math_@S@_next_up(root);
        }
        else if (d_internal_math_cube_sign_ldbl(m,
                                              (long double)root,
                                              -below) > 0)
        {
            root = d_math_@S@_next_down(root);
        }
        else
        {
            break;
        }
    }

    return root;
}

// d_internal_math_@S@_hypot_settle
//   the correctly rounded root of (_a^2 + _b^2) 2^(-2 _s), _a and _b the
// larger and the smaller scaled by 2^_s so that _a lies in [1, 2), from the
// candidate _t, a value of the family within a few last places of the root:
// up while the root lies past the midpoint above t, down while it lies
// short of the one below - half the family's last place at t, the
// subnormals' spacing below the normal range, and below a power of 2 half
// of it - and on a midpoint to the even neighbour (section 1.4). +inf on
// or past the largest finite value's midpoint above.
D_CONSTEXPR_CPP14_INLINE @T@
d_internal_math_@S@_hypot_settle(
    long double _a,
    long double _b,
    long double _t,
    int         _s
)
{
    const struct dj_internal_math_pair_ldbl a2 =
        d_internal_math_product_exact_ldbl(_a, _a);
    const struct dj_internal_math_pair_ldbl b2 =
        d_internal_math_product_exact_ldbl(_b, _b);
    @T@ t = (@T@)_t;
    int tries = 0;

    for (tries = 0; tries < 4; ++tries)
    {
        // t scaled lies in [1/2, 4): its binade 2^et, et = k - s, and below
        // the normal range the least normal one, whose last place is the
        // subnormals' spacing: half that last place, and half the one below
        // t, scaled by 2^_s
        const long double ts    = d_internal_math_scale_ldbl((long double)t, _s);
        const int         k     = (ts >= 2.0L) ? 1 : ((ts >= 1.0L) ? 0 : -1);
        const int         et    = k - _s;
        const int         least = @EMIN@ - 1;
        const int         place = ((et < least) ? least : et) - @P@;
        const long double up    = d_internal_math_pow2_ldbl(place + _s);
        const long double down  =
            ( (et > least) &&
              (ts == d_internal_math_pow2_ldbl(k)) ) ? (up / 2.0L) : up;
        // t over its last place, an integer whose parity is t's last bit
        const bool odd   = d_internal_math_is_odd_ldbl(ts / (up + up));
        const int  above = d_internal_math_hypot_sign_ldbl(a2, b2, ts, up);

        if ( (above < 0) ||
             ( (above == 0) && odd ) )
        {
            // past the midpoint above, or on it from an odd t
            if (t == @MAX@)
            {
                return d_internal_math_@S@_infinity();
            }

            t = d_math_@S@_next_up(t);

            if (above == 0)
            {
                break;
            }
        }
        else if (above == 0)
        {
            break;
        }
        else
        {
            const int below =
                d_internal_math_hypot_sign_ldbl(a2, b2, ts, -down);

            if ( (below > 0) ||
                 ( (below == 0) && odd ) )
            {
                // short of the midpoint below, or on it from an odd t
                t = d_math_@S@_next_down(t);

                if (below == 0)
                {
                    break;
                }
            }
            else
            {
                break;
            }
        }
    }

    return t;
}

// @SECTION@.2    Cube root
//------------------------------------------------------------------------------
// cbrt_c is the correctly rounded cube root in pure arithmetic, a constant
// expression from C++14: |x| = m 2^(3q) with m in [1, 8), exactly, the root
// of m settled to the family's last bit (section @SECTION@.1) and scaled by
// 2^q. It is odd; the zeros, the infinities and NaN are their own. cbrt is the
// C library's, which need not be correctly rounded; C++ has it from C++11,
// and before, cbrt is cbrt_c.

D_CONSTEXPR_CPP14_INLINE @T@
d_math_@S@_cbrt_c(
    @T@ _x
)
{
    // NaN, the zeros and the infinities are their own cube roots
    if ( (_x != _x) ||
         (_x == (@T@)0) ||
         (_x > @MAX@) ||
         (_x < -@MAX@) )
    {
        return _x;
    }

    {
        const bool negative = (_x < (@T@)0);
        const @T@ a = negative ? -_x : _x;
        // a subnormal is first scaled into the normal range, by a cube
        const int lift = (a < @MIN@) ? (3 * ((@P@ + 2) / 3)) : 0;
        const @T@ value =
            (lift > 0) ? (a * d_internal_math_@S@_pow2(lift)) : a;
        // value = M 2^E with M in [1, 2), and E = 3q + j with j in 0 to 2
        const struct dj_internal_math_@S@_binade b =
            d_internal_math_@S@_binade_of(value);
        const int q = (b.exponent >= 0) ? (b.exponent / 3)
                                        : -((2 - b.exponent) / 3);
        const @T@ m =
            (value / b.power) * d_internal_math_@S@_pow2(b.exponent - (3 * q));
        // the root of m, in [1, 2], times 2^q: a normal value, exactly
        const @T@ root =
            d_internal_math_@S@_cbrt_unit(m) *
            d_internal_math_@S@_pow2(q - (lift / 3));

        if (negative)
        {
            return -root;
        }

        return root;
    }
}

D_INLINE @T@
d_math_@S@_cbrt(
    @T@ _x
)
{
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    return std::cbrt(_x);
#elif defined(__cplusplus)
    // C++ before C++11 has no cbrt: the pure-arithmetic form serves
    return d_math_@S@_cbrt_c(_x);
#else
    return @CCBRT@(_x);
#endif
}

// @SECTION@.3    Power
//------------------------------------------------------------------------------
// pow_c is x^y in pure arithmetic, a constant expression from C++14, correctly
// rounded: exp(y log x), the logarithm, its product with y and the exponential
// as pairs (exponential.h's sections 1.6 and 1.7), and worked out again in 256
// bits where the pair cannot tell which of two values is the nearer (S816). The
// results that can lie midway between two are computed exactly (section 1.3): a
// power of 2 to any y,
// as 2^(e y); and for y past 1, an integer power or a root's, as a pair.
// x^1 is x, x^(1/2) sqrt_c's, and x^-1 the quotient 1/m and its remainder,
// both exact, scaled by 2^-e. The rest is C's (Annex F): x^+-0 = 1 and 1^y =
// 1 for any x and y, NaN too; NaN otherwise gives NaN; a negative x has a
// power only for an integer y, negative for an odd one, and NaN otherwise;
// +-0 and +-inf go by y's sign, keeping their own only for an odd y; |x| = 1
// to +-inf gives 1, and |x| below or past 1 to +-inf gives +0 or +inf. pow
// is the C library's.

D_CONSTEXPR_CPP14_INLINE @T@
d_math_@S@_pow_c(
    @T@ _x,
    @T@ _y
)
{
    const long double y   = (long double)_y;
    const bool        odd = d_internal_math_is_odd_ldbl(y);
    const @T@ inf = d_internal_math_@S@_infinity();

    // x^+-0 = 1 and 1^y = 1, NaN or not
    if ( (_y == (@T@)0) ||
         (_x == (@T@)1) )
    {
        return (@T@)1;
    }

    // NaN otherwise gives NaN: the argument itself, as atan2_c's, since
    // Clang's constant evaluation takes no arithmetic that yields a NaN
    if (_x != _x)
    {
        return _x;
    }

    if (_y != _y)
    {
        return _y;
    }

    // the zeros: +-inf by a negative y and +-0 by a positive one, the sign
    // kept only by an odd y
    if (_x == (@T@)0)
    {
        const bool minus = odd && d_internal_math_@S@_negative(_x);

        if (_y < (@T@)0)
        {
            return minus ? -inf : inf;
        }

        return minus ? -(@T@)0 : (@T@)0;
    }

    // y infinite: 1 for |x| = 1, else +0 or +inf as |x|^y tends
    if ( (_y > @MAX@) ||
         (_y < -@MAX@) )
    {
        const @T@ a = (_x < (@T@)0) ? -_x : _x;

        if (a == (@T@)1)
        {
            return (@T@)1;
        }

        if ((a < (@T@)1) == (_y > (@T@)0))
        {
            return (@T@)0;
        }

        return inf;
    }

    // x infinite: +0 by a negative y and +inf by a positive one, -inf's sign
    // kept only by an odd y
    if ( (_x > @MAX@) ||
         (_x < -@MAX@) )
    {
        const bool minus = odd && (_x < (@T@)0);

        if (_y < (@T@)0)
        {
            return minus ? -(@T@)0 : (@T@)0;
        }

        return minus ? -inf : inf;
    }

    // a negative x has a power only for an integer y
    if ( (_x < (@T@)0) &&
         !d_internal_math_is_integer_ldbl(y) )
    {
        return d_internal_math_@S@_nan();
    }

    {
        const @T@ at = (_x < (@T@)0) ? -_x : _x;
        const long double a = (long double)at;
        // |x| = m 2^e, m in [1/sqrt(2), sqrt(2)], exactly
        const struct dj_internal_math_log_arg_ldbl arg =
            d_internal_math_@S@_log_arg_of(at);
        // 2^v is +inf from v = top and below half the least subnormal from
        // v = bottom; past reach, either way, in v or in log's units
        const long double top    = (long double)(@EMAX@ + 1);
        const long double bottom = (long double)(@EMIN@ - 2 - @P@);
        const long double reach  = top - bottom;
        @T@ r = (@T@)0;

        if (a == 1.0L)
        {
            // (-1)^y, y an integer
            r = (@T@)1;
        }
        else if (_y == (@T@)1)
        {
            r = at;
        }
        else if (_y == (@T@)0.5)
        {
            r = d_math_@S@_sqrt_c(at);
        }
        else if (arg.m == 1.0L)
        {
            // a power of 2: 2^(e y), e y exact
            const long double e = (long double)arg.exponent;

            if ( (y > reach) ||
                 (y < -reach) )
            {
                r = ((e > 0.0L) == (y > 0.0L)) ? inf : (@T@)0;
            }
            else
            {
                const struct dj_internal_math_pair_ldbl v =
                    d_internal_math_product_exact_ldbl(e, y);

                if (v.high > top)
                {
                    r = inf;
                }
                else if (v.high < bottom)
                {
                    r = (@T@)0;
                }
                else
                {
                    r = d_internal_math_@S@_exp_settled(
                        d_internal_math_exp2_pair_split_of_ldbl(v),
                        D_INTERNAL_MATH_BIG_POW, a, y);
                }
            }
        }
        else if (_y == (@T@)-1)
        {
            // 1/x = (1/m) 2^-e, 1/m in [1/sqrt(2), sqrt(2)]: the quotient
            // and its remainder, both exact
            const long double quotient = 1.0L / arg.m;
            const struct dj_internal_math_pair_ldbl p =
                d_internal_math_product_exact_ldbl(quotient, arg.m);
            struct dj_internal_math_exp_split_ldbl split = { 1.0L, 0.0L, 0 };

            split.y    = quotient;
            split.y_lo = ((1.0L - p.high) - p.low) / arg.m;
            split.k    = -arg.exponent;
            r          = d_internal_math_@S@_exp_settled(
                split, D_INTERNAL_MATH_BIG_POW, a, y);
        }
        else
        {
            const struct dj_internal_math_exact_power_ldbl exact =
                d_internal_math_exact_power_of_ldbl(a, y);

            if (exact.exact)
            {
                r = d_internal_math_@S@_exp_scale(exact.value);
            }
            else
            {
                // exp(y log x), y log x as a pair: past the reach, a zero or
                // an infinity by its sign, which keeps the product finite
                const struct dj_internal_math_pair_ldbl l =
                    d_internal_math_log_accurate_of_ldbl(arg.exponent, arg.m);
                const long double size = (l.high < 0.0L) ? -l.high : l.high;

                if ( (y > (reach / size)) ||
                     (y < -(reach / size)) )
                {
                    r = ((l.high > 0.0L) == (y > 0.0L)) ? inf : (@T@)0;
                }
                else
                {
                    const struct dj_internal_math_pair_ldbl yl =
                        d_internal_math_product_exact_ldbl(y, l.high);
                    const struct dj_internal_math_pair_ldbl w =
                        d_internal_math_two_sum_ldbl(yl.high,
                                                   yl.low + (y * l.low));

                    // as exp_c: well past the largest finite result, and
                    // well below half the least subnormal
                    if (w.high > (top * 0.6932L))
                    {
                        r = inf;
                    }
                    else if (w.high < (bottom * 0.6932L))
                    {
                        r = (@T@)0;
                    }
                    else
                    {
                        r = d_internal_math_@S@_exp_settled(
                            d_internal_math_exp_pair_split_of_ldbl(w),
                            D_INTERNAL_MATH_BIG_POW, a, y);
                    }
                }
            }
        }

        if ( (_x < (@T@)0) &&
             odd )
        {
            return -r;
        }

        return r;
    }
}

D_INLINE @T@
d_math_@S@_pow(
    @T@ _x,
    @T@ _y
)
{
#ifdef __cplusplus
    return std::pow(_x, _y);
#else
    return @CPOW@(_x, _y);
#endif
}

// @SECTION@.4    Hypotenuse
//------------------------------------------------------------------------------
// hypot_c is sqrt(x^2 + y^2) correctly rounded, in pure arithmetic, a
// constant expression from C++14, and with no overflow or underflow on the
// way: |x| and |y| scaled by one power of 2, the larger into [1, 2), the
// root of their squares' sum taken in long double, put on the family's
// values, and its last bit settled exactly (sections @SECTION@.1 and 1.8) -
// on the subnormals' spacing below the normal range, so that a result there
// is rounded once, and on a midpoint, where a Pythagorean triple can put it,
// to even. Where the smaller lies below 2^-(P + 2) of the larger it moves
// the root by less than a quarter of the larger's last place, and the result
// is the larger. The rest is C's (Annex F): an infinity gives +inf, the
// other NaN or not; NaN otherwise gives NaN; hypot(x, +-0) is |x|. hypot is
// the C library's; C++ has it from C++11, and before, hypot is hypot_c.

D_CONSTEXPR_CPP14_INLINE @T@
d_math_@S@_hypot_c(
    @T@ _x,
    @T@ _y
)
{
    // an infinity gives +inf, the other NaN or not
    if ( (_x > @MAX@)  ||
         (_x < -@MAX@) ||
         (_y > @MAX@)  ||
         (_y < -@MAX@) )
    {
        return d_internal_math_@S@_infinity();
    }

    // NaN otherwise gives NaN: the argument itself, as in pow_c
    if (_x != _x)
    {
        return _x;
    }

    if (_y != _y)
    {
        return _y;
    }

    {
        const @T@ ax = (_x < (@T@)0) ? -_x : _x;
        const @T@ ay = (_y < (@T@)0) ? -_y : _y;
        const @T@ a  = (ax < ay) ? ay : ax;
        const @T@ b  = (ax < ay) ? ax : ay;

        // hypot(x, +-0) is |x|, and +0 for either zero
        if (b == (@T@)0)
        {
            return a + (@T@)0;
        }

        {
            // a = M 2^E, M in [1, 2), a subnormal lifted into the normal
            // range first; 2^s takes a into [1, 2), and b with it, exactly
            const int lift = (a < @MIN@) ? @P@ : 0;
            const struct dj_internal_math_@S@_binade e =
                d_internal_math_@S@_binade_of(
                    (lift > 0) ? (a * d_internal_math_@S@_pow2(lift)) : a);
            const int s = lift - e.exponent;
            const long double sa = d_internal_math_scale_ldbl((long double)a, s);
            const long double sb = d_internal_math_scale_ldbl((long double)b, s);

            // b below 2^-(P + 2) of a: the root is a
            if (sb < d_internal_math_pow2_ldbl(-(@P@ + 2)))
            {
                return a;
            }

            {
                // the root to within a long double's last place or two, put
                // on the family's values - the largest at most, which only
                // a in the top binade can pass
                const long double root =
                    d_internal_math_hypot_root_ldbl((sa * sa) + (sb * sb));
                const bool top =
                    ( ((e.exponent - lift) == (@EMAX@ - 1)) &&
                      (root >= d_internal_math_scale_ldbl((long double)@MAX@,
                                                        s)) );
                const @T@ t =
                    top ? @MAX@
                        : (@T@)d_internal_math_scale_ldbl(root, -s);

                return d_internal_math_@S@_hypot_settle(
                    sa, sb, (long double)t, s);
            }
        }
    }
}

D_INLINE @T@
d_math_@S@_hypot(
    @T@ _x,
    @T@ _y
)
{
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    return std::hypot(_x, _y);
#elif defined(__cplusplus)
    // C++ before C++11 has no hypot: the pure-arithmetic form serves
    return d_math_@S@_hypot_c(_x, _y);
#else
    return @CHYPOT@(_x, _y);
#endif
}
"""

POWER_HEAD = r"""
/*
TABLE OF CONTENTS
=================
1.  THE KERNELS (long double and double)
    ------------------------------------
    1.  The sign of a cube about a midpoint
    2.  The cube root's approximation
    3.  Exact powers
    4.  The root of a sum of two squares
    5.  The sign of a cube about a midpoint, in double
    6.  The cube root's approximation, in double
    7.  Exact powers, in double
    8.  The root of a sum of two squares, in double
2.  THE FLOAT FAMILY (_f)
    ---------------------
    1.  Internal helpers
    2.  Cube root
    3.  Power
    4.  Hypotenuse
3.  THE DOUBLE FAMILY (_d)
    ----------------------
    1.  Internal helpers
    2.  Cube root
    3.  Power
    4.  Hypotenuse
4.  THE LONG DOUBLE FAMILY (_ld)
    ----------------------------
    1.  Internal helpers
    2.  Cube root
    3.  Power
    4.  Hypotenuse
5.  ONE NAME FOR EVERY FAMILY (C++)
    -------------------------------
*/

#ifndef DJINTERP_C_MATH_REAL_POWER_H
#define DJINTERP_C_MATH_REAL_POWER_H 1

// std
#ifdef __cplusplus
    #include <cmath>         // std::cbrt, std::pow, std::hypot
#endif  // __cplusplus
#include <float.h>           // FLT_MAX ... LDBL_MAX, LDBL_EPSILON
#include <math.h>            // cbrtf ... hypotl
// djinterp
#include "./big_functions.h" // D_INTERNAL_MATH_BIG_POW
#include "./elementary.h"    // d_internal_math_two_sum_ldbl,
                             // _product_exact_ldbl
#include "./exponential.h"   // d_internal_math_exp_scale_*, _log_arg_of_*
#include "./float_order.h"   // d_internal_math_binade_of_*,
                             // _negative_*, d_math_next_up_*
#include "./math_common.h"   // D_CONSTEXPR_CPP14_INLINE
"""

POWER_TAIL = r"""

#endif  // DJINTERP_C_MATH_REAL_POWER_H
"""

POWER_OVERLOADS = [
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_math_cbrt_c_dbl", [("@T@", "_x")]),
    ("D_INLINE", "@T@", "d_math_cbrt_dbl", [("@T@", "_x")]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_math_pow_c_dbl", [("@T@", "_x"), ("@T@", "_y")]),
    ("D_INLINE", "@T@", "d_math_pow_dbl", [("@T@", "_x"), ("@T@", "_y")]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_math_hypot_c_dbl", [("@T@", "_x"), ("@T@", "_y")]),
    ("D_INLINE", "@T@", "d_math_hypot_dbl", [("@T@", "_x"), ("@T@", "_y")]),
]


def power():
    lines = [
        "Powers and roots: the C core's cube root, power and hypotenuse, for",
        "float, double and long double.",
        "  GENERATED by scripts/gen_c_math_float.py from one text for the three",
        "families: edit the generator, not this file.",
        "",
        "  Each function has one name and two bodies, as in elementary.h. The",
        "pure one is pure arithmetic, so the same text is a constant expression",
        "from C++14; the library one calls the C library (std:: in C++), fast at",
        "run time. cbrt_c is correctly rounded, as elementary.h's sqrt_c is:",
        "Newton's iteration, in double for float and double and in long double",
        "for long double (S833), then the family's last bit settled exactly. The",
        "library's cube root need not be - glibc's differs from it at about half",
        "of all doubles - and C++ before C++11 has none, so that there cbrt's",
        "library body is cbrt_c. The float and long double families' pow_c is",
        "exp(y log x) carried some 18 bits past double or long double, the exact",
        "powers - integer powers, roots' powers, powers of 2 - computed exactly,",
        "and worked out again in 256 bits where that leaves in doubt which of two",
        "values is the nearer (precision/big_functions.h, S816): correctly",
        "rounded. The double family's is correctly rounded in double arithmetic",
        "alone, on log's and exp's phases, each with a proven bound, but for",
        "pow's hardest cases, which no search has found (section 3.3, S638); its",
        "library pow is that one (ruling 12, S640), but where D_CFG_MATH_LIBRARY",
        "is 1 or double is evaluated wider than double, where it is the C",
        "library's. hypot_c is correctly rounded, as cbrt_c is: the root of the",
        "squares' sum in the same type, its last bit settled by an exact sum,",
        "with no overflow or underflow on the way; C++ before C++11 has no hypot",
        "either.",
    ]
    text = banner("power.h", lines, "2026.10.10", "2026.12.03")
    text += "\n" + POWER_HEAD
    text += POWER_KERNELS
    text += kernels_in_double(POWER_KERNELS, 4)
    for i, (suffix, ctype, prefix, prose) in enumerate(FAMILIES):
        upper = prose.upper()
        body = POWER_TEMPLATE.replace("@SECTION@", str(i + 2)).replace("@UPPER@", upper)
        body = body.replace("@CCBRT@", {"float": "cbrtf", "double": "cbrt", "long double": "cbrtl"}[ctype])
        body = body.replace("@CPOW@", {"float": "powf", "double": "pow", "long double": "powl"}[ctype])
        body = body.replace("@CHYPOT@", {"float": "hypotf", "double": "hypot", "long double": "hypotl"}[ctype])
        family = instantiate(body, suffix, ctype, prefix, prose, True)
        if ctype == "double":
            # the double power on log's and exp's phases (S638)
            family = pow_d_swap(family)
        text += family
    text += overload_section("5.  ONE NAME FOR EVERY FAMILY (C++)", POWER_OVERLOADS)
    text += POWER_TAIL
    return text
