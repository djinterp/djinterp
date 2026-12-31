/*******************************************************************************
* re_std [compare]                                           synth_three_way.hpp
*
* synth-three-way, the standard's exposition-only comparison:
*   What a pair, a tuple and an array order an element by: the element's own <=>
* where it has one, and otherwise a weak ordering made from its <, so that a type
* written before C++20 can still be held and ordered.
*
*   The categories are std's, as the built-in <=> gives them, and re_std's names
* are the same classes from C++20 on (strong_ordering.hpp).
*
* HOW TO USE
* ----------
*   Include it from a re_std header that orders what it holds; a program has no
* use for it.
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
* path:      /include/re_std/cpp/compare/synth_three_way.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef RE_STD_COMPARE_SYNTH_THREE_WAY_HPP
#define RE_STD_COMPARE_SYNTH_THREE_WAY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// std
#include <compare>  // weak_ordering
// re_std
#include "./three_way_comparable_with.hpp"  // three_way_comparable_with
#include "../utility/declval.hpp"           // declval


namespace re_std
{

namespace internal
{

    /**
     * @brief Orders two values by <=>, or by < where they have no <=> that
     *        gives one of std's categories.
     *
     * @param[in] _t  the left value.
     * @param[in] _u  the right value.
     * @return what <=> gives, or a std::weak_ordering.
     */
    template<typename T,
             typename U>
        requires requires(const T& _t,
                          const U& _u)
                 {
                     static_cast<bool>(_t < _u);
                     static_cast<bool>(_u < _t);
                 }
    constexpr
    auto
    synth_three_way(
        const T& _t,
        const U& _u
    )
    {
        if constexpr (three_way_comparable_with<T, U>)
        {
            return _t <=> _u;
        }
        else if (_t < _u)
        {
            return ::std::weak_ordering::less;
        }
        else if (_u < _t)
        {
            return ::std::weak_ordering::greater;
        }
        else
        {
            return ::std::weak_ordering::equivalent;
        }
    }

    // synth_three_way_result
    //   type: what synth_three_way gives for a T and a U.
    template<typename T,
             typename U = T>
    using synth_three_way_result =
        decltype(internal::synth_three_way(re_std::declval<const T&>(),
                                           re_std::declval<const U&>()));

}  // internal

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_COMPARE_SYNTH_THREE_WAY_HPP
