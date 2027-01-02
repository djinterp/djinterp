/*******************************************************************************
* re_std [chrono]                                            duration_values.hpp
*
* the duration_values trait:
*   Supplies the three special values - zero, min and max - for a
* representation type. duration::zero(), duration::min() and
* duration::max() are thin wrappers over these.
*
*   WHY THIS IS NOT JUST numeric_limits:
*   Two reasons, and the second is the one that matters.
*
*   First, min() here means the LOWEST value, not the smallest positive
* one. numeric_limits<double>::min() is a tiny positive number; a
* duration's min() must be the most negative representable duration, so
* this trait routes through numeric_limits<Rep>::lowest() instead. Using
* min() would silently make every floating-point duration's lower bound
* positive - a bug that survives every integral test.
*
*   Second, a representation need not be a fundamental type at all.
* duration_values is the customisation point for a user-defined rep:
* specialise it, and duration's three observers follow, with no
* obligation to also specialise numeric_limits.
*
*   zero() IS Rep(0) AND NOT numeric_limits::zero:
*   The standard requires Rep(0) explicitly, and for a rep with an
* unusual identity that distinction is real.
*
* HOW TO USE
* ----------
*   Include this header for re_std::duration_values, part of re_std's <chrono>;
* it needs C++11 or later.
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
* path:      /include/re_std/cpp/chrono/duration_values.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_CHRONO_DURATION_VALUES_HPP
#define RE_STD_CHRONO_DURATION_VALUES_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP11_OR_HIGHER

// re_std
#include "../limits/numeric_limits.hpp"  // numeric_limits


namespace re_std
{

namespace chrono
{

    // duration_values
    //   trait: the zero, lowest and highest values of a duration
    // representation. Specialise for a user-defined rep.
    template<typename Rep>
    struct duration_values
    {
        /**
         * @brief Returns the representation's zero.
         *
         * @return Rep(0).
         */
        static RE_STD_CONSTEXPR
        Rep zero() RE_STD_NOEXCEPT
        {
            return Rep(0);
        }

        /**
         * @brief Returns the representation's lowest value: lowest(), not
         *        min(), as the header says.
         *
         * @return numeric_limits<Rep>::lowest().
         */
        static RE_STD_CONSTEXPR
        Rep (min)() RE_STD_NOEXCEPT
        {
            return numeric_limits<Rep>::lowest();
        }

        /**
         * @brief Returns the representation's highest value.
         *
         * @return numeric_limits<Rep>::max().
         */
        static RE_STD_CONSTEXPR
        Rep (max)() RE_STD_NOEXCEPT
        {
            return (numeric_limits<Rep>::max)();
        }
    };

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP11_OR_HIGHER


#endif  // RE_STD_CHRONO_DURATION_VALUES_HPP
