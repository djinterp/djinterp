/*******************************************************************************
* djinterp [chart]                                           chart_tests_scale.c
*
* The charts' suite, block "scale": scales and their measures (chart_scale.h).
*
*
* requires:  C17
* path:      /tests/djinterp/modules/chart/c/chart_tests_scale.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "./chart_tests.h"  // corresponding header

// std
#include <math.h>    // HUGE_VAL, exp, fabs, log
#include <stddef.h>  // NULL
#include <string.h>  // strcmp
// tested
#include "../../../../../inc/djinterp/modules/chart/c/chart_scale.h"  // d_chart_scale_*
#include "../../../../../inc/djinterp/modules/chart/c/chart_time.h"  // d_chart_time_of


/**
 * @brief A scale that is shown two numbers, and settled.
 *
 * @param[in] _measure  its measure; NULL for the one of what is on it.
 * @param[in] _least    the one.
 * @param[in] _most     the other.
 * @param[in] _wanted   about how many ticks.
 * @return it.
 */
static
struct dj_chart_scale
d_internal_tests_chart_scale(
    const struct dj_chart_measure* _measure,
    double                         _least,
    double                         _most,
    double                         _wanted
)
{
    struct dj_chart_scale scale;

    d_chart_scale_init(&scale);
    scale.measure = _measure;
    d_chart_scale_take(&scale,
                       _least);
    d_chart_scale_take(&scale,
                       _most);
    d_chart_scale_settle(&scale,
                         _wanted);

    return scale;
}

/**
 * @brief Whether what is written at a scale's ticks is some words.
 *
 * @param[in] _scale  the scale, settled.
 * @param[in] _words  the words.
 * @param[in] _count  how many.
 * @return true if so, and there are no more.
 */
static
bool
d_internal_tests_chart_words(
    const struct dj_chart_scale* _scale,
    const char* const*           _words,
    uint32_t                     _count
)
{
    double ticks[64];
    char   word[D_CHART_WORD];
    bool   same = (d_chart_scale_ticks(_scale,
                                       ticks,
                                       64u) == _count);

    for (uint32_t at = 0u; ( (same) &&
                             (at < _count) ); ++at)
    {
        (void)d_chart_scale_write(_scale,
                                  ticks[at],
                                  word);
        same = (strcmp(word,
                       _words[at]) == 0);
    }

    return same;
}

/**
 * @brief A measure of a program's own: as far for as much either side of 0, and
 *        less for what is far.
 *
 * @param[in] _scale  the scale.
 * @param[in] _value  the number.
 * @return where it is.
 */
static
double
d_internal_tests_chart_bend(
    const struct dj_chart_scale* _scale,
    double                       _value
)
{
    (void)_scale;

    return (_value < 0.0) ? -log(1.0 - _value) : log(1.0 + _value);
}

/**
 * @brief Which number is at a place of it.
 *
 * @param[in] _scale  the scale.
 * @param[in] _place  the place.
 * @return the number.
 */
static
double
d_internal_tests_chart_unbend(
    const struct dj_chart_scale* _scale,
    double                       _place
)
{
    (void)_scale;

    return (_place < 0.0) ? (1.0 - exp(-_place)) : (exp(_place) - 1.0);
}

/**
 * @brief Another: how likely a thing is, by its odds.
 *
 * @param[in] _scale  the scale.
 * @param[in] _value  the number, between 0 and 1.
 * @return where it is.
 */
static
double
d_internal_tests_chart_odds(
    const struct dj_chart_scale* _scale,
    double                       _value
)
{
    (void)_scale;

    return log(_value / (1.0 - _value));
}

/**
 * @brief Which number is at a place of it.
 *
 * @param[in] _scale  the scale.
 * @param[in] _place  the place.
 * @return the number.
 */
static
double
d_internal_tests_chart_likely(
    const struct dj_chart_scale* _scale,
    double                       _place
)
{
    (void)_scale;

    return 1.0 / (1.0 + exp(-_place));
}

/**
 * @brief Whether a number has odds.
 *
 * @param[in] _scale  the scale.
 * @param[in] _value  the number.
 * @return true for one between 0 and 1.
 */
static
bool
d_internal_tests_chart_is_likely(
    const struct dj_chart_scale* _scale,
    double                       _value
)
{
    (void)_scale;

    return ( (_value > 0.0) &&
             (_value < 1.0) );
}

/*
d_tests_chart_scale_linear
  - it begins and ends at a tick, and as it is told where it is told
  - a number is as far along as it is much, and the other way back
  - what is written has the decimals its ticks need, and is counted in thousands
    where it is large
  - one number alone has room about it, and none at all goes from 0 to 1
  - numbers that are whole have ticks that are
*/
bool
d_tests_chart_scale_linear(void)
{
    static const char* const WORDS[6] = { "0", "20", "40", "60", "80", "100" };
    static const char* const PARTS[6] =
        { "0", "20%", "40%", "60%", "80%", "100%" };
    static const char* const LARGE[6] =
        { "0", "5K", "10K", "15K", "20K", "25K" };
    static const char* const YEARS[4] = { "2023", "2024", "2025", "2026" };
    static const char* const MONEY[3] = { "10.00 $", "15.00 $", "20.00 $" };
    struct dj_chart_scale    scale    = d_internal_tests_chart_scale(NULL,
                                                                     3.0,
                                                                     97.0,
                                                                     5.0);

    D_TEST_EXPECT( (scale.begin == 0.0)  &&
                   (scale.end == 100.0)  &&
                   (d_internal_tests_chart_words(&scale,
                                                 WORDS,
                                                 6u)) );

    for (double value = -40.0; value < 160.0; value += 7.0)
    {
        D_TEST_EXPECT(d_tests_chart_same(d_chart_scale_share(&scale,
                                                             value),
                                         value / 100.0));
        D_TEST_EXPECT(d_tests_chart_same(d_chart_scale_value(
                                             &scale,
                                             d_chart_scale_share(&scale,
                                                                 value)),
                                         value));
    }

    scale.turned = true;
    D_TEST_EXPECT( (d_tests_chart_same(d_chart_scale_share(&scale,
                                                           25.0),
                                       0.75))  &&
                   (d_tests_chart_same(d_chart_scale_value(&scale,
                                                           0.75),
                                       25.0))  &&
                   (d_chart_scale_ground(&scale) == 1.0) );
    scale.turned = false;
    scale.exact  = true;
    d_chart_scale_settle(&scale,
                         5.0);
    D_TEST_EXPECT( (scale.begin == 3.0)  &&
                   (scale.end == 97.0)   &&
                   (d_chart_scale_ground(&scale) == 0.0) );
    scale.pad = 0.1;
    d_chart_scale_settle(&scale,
                         5.0);
    D_TEST_EXPECT( (d_tests_chart_same(scale.begin,
                                       3.0 - 9.4)) &&
                   (d_tests_chart_same(scale.end,
                                       97.0 + 9.4)) );
    scale.from = 50.0;
    scale.to   = 60.0;
    d_chart_scale_settle(&scale,
                         5.0);
    D_TEST_EXPECT( (scale.begin == 50.0)  &&
                   (scale.end == 60.0)    &&
                   (d_tests_chart_same(d_chart_scale_share(&scale,
                                                           97.0),
                                       4.7)) );

    scale         = d_internal_tests_chart_scale(NULL,
                                                 0.0,
                                                 1.0,
                                                 5.0);
    scale.percent = true;
    d_chart_scale_settle(&scale,
                         5.0);
    D_TEST_EXPECT(d_internal_tests_chart_words(&scale,
                                               PARTS,
                                               6u));
    scale = d_internal_tests_chart_scale(NULL,
                                         1.0,
                                         24000.0,
                                         5.0);
    D_TEST_EXPECT(d_internal_tests_chart_words(&scale,
                                               LARGE,
                                               6u));
    scale = d_internal_tests_chart_scale(NULL,
                                         2023.0,
                                         2026.0,
                                         12.0);
    D_TEST_EXPECT(d_internal_tests_chart_words(&scale,
                                               YEARS,
                                               4u));
    scale             = d_internal_tests_chart_scale(NULL,
                                                     10.5,
                                                     19.0,
                                                     2.0);
    scale.places      = 2;
    scale.format.unit = "$";
    d_chart_scale_settle(&scale,
                         2.0);
    D_TEST_EXPECT(d_internal_tests_chart_words(&scale,
                                               MONEY,
                                               3u));
    scale = d_internal_tests_chart_scale(NULL,
                                         5.0,
                                         5.0,
                                         5.0);
    D_TEST_EXPECT( (scale.begin < 5.0) &&
                   (scale.end > 5.0) );
    d_chart_scale_init(&scale);
    d_chart_scale_settle(&scale,
                         5.0);
    D_TEST_EXPECT( (scale.begin == 0.0) &&
                   (scale.end == 1.0) );
    d_chart_scale_take(&scale,
                       d_chart_missing());
    d_chart_scale_take(&scale,
                       HUGE_VAL);
    D_TEST_EXPECT(scale.least > scale.most);
    D_TEST_EXPECT(!d_chart_is_number(d_chart_scale_share(&scale,
                                                         d_chart_missing())));

    return true;
}

/*
d_tests_chart_scale_measures
  - each puts a number where it says, and finds it again
  - a logarithm has whole powers for its ticks, and holds nothing that is not
    above 0
  - a root is as far below 0 as above it
  - the calendar has ticks where months begin, and its ends where the times are
  - a name has a room, unless it is in no row
*/
bool
d_tests_chart_scale_measures(void)
{
    static const char* const POWERS[4] = { "1", "10", "100", "1000" };
    static const char* const MONTHS[4] = { "Feb", "Mar", "Apr", "May" };
    struct dj_chart_scale    scale     = d_internal_tests_chart_scale(
                                             d_chart_log(),
                                             2.0,
                                             700.0,
                                             6.0);

    D_TEST_EXPECT( (d_tests_chart_same(scale.begin,
                                       1.0))     &&
                   (d_tests_chart_same(scale.end,
                                       1000.0))  &&
                   (d_internal_tests_chart_words(&scale,
                                                 POWERS,
                                                 4u)) );
    D_TEST_EXPECT( (d_tests_chart_same(d_chart_scale_share(&scale,
                                                           10.0),
                                       1.0 / 3.0)) &&
                   (d_tests_chart_same(d_chart_scale_value(&scale,
                                                           2.0 / 3.0),
                                       100.0)) );
    D_TEST_EXPECT( (!d_chart_scale_holds(&scale,
                                         0.0))                      &&
                   (!d_chart_is_number(d_chart_scale_share(&scale,
                                                           -5.0)))  &&
                   (d_chart_scale_ground(&scale) == 0.0) );
    scale.number = 2.0;
    d_chart_scale_settle(&scale,
                         12.0);
    D_TEST_EXPECT( (d_tests_chart_same(scale.begin,
                                       2.0)) &&
                   (d_tests_chart_same(scale.end,
                                       1024.0)) );
    scale = d_internal_tests_chart_scale(d_chart_power(),
                                         -100.0,
                                         100.0,
                                         4.0);
    D_TEST_EXPECT( (d_tests_chart_same(d_chart_scale_share(&scale,
                                                           25.0),
                                       0.75))  &&
                   (d_tests_chart_same(d_chart_scale_share(&scale,
                                                           -25.0),
                                       0.25))  &&
                   (d_tests_chart_same(d_chart_scale_ground(&scale),
                                       0.5)) );

    d_chart_scale_init(&scale);
    scale.type = D_CHART_TIME;
    d_chart_scale_take(&scale,
                       d_chart_time_of(2026,
                                       1,
                                       15,
                                       0,
                                       0,
                                       0.0));
    d_chart_scale_take(&scale,
                       d_chart_time_of(2026,
                                       5,
                                       20,
                                       0,
                                       0,
                                       0.0));
    d_chart_scale_settle(&scale,
                         5.0);
    D_TEST_EXPECT( (d_chart_scale_measure(&scale) == d_chart_calendar())  &&
                   (scale.begin == d_chart_time_of(2026,
                                                   1,
                                                   15,
                                                   0,
                                                   0,
                                                   0.0))                  &&
                   (d_internal_tests_chart_words(&scale,
                                                 MONTHS,
                                                 4u)) );

    const struct dj_chart_measure own =
        { "either side", d_internal_tests_chart_bend,
          d_internal_tests_chart_unbend, NULL, NULL, NULL, NULL };

    scale = d_internal_tests_chart_scale(&own,
                                         -900.0,
                                         900.0,
                                         4.0);
    D_TEST_EXPECT( (scale.begin == -1000.0)  &&
                   (scale.end == 1000.0)     &&
                   (d_tests_chart_same(d_chart_scale_share(&scale,
                                                           0.0),
                                       0.5)) );

    for (double value = -900.0; value < 1000.0; value += 77.0)
    {
        D_TEST_EXPECT(fabs(d_chart_scale_value(&scale,
                                               d_chart_scale_share(&scale,
                                                                   value)) -
                           value) < 1e-9 * 1000.0);
    }

    const struct dj_chart_measure odds =
        { "odds", d_internal_tests_chart_odds, d_internal_tests_chart_likely,
          d_internal_tests_chart_is_likely, NULL, NULL, NULL };

    // its ticks are at 0.2 and on, and neither end is at 0 or 1
    scale = d_internal_tests_chart_scale(&odds,
                                         0.05,
                                         0.95,
                                         5.0);
    D_TEST_EXPECT( (scale.begin == 0.05)  &&
                   (scale.end == 0.95)    &&
                   (d_tests_chart_same(d_chart_scale_share(&scale,
                                                           0.5),
                                       0.5)) );
    D_TEST_EXPECT( (d_chart_scale_share(&scale,
                                        0.05) == 0.0)              &&
                   (d_chart_scale_share(&scale,
                                        0.95) == 1.0)              &&
                   (!d_chart_is_number(d_chart_scale_share(&scale,
                                                           1.0)))  &&
                   (d_chart_is_number(d_chart_scale_bend(&scale,
                                                         scale.begin))) );
    scale = d_internal_tests_chart_scale(&odds,
                                         0.95,
                                         0.95,
                                         5.0);
    D_TEST_EXPECT( (scale.begin < 0.95)  &&
                   (scale.end >= 0.95)   &&
                   (scale.end < 1.0)     &&
                   (d_chart_is_number(d_chart_scale_share(&scale,
                                                          0.95))) );

    static const uint32_t  ROOMS[4] = { 1u, D_CHART_NO_NAME, 0u, 2u };
    static const uint32_t  ORDER[3] = { 2u, 0u, 3u };
    struct dj_text_intern* names    = d_text_intern_new();

    D_TEST_REQUIRE(names != NULL);
    D_TEST_REQUIRE( (d_text_intern_add(names,
                                       "a",
                                       1u) == 0u)  &&
                    (d_text_intern_add(names,
                                       "b",
                                       1u) == 1u)  &&
                    (d_text_intern_add(names,
                                       "c",
                                       1u) == 2u)  &&
                    (d_text_intern_add(names,
                                       "d",
                                       1u) == 3u) );
    d_chart_scale_init(&scale);
    scale.type  = D_CHART_NAME;
    scale.names = names;
    scale.rooms = ROOMS;
    scale.order = ORDER;
    scale.count = 3u;
    d_chart_scale_settle(&scale,
                         5.0);

    static const char* const NAMES[3] = { "c", "a", "d" };

    D_TEST_EXPECT( (d_internal_tests_chart_words(&scale,
                                                 NAMES,
                                                 3u)) &&
                   (d_tests_chart_same(d_chart_scale_room(&scale),
                                       1.0 / 3.0)) );
    D_TEST_EXPECT( (d_tests_chart_same(d_chart_scale_share(&scale,
                                                           0.0),
                                       0.5))        &&
                   (d_tests_chart_same(d_chart_scale_share(&scale,
                                                           2.0),
                                       1.0 / 6.0))  &&
                   (!d_chart_is_number(d_chart_scale_share(&scale,
                                                           1.0))) );
    D_TEST_EXPECT( (d_chart_scale_value(&scale,
                                        0.9) == 3.0) &&
                   (d_chart_scale_value(&scale,
                                        0.1) == 2.0) );
    d_text_intern_free(names);

    return true;
}

/*
d_tests_chart_scale_extremes
  - there are ticks, a few of them, and no two are written alike
  - what no word is for is in powers of ten
  - what is far past an end is held to some way off it
  - colours go as far one way from the middle as the other
*/
bool
d_tests_chart_scale_extremes(void)
{
    static const double   MOST[8] =
        { 1e-300, 3e-12, 7e-7, 0.02, 5.0, 8e8, 4e17, 1e300 };
    struct dj_chart_scale scale;  // made before it is read

    for (uint32_t each = 0u; each < 24u; ++each)
    {
        const double most  = MOST[each % 8u];
        const double least =
            (each < 8u) ? 0.0 : (each < 16u) ? -most : (most * 0.999);
        double       ticks[64];
        char         words[2][D_CHART_WORD];

        scale = d_internal_tests_chart_scale(NULL,
                                             least,
                                             most,
                                             5.0);

        const uint32_t count = d_chart_scale_ticks(&scale,
                                                   ticks,
                                                   64u);

        D_TEST_EXPECT( (count >= 2u)           &&
                       (count <= 13u)          &&
                       (scale.begin <= least)  &&
                       (scale.end >= most) );

        for (uint32_t at = 0u; at < count; ++at)
        {
            D_TEST_EXPECT(d_chart_scale_write(&scale,
                                              ticks[at],
                                              words[at % 2u]) < 24u);
            D_TEST_EXPECT( (at == 0u) ||
                           (strcmp(words[0],
                                   words[1]) != 0) );
        }
    }

    static const char* const LARGE[6] =
        { "0", "2e29", "4e29", "6e29", "8e29", "1e30" };
    static const char* const LITTLE[6] =
        { "0", "2e-9", "4e-9", "6e-9", "8e-9", "1e-8" };

    scale = d_internal_tests_chart_scale(NULL,
                                         0.0,
                                         1e30,
                                         5.0);
    D_TEST_EXPECT(d_internal_tests_chart_words(&scale,
                                               LARGE,
                                               6u));
    scale = d_internal_tests_chart_scale(NULL,
                                         0.0,
                                         1e-8,
                                         5.0);
    D_TEST_EXPECT(d_internal_tests_chart_words(&scale,
                                               LITTLE,
                                               6u));
    scale = d_internal_tests_chart_scale(NULL,
                                         0.0,
                                         1.0,
                                         5.0);
    D_TEST_EXPECT( (d_chart_scale_share(&scale,
                                        1e300) == 1e4) &&
                   (d_chart_scale_share(&scale,
                                        -1e300) == -1e4) );
    scale        = d_internal_tests_chart_scale(NULL,
                                                -20.0,
                                                80.0,
                                                5.0);
    scale.middle = 0.0;
    D_TEST_EXPECT( (d_tests_chart_same(d_chart_scale_side(&scale,
                                                          80.0),
                                       1.0))    &&
                   (d_tests_chart_same(d_chart_scale_side(&scale,
                                                          -20.0),
                                       -0.25))  &&
                   (d_chart_scale_side(&scale,
                                       0.0) == 0.0) );

    return true;
}
