/*******************************************************************************
* re_std [chrono]                                             year_month_day.hpp
*
* chrono::year_month_day, a date:
*   2026y/December/24. It converts to a sys_days and from one, which is the way
* to go on by days: year_month_day(sys_days(date) + days(100)).
*
*   A DATE NEED NOT BE ONE THAT THERE IS. 2026y/February/30 is held as it was
* written, and ok() says that it is none; as a sys_days it is 2 March.
*
*   C++20, BACK-PORTED to C++11, and to constant expressions there, but for what
* changes one: that is one from C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::year_month_day, part of re_std's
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
* path:      /include/re_std/cpp/chrono/year_month_day.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_YEAR_MONTH_DAY_HPP
#define RE_STD_CHRONO_YEAR_MONTH_DAY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./calendar_order.hpp"       // calendar_ordered
#include "./calendar_steps.hpp"       // calendar_steps
#include "./civil_days.hpp"           // civil_from_days, civil_to_days
#include "./day.hpp"                  // day
#include "./duration_typedefs.hpp"    // days
#include "./local_time.hpp"           // local_days
#include "./month.hpp"                // month
#include "./system_clock.hpp"         // sys_days
#include "./year.hpp"                 // year
#include "./year_month.hpp"           // year_month
#include "./year_month_day_last.hpp"  // year_month_day_last


namespace re_std
{

namespace chrono
{

    // year_month_day
    //   class: a day of a month of a year.
    class year_month_day
        : public internal::calendar_ordered<year_month_day>,
          public internal::calendar_steps<year_month_day>
    {
    public:
        /**
         * @brief Leaves it without a value.
         */
        year_month_day() = default;

        /**
         * @brief Makes it of its three parts.
         *
         * @param[in] _year   the year.
         * @param[in] _month  the month.
         * @param[in] _day    the day.
         */
        RE_STD_CONSTEXPR
        year_month_day(
            const chrono::year&  _year,
            const chrono::month& _month,
            const chrono::day&   _day
        ) RE_STD_NOEXCEPT
            : m_year(_year),
              m_month(_month),
              m_day(_day)
        {}

        /**
         * @brief Makes it of the last day of a month.
         *
         * @param[in] _last  that day.
         */
        RE_STD_CONSTEXPR
        year_month_day(
            const year_month_day_last& _last
        ) RE_STD_NOEXCEPT
            : m_year(_last.year()),
              m_month(_last.month()),
              m_day(_last.day())
        {}

        /**
         * @brief The date of a day.
         *
         * @param[in] _day  the day.
         */
        RE_STD_CONSTEXPR
        year_month_day(
            const sys_days& _day
        ) RE_STD_NOEXCEPT
            : year_month_day(internal::civil_from_days(
                      _day.time_since_epoch().count()))
        {}

        /**
         * @brief The date of a day.
         *
         * @param[in] _day  the day.
         */
        RE_STD_CONSTEXPR explicit
        year_month_day(
            const local_days& _day
        ) RE_STD_NOEXCEPT
            : year_month_day(internal::civil_from_days(
                      _day.time_since_epoch().count()))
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
         * @brief The day.
         *
         * @return It.
         */
        RE_STD_CONSTEXPR
        chrono::day
        day() const RE_STD_NOEXCEPT
        {
            return m_day;
        }

        /**
         * @brief The day that it is.
         *
         * @return The day. A day that the month has not counts on into the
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
         * @return The day. A day that the month has not counts on into the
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
         * @return Whether the calendar has such a day.
         */
        RE_STD_CONSTEXPR
        bool
        ok() const RE_STD_NOEXCEPT
        {
            return ( (m_year.ok())                        &&
                     (m_month.ok())                       &&
                     (static_cast<unsigned>(m_day) >= 1)  &&
                     (static_cast<unsigned>(m_day) <=
                          internal::civil_month_days(
                              static_cast<unsigned>(m_month),
                              m_year.is_leap())) );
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
        year_month_day
        m_at(
            const chrono::year_month& _month
        ) const RE_STD_NOEXCEPT
        {
            return year_month_day(_month.year(),
                                  _month.month(),
                                  m_day);
        }

    private:
        chrono::year  m_year;
        chrono::month m_month;
        chrono::day   m_day;

        /**
         * @brief Makes it of numbers.
         *
         * @param[in] _date  them.
         */
        RE_STD_CONSTEXPR explicit
        year_month_day(
            const internal::civil_date& _date
        ) RE_STD_NOEXCEPT
            : m_year(_date.year),
              m_month(_date.month),
              m_day(_date.day)
        {}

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
                            static_cast<unsigned>(m_month),
                            static_cast<unsigned>(m_day))));
        }

    };

    /**
     * @brief Whether two dates are the same.
     *
     * @param[in] _lhs  the left one.
     * @param[in] _rhs  the right one.
     * @return Whether they are.
     */
    RE_STD_CONSTEXPR
    bool
    operator==(
        const year_month_day& _lhs,
        const year_month_day& _rhs
    ) RE_STD_NOEXCEPT
    {
        return ( (_lhs.year() == _rhs.year())    &&
                 (_lhs.month() == _rhs.month())  &&
                 (_lhs.day() == _rhs.day()) );
    }

    /**
     * @brief Whether one of two dates is before the other.
     *
     * @param[in] _lhs  the left one.
     * @param[in] _rhs  the right one.
     * @return Whether the left one is before the right one.
     */
    RE_STD_CONSTEXPR
    bool
    operator<(
        const year_month_day& _lhs,
        const year_month_day& _rhs
    ) RE_STD_NOEXCEPT
    {
        return ( (_lhs.year() < _rhs.year()) ||
                 ( (_lhs.year() == _rhs.year()) &&
                   ( (_lhs.month() < _rhs.month()) ||
                     ( (_lhs.month() == _rhs.month()) &&
                       (_lhs.day() < _rhs.day()) ) ) ) );
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_YEAR_MONTH_DAY_HPP
