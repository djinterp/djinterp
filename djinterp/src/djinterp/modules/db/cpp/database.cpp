/*******************************************************************************
* djinterp [db]                                                     database.cpp
*
* Definitions for database.hpp: its refusals and configurations, and the
* utilities - connection strings, quoting and escaping, values as text, and
* names.
*   Text is read and written without the C locale: numbers go through the C
* layers' readers (db_common.h's conversions), which read `.` as the point
* under any locale, and out through a stream imbued with the classic locale;
* letters are compared as ASCII. Points in time are converted with the
* proleptic Gregorian calendar's day arithmetic, in UTC, with neither the C
* library's gmtime, which is not thread-safe, nor its timegm, which is not
* standard.
*
*
* requires:  C++98 <--> C++26
* path:      /src/djinterp/modules/db/cpp/database.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.10.16
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/db/cpp/database.hpp"  // corresponding header

#if D_ENV_LANG_IS_CPP17_OR_HIGHER

// std
#include <chrono>       // std::chrono::system_clock, duration_cast, floor
#include <cmath>        // std::isnan, std::isinf
#include <cstddef>      // std::size_t
#include <cstdlib>      // std::abort
#include <iomanip>      // std::setprecision
#include <limits>       // std::numeric_limits
#include <locale>       // std::locale
#include <optional>     // std::optional
#include <ratio>        // std::ratio
#include <sstream>      // std::ostringstream
#include <stdexcept>    // std::invalid_argument, std::logic_error,
                        // std::out_of_range
#include <string>       // std::string, std::to_string
#include <type_traits>  // std::decay_t, std::is_same_v
#include <utility>      // std::pair, std::move
#include <variant>      // std::visit, std::monostate
#include <vector>       // std::vector
// djinterp
#include "../../../../../inc/djinterp/modules/db/c/db_common.h"  // d_db_value_*, d_db_type_name
#include "../../../../../inc/djinterp/modules/db/cpp/db_failure.hpp"  // DFailure, DResult, the guard
// re_std
#include "../../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // fixed-width integers
#include "../../../../../inc/re_std/cpp/expected/unexpected.hpp"  // re_std::unexpected


NS_DJINTERP
NS_DB


//==============================================================================
// FILE-LOCAL DEFINITIONS
//==============================================================================
// ASCII, numbers, calendar arithmetic, and the parts of the connection-string
// readers.

namespace
{

/**
 * @brief Whether a character is ASCII white space.
 *
 * @param[in] _c  the character.
 * @return `true` for a space, tab, line feed, carriage return, vertical tab
 *         or form feed.
 */
bool
ascii_space(
    char _c
) noexcept
{
    return ( (_c == ' ')   ||
             (_c == '\t')  ||
             (_c == '\n')  ||
             (_c == '\r')  ||
             (_c == '\v')  ||
             (_c == '\f') );
}

/**
 * @brief Whether a character is an ASCII digit.
 *
 * @param[in] _c  the character.
 * @return `true` for `0` to `9`.
 */
bool
ascii_digit(
    char _c
) noexcept
{
    return ( (_c >= '0') &&
             (_c <= '9') );
}

/**
 * @brief Folds a string's ASCII letters to lower case.
 *
 * @param[in] _text  the string.
 * @return the folded copy; every other byte is kept.
 */
std::string
ascii_lower(
    const std::string& _text
)
{
    std::string folded(_text);

    // each upper-case ASCII letter to its lower case
    for (char& c : folded)
    {
        if ( (c >= 'A') &&
             (c <= 'Z') )
        {
            c = static_cast<char>(c - 'A' + 'a');
        }
    }

    return folded;
}

/**
 * @brief Trims ASCII white space from both ends of a string.
 *
 * @param[in] _text  the string.
 * @return the trimmed copy.
 */
std::string
ascii_trim(
    const std::string& _text
)
{
    std::size_t begin = 0u;
    std::size_t end   = _text.size();

    // white space at the front, then at the back
    while ( (begin < end) &&
            (ascii_space(_text[begin])) )
    {
        ++begin;
    }

    while ( (end > begin) &&
            (ascii_space(_text[end - 1u])) )
    {
        --end;
    }

    return _text.substr(begin,
                        end - begin);
}

/**
 * @brief The value of a hexadecimal digit.
 *
 * @param[in] _c  the character.
 * @return 0 to 15, or -1 for a character that is no hexadecimal digit.
 */
int
hex_value(
    char _c
) noexcept
{
    // digits, then letters of either case
    if (ascii_digit(_c))
    {
        return _c - '0';
    }

    if ( (_c >= 'a') &&
         (_c <= 'f') )
    {
        return _c - 'a' + 10;
    }

    if ( (_c >= 'A') &&
         (_c <= 'F') )
    {
        return _c - 'A' + 10;
    }

    return -1;
}

/**
 * @brief The failure for a connection string that cannot be read.
 *
 * @param[in] _why  what is wrong with it.
 * @return a connection failure, D_DB_INVALID_ARGUMENT.
 */
re_std::unexpected<DFailure>
refuse_string(
    const std::string& _why
)
{
    return internal::fail(DFailureKind::connection,
                          D_DB_INVALID_ARGUMENT,
                          "parse_connection_string: " + _why);
}

/**
 * @brief The failure for text that is not a value of a type.
 *
 * @param[in] _text  the text.
 * @param[in] _type  the type's name.
 * @return a conversion failure, D_DB_MISMATCH.
 */
re_std::unexpected<DFailure>
refuse_value(
    const std::string& _text,
    const char*        _type
)
{
    // a long text is named by its start, so that the message stays a line
    const std::string shown = (_text.size() > 64u)
                                  ? _text.substr(0u,
                                                 64u) + "..."
                                  : _text;

    return internal::fail(DFailureKind::conversion,
                          D_DB_MISMATCH,
                          "string_to_value: '" + shown + "' is not " + _type);
}

/**
 * @brief Describes text as the C layers' conversions take a value.
 *
 * @param[in] _text  the text; it must outlive the value.
 * @return a TEXT value over the text.
 */
struct dj_db_value
text_value(
    const std::string& _text
) noexcept
{
    struct dj_db_value described = {};

    described.type    = D_DB_VALUE_TEXT;
    described.size    = _text.size();
    described.as.text = _text.c_str();

    return described;
}

/**
 * @brief Reads text as a boolean, as the C layers read one.
 *
 * @param[in]  _text   the text.
 * @param[out] _value  receives the boolean; written only on success.
 * @return `true` for a boolean's text, and nothing else; a NUL inside, which
 *         would end the C reader's text early, is never one.
 */
bool
read_boolean(
    const std::string& _text,
    bool&              _value
) noexcept
{
    const struct dj_db_value described = text_value(_text);

    return ( (_text.find('\0') == std::string::npos) &&
             (d_db_value_bool(&described,
                              &_value) == 0) );
}

/**
 * @brief Reads text as a 64-bit integer, as the C layers read one.
 *
 * @param[in]  _text   the text.
 * @param[out] _value  receives the integer; written only on success.
 * @return `true` for an optional sign and digits that int64_t holds, and
 *         nothing else; a NUL inside, which would end the C reader's text
 *         early, is never one.
 */
bool
read_int64(
    const std::string& _text,
    re_std::int64_t&   _value
) noexcept
{
    const struct dj_db_value described = text_value(_text);

    return ( (_text.find('\0') == std::string::npos) &&
             (d_db_value_int64(&described,
                               &_value) == 0) );
}

/**
 * @brief Reads text as a 32-bit integer, as the C layers read a 64-bit one.
 *
 * @param[in]  _text   the text.
 * @param[out] _value  receives the integer; written only on success.
 * @return `true` as read_int64, for an integer that int32_t holds.
 */
bool
read_int32(
    const std::string& _text,
    re_std::int32_t&   _value
) noexcept
{
    re_std::int64_t read = 0;

    if ( (!read_int64(_text,
                      read))                                     ||
         (read < (std::numeric_limits<re_std::int32_t>::min)())  ||
         (read > (std::numeric_limits<re_std::int32_t>::max)()) )
    {
        return false;
    }

    _value = static_cast<re_std::int32_t>(read);

    return true;
}

/**
 * @brief Reads text as a double, as the C layers read one.
 *
 * @param[in]  _text   the text.
 * @param[out] _value  receives the double; written only on success.
 * @return `true` for a number, its point a `.`; NaN and the infinities are
 *         read by the caller.
 */
bool
read_double(
    const std::string& _text,
    double&            _value
) noexcept
{
    const struct dj_db_value described = text_value(_text);

    return ( (_text.find('\0') == std::string::npos) &&
             (d_db_value_double(&described,
                                &_value) == 0) );
}

/**
 * @brief Reads a floating-point value: a number, or one of the words
 *        PostgreSQL writes for the values with no digits.
 *
 * @param[in] _str  the text.
 * @return the value; a conversion failure, D_DB_MISMATCH, for text that is
 *         neither.
 */
DResult<double>
read_floating(
    const std::string& _str
)
{
    const std::string word = ascii_lower(_str);
    double            read = 0.0;

    // the words PostgreSQL writes for the values with no digits
    if (word == "nan")
    {
        return std::numeric_limits<double>::quiet_NaN();
    }

    if ( (word == "infinity") ||
         (word == "+infinity") )
    {
        return std::numeric_limits<double>::infinity();
    }

    if (word == "-infinity")
    {
        return -std::numeric_limits<double>::infinity();
    }

    if (!read_double(_str,
                     read))
    {
        return refuse_value(_str,
                            "a number");
    }

    return read;
}

/**
 * @brief Writes a double in the fewest significant digits that read back as
 *        the same double, with `.` as the point.
 *
 * @param[in] _value  the double.
 * @return the text; NaN and the infinities as PostgreSQL spells them.
 *
 * Fifteen significant digits suffice for most doubles, and %g's form drops
 * the trailing zeros, so the first that reads back is the shortest: no
 * double needs more than seventeen.
 */
std::string
format_double(
    double _value
)
{
    // the values with no digits
    if (std::isnan(_value))
    {
        return "NaN";
    }

    if (std::isinf(_value))
    {
        return (_value > 0.0) ? "Infinity"
                              : "-Infinity";
    }

    std::string written;

    // fifteen, sixteen, then seventeen digits, the first that reads back
    for (int precision = 15; precision <= 17; ++precision)
    {
        std::ostringstream out;
        double             read = 0.0;

        out.imbue(std::locale::classic());
        out << std::setprecision(precision) << _value;
        written = out.str();

        if ( (read_double(written,
                          read)) &&
             (read == _value) )
        {
            break;
        }
    }

    return written;
}

/**
 * @brief The days from 1970-01-01 to a date of the proleptic Gregorian
 *        calendar.
 *
 * @param[in] _year   the year.
 * @param[in] _month  the month, 1 to 12.
 * @param[in] _day    the day, 1 to 31.
 * @return the days; negative before 1970.
 *
 * Howard Hinnant's days_from_civil: years counted from March, so that the
 * leap day ends a year, in 400-year eras of 146097 days.
 */
re_std::int64_t
days_from_civil(
    re_std::int64_t _year,
    unsigned        _month,
    unsigned        _day
) noexcept
{
    const re_std::int64_t year = _year - ((_month <= 2u) ? 1 : 0);
    const re_std::int64_t era  = ((year >= 0) ? year : (year - 399)) / 400;
    const unsigned        yoe  = static_cast<unsigned>(year - (era * 400));
    const unsigned        doy  = ((153u * ((_month > 2u) ? (_month - 3u)
                                                          : (_month + 9u))) +
                                  2u) / 5u + _day - 1u;
    const unsigned        doe  = (yoe * 365u) + (yoe / 4u) - (yoe / 100u) +
                                 doy;

    return (era * 146097) + static_cast<re_std::int64_t>(doe) - 719468;
}

// DCivilDate
//   struct: a date of the proleptic Gregorian calendar.
struct DCivilDate
{
    re_std::int64_t year;
    unsigned        month;
    unsigned        day;
};

/**
 * @brief The date a count of days from 1970-01-01 falls on.
 *
 * @param[in] _days  the days; negative before 1970.
 * @return the date.
 *
 * Howard Hinnant's civil_from_days, days_from_civil's inverse.
 */
DCivilDate
civil_from_days(
    re_std::int64_t _days
) noexcept
{
    const re_std::int64_t days = _days + 719468;
    const re_std::int64_t era  = ((days >= 0) ? days : (days - 146096)) /
                                 146097;
    const unsigned        doe  = static_cast<unsigned>(days - (era * 146097));
    const unsigned        yoe  = (doe - (doe / 1460u) + (doe / 36524u) -
                                  (doe / 146096u)) / 365u;
    const unsigned        doy  = doe - ((365u * yoe) + (yoe / 4u) -
                                        (yoe / 100u));
    const unsigned        mp   = ((5u * doy) + 2u) / 153u;
    const unsigned        day  = doy - (((153u * mp) + 2u) / 5u) + 1u;
    const unsigned        mon  = (mp < 10u) ? (mp + 3u)
                                            : (mp - 9u);
    DCivilDate            date = {};

    date.year  = static_cast<re_std::int64_t>(yoe) + (era * 400) +
                 ((mon <= 2u) ? 1 : 0);
    date.month = mon;
    date.day   = day;

    return date;
}

/**
 * @brief The days in a month of the proleptic Gregorian calendar.
 *
 * @param[in] _year   the year.
 * @param[in] _month  the month, 1 to 12.
 * @return 28 to 31.
 */
unsigned
days_in_month(
    re_std::int64_t _year,
    unsigned        _month
) noexcept
{
    static const unsigned DAYS[12] = { 31u, 28u, 31u, 30u, 31u, 30u,
                                       31u, 31u, 30u, 31u, 30u, 31u };
    const bool            leap     = ( ( (_year % 4) == 0 ) &&
                                       ( ( (_year % 100) != 0 ) ||
                                         ( (_year % 400) == 0 ) ) );

    return ( (_month == 2u) &&
             (leap) ) ? 29u
                      : DAYS[_month - 1u];
}

/**
 * @brief Writes an unsigned number in decimal, zero-padded to a width.
 *
 * @param[in,out] _out    the text to append to.
 * @param[in]     _value  the number.
 * @param[in]     _width  the fewest digits to write.
 */
void
append_padded(
    std::string&       _out,
    unsigned long long _value,
    std::size_t        _width
)
{
    const std::string digits = std::to_string(_value);

    // zeros, then the digits
    if (digits.size() < _width)
    {
        _out.append(_width - digits.size(),
                    '0');
    }

    _out += digits;

    return;
}

/**
 * @brief Writes a point in time as its UTC date and time.
 *
 * @param[in] _point  the point.
 * @return `YYYY-MM-DD HH:MM:SS`, with a fraction of a second where there is
 *         one, to nine digits at most and without trailing zeros.
 */
std::string
format_time_point(
    std::chrono::system_clock::time_point _point
)
{
    using day_duration = std::chrono::duration<re_std::int64_t,
                                               std::ratio<86400>>;

    const std::chrono::system_clock::duration since = _point.time_since_epoch();
    const day_duration days = std::chrono::floor<day_duration>(since);
    const std::chrono::system_clock::duration within = since - days;
    const std::chrono::seconds seconds =
        std::chrono::floor<std::chrono::seconds>(within);
    const std::chrono::nanoseconds fraction =
        std::chrono::duration_cast<std::chrono::nanoseconds>(within - seconds);
    const DCivilDate date = civil_from_days(days.count());
    const long long  of_day = static_cast<long long>(seconds.count());
    std::string      text;

    // the date; a year before 1 keeps its sign
    if (date.year < 0)
    {
        text += '-';
        append_padded(text,
                      static_cast<unsigned long long>(-date.year),
                      4u);
    }
    else
    {
        append_padded(text,
                      static_cast<unsigned long long>(date.year),
                      4u);
    }

    text += '-';
    append_padded(text,
                  date.month,
                  2u);
    text += '-';
    append_padded(text,
                  date.day,
                  2u);
    text += ' ';
    append_padded(text,
                  static_cast<unsigned long long>(of_day / 3600),
                  2u);
    text += ':';
    append_padded(text,
                  static_cast<unsigned long long>((of_day / 60) % 60),
                  2u);
    text += ':';
    append_padded(text,
                  static_cast<unsigned long long>(of_day % 60),
                  2u);

    // a fraction, to the clock's precision, without trailing zeros
    if (fraction.count() != 0)
    {
        std::string digits;

        append_padded(digits,
                      static_cast<unsigned long long>(fraction.count()),
                      9u);

        while (digits.back() == '0')
        {
            digits.pop_back();
        }

        text += '.';
        text += digits;
    }

    return text;
}

// DTimeReader
//   struct: reads a point in time from text, position by position.
struct DTimeReader
{
    const std::string& text;
    std::size_t        at;

    // number
    //   method: exactly `_count` digits, as an unsigned number, or false.
    bool number(
        std::size_t _count,
        unsigned&   _value
    ) noexcept
    {
        unsigned read = 0u;

        // too few characters left for the digits
        if ((text.size() - at) < _count)
        {
            return false;
        }

        // each digit in turn
        for (std::size_t i = 0u; i < _count; ++i)
        {
            if (!ascii_digit(text[at + i]))
            {
                return false;
            }

            read = (read * 10u) + static_cast<unsigned>(text[at + i] - '0');
        }

        at     += _count;
        _value  = read;

        return true;
    }

    // skip
    //   method: one given character, or false.
    bool skip(
        char _c
    ) noexcept
    {
        // only the character asked for
        if ( (at >= text.size()) ||
             (text[at] != _c) )
        {
            return false;
        }

        ++at;

        return true;
    }

    // done
    //   method: whether every character was read.
    bool done() const noexcept
    {
        return (at == text.size());
    }
};

/**
 * @brief Reads the offset from UTC that ends a time: Z, or a sign, hours,
 *        and minutes with or without a colon.
 *
 * @param[in,out] _reader  the reader, after the time.
 * @param[out]    _offset  receives the seconds to add to the local time for
 *                         UTC: 0 for Z.
 * @return `true` when an offset was read.
 */
bool
read_utc_offset(
    DTimeReader&     _reader,
    re_std::int64_t& _offset
) noexcept
{
    _offset = 0;

    if (_reader.skip('Z'))
    {
        return true;
    }

    const bool west = ( (!_reader.done()) &&
                        (_reader.text[_reader.at] == '-') );
    unsigned   offset_hours   = 0u;
    unsigned   offset_minutes = 0u;

    if ( ( (!_reader.skip('+')) &&
           (!_reader.skip('-')) )         ||
         (!_reader.number(2u,
                          offset_hours))  ||
         (offset_hours > 23u) )
    {
        return false;
    }

    // minutes, after a colon or not
    if (!_reader.done())
    {
        (void)_reader.skip(':');

        if ( (!_reader.number(2u,
                              offset_minutes)) ||
             (offset_minutes > 59u) )
        {
            return false;
        }
    }

    const re_std::int64_t offset =
        (static_cast<re_std::int64_t>(offset_hours) * 3600) +
        (static_cast<re_std::int64_t>(offset_minutes) * 60);

    _offset = (west) ? offset
                     : -offset;

    return true;
}

/**
 * @brief Reads the time of day and the offset after a date.
 *
 * @param[in,out] _reader   the reader, after the date.
 * @param[out]    _seconds  receives the seconds since midnight, the offset
 *                          taken off.
 * @param[out]    _nanos    receives the fraction of a second, in
 *                          nanoseconds.
 * @return `true` when the rest of the text is a time and an offset, or
 *         nothing.
 */
bool
read_time_of_day(
    DTimeReader&     _reader,
    re_std::int64_t& _seconds,
    re_std::int64_t& _nanos
) noexcept
{
    unsigned hour   = 0u;
    unsigned minute = 0u;
    unsigned second = 0u;

    _seconds = 0;
    _nanos   = 0;

    // a date alone is its midnight
    if (_reader.done())
    {
        return true;
    }

    // HH:MM, with :SS and a fraction optional
    if ( ( (!_reader.skip(' ')) &&
           (!_reader.skip('T')) )   ||
         (!_reader.number(2u,
                          hour))    ||
         (!_reader.skip(':'))       ||
         (!_reader.number(2u,
                          minute))  ||
         (hour > 23u)               ||
         (minute > 59u) )
    {
        return false;
    }

    // seconds, and a fraction of one
    if (_reader.skip(':'))
    {
        if ( (!_reader.number(2u,
                              second)) ||
             (second > 59u) )
        {
            return false;
        }

        if (_reader.skip('.'))
        {
            re_std::int64_t scale  = 100000000;
            std::size_t     digits = 0u;

            // digits past the ninth are below a nanosecond, and dropped
            while ( (!_reader.done()) &&
                    (ascii_digit(_reader.text[_reader.at])) )
            {
                _nanos += scale * (_reader.text[_reader.at] - '0');
                scale  /= 10;
                ++_reader.at;
                ++digits;
            }

            if (digits == 0u)
            {
                return false;
            }
        }
    }

    _seconds = (static_cast<re_std::int64_t>(hour) * 3600) +
               (static_cast<re_std::int64_t>(minute) * 60) +
               static_cast<re_std::int64_t>(second);

    // no offset: UTC
    if (_reader.done())
    {
        return true;
    }

    // Z, or a sign, hours, and minutes with or without a colon
    re_std::int64_t offset = 0;

    if (!read_utc_offset(_reader,
                         offset))
    {
        return false;
    }

    _seconds += offset;

    return _reader.done();
}

/**
 * @brief Reads text as a point in time.
 *
 * @param[in]  _text   the text, as string_to_value describes it.
 * @param[out] _point  receives the point; written only on success.
 * @return `true` for a date of the calendar, a time, and an offset that the
 *         clock can hold.
 */
bool
read_time_point(
    const std::string&                     _text,
    std::chrono::system_clock::time_point& _point
) noexcept
{
    DTimeReader     reader = { _text, 0u };
    unsigned        year   = 0u;
    unsigned        month  = 0u;
    unsigned        day    = 0u;
    re_std::int64_t within = 0;
    re_std::int64_t nanos  = 0;

    // YYYY-MM-DD, a day the month has
    if ( (!reader.number(4u,
                         year))   ||
         (!reader.skip('-'))      ||
         (!reader.number(2u,
                         month))  ||
         (!reader.skip('-'))      ||
         (!reader.number(2u,
                         day))    ||
         (month < 1u)             ||
         (month > 12u)            ||
         (day < 1u)               ||
         (day > days_in_month(year,
                              month)) )
    {
        return false;
    }

    // the time, the offset, and nothing after them
    if (!read_time_of_day(reader,
                          within,
                          nanos))
    {
        return false;
    }

    using clock_duration = std::chrono::system_clock::duration;

    const re_std::int64_t seconds =
        (days_from_civil(year,
                         month,
                         day) * 86400) + within;
    const re_std::int64_t limit =
        std::chrono::duration_cast<std::chrono::seconds>(
            (clock_duration::max)()).count() - 1;

    // a point the clock cannot hold
    if ( (seconds > limit) ||
         (seconds < -limit) )
    {
        return false;
    }

    _point = std::chrono::system_clock::time_point(
                 std::chrono::duration_cast<clock_duration>(
                     std::chrono::seconds(seconds)) +
                 std::chrono::duration_cast<clock_duration>(
                     std::chrono::nanoseconds(nanos)));

    return true;
}

/**
 * @brief Reads hexadecimal as bytes.
 *
 * @param[in]  _text   the text, optionally after `\x` or `0x`.
 * @param[out] _bytes  receives the bytes; written only on success.
 * @return `true` for pairs of hexadecimal digits, and nothing else.
 */
bool
read_hex(
    const std::string&            _text,
    std::vector<re_std::uint8_t>& _bytes
)
{
    std::size_t at = 0u;

    // the prefixes PostgreSQL and C write
    if ( (_text.size() >= 2u) &&
         ( (_text.compare(0u,
                          2u,
                          "\\x") == 0)  ||
           (_text.compare(0u,
                          2u,
                          "0x") == 0)   ||
           (_text.compare(0u,
                          2u,
                          "0X") == 0) ) )
    {
        at = 2u;
    }

    // whole pairs only
    if (((_text.size() - at) % 2u) != 0u)
    {
        return false;
    }

    std::vector<re_std::uint8_t> bytes;

    bytes.reserve((_text.size() - at) / 2u);

    // each pair to its byte
    for (; at < _text.size(); at += 2u)
    {
        const int high = hex_value(_text[at]);
        const int low  = hex_value(_text[at + 1u]);

        if ( (high < 0) ||
             (low < 0) )
        {
            return false;
        }

        bytes.push_back(static_cast<re_std::uint8_t>((high * 16) + low));
    }

    _bytes.swap(bytes);

    return true;
}

/**
 * @brief Percent-decodes a part of a URI.
 *
 * @param[in] _part  the part.
 * @return the decoded part; a connection failure, D_DB_INVALID_ARGUMENT, for
 *         a `%` not followed by two hexadecimal digits.
 */
DResult<std::string>
percent_decode(
    const std::string& _part
)
{
    std::string decoded;

    decoded.reserve(_part.size());

    // each escape to its byte, everything else as it is
    for (std::size_t i = 0u; i < _part.size(); ++i)
    {
        if (_part[i] != '%')
        {
            decoded += _part[i];

            continue;
        }

        // two hexadecimal digits must follow
        if ( (i + 2u >= _part.size())        ||
             (hex_value(_part[i + 1u]) < 0)  ||
             (hex_value(_part[i + 2u]) < 0) )
        {
            return refuse_string("a '%' in the URI is not followed by two "
                                 "hexadecimal digits");
        }

        decoded += static_cast<char>((hex_value(_part[i + 1u]) * 16) +
                                     hex_value(_part[i + 2u]));
        i       += 2u;
    }

    return decoded;
}

/**
 * @brief Reads a port number.
 *
 * @param[in] _text  the text.
 * @return the port; a connection failure, D_DB_INVALID_ARGUMENT, for
 *         anything but a number from 1 to 65535.
 */
DResult<re_std::uint16_t>
read_port(
    const std::string& _text
)
{
    re_std::int64_t port = 0;

    // digits only, a port's range
    if ( (_text.empty())      ||
         (_text[0] == '+')    ||
         (_text[0] == '-')    ||
         (!read_int64(_text,
                      port))  ||
         (port < 1)           ||
         (port > 65535) )
    {
        return refuse_string("'" + _text + "' is not a port from 1 to 65535");
    }

    return static_cast<re_std::uint16_t>(port);
}

/**
 * @brief Applies an sslmode, libpq's word for whether TLS is asked for and
 *        its peer verified, to a configuration.
 *
 * @param[in,out] _config  the configuration.
 * @param[in]     _value   the mode, in any case.
 * @return nothing; a connection failure, D_DB_INVALID_ARGUMENT, for a word
 *         that is not a mode.
 */
DResult<void>
apply_sslmode(
    DConnectionConfig& _config,
    const std::string& _value
)
{
    const std::string mode = ascii_lower(_value);

    // the modes that do not ask for TLS, then those that do
    if ( (mode == "disable")  ||
         (mode == "allow")    ||
         (mode == "prefer") )
    {
        _config.m_enable_ssl = false;
    }
    else if (mode == "require")
    {
        _config.m_enable_ssl = true;
        _config.m_verify_ssl = false;
    }
    else if ( (mode == "verify-ca") ||
              (mode == "verify-full") )
    {
        _config.m_enable_ssl = true;
        _config.m_verify_ssl = true;
    }
    else
    {
        return refuse_string("'" + _value + "' is not an sslmode");
    }

    return DResult<void>();
}

/**
 * @brief Reads a connect_timeout: whole seconds, none of them negative, at
 *        most a day.
 *
 * @param[in] _value  the value, as written.
 * @return the timeout; a connection failure, D_DB_INVALID_ARGUMENT, for any
 *         other value.
 */
DResult<std::chrono::seconds>
read_connect_timeout(
    const std::string& _value
)
{
    re_std::int64_t seconds = 0;

    // whole seconds, none of them negative
    if ( (_value.empty())        ||
         (_value[0] == '+')      ||
         (_value[0] == '-')      ||
         (!read_int64(_value,
                      seconds))  ||
         (seconds > 86400) )
    {
        return refuse_string("'" + _value + "' is not a connect_timeout in "
                             "seconds");
    }

    return std::chrono::seconds(seconds);
}

/**
 * @brief Applies one key and its value to a configuration.
 *
 * @param[in,out] _config  the configuration.
 * @param[in]     _key     the key, as written.
 * @param[in]     _value   the value, unquoted.
 * @return nothing; a connection failure, D_DB_INVALID_ARGUMENT, for a value
 *         its key cannot take: a port, an sslmode, a timeout.
 */
DResult<void>
apply_keyword(
    DConnectionConfig& _config,
    const std::string& _key,
    const std::string& _value
)
{
    const std::string key = ascii_lower(ascii_trim(_key));

    // each well-known key to its field, any other into custom_options
    if ( (key == "host")         ||
         (key == "server")       ||
         (key == "hostaddr")     ||
         (key == "data source")  ||
         (key == "address") )
    {
        _config.m_host = _value;
    }
    else if (key == "port")
    {
        DResult<re_std::uint16_t> port = read_port(_value);

        if (!port)
        {
            return internal::fail(std::move(port.error()));
        }

        _config.m_port = *port;
    }
    else if ( (key == "dbname")    ||
              (key == "database")  ||
              (key == "initial catalog") )
    {
        _config.m_database = _value;
    }
    else if ( (key == "user")      ||
              (key == "username")  ||
              (key == "uid")       ||
              (key == "user id") )
    {
        _config.m_username = _value;
    }
    else if ( (key == "password") ||
              (key == "pwd") )
    {
        _config.m_password = _value;
    }
    else if ( (key == "charset") ||
              (key == "client_encoding") )
    {
        _config.m_charset = _value;
    }
    else if ( (key == "schema") ||
              (key == "search_path") )
    {
        _config.m_schema = _value;
    }
    else if (key == "sslmode")
    {
        return apply_sslmode(_config,
                             _value);
    }
    else if (key == "sslcert")
    {
        _config.m_ssl_cert = _value;
    }
    else if (key == "sslkey")
    {
        _config.m_ssl_key = _value;
    }
    else if ( (key == "sslrootcert") ||
              (key == "sslca") )
    {
        _config.m_ssl_ca = _value;
    }
    else if (key == "connect_timeout")
    {
        DResult<std::chrono::seconds> timeout = read_connect_timeout(_value);

        if (!timeout)
        {
            return internal::fail(std::move(timeout.error()));
        }

        _config.m_connect_timeout = *timeout;
    }
    else
    {
        _config.m_custom_options[ascii_trim(_key)] = _value;
    }

    return DResult<void>();
}

/**
 * @brief Whether a string holds a `;` outside single quotes, which makes it
 *        ODBC's keyword form rather than libpq's.
 *
 * @param[in] _text  the string.
 * @return `true` when it does.
 */
bool
has_bare_semicolon(
    const std::string& _text
) noexcept
{
    bool quoted = false;

    // quotes toggle, a backslash inside them escapes the next character
    for (std::size_t i = 0u; i < _text.size(); ++i)
    {
        if ( (quoted) &&
             (_text[i] == '\\') )
        {
            ++i;
        }
        else if (_text[i] == '\'')
        {
            quoted = !quoted;
        }
        else if ( (!quoted) &&
                  (_text[i] == ';') )
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Reads the value of a pair in libpq's keyword form: in single quotes,
 *        where it may hold white space, or up to white space; `\` escapes the
 *        character after it.
 *
 * @param[in]     _text  the string.
 * @param[in,out] _at    where the value starts; receives where it ends.
 * @param[in]     _key   the pair's key, for a refusal's message.
 * @return the value, unquoted; a connection failure, D_DB_INVALID_ARGUMENT,
 *         for an unterminated quote.
 */
DResult<std::string>
read_libpq_value(
    const std::string& _text,
    std::size_t&       _at,
    const std::string& _key
)
{
    std::string value;

    // a quoted value, or one up to white space
    if ( (_at < _text.size()) &&
         (_text[_at] == '\'') )
    {
        bool closed = false;

        for (++_at; _at < _text.size(); ++_at)
        {
            if ( (_text[_at] == '\\') &&
                 (_at + 1u < _text.size()) )
            {
                value += _text[++_at];
            }
            else if (_text[_at] == '\'')
            {
                closed = true;
                ++_at;

                break;
            }
            else
            {
                value += _text[_at];
            }
        }

        if (!closed)
        {
            return refuse_string("the value of '" + _key + "' has no "
                                 "closing quote");
        }
    }
    else
    {
        for (;
             ( (_at < _text.size()) &&
               (!ascii_space(_text[_at])) );
             ++_at)
        {
            if ( (_text[_at] == '\\') &&
                 (_at + 1u < _text.size()) )
            {
                ++_at;
            }

            value += _text[_at];
        }
    }

    return value;
}

/**
 * @brief Reads libpq's keyword form: `key=value` pairs separated by white
 *        space, a value in single quotes where it holds spaces, `\` escaping
 *        a quote or a backslash.
 *
 * @param[in]     _text    the string.
 * @param[in,out] _config  the configuration each pair applies to.
 * @return nothing; a connection failure, D_DB_INVALID_ARGUMENT, for a pair
 *         without `=` or an unterminated quote, and as apply_keyword.
 */
DResult<void>
read_libpq_keywords(
    const std::string& _text,
    DConnectionConfig& _config
)
{
    std::size_t at = 0u;

    // pair after pair, until only white space is left
    while (true)
    {
        while ( (at < _text.size()) &&
                (ascii_space(_text[at])) )
        {
            ++at;
        }

        if (at >= _text.size())
        {
            break;
        }

        const std::size_t key_start = at;

        // the key, up to `=` or white space
        while ( (at < _text.size())  &&
                (_text[at] != '=')   &&
                (!ascii_space(_text[at])) )
        {
            ++at;
        }

        const std::string key = _text.substr(key_start,
                                             at - key_start);

        while ( (at < _text.size()) &&
                (ascii_space(_text[at])) )
        {
            ++at;
        }

        // every key has its `=`
        if ( (key.empty())         ||
             (at >= _text.size())  ||
             (_text[at] != '=') )
        {
            return refuse_string("'" + key + "' has no '=' and value");
        }

        ++at;

        while ( (at < _text.size()) &&
                (ascii_space(_text[at])) )
        {
            ++at;
        }

        DResult<std::string> value = read_libpq_value(_text,
                                                      at,
                                                      key);

        if (!value)
        {
            return internal::fail(std::move(value.error()));
        }

        DResult<void> applied = apply_keyword(_config,
                                              key,
                                              *value);

        if (!applied)
        {
            return applied;
        }
    }

    return DResult<void>();
}

/**
 * @brief Reads ODBC's braced value, `}}` standing for `}`.
 *
 * @param[in]  _text  the string.
 * @param[in]  _open  where the value's `{` is.
 * @param[in]  _key   the value's key, which a failure names.
 * @param[out] _value receives the value, without its braces.
 * @return where the closing `}` is followed; a connection failure,
 *         D_DB_INVALID_ARGUMENT, where no `}` closes it.
 */
DResult<std::size_t>
read_odbc_braced(
    const std::string& _text,
    std::size_t        _open,
    const std::string& _key,
    std::string&       _value
)
{
    // the characters up to the `}` that closes it, `}}` one `}`
    for (std::size_t pos = _open + 1u; pos < _text.size(); ++pos)
    {
        if (_text[pos] == '}')
        {
            if ( (pos + 1u < _text.size()) &&
                 (_text[pos + 1u] == '}') )
            {
                _value += '}';
                ++pos;

                continue;
            }

            return pos + 1u;
        }

        _value += _text[pos];
    }

    return refuse_string("the value of '" + _key + "' has no closing "
                         "brace");
}

/**
 * @brief Reads ODBC's keyword form: `key=value` pairs separated by `;`, a
 *        value in braces where it holds a `;`, `}}` standing for `}`.
 *
 * @param[in]     _text    the string.
 * @param[in,out] _config  the configuration each pair applies to.
 * @return nothing; a connection failure, D_DB_INVALID_ARGUMENT, for a pair
 *         without `=` or an unterminated brace, and as apply_keyword.
 */
DResult<void>
read_odbc_keywords(
    const std::string& _text,
    DConnectionConfig& _config
)
{
    std::size_t at = 0u;

    // pair after pair; empty ones, such as a trailing `;` leaves, are skipped
    while (at < _text.size())
    {
        const std::size_t equals = _text.find('=',
                                              at);
        const std::size_t ends   = _text.find(';',
                                              at);

        // a segment with no `=` is empty, or wrong
        if ( (equals == std::string::npos) ||
             ( (ends != std::string::npos) &&
               (ends < equals) ) )
        {
            const std::size_t stop = (ends == std::string::npos)
                                         ? _text.size()
                                         : ends;

            if (!ascii_trim(_text.substr(at,
                                         stop - at)).empty())
            {
                return refuse_string("'" +
                                     ascii_trim(_text.substr(at,
                                                             stop - at)) +
                                     "' has no '=' and value");
            }

            at = stop + 1u;

            continue;
        }

        const std::string key = ascii_trim(_text.substr(at,
                                                        equals - at));
        std::size_t       pos = equals + 1u;

        while ( (pos < _text.size()) &&
                (ascii_space(_text[pos])) )
        {
            ++pos;
        }

        std::string value;

        // a braced value, or one up to the next `;`
        if ( (pos < _text.size()) &&
             (_text[pos] == '{') )
        {
            DResult<std::size_t> after = read_odbc_braced(_text,
                                                          pos,
                                                          key,
                                                          value);

            if (!after)
            {
                return internal::fail(std::move(after.error()));
            }

            const std::size_t next = _text.find(';',
                                                *after);

            at = (next == std::string::npos) ? _text.size()
                                             : next + 1u;
        }
        else
        {
            const std::size_t next = _text.find(';',
                                                pos);

            value = ascii_trim(_text.substr(pos,
                                            (next == std::string::npos)
                                                ? std::string::npos
                                                : next - pos));
            at    = (next == std::string::npos) ? _text.size()
                                                : next + 1u;
        }

        // a key, at least
        if (key.empty())
        {
            return refuse_string("a value has no key");
        }

        DResult<void> applied = apply_keyword(_config,
                                              key,
                                              value);

        if (!applied)
        {
            return applied;
        }
    }

    return DResult<void>();
}

/**
 * @brief Reads a URI's host and port: an IPv6 address in brackets, a list of
 *        hosts, which keeps its ports, or a host and an optional port.
 *
 * @param[in]     _authority  the authority, its user and password taken off.
 * @param[in]     _text       the whole URI, for a refusal's message.
 * @param[in,out] _config     the configuration.
 * @return nothing; a connection failure, D_DB_INVALID_ARGUMENT, for a
 *         bracket left open, a port that is not one, or an escape that
 *         decodes to no byte.
 */
DResult<void>
read_uri_host(
    const std::string& _authority,
    const std::string& _text,
    DConnectionConfig& _config
)
{
    std::string port;

    if ( (!_authority.empty()) &&
         (_authority[0] == '[') )
    {
        const std::size_t close = _authority.find(']');

        if (close == std::string::npos)
        {
            return refuse_string("an IPv6 host in '" + _text + "' has no "
                                 "']'");
        }

        _config.m_host = _authority.substr(1u,
                                           close - 1u);

        if (close + 1u < _authority.size())
        {
            if (_authority[close + 1u] != ':')
            {
                return refuse_string("'" + _authority + "' is not a host "
                                     "and port");
            }

            port = _authority.substr(close + 2u);
        }
    }
    else
    {
        // several hosts, as libpq takes them, keep their ports
        const std::size_t    colon =
            (_authority.find(',') != std::string::npos)
                ? std::string::npos
                : _authority.find(':');
        DResult<std::string> host  = percent_decode(_authority.substr(0u,
                                                                      colon));

        if (!host)
        {
            return internal::fail(std::move(host.error()));
        }

        _config.m_host = std::move(*host);

        if (colon != std::string::npos)
        {
            port = _authority.substr(colon + 1u);
        }
    }

    // the port, where one follows the host
    if (!port.empty())
    {
        DResult<re_std::uint16_t> number = read_port(port);

        if (!number)
        {
            return internal::fail(std::move(number.error()));
        }

        _config.m_port = *number;
    }

    return DResult<void>();
}

/**
 * @brief Reads a URI's query: its `&`-separated pairs, each a keyword and
 *        its value, percent-decoded.
 *
 * @param[in]     _query   the query, after the `?`.
 * @param[in,out] _config  the configuration.
 * @return nothing; a connection failure, D_DB_INVALID_ARGUMENT, for a pair
 *         without `=`; and apply_keyword's and percent_decode's.
 */
DResult<void>
read_uri_query(
    const std::string& _query,
    DConnectionConfig& _config
)
{
    std::size_t at = 0u;

    while (at < _query.size())
    {
        const std::size_t amp   = _query.find('&',
                                              at);
        const std::string pair  = _query.substr(at,
                                                (amp == std::string::npos)
                                                    ? std::string::npos
                                                    : amp - at);
        const std::size_t equal = pair.find('=');

        at = (amp == std::string::npos) ? _query.size()
                                        : amp + 1u;

        // an empty pair, as `&&` leaves, is nothing
        if (pair.empty())
        {
            continue;
        }

        if (equal == std::string::npos)
        {
            return refuse_string("'" + pair + "' in the URI's query has no "
                                 "'='");
        }

        DResult<std::string> key   = percent_decode(pair.substr(0u,
                                                                equal));
        DResult<std::string> value = percent_decode(pair.substr(equal + 1u));

        if (!key)
        {
            return internal::fail(std::move(key.error()));
        }

        if (!value)
        {
            return internal::fail(std::move(value.error()));
        }

        DResult<void> applied = apply_keyword(_config,
                                              *key,
                                              *value);

        if (!applied)
        {
            return applied;
        }
    }

    return DResult<void>();
}

/**
 * @brief Reads a URI's user and password, `user[:password]`, each
 *        percent-decoded.
 *
 * @param[in]     _userinfo  what comes before the authority's last `@`.
 * @param[in,out] _config    the configuration.
 * @return nothing; a connection failure, D_DB_INVALID_ARGUMENT, for a
 *         malformed percent escape.
 */
DResult<void>
read_uri_userinfo(
    const std::string& _userinfo,
    DConnectionConfig& _config
)
{
    const std::size_t    colon = _userinfo.find(':');
    DResult<std::string> user  = percent_decode(_userinfo.substr(0u,
                                                                 colon));

    if (!user)
    {
        return internal::fail(std::move(user.error()));
    }

    _config.m_username = std::move(*user);

    // a password, where a `:` gives one
    if (colon != std::string::npos)
    {
        DResult<std::string> password =
            percent_decode(_userinfo.substr(colon + 1u));

        if (!password)
        {
            return internal::fail(std::move(password.error()));
        }

        _config.m_password = std::move(*password);
    }

    return DResult<void>();
}

/**
 * @brief Reads the URI form.
 *
 * @param[in]     _text    the string, `scheme:` and the rest.
 * @param[in]     _colon   where the scheme's `:` is.
 * @param[in,out] _config  the configuration.
 * @return nothing; a connection failure, D_DB_INVALID_ARGUMENT, for a
 *         malformed URI, and as apply_keyword.
 */
DResult<void>
read_uri(
    const std::string& _text,
    std::size_t        _colon,
    DConnectionConfig& _config
)
{
    const std::string scheme = ascii_lower(_text.substr(0u,
                                                        _colon));
    std::string       rest   = _text.substr(_colon + 1u);
    std::string       query;

    _config.m_custom_options["scheme"] = scheme;

    // the fragment means nothing to a connection, the query is read last
    rest = rest.substr(0u,
                       rest.find('#'));

    if (rest.find('?') != std::string::npos)
    {
        query = rest.substr(rest.find('?') + 1u);
        rest  = rest.substr(0u,
                            rest.find('?'));
    }

    // SQLite's: everything after the scheme, or after `//`, is the file
    if (scheme == "sqlite")
    {
        DResult<std::string> file =
            percent_decode((rest.compare(0u,
                                         2u,
                                         "//") == 0) ? rest.substr(2u)
                                                     : rest);

        if (!file)
        {
            return internal::fail(std::move(file.error()));
        }

        _config.m_database = std::move(*file);
    }
    else
    {
        // a server's: //[user[:password]@]host[:port][/database]
        if (rest.compare(0u,
                         2u,
                         "//") != 0)
        {
            return refuse_string("'" + _text + "' has no '//' after its "
                                 "scheme");
        }

        rest = rest.substr(2u);

        const std::size_t slash     = rest.find('/');
        std::string       authority = rest.substr(0u,
                                                  slash);

        // the database, after the authority
        if (slash != std::string::npos)
        {
            DResult<std::string> database =
                percent_decode(rest.substr(slash + 1u));

            if (!database)
            {
                return internal::fail(std::move(database.error()));
            }

            _config.m_database = std::move(*database);
        }

        // user and password, before the last `@`
        if (authority.rfind('@') != std::string::npos)
        {
            const std::size_t at = authority.rfind('@');

            DResult<void> user = read_uri_userinfo(authority.substr(0u,
                                                                    at),
                                                   _config);

            if (!user)
            {
                return user;
            }

            authority = authority.substr(at + 1u);
        }

        // the host - an IPv6 address in brackets - and the port
        DResult<void> host = read_uri_host(authority,
                                           _text,
                                           _config);

        if (!host)
        {
            return host;
        }
    }

    // the query's pairs, as keywords
    return read_uri_query(query,
                          _config);
}

/**
 * @brief Whether a string is the URI form: a scheme and `://`, or SQLite's
 *        scheme and anything.
 *
 * @param[in]  _text   the string.
 * @param[out] _colon  receives where the scheme's `:` is; written only when
 *                     it is the URI form.
 * @return `true` when it is.
 */
bool
is_uri(
    const std::string& _text,
    std::size_t&       _colon
) noexcept
{
    std::size_t at = 0u;

    // a scheme: a letter, then letters, digits, `+`, `-` and `.`
    if ( (_text.empty()) ||
         (!( ( (_text[0] >= 'a') &&
               (_text[0] <= 'z') ) ||
             ( (_text[0] >= 'A') &&
               (_text[0] <= 'Z') ) )) )
    {
        return false;
    }

    while ( (at < _text.size()) &&
            ( ( (_text[at] >= 'a') &&
                (_text[at] <= 'z') )    ||
              ( (_text[at] >= 'A') &&
                (_text[at] <= 'Z') )    ||
              (ascii_digit(_text[at]))  ||
              (_text[at] == '+')        ||
              (_text[at] == '-')        ||
              (_text[at] == '.') ) )
    {
        ++at;
    }

    // then `:`, and `//` or SQLite's scheme
    if ( (at >= _text.size()) ||
         (_text[at] != ':') )
    {
        return false;
    }

    if ( (_text.compare(at + 1u,
                        2u,
                        "//") == 0) ||
         (ascii_lower(_text.substr(0u,
                                   at)) == "sqlite") )
    {
        _colon = at;

        return true;
    }

    return false;
}

/**
 * @brief Appends one `key=value` pair to a keyword string, the value quoted
 *        where it has to be.
 *
 * @param[in,out] _out    the string.
 * @param[in]     _key    the key.
 * @param[in]     _value  the value.
 * @pre The key is one the keyword form can write: not empty, and holding no
 *      white space, `=`, `'`, `;` or `\`; otherwise a broken precondition,
 *      std::invalid_argument.
 */
void
append_keyword(
    std::string&       _out,
    const std::string& _key,
    const std::string& _value
)
{
    bool quote = _value.empty();

    // a key is written bare, so it must need no quoting
    if (_key.empty())
    {
        internal::broken_precondition(
            DPrecondition::invalid_argument,
            "build_connection_string: an option has an empty key");
    }

    for (const char c : _key)
    {
        if ( (ascii_space(c))  ||
             (c == '=')        ||
             (c == '\'')       ||
             (c == ';')        ||
             (c == '\\') )
        {
            internal::broken_precondition(
                DPrecondition::invalid_argument,
                "build_connection_string: the key '" + _key +
                "' cannot be written in the keyword form");
        }
    }

    // a value with space, a quote, a backslash or a `;` is quoted
    for (const char c : _value)
    {
        if ( (ascii_space(c))  ||
             (c == '\'')       ||
             (c == '\\')       ||
             (c == ';') )
        {
            quote = true;
        }
    }

    if (!_out.empty())
    {
        _out += ' ';
    }

    _out += _key;
    _out += '=';

    if (!quote)
    {
        _out += _value;

        return;
    }

    _out += '\'';

    for (const char c : _value)
    {
        if ( (c == '\'') ||
             (c == '\\') )
        {
            _out += '\\';
        }

        _out += c;
    }

    _out += '\'';

    return;
}

/**
 * @brief Appends one `key=value` pair to a keyword string, where there is a
 *        value.
 *
 * @param[in,out] _out    the string.
 * @param[in]     _key    the key.
 * @param[in]     _value  the value, or none, which appends nothing.
 * @pre As append_keyword.
 */
void
append_optional(
    std::string&                      _out,
    const std::string&                _key,
    const std::optional<std::string>& _value
)
{
    if (_value)
    {
        append_keyword(_out,
                       _key,
                       *_value);
    }

    return;
}

/**
 * @brief The C layers' type for a field type, where the two share one.
 *
 * @param[in]  _type  the field type.
 * @param[out] _out   receives the C type; written only when there is one.
 * @return `true` for boolean through uuid.
 */
bool
to_layer_type(
    DFieldType       _type,
    enum dj_db_type& _out
) noexcept
{
    // the vocabulary the C layers share with DFieldType, member for member
    switch (_type)
    {
        case DFieldType::boolean:        _out = D_DB_TYPE_BOOLEAN;        break;
        case DFieldType::integer:        _out = D_DB_TYPE_INTEGER;        break;
        case DFieldType::big_integer:    _out = D_DB_TYPE_BIG_INTEGER;    break;
        case DFieldType::floating_point: _out = D_DB_TYPE_FLOATING_POINT; break;
        case DFieldType::decimal:        _out = D_DB_TYPE_DECIMAL;        break;
        case DFieldType::string:         _out = D_DB_TYPE_STRING;         break;
        case DFieldType::binary:         _out = D_DB_TYPE_BINARY;         break;
        case DFieldType::date:           _out = D_DB_TYPE_DATE;           break;
        case DFieldType::time:           _out = D_DB_TYPE_TIME;           break;
        case DFieldType::datetime:       _out = D_DB_TYPE_DATETIME;       break;
        case DFieldType::timestamp:      _out = D_DB_TYPE_TIMESTAMP;      break;
        case DFieldType::json:           _out = D_DB_TYPE_JSON;           break;
        case DFieldType::xml:            _out = D_DB_TYPE_XML;            break;
        case DFieldType::uuid:           _out = D_DB_TYPE_UUID;           break;
        case DFieldType::null:
        case DFieldType::array:
        case DFieldType::custom:
        default:
            return false;
    }

    return true;
}

}  // namespace


//==============================================================================
// 2.  FAILURES
//==============================================================================

// 2.1    Refusals
//------------------------------------------------------------------------------
/*
internal::relabel
  Only the message changes: the kind and the code are the failure's own.
*/
DFailure
internal::relabel(
    DFailure    _failure,
    const char* _from,
    const char* _to
)
{
    std::string&      message = _failure.m_message;
    const std::string label   = std::string(_from) + ": ";
    const std::size_t at      = message.find(label);
    const bool        placed  = ( (at == 0u) ||
                                  ( (at != std::string::npos)  &&
                                    (message[at - 1u] == ' ')  &&
                                    (message.find(' ') == at - 1u) ) );

    // the label where a label stands: first, or after the vendor's name
    if (placed)
    {
        message.replace(at,
                        label.size(),
                        std::string(_to) + ": ");
    }

    return _failure;
}

// 2.2    The guard (db_failure.hpp)
//------------------------------------------------------------------------------
// Defined once for each setting of D_ENV_CPP98_HAS_EXCEPTION, so that no body
// holds a conditional.
#if (D_ENV_CPP98_HAS_EXCEPTION == 1)
/*
internal::broken_precondition
  The standard exception the kind names, made from the words given.
*/
D_NORETURN void
internal::broken_precondition(
    DPrecondition      _kind,
    const std::string& _what
)
{
    // the exception the kind names; a call out of its order otherwise
    if (_kind == DPrecondition::out_of_range)
    {
        throw std::out_of_range(_what);
    }

    if (_kind == DPrecondition::invalid_argument)
    {
        throw std::invalid_argument(_what);
    }

    throw std::logic_error(_what);
}
#else
/*
internal::broken_precondition
  Nothing can be thrown, and the call cannot return: the program ends.
*/
D_NORETURN void
internal::broken_precondition(
    DPrecondition      /*_kind*/,
    const std::string& /*_what*/
)
{
    std::abort();
}
#endif  // D_ENV_CPP98_HAS_EXCEPTION


//==============================================================================
// 3.  CONFIGURATION
//==============================================================================

// 3.1    Connections
//------------------------------------------------------------------------------
/*
DConnectionConfig::DConnectionConfig
  A server on this machine at its vendor's own port, given half a minute to
answer; no limit on reading or writing, no TLS, and packets of up to 16 MiB.
*/
DConnectionConfig::DConnectionConfig()
    : m_host("localhost"),
      m_port(0),
      m_connect_timeout(std::chrono::seconds(30)),
      m_read_timeout(0),
      m_write_timeout(0),
      m_auto_reconnect(false),
      m_enable_ssl(false),
      m_verify_ssl(true),
      m_max_packet_size(16u * 1024u * 1024u)
{}

/*
DPoolConfig::DPoolConfig
  A pool of one to ten connections, a connection waited for half a minute,
idle for ten minutes and replaced after an hour; none is tried on its way out
or back.
*/
DPoolConfig::DPoolConfig()
    : m_min_connections(1),
      m_max_connections(10),
      m_connection_queue_size(100),
      m_connection_timeout(std::chrono::seconds(30)),
      m_idle_timeout(std::chrono::minutes(10)),
      m_max_lifetime(std::chrono::hours(1)),
      m_validate_on_acquire(false),
      m_validate_on_return(false)
{}


//==============================================================================
// 6.  UTILITIES
//==============================================================================

// 6.1    Connection strings
//------------------------------------------------------------------------------
/*
parse_connection_string
  The form is decided once, by the start: a scheme and `://` (or SQLite's
scheme) is a URI; otherwise a `;` outside quotes is ODBC's keyword form, and
anything else libpq's. Every field the string names is applied in order, so a
key named twice keeps its last value, as libpq keeps it.
*/
DResult<DConnectionConfig>
parse_connection_string(
    const std::string& _connection_string
)
{
    const std::string text   = ascii_trim(_connection_string);
    DConnectionConfig config;
    std::size_t       colon  = 0u;
    DResult<void>     read;

    // the URI form, then the two keyword forms
    if (is_uri(text,
               colon))
    {
        read = read_uri(text,
                        colon,
                        config);
    }
    else if (has_bare_semicolon(text))
    {
        read = read_odbc_keywords(text,
                                  config);
    }
    else
    {
        read = read_libpq_keywords(text,
                                   config);
    }

    // a string read to its end, or the failure that stopped it
    if (!read)
    {
        return internal::fail(std::move(read.error()));
    }

    return config;
}

/*
build_connection_string
  Each field is written only where it differs from DConnectionConfig()'s
default, except the ones a connection always needs, so that the string
says what was set; parse_connection_string reads back the same connection.
*/
std::string
build_connection_string(
    const DConnectionConfig& _config
)
{
    const DConnectionConfig defaults;
    std::string             text;

    // where and as whom
    if (!_config.m_host.empty())
    {
        append_keyword(text,
                       "host",
                       _config.m_host);
    }

    if (_config.m_port != 0u)
    {
        append_keyword(text,
                       "port",
                       std::to_string(_config.m_port));
    }

    if (!_config.m_database.empty())
    {
        append_keyword(text,
                       "dbname",
                       _config.m_database);
    }

    if (!_config.m_username.empty())
    {
        append_keyword(text,
                       "user",
                       _config.m_username);
    }

    if (!_config.m_password.empty())
    {
        append_keyword(text,
                       "password",
                       _config.m_password);
    }

    // the session's settings, the character set by libpq's name for it
    append_optional(text,
                    "client_encoding",
                    _config.m_charset);

    append_optional(text,
                    "schema",
                    _config.m_schema);

    // TLS: a mode only when it is asked for, then the files
    if (_config.m_enable_ssl)
    {
        append_keyword(text,
                       "sslmode",
                       (_config.m_verify_ssl) ? "verify-full"
                                            : "require");
    }

    append_optional(text,
                    "sslcert",
                    _config.m_ssl_cert);

    append_optional(text,
                    "sslkey",
                    _config.m_ssl_key);

    append_optional(text,
                    "sslrootcert",
                    _config.m_ssl_ca);

    // a timeout of its own, in whole seconds, rounded up
    if (_config.m_connect_timeout != defaults.m_connect_timeout)
    {
        const std::chrono::seconds seconds =
            std::chrono::ceil<std::chrono::seconds>(_config.m_connect_timeout);

        append_keyword(text,
                       "connect_timeout",
                       std::to_string((seconds.count() < 0) ? 0
                                                            : seconds.count()));
    }

    // everything else, as given
    for (const std::pair<const std::string, std::string>& option :
         _config.m_custom_options)
    {
        append_keyword(text,
                       option.first,
                       option.second);
    }

    return text;
}

// 6.2    Quoting and escaping
//------------------------------------------------------------------------------
/*
escape_string
  A NUL is refused first, since no SQL string literal can hold one.
*/
DResult<std::string>
escape_string(
    const std::string& _input
)
{
    std::string   escaped;
    DResult<void> clean = internal::refuse_nul(_input,
                                               "escape_string");

    // no SQL string literal can hold a NUL
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    escaped.reserve(_input.size() + 2u);

    // each quote doubled
    for (const char c : _input)
    {
        if (c == '\'')
        {
            escaped += '\'';
        }

        escaped += c;
    }

    return escaped;
}

/*
quote_identifier
  The closing quote is the one doubled inside: a backtick for backticks, a
double quote for double quotes, and `]` - not `[` - for brackets.
*/
DResult<std::string>
quote_identifier(
    const std::string& _identifier,
    DDatabaseType      _database_type
)
{
    char          opening = '"';
    char          closing = '"';
    DResult<void> clean   = internal::refuse_nul(_identifier,
                                                 "quote_identifier",
                                                 "the name");

    // no name can hold a NUL
    if (!clean)
    {
        return internal::fail(std::move(clean.error()));
    }

    // each vendor's quote; double quotes, the standard's, for the rest
    switch (_database_type)
    {
        case DDatabaseType::mariadb:
        case DDatabaseType::mysql:
        case DDatabaseType::arangodb:
        case DDatabaseType::neo4j:
            opening = '`';
            closing = '`';
            break;

        case DDatabaseType::mssql:
            opening = '[';
            closing = ']';
            break;

        default:
            break;
    }

    std::string quoted;

    quoted.reserve(_identifier.size() + 2u);
    quoted += opening;

    // the closing quote doubled wherever it appears
    for (const char c : _identifier)
    {
        if (c == closing)
        {
            quoted += closing;
        }

        quoted += c;
    }

    quoted += closing;

    return quoted;
}

// 6.3    Values as text
//------------------------------------------------------------------------------
/*
value_to_string
  Each alternative is written in the form string_to_value reads back.
*/
std::string
value_to_string(
    const DValue& _value
)
{
    return std::visit(
        [](const auto& _held) -> std::string
        {
            using held_type = std::decay_t<decltype(_held)>;

            // each alternative in the form string_to_value reads back
            if constexpr (std::is_same_v<held_type, std::monostate>)
            {
                return "NULL";
            }
            else if constexpr (std::is_same_v<held_type, bool>)
            {
                return (_held) ? "true"
                               : "false";
            }
            else if constexpr ( (std::is_same_v<held_type,
                                                re_std::int32_t>) ||
                                (std::is_same_v<held_type,
                                                re_std::int64_t>) )
            {
                return std::to_string(static_cast<long long>(_held));
            }
            else if constexpr (std::is_same_v<held_type, double>)
            {
                return format_double(_held);
            }
            else if constexpr (std::is_same_v<held_type, std::string>)
            {
                return _held;
            }
            else if constexpr (std::is_same_v<held_type,
                                              std::vector<re_std::uint8_t>>)
            {
                static const char DIGITS[] = "0123456789abcdef";
                std::string       hex;

                hex.reserve(_held.size() * 2u);

                for (const re_std::uint8_t byte : _held)
                {
                    hex += DIGITS[byte >> 4];
                    hex += DIGITS[byte & 0x0Fu];
                }

                return hex;
            }
            else
            {
                return format_time_point(_held);
            }
        },
        _value);
}

/*
string_to_value
  Each type is read as its documentation says, through the C layers' own
reading of a text (text_value), so that a value reads the same from a row as
from a string.
*/
DResult<DValue>
string_to_value(
    const std::string& _str,
    DFieldType         _type
)
{
    switch (_type)
    {
        case DFieldType::null:
            return std::monostate();

        case DFieldType::boolean:
        {
            bool read = false;

            if (!read_boolean(_str,
                              read))
            {
                return refuse_value(_str,
                                    "a boolean");
            }

            return read;
        }

        case DFieldType::integer:
        {
            re_std::int32_t read = 0;

            if (!read_int32(_str,
                            read))
            {
                return refuse_value(_str,
                                    "a 32-bit integer");
            }

            return read;
        }

        case DFieldType::big_integer:
        {
            re_std::int64_t read = 0;

            if (!read_int64(_str,
                            read))
            {
                return refuse_value(_str,
                                    "a 64-bit integer");
            }

            return read;
        }

        case DFieldType::floating_point:
        {
            DResult<double> read = read_floating(_str);

            if (!read)
            {
                return internal::fail(std::move(read.error()));
            }

            return *read;
        }

        case DFieldType::binary:
        {
            std::vector<re_std::uint8_t> bytes;

            if (!read_hex(_str,
                          bytes))
            {
                return refuse_value(_str,
                                    "hexadecimal");
            }

            return bytes;
        }

        case DFieldType::date:
        case DFieldType::datetime:
        case DFieldType::timestamp:
        {
            std::chrono::system_clock::time_point point;

            if (!read_time_point(_str,
                                 point))
            {
                return refuse_value(_str,
                                    "a date and time");
            }

            return point;
        }

        case DFieldType::decimal:
        case DFieldType::string:
        case DFieldType::time:
        case DFieldType::json:
        case DFieldType::xml:
        case DFieldType::uuid:
        case DFieldType::array:
        case DFieldType::custom:
        default:
            return _str;
    }
}

// 6.4    Names
//------------------------------------------------------------------------------
/*
get_type_name
  The names vendor_traits gives, and those of the reserved vendors, which have
no traits yet.
*/
std::string
get_type_name(
    DDatabaseType _type
)
{
    // the names vendor_traits gives, and the reserved vendors'
    switch (_type)
    {
        case DDatabaseType::mariadb:    return "MariaDB";
        case DDatabaseType::mysql:      return "MySQL";
        case DDatabaseType::postgresql: return "PostgreSQL";
        case DDatabaseType::sqlite:     return "SQLite";
        case DDatabaseType::mongodb:    return "MongoDB";
        case DDatabaseType::redis:      return "Redis";
        case DDatabaseType::arangodb:   return "ArangoDB";
        case DDatabaseType::oracle:     return "Oracle Database";
        case DDatabaseType::mssql:      return "Microsoft SQL Server";
        case DDatabaseType::db2:        return "Db2";
        case DDatabaseType::firebase:   return "Firebase";
        case DDatabaseType::cassandra:  return "Cassandra";
        case DDatabaseType::couchdb:    return "CouchDB";
        case DDatabaseType::neo4j:      return "Neo4j";
        case DDatabaseType::dynamodb:   return "DynamoDB";
        case DDatabaseType::unknown:
        default:
            return "unknown";
    }
}

/*
get_field_type_name
  The C layers name what the two vocabularies share, through to_layer_type;
the switch holds only what DFieldType alone has.
*/
std::string
get_field_type_name(
    DFieldType _type
)
{
    enum dj_db_type shared = D_DB_TYPE_NONE;

    // the C layers name what the two vocabularies share
    if (to_layer_type(_type,
                      shared))
    {
        return d_db_type_name(shared);
    }

    // and DFieldType alone has these
    switch (_type)
    {
        case DFieldType::null:   return "null";
        case DFieldType::array:  return "array";
        case DFieldType::custom: return "custom";
        default:                 return "unknown";
    }
}

NS_END  // db
NS_END  // djinterp


#endif  // D_ENV_LANG_IS_CPP17_OR_HIGHER
