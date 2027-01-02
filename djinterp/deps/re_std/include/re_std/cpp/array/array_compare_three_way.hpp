/*******************************************************************************
* re_std [array]                                     array_compare_three_way.hpp
*
* array three-way comparison header:
*   Provides operator<=> for re_std::array. C++20-only — the spaceship
* operator is a language feature with no back-port. The result type
* is the element-wise three-way comparison result of Type with
* itself (typically std::strong_ordering for arithmetic types).
*
*   IMPLEMENTATION:
*   Lexicographic three-way comparison. Iterates element-wise via
* an if-constexpr-driven recursive helper (internal::array_3way_impl);
* the identity for the empty case is strong_ordering::equal cast to
* the result type, matching re_std::tuple's three-way overload.
*
*   ELEMENT-TYPE REQUIREMENT:
*   Type must satisfy three_way_comparable — i.e. it must have its
* own operator<=>. The C++20 standard specifies a synth-three-way
* fallback (compose <=> from < and == when <=> is absent); re_std
* deliberately omits it here, matching the same back-port
* simplification made in tuple/tuple_compare_three_way.hpp. Element
* types without operator<=> produce a compile error at the decltype
* site, not a runtime mis-comparison.
*
*   Uses:
*     array.hpp        - the array class
*     <compare>        - common_comparison_category_t, strong_ordering
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <array> at once: it
* includes each header of its folder, array/.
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
* path:      /include/re_std/cpp/array/array_compare_three_way.hpp
* link(s):   TBA
* SPDX-License-Identifier: MIT
* author(s): TBA                                             created: 2026.05.19
*                                                            revised: 2026.12.22
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPERATOR<=>
    -----------
*/

#ifndef RE_STD_ARRAY_COMPARE_THREE_WAY_HPP
#define RE_STD_ARRAY_COMPARE_THREE_WAY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

// gate: C++20 spaceship operator is a language feature
#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// std
#include <compare>  // strong_ordering
#include <cstddef>  // size_t
// re_std
#include "./array.hpp"                     // array
#include "../compare/synth_three_way.hpp"  // internal::synth_three_way


namespace re_std
{

namespace internal
{

    // array_3way_result
    //   alias: element-wise three-way comparison result type for
    // two same-type, same-extent arrays: by the elements' <=>, or by their <
    // where they have none.
    template<typename Type>
    using array_3way_result = internal::synth_three_way_result<Type>;

}  // internal


//==============================================================================
// 1.  OPERATOR<=>
//==============================================================================

/**
 * @brief Compares two arrays lexicographically by <=> (C++20).
 *
 * @param[in] _lhs  the left array.
 * @param[in] _rhs  the right array.
 * @return the first unequal pair's <=> result; equal, cast to the common result
 *         type, when every pair is equal or Size is 0.
 */
template<typename Type,
         std::size_t Size>
constexpr
internal::array_3way_result<Type>
operator<=>(
    array<Type, Size> const& _lhs,
    array<Type, Size> const& _rhs
)
{
    typedef internal::array_3way_result<Type> result_t;

    for (std::size_t i = 0; i < Size; ++i)
    {
        const result_t cmp = internal::synth_three_way(_lhs[i],
                                                       _rhs[i]);

        if (cmp != 0)
        {
            return cmp;
        }
    }

    return static_cast<result_t>(std::strong_ordering::equal);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_ARRAY_COMPARE_THREE_WAY_HPP
