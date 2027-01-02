"""gen_c_math.power - the text of power.h (S439).

One module of scripts/gen_c_math_float.py, which runs them all; see it."""

from .common import (FAMILIES, banner, instantiate, overload_section)
from .pow_d import (pow_d_swap)


# -----------------------------------------------------------------------------
# power.h
# -----------------------------------------------------------------------------
# As exponential.h's: kernels written once, in long double, on elementary.h's
# exact sums and products, every family rounding once. The cube root and the
# hypotenuse are settled to the family's last bit, as elementary.h's square
# root is.

POWER_KERNELS = r"""
//==============================================================================
// 1.  THE KERNELS (long double)
//==============================================================================
// Every family's cube root and power are computed here, in long double. The
// cube root: Newton's iteration to within a long double's last place or two,
// rounded to the family, then the family's last bit settled exactly - by the
// sign of (t + h)^3 - m, t the candidate and t + h a midpoint beside it, from
// an approximation where its error bound decides it and otherwise from an
// exact sum. The cube root of a value of the family never lies on one of its
// midpoints - a midpoint has a bit past the family's precision, and its cube
// three times as many - so the sign is never 0, and the root is correctly
// rounded. The power: exp(y log x), the logarithm and the exponential carried
// in pairs to 18 bits and more past long double's precision, and the exact
// powers - the only ones that can lie on a midpoint - computed exactly.
// Nothing depends on long double's format beyond <float.h>: the text is the
// same for an x87's 64 bits, for a long double that is double, and for a
// quad's 113 bits.


// 1.1    Exact sums of many terms
//------------------------------------------------------------------------------
// A sum of long doubles held exactly as an expansion: nonoverlapping parts,
// the least first, each term added by Shewchuk's grow-expansion - the term
// carried up through the parts by two-sums, what each leaves kept and its
// zeros dropped. The sum's sign is its largest part's.

// dj_internal_math_expansion_ldbl
//   struct: an exact sum of up to 16 long doubles, as nonoverlapping parts,
// the least first, and how many parts are in use.
struct dj_internal_math_expansion_ldbl
{
    long double part[16];
    int         count;
};

// d_internal_math_expansion_grow_ldbl
//   _e + _b, exactly, as an expansion of at most one more part.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_expansion_ldbl
d_internal_math_expansion_grow_ldbl(
    struct dj_internal_math_expansion_ldbl _e,
    long double                          _b
)
{
    struct dj_internal_math_expansion_ldbl result = { { 0.0L }, 0 };
    long double                          carry  = _b;
    int                                  i      = 0;

    for (i = 0; i < _e.count; ++i)
    {
        const struct dj_internal_math_pair_ldbl s =
            d_internal_math_two_sum_ldbl(carry, _e.part[i]);

        carry = s.high;

        if (s.low != 0.0L)
        {
            result.part[result.count] = s.low;
            ++result.count;
        }
    }

    if (carry != 0.0L)
    {
        result.part[result.count] = carry;
        ++result.count;
    }

    return result;
}

// 1.2    The sign of a cube about a midpoint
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

// 1.3    The cube root's approximation
//------------------------------------------------------------------------------

// d_internal_math_cbrt_newton_ldbl
//   cbrt(_m), _m in [1, 8), to within a long double's last place or two: a
// quadratic within 1.6% of it, then five steps of Newton's iteration, each
// squaring the relative error - past a quad's precision.
D_CONSTEXPR_CPP14_INLINE long double
d_internal_math_cbrt_newton_ldbl(
    long double _m
)
{
    long double root = 0.7625L + (_m * (0.2681L - (_m * 0.01467L)));
    int         i    = 0;

    for (i = 0; i < 5; ++i)
    {
        root = root - ((((root * root) * root) - _m) /
                       ((3.0L * root) * root));
    }

    return root;
}

// 1.4    The exponential, in pairs
//------------------------------------------------------------------------------
// e^x - 1 near 0 and e^x, each good to some 2^-(P + 28) of itself: past the
// precision exponential.h's kernels carry, whose terms round in long double,
// and the next section but one's, whose series is in pairs to r^5 alone. What
// is made of them - the hyperbolic functions, the complex ones - then rounds
// to the same float or double whatever long double's precision P is, but where
// the value lies that near a midpoint, and where two of them are subtracted,
// as a complex e^z - 1 subtracts them, the difference keeps that precision
// (S811).

// d_internal_math_expm1_pair_ldbl
//   e^_r - 1 as a pair, |_r| <= ln 2 / 2 (a last place past it does no
// harm): the exponential's series in pairs to r^8 - r + r^2 (1/2 + r (1/3! + r
// (1/4! + ... + r (1/8! + r g)))), the coefficients' heads of 32 bits, exact
// as written, and g = (1/9!)(1 + r/10 (1 + r/11 (...))) in long double -
// without its leading 1, so that the pair keeps its precision relative to e^r
// - 1 itself.
D_MATH_FN_KERNEL struct dj_internal_math_pair_ldbl
d_internal_math_expm1_pair_ldbl(
    long double _r
)
{
    // 1/3! ... 1/8!: heads of 32 bits, exact as written
    const struct dj_internal_math_pair_ldbl c[6] = {
        { 0.166666666627861559391021728515625L,
          3.880510727564493815104166666666666666667e-11L },
        { 0.04166666665696538984775543212890625L,
          9.701276818911234537760416666666666666667e-12L },
        { 0.00833333333139307796955108642578125L,
          1.940255363782246907552083333333333333333e-12L },
        { 0.0013888888888686778955161571502685546875L,
          2.021099337273173862033420138888888888889e-14L },
        { 0.0001984126984098111279308795928955078125L,
          2.887284767533105517190600198412698412698e-15L },
        { 0.0000248015873012263909913599491119384765625L,
          3.609105959416381896488250248015873015873e-16L } };
    const struct dj_internal_math_pair_ldbl r =
        d_internal_math_pair_of_ldbl(_r, 0.0L);
    // r^2 as a pair: r r exactly
    const struct dj_internal_math_pair_ldbl r2 =
        d_internal_math_product_exact_ldbl(_r, _r);
    struct dj_internal_math_pair_ldbl series = { 0.0L, 0.0L };
    long double                     g      = 1.0L;
    int                             n      = 0;

    // 9! g = 1 + r/10 (1 + r/11 (...)), from the last term that counts in
    for (n = (LDBL_MANT_DIG > 64) ? 28 : 21; n >= 10; --n)
    {
        g = 1.0L + ((_r / (long double)n) * g);
    }

    // 1/8! + r g, then 1/7! + r (...) down to 1/3!, in pairs
    series = d_internal_math_pair_sum_ldbl(
        c[5], d_internal_math_pair_product_ldbl(
                  r, d_internal_math_pair_of_ldbl(g / 362880.0L, 0.0L)));

    for (n = 4; n >= 0; --n)
    {
        series = d_internal_math_pair_sum_ldbl(
            c[n], d_internal_math_pair_product_ldbl(r, series));
    }

    // 1/2 + r (...), then r + r^2 (...)
    series = d_internal_math_pair_sum_ldbl(
        d_internal_math_pair_of_ldbl(0.5L, 0.0L),
        d_internal_math_pair_product_ldbl(r, series));

    return d_internal_math_pair_sum_ldbl(
        r, d_internal_math_pair_product_ldbl(r2, series));
}

// d_internal_math_exp_split_accurate_of_ldbl
//   e^_x as (y + y_lo) 2^k, for |_x| below 2^15: k the integer nearest x / ln
// 2, r = x - k ln 2 with ln 2 in three parts - two heads of 32 bits and the
// rest, so that k times either head is exact and r a pair to 2^-(2P - 15) of 1
// - and e^r = 1 + (e^r_hi - 1)(1 + r_lo) + r_lo by the series above, y_lo
// keeping the sign of what the sum with 1 loses.
D_MATH_FN_KERNEL struct dj_internal_math_exp_split_ldbl
d_internal_math_exp_split_accurate_of_ldbl(
    long double _x
)
{
    const long double log2e = 1.442695040888963407359924681001892137L;
    // ln 2 = l1 + l2 + l3, l1 and l2 of 32 bits each: exact as written
    const long double l1 = 0.69314718036912381649017333984375L;
    const long double l2 =
        0.0000000001908214928843070257169500791860627941787242889404296875L;
    const long double l3 = 4.275175589747648888943734018153096518025e-20L;
    const long double t  = _x * log2e;
    const int         k  = (int)((t < 0.0L) ? (t - 0.5L) : (t + 0.5L));
    const long double kk = (long double)k;
    // x - k l1 exact (Sterbenz's lemma), k l2 exact, k l3 by Dekker's
    // product, every error kept
    const struct dj_internal_math_pair_ldbl a =
        d_internal_math_two_sum_ldbl(_x - (kk * l1), -(kk * l2));
    const struct dj_internal_math_pair_ldbl b =
        d_internal_math_product_exact_ldbl(kk, l3);
    const struct dj_internal_math_pair_ldbl r =
        d_internal_math_pair_sum_ldbl(
            a, d_internal_math_pair_of_ldbl(-b.high, -b.low));
    const struct dj_internal_math_pair_ldbl e =
        d_internal_math_expm1_pair_ldbl(r.high);
    // 1 + e (1 + r_lo) + r_lo: r_lo below 2^-P, its square past the pair
    const struct dj_internal_math_pair_ldbl y =
        d_internal_math_pair_sum_settled_ldbl(
            d_internal_math_pair_of_ldbl(1.0L, 0.0L),
            d_internal_math_pair_sum_ldbl(
                e, d_internal_math_pair_of_ldbl(r.low * (1.0L + e.high),
                                                0.0L)));
    struct dj_internal_math_exp_split_ldbl result = { 1.0L, 0.0L, 0 };

    result.y    = y.high;
    result.y_lo = y.low;
    result.k    = k;

    return result;
}

// 1.5    The logarithm, past long double's precision
//------------------------------------------------------------------------------
// x^y = exp(y log x) magnifies log x's relative error by y log x, up to
// 2^14: the power needs the logarithm to some 30 bits past long double's
// precision. log(m 2^e) = e ln 2 + 2 atanh(s), s = (m - 1) / (m + 1) carried
// as s + s_lo, as exponential.h's section 1.2 has it, but atanh's series in
// pairs: 2s (1 + z (1/3 + z (1/5 + z (1/7 + z (1/9 + z (1/11 + z q)))))),
// z = s^2 below 0.03, each coefficient held as ln 2 is - a head cut to 32
// bits, exact as written, and the rest - and q, the series from 1/13, in
// long double: z^6 times its error lies past 2^-30 of the value. e ln 2 is
// e ln2_hi, exact, and e ln2_lo by Dekker's product, the sum of the heads
// exact; ln 2's two parts carry it to 2^-(P + 32) for every exponent.

// d_internal_math_log_accurate_of_ldbl
//   log(_m 2^_exponent), _m in [1/sqrt(2), sqrt(2)], as a pair, to about
// 2^-(P + 30) of the value.
D_MATH_FN_KERNEL struct dj_internal_math_pair_ldbl
d_internal_math_log_accurate_of_ldbl(
    int         _exponent,
    long double _m
)
{
    const long double ln2_hi = 0.69314718036912381649017333984375L;
    const long double ln2_lo = 1.908214929270587816144265680755001344e-10L;
    // 1/3, 1/5, 1/7, 1/9 and 1/11: heads of 32 bits, exact as written
    const struct dj_internal_math_pair_ldbl c3 = d_internal_math_pair_of_ldbl(
        0.33333333325572311878204345703125L,
        7.761021455128987630208333333333333333333e-11L);
    const struct dj_internal_math_pair_ldbl c5 = d_internal_math_pair_of_ldbl(
        0.19999999995343387126922607421875L,
        4.656612873077392578125e-11L);
    const struct dj_internal_math_pair_ldbl c7 = d_internal_math_pair_of_ldbl(
        0.142857142840512096881866455078125L,
        1.663076026099068777901785714285714285714e-11L);
    const struct dj_internal_math_pair_ldbl c9 = d_internal_math_pair_of_ldbl(
        0.11111111109494231641292572021484375L,
        1.616879469818539089626736111111111111111e-11L);
    const struct dj_internal_math_pair_ldbl c11 = d_internal_math_pair_of_ldbl(
        0.0909090908826328814029693603515625L,
        2.645802768793973055752840909090909090909e-11L);
    // f = m - 1, exact; 2 + f as u + u_lo; s = f / (2 + f) as s + s_lo
    const long double f    = _m - 1.0L;
    const long double u    = 2.0L + f;
    const long double u_lo = f - (u - 2.0L);
    const long double s    = f / u;
    const struct dj_internal_math_pair_ldbl su =
        d_internal_math_product_exact_ldbl(s, u);
    const long double s_lo = (((f - su.high) - su.low) - (s * u_lo)) / u;
    const struct dj_internal_math_pair_ldbl two_s =
        d_internal_math_pair_of_ldbl(2.0L * s, 2.0L * s_lo);
    // z = s^2 as a pair: s s exactly, and 2 s s_lo below it
    const struct dj_internal_math_pair_ldbl ss =
        d_internal_math_product_exact_ldbl(s, s);
    const struct dj_internal_math_pair_ldbl z =
        d_internal_math_two_sum_ldbl(ss.high, ss.low + ((2.0L * s) * s_lo));
    struct dj_internal_math_pair_ldbl series = { 0.0L, 0.0L };
    long double                     q      = 0.0L;
    int                             j      = 0;

    // 1/13 + z/15 + z^2/17 + ..., from its 19th term in
    for (j = 24; j >= 6; --j)
    {
        q = (1.0L / (long double)((2 * j) + 1)) + (z.high * q);
    }

    // 1/3 + z (1/5 + z (1/7 + z (1/9 + z (1/11 + z q)))), in pairs
    series = d_internal_math_pair_sum_ldbl(
        c11, d_internal_math_pair_product_ldbl(
                 z, d_internal_math_pair_of_ldbl(q, 0.0L)));
    series = d_internal_math_pair_sum_ldbl(
        c9, d_internal_math_pair_product_ldbl(z, series));
    series = d_internal_math_pair_sum_ldbl(
        c7, d_internal_math_pair_product_ldbl(z, series));
    series = d_internal_math_pair_sum_ldbl(
        c5, d_internal_math_pair_product_ldbl(z, series));
    series = d_internal_math_pair_sum_ldbl(
        c3, d_internal_math_pair_product_ldbl(z, series));

    {
        // log(m) = 2s + 2s z series
        const struct dj_internal_math_pair_ldbl log_m =
            d_internal_math_pair_sum_ldbl(
                two_s,
                d_internal_math_pair_product_ldbl(
                    two_s, d_internal_math_pair_product_ldbl(z, series)));
        // e ln2_hi (at most 15 bits by 32) and log m's head, exactly; then
        // e ln2_lo's head, exactly, by Dekker's product
        const long double e = (long double)_exponent;
        const struct dj_internal_math_pair_ldbl el =
            d_internal_math_product_exact_ldbl(e, ln2_lo);
        const struct dj_internal_math_pair_ldbl head =
            d_internal_math_two_sum_ldbl(e * ln2_hi, log_m.high);
        const struct dj_internal_math_pair_ldbl top =
            d_internal_math_two_sum_ldbl(head.high, el.high);

        return d_internal_math_two_sum_ldbl(
            top.high, top.low + (head.low + (el.low + log_m.low)));
    }
}

// d_internal_math_log_accurate_of_pair_ldbl
//   log((_high + _low) 2^_e), _high normal and positive and _low a pair at
// most its last place, as a pair: the logarithm of _high, and log(1 + t) = t -
// t^2 / 2 of t = _low / _high, so that a value beside 1 keeps the precision of
// what it is from 1.
D_MATH_FN_KERNEL struct dj_internal_math_pair_ldbl
d_internal_math_log_accurate_of_pair_ldbl(
    long double                       _high,
    struct dj_internal_math_pair_ldbl _low,
    int                               _e
)
{
    const struct dj_internal_math_log_arg_ldbl a =
        d_internal_math_log_arg_normal_ldbl(_high);
    const struct dj_internal_math_pair_ldbl t =
        d_internal_math_pair_quotient_ldbl(
            _low, d_internal_math_pair_of_ldbl(_high, 0.0L));

    return d_internal_math_pair_sum_ldbl(
        d_internal_math_log_accurate_of_ldbl(a.exponent + _e, a.m),
        d_internal_math_two_sum_ldbl(
            t.high, t.low - ((t.high * t.high) / 2.0L)));
}

// d_internal_math_log1p_accurate_of_pair_ldbl
//   log(1 + _t), _t a pair, above -1/2 and below 2^(EMAX - 1), as a pair.
D_MATH_FN_KERNEL struct dj_internal_math_pair_ldbl
d_internal_math_log1p_accurate_of_pair_ldbl(
    struct dj_internal_math_pair_ldbl _t
)
{
    const struct dj_internal_math_pair_ldbl s =
        d_internal_math_two_sum_ldbl(1.0L, _t.high);

    return d_internal_math_log_accurate_of_pair_ldbl(
        s.high, d_internal_math_two_sum_ldbl(s.low, _t.low), 0);
}

// 1.6    The exponential of a pair, past long double's precision
//------------------------------------------------------------------------------
// exp(w), w = w_hi + w_lo, as section 1.1 of exponential.h has exp(x), but in
// pairs throughout: r = w - k ln 2 kept as a pair, and exp(r) = 1 + r + r^2
// (1/2 + r (1/6 + r (1/24 + r (1/120 + r g)))), |r| <= ln 2 / 2, in pairs
// to r^5 - the coefficients' heads of 32 bits, exact as written - with g =
// (1/720) (1 + r/7 (1 + r/8 (...))) in long double: r^6 times its error lies
// past 2^-20 of the value, and the whole is good to about 2^-(P + 18).
// 1 + r + r^2 (...) is then three parts, exact; the first two are rounded
// together, and where that lands on a midpoint the third decides - so that
// the pair's high part is the value correctly rounded to long double
// wherever the pair is that close. 2^v, v a pair, is exp(v ln 2) by the
// same reduction, v - k exact.

// d_internal_math_exp_accurate_ldbl
//   exp(_r.high + _r.low), |_r.high| <= ln 2 / 2 (a last place past it does
// no harm), as high + low to about 2^-(P + 18): high the value rounded once.
D_MATH_FN_KERNEL struct dj_internal_math_pair_ldbl
d_internal_math_exp_accurate_ldbl(
    struct dj_internal_math_pair_ldbl _r
)
{
    // 1/6, 1/24 and 1/120: heads of 32 bits, exact as written
    const struct dj_internal_math_pair_ldbl c6 = d_internal_math_pair_of_ldbl(
        0.166666666627861559391021728515625L,
        3.880510727564493815104166666666666666667e-11L);
    const struct dj_internal_math_pair_ldbl c24 = d_internal_math_pair_of_ldbl(
        0.04166666665696538984775543212890625L,
        9.701276818911234537760416666666666666667e-12L);
    const struct dj_internal_math_pair_ldbl c120 = d_internal_math_pair_of_ldbl(
        0.00833333333139307796955108642578125L,
        1.940255363782246907552083333333333333333e-12L);
    // r^2 as a pair: r r exactly, and 2 r r_lo below it
    const struct dj_internal_math_pair_ldbl rr =
        d_internal_math_product_exact_ldbl(_r.high, _r.high);
    const struct dj_internal_math_pair_ldbl r2 =
        d_internal_math_two_sum_ldbl(rr.high,
                                   rr.low + ((2.0L * _r.high) * _r.low));
    struct dj_internal_math_pair_ldbl series = { 0.0L, 0.0L };
    long double                     g      = 1.0L;
    int                             n      = 0;

    // 720 g = 1 + r/7 (1 + r/8 (...)), from its 26th term in
    for (n = 26; n >= 7; --n)
    {
        g = 1.0L + ((_r.high / (long double)n) * g);
    }

    // 1/2 + r (1/6 + r (1/24 + r (1/120 + r g))), in pairs
    series = d_internal_math_pair_sum_ldbl(
        c120, d_internal_math_pair_product_ldbl(
                  _r, d_internal_math_pair_of_ldbl(g / 720.0L, 0.0L)));
    series = d_internal_math_pair_sum_ldbl(
        c24, d_internal_math_pair_product_ldbl(_r, series));
    series = d_internal_math_pair_sum_ldbl(
        c6, d_internal_math_pair_product_ldbl(_r, series));
    series = d_internal_math_pair_sum_ldbl(
        d_internal_math_pair_of_ldbl(0.5L, 0.0L),
        d_internal_math_pair_product_ldbl(_r, series));

    {
        // exp(r) - 1 = r + r^2 series; then 1 + it as three exact parts:
        // one.high + rest.high + rest.low
        const struct dj_internal_math_pair_ldbl tail =
            d_internal_math_pair_sum_ldbl(
                _r, d_internal_math_pair_product_ldbl(r2, series));
        const struct dj_internal_math_pair_ldbl one =
            d_internal_math_two_sum_ldbl(1.0L, tail.high);
        const struct dj_internal_math_pair_ldbl rest =
            d_internal_math_two_sum_ldbl(one.low, tail.low);
        // the first two rounded together, and what that left (fast
        // two-sum: rest.high lies below one.high's last place)
        long double high = one.high + rest.high;
        long double left = rest.high - (high - one.high);
        struct dj_internal_math_pair_ldbl result = { 1.0L, 0.0L };

        // on a midpoint, the rounding went the way rest.low does not:
        // a whole gap the other way, and what is left changes sign
        if ( (left != 0.0L) &&
             (rest.low != 0.0L) &&
             ((left > 0.0L) == (rest.low > 0.0L)) )
        {
            const long double next = high + (left + left);

            if ((next - high) == (left + left))
            {
                high = next;
                left = -left;
            }
        }

        result.high = high;
        result.low  = left + rest.low;

        return result;
    }
}

// d_internal_math_exp_pair_split_of_ldbl
//   exp(_w.high + _w.low) as (y + y_lo) 2^k, for |_w.high| below 2^14: k
// fits an int.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_split_ldbl
d_internal_math_exp_pair_split_of_ldbl(
    struct dj_internal_math_pair_ldbl _w
)
{
    const long double log2e  = 1.442695040888963407359924681001892137L;
    // ln 2 = ln2_hi + ln2_lo, ln2_hi cut to 32 bits: exact as written
    const long double ln2_hi = 0.69314718036912381649017333984375L;
    const long double ln2_lo = 1.908214929270587816144265680755001344e-10L;
    const long double t      = _w.high * log2e;
    const int         k      = (int)((t < 0.0L) ? (t - 0.5L) : (t + 0.5L));
    const long double kk     = (long double)k;
    // r = w - k ln 2: w_hi - k ln2_hi exact (Sterbenz's lemma), k ln2_lo
    // exactly by Dekker's product, and every error kept
    const struct dj_internal_math_pair_ldbl c =
        d_internal_math_product_exact_ldbl(kk, ln2_lo);
    const struct dj_internal_math_pair_ldbl d =
        d_internal_math_two_sum_ldbl(_w.high - (kk * ln2_hi), -c.high);
    const struct dj_internal_math_pair_ldbl y =
        d_internal_math_exp_accurate_ldbl(
            d_internal_math_two_sum_ldbl(d.high,
                                       (d.low - c.low) + _w.low));
    struct dj_internal_math_exp_split_ldbl result = { 1.0L, 0.0L, 0 };

    result.y    = y.high;
    result.y_lo = y.low;
    result.k    = k;

    return result;
}

// d_internal_math_exp2_pair_split_of_ldbl
//   2^(_v.high + _v.low) as (y + y_lo) 2^k, for |_v.high| below 2^15: k
// fits an int.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_split_ldbl
d_internal_math_exp2_pair_split_of_ldbl(
    struct dj_internal_math_pair_ldbl _v
)
{
    // ln 2 = ln2_hi + ln2_lo, ln2_hi cut to 32 bits: exact as written
    const long double ln2_hi = 0.69314718036912381649017333984375L;
    const long double ln2_lo = 1.908214929270587816144265680755001344e-10L;
    const int         k      = (int)((_v.high < 0.0L) ? (_v.high - 0.5L)
                                                      : (_v.high + 0.5L));
    // r = v - k: v_hi - k exact, by Sterbenz's lemma or as v_hi itself
    const struct dj_internal_math_pair_ldbl r =
        d_internal_math_two_sum_ldbl(_v.high - (long double)k, _v.low);
    // r ln 2: r_hi ln2_hi exactly, the rest below it
    const struct dj_internal_math_pair_ldbl p =
        d_internal_math_product_exact_ldbl(r.high, ln2_hi);
    const struct dj_internal_math_pair_ldbl y =
        d_internal_math_exp_accurate_ldbl(
            d_internal_math_two_sum_ldbl(
                p.high,
                p.low + ((r.high * ln2_lo) + (r.low * (ln2_hi + ln2_lo)))));
    struct dj_internal_math_exp_split_ldbl result = { 1.0L, 0.0L, 0 };

    result.y    = y.high;
    result.y_lo = y.low;
    result.k    = k;

    return result;
}

// 1.7    Exact powers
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

// 1.8    The root of a sum of two squares
//------------------------------------------------------------------------------
// hypot(a, b) is settled as the cube root is (section 1.2): by the sign of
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
// quadratic within 1.7% of it, then five steps of Newton's iteration, each
// squaring the relative error - past a quad's precision.
D_CONSTEXPR_CPP14_INLINE long double
d_internal_math_hypot_root_ldbl(
    long double _v
)
{
    long double root = 0.5998L + (_v * (0.437L - (_v * 0.0205L)));
    int         i    = 0;

    for (i = 0; i < 5; ++i)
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
//   the correctly rounded cube root of _m in [1, 8): Newton's, in long
// double (section 1.3), rounded to the family, then the last bit settled -
// up while the root lies past the midpoint above, down while it lies short of
// the one below, the gap below a power of 2 being half the gap above.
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
// of it - and on a midpoint to the even neighbour (section 1.8). +inf on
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
// pow_c is x^y in pure arithmetic, a constant expression from C++14:
// exp(y log x), the logarithm past long double's precision (section 1.5),
// its product with y as a pair, and the pair's exponential (section 1.6)
// rounded once to the family - correctly but where x^y lies within some
// 2^-(P + 16) of a midpoint, P long double's precision. The results that
// can lie on one are computed exactly (section 1.7): a power of 2 to any y,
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
        const long double bottom = (long double)(@EMIN@ - 2) -
                                   (long double)@P@;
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
                    r = d_internal_math_@S@_exp_scale(
                        d_internal_math_exp2_pair_split_of_ldbl(v));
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
            r          = d_internal_math_@S@_exp_scale(split);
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
                        r = d_internal_math_@S@_exp_scale(
                            d_internal_math_exp_pair_split_of_ldbl(w));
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
1.  THE KERNELS (long double)
    -------------------------
    1.  Exact sums of many terms
    2.  The sign of a cube about a midpoint
    3.  The cube root's approximation
    4.  The exponential, in pairs
    5.  The logarithm, past long double's precision
    6.  The exponential of a pair, past long double's precision
    7.  Exact powers
    8.  The root of a sum of two squares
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
        "Newton's iteration in long double, then the family's last bit settled",
        "exactly. The library's cube root need not be - glibc's differs from it",
        "at about half of all doubles - and C++ before C++11 has none, so that",
        "there cbrt's library body is cbrt_c. The float and long double",
        "families' pow_c is exp(y log x) carried some 18 bits past long double,",
        "the exact powers - integer powers, roots' powers, powers of 2 -",
        "computed exactly: correctly rounded wherever it has been measured. The",
        "double family's is correctly rounded in double arithmetic alone, on",
        "log's and exp's phases, each with a proven bound, but for pow's",
        "hardest cases, which no search has found (section 3.3, S638); its",
        "library pow is that one (ruling 12, S640), but where",
        "D_CFG_MATH_LIBRARY is 1 or double is evaluated wider than double,",
        "where it is the C library's. hypot_c is correctly rounded, as",
        "cbrt_c is: the root of the squares' sum in long double, its last bit",
        "settled by an exact sum, with no overflow or underflow on the way;",
        "C++ before C++11 has no hypot either.",
    ]
    text = banner("power.h", lines, "2026.10.10", "2026.12.03")
    text += "\n" + POWER_HEAD
    text += POWER_KERNELS
    for i, (suffix, ctype, prefix, prose) in enumerate(FAMILIES):
        upper = prose.upper()
        body = POWER_TEMPLATE.replace("@SECTION@", str(i + 2)).replace("@UPPER@", upper)
        body = body.replace("@CCBRT@", {"float": "cbrtf", "double": "cbrt", "long double": "cbrtl"}[ctype])
        body = body.replace("@CPOW@", {"float": "powf", "double": "pow", "long double": "powl"}[ctype])
        body = body.replace("@CHYPOT@", {"float": "hypotf", "double": "hypot", "long double": "hypotl"}[ctype])
        family = instantiate(body, suffix, ctype, prefix, prose)
        if ctype == "double":
            # the double power on log's and exp's phases (S638)
            family = pow_d_swap(family)
        text += family
    text += overload_section("5.  ONE NAME FOR EVERY FAMILY (C++)", POWER_OVERLOADS)
    text += POWER_TAIL
    return text
