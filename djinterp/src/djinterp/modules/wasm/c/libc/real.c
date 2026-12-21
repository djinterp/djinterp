/*******************************************************************************
* djinterp [wasm]                                                         real.c
*
* Reals to text and text to reals, exactly, in C: what printf's %f, %e, %g
* and %a, and strtod, stand on.
*   A double is a whole number times a power of two, so its decimal digits
* are finite: at most 767 significant ones. They are held whole in a decimal
* of 800 digits, made by shifting the mantissa's digits by the exponent, and
* rounded half to even where a conversion asks; so every digit printed is
* the double's own, at any precision. The method is the "simple decimal
* conversion" of Go's strconv (Nigel Tao's account of it), and reading takes
* the same decimal the other way, after Clinger's fast path for the numbers
* a double holds exactly. A decimal past 800 digits keeps only whether what
* it dropped was zero, which is all a correct rounding needs.
*   Hexadecimal reals, read and written, come straight from the bits.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/wasm/c/libc/real.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.21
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

        if (w < D_LIBC_DECIMAL_DIGITS)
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
    unsigned char out[D_LIBC_DECIMAL_DIGITS + 16];  // filled before it is read
    int           w = (int)sizeof(out);
    uint64_t      n = 0u;

    for (int r = _a->nd - 1; r >= 0; --r)
    {
        n        += (uint64_t)_a->d[r] << _k;
        out[--w]  = (unsigned char)(n % 10u);
        n        /= 10u;
    }

    while (n > 0u)
    {
        out[--w]  = (unsigned char)(n % 10u);
        n        /= 10u;
    }

    const int count = (int)sizeof(out) - w;
    const int keep  = (count < D_LIBC_DECIMAL_DIGITS) ? count
                                                      : D_LIBC_DECIMAL_DIGITS;

    // the least digits, past the decimal's room, are dropped
    for (int i = keep; i < count; ++i)
    {
        if (out[w + i] != 0u)
        {
            _a->trunc = 1;
        }
    }

    _a->dp += count - _a->nd;
    __builtin_memcpy(_a->d,
                     out + w,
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

/**
 * @brief A double from its bits.
 *
 * @param[in] _bits  the bits.
 * @return the double.
 */
static
double
d_libc_bits(
    uint64_t _bits
)
{
    double x = 0.0;

    __builtin_memcpy(&x,
                     &_bits,
                     sizeof(x));

    return x;
}

/**
 * @brief The whole number below a decimal's point.
 *
 * @param[in] _a      the decimal.
 * @param[in] _round  0 to cut it; nonzero to round it half to even.
 * @return the whole number.
 *
 * The whole number below the decimal point, cut (_round 0) or rounded half to
 * even.
 */
static
uint64_t
d_libc_decimal_integer(
    const struct dj_libc_decimal* _a,
    int                           _round
)
{
    uint64_t n = 0u;
    int      i = 0;

    if (_a->dp > 20)
    {
        return UINT64_MAX;
    }

    // the digits before the point
    while ( (i < _a->dp) &&
            (i < _a->nd) )
    {
        n = n * 10u + _a->d[i];
        ++i;
    }

    for (; i < _a->dp; ++i)
    {
        n *= 10u;
    }

    return ( _round &&
             d_libc_decimal_rounds_up(_a,
                                      _a->dp) ) ? n + 1u : n;
}

/**
 * @brief The double nearest a decimal, as bits without a sign.
 *
 * @param[in,out] _a      the decimal; used up.
 * @param[out]    _range  set when the value overflowed, or was below the least
 *                        normal double and is not exact.
 * @return the bits.
 *
 * The double nearest the decimal, as bits without a sign: scaled by powers of
 * two into [0.5, 1), then 53 bits taken and rounded. _range is set when it
 * overflowed, or when it was below the least normal double before rounding and
 * is not exact (C's underflow, as glibc reports it). The decimal is used up.
 */
static
uint64_t
d_libc_decimal_to_bits(
    struct dj_libc_decimal* _a,
    int*                    _range
)
{
    int exp = 0;

    if (_a->nd == 0)
    {
        return 0u;
    }

    if (_a->dp > 310)
    {
        *_range = 1;

        return (uint64_t)0x7ff << 52;
    }

    if (_a->dp < -330)
    {
        *_range = 1;

        return 0u;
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

    if (exp < -1022)
    {
        d_libc_decimal_shift(_a,
                             -(-1022 - exp));
        exp = -1022;
    }

    if (exp > 1023)
    {
        *_range = 1;

        return (uint64_t)0x7ff << 52;
    }

    d_libc_decimal_shift(_a,
                         53);

    const int inexact = ( (_a->nd > _a->dp) ||
                          (_a->trunc) );
    const int tiny    = d_libc_decimal_integer(_a,
                                               0) < ((uint64_t)1 << 52);
    uint64_t  mant    = d_libc_decimal_integer(_a,
                                               1);

    *_range = ( (*_range) ||
                ( (tiny) &&
                  (inexact) ) );

    if (mant == ((uint64_t)2 << 52))
    {
        mant >>= 1;
        ++exp;

        if (exp > 1023)
        {
            *_range = 1;

            return (uint64_t)0x7ff << 52;
        }
    }

    // subnormal
    if ((mant & ((uint64_t)1 << 52)) == 0u)
    {
        return mant;
    }

    return (mant & (((uint64_t)1 << 52) - 1u)) |
           ((uint64_t)(exp + 1023) << 52);
}

/**
 * @brief The double nearest a mantissa times a power of two, as bits.
 *
 * @param[in]  _mant    the mantissa.
 * @param[in]  _exp     the power of two.
 * @param[in]  _sticky  nonzero when nonzero bits lay below the mantissa.
 * @param[out] _range   set when the value overflowed, or was below the least
 *                      normal double and is not exact.
 * @return the bits, rounded half to even.
 *
 * The double nearest _mant * 2^_exp, _sticky saying whether nonzero bits lay
 * below _mant, rounded half to even; as bits, with _range set as
 * d_libc_decimal_to_bits sets it.
 */
static
uint64_t
d_libc_compose(
    uint64_t _mant,
    long     _exp,
    int      _sticky,
    int*     _range
)
{
    if (_mant == 0u)
    {
        return 0u;
    }

    // the top bit at 63
    while ((_mant >> 63) == 0u)
    {
        _mant <<= 1;
        --_exp;
    }

    long e     = _exp + 63;  // the value is in [2^e, 2^(e+1))
    int  shift = 11;

    if (e > 1023)
    {
        *_range = 1;

        return (uint64_t)0x7ff << 52;
    }

    if (e < -1022)
    {
        if (-1022 - e > 53)
        {
            *_range = 1;

            return 0u;
        }

        shift += (int)(-1022 - e);
    }

    const uint64_t kept = (shift >= 64) ? 0u : (_mant >> shift);
    const uint64_t rest = (shift >= 64)
                              ? _mant
                              : (_mant & (((uint64_t)1 << shift) - 1u));
    const uint64_t half = (uint64_t)1 << (shift - 1);
    const int      up   = (rest > half) ||
                          ( (rest == half) &&
                            ( (_sticky) ||
                              ((kept & 1u) != 0u) ) );
    uint64_t       mant = kept + (up ? 1u : 0u);
    const int      exact = ( (rest == 0u) &&
                             (!_sticky) );

    if (e < -1022)
    {
        // below the least normal before rounding; a carry to 2^52 is the
        // least normal, as bits
        *_range = ( (*_range) ||
                (!exact) );

        return mant;
    }

    if (mant == ((uint64_t)1 << 53))
    {
        mant >>= 1;
        ++e;

        if (e > 1023)
        {
            *_range = 1;

            return (uint64_t)0x7ff << 52;
        }
    }

    return (mant & (((uint64_t)1 << 52) - 1u)) |
           ((uint64_t)(e + 1023) << 52);
}

/**
 * @brief Reads a hexadecimal real.
 *
 * @param[in]  _p      the text, just past its 0x.
 * @param[out] _bits   receives the value, as bits without a sign.
 * @param[out] _range  set when the value overflowed, or was below the least
 *                     normal double and is not exact.
 * @return where it ends; `NULL` when it holds no digit.
 *
 * A hexadecimal real's digits and exponent, from just past its 0x; returns
 * where it ends, or NULL when it holds no digit.
 */
static
const char*
d_libc_read_hex(
    const char* _p,
    uint64_t*   _bits,
    int*        _range
)
{
    uint64_t mant   = 0u;
    long     exp    = 0;
    int      sticky = 0;
    int      count  = 0;
    int      any    = 0;
    int      dot    = 0;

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
        else if (count < 16)
        {
            mant = mant * 16u + v;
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
                            _range);

    return _p;
}

/**
 * @brief Reads a decimal real's digits and exponent.
 *
 * @param[in]  _p  the text.
 * @param[out] _a  receives the decimal.
 * @return where it ends; `NULL` when it holds no digit.
 *
 * A decimal real's digits and exponent; returns where it ends, or NULL when it
 * holds no digit.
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
        if (_a->nd < D_LIBC_DECIMAL_DIGITS)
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
                e = (e < 10000) ? e * 10 + (*q - '0') : e;
            }

            _a->dp += sign * e;
            _p      = q;
        }
    }

    d_libc_decimal_trim(_a);

    return _p;
}

/**
 * @brief A decimal as a double's bits.
 *
 * @param[in,out] _a      the decimal; used up.
 * @param[out]    _range  set when the value overflowed, or was below the least
 *                        normal double and is not exact.
 * @return the bits.
 *
 * The decimal as bits, by Clinger's fast path where its digits and power of ten
 * are each exact in a double, so that one rounding gives the answer.
 */
static
uint64_t
d_libc_decimal_bits(
    struct dj_libc_decimal* _a,
    int*                    _range
)
{
    const int exp10 = _a->dp - _a->nd;

    if ( (_a->nd > 0)    &&
         (_a->nd <= 15)  &&
         (!_a->trunc)    &&
         (exp10 >= -22)  &&
         (exp10 <= 22) )
    {
        uint64_t mant = 0u;
        double   x    = 0.0;
        uint64_t bits = 0u;

        for (int i = 0; i < _a->nd; ++i)
        {
            mant = mant * 10u + _a->d[i];
        }

        x = (exp10 >= 0) ? (double)mant * g_tens[exp10]
                         : (double)mant / g_tens[-exp10];
        __builtin_memcpy(&bits,
                         &x,
                         sizeof(bits));

        return bits;
    }

    return d_libc_decimal_to_bits(_a,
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

/*
d_libc_read_real
  Reads the sign, then infinity, NaN, a hexadecimal real or a decimal one,
as strtod does.
*/
double
d_libc_read_real(
    const char* _text,
    char**      _end,
    int*        _range
)
{
    const char*            p        = _text;
    const char*            stop     = NULL;
    uint64_t               bits     = 0u;
    uint64_t               negative = 0u;
    struct dj_libc_decimal a = {0};

    *_range = 0;

    while (isspace((unsigned char)*p))
    {
        ++p;
    }

    if ( (*p == '+') ||
         (*p == '-') )
    {
        negative = (*p == '-') ? (uint64_t)1 << 63 : 0u;
        ++p;
    }

    if (d_libc_begins(p,
                      "inf"))
    {
        stop = p + (d_libc_begins(p,
                                  "infinity") ? 8 : 3);
        bits = (uint64_t)0x7ff << 52;
    }
    else if (d_libc_begins(p,
                           "nan"))
    {
        const char* q = p + 3;

        stop = q;
        bits = (uint64_t)0x7ff8 << 48;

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
                               &bits,
                               _range);
        stop = (stop != NULL) ? stop : p + 1;
    }
    else
    {
        stop = d_libc_read_decimal(p,
                                   &a);

        if (stop != NULL)
        {
            bits = d_libc_decimal_bits(&a,
                                       _range);
        }
    }

    if (stop == NULL)
    {
        stop     = _text;
        negative = 0u;
    }

    if (_end != NULL)
    {
        *_end = (char*)stop;
    }

    return d_libc_bits(bits | negative);
}
