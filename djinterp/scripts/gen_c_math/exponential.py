"""gen_c_math.exponential - the text of exponential.h (S439).

One module of scripts/gen_c_math_float.py, which runs them all; see it."""

from .common import (FAMILIES, banner, instantiate, overload_section)
from .in_double import (helpers_by_kernel, kernels_in_double)
from .self_test import (exp2_d_swap, exp_d_swap)
from .log_d import (log1p_d_swap, log2_d_swap, log_d_swap)
from .exp_d import (expm1_d_swap)


# -----------------------------------------------------------------------------
# exponential.h
# -----------------------------------------------------------------------------
# The kernels are written once, in long double, and in double by the same text
# for float and double (in_double.py, S833): unlike a whole kernel run in a wider
# type (the note at the top), they are built to be right in the type they compute
# in, so that long double's results are its kernel's, and double's need no wider
# type.

EXPONENTIAL_KERNELS = r"""
//==============================================================================
// 1.  THE KERNELS (long double and double)
//==============================================================================
// Every family's exponentials and logarithms, to bases e, 2 and 10, are
// computed here: long double's in long double, and float's and double's by
// the same text in double, in the sections from 1.8 on, or in long double too
// where the target evaluates double wider (math_common.h, section 4.3; S833).
// To be right in the type they compute in the kernels carry the reduced
// argument, and the last sum, as exact pairs - a value and the rounding error
// below it, by elementary.h's exact sums and products (its section 1.1) - so
// that only the final addition rounds. Nothing depends on that type's format
// beyond <float.h>: the text is the same for double's 53 bits, an x87's 64
// and a quad's 113.


// 1.1    The exponential's core
//------------------------------------------------------------------------------
// exp(x) = 2^k exp(r), k the integer nearest x / ln 2 and r = x - k ln 2, so
// |r| <= ln 2 / 2. ln 2 is held in two parts, the first cut to 32 bits, so
// that k ln2_hi is exact for every k a long double reaches and x - k ln2_hi
// is exact by Sterbenz's lemma; the second difference's error is kept, so r
// is carried as r + rlo. exp(r) - 1 - r = r^2/2 (1 + r/3 (1 + r/4 (...))),
// in the nested form, as many terms as the format's precision asks; then 1 + r
// exactly, and every small part joins it in the one last rounding, what it
// rounds off kept.

// dj_internal_math_exp_split_ldbl
//   struct: exp(x) as (y + y_lo) 2^k, y within an ulp of [1/sqrt(2),
// sqrt(2)] and y_lo below its last place.
struct dj_internal_math_exp_split_ldbl
{
    long double y;     // exp(x - k ln 2), rounded once
    long double y_lo;  // the rest
    int         k;
};

// d_internal_math_expm1_series_ldbl
//   e^_r - 1, |_r| <= ln 2 / 2 (a last place past it does no harm), as high +
// low: r + r^2/2 + r^3/6 + (r^4/24) q, q = 1 + r/5 (1 + r/6 (...)) from the
// last term that counts in. r^2/2 is exact, r^3/6 a pair - r^3/2 exact, its third with
// the division's residual - and the three summed exactly, so that the
// series' rounding is confined to its fourth term on, some r^3/8 of the
// result below its last place, and only the last sum rounds.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_pair_ldbl
d_internal_math_expm1_series_ldbl(
    long double _r
)
{
    const struct dj_internal_math_pair_ldbl z =
        d_internal_math_product_exact_ldbl(_r, _r);
    // r^2/2, exactly
    const long double half_hi = z.high / 2.0L;
    const long double half_lo = z.low / 2.0L;
    // r^3/2, exactly but for half_lo r, below 2^-2P of it; then its third
    const struct dj_internal_math_pair_ldbl cube =
        d_internal_math_product_exact_ldbl(half_hi, _r);
    const long double third_hi = cube.high / 3.0L;
    const struct dj_internal_math_pair_ldbl back =
        d_internal_math_product_exact_ldbl(third_hi, 3.0L);
    const long double third_lo =
        ((((cube.high - back.high) - back.low) + cube.low) +
         (half_lo * _r)) / 3.0L;
    long double q = 1.0L;
    int         n = 0;

    // in 113 bits, 64 and 53
    for (n = (LDBL_MANT_DIG > 64) ? 26 : ((LDBL_MANT_DIG > 53) ? 18 : 16);
         n >= 5; --n)
    {
        q = 1.0L + ((_r / (long double)n) * q);
    }

    {
        // r^4/24 q, as (r^3/6)(r/4) q
        const long double fourth = third_hi * ((_r * q) / 4.0L);
        const struct dj_internal_math_pair_ldbl head =
            d_internal_math_two_sum_ldbl(_r, half_hi);
        const struct dj_internal_math_pair_ldbl next =
            d_internal_math_two_sum_ldbl(head.high, third_hi);
        const long double lesser = ((head.low + next.low) + half_lo) +
                                   (third_lo + fourth);

        return d_internal_math_two_sum_ldbl(next.high, lesser);
    }
}

// d_internal_math_exp_reduced_ldbl
//   exp(_r.high + _r.low), |_r.high| <= ln 2 / 2 (a last place past it does
// no harm), as high + low: high the value rounded once, low the rest. The
// base-2 exponential's core (section 1.3) reduces its argument to the same.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_pair_ldbl
d_internal_math_exp_reduced_ldbl(
    struct dj_internal_math_pair_ldbl _r
)
{
    // e^r - 1 by the series, then e^(r + rlo) = e^r (1 + rlo): 1 + (e^r - 1)
    // exactly, and rlo's term and the series' low part below its last place
    const struct dj_internal_math_pair_ldbl e =
        d_internal_math_expm1_series_ldbl(_r.high);
    const struct dj_internal_math_pair_ldbl one =
        d_internal_math_two_sum_ldbl(1.0L, e.high);
    const long double lesser =
        one.low + (e.low + (_r.low * (1.0L + e.high)));
    struct dj_internal_math_pair_ldbl result = { 1.0L, 0.0L };

    // then 1 + (e^r - 1) with them, and what that rounding left (fast
    // two-sum)
    result.high = one.high + lesser;
    result.low  = lesser - (result.high - one.high);

    return result;
}

// d_internal_math_exp_split_of_ldbl
//   exp(_x) as (y + y_lo) 2^k, for |_x| below 2^15: k fits an int.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_split_ldbl
d_internal_math_exp_split_of_ldbl(
    long double _x
)
{
    const long double log2e  = 1.442695040888963407359924681001892137L;
    // ln 2 = ln2_hi + ln2_lo, ln2_hi cut to 32 bits: exact as written
    const long double ln2_hi = 0.69314718036912381649017333984375L;
    const long double ln2_lo = 1.908214929270587816144265680755001344e-10L;
    const long double t      = _x * log2e;
    const int         k      = (int)((t < 0.0L) ? (t - 0.5L) : (t + 0.5L));
    const long double kk     = (long double)k;
    // r = x - k ln 2: x - k ln2_hi exact, the second difference's error kept
    const struct dj_internal_math_pair_ldbl r =
        d_internal_math_two_sum_ldbl(_x - (kk * ln2_hi), -(kk * ln2_lo));
    const struct dj_internal_math_pair_ldbl y =
        d_internal_math_exp_reduced_ldbl(r);
    struct dj_internal_math_exp_split_ldbl result = { 1.0L, 0.0L, 0 };

    result.y    = y.high;
    result.y_lo = y.low;
    result.k    = k;

    return result;
}

// 1.2    The logarithm's core
//------------------------------------------------------------------------------
// log(m 2^e) = e ln 2 + log(1 + f), f = m - 1 with m in [1/sqrt(2), sqrt(2)],
// and log(1 + f) = 2 atanh(s) = 2s + 2s^3 (1/3 + s^2/5 + s^4/7 + ...), s = f /
// (2 + f), |s| < 0.172, as many terms as the format's asks. s is carried
// as s + slo - 2 + f kept as a pair, the quotient's residual taken by an
// exact product - and e ln2_hi + 2s is taken exactly, so that only the final
// addition rounds, and what it rounds off is kept.

// dj_internal_math_log_arg_ldbl
//   struct: a positive finite value as m 2^exponent, m in [1/sqrt(2),
// sqrt(2)] - what every family's logarithms hand the kernels.
struct dj_internal_math_log_arg_ldbl
{
    long double m;
    int         exponent;
};

// dj_internal_math_log_parts_ldbl
//   struct: log(m) = two_s + two_s_lo + tail, two_s exact and the other two
// below its last place, for the logarithms in every base.
struct dj_internal_math_log_parts_ldbl
{
    long double two_s;     // 2s
    long double two_s_lo;  // 2 s_lo, what s's rounding left
    long double tail;      // 2s^3 (1/3 + s^2/5 + s^4/7 + ...)
};

// d_internal_math_log1p_parts_of_ldbl
//   log(1 + _f), 1 + _f in [1/sqrt(2), sqrt(2)], in its three parts: _f
// itself is exact, so 1 + _f is never formed, and log1p's core (section 1.5)
// takes it as it is given.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_log_parts_ldbl
d_internal_math_log1p_parts_of_ldbl(
    long double _f
)
{
    // 2 + f as u + u_lo (fast two-sum)
    const long double f      = _f;
    const long double u      = 2.0L + f;
    const long double u_lo   = f - (u - 2.0L);
    // s = f / (2 + f) as s + s_lo: the residual f - s (u + u_lo), its first
    // product exact
    const long double s      = f / u;
    const struct dj_internal_math_pair_ldbl su =
        d_internal_math_product_exact_ldbl(s, u);
    const long double s_lo   = (((f - su.high) - su.low) - (s * u_lo)) / u;
    const long double z      = s * s;
    long double       h      = 0.0L;
    int               j      = 0;
    struct dj_internal_math_log_parts_ldbl result = { 0.0L, 0.0L, 0.0L };

    // 1/3 + z/5 + z^2/7 + ..., from the last term that counts in 113 bits, 64
    // and 53
    for (j = (LDBL_MANT_DIG > 64) ? 24 : ((LDBL_MANT_DIG > 53) ? 15 : 13);
         j >= 1; --j)
    {
        h = (1.0L / (long double)((2 * j) + 1)) + (z * h);
    }

    result.two_s    = 2.0L * s;
    result.two_s_lo = 2.0L * s_lo;
    result.tail     = ((2.0L * s) * z) * h;

    return result;
}

// d_internal_math_log_parts_of_ldbl
//   log(_m), _m in [1/sqrt(2), sqrt(2)], in its three parts: log(1 + f) of
// f = m - 1, exact by Sterbenz's lemma.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_log_parts_ldbl
d_internal_math_log_parts_of_ldbl(
    long double _m
)
{
    return d_internal_math_log1p_parts_of_ldbl(_m - 1.0L);
}

// d_internal_math_log_of_ldbl
//   log(_m 2^_exponent), _m in [1/sqrt(2), sqrt(2)], as high + low: high the
// value rounded once, low the rest.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_pair_ldbl
d_internal_math_log_of_ldbl(
    int         _exponent,
    long double _m
)
{
    const long double ln2_hi = 0.69314718036912381649017333984375L;
    const long double ln2_lo = 1.908214929270587816144265680755001344e-10L;
    const long double e      = (long double)_exponent;
    const struct dj_internal_math_log_parts_ldbl l =
        d_internal_math_log_parts_of_ldbl(_m);
    // e ln2_hi is exact (at most 15 bits by 32), and so is its sum with 2s,
    // as a pair
    const struct dj_internal_math_pair_ldbl head =
        d_internal_math_two_sum_ldbl(e * ln2_hi, l.two_s);
    const long double lesser = head.low +
                               (l.two_s_lo + (l.tail + (e * ln2_lo)));

    // the head with the small parts, and what that rounding left
    return d_internal_math_two_sum_ldbl(head.high, lesser);
}

// 1.3    The base-2 exponential's core
//------------------------------------------------------------------------------
// 2^x = 2^k exp(r ln 2), k the integer nearest x and r = x - k, exact, so
// that |r ln 2| <= ln 2 / 2, the exponential's own reach: r ln 2 as a pair -
// ln 2 in the exponential's two parts, r ln2_hi by Dekker's exact product -
// and the exponential's series (section 1.1) on it. For an integer x, r is 0
// and 2^x is 2^k exactly.

// d_internal_math_exp2_split_of_ldbl
//   2^_x as (y + y_lo) 2^k, for |_x| below 2^15: k fits an int.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_split_ldbl
d_internal_math_exp2_split_of_ldbl(
    long double _x
)
{
    // ln 2 = ln2_hi + ln2_lo, ln2_hi cut to 32 bits: exact as written
    const long double ln2_hi = 0.69314718036912381649017333984375L;
    const long double ln2_lo = 1.908214929270587816144265680755001344e-10L;
    const int         k      = d_internal_math_nearest_int_ldbl(_x);
    // r = x - k, exact: by Sterbenz's lemma, or x itself where k is 0
    const long double r      = _x - (long double)k;
    // r ln 2 = r ln2_hi + r ln2_lo, the first product exact
    const struct dj_internal_math_pair_ldbl p =
        d_internal_math_product_exact_ldbl(r, ln2_hi);
    const struct dj_internal_math_pair_ldbl u =
        d_internal_math_two_sum_ldbl(p.high, p.low + (r * ln2_lo));
    const struct dj_internal_math_pair_ldbl y =
        d_internal_math_exp_reduced_ldbl(u);
    struct dj_internal_math_exp_split_ldbl result = { 1.0L, 0.0L, 0 };

    result.y    = y.high;
    result.y_lo = y.low;
    result.k    = k;

    return result;
}

// 1.4    The base-2 and base-10 logarithms' cores
//------------------------------------------------------------------------------
// log2(m 2^e) = e + log(m) log2(e), and log10(m 2^e) = e log10(2) + log(m)
// log10(e), log(m) in the logarithm's parts (section 1.2). Each constant is
// held as ln 2 is, a head cut to 32 bits, exact as written, and the rest: e
// log10(2)'s head is exact, 2s times a head is exact by Dekker's product, the
// smaller parts are taken against the whole constant, and the sum of the
// heads is exact, so that only the final addition rounds and what it rounds
// off is kept. A power of 2 has its exponent as its log2 exactly, and a power
// of 10 its exponent as its log10: the pair's error lies far below the half
// place that would move it.

// d_internal_math_log2_of_ldbl
//   log2(_m 2^_exponent), _m in [1/sqrt(2), sqrt(2)], as high + low.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_pair_ldbl
d_internal_math_log2_of_ldbl(
    int         _exponent,
    long double _m
)
{
    // log2(e) = c_hi + c_lo, c_hi cut to 32 bits: exact as written
    const long double c_hi = 1.4426950407214462757110595703125L;
    const long double c_lo = 1.67517131648865110689392137426645954153e-10L;
    const long double c    = c_hi + c_lo;
    const struct dj_internal_math_log_parts_ldbl l =
        d_internal_math_log_parts_of_ldbl(_m);
    // 2s c_hi, exactly; the rest of log(m) log2(e) below it
    const struct dj_internal_math_pair_ldbl p =
        d_internal_math_product_exact_ldbl(l.two_s, c_hi);
    const long double lesser = p.low +
                               ((l.two_s * c_lo) +
                                ((l.two_s_lo + l.tail) * c));
    // e + 2s c_hi, exactly
    const struct dj_internal_math_pair_ldbl head =
        d_internal_math_two_sum_ldbl((long double)_exponent, p.high);

    return d_internal_math_two_sum_ldbl(head.high, head.low + lesser);
}

// d_internal_math_log10_of_ldbl
//   log10(_m 2^_exponent), _m in [1/sqrt(2), sqrt(2)], as high + low.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_pair_ldbl
d_internal_math_log10_of_ldbl(
    int         _exponent,
    long double _m
)
{
    // log10(2) = a_hi + a_lo and log10(e) = b_hi + b_lo, the heads cut to
    // 32 bits: exact as written
    const long double a_hi = 0.3010299955494701862335205078125L;
    const long double a_lo = 1.145110089802183869119930267681898814621e-10L;
    const long double b_hi = 0.434294481878168880939483642578125L;
    const long double b_lo = 2.508294671164527633848008229439700580367e-11L;
    const long double b    = b_hi + b_lo;
    const long double e    = (long double)_exponent;
    const struct dj_internal_math_log_parts_ldbl l =
        d_internal_math_log_parts_of_ldbl(_m);
    // 2s b_hi, exactly; the rest of log(m) log10(e) below it
    const struct dj_internal_math_pair_ldbl p =
        d_internal_math_product_exact_ldbl(l.two_s, b_hi);
    const long double lesser = p.low +
                               ((l.two_s * b_lo) +
                                ((l.two_s_lo + l.tail) * b));
    // e a_hi (at most 15 bits by 32) + 2s b_hi, exactly
    const struct dj_internal_math_pair_ldbl head =
        d_internal_math_two_sum_ldbl(e * a_hi, p.high);

    return d_internal_math_two_sum_ldbl(head.high,
                                      head.low + (lesser + (e * a_lo)));
}

// 1.5    The logarithm of 1 + x and the exponential less 1
//------------------------------------------------------------------------------
// log(1 + x) for x > -1: where 1 + x lies in [1/sqrt(2), sqrt(2)], the
// logarithm's core on f = x itself, exact, so that 1 + x is never rounded;
// past it, 1 + x = u + u_lo exactly, by two-sum, and log(u) + u_lo / u, u =
// m 2^e as the logarithm's core takes it - the second term's own second
// order, (u_lo / u)^2 / 2, lies below 2^-2P of the first. e^x - 1: within
// ln 2 / 2 of 0, the exponential's series on r = x without its leading 1, x
// + x^2/2 (1 + x/3 (1 + x/4 (...))), x^2 by Dekker's exact product, so that
// no 1 + x is formed either; past it, (y + y_lo) 2^k - 1 from the
// exponential's split, 2^k y - 1 exact by two-sum while k lies within P + 3
// of 0. Further out the family needs neither: past (P + 2) ln 2 the 1 lies
// below half the result's last place, and below -(P + 3) ln 2 e^x lies
// below half of 1's.

// d_internal_math_log_arg_normal_ldbl
//   a positive normal long double as m 2^exponent, m in [1/sqrt(2),
// sqrt(2)], as the logarithm's core takes it: the long double family's
// argument (its section 4.1) for a value that needs no lift from the
// subnormals, which the kernels below, ahead of that family, reach.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_log_arg_ldbl
d_internal_math_log_arg_normal_ldbl(
    long double _v
)
{
    const struct dj_internal_math_binade_ldbl b =
        d_internal_math_binade_of_ldbl(_v);
    // past sqrt(2), m / 2 and E + 1
    const long double m    = _v / b.power;
    const bool        high = (m > 1.41421356237309504880L);
    struct dj_internal_math_log_arg_ldbl result = { 1.0L, 0 };

    result.m        = high ? (m / 2.0L) : m;
    result.exponent = b.exponent + (high ? 1 : 0);

    return result;
}

// d_internal_math_log1p_of_ldbl
//   log(1 + _x), _x > -1 finite, as high + low: high the value rounded once,
// low the rest. _x from 2^-P in magnitude, below which the family's value is
// _x's own.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_pair_ldbl
d_internal_math_log1p_of_ldbl(
    long double _x
)
{
    // 1 + x within [1/sqrt(2), sqrt(2)]: the logarithm's core on x, exact
    if ( (_x >= -0.29289321881345247559915563789515096L) &&
         (_x <= 0.41421356237309504880168872420969808L) )
    {
        const struct dj_internal_math_log_parts_ldbl l =
            d_internal_math_log1p_parts_of_ldbl(_x);

        return d_internal_math_two_sum_ldbl(l.two_s, l.two_s_lo + l.tail);
    }

    {
        // 1 + x = u + u_lo, exactly; log(u) + u_lo / u
        const struct dj_internal_math_pair_ldbl u =
            d_internal_math_two_sum_ldbl(1.0L, _x);
        const struct dj_internal_math_log_arg_ldbl arg =
            d_internal_math_log_arg_normal_ldbl(u.high);
        const struct dj_internal_math_pair_ldbl l =
            d_internal_math_log_of_ldbl(arg.exponent, arg.m);

        return d_internal_math_two_sum_ldbl(l.high, l.low + (u.low / u.high));
    }
}

// d_internal_math_expm1_of_ldbl
//   e^_x - 1, as high + low, for _x from 2^-P in magnitude, below which the
// family's value is _x's own, to (P + 2) ln 2, past which it is e^x's, and
// from -(P + 3) ln 2, below which it is -1. Within ln 2 / 2 the series;
// past it x = k ln 2 + r, |r| <= ln 2 / 2 as a pair, and e^x - 1 = (2^k - 1)
// + 2^k E, E = e^r - 1 by the series, r's low part taken by its derivative:
// 2^k E exact, and 2^k - 1 exact where k is within P of 0, so that the two
// are summed exactly and nothing magnifies E's error, which e^r's would
// carry near e^x = 1 (where 2^k e^r - 1 loses e^r's leading bits).
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_pair_ldbl
d_internal_math_expm1_of_ldbl(
    long double _x
)
{
    // within ln 2 / 2: the series
    if ( (_x >= -0.34657359027997265470861606072908828L) &&
         (_x <= 0.34657359027997265470861606072908828L) )
    {
        return d_internal_math_expm1_series_ldbl(_x);
    }

    {
        const long double log2e  = 1.442695040888963407359924681001892137L;
        // ln 2 = ln2_hi + ln2_lo, ln2_hi cut to 32 bits: exact as written
        const long double ln2_hi = 0.69314718036912381649017333984375L;
        const long double ln2_lo = 1.908214929270587816144265680755001344e-10L;
        const long double t      = _x * log2e;
        const int         k      = (int)((t < 0.0L) ? (t - 0.5L) : (t + 0.5L));
        const long double kk     = (long double)k;
        // r = x - k ln 2: x - k ln2_hi exact, the second difference's error
        // kept
        const struct dj_internal_math_pair_ldbl r =
            d_internal_math_two_sum_ldbl(_x - (kk * ln2_hi), -(kk * ln2_lo));
        // E = e^r - 1: the series at r's high part, and r's low part times
        // e^r
        const struct dj_internal_math_pair_ldbl e =
            d_internal_math_expm1_series_ldbl(r.high);
        const struct dj_internal_math_pair_ldbl big_e =
            d_internal_math_two_sum_ldbl(
                e.high,
                e.low + (r.low * (1.0L + e.high)));
        const long double scale = d_internal_math_pow2_ldbl(k);
        const long double bh    = big_e.high * scale;
        const long double bl    = big_e.low * scale;

        // 2^k - 1 exact: summed with 2^k E exactly
        if ( (k <= LDBL_MANT_DIG) &&
             (k >= -LDBL_MANT_DIG) )
        {
            const struct dj_internal_math_pair_ldbl s =
                d_internal_math_two_sum_ldbl(scale - 1.0L, bh);

            return d_internal_math_two_sum_ldbl(s.high, s.low + bl);
        }

        // 2^k far past 1: the 1 among 2^k E's low part
        if (k > 0)
        {
            const struct dj_internal_math_pair_ldbl s =
                d_internal_math_two_sum_ldbl(scale, bh);

            return d_internal_math_two_sum_ldbl(s.high, s.low + (bl - 1.0L));
        }

        // 2^k far below 1: -1 and the rest
        {
            const struct dj_internal_math_pair_ldbl s =
                d_internal_math_two_sum_ldbl(-1.0L, scale + bh);

            return d_internal_math_two_sum_ldbl(s.high, s.low + bl);
        }
    }
}

// 1.6    The exponential, in pairs
//------------------------------------------------------------------------------
// e^x - 1 near 0 and e^x, each good to some 2^-(P + 28) of itself: past the
// precision exponential.h's kernels carry, whose terms round in long double,
// and the next section but one's, whose series is in pairs to r^5 alone. What
// is made of them - the hyperbolic functions, the complex ones - then rounds
// to the same float or double whatever long double's precision P is, by the last
// phase where the value lies that near a midpoint (S816), and where two of them
// are subtracted, as a complex e^z - 1 subtracts them, the difference keeps that
// precision (S811).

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
    for (n = (LDBL_MANT_DIG > 64) ? 28 : ((LDBL_MANT_DIG > 53) ? 21 : 19);
         n >= 10; --n)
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

// d_internal_math_exp_near_ldbl
//   e^_r as (y + y_lo) 2^_k, |_r.high| <= ln 2 / 2 (a last place past it does no
// harm) and _r.low at most its last place: 1 + e (1 + l) + l, e = e^_r.high - 1
// by the series above and l the low part, whose square lies past the pair; y_lo
// keeps the sign of what the sum with 1 loses.
D_MATH_FN_KERNEL struct dj_internal_math_exp_split_ldbl
d_internal_math_exp_near_ldbl(
    struct dj_internal_math_pair_ldbl _r,
    int                               _k
)
{
    const struct dj_internal_math_pair_ldbl e =
        d_internal_math_expm1_pair_ldbl(_r.high);
    const struct dj_internal_math_pair_ldbl y =
        d_internal_math_pair_sum_settled_ldbl(
            d_internal_math_pair_of_ldbl(1.0L, 0.0L),
            d_internal_math_pair_sum_ldbl(
                e, d_internal_math_pair_of_ldbl(_r.low * (1.0L + e.high),
                                                0.0L)));
    struct dj_internal_math_exp_split_ldbl result = { 1.0L, 0.0L, 0 };

    result.y    = y.high;
    result.y_lo = y.low;
    result.k    = _k;

    return result;
}

// d_internal_math_exp_pair_split_of_ldbl
//   e^_w as (y + y_lo) 2^k, for |_w.high| below 2^15: k the integer nearest w /
// ln 2, r = w - k ln 2 with ln 2 in three parts - two heads of 32 bits and the
// rest, so that k times either head is exact and r a pair to 2^-(2P - 15) of 1.
D_MATH_FN_KERNEL struct dj_internal_math_exp_split_ldbl
d_internal_math_exp_pair_split_of_ldbl(
    struct dj_internal_math_pair_ldbl _w
)
{
    const long double log2e = 1.442695040888963407359924681001892137L;
    // ln 2 = l1 + l2 + l3, l1 and l2 of 32 bits each: exact as written
    const long double l1 = 0.69314718036912381649017333984375L;
    const long double l2 =
        0.0000000001908214928843070257169500791860627941787242889404296875L;
    const long double l3 = 4.275175589747648888943734018153096518025e-20L;
    const long double t  = _w.high * log2e;
    const int         k  = (int)((t < 0.0L) ? (t - 0.5L) : (t + 0.5L));
    const long double kk = (long double)k;
    // w - k l1 exact (Sterbenz's lemma), k l2 exact, k l3 by Dekker's
    // product, every error kept
    const struct dj_internal_math_pair_ldbl a =
        d_internal_math_two_sum_ldbl(_w.high - (kk * l1), -(kk * l2));
    const struct dj_internal_math_pair_ldbl b =
        d_internal_math_product_exact_ldbl(kk, l3);
    const struct dj_internal_math_pair_ldbl r =
        d_internal_math_pair_sum_ldbl(
            a, d_internal_math_pair_of_ldbl(-b.high, -b.low));

    return d_internal_math_exp_near_ldbl(
        (_w.low == 0.0L)
            ? r
            : d_internal_math_pair_sum_ldbl(
                  r, d_internal_math_pair_of_ldbl(_w.low, 0.0L)), k);
}

// d_internal_math_exp_split_accurate_of_ldbl
//   e^_x as (y + y_lo) 2^k, for |_x| below 2^15.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_split_ldbl
d_internal_math_exp_split_accurate_of_ldbl(
    long double _x
)
{
    return d_internal_math_exp_pair_split_of_ldbl(
        d_internal_math_pair_of_ldbl(_x, 0.0L));
}

// d_internal_math_exp2_pair_split_of_ldbl
//   2^_v as (y + y_lo) 2^k, for |_v.high| below 2^15: k the integer nearest v,
// and e^((v - k) ln 2), v - k exact.
D_MATH_FN_KERNEL struct dj_internal_math_exp_split_ldbl
d_internal_math_exp2_pair_split_of_ldbl(
    struct dj_internal_math_pair_ldbl _v
)
{
    // ln 2 in two parts, the first cut to 32 bits: exact as written
    const struct dj_internal_math_pair_ldbl ln2 = d_internal_math_pair_of_ldbl(
        0.69314718036912381649017333984375L,
        1.908214929270587816144265680755001344e-10L);
    const int k = d_internal_math_nearest_int_ldbl(_v.high);

    return d_internal_math_exp_near_ldbl(
        d_internal_math_pair_product_ldbl(
            d_internal_math_two_sum_ldbl(_v.high - (long double)k, _v.low),
            ln2), k);
}

// d_internal_math_expm1_accurate_of_ldbl
//   e^_x - 1 as a pair, _x from -(P + 4) ln 2 to (P + 4) ln 2: the series alone
// near 0, where the 1 would cancel, and e^_x less 1 further out.
D_MATH_FN_KERNEL struct dj_internal_math_pair_ldbl
d_internal_math_expm1_accurate_of_ldbl(
    long double _x
)
{
    if ( (_x < 0.3465L) &&
         (_x > -0.3465L) )
    {
        return d_internal_math_expm1_pair_ldbl(_x);
    }

    {
        const struct dj_internal_math_exp_split_ldbl e =
            d_internal_math_exp_split_accurate_of_ldbl(_x);
        const long double s = d_internal_math_pow2_ldbl(e.k);

        return d_internal_math_pair_sum_ldbl(
            d_internal_math_pair_of_ldbl(e.y * s, e.y_lo * s),
            d_internal_math_pair_of_ldbl(-1.0L, 0.0L));
    }
}

// 1.7    The logarithm, in pairs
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

    // 1/13 + z/15 + z^2/17 + ..., from the last term that counts in 113 bits,
    // 64 and 53
    for (j = (LDBL_MANT_DIG > 64) ? 24 : ((LDBL_MANT_DIG > 53) ? 19 : 17);
         j >= 6; --j)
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

// d_internal_math_log_in_ldbl
//   _l / ln 2, or _l / ln 10 where _ten, _l a logarithm as a pair: times 1/ln b,
// a head of 32 bits, exact as written, and the rest.
D_MATH_FN_KERNEL struct dj_internal_math_pair_ldbl
d_internal_math_log_in_ldbl(
    struct dj_internal_math_pair_ldbl _l,
    bool                              _ten
)
{
    return d_internal_math_pair_product_ldbl(
        _l, _ten ? d_internal_math_pair_of_ldbl(
                       0.434294481878168880939483642578125L,
                       2.508294671164527633848008229439700580367e-11L)
                 : d_internal_math_pair_of_ldbl(
                       1.4426950407214462757110595703125L,
                       1.67517131648865110689392137426645954153e-10L));
}
"""

EXPONENTIAL_TEMPLATE = r"""
//==============================================================================
// @SECTION@.  THE @UPPER@ FAMILY (_@S@)
//==============================================================================


// @SECTION@.1    Internal helpers
//------------------------------------------------------------------------------

// d_internal_math_@S@_infinity
//   +inf: HUGE_VAL, which C89 and C++98 both define and which is +inf wherever
// the type has one - a constant, so that no overflow is evaluated to make it
// (GCC refuses one in a constant expression).
D_CONSTEXPR_CPP14_INLINE @T@
d_internal_math_@S@_infinity(void)
{
    return (@T@)HUGE_VAL;
}

// d_internal_math_@S@_exp_scale
//   a kernel's (y + y_lo) 2^k (section 1.1 or 1.3), y within an ulp of
// [1/sqrt(2), sqrt(2)], scaled by 2^k and rounded once to the family: +inf
// past the largest finite value, +0 below half the least subnormal.
D_CONSTEXPR_CPP14_INLINE @T@
d_internal_math_@S@_exp_scale(
    struct dj_internal_math_exp_split_ldbl _split
)
{
    const int k = _split.k;

    // y 2^k with y above 0.7: past the largest finite value from k =
    // EMAX + 1
    if (k > @EMAX@)
    {
        return d_internal_math_@S@_infinity();
    }

    // at k = EMAX, finite only if y rounds below 1, and then exactly
    // (2y) 2^(EMAX - 1)
    if (k == @EMAX@)
    {
        const @T@ top =
            d_internal_math_@S@_round_pair(_split.y, _split.y_lo);

        if (top >= (@T@)1)
        {
            return d_internal_math_@S@_infinity();
        }

        return (top + top) * d_internal_math_@S@_pow2(@EMAX@ - 1);
    }

    // y below 1.42: under half the least subnormal from k = EMIN - P - 2
    if (k < (@EMIN@ - @P@ - 1))
    {
        return (@T@)0;
    }

    {
        // 2^k in two halves, the first product exact; the second is exact
        // too where long double's range is wider than the family's, and the
        // pair is then rounded once, into the subnormals included -
        // otherwise the second is that rounding, of y alone
        const long double a    = d_internal_math_pow2_ldbl(k / 2);
        const long double b    = d_internal_math_pow2_ldbl(k - (k / 2));
        const long double half = _split.y * a;
        const long double lo   = (_split.y_lo * a) * b;
        long double       hi   = half * b;

        // in long double's subnormals, or up to the least normal value beside
        // them, y rounded from a midpoint between two of them: y_lo's sign
        // decides, as round_pair's does
        if ( (hi <= LDBL_MIN) &&
             (_split.y_lo != 0.0L) )
        {
            // what the rounding moved, exactly, at half's scale
            const long double rest = half - (hi / b);

            if ( (rest != 0.0L) &&
                 ((rest > 0.0L) == (_split.y_lo > 0.0L)) )
            {
                const long double next = hi + ((rest + rest) * b);

                // a whole gap, exactly, only from a midpoint
                if (((next - hi) / b) == (rest + rest))
                {
                    hi = next;
                }
            }
        }

        return d_internal_math_@S@_round_pair(hi, lo);
    }
}

// d_internal_math_@S@_exp_suffices
//   whether _split, off by less than 2^-(P + 1) _spare of itself, may be scaled
// and rounded as it is (d_internal_math_@S@_suffices, precision/
// big_functions.h): below the family's normal range, where the sums as far off
// on either side round alike.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_math_@S@_exp_suffices(
    struct dj_internal_math_exp_split_ldbl _split,
    long double                            _spare
)
{
    const long double margin = _split.y * ((LDBL_EPSILON * 0.5L) * _spare);
    struct dj_internal_math_exp_split_ldbl under = _split;
    struct dj_internal_math_exp_split_ldbl over  = _split;

    // in the normal range, and where the knob leaves nothing to ask
    if ( (_split.k >= @EMIN@) ||
         (D_CFG_MATH_LAST_PHASE != D_CFG_MATH_LAST_PHASE_NEEDED) )
    {
        return d_internal_math_@S@_suffices(
            d_internal_math_pair_of_ldbl(_split.y, _split.y_lo), _spare);
    }

    under.y_lo = _split.y_lo - margin;
    over.y_lo  = _split.y_lo + margin;

    return (d_internal_math_@S@_exp_scale(under) ==
            d_internal_math_@S@_exp_scale(over));
}

// d_internal_math_@S@_exp_settled
//   _split, the function _which of _x, or of _x and _y, good to 2^-(P + 17) of
// itself, scaled and rounded once: as exp_scale does where that suffices, and
// otherwise worked out again in 256 bits (precision/big_functions.h, S816).
D_MATH_FN_KERNEL @T@
d_internal_math_@S@_exp_settled(
    struct dj_internal_math_exp_split_ldbl _split,
    enum dj_internal_math_big_function     _which,
    long double                            _x,
    long double                            _y
)
{
    if (d_internal_math_@S@_exp_suffices(_split, d_internal_math_spare_ldbl()))
    {
        return d_internal_math_@S@_exp_scale(_split);
    }

    return d_internal_math_@S@_big_rounded(
        d_internal_math_big_value_ldbl(_which, _x, _y));
}

// d_internal_math_@S@_log_arg_of
//   a positive, finite, nonzero _x as m 2^e with m in [1/sqrt(2), sqrt(2)],
// exactly: a subnormal first scaled into the normal range, then the binade
// found by its search (float_order.h).
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_log_arg_ldbl
d_internal_math_@S@_log_arg_of(
    @T@ _x
)
{
    // a subnormal is first scaled into the normal range
    const int lift = (_x < @MIN@) ? @P@ : 0;
    // then value = m 2^E with m in [1, 2), exactly
    const @T@ value =
        (lift > 0) ? (_x * d_internal_math_@S@_pow2(lift)) : _x;
    const struct dj_internal_math_@S@_binade b =
        d_internal_math_@S@_binade_of(value);
    // past sqrt(2), m / 2 and E + 1
    const long double m    = (long double)(value / b.power);
    const bool        high = (m > 1.41421356237309504880L);
    struct dj_internal_math_log_arg_ldbl result = { 1.0L, 0 };

    result.m        = high ? (m / 2.0L) : m;
    result.exponent = (b.exponent - lift) + (high ? 1 : 0);

    return result;
}

// @SECTION@.2    Exponential
//------------------------------------------------------------------------------
// exp_c is the exponential in pure arithmetic, a constant expression from
// C++14: the kernel's (y + y_lo) 2^k (section 1.1), scaled by 2^k and rounded
// once to the family. A result past the largest finite value is +inf, one
// below half the least subnormal +0; NaN gives NaN. exp is the C library's.

D_CONSTEXPR_CPP14_INLINE @T@
d_math_@S@_exp_c(
    @T@ _x
)
{
    const long double x = (long double)_x;

    // NaN is its own exponential
    if (_x != _x)
    {
        return _x;
    }

    // well past the largest finite result, +inf among them, and well below
    // half the least subnormal, -inf among them: the bounds keep k an int
    if (x > ((long double)(@EMAX@ + 1) * 0.6932L))
    {
        return d_internal_math_@S@_infinity();
    }

    if (x < ((long double)(@EMIN@ - @P@ - 2) * 0.6932L))
    {
        return (@T@)0;
    }

    {
        // the quick kernel's, to 2^-(P + 8), or the accurate one's
        const struct dj_internal_math_exp_split_ldbl quick =
            d_internal_math_exp_split_of_ldbl(x);

        if (d_internal_math_@S@_exp_suffices(quick, 0.015625L))
        {
            return d_internal_math_@S@_exp_scale(quick);
        }

        return d_internal_math_@S@_exp_settled(
            d_internal_math_exp_split_accurate_of_ldbl(x),
            D_INTERNAL_MATH_BIG_EXP, x, 0.0L);
    }
}

D_INLINE @T@
d_math_@S@_exp(
    @T@ _x
)
{
#ifdef __cplusplus
    return std::exp(_x);
#else
    return @CEXP@(_x);
#endif
}

// @SECTION@.3    Natural logarithm
//------------------------------------------------------------------------------
// log_c is the natural logarithm in pure arithmetic, a constant expression
// from C++14: x = m 2^e with m in [1/sqrt(2), sqrt(2)], found exactly by the
// binade's search (float_order.h), and the kernel's log(m 2^e) (section 1.2)
// rounded once to the family. log(1) is +0, log(+-0) is -inf, +inf stays
// +inf, and a negative value or NaN gives NaN. log is the C library's.

D_CONSTEXPR_CPP14_INLINE @T@
d_math_@S@_log_c(
    @T@ _x
)
{
    // NaN and +inf are their own logarithms
    if ( (_x != _x) ||
         (_x > @MAX@) )
    {
        return _x;
    }

    // zero, of either sign, has -inf
    if (_x == (@T@)0)
    {
        return -d_internal_math_@S@_infinity();
    }

    // a negative value has none
    if (_x < (@T@)0)
    {
        return d_internal_math_@S@_nan();
    }

    {
        const struct dj_internal_math_log_arg_ldbl arg =
            d_internal_math_@S@_log_arg_of(_x);
        // the quick kernel's, to 2^-(P + 3), or the accurate one's
        const struct dj_internal_math_pair_ldbl quick =
            d_internal_math_log_of_ldbl(arg.exponent, arg.m);

        if (d_internal_math_@S@_suffices(quick, 0.25L))
        {
            return d_internal_math_@S@_round_pair(quick.high, quick.low);
        }

        return d_internal_math_@S@_settled(
            d_internal_math_log_accurate_of_ldbl(arg.exponent, arg.m),
            D_INTERNAL_MATH_BIG_LOG, (long double)_x, 0.0L);
    }
}

D_INLINE @T@
d_math_@S@_log(
    @T@ _x
)
{
#ifdef __cplusplus
    return std::log(_x);
#else
    return @CLOG@(_x);
#endif
}

// @SECTION@.4    Base-2 exponential
//------------------------------------------------------------------------------
// exp2_c is 2^x in pure arithmetic, a constant expression from C++14: the
// kernel's (y + y_lo) 2^k (section 1.3), scaled and rounded once to the
// family as exp_c's is. 2^x for an integer x is exact; a result past the
// largest finite value is +inf, one at or below half the least subnormal +0
// (at half, the tie goes to the even 0); NaN gives NaN. exp2 is the C
// library's, from C++11 in C++; C++ before it has none, and there exp2 is
// exp2_c.

D_CONSTEXPR_CPP14_INLINE @T@
d_math_@S@_exp2_c(
    @T@ _x
)
{
    const long double x = (long double)_x;

    // NaN gives NaN
    if (_x != _x)
    {
        return _x;
    }

    // past the largest finite result, +inf among them, and below half the
    // least subnormal, -inf among them: the bounds keep k an int
    if (x > (long double)(@EMAX@ + 1))
    {
        return d_internal_math_@S@_infinity();
    }

    if (x < (long double)(@EMIN@ - @P@ - 2))
    {
        return (@T@)0;
    }

    {
        // the quick kernel's, to 2^-(P + 8), or the accurate one's
        const struct dj_internal_math_exp_split_ldbl quick =
            d_internal_math_exp2_split_of_ldbl(x);

        if (d_internal_math_@S@_exp_suffices(quick, 0.015625L))
        {
            return d_internal_math_@S@_exp_scale(quick);
        }

        return d_internal_math_@S@_exp_settled(
            d_internal_math_exp2_pair_split_of_ldbl(
                d_internal_math_pair_of_ldbl(x, 0.0L)),
            D_INTERNAL_MATH_BIG_EXP2, x, 0.0L);
    }
}

D_INLINE @T@
d_math_@S@_exp2(
    @T@ _x
)
{
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    return std::exp2(_x);
#elif defined(__cplusplus)
    // C++ before C++11 has no exp2: the pure-arithmetic form serves
    return d_math_@S@_exp2_c(_x);
#else
    return @CEXP2@(_x);
#endif
}

// @SECTION@.5    Base-2 and base-10 logarithms
//------------------------------------------------------------------------------
// log2_c and log10_c are the logarithms to bases 2 and 10 in pure
// arithmetic, constant expressions from C++14: x = m 2^e as log_c finds it,
// and the kernel's log2 or log10 of m 2^e (section 1.4) rounded once to the
// family. A power of 2 has its exponent as its log2_c, and a power of 10 its
// own as its log10_c, exactly; both are +0 at 1 and -inf at +-0, +inf stays
// +inf, and a negative value or NaN gives NaN. log2 and log10 are the C
// library's; C++ before C++11 has no log2, and there log2 is log2_c.

D_CONSTEXPR_CPP14_INLINE @T@
d_math_@S@_log2_c(
    @T@ _x
)
{
    // NaN and +inf are their own logarithms
    if ( (_x != _x) ||
         (_x > @MAX@) )
    {
        return _x;
    }

    // zero, of either sign, has -inf
    if (_x == (@T@)0)
    {
        return -d_internal_math_@S@_infinity();
    }

    // a negative value has none
    if (_x < (@T@)0)
    {
        return d_internal_math_@S@_nan();
    }

    {
        const struct dj_internal_math_log_arg_ldbl arg =
            d_internal_math_@S@_log_arg_of(_x);
        // the quick kernel's, to 2^-(P + 3), or the accurate one's
        const struct dj_internal_math_pair_ldbl quick =
            d_internal_math_log2_of_ldbl(arg.exponent, arg.m);

        if (d_internal_math_@S@_suffices(quick, 0.25L))
        {
            return d_internal_math_@S@_round_pair(quick.high, quick.low);
        }

        return d_internal_math_@S@_settled(
            d_internal_math_log_in_ldbl(
                d_internal_math_log_accurate_of_ldbl(arg.exponent, arg.m),
                false),
            D_INTERNAL_MATH_BIG_LOG2, (long double)_x, 0.0L);
    }
}

D_INLINE @T@
d_math_@S@_log2(
    @T@ _x
)
{
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    return std::log2(_x);
#elif defined(__cplusplus)
    // C++ before C++11 has no log2: the pure-arithmetic form serves
    return d_math_@S@_log2_c(_x);
#else
    return @CLOG2@(_x);
#endif
}

D_CONSTEXPR_CPP14_INLINE @T@
d_math_@S@_log10_c(
    @T@ _x
)
{
    // NaN and +inf are their own logarithms
    if ( (_x != _x) ||
         (_x > @MAX@) )
    {
        return _x;
    }

    // zero, of either sign, has -inf
    if (_x == (@T@)0)
    {
        return -d_internal_math_@S@_infinity();
    }

    // a negative value has none
    if (_x < (@T@)0)
    {
        return d_internal_math_@S@_nan();
    }

    {
        const struct dj_internal_math_log_arg_ldbl arg =
            d_internal_math_@S@_log_arg_of(_x);
        // the quick kernel's, to 2^-(P + 3), or the accurate one's
        const struct dj_internal_math_pair_ldbl quick =
            d_internal_math_log10_of_ldbl(arg.exponent, arg.m);

        if (d_internal_math_@S@_suffices(quick, 0.25L))
        {
            return d_internal_math_@S@_round_pair(quick.high, quick.low);
        }

        return d_internal_math_@S@_settled(
            d_internal_math_log_in_ldbl(
                d_internal_math_log_accurate_of_ldbl(arg.exponent, arg.m),
                true),
            D_INTERNAL_MATH_BIG_LOG10, (long double)_x, 0.0L);
    }
}

D_INLINE @T@
d_math_@S@_log10(
    @T@ _x
)
{
#ifdef __cplusplus
    return std::log10(_x);
#else
    return @CLOG10@(_x);
#endif
}

// @SECTION@.6    Logarithm of 1 + x
//------------------------------------------------------------------------------
// log1p_c is log(1 + x) in pure arithmetic, a constant expression from
// C++14: the kernel's pair (section 1.5) rounded once to the family. Below
// 2^-P in magnitude, P long double's precision, a value is its own - the
// square's term lies below half its last place - the zeros among them; +inf
// stays +inf, -1 gives -inf, and a value below -1 or NaN gives NaN. log1p is
// the C library's; C++ before C++11 has none, and there log1p is log1p_c.

D_CONSTEXPR_CPP14_INLINE @T@
d_math_@S@_log1p_c(
    @T@ _x
)
{
    const long double tiny = d_internal_math_pow2_ldbl(-LDBL_MANT_DIG);

    // NaN, +inf, and the values that are their own
    if ( (_x != _x) ||
         (_x > @MAX@) ||
         ( ((long double)_x < tiny) &&
           ((long double)_x > -tiny) ) )
    {
        return _x;
    }

    // -1 has -inf, and below it there is none
    if (_x <= (@T@)-1)
    {
        return (_x == (@T@)-1) ? -d_internal_math_@S@_infinity()
                               : d_internal_math_@S@_nan();
    }

    {
        // the quick kernel's, to 2^-(P + 3), or the accurate one's
        const struct dj_internal_math_pair_ldbl quick =
            d_internal_math_log1p_of_ldbl((long double)_x);

        if (d_internal_math_@S@_suffices(quick, 0.25L))
        {
            return d_internal_math_@S@_round_pair(quick.high, quick.low);
        }

        return d_internal_math_@S@_settled(
            d_internal_math_log1p_accurate_of_pair_ldbl(
                d_internal_math_pair_of_ldbl((long double)_x, 0.0L)),
            D_INTERNAL_MATH_BIG_LOG1P, (long double)_x, 0.0L);
    }
}

D_INLINE @T@
d_math_@S@_log1p(
    @T@ _x
)
{
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    return std::log1p(_x);
#elif defined(__cplusplus)
    // C++ before C++11 has no log1p: the pure-arithmetic form serves
    return d_math_@S@_log1p_c(_x);
#else
    return @CLOG1P@(_x);
#endif
}

// @SECTION@.7    Exponential less 1
//------------------------------------------------------------------------------
// expm1_c is e^x - 1 in pure arithmetic, a constant expression from C++14:
// the kernel's pair (section 1.5) rounded once to the family. Below 2^-P in
// magnitude a value is its own, the zeros among them; past (P + 2) ln 2 it
// is exp_c's, the overflow and +inf among them; below -(P + 3) ln 2 it is -1,
// -inf among them; NaN gives NaN. expm1 is the C library's; C++ before C++11
// has none, and there expm1 is expm1_c.

D_CONSTEXPR_CPP14_INLINE @T@
d_math_@S@_expm1_c(
    @T@ _x
)
{
    const long double x    = (long double)_x;
    const long double tiny = d_internal_math_pow2_ldbl(-LDBL_MANT_DIG);

    // NaN, and the values that are their own
    if ( (_x != _x) ||
         ( (x < tiny) &&
           (x > -tiny) ) )
    {
        return _x;
    }

    // far below 0: e^x lies below half of 1's last place
    if (x < -((long double)(LDBL_MANT_DIG + 3) * 0.6932L))
    {
        return (@T@)-1;
    }

    // far above 0: the 1 lies below half of e^x's last place
    if (x > ((long double)(LDBL_MANT_DIG + 2) * 0.6931L))
    {
        return d_math_@S@_exp_c(_x);
    }

    {
        // the quick kernel's, to 2^-(P + 6), or the accurate one's
        const struct dj_internal_math_pair_ldbl quick =
            d_internal_math_expm1_of_ldbl(x);

        if (d_internal_math_@S@_suffices(quick, 0.03125L))
        {
            return d_internal_math_@S@_round_pair(quick.high, quick.low);
        }

        return d_internal_math_@S@_settled(
            d_internal_math_expm1_accurate_of_ldbl(x),
            D_INTERNAL_MATH_BIG_EXPM1, x, 0.0L);
    }
}

D_INLINE @T@
d_math_@S@_expm1(
    @T@ _x
)
{
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    return std::expm1(_x);
#elif defined(__cplusplus)
    // C++ before C++11 has no expm1: the pure-arithmetic form serves
    return d_math_@S@_expm1_c(_x);
#else
    return @CEXPM1@(_x);
#endif
}
"""

EXPONENTIAL_HEAD = r"""
/*
TABLE OF CONTENTS
=================
1.  THE KERNELS (long double and double)
    ------------------------------------
    1.  The exponential's core
    2.  The logarithm's core
    3.  The base-2 exponential's core
    4.  The base-2 and base-10 logarithms' cores
    5.  The logarithm of 1 + x and the exponential less 1
    6.  The exponential, in pairs
    7.  The logarithm, in pairs
    8.  The exponential's core, in double
    9.  The logarithm's core, in double
    10. The base-2 exponential's core, in double
    11. The base-2 and base-10 logarithms' cores, in double
    12. The logarithm of 1 + x and the exponential less 1, in double
    13. The exponential, in pairs, in double
    14. The logarithm, in pairs, in double
2.  THE FLOAT FAMILY (_f)
    ---------------------
    1.  Internal helpers
    2.  Exponential
    3.  Natural logarithm
    4.  Base-2 exponential
    5.  Base-2 and base-10 logarithms
    6.  Logarithm of 1 + x
    7.  Exponential less 1
3.  THE DOUBLE FAMILY (_d)
    ----------------------
    1.  Internal helpers
    2.  Exponential
    3.  Natural logarithm
    4.  Base-2 exponential
    5.  Base-2 and base-10 logarithms
    6.  Logarithm of 1 + x
    7.  Exponential less 1
4.  THE LONG DOUBLE FAMILY (_ld)
    ----------------------------
    1.  Internal helpers
    2.  Exponential
    3.  Natural logarithm
    4.  Base-2 exponential
    5.  Base-2 and base-10 logarithms
    6.  Logarithm of 1 + x
    7.  Exponential less 1
5.  ONE NAME FOR EVERY FAMILY (C++)
    -------------------------------
*/

#ifndef DJINTERP_C_MATH_REAL_EXPONENTIAL_H
#define DJINTERP_C_MATH_REAL_EXPONENTIAL_H 1

// std
#ifdef __cplusplus
    #include <cmath>         // std::exp, std::log, std::exp2, std::log1p
#endif  // __cplusplus
#include <float.h>           // LDBL_MANT_DIG
#include <math.h>            // expf ... expm1l, HUGE_VAL
// djinterp
#include "./big_functions.h" // d_internal_math_settled_*
#include "./dd.h"            // dj_math_dd, d_math_dd_two_sum, ...
#include "./elementary.h"    // d_internal_math_two_sum_ldbl,
                             // _round_pair_*
#include "./float_order.h"   // d_internal_math_pow2_*, _binade_of_*
#include "./math_common.h"   // D_CONSTEXPR_CPP14_INLINE
#include "../config/c/cfg_exponential.h"  // D_CFG_MATH_*_FAST
"""

EXPONENTIAL_TAIL = r"""

#endif  // DJINTERP_C_MATH_REAL_EXPONENTIAL_H
"""

EXPONENTIAL_OVERLOADS = [
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_math_exp_c_dbl", [("@T@", "_x")]),
    ("D_INLINE", "@T@", "d_math_exp_dbl", [("@T@", "_x")]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_math_log_c_dbl", [("@T@", "_x")]),
    ("D_INLINE", "@T@", "d_math_log_dbl", [("@T@", "_x")]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_math_exp2_c_dbl", [("@T@", "_x")]),
    ("D_INLINE", "@T@", "d_math_exp2_dbl", [("@T@", "_x")]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_math_log2_c_dbl", [("@T@", "_x")]),
    ("D_INLINE", "@T@", "d_math_log2_dbl", [("@T@", "_x")]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_math_log10_c_dbl", [("@T@", "_x")]),
    ("D_INLINE", "@T@", "d_math_log10_dbl", [("@T@", "_x")]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_math_log1p_c_dbl", [("@T@", "_x")]),
    ("D_INLINE", "@T@", "d_math_log1p_dbl", [("@T@", "_x")]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_math_expm1_c_dbl", [("@T@", "_x")]),
    ("D_INLINE", "@T@", "d_math_expm1_dbl", [("@T@", "_x")]),
]


def exponential():
    lines = [
        "Exponentials and logarithms: the C core's e^x and natural logarithm,",
        "2^x and the logarithms to bases 2 and 10, and log(1 + x) and e^x - 1,",
        "for float, double and long double.",
        "  GENERATED by scripts/gen_c_math_float.py from one text for the three",
        "families: edit the generator, not this file.",
        "",
        "  Each function has one name and two bodies, as in elementary.h. The",
        "pure one is pure arithmetic, so the same text is a constant expression",
        "from C++14; the library one calls the C library (std:: in C++), fast at",
        "run time. The double family's exp_c and log_c are correctly rounded, in",
        "double arithmetic alone, by three phases each with a proven bound",
        "(sections 3.2 and 3.3), and so are its exp2_c and expm1_c, on exp's",
        "phases, and log2_c, log10_c and log1p_c, on log's (sections 3.4 to 3.7,",
        "S616, S621, S626, S633); its library exp, exp2, log, log2, log10, log1p",
        "and expm1 are those (ruling 12, S478, S496, S618, S623, S628, S635), but",
        "where D_CFG_MATH_LIBRARY is 1 or double is evaluated wider than double,",
        "where they are the C library's (S479, S497); its exp_fast and log_fast",
        "are e^x within 0.511 of an ulp and log x within 0.53 of one, at the C",
        "library's time, for a caller who wants that time rather than the correct",
        "rounding (S490, S500), or the C library's exp and log, as a knob of the",
        "build or an argument at run time chooses (S505, S506). The other pure",
        "bodies are computed in double for float and double and in long double",
        "for long double (S833), by kernels that carry their reduced argument and",
        "last sum as exact pairs, and rounded once to the family where that tells",
        "which of two values is the nearer; where it does not, by a pair good to",
        "some 2^-(P + 28) of itself, P that type's precision, and where that does",
        "not either, in 256 bits (precision/big_functions.h): so they too are",
        "correctly rounded, the same bits whatever long double is (S816). C++",
        "before C++11 has no exp2, log2, log1p or expm1, and there their library",
        "bodies are the pure ones. No overflow is evaluated, as a constant",
        "expression forbids: an infinity is HUGE_VAL, a NaN NAN.",
    ]
    text = banner("exponential.h", lines, "2026.10.08", "2026.12.03")
    text += "\n" + EXPONENTIAL_HEAD
    text += EXPONENTIAL_KERNELS
    text += kernels_in_double(EXPONENTIAL_KERNELS, 7)
    for i, (suffix, ctype, prefix, prose) in enumerate(FAMILIES):
        upper = prose.upper()
        body = EXPONENTIAL_TEMPLATE.replace("@SECTION@", str(i + 2)).replace("@UPPER@", upper)
        body = body.replace("@CEXP@", {"float": "expf", "double": "exp", "long double": "expl"}[ctype])
        body = body.replace("@CLOG@", {"float": "logf", "double": "log", "long double": "logl"}[ctype])
        body = body.replace("@CEXP2@", {"float": "exp2f", "double": "exp2", "long double": "exp2l"}[ctype])
        body = body.replace("@CLOG2@", {"float": "log2f", "double": "log2", "long double": "log2l"}[ctype])
        body = body.replace("@CLOG10@", {"float": "log10f", "double": "log10", "long double": "log10l"}[ctype])
        body = body.replace("@CLOG1P@", {"float": "log1pf", "double": "log1p", "long double": "log1pl"}[ctype])
        body = body.replace("@CEXPM1@", {"float": "expm1f", "double": "expm1", "long double": "expm1l"}[ctype])
        # double's functions have phases of their own in doubles: of the
        # template's text its helpers stay, which take a kernel's value
        family = instantiate(body, suffix, ctype, prefix, prose, suffix != "d")
        if suffix == "d":
            family = expm1_d_swap(log1p_d_swap(log2_d_swap(log_d_swap(
                exp2_d_swap(exp_d_swap(family))))))
            family = helpers_by_kernel(family, "3")
        text += family
    text += overload_section("5.  ONE NAME FOR EVERY FAMILY (C++)", EXPONENTIAL_OVERLOADS)
    text += EXPONENTIAL_TAIL
    return text
