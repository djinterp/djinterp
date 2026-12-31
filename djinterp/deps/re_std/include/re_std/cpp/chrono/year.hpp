/*******************************************************************************
* re_std [chrono]                                                       year.hpp
*
* chrono::year, a year of the Gregorian calendar:
*   A number from -32767 to 32767, whose type says what it is. The calendar is
* run on in both directions: there is a year 0, which is the one before the year
* 1, and there was no 10 days' gap in 1582.
*
*   C++20, BACK-PORTED to C++11, and to constant expressions there, but for what
* changes a year: that is one from C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::year, part of re_std's <chrono>.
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
* path:      /include/re_std/cpp/chrono/year.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_YEAR_HPP
#define RE_STD_CHRONO_YEAR_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./calendar_order.hpp"     // calendar_ordered
#include "./civil_days.hpp"         // civil_is_leap
#include "./duration.hpp"           // duration
#include "./duration_typedefs.hpp"  // years


namespace re_std
{

namespace chrono
{

    class year;

    // the operators that the members use
    RE_STD_CONSTEXPR year operator+(const year&, const years&)
        RE_STD_NOEXCEPT;
    RE_STD_CONSTEXPR year operator-(const year&, const years&)
        RE_STD_NOEXCEPT;

    // year
    //   class: a year of the Gregorian calendar.
    class year
        : public internal::calendar_ordered<year>
    {
    public:
        /**
         * @brief Leaves the year without a value; year() makes it 0.
         */
        year() = default;

        /**
         * @brief Makes a year of its number.
         *
         * @param[in] _number  the number, from -32768 to 32767.
         */
        RE_STD_CONSTEXPR explicit
        year(
            int _number
        ) RE_STD_NOEXCEPT
            : m_number(static_cast<short>(_number))
        {}

        /**
         * @brief Goes to the next.
         *
         * @return This year.
         */
        RE_STD_CONSTEXPR_CPP14
        year&
        operator++() RE_STD_NOEXCEPT
        {
            *this += years(1);

            return *this;
        }

        /**
         * @brief Goes to the next.
         *
         * @return The year it was.
         */
        RE_STD_CONSTEXPR_CPP14
        year
        operator++(
            int
        ) RE_STD_NOEXCEPT
        {
            const year was = *this;

            ++*this;

            return was;
        }

        /**
         * @brief Goes to the one before.
         *
         * @return This year.
         */
        RE_STD_CONSTEXPR_CPP14
        year&
        operator--() RE_STD_NOEXCEPT
        {
            *this -= years(1);

            return *this;
        }

        /**
         * @brief Goes to the one before.
         *
         * @return The year it was.
         */
        RE_STD_CONSTEXPR_CPP14
        year
        operator--(
            int
        ) RE_STD_NOEXCEPT
        {
            const year was = *this;

            --*this;

            return was;
        }

        /**
         * @brief Goes on.
         *
         * @param[in] _step  how far.
         * @return This year.
         */
        RE_STD_CONSTEXPR_CPP14
        year&
        operator+=(
            const years& _step
        ) RE_STD_NOEXCEPT
        {
            *this = *this + _step;

            return *this;
        }

        /**
         * @brief Goes back.
         *
         * @param[in] _step  how far.
         * @return This year.
         */
        RE_STD_CONSTEXPR_CPP14
        year&
        operator-=(
            const years& _step
        ) RE_STD_NOEXCEPT
        {
            *this = *this - _step;

            return *this;
        }

        /**
         * @brief The same year.
         *
         * @return This year.
         */
        RE_STD_CONSTEXPR
        year
        operator+() const RE_STD_NOEXCEPT
        {
            return *this;
        }

        /**
         * @brief The year as far on the other side of the year 0.
         *
         * @return It.
         */
        RE_STD_CONSTEXPR
        year
        operator-() const RE_STD_NOEXCEPT
        {
            return year(-static_cast<int>(m_number));
        }

        /**
         * @brief Whether the year has a 29 February.
         *
         * @return Whether it has.
         */
        RE_STD_CONSTEXPR
        bool
        is_leap() const RE_STD_NOEXCEPT
        {
            return internal::civil_is_leap(m_number);
        }

        /**
         * @brief The number.
         *
         * @return The number, as it was given.
         */
        RE_STD_CONSTEXPR explicit
        operator int() const RE_STD_NOEXCEPT
        {
            return static_cast<int>(m_number);
        }

        /**
         * @brief Whether the value is one that there is.
         *
         * @return Whether it is from -32767 to 32767.
         */
        RE_STD_CONSTEXPR
        bool
        ok() const RE_STD_NOEXCEPT
        {
            return (m_number != -32767 - 1);
        }

        /**
         * @brief The least year.
         *
         * @return The year -32767.
         */
        static RE_STD_CONSTEXPR
        year
        (min)() RE_STD_NOEXCEPT
        {
            return year(-32767);
        }

        /**
         * @brief The greatest year.
         *
         * @return The year 32767.
         */
        static RE_STD_CONSTEXPR
        year
        (max)() RE_STD_NOEXCEPT
        {
            return year(32767);
        }

    private:
        short m_number;
    };

    /**
     * @brief Whether two years are the same.
     *
     * @param[in] _lhs  the left one.
     * @param[in] _rhs  the right one.
     * @return Whether they are.
     */
    RE_STD_CONSTEXPR
    bool
    operator==(
        const year& _lhs,
        const year& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (static_cast<int>(_lhs) == static_cast<int>(_rhs));
    }

    /**
     * @brief Whether one of two years is before the other.
     *
     * @param[in] _lhs  the left one.
     * @param[in] _rhs  the right one.
     * @return Whether the left one is before the right one.
     */
    RE_STD_CONSTEXPR
    bool
    operator<(
        const year& _lhs,
        const year& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (static_cast<int>(_lhs) < static_cast<int>(_rhs));
    }

    /**
     * @brief The year that is so far on.
     *
     * @param[in] _year  the year.
     * @param[in] _step  how far.
     * @return It.
     */
    RE_STD_CONSTEXPR
    year
    operator+(
        const year&  _year,
        const years& _step
    ) RE_STD_NOEXCEPT
    {
        return year(static_cast<int>(_year) + static_cast<int>(_step.count()));
    }

    /**
     * @brief The year that is so far on.
     *
     * @param[in] _step  how far.
     * @param[in] _year  the year.
     * @return It.
     */
    RE_STD_CONSTEXPR
    year
    operator+(
        const years& _step,
        const year&  _year
    ) RE_STD_NOEXCEPT
    {
        return (_year + _step);
    }

    /**
     * @brief The year that is so far back.
     *
     * @param[in] _year  the year.
     * @param[in] _step  how far.
     * @return It.
     */
    RE_STD_CONSTEXPR
    year
    operator-(
        const year&  _year,
        const years& _step
    ) RE_STD_NOEXCEPT
    {
        return year(static_cast<int>(_year) - static_cast<int>(_step.count()));
    }

    /**
     * @brief How far one year is from another.
     *
     * @param[in] _lhs  the one to go to.
     * @param[in] _rhs  the one to go from.
     * @return How far.
     */
    RE_STD_CONSTEXPR
    years
    operator-(
        const year& _lhs,
        const year& _rhs
    ) RE_STD_NOEXCEPT
    {
        return years(static_cast<int>(_lhs) - static_cast<int>(_rhs));
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_YEAR_HPP
