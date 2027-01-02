/*******************************************************************************
* re_std [chrono]                                        year_month_day_last.hpp
*
* chrono::year_month_day_last, the last day of a month of a year:
*   2024y/February/last. Its day() says which that is, and it converts to that
* day and to a year_month_day.
*
*   IT STAYS THE LAST as it goes on: a month on from the last of February is the
* last of March.
*
*   C++20, BACK-PORTED to C++11, and to constant expressions there, but for what
* changes one: that is one from C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::year_month_day_last, part of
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
* path:      /include/re_std/cpp/chrono/year_month_day_last.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_YEAR_MONTH_DAY_LAST_HPP
#define RE_STD_CHRONO_YEAR_MONTH_DAY_LAST_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./calendar_order.hpp"     // calendar_ordered
#include "./calendar_steps.hpp"     // calendar_steps
#include "./civil_days.hpp"         // civil_to_days, civil_month_days
#include "./day.hpp"                // day
#include "./duration_typedefs.hpp"  // days
#include "./local_time.hpp"         // local_days
#include "./month.hpp"              // month
#include "./month_day_last.hpp"     // month_day_last
#include "./system_clock.hpp"       // sys_days
#include "./year.hpp"               // year
#include "./year_month.hpp"         // year_month


namespace re_std
{

namespace chrono
{

    // year_month_day_last
    //   class: the last day of a month of a year.
    class year_month_day_last
        : public internal::calendar_ordered<year_month_day_last>,
          public internal::calendar_steps<year_month_day_last>
    {
    public:
        /**
         * @brief Makes it of its two halves.
         *
         * @param[in] _year  the year.
         * @param[in] _last  the last day of the month.
         */
        RE_STD_CONSTEXPR
        year_month_day_last(
            const chrono::year&           _year,
            const chrono::month_day_last& _last
        ) RE_STD_NOEXCEPT
            : m_year(_year),
              m_last(_last)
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
            return m_last.month();
        }

        /**
         * @brief The last day of the month, of no year.
         *
         * @return It.
         */
        RE_STD_CONSTEXPR
        chrono::month_day_last
        month_day_last() const RE_STD_NOEXCEPT
        {
            return m_last;
        }

        /**
         * @brief Which day that is.
         *
         * @return The day, from 28 to 31.
         */
        RE_STD_CONSTEXPR
        chrono::day
        day() const RE_STD_NOEXCEPT
        {
            return chrono::day(internal::civil_month_days(
                                   static_cast<unsigned>(m_last.month()),
                                   m_year.is_leap()));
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
         * @return Whether both halves are.
         */
        RE_STD_CONSTEXPR
        bool
        ok() const RE_STD_NOEXCEPT
        {
            return ( (m_year.ok()) && (m_last.ok()) );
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
        year_month_day_last
        m_at(
            const chrono::year_month& _month
        ) const RE_STD_NOEXCEPT
        {
            return year_month_day_last(
                _month.year(),
                chrono::month_day_last(_month.month()));
        }

    private:
        chrono::year           m_year;
        chrono::month_day_last m_last;

        /**
         * @brief The days from 1970-01-01 to it.
         *
         * @return The days.
         */
        RE_STD_CONSTEXPR
        days
        m_days() const RE_STD_NOEXCEPT
        {
            return days(static_cast<days::rep>(internal::civil_to_days(
                            static_cast<int>(m_year),
                            static_cast<unsigned>(m_last.month()),
                            static_cast<unsigned>(day()))));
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
        const year_month_day_last& _lhs,
        const year_month_day_last& _rhs
    ) RE_STD_NOEXCEPT
    {
        return ( (_lhs.year() == _rhs.year()) &&
                 (_lhs.month() == _rhs.month()) );
    }

    /**
     * @brief Whether one of two of them is before the other.
     *
     * @param[in] _lhs  the left one.
     * @param[in] _rhs  the right one.
     * @return Whether the left one is before the right one.
     */
    RE_STD_CONSTEXPR
    bool
    operator<(
        const year_month_day_last& _lhs,
        const year_month_day_last& _rhs
    ) RE_STD_NOEXCEPT
    {
        return ( (_lhs.year() < _rhs.year()) ||
                 ( (_lhs.year() == _rhs.year()) &&
                   (_lhs.month() < _rhs.month()) ) );
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_YEAR_MONTH_DAY_LAST_HPP
