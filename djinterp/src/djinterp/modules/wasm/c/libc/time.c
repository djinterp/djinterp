/*******************************************************************************
* djinterp [wasm]                                                         time.c
*
* The clocks, through the host, and the calendar, computed here.
*   A date is found from a count of days since 1970-01-01, and a count from
* a date, by Howard Hinnant's days_from_civil and civil_from_days: the
* proleptic Gregorian calendar, exact over every 64-bit time_t whose year
* fits a struct tm. Seconds split from days by floor division, so an
* instant before 1970 has its own date, not the next one's.
*   The zone is UTC, always. strftime writes the C locale's names and forms.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/wasm/c/libc/time.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.18
*                                                            revised: 2026.12.21
*******************************************************************************/

#include <time.h>      // corresponding header
#include <errno.h>     // errno, EINVAL, ENOSYS, EOVERFLOW
#include <limits.h>    // INT_MAX, INT_MIN
#include <stddef.h>    // size_t, NULL
#include <stdint.h>    // int64_t
#include <stdio.h>     // snprintf
#include <string.h>    // strchr
#include "internal.h"  // d_host_clock


//==============================================================================
// 1.  THE CLOCKS
//==============================================================================

// D_LIBC_NS_PER_SEC
//   constant: nanoseconds in a second.
#define D_LIBC_NS_PER_SEC 1000000000LL

/**
 * @brief A host clock's time in nanoseconds.
 *
 * @param[in] _which  the clock: CLOCK_REALTIME or CLOCK_MONOTONIC.
 * @return the nanoseconds; -1, with errno ENOSYS, when the host has no such
 *         clock.
 *
 * A clock's nanoseconds, or -1 with ENOSYS when the host has none.
 */
static
int64_t
d_libc_clock_ns(
    int32_t _which
)
{
    const int64_t ns = d_host_clock(_which);

    if (ns < 0)
    {
        errno = ENOSYS;
    }

    return ns;
}

/**
 * @brief Floor division, for counts before 1970.
 *
 * @param[in] _a  the dividend.
 * @param[in] _b  the divisor; positive.
 * @return the quotient, rounded toward negative infinity.
 *
 * Floor division, for counts before 1970.
 */
static
long long
d_libc_floor_div(
    long long _a,
    long long _b
)
{
    long long q = _a / _b;

    if ( ((_a % _b) != 0) &&
         ((_a < 0) != (_b < 0)) )
    {
        --q;
    }

    return q;
}

/*
time
  As C's time.
*/
time_t
time(
    time_t* _timer
)
{
    const int64_t ns  = d_libc_clock_ns(CLOCK_REALTIME);
    const time_t  now = (ns < 0) ? (time_t)-1
                                 : (time_t)d_libc_floor_div(ns,
                                                            D_LIBC_NS_PER_SEC);

    if (_timer != NULL)
    {
        *_timer = now;
    }

    return now;
}

/*
clock
  The time since the first call, from the monotonic clock: a module's
processor time is not its host's to give, and its first call is as near its
start as a module can see.
*/
clock_t
clock(void)
{
    static int64_t start = -1;
    const int64_t  ns    = d_libc_clock_ns(CLOCK_MONOTONIC);

    if (ns < 0)
    {
        return (clock_t)-1;
    }

    if (start < 0)
    {
        start = ns;
    }

    return (clock_t)((ns - start) / (D_LIBC_NS_PER_SEC / CLOCKS_PER_SEC));
}

/*
clock_gettime
  As C's clock_gettime.
*/
int
clock_gettime(
    clockid_t        _clock,
    struct timespec* _ts
)
{
    if ( (_ts == NULL) ||
         ( (_clock != CLOCK_REALTIME) &&
           (_clock != CLOCK_MONOTONIC) ) )
    {
        errno = EINVAL;

        return -1;
    }

    const int64_t ns = d_libc_clock_ns(_clock);

    if (ns < 0)
    {
        return -1;
    }

    _ts->tv_sec  = (time_t)(ns / D_LIBC_NS_PER_SEC);
    _ts->tv_nsec = (long)(ns % D_LIBC_NS_PER_SEC);

    return 0;
}

/*
clock_getres
  The unit the host counts in; its clock may move in coarser steps
*/
int
clock_getres(
    clockid_t        _clock,
    struct timespec* _res
)
{
    if ( (_clock != CLOCK_REALTIME) &&
         (_clock != CLOCK_MONOTONIC) )
    {
        errno = EINVAL;

        return -1;
    }

    if (_res != NULL)
    {
        _res->tv_sec  = 0;
        _res->tv_nsec = 1;
    }

    return 0;
}

/*
timespec_get
  As C's timespec_get.
*/
int
timespec_get(
    struct timespec* _ts,
    int              _base
)
{
    return ( (_base == TIME_UTC) &&
             (clock_gettime(CLOCK_REALTIME,
                            _ts) == 0) ) ? _base : 0;
}

/*
difftime
  As C's difftime.
*/
double
difftime(
    time_t _end,
    time_t _start
)
{
    return (double)(_end - _start);
}


//==============================================================================
// 2.  THE CALENDAR
//==============================================================================

// D_LIBC_SEC_PER_DAY
//   constant: seconds in a day.
#define D_LIBC_SEC_PER_DAY 86400LL

/**
 * @brief The days from 1970-01-01 to a date.
 *
 * @param[in] _year   the year.
 * @param[in] _month  the month, 1 to 12.
 * @param[in] _day    the day of the month.
 * @return the days; negative before 1970.
 *
 * The days from 1970-01-01 to the year, month (1 to 12) and day given.
 */
static
long long
d_libc_days_from_civil(
    long long _year,
    unsigned  _month,
    unsigned  _day
)
{
    _year -= (_month <= 2u) ? 1 : 0;

    const long long era = d_libc_floor_div(_year,
                                           400);
    const unsigned  yoe = (unsigned)(_year - era * 400);
    const unsigned  doy = (153u * (_month + ((_month > 2u) ? 0u - 3u : 9u)) +
                           2u) / 5u + _day - 1u;
    const unsigned  doe = yoe * 365u + yoe / 4u - yoe / 100u + doy;

    return era * 146097 + (long long)doe - 719468;
}

/**
 * @brief Breaks a time down into its date and time.
 *
 * @param[in]  _t   the seconds since 1970-01-01 00:00 UTC.
 * @param[out] _tm  receives the date and time, its day of the week and of the
 *                  year.
 * @return `_tm`; `NULL`, with errno EOVERFLOW, when the year does not fit an
 *         int.
 *
 * The date and time of _t into _tm, with its day of the week and of the year;
 * NULL, with EOVERFLOW, when its year does not fit an int.
 */
static
struct tm*
d_libc_civil(
    time_t     _t,
    struct tm* _tm
)
{
    const long long days = d_libc_floor_div(_t,
                                            D_LIBC_SEC_PER_DAY);
    const long long secs = _t - days * D_LIBC_SEC_PER_DAY;
    const long long z    = days + 719468;
    const long long era  = d_libc_floor_div(z,
                                            146097);
    const unsigned  doe  = (unsigned)(z - era * 146097);
    const unsigned  yoe  = (doe - doe / 1460u + doe / 36524u - doe / 146096u) /
                           365u;
    const unsigned  doy  = doe - (365u * yoe + yoe / 4u - yoe / 100u);
    const unsigned  mp   = (5u * doy + 2u) / 153u;
    const unsigned  day  = doy - (153u * mp + 2u) / 5u + 1u;
    const unsigned  mon  = (mp < 10u) ? mp + 3u : mp - 9u;
    const long long year = (long long)yoe + era * 400 + ((mon <= 2u) ? 1 : 0);

    if ( (year - 1900 > INT_MAX) ||
         (year - 1900 < INT_MIN) )
    {
        errno = EOVERFLOW;

        return NULL;
    }

    _tm->tm_year  = (int)(year - 1900);
    _tm->tm_mon   = (int)mon - 1;
    _tm->tm_mday  = (int)day;
    _tm->tm_hour  = (int)(secs / 3600);
    _tm->tm_min   = (int)(secs / 60 % 60);
    _tm->tm_sec   = (int)(secs % 60);
    _tm->tm_wday  = (int)(days + 4 - d_libc_floor_div(days + 4,
                                                      7) * 7);
    _tm->tm_yday  = (int)(days - d_libc_days_from_civil(year,
                                                        1u,
                                                        1u));
    _tm->tm_isdst = 0;

    return _tm;
}

/*
gmtime_r
  As C's gmtime_r.
*/
struct tm*
gmtime_r(
    const time_t* _timer,
    struct tm*    _result
)
{
    if ( (_timer == NULL) ||
         (_result == NULL) )
    {
        errno = EINVAL;

        return NULL;
    }

    return d_libc_civil(*_timer,
                        _result);
}

/*
gmtime
  As C's gmtime.
*/
struct tm*
gmtime(
    const time_t* _timer
)
{
    static struct tm held;  // filled before it is read

    return gmtime_r(_timer,
                    &held);
}

/*
localtime_r
  UTC, always
*/
struct tm*
localtime_r(
    const time_t* _timer,
    struct tm*    _result
)
{
    return gmtime_r(_timer,
                    _result);
}

/*
localtime
  As C's localtime.
*/
struct tm*
localtime(
    const time_t* _timer
)
{
    return gmtime(_timer);
}

/*
timegm
  The instant _tm names, its fields taken as they are, out of range or not
(a 13th month is next year's first; a 0th day, the month before's last), and
then written back in range. -1, with EOVERFLOW and _tm unchanged, when the
instant's year does not fit an int.
*/
time_t
timegm(
    struct tm* _tm
)
{
    if (_tm == NULL)
    {
        errno = EINVAL;

        return (time_t)-1;
    }

    const long long carry = d_libc_floor_div(_tm->tm_mon,
                                             12);
    const long long year  = (long long)_tm->tm_year + 1900 + carry;
    const unsigned  month = (unsigned)(_tm->tm_mon - carry * 12) + 1u;
    const long long days  = d_libc_days_from_civil(year,
                                                   month,
                                                   1u) +
                            (long long)_tm->tm_mday - 1;
    const time_t    t     = (time_t)(days * D_LIBC_SEC_PER_DAY +
                                     (long long)_tm->tm_hour * 3600 +
                                     (long long)_tm->tm_min * 60 +
                                     (long long)_tm->tm_sec);
    struct tm       out = {0};

    if (d_libc_civil(t,
                     &out) == NULL)
    {
        return (time_t)-1;
    }

    *_tm = out;

    return t;
}

/*
mktime
  UTC, always: tm_isdst is read as 0, whatever it says
*/
time_t
mktime(
    struct tm* _tm
)
{
    return timegm(_tm);
}

/*
tzset
  Nothing: the zone is UTC, always, so there is none to read.
*/
void
tzset(void)
{
    return;
}


//==============================================================================
// 3.  AS TEXT
//==============================================================================

static const char* const g_days[] = {
    "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday",
    "Saturday"
};

static const char* const g_months[] = {
    "January", "February", "March", "April", "May", "June", "July",
    "August", "September", "October", "November", "December"
};

/**
 * @brief A name from a table, or a stand-in when the index is out of range.
 *
 * @param[in] _names  the table.
 * @param[in] _count  its length.
 * @param[in] _index  the index.
 * @return the name, or "?" out of range.
 *
 * The out-of-range name: strftime and asctime are given a struct tm in range.
 */
static
const char*
d_libc_name(
    const char* const* _names,
    int                _count,
    int                _index
)
{
    return ( (_index >= 0) &&
             (_index < _count) ) ? _names[_index] : "?";
}

/**
 * @brief The weeks in an ISO 8601 week-based year.
 *
 * @param[in] _year  the year.
 * @return 53 when the year begins on a Thursday, or on a Wednesday in a leap
 *         year; 52 otherwise.
 *
 * The ISO 8601 week-based year's count of weeks: 53 when it begins on a
 * Thursday, or on a Wednesday in a leap year.
 */
static
int
d_libc_iso_weeks(
    long long _year
)
{
    const long long p     = (_year + d_libc_floor_div(_year,
                                                      4) -
                             d_libc_floor_div(_year,
                                              100) +
                             d_libc_floor_div(_year,
                                              400)) % 7;
    const long long y     = _year - 1;
    const long long prior = (y + d_libc_floor_div(y,
                                                  4) -
                             d_libc_floor_div(y,
                                              100) +
                             d_libc_floor_div(y,
                                              400)) % 7;

    return ( (((p + 7) % 7) == 4) ||
             (((prior + 7) % 7) == 3) ) ? 53 : 52;
}

/**
 * @brief The ISO 8601 week of a date, and the year it belongs to.
 *
 * @param[in]  _tm    the broken-down time.
 * @param[out] _year  receives the week-based year.
 * @return the week, 1 to 53.
 *
 * The ISO 8601 week (1 to 53) of _tm, and the year it belongs to.
 */
static
int
d_libc_iso_week(
    const struct tm* _tm,
    long long*       _year
)
{
    const long long year = (long long)_tm->tm_year + 1900;
    const int       wd   = (_tm->tm_wday + 6) % 7;  // 0 for Monday
    int             week = (_tm->tm_yday - wd + 10) / 7;

    *_year = year;

    if (week < 1)
    {
        *_year = year - 1;
        week   = d_libc_iso_weeks(year - 1);
    }
    else if (week > d_libc_iso_weeks(year))
    {
        *_year = year + 1;
        week   = 1;
    }

    return week;
}

// where strftime's text goes: what fits, and whether all did
struct dj_libc_text
{
    char*  buffer;
    size_t capacity;
    size_t length;
    int    full;
};

/**
 * @brief Appends text, as much as fits with a terminator.
 *
 * @param[in,out] _text  the text written to; marked full when it cannot hold
 *                       more.
 * @param[in]     _part  the text.
 */
static
void
d_libc_text_put(
    struct dj_libc_text* _text,
    const char*          _part
)
{
    for (; *_part != '\0'; ++_part)
    {
        if (_text->length + 1u < _text->capacity)
        {
            _text->buffer[_text->length] = *_part;
            ++_text->length;
        }
        else
        {
            _text->full = 1;
        }
    }

    return;
}

/**
 * @brief Appends a number in a printf form.
 *
 * @param[in,out] _text   the text written to; marked full when it cannot hold
 *                        more.
 * @param[in]     _form   the printf form, for a long long.
 * @param[in]     _value  the number.
 */
static
void
d_libc_text_number(
    struct dj_libc_text* _text,
    const char*          _form,
    long long            _value
)
{
    char digits[32];  // filled before it is read

    snprintf(digits,
             sizeof(digits),
             _form,
             _value);
    d_libc_text_put(_text,
                    digits);

    return;
}

/**
 * @brief Appends a name, or its first three letters.
 *
 * @param[in,out] _text   the text written to; marked full when it cannot hold
 *                        more.
 * @param[in]     _name   the name.
 * @param[in]     _short  nonzero for its first three letters.
 *
 * A name, or its first three letters.
 */
static
void
d_libc_text_name(
    struct dj_libc_text* _text,
    const char*          _name,
    int                  _short
)
{
    char cut[4] = { _name[0], _name[1], _name[2], '\0' };

    d_libc_text_put(_text,
                    _short ? cut : _name);

    return;
}

// defined below, after the conversions that call it
static
void
d_libc_strftime_into(
    struct dj_libc_text* _text,
    const char*          _format,
    const struct tm*     _tm
);

/**
 * @brief Appends a name or a date: %a %A %b %h %B %c %C %d %D %x %e %F %g
 *        %G.
 *
 * @param[in,out] _text  the text written to; marked full when it cannot hold
 *                       more.
 * @param[in]     _conv  the conversion character.
 * @param[in]     _tm    the broken-down time.
 */
static
void
d_libc_strftime_date(
    struct dj_libc_text* _text,
    char                 _conv,
    const struct tm*     _tm
)
{
    const long long year     = (long long)_tm->tm_year + 1900;
    const int       wday     = _tm->tm_wday;
    const char*     day      = d_libc_name(g_days,
                                           7,
                                           wday);
    const char*     month    = d_libc_name(g_months,
                                           12,
                                           _tm->tm_mon);
    long long       iso_year = 0;

    switch (_conv)
    {
        case 'a':
            d_libc_text_name(_text,
                             day,
                             1);
            break;
        case 'A':
            d_libc_text_name(_text,
                             day,
                             0);
            break;
        case 'b':
        case 'h':
            d_libc_text_name(_text,
                             month,
                             1);
            break;
        case 'B':
            d_libc_text_name(_text,
                             month,
                             0);
            break;
        case 'c':
            d_libc_strftime_into(_text,
                                 "%a %b %e %H:%M:%S %Y",
                                 _tm);
            break;
        case 'C':
            d_libc_text_number(_text,
                               "%02lld",
                               d_libc_floor_div(year,
                                                100));
            break;
        case 'd':
            d_libc_text_number(_text,
                               "%02lld",
                               _tm->tm_mday);
            break;
        case 'D':
        case 'x':
            d_libc_strftime_into(_text,
                                 "%m/%d/%y",
                                 _tm);
            break;
        case 'e':
            d_libc_text_number(_text,
                               "%2lld",
                               _tm->tm_mday);
            break;
        case 'F':
            d_libc_strftime_into(_text,
                                 "%Y-%m-%d",
                                 _tm);
            break;
        case 'g':
            (void)d_libc_iso_week(_tm,
                                  &iso_year);
            d_libc_text_number(_text,
                               "%02lld",
                               ((iso_year % 100) + 100) % 100);
            break;
        case 'G':
            (void)d_libc_iso_week(_tm,
                                  &iso_year); d_libc_text_number(_text,
                                                                 "%lld",
                                                                 iso_year);
            break;
    }

    return;
}

/**
 * @brief Appends a time of day, a day's place in its year or month, or white
 *        space: %H %I %j %m %M %n %p %r %R %S %t %T %X.
 *
 * @param[in,out] _text  the text written to; marked full when it cannot hold
 *                       more.
 * @param[in]     _conv  the conversion character.
 * @param[in]     _tm    the broken-down time.
 */
static
void
d_libc_strftime_time(
    struct dj_libc_text* _text,
    char                 _conv,
    const struct tm*     _tm
)
{
    switch (_conv)
    {
        case 'H':
            d_libc_text_number(_text,
                               "%02lld",
                               _tm->tm_hour);
            break;
        case 'I':
            d_libc_text_number(_text,
                               "%02lld",
                               ((_tm->tm_hour % 12) == 0)
                                   ? 12
                                   : _tm->tm_hour % 12);
            break;
        case 'j':
            d_libc_text_number(_text,
                               "%03lld",
                               _tm->tm_yday + 1);
            break;
        case 'm':
            d_libc_text_number(_text,
                               "%02lld",
                               _tm->tm_mon + 1);
            break;
        case 'M':
            d_libc_text_number(_text,
                               "%02lld",
                               _tm->tm_min);
            break;
        case 'n':
            d_libc_text_put(_text,
                            "\n");
            break;
        case 'p':
            d_libc_text_put(_text,
                            (_tm->tm_hour < 12) ? "AM" : "PM");
            break;
        case 'r':
            d_libc_strftime_into(_text,
                                 "%I:%M:%S %p",
                                 _tm);
            break;
        case 'R':
            d_libc_strftime_into(_text,
                                 "%H:%M",
                                 _tm);
            break;
        case 'S':
            d_libc_text_number(_text,
                               "%02lld",
                               _tm->tm_sec);
            break;
        case 't':
            d_libc_text_put(_text,
                            "\t");
            break;
        case 'T':
        case 'X':
            d_libc_strftime_into(_text,
                                 "%H:%M:%S",
                                 _tm);
            break;
    }

    return;
}

/**
 * @brief Appends a week, a year, the zone or a '%': %u %U %V %w %W %y %Y %z
 *        %Z %%.
 *
 * @param[in,out] _text  the text written to; marked full when it cannot hold
 *                       more.
 * @param[in]     _conv  the conversion character.
 * @param[in]     _tm    the broken-down time.
 *
 * Any other conversion is written as it stands, with its '%'.
 */
static
void
d_libc_strftime_rest(
    struct dj_libc_text* _text,
    char                 _conv,
    const struct tm*     _tm
)
{
    const long long year     = (long long)_tm->tm_year + 1900;
    const int       wday     = _tm->tm_wday;
    long long       iso_year = 0;
    const char      other[3] = { '%', _conv, '\0' };

    switch (_conv)
    {
        case 'u':
            d_libc_text_number(_text,
                               "%lld",
                               (wday == 0) ? 7 : wday);
            break;
        case 'U':
            d_libc_text_number(_text,
                               "%02lld",
                               (_tm->tm_yday + 7 - wday) / 7);
            break;
        case 'V':
            d_libc_text_number(_text,
                               "%02lld",
                               d_libc_iso_week(_tm,
                                               &iso_year));
            break;
        case 'w':
            d_libc_text_number(_text,
                               "%lld",
                               wday);
            break;
        case 'W':
            d_libc_text_number(_text,
                               "%02lld",
                               (_tm->tm_yday + 7 - (wday + 6) % 7) / 7);
            break;
        case 'y':
            d_libc_text_number(_text,
                               "%02lld",
                               ((year % 100) + 100) % 100);
            break;
        case 'Y':
            d_libc_text_number(_text,
                               "%lld",
                               year);
            break;
        case 'z':
            d_libc_text_put(_text,
                            "+0000");
            break;
        case 'Z':
            d_libc_text_put(_text,
                            "UTC");
            break;
        case '%':
            d_libc_text_put(_text,
                            "%");
            break;
        default:
            d_libc_text_put(_text,
                            other);
            break;
    }

    return;
}

/**
 * @brief Appends one of strftime's conversions, in the C locale.
 *
 * @param[in,out] _text  the text written to; marked full when it cannot hold
 *                       more.
 * @param[in]     _conv  the conversion character.
 * @param[in]     _tm    the broken-down time.
 *
 * Each group of conversions has a helper of its own. An unknown one is
 * written as it stands, with its '%'.
 */
static
void
d_libc_strftime_one(
    struct dj_libc_text* _text,
    char                 _conv,
    const struct tm*     _tm
)
{
    // a name or a date
    if ( (_conv != '\0') &&
         (strchr("aAbhBcCdDxeFgG",
                 _conv) != NULL) )
    {
        d_libc_strftime_date(_text,
                             _conv,
                             _tm);

        return;
    }

    // a time of day, a day's place in its year or month, or white space
    if ( (_conv != '\0') &&
         (strchr("HIjmMnprRStTX",
                 _conv) != NULL) )
    {
        d_libc_strftime_time(_text,
                             _conv,
                             _tm);

        return;
    }

    d_libc_strftime_rest(_text,
                         _conv,
                         _tm);

    return;
}

/**
 * @brief Appends a strftime format's text, its conversions converted.
 *
 * @param[in,out] _text    the text written to; marked full when it cannot hold
 *                         more.
 * @param[in]     _format  the format.
 * @param[in]     _tm      the broken-down time.
 *
 * Its text as it stands, its conversions converted; the modifiers E and O
 * change nothing in the C locale.
 */
static
void
d_libc_strftime_into(
    struct dj_libc_text* _text,
    const char*          _format,
    const struct tm*     _tm
)
{
    for (const char* f = _format; *f != '\0'; ++f)
    {
        if (*f != '%')
        {
            const char one[2] = { *f, '\0' };

            d_libc_text_put(_text,
                            one);

            continue;
        }

        ++f;

        if ( (*f == 'E') ||
             (*f == 'O') )
        {
            ++f;
        }

        if (*f == '\0')
        {
            d_libc_text_put(_text,
                            "%");

            break;
        }

        d_libc_strftime_one(_text,
                            *f,
                            _tm);
    }

    return;
}

/*
strftime
  As C's strftime.
*/
size_t
strftime(
    char*            _buffer,
    size_t           _capacity,
    const char*      _format,
    const struct tm* _tm
)
{
    struct dj_libc_text text = { _buffer, _capacity, 0u, 0 };

    if ( (_capacity == 0u)  ||
         (_format == NULL)  ||
         (_tm == NULL) )
    {
        return 0u;
    }

    d_libc_strftime_into(&text,
                         _format,
                         _tm);
    _buffer[text.length] = '\0';

    return text.full ? 0u : text.length;
}

/*
asctime_r
  C's own form: "Sun Sep 16 01:03:52 1973\n"; NULL, with EOVERFLOW, for a
year past four digits, which the 26 bytes cannot hold
*/
char*
asctime_r(
    const struct tm* _tm,
    char*            _buffer
)
{
    if ( (_tm == NULL) ||
         (_buffer == NULL) )
    {
        errno = EINVAL;

        return NULL;
    }

    const int n = snprintf(_buffer, 26u, "%.3s %.3s%3d %.2d:%.2d:%.2d %d\n",
                           d_libc_name(g_days,
                                       7,
                                       _tm->tm_wday),
                           d_libc_name(g_months,
                                       12,
                                       _tm->tm_mon),
                           _tm->tm_mday, _tm->tm_hour, _tm->tm_min,
                           _tm->tm_sec, 1900 + _tm->tm_year);

    if ( (n < 0) ||
         (n >= 26) )
    {
        errno = EOVERFLOW;

        return NULL;
    }

    return _buffer;
}

/*
asctime
  As C's asctime.
*/
char*
asctime(
    const struct tm* _tm
)
{
    static char held[26];  // filled before it is read

    return asctime_r(_tm,
                     held);
}

/*
ctime_r
  As C's ctime_r.
*/
char*
ctime_r(
    const time_t* _timer,
    char*         _buffer
)
{
    struct tm tm = {0};

    return (localtime_r(_timer,
                        &tm) == NULL) ? NULL
                                              : asctime_r(&tm,
                                                          _buffer);
}

/*
ctime
  As C's ctime.
*/
char*
ctime(
    const time_t* _timer
)
{
    static char held[26];  // filled before it is read

    return ctime_r(_timer,
                   held);
}
