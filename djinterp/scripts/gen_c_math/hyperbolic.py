"""gen_c_math.hyperbolic - the text of hyperbolic.h (S439).

One module of scripts/gen_c_math_float.py, which runs them all; see it."""

from .common import (FAMILIES, banner, instantiate, overload_section)
from .in_double import (kernels_in_double)


# -----------------------------------------------------------------------------
# hyperbolic.h
# -----------------------------------------------------------------------------
# As tangent.h's: one kernel, written once in long double, on exponential.h's
# and elementary.h's, and in double by the same text (S833), and every family
# rounding its pairs once.

HYPERBOLIC_KERNELS = r"""
//==============================================================================
// 1.  THE KERNELS (long double and double)
//==============================================================================
// Every family's hyperbolic functions and their inverses are computed here,
// as exact pairs - elementary.h's (its section 1.1) - and rounded once by the
// family: long double's in long double, and float's and double's by the same
// text in double, in the sections from 1.3 on, or in long double too where
// the target evaluates double wider (math_common.h, section 4.3; S833).
// Nothing depends on a format beyond <float.h>.


// 1.1    The hyperbolic sine and cosine
//------------------------------------------------------------------------------
// sinh a and cosh a for a >= 0, both as pairs scaled by a power of 2, so that
// neither overflows before its family rounds it. To ln 2 / 2 of e = e^a - 1,
// a pair (exponential.h's section 1.6), as (e + q) / 2 and 1 + e q / 2, q = e / (1 +
// e), whose terms have one sign; past it by (E - 1/E) / 2 and (E + 1/E) / 2, E
// = e^a from the same section as (y + y_lo) 2^k and 1/E as a pair: the sine
// loses a bit to the difference, at a = ln 2 / 2, and 1/E is dropped once it
// lies below 2^-(2P + 32) of E. Both are good to some 2^-(P + 26).

// dj_internal_math_sinh_cosh_ldbl
//   struct: sinh a and cosh a, each 2^exponent times its pair.
struct dj_internal_math_sinh_cosh_ldbl
{
    struct dj_internal_math_pair_ldbl sinh_part;  // sinh a / 2^exponent
    struct dj_internal_math_pair_ldbl cosh_part;  // cosh a / 2^exponent
    int                             exponent;
};

// d_internal_math_sinh_cosh_of_ldbl
//   sinh(_a) and cosh(_a), for _a from 2^-P, where the squares are normal, to
// 2^15, where the exponential's k still fits an int.
D_MATH_FN_KERNEL struct dj_internal_math_sinh_cosh_ldbl
d_internal_math_sinh_cosh_of_ldbl(
    long double _a
)
{
    struct dj_internal_math_sinh_cosh_ldbl result = { { 0.0L, 0.0L },
                                                    { 1.0L, 0.0L },
                                                    0 };
    const struct dj_internal_math_pair_ldbl one =
        d_internal_math_pair_of_ldbl(1.0L, 0.0L);

    // to ln 2 / 2: of e^a - 1
    if (_a <= 0.346573590279972654708616060729088284L)
    {
        const struct dj_internal_math_pair_ldbl e =
            d_internal_math_expm1_pair_ldbl(_a);
        const struct dj_internal_math_pair_ldbl q =
            d_internal_math_pair_quotient_ldbl(
                e, d_internal_math_pair_sum_ldbl(one, e));
        const struct dj_internal_math_pair_ldbl eq =
            d_internal_math_pair_product_ldbl(e, q);

        // both halved exactly
        result.sinh_part      = d_internal_math_pair_sum_ldbl(e, q);
        result.sinh_part.high = result.sinh_part.high / 2.0L;
        result.sinh_part.low  = result.sinh_part.low / 2.0L;
        result.cosh_part      = d_internal_math_pair_sum_settled_ldbl(
            one, d_internal_math_pair_of_ldbl(eq.high / 2.0L, eq.low / 2.0L));

        return result;
    }

    // past it: (E -+ 1/E) / 2, as 2^(k - 1) times (y + y_lo) -+ (1/E) 2^-k
    {
        const struct dj_internal_math_exp_split_ldbl e =
            d_internal_math_exp_split_accurate_of_ldbl(_a);
        const struct dj_internal_math_pair_ldbl y =
            d_internal_math_pair_of_ldbl(e.y, e.y_lo);
        struct dj_internal_math_pair_ldbl v = { 0.0L, 0.0L };

        // 1/E = i 2^-k, i = 1/y; so (1/E) 2^-k, beside y, is i 2^-2k
        if (e.k <= (LDBL_MANT_DIG + 16))
        {
            const long double scale = d_internal_math_pow2_ldbl(-2 * e.k);

            v      = d_internal_math_pair_quotient_ldbl(one, y);
            v.high = v.high * scale;
            v.low  = v.low * scale;
        }

        result.cosh_part = d_internal_math_pair_sum_settled_ldbl(y, v);
        result.sinh_part = d_internal_math_pair_sum_settled_ldbl(
            y, d_internal_math_pair_of_ldbl(-v.high, -v.low));
        result.exponent  = e.k - 1;

        return result;
    }
}

// 1.2    The inverse hyperbolic functions
//------------------------------------------------------------------------------
// asinh a = log(a + sqrt(a^2 + 1)) and acosh x = log(x + sqrt(x^2 - 1)): the
// square and its sum with 1 or -1 a pair, its root a pair - the long double
// root, and the residual over twice it - and the logarithm of the sum with a or
// x, a pair, by exponential.h's (its section 1.7). Near 0 asinh a is log1p(a + a^2 /
// (1 + sqrt(1 + a^2))), and near 1 acosh x is log1p(t + sqrt(2t + t^2)), t = x
// - 1 exact by Sterbenz's lemma, so that no 1 + something small is rounded;
// past 2^((P + 32) / 2) both are log(2a), the next term, 1/(4a^2), below 2^-(P
// + 34). atanh a = log1p(2a / (1 - a)) / 2, 1 - a a pair. Each is good to some
// 2^-(P + 28) of itself.

// d_internal_math_sqrt_pair_from_ldbl
//   sqrt(_s), a pair, its high part 0, or positive and where Dekker's product
// of the root with itself is exact, as a pair: _t, that part's root correctly
// rounded, and the residual (s - t^2) / (2t), t^2 exact, keeping the sign of
// what that leaves (low_toward, elementary.h's section 1.1): the root of the
// value below 1 lies a hair below the midpoint beside it.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_pair_ldbl
d_internal_math_sqrt_pair_from_ldbl(
    struct dj_internal_math_pair_ldbl _s,
    long double                       _t
)
{
    const struct dj_internal_math_pair_ldbl square =
        d_internal_math_product_exact_ldbl(_t, _t);
    // s - t^2: the highs' part exact, the two within an ulp
    const struct dj_internal_math_pair_ldbl rest =
        d_internal_math_two_sum_ldbl((_s.high - square.high) - square.low,
                                   _s.low);

    // 0: itself
    if (_s.high == 0.0L)
    {
        return d_internal_math_pair_of_ldbl(0.0L, 0.0L);
    }

    {
        // the root is t + d - d^2 / (2t) + ...: d, and the sign of the rest
        const long double d = rest.high / (2.0L * _t);
        const struct dj_internal_math_pair_ldbl dt =
            d_internal_math_product_exact_ldbl(d, 2.0L * _t);
        const long double left =
            (((rest.high - dt.high) - dt.low) + rest.low) - (d * d);

        return d_internal_math_two_sum_ldbl(
            _t, d_internal_math_low_toward_ldbl(d, left));
    }
}

// d_internal_math_sqrt_pair_ldbl
//   sqrt(_s), as sqrt_pair_from (above) has it.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_pair_ldbl
d_internal_math_sqrt_pair_ldbl(
    struct dj_internal_math_pair_ldbl _s
)
{
    return d_internal_math_sqrt_pair_from_ldbl(_s,
                                               d_math_sqrt_c_ldbl(_s.high));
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

    return d_internal_math_log_accurate_of_ldbl(arg.exponent + 1, arg.m);
}

// d_internal_math_asinh_of_ldbl
//   asinh(_a), _a finite, from 2^-(P/2 + 1), below which the family's value
// is _a's own, as a pair.
D_MATH_FN_KERNEL struct dj_internal_math_pair_ldbl
d_internal_math_asinh_of_ldbl(
    long double _a
)
{
    // past 2^((P + 32) / 2): log(2a)
    if (_a > d_internal_math_vast_ldbl())
    {
        return d_internal_math_log_twice_ldbl(_a);
    }

    {
        const struct dj_internal_math_pair_ldbl one =
            d_internal_math_pair_of_ldbl(1.0L, 0.0L);
        const struct dj_internal_math_pair_ldbl a =
            d_internal_math_pair_of_ldbl(_a, 0.0L);
        // a^2, exactly, and sqrt(a^2 + 1)
        const struct dj_internal_math_pair_ldbl z =
            d_internal_math_product_exact_ldbl(_a, _a);
        const struct dj_internal_math_pair_ldbl t =
            d_internal_math_sqrt_pair_ldbl(
                d_internal_math_pair_sum_ldbl(z, one));

        // from 1/2: log(a + t)
        if (_a >= 0.5L)
        {
            const struct dj_internal_math_pair_ldbl w =
                d_internal_math_pair_sum_ldbl(a, t);

            return d_internal_math_log_accurate_of_pair_ldbl(
                w.high, d_internal_math_pair_of_ldbl(w.low, 0.0L), 0);
        }

        // below it: log1p(a + a^2 / (1 + t))
        return d_internal_math_log1p_accurate_of_pair_ldbl(
            d_internal_math_pair_sum_ldbl(
                a, d_internal_math_pair_quotient_ldbl(
                       z, d_internal_math_pair_sum_ldbl(one, t))));
    }
}

// d_internal_math_acosh_of_ldbl
//   acosh(_x), _x above 1 and finite, as a pair.
D_MATH_FN_KERNEL struct dj_internal_math_pair_ldbl
d_internal_math_acosh_of_ldbl(
    long double _x
)
{
    // past 2^((P + 32) / 2): log(2x)
    if (_x > d_internal_math_vast_ldbl())
    {
        return d_internal_math_log_twice_ldbl(_x);
    }

    // from 2: log(x + sqrt(x^2 - 1)), x^2 exactly
    if (_x >= 2.0L)
    {
        const struct dj_internal_math_pair_ldbl w =
            d_internal_math_pair_sum_ldbl(
                d_internal_math_pair_of_ldbl(_x, 0.0L),
                d_internal_math_sqrt_pair_ldbl(
                    d_internal_math_pair_sum_ldbl(
                        d_internal_math_product_exact_ldbl(_x, _x),
                        d_internal_math_pair_of_ldbl(-1.0L, 0.0L))));

        return d_internal_math_log_accurate_of_pair_ldbl(
            w.high, d_internal_math_pair_of_ldbl(w.low, 0.0L), 0);
    }

    {
        // below 2: log1p(t + sqrt(2t + t^2)), t = x - 1 exact
        const long double t = _x - 1.0L;

        return d_internal_math_log1p_accurate_of_pair_ldbl(
            d_internal_math_pair_sum_ldbl(
                d_internal_math_pair_of_ldbl(t, 0.0L),
                d_internal_math_sqrt_pair_ldbl(
                    d_internal_math_pair_sum_ldbl(
                        d_internal_math_pair_of_ldbl(2.0L * t, 0.0L),
                        d_internal_math_product_exact_ldbl(t, t)))));
    }
}

// d_internal_math_atanh_of_ldbl
//   atanh(_a), _a in [2^-(P/2 + 1), 1), as a pair.
D_MATH_FN_KERNEL struct dj_internal_math_pair_ldbl
d_internal_math_atanh_of_ldbl(
    long double _a
)
{
    // log1p(2a / (1 - a)), 1 - a as a pair
    const struct dj_internal_math_pair_ldbl l =
        d_internal_math_log1p_accurate_of_pair_ldbl(
            d_internal_math_pair_quotient_ldbl(
                d_internal_math_pair_of_ldbl(2.0L * _a, 0.0L),
                d_internal_math_two_sum_ldbl(1.0L, -_a)));

    // the half, exactly
    return d_internal_math_pair_of_ldbl(l.high / 2.0L, l.low / 2.0L);
}
"""

HYPERBOLIC_TEMPLATE = r"""
//==============================================================================
// @SECTION@.  THE @UPPER@ FAMILY (_@S@)
//==============================================================================


// @SECTION@.1    Internal helpers
//------------------------------------------------------------------------------

// d_internal_math_@S@_scale_pair
//   _value 2^_exponent, the function _which of _x, rounded once to the family,
// for a pair _value of at least 2^-(P/2 + 1) and below 2 and a result in the
// normal range or past it: the pair rounded, then scaled exactly; +inf past the
// largest finite value; and worked out again where the pair does not decide
// (precision/big_functions.h).
D_CONSTEXPR_CPP14_INLINE @T@
d_internal_math_@S@_scale_pair(
    struct dj_internal_math_pair_ldbl  _value,
    int                                _exponent,
    enum dj_internal_math_big_function _which,
    long double                        _x
)
{
    const @T@ value =
        d_internal_math_@S@_round_pair(_value.high, _value.low);

    if (!d_internal_math_@S@_suffices(_value, d_internal_math_spare_ldbl()))
    {
        return d_internal_math_@S@_big_rounded(
            d_internal_math_big_value_ldbl(_which, _x, 0.0L));
    }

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

D_MATH_FN_KERNEL @T@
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
         (a < d_internal_math_slight_ldbl()) )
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
            d_internal_math_@S@_scale_pair(h.sinh_part, h.exponent,
                                           D_INTERNAL_MATH_BIG_SINH, a);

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

D_MATH_FN_KERNEL @T@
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
    if (a < d_internal_math_slight_ldbl())
    {
        return (@T@)1;
    }

    {
        const struct dj_internal_math_sinh_cosh_ldbl h =
            d_internal_math_sinh_cosh_of_ldbl(a);

        return d_internal_math_@S@_scale_pair(h.cosh_part, h.exponent,
                                              D_INTERNAL_MATH_BIG_COSH, a);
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

D_MATH_FN_KERNEL @T@
d_math_@S@_tanh_c(
    @T@ _x
)
{
    const bool        negative = (_x < (@T@)0);
    const long double a        = negative ? -(long double)_x
                                          : (long double)_x;

    // NaN, and the values that are their own hyperbolic tangents
    if ( (_x != _x) ||
         (a < d_internal_math_slight_ldbl()) )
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
        const @T@ value = d_internal_math_@S@_settled(
            t, D_INTERNAL_MATH_BIG_TANH, a, 0.0L);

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

D_MATH_FN_KERNEL @T@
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
         (a < d_internal_math_slight_ldbl()) )
    {
        return _x;
    }

    {
        const struct dj_internal_math_pair_ldbl r =
            d_internal_math_asinh_of_ldbl(a);
        const @T@ value = d_internal_math_@S@_settled(
            r, D_INTERNAL_MATH_BIG_ASINH, a, 0.0L);

        return negative ? -value : value;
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

D_MATH_FN_KERNEL @T@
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

        return d_internal_math_@S@_settled(r, D_INTERNAL_MATH_BIG_ACOSH,
                                           (long double)_x, 0.0L);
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

D_MATH_FN_KERNEL @T@
d_math_@S@_atanh_c(
    @T@ _x
)
{
    const bool        negative = (_x < (@T@)0);
    const long double a        = negative ? -(long double)_x
                                          : (long double)_x;

    // NaN, and the values that are their own
    if ( (_x != _x) ||
         (a < d_internal_math_slight_ldbl()) )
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
        const @T@ value = d_internal_math_@S@_settled(
            r, D_INTERNAL_MATH_BIG_ATANH, a, 0.0L);

        return negative ? -value : value;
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
1.  THE KERNELS (long double and double)
    ------------------------------------
    1.  The hyperbolic sine and cosine
    2.  The inverse hyperbolic functions
    3.  The hyperbolic sine and cosine, in double
    4.  The inverse hyperbolic functions, in double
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
#include "./big_functions.h" // d_internal_math_settled_*
#include "./elementary.h"    // d_internal_math_product_exact_ldbl,
                             // _ratio_ldbl
#include "./exponential.h"   // d_internal_math_exp_split_ldbl
#include "./float_order.h"   // d_internal_math_pow2_*
#include "./math_common.h"   // D_CONSTEXPR_CPP14_INLINE
#include "./power_kernels.h" // d_internal_math_expm1_pair_ldbl,
                             // _log1p_accurate_of_pair_ldbl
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
        "run time. The pure bodies are computed as exact pairs, float's and",
        "double's of doubles and long double's of long doubles, by one text",
        "(S833) - near 0 by their series, further out from exponential.h's",
        "kernels, the inverses from its logarithms - and rounded once to the",
        "family, or, where the pair, good to some 2^-(P + 26) of itself, P that",
        "type's precision, leaves in doubt which of two values is the nearer,",
        "worked out again in 256 bits (precision/big_functions.h): so each is the",
        "correctly rounded value, the same bits whatever long double is, MSVC's",
        "double or a quad's 113 bits (S811, S816). The library's need not be so",
        "close - glibc's are up to three ulps from these - and so the two bodies",
        "can differ in their last bits. C++ before C++11 has no asinh, acosh or",
        "atanh, and there their library bodies are the pure ones.",
    ]
    text = banner("hyperbolic.h", lines, "2026.10.09", "2026.12.27")
    text += "\n" + HYPERBOLIC_HEAD
    text += HYPERBOLIC_KERNELS
    text += kernels_in_double(HYPERBOLIC_KERNELS, 2)
    for i, (suffix, ctype, prefix, prose) in enumerate(FAMILIES):
        upper = prose.upper()
        body = HYPERBOLIC_TEMPLATE.replace("@SECTION@", str(i + 2)).replace("@UPPER@", upper)
        body = body.replace("@CSINH@", {"float": "sinhf", "double": "sinh", "long double": "sinhl"}[ctype])
        body = body.replace("@CCOSH@", {"float": "coshf", "double": "cosh", "long double": "coshl"}[ctype])
        body = body.replace("@CTANH@", {"float": "tanhf", "double": "tanh", "long double": "tanhl"}[ctype])
        body = body.replace("@CASINH@", {"float": "asinhf", "double": "asinh", "long double": "asinhl"}[ctype])
        body = body.replace("@CACOSH@", {"float": "acoshf", "double": "acosh", "long double": "acoshl"}[ctype])
        body = body.replace("@CATANH@", {"float": "atanhf", "double": "atanh", "long double": "atanhl"}[ctype])
        text += instantiate(body, suffix, ctype, prefix, prose, True)
    text += overload_section("5.  ONE NAME FOR EVERY FAMILY (C++)", HYPERBOLIC_OVERLOADS)
    text += HYPERBOLIC_TAIL
    return text
