/*******************************************************************************
* djinterp [chart]                                            chart_tests_time.c
*
* The charts' suite, block "time": times as a person counts them (chart_time.h).
*
*
* requires:  C17
* path:      /tests/djinterp/modules/chart/c/chart_tests_time.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.31
*******************************************************************************/
#include "./chart_tests.h"  // corresponding header

// std
#include <stdbool.h>  // bool
#include <string.h>   // strcmp
// tested
#include "../../../../../inc/djinterp/modules/chart/c/chart_time.h"  // d_chart_time_*


/*
d_tests_chart_time_dates
  - a time is its date's, and a date its time's
  - each day is one after the one before, and its weekday
  - a leap year is one by all three rules
  - a day past a month's end is in the next, and a month past a year's
*/
bool
d_tests_chart_time_dates(void)
{
    static const int     LONG[12] =
        { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
    struct dj_chart_date last     = d_chart_time_date(d_chart_time_of(1599,
                                                                      12,
                                                                      31,
                                                                      0,
                                                                      0,
                                                                      0.0));
    bool                 right    = true;

    for (int64_t day = -135140; ( (right) &&
                                  (day < 157054) ); ++day)
    {
        const double               time = (double)day * 86400.0;
        const struct dj_chart_date date = d_chart_time_date(time);
        const bool                 leap = ( ((last.year % 4) == 0) &&
                                            ( ((last.year % 100) != 0) ||
                                              ((last.year % 400) == 0) ) );
        const int                  most =
            LONG[last.month - 1] + ( ( (leap) &&
                                       (last.month == 2) ) ? 1 : 0 );
        const bool                 over = (last.day == most);

        right = ( (d_chart_time_of(date.year,
                                   date.month,
                                   date.day,
                                   0,
                                   0,
                                   0.0) == time)               &&
                  (date.day == ((over) ? 1 : (last.day + 1)))  &&
                  (date.weekday == ((last.weekday + 1) % 7)) );
        right =
            ( (right) &&
              (date.month == ((over) ? ((last.month % 12) + 1) : last.month)) &&
              (date.year == (last.year + ( ( (over) &&
                                             (last.month == 12) ) ? 1 : 0 ))) );
        last  = date;
    }

    D_TEST_EXPECT( (right)              &&
                   (last.year == 2399)  &&
                   (last.month == 12) );

    const struct dj_chart_date now = d_chart_time_date(1798243200.0 + 3723.5);

    D_TEST_EXPECT( (now.year == 2026)  &&
                   (now.month == 12)   &&
                   (now.day == 26)     &&
                   (now.weekday == 5) );
    D_TEST_EXPECT( (now.hour == 1)    &&
                   (now.minute == 2)  &&
                   (now.second == 3.5) );
    D_TEST_EXPECT(d_chart_time_of(2000,
                                  2,
                                  29,
                                  23,
                                  59,
                                  59.0) == 951868799.0);
    D_TEST_EXPECT(d_chart_time_of(1,
                                  1,
                                  1,
                                  0,
                                  0,
                                  0.0) == -62135596800.0);
    D_TEST_EXPECT(d_chart_time_of(9999,
                                  12,
                                  31,
                                  0,
                                  0,
                                  0.0) == 253402214400.0);
    D_TEST_EXPECT(d_chart_time_of(2026,
                                  13,
                                  1,
                                  0,
                                  0,
                                  0.0) == d_chart_time_of(2027,
                                                          1,
                                                          1,
                                                          0,
                                                          0,
                                                          0.0));
    D_TEST_EXPECT(d_chart_time_of(2026,
                                  0,
                                  31,
                                  0,
                                  0,
                                  0.0) == d_chart_time_of(2025,
                                                          12,
                                                          31,
                                                          0,
                                                          0,
                                                          0.0));
    D_TEST_EXPECT(d_chart_time_of(2026,
                                  2,
                                  29,
                                  0,
                                  0,
                                  0.0) == d_chart_time_of(2026,
                                                          3,
                                                          1,
                                                          0,
                                                          0,
                                                          0.0));
    D_TEST_EXPECT(d_chart_time_date(d_chart_missing()).year == 1970);
    D_TEST_EXPECT(d_chart_time_date(1e300).year == 1970);

    return true;
}

/*
d_tests_chart_time_periods
  - a period begins no later than a time in it, and the next after it
  - weeks begin on a Monday, and quarters in January, April, July and October
  - a stretch has about as many periods as are wanted, whatever it is long
  - no beginning of a period is its own next, however brief the period
*/
bool
d_tests_chart_time_periods(void)
{
    const double at = d_chart_time_of(2026,
                                      8,
                                      20,
                                      17,
                                      45,
                                      12.0);

    for (uint32_t unit = 0u; unit < 7u; ++unit)
    {
        const struct dj_chart_period period = d_chart_period_of(
                                                  (enum dj_chart_unit)unit,
                                                  3.0);
        const double                 from   = d_chart_time_floor(at,
                                                                 period);
        const double                 next   = d_chart_time_next(at,
                                                                period);

        D_TEST_EXPECT( (from <= at) &&
                       (next > at) );
        D_TEST_EXPECT( (d_chart_time_floor(from,
                                           period) == from) &&
                       (d_chart_time_next(from,
                                          period) == next) );
    }

    D_TEST_EXPECT(d_chart_time_floor(at,
                                     d_chart_period_of(D_CHART_MONTHS,
                                                       3.0)) == d_chart_time_of(
                                                                    2026,
                                                                    7,
                                                                    1,
                                                                    0,
                                                                    0,
                                                                    0.0));
    D_TEST_EXPECT(d_chart_time_floor(at,
                                     d_chart_period_of(D_CHART_WEEKS,
                                                       1.0)) == d_chart_time_of(
                                                                    2026,
                                                                    8,
                                                                    17,
                                                                    0,
                                                                    0,
                                                                    0.0));
    D_TEST_EXPECT(d_chart_time_floor(at,
                                     d_chart_period_of(D_CHART_HOURS,
                                                       6.0)) == d_chart_time_of(
                                                                    2026,
                                                                    8,
                                                                    20,
                                                                    12,
                                                                    0,
                                                                    0.0));
    D_TEST_EXPECT(d_chart_time_floor(at,
                                     d_chart_period_of(D_CHART_YEARS,
                                                       10.0)) ==
                  d_chart_time_of(
                                                                     2020,
                                                                     1,
                                                                     1,
                                                                     0,
                                                                     0,
                                                                     0.0));
    D_TEST_EXPECT(d_chart_period_of(D_CHART_DAYS,
                                    0.0).each == 1.0);

    for (double span = 1e-3; span < 4e10; span *= 1.37)
    {
        const struct dj_chart_period period = d_chart_period_for(span,
                                                                 6.0);
        const double                 end    = at + span;
        double                       tick   = d_chart_time_floor(at,
                                                                 period);
        uint32_t                     count  = 0u;

        while ( (tick <= end) &&
                (count < 40u) )
        {
            tick = d_chart_time_next(tick,
                                     period);
            ++count;
        }

        D_TEST_EXPECT( (count >= 2u) &&
                       (count <= 16u) );
    }

    // from any tick to the next one, and no tick is its own next: a period of
    // a tenth of a millisecond, some 17,000 billion of them from 1970
    const struct dj_chart_period brief = d_chart_period_of(D_CHART_SECONDS,
                                                           1e-4);
    uint32_t                     stuck = 0u;

    for (uint32_t which = 0u; which < 1000u; ++which)
    {
        const double tick = d_chart_time_floor(at + ((double)which * 1234.5678),
                                               brief);

        stuck += (d_chart_time_next(tick,
                                    brief) > tick) ? 0u : 1u;
    }

    D_TEST_EXPECT(stuck == 0u);
    D_TEST_EXPECT(d_chart_period_for(0.0,
                                     6.0).unit == D_CHART_SECONDS);

    // between a day and a week there is every other day
    const struct dj_chart_period days = d_chart_period_for(9.0 * 86400.0,
                                                           5.0);

    D_TEST_EXPECT( (days.unit == D_CHART_DAYS) &&
                   (days.each == 2.0) );

    return true;
}

/*
d_tests_chart_time_written
  - as exactly as is asked
  - at a tick the largest thing that begins there
  - seconds with their parts, and no naughts after them
  - the months a program gives
*/
bool
d_tests_chart_time_written(void)
{
    static const char* const MONTHS[12] =
        { "janv.", "fevr.", "mars", "avr.", "mai", "juin",
          "juil.", "aout", "sept.", "oct.", "nov.", "dec." };
    static const char* const IS[7]      =
        { "3 Mar 2026 14:05:09.25", "3 Mar 2026 14:05:09.25",
          "3 Mar 2026 14:05:09.25", "3 Mar 2026", "3 Mar 2026", "Mar 2026",
          "2026" };
    const double at = d_chart_time_of(2026,
                                      3,
                                      3,
                                      14,
                                      5,
                                      9.25);
    char         text[D_CHART_TIME_TEXT];  // filled before it is read

    for (uint32_t unit = 0u; unit < 7u; ++unit)
    {
        D_TEST_EXPECT(d_chart_time_write(at,
                                         (enum dj_chart_unit)unit,
                                         NULL,
                                         text) == strlen(IS[unit]));
        D_TEST_EXPECT(strcmp(text,
                             IS[unit]) == 0);
    }

    (void)d_chart_time_write(at,
                             D_CHART_DAYS,
                             MONTHS,
                             text);
    D_TEST_EXPECT(strcmp(text,
                         "3 mars 2026") == 0);
    (void)d_chart_time_write_tick(d_chart_time_of(2026,
                                                  1,
                                                  1,
                                                  0,
                                                  0,
                                                  0.0),
                                  NULL,
                                  text);
    D_TEST_EXPECT(strcmp(text,
                         "2026") == 0);
    (void)d_chart_time_write_tick(d_chart_time_of(2026,
                                                  4,
                                                  1,
                                                  0,
                                                  0,
                                                  0.0),
                                  NULL,
                                  text);
    D_TEST_EXPECT(strcmp(text,
                         "Apr") == 0);
    (void)d_chart_time_write_tick(d_chart_time_of(2026,
                                                  4,
                                                  3,
                                                  0,
                                                  0,
                                                  0.0),
                                  NULL,
                                  text);
    D_TEST_EXPECT(strcmp(text,
                         "3 Apr") == 0);
    (void)d_chart_time_write_tick(d_chart_time_of(2026,
                                                  4,
                                                  3,
                                                  6,
                                                  0,
                                                  0.0),
                                  NULL,
                                  text);
    D_TEST_EXPECT(strcmp(text,
                         "06:00") == 0);
    (void)d_chart_time_write_tick(d_chart_time_of(2026,
                                                  4,
                                                  3,
                                                  6,
                                                  0,
                                                  30.0),
                                  NULL,
                                  text);
    D_TEST_EXPECT(strcmp(text,
                         "06:00:30") == 0);

    return true;
}
