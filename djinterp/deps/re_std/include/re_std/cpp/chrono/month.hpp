/*******************************************************************************
* re_std [chrono]                                                      month.hpp
*
* chrono::month, a month of a year, and the names of the twelve:
*   A number from 1 to 12, whose type says what it is. It holds any number from
* 0 to 255; ok() says whether the number is one that a month has.
*
*   IT GOES ROUND: December + months(1) is January, and January - December is
* one month, since a month knows no year. A month that is not ok() gives one
* that is.
*
*   C++20, BACK-PORTED to C++11, and to constant expressions there, but for what
* changes a month: that is one from C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::month, and January to December, part
* of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/month.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MONTH
    -----
2.  THE NAMES
    ---------
*/

#ifndef RE_STD_CHRONO_MONTH_HPP
#define RE_STD_CHRONO_MONTH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./calendar_order.hpp"     // calendar_ordered
#include "./civil_days.hpp"         // civil_remainder
#include "./duration.hpp"           // duration
#include "./duration_typedefs.hpp"  // months


namespace re_std
{

namespace chrono
{


//==============================================================================
// 1.  MONTH
//==============================================================================

    class month;

    // the operators that the members use
    RE_STD_CONSTEXPR month operator+(const month&, const months&)
        RE_STD_NOEXCEPT;
    RE_STD_CONSTEXPR month operator-(const month&, const months&)
        RE_STD_NOEXCEPT;

    // month
    //   class: a month of a year.
    class month
        : public internal::calendar_ordered<month>
    {
    public:
        /**
         * @brief Leaves the month without a value; month() makes it 0.
         */
        month() = default;

        /**
         * @brief Makes a month of its number.
         *
         * @param[in] _number  the number, to 255.
         */
        RE_STD_CONSTEXPR explicit
        month(
            unsigned _number
        ) RE_STD_NOEXCEPT
            : m_number(static_cast<unsigned char>(_number))
        {}

        /**
         * @brief Goes to the next.
         *
         * @return This month.
         */
        RE_STD_CONSTEXPR_CPP14
        month&
        operator++() RE_STD_NOEXCEPT
        {
            *this += months(1);

            return *this;
        }

        /**
         * @brief Goes to the next.
         *
         * @return The month it was.
         */
        RE_STD_CONSTEXPR_CPP14
        month
        operator++(
            int
        ) RE_STD_NOEXCEPT
        {
            const month was = *this;

            ++*this;

            return was;
        }

        /**
         * @brief Goes to the one before.
         *
         * @return This month.
         */
        RE_STD_CONSTEXPR_CPP14
        month&
        operator--() RE_STD_NOEXCEPT
        {
            *this -= months(1);

            return *this;
        }

        /**
         * @brief Goes to the one before.
         *
         * @return The month it was.
         */
        RE_STD_CONSTEXPR_CPP14
        month
        operator--(
            int
        ) RE_STD_NOEXCEPT
        {
            const month was = *this;

            --*this;

            return was;
        }

        /**
         * @brief Goes on.
         *
         * @param[in] _step  how far.
         * @return This month.
         */
        RE_STD_CONSTEXPR_CPP14
        month&
        operator+=(
            const months& _step
        ) RE_STD_NOEXCEPT
        {
            *this = *this + _step;

            return *this;
        }

        /**
         * @brief Goes back.
         *
         * @param[in] _step  how far.
         * @return This month.
         */
        RE_STD_CONSTEXPR_CPP14
        month&
        operator-=(
            const months& _step
        ) RE_STD_NOEXCEPT
        {
            *this = *this - _step;

            return *this;
        }

        /**
         * @brief The number.
         *
         * @return The number, as it was given.
         */
        RE_STD_CONSTEXPR explicit
        operator unsigned() const RE_STD_NOEXCEPT
        {
            return static_cast<unsigned>(m_number);
        }

        /**
         * @brief Whether the value is one that there is.
         *
         * @return Whether it is from 1 to 12.
         */
        RE_STD_CONSTEXPR
        bool
        ok() const RE_STD_NOEXCEPT
        {
            return ( (m_number >= 1) && (m_number <= 12) );
        }

    private:
        unsigned char m_number;
    };

    /**
     * @brief Whether two months are the same.
     *
     * @param[in] _lhs  the left one.
     * @param[in] _rhs  the right one.
     * @return Whether they are.
     */
    RE_STD_CONSTEXPR
    bool
    operator==(
        const month& _lhs,
        const month& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (static_cast<unsigned>(_lhs) == static_cast<unsigned>(_rhs));
    }

    /**
     * @brief Whether one of two months is before the other in a year.
     *
     * @param[in] _lhs  the left one.
     * @param[in] _rhs  the right one.
     * @return Whether the left one is before the right one.
     */
    RE_STD_CONSTEXPR
    bool
    operator<(
        const month& _lhs,
        const month& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (static_cast<unsigned>(_lhs) < static_cast<unsigned>(_rhs));
    }

    /**
     * @brief The month that is so far on.
     *
     * @param[in] _month  the month.
     * @param[in] _step   how far.
     * @return It.
     */
    RE_STD_CONSTEXPR
    month
    operator+(
        const month&  _month,
        const months& _step
    ) RE_STD_NOEXCEPT
    {
        return month(static_cast<unsigned>(internal::civil_remainder(
                         static_cast<long long>(static_cast<unsigned>(_month)) +
                             _step.count() - 1,
                         12) + 1));
    }

    /**
     * @brief The month that is so far on.
     *
     * @param[in] _step   how far.
     * @param[in] _month  the month.
     * @return It.
     */
    RE_STD_CONSTEXPR
    month
    operator+(
        const months& _step,
        const month&  _month
    ) RE_STD_NOEXCEPT
    {
        return (_month + _step);
    }

    /**
     * @brief The month that is so far back.
     *
     * @param[in] _month  the month.
     * @param[in] _step   how far.
     * @return It.
     */
    RE_STD_CONSTEXPR
    month
    operator-(
        const month&  _month,
        const months& _step
    ) RE_STD_NOEXCEPT
    {
        return month(static_cast<unsigned>(internal::civil_remainder(
                         static_cast<long long>(static_cast<unsigned>(_month)) -
                             _step.count() - 1,
                         12) + 1));
    }

    /**
     * @brief How far one month is from another.
     *
     * @param[in] _lhs  the one to go to.
     * @param[in] _rhs  the one to go from.
     * @return How far, from 0 to 11: the way on from the one to the other, past
     *         December if it must be.
     */
    RE_STD_CONSTEXPR
    months
    operator-(
        const month& _lhs,
        const month& _rhs
    ) RE_STD_NOEXCEPT
    {
        return months(static_cast<months::rep>(internal::civil_remainder(
                          static_cast<int>(static_cast<unsigned>(_lhs)) -
                              static_cast<int>(static_cast<unsigned>(_rhs)),
                          12)));
    }


//==============================================================================
// 2.  THE NAMES
//==============================================================================

    // January ... December
    //   constant: the twelve months.
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR month January   = month(1);
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR month February  = month(2);
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR month March     = month(3);
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR month April     = month(4);
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR month May       = month(5);
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR month June      = month(6);
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR month July      = month(7);
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR month August    = month(8);
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR month September = month(9);
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR month October   = month(10);
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR month November  = month(11);
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR month December  = month(12);

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_MONTH_HPP
