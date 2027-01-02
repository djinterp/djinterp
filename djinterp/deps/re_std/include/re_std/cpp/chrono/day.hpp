/*******************************************************************************
* re_std [chrono]                                                        day.hpp
*
* chrono::day, a day of a month:
*   A number from 1 to 31, whose type says what it is. It holds any number from
* 0 to 255; ok() says whether the number is one that a day may have.
*
*   IT GOES ON BY DAYS AND STAYS A NUMBER: day(31) + days(1) is day(32), which
* is no day. What goes from month to month is a sys_days.
*
*   C++20, BACK-PORTED to C++11, and to constant expressions there, but for what
* changes a day: that is one from C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::day, part of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/day.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_DAY_HPP
#define RE_STD_CHRONO_DAY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./calendar_order.hpp"     // calendar_ordered
#include "./duration.hpp"           // duration
#include "./duration_typedefs.hpp"  // days


namespace re_std
{

namespace chrono
{

    class day;

    // the operators that the members use
    RE_STD_CONSTEXPR day operator+(const day&, const days&)
        RE_STD_NOEXCEPT;
    RE_STD_CONSTEXPR day operator-(const day&, const days&)
        RE_STD_NOEXCEPT;

    // day
    //   class: a day of a month.
    class day
        : public internal::calendar_ordered<day>
    {
    public:
        /**
         * @brief Leaves the day without a value; day() makes it 0.
         */
        day() = default;

        /**
         * @brief Makes a day of its number.
         *
         * @param[in] _number  the number, to 255.
         */
        RE_STD_CONSTEXPR explicit
        day(
            unsigned _number
        ) RE_STD_NOEXCEPT
            : m_number(static_cast<unsigned char>(_number))
        {}

        /**
         * @brief Goes to the next.
         *
         * @return This day.
         */
        RE_STD_CONSTEXPR_CPP14
        day&
        operator++() RE_STD_NOEXCEPT
        {
            *this += days(1);

            return *this;
        }

        /**
         * @brief Goes to the next.
         *
         * @return The day it was.
         */
        RE_STD_CONSTEXPR_CPP14
        day
        operator++(
            int
        ) RE_STD_NOEXCEPT
        {
            const day was = *this;

            ++*this;

            return was;
        }

        /**
         * @brief Goes to the one before.
         *
         * @return This day.
         */
        RE_STD_CONSTEXPR_CPP14
        day&
        operator--() RE_STD_NOEXCEPT
        {
            *this -= days(1);

            return *this;
        }

        /**
         * @brief Goes to the one before.
         *
         * @return The day it was.
         */
        RE_STD_CONSTEXPR_CPP14
        day
        operator--(
            int
        ) RE_STD_NOEXCEPT
        {
            const day was = *this;

            --*this;

            return was;
        }

        /**
         * @brief Goes on.
         *
         * @param[in] _step  how far.
         * @return This day.
         */
        RE_STD_CONSTEXPR_CPP14
        day&
        operator+=(
            const days& _step
        ) RE_STD_NOEXCEPT
        {
            *this = *this + _step;

            return *this;
        }

        /**
         * @brief Goes back.
         *
         * @param[in] _step  how far.
         * @return This day.
         */
        RE_STD_CONSTEXPR_CPP14
        day&
        operator-=(
            const days& _step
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
         * @return Whether it is from 1 to 31.
         */
        RE_STD_CONSTEXPR
        bool
        ok() const RE_STD_NOEXCEPT
        {
            return ( (m_number >= 1) && (m_number <= 31) );
        }

    private:
        unsigned char m_number;
    };

    /**
     * @brief Whether two days are the same.
     *
     * @param[in] _lhs  the left one.
     * @param[in] _rhs  the right one.
     * @return Whether they are.
     */
    RE_STD_CONSTEXPR
    bool
    operator==(
        const day& _lhs,
        const day& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (static_cast<unsigned>(_lhs) == static_cast<unsigned>(_rhs));
    }

    /**
     * @brief Whether one of two days is before the other.
     *
     * @param[in] _lhs  the left one.
     * @param[in] _rhs  the right one.
     * @return Whether the left one is before the right one.
     */
    RE_STD_CONSTEXPR
    bool
    operator<(
        const day& _lhs,
        const day& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (static_cast<unsigned>(_lhs) < static_cast<unsigned>(_rhs));
    }

    /**
     * @brief The day that is so far on.
     *
     * @param[in] _day   the day.
     * @param[in] _step  how far.
     * @return It.
     */
    RE_STD_CONSTEXPR
    day
    operator+(
        const day&  _day,
        const days& _step
    ) RE_STD_NOEXCEPT
    {
        return day(static_cast<unsigned>(
            static_cast<int>(static_cast<unsigned>(_day)) + _step.count()));
    }

    /**
     * @brief The day that is so far on.
     *
     * @param[in] _step  how far.
     * @param[in] _day   the day.
     * @return It.
     */
    RE_STD_CONSTEXPR
    day
    operator+(
        const days& _step,
        const day&  _day
    ) RE_STD_NOEXCEPT
    {
        return (_day + _step);
    }

    /**
     * @brief The day that is so far back.
     *
     * @param[in] _day   the day.
     * @param[in] _step  how far.
     * @return It.
     */
    RE_STD_CONSTEXPR
    day
    operator-(
        const day&  _day,
        const days& _step
    ) RE_STD_NOEXCEPT
    {
        return (_day + -_step);
    }

    /**
     * @brief How far one day is from another.
     *
     * @param[in] _lhs  the one to go to.
     * @param[in] _rhs  the one to go from.
     * @return How far.
     */
    RE_STD_CONSTEXPR
    days
    operator-(
        const day& _lhs,
        const day& _rhs
    ) RE_STD_NOEXCEPT
    {
        return days(static_cast<int>(static_cast<unsigned>(_lhs)) -
                    static_cast<int>(static_cast<unsigned>(_rhs)));
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_DAY_HPP
