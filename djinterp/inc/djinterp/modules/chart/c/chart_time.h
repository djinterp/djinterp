/*******************************************************************************
* djinterp [chart]                                                  chart_time.h
*
* Times as a person counts them: seconds since 1970 began, by UTC, as years,
* months, days and hours; where each of those begins; and what is written at
* one.
*   A chart's times are numbers, and only here are they more. A day has 86400
* seconds, for UTC as computers count it leaves the leap seconds out, and the
* calendar is the one of today, however far back.
*
* HOW TO USE
* ----------
*     struct dj_chart_period period = d_chart_period_for(to - from, 6.0);
*
*     for (double at = d_chart_time_floor(from, period); at <= to;
*          at = d_chart_time_next(at, period))
*     {
*         char text[D_CHART_TIME_TEXT];
*
*         d_chart_time_write_tick(at, NULL, text);
*     }
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/chart/c/chart_time.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TIMES
    -----
    1.  What they are counted in
         1.  dj_chart_unit
         2.  dj_chart_period
         3.  dj_chart_date
         4.  d_chart_period_of
    2.  From one to the other
         1.  d_chart_time_of
         2.  d_chart_time_date
    3.  Where each begins
         1.  d_chart_time_floor
         2.  d_chart_time_next
         3.  d_chart_period_for
    4.  Writing them
         1.  D_CHART_TIME_TEXT
         2.  d_chart_time_write
         3.  d_chart_time_write_tick
*/

#ifndef DJINTERP_C_CHART_TIME_H
#define DJINTERP_C_CHART_TIME_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../c/djinterp.h"  // framework root
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // int64_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TIMES
//==============================================================================

// 1.1    What they are counted in
//------------------------------------------------------------------------------
// 1.1.1
// dj_chart_unit
//   enum: what times are counted in.
enum dj_chart_unit
{
    D_CHART_SECONDS = 0,
    D_CHART_MINUTES = 1,
    D_CHART_HOURS   = 2,
    D_CHART_DAYS    = 3,
    D_CHART_WEEKS   = 4,  // from Monday
    D_CHART_MONTHS  = 5,
    D_CHART_YEARS   = 6
};

// 1.1.2
// dj_chart_period
//   struct: so many of one of them: a quarter is three months.
struct dj_chart_period
{
    enum dj_chart_unit unit;
    double             each;  // above 0; a whole number, but for seconds
};

// 1.1.3
// dj_chart_date
//   struct: a time, as it is written.
struct dj_chart_date
{
    int64_t year;
    int     month;    // from 1
    int     day;      // from 1
    int     weekday;  // from Monday, which is 0
    int     hour;
    int     minute;
    double  second;   // with its parts
};

// 1.1.4
/**
 * @brief So many of a unit.
 *
 * @param[in] _unit  the unit.
 * @param[in] _each  how many.
 * @return it; one of them for a number that is not above 0.
 */
D_STATIC_INLINE
struct dj_chart_period
d_chart_period_of(
    enum dj_chart_unit _unit,
    double             _each
)
{
    struct dj_chart_period period;

    period.unit = _unit;
    period.each = (_each > 0.0) ? _each : 1.0;

    return period;
}

// 1.2    From one to the other
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief The time of a date.
 *
 * @param[in] _year    the year.
 * @param[in] _month   the month, from 1; 13 is the first of the next year.
 * @param[in] _day     the day, from 1; the 32nd of a month is in the next.
 * @param[in] _hour    the hour.
 * @param[in] _minute  the minute.
 * @param[in] _second  the second.
 * @return it.
 */
double
d_chart_time_of(
    int64_t _year,
    int     _month,
    int     _day,
    int     _hour,
    int     _minute,
    double  _second
);

// 1.2.2
/**
 * @brief The date of a time.
 *
 * @param[in] _time  the time.
 * @return it; the first of 1970 for a time that is no number, or millions of
 *         years off.
 */
struct dj_chart_date
d_chart_time_date(
    double _time
);

// 1.3    Where each begins
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Where the period that a time is in begins.
 *
 * @param[in] _time    the time.
 * @param[in] _period  the period.
 * @return it.
 */
double
d_chart_time_floor(
    double                 _time,
    struct dj_chart_period _period
);

// 1.3.2
/**
 * @brief Where the period after the one that a time is in begins.
 *
 * @param[in] _time    the time.
 * @param[in] _period  the period.
 * @return it, always later.
 */
double
d_chart_time_next(
    double                 _time,
    struct dj_chart_period _period
);

// 1.3.3
/**
 * @brief The period a person would count a stretch of time by.
 *
 * @param[in] _span    how long it is, in seconds.
 * @param[in] _wanted  about how many periods are wanted.
 * @return it.
 */
struct dj_chart_period
d_chart_period_for(
    double _span,
    double _wanted
);

// 1.4    Writing them
//------------------------------------------------------------------------------
// 1.4.1
// D_CHART_TIME_TEXT
//   constant: the room for a time as it is written, its end included.
#define D_CHART_TIME_TEXT 64u

// 1.4.2
/**
 * @brief Writes a time, as exactly as a unit is.
 *
 * @param[in]  _time    the time.
 * @param[in]  _unit    what it is written as exactly as.
 * @param[in]  _months  the twelve months, as they are written; NULL for them in
 *                      English.
 * @param[out] _out     receives it, terminated.
 * @return its length.
 */
size_t
d_chart_time_write(
    double             _time,
    enum dj_chart_unit _unit,
    const char* const* _months,
    char               _out[D_CHART_TIME_TEXT]
);

// 1.4.3
/**
 * @brief Writes what is at a tick: the largest thing that begins there.
 *
 * @param[in]  _time    the time.
 * @param[in]  _months  the twelve months, as they are written; NULL for them in
 *                      English.
 * @param[out] _out     receives it, terminated.
 * @return its length.
 */
size_t
d_chart_time_write_tick(
    double             _time,
    const char* const* _months,
    char               _out[D_CHART_TIME_TEXT]
);

D_EXTERN_C_END


#endif  // DJINTERP_C_CHART_TIME_H
