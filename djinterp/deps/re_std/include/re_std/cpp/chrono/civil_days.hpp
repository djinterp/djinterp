/*******************************************************************************
* re_std [chrono]                                                 civil_days.hpp
*
* From a date to a count of days, and back:
*   The Gregorian calendar, run on in both directions without an end, as the
* standard's calendar is: a date is so many days from 1970-01-01, and that is
* the count that a sys_days holds.
*
*   THE WAY IT IS DONE is to let a year begin in March. The day that comes and
* goes is then the last of its year, and the months before it have lengths that
* one line of arithmetic gives. Four hundred years are 146,097 days, whichever
* they are.
*
*   EACH FUNCTION IS ONE EXPRESSION, for a constant expression of C++11.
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
* path:      /include/re_std/cpp/chrono/civil_days.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DIVISION THAT ROUNDS DOWN
    -------------------------
2.  FROM A DATE TO ITS DAYS
    -----------------------
3.  FROM DAYS TO THEIR DATE
    -----------------------
4.  MONTHS, LEAP YEARS AND WEEKDAYS
    -------------------------------
*/

#ifndef RE_STD_CHRONO_CIVIL_DAYS_HPP
#define RE_STD_CHRONO_CIVIL_DAYS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER


namespace re_std
{

namespace chrono
{

namespace internal
{


//==============================================================================
// 1.  DIVISION THAT ROUNDS DOWN
//==============================================================================

    /**
     * @brief A quotient, rounded down.
     *
     * @param[in] _dividend  what is divided.
     * @param[in] _divisor   by what, more than 0.
     * @return The greatest integer that is not above the quotient.
     */
    RE_STD_CONSTEXPR
    long long
    civil_divide(
        long long _dividend,
        long long _divisor
    ) RE_STD_NOEXCEPT
    {
        return (_dividend >= 0)
                   ? (_dividend / _divisor)
                   : -((_divisor - 1 - _dividend) / _divisor);
    }

    /**
     * @brief What that division leaves.
     *
     * @param[in] _dividend  what is divided.
     * @param[in] _divisor   by what, more than 0.
     * @return The rest, from 0 up to one less than the divisor.
     */
    RE_STD_CONSTEXPR
    long long
    civil_remainder(
        long long _dividend,
        long long _divisor
    ) RE_STD_NOEXCEPT
    {
        return _dividend -
               (internal::civil_divide(_dividend, _divisor) * _divisor);
    }


//==============================================================================
// 2.  FROM A DATE TO ITS DAYS
//==============================================================================

    /**
     * @brief The days from 1970-01-01 to a day of a year that begins in March.
     *
     * @param[in] _year  the year that began in March.
     * @param[in] _day   the day of it, from 0.
     * @return The days.
     */
    RE_STD_CONSTEXPR
    long long
    civil_march_days(
        long long _year,
        long long _day
    ) RE_STD_NOEXCEPT
    {
        return (_year * 365)                          +
               internal::civil_divide(_year, 4)       -
               internal::civil_divide(_year, 100)     +
               internal::civil_divide(_year, 400)     +
               _day - 719468;
    }

    /**
     * @brief The days from 1970-01-01 to a date.
     *
     * @param[in] _year   the year.
     * @param[in] _month  the month, from 1 to 12.
     * @param[in] _day    the day; one that the month has not counts on into the
     *                    next.
     * @return The days: less than 0 for a date before it.
     */
    RE_STD_CONSTEXPR
    long long
    civil_to_days(
        long long _year,
        unsigned  _month,
        unsigned  _day
    ) RE_STD_NOEXCEPT
    {
        return internal::civil_march_days(
            _year - ((_month <= 2) ? 1 : 0),
            ((153 * internal::civil_remainder(
                        static_cast<long long>(_month) + 9, 12)) + 2) / 5 +
                static_cast<long long>(_day) - 1);
    }


//==============================================================================
// 3.  FROM DAYS TO THEIR DATE
//==============================================================================

    // civil_date
    //   struct: a date, in numbers.
    struct civil_date
    {
        int      year;
        unsigned month;
        unsigned day;
    };

    /**
     * @brief A date, from its year and month as March counts them.
     *
     * @param[in] _year   the year that began in March.
     * @param[in] _month  the month of it, from 0.
     * @param[in] _day    the day of the month, from 0.
     * @return The date.
     */
    RE_STD_CONSTEXPR
    civil_date
    civil_from_month(
        long long _year,
        long long _month,
        long long _day
    ) RE_STD_NOEXCEPT
    {
        return civil_date
        {
            static_cast<int>(_year + ((_month >= 10) ? 1 : 0)),
            static_cast<unsigned>((_month < 10) ? (_month + 3) : (_month - 9)),
            static_cast<unsigned>(_day + 1)
        };
    }

    /**
     * @brief A date, from a day of a year that begins in March.
     *
     * @param[in] _year  the year that began in March.
     * @param[in] _day   the day of it, from 0.
     * @return The date.
     */
    RE_STD_CONSTEXPR
    civil_date
    civil_from_march(
        long long _year,
        long long _day
    ) RE_STD_NOEXCEPT
    {
        return internal::civil_from_month(
            _year,
            ((_day * 5) + 2) / 153,
            _day - (((153 * (((_day * 5) + 2) / 153)) + 2) / 5));
    }

    /**
     * @brief A date, from a day of four hundred years.
     *
     * @param[in] _era   the four hundred years, counted from the year 0.
     * @param[in] _year  the year of them, from 0.
     * @param[in] _day   the day of them, from 0.
     * @return The date.
     */
    RE_STD_CONSTEXPR
    civil_date
    civil_from_year(
        long long _era,
        long long _year,
        long long _day
    ) RE_STD_NOEXCEPT
    {
        return internal::civil_from_march(
            (_era * 400) + _year,
            _day - ((_year * 365) + (_year / 4) - (_year / 100)));
    }

    /**
     * @brief A date, from a day of four hundred years.
     *
     * @param[in] _era  the four hundred years, counted from the year 0.
     * @param[in] _day  the day of them, from 0.
     * @return The date.
     */
    RE_STD_CONSTEXPR
    civil_date
    civil_from_era(
        long long _era,
        long long _day
    ) RE_STD_NOEXCEPT
    {
        return internal::civil_from_year(
            _era,
            (_day - (_day / 1460) + (_day / 36524) - (_day / 146096)) / 365,
            _day);
    }

    /**
     * @brief The date that is so many days from 1970-01-01.
     *
     * @param[in] _days  the days.
     * @return The date.
     */
    RE_STD_CONSTEXPR
    civil_date
    civil_from_days(
        long long _days
    ) RE_STD_NOEXCEPT
    {
        return internal::civil_from_era(
            internal::civil_divide(_days + 719468, 146097),
            internal::civil_remainder(_days + 719468, 146097));
    }


//==============================================================================
// 4.  MONTHS, LEAP YEARS AND WEEKDAYS
//==============================================================================

    /**
     * @brief Whether a year has a 29 February.
     *
     * @param[in] _year  the year.
     * @return Whether it has.
     */
    RE_STD_CONSTEXPR
    bool
    civil_is_leap(
        long long _year
    ) RE_STD_NOEXCEPT
    {
        return ( ((_year % 4) == 0) &&
                 ( ((_year % 100) != 0) || ((_year % 400) == 0) ) );
    }

    /**
     * @brief How many days a month has.
     *
     * @param[in] _month    the month, from 1 to 12.
     * @param[in] _is_leap  whether its year has a 29 February.
     * @return The days.
     */
    RE_STD_CONSTEXPR
    unsigned
    civil_month_days(
        unsigned _month,
        bool     _is_leap
    ) RE_STD_NOEXCEPT
    {
        return (_month == 2)
                   ? (_is_leap ? 29u : 28u)
                   : (30u + ((_month + (_month >> 3)) & 1u));
    }

    /**
     * @brief The weekday of a day.
     *
     * @param[in] _days  the days from 1970-01-01, a Thursday.
     * @return The weekday, from 0, a Sunday, to 6.
     */
    RE_STD_CONSTEXPR
    unsigned
    civil_weekday(
        long long _days
    ) RE_STD_NOEXCEPT
    {
        return static_cast<unsigned>(
            internal::civil_remainder(_days + 4, 7));
    }

}  // internal

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_CIVIL_DAYS_HPP
