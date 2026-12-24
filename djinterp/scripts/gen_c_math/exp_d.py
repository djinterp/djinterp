"""gen_c_math.exp_d - the text of exp_d.h (S439).

One module of scripts/gen_c_math_float.py, which runs them all; see it."""


# -----------------------------------------------------------------------------
# exponential.h: the double family's exponential, correctly rounded on doubles
# and pairs of doubles (chunk 51, S416)
# -----------------------------------------------------------------------------
# The constants are computed here with integers alone; the polynomials'
# coefficients are Sollya's (chunk 51's record, proofs/exp_poly.sollya), and
# their error bounds and the three phases' are proven there (proofs/).

EXP_D_BITS = 400


def exp_d_ln2_fixed():
    """ln 2 times 2^EXP_D_BITS, rounded down: the sum of 1/(k 2^k)."""
    one = 1 << EXP_D_BITS
    total, k, term = 0, 1, one // 2
    while term:
        total += term // k
        k += 1
        term //= 2
    return total


def exp_d_pow2_fixed(j):
    """2^(j/128) times 2^EXP_D_BITS, from below: 2's seventh square root by
    repeated integer square roots, then its j-th power."""
    import math
    one = 1 << EXP_D_BITS
    root = 2 * one
    for _ in range(7):
        root = math.isqrt(root << EXP_D_BITS)
    value = one
    for _ in range(j):
        value = (value * root) >> EXP_D_BITS
    return value


def exp_d_round(num, den, bits=53):
    """num / den (den > 0) rounded to bits significant bits, ties to even,
    as (m, e) with value m 2^e, m odd or 0."""
    from fractions import Fraction
    q = Fraction(num, den)
    if q == 0:
        return 0, 0
    sign = -1 if q < 0 else 1
    a = abs(q)
    e = a.numerator.bit_length() - a.denominator.bit_length()
    if Fraction(2) ** e > a:
        e -= 1
    if Fraction(2) ** (e + 1) <= a:
        e += 1
    scale = bits - 1 - e
    m = a * Fraction(2) ** scale
    n = m.numerator // m.denominator
    rest = m - n
    if rest > Fraction(1, 2) or (rest == Fraction(1, 2) and n % 2 == 1):
        n += 1
    while n and n % 2 == 0:
        n //= 2
        scale -= 1
    return sign * n, -scale


def exp_d_literal(m, e):
    """m 2^e, exact as written: an integer, or an integer over a power of 2,
    each a double exactly."""
    if m == 0:
        return "0.0"
    if e >= 0:
        return "%d.0" % (m << e)
    return "(%d.0 / %d.0)" % (m, 1 << -e)


def exp_d_hex_literal(h):
    """a C99 hexadecimal literal's value (Sollya's), as exp_d_literal."""
    from fractions import Fraction
    q = Fraction(float.fromhex(h))
    m, e = exp_d_round(q.numerator, q.denominator)
    assert Fraction(m) * Fraction(2) ** e == q
    return exp_d_literal(m, e)


def exp_d_constants():
    """the reduction's constants and the table, as literals."""
    from fractions import Fraction
    one = 1 << EXP_D_BITS
    ln2 = exp_d_ln2_fixed()
    # 128/ln2 rounded; ln2/128 as L1 + L2 + L3, L1 and L2 of 35 bits
    invl = exp_d_round(128 * one, ln2)
    L = Fraction(ln2, 128 * one)
    m1, e1 = exp_d_round(L.numerator, L.denominator, 35)
    L1 = Fraction(m1) * Fraction(2) ** e1
    m2, e2 = exp_d_round((L - L1).numerator, (L - L1).denominator, 35)
    L2 = Fraction(m2) * Fraction(2) ** e2
    m3, e3 = exp_d_round((L - L1 - L2).numerator, (L - L1 - L2).denominator)
    # exp_fast's second part: ln2/128 - L1 rounded to double (chunk 65)
    mf, ef = exp_d_round((L - L1).numerator, (L - L1).denominator)
    consts = {
        "INVL": exp_d_literal(*invl),
        "L1": exp_d_literal(m1, e1),
        "L2": exp_d_literal(m2, e2),
        "L3": exp_d_literal(m3, e3),
        "L2F": exp_d_literal(mf, ef),
    }
    rows = []
    for j in range(128):
        t = Fraction(exp_d_pow2_fixed(j), one)
        mh, eh = exp_d_round(t.numerator, t.denominator)
        hi = Fraction(mh) * Fraction(2) ** eh
        ml, el = exp_d_round((t - hi).numerator, (t - hi).denominator)
        # hi rounded to a multiple of 2^-25, ties to even, as phase 1's
        # shifter rounds it (S489), and the exact rest
        u = hi * 2 ** 25
        n = u.numerator // u.denominator
        rest = u - n
        if rest > Fraction(1, 2) or (rest == Fraction(1, 2) and n % 2 == 1):
            n += 1
        t1 = Fraction(n, 2 ** 25)
        t2 = hi - t1
        m1t, e1t = exp_d_round(t1.numerator, t1.denominator)
        m2t, e2t = exp_d_round(t2.numerator, t2.denominator)
        assert Fraction(m1t) * Fraction(2) ** e1t == t1
        assert Fraction(m2t) * Fraction(2) ** e2t == t2
        rows.append((exp_d_literal(mh, eh), exp_d_literal(ml, el),
                     exp_d_literal(m1t, e1t), exp_d_literal(m2t, e2t)))
    return consts, rows


def exp_d_phase3_digits():
    """ln2/128 times 2^240 and 2^(j/128) times 2^224, rounded down, as hex
    digit strings of 60 and 57 digits."""
    ln2 = exp_d_ln2_fixed()
    l240 = (ln2 >> 7) >> (EXP_D_BITS - 240)
    t224 = "".join("%057x" % (exp_d_pow2_fixed(j) >> (EXP_D_BITS - 224))
                   for j in range(128))
    return "%060x" % l240, t224


# Sollya's coefficients (proofs/exp_poly.out)
EXP_D_P1 = ["0x1.fffffffffff57p-2", "0x1.55555555555e5p-3",
            "0x1.55555acfaad08p-5", "0x1.1111121e834dp-7"]
EXP_D_P2 = [("0x1.5555555555555p-3", "0x1.5555557ae255ep-57"),
            ("0x1.5555555555555p-5", "0x1.5555c7d4cefc4p-59"),
            ("0x1.1111111111111p-7", None), ("0x1.6c16c16c16bdbp-10", None),
            ("0x1.a01a01a169c75p-13", None), ("0x1.a01a0583a101dp-16", None),
            ("0x1.7171fb5e0981ep-19", None)]


def exp_d_table_macro(rows):
    """the table of 2^(j/128) as a macro's initializer, one value a line, four
    to a row: the pair, then the high part's split."""
    out = ["#define D_INTERNAL_MATH_EXP_TABLE_DBL" + " " * 44 + "\\",
           "    {" + " " * 74 + "\\"]
    for j, row in enumerate(rows):
        for k, v in enumerate(row):
            last = (j == 127 and k == len(row) - 1)
            text = "        " + v + ("" if last else ",")
            out.append(text + " " * (79 - len(text)) + "\\")
    out.append("    }")
    return "\n".join(out)


def exp_d_digits_literal(name, digits, per=64):
    """a digit string as a C string literal over lines."""
    lines = []
    for i in range(0, len(digits), per):
        lines.append('    "' + digits[i:i + per] + '"')
    return lines

EXP_D_SECTION = r"""// 3.2    Exponential
//------------------------------------------------------------------------------
// exp_c is the exponential correctly rounded, in double arithmetic alone -
// no long double and no C library - and a constant expression from C++14
// (S416). x is reduced to (128 e + j) ln2/128 + r, 128 e + j the integer
// nearest x 128/ln2 and |r| < 0.00271, ln2/128 in three parts whose first two
// products by that integer are exact; then exp(x) = 2^e 2^(j/128) e^r, with
// 2^(j/128) from a table of 128 pairs of doubles, each high part beside its
// split as the first phase takes it. Three phases follow, each
// with a bound proven in chunk 51's record (proofs/), each giving its result
// where the interval its bound allows rounds one way, as Ziv's method has
// it: phase 1, in doubles, within 2^-63.5 of the exponential, relatively,
// answers some 99.8% of arguments; phase 2, in pairs of doubles (dd.h),
// within 2^-101.2; phase 3, in fixed point of 256 bits, within 2^-218.3,
// far closer than a double's exponential is known to come to a rounding
// boundary - the hardest case known, Lefevre and Muller's x =
// 0x1.9e9cbbfd6080bp-31, lies 2^-58.6 of an ulp from one. A result below
// the least normal is rounded to the subnormals at each phase's test. The
// bounds hold whether or not the compiler fuses a multiply and an add
// (math_common.h, section 5). NaN is its own exponential; past the last
// finite result, 709.78, the result is +inf, and below -745.13, +0. Where
// double is evaluated wider than double, a 32-bit x87, exp_c refuses to
// compile: build with -msse2 -mfpmath=sse (math_common.h,
// D_MATH_DBL_REFUSE).
//   exp's library body is exp_c, as the owner's ruling 12 makes a double
// function ours once its correctly rounded body is within about twice the C
// library's time (S478): every call is correctly rounded, the same bits on
// every platform and at compile time, but where D_CFG_MATH_LIBRARY is 1.
// Where double is evaluated wider than double, the library body is the C
// library's, so that the name builds everywhere (S479).
//   exp_c's common path, x from 2^-53 to 708 in size and its first phase
// deciding, is inlined into each caller and kept small: the two later phases
// are out of line (math_common.h's D_MATH_FN_COLD), the table holds each
// high part's split, and there the result is normal and below 2^1022, so the
// first phase's rounding needs no test of the subnormals or of overflow
// (S489). The bits are those of the three phases as above, at every x.
//   exp_fast is e^x within 0.511 of an ulp, at the C library's time: x
// reduced with ln2/128 in two parts, e^r - 1 by the first phase's
// polynomial, r + r^2 (c2 + r c3) + r^4 (c4 + r c5), then T (1 + that) from
// the table's pair, rounded once; the bound proven by Gappa whether or not
// the compiler fuses a multiply and an add (chunk 65's record, proofs/).
// Outside 2^-53 < |x| <= 708 it is exp_c, and where double is evaluated
// wider than double, the C library's exp (S490). It is the C library's exp
// too where cfg_exponential.h's D_CFG_MATH_EXP_FAST says so, for the build;
// d_math_exp_fast_with_dbl takes either form call by call, at run time, as
// its argument names it (S505, S506).

@TABLE@

#ifdef __cplusplus
// dj_internal_math_exp_table_dbl
//   struct: the table as a template's static member, so that every
// translation unit shares one copy and a constant evaluation can read it.
template <int Unused>
struct dj_internal_math_exp_table_dbl
{
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    static constexpr double value[512] = D_INTERNAL_MATH_EXP_TABLE_DBL;
#else
    static const double value[512];
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
};

#if !D_ENV_LANG_IS_CPP11_OR_HIGHER
template <int Unused>
const double dj_internal_math_exp_table_dbl<Unused>::value[512] =
    D_INTERNAL_MATH_EXP_TABLE_DBL;
#elif !D_ENV_LANG_IS_CPP17_OR_HIGHER
template <int Unused>
constexpr double dj_internal_math_exp_table_dbl<Unused>::value[512];
#endif
#endif  // __cplusplus

// d_internal_math_exp_t_dbl
//   the table's _index-th value: 2^(j/128)'s high part at 4 j, its low part
// at 4 j + 1, the high part rounded to a multiple of 2^-25 at 4 j + 2, and the
// rest of the high part at 4 j + 3, each exact as written. In C a function's
// own table, so that a translation unit that never reaches it holds none.
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_exp_t_dbl(
    int _index
)
{
#ifdef __cplusplus
    return dj_internal_math_exp_table_dbl<0>::value[_index];
#else
    static const double table[512] = D_INTERNAL_MATH_EXP_TABLE_DBL;

    return table[_index];
#endif  // __cplusplus
}

// d_internal_math_exp_pow2_dbl
//   2^_e for _e from -1022 to 1023, exact: from its bits where the language
// can read a double's - a union in C, gcc's and clang's __builtin_bit_cast
// in C++, a constant expression there - and by float_order.h's squarings
// elsewhere.
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_exp_pow2_dbl(
    int _e
)
{
#if ( !defined(__cplusplus) && defined(UINT64_MAX) )
    union
    {
        uint64_t bits;
        double   value;
    } v = { 0 };

    v.bits = ((uint64_t)(_e + 1023)) << 52;

    return v.value;
#elif ( defined(__cplusplus) && defined(UINT64_MAX) &&                         \
        defined(D_INTERNAL_MATH_HAS_BIT_CAST) )
    return __builtin_bit_cast(double, ((uint64_t)(_e + 1023)) << 52);
#else
    return d_internal_math_pow2_dbl(_e);
#endif
}

// dj_internal_math_exp_arg_dbl
//   struct: x reduced: x = (128 e + j) ln2/128 + r1 + r2, but for less than
// 2^-113.9; |r1| < 0.00271, |r2| < 2^-61.
struct dj_internal_math_exp_arg_dbl
{
    double k;   // 128 e + j
    int    e;
    int    j;   // 0 to 127
    double r1;
    double r2;
};

// dj_internal_math_exp_result_dbl
//   struct: a phase's answer: decided, and the correctly rounded value, or
// not decided.
struct dj_internal_math_exp_result_dbl
{
    bool   decided;
    double value;
};

// d_internal_math_exp_arg_of_dbl
//   _x, |_x| at most 745.14, reduced. k is the integer nearest t = x 128/ln2,
// t rounded or not (fused), so |k| < 2^18; x - k L1 is exact, a multiple of
// x's ulp below 2^-8 where k is not 0, and x where it is; k L1 and k L2 are
// exact, L1 and L2 of 35 bits; so x - k L1 - k L2 is exactly r1 + r2's first
// form, and k L3 adds below 2^-114. j and e are k's remainder and quotient
// by 128, taken from k + 2^18, which is positive.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_arg_dbl
d_internal_math_exp_arg_of_dbl(
    double _x
)
{
    // 128/ln2; ln2/128 = L1 + L2 + L3 but for 2^-136.9
    const double invl  = @INVL@;
    const double l1    = @L1@;
    const double l2    = @L2@;
    const double l3    =
        @L3@;
    // 1.5 2^52: added and taken away, it rounds |t| < 2^51 to an integer
    const double shift = 6755399441055744.0;
    const double t     = _x * invl;
    const double k     = (t + shift) - shift;
    const int    kb    = (int)k + 262144;
    const struct dj_math_dd r = d_math_dd_two_sum(_x - (k * l1), -(k * l2));
    struct dj_internal_math_exp_arg_dbl result = { 0.0, 0, 0, 0.0, 0.0 };

    result.k  = k;
    result.j  = kb & 127;
    result.e  = (kb >> 7) - 2048;
    result.r1 = r.high;
    result.r2 = r.low - (k * l3);

    return result;
}

// d_internal_math_exp_times_pow2_dbl
//   _y 2^_e, exact, where the result is normal: _e from -1022 to 1024, 1024
// only where _y < 1.
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_exp_times_pow2_dbl(
    double _y,
    int    _e
)
{
    return (_e > 1023)
        ? ((_y * 2.0) * d_internal_math_exp_pow2_dbl(_e - 1))
        : (_y * d_internal_math_exp_pow2_dbl(_e));
}

// d_internal_math_exp_side_dbl
//   where _d lies against -1/2 and 1/2: -1 below, 1 above, 0 between, 2 at
// either.
D_CONSTEXPR_CPP14_INLINE int
d_internal_math_exp_side_dbl(
    double _d
)
{
    if ( (_d == 0.5) || (_d == -0.5) )
    {
        return 2;
    }

    return (_d > 0.5) ? 1 : ((_d < -0.5) ? -1 : 0);
}

// d_internal_math_exp_subnormal_dbl
//   (_yh + _yl) 2^_e rounded to a multiple of the least subnormal, 2^-1074,
// where that is the rounding - the result below 2^-1021 - and the exact
// value is within _err of _yh + _yl, |_yl| < |_yh|: decided where both ends
// of the interval round alike. The pair is first normalized, exactly, by
// Fast2Sum; z = y 2^(e + 1074), below 2^52, is scaled exactly; n0, the
// integer nearest zh, is exact by the shift, and zh - n0 by Sterbenz's
// lemma.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_result_dbl
d_internal_math_exp_subnormal_dbl(
    double _yh,
    double _yl,
    double _err,
    int    _e
)
{
    // 2^52
    const double shift = 4503599627370496.0;
    // 2^-1074, the least subnormal, as 2^-1022 2^-52
    const double least = d_internal_math_exp_pow2_dbl(-1022) *
                         (1.0 / 4503599627370496.0);
    const double scale = d_internal_math_exp_pow2_dbl(_e + 1074);
    const struct dj_math_dd y = d_math_dd_fast_two_sum(_yh, _yl);
    const double zh    = y.high * scale;
    const double zl    = y.low * scale;
    const double ez    = _err * scale;
    const double n0    = (zh + shift) - shift;
    const double d0    = zh - n0;
    const int    lo    = d_internal_math_exp_side_dbl(d0 + (zl - ez));
    const int    hi    = d_internal_math_exp_side_dbl(d0 + (zl + ez));
    struct dj_internal_math_exp_result_dbl result = { false, 0.0 };

    if ( (lo == hi) && (lo != 2) )
    {
        result.decided = true;
        result.value   = (n0 + (double)lo) * least;
    }

    return result;
}

// d_internal_math_exp_decide_dbl
//   (_yh + _yl) 2^_e rounded once, where the exact value is within _err of
// _yh + _yl, _yh in [0.99, 2.01]: decided where both ends of the interval
// round alike, in the normal range directly and below it by
// d_internal_math_exp_sub.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_result_dbl
d_internal_math_exp_decide_dbl(
    double _yh,
    double _yl,
    double _err,
    int    _e
)
{
    struct dj_internal_math_exp_result_dbl result = { false, 0.0 };
    const double low  = _yh + (_yl - _err);
    const double high = _yh + (_yl + _err);

    // below 2^-1022, or within an ulp of it: the subnormals' rounding
    if ( (_e < -1022) || ( (_e == -1022) && (low < 1.0) ) )
    {
        return d_internal_math_exp_subnormal_dbl(_yh, _yl, _err, _e);
    }

    if (low == high)
    {
        result.decided = true;
        result.value   = d_internal_math_exp_times_pow2_dbl(low, _e);
    }

    return result;
}

// dj_internal_math_exp_estimate_dbl
//   struct: the first phase's pair, high + low, and the bound err on its
// distance from exp(x) 2^-e.
struct dj_internal_math_exp_estimate_dbl
{
    double high;
    double low;
    double err;
};

// d_internal_math_exp_estimate_of_dbl
//   exp(x) 2^-e from _a in doubles: e^r1 - 1 - r1 = r1^2 q(r1), q of degree 3
// (Sollya's), within 2^-63.66; T r1 split so that its high product, 26 bits
// by 27, is exact, T's split read from the table; T + T r1 taken exactly by
// Fast2Sum. Within 2^-63.5 of exp(x), relatively (proofs/exp_phase1.g): err
// is 2^-63 times the result's high part. Where k is 0, T is 1 and the bound
// shrinks with x^2: 2^-46 z + 2^-52 (|lo| + |b|) (proofs/exp_phase1_n0.g).
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_estimate_dbl
d_internal_math_exp_estimate_of_dbl(
    struct dj_internal_math_exp_arg_dbl _a
)
{
    const double c2  = @C2@;
    const double c3  = @C3@;
    const double c4  = @C4@;
    const double c5  = @C5@;
    // 1.5 2^17: it rounds r1 to a multiple of 2^-35
    const double s35 = 196608.0;
    const double thi = d_internal_math_exp_t_dbl(4 * _a.j);
    const double tlo = d_internal_math_exp_t_dbl((4 * _a.j) + 1);
    const double t1  = d_internal_math_exp_t_dbl((4 * _a.j) + 2);
    const double t2  = d_internal_math_exp_t_dbl((4 * _a.j) + 3);
    const double r1  = _a.r1;
    const double z   = r1 * r1;
    const double q   = c2 + (r1 * (c3 + (r1 * (c4 + (r1 * c5)))));
    const double pq  = z * q;
    const double rh  = (r1 + s35) - s35;
    const double rl  = r1 - rh;
    const double b   = ( (t2 * rh) + (thi * ((rl + _a.r2) + pq)) ) +
                       (tlo * (1.0 + r1));
    const struct dj_math_dd h = d_math_dd_fast_two_sum(thi, t1 * rh);
    const double lo  = h.low + b;
    struct dj_internal_math_exp_estimate_dbl result = { 0.0, 0.0, 0.0 };

    result.high = h.high;
    result.low  = lo;
    result.err  = (_a.k != 0.0)
        ? (h.high * (1.0 / 9223372036854775808.0))
        : ( (z * (1.0 / 70368744177664.0)) +
            ( (((lo < 0.0) ? -lo : lo) + ((b < 0.0) ? -b : b)) *
              (1.0 / 4503599627370496.0) ) );

    return result;
}

// d_internal_math_exp_phase1_dbl
//   exp(x) from _a in doubles: the estimate, rounded where its bound allows,
// in the normal range or the subnormals'.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_result_dbl
d_internal_math_exp_phase1_dbl(
    struct dj_internal_math_exp_arg_dbl _a
)
{
    const struct dj_internal_math_exp_estimate_dbl one =
        d_internal_math_exp_estimate_of_dbl(_a);

    return d_internal_math_exp_decide_dbl(one.high, one.low, one.err, _a.e);
}

// d_internal_math_exp_er2_dbl
//   e^r - 1 from _a in pairs of doubles: r = rH + rL exactly; e^rH - 1 by the
// polynomial rH + rH^2/2 + rH^3 P(rH), P of degree 6 (Sollya's), within
// 2^-110.3, its tail in doubles and its first coefficients as pairs; then
// + rL (1 + E). Exp's second phase takes T (1 + it), and expm1's its own
// sum (S634).
D_CONSTEXPR_CPP14_INLINE struct dj_math_dd
d_internal_math_exp_er2_dbl(
    struct dj_internal_math_exp_arg_dbl _a
)
{
    const struct dj_math_dd a3 = {
        @A3H@,
        @A3L@
    };
    const struct dj_math_dd a4 = {
        @A4H@,
        @A4L@
    };
    const double a5 = @A5@;
    const double a6 = @A6@;
    const double a7 = @A7@;
    const double a8 = @A8@;
    const double a9 = @A9@;
    const struct dj_math_dd r  = d_math_dd_two_sum(_a.r1, _a.r2);
    const double            rh = r.high;
    const double            tt =
        a5 + (rh * (a6 + (rh * (a7 + (rh * (a8 + (rh * a9)))))));
    // P = a3 + rH (a4 + rH tt), then Q = 1/2 + rH P, E = rH + rH^2 Q
    const struct dj_math_dd w  =
        d_math_dd_add(a4, d_math_dd_mul_d(d_math_dd_of(tt), rh));
    const struct dj_math_dd p  = d_math_dd_add(a3, d_math_dd_mul_d(w, rh));
    const struct dj_math_dd q  = d_math_dd_add_d(d_math_dd_mul_d(p, rh), 0.5);
    const struct dj_math_dd e  =
        d_math_dd_add_d(d_math_dd_mul(d_math_dd_two_product(rh, rh), q), rh);

    // + rL (1 + E)
    return d_math_dd_add_d(e, r.low + (r.low * e.high));
}

// d_internal_math_exp_pair2_dbl
//   exp(x) 2^-e from _a in pairs of doubles: T (1 + E), E exp_er2's. Within
// 2^-101.2 of exp(x) 2^-e, absolutely, the result in [0.99, 2.01]
// (proofs/exp_phase2.g): tested against 2^-100. The second phase rounds it;
// stumpff.h's first phase takes it as it is (S607).
D_CONSTEXPR_CPP14_INLINE struct dj_math_dd
d_internal_math_exp_pair2_dbl(
    struct dj_internal_math_exp_arg_dbl _a
)
{
    const struct dj_math_dd t = { d_internal_math_exp_t_dbl(4 * _a.j),
                                  d_internal_math_exp_t_dbl((4 * _a.j) + 1) };

    return d_math_dd_add(t,
                         d_math_dd_mul(t, d_internal_math_exp_er2_dbl(_a)));
}

// d_internal_math_exp_phase2_dbl
//   exp(x) from _a in pairs of doubles, exp_pair2's pair rounded where its
// bound, 2^-100 of it, allows.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_result_dbl
d_internal_math_exp_phase2_dbl(
    struct dj_internal_math_exp_arg_dbl _a
)
{
    const struct dj_math_dd y = d_internal_math_exp_pair2_dbl(_a);

    return d_internal_math_exp_decide_dbl(y.high, y.low,
                                      1.0 / 1267650600228229401496703205376.0,
                                      _a.e);
}
"""

EXP_D_SECTION_3 = r"""
// The third phase computes in fixed point, exactly but for truncations it
// counts: a value is the integer of 16 limbs of 16 bits, limb i of weight
// 2^(16 i), times 2^-224 - limbs of 16 bits, so that two multiply into an
// unsigned long, which every language level has, and which holds a column's
// sum. ln2/128 is held to 240 bits, 2^(j/128) to 224, as digits (below);
// x - k ln2/128 is then within 3.1 units of 2^-224 of r, e^r's series is
// summed until its terms vanish, each truncation counted, and the table
// value multiplies it: within 51.4 units of 2^-224 of the exact value, on
// either side, which is less than 2^-218.3 of it (proofs/exp_phase3.py).
// That is far below the 2^-110.6 by which the hardest known argument's
// exponential misses a rounding boundary, relatively, so the computed value
// rounds as the exact one does.

// D_INTERNAL_MATH_EXP_DIGITS_A_DBL, D_INTERNAL_MATH_EXP_DIGITS_B_DBL
//   the third phase's digits, in hexadecimal: ln2/128 times 2^240, rounded
// down, in 60 digits, then for j from 0 to 127 2^(j/128) times 2^224, rounded
// down, in 57 digits each; the first 3,708 digits, to j = 63, in the first
// literal, the rest in the second, each within C99's 4,095 characters. String
// literals, read digit by digit by the third phase alone, which few
// arguments reach; 2/pi's bits, which every fixed reduction reads, are
// reduction.h's 16-bit limbs (S603).
#define D_INTERNAL_MATH_EXP_DIGITS_A_DBL                                         \
@DIGITS_A@

#define D_INTERNAL_MATH_EXP_DIGITS_B_DBL                                         \
@DIGITS_B@

// dj_internal_math_exp_fixed_dbl
//   struct: a nonnegative value, the sum of limb[i] 2^(16 i - 224), each
// limb below 2^16.
struct dj_internal_math_exp_fixed_dbl
{
    unsigned long limb[16];
};

// d_internal_math_exp_digit_dbl
//   the value of the hexadecimal digit at _at of the third phase's digits.
D_CONSTEXPR_CPP14_INLINE unsigned long
d_internal_math_exp_digit_dbl(
    int _at
)
{
    const char c = (_at < 3708) ? D_INTERNAL_MATH_EXP_DIGITS_A_DBL[_at]
                                : D_INTERNAL_MATH_EXP_DIGITS_B_DBL[_at - 3708];

    return (c <= '9') ? (unsigned long)(c - '0')
                      : (unsigned long)((c - 'a') + 10);
}

// d_internal_math_exp_fixed_read_dbl
//   the value of _count digits at _at, the last of weight 2^(16 _shift):
// limbs from the last digit up, each of 4 digits.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_fixed_dbl
d_internal_math_exp_fixed_read_dbl(
    int _at,
    int _count,
    int _shift
)
{
    struct dj_internal_math_exp_fixed_dbl result = { { 0 } };
    int i = 0;

    for (i = 0; i < _count; ++i)
    {
        const int place = (_count - 1) - i;
        const int limb  = _shift + (place / 4);

        result.limb[limb] |= d_internal_math_exp_digit_dbl(_at + i)
                             << (4 * (place % 4));
    }

    return result;
}

// d_internal_math_exp_fixed_carry_dbl
//   _limbs carried, from the first, so that each but the last is below 2^16.
D_CONSTEXPR_CPP14_INLINE void
d_internal_math_exp_fixed_carry_dbl(
    unsigned long* _limbs,
    int            _count
)
{
    unsigned long carry = 0;
    int           i     = 0;

    for (i = 0; i < _count; ++i)
    {
        const unsigned long v = _limbs[i] + carry;

        _limbs[i] = v & 0xFFFFul;
        carry     = v >> 16;
    }

    return;
}

// d_internal_math_exp_fixed_mul_dbl
//   _a _b, the product's lowest 224 bits dropped: truncated, below the exact
// product by less than 2^-224. Each product of two limbs is below 2^32 and
// lands split in halves, so a column takes 16 low and 16 high halves at
// most, below 2^21, which a 32-bit integer holds: the columns are carried
// once, at the end, and give the digits a carry after each row gave (S602).
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_fixed_dbl
d_internal_math_exp_fixed_mul_dbl(
    struct dj_internal_math_exp_fixed_dbl _a,
    struct dj_internal_math_exp_fixed_dbl _b
)
{
    struct dj_internal_math_exp_fixed_dbl result = { { 0 } };
    unsigned long column[33] = { 0 };
    int i = 0;
    int j = 0;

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

    for (i = 0; i < 16; ++i)
    {
        result.limb[i] = column[i + 14];
    }

    return result;
}

// d_internal_math_exp_fixed_div_dbl
//   _a / _k, truncated, _k small.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_fixed_dbl
d_internal_math_exp_fixed_div_dbl(
    struct dj_internal_math_exp_fixed_dbl _a,
    unsigned long                       _k
)
{
    struct dj_internal_math_exp_fixed_dbl result = { { 0 } };
    unsigned long rest = 0;
    int           i    = 0;

    for (i = 15; i >= 0; --i)
    {
        const unsigned long v = (rest << 16) | _a.limb[i];

        result.limb[i] = v / _k;
        rest           = v % _k;
    }

    return result;
}

// d_internal_math_exp_fixed_add_dbl
//   _a + _b, exactly.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_fixed_dbl
d_internal_math_exp_fixed_add_dbl(
    struct dj_internal_math_exp_fixed_dbl _a,
    struct dj_internal_math_exp_fixed_dbl _b
)
{
    int i = 0;

    for (i = 0; i < 16; ++i)
    {
        _a.limb[i] += _b.limb[i];
    }

    d_internal_math_exp_fixed_carry_dbl(_a.limb, 16);

    return _a;
}

// d_internal_math_exp_fixed_sub_dbl
//   _a - _b, exactly, _a >= _b.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_fixed_dbl
d_internal_math_exp_fixed_sub_dbl(
    struct dj_internal_math_exp_fixed_dbl _a,
    struct dj_internal_math_exp_fixed_dbl _b
)
{
    unsigned long borrow = 0;
    int           i      = 0;

    for (i = 0; i < 16; ++i)
    {
        const unsigned long need = _b.limb[i] + borrow;

        borrow     = (_a.limb[i] < need) ? 1ul : 0ul;
        _a.limb[i] = (_a.limb[i] + (borrow << 16)) - need;
    }

    return _a;
}

// d_internal_math_exp_fixed_less_dbl
//   whether _a < _b.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_math_exp_fixed_less_dbl(
    struct dj_internal_math_exp_fixed_dbl _a,
    struct dj_internal_math_exp_fixed_dbl _b
)
{
    int i = 0;

    for (i = 15; i >= 0; --i)
    {
        if (_a.limb[i] != _b.limb[i])
        {
            return _a.limb[i] < _b.limb[i];
        }
    }

    return false;
}

// d_internal_math_exp_fixed_of_dbl
//   |_x| times 2^224, exactly, for 2^-105 <= |_x| < 2^16, whose bits all
// lie between 2^-224 and 2^16: peeled 16 at a time from the top, each
// division by a power of 2 exact.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_fixed_dbl
d_internal_math_exp_fixed_of_dbl(
    double _x
)
{
    struct dj_internal_math_exp_fixed_dbl result = { { 0 } };
    double rest = (_x < 0.0) ? -_x : _x;
    int    i    = 0;

    for (i = 15; i >= 0; --i)
    {
        // limb i's weight, 2^(16 i - 224), in two steps within the normal
        // range
        const double weight = d_internal_math_pow2_dbl((16 * i) - 112) *
                              d_internal_math_pow2_dbl(-112);
        const unsigned long digit = (unsigned long)(rest / weight);

        result.limb[i] = digit;
        rest          -= (double)digit * weight;
    }

    return result;
}

// d_internal_math_exp_fixed_bit_dbl
//   bit _k of _a, 0 below bit 0.
D_CONSTEXPR_CPP14_INLINE unsigned long
d_internal_math_exp_fixed_bit_dbl(
    struct dj_internal_math_exp_fixed_dbl _a,
    int                                 _k
)
{
    return (_k < 0) ? 0ul : ((_a.limb[_k / 16] >> (_k % 16)) & 1ul);
}

// d_internal_math_exp_fixed_bits_dbl
//   the number of bits of _a.
D_CONSTEXPR_CPP14_INLINE int
d_internal_math_exp_fixed_bits_dbl(
    struct dj_internal_math_exp_fixed_dbl _a
)
{
    int i = 0;
    int b = 0;

    for (i = 15; i >= 0; --i)
    {
        if (_a.limb[i] != 0)
        {
            while ((_a.limb[i] >> b) != 0)
            {
                ++b;
            }

            return (16 * i) + b;
        }
    }

    return 0;
}

// d_internal_math_exp_fixed_round_dbl
//   _a rounded to the nearest multiple of 2^_s, ties to even, as that
// multiple's integer, below 2^54: a double, exactly.
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_exp_fixed_round_dbl(
    struct dj_internal_math_exp_fixed_dbl _a,
    int                                 _s
)
{
    double m      = 0.0;
    bool   sticky = false;
    int    k      = 0;

    for (k = d_internal_math_exp_fixed_bits_dbl(_a) - 1; k >= _s; --k)
    {
        m = (2.0 * m) + (double)d_internal_math_exp_fixed_bit_dbl(_a, k);
    }

    for (k = 0; k < (_s - 1); ++k)
    {
        sticky = sticky || (d_internal_math_exp_fixed_bit_dbl(_a, k) != 0);
    }

    if ( (_s > 0) &&
         (d_internal_math_exp_fixed_bit_dbl(_a, _s - 1) != 0) &&
         ( sticky || (d_internal_math_exp_fixed_bit_dbl(_a, _s) != 0) ) )
    {
        m += 1.0;
    }

    return m;
}

// d_internal_math_exp_series_dbl
//   e^r times 2^224, r = _r 2^-224 of sign _negative, |r| < 2^-8: the series
// summed until a term is 0, its positive and negative terms apart, each
// term truncated, below its exact value by at most 1.5 units, and the terms
// dropped below 1.007 units in all (proofs/exp_phase3.py).
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_fixed_dbl
d_internal_math_exp_series_dbl(
    struct dj_internal_math_exp_fixed_dbl _r,
    bool                                _negative
)
{
    struct dj_internal_math_exp_fixed_dbl term =
        d_internal_math_exp_fixed_of_dbl(1.0);
    struct dj_internal_math_exp_fixed_dbl up   = term;
    struct dj_internal_math_exp_fixed_dbl down = { { 0 } };
    unsigned long k = 1;

    for (k = 1; k < 64; ++k)
    {
        term = d_internal_math_exp_fixed_div_dbl(
            d_internal_math_exp_fixed_mul_dbl(term, _r), k);

        if (d_internal_math_exp_fixed_bits_dbl(term) == 0)
        {
            break;
        }

        if (_negative && ((k % 2) == 1))
        {
            down = d_internal_math_exp_fixed_add_dbl(down, term);
        }
        else
        {
            up = d_internal_math_exp_fixed_add_dbl(up, term);
        }
    }

    return d_internal_math_exp_fixed_sub_dbl(up, down);
}

// d_internal_math_exp_ln2_times_dbl
//   |_k| ln2/128 times 2^224, |_k| < 2^18: ln2/128's 240-bit digits times
// |_k|, in two 16-bit parts, then 16 bits dropped; below the exact value by
// less than 2^18 2^-240 + 2^-224. A column takes four halves at most, below
// 2^18, so the columns are carried once, at the end (S602).
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_fixed_dbl
d_internal_math_exp_ln2_times_dbl(
    double _k
)
{
    const struct dj_internal_math_exp_fixed_dbl l =
        d_internal_math_exp_fixed_read_dbl(0, 60, 0);
    const unsigned long n  = (unsigned long)((_k < 0.0) ? -_k : _k);
    const unsigned long nl = n & 0xFFFFul;
    const unsigned long nh = n >> 16;
    struct dj_internal_math_exp_fixed_dbl result = { { 0 } };
    unsigned long column[18] = { 0 };
    int i = 0;

    for (i = 0; i < 16; ++i)
    {
        const unsigned long p = l.limb[i] * nl;
        const unsigned long q = l.limb[i] * nh;

        column[i]     += p & 0xFFFFul;
        column[i + 1] += (p >> 16) + (q & 0xFFFFul);
        column[i + 2] += q >> 16;
    }

    d_internal_math_exp_fixed_carry_dbl(column, 18);

    for (i = 0; i < 16; ++i)
    {
        result.limb[i] = column[i + 1];
    }

    return result;
}

// d_internal_math_exp_fixed_y_dbl
//   2^(_j/128) e^r times 2^224, r = _r 2^-224 of sign _negative, |r| <
// 2^-8, in fixed point: e^r by its series, times the table value. The third
// phases of exp, exp2 (S617) and expm1 (S634) take it.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_fixed_dbl
d_internal_math_exp_fixed_y_dbl(
    struct dj_internal_math_exp_fixed_dbl _r,
    bool                                  _negative,
    int                                   _j
)
{
    return d_internal_math_exp_fixed_mul_dbl(
        d_internal_math_exp_fixed_read_dbl(60 + (57 * _j), 57, 0),
        d_internal_math_exp_series_dbl(_r, _negative));
}

// d_internal_math_exp_fixed_round_to_dbl
//   _y 2^(_e - 224) rounded at 53 bits, or at the least subnormal, as the
// exact value is, _y not 0.
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_exp_fixed_round_to_dbl(
    struct dj_internal_math_exp_fixed_dbl _y,
    int                                   _e
)
{
    int place = d_internal_math_exp_fixed_bits_dbl(_y) - 53;

    // the least subnormal's place, where the result is below 2^-1022
    if ( (_e + ((d_internal_math_exp_fixed_bits_dbl(_y) - 1) - 224)) < -1022 )
    {
        place = 224 - 1074 - _e;
    }

    {
        const double m = d_internal_math_exp_fixed_round_dbl(_y, place);
        // m 2^(place - 224 + e), in two steps within the normal range
        const int e = (place - 224) + _e;

        return (e < -1022)
            ? ((m * d_internal_math_exp_pow2_dbl(e + 1022)) *
               d_internal_math_exp_pow2_dbl(-1022))
            : d_internal_math_exp_times_pow2_dbl(m, e);
    }
}

// d_internal_math_exp_phase3_from_dbl
//   2^_e 2^(_j/128) e^r rounded, r = _r 2^-224 of sign _negative, |r| <
// 2^-8, in fixed point: exp_fixed_y's value rounded at 53 bits, or at the
// least subnormal, as the exact value is. The third phases of exp and exp2
// (S617) share it, each with its own r.
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_exp_phase3_from_dbl(
    struct dj_internal_math_exp_fixed_dbl _r,
    bool                                  _negative,
    int                                   _j,
    int                                   _e
)
{
    return d_internal_math_exp_fixed_round_to_dbl(
        d_internal_math_exp_fixed_y_dbl(_r, _negative, _j), _e);
}

// d_internal_math_exp_phase3_dbl
//   exp(x) from _x and _a in fixed point, correctly rounded: r = x - k ln2/128
// from x exactly and k ln2/128 truncated, both of x's sign; then
// d_internal_math_exp_phase3_from_dbl, within 51.4 units of 2^-224 of the
// exact value; rounded as the exact value is: no rounding boundary is known
// to lie so close (section 3.2's note).
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_exp_phase3_dbl(
    double                            _x,
    struct dj_internal_math_exp_arg_dbl _a
)
{
    const struct dj_internal_math_exp_fixed_dbl x =
        d_internal_math_exp_fixed_of_dbl(_x);
    const struct dj_internal_math_exp_fixed_dbl c =
        d_internal_math_exp_ln2_times_dbl(_a.k);
    const bool below = d_internal_math_exp_fixed_less_dbl(x, c);
    const struct dj_internal_math_exp_fixed_dbl r =
        below ? d_internal_math_exp_fixed_sub_dbl(c, x)
              : d_internal_math_exp_fixed_sub_dbl(x, c);

    return d_internal_math_exp_phase3_from_dbl(r, (_x < 0.0) != below,
                                               _a.j, _a.e);
}

// d_internal_math_exp_slow_dbl
//   exp(_x) by the second phase and, where it does not decide, the third:
// the some 0.2% of arguments the first leaves. Out of line, so that exp_c's
// common path, inlined into its callers, keeps the small frame the first
// phase needs.
D_MATH_FN_COLD double
d_internal_math_exp_slow_dbl(
    double _x
)
{
    const struct dj_internal_math_exp_arg_dbl a =
        d_internal_math_exp_arg_of_dbl(_x);
    const struct dj_internal_math_exp_result_dbl two =
        d_internal_math_exp_phase2_dbl(a);

    return two.decided ? two.value : d_internal_math_exp_phase3_dbl(_x, a);
}

// d_math_exp_c_dbl
//   e^_x, correctly rounded; see above. Where 2^-53 < |x| <= 708, |k| is at
// most 130743, so e runs from -1022 to 1021, and e^x is at least 2^-1021.4:
// the first phase's value low 2^e, low in [0.99, 2.01], is normal and
// finite, the product exact.
D_CONSTEXPR_CPP14_INLINE double
d_math_exp_c_dbl(
    double _x
)
{
    // the last argument whose exponential is finite, and the first whose
    // exponential rounds to more than 0
    const double last  = (6243314768165359.0 / 8796093022208.0);
    const double first = -(6554261109157969.0 / 8796093022208.0);
    // 2^-53: below it, and down to -2^-53, 1 + x is the correct rounding
    const double tiny  = 1.0 / 9007199254740992.0;
    // x^2, rounded: above 2^-106 and at most 708^2 just where 2^-53 < |x| <=
    // 708, as both are squares of doubles and rounding keeps the order; no
    // test of x's sign, which a caller's arguments may not let a processor
    // predict
    const double xx    = _x * _x;

    D_MATH_DBL_REFUSE(_x)

    // the common path: no NaN, and the result normal
    if ( (xx > (tiny * tiny)) && (xx <= 501264.0) )
    {
        const struct dj_internal_math_exp_arg_dbl a =
            d_internal_math_exp_arg_of_dbl(_x);
        const struct dj_internal_math_exp_estimate_dbl one =
            d_internal_math_exp_estimate_of_dbl(a);
        const double low  = one.high + (one.low - one.err);
        const double high = one.high + (one.low + one.err);

        return (low == high) ? (low * d_internal_math_exp_pow2_dbl(a.e))
                             : d_internal_math_exp_slow_dbl(_x);
    }

    if (_x != _x)
    {
        return _x;
    }

    if (_x > last)
    {
        return d_internal_math_infinity_dbl();
    }

    if (_x < first)
    {
        return 0.0;
    }

    if ( (_x < tiny) && (_x >= -tiny) )
    {
        return 1.0 + _x;
    }

    // near the ends of the range, where the result may be subnormal, and at
    // 2^-53 itself
    {
        const struct dj_internal_math_exp_arg_dbl a =
            d_internal_math_exp_arg_of_dbl(_x);
        const struct dj_internal_math_exp_result_dbl one =
            d_internal_math_exp_phase1_dbl(a);

        return one.decided ? one.value : d_internal_math_exp_slow_dbl(_x);
    }
}

// d_math_exp_dbl
//   e^_x, correctly rounded: exp_c; the C library's where double is
// evaluated wider than double; see above.
D_INLINE double
d_math_exp_dbl(
    double _x
)
{
#if !D_MATH_DBL_EVAL_WIDE
    return d_math_exp_c_dbl(_x);
#elif defined(__cplusplus)
    return std::exp(_x);
#else
    return exp(_x);
#endif  // !D_MATH_DBL_EVAL_WIDE
}

#if !D_MATH_DBL_EVAL_WIDE
// d_internal_math_exp_fast_own_dbl
//   e^_x within 0.511 of an ulp, at the C library's time: exp_fast's own
// formula; see above. r is
// x - k L1 - k L2F rounded, within 2^-62 of x - k ln2/128, |r| < 0.00271;
// T (1 + p) is thi + (tlo + thi p), within 2^-58.5 of it before its last
// rounding where it is at least 1, and 2^-59.7 where it is below; the
// product by 2^e is exact, the result normal and finite, as exp_c's is.
D_INLINE double
d_internal_math_exp_fast_own_dbl(
    double _x
)
{
    // 128/ln2; ln2/128 = L1 + L2F but for 2^-98.4, L1 of 35 bits
    const double invl  = @INVL@;
    const double l1    = @L1@;
    const double l2    = @L2F@;
    const double c2    = @C2@;
    const double c3    = @C3@;
    const double c4    = @C4@;
    const double c5    = @C5@;
    const double shift = 6755399441055744.0;
    // 2^-53, and x^2: 2^-53 < |x| <= 708 just where 2^-106 < x^2 <= 708^2,
    // as exp_c tests it
    const double tiny  = 1.0 / 9007199254740992.0;
    const double xx    = _x * _x;

    if ( (xx > (tiny * tiny)) && (xx <= 501264.0) )
    {
        const double t   = _x * invl;
        const double k   = (t + shift) - shift;
        const int    kb  = (int)k + 262144;
        const int    j   = kb & 127;
        const int    e   = (kb >> 7) - 2048;
        const double r   = (_x - (k * l1)) - (k * l2);
        const double thi = d_internal_math_exp_t_dbl(4 * j);
        const double tlo = d_internal_math_exp_t_dbl((4 * j) + 1);
        const double z   = r * r;
        const double p   = r + ( (z * (c2 + (r * c3))) +
                                 ((z * z) * (c4 + (r * c5))) );

        return (thi + (tlo + (thi * p))) * d_internal_math_exp_pow2_dbl(e);
    }

    return d_math_exp_c_dbl(_x);
}
#endif  // !D_MATH_DBL_EVAL_WIDE

// d_internal_math_exp_library_dbl
//   e^_x by the C library (std::exp in C++).
D_INLINE double
d_internal_math_exp_library_dbl(
    double _x
)
{
#ifdef __cplusplus
    return std::exp(_x);
#else
    return exp(_x);
#endif  // __cplusplus
}

// d_math_exp_fast_dbl
//   e^_x at the C library's time: the own formula, within 0.511 of an ulp,
// or the C library's exp, as D_CFG_MATH_EXP_FAST says (cfg_exponential.h);
// the C library's where double is evaluated wider than double; see above.
D_INLINE double
d_math_exp_fast_dbl(
    double _x
)
{
#if ( (!D_MATH_DBL_EVAL_WIDE) &&                                              \
      (D_CFG_MATH_EXP_FAST == D_CFG_MATH_FAST_OWN) )
    return d_internal_math_exp_fast_own_dbl(_x);
#else
    return d_internal_math_exp_library_dbl(_x);
#endif  // !D_MATH_DBL_EVAL_WIDE && D_CFG_MATH_EXP_FAST is the own form
}

// d_math_exp_fast_with_dbl
//   e^_x by the form _form names, chosen at run time: the C library's exp
// where it is D_CFG_MATH_FAST_LIBRARY, the own formula for any other value,
// D_CFG_MATH_FAST_OWN among them, whatever D_CFG_MATH_EXP_FAST says; the C
// library's where double is evaluated wider than double.
D_INLINE double
d_math_exp_fast_with_dbl(
    double _x,
    int    _form
)
{
#if !D_MATH_DBL_EVAL_WIDE
    return (_form == D_CFG_MATH_FAST_LIBRARY)
        ? d_internal_math_exp_library_dbl(_x)
        : d_internal_math_exp_fast_own_dbl(_x);
#else
    (void)_form;

    return d_internal_math_exp_library_dbl(_x);
#endif  // !D_MATH_DBL_EVAL_WIDE
}
"""


# chunk 83 (S616, S617): the double family's exp2_c in double arithmetic, on
# exp's phases; self_test.py's exp2_d_swap puts it in place of the template's
EXP2_D_SECTION = r"""// 3.4    Base-2 exponential
//------------------------------------------------------------------------------
// exp2_c is 2^x correctly rounded, in double arithmetic alone, a constant
// expression from C++14 (S616): x = k/128 + d, k = 128 e + j the integer
// nearest 128 x, |d| <= 1/256, d exact; then 2^x = 2^e 2^(j/128) e^r, r =
// d ln2, taken as a pair r1 + r2 within 2^-114.5 of it, |r1| < 0.00271 and
// |r2| < 2^-61. Exp's phases (section 3.2) take such an argument, and chunk
// 51's proofs bound them for any argument so bounded: the first within
// 2^-63.5, relatively, tested here against 2^-63 of its high part at every
// k - exp's tighter bound where k is 0 assumes r2 = 0, which d ln2 does not
// give; the second within 2^-101.2, tested against 2^-100; the third in
// fixed point, its r = d ln2 below the exact r by less than 1.01 units of
// 2^-224 (exp's: 3.1), within 47.2 units of the exact value, 2^-218.4 of it
// (proofs/exp2_phases.py, in chunk 83's record). Lefevre and Muller's
// search of 2^x over every double but the integers finds no image nearer a
// rounding boundary than 2^-112.5, relatively, so the third phase rounds as
// the exact value does. An integer x gives 2^x exactly; below 2^-54 in
// size, 2^x rounds to 1; from 1024 the result is +inf, at or below -1075 +0
// (half the least subnormal, the tie to the even 0); NaN gives NaN. Where
// double is evaluated wider than double, a 32-bit x87, exp2_c is the long
// double kernel's (y + y_lo) 2^k (section 1.3), rounded once, as before.
// exp2 is exp2_c (ruling 12, S618); where double is evaluated wider it is
// the C library's from C++11, and before C++11, which has none, exp2_c.

#if !D_MATH_DBL_EVAL_WIDE
// d_internal_math_exp2_arg_of_dbl
//   _x, 2^-54 <= |_x| < 1076, reduced for exp's phases: k = 128 e + j the
// integer nearest 128 x, exact, |k| < 2^18; d = x - k/128, exact - where k
// is not 0, |x| > 2^-8, so x's ulp is 2^-60 or more, k/128 a multiple of
// it, and |d| <= 2^-8 takes 53 bits at most; where k is 0, d is x; then
// r1 + r2 = d ln2: d H exactly, by dd.h's product, and d L, ln2 = H + L but
// for 2^-110.4: within 2^-114.5 of it (proofs/exp2_phases.py).
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_arg_dbl
d_internal_math_exp2_arg_of_dbl(
    double _x
)
{
    // ln2 = H + L but for 2^-110.4
    const double ln2h  = @LN2H@;
    const double ln2l  = @LN2L@;
    // 1.5 2^52: added and taken away, it rounds |t| < 2^51 to an integer
    const double shift = 6755399441055744.0;
    const double k     = ((_x * 128.0) + shift) - shift;
    const int    kb    = (int)k + 262144;
    const double d     = _x - (k * (1.0 / 128.0));
    const struct dj_math_dd p = d_math_dd_two_product(d, ln2h);
    struct dj_internal_math_exp_arg_dbl result = { 0.0, 0, 0, 0.0, 0.0 };

    result.k  = k;
    result.j  = kb & 127;
    result.e  = (kb >> 7) - 2048;
    result.r1 = p.high;
    result.r2 = p.low + (d * ln2l);

    return result;
}

// d_internal_math_exp2_phase1_dbl
//   2^x from _a in doubles: exp's estimate, rounded where 2^-63 of its high
// part either side allows, in the normal range or the subnormals'.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_result_dbl
d_internal_math_exp2_phase1_dbl(
    struct dj_internal_math_exp_arg_dbl _a
)
{
    const struct dj_internal_math_exp_estimate_dbl one =
        d_internal_math_exp_estimate_of_dbl(_a);

    return d_internal_math_exp_decide_dbl(
               one.high, one.low, one.high * (1.0 / 9223372036854775808.0),
               _a.e);
}

// d_internal_math_exp2_phase3_dbl
//   2^x from _x and _a in fixed point, correctly rounded: d = x - k/128
// exactly, |r| = |d| ln2 by the fixed point's product, ln2 as 128 times
// ln2/128's digits, below the exact |r| by less than 1.01 units of 2^-224;
// then exp's d_internal_math_exp_phase3_from_dbl, within 47.2 units of the
// exact value, rounded as the exact value is.
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_exp2_phase3_dbl(
    double                              _x,
    struct dj_internal_math_exp_arg_dbl _a
)
{
    const double d = _x - (_a.k * (1.0 / 128.0));
    const struct dj_internal_math_exp_fixed_dbl r =
        d_internal_math_exp_fixed_mul_dbl(
            d_internal_math_exp_fixed_of_dbl(d),
            d_internal_math_exp_ln2_times_dbl(128.0));

    return d_internal_math_exp_phase3_from_dbl(r, d < 0.0, _a.j, _a.e);
}

// d_internal_math_exp2_slow_dbl
//   2^_x by exp's second phase and, where it does not decide, the third: the
// arguments the first leaves, out of line, as exp's are.
D_MATH_FN_COLD double
d_internal_math_exp2_slow_dbl(
    double _x
)
{
    const struct dj_internal_math_exp_arg_dbl a =
        d_internal_math_exp2_arg_of_dbl(_x);
    const struct dj_internal_math_exp_result_dbl two =
        d_internal_math_exp_phase2_dbl(a);

    return two.decided ? two.value : d_internal_math_exp2_phase3_dbl(_x, a);
}
#endif  // !D_MATH_DBL_EVAL_WIDE

// d_math_exp2_c_dbl
//   2^_x, correctly rounded; see above. Where 2^-54 <= |x| <= 1021, |k| is
// at most 130688, so e runs from -1021 to 1021, and the first phase's value
// low 2^e, low in [0.99, 2.01], is normal and finite, the product exact.
// Elsewhere the ends, and near them the first phase's own rounding, the
// subnormals' among it.
D_CONSTEXPR_CPP14_INLINE double
d_math_exp2_c_dbl(
    double _x
)
{
#if D_MATH_DBL_EVAL_WIDE
    const long double x = (long double)_x;

    // NaN gives NaN
    if (_x != _x)
    {
        return _x;
    }

    // past the largest finite result, +inf among them, and below half the
    // least subnormal, -inf among them: the bounds keep k an int
    if (x > (long double)(DBL_MAX_EXP + 1))
    {
        return d_internal_math_infinity_dbl();
    }

    if (x < (long double)(DBL_MIN_EXP - DBL_MANT_DIG - 2))
    {
        return (double)0;
    }

    return d_internal_math_exp_scale_dbl(
        d_internal_math_exp2_split_of_ldbl(x));
#else
    // 2^-54: below it in size 2^x rounds to 1
    const double tiny = 1.0 / 18014398509481984.0;
    // x^2, rounded: at least 2^-108 and at most 1021^2 just where 2^-54 <=
    // |x| <= 1021, both squares of doubles, rounding keeping the order
    const double xx   = _x * _x;

    // the common path: no NaN, and the result normal
    if ( (xx >= (tiny * tiny)) && (xx <= 1042441.0) )
    {
        const struct dj_internal_math_exp_arg_dbl a =
            d_internal_math_exp2_arg_of_dbl(_x);
        const struct dj_internal_math_exp_estimate_dbl one =
            d_internal_math_exp_estimate_of_dbl(a);
        const double err  = one.high * (1.0 / 9223372036854775808.0);
        const double low  = one.high + (one.low - err);
        const double high = one.high + (one.low + err);

        return (low == high) ? (low * d_internal_math_exp_pow2_dbl(a.e))
                             : d_internal_math_exp2_slow_dbl(_x);
    }

    if (_x != _x)
    {
        return _x;
    }

    if (_x >= 1024.0)
    {
        return d_internal_math_infinity_dbl();
    }

    if (_x <= -1075.0)
    {
        return 0.0;
    }

    if (xx < (tiny * tiny))
    {
        return 1.0;
    }

    // near the ends of the range, where the result may be subnormal or near
    // the largest
    {
        const struct dj_internal_math_exp_arg_dbl a =
            d_internal_math_exp2_arg_of_dbl(_x);
        const struct dj_internal_math_exp_result_dbl one =
            d_internal_math_exp2_phase1_dbl(a);

        return one.decided ? one.value : d_internal_math_exp2_slow_dbl(_x);
    }
#endif  // D_MATH_DBL_EVAL_WIDE
}

D_INLINE double
d_math_exp2_dbl(
    double _x
)
{
#if !D_MATH_DBL_EVAL_WIDE
    return d_math_exp2_c_dbl(_x);
#elif D_ENV_LANG_IS_CPP11_OR_HIGHER
    return std::exp2(_x);
#elif defined(__cplusplus)
    // C++ before C++11 has no exp2: the pure-arithmetic form serves
    return d_math_exp2_c_dbl(_x);
#else
    return exp2(_x);
#endif  // !D_MATH_DBL_EVAL_WIDE
}
"""


def exp2_d_section():
    """the double family's exp2 section, its constants filled in."""
    from fractions import Fraction as F
    import mpmath
    mpmath.mp.prec = EXP_D_BITS
    ln2 = F(int(mpmath.log(2) * mpmath.mpf(2) ** 390), 2 ** 390)
    m, e = exp_d_round(ln2.numerator, ln2.denominator)
    high = F(m) * F(2) ** e
    rest = ln2 - high
    ml, el = exp_d_round(abs(rest.numerator), rest.denominator)
    low = F(ml) * F(2) ** el * (1 if rest > 0 else -1)
    assert abs(ln2 - high - low) < F(1, 2 ** 110)
    return (EXP2_D_SECTION.replace("@LN2H@", exp_d_literal(m, e))
            .replace("@LN2L@", ("" if rest > 0 else "-") +
                     exp_d_literal(ml, el)))


# chunk 87 (S633 to S635): the double family's expm1_c in double
# arithmetic, on exp's phases; exponential.py's chain applies expm1_d_swap
# after log1p's
EXPM1_D_PLAIN_OURS = True

EXPM1_D_SECTION = r"""// 3.7    Exponential less 1
//------------------------------------------------------------------------------
// expm1_pure is e^x - 1 correctly rounded, in double arithmetic alone, a
// constant expression from C++14 (S633), on exp's reduction and phases
// (section 3.2): x = (128 e + j) ln2/128 + r. Below 0.00265 in magnitude k =
// 128 e + j is 0, r = x and e^x - 1 is e^r - 1 itself: the first phase takes
// x + rh^2/2 exactly, rh x rounded to 26 bits, and the rest, of x's size times
// x^2/6 at most, in doubles, Taylor's degree 7, within @B1N@ of e^x - 1,
// relatively. Elsewhere e^x - 1 is 2^e (2^(j/128) (1 + p) - 2^-e), p = e^r -
// 1 as above, or 2^(j/128) 2^e (1 + p) - 1 where e <= 0: first by exp's own
// estimate less 1, which decides where the 1 cancels little of e^x; and
// where e is 0 or -1 and that does not decide, by the table's high part
// less 1 exactly, then its share of p, by an exact product, within 2^-74 of
// the high part's scale, at most @B1G@ of e^x - 1, relatively, where it is
// smallest, |x| near 0.00265. The second phase takes exp's e^r - 1 in pairs
// of doubles and the same sum in pairs, within 2^-100 of the result and
// 2^-100 of the scale, or, near 0, 2^-100 + x^2 2^-74 of the result; the
// third, exp's fixed point, its 1 taken away exactly, within @B3@ of e^x - 1,
// relatively (proofs/expm1_phases.py, in chunk 87's record). At most 2^-54
// in magnitude a value is its own, the zeros and subnormals among them; past
// 709.78 the result is +inf, and below -38, -1. Where double is evaluated
// wider than double, a 32-bit x87, the long double kernel's pair (section
// 1.5) rounded once, as before. @PLAIN_TEXT@

#if !D_MATH_DBL_EVAL_WIDE
// dj_internal_math_expm1_estimate_dbl
//   struct: the first phase's pair for expm1 (S633), high + low, within err
// of (e^x - 1) 2^-scale: scale is e where e >= 1, and 0 elsewhere.
struct dj_internal_math_expm1_estimate_dbl
{
    double high;
    double low;
    double err;
    int    scale;
};

// d_internal_math_expm1_p_dbl
//   e^r - 1, r = _r1 + _r2, |_r1| < 0.00271, |_r2| < 2^-61, in doubles, as
// high + low, not normalized: r1 + rh^2/2 exactly by Fast2Sum, rh r1 rounded
// to a multiple of 2^-34, of at most 26 bits, whose square is exact; then
// rl (rh + rl/2), rl = r1 - rh, r1^3 q(r1), q Taylor's of degree 4 for
// (e^r - 1 - r - r^2/2)/r^3, and r2 (1 + r1), in doubles. Where r2 is 0,
// within |r1| (2^-51 r1^2 + 2^-84) of e^r1 - 1 before low's rounding, and
// within 2^-77 of e^r - 1 elsewhere (proofs/expm1_phases.py).
D_CONSTEXPR_CPP14_INLINE struct dj_math_dd
d_internal_math_expm1_p_dbl(
    double _r1,
    double _r2
)
{
    const double c3   = @E3@;
    const double c4   = @E4@;
    const double c5   = @E5@;
    const double c6   = @E6@;
    const double c7   = @E7@;
    // 1.5 2^18: it rounds r1 to a multiple of 2^-34
    const double s34  = 393216.0;
    const double rh   = (_r1 + s34) - s34;
    const double rl   = _r1 - rh;
    const struct dj_math_dd s =
        d_math_dd_fast_two_sum(_r1, (rh * rh) * 0.5);
    const double z    = _r1 * _r1;
    const double q    =
        c3 + (_r1 * (c4 + (_r1 * (c5 + (_r1 * (c6 + (_r1 * c7)))))));
    const double tail = ( (rl * (rh + (0.5 * rl))) + ((z * _r1) * q) ) +
                        (_r2 * (1.0 + _r1));
    struct dj_math_dd result = { 0.0, 0.0 };

    result.high = s.high;
    result.low  = s.low + tail;

    return result;
}

// d_internal_math_expm1_near_dbl
//   e^x - 1 for |_x| < 0.00271, where exp's k is 0 and r = x: p itself,
// within |x| (2^-51 x^2 + 2^-84) + 2^-52 |p.low|, which takes low's rounding
// and the test's (proofs/expm1_phases.py); scale 0.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_expm1_estimate_dbl
d_internal_math_expm1_near_dbl(
    double _x
)
{
    const struct dj_math_dd p = d_internal_math_expm1_p_dbl(_x, 0.0);
    const double r = (_x < 0.0) ? -_x : _x;
    const double l = (p.low < 0.0) ? -p.low : p.low;
    struct dj_internal_math_expm1_estimate_dbl result = { 0.0, 0.0, 0.0, 0 };

    result.high = p.high;
    result.low  = p.low;
    result.err  = ( r * ( ((_x * _x) * (1.0 / 2251799813685248.0)) +
                          (1.0 / 19342813113834066795298816.0) ) ) +
                  (l * (1.0 / 4503599627370496.0));

    return result;
}

// d_internal_math_expm1_frame_dbl
//   2^-_e where _e >= 1, 0 past 1022, where it lies below every bound here,
// and 1 elsewhere: what expm1 takes from the exponential's scaled value; and
// _f, that value's own scale, 1 where _e >= 1 and 2^_e elsewhere.
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_expm1_frame_dbl(
    int     _e,
    double* _f
)
{
    if (_e >= 1)
    {
        *_f = 1.0;

        return (_e > 1022) ? 0.0 : d_internal_math_exp_pow2_dbl(-_e);
    }

    *_f = d_internal_math_exp_pow2_dbl(_e);

    return 1.0;
}

// d_internal_math_expm1_from_exp_dbl
//   (e^x - 1) 2^-scale from _a in doubles, scale e where e >= 1 and 0
// elsewhere, by exp's estimate, within 2^-63 of its high part
// (proofs/exp_phase1.g), as a pair: where e >= 1, less 2^-e, at most half of
// it, by Fast2Sum; where e <= -1, times 2^e, below 1, and less 1, by Fast2Sum;
// and where e is 0, less 1 by Sterbenz's lemma, y.high lying from 0.99 to 2;
// within f 2^-63 y.high, which takes low's rounding and the test's, and 2^-52
// |s.low| besides where e <= -1 (proofs/expm1_phases.py). It decides where the
// 1 cancels little of e^x, and less and less often as k nears 0:
// expm1_estimate_of then.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_expm1_estimate_dbl
d_internal_math_expm1_from_exp_dbl(
    struct dj_internal_math_exp_arg_dbl _a
)
{
    const struct dj_internal_math_exp_estimate_dbl y =
        d_internal_math_exp_estimate_of_dbl(_a);
    double f = 1.0;
    const double c = d_internal_math_expm1_frame_dbl(_a.e, &f);
    struct dj_internal_math_expm1_estimate_dbl result = { 0.0, 0.0, 0.0, 0 };

    if (_a.e >= 1)
    {
        const struct dj_math_dd s = d_math_dd_fast_two_sum(y.high, -c);

        result.high  = s.high;
        result.low   = s.low + y.low;
        result.scale = _a.e;
    }
    else if (_a.e <= -1)
    {
        const struct dj_math_dd s = d_math_dd_fast_two_sum(-1.0, f * y.high);

        result.high = s.high;
        result.low  = s.low + (f * y.low);
        // s.low, up to half of 1's last place, rounded with f y.low, which
        // may be far smaller: its rounding and the test's
        result.err  = (f * y.err) +
                      ( ((s.low < 0.0) ? -s.low : s.low) *
                        (1.0 / 4503599627370496.0) );

        return result;
    }
    else
    {
        result.high = y.high - 1.0;
        result.low  = y.low;
    }

    result.err = f * y.err;

    return result;
}

// d_internal_math_expm1_estimate_of_dbl
//   e^x - 1 from _a in doubles where e is -1 or 0, |x| < 0.70, and the 1
// cancels much of e^x: f T (1 + p) - 1, f = 2^e, T = thi + tlo the table's,
// p exp_p's: f thi - 1 exactly by Sterbenz's lemma and f t1 qh exactly, qh
// p.high rounded to a multiple of 2^-35, of at most 27 bits, t1 thi's
// 26-bit part, summed exactly by Fast2Sum; the rest, f (t2 qh + thi (ql +
// p.low) + tlo (1 + p.high)), in doubles: within f 2^-74
// (proofs/expm1_phases.py); scale 0.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_expm1_estimate_dbl
d_internal_math_expm1_estimate_of_dbl(
    struct dj_internal_math_exp_arg_dbl _a
)
{
    // 1.5 2^17: it rounds p.high to a multiple of 2^-35
    const double s35 = 196608.0;
    const struct dj_math_dd p = d_internal_math_expm1_p_dbl(_a.r1, _a.r2);
    const double thi = d_internal_math_exp_t_dbl(4 * _a.j);
    const double tlo = d_internal_math_exp_t_dbl((4 * _a.j) + 1);
    const double t1  = d_internal_math_exp_t_dbl((4 * _a.j) + 2);
    const double t2  = d_internal_math_exp_t_dbl((4 * _a.j) + 3);
    const double f   = (_a.e == 0) ? 1.0 : 0.5;
    const double qh  = (p.high + s35) - s35;
    const double ql  = p.high - qh;
    const struct dj_math_dd v =
        d_math_dd_fast_two_sum((f * thi) - 1.0, f * (t1 * qh));
    const double w   = ( (t2 * qh) + (thi * (ql + p.low)) ) +
                       (tlo * (1.0 + p.high));
    struct dj_internal_math_expm1_estimate_dbl result = { 0.0, 0.0, 0.0, 0 };

    result.high = v.high;
    result.low  = v.low + (f * w);
    result.err  = f * (1.0 / 18889465931478580854784.0);

    return result;
}

// d_internal_math_expm1_test_dbl
//   _o rounded where its bound allows: decided, and the value, or not
// decided; the result normal and finite, the scale at most 1024.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_result_dbl
d_internal_math_expm1_test_dbl(
    struct dj_internal_math_expm1_estimate_dbl _o
)
{
    const double low  = _o.high + (_o.low - _o.err);
    const double high = _o.high + (_o.low + _o.err);
    struct dj_internal_math_exp_result_dbl result = { false, 0.0 };

    if (low == high)
    {
        result.decided = true;
        result.value   = (_o.scale == 0)
            ? low
            : d_internal_math_exp_times_pow2_dbl(low, _o.scale);
    }

    return result;
}

// d_internal_math_expm1_phase2_dbl
//   e^x - 1 from _a in pairs of doubles: E = exp_er2's e^r - 1; where k is
// 0, E itself, within 2^-100 + r1^2 2^-74 of it, relatively, the polynomial's
// tail in doubles the largest share near 0.0027; elsewhere (f thi - c + f
// tlo) + f T E, within 2^-100 of it and f 2^-100 besides
// (proofs/expm1_phases.py); each rounded where its bound allows.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_result_dbl
d_internal_math_expm1_phase2_dbl(
    struct dj_internal_math_exp_arg_dbl _a
)
{
    const struct dj_math_dd e = d_internal_math_exp_er2_dbl(_a);

    if (_a.k == 0.0)
    {
        return d_internal_math_exp_decide_dbl(
            e.high, e.low,
            ((e.high < 0.0) ? -e.high : e.high) *
                ( (1.0 / 1267650600228229401496703205376.0) +
                  ((_a.r1 * _a.r1) * (1.0 / 18889465931478580854784.0)) ),
            0);
    }

    {
        double f = 1.0;
        const double c = d_internal_math_expm1_frame_dbl(_a.e, &f);
        const struct dj_math_dd t = {
            f * d_internal_math_exp_t_dbl(4 * _a.j),
            f * d_internal_math_exp_t_dbl((4 * _a.j) + 1)
        };
        const struct dj_math_dd d =
            d_math_dd_add_d(d_math_dd_two_sum(t.high, -c), t.low);
        const struct dj_math_dd y = d_math_dd_add(d, d_math_dd_mul(t, e));

        return d_internal_math_exp_decide_dbl(
            y.high, y.low,
            ( ((y.high < 0.0) ? -y.high : y.high) +
              f ) * (1.0 / 1267650600228229401496703205376.0),
            (_a.e >= 1) ? _a.e : 0);
    }
}

// d_internal_math_exp_fixed_shr_dbl
//   _a 2^-_n, truncated, _n from 0 to 63.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_fixed_dbl
d_internal_math_exp_fixed_shr_dbl(
    struct dj_internal_math_exp_fixed_dbl _a,
    int                                   _n
)
{
    struct dj_internal_math_exp_fixed_dbl result = { { 0 } };
    const int q = _n / 16;
    const int b = _n % 16;
    int       i = 0;

    for (i = 0; (i + q) < 16; ++i)
    {
        const unsigned long up = ((i + q + 1) < 16)
            ? ((_a.limb[i + q + 1] << (16 - b)) & 0xFFFFul)
            : 0ul;

        result.limb[i] = (_a.limb[i + q] >> b) | up;
    }

    return result;
}

// d_internal_math_expm1_phase3_dbl
//   e^x - 1 from _x and _a in fixed point, correctly rounded: r and y =
// 2^(j/128) e^r 2^224 as exp's third phase takes them (section 3.2), within
// 51.4 units of 2^-224 of the exact value; then, where e >= 1, y less
// 2^(224 - e) exactly, rounded at 53 bits and scaled by 2^e, the 1 dropped
// past e = 224, where it lies below a unit; and where e <= 0, y 2^e
// truncated, less 2^224 exactly, its sign apart: within @B3@ of e^x - 1,
// relatively (proofs/expm1_phases.py).
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_expm1_phase3_dbl(
    double                              _x,
    struct dj_internal_math_exp_arg_dbl _a
)
{
    const struct dj_internal_math_exp_fixed_dbl x =
        d_internal_math_exp_fixed_of_dbl(_x);
    const struct dj_internal_math_exp_fixed_dbl c =
        d_internal_math_exp_ln2_times_dbl(_a.k);
    const bool below = d_internal_math_exp_fixed_less_dbl(x, c);
    const struct dj_internal_math_exp_fixed_dbl r =
        below ? d_internal_math_exp_fixed_sub_dbl(c, x)
              : d_internal_math_exp_fixed_sub_dbl(x, c);
    struct dj_internal_math_exp_fixed_dbl y =
        d_internal_math_exp_fixed_y_dbl(r, (_x < 0.0) != below, _a.j);

    if (_a.e >= 1)
    {
        if (_a.e <= 224)
        {
            struct dj_internal_math_exp_fixed_dbl one = { { 0 } };

            one.limb[(224 - _a.e) / 16] = 1ul << ((224 - _a.e) % 16);
            y = d_internal_math_exp_fixed_sub_dbl(y, one);
        }

        return d_internal_math_exp_fixed_round_to_dbl(y, _a.e);
    }

    {
        const struct dj_internal_math_exp_fixed_dbl z =
            d_internal_math_exp_fixed_shr_dbl(y, -_a.e);
        const struct dj_internal_math_exp_fixed_dbl one =
            d_internal_math_exp_fixed_of_dbl(1.0);

        return d_internal_math_exp_fixed_less_dbl(z, one)
            ? -d_internal_math_exp_fixed_round_to_dbl(
                  d_internal_math_exp_fixed_sub_dbl(one, z), 0)
            : d_internal_math_exp_fixed_round_to_dbl(
                  d_internal_math_exp_fixed_sub_dbl(z, one), 0);
    }
}

// d_internal_math_expm1_slow_dbl
//   e^_x - 1 by the second phase and, where it does not decide, the third:
// the few arguments the first leaves. Out of line, as exp's is.
D_MATH_FN_COLD double
d_internal_math_expm1_slow_dbl(
    double _x
)
{
    const struct dj_internal_math_exp_arg_dbl a =
        d_internal_math_exp_arg_of_dbl(_x);
    const struct dj_internal_math_exp_result_dbl two =
        d_internal_math_expm1_phase2_dbl(a);

    return two.decided ? two.value : d_internal_math_expm1_phase3_dbl(_x, a);
}
#endif  // !D_MATH_DBL_EVAL_WIDE

D_CONSTEXPR_CPP14_INLINE double
d_math_expm1_c_dbl(
    double _x
)
{
#if D_MATH_DBL_EVAL_WIDE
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
        return (double)-1;
    }

    // far above 0: the 1 lies below half of e^x's last place; the long
    // double kernel's e^x, as exp_pure refuses here (section 3.2): +inf well
    // past the largest finite result, +inf among them, so that k fits an
    // int, as chunk 50's exp_pure had it
    if (x > ((long double)(LDBL_MANT_DIG + 2) * 0.6931L))
    {
        if (x > ((long double)(DBL_MAX_EXP + 1) * 0.6932L))
        {
            return d_internal_math_infinity_dbl();
        }

        return d_internal_math_exp_scale_dbl(
            d_internal_math_exp_split_of_ldbl(x));
    }

    {
        const struct dj_internal_math_pair_ldbl result =
            d_internal_math_expm1_of_ldbl(x);

        return d_internal_math_round_pair_dbl(result.high, result.low);
    }
#else
    // the last argument whose exponential is finite, as exp's
    const double last = (6243314768165359.0 / 8796093022208.0);
    // 2^-54: at and below it in magnitude a value is its own
    const double tiny = 1.0 / 18014398509481984.0;
    // x^2: above 2^-108 and at most 38^2 just where 2^-54 < |x| <= 38, as
    // both are squares of doubles and rounding keeps the order
    const double xx   = _x * _x;

    // the common path: no NaN, no infinity, and no end of the range
    if ( (xx > (tiny * tiny)) && (xx <= 1444.0) )
    {
        // below 0.00265 in magnitude exp's k is 0: e^x - 1 near 0
        if (xx < 7.0e-6)
        {
            const struct dj_internal_math_exp_result_dbl tested =
                d_internal_math_expm1_test_dbl(
                    d_internal_math_expm1_near_dbl(_x));

            return tested.decided ? tested.value
                                  : d_internal_math_expm1_slow_dbl(_x);
        }

        {
            const struct dj_internal_math_exp_arg_dbl a =
                d_internal_math_exp_arg_of_dbl(_x);
            const struct dj_internal_math_exp_result_dbl one =
                d_internal_math_expm1_test_dbl(
                    d_internal_math_expm1_from_exp_dbl(a));

            if (one.decided)
            {
                return one.value;
            }

            // where the 1 cancels much of e^x, the first phase again, with
            // p and the 1 taken apart exactly
            if ( (a.e == 0) || (a.e == -1) )
            {
                const struct dj_internal_math_exp_result_dbl again =
                    d_internal_math_expm1_test_dbl(
                        d_internal_math_expm1_estimate_of_dbl(a));

                if (again.decided)
                {
                    return again.value;
                }
            }

            return d_internal_math_expm1_slow_dbl(_x);
        }
    }

    if (_x != _x)
    {
        return _x;
    }

    if (_x > last)
    {
        return d_internal_math_infinity_dbl();
    }

    // below -38, e^x is below 2^-54, half of the last place of the doubles
    // just above -1
    if (_x < -38.0)
    {
        return -1.0;
    }

    // at and below 2^-54 in magnitude, the zeros among them
    if ( (_x <= tiny) && (_x >= -tiny) )
    {
        return _x;
    }

    // from 38 to 709.78
    {
        const struct dj_internal_math_exp_result_dbl one =
            d_internal_math_expm1_test_dbl(d_internal_math_expm1_from_exp_dbl(
                d_internal_math_exp_arg_of_dbl(_x)));

        return one.decided ? one.value : d_internal_math_expm1_slow_dbl(_x);
    }
#endif  // D_MATH_DBL_EVAL_WIDE
}

D_INLINE double
d_math_expm1_dbl(
    double _x
)
{
@EXPM1_LIB@
}
"""

EXPM1_D_LIB_OURS = """#if !D_MATH_DBL_EVAL_WIDE
    return d_math_expm1_c_dbl(_x);
#elif D_ENV_LANG_IS_CPP11_OR_HIGHER
    return std::expm1(_x);
#elif defined(__cplusplus)
    // C++ before C++11 has no expm1: the pure-arithmetic form serves
    return d_math_expm1_c_dbl(_x);
#else
    return expm1(_x);
#endif  // !D_MATH_DBL_EVAL_WIDE"""

EXPM1_D_LIB_LIBRARY = """#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    return std::expm1(_x);
#elif defined(__cplusplus)
    // C++ before C++11 has no expm1: the pure-arithmetic form serves
    return d_math_expm1_c_dbl(_x);
#else
    return expm1(_x);
#endif"""

# the bounds proofs/expm1_phases.py proves
EXPM1_D_BOUNDS = {"p1n": "2^-68", "p1g": "2^-65.4", "p3": "2^-164"}


def expm1_d_section():
    """the double family's section 3.7 (S633), its constants filled in."""
    import textwrap
    from fractions import Fraction
    text = EXPM1_D_SECTION
    for n, fact in ((3, 6), (4, 24), (5, 120), (6, 720), (7, 5040)):
        m, e = exp_d_round(1, fact)
        assert abs(Fraction(m) * Fraction(2) ** e - Fraction(1, fact)) <= \
            Fraction(1, fact) / 2 ** 53
        text = text.replace("@E%d@" % n, exp_d_literal(m, e))
    text = text.replace("@EXPM1_LIB@", EXPM1_D_LIB_OURS if EXPM1_D_PLAIN_OURS
                        else EXPM1_D_LIB_LIBRARY)
    plain = ("expm1 is expm1_pure (ruling 12, S635), but where double is "
             "evaluated wider, where it is the C library's from C++11: C++ "
             "before C++11 has no expm1, and there it is expm1_pure."
             if EXPM1_D_PLAIN_OURS else
             "expm1 is the C library's; C++ before C++11 has none, and there "
             "it is expm1_pure.")
    text = text.replace("@PLAIN_TEXT@", plain)
    text = text.replace("@B1N@", EXPM1_D_BOUNDS["p1n"])
    text = text.replace("@B1G@", EXPM1_D_BOUNDS["p1g"])
    text = text.replace("@B3@", EXPM1_D_BOUNDS["p3"])
    head, rest = text.split("\n\n", 1)
    lines = head.split("\n")
    words = " ".join(l[3:] for l in lines[2:])
    head = "\n".join(lines[:2] + ["// " + l for l in textwrap.wrap(
        words, width=76, break_on_hyphens=False, break_long_words=False)])
    text = head + "\n\n" + rest
    assert "@" not in text, [l for l in text.splitlines() if "@" in l]
    return text


def expm1_d_swap(text):
    """the double family's text with its expm1 replaced (S633): section 3.7
    runs to the family's end."""
    a = text.index("// 3.7    Exponential less 1\n")
    return text[:a] + expm1_d_section()
