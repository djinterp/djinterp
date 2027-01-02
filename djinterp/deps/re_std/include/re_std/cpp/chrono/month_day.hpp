/*******************************************************************************
* re_std [chrono]                                                  month_day.hpp
*
* chrono::month_day, a day of a month, of no year:
*   December/25. It is ok() when some year has it, so that February/29 is.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::month_day, part of re_std's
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
* path:      /include/re_std/cpp/chrono/month_day.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_MONTH_DAY_HPP
#define RE_STD_CHRONO_MONTH_DAY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./calendar_order.hpp"  // calendar_ordered
#include "./civil_days.hpp"      // civil_month_days
#include "./day.hpp"             // day
#include "./month.hpp"           // month


namespace re_std
{

namespace chrono
{

    // month_day
    //   class: a day of a month, of no year.
    class month_day
        : public internal::calendar_ordered<month_day>
    {
    public:
        /**
         * @brief Leaves it without a value.
         */
        month_day() = default;

        /**
         * @brief Makes it of its two halves.
         *
         * @param[in] _month  the month.
         * @param[in] _day    the day.
         */
        RE_STD_CONSTEXPR
        month_day(
            const chrono::month& _month,
            const chrono::day&   _day
        ) RE_STD_NOEXCEPT
            : m_month(_month),
              m_day(_day)
        {}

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
         * @brief Whether the value is one that there is.
         *
         * @return Whether there is such a month, and a year in which it has
         *         such a day.
         */
        RE_STD_CONSTEXPR
        bool
        ok() const RE_STD_NOEXCEPT
        {
            return ( (m_month.ok())                       &&
                     (static_cast<unsigned>(m_day) >= 1)  &&
                     (static_cast<unsigned>(m_day) <=
                          internal::civil_month_days(
                              static_cast<unsigned>(m_month),
                              true)) );
        }

    private:
        chrono::month m_month;
        chrono::day   m_day;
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
        const month_day& _lhs,
        const month_day& _rhs
    ) RE_STD_NOEXCEPT
    {
        return ( (_lhs.month() == _rhs.month()) &&
                 (_lhs.day() == _rhs.day()) );
    }

    /**
     * @brief Whether one of two of them is before the other in a year.
     *
     * @param[in] _lhs  the left one.
     * @param[in] _rhs  the right one.
     * @return Whether the left one is before the right one.
     */
    RE_STD_CONSTEXPR
    bool
    operator<(
        const month_day& _lhs,
        const month_day& _rhs
    ) RE_STD_NOEXCEPT
    {
        return ( (_lhs.month() < _rhs.month()) ||
                 ( (_lhs.month() == _rhs.month()) &&
                   (_lhs.day() < _rhs.day()) ) );
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_MONTH_DAY_HPP
