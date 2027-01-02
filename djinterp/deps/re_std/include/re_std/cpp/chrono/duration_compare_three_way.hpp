/*******************************************************************************
* re_std [chrono]                                 duration_compare_three_way.hpp
*
* the duration three-way comparison:
*   operator<=> for durations of mixed periods. C++20 only - the
* spaceship operator is a language feature and has no back-port. On
* C++11 through C++17 the six explicit operators in duration_compare.hpp
* are the whole comparison surface.
*
*   THE COMPARISON IS DELEGATED TO THE REPRESENTATION:
*   Both operands convert to the common period, and the two counts are
* compared with <=>. The result type is therefore whatever the rep's own
* three-way comparison yields - std::strong_ordering for the integral
* reps every predefined duration uses, and std::partial_ordering for a
* floating-point rep, correctly, since a NaN count is unordered.
*
*   NO synth-three-way FALLBACK:
*   The standard composes <=> from < and == for representations that lack
* their own. re_std omits that, as tuple and array already do: a rep
* without operator<=> produces a compile error at the decltype site
* rather than a silently different ordering. The constraint is expressed
* through the trailing return type, so it is a substitution failure and
* the overload simply drops out.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <chrono> at once: it
* includes each header of its folder, chrono/.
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
* requires:  C++20 <--> C++26
* path:      /include/re_std/cpp/chrono/duration_compare_three_way.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.08.25
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef RE_STD_CHRONO_DURATION_COMPARE_THREE_WAY_HPP
#define RE_STD_CHRONO_DURATION_COMPARE_THREE_WAY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER


// std
//   required for the ordering types the builtin <=> yields.
// std
#include <compare>  // strong_ordering

// re_std
#include "./duration.hpp"                  // duration
#include "./duration_common_type.hpp"      // common_type
#include "../type_traits/common_type.hpp"  // common_type

namespace re_std
{

namespace chrono
{

    /**
     * @brief Orders two durations across periods (C++20).
     *
     * @param[in] _lhs  the left duration.
     * @param[in] _rhs  the right duration.
     * @return the counts' ordering in the common type, in the representation's
     *         own category.
     */
    template<typename Rep1,
             typename Period1,
             typename Rep2,
             typename Period2>
    RE_STD_CONSTEXPR
    auto
    operator<=>(
        const duration<Rep1, Period1>& _lhs,
        const duration<Rep2, Period2>& _rhs
    ) -> decltype(
          common_type< duration<Rep1, Period1>,
                       duration<Rep2, Period2> >::type::zero().count()
          <=>
          common_type< duration<Rep1, Period1>,
                       duration<Rep2, Period2> >::type::zero().count() )
    {
        typedef typename common_type<
            duration<Rep1, Period1>,
            duration<Rep2, Period2> >::type common_duration;

        return common_duration(_lhs).count() <=> common_duration(_rhs).count();
    }

}  // namespace chrono

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_CHRONO_DURATION_COMPARE_THREE_WAY_HPP
