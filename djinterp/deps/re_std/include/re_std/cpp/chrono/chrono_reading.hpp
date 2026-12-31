/*******************************************************************************
* re_std [chrono]                                             chrono_reading.hpp
*
* A time or a date, put together from what was read:
*   A format string may name a day in many ways: by its month and day, by its
* day of the year, by a week and a weekday; and it may name it twice. The
* numbers that were read are kept as they are, and what the value needs is made
* of them at the end. All the others are then compared with it, so that Monday,
* 24 December 2026 is an error.
*
*   WHAT IS MISSING IS AN ERROR, except the lower parts of a time of a day,
* which are 0; and an hour of a clock face without AM or PM is missing one.
*
* HOW TO USE
* ----------
*   A header of re_std's <chrono> includes this one; a program has no need to.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. The language level config.hpp finds
* chooses what it declares.
*
*
* requires:  C++11 <--> C++26
* path:      /include/re_std/cpp/chrono/chrono_reading.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHAT WAS READ
    -------------
2.  YEARS AND DATES
    ---------------
3.  TIMES OF A DAY
    --------------
4.  VALUES
    ------
*/

#ifndef RE_STD_CHRONO_READING_HPP
#define RE_STD_CHRONO_READING_HPP 1

// re_std
#include "../../config.hpp"                   // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./chrono_fields.hpp"                // chrono_fields, chrono_take_day
#include "./civil_days.hpp"                   // civil_to_days, civil_month_days
#include "./day.hpp"                          // day
#include "./duration.hpp"                     // duration
#include "./duration_cast.hpp"                // duration_cast
#include "./file_clock.hpp"                   // file_clock
#include "./floor.hpp"                        // floor
#include "./gps_clock.hpp"                    // gps_clock
#include "./hh_mm_ss.hpp"                     // hh_mm_ss
#include "./local_time.hpp"                   // local_t
#include "./month.hpp"                        // month
#include "./month_day.hpp"                    // month_day
#include "./round.hpp"                        // round
#include "./system_clock.hpp"                 // system_clock
#include "./tai_clock.hpp"                    // tai_clock
#include "./time_point.hpp"                   // time_point
#include "./utc_clock.hpp"                    // utc_clock
#include "./weekday.hpp"                      // weekday
#include "./year.hpp"                         // year
#include "./year_month.hpp"                   // year_month
#include "./year_month_day.hpp"               // year_month_day
#include "../limits/numeric_limits.hpp"       // numeric_limits
#include "../type_traits/integral_constant.hpp"  // bool_constant


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  WHAT WAS READ
//==============================================================================

    // chrono_field
    //   enum: the numbers that a conversion can read.
    enum class chrono_field
        : unsigned char
    {
        year,          // the year
        century,       // the year divided by 100
        short_year,    // its last two figures
        month,         // the month, from 1
        day,           // the day of the month
        weekday,       // the weekday; 0 is Sunday
        hour,          // the hour, from 0
        short_hour,    // the hour of a clock face
        half,          // 0 before noon, 1 after it
        minute,        // the minute
        second,        // the second
        days,          // the day of the year, from 1, or days
        iso_year,      // the year of the ISO week
        iso_short,     // its last two figures
        iso_week,      // the ISO week
        sunday_week,   // the week that begins with a Sunday
        monday_week,   // the week that begins with a Monday
        offset,        // from UTC, in minutes
        count          // how many they are
    };

    // chrono_reading
    //   struct: the numbers that were read.
    struct chrono_reading
    {
        long long          values[static_cast<int>(chrono_field::count)];
        unsigned long      given;     // which of them there are, as bits
        unsigned long long fraction;  // that of the second

        chrono_reading() noexcept
            : values{},
              given(0),
              fraction(0)
        {}

        /**
         * @brief Whether a number was read.
         *
         * @param[in] _field  which one.
         * @return Whether it was.
         */
        bool
        has(
            chrono_field _field
        ) const noexcept
        {
            return ((given >> static_cast<int>(_field)) & 1ul) != 0;
        }

        /**
         * @brief A number that was read.
         *
         * @param[in] _field  which one.
         * @return It, or 0.
         */
        long long
        get(
            chrono_field _field
        ) const noexcept
        {
            return values[static_cast<int>(_field)];
        }

        /**
         * @brief Keeps a number.
         *
         * @param[in] _field  which one.
         * @param[in] _value  it.
         * @return false when another was read for it before.
         */
        bool
        set(
            chrono_field _field,
            long long    _value
        ) noexcept
        {
            if (has(_field))
            {
                return (get(_field) == _value);
            }

            values[static_cast<int>(_field)] = _value;
            given                           |= 1ul << static_cast<int>(_field);

            return true;
        }

        /**
         * @brief Whether a number is what it should be.
         *
         * @param[in] _field  which one.
         * @param[in] _value  what it should be.
         * @return Whether it is, or was not read.
         */
        bool
        agrees(
            chrono_field _field,
            long long    _value
        ) const noexcept
        {
            return ( (!has(_field)) || (get(_field) == _value) );
        }
    };


//==============================================================================
// 2.  YEARS AND DATES
//==============================================================================

    /**
     * @brief Makes a year of a century and the two figures after it.
     *
     * @param[in,out] _read   what was read.
     * @param[in]     _year   where the whole year goes.
     * @param[in]     _short  the two figures.
     * @return false when they are not those of a year that was read.
     */
    inline
    bool
    chrono_join_year(
        chrono_reading& _read,
        chrono_field    _year,
        chrono_field    _short
    )
    {
        if (!_read.has(_short))
        {
            return true;
        }

        const long long last = _read.get(_short);
        long long       year = 0;

        if (_read.has(_year))
        {
            const long long whole = _read.get(_year);

            return (((whole < 0) ? -whole : whole) % 100 == last);
        }

        if (!_read.has(chrono_field::century))
        {
            year = last + ((last < 69) ? 2000 : 1900);
        }
        else
        {
            const long long century = _read.get(chrono_field::century);

            // -5 is in the century -1, and its figures are 05
            year = ( (century >= 0) || (last == 0) )
                       ? ((century * 100) + last)
                       : (((century + 1) * 100) - last);
        }

        return _read.set(_year,
                         year);
    }

    /**
     * @brief Makes the year of an ISO week of its last two figures. Where the
     *        year of the day was read it is that one or one next to it.
     *
     * @param[in,out] _read  what was read, whole years included.
     * @return false when there is no such year.
     */
    inline
    bool
    chrono_join_iso_year(
        chrono_reading& _read
    )
    {
        if ( (!_read.has(chrono_field::iso_short)) ||
             (!_read.has(chrono_field::year)) )
        {
            return internal::chrono_join_year(_read,
                                              chrono_field::iso_year,
                                              chrono_field::iso_short);
        }

        const long long year = _read.get(chrono_field::year);

        for (long long i = year - 1; i <= year + 1; ++i)
        {
            if (((i < 0) ? -i : i) % 100 == _read.get(chrono_field::iso_short))
            {
                return _read.set(chrono_field::iso_year,
                                 i);
            }
        }

        return false;
    }

    /**
     * @brief Whether a year is in the century that was read, if one was.
     *
     * @param[in] _read  what was read.
     * @param[in] _year  the year.
     * @return Whether it is.
     */
    inline
    bool
    chrono_has_century(
        const chrono_reading& _read,
        long long             _year
    ) noexcept
    {
        return _read.agrees(chrono_field::century,
                            chrono::internal::civil_divide(_year, 100));
    }

    /**
     * @brief Finds the year that was read.
     *
     * @param[in,out] _read   what was read.
     * @param[out]    _value  the year.
     * @return false when it is not enough, or none that there is.
     */
    inline
    bool
    chrono_join_whole_year(
        chrono_reading& _read,
        chrono::year&   _value
    )
    {
        const bool      is_one =
            internal::chrono_join_year(_read,
                                       chrono_field::year,
                                       chrono_field::short_year);
        const long long year   = _read.get(chrono_field::year);

        if ( (!is_one)                         ||
             (!_read.has(chrono_field::year))  ||
             (year < -32767)                   ||
             (year > 32767) )
        {
            return false;
        }

        _value = chrono::year(static_cast<int>(year));

        return internal::chrono_has_century(_read,
                                            year);
    }

    /**
     * @brief Finds the day that was read.
     *
     * @param[in]  _read  what was read, whole years included.
     * @param[out] _days  the days from 1970-01-01.
     * @return Whether what was read is enough to find it.
     */
    inline
    bool
    chrono_find_day(
        const chrono_reading& _read,
        long long&            _days
    )
    {
        const bool has_year    = _read.has(chrono_field::year);
        const bool has_weekday = _read.has(chrono_field::weekday);
        const long long year    = _read.get(chrono_field::year);
        const long long weekday = _read.get(chrono_field::weekday);

        if ( (has_year)                        &&
             (_read.has(chrono_field::month))  &&
             (_read.has(chrono_field::day)) )
        {
            const unsigned month =
                static_cast<unsigned>(_read.get(chrono_field::month));
            const unsigned day   =
                static_cast<unsigned>(_read.get(chrono_field::day));

            _days = chrono::internal::civil_to_days(year, month, day);

            return ( (month >= 1)   &&
                     (month <= 12)  &&
                     (day >= 1)     &&
                     (day <= chrono::internal::civil_month_days(
                                 month,
                                 chrono::internal::civil_is_leap(year))) );
        }

        // a day that is found by a count has to be in the year that was read,
        // which chrono_join_date sees to
        if ( (has_year) &&
             (_read.has(chrono_field::days)) )
        {
            _days = chrono::internal::civil_to_days(year, 1, 1) +
                    _read.get(chrono_field::days) - 1;

            return true;
        }

        if ( (has_year)     &&
             (has_weekday)  &&
             ( (_read.has(chrono_field::sunday_week)) ||
               (_read.has(chrono_field::monday_week)) ) )
        {
            const bool      from_sunday = _read.has(chrono_field::sunday_week);
            const long long january     =
                chrono::internal::civil_to_days(year, 1, 1);
            const long long first       =
                chrono::internal::civil_weekday(january) +
                (from_sunday ? 0 : 6);
            const long long week        =
                _read.get(from_sunday ? chrono_field::sunday_week
                                      : chrono_field::monday_week);

            _days = january + ((7 - (first % 7)) % 7) + ((week - 1) * 7) +
                    ((weekday + (from_sunday ? 0 : 6)) % 7);

            return true;
        }

        if ( (_read.has(chrono_field::iso_year))  &&
             (_read.has(chrono_field::iso_week))  &&
             (has_weekday) )
        {
            // 4 January is always in the first week
            const long long january =
                chrono::internal::civil_to_days(
                    _read.get(chrono_field::iso_year), 1, 4);
            const long long since   =
                (chrono::internal::civil_weekday(january) + 6) % 7;

            _days = january - since +
                    ((_read.get(chrono_field::iso_week) - 1) * 7) +
                    ((weekday + 6) % 7);

            return true;
        }

        return false;
    }

    /**
     * @brief Finds the day that was read, and compares all that was read with
     *        it.
     *
     * @param[in,out] _read    what was read.
     * @param[out]    _fields  the day.
     * @return false when it is no day, or something else than the day was read
     *         too.
     */
    inline
    bool
    chrono_join_date(
        chrono_reading& _read,
        chrono_fields&  _fields
    )
    {
        long long days = 0;

        if ( (!internal::chrono_join_year(_read,
                                          chrono_field::year,
                                          chrono_field::short_year))  ||
             (!internal::chrono_join_iso_year(_read))                 ||
             (!internal::chrono_find_day(_read,
                                         days)) )
        {
            return false;
        }

        internal::chrono_take_day(_fields,
                                  days);

        const long long       year  = _fields.year;
        const chrono_iso_week week  = internal::chrono_iso_week_of(_fields);
        const bool            dates =
            ( (year >= -32767)                             &&
              (year <= 32767)                              &&
              (_read.agrees(chrono_field::year, year))     &&
              (internal::chrono_has_century(_read, year))  &&
              (_read.agrees(chrono_field::month,
                            _fields.month))                &&
              (_read.agrees(chrono_field::day,
                            _fields.day))                  &&
              (_read.agrees(chrono_field::weekday,
                            _fields.weekday))              &&
              (_read.agrees(
                   chrono_field::days,
                   internal::chrono_day_of_year(_fields) + 1)) );
        const bool            weeks =
            ( (_read.agrees(chrono_field::iso_year,
                            week.year))                      &&
              (_read.agrees(chrono_field::iso_week,
                            week.week))                      &&
              (_read.agrees(
                   chrono_field::sunday_week,
                   internal::chrono_week(_fields,
                                         _fields.weekday)))  &&
              (_read.agrees(
                   chrono_field::monday_week,
                   internal::chrono_week(
                       _fields,
                       (_fields.weekday + 6) % 7))) );

        return ( (dates) && (weeks) );
    }


//==============================================================================
// 3.  TIMES OF A DAY
//==============================================================================

    /**
     * @brief Finds the time of the day that was read.
     *
     * @param[in]  _read     what was read.
     * @param[in]  _most     the most hours that there may be.
     * @param[out] _seconds  the time, without the seconds that were read.
     * @return false when it is none, or was read twice and differs.
     */
    inline
    bool
    chrono_join_time(
        const chrono_reading& _read,
        long long             _most,
        long long&            _seconds
    )
    {
        const bool has_hour = _read.has(chrono_field::hour);
        const bool has_face = _read.has(chrono_field::short_hour);
        const bool has_half = _read.has(chrono_field::half);
        long long  hour     = _read.get(chrono_field::hour);

        if (has_face)
        {
            const long long face = _read.get(chrono_field::short_hour);

            if ( (face < 1)   ||
                 (face > 12)  ||
                 ( (!has_half) && (!has_hour) ) )
            {
                return false;
            }

            const long long found =
                (face % 12) + ((has_half ? _read.get(chrono_field::half)
                                         : (hour / 12)) * 12);

            if ( (has_hour) &&
                 (hour != found) )
            {
                return false;
            }

            hour = found;
        }
        else if (has_half)
        {
            // half a day by itself says no hour
            if ( (!has_hour) ||
                 (((hour % 24) / 12) != _read.get(chrono_field::half)) )
            {
                return false;
            }
        }

        _seconds = (hour * 3600) + (_read.get(chrono_field::minute) * 60);

        return ( (hour <= _most) &&
                 (_read.get(chrono_field::minute) <= 59) );
    }


//==============================================================================
// 4.  VALUES
//==============================================================================

    // chrono_figures
    //   trait: how many figures after the point the seconds of a Type have.
    template<typename Type>
    struct chrono_figures
        : integral_constant<unsigned, 0>
    {};

    template<typename Rep,
             typename Period>
    struct chrono_figures<chrono::duration<Rep, Period> >
        : integral_constant
          <
              unsigned,
              chrono::hh_mm_ss<chrono::duration<Rep, Period> >::fractional_width
          >
    {};

    template<typename Clock,
             typename Duration>
    struct chrono_figures<chrono::time_point<Clock, Duration> >
        : chrono_figures<Duration>
    {};

    /**
     * @brief Makes a duration of a fraction of a second.
     *
     * @param[in] _rest  the fraction.
     * @return The nearest one.
     */
    template<typename Duration,
             typename Figures>
    Duration
    chrono_part_of(
        const Figures& _rest,
        false_type
    )
    {
        return chrono::round<Duration>(_rest);
    }

    /**
     * @brief Makes a floating-point duration of a fraction of a second.
     *
     * @param[in] _rest  the fraction.
     * @return It.
     */
    template<typename Duration,
             typename Figures>
    Duration
    chrono_part_of(
        const Figures& _rest,
        true_type
    )
    {
        return chrono::duration_cast<Duration>(_rest);
    }

    /**
     * @brief Makes a duration of whole seconds.
     *
     * @param[in] _seconds  the seconds.
     * @return The last one that is not after them.
     */
    template<typename Duration>
    Duration
    chrono_floor_of(
        long long _seconds,
        false_type
    )
    {
        return chrono::floor<Duration>(chrono::duration<long long>(_seconds));
    }

    /**
     * @brief Makes a floating-point duration of whole seconds.
     *
     * @param[in] _seconds  the seconds.
     * @return It.
     */
    template<typename Duration>
    Duration
    chrono_floor_of(
        long long _seconds,
        true_type
    )
    {
        return chrono::duration_cast<Duration>(
            chrono::duration<long long>(_seconds));
    }

    /**
     * @brief Makes a duration of seconds and their fraction.
     *
     * @param[in]  _seconds   the seconds.
     * @param[in]  _fraction  the fraction, in the figures of a Duration.
     * @param[out] _value     the duration.
     * @return false when a Duration has no room for them.
     */
    template<typename Duration>
    bool
    chrono_make(
        long long          _seconds,
        unsigned long long _fraction,
        Duration&          _value
    )
    {
        typedef typename Duration::rep                              rep;
        typedef typename Duration::period                           period;
        typedef typename chrono::hh_mm_ss<Duration>::precision::period parts;
        typedef chrono::treat_as_floating_point<rep>                is_floating;

        // one more second than there are, for the fraction
        const long double most  =
            static_cast<long double>((_seconds < 0) ? -_seconds
                                                    : _seconds) + 1;
        const long double ticks =
            (most * static_cast<long double>(period::den)) /
            static_cast<long double>(period::num);

        if ( (!is_floating::value) &&
             (ticks > static_cast<long double>((numeric_limits<rep>::max)())) )
        {
            return false;
        }

        _value = internal::chrono_floor_of<Duration>(
                     _seconds,
                     integral_constant<bool, is_floating::value>());

        if (_fraction != 0)
        {
            _value += internal::chrono_part_of<Duration>(
                          chrono::duration<long long, parts>(
                              static_cast<long long>(_fraction)),
                          integral_constant<bool, is_floating::value>());
        }

        return true;
    }

    /**
     * @brief Makes a day of what was read.
     *
     * @param[in,out] _read   what was read.
     * @param[out]    _value  the value.
     * @return false when it is not enough, or too much, or none that there is.
     */
    inline
    bool
    chrono_join(
        chrono_reading& _read,
        chrono::day&    _value
    )
    {
        const long long day = _read.get(chrono_field::day);

        if ( (!_read.has(chrono_field::day))  ||
             (day < 1)                        ||
             (day > 31) )
        {
            return false;
        }

        _value = chrono::day(static_cast<unsigned>(day));

        return true;
    }

    /**
     * @brief Makes a month of what was read.
     *
     * @param[in,out] _read   what was read.
     * @param[out]    _value  the value.
     * @return false when it is not enough, or too much, or none that there is.
     */
    inline
    bool
    chrono_join(
        chrono_reading& _read,
        chrono::month&  _value
    )
    {
        const long long month = _read.get(chrono_field::month);

        if ( (!_read.has(chrono_field::month))  ||
             (month < 1)                        ||
             (month > 12) )
        {
            return false;
        }

        _value = chrono::month(static_cast<unsigned>(month));

        return true;
    }

    /**
     * @brief Makes a year of what was read.
     *
     * @param[in,out] _read   what was read.
     * @param[out]    _value  the value.
     * @return false when it is not enough, or too much, or none that there is.
     */
    inline
    bool
    chrono_join(
        chrono_reading& _read,
        chrono::year&   _value
    )
    {
        return internal::chrono_join_whole_year(_read,
                                                _value);
    }

    /**
     * @brief Makes a weekday of what was read.
     *
     * @param[in,out] _read   what was read.
     * @param[out]    _value  the value.
     * @return false when it is not enough, or too much, or none that there is.
     */
    inline
    bool
    chrono_join(
        chrono_reading&  _read,
        chrono::weekday& _value
    )
    {
        const long long weekday = _read.get(chrono_field::weekday);

        if ( (!_read.has(chrono_field::weekday))  ||
             (weekday < 0)                        ||
             (weekday > 6) )
        {
            return false;
        }

        _value = chrono::weekday(static_cast<unsigned>(weekday));

        return true;
    }

    /**
     * @brief Makes a month day of what was read.
     *
     * @param[in,out] _read   what was read.
     * @param[out]    _value  the value.
     * @return false when it is not enough, or too much, or none that there is.
     */
    inline
    bool
    chrono_join(
        chrono_reading&    _read,
        chrono::month_day& _value
    )
    {
        chrono::month month;
        chrono::day   day;

        if ( (!internal::chrono_join(_read, month)) ||
             (!internal::chrono_join(_read, day)) )
        {
            return false;
        }

        _value = chrono::month_day(month,
                                   day);

        return _value.ok();
    }

    /**
     * @brief Makes a year month of what was read.
     *
     * @param[in,out] _read   what was read.
     * @param[out]    _value  the value.
     * @return false when it is not enough, or too much, or none that there is.
     */
    inline
    bool
    chrono_join(
        chrono_reading&     _read,
        chrono::year_month& _value
    )
    {
        chrono::year  year;
        chrono::month month;

        if ( (!internal::chrono_join(_read, year)) ||
             (!internal::chrono_join(_read, month)) )
        {
            return false;
        }

        _value = chrono::year_month(year,
                                    month);

        return true;
    }

    /**
     * @brief Makes a date of what was read.
     *
     * @param[in,out] _read   what was read.
     * @param[out]    _value  the value.
     * @return false when it is not enough, or too much, or none that there is.
     */
    inline
    bool
    chrono_join(
        chrono_reading&         _read,
        chrono::year_month_day& _value
    )
    {
        chrono_fields fields;

        if (!internal::chrono_join_date(_read,
                                        fields))
        {
            return false;
        }

        _value = chrono::year_month_day(chrono::year(fields.year),
                                        chrono::month(fields.month),
                                        chrono::day(fields.day));

        return true;
    }

    /**
     * @brief Makes a duration of what was read.
     *
     * @param[in,out] _read   what was read.
     * @param[out]    _value  the value.
     * @return false when it is not enough, or too much, or none that there is.
     */
    template<typename Rep,
             typename Period>
    bool
    chrono_join(
        chrono_reading&                _read,
        chrono::duration<Rep, Period>& _value
    )
    {
        long long seconds = 0;

        // one of the five parts of a time, or days
        const bool has_time =
            ( ((_read.given >> static_cast<int>(chrono_field::hour)) &
               31ul) != 0 );

        if ( ( (!has_time) &&
               (!_read.has(chrono_field::days)) )    ||
             (!internal::chrono_join_time(_read,
                                          99999999,
                                          seconds))  ||
             (_read.get(chrono_field::second) > 59) )
        {
            return false;
        }

        return internal::chrono_make(
            (_read.get(chrono_field::days) * 86400) + seconds +
                _read.get(chrono_field::second),
            _read.fraction,
            _value);
    }

    /**
     * @brief Finds the time that was read, in seconds since 1970, and of UTC if
     *        a zone's offset was read.
     *
     * @param[in,out] _read      what was read.
     * @param[in]     _is_local  whether the offset has no say.
     * @param[out]    _seconds   the time, without the seconds that were read.
     * @return false when it is none.
     */
    inline
    bool
    chrono_join_seconds(
        chrono_reading& _read,
        bool            _is_local,
        long long&      _seconds
    )
    {
        chrono_fields fields;
        long long     time = 0;

        if ( (!internal::chrono_join_date(_read, fields)) ||
             (!internal::chrono_join_time(_read, 23, time)) )
        {
            return false;
        }

        _seconds = (fields.days * 86400) + time -
                   (_is_local ? 0 : (_read.get(chrono_field::offset) * 60));

        return true;
    }

    /**
     * @brief Makes a time of system_clock of what was read.
     *
     * @param[in,out] _read   what was read.
     * @param[out]    _value  the time.
     * @return false when it is not enough, or too much, or no time.
     */
    template<typename Duration>
    bool
    chrono_join(
        chrono_reading&                                     _read,
        chrono::time_point<chrono::system_clock, Duration>& _value
    )
    {
        long long seconds = 0;
        Duration  since   = Duration::zero();

        if ( (!internal::chrono_join_seconds(_read, false, seconds))  ||
             (_read.get(chrono_field::second) > 59)                   ||
             (!internal::chrono_make(
                   seconds + _read.get(chrono_field::second),
                   _read.fraction,
                   since)) )
        {
            return false;
        }

        _value = chrono::time_point<chrono::system_clock, Duration>(since);

        return true;
    }

    /**
     * @brief Makes a time of local_t of what was read.
     *
     * @param[in,out] _read   what was read.
     * @param[out]    _value  the time.
     * @return false when it is not enough, or too much, or no time.
     */
    template<typename Duration>
    bool
    chrono_join(
        chrono_reading&                                _read,
        chrono::time_point<chrono::local_t, Duration>& _value
    )
    {
        long long seconds = 0;
        Duration  since   = Duration::zero();

        if ( (!internal::chrono_join_seconds(_read, true, seconds))  ||
             (_read.get(chrono_field::second) > 59)                  ||
             (!internal::chrono_make(
                   seconds + _read.get(chrono_field::second),
                   _read.fraction,
                   since)) )
        {
            return false;
        }

        _value = chrono::time_point<chrono::local_t, Duration>(since);

        return true;
    }

    /**
     * @brief Makes a time of file_clock of what was read.
     *
     * @param[in,out] _read   what was read.
     * @param[out]    _value  the time.
     * @return false when it is not enough, or too much, or no time.
     */
    template<typename Duration>
    bool
    chrono_join(
        chrono_reading&                                   _read,
        chrono::time_point<chrono::file_clock, Duration>& _value
    )
    {
        long long seconds = 0;
        Duration  since   = Duration::zero();

        if ( (!internal::chrono_join_seconds(_read, false, seconds))  ||
             (_read.get(chrono_field::second) > 59)                   ||
             (!internal::chrono_make(
                   seconds + _read.get(chrono_field::second),
                   _read.fraction,
                   since)) )
        {
            return false;
        }

        _value = chrono::time_point<chrono::file_clock, Duration>(since);

        return true;
    }

    /**
     * @brief Makes a time of tai_clock of what was read.
     *
     * @param[in,out] _read   what was read.
     * @param[out]    _value  the time.
     * @return false when it is not enough, or too much, or no time.
     */
    template<typename Duration>
    bool
    chrono_join(
        chrono_reading&                                  _read,
        chrono::time_point<chrono::tai_clock, Duration>& _value
    )
    {
        long long seconds = 0;
        Duration  since   = Duration::zero();

        if ( (!internal::chrono_join_seconds(_read, false, seconds))  ||
             (_read.get(chrono_field::second) > 59)                   ||
             (!internal::chrono_make(
                   seconds + _read.get(chrono_field::second) +
                       (4383LL * 86400),
                   _read.fraction,
                   since)) )
        {
            return false;
        }

        _value = chrono::time_point<chrono::tai_clock, Duration>(since);

        return true;
    }

    /**
     * @brief Makes a time of gps_clock of what was read.
     *
     * @param[in,out] _read   what was read.
     * @param[out]    _value  the time.
     * @return false when it is not enough, or too much, or no time.
     */
    template<typename Duration>
    bool
    chrono_join(
        chrono_reading&                                  _read,
        chrono::time_point<chrono::gps_clock, Duration>& _value
    )
    {
        long long seconds = 0;
        Duration  since   = Duration::zero();

        if ( (!internal::chrono_join_seconds(_read, false, seconds))  ||
             (_read.get(chrono_field::second) > 59)                   ||
             (!internal::chrono_make(
                   seconds + _read.get(chrono_field::second) -
                       (3657LL * 86400),
                   _read.fraction,
                   since)) )
        {
            return false;
        }

        _value = chrono::time_point<chrono::gps_clock, Duration>(since);

        return true;
    }

    /**
     * @brief Makes a time of utc_clock of what was read.
     *
     * @param[in,out] _read   what was read.
     * @param[out]    _value  the time.
     * @return false when it is not enough, or too much, or no time.
     */
    template<typename Duration>
    bool
    chrono_join(
        chrono_reading&                                  _read,
        chrono::time_point<chrono::utc_clock, Duration>& _value
    )
    {
        long long seconds = 0;
        Duration  since   = Duration::zero();

        if (!internal::chrono_join_seconds(_read, false, seconds))
        {
            return false;
        }

        // the minute, and then its seconds: a minute may have 61
        const chrono::duration<long long> start(seconds);
        const long long                   whole =
            seconds + chrono::internal::leap_seconds_before(start).count() +
            _read.get(chrono_field::second);

        if ( (_read.get(chrono_field::second) > 59) &&
             (!chrono::internal::leap_seconds_at(
                   chrono::duration<long long>(whole)).is_leap_second) )
        {
            return false;
        }

        if (!internal::chrono_make(whole,
                                   _read.fraction,
                                   since))
        {
            return false;
        }

        _value = chrono::time_point<chrono::utc_clock, Duration>(since);

        return true;
    }
}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_READING_HPP
