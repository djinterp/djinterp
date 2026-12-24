"""gen_c_math.pow_d - the double family's power in double arithmetic, on
the logarithm's and the exponential's phases (S638).

One module of scripts/gen_c_math_float.py, which runs them all; see it.
power.py writes the three families' power from one text, in long double;
pow_d_swap puts this section in the double family's place, the long double
body kept where double is evaluated wider than double."""

import re
import textwrap

# whether the plain double pow is pow_pure (ruling 12, S640) or the C
# library's
POW_D_PLAIN_OURS = True

POW_D_HEAD = r"""// 3.3    Power
//------------------------------------------------------------------------------
// pow_pure is x^y correctly rounded, in double arithmetic alone, a constant
// expression from C++14 (S638), on the logarithm's reduction and phases and
// the exponential's (exponential.h, sections 3.2 and 3.3): x = m 2^e
// reduced as log_pure has it, so that log x = e ln2 + L_i + log1p(r); w = y
// log x as a pair of doubles; w = (128 e' + j) ln2/128 + r', so that x^y =
// 2^e' 2^(j/128) e^r'. Three phases follow, each giving its result where the
// interval its bound allows rounds one way, as Ziv's method has it. The
// first takes log x in doubles, e ln2 + L_i and r - r^2/2 exactly, as pairs,
// the rest of log1p(r) by log's polynomial, within @B1L@ of log x,
// relatively; its product with y in pairs, within 3u^2 more; and exp's first
// phase on the pair: within 2^-63 + |w| 2^-68 of x^y, relatively. The second
// takes log's pair (2^-101.4), its product with y in pairs, and exp's pair:
// within (1 + |w|) 2^-100. The rounding of a value no phase decides, a midpoint, is settled
// exactly: x^y can lie on one only for x a power of 2 and e y an integer, or
// for y = n/2^k past 1, k at most 5, and x a perfect 2^k-th power, whose
// power is then exact as a pair. The third phase takes log's fixed point,
// its product with y exact but for a truncation, and exp's: within @B3W@
// units of 2^-224 of w, @B3@ of x^y relatively for |y| below 2^20, @B3Y@ in
// the worst case, |y| near 2^62.5 and x near 1 (proofs/pow_phases.py, in chunk
// 88's record). Its rounding is the exact value's where no x^y lies so close
// to a rounding boundary but the midpoints settled before: pow's hardest
// cases, unlike exp's and log's, are not known, no search having covered two
// arguments, and with x^y's bits taken as random the pairs of doubles
// expected to lie so close number @B3E@ in all. C's special cases (Annex F)
// are as before: x^+-0 = 1 and 1^y =
// 1 for any x and y, NaN too; NaN otherwise gives NaN; a negative x has a
// power only for an integer y, negative for an odd one, and NaN otherwise;
// +-0 and +-inf go by y's sign, keeping their own only for an odd y; |x| = 1
// to +-inf gives 1, and |x| below or past 1 to +-inf gives +0 or +inf. Where
// |y| is below 2^-64 the result is 1, and from 2^64 +0 or +inf. Where double
// is evaluated wider than double, a 32-bit x87, the long double kernels'
// body, as before. @PLAIN_TEXT@
"""

POW_D_KERNELS = r"""
#if !D_MATH_DBL_EVAL_WIDE
// d_internal_math_pow_is_integer_dbl
//   whether the finite _v is an integer: past 2^52 every double is, and below
// it adding 2^52 and taking it away again rounds _v to one.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_math_pow_is_integer_dbl(
    double _v
)
{
    // 2^52
    const double big = 4503599627370496.0;
    const double a   = (_v < 0.0) ? -_v : _v;

    return (a >= big) || (((a + big) - big) == a);
}

// d_internal_math_pow_is_odd_dbl
//   whether the finite _v is an odd integer: none is past 2^53.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_math_pow_is_odd_dbl(
    double _v
)
{
    const double a = (_v < 0.0) ? -_v : _v;

    return (a < 9007199254740992.0) &&
           d_internal_math_pow_is_integer_dbl(a) &&
           !d_internal_math_pow_is_integer_dbl(a * 0.5);
}

// d_internal_math_pow_ln1_dbl
//   log x from _a in doubles, as a pair, for the first phase: E = e LN2H,
// exact (LN2H of 42 bits, |e| < 1100), and L_i's high part, then rh, each by
// Fast2Sum, exact, as log's first phase has them; -h^2/2, h rh rounded to a
// multiple of 2^-34, of at most 26 bits, so that its square is exact, joined
// by Fast2Sum, exact, b.high being 0, rh, or far past h^2/2; -g (rh + h)/2,
// g = rh - h, the rest of -rh^2/2; rh^3 Q(rh), Q log's polynomial less its
// first coefficient, -1/2, within 2^-54.5 rh^3 of log1p(rh) - rh + rh^2/2;
// and rl (1 - rh); the low parts summed, the small ones first, then rh^3 Q,
// so that only two roundings fall on it. Within @B1L@ of log x, relatively
// (proofs/pow_phases.py).
D_CONSTEXPR_CPP14_INLINE struct dj_math_dd
d_internal_math_pow_ln1_dbl(
    struct dj_internal_math_ln_arg_dbl _a
)
{
    // ln2's first 42 bits, and the rest rounded
    const double ln2h  = (3048493539143.0 / 4398046511104.0);
    const double ln2l1 = (544487923021427.0 / 9903520314283042199192993792.0);
    const double q1    = (3002399751580331.0 / 9007199254740992.0);
    const double q2    = (-2251799813685249.0 / 9007199254740992.0);
    const double q3    = (1801439850755957.0 / 9007199254740992.0);
    const double q4    = (-1501199875473557.0 / 9007199254740992.0);
    const double q5    = (5147075719469951.0 / 36028797018963968.0);
    const double q6    = (-2251860212703761.0 / 18014398509481984.0);
    const double e     = (double)_a.e;
    const double rh    = _a.rh;
    const double rl    = _a.rl;
    // 1.5 2^18: it rounds rh, below 2^-8, to a multiple of 2^-34
    const double s34   = 393216.0;
    const double h     = (rh + s34) - s34;
    const double g     = rh - h;
    const struct dj_math_dd a = d_math_dd_fast_two_sum(
        e * ln2h, d_internal_math_ln_t_dbl((3 * _a.i) + 1));
    const struct dj_math_dd b = d_math_dd_fast_two_sum(a.high, rh);
    const struct dj_math_dd c = d_math_dd_fast_two_sum(b.high,
                                                       (h * h) * -0.5);
    const double q     =
        q1 + (rh * (q2 + (rh * (q3 + (rh * (q4 + (rh * (q5 +
        (rh * q6)))))))));
    const double lower =
        ( (a.low + b.low) + (d_internal_math_ln_t_dbl((3 * _a.i) + 2) +
                             (e * ln2l1)) ) +
        ( (rl * (1.0 - rh)) + ((g * (rh + h)) * -0.5) );
    const double low   = (c.low + lower) + (((rh * rh) * rh) * q);

    return d_math_dd_fast_two_sum(c.high, low);
}

// d_internal_math_pow_exp_arg_dbl
//   _wh + _wl, |_wh| at most 746, _wl at most half _wh's last place,
// reduced as exp's argument is (section 3.2): k the integer nearest wh
// 128/ln2, |k| < 2^18; wh - k L1 exact, as exp's is; -k L2 + wl by Fast2Sum,
// exact, |k L2| past 2^-44 where k is not 0, and wl at most 2^-44; that high
// part joined to wh - k L1 by 2Sum, exact; the low parts summed and k L3
// taken away, below 2^-113.8 in all. |r1| < 0.00271, |r2| < 2^-61.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_arg_dbl
d_internal_math_pow_exp_arg_dbl(
    double _wh,
    double _wl
)
{
    // 128/ln2; ln2/128 = L1 + L2 + L3 but for 2^-136.9, as exp's
    const double invl  = (3248660424278399.0 / 17592186044416.0);
    const double l1    = (23816355775.0 / 4398046511104.0);
    const double l2    = (-30471825947.0 / 302231454903657293676544.0);
    const double l3    =
        (-7965308841953617.0 / 43556142965880123323311949751266331066368.0);
    // 1.5 2^52: added and taken away, it rounds |t| < 2^51 to an integer
    const double shift = 6755399441055744.0;
    const double t     = _wh * invl;
    const double k     = (t + shift) - shift;
    const int    kb    = (int)k + 262144;
    const struct dj_math_dd s = d_math_dd_fast_two_sum(-(k * l2), _wl);
    const struct dj_math_dd r = d_math_dd_two_sum(_wh - (k * l1), s.high);
    struct dj_internal_math_exp_arg_dbl result = { 0.0, 0, 0, 0.0, 0.0 };

    result.k  = k;
    result.j  = kb & 127;
    result.e  = (kb >> 7) - 2048;
    result.r1 = r.high;
    result.r2 = (r.low + s.low) - (k * l3);

    return result;
}

// dj_internal_math_pow_exact_dbl
//   struct: whether x^y is exact, or lies on a rounding midpoint, and if so
// its correct rounding.
struct dj_internal_math_pow_exact_dbl
{
    bool   exact;
    double value;
};

// d_internal_math_pow_round_exact_dbl
//   (_h + _l) 2^_e rounded correctly, ties to even, _h + _l exact and _h its
// rounding, _h in [1, 2^54): in the normal range _h 2^e, exact; past it
// +inf; below it the multiple of 2^-1074 nearest, z = (h + l) 2^(e + 1074)
// below 2^52, n0 the integer nearest zh, ties to even, exact by the shift,
// and zh - n0 by Sterbenz's lemma; l decides a tie of zh, and a tie of both
// stays at the even n0.
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_pow_round_exact_dbl(
    double _h,
    double _l,
    int    _e
)
{
    // 2^52
    const double shift = 4503599627370496.0;
    const struct dj_internal_math_ln_split_dbl b =
        d_internal_math_ln_split_dbl(_h);
    const int top = b.e + _e;

    if (top > 1023)
    {
        return d_internal_math_infinity_dbl();
    }

    if (top >= -1022)
    {
        // h 2^e in two steps, each within the normal range
        return (_h * d_internal_math_exp_pow2_dbl(-b.e)) *
               d_internal_math_exp_pow2_dbl(top);
    }

    if (top < -1076)
    {
        return 0.0;
    }

    {
        // 2^(e + 1074) = 2^(top + 1074) 2^-b.e, from 2^-2 to 2^51 by 2^-b.e
        const double scale =
            d_internal_math_exp_pow2_dbl(top + 1074) *
            d_internal_math_exp_pow2_dbl(-b.e);
        const double zh = _h * scale;
        const double zl = _l * scale;
        const double n0 = (zh + shift) - shift;
        const double d  = zh - n0;
        // z = n0 + d + zl: a tie of zh, d = +-1/2, goes by zl's sign, and
        // where zl is 0 too stays at n0, the even integer the shift chose
        const double n  = ( (d == 0.5) && (zl > 0.0) )
            ? (n0 + 1.0)
            : ( ( (d == -0.5) && (zl < 0.0) ) ? (n0 - 1.0) : n0 );

        // n 2^-1074, as 2^-1022 2^-52
        return (n * (1.0 / 4503599627370496.0)) *
               d_internal_math_exp_pow2_dbl(-1022);
    }
}

// d_internal_math_pow_exact_of_dbl
//   _ax^_y where it is exact or lies on a midpoint, _ax = _v 2^-_lift
// positive and finite, _v normal: x = m 2^e. For m = 1 a power of 2, exact
// where e y is an integer, 2^(e y), its product exact by Dekker's; past 1023
// +inf, and below -1074 +0, -1075 a tie that goes to the even, +0. For y = n
// 2^-k past 1, k at most 5 - the 2^k-th power of an odd number past 1 has
// more than 54 bits from k = 6 - k square roots, each exact or none is; then
// r = m 2^e, m^n = m^(n-1) m, each power below it exact, each with a bit
// more than the last, so that 35 steps at most are taken, the last exact as
// a pair. Below 1, y = n/2^k gives r^n with fewer bits than x, never on a
// midpoint; a negative y, 1/r^|n|, is exact only for a power of 2.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_pow_exact_dbl
d_internal_math_pow_exact_of_dbl(
    double _v,
    int    _lift,
    double _y
)
{
    struct dj_internal_math_pow_exact_dbl result = { false, 0.0 };
    const struct dj_internal_math_ln_split_dbl s =
        d_internal_math_ln_split_dbl(_v);
    const int e = s.e - _lift;

    if (s.m == 1.0)
    {
        const struct dj_math_dd p = d_math_dd_two_product((double)e, _y);

        if ( (p.low != 0.0) ||
             !d_internal_math_pow_is_integer_dbl(p.high) )
        {
            return result;
        }

        result.exact = true;
        result.value = (p.high > 1023.0)
            ? d_internal_math_infinity_dbl()
            : ( (p.high < -1074.0)
                    ? 0.0
                    : d_internal_math_pow_round_exact_dbl(1.0, 0.0,
                                                          (int)p.high) );

        return result;
    }

    if (_y > 1.0)
    {
        double root = _v;
        double n    = _y;
        int    k    = 0;
        int    re   = 0;
        double i    = 0.0;

        // y = n / 2^k, n an integer
        while ( (k < 5) &&
                !d_internal_math_pow_is_integer_dbl(n) )
        {
            n += n;
            ++k;
        }

        if (!d_internal_math_pow_is_integer_dbl(n))
        {
            return result;
        }

        // r = v^(1/2^k): k square roots, each exact or none is
        while (k > 0)
        {
            const double c = d_internal_math_sqrt_pure_dbl(root);
            const struct dj_math_dd square = d_math_dd_two_product(c, c);

            if ( (square.high != root) ||
                 (square.low != 0.0) )
            {
                return result;
            }

            root = c;
            --k;
        }

        {
            // r = m 2^re: m^n = m^(n-1) m, each power below it exact
            const struct dj_internal_math_ln_split_dbl r =
                d_internal_math_ln_split_dbl(root);
            double power = r.m;

            re = r.e;

            for (i = 1.0; i < n; i += 1.0)
            {
                const struct dj_math_dd p =
                    d_math_dd_two_product(power, r.m);

                if ((i + 1.0) >= n)
                {
                    // r^n 2^-lift y, as the root was taken of v: (m^n)
                    // 2^(re n - lift y)
                    const double ey = ((double)re * n) -
                                      ((double)_lift * _y);

                    result.exact = true;
                    result.value = (ey > 1100.0)
                        ? d_internal_math_infinity_dbl()
                        : ( (ey < -1200.0)
                                ? 0.0
                                : d_internal_math_pow_round_exact_dbl(
                                      p.high, p.low, (int)ey) );

                    return result;
                }

                if (p.low != 0.0)
                {
                    return result;
                }

                power = p.high;
            }
        }
    }

    return result;
}

// d_internal_math_pow_fixed_times_dbl
//   _l |_y| in fixed point, _l a value times 2^224 and _y finite, not 0, the
// product below 2^32: |y| = M 2^q, M an integer below 2^53 in four limbs of
// 16 bits, l M exactly in 20 limbs, then shifted by q, truncated where q is
// negative, below the exact product by less than 2^-224.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_fixed_dbl
d_internal_math_pow_fixed_times_dbl(
    struct dj_internal_math_exp_fixed_dbl _l,
    double                                _y
)
{
    const double a = (_y < 0.0) ? -_y : _y;
    const struct dj_internal_math_ln_split_dbl s =
        d_internal_math_ln_split_dbl(a);
    // M = m 2^52, an integer below 2^53, exact
    const double  big = s.m * 4503599627370496.0;
    const int     q   = s.e - 52;
    unsigned long m[4]       = { 0, 0, 0, 0 };
    unsigned long column[21] = { 0 };
    struct dj_internal_math_exp_fixed_dbl result = { { 0 } };
    double rest = big;
    int    i    = 0;
    int    j    = 0;

    for (i = 3; i >= 0; --i)
    {
        const double weight = d_internal_math_exp_pow2_dbl(16 * i);
        const unsigned long digit = (unsigned long)(rest / weight);

        m[i]  = digit;
        rest -= (double)digit * weight;
    }

    // each column takes four low and four high halves at most
    for (i = 0; i < 16; ++i)
    {
        for (j = 0; j < 4; ++j)
        {
            const unsigned long p = _l.limb[i] * m[j];

            column[i + j]     += p & 0xFFFFul;
            column[i + j + 1] += p >> 16;
        }
    }

    d_internal_math_exp_fixed_carry_dbl(column, 21);

    // bit t of the result is bit t - q of the product
    for (i = 0; i < 16; ++i)
    {
        unsigned long v = 0;

        for (j = 15; j >= 0; --j)
        {
            const int at = ((16 * i) + j) - q;
            const unsigned long bit = ( (at < 0) || (at >= (21 * 16)) )
                ? 0ul
                : ((column[at / 16] >> (at % 16)) & 1ul);

            v = (v << 1) | bit;
        }

        result.limb[i] = v;
    }

    return result;
}

// d_internal_math_pow_phase3_dbl
//   x^y from _a, _y and the exponential's argument _ea, k nearest w 128/ln2
// (the second phase's), in fixed point: |log x| as log's third phase has it,
// within 36.1 units of 2^-224; times |y|, w's size; w - k ln2/128, of the
// sign it has; exp's fixed point; rounded at 53 bits or at the least
// subnormal, as the exact value is: no rounding boundary other than the
// midpoints, settled before, is known to lie so close (the note above).
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_pow_phase3_dbl(
    struct dj_internal_math_ln_arg_dbl  _a,
    double                              _y,
    struct dj_internal_math_exp_arg_dbl _ea
)
{
    const struct dj_internal_math_ln_fixed_dbl l =
        d_internal_math_ln_fixed_of_dbl(_a);
    const struct dj_internal_math_exp_fixed_dbl w =
        d_internal_math_pow_fixed_times_dbl(l.value, _y);
    const bool negative = l.negative != (_y < 0.0);
    const struct dj_internal_math_exp_fixed_dbl c =
        d_internal_math_exp_ln2_times_dbl(_ea.k);
    const bool below = d_internal_math_exp_fixed_less_dbl(w, c);
    const struct dj_internal_math_exp_fixed_dbl r =
        below ? d_internal_math_exp_fixed_sub_dbl(c, w)
              : d_internal_math_exp_fixed_sub_dbl(w, c);

    return d_internal_math_exp_phase3_from_dbl(r, negative != below, _ea.j,
                                               _ea.e);
}

// d_internal_math_pow_slow_dbl
//   _ax^_y, _ax = _v 2^-_lift positive and finite, _v normal, 2^-64 <= |y|
// < 2^64, where the first phase does not decide: a midpoint settled
// exactly; then the second phase, log's pair times y in pairs, the
// exponential's pair, w past 710 +inf and below -746 +0, between them
// rounded where (1 + |w|) 2^-100 allows, into the subnormals and +inf; and
// the third. Out of line, so that pow_pure's common path, inlined into its
// callers, keeps the small frame the first phase needs.
D_MATH_FN_COLD double
d_internal_math_pow_slow_dbl(
    double _v,
    int    _lift,
    double _y
)
{
    const struct dj_internal_math_pow_exact_dbl exact =
        d_internal_math_pow_exact_of_dbl(_v, _lift, _y);

    if (exact.exact)
    {
        return exact.value;
    }

    {
        const struct dj_internal_math_ln_arg_dbl a =
            d_internal_math_ln_arg_of_dbl(_v, -_lift);
        const struct dj_math_dd w =
            d_math_dd_mul_d(d_internal_math_ln_pair2_dbl(a), _y);
        const double size = (w.high < 0.0) ? -w.high : w.high;

        if (w.high > 710.0)
        {
            return d_internal_math_infinity_dbl();
        }

        if (w.high < -746.0)
        {
            return 0.0;
        }

        {
            const struct dj_internal_math_exp_arg_dbl ea =
                d_internal_math_pow_exp_arg_dbl(w.high, w.low);
            const struct dj_math_dd p = d_internal_math_exp_pair2_dbl(ea);
            const struct dj_internal_math_exp_result_dbl two =
                d_internal_math_exp_decide_dbl(
                    p.high, p.low,
                    (1.0 + size) * (1.0 / 1267650600228229401496703205376.0),
                    ea.e);

            return two.decided ? two.value
                               : d_internal_math_pow_phase3_dbl(a, _y, ea);
        }
    }
}

// d_internal_math_pow_of_dbl
//   _ax^_y, _ax = _v 2^-_lift positive and finite, _v normal, 2^-64 <= |y|
// < 2^64: the first phase, log x in doubles as a pair, times y in pairs, w;
// where |w| <= 708, e^w by exp's first phase, its bound 2^-63 of the result
// and |w| 2^-68 more, the result normal and finite; w past 710 +inf, and
// below -746 +0, w being within 2^-68 of y log x; else, and where the first
// phase does not decide, the slow phases.
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_pow_of_dbl(
    double _v,
    int    _lift,
    double _y
)
{
    // 2^-68
    const double room_w = (1.0 / 295147905179352825856.0);
    const struct dj_math_dd l =
        d_internal_math_pow_ln1_dbl(d_internal_math_ln_arg_of_dbl(_v, -_lift));
    const struct dj_math_dd p = d_math_dd_two_product(_y, l.high);
    const struct dj_math_dd w =
        d_math_dd_fast_two_sum(p.high, p.low + (_y * l.low));
    const double size = (w.high < 0.0) ? -w.high : w.high;

    if (size <= 708.0)
    {
        const struct dj_internal_math_exp_arg_dbl ea =
            d_internal_math_pow_exp_arg_dbl(w.high, w.low);
        const struct dj_internal_math_exp_estimate_dbl one =
            d_internal_math_exp_estimate_of_dbl(ea);
        const double err  = one.err + ((one.high * size) * room_w);
        const double low  = one.high + (one.low - err);
        const double high = one.high + (one.low + err);

        if (low == high)
        {
            return low * d_internal_math_exp_pow2_dbl(ea.e);
        }
    }

    if (w.high > 710.0)
    {
        return d_internal_math_infinity_dbl();
    }

    if (w.high < -746.0)
    {
        return 0.0;
    }

    return d_internal_math_pow_slow_dbl(_v, _lift, _y);
}
#endif  // !D_MATH_DBL_EVAL_WIDE
"""

POW_D_PURE = r"""
D_CONSTEXPR_CPP14_INLINE double
d_math_pow_c_dbl(
    double _x,
    double _y
)
{
#if D_MATH_DBL_EVAL_WIDE
@OLD_BODY@
#else
    // 2^-64 and 2^64: |y| between them, the common path's
    const double least = (1.0 / 18446744073709551616.0);
    const double large = 18446744073709551616.0;
    // 2^64, by which a subnormal is lifted into the normal range: a
    // multiple of 2^5, so that a 2^k-th power, k at most 5, stays one
    const double lift  = 18446744073709551616.0;
    const double ay    = (_y < 0.0) ? -_y : _y;

    // the common path: x positive, normal and finite, |y| in [2^-64, 2^64)
    if ( d_internal_math_ln_normal_dbl(_x) &&
         (ay >= least) && (ay < large) )
    {
        return d_internal_math_pow_of_dbl(_x, 0, _y);
    }

    // x^+-0 = 1 and 1^y = 1, NaN or not
    if ( (_y == 0.0) ||
         (_x == 1.0) )
    {
        return 1.0;
    }

    // NaN otherwise gives NaN: the argument itself, as atan2_pure's
    if (_x != _x)
    {
        return _x;
    }

    if (_y != _y)
    {
        return _y;
    }

    {
        const bool   odd = d_internal_math_pow_is_odd_dbl(_y);
        const double inf = d_internal_math_infinity_dbl();
        const double ax  = (_x < 0.0) ? -_x : _x;
        double       r   = 0.0;

        // the zeros: +-inf by a negative y and +-0 by a positive one, the
        // sign kept only by an odd y
        if (_x == 0.0)
        {
            const bool minus = odd && d_internal_math_negative_dbl(_x);

            if (_y < 0.0)
            {
                return minus ? -inf : inf;
            }

            return minus ? -0.0 : 0.0;
        }

        // y infinite: 1 for |x| = 1, else +0 or +inf as |x|^y tends
        if (ay > DBL_MAX)
        {
            if (ax == 1.0)
            {
                return 1.0;
            }

            return ((ax < 1.0) == (_y > 0.0)) ? 0.0 : inf;
        }

        // x infinite: +0 by a negative y and +inf by a positive one, -inf's
        // sign kept only by an odd y
        if (ax > DBL_MAX)
        {
            const bool minus = odd && (_x < 0.0);

            if (_y < 0.0)
            {
                return minus ? -0.0 : 0.0;
            }

            return minus ? -inf : inf;
        }

        // a negative x has a power only for an integer y
        if ( (_x < 0.0) &&
             !d_internal_math_pow_is_integer_dbl(_y) )
        {
            return d_internal_math_nan_dbl();
        }

        if (ax == 1.0)
        {
            // (-1)^y, y an integer
            r = 1.0;
        }
        else if (ay < least)
        {
            // |w| = |y log x| below 2^-54.4: x^y within 2^-54.4 of 1, so
            // that it rounds to 1
            r = 1.0;
        }
        else if (ay >= large)
        {
            // |w| past 2^11: +0 or +inf as |x|^y tends
            r = ((ax < 1.0) == (_y > 0.0)) ? 0.0 : inf;
        }
        else if (ax < DBL_MIN)
        {
            r = d_internal_math_pow_of_dbl(ax * lift, 64, _y);
        }
        else
        {
            r = d_internal_math_pow_of_dbl(ax, 0, _y);
        }

        return ( (_x < 0.0) && odd ) ? -r : r;
    }
#endif  // D_MATH_DBL_EVAL_WIDE
}

D_INLINE double
d_math_pow_dbl(
    double _x,
    double _y
)
{
@POW_LIB@
}
"""

POW_D_LIB_OURS = """#if !D_MATH_DBL_EVAL_WIDE
    return d_math_pow_c_dbl(_x, _y);
#elif defined(__cplusplus)
    return std::pow(_x, _y);
#else
    return pow(_x, _y);
#endif  // !D_MATH_DBL_EVAL_WIDE"""

POW_D_LIB_LIBRARY = """#ifdef __cplusplus
    return std::pow(_x, _y);
#else
    return pow(_x, _y);
#endif"""

# the bounds proofs/pow_phases.py proves
POW_D_BOUNDS = {"p1l": "2^-68.27", "p3w": "36.1 |y| + 1",
                "p3": "2^-197.8", "p3y": "2^-155.2", "p3e": "2^-39.3"}


def pow_d_section(old):
    """the double family's section 3.3 (S638), the old section's body kept
    where double is evaluated wider."""
    start = "d_math_pow_c_dbl(\n    double _x,\n    double _y\n)\n{\n"
    a = old.index(start) + len(start)
    b = old.index("\n}\n\nD_INLINE double\nd_math_pow_dbl(")
    body = old[a:b]
    head = POW_D_HEAD
    plain = ("pow is pow_pure (ruling 12, S640), but where double is "
             "evaluated wider, where it is the C library's."
             if POW_D_PLAIN_OURS else "pow is the C library's.")
    head = head.replace("@PLAIN_TEXT@", plain)
    head = head.replace("@B1L@", POW_D_BOUNDS["p1l"])
    head = head.replace("@B3W@", POW_D_BOUNDS["p3w"])
    head = head.replace("@B3@", POW_D_BOUNDS["p3"])
    head = head.replace("@B3Y@", POW_D_BOUNDS["p3y"])
    head = head.replace("@B3E@", POW_D_BOUNDS["p3e"])
    lines = head.rstrip("\n").split("\n")
    words = " ".join(l[3:] for l in lines[2:])
    head = "\n".join(lines[:2] + ["// " + l for l in textwrap.wrap(
        words, width=76, break_on_hyphens=False, break_long_words=False)])
    kernels = POW_D_KERNELS.replace("@B1L@", POW_D_BOUNDS["p1l"])
    pure = POW_D_PURE.replace("@OLD_BODY@", body)
    pure = pure.replace("@POW_LIB@", POW_D_LIB_OURS if POW_D_PLAIN_OURS
                        else POW_D_LIB_LIBRARY)
    text = head + "\n" + kernels + pure
    assert "@" not in text, [l for l in text.splitlines() if "@" in l]
    return text + "\n"


def pow_d_swap(text):
    """the double family's text with its pow replaced (S638)."""
    a = text.index("// 3.3    Power\n")
    b = text.index("// 3.4    Hypotenuse\n")
    return text[:a] + pow_d_section(text[a:b]) + text[b:]
