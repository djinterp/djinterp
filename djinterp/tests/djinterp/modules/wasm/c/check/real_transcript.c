/*******************************************************************************
* djinterp [wasm]                                              real_transcript.c
*
* The reals' transcript: built natively and for wasm32, as libc_transcript.c
* is, and compared byte for byte by libc.sh, so that the library's printf,
* strtof, strtod and strtold are held to glibc's, which are exact.
*   Printing: doubles of every exponent (random bits), doubles with few bits
* (whose decimal digits end soon, so that a precision often cuts at an exact
* half), and the edges (the least subnormal, the greatest double, powers of
* ten), each through %e, %f, %g, %#g and %a at a precision drawn for it.
* glibc leaves out %#g's zeros where rounding carries a number into the e
* style (%#g of 999999.5 is "1.e+06", not C's "1.00000e+06"), so a build
* over glibc writes what %#e does there, which C says is the same.
*   Reading: random decimal texts of 1 to 40 digits and exponents from -350
* to 310; every case's exact halfway point between two neighbouring doubles,
* written whole (up to 768 digits), which must round to the even one; the
* same nudged up by a digit past the 800th, which must round up; and the
* edges of overflow and underflow, with errno.
*   strtof and strtold the same way, a float's and binary128's halfway points
* among them, nudged past their readers' rooms (800 and 11,600 digits); and
* printf's long double, through %Le, %Lf, %Lg and %La, which the native build
* writes with glibc's strfromf128 where its long double is not binary128.
*   A long double's comparisons and conversions to and from a double and a
* float, which wasm32 gets from the library's helpers: random values, NaNs,
* infinities, zeros, and values near a double's and a float's edges.
* wasm32's long double is binary128; where the native one is not, the native
* build reads binary128 with glibc's strtof128.
*   fmod: random pairs, often of near exponents, and its domain errors.
*   Each kind prints its first cases whole, then a hash of every block of
* 10,000. D_WASM_CHECK_REALS sets how many cases a kind runs (default
* 100,000).
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/wasm/c/check/real_transcript.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.26
*******************************************************************************/

// glibc's strtof128 and _Float128, where the native long double is not
// binary128
#define __STDC_WANT_IEC_60559_TYPES_EXT__ 1

#include <errno.h>   // errno, EDOM, ERANGE
#include <float.h>   // LDBL_MANT_DIG
#include <math.h>    // fmod
#include <stddef.h>  // size_t
#include <stdint.h>  // uint64_t, uint32_t
#include <stdio.h>   // printf, snprintf
#include <stdlib.h>  // strtof, strtod, strtold, strtof128, getenv, strtol
#include <string.h>  // memcpy, strchr, strlen


// dj_check_quad, D_CHECK_STRTOQ
//   type and reader of binary128: long double and strtold where long double
// is it, as on wasm32; elsewhere glibc's _Float128 and strtof128.
#if (LDBL_MANT_DIG == 113)
    typedef long double dj_check_quad;
    #define D_CHECK_STRTOQ strtold
#else
    typedef _Float128 dj_check_quad;
    #define D_CHECK_STRTOQ strtof128
#endif

// D_CHECK_REAL_BLOCK
//   constant: the cases in each block of the transcript.
#define D_CHECK_REAL_BLOCK 10000

// D_CHECK_REAL_SHOWN
//   constant: the cases of each kind printed in full; the rest are hashed.
#define D_CHECK_REAL_SHOWN 6

static uint64_t g_state = 0x9e3779b97f4a7c15ull;

// xorshift64*: the same numbers in both builds
static
uint64_t
d_check_real_next(void)
{
    g_state ^= g_state >> 12;
    g_state ^= g_state << 25;
    g_state ^= g_state >> 27;

    return g_state * 0x2545f4914f6cdd1dull;
}

/**
 * @brief A random number below a bound.
 *
 * @param[in] _n  the bound.
 * @return the number, from d_check_real_next.
 */
static
uint64_t
d_check_real_below(
    uint64_t _n
)
{
    return d_check_real_next() % _n;
}

/**
 * @brief A double from its bits.
 *
 * @param[in] _bits  the bits.
 * @return the double.
 */
static
double
d_check_real_from_bits(
    uint64_t _bits
)
{
    double x = 0.0;

    memcpy(&x,
           &_bits,
           sizeof(x));

    return x;
}

/**
 * @brief FNV-1a, 64 bits, over a text.
 *
 * @param[in] _hash  the hash so far.
 * @param[in] _text  the text.
 * @return the hash with the text folded in.
 */
static
uint64_t
d_check_real_hash(
    uint64_t    _hash,
    const char* _text
)
{
    for (; *_text != '\0'; ++_text)
    {
        _hash ^= (unsigned char)*_text;
        _hash *= 0x100000001b3ull;
    }

    return _hash;
}

// a kind's running count and hash, printed a block at a time
struct dj_check_real_kind
{
    const char* name;
    long        count;
    uint64_t    hash;
};

/**
 * @brief Records one case's line: printed while few are shown, and hashed.
 *
 * @param[in,out] _kind  the kind of case: its name, count and hash.
 * @param[in]     _line  the line.
 */
static
void
d_check_real_record(
    struct dj_check_real_kind* _kind,
    const char*                _line
)
{
    if (_kind->count < D_CHECK_REAL_SHOWN)
    {
        printf("%s: %s\n",
               _kind->name,
               _line);
    }

    _kind->hash = d_check_real_hash(_kind->hash,
                                    _line);
    ++_kind->count;

    if ((_kind->count % D_CHECK_REAL_BLOCK) == 0)
    {
        printf("%s %ld: %016llx\n", _kind->name, _kind->count,
               (unsigned long long)_kind->hash);
    }

    return;
}

#if defined(__GLIBC__)

/**
 * @brief Writes %#g's text again as C has it, where it is in the e style: the
 *        digits, and every zero, that %#e writes of one fewer place.
 *
 * @note glibc 2.39 leaves the zeros out where rounding carries a number of
 *       all nines into that style: "1.e+06" for 999999.5.
 *
 * @param[in,out] _text      what %#g wrote.
 * @param[in]     _capacity  _text's size in bytes.
 * @param[in]     _conv      'g' or 'G'.
 * @param[in]     _p         the precision.
 * @param[in]     _x         the double.
 */
static
void
d_check_real_alternate(
    char*  _text,
    size_t _capacity,
    char   _conv,
    int    _p,
    double _x
)
{
    char      text[64];
    const int digits = (_p == 0) ? 1 : _p;

    snprintf(text,
             sizeof(text),
             (_conv == 'G') ? "%#.*E" : "%#.*e",
             digits - 1,
             _x);

    const char* mark = strchr(text,
                              (_conv == 'G') ? 'E' : 'e');

    // no exponent: an infinity or a NaN
    if (mark == NULL)
    {
        return;
    }

    const long exponent = strtol(mark + 1,
                                 NULL,
                                 10);

    // the e style, by the exponent after rounding
    if ( (exponent < -4) ||
         (exponent >= digits) )
    {
        snprintf(_text,
                 _capacity,
                 "%s",
                 text);
    }

    return;
}

#endif  // __GLIBC__

/**
 * @brief Records one double through each conversion, at precisions drawn for
 *        it.
 *
 * @param[in,out] _kind  the kind of case: its name, count and hash.
 * @param[in]     _x     the double.
 *
 * One double through each conversion, at precisions drawn for it.
 */
static
void
d_check_real_print(
    struct dj_check_real_kind* _kind,
    double                     _x
)
{
    static const char conversions[] = "efgGaE";
    char              format[16];
    char              text[1200];
    char              line[1400];
    const char        conv = conversions[d_check_real_below(6)];
    const int         p    = (conv == 'a') ? (int)d_check_real_below(16)
                                           : (int)d_check_real_below(26);
    const int         alt  = d_check_real_below(4) == 0;

    snprintf(format,
             sizeof(format),
             "%%%s.%d%c",
             alt ? "#" : "",
             p,
             conv);
    snprintf(text,
             sizeof(text),
             format,
             _x);

#if defined(__GLIBC__)
    // %#g as C has it
    if ( (alt) &&
         ( (conv == 'g') ||
           (conv == 'G') ) )
    {
        d_check_real_alternate(text,
                               sizeof(text),
                               conv,
                               p,
                               _x);
    }
#endif  // __GLIBC__

    snprintf(line,
             sizeof(line),
             "%s %s|%a",
             format,
             text,
             _x);
    d_check_real_record(_kind,
                        line);

    // and with no precision
    snprintf(format,
             sizeof(format),
             "%%%c",
             conv);
    snprintf(text,
             sizeof(text),
             format,
             _x);
    snprintf(line,
             sizeof(line),
             "%s %s|%a",
             format,
             text,
             _x);
    d_check_real_record(_kind,
                        line);

    return;
}

/**
 * @brief The printing cases.
 *
 * @param[in] _cases  how many random cases.
 */
static
void
d_check_real_printing(
    long _cases
)
{
    struct dj_check_real_kind random = { "print bits", 0,
                                         0xcbf29ce484222325ull };
    struct dj_check_real_kind few    = { "print few bits", 0,
                                         0xcbf29ce484222325ull };
    struct dj_check_real_kind edges  = { "print edges", 0,
                                         0xcbf29ce484222325ull };

    printf("== printing\n");

    for (long i = 0; i < _cases; ++i)
    {
        uint64_t bits = d_check_real_next();

        // every finite exponent
        if (((bits >> 52) & 0x7ffu) == 0x7ffu)
        {
            bits ^= (uint64_t)1 << 62;
        }

        d_check_real_print(&random,
                           d_check_real_from_bits(bits));
    }

    for (long i = 0; i < _cases; ++i)
    {
        // a few bits, scaled by a power of two: digits that end soon
        const double m = (double)(d_check_real_below(1u << 20) + 1u);
        int          e = (int)d_check_real_below(80) - 40;
        double       x = m;

        for (; e > 0; --e)
        {
            x *= 2.0;
        }

        for (; e < 0; ++e)
        {
            x /= 2.0;
        }

        d_check_real_print(&few,
                           (d_check_real_below(2) == 0) ? x : -x);
    }

    const uint64_t edge_bits[] = {
        0x0000000000000001ull, 0x000fffffffffffffull, 0x0010000000000000ull,
        0x7fefffffffffffffull, 0x3ff0000000000000ull, 0x3fe0000000000000ull,
        0x0000000000000000ull, 0x8000000000000000ull, 0x3fb999999999999aull,
        0x7ff0000000000000ull, 0xfff0000000000000ull, 0x7ff8000000000000ull
    };
    const double tens[] = { 1e0, 1e1, 1e15, 1e16, 1e17, 1e22, 1e23, 1e-1,
                            1e-5, 1e-300, 1e300, 9.5, 0.95, 0.095, 999999.5,
                            9999999.5, 0.00001, 0.0001, 123456789012345678.0 };

    for (size_t i = 0; i < sizeof(edge_bits) / sizeof(edge_bits[0]); ++i)
    {
        for (int k = 0; k < 40; ++k)
        {
            d_check_real_print(&edges,
                               d_check_real_from_bits(edge_bits[i]));
        }
    }

    for (size_t i = 0; i < sizeof(tens) / sizeof(tens[0]); ++i)
    {
        for (int k = 0; k < 40; ++k)
        {
            d_check_real_print(&edges,
                               tens[i]);
        }
    }

    printf("%s %ld: %016llx\n%s %ld: %016llx\n%s %ld: %016llx\n",
           random.name, random.count, (unsigned long long)random.hash,
           few.name, few.count, (unsigned long long)few.hash, edges.name,
           edges.count, (unsigned long long)edges.hash);

    return;
}

/**
 * @brief Records one text read, with what strtod gives: its bits, where it
 *        stopped, ERANGE.
 *
 * @param[in,out] _kind  the kind of case: its name, count and hash.
 * @param[in]     _text  the text.
 *
 * One text read, with what strtod gives: its bits, where it stopped, ERANGE.
 */
static
void
d_check_real_read(
    struct dj_check_real_kind* _kind,
    const char*                _text
)
{
    char*        end  = NULL;
    uint64_t     bits = 0u;
    char         line[160];
    const size_t n    = strlen(_text);

    errno = 0;

    const double x     = strtod(_text,
                                &end);
    const int    range = errno == ERANGE;

    memcpy(&bits,
           &x,
           sizeof(bits));

    // a long text by its length and its ends
    snprintf(line, sizeof(line), "%.*s%s%s %016llx %ld %d",
             (n > 40u) ? 20 : (int)n, _text, (n > 40u) ? "..." : "",
             (n > 40u) ? _text + n - 17 : "", (unsigned long long)bits,
             (long)(end - _text), range);
    d_check_real_record(_kind,
                        line);

    return;
}

/**
 * @brief Writes the exact halfway point between a double and the next one up.
 *
 * @param[in]  _bits   the double's bits.
 * @param[in]  _nudge  nonzero to put the text just above the half.
 * @param[out] _text   receives the text.
 * @param[in]  _size   its size in bytes.
 *
 * The exact halfway point between the double of _bits and the next one up,
 * written whole into _text: (2m + 1) * 2^(e - 1), for the double m * 2^e, as
 * its digits, times 5^(1 - e) when e < 1, then e-(1 - e). _nudge appends
 * "000...0001" past the 800th digit, just above the half.
 */
static
void
d_check_real_halfway(
    uint64_t _bits,
    int      _nudge,
    char*    _text,
    size_t   _size
)
{
    const int field = (int)((_bits >> 52) & 0x7ffu);
    uint64_t  m     = _bits & (((uint64_t)1 << 52) - 1u);
    int       e     = (field == 0) ? -1074 : field - 1075;
    uint32_t  limbs[100];  // base 10^9, least first
    int       count = 0;
    int       k     = 0;
    size_t    at    = 0u;

    m     = (field == 0) ? m : (m | ((uint64_t)1 << 52));
    m     = 2u * m + 1u;
    e    -= 1;

    for (; m > 0u; m /= 1000000000u)
    {
        limbs[count++] = (uint32_t)(m % 1000000000u);
    }

    // times 2^e for e >= 0, or 5^-e for e < 0 (and then times 10^e)
    k = (e < 0) ? -e : e;

    while (k > 0)
    {
        const int      step = (k > 13) ? 13 : k;
        uint64_t       by   = 1u;
        uint64_t       carry = 0u;

        for (int i = 0; i < step; ++i)
        {
            by *= (e < 0) ? 5u : 2u;
        }

        for (int i = 0; i < count; ++i)
        {
            const uint64_t v = (uint64_t)limbs[i] * by + carry;

            limbs[i] = (uint32_t)(v % 1000000000u);
            carry    = v / 1000000000u;
        }

        for (; carry > 0u; carry /= 1000000000u)
        {
            limbs[count++] = (uint32_t)(carry % 1000000000u);
        }

        k -= step;
    }

    at = (size_t)snprintf(_text,
                          _size,
                          "%u",
                          limbs[count - 1]);

    for (int i = count - 2; i >= 0; --i)
    {
        at += (size_t)snprintf(_text + at,
                               _size - at,
                               "%09u",
                               limbs[i]);
    }

    // the point's place: the digits are the value's times 10^-exp10
    int exp10 = (e < 0) ? e : 0;

    if (_nudge)
    {
        const size_t before = at;

        while (at < 900u)
        {
            _text[at++] = '0';
        }

        _text[at++]  = '1';
        exp10       -= (int)(at - before);
    }

    if ( _nudge ||
         (exp10 != 0) )
    {
        snprintf(_text + at,
                 _size - at,
                 "e%d",
                 exp10);
    }

    return;
}

/**
 * @brief The reading cases.
 *
 * @param[in] _cases  how many random cases.
 */
static
void
d_check_real_reading(
    long _cases
)
{
    struct dj_check_real_kind random  = { "read random", 0,
                                          0xcbf29ce484222325ull };
    struct dj_check_real_kind halfway = { "read halfway", 0,
                                          0xcbf29ce484222325ull };
    struct dj_check_real_kind nudged  = { "read past halfway", 0,
                                          0xcbf29ce484222325ull };
    struct dj_check_real_kind edges   = { "read edges", 0,
                                          0xcbf29ce484222325ull };
    static char               text[2000];

    printf("== reading\n");

    for (long i = 0; i < _cases; ++i)
    {
        const int digits = 1 + (int)d_check_real_below(40);
        const int point  = (int)d_check_real_below((uint64_t)digits + 1u);
        size_t    at     = 0u;

        if (d_check_real_below(2) == 0)
        {
            text[at++] = '-';
        }

        for (int d = 0; d < digits; ++d)
        {
            if (d == point)
            {
                text[at++] = '.';
            }

            text[at++] = (char)('0' + d_check_real_below(10));
        }

        snprintf(text + at, sizeof(text) - at, "e%d",
                 (int)d_check_real_below(661) - 350);
        d_check_real_read(&random,
                          text);
    }

    for (long i = 0; i < _cases / 4; ++i)
    {
        uint64_t bits = d_check_real_next() & 0x7fffffffffffffffull;

        // the greatest double has no neighbour above
        if ((bits >> 52) >= 0x7feu)
        {
            bits &= 0x3fffffffffffffffull;
        }

        d_check_real_halfway(bits,
                             0,
                             text,
                             sizeof(text));
        d_check_real_read(&halfway,
                          text);
        d_check_real_halfway(bits,
                             1,
                             text,
                             sizeof(text));
        d_check_real_read(&nudged,
                          text);
    }

    const char* edge_texts[] = {
        "1.7976931348623157e308", "1.7976931348623158e308",
        "1.7976931348623159e308", "1e309", "-1e309", "2.4703282292062327e-324",
        "2.4703282292062328e-324", "4.9406564584124654e-324", "1e-400",
        "2.2250738585072011e-308", "2.2250738585072012e-308",
        "2.2250738585072013e-308", "2.2250738585072014e-308",
        "0x1.fffffffffffffp-1023", "0x1.fffffffffffff8p-1023", "0x1p-1074",
        "0x1p-1075", "0x1.8p-1075",
        "0x1.fffffffffffff8p1023", "0x1.fffffffffffff7ffffp1023",
        "0X1.ABCDEFp-3", "0x.8", "0x", "0x.p1", "1e", "1e+", ".e1", "-.5e-1",
        "  +12.5e+2x", "infinity", "-INF", "infx", "nan", "-nan", "nan(abc)",
        "nan(", "", "-", "+.", "0.000000000000000000000000000001e30",
        "123456789012345678901234567890", "9007199254740993",
        "9007199254740992.5", "9007199254740993.0000000000000000001",
        "1e23", "8.98846567431158e307", "4.9e-324", "5e-324",
        "1.00000000000000011102230246251565404236316680908203125",
        "1.00000000000000011102230246251565404236316680908203124",
        "1.00000000000000011102230246251565404236316680908203126"
    };

    for (size_t i = 0; i < sizeof(edge_texts) / sizeof(edge_texts[0]); ++i)
    {
        d_check_real_read(&edges,
                          edge_texts[i]);
    }

    printf("%s %ld: %016llx\n%s %ld: %016llx\n%s %ld: %016llx\n"
           "%s %ld: %016llx\n",
           random.name, random.count, (unsigned long long)random.hash,
           halfway.name, halfway.count, (unsigned long long)halfway.hash,
           nudged.name, nudged.count, (unsigned long long)nudged.hash,
           edges.name, edges.count, (unsigned long long)edges.hash);

    return;
}

/**
 * @brief Writes the exact halfway point between a value of a format and the
 *        next one up, from its significand and power of two.
 *
 * @param[in]  _hi     the significand's high 64 bits.
 * @param[in]  _lo     its low 64 bits; the significand is below 2^127.
 * @param[in]  _e      the power of two: the value is m * 2^_e.
 * @param[in]  _nudge  0, or the length past which "000...0001" puts the text
 *                     just above the half.
 * @param[out] _text   receives the text.
 * @param[in]  _size   its size in bytes.
 *
 * As d_check_real_halfway, for a significand of up to 127 bits: (2m + 1) *
 * 2^(e - 1), as its digits, times 5^(1 - e) when e < 1, then e-(1 - e).
 */
static
void
d_check_real_halfway_wide(
    uint64_t _hi,
    uint64_t _lo,
    int      _e,
    size_t   _nudge,
    char*    _text,
    size_t   _size
)
{
    static uint32_t limbs[1400];  // base 10^9, least first
    int             count = 0;
    int             k     = 0;
    size_t          at    = 0u;
    int             e     = _e - 1;

    // 2m + 1, in eight pieces of 16 bits from the top
    const uint64_t hi = (_hi << 1) | (_lo >> 63);
    const uint64_t lo = (_lo << 1) | 1u;

    for (int piece = 7; piece >= 0; --piece)
    {
        const uint64_t chunk = (piece >= 4) ? (hi >> (16 * (piece - 4))) &
                                                  0xffffu
                                            : (lo >> (16 * piece)) & 0xffffu;
        uint64_t       carry = chunk;

        for (int i = 0; i < count; ++i)
        {
            const uint64_t v = (uint64_t)limbs[i] * 65536u + carry;

            limbs[i] = (uint32_t)(v % 1000000000u);
            carry    = v / 1000000000u;
        }

        for (; carry > 0u; carry /= 1000000000u)
        {
            limbs[count++] = (uint32_t)(carry % 1000000000u);
        }
    }

    // times 2^e for e >= 0, or 5^-e for e < 0 (and then times 10^e)
    k = (e < 0) ? -e : e;

    while (k > 0)
    {
        const int step  = (k > 13) ? 13 : k;
        uint64_t  by    = 1u;
        uint64_t  carry = 0u;

        for (int i = 0; i < step; ++i)
        {
            by *= (e < 0) ? 5u : 2u;
        }

        for (int i = 0; i < count; ++i)
        {
            const uint64_t v = (uint64_t)limbs[i] * by + carry;

            limbs[i] = (uint32_t)(v % 1000000000u);
            carry    = v / 1000000000u;
        }

        for (; carry > 0u; carry /= 1000000000u)
        {
            limbs[count++] = (uint32_t)(carry % 1000000000u);
        }

        k -= step;
    }

    at = (size_t)snprintf(_text,
                          _size,
                          "%u",
                          limbs[count - 1]);

    for (int i = count - 2; i >= 0; --i)
    {
        at += (size_t)snprintf(_text + at,
                               _size - at,
                               "%09u",
                               limbs[i]);
    }

    // the point's place: the digits are the value's times 10^-exp10
    int exp10 = (e < 0) ? e : 0;

    if (_nudge > 0u)
    {
        const size_t before = at;

        while (at < _nudge)
        {
            _text[at++] = '0';
        }

        _text[at++]  = '1';
        exp10       -= (int)(at - before);
    }

    if ( (_nudge > 0u) ||
         (exp10 != 0) )
    {
        snprintf(_text + at,
                 _size - at,
                 "e%d",
                 exp10);
    }

    return;
}

/**
 * @brief Records one text read by strtof: its bits, where it stopped, ERANGE.
 *
 * @param[in,out] _kind  the kind of case: its name, count and hash.
 * @param[in]     _text  the text.
 */
static
void
d_check_real_read_float(
    struct dj_check_real_kind* _kind,
    const char*                _text
)
{
    char*        end  = NULL;
    uint32_t     bits = 0u;
    char         line[160];
    const size_t n    = strlen(_text);

    errno = 0;

    const float x     = strtof(_text,
                               &end);
    const int   range = errno == ERANGE;

    memcpy(&bits,
           &x,
           sizeof(bits));

    // a long text by its length and its ends
    snprintf(line, sizeof(line), "%.*s%s%s %08lx %ld %d",
             (n > 40u) ? 20 : (int)n, _text, (n > 40u) ? "..." : "",
             (n > 40u) ? _text + n - 17 : "", (unsigned long)bits,
             (long)(end - _text), range);
    d_check_real_record(_kind,
                        line);

    return;
}

/**
 * @brief Records one text read into binary128, by the wasm build's strtold
 *        and by the native build's glibc: its bits, where it stopped, ERANGE.
 *
 * @param[in,out] _kind  the kind of case: its name, count and hash.
 * @param[in]     _text  the text.
 */
static
void
d_check_real_read_quad(
    struct dj_check_real_kind* _kind,
    const char*                _text
)
{
    char*        end      = NULL;
    uint64_t     halves[2] = {0u, 0u};  // low first, as both builds lay it
    char         line[200];
    const size_t n        = strlen(_text);

    errno = 0;

    const dj_check_quad x     = D_CHECK_STRTOQ(_text,
                                               &end);
    const int           range = errno == ERANGE;

    memcpy(halves,
           &x,
           sizeof(halves));

    // a long text by its length and its ends
    snprintf(line, sizeof(line), "%.*s%s%s %016llx%016llx %ld %d",
             (n > 40u) ? 20 : (int)n, _text, (n > 40u) ? "..." : "",
             (n > 40u) ? _text + n - 17 : "", (unsigned long long)halves[1],
             (unsigned long long)halves[0], (long)(end - _text), range);
    d_check_real_record(_kind,
                        line);

    return;
}

/**
 * @brief Writes a random decimal text: a sign drawn, 1 to 40 digits, a point
 *        among them, and an exponent from _least to _most.
 *
 * @param[out] _text   receives the text.
 * @param[in]  _size   its size in bytes.
 * @param[in]  _least  the least exponent.
 * @param[in]  _most   the greatest exponent.
 */
static
void
d_check_real_random_text(
    char*  _text,
    size_t _size,
    int    _least,
    int    _most
)
{
    const int digits = 1 + (int)d_check_real_below(40);
    const int point  = (int)d_check_real_below((uint64_t)digits + 1u);
    size_t    at     = 0u;

    if (d_check_real_below(2) == 0)
    {
        _text[at++] = '-';
    }

    for (int d = 0; d < digits; ++d)
    {
        if (d == point)
        {
            _text[at++] = '.';
        }

        _text[at++] = (char)('0' + d_check_real_below(10));
    }

    snprintf(_text + at, _size - at, "e%d",
             (int)d_check_real_below((uint64_t)(_most - _least + 1)) + _least);

    return;
}

/**
 * @brief The reading cases of strtof and strtold.
 *
 * @param[in] _cases  how many random cases.
 *
 * As d_check_real_reading's, for a float and for binary128: random texts;
 * every case's exact halfway point between two neighbours, written whole,
 * which must round to the even one, and the same nudged up by a digit past
 * the reader's room, which must round up; and the edges, with errno. A
 * binary128 halfway point runs to 11,564 digits, so its cases are fewer.
 */
static
void
d_check_real_reading_narrow_and_wide(
    long _cases
)
{
    struct dj_check_real_kind f_random  = { "strtof random", 0,
                                            0xcbf29ce484222325ull };
    struct dj_check_real_kind f_halfway = { "strtof halfway", 0,
                                            0xcbf29ce484222325ull };
    struct dj_check_real_kind f_nudged  = { "strtof past halfway", 0,
                                            0xcbf29ce484222325ull };
    struct dj_check_real_kind f_edges   = { "strtof edges", 0,
                                            0xcbf29ce484222325ull };
    struct dj_check_real_kind q_random  = { "strtold random", 0,
                                            0xcbf29ce484222325ull };
    struct dj_check_real_kind q_halfway = { "strtold halfway", 0,
                                            0xcbf29ce484222325ull };
    struct dj_check_real_kind q_nudged  = { "strtold past halfway", 0,
                                            0xcbf29ce484222325ull };
    struct dj_check_real_kind q_edges   = { "strtold edges", 0,
                                            0xcbf29ce484222325ull };
    static char               text[12000];

    printf("== reading a float and a long double\n");

    for (long i = 0; i < _cases; ++i)
    {
        d_check_real_random_text(text,
                                 sizeof(text),
                                 -50,
                                 40);
        d_check_real_read_float(&f_random,
                                text);
    }

    for (long i = 0; i < _cases / 4; ++i)
    {
        uint32_t bits = (uint32_t)d_check_real_next() & 0x7fffffffu;

        // the greatest float has no neighbour above
        if ((bits >> 23) >= 0xfeu)
        {
            bits &= 0x3fffffffu;
        }

        const int      field = (int)(bits >> 23);
        const uint64_t frac  = bits & 0x7fffffu;
        const uint64_t m     = (field == 0) ? frac : (frac | 0x800000u);
        const int      e     = (field == 0) ? -149 : field - 150;

        d_check_real_halfway_wide(0u,
                                  m,
                                  e,
                                  0u,
                                  text,
                                  sizeof(text));
        d_check_real_read_float(&f_halfway,
                                text);
        d_check_real_halfway_wide(0u,
                                  m,
                                  e,
                                  900u,
                                  text,
                                  sizeof(text));
        d_check_real_read_float(&f_nudged,
                                text);
    }

    const char* f_texts[] = {
        "3.4028234663852886e38", "3.4028235677973366e38",
        "3.4028235677973367e38", "1e39", "-1e39", "1.4012984643248171e-45",
        "7.006492321624085e-46", "7.0064923216240862e-46", "1e-50",
        "1.1754942e-38", "1.17549429e-38", "1.17549434e-38",
        "1.17549435e-38", "0x1p-149", "0x1p-150", "0x1.8p-150",
        "0x1.fffffcp-127", "0x1.fffffep-127", "0x1.ffffffp-127",
        "0x1.fffffep127", "0x1.ffffffp127", "0x1.fffffefffffffp127",
        "16777217", "16777216.5", "16777217.000000000000000000001", "0.1",
        "-0", "0x1.ABCDEFp-3", "0x", "1e", "  +12.5e+2x", "infinity", "-INF",
        "nan", "nan(abc)", "", "-", ".e1"
    };

    for (size_t i = 0; i < sizeof(f_texts) / sizeof(f_texts[0]); ++i)
    {
        d_check_real_read_float(&f_edges,
                                f_texts[i]);
    }

    for (long i = 0; i < _cases / 10; ++i)
    {
        d_check_real_random_text(text,
                                 sizeof(text),
                                 -4970,
                                 4935);
        d_check_real_read_quad(&q_random,
                               text);
    }

    for (long i = 0; i < _cases / 400; ++i)
    {
        uint64_t hi = d_check_real_next() & 0x7fffffffffffffffull;
        uint64_t lo = d_check_real_next();

        // the greatest long double has no neighbour above
        if ((hi >> 48) >= 0x7ffeu)
        {
            hi &= 0x3fffffffffffffffull;
        }

        const int      field = (int)(hi >> 48);
        const uint64_t top   = hi & 0xffffffffffffull;
        const uint64_t m_hi  = (field == 0) ? top
                                            : (top | 0x1000000000000ull);
        const int      e     = (field == 0) ? -16494 : field - 16495;

        d_check_real_halfway_wide(m_hi,
                                  lo,
                                  e,
                                  0u,
                                  text,
                                  sizeof(text));
        d_check_real_read_quad(&q_halfway,
                               text);
        d_check_real_halfway_wide(m_hi,
                                  lo,
                                  e,
                                  11700u,
                                  text,
                                  sizeof(text));
        d_check_real_read_quad(&q_nudged,
                               text);
    }

    const char* q_texts[] = {
        "1.18973149535723176508575932662800702e4932",
        "1.18973149535723176508575932662800707e4932",
        "1.18973149535723176508575932662800708e4932", "1e4933", "-1e4933",
        "6.47517511943802511092443895822764655e-4966",
        "3.23758755971901255546221947911382327e-4966",
        "3.23758755971901255546221947911382328e-4966", "1e-4970",
        "3.36210314311209350626267781732175260e-4932",
        "3.36210314311209350626267781732175259e-4932",
        "3.3621031431120935062626778173217520e-4932", "0x1p-16494",
        "0x1p-16495", "0x1.8p-16495",
        "0x1.fffffffffffffffffffffffffffep-16383",
        "0x1.ffffffffffffffffffffffffffffp-16383",
        "0x1.ffffffffffffffffffffffffffff8p-16383",
        "0x1.ffffffffffffffffffffffffffffp16383",
        "0x1.ffffffffffffffffffffffffffff8p16383",
        "0x1.ffffffffffffffffffffffffffff7fffp16383",
        "10384593717069655257060992658440193",
        "10384593717069655257060992658440192.5",
        "10384593717069655257060992658440193.000000000000000000000001",
        "0.1", "1e4000", "1e-4000", "-0", "0x1.ABCDEFp-3", "0x", "1e",
        "  +12.5e+2x", "infinity", "-INF", "nan", "nan(abc)", "", "-",
        ".e1"
    };

    for (size_t i = 0; i < sizeof(q_texts) / sizeof(q_texts[0]); ++i)
    {
        d_check_real_read_quad(&q_edges,
                               q_texts[i]);
    }

    printf("%s %ld: %016llx\n%s %ld: %016llx\n%s %ld: %016llx\n"
           "%s %ld: %016llx\n",
           f_random.name, f_random.count, (unsigned long long)f_random.hash,
           f_halfway.name, f_halfway.count,
           (unsigned long long)f_halfway.hash, f_nudged.name,
           f_nudged.count, (unsigned long long)f_nudged.hash, f_edges.name,
           f_edges.count, (unsigned long long)f_edges.hash);
    printf("%s %ld: %016llx\n%s %ld: %016llx\n%s %ld: %016llx\n"
           "%s %ld: %016llx\n",
           q_random.name, q_random.count, (unsigned long long)q_random.hash,
           q_halfway.name, q_halfway.count,
           (unsigned long long)q_halfway.hash, q_nudged.name,
           q_nudged.count, (unsigned long long)q_nudged.hash, q_edges.name,
           q_edges.count, (unsigned long long)q_edges.hash);

    return;
}

/**
 * @brief Writes a binary128 value through one conversion: the wasm build's
 *        snprintf with L, or, where the native long double is not binary128,
 *        glibc's strfromf128.
 *
 * @param[out] _out        receives the text.
 * @param[in]  _size       its size in bytes.
 * @param[in]  _conv       the conversion: e, f, g or a.
 * @param[in]  _precision  the precision; negative for none.
 * @param[in]  _x          the value.
 * @return what snprintf returns.
 */
static
int
d_check_real_format_quad(
    char*         _out,
    size_t        _size,
    char          _conv,
    int           _precision,
    dj_check_quad _x
)
{
    char format[16];  // filled before it is read

#if (LDBL_MANT_DIG == 113)
    if (_precision < 0)
    {
        snprintf(format, sizeof(format), "%%L%c", _conv);

        return snprintf(_out, _size, format, _x);
    }

    snprintf(format, sizeof(format), "%%.%dL%c", _precision, _conv);

    return snprintf(_out, _size, format, _x);
#else
    if (_precision < 0)
    {
        snprintf(format, sizeof(format), "%%%c", _conv);
    }
    else
    {
        snprintf(format, sizeof(format), "%%.%d%c", _precision, _conv);
    }

    return strfromf128(_out, _size, format, _x);
#endif
}

/**
 * @brief Records one binary128 value through each conversion, at precisions
 *        drawn for it.
 *
 * @param[in,out] _kind  the kind of case: its name, count and hash.
 * @param[in]     _hi    the high half of its bits.
 * @param[in]     _lo    the low half.
 */
static
void
d_check_real_print_quad(
    struct dj_check_real_kind* _kind,
    uint64_t                   _hi,
    uint64_t                   _lo
)
{
    static const char conversions[] = "efga";
    static char       text[12000];
    static char       line[12100];
    const uint64_t    halves[2]     = {_lo, _hi};  // low first in both builds
    dj_check_quad     x;  // filled before it is read

    memcpy(&x,
           halves,
           sizeof(x));

    for (int c = 0; c < 4; ++c)
    {
        // no precision a time in five; else 0 to 40
        const int precision = (d_check_real_below(5) == 0)
                                  ? -1
                                  : (int)d_check_real_below(41);
        const int written   = d_check_real_format_quad(text,
                                                       sizeof(text),
                                                       conversions[c],
                                                       precision,
                                                       x);

        snprintf(line, sizeof(line), "%c %d %d|%s|%016llx%016llx",
                 conversions[c], precision, written, text,
                 (unsigned long long)_hi, (unsigned long long)_lo);
        d_check_real_record(_kind,
                            line);
    }

    return;
}

/**
 * @brief The printing cases of a long double: random binary128 bits, values
 *        with few bits, and the edges, each through %Le, %Lf, %Lg and %La.
 *
 * @param[in] _cases  how many random cases, of which a 400th are run: a
 *                    long double's digits run to 11,530.
 */
static
void
d_check_real_printing_wide(
    long _cases
)
{
    struct dj_check_real_kind random = { "print long random", 0,
                                         0xcbf29ce484222325ull };
    struct dj_check_real_kind few    = { "print long few bits", 0,
                                         0xcbf29ce484222325ull };
    struct dj_check_real_kind edges  = { "print long edges", 0,
                                         0xcbf29ce484222325ull };

    printf("== printing a long double\n");

    for (long i = 0; i < _cases / 400; ++i)
    {
        uint64_t hi = d_check_real_next();
        uint64_t lo = d_check_real_next();

        // finite: an exponent field of every bit set is infinity or NaN
        if (((hi >> 48) & 0x7fffu) == 0x7fffu)
        {
            hi ^= (uint64_t)1 << 62;
        }

        d_check_real_print_quad(&random,
                                hi,
                                lo);
    }

    for (long i = 0; i < _cases / 400; ++i)
    {
        // a few bits, near 1, so that a precision often cuts at an exact half
        const uint64_t field = 16383u - 40u + d_check_real_below(80);
        const uint64_t top   = d_check_real_next() &
                               ((uint64_t)0xffff << 32);

        d_check_real_print_quad(&few,
                                (d_check_real_below(2) << 63) |
                                    (field << 48) | (top >> 16),
                                0u);
    }

    // 0, the least subnormal, the greatest subnormal, the least normal, 1, the
    // greatest value, -0, infinity, NaN
    const uint64_t edge_bits[][2] = {
        { 0u, 0u }, { 0u, 1u },
        { 0x0000ffffffffffffull, 0xffffffffffffffffull },
        { 0x0001000000000000ull, 0u }, { 0x3fff000000000000ull, 0u },
        { 0x7ffeffffffffffffull, 0xffffffffffffffffull },
        { 0x8000000000000000ull, 0u }, { 0x7fff000000000000ull, 0u },
        { 0x7fff800000000000ull, 0u }, { 0xffff000000000000ull, 0u },
        { 0x3ffb999999999999ull, 0x999999999999999aull }
    };

    for (size_t i = 0; i < sizeof(edge_bits) / sizeof(edge_bits[0]); ++i)
    {
        d_check_real_print_quad(&edges,
                                edge_bits[i][0],
                                edge_bits[i][1]);
    }

    printf("%s %ld: %016llx\n%s %ld: %016llx\n%s %ld: %016llx\n",
           random.name, random.count, (unsigned long long)random.hash,
           few.name, few.count, (unsigned long long)few.hash, edges.name,
           edges.count, (unsigned long long)edges.hash);

    return;
}

/**
 * @brief Draws a binary128 value's bits: random, often a NaN, an infinity, a
 *        zero, or near a double's or a float's edges.
 *
 * @param[out] _halves  receives the bits, low half first.
 */
static
void
d_check_real_draw_quad(
    uint64_t _halves[2]
)
{
    const uint64_t pick = d_check_real_below(10);

    _halves[0] = d_check_real_next();
    _halves[1] = d_check_real_next();

    if (pick == 0u)
    {
        // an infinity, or a NaN
        _halves[1] |= (uint64_t)0x7fff << 48;
        _halves[0]  = (d_check_real_below(2) == 0u) ? 0u : _halves[0];
        _halves[1] &= (_halves[0] == 0u) ? ~(((uint64_t)1 << 48) - 1u)
                                         : ~(uint64_t)0;
    }
    else if (pick == 1u)
    {
        // a zero, signed
        _halves[0]  = 0u;
        _halves[1] &= (uint64_t)1 << 63;
    }
    else if (pick < 6u)
    {
        // an exponent a double's or a float's range ends near
        static const int ends[] = { 1023, -1022, -1074, 127, -126, -149 };
        const int        e      = ends[d_check_real_below(6)] +
                                  (int)d_check_real_below(9) - 4;

        _halves[1] = (_halves[1] & (((uint64_t)1 << 48) - 1u)) |
                     ((uint64_t)(e + 16383) << 48) |
                     (_halves[1] & ((uint64_t)1 << 63));
    }

    return;
}

/**
 * @brief The cases of a long double's comparisons and conversions, which
 *        wasm32 gets from the library's helpers and the native build from
 *        its compiler's.
 *
 * @param[in] _cases  how many random cases.
 *
 * Pairs compared six ways and as unordered; a long double made a double and a
 * float; a double and a float made a long double.
 */
static
void
d_check_real_quad_helpers(
    long _cases
)
{
    struct dj_check_real_kind compare = { "long compare", 0,
                                          0xcbf29ce484222325ull };
    struct dj_check_real_kind narrow  = { "long to double and float", 0,
                                          0xcbf29ce484222325ull };
    struct dj_check_real_kind widen   = { "double and float to long", 0,
                                          0xcbf29ce484222325ull };
    char                      line[200];

    printf("== a long double's helpers\n");

    for (long i = 0; i < _cases; ++i)
    {
        uint64_t      ah[2];  // filled before it is read
        uint64_t      bh[2];  // filled before it is read
        dj_check_quad a;      // filled before it is read
        dj_check_quad b;      // filled before it is read

        d_check_real_draw_quad(ah);

        // often the same, or the same but for the sign or the last bit
        if (d_check_real_below(4) == 0u)
        {
            bh[0] = ah[0] ^ d_check_real_below(2);
            bh[1] = ah[1] ^ (d_check_real_below(2) << 63);
        }
        else
        {
            d_check_real_draw_quad(bh);
        }

        memcpy(&a, ah, sizeof(a));
        memcpy(&b, bh, sizeof(b));
        snprintf(line, sizeof(line),
                 "%016llx%016llx %016llx%016llx %d%d%d%d%d%d%d",
                 (unsigned long long)ah[1], (unsigned long long)ah[0],
                 (unsigned long long)bh[1], (unsigned long long)bh[0],
                 a < b, a <= b, a == b, a != b, a > b, a >= b,
                 (a != a) || (b != b));
        d_check_real_record(&compare,
                            line);

        const double   d  = (double)a;
        const float    f  = (float)a;
        uint64_t       db = 0u;
        uint32_t       fb = 0u;

        memcpy(&db, &d, sizeof(db));
        memcpy(&fb, &f, sizeof(fb));
        snprintf(line, sizeof(line), "%016llx%016llx %016llx %08lx",
                 (unsigned long long)ah[1], (unsigned long long)ah[0],
                 (unsigned long long)db, (unsigned long)fb);
        d_check_real_record(&narrow,
                            line);

        const uint64_t xb = d_check_real_next();
        const uint32_t yb = (uint32_t)d_check_real_next();
        double         x  = 0.0;
        float          y  = 0.0f;
        uint64_t       wx[2];  // filled before it is read
        uint64_t       wy[2];  // filled before it is read

        memcpy(&x, &xb, sizeof(x));
        memcpy(&y, &yb, sizeof(y));

        const dj_check_quad qx = (dj_check_quad)x;
        const dj_check_quad qy = (dj_check_quad)y;

        memcpy(wx, &qx, sizeof(wx));
        memcpy(wy, &qy, sizeof(wy));
        snprintf(line, sizeof(line),
                 "%016llx %016llx%016llx %08lx %016llx%016llx",
                 (unsigned long long)xb, (unsigned long long)wx[1],
                 (unsigned long long)wx[0], (unsigned long)yb,
                 (unsigned long long)wy[1], (unsigned long long)wy[0]);
        d_check_real_record(&widen,
                            line);
    }

    printf("%s %ld: %016llx\n%s %ld: %016llx\n%s %ld: %016llx\n",
           compare.name, compare.count, (unsigned long long)compare.hash,
           narrow.name, narrow.count, (unsigned long long)narrow.hash,
           widen.name, widen.count, (unsigned long long)widen.hash);

    return;
}

/**
 * @brief The fmod cases: random finite pairs, then its domain errors.
 *
 * @param[in] _cases  how many random cases.
 *
 * Fmod over random pairs, finite; then its domain errors.
 */
static
void
d_check_real_remainders(
    long _cases
)
{
    struct dj_check_real_kind pairs = { "fmod", 0, 0xcbf29ce484222325ull };
    char                      line[200];

    printf("== fmod\n");

    for (long i = 0; i < _cases; ++i)
    {
        uint64_t xb = d_check_real_next();
        uint64_t yb = d_check_real_next();

        if (((xb >> 52) & 0x7ffu) == 0x7ffu)
        {
            xb ^= (uint64_t)1 << 62;
        }

        if (((yb >> 52) & 0x7ffu) == 0x7ffu)
        {
            yb ^= (uint64_t)1 << 62;
        }

        // often near each other, so that the quotient is small
        if (d_check_real_below(2) == 0)
        {
            yb = (yb & 0x800fffffffffffffull) |
                 ((xb & 0x7ff0000000000000ull) -
                  ((xb & 0x7ff0000000000000ull) > 0x0050000000000000ull
                       ? d_check_real_below(5) << 52 : 0u));
        }

        const double r  = fmod(d_check_real_from_bits(xb),
                               d_check_real_from_bits(yb));
        uint64_t     rb = 0u;

        memcpy(&rb,
               &r,
               sizeof(rb));
        snprintf(line, sizeof(line), "%016llx %016llx %016llx",
                 (unsigned long long)xb, (unsigned long long)yb,
                 (unsigned long long)rb);
        d_check_real_record(&pairs,
                            line);
    }

    printf("%s %ld: %016llx\n", pairs.name, pairs.count,
           (unsigned long long)pairs.hash);

    const double zero     = 0.0;
    const double infinite = 1.0 / zero;

    double       r        = 0.0;

    // errno read after the call: an argument list's order is the compiler's
    errno = 0;
    r     = fmod(1.0,
                 zero);
    printf("fmod(1, 0) nan %d EDOM %d\n",
           r != r,
           errno == EDOM);
    errno = 0;
    r     = fmod(infinite,
                 1.0);
    printf("fmod(inf, 1) nan %d EDOM %d\n",
           r != r,
           errno == EDOM);
    printf("fmod(5.5, inf) %g fmod(-0, 3) %g fmod(-6, 3) %g\n",
           fmod(5.5,
                infinite), fmod(-0.0,
                                3.0), fmod(-6.0,
                                           3.0));

    return;
}

int
main(void)
{
    const char* given = getenv("D_WASM_CHECK_REALS");
    const long  cases = (given != NULL) ? strtol(given,
                                                 NULL,
                                                 10) : 100000L;

    d_check_real_printing(cases);
    d_check_real_printing_wide(cases);
    d_check_real_reading(cases);
    d_check_real_reading_narrow_and_wide(cases);
    d_check_real_quad_helpers(cases);
    d_check_real_remainders(cases);
    printf("== end\n");

    return 0;
}
