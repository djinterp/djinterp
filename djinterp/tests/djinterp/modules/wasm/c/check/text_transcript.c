/*******************************************************************************
* djinterp [wasm]                                              text_transcript.c
*
* The real text's transcript: djinterp's text/float_text.c and
* text/text_distance.c, which the option machine reads and writes its reals
* and names its nearest through, built natively and for wasm32 with this
* file and compared byte for byte by libc.sh, so that what a module needs of
* the small library for them, strtof, strtold, printf's long double and
* binary128's helpers, is there and right.
*   Random floats and doubles, written in their shortest text and read back;
* texts read as each type, with their status; long doubles whose shortest
* text is the same at every precision a native long double may have; and the
* distances between names.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/wasm/c/check/text_transcript.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

#include <stddef.h>  // size_t
#include <stdint.h>  // uint64_t, uint32_t
#include <stdio.h>   // printf
#include <string.h>  // memcpy, strlen
#include "../../../../../../inc/djinterp/c/text/float_text.h"
#include "../../../../../../inc/djinterp/c/text/text_distance.h"


// D_CHECK_TEXT_CASES
//   constant: the random floats and doubles each.
#define D_CHECK_TEXT_CASES 20000

static uint64_t g_state = 0x243f6a8885a308d3ull;

// xorshift64*: the same numbers in both builds
static
uint64_t
d_check_text_next(void)
{
    g_state ^= g_state >> 12;
    g_state ^= g_state << 25;
    g_state ^= g_state >> 27;

    return g_state * 0x2545f4914f6cdd1dull;
}

/**
 * @brief Folds a text into a hash.
 *
 * @param[in] _hash  the hash so far.
 * @param[in] _text  the text.
 * @return the hash with the text folded in.
 */
static
uint64_t
d_check_text_hash(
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

/**
 * @brief Random floats and doubles, each written in its shortest text and
 *        read back, a hash of each kind printed.
 */
static
void
d_check_text_round_trips(void)
{
    uint64_t floats  = 0xcbf29ce484222325ull;
    uint64_t doubles = 0xcbf29ce484222325ull;
    char     text[D_FLOAT_TEXT_MAX];
    char     line[D_FLOAT_TEXT_MAX + 64];

    for (int i = 0; i < D_CHECK_TEXT_CASES; ++i)
    {
        const uint32_t fb   = (uint32_t)d_check_text_next();
        const uint64_t db   = d_check_text_next();
        float          f    = 0.0f;
        double         d    = 0.0;
        float          fr   = 0.0f;
        double         dr   = 0.0;
        uint32_t       frb  = 0u;
        uint64_t       drb  = 0u;

        memcpy(&f, &fb, sizeof(f));
        memcpy(&d, &db, sizeof(d));

        const size_t fn = d_float_text_write_float(f,
                                                   0,
                                                   text);
        const int    fs = d_float_text_read_float(text,
                                                  fn,
                                                  &fr);

        memcpy(&frb, &fr, sizeof(frb));
        snprintf(line, sizeof(line), "%08lx %s %d %08lx", (unsigned long)fb,
                 text, fs, (unsigned long)frb);
        floats = d_check_text_hash(floats,
                                   line);

        if (i < 4)
        {
            printf("float: %s\n", line);
        }

        const size_t dn = d_float_text_write_double(d,
                                                    0,
                                                    text);
        const int    ds = d_float_text_read_double(text,
                                                   dn,
                                                   &dr);

        memcpy(&drb, &dr, sizeof(drb));
        snprintf(line, sizeof(line), "%016llx %s %d %016llx",
                 (unsigned long long)db, text, ds, (unsigned long long)drb);
        doubles = d_check_text_hash(doubles,
                                    line);

        if (i < 4)
        {
            printf("double: %s\n", line);
        }
    }

    printf("floats %d: %016llx\ndoubles %d: %016llx\n", D_CHECK_TEXT_CASES,
           (unsigned long long)floats, D_CHECK_TEXT_CASES,
           (unsigned long long)doubles);

    return;
}

/**
 * @brief Texts read as a float, a double and a long double, with each
 *        status; and long doubles written back, chosen so that their shortest
 *        text is the same at a long double's every precision.
 */
static
void
d_check_text_reading(void)
{
    static const char* const texts[] = {
        "0.1", "2.5", "-0", "1e300", "1e39", "1e5000", "-1e5000", "1e-50",
        "0x1p-3", "123456789", "inf", "-infinity", "nan", "", "1.5x", " 1",
        "3.4028235677973367e38", "1.4e-45", "0.000001", "1e-4000"
    };
    char text[D_FLOAT_TEXT_MAX];

    for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); ++i)
    {
        float        f  = 0.0f;
        double       d  = 0.0;
        long double  r  = 0.0L;
        const size_t n  = strlen(texts[i]);
        const int    fs = d_float_text_read_float(texts[i],
                                                  n,
                                                  &f);
        const int    ds = d_float_text_read_double(texts[i],
                                                   n,
                                                   &d);
        const int    rs = d_float_text_read_long_double(texts[i],
                                                        n,
                                                        &r);

        printf("read \"%s\": %d %d %d", texts[i], fs, ds, rs);

        // where it read, the long double's shortest text; these are the same
        // at every precision a long double may have, but 1e-4000's, which a
        // long double of 64 bits keeps less of
        if ( (rs != D_FLOAT_TEXT_INVALID) &&
             (strcmp(texts[i], "1e-4000") != 0) )
        {
            d_float_text_write_long_double(r,
                                           0,
                                           text);
            printf(" %s", text);
        }

        printf("\n");
    }

    return;
}

/**
 * @brief The distances between names, as the option machine measures the
 *        nearest.
 */
static
void
d_check_text_distances(void)
{
    static const char* const pairs[][2] = {
        { "verbose", "verbsoe" }, { "color", "colour" }, { "Output", "output" },
        { "max_depth", "maxdepth" }, { "", "abc" }, { "kitten", "sitting" }
    };
    static const unsigned flags[] = {
        0u, D_TEXT_DISTANCE_FOLD_CASE, D_TEXT_DISTANCE_IGNORE_UNDERSCORE,
        D_TEXT_DISTANCE_NO_SWAP
    };

    for (size_t i = 0; i < sizeof(pairs) / sizeof(pairs[0]); ++i)
    {
        printf("distance %s %s:", pairs[i][0], pairs[i][1]);

        for (size_t k = 0; k < sizeof(flags) / sizeof(flags[0]); ++k)
        {
            printf(" %lu",
                   (unsigned long)d_text_distance(pairs[i][0],
                                                  strlen(pairs[i][0]),
                                                  pairs[i][1],
                                                  strlen(pairs[i][1]),
                                                  flags[k],
                                                  (size_t)-1));
        }

        printf("\n");
    }

    return;
}

int
main(void)
{
    d_check_text_round_trips();
    d_check_text_reading();
    d_check_text_distances();
    printf("== end\n");

    return 0;
}
