/*******************************************************************************
* djinterp [re_std]                                             chrono_tests.cpp
*
*   re_std's <chrono> above its core of durations and clocks: the calendar over
* the whole of its range, the time of a day, the clocks with and without leap
* seconds, what the formatters and << write, and what parse reads.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/chrono/chrono_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
// std
#include <cstddef>      // std::size_t
#include <cstdio>       // EOF
#include <locale>       // std::locale, std::numpunct, std::time_put
#include <set>          // std::set
#include <sstream>      // std::istringstream, std::ostringstream
#include <string>       // std::string
#include <type_traits>  // std::is_default_constructible, std::is_same
#include <vector>       // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/chrono/chrono"  // the module
#include "../../../../inc/re_std/cpp/format/format"  // the formatters
#include "../../../../inc/re_std/cpp/format/format_locale.hpp"   // a locale
#include "../../../../inc/re_std/cpp/chrono/chrono_ostream.hpp"  // <<
#include "../../../../inc/re_std/cpp/chrono/chrono_parse.hpp"    // parse


NS_DJINTERP
NS_TESTING

namespace
{
    namespace chrono = re_std::chrono;

    using chrono::December;
    using chrono::February;
    using chrono::January;
    using chrono::Monday;
    using chrono::Saturday;
    using chrono::Sunday;
    using chrono::Thursday;
    using chrono::last;
    using chrono::day;
    using chrono::hours;
    using chrono::milliseconds;
    using chrono::minutes;
    using chrono::month;
    using chrono::seconds;
    using chrono::year;

    typedef chrono::duration<int, re_std::ratio<1, 3> > thirds;
    typedef chrono::duration<double, re_std::milli>     real_milliseconds;

    // what a constant expression of C++11 can do
    static_assert(chrono::sys_days(year(2026)/12/24) ==
                      chrono::sys_days(chrono::days(20811)),
                  "from a date to a day");
    static_assert(chrono::year_month_day(
                      chrono::sys_days(chrono::days(20811))) ==
                      year(2026)/December/24,
                  "and back");
    static_assert(chrono::weekday(chrono::sys_days(year(2026)/12/24)) ==
                      Thursday,
                  "its weekday");
    static_assert(chrono::hh_mm_ss<milliseconds>(
                      milliseconds(-3725500)).minutes() ==
                      minutes(2),
                  "a time of a day");
    static_assert(chrono::hh_mm_ss<chrono::duration<
                      int, re_std::ratio<1, 1024> > >::fractional_width == 10,
                  "the figures of 1/1024");
    static_assert(chrono::hh_mm_ss<thirds>::fractional_width == 6,
                  "those of what has no end");
    static_assert(std::is_default_constructible<
                      re_std::formatter<chrono::system_clock::time_point,
                                        char> >::value,
                  "a time has a formatter");
    static_assert(!std::is_default_constructible<
                      re_std::formatter<chrono::steady_clock::time_point,
                                        char> >::value,
                  "one of steady_clock says nothing to a reader");

// Clang takes a literal without an underscore only at the level that std has it
#if ( !defined(__clang__) || RE_STD_LANG_IS_CPP20_OR_HIGHER )
    using namespace re_std::literals::chrono_literals;

    static_assert(2026y/12/24d == year(2026)/12/24,
                  "the literals of the calendar");
    static_assert(std::is_same<decltype(15d), day>::value,
                  "a day and not a duration of days");
#endif

    // written
    //   function: a value by a format string, or ! where that is an error.
    template<typename Type>
    std::string written(
        const char* _format,
        const Type& _value
    )
    {
        try
        {
            const re_std::string text =
                re_std::vformat(_format, re_std::make_format_args(_value));

            return std::string(text.data(), text.size());
        }
        catch (const re_std::format_error&)
        {
            return "!";
        }
    }

    // streamed
    //   function: a value as << writes it.
    template<typename Type>
    std::string streamed(
        const Type& _value
    )
    {
        std::ostringstream stream;

        stream << _value;

        return stream.str();
    }

    // read
    //   function: whether parse reads a value from a text.
    template<typename Type>
    bool read(
        const char* _text,
        const char* _format,
        Type&       _value
    )
    {
        std::istringstream stream(_text);

        stream >> chrono::parse(_format, _value);

        return !stream.fail();
    }

    // christmas_eve
    //   function: a time on 24 December 2026.
    chrono::sys_seconds christmas_eve(
        int _hours,
        int _minutes,
        int _seconds
    )
    {
        return chrono::sys_days(year(2026)/12/24) + hours(_hours) +
               minutes(_minutes) + seconds(_seconds);
    }

    // french
    //   class: a locale's names, as no system need have them.
    class french
        : public std::time_put<char>
    {
    protected:
        iter_type do_put(
            iter_type      _out,
            std::ios_base&,
            char,
            const std::tm* _time,
            char           _format,
            char
        ) const override
        {
            static const char* const months[] =
                {"janvier", "f\xC3\xA9vrier"};
            static const char* const weekdays[] =
                {"dimanche", "lundi", "mardi"};

            const std::string text =
                (_format == 'B')
                    ? months[_time->tm_mon % 2]
                    : ((_format == 'A') ? weekdays[_time->tm_wday % 3]
                                        : std::string(1, _format));

            for (std::size_t i = 0; i < text.size(); ++i)
            {
                *_out++ = text[i];
            }

            return _out;
        }
    };

    class comma
        : public std::numpunct<char>
    {
    protected:
        char do_decimal_point() const override
        {
            return ',';
        }
    };

    // ------------------------------------------------------------- calendar

    // every day that there is a year for: 23,936,166 of them
    bool tests_chrono_range()
    {
        const long long first =
            chrono::sys_days((year::min)()/1/1)
                .time_since_epoch().count();
        const long long end   =
            chrono::sys_days((year::max)()/12/31)
                .time_since_epoch().count();
        chrono::year_month_day date((year::min)()/1/1);
        unsigned               weekday =
            chrono::weekday(chrono::sys_days(date)).c_encoding();

        D_TEST_REQUIRE(first == -12687428);
        D_TEST_REQUIRE(end == 11248737);

        // the next day by hand, and by the count
        for (long long i = first; i <= end; ++i)
        {
            const chrono::sys_days count(
                chrono::days(static_cast<int>(i)));

            D_TEST_REQUIRE( (date.ok())                              &&
                            (chrono::year_month_day(count) == date)  &&
                            (chrono::sys_days(date) == count)        &&
                            (chrono::weekday(count).c_encoding() ==
                                 weekday) );

            weekday = (weekday + 1) % 7;

            if (date.day() != (date.year()/date.month()/last).day())
            {
                date = date.year()/date.month()/
                       day(static_cast<unsigned>(date.day()) + 1);
            }
            else if (i != end)
            {
                const chrono::year_month next =
                    date.year()/date.month() + chrono::months(1);

                date = next/1;
            }
        }

        return true;
    }

    bool tests_chrono_parts()
    {
        day late = day(31);

        ++late;
        D_TEST_REQUIRE(!late.ok());
        late -= chrono::days(2);
        D_TEST_REQUIRE( (late-- == day(30)) && (late == day(29)) );
        D_TEST_REQUIRE(December + chrono::months(1) == January);
        D_TEST_REQUIRE(January - chrono::months(14) == chrono::November);
        D_TEST_REQUIRE(January - December == chrono::months(1));
        D_TEST_REQUIRE( year(2024).is_leap() && (!year(2100).is_leap()) );
        D_TEST_REQUIRE(-year(5) == year(-5));
        D_TEST_REQUIRE(!year(-32768).ok());
        D_TEST_REQUIRE(Saturday + chrono::days(1) == Sunday);
        D_TEST_REQUIRE(Sunday - Monday == chrono::days(6));
        D_TEST_REQUIRE(chrono::weekday(7) == Sunday);
        D_TEST_REQUIRE(Sunday.iso_encoding() == 7);
        D_TEST_REQUIRE( (Monday[5].ok()) && (!Monday[6].ok()) );
        D_TEST_REQUIRE( (day(1) < day(2))   &&
                        (day(2) >= day(2))  &&
                        (day(1) != day(2)) );

        return true;
    }

    bool tests_chrono_dates()
    {
        const chrono::year_month_day date = year(2026)/December/24;

        // the three orders, and what is left out
        D_TEST_REQUIRE(December/24/2026 == date);
        D_TEST_REQUIRE(day(24)/12/2026 == date);
        D_TEST_REQUIRE(2026/(December/24) == date);
        D_TEST_REQUIRE((year(2026)/December)/day(24) == date);
        D_TEST_REQUIRE(year(2024)/February/last == year(2024)/2/29);
        D_TEST_REQUIRE(last/February/2023 == February/last/year(2023));
        D_TEST_REQUIRE((February/29).ok());
        D_TEST_REQUIRE(!(February/30).ok());
        D_TEST_REQUIRE(!(year(2023)/2/29).ok());
        D_TEST_REQUIRE(chrono::sys_days(year(2023)/2/29) ==
                       chrono::sys_days(year(2023)/3/1));

        // weekdays of a month
        D_TEST_REQUIRE(chrono::year_month_day(
                           year(2026)/chrono::November/Thursday[4]) ==
                       year(2026)/11/26);
        D_TEST_REQUIRE(chrono::year_month_day(
                           Monday[last]/chrono::May/2026) == year(2026)/5/25);
        D_TEST_REQUIRE((year(2026)/12/Thursday[5]).ok());
        D_TEST_REQUIRE(!(year(2026)/2/Thursday[5]).ok());
        D_TEST_REQUIRE(chrono::year_month_weekday(chrono::sys_days(date)) ==
                       year(2026)/12/Thursday[4]);

        // steps
        D_TEST_REQUIRE(date + chrono::months(2) == year(2027)/2/24);
        D_TEST_REQUIRE(date - chrono::months(24) == year(2024)/12/24);
        D_TEST_REQUIRE(date + chrono::years(1) == year(2027)/12/24);
        D_TEST_REQUIRE(year(2024)/January/last + chrono::months(1) ==
                       year(2024)/2/29);
        D_TEST_REQUIRE((year(2027)/1) - (year(2025)/11) == chrono::months(14));
        D_TEST_REQUIRE( (year(2026)/11/30 < date) &&
                        (date <= year(2026)/12/24) );

        chrono::year_month_day later = date;

        later += chrono::months(1);
        later -= chrono::years(3);
        D_TEST_REQUIRE(later == year(2024)/1/24);

        return true;
    }

    bool tests_chrono_hash()
    {
        std::set<std::size_t>                hashes;
        re_std::hash<chrono::year_month_day> hash;

        for (int i = 0; i < 1000; ++i)
        {
            hashes.insert(hash(chrono::year_month_day(
                                   chrono::sys_days(chrono::days(i)))));
        }

        D_TEST_REQUIRE(hashes.size() == 1000);
        D_TEST_REQUIRE(re_std::hash<seconds>()(seconds(5)) ==
                       re_std::hash<seconds::rep>()(5));

        return true;
    }

    // --------------------------------------------------------------- clocks

    bool tests_chrono_time_of_day()
    {
        const chrono::hh_mm_ss<milliseconds> time(
            milliseconds(-3725500));

        D_TEST_REQUIRE(time.is_negative());
        D_TEST_REQUIRE(time.hours() == hours(1));
        D_TEST_REQUIRE(time.seconds() == seconds(5));
        D_TEST_REQUIRE(time.subseconds() == milliseconds(500));
        D_TEST_REQUIRE(time.to_duration() == milliseconds(-3725500));
        D_TEST_REQUIRE(chrono::hh_mm_ss<thirds>(thirds(1))
                           .subseconds().count() == 333333);
        D_TEST_REQUIRE( (chrono::make12(hours(0)) == hours(12))         &&
                        (chrono::make12(hours(13)) == hours(1))         &&
                        (chrono::make24(hours(12), false) == hours(0))  &&
                        (chrono::make24(hours(1), true) == hours(13)) );
        D_TEST_REQUIRE( (chrono::is_am(hours(11))) &&
                        (chrono::is_pm(hours(12))) );

        return true;
    }

    bool tests_chrono_leap_seconds()
    {
        const chrono::sys_seconds midnight =
            chrono::sys_days(year(2017)/1/1);
        const chrono::utc_seconds after    =
            chrono::utc_clock::from_sys(midnight);
        const chrono::utc_seconds within   = after - seconds(1);

        D_TEST_REQUIRE(after.time_since_epoch() -
                           midnight.time_since_epoch() == seconds(27));
        D_TEST_REQUIRE(chrono::utc_clock::from_sys(midnight - seconds(1)) ==
                       after - seconds(2));
        D_TEST_REQUIRE(chrono::get_leap_second_info(within).is_leap_second);
        D_TEST_REQUIRE(!chrono::get_leap_second_info(after).is_leap_second);
        D_TEST_REQUIRE(chrono::get_leap_second_info(after).elapsed ==
                       seconds(27));

        // the second that system_clock has not is the last one before it
        D_TEST_REQUIRE(chrono::utc_clock::to_sys(within) ==
                       midnight - seconds(1));
        D_TEST_REQUIRE(chrono::utc_clock::to_sys(
                           chrono::utc_time<milliseconds>(within) +
                           milliseconds(500)) == midnight - milliseconds(1));

        return true;
    }

    bool tests_chrono_clock_cast()
    {
        const chrono::sys_seconds time = chrono::sys_days(year(2026)/12/24);

        // TAI is 37 seconds ahead of UTC, and GPS 18, each from its own epoch
        D_TEST_REQUIRE(chrono::clock_cast<chrono::tai_clock>(time)
                           .time_since_epoch() ==
                       time - chrono::sys_days(year(1958)/1/1) + seconds(37));
        D_TEST_REQUIRE(chrono::clock_cast<chrono::gps_clock>(time)
                           .time_since_epoch() ==
                       time - chrono::sys_days(year(1980)/1/6) + seconds(18));
        D_TEST_REQUIRE(chrono::clock_cast<chrono::system_clock>(
                           chrono::clock_cast<chrono::file_clock>(
                               chrono::clock_cast<chrono::tai_clock>(
                                   time))) == time);
        D_TEST_REQUIRE(chrono::clock_cast<chrono::system_clock>(time) ==
                       time);

        // all of them go on together
        const chrono::system_clock::time_point before =
            chrono::system_clock::now();
        const chrono::system_clock::duration   apart  =
            chrono::clock_cast<chrono::system_clock>(
                chrono::gps_clock::now()) - before;

        D_TEST_REQUIRE( (apart >= seconds(0)) && (apart < seconds(60)) );

        return true;
    }

    // ----------------------------------------------------------- formatters

    bool tests_chrono_format_durations()
    {
        D_TEST_REQUIRE(written("{}", milliseconds(42)) == "42ms");
        D_TEST_REQUIRE(written("{:=>8}", milliseconds(42)) == "====42ms");
        D_TEST_REQUIRE(written("{:6}|", minutes(5)) == "5min  |");
        D_TEST_REQUIRE(written("{}", chrono::weeks(2)) == "2[604800]s");
        D_TEST_REQUIRE(written("{}", thirds(4)) == "4[1/3]s");
        D_TEST_REQUIRE(written("{}", chrono::duration<char>(char(7))) ==
                       "7s");
        D_TEST_REQUIRE(written("{:%T}", hours(100)) == "100:00:00");
        D_TEST_REQUIRE(written("{:%I %p}", hours(37)) == "01 PM");
        D_TEST_REQUIRE(written("{:%j days}", hours(100)) == "4 days");
        D_TEST_REQUIRE(written("{:%S}", thirds(4)) == "01.333333");

        // the sign, once and first
        D_TEST_REQUIRE(written("{:%T}", seconds(-10000)) ==
                       "-02:46:40");
        D_TEST_REQUIRE(written("{:%M}", seconds(-10000)) == "-46");
        D_TEST_REQUIRE(written("{:at %Q%q}", seconds(-5)) == "!");
        D_TEST_REQUIRE(written("{:%Q%q}", (seconds::min)()) ==
                       "-9223372036854775808s");

        // floating-point numbers
        D_TEST_REQUIRE(written("{}", chrono::duration<double>(1234567.5)) ==
                       "1.23457e+06s");
        D_TEST_REQUIRE(written("{:%Q}", chrono::duration<double>(0.1)) ==
                       "0.1");
        D_TEST_REQUIRE(written("{:.3}", chrono::duration<double>(3.14159)) ==
                       "3.14s");
        D_TEST_REQUIRE(written("{:%S}", real_milliseconds(1234.5678)) ==
                       "01.235");
        D_TEST_REQUIRE(written("{:%T}", real_milliseconds(59999.9)) ==
                       "00:00:59.999");
        D_TEST_REQUIRE(written("{:.3}", seconds(5)) == "!");

        return true;
    }

    bool tests_chrono_format_dates()
    {
        const chrono::year_month_day date = year(2024)/12/30;

        D_TEST_REQUIRE(written("{}", date) == "2024-12-30");
        D_TEST_REQUIRE(written("{:*^14%F}", date) == "**2024-12-30**");
        D_TEST_REQUIRE(written("{:%a %A %b %B %d %e %j}", year(2024)/2/5) ==
                       "Mon Monday Feb February 05  5 036");
        D_TEST_REQUIRE(written("{:%G-W%V-%u %g %U %W %w}", date) ==
                       "2025-W01-1 25 52 53 1");
        D_TEST_REQUIRE(written("{:%C|%y|%Y|%D|%x}", date) ==
                       "20|24|2024|12/30/24|12/30/24");
        D_TEST_REQUIRE(written("{:%F|%C|%y}", year(-5)/1/2) ==
                       "-0005-01-02|-01|05");
        D_TEST_REQUIRE(written("{:%%%n%t%d}", day(7)) == "%\n\t07");

        // values that there are none of
        D_TEST_REQUIRE(written("{}", day(32)) == "32 is not a valid day");
        D_TEST_REQUIRE(written("{}", month(13)) ==
                       "13 is not a valid month");
        D_TEST_REQUIRE(written("{:%b}", month(13)) == "!");
        D_TEST_REQUIRE(written("{}", year(2023)/2/29) ==
                       "2023-02-29 is not a valid date");
        D_TEST_REQUIRE(written("{}", Monday[6]) ==
                       "Mon[6 is not a valid index]");

        // the others
        D_TEST_REQUIRE(written("{}", year(2024)/February/last) ==
                       "2024/Feb/last");
        D_TEST_REQUIRE(written("{:%F}", year(2024)/February/last) ==
                       "2024-02-29");
        D_TEST_REQUIRE(written("{}", year(2024)/2/Monday[last]) ==
                       "2024/Feb/Mon[last]");
        D_TEST_REQUIRE(written("{}", December/24) == "Dec/24");
        D_TEST_REQUIRE(written("{}", year(2024)/2) == "2024/Feb");

        // what a type has not
        D_TEST_REQUIRE(written("{:%H}", date) == "!");
        D_TEST_REQUIRE(written("{:%d}", January) == "!");
        D_TEST_REQUIRE(written("{:%Ed}", day(5)) == "!");
        D_TEST_REQUIRE(written("{:%}", day(5)) == "!");
        D_TEST_REQUIRE(written("{:%k}", day(5)) == "!");

        return true;
    }

    bool tests_chrono_format_times()
    {
        const chrono::sys_time<milliseconds> time =
            christmas_eve(10, 22, 5) + milliseconds(7);

        D_TEST_REQUIRE(written("{}", time) == "2026-12-24 10:22:05.007");
        D_TEST_REQUIRE(written("{}", chrono::sys_days(year(2026)/12/24)) ==
                       "2026-12-24");
        D_TEST_REQUIRE(written("{:%c|%r|%R|%X}", time) ==
                       "Thu Dec 24 10:22:05 2026|10:22:05 AM|10:22|10:22:05");
        D_TEST_REQUIRE(written("{:%Z %z %Ez}", time) == "UTC +0000 +00:00");
        D_TEST_REQUIRE(written("{}", chrono::sys_seconds(-seconds(1))) ==
                       "1969-12-31 23:59:59");

        const chrono::utc_seconds leap =
            chrono::utc_clock::from_sys(
                chrono::sys_seconds(chrono::sys_days(year(2017)/1/1))) -
            seconds(1);

        D_TEST_REQUIRE(written("{}", leap) == "2016-12-31 23:59:60");
        D_TEST_REQUIRE(written("{:%T %Z}",
                               chrono::clock_cast<chrono::tai_clock>(leap)) ==
                       "00:00:36 TAI");
        D_TEST_REQUIRE(written("{:%T %Z}",
                               chrono::clock_cast<chrono::gps_clock>(leap)) ==
                       "00:00:17 GPS");

        // a time of no zone, and with one
        const chrono::local_seconds local(seconds(3661));
        const re_std::string        name("EST");
        const seconds       offset(-18000);

        D_TEST_REQUIRE(written("{}", local) == "1970-01-01 01:01:01");
        D_TEST_REQUIRE(written("{:%Z}", local) == "!");
        D_TEST_REQUIRE(written("{:%H:%M %Z %z}",
                               chrono::local_time_format(local,
                                                         &name,
                                                         &offset)) ==
                       "01:01 EST -0500");
        D_TEST_REQUIRE(written("{}", chrono::local_time_format(local)) ==
                       "!");
        D_TEST_REQUIRE(written("{}",
                               chrono::hh_mm_ss<milliseconds>(
                                   milliseconds(-1500))) ==
                       "-00:00:01.500");

        return true;
    }

    bool tests_chrono_format_others()
    {
        // wide characters, a width that is an argument, and a range
        D_TEST_REQUIRE(re_std::format(L"{:%F}", year(2026)/12/24) ==
                       L"2026-12-24");
        D_TEST_REQUIRE(re_std::format("{:>{}%H}", hours(5), 4) == "  05");
        D_TEST_REQUIRE(re_std::format("{::%d}",
                                      std::vector<day>{day(1), day(2)}) ==
                       "[01, 02]");

    #if RE_STD_HAS_RTTI
        // a locale has a say where there is an L. Without RTTI libstdc++ takes
        // no facet of a program's.
        const std::locale names(std::locale(std::locale::classic(),
                                            new french),
                                new comma);

        D_TEST_REQUIRE(re_std::format(names, "{:L%A %B}", year(2026)/2/16) ==
                       "lundi f\xC3\xA9vrier");
        D_TEST_REQUIRE(re_std::format(names, "{:%A %B}", year(2026)/2/16) ==
                       "Monday February");
        D_TEST_REQUIRE(re_std::format(names,
                                      "{:L%S}",
                                      milliseconds(1500)) == "01,500");
    #endif

        return true;
    }

    // -------------------------------------------------------------- streams

    bool tests_chrono_stream()
    {
        D_TEST_REQUIRE(streamed(milliseconds(42)) == "42ms");
        D_TEST_REQUIRE(streamed(year(2026)/12/24) == "2026-12-24");
        D_TEST_REQUIRE(streamed(Monday[2]) == "Mon[2]");
        D_TEST_REQUIRE(streamed(chrono::sys_seconds(seconds(1))) ==
                       "1970-01-01 00:00:01");

        std::ostringstream stream;

        stream.fill('.');
        stream.width(6);
        stream << minutes(5);
        stream.precision(3);
        stream << ' ' << chrono::duration<double>(3.14159);
        D_TEST_REQUIRE(stream.str() == "..5min 3.14s");

    #if RE_STD_HAS_RTTI
        stream.imbue(std::locale(std::locale::classic(), new french));
        stream << ' ' << chrono::January;
        D_TEST_REQUIRE(stream.str() == "..5min 3.14s b");
    #endif

        std::wostringstream wide;

        wide << hours(3) << L' ' << day(24);
        D_TEST_REQUIRE(wide.str() == L"3h 24");

        return true;
    }

    bool tests_chrono_parse()
    {
        chrono::sys_time<milliseconds> time;
        chrono::year_month_day                 date = year(1)/1/1;
        seconds                        length(0);

        D_TEST_REQUIRE(read("2026-12-24 10:22:05.007", "%F %T", time));
        D_TEST_REQUIRE(time == christmas_eve(10, 22, 5) + milliseconds(7));
        D_TEST_REQUIRE(read("Thu dec 24 10:22:05 2026", "%c", time));
        D_TEST_REQUIRE(time == christmas_eve(10, 22, 5));
        D_TEST_REQUIRE(read("12/24/26 03:04:05 pm", "%D %r", time));
        D_TEST_REQUIRE(time == christmas_eve(15, 4, 5));

        // a date in its other forms
        D_TEST_REQUIRE( (read("2024-061", "%Y-%j", date)) &&
                        (date == year(2024)/3/1) );
        D_TEST_REQUIRE( (read("2025-W01-1", "%G-W%V-%u", date)) &&
                        (date == year(2024)/12/30) );
        D_TEST_REQUIRE( (read("2024 52 Monday", "%Y %U %A", date)) &&
                        (date == year(2024)/12/30) );
        D_TEST_REQUIRE( (read("691231", "%y%m%d", date)) &&
                        (date == year(1969)/12/31) );
        D_TEST_REQUIRE( (read("-0005-01-02", "%F", date)) &&
                        (date == year(-5)/1/2) );

        // what is wrong, contradicts itself or is not enough
        date = year(1)/1/1;
        D_TEST_REQUIRE(!read("2023-02-29", "%F", date));
        D_TEST_REQUIRE(!read("Mon 2026-12-24", "%a %F", date));
        D_TEST_REQUIRE(!read("2026-12", "%Y-%m", date));
        D_TEST_REQUIRE(!read("10", "%H", date));
        D_TEST_REQUIRE(!read("Marc 1 2026", "%b %d %Y", date));
        D_TEST_REQUIRE(date == year(1)/1/1);
        D_TEST_REQUIRE(!read("2026-12-24 03:04", "%F %I:%M", time));
        D_TEST_REQUIRE(!read("2016-12-31 23:59:60", "%F %T", time));

        // durations
        D_TEST_REQUIRE( (read("100:00:05", "%3H:%M:%S", length)) &&
                        (length == hours(100) + seconds(5)) );
        D_TEST_REQUIRE( (read("5 1", "%j %H", length)) &&
                        (length == hours(121)) );
        D_TEST_REQUIRE(!read("Mon", "%a", length));

        return true;
    }

    bool tests_chrono_parse_zones()
    {
        chrono::sys_seconds   time;
        chrono::local_seconds local;
        chrono::utc_seconds   utc;
        std::string           name;
        minutes       offset(0);
        std::istringstream    stream(
            "2026-12-24 10:22:05 +0130 Asia/Example|"
            "2026-12-24 10:22:05 -1:30|2017-01-01 08:59:60 +0900");

        stream >> chrono::parse(std::string("%F %T %z %Z|"),
                                time,
                                name,
                                offset);
        D_TEST_REQUIRE(stream.good());
        D_TEST_REQUIRE(time == christmas_eve(8, 52, 5));
        D_TEST_REQUIRE( (name == "Asia/Example") && (offset == minutes(90)) );

        stream >> chrono::parse("%F %T %Ez|", local, offset);
        D_TEST_REQUIRE(local.time_since_epoch() ==
                       christmas_eve(10, 22, 5).time_since_epoch());
        D_TEST_REQUIRE(offset == minutes(-90));

        // a minute of 61 seconds, in Tokyo
        stream >> chrono::parse("%F %T %z", utc);
        D_TEST_REQUIRE( (!stream.fail()) && (stream.peek() == EOF) );
        D_TEST_REQUIRE(written("{}", utc) == "2016-12-31 23:59:60");

        return true;
    }

}  // namespace

NS_END  // testing
NS_END  // djinterp

int main(
    int   _argc,
    char* _argv[]
)
{
    using namespace ::djinterp::testing;

    static const struct dj_test_case_spec CALENDAR[] =
    {
        D_TEST_CASE(tests_chrono_range, "every day of 65,535 years"),
        D_TEST_CASE(tests_chrono_parts, "days, months, years, weekdays"),
        D_TEST_CASE(tests_chrono_dates, "dates and their steps"),
        D_TEST_CASE(tests_chrono_hash, "hashes")
    };
    static const struct dj_test_case_spec CLOCKS[] =
    {
        D_TEST_CASE(tests_chrono_time_of_day, "the time of a day"),
        D_TEST_CASE(tests_chrono_leap_seconds, "leap seconds"),
        D_TEST_CASE(tests_chrono_clock_cast, "from clock to clock")
    };
    static const struct dj_test_case_spec FORMATTERS[] =
    {
        D_TEST_CASE(tests_chrono_format_durations, "durations"),
        D_TEST_CASE(tests_chrono_format_dates, "dates and their parts"),
        D_TEST_CASE(tests_chrono_format_times, "times of clocks"),
        D_TEST_CASE(tests_chrono_format_others, "wide, ranges, a locale")
    };
    static const struct dj_test_case_spec STREAMS[] =
    {
        D_TEST_CASE(tests_chrono_stream, "written"),
        D_TEST_CASE(tests_chrono_parse, "read"),
        D_TEST_CASE(tests_chrono_parse_zones, "read, with a zone")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "calendar",
          "the calendar",
          CALENDAR,
          sizeof(CALENDAR) / sizeof(CALENDAR[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR },
        { "clocks",
          "times of a day and clocks",
          CLOCKS,
          sizeof(CLOCKS) / sizeof(CLOCKS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR },
        { "formatters",
          "what a format string writes",
          FORMATTERS,
          sizeof(FORMATTERS) / sizeof(FORMATTERS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR },
        { "streams",
          "<< and parse",
          STREAMS,
          sizeof(STREAMS) / sizeof(STREAMS[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "chrono",
        "dates, times and clocks",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's <chrono>",
                              modules,
                              1);
}
