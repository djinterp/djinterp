/*******************************************************************************
* re_std [chrono]                                             calendar_order.hpp
*
* The operators that follow from == and <:
*   A type of the calendar has == and, where one of its values is before
* another, <. These bases give it the rest.
*
*   WHY A BASE AND NOT TEMPLATES: a function of a base is found by the type's
* name and takes the type itself, so that what converts to it compares with it
* too, as std's do. A template would not take what only converts.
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
* path:      /include/re_std/cpp/chrono/calendar_order.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/

#ifndef RE_STD_CHRONO_CALENDAR_ORDER_HPP
#define RE_STD_CHRONO_CALENDAR_ORDER_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

#if RE_STD_LANG_IS_CPP20_OR_HIGHER
    // std
    #include <compare>  // strong_ordering
#endif


namespace re_std
{

namespace chrono
{

namespace internal
{

    // calendar_equal
    //   struct: the base of a Type that has ==; it gives !=.
    template<typename Type>
    struct calendar_equal
    {
        /**
         * @brief Whether two values differ.
         *
         * @param[in] _lhs  the left one.
         * @param[in] _rhs  the right one.
         * @return Whether they do.
         */
        RE_STD_CONSTEXPR
        friend bool
        operator!=(
            const Type& _lhs,
            const Type& _rhs
        ) RE_STD_NOEXCEPT
        {
            return !(_lhs == _rhs);
        }
    };

    // calendar_ordered
    //   struct: the base of a Type that has == and <; it gives !=, >, <=, >=
    // and, from C++20, <=>.
    template<typename Type>
    struct calendar_ordered
        : calendar_equal<Type>
    {
        /**
         * @brief Whether one value is after the other.
         *
         * @param[in] _lhs  the left one.
         * @param[in] _rhs  the right one.
         * @return Whether the left one is.
         */
        RE_STD_CONSTEXPR
        friend bool
        operator>(
            const Type& _lhs,
            const Type& _rhs
        ) RE_STD_NOEXCEPT
        {
            return (_rhs < _lhs);
        }

        /**
         * @brief Whether one value is not after the other.
         *
         * @param[in] _lhs  the left one.
         * @param[in] _rhs  the right one.
         * @return Whether the left one is.
         */
        RE_STD_CONSTEXPR
        friend bool
        operator<=(
            const Type& _lhs,
            const Type& _rhs
        ) RE_STD_NOEXCEPT
        {
            return !(_rhs < _lhs);
        }

        /**
         * @brief Whether one value is not before the other.
         *
         * @param[in] _lhs  the left one.
         * @param[in] _rhs  the right one.
         * @return Whether the left one is.
         */
        RE_STD_CONSTEXPR
        friend bool
        operator>=(
            const Type& _lhs,
            const Type& _rhs
        ) RE_STD_NOEXCEPT
        {
            return !(_lhs < _rhs);
        }

        #if RE_STD_LANG_IS_CPP20_OR_HIGHER
            /**
             * @brief How one value stands to the other.
             *
             * @param[in] _lhs  the left one.
             * @param[in] _rhs  the right one.
             * @return The order of the two.
             */
            constexpr
            friend std::strong_ordering
            operator<=>(
                const Type& _lhs,
                const Type& _rhs
            ) noexcept
            {
                return (_lhs < _rhs)
                           ? std::strong_ordering::less
                           : ((_rhs < _lhs) ? std::strong_ordering::greater
                                            : std::strong_ordering::equal);
            }
        #endif
    };

}  // internal

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_CALENDAR_ORDER_HPP
