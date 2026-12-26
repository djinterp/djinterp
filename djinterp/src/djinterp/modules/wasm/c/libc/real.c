/*******************************************************************************
* djinterp [wasm]                                                         real.c
*
* Reals to text and text to reals, exactly, in C: what printf's %f, %e, %g
* and %a, of a double and of a long double, and strtof, strtod and strtold,
* stand on; and the helpers clang calls for a long double's comparisons and
* its conversions to and from a float and a double.
*   A double is a whole number times a power of two, so its decimal digits
* are finite: at most 767 significant ones. They are held whole in a decimal
* of 800 digits, made by shifting the mantissa's digits by the exponent, and
* rounded half to even where a conversion asks; so every digit printed is
* the double's own, at any precision. The method is the "simple decimal
* conversion" of Go's strconv (Nigel Tao's account of it), and reading takes
* the same decimal the other way, after Clinger's fast path for the numbers
* a double holds exactly. A decimal past its room keeps only whether what it
* dropped was zero, which is all a correct rounding needs while the room
* holds every value halfway between two of the type's: 800 digits for a
* float and a double, 11,600 for binary128, wasm32's long double, whose
* longest is 11,564. Reading and composing take any of the three formats,
* in 128 bits. A value below the least normal is tiny, for ERANGE, when it
* is so after rounding to the format's precision, as glibc on x86 has it.
*   Hexadecimal reals, read and written, come straight from the bits.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/wasm/c/libc/real.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.25
*******************************************************************************/

#include "internal.h"  // corresponding header
#include <ctype.h>     // isdigit, isspace, isxdigit, tolower
#include <stddef.h>    // size_t, NULL
#include <stdint.h>    // uint64_t


//==============================================================================
// 1.  THE DECIMAL
//==============================================================================

// D_LIBC_SHIFT_MOST
//   constant: the most bits one shift moves, so that its arithmetic fits 64
// bits.
#define D_LIBC_SHIFT_MOST 28

/**
 * @brief Drops a decimal's trailing zeros.
 *
 * @param[in,out] _a  the decimal.
 *
 * Drops trailing zeros; a decimal with no digits is 0.
 */
static
void
d_libc_decimal_trim(
    struct dj_libc_decimal* _a
)
{
    while ( (_a->nd > 0) &&
            (_a->d[_a->nd - 1] == 0u) )
    {
        --_a->nd;
    }

    if (_a->nd == 0)
    {
        _a->dp = 0;
    }

    return;
}

/**
 * @brief Divides a decimal by a power of two.
 *
 * @param[in,out] _a  the decimal.
 * @param[in]     _k  the power, 1 to D_LIBC_SHIFT_MOST.
 *
 * Divides by 2^_k, 1 <= _k <= D_LIBC_SHIFT_MOST.
 */
static
void
d_libc_decimal_rshift(
    struct dj_libc_decimal* _a,
    unsigned                _k
)
{
    const uint64_t mask = ((uint64_t)1 << _k) - 1u;
    uint64_t       n    = 0u;
    int            r    = 0;
    int            w    = 0;

    // read digits until there is a quotient digit to write
    for (; (n >> _k) == 0u; ++r)
    {
        if (r >= _a->nd)
        {
            if (n == 0u)
            {
                _a->nd = 0;
                _a->dp = 0;

                return;
            }

            while ((n >> _k) == 0u)
            {
                n *= 10u;
                ++r;
            }

            break;
        }

        n = n * 10u + _a->d[r];
    }

    _a->dp -= r - 1;

    for (; r < _a->nd; ++r)
    {
        const unsigned c = _a->d[r];

        _a->d[w++] = (unsigned char)(n >> _k);
        n          = (n & mask) * 10u + c;
    }

    // what is left of the remainder, digit by digit
    while (n > 0u)
    {
        const unsigned digit = (unsigned)(n >> _k);

        n = (n & mask) * 10u;

        if (w < _a->room)
        {
            _a->d[w++] = (unsigned char)digit;
        }
        else if (digit > 0u)
        {
            _a->trunc = 1;
        }
    }

    _a->nd = w;
    d_libc_decimal_trim(_a);

    return;
}

/**
 * @brief Multiplies a decimal by a power of two.
 *
 * @param[in,out] _a  the decimal.
 * @param[in]     _k  the power, 1 to D_LIBC_SHIFT_MOST.
 *
 * Multiplies by 2^_k, 1 <= _k <= D_LIBC_SHIFT_MOST.
 */
static
void
d_libc_decimal_lshift(
    struct dj_libc_decimal* _a,
    unsigned                _k
)
{
    // the product is written from its last digit up, D_LIBC_DECIMAL_SPARE
    // places on, each over a digit already read; then moved to the front
    const int top = _a->nd + D_LIBC_DECIMAL_SPARE;
    int       w   = top;
    uint64_t  n   = 0u;

    for (int r = _a->nd - 1; r >= 0; --r)
    {
        n          += (uint64_t)_a->d[r] << _k;
        _a->d[--w]  = (unsigned char)(n % 10u);
        n          /= 10u;
    }

    // the carry, at most nine digits, below 2^28
    while (n > 0u)
    {
        _a->d[--w]  = (unsigned char)(n % 10u);
        n          /= 10u;
    }

    const int count = top - w;
    const int keep  = (count < _a->room) ? count : _a->room;

    // the least digits, past the decimal's room, are dropped
    for (int i = keep; i < count; ++i)
    {
        if (_a->d[w + i] != 0u)
        {
            _a->trunc = 1;
        }
    }

    _a->dp += count - _a->nd;
    __builtin_memmove(_a->d,
                      _a->d + w,
                      (size_t)keep);
    _a->nd = keep;
    d_libc_decimal_trim(_a);

    return;
}

/**
 * @brief Multiplies a decimal by a power of two, or divides it.
 *
 * @param[in,out] _a  the decimal.
 * @param[in]     _k  the power; negative divides.
 *
 * Multiplies by 2^_k, or divides by 2^-_k.
 */
static
void
d_libc_decimal_shift(
    struct dj_libc_decimal* _a,
    int                     _k
)
{
    if (_a->nd == 0)
    {
        return;
    }

    for (; _k > D_LIBC_SHIFT_MOST; _k -= D_LIBC_SHIFT_MOST)
    {
        d_libc_decimal_lshift(_a,
                              D_LIBC_SHIFT_MOST);
    }

    for (; _k < -D_LIBC_SHIFT_MOST; _k += D_LIBC_SHIFT_MOST)
    {
        d_libc_decimal_rshift(_a,
                              D_LIBC_SHIFT_MOST);
    }

    if (_k > 0)
    {
        d_libc_decimal_lshift(_a,
                              (unsigned)_k);
    }
    else if (_k < 0)
    {
        d_libc_decimal_rshift(_a,
                              (unsigned)-_k);
    }

    return;
}

/**
 * @brief Says whether rounding a decimal to a number of digits goes up.
 *
 * @param[in] _a   the decimal.
 * @param[in] _nd  the digits it keeps.
 * @return nonzero when it goes up: past half, or exactly half with the digit
 *         before odd.
 *
 * Whether rounding to _nd digits goes up: past half, or exactly half and the
 * digit before odd (half to even); what was dropped counts past half.
 */
static
int
d_libc_decimal_rounds_up(
    const struct dj_libc_decimal* _a,
    int                           _nd
)
{
    if ( (_nd < 0) ||
         (_nd >= _a->nd) )
    {
        return 0;
    }

    if ( (_a->d[_nd] == 5u) &&
         (_nd + 1 == _a->nd) )
    {
        return _a->trunc ||
               ( (_nd > 0) &&
                 ((_a->d[_nd - 1] % 2u) == 1u) );
    }

    return _a->d[_nd] >= 5u;
}

/*
d_libc_decimal_round
  Rounds half to even, by d_libc_decimal_rounds_up. Fewer than no digits
make 0; a carry through every digit leaves 1, a place higher.
*/
void
d_libc_decimal_round(
    struct dj_libc_decimal* _a,
    int                     _nd
)
{
    // past the first digit: less than half of the place kept
    if (_nd < 0)
    {
        _a->nd    = 0;
        _a->dp    = 0;
        _a->trunc = 0;

        return;
    }

    if (_nd >= _a->nd)
    {
        return;
    }

    if (d_libc_decimal_rounds_up(_a,
                                 _nd))
    {
        int i = _nd - 1;

        while ( (i >= 0) &&
                (_a->d[i] == 9u) )
        {
            --i;
        }

        if (i < 0)
        {
            _a->d[0] = 1u;
            _a->nd   = 1;
            ++_a->dp;
        }
        else
        {
            ++_a->d[i];
            _a->nd = i + 1;
        }
    }
    else
    {
        _a->nd = _nd;
        d_libc_decimal_trim(_a);
    }

    _a->trunc = 0;

    return;
}

/*
d_libc_decimal_from_double
  The double's mantissa, its implicit bit included, as decimal digits, then
shifted by its power of two: every digit exact.
*/
void
d_libc_decimal_from_double(
    struct dj_libc_decimal* _a,
    double                  _x
)
{
    uint64_t bits = 0u;

    __builtin_memcpy(&bits,
                     &_x,
                     sizeof(bits));

    const int      field = (int)((bits >> 52) & 0x7ffu);
    const uint64_t frac  = bits & (((uint64_t)1 << 52) - 1u);
    uint64_t       mant  = (field == 0) ? frac : (frac | ((uint64_t)1 << 52));
    const int      exp   = (field == 0) ? -1074 : field - 1075;
    unsigned char  tmp[20];  // filled before it is read
    int            n     = 0;

    _a->nd    = 0;
    _a->dp    = 0;
    _a->trunc = 0;

    while (mant > 0u)
    {
        tmp[n++]  = (unsigned char)(mant % 10u);
        mant     /= 10u;
    }

    for (int i = 0; i < n; ++i)
    {
        _a->d[i] = tmp[n - 1 - i];
    }

    _a->nd = n;
    _a->dp = n;
    d_libc_decimal_trim(_a);
    d_libc_decimal_shift(_a,
                         exp);

    return;
}

/*
d_libc_decimal_from_long
  The long double's significand, its implicit bit included, as decimal digits,
divided out of four limbs of 32 bits, then shifted by its power of two: every
digit exact, given the room binary128 needs.
*/
void
d_libc_decimal_from_long(
    struct dj_libc_decimal* _a,
    uint64_t                _hi,
    uint64_t                _lo
)
{
    const int     field = (int)((_hi >> 48) & 0x7fffu);
    const int     exp   = (field == 0) ? -16494 : field - 16495;
    uint32_t      limb[4];   // the significand, most significant first
    unsigned char tmp[40];   // filled before it is read
    int           n     = 0;

    _hi &= ((uint64_t)1 << 48) - 1u;
    _hi |= (field == 0) ? 0u : ((uint64_t)1 << 48);

    limb[0] = (uint32_t)(_hi >> 32);
    limb[1] = (uint32_t)_hi;
    limb[2] = (uint32_t)(_lo >> 32);
    limb[3] = (uint32_t)_lo;

    _a->nd    = 0;
    _a->dp    = 0;
    _a->trunc = 0;

    // a digit at a time, the least first, while any limb is left
    while ( (limb[0] != 0u)  ||
            (limb[1] != 0u)  ||
            (limb[2] != 0u)  ||
            (limb[3] != 0u) )
    {
        uint64_t rest = 0u;

        for (int i = 0; i < 4; ++i)
        {
            const uint64_t part = (rest << 32) | limb[i];

            limb[i] = (uint32_t)(part / 10u);
            rest    = part % 10u;
        }

        tmp[n++] = (unsigned char)rest;
    }

    for (int i = 0; i < n; ++i)
    {
        _a->d[i] = tmp[n - 1 - i];
    }

    _a->nd = n;
    _a->dp = n;
    d_libc_decimal_trim(_a);
    d_libc_decimal_shift(_a,
                         exp);

    return;
}


//==============================================================================
// 2.  TEXT TO A REAL
//==============================================================================

// the powers of ten a double holds exactly
static const double g_tens[] = {
    1e0,  1e1,  1e2,  1e3,  1e4,  1e5,  1e6,  1e7,  1e8,  1e9,  1e10, 1e11,
    1e12, 1e13, 1e14, 1e15, 1e16, 1e17, 1e18, 1e19, 1e20, 1e21, 1e22
};

// how far a shift may move a decimal of dp places toward [0.5, 1) at once
static const int g_powtab[] = { 1, 3, 6, 9, 13, 16, 19, 23, 26 };

// dj_libc_format
//   struct: a binary format of reals, as its bits are laid out: a sign, an
// exponent field biased by emax, and the significand's p - 1 bits below the
// implicit one.
struct dj_libc_format
{
    int p;         // the significand's bits, the implicit one among them
    int emin;      // the least normal exponent
    int emax;      // the greatest exponent, and the field's bias
    int sign;      // the sign's bit
    int dp_most;   // a decimal whose point is past this overflows
    int dp_least;  // one whose point is before this is below half the
                   // least subnormal
};

// the formats strtof, strtod and strtold read into
static const struct dj_libc_format g_float  = {24, -126, 127, 31, 40, -47};
static const struct dj_libc_format g_double = {53, -1022, 1023, 63, 310,
                                               -330};
static const struct dj_libc_format g_quad   = {113, -16382, 16383, 127, 4935,
                                               -4970};

// dj_libc_wide
//   struct: a whole number of 128 bits, in two halves; wide enough for a
// format's bits, the sign apart.
struct dj_libc_wide
{
    uint64_t hi;
    uint64_t lo;
};

/**
 * @brief Says whether a bit of a wide number is set.
 *
 * @param[in] _w  the number.
 * @param[in] _n  the bit, 0 to 127.
 * @return nonzero when it is set.
 */
static
int
d_libc_wide_bit(
    struct dj_libc_wide _w,
    int                 _n
)
{
    return (_n >= 64) ? (int)((_w.hi >> (_n - 64)) & 1u)
                      : (int)((_w.lo >> _n) & 1u);
}

/**
 * @brief A wide number with one bit set.
 *
 * @param[in] _n  the bit, 0 to 127.
 * @return 2^_n.
 */
static
struct dj_libc_wide
d_libc_wide_pow2(
    int _n
)
{
    struct dj_libc_wide w = {0u, 0u};

    if (_n >= 64)
    {
        w.hi = (uint64_t)1 << (_n - 64);
    }
    else
    {
        w.lo = (uint64_t)1 << _n;
    }

    return w;
}

/**
 * @brief Says whether two wide numbers are equal.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return nonzero when they are.
 */
static
int
d_libc_wide_equal(
    struct dj_libc_wide _a,
    struct dj_libc_wide _b
)
{
    return ( (_a.hi == _b.hi) &&
             (_a.lo == _b.lo) );
}

/**
 * @brief Says whether one wide number is less than another.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return nonzero when _a < _b.
 */
static
int
d_libc_wide_less(
    struct dj_libc_wide _a,
    struct dj_libc_wide _b
)
{
    return ( (_a.hi < _b.hi) ||
             ( (_a.hi == _b.hi) &&
               (_a.lo < _b.lo) ) );
}

/**
 * @brief Adds a small number to a wide one.
 *
 * @param[in] _w  the wide number; below 2^128 - _n.
 * @param[in] _n  what is added.
 * @return _w + _n.
 */
static
struct dj_libc_wide
d_libc_wide_add(
    struct dj_libc_wide _w,
    uint64_t            _n
)
{
    const uint64_t lo = _w.lo + _n;

    _w.hi += (lo < _w.lo) ? 1u : 0u;
    _w.lo  = lo;

    return _w;
}

/**
 * @brief Takes one wide number from another.
 *
 * @param[in] _a  the larger.
 * @param[in] _b  the smaller, no greater than _a.
 * @return _a - _b.
 */
static
struct dj_libc_wide
d_libc_wide_sub(
    struct dj_libc_wide _a,
    struct dj_libc_wide _b
)
{
    struct dj_libc_wide w = {_a.hi - _b.hi, _a.lo - _b.lo};

    w.hi -= (_a.lo < _b.lo) ? 1u : 0u;

    return w;
}

/**
 * @brief Moves a wide number's bits up.
 *
 * @param[in] _w  the number.
 * @param[in] _n  how far, 0 to 127; the bits moved past 127 are lost.
 * @return _w * 2^_n, below 2^128.
 */
static
struct dj_libc_wide
d_libc_wide_shl(
    struct dj_libc_wide _w,
    int                 _n
)
{
    struct dj_libc_wide w = {0u, 0u};

    if (_n == 0)
    {
        return _w;
    }

    if (_n >= 64)
    {
        w.hi = _w.lo << (_n - 64);
    }
    else
    {
        w.hi = (_w.hi << _n) | (_w.lo >> (64 - _n));
        w.lo = _w.lo << _n;
    }

    return w;
}

/**
 * @brief Moves a wide number's bits down.
 *
 * @param[in] _w  the number.
 * @param[in] _n  how far, 0 to 128; the bits moved past 0 are lost.
 * @return _w / 2^_n, cut.
 */
static
struct dj_libc_wide
d_libc_wide_shr(
    struct dj_libc_wide _w,
    int                 _n
)
{
    struct dj_libc_wide w = {0u, 0u};

    if (_n == 0)
    {
        return _w;
    }

    if (_n >= 128)
    {
        return w;
    }

    if (_n >= 64)
    {
        w.lo = _w.hi >> (_n - 64);
    }
    else
    {
        w.lo = (_w.lo >> _n) | (_w.hi << (64 - _n));
        w.hi = _w.hi >> _n;
    }

    return w;
}

/**
 * @brief Multiplies a wide number by ten and adds a digit.
 *
 * @param[in] _w      the number; below (2^128 - 9) / 10.
 * @param[in] _digit  the digit, 0 to 9.
 * @return _w * 10 + _digit.
 */
static
struct dj_libc_wide
d_libc_wide_mul10(
    struct dj_libc_wide _w,
    unsigned            _digit
)
{
    // the low half in two of 32 bits, so that no product passes 64
    const uint64_t low  = (_w.lo & 0xffffffffu) * 10u + _digit;
    const uint64_t high = (_w.lo >> 32) * 10u + (low >> 32);

    _w.lo = (low & 0xffffffffu) | (high << 32);
    _w.hi = _w.hi * 10u + (high >> 32);

    return _w;
}

/**
 * @brief The bits of a format's infinity, without a sign.
 *
 * @param[in] _f  the format.
 * @return its exponent field, every bit set, and no significand.
 */
static
struct dj_libc_wide
d_libc_infinity(
    const struct dj_libc_format* _f
)
{
    const struct dj_libc_wide field = {0u, (uint64_t)(2 * _f->emax + 1)};

    return d_libc_wide_shl(field,
                           _f->p - 1);
}

/**
 * @brief The bits of a normal value of a format, without a sign.
 *
 * @param[in] _f     the format.
 * @param[in] _mant  the significand, from 2^(p-1) up to 2^p.
 * @param[in] _exp   the exponent, emin to emax.
 * @return the biased exponent field above the significand's p - 1 bits.
 */
static
struct dj_libc_wide
d_libc_normal(
    const struct dj_libc_format* _f,
    struct dj_libc_wide          _mant,
    int                          _exp
)
{
    const struct dj_libc_wide field = {0u, (uint64_t)(_exp + _f->emax)};
    const struct dj_libc_wide frac  = d_libc_wide_sub(_mant,
                                                      d_libc_wide_pow2(
                                                          _f->p - 1));
    const struct dj_libc_wide top   = d_libc_wide_shl(field,
                                                      _f->p - 1);

    return (struct dj_libc_wide){top.hi | frac.hi, top.lo | frac.lo};
}

/**
 * @brief The whole number below a decimal's point.
 *
 * @param[in] _a      the decimal; its point at most 38 places up.
 * @param[in] _round  0 to cut it; nonzero to round it half to even.
 * @return the whole number.
 *
 * The whole number below the decimal point, cut (_round 0) or rounded half to
 * even.
 */
static
struct dj_libc_wide
d_libc_decimal_integer(
    const struct dj_libc_decimal* _a,
    int                           _round
)
{
    struct dj_libc_wide n = {0u, 0u};
    int                 i = 0;

    // the digits before the point
    while ( (i < _a->dp) &&
            (i < _a->nd) )
    {
        n = d_libc_wide_mul10(n,
                              _a->d[i]);
        ++i;
    }

    for (; i < _a->dp; ++i)
    {
        n = d_libc_wide_mul10(n,
                              0u);
    }

    return ( (_round) &&
             (d_libc_decimal_rounds_up(_a,
                                       _a->dp)) ) ? d_libc_wide_add(n,
                                                                    1u)
                                                  : n;
}

/**
 * @brief Says whether a decimal's part past its point is three quarters or
 *        more.
 *
 * @param[in] _a  the decimal; its point at 0 or up.
 * @return nonzero when it is.
 *
 * Digits dropped past the last only make it more, so the kept ones decide:
 * at least .75.
 */
static
int
d_libc_decimal_three_quarters(
    const struct dj_libc_decimal* _a
)
{
    const unsigned first  = (_a->dp < _a->nd) ? _a->d[_a->dp] : 0u;
    const unsigned second = (_a->dp + 1 < _a->nd) ? _a->d[_a->dp + 1] : 0u;

    return ( (first > 7u) ||
             ( (first == 7u) &&
               (second >= 5u) ) );
}

/**
 * @brief The value of a format nearest a decimal, as bits without a sign.
 *
 * @param[in,out] _a      the decimal; used up.
 * @param[in]     _f      the format.
 * @param[out]    _range  set when the value overflowed, or when, rounded to
 *                        the format's precision, it is below the least normal
 *                        value and the result is not exact.
 * @return the bits.
 *
 * The value nearest the decimal, as bits without a sign: scaled by powers of
 * two into [0.5, 1), then p bits taken and rounded half to even. _range says
 * C's underflow as glibc reports it on x86: tininess after rounding, so that a
 * value that rounds up to the least normal is not tiny. The decimal is used
 * up.
 */
static
struct dj_libc_wide
d_libc_decimal_to_bits(
    struct dj_libc_decimal*      _a,
    const struct dj_libc_format* _f,
    int*                         _range
)
{
    const struct dj_libc_wide zero    = {0u, 0u};
    const struct dj_libc_wide least   = d_libc_wide_pow2(_f->p - 1);
    int                       exp     = 0;
    int                       below   = 0;  // bits shifted out for a subnormal

    if (_a->nd == 0)
    {
        return zero;
    }

    if (_a->dp > _f->dp_most)
    {
        *_range = 1;

        return d_libc_infinity(_f);
    }

    if (_a->dp < _f->dp_least)
    {
        *_range = 1;

        return zero;
    }

    while (_a->dp > 0)
    {
        const int n = (_a->dp >= 9) ? 27 : g_powtab[_a->dp];

        d_libc_decimal_shift(_a,
                             -n);
        exp += n;
    }

    while ( (_a->dp < 0) ||
            ( (_a->dp == 0) &&
              (_a->d[0] < 5u) ) )
    {
        const int n = (-_a->dp >= 9) ? 27 : g_powtab[-_a->dp];

        d_libc_decimal_shift(_a,
                             n);
        exp -= n;
    }

    // [0.5, 1) to [1, 2); below the least exponent, fewer bits
    --exp;

    if (exp < _f->emin)
    {
        below = _f->emin - exp;
        d_libc_decimal_shift(_a,
                             -below);
        exp = _f->emin;
    }

    if (exp > _f->emax)
    {
        *_range = 1;

        return d_libc_infinity(_f);
    }

    d_libc_decimal_shift(_a,
                         _f->p);

    const int           inexact = ( (_a->nd > _a->dp) ||
                                    (_a->trunc) );
    const struct dj_libc_wide cut  = d_libc_decimal_integer(_a,
                                                            0);
    struct dj_libc_wide mant    = d_libc_decimal_integer(_a,
                                                         1);

    // tiny unless one bit short of the least normal and within a quarter of
    // it, where the format's precision, unbounded below, rounds up to it
    if (below > 0)
    {
        const int tiny = !( (below == 1)                &&
                            (d_libc_wide_equal(d_libc_wide_add(cut,
                                                               1u),
                                               least))  &&
                            (d_libc_decimal_three_quarters(_a)) );

        *_range = ( (*_range) ||
                    ( (tiny) &&
                      (inexact) ) );
    }

    if (d_libc_wide_equal(mant,
                          d_libc_wide_pow2(_f->p)))
    {
        mant = d_libc_wide_shr(mant,
                               1);
        ++exp;

        if (exp > _f->emax)
        {
            *_range = 1;

            return d_libc_infinity(_f);
        }
    }

    // subnormal
    if (d_libc_wide_less(mant,
                         least))
    {
        return mant;
    }

    return d_libc_normal(_f,
                         mant,
                         exp);
}

/**
 * @brief The value of a format nearest a mantissa times a power of two, as
 *        bits.
 *
 * @param[in]  _mant    the mantissa.
 * @param[in]  _exp     the power of two.
 * @param[in]  _sticky  nonzero when nonzero bits lay below the mantissa.
 * @param[in]  _f       the format.
 * @param[out] _range   set as d_libc_decimal_to_bits sets it.
 * @return the bits, rounded half to even.
 *
 * The value nearest _mant * 2^_exp, _sticky saying whether nonzero bits lay
 * below _mant, rounded half to even; as bits, with _range set as
 * d_libc_decimal_to_bits sets it.
 */
static
struct dj_libc_wide
d_libc_compose(
    struct dj_libc_wide          _mant,
    long                         _exp,
    int                          _sticky,
    const struct dj_libc_format* _f,
    int*                         _range
)
{
    const struct dj_libc_wide zero = {0u, 0u};

    if ( (_mant.hi == 0u) &&
         (_mant.lo == 0u) )
    {
        return zero;
    }

    // the top bit at 127
    while (!d_libc_wide_bit(_mant,
                            127))
    {
        _mant = d_libc_wide_shl(_mant,
                                1);
        --_exp;
    }

    long e     = _exp + 127;  // the value is in [2^e, 2^(e+1))
    int  shift = 128 - _f->p;

    if (e > _f->emax)
    {
        *_range = 1;

        return d_libc_infinity(_f);
    }

    // one bit short of the least normal: whether the format's precision,
    // unbounded below, rounds it up to it
    int carries = 0;

    if (e == _f->emin - 1)
    {
        const struct dj_libc_wide kept = d_libc_wide_shr(_mant,
                                                         shift);
        const struct dj_libc_wide back = d_libc_wide_shl(kept,
                                                         shift);
        const struct dj_libc_wide rest = d_libc_wide_sub(_mant,
                                                         back);
        const struct dj_libc_wide half = d_libc_wide_pow2(shift - 1);
        const int up = ( (d_libc_wide_less(half,
                                           rest)) ||
                         ( (d_libc_wide_equal(rest,
                                              half)) &&
                           ( (_sticky) ||
                             (d_libc_wide_bit(kept,
                                              0)) ) ) );

        carries = ( (up) &&
                    (d_libc_wide_equal(d_libc_wide_add(kept,
                                                       1u),
                                       d_libc_wide_pow2(_f->p))) );
    }

    if (e < _f->emin)
    {
        if (_f->emin - e > _f->p)
        {
            *_range = 1;

            return zero;
        }

        shift += (int)(_f->emin - e);
    }

    const struct dj_libc_wide kept = d_libc_wide_shr(_mant,
                                                     shift);
    const struct dj_libc_wide back = d_libc_wide_shl(kept,
                                                     (shift >= 128) ? 0
                                                                    : shift);
    const struct dj_libc_wide rest = (shift >= 128)
                                         ? _mant
                                         : d_libc_wide_sub(_mant,
                                                           back);
    const struct dj_libc_wide half = d_libc_wide_pow2(shift - 1);
    const int up = ( (d_libc_wide_less(half,
                                       rest)) ||
                     ( (d_libc_wide_equal(rest,
                                          half)) &&
                       ( (_sticky) ||
                         (d_libc_wide_bit(kept,
                                          0)) ) ) );
    struct dj_libc_wide mant  = d_libc_wide_add(kept,
                                                up ? 1u : 0u);
    const int           exact = ( (rest.hi == 0u)  &&
                                  (rest.lo == 0u)  &&
                                  (!_sticky) );

    if (e < _f->emin)
    {
        // below the least normal before rounding; a carry to 2^(p-1) is the
        // least normal, as bits
        *_range = ( (*_range) ||
                    ( (!carries) &&
                      (!exact) ) );

        return mant;
    }

    if (d_libc_wide_equal(mant,
                          d_libc_wide_pow2(_f->p)))
    {
        mant = d_libc_wide_shr(mant,
                               1);
        ++e;

        if (e > _f->emax)
        {
            *_range = 1;

            return d_libc_infinity(_f);
        }
    }

    return d_libc_normal(_f,
                         mant,
                         (int)e);
}

/**
 * @brief Reads a hexadecimal real.
 *
 * @param[in]  _p      the text, just past its 0x.
 * @param[in]  _f      the format.
 * @param[out] _bits   receives the value, as bits without a sign.
 * @param[out] _range  set as d_libc_decimal_to_bits sets it.
 * @return where it ends; `NULL` when it holds no digit.
 *
 * A hexadecimal real's digits and exponent, from just past its 0x; returns
 * where it ends, or NULL when it holds no digit. Its first 32 digits are
 * kept, more than any format's precision; past them, a digit says only
 * whether it was zero.
 */
static
const char*
d_libc_read_hex(
    const char*                  _p,
    const struct dj_libc_format* _f,
    struct dj_libc_wide*         _bits,
    int*                         _range
)
{
    struct dj_libc_wide mant   = {0u, 0u};
    long                exp    = 0;
    int                 sticky = 0;
    int                 count  = 0;
    int                 any    = 0;
    int                 dot    = 0;

    for (;; ++_p)
    {
        if ( (*_p == '.') &&
             (!dot) )
        {
            dot = 1;

            continue;
        }

        if (!isxdigit((unsigned char)*_p))
        {
            break;
        }

        const unsigned v = (unsigned)(isdigit((unsigned char)*_p)
                                          ? *_p - '0'
                                          : tolower((unsigned char)*_p) - 'a' +
                                                10);

        any = 1;

        if ( (count == 0) &&
             (v == 0u) )
        {
            exp -= dot ? 4 : 0;
        }
        else if (count < 32)
        {
            mant = d_libc_wide_add(d_libc_wide_shl(mant,
                                                   4),
                                   v);
            exp -= dot ? 4 : 0;
            ++count;
        }
        else
        {
            sticky = ( (sticky) ||
                       (v != 0u) );
            exp   += dot ? 0 : 4;
        }
    }

    if (!any)
    {
        return NULL;
    }

    // the binary exponent, when digits follow its p
    if ( (*_p == 'p') ||
         (*_p == 'P') )
    {
        const char* q    = _p + 1;
        int         sign = 1;
        long        e    = 0;

        if ( (*q == '+') ||
             (*q == '-') )
        {
            sign = (*q == '-') ? -1 : 1;
            ++q;
        }

        if (isdigit((unsigned char)*q))
        {
            for (; isdigit((unsigned char)*q); ++q)
            {
                e = (e < 100000) ? e * 10 + (*q - '0') : e;
            }

            exp += sign * e;
            _p   = q;
        }
    }

    *_bits = d_libc_compose(mant,
                            exp,
                            sticky,
                            _f,
                            _range);

    return _p;
}

/**
 * @brief Reads a decimal real's digits and exponent.
 *
 * @param[in]  _p  the text.
 * @param[out] _a  receives the decimal, up to its room.
 * @return where it ends; `NULL` when it holds no digit.
 *
 * A decimal real's digits and exponent; returns where it ends, or NULL when it
 * holds no digit. Past the decimal's room, a digit says only whether it was
 * zero.
 */
static
const char*
d_libc_read_decimal(
    const char*             _p,
    struct dj_libc_decimal* _a
)
{
    int any  = 0;
    int dot  = 0;
    int seen = 0;  // the digits from the first nonzero, kept or not

    _a->nd    = 0;
    _a->dp    = 0;
    _a->trunc = 0;

    for (;; ++_p)
    {
        if (*_p == '.')
        {
            if (dot)
            {
                break;
            }

            dot    = 1;
            _a->dp = seen;

            continue;
        }

        if (!isdigit((unsigned char)*_p))
        {
            break;
        }

        any = 1;

        // a leading zero: past the point, it moves the point
        if ( (*_p == '0') &&
             (seen == 0) )
        {
            _a->dp -= dot ? 1 : 0;

            continue;
        }

        // past the decimal's room, a digit says only whether it was zero
        if (_a->nd < _a->room)
        {
            _a->d[_a->nd++] = (unsigned char)(*_p - '0');
        }
        else if (*_p != '0')
        {
            _a->trunc = 1;
        }

        seen = (seen < 100000) ? seen + 1 : seen;
    }

    if (!any)
    {
        return NULL;
    }

    if (!dot)
    {
        _a->dp = seen;
    }

    // the exponent, when digits follow its e
    if ( (*_p == 'e') ||
         (*_p == 'E') )
    {
        const char* q    = _p + 1;
        int         sign = 1;
        int         e    = 0;

        if ( (*q == '+') ||
             (*q == '-') )
        {
            sign = (*q == '-') ? -1 : 1;
            ++q;
        }

        if (isdigit((unsigned char)*q))
        {
            for (; isdigit((unsigned char)*q); ++q)
            {
                e = (e < 100000) ? e * 10 + (*q - '0') : e;
            }

            _a->dp += sign * e;
            _p      = q;
        }
    }

    d_libc_decimal_trim(_a);

    return _p;
}

/**
 * @brief A decimal as a format's bits.
 *
 * @param[in,out] _a      the decimal; used up.
 * @param[in]     _f      the format.
 * @param[out]    _range  set as d_libc_decimal_to_bits sets it.
 * @return the bits.
 *
 * The decimal as bits; for a double, by Clinger's fast path where its digits
 * and power of ten are each exact in a double, so that one rounding gives the
 * answer.
 */
static
struct dj_libc_wide
d_libc_decimal_bits(
    struct dj_libc_decimal*      _a,
    const struct dj_libc_format* _f,
    int*                         _range
)
{
    const int exp10 = _a->dp - _a->nd;

    if ( (_f == &g_double)  &&
         (_a->nd > 0)       &&
         (_a->nd <= 15)     &&
         (!_a->trunc)       &&
         (exp10 >= -22)     &&
         (exp10 <= 22) )
    {
        struct dj_libc_wide bits = {0u, 0u};
        uint64_t            mant = 0u;
        double              x    = 0.0;

        for (int i = 0; i < _a->nd; ++i)
        {
            mant = mant * 10u + _a->d[i];
        }

        x = (exp10 >= 0) ? (double)mant * g_tens[exp10]
                         : (double)mant / g_tens[-exp10];
        __builtin_memcpy(&bits.lo,
                         &x,
                         sizeof(bits.lo));

        return bits;
    }

    return d_libc_decimal_to_bits(_a,
                                  _f,
                                  _range);
}

/**
 * @brief Says whether a text begins with a word, without regard to case.
 *
 * @param[in] _p     the text.
 * @param[in] _word  the word, in lower case.
 * @return nonzero when it does.
 *
 * _p begins _word, without regard to case.
 */
static
int
d_libc_begins(
    const char* _p,
    const char* _word
)
{
    for (; *_word != '\0'; ++_p, ++_word)
    {
        if (tolower((unsigned char)*_p) != *_word)
        {
            return 0;
        }
    }

    return 1;
}

/**
 * @brief Reads a real into a format's bits, as strtod reads.
 *
 * @param[in]  _text   the text.
 * @param[out] _end    receives where the reading stopped; may be `NULL`.
 * @param[in]  _f      the format.
 * @param[in]  _a      a decimal of the room the format needs, its digits
 *                     unused.
 * @param[out] _range  set as d_libc_decimal_to_bits sets it.
 * @return the bits, the sign at the format's sign bit.
 *
 * Reads the sign, then infinity, NaN, a hexadecimal real or a decimal one, as
 * strtod does, into the format's bits.
 */
static
struct dj_libc_wide
d_libc_read_bits(
    const char*                  _text,
    char**                       _end,
    const struct dj_libc_format* _f,
    struct dj_libc_decimal*      _a,
    int*                         _range
)
{
    const char*         p        = _text;
    const char*         stop     = NULL;
    struct dj_libc_wide bits     = {0u, 0u};
    int                 negative = 0;

    *_range = 0;

    while (isspace((unsigned char)*p))
    {
        ++p;
    }

    if ( (*p == '+') ||
         (*p == '-') )
    {
        negative = (*p == '-');
        ++p;
    }

    if (d_libc_begins(p,
                      "inf"))
    {
        stop = p + (d_libc_begins(p,
                                  "infinity") ? 8 : 3);
        bits = d_libc_infinity(_f);
    }
    else if (d_libc_begins(p,
                           "nan"))
    {
        const char*               q     = p + 3;
        const struct dj_libc_wide quiet = d_libc_wide_pow2(_f->p - 2);
        const struct dj_libc_wide inf   = d_libc_infinity(_f);

        stop = q;
        bits = (struct dj_libc_wide){inf.hi | quiet.hi, inf.lo | quiet.lo};

        // nan(chars), when its parenthesis closes
        if (*q == '(')
        {
            ++q;

            // its letters, digits and underscores
            while ( (isalnum((unsigned char)*q)) ||
                    (*q == '_') )
            {
                ++q;
            }

            stop = (*q == ')') ? q + 1 : stop;
        }
    }
    else if ( (p[0] == '0') &&
              ( (p[1] == 'x') ||
                (p[1] == 'X') ) )
    {
        // with no hex digit, the 0 alone is the number
        stop = d_libc_read_hex(p + 2,
                               _f,
                               &bits,
                               _range);
        stop = (stop != NULL) ? stop : p + 1;
    }
    else
    {
        stop = d_libc_read_decimal(p,
                                   _a);

        if (stop != NULL)
        {
            bits = d_libc_decimal_bits(_a,
                                       _f,
                                       _range);
        }
    }

    if (stop == NULL)
    {
        stop     = _text;
        negative = 0;
    }

    if (_end != NULL)
    {
        *_end = (char*)stop;
    }

    // the sign, above the exponent field's bits
    if (negative)
    {
        const struct dj_libc_wide sign = d_libc_wide_pow2(_f->sign);

        bits.hi |= sign.hi;
        bits.lo |= sign.lo;
    }

    return bits;
}

/*
d_libc_read_float
  The text's value as a float's bits, through a decimal of the usual room.
*/
float
d_libc_read_float(
    const char* _text,
    char**      _end,
    int*        _range
)
{
    unsigned char digits[D_LIBC_DECIMAL_DIGITS + D_LIBC_DECIMAL_SPARE];
    struct dj_libc_decimal a = {digits, D_LIBC_DECIMAL_DIGITS, 0, 0, 0};
    const struct dj_libc_wide bits = d_libc_read_bits(_text,
                                                      _end,
                                                      &g_float,
                                                      &a,
                                                      _range);
    const uint32_t            word = (uint32_t)bits.lo;
    float                     x    = 0.0f;

    __builtin_memcpy(&x,
                     &word,
                     sizeof(x));

    return x;
}

/*
d_libc_read_real
  The text's value as a double's bits, through a decimal of the usual room.
*/
double
d_libc_read_real(
    const char* _text,
    char**      _end,
    int*        _range
)
{
    unsigned char digits[D_LIBC_DECIMAL_DIGITS + D_LIBC_DECIMAL_SPARE];
    struct dj_libc_decimal a = {digits, D_LIBC_DECIMAL_DIGITS, 0, 0, 0};
    const struct dj_libc_wide bits = d_libc_read_bits(_text,
                                                      _end,
                                                      &g_double,
                                                      &a,
                                                      _range);
    double                    x    = 0.0;

    __builtin_memcpy(&x,
                     &bits.lo,
                     sizeof(x));

    return x;
}

// a long double is IEEE's binary128 on wasm32, its low half first in memory
#if (__LDBL_MANT_DIG__ != 113) || (__SIZEOF_LONG_DOUBLE__ != 16)
    #error "real.c reads a long double as wasm32's: binary128, 16 bytes"
#endif

/*
d_libc_read_long
  The text's value as a long double's bits, through a decimal wide enough
for every value halfway between two of them.
*/
long double
d_libc_read_long(
    const char* _text,
    char**      _end,
    int*        _range
)
{
    unsigned char digits[D_LIBC_DECIMAL_WIDE + D_LIBC_DECIMAL_SPARE];
    struct dj_libc_decimal a = {digits, D_LIBC_DECIMAL_WIDE, 0, 0, 0};
    const struct dj_libc_wide bits = d_libc_read_bits(_text,
                                                      _end,
                                                      &g_quad,
                                                      &a,
                                                      _range);
    const uint64_t            halves[2] = {bits.lo, bits.hi};
    long double               x         = 0.0L;

    __builtin_memcpy(&x,
                     halves,
                     sizeof(x));

    return x;
}


//==============================================================================
// 3.  BINARY128'S HELPERS
//==============================================================================

// wasm32 has no long double in its machine: clang calls these for what a
// program does with one, and a freestanding link has no compiler-rt to give
// them. The comparisons and the conversions between float, double and long
// double are here, as compiler-rt defines them; arithmetic on a long double is
// not.

/**
 * @brief A long double's bits, the low half first, as wasm32 lays it.
 *
 * @param[in]  _x   the long double.
 * @param[out] _hi  receives the high half.
 * @param[out] _lo  receives the low half.
 */
static
void
d_libc_quad_bits(
    long double _x,
    uint64_t*   _hi,
    uint64_t*   _lo
)
{
    uint64_t halves[2] = {0u, 0u};

    __builtin_memcpy(halves,
                     &_x,
                     sizeof(halves));
    *_lo = halves[0];
    *_hi = halves[1];

    return;
}

/**
 * @brief A long double from its bits.
 *
 * @param[in] _bits  the bits.
 * @return the long double.
 */
static
long double
d_libc_quad_from(
    struct dj_libc_wide _bits
)
{
    const uint64_t halves[2] = {_bits.lo, _bits.hi};
    long double    x         = 0.0L;

    __builtin_memcpy(&x,
                     halves,
                     sizeof(x));

    return x;
}

/**
 * @brief Says whether a long double's bits are a NaN's.
 *
 * @param[in] _hi  the high half.
 * @param[in] _lo  the low half.
 * @return nonzero when they are.
 */
static
int
d_libc_quad_nan(
    uint64_t _hi,
    uint64_t _lo
)
{
    const uint64_t magnitude = _hi & ~((uint64_t)1 << 63);

    return ( (magnitude > ((uint64_t)0x7fff << 48)) ||
             ( (magnitude == ((uint64_t)0x7fff << 48)) &&
               (_lo != 0u) ) );
}

/**
 * @brief Compares two long doubles as compiler-rt's helpers do.
 *
 * @param[in] _a          one.
 * @param[in] _b          the other.
 * @param[in] _unordered  what a NaN on either side gives.
 * @return -1, 0 or 1 as _a is less than, equal to or greater than _b; the
 *         two zeros are equal.
 */
static
int
d_libc_quad_compare(
    long double _a,
    long double _b,
    int         _unordered
)
{
    uint64_t ahi = 0u;
    uint64_t alo = 0u;
    uint64_t bhi = 0u;
    uint64_t blo = 0u;

    d_libc_quad_bits(_a,
                     &ahi,
                     &alo);
    d_libc_quad_bits(_b,
                     &bhi,
                     &blo);

    if ( (d_libc_quad_nan(ahi,
                          alo)) ||
         (d_libc_quad_nan(bhi,
                          blo)) )
    {
        return _unordered;
    }

    const uint64_t sign = (uint64_t)1 << 63;

    // +0 and -0
    if ( (((ahi | bhi) & ~sign) == 0u) &&
         ((alo | blo) == 0u) )
    {
        return 0;
    }

    if (((ahi ^ bhi) & sign) != 0u)
    {
        return ((ahi & sign) != 0u) ? -1 : 1;
    }

    // the same sign: the bits order the magnitudes, the other way when
    // negative
    const struct dj_libc_wide a     = {ahi & ~sign, alo};
    const struct dj_libc_wide b     = {bhi & ~sign, blo};
    const int                 order = d_libc_wide_less(a,
                                                       b)
                                          ? -1
                                          : d_libc_wide_equal(a,
                                                              b) ? 0 : 1;

    return ((ahi & sign) != 0u) ? -order : order;
}

/**
 * @brief A long double from a significand and a power of two, exactly.
 *
 * @param[in] _negative  nonzero for a negative value.
 * @param[in] _mant      the significand, below 2^113; 0 for a zero.
 * @param[in] _exp       the power of two.
 * @return _mant * 2^_exp, which a float's or a double's always is exactly.
 */
static
long double
d_libc_quad_exact(
    int      _negative,
    uint64_t _mant,
    int      _exp
)
{
    const struct dj_libc_wide mant  = {0u, _mant};
    int                       range = 0;
    struct dj_libc_wide       bits  = d_libc_compose(mant,
                                                     _exp,
                                                     0,
                                                     &g_quad,
                                                     &range);

    bits.hi |= _negative ? ((uint64_t)1 << 63) : 0u;

    return d_libc_quad_from(bits);
}

/**
 * @brief A long double's value in another format, rounded half to even.
 *
 * @param[in]  _x     the long double.
 * @param[in]  _f     the format: a float's or a double's.
 * @param[out] _bits  receives the bits, the sign at the format's sign bit.
 *
 * Infinities stay so; a NaN stays one, quiet, its payload's top bits kept.
 */
static
void
d_libc_quad_round(
    long double                  _x,
    const struct dj_libc_format* _f,
    struct dj_libc_wide*         _bits
)
{
    uint64_t hi = 0u;
    uint64_t lo = 0u;

    d_libc_quad_bits(_x,
                     &hi,
                     &lo);

    const int           negative = ((hi >> 63) != 0u);
    const int           field    = (int)((hi >> 48) & 0x7fffu);
    struct dj_libc_wide mant     = {hi & (((uint64_t)1 << 48) - 1u), lo};
    int                 range    = 0;

    if (field == 0x7fff)
    {
        const struct dj_libc_wide inf = d_libc_infinity(_f);

        *_bits = inf;

        // a NaN: the payload's top bits, and the quiet bit
        if ( (mant.hi != 0u) ||
             (mant.lo != 0u) )
        {
            const struct dj_libc_wide payload = d_libc_wide_shr(mant,
                                                                113 - _f->p);
            const struct dj_libc_wide quiet   = d_libc_wide_pow2(_f->p - 2);

            _bits->hi |= payload.hi | quiet.hi;
            _bits->lo |= payload.lo | quiet.lo;
        }
    }
    else
    {
        mant.hi |= (field == 0) ? 0u : ((uint64_t)1 << 48);
        *_bits   = d_libc_compose(mant,
                                  (field == 0) ? -16494 : field - 16495,
                                  0,
                                  _f,
                                  &range);
    }

    if (negative)
    {
        const struct dj_libc_wide sign = d_libc_wide_pow2(_f->sign);

        _bits->hi |= sign.hi;
        _bits->lo |= sign.lo;
    }

    return;
}

int         __eqtf2(long double _a, long double _b);
int         __netf2(long double _a, long double _b);
int         __lttf2(long double _a, long double _b);
int         __letf2(long double _a, long double _b);
int         __gttf2(long double _a, long double _b);
int         __getf2(long double _a, long double _b);
int         __unordtf2(long double _a, long double _b);
long double __extendsftf2(float _x);
long double __extenddftf2(double _x);
float       __trunctfsf2(long double _x);
double      __trunctfdf2(long double _x);

/*
__eqtf2
  0 when equal; else nonzero, NaNs among them.
*/
int
__eqtf2(
    long double _a,
    long double _b
)
{
    return d_libc_quad_compare(_a,
                               _b,
                               1);
}

/*
__netf2
  Nonzero when not equal, NaNs among them.
*/
int
__netf2(
    long double _a,
    long double _b
)
{
    return d_libc_quad_compare(_a,
                               _b,
                               1);
}

/*
__lttf2
  Below 0 when less; a NaN gives 1.
*/
int
__lttf2(
    long double _a,
    long double _b
)
{
    return d_libc_quad_compare(_a,
                               _b,
                               1);
}

/*
__letf2
  0 or below when less or equal; a NaN gives 1.
*/
int
__letf2(
    long double _a,
    long double _b
)
{
    return d_libc_quad_compare(_a,
                               _b,
                               1);
}

/*
__gttf2
  Above 0 when greater; a NaN gives -1.
*/
int
__gttf2(
    long double _a,
    long double _b
)
{
    return d_libc_quad_compare(_a,
                               _b,
                               -1);
}

/*
__getf2
  0 or above when greater or equal; a NaN gives -1.
*/
int
__getf2(
    long double _a,
    long double _b
)
{
    return d_libc_quad_compare(_a,
                               _b,
                               -1);
}

/*
__unordtf2
  Nonzero when either is a NaN.
*/
int
__unordtf2(
    long double _a,
    long double _b
)
{
    uint64_t ahi = 0u;
    uint64_t alo = 0u;
    uint64_t bhi = 0u;
    uint64_t blo = 0u;

    d_libc_quad_bits(_a,
                     &ahi,
                     &alo);
    d_libc_quad_bits(_b,
                     &bhi,
                     &blo);

    return ( (d_libc_quad_nan(ahi,
                              alo)) ||
             (d_libc_quad_nan(bhi,
                              blo)) );
}

/*
__extendsftf2
  A float as a long double, exactly; a NaN quiet, its payload kept.
*/
long double
__extendsftf2(
    float _x
)
{
    uint32_t bits = 0u;

    __builtin_memcpy(&bits,
                     &_x,
                     sizeof(bits));

    const int      negative = ((bits >> 31) != 0u);
    const int      field    = (int)((bits >> 23) & 0xffu);
    const uint64_t frac     = bits & 0x7fffffu;

    if (field == 0xff)
    {
        const struct dj_libc_wide payload = d_libc_wide_shl(
            (struct dj_libc_wide){0u, frac}, 89);
        struct dj_libc_wide       out     = d_libc_infinity(&g_quad);

        out.hi |= payload.hi | ((frac != 0u) ? ((uint64_t)1 << 47) : 0u);
        out.lo |= payload.lo;
        out.hi |= negative ? ((uint64_t)1 << 63) : 0u;

        return d_libc_quad_from(out);
    }

    return d_libc_quad_exact(negative,
                             (field == 0) ? frac : (frac | 0x800000u),
                             (field == 0) ? -149 : field - 150);
}

/*
__extenddftf2
  A double as a long double, exactly; a NaN quiet, its payload kept.
*/
long double
__extenddftf2(
    double _x
)
{
    uint64_t bits = 0u;

    __builtin_memcpy(&bits,
                     &_x,
                     sizeof(bits));

    const int      negative = ((bits >> 63) != 0u);
    const int      field    = (int)((bits >> 52) & 0x7ffu);
    const uint64_t frac     = bits & (((uint64_t)1 << 52) - 1u);

    if (field == 0x7ff)
    {
        const struct dj_libc_wide payload = d_libc_wide_shl(
            (struct dj_libc_wide){0u, frac}, 60);
        struct dj_libc_wide       out     = d_libc_infinity(&g_quad);

        out.hi |= payload.hi | ((frac != 0u) ? ((uint64_t)1 << 47) : 0u);
        out.lo |= payload.lo;
        out.hi |= negative ? ((uint64_t)1 << 63) : 0u;

        return d_libc_quad_from(out);
    }

    return d_libc_quad_exact(negative,
                             (field == 0) ? frac
                                          : (frac | ((uint64_t)1 << 52)),
                             (field == 0) ? -1074 : field - 1075);
}

/*
__trunctfsf2
  A long double as a float, rounded half to even.
*/
float
__trunctfsf2(
    long double _x
)
{
    struct dj_libc_wide bits = {0u, 0u};
    uint32_t            word = 0u;
    float               x    = 0.0f;

    d_libc_quad_round(_x,
                      &g_float,
                      &bits);
    word = (uint32_t)bits.lo;
    __builtin_memcpy(&x,
                     &word,
                     sizeof(x));

    return x;
}

/*
__trunctfdf2
  A long double as a double, rounded half to even.
*/
double
__trunctfdf2(
    long double _x
)
{
    struct dj_libc_wide bits = {0u, 0u};
    double              x    = 0.0;

    d_libc_quad_round(_x,
                      &g_double,
                      &bits);
    __builtin_memcpy(&x,
                     &bits.lo,
                     sizeof(x));

    return x;
}
