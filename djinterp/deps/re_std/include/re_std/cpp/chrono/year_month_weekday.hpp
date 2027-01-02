/*******************************************************************************
* re_std [chrono]                                         year_month_weekday.hpp
*
* chrono::year_month_weekday, the first, second ... of a weekday in a month:
*   2026y/November/Thursday[4]. It converts to a sys_days and from one.
*
*   C++20, BACK-PORTED to C++11, and to constant expressions there, but for what
* changes one: that is one from C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::year_month_weekday, part of re_std's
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
* path:      /include/re_std/cpp/chrono/year_month_weekday.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_YEAR_MONTH_WEEKDAY_HPP
#define RE_STD_CHRONO_YEAR_MONTH_WEEKDAY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./calendar_order.hpp"     // calendar_equal
#include "./calendar_steps.hpp"     // calendar_steps
#include "./civil_days.hpp"         // civil_from_days, civil_to_days
#include "./duration_typedefs.hpp"  // days
#include "./local_time.hpp"         // local_days
#include "./month.hpp"              // month
#include "./system_clock.hpp"       // sys_days
#include "./weekday.hpp"            // weekday_indexed
#include "./year.hpp"               // year
#include "./year_month.hpp"         // year_month


namespace re_std
{

namespace chrono
{

    // year_month_weekday
    //   class: the first, second ... of a weekday in a month of a year.
    class year_month_weekday
        : public internal::calendar_equal<year_month_weekday>,
          public internal::calendar_steps<year_month_weekday>
    {
    public:
        /**
         * @brief Leaves it without a value.
         */
        year_month_weekday() = default;

        /**
         * @brief Makes it of its three parts.
         *
         * @param[in] _year     the year.
         * @param[in] _month    the month.
         * @param[in] _weekday  the weekday, and which of them.
         */
        RE_STD_CONSTEXPR
        year_month_weekday(
            const chrono::year&            _year,
            const chrono::month&           _month,
            const chrono::weekday_indexed& _weekday
        ) RE_STD_NOEXCEPT
            : m_year(_year),
              m_month(_month),
              m_weekday(_weekday)
        {}

        /**
         * @brief Which weekday of its month a day is.
         *
         * @param[in] _day  the day.
         */
        RE_STD_CONSTEXPR
        year_month_weekday(
            const sys_days& _day
        ) RE_STD_NOEXCEPT
            : year_month_weekday(
                  internal::civil_from_days(_day.time_since_epoch().count()),
                  chrono::weekday(_day))
        {}

        /**
         * @brief Which weekday of its month a day is.
         *
         * @param[in] _day  the day.
         */
        RE_STD_CONSTEXPR explicit
        year_month_weekday(
            const local_days& _day
        ) RE_STD_NOEXCEPT
            : year_month_weekday(
                  internal::civil_from_days(_day.time_since_epoch().count()),
                  chrono::weekday(_day))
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
         * @brief Which of them it is.
         *
         * @return It.
         */
        RE_STD_CONSTEXPR
        unsigned
        index() const RE_STD_NOEXCEPT
        {
            return m_weekday.index();
        }

        /**
         * @brief The weekday, and which of them.
         *
         * @return It.
         */
        RE_STD_CONSTEXPR
        chrono::weekday_indexed
        weekday_indexed() const RE_STD_NOEXCEPT
        {
            return m_weekday;
        }

        /**
         * @brief The day that it is.
         *
         * @return The day. A fifth that the month has not counts on into the
         *         next.
         */
        RE_STD_CONSTEXPR
        operator sys_days() const RE_STD_NOEXCEPT
        {
            return sys_days(m_days());
        }

        /**
         * @brief The day that it is, on a clock on a wall.
         *
         * @return The day. A fifth that the month has not counts on into the
         *         next.
         */
        RE_STD_CONSTEXPR explicit
        operator local_days() const RE_STD_NOEXCEPT
        {
            return local_days(m_days());
        }

        /**
         * @brief Whether the value is one that there is.
         *
         * @return Whether the calendar has such a day: not every month has five
         *         of a weekday.
         */
        RE_STD_CONSTEXPR
        bool
        ok() const RE_STD_NOEXCEPT
        {
            return ( (m_year.ok())     &&
                     (m_month.ok())    &&
                     (m_weekday.ok())  &&
                     ( (m_weekday.index() <= 4) ||
                       (year_month_weekday(sys_days(m_days())).month() ==
                            m_month) ) );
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
        year_month_weekday
        m_at(
            const chrono::year_month& _month
        ) const RE_STD_NOEXCEPT
        {
            return year_month_weekday(_month.year(),
                                      _month.month(),
                                      m_weekday);
        }

    private:
        chrono::year            m_year;
        chrono::month           m_month;
        chrono::weekday_indexed m_weekday;

        /**
         * @brief Makes it of a date and its weekday.
         *
         * @param[in] _date     the date.
         * @param[in] _weekday  its weekday.
         */
        RE_STD_CONSTEXPR
        year_month_weekday(
            const internal::civil_date& _date,
            const chrono::weekday&      _weekday
        ) RE_STD_NOEXCEPT
            : m_year(_date.year),
              m_month(_date.month),
              m_weekday(_weekday,
                          ((_date.day - 1) / 7) + 1)
        {}

        /**
         * @brief The days to it, from those to the first of its month.
         *
         * @param[in] _first  those to the first of the month.
         * @return The days.
         */
        RE_STD_CONSTEXPR
        days
        m_from(
            long long _first
        ) const RE_STD_NOEXCEPT
        {
            return days(static_cast<days::rep>(
                _first                                                    +
                (m_weekday.weekday() -
                 chrono::weekday(internal::civil_weekday(_first))).count() +
                ((static_cast<long long>(m_weekday.index()) - 1) * 7)));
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
                1));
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
        const year_month_weekday& _lhs,
        const year_month_weekday& _rhs
    ) RE_STD_NOEXCEPT
    {
        return ( (_lhs.year() == _rhs.year())    &&
                 (_lhs.month() == _rhs.month())  &&
                 (_lhs.weekday_indexed() == _rhs.weekday_indexed()) );
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_YEAR_MONTH_WEEKDAY_HPP
