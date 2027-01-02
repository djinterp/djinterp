/*******************************************************************************
* re_std [chrono]                                                leap_second.hpp
*
* chrono::leap_second, a second that was put in:
*   When it was, and 1; a second that is left out would be -1. A tzdb has them
* all, the same ones that utc_clock counts: those of leap_second_table.hpp.
*
*   C++20, BACK-PORTED to C++11.
*
* HOW TO USE
* ----------
*   Include ./time_zones.hpp for all of time zones, or this header for
* re_std::chrono::leap_second, part of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/leap_second.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_LEAP_SECOND_HPP
#define RE_STD_CHRONO_LEAP_SECOND_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./calendar_order.hpp"                // calendar_ordered
#include "./duration_typedefs.hpp"             // seconds
#include "./leap_second_table.hpp"             // leap_second_entry
#include "./system_clock.hpp"                  // sys_seconds
#include "./time_point.hpp"                    // time_point
#include "./time_point_compare.hpp"            // whether one is before
#include "./time_point_compare_three_way.hpp"  // the order of two


namespace re_std
{

namespace chrono
{

    // leap_second
    //   class: a second that was put in, or left out.
    class leap_second
        : public internal::calendar_ordered<leap_second>
    {
    public:
        /**
         * @brief Makes one. A tzdb does it, and not a program.
         *
         * @param[in] _entry  what the table has of it.
         */
        RE_STD_CONSTEXPR explicit
        leap_second(
            const internal::leap_second_entry& _entry
        ) RE_STD_NOEXCEPT
            : m_date(seconds(_entry.date)),
              m_value(_entry.value)
        {}

        /**
         * @brief When it was: the start of the day after it.
         *
         * @return It.
         */
        RE_STD_CONSTEXPR
        sys_seconds
        date() const RE_STD_NOEXCEPT
        {
            return m_date;
        }

        /**
         * @brief 1 for a second that was put in, and -1 for one that was left
         *        out.
         *
         * @return It.
         */
        RE_STD_CONSTEXPR
        seconds
        value() const RE_STD_NOEXCEPT
        {
            return m_value;
        }

    private:
        sys_seconds m_date;
        seconds     m_value;
    };

    /**
     * @brief Whether two leap seconds are the same.
     *
     * @param[in] _lhs  the left one.
     * @param[in] _rhs  the right one.
     * @return Whether they are.
     */
    RE_STD_CONSTEXPR
    bool
    operator==(
        const leap_second& _lhs,
        const leap_second& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (_lhs.date() == _rhs.date());
    }

    /**
     * @brief Whether one of two leap seconds is before the other.
     *
     * @param[in] _lhs  the left one.
     * @param[in] _rhs  the right one.
     * @return Whether the left one is before the right one.
     */
    RE_STD_CONSTEXPR
    bool
    operator<(
        const leap_second& _lhs,
        const leap_second& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (_lhs.date() < _rhs.date());
    }

    /**
     * @brief Whether a leap second is at a time.
     *
     * @param[in] _leap  the leap second.
     * @param[in] _time  the time.
     * @return Whether it is.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR
    bool
    operator==(
        const leap_second&                        _leap,
        const time_point<system_clock, Duration>& _time
    )
    {
        return (_leap.date() == _time);
    }

    /**
     * @brief Whether a time is at a leap second.
     *
     * @param[in] _time  the time.
     * @param[in] _leap  the leap second.
     * @return Whether it is.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR
    bool
    operator==(
        const time_point<system_clock, Duration>& _time,
        const leap_second&                        _leap
    )
    {
        return (_time == _leap.date());
    }

    /**
     * @brief Whether a leap second is not at a time.
     *
     * @param[in] _leap  the leap second.
     * @param[in] _time  the time.
     * @return Whether it is.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR
    bool
    operator!=(
        const leap_second&                        _leap,
        const time_point<system_clock, Duration>& _time
    )
    {
        return (_leap.date() != _time);
    }

    /**
     * @brief Whether a time is not at a leap second.
     *
     * @param[in] _time  the time.
     * @param[in] _leap  the leap second.
     * @return Whether it is.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR
    bool
    operator!=(
        const time_point<system_clock, Duration>& _time,
        const leap_second&                        _leap
    )
    {
        return (_time != _leap.date());
    }

    /**
     * @brief Whether a leap second is before a time.
     *
     * @param[in] _leap  the leap second.
     * @param[in] _time  the time.
     * @return Whether it is.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR
    bool
    operator<(
        const leap_second&                        _leap,
        const time_point<system_clock, Duration>& _time
    )
    {
        return (_leap.date() < _time);
    }

    /**
     * @brief Whether a time is before a leap second.
     *
     * @param[in] _time  the time.
     * @param[in] _leap  the leap second.
     * @return Whether it is.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR
    bool
    operator<(
        const time_point<system_clock, Duration>& _time,
        const leap_second&                        _leap
    )
    {
        return (_time < _leap.date());
    }

    /**
     * @brief Whether a leap second is after a time.
     *
     * @param[in] _leap  the leap second.
     * @param[in] _time  the time.
     * @return Whether it is.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR
    bool
    operator>(
        const leap_second&                        _leap,
        const time_point<system_clock, Duration>& _time
    )
    {
        return (_leap.date() > _time);
    }

    /**
     * @brief Whether a time is after a leap second.
     *
     * @param[in] _time  the time.
     * @param[in] _leap  the leap second.
     * @return Whether it is.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR
    bool
    operator>(
        const time_point<system_clock, Duration>& _time,
        const leap_second&                        _leap
    )
    {
        return (_time > _leap.date());
    }

    /**
     * @brief Whether a leap second is not after a time.
     *
     * @param[in] _leap  the leap second.
     * @param[in] _time  the time.
     * @return Whether it is.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR
    bool
    operator<=(
        const leap_second&                        _leap,
        const time_point<system_clock, Duration>& _time
    )
    {
        return (_leap.date() <= _time);
    }

    /**
     * @brief Whether a time is not after a leap second.
     *
     * @param[in] _time  the time.
     * @param[in] _leap  the leap second.
     * @return Whether it is.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR
    bool
    operator<=(
        const time_point<system_clock, Duration>& _time,
        const leap_second&                        _leap
    )
    {
        return (_time <= _leap.date());
    }

    /**
     * @brief Whether a leap second is not before a time.
     *
     * @param[in] _leap  the leap second.
     * @param[in] _time  the time.
     * @return Whether it is.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR
    bool
    operator>=(
        const leap_second&                        _leap,
        const time_point<system_clock, Duration>& _time
    )
    {
        return (_leap.date() >= _time);
    }

    /**
     * @brief Whether a time is not before a leap second.
     *
     * @param[in] _time  the time.
     * @param[in] _leap  the leap second.
     * @return Whether it is.
     */
    template<typename Duration>
    RE_STD_CONSTEXPR
    bool
    operator>=(
        const time_point<system_clock, Duration>& _time,
        const leap_second&                        _leap
    )
    {
        return (_time >= _leap.date());
    }

    #if RE_STD_LANG_IS_CPP20_OR_HIGHER

        /**
         * @brief How a leap second stands to a time.
         *
         * @param[in] _leap  the leap second.
         * @param[in] _time  the time.
         * @return The order of the two.
         */
        template<typename Duration>
        constexpr
        auto
        operator<=>(
            const leap_second&                        _leap,
            const time_point<system_clock, Duration>& _time
        )
        {
            return (_leap.date() <=> _time);
        }

    #endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_LEAP_SECOND_HPP
