/*******************************************************************************
* djinterp [wasm]                                              real_transcript.c
*
* The reals' transcript: built natively and for wasm32, as libc_transcript.c
* is, and compared byte for byte by libc.sh, so that the library's printf
* and strtod are held to glibc's, which are exact.
*   Printing: doubles of every exponent (random bits), doubles with few bits
* (whose decimal digits end soon, so that a precision often cuts at an exact
* half), and the edges (the least subnormal, the greatest double, powers of
* ten), each through %e, %f, %g, %#g and %a at a precision drawn for it.
*   Reading: random decimal texts of 1 to 40 digits and exponents from -350
* to 310; every case's exact halfway point between two neighbouring doubles,
* written whole (up to 768 digits), which must round to the even one; the
* same nudged up by a digit past the 800th, which must round up; and the
* edges of overflow and underflow, with errno.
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
*                                                            revised: 2026.12.21
*******************************************************************************/

#include <errno.h>   // errno, EDOM, ERANGE
#include <math.h>    // fmod
#include <stddef.h>  // size_t
#include <stdint.h>  // uint64_t, uint32_t
#include <stdio.h>   // printf, snprintf
#include <stdlib.h>  // strtod, getenv, strtol
#include <string.h>  // memcpy, strlen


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
        "2.2250738585072014e-308", "0x1p-1074", "0x1p-1075", "0x1.8p-1075",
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
    d_check_real_reading(cases);
    d_check_real_remainders(cases);
    printf("== end\n");

    return 0;
}
