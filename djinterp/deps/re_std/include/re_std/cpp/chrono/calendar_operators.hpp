/*******************************************************************************
* re_std [chrono]                                         calendar_operators.hpp
*
* The stroke that makes dates:
*   2026y/December/24, December/24/2026 and 24d/December/2026 are one date, in
* the three orders that are written. The type of the first part says which order
* it is, so that a plain int may stand for the others.
*
*   WHAT IS LEFT OUT IS LEFT OUT OF THE TYPE: 2026y/December is a year_month,
* and December/24 a month_day. Where a weekday or the word last is one of the
* parts, the type is one that knows it.
*
*   THE FORTY ARE THOSE OF THE STANDARD, and a pair that could mean two things,
* 12/24, is a division of ints.
*
*   C++20, BACK-PORTED to C++11, and to constant expressions there.
*
* HOW TO USE
* ----------
*   Include this header for the operator/ of the calendar, part of re_std's
* <chrono>.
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
* path:      /include/re_std/cpp/chrono/calendar_operators.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MONTHS AND THEIR DAYS
    ---------------------
2.  MONTHS AND THEIR WEEKDAYS
    -------------------------
3.  DATES
    -----
4.  WEEKDAYS OF A MONTH OF A YEAR
    -----------------------------
*/

#ifndef RE_STD_CHRONO_CALENDAR_OPERATORS_HPP
#define RE_STD_CHRONO_CALENDAR_OPERATORS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./day.hpp"                      // day
#include "./last_spec.hpp"                // last_spec
#include "./month.hpp"                    // month
#include "./month_day.hpp"                // month_day
#include "./month_day_last.hpp"           // month_day_last
#include "./month_weekday.hpp"            // month_weekday
#include "./month_weekday_last.hpp"       // month_weekday_last
#include "./weekday.hpp"                  // weekday_indexed, weekday_last
#include "./year.hpp"                     // year
#include "./year_month.hpp"               // year_month
#include "./year_month_day.hpp"           // year_month_day
#include "./year_month_day_last.hpp"      // year_month_day_last
#include "./year_month_weekday.hpp"       // year_month_weekday
#include "./year_month_weekday_last.hpp"  // year_month_weekday_last


namespace re_std
{

namespace chrono
{


//==============================================================================
// 1.  MONTHS AND THEIR DAYS
//==============================================================================

    /**
     * @brief A month of a year: 2026y/December.
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month
    operator/(
        const year&  _lhs,
        const month& _rhs
    ) RE_STD_NOEXCEPT
    {
        return year_month(_lhs,
                          _rhs);
    }

    /**
     * @brief A month of a year: 2026y/12.
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month
    operator/(
        const year& _lhs,
        int         _rhs
    ) RE_STD_NOEXCEPT
    {
        return year_month(_lhs,
                          month(static_cast<unsigned>(_rhs)));
    }

    /**
     * @brief A day of a month: December/24d.
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    month_day
    operator/(
        const month& _lhs,
        const day&   _rhs
    ) RE_STD_NOEXCEPT
    {
        return month_day(_lhs,
                         _rhs);
    }

    /**
     * @brief A day of a month: December/24.
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    month_day
    operator/(
        const month& _lhs,
        int          _rhs
    ) RE_STD_NOEXCEPT
    {
        return month_day(_lhs,
                         day(static_cast<unsigned>(_rhs)));
    }

    /**
     * @brief A day of a month: 12/24d.
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    month_day
    operator/(
        int        _lhs,
        const day& _rhs
    ) RE_STD_NOEXCEPT
    {
        return month_day(month(static_cast<unsigned>(_lhs)),
                         _rhs);
    }

    /**
     * @brief A day of a month: 24d/December.
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    month_day
    operator/(
        const day&   _lhs,
        const month& _rhs
    ) RE_STD_NOEXCEPT
    {
        return month_day(_rhs,
                         _lhs);
    }

    /**
     * @brief A day of a month: 24d/12.
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    month_day
    operator/(
        const day& _lhs,
        int        _rhs
    ) RE_STD_NOEXCEPT
    {
        return month_day(month(static_cast<unsigned>(_rhs)),
                         _lhs);
    }

    /**
     * @brief The last day of a month: February/last.
     *
     * @param[in] _lhs  what is before the stroke.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    month_day_last
    operator/(
        const month& _lhs,
        last_spec
    ) RE_STD_NOEXCEPT
    {
        return month_day_last(_lhs);
    }

    /**
     * @brief The last day of a month: 2/last.
     *
     * @param[in] _lhs  what is before the stroke.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    month_day_last
    operator/(
        int _lhs,
        last_spec
    ) RE_STD_NOEXCEPT
    {
        return month_day_last(month(static_cast<unsigned>(_lhs)));
    }

    /**
     * @brief The last day of a month: last/February.
     *
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    month_day_last
    operator/(
        last_spec,
        const month& _rhs
    ) RE_STD_NOEXCEPT
    {
        return month_day_last(_rhs);
    }

    /**
     * @brief The last day of a month: last/2.
     *
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    month_day_last
    operator/(
        last_spec,
        int _rhs
    ) RE_STD_NOEXCEPT
    {
        return month_day_last(month(static_cast<unsigned>(_rhs)));
    }


//==============================================================================
// 2.  MONTHS AND THEIR WEEKDAYS
//==============================================================================

    /**
     * @brief The fourth Thursday of a month: November/Thursday[4].
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    month_weekday
    operator/(
        const month&           _lhs,
        const weekday_indexed& _rhs
    ) RE_STD_NOEXCEPT
    {
        return month_weekday(_lhs,
                             _rhs);
    }

    /**
     * @brief The fourth Thursday of a month: 11/Thursday[4].
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    month_weekday
    operator/(
        int                    _lhs,
        const weekday_indexed& _rhs
    ) RE_STD_NOEXCEPT
    {
        return month_weekday(month(static_cast<unsigned>(_lhs)),
                             _rhs);
    }

    /**
     * @brief The fourth Thursday of a month: Thursday[4]/November.
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    month_weekday
    operator/(
        const weekday_indexed& _lhs,
        const month&           _rhs
    ) RE_STD_NOEXCEPT
    {
        return month_weekday(_rhs,
                             _lhs);
    }

    /**
     * @brief The fourth Thursday of a month: Thursday[4]/11.
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    month_weekday
    operator/(
        const weekday_indexed& _lhs,
        int                    _rhs
    ) RE_STD_NOEXCEPT
    {
        return month_weekday(month(static_cast<unsigned>(_rhs)),
                             _lhs);
    }

    /**
     * @brief The last Monday of a month: November/Monday[last].
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    month_weekday_last
    operator/(
        const month&        _lhs,
        const weekday_last& _rhs
    ) RE_STD_NOEXCEPT
    {
        return month_weekday_last(_lhs,
                                  _rhs);
    }

    /**
     * @brief The last Monday of a month: 11/Monday[last].
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    month_weekday_last
    operator/(
        int                 _lhs,
        const weekday_last& _rhs
    ) RE_STD_NOEXCEPT
    {
        return month_weekday_last(month(static_cast<unsigned>(_lhs)),
                                  _rhs);
    }

    /**
     * @brief The last Monday of a month: Monday[last]/November.
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    month_weekday_last
    operator/(
        const weekday_last& _lhs,
        const month&        _rhs
    ) RE_STD_NOEXCEPT
    {
        return month_weekday_last(_rhs,
                                  _lhs);
    }

    /**
     * @brief The last Monday of a month: Monday[last]/11.
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    month_weekday_last
    operator/(
        const weekday_last& _lhs,
        int                 _rhs
    ) RE_STD_NOEXCEPT
    {
        return month_weekday_last(month(static_cast<unsigned>(_rhs)),
                                  _lhs);
    }


//==============================================================================
// 3.  DATES
//==============================================================================

    /**
     * @brief A date: 2026y/December/24d.
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month_day
    operator/(
        const year_month& _lhs,
        const day&        _rhs
    ) RE_STD_NOEXCEPT
    {
        return year_month_day(_lhs.year(),
                              _lhs.month(),
                              _rhs);
    }

    /**
     * @brief A date: 2026y/December/24.
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month_day
    operator/(
        const year_month& _lhs,
        int               _rhs
    ) RE_STD_NOEXCEPT
    {
        return year_month_day(_lhs.year(),
                              _lhs.month(),
                              day(static_cast<unsigned>(_rhs)));
    }

    /**
     * @brief A date: 2026y/(December/24).
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month_day
    operator/(
        const year&      _lhs,
        const month_day& _rhs
    ) RE_STD_NOEXCEPT
    {
        return year_month_day(_lhs,
                              _rhs.month(),
                              _rhs.day());
    }

    /**
     * @brief A date: 2026/(December/24).
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month_day
    operator/(
        int              _lhs,
        const month_day& _rhs
    ) RE_STD_NOEXCEPT
    {
        return year_month_day(year(_lhs),
                              _rhs.month(),
                              _rhs.day());
    }

    /**
     * @brief A date: December/24/2026y.
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month_day
    operator/(
        const month_day& _lhs,
        const year&      _rhs
    ) RE_STD_NOEXCEPT
    {
        return year_month_day(_rhs,
                              _lhs.month(),
                              _lhs.day());
    }

    /**
     * @brief A date: December/24/2026.
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month_day
    operator/(
        const month_day& _lhs,
        int              _rhs
    ) RE_STD_NOEXCEPT
    {
        return year_month_day(year(_rhs),
                              _lhs.month(),
                              _lhs.day());
    }

    /**
     * @brief The last day of a month: 2024y/February/last.
     *
     * @param[in] _lhs  what is before the stroke.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month_day_last
    operator/(
        const year_month& _lhs,
        last_spec
    ) RE_STD_NOEXCEPT
    {
        return year_month_day_last(_lhs.year(),
                                   month_day_last(_lhs.month()));
    }

    /**
     * @brief The last day of a month: 2024y/(February/last).
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month_day_last
    operator/(
        const year&           _lhs,
        const month_day_last& _rhs
    ) RE_STD_NOEXCEPT
    {
        return year_month_day_last(_lhs,
                                   _rhs);
    }

    /**
     * @brief The last day of a month: 2024/(February/last).
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month_day_last
    operator/(
        int                   _lhs,
        const month_day_last& _rhs
    ) RE_STD_NOEXCEPT
    {
        return year_month_day_last(year(_lhs),
                                   _rhs);
    }

    /**
     * @brief The last day of a month: February/last/2024y.
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month_day_last
    operator/(
        const month_day_last& _lhs,
        const year&           _rhs
    ) RE_STD_NOEXCEPT
    {
        return year_month_day_last(_rhs,
                                   _lhs);
    }

    /**
     * @brief The last day of a month: February/last/2024.
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month_day_last
    operator/(
        const month_day_last& _lhs,
        int                   _rhs
    ) RE_STD_NOEXCEPT
    {
        return year_month_day_last(year(_rhs),
                                   _lhs);
    }


//==============================================================================
// 4.  WEEKDAYS OF A MONTH OF A YEAR
//==============================================================================

    /**
     * @brief The fourth Thursday of a month: 2026y/November/Thursday[4].
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month_weekday
    operator/(
        const year_month&      _lhs,
        const weekday_indexed& _rhs
    ) RE_STD_NOEXCEPT
    {
        return year_month_weekday(_lhs.year(),
                                  _lhs.month(),
                                  _rhs);
    }

    /**
     * @brief The fourth Thursday of a month: 2026y/(November/Thursday[4]).
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month_weekday
    operator/(
        const year&          _lhs,
        const month_weekday& _rhs
    ) RE_STD_NOEXCEPT
    {
        return year_month_weekday(_lhs,
                                  _rhs.month(),
                                  _rhs.weekday_indexed());
    }

    /**
     * @brief The fourth Thursday of a month: 2026/(November/Thursday[4]).
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month_weekday
    operator/(
        int                  _lhs,
        const month_weekday& _rhs
    ) RE_STD_NOEXCEPT
    {
        return year_month_weekday(year(_lhs),
                                  _rhs.month(),
                                  _rhs.weekday_indexed());
    }

    /**
     * @brief The fourth Thursday of a month: November/Thursday[4]/2026y.
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month_weekday
    operator/(
        const month_weekday& _lhs,
        const year&          _rhs
    ) RE_STD_NOEXCEPT
    {
        return year_month_weekday(_rhs,
                                  _lhs.month(),
                                  _lhs.weekday_indexed());
    }

    /**
     * @brief The fourth Thursday of a month: November/Thursday[4]/2026.
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month_weekday
    operator/(
        const month_weekday& _lhs,
        int                  _rhs
    ) RE_STD_NOEXCEPT
    {
        return year_month_weekday(year(_rhs),
                                  _lhs.month(),
                                  _lhs.weekday_indexed());
    }

    /**
     * @brief The last Monday of a month: 2026y/November/Monday[last].
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month_weekday_last
    operator/(
        const year_month&   _lhs,
        const weekday_last& _rhs
    ) RE_STD_NOEXCEPT
    {
        return year_month_weekday_last(_lhs.year(),
                                       _lhs.month(),
                                       _rhs);
    }

    /**
     * @brief The last Monday of a month: 2026y/(November/Monday[last]).
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month_weekday_last
    operator/(
        const year&               _lhs,
        const month_weekday_last& _rhs
    ) RE_STD_NOEXCEPT
    {
        return year_month_weekday_last(_lhs,
                                       _rhs.month(),
                                       _rhs.weekday_last());
    }

    /**
     * @brief The last Monday of a month: 2026/(November/Monday[last]).
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month_weekday_last
    operator/(
        int                       _lhs,
        const month_weekday_last& _rhs
    ) RE_STD_NOEXCEPT
    {
        return year_month_weekday_last(year(_lhs),
                                       _rhs.month(),
                                       _rhs.weekday_last());
    }

    /**
     * @brief The last Monday of a month: November/Monday[last]/2026y.
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month_weekday_last
    operator/(
        const month_weekday_last& _lhs,
        const year&               _rhs
    ) RE_STD_NOEXCEPT
    {
        return year_month_weekday_last(_rhs,
                                       _lhs.month(),
                                       _lhs.weekday_last());
    }

    /**
     * @brief The last Monday of a month: November/Monday[last]/2026.
     *
     * @param[in] _lhs  what is before the stroke.
     * @param[in] _rhs  what is after it.
     * @return The two together.
     */
    RE_STD_CONSTEXPR
    year_month_weekday_last
    operator/(
        const month_weekday_last& _lhs,
        int                       _rhs
    ) RE_STD_NOEXCEPT
    {
        return year_month_weekday_last(year(_rhs),
                                       _lhs.month(),
                                       _lhs.weekday_last());
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_CALENDAR_OPERATORS_HPP
