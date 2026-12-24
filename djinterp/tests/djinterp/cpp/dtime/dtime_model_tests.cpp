/*******************************************************************************
* djinterp [dtime]                                         dtime_model_tests.cpp
*
*   dtime's calendar against one worked out here. A day is a number of days
* since 1970, and its year, month, week and weekday are counted from that
* number, so the two share no code and no library. Random times are written by a
* format, as this file writes them, and read back by d_strptime; what the format
* doesn't say is to be left alone, and what it does say settles the rest.
*   In DTest's C face, built at C++11, C++17 and C++23.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/djinterp/cpp/dtime/dtime_model_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

// std
#include <cctype>   // std::toupper
#include <cstddef>  // std::size_t
#include <cstdio>   // std::printf, std::snprintf
#include <cstring>  // std::strlen
#include <ctime>    // std::tm, std::time_t
#include <random>   // std::mt19937
#include <string>   // std::string
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/c/dtime.h"
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
NS_TESTING

namespace
{
    const char* const DAYS[]   = { "Sunday", "Monday", "Tuesday", "Wednesday",
                                   "Thursday", "Friday", "Saturday" };
    const char* const MONTHS[] = { "January", "February", "March", "April",
                                   "May", "June", "July", "August",
                                   "September", "October", "November",
                                   "December" };

    // UNSET
    //   constant: what a field holds before it is read into.
    constexpr int UNSET = -77;

    // leap
    //   function: whether a year has a day more.
    bool
    leap(
        int _year
    )
    {
        return ( ( ((_year % 4) == 0) &&
                   ((_year % 100) != 0) ) ||
                 ((_year % 400) == 0) );
    }

    // month_days
    //   function: how many days a month has, January being 0.
    int
    month_days(
        int _year,
        int _month
    )
    {
        static const int DAYS_IN[] = { 31, 28, 31, 30, 31, 30,
                                       31, 31, 30, 31, 30, 31 };

        return DAYS_IN[_month] + (((_month == 1) && (leap(_year))) ? 1 : 0);
    }

    // moment
    //   struct: a time, every way it can be told.
    struct moment
    {
        re_std::int64_t seconds;  // since 1970
        int          year;
        int          month;    // from 0
        int          day;      // from 1
        int          yday;     // from 0
        int          wday;     // from Sunday
        int          hour;
        int          minute;
        int          second;
    };

    // told
    //   function: a number of seconds since 1970 as a date and a time, by
    // counting years and months.
    moment
    told(
        re_std::int64_t _seconds
    )
    {
        moment       out  = { _seconds, 1970, 0, 1, 0, 0, 0, 0, 0 };
        re_std::int64_t days = _seconds / 86400;
        int          rest = static_cast<int>(_seconds % 86400);

        out.hour   = rest / 3600;
        out.minute = (rest / 60) % 60;
        out.second = rest % 60;

        // 1970 began on a Thursday
        out.wday = static_cast<int>((days + 4) % 7);

        while (days >= (leap(out.year) ? 366 : 365))
        {
            days -= (leap(out.year) ? 366 : 365);
            ++out.year;
        }

        out.yday = static_cast<int>(days);

        while (days >= month_days(out.year, out.month))
        {
            days -= month_days(out.year, out.month);
            ++out.month;
        }

        out.day = static_cast<int>(days) + 1;

        return out;
    }

    // number
    //   function: a number in so many digits.
    std::string
    number(
        int  _value,
        int  _digits,
        char _pad
    )
    {
        std::string out = std::to_string(_value);

        while (static_cast<int>(out.size()) < _digits)
        {
            out.insert(out.begin(), _pad);
        }

        return out;
    }

    // week
    //   function: the week of the year, from the first day of the year that is
    // so called: the days before it are week 0.
    int
    week(
        const moment& _at,
        int           _first
    )
    {
        const int since = (_at.wday - _first + 7) % 7;

        return (_at.yday + 7 - since) / 7;
    }

    // written
    //   function: a time by a format, each conversion as POSIX words it, or in
    // capitals.
    std::string
    written(
        const moment& _at,
        const char*   _format,
        bool          _loud = false
    )
    {
        std::string out;
        const int   twelve = ((_at.hour % 12) == 0) ? 12 : (_at.hour % 12);

        for (const char* at = _format; *at != '\0'; ++at)
        {
            if (*at != '%')
            {
                out += *at;
                continue;
            }

            ++at;

            // a modifier changes nothing in the C locale
            if ( (*at == 'E') ||
                 (*at == 'O') )
            {
                ++at;
            }

            const std::size_t before = out.size();

            switch (*at)
            {
                case 'a': out += std::string(DAYS[_at.wday], 3u);        break;
                case 'A': out += DAYS[_at.wday];                         break;
                case 'b':
                case 'h': out += std::string(MONTHS[_at.month], 3u);     break;
                case 'B': out += MONTHS[_at.month];                      break;
                case 'C': out += number(_at.year / 100, 2, '0');         break;
                case 'd': out += number(_at.day, 2, '0');                break;
                case 'e': out += number(_at.day, 2, ' ');                break;
                case 'H': out += number(_at.hour, 2, '0');               break;
                case 'k': out += number(_at.hour, 2, ' ');               break;
                case 'I': out += number(twelve, 2, '0');                 break;
                case 'l': out += number(twelve, 2, ' ');                 break;
                case 'j': out += number(_at.yday + 1, 3, '0');           break;
                case 'm': out += number(_at.month + 1, 2, '0');          break;
                case 'M': out += number(_at.minute, 2, '0');             break;
                case 'n': out += '\n';                                   break;
                case 't': out += '\t';                                   break;
                case 'p': out += (_at.hour < 12) ? "AM" : "PM";          break;
                case 'P': out += (_at.hour < 12) ? "am" : "pm";          break;
                case 'S': out += number(_at.second, 2, '0');             break;
                case 'u': out += number((_at.wday == 0) ? 7 : _at.wday, 1,
                                        '0');                            break;
                case 'w': out += number(_at.wday, 1, '0');               break;
                case 'U': out += number(week(_at, 0), 2, '0');           break;
                case 'W': out += number(week(_at, 1), 2, '0');           break;
                case 'y': out += number(_at.year % 100, 2, '0');         break;
                case 'Y': out += number(_at.year, 4, '0');               break;
                case 'z': out += "+0130";                                break;
                case 'Z': out += "UTC";                                  break;
                case '%': out += '%';                                    break;
                case 'c': out += written(_at, "%a %b %e %H:%M:%S %Y");   break;
                case 'D':
                case 'x': out += written(_at, "%m/%d/%y");               break;
                case 'r': out += written(_at, "%I:%M:%S %p");            break;
                case 'R': out += written(_at, "%H:%M");                  break;
                case 'T':
                case 'X': out += written(_at, "%H:%M:%S");               break;
                default:                                                 break;
            }

            for (std::size_t i = before; (_loud) && (i < out.size()); ++i)
            {
                out[i] = static_cast<char>(std::toupper(
                    static_cast<unsigned char>(out[i])));
            }
        }

        return out;
    }

    // blank
    //   function: a struct tm nothing has been read into.
    std::tm
    blank()
    {
        std::tm out = std::tm();

        out.tm_sec   = UNSET;
        out.tm_min   = UNSET;
        out.tm_hour  = UNSET;
        out.tm_mday  = UNSET;
        out.tm_mon   = UNSET;
        out.tm_year  = UNSET;
        out.tm_wday  = UNSET;
        out.tm_yday  = UNSET;
        out.tm_isdst = UNSET;

        return out;
    }

    // DGives
    //   enum: which of a time's fields a format gives, or settles.
    enum DGives : unsigned
    {
        YEAR   = 0x01u,
        MONTH  = 0x02u,
        DAY    = 0x04u,
        YDAY   = 0x08u,
        WDAY   = 0x10u,
        HOUR   = 0x20u,
        MINUTE = 0x40u,
        SECOND = 0x80u,
        DATE   = 0x1fu,
        CLOCK  = 0xe0u,
        ALL    = 0xffu
    };

    // sample
    //   struct: a format, and the fields it gives.
    struct sample
    {
        const char* format;
        unsigned    gives;
    };

    // read_as
    //   function: whether a struct tm holds a time's fields where they were
    // given, and nothing where they weren't.
    bool
    read_as(
        const std::tm& _tm,
        const moment&  _at,
        unsigned       _gives
    )
    {
        const auto field = [_gives](unsigned _which, int _read, int _value)
        {
            return (_read == ((_gives & _which) ? _value : UNSET));
        };

        return ( (field(YEAR, _tm.tm_year, _at.year - 1900))  &&
                 (field(MONTH, _tm.tm_mon, _at.month))        &&
                 (field(DAY, _tm.tm_mday, _at.day))           &&
                 (field(YDAY, _tm.tm_yday, _at.yday))         &&
                 (field(WDAY, _tm.tm_wday, _at.wday))         &&
                 (field(HOUR, _tm.tm_hour, _at.hour))         &&
                 (field(MINUTE, _tm.tm_min, _at.minute))      &&
                 (field(SECOND, _tm.tm_sec, _at.second))      &&
                 (_tm.tm_isdst == UNSET) );
    }

    // random_moment
    //   function: a time between 1970 and 2898.
    moment
    random_moment(
        std::mt19937& _random
    )
    {
        const re_std::int64_t days = static_cast<re_std::int64_t>(
            _random() % 339000u);

        return told((days * 86400) +
                    static_cast<re_std::int64_t>(_random() % 86400u));
    }

    // SAMPLES
    //   constant: formats, whose conversions among them are all there are but
    // %D, %x and %y without a century: tests_dtime_model_strptime_years.
    const sample SAMPLES[] =
    {
        { "%Y-%m-%d %H:%M:%S", ALL },
        { "%c", ALL },
        { "%a %b %e %H:%M:%S %Y", ALL },
        { "%A, %d %B %Y at %I:%M:%S %p", ALL },
        { "%h %d %Y%n%l:%M:%S%t%P", ALL },
        { "%Y%m%d%H%M%S", ALL },
        { "%j %Y, %T", ALL },
        { "%C%y/%m/%d %X", ALL },
        { "%m/%d %y %C %T", ALL },
        { "%Y %U %w, %T", ALL },
        { "%Y %U %a, %T", ALL },
        { "week %W of %Y, day %u, %r", ALL },
        { "%u %W %Y %T", ALL },
        { "%Y-%m-%dT%H:%M:%S%z", ALL },
        { "%Y-%m-%d %T %Z", ALL },
        { "%EY-%Om-%Od %OH:%OM:%OS", ALL },
        { "100%% %Y %m %d %k %M %S", ALL },
        { "%Y-%m-%d", DATE },
        { "%d.%m.%Y", DATE },
        { "%j/%Y", DATE },
        { "%R", HOUR | MINUTE },
        { "%T", CLOCK },
        { "%p %I", HOUR },
        { "%B", MONTH },
        { "%A", WDAY },
        { "%d %b", DAY | MONTH },
        { "%Y", YEAR },
        { "%M:%S", MINUTE | SECOND },
        { "%z", 0u },
        { "%Z", 0u }
    };
}

/*
tests_dtime_model_strptime
  Writes 400 random times by each of thirty formats and reads them back.
  Tests the following:
  - every field the format gives, or that what it gives settles
  - every other field left as it was
  - all of the text read, and what follows it not
  - names in any case, and white space of any length where the format has some
*/
static
bool
tests_dtime_model_strptime()
{
    std::mt19937 random(1u);

    for (const sample& each : SAMPLES)
    {
        for (int i = 0; i < 400; ++i)
        {
            const moment at    = random_moment(random);
            std::string  text  = written(at, each.format, ((i % 4) == 1));
            std::tm      tm    = blank();

            if ((i % 4) == 0)
            {
                // a space of the format's may be any run of them
                std::string other;

                for (char letter : text)
                {
                    other += ((letter == ' ') || (letter == '\n'))
                                 ? std::string(" \t ")
                                 : std::string(1u, letter);
                }

                text = other;
            }

            const std::string more = text + "|more";
            const char* const end  = d_strptime(more.c_str(), each.format,
                                                &tm);
            const std::size_t took = (each.format[1] == 'Z') ||
                                     (std::string(each.format).find("%Z") !=
                                      std::string::npos)
                                         ? more.size()
                                         : text.size();

            if ( (!end)                        ||
                 (end != more.c_str() + took)  ||
                 (!read_as(tm, at, each.gives)) )
            {
                std::printf("  '%s' by '%s'\n", text.c_str(), each.format);
            }

            D_TEST_REQUIRE(end == more.c_str() + took);
            D_TEST_REQUIRE(read_as(tm, at, each.gives));
        }
    }

    return true;
}

/*
tests_dtime_model_strptime_years
  Years of two digits, with and without their century.
  Tests the following:
  - the 2000s below 69 and the 1900s from it
  - %C's century over that, and %Y over both, whichever comes first
*/
static
bool
tests_dtime_model_strptime_years()
{
    for (int year = 0; year < 100; ++year)
    {
        const std::string two = number(year, 2, '0');
        std::tm           tm  = blank();

        D_TEST_REQUIRE(d_strptime(two.c_str(), "%y", &tm));
        D_TEST_REQUIRE(tm.tm_year == ((year < 69) ? (100 + year) : year));

        D_TEST_REQUIRE(d_strptime(("17 " + two).c_str(), "%C %y", &tm));
        D_TEST_REQUIRE(tm.tm_year == 1700 + year - 1900);

        D_TEST_REQUIRE(d_strptime((two + " 1666").c_str(), "%y %Y", &tm));
        D_TEST_REQUIRE(tm.tm_year == 1666 - 1900);

        D_TEST_REQUIRE(d_strptime(("1666 " + two + " 21").c_str(), "%Y %y %C",
                                  &tm));
        D_TEST_REQUIRE(tm.tm_year == 1666 - 1900);
    }

    return true;
}

/*
tests_dtime_model_strptime_refused
  Text that is not what the format says.
  Tests the following:
  - a number out of its range, or not one
  - a day its year doesn't have, by its month, its number or its week
  - what doesn't agree with the rest
  - conversions there are none of
*/
static
bool
tests_dtime_model_strptime_refused()
{
    static const char* const WRONG[][2] =
    {
        { "13", "%m/" },
        { "00", "%m" },
        { "x1", "%d" },
        { "32", "%d/" },
        { "24", "%H:" },
        { "13", "%I:" },
        { "0", "%I" },
        { "60", "%M:" },
        { "61", "%S:" },
        { "8", "%u" },
        { "7", "%w" },
        { "367", "%j " },
        { "000", "%j" },
        { "54", "%U " },
        { "Mun", "%a" },
        { "Janember", "%b %d" },
        { "am", "%Q" },
        { "noon", "%p" },
        { "2026-02-29", "%Y-%m-%d" },
        { "2026-04-31", "%Y-%m-%d" },
        { "1900-02-29", "%Y-%m-%d" },
        { "366 2026", "%j %Y" },
        { "2026-03-01 059", "%Y-%m-%d %j" },
        { "+24:00", "%z" },
        { "+1", "%z" },
        { "+0160", "%z" },
        { "2026/01", "%Y-%m" },
        { "", "%Y" },
        { "12", "%" },
        { "5", "%i" }
    };

    for (const auto& each : WRONG)
    {
        std::tm           tm  = blank();
        const char* const end = d_strptime(each[0], each[1], &tm);

        if (end)
        {
            std::printf("  '%s' was read by '%s'\n", each[0], each[1]);
        }

        D_TEST_REQUIRE(end == D_NULLPTR);
    }

    std::tm tm = blank();

    D_TEST_REQUIRE(d_strptime(D_NULLPTR, "%Y", &tm) == D_NULLPTR);
    D_TEST_REQUIRE(d_strptime("2026", D_NULLPTR, &tm) == D_NULLPTR);
    D_TEST_REQUIRE(d_strptime("2026", "%Y", D_NULLPTR) == D_NULLPTR);

    // and what looks wrong and isn't
    D_TEST_REQUIRE(d_strptime("2024-02-29", "%Y-%m-%d", &tm));
    D_TEST_REQUIRE(d_strptime("2000-02-29", "%Y-%m-%d", &tm));
    D_TEST_REQUIRE(d_strptime("366 2024", "%j %Y", &tm));
    D_TEST_REQUIRE(d_strptime("23:59:60", "%T", &tm));
    D_TEST_REQUIRE(tm.tm_sec == 60);
    D_TEST_REQUIRE(d_strptime("Z", "%z", &tm));
    D_TEST_REQUIRE(d_strptime("-05:30", "%z", &tm));
    D_TEST_REQUIRE(d_strptime("+07", "%z", &tm));

    // a digit is read while the value can still fit
    const char* const text = "123";

    D_TEST_REQUIRE(d_strptime(text, "%m", &tm) == text + 2);
    D_TEST_REQUIRE(tm.tm_mon == 11);

    return true;
}

/*
tests_dtime_model_timegm
  Turns 20,000 random times into seconds and back, with fields out of their
ranges.
  Tests the following:
  - the seconds since 1970, a field too large or negative carried into the next
  - the fields as they are once carried, the weekday and the day of the year
    with them
  - d_gmtime of the seconds: the same fields
*/
static
bool
tests_dtime_model_timegm()
{
    std::mt19937 random(2u);

    for (int i = 0; i < 20000; ++i)
    {
        // some way from both ends, for the fields below carry it about
        const moment at     = told((random_moment(random).seconds %
                                    re_std::int64_t{ 25000000000 }) +
                                   re_std::int64_t{ 1000000000 });
        const int    months = static_cast<int>(random() % 49u) - 24;
        const int    hours  = static_cast<int>(random() % 201u) - 100;
        const int    secs   = static_cast<int>(random() % 20001u) - 10000;
        std::tm      tm     = std::tm();

        // the same time told otherwise: months given to the year, and hours
        // and seconds taken from elsewhere
        const int    all    = (at.year * 12) + at.month - months;

        tm.tm_year = (all / 12) - 1900;
        tm.tm_mon  = (all % 12) + months;
        tm.tm_mday = at.day;
        tm.tm_hour = at.hour + hours;
        tm.tm_min  = at.minute;
        tm.tm_sec  = at.second + secs;

        const moment      real = told(at.seconds +
                                      (re_std::int64_t{ hours } * 3600) + secs);
        const std::time_t time = d_timegm(&tm);
        std::tm           back = std::tm();

        D_TEST_REQUIRE(static_cast<re_std::int64_t>(time) == real.seconds);
        D_TEST_REQUIRE(tm.tm_year == real.year - 1900);
        D_TEST_REQUIRE(tm.tm_mon == real.month);
        D_TEST_REQUIRE(tm.tm_mday == real.day);
        D_TEST_REQUIRE(tm.tm_yday == real.yday);
        D_TEST_REQUIRE(tm.tm_wday == real.wday);
        D_TEST_REQUIRE(tm.tm_hour == real.hour);
        D_TEST_REQUIRE(tm.tm_min == real.minute);
        D_TEST_REQUIRE(tm.tm_sec == real.second);

        D_TEST_REQUIRE(d_gmtime(&time, &back) == &back);
        D_TEST_REQUIRE(back.tm_year == tm.tm_year);
        D_TEST_REQUIRE(back.tm_yday == tm.tm_yday);
        D_TEST_REQUIRE(back.tm_wday == tm.tm_wday);
        D_TEST_REQUIRE(back.tm_hour == tm.tm_hour);
        D_TEST_REQUIRE(back.tm_sec == tm.tm_sec);
    }

    D_TEST_REQUIRE(d_timegm(D_NULLPTR) == static_cast<std::time_t>(-1));

    return true;
}

/*
tests_dtime_model_strftime
  Writes random times by d_strftime_s and as this file does.
  Tests the following:
  - the same text from both, by the conversions C has
  - nothing, where it doesn't fit
*/
static
bool
tests_dtime_model_strftime()
{
    static const char* const FORMATS[] =
    {
        "%Y-%m-%d %H:%M:%S", "%a %A %b %B", "%I:%M %p", "%j %U %W %w", "%y %%",
        "%d %m", "%c"
    };
    std::mt19937 random(3u);

    for (const char* format : FORMATS)
    {
        for (int i = 0; i < 300; ++i)
        {
            const moment      at   = random_moment(random);
            const std::string text = written(at, format);
            std::tm           tm   = std::tm();
            char              out[80];

            tm.tm_year = at.year - 1900;
            tm.tm_mon  = at.month;
            tm.tm_mday = at.day;
            tm.tm_yday = at.yday;
            tm.tm_wday = at.wday;
            tm.tm_hour = at.hour;
            tm.tm_min  = at.minute;
            tm.tm_sec  = at.second;

            D_TEST_REQUIRE(d_strftime_s(out, sizeof(out), format, &tm) ==
                           static_cast<int>(text.size()));
            D_TEST_REQUIRE(text == out);
            D_TEST_REQUIRE(d_strftime_s(out, text.size(), format, &tm) == 0);
        }
    }

    return true;
}

/*
tests_dtime_model_clock
  The calendar clock.
  Tests the following:
  - d_timespec_get of TIME_UTC gives the time time() does, to a second or so
  - another base, or nowhere to put it, refused
*/
static
bool
tests_dtime_model_clock()
{
    struct timespec now = { 0, 0 };

#if defined(TIME_UTC)
    constexpr int   UTC = TIME_UTC;
#else
    constexpr int   UTC = 1;
#endif
    const std::time_t before = std::time(D_NULLPTR);

    D_TEST_REQUIRE(d_timespec_get(&now, UTC) == UTC);

    const std::time_t after = std::time(D_NULLPTR);

    D_TEST_REQUIRE(now.tv_sec >= before - 1);
    D_TEST_REQUIRE(now.tv_sec <= after + 1);
    D_TEST_REQUIRE(d_timespec_is_valid(&now) != 0);
    D_TEST_REQUIRE(d_timespec_get(&now, UTC + 1000) == 0);
    D_TEST_REQUIRE(d_timespec_get(D_NULLPTR, UTC) == 0);

    return true;
}

NS_END  // testing
NS_END  // djinterp

int
main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec ROWS[] =
    {
        D_TEST_CASE(tests_dtime_model_strptime,
                    "times written by a format and read back"),
        D_TEST_CASE(tests_dtime_model_strptime_years,
                    "years of two digits"),
        D_TEST_CASE(tests_dtime_model_strptime_refused,
                    "text that isn't what the format says"),
        D_TEST_CASE(tests_dtime_model_timegm,
                    "times as seconds and back"),
        D_TEST_CASE(tests_dtime_model_strftime,
                    "times written by the library"),
        D_TEST_CASE(tests_dtime_model_clock,
                    "the calendar clock")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "dtime",
          "dtime's calendar against one worked out here",
          ROWS,
          sizeof(ROWS) / sizeof(ROWS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "dtime",
        "dtime against a calendar of the test's own",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "dtime model",
                              modules,
                              1);
}
