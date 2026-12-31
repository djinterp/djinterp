/*******************************************************************************
* re_std [chrono]                                             calendar_steps.hpp
*
* What goes on by months and by years:
*   Four types of the calendar are a year, a month, and which day of it that is.
* Each goes on by going to another month and staying what it is there; this base
* does it for the four.
*
*   THE DAY STAYS WHAT IT WAS, whether the month has such a day or not: 31
* January and a month is 31 February, which is not ok().
*
* HOW TO USE
* ----------
*   A header of re_std's <chrono> includes this one; a program has no need to.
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
* path:      /include/re_std/cpp/chrono/calendar_steps.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_CALENDAR_STEPS_HPP
#define RE_STD_CHRONO_CALENDAR_STEPS_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "./duration.hpp"           // duration
#include "./duration_typedefs.hpp"  // months, years
#include "./year_month.hpp"         // year_month


namespace re_std
{

namespace chrono
{

namespace internal
{

    // calendar_steps
    //   struct: the base of a Type whose m_at(year_month) is the same in
    // another month.
    template<typename Type>
    struct calendar_steps
    {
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
        Type&
        operator+=(
            const months& _step
        ) RE_STD_NOEXCEPT
        {
            Type& self = static_cast<Type&>(*this);

            self = self + _step;

            return self;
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
        Type&
        operator-=(
            const months& _step
        ) RE_STD_NOEXCEPT
        {
            Type& self = static_cast<Type&>(*this);

            self = self - _step;

            return self;
        }

        /**
         * @brief Goes on by years.
         *
         * @param[in] _step  how far.
         * @return This one.
         */
        RE_STD_CONSTEXPR_CPP14
        Type&
        operator+=(
            const years& _step
        ) RE_STD_NOEXCEPT
        {
            Type& self = static_cast<Type&>(*this);

            self = self + _step;

            return self;
        }

        /**
         * @brief Goes back by years.
         *
         * @param[in] _step  how far.
         * @return This one.
         */
        RE_STD_CONSTEXPR_CPP14
        Type&
        operator-=(
            const years& _step
        ) RE_STD_NOEXCEPT
        {
            Type& self = static_cast<Type&>(*this);

            self = self - _step;

            return self;
        }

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
        template<typename Unused = void>
        RE_STD_CONSTEXPR
        friend Type
        operator+(
            const Type&   _when,
            const months& _step
        ) RE_STD_NOEXCEPT
        {
            return _when.m_at(year_month(_when.year(),
                                         _when.month()) + _step);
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
        friend Type
        operator+(
            const months& _step,
            const Type&   _when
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
        template<typename Unused = void>
        RE_STD_CONSTEXPR
        friend Type
        operator-(
            const Type&   _when,
            const months& _step
        ) RE_STD_NOEXCEPT
        {
            return _when.m_at(year_month(_when.year(),
                                         _when.month()) - _step);
        }

        /**
         * @brief The one that is so many years on.
         *
         * @param[in] _when  the one to go from.
         * @param[in] _step  how far.
         * @return It.
         */
        RE_STD_CONSTEXPR
        friend Type
        operator+(
            const Type&  _when,
            const years& _step
        ) RE_STD_NOEXCEPT
        {
            return _when.m_at(year_month(_when.year(),
                                         _when.month()) + _step);
        }

        /**
         * @brief The one that is so many years on.
         *
         * @param[in] _step  how far.
         * @param[in] _when  the one to go from.
         * @return It.
         */
        RE_STD_CONSTEXPR
        friend Type
        operator+(
            const years& _step,
            const Type&  _when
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
        friend Type
        operator-(
            const Type&  _when,
            const years& _step
        ) RE_STD_NOEXCEPT
        {
            return _when.m_at(year_month(_when.year(),
                                         _when.month()) - _step);
        }
    };

}  // internal

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_CALENDAR_STEPS_HPP
