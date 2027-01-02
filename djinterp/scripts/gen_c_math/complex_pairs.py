"""gen_c_math.complex_pairs - the kernels of the pure complex functions, whose
parts are pairs of long doubles and a power of 2, rounded once by the family
(S811).

One module of scripts/gen_c_math_float.py, which runs them all; see it. The
kernels are written once, in long double, so their names are in final form."""


# a part of a value before its one rounding, and what is done with pairs
CPLX_PARTS = r"""// dj_internal_complex_part_ldbl
//   struct: a part of a value before its one rounding, value 2^exponent, the
// value a pair; an infinity, a NaN or a zero is the pair's high part alone.
struct dj_internal_complex_part_ldbl
{
    struct dj_internal_math_pair_ldbl value;
    int                               exponent;
};

// dj_internal_complex_parts_ldbl
//   struct: a complex value before its one rounding, the real part first.
struct dj_internal_complex_parts_ldbl
{
    struct dj_internal_complex_part_ldbl part[2];
};

// d_internal_complex_is_plain_ldbl
//   whether |_x| is from 2^-32 to 2^32, where the products and quotients of a
// few such values lose nothing at either end of any range: nothing need be
// scaled.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_complex_is_plain_ldbl(
    long double _x
)
{
    const long double a = d_internal_complex_abs_ldbl(_x);

    return ( (a >= 0.00000000023283064365386962890625L) &&
             (a <= 4294967296.0L) );
}

// d_internal_complex_part_of_ldbl
//   _value 2^_exponent as a part.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_complex_part_ldbl
d_internal_complex_part_of_ldbl(
    struct dj_internal_math_pair_ldbl _value,
    int                               _exponent
)
{
    struct dj_internal_complex_part_ldbl result = { { 0.0L, 0.0L }, 0 };

    result.value    = _value;
    result.exponent = _exponent;

    return result;
}

// d_internal_complex_part_exact_ldbl
//   _x itself as a part, an infinity and a NaN too.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_complex_part_ldbl
d_internal_complex_part_exact_ldbl(
    long double _x
)
{
    return d_internal_complex_part_of_ldbl(
        d_internal_math_pair_of_ldbl(_x, 0.0L), 0);
}

// d_internal_complex_part_negated_ldbl
//   -_p, exactly.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_complex_part_ldbl
d_internal_complex_part_negated_ldbl(
    struct dj_internal_complex_part_ldbl _p
)
{
    return d_internal_complex_part_of_ldbl(
        d_internal_math_pair_negated_ldbl(_p.value),
        _p.exponent);
}

// d_internal_complex_part_signed_ldbl
//   _p, a magnitude, with the sign of _s, a zero's sign among them.
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_complex_part_signed_ldbl(
    struct dj_internal_complex_part_ldbl _p,
    long double                          _s
)
{
    return d_internal_math_negative_ldbl(_s) ?
               d_internal_complex_part_negated_ldbl(_p) : _p;
}

// d_internal_complex_parts_of_ldbl
//   _re + i _im.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_complex_parts_ldbl
d_internal_complex_parts_of_ldbl(
    struct dj_internal_complex_part_ldbl _re,
    struct dj_internal_complex_part_ldbl _im
)
{
    struct dj_internal_complex_parts_ldbl result =
        { { { { 0.0L, 0.0L }, 0 }, { { 0.0L, 0.0L }, 0 } } };

    result.part[0] = _re;
    result.part[1] = _im;

    return result;
}

// d_internal_complex_parts_exact_ldbl
//   _re + i _im, each part a long double as it is.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_parts_exact_ldbl(
    long double _re,
    long double _im
)
{
    return d_internal_complex_parts_of_ldbl(
        d_internal_complex_part_exact_ldbl(_re),
        d_internal_complex_part_exact_ldbl(_im));
}

// d_internal_complex_pair_squares_ldbl
//   _a^2 + _b^2, both pairs, as a pair.
D_MATH_FN_KERNEL struct dj_internal_math_pair_ldbl
d_internal_complex_pair_squares_ldbl(
    struct dj_internal_math_pair_ldbl _a,
    struct dj_internal_math_pair_ldbl _b
)
{
    return d_internal_math_pair_sum_ldbl(
        d_internal_math_pair_product_ldbl(_a, _a),
        d_internal_math_pair_product_ldbl(_b, _b));
}

// d_internal_complex_pair_shifted_ldbl
//   _p 2^_k, both its parts exactly, but where one falls below the normal
// numbers.
D_MATH_FN_KERNEL struct dj_internal_math_pair_ldbl
d_internal_complex_pair_shifted_ldbl(
    struct dj_internal_math_pair_ldbl _p,
    int                               _k
)
{
    if (_k == 0)
    {
        return _p;
    }

    return d_internal_math_pair_of_ldbl(
        d_internal_complex_scale_ldbl(_p.high, _k),
        d_internal_complex_scale_ldbl(_p.low, _k));
}

// d_internal_complex_part_product_ldbl
//   _a _b, as a part: the values' product as a pair, the exponents' sum. A
// zero has the product's sign.
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_complex_part_product_ldbl(
    struct dj_internal_complex_part_ldbl _a,
    struct dj_internal_complex_part_ldbl _b
)
{
    const long double high = _a.value.high * _b.value.high;

    // a zero: its sign kept, as the pairs' sums would not
    if (high == 0.0L)
    {
        return d_internal_complex_part_exact_ldbl(high);
    }

    return d_internal_complex_part_of_ldbl(
        d_internal_math_pair_product_ldbl(_a.value, _b.value),
        _a.exponent + _b.exponent);
}

// d_internal_complex_part_scaled_ldbl
//   _x, finite, as m 2^e, so that a subnormal keeps all its bits in what
// follows: a plain _x (is_plain, above) and a zero as they are, and any other
// with 1 <= |m| < 2.
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_complex_part_scaled_ldbl(
    long double _x
)
{
    // a zero has no binade, and a plain value needs none taken out
    if ( (_x == 0.0L) ||
         (d_internal_complex_is_plain_ldbl(_x)) )
    {
        return d_internal_complex_part_exact_ldbl(_x);
    }

    {
        const int e = d_internal_complex_exponent_ldbl(_x);

        return d_internal_complex_part_of_ldbl(
            d_internal_math_pair_of_ldbl(
                d_internal_complex_scale_ldbl(_x, -e), 0.0L), e);
    }
}

// d_internal_complex_little_ldbl
//   2^-((P + 32) / 2): what lies below it has a square that no family's
// rounding sees beside 1. Written out for the precisions there are, exact
// as written, and built for any other.
D_CONSTEXPR_CPP14_INLINE long double
d_internal_complex_little_ldbl(void)
{
#if (LDBL_MANT_DIG == 53)
    // 2^-42
    return 2.27373675443232059478759765625e-13L;
#elif (LDBL_MANT_DIG == 64)
    // 2^-48
    return 3.5527136788005009293556213378906250e-15L;
#elif (LDBL_MANT_DIG == 113)
    // 2^-72
    return 2.11758236813575084767080625169910490512847900390625e-22L;
#else
    return d_internal_math_pow2_ldbl(-((LDBL_MANT_DIG + 32) / 2));
#endif
}

// d_internal_complex_quarter_turns_ldbl
//   _q pi/2 as a pair, _q 0, 1 or 2: pi/2 in two heads of at most 32 bits, exact
// as written, and the rest.
D_MATH_FN_KERNEL struct dj_internal_math_pair_ldbl
d_internal_complex_quarter_turns_ldbl(
    int _q
)
{
    const long double q  = (long double)_q;
    const long double p1 = 1.570796326734125614166259765625L;
    const long double p2 =
        0.00000000006077100506303965976595549136618501506745815277099609375L;
    const long double p3 = 2.022266248795950732399684620094757716476e-21L;

    return d_internal_math_pair_sum_ldbl(
        d_internal_math_two_sum_ldbl(q * p1, q * p2),
        d_internal_math_pair_of_ldbl(q * p3, 0.0L));
}

"""


# the real functions the kernels stand on, each good to some 2^-(P + 26)
# a value's parts as long doubles, which the functions in 256 bits take
CPLX_LONG_OF = r"""// d_internal_complex_long_of_ldbl
//   _z itself, as d_internal_complex_long_of_dbl is of a double's.
D_CONSTEXPR_CPP14_INLINE struct dj_complex_ldbl
d_internal_complex_long_of_ldbl(
    struct dj_complex_ldbl _z
)
{
    return _z;
}

// d_internal_complex_long_of_dbl
//   _z's parts as long doubles, exactly.
D_CONSTEXPR_CPP14_INLINE struct dj_complex_ldbl
d_internal_complex_long_of_dbl(
    struct dj_complex_dbl _z
)
{
    return d_internal_complex_make_ldbl((long double)_z.part[0],
                                        (long double)_z.part[1]);
}

"""

CPLX_PARTS_BASE = r"""// d_internal_complex_part_is_far_ldbl
//   whether _p is infinite, or past 2^30000 or below 2^-30000: past every
// family's range, whatever its bits, and past what the kernels keep apart.
D_MATH_FN_KERNEL bool
d_internal_complex_part_is_far_ldbl(
    struct dj_internal_complex_part_ldbl _p
)
{
    return ( (d_internal_complex_is_inf_ldbl(_p.value.high)) ||
             (_p.exponent > 30000)                           ||
             (_p.exponent < -30000) );
}

// d_internal_complex_exp_of_ldbl
//   e^_x, _x a pair of a magnitude below 2^15, as a part: e to the high part
// (exponential.h's section 1.6), times 1 + l + l^2 / 2, l the low one.
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_complex_exp_of_ldbl(
    struct dj_internal_math_pair_ldbl _x
)
{
    const struct dj_internal_math_exp_split_ldbl e =
        d_internal_math_exp_split_accurate_of_ldbl(_x.high);
    const struct dj_internal_math_pair_ldbl m =
        d_internal_math_pair_of_ldbl(e.y, e.y_lo);

    // the high part alone
    if (_x.low == 0.0L)
    {
        return d_internal_complex_part_of_ldbl(m, e.k);
    }

    return d_internal_complex_part_of_ldbl(
        d_internal_math_pair_product_ldbl(
            m,
            d_internal_math_two_sum_ldbl(
                1.0L, _x.low + ((_x.low * _x.low) / 2.0L))),
        e.k);
}

// d_internal_complex_cis_of_ldbl
//   cos _t + i sin _t, _t a finite pair, as parts: the high part's cosine and
// sine (angle, above) turned by the low part, to its second order where that
// is little beside 1, and by its own cosine and sine otherwise, as where the
// high part is large.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_cis_of_ldbl(
    struct dj_internal_math_pair_ldbl _t
)
{
    const struct dj_internal_math_sin_cos_ldbl a =
        d_internal_math_sin_cos_angle_ldbl(_t.high, 0.0L, 0);
    const long double                 l      = _t.low;
    const long double                 little = d_internal_complex_little_ldbl();
    struct dj_internal_math_pair_ldbl c      = a.cosine;
    struct dj_internal_math_pair_ldbl s      = a.sine;

    if ( (l < little) &&
         (l > -little) )
    {
        const long double half = (l * l) / 2.0L;

        c = d_internal_math_two_sum_ldbl(
            a.cosine.high,
            (a.cosine.low - (l * a.sine.high)) - (half * a.cosine.high));
        s = d_internal_math_two_sum_ldbl(
            a.sine.high,
            (a.sine.low + (l * a.cosine.high)) - (half * a.sine.high));
    }
    else
    {
        const struct dj_internal_math_sin_cos_ldbl b =
            d_internal_math_sin_cos_angle_ldbl(l, 0.0L, 0);

        c = d_internal_math_pair_sum_ldbl(
            d_internal_math_pair_product_ldbl(a.cosine, b.cosine),
            d_internal_math_pair_negated_ldbl(
                d_internal_math_pair_product_ldbl(a.sine, b.sine)));
        s = d_internal_math_pair_sum_ldbl(
            d_internal_math_pair_product_ldbl(a.sine, b.cosine),
            d_internal_math_pair_product_ldbl(a.cosine, b.sine));
    }

    return d_internal_complex_parts_of_ldbl(
        d_internal_complex_part_of_ldbl(c, 0),
        d_internal_complex_part_of_ldbl(s, 0));
}

// d_internal_complex_cis_parts_ldbl
//   cos _y + i sin _y, _y finite, as parts: of a little _y, 1 - y^2 / 2 and y
// (1 - y^2 / 6), y scaled so that a subnormal one keeps its bits.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_cis_parts_ldbl(
    long double _y
)
{
    const long double little = d_internal_complex_little_ldbl();

    if ( (_y < little) &&
         (_y > -little) )
    {
        const struct dj_internal_complex_part_ldbl s =
            d_internal_complex_part_scaled_ldbl(_y);
        const long double square = _y * _y;

        return d_internal_complex_parts_of_ldbl(
            d_internal_complex_part_of_ldbl(
                d_internal_math_pair_of_ldbl(1.0L, -(square / 2.0L)), 0),
            d_internal_complex_part_of_ldbl(
                d_internal_math_pair_of_ldbl(
                    s.value.high, -(s.value.high * (square / 6.0L))),
                s.exponent));
    }

    return d_internal_complex_cis_of_ldbl(
        d_internal_math_pair_of_ldbl(_y, 0.0L));
}

// d_internal_complex_cosh_sinh_ldbl
//   cosh _x and sinh _x, _x finite and not negative, as the two parts: of a
// little _x, 1 + x^2 / 2 and x (1 + x^2 / 6); else hyperbolic.h's pairs (its
// section 1.1), past 23000 at 23000, where even the least value's multiple of
// either has overflowed.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_cosh_sinh_ldbl(
    long double _x
)
{
    if (_x < d_internal_complex_little_ldbl())
    {
        const struct dj_internal_complex_part_ldbl s =
            d_internal_complex_part_scaled_ldbl(_x);
        const long double square = _x * _x;

        return d_internal_complex_parts_of_ldbl(
            d_internal_complex_part_of_ldbl(
                d_internal_math_pair_of_ldbl(1.0L, square / 2.0L), 0),
            d_internal_complex_part_of_ldbl(
                d_internal_math_pair_of_ldbl(
                    s.value.high, s.value.high * (square / 6.0L)),
                s.exponent));
    }

    {
        const struct dj_internal_math_sinh_cosh_ldbl h =
            d_internal_math_sinh_cosh_of_ldbl((_x > 23000.0L) ? 23000.0L : _x);

        return d_internal_complex_parts_of_ldbl(
            d_internal_complex_part_of_ldbl(h.cosh_part, h.exponent),
            d_internal_complex_part_of_ldbl(h.sinh_part, h.exponent));
    }
}

// d_internal_complex_odd_series_ldbl
//   1 + z / 3 + z^2 / 5 + ... of a pair _z, |z| at most 2^-4.6, to the pairs' own
// 2^-2P: atanh(s) over s, z = s^2, and atan(t) over t, z = -t^2.
D_MATH_FN_KERNEL struct dj_internal_math_pair_ldbl
d_internal_complex_odd_series_ldbl(
    struct dj_internal_math_pair_ldbl _z
)
{
    struct dj_internal_math_pair_ldbl result = { 0.0L, 0.0L };
    int                               k      = 0;

    // from the last term that counts in
    for (k = ((4 * LDBL_MANT_DIG) / 9) + 1; k >= 0; --k)
    {
        result = d_internal_math_pair_sum_ldbl(
            d_internal_math_pair_quotient_ldbl(
                d_internal_math_pair_of_ldbl(1.0L, 0.0L),
                d_internal_math_pair_of_ldbl((long double)((2 * k) + 1),
                                             0.0L)),
            d_internal_math_pair_product_ldbl(_z, result));
    }

    return result;
}

// d_internal_complex_log_of_ldbl
//   log((_high + _low) 2^_e), _high normal and positive and _low a pair at most
// its last place, as a pair: exponential.h's (its section 1.7), good to some 2^-(P +
// 30) of itself; or, where _full, to the pairs' own 2^-2P: of _high = m 2^k, m
// from 1/sqrt(2) to sqrt(2), as (e + k) ln 2 + 2 atanh(s), s = (m - 1) / (m +
// 1), ln 2 in two heads of 32 bits, exact as written, and the rest.
D_MATH_FN_KERNEL struct dj_internal_math_pair_ldbl
d_internal_complex_log_of_ldbl(
    long double                       _high,
    struct dj_internal_math_pair_ldbl _low,
    int                               _e,
    bool                              _full
)
{
    if (!_full)
    {
        return d_internal_math_log_accurate_of_pair_ldbl(_high, _low, _e);
    }

    {
        const long double l1 = 0.69314718036912381649017333984375L;
        const long double l2 =
            0.0000000001908214928843070257169500791860627941787242889404296875L;
        const long double l3 = 4.275175589747648888943734018153096518025e-20L;
        const struct dj_internal_math_log_arg_ldbl a =
            d_internal_math_log_arg_normal_ldbl(_high);
        const long double k = (long double)(a.exponent + _e);
        const struct dj_internal_math_pair_ldbl low =
            d_internal_complex_pair_shifted_ldbl(_low, -a.exponent);
        const struct dj_internal_math_pair_ldbl s =
            d_internal_math_pair_quotient_ldbl(
                d_internal_math_pair_sum_ldbl(
                    d_internal_math_two_sum_ldbl(a.m, -1.0L), low),
                d_internal_math_pair_sum_ldbl(
                    d_internal_math_two_sum_ldbl(a.m, 1.0L), low));
        const struct dj_internal_math_pair_ldbl log_m =
            d_internal_math_pair_product_ldbl(
                d_internal_math_pair_of_ldbl(2.0L * s.high, 2.0L * s.low),
                d_internal_complex_odd_series_ldbl(
                    d_internal_math_pair_product_ldbl(s, s)));

        // k l1 and k l2 exact, k l3 by Dekker's product
        return d_internal_math_pair_sum_ldbl(
            d_internal_math_pair_sum_ldbl(
                d_internal_math_two_sum_ldbl(k * l1, k * l2), log_m),
            d_internal_math_product_exact_ldbl(k, l3));
    }
}

// d_internal_complex_atan_of_ldbl
//   _quarters pi/2 + atan(_u), or _quarters pi/2 - atan(_u) where _minus, _u a
// pair in [0, 1], as a pair: elementary.h's (its section 1.5), good to some
// 2^-(P + 30) of itself; or, where _full, to the pairs' own 2^-2P: of u halved
// twice, atan u = 2 atan(u / (1 + sqrt(1 + u^2))), by the series above.
D_MATH_FN_KERNEL struct dj_internal_math_pair_ldbl
d_internal_complex_atan_of_ldbl(
    struct dj_internal_math_pair_ldbl _u,
    int                               _quarters,
    bool                              _minus,
    bool                              _full
)
{
    const struct dj_internal_math_pair_ldbl one =
        d_internal_math_pair_of_ldbl(1.0L, 0.0L);
    struct dj_internal_math_pair_ldbl t = _u;
    int                               i = 0;

    if (!_full)
    {
        return d_internal_math_atan_reduced_ldbl(_u.high, _u.low, _quarters,
                                                 _minus);
    }

    // half the angle, twice
    for (i = 0; i < 2; ++i)
    {
        t = d_internal_math_pair_quotient_ldbl(
            t, d_internal_math_pair_sum_ldbl(
                   one, d_internal_math_sqrt_pair_ldbl(
                            d_internal_math_pair_sum_ldbl(
                                one, d_internal_math_pair_product_ldbl(
                                         t, t)))));
    }

    t = d_internal_math_pair_product_ldbl(
        t, d_internal_complex_odd_series_ldbl(
               d_internal_math_pair_negated_ldbl(
                   d_internal_math_pair_product_ldbl(t, t))));
    t = d_internal_math_pair_of_ldbl(4.0L * t.high, 4.0L * t.low);

    return d_internal_math_pair_sum_ldbl(
        d_internal_complex_quarter_turns_ldbl(_quarters),
        _minus ? d_internal_math_pair_negated_ldbl(t) : t);
}

// d_internal_complex_sum_pair_ldbl
//   the exact sum _w as a pair: its parts do not overlap, the least first, so
// that each step loses only below 2^-2P of the whole.
D_MATH_FN_KERNEL struct dj_internal_math_pair_ldbl
d_internal_complex_sum_pair_ldbl(
    struct dj_internal_math_expansion_ldbl _w
)
{
    struct dj_internal_math_pair_ldbl result = { 0.0L, 0.0L };
    int                               i      = 0;

    for (i = 0; i < _w.count; ++i)
    {
        result = d_internal_math_pair_sum_ldbl(
            result, d_internal_math_pair_of_ldbl(_w.part[i], 0.0L));
    }

    return result;
}

// d_internal_complex_log_of_sum_ldbl
//   log(_w) of an exact sum near 1, _m not 0 and within some places of it: the
// logarithm of _m, and of 1 + (w - m) / m, w - m exact (log_of, above); and
// beside 1 of 1 itself, m's own logarithm being none, so that it keeps the
// precision of what _w is from 1, however near.
D_MATH_FN_KERNEL struct dj_internal_math_pair_ldbl
d_internal_complex_log_of_sum_ldbl(
    struct dj_internal_math_expansion_ldbl _w,
    long double                            _m,
    bool                                   _full
)
{
    const long double beside = 32.0L * LDBL_EPSILON;
    const long double m      = ( (_m > (1.0L - beside)) &&
                                 (_m < (1.0L + beside)) ) ? 1.0L : _m;

    return d_internal_complex_log_of_ldbl(
        m,
        d_internal_complex_sum_pair_ldbl(
            d_internal_math_expansion_grow_ldbl(_w, -m)),
        0, _full);
}

// d_internal_complex_log_abs_ldbl
//   log |_x + i _y|, both finite and one not 0, as a part: half the logarithm
// of |z|^2 (log_of, above), which is summed exactly where it is from 1/2 to 2,
// and elsewhere scaled, to 2^-2P of it; where the larger part is 1 and the
// other, y, little, y^2 / 2 - y^4 / 4.
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_complex_log_abs_ldbl(
    long double _x,
    long double _y,
    bool        _full
)
{
    const long double a      = d_internal_complex_abs_ldbl(_x);
    const long double b      = d_internal_complex_abs_ldbl(_y);
    const long double big    = (a > b) ? a : b;
    const long double lesser = (a > b) ? b : a;

    // 1 and a little part: log(1 + y^2) / 2
    if ( (big == 1.0L) &&
         (lesser < d_internal_complex_little_ldbl()) )
    {
        const struct dj_internal_complex_part_ldbl s =
            d_internal_complex_part_scaled_ldbl(lesser);
        const struct dj_internal_math_pair_ldbl square =
            d_internal_math_product_exact_ldbl(s.value.high, s.value.high);

        // y^2 / 2 - y^4 / 4
        return d_internal_complex_part_of_ldbl(
            d_internal_math_two_sum_ldbl(
                square.high,
                square.low - (square.high * ((lesser * lesser) / 2.0L))),
            (2 * s.exponent) - 1);
    }

    // near the unit circle: |z|^2 exactly
    if ( (big >= 0.5L) &&
         (big <= 1.5L) )
    {
        const struct dj_internal_math_pair_ldbl bb =
            d_internal_math_product_exact_ldbl(big, big);
        const struct dj_internal_math_pair_ldbl ll =
            d_internal_math_product_exact_ldbl(lesser, lesser);
        const long double m = bb.high + ll.high;

        if ( (m >= 0.5L) &&
             (m <= 2.0L) )
        {
            struct dj_internal_math_expansion_ldbl w    = { { 0.0L }, 0 };
            struct dj_internal_math_pair_ldbl      half = { 0.0L, 0.0L };

            w    = d_internal_math_expansion_grow_ldbl(w, ll.low);
            w    = d_internal_math_expansion_grow_ldbl(w, ll.high);
            w    = d_internal_math_expansion_grow_ldbl(w, bb.low);
            w    = d_internal_math_expansion_grow_ldbl(w, bb.high);
            half = d_internal_complex_log_of_sum_ldbl(w, m, _full);

            return d_internal_complex_part_of_ldbl(half, -1);
        }
    }

    {
        const int e = d_internal_complex_exponent_ldbl(big);
        const long double sb = d_internal_complex_scale_ldbl(big, -e);
        const long double sl = d_internal_complex_scale_ldbl(lesser, -e);
        const struct dj_internal_math_pair_ldbl square =
            d_internal_complex_pair_squares_ldbl(
                d_internal_math_pair_of_ldbl(sb, 0.0L),
                d_internal_math_pair_of_ldbl(sl, 0.0L));

        return d_internal_complex_part_of_ldbl(
            d_internal_complex_log_of_ldbl(
                square.high,
                d_internal_math_pair_of_ldbl(square.low, 0.0L), 2 * e,
                _full), -1);
    }
}

// d_internal_complex_arg_of_ldbl
//   the angle of _x + i _y, parts, _y not negative and not both 0, as a part,
// in [0, pi]: the arc-tangent of the lesser of |x| and y over the greater
// (atan_of, above), in _x's quadrant; the quotient itself where one part is far
// below the other, an angle from 0, pi/2 or pi.
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_complex_arg_of_ldbl(
    struct dj_internal_complex_part_ldbl _x,
    struct dj_internal_complex_part_ldbl _y,
    bool                                 _full
)
{
    const bool left = (_x.value.high < 0.0L);

    // the real axis
    if (_y.value.high == 0.0L)
    {
        return d_internal_complex_part_of_ldbl(
            left ? d_internal_complex_quarter_turns_ldbl(2)
                 : d_internal_math_pair_of_ldbl(0.0L, 0.0L), 0);
    }

    // the imaginary axis
    if (_x.value.high == 0.0L)
    {
        return d_internal_complex_part_of_ldbl(
            d_internal_complex_quarter_turns_ldbl(1), 0);
    }

    // both plain, at one power of 2: nothing to scale
    if ( (_x.exponent == _y.exponent)                       &&
         (d_internal_complex_is_plain_ldbl(_x.value.high))  &&
         (d_internal_complex_is_plain_ldbl(_y.value.high)) )
    {
        const struct dj_internal_math_pair_ldbl x =
            left ? d_internal_math_pair_negated_ldbl(_x.value) : _x.value;
        const bool steep = (_y.value.high > x.high);

        return d_internal_complex_part_of_ldbl(
            d_internal_complex_atan_of_ldbl(
                steep ? d_internal_math_pair_quotient_ldbl(x, _y.value)
                      : d_internal_math_pair_quotient_ldbl(_y.value, x),
                steep ? 1 : (left ? 2 : 0), steep ? (!left) : left, _full),
            0);
    }

    {
        const int ex = d_internal_complex_exponent_ldbl(_x.value.high);
        const int ey = d_internal_complex_exponent_ldbl(_y.value.high);
        // |x| and y, each in [1, 2), and y / |x| their quotient's 2^d
        const struct dj_internal_math_pair_ldbl x =
            d_internal_complex_pair_shifted_ldbl(
                left ? d_internal_math_pair_negated_ldbl(_x.value)
                     : _x.value, -ex);
        const struct dj_internal_math_pair_ldbl y =
            d_internal_complex_pair_shifted_ldbl(_y.value, -ey);
        const int d       = (_y.exponent + ey) - (_x.exponent + ex);
        const int far_off = _full ? (LDBL_MAX_EXP / 3)
                                  : (((LDBL_MANT_DIG + 32) / 2) + 1);

        // y far below |x|: y / x, or pi less it
        if (d < -far_off)
        {
            const struct dj_internal_math_pair_ldbl t =
                d_internal_math_pair_quotient_ldbl(y, x);

            if (!left)
            {
                return d_internal_complex_part_of_ldbl(t, d);
            }

            return d_internal_complex_part_of_ldbl(
                d_internal_math_pair_sum_ldbl(
                    d_internal_complex_quarter_turns_ldbl(2),
                    d_internal_math_pair_negated_ldbl(
                        d_internal_complex_pair_shifted_ldbl(t, d))), 0);
        }

        // |x| far below y: pi/2 less x / y
        if (d > far_off)
        {
            const struct dj_internal_math_pair_ldbl s =
                d_internal_complex_pair_shifted_ldbl(
                    d_internal_math_pair_quotient_ldbl(x, y), -d);

            return d_internal_complex_part_of_ldbl(
                d_internal_math_pair_sum_ldbl(
                    d_internal_complex_quarter_turns_ldbl(1),
                    left ? s : d_internal_math_pair_negated_ldbl(s)), 0);
        }

        {
            const struct dj_internal_math_pair_ldbl v =
                d_internal_complex_pair_shifted_ldbl(y, d);
            // past the diagonal x / y, and a quarter turn less it or more
            const bool steep = (v.high > x.high);
            const struct dj_internal_math_pair_ldbl u =
                steep ? d_internal_math_pair_quotient_ldbl(x, v)
                      : d_internal_math_pair_quotient_ldbl(v, x);

            return d_internal_complex_part_of_ldbl(
                d_internal_complex_atan_of_ldbl(
                    u, steep ? 1 : (left ? 2 : 0), steep ? (!left) : left,
                    _full), 0);
        }
    }
}

"""


# the one rounding, a family's
CPLX_PARTS_ROUNDED = r"""// d_internal_complex_part_rounded_@S@
//   _p rounded once to @T@: where it is a normal value of any family, the pair
// times its power of 2, exact, and otherwise, into the subnormals and past
// the largest finite value too, by the exponential's scaling (its section
// 4.1); a zero, an infinity and a NaN as they are.
D_MATH_FN_KERNEL @T@
d_internal_complex_part_rounded_@S@(
    struct dj_internal_complex_part_ldbl _p
)
{
    const bool        negative = (_p.value.high < 0.0L);
    const long double high     = negative ? -_p.value.high : _p.value.high;
    const long double low      = negative ? -_p.value.low : _p.value.low;

    // from 2^-96 to 2^96
    if ( (d_internal_complex_is_plain_ldbl(high)) &&
         (_p.exponent >= -64)                     &&
         (_p.exponent <= 64) )
    {
        return d_internal_math_round_pair_@S@(_p.value.high, _p.value.low) *
               d_internal_math_pow2_@S@(_p.exponent);
    }

    // a zero, an infinity or a NaN: no binade to scale
    if ( (!(high > 0.0L)) ||
         (d_internal_complex_is_inf_ldbl(high)) )
    {
        return (@T@)_p.value.high;
    }

    {
        const struct dj_internal_math_log_arg_ldbl a =
            d_internal_math_log_arg_normal_ldbl(high);
        struct dj_internal_math_exp_split_ldbl split = { 1.0L, 0.0L, 0 };
        @T@ value = (@T@)0;

        split.y    = a.m;
        split.y_lo = d_internal_complex_scale_ldbl(low, -a.exponent);
        split.k    = _p.exponent + a.exponent;
        value      = d_internal_math_exp_scale_@S@(split);

        return negative ? -value : value;
    }
}

// d_internal_complex_parts_rounded_@S@
//   _p, each part rounded once to @T@.
D_CONSTEXPR_CPP14_INLINE struct dj_complex_@S@
d_internal_complex_parts_rounded_@S@(
    struct dj_internal_complex_parts_ldbl _p
)
{
    return d_internal_complex_make_@S@(
        d_internal_complex_part_rounded_@S@(_p.part[0]),
        d_internal_complex_part_rounded_@S@(_p.part[1]));
}

// d_internal_complex_part_suffices_@S@
//   whether _p, off by less than 2^-(P + 1) _spare of itself, may be rounded to
// @NAME@ as it is (d_internal_math_suffices_@S@, precision/big_functions.h):
// where it is no normal value of every family, where the parts as far off on
// either side round alike; and a zero, an infinity and a NaN, but where _spare is
// past 1.
D_MATH_FN_KERNEL bool
d_internal_complex_part_suffices_@S@(
    struct dj_internal_complex_part_ldbl _p,
    long double                          _spare
)
{
    const long double high   = d_internal_complex_abs_ldbl(_p.value.high);
    const long double margin = high * ((LDBL_EPSILON * 0.5L) * _spare);
    struct dj_internal_complex_part_ldbl under = _p;
    struct dj_internal_complex_part_ldbl over  = _p;

    // a zero, an infinity or a NaN: exact, but for a zero of terms that cancel
    if ( (!(high > 0.0L)) ||
         (d_internal_complex_is_inf_ldbl(high)) )
    {
        return ( (_spare <= 1.0L) ||
                 (D_CFG_MATH_LAST_PHASE == D_CFG_MATH_LAST_PHASE_NEVER) );
    }

    // a normal value, from 2^-96 to 2^96, and where the knob leaves nothing to
    // ask
    if ( ( (d_internal_complex_is_plain_ldbl(high)) &&
           (_p.exponent >= -64)                     &&
           (_p.exponent <= 64) ) ||
         (D_CFG_MATH_LAST_PHASE != D_CFG_MATH_LAST_PHASE_NEEDED) )
    {
        return d_internal_math_suffices_@S@(_p.value, _spare);
    }

    under.value = d_internal_math_two_sum_ldbl(_p.value.high,
                                               _p.value.low - margin);
    over.value  = d_internal_math_two_sum_ldbl(_p.value.high,
                                               _p.value.low + margin);

    return ( (_spare <= 1.0L) &&
             (d_internal_complex_part_rounded_@S@(under) ==
              d_internal_complex_part_rounded_@S@(over)) );
}

// d_internal_complex_part_settled_@S@
//   _b rounded to @NAME@ with _p's sign, which at a branch cut is the zero's,
// or its own where _own; and where both are 0 exactly, _p itself, the sign as
// its own steps leave it, by quarter turns or on an axis.
D_MATH_FN_KERNEL @T@
d_internal_complex_part_settled_@S@(
    struct dj_internal_math_big_dbl      _b,
    struct dj_internal_complex_part_ldbl _p,
    bool                                 _own
)
{
    const @T@ value = d_internal_math_big_rounded_@S@(_b);
    // a zero's own sign gone too
    const @T@ magnitude = (value < (@T@)0) ? -value : (value + (@T@)0);

    if ( (_p.value.high == 0.0L) &&
         (d_internal_math_big_is_zero_dbl(_b)) )
    {
        return (@T@)_p.value.high;
    }

    if (_own)
    {
        return value;
    }

    return (_p.value.high < 0.0L) ? -magnitude : magnitude;
}

// d_internal_complex_parts_settled_@S@
//   _p, the parts of the function _which of _z, or of _z and _w, each off by
// less than 2^-(P + 1) of its _spare of itself, rounded once to @NAME@: as it is
// where that suffices, and otherwise from the function worked out again in 256
// bits (section 2.4, S816). A zero, infinite or NaN argument's parts are exact
// or constants that their pairs tell, and a part far past every family's range
// is an infinity or a zero whatever its bits, where its sign is known.
D_MATH_FN_KERNEL struct dj_complex_@S@
d_internal_complex_parts_settled_@S@(
    struct dj_internal_complex_parts_ldbl _p,
    long double                           _spare_re,
    long double                           _spare_im,
    enum dj_internal_complex_big          _which,
    struct dj_complex_ldbl                _z,
    struct dj_complex_ldbl                _w
)
{
    const bool re = d_internal_complex_part_suffices_@S@(_p.part[0], _spare_re);
    const bool im = d_internal_complex_part_suffices_@S@(_p.part[1], _spare_im);
    struct dj_complex_@S@ result = d_internal_complex_parts_rounded_@S@(_p);

    if ( ( (re) &&
           (im) )                                               ||
         (!d_internal_complex_finite_ldbl(_z))                  ||
         (!d_internal_complex_finite_ldbl(_w))                  ||
         ( (_z.part[0] == 0.0L) &&
           (_z.part[1] == 0.0L) )                               ||
         ( ( (d_internal_complex_part_is_far_ldbl(_p.part[0])) ||
             (d_internal_complex_part_is_far_ldbl(_p.part[1])) ) &&
           (_spare_re <= 1.0L)                                   &&
           (_spare_im <= 1.0L) ) )
    {
        return result;
    }

    {
        const struct dj_internal_math_big_two_dbl b =
            d_internal_complex_big_value_ldbl(
                _which, d_internal_complex_long_of_ldbl(_z),
                d_internal_complex_long_of_ldbl(_w));

        if (!re)
        {
            result.part[0] =
                d_internal_complex_part_settled_@S@(b.part[0], _p.part[0],
                                                    (_spare_re > 1.0L));
        }

        if (!im)
        {
            result.part[1] =
                d_internal_complex_part_settled_@S@(b.part[1], _p.part[1],
                                                    (_spare_im > 1.0L));
        }
    }

    return result;
}

"""


# whole powers, by repeated squaring in pairs (S370)
CPLX_PARTS_POWERS = r"""// dj_internal_complex_power_ldbl
//   struct: a whole power as it is formed, (re + i im) 2^e, each part a pair,
// high + low, carried to some 2^-2P of the larger part (S370).
struct dj_internal_complex_power_ldbl
{
    struct dj_internal_math_pair_ldbl re;
    struct dj_internal_math_pair_ldbl im;
    long                              e;
};

// d_internal_complex_power_of_ldbl
//   _u, a value of modulus 1 whose parts have the exponent 0, as such a power.
D_MATH_FN_KERNEL struct dj_internal_complex_power_ldbl
d_internal_complex_power_of_ldbl(
    struct dj_internal_complex_parts_ldbl _u
)
{
    struct dj_internal_complex_power_ldbl result =
        { { 0.0L, 0.0L }, { 0.0L, 0.0L }, 0L };

    result.re = _u.part[0].value;
    result.im = _u.part[1].value;

    return result;
}

// d_internal_complex_pair_dot_ldbl
//   _a _b + _c _d, each operand a pair, as a pair, by elementary.h's products
// and sums of pairs: to some 2^-2P of the larger term. Where the sum is exactly
// 0, the highs' own formula's zero, so that its sign is the one
// d_complex_mul_ldbl's exact products give (section 2.3).
D_MATH_FN_KERNEL struct dj_internal_math_pair_ldbl
d_internal_complex_pair_dot_ldbl(
    struct dj_internal_math_pair_ldbl _a,
    struct dj_internal_math_pair_ldbl _b,
    struct dj_internal_math_pair_ldbl _c,
    struct dj_internal_math_pair_ldbl _d
)
{
    struct dj_internal_math_pair_ldbl s = d_internal_math_pair_sum_ldbl(
        d_internal_math_pair_product_ldbl(_a, _b),
        d_internal_math_pair_product_ldbl(_c, _d));

    // exactly 0: the formula's zero, with its sign
    if (s.high == 0.0L)
    {
        const long double t = (_a.high * _b.high) + (_c.high * _d.high);

        s.high = (t == 0.0L) ? t : 0.0L;
        s.low  = 0.0L;
    }

    return s;
}

// d_internal_complex_power_times_ldbl
//   _m _w, as pairs: (a + bi)(c + di) = (ac - bd) + (ad + bc)i, each part by
// d_internal_complex_pair_dot_ldbl, its terms in d_complex_mul_ldbl's order;
// _m's exponent kept.
D_MATH_FN_KERNEL struct dj_internal_complex_power_ldbl
d_internal_complex_power_times_ldbl(
    struct dj_internal_complex_power_ldbl _m,
    struct dj_internal_complex_power_ldbl _w
)
{
    struct dj_internal_complex_power_ldbl result = _m;

    result.re = d_internal_complex_pair_dot_ldbl(
        _m.re, _w.re, d_internal_math_pair_negated_ldbl(_m.im), _w.im);
    result.im = d_internal_complex_pair_dot_ldbl(_m.re, _w.im, _m.im, _w.re);

    return result;
}

// d_internal_complex_power_inverse_ldbl
//   1 / _m, as pairs, as d_complex_div_ldbl takes 1 over _m: the conjugate over
// the squared modulus n = re^2 + im^2, a pair in [1, 8) where _m's larger part
// lies in [1, 2), so that neither part exceeds it; where a part is exactly 0,
// the formula's own zero over n, so that its sign is the division's (S382).
// _m's exponent kept.
D_MATH_FN_KERNEL struct dj_internal_complex_power_ldbl
d_internal_complex_power_inverse_ldbl(
    struct dj_internal_complex_power_ldbl _m
)
{
    const struct dj_internal_math_pair_ldbl n =
        d_internal_complex_pair_dot_ldbl(_m.re, _m.re, _m.im, _m.im);
    // the numerator (1 + 0i)(re - im i): 1 re + 0 im, and 0 re - 1 im
    const struct dj_internal_math_pair_ldbl re =
        (_m.re.high == 0.0L)
            ? d_internal_math_pair_of_ldbl(
                  (1.0L * _m.re.high) + (0.0L * _m.im.high), 0.0L)
            : _m.re;
    const struct dj_internal_math_pair_ldbl im =
        (_m.im.high == 0.0L)
            ? d_internal_math_pair_of_ldbl(
                  (0.0L * _m.re.high) + (-1.0L * _m.im.high), 0.0L)
            : d_internal_math_pair_negated_ldbl(_m.im);
    struct dj_internal_complex_power_ldbl result = _m;

    result.re = d_internal_math_pair_quotient_ldbl(re, n);
    result.im = d_internal_math_pair_quotient_ldbl(im, n);

    return result;
}

// d_internal_complex_power_rescaled_ldbl
//   _m with the binade E of its larger part's high taken out of both parts,
// high and low, exactly, and added to its exponent: that part into [1, 2),
// so that the next product neither overflows nor underflows but far below
// it. _m not 0.
D_MATH_FN_KERNEL struct dj_internal_complex_power_ldbl
d_internal_complex_power_rescaled_ldbl(
    struct dj_internal_complex_power_ldbl _m
)
{
    const long double a = d_internal_complex_abs_ldbl(_m.re.high);
    const long double b = d_internal_complex_abs_ldbl(_m.im.high);
    const int k = d_internal_complex_exponent_ldbl((a > b) ? a : b);
    struct dj_internal_complex_power_ldbl result = _m;

    result.re = d_internal_math_pair_of_ldbl(
        d_internal_complex_scale_ldbl(_m.re.high, -k),
        d_internal_complex_scale_ldbl(_m.re.low, -k));
    result.im = d_internal_math_pair_of_ldbl(
        d_internal_complex_scale_ldbl(_m.im.high, -k),
        d_internal_complex_scale_ldbl(_m.im.low, -k));
    result.e  = _m.e + (long)k;

    return result;
}

// d_internal_complex_pow_int_pairs_ldbl
//   _z^_n, _z finite and not 0, _n an int not 0, as pairs and a power of 2:
// repeated squaring from the exponent's highest bit down, as the matrix
// power is (S262), each product of pairs and rescaled after it so that no
// step overflows or underflows, the exponent clamped where the result is
// certainly an infinity or 0; for _n < 0, 1 / z^|n| at the end, as pairs.
// Each product is within some 2^-2P of its larger part, so that a part that
// cancels keeps its own precision to within that, and a power exact in twice
// long double's precision comes exactly (S370).
D_MATH_FN_KERNEL struct dj_internal_complex_power_ldbl
d_internal_complex_pow_int_pairs_ldbl(
    struct dj_complex_ldbl _z,
    int                    _n
)
{
    const unsigned count = (_n < 0) ? (0u - (unsigned)_n)
                                    : (unsigned)_n;
    // past every family's range and what part_is_far says is past it
    const long     limit = 100000L;
    const int      e0    = d_internal_complex_magnitude_exponent_ldbl(_z);
    const struct dj_complex_ldbl z =
        d_internal_complex_scaled_by_ldbl(_z, -e0);
    struct dj_internal_complex_power_ldbl base =
        { { 0.0L, 0.0L }, { 0.0L, 0.0L }, 0L };
    struct dj_internal_complex_power_ldbl m =
        { { 0.0L, 0.0L }, { 0.0L, 0.0L }, 0L };
    unsigned bit = 1u;

    base.re = d_internal_math_pair_of_ldbl(z.part[0], 0.0L);
    base.im = d_internal_math_pair_of_ldbl(z.part[1], 0.0L);
    base.e  = (long)e0;
    m       = base;

    // the highest bit
    while ((bit <= (count / 2u)) && (bit < 0x40000000u))
    {
        bit = bit * 2u;
    }

    for (bit = bit / 2u; bit > 0u; bit = bit / 2u)
    {
        m   = d_internal_complex_power_times_ldbl(m, m);
        m.e = 2L * m.e;
        m   = d_internal_complex_power_rescaled_ldbl(m);

        if ((count & bit) != 0u)
        {
            m   = d_internal_complex_power_times_ldbl(m, base);
            m.e = m.e + (long)e0;
            m   = d_internal_complex_power_rescaled_ldbl(m);
        }

        // far past either end: the clamp keeps e in a long
        if (m.e > limit)
        {
            m.e = limit;
        }
        else if (m.e < -limit)
        {
            m.e = -limit;
        }
    }

    if (_n < 0)
    {
        m   = d_internal_complex_power_inverse_ldbl(m);
        m.e = -m.e;
    }

    return m;
}

// d_internal_complex_pow_int_parts_ldbl
//   _z^_n (pow_int_pairs, above) as parts.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_pow_int_parts_ldbl(
    struct dj_complex_ldbl _z,
    int                    _n
)
{
    const struct dj_internal_complex_power_ldbl m =
        d_internal_complex_pow_int_pairs_ldbl(_z, _n);

    return d_internal_complex_parts_of_ldbl(
        d_internal_complex_part_of_ldbl(m.re, (int)m.e),
        d_internal_complex_part_of_ldbl(m.im, (int)m.e));
}

"""


# exp, log, sqrt and pow
CPLX_PARTS_PURE = r"""// d_internal_complex_exp_parts_ldbl
//   e^_z: e^x (cos y + i sin y), and Annex G's values (G.6.3.1) where a part
// is an infinity or a NaN: conj(exp z) = exp(conj z) throughout.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_exp_parts_ldbl(
    struct dj_complex_ldbl _z
)
{
    const long double x   = _z.part[0];
    const long double y   = _z.part[1];
    const long double nan = d_internal_math_nan_ldbl();
    const long double inf = d_internal_math_infinity_ldbl();

    // x a NaN: itself, and a zero imaginary part or a NaN
    if (x != x)
    {
        return d_internal_complex_parts_exact_ldbl(x, (y == 0.0L) ? y : x);
    }

    // y infinite or NaN
    if ( (y != y) ||
         (d_internal_complex_is_inf_ldbl(y)) )
    {
        // -inf: +-0 +- i0; +inf: +-inf + iNaN; finite x: NaNs
        if (d_internal_complex_is_inf_ldbl(x))
        {
            if (x < 0.0L)
            {
                return d_internal_complex_parts_exact_ldbl(0.0L, 0.0L);
            }

            return d_internal_complex_parts_exact_ldbl(x, nan);
        }

        return d_internal_complex_parts_exact_ldbl(nan, nan);
    }

    {
        const struct dj_internal_complex_parts_ldbl a =
            d_internal_complex_cis_parts_ldbl(y);
        const long double c = a.part[0].value.high;

        // past either end of the range, whatever y: infinities or zeros in
        // the angle's directions, and y's zero
        if ( (x > 23000.0L) ||
             (x < -23000.0L) )
        {
            const long double m = (x > 0.0L) ? inf : 0.0L;

            return d_internal_complex_parts_exact_ldbl(
                d_internal_complex_copysign_ldbl(m, c),
                (y == 0.0L) ?
                    y : d_internal_complex_copysign_ldbl(
                            m, a.part[1].value.high));
        }

        {
            const struct dj_internal_complex_part_ldbl e =
                d_internal_complex_exp_of_ldbl(
                    d_internal_math_pair_of_ldbl(x, 0.0L));

            return d_internal_complex_parts_of_ldbl(
                d_internal_complex_part_product_ldbl(e, a.part[0]),
                d_internal_complex_part_product_ldbl(e, a.part[1]));
        }
    }
}

// d_internal_complex_log_to_ldbl
//   log _z: log |z| + i arg z, where _full to the pairs' own precision (log_of
// and atan_of, above), with Annex G's values (G.6.3.2): log(+-0 + i0) is -inf +
// i0 or i pi, an infinite part gives +inf and atan2's angle, a NaN with a
// finite part NaNs.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_log_to_ldbl(
    struct dj_complex_ldbl _z,
    bool                   _full
)
{
    const long double x      = _z.part[0];
    const long double y      = _z.part[1];
    const long double inf    = d_internal_math_infinity_ldbl();
    const bool        far_x  = d_internal_complex_is_inf_ldbl(x);
    const bool        far_y  = d_internal_complex_is_inf_ldbl(y);
    const bool        zero   = ( (x == 0.0L) &&
                                 (y == 0.0L) );

    // a NaN part: +inf beside an infinite one, NaNs otherwise
    if ( (x != x) ||
         (y != y) )
    {
        const long double nan = d_internal_math_nan_ldbl();

        return d_internal_complex_parts_exact_ldbl((far_x || far_y) ? inf : nan,
                                                   nan);
    }

    {
        // an infinite part as +-1, a finite one beside it, and a zero x,
        // as +-1 or a zero of its sign, so that the angle is atan2's
        const bool        infinite = ( (far_x) ||
                                       (far_y) );
        const long double u =
            infinite ? (far_x ? 1.0L : 0.0L)
                     : (zero ? 1.0L : d_internal_complex_abs_ldbl(x));
        const long double v =
            infinite ? (far_y ? 1.0L : 0.0L) : d_internal_complex_abs_ldbl(y);
        const struct dj_internal_complex_part_ldbl angle =
            d_internal_complex_arg_of_ldbl(
                d_internal_complex_part_exact_ldbl(
                    d_internal_complex_copysign_ldbl(u, x)),
                d_internal_complex_part_exact_ldbl(v), _full);

        return d_internal_complex_parts_of_ldbl(
            zero ? d_internal_complex_part_exact_ldbl(-inf)
                 : (infinite ? d_internal_complex_part_exact_ldbl(inf)
                             : d_internal_complex_log_abs_ldbl(x, y, _full)),
            d_internal_complex_part_signed_ldbl(angle, y));
    }
}

// d_internal_complex_log_parts_ldbl
//   log _z (above), as each family rounds it.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_log_parts_ldbl(
    struct dj_complex_ldbl _z
)
{
    return d_internal_complex_log_to_ldbl(_z, false);
}

// d_internal_complex_sqrt_parts_ldbl
//   sqrt _z, the principal root, Kahan's: t = sqrt((|x| + |z|) / 2), then
// (t, y / 2t) for x >= 0 and (|y| / 2t, +-t) for x < 0, the sign y's; both
// parts scaled by an even power of 2 before, and y by its own binade for the
// quotient. Annex G's values (G.6.4.2): an infinite y gives +inf + i y, a NaN
// with a finite part NaNs, -inf gives +0 + i(+-inf) and +inf gives +inf +
// i(+-0).
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_sqrt_parts_ldbl(
    struct dj_complex_ldbl _z
)
{
    const long double x   = _z.part[0];
    const long double y   = _z.part[1];
    const long double inf = d_internal_math_infinity_ldbl();

    // an infinite imaginary part, x anything: +inf + i y
    if (d_internal_complex_is_inf_ldbl(y))
    {
        return d_internal_complex_parts_exact_ldbl(inf, y);
    }

    // x infinite
    if (d_internal_complex_is_inf_ldbl(x))
    {
        // -inf: NaN +- i inf for a NaN y, else +0 + i(+-inf)
        if (x < 0.0L)
        {
            if (y != y)
            {
                return d_internal_complex_parts_exact_ldbl(y, inf);
            }

            return d_internal_complex_parts_exact_ldbl(
                0.0L, d_internal_complex_copysign_ldbl(inf, y));
        }

        // +inf: +inf + iNaN, or +inf + i(+-0)
        if (y != y)
        {
            return d_internal_complex_parts_exact_ldbl(x, y);
        }

        return d_internal_complex_parts_exact_ldbl(
            x, d_internal_complex_copysign_ldbl(0.0L, y));
    }

    // a NaN with the rest finite: NaNs
    if ( (x != x) ||
         (y != y) )
    {
        const long double nan = d_internal_math_nan_ldbl();

        return d_internal_complex_parts_exact_ldbl(nan, nan);
    }

    // zero: +0 and y's zero
    if ( (x == 0.0L) &&
         (y == 0.0L) )
    {
        return d_internal_complex_parts_exact_ldbl(0.0L, y);
    }

    {
        const int e = d_internal_complex_magnitude_exponent_ldbl(_z);
        // half the even binade at or below the larger part's
        const int h = (e - (((e % 2) + 2) % 2)) / 2;
        const struct dj_internal_math_pair_ldbl a =
            d_internal_math_pair_of_ldbl(
                d_internal_complex_scale_ldbl(d_internal_complex_abs_ldbl(x),
                                              -2 * h), 0.0L);
        const struct dj_internal_math_pair_ldbl b =
            d_internal_math_pair_of_ldbl(
                d_internal_complex_scale_ldbl(d_internal_complex_abs_ldbl(y),
                                              -2 * h), 0.0L);
        const struct dj_internal_math_pair_ldbl twice =
            d_internal_math_pair_sum_ldbl(
                a, d_internal_math_sqrt_pair_ldbl(
                       d_internal_complex_pair_squares_ldbl(a, b)));
        const struct dj_internal_math_pair_ldbl t =
            d_internal_math_sqrt_pair_ldbl(
                d_internal_math_pair_of_ldbl(twice.high / 2.0L,
                                             twice.low / 2.0L));
        // |y| / 2t, y's own binade kept apart
        const struct dj_internal_complex_part_ldbl v =
            d_internal_complex_part_scaled_ldbl(
                d_internal_complex_abs_ldbl(y));
        const struct dj_internal_complex_part_ldbl other =
            d_internal_complex_part_of_ldbl(
                d_internal_math_pair_quotient_ldbl(v.value, t),
                (v.exponent - h) - 1);
        const struct dj_internal_complex_part_ldbl root =
            d_internal_complex_part_of_ldbl(t, h);

        if (x >= 0.0L)
        {
            return d_internal_complex_parts_of_ldbl(
                root, d_internal_complex_part_signed_ldbl(other, y));
        }

        return d_internal_complex_parts_of_ldbl(
            other, d_internal_complex_part_signed_ldbl(root, y));
    }
}

// d_internal_complex_turn_parts_ldbl
//   cos(pi t) + i sin(pi t), t = _a, or _a / 2 where _half, for any finite _a: t
// less its nearest even integer, exact, into [-1, 1], and by its octant there its
// distance r from 0, 1/2 or 1, exact by Sterbenz's lemma, times pi as a pair, so
// that the angle is small and accurate and 0, 1/2 and 1 give their exact values.
// Below 2^-100 the sine is the angle, a part of its own power of 2, where a
// subnormal _a, or its half, would lose bits.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_turn_parts_ldbl(
    long double _a,
    bool        _half
)
{
    // pi = pi_hi + pi_lo, pi_hi cut to 32 bits: exact as written
    const long double pi_hi = 3.14159265346825122833251953125L;
    const long double pi_lo = 1.215420101301238520295028841971693993751e-10L;
    const long double size  = d_internal_complex_abs_ldbl(_a);

    if ( (size > 0.0L) &&
         (size < d_internal_math_pow2_ldbl(-100)) )
    {
        const int e = LDBL_MAX_EXP / 2;

        return d_internal_complex_parts_of_ldbl(
            d_internal_complex_part_exact_ldbl(1.0L),
            d_internal_complex_part_of_ldbl(
                d_internal_math_pair_product_ldbl(
                    d_internal_math_pair_of_ldbl(
                        _a * d_internal_math_pow2_ldbl(e), 0.0L),
                    d_internal_math_pair_of_ldbl(pi_hi, pi_lo)),
                _half ? (-e - 1) : -e));
    }

    {
        const long double t        = _half ? (_a / 2.0L) : _a;
        const long double half     = t / 2.0L;
        // t / 2 + 1/2 rounded down: 0 for the value just below 1/2, where the sum
        // would round to 1, and t / 2 itself where that can only be whole
        const long double k        =
            ( (half < 0.5L) &&
              (half >= -0.5L) )
                ? 0.0L
                : ( (d_internal_complex_abs_ldbl(half) >= (1.0L / LDBL_EPSILON))
                        ? half
                        : d_internal_math_floor_pure_ldbl(half + 0.5L) );
        const long double whole    = t - (2.0L * k);
        const bool        negative = d_internal_math_negative_ldbl(whole);
        const long double w        = negative ? -whole : whole;
        // the distance from 0, 1/2 or 1
        const long double r        = (w <= 0.25L)
            ? w
            : ((w <= 0.75L) ? (0.5L - w) : (1.0L - w));
        const struct dj_internal_math_pair_ldbl p =
            d_internal_math_product_exact_ldbl(r, pi_hi);
        const struct dj_internal_complex_parts_ldbl a =
            d_internal_complex_cis_of_ldbl(
                d_internal_math_two_sum_ldbl(p.high, p.low + (r * pi_lo)));
        const struct dj_internal_complex_part_ldbl c = a.part[0];
        const struct dj_internal_complex_part_ldbl s = a.part[1];
        struct dj_internal_complex_parts_ldbl result =
            d_internal_complex_parts_of_ldbl(c, s);

        // (1/4, 3/4]: sin and cos of pi (1/2 - w)
        if ( (w > 0.25L) &&
             (w <= 0.75L) )
        {
            result = d_internal_complex_parts_of_ldbl(s, c);
        }
        // (3/4, 1]: -cos and sin of pi (1 - w)
        else if (w > 0.75L)
        {
            result = d_internal_complex_parts_of_ldbl(
                d_internal_complex_part_negated_ldbl(c), s);
        }

        // the sine odd, the cosine even
        if (negative)
        {
            result.part[1] = d_internal_complex_part_negated_ldbl(result.part[1]);
        }

        return result;
    }
}

// d_internal_complex_axis_turn_ldbl
//   cos + i sin of _a arg _z, _a finite and _z on either axis and not 0, as
// parts, by turns: arg z is there 0, +-pi or +-pi/2 itself, its sign y's, a
// zero's sign among them, and the zero of a positive _z's sine _a y's.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_axis_turn_ldbl(
    struct dj_complex_ldbl _z,
    long double            _a
)
{
    const long double y     = _z.part[1];
    const long double turns = ( (y != 0.0L) ||
                                (_z.part[0] < 0.0L) ) ? _a : (_a * 0.0L);

    return d_internal_complex_turn_parts_ldbl(
        d_internal_math_negative_ldbl(y) ? -turns : turns, (y != 0.0L));
}

// d_internal_complex_exp_along_ldbl
//   e^_x _u, _x a pair, _u of modulus 1 as parts: past 65536 either way, _u
// times 2^+-100000, past every family's range however little a part of _u is, so
// that its parts keep their signs and what they are of one another; a part of _u
// that is 0 stays that 0.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_exp_along_ldbl(
    struct dj_internal_math_pair_ldbl     _x,
    struct dj_internal_complex_parts_ldbl _u
)
{
    // past either end of the range
    if ( (_x.high > 65536.0L) ||
         (_x.high < -65536.0L) )
    {
        const int e = (_x.high > 0.0L) ? 100000 : -100000;

        return d_internal_complex_parts_of_ldbl(
            d_internal_complex_part_of_ldbl(_u.part[0].value,
                                            _u.part[0].exponent + e),
            d_internal_complex_part_of_ldbl(_u.part[1].value,
                                            _u.part[1].exponent + e));
    }

    {
        const struct dj_internal_complex_part_ldbl e =
            d_internal_complex_exp_of_ldbl(_x);

        return d_internal_complex_parts_of_ldbl(
            d_internal_complex_part_product_ldbl(e, _u.part[0]),
            d_internal_complex_part_product_ldbl(e, _u.part[1]));
    }
}

// d_internal_complex_pow_is_full_ldbl
//   whether a power of an exponent of magnitude _w takes its logarithm to the
// pairs' own precision: past 2^(P - 47), where the logarithm's error, some 2^-(P +
// 30) of it, times |w log z| would leave the power's last bits too little (S813).
D_MATH_FN_KERNEL bool
d_internal_complex_pow_is_full_ldbl(
    long double _w
)
{
    return (_w > d_internal_math_pow2_ldbl(LDBL_MANT_DIG - 47));
}

// d_internal_complex_pow_general_parts_ldbl
//   _z^_w = exp(w log z), with w log z carried as pairs, so that the error exp
// magnifies by |w log z| is the pairs' own: some 2^-(P + 30) of it, or of a
// large _w 2^-(2P - 4) (pow_is_full, above; S813). On either axis Re w's part of the
// angle comes by turns (axis_turn, above), so that a power of 1, i, -1 or -i has
// its zeros exactly, whatever _w's size. For a part of _z or _w infinite or NaN,
// for _z = 0 and, of any other _z, past |w| = 2^(EMAX/2), where Dekker's
// products could overflow, exp(w log z) itself, Annex G's values.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_pow_general_parts_ldbl(
    struct dj_complex_ldbl _z,
    struct dj_complex_ldbl _w
)
{
    const long double a   = _w.part[0];
    const long double b   = _w.part[1];
    const long double big = d_internal_math_pow2_ldbl(LDBL_MAX_EXP / 2);
    const bool        full = d_internal_complex_pow_is_full_ldbl(
        d_internal_complex_abs_ldbl(a) + d_internal_complex_abs_ldbl(b));

    // of modulus 1 on an axis: a arg z by turns alone, and e^(-b arg z), from
    // |b| = 2^(EMAX/2) on past every family's range, or 1
    if ( ( (_z.part[0] == 0.0L) ||
           (_z.part[1] == 0.0L) )                                       &&
         (d_internal_complex_abs_ldbl(_z.part[0] + _z.part[1]) == 1.0L) &&
         (d_internal_complex_finite_ldbl(_w)) )
    {
        const struct dj_internal_complex_parts_ldbl l =
            d_internal_complex_log_to_ldbl(_z, full);
        const long double within = (d_internal_complex_abs_ldbl(b) > big)
            ? d_internal_complex_copysign_ldbl(big, b)
            : b;

        return d_internal_complex_exp_along_ldbl(
            d_internal_math_pair_negated_ldbl(
                d_internal_math_pair_product_ldbl(
                    d_internal_math_pair_of_ldbl(within, 0.0L),
                    d_internal_complex_pair_shifted_ldbl(
                        l.part[1].value, l.part[1].exponent))),
            d_internal_complex_axis_turn_ldbl(_z, a));
    }

    // what the pairs do not take: C99's formula, Annex G's values
    if ( (!d_internal_complex_finite_ldbl(_z))   ||
         (!d_internal_complex_finite_ldbl(_w))   ||
         ( (_z.part[0] == 0.0L) &&
           (_z.part[1] == 0.0L) )                ||
         (d_internal_complex_abs_ldbl(a) > big)  ||
         (d_internal_complex_abs_ldbl(b) > big) )
    {
        const struct dj_internal_complex_parts_ldbl l =
            d_internal_complex_log_parts_ldbl(_z);
        struct dj_complex_ldbl r = d_internal_complex_parts_rounded_ldbl(l);
        struct dj_complex_ldbl w = _w;
        int                    k = 0;

        for (k = 0; k < 2; ++k)
        {
            // a logarithm below long double's numbers is not 0, which an
            // infinite w would make a NaN
            if ( (r.part[k] == 0.0L) &&
                 (l.part[k].value.high != 0.0L) )
            {
                r.part[k] = d_internal_complex_copysign_ldbl(
                    LDBL_MIN, l.part[k].value.high);
            }

            // and a finite part of w near the largest value no infinity,
            // beside one of z's or of w's, times a logarithm, below 2^14 in
            // every format
            if ( ( (!d_internal_complex_finite_ldbl(_z)) ||
                   (!d_internal_complex_finite_ldbl(_w)) )       &&
                 (!d_internal_complex_is_inf_ldbl(_w.part[k]))   &&
                 (d_internal_complex_abs_ldbl(_w.part[k]) >
                      (LDBL_MAX / 65536.0L)) )
            {
                w.part[k] = _w.part[k] / 65536.0L;
            }
        }

        return d_internal_complex_exp_parts_ldbl(d_complex_mul_ldbl(w, r));
    }

    {
        // log z, and w log z = (a lr - b li) + i (a li + b lr)
        const struct dj_internal_complex_parts_ldbl l =
            d_internal_complex_log_to_ldbl(_z, full);
        const struct dj_internal_math_pair_ldbl lr =
            d_internal_complex_pair_shifted_ldbl(l.part[0].value,
                                                 l.part[0].exponent);
        const struct dj_internal_math_pair_ldbl li =
            d_internal_complex_pair_shifted_ldbl(l.part[1].value,
                                                 l.part[1].exponent);
        const struct dj_internal_math_pair_ldbl ap =
            d_internal_math_pair_of_ldbl(a, 0.0L);
        const struct dj_internal_math_pair_ldbl bp =
            d_internal_math_pair_of_ldbl(b, 0.0L);
        const struct dj_internal_math_pair_ldbl bli =
            d_internal_math_pair_product_ldbl(bp, li);
        const struct dj_internal_math_pair_ldbl blr =
            d_internal_math_pair_product_ldbl(bp, lr);
        const struct dj_internal_math_pair_ldbl tr =
            d_internal_math_pair_sum_ldbl(
                d_internal_math_pair_product_ldbl(ap, lr),
                d_internal_math_pair_negated_ldbl(bli));

        // an axis: a li by turns, and b lr
        if ( (_z.part[0] == 0.0L) ||
             (_z.part[1] == 0.0L) )
        {
            struct dj_internal_complex_parts_ldbl turn =
                d_internal_complex_axis_turn_ldbl(_z, a);
            struct dj_internal_complex_power_ldbl m =
                d_internal_complex_power_of_ldbl(
                    d_internal_complex_cis_of_ldbl(blr));

            // a little turn's sine at 2^0, as its cosine
            turn.part[1] = d_internal_complex_part_of_ldbl(
                d_internal_complex_pair_shifted_ldbl(turn.part[1].value,
                                                     turn.part[1].exponent),
                0);
            m = d_internal_complex_power_times_ldbl(
                d_internal_complex_power_of_ldbl(turn), m);

            return d_internal_complex_exp_along_ldbl(
                tr, d_internal_complex_parts_of_ldbl(
                        d_internal_complex_part_of_ldbl(m.re, 0),
                        d_internal_complex_part_of_ldbl(m.im, 0)));
        }

        return d_internal_complex_exp_along_ldbl(
            tr, d_internal_complex_cis_of_ldbl(
                    d_internal_math_pair_sum_ldbl(
                        d_internal_math_pair_product_ldbl(ap, li), blr)));
    }
}

// d_internal_complex_power_log_ldbl
//   _a log _r as a pair, _a finite and _r positive, or infinite: at an
// infinite _r, and where the product would leave the range of Dekker's, +-30000
// or 0, which stand for what lies past either end of the range.
D_MATH_FN_KERNEL struct dj_internal_math_pair_ldbl
d_internal_complex_power_log_ldbl(
    long double _r,
    long double _a
)
{
    const bool infinite = d_internal_complex_is_inf_ldbl(_r);

    // far past the range, or 1 to any power
    if ( (infinite) ||
         (d_internal_complex_abs_ldbl(_a) >
              d_internal_math_pow2_ldbl(LDBL_MAX_EXP / 2)) )
    {
        const long double sign = (_r > 1.0L) ? _a : -_a;

        return d_internal_math_pair_of_ldbl(
            (_r == 1.0L) ? 0.0L
                         : d_internal_complex_copysign_ldbl(30000.0L, sign),
            0.0L);
    }

    {
        const struct dj_internal_complex_part_ldbl l =
            d_internal_complex_log_abs_ldbl(_r, 0.0L, false);

        return d_internal_math_pair_product_ldbl(
            d_internal_math_pair_of_ldbl(_a, 0.0L),
            d_internal_complex_pair_shifted_ldbl(l.value, l.exponent));
    }
}

// d_internal_complex_pow_is_real_ldbl
//   whether _z^_w is the real pow's, a positive real _z to a real _w, neither
// a NaN, _w not 0 and not a whole power's (above): then each family's own
// real pow is the value, and the zero's sign by w's (section 4).
D_MATH_FN_KERNEL bool
d_internal_complex_pow_is_real_ldbl(
    struct dj_complex_ldbl _z,
    struct dj_complex_ldbl _w
)
{
    return ( (_z.part[1] == 0.0L)           &&
             (_w.part[1] == 0.0L)           &&
             (_z.part[0] > 0.0L)            &&
             (_w.part[0] == _w.part[0])     &&
             (_w.part[0] != 0.0L)           &&
             (!d_internal_complex_pow_is_whole_ldbl(_z, _w)) );
}

// d_internal_complex_pow_parts_ldbl
//   _z^_w, the principal value exp(w log z), with these exact: z^0 is 1 for
// every z; a whole w, from -2^30 to 2^30, repeated squaring; a negative real
// or imaginary z to a real w |z|^w times cos + i sin of w pi or w pi/2, by
// turns, so that (-4)^(1/2) is 2i; 0^w is 0 for Re w > 0, +inf for a real w
// < 0, and NaNs otherwise. A positive real z to a real w is the real pow
// (pow_is_real, above), and does not come here.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_pow_parts_ldbl(
    struct dj_complex_ldbl _z,
    struct dj_complex_ldbl _w
)
{
    const long double x   = _z.part[0];
    const long double y   = _z.part[1];
    const long double a   = _w.part[0];
    const long double b   = _w.part[1];
    const long double nan = d_internal_math_nan_ldbl();

    // z^0 is 1
    if ( (a == 0.0L) &&
         (b == 0.0L) )
    {
        return d_internal_complex_parts_exact_ldbl(1.0L, 0.0L);
    }

    // a NaN anywhere: NaNs
    if ( (x != x)  ||
         (y != y)  ||
         (a != a)  ||
         (b != b) )
    {
        return d_internal_complex_parts_exact_ldbl(nan, nan);
    }

    // whole, of an int: repeated squaring of a finite z not 0
    if (d_internal_complex_pow_is_whole_ldbl(_z, _w))
    {
        return d_internal_complex_pow_int_parts_ldbl(_z, (int)a);
    }

    // 0^w
    if ( (x == 0.0L) &&
         (y == 0.0L) )
    {
        if (a > 0.0L)
        {
            return d_internal_complex_parts_exact_ldbl(0.0L, 0.0L);
        }

        return ( (a < 0.0L) &&
                 (b == 0.0L) )
                   ? d_internal_complex_parts_exact_ldbl(
                         d_internal_math_infinity_ldbl(), 0.0L)
                   : d_internal_complex_parts_exact_ldbl(nan, nan);
    }

    // a real w, z on an axis: |z|^w (cos + i sin)(w pi), the sign of pi y's,
    // or (cos + i sin)(+-w pi/2)
    if ( (b == 0.0L)                             &&
         (!d_internal_complex_is_inf_ldbl(a))    &&
         ( ( (y == 0.0L)                         &&
             (x < 0.0L) )                        ||
           ( (x == 0.0L)                         &&
             (!d_internal_complex_is_inf_ldbl(y)) ) ) )
    {
        const long double r =
            d_internal_complex_abs_ldbl((y == 0.0L) ? x : y);

        return d_internal_complex_exp_along_ldbl(
            d_internal_complex_power_log_ldbl(r, a),
            d_internal_complex_axis_turn_ldbl(_z, a));
    }

    return d_internal_complex_pow_general_parts_ldbl(_z, _w);
}

// d_internal_complex_pow_spare_ldbl
//   what the part _k of _z^_w, _p its parts, may be off by, in units of 2^-(P +
// 1) of itself: what every part may (d_internal_math_spare_ldbl), and a power's
// own error. A whole power's is |n| 2^(3 - 2P) of the larger part (S370); any
// other's |w log z| times its logarithm's, some 2^-(P + 28), or 2^(6 - 2P) where
// that is carried further (pow_is_full, above); each larger by as much as the
// part is less than the other, but for a real power of a number on an axis,
// whose angle comes by turns. 2, which nothing decides, where that error leaves
// not even the sign.
D_MATH_FN_KERNEL long double
d_internal_complex_pow_spare_ldbl(
    struct dj_internal_complex_parts_ldbl _p,
    int                                   _k,
    struct dj_complex_ldbl                _z,
    struct dj_complex_ldbl                _w
)
{
    const long double here  =
        d_internal_complex_abs_ldbl(_p.part[_k].value.high);
    const long double other =
        d_internal_complex_abs_ldbl(_p.part[1 - _k].value.high);
    const int         gap   = _p.part[1 - _k].exponent - _p.part[_k].exponent;
    const long double x     = d_internal_complex_abs_ldbl(_z.part[0]);
    const long double y     = d_internal_complex_abs_ldbl(_z.part[1]);
    const long double size  = d_internal_complex_abs_ldbl(_w.part[0]) +
                              d_internal_complex_abs_ldbl(_w.part[1]);
    const bool axis  = ( (x == 0.0L) ||
                         (y == 0.0L) );
    const bool whole = d_internal_complex_pow_is_whole_ldbl(_z, _w);
    // a real power of a number on an axis, by turns
    const bool turns = ( (axis) &&
                         (_w.part[1] == 0.0L) );
    long double error = 0.0L;
    long double ratio = 1.0L;

    // Annex G's values, and 0's and by 0
    if ( (!d_internal_complex_finite_ldbl(_z)) ||
         (!d_internal_complex_finite_ldbl(_w)) ||
         ((x + y) == 0.0L)                     ||
         (size == 0.0L) )
    {
        return d_internal_math_spare_ldbl();
    }

    if (whole)
    {
        error = size * d_internal_math_pow2_ldbl(5 - LDBL_MANT_DIG);
    }
    else
    {
        const int e = d_internal_complex_magnitude_exponent_ldbl(_z);
        // |log z| at most
        const long double l =
            (0.7L * (long double)(((e < 0) ? -e : e) + 1)) + 3.2L;

        // past what the pairs take, whatever the product
        error = (size > d_internal_math_pow2_ldbl(LDBL_MANT_DIG))
                    ? 2.0L
                    : ((size * l) *
                       (d_internal_complex_pow_is_full_ldbl(size)
                            ? d_internal_math_pow2_ldbl(8 - LDBL_MANT_DIG)
                            : 0.000000007450580596923828125L));
    }

    // a part whose products' low parts lay below long double's normal numbers
    if ( (here > 0.0L)                                               &&
         (_p.part[_k].exponent > -1000)                              &&
         (_p.part[_k].exponent < 1000)                               &&
         ((here * d_internal_math_pow2_ldbl(_p.part[_k].exponent)) <
              ((LDBL_MIN / (LDBL_EPSILON * LDBL_EPSILON)) / LDBL_EPSILON)) )
    {
        error = 2.0L;
    }

    // no angle left to tell a sign by, but by turns
    if ( (error > 0.0625L) &&
         (!turns) )
    {
        return 2.0L;
    }

    // an infinity, or a zero: exact of a number on an axis to a real power, or
    // of one of modulus 1 there to any, and of one on a diagonal to a whole
    // power; any other of terms that cancel past the pairs
    if ( (d_internal_complex_is_inf_ldbl(here))  ||
         (d_internal_complex_is_inf_ldbl(other)) )
    {
        return d_internal_math_spare_ldbl();
    }

    if (!(here > 0.0L))
    {
        return ( (turns)             ||
                 ( (axis) &&
                   ((x + y) == 1.0L) ) ||
                 ( (whole) &&
                   (x == y) ) ) ? d_internal_math_spare_ldbl() : 2.0L;
    }

    // the other part over this one, where that is the larger
    if ( (gap >= -1000) &&
         (gap <= 1000) )
    {
        ratio = (other * d_internal_math_pow2_ldbl(gap)) / here;
        ratio = (ratio > 1.0L) ? ratio : 1.0L;
    }
    else
    {
        ratio = (gap > 0) ? d_internal_math_pow2_ldbl(1000) : 1.0L;
    }

    return d_internal_math_spare_ldbl() + (error * (turns ? 1.0L : ratio));
}

"""


# the hyperbolic functions, their inverses, and the circular ones by them
CPLX_PARTS_FUNCTIONS = r"""// d_internal_complex_sinh_parts_ldbl
//   sinh _z = sinh x cos y + i cosh x sin y, Annex G's values (G.6.2.5) at
// the infinities and NaNs: it is odd and conj(sinh z) = sinh(conj z).
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_sinh_parts_ldbl(
    struct dj_complex_ldbl _z
)
{
    const long double x   = _z.part[0];
    const long double y   = _z.part[1];
    const long double nan = d_internal_math_nan_ldbl();

    // a finite argument
    if (d_internal_complex_finite_ldbl(_z))
    {
        const struct dj_internal_complex_parts_ldbl h =
            d_internal_complex_cosh_sinh_ldbl(d_internal_complex_abs_ldbl(x));
        const struct dj_internal_complex_parts_ldbl a =
            d_internal_complex_cis_parts_ldbl(y);

        return d_internal_complex_parts_of_ldbl(
            d_internal_complex_part_product_ldbl(
                d_internal_complex_part_signed_ldbl(h.part[1], x), a.part[0]),
            d_internal_complex_part_product_ldbl(h.part[0], a.part[1]));
    }

    // x 0, y infinite or NaN: +-0 + iNaN
    if (x == 0.0L)
    {
        return d_internal_complex_parts_exact_ldbl(x, nan);
    }

    // x infinite
    if (d_internal_complex_is_inf_ldbl(x))
    {
        // y 0: x + i y
        if (y == 0.0L)
        {
            return d_internal_complex_parts_exact_ldbl(x, y);
        }

        // y infinite or NaN: +-inf + iNaN
        if ( (y != y) ||
             (d_internal_complex_is_inf_ldbl(y)) )
        {
            return d_internal_complex_parts_exact_ldbl(x, nan);
        }

        {
            // y finite: inf cis(y), the real part's sign x's
            const struct dj_internal_complex_parts_ldbl a =
                d_internal_complex_cis_parts_ldbl(y);

            return d_internal_complex_parts_exact_ldbl(
                x * a.part[0].value.high,
                d_internal_complex_abs_ldbl(x) * a.part[1].value.high);
        }
    }

    // x NaN: NaN + i0 for y = 0, else NaNs
    if ( (x != x) &&
         (y == 0.0L) )
    {
        return d_internal_complex_parts_exact_ldbl(x, y);
    }

    return d_internal_complex_parts_exact_ldbl(nan, nan);
}

// d_internal_complex_cosh_parts_ldbl
//   cosh _z = cosh x cos y + i sinh x sin y, Annex G's values (G.6.2.4) at
// the infinities and NaNs: it is even and conj(cosh z) = cosh(conj z).
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_cosh_parts_ldbl(
    struct dj_complex_ldbl _z
)
{
    const long double x   = _z.part[0];
    const long double y   = _z.part[1];
    const long double nan = d_internal_math_nan_ldbl();

    // a finite argument
    if (d_internal_complex_finite_ldbl(_z))
    {
        const struct dj_internal_complex_parts_ldbl h =
            d_internal_complex_cosh_sinh_ldbl(d_internal_complex_abs_ldbl(x));
        const struct dj_internal_complex_parts_ldbl a =
            d_internal_complex_cis_parts_ldbl(y);

        return d_internal_complex_parts_of_ldbl(
            d_internal_complex_part_product_ldbl(h.part[0], a.part[0]),
            d_internal_complex_part_product_ldbl(
                d_internal_complex_part_signed_ldbl(h.part[1], x),
                a.part[1]));
    }

    // x 0, y infinite or NaN: NaN + i0
    if (x == 0.0L)
    {
        return d_internal_complex_parts_exact_ldbl(nan, 0.0L);
    }

    // x infinite
    if (d_internal_complex_is_inf_ldbl(x))
    {
        const long double inf = d_internal_math_infinity_ldbl();

        // y 0: +inf + i0, the zero signed as sinh x sin y is
        if (y == 0.0L)
        {
            return d_internal_complex_parts_exact_ldbl(
                inf, d_internal_complex_copysign_ldbl(0.0L, x) * y);
        }

        // y infinite or NaN: +inf + iNaN
        if ( (y != y) ||
             (d_internal_complex_is_inf_ldbl(y)) )
        {
            return d_internal_complex_parts_exact_ldbl(inf, nan);
        }

        {
            // y finite: +inf cis(y), the sine's term signed by x
            const struct dj_internal_complex_parts_ldbl a =
                d_internal_complex_cis_parts_ldbl(y);

            return d_internal_complex_parts_exact_ldbl(
                inf * a.part[0].value.high, x * a.part[1].value.high);
        }
    }

    // x NaN: NaN + i0 for y = 0, else NaNs
    if (y == 0.0L)
    {
        return d_internal_complex_parts_exact_ldbl(x, 0.0L);
    }

    return d_internal_complex_parts_exact_ldbl(nan, nan);
}

// d_internal_complex_tanh_parts_ldbl
//   tanh _z = (sinh x cosh x + i sin y cos y) / (sinh^2 x + cos^2 y), whose
// sum has two terms of one sign; past (P + 32) ln 2 / 2, where tanh x is +-1
// in the type, +-1 + i 4 sin y cos y e^(-2|x|). Annex G's values (G.6.2.6, as
// C17 has them, its DR 471): it is odd, conj(tanh z) = tanh(conj z), +inf + iy
// gives 1 + i0 sin 2y, +-0 + i(inf or NaN) +-0 + iNaN.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_tanh_parts_ldbl(
    struct dj_complex_ldbl _z
)
{
    const long double x   = _z.part[0];
    const long double y   = _z.part[1];
    const long double ax  = d_internal_complex_abs_ldbl(x);
    const long double nan = d_internal_math_nan_ldbl();
    const bool        far_y =
        ( (y != y) ||
          (d_internal_complex_is_inf_ldbl(y)) );

    // x infinite: +-1, and a zero signed by sin 2y, or +-0
    if ( (d_internal_complex_is_inf_ldbl(x)) &&
         (far_y) )
    {
        return d_internal_complex_parts_exact_ldbl(
            d_internal_complex_copysign_ldbl(1.0L, x), 0.0L);
    }

    // y infinite or NaN, x finite: +-0 + iNaN for x 0, else NaNs
    if (far_y)
    {
        return d_internal_complex_parts_exact_ldbl((x == 0.0L) ? x : nan, nan);
    }

    // x NaN: NaN + i0 for y = 0, else NaNs
    if (x != x)
    {
        return d_internal_complex_parts_exact_ldbl(x, (y == 0.0L) ? y : nan);
    }

    {
        const struct dj_internal_complex_parts_ldbl a =
            d_internal_complex_cis_parts_ldbl(y);
        const struct dj_internal_complex_part_ldbl sc =
            d_internal_complex_part_product_ldbl(a.part[1], a.part[0]);

        // far from 0: +-1 + i 4 sin y cos y e^(-2|x|)
        if (ax > ((long double)(LDBL_MANT_DIG + 32) * 0.3466L))
        {
            const struct dj_internal_complex_part_ldbl e =
                d_internal_complex_exp_of_ldbl(
                    d_internal_math_pair_of_ldbl(
                        (ax > 11500.0L) ? -23000.0L : (-2.0L * ax), 0.0L));
            struct dj_internal_complex_part_ldbl t =
                d_internal_complex_part_product_ldbl(sc, e);

            t.exponent = t.exponent + 2;

            return d_internal_complex_parts_of_ldbl(
                d_internal_complex_part_exact_ldbl(
                    d_internal_complex_copysign_ldbl(1.0L, x)), t);
        }

        {
            const struct dj_internal_complex_parts_ldbl h =
                d_internal_complex_cosh_sinh_ldbl(ax);
            const struct dj_internal_complex_part_ldbl hh =
                d_internal_complex_part_product_ldbl(
                    d_internal_complex_part_signed_ldbl(h.part[1], x),
                    h.part[0]);
            const struct dj_internal_math_pair_ldbl d =
                d_internal_complex_pair_squares_ldbl(
                    d_internal_complex_pair_shifted_ldbl(h.part[1].value,
                                                         h.part[1].exponent),
                    a.part[0].value);

            return d_internal_complex_parts_of_ldbl(
                d_internal_complex_part_of_ldbl(
                    d_internal_math_pair_quotient_ldbl(hh.value, d),
                    hh.exponent),
                d_internal_complex_part_of_ldbl(
                    d_internal_math_pair_quotient_ldbl(sc.value, d),
                    sc.exponent));
        }
    }
}

// dj_internal_complex_hull_ldbl
//   struct: what asinh and acos are made of, of a point a + ib, a and b not
// negative: with R and S its distances from i and -i, and A = (R + S) / 2.
struct dj_internal_complex_hull_ldbl
{
    struct dj_internal_complex_part_ldbl log;   // log(A + sqrt(A^2 - 1))
    struct dj_internal_complex_part_ldbl root;  // sqrt(A^2 - b^2)
};

// d_internal_complex_hull_of_ldbl
//   Hull, Fairgrieve and Tang's A of _a + i _b, both finite, not negative and
// at most 2^((P + 32) / 2), not both little, with A - 1 and A - b made of terms
// of one sign alone. Where a is little beside |b - 1| the first terms in a: for
// b < 1 a / sqrt(1 - b^2) and sqrt(1 - b^2), and past 1 acosh b and a b /
// sqrt(b^2 - 1), so that no a^2 falls below the normal numbers; and at b = 1,
// of an a below 2^-(P + 32), sqrt(a) for both.
D_MATH_FN_KERNEL struct dj_internal_complex_hull_ldbl
d_internal_complex_hull_of_ldbl(
    long double _a,
    long double _b
)
{
    const struct dj_internal_math_pair_ldbl one =
        d_internal_math_pair_of_ldbl(1.0L, 0.0L);
    // b + 1 and |b - 1|, exactly
    const struct dj_internal_math_pair_ldbl above =
        d_internal_math_two_sum_ldbl(_b, 1.0L);
    const struct dj_internal_math_pair_ldbl beside =
        (_b < 1.0L) ? d_internal_math_two_sum_ldbl(1.0L, -_b)
                    : d_internal_math_two_sum_ldbl(_b, -1.0L);
    const struct dj_internal_complex_part_ldbl a =
        d_internal_complex_part_scaled_ldbl(_a);
    const long double little = d_internal_complex_little_ldbl();
    struct dj_internal_complex_hull_ldbl result =
        { { { 0.0L, 0.0L }, 0 }, { { 0.0L, 0.0L }, 0 } };

    // a little beside |b - 1|
    if (_a < (little * beside.high))
    {
        const struct dj_internal_math_pair_ldbl r =
            d_internal_math_sqrt_pair_ldbl(
                d_internal_math_pair_product_ldbl(above, beside));

        if (_b < 1.0L)
        {
            result.log  = d_internal_complex_part_of_ldbl(
                d_internal_math_pair_quotient_ldbl(a.value, r),
                a.exponent);
            result.root = d_internal_complex_part_of_ldbl(r, 0);
        }
        else
        {
            result.log  = d_internal_complex_part_of_ldbl(
                d_internal_math_log1p_accurate_of_pair_ldbl(
                    d_internal_math_pair_sum_ldbl(beside, r)), 0);
            result.root = d_internal_complex_part_of_ldbl(
                d_internal_math_pair_quotient_ldbl(
                    d_internal_math_product_exact_ldbl(a.value.high, _b), r),
                a.exponent);
        }

        return result;
    }

    // a little and b 1
    if ( (beside.high == 0.0L) &&
         (_a < (little * little)) )
    {
        const int odd = ((a.exponent % 2) + 2) % 2;

        result.log  = d_internal_complex_part_of_ldbl(
            d_internal_math_sqrt_pair_ldbl(
                d_internal_math_pair_of_ldbl(
                    a.value.high * (long double)(odd + 1), 0.0L)),
            (a.exponent - odd) / 2);
        result.root = result.log;

        return result;
    }

    {
        const struct dj_internal_math_pair_ldbl aa =
            d_internal_math_product_exact_ldbl(_a, _a);
        const struct dj_internal_math_pair_ldbl r =
            d_internal_math_sqrt_pair_ldbl(
                d_internal_math_pair_sum_ldbl(
                    aa, d_internal_math_pair_product_ldbl(above, above)));
        const struct dj_internal_math_pair_ldbl s =
            (beside.high == 0.0L)
                ? d_internal_math_pair_of_ldbl(_a, 0.0L)
                : d_internal_math_sqrt_pair_ldbl(
                      d_internal_math_pair_sum_ldbl(
                          aa, d_internal_math_pair_product_ldbl(beside,
                                                                beside)));
        // R - (b + 1), and the greater and the lesser of S -+ (b - 1)
        const struct dj_internal_math_pair_ldbl top =
            d_internal_math_pair_quotient_ldbl(
                aa, d_internal_math_pair_sum_ldbl(r, above));
        const struct dj_internal_math_pair_ldbl greater =
            d_internal_math_pair_sum_ldbl(s, beside);
        const struct dj_internal_math_pair_ldbl lesser =
            d_internal_math_pair_quotient_ldbl(aa, greater);
        // 2 (A - 1) and 2 (A - b)
        const struct dj_internal_math_pair_ldbl past_one =
            d_internal_math_pair_sum_ldbl(top, (_b < 1.0L) ? lesser : greater);
        const struct dj_internal_math_pair_ldbl past_b =
            d_internal_math_pair_sum_ldbl(top, (_b < 1.0L) ? greater : lesser);
        const struct dj_internal_math_pair_ldbl am1 =
            d_internal_math_pair_of_ldbl(past_one.high / 2.0L,
                                         past_one.low / 2.0L);
        const struct dj_internal_math_pair_ldbl big_a =
            d_internal_math_pair_sum_ldbl(one, am1);

        result.log  = d_internal_complex_part_of_ldbl(
            d_internal_math_log1p_accurate_of_pair_ldbl(
                d_internal_math_pair_sum_ldbl(
                    am1,
                    d_internal_math_sqrt_pair_ldbl(
                        d_internal_math_pair_product_ldbl(
                            am1, d_internal_math_pair_sum_ldbl(big_a,
                                                               one))))), 0);
        result.root = d_internal_complex_part_of_ldbl(
            d_internal_math_sqrt_pair_ldbl(
                d_internal_math_pair_product_ldbl(
                    d_internal_math_pair_of_ldbl(past_b.high / 2.0L,
                                                 past_b.low / 2.0L),
                    d_internal_math_pair_sum_ldbl(
                        big_a, d_internal_math_pair_of_ldbl(_b, 0.0L)))), 0);
    }

    return result;
}

// d_internal_complex_log_twice_ldbl
//   log(2 |_z|), _z finite and not 0, as a part.
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_complex_log_twice_ldbl(
    struct dj_complex_ldbl _z
)
{
    const struct dj_internal_complex_part_ldbl l =
        d_internal_complex_log_abs_ldbl(_z.part[0], _z.part[1], false);

    return d_internal_complex_part_of_ldbl(
        d_internal_math_pair_sum_ldbl(
            d_internal_math_log_accurate_of_ldbl(1, 1.0L),
            d_internal_complex_pair_shifted_ldbl(l.value, l.exponent)), 0);
}

// d_internal_complex_asinh_parts_ldbl
//   asinh _z: Hull, Fairgrieve and Tang's formulas on |x| and |y| (hull_of,
// above), the signs put back: of a large _z log(2z), of a little one z itself;
// and Annex G's values (G.6.2.2) at the infinities and NaNs.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_asinh_parts_ldbl(
    struct dj_complex_ldbl _z
)
{
    const long double x      = _z.part[0];
    const long double y      = _z.part[1];
    const long double ax     = d_internal_complex_abs_ldbl(x);
    const long double ay     = d_internal_complex_abs_ldbl(y);
    const long double nan    = d_internal_math_nan_ldbl();
    const long double little = d_internal_complex_little_ldbl();

    // a NaN part
    if ( (x != x) ||
         (y != y) )
    {
        // +-inf + iNaN: +-inf + iNaN; NaN + i(+-inf): +-inf + iNaN
        if (d_internal_complex_is_inf_ldbl(x))
        {
            return d_internal_complex_parts_exact_ldbl(x, y);
        }

        if (d_internal_complex_is_inf_ldbl(y))
        {
            return d_internal_complex_parts_exact_ldbl(y, x);
        }

        // NaN + i0: NaN + i0
        return d_internal_complex_parts_exact_ldbl(
            (y == 0.0L) ? x : nan, (y == 0.0L) ? y : nan);
    }

    // infinite, or large: log(2z), signed back
    if ( (ax > (1.0L / little)) ||
         (ay > (1.0L / little)) )
    {
        const struct dj_complex_ldbl w =
            d_internal_complex_make_ldbl(ax, ay);
        const struct dj_internal_complex_parts_ldbl l =
            d_internal_complex_log_parts_ldbl(w);

        return d_internal_complex_parts_of_ldbl(
            d_internal_complex_part_signed_ldbl(
                d_internal_complex_finite_ldbl(_z)
                    ? d_internal_complex_log_twice_ldbl(w) : l.part[0], x),
            d_internal_complex_part_signed_ldbl(l.part[1], y));
    }

    // little: z itself
    if ( (ax < little) &&
         (ay < little) )
    {
        return d_internal_complex_parts_exact_ldbl(x, y);
    }

    {
        const struct dj_internal_complex_hull_ldbl h =
            d_internal_complex_hull_of_ldbl(ax, ay);

        return d_internal_complex_parts_of_ldbl(
            d_internal_complex_part_signed_ldbl(h.log, x),
            d_internal_complex_part_signed_ldbl(
                d_internal_complex_arg_of_ldbl(
                    h.root, d_internal_complex_part_exact_ldbl(ay), false),
                y));
    }
}

// d_internal_complex_acos_parts_ldbl
//   acos _z: Hull, Fairgrieve and Tang's formulas on |y| and |x|: the real
// part an angle whose cosine has x's sign, the imaginary part -sign(y) times
// what asinh takes for its real one; of a large _z by log(2z), of a little one
// pi/2 - z; and Annex G's values (G.6.1.1).
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_acos_parts_ldbl(
    struct dj_complex_ldbl _z
)
{
    const long double x      = _z.part[0];
    const long double y      = _z.part[1];
    const long double ax     = d_internal_complex_abs_ldbl(x);
    const long double ay     = d_internal_complex_abs_ldbl(y);
    const long double nan    = d_internal_math_nan_ldbl();
    const long double little = d_internal_complex_little_ldbl();

    // a NaN part
    if ( (x != x) ||
         (y != y) )
    {
        // +-inf + iNaN: NaN +- i inf
        if (d_internal_complex_is_inf_ldbl(x))
        {
            return d_internal_complex_parts_exact_ldbl(
                nan, -d_internal_math_infinity_ldbl());
        }

        // NaN + i(+-inf): NaN -+ i inf
        if (d_internal_complex_is_inf_ldbl(y))
        {
            return d_internal_complex_parts_exact_ldbl(nan, -y);
        }

        // +-0 + iNaN: pi/2 + iNaN
        return d_internal_complex_parts_of_ldbl(
            (x == 0.0L)
                ? d_internal_complex_part_of_ldbl(
                      d_internal_complex_quarter_turns_ldbl(1), 0)
                : d_internal_complex_part_exact_ldbl(nan),
            d_internal_complex_part_exact_ldbl(nan));
    }

    // infinite, or large: |arg z| and -+log(2|z|)
    if ( (ax > (1.0L / little)) ||
         (ay > (1.0L / little)) )
    {
        const struct dj_internal_complex_parts_ldbl l =
            d_internal_complex_log_parts_ldbl(
                d_internal_complex_make_ldbl(x, ay));

        return d_internal_complex_parts_of_ldbl(
            l.part[1],
            d_internal_complex_part_signed_ldbl(
                d_internal_complex_finite_ldbl(_z)
                    ? d_internal_complex_log_twice_ldbl(_z) : l.part[0], -y));
    }

    // little: pi/2 - x - iy
    if ( (ax < little) &&
         (ay < little) )
    {
        return d_internal_complex_parts_of_ldbl(
            d_internal_complex_part_of_ldbl(
                d_internal_math_pair_sum_ldbl(
                    d_internal_complex_quarter_turns_ldbl(1),
                    d_internal_math_pair_of_ldbl(-x, 0.0L)), 0),
            d_internal_complex_part_exact_ldbl(-y));
    }

    {
        const struct dj_internal_complex_hull_ldbl h =
            d_internal_complex_hull_of_ldbl(ay, ax);

        return d_internal_complex_parts_of_ldbl(
            d_internal_complex_arg_of_ldbl(
                d_internal_complex_part_exact_ldbl(x), h.root, false),
            d_internal_complex_part_signed_ldbl(h.log, -y));
    }
}

// d_internal_complex_acosh_parts_ldbl
//   acosh _z from acos _z, as FreeBSD's catrig.c takes it: i acos z or
// -i acos z, whichever has a nonnegative real part, and Annex G's values
// (G.6.2.1) where a part is a NaN.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_acosh_parts_ldbl(
    struct dj_complex_ldbl _z
)
{
    const struct dj_internal_complex_parts_ldbl w =
        d_internal_complex_acos_parts_ldbl(_z);
    const long double rx = w.part[0].value.high;
    const long double ry = w.part[1].value.high;

    // an infinity and a NaN: +inf + iNaN; and NaNs, or +-0 + iNaN, whose acos
    // is pi/2 + iNaN: NaN + i pi/2, as C17 has it (its DR 471), where C11 and
    // FreeBSD's give NaNs
    if ( (rx != rx) ||
         (ry != ry) )
    {
        return d_internal_complex_parts_of_ldbl(
            (ry != ry) ? w.part[1]
                       : d_internal_complex_part_exact_ldbl(
                             d_internal_complex_abs_ldbl(ry)),
            w.part[0]);
    }

    return d_internal_complex_parts_of_ldbl(
        d_internal_math_negative_ldbl(ry)
            ? d_internal_complex_part_negated_ldbl(w.part[1]) : w.part[1],
        d_internal_complex_part_signed_ldbl(w.part[0], _z.part[1]));
}

// d_internal_complex_atanh_parts_ldbl
//   atanh _z by Kahan's formulas - Re = log1p(4|x| / ((1 - |x|)^2 + y^2)) / 4,
// Im = arg(1 - x^2 - y^2 + 2|y| i) / 2, 1 - x^2 - y^2 summed exactly; of a
// little |x|, Re = |x| / (1 + y^2), and at |x| = 1 of a little y, (ln 2 - log
// |y|) / 2, where neither square is held; far from 0, Re (1/z) + i(+-pi/2);
// near 0, z itself; and Annex G's values (G.6.2.3) at the infinities and NaNs.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_atanh_parts_ldbl(
    struct dj_complex_ldbl _z
)
{
    const long double x      = _z.part[0];
    const long double y      = _z.part[1];
    const long double ax     = d_internal_complex_abs_ldbl(x);
    const long double ay     = d_internal_complex_abs_ldbl(y);
    const long double nan    = d_internal_math_nan_ldbl();
    const long double little = d_internal_complex_little_ldbl();
    const struct dj_internal_complex_part_ldbl pio2 =
        d_internal_complex_part_of_ldbl(
            d_internal_complex_quarter_turns_ldbl(1), 0);
    const struct dj_internal_complex_part_ldbl zero =
        d_internal_complex_part_exact_ldbl(
            d_internal_complex_copysign_ldbl(0.0L, x));

    // a NaN part
    if ( (x != x) ||
         (y != y) )
    {
        // +-inf + iNaN and +-0 + iNaN: +-0 + iNaN
        if ( (d_internal_complex_is_inf_ldbl(x)) ||
             (x == 0.0L) )
        {
            return d_internal_complex_parts_of_ldbl(
                zero, d_internal_complex_part_exact_ldbl(y));
        }

        // NaN + i(+-inf): +-0 + i(+-pi/2)
        if (d_internal_complex_is_inf_ldbl(y))
        {
            return d_internal_complex_parts_of_ldbl(
                zero, d_internal_complex_part_signed_ldbl(pio2, y));
        }

        return d_internal_complex_parts_exact_ldbl(nan, nan);
    }

    // an infinite part: +-0 + i(+-pi/2)
    if (!d_internal_complex_finite_ldbl(_z))
    {
        return d_internal_complex_parts_of_ldbl(
            zero, d_internal_complex_part_signed_ldbl(pio2, y));
    }

    // +-1 + i0: an infinity, and y's zero
    if ( (ax == 1.0L) &&
         (y == 0.0L) )
    {
        return d_internal_complex_parts_exact_ldbl(
            d_internal_complex_copysign_ldbl(d_internal_math_infinity_ldbl(),
                                             x), y);
    }

    // near 0: z itself
    if ( (ax < little) &&
         (ay < little) )
    {
        return d_internal_complex_parts_exact_ldbl(x, y);
    }

    // far from 0: 1/z + i(+-pi/2), each part over |z|^2, the point scaled
    if ( (ax > (1.0L / little)) ||
         (ay > (1.0L / little)) )
    {
        const int e = d_internal_complex_magnitude_exponent_ldbl(_z);
        const struct dj_internal_math_pair_ldbl d =
            d_internal_complex_pair_squares_ldbl(
                d_internal_math_pair_of_ldbl(
                    d_internal_complex_scale_ldbl(ax, -e), 0.0L),
                d_internal_math_pair_of_ldbl(
                    d_internal_complex_scale_ldbl(ay, -e), 0.0L));
        const struct dj_internal_complex_part_ldbl sx =
            d_internal_complex_part_scaled_ldbl(x);
        const struct dj_internal_complex_part_ldbl sy =
            d_internal_complex_part_scaled_ldbl(ay);
        const struct dj_internal_math_pair_ldbl low =
            d_internal_complex_pair_shifted_ldbl(
                d_internal_math_pair_quotient_ldbl(sy.value, d),
                sy.exponent - (2 * e));

        return d_internal_complex_parts_of_ldbl(
            d_internal_complex_part_of_ldbl(
                d_internal_math_pair_quotient_ldbl(sx.value, d),
                sx.exponent - (2 * e)),
            d_internal_complex_part_signed_ldbl(
                d_internal_complex_part_of_ldbl(
                    d_internal_math_pair_sum_ldbl(
                        pio2.value,
                        d_internal_math_pair_negated_ldbl(low)),
                    0), y));
    }

    {
        const struct dj_internal_math_pair_ldbl one =
            d_internal_math_pair_of_ldbl(1.0L, 0.0L);
        const struct dj_internal_math_pair_ldbl yy =
            d_internal_math_product_exact_ldbl(ay, ay);
        const struct dj_internal_math_pair_ldbl beside =
            d_internal_math_two_sum_ldbl(1.0L, -ax);
        struct dj_internal_complex_part_ldbl re =
            d_internal_complex_part_scaled_ldbl(ax);
        struct dj_internal_complex_part_ldbl im = { { 0.0L, 0.0L }, 0 };

        // the real part
        if (ax < little)
        {
            re.value = d_internal_math_pair_quotient_ldbl(
                re.value, d_internal_math_pair_sum_ldbl(one, yy));
        }
        else if ( (ax == 1.0L) &&
                  (ay < little) )
        {
            const struct dj_internal_complex_part_ldbl v =
                d_internal_complex_part_scaled_ldbl(ay);
            const struct dj_internal_math_pair_ldbl l =
                d_internal_math_log_accurate_of_pair_ldbl(
                    v.value.high, d_internal_math_pair_of_ldbl(0.0L, 0.0L),
                    v.exponent - 1);

            re = d_internal_complex_part_of_ldbl(
                d_internal_math_pair_negated_ldbl(l), -1);
        }
        else
        {
            re = d_internal_complex_part_of_ldbl(
                d_internal_math_log1p_accurate_of_pair_ldbl(
                    d_internal_math_pair_quotient_ldbl(
                        d_internal_math_pair_of_ldbl(4.0L * ax, 0.0L),
                        d_internal_math_pair_sum_ldbl(
                            d_internal_math_pair_product_ldbl(beside, beside),
                            yy))), -2);
        }

        // the imaginary part, half an angle
        {
            const struct dj_internal_math_pair_ldbl xx =
                d_internal_math_product_exact_ldbl(ax, ax);
            struct dj_internal_math_expansion_ldbl w = { { 0.0L }, 0 };
            struct dj_internal_complex_part_ldbl   v =
                d_internal_complex_part_scaled_ldbl(ay);

            w = d_internal_math_expansion_grow_ldbl(w, -xx.low);
            w = d_internal_math_expansion_grow_ldbl(w, -yy.low);
            w = d_internal_math_expansion_grow_ldbl(w, -xx.high);
            w = d_internal_math_expansion_grow_ldbl(w, -yy.high);
            w = d_internal_math_expansion_grow_ldbl(w, 1.0L);

            v.exponent  = v.exponent + 1;
            im          = d_internal_complex_arg_of_ldbl(
                d_internal_complex_part_of_ldbl(
                    d_internal_complex_sum_pair_ldbl(w), 0), v, false);
            im.exponent = im.exponent - 1;
        }

        return d_internal_complex_parts_of_ldbl(
            d_internal_complex_part_signed_ldbl(re, x),
            d_internal_complex_part_signed_ldbl(im, y));
    }
}

// d_internal_complex_sin_parts_ldbl, d_internal_complex_cos_parts_ldbl,
// d_internal_complex_tan_parts_ldbl
//   sin z = -i sinh(iz), cos z = cosh(iz), tan z = -i tanh(iz): Annex G's
// definitions (G.6, its first paragraph), so that their special values are
// the hyperbolic functions' turned.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_sin_parts_ldbl(
    struct dj_complex_ldbl _z
)
{
    const struct dj_internal_complex_parts_ldbl w =
        d_internal_complex_sinh_parts_ldbl(d_internal_complex_turned_ldbl(_z));

    return d_internal_complex_parts_of_ldbl(
        w.part[1], d_internal_complex_part_negated_ldbl(w.part[0]));
}

D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_cos_parts_ldbl(
    struct dj_complex_ldbl _z
)
{
    return d_internal_complex_cosh_parts_ldbl(
        d_internal_complex_turned_ldbl(_z));
}

D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_tan_parts_ldbl(
    struct dj_complex_ldbl _z
)
{
    const struct dj_internal_complex_parts_ldbl w =
        d_internal_complex_tanh_parts_ldbl(d_internal_complex_turned_ldbl(_z));

    return d_internal_complex_parts_of_ldbl(
        w.part[1], d_internal_complex_part_negated_ldbl(w.part[0]));
}

// d_internal_complex_asin_parts_ldbl, d_internal_complex_atan_parts_ldbl
//   asin z = -i asinh(iz) and atan z = -i atanh(iz), each the swapped
// function of the swapped argument (Annex G, G.6).
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_asin_parts_ldbl(
    struct dj_complex_ldbl _z
)
{
    const struct dj_internal_complex_parts_ldbl w =
        d_internal_complex_asinh_parts_ldbl(
            d_internal_complex_swapped_ldbl(_z));

    return d_internal_complex_parts_of_ldbl(w.part[1], w.part[0]);
}

D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_atan_parts_ldbl(
    struct dj_complex_ldbl _z
)
{
    const struct dj_internal_complex_parts_ldbl w =
        d_internal_complex_atanh_parts_ldbl(
            d_internal_complex_swapped_ldbl(_z));

    return d_internal_complex_parts_of_ldbl(w.part[1], w.part[0]);
}

"""


# the five functions C99 has only for real arguments, of a complex one
CPLX_PARTS_FIVE = r"""// d_internal_complex_log_in_parts_ldbl
//   log _z / ln 2 for _ten false, log _z / ln 10 for _ten true: log z's parts,
// each times 1/ln b as a pair - a head of 32 bits, exact as written, and the
// rest, as exponential.h's section 1.4 holds them. Its values at 0, at the
// infinities and at NaNs are log z's, the angle over ln b.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_log_in_parts_ldbl(
    struct dj_complex_ldbl _z,
    bool                   _ten
)
{
    // 1/ln b = k_hi + k_lo, k_hi cut to 32 bits: exact as written
    const struct dj_internal_complex_part_ldbl k =
        d_internal_complex_part_of_ldbl(
            _ten ? d_internal_math_pair_of_ldbl(
                       0.434294481878168880939483642578125L,
                       2.508294671164527633848008229439700580367e-11L)
                 : d_internal_math_pair_of_ldbl(
                       1.4426950407214462757110595703125L,
                       1.67517131648865110689392137426645954153e-10L), 0);
    const struct dj_internal_complex_parts_ldbl l =
        d_internal_complex_log_parts_ldbl(_z);

    return d_internal_complex_parts_of_ldbl(
        ( (_z.part[0] == _z.part[0])            &&
          (_z.part[1] == _z.part[1])            &&
          (d_internal_complex_finite_ldbl(_z))  &&
          ( (_z.part[0] != 0.0L) ||
            (_z.part[1] != 0.0L) ) )
            ? d_internal_complex_part_product_ldbl(l.part[0], k) : l.part[0],
        d_internal_complex_part_product_ldbl(l.part[1], k));
}

// d_internal_complex_log2_parts_ldbl, d_internal_complex_log10_parts_ldbl
//   log2 _z and log10 _z (above).
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_log2_parts_ldbl(
    struct dj_complex_ldbl _z
)
{
    return d_internal_complex_log_in_parts_ldbl(_z, false);
}

D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_log10_parts_ldbl(
    struct dj_complex_ldbl _z
)
{
    return d_internal_complex_log_in_parts_ldbl(_z, true);
}

// d_internal_complex_log1p_little_ldbl
//   log |1 + _x + i _y| of a little _x and _y, not both 0, as a part: t - t^2,
// 2t = |1 + z|^2 - 1, of t = x + (x^2 + y^2) / 2, whose terms may cancel, summed
// exactly, each scaled by the binade of the larger of x and the squares, so
// that no square falls below the normal numbers.
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_complex_log1p_little_ldbl(
    long double _x,
    long double _y
)
{
    const struct dj_complex_ldbl z = d_internal_complex_make_ldbl(_x, _y);
    const int m = d_internal_complex_magnitude_exponent_ldbl(z);
    const struct dj_complex_ldbl s = d_internal_complex_scaled_by_ldbl(z, -m);
    const int own = (_x == 0.0L) ? (2 * m)
                                 : d_internal_complex_exponent_ldbl(_x);
    const int e   = (own > (2 * m)) ? own : (2 * m);
    const struct dj_internal_math_pair_ldbl xx =
        d_internal_math_product_exact_ldbl(s.part[0], s.part[0]);
    const struct dj_internal_math_pair_ldbl yy =
        d_internal_math_product_exact_ldbl(s.part[1], s.part[1]);
    // half the squares' own power of 2
    const long double half = d_internal_complex_scale_ldbl(1.0L,
                                                           (2 * m) - e - 1);
    struct dj_internal_math_expansion_ldbl w = { { 0.0L }, 0 };
    struct dj_internal_math_pair_ldbl      t = { 0.0L, 0.0L };

    w = d_internal_math_expansion_grow_ldbl(w, xx.low * half);
    w = d_internal_math_expansion_grow_ldbl(w, yy.low * half);
    w = d_internal_math_expansion_grow_ldbl(w, xx.high * half);
    w = d_internal_math_expansion_grow_ldbl(w, yy.high * half);
    w = d_internal_math_expansion_grow_ldbl(
        w, d_internal_complex_scale_ldbl(_x, -e));
    t = d_internal_complex_sum_pair_ldbl(w);

    return d_internal_complex_part_of_ldbl(
        d_internal_math_two_sum_ldbl(
            t.high,
            t.low - ((t.high * t.high) *
                     d_internal_complex_scale_ldbl(1.0L, e))), e);
}

// d_internal_complex_log1p_parts_ldbl
//   log(1 + _z), 1 + z never rounded: 1 + x is the pair two-sum gives, and the
// angle its arc-tangent with y. log |1 + z| is half the logarithm of |1 + z|^2,
// summed exactly where it is from 1/2 to 2, however near 1, and of a little z
// its own series (log1p_little, above); elsewhere of 1 + x's pair and y, or of
// its high part where the low one is 0 or, past 2^200 in a part, far below what
// the pairs carry. At an infinite or NaN part, clog's value at 1 + z; at z = -1,
// -inf with y's zero.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_log1p_parts_ldbl(
    struct dj_complex_ldbl _z
)
{
    const long double x      = _z.part[0];
    const long double y      = _z.part[1];
    const long double ax     = d_internal_complex_abs_ldbl(x);
    const long double ay     = d_internal_complex_abs_ldbl(y);
    const long double little = d_internal_complex_little_ldbl();

    // an infinite or NaN part, which 1 + z keeps
    if (!d_internal_complex_finite_ldbl(_z))
    {
        return d_internal_complex_log_parts_ldbl(
            d_internal_complex_make_ldbl(x + 1.0L, y));
    }

    // -1: the logarithm of a zero
    if ( (x == -1.0L) &&
         (y == 0.0L) )
    {
        return d_internal_complex_parts_exact_ldbl(
            -d_internal_math_infinity_ldbl(), y);
    }

    // 0: itself
    if ( (x == 0.0L) &&
         (y == 0.0L) )
    {
        return d_internal_complex_parts_exact_ldbl(x, y);
    }

    {
        // 1 + x exactly, as a pair
        const struct dj_internal_math_pair_ldbl u =
            d_internal_math_two_sum_ldbl(1.0L, x);
        const long double rough = (ax < 4.0L) && (ay < 4.0L)
                                      ? ((u.high * u.high) + (y * y)) : 16.0L;
        struct dj_internal_complex_part_ldbl half =
            d_internal_complex_part_exact_ldbl(0.0L);

        // little: x + (x^2 + y^2) / 2
        if ( (ax < little) &&
             (ay < little) )
        {
            half = d_internal_complex_log1p_little_ldbl(x, y);
        }
        // near the unit circle about -1: |1 + z|^2 = 1 + 2x + x^2 + y^2
        else if ( (rough >= 0.5L) &&
                  (rough <= 2.0L) )
        {
            const struct dj_internal_math_pair_ldbl xx =
                d_internal_math_product_exact_ldbl(x, x);
            const struct dj_internal_math_pair_ldbl yy =
                d_internal_math_product_exact_ldbl(y, y);
            struct dj_internal_math_expansion_ldbl w = { { 0.0L }, 0 };

            w    = d_internal_math_expansion_grow_ldbl(w, xx.low);
            w    = d_internal_math_expansion_grow_ldbl(w, yy.low);
            w    = d_internal_math_expansion_grow_ldbl(w, xx.high);
            w    = d_internal_math_expansion_grow_ldbl(w, yy.high);
            w    = d_internal_math_expansion_grow_ldbl(w, 2.0L * x);
            w    = d_internal_math_expansion_grow_ldbl(w, 1.0L);
            half = d_internal_complex_part_of_ldbl(
                d_internal_complex_log_of_sum_ldbl(w, rough, false), -1);
        }
        // 1 + x exact, or 2^200 out and its low part past the pairs
        else if ( (u.low == 0.0L)                                      ||
                  (ax >= d_internal_math_pow2_ldbl(200))               ||
                  (ay >= d_internal_math_pow2_ldbl(200)) )
        {
            half = d_internal_complex_log_abs_ldbl(u.high, y, false);
        }
        else
        {
            const struct dj_internal_math_pair_ldbl square =
                d_internal_complex_pair_squares_ldbl(
                    u, d_internal_math_pair_of_ldbl(y, 0.0L));

            half = d_internal_complex_part_of_ldbl(
                d_internal_math_log_accurate_of_pair_ldbl(
                    square.high,
                    d_internal_math_pair_of_ldbl(square.low, 0.0L), 0), -1);
        }

        return d_internal_complex_parts_of_ldbl(
            half,
            d_internal_complex_part_signed_ldbl(
                d_internal_complex_arg_of_ldbl(
                    d_internal_complex_part_of_ldbl(u, 0),
                    d_internal_complex_part_exact_ldbl(ay), false), y));
    }
}

// d_internal_complex_ln2_reduced_ldbl
//   _y ln 2 = n pi/2 + (r + r_lo), |r| <= pi/4, for |_y| >= 1 and finite:
// elementary.h's reduction by Payne and Hanek's method (its section 1.3),
// with 2 ln 2 / pi's digits in 2/pi's place - y's digits, base 2^24, times
// as many of them as y's exponent reaches, in exact columns of 48-bit
// products; the integer part kept only mod 4, the fraction from its first
// nonzero digit to past twice long double's precision, then times pi/2 -
// so that y ln 2 is reduced exactly for every y, as no product y ln 2 in any
// precision could be past 2^P.
D_MATH_FN_KERNEL struct dj_internal_math_reduced_ldbl
d_internal_complex_ln2_reduced_ldbl(
    long double _y
)
{
    const long double radix   = 16777216.0L;
    const long double ay      = (_y < 0.0L) ? -_y : _y;
    const struct dj_internal_math_binade_ldbl binade =
        d_internal_math_binade_of_ldbl(ay);
    // 2^(24 a) <= |y| < 2^(24 (a + 1))
    const int         a       = binade.exponent / 24;
    // pi/2 = pio2_hi + pio2_lo, pio2_hi of 31 bits: exact as written
    const long double pio2_hi = 1.570796326734125614166259765625L;
    const long double pio2_lo = 6.077100506506192601475144209858469968755e-11L;
    long double       digits[6]   = { 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, 0.0L };
    long double       columns[21] = { 0.0L };
    long double       v           = ay * d_internal_math_pow2_ldbl(-24 * a);
    long double       quadrant    = 0.0L;
    bool              negative    = false;
    int               count       = 0;
    int               first       = 1;
    int               i           = 0;
    int               c           = 0;
    struct dj_internal_math_reduced_ldbl result = { 0.0L, 0.0L, 0 };

    // y's digits, base 2^24, from 2^(24 a) down: six reach 120 bits
    for (i = 0; ( (i < 6) && (v != 0.0L) ); ++i)
    {
        digits[i] = d_internal_math_floor_small_ldbl(v);
        v         = (v - digits[i]) * radix;
        count     = i + 1;
    }

    // y 2 ln 2 / pi in columns of weight 2^(-24 c): the columns of weight
    // 2^24 and up, multiples of 4, left out; every sum exact
    for (c = 0; c <= 20; ++c)
    {
        long double sum = 0.0L;

        for (i = 0; i < count; ++i)
        {
            sum += digits[i] *
                   (long double)d_internal_complex_ln2_turns_digit_ldbl(
                       c + a - 1 - i);
        }

        columns[c] = sum;
    }

    // the carries, from the last column up
    for (c = 20; c >= 1; --c)
    {
        const long double carry =
            d_internal_math_floor_small_ldbl(columns[c] / radix);

        columns[c]     -= carry * radix;
        columns[c - 1] += carry;
    }

    // the integer part, mod 4
    quadrant = columns[0] -
               (4.0L * d_internal_math_floor_small_ldbl(columns[0] / 4.0L));

    // to the nearest integer: a fraction of a half or more is one more turn
    // and, below it, 1 - the fraction, its digits complemented
    if (columns[1] >= (radix / 2.0L))
    {
        negative = true;
        quadrant = (quadrant >= 3.0L) ? 0.0L
                                      : (quadrant + 1.0L);

        for (c = 1; c <= 20; ++c)
        {
            columns[c] = (radix - 1.0L) - columns[c];
        }

        columns[20] += 1.0L;

        for (c = 20; ( (c >= 2) && (columns[c] >= radix) ); --c)
        {
            columns[c]     -= radix;
            columns[c - 1] += 1.0L;
        }
    }

    // the fraction's first nonzero digit
    while ( (first < 20) &&
            (columns[first] == 0.0L) )
    {
        ++first;
    }

    {
        // the fraction as hi + lo, from that digit to past twice long
        // double's precision (fast two-sums: each digit is below the sum)
        const int   last  = ((first + ((2 * LDBL_MANT_DIG) / 24) + 2) < 20)
                                ? (first + ((2 * LDBL_MANT_DIG) / 24) + 2)
                                : 20;
        long double scale = d_internal_math_pow2_ldbl(-24 * first);
        long double hi    = 0.0L;
        long double lo    = 0.0L;

        for (c = first; c <= last; ++c)
        {
            const long double term = columns[c] * scale;
            const long double sum  = hi + term;

            lo    += term - (sum - hi);
            hi     = sum;
            scale /= radix;
        }

        {
            // renormalized, then times pi/2: f_hi pio2_hi exactly, the rest
            // rounded below it
            const long double f_hi = hi + lo;
            const long double f_lo = lo - (f_hi - hi);
            const struct dj_internal_math_pair_ldbl head =
                d_internal_math_product_exact_ldbl(f_hi, pio2_hi);
            const long double rest = head.low +
                                     ((f_hi * pio2_lo) + (f_lo * pio2_hi));

            result.r    = head.high + rest;
            result.r_lo = rest - (result.r - head.high);
        }
    }

    // the signs: the fraction's, then y's, -y being (-n) pi/2 - r
    if (negative != (_y < 0.0L))
    {
        result.r    = -result.r;
        result.r_lo = -result.r_lo;
    }

    if ( (_y < 0.0L) &&
         (quadrant != 0.0L) )
    {
        quadrant = 4.0L - quadrant;
    }

    result.quadrant = (int)quadrant;

    return result;
}

// d_internal_complex_cis_ln2_ldbl
//   cos(_y ln 2) and sin(_y ln 2) as pairs (angle's), _y finite: below 1 in
// magnitude, y ln 2 itself as a pair, ln 2 held as the exponential holds it,
// within pi/4; past it, reduced by pi/2 exactly (ln2_reduced).
D_MATH_FN_KERNEL struct dj_internal_math_sin_cos_ldbl
d_internal_complex_cis_ln2_ldbl(
    long double _y
)
{
    // ln 2 = ln2_hi + ln2_lo, ln2_hi cut to 32 bits: exact as written
    const long double ln2_hi = 0.69314718036912381649017333984375L;
    const long double ln2_lo = 1.908214929270587816144265680755001344e-10L;

    if ( (_y < 1.0L) &&
         (_y > -1.0L) )
    {
        const struct dj_internal_math_pair_ldbl p =
            d_internal_math_product_exact_ldbl(_y, ln2_hi);
        const struct dj_internal_math_pair_ldbl t =
            d_internal_math_two_sum_ldbl(p.high, p.low + (_y * ln2_lo));

        return d_internal_math_sin_cos_angle_ldbl(t.high, t.low, 0);
    }

    {
        const struct dj_internal_math_reduced_ldbl r =
            d_internal_complex_ln2_reduced_ldbl(_y);

        return d_internal_math_sin_cos_angle_ldbl(r.r, r.r_lo, r.quadrant);
    }
}

// d_internal_complex_exp2_of_ldbl
//   2^_x, |_x| below 2^16, as a part: k the integer nearest x, x - k exact, and
// e to (x - k) ln 2 as a pair, ln 2 a head of 32 bits, exact as written, and
// the rest.
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_complex_exp2_of_ldbl(
    long double _x
)
{
    const long double ln2_hi = 0.69314718036912381649017333984375L;
    const long double ln2_lo = 1.908214929270587816144265680755001344e-10L;
    const int         k      = d_internal_math_nearest_int_ldbl(_x);
    const long double r      = _x - (long double)k;
    const struct dj_internal_math_pair_ldbl p =
        d_internal_math_product_exact_ldbl(r, ln2_hi);
    struct dj_internal_complex_part_ldbl result =
        d_internal_complex_exp_of_ldbl(
            d_internal_math_two_sum_ldbl(p.high, p.low + (r * ln2_lo)));

    result.exponent = result.exponent + k;

    return result;
}

// d_internal_complex_exp2_parts_ldbl
//   2^_z = 2^x (cos(y ln 2) + i sin(y ln 2)): 2^x (exp2_of, above) times each
// of the angle's (cis_ln2, above); of a little y, 1 and y ln 2. Past 33000 either way,
// infinities and zeros in the angle's directions; where a part is infinite or
// NaN, cexp's values (G.6.3.1) with y ln 2 for y.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_exp2_parts_ldbl(
    struct dj_complex_ldbl _z
)
{
    const long double x = _z.part[0];
    const long double y = _z.part[1];

    // a part infinite or NaN: cexp's value, at y itself or at a finite y's
    // y ln 2, for its direction alone
    if (!d_internal_complex_finite_ldbl(_z))
    {
        struct dj_internal_complex_parts_ldbl a =
            d_internal_complex_exp_parts_ldbl(_z);

        if ( (d_internal_complex_is_inf_ldbl(x))   &&
             (!d_internal_complex_is_inf_ldbl(y))  &&
             (y == y)                              &&
             (y != 0.0L) )
        {
            const struct dj_internal_math_sin_cos_ldbl t =
                d_internal_complex_cis_ln2_ldbl(y);
            const long double m = (x > 0.0L) ? x : 0.0L;

            a = d_internal_complex_parts_exact_ldbl(
                d_internal_complex_copysign_ldbl(m, t.cosine.high),
                d_internal_complex_copysign_ldbl(m, t.sine.high));
        }

        return a;
    }

    {
        const long double little = d_internal_complex_little_ldbl();
        const bool        tiny   = ( (y < little) &&
                                     (y > -little) );
        // ln 2 as a pair, its head of 32 bits exact as written
        const struct dj_internal_math_pair_ldbl ln2 =
            d_internal_math_pair_of_ldbl(
                0.69314718036912381649017333984375L,
                1.908214929270587816144265680755001344e-10L);
        struct dj_internal_complex_part_ldbl c =
            d_internal_complex_part_exact_ldbl(1.0L);
        struct dj_internal_complex_part_ldbl s =
            d_internal_complex_part_scaled_ldbl(tiny ? y : 0.0L);

        if (tiny)
        {
            s = d_internal_complex_part_product_ldbl(
                s, d_internal_complex_part_of_ldbl(ln2, 0));
        }
        else
        {
            const struct dj_internal_math_sin_cos_ldbl t =
                d_internal_complex_cis_ln2_ldbl(y);

            c = d_internal_complex_part_of_ldbl(t.cosine, 0);
            s = d_internal_complex_part_of_ldbl(t.sine, 0);
        }

        // past either end of the range, whatever y
        if ( (x > 33000.0L) ||
             (x < -33000.0L) )
        {
            const long double e = (x > 0.0L) ?
                                      d_internal_math_infinity_ldbl() : 0.0L;

            return d_internal_complex_parts_exact_ldbl(
                d_internal_complex_copysign_ldbl(e, c.value.high),
                (y == 0.0L) ? y : d_internal_complex_copysign_ldbl(
                                      e, s.value.high));
        }

        {
            const struct dj_internal_complex_part_ldbl m =
                d_internal_complex_exp2_of_ldbl(x);

            return d_internal_complex_parts_of_ldbl(
                d_internal_complex_part_product_ldbl(m, c),
                d_internal_complex_part_product_ldbl(m, s));
        }
    }
}

// d_internal_complex_expm1_little_ldbl
//   Re(e^(_x + i _y)) - 1 of a little _x and _y, as a part: x + (x^2 - y^2) / 2
// - x y^2 / 2 + y^4 / 24, the first terms, which may cancel, summed exactly,
// each scaled by the binade of the larger of x and the squares, so that no
// square falls below the normal numbers; 0 of a 0, and -0 on the imaginary
// axis where it underflows.
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_complex_expm1_little_ldbl(
    long double _x,
    long double _y
)
{
    const struct dj_complex_ldbl z = d_internal_complex_make_ldbl(_x, _y);

    // the real axis: x + x^2 / 2
    if (_y == 0.0L)
    {
        const struct dj_internal_complex_part_ldbl v =
            d_internal_complex_part_scaled_ldbl(_x);

        return (_x == 0.0L)
                   ? v
                   : d_internal_complex_part_of_ldbl(
                         d_internal_math_two_sum_ldbl(
                             v.value.high,
                             (v.value.high * _x) / 2.0L), v.exponent);
    }

    {
        const int m = d_internal_complex_magnitude_exponent_ldbl(z);
        const struct dj_complex_ldbl s =
            d_internal_complex_scaled_by_ldbl(z, -m);
        const int own = (_x == 0.0L) ? (2 * m)
                                     : d_internal_complex_exponent_ldbl(_x);
        const int e   = (own > (2 * m)) ? own : (2 * m);
        const long double x = d_internal_complex_scale_ldbl(_x, -e);
        const struct dj_internal_math_pair_ldbl xx =
            d_internal_math_product_exact_ldbl(s.part[0], s.part[0]);
        const struct dj_internal_math_pair_ldbl yy =
            d_internal_math_product_exact_ldbl(s.part[1], s.part[1]);
        // half the squares' own power of 2, and y^2 itself
        const long double half   = d_internal_complex_scale_ldbl(
            1.0L, (2 * m) - e - 1);
        const long double square = d_internal_complex_scale_ldbl(yy.high,
                                                                 2 * m);
        struct dj_internal_math_expansion_ldbl w = { { 0.0L }, 0 };
        struct dj_internal_math_pair_ldbl      t = { 0.0L, 0.0L };

        w = d_internal_math_expansion_grow_ldbl(w, xx.low * half);
        w = d_internal_math_expansion_grow_ldbl(w, -yy.low * half);
        w = d_internal_math_expansion_grow_ldbl(w, xx.high * half);
        w = d_internal_math_expansion_grow_ldbl(w, -yy.high * half);
        w = d_internal_math_expansion_grow_ldbl(w, x);
        t = d_internal_complex_sum_pair_ldbl(w);

        return d_internal_complex_part_of_ldbl(
            d_internal_math_two_sum_ldbl(
                t.high,
                t.low + (square * (((yy.high * half) / 12.0L) - (x / 2.0L)))),
            e);
    }
}

// d_internal_complex_expm1_parts_ldbl
//   e^_z - 1. Within ln 2 / 2 of the imaginary axis, Re = (e^x - 1) - 2 e^x
// sin^2(y/2) and Im = 2 e^x sin(y/2) cos(y/2), e^x - 1 by the series above and
// y/2's sine and cosine pairs, so that neither term rounds before their
// difference, which loses to the cancellation near the curve e^x cos y = 1
// through 0 only the pairs' own precision, some 2^-(P+28) of the terms; of a
// little z, x + (x^2 - y^2) / 2, summed exactly, and y (1 + x). Elsewhere Re =
// e^x cos y - 1 and Im = e^x sin y, e^x as (m + m_lo) 2^k and the 1 subtracted
// as 2^-k before the scaling, so that the difference is formed to the pairs'
// precision too; past k = 2P + 40 the 1 lies below every pair, and below its
// negative the value below half of 1's last place. Where a part is infinite or
// NaN, cexp's value (G.6.3.1) less 1.
D_MATH_FN_KERNEL struct dj_internal_complex_parts_ldbl
d_internal_complex_expm1_parts_ldbl(
    struct dj_complex_ldbl _z
)
{
    const long double x      = _z.part[0];
    const long double y      = _z.part[1];
    const long double ax     = d_internal_complex_abs_ldbl(x);
    const long double ay     = d_internal_complex_abs_ldbl(y);
    const long double little = d_internal_complex_little_ldbl();

    // an infinite or NaN part, and past either end of the range: cexp's
    // value, less 1
    if ( (!d_internal_complex_finite_ldbl(_z)) ||
         (ax > 23000.0L) )
    {
        const struct dj_internal_complex_parts_ldbl e =
            d_internal_complex_exp_parts_ldbl(_z);

        return d_internal_complex_parts_of_ldbl(
            d_internal_complex_part_exact_ldbl(e.part[0].value.high - 1.0L),
            e.part[1]);
    }

    // little: z + z^2 / 2
    if ( (ax < little) &&
         (ay < little) )
    {
        return d_internal_complex_parts_of_ldbl(
            d_internal_complex_expm1_little_ldbl(x, y),
            d_internal_complex_part_product_ldbl(
                d_internal_complex_part_scaled_ldbl(y),
                d_internal_complex_part_of_ldbl(
                    d_internal_math_two_sum_ldbl(1.0L, x), 0)));
    }

    // near the imaginary axis: the half angle's way
    if (ax <= 0.346573590279972654708616060729088284L)
    {
        const struct dj_internal_math_pair_ldbl e1 =
            d_internal_math_expm1_pair_ldbl(x);
        const struct dj_internal_complex_part_ldbl ex =
            d_internal_complex_part_of_ldbl(
                d_internal_math_pair_sum_ldbl(
                    d_internal_math_pair_of_ldbl(1.0L, 0.0L), e1), 0);
        // y/2's cosine and sine: of a little y, halved by its exponent, as
        // half of a subnormal may round
        const bool tiny = (ay < little);
        const struct dj_internal_complex_parts_ldbl a =
            d_internal_complex_cis_parts_ldbl(tiny ? y : (y / 2.0L));
        const struct dj_internal_complex_parts_ldbl h =
            d_internal_complex_parts_of_ldbl(
                a.part[0],
                d_internal_complex_part_of_ldbl(
                    a.part[1].value, a.part[1].exponent - (tiny ? 1 : 0)));
        const struct dj_internal_complex_part_ldbl es =
            d_internal_complex_part_product_ldbl(ex, h.part[1]);
        // 2 e^x sin^2(y/2) and 2 e^x sin(y/2) cos(y/2), doubled exactly
        const struct dj_internal_complex_part_ldbl t =
            d_internal_complex_part_product_ldbl(es, h.part[1]);
        const struct dj_internal_math_pair_ldbl twice =
            d_internal_complex_pair_shifted_ldbl(t.value, t.exponent + 1);
        struct dj_internal_complex_part_ldbl im =
            d_internal_complex_part_product_ldbl(es, h.part[0]);

        im.exponent = im.exponent + 1;

        return d_internal_complex_parts_of_ldbl(
            d_internal_complex_part_of_ldbl(
                d_internal_math_pair_sum_ldbl(
                    e1, d_internal_math_pair_negated_ldbl(twice)), 0), im);
    }

    {
        const struct dj_internal_complex_parts_ldbl e =
            d_internal_complex_exp_parts_ldbl(_z);
        const int k = e.part[0].exponent;

        // e^x cos y below half of 1's last place
        if (k < -((2 * LDBL_MANT_DIG) + 40))
        {
            return d_internal_complex_parts_of_ldbl(
                d_internal_complex_part_exact_ldbl(-1.0L), e.part[1]);
        }

        // the 1 below every pair
        if (k > ((2 * LDBL_MANT_DIG) + 40))
        {
            return e;
        }

        return d_internal_complex_parts_of_ldbl(
            d_internal_complex_part_of_ldbl(
                d_internal_math_pair_sum_ldbl(
                    e.part[0].value,
                    d_internal_math_pair_of_ldbl(
                        -d_internal_math_pow2_ldbl(-k), 0.0L)), k),
            e.part[1]);
    }
}

// d_internal_complex_cancelled_spare_ldbl
//   what a part _p may be off by, in units of 2^-(P + 1) of itself, where it is
// a difference of terms at most _size, each good to 2^-(P + 28) of itself: what
// every part may (d_internal_math_spare_ldbl), and those terms' errors.
D_MATH_FN_KERNEL long double
d_internal_complex_cancelled_spare_ldbl(
    struct dj_internal_complex_part_ldbl _p,
    long double                          _size
)
{
    const long double high = d_internal_complex_abs_ldbl(_p.value.high);

    // a zero, or a size past the exponents: 1 + 1, which nothing decides
    if ( (!(high > 0.0L))       ||
         (_p.exponent > 1000)   ||
         (_p.exponent < -1000) )
    {
        return (high > 0.0L) ? d_internal_math_spare_ldbl() : 2.0L;
    }

    return d_internal_math_spare_ldbl() +
           (((_size * d_internal_math_pow2_ldbl(-_p.exponent)) / high) *
            0.000000007450580596923828125L);
}

// d_internal_complex_expm1_spare_ldbl, d_internal_complex_log1p_spare_ldbl
//   what the real part of e^_z - 1, _p, may be off by, and that of log(1 + _z),
// in units of 2^-(P + 1) of itself: e^x - 1 and 2 e^x sin^2(y/2), or e^x cos y
// and 1, cancel near the curve e^x cos y = 1, and x and y^2/2 near z = 0, where
// log(1 + z) is their series.
D_MATH_FN_KERNEL long double
d_internal_complex_expm1_spare_ldbl(
    struct dj_internal_complex_parts_ldbl _p,
    struct dj_complex_ldbl                _z
)
{
    const long double ax = d_internal_complex_abs_ldbl(_z.part[0]);

    return d_internal_complex_cancelled_spare_ldbl(
        _p.part[0], (ax < 0.5L) ? (2.0L * ax) : 1.0L);
}

D_MATH_FN_KERNEL long double
d_internal_complex_log1p_spare_ldbl(
    struct dj_internal_complex_parts_ldbl _p,
    struct dj_complex_ldbl                _z
)
{
    const long double ax     = d_internal_complex_abs_ldbl(_z.part[0]);
    const long double ay     = d_internal_complex_abs_ldbl(_z.part[1]);
    const long double little = d_internal_complex_little_ldbl();

    return ( (ax < little) &&
             (ay < little) )
               ? d_internal_complex_cancelled_spare_ldbl(_p.part[0], ax)
               : d_internal_math_spare_ldbl();
}

"""
