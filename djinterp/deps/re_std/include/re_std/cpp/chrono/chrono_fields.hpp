/*******************************************************************************
* re_std [chrono]                                              chrono_fields.hpp
*
* A time or a date, taken apart into numbers:
*   What a conversion writes is one of these numbers. A type of <chrono> has a
* chrono_take that fills in those that it has.
*
*   NO TYPE IS TOO SMALL FOR IT: hours and days are counted in long long here,
* so that a sys_time far from 1970, or a duration of many years, is taken apart
* as it is.
*
*   A FRACTION OF A SECOND is a number of the figures that hh_mm_ss gives the
* duration. One of a floating-point number is rounded to the nearest, but for
* one that would make 60 seconds of 59.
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
* path:      /include/re_std/cpp/chrono/chrono_fields.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  THE NUMBERS
    -----------
2.  DATES
    -----
3.  TIMES OF A DAY
    --------------
4.  TIMES OF CLOCKS
    ---------------
*/

#ifndef RE_STD_CHRONO_FIELDS_HPP
#define RE_STD_CHRONO_FIELDS_HPP 1

// re_std
#include "../../config.hpp"                    // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./civil_days.hpp"                    // civil_from_days, civil_to_days
#include "./clock_cast.hpp"                    // clock_cast
#include "./day.hpp"                           // day
#include "./duration.hpp"                      // duration
#include "./duration_arithmetic.hpp"           // differences
#include "./duration_cast.hpp"                 // duration_cast
#include "./duration_compare.hpp"              // whether one is less
#include "./file_clock.hpp"                    // file_clock
#include "./floor.hpp"                         // floor
#include "./gps_clock.hpp"                     // gps_clock
#include "./hh_mm_ss.hpp"                      // hh_mm_ss
#include "./local_time.hpp"                    // local_t
#include "./local_time_format.hpp"             // local_time_format_t
#include "./month.hpp"                         // month
#include "./month_day.hpp"                     // month_day
#include "./month_day_last.hpp"                // month_day_last
#include "./month_weekday.hpp"                 // month_weekday
#include "./month_weekday_last.hpp"            // month_weekday_last
#include "./system_clock.hpp"                  // system_clock
#include "./tai_clock.hpp"                     // tai_clock
#include "./time_point.hpp"                    // time_point
#include "./treat_as_floating_point.hpp"       // treat_as_floating_point
#include "./utc_clock.hpp"                     // utc_clock
#include "./weekday.hpp"                       // weekday
#include "./year.hpp"                          // year
#include "./year_month.hpp"                    // year_month
#include "./year_month_day.hpp"                // year_month_day
#include "./year_month_day_last.hpp"           // year_month_day_last
#include "./year_month_weekday.hpp"            // year_month_weekday
#include "./year_month_weekday_last.hpp"       // year_month_weekday_last
#include "../cstdint/cstdint.hpp"              // intmax_t
#include "../format/format_error.hpp"          // format_throw
#include "../type_traits/integral_constant.hpp"  // integral_constant
#include "../ratio/ratio.hpp"                  // ratio

// std
#include <cstddef>  // size_t


namespace re_std
{

namespace internal
{


//==============================================================================
// 1.  THE NUMBERS
//==============================================================================

    // chrono_fields
    //   struct: the parts of a time.
    struct chrono_fields
    {
        int                year;         // the year
        unsigned           month;        // the month, from 1
        unsigned           day;          // the day of the month, from 1
        unsigned           weekday;      // the weekday; 0 is Sunday
        long long          days;         // the days from 1970-01-01
        bool               is_negative;  // whether a duration is less than none
        unsigned long long hours;        // the hours; a duration may have 100
        unsigned           minutes;      // the minutes, from 0 to 59
        unsigned           seconds;      // the seconds; 60 in a leap second
        unsigned long long rest;         // the fraction of a second
        unsigned           rest_width;   // of how many figures it is
        bool               has_offset;   // whether a zone's offset is known
        long long          offset;       // that, in seconds
        const char*        zone;         // a zone's name, or null
        std::size_t        zone_size;    // its characters
        intmax_t           numerator;    // of the seconds of a duration's tick
        intmax_t           denominator;  // of them

        /**
         * @brief Makes numbers that are all 0.
         */
        constexpr
        chrono_fields() noexcept
            : year(0),
              month(0),
              day(0),
              weekday(0),
              days(0),
              is_negative(false),
              hours(0),
              minutes(0),
              seconds(0),
              rest(0),
              rest_width(0),
              has_offset(false),
              offset(0),
              zone(nullptr),
              zone_size(0),
              numerator(1),
              denominator(1)
        {}
    };


//==============================================================================
// 2.  DATES
//==============================================================================

    /**
     * @brief Takes apart a date.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _year    the year.
     * @param[in]     _month   the month.
     * @param[in]     _day     the day of it.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take_date(
        chrono_fields& _fields,
        int            _year,
        unsigned       _month,
        unsigned       _day
    )
    {
        _fields.year    = _year;
        _fields.month   = _month;
        _fields.day     = _day;
        _fields.days    = chrono::internal::civil_to_days(_year,
                                                  _month,
                                                  _day);
        _fields.weekday = chrono::internal::civil_weekday(_fields.days);

        return;
    }

    /**
     * @brief Takes apart a day.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _days    the days from 1970-01-01 to it.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take_day(
        chrono_fields& _fields,
        long long      _days
    )
    {
        const chrono::internal::civil_date date =
            chrono::internal::civil_from_days(_days);

        _fields.year    = date.year;
        _fields.month   = date.month;
        _fields.day     = date.day;
        _fields.days    = _days;
        _fields.weekday = chrono::internal::civil_weekday(_days);

        return;
    }

    /**
     * @brief Which day of its year a day is.
     *
     * @param[in] _fields  the day.
     * @return It, from 0.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    unsigned
    chrono_day_of_year(
        const chrono_fields& _fields
    ) noexcept
    {
        return static_cast<unsigned>(
            _fields.days -
            chrono::internal::civil_to_days(_fields.year, 1, 1));
    }

    /**
     * @brief Which week of its year a day is in, where the first one begins
     *        with the first of a weekday.
     *
     * @param[in] _fields  the day.
     * @param[in] _since   the days since the last one of that weekday.
     * @return The week, 0 for the days before the first one.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    unsigned
    chrono_week(
        const chrono_fields& _fields,
        unsigned             _since
    ) noexcept
    {
        return (internal::chrono_day_of_year(_fields) + 7 - _since) / 7;
    }

    // chrono_iso_week
    //   struct: a week as ISO 8601 counts them.
    struct chrono_iso_week
    {
        long long year;
        long long week;
    };

    /**
     * @brief Which ISO week a day is in. The week belongs to the year that its
     *        Thursday is in.
     *
     * @param[in] _fields  the day.
     * @return The week and its year.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    chrono_iso_week
    chrono_iso_week_of(
        const chrono_fields& _fields
    ) noexcept
    {
        const long long thursday =
            _fields.days + 3 -
            static_cast<long long>((_fields.weekday + 6) % 7);
        const long long year     =
            chrono::internal::civil_from_days(thursday).year;
        const long long january  =
            chrono::internal::civil_to_days(year, 1, 1);

        return chrono_iso_week
        {
            year,
            ((thursday - january) / 7) + 1
        };
    }

    /**
     * @brief Takes apart a day.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&     _fields,
        const chrono::day& _value
    )
    {
        _fields.day = static_cast<unsigned>(_value);

        return;
    }

    /**
     * @brief Takes apart a month.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&       _fields,
        const chrono::month& _value
    )
    {
        _fields.month = static_cast<unsigned>(_value);

        return;
    }

    /**
     * @brief Takes apart a year.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&      _fields,
        const chrono::year& _value
    )
    {
        _fields.year = static_cast<int>(_value);

        return;
    }

    /**
     * @brief Takes apart a weekday.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&         _fields,
        const chrono::weekday& _value
    )
    {
        _fields.weekday = _value.c_encoding();

        return;
    }

    /**
     * @brief Takes apart a weekday_indexed.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&                 _fields,
        const chrono::weekday_indexed& _value
    )
    {
        _fields.weekday = _value.weekday().c_encoding();

        return;
    }

    /**
     * @brief Takes apart a weekday_last.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&              _fields,
        const chrono::weekday_last& _value
    )
    {
        _fields.weekday = _value.weekday().c_encoding();

        return;
    }

    /**
     * @brief Takes apart a month_day.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&           _fields,
        const chrono::month_day& _value
    )
    {
        _fields.month = static_cast<unsigned>(_value.month());
        _fields.day   = static_cast<unsigned>(_value.day());

        return;
    }

    /**
     * @brief Takes apart a month_day_last.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&                _fields,
        const chrono::month_day_last& _value
    )
    {
        _fields.month = static_cast<unsigned>(_value.month());

        return;
    }

    /**
     * @brief Takes apart a month_weekday.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&               _fields,
        const chrono::month_weekday& _value
    )
    {
        _fields.month   = static_cast<unsigned>(_value.month());
        _fields.weekday = _value.weekday_indexed().weekday().c_encoding();

        return;
    }

    /**
     * @brief Takes apart a month_weekday_last.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&                    _fields,
        const chrono::month_weekday_last& _value
    )
    {
        _fields.month   = static_cast<unsigned>(_value.month());
        _fields.weekday = _value.weekday_last().weekday().c_encoding();

        return;
    }

    /**
     * @brief Takes apart a year_month.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&            _fields,
        const chrono::year_month& _value
    )
    {
        _fields.year  = static_cast<int>(_value.year());
        _fields.month = static_cast<unsigned>(_value.month());

        return;
    }

    /**
     * @brief Takes apart a year_month_day.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&                _fields,
        const chrono::year_month_day& _value
    )
    {
        internal::chrono_take_date(_fields,
                                   static_cast<int>(_value.year()),
                                   static_cast<unsigned>(_value.month()),
                                   static_cast<unsigned>(_value.day()));

        return;
    }

    /**
     * @brief Takes apart a year_month_day_last.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&                     _fields,
        const chrono::year_month_day_last& _value
    )
    {
        internal::chrono_take(_fields,
                              chrono::year_month_day(_value));

        return;
    }

    /**
     * @brief Takes apart a year_month_weekday.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&                    _fields,
        const chrono::year_month_weekday& _value
    )
    {
        internal::chrono_take_day(
            _fields,
            chrono::sys_days(_value).time_since_epoch().count());

        return;
    }

    /**
     * @brief Takes apart a year_month_weekday_last.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&                         _fields,
        const chrono::year_month_weekday_last& _value
    )
    {
        internal::chrono_take_day(
            _fields,
            chrono::sys_days(_value).time_since_epoch().count());

        return;
    }


//==============================================================================
// 3.  TIMES OF A DAY
//==============================================================================

    /**
     * @brief Sets the hours, minutes and seconds.
     *
     * @param[in,out] _fields   where they go.
     * @param[in]     _seconds  all the seconds.
     */
    inline
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take_seconds(
        chrono_fields&     _fields,
        unsigned long long _seconds
    )
    {
        _fields.hours   = _seconds / 3600;
        _fields.minutes = static_cast<unsigned>((_seconds / 60) % 60);
        _fields.seconds = static_cast<unsigned>(_seconds % 60);

        return;
    }

    /**
     * @brief Takes apart a duration that is an integer.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _time    the duration.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take_time(
        chrono_fields&  _fields,
        const Duration& _time,
        false_type
    )
    {
        typedef chrono::duration<long long>                    whole_seconds;
        typedef typename chrono::hh_mm_ss<Duration>::precision precision;
        typedef chrono::duration<long long,
                                 typename precision::period>   figures;

        const whole_seconds whole =
            chrono::duration_cast<whole_seconds>(_time);
        const figures       rest  =
            chrono::duration_cast<figures>(_time - whole);

        // the parts are taken without their sign after the cast, for the least
        // duration has none that is without it
        const unsigned long long count =
            static_cast<unsigned long long>(whole.count());
        const unsigned long long left  =
            static_cast<unsigned long long>(rest.count());

        _fields.is_negative = (_time < Duration::zero());
        _fields.rest_width  = chrono::hh_mm_ss<Duration>::fractional_width;
        _fields.rest        = _fields.is_negative ? (0 - left) : left;
        internal::chrono_take_seconds(
            _fields,
            _fields.is_negative ? (0 - count) : count);

        return;
    }

    /**
     * @brief Takes apart a duration that is a floating-point number.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _time    the duration.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take_time(
        chrono_fields&  _fields,
        const Duration& _time,
        true_type
    )
    {
        typedef chrono::duration<long long>                    whole_seconds;
        typedef typename chrono::hh_mm_ss<Duration>::precision precision;
        typedef chrono::duration<long double,
                                 typename precision::period>   figures;
        typedef chrono::duration<long double,
                                 typename Duration::period>    exact;

        const exact time(chrono::internal::chrono_magnitude(_time));

        // this holds for no NaN
        if (!(chrono::duration<long double>(time).count() < 9.0e18L))
        {
            internal::format_throw("format: a time without an end");
        }

        const whole_seconds whole = chrono::duration_cast<whole_seconds>(time);
        const long double   rest  = figures(time - whole).count();
        const unsigned long long all =
            static_cast<unsigned long long>(precision::period::den);
        unsigned long long  count =
            static_cast<unsigned long long>(whole.count());
        unsigned long long  left  = static_cast<unsigned long long>(rest);
        const long double   half  = rest - static_cast<long double>(left);

        // to the nearest, and from the middle to the even one; but a type
        // without figures after the point is cut
        if ( (all != 1)  &&
             ( (half > 0.5L) ||
               ( (half == 0.5L) && ((left % 2) != 0) ) ) )
        {
            ++left;
        }

        if (left >= all)
        {
            // 59 stay 59
            if ((count % 60) == 59)
            {
                left = all - 1;
            }
            else
            {
                left = 0;
                ++count;
            }
        }

        _fields.is_negative = (_time < Duration::zero());
        _fields.rest_width  = chrono::hh_mm_ss<Duration>::fractional_width;
        _fields.rest        = left;
        internal::chrono_take_seconds(_fields,
                                      count);

        return;
    }

    /**
     * @brief Takes apart a duration.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    template<typename Rep,
             typename Period>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&               _fields,
        const chrono::duration<Rep, Period>& _value
    )
    {
        _fields.numerator   = Period::num;
        _fields.denominator = Period::den;
        internal::chrono_take_time(
            _fields,
            _value,
            integral_constant<
                bool,
                chrono::treat_as_floating_point<Rep>::value>());

        return;
    }

    /**
     * @brief Takes apart a hh_mm_ss.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&            _fields,
        const chrono::hh_mm_ss<Duration>& _value
    )
    {
        internal::chrono_take(_fields,
                              _value.to_duration());

        return;
    }

    /**
     * @brief Takes apart a time since 1970.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _time    the time.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take_point(
        chrono_fields&  _fields,
        const Duration& _time
    )
    {
        typedef chrono::duration<long long, ratio<86400> > whole_days;

        const whole_days day = chrono::floor<whole_days>(_time);

        internal::chrono_take_day(_fields,
                                  day.count());
        internal::chrono_take(_fields,
                              _time - day);

        return;
    }


//==============================================================================
// 4.  TIMES OF CLOCKS
//==============================================================================

    /**
     * @brief Takes apart a time_point.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&                            _fields,
        const chrono::time_point<chrono::system_clock, Duration>& _value
    )
    {
        internal::chrono_take_point(_fields,
                                    _value.time_since_epoch());

        _fields.has_offset = true;
        _fields.zone       = "UTC";
        _fields.zone_size  = 3;

        return;
    }

    /**
     * @brief Takes apart a time_point.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&                         _fields,
        const chrono::time_point<chrono::utc_clock, Duration>& _value
    )
    {
        const chrono::leap_second_info info =
            chrono::internal::leap_seconds_at(_value.time_since_epoch());

        internal::chrono_take_point(_fields,
                                    _value.time_since_epoch() - info.elapsed);

        // the time before it, and one more: the 60th second
        if (info.is_leap_second)
        {
            ++_fields.seconds;
        }

        _fields.has_offset = true;
        _fields.zone       = "UTC";
        _fields.zone_size  = 3;

        return;
    }

    /**
     * @brief Takes apart a time_point.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&                         _fields,
        const chrono::time_point<chrono::tai_clock, Duration>& _value
    )
    {
        // 1958 is 4,383 days before 1970
        internal::chrono_take_point(
            _fields,
            _value.time_since_epoch() - chrono::days(4383));

        _fields.has_offset = true;
        _fields.zone       = "TAI";
        _fields.zone_size  = 3;

        return;
    }

    /**
     * @brief Takes apart a time_point.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&                         _fields,
        const chrono::time_point<chrono::gps_clock, Duration>& _value
    )
    {
        // 1980-01-06 is 3,657 days after 1970-01-01
        internal::chrono_take_point(
            _fields,
            _value.time_since_epoch() + chrono::days(3657));

        _fields.has_offset = true;
        _fields.zone       = "GPS";
        _fields.zone_size  = 3;

        return;
    }

    /**
     * @brief Takes apart a time_point.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&                          _fields,
        const chrono::time_point<chrono::file_clock, Duration>& _value
    )
    {
        internal::chrono_take(_fields,
                              chrono::file_clock::to_sys(_value));

        return;
    }

    /**
     * @brief Takes apart a time_point.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&                       _fields,
        const chrono::time_point<chrono::local_t, Duration>& _value
    )
    {
        internal::chrono_take_point(_fields,
                                    _value.time_since_epoch());

        return;
    }

    /**
     * @brief Takes apart a local_time_format_t.
     *
     * @param[in,out] _fields  where its parts go.
     * @param[in]     _value   it.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR_CPP20
    void
    chrono_take(
        chrono_fields&                       _fields,
        const chrono::internal::local_time_format_t<Duration>& _value
    )
    {
        internal::chrono_take_point(_fields,
                                    _value.time.time_since_epoch());

        if (_value.abbrev != nullptr)
        {
            _fields.zone      = _value.abbrev->data();
            _fields.zone_size = _value.abbrev->size();
        }

        if (_value.offset_sec != nullptr)
        {
            _fields.has_offset = true;
            _fields.offset     = _value.offset_sec->count();
        }

        return;
    }
}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_FIELDS_HPP
