/*******************************************************************************
* re_std [chrono]                                                 year_month.hpp
*
* chrono::year_month, a month of a year:
*   2026y/December. It goes on by months, from December into the next year, and
* by years.
*
*   C++20, BACK-PORTED to C++11, and to constant expressions there, but for what
* changes one: that is one from C++14.
*
* HOW TO USE
* ----------
*   Include this header for re_std::chrono::year_month, part of re_std's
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
* path:      /include/re_std/cpp/chrono/year_month.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  YEAR_MONTH
    ----------
2.  ITS STEPS
    ---------
*/

#ifndef RE_STD_CHRONO_YEAR_MONTH_HPP
#define RE_STD_CHRONO_YEAR_MONTH_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./calendar_order.hpp"       // calendar_ordered
#include "./civil_days.hpp"           // civil_divide, civil_remainder
#include "./duration.hpp"             // duration
#include "./duration_arithmetic.hpp"  // the sum of months and years
#include "./duration_typedefs.hpp"    // months, years
#include "./month.hpp"                // month
#include "./year.hpp"                 // year


namespace re_std
{

namespace chrono
{


//==============================================================================
// 1.  YEAR_MONTH
//==============================================================================

    class year_month;

    // the operators that the members use
    template<typename Unused = void>
    RE_STD_CONSTEXPR year_month operator+(const year_month&, const months&)
        RE_STD_NOEXCEPT;
    template<typename Unused = void>
    RE_STD_CONSTEXPR year_month operator-(const year_month&, const months&)
        RE_STD_NOEXCEPT;
    RE_STD_CONSTEXPR year_month operator+(const year_month&, const years&)
        RE_STD_NOEXCEPT;
    RE_STD_CONSTEXPR year_month operator-(const year_month&, const years&)
        RE_STD_NOEXCEPT;

    // year_month
    //   class: a month of a year.
    class year_month
        : public internal::calendar_ordered<year_month>
    {
    public:
        /**
         * @brief Leaves it without a value.
         */
        year_month() = default;

        /**
         * @brief Makes it of its two halves.
         *
         * @param[in] _year   the year.
         * @param[in] _month  the month.
         */
        RE_STD_CONSTEXPR
        year_month(
            const chrono::year&  _year,
            const chrono::month& _month
        ) RE_STD_NOEXCEPT
            : m_year(_year),
              m_month(_month)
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
         * @brief Goes on by months.
         *
         * @note    What is as good for years as for months is taken for years:
         *          hence the template, which gives way.
         *
         * @param[in] _step  how far.
         * @return This one.
         */
        template<typename Unused = void>
        RE_STD_CONSTEXPR_CPP14
        year_month&
        operator+=(
            const months& _step
        ) RE_STD_NOEXCEPT
        {
            *this = *this + _step;

            return *this;
        }

        /**
         * @brief Goes back by months.
         *
         * @note    What is as good for years as for months is taken for years:
         *          hence the template, which gives way.
         *
         * @param[in] _step  how far.
         * @return This one.
         */
        template<typename Unused = void>
        RE_STD_CONSTEXPR_CPP14
        year_month&
        operator-=(
            const months& _step
        ) RE_STD_NOEXCEPT
        {
            *this = *this - _step;

            return *this;
        }

        /**
         * @brief Goes on by years.
         *
         * @param[in] _step  how far.
         * @return This one.
         */
        RE_STD_CONSTEXPR_CPP14
        year_month&
        operator+=(
            const years& _step
        ) RE_STD_NOEXCEPT
        {
            *this = *this + _step;

            return *this;
        }

        /**
         * @brief Goes back by years.
         *
         * @param[in] _step  how far.
         * @return This one.
         */
        RE_STD_CONSTEXPR_CPP14
        year_month&
        operator-=(
            const years& _step
        ) RE_STD_NOEXCEPT
        {
            *this = *this - _step;

            return *this;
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
            return ( (m_year.ok()) && (m_month.ok()) );
        }

    private:
        chrono::year  m_year;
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
        const year_month& _lhs,
        const year_month& _rhs
    ) RE_STD_NOEXCEPT
    {
        return ( (_lhs.year() == _rhs.year()) &&
                 (_lhs.month() == _rhs.month()) );
    }

    /**
     * @brief Whether one of two of them is before the other.
     *
     * @param[in] _lhs  the left one.
     * @param[in] _rhs  the right one.
     * @return Whether the left one is before the right one.
     */
    RE_STD_CONSTEXPR
    bool
    operator<(
        const year_month& _lhs,
        const year_month& _rhs
    ) RE_STD_NOEXCEPT
    {
        return ( (_lhs.year() < _rhs.year()) ||
                 ( (_lhs.year() == _rhs.year()) &&
                   (_lhs.month() < _rhs.month()) ) );
    }


//==============================================================================
// 2.  ITS STEPS
//==============================================================================

    namespace internal
    {

        /**
         * @brief The month that is so many months from January of the year 0.
         *
         * @param[in] _months  the months.
         * @return It.
         */
        RE_STD_CONSTEXPR
        year_month
        year_month_of(
            long long _months
        ) RE_STD_NOEXCEPT
        {
            return year_month(
                year(static_cast<int>(internal::civil_divide(_months, 12))),
                month(static_cast<unsigned>(
                    internal::civil_remainder(_months, 12) + 1)));
        }

    }  // internal

    /**
     * @brief The one that is so many months on.
     *
     * @note    What is as good for years as for months is taken for years:
     *          hence the template, which gives way.
     *
     * @param[in] _when  the one to go from.
     * @param[in] _step  how far.
     * @return It.
     */
    template<typename Unused>
    RE_STD_CONSTEXPR
    year_month
    operator+(
        const year_month& _when,
        const months&     _step
    ) RE_STD_NOEXCEPT
    {
        return internal::year_month_of(
            (static_cast<long long>(static_cast<int>(_when.year())) * 12)    +
            static_cast<long long>(static_cast<unsigned>(_when.month())) - 1 +
            _step.count());
    }

    /**
     * @brief The one that is so many months on.
     *
     * @param[in] _step  how far.
     * @param[in] _when  the one to go from.
     * @return It.
     */
    template<typename Unused = void>
    RE_STD_CONSTEXPR
    year_month
    operator+(
        const months&     _step,
        const year_month& _when
    ) RE_STD_NOEXCEPT
    {
        return (_when + _step);
    }

    /**
     * @brief The one that is so many months back.
     *
     * @param[in] _when  the one to go from.
     * @param[in] _step  how far.
     * @return It.
     */
    template<typename Unused>
    RE_STD_CONSTEXPR
    year_month
    operator-(
        const year_month& _when,
        const months&     _step
    ) RE_STD_NOEXCEPT
    {
        return internal::year_month_of(
            (static_cast<long long>(static_cast<int>(_when.year())) * 12)    +
            static_cast<long long>(static_cast<unsigned>(_when.month())) - 1 -
            _step.count());
    }

    /**
     * @brief The one that is so many years on.
     *
     * @param[in] _when  the one to go from.
     * @param[in] _step  how far.
     * @return It.
     */
    RE_STD_CONSTEXPR
    year_month
    operator+(
        const year_month& _when,
        const years&      _step
    ) RE_STD_NOEXCEPT
    {
        return year_month(_when.year() + _step,
                          _when.month());
    }

    /**
     * @brief The one that is so many years on.
     *
     * @param[in] _step  how far.
     * @param[in] _when  the one to go from.
     * @return It.
     */
    RE_STD_CONSTEXPR
    year_month
    operator+(
        const years&      _step,
        const year_month& _when
    ) RE_STD_NOEXCEPT
    {
        return (_when + _step);
    }

    /**
     * @brief The one that is so many years back.
     *
     * @param[in] _when  the one to go from.
     * @param[in] _step  how far.
     * @return It.
     */
    RE_STD_CONSTEXPR
    year_month
    operator-(
        const year_month& _when,
        const years&      _step
    ) RE_STD_NOEXCEPT
    {
        return year_month(_when.year() - _step,
                          _when.month());
    }

    /**
     * @brief How many months one is from another.
     *
     * @param[in] _lhs  the one to go to.
     * @param[in] _rhs  the one to go from.
     * @return The months.
     */
    RE_STD_CONSTEXPR
    months
    operator-(
        const year_month& _lhs,
        const year_month& _rhs
    ) RE_STD_NOEXCEPT
    {
        return (_lhs.year() - _rhs.year()) +
               months(static_cast<int>(static_cast<unsigned>(_lhs.month())) -
                      static_cast<int>(static_cast<unsigned>(_rhs.month())));
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_YEAR_MONTH_HPP
