/*******************************************************************************
* re_std [chrono]                                                    weekday.hpp
*
* chrono::weekday, and which one of a month:
*   weekday is a day of the week. Friday[2] is a weekday_indexed, the second
* Friday of a month, and Friday[last] a weekday_last, the last.
*
*   THE THREE ARE ONE HEADER, since the [] of the first makes the other two.
*
*   A WEEKDAY GOES ROUND: Saturday + days(1) is Sunday, and Sunday - Saturday is
* one day. It has no order: no weekday is before another.
*
*   C++20, BACK-PORTED to C++11, and to constant expressions there, but for what
* changes a weekday: that is one from C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::weekday, weekday_indexed and
* weekday_last, and Sunday to Saturday, part of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/weekday.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WEEKDAY
    -------
2.  WEEKDAY_INDEXED AND WEEKDAY_LAST
    --------------------------------
3.  THE NAMES
    ---------
*/

#ifndef RE_STD_CHRONO_WEEKDAY_HPP
#define RE_STD_CHRONO_WEEKDAY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./calendar_order.hpp"     // calendar_equal
#include "./civil_days.hpp"         // civil_weekday, civil_remainder
#include "./duration.hpp"           // duration
#include "./duration_typedefs.hpp"  // days
#include "./last_spec.hpp"          // last_spec
#include "./local_time.hpp"         // local_days
#include "./system_clock.hpp"       // sys_days
#include "./time_point.hpp"         // time_point


namespace re_std
{

namespace chrono
{


//==============================================================================
// 1.  WEEKDAY
//==============================================================================

    class weekday_indexed;
    class weekday_last;
    class weekday;

    // the operators that the members use
    RE_STD_CONSTEXPR weekday operator+(const weekday&, const days&)
        RE_STD_NOEXCEPT;
    RE_STD_CONSTEXPR weekday operator-(const weekday&, const days&)
        RE_STD_NOEXCEPT;

    // weekday
    //   class: a day of the week.
    class weekday
        : public internal::calendar_equal<weekday>
    {
    public:
        /**
         * @brief Leaves the weekday without a value; weekday() makes it a
         *        Sunday.
         */
        weekday() = default;

        /**
         * @brief Makes a weekday of its number.
         *
         * @param[in] _number  the number: 0 is Sunday, and so is 7.
         */
        RE_STD_CONSTEXPR explicit
        weekday(
            unsigned _number
        ) RE_STD_NOEXCEPT
            : m_number(static_cast<unsigned char>(
                      (_number == 7) ? 0u : _number))
        {}

        /**
         * @brief The weekday of a day.
         *
         * @param[in] _day  the day.
         */
        RE_STD_CONSTEXPR
        weekday(
            const sys_days& _day
        ) RE_STD_NOEXCEPT
            : m_number(static_cast<unsigned char>(
                      internal::civil_weekday(_day.time_since_epoch().count())))
        {}

        /**
         * @brief The weekday of a day.
         *
         * @param[in] _day  the day.
         */
        RE_STD_CONSTEXPR explicit
        weekday(
            const local_days& _day
        ) RE_STD_NOEXCEPT
            : m_number(static_cast<unsigned char>(
                      internal::civil_weekday(_day.time_since_epoch().count())))
        {}

        /**
         * @brief Goes to the next.
         *
         * @return This weekday.
         */
        RE_STD_CONSTEXPR_CPP14
        weekday&
        operator++() RE_STD_NOEXCEPT
        {
            *this += days(1);

            return *this;
        }

        /**
         * @brief Goes to the next.
         *
         * @return The weekday it was.
         */
        RE_STD_CONSTEXPR_CPP14
        weekday
        operator++(
            int
        ) RE_STD_NOEXCEPT
        {
            const weekday was = *this;

            ++*this;

            return was;
        }

        /**
         * @brief Goes to the one before.
         *
         * @return This weekday.
         */
        RE_STD_CONSTEXPR_CPP14
        weekday&
        operator--() RE_STD_NOEXCEPT
        {
            *this -= days(1);

            return *this;
        }

        /**
         * @brief Goes to the one before.
         *
         * @return The weekday it was.
         */
        RE_STD_CONSTEXPR_CPP14
        weekday
        operator--(
            int
        ) RE_STD_NOEXCEPT
        {
            const weekday was = *this;

            --*this;

            return was;
        }

        /**
         * @brief Goes on.
         *
         * @param[in] _step  how far.
         * @return This weekday.
         */
        RE_STD_CONSTEXPR_CPP14
        weekday&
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
         * @return This weekday.
         */
        RE_STD_CONSTEXPR_CPP14
        weekday&
        operator-=(
            const days& _step
        ) RE_STD_NOEXCEPT
        {
            *this = *this - _step;

            return *this;
        }

        /**
         * @brief The number, as C has it.
         *
         * @return It: 0 is Sunday.
         */
        RE_STD_CONSTEXPR
        unsigned
        c_encoding() const RE_STD_NOEXCEPT
        {
            return m_number;
        }

        /**
         * @brief The number, as ISO 8601 has it.
         *
         * @return It: 1 is Monday, and 7 Sunday.
         */
        RE_STD_CONSTEXPR
        unsigned
        iso_encoding() const RE_STD_NOEXCEPT
        {
            return (m_number == 0) ? 7u : m_number;
        }

        /**
         * @brief Whether the value is one that there is.
         *
         * @return Whether it is one of the seven.
         */
        RE_STD_CONSTEXPR
        bool
        ok() const RE_STD_NOEXCEPT
        {
            return (m_number <= 6);
        }

        /**
         * @brief The first, second ... of these weekdays in a month.
         *
         * @param[in] _index  which of them, from 1 to 5.
         * @return It.
         */
        RE_STD_CONSTEXPR
        weekday_indexed
        operator[](
            unsigned _index
        ) const RE_STD_NOEXCEPT;

        /**
         * @brief The last of these weekdays in a month.
         *
         * @param[in] _last  last.
         * @return It.
         */
        RE_STD_CONSTEXPR
        weekday_last
        operator[](
            last_spec _last
        ) const RE_STD_NOEXCEPT;

    private:
        unsigned char m_number;
    };

    /**
     * @brief Whether two weekdays are the same.
     *
     * @param[in] _lhs  the left one.
     * @param[in] _rhs  the right one.
     * @return Whether they are.
     */
    RE_STD_CONSTEXPR
    bool
    operator==(
        const weekday& _lhs,
        const weekday& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (_lhs.c_encoding() == _rhs.c_encoding());
    }

    /**
     * @brief The weekday that is so far on.
     *
     * @param[in] _weekday  the weekday.
     * @param[in] _step     how far.
     * @return It.
     */
    RE_STD_CONSTEXPR
    weekday
    operator+(
        const weekday& _weekday,
        const days&    _step
    ) RE_STD_NOEXCEPT
    {
        return weekday(static_cast<unsigned>(internal::civil_remainder(
                           static_cast<long long>(_weekday.c_encoding()) +
                               _step.count(),
                           7)));
    }

    /**
     * @brief The weekday that is so far on.
     *
     * @param[in] _step     how far.
     * @param[in] _weekday  the weekday.
     * @return It.
     */
    RE_STD_CONSTEXPR
    weekday
    operator+(
        const days&    _step,
        const weekday& _weekday
    ) RE_STD_NOEXCEPT
    {
        return (_weekday + _step);
    }

    /**
     * @brief The weekday that is so far back.
     *
     * @param[in] _weekday  the weekday.
     * @param[in] _step     how far.
     * @return It.
     */
    RE_STD_CONSTEXPR
    weekday
    operator-(
        const weekday& _weekday,
        const days&    _step
    ) RE_STD_NOEXCEPT
    {
        return weekday(static_cast<unsigned>(internal::civil_remainder(
                           static_cast<long long>(_weekday.c_encoding()) -
                               _step.count(),
                           7)));
    }

    /**
     * @brief How far one weekday is from another.
     *
     * @param[in] _lhs  the one to go to.
     * @param[in] _rhs  the one to go from.
     * @return How far, from 0 to 6: the way on from the one to the other, past
     *         Saturday if it must be.
     */
    RE_STD_CONSTEXPR
    days
    operator-(
        const weekday& _lhs,
        const weekday& _rhs
    ) RE_STD_NOEXCEPT
    {
        return days(static_cast<days::rep>(internal::civil_remainder(
                        static_cast<long long>(_lhs.c_encoding()) -
                            static_cast<long long>(_rhs.c_encoding()),
                        7)));
    }


//==============================================================================
// 2.  WEEKDAY_INDEXED AND WEEKDAY_LAST
//==============================================================================

    // weekday_indexed
    //   class: the first, second ... of a weekday in a month.
    class weekday_indexed
        : public internal::calendar_equal<weekday_indexed>
    {
    public:
        /**
         * @brief Leaves it without a value.
         */
        weekday_indexed() = default;

        /**
         * @brief Makes it of its two halves.
         *
         * @param[in] _weekday  the weekday.
         * @param[in] _index    which of them, from 1 to 5.
         */
        RE_STD_CONSTEXPR
        weekday_indexed(
            const chrono::weekday& _weekday,
            unsigned               _index
        ) RE_STD_NOEXCEPT
            : m_weekday(_weekday),
              m_index(static_cast<unsigned char>(_index))
        {}

        /**
         * @brief The weekday.
         *
         * @return It.
         */
        RE_STD_CONSTEXPR
        chrono::weekday
        weekday() const RE_STD_NOEXCEPT
        {
            return m_weekday;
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
            return m_index;
        }

        /**
         * @brief Whether the value is one that there is.
         *
         * @return Whether the weekday is one of the seven and the index is from
         *         1 to 5.
         */
        RE_STD_CONSTEXPR
        bool
        ok() const RE_STD_NOEXCEPT
        {
            return ( (m_weekday.ok())  &&
                     (m_index >= 1)    &&
                     (m_index <= 5) );
        }

    private:
        chrono::weekday m_weekday;
        unsigned char   m_index;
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
        const weekday_indexed& _lhs,
        const weekday_indexed& _rhs
    ) RE_STD_NOEXCEPT
    {
        return ( (_lhs.weekday() == _rhs.weekday()) &&
                 (_lhs.index() == _rhs.index()) );
    }

    // weekday_last
    //   class: the last of a weekday in a month.
    class weekday_last
        : public internal::calendar_equal<weekday_last>
    {
    public:
        /**
         * @brief Makes it of its weekday.
         *
         * @param[in] _weekday  the weekday.
         */
        RE_STD_CONSTEXPR explicit
        weekday_last(
            const chrono::weekday& _weekday
        ) RE_STD_NOEXCEPT
            : m_weekday(_weekday)
        {}

        /**
         * @brief The weekday.
         *
         * @return It.
         */
        RE_STD_CONSTEXPR
        chrono::weekday
        weekday() const RE_STD_NOEXCEPT
        {
            return m_weekday;
        }

        /**
         * @brief Whether the value is one that there is.
         *
         * @return Whether the weekday is one of the seven.
         */
        RE_STD_CONSTEXPR
        bool
        ok() const RE_STD_NOEXCEPT
        {
            return m_weekday.ok();
        }

    private:
        chrono::weekday m_weekday;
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
        const weekday_last& _lhs,
        const weekday_last& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (_lhs.weekday() == _rhs.weekday());
    }

    /**
     * @brief The first, second ... of these weekdays in a month.
     *
     * @param[in] _index  which of them, from 1 to 5.
     * @return It.
     */
    RE_STD_CONSTEXPR
    weekday_indexed
    weekday::operator[](
        unsigned _index
    ) const RE_STD_NOEXCEPT
    {
        return weekday_indexed(*this,
                               _index);
    }

    /**
     * @brief The last of these weekdays in a month.
     *
     * @return It.
     */
    RE_STD_CONSTEXPR
    weekday_last
    weekday::operator[](
        last_spec
    ) const RE_STD_NOEXCEPT
    {
        return weekday_last(*this);
    }


//==============================================================================
// 3.  THE NAMES
//==============================================================================

    // Sunday ... Saturday
    //   constant: the seven weekdays.
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR weekday Sunday    = weekday(0);
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR weekday Monday    = weekday(1);
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR weekday Tuesday   = weekday(2);
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR weekday Wednesday = weekday(3);
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR weekday Thursday  = weekday(4);
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR weekday Friday    = weekday(5);
    RE_STD_INLINE_VAR RE_STD_CONSTEXPR weekday Saturday  = weekday(6);

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_WEEKDAY_HPP
