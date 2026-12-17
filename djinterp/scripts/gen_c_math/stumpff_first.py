"""gen_c_math.stumpff_first - the text of stumpff.h's first phase, its
section 4 (chunk 81, S607 to S610): every value computed first in pairs of
doubles with a bound carried beside it, and rounded where the bound allows,
the big float left for the rest.

One module of scripts/gen_c_math_float.py, which runs them all; see it."""

from fractions import Fraction
import math

from .exp_d import (exp_d_round, exp_d_literal)


# the series' terms: J + 1 terms, j = 0 to J, by |z|'s bucket; each bucket's J
# the largest any k from 0 to 7 needs, so that the tail is at most 2^-112
STUMPFF_FIRST_BUCKETS = (Fraction(1, 4), Fraction(1), Fraction(4))
STUMPFF_FIRST_TAIL = Fraction(1, 2 ** 112)
STUMPFF_FIRST_FACTORIALS = 8      # 1/0! to 1/7!
STUMPFF_FIRST_RATIOS = 44         # 1/(n (n + 1)) for n from 1 to 44


def stumpff_first_terms():
    """each bucket's J: the least for which the tail past term J, for every
    k from 0 to 7 and every |z| below the bucket's top Zb, is at most 2^-112:
    the tail is below Zb^(J+1)/(k + 2J + 2)! / (1 - Zb/((k + 2J + 3)
    (k + 2J + 4))), each term past it at most that ratio of the last."""
    out = []
    for zb in STUMPFF_FIRST_BUCKETS:
        need = 0
        for k in range(8):
            for j in range(64):
                n = k + 2 * j + 2
                tail = (zb ** (j + 1) * Fraction(1, math.factorial(n)) /
                        (1 - zb / ((n + 1) * (n + 2))))
                if tail <= STUMPFF_FIRST_TAIL:
                    break
            need = max(need, j)
        # the innermost step's ratio is 1/(n (n + 1)), n = k + 2J - 1
        assert 7 + 2 * need - 1 <= STUMPFF_FIRST_RATIOS
        out.append(need)
    return out


def stumpff_first_pair(q):
    """the rational q as a pair, high the double nearest and low the double
    nearest the rest, within 2^-106 of q, relatively, which is asserted: two
    literals."""
    m, e = exp_d_round(q.numerator, q.denominator)
    high = Fraction(m) * Fraction(2) ** e
    rest = q - high
    if rest == 0:
        return exp_d_literal(m, e), "0.0"
    sign = -1 if rest < 0 else 1
    ml, el = exp_d_round(abs(rest).numerator, abs(rest).denominator)
    low = sign * Fraction(ml) * Fraction(2) ** el
    assert abs(q - high - low) <= abs(high) / 2 ** 106, q
    assert abs(low) <= abs(high) / 2 ** 53, q
    return exp_d_literal(m, e), ("-" if sign < 0 else "") + exp_d_literal(ml, el)


def stumpff_first_constants():
    """1/n! for n from 0 to 7, then 1/(n (n + 1)) for n from 1 to 44, as
    pairs, a value a line: a macro's initializer of 104 doubles."""
    values = []
    for n in range(STUMPFF_FIRST_FACTORIALS):
        values += stumpff_first_pair(Fraction(1, math.factorial(n)))
    for n in range(1, STUMPFF_FIRST_RATIOS + 1):
        values += stumpff_first_pair(Fraction(1, n * (n + 1)))
    assert len(values) == 104
    name = "#define D_INTERNAL_MATH_STUMPFF_CONSTANTS_DBL"
    out = [name + " " * (79 - len(name)) + "\\", "    {" + " " * 74 + "\\"]
    for i, v in enumerate(values):
        line = "        " + v + ("" if i == len(values) - 1 else ",")
        assert len(line) <= 78, line
        out.append(line + " " * (79 - len(line)) + "\\")
    out.append("    }")
    return "\n".join(out)


STUMPFF_FIRST = r"""
//==============================================================================
// 4.  THE FIRST PHASE, IN PAIRS OF DOUBLES
//==============================================================================
// Each value is first computed in pairs of doubles (dd.h), and beside it a
// bound on its distance from the exact value, carried operation by
// operation: each pair operation's error, by dd.h's bounds in u^2, u =
// 2^-53, added to what its inputs bring, the bound itself summed in doubles
// of the same sign and raised by 2^-40 at the end for its own roundings. The
// value is rounded where both ends of its bound round alike (section 4.2);
// where they do not, or where z lies outside the first phase's ranges -
// |z| < 4 by the series, 4 <= z < 2^52 on the circle, -2^18 <= z <= -4 on
// the hyperbola - the big float computes it (section 5). A value the first
// phase gives is the exact value correctly rounded, so it is the bits the big
// float gives (S607). The big float is left some four values in 10^5 on the
// circle and almost none elsewhere, those whose bound reaches a rounding
// midpoint, and those near a zero of c0, c1 or c2, and every value past the
// ranges. In chunk 81's record, proofs/stumpff_phase1.py derives each
// constant below and checks each error term, and tools/check_c81.c checks
// the bounds against the big float.


// 4.1    The constants
//------------------------------------------------------------------------------

// D_INTERNAL_MATH_STUMPFF_CONSTANTS_DBL
//   1/n! for n from 0 to 7, then 1/(n (n + 1)) for n from 1 to 44, as pairs,
// high and low, each within 2^-106 of its value, relatively: the closed
// forms' and the step's first terms, and the series' ratios.
@CONSTANTS@

#ifdef __cplusplus
// dj_internal_math_stumpff_constants
//   struct: the pairs as a template's static member, so that every
// translation unit shares one copy and a constant evaluation can read it.
template <int Unused>
struct dj_internal_math_stumpff_constants
{
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    static constexpr double value[104] = D_INTERNAL_MATH_STUMPFF_CONSTANTS_DBL;
#else
    static const double value[104];
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
};

#if !D_ENV_LANG_IS_CPP11_OR_HIGHER
template <int Unused>
const double dj_internal_math_stumpff_constants<Unused>::value[104] =
    D_INTERNAL_MATH_STUMPFF_CONSTANTS_DBL;
#elif !D_ENV_LANG_IS_CPP17_OR_HIGHER
template <int Unused>
constexpr double dj_internal_math_stumpff_constants<Unused>::value[104];
#endif
#endif  // __cplusplus

// d_internal_math_stumpff_constant_dbl
//   the table's pair _index, from 0 to 51. In C a function's own table, so
// that a translation unit that never reaches it holds none.
D_CONSTEXPR_CPP14_INLINE struct dj_math_dd
d_internal_math_stumpff_constant_dbl(
    int _index
)
{
    struct dj_math_dd result = { 0.0, 0.0 };
#ifdef __cplusplus
    result.high = dj_internal_math_stumpff_constants<0>::value[2 * _index];
    result.low  = dj_internal_math_stumpff_constants<0>::value[(2 * _index) + 1];
#else
    static const double table[104] = D_INTERNAL_MATH_STUMPFF_CONSTANTS_DBL;

    result.high = table[2 * _index];
    result.low  = table[(2 * _index) + 1];
#endif  // __cplusplus

    return result;
}

// d_internal_math_stumpff_inverse_factorial_dbl
//   1/_n! as a pair, _n from 0 to 7.
D_CONSTEXPR_CPP14_INLINE struct dj_math_dd
d_internal_math_stumpff_inverse_factorial_dbl(
    int _n
)
{
    return d_internal_math_stumpff_constant_dbl(_n);
}

// d_internal_math_stumpff_ratio_dbl
//   1/(_n (_n + 1)) as a pair, _n from 1 to 44.
D_CONSTEXPR_CPP14_INLINE struct dj_math_dd
d_internal_math_stumpff_ratio_dbl(
    int _n
)
{
    return d_internal_math_stumpff_constant_dbl(7 + _n);
}


// 4.2    A value and its bound, and the rounding test
//------------------------------------------------------------------------------

// dj_internal_math_stumpff_bounded_dbl
//   struct: a pair and a bound on its distance from the exact value.
struct dj_internal_math_stumpff_bounded_dbl
{
    struct dj_math_dd value;
    double            err;
};

#if !D_MATH_DBL_EVAL_WIDE
// d_internal_math_stumpff_decide_dbl
//   whether _c rounds as the exact value does, and then the value in *_out:
// where the bound, raised by 2^-103 of the high part for the roundings of
// low - err and low + err, is at most 2^-60 of the high part, and both ends
// round alike. Rounding to nearest is monotonic, so the exact value, which
// lies between the ends, rounds as they do. Every value here is normal: the
// ranges hold none near the subnormals or past the largest double.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_math_stumpff_decide_dbl(
    struct dj_internal_math_stumpff_bounded_dbl _c,
    double*                                     _out
)
{
    const double ah   = (_c.value.high < 0.0) ? -_c.value.high
                                              : _c.value.high;
    const double e    = _c.err + (ah * (1.0 / 10141204801825835211973625643008.0));
    const double low  = _c.value.high + (_c.value.low - e);
    const double high = _c.value.high + (_c.value.low + e);

    if ( (e <= (ah * (1.0 / 1152921504606846976.0))) && (low == high) )
    {
        *_out = low;

        return true;
    }

    return false;
}


// 4.3    The series, where |z| < 4
//------------------------------------------------------------------------------
// c_k(z) = q_0 / k!, q_J = 1 and q_j = 1 - z q_(j+1) / ((k + 2j + 1) (k + 2j
// + 2)): the series' J + 1 terms by Horner's rule in pairs, the ratios read
// from the table, J 12, 15 and 19 for |z| below 1/4, 1 and 4, each the tail
// at most 2^-112 for every k (stumpff_first.py's stumpff_first_terms). A
// step adds to q's error, times |z| over the ratio, the product by z's 3
// u^2, the product by the ratio's 7 u^2 and the ratio's own u^2, and the
// sum's 2 u^2: 12 u^2 of the product and 3 u^2 of the sum, with the margin
// for high parts; 2^-1000 for a product that underflows, where |z| is
// subnormal. Then the product by 1/k!, its 7 u^2 and the constant's u^2.
// The batch's way down, c_k = 1/k! - z c_(k+2), is a step of its own
// (section 4.6, d_internal_math_stumpff_down_dbl).

// d_internal_math_stumpff_series1_dbl
//   c_k(_z) and its bound, |_z| < 4, 0 <= _k <= 7.
D_MATH_FN_KERNEL struct dj_internal_math_stumpff_bounded_dbl
d_internal_math_stumpff_series1_dbl(
    int    _k,
    double _z
)
{
    // u^2 = 2^-106
    const double u2  = (1.0 / 81129638414606681695789005144064.0);
    const double az  = (_z < 0.0) ? -_z : _z;
    const int    top = (az < 0.25) ? @J0@ : ((az < 1.0) ? @J1@ : @J2@);
    const struct dj_math_dd a = d_internal_math_stumpff_inverse_factorial_dbl(
                                    _k);
    struct dj_math_dd q = { 1.0, 0.0 };
    struct dj_internal_math_stumpff_bounded_dbl result = { { 0.0, 0.0 }, 0.0 };
    double e = 0.0;
    int    j = 0;

    for (j = top - 1; j >= 0; --j)
    {
        const int               n = (_k + (2 * j)) + 1;
        const struct dj_math_dd r = d_internal_math_stumpff_ratio_dbl(n);
        const struct dj_math_dd t =
            d_math_dd_mul(d_math_dd_mul_d(q, -_z), r);

        q = d_math_dd_add_d(t, 1.0);
        e = ( (e * (az * r.high)) * (1.0 + (1.0 / 1125899906842624.0)) ) +
            ( ((12.0 * u2) * ((t.high < 0.0) ? -t.high : t.high)) +
              ((3.0 * u2) * ((q.high < 0.0) ? -q.high : q.high)) );
    }

    // times 1/k!: q's error, the product's 7 u^2 and the constant's u^2; the
    // tail's 2^-112 and the underflow's 2^-1000; 2^-40 for the bound's own
    // roundings
    result.value = d_math_dd_mul(q, a);
    result.err   =
        ( ( (e * a.high) +
            ((9.0 * u2) * ((result.value.high < 0.0) ? -result.value.high
                                                     : result.value.high)) ) +
          ( (1.0 / 5192296858534827628530496329220096.0) +
            (DBL_MIN * 4194304.0) ) ) * (1.0 + (1.0 / 1099511627776.0));

    return result;
}


// 4.4    The circle, where 4 <= z < 2^52
//------------------------------------------------------------------------------
// s = sqrt z as a pair, within 32 u^2 of it (dd.h), so the angle s is
// within 34 u^2 s.high of sqrt z, below 2^-75; s.high reduced as the sine's
// first phase reduces it (circular.h) and sin and cos of it by that phase's
// pairs, within 2^-67.28 of them, relatively, the reductions' error among it
// (proofs/sincos_phase1.py, chunk 71); then sin and cos of s.high + s.low by
// cos(a + b) = C (1 - b^2/2) - S b and sin(a + b) = S (1 - b^2/2) + C b, |b|
// <= 2^-28, the terms past them below |b|^3/6 + 2^-116. c0 = cos s, c1 =
// sin s / s; and c2 = (1 - cos s)/z, where 1 - cos s is sin^2 s / (1 + cos
// s) where cos s >= 0, so that it keeps its relative accuracy near s = 2 pi
// n, and 1 - cos s where cos s < 0 (S608).

// dj_internal_math_stumpff_base1_dbl
//   struct: c0, c1 and c2, each with its bound.
struct dj_internal_math_stumpff_base1_dbl
{
    struct dj_internal_math_stumpff_bounded_dbl c0;
    struct dj_internal_math_stumpff_bounded_dbl c1;
    struct dj_internal_math_stumpff_bounded_dbl c2;
};

// d_internal_math_stumpff_circle1_dbl
//   c0, c1 and c2 of _z and their bounds, 4 <= _z < 2^52.
D_MATH_FN_KERNEL struct dj_internal_math_stumpff_base1_dbl
d_internal_math_stumpff_circle1_dbl(
    double _z
)
{
    // u^2 = 2^-106; the pairs' 2^-67.28, as 7/8 2^-67; 1 + 2^-40, 1 + 2^-50
    const double u2   = (1.0 / 81129638414606681695789005144064.0);
    const double rel  = (7.0 / 1180591620717411303424.0);
    const double up40 = 1.0 + (1.0 / 1099511627776.0);
    const double up50 = 1.0 + (1.0 / 1125899906842624.0);
    const struct dj_math_dd one = { 1.0, 0.0 };
    const struct dj_math_dd s   = d_math_dd_sqrt(d_math_dd_of(_z));
    const struct dj_internal_math_angle_dbl a =
        d_internal_math_sincos_angle_dbl(s.high);
    const int    q   = a.quadrant;
    const int    qc  = (q + 1) % 4;
    const struct dj_math_dd sn  = d_internal_math_sincos_pair_dbl(
        a.r, (q % 2) == 1, (q >= 2) ? -1.0 : 1.0);
    const struct dj_math_dd cs  = d_internal_math_sincos_pair_dbl(
        a.r, (qc % 2) == 1, (qc >= 2) ? -1.0 : 1.0);
    const double b   = s.low;
    const double ab  = (b < 0.0) ? -b : b;
    const double h2  = (b * b) * 0.5;
    const struct dj_math_dd ts  = d_math_dd_mul_d(sn, b);
    const struct dj_math_dd tc  = d_math_dd_mul_d(cs, b);
    const struct dj_math_dd cc  =
        d_math_dd_add_d(d_math_dd_sub(cs, ts), -(cs.high * h2));
    const struct dj_math_dd ss  =
        d_math_dd_add_d(d_math_dd_add(sn, tc), -(sn.high * h2));
    const double asn = (sn.high < 0.0) ? -sn.high : sn.high;
    const double acs = (cs.high < 0.0) ? -cs.high : cs.high;
    const double ass = (ss.high < 0.0) ? -ss.high : ss.high;
    const double acc = (cc.high < 0.0) ? -cc.high : cc.high;
    const double ats = (ts.high < 0.0) ? -ts.high : ts.high;
    const double atc = (tc.high < 0.0) ? -tc.high : tc.high;
    // the terms dropped, |b|^3/6 and 2^-116; the angle's 34 u^2 s; the
    // operations', 10 u^2 of every value they touch, and 2^-105 for the
    // doubles' products by b^2/2
    const double drop = ( ((ab * ab) * ab) * (1.01 / 6.0) ) +
                        (1.0 / 83076749736557242056487941267521536.0);
    const double ang  = (34.0 * u2) * s.high;
    const double ops  = ( (10.0 * u2) *
                          ( ((acc + ats) + (atc + ass)) + (asn + acs) ) ) +
                        (1.0 / 40564819207303340847894502572032.0);
    const double ec   = ( ((rel * ((acs + (asn * ab)) + (acs * h2))) + drop) +
                          (ang + ops) ) * up40;
    const double es   = ( ((rel * ((asn + (acs * ab)) + (asn * h2))) + drop) +
                          (ang + ops) ) * up40;
    struct dj_internal_math_stumpff_base1_dbl result =
        { { { 0.0, 0.0 }, 0.0 }, { { 0.0, 0.0 }, 0.0 },
          { { 0.0, 0.0 }, 0.0 } };
    struct dj_internal_math_stumpff_bounded_dbl om = { { 0.0, 0.0 }, 0.0 };

    result.c0.value = cc;
    result.c0.err   = ec;

    // c1 = sin s / s: the sine's error over s, s's own 32 u^2, the
    // quotient's 38 u^2
    result.c1.value = d_math_dd_div(ss, s);
    result.c1.err   =
        ( ((es + ((34.0 * u2) * ass)) / s.high) +
          ((40.0 * u2) * ((result.c1.value.high < 0.0)
                          ? -result.c1.value.high
                          : result.c1.value.high)) ) * up40;

    // 1 - cos s; where cos s >= 0 as A^2 / B, A = sin s, B = 1 + cos s >= 1:
    // |A^2/B - a^2/b| <= (2|A| + eA) eA / B + (|A| + eA)^2 eB / (B (B - eB)),
    // and the square's, the sum's and the quotient's 48 u^2, taken as 60
    if (cc.high >= 0.0)
    {
        const struct dj_math_dd bb = d_math_dd_add_d(cc, 1.0);
        const double aa  = ass * up50;
        const double blo = bb.high / up50;
        const double eb  = ec;

        om.value = d_math_dd_div(d_math_dd_mul(ss, ss), bb);
        om.err   = ( ( (((2.0 * aa) + es) * es) / blo ) +
                     ( (((aa + es) * (aa + es)) * eb) / (blo * (blo - eb)) ) +
                     ((60.0 * u2) * om.value.high) ) * up40;
    }
    else
    {
        om.value = d_math_dd_sub(one, cc);
        om.err   = (ec + ((4.0 * u2) * om.value.high)) * up40;
    }

    // c2 = (1 - cos s) / z, the quotient's 12 u^2
    result.c2.value = d_math_dd_div_d(om.value, _z);
    result.c2.err   = ( (om.err / _z) +
                        ((13.0 * u2) * result.c2.value.high) ) * up50;

    return result;
}


// 4.5    The hyperbola, where -2^18 <= z <= -4
//------------------------------------------------------------------------------
// s = sqrt(-z) as a pair, 2 <= s < 512; e^s.high by exp's second phase's
// pair, within 2^-101.2 of it over 2^e, relatively 2^-101 as that pair is at
// least 0.99 (S609), scaled by 2^e exactly; e^s = e^s.high (1 + b + b^2/2),
// b = s.low, |b| <= 2^-45, the terms past them below 2^-136; e^-s its
// reciprocal. Each relatively: the angle's 34 u^2 s, the pair's 2^-101, the
// operations' 14 u^2; the reciprocal's 38 u^2 more. c0 = (e^s + e^-s)/2 and
// sinh s = (e^s - e^-s)/2, the difference within 1.04 of the larger relative
// error as e^2s >= e^4; c1 = sinh s / s, s's 32 u^2 and the quotient's 38
// u^2 more; c2 = (1 - c0)/z, with no cancellation, c0 >= cosh 2.

// d_internal_math_stumpff_hyperbola1_dbl
//   c0, c1 and c2 of _z and their bounds, -2^18 <= _z <= -4.
D_MATH_FN_KERNEL struct dj_internal_math_stumpff_base1_dbl
d_internal_math_stumpff_hyperbola1_dbl(
    double _z
)
{
    // u^2 = 2^-106; 1 + 2^-40
    const double u2   = (1.0 / 81129638414606681695789005144064.0);
    const double up40 = 1.0 + (1.0 / 1099511627776.0);
    const struct dj_math_dd one = { 1.0, 0.0 };
    const struct dj_math_dd s   = d_math_dd_sqrt(d_math_dd_of(-_z));
    const struct dj_internal_math_exp_arg_dbl a =
        d_internal_math_exp_arg_of_dbl(s.high);
    const struct dj_math_dd y   = d_internal_math_exp_pair2_dbl(a);
    const double p2  = d_internal_math_exp_pow2_dbl(a.e);
    const struct dj_math_dd ey  = { y.high * p2, y.low * p2 };
    const double b   = s.low;
    const struct dj_math_dd g   = d_math_dd_fast_two_sum(b, (b * b) * 0.5);
    const struct dj_math_dd ep  = d_math_dd_add(ey, d_math_dd_mul(ey, g));
    const struct dj_math_dd em  = d_math_dd_div(one, ep);
    const struct dj_math_dd sum = d_math_dd_add(ep, em);
    const struct dj_math_dd dif = d_math_dd_sub(ep, em);
    const struct dj_math_dd ch  = { sum.high * 0.5, sum.low * 0.5 };
    const struct dj_math_dd sh  = { dif.high * 0.5, dif.low * 0.5 };
    // e^s's relative error: 2^-101, 34 u^2 s (1.01), 2^-136, 14 u^2; e^-s's
    // 1.01 of it and 39 u^2
    const double rp  = ( (1.0 / 2535301200456458802993406410752.0) +
                         (((34.0 * u2) * s.high) * 1.01) ) +
                       ( (1.0 / 87112285931760246646623899502532662132736.0) +
                         (14.0 * u2) );
    const double rm  = (rp * 1.01) + (39.0 * u2);
    const double rmax = (rm > rp) ? rm : rp;
    struct dj_internal_math_stumpff_base1_dbl result =
        { { { 0.0, 0.0 }, 0.0 }, { { 0.0, 0.0 }, 0.0 },
          { { 0.0, 0.0 }, 0.0 } };

    result.c0.value = ch;
    result.c0.err   = ((rmax + (4.0 * u2)) * ch.high) * up40;
    result.c1.value = d_math_dd_div(sh, s);
    result.c1.err   = ( ( ((rmax * 1.04) + (4.0 * u2)) + (74.0 * u2) ) *
                        result.c1.value.high ) * up40;
    result.c2.value = d_math_dd_div_d(d_math_dd_sub(one, ch), _z);
    result.c2.err   = ( ((result.c0.err + ((4.0 * u2) * (ch.high - 1.0))) /
                         -_z) +
                        ((13.0 * u2) * result.c2.value.high) ) * up40;

    return result;
}


// 4.6    The first phase of c_k, and of c_0 to c_(n-1)
//------------------------------------------------------------------------------
// From c_(k-2), c_k = (1/(k-2)! - c_(k-2)) / z: the difference's 3 u^2 and
// the coefficient's u^2, over |z|, and the quotient's 12 u^2, each taken
// with a margin. The batch below 4 takes the two highest it needs by the
// series and the rest by the step down, c_k = 1/k! - z c_(k+2) (S610).

// d_internal_math_stumpff_down_dbl
//   c_k = 1/k! - _z c_(k+2) from _c, c_(k+2), and its bound, 0 <= _k <= 5,
// |_z| < 4: _c's error times |z|, the product's and the sum's 3 u^2 of their
// values and the constant's u^2, each taken as 4 u^2 of a high part.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_stumpff_bounded_dbl
d_internal_math_stumpff_down_dbl(
    struct dj_internal_math_stumpff_bounded_dbl _c,
    int                                         _k,
    double                                      _z
)
{
    // u^2 = 2^-106
    const double u2 = (1.0 / 81129638414606681695789005144064.0);
    const double az = (_z < 0.0) ? -_z : _z;
    const struct dj_math_dd a = d_internal_math_stumpff_inverse_factorial_dbl(
                                    _k);
    const struct dj_math_dd m = d_math_dd_mul_d(_c.value, -_z);
    struct dj_internal_math_stumpff_bounded_dbl result = { { 0.0, 0.0 }, 0.0 };

    result.value = d_math_dd_add(a, m);
    result.err   =
        ( ( (_c.err * az) +
            ((4.0 * u2) * ((m.high < 0.0) ? -m.high : m.high)) ) +
          ( (u2 * a.high) +
            ((4.0 * u2) * ((result.value.high < 0.0) ? -result.value.high
                                                     : result.value.high)) ) ) *
        (1.0 + (1.0 / 1125899906842624.0));

    return result;
}

// d_internal_math_stumpff_up_dbl
//   c_k from _c, c_(k-2), and its bound, 2 <= _k <= 7, |_z| >= 4.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_stumpff_bounded_dbl
d_internal_math_stumpff_up_dbl(
    struct dj_internal_math_stumpff_bounded_dbl _c,
    int                                         _k,
    double                                      _z
)
{
    // u^2 = 2^-106
    const double u2 = (1.0 / 81129638414606681695789005144064.0);
    const double az = (_z < 0.0) ? -_z : _z;
    const struct dj_math_dd a = d_internal_math_stumpff_inverse_factorial_dbl(
                                    _k - 2);
    const struct dj_math_dd d = d_math_dd_sub(a, _c.value);
    struct dj_internal_math_stumpff_bounded_dbl result = { { 0.0, 0.0 }, 0.0 };

    result.value = d_math_dd_div_d(d, _z);
    result.err   =
        ( ( ((_c.err + (u2 * a.high)) +
             ((4.0 * u2) * ((d.high < 0.0) ? -d.high : d.high))) / az ) +
          ((13.0 * u2) * ((result.value.high < 0.0) ? -result.value.high
                                                    : result.value.high)) ) *
        (1.0 + (1.0 / 1125899906842624.0));

    return result;
}

// d_internal_math_stumpff_in_range1_dbl
//   whether the first phase computes at _z: |z| < 4, 4 <= z < 2^52, or
// -2^18 <= z <= -4.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_math_stumpff_in_range1_dbl(
    double _z
)
{
    return (_z < 4503599627370496.0) && (_z >= -262144.0);
}

// d_internal_math_stumpff_base_of1_dbl
//   c0, c1 and c2 of _z and their bounds, |_z| >= 4, in the first phase's
// range.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_stumpff_base1_dbl
d_internal_math_stumpff_base_of1_dbl(
    double _z
)
{
    return (_z > 0.0) ? d_internal_math_stumpff_circle1_dbl(_z)
                      : d_internal_math_stumpff_hyperbola1_dbl(_z);
}

// d_internal_math_stumpff_one1_dbl
//   whether the first phase decides c_k(_z), and then the value in *_out;
// _z finite, 0 <= _k <= 7.
D_MATH_FN_KERNEL bool
d_internal_math_stumpff_one1_dbl(
    int     _k,
    double  _z,
    double* _out
)
{
    struct dj_internal_math_stumpff_base1_dbl  base =
        { { { 0.0, 0.0 }, 0.0 }, { { 0.0, 0.0 }, 0.0 },
          { { 0.0, 0.0 }, 0.0 } };
    struct dj_internal_math_stumpff_bounded_dbl c = { { 0.0, 0.0 }, 0.0 };
    int k = 0;

    if (!d_internal_math_stumpff_in_range1_dbl(_z))
    {
        return false;
    }

    if ( (_z < 4.0) && (_z > -4.0) )
    {
        return d_internal_math_stumpff_decide_dbl(
                   d_internal_math_stumpff_series1_dbl(_k, _z), _out);
    }

    base = d_internal_math_stumpff_base_of1_dbl(_z);
    c    = (_k % 2 == 0) ? ((_k == 0) ? base.c0 : base.c2)
                         : base.c1;

    // up from c2 or c1 by twos
    for (k = (_k % 2 == 0) ? 4 : 3; k <= _k; k += 2)
    {
        c = d_internal_math_stumpff_up_dbl(c, k, _z);
    }

    return d_internal_math_stumpff_decide_dbl(c, _out);
}

// d_internal_math_stumpff_each1_dbl
//   the first phase of c_0(_z) to c_(n-1)(_z), _count from 1 to 8, _z
// finite: each value it decides in _c[k], and a bit 2^k set for it.
D_MATH_FN_KERNEL int
d_internal_math_stumpff_each1_dbl(
    double  _z,
    int     _count,
    double* _c
)
{
    struct dj_internal_math_stumpff_bounded_dbl c[8] =
        { { { 0.0, 0.0 }, 0.0 } };
    int decided = 0;
    int k       = 0;

    if (!d_internal_math_stumpff_in_range1_dbl(_z))
    {
        return 0;
    }

    if ( (_z < 4.0) && (_z > -4.0) )
    {
        // the two highest by the series, then down
        for (k = _count - 1; (k >= 0) && (k >= _count - 2); --k)
        {
            c[k] = d_internal_math_stumpff_series1_dbl(k, _z);
        }

        for (k = _count - 3; k >= 0; --k)
        {
            c[k] = d_internal_math_stumpff_down_dbl(c[k + 2], k, _z);
        }
    }
    else
    {
        const struct dj_internal_math_stumpff_base1_dbl base =
            d_internal_math_stumpff_base_of1_dbl(_z);

        c[0] = base.c0;
        c[1] = base.c1;
        c[2] = base.c2;

        for (k = 3; k < _count; ++k)
        {
            c[k] = d_internal_math_stumpff_up_dbl(c[k - 2], k, _z);
        }
    }

    for (k = 0; k < _count; ++k)
    {
        if (d_internal_math_stumpff_decide_dbl(c[k], &_c[k]))
        {
            decided |= (1 << k);
        }
    }

    return decided;
}
#endif  // !D_MATH_DBL_EVAL_WIDE

"""


def stumpff_first():
    """section 4's text, its tables filled in."""
    j0, j1, j2 = stumpff_first_terms()
    text = STUMPFF_FIRST
    text = text.replace("@CONSTANTS@", stumpff_first_constants())
    text = text.replace("@J0@", str(j0))
    text = text.replace("@J1@", str(j1))
    text = text.replace("@J2@", str(j2))
    return text
