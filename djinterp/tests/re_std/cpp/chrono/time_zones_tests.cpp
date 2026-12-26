/*******************************************************************************
* djinterp [re_std]                                         time_zones_tests.cpp
*
*   The time zones of re_std's <chrono>: the files that they are read from, the
* rule that goes on where a file ends, the database and its list, times on a
* wall that are there once, twice or not at all, and what is written of them.
*   It brings its own zones. They are written into a folder where the program
* runs, and taken away at its end: what a system has changes several times a
* year.
*
*
* requires:  C++11 <--> C++26
* path:      /tests/re_std/cpp/chrono/time_zones_tests.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
// std
#include <cstddef>      // std::size_t
#include <cstdio>       // std::remove, std::snprintf
#include <cstdlib>      // _putenv_s, setenv
#include <exception>    // std::exception
#include <fstream>      // std::ofstream
#include <ios>          // std::ios
#include <sstream>      // std::ostringstream
#include <string>       // std::string
#include <type_traits>  // std::is_same, std::is_constructible
#include <vector>       // std::vector

#if defined(_WIN32)
    // std
    #include <direct.h>   // _mkdir, _rmdir
    #include <process.h>  // _getpid
#else
    // std
    #include <sys/stat.h>  // mkdir
    #include <unistd.h>    // getpid, rmdir
#endif

// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// re_std
#include "../../../../inc/re_std/cpp/chrono/chrono"  // the calendar, clocks
#include "../../../../inc/re_std/cpp/chrono/time_zones.hpp"      // the module
#include "../../../../inc/re_std/cpp/format/format"  // the formatters
#include "../../../../inc/re_std/cpp/chrono/chrono_ostream.hpp"  // <<


NS_DJINTERP
NS_TESTING

namespace
{
    // fixed_zone
    //   class: a zone of a program's own, which is so many minutes from UTC and
    // is a pointer to itself.
    class fixed_zone
    {
        re_std::chrono::minutes m_offset;

        template<typename Duration>
        struct seconds_and
        {
            typedef typename re_std::common_type<
                        Duration,
                        re_std::chrono::seconds>::type type;
        };

    public:
        explicit fixed_zone(
            re_std::chrono::minutes _offset
        )
            : m_offset(_offset)
        {}

        const fixed_zone* operator->() const
        {
            return this;
        }

        template<typename Duration>
        re_std::chrono::local_time<typename seconds_and<Duration>::type>
        to_local(
            const re_std::chrono::sys_time<Duration>& _time
        ) const
        {
            return re_std::chrono::local_time<
                       typename seconds_and<Duration>::type>(
                           _time.time_since_epoch() + m_offset);
        }

        template<typename Duration>
        re_std::chrono::sys_time<typename seconds_and<Duration>::type>
        to_sys(
            const re_std::chrono::local_time<Duration>& _time
        ) const
        {
            return re_std::chrono::sys_time<
                       typename seconds_and<Duration>::type>(
                           _time.time_since_epoch() - m_offset);
        }

        template<typename Duration>
        re_std::chrono::sys_info get_info(
            const re_std::chrono::sys_time<Duration>&
        ) const
        {
            re_std::chrono::sys_info info = re_std::chrono::sys_info();

            info.offset = m_offset;
            info.abbrev = "OWN";

            return info;
        }

        friend bool operator==(
            const fixed_zone& _left,
            const fixed_zone& _right
        )
        {
            return (_left.m_offset == _right.m_offset);
        }
    };
}

NS_END  // testing
NS_END  // djinterp

namespace re_std
{
namespace chrono
{

    // zoned_traits<fixed_zone>
    //   struct: the default of the zone above, and what names it has.
    template<>
    struct zoned_traits< ::djinterp::testing::fixed_zone>
    {
        static ::djinterp::testing::fixed_zone default_zone()
        {
            return ::djinterp::testing::fixed_zone(minutes(90));
        }

        static ::djinterp::testing::fixed_zone locate_zone(
            string_view _name
        )
        {
            return ::djinterp::testing::fixed_zone(
                       minutes(static_cast<int>(_name.size())));
        }
    };

}  // chrono
}  // re_std

NS_DJINTERP
NS_TESTING

namespace
{
    namespace chrono = re_std::chrono;

    using chrono::December;
    using chrono::January;
    using chrono::July;
    using chrono::March;
    using chrono::November;
    using chrono::October;
    using chrono::choose;
    using chrono::hours;
    using chrono::local_days;
    using chrono::local_info;
    using chrono::local_seconds;
    using chrono::milliseconds;
    using chrono::minutes;
    using chrono::month;
    using chrono::seconds;
    using chrono::sys_days;
    using chrono::sys_info;
    using chrono::sys_seconds;
    using chrono::time_zone;
    using chrono::year;
    using chrono::zoned_seconds;
    using chrono::zoned_time;

    typedef chrono::local_time<milliseconds> local_milliseconds;
    typedef chrono::sys_time<milliseconds>   sys_milliseconds;
    typedef zoned_time<milliseconds>         zoned_milliseconds;

    static_assert(std::is_same<zoned_time<hours>::duration, seconds>::value,
                  "a time in a zone is kept to a second at least");
    static_assert(std::is_constructible<zoned_seconds,
                                        const char*,
                                        local_seconds,
                                        choose>::value,
                  "of the name of a zone and a time on a wall");
    static_assert(!std::is_constructible<zoned_seconds,
                                         const char*,
                                         sys_milliseconds>::value,
                  "a fraction of a second is not dropped");
    static_assert(!std::is_copy_constructible<time_zone>::value,
                  "a zone is where its database has it");

#if RE_STD_LANG_IS_CPP17_OR_HIGHER
    static_assert(std::is_same<decltype(zoned_time("Test/City",
                                                   sys_days())),
                               zoned_seconds>::value,
                  "a name and a day");
    static_assert(std::is_same<decltype(zoned_time(
                                   static_cast<const time_zone*>(nullptr),
                                   local_milliseconds(),
                                   choose::latest)),
                               zoned_milliseconds>::value,
                  "a zone and a time on a wall");
    static_assert(std::is_same<decltype(zoned_time(fixed_zone(minutes(1)),
                                                   sys_seconds())),
                               zoned_time<seconds, fixed_zone> >::value,
                  "a zone of a program's own");
#endif  // RE_STD_LANG_IS_CPP17_OR_HIGHER

    // kind, change, leap
    //   struct: what a zone does; since when it does that; and a second that
    // was put in, with the sum of all till then.
    struct kind
    {
        long long   offset;
        bool        is_saving;
        const char* name;
    };

    struct change
    {
        long long at;
        int       to;
    };

    struct leap
    {
        long long at;
        int       sum;
    };

    // put_number
    //   function: a number as a zone file has it, the greatest byte first.
    void put_number(
        std::string& _text,
        long long    _value,
        int          _bytes
    )
    {
        const unsigned long long value =
            static_cast<unsigned long long>(_value);

        for (int i = _bytes - 1; i >= 0; --i)
        {
            _text.push_back(static_cast<char>((value >> (8 * i)) & 0xFFu));
        }
    }

    // put_block
    //   function: a header and what it counts, with times of so many bytes.
    void put_block(
        std::string&               _text,
        char                       _version,
        int                        _bytes,
        const std::vector<kind>&   _kinds,
        const std::vector<change>& _changes,
        const std::vector<leap>&   _leaps
    )
    {
        std::string names;
        std::string kinds;

        for (std::size_t i = 0; i < _kinds.size(); ++i)
        {
            put_number(kinds, _kinds[i].offset, 4);
            put_number(kinds, _kinds[i].is_saving ? 1 : 0, 1);
            put_number(kinds, static_cast<long long>(names.size()), 1);
            names.append(_kinds[i].name);
            names.push_back('\0');
        }

        _text.append("TZif");
        _text.push_back(_version);
        _text.append(15, '\0');
        put_number(_text, 0, 4);
        put_number(_text, 0, 4);
        put_number(_text, static_cast<long long>(_leaps.size()), 4);
        put_number(_text, static_cast<long long>(_changes.size()), 4);
        put_number(_text, static_cast<long long>(_kinds.size()), 4);
        put_number(_text, static_cast<long long>(names.size()), 4);

        for (std::size_t i = 0; i < _changes.size(); ++i)
        {
            put_number(_text, _changes[i].at, _bytes);
        }

        for (std::size_t i = 0; i < _changes.size(); ++i)
        {
            put_number(_text, _changes[i].to, 1);
        }

        _text.append(kinds);
        _text.append(names);

        for (std::size_t i = 0; i < _leaps.size(); ++i)
        {
            put_number(_text, _leaps[i].at, _bytes);
            put_number(_text, _leaps[i].sum, 4);
        }
    }

    // zone_file_of
    //   function: a zone file: a first part with nothing in it, as zic writes
    // it today, a second one, and the rule that goes on after its last entry.
    std::string zone_file_of(
        const std::vector<kind>&   _kinds,
        const std::vector<change>& _changes,
        const char*                _rule,
        const std::vector<leap>&   _leaps = std::vector<leap>()
    )
    {
        const kind        nothing = { 0, false, "" };
        std::string       text;

        put_block(text,
                  '2',
                  4,
                  std::vector<kind>(1, nothing),
                  std::vector<change>(),
                  std::vector<leap>());
        put_block(text,
                  '2',
                  8,
                  _kinds,
                  _changes,
                  _leaps);
        text.push_back('\n');
        text.append(_rule);
        text.push_back('\n');

        return text;
    }

    // set_environment
    //   function: sets a variable of this program's environment.
    void set_environment(
        const char*        _name,
        const std::string& _value
    )
    {
    #if defined(_WIN32)
        ::_putenv_s(_name, _value.c_str());
    #else
        ::setenv(_name, _value.c_str(), 1);
    #endif
    }

    // zone_folder
    //   class: a folder of zones, which is gone at its end.
    class zone_folder
    {
        std::string              m_path;
        std::vector<std::string> m_files;

        zone_folder(const zone_folder&);
        zone_folder& operator=(const zone_folder&);

        static void make(
            const std::string& _path
        )
        {
        #if defined(_WIN32)
            ::_mkdir(_path.c_str());
        #else
            ::mkdir(_path.c_str(), 0700);
        #endif
        }

        static void unmake(
            const std::string& _path
        )
        {
        #if defined(_WIN32)
            ::_rmdir(_path.c_str());
        #else
            ::rmdir(_path.c_str());
        #endif
        }

    public:
        zone_folder()
        {
            // the suites of two levels may run at once
            char name[64];

        #if defined(_WIN32)
            const long long id = ::_getpid();
        #else
            const long long id = ::getpid();
        #endif

            std::snprintf(name,
                          sizeof(name),
                          "re_std_time_zones_%lld",
                          id);
            m_path = name;
            make(m_path);
            make(m_path + "/Etc");
            make(m_path + "/Test");
        }

        ~zone_folder()
        {
            for (std::size_t i = 0; i < m_files.size(); ++i)
            {
                std::remove((m_path + "/" + m_files[i]).c_str());
            }

            unmake(m_path + "/Test");
            unmake(m_path + "/Etc");
            unmake(m_path);
        }

        const std::string& path() const
        {
            return m_path;
        }

        void write(
            const std::string& _name,
            const std::string& _bytes
        )
        {
            std::ofstream file((m_path + "/" + _name).c_str(),
                               std::ios::binary);

            file.write(_bytes.data(),
                       static_cast<std::streamsize>(_bytes.size()));
            m_files.push_back(_name);
        }
    };

    // the folder that main makes
    zone_folder* the_folder = nullptr;

    // NAMES
    //   constant: a tzdata.zi: the lines of what the zones did are left out, as
    // nothing reads them. One name is that of another name.
    const char* const NAMES = "Z Test/City -5 - E%sT\n"
                              "Z Test/Island 0 - GMT\n"
                              "Z Test/Julian 0 - A\n"
                              "Z Test/Late 0 - A\n"
                              "Z Test/South 0 - A\n"
                              "Z Test/Fixed 0 - A\n"
                              "Z Test/Always 0 - A\n"
                              "Z Test/Leaps 0 - A\n"
                              "Z Test/First 0 - A\n"
                              "Z Test/Broken 0 - A\n"
                              "Z Test/Missing 0 - A\n"
                              "Z Etc/UTC 0 - UTC\n"
                              "L Etc/UTC UTC\n"
                              "L Test/Town Test/Hamlet\n"
                              "L Test/City Test/Town\n"
                              "L Test/Nowhere Test/Lost\n";

    // write_zones
    //   function: writes the zones of these tests.
    void write_zones(
        zone_folder& _folder
    )
    {
        // what New York does, with the entries of this year alone
        const kind   city[]    = { { -17762, false, "LMT" },
                                   { -18000, false, "EST" },
                                   { -14400, true, "EDT" } };
        const change changes[] = { { -2717650800LL, 1 },
                                   { 1772953200LL, 2 },
                                   { 1793512800LL, 1 } };
        const kind   island[]  = { { 0, true, "GMT" },
                                   { 3600, false, "IST" } };
        const kind   other[]   = { { 0, false, "A" } };
        const kind   south[]   = { { 36000, false, "AEST" } };
        const kind   fixed[]   = { { 19800, false, "+0530" } };
        const kind   utc[]     = { { 0, false, "UTC" } };
        const kind   always[]  = { { -14400, true, "EDT" } };
        const kind   leaps[]   = { { 0, false, "A" },
                                   { 3600, false, "B" } };
        const change once[]    = { { 100000002LL, 1 } };
        const leap   put_in[]  = { { 78796800LL, 1 },
                                   { 94694401LL, 2 } };
        const std::vector<change> none = std::vector<change>();

        _folder.write("tzdata.zi",
                      std::string("# version 2026test\n") + NAMES);
        _folder.write("Etc/UTC",
                      zone_file_of(std::vector<kind>(utc, utc + 1),
                                   none,
                                   "UTC0"));
        _folder.write("Test/City",
                      zone_file_of(std::vector<kind>(city, city + 3),
                                   std::vector<change>(changes, changes + 3),
                                   "EST5EDT,M3.2.0,M11.1.0"));
        _folder.write("Test/Island",
                      zone_file_of(std::vector<kind>(island, island + 2),
                                   none,
                                   "IST-1GMT0,M10.5.0,M3.5.0/1"));
        _folder.write("Test/Julian",
                      zone_file_of(std::vector<kind>(other, other + 1),
                                   none,
                                   "AAA3BBB,J60/2,J300/2:30:15"));
        _folder.write("Test/Late",
                      zone_file_of(std::vector<kind>(other, other + 1),
                                   none,
                                   "<-02>2<-01>,M3.5.0/-1,59/26"));
        _folder.write("Test/South",
                      zone_file_of(std::vector<kind>(south, south + 1),
                                   none,
                                   "AEST-10AEDT,M10.1.0,M4.1.0/3"));
        _folder.write("Test/Fixed",
                      zone_file_of(std::vector<kind>(fixed, fixed + 1),
                                   none,
                                   "<+0530>-5:30"));
        _folder.write("Test/Always",
                      zone_file_of(std::vector<kind>(always, always + 1),
                                   none,
                                   "XXX3EDT4,0/0,J365/23"));
        _folder.write("Test/Leaps",
                      zone_file_of(std::vector<kind>(leaps, leaps + 2),
                                   std::vector<change>(once, once + 1),
                                   "",
                                   std::vector<leap>(put_in, put_in + 2)));
        _folder.write("Test/Broken",
                      zone_file_of(std::vector<kind>(city, city + 3),
                                   std::vector<change>(changes, changes + 3),
                                   "EST5EDT,M3.2.0,M11.1.0")
                          .substr(0, 150));

        // one of the first form, of 4 bytes a time and no rule
        std::string first;

        put_block(first,
                  '\0',
                  4,
                  std::vector<kind>(city, city + 3),
                  std::vector<change>(changes + 1, changes + 3),
                  std::vector<leap>());
        _folder.write("Test/First",
                      first);
    }

    // utc, wall
    //   function: a time of UTC, and one on a wall. It is made one of seconds
    // first, as the minutes of the last years may be too many for an int.
    sys_seconds utc(
        int      _year,
        unsigned _month,
        unsigned _day,
        int      _hour   = 0,
        int      _minute = 0,
        int      _second = 0
    )
    {
        const sys_seconds midnight =
            sys_days(year(_year)/month(_month)/chrono::day(_day));

        return midnight + hours(_hour) + minutes(_minute) + seconds(_second);
    }

    local_seconds wall(
        int      _year,
        unsigned _month,
        unsigned _day,
        int      _hour   = 0,
        int      _minute = 0,
        int      _second = 0
    )
    {
        const local_seconds midnight =
            local_days(year(_year)/month(_month)/chrono::day(_day));

        return midnight + hours(_hour) + minutes(_minute) + seconds(_second);
    }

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

    // said
    //   function: what a zone does at a time.
    std::string said(
        const char*        _zone,
        const sys_seconds& _time
    )
    {
        return written("{}", chrono::locate_zone(_zone)->get_info(_time));
    }

    // refused
    //   function: what the error says that asking a zone ends in, or nothing.
    std::string refused(
        const char* _zone
    )
    {
        try
        {
            chrono::locate_zone(_zone)->get_info(sys_seconds());
        }
        catch (const std::exception& error)
        {
            return error.what();
        }

        return "";
    }

    /*
    tests_time_zones_spans
      What a zone does: before its file's first entry, by the entries, and by
    the rule from the last one on, as far as a year goes.
    */
    bool
    tests_time_zones_spans()
    {
        const time_zone* const city = chrono::locate_zone("Test/City");

        D_TEST_REQUIRE(said("Test/City", utc(1800, 1, 1)) ==
                       "[-32767-01-01 00:00:00,1883-11-18 17:00:00,"
                       "-04:56:02,0min,LMT]");
        D_TEST_REQUIRE(said("Test/City", utc(2026, 3, 8, 6, 59, 59)) ==
                       "[1883-11-18 17:00:00,2026-03-08 07:00:00,"
                       "-05:00:00,0min,EST]");
        D_TEST_REQUIRE(said("Test/City", utc(2026, 3, 8, 7)) ==
                       "[2026-03-08 07:00:00,2026-11-01 06:00:00,"
                       "-04:00:00,60min,EDT]");
        D_TEST_REQUIRE(said("Test/City", utc(2026, 12, 24)) ==
                       "[2026-11-01 06:00:00,2027-03-14 07:00:00,"
                       "-05:00:00,0min,EST]");
        D_TEST_REQUIRE(said("Test/City", utc(2500, 7, 1)) ==
                       "[2500-03-14 07:00:00,2500-11-07 06:00:00,"
                       "-04:00:00,60min,EDT]");
        D_TEST_REQUIRE(said("Test/City", utc(30000, 7, 1)) ==
                       "[30000-03-12 07:00:00,30000-11-05 06:00:00,"
                       "-04:00:00,60min,EDT]");

        // one after the other, with nothing between them
        sys_info info  = city->get_info(utc(2026, 1, 1));
        int      count = 0;

        for (; info.end < utc(2126, 1, 1); ++count)
        {
            const sys_info next = city->get_info(info.end);

            D_TEST_REQUIRE(next.begin == info.end);
            D_TEST_REQUIRE(next.offset != info.offset);
            D_TEST_REQUIRE(next.save == ((next.abbrev == "EDT") ? minutes(60)
                                                                : minutes(0)));
            info = next;
        }

        D_TEST_REQUIRE(count == 200);

        // a fraction of a second before one of them
        D_TEST_REQUIRE(city->get_info(utc(2026, 3, 8, 7) - milliseconds(1))
                           .abbrev == "EST");
        D_TEST_REQUIRE(city->get_info(sys_days(year(2026)/July/4))
                           .abbrev == "EDT");

        return true;
    }

    /*
    tests_time_zones_rules
      The rules that a file can end with.
    */
    bool
    tests_time_zones_rules()
    {
        // winter is what differs here, and by an hour less
        D_TEST_REQUIRE(said("Test/Island", utc(2026, 1, 1)) ==
                       "[2025-10-26 01:00:00,2026-03-29 01:00:00,"
                       "00:00:00,-60min,GMT]");
        D_TEST_REQUIRE(said("Test/Island", utc(2026, 7, 1)) ==
                       "[2026-03-29 01:00:00,2026-10-25 01:00:00,"
                       "01:00:00,0min,IST]");

        // a summer with a new year in it
        D_TEST_REQUIRE(said("Test/South", utc(2026, 1, 1)) ==
                       "[2025-10-04 16:00:00,2026-04-04 16:00:00,"
                       "11:00:00,60min,AEDT]");

        // the 60th day is the 1st of March in a leap year too
        D_TEST_REQUIRE(said("Test/Julian", utc(2026, 7, 1)) ==
                       "[2026-03-01 05:00:00,2026-10-27 04:30:15,"
                       "-02:00:00,60min,BBB]");
        D_TEST_REQUIRE(said("Test/Julian", utc(2028, 7, 1)) ==
                       "[2028-03-01 05:00:00,2028-10-27 04:30:15,"
                       "-02:00:00,60min,BBB]");

        // from the hour before a day, to one of the day after; and the 59th
        // day from 0 on is the 29th of February where there is one
        D_TEST_REQUIRE(said("Test/Late", utc(2026, 7, 1)) ==
                       "[2026-03-29 01:00:00,2027-03-02 03:00:00,"
                       "-01:00:00,60min,-01]");
        D_TEST_REQUIRE(said("Test/Late", utc(2028, 1, 1)) ==
                       "[2027-03-28 01:00:00,2028-03-01 03:00:00,"
                       "-01:00:00,60min,-01]");

        // no change at all, and summer all the year
        D_TEST_REQUIRE(said("Test/Fixed", utc(2026, 1, 1)) ==
                       "[-32767-01-01 00:00:00,32767-12-31 00:00:00,"
                       "05:30:00,0min,+0530]");

        D_TEST_REQUIRE(said("Test/Always", utc(2026, 1, 1)) ==
                       "[-32767-01-01 00:00:00,32767-12-31 00:00:00,"
                       "-04:00:00,60min,EDT]");

        return true;
    }

    /*
    tests_time_zones_files
      The files that are not the usual ones: with leap seconds, of the first
    form, with no rule; and those that are broken or gone.
    */
    bool
    tests_time_zones_files()
    {
        // it is written with the seconds that were put in, and read without
        D_TEST_REQUIRE(said("Test/Leaps", utc(1973, 3, 3, 9, 46, 39)) ==
                       "[-32767-01-01 00:00:00,1973-03-03 09:46:40,"
                       "00:00:00,0min,A]");
        D_TEST_REQUIRE(said("Test/Leaps", utc(2026, 1, 1)) ==
                       "[1973-03-03 09:46:40,32767-12-31 00:00:00,"
                       "01:00:00,0min,B]");
        D_TEST_REQUIRE(said("Test/First", utc(2026, 7, 1)) ==
                       "[2026-03-08 07:00:00,2026-11-01 06:00:00,"
                       "-04:00:00,60min,EDT]");
        D_TEST_REQUIRE(said("Test/First", utc(2027, 7, 1)) ==
                       "[2026-11-01 06:00:00,32767-12-31 00:00:00,"
                       "-05:00:00,0min,EST]");

        // a zone is only read when it is asked
        D_TEST_REQUIRE(chrono::locate_zone("Test/Broken")->name() ==
                       "Test/Broken");
        D_TEST_REQUIRE(refused("Test/Broken") ==
                       "chrono: no whole zone file for Test/Broken");
        D_TEST_REQUIRE(refused("Test/Missing") ==
                       "chrono: no whole zone file for Test/Missing");

        return true;
    }

    /*
    tests_time_zones_database
      The names, the names of names, the computer's own zone, and the leap
    seconds, which are those of utc_clock.
    */
    bool
    tests_time_zones_database()
    {
        const chrono::tzdb& database = chrono::get_tzdb();

        D_TEST_REQUIRE(&database == &chrono::get_tzdb_list().front());
        D_TEST_REQUIRE(database.zones.size() >= 12);
        D_TEST_REQUIRE(database.links.size() == 3);

        for (std::size_t i = 1; i < database.zones.size(); ++i)
        {
            D_TEST_REQUIRE(database.zones[i - 1] < database.zones[i]);
        }

        // in their order, and without the one that leads nowhere
        D_TEST_REQUIRE(database.links[0].name() == "Test/Hamlet");
        D_TEST_REQUIRE(database.links[0].target() == "Test/City");
        D_TEST_REQUIRE(database.links[1].name() == "Test/Town");
        D_TEST_REQUIRE(database.links[2].name() == "UTC");
        D_TEST_REQUIRE(chrono::locate_zone("Test/Hamlet") ==
                       database.locate_zone("Test/City"));
        D_TEST_REQUIRE(chrono::current_zone()->name() == "Test/City");
        D_TEST_REQUIRE(refused("Test/Lost") ==
                       "chrono: no time zone has the name Test/Lost");
        D_TEST_REQUIRE(refused("test/city") ==
                       "chrono: no time zone has the name test/city");

        D_TEST_REQUIRE(database.leap_seconds.size() >= 27);
        D_TEST_REQUIRE(database.leap_seconds[0] ==
                       sys_days(year(1972)/July/1));
        D_TEST_REQUIRE(database.leap_seconds[26] ==
                       sys_days(year(2017)/January/1));
        D_TEST_REQUIRE(database.leap_seconds[26] > utc(2016, 12, 31));
        D_TEST_REQUIRE(utc(2016, 12, 31) <= database.leap_seconds[26]);
        D_TEST_REQUIRE(database.leap_seconds[0] < database.leap_seconds[1]);

        seconds sum(0);

        for (std::size_t i = 0; i < database.leap_seconds.size(); ++i)
        {
            const chrono::leap_second& leap = database.leap_seconds[i];

            sum += leap.value();
            D_TEST_REQUIRE(chrono::utc_clock::from_sys(leap.date())
                               .time_since_epoch() ==
                           leap.date().time_since_epoch() + sum);
        }

    #if ( RE_STD_LANG_IS_CPP20_OR_HIGHER )
        D_TEST_REQUIRE((database.leap_seconds[0] <=> utc(1973, 1, 1)) < 0);
        D_TEST_REQUIRE((database.zones[1] <=> database.zones[0]) > 0);
    #endif

        return true;
    }

    /*
    tests_time_zones_walls
      The times on a wall: once, not at all, or twice; and the second before and
    after each.
    */
    bool
    tests_time_zones_walls()
    {
        const time_zone* const city = chrono::locate_zone("Test/City");

        const struct
        {
            local_seconds time;
            int           result;
            sys_seconds   earliest;
            sys_seconds   latest;
        }
        cases[] =
        {
            { wall(2026, 3, 8, 1, 59, 59), local_info::unique,
              utc(2026, 3, 8, 6, 59, 59), utc(2026, 3, 8, 6, 59, 59) },
            { wall(2026, 3, 8, 2), local_info::nonexistent,
              utc(2026, 3, 8, 7), utc(2026, 3, 8, 7) },
            { wall(2026, 3, 8, 2, 59, 59), local_info::nonexistent,
              utc(2026, 3, 8, 7), utc(2026, 3, 8, 7) },
            { wall(2026, 3, 8, 3), local_info::unique,
              utc(2026, 3, 8, 7), utc(2026, 3, 8, 7) },
            { wall(2026, 11, 1, 0, 59, 59), local_info::unique,
              utc(2026, 11, 1, 4, 59, 59), utc(2026, 11, 1, 4, 59, 59) },
            { wall(2026, 11, 1, 1), local_info::ambiguous,
              utc(2026, 11, 1, 5), utc(2026, 11, 1, 6) },
            { wall(2026, 11, 1, 1, 59, 59), local_info::ambiguous,
              utc(2026, 11, 1, 5, 59, 59), utc(2026, 11, 1, 6, 59, 59) },
            { wall(2026, 11, 1, 2), local_info::unique,
              utc(2026, 11, 1, 7), utc(2026, 11, 1, 7) },

            // by the rule, and when the clocks were first set by it
            { wall(2500, 3, 14, 2, 30), local_info::nonexistent,
              utc(2500, 3, 14, 7), utc(2500, 3, 14, 7) },
            { wall(2500, 11, 7, 1, 30), local_info::ambiguous,
              utc(2500, 11, 7, 5, 30), utc(2500, 11, 7, 6, 30) },
            { wall(1883, 11, 18, 12, 3, 57), local_info::ambiguous,
              utc(1883, 11, 18, 16, 59, 59), utc(1883, 11, 18, 17, 3, 57) },
            { wall(1883, 11, 18, 12, 3, 58), local_info::unique,
              utc(1883, 11, 18, 17, 3, 58), utc(1883, 11, 18, 17, 3, 58) }
        };

        for (std::size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i)
        {
            const local_info info = city->get_info(cases[i].time);

            D_TEST_REQUIRE(info.result == cases[i].result);
            D_TEST_REQUIRE(city->to_sys(cases[i].time, choose::earliest) ==
                           cases[i].earliest);
            D_TEST_REQUIRE(city->to_sys(cases[i].time, choose::latest) ==
                           cases[i].latest);
            D_TEST_REQUIRE( (info.result == local_info::unique) ==
                            (info.second.abbrev.empty()) );

            if (info.result == local_info::unique)
            {
                D_TEST_REQUIRE(city->to_sys(cases[i].time) ==
                               cases[i].earliest);
                D_TEST_REQUIRE(city->to_local(cases[i].earliest) ==
                               cases[i].time);
            }
            else
            {
                D_TEST_REQUIRE(info.first.end == info.second.begin);
            }
        }

        // the other half of the earth
        D_TEST_REQUIRE(chrono::locate_zone("Test/South")
                           ->get_info(wall(2026, 10, 4, 2, 30)).result ==
                       local_info::nonexistent);
        D_TEST_REQUIRE(chrono::locate_zone("Test/South")
                           ->get_info(wall(2026, 4, 5, 2, 30)).result ==
                       local_info::ambiguous);

        // to the millisecond
        D_TEST_REQUIRE(city->to_local(utc(2026, 7, 4) + milliseconds(5)) ==
                       wall(2026, 7, 3, 20) + milliseconds(5));

        return true;
    }

    /*
    tests_time_zones_errors
      What says that a time on a wall is not there, or is there twice.
    */
    bool
    tests_time_zones_errors()
    {
        std::string gap;
        std::string twice;

        try
        {
            zoned_seconds("Test/City", wall(2026, 3, 8, 2, 30));
        }
        catch (const chrono::nonexistent_local_time& error)
        {
            gap = error.what();
        }

        try
        {
            zoned_milliseconds("Test/City",
                               wall(2026, 11, 1, 1, 30) + milliseconds(5));
        }
        catch (const chrono::ambiguous_local_time& error)
        {
            twice = error.what();
        }

        D_TEST_REQUIRE(gap ==
                       "2026-03-08 02:30:00 is in a gap between\n"
                       "2026-03-08 02:00:00 EST and\n"
                       "2026-03-08 03:00:00 EDT which are both equivalent to\n"
                       "2026-03-08 07:00:00 UTC");
        D_TEST_REQUIRE(twice ==
                       "2026-11-01 01:30:00.005 is ambiguous.  It could be\n"
                       "2026-11-01 01:30:00.005 EDT == "
                       "2026-11-01 05:30:00.005 UTC or\n"
                       "2026-11-01 01:30:00.005 EST == "
                       "2026-11-01 06:30:00.005 UTC");

        return true;
    }

    /*
    tests_time_zones_zoned
      A time in a zone: how it is made, what it says, and what is put in it.
    */
    bool
    tests_time_zones_zoned()
    {
        const time_zone* const city  = chrono::locate_zone("Test/City");
        const time_zone* const south = chrono::locate_zone("Test/South");
        const sys_seconds      eve   = utc(2026, 12, 24, 18, 2);

        // the start of 1970 in UTC, where nothing is said
        D_TEST_REQUIRE(zoned_seconds().get_sys_time() == sys_seconds());
        D_TEST_REQUIRE(zoned_seconds().get_time_zone()->name() == "Etc/UTC");
        D_TEST_REQUIRE(zoned_seconds(eve).get_local_time() ==
                       wall(2026, 12, 24, 18, 2));
        D_TEST_REQUIRE(zoned_seconds(city).get_local_time() ==
                       wall(1969, 12, 31, 19));
        D_TEST_REQUIRE(zoned_seconds("Test/Town").get_time_zone() == city);

        // of UTC, and of a wall
        const zoned_seconds time(city, eve);

        D_TEST_REQUIRE(time.get_local_time() == wall(2026, 12, 24, 13, 2));
        D_TEST_REQUIRE(time.get_info().abbrev == "EST");
        D_TEST_REQUIRE(static_cast<sys_seconds>(time) == eve);
        D_TEST_REQUIRE(static_cast<local_seconds>(time) ==
                       time.get_local_time());
        D_TEST_REQUIRE(zoned_seconds("Test/City", eve) == time);
        D_TEST_REQUIRE(zoned_seconds(city, wall(2026, 12, 24, 13, 2)) == time);
        D_TEST_REQUIRE(zoned_seconds("Test/City",
                                     wall(2026, 12, 24, 13, 2)) == time);
        D_TEST_REQUIRE(zoned_seconds(city,
                                     wall(2026, 11, 1, 1, 30),
                                     choose::earliest).get_sys_time() ==
                       utc(2026, 11, 1, 5, 30));
        D_TEST_REQUIRE(zoned_seconds("Test/City",
                                     wall(2026, 11, 1, 1, 30),
                                     choose::latest).get_sys_time() ==
                       utc(2026, 11, 1, 6, 30));

        // of another one: the same time, on another wall
        const zoned_seconds there(south, time);

        D_TEST_REQUIRE(there.get_local_time() == wall(2026, 12, 25, 5, 2));
        D_TEST_REQUIRE(there != time);
        D_TEST_REQUIRE(zoned_seconds("Test/South", time) == there);
        D_TEST_REQUIRE(zoned_seconds(south, time, choose::latest) == there);
        D_TEST_REQUIRE(zoned_seconds("Test/South",
                                     time,
                                     choose::latest) == there);

        const zoned_milliseconds exact = time;

        D_TEST_REQUIRE(exact == time);
        D_TEST_REQUIRE(exact.get_time_zone() == city);

        // it stays in its zone
        zoned_milliseconds moved("Test/City");

        moved = utc(2026, 7, 4) + milliseconds(5);
        D_TEST_REQUIRE(moved.get_local_time() ==
                       wall(2026, 7, 3, 20) + milliseconds(5));
        moved = wall(2026, 12, 24, 13, 2) + milliseconds(0);
        D_TEST_REQUIRE(moved == time);

        // what is coarser than a second is kept to one
        const zoned_time<hours> hour("Test/Fixed",
                                     chrono::sys_time<hours>(hours(0)));

        D_TEST_REQUIRE(hour.get_local_time() == wall(1970, 1, 1, 5, 30));

        return true;
    }

    /*
    tests_time_zones_own
      A zone of a program's own, with no database behind it.
    */
    bool
    tests_time_zones_own()
    {
        typedef zoned_time<seconds, fixed_zone> own_time;

        const own_time time(fixed_zone(minutes(-90)), utc(2026, 12, 24));

        D_TEST_REQUIRE(time.get_local_time() == wall(2026, 12, 23, 22, 30));
        D_TEST_REQUIRE(own_time().get_local_time() == wall(1970, 1, 1, 1, 30));
        D_TEST_REQUIRE(own_time("four").get_local_time() ==
                       wall(1970, 1, 1, 0, 4));
        D_TEST_REQUIRE(own_time(fixed_zone(minutes(60)),
                                wall(2026, 12, 24)).get_sys_time() ==
                       utc(2026, 12, 23, 23));
        D_TEST_REQUIRE(own_time(fixed_zone(minutes(-90)),
                                zoned_seconds("Test/City",
                                              utc(2026, 12, 24))) == time);
        D_TEST_REQUIRE(written("{:%F %R %Z %z}", time) ==
                       "2026-12-23 22:30 OWN -0130");

        return true;
    }

    /*
    tests_time_zones_text
      What a format string and << write of a time in a zone, of what a zone
    does, and of what a time on a wall is.
    */
    bool
    tests_time_zones_text()
    {
        const time_zone* const   city = chrono::locate_zone("Test/City");
        const zoned_milliseconds time(city,
                                      utc(2026, 12, 24, 18, 2) +
                                          milliseconds(1));

        D_TEST_REQUIRE(written("{}", time) == "2026-12-24 13:02:00.001 EST");
        D_TEST_REQUIRE(streamed(time) == "2026-12-24 13:02:00.001 EST");
        D_TEST_REQUIRE(written("{:%d.%m.%y %H:%M %Ez %Oz}", time) ==
                       "24.12.26 13:02 -05:00 -05:00");
        D_TEST_REQUIRE(written("{:*^27%T%Z}", time) ==
                       "******13:02:00.001EST******");
        D_TEST_REQUIRE(written("{}",
                               zoned_time<hours>("Test/Fixed",
                                                 chrono::sys_time<hours>())) ==
                       "1970-01-01 05:30:00 +0530");
        D_TEST_REQUIRE(re_std::format(L"{:%F %Z}", time) ==
                       L"2026-12-24 EST");

        const sys_info   info  = time.get_info();
        const local_info gap   = city->get_info(wall(2026, 3, 8, 2, 30));
        const local_info twice = city->get_info(wall(2026, 11, 1, 1, 30));
        const local_info once  = city->get_info(wall(2026, 12, 24));
        const std::string est  = "[2026-11-01 06:00:00,2027-03-14 07:00:00,"
                                 "-05:00:00,0min,EST]";
        const std::string edt  = "[2026-03-08 07:00:00,2026-11-01 06:00:00,"
                                 "-04:00:00,60min,EDT]";

        D_TEST_REQUIRE(written("{}", info) == est);
        D_TEST_REQUIRE(written("{:%Z is %z}", info) == "EST is -0500");
        D_TEST_REQUIRE(written("{:%F}", info) == "!");
        D_TEST_REQUIRE(streamed(once) == "[" + est + "]");
        D_TEST_REQUIRE(written("{}", twice) ==
                       "[ambiguous local time between " + edt + " and " + est +
                           "]");
        D_TEST_REQUIRE(written("{}", gap) ==
                       "[nonexistent local time between "
                       "[1883-11-18 17:00:00,2026-03-08 07:00:00,"
                       "-05:00:00,0min,EST] and " + edt + "]");
        D_TEST_REQUIRE(written("{:%Z}", twice) == "!");

        return true;
    }

    /*
    tests_time_zones_hash
      The hashes of a time in a zone and of a leap second.
    */
    bool
    tests_time_zones_hash()
    {
        typedef re_std::hash<zoned_seconds>      zoned_hash;
        typedef re_std::hash<chrono::leap_second> leap_hash;

        const zoned_seconds one("Test/City", utc(2026, 12, 24));
        const zoned_seconds same("Test/Town", utc(2026, 12, 24));
        const zoned_seconds later("Test/City", utc(2026, 12, 25));
        const zoned_seconds there("Test/South", utc(2026, 12, 24));
        const chrono::tzdb& database = chrono::get_tzdb();

        D_TEST_REQUIRE(zoned_hash()(one) == zoned_hash()(same));
        D_TEST_REQUIRE(zoned_hash()(one) != zoned_hash()(later));
        D_TEST_REQUIRE(zoned_hash()(one) != zoned_hash()(there));
        D_TEST_REQUIRE(leap_hash()(database.leap_seconds[0]) !=
                       leap_hash()(database.leap_seconds[1]));

        return true;
    }

    /*
    tests_time_zones_reload
      A newer database comes before the old one, and what points into that stays
    good. It is the last of these tests, as the names have changed after it.
    */
    bool
    tests_time_zones_reload()
    {
        chrono::tzdb_list&     list = chrono::get_tzdb_list();
        const chrono::tzdb&    old  = list.front();
        const time_zone* const city = old.locate_zone("Test/City");

        D_TEST_REQUIRE(old.version == "2026test");
        D_TEST_REQUIRE(&chrono::reload_tzdb() == &old);

        the_folder->write("tzdata.zi",
                          std::string("# version 2026next\n") + NAMES +
                              "Z Test/New 0 - A\n");
        D_TEST_REQUIRE(chrono::remote_version() == "2026next");
        D_TEST_REQUIRE(&chrono::get_tzdb() == &old);

        const chrono::tzdb& fresh = chrono::reload_tzdb();

        D_TEST_REQUIRE(&fresh != &old);
        D_TEST_REQUIRE(&fresh == &chrono::get_tzdb());
        D_TEST_REQUIRE(&fresh == &chrono::reload_tzdb());
        D_TEST_REQUIRE(fresh.zones.size() == old.zones.size() + 1);
        D_TEST_REQUIRE(chrono::locate_zone("Test/New")->name() == "Test/New");
        D_TEST_REQUIRE(chrono::locate_zone("Test/City") != city);
        D_TEST_REQUIRE(*chrono::locate_zone("Test/City") == *city);
        D_TEST_REQUIRE(city->get_info(utc(2026, 7, 4)).abbrev == "EDT");

        chrono::tzdb_list::const_iterator at = list.begin();

        D_TEST_REQUIRE(at->version == "2026next");
        D_TEST_REQUIRE((*++at).version == "2026test");
        D_TEST_REQUIRE(++at == list.end());
        D_TEST_REQUIRE(list.erase_after(list.cbegin()) == list.cend());
        D_TEST_REQUIRE(++list.begin() == list.end());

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

    static const struct dj_test_case_spec ZONES[] =
    {
        D_TEST_CASE(tests_time_zones_spans, "what a zone does, and when"),
        D_TEST_CASE(tests_time_zones_rules, "the rules files end with"),
        D_TEST_CASE(tests_time_zones_files, "other files, and broken ones"),
        D_TEST_CASE(tests_time_zones_database, "names, links, leap seconds")
    };
    static const struct dj_test_case_spec TIMES[] =
    {
        D_TEST_CASE(tests_time_zones_walls, "times on a wall"),
        D_TEST_CASE(tests_time_zones_errors, "those that are not to be had"),
        D_TEST_CASE(tests_time_zones_zoned, "a time in a zone"),
        D_TEST_CASE(tests_time_zones_own, "in a zone of one's own"),
        D_TEST_CASE(tests_time_zones_text, "written"),
        D_TEST_CASE(tests_time_zones_hash, "hashes"),
        D_TEST_CASE(tests_time_zones_reload, "a newer database")
    };
    static const struct dj_test_block_spec BLOCKS[] =
    {
        { "zones",
          "the zones and their database",
          ZONES,
          sizeof(ZONES) / sizeof(ZONES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR },
        { "times",
          "times in a zone",
          TIMES,
          sizeof(TIMES) / sizeof(TIMES[0]),
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR,
          D_NULLPTR }
    };
    static const struct dj_test_module_spec MODULE =
    {
        "time_zones",
        "time zones",
        BLOCKS,
        sizeof(BLOCKS) / sizeof(BLOCKS[0]),
        D_NULLPTR,
        D_NULLPTR
    };
    const struct dj_test_module_spec* modules[1] = { &MODULE };

    // the zones, and which of them is this computer's
    zone_folder folder;

    write_zones(folder);
    the_folder = &folder;
    set_environment("TZDIR", folder.path());
    set_environment("TZ", ":Test/Town");

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std's time zones",
                              modules,
                              1);
}
