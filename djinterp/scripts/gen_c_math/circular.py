"""gen_c_math.circular - the text of circular.h (chunk 69, step 55, T4)
and of reduction_options.h, its reduction's options (2026.12.20's rule).

One module of scripts/gen_c_math_float.py, which runs them all; see it."""

from .common import (overload_section, banner)
from .elementary import (CIRCULAR_DOUBLE, ELEMENTARY_OVERLOADS)
from .tangent import (TANGENT_DOUBLE, TANGENT_OVERLOADS)
from .exp_d import (exp_d_round, exp_d_literal)


# -----------------------------------------------------------------------------
# circular.h
# -----------------------------------------------------------------------------
# The double family's reduction by pi/2 and its wrapping of an angle into one
# turn, as ruling 15 places them with the sine and cosine (step 55, T4). The
# constants are computed here with integers alone: pi by Machin's formula, 16
# atan(1/5) - 4 atan(1/239), each series' error bounded, each value taken
# where both ends of the interval holding it agree (S511).

CIRC_BITS = 1600          # pi's interval, in bits past the point
CIRC_DIGITS = 320         # 2/pi's hexadecimal digits: 1,280 bits


def circ_atan_inv(q, bits):
    """atan(1/q) 2^bits, each term truncated: within the returned count of
    units of the exact value."""
    one = 1 << bits
    total, k, term, q2 = 0, 0, one // q, q * q
    while term:
        part = term // (2 * k + 1)
        total += part if k % 2 == 0 else -part
        term //= q2
        k += 1
    return total, k + 2


def circ_pi_interval(bits):
    """(lo, hi): lo <= pi 2^bits <= hi."""
    a, ea = circ_atan_inv(5, bits)
    b, eb = circ_atan_inv(239, bits)
    v = 16 * a - 4 * b
    err = 16 * ea + 4 * eb
    return v - err, v + err


def circ_floor_pi(n):
    """floor(pi 2^n), the same at both ends of its interval."""
    lo, hi = circ_pi_interval(n + 64)
    assert (lo >> 64) == (hi >> 64)
    return lo >> 64


def circ_floor_two_over_pi(n):
    """floor(2/pi 2^n), the same at both ends of its interval."""
    lo, hi = circ_pi_interval(n + 68)
    num = 1 << (2 * n + 69)
    assert num // hi == num // lo
    return num // hi


def circ_pi_fraction():
    """pi as an exact fraction within 2^-CIRC_BITS of it, below: for the
    doubles' rounding, each checked at both ends."""
    from fractions import Fraction
    lo, hi = circ_pi_interval(CIRC_BITS)
    return Fraction(lo, 1 << CIRC_BITS), Fraction(hi, 1 << CIRC_BITS)


def circ_round_both(lo, hi, bits=53):
    """the rounding of a value in [lo, hi], the same at both ends."""
    a = exp_d_round(lo.numerator, lo.denominator, bits)
    b = exp_d_round(hi.numerator, hi.denominator, bits)
    assert a == b, "the interval straddles a rounding"
    return a


def circ_value(m, e):
    from fractions import Fraction
    return Fraction(m) * Fraction(2) ** e


def circ_constants():
    """the literals: 2/pi rounded, pi/2 in four doubles, c pi/2 as pairs,
    and pi, 2 pi rounded."""
    from fractions import Fraction
    plo, phi = circ_pi_fraction()
    consts = {}
    consts["INV"] = exp_d_literal(*circ_round_both(2 / phi, 2 / plo))
    # pi/2 = C0 + C1 + C2 + C3 + tau, each the double nearest what remains
    lo, hi = plo / 2, phi / 2
    for i in range(4):
        m, e = circ_round_both(lo, hi)
        consts["C%d" % i] = exp_d_literal(m, e)
        lo -= circ_value(m, e)
        hi -= circ_value(m, e)
    mults = []
    for c in range(-2, 5):
        if c == 0:
            mults.append(("0.0", "0.0"))
            continue
        lo, hi = sorted((c * plo / 2, c * phi / 2))
        mh, eh = circ_round_both(lo, hi)
        h = circ_value(mh, eh)
        ml, el = circ_round_both(lo - h, hi - h)
        mults.append((exp_d_literal(mh, eh), exp_d_literal(ml, el)))
    consts["PI"] = exp_d_literal(*circ_round_both(plo, phi))
    consts["TWO_PI"] = exp_d_literal(*circ_round_both(2 * plo, 2 * phi))
    return consts, mults


def circ_digits():
    """2/pi's first 1,280 bits and pi/2 2^224 rounded down, as hexadecimal
    digit strings."""
    t = circ_floor_two_over_pi(4 * CIRC_DIGITS)
    h = circ_floor_pi(223)
    return "%0*x" % (CIRC_DIGITS, t), "%057x" % h


def circ_pieces():
    """2/pi in 24-bit pieces, D_k for k from -4 to 51, as double literals:
    the five before the first 0."""
    t = circ_floor_two_over_pi(4 * CIRC_DIGITS)
    rows = []
    for k in range(-4, 52):
        d = 0 if k < 1 else (t >> (4 * CIRC_DIGITS - 24 * k)) & 0xFFFFFF
        rows.append(["%d.0" % d])
    return rows


def circ_limbs(digits):
    """a number given as hexadecimal digits, as sixteen 16-bit limbs, the
    lowest first, written as an initializer's lines under 80 columns."""
    v = int(digits, 16)
    assert v < (1 << 256)
    limbs = ["0x%04xul" % ((v >> (16 * i)) & 0xFFFF) for i in range(16)]
    rows = [", ".join(limbs[i:i + 6]) for i in range(0, 16, 6)]
    return (",\n          ").join(rows)


def circ_limbs_macro(name, digits):
    """a number's hexadecimal digits from the binary point, a multiple of
    four of them, as a macro's initializer of 16-bit limbs, the first
    first, eight to a line (S603)."""
    assert len(digits) % 4 == 0
    limbs = ["0x%s" % digits[i:i + 4] for i in range(0, len(digits), 4)]
    out = ["#define " + name + " " * (79 - 9 - len(name)) + "\\",
           "    {" + " " * 74 + "\\"]
    for i in range(0, len(limbs), 8):
        last = (i + 8 >= len(limbs))
        text = "        " + ", ".join(limbs[i:i + 8]) + ("" if last else ",")
        out.append(text + " " * (79 - len(text)) + "\\")
    out.append("    }")
    return "\n".join(out)


SINCOS_TOP = 201          # the table's last index: 201.5/256 > pi/4
SINCOS_BITS = 320         # the table's series, in bits past the point


def circ_sincos_interval(i, bits=SINCOS_BITS):
    """sin and cos of i/256 as intervals of exact fractions, from their
    series in integers scaled by 2^bits: each term floored, so each sum lies
    below its exact value by at most its count of terms, plus the first
    term dropped, which bounds the tail."""
    from fractions import Fraction
    scale = 1 << bits
    x = (i * scale) // 256          # exact: 256 divides 2^bits
    sums = []
    for start in (1, 0):            # sin: x, x^3/3!, ...; cos: 1, x^2/2!, ...
        term = x if start == 1 else scale
        total = 0
        k = start
        n = 0
        sign = 1
        while term:
            total += sign * term
            term = (term * x // scale) * x // scale // ((k + 1) * (k + 2))
            k += 2
            n += 1
            sign = -sign
        slack = 2 * n + 2
        sums.append((Fraction(total - slack, scale),
                     Fraction(total + slack, scale)))
    return sums


def circ_sincos_rows():
    """each index's sin and cos as pairs: the high part the double nearest,
    the low part the double nearest the rest, each the same at both ends of
    its interval."""
    rows = [["0.0", "0.0", "1.0", "0.0"]]      # sin 0 and cos 0, exactly
    for i in range(1, SINCOS_TOP + 1):
        row = []
        for lo, hi in circ_sincos_interval(i):
            mh, eh = circ_round_both(lo, hi)
            h = circ_value(mh, eh)
            ml, el = circ_round_both(lo - h, hi - h)
            row += [exp_d_literal(mh, eh), exp_d_literal(ml, el)]
        rows.append(row)
    return rows


def circ_table_macro(name, rows):
    """a table as a macro's initializer, one value a line."""
    out = ["#define " + name + " " * (79 - 9 - len(name)) + "\\",
           "    {" + " " * 74 + "\\"]
    for j, row in enumerate(rows):
        for k, v in enumerate(row):
            last = (j == len(rows) - 1 and k == len(row) - 1)
            text = "        " + v + ("" if last else ",")
            out.append(text + " " * (79 - len(text)) + "\\")
    out.append("    }")
    return "\n".join(out)


def circ_near_parts():
    """pi/2 as P1 + P2 + P3: P1 and P2 of 33 bits, so that k P1 and k P2 are
    exact for k below 2^20, P3 the double nearest the rest."""
    plo, phi = circ_pi_fraction()
    lo, hi = plo / 2, phi / 2
    parts = []
    for bits in (33, 33, 53):
        m, e = circ_round_both(lo, hi, bits)
        parts.append(exp_d_literal(m, e))
        lo -= circ_value(m, e)
        hi -= circ_value(m, e)
    return parts


def circ_coefficient(num, den):
    """num/den's double, exact as written."""
    return exp_d_literal(*exp_d_round(num, den))


CIRCULAR_HEAD = r"""
/*
TABLE OF CONTENTS
=================
1.  THE REDUCTION BY PI/2
    ---------------------
    1.  Constants
    2.  Payne and Hanek's, in fixed point
    3.  Payne and Hanek's, in doubles
    4.  Cody and Waite's, in pairs of doubles
    5.  The fixed path's value as doubles
    6.  The reduction
    7.  Each path alone, and the caller's choice
2.  THE WRAPPING
    ------------
    1.  Into a turn, in radians
    2.  Into a turn, in degrees
3.  THE SINE AND COSINE
    -------------------
    1.  The table
    2.  The first phase, in pairs of doubles
    3.  The last phase, in fixed point
    4.  sin_c, cos_c and sincos_c
    5.  sin and cos
4.  THE TANGENT
    -----------
    1.  The first phase, in pairs of doubles
    2.  The last phase, in fixed point
    3.  tan_c and tan
5.  ONE NAME FOR EVERY FAMILY (C++)
*/

#ifndef DJINTERP_C_MATH_REAL_TRIGONOMETRIC_CIRCULAR_H
#define DJINTERP_C_MATH_REAL_TRIGONOMETRIC_CIRCULAR_H 1

// std
#include <float.h>             // DBL_MAX
#include <math.h>              // NAN
// djinterp
#include "../config/c/cfg_circular.h"  // D_CFG_MATH_REDUCE_*,
                                       // D_CFG_MATH_SINCOS_FIRST_PHASE
#include "./big_float.h"       // d_internal_math_big_div_dbl, ..._round_dbl
#include "./dd.h"              // dj_math_dd, d_math_dd_two_sum, ...
#include "./fixed_point.h"       // d_internal_math_exp_fixed_*_dbl,
                               // d_internal_math_exp_pow2_dbl
#include "./float_order.h"     // d_internal_math_binade_of_dbl
#include "./math_common.h"     // D_CONSTEXPR_CPP14_INLINE, D_MATH_DBL_EVAL_WIDE
#include "./remainder.h"       // d_math_remainder_c_dbl, d_math_fmod_c_dbl
#include "./reduction_options.h"  // dj_math_reduction_options_dbl
"""

CIRCULAR_BODY = r"""

//==============================================================================
// 1.  THE REDUCTION BY PI/2
//==============================================================================
// x = (4 j + q) pi/2 + r, q in [0, 4) and |r| at most pi/4 and a hair, j an
// integer: q and r are what a sine, a cosine or a wrapping into one turn needs
// of x, and r must be good to its own last bits however near x lies to a
// multiple of pi/2. Three paths. Below 2^31, Cody and Waite's: k, the integer
// nearest x 2/pi, and x - k pi/2 with pi/2 in four doubles, every product by k
// exact as a pair and every sum that cancels exact, the result a pair within
// 2^-103 of r, relatively (section 1.4). At any finite x, Payne and Hanek's:
// x's significand times the bits of 2/pi its exponent reaches, the integer
// part kept mod 4, then r = f pi/2 for the fraction f, two ways: in columns
// of doubles, 24 bits apart, f a pair and r a pair within 2^-102 of r
// (section 1.3); and in integer columns of 16-bit limbs, f in units of
// 2^-224 and r in fixed point, within 3.08 units of 2^-224, for a wrapping or
// a sine the pair cannot round and for a caller who asks for r to 158 bits
// (sections 1.2 and 1.5). No double lies nearer a multiple of pi/2 than
// 2^-60.89, 6381956970095103 2^797 the nearest, so each path keeps r to
// better than 2^-102 of itself (S511). Each path is public with its own
// contract, and the build's knobs choose which reduces x, by default Cody and
// Waite's below 2^31 and Payne and Hanek's in doubles past it (cfg_circular.h,
// sections 1.6 and 1.7, S563, S564).


// 1.1    Constants
//------------------------------------------------------------------------------
// The generator computes them with integers alone (S511).

// D_INTERNAL_MATH_TWO_OVER_PI_LIMBS_DBL
//   2/pi's first 1,280 bits, in 80 limbs of 16 bits from the binary point:
// limb k holds bits 16 k + 1 to 16 k + 16, bit i of weight 2^-i, bit 16 k + 1
// its highest. The fixed path reads bits up to a double's largest exponent,
// 1023, plus 236; each of its windows is two limbs and a shift (S603).
@TWO_OVER_PI_LIMBS@

#ifdef __cplusplus
// dj_internal_math_two_over_pi_limbs
//   struct: the limbs as a template's static member, so that every
// translation unit shares one copy and a constant evaluation can read it.
template <int Unused>
struct dj_internal_math_two_over_pi_limbs
{
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    static constexpr unsigned short value[80] =
        D_INTERNAL_MATH_TWO_OVER_PI_LIMBS_DBL;
#else
    static const unsigned short value[80];
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
};

#if !D_ENV_LANG_IS_CPP11_OR_HIGHER
template <int Unused>
const unsigned short dj_internal_math_two_over_pi_limbs<Unused>::value[80] =
    D_INTERNAL_MATH_TWO_OVER_PI_LIMBS_DBL;
#elif !D_ENV_LANG_IS_CPP17_OR_HIGHER
template <int Unused>
constexpr unsigned short dj_internal_math_two_over_pi_limbs<Unused>::value[80];
#endif
#endif  // __cplusplus

// d_internal_math_two_over_pi_limb_dbl
//   2/pi's limb _index, its bits 16 _index + 1 to 16 _index + 16, for _index
// from 0 to 79. In C a function's own table, so that a translation unit that
// never reaches it holds none.
D_CONSTEXPR_CPP14_INLINE unsigned long
d_internal_math_two_over_pi_limb_dbl(
    int _index
)
{
#ifdef __cplusplus
    return (unsigned long)dj_internal_math_two_over_pi_limbs<0>::value[_index];
#else
    static const unsigned short table[80] =
        D_INTERNAL_MATH_TWO_OVER_PI_LIMBS_DBL;

    return (unsigned long)table[_index];
#endif  // __cplusplus
}

// d_internal_math_circ_dd_dbl
//   the pair _high + _low, as given.
D_CONSTEXPR_CPP14_INLINE struct dj_math_dd
d_internal_math_circ_dd_dbl(
    double _high,
    double _low
)
{
    struct dj_math_dd result = { 0.0, 0.0 };

    result.high = _high;
    result.low  = _low;

    return result;
}

// d_internal_math_half_pi_multiple_dbl
//   c pi/2 as a pair for c from -2 to 4, its high part (_low false) the
// double nearest, its low part (_low true) the double nearest the rest:
// within 2^-107 of c pi/2, relatively; 0 for c 0. Each exact as written.
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_half_pi_multiple_dbl(
    int  _c,
    bool _low
)
{
    switch (_c)
    {
        case -2:
            return _low ? @M_2L@
                        : @M_2H@;
        case -1:
            return _low ? @M_1L@
                        : @M_1H@;
        case 1:
            return _low ? @M1L@
                        : @M1H@;
        case 2:
            return _low ? @M2L@
                        : @M2H@;
        case 3:
            return _low ? @M3L@
                        : @M3H@;
        case 4:
            return _low ? @M4L@
                        : @M4H@;
        default:
            return 0.0;
    }
}

// d_internal_math_half_pi_fixed_dbl
//   pi/2 2^224, rounded down, its sixteen limbs written by the generator
// from pi's bits, the lowest first: a value, so that no call decodes digits
// (S565).
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_fixed_dbl
d_internal_math_half_pi_fixed_dbl(void)
{
    const struct dj_internal_math_exp_fixed_dbl result =
        { { @HALF_PI_LIMBS@ } };

    return result;
}

// dj_internal_math_fixed_angle_dbl
//   struct: an argument reduced in fixed point: x = (4 j + quadrant) pi/2 +
// f pi/2, |f| <= 1/2 and a hair, f's magnitude in units of 2^-224.
struct dj_internal_math_fixed_angle_dbl
{
    struct dj_internal_math_exp_fixed_dbl f;         // |f| 2^224
    bool                                negative;  // whether f < 0
    int                                 quadrant;  // in [0, 4)
};


// 1.2    Payne and Hanek's, in fixed point
//------------------------------------------------------------------------------
// |x| = m 2^(e - 52), m an integer below 2^53, so x 2/pi = m 2^(e - 52) times
// the sum of 2/pi's bits b_i 2^-i. Each bit before i = e - 53 adds a multiple
// of 4, which the quadrant drops, and the bits past i = e + 236 add less
// than 2^(e + 1 - (e + 236)) = 2^-235 in all; so m times the window of bits
// e - 67 to e + 236 (19 limbs of 16, the first 14 bits multiples of 4 too)
// is x 2/pi mod 4 in units of 2^-288. The product is taken in columns of
// 16-bit limbs, each product of two limbs below 2^32 and split in halves as
// it lands, so no column passes 2^19 and no integer wider than 32 bits is
// needed; the lowest 64 bits are dropped and the bits from 2^2 up, leaving x
// 2/pi mod 4 in units of 2^-224, truncated: below the exact value by less
// than 1 + 2^-11 units. Its integer part is the quadrant; a fraction of 1/2
// or more is taken as f - 1, the quadrant one more, its magnitude 2^224 less
// the fraction. A negative x negates both.

// d_internal_math_two_over_pi_bits_dbl
//   bits _i to _i + 15 of 2/pi as a 16-bit integer, bit _i its highest, for
// _i up to 1264; a bit before the first, i below 1, is 0. The two limbs that
// hold them read, 32 bits, and the 16 wanted shifted down (S603); below 1,
// bits 1 to 16 shifted further. No call to itself, which a forced inline at
// -O0 refuses (chunk 71).
D_CONSTEXPR_CPP14_INLINE unsigned long
d_internal_math_two_over_pi_bits_dbl(
    int _i
)
{
    const int     start = (_i < 1) ? 1 : _i;
    const int     k     = (start - 1) / 16;
    unsigned long v     = 0;

    if (_i <= -15)
    {
        return 0ul;
    }

    // bits 16 k + 1 to 16 k + 32, then bits start to start + 15
    v = (d_internal_math_two_over_pi_limb_dbl(k) << 16) |
        d_internal_math_two_over_pi_limb_dbl(k + 1);
    v = (v >> (16 - ((start - 1) % 16))) & 0xFFFFul;

    return (_i < 1) ? (v >> (1 - _i))
                    : v;
}

// d_internal_math_reduce_fixed_dbl
//   _x reduced by pi/2 in fixed point, _x finite and |_x| >= 2^-60: f within
// 1 + 2^-11 units of 2^-224 of the exact fraction.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_fixed_angle_dbl
d_internal_math_reduce_fixed_dbl(
    double _x
)
{
    const double ax = (_x < 0.0) ? -_x : _x;
    const struct dj_internal_math_binade_dbl binade =
        d_internal_math_binade_of_dbl(ax);
    // 2^e <= |x| < 2^(e + 1); m = |x| 2^(52 - e), an integer, exactly
    const int     e      = binade.exponent;
    double        m      = (ax / binade.power) * 4503599627370496.0;
    unsigned long digits[4]   = { 0 };
    unsigned long window[19]  = { 0 };
    unsigned long columns[24] = { 0 };
    struct dj_internal_math_fixed_angle_dbl result =
        { { { 0 } }, false, 0 };
    int i = 0;
    int j = 0;

    // m's limbs, from 2^48 down, each division by a power of 2 exact
    for (i = 3; i >= 0; --i)
    {
        const double        weight = d_internal_math_exp_pow2_dbl(16 * i);
        const unsigned long digit  = (unsigned long)(m / weight);

        digits[i] = digit;
        m        -= (double)digit * weight;
    }

    // the window, limb j holding bits e + 221 - 16 j to e + 236 - 16 j
    for (j = 0; j < 19; ++j)
    {
        window[j] = d_internal_math_two_over_pi_bits_dbl((e + 221) - (16 * j));
    }

    for (i = 0; i < 4; ++i)
    {
        for (j = 0; j < 19; ++j)
        {
            const unsigned long p = digits[i] * window[j];

            columns[i + j]     += p & 0xFFFFul;
            columns[i + j + 1] += p >> 16;
        }
    }

    d_internal_math_exp_fixed_carry_dbl(columns, 24);

    // units of 2^-224 from column 4; the integer part's two bits in 18
    for (i = 0; i < 14; ++i)
    {
        result.f.limb[i] = columns[i + 4];
    }

    result.quadrant = (int)(columns[18] & 3ul);

    // a fraction of 1/2 or more: f - 1, the quadrant one more
    if (result.f.limb[13] >= 0x8000ul)
    {
        struct dj_internal_math_exp_fixed_dbl one = { { 0 } };

        one.limb[14]    = 1ul;
        result.f        = d_internal_math_exp_fixed_sub_dbl(one, result.f);
        result.negative = true;
        result.quadrant = (result.quadrant + 1) % 4;
    }

    if (_x < 0.0)
    {
        result.negative = !result.negative;
        result.quadrant = (4 - result.quadrant) % 4;
    }

    return result;
}

// d_internal_math_circ_round_dbl
//   _v 2^-224 rounded once to a double, ties to even; 0 for 0. The value is
// below 2^32, so no rounding reaches the subnormals. With b its bits and s =
// b - 53, m = floor(_v / 2^s) is gathered limb by limb from the top, each
// partial sum an integer below 2^53 and so exact; the bit below 2^s and
// whether any lies under it decide the rounding.
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_circ_round_dbl(
    struct dj_internal_math_exp_fixed_dbl _v
)
{
    const int bits = d_internal_math_exp_fixed_bits_dbl(_v);
    const int s    = (bits > 53) ? (bits - 53) : 0;
    const int q    = s / 16;
    const int o    = s % 16;
    double m       = 0.0;
    bool   half    = false;
    bool   sticky  = false;
    int    i       = 0;

    if (bits == 0)
    {
        return 0.0;
    }

    for (i = 15; i > q; --i)
    {
        m = (m * 65536.0) + (double)_v.limb[i];
    }

    m = (m * d_internal_math_exp_pow2_dbl(16 - o)) + (double)(_v.limb[q] >> o);

    if (s > 0)
    {
        // the bit at 2^(s - 1), and every bit below it
        const int r  = s - 1;
        const int rq = r / 16;
        const int ro = r % 16;

        half   = ((_v.limb[rq] >> ro) & 1ul) != 0;
        sticky = (_v.limb[rq] & ((1ul << ro) - 1ul)) != 0;

        for (i = 0; i < rq; ++i)
        {
            sticky = sticky || (_v.limb[i] != 0);
        }
    }

    if ( half && ( sticky || (d_internal_math_exp_fixed_bit_dbl(_v, s) != 0) ) )
    {
        m += 1.0;
    }

    return m * d_internal_math_exp_pow2_dbl(s - 224);
}

// dj_internal_math_angle_dbl
//   struct: an argument reduced by pi/2 as a pair: x = (4 j + quadrant) pi/2
// + r, |r| <= pi/4 and a hair.
struct dj_internal_math_angle_dbl
{
    struct dj_math_dd r;
    int               quadrant;  // in [0, 4)
};


// 1.3    Payne and Hanek's, in doubles
//------------------------------------------------------------------------------
// The pair's path past 2^31, and for any |x| >= 1/2. x's bits in 24-bit
// pieces b_J of weight 2^(24 J), J from J0 - 3 to J0, 2^(24 J0) <= |x| <
// 2^(24 (J0 + 1)), found by climbing the squares 2^(24 2^k); 2/pi's in pieces
// D_k of weight 2^(-24 k). Column n of x 2/pi, of weight 2^(-24 n), is the sum
// of b_J D_(n + J), each product of two integers below 2^24 and the sum of
// four below 2^50, exact in doubles, so that a fused multiply-add changes
// nothing; the columns before 0 are multiples of 4, which the quadrant drops,
// and those past 9 add less than 2^-190. Each column splits exactly into its
// part from 2^24 up, by the shift 1.5 2^52 (floor(v 2^-24 - 1/2 + 2^-25)
// rounded to nearest, which no tie reaches), and the rest; then integers
// carry them into 24-bit digits from the last, every value below 2^28, so
// that no integer wider than 32 bits is needed: column 0 is the integer part,
// whose two lowest bits are the quadrant, and digits 1 to 9 the fraction. A
// fraction of 1/2 or more is taken as f - 1, the quadrant one more, its
// magnitude the digits' complements, less than 2^-216 from it. No double lies
// nearer a multiple of pi/2 than 2^-60.89, so |f| >= 2^-61.54 and one of the
// first three digits is not 0; from the first, t, the pair is digits t to t +
// 5 as three exact doubles of 48 bits, the first two summed exactly by
// Fast2Sum, the third added to the low part, and normalized by Fast2Sum:
// within 2^-105.99 of f, relatively, the one rounding 2^-106 and the digits
// dropped 2^-120 (proofs/reduce_far.py). 40 products of doubles and 10 carries
// of integers, against the fixed path's 76 products and its 19 windows of
// 2/pi's bits (chunk 71, S523's fifth group).

// D_INTERNAL_MATH_TWO_OVER_PI_PIECES_DBL
//   2/pi in 24-bit pieces: value k + 4 is D_k, of weight 2^(-24 k), for k
// from 1 to 51, the five before it 0, D_k for k from -4 to 0, which a small
// x's column reaches.
@TWO_OVER_PI_PIECES@

#if !D_MATH_DBL_EVAL_WIDE
#ifdef __cplusplus
// dj_internal_math_two_over_pi_pieces
//   struct: the pieces as a template's static member, so that every
// translation unit shares one copy and a constant evaluation can read it.
template <int Unused>
struct dj_internal_math_two_over_pi_pieces
{
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    static constexpr double value[56] = D_INTERNAL_MATH_TWO_OVER_PI_PIECES_DBL;
#else
    static const double value[56];
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
};

#if !D_ENV_LANG_IS_CPP11_OR_HIGHER
template <int Unused>
const double dj_internal_math_two_over_pi_pieces<Unused>::value[56] =
    D_INTERNAL_MATH_TWO_OVER_PI_PIECES_DBL;
#elif !D_ENV_LANG_IS_CPP17_OR_HIGHER
template <int Unused>
constexpr double dj_internal_math_two_over_pi_pieces<Unused>::value[56];
#endif
#endif  // __cplusplus

// d_internal_math_two_over_pi_piece_dbl
//   the pieces' _index-th value. In C a function's own table, so that a
// translation unit that never reaches it holds none.
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_two_over_pi_piece_dbl(
    int _index
)
{
#ifdef __cplusplus
    return dj_internal_math_two_over_pi_pieces<0>::value[_index];
#else
    static const double table[56] = D_INTERNAL_MATH_TWO_OVER_PI_PIECES_DBL;

    return table[_index];
#endif  // __cplusplus
}

// d_internal_math_circ_product_dbl
//   the pair _x times the pair _c, |_x.low| and |_c.low| at most half an ulp
// of their high parts: dd.h's product with its two cross products taken
// exactly, so that every product is exact or the high part of an exact one
// whose rest is used, which no compiler fuses with an add: the same bits in
// every build, as in a constant evaluation, where dd.h's product follows a
// build that fuses (S570). _x.low _c.low is left out; within 8u^2
// (proofs/reduce_fused.py).
D_CONSTEXPR_CPP14_INLINE struct dj_math_dd
d_internal_math_circ_product_dbl(
    struct dj_math_dd _x,
    struct dj_math_dd _c
)
{
    const struct dj_math_dd p = d_math_dd_two_product(_x.high, _c.high);
    const struct dj_math_dd q = d_math_dd_two_product(_x.high, _c.low);
    const struct dj_math_dd v = d_math_dd_two_product(_x.low, _c.high);

    return d_math_dd_fast_two_sum(
        p.high, p.low + ((q.high + v.high) + (q.low + v.low)));
}

// d_internal_math_reduce_far_dbl
//   _x reduced by pi/2, _x finite and |_x| >= 1/2: f as a pair, within
// 2^-105.99 of f, relatively, times pi/2 as the pair C0 + C1, within 2^-108.3
// of it, by circ_product, within 8u^2: r within 2^-102 of itself, relatively,
// the same bits in every build (S570).
D_MATH_FN_COLD struct dj_internal_math_angle_dbl
d_internal_math_reduce_far_dbl(
    double _x
)
{
    // 2^24 and 2^-24, 1.5 2^52, and 2^-25 - 1/2
    const double up    = 16777216.0;
    const double down  = (1.0 / 16777216.0);
    const double shift = 6755399441055744.0;
    const double below = (1.0 / 33554432.0) - 0.5;
    // 2^(24 2^k) and their reciprocals, each exact
    const double s1    = up * up;
    const double s2    = s1 * s1;
    const double s3    = s2 * s2;
    const double s4    = s3 * s3;
    const double s5    = s4 * s4;
    const double i1    = down * down;
    const double i2    = i1 * i1;
    const double i3    = i2 * i2;
    const double i4    = i3 * i3;
    const double i5    = i4 * i4;
    const double ax    = (_x < 0.0) ? -_x : _x;
    double piece[4]    = { 0.0, 0.0, 0.0, 0.0 };
    double high[10]    = { 0.0 };
    double low[10]     = { 0.0 };
    long   digit[10]   = { 0 };
    double y           = ax;
    long   carry       = 0;
    long   flip        = 0;
    int    top         = 0;
    int    quadrant    = 0;
    int    i           = 0;
    int    n           = 0;
    struct dj_internal_math_angle_dbl result = { { 0.0, 0.0 }, 0 };

    // J0, and y = |x| 2^(-24 J0) in [1, 2^24), each step exact
    if (ax < 1.0)
    {
        top = -1;
        y   = ax * up;
    }
    else
    {
        if (y >= s5) { y *= i5; top += 32; }
        if (y >= s4) { y *= i4; top += 16; }
        if (y >= s3) { y *= i3; top += 8; }
        if (y >= s2) { y *= i2; top += 4; }
        if (y >= s1) { y *= i1; top += 2; }
        if (y >= up) { y *= down; top += 1; }
    }

    // the pieces b_(J0 - i), from the top: each an integer below 2^24, the
    // rest exact
    for (i = 0; i < 3; ++i)
    {
        piece[i] = (double)(long)y;
        y        = (y - piece[i]) * up;
    }

    piece[3] = y;

    // each column v, exactly, split at 2^24: high[n] = floor(v 2^-24), and
    // low[n] the rest
    for (n = 0; n < 10; ++n)
    {
        double v = 0.0;

        for (i = 0; i < 4; ++i)
        {
            v += piece[i] *
                 d_internal_math_two_over_pi_piece_dbl(((n + top) - i) + 4);
        }

        high[n] = (((v * down) + below) + shift) - shift;
        low[n]  = v - (high[n] * up);
    }

    // the digits, from the last: column n's rest and column n + 1's part
    // above, exact and below 2^27, with the carry
    for (n = 9; n >= 1; --n)
    {
        const double above = (n < 9) ? high[n + 1] : 0.0;
        const long   t     = (long)(low[n] + above) + carry;

        digit[n] = t & 0xFFFFFFL;
        carry    = t >> 24;
    }

    quadrant = (int)(((long)(low[0] + high[1]) + carry) & 3L);

    // a fraction of 1/2 or more: f - 1, the quadrant one more, its magnitude
    // the complements
    flip     = digit[1] >> 23;
    quadrant = (quadrant + (int)flip) & 3;

    for (n = 1; n < 10; ++n)
    {
        digit[n] ^= flip * 0xFFFFFFL;
    }

    {
        // t, the first digit not 0 among the first three, and 2^(-24 (t + 1))
        const int    t = (digit[1] != 0) ? 1 : ((digit[2] != 0) ? 2 : 3);
        const double w = (t == 1) ? i1
                                  : ((t == 2) ? (i1 * down) : (i1 * i1));
        const double a = ( ((double)digit[t] * up) +
                           (double)digit[t + 1] ) * w;
        const double b = ( ((double)digit[t + 2] * up) +
                           (double)digit[t + 3] ) * (w * i1);
        const double c = ( ((double)digit[t + 4] * up) +
                           (double)digit[t + 5] ) * (w * i2);
        const struct dj_math_dd s = d_math_dd_fast_two_sum(a, b);
        const struct dj_math_dd f =
            d_math_dd_fast_two_sum(s.high, s.low + c);
        const bool minus = ((flip != 0) != (_x < 0.0));

        result.r = d_internal_math_circ_product_dbl(
            minus ? d_math_dd_neg(f) : f,
            d_internal_math_circ_dd_dbl(@C0@,
                                    @C1@));
        result.quadrant = (_x < 0.0) ? ((4 - quadrant) % 4)
                                     : quadrant;
    }

    return result;
}
#endif  // !D_MATH_DBL_EVAL_WIDE

// 1.4    Cody and Waite's, in pairs of doubles
//------------------------------------------------------------------------------
// For |x| < 2^31: k, the integer nearest x inv, the exact product of x and
// 2/pi's double, its ties to even: the product's high part rounded by the
// shift 1.5 2^52, and one more or less where that lands on a half and the
// product's rest lies past it, |k| <= 1367130551; pi/2 = C0 + C1 + C2 + C3 +
// tau, each the double nearest what remains, |tau| < 2^-217. Then, each
// product as an exact pair (dd.h's two_product), k C0 = p1 + e1; s = x - p1,
// exact (x and p1 lie within a binade of each other and |s| < 1, a multiple of
// the smaller one's last place); s - e1 and that less p2's high part exactly,
// by TwoSum, to h2 plus the rests; the rests, e2, k C2 and k C3 summed as a
// pair, the last step by TwoSum; and h2 plus that pair by AccurateDWPlusDW.
// Every product is exact, or the high part of an exact one whose rest is
// used, which no compiler fuses with an add: the same bits in every build, as
// in a constant evaluation (S570; chunk 69 took k and k C3 from high parts
// alone, which gcc fuses with the next add in a build that fuses). Every sum
// that cancels is exact, so the only roundings are the pair sum's, within
// 3u^2 of the result, the small sum's five, and tau's, together below
// 2^-116.1 of r: within 2^-104.4 of r, relatively, since |r| >= 2^-60.49
// below 2^31 (chunk 69's record, proofs/reduce_bounds.py, and chunk 76's,
// proofs/reduce_fused.py), stated as 2^-103. Where double is evaluated wider
// than double, a 32-bit x87, TwoSum is not exact and this path is not taken.

#if !D_MATH_DBL_EVAL_WIDE
// d_internal_math_reduce_pair_dbl
//   _x reduced by pi/2, |_x| < 2^31: r within 2^-103 of x - k pi/2,
// relatively.
D_MATH_FN_COLD struct dj_internal_math_angle_dbl
d_internal_math_reduce_pair_dbl(
    double _x
)
{
    // 2/pi, and 1.5 2^52
    const double inv   = @INV@;
    const double shift = 6755399441055744.0;
    // pi/2 in four doubles
    const double c0 = @C0@;
    const double c1 = @C1@;
    const double c2 = @C2@;
    const double c3 = @C3@;
    // x inv exactly, its high part rounded to an integer, and where it lies
    // from that integer: exact, a multiple of the high part's last place
    const struct dj_math_dd xi      = d_math_dd_two_product(_x, inv);
    const double            nearest = (xi.high + shift) - shift;
    const double            off     = xi.high - nearest;
    // on a half, the rest says which side the product lies
    const double k = ((off == 0.5) && (xi.low > 0.0))
                         ? (nearest + 1.0)
                         : (((off == -0.5) && (xi.low < 0.0)) ? (nearest - 1.0)
                                                                 : nearest);
    struct dj_internal_math_angle_dbl result = { { 0.0, 0.0 }, 0 };

    if (k == 0.0)
    {
        result.r.high = _x;

        return result;
    }

    {
        const struct dj_math_dd p1 = d_math_dd_two_product(k, c0);
        const struct dj_math_dd p2 = d_math_dd_two_product(k, c1);
        const struct dj_math_dd p3 = d_math_dd_two_product(k, c2);
        const struct dj_math_dd p4 = d_math_dd_two_product(k, c3);
        const double            s  = _x - p1.high;
        const struct dj_math_dd h1 = d_math_dd_two_sum(s, -p1.low);
        const struct dj_math_dd h2 = d_math_dd_two_sum(h1.high, -p2.high);
        const struct dj_math_dd a1 = d_math_dd_two_sum(h1.low, h2.low);
        const struct dj_math_dd a2 = d_math_dd_two_sum(a1.high, -p2.low);
        const struct dj_math_dd a3 = d_math_dd_two_sum(a2.high, -p3.high);
        const double            b  = ((a1.low + a2.low) + a3.low) +
                                     ((-p3.low - p4.high) - p4.low);
        const long              n  = (long)k;

        result.r = d_math_dd_add(d_internal_math_circ_dd_dbl(h2.high, 0.0),
                                 d_math_dd_two_sum(a3.high, b));
        result.quadrant = (int)(((n % 4) + 4) % 4);
    }

    return result;
}
#endif  // !D_MATH_DBL_EVAL_WIDE


// 1.5    The fixed path's value as doubles
//------------------------------------------------------------------------------
// r = f pi/2 from the fixed path is within 3.08 units of 2^-224 of r: f
// within 1 + 2^-11 units, times pi/2 2^224 rounded down, half a unit at most
// for |f| <= 1/2, and the product truncated, below by less than a unit
// (proofs/reduce_options.py). As doubles, r is its rounding, then the
// rounding of what remains, and the rounding of what remains of that: each
// part at most half an ulp of the one before, and each a multiple of 2^-224
// (r's rounding is at least 2^-61, so its last bit is at least 2^-113, and a
// remainder that rounds to a part with bits below 2^-224 is below 2^-171,
// where its 53 bits hold it whole), so that each remainder is exact in fixed
// point. Two parts are within u^2 = 2^-106 of the fixed value and three
// within u^3 = 2^-159, relatively; of r, since |r| >= 2^-60.89, within
// 2^-105.99 and 2^-158.76 (S564). Integer arithmetic and exact conversions,
// so where double is evaluated wider than double, a 32-bit x87, the same
// bits.

// dj_math_reduction_dbl
//   struct: x reduced by pi/2 at the precision its caller asked for (S564):
// x = (4 j + quadrant) pi/2 + r for an integer j, |r| at most pi/4 and a
// hair. r = part[0] + part[1] + part[2], unevaluated, each part at most half
// an ulp of the one before: a pair, part[2] 0, or three parts. word[] holds
// |r| 2^224 in fixed point, 32 bits a word, the lowest first, within 3.08
// units of it, where the fixed precision was asked, and 0 otherwise.
struct dj_math_reduction_dbl
{
    double        part[3];   // r = part[0] + part[1] + part[2]
    unsigned long word[7];   // |r| 2^224: word[i] of weight 2^(32 i)
    bool          negative;  // whether r < 0
    int           quadrant;  // in [0, 4)
};

// dj_internal_math_circ_part_dbl
//   struct: one part taken from a value in fixed point, and what remains.
struct dj_internal_math_circ_part_dbl
{
    struct dj_internal_math_exp_fixed_dbl rest;      // |what remains| 2^224
    double                                value;     // the part
    bool                                  negative;  // what remains < 0
};

// d_internal_math_circ_peel_dbl
//   the double nearest _v 2^-224, of sign _negative, ties to even, and what
// remains of the value when it is taken away, exactly, _v below 2^224: with
// b its bits and s = b - 53, the part is m = floor(_v / 2^s), plus one where
// the bits below 2^s pass half of it or meet it with m odd, times 2^s; what
// remains is those bits, or, where m took the one, 2^s less them, of the
// other sign. Gathered as circ_round gathers it, with no division and no
// conversion back. A zero part is +0.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_circ_part_dbl
d_internal_math_circ_peel_dbl(
    struct dj_internal_math_exp_fixed_dbl _v,
    bool                                  _negative
)
{
    const int bits = d_internal_math_exp_fixed_bits_dbl(_v);
    const int s    = (bits > 53) ? (bits - 53) : 0;
    const int q    = s / 16;
    const int o    = s % 16;
    double    m    = 0.0;
    double    w    = 0.0;
    bool      up   = false;
    int       i    = 0;
    struct dj_internal_math_circ_part_dbl result = { { { 0 } }, 0.0, false };

    // m = floor(v / 2^s), each partial sum an integer below 2^53
    for (i = 15; i > q; --i)
    {
        m = (m * 65536.0) + (double)_v.limb[i];
    }

    m = (m * d_internal_math_exp_pow2_dbl(16 - o)) +
        (double)(_v.limb[q] >> o);

    // the bits below 2^s
    for (i = 0; i < q; ++i)
    {
        result.rest.limb[i] = _v.limb[i];
    }

    result.rest.limb[q] = _v.limb[q] & ((1ul << o) - 1ul);

    if (s > 0)
    {
        // the bit at 2^(s - 1), whether any lies below it, and m's parity
        const unsigned long half = d_internal_math_exp_fixed_bit_dbl(_v, s - 1);
        const unsigned long odd  = d_internal_math_exp_fixed_bit_dbl(_v, s);
        struct dj_internal_math_exp_fixed_dbl below = result.rest;

        below.limb[(s - 1) / 16] &= ~(1ul << ((s - 1) % 16));
        up = (half != 0) &&
             ( (odd != 0) ||
               (d_internal_math_exp_fixed_bits_dbl(below) != 0) );
    }

    result.negative = _negative;

    if (up)
    {
        struct dj_internal_math_exp_fixed_dbl unit = { { 0 } };

        m += 1.0;
        unit.limb[q]    = 1ul << o;
        result.rest     = d_internal_math_exp_fixed_sub_dbl(unit, result.rest);
        result.negative = !_negative;
    }

    w            = m * d_internal_math_exp_pow2_dbl(s - 224);
    result.value = ( (w == 0.0) || !_negative ) ? w : -w;

    return result;
}

// d_internal_math_reduction_of_fixed_dbl
//   the reduction from the fixed path's _a: r = f pi/2 in fixed point,
// within 3.08 units of 2^-224, and its three parts; word[] r's fixed value
// where _words, and 0 otherwise. Out of line, as the other paths are, so
// that a caller that chooses at run time stays small.
D_MATH_FN_COLD struct dj_math_reduction_dbl
d_internal_math_reduction_of_fixed_dbl(
    struct dj_internal_math_fixed_angle_dbl _a,
    bool                                    _words
)
{
    const struct dj_internal_math_exp_fixed_dbl t =
        d_internal_math_exp_fixed_mul_dbl(
            _a.f, d_internal_math_half_pi_fixed_dbl());
    const struct dj_internal_math_circ_part_dbl p0 =
        d_internal_math_circ_peel_dbl(t, _a.negative);
    const struct dj_internal_math_circ_part_dbl p1 =
        d_internal_math_circ_peel_dbl(p0.rest, p0.negative);
    const double l = d_internal_math_circ_round_dbl(p1.rest);
    struct dj_math_reduction_dbl result =
        { { 0.0, 0.0, 0.0 }, { 0 }, false, 0 };
    int i = 0;

    result.part[0]  = p0.value;
    result.part[1]  = p1.value;
    result.part[2]  = ( (l == 0.0) || !p1.negative ) ? l : -l;
    result.negative = _a.negative;
    result.quadrant = _a.quadrant;

    if (_words)
    {
        // limbs 14 and 15, the integer part, are 0: |r| < 1
        for (i = 0; i < 7; ++i)
        {
            result.word[i] = t.limb[2 * i] | (t.limb[(2 * i) + 1] << 16);
        }
    }

    return result;
}

// d_internal_math_angle_of_fixed_dbl
//   the fixed path's _a as a pair, the first two parts of its value: within
// 2^-105.99 of r, relatively.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_angle_dbl
d_internal_math_angle_of_fixed_dbl(
    struct dj_internal_math_fixed_angle_dbl _a
)
{
    const struct dj_math_reduction_dbl v =
        d_internal_math_reduction_of_fixed_dbl(_a, false);
    struct dj_internal_math_angle_dbl result = { { 0.0, 0.0 }, 0 };

    result.r        = d_internal_math_circ_dd_dbl(v.part[0], v.part[1]);
    result.quadrant = v.quadrant;

    return result;
}


// 1.6    The reduction
//------------------------------------------------------------------------------
// reduce_half_pi gives r as a pair and the quadrant q in [0, 4), x = (4 j +
// q) pi/2 + r for an integer j, |r| at most pi/4 and a hair: r within 2^-102
// of itself, relatively, at every finite x (S512), by the path the build's
// knobs name (cfg_circular.h, S563): by default Cody and Waite's way below
// D_CFG_MATH_REDUCE_PAIR_LIMIT, 2^31, and Payne and Hanek's in doubles past
// it; or Payne and Hanek's at every x; or the fixed path's value as a pair at
// every x. Each keeps the bound, but each gives its own last bits: the same
// knobs, the same bits, wherever they compile. |x| at most pi/4's double is r
// itself, q 0; NaN and the infinities give NaN, q 0. A constant expression
// from C++14. Where double is evaluated wider than double, a 32-bit x87, it
// refuses to compile, as exp and log do: build with -msse2 -mfpmath=sse
// (math_common.h, D_MATH_DBL_REFUSE); d_math_reduce_half_pi_fixed_dbl
// compiles there (section 1.7). Where the refusal cannot be made, NaN.

#if !D_MATH_DBL_EVAL_WIDE
// d_internal_math_reduce_path_dbl
//   _x reduced by pi/2 as a pair by the path _path names, one of
// cfg_circular.h's D_CFG_MATH_REDUCE_PATH_ values, |_x| finite and past
// pi/4's double: Payne and Hanek's in doubles, or the fixed path's value as a
// pair, at every x; for any other value, the automatic path's, Cody and
// Waite's way below D_CFG_MATH_REDUCE_PAIR_LIMIT and Payne and Hanek's past
// it. Called with the knob D_CFG_MATH_REDUCE_PATH, a constant, it is that
// path's alone once inlined.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_angle_dbl
d_internal_math_reduce_path_dbl(
    double _x,
    int    _path
)
{
    const double limit = (double)D_CFG_MATH_REDUCE_PAIR_LIMIT;

    if (_path == D_CFG_MATH_REDUCE_PATH_FIXED)
    {
        return d_internal_math_angle_of_fixed_dbl(
            d_internal_math_reduce_fixed_dbl(_x));
    }

    if (_path == D_CFG_MATH_REDUCE_PATH_PAYNE_HANEK)
    {
        return d_internal_math_reduce_far_dbl(_x);
    }

    return ( (_x < limit) && (_x > -limit) )
        ? d_internal_math_reduce_pair_dbl(_x)
        : d_internal_math_reduce_far_dbl(_x);
}
#endif  // !D_MATH_DBL_EVAL_WIDE

D_CONSTEXPR_CPP14_INLINE struct dj_math_dd
d_math_reduce_half_pi_dbl(
    double _x,
    int*   _quadrant
)
{
    const double ax = (_x < 0.0) ? -_x : _x;

    D_MATH_DBL_REFUSE(_x);

    *_quadrant = 0;

    if (!(ax <= DBL_MAX))
    {
        return d_internal_math_circ_dd_dbl(_x - _x, 0.0);
    }

    // pi/4's double, which is below pi/4
    if (ax <= @PIO4@)
    {
        return d_internal_math_circ_dd_dbl(_x, 0.0);
    }

#if !D_MATH_DBL_EVAL_WIDE
    {
        const struct dj_internal_math_angle_dbl a =
            d_internal_math_reduce_path_dbl(_x, D_CFG_MATH_REDUCE_PATH);

        *_quadrant = a.quadrant;

        return a.r;
    }
#else
    return d_internal_math_circ_dd_dbl(d_internal_math_nan_dbl(), 0.0);
#endif  // !D_MATH_DBL_EVAL_WIDE
}


// 1.7    Each path alone, and the caller's choice
//------------------------------------------------------------------------------
// Each path is public, with its own contract, whatever the knobs say (S563):
// reduce_half_pi_cody_waite, Cody and Waite's way, for |x| below 2^31, r a
// pair within 2^-103, NaN past 2^31; reduce_half_pi_payne_hanek, Payne and
// Hanek's in doubles, at any finite x, within 2^-102; reduce_half_pi_fixed,
// the fixed path, at any finite x, r in fixed point within 3.08 units of
// 2^-224 and as three doubles within 2^-158. reduce_half_pi_with takes a
// path and a precision at run time (S564): the pair by the path the options
// name, or, by the fixed path, which alone reaches them, r as three doubles,
// or in fixed point and as three doubles. Each gives |x| at most pi/4's
// double as r itself, q 0, and NaN and the infinities as NaN, q 0, word[]
// then |x| 2^224 rounded down, x itself from 2^-171; each is a constant
// expression from C++14. Where double is evaluated wider than double, a
// 32-bit x87, the fixed path's alone compiles, with the same bits: the
// others refuse, as reduce_half_pi does. reduce_half_pi_with's options,
// dj_math_reduction_options_dbl, are reduction_options.h's, a header of
// their own, as the guides' rule of 2026.12.20 has options another header
// or a test reads.

// d_math_reduce_half_pi_cody_waite_dbl
//   _x reduced by pi/2 by Cody and Waite's way alone (section 1.4), |_x| below
// 2^31: r as a pair within 2^-103 of x - k pi/2, relatively, and *_quadrant
// k mod 4. Past 2^31, where its quotient and bound do not reach, NaN, q 0.
D_CONSTEXPR_CPP14_INLINE struct dj_math_dd
d_math_reduce_half_pi_cody_waite_dbl(
    double _x,
    int*   _quadrant
)
{
    const double ax = (_x < 0.0) ? -_x : _x;

    D_MATH_DBL_REFUSE(_x);

    *_quadrant = 0;

    // NaN, the infinities, and past 2^31
    if (!(ax < 2147483648.0))
    {
        return d_internal_math_circ_dd_dbl(d_internal_math_nan_dbl(), 0.0);
    }

    // pi/4's double, which is below pi/4
    if (ax <= @PIO4@)
    {
        return d_internal_math_circ_dd_dbl(_x, 0.0);
    }

#if !D_MATH_DBL_EVAL_WIDE
    {
        const struct dj_internal_math_angle_dbl a =
            d_internal_math_reduce_pair_dbl(_x);

        *_quadrant = a.quadrant;

        return a.r;
    }
#else
    return d_internal_math_circ_dd_dbl(d_internal_math_nan_dbl(), 0.0);
#endif  // !D_MATH_DBL_EVAL_WIDE
}

// d_math_reduce_half_pi_payne_hanek_dbl
//   _x reduced by pi/2 by Payne and Hanek's way in doubles alone (section
// 1.3), at any finite x: r as a pair within 2^-102 of x - k pi/2,
// relatively, and *_quadrant k mod 4.
D_CONSTEXPR_CPP14_INLINE struct dj_math_dd
d_math_reduce_half_pi_payne_hanek_dbl(
    double _x,
    int*   _quadrant
)
{
    const double ax = (_x < 0.0) ? -_x : _x;

    D_MATH_DBL_REFUSE(_x);

    *_quadrant = 0;

    if (!(ax <= DBL_MAX))
    {
        return d_internal_math_circ_dd_dbl(_x - _x, 0.0);
    }

    // pi/4's double, which is below pi/4
    if (ax <= @PIO4@)
    {
        return d_internal_math_circ_dd_dbl(_x, 0.0);
    }

#if !D_MATH_DBL_EVAL_WIDE
    {
        const struct dj_internal_math_angle_dbl a =
            d_internal_math_reduce_far_dbl(_x);

        *_quadrant = a.quadrant;

        return a.r;
    }
#else
    return d_internal_math_circ_dd_dbl(d_internal_math_nan_dbl(), 0.0);
#endif  // !D_MATH_DBL_EVAL_WIDE
}

// d_math_reduce_half_pi_fixed_dbl
//   _x reduced by pi/2 by the fixed path alone (section 1.2), at any finite
// x: r in fixed point, word[], within 3.08 units of 2^-224, and as three
// doubles within 2^-158, relatively (section 1.5), its sign and quadrant.
D_CONSTEXPR_CPP14_INLINE struct dj_math_reduction_dbl
d_math_reduce_half_pi_fixed_dbl(
    double _x
)
{
    const double ax = (_x < 0.0) ? -_x : _x;
    struct dj_math_reduction_dbl result =
        { { 0.0, 0.0, 0.0 }, { 0 }, false, 0 };

    if (!(ax <= DBL_MAX))
    {
        result.part[0] = _x - _x;

        return result;
    }

    // pi/4's double, which is below pi/4: r is x, its fixed form exact from
    // 2^-171 and rounded down below it
    if (ax <= @PIO4@)
    {
        const struct dj_internal_math_exp_fixed_dbl v =
            d_internal_math_exp_fixed_of_dbl(_x);
        int i = 0;

        result.part[0]  = _x;
        result.negative = (_x < 0.0);

        for (i = 0; i < 7; ++i)
        {
            result.word[i] = v.limb[2 * i] | (v.limb[(2 * i) + 1] << 16);
        }

        return result;
    }

    return d_internal_math_reduction_of_fixed_dbl(
        d_internal_math_reduce_fixed_dbl(_x), true);
}

// d_math_reduce_half_pi_with_dbl
//   _x reduced by pi/2 as _options ask (S564): the pair precision by its
// path, part[2] and word[] 0; the triple precision, the fixed path's three
// parts, word[] 0; the fixed precision, the fixed path's value both ways,
// reduce_half_pi_fixed's. The path matters for the pair alone: the fixed
// path is the one that reaches the others.
D_CONSTEXPR_CPP14_INLINE struct dj_math_reduction_dbl
d_math_reduce_half_pi_with_dbl(
    double                               _x,
    struct dj_math_reduction_options_dbl _options
)
{
    const double ax = (_x < 0.0) ? -_x : _x;
    struct dj_math_reduction_dbl result =
        { { 0.0, 0.0, 0.0 }, { 0 }, false, 0 };

    D_MATH_DBL_REFUSE(_x);

    if ( (_options.precision == D_CFG_MATH_REDUCE_PRECISION_TRIPLE) ||
         (_options.precision == D_CFG_MATH_REDUCE_PRECISION_FIXED) )
    {
        int i = 0;

        result = d_math_reduce_half_pi_fixed_dbl(_x);

        if (_options.precision == D_CFG_MATH_REDUCE_PRECISION_TRIPLE)
        {
            for (i = 0; i < 7; ++i)
            {
                result.word[i] = 0ul;
            }
        }

        return result;
    }

    if (!(ax <= DBL_MAX))
    {
        result.part[0] = _x - _x;

        return result;
    }

    result.part[0]  = _x;
    result.negative = (_x < 0.0);

    // pi/4's double, which is below pi/4
    if (ax <= @PIO4@)
    {
        return result;
    }

#if !D_MATH_DBL_EVAL_WIDE
    {
        const struct dj_internal_math_angle_dbl a =
            d_internal_math_reduce_path_dbl(_x, _options.path);

        result.part[0]  = a.r.high;
        result.part[1]  = a.r.low;
        result.negative = (a.r.high < 0.0);
        result.quadrant = a.quadrant;
    }
#else
    result.part[0] = d_internal_math_nan_dbl();
#endif  // !D_MATH_DBL_EVAL_WIDE

    return result;
}


//==============================================================================
// 2.  THE WRAPPING
//==============================================================================


// 2.1    Into a turn, in radians
//------------------------------------------------------------------------------
// wrap_pi is the double nearest x - 2 pi n, n the integer nearest x / (2 pi):
// x's angle in [-pi, pi], correctly rounded at every finite x, however large
// (S513). pi is not a double, and the double nearest it lies below it, so no
// result passes it either way and no x's exact angle is pi; |x| <= pi is x
// itself. wrap_two_pi is the double nearest x - 2 pi n, n the greatest integer
// at most x / (2 pi): the angle in [0, 2 pi), which the double nearest 2 pi,
// below it, bounds too; x in [0, 2 pi) is x itself, a zero's sign kept, and x
// in (-2^-60, 0) that double. The angle is the reduction's r as a pair, by
// the path the knobs name, plus c pi/2, c from -2 to 4 as the quadrant and
// r's sign give it: within 2^-100 of the angle, relatively, and rounded where
// the interval that bound allows rounds one way, as Ziv's method has it;
// where it does not, the fixed path: (q + f) pi/2, its magnitude within 6.6
// units of 2^-224 of the angle's, 2^-221.28, rounded once. No double's angle
// comes so near a rounding boundary: a search that leaves out no double, cell
// by cell over the binades of x and of the angle, finds the nearest at
// 0x1.b16df69b18624p+437, its angle 2^-116.99 from a midpoint, 104 bits
// farther than the fixed path's error (S558). Where the knobs name the fixed
// path, every x takes it (cfg_circular.h, S563): the same bits at every
// setting. NaN and the infinities give NaN. A constant expression from C++14.
// Where double is evaluated wider than double, a 32-bit x87, every x takes
// the fixed path, which is integer arithmetic and exact conversions: the same
// bits, slower.

// d_internal_math_wrap_fixed_dbl
//   _x's angle by the fixed path: in [-pi, pi] (_upper false) or [0, 2 pi)
// (_upper true), rounded once.
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_wrap_fixed_dbl(
    double _x,
    bool   _upper
)
{
    const struct dj_internal_math_fixed_angle_dbl a =
        d_internal_math_reduce_fixed_dbl(_x);
    struct dj_internal_math_exp_fixed_dbl whole = { { 0 } };
    struct dj_internal_math_exp_fixed_dbl s     = { { 0 } };
    // s = q + f as A plus or minus |f|, its sign negative; A from 0 to 4
    int  base     = a.quadrant;
    bool negative = false;
    bool add      = !a.negative;

    if (_upper)
    {
        // [0, 4): a negative f below quadrant 0 wraps to 4 - |f|
        if ( (a.quadrant == 0) && a.negative )
        {
            base = 4;
        }
    }
    else if (!a.negative)
    {
        // q + f in [2, 4): s - 4, negative, magnitude 4 - q - f
        if (a.quadrant >= 2)
        {
            base     = 4 - a.quadrant;
            negative = true;
            add      = false;
        }
    }
    else if (a.quadrant == 0)
    {
        negative = true;
        add      = true;
    }
    else if (a.quadrant == 3)
    {
        // 3 - |f| in (2.5, 3]: s - 4 = -(1 + |f|)
        base     = 1;
        negative = true;
        add      = true;
    }

    whole.limb[14] = (unsigned long)base;
    s = add ? d_internal_math_exp_fixed_add_dbl(whole, a.f)
            : d_internal_math_exp_fixed_sub_dbl(whole, a.f);

    {
        const double w = d_internal_math_circ_round_dbl(
            d_internal_math_exp_fixed_mul_dbl(
                s, d_internal_math_half_pi_fixed_dbl()));

        return negative ? -w : w;
    }
}

#if !D_MATH_DBL_EVAL_WIDE
// dj_internal_math_wrap_result_dbl
//   struct: a wrapping's result, where the pair path decided it.
struct dj_internal_math_wrap_result_dbl
{
    bool   decided;
    double value;
};

// d_internal_math_wrap_pair_dbl
//   _x's angle from its reduction as a pair, by the path the knobs name: c
// pi/2 + r within 2^-100 of it, relatively, whichever path gave r, rounded
// where both ends of that interval round alike.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_wrap_result_dbl
d_internal_math_wrap_pair_dbl(
    double _x,
    bool   _upper
)
{
    const struct dj_internal_math_angle_dbl a =
        d_internal_math_reduce_path_dbl(_x, D_CFG_MATH_REDUCE_PATH);
    struct dj_internal_math_wrap_result_dbl result = { false, 0.0 };
    struct dj_math_dd w = a.r;
    int c = a.quadrant;

    if (_upper)
    {
        c = ( (a.quadrant == 0) && (a.r.high < 0.0) ) ? 4 : a.quadrant;
    }
    else if (a.quadrant == 2)
    {
        c = (a.r.high < 0.0) ? 2 : -2;
    }
    else if (a.quadrant == 3)
    {
        c = -1;
    }

    if (c != 0)
    {
        w = d_math_dd_add(
                d_internal_math_circ_dd_dbl(
                    d_internal_math_half_pi_multiple_dbl(c, false),
                    d_internal_math_half_pi_multiple_dbl(c, true)),
                w);
    }

    {
        // 2^-100 of the result's high part, an exact product
        const double err  = ((w.high < 0.0) ? -w.high : w.high) *
                            (1.0 / 1267650600228229401496703205376.0);
        const double low  = w.high + (w.low - err);
        const double high = w.high + (w.low + err);

        if (low == high)
        {
            result.decided = true;
            result.value   = low;
        }
    }

    return result;
}
#endif  // !D_MATH_DBL_EVAL_WIDE

// d_internal_math_wrap_dbl
//   _x's angle, in [-pi, pi] or [0, 2 pi), _x finite and outside its turn:
// by the pair first, but where the knobs name the fixed path, which then
// gives every angle itself.
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_wrap_dbl(
    double _x,
    bool   _upper
)
{
#if ( (!D_MATH_DBL_EVAL_WIDE) &&                                              \
      (D_CFG_MATH_REDUCE_PATH != D_CFG_MATH_REDUCE_PATH_FIXED) )
    const struct dj_internal_math_wrap_result_dbl one =
        d_internal_math_wrap_pair_dbl(_x, _upper);

    if (one.decided)
    {
        return one.value;
    }
#endif  // !D_MATH_DBL_EVAL_WIDE && the path is not the fixed one

    return d_internal_math_wrap_fixed_dbl(_x, _upper);
}

D_CONSTEXPR_CPP14_INLINE double
d_math_wrap_pi_dbl(
    double _x
)
{
    const double ax = (_x < 0.0) ? -_x : _x;

    if (!(ax <= DBL_MAX))
    {
        return _x - _x;
    }

    // pi's double, which is below pi
    if (ax <= @PI@)
    {
        return _x;
    }

    return d_internal_math_wrap_dbl(_x, false);
}

D_CONSTEXPR_CPP14_INLINE double
d_math_wrap_two_pi_dbl(
    double _x
)
{
    if (!( (_x <= DBL_MAX) && (_x >= -DBL_MAX) ))
    {
        return _x - _x;
    }

    // 2 pi's double, which is below 2 pi; a zero of either sign
    if ( ( (_x >= 0.0) && (_x <= @TWO_PI@) ) ||
         (_x == 0.0) )
    {
        return _x;
    }

    // above -2^-60, 2 pi + x rounds as 2 pi does, which lies 0.276 of an
    // ulp above its double: that double
    if ( (_x < 0.0) &&
         (_x > -(1.0 / 1152921504606846976.0)) )
    {
        return @TWO_PI@;
    }

    return d_internal_math_wrap_dbl(_x, true);
}


// 2.2    Into a turn, in degrees
//------------------------------------------------------------------------------
// wrap_180 is x's angle in (-180, 180]: remainder.h's exact remainder by 360,
// in [-180, 180], with -180 taken as 180, so that every angle has one value;
// exact, and a zero's sign kept. wrap_360 is the double nearest the angle in
// [0, 360): the exact remainder by 360 with x's sign (fmod), 360 more where
// it is negative, rounded once there; a result that rounds to 360 is the
// same angle as 0, and is +0. NaN and the infinities give NaN (S514). Each
// a constant expression from C++14.

D_CONSTEXPR_CPP14_INLINE double
d_math_wrap_180_dbl(
    double _x
)
{
    const double r = d_math_remainder_c_dbl(_x, 360.0);

    return (r == -180.0) ? 180.0 : r;
}

D_CONSTEXPR_CPP14_INLINE double
d_math_wrap_360_dbl(
    double _x
)
{
    const double r = d_math_fmod_c_dbl(_x, 360.0);

    if (r < 0.0)
    {
        const double w = r + 360.0;

        return (w == 360.0) ? 0.0 : w;
    }

    return r;
}
"""

CIRCULAR_SINCOS = r"""

//==============================================================================
// 3.  THE SINE AND COSINE
//==============================================================================
// sin_c and cos_c are the double nearest sin x and cos x at every finite x,
// pure arithmetic in doubles and integers and constant expressions from
// C++14, as exp_c and log_c are (ruling 12, chunk 71). Below 2^-26 sin x
// rounds to x, and below 2^-27 cos x to 1; up to pi/4's double r is x; past
// it, x = (4 j + q) pi/2 + r, r a pair, by the path the knobs name: by
// default Cody and Waite's way in three parts below 2^20 where |r| >=
// 2^-10, else by the reduction above. The first phase evaluates sin r or cos
// r as a pair from a table of sin and cos at i/256, within 2^-67.28 of it,
// relatively, whichever path gave r, and rounds where that interval rounds
// one way; up to pi/4's double by the small pair at |x|, which leaves out
// r's sign and low part, and gives sin's result x's sign, the same bits
// (S613); the last phase, where it does not, sums the series in fixed point
// from the reduction's fixed fraction, within 2^-158 of the value, and
// rounds once. Where D_CFG_MATH_SINCOS_FIRST_PHASE is 0 (cfg_circular.h,
// S563), and where double is evaluated wider than double, a 32-bit x87, the
// last phase alone gives the same bits.


// 3.1    The table
//------------------------------------------------------------------------------
// sin(i/256) and cos(i/256) for i from 0 to 201, each as a pair: the high
// part the double nearest, the low part the double nearest the rest, so
// within 2^-106 of the value, relatively. The generator sums their series in
// integers and keeps a value only where both ends of its interval round
// alike. Four values an index: sin's pair, then cos's.

@SINCOS_TABLE@

#ifdef __cplusplus
// dj_internal_math_sincos_table
//   struct: the table as a template's static member, so that every
// translation unit shares one copy and a constant evaluation can read it.
template <int Unused>
struct dj_internal_math_sincos_table
{
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    static constexpr double value[808] = D_INTERNAL_MATH_SINCOS_TABLE_DBL;
#else
    static const double value[808];
#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER
};

#if !D_ENV_LANG_IS_CPP11_OR_HIGHER
template <int Unused>
const double dj_internal_math_sincos_table<Unused>::value[808] =
    D_INTERNAL_MATH_SINCOS_TABLE_DBL;
#elif !D_ENV_LANG_IS_CPP17_OR_HIGHER
template <int Unused>
constexpr double dj_internal_math_sincos_table<Unused>::value[808];
#endif
#endif  // __cplusplus

// d_internal_math_sincos_t_dbl
//   the table's _index-th value. In C a function's own table, so that a
// translation unit that never reaches it holds none.
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_sincos_t_dbl(
    int _index
)
{
#ifdef __cplusplus
    return dj_internal_math_sincos_table<0>::value[_index];
#else
    static const double table[808] = D_INTERNAL_MATH_SINCOS_TABLE_DBL;

    return table[_index];
#endif  // __cplusplus
}


// 3.2    The first phase, in pairs of doubles
//------------------------------------------------------------------------------
// With a = |r| = ah + al, i = floor(256 ah + 1/2) and d = a - i/256 = dh + dl,
// dh exact by Sterbenz's lemma (or a itself where i is 0), |d| <= 2^-9:
//   sin a = S + C d + S (cos d - 1) + C (sin d - d),
//   cos a = C - S d + C (cos d - 1) - S (sin d - d),
// S and C the table's pairs: C dh (S dh for cos) an exact product, its sum
// with S (C) by two_sum, the rest in doubles: sin d - d from dh by its series
// to d^7, cos d - 1 to d^6 less dh dl. The bound, 2^-67.28 at worst, at i = 1,
// is proofs/sincos_phase1.py's, over every index and, at 0, every binade
// from 2^-61, with the reductions' error; it holds whether or not the
// compiler fuses a product and a sum, which only removes a rounding.

// dj_internal_math_sincos_result
//   struct: a phase's answer: decided, and the correctly rounded value, or
// not decided.
struct dj_internal_math_sincos_result
{
    bool   decided;
    double value;
};

#if !D_MATH_DBL_EVAL_WIDE
// d_internal_math_sincos_pair_dbl
//   sin(_r) or, _cos true, cos(_r) as a pair, _r = high + low, |high| <=
// 201.5/256, |low| <= 2^-53 |high|: within 2^-67.28 of it, relatively; the
// pair's sign _sign's, +1 or -1, times sin's. Without a branch on _cos or on
// r's sign, which a random argument would mispredict: the table's pairs are
// read at an index _cos moves, and i = 0, whose pairs are 0 and 1, takes the
// same text, its products and sums by 0 and 1 exact.
D_CONSTEXPR_CPP14_INLINE struct dj_math_dd
d_internal_math_sincos_pair_dbl(
    struct dj_math_dd _r,
    bool              _cos,
    double            _sign
)
{
    const double s   = (_r.high < 0.0) ? -1.0 : 1.0;
    const double ah  = s * _r.high;
    const double dl  = s * _r.low;
    // 256 ah rounded to an integer by adding and taking away 1.5 2^52, so
    // that dh need not wait for the index's conversion; |d| <= 2^-9 still
    const double id  = ((ah * 256.0) + 6755399441055744.0) -
                       6755399441055744.0;
    const int    i   = (int)id;
    const int    o   = _cos ? 2 : 0;
    const double dh  = ah - (id * (1.0 / 256.0));
    const double d2  = dh * dh;
    const double sdm = (dh * d2) * (@S3@ + (d2 * (@S5@ + (d2 * @S7@))));
    const double cdm = (d2 * (-0.5 + (d2 * (@K4@ + (d2 * @K6@))))) -
                       (dh * dl);
    // sin: X = S, Y = C; cos: X = C, Y = -S
    const double ys  = _cos ? -1.0 : 1.0;
    const double xh  = d_internal_math_sincos_t_dbl((4 * i) + o);
    const double xl  = d_internal_math_sincos_t_dbl((4 * i) + o + 1);
    const double yh  = ys * d_internal_math_sincos_t_dbl((4 * i) + 2 - o);
    const double yl  = ys * d_internal_math_sincos_t_dbl((4 * i) + 3 - o);
    const struct dj_math_dd t = d_math_dd_two_product(yh, dh);
    const struct dj_math_dd u = d_math_dd_two_sum(xh, t.high);
    const struct dj_math_dd v = d_math_dd_fast_two_sum(
        u.high, ( (u.low + t.low) + ((yl * dh) + (yh * dl)) ) +
                ( xl + ((xh * cdm) + (yh * sdm)) ));
    // sin is odd, cos even
    const double sign = _cos ? _sign : (_sign * s);

    return d_internal_math_circ_dd_dbl(sign * v.high, sign * v.low);
}

// d_internal_math_sincos_small_pair_dbl
//   sin(_a) or, _cos true, cos(_a) as a pair, 0 <= _a <= pi/4's double, r
// = _a exact, its low part 0 (S613): the pair's text with r's sign +1 and
// its products by r's low part left out, which add exact zeros; so the pair
// d_internal_math_sincos_pair_dbl gives at (_a, 0), but for a zero low
// part's sign, and its bound. Called with _cos a constant, so that the
// index's offset and the signs fold away.
D_CONSTEXPR_CPP14_INLINE struct dj_math_dd
d_internal_math_sincos_small_pair_dbl(
    double _a,
    bool   _cos
)
{
    const double id  = ((_a * 256.0) + 6755399441055744.0) -
                       6755399441055744.0;
    const int    i   = (int)id;
    const int    o   = _cos ? 2 : 0;
    const double dh  = _a - (id * (1.0 / 256.0));
    const double d2  = dh * dh;
    const double sdm = (dh * d2) * (@S3@ + (d2 * (@S5@ + (d2 * @S7@))));
    const double cdm = d2 * (-0.5 + (d2 * (@K4@ + (d2 * @K6@))));
    // sin: X = S, Y = C; cos: X = C, Y = -S
    const double ys  = _cos ? -1.0 : 1.0;
    const double xh  = d_internal_math_sincos_t_dbl((4 * i) + o);
    const double xl  = d_internal_math_sincos_t_dbl((4 * i) + o + 1);
    const double yh  = ys * d_internal_math_sincos_t_dbl((4 * i) + 2 - o);
    const double yl  = ys * d_internal_math_sincos_t_dbl((4 * i) + 3 - o);
    const struct dj_math_dd t = d_math_dd_two_product(yh, dh);
    const struct dj_math_dd u = d_math_dd_two_sum(xh, t.high);

    return d_math_dd_fast_two_sum(
        u.high, ( (u.low + t.low) + (yl * dh) ) +
                ( xl + ((xh * cdm) + (yh * sdm)) ));
}

// d_internal_math_sincos_decide_dbl
//   the pair _v rounded where its bound, 2^-67 of its high part either side,
// rounds one way; not decided where it does not.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_sincos_result
d_internal_math_sincos_decide_dbl(
    struct dj_math_dd _v
)
{
    struct dj_internal_math_sincos_result result = { false, 0.0 };
    // 2^-67 of the pair's high part, an exact product
    const double err  = ((_v.high < 0.0) ? -_v.high : _v.high) *
                        (1.0 / 147573952589676412928.0);
    const double low  = _v.high + (_v.low - err);
    const double high = _v.high + (_v.low + err);

    if (low == high)
    {
        result.decided = true;
        result.value   = low;
    }

    return result;
}

// d_internal_math_reduce_near_dbl
//   _x reduced by pi/2 in three parts, |_x| in (pi/4's double, 2^20): k the
// integer nearest x 2/pi, or one off where x 2/pi lies within an ulp of a
// half, rounded or fused; x - k P1 exact by Sterbenz's lemma, k P1 and k P2
// exact, P1 and P2 of 33 bits, their difference kept by two_sum, k P3 below
// it: r within 2^-98 of x - k pi/2, |r| <= 201.5/256. Where |r| < 2^-10 the
// quadrant is -1: the caller takes the pairs' path, whose bound holds there.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_angle_dbl
d_internal_math_reduce_near_dbl(
    double _x
)
{
    const double shift = 6755399441055744.0;
    const double k  = ((_x * @INV@) + shift) - shift;
    // k + 2^22 is a positive integer, so its remainder by 4 is k's quadrant
    const double r1 = _x - (k * @P1@);
    const struct dj_math_dd r2 = d_math_dd_two_sum(r1, -(k * @P2@));
    struct dj_internal_math_angle_dbl result = { { 0.0, 0.0 }, -1 };

    result.r = d_math_dd_fast_two_sum(r2.high, r2.low - (k * @P3@));

    if ( (result.r.high >= (1.0 / 1024.0)) ||
         (result.r.high <= -(1.0 / 1024.0)) )
    {
        result.quadrant = (int)((long)(k + 4194304.0) % 4);
    }

    return result;
}

// d_internal_math_sincos_angle_dbl
//   _x reduced by pi/2 as the first phase takes it: r = _x itself up to
// pi/4; by the path the knobs name past it, which by default is the near
// path below 2^20 where |r| >= 2^-10, the pairs' path below 2^31 and the far
// path past it (cfg_circular.h).
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_angle_dbl
d_internal_math_sincos_angle_dbl(
    double _x
)
{
    const double ax = (_x < 0.0) ? -_x : _x;
    struct dj_internal_math_angle_dbl a = { { 0.0, 0.0 }, 0 };

    if (ax <= @PIO4@)
    {
        a.r = d_internal_math_circ_dd_dbl(_x, 0.0);

        return a;
    }

#if (D_CFG_MATH_REDUCE_PATH == D_CFG_MATH_REDUCE_PATH_AUTOMATIC)
    if (ax < (double)D_CFG_MATH_REDUCE_NEAR_LIMIT)
    {
        a = d_internal_math_reduce_near_dbl(_x);

        if (a.quadrant >= 0)
        {
            return a;
        }
    }
#endif  // D_CFG_MATH_REDUCE_PATH is the automatic path

    return d_internal_math_reduce_path_dbl(_x, D_CFG_MATH_REDUCE_PATH);
}

// d_internal_math_sincos_first_dbl
//   the first phase from _a: sin x or, _cos true, cos x, decided where the
// pair and its bound round alike; |x| >= 2^-26 for sin, 2^-27 for cos.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_sincos_result
d_internal_math_sincos_first_dbl(
    struct dj_internal_math_angle_dbl _a,
    bool                          _cos
)
{
    // which of sin r, cos r, -sin r and -cos r is wanted: cos x = sin(x +
    // pi/2)
    const int which = (_a.quadrant + (_cos ? 1 : 0)) % 4;

    return d_internal_math_sincos_decide_dbl(
               d_internal_math_sincos_pair_dbl(_a.r, (which % 2) == 1,
                                           (which >= 2) ? -1.0 : 1.0));
}
#endif  // !D_MATH_DBL_EVAL_WIDE


// 3.3    The last phase, in fixed point
//------------------------------------------------------------------------------
// t = f pi/2 from the reduction's fixed fraction f, or |x| itself up to pi/4,
// in units of 2^-224, within 3.1 units; sin t and cos t by their series,
// each term from the last by a product by t^2 and a division, truncated,
// the positive and negative terms summed apart: within 32 units in all
// (proofs/sincos_last.py). The least |r| at any x is 2^-60.89, so the
// value is within 2^-158 of sin x or cos x, relatively. No double's sine or
// cosine lies so near a rounding midpoint: the published searches, which
// cover every double, find no run past 88 like bits after the round bit,
// so every value lies 2^-143 or more of itself from a midpoint, 15 bits past
// that error (S561).

// d_internal_math_sincos_series_dbl
//   sin(_t) or, _cos true, cos(_t), in units of 2^-224, _t <= pi/4 2^224.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_exp_fixed_dbl
d_internal_math_sincos_series_dbl(
    struct dj_internal_math_exp_fixed_dbl _t,
    bool                              _cos
)
{
    const struct dj_internal_math_exp_fixed_dbl t2 =
        d_internal_math_exp_fixed_mul_dbl(_t, _t);
    struct dj_internal_math_exp_fixed_dbl term  = _t;
    struct dj_internal_math_exp_fixed_dbl plus  = { { 0 } };
    struct dj_internal_math_exp_fixed_dbl minus = { { 0 } };
    unsigned long k = 1ul;
    bool odd = false;

    if (_cos)
    {
        struct dj_internal_math_exp_fixed_dbl one = { { 0 } };

        one.limb[14] = 1ul;
        term         = one;
        k            = 0ul;
    }

    plus = term;

    while (d_internal_math_exp_fixed_bits_dbl(term) != 0)
    {
        term = d_internal_math_exp_fixed_div_dbl(
                   d_internal_math_exp_fixed_mul_dbl(term, t2),
                   (k + 1ul) * (k + 2ul));
        k   += 2ul;
        odd  = !odd;

        if (odd)
        {
            minus = d_internal_math_exp_fixed_add_dbl(minus, term);
        }
        else
        {
            plus = d_internal_math_exp_fixed_add_dbl(plus, term);
        }
    }

    return d_internal_math_exp_fixed_sub_dbl(plus, minus);
}

// d_internal_math_sincos_last_dbl
//   the last phase: sin(_x) or, _cos true, cos(_x), _x finite and |_x| >=
// 2^-27, rounded once.
D_MATH_FN_COLD double
d_internal_math_sincos_last_dbl(
    double _x,
    bool   _cos
)
{
    const double ax = (_x < 0.0) ? -_x : _x;
    struct dj_internal_math_exp_fixed_dbl t = { { 0 } };
    bool negative = (_x < 0.0);
    int  quadrant = 0;
    int  which    = 0;

    if (ax <= @PIO4@)
    {
        // |x| is a multiple of 2^-79 here, so its fixed form is exact
        t = d_internal_math_exp_fixed_of_dbl(ax);
    }
    else
    {
        const struct dj_internal_math_fixed_angle_dbl a =
            d_internal_math_reduce_fixed_dbl(_x);

        t        = d_internal_math_exp_fixed_mul_dbl(
                       a.f, d_internal_math_half_pi_fixed_dbl());
        negative = a.negative;
        quadrant = a.quadrant;
    }

    which = _cos ? ((quadrant + 1) % 4) : quadrant;

    {
        const double v = d_internal_math_circ_round_dbl(
            d_internal_math_sincos_series_dbl(t, (which % 2) == 1));
        // sin r has r's sign; cos r none; the last two quadrants negate
        const bool minus = ((which % 2) == 0) ? (negative != (which == 2))
                                              : (which == 3);

        return minus ? -v
                     : v;
    }
}


// 3.4    sin_c, cos_c and sincos_c
//------------------------------------------------------------------------------
// NaN and the infinities give NaN; a zero is its own sine, of its sign, and
// its cosine is 1.

// d_internal_math_sincos_dbl
//   sin(_x) or, _cos true, cos(_x), _x finite.
D_CONSTEXPR_CPP14_INLINE double
d_internal_math_sincos_dbl(
    double _x,
    bool   _cos
)
{
    const double ax = (_x < 0.0) ? -_x : _x;

    // below 2^-26, x - x^3/6 lies within half an ulp of x, on x's side of
    // the midpoint; below 2^-27, 1 - x^2/2 within half an ulp of 1, below
    // it
    if (ax < (_cos ? (1.0 / 134217728.0) : (1.0 / 67108864.0)))
    {
        return _cos ? 1.0
                    : _x;
    }

#if ( (!D_MATH_DBL_EVAL_WIDE) && D_CFG_MATH_SINCOS_FIRST_PHASE )
    // up to pi/4's double r is |x| itself and its quadrant 0: the small pair,
    // and sin's result given x's sign, as the pair at x would give it (S613)
    if (ax <= @PIO4@)
    {
        const struct dj_internal_math_sincos_result one =
            d_internal_math_sincos_decide_dbl(
                d_internal_math_sincos_small_pair_dbl(ax, _cos));

        if (one.decided)
        {
            return ( _cos || !(_x < 0.0) ) ? one.value
                                           : -one.value;
        }

        return d_internal_math_sincos_last_dbl(_x, _cos);
    }

    {
        const struct dj_internal_math_sincos_result one =
            d_internal_math_sincos_first_dbl(d_internal_math_sincos_angle_dbl(_x),
                                         _cos);

        if (one.decided)
        {
            return one.value;
        }
    }
#endif  // !D_MATH_DBL_EVAL_WIDE && D_CFG_MATH_SINCOS_FIRST_PHASE

    return d_internal_math_sincos_last_dbl(_x, _cos);
}

D_CONSTEXPR_CPP14_INLINE double
d_math_sin_c_dbl(
    double _x
)
{
    // NaN and the infinities
    if (!( (_x <= DBL_MAX) &&
           (_x >= -DBL_MAX) ))
    {
        return d_internal_math_nan_dbl();
    }

    return d_internal_math_sincos_dbl(_x, false);
}

D_CONSTEXPR_CPP14_INLINE double
d_math_cos_c_dbl(
    double _x
)
{
    // NaN and the infinities
    if (!( (_x <= DBL_MAX) &&
           (_x >= -DBL_MAX) ))
    {
        return d_internal_math_nan_dbl();
    }

    return d_internal_math_sincos_dbl(_x, true);
}

// d_math_sincos_c_dbl
//   sin(_x) into *_sin and cos(_x) into *_cos, each the bits sin_c and cos_c
// give; the argument reduced once for the first phase of both.
D_CONSTEXPR_CPP14_INLINE void
d_math_sincos_c_dbl(
    double  _x,
    double* _sin,
    double* _cos
)
{
    const double ax = (_x < 0.0) ? -_x : _x;

    // NaN and the infinities
    if (!(ax <= DBL_MAX))
    {
        *_sin = d_internal_math_nan_dbl();
        *_cos = d_internal_math_nan_dbl();

        return;
    }

#if ( (!D_MATH_DBL_EVAL_WIDE) && D_CFG_MATH_SINCOS_FIRST_PHASE )
    if (ax > @PIO4@)
    {
        const struct dj_internal_math_angle_dbl a =
            d_internal_math_sincos_angle_dbl(_x);
        const struct dj_internal_math_sincos_result s =
            d_internal_math_sincos_first_dbl(a, false);
        const struct dj_internal_math_sincos_result c =
            d_internal_math_sincos_first_dbl(a, true);

        *_sin = s.decided ? s.value
                          : d_internal_math_sincos_last_dbl(_x, false);
        *_cos = c.decided ? c.value
                          : d_internal_math_sincos_last_dbl(_x, true);

        return;
    }

    // up to pi/4's double, both from the small pairs (S613); the tiny ones
    // below take the singles
    if (!(ax < (1.0 / 67108864.0)))
    {
        const struct dj_internal_math_sincos_result s =
            d_internal_math_sincos_decide_dbl(
                d_internal_math_sincos_small_pair_dbl(ax, false));
        const struct dj_internal_math_sincos_result c =
            d_internal_math_sincos_decide_dbl(
                d_internal_math_sincos_small_pair_dbl(ax, true));

        *_sin = s.decided ? ( (_x < 0.0) ? -s.value
                                         : s.value )
                          : d_internal_math_sincos_last_dbl(_x, false);
        *_cos = c.decided ? c.value
                          : d_internal_math_sincos_last_dbl(_x, true);

        return;
    }
#endif  // !D_MATH_DBL_EVAL_WIDE && D_CFG_MATH_SINCOS_FIRST_PHASE

    *_sin = d_internal_math_sincos_dbl(_x, false);
    *_cos = d_internal_math_sincos_dbl(_x, true);

    return;
}


// 3.5    sin and cos
//------------------------------------------------------------------------------
// The double sine's and cosine's library bodies are sin_c and cos_c, as
// ruling 12 has it once a function is within about twice the C library's
// time (chunk 71); where D_CFG_MATH_LIBRARY is 1, or double is evaluated
// wider than double, the C library's, as exp's.

D_INLINE double
d_math_sin_dbl(
    double _x
)
{
#if !D_MATH_DBL_EVAL_WIDE
    return d_math_sin_c_dbl(_x);
#elif defined(__cplusplus)
    return std::sin(_x);
#else
    return sin(_x);
#endif  // !D_MATH_DBL_EVAL_WIDE
}

D_INLINE double
d_math_cos_dbl(
    double _x
)
{
#if !D_MATH_DBL_EVAL_WIDE
    return d_math_cos_c_dbl(_x);
#elif defined(__cplusplus)
    return std::cos(_x);
#else
    return cos(_x);
#endif  // !D_MATH_DBL_EVAL_WIDE
}
"""

CIRCULAR_TAN = r"""

//==============================================================================
// 4.  THE TANGENT
//==============================================================================
// tan_c is the double nearest tan x at every finite x, on the sine's
// reduction and table (S529, S581): tan x = sin r / cos r where x's quadrant
// is even and -cos r / sin r where it is odd. Below 2^-27 tan x rounds to x
// (S585). The first phase takes sin r and cos r as the sine's first phase
// gives them, each within 2^-67.28 of itself, and their quotient as a pair,
// with its rest: within 2^-66.8 of tan x, relatively (proofs/tan_phase1.py),
// and rounds where 2^-66 either side rounds one way (S582). The last phase,
// where it does not, sums sin r's and cos r's series in fixed point as the
// sine's last phase does, each within 32 units of 2^-224, and divides them in
// big_float.h's big float: within 2^-158.19 of tan x, relatively
// (proofs/tan_last.py), and rounds once (S583). The published searches cover
// every double; their tables give no run past 78 like bits after the round
// bit, Lefevre and Muller's tangent of 0x1.dffffffffff1fp-22
// (proofs/tan_hardest.py), so each of their values lies 2^-133 or more of
// itself from a midpoint, 25 bits past that error. Below 2^4, outside
// [2^-25, arctan 2], the rest is known but not in those tables, and the
// margin rests on it: a run past 103 would break it. Where
// D_CFG_MATH_SINCOS_FIRST_PHASE is 0, and where double is evaluated wider
// than double, a 32-bit x87, the last phase alone gives the same bits.


#if !D_MATH_DBL_EVAL_WIDE
// 4.1    The first phase, in pairs of doubles
//------------------------------------------------------------------------------
// sin r and cos r, the sine's pairs from one reduction (section 3.2); the
// quotient q = n / d of the two, n the one on top: q's high part their high
// parts' quotient, its low part the rest n - q d over d's high part, the rest
// from an exact product, so that the quotient keeps the pairs' precision to
// 2^-100. Its bound is the two pairs' and the quotient's, whether or not the
// compiler fuses a product and a sum, which only removes a rounding. Up to
// pi/4's double the pairs are the small pairs at |x|, and the result takes
// x's sign, the bits the same (S613).

// d_internal_math_tan_quotient_dbl
//   _n / _d, the sine's pairs, as a pair, rounded where its bound, 2^-66 of
// its high part either side, rounds one way; not decided where it does not.
// The small path's; the first phase below keeps the same expressions in its
// own text, where the compiler schedules them a few instructions better.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_sincos_result
d_internal_math_tan_quotient_dbl(
    struct dj_math_dd _n,
    struct dj_math_dd _d
)
{
    struct dj_internal_math_sincos_result result = { false, 0.0 };
    const double qh = _n.high / _d.high;
    // n.high less qh d.high is exact (Sterbenz's lemma); the rest of the
    // product and the pairs' low parts are far below it
    const struct dj_math_dd p = d_math_dd_two_product(qh, _d.high);
    const double rest = (((_n.high - p.high) - p.low) + _n.low) -
                        (qh * _d.low);
    const struct dj_math_dd q = d_math_dd_fast_two_sum(qh, rest / _d.high);
    // 2^-66 of the quotient's high part, an exact product
    const double err  = ((q.high < 0.0) ? -q.high : q.high) *
                        (1.0 / 73786976294838206464.0);
    const double low  = q.high + (q.low - err);
    const double high = q.high + (q.low + err);

    if (low == high)
    {
        result.decided = true;
        result.value   = low;
    }

    return result;
}

// d_internal_math_tan_first_dbl
//   the first phase from _a: tan x, decided where the quotient and its bound
// round alike; |x| >= 2^-27.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_sincos_result
d_internal_math_tan_first_dbl(
    struct dj_internal_math_angle_dbl _a
)
{
    struct dj_internal_math_sincos_result result = { false, 0.0 };
    // sin r with r's sign, and cos r, positive
    const struct dj_math_dd s = d_internal_math_sincos_pair_dbl(_a.r, false,
                                                                1.0);
    const struct dj_math_dd c = d_internal_math_sincos_pair_dbl(_a.r, true,
                                                                1.0);
    // tan x = sin r / cos r in the even quadrants, -cos r / sin r in the odd
    const bool odd = ((_a.quadrant % 2) == 1);
    const struct dj_math_dd n = odd ? c
                                    : s;
    const struct dj_math_dd d = odd ? s
                                    : c;
    const double qh = n.high / d.high;
    // n.high less qh d.high is exact (Sterbenz's lemma); the rest of the
    // product and the pairs' low parts are far below it
    const struct dj_math_dd p = d_math_dd_two_product(qh, d.high);
    const double rest = (((n.high - p.high) - p.low) + n.low) -
                        (qh * d.low);
    const struct dj_math_dd q = d_math_dd_fast_two_sum(qh, rest / d.high);
    const double sign = odd ? -1.0
                            : 1.0;

    {
        // 2^-66 of the quotient's high part, an exact product
        const double err  = ((q.high < 0.0) ? -q.high : q.high) *
                            (1.0 / 73786976294838206464.0);
        const double low  = q.high + (q.low - err);
        const double high = q.high + (q.low + err);

        if (low == high)
        {
            result.decided = true;
            result.value   = sign * low;
        }
    }

    return result;
}
#endif  // !D_MATH_DBL_EVAL_WIDE


// 4.2    The last phase, in fixed point
//------------------------------------------------------------------------------
// t = f pi/2 from the reduction's fixed fraction f, or |x| itself up to pi/4,
// within 3.1 units of 2^-224 (section 3.3); sin t and cos t by the sine's
// last phase's series, within 32 units each; their quotient in the big
// float, below the exact one by less than 2^-255 of it, and rounded once:
// within 2^-158.19 of tan x, nearly all of it sin t's error over sin t at
// the least |r| of any double, 2^-60.888. Its sign is r's in the even
// quadrants, the other in the odd.

// d_internal_math_tan_last_dbl
//   the last phase: tan(_x), _x finite and |_x| >= 2^-27, rounded once.
D_MATH_FN_COLD double
d_internal_math_tan_last_dbl(
    double _x
)
{
    const double ax = (_x < 0.0) ? -_x : _x;
    struct dj_internal_math_exp_fixed_dbl t = { { 0 } };
    bool negative = (_x < 0.0);
    int  quadrant = 0;

    if (ax <= @PIO4@)
    {
        // |x| is a multiple of 2^-79 here, so its fixed form is exact
        t = d_internal_math_exp_fixed_of_dbl(ax);
    }
    else
    {
        const struct dj_internal_math_fixed_angle_dbl a =
            d_internal_math_reduce_fixed_dbl(_x);

        t        = d_internal_math_exp_fixed_mul_dbl(
                       a.f, d_internal_math_half_pi_fixed_dbl());
        negative = a.negative;
        quadrant = a.quadrant;
    }

    {
        const struct dj_internal_math_exp_fixed_dbl s =
            d_internal_math_sincos_series_dbl(t, false);
        const struct dj_internal_math_exp_fixed_dbl c =
            d_internal_math_sincos_series_dbl(t, true);
        const bool odd = ((quadrant % 2) == 1);
        // tan r = sin t / cos t with r's sign; -cot r = -(cos t / sin t),
        // the other
        const struct dj_internal_math_big_dbl q =
            d_internal_math_big_div_dbl(
                d_internal_math_big_of_fixed_dbl(odd ? c
                                                     : s, false, 0),
                d_internal_math_big_of_fixed_dbl(odd ? s
                                                     : c, false, 0));
        const bool minus = (odd != negative);

        return d_internal_math_big_round_dbl(
                   minus ? d_internal_math_big_neg_dbl(q)
                         : q);
    }
}


// 4.3    tan_c and tan
//------------------------------------------------------------------------------
// NaN and the infinities give NaN; a zero is its own tangent, of its sign.
// The double tangent's library body is tan_c, as the sine's is (ruling 12,
// chunk 71); where D_CFG_MATH_LIBRARY is 1, or double is evaluated wider than
// double, the C library's.

D_CONSTEXPR_CPP14_INLINE double
d_math_tan_c_dbl(
    double _x
)
{
    const double ax = (_x < 0.0) ? -_x : _x;

    // NaN and the infinities
    if (!(ax <= DBL_MAX))
    {
        return d_internal_math_nan_dbl();
    }

    // below 2^-27, x + x^3/3 lies within half an ulp of x, on x's side of
    // the midpoint; a zero keeps its sign
    if (ax < (1.0 / 134217728.0))
    {
        return _x;
    }

#if ( (!D_MATH_DBL_EVAL_WIDE) && D_CFG_MATH_SINCOS_FIRST_PHASE )
    if (ax > @PIO4@)
    {
        const struct dj_internal_math_sincos_result one =
            d_internal_math_tan_first_dbl(d_internal_math_sincos_angle_dbl(_x));

        if (one.decided)
        {
            return one.value;
        }
    }
    else
    {
        // up to pi/4's double, sin |x| over cos |x| from the small pairs,
        // given x's sign (S613)
        const struct dj_internal_math_sincos_result one =
            d_internal_math_tan_quotient_dbl(
                d_internal_math_sincos_small_pair_dbl(ax, false),
                d_internal_math_sincos_small_pair_dbl(ax, true));

        if (one.decided)
        {
            return (_x < 0.0) ? -one.value
                              : one.value;
        }
    }
#endif  // !D_MATH_DBL_EVAL_WIDE && D_CFG_MATH_SINCOS_FIRST_PHASE

    return d_internal_math_tan_last_dbl(_x);
}

D_INLINE double
d_math_tan_dbl(
    double _x
)
{
#if !D_MATH_DBL_EVAL_WIDE
    return d_math_tan_c_dbl(_x);
#elif defined(__cplusplus)
    return std::tan(_x);
#else
    return tan(_x);
#endif  // !D_MATH_DBL_EVAL_WIDE
}
"""

CIRCULAR_TAIL = r"""

#endif  // DJINTERP_C_MATH_REAL_TRIGONOMETRIC_CIRCULAR_H
"""


# -----------------------------------------------------------------------------
# reduction_options.h: the reduction's options in a file of their own
# -----------------------------------------------------------------------------
# The guides' rule of 2026.12.20: a header's options go in their own file,
# <stem>_options.h, where another header or a unit reads them.
# dj_math_reduction_options_dbl, which d_math_reduce_half_pi_with_dbl takes
# and t_circular.c fills, is reduction.h's: reduction.h includes the file,
# the other parts drop the include (split.py), and every includer sees the
# struct as it did.
REDUCTION_OPTIONS_HEAD = r"""
/*
TABLE OF CONTENTS
=================
1.  THE OPTIONS
    -----------
    1.  dj_math_reduction_options_dbl
*/

#ifndef DJINTERP_C_MATH_REAL_TRIGONOMETRIC_REDUCTION_OPTIONS_H
#define DJINTERP_C_MATH_REAL_TRIGONOMETRIC_REDUCTION_OPTIONS_H 1

// djinterp
#include "../config/c/cfg_circular.h"  // D_CFG_MATH_REDUCE_PATH_*,
                                       // D_CFG_MATH_REDUCE_PRECISION_*


//==============================================================================
// 1.  THE OPTIONS
//==============================================================================

// 1.1
// dj_math_reduction_options_dbl
//   struct: how d_math_reduce_half_pi_with_dbl reduces (S564): the path, one
// of cfg_circular.h's D_CFG_MATH_REDUCE_PATH_ values, and the precision, one
// of its D_CFG_MATH_REDUCE_PRECISION_ values. Any other value is the first of
// each, the automatic path and the pair, so options of 0 are the defaults; to
// take the build's own path, pass the knob, D_CFG_MATH_REDUCE_PATH.
struct dj_math_reduction_options_dbl
{
    int path;       // D_CFG_MATH_REDUCE_PATH_AUTOMATIC, ...
    int precision;  // D_CFG_MATH_REDUCE_PRECISION_PAIR, ...
};


#endif  // DJINTERP_C_MATH_REAL_TRIGONOMETRIC_REDUCTION_OPTIONS_H
"""


def reduction_options():
    """reduction_options.h: dj_math_reduction_options_dbl, the options of
    the double reduction by pi/2, in their own file (2026.12.20's rule)."""
    lines = [
        "The options of the double reduction by pi/2 (reduction.h): the path",
        "and the precision d_math_reduce_half_pi_with_dbl takes at run time",
        "(S564), in a file of their own, as the guides' rule of 2026.12.20 has",
        "options another header or a test reads.",
        "  GENERATED by scripts/gen_c_math_float.py: edit the generator, not this",
        "file.",
    ]
    return (banner("reduction_options.h", lines, "2026.12.21", "2026.12.21") +
            "\n" + REDUCTION_OPTIONS_HEAD)


def circular():
    consts, mults = circ_constants()
    two, half = circ_digits()
    from fractions import Fraction
    plo, phi = circ_pi_fraction()
    pio4 = exp_d_literal(*circ_round_both(plo / 4, phi / 4))
    lines = [
        "The double family's reduction by pi/2 and the wrapping of an angle into",
        "one turn (step 55, T4, ruling 15), the first part of the sine and",
        "cosine's work in 6a (chunk 69).",
        "  GENERATED by scripts/gen_c_math_float.py: edit the generator, not this",
        "file.",
        "",
        "  reduce_half_pi gives x = (4 j + q) pi/2 + r as q in [0, 4) and r as a",
        "pair of doubles within 2^-102 of itself, relatively, at every finite x,",
        "however near a multiple of pi/2: Cody and Waite's way below 2^31, Payne",
        "and Hanek's past it, in columns of doubles (S511, S512, chunk 71), and in",
        "fixed point for a value the pair cannot round. Each path is public too:",
        "reduce_half_pi_cody_waite, _payne_hanek and _fixed, the last giving r",
        "in fixed point and as three doubles within 2^-158; reduce_half_pi_with",
        "takes a path and a precision at run time; and the build's knobs choose",
        "the path that the reduction, the wraps and the sine take, each keeping",
        "its bound (cfg_circular.h, S563, S564). wrap_pi and wrap_two_pi",
        "give x's angle in [-pi, pi] and in [0, 2 pi), correctly rounded at every",
        "finite x, which a search that leaves out no double proves (S513, S558);",
        "wrap_180 and wrap_360 the same in degrees, the first exact (S514). Every",
        "function is double arithmetic and integers alone - no long double and no C",
        "library - and a constant expression from C++14, and its results are the",
        "same bits wherever it compiles, in a build that fuses a multiply and an",
        "add among them (S570); where double is evaluated wider than double, a",
        "32-bit x87, the wraps take the fixed path, which needs no exact double",
        "sum, and so does reduce_half_pi_fixed, while reduce_half_pi and its other",
        "forms refuse to compile, as exp_c does.",
        "  sin_c and cos_c are the double nearest sin x and cos x at every finite",
        "x, on that reduction: a first phase in pairs of doubles from a table,",
        "within 2^-67.28, and a last in fixed point where it cannot round (chunk",
        "71), the last alone where the knob D_CFG_MATH_SINCOS_FIRST_PHASE is 0;",
        "sincos_c gives both from one reduction. sin and cos call them, as",
        "ruling 12 has it, but where D_CFG_MATH_LIBRARY is 1, and on the x87,",
        "where they call the C library's and sin_c and cos_c take the last phase",
        "alone. The double sine and cosine are this header's, not elementary.h's:",
        "the reduction's headers include elementary.h.",
        "  tan_c is the double nearest tan x at every finite x (chunk 78, S581):",
        "the sine's two pairs and their quotient, within 2^-66.8, and where that",
        "cannot round, the sine's two series in fixed point and their quotient",
        "in big_float.h's big float, within 2^-158.19; tan calls it as sin and",
        "cos call theirs. The double tangent is this header's, which tangent.h",
        "includes; tangent.h keeps the float and long double ones (S519).",
    ]
    text = banner("circular.h", lines, "2026.11.27", "2026.12.05")
    text += "\n" + CIRCULAR_HEAD
    body = CIRCULAR_BODY + CIRCULAR_SINCOS + CIRCULAR_TAN
    for key, value in zip(("P1", "P2", "P3"), circ_near_parts()):
        body = body.replace("@%s@" % key, value)
    body = body.replace("@SINCOS_TABLE@", circ_table_macro(
        "D_INTERNAL_MATH_SINCOS_TABLE_DBL", circ_sincos_rows()))
    for key, (num, den) in (("S3", (-1, 6)), ("S5", (1, 120)),
                            ("S7", (-1, 5040)), ("K4", (1, 24)),
                            ("K6", (-1, 720))):
        body = body.replace("@%s@" % key, circ_coefficient(num, den))
    body = body.replace("@TWO_OVER_PI_PIECES@", circ_table_macro(
        "D_INTERNAL_MATH_TWO_OVER_PI_PIECES_DBL", circ_pieces()))
    body = body.replace("@TWO_OVER_PI_LIMBS@", circ_limbs_macro(
        "D_INTERNAL_MATH_TWO_OVER_PI_LIMBS_DBL", two))
    body = body.replace("@HALF_PI_LIMBS@", circ_limbs(half))
    for key, value in consts.items():
        body = body.replace("@%s@" % key, value)
    body = body.replace("@PIO4@", pio4)
    names = {-2: "M_2", -1: "M_1", 1: "M1", 2: "M2", 3: "M3", 4: "M4"}
    for c, (h, l) in zip(range(-2, 5), mults):
        if c == 0:
            continue
        body = body.replace("@%sH@" % names[c], h)
        body = body.replace("@%sL@" % names[c], l)
    assert "@" not in body.replace("@param", ""), "a placeholder left"
    text += body
    # the double sin, cos and tan under the names every family shares
    # (S519): elementary.h and tangent.h give the float and long double ones
    text += overload_section(
        "5.  ONE NAME FOR EVERY FAMILY (C++)",
        [s for s in ELEMENTARY_OVERLOADS if s[2] in CIRCULAR_DOUBLE] +
        [s for s in TANGENT_OVERLOADS if s[2] in TANGENT_DOUBLE],
        families=("d",))
    text += CIRCULAR_TAIL
    return text
