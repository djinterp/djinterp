/*******************************************************************************
* re_std [chrono]                                    year_month_weekday_last.hpp
*
* chrono::year_month_weekday_last, the last of a weekday in a month of a year:
*   2026y/May/Monday[last]. It converts to a sys_days.
*
*   C++20, BACK-PORTED to C++11, and to constant expressions there, but for what
* changes one: that is one from C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::year_month_weekday_last, part of
* re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/year_month_weekday_last.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_YEAR_MONTH_WEEKDAY_LAST_HPP
#define RE_STD_CHRONO_YEAR_MONTH_WEEKDAY_LAST_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./calendar_order.hpp"     // calendar_equal
#include "./calendar_steps.hpp"     // calendar_steps
#include "./civil_days.hpp"         // civil_to_days, civil_month_days
#include "./duration_typedefs.hpp"  // days
#include "./local_time.hpp"         // local_days
#include "./month.hpp"              // month
#include "./system_clock.hpp"       // sys_days
#include "./weekday.hpp"            // weekday_last
#include "./year.hpp"               // year
#include "./year_month.hpp"         // year_month


namespace re_std
{

namespace chrono
{

    // year_month_weekday_last
    //   class: the last of a weekday in a month of a year.
    class year_month_weekday_last
        : public internal::calendar_equal<year_month_weekday_last>,
          public internal::calendar_steps<year_month_weekday_last>
    {
    public:
        /**
         * @brief Makes it of its three parts.
         *
         * @param[in] _year     the year.
         * @param[in] _month    the month.
         * @param[in] _weekday  the weekday.
         */
        RE_STD_CONSTEXPR
        year_month_weekday_last(
            const chrono::year&         _year,
            const chrono::month&        _month,
            const chrono::weekday_last& _weekday
        ) RE_STD_NOEXCEPT
            : m_year(_year),
              m_month(_month),
              m_weekday(_weekday)
        {}

        /**
         * @brief The year.
         *
         * @return It.
         */
        RE_STD_CONSTEXPR
        chrono::year
        year() const RE_STD_NOEXCEPT
        {
            return m_year;
        }

        /**
         * @brief The month.
         *
         * @return It.
         */
        RE_STD_CONSTEXPR
        chrono::month
        month() const RE_STD_NOEXCEPT
        {
            return m_month;
        }

        /**
         * @brief The weekday.
         *
         * @return It.
         */
        RE_STD_CONSTEXPR
        chrono::weekday
        weekday() const RE_STD_NOEXCEPT
        {
            return m_weekday.weekday();
        }

        /**
         * @brief The last of that weekday.
         *
         * @return It.
         */
        RE_STD_CONSTEXPR
        chrono::weekday_last
        weekday_last() const RE_STD_NOEXCEPT
        {
            return m_weekday;
        }

        /**
         * @brief The day that it is.
         *
         * @return The day.
         */
        RE_STD_CONSTEXPR
        operator sys_days() const RE_STD_NOEXCEPT
        {
            return sys_days(m_days());
        }

        /**
         * @brief The day that it is, on a clock on a wall.
         *
         * @return The day.
         */
        RE_STD_CONSTEXPR explicit
        operator local_days() const RE_STD_NOEXCEPT
        {
            return local_days(m_days());
        }

        /**
         * @brief Whether the value is one that there is.
         *
         * @return Whether its parts are.
         */
        RE_STD_CONSTEXPR
        bool
        ok() const RE_STD_NOEXCEPT
        {
            return ( (m_year.ok())   &&
                     (m_month.ok())  &&
                     (m_weekday.ok()) );
        }

        /**
         * @brief The same in another month.
         *
         * @note    For calendar_steps, not for a program.
         *
         * @param[in] _month  the month.
         * @return It.
         */
        RE_STD_CONSTEXPR
        year_month_weekday_last
        m_at(
            const chrono::year_month& _month
        ) const RE_STD_NOEXCEPT
        {
            return year_month_weekday_last(_month.year(),
                                           _month.month(),
                                           m_weekday);
        }

    private:
        chrono::year         m_year;
        chrono::month        m_month;
        chrono::weekday_last m_weekday;

        /**
         * @brief The days to it, from those to the last of its month.
         *
         * @param[in] _last  those to the last of the month.
         * @return The days.
         */
        RE_STD_CONSTEXPR
        days
        m_from(
            long long _last
        ) const RE_STD_NOEXCEPT
        {
            return days(static_cast<days::rep>(
                _last -
                (chrono::weekday(internal::civil_weekday(_last)) -
                 m_weekday.weekday()).count()));
        }

        /**
         * @brief The days from 1970-01-01 to it.
         *
         * @return The days.
         */
        RE_STD_CONSTEXPR
        days
        m_days() const RE_STD_NOEXCEPT
        {
            return m_from(internal::civil_to_days(
                static_cast<int>(m_year),
                static_cast<unsigned>(m_month),
                internal::civil_month_days(static_cast<unsigned>(m_month),
                                           m_year.is_leap())));
        }

    };

    /**
     * @brief Whether two of them are the same.
     *
     * @param[in] _lhs  the left one.
     * @param[in] _rhs  the right one.
     * @return Whether they are.
     */
    RE_STD_CONSTEXPR
    bool
    operator==(
        const year_month_weekday_last& _lhs,
        const year_month_weekday_last& _rhs
    ) RE_STD_NOEXCEPT
    {
        return ( (_lhs.year() == _rhs.year())    &&
                 (_lhs.month() == _rhs.month())  &&
                 (_lhs.weekday_last() == _rhs.weekday_last()) );
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_YEAR_MONTH_WEEKDAY_LAST_HPP
