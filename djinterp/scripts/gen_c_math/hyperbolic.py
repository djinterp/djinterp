"""gen_c_math.hyperbolic - the text of hyperbolic.h (S439).

One module of scripts/gen_c_math_float.py, which runs them all; see it."""

from .common import (FAMILIES, banner, instantiate, overload_section)


# -----------------------------------------------------------------------------
# hyperbolic.h
# -----------------------------------------------------------------------------
# As tangent.h's: one kernel, written once in long double on exponential.h's
# and elementary.h's, and every family rounding its pairs once.

HYPERBOLIC_KERNELS = r"""
//==============================================================================
// 1.  THE KERNELS (long double)
//==============================================================================
// Every family's hyperbolic functions and their inverses are computed here, in
// long double, as exact pairs - elementary.h's (its section 1.1) - and
// rounded once by the family: a float or double result is the kernel's value
// rounded once more, a long double result is the kernel's value. Nothing
// depends on long double's format beyond <float.h>.


// 1.1    The hyperbolic sine and cosine
//------------------------------------------------------------------------------
// sinh a and cosh a for a >= 0, both as pairs scaled by a power of 2, so that
// neither overflows before its family rounds it. Below 1/2 by their Taylor
// series: a^2, a^3 = a a^2 and a^4 by Dekker's exact products, a^3/6 and
// a^4/24 with their residuals, and the terms past them - under 2^-10 of the
// sum - nested to the 31st power, past a quad's precision; a + a^3/6 and
// 1 + a^2/2 + a^4/24 are summed exactly, so that only the last addition
// rounds. From 1/2 by (E - 1/E) / 2 and (E + 1/E) / 2, E = e^a from
// exponential.h's kernel as (y + y_lo) 2^k and 1/E as a pair, its residual by
// Dekker's product: the sine loses under a bit to the difference, at a = 1/2,
// and 1/E is dropped once it lies below 2^-(2P + 8) of E.

// dj_internal_math_sinh_cosh_ldbl
//   struct: sinh a and cosh a, each 2^exponent times its pair.
struct dj_internal_math_sinh_cosh_ldbl
{
    struct dj_internal_math_pair_ldbl sinh_part;  // sinh a / 2^exponent
    struct dj_internal_math_pair_ldbl cosh_part;  // cosh a / 2^exponent
    int                             exponent;
};

// d_internal_math_sinh_cosh_of_ldbl
//   sinh(_a) and cosh(_a), for _a from 2^-(P/2 + 1) - where the squares are
// exact - to (EMAX + 2) ln 2, where the exponential's k still fits an int.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_sinh_cosh_ldbl
d_internal_math_sinh_cosh_of_ldbl(
    long double _a
)
{
    struct dj_internal_math_sinh_cosh_ldbl result = { { 0.0L, 0.0L },
                                                    { 1.0L, 0.0L },
                                                    0 };

    // below 1/2: the series
    if (_a < 0.5L)
    {
        // z = a^2, exactly; a^3 = a z_hi + a z_lo
        const struct dj_internal_math_pair_ldbl z =
            d_internal_math_product_exact_ldbl(_a, _a);
        const struct dj_internal_math_pair_ldbl cube =
            d_internal_math_product_exact_ldbl(_a, z.high);
        const long double cube_lo = cube.low + (_a * z.low);
        // a^3/6, with its residual
        const long double t3 = cube.high / 6.0L;
        const struct dj_internal_math_pair_ldbl p3 =
            d_internal_math_product_exact_ldbl(t3, 6.0L);
        const long double t3_lo = (((cube.high - p3.high) - p3.low) +
                                   cube_lo) / 6.0L;
        // a^4 = z_hi^2 + 2 z_hi z_lo, and a^4/24 with its residual
        const struct dj_internal_math_pair_ldbl fourth =
            d_internal_math_product_exact_ldbl(z.high, z.high);
        const long double fourth_lo = fourth.low + ((2.0L * z.high) * z.low);
        const long double t4 = fourth.high / 24.0L;
        const struct dj_internal_math_pair_ldbl p4 =
            d_internal_math_product_exact_ldbl(t4, 24.0L);
        const long double t4_lo = (((fourth.high - p4.high) - p4.low) +
                                   fourth_lo) / 24.0L;
        long double       gs = 1.0L;
        long double       gc = 1.0L;
        int               n  = 0;

        // the sine's terms past a^5/120, 1 + z/42 (1 + z/72 (...)), and the
        // cosine's past a^6/720, 1 + z/56 (1 + z/90 (...)), from the 31st
        // and 30th powers in
        for (n = 15; n >= 3; --n)
        {
            gs = 1.0L + ((z.high * gs) /
                         (long double)((2 * n) * ((2 * n) + 1)));
        }

        for (n = 15; n >= 4; --n)
        {
            gc = 1.0L + ((z.high * gc) /
                         (long double)(((2 * n) - 1) * (2 * n)));
        }

        {
            // a^5/120 (...) and a^6/720 (...)
            const long double rest_s = (t3 * (z.high / 20.0L)) * gs;
            const long double rest_c = (t4 * (z.high / 30.0L)) * gc;
            // a + a^3/6, and 1 + a^2/2 + a^4/24, exactly
            const struct dj_internal_math_pair_ldbl s =
                d_internal_math_two_sum_ldbl(_a, t3);
            const struct dj_internal_math_pair_ldbl c1 =
                d_internal_math_two_sum_ldbl(1.0L, z.high / 2.0L);
            const struct dj_internal_math_pair_ldbl c2 =
                d_internal_math_two_sum_ldbl(c1.high, t4);
            // and the small parts below them
            const long double s_small = s.low + (t3_lo + rest_s);
            const long double c_small = (c1.low + c2.low) +
                                        ( (z.low / 2.0L) +
                                          (t4_lo + rest_c) );

            result.sinh_part = d_internal_math_two_sum_ldbl(s.high, s_small);
            result.cosh_part = d_internal_math_two_sum_ldbl(c2.high, c_small);
            result.exponent  = 0;
        }

        return result;
    }

    // from 1/2: (E -+ 1/E) / 2, as 2^(k - 1) times (y + y_lo) -+ (1/E) 2^-k
    {
        const struct dj_internal_math_exp_split_ldbl e =
            d_internal_math_exp_split_of_ldbl(_a);
        long double v    = 0.0L;
        long double v_lo = 0.0L;

        // 1/E = (i + i_lo) 2^-k, i = 1/y with its residual; so (1/E) 2^-k,
        // beside y, is (i + i_lo) 2^-2k, dropped past 2^-(2P + 8)
        if ((2 * e.k) <= ((2 * LDBL_MANT_DIG) + 8))
        {
            const long double i     = 1.0L / e.y;
            const struct dj_internal_math_pair_ldbl iy =
                d_internal_math_product_exact_ldbl(i, e.y);
            const long double i_lo  = (((1.0L - iy.high) - iy.low) -
                                       (i * e.y_lo)) / e.y;
            const long double scale = d_internal_math_pow2_ldbl(-2 * e.k);

            v    = i * scale;
            v_lo = i_lo * scale;
        }

        {
            // y -+ v exactly, then the small parts below them
            const struct dj_internal_math_pair_ldbl difference =
                d_internal_math_two_sum_ldbl(e.y, -v);
            const struct dj_internal_math_pair_ldbl sum =
                d_internal_math_two_sum_ldbl(e.y, v);
            const long double d_small = difference.low + (e.y_lo - v_lo);
            const long double s_small = sum.low + (e.y_lo + v_lo);

            result.sinh_part = d_internal_math_two_sum_ldbl(difference.high,
                                                          d_small);
            result.cosh_part = d_internal_math_two_sum_ldbl(sum.high, s_small);
            result.exponent  = e.k - 1;
        }

        return result;
    }
}

// 1.2    The inverse hyperbolic functions
//------------------------------------------------------------------------------
// asinh a = log(a + sqrt(a^2 + 1)) and acosh x = log(x + sqrt(x^2 - 1)): the
// square and its sum with 1 or -1 exact as a pair, by Dekker's product and
// two-sum, its root as a pair - the long double root, and the residual over
// twice it - and the logarithm of the sum with a or x as a pair, by
// exponential.h's cores. Near 0 asinh a is log1p(a + a^2 / (1 + sqrt(1 +
// a^2))), and near 1 acosh x is log1p(t + sqrt(2t + t^2)), t = x - 1 exact
// by Sterbenz's lemma, so that no 1 + something small is rounded; past
// 2^(P/2 + 1) both are log(2a), the next term, 1/(4a^2), below 2^-(P + 2).
// atanh a = log1p(2a / (1 - a)) / 2, 1 - a a pair, exact by Sterbenz's lemma
// from 1/2, and the quotient with its residual.

// d_internal_math_sqrt_pair_ldbl
//   sqrt(_s.high + _s.low), _s.high positive and normal, as high + low: the
// long double root t, and the residual (_s.high - t^2 + _s.low) / (2t), t^2
// by Dekker's exact product.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_pair_ldbl
d_internal_math_sqrt_pair_ldbl(
    struct dj_internal_math_pair_ldbl _s
)
{
    const long double t = d_math_sqrt_c_ldbl(_s.high);
    const struct dj_internal_math_pair_ldbl square =
        d_internal_math_product_exact_ldbl(t, t);
    struct dj_internal_math_pair_ldbl result = { 0.0L, 0.0L };

    result.high = t;
    result.low  = (((_s.high - square.high) - square.low) + _s.low) /
                  (2.0L * t);

    return result;
}

// d_internal_math_log_of_pair_ldbl
//   log(_w.high + _w.low), _w.high positive and normal, as high + low: the
// logarithm's core of the high part, and the low part over it.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_pair_ldbl
d_internal_math_log_of_pair_ldbl(
    struct dj_internal_math_pair_ldbl _w
)
{
    const struct dj_internal_math_log_arg_ldbl arg =
        d_internal_math_log_arg_normal_ldbl(_w.high);
    const struct dj_internal_math_pair_ldbl l =
        d_internal_math_log_of_ldbl(arg.exponent, arg.m);

    return d_internal_math_two_sum_ldbl(l.high, l.low + (_w.low / _w.high));
}

// d_internal_math_log_twice_ldbl
//   log(2 _a), _a positive and normal, as a pair: _a's exponent one more, so
// that 2a is never formed and the largest long double has its own.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_pair_ldbl
d_internal_math_log_twice_ldbl(
    long double _a
)
{
    const struct dj_internal_math_log_arg_ldbl arg =
        d_internal_math_log_arg_normal_ldbl(_a);

    return d_internal_math_log_of_ldbl(arg.exponent + 1, arg.m);
}

// d_internal_math_asinh_of_ldbl
//   asinh(_a), _a finite, from 2^-(P/2 + 1), below which the family's value
// is _a's own, as a pair.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_pair_ldbl
d_internal_math_asinh_of_ldbl(
    long double _a
)
{
    // past 2^(P/2 + 1): log(2a)
    if (_a > d_internal_math_pow2_ldbl((LDBL_MANT_DIG / 2) + 1))
    {
        return d_internal_math_log_twice_ldbl(_a);
    }

    {
        // a^2 + 1, exactly, and its root as a pair
        const struct dj_internal_math_pair_ldbl z =
            d_internal_math_product_exact_ldbl(_a, _a);
        const struct dj_internal_math_pair_ldbl s0 =
            d_internal_math_two_sum_ldbl(z.high, 1.0L);
        struct dj_internal_math_pair_ldbl s = s0;
        struct dj_internal_math_pair_ldbl t = { 0.0L, 0.0L };

        s.low = s0.low + z.low;
        t     = d_internal_math_sqrt_pair_ldbl(s);

        // from 1/2: log(a + t)
        if (_a >= 0.5L)
        {
            const struct dj_internal_math_pair_ldbl w0 =
                d_internal_math_two_sum_ldbl(_a, t.high);
            struct dj_internal_math_pair_ldbl w = w0;

            w.low = w0.low + t.low;

            return d_internal_math_log_of_pair_ldbl(w);
        }

        {
            // below it: log1p(a + a^2 / (1 + t)), the quotient with its
            // residual
            const struct dj_internal_math_pair_ldbl d0 =
                d_internal_math_two_sum_ldbl(1.0L, t.high);
            const long double d_lo = d0.low + t.low;
            const long double q    = z.high / d0.high;
            const struct dj_internal_math_pair_ldbl qd =
                d_internal_math_product_exact_ldbl(q, d0.high);
            const long double q_lo = ( (((z.high - qd.high) - qd.low) +
                                        z.low) -
                                       (q * d_lo) ) / d0.high;
            const struct dj_internal_math_pair_ldbl u0 =
                d_internal_math_two_sum_ldbl(_a, q);
            struct dj_internal_math_pair_ldbl u = u0;

            u.low = u0.low + q_lo;

            return d_internal_math_log1p_of_pair_ldbl(u);
        }
    }
}

// d_internal_math_acosh_of_ldbl
//   acosh(_x), _x above 1 and finite, as a pair.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_pair_ldbl
d_internal_math_acosh_of_ldbl(
    long double _x
)
{
    // past 2^(P/2 + 1): log(2x)
    if (_x > d_internal_math_pow2_ldbl((LDBL_MANT_DIG / 2) + 1))
    {
        return d_internal_math_log_twice_ldbl(_x);
    }

    // from 2: log(x + sqrt(x^2 - 1)), x^2 - 1 exactly
    if (_x >= 2.0L)
    {
        const struct dj_internal_math_pair_ldbl z =
            d_internal_math_product_exact_ldbl(_x, _x);
        const struct dj_internal_math_pair_ldbl s0 =
            d_internal_math_two_sum_ldbl(z.high, -1.0L);
        struct dj_internal_math_pair_ldbl s = s0;
        struct dj_internal_math_pair_ldbl t = { 0.0L, 0.0L };
        struct dj_internal_math_pair_ldbl w = { 0.0L, 0.0L };

        s.low = s0.low + z.low;
        t     = d_internal_math_sqrt_pair_ldbl(s);
        w     = d_internal_math_two_sum_ldbl(_x, t.high);
        w.low = w.low + t.low;

        return d_internal_math_log_of_pair_ldbl(w);
    }

    {
        // below 2: log1p(t + sqrt(2t + t^2)), t = x - 1 exact
        const long double t = _x - 1.0L;
        const struct dj_internal_math_pair_ldbl z =
            d_internal_math_product_exact_ldbl(t, t);
        const struct dj_internal_math_pair_ldbl s0 =
            d_internal_math_two_sum_ldbl(2.0L * t, z.high);
        struct dj_internal_math_pair_ldbl s = s0;
        struct dj_internal_math_pair_ldbl r = { 0.0L, 0.0L };
        struct dj_internal_math_pair_ldbl u = { 0.0L, 0.0L };

        s.low = s0.low + z.low;
        r     = d_internal_math_sqrt_pair_ldbl(s);
        u     = d_internal_math_two_sum_ldbl(t, r.high);
        u.low = u.low + r.low;

        return d_internal_math_log1p_of_pair_ldbl(u);
    }
}

// d_internal_math_atanh_of_ldbl
//   atanh(_a), _a in [2^-(P/2 + 1), 1), as a pair.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_pair_ldbl
d_internal_math_atanh_of_ldbl(
    long double _a
)
{
    // 1 - a as a pair, and 2a / (1 - a) with its residual
    const struct dj_internal_math_pair_ldbl d =
        d_internal_math_two_sum_ldbl(1.0L, -_a);
    const long double two_a = 2.0L * _a;
    const long double q     = two_a / d.high;
    const struct dj_internal_math_pair_ldbl qd =
        d_internal_math_product_exact_ldbl(q, d.high);
    struct dj_internal_math_pair_ldbl u = { 0.0L, 0.0L };
    struct dj_internal_math_pair_ldbl l = { 0.0L, 0.0L };

    u.high = q;
    u.low  = (((two_a - qd.high) - qd.low) - (q * d.low)) / d.high;
    l      = d_internal_math_log1p_of_pair_ldbl(u);

    // the half, exactly
    l.high = l.high / 2.0L;
    l.low  = l.low / 2.0L;

    return l;
}
"""

HYPERBOLIC_TEMPLATE = r"""
//==============================================================================
// @SECTION@.  THE @UPPER@ FAMILY (_@S@)
//==============================================================================


// @SECTION@.1    Internal helpers
//------------------------------------------------------------------------------

// d_internal_math_@S@_scale_pair
//   _value 2^_exponent rounded once to the family, for a pair _value of at
// least 2^-(P/2 + 1) and below 2 and a result in the normal range or past it:
// the pair rounded, then scaled exactly; +inf past the largest finite value.
D_CONSTEXPR_CPP14_INLINE @T@
d_internal_math_@S@_scale_pair(
    struct dj_internal_math_pair_ldbl _value,
    int                             _exponent
)
{
    const @T@ value =
        d_internal_math_@S@_round_pair(_value.high, _value.low);

    // in [1, 2) it reaches 2^EMAX from _exponent = EMAX, below 1 from EMAX + 1
    if ( ( (value >= (@T@)1) && (_exponent >= @EMAX@) ) ||
         (_exponent > @EMAX@) )
    {
        return d_internal_math_@S@_infinity();
    }

    // 2^_exponent in two halves, each a normal value
    return (value * d_internal_math_@S@_pow2(_exponent / 2)) *
           d_internal_math_@S@_pow2(_exponent - (_exponent / 2));
}

// @SECTION@.2    Hyperbolic sine
//------------------------------------------------------------------------------
// sinh_c is the hyperbolic sine in pure arithmetic, a constant expression from
// C++14: the kernel's pair (section 1.1) rounded once to the family. It is
// odd; below 2^-(P/2 + 1), P long double's precision, a value is its own -
// the cube's term lies below half its last place - and so are the zeros and
// the infinities; past the largest finite result it is +-inf; NaN gives NaN.
// sinh is the C library's.

D_CONSTEXPR_CPP14_INLINE @T@
d_math_@S@_sinh_c(
    @T@ _x
)
{
    const bool        negative = (_x < (@T@)0);
    const long double a        = negative ? -(long double)_x
                                          : (long double)_x;

    // NaN, and the values that are their own hyperbolic sines
    if ( (_x != _x) ||
         (a > (long double)@MAX@) ||
         (a < d_internal_math_pow2_ldbl(-(LDBL_MANT_DIG / 2) - 1)) )
    {
        return _x;
    }

    // well past the largest finite result: the bound keeps k an int
    if (a > ((long double)(@EMAX@ + 2) * 0.6932L))
    {
        return negative ? -d_internal_math_@S@_infinity()
                        : d_internal_math_@S@_infinity();
    }

    {
        const struct dj_internal_math_sinh_cosh_ldbl h =
            d_internal_math_sinh_cosh_of_ldbl(a);
        const @T@ value =
            d_internal_math_@S@_scale_pair(h.sinh_part, h.exponent);

        if (negative)
        {
            return -value;
        }

        return value;
    }
}

D_INLINE @T@
d_math_@S@_sinh(
    @T@ _x
)
{
#ifdef __cplusplus
    return std::sinh(_x);
#else
    return @CSINH@(_x);
#endif
}

// @SECTION@.3    Hyperbolic cosine
//------------------------------------------------------------------------------
// cosh_c is the hyperbolic cosine in pure arithmetic, a constant expression
// from C++14: the kernel's pair (section 1.1) rounded once to the family. It
// is even; below 2^-(P/2 + 1) it is 1, the zeros among them; past the largest
// finite result it is +inf, the infinities among them; NaN gives NaN. cosh
// is the C library's.

D_CONSTEXPR_CPP14_INLINE @T@
d_math_@S@_cosh_c(
    @T@ _x
)
{
    const long double a = (_x < (@T@)0) ? -(long double)_x
                                        : (long double)_x;

    // NaN is its own hyperbolic cosine
    if (_x != _x)
    {
        return _x;
    }

    // the infinities, and well past the largest finite result: the bound
    // keeps k an int
    if (a > ((long double)(@EMAX@ + 2) * 0.6932L))
    {
        return d_internal_math_@S@_infinity();
    }

    // so near 0 that a^2/2 lies below half an ulp of 1
    if (a < d_internal_math_pow2_ldbl(-(LDBL_MANT_DIG / 2) - 1))
    {
        return (@T@)1;
    }

    {
        const struct dj_internal_math_sinh_cosh_ldbl h =
            d_internal_math_sinh_cosh_of_ldbl(a);

        return d_internal_math_@S@_scale_pair(h.cosh_part, h.exponent);
    }
}

D_INLINE @T@
d_math_@S@_cosh(
    @T@ _x
)
{
#ifdef __cplusplus
    return std::cosh(_x);
#else
    return @CCOSH@(_x);
#endif
}

// @SECTION@.4    Hyperbolic tangent
//------------------------------------------------------------------------------
// tanh_c is the hyperbolic tangent in pure arithmetic, a constant expression
// from C++14: the kernel's sine pair divided by its cosine pair, as a pair
// (elementary.h's ratio), rounded once to the family. It is odd; below
// 2^-(P/2 + 1) a value is its own, the zeros among them; past (P + 4) ln 2 / 2
// it is +-1, 1 - tanh lying below 2^-(P + 3), and so are the infinities; NaN
// gives NaN. tanh is the C library's.

D_CONSTEXPR_CPP14_INLINE @T@
d_math_@S@_tanh_c(
    @T@ _x
)
{
    const bool        negative = (_x < (@T@)0);
    const long double a        = negative ? -(long double)_x
                                          : (long double)_x;

    // NaN, and the values that are their own hyperbolic tangents
    if ( (_x != _x) ||
         (a < d_internal_math_pow2_ldbl(-(LDBL_MANT_DIG / 2) - 1)) )
    {
        return _x;
    }

    // +-1, the infinities among them
    if (a > ((long double)(LDBL_MANT_DIG + 4) * 0.3466L))
    {
        return negative ? (@T@)-1
                        : (@T@)1;
    }

    {
        const struct dj_internal_math_sinh_cosh_ldbl h =
            d_internal_math_sinh_cosh_of_ldbl(a);
        // the quotient with its residual, then one pair again
        const struct dj_internal_math_pair_ldbl q =
            d_internal_math_ratio_ldbl(h.sinh_part.high, h.sinh_part.low,
                                     h.cosh_part.high, h.cosh_part.low);
        const struct dj_internal_math_pair_ldbl t =
            d_internal_math_two_sum_ldbl(q.high, q.low);
        const @T@ value = d_internal_math_@S@_round_pair(t.high, t.low);

        if (negative)
        {
            return -value;
        }

        return value;
    }
}

D_INLINE @T@
d_math_@S@_tanh(
    @T@ _x
)
{
#ifdef __cplusplus
    return std::tanh(_x);
#else
    return @CTANH@(_x);
#endif
}

// @SECTION@.5    Inverse hyperbolic sine
//------------------------------------------------------------------------------
// asinh_c is the inverse hyperbolic sine in pure arithmetic, a constant
// expression from C++14: the kernel's pair (section 1.2) rounded once to the
// family. It is odd; below 2^-(P/2 + 1) a value is its own, the zeros among
// them, and so are the infinities; NaN gives NaN. asinh is the C library's;
// C++ before C++11 has none, and there asinh is asinh_c.

D_CONSTEXPR_CPP14_INLINE @T@
d_math_@S@_asinh_c(
    @T@ _x
)
{
    const bool        negative = (_x < (@T@)0);
    const long double a        = negative ? -(long double)_x
                                          : (long double)_x;

    // NaN, and the values that are their own
    if ( (_x != _x) ||
         (a > (long double)@MAX@) ||
         (a < d_internal_math_pow2_ldbl(-(LDBL_MANT_DIG / 2) - 1)) )
    {
        return _x;
    }

    {
        const struct dj_internal_math_pair_ldbl r =
            d_internal_math_asinh_of_ldbl(a);

        return negative ? d_internal_math_@S@_round_pair(-r.high, -r.low)
                        : d_internal_math_@S@_round_pair(r.high, r.low);
    }
}

D_INLINE @T@
d_math_@S@_asinh(
    @T@ _x
)
{
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    return std::asinh(_x);
#elif defined(__cplusplus)
    // C++ before C++11 has no asinh: the pure-arithmetic form serves
    return d_math_@S@_asinh_c(_x);
#else
    return @CASINH@(_x);
#endif
}

// @SECTION@.6    Inverse hyperbolic cosine
//------------------------------------------------------------------------------
// acosh_c is the inverse hyperbolic cosine in pure arithmetic, a constant
// expression from C++14: the kernel's pair (section 1.2) rounded once to the
// family. 1 gives +0 and +inf stays +inf; a value below 1, -inf among them,
// or NaN gives NaN. acosh is the C library's; C++ before C++11 has none, and
// there acosh is acosh_c.

D_CONSTEXPR_CPP14_INLINE @T@
d_math_@S@_acosh_c(
    @T@ _x
)
{
    // NaN and +inf are their own
    if ( (_x != _x) ||
         (_x > @MAX@) )
    {
        return _x;
    }

    // 1 has +0, and below it there is none
    if (_x <= (@T@)1)
    {
        return (_x == (@T@)1) ? (@T@)0
                              : d_internal_math_@S@_nan();
    }

    {
        const struct dj_internal_math_pair_ldbl r =
            d_internal_math_acosh_of_ldbl((long double)_x);

        return d_internal_math_@S@_round_pair(r.high, r.low);
    }
}

D_INLINE @T@
d_math_@S@_acosh(
    @T@ _x
)
{
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    return std::acosh(_x);
#elif defined(__cplusplus)
    // C++ before C++11 has no acosh: the pure-arithmetic form serves
    return d_math_@S@_acosh_c(_x);
#else
    return @CACOSH@(_x);
#endif
}

// @SECTION@.7    Inverse hyperbolic tangent
//------------------------------------------------------------------------------
// atanh_c is the inverse hyperbolic tangent in pure arithmetic, a constant
// expression from C++14: the kernel's pair (section 1.2) rounded once to the
// family. It is odd; below 2^-(P/2 + 1) a value is its own, the zeros among
// them; +-1 gives +-inf, and a value past them, or NaN, gives NaN. atanh is
// the C library's; C++ before C++11 has none, and there atanh is atanh_c.

D_CONSTEXPR_CPP14_INLINE @T@
d_math_@S@_atanh_c(
    @T@ _x
)
{
    const bool        negative = (_x < (@T@)0);
    const long double a        = negative ? -(long double)_x
                                          : (long double)_x;

    // NaN, and the values that are their own
    if ( (_x != _x) ||
         (a < d_internal_math_pow2_ldbl(-(LDBL_MANT_DIG / 2) - 1)) )
    {
        return _x;
    }

    // +-1 have +-inf, and past them there is none
    if (a >= 1.0L)
    {
        if (a > 1.0L)
        {
            return d_internal_math_@S@_nan();
        }

        return negative ? -d_internal_math_@S@_infinity()
                        : d_internal_math_@S@_infinity();
    }

    {
        const struct dj_internal_math_pair_ldbl r =
            d_internal_math_atanh_of_ldbl(a);

        return negative ? d_internal_math_@S@_round_pair(-r.high, -r.low)
                        : d_internal_math_@S@_round_pair(r.high, r.low);
    }
}

D_INLINE @T@
d_math_@S@_atanh(
    @T@ _x
)
{
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    return std::atanh(_x);
#elif defined(__cplusplus)
    // C++ before C++11 has no atanh: the pure-arithmetic form serves
    return d_math_@S@_atanh_c(_x);
#else
    return @CATANH@(_x);
#endif
}
"""

HYPERBOLIC_HEAD = r"""
/*
TABLE OF CONTENTS
=================
1.  THE KERNELS (long double)
    -------------------------
    1.  The hyperbolic sine and cosine
    2.  The inverse hyperbolic functions
2.  THE FLOAT FAMILY (_f)
    ---------------------
    1.  Internal helpers
    2.  Hyperbolic sine
    3.  Hyperbolic cosine
    4.  Hyperbolic tangent
    5.  Inverse hyperbolic sine
    6.  Inverse hyperbolic cosine
    7.  Inverse hyperbolic tangent
3.  THE DOUBLE FAMILY (_d)
    ----------------------
    1.  Internal helpers
    2.  Hyperbolic sine
    3.  Hyperbolic cosine
    4.  Hyperbolic tangent
    5.  Inverse hyperbolic sine
    6.  Inverse hyperbolic cosine
    7.  Inverse hyperbolic tangent
4.  THE LONG DOUBLE FAMILY (_ld)
    ----------------------------
    1.  Internal helpers
    2.  Hyperbolic sine
    3.  Hyperbolic cosine
    4.  Hyperbolic tangent
    5.  Inverse hyperbolic sine
    6.  Inverse hyperbolic cosine
    7.  Inverse hyperbolic tangent
5.  ONE NAME FOR EVERY FAMILY (C++)
    -------------------------------
*/

#ifndef DJINTERP_C_MATH_REAL_HYPERBOLIC_H
#define DJINTERP_C_MATH_REAL_HYPERBOLIC_H 1

// std
#ifdef __cplusplus
    #include <cmath>         // std::sinh, std::cosh, std::tanh, std::asinh
#endif  // __cplusplus
#include <float.h>           // FLT_MAX ... LDBL_MAX, LDBL_MANT_DIG
#include <math.h>            // sinhf ... atanhl
// djinterp
#include "./elementary.h"    // d_internal_math_product_exact_ldbl,
                             // _ratio_ldbl
#include "./exponential.h"   // d_internal_math_exp_split_of_ldbl,
                             // _log1p_of_ldbl
#include "./float_order.h"   // d_internal_math_pow2_*
#include "./math_common.h"   // D_CONSTEXPR_CPP14_INLINE
"""

HYPERBOLIC_TAIL = r"""

#endif  // DJINTERP_C_MATH_REAL_HYPERBOLIC_H
"""

HYPERBOLIC_OVERLOADS = [
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_math_sinh_c_dbl", [("@T@", "_x")]),
    ("D_INLINE", "@T@", "d_math_sinh_dbl", [("@T@", "_x")]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_math_cosh_c_dbl", [("@T@", "_x")]),
    ("D_INLINE", "@T@", "d_math_cosh_dbl", [("@T@", "_x")]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_math_tanh_c_dbl", [("@T@", "_x")]),
    ("D_INLINE", "@T@", "d_math_tanh_dbl", [("@T@", "_x")]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_math_asinh_c_dbl", [("@T@", "_x")]),
    ("D_INLINE", "@T@", "d_math_asinh_dbl", [("@T@", "_x")]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_math_acosh_c_dbl", [("@T@", "_x")]),
    ("D_INLINE", "@T@", "d_math_acosh_dbl", [("@T@", "_x")]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_math_atanh_c_dbl", [("@T@", "_x")]),
    ("D_INLINE", "@T@", "d_math_atanh_dbl", [("@T@", "_x")]),
]


def hyperbolic():
    lines = [
        "Hyperbolic functions: the C core's sinh, cosh and tanh, and their",
        "inverses asinh, acosh and atanh, for float, double and long double.",
        "  GENERATED by scripts/gen_c_math_float.py from one text for the three",
        "families: edit the generator, not this file.",
        "",
        "  Each function has one name and two bodies, as in elementary.h. The",
        "pure one is pure arithmetic, so the same text is a constant expression",
        "from C++14; the library one calls the C library (std:: in C++), fast at",
        "run time. The pure bodies are computed once, in long double, as exact",
        "pairs - near 0 by their series, further out from exponential.h's",
        "kernels, the inverses from its logarithms - and rounded once to the",
        "family: the correctly rounded value but where the exact one lies within",
        "the kernel's error of a midpoint. The library's need not be so close -",
        "glibc's are up to three ulps from these - and so the two bodies can",
        "differ in their last bits. C++ before C++11 has no asinh, acosh or",
        "atanh, and there their library bodies are the pure ones.",
    ]
    text = banner("hyperbolic.h", lines, "2026.10.09", "2026.12.03")
    text += "\n" + HYPERBOLIC_HEAD
    text += HYPERBOLIC_KERNELS
    for i, (suffix, ctype, prefix, prose) in enumerate(FAMILIES):
        upper = prose.upper()
        body = HYPERBOLIC_TEMPLATE.replace("@SECTION@", str(i + 2)).replace("@UPPER@", upper)
        body = body.replace("@CSINH@", {"float": "sinhf", "double": "sinh", "long double": "sinhl"}[ctype])
        body = body.replace("@CCOSH@", {"float": "coshf", "double": "cosh", "long double": "coshl"}[ctype])
        body = body.replace("@CTANH@", {"float": "tanhf", "double": "tanh", "long double": "tanhl"}[ctype])
        body = body.replace("@CASINH@", {"float": "asinhf", "double": "asinh", "long double": "asinhl"}[ctype])
        body = body.replace("@CACOSH@", {"float": "acoshf", "double": "acosh", "long double": "acoshl"}[ctype])
        body = body.replace("@CATANH@", {"float": "atanhf", "double": "atanh", "long double": "atanhl"}[ctype])
        text += instantiate(body, suffix, ctype, prefix, prose)
    text += overload_section("5.  ONE NAME FOR EVERY FAMILY (C++)", HYPERBOLIC_OVERLOADS)
    text += HYPERBOLIC_TAIL
    return text
