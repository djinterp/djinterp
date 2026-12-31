/*******************************************************************************
* re_std [chrono]                                             month_day_last.hpp
*
* chrono::month_day_last, the last day of a month, of no year:
*   February/last. Which day that is, the year says.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::month_day_last, part of re_std's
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
* path:      /include/re_std/cpp/chrono/month_day_last.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_MONTH_DAY_LAST_HPP
#define RE_STD_CHRONO_MONTH_DAY_LAST_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./calendar_order.hpp"  // calendar_ordered
#include "./month.hpp"           // month


namespace re_std
{

namespace chrono
{

    // month_day_last
    //   class: the last day of a month, of no year.
    class month_day_last
        : public internal::calendar_ordered<month_day_last>
    {
    public:
        /**
         * @brief Makes it of its month.
         *
         * @param[in] _month  the month.
         */
        RE_STD_CONSTEXPR explicit
        month_day_last(
            const chrono::month& _month
        ) RE_STD_NOEXCEPT
            : m_month(_month)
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
         * @brief Whether the value is one that there is.
         *
         * @return Whether there is such a month.
         */
        RE_STD_CONSTEXPR
        bool
        ok() const RE_STD_NOEXCEPT
        {
            return m_month.ok();
        }

    private:
        chrono::month m_month;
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
        const month_day_last& _lhs,
        const month_day_last& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (_lhs.month() == _rhs.month());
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
        const month_day_last& _lhs,
        const month_day_last& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (_lhs.month() < _rhs.month());
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_MONTH_DAY_LAST_HPP
