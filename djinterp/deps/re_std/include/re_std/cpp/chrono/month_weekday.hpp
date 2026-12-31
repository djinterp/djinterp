/*******************************************************************************
* re_std [chrono]                                              month_weekday.hpp
*
* chrono::month_weekday, the first, second ... of a weekday in a month:
*   May/Sunday[2], the second Sunday of May.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::month_weekday, part of re_std's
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
* path:      /include/re_std/cpp/chrono/month_weekday.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_MONTH_WEEKDAY_HPP
#define RE_STD_CHRONO_MONTH_WEEKDAY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./calendar_order.hpp"  // calendar_equal
#include "./month.hpp"           // month
#include "./weekday.hpp"         // weekday_indexed


namespace re_std
{

namespace chrono
{

    // month_weekday
    //   class: the first, second ... of a weekday in a month, of no year.
    class month_weekday
        : public internal::calendar_equal<month_weekday>
    {
    public:
        /**
         * @brief Makes it of its two halves.
         *
         * @param[in] _month    the month.
         * @param[in] _weekday  the weekday, and which of them.
         */
        RE_STD_CONSTEXPR
        month_weekday(
            const chrono::month&           _month,
            const chrono::weekday_indexed& _weekday
        ) RE_STD_NOEXCEPT
            : m_month(_month),
              m_weekday(_weekday)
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
         * @brief Whether the value is one that there is.
         *
         * @return Whether both halves are.
         */
        RE_STD_CONSTEXPR
        bool
        ok() const RE_STD_NOEXCEPT
        {
            return ( (m_month.ok()) && (m_weekday.ok()) );
        }

    private:
        chrono::month           m_month;
        chrono::weekday_indexed m_weekday;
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
        const month_weekday& _lhs,
        const month_weekday& _rhs
    ) RE_STD_NOEXCEPT
    {
        return ( (_lhs.month() == _rhs.month()) &&
                 (_lhs.weekday_indexed() == _rhs.weekday_indexed()) );
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_MONTH_WEEKDAY_HPP
