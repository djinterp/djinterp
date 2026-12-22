/*******************************************************************************
* djinterp [re_std]                                   pair_compare_three_way.hpp
*
* pair operator<=> header:
*   Adds the C++20 three-way comparison operator to re_std::pair.
* Returns the common_comparison_category of the two element-wise
* <=> results; lexicographic semantics (first element first, then
* second on equivalence).
*
*     pair<int, int>(1, 2) <=> pair<int, int>(1, 3)
*       -> strong_ordering::less
*     pair<int, double>(1, 1.0) <=> pair<int, double>(1, 2.0)
*       -> partial_ordering::less
*       (common category clamps to partial because of the double)
*
*   IMPLEMENTATION:
*   Two-step lexicographic compare written inline (no recursive
* helper needed — pair has fixed arity 2). The result type is
* precomputed via common_comparison_category_t over the two
* per-element <=> result types. Each per-element <=> result is
* static_cast'd to the common type before comparison-vs-0 and
* return.
*
*   PORTABILITY:
*   Entire file gated on RE_STD_LANG_IS_CPP20_OR_HIGHER. On C++11-17
* the existing classic six comparison operators on pair (shipped
* as part of the original re_std::pair) remain the only comparison
* surface.
*
* HOW TO USE
* ----------
*   Include this header for every facility of re_std's <utility> at once: it
* includes each header of its folder, utility/.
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
* path:      /inc/re_std/cpp/utility/pair_compare_three_way.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.05.17
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPERATOR<=>
    -----------
*/

#ifndef RE_STD_UTILITY_PAIR_COMPARE_THREE_WAY_HPP
#define RE_STD_UTILITY_PAIR_COMPARE_THREE_WAY_HPP 1

// re_std
#include "../../config.hpp"  // RE_STD_* configuration

#if RE_STD_LANG_IS_CPP20_OR_HIGHER

// re_std
#include "./pair.hpp"                      // pair, operator
#include "./declval.hpp"                   // declval
#include "../compare/strong_ordering.hpp"  // strong_ordering
#include "../compare/common_comparison_category.hpp"  // common_comparison_category


namespace re_std
{


//==============================================================================
// 1.  OPERATOR<=>
//==============================================================================

/**
 * @brief Orders two pairs lexicographically (C++20).
 *
 * @param[in] _lhs  the left pair.
 * @param[in] _rhs  the right pair.
 * @return first's <=> result when not equal, else second's, in the common
 *         comparison category of the two.
 */
template<typename T1,
         typename T2,
         typename U1,
         typename U2>
constexpr
common_comparison_category_t<
    decltype(re_std::declval<const T1&>() <=> re_std::declval<const U1&>()),
    decltype(re_std::declval<const T2&>() <=> re_std::declval<const U2&>())>
operator<=>(
    const pair<T1, T2>& _lhs,
    const pair<U1, U2>& _rhs
)
{
    typedef common_comparison_category_t<
                decltype(re_std::declval<const T1&>() <=> re_std::declval<const U1&>()),
                decltype(re_std::declval<const T2&>() <=> re_std::declval<const U2&>())
            > result_type;
    result_type r = static_cast<result_type>(_lhs.first <=> _rhs.first);
    if (r != 0)
    {
        return r;
    }

    return static_cast<result_type>(_lhs.second <=> _rhs.second);
}

}  // re_std

#endif  // RE_STD_LANG_IS_CPP20_OR_HIGHER


#endif  // RE_STD_UTILITY_PAIR_COMPARE_THREE_WAY_HPP
