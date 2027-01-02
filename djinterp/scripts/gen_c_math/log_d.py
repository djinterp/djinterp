"""gen_c_math.log_d - the text of log_d.h (S439).

One module of scripts/gen_c_math_float.py, which runs them all; see it."""

from .power import (power)
from .exp_d import (exp_d_digits_literal, exp_d_hex_literal, exp_d_literal,
                    exp_d_round)


# -----------------------------------------------------------------------------
# exponential.h: the double family's natural logarithm, correctly rounded on
# doubles and pairs of doubles (chunk 52, S424)
# -----------------------------------------------------------------------------
# The constants are computed here with integers alone, each rounding checked
# to be the same at both ends of an interval that holds the exact value; the
# polynomials' coefficients are Sollya's (chunk 52's record,
# proofs/log_poly.sollya), and their error bounds and the three phases' are
# proven there (proofs/).

LOG_D_BITS = 520


def log_d_ln_fixed(num, den):
    """ln(num/den) times 2^LOG_D_BITS, num and den positive and num/den in
    [1/2, 2], as (value, error): 2 atanh(s), s = (num - den)/(num + den), its
    series in integers, each term truncated; the value within error units of
    the exact one."""
    a, d = abs(num - den), num + den
    one = 1 << LOG_D_BITS
    s = (a << LOG_D_BITS) // d          # below s 2^B by less than 1
    s2 = (a * a << LOG_D_BITS) // (d * d)
    total, power, k, cuts = 0, s, 1, 1
    while power:
        total += power // k
        power = (power * s2) >> LOG_D_BITS
        k += 2
        cuts += 2
    value = 2 * total
    # each power below its exact value by at most the number of steps so far,
    # each quotient by 1 more, the dropped tail below 1, all doubled
    error = 2 * (cuts * cuts + 2)
    return (value if num >= den else -value), error


def log_d_round_interval(lo, hi, scale, bits=53):
    """the value in [lo, hi] 2^-scale rounded to bits bits, as (m, e), checked
    to be the same at both ends."""
    a = exp_d_round(lo, 1 << scale, bits)
    b = exp_d_round(hi, 1 << scale, bits)
    assert a == b, "a rounding the interval leaves undecided"
    return a


# the inverses' significant bits: at most 26, so that m inv is exact by
# Dekker's product with m alone split (S432)
LOG_D_INV_BITS = 26


def log_d_constants():
    """ln2 in parts, and the table: for i from 0 to 128 the reciprocal inv_i
    of c_i = 1 + i/128 (of c_i/2 from i = 53) rounded to LOG_D_INV_BITS
    bits, 1 at 0 and 128, stored halved from 53 (so that m need not be),
    and -ln(inv_i) as a pair; also |-ln(inv_i)| 2^224 rounded down, as
    hexadecimal digits."""
    from fractions import Fraction
    B = LOG_D_BITS
    ln2, e2 = log_d_ln_fixed(2, 1)
    consts = {}
    parts = []
    rest_lo, rest_hi = ln2 - e2, ln2 + e2
    for name, bits in (("LN2H", 42), ("LN2M", 42), ("LN2L", 53)):
        m, e = log_d_round_interval(rest_lo, rest_hi, B, bits)
        v = Fraction(m) * Fraction(2) ** e
        consts[name] = exp_d_literal(m, e)
        parts.append(v)
        rest_lo -= int(v * (1 << B))
        rest_hi -= int(v * (1 << B))
    # phase 1's: ln2 - LN2H rounded to 53 bits
    vh = int(parts[0] * (1 << B))
    consts["LN2L1"] = exp_d_literal(*log_d_round_interval(ln2 - e2 - vh,
                                                          ln2 + e2 - vh, B))
    rows, digits = [], []
    for i in range(129):
        if i in (0, 128):
            inv = Fraction(1)
        else:
            num = 128 if i < 53 else 256
            m, e = exp_d_round(num, 128 + i, LOG_D_INV_BITS)
            inv = Fraction(m) * Fraction(2) ** e
        stored = inv / 2 if i >= 53 else inv
        if inv == 1:
            rows.append(("1.0" if i == 0 else exp_d_literal(1, -1), "0.0",
                         "0.0"))
            digits.append("0" * 56)
            continue
        # -ln(inv) = ln(1/inv)
        L, err = log_d_ln_fixed(inv.denominator, inv.numerator)
        mh, eh = log_d_round_interval(L - err, L + err, B)
        vh = int(Fraction(mh) * Fraction(2) ** eh * (1 << B))
        ml, el = log_d_round_interval(L - err - vh, L + err - vh, B)
        rows.append((exp_d_literal(*exp_d_round(stored.numerator,
                                                stored.denominator)),
                     exp_d_literal(mh, eh), exp_d_literal(ml, el)))
        lo_d = (abs(L) - err) >> (B - 224)
        hi_d = (abs(L) + err) >> (B - 224)
        assert lo_d == hi_d, "a digit the interval leaves undecided"
        digits.append("%056x" % lo_d)
    return consts, rows, "".join(digits)


# log_fast's table (S500): x = 2^k z, z in [0x1.6p-1, 0x1.6p0), as the
# bits of x less those of 0x1.6p-1 give them; row i, the bits of z's
# significand from the 46th, holds z in [0x1.6p-1 + i 2^-8, + 2^-8) for i
# below 80 and [1 + (i - 80) 2^-7, + 2^-7) from 80, with c the row's middle;
# inv a double near 1/c, chosen so that 1/inv = chi + clo within 2^-66, chi
# a double and clo a multiple of 2^-60, which makes z - chi - clo exact; L =
# -log(inv) as L1, a multiple of 2^-42 so that k LN2H + L1 is exact, and L2,
# the rest rounded.
LOG_D_FAST_CLO = 60
LOG_D_FAST_RES = 66


def log_d_fast_interval(i):
    """row i's z, as [lo, hi), exact."""
    from fractions import Fraction
    if i < 80:
        lo = Fraction(11, 16) + Fraction(i, 256)
        return lo, lo + Fraction(1, 256)
    lo = 1 + Fraction(i - 80, 128)
    return lo, lo + Fraction(1, 128)


def log_d_fast_rows():
    """log_fast's table: 128 rows of (inv, chi, clo, L1, L2), as literals,
    each value checked exact as written."""
    from fractions import Fraction
    B = LOG_D_BITS
    unit = Fraction(1, 1 << LOG_D_FAST_CLO)
    rows = []
    for i in range(128):
        lo, hi = log_d_fast_interval(i)
        c = (lo + hi) / 2
        m0, e0 = exp_d_round(c.denominator, c.numerator)
        ulp = Fraction(2) ** e0
        found = None
        for k in range(0, 4096):
            for step in ((k,) if k == 0 else (k, -k)):
                inv = (m0 + step) * ulp
                cp = 1 / inv
                mh, eh = exp_d_round(cp.numerator, cp.denominator)
                rem = cp - Fraction(mh) * Fraction(2) ** eh
                n = round(rem / unit)
                if abs(rem - n * unit) <= Fraction(1, 1 << LOG_D_FAST_RES):
                    found = (inv, mh, eh, n)
                    break
            if found:
                break
        assert found, "no inverse found for row %d" % i
        inv, mh, eh, n = found
        # -log(inv) = log(1/inv), 1/inv in [1/2, 2]
        cp = 1 / inv
        L, err = log_d_ln_fixed(cp.numerator, cp.denominator)
        lo_r = ((L - err) + (1 << (B - 43))) >> (B - 42)
        hi_r = ((L + err) + (1 << (B - 43))) >> (B - 42)
        assert lo_r == hi_r, "L1 undecided"
        l1 = lo_r
        ml, el = log_d_round_interval((L - err) - (l1 << (B - 42)),
                                      (L + err) - (l1 << (B - 42)), B)
        rows.append((exp_d_literal(*exp_d_round(inv.numerator,
                                                 inv.denominator)),
                     exp_d_literal(mh, eh),
                     exp_d_literal(*exp_d_round(n, 1 << LOG_D_FAST_CLO))
                     if n else "0.0",
                     exp_d_literal(*exp_d_round(l1, 1 << 42)) if l1 else
                     "0.0",
                     exp_d_literal(ml, el) if ml else "0.0"))
    return rows


# Sollya's coefficients (chunk 67's record, proofs/log_fast_poly.out):
# log_fast's A, degree 4, with log1p(r) = r + r^2 A(r) on the table's path,
# and B, degree 9, with log1p(r) = r - r^2/2 + r^3 B(r) near 1 (S500)
LOG_D_FAST_A = ["-0x1p-1", "0x1.55555555279e5p-2", "-0x1.ffffffff6fff5p-3",
                "0x1.999b07518cd5dp-3", "-0x1.5556e22399966p-3"]
LOG_D_FAST_B = ["0x1.5555555555558p-2", "-0x1.fffffffffff96p-3",
                "0x1.99999999886a5p-3", "-0x1.55555555b868cp-3",
                "0x1.249249ab35c54p-3", "-0x1.fffffd26a75acp-4",
                "0x1.c71994128709fp-4", "-0x1.999cc56cd59b5p-4",
                "0x1.778b51962f2e5p-4", "-0x1.55647c7f8e79p-4"]


# Sollya's coefficients (proofs/log_poly.out): phase 1's q, degree 6, with
# log1p(r) = r + r^2 q(r) (S432); phase 2's P, degree 10, its first five
# coefficients as pairs
LOG_D_Q = ["-0x1p-1", "0x1.5555555555556p-2", "-0x1.0000000000002p-2",
           "0x1.99999998dddd4p-3", "-0x1.5555555420254p-3",
           "0x1.2493cf3e41b7fp-3", "-0x1.0001c201fc422p-3"]
LOG_D_P = [("0x1.5555555555555p-2", "0x1.5555555555555p-56"),
           ("-0x1p-2", "-0x1.92438p-91"),
           ("0x1.999999999999ap-3", "-0x1.9999999760c7p-57"),
           ("-0x1.5555555555555p-3", "-0x1.554d79f1fd72cp-57"),
           ("0x1.2492492492492p-3", "0x1.247c7c5ea07ap-57"),
           ("-0x1.000000000000bp-3", None), ("0x1.c71c71c71c745p-4", None),
           ("-0x1.999999967504fp-4", None), ("0x1.745d174176c9ap-4", None),
           ("-0x1.555879eab4efap-4", None), ("0x1.3b17310bb3497p-4", None)]

# log_fast's bounds, in ulps, proven in chunk 67's record (proofs/)
LOG_D_FAST_BOUNDS = {"all": "0.53", "near1": "0.52", "table": "0.53"}

# the bounds proven in chunks 52's and 54's records (proofs/)
LOG_D_BOUNDS = {"p1a": "2^-66.4", "p1": "2^-59.9", "qerr": "2^-65.05",
                "ka": 90, "kappa": (11, 1 << 55),
                "kappa_text": "11 2^-55",
                "p2": "2^-101.4", "p3": "2^-165.8", "p3u": "36.1"}


def log_d_table_macro(rows):
    """the table as a macro's initializer, one value a line."""
    out = ["#define D_INTERNAL_MATH_LN_TABLE_DBL" + " " * 45 + "\\",
           "    {" + " " * 74 + "\\"]
    values = [v for row in rows for v in row]
    for k, v in enumerate(values):
        text = "        " + v + ("" if k + 1 == len(values) else ",")
        out.append(text + " " * (79 - len(text)) + "\\")
    out.append("    }")
    return "\n".join(out)

LOG_D_SECTION = r"""// 3.3    Natural logarithm
//------------------------------------------------------------------------------
// log_c is the natural logarithm correctly rounded, in double arithmetic
// alone - no long double and no C library - and a constant expression from
// C++14 (S424). x = m 2^e, m in [1, 2), a subnormal first lifted by 2^54; i,
// from 0 to 128, picks the c = 1 + i/128 nearest m, and from c > sqrt(2), i
// from 53, c is halved and e raised by 1; then log(x) = e ln2 + L +
// log1p(r), with inv a number of 26 bits within 2^-26 of 1/c, relatively,
// L = -log(inv) from a table of 129 triples, the table holding inv halved
// from 53 so that m is never halved, and r = m inv - 1 exactly as a pair,
// m inv taken by Dekker's product with m alone split, |r| < 2^-8 (S432).
// Three phases follow, each with a bound proven in chunks 52's and 54's
// records (proofs/), each giving its result where the interval its bound
// allows rounds one way, as Ziv's method has it: phase 1, in doubles, within
// 2^-@KA@ of the result plus @KAPPA_TEXT@ rh^2, @B1@ of the logarithm at
// worst, answers all but some 0.4% of arguments within 2^-7 of 1 and nearly
// every other; phase 2, in pairs of doubles (dd.h), within @B2@; phase 3, in
// fixed point of 256 bits, within @B3@, far closer than a double's logarithm
// is known to come to a rounding boundary - the hardest case known, Lefevre
// and Muller's x = 0x1.62a88613629b6p+678, lies 2^-118.0 of its logarithm
// from one. The bounds hold whether or not the compiler fuses a multiply
// and an add (math_common.h, section 5). NaN and +inf are their own
// logarithms, log(+-0) is -inf, a negative x gives NaN, and log(1) is +0.
// Where double is evaluated wider than double, a 32-bit x87, log_c refuses
// to compile: build with -msse2 -mfpmath=sse (math_common.h,
// D_MATH_DBL_REFUSE). log's library body is log_c, as ruling 12 makes a
// double function ours once its correctly rounded body is within about twice
// the C library's time (S496), but where D_CFG_MATH_LIBRARY is 1 or double is
// evaluated wider than double, where it is the C library's (S497).

// D_INTERNAL_MATH_LN_TABLE_DBL
//   for i from 0 to 128, at 3 i: inv, 1 at 0 and 128, otherwise 1/c (below
// 53) or 2/c (from 53) rounded to 26 significant bits, halved from 53 (S432);
// at 3 i + 1 and 3 i + 2 -log(inv), inv unhalved, as a pair, within 2^-106 of
// it, relatively; each exact as written (chunk 54's record,
// proofs/log_consts.py).
@TABLE@

#ifdef __cplusplus
// dj_internal_math_ln_table_dbl
//   struct: the table as a template's static member, as exp_c's is (S420).
template <int Unused>
struct dj_internal_math_ln_table_dbl
{
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    static constexpr double value[387] = D_INTERNAL_MATH_LN_TABLE_DBL;
#else
    static const double value[387];
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
};

#if !D_ENV_LANG_IS_CPP11_OR_HIGHER
template <int Unused>
const double dj_internal_math_ln_table_dbl<Unused>::value[387] =
    D_INTERNAL_MATH_LN_TABLE_DBL;
#elif !D_ENV_LANG_IS_CPP17_OR_HIGHER
template <int Unused>
constexpr double dj_internal_math_ln_table_dbl<Unused>::value[387];
#endif
#endif  // __cplusplus

// d_internal_math_ln_t_dbl
//   the table's _index-th value. In C a function's own table, so that a
// translation unit that never reaches it holds none.
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_ln_t_dbl(
    int _index
)
{
#ifdef __cplusplus
    return dj_internal_math_ln_table_dbl<0>::value[_index];
#else
    static const double table[387] = D_INTERNAL_MATH_LN_TABLE_DBL;

    return table[_index];
#endif  // __cplusplus
}

// dj_internal_math_ln_split_dbl
//   struct: a positive normal double as m 2^e, m in [1, 2); i, the integer
// nearest 128 (m - 1); and mh, m's high part, by which m inv is taken
// exactly (d_internal_math_ln_product_dbl).
struct dj_internal_math_ln_split_dbl
{
    double m;
    double mh;
    int    e;
    int    i;
};

#if ( ( !defined(__cplusplus) && defined(UINT64_MAX) ) ||                     \
      ( defined(__cplusplus) && defined(UINT64_MAX) &&                         \
        defined(D_INTERNAL_MATH_HAS_BIT_CAST) ) )
    // D_INTERNAL_MATH_LN_BITS_DBL
    //   1 where log_c reads a double's bits: in C with a 64-bit integer, by a
    // union, and in C++ by __builtin_bit_cast, a constant expression. A test
    // may define it 0 first, to take the other path where it is 1.
    #ifndef D_INTERNAL_MATH_LN_BITS_DBL
        #define D_INTERNAL_MATH_LN_BITS_DBL 1
    #endif
#else
    #undef D_INTERNAL_MATH_LN_BITS_DBL
    #define D_INTERNAL_MATH_LN_BITS_DBL 0
#endif

#if D_INTERNAL_MATH_LN_BITS_DBL
// d_internal_math_ln_bits_dbl
//   _v's bits.
D_CONSTEXPR_CPP14_INLINE uint64_t
d_internal_math_ln_bits_dbl(
    double _v
)
{
#ifdef __cplusplus
    return __builtin_bit_cast(uint64_t, _v);
#else
    union
    {
        uint64_t bits;
        double   value;
    } v = { 0 };

    v.value = _v;

    return v.bits;
#endif  // __cplusplus
}

// d_internal_math_ln_double_dbl
//   the double whose bits are _bits.
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_ln_double_dbl(
    uint64_t _bits
)
{
#ifdef __cplusplus
    return __builtin_bit_cast(double, _bits);
#else
    union
    {
        uint64_t bits;
        double   value;
    } v = { 0 };

    v.bits = _bits;

    return v.value;
#endif  // __cplusplus
}
#endif  // D_INTERNAL_MATH_LN_BITS_DBL

// d_internal_math_ln_split_dbl
//   a positive normal _v as m 2^e, m in [1, 2), exactly, with i and mh.
// Where the language reads a double's bits, from them alone: m's 52 bits
// below its leading one are f, so that 128 (m - 1) + 1/2 is (f + 2^44)
// 2^-45 and i that shifted by 45, and mh is m with f's last 26 bits cleared,
// of 27 significant bits, m - mh of at most 26. Elsewhere by float_order.h's
// binade search, i from 128 (m - 1) + 1/2, a multiple of 2^-45 below 128.5,
// and mh by Veltkamp's split, of 26 bits (S495).
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_ln_split_dbl
d_internal_math_ln_split_dbl(
    double _v
)
{
    struct dj_internal_math_ln_split_dbl result = { 1.0, 1.0, 0, 0 };
#if D_INTERNAL_MATH_LN_BITS_DBL
    const uint64_t bits = d_internal_math_ln_bits_dbl(_v);
    const uint64_t f    = bits & ((((uint64_t)1) << 52) - 1);
    const uint64_t one  = ((uint64_t)1023) << 52;

    result.e  = (int)((bits >> 52) & 0x7FFu) - 1023;
    result.i  = (int)((f + (((uint64_t)1) << 44)) >> 45);
    result.m  = d_internal_math_ln_double_dbl(f | one);
    result.mh = d_internal_math_ln_double_dbl(
        (f & ~((((uint64_t)1) << 26) - 1)) | one);
#else
    const struct dj_internal_math_binade_dbl b =
        d_internal_math_binade_of_dbl(_v);
    const double m = _v / b.power;
    const double t = d_internal_math_veltkamp_dbl() * m;

    result.e  = b.exponent;
    result.i  = (int)(((m - 1.0) * 128.0) + 0.5);
    result.m  = m;
    result.mh = t - (t - m);
#endif  // D_INTERNAL_MATH_LN_BITS_DBL

    return result;
}

// d_internal_math_ln_normal_dbl
//   whether _v is a positive normal finite double, every double but the
// rest: from its bits by one unsigned comparison where the language reads
// them, by two comparisons elsewhere (S495).
D_CONSTEXPR_CPP14_INLINE bool
d_internal_math_ln_normal_dbl(
    double _v
)
{
#if D_INTERNAL_MATH_LN_BITS_DBL
    return ( (d_internal_math_ln_bits_dbl(_v) - (((uint64_t)1) << 52)) <
             (((uint64_t)0x7FE) << 52) );
#else
    return ( (_v >= DBL_MIN) &&
             (_v <= DBL_MAX) );
#endif  // D_INTERNAL_MATH_LN_BITS_DBL
}

// dj_internal_math_ln_arg_dbl
//   struct: x reduced: log(x) = e ln2 + L_i + log1p(rh + rl), exactly, L_i =
// -log(inv_i); |rh + rl| < 2^-8, rl within half of rh's last place.
struct dj_internal_math_ln_arg_dbl
{
    int    e;
    int    i;   // 0 to 128
    double rh;
    double rl;
};

// d_internal_math_ln_product_dbl
//   _m _inv exactly, as high + low, high its rounding, _inv of at most 26
// significant bits: the low part by a fused multiply-add where the target
// has one, and otherwise by Dekker's product with _m alone split, at _mh,
// so that both give the same bits as d_math_dd_two_product (S432). _mh of
// at most 27 significant bits and _m - _mh of at most 26, each product by
// _inv is exact; mh inv less high is a multiple of 2^-53 below 2^-25, and
// exact; that plus (m - mh) inv is m inv - high, a multiple of 2^-79 at most
// 2^-53, exact too (S495; chunk 66's record, proofs/).
D_CONSTEXPR_CPP14_INLINE struct dj_math_dd
d_internal_math_ln_product_dbl(
    double _m,
    double _mh,
    double _inv
)
{
    struct dj_math_dd result = { 0.0, 0.0 };

#if D_MATH_DBL_FMA
    if (D_MATH_RUN_TIME())
    {
        result.high = _m * _inv;
        result.low  = D_MATH_DBL_FMA_OF(_m, _inv, -result.high);

        return result;
    }
#endif  // D_MATH_DBL_FMA

    {
        const double high = _m * _inv;

        result.high = high;
        result.low  = ((_mh * _inv) - high) + ((_m - _mh) * _inv);

        return result;
    }
}

// d_internal_math_ln_arg_of_dbl
//   _v 2^_lift, _v positive, normal and finite, reduced. i is the integer
// nearest (m - 1) 128, so that |m - c| <= 1/256. From i = 53 the table holds
// inv halved, so that m times it is m/2 times inv, exactly, and e is raised
// by 1 (S432). m inv is exact as a pair; its high part lies within 2^-7 of
// 1, so that it minus 1 is exact (Sterbenz's lemma), and at least the low
// part's place, or 0, so that Fast2Sum is exact: r = m inv - 1, a multiple
// of 2^-106, of which rh and rl are each a multiple too.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_ln_arg_dbl
d_internal_math_ln_arg_of_dbl(
    double _v,
    int    _lift
)
{
    const struct dj_internal_math_ln_split_dbl s =
        d_internal_math_ln_split_dbl(_v);
    const int    i = s.i;
    const struct dj_math_dd p = d_internal_math_ln_product_dbl(
        s.m, s.mh, d_internal_math_ln_t_dbl(3 * i));
    const struct dj_math_dd r = d_math_dd_fast_two_sum(p.high - 1.0, p.low);
    struct dj_internal_math_ln_arg_dbl result = { 0, 0, 0.0, 0.0 };

    result.e  = (s.e + _lift) + ((i >= 53) ? 1 : 0);
    result.i  = i;
    result.rh = r.high;
    result.rl = r.low;

    return result;
}

// d_internal_math_ln_decide_dbl
//   _yh + _yl rounded once, where the exact value is within _err of it less
// the rounding of _yl -+ _err, which the bounds leave room for: decided
// where both ends of the interval round alike. The logarithm of a double is
// neither subnormal nor past the largest double.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_result_dbl
d_internal_math_ln_decide_dbl(
    double _yh,
    double _yl,
    double _err
)
{
    struct dj_internal_math_exp_result_dbl result = { false, 0.0 };
    const double low  = _yh + (_yl - _err);
    const double high = _yh + (_yl + _err);

    if (low == high)
    {
        result.decided = true;
        result.value   = low;
    }

    return result;
}

// d_internal_math_ln_estimate_of_dbl
//   log(x) from _a in doubles, as a pair and its bound: E = e LN2H, exact
// (LN2H of 42 bits, |e| < 1100), and L_i's high part, then rh, taken
// exactly by Fast2Sum, |E| >=
// |L_i| where e is not 0 and |L_i| >= 2^-8 > |rh| where i is neither 0 nor
// 128, either 0 otherwise; log1p(rh) = rh + rh^2 q(rh), q of degree 6
// (Sollya's), within @QERR@ of (log1p(rh) - rh)/rh^2; rl adds rl (1 - rh);
// the low parts summed (S432). The computed pair lies within 2^-@KA@ of the
// result plus @KAPPA_TEXT@ rh^2 of log(x), less the rounding of lo -+ err,
// in each of three cases - e not 0; e 0 and i neither 0 nor 128; e 0 and
// i 0 or 128, where r = x - 1 - (proofs/log_phase1_*.g): within @B1A@ of
// it, relatively, where e is not 0, and @B1@ in the worst case. The
// first phase of log2 and log10 takes it too (S621).
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_estimate_dbl
d_internal_math_ln_estimate_of_dbl(
    struct dj_internal_math_ln_arg_dbl _a
)
{
    // ln2's first 42 bits, and the rest rounded
    const double ln2h  = @LN2H@;
    const double ln2l1 = @LN2L1@;
    const double q0    = @Q0@;
    const double q1    = @Q1@;
    const double q2    = @Q2@;
    const double q3    = @Q3@;
    const double q4    = @Q4@;
    const double q5    = @Q5@;
    const double q6    = @Q6@;
    const double e     = (double)_a.e;
    const double rh    = _a.rh;
    const double rl    = _a.rl;
    const struct dj_math_dd a = d_math_dd_fast_two_sum(
        e * ln2h, d_internal_math_ln_t_dbl((3 * _a.i) + 1));
    const struct dj_math_dd b = d_math_dd_fast_two_sum(a.high, rh);
    const double r2    = rh * rh;
    const double q     =
        q0 + (rh * (q1 + (rh * (q2 + (rh * (q3 + (rh * (q4 + (rh * (q5 +
        (rh * q6)))))))))));
    const double lo    =
        ( ( (a.low + b.low) + (d_internal_math_ln_t_dbl((3 * _a.i) + 2) +
                               (e * ln2l1)) ) +
          (rl * (1.0 - rh)) ) +
        (r2 * q);
    // the test's room: 2^-@KA@ of the result, and @KAPPA_TEXT@ of rh^2, the
    // part of the error that grows with it (S432)
    const double room1 = @EA@;
    const double room2 = @KAPPA@;
    // |b.high| as the greater of it and its negation, a negation and a
    // maximum where a comparison took five instructions (S495)
    struct dj_internal_math_exp_estimate_dbl result = { 0.0, 0.0, 0.0 };

    result.high = b.high;
    result.low  = lo;
    result.err  = (((b.high > -b.high) ? b.high : -b.high) * room1) +
                  (r2 * room2);

    return result;
}

// d_internal_math_ln_phase1_dbl
//   log(x) from _a in doubles: the estimate, rounded where its bound
// allows.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_result_dbl
d_internal_math_ln_phase1_dbl(
    struct dj_internal_math_ln_arg_dbl _a
)
{
    const struct dj_internal_math_exp_estimate_dbl one =
        d_internal_math_ln_estimate_of_dbl(_a);

    return d_internal_math_ln_decide_dbl(one.high, one.low, one.err);
}

// d_internal_math_ln_pair2_dbl
//   log(x) from _a in pairs of doubles: log1p(rh) = rh - rh^2/2 + rh^3
// P(rh), P of degree 10 (Sollya's), within 2^-101.8, its tail in doubles and
// its first coefficients as pairs; rl adds rl/(1 + rh); e ln2 from ln2 in
// three parts, the first two of 42 bits, so that their products by e are
// exact; then e ln2 + L_i, and the logarithm of 1 + r added. Within
// @B2@ of log(x), relatively, in each of phase 1's three cases (proofs/
// log_phase2_*.g). The second phase tests it against 2^-100 times its
// high part; log2's and log10's take it too (S621).
D_CONSTEXPR_CPP14_INLINE struct dj_math_dd
d_internal_math_ln_pair2_dbl(
    struct dj_internal_math_ln_arg_dbl _a
)
{
    const double ln2h = @LN2H@;
    const double ln2m = @LN2M@;
    const double ln2l =
        @LN2L@;
    const struct dj_math_dd p0 = {
        @P0H@,
        @P0L@
    };
    const struct dj_math_dd p1 = {
        @P1H@,
        @P1L@
    };
    const struct dj_math_dd p2 = {
        @P2H@,
        @P2L@
    };
    const struct dj_math_dd p3 = {
        @P3H@,
        @P3L@
    };
    const struct dj_math_dd p4 = {
        @P4H@,
        @P4L@
    };
    const double p5 = @P5@;
    const double p6 = @P6@;
    const double p7 = @P7@;
    const double p8 = @P8@;
    const double p9 = @P9@;
    const double p10 = @P10@;
    const double e  = (double)_a.e;
    const double rh = _a.rh;
    const double t  =
        p5 + (rh * (p6 + (rh * (p7 + (rh * (p8 + (rh * (p9 + (rh * p10)))))))));
    // P = p0 + rh (p1 + rh (p2 + rh (p3 + rh (p4 + rh t))))
    const struct dj_math_dd w4 =
        d_math_dd_add(p4, d_math_dd_mul_d(d_math_dd_of(t), rh));
    const struct dj_math_dd w3 = d_math_dd_add(p3, d_math_dd_mul_d(w4, rh));
    const struct dj_math_dd w2 = d_math_dd_add(p2, d_math_dd_mul_d(w3, rh));
    const struct dj_math_dd w1 = d_math_dd_add(p1, d_math_dd_mul_d(w2, rh));
    const struct dj_math_dd w0 = d_math_dd_add(p0, d_math_dd_mul_d(w1, rh));
    const struct dj_math_dd r2 = d_math_dd_two_product(rh, rh);
    const struct dj_math_dd r3 = d_math_dd_mul_d(r2, rh);
    // -rh^2/2, exactly
    const struct dj_math_dd h  = { r2.high * -0.5, r2.low * -0.5 };
    // rh - rh^2/2 + rh^3 P, then + rl/(1 + rh)
    const struct dj_math_dd l1 = d_math_dd_add_d(
        d_math_dd_add(d_math_dd_add_d(h, rh), d_math_dd_mul(r3, w0)),
        _a.rl / (1.0 + rh));
    // e ln2, then + L_i
    const struct dj_math_dd el = d_math_dd_add_d(
        d_math_dd_two_sum(e * ln2h, e * ln2m), e * ln2l);
    const struct dj_math_dd tl = { d_internal_math_ln_t_dbl((3 * _a.i) + 1),
                                   d_internal_math_ln_t_dbl((3 * _a.i) + 2) };

    return d_math_dd_add(d_math_dd_add(el, tl), l1);
}

// d_internal_math_ln_phase2_dbl
//   log(x) from _a in pairs of doubles: the pair, rounded where 2^-100 of
// its high part either side allows.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_result_dbl
d_internal_math_ln_phase2_dbl(
    struct dj_internal_math_ln_arg_dbl _a
)
{
    const struct dj_math_dd y = d_internal_math_ln_pair2_dbl(_a);

    return d_internal_math_ln_decide_dbl(
        y.high, y.low,
        ((y.high < 0.0) ? -y.high : y.high) *
            (1.0 / 1267650600228229401496703205376.0));
}
"""

LOG_D_SECTION_3 = r"""
// The third phase computes in fixed point, as exp_c's does (section 3.2),
// with its values and their operations: e ln2 is |128 e| ln2/128 from ln2/128
// at 240 bits, truncated; |L_i| is held to 224 bits, as digits (below); r =
// rh + rl exactly, a multiple of 2^-106; log1p(r) by its series, summed
// until its terms vanish, each power and each quotient truncated; the
// positive parts and the negative ones apart, then taken from each other:
// within @B3U@ units of 2^-224 of log(x), on either side, which is less
// than @B3@ of it, |log(x)| being at least 2^-53 (proofs/log_phase3.py).
// That is far below the 2^-118.0 by which the hardest known argument's
// logarithm misses a rounding boundary, relatively, so the computed value
// rounds as the exact one does.

// D_INTERNAL_MATH_LN_DIGITS_A_DBL, D_INTERNAL_MATH_LN_DIGITS_B_DBL
//   the third phase's digits, in hexadecimal: for i from 0 to 128,
// |-log(inv_i)| times 2^224, rounded down, in 56 digits each; i from 0 to 64
// in the first literal, 3,640 digits, the rest in the second, each within
// C99's 4,095 characters.
#define D_INTERNAL_MATH_LN_DIGITS_A_DBL                                          \
@DIGITS_A@

#define D_INTERNAL_MATH_LN_DIGITS_B_DBL                                          \
@DIGITS_B@

// d_internal_math_ln_digits_dbl
//   |L_i| times 2^224 from its 56 digits: limbs from the last digit up, each
// of 4 digits.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_fixed_dbl
d_internal_math_ln_digits_dbl(
    int _i
)
{
    struct dj_internal_math_exp_fixed_dbl result = { { 0 } };
    int k = 0;

    for (k = 0; k < 56; ++k)
    {
        const int  at    = (56 * _i) + k;
        const char c     = (at < 3640)
            ? D_INTERNAL_MATH_LN_DIGITS_A_DBL[at]
            : D_INTERNAL_MATH_LN_DIGITS_B_DBL[at - 3640];
        const int  place = 55 - k;
        const unsigned long digit = (c <= '9')
            ? (unsigned long)(c - '0')
            : (unsigned long)((c - 'a') + 10);

        result.limb[place / 4] |= digit << (4 * (place % 4));
    }

    return result;
}

// dj_internal_math_ln_fixed_dbl
//   struct: |log(x)| in fixed point and its sign (S621).
struct dj_internal_math_ln_fixed_dbl
{
    struct dj_internal_math_exp_fixed_dbl value;
    bool                                  negative;
};

// d_internal_math_ln_fixed_from_dbl
//   e ln2 + L_i + log1p(r) in fixed point, |r| = _r 2^-224 below 2^-8, r
// negative where _negative: the positive parts in up and the negative ones
// in down - e ln2 of e's sign, L_i positive below 53 and negative from 53,
// and log1p(r)'s terms, r^k/k, each of the sign (-1)^(k+1) r^k has; then
// |up - down| and its sign. The third phases of log, log2, log10 and log1p
// take it (S621, S627).
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_ln_fixed_dbl
d_internal_math_ln_fixed_from_dbl(
    int                                   _e,
    int                                   _i,
    struct dj_internal_math_exp_fixed_dbl _r,
    bool                                  _negative
)
{
    struct dj_internal_math_exp_fixed_dbl up   = { { 0 } };
    struct dj_internal_math_exp_fixed_dbl down = { { 0 } };
    const struct dj_internal_math_exp_fixed_dbl l =
        d_internal_math_ln_digits_dbl(_i);
    const struct dj_internal_math_exp_fixed_dbl r = _r;
    const bool negative = _negative;
    struct dj_internal_math_exp_fixed_dbl power = r;
    unsigned long k = 1;

    if (_e > 0)
    {
        up = d_internal_math_exp_ln2_times_dbl(128.0 * (double)_e);
    }
    else if (_e < 0)
    {
        down = d_internal_math_exp_ln2_times_dbl(128.0 * (double)_e);
    }

    if (_i < 53)
    {
        up = d_internal_math_exp_fixed_add_dbl(up, l);
    }
    else
    {
        down = d_internal_math_exp_fixed_add_dbl(down, l);
    }

    for (k = 1; k < 64; ++k)
    {
        const struct dj_internal_math_exp_fixed_dbl term =
            d_internal_math_exp_fixed_div_dbl(power, k);

        if (d_internal_math_exp_fixed_bits_dbl(term) == 0)
        {
            break;
        }

        if (negative || ((k % 2) == 0))
        {
            down = d_internal_math_exp_fixed_add_dbl(down, term);
        }
        else
        {
            up = d_internal_math_exp_fixed_add_dbl(up, term);
        }

        power = d_internal_math_exp_fixed_mul_dbl(power, r);
    }

    {
        struct dj_internal_math_ln_fixed_dbl result = { { { 0 } }, false };

        result.negative = d_internal_math_exp_fixed_less_dbl(up, down);
        result.value    = result.negative
            ? d_internal_math_exp_fixed_sub_dbl(down, up)
            : d_internal_math_exp_fixed_sub_dbl(up, down);

        return result;
    }
}

// d_internal_math_ln_fixed_of_dbl
//   log(x) from _a in fixed point: |r| from rh and rl, multiples of 2^-106
// below 2^-8, each exact in fixed point, |rl| below |rh| where rh is not 0
// and 0 where it is, r of rh's sign; then e ln2 + L_i + log1p(r). The third
// phases of log, log2 and log10 take it (S621).
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_ln_fixed_dbl
d_internal_math_ln_fixed_of_dbl(
    struct dj_internal_math_ln_arg_dbl _a
)
{
    const struct dj_internal_math_exp_fixed_dbl h =
        d_internal_math_exp_fixed_of_dbl(_a.rh);
    const struct dj_internal_math_exp_fixed_dbl g =
        d_internal_math_exp_fixed_of_dbl(_a.rl);

    return d_internal_math_ln_fixed_from_dbl(
        _a.e, _a.i,
        ((_a.rh < 0.0) == (_a.rl < 0.0))
            ? d_internal_math_exp_fixed_add_dbl(h, g)
            : d_internal_math_exp_fixed_sub_dbl(h, g),
        _a.rh < 0.0);
}

// d_internal_math_ln_round_dbl
//   _d 2^-224, of the sign _negative, rounded at 53 bits: the logarithm of
// a double in any base, at least 2^-53 in size and below 2^11 unless 0, or
// log1p of one at least 2^-54 in size, at least 2^-55 in size; never
// subnormal (S621, S627).
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_ln_round_dbl(
    struct dj_internal_math_exp_fixed_dbl _d,
    bool                                  _negative
)
{
    const int    place = d_internal_math_exp_fixed_bits_dbl(_d) - 53;
    const double m     = d_internal_math_exp_fixed_round_dbl(_d, place);
    // m 2^(place - 224), place - 224 between -107 and -42
    const double value = d_internal_math_exp_times_pow2_dbl(m, place - 224);

    return _negative ? -value : value;
}

// d_internal_math_ln_phase3_dbl
//   log(x) from _a in fixed point, correctly rounded: up - down rounded at
// 53 bits, as the exact value is: no rounding boundary is known to lie so
// close (the note above).
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_ln_phase3_dbl(
    struct dj_internal_math_ln_arg_dbl _a
)
{
    const struct dj_internal_math_ln_fixed_dbl f =
        d_internal_math_ln_fixed_of_dbl(_a);

    return d_internal_math_ln_round_dbl(f.value, f.negative);
}

// d_internal_math_ln_slow_dbl
//   log(_x 2^_lift), _x positive, normal and finite, by the second phase
// and, where it does not decide, the third: the arguments the first leaves.
// Out of line, so that log_c's common path, inlined into its callers, keeps
// the small frame the first phase needs.
D_MATH_FN_COLD double
d_internal_math_ln_slow_dbl(
    double _x,
    int    _lift
)
{
    const struct dj_internal_math_ln_arg_dbl a =
        d_internal_math_ln_arg_of_dbl(_x, _lift);
    const struct dj_internal_math_exp_result_dbl two =
        d_internal_math_ln_phase2_dbl(a);

    return two.decided ? two.value : d_internal_math_ln_phase3_dbl(a);
}

// d_internal_math_ln_of_dbl
//   log(_x 2^_lift), _x positive, normal and finite: phase 1's result,
// where it decides the rounding; else the slow phases'.
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_ln_of_dbl(
    double _x,
    int    _lift
)
{
    const struct dj_internal_math_exp_result_dbl one =
        d_internal_math_ln_phase1_dbl(d_internal_math_ln_arg_of_dbl(_x, _lift));

    return one.decided ? one.value : d_internal_math_ln_slow_dbl(_x, _lift);
}

// d_math_log_c_dbl
//   log(_x), correctly rounded; see above. A positive normal _x, every
// double but the rest, is taken in one test (S432); log(1) is +0 as the
// phases give it.
D_CONSTEXPR_CPP14_INLINE double
d_math_log_c_dbl(
    double _x
)
{
    // 2^54, by which a subnormal is lifted into the normal range
    const double lift = 18014398509481984.0;

    D_MATH_DBL_REFUSE(_x)

    if (d_internal_math_ln_normal_dbl(_x))
    {
        return d_internal_math_ln_of_dbl(_x, 0);
    }

    // NaN and +inf are their own logarithms
    if ( (_x != _x) ||
         (_x > DBL_MAX) )
    {
        return _x;
    }

    // zero, of either sign, has -inf
    if (_x == 0.0)
    {
        return -d_internal_math_infinity_dbl();
    }

    // a negative value has none
    if (_x < 0.0)
    {
        return d_internal_math_nan_dbl();
    }

    // a positive subnormal, lifted
    return d_internal_math_ln_of_dbl(_x * lift, -54);
}

// d_math_log_dbl
//   log(_x), correctly rounded: log_c; the C library's where double is
// evaluated wider than double; see above.
D_INLINE double
d_math_log_dbl(
    double _x
)
{
#if !D_MATH_DBL_EVAL_WIDE
    return d_math_log_c_dbl(_x);
#elif defined(__cplusplus)
    return std::log(_x);
#else
    return log(_x);
#endif  // !D_MATH_DBL_EVAL_WIDE
}

// log_fast is the natural logarithm within @LFBOUND@ of an ulp, at the C
// library's time, for a caller who wants that time rather than the correct
// rounding (S500), as exp_fast is for e^x: glibc's method, in this file's
// arithmetic, with its own table and polynomials. A positive normal x within
// [1 - 2^-4, 1 + 0x1.09p-4) takes r = x - 1, exact, and log1p(r) as r -
// r^2/2 + r^3 B(r), B of degree 9, r^2/2 split so that r + -r^2/2 is a pair
// before the last sum; every other positive normal x, x = 2^k z, z in
// [0x1.6p-1, 0x1.6p0) and row i from its bits less those of 0x1.6p-1, then r
// = (z - chi - clo) inv, z - chi - clo exact, inv a double near 1/c with
// 1/inv = chi + clo within 2^-66, so that r is within 2^-61.8 of z inv - 1,
// |r| < 2^-8, and log(x) = (k LN2H + L1) + r + (k LN2L + L2) + r^2 A(r), A
// of degree 4, k LN2H + L1 exact, the result at least 2^-4 there.
// The bounds hold whether or not the compiler fuses a multiply and an add
// (chunk 67's record, proofs/). A subnormal, zero, negative, infinite or NaN
// x, log_c's answer, and log_c's too where the language cannot read a
// double's bits (D_INTERNAL_MATH_LN_BITS_DBL); where double is evaluated wider
// than double, the C library's log. Double alone: no float, long double or
// C++ overload, and never a constant expression (S501). It is the C
// library's log too where cfg_exponential.h's D_CFG_MATH_LOG_FAST says so,
// for the build; d_math_log_fast_with_dbl takes either form call by call, at
// run time, as its argument names it (S505, S506).

// D_INTERNAL_MATH_LN_FAST_TABLE_DBL
//   log_fast's: for i from 0 to 127, row i holding z in [0x1.6p-1 + i 2^-8,
// + 2^-8) below 80 and [1 + (i - 80) 2^-7, + 2^-7) from 80, c its middle: at
// 5 i inv, a double near 1/c whose reciprocal is chi + clo within 2^-66; at
// 5 i + 1 chi, a double, and at 5 i + 2 clo, a multiple of 2^-60; at 5 i + 3
// and 5 i + 4 L1 and L2, -log(inv) as L1, a multiple of 2^-42, and the rest
// rounded, within 2^-96 of it; each exact as written (chunk 67's record,
// proofs/log_fast_consts.py).
@FAST_TABLE@

#ifdef __cplusplus
// dj_internal_math_ln_fast_table_dbl
//   struct: log_fast's table as a template's static member, as log_c's is.
template <int Unused>
struct dj_internal_math_ln_fast_table_dbl
{
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    static constexpr double value[640] = D_INTERNAL_MATH_LN_FAST_TABLE_DBL;
#else
    static const double value[640];
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
};

#if !D_ENV_LANG_IS_CPP11_OR_HIGHER
template <int Unused>
const double dj_internal_math_ln_fast_table_dbl<Unused>::value[640] =
    D_INTERNAL_MATH_LN_FAST_TABLE_DBL;
#elif !D_ENV_LANG_IS_CPP17_OR_HIGHER
template <int Unused>
constexpr double dj_internal_math_ln_fast_table_dbl<Unused>::value[640];
#endif
#endif  // __cplusplus

// d_internal_math_ln_fast_row_dbl
//   log_fast's table's row _i, its five values from the pointer returned;
// in C a function's own table, as log_c's.
D_INLINE const double*
d_internal_math_ln_fast_row_dbl(
    int _i
)
{
#ifdef __cplusplus
    return dj_internal_math_ln_fast_table_dbl<0>::value + (5 * _i);
#else
    static const double table[640] = D_INTERNAL_MATH_LN_FAST_TABLE_DBL;

    return table + (5 * _i);
#endif  // __cplusplus
}

// d_internal_math_ln_fast_near1_dbl
//   log(_x) within @LFBOUNDN@ of an ulp, _x in [1 - 2^-4, 1 + 0x1.09p-4): r = x -
// 1, exact; rhi, r to 26 bits, so that rhi^2 / 2 is exact, and r^2/2 =
// rhi^2/2 + rlo (rhi + r)/2; hi + lo = r - rhi^2/2 exactly; the rest, r^3
// B(r) and -rlo (rhi + r)/2, added to lo before hi.
D_INLINE double
d_internal_math_ln_fast_near1_dbl(
    double _x
)
{
    const double b0  = @LFB0@;
    const double b1  = @LFB1@;
    const double b2  = @LFB2@;
    const double b3  = @LFB3@;
    const double b4  = @LFB4@;
    const double b5  = @LFB5@;
    const double b6  = @LFB6@;
    const double b7  = @LFB7@;
    const double b8  = @LFB8@;
    const double b9  = @LFB9@;
    const double r   = _x - 1.0;
    const double r2  = r * r;
    const double r3  = r * r2;
    const double p   = r3 * ( ((b0 + (r * b1)) + (r2 * b2)) +
                              (r3 * ( ((b3 + (r * b4)) + (r2 * b5)) +
                                      (r3 * ( ((b6 + (r * b7)) +
                                               (r2 * b8)) +
                                              (r3 * b9) )) )) );
    const double t   = r * 134217728.0;
    const double rhi = (r + t) - t;
    const double rlo = r - rhi;
    const double w   = (rhi * rhi) * -0.5;
    const double hi  = r + w;
    const double lo  = ((r - hi) + w) + ((-0.5 * rlo) * (rhi + r));

    return (p + lo) + hi;
}

#if D_INTERNAL_MATH_LN_BITS_DBL
// d_internal_math_ln_fast_table_path_dbl
//   log(_x) within @LFBOUNDT@ of an ulp, _x positive, normal and finite,
// outside [1 - 2^-4, 1 + 0x1.09p-4): t, x's bits less 0x1.6p-1's; i its bits
// from the 46th, 7 of them; k its top 12 as a signed integer, so that z = x
// 2^-k, x's bits less k's in the exponent, lies in [0x1.6p-1, 0x1.6p0); k
// as a double by 2^52 + 2^20 + k, built from its bits, less 2^52 + 2^20,
// both exact, no conversion from an integer, which some compilers let wait
// on an earlier result; z - chi - clo exact; w = k LN2H + L1 exact; hi + lo
// = w + r exactly, and k LN2L + L2 and r^2 A(r) added to lo before hi.
D_INLINE double
d_internal_math_ln_fast_table_path_dbl(
    double _x
)
{
    const double   ln2h = @LN2H@;
    const double   ln2l = @LN2L1@;
    const double   a0   = @LFA0@;
    const double   a1   = @LFA1@;
    const double   a2   = @LFA2@;
    const double   a3   = @LFA3@;
    const double   a4   = @LFA4@;
    const uint64_t ix   = d_internal_math_ln_bits_dbl(_x);
    const uint64_t t    = ix - (((uint64_t)0x3FE6) << 48);
    const int      top  = (int)(t >> 52);
    const int      k    = (top ^ 2048) - 2048;
    const double*  row  =
        d_internal_math_ln_fast_row_dbl((int)((t >> 45) & 127u));
    const double   z    =
        d_internal_math_ln_double_dbl(ix - (t & (((uint64_t)0xFFF) << 52)));
    const double   e    =
        d_internal_math_ln_double_dbl( (((uint64_t)0x433) << 52) |
                                     (uint64_t)(k + 1048576) ) -
        4503599628419072.0;
    const double   r    = ((z - row[1]) - row[2]) * row[0];
    const double   w    = (e * ln2h) + row[3];
    const double   hi   = w + r;
    const double   lo   = ((w - hi) + r) + ((e * ln2l) + row[4]);
    const double   r2   = r * r;

    return ( (lo + (r2 * a0)) +
             ((r * r2) * ((a1 + (r * a2)) + (r2 * (a3 + (r * a4))))) ) + hi;
}
#endif  // D_INTERNAL_MATH_LN_BITS_DBL

// d_internal_math_ln_fast_near_dbl
//   whether _v is within [1 - 2^-4, 1 + 0x1.09p-4): from its bits by one
// unsigned comparison where the language reads them, by two elsewhere.
D_INLINE bool
d_internal_math_ln_fast_near_dbl(
    double _v
)
{
#if D_INTERNAL_MATH_LN_BITS_DBL
    return ( (d_internal_math_ln_bits_dbl(_v) - (((uint64_t)0x3FEE) << 48)) <
             ((((uint64_t)0x3FF109) << 40) - (((uint64_t)0x3FEE) << 48)) );
#else
    return ( (_v >= 0.9375) &&
             (_v < 1.064697265625) );
#endif  // D_INTERNAL_MATH_LN_BITS_DBL
}

#if !D_MATH_DBL_EVAL_WIDE
// d_internal_math_ln_fast_dbl
//   log(_x) within @LFBOUND@ of an ulp, at the C library's time: log_fast's
// own formula; see above.
D_INLINE double
d_internal_math_ln_fast_dbl(
    double _x
)
{
    if (d_internal_math_ln_fast_near_dbl(_x))
    {
        return d_internal_math_ln_fast_near1_dbl(_x);
    }

#if D_INTERNAL_MATH_LN_BITS_DBL
    if (d_internal_math_ln_normal_dbl(_x))
    {
        return d_internal_math_ln_fast_table_path_dbl(_x);
    }
#endif  // D_INTERNAL_MATH_LN_BITS_DBL

    return d_math_log_c_dbl(_x);
}
#endif  // !D_MATH_DBL_EVAL_WIDE

// d_internal_math_ln_library_dbl
//   log(_x) by the C library (std::log in C++).
D_INLINE double
d_internal_math_ln_library_dbl(
    double _x
)
{
#ifdef __cplusplus
    return std::log(_x);
#else
    return log(_x);
#endif  // __cplusplus
}

// d_math_log_fast_dbl
//   log(_x) at the C library's time: the own formula, within @LFBOUND@ of an
// ulp, or the C library's log, as D_CFG_MATH_LOG_FAST says
// (cfg_exponential.h); the C library's where double is evaluated wider than
// double; see above.
D_INLINE double
d_math_log_fast_dbl(
    double _x
)
{
#if ( (!D_MATH_DBL_EVAL_WIDE) &&                                              \
      (D_CFG_MATH_LOG_FAST == D_CFG_MATH_FAST_OWN) )
    return d_internal_math_ln_fast_dbl(_x);
#else
    return d_internal_math_ln_library_dbl(_x);
#endif  // !D_MATH_DBL_EVAL_WIDE && D_CFG_MATH_LOG_FAST is the own form
}

// d_math_log_fast_with_dbl
//   log(_x) by the form _form names, chosen at run time: the C library's log
// where it is D_CFG_MATH_FAST_LIBRARY, the own formula for any other value,
// D_CFG_MATH_FAST_OWN among them, whatever D_CFG_MATH_LOG_FAST says; the C
// library's where double is evaluated wider than double.
D_INLINE double
d_math_log_fast_with_dbl(
    double _x,
    int    _form
)
{
#if !D_MATH_DBL_EVAL_WIDE
    return (_form == D_CFG_MATH_FAST_LIBRARY)
        ? d_internal_math_ln_library_dbl(_x)
        : d_internal_math_ln_fast_dbl(_x);
#else
    (void)_form;

    return d_internal_math_ln_library_dbl(_x);
#endif  // !D_MATH_DBL_EVAL_WIDE
}
"""


def log_d_section():
    """the double family's section 3.3, its constants filled in."""
    consts, rows, digits = log_d_constants()
    text = LOG_D_SECTION.replace("@TABLE@", log_d_table_macro(rows))
    for key in ("LN2H", "LN2M", "LN2L", "LN2L1"):
        text = text.replace("@" + key + "@", consts[key])
    for i, h in enumerate(LOG_D_Q):
        text = text.replace("@Q%d@" % i, exp_d_hex_literal(h))
    for i, (h, l) in enumerate(LOG_D_P):
        if l is None:
            text = text.replace("@P%d@" % i, exp_d_hex_literal(h))
        else:
            text = text.replace("@P%dH@" % i, exp_d_hex_literal(h))
            text = text.replace("@P%dL@" % i, exp_d_hex_literal(l))
    third = LOG_D_SECTION_3
    for key, part in (("@DIGITS_A@", digits[:3640]),
                      ("@DIGITS_B@", digits[3640:])):
        lines = exp_d_digits_literal("", part, 56)
        out = []
        for i, line in enumerate(lines):
            if i + 1 < len(lines):
                out.append(line + " " * (79 - len(line)) + "\\")
            else:
                out.append(line)
        third = third.replace(key, "\n".join(out))
    text += third
    text = text.replace("@FAST_TABLE@", log_d_table_macro(
        log_d_fast_rows()).replace("D_INTERNAL_MATH_LN_TABLE_DBL ",
                                   "D_INTERNAL_MATH_LN_FAST_TABLE_DBL"))
    for i, h in enumerate(LOG_D_FAST_A):
        text = text.replace("@LFA%d@" % i, exp_d_hex_literal(h))
    for i, h in enumerate(LOG_D_FAST_B):
        text = text.replace("@LFB%d@" % i, exp_d_hex_literal(h))
    for key, value in (("@LFBOUND@", LOG_D_FAST_BOUNDS["all"]),
                       ("@LFBOUNDN@", LOG_D_FAST_BOUNDS["near1"]),
                       ("@LFBOUNDT@", LOG_D_FAST_BOUNDS["table"])):
        text = text.replace(key, value)
    for key in ("LN2H", "LN2L1"):
        text = text.replace("@" + key + "@", consts[key])
    for key, value in (("@B1A@", LOG_D_BOUNDS["p1a"]),
                       ("@B1@", LOG_D_BOUNDS["p1"]),
                       ("@QERR@", LOG_D_BOUNDS["qerr"]),
                       ("@KA@", str(LOG_D_BOUNDS["ka"])),
                       ("@KAPPA_TEXT@", LOG_D_BOUNDS["kappa_text"]),
                       ("@KAPPA@", "(%d.0 / %d.0)" % LOG_D_BOUNDS["kappa"]),
                       ("@EA@", "(1.0 / %d.0)" % (1 << LOG_D_BOUNDS["ka"])),
                       ("@B2@", LOG_D_BOUNDS["p2"]),
                       ("@B3U@", LOG_D_BOUNDS["p3u"]),
                       ("@B3@", LOG_D_BOUNDS["p3"])):
        text = text.replace(key, value)
    assert "@" not in text.replace("@param", "")
    return text


def log_d_swap(text):
    """the double family's text with its natural logarithm replaced."""
    a = text.index("// 3.3    Natural logarithm\n")
    b = text.index("// 3.4    Base-2 exponential\n")
    return text[:a] + log_d_section() + "\n" + text[b:]


# chunk 84 (S621 to S624): the double family's log2_pure and log10_pure in
# double arithmetic, on log's phases; log2_d_swap puts the section in place
# of the template's. The plain log2 is ours where LOG2_D_PLAIN_OURS says so
# (ruling 12: within about twice the C library's time), the plain log10 ours
LOG2_D_PLAIN_OURS = True

LOG2_D_SECTION = r"""// 3.5    Base-2 and base-10 logarithms
//------------------------------------------------------------------------------
// log2_pure and log10_pure are the logarithms to bases 2 and 10 correctly
// rounded, in double arithmetic alone, constant expressions from C++14
// (S621): log(x) times c, c = 1/ln2 or 1/ln10, on log's phases (section
// 3.3), each phase's value multiplied by c and rounded where its bound
// allows. The first phase takes log's pair and bound, the product by c as a
// pair (dd.h's d_math_dd_mul, within 7 2^-106 of it), c = ch + cl within
// 2^-109.8 of the exact c; the second log's pair, within 2^-101.4 of log(x),
// times c, within 2^-100.9 of log_b(x), tested against 2^-100; the third
// |log(x)| in fixed point, within 36.1 units of 2^-224, times c to 224 bits,
// truncated: within @B3@ of log_b(x), relatively (proofs/log2_log10_phases.py,
// in chunk 84's record). A power of 2 has its exponent as its log2_pure, and a
// power of 10 its own as its log10_pure, exactly: each is a double, which
// the first phase decides. Both are +0 at 1 and -inf at +-0, +inf stays +inf,
// and a negative value or NaN gives NaN. Where double is evaluated wider than
// double, a 32-bit x87, the long double kernel's log2 or log10 of m 2^e
// (section 1.4), rounded once, as before. @PLAIN_TEXT@

#if !D_MATH_DBL_EVAL_WIDE
// D_INTERNAL_MATH_LN_SCALE_DBL
//   the third phase's factors, in hexadecimal: 1/ln2 and 1/ln10 times
// 2^224, rounded down, 60 digits each (S621).
#define D_INTERNAL_MATH_LN_SCALE_DBL                                           \
    "@SCALE2@"                 \
    "@SCALE10@"

// d_internal_math_ln_scale_dbl
//   1/ln10 times 2^224 where _ten, else 1/ln2 times 2^224, rounded down, in
// fixed point, from its 60 digits: below the exact value by less than 1.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_fixed_dbl
d_internal_math_ln_scale_dbl(
    bool _ten
)
{
    struct dj_internal_math_exp_fixed_dbl result = { { 0 } };
    int k = 0;

    for (k = 0; k < 60; ++k)
    {
        const char c     = D_INTERNAL_MATH_LN_SCALE_DBL[(_ten ? 60 : 0) + k];
        const int  place = 59 - k;
        const unsigned long digit = (c <= '9')
            ? (unsigned long)(c - '0')
            : (unsigned long)((c - 'a') + 10);

        result.limb[place / 4] |= digit << (4 * (place % 4));
    }

    return result;
}

// d_internal_math_ln_inverse_dbl
//   1/ln10 where _ten, else 1/ln2, as a pair, ch + cl: ch the value rounded,
// cl the rest rounded, within 2^-109.8 of it (S621).
D_CONSTEXPR_CPP14_INLINE struct dj_math_dd
d_internal_math_ln_inverse_dbl(
    bool _ten
)
{
    struct dj_math_dd result = { 0.0, 0.0 };

    result.high = _ten ? @C10H@ : @C2H@;
    result.low  = _ten ? @C10L@ : @C2L@;

    return result;
}

// d_internal_math_ln_scaled_phase1_dbl
//   log(x) / ln b from _a in doubles, 1/ln b = _ch + _cl: log's estimate,
// its low part below 2^-9 of its high one, made a pair by Fast2Sum, exactly,
// times c as a pair; rounded where its bound, (err + 2^-100 |y|) c (1 +
// 2^-49), y log's estimate and err its bound, allows (S621).
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_result_dbl
d_internal_math_ln_scaled_phase1_dbl(
    struct dj_internal_math_ln_arg_dbl _a,
    double                             _ch,
    double                             _cl
)
{
    // 1 + 2^-49
    const double up = 1.0 + (1.0 / 562949953421312.0);
    const struct dj_internal_math_exp_estimate_dbl one =
        d_internal_math_ln_estimate_of_dbl(_a);
    const struct dj_math_dd y = d_math_dd_fast_two_sum(one.high, one.low);
    const struct dj_math_dd c = { _ch, _cl };
    const struct dj_math_dd z = d_math_dd_mul(y, c);
    const double err =
        ( one.err + (((one.high > -one.high) ? one.high : -one.high) *
                     (1.0 / 1267650600228229401496703205376.0)) ) *
        (_ch * up);

    return d_internal_math_ln_decide_dbl(z.high, z.low, err);
}

// d_internal_math_ln_scaled_phase2_dbl
//   log(x) / ln b from _a in pairs of doubles: log's second pair times c,
// rounded where 2^-100 of its high part either side allows (S621).
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_result_dbl
d_internal_math_ln_scaled_phase2_dbl(
    struct dj_internal_math_ln_arg_dbl _a,
    double                             _ch,
    double                             _cl
)
{
    const struct dj_math_dd c = { _ch, _cl };
    const struct dj_math_dd z =
        d_math_dd_mul(d_internal_math_ln_pair2_dbl(_a), c);

    return d_internal_math_ln_decide_dbl(
        z.high, z.low,
        ((z.high < 0.0) ? -z.high : z.high) *
            (1.0 / 1267650600228229401496703205376.0));
}

// d_internal_math_ln_scaled_phase3_dbl
//   log(x) / ln b from _a in fixed point, correctly rounded: |log(x)| times
// 1/ln b to 224 bits, truncated, rounded at 53 bits as the exact value is
// (S621).
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_ln_scaled_phase3_dbl(
    struct dj_internal_math_ln_arg_dbl _a,
    bool                               _ten
)
{
    const struct dj_internal_math_ln_fixed_dbl f =
        d_internal_math_ln_fixed_of_dbl(_a);

    return d_internal_math_ln_round_dbl(
        d_internal_math_exp_fixed_mul_dbl(f.value,
                                          d_internal_math_ln_scale_dbl(_ten)),
        f.negative);
}

// d_internal_math_ln_scaled_slow_dbl
//   log_b(_x 2^_lift), b 10 where _ten, else 2, _x positive, normal and
// finite, by the second phase and, where it does not decide, the third: the
// arguments the first leaves, out of line, as log's are.
D_MATH_FN_COLD double
d_internal_math_ln_scaled_slow_dbl(
    double _x,
    int    _lift,
    bool   _ten
)
{
    const struct dj_math_dd c = d_internal_math_ln_inverse_dbl(_ten);
    const struct dj_internal_math_ln_arg_dbl a =
        d_internal_math_ln_arg_of_dbl(_x, _lift);
    const struct dj_internal_math_exp_result_dbl two =
        d_internal_math_ln_scaled_phase2_dbl(a, c.high, c.low);

    return two.decided ? two.value
                       : d_internal_math_ln_scaled_phase3_dbl(a, _ten);
}

// d_internal_math_ln_scaled_dbl
//   log_b(_x), b 10 where _ten, else 2, correctly rounded; see above. A
// positive normal _x is taken in one test, as log_pure takes it.
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_ln_scaled_dbl(
    double _x,
    bool   _ten
)
{
    // 2^54, by which a subnormal is lifted into the normal range
    const double lift = 18014398509481984.0;
    // 1/ln b = c.high + c.low but for 2^-109.8 of it
    const struct dj_math_dd c = d_internal_math_ln_inverse_dbl(_ten);
    double x    = _x;
    int    e    = 0;

    if (!d_internal_math_ln_normal_dbl(_x))
    {
        // NaN and +inf are their own logarithms
        if ( (_x != _x) ||
             (_x > DBL_MAX) )
        {
            return _x;
        }

        // zero, of either sign, has -inf
        if (_x == 0.0)
        {
            return -d_internal_math_infinity_dbl();
        }

        // a negative value has none
        if (_x < 0.0)
        {
            return d_internal_math_nan_dbl();
        }

        // a positive subnormal, lifted
        x = _x * lift;
        e = -54;
    }

    {
        const struct dj_internal_math_exp_result_dbl one =
            d_internal_math_ln_scaled_phase1_dbl(
                d_internal_math_ln_arg_of_dbl(x, e), c.high, c.low);

        return one.decided ? one.value
                           : d_internal_math_ln_scaled_slow_dbl(x, e, _ten);
    }
}
#endif  // !D_MATH_DBL_EVAL_WIDE

// d_math_log2_c_dbl
//   log2(_x), correctly rounded; see above.
D_CONSTEXPR_CPP14_INLINE double
d_math_log2_c_dbl(
    double _x
)
{
#if D_MATH_DBL_EVAL_WIDE
    // NaN and +inf are their own logarithms
    if ( (_x != _x) ||
         (_x > DBL_MAX) )
    {
        return _x;
    }

    // zero, of either sign, has -inf
    if (_x == (double)0)
    {
        return -d_internal_math_infinity_dbl();
    }

    // a negative value has none
    if (_x < (double)0)
    {
        return d_internal_math_nan_dbl();
    }

    {
        const struct dj_internal_math_log_arg_ldbl arg =
            d_internal_math_log_arg_of_dbl(_x);
        // the quick kernel's, to 2^-(P + 3), or the accurate one's
        const struct dj_internal_math_pair_ldbl quick =
            d_internal_math_log2_of_ldbl(arg.exponent, arg.m);

        if (d_internal_math_suffices_dbl(quick, 0.25L))
        {
            return d_internal_math_round_pair_dbl(quick.high, quick.low);
        }

        return d_internal_math_settled_dbl(
            d_internal_math_log_in_ldbl(
                d_internal_math_log_accurate_of_ldbl(arg.exponent, arg.m),
                false),
            D_INTERNAL_MATH_BIG_LOG2, (long double)_x, 0.0L);
    }
#else
    return d_internal_math_ln_scaled_dbl(_x, false);
#endif  // D_MATH_DBL_EVAL_WIDE
}

D_INLINE double
d_math_log2_dbl(
    double _x
)
{
@LOG2_LIB@
}

// d_math_log10_c_dbl
//   log10(_x), correctly rounded; see above.
D_CONSTEXPR_CPP14_INLINE double
d_math_log10_c_dbl(
    double _x
)
{
#if D_MATH_DBL_EVAL_WIDE
    // NaN and +inf are their own logarithms
    if ( (_x != _x) ||
         (_x > DBL_MAX) )
    {
        return _x;
    }

    // zero, of either sign, has -inf
    if (_x == (double)0)
    {
        return -d_internal_math_infinity_dbl();
    }

    // a negative value has none
    if (_x < (double)0)
    {
        return d_internal_math_nan_dbl();
    }

    {
        const struct dj_internal_math_log_arg_ldbl arg =
            d_internal_math_log_arg_of_dbl(_x);
        // the quick kernel's, to 2^-(P + 3), or the accurate one's
        const struct dj_internal_math_pair_ldbl quick =
            d_internal_math_log10_of_ldbl(arg.exponent, arg.m);

        if (d_internal_math_suffices_dbl(quick, 0.25L))
        {
            return d_internal_math_round_pair_dbl(quick.high, quick.low);
        }

        return d_internal_math_settled_dbl(
            d_internal_math_log_in_ldbl(
                d_internal_math_log_accurate_of_ldbl(arg.exponent, arg.m),
                true),
            D_INTERNAL_MATH_BIG_LOG10, (long double)_x, 0.0L);
    }
#else
    return d_internal_math_ln_scaled_dbl(_x, true);
#endif  // D_MATH_DBL_EVAL_WIDE
}

D_INLINE double
d_math_log10_dbl(
    double _x
)
{
#if !D_MATH_DBL_EVAL_WIDE
    return d_math_log10_c_dbl(_x);
#elif defined(__cplusplus)
    return std::log10(_x);
#else
    return log10(_x);
#endif  // !D_MATH_DBL_EVAL_WIDE
}
"""

LOG2_D_LIB_OURS = """#if !D_MATH_DBL_EVAL_WIDE
    return d_math_log2_c_dbl(_x);
#elif D_ENV_LANG_IS_CPP11_OR_HIGHER
    return std::log2(_x);
#elif defined(__cplusplus)
    // C++ before C++11 has no log2: the pure-arithmetic form serves
    return d_math_log2_c_dbl(_x);
#else
    return log2(_x);
#endif  // !D_MATH_DBL_EVAL_WIDE"""

LOG2_D_LIB_LIBRARY = """#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    return std::log2(_x);
#elif defined(__cplusplus)
    // C++ before C++11 has no log2: the pure-arithmetic form serves
    return d_math_log2_c_dbl(_x);
#else
    return log2(_x);
#endif"""


def log2_d_section():
    """the double family's section 3.5, its constants filled in."""
    from fractions import Fraction as F
    import mpmath
    mpmath.mp.prec = LOG_D_BITS
    text = LOG2_D_SECTION
    for key, ln in (("2", mpmath.log(2)), ("10", mpmath.log(10))):
        c = F(int((1 / ln) * mpmath.mpf(2) ** 500), 2 ** 500)
        m, e = exp_d_round(c.numerator, c.denominator)
        high = F(m) * F(2) ** e
        rest = c - high
        ml, el = exp_d_round(abs(rest.numerator), rest.denominator)
        low = F(ml) * F(2) ** el * (1 if rest > 0 else -1)
        assert abs(c - high - low) * 2 ** 109 < c
        text = text.replace("@C%sH@" % key, exp_d_literal(m, e))
        text = text.replace("@C%sL@" % key, ("" if rest > 0 else "-") +
                            exp_d_literal(ml, el))
        text = text.replace("@SCALE%s@" % key,
                            "%060x" % int((1 / ln) * mpmath.mpf(2) ** 224))
    text = text.replace("@LOG2_LIB@", LOG2_D_LIB_OURS if LOG2_D_PLAIN_OURS
                        else LOG2_D_LIB_LIBRARY)
    plain = ("log2 and log10 are log2_pure and log10_pure (ruling 12, S623),"
             " but where double is evaluated wider, where they are the C "
             "library's, log2 from C++11: C++ before C++11 has no log2, and "
             "there it is log2_pure." if LOG2_D_PLAIN_OURS else
             "log10 is log10_pure (ruling 12, S623), but where double is "
             "evaluated wider, where it is the C library's; log2 is the C "
             "library's, C++ before C++11 has none, and there it is "
             "log2_pure.")
    text = text.replace("@PLAIN_TEXT@", plain)
    # the introduction wrapped again, the plain names' sentence in it
    head, rest = text.split("\n\n", 1)
    lines = head.split("\n")
    # a no-break space keeps "ruling 12" on one line
    words = " ".join(l[3:] for l in lines[2:]).replace("ruling 12",
                                                       "ruling\u00a012")
    import textwrap
    head = "\n".join(lines[:2] + ["// " + l.replace("\u00a0", " ")
                                   for l in textwrap.wrap(
        words, width=76, break_on_hyphens=False, break_long_words=False)])
    text = head + "\n\n" + rest
    for key, value in (("@B3@", LOG2_D_BOUNDS["p3"]),):
        text = text.replace(key, value)
    assert "@" not in text, [l for l in text.splitlines() if "@" in l]
    return text


# the third phase's bounds for log2 and log10 (proofs/log2_log10_phases.py)
LOG2_D_BOUNDS = {"p3": "2^-165.7"}


def log2_d_swap(text):
    """the double family's text with its log2 and log10 replaced (S621)."""
    a = text.index("// 3.5    Base-2 and base-10 logarithms\n")
    b = text.index("// 3.6    Logarithm of 1 + x\n")
    return text[:a] + log2_d_section() + "\n" + text[b:]


# math98 chunk 85: the double log1p on log's phases (S626 to S629)
LOG1P_D_PLAIN_OURS = True

LOG1P_D_SECTION = r"""// 3.6    Logarithm of 1 + x
//------------------------------------------------------------------------------
// log1p_pure is log(1 + x) correctly rounded, in double arithmetic alone, a
// constant expression from C++14 (S626), on log's phases (section 3.3).
// Below 2^-54 in magnitude a value is its own, the zeros and subnormals
// among them: the square's term lies below half its last place. Below 2^-8
// in magnitude log's reduction is r = x, e = 0 and i = 0, exactly, the case
// of log's proofs where r = x - 1, rl = 0 and |r| <= 2^-8. Elsewhere 1 + x
// is h + l exactly, h rounded and l of at most 7 significant bits, h is
// reduced as log reduces a double, and l's share, l t 2^-s, 2^s h's binade
// and t the table's value, an exact double of at most 33 bits, at most
// 2^-53, joins r: r = rh +
// rl + d, below 2^-8. Below 2^79 its pair is exact; beyond it within 2^-114
// of r, which the first phase's bound takes as 2^-110, and the second's
// test has room for; the third takes rh, rl and d in fixed point, d
// truncated below 2^-224, within 37.1 units of 2^-224 of log1p(x): @B3@
// of it, relatively (proofs/log1p_phases.py, in chunk 85's record). +inf
// stays +inf, -1 gives -inf, and a value below -1 or NaN gives NaN. Where
// double is evaluated wider than double, a 32-bit x87, the long double
// kernel's pair (section 1.5) rounded once, as before. @PLAIN_TEXT@

#if !D_MATH_DBL_EVAL_WIDE
// dj_internal_math_log1p_arg_dbl
//   struct: x reduced for log1p (S626): log1p(x) = e ln2 + L_i + log1p(r)
// exactly, r = rh + rl + d, |r| < 2^-8, e and i a's; a's pair r but where
// x passes 2^79, and there within 2^-114 of it, a.rl within half of a.rh's
// last place.
struct dj_internal_math_log1p_arg_dbl
{
    struct dj_internal_math_ln_arg_dbl a;
    double                             rh;
    double                             rl;
    double                             d;
};

// d_internal_math_log1p_arg_of_dbl
//   _x, at least 2^-54 in magnitude, above -1 and finite, reduced. Below
// 2^-8 in magnitude r = x. Elsewhere 1 + x = h + l by Fast2Sum, the larger
// first, exactly, h normal and positive, l of at most 7 significant bits,
// at most half h's last place; h reduced as log reduces a double, rh + rl
// = m t - 1, m = h 2^-s, e = s, or s + 1 from i = 53 (S432). Where l is 0,
// as 1 + x mostly is from 1 on, that is all. Elsewhere d = l t 2^-s, t of
// at most 26 bits, exact: scaled at once where s <= 1022 and in two steps,
// each within the normal range, where s is 1023, its last bit at least
// 2^-1049. a's pair: rh + d by TwoSum, exactly, then its rest plus rl,
// exact below 2^79, where every part is a multiple of 2^-106 and the sum
// within 2^-60, then TwoSum again.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_log1p_arg_dbl
d_internal_math_log1p_arg_of_dbl(
    double _x
)
{
    struct dj_internal_math_log1p_arg_dbl result =
        { { 0, 0, 0.0, 0.0 }, 0.0, 0.0, 0.0 };

    if ( (_x < (1.0 / 256.0)) &&
         (_x > -(1.0 / 256.0)) )
    {
        result.a.rh = _x;
        result.rh   = _x;

        return result;
    }

    {
        const struct dj_math_dd s = ( (_x > 1.0) || (_x < -1.0) )
            ? d_math_dd_fast_two_sum(_x, 1.0)
            : d_math_dd_fast_two_sum(1.0, _x);
        const struct dj_internal_math_ln_arg_dbl b =
            d_internal_math_ln_arg_of_dbl(s.high, 0);

        result.a  = b;
        result.rh = b.rh;
        result.rl = b.rl;

        if (s.low != 0.0)
        {
            const int    se = b.e - ((b.i >= 53) ? 1 : 0);
            const double lt = s.low * d_internal_math_ln_t_dbl(3 * b.i);
            const double d  = (se <= 1022)
                ? (lt * d_internal_math_exp_pow2_dbl(-se))
                : ( (lt * d_internal_math_exp_pow2_dbl(-511)) *
                    d_internal_math_exp_pow2_dbl(511 - se) );
            const struct dj_math_dd u = d_math_dd_two_sum(b.rh, d);
            const struct dj_math_dd v =
                d_math_dd_two_sum(u.high, u.low + b.rl);

            result.a.rh = v.high;
            result.a.rl = v.low;
            result.d    = d;
        }

        return result;
    }
}

// d_internal_math_log1p_phase1_dbl
//   log1p(x) from _a in doubles: log's estimate of a, rounded where its
// bound plus _kappa allows: 0 below 2^-8, where a is exact, and 2^-110
// elsewhere, which covers a's error past 2^79, below 2^-114, and any
// underflow's, below 2^-1060 (S626).
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_result_dbl
d_internal_math_log1p_phase1_dbl(
    struct dj_internal_math_log1p_arg_dbl _a,
    double                                _kappa
)
{
    const struct dj_internal_math_exp_estimate_dbl one =
        d_internal_math_ln_estimate_of_dbl(_a.a);

    return d_internal_math_ln_decide_dbl(one.high, one.low,
                                         one.err + _kappa);
}

// d_internal_math_log1p_phase3_dbl
//   log1p(x) from _a in fixed point, correctly rounded: |r| from rh, rl and
// d, the positive in up and the negative in down, each exact but d past
// 2^197, truncated below 2^-224 there; then log's e ln2 + L_i + log1p(r),
// rounded at 53 bits as the exact value is (S626, S627).
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_log1p_phase3_dbl(
    struct dj_internal_math_log1p_arg_dbl _a
)
{
    const double part[3] = { _a.rh, _a.rl, _a.d };
    struct dj_internal_math_exp_fixed_dbl up   = { { 0 } };
    struct dj_internal_math_exp_fixed_dbl down = { { 0 } };
    int k = 0;

    for (k = 0; k < 3; ++k)
    {
        if (part[k] > 0.0)
        {
            up = d_internal_math_exp_fixed_add_dbl(
                up, d_internal_math_exp_fixed_of_dbl(part[k]));
        }
        else if (part[k] < 0.0)
        {
            down = d_internal_math_exp_fixed_add_dbl(
                down, d_internal_math_exp_fixed_of_dbl(part[k]));
        }
    }

    {
        const bool negative = d_internal_math_exp_fixed_less_dbl(up, down);
        const struct dj_internal_math_ln_fixed_dbl f =
            d_internal_math_ln_fixed_from_dbl(
                _a.a.e, _a.a.i,
                negative ? d_internal_math_exp_fixed_sub_dbl(down, up)
                         : d_internal_math_exp_fixed_sub_dbl(up, down),
                negative);

        return d_internal_math_ln_round_dbl(f.value, f.negative);
    }
}

// d_internal_math_log1p_slow_dbl
//   log1p(_x), _x as log1p_pure's common path takes it, by log's second
// phase on a and, where it does not decide, the third: the arguments the
// first leaves, out of line, as log's are.
D_MATH_FN_COLD double
d_internal_math_log1p_slow_dbl(
    double _x
)
{
    const struct dj_internal_math_log1p_arg_dbl a =
        d_internal_math_log1p_arg_of_dbl(_x);
    const struct dj_internal_math_exp_result_dbl two =
        d_internal_math_ln_phase2_dbl(a.a);

    return two.decided ? two.value : d_internal_math_log1p_phase3_dbl(a);
}
#endif  // !D_MATH_DBL_EVAL_WIDE

// d_math_log1p_c_dbl
//   log1p(_x), correctly rounded; see above.
D_CONSTEXPR_CPP14_INLINE double
d_math_log1p_c_dbl(
    double _x
)
{
#if D_MATH_DBL_EVAL_WIDE
    const long double tiny = d_internal_math_pow2_ldbl(-LDBL_MANT_DIG);

    // NaN, +inf, and the values that are their own
    if ( (_x != _x) ||
         (_x > DBL_MAX) ||
         ( ((long double)_x < tiny) &&
           ((long double)_x > -tiny) ) )
    {
        return _x;
    }

    // -1 has -inf, and below it there is none
    if (_x <= (double)-1)
    {
        return (_x == (double)-1) ? -d_internal_math_infinity_dbl()
                                  : d_internal_math_nan_dbl();
    }

    {
        // the quick kernel's, to 2^-(P + 3), or the accurate one's
        const struct dj_internal_math_pair_ldbl quick =
            d_internal_math_log1p_of_ldbl((long double)_x);

        if (d_internal_math_suffices_dbl(quick, 0.25L))
        {
            return d_internal_math_round_pair_dbl(quick.high, quick.low);
        }

        return d_internal_math_settled_dbl(
            d_internal_math_log1p_accurate_of_pair_ldbl(
                d_internal_math_pair_of_ldbl((long double)_x, 0.0L)),
            D_INTERNAL_MATH_BIG_LOG1P, (long double)_x, 0.0L);
    }
#else
    // NaN and +inf are their own
    if ( (_x != _x) ||
         (_x > DBL_MAX) )
    {
        return _x;
    }

    // -1 has -inf, and below it there is none
    if (_x <= -1.0)
    {
        return (_x == -1.0) ? -d_internal_math_infinity_dbl()
                            : d_internal_math_nan_dbl();
    }

    // below 2^-54 in magnitude a value is its own, the zeros among them
    if ( (_x < (1.0 / 18014398509481984.0)) &&
         (_x > -(1.0 / 18014398509481984.0)) )
    {
        return _x;
    }

    {
        // 2^-110 past 2^-8 in magnitude
        const double kappa = ( (_x < (1.0 / 256.0)) &&
                               (_x > -(1.0 / 256.0)) )
            ? 0.0
            : (1.0 / 1298074214633706907132624082305024.0);
        const struct dj_internal_math_exp_result_dbl one =
            d_internal_math_log1p_phase1_dbl(
                d_internal_math_log1p_arg_of_dbl(_x), kappa);

        return one.decided ? one.value : d_internal_math_log1p_slow_dbl(_x);
    }
#endif  // D_MATH_DBL_EVAL_WIDE
}

D_INLINE double
d_math_log1p_dbl(
    double _x
)
{
@LOG1P_LIB@
}
"""

LOG1P_D_LIB_OURS = """#if !D_MATH_DBL_EVAL_WIDE
    return d_math_log1p_c_dbl(_x);
#elif D_ENV_LANG_IS_CPP11_OR_HIGHER
    return std::log1p(_x);
#elif defined(__cplusplus)
    // C++ before C++11 has no log1p: the pure-arithmetic form serves
    return d_math_log1p_c_dbl(_x);
#else
    return log1p(_x);
#endif  // !D_MATH_DBL_EVAL_WIDE"""

LOG1P_D_LIB_LIBRARY = """#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    return std::log1p(_x);
#elif defined(__cplusplus)
    // C++ before C++11 has no log1p: the pure-arithmetic form serves
    return d_math_log1p_c_dbl(_x);
#else
    return log1p(_x);
#endif"""

# the third phase's bound for log1p (proofs/log1p_phases.py)
LOG1P_D_BOUNDS = {"p3": "2^-164.7"}


def log1p_d_section():
    """the double family's section 3.6 (S626)."""
    import textwrap
    text = LOG1P_D_SECTION
    text = text.replace("@LOG1P_LIB@", LOG1P_D_LIB_OURS if LOG1P_D_PLAIN_OURS
                        else LOG1P_D_LIB_LIBRARY)
    plain = ("log1p is log1p_pure (ruling 12, S628), but where double is "
             "evaluated wider, where it is the C library's from C++11: C++ "
             "before C++11 has no log1p, and there it is log1p_pure."
             if LOG1P_D_PLAIN_OURS else
             "log1p is the C library's; C++ before C++11 has none, and there "
             "it is log1p_pure.")
    text = text.replace("@PLAIN_TEXT@", plain)
    head, rest = text.split("\n\n", 1)
    lines = head.split("\n")
    words = " ".join(l[3:] for l in lines[2:]).replace("ruling 12",
                                                       "ruling 12")
    head = "\n".join(lines[:2] + ["// " + l.replace(" ", " ")
                                   for l in textwrap.wrap(
        words, width=76, break_on_hyphens=False, break_long_words=False)])
    text = head + "\n\n" + rest
    text = text.replace("@B3@", LOG1P_D_BOUNDS["p3"])
    assert "@" not in text, [l for l in text.splitlines() if "@" in l]
    return text


def log1p_d_swap(text):
    """the double family's text with its log1p replaced (S626)."""
    a = text.index("// 3.6    Logarithm of 1 + x\n")
    b = text.index("// 3.7    Exponential less 1\n")
    return text[:a] + log1p_d_section() + "\n" + text[b:]
