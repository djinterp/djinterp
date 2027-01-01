/*******************************************************************************
* djinterp [chart]                                                  chart_time.c
*
*   The calendar, by whole days (chart_time.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/chart/c/chart_time.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.31
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/chart/c/chart_time.h"  // its header
// std
#include <float.h>  // DBL_EPSILON
#include <math.h>   // fabs, floor, fmax, log10, pow
#include <stdio.h>  // snprintf


//==============================================================================
// 1.  TIMES
//==============================================================================

// DAY, FARTHEST
//   constants: the seconds of a day; and the farthest time there is, which is
// three million years off.
#define DAY      86400.0
#define FARTHEST 1e14

/**
 * @brief The days from 1970 to the first of a month.
 *
 * @param[in] _year   the year.
 * @param[in] _month  the month, from 1.
 * @return them, below 0 before it.
 */
static
int64_t
d_internal_chart_days(
    int64_t _year,
    int     _month
)
{
    // a year from March on ends with the day that comes and goes
    const int64_t year    = _year - ((_month <= 2) ? 1 : 0);
    const int64_t era     = ((year >= 0) ? year : (year - 399)) / 400;
    const int64_t of_era  = year - (era * 400);
    const int64_t of_year =
        ((153 * (int64_t)(_month + ((_month > 2) ? -3 : 9))) + 2) / 5;

    return (era * 146097) + (of_era * 365) + (of_era / 4) - (of_era / 100) +
           of_year - 719468;
}

/*
d_chart_time_of
  Whole days, and the rest of the last of them.
*/
double
d_chart_time_of(
    int64_t _year,
    int     _month,
    int     _day,
    int     _hour,
    int     _minute,
    double  _second
)
{
    // a month past the year's end is one of the next
    const int64_t months = (int64_t)_month - 1;
    const int64_t over   = ((months >= 0) ? months : (months - 11)) / 12;
    const int64_t days   =
        d_internal_chart_days(_year + over,
                              (int)(months - (over * 12)) + 1) + (int64_t)_day -
        1;

    return ((double)days * DAY) + ((double)_hour * 3600.0) +
           ((double)_minute * 60.0) + _second;
}

/*
d_chart_time_date
  Years in fours of centuries, which are all as long.
*/
struct dj_chart_date
d_chart_time_date(
    double _time
)
{
    struct dj_chart_date date = { 1970, 1, 1, 3, 0, 0, 0.0 };

    if (!((_time > -FARTHEST) && (_time < FARTHEST)))
    {
        return date;
    }

    const double  days    = floor(_time / DAY);
    const double  rest    = _time - (days * DAY);
    const int64_t shifted = (int64_t)days + 719468;
    const int64_t era     =
        ((shifted >= 0) ? shifted : (shifted - 146096)) / 146097;
    const int64_t of_era  = shifted - (era * 146097);
    const int64_t year    =
        (of_era - (of_era / 1460) + (of_era / 36524) - (of_era / 146096)) / 365;
    const int64_t of_year = of_era - ((365 * year) + (year / 4) - (year / 100));
    const int     month   = (int)(((5 * of_year) + 2) / 153);

    date.day     = (int)(of_year - (((153 * (int64_t)month) + 2) / 5)) + 1;
    date.month   = (month < 10) ? (month + 3) : (month - 9);
    date.year    = year + (era * 400) + ((date.month <= 2) ? 1 : 0);
    date.weekday = (int)((((int64_t)days % 7) + 10) % 7);
    date.hour    = (int)(rest / 3600.0);
    date.minute  = (int)((rest - ((double)date.hour * 3600.0)) / 60.0);
    date.second  =
        rest - ((double)date.hour * 3600.0) - ((double)date.minute * 60.0);

    return date;
}

/**
 * @brief How many seconds a unit is that is always as long.
 *
 * @param[in] _unit  the unit.
 * @return them; 1 for months and years.
 */
static
double
d_internal_chart_seconds(
    enum dj_chart_unit _unit
)
{
    switch (_unit)
    {
        case D_CHART_MINUTES:
            return 60.0;

        case D_CHART_HOURS:
            return 3600.0;

        case D_CHART_DAYS:
            return DAY;

        case D_CHART_WEEKS:
            return DAY * 7.0;

        case D_CHART_SECONDS:
        case D_CHART_MONTHS:
        case D_CHART_YEARS:
        default:
            return 1.0;
    }
}

/**
 * @brief Where a period begins, some of them on from the one a time is in.
 *
 * @param[in] _time    the time.
 * @param[in] _period  the period.
 * @param[in] _on      how many on.
 * @return it.
 */
static
double
d_internal_chart_begins(
    double                 _time,
    struct dj_chart_period _period,
    double                 _on
)
{
    const double each = (_period.each > 0.0) ? _period.each : 1.0;

    if (_period.unit >= D_CHART_MONTHS)
    {
        const struct dj_chart_date date   = d_chart_time_date(_time);
        const double               unit   =
            (_period.unit == D_CHART_YEARS) ? 12.0 : 1.0;
        const double               wide   = fmax(1.0,
                                                 floor(each)) * unit;
        const double               months =
            ((double)date.year * 12.0) + (double)(date.month - 1);
        const double               first  = (floor(months / wide) + _on) * wide;
        const double               year   = floor(first / 12.0);

        return d_chart_time_of((int64_t)year,
                               (int)(first - (year * 12.0)) + 1,
                               1,
                               0,
                               0,
                               0.0);
    }

    // 1970 began on a Thursday
    const double wide = d_internal_chart_seconds(_period.unit) * each;
    const double from = (_period.unit == D_CHART_WEEKS) ? (DAY * 4.0) : 0.0;

    // a period's beginning, being a double, may stand as much as its own
    // rounding before it, and is that period's still
    const double count = (_time - from) / wide;
    const double slack = fmax(1e-9,
                              fabs(count) * DBL_EPSILON);

    return ((floor(count + slack) + _on) * wide) + from;
}

/*
d_chart_time_floor
  Years and months by the calendar, and the rest by the clock.
*/
double
d_chart_time_floor(
    double                 _time,
    struct dj_chart_period _period
)
{
    return d_internal_chart_begins(_time,
                                   _period,
                                   0.0);
}

/*
d_chart_time_next
  One on.
*/
double
d_chart_time_next(
    double                 _time,
    struct dj_chart_period _period
)
{
    return d_internal_chart_begins(_time,
                                   _period,
                                   1.0);
}

// PERIODS
//   constant: the periods a person counts by, from a second to half a year.
static const struct dj_chart_period PERIODS[20] =
{
    { D_CHART_SECONDS, 1.0 },  { D_CHART_SECONDS, 2.0 },
    { D_CHART_SECONDS, 5.0 },  { D_CHART_SECONDS, 10.0 },
    { D_CHART_SECONDS, 30.0 }, { D_CHART_MINUTES, 1.0 },
    { D_CHART_MINUTES, 2.0 },  { D_CHART_MINUTES, 5.0 },
    { D_CHART_MINUTES, 10.0 }, { D_CHART_MINUTES, 30.0 },
    { D_CHART_HOURS, 1.0 },    { D_CHART_HOURS, 3.0 },
    { D_CHART_HOURS, 6.0 },    { D_CHART_HOURS, 12.0 },
    { D_CHART_DAYS, 1.0 },     { D_CHART_DAYS, 2.0 },
    { D_CHART_WEEKS, 1.0 },    { D_CHART_MONTHS, 1.0 },
    { D_CHART_MONTHS, 3.0 },   { D_CHART_MONTHS, 6.0 }
};

/**
 * @brief A number a person would count by, about so large.
 *
 * @param[in] _about  how large.
 * @return 1, 2 or 5 times a power of ten.
 */
static
double
d_internal_chart_round(
    double _about
)
{
    const double power = pow(10.0,
                             floor(log10(_about)));
    const double part  = _about / power;

    return power * ((part < 1.5)
                    ? 1.0
                    : (part < 3.5)
                    ? 2.0
                    : (part < 7.5)
                    ? 5.0
                    : 10.0);
}

/*
d_chart_period_for
  The least that does not give many more than are wanted.
*/
struct dj_chart_period
d_chart_period_for(
    double _span,
    double _wanted
)
{
    const double about = fabs(_span) / fmax(1.0,
                                            _wanted);

    if (!((about > 0.0) && (about < FARTHEST)))
    {
        return d_chart_period_of(D_CHART_SECONDS,
                                 1.0);
    }

    if (about < 0.7)
    {
        return d_chart_period_of(D_CHART_SECONDS,
                                 d_internal_chart_round(about));
    }

    for (uint32_t at = 0u; at < 20u; ++at)
    {
        const struct dj_chart_period period = PERIODS[at];
        const double                 wide   =
            (period.unit == D_CHART_MONTHS)
            ? (DAY * 30.44 * period.each)
            : (d_internal_chart_seconds(period.unit) * period.each);

        // the first that is not much finer than what was wanted
        if ((wide * 1.45) >= about)
        {
            return period;
        }
    }

    return d_chart_period_of(D_CHART_YEARS,
                             fmax(
        1.0,
        d_internal_chart_round(about / (DAY * 365.2425))));
}

// MONTHS
//   constant: the months, in English.
static const char* const MONTHS[12] =
    { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
      "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

/**
 * @brief Writes the time of a day.
 *
 * @param[in]  _date    the date.
 * @param[in]  _before  what is before it.
 * @param[out] _out     receives it, terminated.
 * @return its length.
 */
static
size_t
d_internal_chart_clock(
    const struct dj_chart_date* _date,
    const char*                 _before,
    char                        _out[D_CHART_TIME_TEXT]
)
{
    const double whole = floor(_date->second + 1e-6);
    const int    part  = (int)floor(((_date->second - whole) * 1000.0) + 0.5);
    int          size;

    if (part > 0)
    {
        size = snprintf(_out,
                        D_CHART_TIME_TEXT,
                        "%s%02d:%02d:%02d.%03d",
                        _before,
                        _date->hour,
                        _date->minute,
                        (int)whole,
                        part);

        // no naughts after the last figure
        while ( (size > 0) &&
                (_out[size - 1] == '0') )
        {
            _out[--size] = 0;
        }
    }
    else if (whole > 0.0)
    {
        size = snprintf(_out,
                        D_CHART_TIME_TEXT,
                        "%s%02d:%02d:%02d",
                        _before,
                        _date->hour,
                        _date->minute,
                        (int)whole);
    }
    else
    {
        size = snprintf(_out,
                        D_CHART_TIME_TEXT,
                        "%s%02d:%02d",
                        _before,
                        _date->hour,
                        _date->minute);
    }

    return (size > 0) ? (size_t)size : 0u;
}

/*
d_chart_time_write
  "3 Mar 2026 14:05" down to "2026".
*/
size_t
d_chart_time_write(
    double             _time,
    enum dj_chart_unit _unit,
    const char* const* _months,
    char               _out[D_CHART_TIME_TEXT]
)
{
    const struct dj_chart_date date  = d_chart_time_date(_time);
    const char*                month =
        (_months) ? _months[date.month - 1] : MONTHS[date.month - 1];
    char                       day[D_CHART_TIME_TEXT];
    int                        size;

    switch (_unit)
    {
        case D_CHART_YEARS:
            size = snprintf(_out,
                            D_CHART_TIME_TEXT,
                            "%lld",
                            (long long)date.year);

            break;

        case D_CHART_MONTHS:
            size = snprintf(_out,
                            D_CHART_TIME_TEXT,
                            "%.20s %lld",
                            month,
                            (long long)date.year);

            break;

        case D_CHART_DAYS:
        case D_CHART_WEEKS:
            size = snprintf(_out,
                            D_CHART_TIME_TEXT,
                            "%d %.20s %lld",
                            date.day,
                            month,
                            (long long)date.year);

            break;

        case D_CHART_HOURS:
        case D_CHART_MINUTES:
        case D_CHART_SECONDS:
        default:
            (void)snprintf(day,
                           sizeof(day),
                           "%d %.16s %lld ",
                           date.day,
                           month,
                           (long long)date.year);

            return d_internal_chart_clock(&date,
                                          day,
                                          _out);
    }

    return (size > 0) ? (size_t)size : 0u;
}

/*
d_chart_time_write_tick
  "2026", "Apr", "3 Apr" or "14:05": among others it says all there is to say.
*/
size_t
d_chart_time_write_tick(
    double             _time,
    const char* const* _months,
    char               _out[D_CHART_TIME_TEXT]
)
{
    const struct dj_chart_date date  = d_chart_time_date(_time);
    const char*                month =
        (_months) ? _months[date.month - 1] : MONTHS[date.month - 1];
    int                        size;

    if ( (date.hour > 0)    ||
         (date.minute > 0)  ||
         (date.second > 0.0) )
    {
        return d_internal_chart_clock(&date,
                                      "",
                                      _out);
    }

    if ( (date.day == 1) &&
         (date.month == 1) )
    {
        size = snprintf(_out,
                        D_CHART_TIME_TEXT,
                        "%lld",
                        (long long)date.year);
    }
    else if (date.day == 1)
    {
        size = snprintf(_out,
                        D_CHART_TIME_TEXT,
                        "%.20s",
                        month);
    }
    else
    {
        size = snprintf(_out,
                        D_CHART_TIME_TEXT,
                        "%d %.20s",
                        date.day,
                        month);
    }

    return (size > 0) ? (size_t)size : 0u;
}
